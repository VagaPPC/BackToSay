# BackToSay

Freie Versionen von narrator.device, translator.library, Say und SPEAK: für
AmigaOS 3, AmigaOS 4 und MorphOS, auf Basis von espeak-ng. Alte Programme,
die mit dem Narrator des Amiga sprechen (AMOS, Wordworth, SayToy, Skripte,
die Say benutzen), laufen unverändert weiter, mit einer neuen Stimme, auf
Englisch, Italienisch, Französisch, Deutsch, Spanisch, Griechisch oder
Polnisch.

Dies ist das Handbuch des ganzen Pakets. Das Hilfefenster von Say fasst den
Teil über Say zusammen; das Menü Anleitung von Say und von den
Einstellungen öffnet dieses Handbuch.

Übersetzung der englischen Version 45.1. Entwurf, noch zu prüfen.

## Was gebraucht wird {#needs}

- Ein 68020 oder besser. Eine FPU macht es schneller. Ein 68060, eine
  Vampire oder ein PiStorm sprechen ohne Mühe; ein 68020 oder 68030 spricht
  auch, aber die Stimme braucht dabei fast den ganzen Prozessor.
- AmigaOS 3.0 oder neuer. Oder AmigaOS 4.1, oder MorphOS 3.19 oder neuer,
  mit nativen Dateien für den PowerPC; die alten 68k-Programme sprechen
  über diese, wie immer im Emulator.
- AHI, mit seiner Einheit 0 in den AHI-Einstellungen eingerichtet. In den
  BackToSay-Einstellungen kann eine andere Einheit gewählt werden. Unter
  AmigaOS 3 kann BackToSay auch ohne AHI sprechen, über audio.device, den
  Soundchip des Amiga: der Installer wählt es, wenn AHI fehlt, und bietet
  es an, wenn sich die Einheit 0 von AHI nicht öffnen lässt.
- MUI 3.8 oder neuer für das Fenster von Say und für die Einstellungen.
  Alte Programme, SPEAK: und Say aus der Shell sprechen auch ohne MUI.
- Etwa 2 MB freier Speicher beim Sprechen, etwas mehr für eine Sprache mit
  großem Wörterbuch.
- Der Installer 43 von Commodore in C:, für die Installation. AmigaOS 4 und
  MorphOS haben ihren eigenen Installer.

## Installieren und Entfernen {#install}

Klicken Sie doppelt auf Install-BackToSay. Kopiert werden:

- DEVS:narrator.device, LIBS:translator.library und LIBS:backtosay.library,
  die Version für FPU, wenn der Amiga eine hat;
- LIBS:BackToSay/, die Stimmdaten der Sprachen, die Sie wählen;
- SYS:Utilities/Say, L:speak-handler und DEVS:DOSDrivers/SPEAK;
- SYS:Prefs/BackToSay, seine Übersetzungen in LOCALE:Catalogs/ und dieses
  Handbuch in HELP:.

Unter AmigaOS 4 und MorphOS kommen an dieselben Stellen die nativen
Dateien, und das Handbuch kommt auch nach SYS:Documentation/BackToSay
(AmigaOS 4) oder SYS:Docs/BackToSay (MorphOS).

Der Installer fragt, welche Sprachen installiert werden sollen: jede
bringt ihre Stimme, dieses Handbuch und die Fenster in dieser Sprache.
Angekreuzt sind Englisch, die Sprache der Locale-Einstellungen und die
einer früheren Installation. Die englische Stimme wird immer installiert,
weil alte Programme Englisch sprechen; das englische Handbuch nur, wenn
Englisch angekreuzt ist. Starten Sie ihn erneut, um Sprachen hinzuzufügen
oder zu entfernen.

Beim ersten Mal werden das originale narrator.device, die originale
translator.library, Say und SPEAK: in SYS:Storage/BackToSay-originals/
aufbewahrt. Starten Sie den Amiga nach der Installation neu.

Um BackToSay zu entfernen, starten Sie Install-BackToSay erneut und wählen
"Uninstall BackToSay": alles wird entfernt und die Originaldateien kommen
zurück. Starten Sie dann den Amiga neu.

## Das Fenster von Say {#say}

Say öffnet sein Fenster, wenn es von der Workbench oder aus der Shell ohne
Text gestartet wird.

