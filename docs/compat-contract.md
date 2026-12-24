# BackToSay compatibility contract

Status: sections 2-8 have their first rules; the others are still a
skeleton. Rules are added with the compat-rule skill. No value in this file
is final until it has a source; values marked *to verify* must be checked
against the NDK headers, the RKM and the original's behaviour.

## How to read a rule

    NAR-012  <one testable behaviour>
             Source: header | RKM | oracle (local) | program <name>
             Test:   tests/compat/<file> [local]

If documentation and the original's real behaviour disagree, the real
behaviour wins and the rule says so.

Sources used below:

- "header": NDK 3.9 `devices/narrator.h`, `libraries/translator.h`.
- "autodoc": narrator.doc and translator.doc.
- "oracle 37.7", "oracle 33.2", "oracle 37.1"...: the answers of that version
  of the original, recorded in `tests/compat/expected/` by `make oracle`. The
  programs that ask the questions are in `tests/compat/`.

narrator.device 37.7 is the reference; 33.2 was asked the same questions to
see what older programs met. For translator.library the reference is 37.1;
33.2 and 34.3 gave the same answers to every question.

The oracle runs in vamos with a silent audio.device that ends every sound at
once. It proves values, errors and order, never timing or sound: what needs a
real machine or Amiberry is listed in section 11.

Our device answers the same questions at every `make check`, and must answer as
37.7 (`make test-vamos-device`; OURS in the Makefile lists the lines that
differ on purpose). tests/vamos/test_narrator.c checks rules 010, 017, 019-025,
031, 033, 034, 038, 054 and 056 on our sound, sample by sample.

## 1. Principle and intended differences

- Compatible in syntax: structures, accepted values, error codes, commands,
  reply timing, phoneme alphabet, Say and SPEAK: options.
- Not compatible in sound: the voice is espeak-ng's.
- Intended differences:
  - parameters with no espeak-ng equivalent (articulate, centralize,
    priority) are accepted, validated as the original does, and have no
    effect; the other V37 fields and sampfreq act on the nearest setting of
    the espeak-ng voice, with steps measured on the sound of 37.7 (NAR-079
    to NAR-083, NAR-085), so the effect is alike, not the same sound;
  - sex 2 and 3 are a boy and a girl (NAR-084), refused by the original;
  - factory defaults trick: a request carrying exactly the factory rate,
    pitch and sex uses the voice chosen in the preferences for the current
    language (can be disabled);
  - robotic mode → the Robot effect; sex → the male or female voice of the
    same language;
  - missing language data → English.

## 2. narrator.device: opening, units 0 and 1

- Unit 0: classic, narrator phonemes in, as the original.
- Unit 1: new, text plus language (section 10).

    NAR-001  Opening unit 0 succeeds and gives every opening its own io_Unit,
             which ties reads to writes (NAR-031).
             Source: autodoc; oracle 37.7, 33.2
             Test:   narrator_oracle.c, "open unit 0", "units: two openings"
                     [local]

    NAR-002  Opening any unit other than 0 and 1 fails with ND_UnitErr (-5).
             The original refuses unit 1 too, so a program can detect
             BackToSay by opening it: ours opens it (U1-001).
             Source: header; oracle 37.7, 33.2; our extension for unit 1
             Test:   narrator_oracle.c, "open unit 1" [local], where ours
                     differs on purpose (OURS in the Makefile);
                     tests/vamos/test_narrator.c, "unit 2 is refused"

    NAR-003  OpenDevice fills rate 150, pitch 110, mode 0, sex 0, volume 64,
             sampfreq 22200, mouths 0, whatever was there before.
             Source: header; oracle 37.7, 33.2
             Test:   narrator_oracle.c, "defaults" [local]

    NAR-004  Without NDF_NEWIORB in the flags field of the request,
             OpenDevice does not touch the V37 fields: an old program's
             request may be shorter, and they may lie outside it.
             Source: autodoc; oracle 37.7
             Test:   narrator_oracle.c, "extended without NEWIORB" [local]

    NAR-005  With NDF_NEWIORB, OpenDevice fills F0enthusiasm 32, F0perturb 0,
             all formant and amplitude adjustments 0, articulate 100,
             centralize 0, centphon NULL, AVbias and AFbias 0, priority 100,
             and leaves flags as they are. The autodoc swaps enthusiasm and
             perturb and says centphon is an empty string: header and real
             behaviour win.
             Source: header; oracle 37.7
             Test:   narrator_oracle.c, "extended with NEWIORB" [local]

    NAR-006  lib_Version is 45 or higher, so programs that look for V37
             features find them.
             Source: our decision
             Test:   narrator_oracle.c, "version", on our device

## 3. Commands and when they reply

    NAR-010  CMD_WRITE with valid fields replies when its speech has ended,
             with io_Error 0 and io_Actual equal to io_Length.
             Source: autodoc; oracle 37.7, 33.2 (values); timing of 37.7 and
                     33.2 in Amiberry, 2026-12-17
             Test:   narrator_oracle.c, "plain"; narrator_timing.c, "one
                     word", "two writes of one opening" [local]

    NAR-011  io_Length 0, an empty string, a space alone or a full stop alone:
             no sound, io_Error 0, io_Actual equal to io_Length.
             Source: oracle 37.7, 33.2
             Test:   narrator_oracle.c, "length 0", "phonemes []", "phonemes
                     [ ]", "phonemes [.]" [local]

    NAR-012  io_Length -1 is accepted: io_Error 0, io_Actual -1. 37.7 speaks,
             33.2 is silent. 37.7 reads up to the 0 byte: the sound lasts as
             long as the words before it.
             Source: oracle 37.7, 33.2; timing of 37.7
             Test:   narrator_oracle.c, "length -1"; narrator_timing.c,
                     "length -1" [local]

    NAR-013  Unknown commands, CMD_INVALID and CMD_NONSTD included, fail with
             ND_Unimpl (-7).
             Source: header; oracle 37.7, 33.2
             Test:   narrator_oracle.c, "CMD_INVALID", "CMD_NONSTD", "command
                     100" [local]

    NAR-014  CMD_UPDATE and CMD_CLEAR do nothing and return 0.
             Source: oracle 37.7, 33.2
             Test:   narrator_oracle.c, "CMD_UPDATE", "CMD_CLEAR" [local]

    NAR-015  Only CMD_WRITE sets io_Actual; every other command, failed ones
             included, leaves it alone.
             Source: oracle 37.7, 33.2
             Test:   narrator_oracle.c, "CMD_..." lines, "CMD_READ without
                     write" [local]

    NAR-016  CMD_STOP keeps queued writes waiting; CMD_START lets them go on,
             and they end as usual.
             Source: autodoc; oracle 37.7, 33.2
             Test:   narrator_oracle.c, "queue: while stopped", "queue: first
                     after start" [local]

    NAR-017  AbortIO on a queued write returns it with IOERR_ABORTED (-2).
             The other requests are not affected.
             Source: autodoc; oracle 37.7, 33.2
             Test:   narrator_oracle.c, "queue: AbortIO of the second"
                     [local]

    NAR-018  CMD_FLUSH returns every queued write with IOERR_ABORTED (-2),
             and itself with 0.
             Source: autodoc; oracle 37.7, 33.2
             Test:   narrator_oracle.c, "queue: after flush" [local]

    NAR-019  CMD_RESET also starts a stopped device again: the next write
             speaks.
             Source: autodoc; oracle 37.7, 33.2
             Test:   narrator_oracle.c, "queue: plain after reset" [local]

    NAR-020  No request is ever quick: IOF_QUICK is cleared and the answer
             comes as a message, errors included.
             Source: timing of 37.7 and 33.2
             Test:   narrator_timing.c, "quick: ..." [local]

    NAR-021  CMD_STOP while speaking silences the sound at once; CMD_START
             goes on from the same point, and the write ends as usual.
             Source: timing of 37.7 and 33.2
             Test:   narrator_timing.c, "CMD_STOP while speaking" [local]

    NAR-022  AbortIO on the write that speaks returns it with IOERR_ABORTED
             (-2) within about 30 ms, and the next write speaks.
             Source: timing of 37.7 and 33.2
             Test:   narrator_timing.c, "AbortIO while speaking" [local]

    NAR-023  CMD_FLUSH and CMD_RESET also end the write that speaks, within
             about 30 ms, with IOERR_ABORTED (-2). Queued writes and waiting
             reads come back at once with the same error.
             Source: timing of 37.7 and 33.2
             Test:   narrator_timing.c, "CMD_FLUSH while speaking", "CMD_RESET
                     while speaking" [local]

    NAR-024  AbortIO on a waiting read returns it at once with IOERR_ABORTED
             (-2); the speech goes on.
             Source: timing of 37.7
             Test:   narrator_timing.c, "AbortIO of a read" [local]

    NAR-025  The sound goes through ahi.device (on AmigaOS 3, or
             audio.device: NAR-090), open only while there is
             something to say. A write that has something to say fails with
             ND_NoAudLib (-3) if ahi.device does not open, and with
             ND_CantAlloc (-6) if it opens but cannot play.
             Source: header (codes); our decision
             Test:   tests/vamos/test_narrator.c

