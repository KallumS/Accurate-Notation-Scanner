# Accurate Notation Scanner

A Mac app (Apple silicon, JUCE) that reads PDF scores made by notation
programs into MusicXML - exactly, or it says where it is unsure. Scanned and
handwritten pages, and pictures (PNG, JPEG), are refused (0001, 0009). It
also plays the score through the Mac's own General MIDI instruments and
exports MIDI (0008). One of the family with Noterator, Miderator
and Starting Blocks; its MusicXML is meant to open in Noterator.

The user is not a developer. Explain in plain words, show pictures of what
changed, and make sure every change reaches them as a downloadable Mac app
(the CI's `.dmg`, or `build-mac.command`).

## Where the reasons are

- **[`docs/ARCHITECTURE.md`](docs/ARCHITECTURE.md)** - the shape of it on one page. Start here.
- **[`docs/decisions/`](docs/decisions/README.md)** - one record per choice that could be made the other way, by number: (0002).
- **[`docs/sessions/`](docs/sessions/README.md)** - one log per working session: the route, the mistakes, the numbers.

Write to all three when something changes.

## Working in it

```sh
# core and tests: seconds (Ubuntu: apt install libmupdf-dev and its -dev libraries, see the CI)
cmake -B build-core -G Ninja -DANS_BUILD_APP=OFF -DANS_SYSTEM_MUPDF=ON && cmake --build build-core && ./build-core/ScannerTests
# the app (downloads JUCE)
cmake -B build -G Ninja -DANS_SYSTEM_MUPDF=ON -DCMAKE_BUILD_TYPE=Release && cmake --build build --target AccurateNotationScanner
# a picture of the window, no screen needed (start Xvfb :99 first)
DISPLAY=:99 "build/AccurateNotationScanner_artefacts/Release/Accurate Notation Scanner" --screenshot out.png --select 0 [--interface-size 200] [--chords] [--compare] [--issue 4] a.pdf b.pdf
# the large-corpus check (OpenScore Lieder/Quartets, DCML, music21's corpus; see docs/ACCURACY.md)
ANS_SCANNER=build-core/notation-scan python3 tools/bigcorpus.py musescore out/ path/to/scores --jobs 4
python3 tools/bigcorpus.py lilypond out/ path/to/*.ly    # Mutopia: LilyPond's MIDI is the truth; runs code in .ly files, sandbox only
# MIDI out of a PDF
build-core/notation-scan x.pdf --midi x.mid
# the accuracy check: engrave known music, read it back, compare (needs mscore3, lilypond, musicxml2ly, pip music21)
python3 tools/corpus.py --sets bach,real,random --count 40
python3 tools/flagcheck.py corpus-out musescore    # wrong bars that were NOT marked
python3 Tests/test_marks.py                        # the counting itself
python3 Tests/test_compare.py                      # the lining-up, and the corrected truth (0024)
# why a file reads wrong (or open it in the app with Compare on, 0018)
ANS_DEBUG_ITEMS=1 build-core/notation-scan x.pdf --stdout -q    # every chord and rest per bar
ANS_DEBUG_TIES=1  build-core/notation-scan x.pdf --stdout -q    # every curve and what it joined
ANS_DEBUG_HAIRPINS=1 build-core/notation-scan x.pdf --stdout -q # every hairpin found, and how open its ends are
python3 tools/hairpins.py build-core/notation-scan corpus-out/pdf [--dynamics] [--show 20]   # hairpins and dynamics, which compare.py ignores
ANS_DEBUG_SETTLE=1 build-core/notation-scan x.pdf --stdout -q  # how a bar's timing was searched (0027)
ANS_DEBUG_BARS=1  build-core/notation-scan x.pdf --stdout -q    # where each bar is on the page
```

- **Measure every reader change with `tools/corpus.py`, both engravers**, and
  run `tools/flagcheck.py`. A change that raises the match but adds a wrong
  bar nobody is told about is a step back (0002).
- **LilyPond's numbers include musicxml2ly's own mistakes** (empty bars, lost
  ties, wild beams): look at the PDF before blaming the reader. MuseScore's
  truth is MuseScore's own MusicXML of what it engraved: exact but for some
  rests, sharps and ties, which `tools/truth.py` puts right from the score (0024, 0036, 0038, 0039).
- **Look at the page** (`tools`-style crop with pymupdf, or the app's
  screenshot) - a stem from the wrong head is obvious there and invisible in
  the numbers.
- **`Tests/fixtures`** are real PDFs read note by note; each one is read
  exactly today. Add one (`tools/expected.py truth.musicxml > name.notes`)
  when a fix makes a new kind of score read right.
- The Mac app is built and tested on CI (`.github/workflows/build.yml`);
  check the run after pushing. `build-mac.command` builds it on the user's
  Mac, as Noterator's does.
- Commit and push early. A session's container can restart.

## Rules that are easy to break

- **Never change a test to make it pass** (the user's rule). A test's
  expectation comes from outside the code under test: the engraver's own
  MusicXML, the printed page, the source file - written into the test by
  hand, never computed by the code being tested or copied from its output.
  If a test fails, fix the code, or show the user why the expectation
  itself was wrong, with the evidence.
- **Never guess** (0002). If the ink does not say it, the bar is marked. No
  fixing durations to make a bar add up, no assuming a missing accidental.
- **Nothing reads pixels** (0001). A page without music-font glyphs is a scan
  or an outline-only PDF, and is refused with the reason.
- **Only `PdfReader.cpp` talks to MuPDF** (0003). Everything after it works
  on `Ink.h`'s plain structs, which is what keeps it testable.
- **Glyphs are SMuFL names** after `Glyphs.cpp`. New fonts are added there
  as a name table, never by guessing shapes.
- **Every issue carries its page and box**: the app outlines it, so a
  message without a place is no use to the user.
- **The reading beside the print is drawn from the Score** (0018): never copy
  something over from the page to make the two agree. A warning about certain
  notes gives their boxes (`Issue::at`).
- `Xml.*` is Noterator's, copied; keep them alike.
- **Playback reads the Score, never the PDF** (0008): `Midi.cpp`'s
  `perform()` is the one place notes become sound, for the app and for
  export alike. A part sounds at concert pitch only where the page shows it
  transposed (its key signature against the score's, 0013); otherwise as
  written. AutoCC's curves come with it (0012).
- **The window follows Apple's HIG as the family does (0014,
  `docs/apple-hig-review.md`)**: words 7:1 on what they sit on
  (`Tests/TestTheme.cpp` checks), `#8A919C` never for words; nothing important
  along the bottom edge; layouts wrap at 200% Interface Size rather than
  crop; a name for VoiceOver on anything whose face is not a word; clicks
  leave the keys with the window (`theme::clicksKeepFocus`); "on" carries
  the ink bar as well as the yellow. Check with screenshots at
  `--interface-size 100` and `200`.
- **A page that is missing is said** (0015): scanned, damaged or unreadable
  pages make the score Incomplete, never clean.
- **"Marked" means that bar of that part** (`tools/marks.py`), when counting
  silent errors.
- The audio thread does not allocate or lock (`Player.cpp`): the sequence
  is swapped in whole.

## Where things stand (2026-11-09)

- 2,506 test pieces, 3.79 million notes: 94.0% read exactly (docs/ACCURACY.md).
  (November; see below for now.) Biggest remaining silent errors: ties, notes missing or added where voices cross staves.
- Mutopia (LilyPond sources, MIDI truth), whole archive: 1,473 pieces,
  1.35M notes, 76.7% right pitch in sequence, median piece 97.5%
  (docs/ACCURACY.md). Weakest: big orchestral scores (57%). Not read yet:
  LilyPond's single-note tremolo slashes, D.C./D.S. Rerun with
  `tools/bigcorpus.py lilypond ... --resume` (keeps finished pieces).
- Endings (voltas) are read and repeats are played (0010); sideways pages
  are turned upright (`PageInk::quarterTurns`, the app turns the picture).
- Chords each bar outlines (0011): ScaleView Pro's reader, ported exactly
  (52,800 voicings checked against the Lua); 59.7% of beats agree with the
  DCML Mozart analysts' root (ceiling ~72% naming notes alone). Shown with
  the app's Chords button; never written into the MusicXML.
- AutoCC's curves in playback and MIDI export (0012): the port matches
  AutoCC.jsfx run through ysfx exactly, sample for sample, on 1,300 random
  note sequences (`tools/autocc/build.sh`, then `compare.py`). Notes are fed
  as Noterator feeds them (each written note its own key; Dynamic 0).
- Instruments from part names, transposition from key signatures (0013):
  96/96 parts right on `tools/transposingscore.py` engravings.
- The worst songs (0020), ordinary mistakes (0021, ties 0022, rests 0023) and a mended count (0024),
  2026-12-30: all four collections 98.92% of notes right, 0.32% of bars wrong with no mark (0025: bars that alternate between two times; 0026: 12/8 and C together; 0027: piano in three and four voices; 0028: ties on shared notes; 0029: ties cut by a line's end or moved; 0030: ties between two spellings; 0031: small notes that are not grace notes; 0032: ties in chords, past other voices and at grace notes; 0033: numbers of triplets and their like, and the count's own time; 0034: rests between staves, in short bars and of hidden staves; 0035: octave lines between staves, clefs beside notes, notes moved by hand; 0036: new keys, signs that are two in one, notes beamed across staves; 0037: notes the file hides, notes near the next line of music, whose a line is, signs of harmony analysis; 0038: ties far from their notes, and ties the file hides or hangs on the wrong voice; 0039: dots far from their notes, ties cut by a line's end, triplets without numbers in a bar cut short, and a time signature that prints one thing and counts another). `tools/layoutscore.py` makes the test scores.
- An outside review (2026-12-29, docs/sessions): the November figures for marked bars, further
  down in docs/ACCURACY.md, are the old generous count.
- The CI builds the Mac app again (passed on main, 2026-12-31), as well as the Linux jobs.
  The user can also build with `build-mac.command`.
- The user is sending Dorico, Sibelius and Finale PDFs: run them through
  `notation-scan` and `tools/flagcheck.py`-style checks; add fixtures.
