# BackToSay 45.1 (1.0)

The first public release of BackToSay: a free narrator.device,
translator.library, Say and SPEAK: for AmigaOS 3 (68020 or better),
AmigaOS 4.1 and MorphOS 3.19 or newer, built on espeak-ng. Old programs
that speak with the Amiga narrator (AMOS, Wordworth, SayToy, scripts that
use Say) keep working unchanged, with a new voice.

Download `BackToSay_45.1.lha`, unpack it, open the drawer BackToSay and
double-click Install-BackToSay. Read ReadMe.txt in the drawer first.

## What is in it

- **narrator.device**: the requests, values, error codes and timing of the
  original V37, mouth shapes, words and syllables, child voices; unit 1
  reads plain text in seven languages.
- **translator.library**: English text into the narrator's phonemes, and
  the functions of the later translator.library for accents.
- **Say**: the Shell options of Say 37.4, and a MUI window with voice,
  rate, pitch, effects, the phonemes of the text and a mouth.
- **SPEAK:**: a speak-handler with whole sentences and languages.
- **The BackToSay preferences**: voices of each language, rate, pitch,
  effects, volume, AHI unit; on AmigaOS 3 also the sound chip through
  audio.device, without AHI. Changes are heard at once.
- **Languages**: English, Italian, French, German, Spanish, Greek and
  Polish, each one optional in the installer with its voice, manual and
  windows.
- **Commands in the text**: a language (`\italiano`), an effect (`\robot`,
  `\alien`, `\child`...), a woman's or a man's voice (`\female`, `\male`),
  `\default`, and `\{ ... \}` for a part only.
- **Native on the PowerPC**: on AmigaOS 4 and MorphOS every module is
  native, and the 68k programs speak through it.
- **The manual** in AmigaGuide, from the Guide menu of Say and of the
  preferences, also in SYS:Documentation (AmigaOS 4) or SYS:Docs
  (MorphOS).
- **The installer**: keeps the original files and puts them back on
  Uninstall, checks the CPU, AHI and MUI, mounts SPEAK: at once.

## Known limits

- The manual and the windows in French, German, Spanish, Polish and Greek
  are drafts that no native speaker has read yet: corrections are welcome.
- On a 68030 the voice needs most of the processor while it speaks.
- The first sentence after a restart starts about half a second late,
  while BackToSay measures the speed of the Amiga.

## Thanks

To the people of VFM and IGP Tech Blog, listed in the Special Boing Thanks
of the About window, and to the authors of espeak-ng, MUI, AHI, clib4,
libnix, amitools and Amiberry.

BackToSay is free software under the GNU General Public License, version 3
or later. Problems and results: https://github.com/VagaPPC/BackToSay/issues
