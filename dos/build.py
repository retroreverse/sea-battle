"""Build SFASEA.DLL (Sea Battle 1.01, DOS, Soft Arts) from SRC/, headless under dosbox-staging.

    python3 build.py [wg3] [wg12]         clean rebuild, link, cmp with the released DLL (default: both)
    python3 build.py compile wg3 [NAME]   only compile

    wg3    Worldgroup 3 DOS    Borland C++ 5.0, TLINK 7.1, Worldgroup 3.00 DOS SDK
    wg12   Worldgroup 1/2      Borland C++ 4.52, TLINK 7.00, Worldgroup 2 SDK, Phar Lap's C0PHDLL.OBJ

Both are made from the same SRC/ (see SEAHOST.H).  Everything is made in <target>/work, which is deleted
first; the DLL is exactly what TLINK wrote.  SRC/ is UTF-8; the DOS tools get it in code page 437.
Exit 0 only if every requested DLL is byte-identical to the released one.
"""
import io, os, shutil, subprocess, sys, time, zipfile
from hashlib import sha256
from pathlib import Path

HERE = Path(__file__).resolve().parent
SRC = HERE.parent / 'src'
RESEARCH = Path(os.environ.get('RETRO_WORKSPACE', '.')) / 'research'
WG2 = RESEARCH / 'wg200-patches'
SDK = Path.home().joinpath('agent/wgmod/wg312-recovery/older-cd/dos/unpacked/GALSRC')  # WG 3.00 DOS source CD
GAME = Path.home().joinpath('Claude/ibw/bbs/software/MAJORBBS-WORLDGROUP/2 Modules/Games/Sea Battle')
UNITS = ['SFASEA', 'SEAUTIL', 'SEAAGENT',                                     # the module
         'ROTATE', 'REPROMPT', 'SHA', 'PRODUCT', 'SHOWFILE', 'RANDOM',        # the vendor's library
         'REGCHECK', 'ANSIRSTR', 'SPR2', 'UPTEXT', 'REGLABEL', 'MSGUTIL', 'VSPR2', 'AGENTLIB']
TARGETS = {
    'wg3': dict(
        zip='Sea Battle - SFASEA 1.01 DOS [b42033].zip',
        sha='5e09d33ea8285ad843c16fdf4c4588a8d1a477fd481a0c62ac0335a6f28913ce',
        mounts={'b': RESEARCH / 'dos-ico/toolchain/BC50',      # Borland C++ 5.0: BCC, headers; TASM 4.0
                'i': RESEARCH / 'elwynor-rebuilds/toolchains/borland-5.0-jan96-dod/BC5',  # IMPLIB, TLINK 7.1
                'm': RESEARCH / 'wg313-dos/toolchain/BC5',     # Borland C++ 5.0x: MATHH.LIB
                'p': RESEARCH / 'dos-ico/toolchain/PHAR312',   # Phar Lap 286|DOS-Extender SDK 3.1
                's': SDK / 'SRC__INCDOS.ZIP/INC'}),            # Worldgroup 3.00 SDK headers
    'wg12': dict(
        zip='Sea Battle - SFASEA 1.01 DOS [7b4a3a].zip',
        sha='76dfa1b1481f48ef82ada43a70ad661d94bf3dd6612f6bbbfbc73ae776d358c7',
        mounts={'b': WG2 / 'toolchain/BC45',                   # Borland C++ 4.52: BCC, TLINK 7.00, MATHH.LIB
                'p': WG2 / 'toolchain/PHAR312',                # Phar Lap 286|DOS-Extender SDK 3.1
                's': WG2 / 'work/base200/src',                 # Worldgroup 2 SDK headers, MAKDLL.CFG
                'l': WG2 / 'toolchain/WG20DLIB'}),             # Worldgroup 2 SDK import libraries
}
# GCRULES.MAK of the Worldgroup 3.00 SDK, OS=DOS MODEL=P; -g0 lifts its limit on warnings
WG3OPTIONS = ('-2 -DGCDOS -DGCDOSP -DPACSOFT -P-c -DTSC_C -mh! -h -Tt -K -c -Ob -Oe -Os -k- -Ol -Op '
              '-weas -wpin -wamb -wamp -wdef -wnod -w-pro -wstv -wuse -wcln -wsig -wucp -g0').split()

# The Worldgroup 3 start-up object: Galacticomm's bc5\lib\c0phdll.obj is lost.  This is the reconstruction
# that the other Worldgroup 3 DOS rebuilds here use (see HANDOFF.md).
C0ASM = RESEARCH / 'dos-gsbl-wg3/src96/c0wgdll.asm'
C0ASM_SHA = 'c587051caa0e38f11fb90a87581c01d3baf27420454e570415761a2f93fed540'
C0OBJ_SHA = '3c836cff99db1fd23afefc594c88eae9de8d76b9bb9a150fbab7d2d541deecb9'
FARORDER = ("FARORDER segment word public 'FAR_DATA' ; LLM-RESTORED\n"
            'FARORDER ends                   ; LLM-RESTORED\n')
