# HeHeInfo

Eigenständiger Düsseldorfer U-Bahn-Monitor für das LCDWIKI E32R40T. Der ESP32 ruft den VRR direkt per HTTPS ab. Eine Bridge oder Home Assistant wird nicht benötigt.

![Übersicht im Demo-Modus](docs/overview.png)

Tippe auf die obere oder untere Hälfte, um sechs Abfahrten zu sehen. Die Schaltfläche rechts oben führt zurück. Nach 30 Sekunden wechselt die Ansicht automatisch zur Übersicht.

![Benrather Straße](docs/detail.png)
![Steinstraße mit Ausfall](docs/stein.png)

Die Vorschauen stammen aus dem C++-Zeichencode mit simuliertem TFT. Farben und Rundungen können auf dem Panel abweichen. Die Beispieldaten sind fiktiv.

## Installation und erster Start

Benötigt werden Python 3, PlatformIO Core und ein USB-Datenkabel. Alle Befehle im Projektstamm ausführen. In VS Code kann auch der Ordner `firmware` direkt mit PlatformIO geöffnet werden.

```sh
python3 -m venv .venv
source .venv/bin/activate
python -m pip install platformio==6.1.18
pio run -d firmware -e e32r40t-demo
pio device list
```

Der erste Build lädt das ESP32-Paket sowie TFT_eSPI und ArduinoJson. Unter macOS den zum Board gehörenden Port durch Abziehen und Anstecken identifizieren. Den Beispielport ersetzen. Beim ersten Flash wird die vorhandene Anwendung samt Partitionstabelle überschrieben.

```sh
pio run -d firmware -e e32r40t-demo -t upload --upload-port /dev/cu.usbserial-XXXX
pio device monitor --port /dev/cu.usbserial-XXXX --baud 115200
```

Die Demo funktioniert offline. Die Uhr läuft ab 18:42 Uhr weiter, die Beispielminuten bleiben konstant. Das Standardprofil ist der Livebetrieb (`e32r40t`). Die Demo wird explizit mit `-e e32r40t-demo` oder `scripts/flash-demo.sh` gewählt. Bei einem Verbindungsfehler im Livebetrieb werden keine Demodaten eingeblendet.

**Touch kalibrieren** bei vertauschten Achsen oder ungenauen Treffern. EN kurz drücken und unmittelbar nach dem Loslassen BOOT gedrückt halten, bis die Eckmarkierungen erscheinen. Dann BOOT loslassen und die vier Markierungen nacheinander antippen. BOOT bereits während Reset startet den ROM-Downloader. Die Kalibrierung bleibt im NVS erhalten. [Hardware und Prüfliste](docs/HARDWARE.md)

## WLAN beim ersten Start

Die Demo und das Liveprofil verwenden dieselben Einstellungen. Vor dem Bauen im Projektstamm mit `cp -n .env.example .env` die lokale Datei anlegen und ausfüllen.

```dotenv
WIFI_SSID="Mein WLAN"
WIFI_PASSWORD="Mein WLAN-Passwort"
```

Der ESP32 verwendet 2,4 GHz. Die SSID darf 1–32 UTF-8-Bytes und das Passwort 8–63 Bytes enthalten. Für ein offenes Netz das Passwort leer lassen. Einfache oder doppelte Anführungszeichen außen sind optional. Leerzeichen am Rand bleiben innerhalb der Anführungszeichen erhalten. Zeichen wie `#`, `$`, `=` und Backslashes werden im Wert wörtlich übernommen. Kommentare auf eigene Zeilen schreiben.

PlatformIO liest die Datei bei jedem Build über `scripts/wifi_env.py`. Der ESP32 speichert die eingebauten Daten beim ersten Start mit konfigurierter SSID im nichtflüchtigen Speicher (NVS). Bereits gespeicherte WLAN-Daten haben bei jedem Neustart und nach normalen Firmware-Updates Vorrang, auch bei einer geänderten oder entfernten `.env`. Ein WLAN-Wechsel erfolgt über das Webformular. Bei leerer `.env` dienen die bisherigen Werte aus `heheinfo.local.h` als Ersatz. Ohne WLAN bleibt die Demo offline bedienbar.

