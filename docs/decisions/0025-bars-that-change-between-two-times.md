# 0025 - Bars that change between two time signatures take the one their voices fill

- **Date:** 2026-12-30
- **Status:** Accepted

## Context

Some music prints two time signatures side by side at the start (6/8 9/8) and then changes between
them from bar to bar with nothing printed. The reader used the second for every bar, so all the
others were marked, and rests in them had the wrong length.

## Decision

1. **Only where every staff prints both.** Where one part prints one of them, the parts count
   differently (0023).
2. **Not where both count the same beats** (12/8 C, 6/8 2/4): that is one bar length written two ways.
3. **A bar has the length a voice of it fills** (`lengthFilled`): the longer if a voice lasts that
   long, the shorter if a voice does and none lasts longer. A lone rest says nothing.
4. **A bar that does not tell keeps the length of the bar before, and is marked** (0002).
5. **The changes are saved but not shown**: MusicXML's `print-object="no"`, as MuseScore writes them.
   Compare draws the two signatures once, where they are printed.

## Consequences

- It is rare: 2 of about 1,600 pieces in the four collections. Cornelius, *Die Hirten*: 26 marked bars -> 7,
  64 staves' bars marked needlessly -> 8, and every bar still wrong is marked. Berg, Op. 3: nine
  bars of 3/8 with dashed barlines are nine bars again, as in the original, not three; that piece cannot be
  compared as a whole. No other piece changed.
- Two songs with 12/8 C in every staff (*For Ever Mine*, *Le Balcon*) are still read badly, 41% and 69% of notes
  right, mostly marked: bars in dotted notes are not fitted into C.
- MusicXML has no way to say "6/8 and 9/8 by turns", so another program shows only the first bar's signature.
- `ms_alternating` must read exactly, with only its all-rest bar marked.
