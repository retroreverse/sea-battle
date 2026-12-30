"""Compare the built DLLs with the released ones, segment by segment.

    python3 compare.py [wg3] [wg12]       default: both

The released DLL is read from its archive on every run.  For each NE segment: sizes, bytes that differ,
and the relocations (site, type, target).  Exit 0 only if every DLL is byte-identical.
"""
import io, sys, tempfile, zipfile
from hashlib import sha256
from pathlib import Path
HERE = Path(__file__).resolve().parent
sys.dont_write_bytecode = True
sys.path[:0] = [str(HERE), str(HERE / 'tools')]
from build import GAME, TARGETS
from ne import NE


def relocs(ne, n):
    return {(r['off'], r['type'], r['add'], r['target']) for r in ne.rels if r['seg'] == n}


def differ(a, b):
    return sum(x != y for x, y in zip(a, b)) + abs(len(a) - len(b))


def compare(name):
    t = TARGETS[name]
    with zipfile.ZipFile(GAME / t['zip']) as outer, zipfile.ZipFile(io.BytesIO(outer.read('SFASEAS.ZIP'))) as inner:
        ref = inner.read('SFASEA.DLL')
    assert sha256(ref).hexdigest() == t['sha'], 'reference DLL changed'
    path = HERE / name / 'SFASEA.DLL'
    own = path.read_bytes()
    with tempfile.NamedTemporaryFile(suffix='.DLL') as f:
        f.write(ref); f.flush()
        R = NE(f.name)
    B = NE(path)
    print(f'{name}: {t["zip"]}')
    print(f'  reference {len(ref):6} bytes  sha256 {sha256(ref).hexdigest()}')
    print(f'  built     {len(own):6} bytes  sha256 {sha256(own).hexdigest()}')
    first = R.segs[0]['start']
    print(f'  headers and tables ({first} bytes): {differ(ref[:first], own[:first])} differ; names equal: '
          f'{R.names == B.names}; modules equal: {R.mods == B.mods}; entries equal: {R.entries == B.entries}')
    print(f'  segments: {len(R.segs)} and {len(B.segs)}')
    print('  seg kind   ref  built  differ  relocations  same set')
    for a, b in zip(R.segs, B.segs):
        n = a['n']
        print(f'  {n:3} {"code" if a["code"] else "data"} {a["size"]:5}  {b["size"]:5}  {differ(a["data"], b["data"]):6}  '
              f'{a["nrel"]:5}/{b["nrel"]:<5}  {relocs(R, n) == relocs(B, n)}')
    print(f'  {"IDENTICAL" if ref == own else "DIFFERENT"}: {differ(ref, own)} bytes differ in the whole file')
    return ref == own


if __name__ == '__main__':
    sys.exit(0 if all([compare(n) for n in (sys.argv[1:] or TARGETS)]) else 1)
