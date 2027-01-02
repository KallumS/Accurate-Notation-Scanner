# 30 December 2026: rests, and the count itself

Asked for: sort the 1,400 song bars wrong only in their rests, fix or mark the real misreadings;
then stop the comparison losing its place, and give the figures again. Rules and figures are in
decisions 0023 and 0024.

- The 641 bars in the songs studied were sorted by cause. 414 were proven faults of the comparison
  file: the composer's own score puts the rest on the staff where it is printed and read. Another
  128 were one song, read wrongly, where the singer counts in C and the piano in 12/8.
- The reader now settles whose a hanging rest is by which voice needs it, and gives a rest that
  fills its bar the bar's real length.
- The count was mended next: bars lined up for all parts at once, whole-bar rests as written,
  MuseScore's rests put right from the score. Then four versions were counted again.
- Looking at what got worse, not only at the total, found four faults of my own: a singer left in
  2/4 while the piano changed to 6/8; a song whose bars alternate between 6/8 and 9/8 read as one of
  them (-64 notes, now +1); six pieces whose export lacks bars, corrected against the wrong bar; and
  two half-read bars passing as one bar cut in two.
- Two made scores joined the tests. One of them showed that Compare drew a part in the treble clef
  when its bass clef came while it was not printed. The saved file was right; the drawing is now too.
- 96 tests pass, three of them new, and 12 for the comparison. Hairpins and dynamics are as they were.
- The song kept in the small sets that got worse by one rest (*Aloha Oe*) reads as printed: its last
  bar has three beats on the page and four in the file, by rests that are not printed.

![Before and after](../rests-before-after.png)

Still open: ties where two voices share a head; notes missing or added where voices cross staves.

## Afterwards: songs that alternate between two time signatures (0025)

- A search of all the PDFs found nine with two signatures side by side. Only two change between them; the
  others give equal lengths, or count the same beats two ways (12/8 C), or belong to one part.
- *Die Hirten*: 26 marked bars -> 7. The Berg quartet's nine short bars are found again.
- All collections were counted again: one comparable piece changed, for the better. 99 tests pass, three
  of them new.

## 2026-12-31: 12/8 and C together (0026)

- Each beat is dotted or plain; the staves together say which. *For Ever Mine* 41% -> 100% of notes,
  *Le Balcon* 69% -> 84%.
- On the way: with parts mixed together two answers often fitted (a voice "continued" in another part), so
  ends and beginnings are matched part by part. Letting voices stop without a rest settled more bars but
  left two wrong ones unmarked, so those answers are now marked.
- All collections were counted again: only these two songs changed. 102 tests pass, three of them new.

## 2026-12-31: piano in three and four voices (0027)

- The cause was one thing: a third voice that comes and goes without rests was not allowed for.
- Two sets of 150 pieces were used, the second kept back. It showed at once that a sonata with a misread time
  signature had 138 good bars stretched, and that whole-bar rests in long bars were cut to four beats.
- Marking every triplet nothing confirms caught 6 wrong bars and marked 661 right ones; only unequal ones are marked now.
- The full count found a crash the sets had not: a staff with a grace note and nothing else. The made score has such a bar.
- 14 "new" unmarked bars in a Schubert song are read as printed: the page has F where the original's file has E flat.
- Notes right 96.75% -> 98.45%, unmarked wrong bars 4,530 -> 4,314. 104 tests pass, two of them new.

![Before and after](../dense-piano-before-after.png)

Still open: accidentals that push chords aside, clefs before crossing hands, ties on shared heads.

## 2026-12-31: ties on a note two voices share (0028)

- A fifth of all unmarked wrong bars (874 of 4,166 by a quicker count) are wrong only in a tie; 191 of those on a shared note.
- The page had the answer all along: above for the upper voice, below for the lower. One rule took 191 to 88; two heads side by side, to 79.
- The picture for this log showed that Compare drew two-voice ties on the opposite side; put right, and tested against the print.
- LilyPond draws them alike: the six bars of the made score, engraved there too, read right. The 200 small pieces did not change.
- 107 tests pass, three of them new. All collections were counted again: 104 pieces better, 8 a note or two worse.

![Before and after](../shared-ties-before-after.png)

Still open: ties drawn as tall as slurs, or cut by the end of a line; accidentals that push chords aside; clefs before crossing hands.

## 2026-12-31: ties cut by a line's end, or drawn like slurs (0029)

- The 680 bars left were sorted by cause first. The largest that could be put right was a tie cut at the last barline when
  a new key or time is printed after it: the line was measured to its end, not to the barline.
- MuseScore's slurs stand exactly 0.9 or 1.1 spaces from the note. That tells many moved slurs from ties.
- The first full count showed eight notes lost in one quartet: a curve went to the wrong one of two pitches. Preferring the
  pitch it is placed for mended half of that but spoiled five songs, which only the second full count showed: on a shared
  note it chose the wrong voice. It now decides between different pitches only; one bar of that quartet is still wrong.
