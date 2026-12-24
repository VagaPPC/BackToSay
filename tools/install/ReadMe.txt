BackToSay @VERSION@
====================

A free narrator.device, translator.library and Say for AmigaOS 3,
AmigaOS 4 and MorphOS (native on the last two, for the PowerPC), built on
espeak-ng. Old programs that speak with the Amiga narrator (AMOS,
Wordworth, SayToy, scripts that use Say) keep working unchanged, with a
new voice.
They speak English, Italian, French, German, Spanish, Greek or Polish: the
language of the voice chosen in the preferences.

Needs
-----
- AmigaOS 3.0 or newer with a 68020 or better (an FPU makes it faster),
  or AmigaOS 4.1, or MorphOS 3.19 or newer. On AmigaOS 4 and MorphOS the
  old 68k programs speak through the native files, under the emulator as
  always.
- AHI, with its unit 0 set up in the AHI preferences (another unit can be
  chosen in the BackToSay preferences). On AmigaOS 3 it can also speak
  without AHI, through audio.device, the sound chip, in 8 bits: the
  installer chooses it when there is no DEVS:ahi.device, and offers it
  when AHI's unit 0 does not open.
- MUI 3.8 or newer for the preferences program (or edit its file by hand)
  and the window of Say. Without it the installer asks whether to go on:
  old programs, SPEAK: and Say from the Shell speak without MUI.
- About 2 MB of free memory while it speaks (a little more for a language
  with a large dictionary).
- The Commodore Installer 43, in C: (it is on the Install disk of 3.1);
  AmigaOS 4 and MorphOS have their own Installer.

Install
-------
Double-click Install-BackToSay. It copies:
  DEVS:narrator.device, LIBS:translator.library, LIBS:backtosay.library
  (the build for an FPU if the Amiga has one), LIBS:BackToSay/ (the voice
  data), SYS:Utilities/Say, L:speak-handler and DEVS:DOSDrivers/SPEAK,
  SYS:Prefs/BackToSay and its translations in LOCALE:Catalogs/, and the
  manual in HELP:<language>/ (menu Guide of Say and of the preferences).
  On AmigaOS 4 and MorphOS the same places get the native files, and the
  manual goes also in SYS:Documentation/BackToSay (AmigaOS 4) or
  SYS:Docs/BackToSay (MorphOS). On
  AmigaOS 4 LIBS: also gets
  clib4.library 2.5, which the preferences need, unless a newer one is
  there; Uninstall leaves it, as other programs use it. Its licences are
  in Licenses/clib4.
It asks which languages to install: each one brings its voice, the manual
and the windows in that language. English, the language of the Locale
preferences and those of an earlier installation are ticked. The English
voice is always installed, as old programs speak English; the English
manual only when English is ticked. Start it again to add or remove
languages.
The first time, the original narrator.device, translator.library, Say and
SPEAK: are kept in SYS:Storage/BackToSay-originals/. Restart the Amiga
after the installation.

Uninstall
---------
Start Install-BackToSay again and choose "Uninstall BackToSay": it removes
BackToSay and puts the original files back. Then restart the Amiga.

Say
---
Say [-m|-f] [-r|-n] [-s<speed>] [-p<pitch>] [-x <file>] [text]
The options of the original: -m male, -f female, -r robot, -n natural,
-s40 to -s400 speed, -p65 to -p320 pitch (number right after the letter),
-x a file to read. With no text it reads a pipe or a redirected file
(Say <file); otherwise, and from Workbench, it opens its window (MUI).
Ctrl-C stops it. Besides those, Say takes:
  LANG=italiano      the language of the text after it (it, fr, deutsch...)
  VOICE=it-female    a voice of the preferences: its language and sex
  CHARSET=utf-8      the set of the text: utf-8, latin1, latin2, greek;
                     a text in UTF-8 is recognised by itself
  EFFECT=robot       the effect of the text after it (see Effects)
  COMMANDS=ON        \robot, \italiano... in the text are commands, as
                     in the window (see Effects); a file can use them
