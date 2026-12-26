#!/usr/bin/env python3
"""Split the original XBE into one relocatable object per translation unit.

delink (https://github.com/HaydnTrigg/delink) reads neither XBE nor .map files. This writes what
its `ida-split` command takes instead, without needing IDA:

  image.exe     the XBE's sections in a PE container
  delink.json   functions, names and relocations
  units.json    which symbols belong to which object, from the map's Lib:Object column

and then runs it. Call it through bootstrap.py, which supplies the paths.
"""

import argparse
import bisect
import collections
import dataclasses
import hashlib
import json
import os
import pickle
import re
import struct
import subprocess
import sys
from concurrent.futures import ProcessPoolExecutor
from pathlib import Path

import capstone

import folded
from coff import Coff
from linker_map import LinkerMap
from statics import find_statics
from xbe import load as load_executable

HEX = re.compile(r"0x([0-9a-f]+)")
MEMORY = re.compile(r"\[([^\]]*)\]")
CHUNK = 1500
SCAN_VERSION = 1  # of what Scanner.instructions keeps
FILL = b"\xCC\x90"  # between functions, from the linker and, when an object has them all in one section, from the compiler
DIR32, REL32 = 6, 20
EXECUTABLE = "executable"
EH_HANDLER = re.compile(rb"(?:\x8B\x54\x24\x08\x8D.{1,34}?)?\xB8(.{4})\xE9.{4}", re.S)
EXCEPT_LIST = "__except_list"  # absolute symbol, value 0: the compiler writes fs:[0] as fs:[__except_list]


RAW = re.compile(r"\S+\s*=\s*0x([0-9A-Fa-f]+)\s+\S+\s+size:0x([0-9A-Fa-f]+)\s+raw")
FROM = re.compile(r"\S+\s*=\s*0x([0-9A-Fa-f]+)\s+\S+\s+size:0x[0-9A-Fa-f]+\s+from:0x([0-9A-Fa-f]+)")
CONSTANT = re.compile(r"constant\s+0x([0-9A-Fa-f]+)\s+(\S+)")
OUTSIDE = re.compile(r"outside\s+0x([0-9A-Fa-f]+)\s+(\S+)\s+(\S+)\s+([+-]0x[0-9A-Fa-f]+)(?:\s+in\s+(\S+?)(?:\s+at\s+0x([0-9A-Fa-f]+))?)?")
HOME = re.compile(r"home\s+(\S+)\s+(\S+)")


def load_constants(path):
    """{(number, object)} for the lines `constant 0xNUMBER object.obj`: numbers in code that look like addresses."""
    if not path.exists():
        return set()
    lines = (line.split("#", 1)[0].strip() for line in path.read_text(encoding="utf-8").splitlines())
    return {(int(m[1], 16), m[2]) for m in map(CONSTANT.fullmatch, lines) if m}


def load_raw(path):
    """[(start, end)] of the variables marked `raw`: they hold no pointers, whatever their bytes look like."""
    if not path.exists():
        return []
    lines = (line.split("#", 1)[0].strip() for line in path.read_text(encoding="utf-8").splitlines())
    return sorted((int(m[1], 16), int(m[1], 16) + int(m[2], 16)) for m in map(RAW.fullmatch, lines) if m)


def load_first_indices(path):
    """{address: bytes} of the arrays marked `from:0xN`: code indexes them from a pointer up to N bytes before them."""
    if not path.exists():
        return {}
    lines = (line.split("#", 1)[0].strip() for line in path.read_text(encoding="utf-8").splitlines())
    return {int(m[1], 16): int(m[2], 16) for m in map(FROM.fullmatch, lines) if m}


def load_outside(path):
    """{(address, object, function, place): (variable, addend)} for the lines `outside 0xADDRESS object.obj variable +0xN`: a pointer
    to the end of an array, or before its start, that a loop compares with. When another variable starts there, `in function`
    at the end of the line says who means the array, and `at 0xOFFSET` after it which of the function's pointers."""
    if not path.exists():
        return {}
    lines = (line.split("#", 1)[0].strip() for line in path.read_text(encoding="utf-8").splitlines())
    return {(int(m[1], 16), m[2], m[5], int(m[6], 16) if m[6] else None): (m[3], int(m[4], 16))
            for m in map(OUTSIDE.fullmatch, lines) if m}


def load_homes(path):
    """[(function, object)] for the lines `home FUNCTION object.obj`: a static function the linker merged with an equal one of another
    object, under which the map lists it."""
    lines = (line.split("#", 1)[0].strip() for line in path.read_text(encoding="utf-8").splitlines())
    return [(m[1], m[2]) for m in map(HOME.fullmatch, lines) if m]


def load_extra_symbols(path):
    """Names the map lacks, and sizes: `name = 0xADDRESS object.obj [size:0xN]` per line, # comments. Functions have no size."""
    extra = {}
    if not path.exists():
        return extra
    for number, line in enumerate(path.read_text(encoding="utf-8").splitlines(), 1):
        line = line.split("#", 1)[0].strip()
        if not line or CONSTANT.fullmatch(line) or OUTSIDE.fullmatch(line) or HOME.fullmatch(line):
            continue
        m = re.fullmatch(r"(\S+)\s*=\s*0x([0-9A-Fa-f]+)\s+(\S+)(?:\s+size:0x([0-9A-Fa-f]+))?(?:\s+raw|\s+from:0x[0-9A-Fa-f]+)?", line)
        if not m:
            raise SystemExit(f"{path}:{number}: expected `name = 0xADDRESS object.obj [size:0xN [raw | from:0xN]]`")
        extra[int(m[2], 16)] = (m[1], m[3], int(m[4], 16) if m[4] else None)
    return extra


