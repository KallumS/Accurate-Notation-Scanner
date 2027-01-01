/*
    The page drawn again from the reading (0018), held against the printed
    page itself: the expectation is where the engraver's own noteheads and
    symbols stand in the PDF, read straight from its ink.
*/
#include "Check.h"
#include "Convert.h"
#include "PdfReader.h"
#include "Reprint.h"

#include <algorithm>
#include <cmath>

using namespace ans;

namespace
{
std::string fixture (const std::string& name) { return std::string (ANS_FIXTURES) + "/" + name; }

// Every printed notehead has a redrawn one of the same kind on the same spot,
// and there are no others.
void sameHeads (const std::string& name)
{
    const auto pdf = readPdf (fixture (name + ".pdf"));
    const auto c = convertPdf (fixture (name + ".pdf"));
    int printed = 0, missing = 0, extra = 0;
    for (const auto& page : pdf.pages)
    {
        const auto again = reprint (c.read.score, page.number);
        std::vector<const Reprint::Symbol*> left;
        for (const auto& s : again.symbols) if (s.name.rfind ("notehead", 0) == 0) left.push_back (&s);
        for (const auto& g : page.glyphs)
        {
            if (g.name != "noteheadBlack" && g.name != "noteheadHalf" && g.name != "noteheadWhole") continue;
            ++printed;
            size_t found = left.size();
            for (size_t i = 0; i < left.size(); ++i)
                if (left[i]->name == g.name && std::abs (left[i]->x - g.box.x0) < 0.5 && std::abs (left[i]->y - g.origin.y) < 0.6) found = i;
            if (found == left.size())
            {
                if (missing++ < 3) std::printf ("  %s page %d: %s at %.1f %.1f is not redrawn there\n", name.c_str(), page.number + 1, g.name.c_str(), g.box.x0, g.origin.y);
            }
            else left.erase (left.begin() + static_cast<std::ptrdiff_t> (found));
        }
        extra += static_cast<int> (left.size());
    }
    CHECK (printed > 20);
    CHECK_EQ (missing, 0);
    CHECK_EQ (extra, 0);
}
} // namespace

TEST ("Redrawn: every notehead stands where it is printed (piano: octave lines, crossing voices)") { sameHeads ("ms_piano_things"); }
TEST ("Redrawn: every notehead stands where it is printed (quartet: ledger lines, tremolo)") { sameHeads ("ms_quartet_things"); }
TEST ("Redrawn: every notehead stands where it is printed (Mozart, K. 155)") { sameHeads ("ms_mozart_k155_movement1"); }
TEST ("Redrawn: every notehead stands where it is printed (Webern, Op. 16 No. 2)") { sameHeads ("ms_webern_webern_dormi_jesu_op_16_no_2"); }
TEST ("Redrawn: every notehead stands where it is printed (Bach, LilyPond)") { sameHeads ("ly_bach_bwv187.7"); }
TEST ("Redrawn: every notehead stands where it is printed (transposing orchestra)") { sameHeads ("ms_orchestra_transposed"); }
TEST ("Redrawn: every notehead stands where it is printed (a part in the bass clef, not shown in the first line)") { sameHeads ("ms_rests"); }
TEST ("Redrawn: two time signatures side by side, once in each of three staves")
{
    const auto c = convertPdf (fixture ("ms_alternating.pdf"));
    int six = 0, nine = 0;
    for (const auto& s : reprint (c.read.score, 0).symbols) { six += s.name == "timeSig6"; nine += s.name == "timeSig9"; }
    CHECK_EQ (six, 3);
    CHECK_EQ (nine, 3);
    sameHeads ("ms_alternating");
}
TEST ("Redrawn: beats written dotted or plain get no 3, as on the page")
{
    const auto c = convertPdf (fixture ("ms_dotted_or_plain.pdf"));
    int threes = 0, eight = 0, common = 0;
    for (const auto& s : reprint (c.read.score, 0).symbols) { threes += s.name == "tuplet3"; eight += s.name == "timeSig8"; common += s.name == "timeSigCommon"; }
    CHECK_EQ (threes, 0);
    CHECK_EQ (eight, 3);
    CHECK_EQ (common, 3);
    sameHeads ("ms_dotted_or_plain");
}

