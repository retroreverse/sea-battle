# games/sea-battle-nt: HANDOFF (2026-12-23)

Sea Battle, SFASEA 1.01 for Worldgroup NT (`SFASEA.DLL`, Soft Arts).

**Status: byte-identical.** `out/SFASEA.DLL` is TLINK32's own output, 36,864 bytes, `cmp -s` exit 0.
SHA-256, built and released: `e1d9caff6ded5d32d49e15df7dbf6a07d819cf55141e3d9dc2b873444d8f055d`.

    python3 build.py             # deletes ref/, obj/, out/ and .wine/, rebuilds everything, compares; exit 0 = identical
    python3 compare.py -r        # whole file against a fresh extraction, then section by section
    python3 -B tools/fdiff.py    # function by function, addresses masked

The reference is in `SFASEAS.Z` (InstallShield 3) of `Sea Battle - SFASEA 1.01 NT.zip`; `tools/iszextract.py` unpacks it.

## Files

- `src/SFASEA.C`, `SEAUTIL.C`, `SEAAGENT.C`: the module. The other 14 units are the vendor's library.
- `SFASEAM.H` (message numbers) is generated in `obj/` from the archive's `SFASEA.MSG`.
- The sources are UTF-8; `build.py` gives the compiler copies in code page 437.
- `vendor/`: Worldgroup headers and import libraries (made by Borland's IMPLIB). `galgsbl.lib` is the one that names
  the DLL `GALGSBL.dll`; the one of the-doctor-nt has it in small letters.
- **Do not publish** `REGCHECK.C` (it has the vendor's hash constant), `ref/`, `obj/` or `out/`.

## Toolchain

Borland C++ 5.0, files of February 1996, under Wine, as for SFACAS NT. `build.py` checks the hashes.

- `BCC32 -w- -c -3 -Od -k- -K -a4 -D_RTLDLL -DGCWINNT`, and `-d` for the library only: equal strings are not merged in
  the module's three units.
- `TLIB /C` makes `SFALIB.LIB`.
- `TLINK32 1.6.71 -V3.10 -Tpd -ap -m`: `C0D32 SFASEA SEAUTIL SEAAGENT`, then
  `CW32MTI SFALIB IMPORT32 wgserver galgsbl`, with `SFASEA.DEF`.
- libfaketime holds 1999-03-19 04:07:28 (UTC). TimeDateStamp `20ee2673` is Borland's: DOS date in the low word, DOS time
  in the high word. Tools that read it as Unix time show 1987.
- Wine: prefix `.wine/` here, `winemenubuilder.exe=d`; `wineserver -k` runs only with that prefix. Wine prints a
  "division by zero" of one of its own processes under libfaketime; the tools are not affected.

## Differences from the DOS source (`../sea-battle-dos/SRC`)

The game, its texts and its commands are the same. What differs:

- Host name in the registration text: `WG3NT` (DOS: `WG3D`, `WG12`).
- `int` is 32 bits and structures are aligned: `struct player` is 1,636 bytes (DOS 872). `player.flags` stayed 16 bits.
- The computer's targets are four plain members (`firstcol`, `firstrow`, `nextcol`, `nextrow`), not two structures: the
  offsets of `nextrow` and `hunt` (+65C, +65D) leave no padding between them.
- The agent answers with a third global, `rspfda` (field descriptions, always NULL). `rsplen` and `rights` are `short`.
- `short` instead of `int` in `ROTATE.C`, `SHA.C`, `VSPR2.C`, `readline()` and `menu_key()`.
- `rotr16`, `rotl16`, `rotr8` and `rotl8` use the 32-bit top-bit constant, so they only shift. Nothing calls them.
- The agent table's last pointer goes to the C library's `abort()`, not to the empty one in `AGENTLIB.C`: Borland's
  library is searched first. If the server ever calls it, it ends the process. The bytes require it.
- Same logic, other form, because BCC32 compiles the forms differently: `find_player`, `get_square`, `other_turn`,
  `show_ships_grid`, `find_challenge`, `place_boat`, and the way squares and screen lines are computed.

## Limits

- The match proves code and data, not names, comments or layout. Names are ours, except the exported ones and `abort`.
- The DLL was not run on a BBS.
- `src/` has no assembler and no `#pragma`. The only row of hex numbers is the published SHA-1 start values.
- Nothing outside this directory was changed; nothing was committed.
