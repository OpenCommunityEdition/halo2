#!/usr/bin/env python3
"""Run cl.exe and turn its /showIncludes output into a depfile for ninja.

usage: cl.py DEPFILE OBJECT SOURCE COMMAND...

cl.exe runs in versions/<build>/build/cl. The original was compiled two folders below its root as well: __FILE__ in the
headers reads ..\\..\\source\\... and ..\\..\\external_libraries\\..., and those strings have to match. For the second, bootstrap.py makes a
link to external_libraries in the folder of each version.
"""

import functools
import os
import re
import struct
import subprocess
import sys

import folded
from cl_cache import Cache

NOTE = "Note: including file:"
RARE_HANDLER = re.compile(rb"(?:\x6A\xFF\x64\xA1\0{4}|\x64\xA1\0{4}.{1,8}?\x6A\xFF)\x68$", re.S)
LABEL = re.compile(rb"\$[A-Za-z_]\w*\$\d+")


@functools.lru_cache(maxsize=None)
def listing(directory):
    return {name.lower(): name for name in os.listdir(directory)}


def on_disk(path):
    """The path with the case its files really have. Sources write xtl.h for XTL.h, and ninja would keep
    rebuilding for a header it cannot find."""
    if os.path.exists(path):
        return path
    found = ""
    for part in path.split("/"):
        candidate = os.path.join(found, part)
        if part != ".." and not os.path.exists(candidate):
            candidate = os.path.join(found, listing(found or ".").get(part.lower(), part))
        found = candidate
    return found


