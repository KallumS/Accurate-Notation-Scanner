# 0026 - Where 12/8 and C stand together, each beat is dotted or plain by what fits

- **Date:** 2026-12-31
- **Status:** Accepted

## Context

Some songs print 12/8 and C together in every staff. A bar has four beats, and each beat of each voice
is written either plain (two eighths) or dotted (three), with no 3 printed. A dotted half can be three
beats or two. Read as plain C, most bars overflowed: 41% and 69% of the notes of two songs were right.

## Decision

1. **The bar is in the plain signature** (C), and a dotted beat's notes are triplets whose number is
   not shown (`Tuplet::shown`; MusicXML's `show-number="none"`). Compare draws both signatures and no 3.
   The two may also be printed over each other.
2. **`dottedBeats` tries both kinds for every note**, on 0017's columns: each column begins where
   something ends, as many notes begin as end in each part, all end with the bar. Dotted notes begin on a
   beat or follow another; one beam is of one kind. All staves together first, then a part by itself.
3. **Only a single answer is used.** Of several, the one whose voices change staff least; if two are
   left, none.
4. **A voice may begin or stop on a beat without a printed rest**, as few times as possible, up to
   four. That is weaker evidence, so the bar is marked, except on a staff whose one voice fills it.
5. **A bar that is not settled is marked**, but for an upbeat.
6. One head shared by two voices, with one dot: if nothing fits, the dot is tried on the other voice.

## Consequences

- *For Ever Mine*: 453 of 1,111 notes right -> all 1,111, with one note too many. 21 right bars (of one
  staff) are marked needlessly, 3 before.
- *Le Balcon*: 69% -> 84%; wrong bars 128 -> 88. One more is unmarked (a tie; its bar used to be marked for its timing).
  What is left is mostly piano writing in three or four voices, much of it before the 12/8 begins.
- No other piece in the four collections changed.
- Where only one part prints both signatures, 0023 still decides for that part.
- `ms_dotted_or_plain` must read exactly, with nothing marked.
