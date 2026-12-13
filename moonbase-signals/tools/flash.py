#!/usr/bin/env python3
"""Flash the included ESP32 firmware over USB. Does not format or write any SD card."""
from pathlib import Path
import sys,subprocess,hashlib,json
import serial.tools.list_ports
ROOT=Path(__file__).resolve().parents[1]
FILES=[('0x1000','bootloader.bin'),('0x8000','partitions.bin'),('0xe000','boot_app0.bin'),('0x10000','firmware.bin')]
manifest=json.loads((ROOT/'flash/SHA256.json').read_text())
for _,name in FILES:
    path=ROOT/'flash'/name
    if not path.exists() or hashlib.sha256(path.read_bytes()).hexdigest()!=manifest[name]:
        raise SystemExit('Firmware file is missing or damaged: '+name+'\nPlease extract a fresh copy of the package.')
print("Moonbase Signals — ESP32-2432S028R / ILI9341")
print('This installs the game on the connected ESP32. Your microSD files stay intact.\n')
ports=[p for p in serial.tools.list_ports.comports() if p.vid is not None]
if not ports:
    raise SystemExit('No USB serial board found. Connect the screen with a USB DATA cable and try again.')
for i,p in enumerate(ports,1):print(f'{i}. {p.device} — {p.description}')
if len(sys.argv)>1:
    port=sys.argv[1]
    if port not in [p.device for p in ports]:raise SystemExit('Requested port is not an attached USB serial device.')
else:
    try:
        choice=int(input('\nChoose the number for the ESP32 screen: '))
        if choice<1 or choice>len(ports):raise ValueError()
        port=ports[choice-1].device
    except (ValueError,EOFError):raise SystemExit('No port selected; nothing was flashed.')
cmd=[sys.executable,'-m','esptool','--chip','esp32','--port',port,'--baud','230400',
     '--before','default_reset','--after','hard_reset','write_flash','--flash_mode','dio','--flash_freq','40m','--flash_size','4MB']
for offset,name in FILES:cmd.extend([offset,str(ROOT/'flash'/name)])
result=subprocess.run(cmd)
if result.returncode:raise SystemExit('Flashing did not finish. Check the cable and port, then try again. The SD card has not been changed.')
print('\nFirmware written and verified. Insert the prepared SD card with power off, then start the screen.')
print('On first boot, press the four calibration crosses and tap to begin.')
