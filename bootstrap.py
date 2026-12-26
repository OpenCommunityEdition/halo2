#!/usr/bin/env python3
"""Set up the decomp: get the tools, split the original binaries, write build.ninja and objdiff.json.

Every folder in config/ is one version of the game, with a short name in its config.json ("symbols", "profile"). Versions
whose original files are not there are left out.

Run it again after adding a source file or editing anything in config/. A split is only redone when one of its inputs
changed.
"""

import argparse
import functools
import hashlib
import json
import os
import re
import shlex
import shutil
import subprocess
import sys
import tarfile
import tempfile
import urllib.request
import zipfile
from pathlib import Path

ROOT = Path(__file__).resolve().parent
DEFAULT = "symbols"
TOOLS_DIR = Path("build/tools")
XDK_DIR = Path("external_libraries/xdk/xbox")
HAVOK_DIR = Path("external_libraries/havok2")
ROCKALL_DIR = Path("external_libraries/rockall")
ATLMFC_DIR = Path("external_libraries/atlmfc")
HAVOK_VERSION = (2, 3, 0)

WINDOWS = os.name == "nt"
GITHUB = "https://github.com"
DELINK = "HaydnTrigg/delink/releases/download/v0.20.0"
OBJDIFF = "encounter/objdiff/releases/download/v3.8.3"
TOOLS = {
    "delink": (f"{GITHUB}/{DELINK}/delink-windows-x86_64.exe",
               "32f0d346b72a2e0ede3a8b1562365c2b4380f6f2993bc072cc4fabec8c16191e") if WINDOWS else
              (f"{GITHUB}/{DELINK}/delink-linux-x86_64",
               "ef0b1f394de236b63dd3ac7cc00daae3366385d50bf3cd19b3b74f32cd94958a"),
    "objdiff-cli": (f"{GITHUB}/{OBJDIFF}/objdiff-cli-windows-x86_64.exe",
                    "dd12dfb5e9e94a7f6c949a37e1815963cf2cffe4c87b4999b7ebc8c15b398a1f") if WINDOWS else
                   (f"{GITHUB}/{OBJDIFF}/objdiff-cli-linux-x86_64",
                    "e823ae932a56c68dcd86b68d12f2268c953e0c027402162c8a6dfa6a00d65008"),
}
if not WINDOWS:
    # Runs cl.exe without Wine.
    TOOLS["wibo"] = (f"{GITHUB}/decompals/wibo/releases/download/1.3.0/wibo-i686",
                     "0c84510f18d3236771d31865900b3cf99911541f1c2cda2895f9be287cabe191")

DEFAULT_COMPILER = "13.10.3077"
COMPILERS = {  # version of cl: its folder in build/compilers, URL, SHA-256. `compiler` in config.json chooses one.
    # Called msvc7.0, but it is Visual C++ .NET 2003, byte for byte the compiler of Xbox SDK 5849.
    "13.10.3077": ("vc71-13.10.3077", f"{GITHUB}/OmniBlade/decomp.me/releases/download/msvcwin9x/msvc7.0.tar.gz",
                   "49eba7f9f72644f6f872a4176baeac544e8b5dfb2be1f47bb4d439b1136ffeac"),
    # Visual C++ .NET 2002. Its c1xx.dll and c2.dll are those of Xbox SDK 4627 and 5344.
    "13.00.9466": ("vc70-13.00.9466", "https://archive.org/download/compiler-microsoft-visual-c-cl-7.0-win32/msvc7.0.tar.gz",
                   "9b995af7ff4b31f7d8cc91194f54e21a0a07ff6be360a94e9aa3686649b3f072"),
    # Visual C++ 2005 with Service Pack 1: the compiler of Halo 2 Vista. At the end of a catch block it stores the state, the one without does not.
    "14.00.50727.762": ("vc80sp1-14.00.50727.762", "https://archive.org/download/compiler-microsoft-visual-c-cl-8.0sp1-win32/"
                        "0d6f444cfc120e4e62a092726844fa310c74b1bc.zip", "216e5de0ef91b32147b4f58652c4f68aa64f47503b8219e3bb8a1bce99837a26"),
    # The same without the service pack: Halo 2 Vista was compiled with these headers, MFC and ATL 8.0 and the Platform SDK.
    "14.00.50727.42": ("vc80-14.00.50727.42", "https://archive.org/download/compiler-microsoft-visual-c-cl-8.0-win32/"
                       "d6c4aa208c8345c78a9f68ba6ef911ee94c6a6e1.zip", "51c33ecf8a340f39b97ee722e35634a064fc72ca7c246d7d5b307e80e1981def"),
}
# The folders of headers in a package that has more than `include`
HEADER_FOLDERS = {"14.00.50727.42": ["include", "atlmfc/include", "platformsdk/include"]}


