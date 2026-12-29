# 29 December 2026 - an outside review

Another service reviewed the code. Each finding was tried before anything was
changed.

## Fixed

1. **A missing page was not mentioned** (0015). True, and worse than
   reported: a page cut off half way also passed as clean. The first fix
   missed the simplest case, because MuPDF does not fail on a page that is
   not there; the test showed it.
2. **The command line hid failed saves**, for the MusicXML, report, MIDI and
   chords alike: now status 3 and a message. `notation-scan score.pdf` wrote
   `score.pdf.musicxml` when given a name with no folder.
3. **Save All** warned that files would be replaced but not which, and had no
   other choice. It lists them and offers Keep Both, Skip or Replace.
4. **The benchmark counted marks generously** (0006), and a mark about a page
   counted for bar 1. `tools/marks.py` now counts strictly.
5. **"Exactly, or not at all"** went from the README.

## Found on the way: the app did not build on a Mac

- The minimum macOS version was set after `project()`, which had already made
  it empty, so MuPDF would not compile.
- JUCE and MuPDF each carry HarfBuzz and the Mac's linker refuses two. MuPDF
  is now joined into one object that shows only its own functions.

The Linux CI could show neither, and the Mac CI job had never run.

## Numbers

The MusicXML of all 15 fixtures that convert is byte for byte what it was. The
collections were **not** run again (no MuseScore 3 or LilyPond here), so
docs/ACCURACY.md keeps its old figures, labelled as the generous count.

## Left

- Run the collections again for the strict silent error rate.
- Ties against slurs, cross-staff piano writing: the largest silent errors.
- Confidence per note, `Reader.cpp` in smaller pieces, side-by-side
  proof-reading, PDFs from other notation programs: not started.
