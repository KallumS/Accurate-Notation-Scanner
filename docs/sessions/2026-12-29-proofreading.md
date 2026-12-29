# 2026-12-29 - proofreading: the reading beside the print

The user asked for note-level confidence and a side-by-side view (0018).

- The reader keeps where each notehead, rest and stem end is printed, and a
  warning about certain notes names them. In Ravel's quartet 146 of 272
  warnings do; the rest are about a bar's sum.
- `Reprint` draws a page from the Score alone; the app shows it with Compare
  (Cmd+R), and Cmd+G / Shift+Cmd+G go through the places to check.
- The first picture showed every plain barline double. It was the reading: a
  barline is looked at whole and in pieces, and both were counted. Against the
  engraver's own files, 2,431 of about 2,770 plain barlines had been saved as
  double (20 pieces); now 3,909 of 3,911 are right and the real doubles kept
  (22 pieces). The first try at that check was wrong: it compared the reader
  with its own old output. Only `*.truth.musicxml` is the truth.
- The 33-song sample is unchanged by all this: 1.81% silent errors, 97.00% recall.
- At 200% the list of warnings left the music no room; it is held to under a
  third of the space below the header.

## Seen, not done
- Hairpins and words are not read; Compare shows them missing.
- "A tie carries an accidental" is a quarter of Ravel's warnings, though most of
  those curves are now known to be drawn as ties. Dropping it for them needs
  measuring first.
- Ravel bars 487, 752, 753 and 786 are read with dozens of false notes (marked).
- Not tried by hand on a Mac: only pictures of the window, taken on one.