def load_json(path):
    """JSON with // comments on their own lines."""
    return json.loads(re.sub(r"^\s*//.*$", "", path.read_text(encoding="utf-8"), flags=re.MULTILINE))


def versions():
    """{short name: folder in config/}, the default first."""
    found = {load_json(path)["name"]: path.parent.name for path in sorted((ROOT / "config").glob("*/config.json"))}
    return dict(sorted(found.items(), key=lambda item: item[0] != DEFAULT))


def folder_of(text):
    """`versions/02.09.27.09809/`, the folder of the first source file in a path or a list."""
    m = re.search(r"versions/[^/\"]+/(?=source/)", text)
    return m[0] if m else ""


def select(name):
    """Make the paths below those of one version."""
    global VERSION, CONFIG_ID, CONFIG_DIR, ORIG_DIR, BUILD_DIR, SPLIT_DIR, TARGET_DIR, OBJECT_DIR, GENERATED_DIR, SOURCE_DIR
    known = versions()
    if name not in known:
        raise SystemExit(f"no version {name!r}, only {', '.join(known)}")
    VERSION, CONFIG_ID = name, known[name]
    CONFIG_DIR = Path("config") / CONFIG_ID
    ORIG_DIR = Path("orig") / CONFIG_ID
    BUILD_DIR = Path("build") / CONFIG_ID
    SPLIT_DIR = BUILD_DIR / "split"
    TARGET_DIR = BUILD_DIR / "target"
    OBJECT_DIR = BUILD_DIR / "obj"
    GENERATED_DIR = BUILD_DIR / "generated"
    SOURCE_DIR = Path(folder_of((CONFIG_DIR / "objects.json").read_text(encoding="utf-8"))) / "source"


# The tools work on this version. Their option -v changes it.
select(os.environ.get("HALO2_VERSION", DEFAULT))


def original(config, extension):
    """An original file. `map` in config.json gives the linker map's name when it is not that of the executable. A program that
    came without one has a map.txt in its config folder instead, which tools/rebuild_map.py wrote."""
    if extension == "map" and "map" not in config["sha256"]:
        return CONFIG_DIR / "map.txt"
    return ORIG_DIR / f"{config.get(extension, config['executable'])}.{extension}"


def executable(config):
    return original(config, "exe" if "exe" in config["sha256"] else "xbe")


def sha256(path):
    with open(path, "rb") as f:
        return hashlib.file_digest(f, "sha256").hexdigest()


def download(url, dest, expected):
    if dest.exists() and sha256(dest) == expected:
        return
    print(f"Downloading {url}")
    dest.parent.mkdir(parents=True, exist_ok=True)
    partial = dest.with_name(dest.name + ".part")
    with urllib.request.urlopen(url) as response, open(partial, "wb") as f:
        shutil.copyfileobj(response, f)
    if (actual := sha256(partial)) != expected:
        partial.unlink()
        raise SystemExit(f"{url}: SHA-256 is {actual}, expected {expected}")
    partial.replace(dest)


def tool(name):
    return TOOLS_DIR / (name + (".exe" if WINDOWS else ""))


def get_tools():
    for name, (url, digest) in TOOLS.items():
        download(url, tool(name), digest)
        tool(name).chmod(0o755)


def get_compiler(version):
    name, url, digest = COMPILERS[version]
    folder = Path("build/compilers") / name
    if not (folder / "bin/cl.exe").exists():
        archive = Path("build/downloads") / f"{name}{'.zip' if url.endswith('.zip') else '.tar.gz'}"
        download(url, archive, digest)
        folder.mkdir(parents=True, exist_ok=True)
        if archive.suffix == ".zip":
            with zipfile.ZipFile(archive) as files:
                for member in files.infolist():  # everything is in one folder; what links programs is not needed
                    path = member.filename.lower().partition("/")[2]
                    if member.is_dir() or not re.match(r"bin/|include/|atlmfc/(include|src)/|platformsdk/include/", path):
                        continue
                    if ".." in path.split("/"):
                        raise SystemExit(f"{archive}: {member.filename}")
                    (folder / path).parent.mkdir(parents=True, exist_ok=True)
                    (folder / path).write_bytes(files.read(member))
            return
        with tarfile.open(archive) as tar:
            members = tar.getmembers()
            for member in members:
                member.name = member.name.lower()
            tar.extractall(folder, members=members, filter="data")