## 4. Request structure

Structure layout: `struct narrator_rb` and `struct mouth_rb` of the header.

    NAR-040  rate: 40 to 400 words per minute, otherwise ND_RateErr (-21).
             33.2 also accepts 39; we follow 37.7.
             Source: header; oracle 37.7
             Test:   narrator_oracle.c, "rate ..." [local]

    NAR-041  pitch: 65 to 320 Hz, otherwise ND_PitchErr (-22).
             Source: header; oracle 37.7, 33.2
             Test:   narrator_oracle.c, "pitch ..." [local]

    NAR-042  mode: 0 natural, 1 robotic, 2 manual, otherwise ND_ModeErr
             (-24). 33.2 refuses 2; we follow 37.7.
             Source: header; oracle 37.7
             Test:   narrator_oracle.c, "mode ..." [local]

    NAR-043  sex: 0 male, 1 female, otherwise ND_SexErr (-23); ours also
             accepts 2 and 3, the children of NAR-084.
             Source: header; oracle 37.7, 33.2
             Test:   narrator_oracle.c, "sex ..." [local];
                     tests/host/test_voice_params.c for the two voices

    NAR-044  sampfreq: 5000 to 28000 Hz, otherwise ND_FreqErr (-25).
             Source: header; oracle 37.7, 33.2
             Test:   narrator_oracle.c, "sampfreq ..." [local]

    NAR-045  volume: 0 to 64, otherwise ND_VolErr (-26). 0 is valid.
             Source: header; oracle 37.7, 33.2
             Test:   narrator_oracle.c, "volume ..." [local]

    NAR-046  nm_masks 0 gives ND_CantAlloc (-6). 33.2 gives a phoneme error
             with a meaningless position; we follow 37.7.
             Source: oracle 37.7
             Test:   narrator_oracle.c, "nm_masks 0" [local]

    NAR-047  Without NDF_NEWIORB the V37 fields are never read: any value in
             them is harmless.
             Source: oracle 37.7
             Test:   narrator_oracle.c, "extended fields full of rubbish",
                     "centralize 101 without NEWIORB" [local]

    NAR-048  With NDF_NEWIORB, centralize above 100 gives ND_DCentErr (-27).
             Source: header; oracle 37.7
             Test:   narrator_oracle.c, "centralize 101" [local]

    NAR-049  With NDF_NEWIORB and centralize from 1 to 100, centphon must
             start with one of AA AE AH AO EH ER IH IY OW UH UW, in capitals;
             what follows these two letters does not matter. Anything else,
             NULL included, gives ND_CentPhonErr (-28). With centralize 0
             centphon is not checked.
             Source: header; oracle 37.7
             Test:   tests/host/test_narrator_params.c; narrator_oracle.c,
                     "centphon accepted", "centphon [...]", "centralize 0,
                     centphon XX" [local]

    NAR-050  The other V37 fields are not checked: extreme values give no
             error.
             Source: oracle 37.7
             Test:   narrator_oracle.c, "enthusiasm ..." to "priority -128"
                     [local]

    NAR-051  With several wrong fields, the first of this list is reported:
             nm_masks, rate, pitch, mode, sex, sampfreq, volume, centralize,
             centphon, phonemes.
             Source: oracle 37.7
             Test:   tests/host/test_narrator_params.c; narrator_oracle.c,
                     "wrong together ...", "... and no masks", "wrong volume
                     and centralize", "wrong centphon and phoneme" [local]

    NAR-052  A request refused for a wrong field makes no sound and sets
             io_Actual to 0.
             Source: oracle 37.7, 33.2
             Test:   narrator_oracle.c, every line with errors -21 to -28
                     [local]

