# How accurate it is

## Now (2027-01-01)

The four large collections, run whole and counted strictly: a wrong bar counts
as marked only if the mark is on that bar of that part. "Before" is the reader
of commit 636a15b, run on the same PDFs (MuseScore 3.6.2) with the same count.

| Collection | Pieces read | Notes right (recall) | Precision | Wrong bars with no mark | Right bars marked needlessly |
| --- | ---: | ---: | ---: | ---: | ---: |
| OpenScore Lieder | 1,352 | 89.68% → **98.20%** | 98.36% | 5.68% → **0.76%** | 5.50% |
| OpenScore String Quartets | 132 | 91.92% → **99.41%** | 99.41% | 9.38% → **0.07%** | 2.28% |
| Mozart piano sonatas | 58 | 96.56% → **99.26%** | 99.24% | 1.53% → **0.26%** | 7.16% |
| Beethoven quartets | 70 | 97.34% → **99.94%** | 99.93% | 3.73% → **0.08%** | 2.03% |
| **All four** (3.46 million notes) | 1,612 | 91.55% → **98.92%** | | 7.34% → **0.32%** | |

- **The count was mended (0024), so these figures replace earlier ones and are not to be set
  beside them.** Until then this page gave 96.55% and 1.03%. The same reader, counted properly, had
  96.71% and 0.72%: that much of the difference is the count. The rest, 4,885 → 4,530 unmarked bars,
  is the reader's work on rests (0023), but for a few bars from 0025 and 0026.
- **The latest step is beats, and ties cut by a line's end (0039).** Of 234 bars with notes on the wrong beat and no mark, 100 were a fault
  of the count: the score counts 6/8 where it prints 2/4, and its notes were given the lengths nobody sees. Counted properly, 134 → 125. All unmarked
  wrong bars, 2,359 → 2,208 by the count alone, then → 2,179 by the reader; all wrong bars, 8,764 → 8,378 → 8,155. "Before" in the table is
  still from the count without this.
- **Before it, ties moved far from their notes (0038).** Of 405 bars wrong only in a tie and not marked, 61 were a fault of the
  file: ties it gives to a voice that has already ended, and ties it has but the score hides. Counted properly, 344 → 309. All unmarked wrong bars,
  2,458 → 2,399 by the count alone, then → 2,359 by the reader; all wrong bars, 8,943 → 8,807 → 8,764. "Before" in the table is
  still from the count without this.
- **Before that, missing notes (0037).** Of 565 bars with a note missing and no mark, 348 were a fault of the count, not of the
  reader: notes the file itself says are not printed, such as a turn written out for playing. Counted properly, 217 → 109. All unmarked wrong
  bars, 2,845 → 2,591 by the count alone, then → 2,458 by the reader; all wrong bars, 9,068 → 8,943 by the reader. "Before" in the table is
  still from the count without this.
- **Before that, sharps and flats (0036).** Of 617 bars with a wrong one and no mark, 335 were a fault of the count, not of the
  reader: in five pieces the MusicXML had lost sharps and flats that its score file has. Counted properly, 282 → 139. All unmarked wrong bars,
  3,129 → 2,978 by the count alone, then → 2,845 by the reader; all wrong bars, 9,701 → 9,433 by the reader.
  "Before" in the table is still from the count without this.
- **Before that, wrong notes (0035):** octave lines given to the wrong staff, clefs beside notes, notes moved by hand.
  Bars with a wrong note and no mark, 223 → 64; on the same 1,609 pieces, all unmarked wrong bars, 3,301 → 3,120, and all
  wrong bars, 10,174 → 9,822. Three songs whose MusicXML could not be opened now can, and are counted: 1,612 pieces.
- **Before that, rests (0034):** bars wrong only in rests and not marked, 284 → 213; all unmarked wrong bars, 3,379 → 3,301.
  Of the 213, 116 are rests the file counts to one staff of the piano and prints on the other.
- **Before that, the numbers of triplets and their like (0033):** notes right 98.53% → 98.67%; all wrong bars,
  marked or not, 11,191 → 10,375; unmarked ones, 3,435 → 3,379. The count was mended first, which alone moved 98.49% to 98.53%
  and 3,492 to 3,435. "Before" in the table is still from the count without this.