A language that is not installed is spoken in English, with return code 5.

The window of Say: type a text and press Return or Speak. Help, or the
Help key, opens a window with the commands and the phonemes of
narrator.device and espeak-ng. With "Voice of the preferences" on, Say
speaks as most programs do, with the voice and effect of the preferences;
off, with the voice, rate and pitch chosen in the window. The Effect
list writes \robot, \alien... where the cursor is, in the text or in the
phonemes: from there on it is said with that effect. Turning it again
changes that same command; "No command" takes it away. They can be typed too,
with \italiano for a language and \{ ... \} to change only a part. The
mouth moves
with the speech. The phonemes of what is said are shown under the text:
change them and press Return or Speak to hear them as written. Phonemes
written by hand, or with an empty text, come before the text; typing in the
text again makes Speak say the text. With "The text is
phonemes" on, the text field itself is spoken as phonemes, to try them.
A text file dropped on the window is read; Say can also be the default tool
of text icons. The menu has the manual (Guide) and the About window of
BackToSay.
In an emulator such as Amiberry the mouth may move behind the voice: the
emulator cannot always give the window the time it needs. On a real Amiga
it follows the voice.

SPEAK:
------
What is written to SPEAK: is spoken, a sentence at a time:
  Echo >SPEAK: "Hello"        Type ReadMe.txt TO SPEAK:
Options go in the name, after opt/: SPEAK:opt/f/s160/p100
  m f r n     male, female, robot, natural
  s40..s400   speed;  p65..p320  pitch
  lit         the language of the text (lit, ldeutsch, lfr...);
              without it the language of the voice, or the one recognised
  d1          a line feed ends a sentence (d0, the default: it is a space)
  o1          a line that starts with opt/ changes the options
  a1          the text is phonemes
  c1          \robot, \italiano, \{ \} in the text are commands (see
              Effects): Type story.txt TO SPEAK:opt/c1

