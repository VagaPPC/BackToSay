# BackToSay compatibility contract

Status: skeleton. Rules are added with the compat-rule skill. No value in
this file is final until it has a source; values marked *to verify* come
from memory and must be checked against the NDK headers, the RKM and the
original's behaviour.

## How to read a rule

    NAR-012  <one testable behaviour>
             Source: header | RKM | oracle (local) | program <name>
             Test:   tests/compat/<file> [local]

If documentation and the original's real behaviour disagree, the real
behaviour wins and the rule says so.

## 1. Principle and intended differences

- Compatible in syntax: structures, accepted values, error codes, commands,
  reply timing, phoneme alphabet, Say and SPEAK: options.
- Not compatible in sound: the voice is espeak-ng's.
- Intended differences:
  - parameters with no espeak-ng equivalent (e.g. centralize, articulate,
    formant adjustments) are accepted, validated as the original does, and
    have no effect;
  - factory defaults trick: a request carrying exactly the factory rate,
    pitch and sex uses the voice chosen in the preferences for the current
    language (can be disabled);
  - robotic mode → the Robot effect; sex → the male or female voice of the
    same language;
  - missing language data → English.

## 2. narrator.device: opening, units 0 and 1

- Unit 0: classic, narrator phonemes in, as the original.
- Unit 1: new, text plus language. An old narrator.device refuses unit 1,
  so programs can detect BackToSay by opening it.
- Version 45 or higher.

## 3. Commands and when they reply

CMD_WRITE, CMD_READ, CMD_FLUSH, CMD_RESET, CMD_STOP, CMD_START, AbortIO,
unknown commands. For each: when the request is replied (CMD_WRITE replies
when speech has finished), io_Actual, io_Error. *To verify with the oracle.*

## 4. Request structure

Every field of the narrator request, including the v37 extended fields;
accepted ranges; factory defaults; order of the checks when several fields
are invalid. Values remembered (*to verify*): rate 40-400 wpm (default 150),
pitch 65-320 Hz (default 110).

## 5. Error codes

Complete list and when each occurs. *To verify against devices/narrator.h.*

## 6. Phoneme alphabet

All narrator phoneme symbols, stress digits, punctuation, invalid symbol
handling; mapping to espeak-ng English phonemes. Phonemes are always English.

## 7. Mouth shapes and sync

CMD_READ: width, height, word and syllable sync. Used by programs such as
SayToy to highlight words.

## 8. translator.library

Translate() including the result when the output buffer is too small
(*to verify*: negative value giving how far the input was translated).
Devitt v42/v43 functions and their slots (*to verify on his sources*),
in-text language syntax. New functions after the last existing slot.

## 9. Say and SPEAK: option grammar

Say: original dash options (-m -f -r -n -s -p -x; others *to verify* on the
Workbench disks and SayV43), new keywords LANG= VOICE= CHARSET=; no text and
a pipe → read the pipe; no text and no pipe → usage.
SPEAK: opt/ options including o0/o1, a0/a1, d0/d1, new l<code> (opt/lit).

## 10. Unit 1 and new functions

Our own contract for new programs: text, language, voice, effect, in-text
commands (one format based on Devitt's), SSML in expert mode, phonemes of
any language between [[ ]].