# What wibo's own DLLs lack for cl.exe: tools/NAME.c and the names it exports
WIBO_DLLS = {
    "ole32": ["CLSIDFromString=_CLSIDFromString@8", "StringFromGUID2=_StringFromGUID2@12"],
    "advapi32": ["CryptAcquireContextA=_CryptAcquireContextA@20", "CryptGenRandom=_CryptGenRandom@12",
                 "CryptReleaseContext=_CryptReleaseContext@8"],
}


def make_dlls(version):
    """Give the compiler the functions it needs for the headers of MFC and ATL and for precompiled headers, where wibo runs it."""
    bin_ = ROOT / "build/compilers" / COMPILERS[version][0] / "bin"
    if WINDOWS:
        return
    for name, exports in WIBO_DLLS.items():
        # The linker of 7.1 cannot make the second one under wibo. Only precompiled headers need it.
        # That of 2005 uses more of it than this has, and gets along with wibo's own.
        if (bin_ / f"{name}.dll").exists() or version in (DEFAULT_COMPILER, "14.00.50727.42", "14.00.50727.762") and name == "advapi32":
            continue
        with tempfile.TemporaryDirectory(dir="build") as temp:
            shutil.copyfile(f"tools/{name}.c", Path(temp) / f"{name}.c")
            for command in (["cl.exe", "/nologo", "/O1", "/c", f"{name}.c"],
                            ["link.exe", "/NOLOGO", "/DLL", "/NOENTRY", "/NODEFAULTLIB", *(f"/EXPORT:{e}" for e in exports),
                             f"/OUT:{name}.dll", f"{name}.obj"]):
                subprocess.run([ROOT / tool("wibo"), bin_ / command[0], *command[1:]], cwd=temp, check=True, stdout=subprocess.DEVNULL)
            (Path(temp) / f"{name}.dll").replace(bin_ / f"{name}.dll")


PRECOMPILED_DIR = Path("build/precompiled")


@functools.lru_cache(maxsize=None)
def precompiled_headers(bin_):
    """Whether the compiler in this folder can write a precompiled header. wibo lacks a function for that: compile tools/advapi32.c. The DLL
    gets a folder of its own, which tools/cl_precompiled.py names to wibo."""
    if WINDOWS or (ROOT / PRECOMPILED_DIR / "advapi32.dll").exists():
        return True
    try:
        (ROOT / PRECOMPILED_DIR).mkdir(parents=True, exist_ok=True)
        with tempfile.TemporaryDirectory(dir=ROOT / PRECOMPILED_DIR) as temp:
            shutil.copyfile(ROOT / "tools/advapi32.c", Path(temp) / "advapi32.c")
            # The linker of 7.1 starts a second program, which would load the unfinished DLL if it were beside it.
            (Path(temp) / "dll").mkdir()
            for command in (["cl.exe", "/nologo", "/O1", "/c", "advapi32.c"],
                            ["link.exe", "/NOLOGO", "/DLL", "/NOENTRY", "/NODEFAULTLIB", *(f"/EXPORT:{e}" for e in WIBO_DLLS["advapi32"]),
                             "/OUT:dll\\advapi32.dll", "advapi32.obj"]):
                subprocess.run([ROOT / tool("wibo"), ROOT / bin_ / command[0], *command[1:]], cwd=temp, check=True, stdout=subprocess.DEVNULL)
            (Path(temp) / "dll/advapi32.dll").replace(ROOT / PRECOMPILED_DIR / "advapi32.dll")
        return True
    except (OSError, subprocess.CalledProcessError) as error:
        print(f"Warning: {PRECOMPILED_DIR}/advapi32.dll cannot be made ({error}). Files with a precompiled header are compiled without it: they "
              "build, but some functions do not match.")
        return False


def get_originals(config, source):
    """Whether the original files of this version are there. `source` is a folder to copy them from."""
    names = {original(config, extension): digest for extension, digest in config["sha256"].items()}
    for path, digest in names.items():
        if source and not (path.exists() and sha256(path) == digest) and (source / path.name).exists():
            if sha256(source / path.name) == digest:
                path.parent.mkdir(parents=True, exist_ok=True)
                shutil.copyfile(source / path.name, path)
        if path.exists() and sha256(path) != digest:
            raise SystemExit(f"{path} is not the file of {config['title']} (SHA-256 mismatch)")
    missing = [path for path in names if not path.exists()]
    if missing:
        print(f"{VERSION}: left out, because {missing[0]} is missing. Copy it there, or pass --orig with the folder\n"
              f"  of the build: {config['title']}")
    return not missing


