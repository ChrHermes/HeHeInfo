# HeHeInfo

HeHeInfo zeigt Düsseldorfer Abfahrten und optional Werte aus Home Assistant auf dem 4-Zoll-Display des LCDWIKI E32R40T. Der ESP32 ruft den VRR direkt per HTTPS ab. Der Abfahrtsmonitor funktioniert eigenständig.

![Übersicht im Demo-Modus](docs/overview.png)

Tippe auf die obere oder untere Hälfte, um sechs Abfahrten zu sehen. Die Schaltfläche rechts oben führt zurück. Nach 30 Sekunden wechselt die Ansicht automatisch zur Übersicht.

![Benrather Straße](docs/detail.png)
![Steinstraße mit Ausfall](docs/stein.png)

Die Vorschauen stammen aus dem C++-Zeichencode mit simuliertem TFT. Farben und Rundungen können auf dem Panel abweichen. Die Beispieldaten sind fiktiv.

## Zuhause mit Home Assistant

![Zuhause mit simulierten Beispielwerten](docs/home.png)

**Zuhause** links neben **Menü** öffnet die Kacheln aus beiden Abfahrtsansichten. **Abfahrten** führt sofort zur Übersicht. Nach 60 Sekunden ohne Berührung kehrt das Gerät automatisch dorthin zurück. Jede Berührung startet die Frist neu. Eingehende Daten ändern die Frist nicht.

**Zuhause startet als Demo**, auch wenn der Abfahrtsmonitor bereits Live-Daten empfängt. **Kommen** und **Gehen** zeigen für vier Sekunden eine Bestätigung am Gerät. In der Demo wird keine Aktion an Home Assistant weitergegeben. Der VRR-Abruf läuft unabhängig weiter.

### Live-Betrieb mit Home Assistant

