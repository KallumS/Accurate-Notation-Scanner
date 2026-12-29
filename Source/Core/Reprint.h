/*
    Reprint - one page of the score drawn again, from what was read (0018).

    For looking at beside the printed page: every bar keeps its place, so the
    two can be compared at a glance. Only the places come from the print (a
    note's left edge, a stem's free end). What is drawn - how high a note
    stands, its value, its accidental, its dots, its clef - comes from the
    Score alone, the same Score the MusicXML is written from. A note read
    wrong therefore stands in the wrong place, or looks different.

    In page points, y down, as Ink.h. No fonts and no JUCE here: symbols are
    SMuFL names, for whoever draws them.
*/

#pragma once

#include "Score.h"

#include <string>
#include <vector>

namespace ans
{

struct Reprint
{
    struct Symbol { std::string name; double x = 0, y = 0, space = 0; };         // SMuFL's origin; space: a staff space in points
    struct Line { double x0 = 0, y0 = 0, x1 = 0, y1 = 0, width = 0; bool dashed = false; };
    struct Curve { double x0 = 0, y0 = 0, x1 = 0, y1 = 0, bow = 0, width = 0; }; // bow: how far its middle stands off, down positive
    struct Word { std::string text; double x = 0, y = 0, size = 0; };            // y: its baseline

    std::vector<Symbol> symbols;
    std::vector<Line> lines;
    std::vector<Curve> curves;
    std::vector<Word> words;
};

// The page (0-based), drawn again from the score.
Reprint reprint (const Score& score, int page);

} // namespace ans