- LilyPond's engraving of the made score reads right too. The 200 small pieces, hairpins and dynamics did not change.
- 109 tests pass, two of them new. Bars better 178, worse 8, one of them unmarked; one other bar lost its mark.

![Before and after](../cut-ties-before-after.png)

Still open: ties between notes spelled differently; accidentals that push chords aside; clefs before crossing hands.

## 2026-12-31: ties between two spellings of a sound (0030)

- They were counted first: 63 in 110,752 ties. The note in 0029 made them sound like more.
- All 109 curves between two such notes were measured. Untouched ties and slurs never overlap in how near they stand to their notes.
- A tie into a shared head first went to the wrong voice; given to both, the rule of 0028 settles it.
- The new redrawing test was wrong at first: it asked for the halves of ties cut by a line's end to be drawn whole. It now says which curves are whole.
- The picture showed Compare drawing a lone whole note's tie always above; put right.
- 112 tests pass, three of them new. The 200 small pieces, hairpins and dynamics did not change.

![Before and after](../two-spellings-before-after.png)

Still open: accidentals that push chords aside; clefs before crossing hands.

## 2026-12-31: the largest group left: small notes that are not grace notes (0031)

- All 3,826 unmarked wrong bars of a quicker count were sorted by what differs. 600 were one quartet, shifted by a bar that is not one.
- 528 at first, 799 after the sorting was mended, ask for something the page does not print. They stay counted as wrong; ACCURACY says how many.
- The first rule for two verses turned the small notes that end a trill into real ones; it now takes eighths and longer only.
- One edit of mine was not saved, and the same figures came back; seen because they were exactly the same.
- The picture showed a repeat drawn before the new key instead of after it, and grace notes without their stroke; both put right.
- 117 tests pass, five of them new. The 200 small pieces, hairpins and dynamics did not change.

![Before and after](../small-notes-before-after.png)

Still open: beats in crowded piano bars (369 unmarked bars), ties (543), rests (285); small sixteenths that have their time.

## 2027-01-01: the rest of the ties (0032)

- The 543 bars wrong only in a tie were sorted by cause: about half were plain ties on one line, the rest many small groups.
- Counting a grace note as a tie's other end took away marks that stood, by luck, on 33 bars that are wrong. Keeping the
  mark for groups of grace notes brought 25 of them back.
- One build of mine failed, and the figures that came back were the version before; seen in the build's own message.
- The first two drafts of the test score tested nothing new or something absurd: two curves lay on each other, and notes
  stood so high that they were nearer the line above themselves. The third fails on the old reader in seven bars of eight.
- 120 tests pass, three of them new. Of the 200 small pieces two changed, by one and two notes for the better.
  Hairpins and dynamics did not change.

![Before and after](../chord-ties-before-after.png)

Still open: ties (395 unmarked bars), beats in crowded piano bars (370), rests (284).

## 2027-01-01: notes on wrong beats, and whose number it is (0033)

- The 370 bars were not mostly crowded piano bars, as they had been called: 176 were in string quartets, and twelve pieces held most of them.
- 84 of them were right: MuseScore's file rounds odd lengths and starts some voices late. The count now takes both from the score.
- Printing what each number had been matched to showed the real fault: in one song 68 of 88 numbers had no notes.
- A warning for numbers still without notes marked 589 more bars to catch 10; two tests failed on it at once. Dropped.
- A rule to prefer "as many as the number says" first spoiled bars by taking some notes out of the middle; the whole beam now comes first.
- The first draft of the test score had two heads side by side instead of one, and the next hid the dot; the third shows one head and one dot.
- One of the new checks of the count was wrong by my own slip (a bar of eight notes listed as nine); corrected from the bar as written.
- 123 tests pass, three of them new, and three new checks of the count. The 200 small pieces did not change.

![Before and after](../group-numbers-before-after.png)

Still open: ties (393 unmarked bars), rests (284), wrong notes (223), beats (233, of which 158 hang on a number the page does not
print); playback where parts count in different times at once.

## 2027-01-01: rests again (0034)

- The 284 bars wrong only in rests were sorted: two in five are rests the file counts to one staff of the piano and prints on the other.
- Two rules looked right on the 106 pieces they were made from and spoiled about 70 bars in the others. Only the run over all pieces showed it.
  Where the rest stands in the gap told the good cases from the bad.
- The new test score showed two faults nobody had looked for: the later bars of a long rest, and a bracketed 3 given to the wrong hand.
- 125 tests pass, two of them new. The 200 small pieces, hairpins and dynamics did not change.

![Before and after](../whose-rests-before-after.png)