1. Im [Webmenü](http://heheinfo.local/) unter **Zuhause · Home Assistant** den Schlüssel kopieren. Der Login steht am Gerät unter **Menü → WLAN / Web**. Die Umschaltung ist in den Profilen Live und OTA verfügbar.
2. In Home Assistants `secrets.yaml` die Zeile `heheinfo_auth: "Bearer DEIN_SCHLUESSEL"` ergänzen. Der Schlüssel bleibt über Neustarts erhalten. HTTP ist unverschlüsselt. Nur im vertrauten lokalen Netz verwenden.
3. Aus [home-assistant.yaml](docs/home-assistant.yaml) den Abschnitt `rest_command` in die HA-Konfiguration übernehmen. Vorhandene Abschnitte erweitern. Beide URLs müssen vom HA-Host aus erreichbar sein. Bei Problemen mit mDNS eine feste lokale Adresse verwenden.
4. Konfiguration prüfen und Home Assistant neu starten. Im Webmenü **Live-Daten und Aktionen aktivieren** wählen. Die Wahl bleibt nach einem Neustart erhalten. **Zur Demo wechseln** verwirft ausstehende Aktionen. Die HA-Automationen bei längerem Demobetrieb deaktivieren.
5. Unter **Einstellungen → Geräte & Dienste → Helfer** zwei Auswahl-Helfer mit den IDs `input_select.heheinfo_balkontuer_schlafzimmer` und `input_select.heheinfo_balkontuer_buero` anlegen. Optionen in dieser Reihenfolge sind `Unbekannt`, `Offen`, `Zu`. Keinen festen Startwert setzen.
6. Im HA-Automationseditor die vier Listeneinträge aus dem Beispiel einzeln im YAML-Modus anlegen. Entitäts-IDs und Labels prüfen. Für eine reine Anzeige nur **Zuhause aktualisieren** und **Balkontueren merken** aktivieren.

**Balkontüren** speichert pro Kontakt jede Meldung „Offen“ oder „Zu“. Bei einem Ausfall verwendet die Anzeige den letzten gespeicherten Wert und ergänzt „(zuletzt)“. Ein offener Kontakt reicht für „Offen“. „Alle zu“ erfordert zwei bekannte geschlossene Kontakte. Sonst erscheint `--`.

**Licht** zählt eingeschaltete Licht- und Schalterentitäten mit dem HA-Label `lampe` am Gerät oder der Entität. Das Label `hauptschalter` schließt sie aus. „(teilweise)“ kennzeichnet eine unvollständige Zählung, `--` fehlende Daten. Das Label nur Geräten zuweisen, deren Licht- und Schalterentitäten gemeinsam ausgeschaltet werden dürfen.

**Kommen und Gehen** erzeugt die Ereignisse `heheinfo_kommen` und `heheinfo_gehen`. **Lampen schalten** reagiert darauf und schaltet beim Kommen die Beistellleuchte im Flur ein, beim Gehen alle so ermittelten Lampen aus. Auch manuell ausgelöste Ereignisse schalten Geräte. Unerreichbare Lampen können den Befehl verpassen. Für einen Test ohne Schalten zuerst **Lampen schalten** deaktivieren.

Die [RESTful Command Integration](https://www.home-assistant.io/integrations/rest_command/) sendet alle 30 Sekunden mit `POST /api/home` ein JSON-Array aus ein bis sechs Paaren, etwa `[["Wohnzimmer","21,4 °C|47 %"],["Wetter draussen","8,2 °C|Wolkig"]]`. Nach der Temperatur trennt `|` einen kurzen Zusatzwert ab. Pro Text sind 1–31 UTF-8-Bytes erlaubt, insgesamt höchstens 768 Bytes. Kurze Texte wählen, lange Anzeigen werden gekürzt oder Zusatzwerte bei Platzmangel ausgeblendet. Jede gültige Meldung ersetzt alle Kacheln. Nach zwei Minuten ohne Daten werden die Werte ausgeblendet. HTTP 204 bestätigt den Empfang, 400 meldet ungültige Daten, 401 einen falschen Schlüssel und 409 die aktive Demo.

Die zweite Automation fragt alle drei Sekunden mit `POST /api/home/action` nach einer Aktion. Erst nach der ersten Abfrage nehmen die Tasten Live-Aufträge an. Nach zehn Sekunden ohne Abfrage sind sie gesperrt. Der ESP32 gibt jeden Tastendruck höchstens einmal aus. Während ein Auftrag wartet, bleibt ein weiterer Tastendruck wirkungslos. Nach acht Sekunden verfällt ein nicht abgeholter Auftrag. Die Rückmeldung am Display bestätigt die Übergabe an die HTTP-Antwort. Ob das Ereignis erzeugt wurde, zeigt die Ablaufverfolgung der Automation in Home Assistant.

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
SECONDARY_WIFI_SSID=
SECONDARY_WIFI_PASSWORD=
SUPERADMIN_PASSWORD=
```

Der ESP32 verwendet 2,4 GHz. Die SSID darf 1–32 UTF-8-Bytes und das Passwort 8–63 Bytes enthalten. Für ein offenes Netz das Passwort leer lassen. Einfache oder doppelte Anführungszeichen außen sind optional. Leerzeichen am Rand bleiben innerhalb der Anführungszeichen erhalten. Zeichen wie `#`, `$`, `=` und Backslashes werden im Wert wörtlich übernommen. Kommentare auf eigene Zeilen schreiben.

PlatformIO liest die Datei bei jedem Build über `scripts/wifi_env.py`. Der ESP32 speichert die eingebauten Daten beim ersten Start mit konfigurierter SSID im nichtflüchtigen Speicher (NVS). Bereits gespeicherte Daten des Hauptnetzes haben bei jedem Neustart und nach normalen Firmware-Updates Vorrang, auch bei einer geänderten oder entfernten `.env`. Ein WLAN-Wechsel erfolgt über das Webformular. Bei leerer `.env` dienen die bisherigen Werte aus `heheinfo.local.h` als Ersatz. Ohne WLAN bleibt die Demo offline bedienbar.

Das optionale Zweit-WLAN wird separat gespeichert. Die Profile `e32r40t` und `e32r40t-demo` aktualisieren es beim Start auch auf bereits eingerichteten Geräten. Eine leere oder fehlende `SECONDARY_WIFI_SSID` entfernt es in diesen Profilen. Das Profil `e32r40t-ota` behält beide gespeicherten Netze bei.

Beim Start versucht HeHeInfo zuerst das Hauptnetz. Ohne Verbindung wechselt es nach jeweils 15 Sekunden zum anderen Netz. Eine bestehende Verbindung zum Zweit-WLAN bleibt bis zum Abbruch oder Neustart aktiv. Das Webformular ändert nur das Hauptnetz.

**Vertraulich behandeln** – `.env`, erzeugte Header unter `.build/`, Firmware-Binärdateien und Flash-Sicherungen können Zugangsdaten enthalten. Das NVS ist hier unverschlüsselt. Diese Dateien nicht veröffentlichen. Bei Bedarf nach erfolgreichem Erststart die Zugangsdaten aus der lokalen Build-Konfiguration entfernen und erneut bauen und flashen. Das löscht keine alten Sicherungen.

## Einstellungen am Display und im Browser

Unter **Menü** mit **−** und **+** das VRR-Intervall pro Station (10–60 Sekunden in 5er-Schritten) und die Rückkehrzeit von **Zuhause** (10–240 Sekunden in 10er-Schritten) einstellen. **Speichern** übernimmt die Werte dauerhaft. **Abbruch** oder zwei Minuten ohne Berührung verwerfen offene Änderungen.

Im Browser unter **Anzeige** stehen beide Intervalle sowie die Helligkeit für Tag und Nacht (1–255) und deren Startstunden. Helligkeit und Startstunden lassen sich ausschließlich dort einstellen. Der Tag beginnt vor der Nacht. Im Demomodus gilt die simulierte Uhrzeit.

Unter **Menü → WLAN / Web** stehen IP-Adresse und Web-Passwort. Im selben Netzwerk [heheinfo.local](http://heheinfo.local/) oder die angezeigte IP per HTTP öffnen. Benutzername ist `admin`. Das zufällige Web-Passwort wechselt nach jedem Neustart. Die Webseite zeigt das gespeicherte WLAN ohne dessen Passwort. Anzeige und WLAN lassen sich unabhängig speichern. Beim WLAN-Wechsel startet das Gerät neu.

Optional gibt es einen zweiten Web-Login mit dem Benutzernamen `superadmin`. Dafür in der lokalen `.env` ein eigenes, zufälliges `SUPERADMIN_PASSWORD` mit 1 bis 96 druckbaren ASCII-Zeichen eintragen. Das Passwort bleibt nach Neustarts gleich und erscheint nicht auf dem Display. Beide Konten haben dieselben Rechte einschließlich Firmware-Updates. Der Zugang zum Setup-WLAN verwendet weiterhin nur das wechselnde Display-Passwort.

Die Profile `e32r40t` und `e32r40t-demo` übernehmen den Passwort-Prüfwert beim Start in den NVS. Für Änderungen neu bauen und installieren. Bei leerem oder fehlendem Eintrag deaktivieren diese Profile den Zugang. Das Profil `e32r40t-ota` erhält den vorhandenen Prüfwert. Das Web-Login verwendet HTTP Basic ohne Verschlüsselung. Verwende ein eigenes Passwort und nur ein vertrauenswürdiges Netz.

Falls der Controller im LAN nicht erreichbar ist, **Setup-Netz einschalten** antippen. Mit **HeHeInfo-Setup** und dem angezeigten Web-Passwort verbinden. Bei der Meldung „Kein Internet“ verbunden bleiben. [192.168.4.1](http://192.168.4.1/) aufrufen und mit `admin` und demselben Passwort anmelden. Das Setup-Netz endet nach zehn Minuten, beim Neustart oder durch manuelles Ausschalten. Bei fehlerhaften WLAN-Daten darüber erneut einrichten.

Die Weboberfläche nutzt HTTP ohne Transportverschlüsselung. Nur in einem vertrauenswürdigen LAN oder direkt im geschützten Setup-Netz verwenden und keine Ports ins Internet weiterleiten.

### Zwei Haltestellen und Lieblingsverbindungen

Im Liveprofil gibt es unter **Haltestellen** zwei unabhängige Bereiche, **Oben** und **Unten**. Voreingestellt sind Benrather Straße U und Steinstraße / Königsallee U, jeweils ohne Favorit. Die Offline-Demo verwendet weiterhin ihre Beispieldaten.

1. Im gewünschten Bereich Stadt und Haltestellenname eingeben, etwa „Düsseldorf Heinrich“. Mit **Haltestelle suchen** die VRR-Suche starten.
2. Einen U-Bahn-Halt auswählen und **Linien und Richtungen laden** drücken. Für die bestehende Haltestelle führt **Favorit wählen** direkt zur Linienauswahl.
3. Eine Kombination aus Linie und Fahrziel oder **Kein Favorit** wählen und speichern. Die Änderung gilt nur für diese Displayhälfte und bleibt nach einem Neustart erhalten.

An allen Haltestellen zeigt **←** die Linienrichtung **R** und **→** die Linienrichtung **H**. Die Firmware liest dafür das vierte Feld der VRR-Linienkennung `transportation.id` aus. Es entspricht dem Feld `motDivaParams.direction` im XML-Format. Die geografische Bedeutung hängt von Linie und Haltestelle ab.

An der Benrather Straße U und Steinstraße / Königsallee weist **← zur Heinrich-Heine-Allee**. Nur an diesen beiden Stationen dient das Gleis (`location.properties.platformName`) als Ersatz, falls H oder R fehlt. Gleis 1 und 2 stehen für ← und →, an der Steinstraße zusätzlich 3 und 4 für ← und →. Bei unbekannter Richtung bleibt der Platz leer.

Das Herz markiert die nächste passende Abfahrt in der ersten Zeile der Übersicht und der Detailansicht. Die übrigen Zeilen bleiben zeitlich sortiert. Alle Texte verwenden dasselbe Zeichenraster. Die Stationsnamen sind um einen Pixel verstärkt. Lange Namen werden am Ende mit zwei Punkten gekürzt. Im Beispiel steht die U72 nach Benrath trotz 16 Minuten Wartezeit oben.

![Beispiel mit späterer Lieblingsfahrt](docs/favorite.png)

Die Auswahl stammt aus den nächsten bis zu 40 vom VRR gemeldeten Ereignissen. Sie umfasst daher nicht zwingend alle Linien des Tages. Bei identischer Linie zählen unterschiedliche Endziele als eigene Richtungen. Fehlt die gewählte Verbindung im aktuellen Zeitfenster, stehen alle Zeilen für andere Abfahrten in zeitlicher Reihenfolge zur Verfügung. Bei einer gültigen leeren Liste erscheint „Keine Abfahrten“. Der Favorit bleibt gespeichert und rückt automatisch wieder mit Herz an die erste Stelle, sobald eine passende Fahrt vorliegt.

## Livebetrieb

```sh
cp -n firmware/include/config.example.h firmware/include/heheinfo.local.h
```

Die lokale Headerdatei ist optional. Sie dient dem OTA-Passwort und den Vorgabewerten für die Anzeige. Bei leerem OTA-Passwort bleibt ArduinoOTA für die Kommandozeile abgeschaltet. Das Webupdate verwendet den Web-Login. Voreingestellt sind 200 ab 07:00 und 25 ab 22:00 Uhr Ortszeit.

```sh
pio run -d firmware -e e32r40t
pio run -d firmware -e e32r40t -t upload --upload-port /dev/cu.usbserial-XXXX
```

Ohne SSID meldet das Liveprofil „WLAN-Setup“. Über das Display lässt sich das Setup-Netz auch dann aktivieren.

### Firmware per Browser aktualisieren

Einmalig die Version mit Webupdate über USB installieren (Liveprofil wie oben). Danach sind Updates im lokalen Netzwerk möglich. Für ein Live-Update ohne eingebettete Zugangsdaten dieses Profil bauen:

```sh
pio run -d firmware -e e32r40t-ota
```

1. [Web-Einstellungen](http://heheinfo.local/) aufrufen und mit `admin` und dem Passwort unter **Menü → WLAN / Web** anmelden.
2. Unter **Firmware-Update** die Datei `firmware/.pio/build/e32r40t-ota/firmware.bin` auswählen. Auf dem Mac blendet **⌘ + Umschalt + .** versteckte Ordner ein.
3. **Update installieren** drücken und die Stromversorgung bis zum Neustart angeschlossen lassen. Danach die Seite neu laden und das neue Web-Passwort vom Display verwenden.

Das Profil `e32r40t-ota` ignoriert `.env` und `heheinfo.local.h`. Es nutzt das gespeicherte WLAN, den optionalen Superadmin-Prüfwert und die Anzeigeeinstellungen aus NVS. ArduinoOTA per Kommandozeile ist in diesem Profil abgeschaltet. Für eine geänderte Partitionstabelle ist USB erforderlich.

Der Upload schreibt in den inaktiven App-Slot. Erst nach Prüfung der HeHeInfo-Kennung und des ESP32-Images wird der neue Slot für den Start ausgewählt. Die Kennung schützt vor Verwechslungen und ist keine Signatur. Nur eigene, vertrauenswürdige Firmware verwenden. Das Webupdate verwendet HTTP im lokalen Netz. Bei Startproblemen nach einem Update kann eine erneute USB-Installation nötig sein.

### Optionales ArduinoOTA per Kommandozeile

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

Der ESP32 fordert die VRR-Antwort mit gzip an. Für komprimierte Antworten akzeptiert er einen einzelnen gzip-Datenstrom mit Standardkopf, maximal 20 KiB komprimiert und 256 KiB entpackt. Er prüft die Länge und CRC32, bevor er die Abfahrten übernimmt. Der Netzwerkprozess reserviert vor dem ersten TLS-Abruf ein 32-KiB-Fenster und verwendet es für beide Stationen und die Suche wieder. Er empfängt darin zunächst die komprimierte Antwort. Erst nach Freigabe der TLS-Puffer kopiert er die empfangenen Bytes in einen passend großen Puffer und nutzt das Fenster zum Entpacken. Fehlt der Speicher dafür, fordert er unkomprimierte Daten an. Falls eine gzip-Antwort mit HTTP 200 nicht verarbeitet werden kann, fordert er beim nächsten regulären Abruf dieser Station einmal unkomprimiert bis zu 20 Ereignisse an. Unkomprimierte Antworten liest er direkt aus dem HTTP-Datenstrom.

Bei „Daten veraltet“ das serielle Protokoll mit 115200 Baud prüfen. Erst „HTTP 200 OK“ bestätigt die erfolgreiche Verarbeitung. Die Diagnose nennt gzip- und JSON-Fehler, die WLAN-Signalstärke (RSSI in dBm) und den größten freien Heap-Block (maxBlock in Byte) nach dem Abruf.

Die Abfrage lässt beide Richtungen zu und fordert mit inclMOT_2 je 20 Ereignisse an, mit Favorit oder zur Linienauswahl bis zu 40. Bei Verbindungsfehlern, HTTP 408, Serverfehlern oder ungültigen Antworten versucht das Gerät den Favoritenabruf beim nächsten regulären Termin einmal mit 20 Ereignissen. Eine spätere Lieblingsfahrt kann dann vorübergehend außerhalb des Zeitfensters liegen. Einzelne Fahrten ohne lesbare Zeit überspringt der Client. Fehlt bei allen passenden Fahrten die Zeit, bleibt die letzte gültige Liste erhalten und der Abruf gilt als fehlgeschlagen. Der Client prüft die Stations-ID, die Linienbezeichnung U plus Ziffern und die Produktklasse 2, sofern geliefert. Er sortiert nach Prognose, ersatzweise Sollzeit. Pro Station bleiben zwölf Einträge zum Nachrücken im Speicher. Die nächste Lieblingsfahrt wird unabhängig davon gespeichert.

- Die Anzeige zeigt volle verbleibende Minuten. Bei 60 bis 119 Sekunden steht „1“, unter 60 Sekunden „sofort“. Eine Tilde vor der Minutenzahl markiert reine Sollzeiten.
- Verschwindet eine Fahrt während „sofort“ aus der Antwort, bleibt sie bis 30 Sekunden nach der zuletzt gemeldeten Abfahrtszeit sichtbar. Das gilt auch für Favoriten. Der Puffer ist keine Bestätigung, dass der Zug noch am Bahnsteig steht. Neue Prognosen und erkannte Ausfälle haben Vorrang. „Ausfall“ erscheint anstelle der Zeit und erhält keinen Puffer.
- Das Gerät fragt beide Stationen nacheinander ab. Pro Station wartet es nach dem Abschluss eines Abrufs mindestens zehn Sekunden bis zum nächsten Start. Das eingestellte Intervall gilt zusätzlich als Mindestabstand der Startzeiten. Ziel sind bei Standardeinstellung 10 bis 15 Sekunden pro Station. Langsame Antworten können den Abstand verlängern.
- Die Uhr läuft sekundengenau. Der gedimmte Hinweis „Stand 18:41“ zeigt die Uhrzeit des letzten erfolgreichen Abrufs minutengenau. In der Übersicht zählt der jüngste Abruf beider Stationen, in der Detailansicht nur die gewählte Station. Bei Fehlern bleibt die letzte gültige Liste erhalten. Nach 90 Sekunden werden die Zeiten ausgeblendet. Warnungen erscheinen in voller Helligkeit.

![Anzeige mit sofortiger Abfahrt, Sekunden und Datenstand](docs/age.png)

- Nach dem Start wartet HTTPS auf eine plausible Systemzeit. Nach der WLAN-Verbindung liefern der NTP-Pool (`pool.ntp.org`, `0.pool.ntp.org`, `1.pool.ntp.org`) und die POSIX-Regel für Europe/Berlin die Ortszeit inklusive Sommerzeit. Für die Abfahrten rechnet die Firmware in UTC.

## Aufbau und Tests

Wie bei DeskJockey liegen PlatformIO und Arduino-Code in `firmware/`. Das Projekt enthält eigene Kopien der RenderClock und des öffentlichen CA-Bundles aus DeskJockey (certifi 2026.11.20). Für die Matrixanzeige und den Testfall dienten layout.py, abfahrten.py und demo.json aus Rheinbahn_Abfahrtsmonitor.zip als Vorlage. Weder das Archiv noch DeskJockey werden für den Build benötigt.

| Modul | Aufgabe |
|---|---|
| include/boards/display.h und src/panel.cpp | SPI, TFT, Touch, Kalibrierung und PWM |
| src/control.cpp und include/options.h | Displaymenü, Webformulare, NVS, WLAN und Reconnect |
| src/net/station_web.cpp und include/stations.h | Haltestellensuche, Linienauswahl und getrennte Favoriten |
| src/net/service.cpp | NTP, OTA und getrennte FreeRTOS-Queues |
| src/net/vrr.cpp und include/net/rapid.h | TLS mit CA-Prüfung, HTTP/1.1, gefiltertes Stream-Parsing mit 32 KiB Dokumentbudget |
| include/model.h | Abfahrten, Ablaufzeiten und Navigation über Page und Navigation |
| src/ui.cpp | Geänderte Zeilen über einen 480 × 48 Pixel großen 8-Bit-Puffer zeichnen |
| src/main.cpp | Eingabe, nicht blockierender Empfang und Render-Takt |

Für weitere Ansichten Page und Navigation erweitern und einen eigenen Renderer anbinden. Der VRR-Abruf läuft auf Core 0 mit Idle-Priorität. Nur der UI-Loop greift auf den gemeinsamen Display- und Touch-Bus zu.

Nach dem Demo-Build mit einem C++14-Compiler testen.

```sh
./scripts/test.sh
python3 scripts/check_vrr.py
```

Der erste Befehl läuft offline und schreibt fünf PPM-Bilder nach `.build/`. Er prüft unter anderem die Minutengrenzen, fehlende und korrigierte Favoritenfahrten, Ausfälle, Alterung, die Abstände der VRR-Abrufe über einen millis-Überlauf und den pixelgleichen Rückweg aus beiden Ansichten. Der zweite Befehl benötigt Internet. Messergebnisse und offene Prüfungen stehen in der [Hardware-Prüfliste](docs/HARDWARE.md).