**Vertraulich behandeln** – `.env`, erzeugte Header unter `.build/`, Firmware-Binärdateien und Flash-Sicherungen können Zugangsdaten enthalten. Das NVS ist hier unverschlüsselt. Diese Dateien nicht veröffentlichen. Bei Bedarf nach erfolgreichem Erststart die Zugangsdaten aus der lokalen Build-Konfiguration entfernen und erneut bauen und flashen. Das löscht keine alten Sicherungen.

## Einstellungen am Display und im Browser

Unten rechts auf **Menü** tippen. Mit **−** und **+** die Helligkeit für Tag und Nacht (1–255) und die Startstunden einstellen. Der Tag beginnt vor der Nacht. **Speichern** übernimmt die Werte dauerhaft. **Abbruch** oder zwei Minuten ohne Berührung verwerfen offene Änderungen. Im Demomodus gilt die simulierte Uhrzeit.

Unter **Menü → WLAN / Web** stehen IP-Adresse und Web-Passwort. Im selben Netzwerk [heheinfo.local](http://heheinfo.local/) oder die angezeigte IP per HTTP öffnen. Benutzername ist `admin`. Das zufällige Web-Passwort wechselt nach jedem Neustart. Die Webseite zeigt das gespeicherte WLAN ohne dessen Passwort. Anzeige und WLAN lassen sich unabhängig speichern. Beim WLAN-Wechsel startet das Gerät neu.

Falls der Controller im LAN nicht erreichbar ist, **Setup-Netz einschalten** antippen. Mit **HeHeInfo-Setup** und dem angezeigten Web-Passwort verbinden. Bei der Meldung „Kein Internet“ verbunden bleiben. [192.168.4.1](http://192.168.4.1/) aufrufen und mit `admin` und demselben Passwort anmelden. Das Setup-Netz endet nach zehn Minuten, beim Neustart oder durch manuelles Ausschalten. Bei fehlerhaften WLAN-Daten darüber erneut einrichten.

Die Weboberfläche nutzt HTTP ohne Transportverschlüsselung. Nur in einem vertrauenswürdigen LAN oder direkt im geschützten Setup-Netz verwenden und keine Ports ins Internet weiterleiten.

## Livebetrieb

```sh
cp -n firmware/include/config.example.h firmware/include/heheinfo.local.h
```

Die lokale Headerdatei ist optional. Sie dient dem OTA-Passwort und den Vorgabewerten für die Anzeige. Bei leerem OTA-Passwort bleibt OTA abgeschaltet. Voreingestellt sind 200 ab 07:00 und 25 ab 22:00 Uhr Ortszeit.

```sh
pio run -d firmware -e e32r40t
pio run -d firmware -e e32r40t -t upload --upload-port /dev/cu.usbserial-XXXX
```

Ohne SSID meldet das Liveprofil „WLAN konfigurieren“. Über das Display lässt sich das Setup-Netz auch dann aktivieren.

### OTA

Zuerst das Liveprofil mit gesetztem OTA-Passwort über USB installieren. Danach im selben vertrauenswürdigen LAN das Liveprofil erneut bauen und übertragen.

```sh
pio run -d firmware -e e32r40t
python3 scripts/ota.py --check
python3 scripts/ota.py heheinfo.local
```

Alternativ die Geräte-IP verwenden. Die verdeckte Eingabe erwartet das bisherige Passwort. Der Helfer nutzt espota.py aus dem installierten Arduino-Paket und die zuletzt gebaute Live-Binärdatei. Bei einer geänderten Partitionstabelle erneut per USB flashen. ArduinoOTA nur im lokalen Netz verwenden, ohne Portfreigabe. Während eines VRR-Abrufs kann der OTA-Start verzögert sein.

## Daten und Anzeige

Beide Stationskennungen wurden am 21.12.2026 per [VRR OpenService](https://www.opendata-oepnv.de/ht/de/api) mit XML_DM_REQUEST und rapidJSON live abgefragt.

| Kennung | Antwort in locations[0].name | Beispiele aus der gefilterten Abfrage |
|---|---|---|
| de:05111:18287 | Düsseldorf, Benrather Straße U | U72 Ratingen Mitte und D-Benrath Btf |
| de:05111:18234 | Düsseldorf, Steinstr./Königsallee | U75 Neuss Hauptbahnhof und D-Vennhauser Allee |

Die Abfrage lässt beide Richtungen zu und fordert je 20 Ereignisse mit inclMOT_2 an. Der Client prüft die Stations-ID, die Linienbezeichnung U plus Ziffern und die Produktklasse 2, sofern geliefert. Er sortiert nach Prognose, ersatzweise Sollzeit. Pro Station bleiben zwölf Einträge zum Nachrücken im Speicher.

- Die Anzeige rundet auf volle Minuten auf. Eine Tilde markiert reine Sollzeiten. Abgefahrene Einträge verschwinden lokal.
- Erkannte Ausfälle erscheinen zur Sollzeit mit „Ausfall“. Die Zeile ersetzt die Minutenangabe.
- Das Gerät fragt je Station alle 30 Sekunden ab. Fehler lassen die letzte gültige Liste erhalten. Nach 90 Sekunden werden die Zeiten ausgeblendet. Der Datenstand bezieht sich auf den letzten erfolgreichen Abruf.
- Nach dem Start wartet HTTPS auf eine plausible Systemzeit. Nach der WLAN-Verbindung liefern der NTP-Pool (`pool.ntp.org`, `0.pool.ntp.org`, `1.pool.ntp.org`) und die POSIX-Regel für Europe/Berlin die Ortszeit inklusive Sommerzeit. Für die Abfahrten rechnet die Firmware in UTC.

## Aufbau und Tests

Wie bei DeskJockey liegen PlatformIO und Arduino-Code in `firmware/`. Das Projekt enthält eigene Kopien der RenderClock und des öffentlichen CA-Bundles aus DeskJockey (certifi 2026.11.20). Für die Matrixanzeige und den Testfall dienten layout.py, abfahrten.py und demo.json aus Rheinbahn_Abfahrtsmonitor.zip als Vorlage. Weder das Archiv noch DeskJockey werden für den Build benötigt.

| Modul | Aufgabe |
|---|---|
| include/boards/display.h und src/panel.cpp | SPI, TFT, Touch, Kalibrierung und PWM |
| src/control.cpp und include/options.h | Displaymenü, Webformulare, NVS, WLAN und Reconnect |
| src/net/service.cpp | NTP, OTA und getrennte FreeRTOS-Queues |
| src/net/vrr.cpp und include/net/rapid.h | TLS mit CA-Prüfung, HTTP/1.0, gefiltertes Stream-Parsing mit 32 KiB Dokumentbudget |
| include/model.h | Abfahrten, Ablaufzeiten und Navigation über Page und Navigation |
| src/ui.cpp | Geänderte Zeilen über einen 480 × 48 Pixel großen 8-Bit-Puffer zeichnen |
| src/main.cpp | Eingabe, nicht blockierender Empfang und Render-Takt |

Für weitere Ansichten Page und Navigation erweitern und einen eigenen Renderer anbinden. Der VRR-Abruf läuft auf Core 0 mit Idle-Priorität. Nur der UI-Loop greift auf den gemeinsamen Display- und Touch-Bus zu.

Nach dem Demo-Build mit einem C++14-Compiler testen.

```sh
./scripts/test.sh
python3 scripts/check_vrr.py
```

Der erste Befehl läuft offline und schreibt drei PPM-Bilder nach `.build/`. Er prüft unter anderem die Referenzdaten, große irrelevante JSON-Felder, Prognosen, Ausfälle, Alterung, die 30-Sekunden-Grenze über einen millis-Überlauf und den pixelgleichen Rückweg aus beiden Ansichten. Der zweite Befehl benötigt Internet. Der ESP32 hat im Liveprofil beide Stationen in drei aufeinanderfolgenden Abrufzyklen erfolgreich aktualisiert. Die Haltestellen sind derzeit zentral in `firmware/include/model.h` hinterlegt. Eine spätere Auswahl über die Einstellungen ist vorgesehen.