What the fields do to the voice:

    NAR-070  rate: the speech lasts as long as the original's at the same
             rate, within 10% for texts of a sentence or more. Very short
             texts may be shorter, because the final pause of espeak-ng is.
             The factory request is the exception: NAR-075.
             Source: oracle 37.7 (durations)
             Test:   tests/host/test_voice_params.c; narrator_oracle.c,
                     "voice: rate ..." [local]

    NAR-071  pitch: the voice moves around the same tone as the original,
             which speaks about 7% above the number it is given.
             Source: measured on the sound of 37.7, 2026-12-17
             Test:   tests/host/test_voice_params.c

    NAR-072  The factory pitch (110) means the natural pitch of the voice
             that speaks. Intended difference: in the original sex 1 does not
             change the pitch, so a program that only asks for a female voice
             gets it at 110 Hz; ours would sound like a man.
             Source: our decision, 2026-12-17; original measured
             Test:   tests/host/test_narrator_params.c

    NAR-073  mode 1 speaks on one tone, exactly the pitch asked for, when the
             V37 fields are those of OpenDevice. F0perturb moves that tone as
             in 37.7 (NAR-080); F0enthusiasm above 32 gives back some
             intonation, our decision (NAR-079). It also has the Robot
             effect (NAR-088).
             Source: header; measured on the sound of 37.7
             Test:   tests/host/test_voice_params.c

    NAR-074  volume changes the loudness in proportion; at 0 the speech is
             silent and lasts as long.
             Source: oracle 37.7 (same duration); the original leaves it to
                     audio.device
             Test:   tests/host/test_voice_params.c

    NAR-075  A request with the factory rate, pitch and sex uses the voice
             of the preferences, whatever its mode and volume, when their
             switch "factory requests" is on (the default): its sex, and the
             rate and pitch that voice has in the preferences. When the
             write is in another language (phonemes are English, NAR-068),
             it is the voice of the same sex in that language, with its own
             rate and pitch. The other fields still count (NAR-079 to
             NAR-085). With no preferences file the voice is male, at its own
             pitch, at 140 words per minute: the speed chosen by listening
             (plan, "Default voice"), 7% slower than the factory rate of
             150, which a request that asks for it still gets with the
             switch off.
             Source: our decision (section 1)
             Test:   tests/host/test_prefs.c, build/vamos/prefs.ok in the
                     Makefile

    NAR-076  articulate, centralize, centphon and priority have no effect on
             the sound once accepted. With 37.7 articulate changes neither the
             length nor the levels of the sound.
             Source: our decision (section 1); measured on the sound of 37.7,
                     2026-12-18
             Test:   tests/vamos/test_narrator.c

    NAR-077  mode 2 sounds as mode 0. In the original it only raises the weak
             accents a little.
             Source: measured on the sound of 37.7, 2026-12-17; our decision
             Test:   tests/host/test_narrator_params.c

    NAR-078  Between the sentences of a write there is a pause; after the last
             one the write ends with less than 125 ms of silence, so that
             programs which send one word at a time do not stutter. 37.7 is
             silent for about 50 ms.
             Source: timing of 37.7; our decision (limit)
             Test:   tests/vamos/test_narrator.c

    The V37 fields below are read only with NDF_NEWIORB (NAR-047); with the
    values that OpenDevice leaves (NAR-005) the sound is the same as without
    them. None of them changes the length of the sound, but for a few cycles
    of the voice when the pitch moves. SayToy moves them
    with its sliders. Their steps were measured on the sound of 37.7 with
    tests/compat/narrator_sound.c and tools/v37_measure.py (local), and ours
    with the same tool.

    NAR-079  F0enthusiasm (32nds, 32 is normal) widens the intonation. With
             37.7 the accents rise by about half a semitone for each 32 above
             32 (+1.5 semitones at 128, +3.5 at 255) and fall by a quarter of
             a semitone at 0. Ours: the intonation range of the voice times
             1 + (E - 32) / 420 above 32, 1 - (32 - E) * 0.04 / 32 below.
             In robotic mode 37.7 ignores it; ours, above 32, gives back part
             of the intonation of the voice around the pitch asked for, all
             of it at 255 (NAR-073).
             Source: measured on the sound of 37.7, 2026-12-18; our decision
                     (robotic mode)
             Test:   tests/host/test_narrator_params.c,
                     tests/host/test_voice_params.c, tests/vamos/test_narrator.c

    NAR-080  F0perturb makes the pitch wander at random, in robotic mode too:
             with 37.7 by 0.54, 1.08, 3.32 and 5.04 semitones (standard
             deviation, robotic speech) at 32, 64, 128 and 255. Ours: the
             flutter of espeak-ng, a slow regular wave, sized for the same
             deviation, in a straight line between those points.
             Source: measured on the sound of 37.7, 2026-12-18; our decision
             Test:   tests/host/test_narrator_params.c,
                     tests/host/test_voice_params.c, tests/vamos/test_narrator.c

    NAR-081  F1adj, F2adj and F3adj move the frequency of the first three
             formants by 5% for each step, as the header says and the sound
             of 37.7 confirms for F1 and F2. Ours is kept between 30% and
             250%.
             Source: header; measured on the sound of 37.7, 2026-12-18
             Test:   tests/host/test_narrator_params.c,
                     tests/host/test_voice_params.c, tests/vamos/test_narrator.c

    NAR-082  A1adj, A2adj and A3adj change the strength of the first three
             formants by 1 dB for each step, as the header says and the sound
             of 37.7 confirms. Ours is kept between -40 and +10 dB.
             Source: header; measured on the sound of 37.7, 2026-12-18
             Test:   tests/host/test_narrator_params.c,
                     tests/host/test_voice_params.c, tests/vamos/test_narrator.c

    NAR-083  AVbias changes the voiced sounds and AFbias the hiss of the
             consonants, by 1 dB for each step: measured on the sound of
             37.7, where the header gives no unit. Ours is kept between -40
             and +10 dB; above +10 37.7 clips.
             Source: measured on the sound of 37.7, 2026-12-18
             Test:   tests/host/test_narrator_params.c,
                     tests/host/test_voice_params.c, tests/vamos/test_narrator.c

    NAR-084  sex 2 is a boy and 3 a girl, an extension of ours: 33.2 and
             37.7 refuse both with ND_SexErr. SayToy 1.12 sends them for
             "Male Child" and "Female Child" and says the narrator does not
             support them when it gets that error. Both speak from the female
             voice, half as high again: the voice's own pitch with the
             factory pitch, otherwise the pitch asked for times 1.5, at most
             320 Hz. All the formants are 12% higher for the boy and 18% for
             the girl, on top of F1adj to F3adj. Rate, length and the other
             fields work as for the adults.
             Source: SayToy 1.12; our decision, 2026-12-18
             Test:   tests/host/test_narrator_params.c,
                     tests/host/test_voice_params.c

    NAR-085  sampfreq moves the pitch and every formant by sampfreq / 22200,
             and keeps the length: 37.7 makes its samples at that rate with
             the same steps, so at 11100 it speaks an octave lower, at 28000
             26% higher, as long as at 22200 (and plays them at that rate).
             Ours plays at its own rate and moves pitch and formants, together
             with the child of NAR-084; the pitch stays between 20 and
             320 Hz. 22200, the value of OpenDevice, changes nothing.
             Source: measured on the sound of 37.7, 2026-12-18
             Test:   tests/host/test_narrator_params.c,
                     tests/host/test_voice_params.c, tests/vamos/test_narrator.c

    NAR-087  The preferences (ENV:BackToSay/BackToSay.prefs) also set the
             volume, a percentage over the volume of every request, and the
             AHI unit the sound goes to. They count from the next write the
             worker takes, at most a second after they were written, at once
             when the preferences program says so; a restart is never
             needed. A wrong line is ignored.
             Source: our decision, 2026-12-18
             Test:   tests/host/test_prefs.c, build/vamos/prefs.ok in the
                     Makefile

    NAR-086  The debug log, ours, changes nothing that a program sees: with
             it on (the preferences, ENV:BackToSay/Debug) the answers of
             narrator.device and Translate(), the sound and the times of
             the replies are the same as with it off. Its lines wait in
             memory and are written only when the worker would wait anyway;
             the texts go in it only with TEXT.
             Source: our decision, 2026-12-18
             Test:   build/vamos/log.ok in the Makefile (tests/vamos/
                     test_narrator.c with the log on, with and without TEXT)

    NAR-088  Effects, ours: the preferences (EFFECT=) choose one of none,
             robot, retro, alien, elvish, warrior, grave, monday, rockstar,
             child; an unknown word is none. child is the boy (male voice)
             or girl (female voice) of NAR-084. The effect changes the sound
             of the requests that get the voice of the preferences (factory
             rate, pitch and sex, NAR-075, factory trick on); the others
             keep their sound. Robotic mode (mode 1) always has the Robot
             effect, with the pitch it asks for (NAR-073). An effect changes
             only the sound: the answers, mouths, events and times of the
             replies are those of the same request without it, except for
             its own pace. The heavy part of an effect (the Klatt
             synthesizer, breath: retro, elvish, grave, monday, rockstar,
             named in the help of the preferences) is used only where the
             worker has measured that it still speaks in real time with it
             (80% of the time at most), never before the first second of
             sound is measured; the rest of the effect is always there.
             The preferences read that measure (BTS_LVO_SPEED of our
             backtosay.library, since 2026-12-20) and warn only when needed:
             the plain voice takes more than 80% of the processor, or the
             chosen effect comes plainer on that Amiga.
             Source: our decision, 2026-12-19 (plan step 6); sounds tuned
             by ear by the owner with `make effects`
             Test:   tests/host/test_effects.c, tests/host/test_prefs.c

    NAR-089  Effects in the text, ours: the in-text commands of TRN-018
             also take the words of NAR-088 (none, robot, ... child) and
             default. 7F \robot changes the effect from there on, as
             7F \italiano changes the language: for good outside every
             scope, until 7F } inside one; a scope brings back language and
             effect together. default brings back the effect of the request
             and of the preferences (NAR-088); none is no effect at all. A
             command wins over the preferences and over robotic mode (whose
             one tone stays); child is the boy or girl of NAR-084 of any
             request. Language names come first: no effect is named like
             one of our languages. The commands work in the text of unit 1
             (U1-008), in Translate() (TRN-018), and in the phonemes of
             unit 0: there a 7F command is no longer a wrong symbol, each
             part between commands is read as before, and a write with no
             7F, as every old program sends, is read exactly as before.
             Translate() writes 7F \name into its phonemes where the
             effect changes, so that unit 0 says them with it; TranslateAs()
             and SetAccent() keep the effect chosen. Each write starts with
             the effect of its request.
             Source: our decision, 2026-12-20 (the owner: effects from the
             text and the phonemes, shown in Say)
             Test:   tests/host/test_accents.c (effects); tests/vamos/
                     test_accents.c, "unit 0: the effect of the phonemes",
                     "Translate() keeps the effect in the phonemes", "unit 1:
                     the effect of the text", "unit 1: default is the
                     request's own"

    NAR-090  Output, ours, AmigaOS 3 only: OUTPUT=AUDIO.DEVICE in the
             preferences sends the sound to audio.device instead of
             ahi.device, 8 bits at about 22050 Hz from Chip RAM. The first
             write to speak allocates the channels with its ch_masks and
             nm_masks, in their order, at the priority of the request
             (ln_Pri), without waiting: the same channels on both sides
             play the same sound. They stay allocated until there is
             nothing left to say; a write that comes meanwhile with other
             masks uses them too. No channel free gives ND_CantAlloc (-6)
             at once; audio.device missing gives ND_NoAudLib (-3); a
             channel taken by a program of a higher priority ends the write
             with ND_CantAlloc. The V37 priority field still has no effect
             (NAR-076). OUTPUT=AHI is the default; OS4 and MorphOS ignore
             the key, their audio.device being built on AHI.
             Source: our decision, 2026-12-22 (the owner: audio.device as a
             choice of the preferences, AHI the default, the masks of the
             request, 8 bits at 22050 Hz); the masks and their order as
             the header and audio.device describe them
             Test:   tests/vamos/test_paula.c, with the audio.device of
                     tests/compat/fake_paula.h (masks, priority, channels
                     held or taken, CMD_STOP, AbortIO, the sound in 8
                     bits); tests/host/test_prefs.c (the key); the sound on
                     a real Amiga

    NAR-091  The sex in the text, ours: the in-text commands of NAR-089 also
             take female and male. From there on, or inside a scope, a
             request with the factory rate, pitch and sex speaks with the
             voice of that sex and language of the preferences, with its
             rate and pitch (the other of the same pair: system-male
             becomes system-female in the language of the system); any
             other request keeps its own rate and pitch
             and changes only its sex, a boy or girl of NAR-084 staying a
             child. default brings back the sex of the request together
             with its effect. They work where the effects work: unit 1,
             Translate() (which writes 7F \female or 7F \male into its
             phonemes where the sex changes), the phonemes of unit 0, and
             the typed commands of Say and SPEAK: (SAY-016, SAY-017,
             SPK-013). A name that is no language, effect or sex changes
             nothing, as NAR-089 says; before 45.1 it was read as default.
             Source: our decision, 2026-12-24 (the owner: a woman's voice
             chosen from the text)
             Test:   tests/host/test_accents.c (sexes, "an unknown name is
                     not default"); tests/host/test_prefs.c (sexes);
                     tests/vamos/test_accents.c, "Translate()
                     keeps the sex in the phonemes", "unit 0: the sex of
                     the phonemes", "unit 1: the sex of the text", "unit 1:
                     default brings back the sex"

## 5. Error codes

| Code | Name | When | Rule |
|---|---|---|---|
| -2 | ND_NoMem | no memory; same number as IOERR_ABORTED | NAR-017 for aborted |
| -3 | ND_NoAudLib | ahi.device, or audio.device, cannot be opened | NAR-025, NAR-090 |
| -4 | ND_MakeBad | never returned by us | |
| -5 | ND_UnitErr | unit not 0 or 1 | NAR-002 |
| -6 | ND_CantAlloc | no channel masks, AHI cannot play, or no channel of audio.device | NAR-046, NAR-025, NAR-090 |
| -7 | ND_Unimpl | unknown command | NAR-013 |
| -8 | ND_NoWrite | read with no write to follow | NAR-030 |
| -9 | ND_Expunged | never returned by us: exec waits | |
| -20 | ND_PhonErr | wrong phoneme | NAR-060 |
| -21 | ND_RateErr | rate | NAR-040 |
| -22 | ND_PitchErr | pitch | NAR-041 |
| -23 | ND_SexErr | sex | NAR-043 |
| -24 | ND_ModeErr | mode | NAR-042 |
| -25 | ND_FreqErr | sampfreq | NAR-044 |
| -26 | ND_VolErr | volume | NAR-045 |
| -27 | ND_DCentErr | centralize | NAR-048 |
| -28 | ND_CentPhonErr | centphon | NAR-049 |

    NAR-060  A wrong phoneme gives ND_PhonErr (-20), and io_Actual is minus
             the position of the wrong symbol, counting from 0: at the very
             start it is 0. 33.2 gives the position as a positive number
             counted from 1; we follow 37.7.
             Source: autodoc; oracle 37.7
             Test:   narrator_oracle.c, "phonemes [XX]", "phonemes [DHIHS XX
                     IHZ.]", "phonemes [DHIHS 4 IHZ.]" [local]

    NAR-061  Phonemes are upper case only.
             Source: oracle 37.7, 33.2
             Test:   narrator_oracle.c, "phonemes [/heh4low.]" [local]