def looks_like_constant(value):
    """Round numbers and byte masks (0x1000000, 0xFF00FF, ...), which fall in the image's address range."""
    return not value & 0xFFFF or all(b in (0x00, 0xFF) for b in value.to_bytes(4, "little"))


# The start of a function with an exception handler in the two orders that are not the usual ones: see handlers.
HANDLER = re.compile(rb"\x6A\xFF\x64\xA1\0{4}(\x68....)|\x64\xA1\0{4}.{1,8}?\x6A\xFF(\x68....)", re.S)


class Scanner:
    """Finds the absolute addresses in code. XBEs have no relocation table."""

    def __init__(self, low, high, exact, text_end, data_low, data_high, sized, plain_fs=False):
        self.plain_fs = plain_fs  # Visual C++ 2005 writes fs:[0] without a symbol
        self.sized, self.begins = sized, [a for a, _ in sized]
        self.low, self.high, self.exact = low, high, exact
        self.text_end, self.data_low, self.data_high = text_end, data_low, data_high
        self.cs = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
        self.kept, self.new = {}, {}

    def inside(self, value):
        """Whether an address lies in a variable of known size."""
        i = bisect.bisect_right(self.begins, value) - 1
        return i >= 0 and value < self.sized[i][1]

    def instructions(self, va, code):
        """The instructions that can contain an address. That does not depend on any names, so it is kept."""
        key = va, len(code)
        if key not in self.kept:
            self.kept[key] = self.new[key] = [
                i for i in self.cs.disasm_lite(code, va)
                if "fs:[0]" in i[3] or i[1] >= 5 and ("[" in i[3] or i[2][0] != "j" and i[2] != "call")
                and any(self.low <= int(n, 16) < self.high for n in HEX.findall(i[3]))]
        return self.kept[key]

    @staticmethod
    def checked_variables(va, table):
        """The pointers in the table that /RTCs puts after a function: a count and the address of the variables, each with its
        offset, size and name."""
        if len(table) < 8:
            return []
        count, first = struct.unpack_from("<2I", table)
        if first != va + 8 or not 0 < count <= (len(table) - 8) // 12:
            return []
        return [(va + 4, first)] + [(first + 12 * i + 8, *struct.unpack_from("<I", table, 8 + 12 * i + 8)) for i in range(count)]

    def scan(self, va, code):
        """Returns [(address of the field, target)]."""
        found = []
        tables = set()  # of pointers, in the code after the function's instructions
        end = va + len(code)
        limit = end  # start of the jump tables MSVC puts after the code
        for address, size, mnemonic, operands in self.instructions(va, code):
            if address >= limit:
                break
            if "fs:[0]" in operands:
                if not self.plain_fs:
                    found.append((address + size - 4, 0))
                continue
            memory = MEMORY.search(operands)
            for m in HEX.finditer(operands):
                value = int(m[1], 16)
                if not self.low <= value < self.high:
                    continue
                in_memory = memory is not None and memory.start() <= m.start() < memory.end()
                own_table = in_memory and va <= value < end
                if in_memory and not own_table and value < self.text_end:
                    continue  # an offset in a large structure or stack frame: code only reads its own tables in .text
                if not in_memory and value < self.data_low and looks_like_constant(value):
                    continue  # 0x40000 is the address of a function in Direct3D, but nobody takes it
                if own_table:
                    limit = min(limit, value)
                    if mnemonic[0] == "j":
                        tables.add(value)
                    elif mnemonic == "lea":
                        found += self.checked_variables(value, code[value - va:])
                elif not in_memory and va < value < end and code[address - va] == 0xB8 and code[address - va + 5:address - va + 6] == b"\xC3":
                    pass  # `mov eax, address; ret`: where a function goes on after a catch block. tools/cl.py refers to it by the function, too
                elif value not in self.exact and not in_memory and not self.inside(value):
                    # An immediate: the address of an unnamed static, or a number that looks like one.
                    if mnemonic not in ("push", "mov", "add") or not self.data_low <= value < self.data_high \
                            or value & 3 or looks_like_constant(value):
                        continue
                offset = code.find(struct.pack("<I", value), address - va + 1, address - va + size)
                if offset >= 0:
                    found.append((va + offset, value))
        # Jump tables: addresses inside the function. Byte index tables between them are left alone. Cases that __assume
        # rules out are 0.
        for table in sorted(tables | {limit}):
            while table + 4 <= end:
                value, = struct.unpack_from("<I", code, table - va)
                if not va <= value < end:
                    following = code[table - va:].lstrip(b"\0")
                    zeros = (end - table - len(following)) // 4 * 4
                    if value or not zeros or table + zeros + 4 > end or \
                            not va <= struct.unpack_from("<I", code, table + zeros - va)[0] < end:
                        break
                    table += zeros
                    continue
                found.append((table, value))
                table += 4
        return found


_scanner = None


def _init_scanner(*args):
    global _scanner
    _scanner = Scanner(*args)


def _scan(functions):
    _scanner.new = {}
    return [hit for va, code in functions for hit in _scanner.scan(va, code)], _scanner.new