Still open: ties (the largest group), notes on wrong beats, wrong notes; playback where parts count in different times at once.

## 2027-01-01: wrong notes (0035)

- The 223 unmarked bars with a wrong note were sorted by how far off the note was. That alone separated octave lines, notes moved by hand and clefs.
- The largest cause was a rule of 0016: a line between two staves went to the nearer one. Over a piano that is often the singer's.
  The collections show no line between two staves that is the upper one's.
- A note's head is either on its place to the thousandth or was moved by hand. Printing every head's distance showed it at once.
- Found on the way: an impossible clef in the MusicXML made three songs unreadable to other programs.
- 128 tests pass, three of them new. The 200 small pieces, hairpins and dynamics did not change.

![Before and after](../octave-lines-before-after.png)

Still open: accidentals (617 unmarked bars), notes missing (561), ties (394), beats (232), rests (213); playback where parts count in different times at once.

## 2027-01-01: sharps and flats (0036)

- More than half of the 617 bars were right: MuseScore's file had lost the first violin's sharps in two quartets. The count now takes them from the score.
- The new test score showed another fault of ours: bar 1 came out of `tools/expected.py` with a plain natural. MuseScore's file was right; music21 was not.
- Listing every bar where the reader's key was not the file's found what the notes alone had hidden: chords with one or two sharps taken for a new key on one staff.
- The picture for this page showed the new key drawn over the first note of the repeat. Mended; the first test for it passed without the repair, so it was made stricter.
- 131 tests pass, three of them new, and three new checks of the count. Of the 200 small pieces two changed, both Maple Leaf Rag, four notes better. Hairpins and dynamics did not change.

![Before and after](../new-keys-before-after.png)

Still open: notes missing (565 unmarked bars), ties (399), beats (232), rests (214), sharps and flats (139); playback where parts count in different times at once.

## 2027-01-01: missing notes (0037)

- Most of the 565 bars were right: the file has notes it does not print. The count now leaves them out.
- The first rule for that left out too many, and about 200 right bars turned wrong: two voices often share one printed head, and the file hides one of the two.
  Whether the stem is printed tells them apart.
- The first draft of the test score had its lines so close that the low note touched the next staff. The second has more room and is still nearer to the wrong one.
- One full measurement was thrown away: it had been started with a Python that has no music21, and 266 comparisons failed. They were run again.
- Looking at why a few marks had moved in Mozart found the analysis signs that were read as notes.
- 134 tests pass, three of them new, and three new checks of the count. The 200 small pieces, hairpins and dynamics did not change.

![Before and after](../missing-notes-before-after.png)

Still open: ties (405 unmarked bars), beats (234), rests (213), lengths (184), sharps and flats (140), notes missing (109); playback where parts count in different times at once.

## 2027-01-01: ties far from their notes (0038)

- The 405 bars were sorted by what the file says and by the curve on the page. About 60 were the file's fault, about 130 ties moved by hand.
- The first count rule took out every tie with "visible 0" and turned three right bars wrong. The page showed the curves. MuseScore hides a tie piece by piece.
- The rule for chords was too wide at first: it took slurs that end over the middle of a note, and ten right bars went wrong until it was narrowed.
- Another rule looked plain on two examples and was wrong: a flat curve over other notes of the same voice is a tie 327 times of about 360. Taken out.
- 135 tests pass, one of them new, and five new checks of the count. The 200 small pieces, hairpins and dynamics did not change.

![Before and after](../far-ties-before-after.png)

Still open: ties (309 unmarked bars, many causes), beats (234), rests (213), lengths (184), sharps and flats (140), notes missing (109); playback where parts count in different times at once.

## 2027-01-02: the rest of the ties, and beats (0039)

- Of the 234 beat bars, 100 were the count's fault: the score counts one time and prints another.
- The first count rule made three songs wrong that had been right. It now asks that every bar under the signature agrees.
- The triplet rule was too wide twice: it took a missed rest for a sign of triplets, and then the eighths of a 6/8 bar. Both were narrowed.
- Looking at one leftover bar found the best reader fix of the day: 293 dots had been lost because they stood nearer to the next staff.
- The before-and-after picture showed each mended tie drawn twice, once as a slur. Mended before it was published. The test for it found that the far end of a real slur over a line's end
  is lost; that is older, and still open.
- Playback: parts that count a bar in different times now begin and end it together.
- 139 tests pass, four of them new, and four new checks of the count. Of the 200 small pieces one changed, in both of its copies, for the better. Hairpins and dynamics did not change.

![Before and after](../far-dots-before-after.png)

Still open: ties (299 unmarked bars, many causes), rests (208), lengths (144), sharps and flats (139), beats (125), notes missing (109); slurs over a line's end; 203 dots that belong to no note.