## 6. Phoneme alphabet

The phoneme of espeak-ng for each symbol is in
`src/core/narrator_phonemes.c`. Errors: NAR-060, NAR-061.

| Kind | Symbols |
|---|---|
| Vowels | AA AE AH AO AW AX AY EH ER EY IH IX IY OH OW OY UH UW |
| Vowel and consonant in one | IL IM IN UL UM UN |
| Consonants | B CH D DH F G J K L M N NX P R S SH T TH V W WH Y Z ZH /C /H |
| Special | DX (short T) LX RX (L and R after a vowel) Q (glottal stop) QX (silent) |
| Others | space ( ) - , . ? # |

    NAR-062  A sentence ends at a full stop, a question mark, # or a 0 byte.
             A wrong symbol silences only its own sentence: the sentences
             before it are spoken, then the error comes. A comma does not end
             a sentence.
             Source: oracle 37.7 (sound before the error seen on the silent
                     device, 2026-12-17)
             Test:   tests/host/test_narrator_phonemes.c; narrator_oracle.c,
                     "odd [...]" [local]

    NAR-063  The symbols are those of the table below. A name of two letters
             is read before a name of one: TH is never T and H, and THH is
             wrong because H alone does not exist. 33.2 also takes a few
             undocumented names; we follow 37.7.
             Source: oracle 37.7
             Test:   tests/host/test_narrator_phonemes.c; narrator_oracle.c,
                     "family ..." [local]

    NAR-064  Any number of digits from 0 to 9 may follow a vowel, LX or RX,
             with nothing between. A digit anywhere else is wrong.
             Source: oracle 37.7
             Test:   tests/host/test_narrator_phonemes.c; narrator_oracle.c,
                     "family *4", "family **4", "odd [AH 4]" [local]

    NAR-065  Space and ( ) only separate words; - is a short pause, a comma a
             longer one, ? gives the tone of a question, # ends a sentence as
             the full stop does.
             Source: oracle 37.7 (durations); the tone is of espeak-ng
             Test:   tests/host/test_narrator_phonemes.c

    NAR-066  Stress: 0 or no digit none, 1-2 weak, 3-6 normal, 7-9 strong;
             the last digit counts. In the original the pitch rises a little
             with every step.
             Source: measured on the sound of 37.7, 2026-12-17; the steps are
                     our decision
             Test:   tests/host/test_narrator_phonemes.c

    NAR-067  A text may have any length: 5000 characters are spoken whole.
             Words of more than 48 symbols are cut in two, because espeak-ng
             drops what goes past its word buffer.
             Source: oracle 37.7, 33.2 (length); our decision
             Test:   tests/host/test_narrator_phonemes.c

    NAR-068  Phonemes are always spoken by an English voice. It is British:
             an R is heard only before a vowel, otherwise it changes the
             vowel before it. The only exception: the exact phonemes of a
             translation kept by Translate() are its text (TRN-019).
             Source: our decision
             Test:   tests/host/test_narrator_phonemes.c

## 7. Mouth shapes and sync

Used by programs such as SayToy to move a mouth and highlight words. The
shapes themselves are ours, as the sound is. The recorded answers are the lines
"events" and "mouth" of 37.7; tests/host/test_speech_events.c asks the same.

    NAR-030  CMD_READ with no write speaking or queued fails at once with
             ND_NoWrite (-8). This is also how a program learns that the
             speech has ended.
             Source: header, autodoc; oracle 37.7, 33.2
             Test:   narrator_oracle.c, "CMD_READ without write", "last error
                     -8" [local]

    NAR-031  A read follows the write with the same io_Unit. If only other
             openings are speaking, it fails with ND_NoWrite, as the autodoc
             says, but only when that speech ends.
             Source: autodoc; timing of 37.7
             Test:   narrator_oracle.c, "units: read of another opening"
                     [local]

    NAR-032  While the device is stopped, reads of a queued write wait.
             Source: oracle 37.7, 33.2
             Test:   narrator_oracle.c, "units: read of the same opening,
                     stopped" [local]

    NAR-033  With mouths not 0, a read returns when the shape changes, with
             width and height, and sets bit 0 of sync, which the
             documentation does not mention.
             Source: autodoc; oracle 37.7
             Test:   narrator_oracle.c, "mouths" [local]

    NAR-034  NDF_WORDSYNC gives one event for each word, bit 1 of sync;
             NDF_SYLSYNC one for each syllable, bit 2. Events that happen
             together come in one read with all their bits.
             Source: header, autodoc; oracle 37.7
             Test:   narrator_oracle.c, "word sync", "syllable sync", "mouths
                     and sync" [local]

    NAR-035  With mouths 0 and no sync flag there are no events: reads fail
             with ND_NoWrite, when the speech ends.
             Source: oracle 37.7; timing of 37.7
             Test:   narrator_oracle.c, "no mouths" [local]

    NAR-036  Every vowel is a syllable; a word without vowels counts as one.
             The first syllable comes together with its word.
             Source: oracle 37.7
             Test:   tests/host/test_speech_events.c

    NAR-037  A word is announced only if a vowel was spoken since the last
             word announced or since the start of the sentence: "S AH" is one
             word and two syllables. The documentation does not say it.
             Source: oracle 37.7
             Test:   tests/host/test_speech_events.c

    NAR-038  Shapes are on the scale of the original: height 0 to 15, width 4
             to 14, 10/0 for the mouth at rest. The first event is the mouth
             at rest, even if the text starts with a vowel, and so is the
             last. B, P and M close the lips at every
             rate. For each vowel the widest opening is within 2 of the width
             and 4 of the height of 37.7.
             Source: oracle 37.7 (scale); our decision (shapes)
             Test:   tests/host/test_speech_events.c

    NAR-039  A syllable after the first is announced when its vowel starts;
             the original announces it a little earlier, at the consonant
             before the vowel.
             In the test sentence it comes up to about 70 ms earlier.
             Source: oracle 37.7 (order of events); timing of 37.7; our
                     decision
             Test:   tests/host/test_speech_events.c; tests/vamos/
                     test_narrator.c for events against the sound

    NAR-053  The mouth is written right after the request, where mn_Length of
             the write says: byte 70 for programs older than V37, byte 88 for
             the new structure. Neither the flag nor the length of the read
             matters. For any other length 37.7 writes at that byte, outside
             the fields of the structure; ours uses byte 88 from 88 up and
             byte 70 below, so that a program with a wrong length works.
             Source: oracle 37.7; 33.2 for byte 70; our decision (other
                     lengths)
             Test:   narrator_oracle.c, "old mouths" [local]

    NAR-054  Events are not kept: a read sent late gets the present shape,
             and those before it are lost.
             Source: timing of 37.7
             Test:   narrator_timing.c, "mouths, first read after 1200 ms"
                     [local]

    NAR-055  With several writes of one opening, a read follows the last one
             sent: it waits while the others speak, and gets events only if
             that last write asked for them.
             Source: oracle 37.7
             Test:   narrator_oracle.c, "two writes, mouths ..." [local]

    NAR-056  With several reads waiting, each change answers one of them.
             Each read is compared with the shape it returned last, so two
             reads may return the same shape one after the other.
             Source: timing of 37.7
             Test:   narrator_timing.c, "two reads together" [local]

