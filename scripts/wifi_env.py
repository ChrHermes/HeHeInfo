"""Generate a private header without putting credentials on compiler command lines."""
from pathlib import Path
import os


def generate(path):
    values = {}
    if path is not None and path.exists():
        for number, line in enumerate(path.read_text(encoding="utf-8-sig").splitlines(), 1):
            key, sep, value = line.partition("=")
            key = key.strip()
            if key not in ("WIFI_SSID", "WIFI_PASSWORD"):
                continue
            if not sep or key in values:
                raise ValueError(f".env Zeile {number}: ungültiger oder doppelter Eintrag")
            value = value.strip()
            if value.startswith(("'", '"')):
                if len(value) < 2 or value[-1] != value[0]:
                    raise ValueError(f".env Zeile {number}: Anführungszeichen prüfen")
                value = value[1:-1]
            values[key] = value.encode()
    ssid, password = values.get("WIFI_SSID", b""), values.get("WIFI_PASSWORD", b"")
    if len(ssid) > 32 or (password and (not ssid or not 8 <= len(password) <= 63)):
        raise ValueError(".env: SSID bis 32 Byte, WLAN-Passwort leer oder 8–63 Byte")
    if any(b < 32 or b == 127 for b in ssid + password):
        raise ValueError(".env: Steuerzeichen sind nicht zulässig")
    def literal(data):
        return '"' + ''.join('\\%03o' % b for b in data) + '"'
    return "#pragma once\n#define INITIAL_SSID %s\n#define INITIAL_PASSWORD %s\n" % (
        literal(ssid), literal(password))


if "Import" in globals() or "Import" in dir(__builtins__):
    Import("env")
    root = Path(env["PROJECT_DIR"]).parent
    target = root / ".build" / env["PIOENV"] / "wifi_seed.h"
    target.parent.mkdir(parents=True, exist_ok=True)
    data = generate(None if env["PIOENV"] == "e32r40t-ota" else root / ".env")
    if not target.exists() or target.read_text() != data:
        with os.fdopen(os.open(target, os.O_CREAT | os.O_TRUNC | os.O_WRONLY, 0o600), "w") as out:
            out.write(data)
    env.Append(CPPPATH=[str(target.parent)])
