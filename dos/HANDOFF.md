# games/sea-battle-dos: HANDOFF (2026-12-23)

Sea Battle, SFASEA 1.01 for DOS (`SFASEA.DLL`, Soft Arts), in both released DOS editions.

**Status: COMPLETE. Both DLLs are byte-identical to the released ones, from one `SRC/`.**

| | Worldgroup 3 (`wg3/`) | Worldgroup 1/2 (`wg12/`) |
|---|---|---|
| Archive (`SFASEAS.ZIP` inside it) | `Sea Battle - SFASEA 1.01 DOS [b42033].zip` | `Sea Battle - SFASEA 1.01 DOS [7b4a3a].zip` |
| Size (reference and built) | 50,180 | 49,434 |
| SHA-256 (both) | `5e09d33ea8285ad843c16fdf4c4588a8d1a477fd481a0c62ac0335a6f28913ce` | `76dfa1b1481f48ef82ada43a70ad661d94bf3dd6612f6bbbfbc73ae776d358c7` |
| `cmp -s` | exit 0 | exit 0 |

## Build

    python3 build.py             # clean rebuild of both, cmp -s; exit 0 only if both are identical
    python3 build.py wg3         # one of them (or: wg12)
    python3 compare.py           # segment by segment, against the DLLs in the archives

`build.py` deletes `<target>/work` and the old DLL first, extracts the reference again and checks its SHA-256.
`<target>/SFASEA.DLL` is a copy of what TLINK wrote; nothing is patched after the link.

## Not original: the Worldgroup 3 start-up object

Galacticomm's Worldgroup 3 start-up object (`bc5\lib\c0phdll.obj`) is lost. `wg3` links **`C0WGDLL.OBJ`, a
reconstruction**, assembled with TASM 4.0 from `research/dos-gsbl-wg3/src96/c0wgdll.asm`, the same one the other
Worldgroup 3 DOS rebuilds use. `build.py` adds a public name (`BCC286_EXE`) and an empty `FARORDER` segment to
its copy, and checks the hashes of the source and the object. It is runtime code, not game code, and the only
assembler in the build. `wg12` needs none of this: it links Phar Lap's own `C0PHDLL.OBJ`.

## Toolchain (headless dosbox-staging, tool folders mounted read-only)

| | `wg3` | `wg12` |
|---|---|---|
| Compiler | Borland C++ 5.0 | Borland C++ 4.52 |
| Linker | TLINK 7.1, `/m /n /s /Twd` | TLINK 7.00, `/m /n /s /Twd` |
| Phar Lap 286 SDK 3.1 | `FPDMY`, `PHAPI` | `C0PHDLL`, `FPDMY`, `PHAPI` |
| SDK | Worldgroup 3.00 DOS: headers, `.DEF` through IMPLIB | Worldgroup 2: headers, `GALIMP`, `GSBLIMP` |
| Options | those of `GCRULES.MAK` | those of `MAKDLL.CFG` |

Main options: `-2 -mh! -h -Tt -K -P-c -d -Ob -Oe -Os -Ol -Op -k-`. `-g` is replaced by `-g0`. The full lists
and all paths are in `build.py`.

## What the bytes showed

- **The vendor's 14 units came from a library**, so they are put in `SFALIB.LIB` with TLIB. In `wg12` the agent
  table's last pointer goes to `abort()` of `C0PHDLL.OBJ`, not to the empty one in `AGENTLIB.C`. TLINK does that
  if ours is in a library, and stops with "duplicated" if it is an object file. In `wg3` the pointer goes to ours.
- **Strings are not merged in the module's three units of `wg3`** (`-d-`); they are in the library and in `wg12`.
- The host differences are in `SRC/SEAHOST.H`: the host name in the registration text (`WG3D`, `WG12`), a renamed
  field, and an argument that three agent functions do not have on Worldgroup 2.
- `x=x+1` for a `char` gives other code than `x++`; the source follows the binary.

## Limits

- Names of functions, structures and variables are ours, except the exported ones and `abort`.
- Neither DLL was run on a BBS.
- `SRC/` has no `asm`, `__emit__` or `#pragma`. The only rows of hex numbers are the published SHA-1 start values.
- No registration code is in `SRC/`. `REGCHECK.C` has the vendor's hash constant, which the code needs.
- Not committed (by instruction). The archives and toolchains were not changed.

`ref/` holds both archives, extracted. `tools/` has `ne.py` (NE reader), `dis.py` (disassembler) and `fdiff.py`
(function diff: `python3 -B tools/fdiff.py wg3 2`).
