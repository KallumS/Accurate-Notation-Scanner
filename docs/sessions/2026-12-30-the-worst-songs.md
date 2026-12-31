# 30 December 2026: the worst songs

Asked for: fix the 71 songs whose parts or bars were counted wrongly. The rules
and the figures are in decision 0020.

- Causes were found on the pages, one by one, then every collection was run.
- The first full run showed 37 songs slightly worse: rules that reached too far
  (small second lines, dotted barlines before a new key, a guitar joined by a
  singer, accidentals taken for keys). Each was narrowed.
- A test score made for the last rule failed: with every natural of a cancelled key
  level with a note, nothing was left over to notice. The other staves show it.
- The final version was run whole: all four collections 95.52% -> 96.27% of notes
  right, wrong bars with no mark 2.78% -> 1.57%. 89 tests pass.

![Le grillon before and after](../worst-songs-before-after.png)

Still open: songs whose barlines or staves are not on the page; the largest left are
*Marche gauloise*, *Les clochettes*, *Après l'hiver*. `tools/compare.py` can lose its
place among bars that are alike.
