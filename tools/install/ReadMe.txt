BackToSay @VERSION@ - beta for testers
==========================================

A free narrator.device, translator.library and Say for AmigaOS 3, built on
espeak-ng. Old programs that speak with the Amiga narrator (AMOS, Wordworth,
SayToy, scripts that use Say) keep working unchanged, with a new voice.
This beta speaks English only.

Needs
-----
- A 68020 or better (an FPU makes it faster), AmigaOS 3.0 or newer.
- AHI, with its unit 0 set up in the AHI preferences.
- About 2 MB of free memory while it speaks.
- The Commodore Installer 43, in C: (it is on the Install disk of 3.1).

Install
-------
Double-click Install-BackToSay. It copies:
  DEVS:narrator.device, LIBS:translator.library, LIBS:backtosay.library
  (the build for an FPU if the Amiga has one), LIBS:BackToSay/ (the voice
  data) and SYS:Utilities/Say.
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

Known limits of this beta
-------------------------
- English only; phonemes are always the narrator's English phonemes.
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
AHI version and what you did.