def check_havok():
    """Havok is optional, but the files that use it do not compile without it."""
    header = HAVOK_DIR / "sdk/include/hkbase/config/hkConfigVersion.h"
    if not header.exists():
        print(f"NOTE: no Havok SDK. Files that use Havok need version 2.3.0 in {HAVOK_DIR.as_posix()}, so that\n"
              f"      {header.as_posix()} exists. See docs/setup.md.")
        return
    text = header.read_text(encoding="latin1")
    version = tuple(int(re.search(rf"HAVOK_SDK_VERSION_{part}\s+(\w+)", text)[1], 0)
                    for part in ("MAJOR", "MINOR", "POINT"))
    if version != HAVOK_VERSION:
        raise SystemExit(f"{HAVOK_DIR.as_posix()} is Havok {'.'.join(map(str, version))}, but Halo 2 uses 2.3.0")


def check_rockall():
    """The heap library is only needed by memory/rockall_heap.cpp."""
    header = ROCKALL_DIR / "interface/rockallbackend.hpp"
    if not header.exists():
        print(f"NOTE: no Rockall library. memory/rockall_heap.cpp needs it in {ROCKALL_DIR.as_posix()}, so that\n"
              f"      {header.as_posix()} exists. See external_libraries/README.md.")


def check_atlmfc():
    """MFC 7.0 and ATL 7.0 are only needed by the Windows programs' own objects."""
    header = ATLMFC_DIR / "include/afxver_.h"
    if not header.exists():
        print(f"NOTE: no MFC and ATL. guerilla's own files need version 7.0 in {ATLMFC_DIR.as_posix()}, so that\n"
              f"      {header.as_posix()} exists. See docs/setup.md.")
    elif not re.search(r"#define\s+_MFC_VER\s+0x0700\b", header.read_text(encoding="latin1")):
        raise SystemExit(f"{ATLMFC_DIR.as_posix()} is not MFC 7.0, the version of Visual Studio .NET 2002")


def check_xdk():
    """The Xbox SDK is optional, but the files that include Xbox headers do not compile without it."""
    header = find_file(XDK_DIR / "include", "xtl.h")
    if header is None:
        print(f"NOTE: no Xbox SDK. Files that include Xbox headers need version 5849 in\n"
              f"      {XDK_DIR.as_posix()}, so that {XDK_DIR.as_posix()}/include/xtl.h exists. See docs/setup.md.")
    elif not re.search(r"#define\s+_XTL_VER\s+5849\b", header.read_text(encoding="latin1")):
        raise SystemExit(f"{XDK_DIR.as_posix()} is not Xbox SDK 5849, the version Halo 2 uses")


def homes_of(config):
    """(map, symbols.txt) of a version whose map knows the objects of folded functions."""
    if "homes" not in config:
        return None, None
    return next((ORIG_DIR.parent / config["homes"]).glob("*.map"), None), CONFIG_DIR.parent / config["homes"] / "symbols.txt"


def split_state(config):
    """What a split depends on."""
    homes, home_symbols = homes_of(config)
    xbe, linker_map, symbols = executable(config), original(config, "map"), CONFIG_DIR / "symbols.txt"
    inputs = [xbe, linker_map, symbols, tool("delink"), *([homes, home_symbols] if homes else [])] + \
             [Path("tools") / n for n in ("split.py", "xbe.py", "linker_map.py", "statics.py", "coff.py", "folded.py")]
    return "\n".join([sha256(p) for p in inputs] + config["libraries"])


def split(config, force):
    xbe, linker_map, symbols = executable(config), original(config, "map"), CONFIG_DIR / "symbols.txt"
    homes, home_symbols = homes_of(config)
    stamp, state = SPLIT_DIR / "stamp", split_state(config)
    if not force and stamp.exists() and stamp.read_text() == state:
        print(f"{VERSION}: the split is up to date")
        return
    stamp.unlink(missing_ok=True)
    new = TARGET_DIR.with_name("target.new")  # the old objects stay usable until the new ones are checked
    shutil.rmtree(new, ignore_errors=True)
    command = [sys.executable, "tools/split.py", "--xbe", xbe, "--map", linker_map, "--symbols", symbols,
               "--delink", tool("delink"), "--work", SPLIT_DIR, "--out", new]
    for library in config["libraries"]:
        command += ["--library", library]
    if config.get("folded"):
        command.append("--folded")
    if homes:
        command += ["--homes", homes, "--home-symbols", home_symbols]
    subprocess.run(command, check=True, env={**os.environ, "RUST_LOG": "warn"})
    subprocess.run([sys.executable, "tools/verify_split.py", "--xbe", xbe, "--work", SPLIT_DIR,
                    "--out", new], check=True)
    old = TARGET_DIR.with_name("target.old")
    shutil.rmtree(old, ignore_errors=True)
    if TARGET_DIR.exists():
        TARGET_DIR.rename(old)
    new.rename(TARGET_DIR)
    shutil.rmtree(old, ignore_errors=True)
    stamp.write_text(state)