## 8. translator.library

Translate() of Commodore, and the functions of Francesco Devitt's library
(42.4, and 43.1 by M. L. Barlow), written from their documentation only. The
phonemes come from espeak-ng and may differ from the original's; the lines
starting with "text" in the expected answers are for comparison, not rules.

    TRN-001  Translate() returns 0 when the whole text was translated. The
             result ends with a 0 byte inside the buffer.
             Source: autodoc; oracle 37.1, 34.3, 33.2
             Test:   translator_oracle.c, "plain" [local];
                     tests/host/test_translate.c

    TRN-002  An empty text returns 0 and an empty string. Spaces or
             punctuation alone return 0 and a string that is not empty: the
             originals copy them, ours gives one space, if there is room for
             it and the 0 byte.
             Source: oracle 37.1, 34.3, 33.2
             Test:   translator_oracle.c, "empty text", "only spaces", "only
                     a full stop" [local]; tests/host/test_translate.c

    TRN-003  When the buffer is too small, the translation stops between two
             words and the code is minus the position in the text where the
             next word starts. Calling again from there goes on with no word
             lost or repeated.
             Source: autodoc; oracle 37.1, 34.3, 33.2
             Test:   translator_oracle.c, "text stops", "text continue"
                     [local]; tests/host/test_translate.c

    TRN-004  Exactly how many words fit may differ from the original, which
             wants some spare room in the buffer.
             Source: oracle 37.1, 34.3, 33.2; our decision
             Test:   translator_oracle.c, "text stops" [local]

    TRN-005  When not even the first word fits, the code is 0 (nothing was
             translated, so the position is 0) and the result is an empty
             string, if there is room for its 0 byte. With outLength 0 or
             less nothing is written.
             Source: our decision; the originals are not a model here, see
                     TRN-006
             Test:   tests/host/test_translate.c

    TRN-006  Nothing is ever written outside the buffer. Intended difference:
             in the case of TRN-005 the originals look for a space before the
             start of the buffer and write there, over the memory of the
             program.
             Source: oracle 37.1, 34.3, 33.2
             Test:   translator_oracle.c, "bug: ..." [local];
                     tests/host/test_translate.c, buffers of the exact size
                     with the address sanitizer

    TRN-007  Only inLength bytes are read: a word cut by the length is
             translated as it is.
             Source: autodoc; oracle 37.1, 34.3, 33.2
             Test:   translator_oracle.c, "text cut at 5" [local];
                     tests/host/test_translate.c

    TRN-008  A 0 byte before inLength ends the text: the program finds only
             the part before it translated, and the code is 0.
             Source: oracle 37.1, 34.3, 33.2
             Test:   translator_oracle.c, "text with a 0 after 3" [local];
                     tests/host/test_translate.c

    TRN-009  Long texts and very long words are safe: 1199 bytes of words and
             one word of 1199 letters return 0. Only in a word of more
             than 400 letters can the position of TRN-003 be inside it.
             Source: oracle 37.1, 34.3, 33.2; our decision for the position
             Test:   translator_oracle.c, last lines [local];
                     tests/host/test_translate.c

    TRN-010  The result has only phonemes, stress digits and marks of the
             narrator alphabet (section 6), so the narrator reads it without
             errors.
             Source: autodoc
             Test:   tests/host/test_translate.c, every result goes to our
                     phoneme reader. On 2026-12-17 narrator 37.7 and 33.2
                     accepted the results for 3194 words and for the texts
                     of tests/texts and of the oracle

    TRN-011  After a word, a comma gives a comma and . ; : ! give a full
             stop. Intended difference: a question mark stays a question
             mark, so that the narrator speaks a question; the originals
             write a full stop.
             Source: oracle 37.1, "text" lines; our decision
             Test:   tests/host/test_translate.c

    TRN-012  The text is Latin-1. Nothing in it is a command for the speech
             engine: [[ ]], < > and control characters are text or spaces.
             Source: our decision
             Test:   tests/host/test_translate.c

    TRN-013  Words stay separate: "in the" gives two words, where espeak-ng
             would join them, so that the word events of the narrator (NAR-034)
             follow the text.
             Source: oracle 37.1, "text" lines
             Test:   tests/host/test_translate.c

    TRN-014  translator.library has the engine of narrator.device, which only
             its own process may use: Translate() hands the text to that
             process and waits. While a write speaks it waits at most for the
             sentence being made; the speech goes on unchanged. OpenLibrary()
             starts that process if it is not running, and returns NULL when
             it cannot: no backtosay.library, too little memory, or a caller
             that is a task and not a process.
             Source: our decision; the original translates in the caller
             Test:   tests/vamos/test_narrator.c, "translated while speaking";
                     make test-vamos-device, translator answers

    TRN-015  When Translate() cannot translate (the library was not opened
             with OpenLibrary(), or there is no memory for the voice) it
             returns 0 and an empty string, if outLength is above 0.
             Source: our decision
             Test:   none: needs a failing allocation

    TRN-016  Each OpenLibrary() gets a library base of its own, as in
             Devitt's library, with its own accent: SetAccent() and the
             in-text commands change it for that opening only. It starts as
             the language of the voice of the preferences (NAR-075), or for
             their "system language" voices the first language of the Locale
             preferences that BackToSay speaks; English otherwise. The
             language is read again at every call, so a change of the
             preferences counts from the next Translate().
             Source: Devitt's autodoc (--background--, SetAccent); our
                     decision, 2026-12-18, for the preferences
             Test:   tests/vamos/test_accents.c, "a base for each opening",
                     "each opening its accent"

    TRN-017  An accent is named as Devitt's files are: a name, or a path
             whose last part is the name, with or without ".accent", in any
             case. The names of his files (american, english, deutsch,
             italiano, polski), those of version 43 (berlin, paris, !USA,
             chaucer), the Locale names of the languages and our codes (it,
             fr...) name our languages; others (cymraeg, island, klingon,
             maori, suomi, svenska) name none of ours. Devitt's .accent files
             and ENV:Sys/Translator.prefs are never read: espeak-ng does the
             work.
             Source: Devitt's translator.man, sections 5 and 7; Barlow's
                     Tran43pch.readme
             Test:   tests/host/test_accents.c

    TRN-018  In-text commands have the form of 43.1, each after the
             character 7F (hex): 7F \name changes the accent, the name
             ending at the first character that is not a letter or a digit;
             7F { opens a scope, which holds a change made just before it;
             7F } closes it and brings back the accent from before. A change
             outside every scope stays for the following calls. Commands are
             not spoken; a name of none of our languages changes nothing; a 7F
             with no command after it is left out; scopes may nest, eight are
             kept. Without the 7F, \ and braces are text, as in 43.1.
             Source: Devitt's translator.man, section 5; Barlow's
                     update.man, 2.6
             Test:   tests/host/test_accents.c; tests/vamos/test_accents.c,
                     "scope", "a change for good", "no 7F, no command"

    TRN-019  A translation that is not all English is kept, text and
             accents, with the last three others. When unit 0 of
             narrator.device gets exactly its phonemes (up to their 0 byte),
             it speaks the text with the voice of each language, the same
             sound as unit 1 (U1-008); phonemes that differ in any byte are
             spoken as phonemes. A text longer than 4096 bytes is not kept.
             The phonemes are still those of the narrator, near each sound
             of the language, for programs that show or change them.
             Source: our decision, 2026-12-18
             Test:   tests/vamos/test_accents.c, "the phonemes of
                     Translate(): the text in Italian", "changed phonemes"

    TRN-020  TranslateAs(input, inputLen, output, outputLen, accent), A2 the
             name of an accent, translates as Translate() starting in that
             accent, for that call only; with a name of none of our
             languages, in the accent of the opening. Devitt documents only
             its registers.
             Source: Devitt's translator.fd; our decision for its meaning
             Test:   tests/vamos/test_accents.c, "TranslateAs"

    TRN-021  LoadAccent(name) returns TRUE if the accent is one of our
             languages and its pack is installed: espeak-ng loads a language
             when it speaks it, so there is nothing to load. SetAccent(name)
             does the same check and, if TRUE, makes it the accent of the
             opening, with no scope open. No requester is shown.
             Source: Devitt's autodoc (LoadAccent, SetAccent); our decision
             Test:   tests/vamos/test_accents.c, "SetAccent italiano",
                     "LoadAccent a path", "LoadAccent maori"

    TRN-022  Where no command, SetAccent() or TranslateAs() chose the
             language, the text is recognised before the language of the
             preferences is used: the frequent short words of each language
             installed are counted, each language reading the text in its own
             8-bit set. A language is chosen only with four words or more,
             two of them in its list at least, and more than twice as many as
             in any other list; otherwise the preferences choose. The switch
             DETECT=ON|OFF of the preferences (ON by default) turns it off.
             Source: our decision, 2026-12-19 (plan, "cautious detection")
             Test:   tests/host/test_detect.c; tests/vamos/test_accents.c,
                     "detected Italian", "too short", "switch off"

    TRN-023  A text without letters (spaces, line feeds, digits,
             punctuation) that no command gives a language takes the
             language of the last Translate() with letters, not that of the
             preferences: so the line feed that ends a file read in English
             does not load the Italian voice of an Italian system, which
             stopped the English one for 2.6 s on the Vampire V4. With no
             earlier text, the preferences choose, as before.
             Source: our decision, 2026-12-22 (a hole in the debug log of
             the owner's Vampire)
             Test:   tests/vamos/test_accents.c, "no letters: the last
                     language"

Slots: Translate -30, then Devitt's TranslateAs -36, LoadAccent -42,
SetAccent -48 (his translator.fd). New functions come after them.

## 9. Say and SPEAK: option grammar

Questions asked to Say 37.4 in vamos by tests/compat/say_oracle.c, with a
fake narrator.device and translator.library that print every call; the
answers are in tests/compat/expected/say-37.4.txt (its messages replaced by
"(message)") and, where ours differ on purpose, say-ours.txt. Test of every
rule: make test-vamos-device, and make oracle [local] for the original. The
keywords LANG= VOICE= CHARSET= EFFECT= are ours (SAY-012 to SAY-014,
SAY-016): the original
speaks them as text.

    SAY-001  Arguments that are not options are joined, each followed by one
             space, and spoken as one piece. An option ends the piece: the
             text before it is spoken with the settings before it, the text
             after with the new ones, which stay for the rest of the line.
             Source: oracle 37.4, "hello -f there", "-s200 hello -s100 there"

    SAY-002  Arguments are split at spaces. One that starts with " ends at
             the next "; inside it *" is " and *N a line feed (also *E is
             escape, and * before any other character is that character).
             A " inside a word is a character. A quoted argument that starts
             with - is still an option; "" alone is a piece of one space.
             Source: oracle 37.4; our decision for *E and other characters

    SAY-003  An option is - and one letter; only that letter counts, the rest
             of the argument is ignored (-fs100 is -f). -m male, -f female,
             -r robot, -n natural; the last one given wins. Capitals are
             unknown options.
             Source: oracle 37.4, "-fr", "-fs100", "-M"

    SAY-004  -s and -p take the number written right after the letter, its
             digits up to the first other character (-s100f is 100). Speed
             40-400, pitch 65-320. Any other value, or none, gives a message
             and the setting stays as it was; the next argument is then text
             as usual ("-s 100 hello" says "100 hello").
             Source: oracle 37.4

    SAY-005  -x: the next argument names a file, spoken after the text before
             -x, as its own pieces; -x as the last argument does nothing; a
             file that cannot be opened gives a message. A piece of a file
             ends after . ! or ?, or at 512 bytes. Intended differences: the
             mark ends a piece only when a space, a line end or the end of
             the file follows (the original cuts 3.5 in two), and a piece
             with no mark ends at its last space (the original cuts at 513
             bytes, inside a word).
             Source: oracle 37.4; our decision

    SAY-006  An unknown option, also - alone, gives a message; the rest of
             the line goes on.
             Source: oracle 37.4

    SAY-007  The return code is 0 in all the cases above, also after a
             message. Our decisions: 20 when narrator.device or
             translator.library cannot be opened; Ctrl-C stops the speech
             (AbortIO), prints ***Break and returns 5.
             Source: oracle 37.4; our decision

    SAY-008  narrator.device unit 0 is opened, then translator.library
             (version 0), before the options are read; both are closed at
             the end. Every piece: Translate() into 512 bytes, then a
             CMD_WRITE of the result, its length in io_Length, with a request
             of 88 bytes without NDF_NEWIORB, 4 channel masks, rate, pitch,
             mode and sex of the options, and the other fields as
             OpenDevice() left them. Intended difference: ours sends the next
             write while the last one speaks, so there is no silence between
             pieces; the original waits for each.
             Source: oracle 37.4; our decision

    SAY-009  Intended difference: when the phonemes of a piece do not fit in
             512 bytes the original says nothing of that piece. Ours goes on
             from where Translate() stopped (TRN-003) and says all of it.
             Source: oracle 37.4, the long questions; our decision

    SAY-010  With no text and no -x the original opens its windows, also
             from the Shell. Ours reads Input() when it is not interactive
             (a pipe or a file), as a file of -x, with the options of the
             line; otherwise it opens its window (SAY-015). Without MUI, from
             an interactive Shell it prints how to use it, and from
             Workbench a requester says what to install; only if that cannot
             be shown, a console window speaks each line typed there.
             Source: our decision (plan, "Say and SPEAK:")

    SAY-011  The messages are our own words, at the same moments.
             Source: our decision

    SAY-012  LANG=name, one argument, the keyword in any case, chooses the
             language of the text after it, as an option does (SAY-001): a
             name of TRN-017 (it, italiano, deutsch...). Say then calls
             TranslateAs() with the name of Devitt's file (italiano...),
             after LoadAccent() tells it is installed. LANG= with no name
             goes back to the language Translate() chooses (TRN-016,
             TRN-022). An unknown name, a translator.library older than 42,
             or a language not installed give a message; a language not
             installed is then English. Any of these makes the return code
             5, as the plan says, unless a worse one comes. A quoted keyword
             is still a keyword, as a quoted option (SAY-002).
             Source: our decision (plan, "Say and SPEAK:")
             Test:   say_oracle.c, the questions with LANG=

    SAY-013  VOICE=name chooses a voice of the preferences, it-female,
             de-male, system-female...: its sex, as -f or -m, and its
             language, as LANG= (system: the language Translate() chooses).
             Rate and pitch are those of the options; at the factory values
             the voice of the preferences gives its own (NAR-075). An
             unknown voice gives a message and return code 5.
             Source: our decision
             Test:   say_oracle.c, the questions with VOICE=

    SAY-014  CHARSET=name says the set of the text after it: utf-8, latin1
             (iso-8859-1), latin2 (iso-8859-2), greek (iso-8859-7); auto,
             or nothing, goes back to the default. By default a piece that
             holds UTF-8 sequences of more than one byte, and no other byte
             above 127, is UTF-8; another is already in the set of its
             language. Say turns a piece in another set into the 8-bit set
             of its language (SAY-012), or, with no language chosen, into the
             one of Latin-1, Latin-2 and Greek that has the most of its
             characters; a character that set has not becomes its nearest
             letters or a space. An unknown set gives a message and return
             code 5. Cyrillic comes with Russian.
             Source: our decision, 2026-12-19
             Test:   say_oracle.c, the questions with CHARSET= and the files
                     utf8.txt, latin1.txt; tests/host/test_detect.c

    SAY-015  The window of Say, ours, in MUI (or Zune): a text, Speak, Stop,
             Help (since 2026-12-20 in place of Demo: a window that sums up
             the use, the commands and the phonemes of narrator.device and
             of espeak-ng, also with the Help key; the sample of each
             language stays in the Test of the preferences), Preferences,
             the voice, rate and pitch, the phonemes of what is said
             (translator.library) and a mouth moved by the shapes of
             narrator.device (NAR-033). It speaks through unit 1. The
             phonemes can be changed: Return in their field speaks them as
             written, through unit 0, and Speak says them too when they were
             written by hand (until the text changes) or the text is empty;
             with "the text is phonemes" on, Speak
             and Return send the text field itself to unit 0, to try
             phonemes typed by hand. With "voice
             of the preferences" on, as it starts, each write is the factory
             request with no language, so that the voice, language, detection
             and effect of the preferences speak (NAR-075, NAR-088, U1-010);
             off, the voice, rate and pitch chosen there. Text files given to
             Say from Workbench (default tool, extended selection) or dropped
             on the window are read, in pieces cut after a sentence; a file
             that holds UTF-8 is sent as UTF-8 (U1-009). The arguments and
             return codes of the Shell do not change. The window runs at
             priority 1: above the worker when it is ahead (0), below it
             when it is behind (10), so that the mouth follows the voice and
             the voice never waits for the window. The menu has Guide (since
             2026-12-20), which opens the manual of the package,
             HELP:<language>/BackToSay.guide, in MultiView; the preferences
             have it too. Without HELP: it is in LOCALE:Help/; the drawer
             of a language has the name the Locale gives (italiano) or its
             English name (italian), which AmigaOS 4 uses: both are tried.
             Source: our decision, 2026-12-19 (plan step 8); the English
             names of LOCALE:Help seen on the X5000, 2026-12-24
             Test:   none automatic (vamos has no MUI): tried on the Vampire,
                     where the mouth follows the voice; in Amiberry it may
                     lag behind

    SAY-016  Effects in Say, ours (NAR-089). From the Shell, EFFECT=name,
             one argument, the keyword in any case, gives our
             translator.library the command 7F \name once, which it keeps
             for the text after it; an unknown name, or a translator.library
             older than 45, gives a message and return code 5, as SAY-012.
             In the window, an Effect list (no command, the effects of
             NAR-088, default) writes its command, \robot, where the cursor
             is in the field last typed in (the text if none), as if it had
             been typed: the field always shows, as text, what was chosen
             and typed. Turning the list again replaces that command in
             place while the field and its cursor are as it left them; "no
             command" takes it away; after typing or moving the cursor, the
             next change writes a new command. In the
             fields, where 7F cannot be typed, \name of a language, of an
             effect or default, \{ and \} become the commands of TRN-018 and
             NAR-089 when they are spoken; a \ before anything else stays
             text. The phonemes shown write the commands the same way, and
             they speak as they are, so that unit 0 finds the text they
             came from (TRN-019). A line next to the list says what else can
             be typed.
             Source: our decision, 2026-12-20 (the owner: a cycling list as
             in the preferences, replacing in place, and the field shows the
             text of what was chosen and typed; \robot without 7F)
             Test:   tests/compat/say_oracle.c, "EFFECT=robot hello",
                     "effect=Default hello", "EFFECT=opera hello"; the window
                     by hand (vamos has no MUI)

    SAY-017  COMMANDS=ON, ours, one argument, the keyword and its value in
             any case: from there on, in the text of the arguments, of -x
             and of a pipe, \name, \{ and \} typed without 7F become the
             in-text commands of TRN-018 and NAR-089, as in the window
             (SAY-016); a \ before anything else stays text. COMMANDS=OFF,
             the default, leaves them as text, as 37.4 does. Another value
             gives a message and return code 5, as SAY-012.
             Source: our decision, 2026-12-22 (the owner: a text editor
             cannot type 7F; an option, so old texts read as before)
             Test:   say_oracle.c, the questions with COMMANDS=

