# LCDWIKI E32R40T

Die [Herstellerdokumentation](https://www.lcdwiki.com/4.0inch_ESP32-32E_Display) nennt für das E32R40T einen ESP32-WROOM-32E, ST7796S und resistiven XPT2046. Das E32N40T besitzt keinen Touch. Der Typ des konkreten Geräts ist noch am Platinenaufdruck zu prüfen.

| Signal | Anschluss |
|---|---|
| LCD und Touch SCLK / MOSI / MISO | GPIO 14 / 13 / 12 |
| LCD CS / DC | GPIO 15 / 2 |
| LCD Reset | EN gemeinsam mit ESP32, TFT_RST = -1 |
| Hintergrundbeleuchtung | GPIO 27, aktiv HIGH |
| Touch CS / IRQ | GPIO 33 / 36, aktiv LOW |
| BOOT | GPIO 0 |

Das Panel hat nativ 320 × 480 Pixel. TFT_eSPI nutzt ST7796_DRIVER, Rotation 1 und HSPI mit 27 MHz für das LCD sowie 2,5 MHz für Touch. Die Definitionen werden projektweit eingebunden. Die globale User_Setup.h bleibt unverändert. Anders als beim DJ28 nutzt Touch hier denselben SPI-Bus über die eingebaute XPT2046-Unterstützung von TFT_eSPI. GPIO 36 ist ein reiner Eingang. Die Hintergrundbeleuchtung liegt auf GPIO 27 statt auf dem beim DJ28 verwendeten GPIO 21.

Die Konfiguration geht von mindestens 4 MiB Flash aus. min_spiffs.csv enthält zwei App-Slots zu je 1.966.080 Byte. PSRAM wird nicht benötigt. Der Zeilenpuffer belegt 23.040 Byte zuzüglich Bibliotheksverwaltung.

## Gerätetest vom 21.12.2026

ESP32-D0WD-V3 mit 4 MiB Flash. Das Liveprofil wurde mit 115200 Baud übertragen und verifiziert. Nach dem Neustart lud der Controller das WLAN aus NVS. Die Ortszeit war nach rund sieben Sekunden verfügbar. Nach der Umstellung auf gepuffertes Lesen lieferten beide VRR-Stationen in drei aufeinanderfolgenden Abrufen im Abstand von 30 Sekunden jeweils HTTP 200 und zwölf verarbeitete Abfahrten. Die Weboberfläche verlangte unter heheinfo.local eine Anmeldung. Sichtprüfung, Touch und Langzeittest bleiben offen.

## Gerätetest vom 22.12.2026

Das per USB verifizierte Liveprofil lud das gespeicherte WLAN und die Ortszeit. In zwei Messläufen mit gzip gelangen alle 33 VRR-Abrufe (Benrather Straße mit Limit 20, Steinstraße / Königsallee mit Favorit und Limit 40). Gemessen wurden die Abstände zwischen abgeschlossenen Abrufen derselben Station ohne Neustart dazwischen. Von 29 Abständen lagen 22 im Zielbereich von 10 bis 15 Sekunden. Der Median betrug 13,31 Sekunden, die Spanne 12,97 bis 16,71 Sekunden. Im zweiten Lauf pendelte sich der freie Heap zum Ende bei rund 168 kB ein.

Die Vorschauen und Tests prüfen „sofort“, den 30-Sekunden-Puffer bei fehlender Fahrt, geänderte Prognosen, Ausfälle, die verstärkten Überschriften und die Statuszeile. Der Vergleich mit echten Abfahrten am Bahnsteig und die Sichtprüfung am Panel stehen aus.

## Gerätetest vom 23.12.2026

Beim Fehler „Daten veraltet“ antwortete das Display auf 100 von 100 Pings. Alle 19 beobachteten VRR-Abrufe lieferten HTTP 200 mit vollständiger gzip-Übertragung, die Verarbeitung scheiterte jedes Mal. Nach einem Neustart scheiterten drei der vier beobachteten Abrufe. Die alte Firmware protokolliert keine genaue Fehlerursache.

Mit wiederverwendetem 32-KiB-Fenster und zusätzlicher Diagnose fehlte bei 7 von 20 Abrufen während der TLS-Verbindung zusammenhängender Speicher für den 20-KiB-Empfangspuffer. Die unkomprimierten Ersatzabrufe lieferten wieder Abfahrten. Das Signal lag bei etwa −76 dBm.

Nach Umstellung auf Empfang im selben Fenster und Kopieren nach dem TLS-Abbau gelangen in rund dreieinhalb Minuten alle 30 gzip-Abrufe mit Limit 40. Beide Stationen lieferten je 15 Mal zwölf Abfahrten. Der größte freie Block nach dem Abruf blieb bei 45.044 Byte. 25 von 28 Abständen derselben Station lagen im Zielbereich, Median 13,35 Sekunden, Spanne 13,21 bis 19,42 Sekunden. Die Signalstärke war nach dem Neustart mit −48 bis −44 dBm höher. Dauerbetrieb bei schwächerem Empfang und Sichtprüfung am Panel stehen aus.

## Weitere Prüfpunkte

1. Platinenbezeichnung und Flashgröße prüfen. Demo per USB installieren, Querformat, Schwarz und Orange kontrollieren. Bei Bildfehlern zuerst Boardtyp und SPI-Takt prüfen.
2. Beide Bereiche und die Zurück-Taste testen. Bei Bedarf wie in der README kalibrieren. Nach Neustart Kalibrierung und Rückkehr nach 30 Sekunden prüfen.
3. Im Liveprofil Zeit, Ziele und Prognosen mit dem VRR vergleichen. Über den seriellen Monitor HTTP-Status, Heap und verbleibenden Task-Stack über mehrere Zyklen beobachten. Echte Ausfallmeldungen sind noch nicht gegen die erkannten Statusvarianten geprüft.
4. WLAN unterbrechen. Nach 90 Sekunden müssen die Zeiten verschwinden. WLAN wiederherstellen und beide Stationen prüfen. TLS-Vertrauenskette, NTP, sommerzeitabhängige Ortszeit und PWM-Wechsel am Gerät prüfen.
5. Mit bekanntem OTA-Passwort einen zweiten Build im LAN übertragen. Neustart, Anzeige und erhaltene Kalibrierung prüfen. Anschließend den Dauerbetrieb auf Flackern, Speicherverlust und Watchdog-Resets beobachten.