TEST ("Redrawn: where two voices share a note, each tie is on the side it is printed")
{
    sameHeads ("ms_shared_ties");
    const auto pdf = readPdf (fixture ("ms_shared_ties.pdf"));
    const auto c = convertPdf (fixture ("ms_shared_ties.pdf"));
    const auto again = reprint (c.read.score, 0);
    CHECK_EQ (pdf.pages[0].curves.size(), size_t (7));
    CHECK_EQ (again.curves.size(), size_t (7));
    for (const auto& printed : pdf.pages[0].curves)
    {
        const bool up = (printed.left.y + printed.right.y) * 0.5 > printed.box.cy();
        int found = 0;
        for (const auto& r : again.curves)
            found += std::abs (r.x0 - printed.left.x) < 6 && std::abs (r.x1 - printed.right.x) < 6 && (r.bow < 0) == up;
        CHECK_EQ (found, 1);
    }
}

TEST ("Redrawn: a tie between two spellings of a sound goes from the one note to the other")
{
    // Nine curves are printed. Five are whole on their line (ties in bars 1, 5 and 8, slurs in 2 and 5); the
    // other four are the halves of two ties cut by a line's end, at x 552.8, which are redrawn short.
    int whole = 0;
    const auto pdf = readPdf (fixture ("ms_two_spellings.pdf"));
    const auto again = reprint (convertPdf (fixture ("ms_two_spellings.pdf")).read.score, 0);
    CHECK_EQ (pdf.pages[0].curves.size(), again.curves.size());
    for (const auto& printed : pdf.pages[0].curves)
        if (printed.right.x - printed.left.x > 25 && printed.right.x < 540)
        {
            ++whole;
            int found = 0;
            const bool up = (printed.left.y + printed.right.y) * 0.5 > printed.box.cy();
            for (const auto& r : again.curves) found += std::abs (r.x0 - printed.left.x) < 12 && std::abs (r.x1 - printed.right.x) < 12 && (r.bow < 0) == up;
            CHECK_EQ (found, 1);
        }
    CHECK_EQ (whole, 5);
}

TEST ("Redrawn: ties inside a chord, past another voice's note, at grace notes and over very high notes")
{
    // Nine curves are printed, all ties (tools/layoutscore.py). Those of bar 1 were moved up by a space, so only
    // from where to where they go is compared.
    const auto pdf = readPdf (fixture ("ms_chord_ties.pdf"));
    const auto again = reprint (convertPdf (fixture ("ms_chord_ties.pdf")).read.score, 0);
    CHECK_EQ (pdf.pages[0].curves.size(), size_t (9));
    CHECK_EQ (again.curves.size(), size_t (9));
    for (const auto& printed : pdf.pages[0].curves)
    {
        int found = 0;
        for (const auto& r : again.curves) found += std::abs (r.x0 - printed.left.x) < 8 && std::abs (r.x1 - printed.right.x) < 8;
        CHECK (found > 0);
    }
}

TEST ("The stroke through a grace note is redrawn through its stem")
{
    // Eight grace notes with a stroke, all in bar 4 (tools/layoutscore.py); nothing else there slants but two beams.
    const auto pdf = readPdf (fixture ("ms_small_notes.pdf"));
    const auto again = reprint (convertPdf (fixture ("ms_small_notes.pdf")).read.score, 0);
    int printed = 0, found = 0;
    for (const auto& s : pdf.pages[0].segments)
    {
        const double wide = s.maxX() - s.minX(), high = std::abs (s.a.y - s.b.y);
        if (wide < 3 || wide > 9 || high < 1.5 || high > 9) continue;
        ++printed;
        for (const auto& l : again.lines)
            found += std::abs (l.y0 - l.y1) > 1.5 && std::abs (l.x0 - l.x1) > 3 && std::abs ((l.x0 + l.x1 - s.a.x - s.b.x) * 0.5) < 3 && std::abs ((l.y0 + l.y1 - s.a.y - s.b.y) * 0.5) < 5;
    }
    CHECK_EQ (printed, 8);
    CHECK_EQ (found, 8);
}