SPEAK: was asked the questions of tests/compat/speak_oracle.c: speak-handler
37.4 runs in vamos with the fakes of fake_speech.h, and the program sends the
packets that dos.library sends, starting one handler for each Open. Its
answers are in tests/compat/expected/speak-37.4.txt; ours where they differ on
purpose ("==~") in speak-ours.txt. Test of every rule: make test-vamos-device
(build/vamos/speak.ok), tests/host/test_speak.c, and make oracle [local].

    SPK-001  Each Open of SPEAK: starts its own handler; the mount file keeps
             no task. 37.4 opens translator.library (any version) and
             narrator.device unit 0 before it answers the startup packet;
             ours opens them when the Open comes, after: dos.library keeps
             its list of devices locked until the startup is answered, and
             our narrator.device starts a worker that reads LIBS: and ENV:
             (on the Vampire, AmigaOS 3.1/3.9, the whole system stopped).
             The order of those lines is the only difference in the answers
             of speak_oracle.c. The name opened gives the options: after the first ":",
             "opt" in any case, then the end or "/", then the options;
             another name (SPEAK:hello) has none. Every option starts from
             the factory values of narrator.device. The file handle is
             interactive (fh_Port -1), as in 37.4.
             Source: oracle 37.4
             Test:   speak_oracle.c, "SPEAK:hello", "SPEAK:opt/f"

    SPK-002  The options are letters, "/" between them or not: m male, f
             female, r robot, n natural, sNNN rate (40 to 400), pNNN pitch
             (65 to 320); a number out of range, or a letter of no option,
             changes nothing ("opt/fr" is f and r). Unlike 37.4, capitals
             count for every option (37.4 takes F but not S200), and "opt"
             alone changes nothing (37.4 gives a female voice).
             Source: oracle 37.4; our decision for the capitals and "opt"
             Test:   speak_oracle.c, the questions with opt/

    SPK-003  The voice is the voice of narrator.device: the request keeps
             its factory volume, sample rate and mouths, old size (88
             bytes), unit 0, flags 0, as in 37.4.
             Source: oracle 37.4
             Test:   speak_oracle.c, every write

    SPK-004  Every Write is answered with its length, after what it
             completes has been spoken; Close after the rest. Reading, or
             opening to update, fails with ERROR_ACTION_NOT_KNOWN and the
             handler ends; so does any other packet before the Open (a
             Lock), since nothing would end that handler; after the Open,
             other packets fail and the file stays open.
             Source: oracle 37.4
             Test:   speak_oracle.c, "[<]", "[+]"

    SPK-005  Text is spoken a sentence at a time: up to ".", "!" or "?"
             followed by a blank, the punctuation kept; also up to the end
             of a Write that ends a line, up to Close, or, for a sentence of
             more than 1024 bytes, up to its last word that fits. 37.4
             speaks each Write by itself, so that text written in pieces
             is cut inside words, drops the last character of each Write and
             one character every 510, and drops ".", "!"; ours does not.
             Source: our decision, 2026-12-19
             Test:   speak_oracle.c, "[hel] + [lo world]", "Hi. How are
                     you?"; test_speak.c

    SPK-006  d0 (the default): a line feed or a carriage return inside a
             sentence is a space; d1: it ends the sentence.
             Source: oracle 37.4; readme of Fritsch's speak-handler 39.1
             Test:   speak_oracle.c, "opt/d1", "opt/d0"

    SPK-007  o1: a line of the text that starts with "opt/", in any case,
             sets the options of SPK-002, SPK-008, SPK-009, SPK-013 for what
             comes
             after it, up to a blank; the whole line is not spoken. o0, the
             default: the line is text. 37.4 looks only at the start of a
             Write and drops all of it; ours looks at every line, as the
             readme of Fritsch's handler says.
             Source: our decision, 2026-12-19 (readme of Fritsch's 39.1)
             Test:   speak_oracle.c, the questions with opt/o1

    SPK-008  a1: the text is phonemes, given to narrator.device without
             translator.library; a0, the default: it is text.
             Source: oracle 37.4
             Test:   speak_oracle.c, "opt/a1"

    SPK-009  l<name>, ours: the language of the text, a name of TRN-017 (lit,
             litaliano, ldeutsch), spoken with TranslateAs() if
             LoadAccent() says it is installed, in English if it is not; "l"
             alone goes back to Translate(), which recognises the language
             (TRN-022). With a translator.library older than 42, Translate().
             Source: our decision (plan, "SPEAK:")
             Test:   speak_oracle.c, "opt/lit", "opt/lpl"

    SPK-010  A handler that cannot open narrator.device or
             translator.library answers the Open with ERROR_OBJECT_NOT_FOUND
             and ends.
             Source: our decision
             Test:   none yet (vamos always has both)

    SPK-011  Letters above 127 are spoken: a text that holds UTF-8
             sequences of more than one byte is turned into the 8-bit set
             of its language, as Say does (SAY-014); 37.4 makes them spaces.
             Source: our decision, 2026-12-19
             Test:   speak_oracle.c, "Perch\xe9", the UTF-8 question

    SPK-012  Several Opens may speak at the same time: each handler keeps
             all it needs for itself, and narrator.device puts their
             requests in turn.
             Source: our decision
             Test:   by reading (src/speak/common/handler.c has no globals
                     but SysBase)

    SPK-013  c1, ours: \name, \{ and \} typed without 7F become the
             in-text commands of TRN-018 and NAR-089, as in the window of
             Say (SAY-016), so that a file saved from a text editor may
             change language and effect; a \ before anything else stays
             text. c0, the default, leaves them as text, as 37.4 does. In
             the name (SPEAK:opt/c1) or in an option line (SPK-007). A
             change stays for the next sentences of the same Open, as
             TRN-018 says of the calls.
             Source: our decision, 2026-12-22 (the owner: an option, so
             old texts read as before)
             Test:   speak_oracle.c, the questions with c1 and c0;
                     tests/host/test_accents.c, typed()

## 10. Unit 1 and new functions

Our own contract for new programs: text, language, voice, effect, in-text
commands (one format based on Devitt's), SSML in expert mode, phonemes of
any language between [[ ]]. The interface is `include/devices/narrator_bts.h`.
Effects in the text: NAR-089. Still to come: SSML, Cyrillic.

    U1-001   Unit 1 opens as unit 0 does (NAR-001, NAR-003 to NAR-005) and
             takes the same commands: writes, reads, stop, start, flush,
             reset and AbortIO behave as at unit 0 (sections 3 and 7), and
             the fields of the request have the same meaning and errors
             (sections 4 and 5). Only io_Data differs: text, not phonemes.
             Source: our decision, 2026-12-18
             Test:   tests/vamos/test_narrator.c, "unit 1 opens"

    U1-002   The language of a write is in struct bts_narrator_rb, the
             request of V37 followed by language[8], when flags has
             NDF_BTSIORB (bit 7) and mn_Length covers the whole structure.
             OpenDevice() clears it when NDF_BTSIORB is set and mn_Length
             covers language, as it fills the V37 fields for NDF_NEWIORB; a
             shorter request with the bit set by chance is never written
             past its end (reported by a beta tester, 2026-12-20). The V37
             fields still count only with NDF_NEWIORB.
             Source: our decision, 2026-12-18, after the extension of V37
             Test:   tests/vamos/test_narrator.c, "OpenDevice clears the
                     language"

    U1-003   The language is a code of two letters, upper or lower case:
             en, it, fr, de, es, el, pl. An empty one, or a request without
             the extension, is recognised (U1-010); if it is not clear, it
             uses the language of the voice of the preferences; for their
             "system language" voices, the first language of the Locale
             preferences that BackToSay speaks.
             Source: our decision, 2026-12-18
             Test:   tests/vamos/test_narrator.c, "no language:
                     recognised"; tests/vamos/test_accents.c, "too short";
                     tests/vamos/test_text.c

    U1-004   A language that is unknown, or whose pack is not installed, is
             spoken in English, with no error: the program cannot know which
             packs the user chose. The debug log says so.
             Source: plan, "missing language data falls back to English"
             Test:   tests/vamos/test_narrator.c, "unknown language:
                     English"; build/vamos/languages.ok, Polish without its
                     dictionary

    U1-005   The text ends at io_Length bytes or at a 0 byte, whichever
             comes first; io_Length -1 means up to the 0 byte, as NAR-012.
             io_Actual is io_Length, as at unit 0. A text of spaces only is
             answered at once, in silence.
             Source: our decision, 2026-12-18
             Test:   tests/vamos/test_narrator.c, "only spaces: silence";
                     tests/host/test_languages.c

    U1-006   The text is in the usual 8-bit character set of its language,
             unless the charset field says otherwise (U1-009): ISO-8859-1
             for English, Italian, French, German and Spanish, ISO-8859-2
             for Polish, ISO-8859-7 for Greek. Phonemes of espeak-ng between
             [[ ]] are spoken as phonemes of the language.
             Source: our decision, 2026-12-18
             Test:   tests/vamos/test_text.c, the samples of the packs

    U1-007   Language packs are LIBS:BackToSay/Languages/<code> with the
             dictionary LIBS:BackToSay/espeak-ng-data/<code>_dict. English
             is always installed.
             Source: our decision, 2026-12-18
             Test:   build/vamos/languages.ok

    U1-008   The text may change language with the in-text commands of
             TRN-018, starting from the language of the write.
             Source: our decision, 2026-12-18 (one format, Devitt's)
             Test:   tests/vamos/test_accents.c

    U1-009   The field charset of struct bts_narrator_rb, which
             OpenDevice() sets to 0 with NDF_BTSIORB when mn_Length covers
             it, says the set of the text: 0 that of its language (U1-006),
             1 UTF-8, 2 ISO-8859-1, 3 ISO-8859-2, 4 ISO-8859-7. Any other
             value is taken as 0, and the debug log says so. A text in any
             set is the same sound as in the set of its language.
             Source: our decision, 2026-12-19
             Test:   tests/vamos/test_accents.c, "unit 1 in UTF-8", "unit 1
                     in ISO-8859-1"

    U1-010   A write with no language is recognised as TRN-022 says, in the
             set of its charset field.
             Source: our decision, 2026-12-19
             Test:   tests/vamos/test_accents.c, "unit 1 with no language"

## 11. Timing on Amiberry or a real machine

The silent audio.device of the oracle cannot answer these. The program is
`tests/compat/narrator_timing.c`; `make timing` prepares its drawer. Asked in
Amiberry on 2026-12-17: 37.7 twice, with the same answers in the same order,
and 33.2 once. On an emulated 68030 the sound of 37.7 starts 8 to 29 ms after
the write of a word and 23 to 77 ms after that of a sentence.

Not known: with mouths, 33.2 never ended its first write and made no sound, so
it is not asked about events. 37.7 decides there.

Our device, asked by `make try` in Amiberry on 2026-12-17 (68030 with FPU, AHI
5.33, Paula 14 bit mono): the same answers and order as 37.7, normal sound,
and the original Say 37.4 speaks through it with both voices. The program that
measures runs at priority 0 and our worker at 10: on that 68030 the engine
uses about 83% of the processor, so the times noted while the voice is made
(sound on, events) are late, and only the end of the sound is exact. From it,
the sound started about 0.5 s after the write: the worker waited for two
chunks. Now it measures how fast it makes sound and starts when what is ready
covers the longest wait seen, with 100 ms at least; the measuring program runs
at priority 20. Asked again the same day, twice, with the same times: the
sound starts 250-280 ms after the write, with no holes heard, and about 130 ms
of it is espeak-ng preparing the sentence on that 68030. AbortIO of the write
that speaks was answered in 46 ms, above NAR-022: espeak-ng gave its sound in
blocks of at least 60 ms. Our fork now allows 20 ms, and AbortIO is answered
in 4-13 ms. Starting that soon left holes in the sound, heard as a little
dirt: the device now counts them (narrator_timing prints them), starts with
more margin after each, sends AHI no chunk under 100 ms in the middle of a
write, and keeps to two chunks until it has measured 1 s of sound. Last run:
one hole, in the write after an AbortIO, clean to the ear. Single words start
about 500 ms after the write: with AHI mixing in software, making sound costs
that 68030 almost 95% of real time, where the device goes back to two chunks.
