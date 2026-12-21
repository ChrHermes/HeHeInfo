#!/bin/bash
set -euo pipefail
umask 077
cd "$(dirname "$0")/.."
port="${1:-/dev/cu.usbserial-110}"
core="${PLATFORMIO_CORE_DIR:-$HOME/.platformio}"
for env in .venv ../DeskJockey/.venv; do
  if [[ -x "$env/bin/pio" ]]; then export PATH="$PWD/$env/bin:$PATH"; break; fi
done
pio run -d firmware -e e32r40t-demo
python3 - "$port" "$core" <<'PY'
import re, subprocess, sys, time
from pathlib import Path
import serial

port, core = sys.argv[1:]
tool = Path(core)/"packages/tool-esptoolpy/esptool.py"
cmd = [sys.executable, str(tool), "--chip", "esp32", "--port", port]
probe = subprocess.run(cmd+["flash_id"], stdout=subprocess.PIPE, text=True)
info = probe.stdout
print(info)
if probe.returncode:
    sys.exit("ESP32 nicht erreichbar. Port und USB-Verbindung prüfen. Kein Upload.")
size = re.search(r"Detected flash size: (\d+)MB", info)
if not size or int(size[1]) not in (4,8,16):
    sys.exit("Flashgröße nicht unterstützt. Kein Upload.")
length = int(size[1])*1024*1024
folder = Path(".build/backups")
folder.mkdir(parents=True, exist_ok=True)
for attempt in (1, 2):
    backup = folder / f"esp32-{time.time_ns()}.bin"
    partial = backup.with_suffix(".part")
    print(f"Sicherung {attempt}/2 mit 115200 Baud, bitte einige Minuten warten.", flush=True)
    result = subprocess.run(cmd+["--baud","115200","read_flash","0",str(length),str(partial)])
    if result.returncode == 0 and partial.is_file() and partial.stat().st_size == length:
        partial.rename(backup)
        break
    partial.unlink(missing_ok=True)
    if attempt == 1:
        print("Lesefehler. Verbinde erneut …", flush=True)
        time.sleep(2)
else:
    sys.exit("Sicherung fehlgeschlagen. Kein Upload. USB-Kabel und Port prüfen.")
print("Sicherung:", backup.resolve(), flush=True)
subprocess.run(["pio","run","-d","firmware","-e","e32r40t-demo","-t","upload",
                "--upload-port",port], check=True)
with serial.Serial(port,115200,timeout=.25) as device:
    device.dtr=False
    device.rts=True
    time.sleep(.15)
    device.reset_input_buffer()
    device.rts=False
    until=time.monotonic()+12
    data=b""
    while time.monotonic()<until:
        chunk=device.read(512)
        data+=chunk
        print(chunk.decode(errors="replace"),end="",flush=True)
        if b"HeHeInfo DEMO ready" in data:
            sys.exit(0)
    sys.exit("Upload abgeschlossen, Startmeldung nicht empfangen. Display prüfen.")
PY
