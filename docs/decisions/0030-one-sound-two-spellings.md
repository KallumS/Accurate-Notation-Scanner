# 0030 - A tie may join two spellings of one sound

- **Date:** 2026-12-31
- **Status:** Accepted

## Context

A flat tied to G sharp is one sound written two ways, often where the key changes. The two notes stand a step
apart. The reader looked for ties between notes on one line only, before it knew any pitch, so it read these as slurs,
with no mark. There are few: 63 of the 110,752 ties in the four collections. Slurs join such notes too.

## Decision

1. **After the pitches are known**, a curve read as a slur between neighbouring notes that sound the same and
   stand a step apart is looked at again.
2. **How near its ends are to their notes decides.** Ties stand 0.4 or 0.75 spaces away, slurs 0.9 or more in
   MuseScore 3.6.2 and 1.05 or more in LilyPond. Both ends within 0.87: a tie. Otherwise it stays a slur.
3. **As high as a slur all the same, it is read as a tie and marked.** Two curves were, one of each kind.
4. **On a head two voices share**, both get the tie and 0028 says whose it is.
5. Playback holds one note, as it goes by sound. Compare draws one curve from the one note to the other. It also
   draws a lone whole note's tie on the side the stem would leave free, as engravers do; it always drew it above.

## Consequences

- Of the 63, 52 now have both ends right (it was 10). All unmarked wrong bars: 4,029 -> **3,980**
  (0.59% -> 0.58%). 19 pieces gained notes. One lost two, in a bar that is marked.
- `ms_two_spellings` must read exactly, sound as 17 notes, and be redrawn curve by curve.
- LilyPond does not draw such ties, so only its slurs could be tried: all stay slurs. MuseScore 4 was not tried.
- Not touched: the other 11. Among them are curves that start at a stem's tip, and ties next to a slur on the same two notes.