def link_names(path):
    """Make exception handlers and virtual tables comparable with the original's.

    A function with a C++ exception handler has `__ehhandler$name` in a section .text$x, which loads the address of
    a table the compiler calls $T958 or so. The linker merged that section into .text, and tools/split.py calls the
    table __ehfuncinfo$name. Do the same here.

    Virtual tables refer to the deleting destructor as ??_E, a weak external that stands for ??_G when nothing
    deletes arrays of the class. Refer to ??_G, as the linker did.

    With /Z7, the labels of goto and __asm are symbols, $cleanup$25724. objdiff would end the function there, so move
    them out of its section."""
    with open(path, "rb") as f:
        data = bytearray(f.read())
    sections, _, symbols, count, optional = struct.unpack_from("<H3IH", data, 2)
    strings = symbols + count * 18
    header = lambda section: 20 + optional + (section - 1) * 40

    def name(index):
        at = symbols + index * 18
        if data[at:at + 4] != b"\0\0\0\0":
            return bytes(data[at:at + 8]).rstrip(b"\0")
        start = strings + struct.unpack_from("<I", data, at + 4)[0]
        return bytes(data[start:data.index(b"\0", start)])

    renamed, aliases, functions, numbers = {}, {}, [], {}
    index = 0
    while index < count:
        at = symbols + index * 18
        value, section, _, _, aux = struct.unpack_from("<IhH2B", data, at + 8)
        if section > 0 and name(index).startswith(b"__ehhandler$"):
            relocations, _, relocation_count = struct.unpack_from("<2IH", data, header(section) + 24)
            for i in range(relocation_count):
                offset, target, _ = struct.unpack_from("<2IH", data, relocations + i * 10)
                if offset == value + 1 and name(target).startswith(b"$T"):  # mov eax, table
                    renamed[target] = b"__ehfuncinfo$" + name(index)[len(b"__ehhandler$"):]
        if data[at + 17] and data[at + 16] == 105 and name(index).startswith(b"??_E"):  # weak external
            aliases[index], = struct.unpack_from("<I", data, at + 18)
        kind, = struct.unpack_from("<H", data, at + 14)
        if section > 0 and LABEL.fullmatch(name(index)) and not kind:
            struct.pack_into("<h", data, at + 12, -2)  # IMAGE_SYM_DEBUG
        if section > 0 and kind == 0x20:
            functions.append((value, section, kind, name(index)))
            numbers[section, value] = index
        index += 1 + aux
    # Visual C++ 7.0 calls the handlers $L10503. A function that has one does this near its start, after setting up its frame if it has
    # one: `push -1; push handler; mov eax, fs:[0]`, or with the last one first.
    starts = {}
    for value, section, _, function in functions:
        starts.setdefault(section, []).append((value, function))
    for section in range(1, sections + 1):
        code, relocations, _, relocation_count = struct.unpack_from("<3IH", data, header(section) + 20)
        for i in range(relocation_count):
            offset, handler, _ = struct.unpack_from("<2IH", data, relocations + i * 10)
            if not name(handler).startswith(b"$L"):
                continue
            usual = data[code + offset - 3:code + offset] == b"\x6A\xFF\x68" and (
                data[code + offset + 4:code + offset + 6] == b"\x64\xA1" or data[code + offset - 9:code + offset - 7] == b"\x64\xA1")
            if not usual:
                # the two rare orders, when what is pushed is a handler: `mov eax, table; jmp ___CxxFrameHandler`; see handlers in split.py
                value, place = struct.unpack_from("<Ih", data, symbols + handler * 18 + 8)
                if place <= 0 or not RARE_HANDLER.search(data[code + max(0, offset - 20):code + offset]):
                    continue
                target = struct.unpack_from("<I", data, header(place) + 20)[0] + value
                if data[target:target + 6:5] != b"\xB8\xE9":
                    continue
            begin, function = max((f for f in starts.get(section, ()) if f[0] < offset), default=(0, None))
            if function and offset - begin <= 39:
                renamed[handler] = b"__ehhandler$" + function
                at = symbols + handler * 18
                value, place = struct.unpack_from("<Ih", data, at + 8)
                struct.pack_into("<H", data, at + 14, 0x20)  # a function
                tables, _, table_count = struct.unpack_from("<2IH", data, header(place) + 24)
                for j in range(table_count):
                    field, table, _ = struct.unpack_from("<2IH", data, tables + j * 10)
                    if field == value + 1:  # mov eax, table
                        renamed[table] = b"__ehfuncinfo$" + function
    for section in range(1, sections + 1):
        relocations, _, relocation_count = struct.unpack_from("<2IH", data, header(section) + 24)
        # A function with __try starts with `push -1; push table; push ___except_handler3`.
        for i in range(relocation_count - 1):
            offset, target, _, after, handler = struct.unpack_from("<2IH2I", data, relocations + i * 10)
            if after == offset + 5 and name(target).startswith(b"$T") and name(handler) == b"__except_handler3":
                function = max((v, n) for v, s, t, n in functions if s == section and v <= offset)[1]
                renamed[target] = b"__sehtable$" + function
        for i in range(relocation_count):
            target, = struct.unpack_from("<I", data, relocations + i * 10 + 4)
            target = aliases.get(target, target)
            struct.pack_into("<I", data, relocations + i * 10 + 4, target)
        # /RTC1 puts a table with the checked variables after the function, `lea edx, table`. Refer to it and to what it points to
        # by the function, as tools/split.py does.
        code, = struct.unpack_from("<I", data, header(section) + 20)
        places = [struct.unpack_from("<2I", data, relocations + i * 10) for i in range(relocation_count)]
        label = lambda target: struct.unpack_from("<Ih", data, symbols + target * 18 + 8) if name(target)[:2] in (b"$T", b"$L") else (0, 0)
        for table in {label(t)[0] for at, t in places if data[code + at - 2:code + at] == b"\x8D\x15" and label(t)[1] == section}:
            begin = max((v for v, s, _, _ in functions if s == section and v <= table), default=None)
            end = min((v for v, s, _, _ in functions if s == section and v > table), default=1 << 32)
            for i, (at, target) in enumerate(places):
                value, place = label(target)
                if begin is not None and place == section and (table <= at < end or value == table):
                    addend, = struct.unpack_from("<I", data, code + at)
                    struct.pack_into("<I", data, code + at, addend + value - begin)
                    struct.pack_into("<I", data, relocations + i * 10 + 4, numbers[section, begin])
        # A catch block returns where to go on: `mov eax, label; ret`. Refer to that by the function too. The labels can be functions themselves.
        for i, (at, target) in enumerate(places):
            value, place = label(target)
            begin = max((v for v, s, _, n in functions if s == section and v <= value and not n.startswith(b"$L")), default=None)
            if data[code + at - 1] == 0xB8 and data[code + at + 4] == 0xC3 and place == section and begin is not None:
                addend, = struct.unpack_from("<I", data, code + at)
                struct.pack_into("<I", data, code + at, addend + value - begin)
                struct.pack_into("<I", data, relocations + i * 10 + 4, numbers[section, begin])
        # A `switch` ends its function with tables, of addresses or of bytes: mov cl, [eax + table] or movzx. The compiler fills them up to
        # 16 bytes, and what objdiff makes of that depends on the table. tools/split.py leaves it out, so do it here too.
        size, code = struct.unpack_from("<2I", data, header(section) + 16)
        full = data[code:code + size]
        used = len(full.rstrip(b"\x90"))
        if 0 < size - used < 16 and any(label(target)[1] == section and (
                at + 4 == used or full[at - 2] in (0x8A, 0xB6) and 0x80 <= full[at - 1] < 0xC0) for at, target in places):
            struct.pack_into("<I", data, header(section) + 16, used)
        if data[header(section):header(section) + 6] == b".text$":  # $x: handlers, $yd: destructors of statics
            data[header(section):header(section) + 8] = b".text\0\0\0"
        if data[header(section):header(section) + 6] == b"ATL$__":  # atlbase.h tells the linker /merge:ATL=.rdata
            data[header(section):header(section) + 8] = b".rdata\0\0"
    for index, new in renamed.items():
        struct.pack_into("<2I", data, symbols + index * 18, 0, len(data) - strings)
        data += new + b"\0"
    struct.pack_into("<I", data, strings, len(data) - strings)
    with open(path, "wb") as f:
        f.write(data)


