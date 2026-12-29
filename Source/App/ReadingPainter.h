/*
    ReadingPainter - draws a Reprint (Core/Reprint.h): the page as it was
    read, in Bravura, the reference SMuFL font, black on white like the print.
*/

#pragma once

#include "Reprint.h"

#include <juce_gui_basics/juce_gui_basics.h>

#include <unordered_map>

namespace ans
{

class ReadingPainter
{
public:
    ReadingPainter();
    // The page as a picture: its size in points, times scale.
    juce::Image draw (const Reprint&, double width, double height, double scale);

private:
    juce::Typeface::Ptr typeface;
    std::unordered_map<std::string, juce::Path> outlines;   // one staff space to the unit, origin at SMuFL's
    const juce::Path& outline (const std::string& name);
    float unitsPerSpace = 1.0f;
};

} // namespace ans
