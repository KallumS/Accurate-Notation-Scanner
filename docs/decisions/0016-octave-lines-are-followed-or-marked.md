# 0016 - Octave lines are followed, or marked

- **Date:** 2026-12-29
- **Status:** Accepted; a line between two staves is now the lower one's (0035)

## Context

An 8va, 8vb or 15ma line moves every note under it, and the reader only said
so in the bar where the sign stands. The notes under the rest of the line were
an octave out with nothing said (0002).

## Decision

A line is followed when all of it is on the page: the sign, the dashed line
from it, and the hook (or the end of the line of music) that closes it. The
notes from the sign to the hook move, and the MusicXML gets its `octave-shift`.
If any of that is missing, or the line could belong to the staff above as well
as the one below, every bar it might cover is marked and nothing is moved.
`Pitch` is always what sounds; how it is written is the line's business.

## Consequences

- A line that goes on over a line break has to repeat its sign, as engravers do.
- A small 8 or 15 makes an octave clef only when it touches the clef: bar
  numbers 8 and 15 used to turn a whole line of music by one or two octaves.