- **Before that, ties in chords, past other voices, at grace notes and far from their notes (0032):** bars wrong only in a tie and not marked, 543 → 395;
  all unmarked wrong bars, 3,631 → 3,492.
- **Before that, small notes that are not grace notes, and two smaller faults (0031):** all unmarked wrong bars, 3,980 → 3,631.
- **Before that, ties between two spellings of a sound, A flat to G sharp (0030):** all unmarked wrong bars, 4,029 → 3,980.
- **Before that, ties cut by the end of a line, and curves moved by hand (0029):** bars wrong only in a tie
  and not marked, 759 → 600; all unmarked wrong bars, 4,194 → 4,029.
- **Before that, ties on a note that two voices share (0028):** bars wrong only there and not marked, 191 → 79;
  all unmarked wrong bars, 4,314 → 4,194.
- **Before that, piano music in three and four voices (0027):** 96.75% → 98.45%. Staves with three voices:
  72% → 26% of their bars wrong; four voices: 93% → 46%. Much of what is left there is marked.
- **"Passed every check" is not proof:** 262 scores did, and 230 of them were exact.
- **The worst songs** (0020). In 71 of the 1,349 a part or some bars were counted
  differently from the original. In those 71, notes right went from 72.8% to 94.8%, and unmarked
  wrong bars from 5,120 to 874: still 39% of all the songs' unmarked wrong bars.
- **What to expect from a song not seen before** (measured before 0027): 634 songs were kept aside while the rules for
  ordinary mistakes, ties and rests were made (0021-0023). They read 94.2% of notes right, with
  0.94% of bars wrong and unmarked (93.7% and 1.79% before those rules). One fault of the new rules
  was found by looking at these songs, so they are no longer quite unseen; without its repair the
  figure was 0.97%.
- **Not every difference is a misreading.** Some songs' files write an ornament out in notes.
  Where the count does not know of it, such a bar is counted as wrong all the same.
  Counted once (before 0032 and 0033), from the original files alone: of 2,951 unmarked wrong bars, **799 ask for something the
  page does not print**, a note the file says is hidden (403) or a sharp, flat or natural that is not there (396).
  The 2,951 leave out 39 pieces whose bars do not line up one to one; they stay in the table above as wrong.
- 3 songs and 5 quartets could not be compared and are not in the figures. The
  version before could not be compared on 4 and 9, so its totals differ a little.
- **Hairpins** (0019), on 57 scores kept back while the rules were made: 73.0% of
  2,359 right in part, staff, kind, first and last beat; 10% not read.
  **Dynamics** there: 86.9% of 6,416 right in part, staff and beat.