def folded_names(path):
    """The list split.py wrote for the version this object belongs to: build/<version>/obj/... or $HALO2_FOLDED."""
    return os.environ.get("HALO2_FOLDED") or os.path.join(*path.replace("\\", "/").split("/")[:2], "split", "folded.json")


def write_depfile(depfile, obj, source, headers):
    escape = lambda p: p.replace("\\", "/").replace(" ", "\\ ")
    with open(depfile, "w", encoding="utf-8") as f:
        f.write(f"{escape(obj)}: " + " \\\n  ".join(escape(h) for h in [source] + headers) + "\n")


def mark_padding(path):
    """Visual C++ 2005 fills the space between the functions of a section with int3. objdiff counts that to the function in front, which the
    original's objects do not: put a symbol where the filling begins."""
    with open(path, "rb") as f:
        data = bytearray(f.read())
    sections, _, symbols, count, optional = struct.unpack_from("<H3IH", data, 2)
    starts, index = {}, 0
    while index < count:
        value, section, kind, _, aux = struct.unpack_from("<IhH2B", data, symbols + index * 18 + 8)
        if section > 0 and kind == 0x20:
            starts.setdefault(section, set()).add(value)
        index += 1 + aux
    added = bytearray()
    for section, values in starts.items():
        size, raw = struct.unpack_from("<2I", data, 20 + optional + (section - 1) * 40 + 16)
        ends = sorted(values)[1:] + [size]
        for begin, end in zip(sorted(values), ends):
            place = end
            while place > begin and data[raw + place - 1] == 0xCC:
                place -= 1
            if begin < place < end:
                added += struct.pack("<8sIhH2B", b"$pad", place, section, 0, 3, 0)
    if added:
        strings = symbols + count * 18
        data[strings:strings] = added
        struct.pack_into("<I", data, 12, count + len(added) // 18)
        with open(path, "wb") as f:
            f.write(data)


def main():
    depfile, obj, source, *command = sys.argv[1:]
    own = re.match(r"versions/[^/]+/(?=source/)", source)
    CWD = os.path.join(os.environ.get("HALO2_FOLDER", own[0] if own else ""), "build", "cl")
    os.makedirs(CWD, exist_ok=True)
    cache = Cache(source, command)
    kept = cache.load(obj)
    if kept:
        headers, messages = kept
        folded.rewrite(obj, folded.load(folded_names(obj)))
        for message in messages:
            print(message)
        write_depfile(depfile, obj, source, headers)
        return 0
    inside = lambda path: os.path.relpath(path, CWD).replace("/", "\\")
    result = subprocess.run(command + ["/showIncludes", "/c", inside(source), f"/Fo{inside(obj)}"], cwd=CWD,
                            stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
    headers, messages = [], []
    for line in result.stdout.decode("latin1").splitlines():
        if line.startswith(NOTE):
            path = line[len(NOTE):].strip().replace("\\", "/")
            if os.name != "nt" and path[1:3] == ":/":
                path = path[2:]  # wibo and Wine show Unix paths on drive Z:
            path = os.path.relpath(os.path.join(CWD, path)).replace(os.sep, "/")
            path = on_disk(re.sub(r"^versions/[^/]+/(?=external_libraries/)", "", path))
            if path not in headers:
                headers.append(path)
        elif line.strip() != os.path.basename(source):
            print(line)
            messages.append(line)
    if result.returncode == 0:
        link_names(obj)
        if any("vc80sp1-" in part for part in command):
            mark_padding(obj)
        cache.save(obj, headers, messages)
        folded.rewrite(obj, folded.load(folded_names(obj)))
        write_depfile(depfile, obj, source, headers)
    return result.returncode


if __name__ == "__main__":
    sys.exit(main())
