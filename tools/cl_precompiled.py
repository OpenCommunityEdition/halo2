#!/usr/bin/env python3
"""tools/cl.py for files that make or read a precompiled header (/Yc or /Yu in their flags in config.json).

usage: cl_precompiled.py DEPFILE OBJECT SOURCE COMMAND...

/Fp names the .pch that an object with /Yu reads and one with /Yc writes, with a list of its headers beside it (.pch.txt). Without /Fp the
object makes its own and deletes it again.

The compiler takes the inline functions of a header that is read with /Yu where they are first needed, not in front of the file's own,
and inlines more of them. So this changes the code.
"""

import hashlib
import os
import re
import subprocess
import sys
from pathlib import Path

import cl
import folded
from cl_cache import Cache


def run(command, source, output, folder, making):
    """Compile in this folder. Returns the exit code, the headers and the messages, which are printed, too."""
    inside = lambda path: os.path.relpath(path, folder).replace("/", "\\")
    env = dict(os.environ)
    if making and os.name != "nt":
        # wibo lacks a function of advapi32.dll that writing a precompiled header needs: bootstrap.py puts one here.
        dll = str(Path(__file__).absolute().parents[1] / "build/precompiled")
        env["WIBO_PATH"] = os.pathsep.join(filter(None, [dll, env.get("WIBO_PATH")]))
    result = subprocess.run(command + ["/showIncludes", "/c", inside(source), f"/Fo{inside(output)}"], cwd=folder, env=env,
                            stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
    headers, messages = [], []
    for line in result.stdout.decode("latin1").splitlines():
        if line.startswith(cl.NOTE):
            path = line[len(cl.NOTE):].strip().replace("\\", "/")
            if os.name != "nt" and path[1:3] == ":/":
                path = path[2:]  # wibo and Wine show Unix paths on drive Z:
            path = os.path.relpath(os.path.join(folder, path)).replace(os.sep, "/")
            path = cl.on_disk(re.sub(r"^versions/[^/]+/(?=external_libraries/)", "", path))
            if path not in headers:
                headers.append(path)
        elif line.strip() != os.path.basename(source):
            print(line)
            messages.append(line)
    return result.returncode, headers, messages


def make(command, header, place, pch, folder):
    """Write the precompiled header. `place` is the folder where a header without a path is found. Returns the exit code and its headers."""
    stub, obj = f"{pch}.cpp", f"{pch}.obj"
    Path(stub).write_text(f'#include "{header}"\n')
    inside = lambda path: os.path.relpath(path, folder).replace("/", "\\")
    flags = [c for c in command if not c.startswith(("/Yu", "/Fp"))]
    code, headers, _ = run(flags + [f"/I{inside(place)}", f"/Yc{header}", f"/Fp{inside(pch)}"], stub, obj, folder, True)
    for path in (stub, obj):
        Path(path).unlink(missing_ok=True)
    if code:
        print(f"{pch}: the precompiled header cannot be written (code {code})")
        Path(pch).unlink(missing_ok=True)
    return code, headers


def main():
    depfile, output, source, *command = sys.argv[1:]
    own = re.match(r"versions/[^/]+/(?=source/)", source)
    folder = os.path.join(os.environ.get("HALO2_FOLDER", own[0] if own else ""), "build", "cl")
    os.makedirs(folder, exist_ok=True)
    os.makedirs(os.path.dirname(output) or ".", exist_ok=True)
    header = next((c[3:] for c in command if c.startswith("/Yu")), None)
    given = next((c[3:] for c in command if c.startswith("/Fp")), None)
    path = given and os.path.normpath(os.path.join(folder, given.replace("\\", "/")))
    command = [c for c in command if not c.startswith("/Fp")]
    # The kept object belongs to this script, too, and to the headers in the precompiled one, not to where that is.
    cache = Cache(source, command + [hashlib.md5(Path(__file__).read_bytes()).hexdigest()])
    kept = None if given and not header else cache.load(output)  # a file that writes the .pch has to run
    if kept:
        headers, messages = kept
        for message in messages:
            print(message)
    else:
        pch, inner = f"{output}.pch", []
        if given and header:
            inner = Path(f"{path}.txt").read_text(encoding="utf-8").splitlines()
        elif header:
            code, inner = make(command, header, os.path.dirname(source), pch, folder)
            if code:
                return code
        if given and not header:
            os.makedirs(os.path.dirname(path), exist_ok=True)
        used = given or os.path.relpath(pch, folder).replace("/", "\\")
        code, headers, messages = run(command + [f"/Fp{used}"], source, output, folder, not header)
        Path(pch).unlink(missing_ok=True)
        if code:
            return code
        headers += [h for h in inner if h not in headers]
        if given and not header:
            # What the header includes comes before the file's own headers; one too many in the list does no harm.
            Path(f"{path}.txt").write_text("\n".join(headers), encoding="utf-8")
        cl.link_names(output)
        cache.save(output, headers, messages)
    folded.rewrite(output, folded.load(cl.folded_names(output)))
    cl.write_depfile(depfile, output, source, headers)
    return 0


if __name__ == "__main__":
    sys.exit(main())
