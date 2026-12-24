# BackToSay

A free narrator.device, translator.library, Say and SPEAK: for AmigaOS 3,
AmigaOS 4 and MorphOS, built on espeak-ng. Old programs that speak with the Amiga narrator (AMOS,
Wordworth, SayToy, scripts that use Say) keep working unchanged, with a new
voice, in English, Italian, French, German, Spanish, Greek or Polish.

This is the manual of the whole package. The Help window of Say sums up its
part; the Guide menu of Say and of the preferences opens this one.

## What it needs {#needs}

- A 68020 or better. An FPU makes it faster. A 68060, a Vampire or a
  PiStorm speak comfortably; a 68020 or 68030 speaks too, but the voice
  takes most of the processor while it speaks.
- AmigaOS 3.0 or newer. Or AmigaOS 4.1, or MorphOS 3.19 or newer, with
  files native for the PowerPC; the old 68k programs speak through them,
  under the emulator as always.
- AHI, with its unit 0 set up in the AHI preferences. Another unit can be
  chosen in the BackToSay preferences. On AmigaOS 3 BackToSay can also
  speak without AHI, through audio.device, the sound chip of the Amiga:
  the installer chooses it when AHI is missing, and offers it when the
  unit 0 of AHI does not open.
- MUI 3.8 or newer for the window of Say and for the preferences. Old
  programs, SPEAK: and Say from the Shell speak without MUI.
- About 2 MB of free memory while it speaks, a little more for a language
  with a large dictionary.
- The Commodore Installer 43 in C:, for the installation. AmigaOS 4 and
  MorphOS have their own Installer.

## Installing and removing {#install}

Double-click Install-BackToSay. It copies:

- DEVS:narrator.device, LIBS:translator.library and LIBS:backtosay.library,
  the build for an FPU when the Amiga has one;
- LIBS:BackToSay/, the voice data of the languages you choose;
- SYS:Utilities/Say, L:speak-handler and DEVS:DOSDrivers/SPEAK;
- SYS:Prefs/BackToSay, its translations in LOCALE:Catalogs/ and this
  manual in HELP:.

On AmigaOS 4 and MorphOS the same places get the native files, and the
manual goes also in SYS:Documentation/BackToSay (AmigaOS 4) or
SYS:Docs/BackToSay (MorphOS).

It asks which languages to install: each one brings its voice, this
manual and the windows in that language. English, the language of the
Locale preferences and those of an earlier installation are ticked. The
English voice is always installed, as old programs speak English; the
English manual only when English is ticked. Start it again to add or
remove languages.

The first time, the original narrator.device, translator.library, Say and
SPEAK: are kept in SYS:Storage/BackToSay-originals/. Restart the Amiga
after the installation.

To remove BackToSay, start Install-BackToSay again and choose "Uninstall
BackToSay": it removes everything and puts the original files back. Then
restart the Amiga.

## The window of Say {#say}

Say opens its window when it is started from Workbench, or from the Shell
with no text.

- **Text**: type a text and press Return or Speak. Its phonemes appear
  under it, in **Phonemes**.
- **Phonemes**: change them and press Return or Speak to hear them as
  written. Phonemes written by hand, or with an empty text, come before
  the text; typing in the text again makes Speak say the text.
- **The text is phonemes**: the text field itself is spoken as phonemes
  of narrator.device, to try them.
- **Voice of the preferences**: on, Say speaks as most programs do, with
  the voice and effect of the preferences; off, with the voice, rate and
  pitch chosen in the window.
