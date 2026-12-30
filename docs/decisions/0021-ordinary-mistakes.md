# 0021 - What two voices, a curve or a small note say is read from where they stand

- **Date:** 2026-12-30
- **Status:** Accepted

## Context

With the broken scores mended (0020), 3% of the bars of ordinary songs were still wrong
with no mark. The songs were cut in two: 607 were studied, and 634 were left alone until
the rules were finished, to see whether these hold for songs nobody looked at. 20,000
curves between two equal notes were compared with the engraver's own file.

## Decision

1. **A curve is a tie or a slur by where its ends stand** (as before), and now: a tie from
   a dotted note begins past the dot; one end over the middle of its head is enough for a
   slur; a tilted curve with one end placed as a tie's is unsure, not a slur.
2. **A head that two voices share is tied in one of them**: the one that lasts until the
   note at the other end. One grace note alone can be tied to its note; from a group of
   grace notes the curve is a slur.
3. **A tie read at one end only contradicts itself, and is marked.** The other end is the
   nearest same note, also after a gap (notes held one by one into a chord). Repeats and
   endings are left out: there the other end is elsewhere.
4. **Small heads over or under ordinary ones are another line** (another verse), and take
   time, when a third of the bar's small heads stand so. Those far off the staff are signs
   in the words.
5. **A voice whose first notes line up with nothing begins mid-bar**: its beat is counted
   back from its first note that does line up. When one voice would run over the bar and,
   by the stems, one voice fills it and the other takes less, there are two.
6. **What stands further right sounds later.** Where the beats read say otherwise the bar is
   marked, on the staff that is least sure of its beats.
7. **A whole note has no stem**, so one beside a stem belongs to another voice.
8. **A tuplet's bracket over two voices is the one's on its side** when the other, as
   written, takes exactly the time those notes are squeezed into.
9. **An accidental goes with the head it stands in front of**, even when it is nearer the
   next staff (high and low notes on ledger lines).
10. **A part whose staff is hidden changes time with the others.**

## Consequences

- Wrong bars with no mark, all four collections run whole: 10,694 -> 8,105 (1.57% -> 1.19%);
  songs 3.44% -> 2.64%, quartets 0.56% -> 0.40%, Mozart 0.94% -> 0.68%, Beethoven 0.39% ->
  0.30%. Notes right 96.27% -> 96.46%. 828 pieces better, 74 worse, none by more than 40 notes.
- **The half left alone gained as much as the half studied**: unmarked 2.99% -> 2.25% there,
  2.93% -> 2.02% in the other. After that test the full run showed 5 rules reaching too far
  (an analyst's sign taken for a note, groups of grace notes, a bracket over both voices,
  triplets without their 3); narrowed, the two halves stand at 2.28% and 2.08%.
- The price: right bars marked needlessly in songs, 5.64% -> 6.16%. Elsewhere no change
  of note.
- What is left in ordinary songs is a long tail. Many of these bars are read as printed, and
  the original file says something the page does not: a rest it gives to the other staff of
  the piano, an ornament written out in notes, two notes that share one printed head, an
  accidental it does not carry over between the staves. The count was not changed to
  excuse them.
- The marks of rules 3 and 6 also fall on some bars that are right.
- `ms_ties_voices` and `ms_hidden_time` (made by `tools/layoutscore.py`) hold the rules; both
  read wrongly before.
