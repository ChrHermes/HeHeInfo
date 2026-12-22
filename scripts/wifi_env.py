"""Generate a private header without putting credentials on compiler command lines."""
from pathlib import Path
import os
import hashlib
import secrets


def read_values(path):
    values = {}
    if path is not None and path.exists():
        for number, line in enumerate(path.read_text(encoding="utf-8-sig").splitlines(), 1):
            key, sep, value = line.partition("=")
            key = key.strip()
            if key not in ("WIFI_SSID", "WIFI_PASSWORD", "SECONDARY_WIFI_SSID",
                           "SECONDARY_WIFI_PASSWORD", "SUPERADMIN_PASSWORD"):
                continue
            if not sep or key in values:
                raise ValueError(f".env Zeile {number}: ungültiger oder doppelter Eintrag")
            value = value.strip()
            if value.startswith(("'", '"')):
                if len(value) < 2 or value[-1] != value[0]:
                    raise ValueError(f".env Zeile {number}: Anführungszeichen prüfen")
                value = value[1:-1]
            values[key] = value.encode()
    return values


def superadmin(path, salt):
    password = read_values(path).get("SUPERADMIN_PASSWORD", b"")
    if not password:
        return b""
    if len(password) > 96 or any(c < 32 or c > 126 for c in password):
        raise ValueError(".env: SUPERADMIN_PASSWORD muss 1–96 druckbare ASCII-Zeichen enthalten")
    return salt + hashlib.pbkdf2_hmac("sha256", password, salt, 10000)


def generate(path):
    values = read_values(path)
    def literal(data):
        return '"' + ''.join('\\%03o' % b for b in data) + '"'

    header = "#pragma once\n"
    for prefix, macro in (("", "INITIAL"), ("SECONDARY_", "SECONDARY")):
        ssid = values.get(prefix + "WIFI_SSID", b"")
        password = values.get(prefix + "WIFI_PASSWORD", b"")
        if len(ssid) > 32 or (password and (not ssid or not 8 <= len(password) <= 63)):
            raise ValueError(f".env: {prefix}WIFI_SSID bis 32 Byte, Passwort leer oder 8–63 Byte")
        if any(b < 32 or b == 127 for b in ssid + password):
            raise ValueError(f".env: {prefix}WIFI enthält Steuerzeichen")
        header += f"#define {macro}_SSID {literal(ssid)}\n#define {macro}_PASSWORD {literal(password)}\n"
    return header


if "Import" in globals() or "Import" in dir(__builtins__):
    Import("env")
    root = Path(env["PROJECT_DIR"]).parent
    target = root / ".build" / env["PIOENV"] / "wifi_seed.h"
    target.parent.mkdir(parents=True, exist_ok=True)
    path = None if env["PIOENV"] == "e32r40t-ota" else root / ".env"
    data = generate(path)
    if path:
        saltfile = target.parent / "superadmin.salt"
        if not saltfile.exists():
            saltfile.write_bytes(secrets.token_bytes(16))
        salt = saltfile.read_bytes()
        if len(salt) != 16:
            raise ValueError("Invalid superadmin.salt")
        verifier = superadmin(path, salt)
        if verifier:
            data += "#define SUPERADMIN_VERIFIER {" + ",".join(map(str, verifier)) + "}\n"
    if not target.exists() or target.read_text() != data:
        with os.fdopen(os.open(target, os.O_CREAT | os.O_TRUNC | os.O_WRONLY, 0o600), "w") as out:
            out.write(data)
    env.Append(CPPPATH=[str(target.parent)])
