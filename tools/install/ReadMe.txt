BackToSay @VERSION@ - beta for testers
==========================================

A free narrator.device, translator.library and Say for AmigaOS 3, built on
espeak-ng. Old programs that speak with the Amiga narrator (AMOS, Wordworth,
SayToy, scripts that use Say) keep working unchanged, with a new voice.
This beta speaks English only.

Needs
-----
- A 68020 or better (an FPU makes it faster), AmigaOS 3.0 or newer.
- AHI, with its unit 0 set up in the AHI preferences (another unit can be
  chosen in the BackToSay preferences).
- MUI 3.8 or newer for the preferences program (or edit its file by hand).
- About 2 MB of free memory while it speaks.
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
and Say without options is one of them): male or female, rate, pitch (or
the voice's own), and, for every program, the volume and the AHI unit.
Test speaks with the settings shown, before Use or Save; Cancel puts back
what was there. A change counts from the next sentence, no restart needed.
The debug log can be turned on there too.
The settings are a text file, ENV:BackToSay/BackToSay.prefs (ENVARC: for
Save), with lines such as VOICE=FEMALE, RATE=170, PITCH=NATURAL, VOLUME=80,
AHIUNIT=0, FACTORY=ON: without MUI it can be changed with any editor.
Language and effect are shown, but not yet in use in this beta.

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
- English only; phonemes are always the narrator's English phonemes.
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