Preferences
-----------
SYS:Prefs/BackToSay sets the voice of the programs that never choose one
(most of them: they keep the factory rate, pitch and sex of the narrator,
and Say without options is one of them): a language and male or female,
each voice with its own rate and pitch (or the voice's own), and, for every
program, the volume and the AHI unit. On AmigaOS 3 the Output chooses AHI
or audio.device: with audio.device the voice takes the channels each
program asks for and leaves the others to the music. "System language" is the language of
the Locale preferences. "Recognise the language of the text" reads a text
that is clearly in another installed language with that language's voice,
when nothing else chose it. Old programs that send text through translator.library
(Say, AMOS, Wordworth...) read it in the language of that voice, with its
own sound: choose an English voice for texts in English. Programs that send
phonemes of their own speak them in English.
Under Test a warning comes when the voice takes more than 80% of the
processor on this Amiga, as BackToSay measured it while speaking, or when
the chosen effect comes plainer there.
Test speaks with the settings shown, before Use or Save; Cancel puts back
what was there. Apply uses the settings as Use does and keeps the window
open; Cancel then goes back to what was applied. A change counts from the
next sentence, no restart needed.
The debug log can be turned on there too.
The settings are a text file, ENV:BackToSay/BackToSay.prefs (ENVARC: for
Save), with lines such as VOICE=it-female, RATE.it-female=170,
PITCH.it-female=NATURAL, VOLUME=80, AHIUNIT=0, FACTORY=ON, EFFECT=robot,
OUTPUT=AUDIO.DEVICE:
without MUI it can be changed with any editor.

Effects
-------
"Effect" changes the voice of the programs that use the voice of the
preferences: Robot, Retro, Alien, Elvish, Warrior, Beyond the grave, Monday
morning, Rock star, Child (EFFECT= none, robot, retro, alien, elvish,
warrior, grave, monday, rockstar, child). Child is a boy with a male voice,
a girl with a female one. Programs that choose their own voice keep it; the
robotic voice of old programs (Say -r, AMOS, SayToy...) always has the Robot
effect. Retro, Elvish, Beyond the grave, Monday morning and Rock star use
the slow parts of espeak-ng (the Klatt synthesizer, breath): BackToSay uses them only when it has measured that
the Amiga still speaks in time with them, and never in the first second
after a restart; otherwise they come without that part, a little plainer.
A text can change the effect itself, as it changes the language (see
translator.library below): the character 7F (hex), then \robot or another
of the words above, \female or \male for a woman's or a man's voice, or
\default for the effect and the voice of before; inside 7F { and 7F }
only for that part. This works in texts for translator.library
and unit 1, and in the phonemes of narrator.device; in the window of Say
they are typed without the 7F, and so in a file for Say COMMANDS=ON or
SPEAK:opt/c1, since a text editor cannot type 7F.

Languages
---------
Each language is a pack in LIBS:BackToSay/Languages/ with its dictionary in
LIBS:BackToSay/espeak-ng-data/; the installer installs those you choose.
Test in the
preferences says a sentence of the chosen language, with numbers, a date
and accents. Programs written for BackToSay choose the language of each
text with unit 1 of narrator.device (Developer/include/devices/narrator_bts.h
in this archive); a language that is not installed is spoken in English.
translator.library has the functions of Francesco Devitt's version 42 and
43: SetAccent("italiano") and TranslateAs() choose a language, and the
in-text commands of 43.1 change it inside a text: the character 7F (hex)
before \italiano, { and }. Devitt's names of accents are understood;
his .accent files are not needed.

Debug log
---------
When something goes wrong, open SYS:Prefs/BackToSay and turn on "Write
the debug log", then Use: BackToSay writes what happens (versions, every
request of the programs, errors, holes in the sound) to RAM:BackToSay.log,
or to the file you name there (RAM: is lost at a restart: to catch a
freeze, write it to a disk). Do what went wrong once more, then send that
file. "Also the spoken texts" puts the texts in it too; without it the log
has their length only, as they may be private. Turn it off the same way;
a restart turns it off too.
Without MUI, from the Shell:
  MakeDir ENV:BackToSay
  Echo >ENV:BackToSay/Debug "FILE=RAM:BackToSay.log TEXT"
turns it on (leave out TEXT to keep the texts out; SIZE=bytes, 262144 by
default, is when the file becomes BackToSay.log.old and starts again), and
  Delete ENV:BackToSay/Debug
turns it off.

Known limits
------------
- The manual and the windows in Italian, French, German, Spanish, Polish
  and Greek are drafts that no native speaker has read yet: corrections
  are welcome.
- The first sentence after a restart starts about half a second after the
  request, while BackToSay measures the speed of the Amiga.
- On a 68030 the voice needs most of the processor while it speaks.
- Translate() waits for the sentence being made when the narrator speaks.

Credits
-------
BackToSay is built on these programs, and tested with them; thanks to
their authors:
  espeak-ng           the voice
  MUI                 the windows
  AHI                 the sound
  clib4, libnix       the C library of the preferences (clib4 on
                      AmigaOS 4, libnix on AmigaOS 3 and MorphOS)
  amitools, vamos     the tests without an Amiga
  Amiberry            an Amiga on every computer
  AISS (Martin Merz), Ko-fi   the icons of the About window
The same list and the license are under Credits, in the About window of
Say and of the preferences; the people who helped are in its Special Boing
Thanks. Mail and donations: see that window.

License and reports
-------------------
BackToSay is free software under the GNU General Public License, version 3
or later: see COPYING. Its sources, espeak-ng included, are at
https://github.com/VagaPPC/BackToSay
Problems and results: please send them, at
https://github.com/VagaPPC/BackToSay/issues or by the mail of the About
window, with your Amiga, CPU, OS version, AHI version, what you did and,
if you can, the debug log.
