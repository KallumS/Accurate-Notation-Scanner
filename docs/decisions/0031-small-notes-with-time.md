# 0031 - Small notes that are not grace notes

- **Date:** 2026-12-31
- **Status:** Accepted

## Context

The unmarked wrong bars that remained were sorted by what differs. One cause behind "a note is missing" stood out: every
small note was read as a grace note, which takes no time. Many are notes of another verse, a cue or a cadenza, and
last as long as they look. Of 26,386 small notes, 775 in 396 bars did; 151 of those bars had no mark.

Two other causes were found on the way. A new key or time printed between the end of one repeat and the start of
the next was counted as a bar, which shifted a whole quartet by one. And a clef with its 8 in brackets was read an
octave lower; two songs had every sung note wrong.

## Decision

1. **A small half note, or a dotted one, has its time.** No grace note is written so.
2. **So have all small notes of a staff's bar when the bar adds up only with them**, or they fill it by themselves. Not
   when one has a stroke through it, or stands just before a full-size note, where grace notes stand.
3. **So has a small quarter or eighth that shares its beat** with a note whose stem goes the other way, or with a rest,
   and the others of its stem. Shorter ones may end a trill: they stay grace notes.
4. **A small quarter or eighth left over, without a stroke, that leads to no note, is marked.**
5. **MuseScore's stroke through a grace note is a line, not a sign.** It is now read, saved and drawn in Compare.
6. **Signatures alone between `:|` and `|:` belong to the bar after them.** Compare draws the repeat after them.
7. **A clef's 8 in brackets means an octave lower if one likes.** The notes are read as written, and the clef is marked once.

## Consequences

- All unmarked wrong bars: 3,980 -> **3,631** (0.58% -> 0.53%). Notes right 98.47% -> 98.49%. 49 pieces gained notes,
  13 lost a few.
- The price of rule 4: four fewer scores pass every check, and Mozart's needless marks go from 7.88% to 8.34%.
- `ms_small_notes` must read exactly (the reader before had one note of its 40 in place); `ms_small_unsure` must be marked.
- Not solved: small sixteenths that have their time beside a full bar, and small notes beside a rest that is not level with them.
- LilyPond and MuseScore 4 have not been tried on small notes with time.
