"""Repeat the two read-only VRR station checks using Python 3."""
import json
import re
import sys
from urllib.request import urlopen

failed = False
for stop, expected in (("18287", "Benrather Straße U"), ("18234", "Steinstr./Königsallee")):
    station = "de:05111:" + stop
    url = ("https://openservice.vrr.de/openservice/XML_DM_REQUEST?"
           "outputFormat=rapidJSON&version=11.0.6.72&type_dm=stop&name_dm="
           + station + "&mode=direct&useRealtime=1&limit=20&includedMeans=checkbox&inclMOT_2=on")
    try:
        with urlopen(url, timeout=15) as response:
            data = json.load(response)
        location = data["locations"][0]
        if location["id"] != station or expected not in location["name"]:
            raise ValueError(f"Unerwartete Station {location.get('name')}")
        events = data["stopEvents"]
        if not isinstance(events, list):
            raise ValueError("Keine Abfahrtsliste")
        lines = set()
        for event in events:
            tr = event["transportation"]
            line = tr.get("disassembledName") or tr.get("number", "")
            if re.fullmatch(r"U[0-9]+", line) and tr["product"]["class"] == 2:
                lines.add(line + " " + tr["destination"]["name"])
        print(station, location["name"], sorted(lines) or "aktuell keine U-Bahn")
    except (OSError, KeyError, TypeError, IndexError, ValueError) as error:
        print(station, error, file=sys.stderr)
        failed = True
sys.exit(int(failed))
