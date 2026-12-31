# 0017 - Timing is settled over a whole part, or not at all

- **Date:** 2026-12-29
- **Status:** Accepted

## Context

Each staff used to work out its own beats, voice by voice. Piano music beams
notes across the two staves and lets a voice start in the middle of a bar;
read one staff at a time, neither adds up.

## Decision

`settleTiming` looks at all the staves of a part together, as columns from left
to right. The next column begins when the earliest note still sounding ends; as
many notes must begin as have ended; and all must end with the barline. A bar
is settled only if exactly one arrangement does all that. Where none does, or
two do, the old way is used and the usual checks mark what does not add up.

## Consequences

- No duration is ever changed to make a bar fit (0002): only the starting
  points are found, and only when there is one answer.
- A settled staff is not checked again on its own, as a voice of it may end on
  the other staff.
- Bars where a voice begins or stops without a rest are settled by 0027.