def extract(config):
    """Game data that is part of the code, such as a font, is not in the repository: take it from the executable."""
    units = load_json(SPLIT_DIR / "units.json")
    addresses = {name: entry["address"] for symbols in units.values() for name, entry in symbols.items()}
    sys.path.insert(0, str(ROOT / "tools"))
    from xbe import load as load_executable
    xbe = load_executable(executable(config))
    GENERATED_DIR.mkdir(parents=True, exist_ok=True)
    for name, entry in config["extracted_data"].items():
        data = xbe.read(addresses[entry["symbol"]], int(entry["size"], 0))
        width = {"byte": 1, "word": 2, "long": 4}[entry.get("type", "byte")]
        values = [int.from_bytes(data[i:i + width], "little") for i in range(0, len(data), width)]
        text = "".join("\t" + " ".join(f"0x{v:0{width * 2}X}," for v in values[i:i + 16]) + "\n" for i in range(0, len(values), 16))
        path = GENERATED_DIR / name
        if not path.exists() or path.read_text() != text:
            path.write_text(text, newline="\n")


def flags_for(config, name):
    entry = config["cflags"][name]
    flags = (flags_for(config, entry["base"]) if "base" in entry else []) + entry["flags"]
    return flags


def cflags_of(config, library, source):
    """The name of the flags a source file is built with."""
    paths = [p for p in config["source_cflags"] if source.startswith(p)]
    return config["source_cflags"][max(paths, key=len)] if paths else library["cflags"]


def version_of(source):
    """The version a source file belongs to. Several can share a folder: then the selected one, if it is among them."""
    folder = folder_of(Path(os.path.relpath(source, ROOT)).as_posix()) if source else ""
    if folder and folder != folder_of(SOURCE_DIR.as_posix() + "/"):
        for version, config_id in versions().items():
            if f'"{folder}source/' in (ROOT / "config" / config_id / "objects.json").read_text(encoding="utf-8"):
                return version
    return VERSION


def source_path(name):
    """The path of a source file from the root of the repository. It can be given without the folder of the version, as in
    math/real_math.cpp: that is the file of the selected version."""
    path = Path(os.path.relpath(name, ROOT)).as_posix()
    if (ROOT / path).exists():
        return path
    short = (SOURCE_DIR / name.replace("\\", "/").removeprefix("source/")).as_posix()
    known = f'"{short}"' in (ROOT / CONFIG_DIR / "objects.json").read_text(encoding="utf-8")  # also without a source file yet
    return short if known or (ROOT / short).exists() else path


def include(path, folder=""):
    """An include flag as seen from build/cl in the folder of a version, where tools/cl.py runs the compiler."""
    return "/I" + "..\\" * (2 + folder.count("/")) + path.as_posix().replace("/", "\\")


def includes_for(folder=""):
    generated = [BUILD_DIR] if load_json(CONFIG_DIR / "config.json")["extracted_data"] else []
    headers = compiler()[1]
    paths = [HAVOK_DIR / "sdk/include", ROCKALL_DIR, *generated, *headers]
    if compiler_version() in HAVOK_CHANGES:
        paths.insert(0, Path("build/generated") / f"havok_{COMPILERS[compiler_version()][0]}")
    if headers != [XDK_DIR / "include"]:
        paths.append(XDK_DIR.parent / "include")  # the SDK's headers for Windows programs that talk to an Xbox, such as xboxdbg.h
    return [include(p, "" if p.parts[0] == "external_libraries" else folder) for p in paths]


# Where Havok's headers do not compile with a newer compiler: (header, text, text instead). The changed copies go to build/generated.
HAVOK_CHANGES = {"14.00.50727.762": [("hkbase/memory/hkMemory.h", "char* HK_ALIGNED_VARIABLE(m_current, 16);", "HK_ALIGNED_VARIABLE(char* m_current, 16);")]}


