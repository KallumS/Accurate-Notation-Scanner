# 0019 - Hairpins begin and end on notes; marks belong to the staff above them

- **Date:** 2026-12-30
- **Status:** Accepted

## Context

Hairpins were missing from the MusicXML and from Compare. MuseScore and
LilyPond both draw one as two thin strokes that mirror each other: closed at a
point on one side, open on the other. Finding them is the easy part. A file must
also say which staff a hairpin is for and on which beats it begins and ends, and
the page says neither in so many words.

## Decision

1. **Found from the strokes**: two that share both their ends' places and open
   towards one side (`PageReader::readHairpins`).
2. **Begins** at the last note, in any staff of the system, not after its left
   end; or with the dynamic it follows, which pushes it to the right.
3. **Ends** where the first note after its right end begins, or with the bar.
   LilyPond draws it to the right edge of the note it ends on (or of its dots), and lets two that
   meet share a note, so pages in LilyPond's fonts are read that way.
4. **Its staff is the one above it** (`staffOfMark`), unless it stands much
   nearer the one below (0.4 of the distance). Where words are sung under a
   staff, its marks are over it, or just under the words. The *nearest* staff is wrong about one time in
   ten: engravers often put marks half way or further. The same rule now places
   dynamics.
5. **Over a line break** the drawn-open end of one half meets the other half on
   the next line. A half whose other half is not found is marked, and so is a
   hairpin over no notes, which is left out (0002). Of two over the same notes of
   one staff the first is kept and the bar marked.

## Consequences

- Measured with `tools/hairpins.py` against MuseScore's own files, songs and
  quartets, on scores kept back while the rules were made (55 scores, 2,319
  hairpins): 70.1% right in part, staff, kind, first and last beat; about one in
  ten not read. On the 51 scores the rules were tuned on, 76.3%.
- Placing marks by the staff above: dynamics right 76.9% -> 86.6% on the
  kept-back scores (6,366 dynamics).
- **A hairpin that begins or ends a note off is not marked.** The page does not
  show that it is doubtful; Compare does show the hairpin that was read.
- `ms_beach_prayer_of_a_tired_child` (20 hairpins) and `ly_carcassi_op60no24` (7
  of its 8) are read exactly; the expectations were read off the pages by eye.
- No note was read differently for it (58 Mozart movements, before and after).
- On those 61 scores (6 of them left out of the count) the overlap warning came up
  46 times in 17 scores, "could not be placed" 13 times in 5.
- `ms_hairpins` and `ly_hairpins` hold what the engravers were given.
- Playback does not follow hairpins.
- Scores whose source hides a hairpin are left out of the measure: it is in the
  truth and not on the page.