TEST ("A repeat that begins after a new key and time is redrawn after them")
{
    // Bar 6 of the score: two sharps, 3/4, the start of a repeat, the first note (tools/layoutscore.py).
    const auto pdf = readPdf (fixture ("ms_small_notes.pdf"));
    const auto again = reprint (convertPdf (fixture ("ms_small_notes.pdf")).read.score, 0);
    auto dots = [] (const auto& glyphs, auto name, auto x) {
        double time = 0, last = 0;
        for (const auto& g : glyphs) if (name (g) == "timeSig3") time = x (g);
        for (const auto& g : glyphs) if ((name (g) == "repeatDot" || name (g) == "augmentationDot") && x (g) > time) last = std::max (last, x (g));
        return std::pair (time, last);
    };
    const auto read = dots (again.symbols, [] (const auto& g) { return g.name; }, [] (const auto& g) { return g.x; });
    CHECK (read.first > 0);
    CHECK (read.second > read.first);
    const auto printed = dots (pdf.pages[0].glyphs, [] (const auto& g) { return g.name; }, [] (const auto& g) { return g.origin.x; });
    CHECK (std::abs (read.second - printed.second) < 12);
}

TEST ("A new key printed before the barline of a repeat is redrawn there, not on the first note")
{
    // In each staff the new flat stands between the last note of bar 6 and the repeat's dots, both as
    // printed; the print has two naturals there as well, which are not redrawn (tools/layoutscore.py).
    const auto pdf = readPdf (fixture ("ms_new_keys.pdf"));
    const auto again = reprint (convertPdf (fixture ("ms_new_keys.pdf")).read.score, 0);
    int staves = 0;
    for (const auto& dot : pdf.pages[0].glyphs)
    {
        if (dot.name != "repeatDot" && dot.name != "augmentationDot") continue;
        double note = 0;
        for (const auto& g : pdf.pages[0].glyphs)
            if (g.name.rfind ("notehead", 0) == 0 && std::abs (g.origin.y - dot.origin.y) < 25 && g.origin.x < dot.origin.x) note = std::max (note, g.box.x1);
        int there = 0;
        for (const auto& g : again.symbols)
            if (g.name == "accidentalFlat" && std::abs (g.y - dot.origin.y) < 25 && g.x > note && g.x < dot.origin.x) ++there;
        CHECK_EQ (there, 1);
        // and the dots stand where they are printed, clear of the first note
        CHECK (std::any_of (again.symbols.begin(), again.symbols.end(), [&] (const auto& g) {
            return g.name == "augmentationDot" && std::abs (g.y - dot.origin.y) < 2 && std::abs (g.x - dot.origin.x) < 3; }));
        ++staves;
    }
    CHECK_EQ (staves, 4);   // two dots in each of two staves
}

TEST ("A note read a step too high is redrawn a step too high")
{
    auto c = convertPdf (fixture ("ms_piano_things.pdf"));
    const auto before = reprint (c.read.score, 0);
    auto& n = c.read.score.parts[0].measures[0].events[0].notes[0];
    n.pitch.step += 1;
    const auto after = reprint (c.read.score, 0);
    CHECK_EQ (before.symbols.size(), after.symbols.size());
    int moved = 0;
    for (size_t i = 0; i < std::min (before.symbols.size(), after.symbols.size()); ++i)
        if (std::abs (before.symbols[i].y - after.symbols[i].y) > 1e-6)
        {
            ++moved;
            CHECK (std::abs (before.symbols[i].y - after.symbols[i].y - before.symbols[i].space * 0.5) < 1e-6);
        }
    CHECK_EQ (moved, 1);
}