- **Effect**: writes a command such as `\robot` where the cursor is, in
  the text or in the phonemes; from there on it is said with that effect.
  Turning it again changes that same command; "No command" takes it away.
  See [Commands in the text](#commands).
- **Stop** stops the speech.
- **Help**, or the Help key, opens a window with a summary of this
  manual: the use of Say, the commands and the phonemes.
- **Preferences** opens the BackToSay preferences.

A text file dropped on the window is read: while it is spoken, the text
field shows the sentence being said, and gives back what you wrote when
the file ends or you press Stop. Say can also be the default tool of text
icons. The mouth moves with the speech. In an emulator such
as Amiberry it may move behind the voice: the emulator cannot always give
the window the time it needs.

## Say from the Shell {#say-shell}

```
Say [-m|-f] [-r|-n] [-s<speed>] [-p<pitch>] [-x <file>] [text]
```

The options of the original Say:

| Option | Meaning |
|---|---|
| -m, -f | male, female |
| -r, -n | robot, natural |
| -s40 to -s400 | speed, the number right after the letter |
| -p65 to -p320 | pitch |
| -x file | a file to read |

An option counts from where it is written: `Say hello -f there` says
"there" with a female voice. With no text Say reads a pipe or a redirected
file (`Say <file`); from an interactive Shell, and from Workbench, it opens
its window. Ctrl-C stops it.

BackToSay adds five keywords:

| Keyword | Meaning |
|---|---|
| LANG=italiano | the language of the text after it (it, fr, deutsch...) |
| VOICE=it-female | a voice of the preferences: its language and sex |
| CHARSET=utf-8 | the set of the text: utf-8, latin1, latin2, greek |
| EFFECT=robot | the effect of the text after it |
| COMMANDS=ON | `\robot`, `\italiano`... in the text are commands (see below) |

A text in UTF-8 is recognised by itself. A language that is not installed,
or an unknown effect, is spoken in English or without the effect, with
return code 5.

## Commands in the text {#commands}

A text can change the effect, the voice and the language as it goes. In the window
of Say the commands are typed as they are shown here; programs write the
character 7F (hex) before the backslash.

```
\robot \retro \alien \elvish \warrior
\grave \monday \rockstar \child
           an effect, from there on
\none      no effect
\female \male
           a woman's or a man's voice, from there on
\default   the effect and the voice again
\italiano  a language, from there on
           (\english, \deutsch... in the text)
\{ ... \}  only the part between them
```

Example: `Hello \robot I am a robot \default and now I am not.`

In a text editor the character 7F cannot be typed. To use the commands in
a file, as they are written above, tell Say or SPEAK: to read them:

```
Say COMMANDS=ON -x story.txt
Type story.txt TO SPEAK:opt/c1
```

Without COMMANDS=ON or c1 a backslash is text, as with the original Say,
so old texts are read as before. A backslash before any other word stays
text in any case.

The languages work in texts, not in phonemes: phonemes of narrator.device
are always spoken by an English voice. The effects work in both.

## Phonemes of narrator.device {#narrator-phonemes}

The phonemes of the Amiga narrator, as programs send them to
narrator.device and as Say shows them. They are always spoken by an
English voice. Spaces separate the words. The examples are English words.

```
Vowels
IY beet   IH bit    EH bet    AE bat
AA hot    AH but    AO bought OH border
UH book   UW boot   ER bird   AX about
IX roses  EY bait   AY bite   OY boy
AW bout   OW boat
Vowel and consonant
IL UL bottle  IM UM bottom  IN UN button
Consonants
B  bad    D  dog    G  go     P  pin
T  ten    K  kit    F  fat    V  van
TH thin   DH this   S  sun    Z  zoo
SH shoe   ZH vision /H hat    /C loch
CH chin   J  jam    M  man    N  no
NX sing   L  let    R  red    W  wet
WH why    Y  yes
Special
DX short T (butter)  LX L after a vowel
RX R after a vowel   Q  glottal stop
QX a silent moment
```

**Stress**: a digit after a vowel, LX or RX: 1-2 weak, 3-6 normal, 7-9
strong.

**Punctuation**: a space between words, `-` a short pause, a comma a
pause, `.` or `#` the end of a sentence, `?` a question.

Example: `/HEH4LOW, AY4 AEM BAE1KTUWSEY4.`

## Phonemes of espeak-ng {#espeak-phonemes}

In a text, the phonemes of espeak-ng between `[[` and `]]` are spoken as
phonemes of the language of the text. Some common ones:

```
a e i o u  vowels    @  weak vowel
:  long (i: see)     '  stress after it
,  weaker stress     _  short pause
tS chin   dZ jam     S  shoe   Z  vision
T  thin   D  this    N  sing   j  yes
```

Example: `Say [[h@l'oU]] to everyone.`

Each language has symbols of its own: see docs/phonemes.md in the
documentation of espeak-ng, on GitHub.

## Effects {#effects}

The effect changes the voice of the programs that use the voice of the
preferences. Programs that choose their own voice keep it; the robotic
voice of old programs (Say -r, AMOS, SayToy...) always has the Robot
effect.

| Effect | Command | The voice |
|---|---|---|
| Robot | robot | one tone and a low hum: a machine |
| Retro | retro | coarse, as the early speech chips |
| Alien | alien | high, small and buzzing |
| Elvish | elvish | light and airy, in a hall |
| Warrior | warrior | deep, rough, loud, every word cut short |
| Beyond the grave | grave | very low and slow, breathing, far away |
| Monday morning | monday | slow, flat, sleepy, a little hoarse |
| Rock star | rockstar | a wide melody, hoarse |
| Child | child | a boy for a male voice, a girl for a female |

Retro, Elvish, Beyond the grave, Monday morning and Rock star use the slow
parts of espeak-ng. BackToSay uses them only when it has measured that the
Amiga still speaks in time with them, and never in the first second after
a restart; otherwise they come a little plainer.

## Languages {#languages}

BackToSay speaks English, Italian, French, German, Spanish, Greek and
Polish. Each language is a pack in LIBS:BackToSay/Languages/ with its
dictionary in LIBS:BackToSay/espeak-ng-data/; the installer installs those
you choose. A language that is not installed is spoken in English.

Old programs that send text through translator.library read it in the
language of the voice of the preferences, with its own sound: choose an
English voice for texts in English. With "Recognise the language of the
text" on, a text that is clearly in another installed language is read
with the voice of that language. Programs that send phonemes of their own
speak them in English.

The language of the windows comes from the Locale preferences; the
language of the voice never changes it.

## The preferences {#prefs}

SYS:Prefs/BackToSay sets the voice of the programs that never choose one.
Most programs are like that, Say without options too: they keep the
factory rate, pitch and sex of the narrator.

- **Voice**: a language and male or female. "System language" is the
  first language of the Locale preferences that BackToSay speaks.
- **Rate** and **Pitch**: each voice keeps its own. **Its own** gives the
  pitch of the voice itself, not the same for male and female.
- **Effect**: see [Effects](#effects).
- **Volume**: a share of the volume each program asks for.
- **Output**, AmigaOS 3 only: **AHI**, the default, or **audio.device
  (Paula)**, the sound chip of the Amiga, 8 bits, also without AHI. With
  audio.device the voice takes the channels each program asks for, and
  leaves the others to the programs that play music on them; while a game
  holds all four, the program that speaks gets an error and stays silent.
- **AHI unit**: the unit the voice goes to; the AHI preferences say which
  sound card and mode each unit uses.
- **Programs with the factory voice use this one**: with this off, those
  programs keep the factory voice of narrator.device.
- **Recognise the language of the text**: see [Languages](#languages).
- **Test** speaks the text shown with these settings, before Use or Save.
  Under it a warning comes when it is needed: the voice takes more than
  80% of the processor on this Amiga, as BackToSay measured it while
  speaking, and may stop now and then; or the chosen effect comes plainer
  here.
- **Save** keeps the settings after a restart, **Use** until then,
  **Apply** uses them and keeps the window open, **Cancel** puts back what
  was there before.

A change counts from the next sentence: no restart is needed.

The settings are a text file, ENV:BackToSay/BackToSay.prefs (ENVARC: for
Save), with lines such as `VOICE=it-female`, `RATE.it-female=170`,
`PITCH.it-female=NATURAL`, `VOLUME=80`, `AHIUNIT=0`, `EFFECT=robot`,
`OUTPUT=AUDIO.DEVICE`.

## SPEAK: {#speak}

What is written to SPEAK: is spoken, a sentence at a time:

```
Echo >SPEAK: "Hello"
Type ReadMe.txt TO SPEAK:
```

Options go in the name, after opt/: `SPEAK:opt/f/s160/p100`

| Option | Meaning |
|---|---|
| m f r n | male, female, robot, natural |
| s40 to s400 | speed |
| p65 to p320 | pitch |
| lit | the language of the text (lit, ldeutsch, lfr...) |
| d1 | a line feed ends a sentence (d0, the default: it is a space) |
| o1 | a line that starts with opt/ changes the options |
| a1 | the text is phonemes |
| c1 | `\robot`, `\italiano`... in the text are commands |

Without l the language is that of the voice, or the one recognised. For
c1, see [Commands in the text](#commands).

## For programmers {#programmers}

narrator.device unit 0, translator.library and Say work as the originals
of Workbench 1.3 and 2.0, which Workbench 3.0 no longer has: the same
requests, values, error codes, options and timing.

Unit 1 of narrator.device takes text instead of phonemes, with its
language: the request is struct bts_narrator_rb, in
Developer/include/devices/narrator_bts.h of the archive. A language that
is not installed is spoken in English.

translator.library also has the functions of Francesco Devitt's versions
42 and 43: SetAccent("italiano") and TranslateAs() choose a language, and
the commands of [Commands in the text](#commands), with the character 7F
before them, change it inside a text. Devitt's names of accents are
understood; his .accent files are not needed.

## When something goes wrong {#log}

- **No sound**: check that AHI is installed and that its unit 0 (or the
  unit chosen in the preferences) has a sound card and a mode. On
  AmigaOS 3 without AHI, choose audio.device as the Output.
- **Slow voice, gaps**: the processor is too slow for the voice or the
  effect; choose no effect, or a simpler one.
- **The debug log**: open the preferences, turn on "Write the debug log",
  then Use. BackToSay writes what happens to RAM:BackToSay.log, or to the
  file named there; RAM: is lost at a restart, so to catch a freeze write
  it to a disk. Do once more what went wrong, then send that file. "Also
  the spoken texts" puts the texts in it too; without it the log has only
  their length, as they may be private. A restart turns the log off.

Please send reports with your Amiga, processor, OS version, AHI version,
what you did and, if you can, the debug log.

## License and thanks {#license}

BackToSay is free software under the GNU General Public License, version
3 or later, with no warranty: see COPYING. The windows may use MUI under
the exception in COPYING.MUI. The sources, espeak-ng included, are at
https://github.com/VagaPPC/BackToSay

The voice is espeak-ng, the windows are MUI, the sound is AHI. The About
window of Say and of the preferences has the mail of the author and the
page for donations (OpenURL opens them), the Special Boing Thanks, and
Credits: the programs BackToSay is built on, and the license.
