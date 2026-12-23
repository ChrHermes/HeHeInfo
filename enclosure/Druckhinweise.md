# HeHeInfo HH40 · Version 7 · Umlaufende Führungslippe

Zweiteiliges Tischgehäuse mit 20° Neigung zur Senkrechten, 136 × 84 × 65 mm (B × H × T). Die STEP-Datei enthält beide Schalen in Montageposition. Die STL-Dateien liegen in Druckrichtung. Die Rückschale passt unverändert ab V4. Die Front übernimmt den kleinen USB-C-Ausschnitt aus V6. Die umlaufende Lippe ist in HH40-Lippe.png zur Veranschaulichung türkis markiert und wird zusammen mit der Front gedruckt.

## Vor dem Druck

Grundlage ist die [LCDWIKI-Zeichnung E32R40T V1.0](https://www.lcdwiki.com/res/E32R40T/E32R40T_Size.pdf). Platine 111,11 × 60,88 mm, Lochabstände 104,11 × 53,28 mm, vier Bohrungen Ø 3,2 mm. ESP32-32E allein bezeichnet das Funkmodul. Platinenaufdruck, Maße und USB-C rechts bei lesbarer Anzeige prüfen.

1. HH40-Gewindeprobe.stl mit dem geplanten Material und Druckprofil drucken. Sie enthält einen kurzen Platinendom und einen langen Gehäusedom. Je einen Einsatz bündig einschmelzen, abkühlen lassen und den Sitz prüfen. Für den Schraubtest die spätere Materialstärke mit Abstandshülsen nachbilden (1,6 mm bzw. 16 mm ohne Scheibe). Schrauben ohne Gegenstück können auf dem Bohrungsgrund aufsetzen. Anschließend HH40-Passprobe.stl für Fenster und Lochbild drucken.
2. Modul mit Glas Richtung Druckbett auf die vier Dome legen. Die Platine muss ohne Druck auf das Glas aufliegen. Der rechnerische Luftspalt beträgt 0,75 mm. Alle Löcher und die Sichtfläche prüfen. Die Öffnung ist wegen des asymmetrischen Panels 2,675 mm nach links versetzt.
3. Vor der vollständigen Front HH40-USB-Probe.stl für die rechte Seite mit zwei Platinenaufnahmen drucken. Platine auf der freien Seite abstützen, Rückschale anlegen und Stecker prüfen. Für abweichende Einsätze den Kernlochdurchmesser im Modell nach Herstellerangabe ändern. Bei umgekehrter Displayorientierung usb auf -1 setzen und neu erzeugen.

## Material und Montage

- 4 Einschmelzmuttern M3 × 4 × 5 für die Platine (4 mm lang, Sackloch 5,2 mm tief).
- 4 Einschmelzmuttern M3 × 8 × 5 für die Rückschale (8 mm lang, Sackloch 9,2 mm tief).
- Beide Typen haben Ø 5 mm außen. Alle acht Aufnahmen haben Ø 4,65 mm und eine 0,4 mm tiefe Einführfase auf Ø 5,30 mm, die in der Sacklochtiefe enthalten ist. Für die Probe je einen zusätzlichen Einsatz einplanen.
- 4 M3 × 6 mm für die Platine und 4 M3 × 20 mm Vollgewindeschrauben für die Rückschale, jeweils Innensechskant-Zylinderkopf Ø 5,5 mm. Ohne Unterlegscheiben montieren. Die vier Kopfauflagen liegen entlang der Schraubenachse 16 mm von der Trennfuge entfernt. Damit greifen die M3 × 20 mm nominell 4 mm ein und haben 5,2 mm Luft zum Sacklochgrund. M3 × 25 mm nur mit 1 mm Distanzscheibe (Ø außen 6 mm) verwenden, um 8 mm Einschraubtiefe und 1,2 mm Reserve zu erhalten. Ohne Scheibe blieben nur 0,2 mm Reserve. Bei der Platine bleiben ohne Scheibe 0,8 mm Luft. Für die tiefen Kanäle einen schlanken 2,5-mm-Inbus mit mindestens 45 mm freier Länge verwenden.
- X1C mit 0,4-mm-Düse und PETG HF als Ausgangspunkt mit 0,16 mm Schichthöhe, vier Wandlinien, fünf Boden- und Deckschichten und 15 % Gyroid. Front auf Sichtseite, Rückschale auf Rückwand. Ohne Stützen beginnen und Brücken über Schraubkanälen und Lüftungen im Slicer prüfen.
- Alle acht Einsätze vor der Elektronik von innen bündig in die Front einschmelzen. Die kurzen Dome haben 2,2 mm Boden. Tiefenanschlag verwenden und vollständig abkühlen lassen.
- Platine mit den kurzen Schrauben über Kreuz leicht anziehen. USB-Kabel und Touch testen. Die Öffnung misst 13,8 × 7,3 mm mit vier Radien von 1,65 mm. Die angenommene Buchsenachse liegt 10,6 mm hinter der Frontfläche. Bis zur Trennfuge bleiben 1,75 mm Steg. Im Slicer die Brücke über der Öffnung prüfen. Im CAD getestet wurde ein mittig sitzendes Steckergehäuse mit 12 × 6 mm und 1 mm Eckenradius. Der Stecker muss über etwa 12,5 mm bis zur Platinenkante schlank genug bleiben. Kabel vor dem Schließen abziehen.
- Die Rückschale senkrecht zur Displayfläche über die umlaufende Lippe setzen. Die Lippe ist 2,2 mm hoch und nominell 1,4 mm stark. Das seitliche Spiel beträgt 0,35 mm pro Seite. Die Fuge wird verdeckt, das Gehäuse bleibt durchlüftet. Zuerst ohne Schrauben zusammenstecken und bei Widerstand auf Grate prüfen. Gerät zur Montage auf die geschützte Front legen. Die langen Schrauben von hinten parallel zu den Kanälen eindrehen. Optional rutschhemmende Füße anbringen, damit die unteren Lüftungsschlitze frei bleiben.

## CAD

model.py im Modellordner mit dem Python-Interpreter von FreeCAD 1.0 und FreeCAD/lib im PYTHONPATH ausführen. Überschreibt STL und STEP. Der Parameter rear_screw gibt die Schraubenlänge in mm unter dem Kopf an. Die Kanäle verlaufen um 20° zur Rückwandnormalen geneigt. Die Einsätze lassen sich bei flach aufliegender Front senkrecht einsetzen. CAD-Prüfung mit vereinfachten Bauraummodellen, kein physischer Probedruck.

## Integrierter Stifthalter · DeskJockey R2

Für denselben Stift wie beim DJ28 (Schaft Ø 5 mm, Gesamtlänge ca. 88 mm). Die Schaftführung misst 5,55 × 5,55 mm, die Kopftasche 5,55 × 8,55 mm bei 12,85 mm Tiefe. Die Feder verengt den Kanal auf 4,70 mm. Gesamttiefe 90,8 mm.

HH40-Stiftprobe.stl vor der Rückschale mit identischem Profil flach wie exportiert drucken. Der 41 mm lange Ausschnitt ist am Ende offen. Er prüft Klemmung, Kopfsitz und Entnahme. Die ganze Kanallänge lässt sich erst an der Rückschale prüfen. Bei beiden Teilen Kanal und Feder frei von Support halten. Brücken im Slicer quer zum Kanal prüfen und nach dem Abkühlen Fäden entfernen.

Von vorne gesehen rechts einschieben, Spitze zuerst, Kopfvorsprung zur Tischfläche. Zum Herausziehen in die Mulde an der hinteren Ecke greifen. Bei Widerstand die Feder auf freie Bewegung prüfen. Die Probe wird nicht verbaut.