def change_havok(version):
    for header, old, new in HAVOK_CHANGES.get(version, ()):
        source = HAVOK_DIR / "sdk/include" / header
        if source.exists():
            text = source.read_text(encoding="latin1")
            if old not in text:
                raise SystemExit(f"{source}: this is not the expected version of Havok")
            path = Path("build/generated") / f"havok_{COMPILERS[version][0]}" / header
            path.parent.mkdir(parents=True, exist_ok=True)
            if not path.exists() or path.read_text(encoding="latin1") != text.replace(old, new):
                path.write_text(text.replace(old, new), encoding="latin1")


def link_libraries(folder):
    """Make external_libraries visible in the folder of a version. Havok's assertions contain __FILE__, which was
    ..\\..\\external_libraries\\havok2\\... in the original, as seen from build\\cl."""
    link = ROOT / folder / "external_libraries"
    if link.exists():
        return
    if WINDOWS:
        import _winapi
        _winapi.CreateJunction(str(ROOT / "external_libraries"), str(link))  # needs no administrator, unlike a symbolic link
    else:
        link.symlink_to("../../external_libraries", target_is_directory=True)


def find_file(directory, name):
    """A file whatever the case of its name, which varies between copies of the SDK."""
    if directory.is_dir():
        return next((p for p in directory.iterdir() if p.name.lower() == name), None)
    return None


def compiler():
    """The compiler and the folders of the system headers of the selected version. `headers` in config.json is "compiler" for those
    of its compiler, or a list of compilers and "xdk": the package of 7.1 has no Windows and DirectX headers, that of 7.0 does.

    The headers are those of the Xbox SDK when it is there. So is Visual C++ 7.1: the public one has the same cl.exe,
    c1.dll, c1xx.dll and c2.dll, but only the SDK brings the msvcr71.dll that cl.exe needs on Windows."""
    version = compiler_version()
    folder = Path("build/compilers") / COMPILERS[version][0]
    headers = [XDK_DIR / "include"]
    wanted = load_json(CONFIG_DIR / "config.json").get("headers")
    if isinstance(wanted, list):
        headers = [XDK_DIR / "include" if v == "xdk" else Path("build/compilers") / COMPILERS[v][0] / part
                   for v in wanted for part in (HEADER_FOLDERS.get(v, ["include"]) if v != "xdk" else [""])]
    elif wanted == "compiler" or not headers[0].is_dir():
        return folder / "bin/cl.exe", [folder / "include"]
    cl = find_file(XDK_DIR / "bin/vc71", "cl.exe") if version == DEFAULT_COMPILER else None
    return cl or folder / "bin/cl.exe", headers


def compiler_version():
    return load_json(CONFIG_DIR / "config.json").get("compiler", DEFAULT_COMPILER)


def escape(path):
    return str(path).replace("$", "$$").replace(" ", "$ ").replace(":", "$:")


def quote(words):
    """A command line for ninja, which runs it through sh, or directly on Windows."""
    words = [str(w) for w in words]
    return (subprocess.list2cmdline(words) if WINDOWS else shlex.join(words)).replace("$", "$$")


def header_of(flags):
    """The precompiled header that flags name: (/Yc or /Yu, header), or None."""
    return next(((f[:3], f[3:]) for f in flags if f.startswith(("/Yu", "/Yc"))), None)


def precompiled_path(source, flags):
    """The .pch that a file makes (/Yc) or reads (/Yu): one for all files with the same header and flags."""
    header = header_of(flags)[1]
    path = source.split("/source/")[0] + "/source/" + header if "/" in header else f"{os.path.dirname(source)}/{header}"
    key = hashlib.md5("\0".join([path, *(f for f in flags if not f.startswith("/Y"))]).encode()).hexdigest()[:8]
    return (BUILD_DIR / "pch" / f"{Path(header).stem}_{key}.pch").as_posix()


