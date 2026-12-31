# 0027 - A voice may begin or stop inside a bar; the reading with the fewest breaks is used

- **Date:** 2026-12-31
- **Status:** Accepted

## Context

0017 finds when every note of a part begins, but only if each voice runs from barline to barline. In
dense piano music a third voice often comes in for a beat or two with no rests printed. Those bars fell
back to the old way, which knows two voices, so a third was squeezed in and the bar overflowed: 72% of
staves with three voices were wrong, and 93% of those with four.

## Decision

1. **`settleBroken` searches the same columns, and counts breaks**: a voice that stops early, or begins
   with none before it. The reading with the fewest breaks is used, and only when it is the only one.
2. **Beats that other, settled parts give** for the notes above or below fix those columns.
3. **More than one break is marked.** With none or one, 95-98% of bars were right; with two 88%, with
   more 55-79%.
4. **What the page can mean is tried, never made up**: heads moved aside, or standing close, may share a beat;
   a dot by a head of two voices may be the one's, the other's or both's.
5. **Triplets with no 3** are tried when nothing else fits, or only a reading with several breaks. They
   are noted. If their notes are unequal and nothing plain sounds with them, the bar is marked.
6. **A bar in which every voice stops at one moment is not settled**: it is an upbeat, or the time
   signature was misread (a Mozart sonata, whose bars were stretched to fit).
7. **On the page itself:** two voices' stems on one line are parted by where each starts; a chord drawn across both staves
   takes one flag or beam, and is one note of a triplet; two half notes joined by a beam of their own are a tremolo.

## Consequences

- Notes right, all four collections: 96.75% -> **98.45%**. Staves wrong with three voices 72% -> **26%**,
  with four 93% -> **46%**, with two 18% -> **9%**.
- Wrong bars with no mark: 4,530 -> 4,314 (0.66% -> 0.63%). The Mozart sonatas went the other way, 0.50% -> 0.65%:
  bars whose timing was wrong, and marked for it, now have the right timing and show another mistake.
- *For Ever Mine* exact; *Le Balcon* 84% -> 90%.
- 14 pieces of 1,609 lost a few notes, 11 at most; 1,021 gained. In a Joplin rag a rest misread as belonging to
  the bar now upsets the timing of that bar; it is marked.
- `ms_dense_piano` must read exactly, with only bar 6 marked.
- Still wrong: chords pushed far aside by accidentals, a clef change before a note that crosses hands,
  a quarter in an unprinted triplet. (Ties on heads that two voices share: since then, 0028.)
