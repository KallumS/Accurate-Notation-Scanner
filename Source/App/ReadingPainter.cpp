#include "ReadingPainter.h"

#include "Glyphs.h"
#include "Theme.h"

#include <BinaryData.h>

namespace ans
{

namespace
{
juce::Path pathOf (const juce::Typeface::Ptr& face, unsigned codepoint)
{
    juce::Path p;
    juce::GlyphArrangement ga;
    ga.addLineOfText (juce::Font (juce::FontOptions (face).withHeight (100.0f)), juce::String::charToString (static_cast<juce::juce_wchar> (codepoint)), 0.0f, 0.0f);
    ga.createPath (p);
    return p;
}
} // namespace

ReadingPainter::ReadingPainter()
{
    typeface = juce::Typeface::createSystemTypefaceFor (BinaryData::Bravura_otf, BinaryData::Bravura_otfSize);
    // A black notehead is exactly one staff space tall in Bravura (Noterator's way)
    const auto head = pathOf (typeface, glyphs::codepoint ("noteheadBlack")).getBounds();
    unitsPerSpace = head.getHeight() > 0 ? head.getHeight() : 25.0f;
}

const juce::Path& ReadingPainter::outline (const std::string& name)
{
    const auto it = outlines.find (name);
    if (it != outlines.end()) return it->second;
    juce::Path p;
    if (const auto cp = glyphs::codepoint (name); cp != 0) p = pathOf (typeface, cp);
    p.applyTransform (juce::AffineTransform::scale (1.0f / unitsPerSpace));
    return outlines.emplace (name, std::move (p)).first->second;
}

juce::Image ReadingPainter::draw (const Reprint& r, double width, double height, double scale)
{
    juce::Image image (juce::Image::RGB, std::max (1, juce::roundToInt (width * scale)), std::max (1, juce::roundToInt (height * scale)), false);
    juce::Graphics g (image);
    g.fillAll (juce::Colours::white);
    g.setColour (juce::Colours::black);
    auto at = [scale] (double v) { return static_cast<float> (v * scale); };

    for (const auto& l : r.lines)
    {
        const juce::Line<float> line (at (l.x0), at (l.y0), at (l.x1), at (l.y1));
        const float w = std::max (0.7f, at (l.width));
        if (! l.dashed) { g.drawLine (line, w); continue; }
        const float dash[] = { w * 6.0f, w * 4.0f };
        g.drawDashedLine (line, dash, 2, w);
    }
    for (const auto& s : r.symbols)
        g.fillPath (outline (s.name), juce::AffineTransform::scale (at (s.space)).translated (at (s.x), at (s.y)));
    for (const auto& c : r.curves)
    {
        // thin at the ends, full in the middle
        const float x0 = at (c.x0), y0 = at (c.y0), x1 = at (c.x1), y1 = at (c.y1), bow = at (c.bow) * 1.33f, w = at (c.width) * 0.66f;
        const float dx = (x1 - x0) * 0.25f, dy = (y1 - y0) * 0.25f;
        juce::Path p;
        p.startNewSubPath (x0, y0);
        p.cubicTo (x0 + dx, y0 + dy + bow - w, x1 - dx, y1 - dy + bow - w, x1, y1);
        p.cubicTo (x1 - dx, y1 - dy + bow + w, x0 + dx, y0 + dy + bow + w, x0, y0);
        p.closeSubPath();
        g.fillPath (p);
    }
    for (const auto& w : r.words)
    {
        g.setFont (juce::Font (juce::FontOptions (at (w.size))).italicised());
        g.drawSingleLineText (juce::String::fromUTF8 (w.text.c_str()), juce::roundToInt (at (w.x)), juce::roundToInt (at (w.y)));
    }
    return image;
}

} // namespace ans