def string_size(name, data):
    """Exact size of a string literal, whose symbol says whether it is wide."""
    if name.startswith("??_C@_1"):
        for i in range(0, len(data) - 1, 2):
            if data[i:i + 2] == b"\0\0":
                return i + 2
    elif (i := data.find(b"\0")) >= 0:
        return i + 1
    return len(data)


def data_size(name, data):
    if name.startswith("??_C@"):
        return string_size(name, data)
    if m := re.fullmatch(r"__real@([0-9a-f]+)", name):
        return min(len(m[1]) // 2, len(data))
    return len(data)


class Splitter:
    def __init__(self, xbe, linker_map, extra, libraries, constants=(), raw=(), first=None, outside=None):
        self.constants, self.raw, self.first, self.outside = constants, list(raw), first or {}, outside or {}
        if xbe.pe_timestamp != linker_map.timestamp:
            raise SystemExit("The .map does not belong to this .xbe: their link timestamps differ")
        self.xbe = xbe
        self.delta = xbe.pe_base - linker_map.base
        self.contributions = linker_map.contributions
        self.extra = extra
        self.libraries = libraries
        self.symbols = [s for s in linker_map.symbols if s.segment]
        if not any(s.static for s in self.symbols):
            self.symbols += self.named(find_statics(xbe, linker_map, self.ours))
        self.text = xbe.section(".text")
        self.rdata = xbe.section(".rdata")
        self.data = xbe.section(".data")
        self.bss = self.data.raw_end  # where the variables without a value begin
        for part in linker_map.contributions:
            if part.name == ".bss":  # a Windows program is filled up with zeros to a full page of the file
                anchor = next(s for s in linker_map.symbols if s.segment == part.segment)
                self.bss = min(self.bss, anchor.address + self.delta - anchor.offset + part.offset)
        if not any(s.name.startswith("__ehhandler$") for s in self.symbols):
            self.symbols += self.handlers()
        self.names = {}  # address -> the name references use
        self.functions = {}  # address -> size
        self.sized = None  # [(begin, end, name, object)], see variable_at
        self.partly_read = {}  # address -> (name, size) of string literals with references into them
        self.collect()

    def named(self, found):
        """The functions the map lacks, with the name and the object symbols.txt gives them."""
        libraries = {s.object: s.library for s in self.symbols if self.ours(s)}
        result = []
        for s in found:
            name, obj, _ = self.extra.pop(s.address + self.delta, (s.name, s.object, None))
            result.append(dataclasses.replace(s, name=name, object=obj, library=libraries[obj]))
        # Those that are not aligned are not found, but symbols.txt can list them.
        known = {s.address + self.delta for s in self.symbols if s.function}
        some = next(s for s in self.symbols if s.function and self.ours(s))
        text = self.xbe.section(".text")
        for address in [a for a in self.extra if text.va <= a < text.end and a not in known]:
            name, obj, _ = self.extra.pop(address)
            result.append(dataclasses.replace(some, name=name, object=obj, library=libraries[obj], address=address - self.delta,
                                              offset=some.offset + address - self.delta - some.address, static=True, inline=False))
        return result

    def handlers(self):
        """The exception handlers of our functions, which are static too: see link_names in tools/cl.py."""
        result = []
        starts = sorted({s.address + self.delta for s in self.symbols if s.function} | {self.text.end})
        prolog = next((s.address + self.delta for s in self.symbols if s.name == "__EH_prolog"), None)
        for s in self.symbols:
            if s.function and self.ours(s) and self.text.va <= s.address + self.delta < self.text.end:
                # Near its start, after setting up the frame if it has one: `push -1; push handler; mov eax, fs:[0]`, or with the
                # last one first.
                following = starts[bisect.bisect_right(starts, s.address + self.delta)]
                code = self.xbe.read(s.address + self.delta, min(44, following - s.address - self.delta))
                frame = code.find(b"\x6A\xFF\x68", 0, 36)
                if frame >= 0 and (code[frame + 7:frame + 9] == b"\x64\xA1" or
                                   frame >= 6 and code[frame - 6:frame] == b"\x64\xA1\0\0\0\0"):
                    at = int.from_bytes(code[frame + 3:frame + 7], "little") - self.delta
                    result.append(dataclasses.replace(s, name="__ehhandler$" + s.name, address=at, static=True, inline=False,
                                                      offset=s.offset + at - s.address))
                    continue
                # Rarely cl puts `mov eax, fs:[0]` between the two, or an instruction of the function between it and them. Then the
                # code the second one pushes has to be a handler: `mov eax, table; jmp ___CxxFrameHandler`.
                for push in (m.start(m.lastindex) for m in HANDLER.finditer(code)):
                    at = int.from_bytes(code[push + 1:push + 5], "little")
                    if self.text.va <= at < self.text.end - 10 and self.xbe.read(at, 6)[::5] == b"\xB8\xE9":
                        result.append(dataclasses.replace(s, name="__ehhandler$" + s.name, address=at - self.delta, static=True, inline=False,
                                                          offset=s.offset + at - self.delta - s.address))
                        break
                else:
                    # Optimised for size (interface/), the function lets __EH_prolog set up the frame: `mov eax, handler; call
                    # __EH_prolog` at its very start.
                    start = s.address + self.delta
                    if prolog is not None and len(code) >= 10 and code[:1] == b"\xB8" and code[5:6] == b"\xE8" and \
                            start + 10 + int.from_bytes(code[6:10], "little", signed=True) == prolog:
                        at = int.from_bytes(code[1:5], "little")
                        if self.text.va <= at < self.text.end - 10 and self.xbe.read(at, 6)[::5] == b"\xB8\xE9":
                            result.append(dataclasses.replace(s, name="__ehhandler$" + s.name, address=at - self.delta, static=True,
                                                              inline=False, offset=s.offset + at - self.delta - s.address))
        return result

    def ours(self, symbol):
        # objects that are linked without a library count as those of the library `executable`
        return (symbol.library or EXECUTABLE) in self.libraries and symbol.object.endswith(".obj")

    def collect(self):
        def preference(s):
            # Of several names for one address, references use an ordinary public game function.
            return (not self.ours(s), s.static, s.inline, s.name.startswith(("??_E", "??_G")), s.name.startswith("??_E"), s.name == "__alloca_probe",
                    s.name)

        by_address = collections.defaultdict(list)
        for s in self.symbols:
            if not s.label:
                by_address[s.address + self.delta].append(s)
        self.by_address = by_address
        for address, symbols in by_address.items():
            self.names[address] = min(symbols, key=preference).name
        for address, (name, _, _) in self.extra.items():
            self.names.setdefault(address, name)
        self.names[0] = EXCEPT_LIST

        # An incrementally linked build begins with a table of jumps, through which functions without a library are called.
        # A jump gets the name of its function.
        self.jumps = {}
        table = self.xbe.read(self.text.va, min(0x4000, self.text.end - self.text.va))
        at = len(table) - len(table.lstrip(FILL))
        while table[at:at + 1] == b"\xE9":
            target = self.text.va + at + 5 + int.from_bytes(table[at + 1:at + 5], "little", signed=True)
            if self.text.va + at in by_address or target not in self.names:
                break
            self.jumps[self.text.va + at] = target
            self.names[self.text.va + at] = self.names[target]
            at += 5

        # __ehhandler$name is `mov eax, table; jmp ___CxxFrameHandler`. tools/cl.py gives our tables the same names.
        # With /GS, Visual C++ 2005 lets it check the cookie of the stack first.
        jump = {}
        for address, symbols in by_address.items():
            for s in symbols:
                if s.name.startswith("__ehhandler$") and (m := EH_HANDLER.match(self.xbe.read(address, 48))):
                    jump[address] = m.end()
                    table, = struct.unpack("<I", m[1])
                    self.names.setdefault(table, "__ehfuncinfo$" + s.name[len("__ehhandler$"):])

        # A function ends where the next symbol starts, labels of funclets included.
        starts = sorted({s.address + self.delta for s in self.symbols
                         if self.text.va <= s.address + self.delta < self.text.end})
        real = {a for a, ss in by_address.items() if any(s.function for s in ss)}
        for start, end in zip(starts, starts[1:] + [self.text.end]):
            if start in real:
                code = self.xbe.read(start, end - start)
                size = len(code.rstrip(FILL))
                # The last byte of a call or jump at the end can look like padding too.
                size += next((n for n in (1, 2, 3, 4) if size + n <= len(code) and code[size + n - 5:size + n - 4] in (b"\xE8", b"\xE9")
                              and start + size + n + int.from_bytes(code[size + n - 4:size + n], "little", signed=True) in real), 0)
                if size < len(code) and code[size - 1] == 0xEB and code[size] == 0x90:
                    size += 1
                # A `jmp short` back by 0x34 ends in the byte of an int3. Not `EB EB`, a whole jump, and only where it stays in the function.
                # Only seen in the programs of 2004, which have no real map.
                elif not self.contributions and 51 <= size < len(code) and code[size - 1] == 0xEB and code[size - 2] != 0xEB and code[size] == 0xCC:
                    size += 1
                if self.names[start].startswith("__ehhandler$") and start in jump:
                    size = jump[start]  # `mov eax, table; jmp ___CxxFrameHandler`. What follows are unwinding funclets.
                # After a last call that doesn't return the compiler puts an int3, the same byte as the padding.
                if 5 <= size < len(code) and code[size - 5] == 0xE8 \
                        and start + size + int.from_bytes(code[size - 4:size], "little", signed=True) in real:
                    size += 1
                # So does cl 13.10 after RaiseException, which a Windows program calls through the table of its imports. Only seen in the
                # programs of 2004, which have no real map.
                elif not self.contributions and 6 <= size < len(code) and code[size - 6:size - 4] == b"\xFF\x15" and code[size] == 0xCC \
                        and "RaiseException@" in self.names.get(int.from_bytes(code[size - 4:size], "little"), ""):
                    size += 1
                if size:
                    self.functions[start] = size

        # The same for functions with __try: `push -1; push table; push ___except_handler3`.
        handler = next((a for a, name in self.names.items() if name == "__except_handler3"), None)
        if handler is not None:
            marker = b"\x68" + struct.pack("<I", handler)
            for start, size in self.functions.items():
                code = self.xbe.read(start, min(size, 32))
                at = code.find(marker)
                if at >= 5 and code[at - 5] == 0x68:
                    table, = struct.unpack_from("<I", code, at - 4)
                    self.names.setdefault(table, "__sehtable$" + self.names[start])

    def folded(self):
        """{name: the one that stands for it} of the functions and constants that share their contents with others."""
        addresses = collections.defaultdict(set)
        for address, symbols in self.by_address.items():
            constant = self.rdata.va <= address < self.rdata.end
            for s in symbols:
                if s.function or constant or s.name == "__alloca_probe":  # the same as __chkstk, but the map does not call it a function
                    addresses[s.name].add(address)
        # A name with several addresses is that of static functions in several objects.
        aliases = {name: self.names[at] for name, (at, *more) in ((n, tuple(a)) for n, a in addresses.items())
                   if not more and self.names[at] != name}
        # Folded exception handlers share their table too, which got its name from one of them: see collect.
        for name, (at, *more) in ((n, tuple(a)) for n, a in addresses.items()):
            if name.startswith("__ehhandler$") and not more and self.xbe.read(at, 1) == b"\xB8":
                table = self.names.get(struct.unpack("<I", self.xbe.read(at + 1, 4))[0])
                own = "__ehfuncinfo$" + name[len("__ehhandler$"):]
                if table and table != own:
                    aliases[own] = table
        return aliases

    def relocations(self, jobs):
        low = self.text.va
        high = max(s.end for s in self.xbe.sections)
        exact = set(self.names)
        ordered = sorted(self.functions)
        chunks = [[(a, self.xbe.read(a, self.functions[a])) for a in ordered[i:i + CHUNK]]
                  for i in range(0, len(ordered), CHUNK)]
        sized = sorted((a, a + size) for a, (_, _, size) in self.extra.items() if size)
        relocs = {}
        settings = low, high, exact, self.xbe.section(".text").end, self.rdata.va, self.data.end, sized, \
            any(s.name == "___CxxFrameHandler3" for s in self.symbols)
        digest = hashlib.sha256(repr((SCAN_VERSION, low, high)).encode() + self.xbe.data).hexdigest()
        path = Path("build/cache") / f"scan-{digest[:20]}.pickle"
        kept = pickle.loads(path.read_bytes()) if path.exists() else {}
        if sum((a, self.functions[a]) not in kept for a in ordered) <= CHUNK:
            _init_scanner(*settings)
            _scanner.kept = kept
            results = map(_scan, chunks)
        else:
            pool = ProcessPoolExecutor(jobs, initializer=_init_scanner, initargs=settings)
            results = pool.map(_scan, chunks)
        added = {}
        for hits, new in results:
            relocs.update(hits)
            added |= new
        if added:
            path.parent.mkdir(parents=True, exist_ok=True)
            temporary = path.with_suffix(f".{os.getpid()}")
            temporary.write_bytes(pickle.dumps(kept | added))
            temporary.replace(path)
        by_object = collections.defaultdict(list)
        forced = set()
        for value, obj, _, _ in self.outside:
            by_object[obj].append(value)
        for start, size in self.functions.items():
            for value in {v for s in self.by_address[start] for v in by_object.get(s.object, ())}:
                code, at = self.xbe.read(start, size), -1
                while (at := code.find(struct.pack("<I", value), at + 1)) >= 0:
                    relocs[start + at] = value
                    forced.add(start + at)
        numbers = {n for n, _ in self.constants}
        for address in [a for a, target in relocs.items() if target in numbers]:
            owner = ordered[bisect.bisect_right(ordered, address) - 1]
            if any((relocs[address], s.object) in self.constants for s in self.by_address[owner]):
                del relocs[address]
        # Only its own object can refer to a static variable. Elsewhere it is a number that happens to be in its range.
        statics = [(a, a + size, obj) for a, (name, obj, size) in sorted(self.extra.items())
                   if size and name.startswith("_") and a not in self.by_address]
        begins = [a for a, _, _ in statics]
        for address, target in list(relocs.items()):
            i = bisect.bisect_right(begins, target) - 1
            if i >= 0 and target < statics[i][1] and address not in forced:
                owner = ordered[bisect.bisect_right(ordered, address) - 1]
                if all(s.object != statics[i][2] for s in self.by_address[owner]):
                    del relocs[address]

        # Pointers in data: aligned words holding exactly the address of something named, or an aligned one inside
        # a variable whose size is known from symbols.txt.
        inside = {a + i for a, (_, _, size) in self.extra.items() if size and a >= self.rdata.va
                  for i in range(0, size, 4)}
        targets = exact | inside
        skip = [(a, a + data_size(n, self.xbe.read(a, 0x1000))) for a, n in self.names.items()
                if n.startswith(("??_C@", "__real@")) and self.rdata.va <= a < self.rdata.end] + self.raw
        skip.sort()
        begins = [a for a, _ in skip]
        # A table from symbols.txt can also point into the middle of a variable from there.
        firsts = [a for a, _ in sized]
        contains = lambda a: (j := bisect.bisect_right(firsts, a) - 1) >= 0 and a < sized[j][1]
        for section in (self.rdata, self.data):
            raw = self.xbe.read(section.va, section.raw_size & ~3)
            for i, (value,) in enumerate(struct.iter_unpack("<I", raw)):
                address = section.va + i * 4
                if low <= value < high and (value in targets or contains(address) and contains(value)) and \
                        not (value < self.rdata.va and looks_like_constant(value)):
                    j = bisect.bisect_right(begins, address) - 1
                    if j < 0 or address >= skip[j][1]:
                        relocs[address] = value
        return relocs

    def before_arrays(self, relocs):
        """{address of a pointer: addend} for code that indexes a static array from more than 0: `array[i - 1]` compiles
        to a pointer that lies before the array. symbols.txt marks those arrays with `from:`. Turn such pointers to the
        array; delink writes them without the addend. Without an index in the instruction, they are another variable's."""
        result = {}
        for address, target in relocs.items():
            if target in self.extra:
                continue  # exactly at another variable of symbols.txt
            array = next((a for a, size in self.first.items() if a - size <= target < a), None)
            if array is not None:
                modrm, sib = self.xbe.read(address - 2, 2)
                if modrm & 0xC7 == 4 and sib & 7 == 5:  # [index * scale + pointer]
                    result[address] = target - array
        for address, addend in result.items():
            relocs[address] -= addend
        return result

    def variable_at(self, target):
        """(name, object, offset) of the variable of symbols.txt with a known size that an address lies in."""
        if self.sized is None:
            self.sized = sorted((a, a + size, name, obj) for a, (name, obj, size) in self.extra.items() if size)
        i = bisect.bisect_right(self.sized, target, key=lambda v: v[0]) - 1
        if i < 0 or target >= self.sized[i][1]:
            return None
        begin, _, name, obj = self.sized[i]
        return name, obj.removesuffix(".obj"), target - begin

    def name_unnamed(self, relocs):
        """The map leaves static variables out. Name the ones code refers to after their address."""
        sized = sorted((a, a + size) for a, (_, _, size) in self.extra.items() if size)
        begins = [a for a, _ in sized]
        strings = sorted(a for a, n in self.names.items() if n.startswith("??_C@"))
        named = 0
        for target in set(relocs.values()):
            section = self.xbe.section_at(target)
            if target in self.names or section is None or section.executable and section not in (self.rdata, self.data):
                continue
            j = bisect.bisect_right(begins, target) - 1
            if j >= 0 and target < sized[j][1]:
                continue  # inside something with a known size: delink writes it as name + offset
            j = bisect.bisect_right(strings, target) - 1
            if j >= 0 and target - strings[j] < 0x1000:
                # Copying a string literal to an array reads it four bytes at a time.
                name = self.names[strings[j]]
                size = string_size(name, self.xbe.read(strings[j], 0x1000))
                if target < strings[j] + size:
                    self.partly_read[strings[j]] = (name, size)
                    continue
            self.names[target] = f"data_{target:08X}"
            named += 1
        return named

    def units(self):
        units = collections.defaultdict(dict)
        data_addresses = sorted(a for a, ss in self.by_address.items()
                                if any(not s.function for s in ss) and self.rdata.va <= a < self.data.end)
        data_end = dict(zip(data_addresses, data_addresses[1:]))
        skipped = 0

        def add(unit, name, entry):
            if name in units[unit]:
                name = f"{name}@{entry['address']:08X}"
            units[unit][name] = entry

        for address, symbols in self.by_address.items():
            names = {s.name for s in symbols}
            for s in symbols:
                if not self.ours(s) or s.name.startswith("??_E") and "??_G" + s.name[4:] in names:
                    continue  # ??_E is only another name for ??_G in classes without array new
                scope = "static" if s.static else "global"
                unit = f"{s.library or EXECUTABLE}/{s.object}"
                if s.function:
                    if address in self.functions:
                        add(unit, s.name, {"address": address, "size": self.functions[address], "scope": scope})
                    else:
                        skipped += 1
                    continue
                section = self.rdata if address < self.rdata.end else self.data
                end = min(data_end.get(address, section.end), section.end)
                if section is self.data and address < self.bss:
                    end = min(end, self.bss)
                size = data_size(s.name, self.xbe.read(address, end - address))
                if size:
                    kind = ".rdata" if section is self.rdata else ".data" if address < self.bss else ".bss"
                    add(unit, s.name, {"address": address, "size": size, "scope": scope, "section": kind})
        for address, (name, obj, size) in self.extra.items():
            unit = next((u for u in units if u.endswith("/" + obj)), None)
            if unit is None and address in self.by_address:
                continue  # a variable of another library: the size is there for references into it
            if unit is None:
                raise SystemExit(f"symbols.txt: {name}: no object named {obj}")
            if size:
                kind = (".rdata" if address < self.rdata.end else
                        ".data" if address < self.bss else ".bss")
                if name in units[unit]:  # known from the map: only the size is new
                    units[unit][name]["size"] = size
                else:
                    add(unit, name, {"address": address, "size": size, "scope": "static", "section": kind})
        return units, skipped

    def model(self, relocs):
        segments = []

        def segment(name, start, end, kind, write=False, execute=False):
            segments.append({"name": name, "start": start, "end": end, "perm_r": True, "perm_w": write,
                             "perm_x": execute, "class": kind, "bitness": 32})

        segment(".text", self.text.va, self.text.end, "CODE", execute=True)
        segment(".rdata", self.rdata.va, self.rdata.end, "CONST")
        segment(".data", self.data.va, self.bss, "DATA", write=True)
        segment(".bss", self.bss, self.data.end, "BSS", write=True)
        public = {s.address + self.delta for s in self.symbols if not s.static}
        return {
            "delink_ida_version": 1,
            "meta": {"arch": "x86", "procname": "metapc", "bits": 32, "endian": "little",
                     "image_base": self.xbe.base, "min_ea": self.text.va, "max_ea": self.data.end,
                     "filetype": "PE", "input_file": "halo2symbols.xbe"},
            "segments": segments,
            "functions": [{"start": a, "end": a + size, "name": self.names[a], "thunk": False, "lib": False,
                           "static": a not in public, "public": a in public, "thunk_target": None}
                          for a, size in sorted(self.functions.items())] +
                         [{"start": a, "end": a + 5, "name": self.names[t], "thunk": True, "lib": False, "static": False,
                           "public": True, "thunk_target": t} for a, t in sorted(self.jumps.items())] +
                         [{"start": a, "end": a + size, "name": name, "thunk": False, "lib": False,
                           "static": a not in public, "public": a in public, "thunk_target": None}
                          for a, name, size in sorted([(a, name, size) for a, (name, _, size) in self.extra.items() if size] +
                                                      [(a, *v) for a, v in self.partly_read.items()])],
            "names": [{"addr": a, "name": n, "public": a in public, "weak": False, "is_func": a in self.functions}
                      for a, n in sorted(self.names.items())],
            "relocations": [{"addr": a, "type": "OFF32", "size": 4, "target": t} for a, t in sorted(relocs.items())],
        }


def repair_jump_tables(path, repairs, checked, read):
    """delink disassembles jump tables too, and an entry can start like a call or jump (E8, E9). Drop the
    REL32 relocations that overlap a pointer and put back the pointers' addends. `checked` gives start and end of the tables
    that /RTCs puts after some functions: all their bytes come back, since delink also clears operands without a relocation."""
    data = bytearray(path.read_bytes())
    coff = Coff(path)
    repaired, changed = 0, False
    for index, section in enumerate(coff.sections):
        header = 20 + index * 40
        raw, relocs = struct.unpack_from("<2I", data, header + 20)
        pointers = {r[0] for r in section.relocations if r[2] == DIR32}
        dropped = set()
        for symbol in coff.symbols:
            if symbol and symbol.section == index + 1 and symbol.name in checked:
                first, end = checked[symbol.name]
                data[raw + symbol.value + first:raw + symbol.value + end] = read(symbol.name, first, end - first)
                for pointer in pointers:
                    if first <= pointer - symbol.value < end:
                        struct.pack_into("<I", data, raw + pointer, repairs[symbol.name](pointer - symbol.value))
                changed = True
        for i, (offset, symbol, kind) in enumerate(section.relocations):
            overlapped = [offset + d for d in range(-3, 4) if offset + d in pointers]
            if kind == REL32 and not overlapped and coff.symbols[symbol].name == "__except_list":
                dropped.add(i)  # nobody calls address 0: a far call (9A) inside a pointer, with zeros behind it
                continue
            if kind != REL32 or not overlapped and not checked:
                continue
            owner = max((s for s in coff.symbols if s and s.section == index + 1 and s.value <= offset
                         and s.name in repairs), key=lambda s: s.value, default=None)
            first, end = checked.get(owner.name, (0, 0)) if owner else (0, 0)
            in_table = first < offset - owner.value + 4 and offset - owner.value < end if owner else False
            if not overlapped and not in_table:
                continue
            for pointer in overlapped:
                struct.pack_into("<I", data, raw + pointer, repairs[owner.name](pointer - owner.value))
            dropped.add(i)
        if dropped:
            if section.flags & 0x01000000:
                raise RuntimeError(f"{path}: repairing a section with extended relocations is not supported")
            kept = [r for i, r in enumerate(section.relocations) if i not in dropped]
            for i, entry in enumerate(kept):
                struct.pack_into("<IIH", data, relocs + i * 10, *entry)
            struct.pack_into("<H", data, header + 32, len(kept))
            repaired += len(dropped)
    if repaired or changed:
        path.write_bytes(data)
    return repaired


def write_addends(path, addends):
    """addends: {(function, offset in it): addend} of pointers delink wrote without one."""
    data = bytearray(path.read_bytes())
    coff = Coff(path)
    places = {(s.name, offset): addend for (name, offset), addend in addends.items()
              for s in coff.symbols if s and s.name == name and s.section > 0}
    if len(places) != len(addends):
        raise RuntimeError(f"{path}: a function to correct is missing")
    for s in coff.symbols:
        for (name, offset), addend in places.items():
            if s and s.name == name and s.section > 0:
                raw, = struct.unpack_from("<I", data, 20 + (s.section - 1) * 40 + 20)
                struct.pack_into("<i", data, raw + s.value + offset, addend)
    path.write_bytes(data)


def aim_at_variables(path, targets):
    """targets: {(function, offset in it): (variable, addend)}. delink takes an address up to 0x1000 before the object's own
    data for an index into that data, even inside another object's variable. Aim such pointers at the variable."""
    coff, data = Coff(path), bytearray(path.read_bytes())
    table, count = struct.unpack_from("<II", data, 8)
    strings = bytearray(data[table + count * 18:])
    symbols, indices = bytearray(data[table:table + count * 18]), {}
    for i, s in enumerate(coff.symbols):
        if s and s.section == 0:
            indices.setdefault(s.name, i)
    functions = {s.name: s for s in coff.symbols if s and s.section > 0}
    for (function, offset), (variable, addend) in targets.items():
        s = functions[function]
        header = 20 + (s.section - 1) * 40
        raw, relocations = struct.unpack_from("<II", data, header + 20)
        at = next((i for i, r in enumerate(coff.sections[s.section - 1].relocations) if r[0] == s.value + offset), None)
        if at is None:
            continue  # the same bytes, but no pointer
        if variable not in indices:
            indices[variable] = len(symbols) // 18
            symbols += struct.pack("<IIIhHBB", 0, len(strings), 0, 0, 0, 2, 0)
            strings += variable.encode() + b"\0"
        struct.pack_into("<I", data, relocations + at * 10 + 4, indices[variable])
        struct.pack_into("<i", data, raw + s.value + offset, addend)
    struct.pack_into("<I", strings, 0, len(strings))
    struct.pack_into("<I", data, 12, len(symbols) // 18)
    path.write_bytes(data[:table] + symbols + strings)


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--xbe", type=Path, required=True)
    parser.add_argument("--map", type=Path, required=True)
    parser.add_argument("--symbols", type=Path, required=True, help="symbols.txt with hand-made names")
    parser.add_argument("--library", action="append", required=True, help="library to split (repeatable)")
    parser.add_argument("--delink", type=Path, required=True)
    parser.add_argument("--work", type=Path, required=True, help="directory for the intermediate files")
    parser.add_argument("--out", type=Path, required=True, help="directory for the objects")
    parser.add_argument("--jobs", type=int, default=None)
    parser.add_argument("--folded", action="store_true", help="the linker folded functions with the same code")
    parser.add_argument("--homes", type=Path, help="map of a version that is not folded, for the objects of static functions")
    parser.add_argument("--home-symbols", type=Path, help="symbols.txt of that version, for static functions its map lacks")
    args = parser.parse_args()

    xbe = load_executable(args.xbe)
    linker_map = LinkerMap(args.map)
    if args.homes:
        more = [(name, obj) for name, obj, size in load_extra_symbols(args.home_symbols).values() if size is None] if args.home_symbols else []
        linker_map.correct_homes(LinkerMap(args.homes), more + load_homes(args.symbols))
    splitter = Splitter(xbe, linker_map, load_extra_symbols(args.symbols), set(args.library),
                        load_constants(args.symbols), load_raw(args.symbols),
                        load_first_indices(args.symbols), load_outside(args.symbols))
    relocs = splitter.relocations(args.jobs)
    before = splitter.before_arrays(relocs)
    unnamed = splitter.name_unnamed(relocs)
    units, skipped = splitter.units()

    args.work.mkdir(parents=True, exist_ok=True)
    image, model, groups = args.work / "image.exe", args.work / "delink.json", args.work / "units.json"
    image.write_bytes(xbe.to_pe())
    model.write_text(json.dumps(splitter.model(relocs)))
    groups.write_text(json.dumps(units, indent=1, sort_keys=True))
    print(f"{len(units)} objects, {len(splitter.functions)} functions, {len(relocs)} absolute relocations, "
          f"{unnamed} unnamed data references, {skipped} symbols without code")

    args.out.mkdir(parents=True, exist_ok=True)
    subprocess.run([str(args.delink), "ida-split", str(model), str(image), "-o", str(args.out),
                    "--idapro", str(groups)], check=True)

    aliases = splitter.folded() if args.folded else {}
    (args.work / "folded.json").write_text(json.dumps(aliases, indent=0, sort_keys=True))
    repaired = aimed = 0
    places = sorted(relocs)
    inside = lambda e: places[bisect.bisect_left(places, e["address"]):bisect.bisect_left(places, e["address"] + e["size"])]
    for unit, entries in units.items():
        tabled, checked = {}, {}
        for name, e in entries.items():
            if "section" not in e and any(e["address"] <= relocs[a] < e["address"] + e["size"] for a in inside(e)):
                # Entries point into the function itself, so an addend is an offset from its start.
                tabled[name] = lambda offset, base=e["address"]: relocs[base + offset] - base
                # the table of /RTCs: a count and a pointer to what follows the pointer
                starts = [a - 4 for a in inside(e) if relocs[a] == a + 4]
                if starts:
                    checked[name] = starts[0] - e["address"], e["size"]
        if tabled:
            repaired += repair_jump_tables(args.out / unit, tabled, checked,
                                           lambda name, offset, size: xbe.read(entries[name]["address"] + offset, size))
        addends = {(name, a - e["address"]): addend for name, e in entries.items() if "section" not in e
                   for a, addend in before.items() if e["address"] <= a < e["address"] + e["size"]}
        if addends:
            write_addends(args.out / unit, addends)
        own = sorted(e["address"] for e in entries.values() if e.get("section") == ".data")
        targets = {}
        for name, e in entries.items():
            if "section" in e:
                continue
            for a in inside(e):
                place = relocs[a], unit.split("/")[-1]
                outside = (splitter.outside.get((*place, name, a - e["address"])) or splitter.outside.get((*place, name, None))
                           or splitter.outside.get((*place, None, None)))
                if outside:
                    targets[name, a - e["address"]] = outside
                    continue
                variable = splitter.variable_at(relocs[a]) if own and a not in before else None
                if variable and variable[1] + ".obj" != unit.split("/")[-1] and variable[2]:
                    i = bisect.bisect_right(own, relocs[a])
                    if i < len(own) and own[i] - relocs[a] <= 0x1000:
                        targets[name, a - e["address"]] = variable[0], variable[2]
        if targets:
            aim_at_variables(args.out / unit, targets)
            aimed += len(targets)
        folded.rewrite(args.out / unit, aliases)
    if aliases:
        print(f"{len(aliases)} names of folded functions")
    print(f"{aimed} pointers into variables just before an object's own data")
    print(f"{repaired} jump table entries repaired, {len(before)} pointers before arrays")


if __name__ == "__main__":
    sys.exit(main())
