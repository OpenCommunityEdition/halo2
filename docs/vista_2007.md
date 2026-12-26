# The tools of Halo 2 Vista, August 24 2007

`H2ToolSymbols.exe`, `H2SapienSymbols.exe` and `H2GuerillaSymbols.exe` of build `07.08.24.1808` are the versions `tool07`, `sapien07` and
`guerilla07`. They are not optimized, have assertions and came without maps. **This is a basic setup: most functions do not match yet.** The
[README](../README.md#progress) has the numbers.

- **Setting up**: `python bootstrap.py --orig "path/to/the/programs"`. It downloads the compiler, Visual C++ 2005 with Service Pack 1 (14.00.50727.762), and the MFC, ATL and
  Platform SDK of the version without it. sapien07 needs WTL as sapien04 does.
- **Source**: `versions/07.08.24.1808/source` began as a copy of `02.09.27.09809`, which is three years older. Changed so far: what the
  compiler rejects, the assertion macro, and the lines and file names of the assertions, which a script took from the programs where it recognized
  the function. Assertions in other functions still have the lines of 2004.
- **Left out**: these tools hold next to nothing of the AI's behavior, networking, menus and simulation, so 533 files of 2004 are not here.
- **Files without source**: assertions name files that 2004 does not have, such as `tags/ailib/architect_*.cpp`. They are in `objects.json`, but have no
  source yet. The files `rasterizer/dx9/rasterizer_dx9_*.cpp` are those of DirectX 8 under their new names.
- **Flags**: `/Od /RTC1 /GF /D_DEBUG`. Files of `sapien/`, `guerilla/` and `shell/` in sapien07 had `/ZI`; `/Z7 /d2ZI` makes the same code.

`map.txt` was rebuilt by comparing the programs with our compiled source. Its third column says how sure a name is: `code` is the same code,
`like` is similar code and can be wrong, `ref` is named by a function that matches, `none` is unknown. The object of a function comes from its
neighbours and the paths in assertions; strings are named by their text, and functions that many recognized callers use by those (`ref`); the names of the libraries are a guess after 2004. The scripts that did this are not in the repository yet, and
`tools/rebuild_map.py` leaves these maps alone.
