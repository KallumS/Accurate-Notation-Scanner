# 0015 - A score with a page missing is incomplete, and says so

- **Date:** 2026-12-29
- **Status:** Accepted

## Context

An outside review found that a page MuPDF could not load was dropped, and the
rest reported as "Every bar checked out". The bars that are left do add up, so
no check on the music can notice. Trying it showed more ways to lose music:
MuPDF hands over an empty page for one that is listed but not there, and draws
a page whose data stops half way as far as it goes, with only a warning. A
chorale with 7 of its 28 bars cut off this way was reported clean.

## Decision

`PdfReader` marks a page `damaged` when MuPDF fails on it, counts drawing
errors, warns that data was missing, or has no page or drawing where the PDF
lists one. What can be read of it is still read. A page that is damaged,
scanned or unreadable becomes an Error on that page, the verdict cannot be
clean, and the summary starts "Incomplete: page 2 could not be fully read."

A page with no music on it (a title page, a blank) is not missing.

"Every bar checked out" became "Passed every check": the checks passing is
what is known, not that every note is right (docs/ACCURACY.md).

## Consequences

- A PDF with a harmless fault in its data may be called incomplete when
  nothing is missing. That is the right way round (0002).
- The report JSON gains `pagesMissing` (1-based) and `staves` (per part).
