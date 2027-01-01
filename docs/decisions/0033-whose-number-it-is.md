# 0033 - Numbers of triplets and their like, and the time in the engraver's file

- **Date:** 2027-01-01
- **Status:** Accepted

## Context

After 0032, 370 bars had their notes on wrong beats and no mark. They had been called crowded piano bars. Sorted by
cause, they were mostly something else: nearly half were string quartets, a dozen pieces held most of them, and the cause
was often a printed 2, 3, 5, 6 ... that had been matched to no notes, or a fault in MuseScore's own file.

## Decision

**In the reader**

1. **A number that finds no notes by its bracket or the nearest beam is looked for again.** It belongs to the beam of its
   part with exactly as many equal notes and the number over their middle; or, with no such beam, to as many equal notes
   or rests in a row, on its staff or on both staves of the part (a 6 over two beams of three).
2. **Notes a number cannot be for are not given it**: a 3 standing near four sixteenths is the other hand's.
3. **Where a number could mean all the notes of a beam or only some in their middle, it means all.**
4. **Where one voice fills its bar as written, such a looked-for number is not its.**
5. **One head and one dot for two voices:** if only the dot's owner is open, the answer is taken in which no note begins
   off every beat the printed values can reach.
6. **Equal notes under one beam read partly as triplets and partly not, with no number, are marked**, not just noted. So are two
   notes on one staff, stems the same way, that stand apart but were read as beginning together.
7. A group on two staves begins and ends in each voice when saved, and its number is shown once.

**In the count** (`tools/truth.py`, as in 0024: from the score file only, never from what was read)

8. **A length rounded to the file's units is made exact**, from the note's own value, dots and tuplet.
9. **A voice begins where the score begins it.** Where a staff counts in a time of its own, the export starts the next voices late.

## Alternatives

- Marking a 5, 6, 7 ... that no notes were found for: it marked 589 more bars, of which 10 were wrong. Most were bar numbers. Dropped.

## Consequences

- Unmarked bars with notes on wrong beats: 370, of which 84 were faults of the file, -> 286 -> **233**. In 158 of the 233 the
  file hides a group's number on that staff, so the page prints plain notes. Marked or not, 5,071 -> 4,299.
- Old and new reader with the mended count: notes right 98.53% -> **98.67%**; unmarked wrong bars 3,435 -> **3,379**;
  scores that passed every check 242 -> **253**, exact among them 206 -> **215**. 176 pieces better, 3 worse, by 2 or 3 notes.
- The mended count alone: 98.49% -> 98.53%, and 3,492 -> 3,435 unmarked. 1,515 lengths made exact and 109 voices begun
  elsewhere, in 42 of 1,617 pieces; every other voice already began where its score begins it.
- Hairpins 72.1% -> 73.0% right, dynamics 86.7% -> 86.9%: their beats come from the notes.
- `ms_group_numbers` must read exactly; the reader before had four of its five bars wrong, one of them without a mark.
- Not solved: groups whose number the file hides (the page shows plain notes), a time signature the file plays differently
  from what it prints, two notes drawn as a tremolo over odd values, cadenzas in one part while the others wait.
- **Playback:** where parts count in different times at once (2/4 against 6/8), each part is played at its written length, so
  they drift apart inside the bar. Seen in the code while sorting; not changed, and not heard.