def precompiled(source, obj, flags, version, cl, makers, users, ninja):
    """Lines of build.ninja for a file with a precompiled header. The file that has /Yc writes it, as stdafx.cpp does in Visual Studio."""
    pch = precompiled_path(source, flags)
    tools = f"tools/cl_precompiled.py tools/cl.py tools/folded.py {escape(cl.as_posix())}"
    end, lines = [f"  version = {version}", ""], []
    if "rule cl_precompiled" not in ninja:
        run = [str(ROOT / cl)] if WINDOWS else [str(ROOT / tool("wibo")), str(ROOT / cl)]
        rule = [f"  command = {quote([sys.executable, 'tools/cl_precompiled.py'])} $object.d $object $in {quote(run)} $flags",
                "  description = CL $version $in", "  depfile = $object.d"]
        # A file that makes a header has two outputs, which `deps` does not allow in older versions of ninja.
        lines += ["rule cl_precompiled", *rule, "  deps = gcc", "", "rule cl_makes_header", *rule, ""]
    named = flags + ["/Fp" + os.path.relpath(pch, f"{folder_of(source)}build/cl").replace("/", "\\")]
    if header_of(flags)[0] == "/Yc":
        used = pch in users
        out = f"{escape(obj)} | {escape(pch)} {escape(pch + '.txt')}" if used else escape(obj)
        return lines + [f"build {out}: {'cl_makes_header' if used else 'cl_precompiled'} {escape(source)} | {tools}", f"  object = {escape(obj)}",
                        f"  flags = {quote(named if used else flags)}", *end]
    if pch not in makers:
        raise SystemExit(f"{CONFIG_DIR}/config.json: {source} reads a precompiled header that no file makes: one with /Yc{header_of(flags)[1]} and "
                         "otherwise the same flags is missing")
    return lines + [f"build {escape(obj)}: cl_precompiled {escape(source)} | {tools} {escape(pch)}", f"  object = {escape(obj)}",
                    f"  flags = {quote(named)}", *end]


def generate(chosen):
    """build.ninja, objdiff.json and compile_commands.json for these versions."""
    ninja = ["# Generated by bootstrap.py", "ninja_required_version = 1.7", "builddir = build", "",
             "rule report", f"  command = {quote([tool('objdiff-cli')])} report generate -p $project -o $out",
             "  description = REPORT $version", "",
             "rule progress", f"  command = {quote([sys.executable, 'tools/progress.py'])} $in $args",
             "  description = PROGRESS", "  pool = console", ""]
    all_units, commands, reports, categories, known = [], [], [], {}, set()
    for version, config in chosen.items():
        select(version)
        link_libraries(SOURCE_DIR.parent)
        cl, _ = compiler()
        rule = "cl" if compiler_version() == DEFAULT_COMPILER else f"cl_{compiler_version()}"
        if f"rule {rule}" not in ninja:
            run = [str(ROOT / cl)] if WINDOWS else [str(ROOT / tool("wibo")), str(ROOT / cl)]
            ninja += [f"rule {rule}",
                      f"  command = {quote([sys.executable, 'tools/cl.py'])} $out.d $out $in {quote(run)} $flags",
                      "  description = CL $version $in", "  depfile = $out.d", "  deps = gcc", ""]
            print(f"Compiler: {cl.as_posix()}")
        objects = load_json(CONFIG_DIR / "objects.json")
        mappings = load_json(CONFIG_DIR / "symbol_mappings.json")
        units, built = [], []
        # the precompiled headers that a file of this version makes, and those that one reads
        makers, users = set(), set()
        for source, name in ((s, cflags_of(config, e, s)) for e in objects.values() for s in e["objects"] if Path(s).exists()):
            kind = header_of(flags_for(config, name))
            if kind:
                (makers if kind[0] == "/Yc" else users).add(precompiled_path(source, flags_for(config, name) + includes_for(folder_of(source))))
        for library, entry in objects.items():
            for source, target in entry["objects"].items():
                folder, new = folder_of(source), source not in known
                known.add(source)
                flags = flags_for(config, cflags_of(config, entry, source)) + includes_for(folder)
                header = rule == "cl" and header_of(flags)
                if header and not precompiled_headers(cl.parent):
                    flags, header = [f for f in flags if not f.startswith(("/Yu", "/Yc", "/Fp"))], None
                name = source.rsplit(".", 1)[0]
                unit = {"name": f"{library}/{name[len(folder):].split('/', 1)[1]}",
                        "target_path": f"target/{target}",
                        "metadata": {"source_path": source, "progress_categories": [entry["progress_category"]]}}
                if not (TARGET_DIR / target).exists():
                    raise SystemExit(f"{CONFIG_DIR}/objects.json: the split has no {target}")
                if Path(source).exists() and source.split("/source/")[1] not in config.get("unported", ()):
                    obj = (OBJECT_DIR / f"{name}.obj").as_posix()
                    (ROOT / obj).parent.mkdir(parents=True, exist_ok=True)
                    unit["base_path"] = f"obj/{name}.obj"
                    built.append(obj)
                    if header:
                        ninja += precompiled(source, obj, flags, version, cl, makers, users, ninja)
                    else:
                        ninja += [f"build {escape(obj)}: {rule} {escape(source)} | tools/cl.py tools/folded.py {escape(cl.as_posix())}",
                                  f"  flags = {quote(flags)}", f"  version = {version}", ""]
                    if new:  # for the first of the versions that share a file
                        commands.append({"directory": str(ROOT / folder / "build/cl"), "file": str(ROOT / source),
                                         "arguments": ["cl.exe", "/c", *flags, str(ROOT / source)]})
                if mappings.get(unit["name"]):
                    unit["symbol_mappings"] = mappings[unit["name"]]
                units.append(unit)
        report = (BUILD_DIR / "report.json").as_posix()
        reports.append(report)
        ninja += [f"build {version}: phony {' '.join(map(escape, built))}", "",
                  # the stamp: after a change of the map or of symbols.txt only the original's objects are new
                  f"build {report}: report | {version} {(BUILD_DIR / 'objdiff.json').as_posix()} {(SPLIT_DIR / 'stamp').as_posix()}",
                  f"  project = {BUILD_DIR.as_posix()}", f"  version = {version}", ""]
        write_objdiff(BUILD_DIR, units, config["progress_categories"])
        for unit in units:
            paths = {key: f"{BUILD_DIR.as_posix()}/{unit[key]}" for key in ("target_path", "base_path") if key in unit}
            all_units.append({**unit, **paths, "name": f"{version}/{unit['name']}"})
        categories.update(config["progress_categories"])
        print(f"{version}: {len(units)} units, {len(built)} with source")
    ninja += [f"build all: phony {' '.join(chosen)}", "",
              f"build progress: progress {' '.join(reports)} | tools/progress.py", "",
              f"build readme: progress {' '.join(reports)} | tools/progress.py", "  args = --readme README.md", "",
              "default all", ""]
    listed = "".join((Path("config") / folder / "objects.json").read_text(encoding="utf-8") for folder in versions().values())
    for path in sorted(p.as_posix() for ext in ("*.c", "*.cpp") for p in Path("versions").glob(f"*/source/**/{ext}")):
        if f'"{path}"' not in listed:  # also not of a version whose original files are missing here
            print(f"WARNING: {path} is in no objects.json, so it is not built")
    write_objdiff(Path("."), all_units, categories)
    Path("build.ninja").write_text("\n".join(ninja), encoding="utf-8")
    Path("compile_commands.json").write_text(json.dumps(commands, indent=2) + "\n", encoding="utf-8")


