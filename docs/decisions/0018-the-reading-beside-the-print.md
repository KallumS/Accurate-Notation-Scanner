# 0018 - The reading beside the print, and warnings that name their notes

- **Date:** 2026-12-29
- **Status:** Accepted

## Context

"Passed every check" does not mean right, so a score that matters is proof-read.
That meant opening the MusicXML in another program and matching two different
layouts by eye. And a warning outlined a whole bar, leaving the user to find
which of its notes was meant.

## Decision

1. **Compare** draws the page again from what was read, beside the printed page
   and in the same layout. Only the *places* come from the print (a note's left
   edge, a stem's free end, a bar's box). How high a note stands, its value,
   accidental, dots and clef come from the Score alone, which the MusicXML is
   also written from (`Reprint.cpp`). A wrong note stands in the wrong place.
2. **What is not read is not there.** Nothing is copied over from the print to
   make the two agree: hairpins, words and fingerings are missing on the right
   because they are missing from the MusicXML.
3. **A warning names its notes** when it is about some of them (`Issue::at`):
   they are ringed and the bar is only tinted. A warning about a sum ("adds up
   to 5 beats") is about the bar and stays so.
4. **No percentages.** A note is doubtful for a reason that can be said, or it is
   not doubted. A figure such as "87% sure" would have nothing behind it (0002).

## Consequences

- `Tests/TestReprint.cpp` holds the redrawn noteheads against the printed ones,
  read from the ink: same kind, same spot, none missing, none over.
- It found a mistake on its first day: plain barlines were saved as double ones
  (`Layout.cpp` counted a line whole and in pieces). The accuracy tools compare
  notes only and had not noticed.
- Below 1500 points of width the list of files steps aside while comparing.
- Bravura (SIL Open Font License) now ships in the app.
- The report JSON gains `notes`, the boxes of the notes a warning names.