- **Text**: geben Sie einen Text ein und drücken Sie die Eingabetaste oder
  Sprechen. Darunter, unter **Phoneme**, erscheinen seine Phoneme.
- **Phoneme**: ändern Sie sie und drücken Sie die Eingabetaste oder
  Sprechen, um sie so zu hören, wie sie geschrieben sind. Von Hand
  geschriebene Phoneme, oder Phoneme bei leerem Text, gehen dem Text vor;
  wenn Sie wieder in den Text schreiben, spricht Say den Text.
- **Text in Phonemen**: das Textfeld selbst wird als Phoneme von
  narrator.device gesprochen, um sie auszuprobieren.
- **Stimme der Einstellungen**: an, spricht Say wie die meisten Programme,
  mit der Stimme und dem Effekt der Einstellungen; aus, mit der Stimme, dem
  Tempo und der Höhe, die im Fenster gewählt sind.
- **Effekt**: schreibt einen Befehl wie `\robot` an die Stelle des Cursors,
  in den Text oder in die Phoneme; ab dort wird mit diesem Effekt
  gesprochen. Weiterdrehen ändert denselben Befehl; "Kein Befehl" nimmt ihn
  weg. Siehe [Befehle im Text](#commands).
- **Stopp** hält die Sprache an.
- **Hilfe**, oder die Taste Help, öffnet ein Fenster mit einer
  Zusammenfassung dieses Handbuchs: die Bedienung von Say, die Befehle und
  die Phoneme.
- **Einstellungen** öffnet die BackToSay-Einstellungen.

Eine auf das Fenster gezogene Textdatei wird gelesen: während sie
gesprochen wird, zeigt das Textfeld den Satz, der gerade gesagt wird, und
zeigt wieder, was Sie geschrieben hatten, wenn die Datei endet oder Sie
Stopp drücken. Say kann auch das Standardwerkzeug von Text-Icons sein. Der
Mund bewegt sich mit der Sprache. In einem Emulator wie Amiberry kann er
der Stimme hinterherlaufen: der Emulator kann dem Fenster nicht immer die
Zeit geben, die es braucht.

## Say aus der Shell {#say-shell}

```
Say [-m|-f] [-r|-n] [-s<speed>] [-p<pitch>] [-x <file>] [text]
```

Die Optionen des originalen Say:

| Option | Bedeutung |
|---|---|
| -m, -f | männlich, weiblich |
| -r, -n | Roboter, natürlich |
| -s40 bis -s400 | Tempo, die Zahl direkt nach dem Buchstaben |
| -p65 bis -p320 | Tonhöhe |
| -x file | eine Datei zum Lesen |

Eine Option gilt ab der Stelle, an der sie steht: `Say hallo -f ihr` sagt
"ihr" mit weiblicher Stimme. Ohne Text liest Say eine Pipe oder eine
umgeleitete Datei (`Say <file`); aus einer interaktiven Shell, und von der
Workbench, öffnet es sein Fenster. Ctrl-C hält es an.

BackToSay fügt fünf Schlüsselwörter hinzu:

| Schlüsselwort | Bedeutung |
|---|---|
| LANG=italiano | die Sprache des folgenden Textes (it, fr, deutsch...) |
| VOICE=it-female | eine Stimme der Einstellungen: Sprache und Geschlecht |
| CHARSET=utf-8 | Zeichensatz des Textes: utf-8, latin1, latin2, greek |
| EFFECT=robot | der Effekt des folgenden Textes |
| COMMANDS=ON | `\robot`, `\italiano`... im Text sind Befehle (siehe unten) |

Ein Text in UTF-8 wird von selbst erkannt. Eine nicht installierte Sprache
oder ein unbekannter Effekt wird auf Englisch bzw. ohne den Effekt
gesprochen, mit Rückgabewert 5.

## Befehle im Text {#commands}

Ein Text kann unterwegs Effekt, Stimme und Sprache wechseln. Im Fenster von
Say werden die Befehle so eingegeben, wie sie hier stehen; Programme
schreiben das Zeichen 7F (hexadezimal) vor den Backslash.

```
\robot \retro \alien \elvish \warrior
\grave \monday \rockstar \child
           ein Effekt, ab dort
\none      kein Effekt
\female \male
           Stimme einer Frau oder eines Mannes, ab dort
\default   wieder der Effekt und die Stimme
\deutsch   eine Sprache, ab dort
           (\english, \italiano... im Text)
\{ ... \}  nur der Teil dazwischen
```

Beispiel:
`Hallo \robot ich bin ein Roboter \default und jetzt nicht mehr.`

In einem Texteditor lässt sich das Zeichen 7F nicht eingeben. Um die Befehle
in einer Datei zu benutzen, so geschrieben wie oben, sagen Sie Say oder
SPEAK:, dass sie sie lesen sollen:

```
Say COMMANDS=ON -x story.txt
Type story.txt TO SPEAK:opt/c1
```

Ohne COMMANDS=ON oder c1 ist ein Backslash Text, wie beim originalen Say,
alte Texte werden also wie früher gelesen. Ein Backslash vor einem anderen
Wort bleibt in jedem Fall Text.

Die Sprachen wirken in Texten, nicht in Phonemen: Phoneme von
narrator.device werden immer von einer englischen Stimme gesprochen. Die
Effekte wirken in beiden.

## Phoneme von narrator.device {#narrator-phonemes}

Die Phoneme des Amiga-Narrators, wie Programme sie an narrator.device
senden und wie Say sie zeigt. Sie werden immer von einer englischen Stimme
gesprochen. Leerzeichen trennen die Wörter. Die Beispiele sind englische
Wörter.

```
Vokale
IY beet   IH bit    EH bet    AE bat
AA hot    AH but    AO bought OH border
UH book   UW boot   ER bird   AX about
IX roses  EY bait   AY bite   OY boy
AW bout   OW boat
Vokal und Konsonant
IL UL bottle  IM UM bottom  IN UN button
Konsonanten
B  bad    D  dog    G  go     P  pin
T  ten    K  kit    F  fat    V  van
TH thin   DH this   S  sun    Z  zoo
SH shoe   ZH vision /H hat    /C loch
CH chin   J  jam    M  man    N  no
NX sing   L  let    R  red    W  wet
WH why    Y  yes
Besondere
DX kurzes T (butter) LX L nach Vokal
RX R nach Vokal      Q  Glottisschlag
QX ein Moment Stille
```

**Betonung**: eine Ziffer nach einem Vokal, LX oder RX: 1-2 schwach, 3-6
normal, 7-9 stark.

**Satzzeichen**: ein Leerzeichen zwischen Wörtern, `-` eine kurze Pause, ein
Komma eine Pause, `.` oder `#` das Satzende, `?` eine Frage.

Beispiel: `/HEH4LOW, AY4 AEM BAE1KTUWSEY4.`

## Phoneme von espeak-ng {#espeak-phonemes}

In einem Text werden die Phoneme von espeak-ng zwischen `[[` und `]]` als
Phoneme der Sprache des Textes gesprochen. Einige häufige, mit englischen
Beispielwörtern:

```
a e i o u  Vokale    @  schwacher Vokal
:  lang (i: see)     '  Betonung danach
,  Nebenbetonung     _  kurze Pause
tS chin   dZ jam     S  shoe   Z  vision
T  thin   D  this    N  sing   j  yes
```

Beispiel: `Say [[h@l'oU]] to everyone.`

Jede Sprache hat eigene Symbole: siehe docs/phonemes.md in der
Dokumentation von espeak-ng, auf GitHub.

## Effekte {#effects}

Der Effekt ändert die Stimme der Programme, die die Stimme der
Einstellungen benutzen. Programme, die eine eigene Stimme wählen, behalten
sie; die Roboterstimme alter Programme (Say -r, AMOS, SayToy...) hat immer
den Effekt Roboter.

| Effekt | Befehl | Die Stimme |
|---|---|---|
| Roboter | robot | ein Ton und ein tiefes Brummen: eine Maschine |
| Retro | retro | grob, wie die frühen Sprachchips |
| Außerirdisch | alien | hoch, klein und summend |
| Elfisch | elvish | leicht und luftig, in einem Saal |
| Krieger | warrior | tief, rau, laut, jedes Wort abgehackt |
| Aus dem Grab | grave | sehr tief und langsam, atmend, weit weg |
| Montagmorgen | monday | langsam, flach, schläfrig, etwas heiser |
| Rockstar | rockstar | eine weite Melodie, heiser |
| Kind | child | Junge oder Mädchen, wie die Stimme |

Retro, Elfisch, Aus dem Grab, Montagmorgen und Rockstar benutzen die
langsamen Teile von espeak-ng. BackToSay benutzt sie nur, wenn es gemessen
hat, dass der Amiga damit noch rechtzeitig spricht, und nie in der ersten
Sekunde nach einem Neustart; sonst klingen sie etwas einfacher.

## Sprachen {#languages}

BackToSay spricht Englisch, Italienisch, Französisch, Deutsch, Spanisch,
Griechisch und Polnisch. Jede Sprache ist ein Paket in
LIBS:BackToSay/Languages/ mit ihrem Wörterbuch in
LIBS:BackToSay/espeak-ng-data/; der Installer installiert die, die Sie
wählen. Eine nicht installierte Sprache wird auf Englisch gesprochen.

Alte Programme, die Text über translator.library senden, lesen ihn in der
Sprache der Stimme der Einstellungen, mit ihrem Klang: wählen Sie für
englische Texte eine englische Stimme. Ist "Sprache des Textes erkennen"
an, wird ein Text, der klar in einer anderen installierten Sprache ist, mit
der Stimme dieser Sprache gelesen. Programme, die eigene Phoneme senden,
sprechen sie auf Englisch.

Die Sprache der Fenster kommt aus den Locale-Einstellungen; die Sprache der
Stimme ändert sie nie.

## Die Einstellungen {#prefs}

SYS:Prefs/BackToSay legt die Stimme der Programme fest, die nie eine
wählen. Die meisten Programme sind so, auch Say ohne Optionen: sie behalten
Tempo, Höhe und Geschlecht des Narrators ab Werk.

- **Stimme**: eine Sprache und männlich oder weiblich. "Systemsprache" ist
  die erste Sprache der Locale-Einstellungen, die BackToSay spricht.
- **Tempo** und **Höhe**: jede Stimme behält ihre eigenen. **Eigene** gibt
  die Tonhöhe der Stimme selbst, anders für männlich und weiblich.
- **Effekt**: siehe [Effekte](#effects).
- **Lautstärke**: ein Anteil der Lautstärke, die jedes Programm verlangt.
- **Ausgabe**, nur AmigaOS 3: **AHI**, die Vorgabe, oder **audio.device
  (Paula)**, der Soundchip des Amiga, 8 Bit, auch ohne AHI. Mit
  audio.device nimmt die Stimme die Kanäle, die jedes Programm verlangt,
  und lässt die anderen den Programmen, die darauf Musik spielen; solange
  ein Spiel alle vier belegt, bekommt das sprechende Programm einen Fehler
  und bleibt stumm.
- **AHI-Einheit**: die Einheit, zu der die Stimme geht; die
  AHI-Einstellungen sagen, welche Soundkarte und welchen Modus jede Einheit
  benutzt.
- **Programme mit der Werksstimme nutzen diese**: ist dies aus, behalten
  diese Programme die Werksstimme von narrator.device.
- **Sprache des Textes erkennen**: siehe [Sprachen](#languages).
- **Probehören** spricht den gezeigten Text mit diesen Einstellungen, vor
  Benutzen oder Speichern. Darunter erscheint bei Bedarf eine Warnung: die
  Stimme braucht auf diesem Amiga mehr als 80% des Prozessors, wie
  BackToSay beim Sprechen gemessen hat, und kann manchmal stocken; oder der
  gewählte Effekt klingt hier einfacher.
- **Speichern** behält die Einstellungen auch nach einem Neustart,
  **Benutzen** bis dahin, **Anwenden** benutzt sie und lässt das Fenster
  offen, **Abbrechen** stellt die vorherigen wieder her.

Eine Änderung gilt ab dem nächsten Satz: kein Neustart nötig.

Die Einstellungen sind eine Textdatei, ENV:BackToSay/BackToSay.prefs
(ENVARC: bei Speichern), mit Zeilen wie `VOICE=it-female`,
`RATE.it-female=170`, `PITCH.it-female=NATURAL`, `VOLUME=80`, `AHIUNIT=0`,
`EFFECT=robot`, `OUTPUT=AUDIO.DEVICE`.

## SPEAK: {#speak}

Was nach SPEAK: geschrieben wird, wird gesprochen, Satz für Satz:

```
Echo >SPEAK: "Hallo"
Type ReadMe.txt TO SPEAK:
```

Optionen stehen im Namen, nach opt/: `SPEAK:opt/f/s160/p100`

| Option | Bedeutung |
|---|---|
| m f r n | männlich, weiblich, Roboter, natürlich |
| s40 bis s400 | Tempo |
| p65 bis p320 | Tonhöhe |
| lit | die Sprache des Textes (lit, ldeutsch, lfr...) |
| d1 | Zeilenende beendet den Satz (d0, Vorgabe: Leerzeichen) |
| o1 | eine Zeile, die mit opt/ beginnt, ändert die Optionen |
| a1 | der Text sind Phoneme |
| c1 | `\robot`, `\italiano`... im Text sind Befehle |

Ohne l ist die Sprache die der Stimme oder die erkannte. Zu c1 siehe
[Befehle im Text](#commands).

## Für Programmierer {#programmers}

Die Einheit 0 von narrator.device, translator.library und Say arbeiten wie
die Originale der Workbench 1.3 und 2.0, die die Workbench 3.0 nicht mehr
hat: dieselben Anfragen, Werte, Fehlercodes, Optionen und Zeitabläufe.

Die Einheit 1 von narrator.device nimmt Text statt Phoneme, mit seiner
Sprache: die Anfrage ist struct bts_narrator_rb, in
Developer/include/devices/narrator_bts.h des Archivs. Eine nicht
installierte Sprache wird auf Englisch gesprochen.

translator.library hat auch die Funktionen der Versionen 42 und 43 von
Francesco Devitt: SetAccent("italiano") und TranslateAs() wählen eine
Sprache, und die [Befehle im Text](#commands), mit dem Zeichen 7F davor,
wechseln sie innerhalb eines Textes. Devitts Akzentnamen werden verstanden;
seine .accent-Dateien sind nicht nötig.

## Wenn etwas nicht geht {#log}

- **Kein Ton**: prüfen Sie, ob AHI installiert ist und ob seine Einheit 0
  (oder die in den Einstellungen gewählte Einheit) eine Soundkarte und
  einen Modus hat. Unter AmigaOS 3 ohne AHI wählen Sie audio.device als
  Ausgabe.
- **Langsame Stimme, Lücken**: der Prozessor ist für die Stimme oder den
  Effekt zu langsam; wählen Sie keinen Effekt oder einen einfacheren.
- **Das Debug-Protokoll**: öffnen Sie die Einstellungen, schalten Sie
  "Debug-Protokoll schreiben" ein, dann Benutzen. BackToSay schreibt, was
  geschieht, nach RAM:BackToSay.log oder in die dort genannte Datei; RAM:
  geht bei einem Neustart verloren, schreiben Sie es also auf eine
  Diskette oder Platte, um ein Einfrieren zu erfassen. Wiederholen Sie
  einmal, was schiefging, und senden Sie dann diese Datei. "Auch die
  gesprochenen Texte" nimmt auch die Texte auf; ohne das enthält das
  Protokoll nur ihre Länge, da sie privat sein können. Ein Neustart
  schaltet das Protokoll aus.

Bitte schicken Sie Fehlerberichte mit Ihrem Amiga, Prozessor, OS-Version,
AHI-Version, was Sie getan haben und, wenn möglich, dem Debug-Protokoll.

## Lizenz und Dank {#license}

BackToSay ist freie Software unter der GNU General Public License, Version 3
oder später, ohne Gewährleistung: siehe COPYING. Die Fenster dürfen MUI mit
der Ausnahme in COPYING.MUI verwenden. Die Quellen, espeak-ng
eingeschlossen, liegen auf https://github.com/VagaPPC/BackToSay

Die Stimme ist espeak-ng, die Fenster sind MUI, der Klang ist AHI. Das
Fenster Über von Say und von den Einstellungen enthält die Mail des Autors
und die Seite für Spenden (OpenURL öffnet sie), die Special Boing Thanks
und die Credits: die Programme, auf denen BackToSay aufbaut, und die
Lizenz.
