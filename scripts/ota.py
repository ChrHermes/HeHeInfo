"""Upload the USB build with Arduino's bundled espota without CLI secrets."""
import argparse
import getpass
import importlib.util
import os
from pathlib import Path
import sys

project = Path(__file__).resolve().parents[1]
parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument("host", nargs="?", default="heheinfo.local")
parser.add_argument("--check", action="store_true", help="Check tools only")
args = parser.parse_args()
core = Path(os.environ.get("PLATFORMIO_CORE_DIR", Path.home()/".platformio"))
tool = core/"packages/framework-arduinoespressif32/tools/espota.py"
image = project/"firmware/.pio/build/e32r40t/firmware.bin"
if not tool.is_file() or not image.is_file():
    sys.exit("Zuerst pio run -d firmware -e e32r40t ausführen")
spec = importlib.util.spec_from_file_location("espota", tool)
ota = importlib.util.module_from_spec(spec)
spec.loader.exec_module(ota)
if args.check:
    print("espota und Firmware vorhanden")
    sys.exit(0)
password = getpass.getpass("OTA-Passwort des Geräts: ")
if not password:
    sys.exit("Leeres Passwort")
sys.exit(ota.main(["-i", args.host, "-a", password, "-f", str(image), "-r"]))
