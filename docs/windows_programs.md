# guerilla.exe, blam.exe and sapien.exe

The prototype of May 3 2003 came with Windows programs. `tool.exe` is done but for three functions; these three are **set up and open to work on**: they are
split into objects, the source they share with the game and tool is built and compared, and everything else is still to be written.

| Version | Program | Code that matches | Objects | with source | Its own objects |
|---|---|--:|--:|--:|---|
| `guerilla` | the tag editor | 73.3% | 712 | 547 | 148 to write, in `guerilla/`, with MFC and ATL |
| `blam` | the game for Windows | 92.1% | 563 | 561 | nothing to write |
| `sapien` | the level editor | 74.7% | 698 | 556 | 127 to write, most in `sapien/`, with WTL and ATL |

All three link `blamlibWin32Tag_Debug`, the same library as `tool.exe`, so most of its functions match already. The numbers are of
December 25 2026, before any work on them; `ninja progress` shows the present ones. They are built from the same folder,
`versions/02.05.03.1968/source`.

## Who works on what

Look here before you start, and pull often. Put your name behind what you take and push that first.

| Part | Taken by | Since |
|---|---|---|
| `guerilla`, `sapien`, `blam`: all files, new and shared | MrBruh's agents | December 25 2026, 20:20 NZDT |
| `tool`: `import_font`, `build_atlas`, `sectors_generate_intersection` | free (MrBruh's agents stopped at 21:15; what they found is in [project.md](project.md)) | |
| `tool`: names and sizes of data in `symbols.txt` | bnunu | seen in the commits of the same evening |

MrBruh's 64 agents have every file of the first line divided among them, also those that are not in the repository yet, and push each one as
soon as it compiles and matches, several times an hour. So a missing file of `guerilla`, `sapien` or `blam` is not free.

If you are already working on a file of the first line, write it into a line of its own: it is left to you then.

## Setting up

You need the files of the prototype of May 3 2003, build `02.05.03.1968`, in one folder: `guerilla.exe` and `guerilladebug.map`, `blam.exe`
and `blamdebug.map`, `sapien.exe` and `sapiendebug.map`. With `tool.exe`, `tooldebug.map`, `halo2symbols.xbe` and `halo2symbols.map` from there
you can also check that shared files keep matching **tool** and **may03**.

```shell
python -m pip install -r requirements.txt
python bootstrap.py --orig "path/to/the/prototype"
ninja guerilla    # or blam, sapien
```

Programs whose files are not in that folder are left out. The Havok SDK is needed for the files that use it: see [setup.md](setup.md). The
compiler is Visual C++ 7.0, which `bootstrap.py` downloads with its Windows and DirectX headers.

**MFC and ATL.** guerilla's own files need the headers of MFC 7.0 and ATL 7.0 (`Vc7\atlmfc\include` of Visual Studio .NET 2002). They are
Microsoft's: use your own copy, in `external_libraries/atlmfc/include`. See [setup.md](setup.md#mfc-and-atl). The headers of 7.1 are a different
version. sapien needs ATL 7.0, too, and WTL 7.0: see [setup.md](setup.md#wtl).

## Working on a file

Take a file from `config/<version>/objects.json` that does not exist yet, or one that does not match:

```shell
python tools/match.py -v guerilla memory/data.cpp                    # the functions of a file that do not match
python tools/match.py -v guerilla memory/data.cpp data_new           # how one differs
python tools/match.py -v guerilla -u guerilla/tag_view.cpp --asm x   # the original's code of functions with x in their name
python tools/name_statics.py -v guerilla guerilla/tag_view.cpp       # name its static variables in symbols.txt
```

Run `python bootstrap.py` after adding a file. `tools/ida_import.py` names an IDA database of any of the programs from its map. The
[matching guide](matching.md) explains how the compiler behaves; the notes on optimized code and on `tool.exe` apply here.

- **Look at tool first.** A function of `blamlib` that differs here but matches in **tool** usually differs in the name of a static variable or
  of a function the linker merged, not in its code.
- **Shared files belong to several programs.** After a change run `match.py` with `-v tool` and `-v may03` as well.
- **The maps list static functions**, but not static variables: those go into `config/<version>/symbols.txt`.
- **Functions that only one program has** are missing in the files of the others because their linkers dropped them. Add them to the shared
  file in the order of their addresses.

## What is not certain yet

- **Folders.** Paths come from the assertions, from tool and from the game. No assertion names the source file of most of the programs' own objects:
  `guerilla/` and `sapien/` are guesses for them, and so is `guerilla/` for the four files that both editors have (`structured_resource`,
  `structured_resource_windows`, `tag_information`, which an assertion confirms, and `tag_utilities`). Move them when you know better.
- **Flags** of the programs' own objects. guerilla's are known: `/GR /D_WINDOWS /D_MBCS /DNDEBUG` on top of those of tool, as `config.json`
  explains. `/D_WINDOWS` and the values of `WINVER`, `_WIN32_WINNT` and `_WIN32_IE` in `guerilla/stdafx.h` are guesses: nothing has shown them yet.
  Files whose first initializer is `_$E1` in the map, such as `tag_information`, do not include `stdafx.h`; `atlbase.h` takes the first number.
  sapien's are explained in its `config.json`: the same without `/D_MBCS`. Files in `sapien/` start with `#include "stdafx.h"`.
- **Other people's code.** By their names, `GridCtrl`, `GridCell*`, `InPlace*` and `TitleTip` look like Chris Maunder's MFC Grid Control,
  and `PropTree*`, `CoolDialogBar` and `ProgressWnd` like published MFC classes, too. If so, take the published source and its license instead of
  decompiling them, and list them in [project.md](project.md#third-party-code).
- **zlib**: guerilla and sapien contain zlib 1.1.3, as its texts say. The files are listed under `versions/02.05.03.1968/source/zlib`, but only
  the headers are there yet. Take the published 1.1.3; `versions/02.09.15.09656/source/zlib` has 1.1.4 with Bungie's changes of 2004.
- **Libraries** such as MFC, ATL, Direct3D and Havok are not split and need no work.
