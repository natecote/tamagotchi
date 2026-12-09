#!/usr/bin/env python3
"""Bundle the verified sources, generated art, SD content and flash binaries."""
from pathlib import Path
import hashlib,json,zipfile
ROOT=Path(__file__).resolve().parents[1]
PACKAGE=ROOT.parent/'Forest-Friends-v6.zip'
flash=ROOT/'flash'
for name,digest in json.loads((flash/'SHA256.json').read_text()).items():assert hashlib.sha256((flash/name).read_bytes()).hexdigest()==digest
built=ROOT/'firmware/.pio/build/forest_cyd/firmware.bin'
if built.exists():assert built.read_bytes()==(flash/'firmware.bin').read_bytes(), 'Copy the latest build into flash before packaging'
assert not list((ROOT/'sd-card/forest').glob('save-*.dat'))
with zipfile.ZipFile(PACKAGE,'w',zipfile.ZIP_DEFLATED,compresslevel=6) as z:
 for p in sorted(ROOT.rglob('*')):
  if p.is_file() and not any(part in {'.pio','__pycache__','.DS_Store','.git','.flash-venv','.flash-env','downloads'} for part in p.relative_to(ROOT).parts):z.write(p,p.relative_to(ROOT.parent))
with zipfile.ZipFile(PACKAGE) as z:
 assert z.testzip() is None
 for p in list((ROOT/'sd-card/forest').glob('*'))+list(flash.glob('*')):
  assert z.read(str(p.relative_to(ROOT.parent)))==p.read_bytes()
 assert not any('/save-' in n or '/.pio/' in n for n in z.namelist())
PACKAGE.with_suffix('.zip.sha256').write_text(hashlib.sha256(PACKAGE.read_bytes()).hexdigest()+'  '+PACKAGE.name+'\n')
print('PASS release archive CRCs, byte parity for all SD and flash files, and no user save files.')
print(PACKAGE.name,PACKAGE.stat().st_size,'bytes')

INSTALL=ROOT.parent/'Forest-Friends-v6-Install.zip'
selected=[]
for p in ROOT.rglob('*'):
 if not p.is_file():continue
 rel=p.relative_to(ROOT)
 if (len(rel.parts)==1 and p.suffix in {'.md','.txt','.command','.bat'}) or rel.parts[0] in {'flash','sd-card','licenses'} or str(rel)=='tools/flash.py' or str(rel) in {'artwork/v5-seasons-board.png','artwork/v6-forest-club.png'}:selected.append(p)
with zipfile.ZipFile(INSTALL,'w',zipfile.ZIP_DEFLATED,compresslevel=6) as z:
 for p in sorted(selected):z.write(p,p.relative_to(ROOT.parent))
with zipfile.ZipFile(INSTALL) as z:
 assert z.testzip() is None
 for p in selected:assert z.read(str(p.relative_to(ROOT.parent)))==p.read_bytes()
 assert not any('/save-' in n for n in z.namelist())
INSTALL.with_suffix('.zip.sha256').write_text(hashlib.sha256(INSTALL.read_bytes()).hexdigest()+'  '+INSTALL.name+'\n')
print('PASS compact install archive CRCs, byte parity and save exclusion:',INSTALL.name,INSTALL.stat().st_size,'bytes')
