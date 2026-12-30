#include "Layout.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <map>

namespace ans
{

HeadKind headKind (const std::string& n)
{
    if (n.rfind ("notehead", 0) != 0) return HeadKind::None;
    if (n.find ("Parenthes") != std::string::npos || n.find ("Null") != std::string::npos
        || n.find ("Cluster") != std::string::npos || n.find ("Bracket") != std::string::npos)
        return HeadKind::None;
    if (n == "noteheadSlashHorizontalEnds" || n == "noteheadSlashVerticalEnds") return HeadKind::Black;
    if (n.find ("DoubleWhole") != std::string::npos) return HeadKind::Breve;
    if (n.find ("Whole") != std::string::npos) return HeadKind::Whole;
    if (n.find ("Half") != std::string::npos) return HeadKind::Half;
    if (n.find ("Black") != std::string::npos || n == "noteheadCircleX" || n == "noteheadXOrnate") return HeadKind::Black;
    return HeadKind::None;
}

namespace
{
struct Line
{
    double y, x0, x1;
    std::vector<int> parts;   // segment indices
    double thickness = 0;     // the thinnest piece
};

double overlap (const Line& a, const Line& b)
{
    return std::min (a.x1, b.x1) - std::max (a.x0, b.x0);
}

// Lines of one staff run side by side, much the same length.
bool alongside (const Line& a, const Line& b)
{
    const double la = a.x1 - a.x0, lb = b.x1 - b.x0;
    return overlap (a, b) >= 0.8 * std::min (la, lb) && std::min (la, lb) >= 0.5 * std::max (la, lb);
}

std::vector<Line> horizontalLines (const PageInk& page)
{
    std::vector<Line> raw;
    for (size_t i = 0; i < page.segments.size(); ++i)
    {
        const auto& s = page.segments[i];
        // A dashed line is never a staff line: a long "cresc. - - -" or 8va is
        // the staff's own length and would make a staff of five of them.
        if (s.dashed || ! s.horizontal (0.005) || s.thickness > 3.0 || s.length() < 2.0) continue;
        raw.push_back ({ (s.a.y + s.b.y) * 0.5, s.minX(), s.maxX(), { static_cast<int> (i) }, s.thickness });
    }
    std::sort (raw.begin(), raw.end(), [] (const Line& a, const Line& b) {
        if (std::abs (a.y - b.y) > 0.15) return a.y < b.y;
        return a.x0 < b.x0;
    });
    // Join pieces of one line (MuseScore draws a staff line bar by bar).
    std::vector<Line> merged;
    for (const auto& l : raw)
    {
        bool joined = false;
        for (size_t k = merged.size(); k-- > 0;)
        {
            auto& m = merged[k];
            if (l.y - m.y > 0.15) break;
            if (std::abs (l.y - m.y) <= 0.15 && l.x0 <= m.x1 + 1.5 && l.x1 >= m.x0 - 1.5)
            {
                m.x0 = std::min (m.x0, l.x0);
                m.x1 = std::max (m.x1, l.x1);
                m.parts.push_back (l.parts.front());
                m.thickness = std::min (m.thickness, l.thickness);
                joined = true;
                break;
            }
        }
        if (! joined) merged.push_back (l);
    }
    std::sort (merged.begin(), merged.end(), [] (const Line& a, const Line& b) { return a.y < b.y; });
    return merged;
}

std::vector<Staff> findStaves (const PageInk& page, std::vector<int>& lineSegments)
{
    std::vector<Line> lines;
    for (auto& l : horizontalLines (page))
        if (l.x1 - l.x0 >= 30.0) lines.push_back (l);

    // Every five evenly spaced lines, then the tightest first: a line under
    // the words can fall evenly with lines of the staves around it, and would
    // take them from their own.
    struct Five { double gap; int size; std::array<size_t, 5> at; };
    std::vector<Five> fives;
    for (size_t i = 0; i < lines.size(); ++i)
    {
        for (size_t k = i + 1; k < lines.size(); ++k)
        {
            const double gap = lines[k].y - lines[i].y;
            if (gap < 1.5) continue;
            if (gap > 25.0) break;
            if (! alongside (lines[i], lines[k])) continue;
            if (lines[i].thickness > 0.3 * gap || lines[k].thickness > 0.3 * gap) continue;

            std::array<size_t, 5> found { i, k, 0, 0, 0 };
            bool ok = true;
            for (int n = 2; n < 5 && ok; ++n)
            {
                const double want = lines[i].y + gap * n;
                ok = false;
                for (size_t j = k + 1; j < lines.size(); ++j)
                {
                    if (lines[j].y > want + gap * 0.15) break;
                    if (std::abs (lines[j].y - want) <= gap * 0.15
                        && alongside (lines[i], lines[j]) && lines[j].thickness <= 0.3 * gap)
                    {
                        found[n] = j;
                        ok = true;
                        break;
                    }
                }
            }
            if (! ok) continue;

            // The ledger lines of a run of very high or low notes, side by
            // side: short pieces with gaps between, where a staff's lines run on.
            auto isLedgers = [&] (const Line& l) {
                double longest = 0, covered = 0;
                for (int seg : l.parts)
                {
                    const double length = page.segments[static_cast<size_t> (seg)].length();
                    longest = std::max (longest, length);
                    covered += length;
                }
                return longest < 4.0 * gap && covered < 0.95 * (l.x1 - l.x0);
            };
            if (std::any_of (std::begin (found), std::end (found), [&] (size_t n) { return isLedgers (lines[n]); })) continue;
            fives.push_back ({ (lines[found[4]].y - lines[i].y) / 4.0, 0, found });
        }
    }
    std::stable_sort (fives.begin(), fives.end(), [] (const Five& a, const Five& b) { return a.gap < b.gap; });
    for (size_t n = 0, first = 0; n < fives.size(); ++n)   // much the same gap: one size of staff
    {
        if (fives[n].gap > fives[first].gap * 1.15) { first = n; fives[n].size = fives[n - 1].size + 1; }
        else if (n > 0) fives[n].size = fives[n - 1].size;
    }
    std::stable_sort (fives.begin(), fives.end(), [] (const Five& a, const Five& b) { return a.size != b.size ? a.size < b.size : a.at < b.at; });

    std::vector<bool> used (lines.size(), false);
    std::vector<Staff> staves;
    double widest = 0, itsSpace = 0;
    for (const auto& five : fives)
    {
        if (std::any_of (five.at.begin(), five.at.end(), [&] (size_t n) { return used[n]; })) continue;
        Staff s;
        s.page = page.number;
        s.x0 = 1e9; s.x1 = -1e9;
        for (size_t n = 0; n < 5; ++n)
        {
            const auto& l = lines[five.at[n]];
            s.lines[n] = l.y;
            s.x0 = std::min (s.x0, l.x0);
            s.x1 = std::max (s.x1, l.x1);
        }
        s.space = (s.lines[4] - s.lines[0]) / 4.0;
        // Five verses held on, a line under each: short, and further apart
        // than the lines of any staff here.
        if (s.space > 1.3 * itsSpace && s.x1 - s.x0 < 0.7 * widest) continue;
        if (s.x1 - s.x0 > widest) { widest = s.x1 - s.x0; itsSpace = s.space; }
        // Only the thin pieces are staff line: a beam can lie right on a line.
        for (size_t n : five.at)
        {
            used[n] = true;
            for (int seg : lines[n].parts)
                if (page.segments[static_cast<size_t> (seg)].thickness <= 0.3 * s.space) lineSegments.push_back (seg);
        }
        staves.push_back (s);
    }
    std::sort (staves.begin(), staves.end(), [] (const Staff& a, const Staff& b) { return a.top() < b.top(); });
    return staves;
}

bool joined (const PageInk& page, const Staff& a, const Staff& b)
{
    const double sp = a.space;
    const double left = std::min (a.x0, b.x0) - 6.0 * sp;
    const double right = std::max (a.x1, b.x1) + sp;
    for (const auto& s : page.segments)
    {
        if (! s.vertical (0.05)) continue;
        if (s.minX() < left || s.maxX() > right) continue;
        if (s.minY() <= a.bottom() + 0.3 * sp && s.maxY() >= b.top() - 0.3 * sp) return true;
    }
    for (const auto& g : page.glyphs)
    {
        if (g.name != "brace" && g.name != "bracket" && g.name != "bracketTop" && g.name != "bracketBottom") continue;
        if (g.box.x0 < left || g.box.x1 > a.x0 + sp) continue;
        if (g.box.y0 <= a.bottom() && g.box.y1 >= b.top()) return true;
    }
    for (const auto& sh : page.shapes)
    {
        if (sh.box.x0 < left || sh.box.x1 > a.x0 + sp) continue;
        if (sh.box.y0 <= a.bottom() && sh.box.y1 >= b.top()) return true;
    }
    return false;
}

bool braced (const PageInk& page, const Staff& a, const Staff& b)
{
    const double sp = a.space;
    for (const auto& g : page.glyphs)
    {
        if (g.name != "brace") continue;
        if (g.box.x1 > a.x0 + sp || g.box.x0 < a.x0 - 6 * sp) continue;
        if (g.box.y0 <= a.middle() && g.box.y1 >= b.middle()) return true;
    }
    // A brace drawn as an outline: tall, narrow, curved, left of the staves.
    for (const auto& sh : page.shapes)
    {
        if (sh.box.x1 > a.x0 + 0.5 * sp || sh.box.x0 < a.x0 - 6 * sp) continue;
        if (sh.box.width() > 2.5 * sp) continue;
        if (sh.box.y0 <= a.middle() && sh.box.y1 >= b.middle() && sh.commands >= 8) return true;
    }
    return false;
}

// A notehead touching a vertical stroke at one of its ends makes it a stem.
bool touchesNotehead (const PageInk& page, const Segment& s, double sp)
{
    const double x = (s.a.x + s.b.x) * 0.5;
    for (const auto& g : page.glyphs)
    {
        if (headKind (g.name) == HeadKind::None) continue;
        if (x < g.box.x0 - 0.15 * sp || x > g.box.x1 + 0.15 * sp) continue;
        if (std::abs (g.origin.y - s.minY()) <= 0.6 * sp || std::abs (g.origin.y - s.maxY()) <= 0.6 * sp) return true;
    }
    return false;
}

struct BarStroke
{
    double x, thickness;
    bool dashed;
    int segment;
};

std::vector<BarColumn> columnsFor (const PageInk& page, const std::vector<Staff>& staves, const System& sys,
                                   std::vector<int>& barlineSegments)
{
    // Strokes that span whole staves, per staff.
    std::vector<std::vector<BarStroke>> perStaff (sys.staves.size());
    const Staff& first = staves[static_cast<size_t> (sys.staves.front())];
    const Staff& last = staves[static_cast<size_t> (sys.staves.back())];
    double sp = 0, widest = 0;   // by its full-width staves: an "or..." above can be smaller
    for (int si : sys.staves)
    {
        const auto& st = staves[static_cast<size_t> (si)];
        if (st.x1 - st.x0 > widest + 1.0) { widest = st.x1 - st.x0; sp = st.space; }
    }

    // Both between the same two staves.
    auto sameGap = [&] (double y0, double y1) {
        for (size_t k = 0; k + 1 < sys.staves.size(); ++k)
            if (y0 >= staves[static_cast<size_t> (sys.staves[k])].bottom() - 0.3 * sp && y1 <= staves[static_cast<size_t> (sys.staves[k + 1])].top() + 0.3 * sp)
                return true;
        return false;
    };

    // Upright strokes, with pieces of one line joined (a barline can be
    // drawn in parts, and is broken off where a word or a dynamic between two
    // staves crosses it).
    struct Upright { Segment seg; std::vector<int> parts; };
    std::vector<Upright> uprights;
    {
        std::vector<int> order;
        for (size_t i = 0; i < page.segments.size(); ++i)
            if (page.segments[i].vertical (0.03) && page.segments[i].thickness <= 1.2 * sp) order.push_back (static_cast<int> (i));
        std::sort (order.begin(), order.end(), [&] (int a, int b) {
            const auto& p = page.segments[static_cast<size_t> (a)];
            const auto& q = page.segments[static_cast<size_t> (b)];
            if (std::abs (p.a.x - q.a.x) > 0.15) return p.a.x < q.a.x;
            return p.minY() < q.minY();
        });
        for (int i : order)
        {
            const auto& s = page.segments[static_cast<size_t> (i)];
            if (! uprights.empty())
            {
                auto& u = uprights.back();
                if (std::abs (u.seg.a.x - s.a.x) <= 0.15 && std::abs (u.seg.thickness - s.thickness) <= 0.15
                    && (s.minY() <= u.seg.maxY() + 0.5 || sameGap (u.seg.maxY(), s.minY())) && s.maxY() > u.seg.maxY())
                {
                    u.seg.b.y = s.maxY();
                    u.parts.push_back (i);
                    continue;
                }
            }
            Segment seg = s;
            seg.a = { s.a.x, s.minY() };
            seg.b = { s.b.x, s.maxY() };
            uprights.push_back ({ seg, { i } });
        }
        // Every piece is also a candidate on its own.
        std::vector<Upright> singles;
        for (const auto& u : uprights)
            if (u.parts.size() > 1)
                for (int i : u.parts)
                {
                    const auto& s = page.segments[static_cast<size_t> (i)];
                    Segment seg = s;
                    seg.a = { s.a.x, s.minY() };
                    seg.b = { s.b.x, s.maxY() };
                    singles.push_back ({ seg, { i } });
                }
        uprights.insert (uprights.end(), singles.begin(), singles.end());
    }

    for (const auto& up : uprights)
    {
        const auto& s = up.seg;
        if (s.minY() < first.top() - 0.3 * sp || s.maxY() > last.bottom() + 0.3 * sp) continue;
        const double x = (s.a.x + s.b.x) * 0.5;
        if (x < sys.x0 - 0.6 * sp || x > sys.x1 + 0.6 * sp) continue;

        bool topOk = false, bottomOk = false;
        for (int si : sys.staves)
        {
            const auto& st = staves[static_cast<size_t> (si)];
            topOk = topOk || std::abs (s.minY() - st.top()) <= 0.3 * sp;
            bottomOk = bottomOk || std::abs (s.maxY() - st.bottom()) <= 0.3 * sp;
        }
        if (! topOk || ! bottomOk) continue;
        bool stem = false;
        for (int part : up.parts) stem = stem || touchesNotehead (page, page.segments[static_cast<size_t> (part)], sp);
        if (stem) continue;

        bool any = false;
        for (size_t k = 0; k < sys.staves.size(); ++k)
        {
            const auto& st = staves[static_cast<size_t> (sys.staves[k])];
            if (s.minY() <= st.top() + 0.3 * sp && s.maxY() >= st.bottom() - 0.3 * sp)
            {
                perStaff[k].push_back ({ x, s.thickness, s.dashed, up.parts.front() });
                any = true;
            }
        }
        if (any)
            for (int part : up.parts) barlineSegments.push_back (part);
    }

    // Strokes close together are one barline (thin-thick, thin-thin...).
    struct Col { double x0, x1; std::vector<BarStroke> strokes; int staves = 0; };
    std::vector<Col> cols;
    for (auto& list : perStaff)
    {
        std::sort (list.begin(), list.end(), [] (const BarStroke& a, const BarStroke& b) { return a.x < b.x; });
        std::vector<Col> here;
        for (const auto& st : list)
        {
            if (! here.empty() && st.x - here.back().x1 <= 0.15 * sp)
            {
                // One line seen twice: whole and in its pieces, or drawn twice over.
                auto& same = here.back().strokes.back();
                same.thickness = std::max (same.thickness, st.thickness);
                same.dashed = same.dashed || st.dashed;
            }
            else if (! here.empty() && st.x - here.back().x1 <= 1.2 * sp)
            {
                here.back().x1 = st.x;
                here.back().strokes.push_back (st);
            }
            else
                here.push_back ({ st.x, st.x, { st }, 1 });
        }
        for (auto& h : here)
        {
            bool merged = false;
            for (auto& c : cols)
                if (std::abs (c.x0 - h.x0) <= 0.8 * sp && std::abs (c.x1 - h.x1) <= 0.8 * sp)
                {
                    ++c.staves;
                    if (h.strokes.size() > c.strokes.size()) c.strokes = h.strokes;
                    merged = true;
                    break;
                }
            if (! merged) cols.push_back (h);
        }
    }

    double thin = 1e9;
    for (auto& c : cols)
        for (auto& s : c.strokes) thin = std::min (thin, s.thickness);

    std::vector<BarColumn> out;
    const int need = static_cast<int> ((sys.staves.size() + 1) / 2);
    for (auto& c : cols)
    {
        if (c.staves < need) continue;
        // The line that opens the system is not a barline between bars.
        if (c.x0 <= sys.x0 + 0.5 * sp) continue;

        BarColumn b;
        b.x0 = c.x0 - c.strokes.front().thickness * 0.5;
        b.x1 = c.x1 + c.strokes.back().thickness * 0.5;
        std::vector<bool> heavy;
        bool dashed = false;
        for (auto& s : c.strokes)
        {
            heavy.push_back (s.thickness > thin * 1.8 && s.thickness > 0.25 * sp);
            dashed = dashed || s.dashed;
        }
        if (dashed) b.style = BarStyle::Dashed;
        else if (heavy.size() == 1) b.style = heavy[0] ? BarStyle::Heavy : BarStyle::Regular;
        else if (heavy.size() == 2)
        {
            if (! heavy[0] && ! heavy[1]) b.style = BarStyle::LightLight;
            else if (! heavy[0] && heavy[1]) b.style = BarStyle::LightHeavy;
            else if (heavy[0] && ! heavy[1]) b.style = BarStyle::HeavyLight;
            else b.style = BarStyle::Heavy;
        }
        else
            b.style = BarStyle::LightHeavy; // thin-thick-thin: a repeat both ways; dots decide

        // Repeat dots: two dots either side of the middle line, beside the strokes.
        for (const auto& g : page.glyphs)
        {
            if (g.name != "repeatDot" && g.name != "augmentationDot" && g.name != "repeatDots") continue;
            const double gx = g.box.cx();
            if (gx < b.x0 - 1.6 * sp || gx > b.x1 + 1.6 * sp) continue;
            bool inStaff = false;
            for (int si : sys.staves)
            {
                const auto& st = staves[static_cast<size_t> (si)];
                const double step = st.stepAt (g.box.cy());
                inStaff = inStaff || (step > 2.0 && step < 6.0 && g.box.cy() > st.top() && g.box.cy() < st.bottom());
            }
            if (! inStaff) continue;
            if (gx < b.x0) b.dotsBefore = true;
            else if (gx > b.x1) b.dotsAfter = true;
        }
        out.push_back (b);
    }
    std::sort (out.begin(), out.end(), [] (const BarColumn& a, const BarColumn& b) { return a.x0 < b.x0; });
    return out;
}
} // namespace

bool opensWithClef (const PageInk& page, const Staff& s)
{
    const double sp = s.space;
    return std::any_of (page.glyphs.begin(), page.glyphs.end(), [&] (const Glyph& g) {
        return (g.name.rfind ("gClef", 0) == 0 || g.name.rfind ("fClef", 0) == 0 || g.name.rfind ("cClef", 0) == 0 || g.name.find ("ClefPerc") != std::string::npos)
            && g.box.x0 > s.x0 - sp && g.box.x0 < s.x0 + 8 * sp && g.origin.y > s.top() - sp && g.origin.y < s.bottom() + sp;
    });
}

// A staff printed over some of a system's bars only - an "or..." above the
// voice - is joined to it by nothing but its place: it lies within the
// system's width, has no clef of its own, and its barlines and at least one
// of its ends stand at the system's barlines.
bool cutawayOf (const PageInk& page, const std::vector<Staff>& staves, const System& small, const System& sys)
{
    if (small.staves.size() != 1) return false;
    const auto& s = staves[static_cast<size_t> (small.staves.front())];
    const double sp = s.space;
    if (s.x0 < sys.x0 - 0.5 * sp || s.x1 > sys.x1 + 0.5 * sp || s.x1 - s.x0 > sys.x1 - sys.x0 - 4.0 * sp) return false;
    if (opensWithClef (page, s)) return false;
    auto atBarline = [&] (double x) {
        if (std::abs (x - sys.x0) <= sp) return true;
        return std::any_of (sys.bars.begin(), sys.bars.end(), [&] (const BarColumn& b) { return x >= b.x0 - sp && x <= b.x1 + sp; });
    };
    for (const auto& b : small.bars) if (! atBarline (b.x())) return false;
    return ! sys.bars.empty() && (atBarline (s.x0) || atBarline (s.x1));
}

// A voice above a piano with no line drawn down their left: two rows of
// staves as wide as each other whose barlines all stand at the same places.
// Two systems one below the other can chance to agree there, so it takes
// two barlines before the last, and staves that are not alike (the piano's
// braced, the voice's not).
bool sameBarlines (const System& a, const System& b)
{
    if (a.bars.size() < 3 || a.bars.size() != b.bars.size()) return false;
    if (a.staves.size() != 1 || b.staves.size() != 2 || b.parts != 1) return false;
    if (std::abs (a.x0 - b.x0) > 0.3 || std::abs (a.x1 - b.x1) > 0.3) return false;
    for (size_t i = 0; i < a.bars.size(); ++i)
        if (std::abs (a.bars[i].x() - b.bars[i].x()) > 0.1) return false;
    return true;
}

PageLayout findLayout (const PageInk& page)
{
    PageLayout out;
    out.staves = findStaves (page, out.staffLineSegments);
    const auto& staves = out.staves;
    auto staffAt = [&] (int i) -> const Staff& { return staves[static_cast<size_t> (i)]; };

    // Which staves belong together: each with the nearest above it that it
    // stands under, when something joins them. (Two systems can stand side
    // by side: a last verse after the repeat.)
    std::vector<std::vector<int>> groups;
    std::vector<size_t> groupOf (staves.size(), 0);
    for (size_t i = 0; i < staves.size(); ++i)
    {
        int above = -1;
        for (size_t j = i; j-- > 0 && above < 0;)
            if (std::min (staves[i].x1, staves[j].x1) - std::max (staves[i].x0, staves[j].x0) > 0 && staves[j].bottom() < staves[i].top())
                above = static_cast<int> (j);
        if (above >= 0 && groups[groupOf[static_cast<size_t> (above)]].back() == above && joined (page, staffAt (above), staves[i]))
            groupOf[i] = groupOf[static_cast<size_t> (above)];
        else
        {
            groupOf[i] = groups.size();
            groups.emplace_back();
        }
        groups[groupOf[i]].push_back (static_cast<int> (i));
    }

    auto describe = [&] (const std::vector<int>& members, std::vector<int>& barlines) {
        System sys;
        sys.page = page.number;
        sys.staves = members;
        sys.x0 = 1e9; sys.x1 = -1e9;
        for (int si : members)
        {
            sys.x0 = std::min (sys.x0, staffAt (si).x0);
            sys.x1 = std::max (sys.x1, staffAt (si).x1);
        }
        int part = 0;
        for (size_t k = 0; k < members.size(); ++k)
        {
            if (k > 0 && ! braced (page, staffAt (members[k - 1]), staffAt (members[k]))) ++part;
            sys.partOfStaff.push_back (part);
        }
        sys.parts = part + 1;
        for (int si : members)
            sys.cutaway.push_back (staffAt (si).x1 - staffAt (si).x0 < sys.x1 - sys.x0 - 4.0 * staffAt (si).space && ! opensWithClef (page, staffAt (si)));
        sys.bars = columnsFor (page, staves, sys, barlines);
        return sys;
    };

    std::vector<System> systems;
    for (const auto& g : groups)
    {
        std::vector<int> unused;
        systems.push_back (describe (g, unused));
    }

    // Down the page, and across where two stand side by side.
    auto topOf = [&] (const System& s) { return staffAt (s.staves.front()).top(); };
    auto bottomOf = [&] (const System& s) { return staffAt (s.staves.back()).bottom(); };
    for (size_t i = 1; i < systems.size(); ++i)
        for (size_t k = i; k > 0; --k)
        {
            const auto& a = systems[k - 1];
            const auto& b = systems[k];
            if (! (b.x1 <= a.x0 && topOf (b) < bottomOf (a) && topOf (a) < bottomOf (b))) break;
            std::swap (systems[k - 1], systems[k]);
        }

    // Staves that belong to a system though nothing joins them to it.
    for (size_t i = 0; i + 1 < systems.size();)
    {
        auto& a = systems[i];
        auto& b = systems[i + 1];
        const bool above = cutawayOf (page, staves, a, b);
        bool below = ! above && cutawayOf (page, staves, b, a);
        // Between two systems it could belong to either: it is the nearer one's.
        if (below && i + 2 < systems.size() && cutawayOf (page, staves, b, systems[i + 2])
            && topOf (systems[i + 2]) - bottomOf (b) < topOf (b) - bottomOf (a))
            below = false;
        if (! above && ! below && ! sameBarlines (a, b)) { ++i; continue; }
        auto members = a.staves;
        members.insert (members.end(), b.staves.begin(), b.staves.end());
        std::vector<int> unused;
        a = describe (members, unused);
        systems.erase (systems.begin() + static_cast<std::ptrdiff_t> (i) + 1);
    }

    for (auto& sys : systems)
    {
        sys = describe (sys.staves, out.barlineSegments);
        for (size_t k = 0; k < sys.staves.size(); ++k)
        {
            auto& st = out.staves[static_cast<size_t> (sys.staves[k])];
            st.system = static_cast<int> (out.systems.size());
            st.indexInSystem = static_cast<int> (k);
        }
        out.systems.push_back (sys);
    }
    return out;
}

} // namespace ans