# Phar Lap's C0PHDLL.OBJ has a public BCC286_EXE in its data; the reference exports it at DGROUP:002C.
C0DATA = '                dw      0,0,0,0,0,0     ; 2Ch\n'
C0NAMED = '        public  BCC286_EXE              ; LLM-RESTORED\nBCC286_EXE      dw      0,0,0,0,0,0     ; 2Ch\n'
C0ASM_TIME = (2026, 12, 11, 8, 38, 56, 0, 0, -1)        # TASM stores it in the object


def put(path, lines):
    path.write_bytes(('\r\n'.join(lines) + '\r\n').encode('cp437'))


def reference(name):
    """The released DLL, taken out of the archive again for every build."""
    t = TARGETS[name]
    with zipfile.ZipFile(GAME / t['zip']) as outer, zipfile.ZipFile(io.BytesIO(outer.read('SFASEAS.ZIP'))) as inner:
        data = inner.read('SFASEA.DLL')
    assert sha256(data).hexdigest() == t['sha'], 'reference DLL changed'
    ref = HERE / name / 'ref'
    ref.mkdir(parents=True, exist_ok=True)
    (ref / 'SFASEA.DLL').write_bytes(data)
    return data


def put_startup(work):
    raw = C0ASM.read_bytes()
    assert sha256(raw).hexdigest() == C0ASM_SHA, f'{C0ASM} changed'
    text = raw.decode('ascii').replace('\r\n', '\n')
    assert text.count('_TEXT   ends\n') == 2 and text.count(C0DATA) == 1
    text = text.replace(C0DATA, C0NAMED)
    put(work / 'C0WGDLL.ASM', text.replace('_TEXT   ends\n', '_TEXT   ends\n' + FARORDER, 1).removesuffix('\n').split('\n'))
    os.utime(work / 'C0WGDLL.ASM', (time.mktime(C0ASM_TIME),) * 2)


def put_def(work, name):
    """An SDK .DEF with its #ifdef blocks resolved for GCDOS; IMPLIB does not know them."""
    live = [True]; out = []
    for line in (SDK / 'SRC__DLIBDOS.ZIP/DLIB' / name).read_text('cp437').splitlines():
        w = line.split()
        if w[:1] == ['#ifdef']: live.append(live[-1] and w[1] == 'GCDOS')
        elif w[:1] == ['#ifndef']: live.append(live[-1] and w[1] != 'GCDOS')
        elif w[:1] == ['#else']: live[-1] = live[-2] and not live[-1]
        elif w[:1] == ['#endif']: live.pop()
        elif live[-1]: out.append(line.rstrip())
    put(work / name, out)


def dosbox(work, mounts, lines):
    path = r'b:\bin;i:\bin' if 'i' in mounts else r'b:\bin'
    put(work / 'RUN.BAT', ['@echo off', 'path ' + path] + lines)
    env = dict(os.environ, SDL_VIDEODRIVER='dummy', SDL_AUDIODRIVER='dummy')
    env.pop('DISPLAY', None); env.pop('WAYLAND_DISPLAY', None)
    args = ['timeout', '900', 'dosbox-staging', '--noprimaryconf', '--nolocalconf']
    for s in ('output=surface', 'nosound=true', 'cpu_cycles=max', 'memsize=32'): args += ['-set', s]
    for d, p in mounts.items(): args += ['-c', f'mount {d} {p} -ro']
    args += ['-c', f'mount w {work}', '-c', 'w:', '-c', 'call RUN.BAT', '-c', 'exit']
    with (work / 'dosbox.log').open('w') as f:
        return subprocess.run(args, env=env, stdout=f, stderr=subprocess.STDOUT).returncode


def report(work, names):
    ok = True
    for n in names:
        p = work / (n + '.LOG')
        text = p.read_text('cp437').splitlines() if p.exists() else ['Error: not run']
        bad = [l for l in text if l.lstrip('* ').startswith(('Error', 'Fatal', 'Undefined')) and 'None' not in l]
        warn = [l for l in text if l.startswith('Warning') and 'None' not in l]
        if bad or warn: print(f'  {n}: {len(bad)} errors, {len(warn)} warnings')
        for l in (bad + warn)[:25]: print('    ' + l)
        ok = ok and not bad
    return ok


