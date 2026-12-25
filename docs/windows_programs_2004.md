# The Windows programs of September 27 2004

`blam.exe`, `tool.exe`, `sapien.exe` and `guerilla.exe` of build `02.09.27.09809` were linked within two minutes of each other, on the same
day as the Xbox game that is version `sep27` here. They share its source, `versions/02.09.27.09809/source`. The [README](../README.md#progress)
has the present numbers.

| Version | Program | Own files | Built with |
|---|---|---|---|
| `blam04` | the game | | |
| `tool04` | imports assets, builds maps | `tool/`, `toolbox/` | |
| `sapien04` | the level editor | `sapien/`, some of `guerilla/` | WTL, ATL 7.1 |
| `guerilla04` | the tag editor | `guerilla/` | MFC 7.1, ATL 7.1 |

Read [windows_programs.md](windows_programs.md) first: those of May 2003 are nearly complete, and most of what it says applies here.

## Setting up

```shell
python -m pip install -r requirements.txt
python bootstrap.py --orig "path/to/the/programs"    # the folder with blam.exe, tool.exe, sapien.exe and guerilla.exe
ninja blam04                                         # or tool04, sapien04, guerilla04
```

The compiler is the one of the game, and MFC and ATL 7.1 come with it. The Windows and DirectX 8 headers are those of the package of Visual C++
7.0, which `bootstrap.py` downloads as well. The Xbox and Havok SDKs are needed as for the game, and WTL for sapien: see [setup.md](setup.md).

## There is no map

These programs came without maps, so `tools/rebuild_map.py` made one for each: `config/<version>/map.txt`. Every line says how its name is known:

| Evidence | Meaning | Right, in the test below |
|---|---|---|
| `code` | the code is that of our source, down to everything it calls and reads | 99.9 % |
| `ref` | proven code calls or reads it under this name | 99.8 % |
| `place` | similar code at the place between two proven functions where the source has it | 99 % |
| `hand` | entered by a person | |
| `none` | not known. `blam04_sub_00401230` is the function that `blam.exe` has at that address, in all four programs | |

`# maybe NAME` after a line is a hint that is right in nine of ten cases. The test: the same tool on tool, sapien and guerilla of May 2003, a third of
whose functions it was not given, against their real maps. Apart from that, in the programs of 2004 the names from code agree with the source files
that the functions' own assertions name.

The objects are certain where an assertion names the file, and otherwise follow from the neighbours, because the linker keeps an object together.
That there are the same libraries as in the game (`objectslib`, `networkinglib`, `graphicslib`) is a guess.

**When you know a name**, change `none` to `hand` in `map.txt`, write the mangled name, and run `python bootstrap.py`. The other three programs
probably have the same function under the same `..._sub_...` name.

**When more of the source matches**, run `ninja` and then `python tools/rebuild_map.py`. It proves the names of what the new code uses, keeps
what is known, and prints what contradicts it.

## Working on a file

1. Take a file from `config/<version>/objects.json`. Files that all four programs have are worth most.
2. If it is in the list `unported` of `config.json`, it does not compile for Windows yet, mostly because it calls the Xbox directly. Give it a
   Windows form behind `#ifdef _XBOX`, then take it out of the list.
3. If it does not exist, look for it in `versions/02.05.03.1968/source`, and take that as the start. The files that already compile with the headers of
   2004 were taken over. The others need changes first, because structures changed in between.
4. `python tools/match.py -v blam04 <file>` compares it. After a change of a shared file, check the game too: `-v sep27`.

What the source of 2004 needs to know about these programs:

- **`TAG_BUILD`** is defined in all four. A tag block has a third member there and a tag reference has the name of the tag: see `tag_files/tag_groups.h`.
  Structures of tags with members that only exist while editing need the same.
- **`_XBOX`** is only defined for the game. `cseries/system_headers.h` includes `xtl.h` or the headers of Windows. Its name is our own.
- **`interface/`** is optimized for size, like in the game: its functions are not aligned. No assertion of an unaligned function names a file elsewhere.
- **Havok** uses its scalar math here, not that for SSE.
- **SwitchToThread** and **WS2_32.dll** are imported, so the programs were built for Windows NT 4 or later and use Winsock 2.

## What is not certain

- **Flags of the programs' own objects** are those of May 2003. Only `/O2 /Oy-` and `/DHK_DEBUG` were compared with others.
- **WTL**: the headers are those of 7.0. Which version sapien used in 2004 has not been checked.
- **Data**: variables have names where proven code uses them. Sizes and the rest belong into `symbols.txt`, as in the other versions.
- **Three more files** came with the programs. `toolrelease.exe` is tool without assertions, whose flags are not known yet. `prt_sim.exe` is mostly
  Direct3D's own code. Neither is set up.