def write_objdiff(folder, units, categories):
    objdiff = {"$schema": "https://raw.githubusercontent.com/encounter/objdiff/main/config.schema.json",
               "min_version": "3.0.0", "custom_make": "ninja", "build_target": False, "build_base": True,
               "watch_patterns": ["*.c", "*.cpp", "*.h", "*.inl"], "units": units,
               "progress_categories": [{"id": k, "name": v} for k, v in categories.items()]}
    text = json.dumps(objdiff, indent=2) + "\n"
    path = folder / "objdiff.json"
    if not path.exists() or path.read_text(encoding="utf-8") != text:
        path.write_text(text, encoding="utf-8")


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--orig", type=Path, help="folder of an original build, to copy the .xbe or .exe and .map files from")
    parser.add_argument("--force-split", action="store_true", help="split again even if nothing changed")
    args = parser.parse_args()
    if sys.version_info < (3, 12):
        raise SystemExit("Python 3.12 or later is needed")
    try:
        import capstone  # noqa: F401
    except ImportError:
        raise SystemExit("capstone is missing: python -m pip install -r requirements.txt")
    source = args.orig.resolve() if args.orig else None
    os.chdir(ROOT)
    chosen = {}
    for version in versions():
        select(version)
        config = load_json(CONFIG_DIR / "config.json")
        if get_originals(config, source):
            chosen[version] = config
    if not chosen:
        raise SystemExit("No original files: see README.md, Getting started")
    get_tools()
    used = {config.get("compiler", DEFAULT_COMPILER) for config in chosen.values()}
    for config in chosen.values():
        used.update(v for v in config.get("headers", ()) if v in COMPILERS)  # nothing in "compiler"
    for version in sorted(used):
        get_compiler(version)
        make_dlls(version)
        change_havok(version)
    check_atlmfc()
    check_xdk()
    check_havok()
    check_rockall()
    for version, config in chosen.items():
        select(version)
        split(config, args.force_split)
        extract(config)
    generate(chosen)


if __name__ == "__main__":
    main()