- The LilyPond and small-set figures that follow are from the count before it was mended.
- **LilyPond**, 93 short pieces of music21's corpus and random scores: 95.08% →
  95.59%, none worse. One more (Weber's *Concertino*) is left out: musicxml2ly
  makes 23,000 bars of it. Mutopia has not been run again.
- **The same kind of pieces from MuseScore:** 98.37% → 99.04% (before 0027, which changed ten: seven better, three a little worse).
- MuseScore 4, Dorico, Sibelius and Finale PDFs are still not measured.

Everything below is from November, with the older, more generous count of marks.

## November 2026

Measured on 2026-11-09 by engraving large collections of real music into
PDFs, reading the PDFs back with the app, and comparing every note with what
the engraver was given. Nothing here was hand-picked: each collection was
run whole.

## How the truth is known

Each piece starts as a notation file. MuseScore 3 engraves it into a PDF
and, from the same layout, exports the MusicXML of exactly what it printed.
That MusicXML is the truth. The app reads only the PDF; then
`tools/compare.py` compares, bar by bar, every note's onset, spelled pitch
(F♯ is not G♭), length and tie, and every rest.

A note counts as right only if all of those match. Voices and beaming are
not compared (they are layout choices, not music).

**These figures are recall**: how much of what was printed was read. Notes the
reader added that were not printed do not lower the percentage (they do make
their bar count as wrong).

`tools/bigcorpus.py` runs a whole collection; `tools/flagcheck.py` counts the
bars that were wrong **and not marked** - the errors a user would not be
told about, which matter most (decision 0002).

## Results

| Collection | Pieces read | Notes | Notes exactly right | Bars exactly right |
| --- | ---: | ---: | ---: | ---: |
| OpenScore **Lieder** (songs: voice and piano, 1820-1930) | 1,332 | 1,469,361 | **88.9%** | 84.1% |
| OpenScore **String Quartets** | 119 movements | 1,369,369 | **96.4%** | 94.7% |
| DCML **Mozart piano sonatas** | 58 movements | 121,607 | **96.4%** | 94.0% |
| DCML **Beethoven string quartets** | 70 movements | 277,897 | **99.4%** | 98.7% |
| music21: all 410 **Bach chorales** | 410 | 115,942 | **99.6%** | 99.7% |
| music21: **Palestrina** masses and motets | 150 | 88,963 | **99.98%** | 99.9% |
| music21: **Monteverdi** madrigals | 49 | 50,852 | **99.9%** | 99.8% |
| music21: **Trecento** (14th-century Italian) | 102 | 85,226 | **96.1%** | 98.6% |
| music21: folk tunes (Ryan's Mammoth Collection) | 150 | 17,187 | **99.8%** | 99.5% |
| music21: other (quartets, Lieder, piano, concerto) | 66 | 189,249 | **97.8%** | 98.5% |
| **All** | **2,506** | **3,785,653** | **94.0%** | |

Per piece in the Lieder: the median song is 95.4% right, 298 songs are 99%
or better, 116 are exact.

### What it marks, and what it does not

**Read these as the best case.** They were counted generously: a wrong bar
passed as marked if there was a mark on it, on the bar before or after, or on
the same bars of any other instrument. So "marked" is too high and "not
marked" too low, by an amount not known until the collections are run again.
Since 2026-12-29 the scripts count only a mark on the same bar of the same
part (`tools/marks.py`), and report the silent error rate first, then false
warnings, recall, precision and F1.

| Collection | Bars wrong | of which marked for you to check | not marked |
| --- | ---: | ---: | ---: |
| Lieder | 22,849 | 79% | 4,820 (2.0% of all bars) |
| String Quartets | 7,192 | 57% | 3,092 (1.0% of all bars) |
| Mozart sonatas | 843 | 81% | 160 (1.0%) |
| Beethoven quartets | 612 | 43% | 346 (0.5%) |
| music21 corpus | 1,374 | 47% | 732 (0.4%) |

The unmarked errors, sampled (1,046 bars from 200 songs):

| Kind | Share | What it means |
| --- | ---: | --- |
| A tie missing or extra | 41% | Every pitch and rhythm right; one note tied (or not) to the next. A slur between two equal notes is drawn exactly like a tie. |
| Notes extra | 22% | Mostly cross-staff writing in piano parts (a run passing from one staff to the other) read into the wrong part. |
| Notes missing | 12% | Notes the reader could not place (unusual stems, cue-size passages). |
| Wrong pitch | 7% | Almost all a knock-on of a tie: a tie carries an accidental over the barline. Since 2026-11-09 such bars are marked whenever the tie is the only reason for the accidental. |
| Other | 18% | Rests, onsets of a second voice starting mid-bar, lengths. |

### Files that passed every check

In the music21 corpus, 773 pieces were reported clean and 742 of them (96%)
matched exactly.

Of the Lieder, 145 songs were reported clean; 94 matched exactly. The 51
others differed in 1,124 of their 44,082 notes (2.5%): mostly ties, and
rests in parts hidden for a system. In the Beethoven quartets the tie rule
above cut the "clean but different" movements from 17 to 2.

## What made the difference

Fixes found by these runs, each measured before and after:

| Fix | Effect |
| --- | --- |
| Bravura's optional glyphs (MuseScore's "oversized" noteheads) | Lieder sample 46% → 89%: noteheads in a third of the songs were not recognised |
| Staves hidden when empty: parts matched by name, abbreviation, staves and clefs | songs whose first system is piano alone stopped losing the singer |
| Triplets whose "3" was left off, read only when the bar adds up no other way | Lieder sample 89% → 92% |
| Time signature shared across parts | a part first shown later no longer defaults to 4/4 |
| Ties that carry an accidental are marked | wrong pitches no longer pass silently |

## LilyPond's own scores: the Mutopia Project

All 1,930 `.ly` files in the Mutopia Project archive were engraved with
LilyPond 2.24 (old files brought up to date with `convert-ly`); 1,584 gave
one PDF and one MIDI file. LilyPond's MIDI is the truth: every note's pitch
and start. It is a looser truth than MuseScore's MusicXML:

- **Lengths do not compare.** The MIDI plays staccato notes short and
  articulates others, so "right pitch, in sequence" is the fair measure.
- **Repeats.** Many files ask the MIDI to play the repeats; the read score
  is then played the same way, by the app's own MIDI export (0010).
- **Not the page.** 97 files make their MIDI from a separate, transposed
  copy of the music (Bach organ works doubled in octaves for a "registration",
  transposing instruments at concert pitch). They are left out. Chord
  symbols, which LilyPond's MIDI also plays, are silenced before engraving.
- Old sources brought up to date by `convert-ly` do not always engrave as
  their author meant (a symphony printed with its barlines missing); those
  pages are read as printed.

| | |
| --- | ---: |
| Pieces read (of 1,487) | 1,473 (1 refused, 13 could not be compared) |
| Notes | 1,352,906 |
| **Notes with the right pitch, in sequence** | **76.7%** |
| Median piece | 97.5% |
| Pieces 99% or better | 581 |
| Pieces under 3,000 notes (1,394) | 86.0% |
| Pieces of 3,000 notes or more (79: symphonies, concertos, opera) | 57.2% |
| Pieces that passed every check (392) | 96.3% |

| Composer | Pieces | Notes | Right pitch, in sequence |
| --- | ---: | ---: | ---: |
| Beethoven | 66 | 260,970 | 51.4% |
| Bach | 299 | 221,015 | 91.4% |
| Schubert | 47 | 122,900 | 60.2% |
| Verdi | 20 | 56,000 | 84.2% |
| Mozart | 36 | 51,623 | 76.7% |
| Chopin | 34 | 40,977 | 78.8% |
| Handel | 47 | 36,076 | 98.4% |
| Traditional (folk dances, tunes) | 120 | 32,778 | 91.9% |
| Joplin | 13 | 27,199 | 98.4% |
| Sor (guitar) | 69 | 26,647 | 81.0% |

What the Mutopia run changed in the reader:

| Fix | Effect |
| --- | --- |
| Pages drawn sideways (LilyPond's landscape paper) are turned upright | 90 of the first 91 refusals were this; refusals 99 → 1 |
| First and second endings (voltas) are read and played (0010) | a Swedish dance 41.9% → 100% |
| LilyPond's digits in fonts with no Unicode table read by glyph name | volta numbers, fingerings |
| A whole note joins the voice it sounds with | organ chorales' long notes no longer overflow the lower voice |
| Two-note tremolos (MuseScore) | the 115 Lieder with tremolos 86.8% → 89.4% |

Large scores look worse than they are. The comparison lines up the whole
score at once and may shift the whole piece by one interval; LilyPond's
MIDI plays a clarinet in B♭ or a horn in F at the pitch it sounds, the page
shows the pitch it is written at, so one transposing part spoils every
chord it plays in. Compared part by part (each MIDI track against the read
part it matches, allowing that part's own transposition), the 79 scores of
3,000 notes or more are **78.0%** right, not 57.2% (with transposing
instruments 39.7% → 72.0% per piece; without, 73.9% → 86.7%). In the Mozart
Requiem's *Dies irae* every part matches the MIDI note for note; the
whole-score figure was 4.3%.

A string quartet set in a smaller music font throughout (LilyPond's
`fontSize = #-2`) was read as all grace notes (2.4%); small now means small
next to the staff's ordinary notes, not next to the staff (73.4%; seven
Mutopia pieces had this).

What remains in large scores: parts mixed up where empty staves are hidden
(a trumpet's notes landing in the tenor), divided parts, cue notes. Tremolos in LilyPond's drawing
(slashes across a stem) and D.C./D.S. jumps are not read yet.

## Not yet tested

- **MuseScore 4, Dorico, Sibelius, Finale PDFs.** Only MuseScore 3 and
  LilyPond engravings were available. Dorico, Finale 27+ and Sibelius with
  Bravura/Petaluma use the same SMuFL symbols, so the reading is the same;
  their layouts differ in ways not yet measured.
- 110 Lieder, 59 quartet files: MuseScore 3.2 could not open them (saved
  by a newer MuseScore). They are not counted above.
