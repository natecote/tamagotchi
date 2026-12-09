#!/usr/bin/env python3
"""Validate the on-card binary format, all frames, and integrity manifests."""
from pathlib import Path
import struct,zlib,hashlib,json
ROOT=Path(__file__).resolve().parents[1];SD=ROOT/'sd-card/forest'
expected={'forest-day.vbg':(b'VBG1',1280,172,1),'forest-night.vbg':(b'VBG1',1280,172,1),'owlet.vow':(b'VOW1',112,96,16),'adult.vow':(b'VOW1',112,96,16),'tiny.vow':(b'VOW1',112,96,16)}
for name in ['sparrow','robin','bluejay','capybara','female','nest','gameprops','woodpecker']:expected[name+'.vsp']=(b'VSP1',64,64,4)
for season in ['spring','fall','winter']:
    for light in ['day','night']:expected[f'{season}-{light}.vbg']=(b'VBG1',1280,172,1)
expected['needs.vow']=(b'VOW1',112,96,6)
expected.update({'buttons.vui':(b'VUI1',80,48,6),'snuggles.vcp':(b'VCP1',112,96,4),'canopy.vtr':(b'VTR1',320,64,1),'flight-sky.vbg':(b'VBG1',640,172,1)})
expected['club-icons.vci']=(b'VCI1',32,32,12)
for name,want in expected.items():
    data=(SD/name).read_bytes();magic,w,h,n,reserved,crc=struct.unpack('<4sHHHHI',data[:16])
    assert (magic,w,h,n)==want and reserved==0,name
    assert len(data)==528+w*h*n and zlib.crc32(data[16:])==crc,name
    for i in range(n):
        frame=data[528+i*w*h:528+(i+1)*w*h]
        assert len(set(frame))>25,(name,i,'unexpectedly empty/flat frame')
        if magic in [b'VOW1',b'VSP1',b'VCP1',b'VCI1']:
            assert frame.count(0)>w*h//4,(name,i,'transparency missing')
            assert not any(frame[:w]+frame[-w:]),(name,i,'touches top/bottom edge')
            assert not any(frame[::w]+frame[w-1::w]),(name,i,'touches left/right edge')
    print('PASS',name,w,h,n,'frames; exact size, CRC, colors and transparent sprite bounds')
# The exact alpha silhouette used by the renderer must agree with flight collisions.
import re
canopy=(SD/'canopy.vtr').read_bytes()[528:]
profile=list(map(int,re.search(r'CANOPY_TOP\[320\]=\{([^}]+)',(ROOT/'firmware/include/Canopy.h').read_text())[1].split(',')))
for x in range(320):assert profile[x]==next((108+y for y in range(64) if canopy[y*320+x]),172)
for name,entry in json.loads((SD/'manifest.json').read_text())['files'].items():
    data=(SD/name).read_bytes();assert len(data)==entry['bytes'];assert hashlib.sha256(data).hexdigest()==entry['sha256']
phrases=(SD/'phrases.txt').read_text().splitlines();assert 1<=len(phrases)<=16;assert all(0<len(p)<40 and p.isascii() for p in phrases)
assert not list(SD.glob('save-*.dat')), 'Release package must not overwrite existing user saves'
flash=ROOT/'flash';manifest=flash/'SHA256.json'
if manifest.exists():
    for name,digest in json.loads(manifest.read_text()).items():assert hashlib.sha256((flash/name).read_bytes()).hexdigest()==digest
    merged=(flash/'forest-friends-merged.bin').read_bytes()
    for offset,name in [(0x1000,'bootloader.bin'),(0x8000,'partitions.bin'),(0xe000,'boot_app0.bin'),(0x10000,'firmware.bin')]:
        b=(flash/name).read_bytes();assert merged[offset:offset+len(b)]==b,name
    assert (flash/'bootloader.bin').read_bytes()[0]==0xe9
    assert (flash/'firmware.bin').read_bytes()[0]==0xe9
    print('PASS all firmware hashes, merged offsets and ESP32 image headers')
print('PASS manifests, phrases and clean save directory')