def build(name, only=None):
    t = TARGETS[name]; base = HERE / name; work = base / 'work'; wg3 = name == 'wg3'
    base.mkdir(exist_ok=True)
    if only is None:
        if work.exists(): shutil.rmtree(work)
        for n in ('SFASEA.DLL', 'SFASEA.MAP'): (base / n).unlink(missing_ok=True)
    work.mkdir(exist_ok=True)
    for p in SRC.iterdir(): put(work / p.name, p.read_text('utf-8').splitlines())
    include = r'-IW:\;S:\;B:\INCLUDE;P:\INC'
    if wg3: options = WG3OPTIONS
    else:   # the SDK's own option file; its -n and -I directories and its -g limit on warnings are replaced
        cfg = (t['mounts']['s'] / 'makdll.cfg').read_text('latin1').replace('\x1a', ' ').split()
        options = [o for o in cfg if not o.startswith(('-n', '-I', '-g'))] + ['-g0']
    put(work / 'COMPILE.CFG', options + [include])
    put(work / 'TURBOC.CFG', []); put(work / 'TLINK.CFG', [])
    game, library = UNITS[:3], UNITS[3:]
    # -d merges equal strings.  The released Worldgroup 3 module has them unmerged in its own three units.
    bat = [f'bcc @COMPILE.CFG {"-d-" if wg3 and u in game else "-d"} {u}.C > {u}.LOG' for u in (only or UNITS)]
    if only is not None:
        dosbox(work, t['mounts'], bat)
        return 0 if report(work, only) else 1
    ref = reference(name)
    extra = []
    if wg3:
        put_startup(work); put_def(work, 'WGSERVER.DEF'); put_def(work, 'GALGSBL.DEF')
        bat += [f'implib {n}.LIB {n}.DEF > {n}.LOG' for n in ('WGSERVER', 'GALGSBL')]
        bat += ['tasm /m2 C0WGDLL.ASM > TASM.LOG']
        extra = ['WGSERVER', 'GALGSBL', 'TASM']
        start = r'C0WGDLL P:\BC4\LIB\FPDMY'; tlink = r'i:\bin\tlink'
        tail = ['SFASEA.DLL', 'SFASEA.MAP', r'SFALIB P:\BC4\LIB\PHAPI M:\LIB\MATHH WGSERVER GALGSBL /m /n /s /Twd', 'SFASEA.DEF']
    else:
        start = r'P:\BC4\LIB\C0PHDLL P:\BC4\LIB\FPDMY'; tlink = 'tlink'
        tail = ['SFASEA', 'SFASEA /m', r'SFALIB P:\BC4\LIB\PHAPI B:\LIB\MATHH L:\GALIMP L:\GSBLIMP /Twd /s /n', 'SFASEA']
    # The vendor's routines came from a library, not from object files: AGENTLIB's abort() then gives way
    # to C0PHDLL's in the Worldgroup 1/2 build; TLINK calls it a duplicate between two object files.
    put(work / 'SFALIB.RSP', [f'+{u} &' for u in library[:-1]] + [f'+{library[-1]}'])
    bat += ['tlib SFALIB /C @SFALIB.RSP > TLIB.LOG']
    put(work / 'BUILD.LNK', [start + ' +'] + [u + ' +' for u in game[:-1]] + [game[-1]] + tail)
    bat += [f'{tlink} @BUILD.LNK > LINK.LOG', 'if errorlevel 1 goto end', 'echo ok > LINK.OK', ':end']
    print(f'{name}:')
    rc = dosbox(work, t['mounts'], bat)
    ok = report(work, UNITS + ['TLIB'] + extra + ['LINK'])
    done = (work / 'LINK.OK').exists()
    print(f'  {len(UNITS)} units; dosbox exit {rc}; TLINK {"ok" if done else "FAILED"}')
    if wg3:
        c0 = work / 'C0WGDLL.OBJ'
        same = c0.exists() and sha256(c0.read_bytes()).hexdigest() == C0OBJ_SHA
        print(f'  C0WGDLL.OBJ {"as expected" if same else "NOT as expected"}')
        ok = ok and same
    if not (ok and rc == 0 and done): return 1
    for n in ('SFASEA.DLL', 'SFASEA.MAP'): shutil.copyfile(work / n, base / n)
    built = (base / 'SFASEA.DLL').read_bytes()
    print(f'  reference {len(ref)} bytes  sha256 {sha256(ref).hexdigest()}')
    print(f'  built     {len(built)} bytes  sha256 {sha256(built).hexdigest()}')
    status = subprocess.run(['cmp', '-s', base / 'SFASEA.DLL', base / 'ref/SFASEA.DLL']).returncode
    print(f'  cmp -s exit {status}')
    return status


if __name__ == '__main__':
    a = sys.argv[1:]
    if a[:1] == ['compile']: sys.exit(build(a[1], a[2:] or UNITS))
    sys.exit(max([build(n) for n in (a or TARGETS)]))
