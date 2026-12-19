BackToSay @VERSION@ - beta for testers
==========================================

A free narrator.device, translator.library and Say for AmigaOS 3, built on
espeak-ng. Old programs that speak with the Amiga narrator (AMOS, Wordworth,
SayToy, scripts that use Say) keep working unchanged, with a new voice.
They speak English, Italian, French, German, Spanish, Greek or Polish: the
language of the voice chosen in the preferences.

Needs
-----
- A 68020 or better (an FPU makes it faster), AmigaOS 3.0 or newer.
- AHI, with its unit 0 set up in the AHI preferences (another unit can be
  chosen in the BackToSay preferences).
- MUI 3.8 or newer for the preferences program (or edit its file by hand).
- About 2 MB of free memory while it speaks (a little more for a language
  with a large dictionary).
- The Commodore Installer 43, in C: (it is on the Install disk of 3.1).

Install
-------
Double-click Install-BackToSay. It copies:
  DEVS:narrator.device, LIBS:translator.library, LIBS:backtosay.library
  (the build for an FPU if the Amiga has one), LIBS:BackToSay/ (the voice
  data), SYS:Utilities/Say, SYS:Tools/BackToSay-Debug, SYS:Prefs/BackToSay
  and its translations in LOCALE:Catalogs/.
The first time, the original narrator.device, translator.library and Say
are kept in SYS:Storage/BackToSay-originals/. Restart the Amiga after the
installation.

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
(Say <file); from Workbench it opens a window where each line typed is
spoken. Ctrl-C stops it.

Preferences
-----------
SYS:Prefs/BackToSay sets the voice of the programs that never choose one
(most of them: they keep the factory rate, pitch and sex of the narrator,
and Say without options is one of them): a language and male or female,
each voice with its own rate and pitch (or the voice's own), and, for every
program, the volume and the AHI unit. "System language" is the language of
the Locale preferences. "Recognise the language of the text" reads a text
that is clearly in another installed language with that language's voice,
when nothing else chose it. Old programs that send text through translator.library
(Say, AMOS, Wordworth...) read it in the language of that voice, with its
own sound: choose an English voice for texts in English. Programs that send
phonemes of their own speak them in English.
Test speaks with the settings shown, before Use or Save; Cancel puts back
what was there. A change counts from the next sentence, no restart needed.
The debug log can be turned on there too.
The settings are a text file, ENV:BackToSay/BackToSay.prefs (ENVARC: for
Save), with lines such as VOICE=it-female, RATE.it-female=170,
PITCH.it-female=NATURAL, VOLUME=80, AHIUNIT=0, FACTORY=ON: without MUI it
can be changed with any editor. The effect is shown, but not yet in use.

Say
---
Besides the options of the original (-m -f -r -n -s -p -x), Say takes:
  LANG=italiano      the language of the text after it (it, fr, deutsch...)
  VOICE=it-female    a voice of the preferences: its language and sex
  CHARSET=utf-8      the set of the text: utf-8, latin1, latin2, greek;
                     a text in UTF-8 is recognised by itself
A language that is not installed is spoken in English, with return code 5.

Languages
---------
Each language is a pack in LIBS:BackToSay/Languages/ with its dictionary in
LIBS:BackToSay/espeak-ng-data/; this beta installs all of them. Test in the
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
When something goes wrong, double-click SYS:Tools/BackToSay-Debug: the
debug log goes on, and BackToSay writes what happens (versions, every
request of the programs, errors, holes in the sound) to RAM:BackToSay.log.
Do what went wrong once more, then send that file. Double-click again to
turn it off; a restart turns it off too. Its icon has three tooltypes:
  FILE=RAM:BackToSay.log  where it is written (RAM: is lost at a restart:
                          to catch a freeze, write it to a disk)
  SIZE=262144             then it becomes BackToSay.log.old and starts again
  (TEXT)                  remove the brackets to log the spoken texts too;
                          without it the log has their length only, as they
                          may be private
From the Shell: BackToSay-Debug [ON|OFF] [FILE=name] [SIZE=bytes] [TEXT].

Known limits of this beta
-------------------------
- The translations of the preferences are drafts.
- The first sentence after a restart starts about half a second after the
  request, while BackToSay measures the speed of the Amiga.
- On a 68030 the voice needs most of the processor while it speaks.
- Translate() waits for the sentence being made when the narrator speaks.

License and reports
-------------------
BackToSay is free software under the GNU General Public License, version 3
or later: see COPYING. Its sources, espeak-ng included, are available from
the author on request.
Problems and results: please send them with your Amiga, CPU, OS version,
AHI version, what you did and, if you can, the debug log.
