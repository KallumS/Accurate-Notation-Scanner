#include "Midi.h"
#include "Reader.h"

#include "Instruments.h"

#include "Layout.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <functional>
#include <map>
#include <numeric>
#include <optional>
#include <set>

namespace ans
{

namespace
{
// ===========================================================================
// What the glyph names mean

int restType (const std::string& n)
{
    static const std::map<std::string, int> t = {
        { "restMaxima", -3 }, { "restLonga", -2 }, { "restDoubleWhole", -1 }, { "restDoubleWholeLegerLine", -1 },
        { "restWhole", 0 }, { "restWholeLegerLine", 0 }, { "restHalf", 1 }, { "restHalfLegerLine", 1 },
        { "restQuarter", 2 }, { "restQuarterOld", 2 }, { "restQuarterZ", 2 },
        { "rest8th", 3 }, { "rest16th", 4 }, { "rest32nd", 5 }, { "rest64th", 6 }, { "rest128th", 7 },
        { "rest256th", 8 }, { "rest512th", 9 }, { "rest1024th", 10 } };
    const auto it = t.find (n);
    return it == t.end() ? 99 : it->second;
}

int flagCount (const std::string& n)
{
    static const std::map<std::string, int> t = {
        { "flag8thUp", 1 }, { "flag8thDown", 1 }, { "flag16thUp", 2 }, { "flag16thDown", 2 },
        { "flag32ndUp", 3 }, { "flag32ndDown", 3 }, { "flag64thUp", 4 }, { "flag64thDown", 4 },
        { "flag128thUp", 5 }, { "flag128thDown", 5 }, { "flag256thUp", 6 }, { "flag256thDown", 6 },
        { "flag512thUp", 7 }, { "flag512thDown", 7 }, { "flag1024thUp", 8 }, { "flag1024thDown", 8 } };
    const auto it = t.find (n);
    return it == t.end() ? 0 : it->second;
}

int accidentalValue (const std::string& n)
{
    if (n == "accidentalFlat" || n == "accidentalNaturalFlat") return -1;      // after a double flat, by the old custom (0036)
    if (n == "accidentalNatural") return 0;
    if (n == "accidentalSharp" || n == "accidentalNaturalSharp") return 1;
    if (n == "accidentalDoubleSharp" || n == "accidentalSharpSharp") return 2;
    if (n == "accidentalDoubleFlat") return -2;
    return 99;
}

int timeDigit (const std::string& n)
{
    if (n.size() == 8 && n.rfind ("timeSig", 0) == 0 && n[7] >= '0' && n[7] <= '9') return n[7] - '0';
    return -1;
}

int tupletDigit (const std::string& n)
{
    if (n.size() == 7 && n.rfind ("tuplet", 0) == 0 && n[6] >= '0' && n[6] <= '9') return n[6] - '0';
    return -1;
}

bool isClefName (const std::string& n)
{
    return n.find ("Clef") != std::string::npos && n.find ("TabClef") == std::string::npos
        && (n.rfind ("gClef", 0) == 0 || n.rfind ("fClef", 0) == 0 || n.rfind ("cClef", 0) == 0
            || n.rfind ("unpitchedPercussionClef", 0) == 0);
}

// The clef a glyph shows, given the staff step its origin sits on.
Clef clefFor (const std::string& n, double step)
{
    Clef c;
    c.line = static_cast<int> (std::lround (step / 2.0)) + 1;
    if (n.rfind ("gClef", 0) == 0) c.sign = ClefSign::G;
    else if (n.rfind ("fClef", 0) == 0) c.sign = ClefSign::F;
    else if (n.rfind ("cClef", 0) == 0) c.sign = ClefSign::C;
    else { c.sign = ClefSign::Percussion; c.line = 3; }
    if (n.find ("Parens") != std::string::npos) c.octave = 0;       // the "8" in brackets: an octave lower if one likes (0031)
    else if (n.find ("8vb") != std::string::npos) c.octave = -1;
    else if (n.find ("8va") != std::string::npos) c.octave = 1;
    else if (n.find ("15mb") != std::string::npos) c.octave = -2;
    else if (n.find ("15ma") != std::string::npos) c.octave = 2;
    return c;
}

// Diatonic number (octave * 7 + step) of the bottom line under a clef.
int bottomLineDiatonic (const Clef& c)
{
    int ref = 32, refStep = (c.line - 1) * 2;          // G4 on the clef's line
    if (c.sign == ClefSign::F) ref = 24;                // F3
    else if (c.sign == ClefSign::C) ref = 28;           // C4
    else if (c.sign == ClefSign::Percussion) { ref = 32; refStep = 2; } // read as a treble clef
    return ref - refStep + 7 * c.octave;
}

std::string articulationFor (const std::string& n)
{
    auto has = [&] (const char* s) { return n.find (s) != std::string::npos; };
    if (n.rfind ("fermata", 0) == 0) return has ("Below") ? "fermata:inverted" : "fermata:upright";
    if (n.rfind ("artic", 0) == 0)
    {
        if (has ("TenutoStaccato")) return "articulations:detached-legato";
        if (has ("AccentStaccato")) return "articulations:accent+staccato";
        if (has ("TenutoAccent")) return "articulations:accent+tenuto";
        if (has ("MarcatoStaccato")) return "articulations:strong-accent+staccato";
        if (has ("Staccatissimo")) return "articulations:staccatissimo";
        if (has ("Staccato")) return "articulations:staccato";
        if (has ("SoftAccent")) return "articulations:soft-accent";
        if (has ("Accent")) return "articulations:accent";
        if (has ("Tenuto")) return "articulations:tenuto";
        if (has ("Marcato")) return "articulations:strong-accent";
        if (has ("Stress")) return "articulations:stress";
        return {};
    }
    if (n == "ornamentTrill") return "ornaments:trill-mark";
    if (n == "ornamentTurn") return "ornaments:turn";
    if (n == "ornamentTurnInverted") return "ornaments:inverted-turn";
    if (n == "ornamentMordent") return "ornaments:mordent";
    if (n == "ornamentShortTrill") return "ornaments:inverted-mordent";
    if (n == "stringsUpBow") return "technical:up-bow";
    if (n == "stringsDownBow") return "technical:down-bow";
    if (n == "stringsHarmonic") return "technical:harmonic";
    if (n == "breathMarkComma") return "articulations:breath-mark";
    if (n == "caesura" || n == "caesuraCurved") return "articulations:caesura";
    return {};
}

std::string dynamicLetters (const std::string& n)
{
    static const std::map<std::string, std::string> t = {
        { "dynamicPiano", "p" }, { "dynamicMezzo", "m" }, { "dynamicForte", "f" }, { "dynamicRinforzando", "r" },
        { "dynamicSforzando", "s" }, { "dynamicZ", "z" }, { "dynamicNiente", "n" },
        { "dynamicPPPPPP", "pppppp" }, { "dynamicPPPPP", "ppppp" }, { "dynamicPPPP", "pppp" }, { "dynamicPPP", "ppp" },
        { "dynamicPP", "pp" }, { "dynamicMP", "mp" }, { "dynamicMF", "mf" }, { "dynamicPF", "pf" },
        { "dynamicFF", "ff" }, { "dynamicFFF", "fff" }, { "dynamicFFFF", "ffff" }, { "dynamicFFFFF", "fffff" },
        { "dynamicFFFFFF", "ffffff" }, { "dynamicFortePiano", "fp" }, { "dynamicForzando", "fz" },
        { "dynamicSforzando1", "sf" }, { "dynamicSforzandoPiano", "sfp" }, { "dynamicSforzandoPianissimo", "sfpp" },
        { "dynamicSforzato", "sfz" }, { "dynamicSforzatoPiano", "sfzp" }, { "dynamicSforzatoFF", "sffz" },
        { "dynamicRinforzando1", "rf" }, { "dynamicRinforzando2", "rfz" } };
    const auto it = t.find (n);
    return it == t.end() ? std::string() : it->second;
}

bool isKnownDynamic (const std::string& s)
{
    static const std::set<std::string> ok = { "p", "pp", "ppp", "pppp", "ppppp", "pppppp", "f", "ff", "fff", "ffff",
        "fffff", "ffffff", "mp", "mf", "sf", "sfp", "sfpp", "fp", "rf", "rfz", "sfz", "sffz", "fz", "n", "pf", "sfzp" };
    return ok.count (s) > 0;
}

Fraction baseDuration (int type)
{
    if (type >= 0) return Fraction (4, 1LL << type);
    return Fraction (4LL << (-type), 1);
}

Fraction dotted (Fraction base, int dots)
{
    Fraction total = base, add = base;
    for (int i = 0; i < dots; ++i) { add = add / Fraction (2); total += add; }
    return total;
}

// ===========================================================================
// Pieces of a page, put together

struct Head
{
    int glyph = -1;
    double x0 = 0, x1 = 0, y = 0;
    double step = 0;
    int line = 0;
    bool small = false;
    HeadKind kind = HeadKind::Black;
    std::string shape;
    int staff = -1;
    std::vector<int> stems;
};

struct Stem
{
    int segment = -1;
    double x = 0, y0 = 0, y1 = 0;
    int dir = 0;                         // 1 up, -1 down
    double freeY = 0;
    std::vector<int> heads;
    std::vector<std::vector<int>> levels; // beams, outermost first; each level may be several segments
    int flags = 0;
    bool slash = false;
    int staff = -1;
    int tremoloWith = -1;                // the other stem of a two-note tremolo
    int tremoloStrokes = 0;
    int ownStrokes = 0;                 // tremolo strokes across this stem alone
};

struct Item
{
    bool rest = false;
    std::vector<int> heads;
    int stem = -1;
    int glyph = -1;                     // a rest's glyph
    int staff = -1;
    double x = 0, x1 = 0, y0 = 0, y1 = 0;
    int type = 2;
    int dots = 0;
    bool small = false;
    bool slash = false;
    int dir = 0;
    Tuplet tuplet;
    std::vector<std::string> articulations;
    int bar = -1;                       // within its system
    int voice = 1;
    bool grace = false;
    bool measureRest = false;
    Fraction duration, offset;
    std::vector<Note> notes;
    std::vector<int> beams;
    std::vector<std::pair<int, bool>> slurs; // number, start?
    int tremolo = 0;                    // strokes of a two-note tremolo
    int tremoloType = 0;                // 2 its first note, 3 its second (Event's)
};

struct TieLink { int from = -1, to = -1; bool toNextSystem = false, fromLastSystem = false; bool shaped = false; int side = 0; };   // shaped: a whole curve, drawn exactly as a tie is; side: 1 above its notes, 2 below

// Something unsure in a bar, and the notes it is about (0018): none when it
// is about the bar as a whole.
struct Problem
{
    Issue::Level level;
    std::string text;
    std::vector<Box> at = {};
};

struct StaffBar
{
    std::vector<Event> events;
    std::vector<Direction> directions;
    std::vector<ClefChange> clefs;
    std::vector<double> clefX;           // where each clef change stands
    std::optional<int> key;
    std::optional<TimeSignature> time;
    Fraction content;
    bool hasNotes = false;
    bool settled = false;                // its timing was settled for the whole part (0017)
    int multiRest = 0;
    bool notShown = false;               // the staff is printed over other bars only
    Box box;
    int page = 0;
    std::vector<Problem> problems;
};

std::vector<Box> boxesOf (const std::vector<Note>& notes)
{
    std::vector<Box> out;
    for (const auto& n : notes) out.push_back (n.box);
    return out;
}

// A volta bracket over bars of one system.
struct VoltaRead
{
    int first = 0, last = 0;       // bars of the system
    std::string number, text;      // empty when it continues one from the system before
    bool closed = false;           // a hook down at its right end
    bool toEnd = false;            // runs on to the system's end, open
};

struct SystemRead
{
    int page = 0;
    int parts = 0;
    std::vector<int> partOfStaff;
    std::vector<std::vector<StaffBar>> staves;   // [staff in system][bar]
    int bars = 0;
    std::vector<Barline> leftBar, rightBar;      // per bar
    std::vector<bool> hasLeft;
    std::vector<std::string> staffNames;
    std::vector<Clef> openingClef;               // per staff
    std::vector<VoltaRead> voltas;
};

// What carries from one system to the next, per staff of a part.
struct StaffState
{
    Clef clef;
    bool clefKnown = false;
    int key = 0;
    TimeSignature time;
    bool timeKnown = false;
    struct OpenTie { int line; Pitch pitch; };
    std::vector<OpenTie> openTies;
    std::vector<OpenTie> openSlurTies;
    int openOctaves = 0;           // an 8va line running on from the system before
    bool lostOctaves = false;      // ... or a sign there whose line could not be followed
};

// ===========================================================================

class PageReader
{
public:
    std::vector<double> lyricsUnder (const System& sys) const;
    PageReader (const PageInk& p, const PageLayout& l) : page (p), layout (l) {}

    void prepare();
    SystemRead readSystem (int systemIndex, std::vector<StaffState>& state, const std::vector<int>& stateIndexOfStaff);

    const PageInk& page;
    const PageLayout& layout;

    std::vector<int> glyphStaff;
    std::vector<double> fullSize;        // per staff: the music font size of its ordinary notes
    std::vector<Head> heads;
    std::vector<Stem> stems;
    std::vector<int> beamSegs;
    std::vector<int> ledgerSegs;
    std::vector<bool> segmentTaken;
    std::vector<Item> items;
    std::vector<int> headItem;           // per head: its item (first)
    std::vector<bool> glyphUsed;
    std::vector<TieLink> ties;
    std::map<size_t, int> slurCurves;     // the curves read as slurs, and each one's number
    std::map<int, size_t> cutStartCurve, cutStopCurve;      // and which curve it is
    std::map<int, int> cutStart, cutStop;    // heads by a half of a curve cut by the line's end, and its side (0039)
    std::set<int> eitherCurve;            // heads joined by a curve whose place says tie and height slur, or the reverse
    int slurCounter = 0;

private:
    double spaceNear (double x, double y) const;
    int nearestStaff (double x, double y, bool restrictToX = true) const;
    int staffForHead (const Glyph& g) const;
    bool hasLedger (const Staff& s, int step, double x0, double x1) const;

    void findHeads();
    void findStems();
    void findBeams();
    void findFlags();
    void findTremolos();
    void joinStems();
    void buildItems();
    void findDots();
    void findTies();
    void findMovedTies (std::set<int>& used, std::vector<std::pair<int, int>>& tieCurve);
    void findCutTies (const std::set<int>& used);
    bool twoVoices (int head) const;
    bool besideIt (int a, int b) const;
    bool nextTo (int a, int b) const;
    bool graceTie (int a, int b, const Curve& cv, double sp, double away) const;
    int lengthFilled (const System& sys, double x0, double x1, Fraction shorter, Fraction longer) const;
    bool dottedBeats (const System& sys, int first, int end, int bar, Fraction length, std::map<int, Fraction>& at, bool& restsLeftOut);
    void restsBetweenStaves (const System& sys, const std::vector<TimeSignature>& startTime, const SystemRead& out, int bars);
    bool sameLineBetween (int a, int b) const;
    void findSlurs (const std::set<int>& tieCurves);
    void findArticulations();
    bool settleTiming (const System& sys, int first, int end, int bar, Fraction length, std::map<int, Fraction>& at) const;
    struct Dot { int staff; double x, y; };
    std::vector<Dot> firstDots;      // the dots beside notes, not those that follow another
    struct Broken { int breaks = 0, known = 0, answers = 0; std::map<int, int> dots; std::map<int, Tuplet> triplets; bool confirmed = true; };     // confirmed: something plain sounds with the triplets, or their notes are all equal. How many voices begin or stop inside the bar; columns whose beat another part tells
    Broken settleBroken (const System& sys, int first, int end, int bar, Fraction length, const std::vector<std::pair<double, Fraction>>& beats, std::map<int, Fraction>& at) const;
    int staffOfMark (const System& sys, const std::vector<double>& lyrics, double y) const;
    struct DynamicRead { int staff = 0; Box box; int bar = 0; Fraction offset; };   // a printed dynamic, and the note it is at
    void readHairpins (const System& sys, const std::function<int (double)>& barOf, const std::vector<DynamicRead>& dynamics,
                       const std::vector<double>& lyrics, SystemRead& out) const;
    void readOctaveLines (const System& sys, int k, const std::function<int (double)>& barOf, std::vector<StaffBar>& bars, StaffState& st) const;
};

double PageReader::spaceNear (double x, double y) const
{
    const int s = nearestStaff (x, y, false);
    return s >= 0 ? layout.staves[static_cast<size_t> (s)].space : 5.0;
}

int PageReader::nearestStaff (double x, double y, bool restrictToX) const
{
    int best = -1;
    double bestD = 1e18;
    for (size_t i = 0; i < layout.staves.size(); ++i)
    {
        const auto& s = layout.staves[i];
        if (restrictToX && (x < s.x0 - 5 * s.space || x > s.x1 + 3 * s.space)) continue;
        const double d = y < s.top() ? s.top() - y : (y > s.bottom() ? y - s.bottom() : 0.0);
        if (d < bestD) { bestD = d; best = static_cast<int> (i); }
    }
    return best;
}

bool PageReader::hasLedger (const Staff& s, int step, double x0, double x1) const
{
    const double y = s.yOfStep (step);
    for (int i : ledgerSegs)
    {
        const auto& seg = page.segments[static_cast<size_t> (i)];
        if (std::abs ((seg.a.y + seg.b.y) * 0.5 - y) > 0.25 * s.space) continue;
        if (seg.maxX() < x0 || seg.minX() > x1) continue;
        return true;
    }
    return false;
}

int PageReader::staffForHead (const Glyph& g) const
{
    const double y = g.origin.y, x = g.box.cx();
    int above = -1, below = -1;
    for (size_t i = 0; i < layout.staves.size(); ++i)
    {
        const auto& s = layout.staves[i];
        if (x < s.x0 - 5 * s.space || x > s.x1 + 3 * s.space) continue;
        if (y >= s.top() - 0.3 * s.space && y <= s.bottom() + 0.3 * s.space) return static_cast<int> (i);
        if (s.bottom() < y && (above < 0 || s.bottom() > layout.staves[static_cast<size_t> (above)].bottom())) above = static_cast<int> (i);
        if (s.top() > y && (below < 0 || s.top() < layout.staves[static_cast<size_t> (below)].top())) below = static_cast<int> (i);
    }
    if (above < 0) return below;
    if (below < 0) return above;
    const auto& A = layout.staves[static_cast<size_t> (above)];
    const auto& B = layout.staves[static_cast<size_t> (below)];
    const double dA = y - A.bottom(), dB = B.top() - y;
    const bool needA = A.stepAt (y) <= -1.5, needB = B.stepAt (y) >= 9.5;
    if (! needA && needB) return above;
    if (needA && ! needB) return below;
    // Also between two lines of music: a very low note can stand nearer the next one (0037).
    const bool ledA = hasLedger (A, -2, g.box.x0, g.box.x1);
    const bool ledB = hasLedger (B, 10, g.box.x0, g.box.x1);
    if (ledA && ! ledB) return above;
    if (ledB && ! ledA) return below;
    return dA <= dB ? above : below;
}

void PageReader::prepare()
{
    segmentTaken.assign (page.segments.size(), false);
    for (int i : layout.staffLineSegments) segmentTaken[static_cast<size_t> (i)] = true;
    for (int i : layout.barlineSegments) segmentTaken[static_cast<size_t> (i)] = true;

    // Ledger lines: short thin horizontal strokes on a line position outside a staff.
    for (size_t i = 0; i < page.segments.size(); ++i)
    {
        if (segmentTaken[i]) continue;
        const auto& s = page.segments[i];
        if (! s.horizontal (0.01)) continue;
        const double y = (s.a.y + s.b.y) * 0.5;
        const int st = nearestStaff (s.a.x, y);
        if (st < 0) continue;
        const auto& staff = layout.staves[static_cast<size_t> (st)];
        const double sp = staff.space;
        if (s.thickness > 0.45 * sp || s.length() < 0.6 * sp || s.length() > 5.0 * sp) continue;
        const double step = staff.stepAt (y);
        if (step > -1.0 && step < 9.0) continue;
        if (std::abs (step / 2.0 - std::round (step / 2.0)) > 0.12) continue;
        ledgerSegs.push_back (static_cast<int> (i));
        segmentTaken[i] = true;
    }

    glyphStaff.assign (page.glyphs.size(), -1);
    glyphUsed.assign (page.glyphs.size(), false);
    for (size_t i = 0; i < page.glyphs.size(); ++i)
    {
        const auto& g = page.glyphs[i];
        glyphStaff[i] = headKind (g.name) != HeadKind::None ? staffForHead (g) : nearestStaff (g.box.cx(), g.box.cy());
    }

    findHeads();
    findStems();
    findBeams();
    findFlags();
    findTremolos();
    joinStems();
    buildItems();
    findDots();
    findTies();
    findArticulations();
}

void PageReader::findHeads()
{
    // What full size is on each staff: the font size most of its noteheads
    // have, never more than a staff's standard (four spaces to the em). A
    // score set in a smaller music font throughout (LilyPond's fontSize)
    // has small notes that are not grace notes. With a fair share of its
    // heads at the standard size, the small ones are grace notes, however many;
    // but not a small line that stands over or under the other, beat for beat,
    // nor small notes spaced as widely as the others.
    fullSize.assign (layout.staves.size(), 0.0);
    {
        std::vector<std::map<long, int>> sizes (layout.staves.size());
        struct At { double x; bool standard; };
        std::vector<std::vector<At>> at (layout.staves.size());
        for (size_t i = 0; i < page.glyphs.size(); ++i)
            if (glyphStaff[i] >= 0 && headKind (page.glyphs[i].name) != HeadKind::None)
            {
                const auto s = static_cast<size_t> (glyphStaff[i]);
                ++sizes[s][std::lround (page.glyphs[i].size * 4)];
                at[s].push_back ({ page.glyphs[i].box.x0, page.glyphs[i].size > 0.9 * 4.0 * layout.staves[s].space });
            }
        for (size_t s = 0; s < layout.staves.size(); ++s)
        {
            const double standard = 4.0 * layout.staves[s].space;
            int most = 0, count = 0;
            long common = 0;
            for (const auto& [size, n] : sizes[s]) { count += n; if (n > most) { most = n; common = size; } }
            auto& row = at[s];
            int small = 0, beside = 0, close = 0;
            for (const auto& h : row)
            {
                if (h.standard) continue;
                ++small;
                close += std::any_of (row.begin(), row.end(), [&] (const At& o) { return o.x - h.x > 0.5 * layout.staves[s].space && o.x - h.x < 2.8 * layout.staves[s].space; }) ? 1 : 0;
                beside += std::any_of (row.begin(), row.end(), [&] (const At& o) { return o.standard && std::abs (o.x - h.x) < 0.5 * layout.staves[s].space; }) ? 1 : 0;
            }
            const int ordinary = count - small;
            const bool graces = ordinary * 5 >= count && beside * 4 < small && close * 2 >= small;
            fullSize[s] = count >= 8 && ! graces ? std::min (standard, common / 4.0) : standard;
        }
    }
    for (size_t i = 0; i < page.glyphs.size(); ++i)
    {
        const auto& g = page.glyphs[i];
        const auto kind = headKind (g.name);
        if (kind == HeadKind::None || glyphStaff[i] < 0) continue;
        // The same head drawn twice (a unison shared by two voices) is one head.
        bool twice = false;
        for (const auto& o : heads)
            twice = twice || (page.glyphs[static_cast<size_t> (o.glyph)].name == g.name
                              && std::abs (page.glyphs[static_cast<size_t> (o.glyph)].origin.x - g.origin.x) < 0.1
                              && std::abs (page.glyphs[static_cast<size_t> (o.glyph)].origin.y - g.origin.y) < 0.1);
        if (twice) { glyphUsed[i] = true; continue; }
        const auto& staff = layout.staves[static_cast<size_t> (glyphStaff[i])];
        Head h;
        h.glyph = static_cast<int> (i);
        h.x0 = g.box.x0;
        h.x1 = std::max (g.box.x1, g.box.x0 + g.advance * 0.9);
        h.y = g.origin.y;
        h.step = staff.stepAt (g.origin.y);
        h.line = static_cast<int> (std::lround (h.step));
        h.kind = kind;
        h.small = g.size < 0.8 * fullSize[static_cast<size_t> (glyphStaff[i])];
        h.staff = glyphStaff[i];
        if (g.name.find ("noteheadX") == 0) h.shape = "x";
        else if (g.name.find ("Diamond") != std::string::npos) h.shape = "diamond";
        else if (g.name.find ("Triangle") != std::string::npos) h.shape = "triangle";
        else if (g.name.find ("Slash") != std::string::npos) h.shape = "slash";
        heads.push_back (h);
        glyphUsed[i] = true;
    }

    // A sign on a high or low note can stand nearer the next staff: it goes
    // with the head it stands in front of.
    for (size_t i = 0; i < page.glyphs.size(); ++i)
    {
        const auto& g = page.glyphs[i];
        if (accidentalValue (g.name) == 99 || glyphStaff[i] < 0) continue;
        const double sp = layout.staves[static_cast<size_t> (glyphStaff[i])].space;
        int with = -1;
        double nearest = 3.0 * sp;
        bool own = false;
        for (const auto& h : heads)
        {
            const double gap = h.x0 - g.box.x1;
            if (gap < -0.3 * sp || gap > 3.0 * sp || std::abs (h.y - g.origin.y) > 0.25 * sp) continue;
            own = own || h.staff == glyphStaff[i];
            if (gap < nearest) { nearest = gap; with = h.staff; }
        }
        if (! own && with >= 0) glyphStaff[i] = with;
    }

    // Small heads that stand over or under ordinary ones in a bar are a second
    // line there (another verse, an easier version), and its notes take time.
    for (const auto& sys : layout.systems)
        for (size_t b = 0; b + 1 < sys.bars.size() + 2; ++b)
        {
            const double x0 = b == 0 ? sys.x0 - 1 : sys.bars[b - 1].x1, x1 = b < sys.bars.size() ? sys.bars[b].x0 : sys.x1 + 1;
            for (int si : sys.staves)
            {
                std::vector<Head*> little, ordinary;
                const auto& staff = layout.staves[static_cast<size_t> (si)];
                for (auto& h : heads)      // (small ones far off are signs in the words, "viio")
                    if (h.staff == si && ! (h.small && (h.y < staff.top() - 3 * staff.space || h.y > staff.bottom() + 3 * staff.space)) && h.x0 >= x0 && h.x0 < x1) (h.small ? little : ordinary).push_back (&h);
                const double sp = layout.staves[static_cast<size_t> (si)].space;
                const auto beside = std::count_if (little.begin(), little.end(), [&] (const Head* h) {
                    return std::any_of (ordinary.begin(), ordinary.end(), [&] (const Head* o) { return std::abs (o->x0 - h->x0) < 0.5 * sp; });
                });
                if (beside > 0 && beside * 3 >= static_cast<long> (little.size()))
                    for (auto* h : little) h->small = false;
            }
        }
}

void PageReader::findStems()
{
    for (size_t i = 0; i < page.segments.size(); ++i)
    {
        if (segmentTaken[i]) continue;
        const auto& s = page.segments[i];
        if (! s.vertical (0.05)) continue;
        const double x = (s.a.x + s.b.x) * 0.5;
        const double sp = spaceNear (x, s.minY());
        if (s.thickness > 0.4 * sp || s.length() < 0.9 * sp) continue;

        Stem st;
        st.segment = static_cast<int> (i);
        st.x = x; st.y0 = s.minY(); st.y1 = s.maxY();
        const double tol = 0.35 * sp + s.thickness * 0.5;
        std::vector<int> cand;
        for (size_t h = 0; h < heads.size(); ++h)
        {
            const auto& hd = heads[h];
            if (hd.kind == HeadKind::Whole || hd.kind == HeadKind::Breve) continue;   // no stem of its own: beside another voice's
            if (std::abs (x - hd.x1) > tol && std::abs (x - hd.x0) > tol) continue;
            if (hd.y < st.y0 - 0.6 * sp || hd.y > st.y1 + 0.6 * sp) continue;
            cand.push_back (static_cast<int> (h));
        }
        if (cand.empty()) continue;
        double dTop = 1e9, dBot = 1e9;
        for (int h : cand)
        {
            dTop = std::min (dTop, std::abs (heads[static_cast<size_t> (h)].y - st.y0));
            dBot = std::min (dBot, std::abs (heads[static_cast<size_t> (h)].y - st.y1));
        }
        if (std::min (dTop, dBot) > 0.7 * sp) continue;   // no head at either end: not a stem
        st.dir = dBot <= dTop ? 1 : -1;
        st.freeY = st.dir == 1 ? st.y0 : st.y1;
        bool small = true;
        for (int h : cand) small = small && heads[static_cast<size_t> (h)].small;
        const double minFromFree = (small ? 0.9 : 1.4) * sp;
        // Heads sit left of an up-stem and right of a down-stem. One on the
        // other side is only the displaced head of a second.
        std::vector<int> usual, other;
        for (int h : cand)
        {
            const auto& hd = heads[static_cast<size_t> (h)];
            if (std::abs (hd.y - st.freeY) < minFromFree) continue;
            const bool leftOfStem = std::abs (x - hd.x1) <= std::abs (x - hd.x0);
            ((leftOfStem == (st.dir == 1)) ? usual : other).push_back (h);
        }
        st.heads = usual;
        for (int h : other)
        {
            bool second = false;
            for (int u : usual)
                second = second || (heads[static_cast<size_t> (u)].staff == heads[static_cast<size_t> (h)].staff
                                    && std::abs (heads[static_cast<size_t> (u)].line - heads[static_cast<size_t> (h)].line) == 1);
            if (second) st.heads.push_back (h);
        }
        if (st.heads.empty()) continue;
        st.staff = heads[static_cast<size_t> (st.heads.front())].staff;
        segmentTaken[i] = true;
        const int index = static_cast<int> (stems.size());
        for (int h : st.heads) heads[static_cast<size_t> (h)].stems.push_back (index);
        stems.push_back (st);
    }
}

// A head both on its own stem's usual side and beside a neighbour's stem
// belongs to its own.
static void keepOwnStems (std::vector<Head>& heads, std::vector<Stem>& stems)
{
    for (size_t h = 0; h < heads.size(); ++h)
    {
        auto& hd = heads[h];
        if (hd.stems.size() < 2) continue;
        std::vector<int> usual;
        for (int s : hd.stems)
        {
            const auto& st = stems[static_cast<size_t> (s)];
            const bool leftOfStem = std::abs (st.x - hd.x1) <= std::abs (st.x - hd.x0);
            if (leftOfStem == (st.dir == 1)) usual.push_back (s);
        }
        if (usual.empty() || usual.size() == hd.stems.size()) continue;
        for (int s : hd.stems)
        {
            if (std::find (usual.begin(), usual.end(), s) != usual.end()) continue;
            auto& list = stems[static_cast<size_t> (s)].heads;
            list.erase (std::remove (list.begin(), list.end(), static_cast<int> (h)), list.end());
        }
        hd.stems = usual;
    }
}

// Where voices cross, a stem runs close by a head of the other voice. A
// stem's own heads touch it: measured on 37,000 heads, all within 0.2 of a
// staff space (or a head's width, for a second's displaced head), and those
// of a passing stem 0.2 to 0.4 away. Nor does one stem carry both filled
// and hollow heads.
static void dropPassingStems (std::vector<Head>& heads, std::vector<Stem>& stems, const PageLayout& layout)
{
    auto drop = [&] (size_t h, int s) {
        auto& list = stems[static_cast<size_t> (s)].heads;
        list.erase (std::remove (list.begin(), list.end(), static_cast<int> (h)), list.end());
        auto& of = heads[h].stems;
        of.erase (std::remove (of.begin(), of.end(), s), of.end());
    };
    for (size_t h = 0; h < heads.size(); ++h)
    {
        const double sp = layout.staves[static_cast<size_t> (heads[h].staff)].space;
        auto gap = [&] (int s) {
            const auto& st = stems[static_cast<size_t> (s)];
            return std::abs (st.dir == 1 ? heads[h].x1 - st.x : st.x - heads[h].x0) / sp;
        };
        const auto claims = heads[h].stems;
        if (claims.size() < 2) continue;
        if (std::none_of (claims.begin(), claims.end(), [&] (int s) { return gap (s) < 0.15; })) continue;
        for (int s : claims)
            if (gap (s) > 0.2 && gap (s) < 0.6 && stems[static_cast<size_t> (s)].heads.size() > 1) drop (h, s);
    }
    // A stem drawn long from the other staff up to a note that has a stem of
    // its own there only points at it.
    for (size_t h = 0; h < heads.size(); ++h)
    {
        const auto claims = heads[h].stems;
        if (claims.size() < 2) continue;
        auto fromElsewhere = [&] (int s) {
            const auto& list = stems[static_cast<size_t> (s)].heads;
            return std::any_of (list.begin(), list.end(), [&] (int o) { return heads[static_cast<size_t> (o)].staff != heads[h].staff; });
        };
        if (std::all_of (claims.begin(), claims.end(), fromElsewhere)) continue;
        for (int s : claims) if (fromElsewhere (s)) drop (h, s);
    }
    for (size_t h = 0; h < heads.size(); ++h)
    {
        const auto claims = heads[h].stems;
        if (claims.size() < 2) continue;
        auto mixed = [&] (int s) {
            for (int o : stems[static_cast<size_t> (s)].heads)
                if (heads[static_cast<size_t> (o)].stems.size() == 1 && heads[static_cast<size_t> (o)].kind != heads[h].kind) return true;
            return false;
        };
        if (std::all_of (claims.begin(), claims.end(), mixed)) continue;
        for (int s : claims) if (mixed (s)) drop (h, s);
    }
}

// Two stems on one spot, pointing the same way, are two voices: each starts
// at its own head, not at the other's.
static void partStems (std::vector<Head>& heads, std::vector<Stem>& stems, const PageLayout& layout)
{
    for (size_t a = 0; a < stems.size(); ++a)
        for (size_t b = a + 1; b < stems.size(); ++b)
        {
            auto& A = stems[a];
            auto& B = stems[b];
            if (A.dir != B.dir || std::abs (A.x - B.x) > 0.1 || A.heads.size() != 2 || B.heads.size() != 2) continue;
            if (std::set<int> (A.heads.begin(), A.heads.end()) != std::set<int> (B.heads.begin(), B.heads.end())) continue;
            const double endA = A.dir == 1 ? A.y1 : A.y0, endB = B.dir == 1 ? B.y1 : B.y0;
            int up = A.heads[0], low = A.heads[1];
            if (heads[static_cast<size_t> (up)].y > heads[static_cast<size_t> (low)].y) std::swap (up, low);
            const double apart = heads[static_cast<size_t> (low)].y - heads[static_cast<size_t> (up)].y;
            if (std::abs (std::abs (endA - endB) - apart) > 0.6 * apart) continue;
            const int ofA = endA < endB ? up : low, ofB = ofA == up ? low : up;
            A.heads = { ofA };
            B.heads = { ofB };
            heads[static_cast<size_t> (ofA)].stems = { static_cast<int> (a) };
            heads[static_cast<size_t> (ofB)].stems = { static_cast<int> (b) };
        }
    // And of chords: what stands from the nearer stem's start on is its own (0027).
    for (size_t a = 0; a < stems.size(); ++a)
        for (size_t b = 0; b < stems.size(); ++b)
        {
            auto& A = stems[a];
            auto& B = stems[b];
            if (a == b || A.dir != B.dir || std::abs (A.x - B.x) > 0.1 || A.staff != B.staff || A.heads.empty()) continue;
            const double sp = layout.staves[static_cast<size_t> (A.staff)].space;
            // how much further out B starts than A, and a head before A's start
            const double sign = A.dir == 1 ? 1.0 : -1.0, startA = A.dir == 1 ? A.y1 : A.y0, startB = B.dir == 1 ? B.y1 : B.y0;
            if (sign * (startB - startA) < 0.4 * sp || sign * (startA - B.freeY) < 0.5 * sp) continue;
            auto before = [&] (int h) { return sign * (heads[static_cast<size_t> (h)].y - startA) > 0.4 * sp; };
            if (std::none_of (B.heads.begin(), B.heads.end(), before) || std::any_of (A.heads.begin(), A.heads.end(), before)) continue;
            const auto had = B.heads;
            for (int h : had)
            {
                if (before (h) || std::find (A.heads.begin(), A.heads.end(), h) == A.heads.end()) continue;
                B.heads.erase (std::find (B.heads.begin(), B.heads.end(), h));
                auto& of = heads[static_cast<size_t> (h)].stems;
                of.erase (std::remove (of.begin(), of.end(), static_cast<int> (b)), of.end());
            }
        }
}

void PageReader::findBeams()
{
    keepOwnStems (heads, stems);
    dropPassingStems (heads, stems, layout);
    partStems (heads, stems, layout);

    for (size_t i = 0; i < page.segments.size(); ++i)
    {
        if (segmentTaken[i]) continue;
        const auto& s = page.segments[i];
        if (s.vertical (0.2)) continue;
        if (std::abs (s.dy()) > 4.0 * std::abs (s.dx())) continue;
        const double sp = spaceNear (s.a.x, s.a.y);
        if (s.thickness < 0.22 * sp || s.thickness > 0.85 * sp || s.length() < 0.5 * sp) continue;

        // A short stroke across one stem, sticking out both sides, is a
        // tremolo on that note; beams run from stem to stem.
        int across = -1;
        if (s.length() < 2.2 * sp)
            for (size_t k = 0; k < stems.size(); ++k)
            {
                const auto& st = stems[k];
                if (st.x < s.minX() + 0.35 * sp || st.x > s.maxX() - 0.35 * sp) continue;
                const double y = s.yAt (st.x);
                if (y > st.y0 - 0.3 * sp && y < st.y1 + 0.3 * sp) across = static_cast<int> (k);
            }
        if (across >= 0) { ++stems[static_cast<size_t> (across)].ownStrokes; segmentTaken[i] = true; continue; }
        beamSegs.push_back (static_cast<int> (i));
    }

    for (auto& st : stems)
    {
        const double sp = layout.staves[static_cast<size_t> (st.staff)].space;
        double attachedEnd = st.dir == 1 ? st.y1 : st.y0;
        // the head nearest the free end bounds where beams can be
        for (int h : st.heads)
        {
            const double y = heads[static_cast<size_t> (h)].y;
            if (st.dir == 1) attachedEnd = std::min (attachedEnd, y);
            else attachedEnd = std::max (attachedEnd, y);
        }
        struct Cand { int seg; double y, dist; };
        std::vector<Cand> cands;
        for (int bi : beamSegs)
        {
            const auto& b = page.segments[static_cast<size_t> (bi)];
            if (st.x < b.minX() - 0.3 * sp || st.x > b.maxX() + 0.3 * sp) continue;
            const double yb = b.yAt (std::clamp (st.x, b.minX(), b.maxX()));
            if (yb < st.y0 - 0.6 * sp || yb > st.y1 + 0.6 * sp) continue;
            if (std::abs (yb - attachedEnd) < 0.6 * sp) continue;
            if (st.dir == 1 && yb > attachedEnd) continue;
            if (st.dir == -1 && yb < attachedEnd) continue;
            cands.push_back ({ bi, yb, std::abs (yb - st.freeY) });
        }
        std::sort (cands.begin(), cands.end(), [] (const Cand& a, const Cand& b) { return a.dist < b.dist; });
        double lastDist = -1;
        for (const auto& c : cands)
        {
            if (! st.levels.empty() && std::abs (c.dist - lastDist) < 0.25 * sp)
            {
                st.levels.back().push_back (c.seg);
                continue;
            }
            const double limit = st.levels.empty() ? 0.75 * sp : lastDist + 1.15 * sp;
            if (c.dist > limit) break;
            st.levels.push_back ({ c.seg });
            lastDist = c.dist;
        }
    }
}

void PageReader::findFlags()
{
    for (size_t i = 0; i < page.glyphs.size(); ++i)
    {
        const auto& g = page.glyphs[i];
        const int count = flagCount (g.name);
        const bool slash = g.name.rfind ("graceNoteSlash", 0) == 0 || g.name.rfind ("graceNoteAcciaccatura", 0) == 0;
        if (count == 0 && ! slash) continue;
        const double sp = spaceNear (g.origin.x, g.origin.y);
        int best = -1;
        double bestD = 1e9;
        for (size_t s = 0; s < stems.size(); ++s)
        {
            const auto& st = stems[s];
            const double dx = std::abs (st.x - g.origin.x);
            if (dx > 0.7 * sp) continue;
            double dy;
            if (slash) dy = (g.box.cy() >= st.y0 - sp && g.box.cy() <= st.y1 + sp) ? 0.0 : 1e9;
            else dy = std::abs (st.freeY - g.origin.y);
            if (dy > 1.5 * sp) continue;
            if (dx + dy < bestD) { bestD = dx + dy; best = static_cast<int> (s); }
        }
        if (best < 0) continue;
        glyphUsed[i] = true;
        if (count > 0) stems[static_cast<size_t> (best)].flags = std::max (stems[static_cast<size_t> (best)].flags, count);
        if (slash) stems[static_cast<size_t> (best)].slash = true;
    }
}

// A two-note tremolo: beam strokes standing between two stems and touching
// neither. The two notes share the time of one: each sounds half its value.
void PageReader::findTremolos()
{
    std::set<int> used;
    for (const auto& st : stems)
        for (const auto& level : st.levels)
            for (int s : level) used.insert (s);
    std::map<std::pair<int, int>, std::vector<double>> strokes;   // (left stem, right stem) -> stroke heights
    for (size_t i = 0; i < page.segments.size(); ++i)
    {
        if (used.count (static_cast<int> (i))) continue;
        const auto& s = page.segments[i];
        const double sp = spaceNear (s.a.x, s.a.y);
        if (s.thickness < 0.22 * sp || s.thickness > 0.85 * sp || s.length() < 0.8 * sp || s.dashed) continue;
        if (std::abs (s.dy()) > 0.6 * std::abs (s.dx())) continue;
        int left = -1, right = -1;
        bool touches = false;
        for (size_t k = 0; k < stems.size() && ! touches; ++k)
        {
            const auto& st = stems[k];
            const double y = s.yAt (st.x);
            const bool alongside = y > st.y0 - sp && y < st.y1 + sp;
            if (! alongside) continue;
            if (st.x > s.minX() - 0.3 * sp && st.x < s.maxX() + 0.3 * sp) { touches = true; continue; }
            if (st.x < s.minX() && s.minX() - st.x < 3.5 * sp && (left < 0 || st.x > stems[static_cast<size_t> (left)].x)) left = static_cast<int> (k);
            if (st.x > s.maxX() && st.x - s.maxX() < 3.5 * sp && (right < 0 || st.x < stems[static_cast<size_t> (right)].x)) right = static_cast<int> (k);
        }
        if (touches || left < 0 || right < 0 || stems[static_cast<size_t> (left)].staff != stems[static_cast<size_t> (right)].staff) continue;
        // centred between them, more or less
        const double gapL = s.minX() - stems[static_cast<size_t> (left)].x, gapR = stems[static_cast<size_t> (right)].x - s.maxX();
        if (std::abs (gapL - gapR) > 1.0 * sp) continue;
        auto& ys = strokes[{ left, right }];
        const double y = (s.a.y + s.b.y) * 0.5;
        if (std::none_of (ys.begin(), ys.end(), [&] (double o) { return std::abs (o - y) < 0.3 * sp; })) ys.push_back (y);
    }
    for (const auto& [pair, ys] : strokes)
    {
        auto& a = stems[static_cast<size_t> (pair.first)];
        auto& b = stems[static_cast<size_t> (pair.second)];
        if (a.tremoloWith >= 0 || b.tremoloWith >= 0 || ! a.levels.empty() || ! b.levels.empty() || ys.size() > 4) continue;
        a.tremoloWith = pair.second; b.tremoloWith = pair.first;
        a.tremoloStrokes = b.tremoloStrokes = static_cast<int> (ys.size());
    }
    // Two hollow heads joined by a beam of their own: a half note has none, so the
    // beam is a tremolo's (0027).
    for (size_t a = 0; a < stems.size(); ++a)
        for (size_t b = 0; b < stems.size(); ++b)
        {
            auto& A = stems[a];
            auto& B = stems[b];
            if (B.x <= A.x || A.tremoloWith >= 0 || B.tremoloWith >= 0 || A.levels.empty() || A.levels != B.levels) continue;
            auto hollow = [&] (const Stem& st) {
                return std::all_of (st.heads.begin(), st.heads.end(), [&] (int h) { return heads[static_cast<size_t> (h)].kind == HeadKind::Half && heads[static_cast<size_t> (h)].stems.size() == 1; });
            };
            if (A.heads.empty() || B.heads.empty() || ! hollow (A) || ! hollow (B)) continue;
            const auto& beam = A.levels.front();
            const auto on = std::count_if (stems.begin(), stems.end(), [&] (const Stem& st) {
                return ! st.levels.empty() && std::any_of (st.levels.front().begin(), st.levels.front().end(), [&] (int x) { return std::find (beam.begin(), beam.end(), x) != beam.end(); });
            });
            if (on != 2) continue;
            A.tremoloWith = static_cast<int> (b);
            B.tremoloWith = static_cast<int> (a);
            A.tremoloStrokes = B.tremoloStrokes = static_cast<int> (A.levels.size());
            A.levels.clear();
            B.levels.clear();
        }
}

// A chord across both staves can be drawn as two chords, one stem running up into
// the other's: one flag or beam at its end is for both (0027).
void PageReader::joinStems()
{
    auto black = [&] (const Stem& st) { return std::all_of (st.heads.begin(), st.heads.end(), [&] (int h) { return heads[static_cast<size_t> (h)].kind == HeadKind::Black; }); };
    for (auto& a : stems)
    {
        if (a.heads.empty() || ! a.levels.empty() || a.flags > 0 || ! black (a)) continue;
        for (const auto& b : stems)
        {
            if (&a == &b || b.heads.empty() || a.dir != b.dir || (b.levels.empty() && b.flags == 0) || ! black (b)) continue;
            const double sp = layout.staves[static_cast<size_t> (a.staff)].space;
            if (std::abs (a.x - b.x) > 0.1 * sp || a.staff == b.staff) continue;
            // a's end is within b, or beyond it
            const bool reaches = a.dir == 1 ? a.y1 > b.y1 && a.y0 < b.y1 + 0.3 * sp : a.y0 < b.y0 && a.y1 > b.y0 - 0.3 * sp;
            if (! reaches) continue;
            a.levels = b.levels;
            a.flags = b.flags;
            break;
        }
    }
}

void PageReader::buildItems()
{
    headItem.assign (heads.size(), -1);

    auto finishChord = [&] (Item& it) {
        it.x = 1e9; it.x1 = -1e9; it.y0 = 1e9; it.y1 = -1e9;
        int black = 0, half = 0, whole = 0, breve = 0;
        bool small = true;
        for (int h : it.heads)
        {
            const auto& hd = heads[static_cast<size_t> (h)];
            it.x1 = std::max (it.x1, hd.x1);
            it.y0 = std::min (it.y0, hd.y);
            it.y1 = std::max (it.y1, hd.y);
            small = small && hd.small;
            switch (hd.kind)
            {
                case HeadKind::Black: ++black; break;
                case HeadKind::Half: ++half; break;
                case HeadKind::Whole: ++whole; break;
                case HeadKind::Breve: ++breve; break;
                case HeadKind::None: break;
            }
        }
        // Where the chord stands: the left edge of its heads on the stem's
        // usual side (a second's displaced head does not move it).
        for (int h : it.heads)
        {
            const auto& hd = heads[static_cast<size_t> (h)];
            bool usual = true;
            if (it.stem >= 0)
            {
                const auto& st = stems[static_cast<size_t> (it.stem)];
                usual = st.dir == 1 ? hd.x0 < st.x - 0.2 * (hd.x1 - hd.x0) : hd.x0 >= st.x - 0.5 * (hd.x1 - hd.x0);
            }
            if (usual) it.x = std::min (it.x, hd.x0);
        }
        if (it.x > 1e8)
            for (int h : it.heads) it.x = std::min (it.x, heads[static_cast<size_t> (h)].x0);
        it.small = small;
        it.staff = heads[static_cast<size_t> (it.heads.front())].staff;

        HeadKind kind = HeadKind::Black;
        if (breve >= std::max ({ black, half, whole })) kind = HeadKind::Breve;
        if (whole >= std::max ({ black, half, breve })) kind = HeadKind::Whole;
        if (half >= std::max ({ black, whole, breve })) kind = HeadKind::Half;
        if (black >= std::max ({ half, whole, breve })) kind = HeadKind::Black;
        int beams = 0;
        if (it.stem >= 0)
        {
            const auto& st = stems[static_cast<size_t> (it.stem)];
            beams = std::max (static_cast<int> (st.levels.size()), st.flags);
            it.dir = st.dir;
            it.slash = st.slash;
            // MuseScore draws the stroke through a grace note's stem as a line: rising
            // to the right, about a space and a half long.
            const double near = spaceNear (st.x, st.y0);
            for (const auto& s : page.segments)
            {
                if (it.slash || ! it.small) break;
                if (s.length() < 0.8 * near || s.length() > 2.5 * near || s.minX() > st.x - 0.2 * near || s.maxX() < st.x + 0.2 * near) continue;
                const double rise = s.a.x < s.b.x ? s.a.y - s.b.y : s.b.y - s.a.y, run = s.maxX() - s.minX();
                if (rise < 0.35 * run || rise > 1.5 * run) continue;
                const double y = (s.a.y + s.b.y) * 0.5;
                it.slash = y > st.y0 - 0.5 * near && y < st.y1 + 0.5 * near;
            }
            if (st.ownStrokes > 0 && st.ownStrokes <= 4 && st.tremoloWith < 0) { it.tremolo = st.ownStrokes; it.tremoloType = 1; }
        }
        switch (kind)
        {
            case HeadKind::Black: it.type = 2 + beams; break;
            // A beamed stem on a half note's head is a shorter note of another
            // voice sharing that head.
            case HeadKind::Half: it.type = beams > 0 ? 2 + beams : 1; break;
            case HeadKind::Whole: it.type = 0; break;
            case HeadKind::Breve: it.type = -1; break;
            case HeadKind::None: break;
        }
    };

    for (size_t s = 0; s < stems.size(); ++s)
    {
        // A stem through both staves of a piano part holds one chord written
        // on two: each staff keeps its own heads, which its own clef names.
        std::map<int, std::vector<int>> onStaff;
        for (int h : stems[s].heads) onStaff[heads[static_cast<size_t> (h)].staff].push_back (h);
        for (auto& [headStaff, list] : onStaff)
        {
            (void) headStaff;
            Item it;
            it.stem = static_cast<int> (s);
            it.heads = list;
            std::sort (it.heads.begin(), it.heads.end(), [&] (int a, int b) { return heads[static_cast<size_t> (a)].y > heads[static_cast<size_t> (b)].y; });
            // Two voices' heads printed over each other, a hair apart, are one note to each (0027).
            it.heads.erase (std::unique (it.heads.begin(), it.heads.end(), [&] (int a, int b) {
                const auto &A = heads[static_cast<size_t> (a)], &B = heads[static_cast<size_t> (b)];
                return A.line == B.line && std::abs (A.y - B.y) < 0.1 && std::abs (A.x0 - B.x0) < 0.3 * (A.x1 - A.x0);
            }), it.heads.end());
            finishChord (it);
            const int index = static_cast<int> (items.size());
            for (int h : list)
                if (headItem[static_cast<size_t> (h)] < 0) headItem[static_cast<size_t> (h)] = index;
            items.push_back (it);
        }
    }

    // Heads with no stem: whole notes and breves, grouped by column.
    std::vector<int> loose;
    for (size_t h = 0; h < heads.size(); ++h)
        if (heads[h].stems.empty()) loose.push_back (static_cast<int> (h));
    std::sort (loose.begin(), loose.end(), [&] (int a, int b) { return heads[static_cast<size_t> (a)].x0 < heads[static_cast<size_t> (b)].x0; });
    std::vector<bool> done (heads.size(), false);
    for (int h : loose)
    {
        if (done[static_cast<size_t> (h)]) continue;
        const auto& hd = heads[static_cast<size_t> (h)];
        const double w = hd.x1 - hd.x0;
        Item it;
        for (int k : loose)
        {
            const auto& o = heads[static_cast<size_t> (k)];
            if (done[static_cast<size_t> (k)] || o.staff != hd.staff) continue;
            if (o.x0 - hd.x0 > 1.15 * w || o.x0 < hd.x0 - 0.01) continue;
            it.heads.push_back (k);
            done[static_cast<size_t> (k)] = true;
        }
        std::sort (it.heads.begin(), it.heads.end(), [&] (int a, int b) { return heads[static_cast<size_t> (a)].y > heads[static_cast<size_t> (b)].y; });
        finishChord (it);
        const int index = static_cast<int> (items.size());
        for (int k : it.heads) headItem[static_cast<size_t> (k)] = index;
        items.push_back (it);
    }

    // Rests.
    for (size_t i = 0; i < page.glyphs.size(); ++i)
    {
        const auto& g = page.glyphs[i];
        const int type = restType (g.name);
        if (type == 99 || glyphStaff[i] < 0) continue;
        Item it;
        it.rest = true;
        it.glyph = static_cast<int> (i);
        it.staff = glyphStaff[i];
        it.x = g.box.x0; it.x1 = g.box.x1;
        it.y0 = g.box.y0; it.y1 = g.box.y1;
        it.type = type;
        it.small = g.size < 0.8 * fullSize[static_cast<size_t> (glyphStaff[i])];
        items.push_back (it);
        glyphUsed[i] = true;
    }

    // Two-note tremolos: each note sounds half its value (MusicXML's 2:1).
    for (auto& it : items)
    {
        if (it.rest || it.stem < 0) continue;
        const auto& st = stems[static_cast<size_t> (it.stem)];
        if (st.tremoloWith < 0 || it.tuplet.active()) continue;
        it.tuplet.actual = 2;
        it.tuplet.normal = 1;
        it.tremolo = st.tremoloStrokes;
        it.tremoloType = stems[static_cast<size_t> (st.tremoloWith)].x > st.x ? 2 : 3;
    }
}

void PageReader::findDots()
{
    struct DotRef { int glyph; double x, y; };
    std::vector<DotRef> dots;
    for (size_t i = 0; i < page.glyphs.size(); ++i)
        if (page.glyphs[i].name == "augmentationDot" && glyphStaff[i] >= 0)
            dots.push_back ({ static_cast<int> (i), page.glyphs[i].box.cx(), page.glyphs[i].box.cy() });
    std::sort (dots.begin(), dots.end(), [] (const DotRef& a, const DotRef& b) { return a.x < b.x; });

    // Repeat dots come in pairs beside a barline; they are not durations.
    std::vector<bool> repeatDot (dots.size(), false);
    for (size_t a = 0; a < dots.size(); ++a)
    {
        const int st = glyphStaff[static_cast<size_t> (dots[a].glyph)];
        const auto& staff = layout.staves[static_cast<size_t> (st)];
        const double sp = staff.space;
        const double step = staff.stepAt (dots[a].y);
        if (std::abs (step - 3) > 0.4 && std::abs (step - 5) > 0.4) continue;
        bool nearBar = false;
        const auto& sys = layout.systems[static_cast<size_t> (staff.system)];
        for (const auto& b : sys.bars)
            nearBar = nearBar || (dots[a].x > b.x0 - 1.6 * sp && dots[a].x < b.x1 + 1.6 * sp);
        if (! nearBar) continue;
        for (size_t b = 0; b < dots.size(); ++b)
        {
            if (b == a || std::abs (dots[b].x - dots[a].x) > 0.2 * sp) continue;
            const double other = staff.stepAt (dots[b].y);
            if (std::abs (other + step - 8) < 0.5) { repeatDot[a] = repeatDot[b] = true; }
        }
    }

    std::vector<int> owner (dots.size(), -1), chain (dots.size(), 0);
    for (size_t d = 0; d < dots.size(); ++d)
    {
        if (repeatDot[d]) { glyphUsed[static_cast<size_t> (dots[d].glyph)] = true; continue; }
        const int st = glyphStaff[static_cast<size_t> (dots[d].glyph)];
        const double sp = layout.staves[static_cast<size_t> (st)].space;
        // A second dot follows a first.
        for (size_t e = 0; e < d; ++e)
        {
            if (owner[e] < 0 || std::abs (dots[e].y - dots[d].y) > 0.2 * sp) continue;
            const double gap = dots[d].x - dots[e].x;
            if (gap > 0.2 * sp && gap < 1.1 * sp) { owner[d] = owner[e]; chain[d] = chain[e] + 1; }
        }
        if (owner[d] < 0)
        {
            int best = -1;
            double bestX = -1e9;
            for (size_t i = 0; i < items.size(); ++i)
            {
                const auto& it = items[i];
                if (it.staff != st) continue;
                const double reach = (it.small ? 1.6 : 2.4) * sp;
                if (it.x1 > dots[d].x + 0.1 * sp || dots[d].x - it.x1 > reach) continue;
                bool level = false;
                if (it.rest) level = dots[d].y >= it.y0 - 0.6 * sp && dots[d].y <= it.y1 + 0.6 * sp;
                else
                    for (int h : it.heads) level = level || std::abs (heads[static_cast<size_t> (h)].y - dots[d].y) <= 0.8 * sp;
                if (! level) continue;
                if (it.x1 > bestX) { bestX = it.x1; best = static_cast<int> (i); }
            }
            // High above its own staff or deep below it, a note's dot can stand nearer to the next one (0039).
            if (best < 0)
                for (size_t i = 0; i < items.size(); ++i)
                {
                    const auto& it = items[i];
                    if (it.rest || it.staff == st || layout.staves[static_cast<size_t> (it.staff)].system != layout.staves[static_cast<size_t> (st)].system) continue;
                    if (it.x1 > dots[d].x + 0.1 * sp || dots[d].x - it.x1 > (it.small ? 1.6 : 2.4) * sp || it.x1 <= bestX) continue;
                    if (std::any_of (it.heads.begin(), it.heads.end(), [&] (int h) { return std::abs (heads[static_cast<size_t> (h)].y - dots[d].y) <= 0.6 * sp; }))
                        { bestX = it.x1; best = static_cast<int> (i); }
                }
            if (best < 0) continue;
            owner[d] = best;
            chain[d] = 1;
            firstDots.push_back ({ items[static_cast<size_t> (best)].staff, dots[d].x, dots[d].y });
        }
        glyphUsed[static_cast<size_t> (dots[d].glyph)] = true;
        auto& it = items[static_cast<size_t> (owner[d])];
        it.dots = std::max (it.dots, chain[d]);
    }
}

// Whether two heads are of neighbouring notes: nothing of the same voice
// (same stem direction, or a rest) stands between them.
// How a curve between two notes on one line is drawn. offL and offR are the
// gaps between the heads' inner edges and its ends (negative: over the head),
// fitL and fitR how far its ends stand from the heads, in staff spaces.
//
// A tie is engraved level, each end either just inside its head or just over
// it. Measured on 1,300 ties: gap 0.2 and distance 0.4, or -0.45 and 0.8. A
// slur over equal notes goes from middle to middle and stands further off
// (-0.65, 0.9). A tilted curve is a slur too, unless it stays in the gap
// between the two heads, where slurs do not end (a tie moved by hand).
bool tieEnd (double off, double fit) { return off < 0.75 && ((off > -0.54 && fit < 0.87) || (off > -0.75 && fit < 0.83)); }

// How high the curve is for its width says the same (0022): engravers draw ties
// flat, slurs about half as high again. On 25,000 curves nothing stood between
// the two from a width of 2 spaces up. 1 for a tie's height, -1 for a slur's,
// 0 when it cannot be told.
int drawnAs (double tilt, double width, double height)
{
    if (width < 2.2 || std::abs (tilt) >= 0.8) return 0;
    const double most = std::min (0.8 + 0.17 * (width - 3.0), width < 11.0 ? std::max (1.7, 1.7 + 0.1 * (width - 9.0))
                                                                             : std::min (1.9 + 0.02 * (width - 11.0), 2.3));
    return height < most + 0.5 * std::abs (tilt) ? 1 : -1;
}

// The height of a slur as it is drawn before anyone moves it.
bool slurHeight (double width, double height)
{
    const double usual = width < 8.0 ? 1.0 + 0.18 * (width - 3.0) : 1.88 + 0.78 * std::log (width / 8.0);
    return std::abs (height - usual) < 0.12;
}

// The height of a tie as it is drawn before anyone moves it.
bool tieHeight (double width, double height)
{
    return std::abs (height - std::min (0.57 + 0.155 * (width - 3.0), 1.41)) < 0.07;
}

// Where a slur's ends stand when nobody has moved them: over the middle of its
// note, or beside the stem of the first (0029).
bool slurEnd (double offL, double offR)
{
    return std::abs (offL + 0.60) < 0.025 || std::abs (offR + 0.655) < 0.02 || (std::abs (offL + 0.90) < 0.02 && std::abs (offR - 0.35) < 0.02);
}

struct TieShape { bool tie = false, slur = false, either = false, moved = false; };   // moved: a tie by its height alone
TieShape tieShape (double tilt, double offL, double offR, double fitL, double fitR, double width, double height, bool next)
{
    // (0021: measured again on 20,000 curves between equal notes)
    TieShape t;
    const bool level = std::abs (tilt) <= 0.06;
    const bool inGap = offL > 0.05 && offL < 0.75 && offR > 0.05 && offR < 0.75 && fitL < 1.3 && fitR < 1.3;
    t.tie = (level && tieEnd (offL, fitL) && tieEnd (offR, fitR)) || (inGap && std::abs (tilt) < 0.8);
    const int drawn = drawnAs (tilt, width, height);
    if (t.tie && level && drawn < 0 && fitL > 0.88 && fitR > 0.88 && slurHeight (width, height)) { t.tie = false; t.slur = true; }
    t.either = t.tie && level && drawn < 0 && slurHeight (width, height);
    // Slurs are set exactly 0.9 or 1.1 spaces from their notes, ties never quite (0029).
    // Higher than a tie as well, it is a slur four times in five: read so, and marked.
    const double above = height - std::min (0.57 + 0.155 * (width - 3.0), 1.41);
    auto slurFit = [] (double fit) { return std::min (std::abs (fit - 0.9), std::abs (fit - 1.1)) < 0.006; };
    if (! t.slur && level && width >= 2.2 && above > 0.1 && drawn > 0 && slurFit (fitL) && slurFit (fitR)) { t.tie = false; t.slur = t.either = true; }
    // Tilted, with an end exactly where a slur's stands, it is one.
    if (! level && ((std::abs (offL + 0.60) < 0.025 && slurFit (fitL)) || (std::abs (offR + 0.655) < 0.02 && slurFit (fitR)))) { t.tie = false; t.slur = true; }
    if (t.tie || t.slur) return t;
    // From one note to the next, a curve as flat as a tie is one wherever it was moved
    // to, unless both its ends are still over the middles of the notes (0029).
    if (next && drawn > 0 && (level ? ! (offL < -0.5 && offR < -0.44) && above > -0.1 && above < 0.2 : true)) { t.tie = t.moved = true; return t; }
    // A slur flattened, or moved clear of an accent; a long one is never this flat.
    const bool middles = offL < -0.55 && offR < -0.45 && width < 20.0;
    if (offL > 1.3 || offR > 1.3)   // stops short of an accidental or another head
    {
        const double other = std::min (offL, offR);
        t.tie = drawn > 0 && ((other > -0.54 && other < 0.75) || (other > -1.1 && other < -0.9)) && fitL < 1.02 && fitR < 1.02;
        t.slur = ! t.tie;
        return t;
    }
    if (fitL > 1.3 || fitR > 1.3)   // far from its notes: only when it is drawn as a tie
    {
        t.tie = drawn > 0 && ! middles;
        t.slur = ! t.tie;
        t.either = level && middles && drawn > 0 && tieHeight (width, height);
        return t;
    }
    if (level)
    {
        // A slur's end stands over the middle of its head; one such end is enough.
        auto middle = [] (double off, double fit) { return off > -0.8 && off <= -0.56 && fit > 0.86 && fit < 1.45; };
        const bool pastDot = offL >= 0.75 && offL < 1.4 && offR > -0.05 && offR < 0.4 && fitL < 0.87 && fitR < 0.87;
        if (! pastDot && (middle (offL, fitL) || middle (offR, fitR))) { t.slur = true; return t; }
        // A tie from a dotted note begins after the dot; one moved away from its
        // notes by hand or by another voice still ends beside them.
        const bool beside = fitL < 1.02 && fitR < 1.02 && offL > -0.54 && offL < 0.75 && offR > -0.54 && offR < 0.75
                            && (offL + offR > -0.55 || (offL < -0.36 && offL > -0.5 && offR < -0.36));
        t.tie = pastDot || (beside && ! (drawn < 0 && fitL > 0.88 && fitR > 0.88)) || (drawn > 0 && ! middles);
        t.slur = ! t.tie && drawn < 0;
        return t;
    }
    t.slur = std::abs (tilt) > 0.25 && ! (std::abs (tilt) < 0.8 && (tieEnd (offL, fitL) || tieEnd (offR, fitR)));
    t.tie = ! t.slur && drawn > 0;
    // Tilted and as high as a slur: one with an end where slurs have it; the others are
    // ties as often as slurs, and are marked (0029).
    if (next && ! t.slur && drawn < 0) (slurEnd (offL, offR) ? t.slur : t.either) = true;
    return t;
}

// Two heads side by side on one line, for two voices that begin the same note
// together: neither comes after the other (0028).
bool PageReader::besideIt (int a, int b) const
{
    const auto& A = heads[static_cast<size_t> (a)];
    const auto& B = heads[static_cast<size_t> (b)];
    const int ia = headItem[static_cast<size_t> (a)], ib = headItem[static_cast<size_t> (b)];
    if (a == b || ia < 0 || ib < 0 || ia == ib || A.staff != B.staff || A.line != B.line || A.small || B.small) return false;
    const double gap = std::max (A.x0, B.x0) - std::min (A.x1, B.x1), sp = layout.staves[static_cast<size_t> (A.staff)].space;
    const int da = items[static_cast<size_t> (ia)].dir, db = items[static_cast<size_t> (ib)].dir;
    return gap < 0.35 * sp && (da != db || da == 0);
}

// Whether a curve between a grace note and a note of its pitch is a tie (0032).
// Measured on 553: MuseScore gives ties this short one height, slurs another, and
// sets slurs 0.9 spaces from the note.
bool PageReader::graceTie (int a, int b, const Curve& cv, double sp, double away) const
{
    const auto& A = heads[static_cast<size_t> (a)];
    const auto& B = heads[static_cast<size_t> (b)];
    const double width = cv.box.width() / sp, height = cv.box.height() / sp;
    if (std::abs (cv.left.y - cv.right.y) > 0.06 * sp || std::abs (away - 0.9) < 0.006) return false;
    auto graceIn = [&] (double x0, double x1) {
        return std::any_of (heads.begin(), heads.end(), [&] (const Head& h) { return h.small && h.staff == A.staff && h.x0 > x0 && h.x0 < x1; });
    };
    if (B.small)   // from a note to the grace note right after it
        return nextTo (a, b) && ! graceIn (A.x1 - 0.1 * sp, B.x0 - 0.3 * sp) && cv.right.x < B.x0 + 0.6 * sp && away < 1.02
               && drawnAs (0, width, height) >= 0 && height > 0.46;
    if (B.x0 - A.x1 > 4.0 * sp) return false;
    const bool flat = height > 0.46 && height < 0.57;
    // From a group of grace notes it is a slur, unless it begins beside this one.
    if (graceIn (A.x0 - 3.0 * sp, A.x0 - 0.7 * sp) || graceIn (A.x0 + 0.7 * sp, A.x0 + 3.0 * sp))
        return width < 2.2 && flat && cv.left.x > A.x1 - 0.5 * sp && away < 1.2;
    return away < 1.2 && (flat || (width >= 2.2 && drawnAs (0, width, height) > 0 && away < 0.87));
}

bool PageReader::nextTo (int a, int b) const
{
    const auto& A = heads[static_cast<size_t> (a)];
    const auto& B = heads[static_cast<size_t> (b)];
    const int ia = headItem[static_cast<size_t> (a)], ib = headItem[static_cast<size_t> (b)];
    const int dir = ia >= 0 ? items[static_cast<size_t> (ia)].dir : 0;
    for (size_t i = 0; i < items.size(); ++i)
    {
        if (static_cast<int> (i) == ia || static_cast<int> (i) == ib) continue;
        const auto& it = items[i];
        if (it.staff != A.staff || it.small) continue;
        if (it.x <= A.x1 || it.x >= B.x0) continue;
        if (std::any_of (it.heads.begin(), it.heads.end(), [&] (int h) { return besideIt (a, h) || besideIt (b, h); })) continue;
        if (it.rest || it.dir == 0 || dir == 0 || it.dir == dir) return false;
    }
    return true;
}

// Whether another head stands on the same line between two: a tie joins a note
// to the next one on its line, whatever other voices do in between.
bool PageReader::sameLineBetween (int a, int b) const
{
    const auto& A = heads[static_cast<size_t> (a)];
    const auto& B = heads[static_cast<size_t> (b)];
    // The other voice's notes do not count, when both ends are this one's.
    // A whole note has no stem to tell its voice: between two of them, one with a stem is another's.
    auto whole = [&] (int h) { const int i = headItem[static_cast<size_t> (h)]; return i >= 0 && items[static_cast<size_t> (i)].type == 0 && ! items[static_cast<size_t> (i)].rest; };
    const bool overWhole = whole (a);
    auto dirOf = [&] (int h) { const int i = headItem[static_cast<size_t> (h)]; return i < 0 || twoVoices (h) ? 0 : items[static_cast<size_t> (i)].dir; };
    const int dir = dirOf (a) == dirOf (b) ? dirOf (a) : 0;
    for (size_t i = 0; i < heads.size(); ++i)
    {
        const auto& h = heads[i];
        if (dir != 0 && dirOf (static_cast<int> (i)) == -dir) continue;
        if (overWhole && ! whole (static_cast<int> (i))) continue;
        if (h.staff == A.staff && h.line == A.line && ! h.small && h.x0 > A.x1 && h.x1 < B.x0
            && ! besideIt (a, static_cast<int> (i)) && ! besideIt (b, static_cast<int> (i))) return true;
    }
    return false;
}

// Whether one head has a stem up and a stem down: a note of two voices.
bool PageReader::twoVoices (int head) const
{
    bool up = false, down = false;
    for (const auto& it : items)
        if (std::find (it.heads.begin(), it.heads.end(), head) != it.heads.end()) { up = up || it.dir == 1; down = down || it.dir == -1; }
    return up && down;
}

// Ties an editor has moved well clear of their notes: farther than findTies looks (0038).
void PageReader::findMovedTies (std::set<int>& used, std::vector<std::pair<int, int>>& tieCurve)
{
    struct Loose { int curve, side; double sp; bool flat; };
    std::vector<Loose> loose;
    for (size_t c = 0; c < page.curves.size(); ++c)
    {
        if (used.count (static_cast<int> (c))) continue;
        const auto& cv = page.curves[c];
        const int st = nearestStaff (cv.left.x, cv.left.y);
        if (st < 0) continue;
        const double sp = layout.staves[static_cast<size_t> (st)].space;
        const int drawn = drawnAs ((cv.right.y - cv.left.y) / sp, cv.box.width() / sp, cv.box.height() / sp);
        if (drawn < 0) continue;
        loose.push_back ({ static_cast<int> (c), (cv.left.y + cv.right.y) * 0.5 > cv.box.cy() ? 1 : 2, sp, drawn > 0 });
    }
    auto head = [&] (int h) -> const Head& { return heads[static_cast<size_t> (h)]; };
    auto system = [&] (int h) { return layout.staves[static_cast<size_t> (head (h).staff)].system; };
    // How far a curve's ends stand beyond the edges of the notes they would join.
    auto beside = [&] (const Loose& l, int a, int b) {
        const auto& cv = page.curves[static_cast<size_t> (l.curve)];
        return std::make_pair ((cv.left.x - std::min (head (a).x1, head (a).x0 + 1.25 * l.sp)) / l.sp, (head (b).x0 - cv.right.x) / l.sp);
    };

    // Between two chords that share a tie already, one more flat curve is a tie of theirs as well.
    // All of them together then lie in the order of the notes.
    std::map<std::pair<int, int>, std::vector<int>> chords;     // two chords -> the ties between them
    for (const auto& [t, c] : tieCurve)
    {
        const auto& tie = ties[static_cast<size_t> (t)];
        const int ia = headItem[static_cast<size_t> (tie.from)], ib = headItem[static_cast<size_t> (tie.to)];
        if (ia >= 0 && ib >= 0 && ! head (tie.from).small && ! head (tie.to).small) chords[{ ia, ib }].push_back (static_cast<int> (&tie - ties.data()));
    }
    for (auto& [pair, known] : chords)
    {
        std::vector<std::pair<int, int>> notes;
        for (int a : items[static_cast<size_t> (pair.first)].heads)
            for (int b : items[static_cast<size_t> (pair.second)].heads)
                if (head (a).staff == head (b).staff && head (a).line == head (b).line && nextTo (a, b)) notes.push_back ({ a, b });
        if (notes.size() <= known.size()) continue;
        struct Curve { int curve, tie, side; bool flat; };
        std::vector<Curve> curves;
        for (const auto& l : loose)
        {
            if (used.count (l.curve)) continue;
            const auto& cv = page.curves[static_cast<size_t> (l.curve)];
            for (const auto& [a, b] : notes)
            {
                const auto [left, right] = beside (l, a, b);
                if (left < -0.45 || right < -0.6 || left > 3.6 || right > 3.6) continue;     // over its middle: a slur
                if (std::abs (cv.left.y - head (a).y) > 5.0 * l.sp || std::abs (cv.right.y - head (b).y) > 5.0 * l.sp) continue;
                curves.push_back ({ l.curve, -1, l.side, l.flat });
                break;
            }
        }
        if (curves.empty() || curves.size() + known.size() > notes.size()) continue;
        for (int t : known)
            for (const auto& [tie, c] : tieCurve)
                if (tie == t) curves.push_back ({ c, t, ties[static_cast<size_t> (t)].side, true });
        auto y = [&] (const Curve& c) { return page.curves[static_cast<size_t> (c.curve)].left.y; };
        std::sort (curves.begin(), curves.end(), [&] (const Curve& a, const Curve& b) { return y (a) < y (b); });
        std::sort (notes.begin(), notes.end(), [&] (const auto& a, const auto& b) { return head (a.first).y < head (b.first).y; });
        // The nearest way to give each curve a note of its own, in order.
        const size_t n = curves.size(), m = notes.size();
        std::vector<std::vector<double>> cost (n + 1, std::vector<double> (m + 1, 1e9));
        for (size_t j = 0; j <= m; ++j) cost[0][j] = 0;
        for (size_t i = 1; i <= n; ++i)
            for (size_t j = i; j <= m; ++j)
                cost[i][j] = std::min (cost[i][j - 1], cost[i - 1][j - 1] + std::abs (y (curves[i - 1]) - head (notes[j - 1].first).y));
        for (size_t i = n, j = m; i > 0; --j)
        {
            if (j > i && cost[i][j] == cost[i][j - 1]) continue;
            const auto& c = curves[i - 1];
            const auto& [a, b] = notes[j - 1];
            if (c.tie >= 0) { ties[static_cast<size_t> (c.tie)].from = a; ties[static_cast<size_t> (c.tie)].to = b; }
            else
            {
                tieCurve.push_back ({ static_cast<int> (ties.size()), c.curve });
                ties.push_back ({ a, b, false, false, true, c.side });
                if (! c.flat) eitherCurve.insert ({ a, b });     // between a tie's height and a slur's
                used.insert (c.curve);
            }
            --i;
        }
    }

    // Alone, and beyond the 3 spaces findTies looks: a slur begins and ends over the middles of its
    // notes, a tie beside them, and a tie is level.
    for (const auto& l : loose)
    {
        if (used.count (l.curve)) continue;
        const auto& cv = page.curves[static_cast<size_t> (l.curve)];
        if (std::abs (cv.left.y - cv.right.y) > 0.01 * l.sp || ! l.flat) continue;
        auto away = [&] (int h) { return (head (h).y - cv.left.y) * (l.side == 1 ? 1.0 : -1.0) / l.sp; };   // on its hollow side
        std::vector<std::pair<int, int>> fits;
        for (size_t a = 0; a < heads.size(); ++a)
            for (size_t b = 0; b < heads.size(); ++b)
            {
                const int from = static_cast<int> (a), to = static_cast<int> (b);
                if (heads[a].small || heads[b].small || heads[a].staff != heads[b].staff || heads[a].line != heads[b].line || heads[b].x0 <= heads[a].x1) continue;
                const auto [left, right] = beside (l, from, to);
                if (left < -0.45 || right < -0.6 || left > 1.3 || right > 1.3 || away (from) <= 3.0 || away (from) > 5.0 || ! nextTo (from, to)) continue;
                fits.push_back ({ from, to });
            }
        if (fits.size() != 1) continue;
        const auto [a, b] = fits.front();
        // No other note between the curve and these, at either end.
        bool nearer = false;
        for (size_t h = 0; h < heads.size(); ++h)
        {
            const int i = static_cast<int> (h);
            if (i == a || i == b || system (i) != system (a) || away (i) < 0 || away (i) > away (a)) continue;
            nearer = nearer || (heads[h].x1 > head (a).x0 && heads[h].x0 < head (a).x1) || (heads[h].x1 > head (b).x0 && heads[h].x0 < head (b).x1);
        }
        const auto pair = fits.front();
        const bool again = std::any_of (ties.begin(), ties.end(), [&] (const TieLink& t) { return t.from == pair.first || t.to == pair.second; });
        if (nearer || again) continue;
        tieCurve.push_back ({ static_cast<int> (ties.size()), l.curve });
        ties.push_back ({ a, b, false, false, true, l.side });
        used.insert (l.curve);
    }
}

// Halves of curves cut by the end of a line that findTies left: too flat, too far or too tilted to be
// told alone. Which note each is at is kept, for when the other half is known (0039).
void PageReader::findCutTies (const std::set<int>& used)
{
    auto has = [&] (int h, int side, bool start) {
        return std::any_of (ties.begin(), ties.end(), [&] (const TieLink& t) { return (start ? t.from : t.to) == h && t.side == side; });
    };
    for (size_t c = 0; c < page.curves.size(); ++c)
    {
        if (used.count (static_cast<int> (c))) continue;
        const auto& cv = page.curves[c];
        const int st = nearestStaff (cv.left.x, cv.left.y);
        if (st < 0) continue;
        const auto& staff = layout.staves[static_cast<size_t> (st)];
        const double sp = staff.space, tilt = (cv.right.y - cv.left.y) / sp;
        if (std::abs (tilt) >= 0.8 || drawnAs (tilt, cv.box.width() / sp, cv.box.height() / sp) < 0) continue;
        const int side = (cv.left.y + cv.right.y) * 0.5 > cv.box.cy() ? 1 : 2;
        const auto& sys = layout.systems[static_cast<size_t> (staff.system)];
        double first = 1e9, last = 0;   // the notes and rests of this line of music
        for (const auto& it : items)
            if (layout.staves[static_cast<size_t> (it.staff)].system == staff.system && ! it.small) { first = std::min (first, it.x); last = std::max (last, it.x); }
        const double end = sys.bars.empty() || last > sys.bars.back().x1 ? sys.x1 : std::min (sys.x1, sys.bars.back().x0);
        const bool start = cv.right.x >= end - 2.5 * sp;
        if (! start && cv.left.x > first) continue;
        const double x = start ? cv.left.x : cv.right.x, y = start ? cv.left.y : cv.right.y;
        int best = -1;
        double nearest = 2.5 * sp;
        for (size_t i = 0; i < heads.size(); ++i)
        {
            const int h = static_cast<int> (i);
            const auto& hd = heads[i];
            if (hd.small || layout.staves[static_cast<size_t> (hd.staff)].system != staff.system || has (h, side, start)) continue;
            if (start ? x < hd.x0 + 0.5 * sp || x > hd.x1 + 2.1 * sp : x < hd.x0 - 2.1 * sp || x > hd.x0 + 0.7 * sp) continue;
            const double d = std::abs (hd.y - y) + ((hd.y > y) == (side == 1) ? 0.0 : sp);
            if (d < nearest && (start ? cutStart : cutStop).count (h) == 0) { nearest = d; best = h; }
        }
        if (best >= 0) { (start ? cutStart : cutStop)[best] |= side; (start ? cutStartCurve : cutStopCurve)[best] = c; }
    }
}

void PageReader::findTies()
{
    std::set<int> used;
    // Which sides of each head a tie leaves and reaches. A head has one of
    // each, but where two voices share it either may have its own (0028).
    std::vector<int> startSides (heads.size(), 0), endSides (heads.size(), 0);
    auto taken = [&] (const std::vector<int>& sides, int h, int side) {
        const int had = sides[static_cast<size_t> (h)];
        return had != 0 && ((had & side) != 0 || ! twoVoices (h));
    };
    // Whole ties first, then those broken by the end of a system: half a tie
    // or slur must not take a note that a whole one joins.
    struct Chance { int curve, from, to, side; double y; };
    std::vector<Chance> wanted, couldBe;           // pairs a curve could not have, as another had them; pairs it could
    std::vector<std::pair<int, int>> tieCurve;     // a whole tie and its curve
    for (const bool halves : { false, true })
    {
    if (halves)
        // Several ties between the same two chords lie in the order of their notes. Where
        // one curve is left over and its note has another's, that one moves to the next (0032).
        for (const auto& w : wanted)
        {
            if (used.count (w.curve)) continue;
            for (const auto& [t, holder] : tieCurve)
            {
                auto& tie = ties[static_cast<size_t> (t)];
                if (tie.from != w.from || tie.to != w.to || tie.side != w.side) continue;
                for (const auto& o : couldBe)
                {
                    if (o.curve != holder || o.from == w.from || headItem[static_cast<size_t> (o.from)] != headItem[static_cast<size_t> (w.from)]
                        || headItem[static_cast<size_t> (o.to)] != headItem[static_cast<size_t> (w.to)] || taken (startSides, o.from, o.side) || taken (endSides, o.to, o.side)) continue;
                    if ((heads[static_cast<size_t> (o.from)].y < heads[static_cast<size_t> (w.from)].y) != (o.y < w.y)) continue;
                    tie.from = o.from; tie.to = o.to;
                    startSides[static_cast<size_t> (o.from)] |= o.side;
                    endSides[static_cast<size_t> (o.to)] |= o.side;
                    ties.push_back ({ w.from, w.to, false, false, true, w.side });
                    used.insert (w.curve);
                    break;
                }
                break;
            }
        }
    if (halves) findMovedTies (used, tieCurve);
    for (size_t c = 0; c < page.curves.size(); ++c)
    {
        if (used.count (static_cast<int> (c))) continue;
        const auto& cv = page.curves[c];
        int st = nearestStaff (cv.left.x, cv.left.y);
        if (st < 0) continue;
        {
            // Over a very high note the staff nearest is the line of music above: the heads at
            // the curve's ends say which line it is on (0032).
            auto at = [&] (const Head& h) {
                const double hsp = layout.staves[static_cast<size_t> (h.staff)].space;
                return (std::abs (h.y - cv.left.y) < 1.75 * hsp && cv.left.x > h.x0 - 0.2 * hsp && cv.left.x < h.x1 + 1.3 * hsp)
                       || (std::abs (h.y - cv.right.y) < 1.75 * hsp && cv.right.x > h.x0 - 1.3 * hsp && cv.right.x < h.x1 + 0.2 * hsp);
            };
            const int system = layout.staves[static_cast<size_t> (st)].system;
            int other = -1;
            for (const auto& h : heads)
                if (at (h)) { if (layout.staves[static_cast<size_t> (h.staff)].system == system) { other = -1; break; } other = h.staff; }
            if (other >= 0) st = other;
        }
        const auto& staff = layout.staves[static_cast<size_t> (st)];
        const double sp = staff.space;
        if (cv.box.height() > 2.5 * sp && cv.box.height() > 0.4 * cv.box.width()) continue;

        const bool level = std::abs (cv.left.y - cv.right.y) <= 0.06 * sp;
        const double tilt = (cv.right.y - cv.left.y) / sp;
        const int drawn = drawnAs (tilt, cv.box.width() / sp, cv.box.height() / sp);
        const double reach = halves ? (drawn <= 0 ? 1.3 : 1.75) : drawn > 0 ? 3.0 : 1.75, aside = drawn <= 0 ? 1.3 : 2.1;

        // A tie bows away from its note: the note is on its hollow side.
        const bool bowsUp = (cv.left.y + cv.right.y) * 0.5 > cv.box.cy();
        const int side = bowsUp ? 1 : 2;
        auto fit = [&] (int h, double curveY) {
            const double dy = heads[static_cast<size_t> (h)].y - curveY;   // positive: the note is below
            return std::abs (dy) + ((dy > 0) == bowsUp ? 0.0 : sp);
        };

        int bestA = -1, bestB = -1;
        bool bestShaped = false, bestMoved = false;
        double bestCost = 1e9;
        std::vector<int> starts, ends;
        // Heads near either end, on whichever staff (a tie above a staff
        // can be nearer the staff above).
        for (size_t h = 0; h < heads.size(); ++h)
        {
            const auto& hd = heads[h];
            const auto& hs = layout.staves[static_cast<size_t> (hd.staff)];
            if (hs.system != staff.system) continue;
            const double hsp = hs.space;
            if (std::abs (hd.y - cv.left.y) <= reach * hsp && cv.left.x >= hd.x0 - 0.2 * hsp && cv.left.x <= hd.x1 + aside * hsp)
                starts.push_back (static_cast<int> (h));
            if (std::abs (hd.y - cv.right.y) <= reach * hsp && cv.right.x >= hd.x0 - aside * hsp && cv.right.x <= hd.x1 + 0.2 * hsp)
                ends.push_back (static_cast<int> (h));
        }
        std::stable_sort (starts.begin(), starts.end(), [&] (int a, int b) { return fit (a, cv.left.y) < fit (b, cv.left.y); });
        std::stable_sort (ends.begin(), ends.end(), [&] (int a, int b) { return fit (a, cv.right.y) < fit (b, cv.right.y); });
        // The wider reach is for a curve with no note nearer by.
        auto near = [&] (int h, bool left) {
            const auto& hd = heads[static_cast<size_t> (h)];
            const double hsp = layout.staves[static_cast<size_t> (hd.staff)].space;
            return std::abs (hd.y - (left ? cv.left.y : cv.right.y)) <= 1.3 * hsp && (left ? cv.left.x <= hd.x1 + 1.3 * hsp : cv.right.x >= hd.x0 - 1.3 * hsp);
        };
        if (halves)
        {
            std::stable_partition (starts.begin(), starts.end(), [&] (int h) { return near (h, true); });
            std::stable_partition (ends.begin(), ends.end(), [&] (int h) { return near (h, false); });
        }
        if (! halves)
        for (int a : starts)
            for (int b : ends)
            {
                const auto& A = heads[static_cast<size_t> (a)];
                const auto& B = heads[static_cast<size_t> (b)];
                if (A.staff != B.staff || A.line != B.line || B.x0 <= A.x1 - 0.1 * sp) continue;
                if (A.small != B.small && ! graceTie (a, b, cv, sp, fit (a, cv.left.y) / sp)) continue;
                const bool held = taken (startSides, a, side) || taken (endSides, b, side);
                // (from a whole note as from any other: engravers do not allow for its width)
                double offL = (cv.left.x - std::min (A.x1, A.x0 + 1.25 * sp)) / sp, offR = (B.x0 - cv.right.x) / sp;
                // Where the other voice's head stands beside it, the curve may stop at that one.
                bool otherStem = false;
                for (int h : starts) if (offL > 0.75 && besideIt (a, h) && heads[static_cast<size_t> (h)].x0 > A.x0) offL = (cv.left.x - heads[static_cast<size_t> (h)].x1) / sp;
                for (int h : ends)
                    if (besideIt (b, h))
                    {
                        if (offR > 0.75 && heads[static_cast<size_t> (h)].x0 < B.x0) offR = (heads[static_cast<size_t> (h)].x0 - cv.right.x) / sp;
                        otherStem = headItem[static_cast<size_t> (a)] >= 0 && headItem[static_cast<size_t> (b)] >= 0
                                    && items[static_cast<size_t> (headItem[static_cast<size_t> (a)])].dir * items[static_cast<size_t> (headItem[static_cast<size_t> (b)])].dir < 0;
                    }
                auto shape = tieShape ((cv.right.y - cv.left.y) / sp, offL, offR, fit (a, cv.left.y) / sp, fit (b, cv.right.y) / sp,
                                             cv.box.width() / sp, cv.box.height() / sp, nextTo (a, b));
                if (A.small != B.small) shape = { true, false, false, false };
                // Level, as high as a slur, and not set where a slur is set: as often a tie (0032).
                const double near = fit (a, cv.left.y) / sp;
                auto set = [near] (double at) { return std::abs (near - at) < 0.006; };
                if (shape.slur && ! held && level && drawn < 0 && near > 0.87 && near < 1.36 && ! set (0.9) && ! set (1.1)) shape.either = true;
                if (std::getenv ("ANS_DEBUG_TIES") != nullptr)
                    std::fprintf (stderr, "PAIR %zu %d-%d tie %d slur %d drawn %d off %.2f %.2f fit %.2f %.2f same %d next %d\n", c, a, b, shape.tie, shape.slur, drawn, offL, offR,
                                  fit (a, cv.left.y) / sp, fit (b, cv.right.y) / sp, sameLineBetween (a, b), nextTo (a, b));
                if (held)   // by another curve; that one may have been another note's (0032)
                {
                    if (shape.tie && A.small == B.small && nextTo (a, b)) wanted.push_back ({ static_cast<int> (c), a, b, side, cv.left.y });
                    continue;
                }
                if (shape.either && ! A.small && ! B.small && nextTo (a, b))
                    eitherCurve.insert ({ a, b });
                if (shape.slur || (A.small != B.small && ! shape.tie)) continue;
                if (shape.tie ? sameLineBetween (a, b) && ! nextTo (a, b) : ! nextTo (a, b)) continue;
                const double cost = fit (a, cv.left.y) + fit (b, cv.right.y)
                                  + std::abs (cv.left.x - A.x1) * 0.3 + std::abs (cv.right.x - B.x0) * 0.3 + (otherStem ? sp : 0.0);
                // Of two pitches it may join, it is the tie of the one it is placed for.
                const bool otherPitch = bestA >= 0 && heads[static_cast<size_t> (bestA)].line != A.line;
                const double placed = otherPitch ? (shape.moved ? sp : 0.0) - (bestMoved ? sp : 0.0) : 0.0;
                if (shape.tie && A.small == B.small && nextTo (a, b)) couldBe.push_back ({ static_cast<int> (c), a, b, side, cv.left.y });
                if (cost + placed < bestCost) { bestCost = cost; bestA = a; bestB = b; bestShaped = shape.tie; bestMoved = shape.moved; }
            }
        if (std::getenv ("ANS_DEBUG_TIES") != nullptr)
        {
            std::fprintf (stderr, "curve %zu (%.1f,%.1f)-(%.1f,%.1f) starts:", c, cv.left.x, cv.left.y, cv.right.x, cv.right.y);
            for (int a : starts) std::fprintf (stderr, " %d(x%.1f l%d)", a, heads[static_cast<size_t> (a)].x0, heads[static_cast<size_t> (a)].line);
            std::fprintf (stderr, " ends:");
            for (int b : ends) std::fprintf (stderr, " %d(x%.1f l%d)", b, heads[static_cast<size_t> (b)].x0, heads[static_cast<size_t> (b)].line);
            std::fprintf (stderr, " -> %d %d\n", bestA, bestB);
        }
        if (bestA >= 0 && std::getenv ("ANS_DEBUG_TIES") != nullptr)
        {
            const auto& A = heads[static_cast<size_t> (bestA)]; const auto& B = heads[static_cast<size_t> (bestB)];
            std::fprintf (stderr, "TIE p%d L dx %.2f dy %.2f  R dx %.2f dy %.2f  h %.2f w %.2f\n", page.number + 1,
                          (cv.left.x - A.x1) / sp, (cv.left.y - A.y) / sp, (cv.right.x - B.x0) / sp, (cv.right.y - B.y) / sp,
                          cv.box.height() / sp, cv.box.width() / sp);
        }
        if (bestA >= 0)
        {
            tieCurve.push_back ({ static_cast<int> (ties.size()), static_cast<int> (c) });
            ties.push_back ({ bestA, bestB, false, false, bestShaped, side });
            startSides[static_cast<size_t> (bestA)] |= side;
            endSides[static_cast<size_t> (bestB)] |= side;
            used.insert (static_cast<int> (c));
            continue;
        }
        if (! halves) continue;
        // A tie running off the end of a system, or in from the start of one.
        // As high as a slur but level and right beside its note, where slurs hardly ever
        // begin, it is read as a tie all the same, and marked (0032).
        auto besideNote = [&] (int a) {
            const auto& A = heads[static_cast<size_t> (a)];
            const double off = (cv.left.x - std::min (A.x1, A.x0 + 1.25 * sp)) / sp;
            return level && off > 0.15 && off < 0.45 && fit (a, cv.left.y) < 0.5 * sp;
        };
        const bool tall = drawn < 0;
        if ((tall && std::none_of (starts.begin(), starts.end(), besideNote)) || std::abs (tilt) >= 0.8 || cv.box.height() < 0.46 * sp) continue;      // a slur does
        const auto& sys = layout.systems[static_cast<size_t> (staff.system)];
        // It is cut at the last barline: a new key or time printed after that stands clear of it.
        double end = sys.x1;
        if (! sys.bars.empty() && std::none_of (heads.begin(), heads.end(), [&] (const Head& h) { return layout.staves[static_cast<size_t> (h.staff)].system == staff.system && h.x0 > sys.bars.back().x1; }))
            end = std::min (end, sys.bars.back().x0);
        if (cv.right.x >= end - 2.5 * sp)
        {
            for (int a : starts)
                if (! taken (startSides, a, side) && heads[static_cast<size_t> (a)].x1 < cv.right.x)
                {
                    if (heads[static_cast<size_t> (a)].small || (tall && ! besideNote (a))) continue;
                    bool beyond = false;   // its note is its voice's last in this system
                    const int ia = headItem[static_cast<size_t> (a)];
                    const int dir = ia >= 0 ? items[static_cast<size_t> (ia)].dir : 0;
                    for (const auto& it : items)
                        beyond = beyond || (it.staff == heads[static_cast<size_t> (a)].staff && ! it.small && it.x > heads[static_cast<size_t> (a)].x1 - 0.1 * sp
                                            && (it.rest || it.dir == 0 || dir == 0 || it.dir == dir));
                    // unless it is drawn as a tie and no later note is on its line
                    const auto& A = heads[static_cast<size_t> (a)];
                    bool lineAgain = false;
                    for (const auto& h : heads) lineAgain = lineAgain || (h.staff == A.staff && h.line == A.line && ! h.small && h.x0 > A.x1);
                    if (beyond && (lineAgain || (drawn <= 0 && ! level) || (drawn <= 0 && ! tieEnd ((cv.left.x - std::min (A.x1, A.x0 + 1.25 * sp)) / sp, fit (a, cv.left.y) / sp)))) continue;
                    if (tall) eitherCurve.insert (a);
                    ties.push_back ({ a, -1, true, false, drawn > 0, side });
                    startSides[static_cast<size_t> (a)] |= side;
                    used.insert (static_cast<int> (c));
                    break;
                }
            if (used.count (static_cast<int> (c))) continue;
        }
        if (! tall)
        {
            for (int b : ends)
            {
                if (taken (endSides, b, side)) continue;
                bool earlier = false;   // the first note on its line in this system
                for (size_t h = 0; h < heads.size(); ++h)
                    earlier = earlier || (heads[h].staff == heads[static_cast<size_t> (b)].staff && heads[h].x1 < cv.left.x + 0.1 * sp && heads[h].line == heads[static_cast<size_t> (b)].line);
                if (earlier) continue;
                if (heads[static_cast<size_t> (b)].small) continue;
                bool firstThing = true; // the curve starts before every note of its voice
                const int ib = headItem[static_cast<size_t> (b)];
                const int dirB = ib >= 0 ? items[static_cast<size_t> (ib)].dir : 0;
                for (const auto& it : items)
                    firstThing = firstThing && ! (it.staff == heads[static_cast<size_t> (b)].staff && it.x <= cv.left.x && ! it.small
                                                  && (it.rest || it.dir == 0 || dirB == 0 || it.dir == dirB));
                if (! firstThing) continue;
                ties.push_back ({ -1, b, false, true, drawn > 0, side });
                endSides[static_cast<size_t> (b)] |= side;
                used.insert (static_cast<int> (c));
                break;
            }
        }
    }
    }
    findCutTies (used);
    findSlurs (used);
}

void PageReader::findSlurs (const std::set<int>& tieCurves)
{
    for (size_t c = 0; c < page.curves.size(); ++c)
    {
        if (tieCurves.count (static_cast<int> (c))) continue;
        const auto& cv = page.curves[c];
        const int st = nearestStaff (cv.left.x, cv.left.y);
        if (st < 0) continue;
        const double sp = layout.staves[static_cast<size_t> (st)].space;
        if (cv.box.width() < 1.5 * sp) continue;
        auto nearestItem = [&] (Point p) {
            int best = -1;
            double bestD = 2.5 * sp;
            for (size_t i = 0; i < items.size(); ++i)
            {
                const auto& it = items[i];
                if (it.rest || it.staff != st) continue;
                const double dx = p.x < it.x ? it.x - p.x : (p.x > it.x1 ? p.x - it.x1 : 0.0);
                double dy = 1e9;
                for (int h : it.heads) dy = std::min (dy, std::abs (heads[static_cast<size_t> (h)].y - p.y));
                if (it.stem >= 0) dy = std::min (dy, std::abs (stems[static_cast<size_t> (it.stem)].freeY - p.y));
                const double d = dx + 0.5 * dy;
                if (dx < 1.5 * sp && dy < 4 * sp && d < bestD) { bestD = d; best = static_cast<int> (i); }
            }
            return best;
        };
        const int a = nearestItem (cv.left), b = nearestItem (cv.right);
        if (a < 0 && b < 0) continue;
        if (a == b) continue;
        const int number = ++slurCounter;
        slurCurves[c] = number;
        if (a >= 0) items[static_cast<size_t> (a)].slurs.push_back ({ number, true });
        if (b >= 0) items[static_cast<size_t> (b)].slurs.push_back ({ number, false });
    }
}

void PageReader::findArticulations()
{
    for (size_t i = 0; i < page.glyphs.size(); ++i)
    {
        const auto& g = page.glyphs[i];
        const auto art = articulationFor (g.name);
        if (art.empty() || glyphStaff[i] < 0) continue;
        const int st = glyphStaff[i];
        const double sp = layout.staves[static_cast<size_t> (st)].space;
        int best = -1;
        double bestD = 1e9;
        const bool fermata = art.rfind ("fermata", 0) == 0;
        for (size_t k = 0; k < items.size(); ++k)
        {
            const auto& it = items[k];
            if (it.staff != st || (it.rest && ! fermata)) continue;
            const double cx = g.box.cx();
            const double dx = cx < it.x ? it.x - cx : (cx > it.x1 ? cx - it.x1 : 0.0);
            if (dx > 1.0 * sp) continue;
            double top = it.y0, bottom = it.y1;
            if (it.stem >= 0)
            {
                top = std::min (top, stems[static_cast<size_t> (it.stem)].y0);
                bottom = std::max (bottom, stems[static_cast<size_t> (it.stem)].y1);
            }
            const double dy = g.box.cy() < top ? top - g.box.cy() : (g.box.cy() > bottom ? g.box.cy() - bottom : 0.0);
            if (dy > (fermata ? 8.0 : 4.0) * sp) continue;
            const double d = dx * 2 + dy;
            if (d < bestD) { bestD = d; best = static_cast<int> (k); }
        }
        if (best < 0) continue;
        glyphUsed[i] = true;
        items[static_cast<size_t> (best)].articulations.push_back (art);
    }
}

// ===========================================================================
// One system

struct BarRange { double x0, x1; };

// A long rest's thick bar, in spaces: MuseScore draws it 0.7 thick, a beam is 0.5.
constexpr double restBarThickness = 0.6;

std::vector<BarRange> barRanges (const System& sys)
{
    std::vector<BarRange> out;
    double start = sys.x0;
    for (const auto& b : sys.bars)
    {
        out.push_back ({ start, b.x() });
        start = b.x();
    }
    if (sys.x1 - start > 1.0) out.push_back ({ start, sys.x1 });
    return out;
}

// A volta's label: "1.", "2.", "1., 2.", "1.-3.", "1. und 3. Strophe" -> its
// numbers ("1, 2, 3"), or "" when the text is not one. Without a full stop
// ("1") it must be upright: an italic digit by a bracket is a tuplet's.
std::string voltaNumbers (const std::string& text, bool italic = false)
{
    if (text.size() > 40) return {};
    std::vector<int> numbers;
    bool range = false, stop = false;
    size_t i = 0;
    while (i < text.size())
    {
        const char c = text[i];
        if (std::isdigit (static_cast<unsigned char> (c)))
        {
            int n = 0;
            while (i < text.size() && std::isdigit (static_cast<unsigned char> (text[i]))) n = n * 10 + (text[i++] - '0');
            if (n < 1 || n > 9) return {};
            if (range && ! numbers.empty())
                for (int k = numbers.back() + 1; k < n; ++k) numbers.push_back (k);
            range = false;
            numbers.push_back (n);
            continue;
        }
        if (c == '.') stop = true;
        else if (c == '-') range = true;
        else if (static_cast<unsigned char> (c) == 0xE2 && i + 2 < text.size()) { range = true; i += 3; continue; }   // an en dash
        else if (std::isalpha (static_cast<unsigned char> (c))) range = false;   // "und", "Strophe", "time"
        else if (c != ',' && c != ' ' && c != '&' && c != '+') return {};
        ++i;
    }
    if (numbers.empty() || (! stop && italic)) return {};
    std::string out;
    for (size_t k = 0; k < numbers.size(); ++k)
    {
        if (k > 0 && numbers[k] <= numbers[k - 1]) return {};
        out += (k ? ", " : "") + std::to_string (numbers[k]);
    }
    return out;
}

// Volta brackets above the staves of a system: a thin line with a hook down
// at its left end and its number under it; the hook at the right end is
// there when the ending closes. A line with neither number nor left hook at
// the start of a system carries on the bracket from the system before.
std::vector<VoltaRead> findVoltas (const PageInk& page, const PageLayout& layout, const System& sys, const std::vector<BarRange>& ranges)
{
    std::vector<VoltaRead> out;
    if (ranges.empty()) return out;
    auto barOf = [&] (double x) {
        for (size_t r = 0; r < ranges.size(); ++r)
            if (x >= ranges[r].x0 && x < ranges[r].x1) return static_cast<int> (r);
        return -1;
    };
    double above = -1e9;   // the bottom of the staff above
    for (int si : sys.staves)
    {
        const auto& st = layout.staves[static_cast<size_t> (si)];
        const double sp = st.space;
        const double yTop = std::max (above + sp, st.top() - 14 * sp), yBottom = st.top() - 0.8 * sp;
        above = st.bottom();
        auto hookAt = [&] (double x, double y) {
            for (const auto& v : page.segments)
                if (v.vertical() && v.thickness < 0.35 * sp && std::abs (v.a.x - x) < 0.35 * sp && std::abs (v.minY() - y) < 0.35 * sp
                    && v.maxY() - y > 0.8 * sp && v.maxY() - y < 5 * sp)
                    return true;
            return false;
        };
        auto insideStaff = [&] (double y) {
            for (const auto& o : layout.staves)
                if (y > o.top() - 0.3 * o.space && y < o.bottom() + 0.3 * o.space) return true;
            return false;
        };
        auto throughHead = [&] (const Segment& h) {
            for (const auto& g : page.glyphs)
                if (headKind (g.name) != HeadKind::None && g.box.x1 > h.minX() && g.box.x0 < h.maxX()
                    && g.box.y0 - 0.5 * sp < h.a.y && g.box.y1 + 0.5 * sp > h.a.y)
                    return true;
            return false;
        };
        for (const auto& h : page.segments)
        {
            if (! h.horizontal (0.005) || h.dashed || h.thickness > 0.35 * sp || h.length() < 1.5 * sp) continue;
            const double y = (h.a.y + h.b.y) * 0.5;
            if (y < yTop || y > yBottom || h.minX() < sys.x0 - sp || h.maxX() > sys.x1 + sp || insideStaff (y)) continue;
            const bool leftHook = hookAt (h.minX(), y), rightHook = hookAt (h.maxX(), y);
            // the label: the words under the line from its left end, joined
            const Text* label = nullptr;
            for (const auto& t : page.texts)
                if (t.box.x0 > h.minX() - 0.5 * sp && t.box.x0 < h.minX() + 3 * sp && t.box.y0 > y - 0.6 * sp && t.box.cy() > y && t.box.y1 < y + 5 * sp
                    && (label == nullptr || t.box.x0 < label->box.x0))
                    label = &t;
            std::string labelText;
            bool labelItalic = false;
            if (label != nullptr)
            {
                labelText = label->text;
                labelItalic = label->italic;
                for (const Text* last = label;;)
                {
                    const Text* next = nullptr;
                    for (const auto& t : page.texts)
                        if (&t != last && t.box.x0 >= last->box.x1 - 0.1 && t.box.x0 - last->box.x1 < 2 * sp && t.box.x1 < h.maxX()
                            && std::abs (t.box.y1 - last->box.y1) < 0.4 * sp && (next == nullptr || t.box.x0 < next->box.x0))
                            next = &t;
                    if (next == nullptr) break;
                    labelText += " " + next->text;
                    last = next;
                }
                if (voltaNumbers (labelText, labelItalic).empty()) label = nullptr;
            }
            VoltaRead v;
            v.first = barOf (h.minX() + 0.5 * sp);
            v.last = barOf (h.maxX() - 0.5 * sp);
            if (v.first < 0 || v.last < v.first) continue;
            v.closed = rightHook;
            v.toEnd = ! rightHook && h.maxX() > ranges.back().x1 - 1.5 * sp;
            if (label != nullptr && leftHook)
            {
                v.number = voltaNumbers (labelText, labelItalic);
                v.text = labelText;
            }
            else if (label != nullptr || leftHook || v.first != 0 || h.length() < 3 * sp || h.minX() < sys.x0 + 2 * sp || throughHead (h) || insideStaff (y))
                continue;   // not a bracket carried on: a ledger line, a stray line
            bool seen = false;
            for (const auto& o : out) seen = seen || (o.first == v.first && o.last == v.last) || (v.number.empty() && o.number.empty());
            if (std::getenv ("ANS_DEBUG_VOLTAS") != nullptr)
                std::fprintf (stderr, "volta p%d y%.1f x%.1f-%.1f bars %d-%d of %zu (end %.1f) \"%s\" closed %d toEnd %d hookL %d\n", page.number, y, h.minX(), h.maxX(), v.first, v.last, ranges.size(), ranges.back().x1, v.number.c_str(), v.closed, v.toEnd, leftHook);
            if (! seen) out.push_back (v);
        }
    }
    return out;
}

Fraction itemDuration (const Item& it)
{
    Fraction d = dotted (baseDuration (it.type), it.dots);
    if (it.tuplet.active()) d = d * Fraction (it.tuplet.normal, it.tuplet.actual);
    return d;
}

// Where any beat may be written dotted or plain (12/8 C, 0026), which are dotted.
//
// Columns as in settleTiming: left to right, each begins when something ends, as
// many begin as end, and all end with the bar. A dotted beat's notes last two
// thirds of what they look; they begin on a beat or follow another such, and none
// runs over a beat but a dotted one from beat to beat. True when just one answer
// fits; its notes are then written as triplets without a number.
bool PageReader::dottedBeats (const System& sys, int first, int end, int bar, Fraction length, std::map<int, Fraction>& beats, bool& restsLeftOut)
{
    std::vector<int> list;
    for (size_t i = 0; i < items.size(); ++i)
    {
        const auto& it = items[i];
        if (it.bar != bar || it.small || (it.rest && it.type == 0 && it.dots == 0)) continue;
        for (int k = first; k < end; ++k)
            if (sys.staves[static_cast<size_t> (k)] == it.staff) list.push_back (static_cast<int> (i));
    }
    if (list.empty()) return false;
    auto item = [&] (int i) -> Item& { return items[static_cast<size_t> (i)]; };
    for (int ii : list) if (item (ii).tuplet.actual == 2) item (ii).tuplet = {};      // a 2 says a beat is plain
    std::sort (list.begin(), list.end(), [&] (int a, int b) { return item (a).x < item (b).x; });
    const double sp = layout.staves[static_cast<size_t> (sys.staves[static_cast<size_t> (first)])].space;

    struct Column { double x = 0; std::vector<int> items; bool touches = false; };
    std::vector<Column> columns;
    for (int ii : list)
    {
        if (columns.empty() || item (ii).x - columns.back().x > 0.7 * sp) columns.push_back ({ item (ii).x, {} });
        columns.back().items.push_back (ii);
    }
    for (size_t c = 1; c < columns.size(); ++c)
        for (int a : columns[c - 1].items)
            for (int b : columns[c].items)
                columns[c].touches = columns[c].touches || (item (a).staff == item (b).staff && item (b).x - item (a).x1 < (0.6 + 0.8 * item (a).dots) * sp);   // a head moved aside stands past the dot

    enum Kind { Plain, Dotted, Printed };
    struct Open { Fraction end; Kind kind; int part, staff; };
    struct Read { Fraction at; Kind kind; bool operator== (const Read& o) const { return at == o.at && kind == o.kind; } };
    std::map<int, Read> now;
    std::vector<std::map<int, Read>> answers;
    int hops = 0, fewest = 0;         // how often a voice changes staff: the answers with the fewest are kept
    int steps = 0, gaps = 0;          // gaps: how many voices may still come or go on a beat without a rest
    auto oneBeam = [&] (int a, int b) {
        if (item (a).stem < 0 || item (b).stem < 0) return false;
        const auto &la = stems[static_cast<size_t> (item (a).stem)].levels, &lb = stems[static_cast<size_t> (item (b).stem)].levels;
        if (la.empty() || lb.empty()) return false;
        return std::any_of (la.front().begin(), la.front().end(), [&] (int x) { return std::find (lb.front().begin(), lb.front().end(), x) != lb.front().end(); });
    };
    auto partOf = [&] (int staff) { return sys.partOfStaff[static_cast<size_t> (std::find (sys.staves.begin(), sys.staves.end(), staff) - sys.staves.begin())]; };
    int gaps0 = 0;
    auto ends = [&] (const Open& o) { return o.end == length; };
    auto whole = [] (Fraction f) { return f.d == 1; };
    auto beatOf = [] (Fraction f) { return f.n / f.d; };

    std::function<void (size_t, std::vector<Open>)> column = [&] (size_t c, std::vector<Open> open) {
        if (++steps > 200000 || (! answers.empty() && hops > fewest)) return;
        if (c == columns.size())
        {
            const auto early = open.size() - static_cast<size_t> (std::count_if (open.begin(), open.end(), ends));
            if (early == open.size() || static_cast<int> (early) > gaps || ! std::all_of (open.begin(), open.end(), [&] (const Open& o) { return whole (o.end); })) return;
            if (hops < fewest) answers.clear();
            fewest = hops;
            if (std::find (answers.begin(), answers.end(), now) == answers.end()) answers.push_back (now);
            return;
        }
        Fraction at;
        std::vector<Open> before;
        if (! open.empty())
        {
            at = std::min_element (open.begin(), open.end(), [] (const Open& a, const Open& b) { return a.end < b.end; })->end;
            if (! (at < length)) return;
            for (const auto& o : open) if (o.end == at) before.push_back (o);
            open.erase (std::remove_if (open.begin(), open.end(), [&] (const Open& o) { return o.end == at; }), open.end());
        }
        std::vector<int> here;
        for (size_t next = c; next < columns.size() && (next == c || columns[next].touches); ++next)
        {
            here.insert (here.end(), columns[next].items.begin(), columns[next].items.end());
            std::vector<std::vector<int>> starts;      // the items of one stem begin as one
            for (int ii : here)
            {
                auto same = std::find_if (starts.begin(), starts.end(), [&] (const std::vector<int>& s) { return item (ii).stem >= 0 && item (s.front()).stem == item (ii).stem; });
                if (same == starts.end()) starts.push_back ({ ii }); else same->push_back (ii);
            }
            // As many begin as ended, in each part.
            std::map<int, int> more;
            for (const auto& s : starts) ++more[partOf (item (s.front()).staff)];
            for (const auto& o : before) --more[o.part];
            int off = 0;
            if (! before.empty()) for (const auto& m : more) off += std::abs (m.second);
            const bool tooMany = std::any_of (more.begin(), more.end(), [] (const auto& m) { return m.second > 0; });
            if (off > 0 && (! whole (at) || off > gaps)) { if (tooMany && gaps0 == 0) break; continue; }
            gaps -= off;
            std::map<int, int> perStaff;
            for (const auto& s : starts) ++perStaff[item (s.front()).staff];
            for (const auto& o : before) --perStaff[o.staff];
            int moved = 0;
            if (! before.empty()) for (const auto& m : perStaff) moved += std::abs (m.second);
            hops += moved;
            std::function<void (size_t, std::vector<Open>)> start = [&] (size_t s, std::vector<Open> then) {
                if (s == starts.size()) { column (next + 1, std::move (then)); return; }
                const Fraction looks = itemDuration (item (starts[s].front()));
                for (const Kind kind : { Plain, Dotted, Printed })
                {
                    if ((kind == Printed) != item (starts[s].front()).tuplet.active()) continue;
                    const int part = partOf (item (starts[s].front()).staff);
                    // One beam is all dotted or all plain.
                    if (std::any_of (now.begin(), now.end(), [&] (const auto& n) { return n.second.kind != kind && n.second.kind != Printed && kind != Printed && n.second.at < at && oneBeam (n.first, starts[s].front()); })) continue;
                    if (! whole (at) && std::none_of (before.begin(), before.end(), [&] (const Open& o) { return o.kind == kind && o.part == part; })) continue;
                    const Fraction lasts = kind == Dotted ? looks * Fraction (2, 3) : looks, until = at + lasts;
                    if (length < until) continue;
                    if (kind == Dotted && ! (whole (at) && whole (lasts)) && ! (until <= Fraction (beatOf (at) + 1))) continue;
                    auto after = then;
                    after.push_back ({ until, kind, part, item (starts[s].front()).staff });
                    for (int ii : starts[s]) now[ii] = { at, kind };
                    start (s + 1, std::move (after));
                    for (int ii : starts[s]) now.erase (ii);
                }
            };
            start (0, open);
            gaps += off;
            hops -= moved;
        }
    };
    // With every voice whole; else with the fewest that come or go.
    auto search = [&] { for (gaps0 = 0; gaps0 <= 4 && answers.empty() && steps <= 200000; ++gaps0) { gaps = gaps0; column (0, {}); } };
    search();
    // One head for two voices, with one dot: it may be the other's.
    std::vector<std::pair<int, int>> shared;
    for (int a : list)
        for (int b : list)
            if (item (a).staff == item (b).staff && item (a).dir == 1 && item (b).dir == -1 && item (a).dots != item (b).dots && item (a).x == item (b).x && item (a).heads == item (b).heads) shared.push_back ({ a, b });
    auto swapDots = [&] { for (const auto& [a, b] : shared) std::swap (item (a).dots, item (b).dots); };
    if (answers.empty() && ! shared.empty())
    {
        swapDots();
        steps = 0;
        search();
        if (answers.size() != 1) swapDots();
    }
    if (std::getenv ("ANS_DEBUG_BEATS") != nullptr)
        std::fprintf (stderr, "beats page %d staves %d-%d bar %d: %zu answers, %d gaps, %d steps, %zu columns\n", page.number + 1, first, end, bar, answers.size(), gaps0 - 1, steps, columns.size());
    if (std::getenv ("ANS_DEBUG_BEATS") != nullptr)
        for (const auto& answer : answers)
        {
            std::fprintf (stderr, "  ");
            for (int ii : list) std::fprintf (stderr, " %d:%.0f@%s%s", item (ii).staff, item (ii).x, answer.at (ii).at.str().c_str(), answer.at (ii).kind == Dotted ? "." : "");
            std::fprintf (stderr, "\n");
        }
    if (answers.size() != 1 || steps > 200000) return false;
    restsLeftOut = gaps0 > 1;
    for (const auto& [ii, read] : answers.front())
    {
        beats[ii] = read.at;
        if (read.kind != Dotted) continue;
        auto& it = item (ii);
        it.tuplet.actual = 3;
        it.tuplet.normal = 2;
        it.tuplet.shown = false;
        it.tuplet.start = whole (read.at);
        it.tuplet.stop = whole (read.at + itemDuration (it));
    }
    return true;
}

// Which of two lengths a bar has: 1 or 2 when a voice of it lasts exactly that long
// and none lasts longer, 0 when no voice tells.
int PageReader::lengthFilled (const System& sys, double x0, double x1, Fraction shorter, Fraction longer) const
{
    bool isShort = false, isLong = false, neither = false;
    for (const int s : sys.staves)
    {
        const auto& staff = layout.staves[static_cast<size_t> (s)];
        std::vector<const Item*> in;
        for (const auto& it : items)
            if (it.staff == s && it.x >= x0 && it.x < x1 && ! it.small) in.push_back (&it);
        if (in.size() == 1 && in.front()->rest) continue;   // a rest for the whole bar, however long
        Fraction all, voice[2];
        bool together = false;
        for (const auto* a : in)
        {
            for (const auto* b : in) together = together || (a != b && std::abs (a->x - b->x) < 0.7 * staff.space);
            all += itemDuration (*a);
            voice[a->dir != 0 ? a->dir == -1 : (a->y0 + a->y1) * 0.5 > staff.middle() + 0.5 * staff.space] += itemDuration (*a);
        }
        for (const auto& lasts : together ? std::vector<Fraction> { voice[0], voice[1] } : std::vector<Fraction> { all })
        {
            isShort = isShort || lasts == shorter;
            isLong = isLong || lasts == longer;
            neither = neither || (lasts > shorter && lasts != longer);
        }
    }
    return isLong ? 2 : isShort && ! neither ? 1 : 0;
}

// A rest between the two staves of a part can hang below a voice of the upper
// or stand above one of the lower, and the nearer staff is not always its own.
// It goes to the other when both bars then add up, voice by voice, and did not
// before (0023).
void PageReader::restsBetweenStaves (const System& sys, const std::vector<TimeSignature>& startTime, const SystemRead& out, int bars)
{
    for (size_t k = 0; k + 1 < sys.staves.size(); ++k)
    {
        if (sys.partOfStaff[k] != sys.partOfStaff[k + 1]) continue;
        const int above = sys.staves[k], below = sys.staves[k + 1];
        const double sp = layout.staves[static_cast<size_t> (above)].space;
        TimeSignature time = startTime[k];
        for (int r = 0; r < bars; ++r)
        {
            if (out.staves[k][static_cast<size_t> (r)].time) time = *out.staves[k][static_cast<size_t> (r)].time;
            const Fraction length = time.length();
            std::vector<int> between, in[2];
            for (size_t i = 0; i < items.size(); ++i)
            {
                const auto& it = items[i];
                if (it.bar != r || (it.small && ! it.rest) || (it.staff != above && it.staff != below)) continue;
                in[it.staff == below].push_back (static_cast<int> (i));
                const double y = (it.y0 + it.y1) * 0.5;
                if (it.rest && y > layout.staves[static_cast<size_t> (above)].bottom() && y < layout.staves[static_cast<size_t> (below)].top()) between.push_back (static_cast<int> (i));
            }
            if (between.empty() || between.size() > 4) continue;
            // whether every voice of a staff takes exactly the bar, its rests among them
            auto fills = [&] (int side) {
                Fraction all, voice[2];
                bool together = false;
                for (int a : in[side])
                {
                    const auto& A = items[static_cast<size_t> (a)];
                    for (int b : in[side]) together = together || (a != b && std::abs (A.x - items[static_cast<size_t> (b)].x) < 0.7 * sp);
                    const double middle = layout.staves[static_cast<size_t> (side == 0 ? above : below)].middle();
                    // (a chord without a stem is the other voice's than the hanging rest's)
                    const bool low = A.dir != 0 ? A.dir == -1 : A.rest ? (A.y0 + A.y1) * 0.5 > middle : side == 1;
                    all += itemDuration (A);
                    voice[low] += itemDuration (A);
                }
                return (all == length && ! together) || (voice[0] == length && voice[1] == length);
            };
            if (std::getenv ("ANS_DEBUG_ITEMS") != nullptr)
                std::fprintf (stderr, "BETWEEN page %d staff %d bar %d length %s rests %zu fills %d %d\n", page.number + 1, above, r + 1, length.str().c_str(), between.size(), fills (0), fills (1));
            if (fills (0) && fills (1)) continue;
            bool settled = false;
            for (int choice = 1; choice < (1 << between.size()); ++choice)
            {
                auto turn = [&] {
                    for (size_t j = 0; j < between.size(); ++j)
                    {
                        if ((choice >> j & 1) == 0) continue;
                        auto& it = items[static_cast<size_t> (between[j])];
                        const int from = it.staff == below;
                        in[from].erase (std::find (in[from].begin(), in[from].end(), between[j]));
                        in[1 - from].push_back (between[j]);
                        it.staff = from == 1 ? above : below;
                    }
                };
                turn();
                settled = fills (0) && fills (1);
                if (settled) break;
                turn();
            }
            // One staff adds up only without the rest, and the other does not add up as it
            // is: the rest is the other's, whatever else is missing there. Only for a rest near
            // the middle of the gap: one close to a staff is that staff's, or its voice comes
            // over from the other, and the sums agree by chance as often as not (0034).
            const double top = layout.staves[static_cast<size_t> (above)].bottom(), gap = layout.staves[static_cast<size_t> (below)].top() - top;
            for (size_t j = 0; j < between.size() && ! settled; ++j)
            {
                auto& it = items[static_cast<size_t> (between[j])];
                const int from = it.staff == below;
                const double where = ((it.y0 + it.y1) * 0.5 - top) / gap;
                if (it.type < 1 || where < 0.35 || where > 0.65 || fills (from) || fills (1 - from)) continue;
                const auto place = std::find (in[from].begin(), in[from].end(), between[j]);
                in[from].erase (place);
                if (! fills (from)) { in[from].push_back (between[j]); continue; }
                in[1 - from].push_back (between[j]);
                it.staff = from == 1 ? above : below;
            }
        }
    }
}

// The beat of every note and rest of one part's bar, from the page alone.
//
// Notes that sound together stand in one column, on whichever staff, and a
// voice's next note begins when its last one ends. So the columns, left to
// right, begin at the earliest end still open; at each, as many notes start
// as ended; and all of them end with the bar. When every one of these holds
// the timing is settled, whoever's voice is on whichever staff. A head moved
// aside for a clash can look like a column of its own, so touching columns
// are tried both ways, and two different answers are no answer.
bool PageReader::settleTiming (const System& sys, int first, int end, int bar, Fraction length, std::map<int, Fraction>& at) const
{
    struct Column { double x = 0; std::vector<int> items; };
    std::vector<int> list;

    std::set<int> stavesWithMusic;
    for (size_t i = 0; i < items.size(); ++i)
    {
        const auto& it = items[i];
        if (it.bar != bar) continue;
        bool ours = false;
        for (int k = first; k < end; ++k) ours = ours || sys.staves[static_cast<size_t> (k)] == it.staff;
        if (! ours || (it.small && ! it.rest)) continue;
        stavesWithMusic.insert (it.staff);
        if (it.rest && it.type == 0 && it.dots == 0 && length <= Fraction (4)) { at[static_cast<int> (i)] = Fraction (0); continue; }
        list.push_back (static_cast<int> (i));
    }
    if (list.empty() || static_cast<int> (stavesWithMusic.size()) != end - first) return false;
    auto item = [&] (int i) -> const Item& { return items[static_cast<size_t> (i)]; };
    std::sort (list.begin(), list.end(), [&] (int a, int b) { return item (a).x < item (b).x; });
    const double sp = layout.staves[static_cast<size_t> (sys.staves[static_cast<size_t> (first)])].space;

    std::vector<Column> columns;
    for (int ii : list)
    {
        if (columns.empty() || item (ii).x - columns.back().x > 0.7 * sp) columns.push_back ({ item (ii).x, {} });
        columns.back().items.push_back (ii);
    }
    std::vector<size_t> touching;      // columns that could belong to the one before
    for (size_t c = 1; c < columns.size(); ++c)
        for (int a : columns[c - 1].items)
            for (int b : columns[c].items)
                if (item (a).staff == item (b).staff && item (b).x - item (a).x1 < 0.6 * sp && (touching.empty() || touching.back() != c)) touching.push_back (c);
    if (touching.size() > 6) return false;

    std::optional<std::map<int, Fraction>> answer;
    for (unsigned tried = 0; tried < (1u << touching.size()); ++tried)
    {
        std::map<int, Fraction> beats;
        std::vector<Fraction> open;
        Fraction now;
        bool holds = true;
        for (size_t c = 0; c < columns.size() && holds;)
        {
            std::vector<int> here = columns[c].items;
            for (++c; c < columns.size(); ++c)
            {
                const auto found = std::find (touching.begin(), touching.end(), c);
                if (found == touching.end() || ! (tried & (1u << (found - touching.begin())))) break;
                here.insert (here.end(), columns[c].items.begin(), columns[c].items.end());
            }
            std::set<int> stemsHere;
            std::vector<Fraction> starting;
            for (int ii : here)
                if (item (ii).stem < 0 || stemsHere.insert (item (ii).stem).second) starting.push_back (itemDuration (item (ii)));
            if (! open.empty())
            {
                now = *std::min_element (open.begin(), open.end());
                const auto ended = std::count (open.begin(), open.end(), now);
                holds = ended == static_cast<long> (starting.size()) && now < length;
                open.erase (std::remove (open.begin(), open.end(), now), open.end());
            }
            for (int ii : here) beats[ii] = now;
            for (const auto& d : starting) { open.push_back (now + d); holds = holds && now + d <= length; }
        }
        for (const auto& e : open) holds = holds && e == length;
        if (! holds) continue;
        if (answer && *answer != beats) return false;
        answer = beats;
    }
    if (! answer) return false;
    at.insert (answer->begin(), answer->end());
    return true;
}

// The same, where a voice begins or stops inside the bar without a rest (0027).
//
// A column begins where some note ends, or on the beat another part gives for the
// notes above or below it. Every voice that stops early, and every one that begins
// with none before it, is a break; the reading with the fewest breaks is taken when
// it is the only one.
PageReader::Broken PageReader::settleBroken (const System& sys, int first, int end, int bar, Fraction length, const std::vector<std::pair<double, Fraction>>& beats, std::map<int, Fraction>& at) const
{
    Broken out;
    std::vector<int> list;
    for (size_t i = 0; i < items.size(); ++i)
    {
        const auto& it = items[i];
        if (it.bar != bar || (it.small && ! it.rest)) continue;
        if (std::none_of (sys.staves.begin() + first, sys.staves.begin() + end, [&] (int s) { return s == it.staff; })) continue;
        // a whole rest alone on its staff is for the whole bar, however long
        const auto alone = [&] { return std::none_of (items.begin(), items.end(), [&] (const Item& o) { return &o != &it && o.bar == bar && o.staff == it.staff && (o.rest || ! o.small); }); };
        if (it.rest && it.type == 0 && it.dots == 0 && (length <= Fraction (4) || alone())) { at[static_cast<int> (i)] = Fraction (0); continue; }
        list.push_back (static_cast<int> (i));
    }
    if (list.empty()) return out;
    auto item = [&] (int i) -> const Item& { return items[static_cast<size_t> (i)]; };
    std::sort (list.begin(), list.end(), [&] (int a, int b) { return item (a).x < item (b).x; });
    const double sp = layout.staves[static_cast<size_t> (sys.staves[static_cast<size_t> (first)])].space;

    struct Column { std::vector<int> items; std::vector<int> stems; std::optional<Fraction> known; bool aside = false, touches = false; };   // aside: beside a head of the column before, so of its beat or its own; touches: may be of the beat before
    std::vector<Column> columns;
    double x = -1e9;
    for (int ii : list)
    {
        const bool isNew = item (ii).x - x > 0.7 * sp;
        size_t c = columns.size();
        while (c > 0 && columns[c - 1].aside) --c;      // the last that is not aside
        if (isNew && c > 0 && std::any_of (columns[c - 1].items.begin(), columns[c - 1].items.end(), [&] (int a) { return item (a).staff == item (ii).staff && item (ii).x - item (a).x1 < (0.6 + 0.8 * item (a).dots) * sp; }))
        {
            if (c == columns.size() || item (ii).x - item (columns.back().items.front()).x > 0.7 * sp) { columns.emplace_back(); columns.back().aside = columns.back().touches = true; }
            columns.back().items.push_back (ii);
            continue;
        }
        if (isNew)
        {
            // (one staff's notes can all stand a head further on than the other's)
            const bool near = ! columns.empty() && item (ii).x - item (columns.back().items.front()).x < 1.9 * sp;
            columns.emplace_back();
            columns.back().touches = near;
            x = item (ii).x;
            c = columns.size();
        }
        columns[c - 1].items.push_back (ii);
    }
    for (size_t c = 0; c < columns.size(); ++c)
    {
        std::set<int> seen;
        for (int ii : columns[c].items)
        {
            if (item (ii).stem < 0 || seen.insert (item (ii).stem).second) columns[c].stems.push_back (ii);
            for (const auto& b : beats)
                if (! columns[c].aside && std::abs (b.first - (item (ii).x + item (ii).x1) * 0.5) < 0.5 * sp) columns[c].known = b.second;
        }
        out.known += columns[c].known.has_value();
    }

    // Two notes on one head share its dot: it may be the one's, the other's or both's.
    std::map<int, int> dots;
    struct Shared { int has, other; bool only; };
    std::vector<Shared> shared;
    for (int a : list)
        for (int b : list)
        {
            const auto &A = item (a), &B = item (b);
            if (a == b || std::abs (A.x - B.x) > 2.0 * sp || A.rest || B.rest || A.dots == 0 || B.dots > 0 || A.staff != B.staff || A.stem == B.stem) continue;
            auto beside = [&] (const Dot& d, const Item& it, int h) {
                return d.staff == it.staff && d.x > it.x1 - 0.1 * sp && d.x - it.x1 < 2.4 * sp && std::abs (heads[static_cast<size_t> (h)].y - d.y) <= 0.8 * sp;
            };
            // every head of a dotted chord has its dot
            const bool can = std::all_of (B.heads.begin(), B.heads.end(), [&] (int h) { return std::any_of (firstDots.begin(), firstDots.end(), [&] (const Dot& d) { return beside (d, B, h); }); });
            if (! can) continue;
            const bool own = std::any_of (firstDots.begin(), firstDots.end(), [&] (const Dot& d) {
                return std::any_of (A.heads.begin(), A.heads.end(), [&] (int h) { return beside (d, A, h); }) && std::none_of (B.heads.begin(), B.heads.end(), [&] (int h) { return beside (d, B, h); });
            });
            shared.push_back ({ a, b, ! own });
        }
    if (shared.size() > 5) shared.clear();
    auto lasts = [&] (int ii) {
        const auto found = dots.find (ii);
        if (found == dots.end()) return itemDuration (item (ii));
        auto it = item (ii);
        it.dots = found->second;
        return itemDuration (it);
    };
    // Triplets whose number is not printed, in the second search only: beamed notes, and
    // rests among them. A group begins on a beat it can divide, and nothing breaks it.
    struct Open { Fraction end; bool triplet = false; Fraction groupEnd; int beamed = 0; };
    struct Place { Fraction at; bool triplet = false, start = false, stop = false; bool operator== (const Place& o) const { return at == o.at && triplet == o.triplet; } };
    struct Answer { std::map<int, int> dots; std::map<int, Place> places; bool brief = false; };
    std::map<int, Place> now;
    std::vector<Answer> answers;
    int best = 7, steps = 0;
    bool triplets = false;
    auto beamed = [&] (int ii) { return item (ii).stem >= 0 && ! stems[static_cast<size_t> (item (ii).stem)].levels.empty(); };
    auto oneBeam = [&] (int a, int b) {
        if (! beamed (a) || ! beamed (b)) return false;
        const auto &la = stems[static_cast<size_t> (item (a).stem)].levels.front(), &lb = stems[static_cast<size_t> (item (b).stem)].levels.front();
        return std::any_of (la.begin(), la.end(), [&] (int x) { return std::find (lb.begin(), lb.end(), x) != lb.end(); });
    };
    auto midGroup = [] (const Open& o) { return o.triplet && o.end != o.groupEnd; };
    const int most = 100000;

    // net: how many more ended than began at the last column
    std::function<void (size_t, const std::vector<Open>&, Fraction, int, int)> column;
    // The notes of column c begin at t, one after another in every way they can.
    std::function<void (size_t, size_t, Fraction, const std::vector<Open>&, const std::vector<Open>&, int, int)> start =
        [&] (size_t c, size_t k, Fraction t, const std::vector<Open>& open, const std::vector<Open>& ended, int breaks, int net) {
        if (++steps > most) return;
        if (k == columns[c].stems.size())
        {
            if (std::none_of (ended.begin(), ended.end(), midGroup)) column (c + 1, open, t, breaks, net);
            return;
        }
        const int ii = columns[c].stems[k];
        const Fraction d = lasts (ii);
        // notes of one beam follow each other
        if (std::any_of (now.begin(), now.end(), [&] (const auto& n) { return n.second.at == t && item (n.first).staff == item (ii).staff && item (n.first).dir == item (ii).dir && std::abs (item (n.first).x - item (ii).x) > 0.7 * sp && oneBeam (n.first, ii); })) return;
        const bool other = std::any_of (now.begin(), now.end(), [&] (const auto& n) { return n.second.triplet && oneBeam (n.first, ii); });
        const bool plain = std::any_of (now.begin(), now.end(), [&] (const auto& n) { return ! n.second.triplet && oneBeam (n.first, ii); });
        if (! other && ! (length < t + d) && (! triplets || t.d % 3 != 0 || item (ii).tuplet.active()))
        {
            auto then = open;
            then.push_back ({ t + d, false, {}, 0 });
            now[ii] = { t };
            start (c, k + 1, t, then, ended, breaks, net);
            now.erase (ii);
        }
        if (! triplets || plain || item (ii).tuplet.active() || item (ii).dots > 0 || item (ii).type < 2 || item (ii).type > 5 || (! item (ii).rest && ! beamed (ii))) return;
        const Fraction until = t + d * Fraction (2, 3);
        auto put = [&] (Fraction groupEnd, int sofar, bool first, const std::vector<Open>& left) {
            const int count = sofar + beamed (ii);
            if (length < until || groupEnd < until || (until == groupEnd && count < 2)) return;
            auto then = open;
            then.push_back ({ until, true, groupEnd, count });
            now[ii] = { t, true, first, until == groupEnd };
            start (c, k + 1, t, then, left, breaks, net);
            now.erase (ii);
        };
        for (size_t e = 0; e < ended.size(); ++e)
            if (midGroup (ended[e]))
            {
                auto left = ended;
                left.erase (left.begin() + static_cast<long> (e));
                put (ended[e].groupEnd, ended[e].beamed, false, left);
                return;
            }
        for (const Fraction span : { d * Fraction (2), Fraction (1) })
            if ((t * Fraction (span.d, span.n)).d == 1 && (span == d * Fraction (2) || d < Fraction (1, 2))) put (t + span, 0, true, ended);
    };
    column = [&] (size_t c, const std::vector<Open>& open, Fraction last, int breaks, int net) {
        if (++steps > most || breaks > best) return;
        if (c == columns.size())
        {
            int full = 0;
            for (const auto& e : open) { if (midGroup (e)) return; if (e.end == length) ++full; else ++breaks; }
            // Every voice stopping at one moment is a short bar (an upbeat), or a time signature misread.
            const bool brief = full == 0 && std::all_of (open.begin(), open.end(), [&] (const Open& o) { return o.end == open.front().end; });
            if (brief) breaks -= static_cast<int> (open.size()) - 1;
            if ((full == 0 && ! brief) || breaks > best) return;
            if (breaks < best) answers.clear();
            best = breaks;
            if (std::none_of (answers.begin(), answers.end(), [&] (const Answer& a) { return a.dots == dots && a.places == now; })) answers.push_back ({ dots, now, brief });
            return;
        }
        const int here = static_cast<int> (columns[c].stems.size());
        // a head moved aside, of the beat before
        if (columns[c].touches && c > 0 && (! columns[c].known || *columns[c].known == last))
            start (c, 0, last, open, {}, breaks + (last == Fraction (0) ? 0 : std::abs (net - here) - std::abs (net)), net - here);
        auto begin = [&] (Fraction t) {
            if (! (t < length)) return;
            int stopped = 0;
            std::vector<Open> then, ended;
            for (const auto& e : open)
            {
                if (e.end == t) { ended.push_back (e); continue; }
                if (! (e.end < t)) { then.push_back (e); continue; }
                if (midGroup (e)) return;
                ++stopped;
            }
            const int more = static_cast<int> (ended.size()) - here;
            start (c, 0, t, then, ended, breaks + (c == 0 && t == Fraction (0) ? 0 : stopped + std::abs (more)), more);
        };
        if (columns[c].known) { if (c == 0 || last < *columns[c].known) begin (*columns[c].known); return; }
        if (c == 0) { begin (Fraction (0)); return; }
        std::vector<Fraction> times;
        for (const auto& e : open) if (last < e.end && std::find (times.begin(), times.end(), e.end) == times.end()) times.push_back (e.end);
        for (const auto& t : times) begin (t);
    };
    std::function<void (size_t)> choose = [&] (size_t k) {
        if (k == shared.size()) { column (0, {}, Fraction (0), 0, 0); return; }
        const auto& s = shared[k];
        choose (k + 1);
        if (dots.count (s.has) || dots.count (s.other)) return;
        dots[s.other] = item (s.has).dots;
        choose (k + 1);
        if (s.only) { dots[s.has] = 0; choose (k + 1); dots.erase (s.has); }
        dots.erase (s.other);
    };
    choose (0);
    // With triplets when nothing fits without, or only a bar full of breaks does.
    if (steps <= most && (answers.empty() || best > 1))
    {
        const auto plainly = answers;
        const int plainBest = best;
        answers.clear();
        best = plainly.empty() ? best : best - 1;
        triplets = true;
        steps = 0;
        choose (0);
        if (answers.empty() && ! plainly.empty()) { answers = plainly; best = plainBest; steps = 0; }
    }
    // Where only the dot's owner is open: no note begins off every beat its printed values
    // reach (a 16th on the fourth 32nd, with no 32nd in the bar), if another answer has none.
    const bool byDots = std::all_of (answers.begin(), answers.end(), [&] (const Answer& a) {
        return std::count_if (answers.begin(), answers.end(), [&] (const Answer& b) { return b.dots == a.dots; }) == 1; });
    if (answers.size() > 1 && ! triplets && byDots)
    {
        Fraction least (8);
        for (int ii : list) least = std::min (least, baseDuration (item (ii).type));
        std::vector<Answer> even;
        for (const auto& a : answers)
            if (std::all_of (a.places.begin(), a.places.end(), [&] (const auto& p) { return item (p.first).tuplet.active() || p.second.at.d % 3 == 0 || (p.second.at / least).d == 1; })) even.push_back (a);
        if (even.size() == 1) answers = even;
    }
    out.answers = steps > most || std::any_of (answers.begin(), answers.end(), [] (const Answer& a) { return a.brief; }) ? 0 : static_cast<int> (answers.size());
    if (std::getenv ("ANS_DEBUG_SETTLE") != nullptr)
    {
        std::fprintf (stderr, "SETTLE page %d staves %d-%d bar %d length %s: %d answers, %d breaks, %d steps\n", page.number + 1, sys.staves[static_cast<size_t> (first)], sys.staves[static_cast<size_t> (end - 1)], bar + 1, length.str().c_str(), out.answers, best, steps);
        for (const auto& c : columns)
        {
            std::fprintf (stderr, "   x%.1f%s%s known %s:", item (c.items.front()).x, c.aside ? " aside" : "", c.touches ? " touches" : "", c.known ? c.known->str().c_str() : "-");
            for (int ii : c.stems) std::fprintf (stderr, "  %d:%s%s", item (ii).staff, item (ii).rest ? "R" : "", itemDuration (item (ii)).str().c_str());
            std::fprintf (stderr, "\n");
        }
    }
    out.breaks = best;
    if (out.answers != 1) return out;
    out.dots = answers.front().dots;
    std::set<int> alone;       // the kinds of notes in triplets with nothing plain beside them
    for (const auto& column : columns)
        for (int ii : column.items)
        {
            // (a chord written on two staves is one stem, and two items)
            const int by = *std::find_if (column.stems.begin(), column.stems.end(), [&] (int o) { return o == ii || (item (ii).stem >= 0 && item (o).stem == item (ii).stem); });
            const auto& place = answers.front().places.at (by);
            at[ii] = place.at;
            // Notes that are triplets in every voice at once line up just as well as anything else would.
            if (place.triplet && ! column.known && std::none_of (answers.front().places.begin(), answers.front().places.end(), [&] (const auto& p) {
                    return ! p.second.triplet && ! item (p.first).rest && ! (place.at < p.second.at) && place.at < p.second.at + itemDuration (item (p.first)); }))
                alone.insert (item (ii).type);
            if (place.triplet) out.triplets[ii] = { 3, 2, place.start, place.stop, false, false };
        }
    out.confirmed = alone.size() < 2;
    // Equal notes under one beam, some of them triplets and some not, with no number: a guess.
    for (const auto& [a, t] : out.triplets)
        for (int b : list)
            if (out.triplets.count (b) == 0 && ! item (b).rest && ! item (b).tuplet.active() && item (b).type == item (a).type && oneBeam (a, b)) out.confirmed = false;
    return out;
}

// 8va, 8vb, 15ma and 22ma lines over one staff of a system (0016).
//
// The sign says how many octaves, a dashed line from it says how far, and
// the small hook at the line's end points at the staff it is for: down for
// a line above its staff (sounding higher), up for one below (lower). Notes
// under the line are moved, and the line itself is kept for the MusicXML.
// When the ink does not say one of these, nothing is moved and every bar
// the line could cover is marked.
void PageReader::readOctaveLines (const System& sys, int k, const std::function<int (double)>& barOf,
                                  std::vector<StaffBar>& bars, StaffState& st) const
{
    const int si = sys.staves[static_cast<size_t> (k)];
    const auto& staff = layout.staves[static_cast<size_t> (si)];
    const double sp = staff.space;

    struct Sign { Box box; int octaves = 1; int side = 0; };   // side: 1 the sign itself says up, -1 down
    std::vector<Sign> signs;
    auto side = [] (const std::string& n) {
        if (n.find ("Bassa") != std::string::npos || n.find ("vb") != std::string::npos || n.find ("mb") != std::string::npos) return -1;
        return n.find ("Alta") != std::string::npos || n.find ("va") != std::string::npos || n.find ("ma") != std::string::npos ? 1 : 0;
    };
    for (const auto& g : page.glyphs)
    {
        const int octaves = g.name.rfind ("ottava", 0) == 0 ? 1 : g.name.rfind ("quindicesima", 0) == 0 ? 2 : g.name.rfind ("ventiduesima", 0) == 0 ? 3 : 0;
        // "quindicesima" and "ventiduesima" end in "ma" without meaning a side.
        const auto rest = g.name.substr (octaves == 1 ? 6 : octaves > 1 ? 12 : 0);
        if (octaves > 0) signs.push_back ({ g.box, octaves, side (rest) });
    }
    for (const auto& t : page.texts)
    {
        const int octaves = t.text.rfind ("8v", 0) == 0 ? 1 : t.text.rfind ("15m", 0) == 0 ? 2 : t.text.rfind ("22m", 0) == 0 ? 3 : 0;
        if (octaves > 0) signs.push_back ({ t.box, octaves, side (t.text) });
    }
    std::sort (signs.begin(), signs.end(), [] (const Sign& a, const Sign& b) { return a.box.x0 < b.box.x0; });

    // After a sign whose line could not be followed: a dashed line that is here
    // from the beginning of this one may be the rest of it.
    bool lost = false;
    if (st.lostOctaves && ! bars.empty())
        for (const auto& s : page.segments)
        {
            const double y = (s.a.y + s.b.y) * 0.5;
            if (! s.dashed || ! s.horizontal() || s.length() < 4 * sp || s.minX() > bars.front().box.x0 + 12 * sp || s.maxX() < bars.front().box.x0 + 4 * sp) continue;
            if (y < staff.top() - 12 * sp || y > staff.bottom() + 12 * sp || (y > staff.top() && y < staff.bottom())) continue;
            for (auto& b : bars)
                if (b.box.x0 < s.maxX())
                    b.problems.push_back ({ Issue::Error, "An octave line that could not be followed may run on here, so notes may be an octave off." });
            lost = lost || s.maxX() > bars.back().box.x1 - 2.5 * sp;
        }

    bool continued = false;
    int leftOpen = 0;
    double lastEnd = -1e9;
    for (const auto& sign : signs)
    {
        // The dashed line that starts at the sign, and the hook that ends it.
        const Segment* line = nullptr;
        for (const auto& s : page.segments)
        {
            if (! s.dashed || ! s.horizontal() || s.minX() < sign.box.x1 - 0.5 * sp || s.minX() > sign.box.x1 + 2.5 * sp) continue;
            const double y = (s.a.y + s.b.y) * 0.5;
            if (y < sign.box.y0 - 0.5 * sp || y > sign.box.y1 + 0.5 * sp) continue;
            if (line == nullptr || s.minX() < line->minX()) line = &s;
        }
        int hook = 0;   // 1 points down the page, -1 up it
        if (line != nullptr)
            for (const auto& s : page.segments)
            {
                if (! s.vertical() || s.length() < 0.4 * sp || s.length() > 4 * sp || std::abs (s.a.x - line->maxX()) > 0.35 * sp) continue;
                const double y = (line->a.y + line->b.y) * 0.5;
                if (std::abs (s.minY() - y) < 0.35 * sp) hook = 1;
                else if (std::abs (s.maxY() - y) < 0.35 * sp) hook = -1;
            }

        // Which staff it is for.
        const double x = sign.box.cx(), y = sign.box.cy();
        int owner = nearestStaff (x, y);
        const int says = hook != 0 ? hook : sign.side;
        if (owner >= 0 && says != 0)
        {
            const auto& near = layout.staves[static_cast<size_t> (owner)];
            const bool isAbove = y < near.middle();
            if (isAbove != (says > 0))
            {
                // The nearest staff is on the wrong side of the line: it is the next one's.
                int other = -1;
                for (size_t i = 0; i < layout.staves.size(); ++i)
                {
                    const auto& c = layout.staves[i];
                    if (x < c.x0 - 5 * c.space || x > c.x1 + 3 * c.space || (says > 0 ? c.top() < y : c.bottom() > y)) continue;
                    if (other < 0 || std::abs (c.middle() - y) < std::abs (layout.staves[static_cast<size_t> (other)].middle() - y)) other = static_cast<int> (i);
                }
                owner = other;
            }
        }
        // Between two staves, with neither a hook (it comes on a later line) nor
        // a sign that says so: it is for the staff under it. Over a piano or its
        // like, under a single staff, that is sure; elsewhere both are told (0035).
        if (says == 0)
            for (size_t i = 0; i + 1 < sys.staves.size(); ++i)
            {
                const auto& upper = layout.staves[static_cast<size_t> (sys.staves[i])];
                const auto& lower = layout.staves[static_cast<size_t> (sys.staves[i + 1])];
                if (y < upper.middle() || y > lower.middle()) continue;
                owner = sys.staves[i + 1];
                auto stavesOf = [&] (size_t at) { return std::count (sys.partOfStaff.begin(), sys.partOfStaff.end(), sys.partOfStaff[at]); };
                if (stavesOf (i) == 1 && stavesOf (i + 1) > 1) break;
                if (si == sys.staves[i] || si == owner)
                    for (auto& b : bars)
                        if (b.box.x1 > x && b.box.x0 < (line != nullptr ? line->maxX() : sign.box.x1))
                            b.problems.push_back ({ Issue::Warning, "The octave line between these two staves does not show which it is for; it was read for the lower one. Check it.", { sign.box } });
            }
        if (owner != si) continue;

        const int from = barOf (x);
        if (from < 0) continue;
        const int up = y < staff.middle() ? 1 : -1;
        const bool toTheEnd = line != nullptr && hook == 0 && line->maxX() > bars.back().box.x1 - 2.5 * sp;
        const bool sidesAgree = sign.side == 0 || sign.side == up;
        if (line == nullptr || (hook == 0 && ! toTheEnd) || ! sidesAgree || sign.box.x0 < lastEnd)
        {
            for (size_t b = static_cast<size_t> (from); b < bars.size(); ++b)
                if (line == nullptr || bars[b].box.x0 < line->maxX())
                    bars[b].problems.push_back ({ Issue::Error, "An octave line (8va or similar) here could not be followed, so notes under it may be an octave off." });
            lost = lost || line == nullptr;
            continue;
        }

        const double x0 = sign.box.x0 - 0.75 * sp, x1 = line->maxX();
        lastEnd = x1;
        if (st.openOctaves == up * sign.octaves && ! continued && leftOpen == 0) continued = true;
        const int octaves = up * sign.octaves;
        struct End { int bar = -1; Fraction at; };
        End first, last;
        for (size_t b = 0; b < bars.size(); ++b)
        {
            std::vector<Box> unsure;
            for (auto& e : bars[b].events)
            {
                if (e.x < x0 || e.x > x1) continue;
                if (hook != 0 && ! e.rest && e.x > x1 - 0.3 * sp) unsure.push_back (e.box);
                for (auto& n : e.notes) n.pitch.octave += octaves;
                if (first.bar < 0 || (first.bar == static_cast<int> (b) && e.offset < first.at)) first = { static_cast<int> (b), e.offset };
                const Fraction end = e.offset + e.duration;
                if (last.bar < static_cast<int> (b) || end > last.at) last = { static_cast<int> (b), end };
            }
            // A line under two voices is often for the low one alone, and nothing
            // printed says which is meant (0035).
            if (up < 0)
            {
                std::vector<Box> both;
                const auto& es = bars[b].events;
                auto under = [&] (const auto& e) { return e.x >= x0 && e.x <= x1 && ! e.rest && ! e.grace; };
                for (const auto& e : es)
                    if (under (e) && std::any_of (es.begin(), es.end(), [&] (const auto& f) { return &e != &f && under (f) && e.offset < f.offset + f.duration && f.offset < e.offset + e.duration; }))
                        both.push_back (e.box);
                if (! both.empty()) bars[b].problems.push_back ({ Issue::Warning, "The octave line is under two voices; all of it was read an octave lower, but it may be for the low voice alone. Check it.", both });
            }
            if (! unsure.empty()) bars[b].problems.push_back ({ Issue::Warning, "An octave line ends right at a note; check whether it is under the line.", unsure });
        }
        if (first.bar < 0) continue;
        Direction d;
        d.below = up < 0;
        d.octaveShift = octaves;
        d.offset = first.at;
        bars[static_cast<size_t> (first.bar)].directions.push_back (d);
        d.octaveStop = true;
        d.offset = last.at;
        bars[static_cast<size_t> (last.bar)].directions.push_back (d);
        if (toTheEnd) leftOpen = octaves;
    }

    if (st.openOctaves != 0 && ! continued && ! bars.empty())
        bars.front().problems.push_back ({ Issue::Error, "An octave line runs on from the line before, but its sign is not repeated here; notes here may be an octave off." });
    st.openOctaves = leftOpen;
    st.lostOctaves = lost;
}

// Per staff of the system, how far down the words sung to it reach; 0 for a
// staff without any. Four words or more on one line under a staff are lyrics.
std::vector<double> PageReader::lyricsUnder (const System& sys) const
{
    std::vector<double> out (sys.staves.size(), 0.0);
    for (size_t k = 0; k < sys.staves.size(); ++k)
    {
        const auto& st = layout.staves[static_cast<size_t> (sys.staves[k])];
        const double end = k + 1 < sys.staves.size() ? layout.staves[static_cast<size_t> (sys.staves[k + 1])].top() : st.bottom() + 7 * st.space;   // the page's foot may come next
        std::vector<const Text*> words;
        for (const auto& t : page.texts)
            if (t.box.cy() > st.bottom() && t.box.cy() < end && t.box.cx() > st.x0 && t.box.cx() < st.x1
                && std::any_of (t.text.begin(), t.text.end(), [] (char c) { return std::isalpha (static_cast<unsigned char> (c)) != 0; }))
                words.push_back (&t);
        for (const auto* t : words)
            if (std::count_if (words.begin(), words.end(), [&] (const Text* o) { return std::abs (o->box.cy() - t->box.cy()) < 0.6 * st.space; }) >= 4)
                out[k] = std::max (out[k], t->box.cy());
    }
    return out;
}

// Which staff of the system (its index) a dynamic or a hairpin at height y is
// for, or -1. Engravers put them under the staff they are for, often half way
// to the next one or further; over it where words are sung under it.
int PageReader::staffOfMark (const System& sys, const std::vector<double>& lyrics, double y) const
{
    int above = -1, below = -1;
    for (size_t k = 0; k < sys.staves.size(); ++k)
    {
        const auto& st = layout.staves[static_cast<size_t> (sys.staves[k])];
        if (y >= st.top() && y <= st.bottom()) return static_cast<int> (k);
        if (st.bottom() < y) above = static_cast<int> (k);
        else if (below < 0) below = static_cast<int> (k);
    }
    auto staff = [&] (int k) -> const Staff& { return layout.staves[static_cast<size_t> (sys.staves[static_cast<size_t> (k)])]; };
    if (above < 0 || below < 0)
    {
        const int k = above < 0 ? below : above;
        if (k < 0) return -1;
        const double away = above < 0 ? staff (k).top() - y : y - staff (k).bottom();
        return away < 14 * staff (k).space ? k : -1;
    }
    const double fromAbove = y - staff (above).bottom(), fromBelow = staff (below).top() - y;
    const bool sungAbove = lyrics[static_cast<size_t> (above)] > 0, sungBelow = lyrics[static_cast<size_t> (below)] > 0;
    // Just under the words is still theirs; over the next staff is that staff's.
    if (sungAbove) return y - lyrics[static_cast<size_t> (above)] < 0.6 * fromBelow ? above : below;
    if (sungBelow) return fromBelow < fromAbove ? below : above;
    return fromBelow < 0.4 * fromAbove ? below : above;
}

// Hairpins (0019): two thin strokes that share both their ends' places and
// open towards one side.
//
// One begins at the last note, in any staff of the system, that is not after
// its left end - or with the dynamic it follows ("p <"), which pushes it to the
// right of the note both belong to. It ends where the first note after its right
// end begins, or with the bar; LilyPond's end differently (below).
void PageReader::readHairpins (const System& sys, const std::function<int (double)>& barOf, const std::vector<DynamicRead>& dynamics,
                               const std::vector<double>& lyrics, SystemRead& out) const
{
    const auto bars = static_cast<size_t> (out.bars);
    if (bars == 0) return;
    const double systemSpace = layout.staves[static_cast<size_t> (sys.staves.front())].space;

    // Where each beat of each bar stands, over all the staves.
    struct Column { double x, right; Fraction at; double dot = -1; };   // dot: the right edge of its dots, on LilyPond's pages
    std::vector<std::vector<Column>> columns (bars);
    std::vector<Fraction> length (bars);
    for (const auto& staff : out.staves)
        for (size_t b = 0; b < bars; ++b)
            for (const auto& e : staff[b].events)
            {
                if (e.grace) continue;
                if (e.offset + e.duration > length[b]) length[b] = e.offset + e.duration;
                if (e.measureRest || e.hidden || e.box.empty()) continue;
                double dot = -1;
                if (page.lilyPond && e.dots > 0)   // LilyPond draws hairpins past these too
                    for (const auto& g : page.glyphs)
                        if (g.name == "augmentationDot" && g.box.cy() > e.box.y0 - systemSpace && g.box.cy() < e.box.y1 + systemSpace
                            && g.box.x0 > e.box.x1 && g.box.x0 < e.box.x1 + 1.5 * systemSpace) dot = std::max (dot, g.box.x1);
                auto& list = columns[b];
                const auto same = std::find_if (list.begin(), list.end(), [&] (const Column& c) { return c.at == e.offset; });
                if (same == list.end()) list.push_back ({ e.box.x0, e.box.x1, e.offset, dot });
                else { same->x = std::min (same->x, e.box.x0); same->right = std::max (same->right, e.box.x1); same->dot = std::max (same->dot, dot); }
            }
    for (auto& list : columns) std::sort (list.begin(), list.end(), [] (const Column& a, const Column& b) { return a.at < b.at; });

    struct Hairpin { double x0, x1, y, left, right; };   // y: its middle; left, right: how open each end is
    std::vector<Hairpin> found;
    std::vector<const Segment*> strokes;
    for (const auto& s : page.segments)
        if (! s.dashed && s.thickness < 0.35 * systemSpace && std::abs (s.dx()) > systemSpace && std::abs (s.dy()) > 0.12 * systemSpace && std::abs (s.dy()) < 0.6 * std::abs (s.dx()))
            strokes.push_back (&s);
    std::vector<bool> used (strokes.size(), false);
    for (size_t i = 0; i < strokes.size(); ++i)
        for (size_t j = i + 1; j < strokes.size() && ! used[i]; ++j)
        {
            const auto& a = *strokes[i];
            const auto& b = *strokes[j];
            if (used[j] || std::abs (a.minX() - b.minX()) > 0.3 * systemSpace || std::abs (a.maxX() - b.maxX()) > 0.3 * systemSpace) continue;
            const double x0 = std::max (a.minX(), b.minX()), x1 = std::min (a.maxX(), b.maxX());
            const double left = b.yAt (x0) - a.yAt (x0), right = b.yAt (x1) - a.yAt (x1);
            const double wide = std::max (std::abs (left), std::abs (right)), narrow = std::min (std::abs (left), std::abs (right));
            if (wide < 0.4 * systemSpace || wide > 5 * systemSpace || wide - narrow < 0.2 * systemSpace) continue;
            if (narrow > 0.1 * systemSpace && (left > 0) != (right > 0)) continue;   // they cross
            const double tilt = std::abs ((a.yAt (x1) + b.yAt (x1)) - (a.yAt (x0) + b.yAt (x0))) * 0.5;
            if (tilt > 0.5 * (wide - narrow) + 0.05 * (x1 - x0)) continue;
            used[i] = used[j] = true;
            found.push_back ({ x0, x1, (a.yAt (x0) + b.yAt (x0) + a.yAt (x1) + b.yAt (x1)) * 0.25, std::abs (left), std::abs (right) });
        }
    std::sort (found.begin(), found.end(), [] (const Hairpin& a, const Hairpin& b) { return a.x0 < b.x0; });

    auto startAt = [&] (int bar, double x, double sp) {
        const auto& list = columns[static_cast<size_t> (bar)];
        Fraction at;
        if (! list.empty()) at = list.front().at;
        for (const auto& c : list) if (c.x <= x + 0.9 * sp) at = c.at;
        return at;
    };

    std::vector<std::pair<int, double>> placed;   // the staff, and where each ends
    for (const auto& h : found)
    {
        if (std::getenv ("ANS_DEBUG_HAIRPINS") != nullptr)
            std::fprintf (stderr, "HAIRPIN page %d x %.1f-%.1f y %.1f open %.1f %.1f\n", page.number + 1, h.x0, h.x1, h.y, h.left, h.right);
        // Its staff: that of a dynamic in line with it, or the nearest.
        const DynamicRead* before = nullptr;
        const DynamicRead* beside = nullptr;
        for (const auto& d : dynamics)
        {
            if (std::abs (d.box.cy() - h.y) > 1.5 * systemSpace) continue;
            if (d.box.x1 <= h.x0 + 0.5 * systemSpace && h.x0 - d.box.x1 < 1.5 * systemSpace) before = &d;
            else if (d.box.x0 >= h.x1 - 0.5 * systemSpace && d.box.x0 - h.x1 < 1.5 * systemSpace) beside = &d;
        }
        int k = before != nullptr ? before->staff : beside != nullptr ? beside->staff : -1;
        if (k < 0)
        {
            const int si = nearestStaff ((h.x0 + h.x1) * 0.5, h.y);
            if (std::find (sys.staves.begin(), sys.staves.end(), si) == sys.staves.end()) continue;   // another system's
            k = staffOfMark (sys, lyrics, h.y);
        }
        if (k < 0) continue;
        const auto& staff = layout.staves[static_cast<size_t> (sys.staves[static_cast<size_t> (k)])];
        const double sp = staff.space;
        auto& mine = out.staves[static_cast<size_t> (k)];

        int from = barOf (h.x0);
        if (from < 0) from = h.x0 < mine.front().box.x0 ? 0 : -1;
        int to = barOf (h.x1 - 0.3 * sp);
        if (to < 0) to = h.x1 >= mine.back().box.x1 - 0.3 * sp ? static_cast<int> (bars) - 1 : -1;
        if (from < 0 || to < from) continue;

        Direction d;
        d.below = h.y > staff.middle();
        d.hairpin = h.right > h.left ? 1 : -1;
        if (before != nullptr) { from = before->bar; d.offset = before->offset; }
        else d.offset = startAt (from, h.x0, sp);
        Direction stop = d;
        stop.hairpinStop = true;
        stop.offset = length[static_cast<size_t> (to)];
        for (const auto& c : columns[static_cast<size_t> (to)])
            if (c.x >= h.x1 - 0.2 * sp || (page.lilyPond && (std::abs (c.right - h.x1) < 0.02 * sp || std::abs (c.dot - h.x1) < 0.2 * sp))) { stop.offset = c.at; break; }
        // LilyPond draws one to the right edge of the note it ends on, and two that
        // meet ("< >") share the note between them. MuseScore stops short of it.
        for (const auto& next : found)
            if (page.lilyPond && std::abs (next.y - h.y) < sp && next.x0 >= h.x1 - 0.1 * sp && next.x0 - h.x1 < 1.5 * sp && barOf (next.x0) == to)
                stop.offset = startAt (to, next.x0, sp);
        if (to == from && stop.offset <= d.offset)
        {
            mine[static_cast<size_t> (from)].problems.push_back ({ Issue::Warning, "A hairpin here could not be placed over any notes, and was left out.",
                                                                   { { h.x0, h.y - 0.5 * std::max (h.left, h.right), h.x1, h.y + 0.5 * std::max (h.left, h.right) } } });
            continue;
        }
        // Two over the same notes of one staff: one is another staff's, or a slip in the print.
        if (std::any_of (placed.begin(), placed.end(), [&] (const auto& p) { return p.first == k && p.second > h.x0 + sp; }))
        {
            mine[static_cast<size_t> (from)].problems.push_back ({ Issue::Warning, "Two hairpins stand over the same notes here. The first was kept and the second left out: check which is meant, and for which staff.",
                                                                   { { h.x0, h.y - 0.5 * std::max (h.left, h.right), h.x1, h.y + 0.5 * std::max (h.left, h.right) } } });
            continue;
        }
        placed.push_back ({ k, h.x1 });
        // The closed end of a whole hairpin is a point. Drawn open, it is one half of a hairpin.
        d.hairpinCut = d.hairpin > 0 && h.left > 0.2 * sp;
        stop.hairpinCut = d.hairpin < 0 && h.right > 0.2 * sp;
        mine[static_cast<size_t> (from)].directions.push_back (d);
        mine[static_cast<size_t> (to)].directions.push_back (stop);
    }
}

SystemRead PageReader::readSystem (int systemIndex, std::vector<StaffState>& state, const std::vector<int>& stateIndexOfStaff)
{
    const auto& sys = layout.systems[static_cast<size_t> (systemIndex)];
    SystemRead out;
    out.page = page.number;
    out.parts = sys.parts;
    out.partOfStaff = sys.partOfStaff;

    auto ranges = barRanges (sys);
    const int nStaves = static_cast<int> (sys.staves.size());

    // Bars with nothing but signatures in them are not bars: the space
    // before a start-repeat at the opening of a system, or the courtesy
    // signatures after the last barline.
    auto hasMusicIn = [&] (double x0, double x1) {
        for (const auto& it : items)
        {
            if (it.x < x0 || it.x >= x1) continue;
            for (int si : sys.staves)
                if (it.staff == si) return true;
        }
        // a multi-bar rest
        for (size_t i = 0; i < page.glyphs.size(); ++i)
            if (page.glyphs[i].name == "restHBar" && page.glyphs[i].box.cx() >= x0 && page.glyphs[i].box.cx() < x1) return true;
        for (size_t i = 0; i < page.segments.size(); ++i)
        {
            const auto& s = page.segments[i];
            if (! s.horizontal (0.01) || s.minX() < x0 || s.maxX() > x1) continue;
            for (int si : sys.staves)
            {
                const auto& st = layout.staves[static_cast<size_t> (si)];
                if (s.thickness > restBarThickness * st.space && std::abs ((s.a.y + s.b.y) * 0.5 - st.middle()) < 0.6 * st.space && s.length() > 2 * st.space) return true;
            }
        }
        return false;
    };
    std::vector<int> barColumnLeft;   // the BarColumn at each kept bar's left (-1: the system's start)
    {
        auto columnAt = [&] (double x) {
            for (size_t c = 0; c < sys.bars.size(); ++c)
                if (std::abs (sys.bars[c].x() - x) < 0.5) return static_cast<int> (c);
            return -1;
        };
        std::vector<BarRange> kept;
        std::vector<int> left;
        int carriedLeft = -2;
        for (size_t r = 0; r < ranges.size(); ++r)
        {
            const bool music = hasMusicIn (ranges[r].x0, ranges[r].x1);
            if (! music && kept.empty() && r + 1 < ranges.size())
            {
                // The opening before a start-repeat: part of the first bar.
                carriedLeft = columnAt (ranges[r].x1);
                ranges[r + 1].x0 = ranges[r].x0;
                continue;
            }
            if (! music && r + 1 == ranges.size() && r > 0) continue;   // courtesy signatures
            if (! music && r + 1 < ranges.size())
            {
                // Between the end of one repeat and the start of the next, a new key or
                // time: part of the bar that follows (0031).
                const int from = columnAt (ranges[r].x0), to = columnAt (ranges[r].x1);
                if (from >= 0 && to >= 0 && sys.bars[static_cast<size_t> (from)].dotsBefore && ! sys.bars[static_cast<size_t> (from)].dotsAfter
                    && sys.bars[static_cast<size_t> (to)].dotsAfter && ! sys.bars[static_cast<size_t> (to)].dotsBefore)
                {
                    carriedLeft = to;
                    ranges[r + 1].x0 = ranges[r].x0;
                    continue;
                }
            }
            kept.push_back (ranges[r]);
            left.push_back (carriedLeft != -2 ? carriedLeft : columnAt (ranges[r].x0));
            carriedLeft = -2;
        }
        ranges = kept;
        barColumnLeft = left;
    }
    out.bars = static_cast<int> (ranges.size());
    out.staves.assign (static_cast<size_t> (nStaves), std::vector<StaffBar> (ranges.size()));
    out.leftBar.assign (ranges.size(), {});
    out.rightBar.assign (ranges.size(), {});
    out.hasLeft.assign (ranges.size(), false);

    // Barline styles and repeats.
    for (size_t r = 0; r < ranges.size(); ++r)
    {
        const int leftCol = barColumnLeft[r];
        if (leftCol >= 0 && static_cast<size_t> (leftCol) < sys.bars.size())
        {
            const auto& b = sys.bars[static_cast<size_t> (leftCol)];
            if (b.dotsAfter)
            {
                out.hasLeft[r] = true;
                out.leftBar[r].repeat = true;
                out.leftBar[r].style = BarStyle::HeavyLight;
            }
        }
        // the column at this range's right edge
        for (const auto& b : sys.bars)
            if (std::abs (b.x() - ranges[r].x1) < 0.5)
            {
                out.rightBar[r].style = b.style;
                if (b.dotsBefore) { out.rightBar[r].repeat = true; out.rightBar[r].style = BarStyle::LightHeavy; }
                if (b.dotsAfter && r + 1 < ranges.size())
                {
                    out.hasLeft[r + 1] = true;
                    out.leftBar[r + 1].repeat = true;
                    out.leftBar[r + 1].style = BarStyle::HeavyLight;
                    if (! b.dotsBefore) out.rightBar[r].style = BarStyle::Regular;
                }
            }
    }

    out.voltas = findVoltas (page, layout, sys, ranges);

    auto barOf = [&] (double x) {
        for (size_t r = 0; r < ranges.size(); ++r)
            if (x >= ranges[r].x0 - 0.01 && x < ranges[r].x1) return static_cast<int> (r);
        return -1;
    };

    std::vector<TimeSignature> startTime;
    for (int k = 0; k < nStaves; ++k) startTime.push_back (state[static_cast<size_t> (stateIndexOfStaff[static_cast<size_t> (k)])].time);
    out.openingClef.assign (static_cast<size_t> (nStaves), Clef {});

    for (int k = 0; k < nStaves; ++k)
    {
        const int si = sys.staves[static_cast<size_t> (k)];
        const auto& staff = layout.staves[static_cast<size_t> (si)];
        const double sp = staff.space;
        auto& st = state[static_cast<size_t> (stateIndexOfStaff[static_cast<size_t> (k)])];
        auto& bars = out.staves[static_cast<size_t> (k)];
        for (size_t r = 0; r < ranges.size(); ++r)
        {
            bars[r].page = page.number;
            bars[r].box = { ranges[r].x0, staff.top() - 2 * sp, ranges[r].x1, staff.bottom() + 2 * sp };
        }

        // --- clefs, by position
        struct ClefAt { double x; Clef clef; Box box; };
        std::vector<ClefAt> clefs;
        for (size_t i = 0; i < page.glyphs.size(); ++i)
        {
            const auto& g = page.glyphs[i];
            if (glyphStaff[i] != si || ! isClefName (g.name)) continue;
            Clef c = clefFor (g.name, staff.stepAt (g.origin.y));
            // LilyPond prints an octave clef's "8" as a small digit of its own.
            for (size_t j = 0; j < page.glyphs.size(); ++j)
            {
                const auto& d = page.glyphs[j];
                if (timeDigit (d.name) != 8) continue;
                if (d.size > 0.75 * 4.0 * sp) continue;
                if (d.box.cx() < g.box.x0 - 0.3 * sp || d.box.cx() > g.box.x1 + 0.3 * sp) continue;
                if (d.box.y0 >= g.box.y1 - 0.5 * sp && d.box.y0 <= g.box.y1 + 1.5 * sp) { c.octave = -1; glyphUsed[j] = true; }
                else if (d.box.y1 <= g.box.y0 + 0.5 * sp && d.box.y1 >= g.box.y0 - 1.5 * sp) { c.octave = 1; glyphUsed[j] = true; }
            }
            // ... or as a number in a text font ("8", "15").
            for (const auto& t : page.texts)
            {
                // It stands centred on the clef (LilyPond: within 0.3 of a space).
                // The number of bar 8 or 15 stands over the line's beginning, off to
                // the left, and says nothing about octaves.
                if (t.text != "8" && t.text != "15") continue;
                if (std::abs (t.box.cx() - g.box.cx()) > 0.45 * sp) continue;
                const int by = t.text == "8" ? 1 : 2;
                if (t.box.y0 >= g.box.y1 - 0.7 * sp && t.box.y0 <= g.box.y1 + 1.5 * sp) c.octave = -by;
                else if (t.box.y1 <= g.box.y0 + 0.7 * sp && t.box.y1 >= g.box.y0 - 1.5 * sp) c.octave = by;
            }
            clefs.push_back ({ g.box.x0, c, g.box });
            glyphUsed[i] = true;
        }
        std::sort (clefs.begin(), clefs.end(), [] (const ClefAt& a, const ClefAt& b) { return a.x < b.x; });
        // A clef on a line no such clef stands on is not this staff's: it is printed
        // under it (or over it) for a second voice's low notes, beside the staff's own.
        for (size_t c = 0; c < clefs.size();)
        {
            const auto& clef = clefs[c].clef;
            if (! ((clef.sign == ClefSign::F && clef.line < 3) || (clef.sign == ClefSign::G && (clef.line < 1 || clef.line > 2)))) { ++c; continue; }
            for (auto& b : bars)   // the bar it stands in, and the one it may stand before
                if (b.box.x1 > clefs[c].x && b.box.x0 < clefs[c].x + 6 * sp)
                    b.problems.push_back ({ Issue::Warning, "A second clef is printed off the staff, for some of the notes here only; all were read by the staff's own clef. Check the lowest and highest ones.", { clefs[c].box } });
            clefs.erase (clefs.begin() + static_cast<std::ptrdiff_t> (c));
        }
        // A clef printed in the same place as a note, over or under it, comes
        // after that note: one for it would stand before it.
        for (auto& ca : clefs)
            for (const auto& h : heads)
            {
                if (h.staff != si || h.small || h.x0 < ca.x - 0.01 || h.x0 > ca.x + 1.0 * sp) continue;
                const int b = barOf (ca.x);
                if (b >= 0) bars[static_cast<size_t> (b)].problems.push_back ({ Issue::Warning, "A clef and a note are printed in the same place; the note was read by the clef before. Check it.", { page.glyphs[static_cast<size_t> (h.glyph)].box } });
                ca.x = h.x1;
                break;
            }
        bool openingClef = ! clefs.empty() && clefs.front().x < (ranges.empty() ? sys.x1 : ranges.front().x0 + 4 * sp);
        if (! openingClef && ! st.clefKnown)
            bars.empty() ? void() : bars[0].problems.push_back ({ Issue::Warning, "No clef at the start of the staff; read as a treble clef." });
        if (! st.clefKnown && ! bars.empty())
            for (size_t i = 0; i < page.glyphs.size(); ++i)
                if (glyphStaff[i] == si && page.glyphs[i].name == "gClef8vbParens" && page.glyphs[i].box.x0 < ranges.front().x0 + 4 * sp)
                    bars[0].problems.push_back ({ Issue::Warning, "The clef has an 8 in brackets: the part may be sung an octave lower. It was read as written.", { page.glyphs[i].box } });
        if (openingClef) { st.clef = clefs.front().clef; st.clefKnown = true; }
        out.openingClef[static_cast<size_t> (k)] = st.clef;
        auto clefAt = [&] (double x) {
            Clef c = st.clef;
            for (const auto& ca : clefs)
                if (ca.x <= x) c = ca.clef;
            return c;
        };

        // --- time signatures, by bar
        {
            std::vector<int> digits;
            for (size_t i = 0; i < page.glyphs.size(); ++i)
            {
                const auto& g = page.glyphs[i];
                if (glyphStaff[i] != si || glyphUsed[i]) continue;
                const int d = timeDigit (g.name);
                const bool symbol = g.name == "timeSigCommon" || g.name == "timeSigCutCommon";
                if (d < 0 && ! symbol) continue;
                if (g.size < 0.75 * 4.0 * sp) continue;
                if (g.box.cy() < staff.top() - 0.3 * sp || g.box.cy() > staff.bottom() + 0.3 * sp) continue;
                digits.push_back (static_cast<int> (i));
            }
            std::sort (digits.begin(), digits.end(), [&] (int a, int b) { return page.glyphs[static_cast<size_t> (a)].box.x0 < page.glyphs[static_cast<size_t> (b)].box.x0; });
            std::vector<bool> taken (digits.size(), false);
            for (size_t a = 0; a < digits.size(); ++a)
            {
                if (taken[a]) continue;
                const auto& g = page.glyphs[static_cast<size_t> (digits[a])];
                // a column: everything overlapping it horizontally
                double cx0 = g.box.x0, cx1 = g.box.x1;
                std::vector<size_t> col;
                for (size_t b = a; b < digits.size(); ++b)
                {
                    const auto& o = page.glyphs[static_cast<size_t> (digits[b])];
                    if (o.box.x0 > cx1 + 0.15 * sp) break;
                    col.push_back (b);
                    cx1 = std::max (cx1, o.box.x1);
                    cx0 = std::min (cx0, o.box.x0);
                }
                TimeSignature ts;
                std::string upper, lower;
                bool symbolSeen = false;
                for (size_t b : col)
                {
                    taken[b] = true;
                    const auto& o = page.glyphs[static_cast<size_t> (digits[b])];
                    glyphUsed[static_cast<size_t> (digits[b])] = true;
                    if (o.name == "timeSigCommon") { ts = { 4, 4, TimeSignature::Common }; symbolSeen = true; continue; }
                    if (o.name == "timeSigCutCommon") { ts = { 2, 2, TimeSignature::Cut }; symbolSeen = true; continue; }
                    const char digit = static_cast<char> ('0' + timeDigit (o.name));
                    (o.box.cy() < staff.middle() ? upper : lower) += digit;
                }
                // Printed over each other (12/8 and C): both, as if side by side.
                if (symbolSeen && ! upper.empty() && ! lower.empty() && upper.size() < 3 && lower.size() < 3)
                {
                    const TimeSignature other { std::stoi (upper), std::stoi (lower) };
                    if (other.beatType > 0 && TimeSignature::sameBeats (other, ts)) ts.alternating = { other, ts };
                }
                if (! symbolSeen)
                {
                    if (upper.empty() || lower.empty())
                    {
                        const int bar = barOf (cx0);
                        if (bar >= 0) bars[static_cast<size_t> (bar)].problems.push_back ({ Issue::Warning, "A number on the staff that is not a whole time signature was ignored." });
                        continue;
                    }
                    ts.beats = std::stoi (upper);
                    ts.beatType = std::stoi (lower);
                }
                const int bar = barOf (cx0);
                if (bar < 0) continue;   // courtesy signature at the end of the system
                auto& known = bars[static_cast<size_t> (bar)].time;
                // Two side by side (12/8 C, for parts that count differently): the one
                // a voice of this part adds up to. Where every staff prints both, the bars
                // change between them, and those that do not fit are marked as ever.
                auto printsTwo = [&] (int j) {
                    std::vector<Box> signs;
                    for (size_t i = 0; i < page.glyphs.size(); ++i)
                    {
                        const auto& o = page.glyphs[i];
                        if (glyphStaff[i] == sys.staves[static_cast<size_t> (j)] && barOf (o.box.x0) == bar && o.size >= 0.75 * 4.0 * sp
                            && (timeDigit (o.name) >= 0 || o.name == "timeSigCommon" || o.name == "timeSigCutCommon")) signs.push_back (o.box);
                    }
                    std::sort (signs.begin(), signs.end(), [] (const Box& a, const Box& b) { return a.x0 < b.x0; });
                    double end = signs.empty() ? 0 : signs.front().x1;
                    for (const auto& b : signs)
                    {
                        if (b.x0 > end + 0.15 * sp) return true;
                        end = std::max (end, b.x1);
                    }
                    return false;
                };
                bool everywhere = true;
                if (known) for (int j = 0; j < nStaves; ++j) everywhere = everywhere && printsTwo (j);
                if (known && known->length() != ts.length() && everywhere && known->alternating.empty())
                {
                    const std::vector<TimeSignature> both { *known, ts };
                    // 12/8 C counts the same beats two ways: every bar is as long as the plain one (0026).
                    if (TimeSignature::sameBeats (*known, ts) && ts.length() < known->length()) known = ts;
                    known->alternating = both;
                    continue;
                }
                if (known && known->length() != ts.length() && ! everywhere)
                {
                    int first = 0, second = 0;
                    for (int j = 0; j < nStaves; ++j)
                    {
                        if (sys.partOfStaff[static_cast<size_t> (j)] != sys.partOfStaff[static_cast<size_t> (k)]) continue;
                        Fraction all, up, down;
                        for (const auto& it : items)
                        {
                            if (it.staff != sys.staves[static_cast<size_t> (j)] || it.small || barOf (it.x) != bar) continue;
                            const Fraction d = itemDuration (it);
                            all += d;
                            const bool low = it.rest && (it.y0 + it.y1) * 0.5 > layout.staves[static_cast<size_t> (it.staff)].middle() + 0.5 * sp;
                            if (it.rest ? ! low : it.dir == 1) up += d;
                            if (it.rest ? low : it.dir == -1) down += d;
                        }
                        for (const auto& sum : { all, up, down }) { first += sum == known->length(); second += sum == ts.length(); }
                    }
                    if ((first > 0) == (second > 0))
                        bars[static_cast<size_t> (bar)].problems.push_back ({ Issue::Warning, "Two time signatures stand side by side here; the second was used. Check which one this part follows." });
                    else if (first > 0) continue;
                }
                known = ts;
            }
        }

        // Bars that change between two time signatures printed once: each has the one
        // its voices fill (0025).
        {
            TimeSignature time = st.time;
            for (size_t r = 0; r < bars.size(); ++r)
            {
                const bool here = bars[r].time.has_value();
                if (here) time = *bars[r].time;
                if (time.alternating.empty() || time.dottedOrPlain()) continue;
                const auto both = time.alternating;
                const bool rising = both[0].length() < both[1].length();
                const auto& a = both[rising ? 0 : 1];
                const auto& b = both[rising ? 1 : 0];
                const int fits = lengthFilled (sys, ranges[r].x0, ranges[r].x1, a.length(), b.length());
                auto name = [] (const TimeSignature& t) { return std::to_string (t.beats) + "/" + std::to_string (t.beatType); };
                if (fits == 0)
                    bars[r].problems.push_back ({ Issue::Warning, "The time changes between " + name (both[0]) + " and " + name (both[1]) + ", and this bar does not show which it has. Check its length." });
                TimeSignature own = fits == 1 ? a : fits == 2 ? b : time;
                own.alternating = both;
                own.printed = here;
                if (here || ! (own == time)) bars[r].time = own;
                time = own;
            }
        }

        // --- key signatures: accidentals before a bar's first note that belong to no note
        struct Acc { int glyph; double x0, x1; int line; int value; bool attached = false; int head = -1; };
        std::vector<Acc> accs;
        for (size_t i = 0; i < page.glyphs.size(); ++i)
        {
            const auto& g = page.glyphs[i];
            if (glyphStaff[i] != si) continue;
            const int v = accidentalValue (g.name);
            if (v == 99) continue;
            accs.push_back ({ static_cast<int> (i), g.box.x0, g.box.x1, static_cast<int> (std::lround (staff.stepAt (g.origin.y))), v });
        }
        std::sort (accs.begin(), accs.end(), [] (const Acc& a, const Acc& b) { return a.x0 < b.x0; });

        // Attach accidentals to noteheads: right to left from each chord.
        std::vector<int> staffItems;
        for (size_t i = 0; i < items.size(); ++i)
            if (items[i].staff == si && barOf (items[i].x) >= 0) staffItems.push_back (static_cast<int> (i));
        std::sort (staffItems.begin(), staffItems.end(), [&] (int a, int b) { return items[static_cast<size_t> (a)].x < items[static_cast<size_t> (b)].x; });

        // Two voices on one beat share the columns: the ones left over after the
        // first round (and that are no key signature) stand beyond the other's.
        auto attach = [&] (int round, int bar) {
        for (int ii : staffItems)
        {
            const auto& it = items[static_cast<size_t> (ii)];
            if (it.rest || (bar >= 0 && barOf (it.x) != bar)) continue;
            double leftEdge = 1e9;
            for (int h : it.heads) leftEdge = std::min (leftEdge, heads[static_cast<size_t> (h)].x0);
            if (round == 1)
            {
                const double own = leftEdge;
                for (int jj : staffItems)   // the other voice's notes, when these are pushed to the right of them
                    if (jj != ii)
                        for (int h : items[static_cast<size_t> (jj)].heads)
                            if (const double x = heads[static_cast<size_t> (h)].x0; x < own && own - x < 1.9 * sp) leftEdge = std::min (leftEdge, x);
                for (const auto& a : accs)
                    if (a.attached && a.head >= 0 && std::abs (heads[static_cast<size_t> (a.head)].x0 - own) < 1.3 * sp) leftEdge = std::min (leftEdge, a.x0);
                if (leftEdge == own) continue;
            }
            // accidentals of this chord stand in columns to its left, each close to the next
            double frontier = leftEdge;
            for (int pass = 0; pass < 6; ++pass)
            {
                bool any = false;
                double newFrontier = frontier;
                for (auto& a : accs)
                {
                    if (a.attached) continue;
                    // Close to the chord's left side; or to its own head, over or
                    // under one that stands pushed to the left.
                    bool byItsHead = false;
                    if (pass == 0)
                        for (int h : it.heads)
                        {
                            const double gap = heads[static_cast<size_t> (h)].x0 - a.x1;
                            byItsHead = byItsHead || (heads[static_cast<size_t> (h)].line == a.line && gap > -0.3 * sp && gap < 1.0 * sp);
                        }
                    if (! byItsHead)
                    {
                        if (a.x1 > frontier + 0.3 * sp) continue;
                        if (frontier - a.x1 > (pass == 0 ? 1.2 : 0.7) * sp) continue;
                    }
                    int match = -1;
                    for (int h : it.heads)
                    {
                        if (heads[static_cast<size_t> (h)].line != a.line) continue;
                        bool taken = false;   // two heads on one line (B-flat and B) take one each
                        for (const auto& o : accs) taken = taken || (o.attached && o.head == h);
                        if (! taken) { match = h; break; }
                    }
                    if (match < 0) continue;
                    a.attached = true;
                    a.head = match;
                    newFrontier = std::min (newFrontier, a.x0);
                    any = true;
                }
                if (! any) break;
                frontier = newFrontier;
            }
        }
        };
        attach (0, -1);

        // Group the loose accidentals of each bar's opening into a key signature.
        std::vector<int> barKey (ranges.size(), 99);
        std::vector<double> keyX (ranges.size(), -1);
        int keyBefore = st.key;
        std::set<size_t> shared;
        static const int sharpOrder[7] = { 3, 0, 4, 1, 5, 2, 6 };
        static const int flatOrder[7] = { 6, 2, 5, 1, 4, 0, 3 };
        // The key these signs spell, if they spell one.
        auto keyOf = [&] (const std::vector<Acc*>& run, int base) -> std::optional<int> {
            int sharps = 0, flats = 0;
            std::vector<int> cancelled;     // letters with a natural
            bool after = false;             // naturals after the new signs
            for (const auto* a : run)
            {
                if (a->line < -1 || a->line > 10) return {};    // a trill's sign, over the staff
                const int letter = ((base + a->line) % 7 + 7) % 7;
                if (a->value == 0) { cancelled.push_back (letter); after = after || sharps + flats > 0; continue; }
                if (after) return {};
                if (a->value == 1) { if (flats > 0 || sharps >= 7 || sharpOrder[sharps] != letter) return {}; ++sharps; }
                else if (a->value == -1) { if (sharps > 0 || flats >= 7 || flatOrder[flats] != letter) return {}; ++flats; }
                else return {};
            }
            // Naturals alone, or after the new signs (0036), are for the signs of the
            // old key that are no longer there, in their order.
            if (after || sharps + flats == 0)
            {
                std::vector<int> gone;
                const int kept = (keyBefore > 0 ? sharps : flats);
                for (int k = kept; k < std::abs (keyBefore) && k < 7; ++k) gone.push_back (keyBefore > 0 ? sharpOrder[k] : flatOrder[k]);
                if (cancelled.empty() || cancelled != gone) return {};
            }
            return sharps > 0 ? sharps : -flats;
        };
        for (size_t r = 0; r < ranges.size(); ++r)
        {
            // A new key before a repeat is printed on the near side of the barline,
            // after the last note of the bar before (0036).
            if (r > 0)
            {
                double end = ranges[r - 1].x0;
                for (int ii : staffItems)
                    if (const auto& it = items[static_cast<size_t> (ii)]; barOf (it.x) == static_cast<int> (r) - 1) end = std::max (end, it.x1);
                std::vector<Acc*> last;
                for (auto& a : accs)
                    if (! a.attached && a.x0 > end && a.x1 < ranges[r].x0 + 0.3 * sp) last.push_back (&a);
                bool packed = ! last.empty() && ranges[r].x0 - last.back()->x1 < 7 * sp;   // a new time may stand between
                for (size_t k = 1; k < last.size(); ++k) packed = packed && last[k]->x0 - last[k - 1]->x1 < 0.8 * sp;
                if (packed)
                    if (const auto key = keyOf (last, bottomLineDiatonic (clefAt (last.front()->x0))))
                    {
                        barKey[r] = keyBefore = *key;
                        for (auto* a : last) { a->attached = true; glyphUsed[static_cast<size_t> (a->glyph)] = true; }
                    }
            }
            double firstItem = ranges[r].x1;
            for (int ii : staffItems)
                if (barOf (items[static_cast<size_t> (ii)].x) == static_cast<int> (r)) { firstItem = std::min (firstItem, items[static_cast<size_t> (ii)].x); }
            std::vector<Acc*> run;
            for (auto& a : accs)
                if (! a.attached && a.x0 >= ranges[r].x0 - 0.5 * sp && a.x1 <= firstItem + 0.1 * sp) run.push_back (&a);
            std::vector<Acc*> all;
            for (auto& a : accs)
                if (a.x0 >= ranges[r].x0 - 0.5 * sp && a.x1 <= firstItem + 0.1 * sp) all.push_back (&a);
            // The signs of a key begin at the same place on every staff.
            auto onEveryStaff = [&] {
                int others = 0, same = 0;
                for (int o : sys.staves)
                {
                    if (o == si) continue;
                    ++others;
                    for (size_t g = 0; g < page.glyphs.size(); ++g)
                        if (glyphStaff[g] == o && accidentalValue (page.glyphs[g].name) != 99 && std::abs (page.glyphs[g].box.x0 - all.front()->x0) < 0.3 * sp) { ++same; break; }
                }
                return others > 0 && same == others;
            };
            if (all.empty() || (run.empty() && (all.size() < 2 || ! onEveryStaff()))) continue;
            const Clef c = clefAt (all.front()->x0);
            const int base = bottomLineDiatonic (c);
            // Naturals of a cancelled key can stand level with notes of the first
            // chord and be taken for those notes' own. If together with those left
            // over they spell the old key, sign by sign, they are the key's.
            {
                const auto* order = keyBefore > 0 ? sharpOrder : flatOrder;
                bool spells = all.size() > run.size() && static_cast<int> (all.size()) == std::abs (keyBefore) && all.size() <= 7;
                for (size_t k = 0; spells && k < all.size(); ++k)
                    spells = all[k]->value == 0 && ((base + all[k]->line) % 7 + 7) % 7 == order[k];
                if (spells)
                {
                    for (auto* a : all) { a->attached = false; a->head = -1; }
                    run = all;
                }
            }
            // So can its last sharps or flats. Signs packed together that spell a key,
            // and begin and end where another staff's do, are the key's (0036).
            {
                std::vector<Acc*> group;    // to its end, though a grace note may stand over it
                for (auto& a : accs)
                    if (a.x0 >= all.front()->x0 && a.x0 < ranges[r].x1) group.push_back (&a);
                for (size_t k = 1; k < group.size(); ++k)
                    if (group[k]->x0 - group[k - 1]->x1 > 0.8 * sp) { group.resize (k); break; }
                auto sameOn = [&] (int o) {
                    bool first = false, last = false;
                    for (size_t g = 0; g < page.glyphs.size(); ++g)
                    {
                        if (glyphStaff[g] != o || accidentalValue (page.glyphs[g].name) == 99) continue;
                        const double x = page.glyphs[g].box.x0;
                        first = first || std::abs (x - group.front()->x0) < 0.05 * sp;
                        last = last || std::abs (x - group.back()->x0) < 0.05 * sp;
                    }
                    return first && last;
                };
                auto elsewhere = [&] { return std::any_of (sys.staves.begin(), sys.staves.end(), [&] (int o) { return o != si && sameOn (o); }); };
                while (group.size() > 1 && ! elsewhere()) group.pop_back();     // the first note's own may follow closely
                if (group.size() > 1 && std::any_of (group.begin(), group.end(), [] (const Acc* a) { return a->attached; }) && keyOf (group, base))
                {
                    for (auto* a : group) { a->attached = false; a->head = -1; }
                    run = group;
                }
            }
            if (run.empty()) continue;
            // The signs of a key are packed together; one that stands apart
            // after them belongs to a note.
            for (size_t k = 1; k < run.size(); ++k)
                if (run[k]->x0 - run[k - 1]->x1 > 0.8 * sp) { run.resize (k); break; }
            auto newKey = keyOf (run, base);
            // A single sign close against a note's own accidental is another
            // voice's, not a key of one sharp or flat.
            if (run.size() == 1)
                for (const auto& a : accs)
                    if (a.attached && a.x0 > run.front()->x0 && a.x0 - run.front()->x1 < 0.7 * sp) newKey.reset();
            // Inside a line of music a new key is printed on every staff, at the same
            // place. One or two signs on this staff alone are a chord's (0036).
            if (r > 0 && run.size() < 3 && sys.staves.size() > 1)
            {
                bool elsewhere = false;
                for (size_t g = 0; g < page.glyphs.size() && ! elsewhere; ++g)
                    elsewhere = glyphStaff[g] != si && accidentalValue (page.glyphs[g].name) != 99 && std::abs (page.glyphs[g].box.x0 - run.front()->x0) < 0.3 * sp
                                && std::find (sys.staves.begin(), sys.staves.end(), glyphStaff[g]) != sys.staves.end();
                if (! elsewhere) newKey.reset();
            }
            if (! newKey && shared.insert (r).second)
            {
                attach (1, static_cast<int> (r));
                // Further off, past the signs of other notes: the first head on its own line.
                for (auto* a : run)
                {
                    if (a->attached) continue;
                    int to = -1;
                    for (int ii : staffItems)
                        for (int h : items[static_cast<size_t> (ii)].heads)
                        {
                            const auto& hd = heads[static_cast<size_t> (h)];
                            if (hd.line == a->line && hd.x0 > a->x1 - 0.3 * sp && hd.x0 - a->x1 < 4.5 * sp && (to < 0 || hd.x0 < heads[static_cast<size_t> (to)].x0)) to = h;
                        }
                    if (to >= 0 && std::none_of (accs.begin(), accs.end(), [&] (const Acc& o) { return o.attached && o.head == to; })) { a->attached = true; a->head = to; }
                }
                --r;   // look at this bar again
                continue;
            }
            if (! newKey)
            {
                bars[r].problems.push_back ({ Issue::Warning, "Accidentals at the start of the bar were not a key signature and belong to no note; they were left out.", {} });
                for (auto* a : run)
                {
                    a->attached = true;
                    bars[r].problems.back().at.push_back (page.glyphs[static_cast<size_t> (a->glyph)].box);
                }
                continue;
            }
            barKey[r] = keyBefore = *newKey;
            keyX[r] = run.front()->x0;
            for (auto* a : run) { a->attached = true; glyphUsed[static_cast<size_t> (a->glyph)] = true; }
        }
        attach (1, -1);
        // A system that opens with no key signature is in C (or A minor); one
        // that opens without even a clef goes on as it was.
        if (! ranges.empty() && barKey[0] == 99) barKey[0] = openingClef ? 0 : st.key;
        for (size_t r = 0; r < ranges.size(); ++r)
            if (barKey[r] != 99) bars[r].key = barKey[r];

        for (const auto& a : accs)
            if (! a.attached)
            {
                const int bar = barOf (a.x0);
                if (bar >= 0) bars[static_cast<size_t> (bar)].problems.push_back ({ Issue::Warning, "An accidental that belongs to no note was left out.", { page.glyphs[static_cast<size_t> (a.glyph)].box } });
            }

        // --- notes and rests into bars, with pitches
        std::map<int, std::vector<int>> itemsOfBar;
        for (int ii : staffItems) itemsOfBar[barOf (items[static_cast<size_t> (ii)].x)].push_back (ii);

        int key = st.key;
        for (size_t r = 0; r < ranges.size(); ++r)
        {
            auto& bar = bars[r];
            if (bar.key) key = *bar.key;
            if (bar.time) { st.time = *bar.time; st.timeKnown = true; }

            // Clefs in this bar after its opening become clef changes.
            for (const auto& ca : clefs)
            {
                if (ca.x < ranges[r].x0 || ca.x >= ranges[r].x1) continue;
                if (r == 0 && &ca == &clefs.front() && openingClef) continue;
                bar.clefs.push_back ({ Fraction (-1), 1, ca.clef });   // offset filled in below
                bar.clefX.push_back (ca.x);
            }

            std::map<int, int> barAlter;   // diatonic number -> alter set in this bar
            auto& list = itemsOfBar[static_cast<int> (r)];
            std::sort (list.begin(), list.end(), [&] (int a, int b) { return items[static_cast<size_t> (a)].x < items[static_cast<size_t> (b)].x; });
            for (int ii : list)
            {
                auto& it = items[static_cast<size_t> (ii)];
                it.bar = static_cast<int> (r);
                if (it.rest) continue;
                const Clef c = clefAt (it.x);
                const int base = bottomLineDiatonic (c);
                it.notes.clear();
                for (int h : it.heads)
                {
                    const auto& hd = heads[static_cast<size_t> (h)];
                    Note n;
                    n.line = hd.line;
                    n.box = page.glyphs[static_cast<size_t> (hd.glyph)].box;
                    n.notehead = hd.shape;
                    const int diatonic = base + hd.line;
                    n.pitch.step = ((diatonic % 7) + 7) % 7;
                    n.pitch.octave = static_cast<int> (std::floor (diatonic / 7.0));
                    int shown = 99;
                    for (const auto& a : accs)
                        if (a.head == h) shown = a.value;
                    bool tiedIn = false;
                    for (const auto& t : ties)
                        if (t.to == h) { n.tieStop = true; tiedIn = true; n.tieStopDrawn = n.tieStopDrawn || t.shaped; n.tieStopSides |= t.side; }
                    for (const auto& t : ties)
                        if (t.from == h) { n.tieStart = true; n.tieStartDrawn = n.tieStartDrawn || t.shaped; n.tieStartSides |= t.side; }
                    if (const auto at = cutStart.find (h); at != cutStart.end()) { n.cutStart = at->second; if (const auto sl = slurCurves.find (cutStartCurve[h]); sl != slurCurves.end()) n.cutStartSlur = sl->second; }
                    if (const auto at = cutStop.find (h); at != cutStop.end()) { n.cutStop = at->second; if (const auto sl = slurCurves.find (cutStopCurve[h]); sl != slurCurves.end()) n.cutStopSlur = sl->second; }
                    if (eitherCurve.count (h) > 0)
                        bar.problems.push_back ({ Issue::Warning, "The curve between these two equal notes is placed as a tie and drawn as high as a slur, or the other way round; check which it is.", { n.box } });
                    if (shown != 99)
                    {
                        n.accidentalShown = true;
                        n.accidental = shown;
                        n.pitch.alter = shown;
                        barAlter[diatonic] = shown;
                    }
                    else
                    {
                        int alter = 0;
                        static const int sharpOrder[7] = { 3, 0, 4, 1, 5, 2, 6 };
                        static const int flatOrder[7] = { 6, 2, 5, 1, 4, 0, 3 };
                        for (int k2 = 0; k2 < std::abs (key) && k2 < 7; ++k2)
                            if ((key > 0 ? sharpOrder[k2] : flatOrder[k2]) == n.pitch.step) alter = key > 0 ? 1 : -1;
                        const auto found = barAlter.find (diatonic);
                        if (found != barAlter.end()) alter = found->second;
                        const int alterWithoutTie = alter;
                        if (tiedIn)
                        {
                            // A tied note keeps the pitch it was tied from.
                            for (const auto& t : ties)
                                if (t.to == h && t.from >= 0 && headItem[static_cast<size_t> (t.from)] >= 0)
                                    for (const auto& pn : items[static_cast<size_t> (headItem[static_cast<size_t> (t.from)])].notes)
                                        if (pn.line == hd.line) alter = pn.pitch.alter;
                            for (const auto& ot : st.openTies)
                                if (ot.line == hd.line && n.tieStop && ! std::any_of (ties.begin(), ties.end(), [&] (const TieLink& t) { return t.to == h && t.from >= 0; }))
                                    alter = ot.pitch.alter;
                        }
                        n.pitch.alter = alter;
                        // Only the tie says this note keeps its accidental. A slur
                        // between the same two notes looks the same, and would
                        // make it a different note: say so.
                        if (tiedIn && alter != alterWithoutTie)
                            bar.problems.push_back ({ Issue::Warning, "A tie carries an accidental into this bar. If the curve is a slur rather than a tie, the note is a semitone different; check it.", { n.box } });
                    }
                    // Engravers place heads on the staff to the thousandth; one that is
                    // off was moved by hand, and may sound as the next note (0035).
                    if (std::abs (hd.step - hd.line) > (hd.small ? 0.3 : 0.06))
                        bar.problems.push_back ({ Issue::Warning, "This notehead does not sit exactly on a line or a space, so it was moved by hand and may stand for the note beside it; check it.", { n.box } });
                    it.notes.push_back (n);
                }
                if (it.stem < 0 && (heads[static_cast<size_t> (it.heads.front())].kind == HeadKind::Black || heads[static_cast<size_t> (it.heads.front())].kind == HeadKind::Half))
                    bar.problems.push_back ({ Issue::Warning, "A note without a stem was read as a quarter or half note.", boxesOf (it.notes) });
            }
        }
        st.key = key;
        for (const auto& ca : clefs) st.clef = ca.clef;

        // A curve between two different pitches on one line (F to F-flat) is a slur, not a tie.
        for (const auto& t : ties)
        {
            if (t.from < 0 || t.to < 0 || heads[static_cast<size_t> (t.from)].staff != si) continue;
            const int ia = headItem[static_cast<size_t> (t.from)], ib = headItem[static_cast<size_t> (t.to)];
            if (ia < 0 || ib < 0) continue;
            Note* na = nullptr;
            Note* nb = nullptr;
            for (auto& n : items[static_cast<size_t> (ia)].notes) if (n.line == heads[static_cast<size_t> (t.from)].line) na = &n;
            for (auto& n : items[static_cast<size_t> (ib)].notes) if (n.line == heads[static_cast<size_t> (t.to)].line) nb = &n;
            if (na == nullptr || nb == nullptr || na->pitch.alter == nb->pitch.alter) continue;
            na->tieStart = false;
            nb->tieStop = false;
        }   // the next system goes on from the last clef

        // A tie may join two spellings of one sound, a step apart on the staff: A flat to G sharp.
        // It stands as near its notes as any tie, 0.4 or 0.75 spaces; slurs keep 0.9 or more (0030).
        for (const auto& [c, number] : slurCurves)
        {
            const auto& cv = page.curves[c];
            const double sp = staff.space;
            const bool bowsUp = (cv.left.y + cv.right.y) * 0.5 > cv.box.cy();
            const int side = bowsUp ? 1 : 2;
            auto fit = [&] (const Head& h, double y) { return std::abs (h.y - y) / sp + ((h.y > y) == bowsUp ? 0.0 : 1.0); };
            auto noteOf = [&] (size_t h) {
                for (auto& n : items[static_cast<size_t> (headItem[h])].notes) if (n.line == heads[h].line) return &n;
                return static_cast<Note*> (nullptr);
            };
            double bestFit = 1e9;
            Note* from = nullptr; Note* to = nullptr;
            size_t headFrom = 0, headTo = 0;
            for (size_t a = 0; a < heads.size(); ++a)
            {
                const auto& A = heads[a];
                if (A.staff != si || A.small || headItem[a] < 0 || fit (A, cv.left.y) > 0.87 || cv.left.x < A.x0 - 0.2 * sp || cv.left.x > A.x1 + 1.6 * sp) continue;
                for (size_t b = 0; b < heads.size(); ++b)
                {
                    const auto& B = heads[b];
                    if (B.staff != si || B.small || headItem[b] < 0 || std::abs (B.line - A.line) != 1 || B.x0 <= A.x1 || fit (B, cv.right.y) > 0.87
                        || cv.right.x < B.x0 - 1.6 * sp || cv.right.x > B.x1 + 0.2 * sp || ! nextTo (static_cast<int> (a), static_cast<int> (b))) continue;
                    Note* na = noteOf (a); Note* nb = noteOf (b);
                    if (na == nullptr || nb == nullptr || na->tieStart || nb->tieStop || midiPitch (na->pitch) != midiPitch (nb->pitch)) continue;
                    const double cost = fit (A, cv.left.y) + fit (B, cv.right.y);
                    if (cost >= bestFit) continue;
                    bestFit = cost; from = na; to = nb; headFrom = a; headTo = b;
                }
            }
            if (from == nullptr) continue;
            // A head two voices share is a note of each: its side then says whose tie it is (0028).
            const int barFrom = items[static_cast<size_t> (headItem[headFrom])].bar;
            for (auto& it : items)
            {
                auto holds = [&] (size_t h) { return std::find (it.heads.begin(), it.heads.end(), static_cast<int> (h)) != it.heads.end(); };
                if (holds (headFrom)) for (auto& n : it.notes) if (n.line == heads[headFrom].line) { n.tieStart = n.tieStartDrawn = true; n.tieStartSides |= side; }
                if (holds (headTo)) for (auto& n : it.notes) if (n.line == heads[headTo].line) { n.tieStop = n.tieStopDrawn = true; n.tieStopSides |= side; }
                it.slurs.erase (std::remove_if (it.slurs.begin(), it.slurs.end(), [&, n = number] (const auto& sl) { return sl.first == n; }), it.slurs.end());
            }
            // The step between the notes adds 0.43 spaces to a tie's height.
            if (cv.box.height() / sp - std::min (0.57 + 0.155 * (cv.box.width() / sp - 3.0), 1.41) - 0.43 > 0.3 && barFrom >= 0 && barFrom < static_cast<int> (bars.size()))
                bars[static_cast<size_t> (barFrom)].problems.push_back ({ Issue::Warning, "The curve between these two notes, one sound spelled two ways, is placed as a tie and drawn as high as a slur; check which it is.", { from->box, to->box } });
        }

        // ties leaving this system
        st.openTies.clear();
        for (const auto& t : ties)
            if (t.toNextSystem && heads[static_cast<size_t> (t.from)].staff == si && headItem[static_cast<size_t> (t.from)] >= 0)
                for (const auto& n : items[static_cast<size_t> (headItem[static_cast<size_t> (t.from)])].notes)
                    if (n.line == heads[static_cast<size_t> (t.from)].line) st.openTies.push_back ({ n.line, n.pitch });
    }

    // --- a note beamed across to another staff of its part, with no sign, after that staff
    // altered the same pitch: engravers differ on which staff's sign it keeps (0036)
    for (const auto& it : items)
    {
        if (it.rest || it.grace || it.stem < 0 || it.bar < 0) continue;
        auto indexOf = [&] (int staff) { return static_cast<size_t> (std::find (sys.staves.begin(), sys.staves.end(), staff) - sys.staves.begin()); };
        auto beamsOf = [&] (int stem) { std::set<int> b; for (const auto& l : stems[static_cast<size_t> (stem)].levels) b.insert (l.begin(), l.end()); return b; };
        const auto mine = beamsOf (it.stem);
        const size_t k = indexOf (it.staff);
        std::set<int> across;
        for (const auto& o : items)
        {
            if (o.staff == it.staff || o.rest || o.stem < 0) continue;
            const size_t ko = indexOf (o.staff);
            if (ko >= sys.staves.size() || k >= sys.staves.size() || sys.partOfStaff[ko] != sys.partOfStaff[k]) continue;
            const auto theirs = beamsOf (o.stem);
            if (o.stem == it.stem || std::any_of (theirs.begin(), theirs.end(), [&] (int b) { return mine.count (b) > 0; })) across.insert (o.staff);
        }
        if (across.empty()) continue;
        for (const auto& n : it.notes)
        {
            if (n.accidentalShown || n.tieStop) continue;
            const Note* last = nullptr;
            double lastX = 0;
            for (const auto& o : items)
                if (across.count (o.staff) > 0 && o.bar == it.bar && o.x < it.x - 0.5 * layout.staves[static_cast<size_t> (it.staff)].space)
                    for (const auto& m : o.notes)
                        if (m.accidentalShown && m.pitch.step == n.pitch.step && m.pitch.octave == n.pitch.octave && (last == nullptr || o.x > lastX)) { last = &m; lastX = o.x; }
            if (last != nullptr && last->pitch.alter != n.pitch.alter)
                out.staves[k][static_cast<size_t> (it.bar)].problems.push_back ({ Issue::Warning, "This note is beamed to the other staff, where the same note was altered earlier in the bar. The page does not say whether that sign holds here too; check it.", { n.box, last->box } });
        }
    }

    // --- tuplets
    {
        struct Mark { double cx, cy; Box box; int actual, normal; int staff; };
        std::vector<Mark> marks;
        // SMuFL tuplet digits
        for (size_t i = 0; i < page.glyphs.size(); ++i)
        {
            const int d = tupletDigit (page.glyphs[i].name);
            if (d < 0) continue;
            const auto& g = page.glyphs[i];
            bool merged = false;
            for (auto& m : marks)
                if (std::abs (m.box.cy() - g.box.cy()) < 0.3 * g.box.height() && g.box.x0 - m.box.x1 < 0.3 * g.size * 0.25)
                {
                    m.actual = m.actual * 10 + d;
                    m.box.add (g.box);
                    m.cx = m.box.cx();
                    merged = true;
                }
            if (! merged) marks.push_back ({ g.box.cx(), g.box.cy(), g.box, d, 0, glyphStaff[i] });
            glyphUsed[i] = true;
        }
        // Italic numbers in a text font: "3", "6", "3:2"
        for (const auto& t : page.texts)
        {
            if (! t.italic) continue;
            const auto& s = t.text;
            if (s.empty() || s.size() > 5) continue;
            int a = 0, n = 0;
            bool colon = false, ok = true;
            for (char ch : s)
            {
                if (ch >= '0' && ch <= '9') (colon ? n : a) = (colon ? n : a) * 10 + (ch - '0');
                else if (ch == ':' && ! colon) colon = true;
                else ok = false;
            }
            if (! ok || a < 2) continue;
            const int st = nearestStaff (t.box.cx(), t.box.cy());
            if (st < 0) continue;
            marks.push_back ({ t.box.cx(), t.box.cy(), t.box, a, n, st });
        }

        for (const auto& m : marks)
        {
            bool inSystem = false;
            for (int si : sys.staves) inSystem = inSystem || si == m.staff;
            if (! inSystem) continue;
            const double sp = layout.staves[static_cast<size_t> (m.staff)].space;
            const auto& staff = layout.staves[static_cast<size_t> (m.staff)];
            if (m.cy > staff.top() - 0.3 * sp && m.cy < staff.bottom() + 0.3 * sp && m.box.height() > 1.5 * sp) continue;

            // Its span: a bracket either side of it, or the beam under it.
            double x0 = 1e9, x1 = -1e9;
            bool bracket = false;
            for (size_t i = 0; i < page.segments.size(); ++i)
            {
                const auto& s = page.segments[i];
                if (s.thickness > 0.35 * sp || s.vertical (0.2)) continue;
                if (std::abs (s.yAt (s.maxX()) - m.cy) > 1.3 * sp && std::abs (s.yAt (s.minX()) - m.cy) > 1.3 * sp) continue;
                if (s.maxX() <= m.box.x0 + 0.3 * sp && s.maxX() >= m.box.x0 - 2.0 * sp) { x0 = std::min (x0, s.minX()); bracket = true; }
                if (s.minX() >= m.box.x1 - 0.3 * sp && s.minX() <= m.box.x1 + 2.0 * sp) { x1 = std::max (x1, s.maxX()); bracket = true; }
            }
            std::vector<int> group;
            if (bracket && x0 < 1e8 && x1 > -1e8)
            {
                auto under = [&] (int on) {
                    std::vector<int> group;
                    for (size_t i = 0; i < items.size(); ++i)
                        if (items[i].staff == on && items[i].x >= x0 - 0.8 * sp && items[i].x1 <= x1 + 0.8 * sp && ! items[i].small)
                            group.push_back (static_cast<int> (i));

                    // Two voices under one bracket: it is the voice's on its side,
                    // when the other, as written, takes the time those notes are squeezed into.
                    const bool above = m.cy < layout.staves[static_cast<size_t> (on)].middle();
                    std::vector<int> mine, theirs;
                    bool two = false;
                    for (int a : group)
                    {
                        const auto& A = items[static_cast<size_t> (a)];
                        bool upper = A.dir == 1;
                        if (A.dir == 0) upper = (A.y0 + A.y1) * 0.5 < layout.staves[static_cast<size_t> (on)].middle() + 0.5 * sp;
                        (upper == above ? mine : theirs).push_back (a);
                        for (int b : group)
                        {
                            const auto& B = items[static_cast<size_t> (b)];
                            two = two || (a != b && std::abs (A.x - B.x) < 0.7 * sp && (A.dir * B.dir == -1 || A.rest || B.rest));
                        }
                    }
                    auto lasts = [&] (const std::vector<int>& of) { Fraction sum; for (int ii : of) sum += itemDuration (items[static_cast<size_t> (ii)]); return sum; };
                    int normal = m.normal;
                    if (normal == 0) for (normal = 1; normal * 2 < m.actual;) normal *= 2;
                    // (one rest or note that alone lasts as long as the group, or longer, is not in it: 0034)
                    auto whose = [&] (const std::vector<int>& of, const std::vector<int>& others) {
                        const Fraction unit = lasts (of) / Fraction (m.actual);
                        if (of.empty() || unit.n != 1 || (unit.d & (unit.d - 1)) != 0) return false;
                        return lasts (others) == unit * Fraction (normal) || (others.size() == 1 && static_cast<int> (of.size()) == m.actual && lasts (others) > unit * Fraction (normal));
                    };
                    if (two && whose (mine, theirs)) group = mine;
                    else if (two && static_cast<int> (theirs.size()) == m.actual && whose (theirs, mine)) group = theirs;
                    return group;
                };
                group = under (m.staff);
                // Between two staves of a part the nearer one is not always the number's: it is
                // the other's when only that one has as many equal notes as it says (0034).
                auto fits = [&] (const std::vector<int>& of) {
                    Fraction sum;
                    for (int ii : of) sum += itemDuration (items[static_cast<size_t> (ii)]);
                    const Fraction unit = sum / Fraction (m.actual);
                    return ! of.empty() && unit.n == 1 && (unit.d & (unit.d - 1)) == 0;
                };
                if (! fits (group))
                    for (size_t k = 0; k < sys.staves.size(); ++k)
                    {
                        const int other = sys.staves[k];
                        const auto mine = std::find (sys.staves.begin(), sys.staves.end(), m.staff) - sys.staves.begin();
                        if (std::abs (static_cast<long> (k) - static_cast<long> (mine)) != 1 || sys.partOfStaff[k] != sys.partOfStaff[static_cast<size_t> (mine)]) continue;
                        const auto& o = layout.staves[static_cast<size_t> (other)];
                        if ((m.cy > staff.middle()) != (o.middle() > staff.middle())) continue;
                        const auto there = under (other);
                        const bool alike = static_cast<int> (there.size()) == m.actual && std::all_of (there.begin(), there.end(), [&] (int ii) {
                            const auto& it = items[static_cast<size_t> (ii)];
                            return it.dots == 0 && it.type == items[static_cast<size_t> (there.front())].type;
                        });
                        if (alike) group = there;
                    }
            }
            else
            {
                int bestBeam = -1;
                double bestD = 3.5 * sp;
                for (int bi : beamSegs)
                {
                    const auto& b = page.segments[static_cast<size_t> (bi)];
                    if (m.cx < b.minX() - 0.5 * sp || m.cx > b.maxX() + 0.5 * sp) continue;
                    const double d = std::abs (b.yAt (std::clamp (m.cx, b.minX(), b.maxX())) - m.cy);
                    if (d < bestD) { bestD = d; bestBeam = bi; }
                }
                // The number can stand on the other side of its notes from the beam.
                if (bestBeam < 0)
                {
                    double bestOff = 0.6 * sp;
                    for (int bi : beamSegs)
                    {
                        const auto& b = page.segments[static_cast<size_t> (bi)];
                        const double y = (b.a.y + b.b.y) * 0.5;
                        if (nearestStaff (b.minX(), y) != m.staff || std::abs (y - m.cy) > 9.0 * sp) continue;
                        const double off = std::abs ((b.minX() + b.maxX()) * 0.5 - m.cx);
                        if (off < bestOff) { bestOff = off; bestBeam = bi; }
                    }
                }
                if (bestBeam >= 0)
                    for (size_t i = 0; i < items.size(); ++i)
                    {
                        if (items[i].stem < 0) continue;
                        for (const auto& lv : stems[static_cast<size_t> (items[i].stem)].levels)
                            for (int s : lv)
                                if (s == bestBeam && std::find (group.begin(), group.end(), static_cast<int> (i)) == group.end())
                                    group.push_back (static_cast<int> (i));
                    }
            }
            // A number over notes that cross between two staves can stand far from their beam, or
            // beside a line that is no bracket of its. Then it is the beam's that has just as
            // many notes, all alike, with the number over their middle (0033).
            const bool claimed = std::any_of (group.begin(), group.end(), [&] (int ii) { return ! items[static_cast<size_t> (ii)].tuplet.active(); });
            bool whole = false;
            // As many of these notes, one after another and all alike, as the number says, with it over their middle
            auto over = [&] (std::vector<int> of, double reach) {
                std::sort (of.begin(), of.end(), [&] (int a, int b) { return items[static_cast<size_t> (a)].x < items[static_cast<size_t> (b)].x; });
                for (size_t i = 0; i + static_cast<size_t> (m.actual) <= of.size(); ++i)
                {
                    const auto &first = items[static_cast<size_t> (of[i])], &last = items[static_cast<size_t> (of[i + static_cast<size_t> (m.actual) - 1])];
                    if (std::abs ((first.x + last.x1) * 0.5 - m.cx) < reach * sp
                        && std::all_of (of.begin() + static_cast<long> (i), of.begin() + static_cast<long> (i) + m.actual, [&] (int ii) { const auto& it = items[static_cast<size_t> (ii)]; return it.type == first.type && it.dots == 0 && ! it.tuplet.active(); })) return true;
                }
                return false;
            };
            // Notes its number cannot be for: four sixteenths and a 3.
            const bool unfit = ! group.empty() && std::all_of (group.begin(), group.end(), [&] (int ii) {
                const auto &it = items[static_cast<size_t> (ii)], &one = items[static_cast<size_t> (group.front())];
                return it.type == one.type && it.dots == one.dots && it.staff == one.staff; }) && static_cast<int> (group.size()) % m.actual != 0 && m.actual % static_cast<int> (group.size()) != 0
                && ! over (group, 0.8);
            // All the notes of the beam, as many as it says.
            if (! bracket && static_cast<int> (group.size()) == m.actual && over (group, 1.5)) whole = true;
            if (group.empty() || (bracket && ! claimed) || unfit)
            {
                double nearest = 1e9;
                std::vector<int> found;
                auto partOf = [&] (int si) { const auto k = std::find (sys.staves.begin(), sys.staves.end(), si) - sys.staves.begin(); return k < static_cast<long> (sys.staves.size()) ? static_cast<int> (sys.partOfStaff[static_cast<size_t> (k)]) : -1; };
                auto samePart = [&] (int si) { return partOf (si) == partOf (m.staff); };
                for (int bi : beamSegs)
                {
                    const auto& b = page.segments[static_cast<size_t> (bi)];
                    const double away = std::abs (b.yAt (std::clamp (m.cx, b.minX(), b.maxX())) - m.cy);
                    if (m.cx < b.minX() || m.cx > b.maxX() || away > 12.0 * sp || away >= nearest) continue;
                    std::vector<int> under;
                    for (size_t i = 0; i < items.size(); ++i)
                        if (items[i].stem >= 0 && std::find (sys.staves.begin(), sys.staves.end(), items[i].staff) != sys.staves.end() && samePart (items[i].staff)
                            && std::any_of (stems[static_cast<size_t> (items[i].stem)].levels.begin(), stems[static_cast<size_t> (items[i].stem)].levels.end(), [&] (const auto& lv) { return std::find (lv.begin(), lv.end(), bi) != lv.end(); }))
                            under.push_back (static_cast<int> (i));
                    if (static_cast<int> (under.size()) != m.actual) continue;
                    const auto& one = items[static_cast<size_t> (under.front())];
                    double left = 1e9, right = -1e9;
                    bool alike = true;
                    for (int ii : under)
                    {
                        const auto& it = items[static_cast<size_t> (ii)];
                        alike = alike && it.type == one.type && it.dots == 0 && ! it.tuplet.active() && ! it.small;
                        left = std::min (left, it.x);
                        right = std::max (right, it.x1);
                    }
                    if (! alike || std::abs ((left + right) * 0.5 - m.cx) > 1.5 * sp) continue;
                    nearest = away;
                    found = under;
                }
                // No beam joins them all: as many notes (or rests) alike, one after another, on the
                // number's staff or on both staves of its part, with nothing else between them.
                const auto at = std::find (sys.staves.begin(), sys.staves.end(), m.staff) - sys.staves.begin();
                for (const bool both : { false, true })
                {
                    if (! found.empty()) break;
                    double best = 1.0 * sp;
                    for (int type = 2; type <= 6; ++type)
                    {
                        std::vector<int> run;
                        for (size_t i = 0; i < items.size(); ++i)
                        {
                            const auto& it = items[i];
                            const auto k = std::find (sys.staves.begin(), sys.staves.end(), it.staff) - sys.staves.begin();
                            if (k >= static_cast<long> (sys.staves.size()) || it.small || it.type != type) continue;
                            if (both ? sys.partOfStaff[static_cast<size_t> (k)] == sys.partOfStaff[static_cast<size_t> (at)] : it.staff == m.staff) run.push_back (static_cast<int> (i));
                        }
                        std::sort (run.begin(), run.end(), [&] (int a, int b) { return items[static_cast<size_t> (a)].x < items[static_cast<size_t> (b)].x; });
                        for (size_t i = 0; i + static_cast<size_t> (m.actual) <= run.size(); ++i)
                        {
                            const std::vector<int> some (run.begin() + static_cast<long> (i), run.begin() + static_cast<long> (i) + m.actual);
                            const auto &first = items[static_cast<size_t> (some.front())], &last = items[static_cast<size_t> (some.back())];
                            const double off = std::abs ((first.x + last.x1) * 0.5 - m.cx);
                            if (off >= best || first.bar != last.bar) continue;
                            bool good = true;
                            int notes = 0;
                            for (size_t j = 0; j < some.size(); ++j)
                            {
                                const auto& it = items[static_cast<size_t> (some[j])];
                                notes += ! it.rest;
                                good = good && it.dots == 0 && ! it.tuplet.active() && std::abs ((it.y0 + it.y1) * 0.5 - m.cy) < 14.0 * sp
                                    && (j == 0 || it.x - items[static_cast<size_t> (some[j - 1])].x > 0.7 * sp);
                                // a beam that goes on past them is not theirs
                                if (it.stem >= 0 && ! stems[static_cast<size_t> (it.stem)].levels.empty())
                                    for (int bi : stems[static_cast<size_t> (it.stem)].levels.front())
                                        good = good && page.segments[static_cast<size_t> (bi)].minX() > first.x - 0.8 * sp && page.segments[static_cast<size_t> (bi)].maxX() < last.x1 + 0.8 * sp;
                            }
                            for (const auto& o : items)
                                if (o.bar == first.bar && ! o.rest && ! o.small && o.type != type && o.x > first.x - 0.7 * sp && o.x < last.x1
                                    && std::any_of (some.begin(), some.end(), [&] (int ii) { return items[static_cast<size_t> (ii)].staff == o.staff && items[static_cast<size_t> (ii)].dir == o.dir; })) good = false;
                            if (! good || notes * 2 < m.actual) continue;
                            // Where one voice fills the bar without it, the number is another staff's.
                            TimeSignature time = startTime[static_cast<size_t> (at)];
                            for (int q = 0; q <= first.bar; ++q) if (out.staves[static_cast<size_t> (at)][static_cast<size_t> (q)].time) time = *out.staves[static_cast<size_t> (at)][static_cast<size_t> (q)].time;
                            Fraction sum;
                            for (const auto& o : items) if (o.bar == first.bar && o.staff == first.staff && ! o.grace && ! o.small) sum += itemDuration (o);
                            if (sum == time.length() && std::all_of (some.begin(), some.end(), [&] (int ii) { return items[static_cast<size_t> (ii)].staff == first.staff; })) continue;
                            best = off;
                            found = some;
                        }
                    }
                }
                if (! found.empty()) { group = found; bracket = false; whole = true; }
            }
            if (std::getenv ("ANS_DEBUG_TUPLETS") != nullptr)
            {
                std::fprintf (stderr, "TUPLET page %d at %.1f,%.1f: %d, staff %d%s:", page.number + 1, m.cx, m.cy, m.actual, m.staff, bracket ? " bracket" : "");
                for (int ii : group) std::fprintf (stderr, " %d/x%.1f", items[static_cast<size_t> (ii)].staff, items[static_cast<size_t> (ii)].x);
                std::fprintf (stderr, "\n");
            }
            if (group.empty()) continue;
            std::sort (group.begin(), group.end(), [&] (int a, int b) { return items[static_cast<size_t> (a)].x < items[static_cast<size_t> (b)].x; });
            // the two halves of a chord across both staves (joinStems) are one note of the group
            auto joined = [&] (size_t k) {
                if (k == 0 || k >= group.size()) return false;
                const auto &A = items[static_cast<size_t> (group[k - 1])], &B = items[static_cast<size_t> (group[k])];
                return A.stem >= 0 && B.stem >= 0 && A.stem != B.stem && A.staff != B.staff && A.dir == B.dir
                    && std::abs (stems[static_cast<size_t> (A.stem)].x - stems[static_cast<size_t> (B.stem)].x) < 0.1 * sp;
            };
            // Without a bracket the number stands over the middle of its notes,
            // which may be only some of the beam: "eighth, three sixteenths".
            if (! bracket && ! whole)
            {
                size_t from = 0, to = 0;
                double best = 0.8 * sp;
                for (size_t i = 0; i < group.size(); ++i)
                {
                    Fraction sum;
                    if (joined (i)) continue;
                    for (size_t j = i; j < group.size(); ++j)
                    {
                        const auto& it = items[static_cast<size_t> (group[j])];
                        if (it.tuplet.active()) break;
                        if (j == i || ! joined (j)) sum += itemDuration (it);
                        if (joined (j + 1)) continue;
                        const Fraction unit = sum / Fraction (m.actual);      // a plain note value, 1/2^k
                        if (j == i || unit.n != 1 || (unit.d & (unit.d - 1)) != 0) continue;
                        const double off = std::abs ((items[static_cast<size_t> (group[i])].x + it.x1) * 0.5 - m.cx);
                        // All six under a 6, not the three in their middle that could be squeezed as well.
                        if (off >= 0.8 * sp) continue;
                        const bool wider = to > from && i <= from && j + 1 >= to, narrower = to > from && i >= from && j + 1 <= to;
                        if (wider ? off < best + 0.4 * sp : off < best - (narrower ? 0.4 * sp : 0.0)) { best = off; from = i; to = j + 1; }
                    }
                }
                if (to > from) group = std::vector<int> (group.begin() + static_cast<long> (from), group.begin() + static_cast<long> (to));
            }
            int normal = m.normal;
            if (normal == 0)
            {
                if (m.actual == 2) normal = 3;
                else if (m.actual == 4) normal = 3;
                else { normal = 1; while (normal * 2 < m.actual) normal *= 2; }
            }
            for (size_t k = 0; k < group.size(); ++k)
            {
                auto& it = items[static_cast<size_t> (group[k])];
                if (it.tuplet.active()) continue;
                it.tuplet.actual = m.actual;
                it.tuplet.normal = normal;
                it.tuplet.start = k == 0 || (k == 1 && joined (1));
                it.tuplet.stop = k + 1 == group.size() || (k + 2 == group.size() && joined (k + 1));
                it.tuplet.bracket = bracket;
            }
            // Notes on two staves are two voices when saved: each begins and ends its own
            // share, and the number is shown once.
            const int home = items[static_cast<size_t> (group.front())].staff;
            if (std::any_of (group.begin(), group.end(), [&] (int ii) { return items[static_cast<size_t> (ii)].staff != home; }))
                for (const int si : std::set<int> { m.staff, home, items[static_cast<size_t> (group.back())].staff })
                {
                    std::vector<int> share;
                    for (int ii : group) if (items[static_cast<size_t> (ii)].staff == si) share.push_back (ii);
                    for (size_t k = 0; k < share.size(); ++k)
                    {
                        auto& t = items[static_cast<size_t> (share[k])].tuplet;
                        t.start = k == 0;
                        t.stop = k + 1 == share.size();
                        t.shown = si == home;
                    }
                }
        }
    }

    // --- small notes that are not grace notes (0031): notes for another verse, a cue, a
    // cadenza. They last as long as they look. No grace note is a half note or dotted; of
    // the others the bar tells: it adds up with them only, or they fill it by themselves.
    for (int k = 0; k < nStaves; ++k)
    {
        TimeSignature time = startTime[static_cast<size_t> (k)];
        for (size_t r = 0; r < ranges.size(); ++r)
        {
            if (out.staves[static_cast<size_t> (k)][r].time) time = *out.staves[static_cast<size_t> (k)][r].time;
            std::vector<Item*> small, full;
            for (auto& it : items)
                if (it.staff == sys.staves[static_cast<size_t> (k)] && it.bar == static_cast<int> (r))
                    (it.small && ! it.rest ? small : full).push_back (&it);
            if (small.empty()) continue;
            const bool slashed = std::any_of (small.begin(), small.end(), [] (const Item* it) { return it->slash; });
            Fraction little, rest;
            for (const auto* it : small) little += itemDuration (*it);
            bool wholeRest = false;
            for (const auto* it : full) { rest += itemDuration (*it); wholeRest = wholeRest || (it->rest && it->type == 0); }
            // Grace notes crowd in just before the note they lead to.
            const double sp = layout.staves[static_cast<size_t> (sys.staves[static_cast<size_t> (k)])].space;
            const bool leads = std::any_of (small.begin(), small.end(), [&] (const Item* it) {
                const bool beside = std::any_of (full.begin(), full.end(), [&] (const Item* o) { return std::abs (o->x - it->x) < 0.7 * sp; });
                return ! beside && std::any_of (full.begin(), full.end(), [&] (const Item* o) { return ! o->rest && o->x > it->x && o->x - it->x1 < 1.5 * sp; });
            });
            const bool all = ! slashed && ! leads && ! wholeRest && (rest + little == time.length() || (small.size() > 1 && little == time.length()));
            // One that shares its beat with a full-size note, stem the other way, is a voice of
            // its own (another verse); sixteenths and shorter may end a trill. So are the
            // others of its stem that lead to no note.
            const auto leadsOn = [&] (const Item* it) {
                return std::any_of (full.begin(), full.end(), [&] (const Item* o) { return ! o->rest && o->x > it->x1 - 0.3 * sp && o->x - it->x1 < 1.5 * sp; });
            };
            bool verse[2] = { false, false };
            for (const auto* it : small)
                if (! it->slash && it->type <= 3 && it->dir != 0 && ! leadsOn (it))
                    for (const auto* o : full)
                        if (o->rest ? o->type > 0 && std::abs (it->x - o->x) < 0.8 * sp : o->dir == -it->dir && it->x - o->x > -0.5 * sp && it->x - o->x < 2.4 * sp) verse[it->dir > 0] = true;
            for (auto* it : small)
                if (all || (! it->slash && it->dir != 0 && verse[it->dir > 0] && ! leadsOn (it)) || (! it->slash && (it->type == 1 || (it->type == 2 && it->dots > 0) || (it->type == 3 && it->dots > 0 && it->beams.empty())))) it->small = false;
            // Left over: an eighth or longer, no stroke through it, that leads to no note.
            std::vector<Box> unsure;
            for (const auto* it : small)
            {
                if (! it->small || it->slash || it->type > 3) continue;
                const auto near = [&] (const std::vector<Item*>& those) {
                    return std::any_of (those.begin(), those.end(), [&] (const Item* o) { return o != it && ! o->rest && o->x > it->x1 - 0.3 * sp && o->x - it->x1 < 3.0 * sp; });
                };
                if (! near (full) && ! near (small)) unsure.push_back ({ it->x, it->y0, it->x1, it->y1 });
            }
            if (! unsure.empty())
                out.staves[static_cast<size_t> (k)][r].problems.push_back ({ Issue::Warning, "A small note was read as a grace note, but it stands apart from the next note. It may be a note of its own.", unsure });
        }
    }

    std::map<int, Fraction> settledAt;                       // item -> its beat
    std::set<std::pair<int, size_t>> settledBars;            // staff of the system, bar

    // --- beats written dotted or plain, whichever suits (12/8 C, 0026): all staves
    // together say which; where they do not, a part by itself.
    for (size_t r = 0; r < ranges.size(); ++r)
    {
        std::vector<TimeSignature> time = startTime;
        for (int k = 0; k < nStaves; ++k)
            for (size_t q = 0; q <= r; ++q)
                if (out.staves[static_cast<size_t> (k)][q].time) time[static_cast<size_t> (k)] = *out.staves[static_cast<size_t> (k)][q].time;
        bool all = true;
        for (const auto& t : time) all = all && t.dottedOrPlain() && t.length() == time.front().length();
        if (! all) continue;
        const Fraction length = time.front().length();
        auto settle = [&] (int first, int end) {
            bool restsLeftOut = false;
            if (! dottedBeats (sys, first, end, static_cast<int> (r), length, settledAt, restsLeftOut)) return false;
            for (int k = first; k < end; ++k)
            {
                settledBars.insert ({ k, r });
                // Which part it is, one with a single voice filling its bar tells: not that one.
                Fraction sum;
                for (const auto& it : items)
                    if (it.staff == sys.staves[static_cast<size_t> (k)] && it.bar == static_cast<int> (r) && ! it.small) sum += itemDuration (it);
                if (restsLeftOut && ! (sum == length))
                    out.staves[static_cast<size_t> (k)][r].problems.push_back ({ Issue::Warning, "Beats here may be written dotted or plain, and a voice begins or stops without a rest. Check the timing of this bar." });
            }
            return true;
        };
        if (settle (0, nStaves)) continue;
        for (int first = 0; first < nStaves;)
        {
            int end = first + 1;
            while (end < nStaves && sys.partOfStaff[static_cast<size_t> (end)] == sys.partOfStaff[static_cast<size_t> (first)]) ++end;
            if (! settle (first, end))
            {
                // Unsettled is said, but for a short bar (an upbeat), which reads as it looks.
                bool full = false;
                for (int k = first; k < end; ++k)
                {
                    Fraction sum;
                    for (const auto& it : items)
                        if (it.staff == sys.staves[static_cast<size_t> (k)] && it.bar == static_cast<int> (r) && ! it.small && ! (it.rest && it.type == 0)) sum += itemDuration (it);
                    full = full || length <= sum;
                }
                for (int k = first; k < end && full; ++k)
                    out.staves[static_cast<size_t> (k)][r].problems.push_back ({ Issue::Warning, "Beats here may be written dotted or plain (12/8 and C stand together), and this bar does not show which are which. Check its timing." });
            }
            first = end;
        }
    }

    restsBetweenStaves (sys, startTime, out, static_cast<int> (ranges.size()));

    // --- a time grid for the system: in engraved music, notes sounding
    // together stand in one column, whatever their staff. Staves holding a
    // single voice that fills its bar give each column's beat.
    std::vector<std::vector<std::pair<double, Fraction>>> grid (ranges.size());
    for (int k = 0; k < nStaves; ++k)
    {
        const int si = sys.staves[static_cast<size_t> (k)];
        const double sp = layout.staves[static_cast<size_t> (si)].space;
        TimeSignature time = startTime[static_cast<size_t> (k)];
        for (size_t r = 0; r < ranges.size(); ++r)
        {
            if (out.staves[static_cast<size_t> (k)][r].time) time = *out.staves[static_cast<size_t> (k)][r].time;
            std::vector<int> list;
            for (size_t i = 0; i < items.size(); ++i)
                if (items[i].staff == si && items[i].bar == static_cast<int> (r) && ! items[i].small) list.push_back (static_cast<int> (i));
            std::sort (list.begin(), list.end(), [&] (int a, int b) { return items[static_cast<size_t> (a)].x < items[static_cast<size_t> (b)].x; });
            bool together = false;
            for (size_t a = 0; a + 1 < list.size(); ++a)
                together = together || std::abs (items[static_cast<size_t> (list[a])].x - items[static_cast<size_t> (list[a + 1])].x) < 0.7 * sp;
            if (list.empty()) continue;
            if (together)
            {
                // two voices: the upper one (stems up, rests high) may still fill the bar
                const double mid = layout.staves[static_cast<size_t> (si)].middle();
                std::vector<int> upper;
                for (int ii : list)
                {
                    const auto& it = items[static_cast<size_t> (ii)];
                    if (it.rest ? (it.y0 + it.y1) * 0.5 < mid - 0.5 * sp : it.dir == 1) upper.push_back (ii);
                }
                list = upper;
                bool still = false;
                for (size_t a = 0; a + 1 < list.size(); ++a)
                    still = still || std::abs (items[static_cast<size_t> (list[a])].x - items[static_cast<size_t> (list[a + 1])].x) < 0.7 * sp;
                if (still || list.empty()) continue;
            }
            Fraction t;
            std::vector<std::pair<double, Fraction>> cols;
            for (int ii : list)
            {
                const auto& it = items[static_cast<size_t> (ii)];
                cols.push_back ({ (it.x + it.x1) * 0.5, t });
                t += itemDuration (it);
            }
            if (t != time.length()) continue;
            for (auto& c : cols) grid[r].push_back (c);
        }
    }

    // --- the timing of whole parts, where the page settles it (0017)
    for (int first = 0; first < nStaves;)
    {
        int end = first + 1;
        while (end < nStaves && sys.partOfStaff[static_cast<size_t> (end)] == sys.partOfStaff[static_cast<size_t> (first)]) ++end;
        TimeSignature time = startTime[static_cast<size_t> (first)];
        for (size_t r = 0; r < ranges.size(); ++r)
        {
            if (out.staves[static_cast<size_t> (first)][r].time) time = *out.staves[static_cast<size_t> (first)][r].time;
            if (settledBars.count ({ first, r }) > 0) continue;
            std::map<int, Fraction> at;
            if (! settleTiming (sys, first, end, static_cast<int> (r), time.length(), at)) continue;
            settledAt.insert (at.begin(), at.end());
            for (int k = first; k < end; ++k) settledBars.insert ({ k, r });
        }
        first = end;
    }

    // --- and where a voice begins or stops inside the bar (0027)
    for (int first = 0; first < nStaves;)
    {
        int end = first + 1;
        while (end < nStaves && sys.partOfStaff[static_cast<size_t> (end)] == sys.partOfStaff[static_cast<size_t> (first)]) ++end;
        TimeSignature time = startTime[static_cast<size_t> (first)];
        for (size_t r = 0; r < ranges.size(); ++r)
        {
            if (out.staves[static_cast<size_t> (first)][r].time) time = *out.staves[static_cast<size_t> (first)][r].time;
            if (settledBars.count ({ first, r }) > 0) continue;
            // the beats other parts give
            std::vector<std::pair<double, Fraction>> beats;
            for (const auto& [ii, t] : settledAt)
            {
                const auto& it = items[static_cast<size_t> (ii)];
                if (it.bar != static_cast<int> (r) || (it.rest && it.type == 0)) continue;
                const auto k = std::find (sys.staves.begin(), sys.staves.end(), it.staff) - sys.staves.begin();
                if (k < first || k >= end) beats.push_back ({ (it.x + it.x1) * 0.5, t });
            }
            std::map<int, Fraction> at;
            const auto how = settleBroken (sys, first, end, static_cast<int> (r), time.length(), beats, at);
            if (how.answers != 1) continue;
            // One voice that stops early or starts late is common; several are a sign of a misreading as well.
            if (how.breaks > 1)
                for (int k = first; k < end; ++k)
                    out.staves[static_cast<size_t> (k)][r].problems.push_back ({ Issue::Warning, "Several voices begin or stop inside this bar without a rest. Check where its notes begin and how long they last." });
            for (const auto& [ii, t] : at) settledAt[ii] = t;
            for (const auto& [ii, n] : how.dots) items[static_cast<size_t> (ii)].dots = n;
            for (int k = first; k < end; ++k)
            {
                std::vector<Box> guessed;
                for (const auto& [ii, t] : how.triplets)
                    if (items[static_cast<size_t> (ii)].staff == sys.staves[static_cast<size_t> (k)])
                    {
                        items[static_cast<size_t> (ii)].tuplet = t;
                        for (const int h : items[static_cast<size_t> (ii)].heads) { const auto& g = page.glyphs[static_cast<size_t> (heads[static_cast<size_t> (h)].glyph)]; guessed.push_back (g.box); }
                    }
                if (! guessed.empty()) out.staves[static_cast<size_t> (k)][r].problems.push_back ({ how.confirmed ? Issue::Info : Issue::Warning, "Triplets without a printed 3 were read as triplets: the bar only adds up that way.", guessed });
            }
            for (int k = first; k < end; ++k) settledBars.insert ({ k, r });
        }
        first = end;
    }

    // --- voices, timing and the check, bar by bar
    for (int k = 0; k < nStaves; ++k)
    {
        const int si = sys.staves[static_cast<size_t> (k)];
        const auto& staff = layout.staves[static_cast<size_t> (si)];
        const double sp = staff.space;
        auto& st = state[static_cast<size_t> (stateIndexOfStaff[static_cast<size_t> (k)])];
        auto& bars = out.staves[static_cast<size_t> (k)];
        TimeSignature time = startTime[static_cast<size_t> (k)];

        for (size_t r = 0; r < ranges.size(); ++r)
        {
            auto& bar = bars[r];
            if (bar.time) time = *bar.time;
            const Fraction length = time.length();

            std::vector<int> list;
            for (size_t i = 0; i < items.size(); ++i)
                if (items[i].staff == si && items[i].bar == static_cast<int> (r)) list.push_back (static_cast<int> (i));
            std::sort (list.begin(), list.end(), [&] (int a, int b) { return items[static_cast<size_t> (a)].x < items[static_cast<size_t> (b)].x; });

            // multi-bar rest
            for (size_t i = 0; i < page.glyphs.size(); ++i)
            {
                const auto& g = page.glyphs[i];
                if (glyphStaff[i] != si || g.name != "restHBar" || g.box.cx() < ranges[r].x0 || g.box.cx() >= ranges[r].x1) continue;
                bar.multiRest = 1;
                glyphUsed[i] = true;
            }
            for (const auto& s : page.segments)
                if (s.horizontal (0.01) && s.thickness > restBarThickness * sp && s.length() > 2 * sp && std::abs ((s.a.y + s.b.y) * 0.5 - staff.middle()) < 0.6 * sp
                    && s.minX() >= ranges[r].x0 && s.maxX() <= ranges[r].x1)
                    bar.multiRest = 1;
            if (bar.multiRest)
            {
                // the H-bar's extent: its number stands centred just above the staff
                double hx0 = ranges[r].x0, hx1 = ranges[r].x1;
                for (const auto& sgm : page.segments)
                    if (sgm.horizontal (0.01) && sgm.thickness > restBarThickness * sp && sgm.length() > 2 * sp && std::abs ((sgm.a.y + sgm.b.y) * 0.5 - staff.middle()) < 0.6 * sp
                        && sgm.minX() >= ranges[r].x0 && sgm.maxX() <= ranges[r].x1) { hx0 = sgm.minX(); hx1 = sgm.maxX(); }
                std::string number;
                std::vector<std::pair<double, int>> ds;
                for (size_t i = 0; i < page.glyphs.size(); ++i)
                {
                    const auto& g = page.glyphs[i];
                    const int d = timeDigit (g.name);
                    if (d < 0 || glyphStaff[i] != si || g.box.cx() < hx0 - sp || g.box.cx() > hx1 + sp) continue;
                    if (g.box.cy() > staff.top() || g.box.y1 < staff.top() - 4 * sp) continue;
                    ds.push_back ({ g.box.x0, d });
                    glyphUsed[i] = true;
                }
                std::sort (ds.begin(), ds.end());
                for (auto& d : ds) number += static_cast<char> ('0' + d.second);
                for (const auto& t : page.texts)
                    if (number.empty() && t.box.cx() >= ranges[r].x0 && t.box.cx() < ranges[r].x1 && t.box.cy() < staff.top() && t.box.cy() > staff.top() - 4 * sp
                        && ! t.text.empty() && std::all_of (t.text.begin(), t.text.end(), [] (char c) { return c >= '0' && c <= '9'; }))
                        number = t.text;
                bar.multiRest = number.empty() || number.size() > 3 ? 1 : std::max (1, std::stoi (number));
                if (number.empty()) bar.problems.push_back ({ Issue::Warning, "A multi-bar rest without a readable number was read as one bar." });
                Event e;
                e.rest = true; e.measureRest = true; e.type = 0; e.duration = length;
                bar.events.push_back (e);
                bar.content = length;
                bar.hasNotes = true;
                continue;
            }
            if (sys.cutaway[static_cast<size_t> (k)] && (staff.x1 < ranges[r].x0 + sp || staff.x0 > ranges[r].x1 - sp))
            {
                bar.notShown = true;
                continue;
            }
            if (list.empty()) continue;
            bar.hasNotes = true;
            if (sys.cutaway[static_cast<size_t> (k)])
                bar.problems.push_back ({ Issue::Warning, "This extra staff prints no clef or key signature of its own; it was read with those of the staff beside it." });

            if (std::getenv ("ANS_DEBUG_ITEMS") != nullptr)
            {
                std::fprintf (stderr, "page %d staff %d bar %zu:\n", page.number + 1, si, r + 1);
                for (int ii : list)
                {
                    const auto& it = items[static_cast<size_t> (ii)];
                    std::fprintf (stderr, "  x%.1f-%.1f %s type%d dots%d dir%d small%d stem%d levels%d lines:",
                                  it.x, it.x1, it.rest ? "REST" : "note", it.type, it.dots, it.dir, it.small, it.stem,
                                  it.stem >= 0 ? static_cast<int> (stems[static_cast<size_t> (it.stem)].levels.size()) : -1);
                    for (int h : it.heads) std::fprintf (stderr, " %d", heads[static_cast<size_t> (h)].line);
                    std::fprintf (stderr, "\n");
                }
            }
            // grace notes: small, and followed by a full-size note
            for (int ii : list)
            {
                auto& it = items[static_cast<size_t> (ii)];
                it.grace = it.small && ! it.rest;
                it.duration = it.grace ? Fraction (0) : itemDuration (it);
            }



            // A whole rest alone fills the bar, whatever its length.
            std::vector<int> normals;
            for (int ii : list) if (! items[static_cast<size_t> (ii)].grace) normals.push_back (ii);

            // One voice, or two? Two when an up-stem and a down-stem chord stand together.
            bool together = false;
            for (size_t a = 0; a < normals.size() && ! together; ++a)
                for (size_t b = a + 1; b < normals.size() && ! together; ++b)
                {
                    const auto& A = items[static_cast<size_t> (normals[a])];
                    const auto& B = items[static_cast<size_t> (normals[b])];
                    if (std::abs (A.x - B.x) < 0.7 * sp) together = true;
                }

            auto sharesBeam = [&] (int a, int b) {
                const auto& A = items[static_cast<size_t> (a)];
                const auto& B = items[static_cast<size_t> (b)];
                if (A.stem < 0 || B.stem < 0) return false;
                const auto& la = stems[static_cast<size_t> (A.stem)].levels;
                const auto& lb = stems[static_cast<size_t> (B.stem)].levels;
                if (la.empty() || lb.empty()) return false;
                for (int x : la.front()) for (int y : lb.front()) if (x == y) return true;
                return false;
            };

            // Or when, as one, they run over the bar, and by their stems one voice
            // fills it exactly and the other takes less - unless three or six beamed
            // alike could be triplets without their number.
            if (! together)
            {
                Fraction all, upper, lower;
                bool told = true;
                for (int ii : normals)
                {
                    const auto& it = items[static_cast<size_t> (ii)];
                    all += it.duration;
                    told = told && ! it.rest && it.dir != 0;
                    (it.dir == 1 ? upper : lower) += it.duration;
                }
                for (size_t i = 0; i < normals.size(); ++i)
                {
                    size_t j = i;
                    while (j + 1 < normals.size() && sharesBeam (normals[j], normals[j + 1]) && items[static_cast<size_t> (normals[j])].type == items[static_cast<size_t> (normals[j + 1])].type) ++j;
                    told = told && j - i + 1 != 3 && j - i + 1 != 6;
                    i = j;
                }
                together = told && all > length && ((upper == length && lower < length) || (lower == length && upper < length));
            }

            std::vector<std::vector<int>> voices;
            auto measureRestFix = [&] (std::vector<int>& v) {
                if (v.size() == 1)
                {
                    auto& it = items[static_cast<size_t> (v.front())];
                    if (it.rest && (it.type == 0 || (it.type == -1 && length >= Fraction (8))) && it.dots == 0)
                    {
                        it.measureRest = true;
                        it.duration = length;
                    }
                }
            };
            const bool settled = settledBars.count ({ k, r }) > 0;
            if (settled)
            {
                bar.settled = true;
                for (int ii : normals)
                {
                    auto& it = items[static_cast<size_t> (ii)];
                    it.offset = settledAt[ii];
                    if (it.rest && it.type == 0 && it.dots == 0 && (length <= Fraction (4) || normals.size() == 1)) { it.measureRest = true; it.duration = length; }
                }
                std::stable_sort (normals.begin(), normals.end(), [&] (int a, int b) {
                    const auto& A = items[static_cast<size_t> (a)];
                    const auto& B = items[static_cast<size_t> (b)];
                    return A.offset != B.offset ? A.offset < B.offset : (A.y0 + A.y1) < (B.y0 + B.y1);
                });
                bool overlap = false;
                Fraction until;
                for (int ii : normals)
                {
                    const auto& it = items[static_cast<size_t> (ii)];
                    overlap = overlap || it.offset < until;
                    until = std::max (until, it.offset + it.duration, [] (Fraction a, Fraction b) { return a < b; });
                }
                std::vector<Fraction> ends;
                auto place = [&] (size_t v, int ii) {
                    while (voices.size() <= v) { voices.emplace_back(); ends.emplace_back(); }
                    const auto& it = items[static_cast<size_t> (ii)];
                    if (it.offset < ends[v]) return false;
                    voices[v].push_back (ii);
                    ends[v] = it.offset + it.duration;
                    return true;
                };
                for (int ii : normals)
                {
                    const auto& it = items[static_cast<size_t> (ii)];
                    const bool low = it.dir != 0 ? it.dir == -1 : (it.y0 + it.y1) * 0.5 > staff.middle() + 0.5 * sp;
                    size_t v = overlap && low ? 1 : 0;
                    if (place (v, ii)) continue;
                    v = 1 - v;
                    while (! place (v, ii)) v = v < 2 ? 2 : v + 1;
                }
                while (! voices.empty() && voices.back().empty()) voices.pop_back();
                if (voices.size() == 2 && voices.front().empty()) voices.erase (voices.begin());
            }
            else if (! together)
            {
                voices.push_back (normals);
                measureRestFix (voices[0]);
            }
            else
            {
                std::vector<int> up, down;
                const double mid = staff.middle();
                for (int ii : normals)
                {
                    const auto& it = items[static_cast<size_t> (ii)];
                    if (it.rest)
                    {
                        const double cy = (it.y0 + it.y1) * 0.5;
                        if (cy < mid - 0.5 * sp) up.push_back (ii);
                        else if (cy > mid + 0.5 * sp) down.push_back (ii);
                        else
                        {
                            bool upHere = false;
                            for (int o : up) upHere = upHere || std::abs (items[static_cast<size_t> (o)].x - it.x) < 0.7 * sp;
                            (upHere ? down : up).push_back (ii);
                        }
                    }
                    else if (it.dir == -1) down.push_back (ii);
                    else if (it.dir == 1) up.push_back (ii);
                    else
                    {
                        // no stem (a whole note): with the voice it stands above or
                        // below at the same moment, else by its place on the staff
                        const double cy = (it.y0 + it.y1) * 0.5;
                        int side = 0;
                        for (int o : normals)
                        {
                            const auto& other = items[static_cast<size_t> (o)];
                            if (o == ii || (! other.rest && other.dir == 0) || std::abs (other.x - it.x) >= 0.7 * sp) continue;
                            if (cy < other.y0) side = side == -1 ? 2 : 1;          // above what sounds with it
                            else if (cy > other.y1) side = side == 1 ? 2 : -1;     // below it
                        }
                        if (side == 1) up.push_back (ii);
                        else if (side == -1) down.push_back (ii);
                        else (cy < mid ? up : down).push_back (ii);
                    }
                }
                auto byX = [&] (int a, int b) { return items[static_cast<size_t> (a)].x < items[static_cast<size_t> (b)].x; };
                std::sort (up.begin(), up.end(), byX);
                std::sort (down.begin(), down.end(), byX);
                measureRestFix (up);
                measureRestFix (down);
                voices.push_back (up);
                if (! down.empty()) voices.push_back (down);
            }

            // grace notes go with the voice of the note after them
            for (int ii : list)
            {
                auto& it = items[static_cast<size_t> (ii)];
                if (! it.grace) continue;
                int target = 0;
                double bestX = 1e9;
                for (size_t v = 0; v < voices.size(); ++v)
                    for (int o : voices[v])
                    {
                        const double x = items[static_cast<size_t> (o)].x;
                        if (x > it.x && x < bestX) { bestX = x; target = static_cast<int> (v); }
                    }
                if (voices.empty()) voices.emplace_back();      // a staff with nothing else in the bar
                voices[static_cast<size_t> (target)].push_back (ii);
                std::sort (voices[static_cast<size_t> (target)].begin(), voices[static_cast<size_t> (target)].end(),
                           [&] (int a, int b) { return items[static_cast<size_t> (a)].x < items[static_cast<size_t> (b)].x; });
            }

            // Triplets whose "3" was left off (engravers print it on the first
            // few only). Only when a voice overflows its bar, only for beamed
            // groups of three (or six) equal notes with no tuplet, and only if
            // that makes the voice fill the bar exactly.
            for (auto& v : voices)
            {
                if (settled) break;
                Fraction sum;
                for (int ii : v) if (! items[static_cast<size_t> (ii)].grace) sum += items[static_cast<size_t> (ii)].duration;
                if (sum <= length) continue;
                std::vector<std::vector<int>> groups;
                std::vector<int> notes;
                for (int ii : v) if (! items[static_cast<size_t> (ii)].grace) notes.push_back (ii);
                for (size_t i = 0; i < notes.size(); ++i)
                {
                    if (! groups.empty() && i > 0 && sharesBeam (notes[i - 1], notes[i])) groups.back().push_back (notes[i]);
                    else groups.push_back ({ notes[i] });
                }
                std::vector<std::vector<int>> candidates;
                for (const auto& g : groups)
                {
                    if (g.size() != 3 && g.size() != 6) continue;
                    bool equal = true;
                    for (int ii : g)
                    {
                        const auto& it = items[static_cast<size_t> (ii)];
                        equal = equal && ! it.rest && ! it.tuplet.active() && it.dots == 0 && it.type == items[static_cast<size_t> (g.front())].type;
                    }
                    if (equal) candidates.push_back (g);
                }
                if (candidates.empty()) continue;
                Fraction trial = sum;
                for (const auto& g : candidates)
                    for (int ii : g) trial -= items[static_cast<size_t> (ii)].duration * Fraction (1, 3);
                if (trial != length) continue;
                std::vector<Box> guessed;
                for (const auto& g : candidates)
                    for (size_t k2 = 0; k2 < g.size(); ++k2)
                    {
                        auto& it = items[static_cast<size_t> (g[k2])];
                        it.tuplet.actual = static_cast<int> (g.size()) == 6 ? 6 : 3;
                        it.tuplet.normal = static_cast<int> (g.size()) == 6 ? 4 : 2;
                        it.tuplet.start = k2 == 0;
                        it.tuplet.stop = k2 + 1 == g.size();
                        it.duration = itemDuration (it);
                        for (const auto& n : it.notes) guessed.push_back (n.box);
                    }
                bar.problems.push_back ({ Issue::Info, "Triplets without a printed 3 were read as triplets: the bar only adds up that way.", guessed });
            }

            auto boxOf = [&] (const Item& it) {
                if (it.rest) return it.glyph >= 0 ? page.glyphs[static_cast<size_t> (it.glyph)].box : Box {};
                Box box;
                for (const auto& n : it.notes) box.add (n.box);
                return box;
            };

            // Onsets: each voice in turn; a second voice lines up with the first by position.
            std::vector<std::pair<double, Fraction>> columns;
            Fraction longest;
            for (size_t v = 0; v < voices.size(); ++v)
            {
                if (settled)
                {
                    Fraction next = length;
                    for (size_t i = voices[v].size(); i-- > 0;)
                    {
                        auto& it = items[static_cast<size_t> (voices[v][i])];
                        if (it.grace) it.offset = next; else next = it.offset;
                        it.voice = static_cast<int> (v) + 1;
                    }
                    longest = length;
                    continue;
                }
                // One voice of several: its own notes are what to look at.
                auto printed = [&] (size_t most) {
                    std::vector<Box> at;
                    if (voices.size() > 1)
                        for (int ii : voices[v])
                            if (! items[static_cast<size_t> (ii)].grace && at.size() < most) at.push_back (boxOf (items[static_cast<size_t> (ii)]));
                    return at;
                };
                Fraction t;
                bool firstAnchored = false, firstSeen = false;
                // A voice whose first notes stand alone, to the right of notes whose
                // beat is known, begins in the middle of the bar: its beat is counted
                // back from the first of its notes that lines up.
                std::optional<Fraction> begins;
                {
                    auto known = [&] (const Item& it) -> std::optional<Fraction> {
                        const double cx = (it.x + it.x1) * 0.5;
                        for (const auto& c : grid[r]) if (std::abs (c.first - cx) < 0.7 * sp) return c.second;
                        if (v > 0) for (const auto& c : columns) if (std::abs (c.first - it.x) < 0.6 * sp) return c.second;
                        return std::nullopt;
                    };
                    Fraction before;
                    double firstX = -1;
                    for (int ii : voices[v])
                    {
                        const auto& it = items[static_cast<size_t> (ii)];
                        if (it.grace) continue;
                        if (it.measureRest) break;
                        const auto beat = known (it);
                        if (firstX < 0) { if (beat) break; firstX = it.x; }
                        if (! beat) { before += it.duration; continue; }
                        Fraction left (-1);
                        for (const auto& c : grid[r]) if (c.first < firstX - 0.2 * sp && c.second > left) left = c.second;
                        if (v > 0) for (const auto& c : columns) if (c.first < firstX - 0.8 * sp && c.second > left) left = c.second;
                        if (*beat > before && left >= Fraction (0) && *beat - before > left) begins = *beat - before;
                        break;
                    }
                }
                for (int ii : voices[v])
                {
                    auto& it = items[static_cast<size_t> (ii)];
                    if (! it.grace && ! it.measureRest)
                    {
                        // a gap in this voice: its next note stands in a later column
                        bool anchored = false;
                        const double cx = (it.x + it.x1) * 0.5;
                        for (const auto& c : grid[r])
                            if (std::abs (c.first - cx) < 0.7 * sp) { anchored = true; if (c.second > t) t = c.second; break; }
                        if (v > 0)
                            for (const auto& c : columns)
                                if (std::abs (c.first - it.x) < 0.6 * sp) { anchored = true; if (c.second > t) t = c.second; break; }
                        if (! firstSeen && begins) { t = *begins; anchored = true; }
                        if (! firstSeen) { firstAnchored = anchored; firstSeen = true; }
                    }
                    it.offset = t;
                    it.voice = static_cast<int> (v) + 1;
                    if (! it.grace)
                    {
                        if (v == 0) columns.push_back ({ it.x, t });
                        t += it.duration;
                    }
                }
                if (t > longest) longest = t;
                if (v > 0 && t < length && firstSeen && ! firstAnchored)
                    bar.problems.push_back ({ Issue::Warning, "Voice " + std::to_string (v + 1) + " does not fill the bar and its first note could not be lined up with another part; check where it starts.", printed (1) });
                if (t > length)
                    bar.problems.push_back ({ Issue::Error, "Voice " + std::to_string (v + 1) + " adds up to " + t.str() + " beats, more than the "
                                                             + std::to_string (time.beats) + "/" + std::to_string (time.beatType) + " bar holds.", printed (999) });
            }
            bar.content = longest;

            // Events, voice by voice.
            for (size_t v = 0; v < voices.size(); ++v)
                for (int ii : voices[v])
                {
                    auto& it = items[static_cast<size_t> (ii)];
                    Event e;
                    e.rest = it.rest;
                    e.measureRest = it.measureRest;
                    e.grace = it.grace;
                    e.graceSlash = it.grace && it.slash;
                    e.type = it.type;
                    e.dots = it.dots;
                    e.tuplet = it.tuplet;
                    e.tremolo = it.tremolo;
                    e.tremoloType = it.tremoloType;
                    e.duration = it.duration;
                    e.offset = it.offset;
                    e.voice = it.voice;
                    e.stem = it.dir;
                    e.notes = it.notes;
                    e.x = it.x;
                    e.box = boxOf (it);
                    if (it.stem >= 0)
                    {
                        e.stemX = stems[static_cast<size_t> (it.stem)].x;
                        e.stemEnd = stems[static_cast<size_t> (it.stem)].freeY;
                    }
                    for (const auto& a : it.articulations) e.articulations.push_back (a);
                    for (const auto& s : it.slurs) e.articulations.push_back (std::string ("slur:") + (s.second ? "start:" : "stop:") + std::to_string (s.first));
                    bar.events.push_back (e);
                }

            // Beams, level by level, from which beam strokes neighbours share.
            for (size_t v = 0; v < voices.size(); ++v)
            {
                std::vector<int> beamed;
                for (int ii : voices[v])
                    if (items[static_cast<size_t> (ii)].stem >= 0 && ! stems[static_cast<size_t> (items[static_cast<size_t> (ii)].stem)].levels.empty())
                        beamed.push_back (ii);
                auto shares = [&] (int a, int b, int level) {
                    const auto& la = stems[static_cast<size_t> (items[static_cast<size_t> (a)].stem)].levels;
                    const auto& lb = stems[static_cast<size_t> (items[static_cast<size_t> (b)].stem)].levels;
                    if (static_cast<size_t> (level) >= la.size()) return false;
                    for (int s : la[static_cast<size_t> (level)])
                        for (const auto& l : lb)
                            for (int t : l) if (s == t) return true;
                    return false;
                };
                for (size_t i = 0; i < beamed.size(); ++i)
                {
                    const int a = beamed[i];
                    const auto& lv = stems[static_cast<size_t> (items[static_cast<size_t> (a)].stem)].levels;
                    std::vector<int> marks;
                    for (size_t level = 0; level < lv.size(); ++level)
                    {
                        const bool left = i > 0 && shares (a, beamed[i - 1], static_cast<int> (level));
                        const bool right = i + 1 < beamed.size() && shares (a, beamed[i + 1], static_cast<int> (level));
                        int mark;
                        if (left && right) mark = 2;
                        else if (right) mark = 1;
                        else if (left) mark = 3;
                        else
                        {
                            const auto& seg = page.segments[static_cast<size_t> (lv[level].front())];
                            mark = (seg.a.x + seg.b.x) * 0.5 > stems[static_cast<size_t> (items[static_cast<size_t> (a)].stem)].x ? 4 : 5;
                        }
                        marks.push_back (mark);
                    }
                    for (auto& e : bar.events)
                        if (std::abs (e.x - items[static_cast<size_t> (a)].x) < 1e-6 && e.voice == items[static_cast<size_t> (a)].voice && ! e.rest)
                            e.beams = marks;
                }
            }

            // Clef changes: at the onset of the first note after them.
            for (size_t c = 0; c < bar.clefs.size(); ++c)
            {
                Fraction at = bar.content;
                for (int ii : list)
                    if (items[static_cast<size_t> (ii)].x > bar.clefX[c] && ! items[static_cast<size_t> (ii)].grace && items[static_cast<size_t> (ii)].offset < at)
                        at = items[static_cast<size_t> (ii)].offset;
                bar.clefs[c].offset = at;
            }
        }
        st.time = time;
    }

    // What stands further right on the page sounds later, on whatever staff. Where
    // the beats say otherwise one of the two is misplaced, though each adds up.
    for (size_t r = 0; r < ranges.size(); ++r)
    {
        std::vector<std::pair<int, int>> here;   // item, its staff in the system
        for (size_t i = 0; i < items.size(); ++i)
            if (items[i].bar == static_cast<int> (r) && ! items[i].grace && ! items[i].measureRest && items[i].duration > Fraction (0))
                if (const auto at = std::find (sys.staves.begin(), sys.staves.end(), items[i].staff); at != sys.staves.end())
                    here.push_back ({ static_cast<int> (i), static_cast<int> (at - sys.staves.begin()) });
        // A staff can be relied on when its beats are settled, or when its one
        // voice fills the bar.
        auto sure = [&] (int k) {
            const auto& bar = out.staves[static_cast<size_t> (k)][r];
            if (settledBars.count ({ k, r }) > 0) return true;
            Fraction length = startTime[static_cast<size_t> (k)].length();
            for (size_t q = 0; q <= r; ++q) if (out.staves[static_cast<size_t> (k)][q].time) length = out.staves[static_cast<size_t> (k)][q].time->length();
            return bar.content == length && std::all_of (here.begin(), here.end(), [&] (const auto& h) { return h.second != k || items[static_cast<size_t> (h.first)].voice == 1; });
        };
        struct Clash { int a, b, ka, kb; };
        std::vector<Clash> clashes;
        for (const auto& [a, ka] : here)
            for (const auto& [b, kb] : here)
            {
                const auto& A = items[static_cast<size_t> (a)];
                const auto& B = items[static_cast<size_t> (b)];
                const double apart = (B.x - A.x) / layout.staves[static_cast<size_t> (A.staff)].space;
                // Of notes that begin together one can stand aside, by up to two heads.
                const bool oneWay = A.staff == B.staff && A.dir == B.dir && A.dir != 0 && ! A.rest && ! B.rest;
                if (apart > 1.6 && (A.offset > B.offset || (A.offset == B.offset && (oneWay || apart > 2.6)))) clashes.push_back ({ a, b, ka, kb });
            }
        // The staff at odds with the most others is the one to look at.
        std::map<int, std::vector<Box>> wrong;
        while (! clashes.empty())
        {
            std::map<int, std::set<int>> against;
            for (const auto& c : clashes) { against[c.ka].insert (c.kb); against[c.kb].insert (c.ka); }
            auto weight = [&] (int k) { return std::make_tuple (against[k].count (k) > 0, ! sure (k), against[k].size()); };
            auto worst = weight (against.begin()->first);
            for (const auto& [k, others] : against) worst = std::max (worst, weight (k));
            std::set<int> blamed;
            for (const auto& [k, others] : against) if (weight (k) == worst) blamed.insert (k);
            for (const auto& c : clashes)
                for (const auto& [ii, k] : { std::pair (c.a, c.ka), std::pair (c.b, c.kb) })
                    if (blamed.count (k) > 0)
                    {
                        const auto& it = items[static_cast<size_t> (ii)];
                        auto& at = wrong[k];
                        if (it.rest && it.glyph >= 0) at.push_back (page.glyphs[static_cast<size_t> (it.glyph)].box);
                        for (const auto& n : it.notes) at.push_back (n.box);
                    }
            clashes.erase (std::remove_if (clashes.begin(), clashes.end(), [&] (const Clash& c) { return blamed.count (c.ka) > 0 || blamed.count (c.kb) > 0; }), clashes.end());
        }
        for (const auto& [k, at] : wrong)
            out.staves[static_cast<size_t> (k)][r].problems.push_back ({ Issue::Warning, "These notes stand in one order on the page and were read in another; check their beats.", at });
    }

    for (int k = 0; k < nStaves; ++k)
        readOctaveLines (sys, k, barOf, out.staves[static_cast<size_t> (k)], state[static_cast<size_t> (stateIndexOfStaff[static_cast<size_t> (k)])]);

    // Dynamics: letters next to each other make one marking.
    std::vector<DynamicRead> dynamicsRead;
    const auto lyrics = lyricsUnder (sys);
    std::vector<int> dynamicStaff (page.glyphs.size(), -1);
    for (size_t i = 0; i < page.glyphs.size(); ++i)
        if (! dynamicLetters (page.glyphs[i].name).empty() && std::find (sys.staves.begin(), sys.staves.end(), glyphStaff[i]) != sys.staves.end())
            dynamicStaff[i] = staffOfMark (sys, lyrics, page.glyphs[i].origin.y - 0.4 * layout.staves[static_cast<size_t> (sys.staves.front())].space);
    for (int k = 0; k < nStaves; ++k)
    {
        const int si = sys.staves[static_cast<size_t> (k)];
        const auto& staff = layout.staves[static_cast<size_t> (si)];
        const double sp = staff.space;
        std::vector<int> dyn;
        for (size_t i = 0; i < page.glyphs.size(); ++i)
            if (dynamicStaff[i] == k) dyn.push_back (static_cast<int> (i));
        std::sort (dyn.begin(), dyn.end(), [&] (int a, int b) { return page.glyphs[static_cast<size_t> (a)].box.x0 < page.glyphs[static_cast<size_t> (b)].box.x0; });
        std::vector<bool> done (dyn.size(), false);
        for (size_t a = 0; a < dyn.size(); ++a)
        {
            if (done[a]) continue;
            Box box = page.glyphs[static_cast<size_t> (dyn[a])].box;
            std::string word = dynamicLetters (page.glyphs[static_cast<size_t> (dyn[a])].name);
            done[a] = true;
            for (size_t b = a + 1; b < dyn.size(); ++b)
            {
                const auto& g = page.glyphs[static_cast<size_t> (dyn[b])];
                if (done[b] || g.box.x0 - box.x1 > 0.5 * sp || std::abs (g.origin.y - page.glyphs[static_cast<size_t> (dyn[a])].origin.y) > 0.3 * sp) continue;
                word += dynamicLetters (g.name);
                box.add (g.box);
                done[b] = true;
            }
            const int bar = barOf (box.cx());
            if (bar < 0) continue;
            auto& sb = out.staves[static_cast<size_t> (k)][static_cast<size_t> (bar)];
            Direction d;
            d.staff = 1;
            d.below = box.cy() > staff.middle();
            d.dynamics = isKnownDynamic (word) ? word : "other:" + word;
            // at the onset of the nearest note or rest
            double bestD = 1e9;
            for (const auto& e : sb.events)
            {
                if (e.grace) continue;
                const double dd = std::abs (e.x - box.x0);
                if (dd < bestD) { bestD = dd; d.offset = e.offset; }
            }
            sb.directions.push_back (d);
            dynamicsRead.push_back ({ k, box, bar, d.offset });
        }
    }
    readHairpins (sys, barOf, dynamicsRead, lyrics, out);

    // Part names, from text left of the first system's staves.
    out.staffNames.assign (static_cast<size_t> (nStaves), std::string());
    for (int k = 0; k < nStaves; ++k)
    {
        const auto& staff = layout.staves[static_cast<size_t> (sys.staves[static_cast<size_t> (k)])];
        std::vector<const Text*> words;
        for (const auto& t : page.texts)
            if (t.box.x1 < staff.x0 - 0.3 * staff.space && t.box.cy() > staff.top() - 1.5 * staff.space && t.box.cy() < staff.bottom() + 1.5 * staff.space)
                words.push_back (&t);
        std::sort (words.begin(), words.end(), [] (const Text* a, const Text* b) { return a->box.x0 < b->box.x0; });
        std::string name;
        for (const auto* t : words) name += (name.empty() ? "" : " ") + t->text;
        out.staffNames[static_cast<size_t> (k)] = name;
    }
    return out;
}

// ===========================================================================

// One part of one system, as it shows: for matching to the score's parts
// when systems show different staves (empty staves hidden).
struct SystemPart
{
    int staves = 1;
    bool cutaway = false;       // printed over a few bars only
    bool small = false;         // on smaller staves than others of the system
    std::vector<int> clefs;     // per staff: 0 G, 1 F, 2 C, 3 other, -1 none
    std::vector<bool> sung;     // per staff: words under it
    std::string name;           // the label left of it, full or abbreviated
    std::vector<std::string> aliases;   // every label it has been seen with
};

std::string squeeze (const std::string& s)
{
    std::string out;
    for (char c : s)
        if (std::isalnum (static_cast<unsigned char> (c))) out += static_cast<char> (std::tolower (static_cast<unsigned char> (c)));
    return out;
}

// "Pno." and "Piano", "Vc." and "Violoncello": the short one's letters, in
// order, starting with the same letter.
bool sameName (const std::string& a, const std::string& b)
{
    const auto x = squeeze (a), y = squeeze (b);
    if (x.empty() || y.empty()) return false;
    if (x == y) return true;
    const auto& shortOne = x.size() <= y.size() ? x : y;
    const auto& longOne = x.size() <= y.size() ? y : x;
    if (shortOne[0] != longOne[0]) return false;
    size_t k = 0;
    for (char c : longOne)
        if (k < shortOne.size() && c == shortOne[k]) ++k;
    return k == shortOne.size();
}

double matchCost (const SystemPart& here, const SystemPart& known)
{
    const auto &a = here, &b = known;
    double c = (a.cutaway != b.cutaway ? 1.0 : 0.0) + (a.small != b.small ? 1.0 : 0.0);
    if (a.staves != b.staves)
    {
        // A voice that divides: its one staff becomes two alike, braced, and
        // one again after. A piano never does (its clefs differ), nor does a
        // guitar when a singer joins it. One line of a divided voice may have
        // few words or none, and a singer may rest for a whole system.
        if (a.staves + b.staves != 3) return 50.0;
        auto anySung = [] (const SystemPart& p) { return std::find (p.sung.begin(), p.sung.end(), true) != p.sung.end(); };
        const bool allAlike = std::adjacent_find (known.sung.begin(), known.sung.end(), std::not_equal_to<>()) == known.sung.end();
        if (! allAlike) return 50.0;   // a singer and a player, braced
        if (known.staves == 1 ? anySung (here) != anySung (known) : anySung (here) && ! anySung (known)) return 50.0;
        for (const auto* p : { &a, &b })
            for (int clef : p->clefs) if (clef < 0 || clef != a.clefs.front()) return 50.0;
        c += 2.0;
    }
    for (size_t i = 0; i < a.clefs.size() && i < b.clefs.size(); ++i)
        if (a.clefs[i] != b.clefs[i] && a.clefs[i] >= 0 && b.clefs[i] >= 0) c += 1.0;   // a clef can change between systems
    if (! a.name.empty() && ! b.name.empty())
    {
        bool same = sameName (a.name, b.name);
        for (const auto& alias : b.aliases) same = same || sameName (a.name, alias);
        if (same) return 0.0;
        c += 2.0;   // "Cello" and "Vc." share no letters: a different name counts, but does not decide
    }
    return c;
}

std::vector<SystemPart> systemParts (const PageInk& page, const PageLayout& layout, const System& sys)
{
    std::vector<SystemPart> out;
    double full = 0;
    for (int si : sys.staves) full = std::max (full, layout.staves[static_cast<size_t> (si)].space);
    for (size_t k = 0; k < sys.staves.size(); ++k)
    {
        if (k == 0 || sys.partOfStaff[k] != sys.partOfStaff[k - 1]) { SystemPart fresh; fresh.staves = 0; fresh.cutaway = sys.cutaway[k]; fresh.small = layout.staves[static_cast<size_t> (sys.staves[k])].space < 0.9 * full; out.push_back (fresh); }
        auto& part = out.back();
        ++part.staves;
        const auto& staff = layout.staves[static_cast<size_t> (sys.staves[k])];
        int clef = -1;
        double bestX = 1e9;
        for (const auto& g : page.glyphs)
        {
            if (! isClefName (g.name) || g.box.x0 > staff.x0 + 8 * staff.space || g.box.x0 < staff.x0 - staff.space) continue;
            if (g.origin.y < staff.top() - staff.space || g.origin.y > staff.bottom() + staff.space) continue;
            if (g.box.x0 < bestX)
            {
                bestX = g.box.x0;
                clef = g.name.rfind ("gClef", 0) == 0 ? 0 : g.name.rfind ("fClef", 0) == 0 ? 1 : g.name.rfind ("cClef", 0) == 0 ? 2 : 3;
            }
        }
        part.clefs.push_back (clef);
    }
    // labels: text left of the part's staves
    size_t k = 0;
    for (auto& part : out)
    {
        const auto& top = layout.staves[static_cast<size_t> (sys.staves[k])];
        const auto& bottom = layout.staves[static_cast<size_t> (sys.staves[k + static_cast<size_t> (part.staves) - 1])];
        std::vector<const Text*> words;
        for (const auto& t : page.texts)
            if (t.box.x1 < top.x0 - 0.3 * top.space && t.box.cy() > top.top() - 1.5 * top.space && t.box.cy() < bottom.bottom() + 1.5 * bottom.space)
                words.push_back (&t);
        std::sort (words.begin(), words.end(), [] (const Text* a, const Text* b) { return std::abs (a->box.cy() - b->box.cy()) > 2 ? a->box.cy() < b->box.cy() : a->box.x0 < b->box.x0; });
        for (const auto* t : words) part.name += (part.name.empty() ? "" : " ") + t->text;
        k += static_cast<size_t> (part.staves);
    }
    return out;
}

// The first tempo on a page: a metronome mark ("quarter = 120"), else a
// tempo word. In quarter notes per minute; 0 if there is none.
double tempoOn (const PageInk& page)
{
    for (const auto& g : page.glyphs)
    {
        if (g.name.rfind ("metNote", 0) != 0) continue;
        double unit = 0;
        if (g.name.find ("Quarter") != std::string::npos) unit = 1;
        else if (g.name.find ("Half") != std::string::npos) unit = 2;
        else if (g.name.find ("Whole") != std::string::npos) unit = 4;
        else if (g.name.find ("8th") != std::string::npos) unit = 0.5;
        else if (g.name.find ("16th") != std::string::npos) unit = 0.25;
        if (unit == 0) continue;
        for (const auto& d : page.glyphs)
            if (d.name == "metAugmentationDot" && d.box.x0 >= g.box.x1 - 1 && d.box.x0 < g.box.x1 + g.size * 0.3 && std::abs (d.origin.y - g.origin.y) < g.size * 0.3)
                unit *= 1.5;
        // the number after it, on the same line
        const Text* best = nullptr;
        for (const auto& t : page.texts)
        {
            if (t.box.x0 < g.box.x1 - 1 || t.box.x0 > g.box.x1 + g.size * 2.5) continue;
            if (std::abs (t.box.y1 - g.origin.y) > g.size * 0.5 && std::abs (t.box.cy() - g.box.cy()) > g.size * 0.5) continue;
            if (t.text.find_first_of ("0123456789") == std::string::npos) continue;
            if (best == nullptr || t.box.x0 < best->box.x0) best = &t;
        }
        if (best == nullptr) continue;
        const auto digits = best->text.substr (best->text.find_first_of ("0123456789"));
        const double bpm = std::atof (digits.c_str());
        if (bpm >= 20 && bpm <= 400) return bpm * unit;
    }
    static const std::pair<const char*, double> words[] = {
        { "prestissimo", 200 }, { "presto", 168 }, { "vivace", 156 }, { "allegro", 132 }, { "allegretto", 112 },
        { "moderato", 108 }, { "andantino", 96 }, { "andante", 84 }, { "adagietto", 72 }, { "adagio", 66 },
        { "larghetto", 60 }, { "lento", 56 }, { "largo", 50 }, { "grave", 44 } };
    for (const auto& t : page.texts)
    {
        std::string w;
        for (char c : t.text) w += static_cast<char> (std::tolower (static_cast<unsigned char> (c)));
        for (const auto& [name, q] : words)
            if (w.rfind (name, 0) == 0) return q;
    }
    return 0;
}

PageVerdict judgePage (const PageInk& page, const PageLayout& layout)
{
    PageVerdict v;
    double pictureArea = 0;
    for (const auto& p : page.pictures) pictureArea += std::max (0.0, p.box.width()) * std::max (0.0, p.box.height());
    const double pageArea = std::max (1.0, page.width * page.height);
    int musicGlyphs = 0;
    for (const auto& g : page.glyphs)
        if (headKind (g.name) != HeadKind::None || restType (g.name) != 99 || isClefName (g.name)) ++musicGlyphs;

    if (! layout.staves.empty() && musicGlyphs > 0)
    {
        v.kind = PageVerdict::Music;
        return v;
    }
    if (pictureArea > 0.3 * pageArea && musicGlyphs == 0)
    {
        v.kind = PageVerdict::Scanned;
        v.reason = "This page is a picture (a scan or a photo), not computer-made notation, so it was not read.";
        return v;
    }
    if (! page.unknownMusicFonts.empty())
    {
        v.kind = PageVerdict::Unreadable;
        v.reason = "This page uses the music font \"" + page.unknownMusicFonts.front()
                 + "\", which places symbols on ordinary letters; it cannot be read without guessing, so it was not read.";
        return v;
    }
    if (! layout.staves.empty())
    {
        v.kind = PageVerdict::Unreadable;
        v.reason = "This page has staves but its symbols are drawn as shapes rather than set in a music font, so it was not read.";
        return v;
    }
    if (page.damaged)
    {
        v.kind = PageVerdict::Unreadable;
        v.reason = "The PDF is damaged on this page, so it was not read. Any music on it is missing.";
        return v;
    }
    v.kind = PageVerdict::NoMusic;
    v.reason = "No music on this page.";
    return v;
}

std::string partNameFrom (const std::string& s)
{
    std::string out = s;
    while (! out.empty() && out.back() == ' ') out.pop_back();
    return out;
}
} // namespace

// A hairpin broken by the end of a line of music is drawn as two, open where
// they were cut: a crescendo's second half does not begin at a point, a
// diminuendo's first half does not end at one. They are made one again. A half
// without its other half is marked.
static void joinHairpins (std::vector<Part>& parts, std::vector<Issue>& issues)
{
    for (size_t p = 0; p < parts.size(); ++p)
        for (int staff = 1; staff <= parts[p].staves; ++staff)
        {
            auto& measures = parts[p].measures;
            struct Ref { size_t bar, index; };
            std::vector<Ref> ends;
            for (size_t b = 0; b < measures.size(); ++b)
                for (size_t i = 0; i < measures[b].directions.size(); ++i)
                    if (measures[b].directions[i].hairpin != 0 && measures[b].directions[i].staff == staff) ends.push_back ({ b, i });
            auto at = [&] (const Ref& r) -> Direction& { return measures[r.bar].directions[r.index]; };
            auto topOf = [&] (size_t b) {
                for (const auto& pl : measures[b].places) if (pl.staff == staff) return std::make_pair (pl.page, pl.box.y0);
                return std::make_pair (-1, 0.0);
            };
            std::vector<Ref> gone;
            for (size_t i = 0; i + 1 < ends.size(); ++i)
            {
                auto& stop = at (ends[i]);
                auto& start = at (ends[i + 1]);
                if (! stop.hairpinStop || start.hairpinStop || stop.hairpin != start.hairpin || ! (stop.hairpinCut || start.hairpinCut)) continue;
                if (ends[i + 1].bar != ends[i].bar + 1 || topOf (ends[i].bar) == topOf (ends[i + 1].bar)) continue;   // not over a line's end
                stop.hairpinCut = start.hairpinCut = false;
                gone.push_back (ends[i]);
                gone.push_back (ends[i + 1]);
            }
            for (const auto& r : ends)
            {
                if (! at (r).hairpinCut) continue;
                at (r).hairpinCut = false;
                PlaceOnPage place;
                for (const auto& pl : measures[r.bar].places) if (pl.staff == staff) place = pl;
                issues.push_back ({ Issue::Warning, place.page, place.box, static_cast<int> (r.bar), static_cast<int> (p),
                                    "A hairpin here looks like half of one that runs over a line break, but its other half was not found. Check where it begins and ends." });
            }
            std::sort (gone.begin(), gone.end(), [] (const Ref& a, const Ref& b) { return std::tie (a.bar, a.index) > std::tie (b.bar, b.index); });
            for (const auto& r : gone) measures[r.bar].directions.erase (measures[r.bar].directions.begin() + static_cast<std::ptrdiff_t> (r.index));
        }
}

// The dotted barlines (by where they stand) that do not end a bar: the music
// between two whole barlines makes one bar of the time signature on some
// staff, and no staff has a bar's worth in any of the pieces. A new key or time
// after it begins a bar.
std::set<double> barlinesInsideBars (const SystemRead& read, const System& sys, TimeSignature time)
{
    std::set<double> inside;
    auto dotted = [&] (double x) {
        return std::any_of (sys.bars.begin(), sys.bars.end(), [&] (const BarColumn& b) { return b.style == BarStyle::Dashed && std::abs (b.x() - x) < 0.5; });
    };
    if (read.staves.empty()) return inside;
    const auto& top = read.staves.front();
    for (size_t first = 0; first < top.size();)
    {
        if (top[first].time) time = *top[first].time;
        size_t last = first;
        while (last + 1 < top.size() && dotted (top[last].box.x1) && ! top[last + 1].time && ! top[last + 1].key) ++last;
        bool whole = false, full = false;
        for (const auto& staff : read.staves)
        {
            Fraction sum;
            bool all = true;
            for (size_t b = first; b <= last; ++b)
            {
                const bool barRest = staff[b].events.size() == 1 && staff[b].events.front().measureRest;
                all = all && staff[b].hasNotes && ! barRest;
                full = full || (! barRest && staff[b].content >= time.length());
                sum = sum + staff[b].content;
            }
            whole = whole || (all && sum == time.length());
        }
        if (last > first && whole && ! full)
            for (const auto& b : sys.bars)
                if (b.style == BarStyle::Dashed && b.x() > top[first].box.x0 && b.x() < top[last].box.x1 - 0.5) inside.insert (b.x());
        first = last + 1;
    }
    return inside;
}

ReadResult readScore (const std::vector<PageInk>& pages)
{
    ReadResult result;
    std::vector<SystemPart> known;                       // the score's parts, as first seen
    std::vector<std::vector<StaffState>> partState;      // per part, per staff
    int globalBar = 0;
    struct OpenVolta { int bar = -1; std::string number; } openVolta, pendingVolta;   // a bracket running on past a system's end
    std::vector<Part>& parts = result.score.parts;

    for (const auto& page : pages)
    {
        auto layout = findLayout (page);
        auto verdict = judgePage (page, layout);
        verdict.quarterTurns = page.quarterTurns;
        verdict.width = page.width;
        verdict.height = page.height;
        result.pages.push_back (verdict);
        if (verdict.kind != PageVerdict::Music)
        {
            if (verdict.kind != PageVerdict::NoMusic)
                result.issues.push_back ({ Issue::Error, page.number, { 0, 0, page.width, page.height }, -1, -1, verdict.reason });
            continue;
        }

        // Every bar that is here may add up while others are gone (0015).
        if (page.damaged)
        {
            result.pages.back().partly = true;
            result.issues.push_back ({ Issue::Error, page.number, { 0, 0, page.width, page.height }, -1, -1,
                                      "The PDF is damaged on this page and only part of it could be read. Notes or whole bars may be missing." });
        }

        // Title and composer: the first page's text above its first staff.
        if (result.score.title.empty() && ! layout.staves.empty())
        {
            const double top = layout.staves.front().top() - 2 * layout.staves.front().space;
            const Text* biggest = nullptr;
            for (const auto& t : page.texts)
                if (t.box.y1 < top && (biggest == nullptr || t.size > biggest->size + 0.1)) biggest = &t;
            if (biggest != nullptr && biggest->size > 12.0)
            {
                std::vector<const Text*> line;
                for (const auto& t : page.texts)
                    if (t.box.y1 < top && std::abs (t.size - biggest->size) < 0.2 && std::abs (t.box.cy() - biggest->box.cy()) < biggest->size * 0.6)
                        line.push_back (&t);
                std::sort (line.begin(), line.end(), [] (const Text* a, const Text* b) { return a->box.x0 < b->box.x0; });
                for (const auto* t : line) result.score.title += (result.score.title.empty() ? "" : " ") + t->text;
                std::vector<const Text*> right;
                for (const auto& t : page.texts)
                    if (t.box.y1 < top && t.box.x1 > page.width * 0.6 && t.box.y0 > biggest->box.y1 && t.size < biggest->size)
                        right.push_back (&t);
                if (! right.empty())
                {
                    const double y = right.front()->box.cy();
                    std::sort (right.begin(), right.end(), [] (const Text* a, const Text* b) { return a->box.x0 < b->box.x0; });
                    for (const auto* t : right)
                        if (std::abs (t->box.cy() - y) < t->size * 0.6)
                            result.score.composer += (result.score.composer.empty() ? "" : " ") + t->text;
                }
            }
        }

        if (page.unnamedMusicGlyphs > 0)
            result.issues.push_back ({ Issue::Warning, page.number, { 0, 0, page.width, page.height }, -1, -1,
                                      std::to_string (page.unnamedMusicGlyphs) + " music symbols on this page could not be named and were left out; check the page." });

        if (result.score.quartersPerMinute <= 0) result.score.quartersPerMinute = tempoOn (page);

        PageReader reader (page, layout);
        reader.prepare();

        for (size_t s = 0; s < layout.systems.size(); ++s)
        {
            const auto& sys = layout.systems[s];

            // This system's parts: how many staves, their clefs, their label.
            std::vector<SystemPart> here = systemParts (page, layout, sys);
            {
                const auto words = reader.lyricsUnder (sys);
                size_t k = 0;
                for (auto& h : here)
                    for (int st = 0; st < h.staves; ++st, ++k) h.sung.push_back (words[k] > 0);
            }
            if (std::getenv ("ANS_DEBUG_PARTS") != nullptr)
            {
                std::fprintf (stderr, "page %d system %zu:", page.number + 1, s);
                for (const auto& h : here) std::fprintf (stderr, " [%d staves, clef %d, '%s']", h.staves, h.clefs.empty() ? -9 : h.clefs[0], h.name.c_str());
                std::fprintf (stderr, "\n");
            }

            // Match them to the score's parts: by label where there is one,
            // then by staves and clefs, in order. A part new to the score
            // (shown only once it plays) is added where it stands.
            std::vector<int> partOf (here.size(), -1);
            std::vector<std::vector<int>> couldBe;      // for each, the known parts it fits equally well (0037)
            std::vector<int> splitFrom;                  // parts whose earlier bars may belong to one that is new here
            {
                const size_t n = here.size(), mCount = known.size();
                const double inf = 1e9;
                std::vector<std::vector<double>> cost (n + 1, std::vector<double> (mCount + 1, inf));
                std::vector<std::vector<int>> step (n + 1, std::vector<int> (mCount + 1, 0));
                cost[0][0] = 0;
                for (size_t i = 0; i <= n; ++i)
                    for (size_t j = 0; j <= mCount; ++j)
                    {
                        if (cost[i][j] >= inf) continue;
                        if (i < n && j < mCount)
                        {
                            const double c = cost[i][j] + matchCost (here[i], known[j]);
                            if (c < cost[i + 1][j + 1]) { cost[i + 1][j + 1] = c; step[i + 1][j + 1] = 1; }
                        }
                        if (i < n && cost[i][j] + 3.0 < cost[i + 1][j]) { cost[i + 1][j] = cost[i][j] + 3.0; step[i + 1][j] = 2; }      // new part
                        if (j < mCount && cost[i][j] + 0.2 < cost[i][j + 1]) { cost[i][j + 1] = cost[i][j] + 0.2; step[i][j + 1] = 3; } // part not shown
                    }
                // The parts each could be at no greater cost: the page does not say which (0037).
                {
                    std::vector<std::vector<double>> rest (n + 1, std::vector<double> (mCount + 1, inf));
                    rest[n][mCount] = 0;
                    for (size_t i = n + 1; i-- > 0;)
                        for (size_t j = mCount + 1; j-- > 0;)
                        {
                            if (i < n && j < mCount) rest[i][j] = std::min (rest[i][j], rest[i + 1][j + 1] + matchCost (here[i], known[j]));
                            if (i < n) rest[i][j] = std::min (rest[i][j], rest[i + 1][j] + 3.0);
                            if (j < mCount) rest[i][j] = std::min (rest[i][j], rest[i][j + 1] + 0.2);
                        }
                    couldBe.assign (n, {});
                    for (size_t i = 0; i < n; ++i)
                        for (size_t j = 0; j < mCount; ++j)
                            if (cost[i][j] + matchCost (here[i], known[j]) + rest[i + 1][j + 1] < cost[n][mCount] + 1e-6) couldBe[i].push_back (static_cast<int> (j));
                    for (size_t i = 0; i < n; ++i)      // its own name settles it
                        for (int j : std::vector<int> (couldBe[i]))
                            if (! here[i].name.empty() && matchCost (here[i], known[static_cast<size_t> (j)]) < 1e-6
                                && (sameName (here[i].name, known[static_cast<size_t> (j)].name)
                                    || std::any_of (known[static_cast<size_t> (j)].aliases.begin(), known[static_cast<size_t> (j)].aliases.end(), [&] (const auto& a) { return sameName (here[i].name, a); })))
                                couldBe[i] = { j };
                }
                std::vector<std::pair<int, int>> path;
                for (size_t i = n, j = mCount; i > 0 || j > 0;)
                {
                    const int st = step[i][j];
                    if (st == 1) { path.push_back ({ static_cast<int> (i - 1), static_cast<int> (j - 1) }); --i; --j; }
                    else if (st == 2) { path.push_back ({ static_cast<int> (i - 1), -1 }); --i; }
                    else { --j; }
                }
                std::reverse (path.begin(), path.end());
                // insert new parts, keeping order
                int lastMatched = -1;
                int inserted = 0;
                std::vector<int> now (mCount);      // where each known part is once the new ones are in
                std::iota (now.begin(), now.end(), 0);
                for (auto& [i, j] : path)
                {
                    if (j >= 0)
                    {
                        const int p = j + inserted;
                        partOf[static_cast<size_t> (i)] = p;
                        lastMatched = p;
                        // it divides here for the first time
                        auto& k = known[static_cast<size_t> (p)];
                        if (here[static_cast<size_t> (i)].staves > k.staves)
                        {
                            k.staves = parts[static_cast<size_t> (p)].staves = here[static_cast<size_t> (i)].staves;
                            k.clefs = here[static_cast<size_t> (i)].clefs;
                            k.sung.assign (static_cast<size_t> (k.staves), k.sung.front());   // both are the voice that divides
                            partState[static_cast<size_t> (p)].resize (static_cast<size_t> (k.staves), partState[static_cast<size_t> (p)].front());
                            for (auto& st : partState[static_cast<size_t> (p)]) if (&st != &partState[static_cast<size_t> (p)].front()) { st.openTies.clear(); st.openSlurTies.clear(); }
                        }
                        continue;
                    }
                    const int at = lastMatched + 1;
                    known.insert (known.begin() + at, here[static_cast<size_t> (i)]);
                    partState.insert (partState.begin() + at, std::vector<StaffState> (static_cast<size_t> (here[static_cast<size_t> (i)].staves)));
                    Part fresh;
                    fresh.staves = here[static_cast<size_t> (i)].staves;
                    for (int b = 0; b < globalBar; ++b)
                    {
                        Measure m;
                        m.number = std::to_string (b + 1);
                        m.notShown = true;
                        if (! parts.empty()) { m.left = parts.front().measures[static_cast<size_t> (b)].left; m.hasLeft = parts.front().measures[static_cast<size_t> (b)].hasLeft; m.right = parts.front().measures[static_cast<size_t> (b)].right; }
                        fresh.measures.push_back (m);
                    }
                    parts.insert (parts.begin() + at, fresh);
                    for (auto& is : result.issues) if (is.part >= at) ++is.part;
                    partOf[static_cast<size_t> (i)] = at;
                    lastMatched = at;
                    ++inserted;
                    for (int& k : now) if (k >= at) ++k;
                }
                // Two lines here, one of them new, and either could be the one line of the bars before.
                if (inserted > 0)
                    for (size_t i = 0; i < n; ++i)
                        for (size_t o = i + 1; o < n; ++o)
                            if (std::any_of (couldBe[i].begin(), couldBe[i].end(), [&] (int j) { return std::find (couldBe[o].begin(), couldBe[o].end(), j) != couldBe[o].end(); }))
                                for (size_t k : { i, o })
                                    if (std::find (splitFrom.begin(), splitFrom.end(), partOf[k]) == splitFrom.end()) splitFrom.push_back (partOf[k]);
                for (auto& c : couldBe) for (int& j : c) j = now[static_cast<size_t> (j)];
                for (size_t i = 0; i < n; ++i)   // sung once, a singer's
                {
                    auto& k = known[static_cast<size_t> (partOf[i])];
                    for (size_t st = 0; st < k.sung.size() && st < here[i].sung.size(); ++st) k.sung[st] = k.sung[st] || here[i].sung[st];
                }
                // a known part remembers every label it is seen with
                for (size_t i = 0; i < n; ++i)
                {
                    if (partOf[i] < 0 || here[i].name.empty()) continue;
                    auto& k = known[static_cast<size_t> (partOf[i])];
                    if (k.name.empty()) k.name = here[i].name;
                    else if (std::find (k.aliases.begin(), k.aliases.end(), here[i].name) == k.aliases.end()) k.aliases.push_back (here[i].name);
                }
            }

            // Ambiguous: a part not shown here could have been one that is.
            bool ambiguous = false;
            for (size_t j = 0; j < known.size(); ++j)
            {
                if (std::find (partOf.begin(), partOf.end(), static_cast<int> (j)) != partOf.end()) continue;
                for (size_t i = 0; i < here.size(); ++i)
                    if (here[i].name.empty() && known[j].name.empty() && matchCost (here[i], known[j]) < 0.01) ambiguous = true;
            }
            const bool several = std::any_of (couldBe.begin(), couldBe.end(), [] (const auto& c) { return c.size() > 1; });
            if (ambiguous && ! several)
                result.issues.push_back ({ Issue::Warning, page.number, { sys.x0, layout.staves[static_cast<size_t> (sys.staves.front())].top(), sys.x1,
                                            layout.staves[static_cast<size_t> (sys.staves.back())].bottom() }, globalBar, -1,
                                          "Some parts are not shown in this system and the staves have no names; they were matched to parts by clef and order, which may be wrong." });

            // Each staff: its part and its place in it.
            std::vector<int> partIndex, staffInPart;
            {
                std::vector<int> seen (known.size(), 0);
                size_t staffK = 0;
                for (size_t i = 0; i < here.size(); ++i)
                    for (int st = 0; st < here[i].staves; ++st, ++staffK)
                    {
                        const int p = partOf[i];
                        int inPart = seen[static_cast<size_t> (p)]++;
                        if (inPart >= parts[static_cast<size_t> (p)].staves) inPart = parts[static_cast<size_t> (p)].staves - 1;
                        partIndex.push_back (p);
                        staffInPart.push_back (inPart);
                    }
            }

            // Read, with each staff's running state.
            std::vector<StaffState> flat;
            std::vector<int> flatIndex;
            for (size_t k = 0; k < sys.staves.size(); ++k)
            {
                flat.push_back (partState[static_cast<size_t> (partIndex[k])][static_cast<size_t> (staffInPart[k])]);
                flatIndex.push_back (static_cast<int> (k));
            }
            // A staff over a few bars only prints no clef or key: it has those of
            // the staff it stands by.
            for (size_t k = 0; k < sys.staves.size(); ++k)
            {
                if (! sys.cutaway[k]) continue;
                size_t by = k;
                for (size_t d = 1; d < sys.staves.size() && by == k; ++d)
                    for (size_t o : { k + d, k - d })
                        if (by == k && o < sys.staves.size() && ! sys.cutaway[o]) by = o;
                flat[k] = flat[by];
                flat[k].openTies.clear();
                flat[k].openSlurTies.clear();
                { flat[k].openOctaves = 0; flat[k].lostOctaves = false; }
            }
            // Dotted barlines that only divide a bar (15/8 as 6/8 and 9/8): read
            // the system once with them to see, and then without those.
            if (std::any_of (sys.bars.begin(), sys.bars.end(), [] (const BarColumn& b) { return b.style == BarStyle::Dashed; }))
            {
                auto trial = reader;
                auto trialState = flat;
                const auto inside = barlinesInsideBars (trial.readSystem (static_cast<int> (s), trialState, flatIndex), sys, flat.front().time);
                auto& columns = layout.systems[s].bars;
                columns.erase (std::remove_if (columns.begin(), columns.end(), [&] (const BarColumn& b) { return inside.count (b.x()) > 0; }), columns.end());
            }
            auto read = reader.readSystem (static_cast<int> (s), flat, flatIndex);
            if (std::getenv ("ANS_DEBUG_PARTS") != nullptr)
            {
                std::fprintf (stderr, "  -> %d bars; staves to parts:", read.bars);
                for (size_t k = 0; k < partIndex.size(); ++k) std::fprintf (stderr, " %d.%d", partIndex[k], staffInPart[k]);
                std::fprintf (stderr, "\n");
            }
            // Who a line belongs to, where the page does not say: every bar of it, for every part it could be (0037).
            {
                std::set<int> maybe;
                for (const auto& c : couldBe) if (c.size() > 1) maybe.insert (c.begin(), c.end());
                for (int p : maybe)
                    if (read.bars > 0)
                        result.issues.push_back ({ Issue::Warning, page.number, { sys.x0, layout.staves[static_cast<size_t> (sys.staves.front())].top(), sys.x1,
                                                    layout.staves[static_cast<size_t> (sys.staves.back())].bottom() }, globalBar, p,
                                                  "Not every part is shown in this line of music, and the staves have no names. Whose line is whose could not be told; check it.", {}, globalBar + read.bars - 1 });
                for (int p : splitFrom)
                    if (globalBar > 0)
                        for (const auto& other : parts)
                            if (! other.measures.empty() && ! other.measures.front().places.empty())
                            {
                                auto place = other.measures.front().places.front();
                                for (const auto& m : other.measures)      // the whole first line of them is outlined
                                    for (const auto& more : m.places)
                                        if (more.page == place.page && std::abs (more.box.y0 - place.box.y0) < 1.0) place.box.x1 = std::max (place.box.x1, more.box.x1);
                                result.issues.push_back ({ Issue::Warning, place.page, place.box, 0, p,
                                                          "A part that was not shown before begins in bar " + std::to_string (globalBar + 1) + ", beside one just like it. The bars before could belong to either; check whose they are.", {}, globalBar - 1 });
                                break;
                            }
            }
            for (size_t k = 0; k < sys.staves.size(); ++k)
                partState[static_cast<size_t> (partIndex[k])][static_cast<size_t> (staffInPart[k])] = flat[k];

            for (size_t k = 0; k < sys.staves.size(); ++k)
            {
                auto& part = parts[static_cast<size_t> (partIndex[k])];
                const auto name = partNameFrom (read.staffNames[k]);
                // a name, not an abbreviation: a trailing full stop is kept when
                // the label spells an instrument out ("Violino I.", "Viola.")
                if (part.name.empty() && ! name.empty() && name.size() > 2 && (name.back() != '.' || instruments::identify (name).fullName))
                    part.name = name;
            }

            std::vector<bool> shown (parts.size(), false);
            for (int p : partIndex) shown[static_cast<size_t> (p)] = true;

            for (int b = 0; b < read.bars; ++b)
            {
                for (size_t p = 0; p < parts.size(); ++p)
                {
                    Measure m;
                    m.number = std::to_string (globalBar + 1);
                    m.left = read.leftBar[static_cast<size_t> (b)];
                    m.hasLeft = read.hasLeft[static_cast<size_t> (b)];
                    m.right = read.rightBar[static_cast<size_t> (b)];
                    m.notShown = ! shown[p];
                    parts[p].measures.push_back (m);
                }
                for (size_t k = 0; k < sys.staves.size(); ++k)
                {
                    auto& sb = read.staves[k][static_cast<size_t> (b)];
                    const int p = partIndex[k];
                    const int staffNo = staffInPart[k] + 1;
                    auto& m = parts[static_cast<size_t> (p)].measures.back();
                    if (sb.notShown) { m.notShown = true; continue; }
                    if (sb.key && staffNo == 1) m.key = sb.key;
                    if (sb.time && staffNo == 1) m.time = sb.time;
                    if (sb.multiRest > 0) m.multiRest = std::max (m.multiRest, sb.multiRest);
                    for (auto& e : sb.events)
                    {
                        e.staff = staffNo;
                        m.events.push_back (e);
                    }
                    for (auto& d : sb.directions) { d.staff = staffNo; m.directions.push_back (d); }
                    for (auto& c : sb.clefs) { c.staff = staffNo; m.clefs.push_back (c); }
                    m.places.push_back ({ sb.page, sb.box, sb.settled, staffNo });
                    if (std::getenv ("ANS_DEBUG_BARS") != nullptr)
                        std::fprintf (stderr, "BAR %d page %d box %.1f %.1f %.1f %.1f\n", globalBar + 1, sb.page + 1, sb.box.x0, sb.box.y0, sb.box.x1, sb.box.y1);
                    // The same thing said of several notes of a bar is said once, of them all.
                    const size_t firstHere = result.issues.size();
                    for (const auto& pr : sb.problems)
                    {
                        const auto same = std::find_if (result.issues.begin() + static_cast<std::ptrdiff_t> (firstHere), result.issues.end(),
                                                        [&] (const Issue& i) { return i.level == pr.level && i.message == pr.text; });
                        if (same == result.issues.end()) result.issues.push_back ({ pr.level, sb.page, sb.box, globalBar, p, pr.text, pr.at });
                        else same->at.insert (same->at.end(), pr.at.begin(), pr.at.end());
                    }
                }
                ++globalBar;
            }

            // The clef each staff starts the system with.
            if (read.bars > 0)
                for (size_t k = 0; k < sys.staves.size(); ++k)
                {
                    auto& m = parts[static_cast<size_t> (partIndex[k])].measures[static_cast<size_t> (globalBar - read.bars)];
                    ClefChange c;
                    c.offset = Fraction (0);
                    c.staff = staffInPart[k] + 1;
                    c.clef = read.openingClef[k];
                    m.clefs.insert (m.clefs.begin(), c);
                }

            // Voltas, on every part's barlines.
            const int firstBar = globalBar - read.bars;
            auto setEnding = [&] (int bar, bool left, Barline::Ending type, const std::string& number, const std::string& text) {
                for (auto& part : parts)
                {
                    if (bar < 0 || static_cast<size_t> (bar) >= part.measures.size()) continue;
                    auto& m = part.measures[static_cast<size_t> (bar)];
                    auto& b = left ? m.left : m.right;
                    b.ending = type; b.endingNumber = number; b.endingText = text;
                    if (left) m.hasLeft = true;
                }
            };
            for (const auto& v : read.voltas)
            {
                std::string number = v.number, text = v.text;
                if (number.empty())
                {
                    // carries on the open bracket from the system before
                    if (openVolta.bar < 0 || v.first != 0) continue;
                    number = openVolta.number;
                    setEnding (openVolta.bar, false, Barline::Ending::None, {}, {});
                }
                else
                    setEnding (firstBar + v.first, true, Barline::Ending::Start, number, text);
                setEnding (firstBar + v.last, false, v.closed ? Barline::Ending::Stop : Barline::Ending::Discontinue, number, {});
                if (v.toEnd) { pendingVolta.bar = firstBar + v.last; pendingVolta.number = number; }
            }
            openVolta = pendingVolta;
            pendingVolta = {};
        }
    }

    // A part that starts later (or is hidden at first) still needs its
    // clef, key and time at its first bar.
    for (auto& part : parts)
    {
        if (part.measures.empty() || parts.empty()) continue;
        auto& first = part.measures.front();
        for (int st = 1; st <= part.staves; ++st)
        {
            bool has = false;
            for (const auto& c : first.clefs) has = has || (c.staff == st && c.offset == Fraction (0));
            if (has) continue;
            for (const auto& m : part.measures)
            {
                bool found = false;
                for (const auto& c : m.clefs)
                    if (c.staff == st) { ClefChange cc = c; cc.offset = Fraction (0); first.clefs.insert (first.clefs.begin(), cc); found = true; break; }
                if (found) break;
            }
        }
        if (! first.key)
            for (const auto& m : part.measures) if (m.key) { first.key = m.key; break; }
        if (! first.time)
        {
            // from whichever part shows it first
            for (size_t b = 0; b < part.measures.size() && ! first.time; ++b)
                for (const auto& other : parts)
                    if (b < other.measures.size() && other.measures[b].time) { first.time = other.measures[b].time; break; }
        }
    }

    // Instruments, from every label each part was printed with, and whether
    // this page writes the transposing ones transposed: told from the key
    // signatures (a clarinet in B-flat two sharps above the strings is
    // written transposed; at the strings' key, at concert pitch), never
    // assumed.
    {
        struct Found { const instruments::Instrument* inst = nullptr; bool keyStated = false; int t = 0; std::string key; };
        std::vector<Found> found (parts.size());
        for (size_t p = 0; p < parts.size(); ++p)
        {
            std::vector<std::string> labels;
            if (! parts[p].name.empty()) labels.push_back (parts[p].name);
            if (p < known.size())
            {
                if (! known[p].name.empty()) labels.push_back (known[p].name);
                for (const auto& a : known[p].aliases) labels.push_back (a);
            }
            for (const auto& l : labels)
            {
                const auto id = instruments::identify (l);
                if (id.instrument == nullptr) continue;
                if (found[p].inst == nullptr || (id.keyStated && ! found[p].keyStated))
                    found[p] = { id.instrument, id.keyStated, id.transposition, id.keyName };
            }
            if (found[p].inst != nullptr) parts[p].instrument = found[p].inst->id;
        }
        auto keyOf = [] (const Part& part) -> std::optional<int> {
            for (const auto& m : part.measures) if (m.key) return m.key;
            return std::nullopt;
        };
        // the concert key: what the parts that do not transpose are written in
        std::map<int, int> votes;
        for (size_t p = 0; p < parts.size(); ++p)
            if (found[p].inst != nullptr && found[p].t % 12 == 0)
                if (const auto k = keyOf (parts[p])) ++votes[*k];
        std::optional<int> concert;
        int most = 0;
        for (const auto& [k, n] : votes) if (n > most) { most = n; concert = k; }
        auto mod12 = [] (int x) { return ((x % 12) + 12) % 12; };
        for (size_t p = 0; p < parts.size(); ++p)
        {
            auto& part = parts[p];
            const auto* inst = found[p].inst;
            if (inst == nullptr) continue;
            // The octave (double bass, piccolo, tenor, guitar) is how the part is
            // written in its usual clef; a clef with an 8 on it has already
            // moved the notes, and another clef writes them where they sound.
            part.transpose = 0;
            if (inst->octave != 0)
                for (const auto& c : part.measures.empty() ? std::vector<ClefChange> {} : part.measures.front().clefs)
                    if (c.staff == 1 && c.offset == Fraction (0))
                    {
                        const char sign = c.clef.sign == ClefSign::G ? 'G' : c.clef.sign == ClefSign::F ? 'F' : c.clef.sign == ClefSign::C ? 'C' : '?';
                        if (sign == inst->clef && c.clef.octave == 0) part.transpose = inst->octave;
                        break;
                    }
            if (mod12 (found[p].t) == 0)
            {
                part.transpose += found[p].t;
                if (part.transpose != 0) part.instrumentNote = "written an octave from where it sounds, as it usually is";
                continue;
            }
            const std::string in = found[p].keyStated ? "in " + found[p].key : inst->transposedName + " (not printed: the usual key)";
            const auto written = keyOf (part);
            bool transposed = false, concertPitch = false;
            if (written && concert)
            {
                const int diff = *written - *concert;
                if (mod12 (diff - 7 * found[p].t) == 0) transposed = true;
                else if (diff == 0) concertPitch = true;
                else if (*written == 0 && found[p].keyStated && (inst->id == "hn" || inst->id == "tpt"))
                    transposed = true;   // horns and trumpets written without a key signature, by the old custom
            }
            if (transposed)
            {
                part.transpose += found[p].t;
                part.instrumentNote = in + ": written transposed (its key signature against the score's), so it is played at concert pitch";
            }
            else if (concertPitch)
                part.instrumentNote = in + ": written at concert pitch (the score's key signature)";
            else
            {
                part.instrumentNote = in + ": whether it is written transposed could not be told from the key signatures, so it is played as written";
                const auto& first = part.measures.empty() ? Measure {} : part.measures.front();
                result.issues.push_back ({ Issue::Info, first.places.empty() ? 0 : first.places.front().page,
                                           first.places.empty() ? Box {} : first.places.front().box, 0, static_cast<int> (p),
                                           (part.name.empty() ? inst->name : part.name) + ": whether this part is written transposed (" + in
                                           + ") could not be told from the key signatures; it is played as written." });
            }
        }
    }

    // A multi-bar rest stands for that many bars (the same in every part).
    if (! parts.empty())
    {
        const size_t bars = parts.front().measures.size();
        std::vector<int> count (bars, 1), newIndex (bars, 0);
        for (const auto& part : parts)
            for (size_t b = 0; b < part.measures.size() && b < bars; ++b) count[b] = std::max (count[b], part.measures[b].multiRest);
        int next = 0;
        for (size_t b = 0; b < bars; ++b) { newIndex[b] = next; next += count[b]; }
        for (auto& part : parts)
        {
            std::vector<Measure> expanded;
            for (size_t b = 0; b < part.measures.size(); ++b)
            {
                auto m = part.measures[b];
                const int n = b < bars ? count[b] : 1;
                const Barline right = m.right;
                if (n > 1) { m.right = Barline {}; m.multiRest = n; }
                expanded.push_back (m);
                for (int extra = 1; extra < n; ++extra)
                {
                    Measure rest;
                    rest.places = m.places;
                    rest.notShown = m.notShown;
                    for (const auto& e : m.events)
                        if (e.measureRest) rest.events.push_back (e);
                    if (extra + 1 == n) rest.right = right;
                    expanded.push_back (rest);
                }
            }
            part.measures.swap (expanded);
            for (size_t b = 0; b < part.measures.size(); ++b) part.measures[b].number = std::to_string (b + 1);
        }
        for (auto& is : result.issues)
            for (int* b : { &is.measureIndex, &is.lastMeasure })
                if (*b >= 0 && static_cast<size_t> (*b) < bars) *b = newIndex[static_cast<size_t> (*b)];
    }

    // A part whose staves are hidden while the time changes changes with the rest.
    for (auto& part : parts)
        for (size_t b = 0; b < part.measures.size(); ++b)
            if (part.measures[b].notShown && ! part.measures[b].time)
                for (const auto& other : parts)
                    if (b < other.measures.size() && ! other.measures[b].notShown && other.measures[b].time) { part.measures[b].time = other.measures[b].time; break; }

    // Ties across systems, timings and the bar check, once all bars are in.
    for (size_t p = 0; p < parts.size(); ++p)
    {
        auto& part = parts[p];
        int key = 0;
        TimeSignature time;
        bool timeSet = false;
        std::vector<Clef> clef (static_cast<size_t> (part.staves));
        std::vector<bool> clefSet (static_cast<size_t> (part.staves), false);
        for (size_t b = 0; b < part.measures.size(); ++b)
        {
            auto& m = part.measures[b];
            // Only changes are kept: a clef or key restated at a new system is not news.
            if (m.key)
            {
                if (b > 0 && *m.key == key) m.key.reset();
                else key = *m.key;
            }
            if (m.time)
            {
                if (timeSet && *m.time == time) m.time.reset();
                else { time = *m.time; timeSet = true; }
            }
            std::vector<ClefChange> kept;
            for (const auto& c : m.clefs)
            {
                const auto s = static_cast<size_t> (std::max (0, c.staff - 1));
                if (s >= clef.size()) continue;
                if (clefSet[s] && clef[s] == c.clef) continue;
                clef[s] = c.clef;
                clefSet[s] = true;
                kept.push_back (c);
            }
            m.clefs = kept;
        }
        if (! timeSet && ! part.measures.empty())
        {
            part.measures.front().time = TimeSignature {};
            result.issues.push_back ({ Issue::Warning, -1, {}, 0, static_cast<int> (p), "No time signature was found; 4/4 was assumed." });
        }
    }

    // A tie whose both ends are seen, drawn as ties are, stands. Any other
    // must land: a start needs a stop on the same pitch at the next
    // note of its staff, and a stop needs that start. Half a slur at a
    // system break looks like half a tie; this tells them apart.
    for (auto& part : parts)
        for (int staff = 1; staff <= part.staves; ++staff)
        {
            struct Ref { Note* note; Fraction at, end; size_t bar; int voice, stem; };
            std::vector<Ref> notes;
            Fraction barStart;
            for (size_t b = 0; b < part.measures.size(); ++b)
            {
                auto& m = part.measures[b];
                Fraction longest;
                for (auto& e : m.events)
                {
                    if (e.offset + e.duration > longest) longest = e.offset + e.duration;
                    if (e.staff != staff || e.grace || e.rest) continue;
                    for (auto& n : e.notes) notes.push_back ({ &n, barStart + e.offset, barStart + e.offset + e.duration, b, e.voice, e.stem });
                }
                barStart += longest;
            }
            auto dropped = [&] (const Ref& r, const char* which, bool sameNoteThere) {
                if (std::getenv ("ANS_DEBUG_TIES") != nullptr)
                    std::fprintf (stderr, "DROPPED %s part %s staff %d bar %zu line %d at %s to %s\n", which, part.name.c_str(), staff, r.bar + 1,
                                  r.note->line, r.at.str().c_str(), r.end.str().c_str());
                // With no such note to be tied to it was a slur - unless the bar
                // it would be in was misread.
                const size_t other = which[2] == 'a' ? r.bar + 1 : r.bar - 1;
                bool unsure = sameNoteThere;
                for (const auto& i : result.issues)
                    unsure = unsure || (i.level == Issue::Error && i.measureIndex == static_cast<int> (other) && i.part == static_cast<int> (&part - parts.data()));
                if (! unsure) return;
                const auto& places = part.measures[r.bar].places;
                const auto place = static_cast<size_t> (staff - 1) < places.size() ? places[static_cast<size_t> (staff - 1)] : PlaceOnPage {};
                result.issues.push_back ({ Issue::Warning, place.page, place.box, static_cast<int> (r.bar), static_cast<int> (&part - parts.data()),
                                           "A curve here could be a tie or the end of a slur over a line break; it was read as a slur. Check it.", { r.note->box } });
            };
            auto samePitch = [] (const Note& a, const Note& b) {
                return a.pitch.step == b.pitch.step && a.pitch.octave == b.pitch.octave && a.pitch.alter == b.pitch.alter;
            };
            // A head that two voices share is tied in the voice that lasts until
            // the note at the other end, not in both. Where both do, the curve's
            // side tells: above for the stem up, below for the stem down (0028).
            // A curve on either side is a tie for each.
            auto others = [&] (const Ref& r, const Ref& o, int sides) {
                return &o != &r && o.voice != r.voice && o.at == r.at && o.note->box.x0 == r.note->box.x0 && o.note->box.y0 == r.note->box.y0
                    && r.stem * o.stem == -1 && sides == (o.stem > 0 ? 1 : 2) && samePitch (*o.note, *r.note);
            };
            auto lands = [&] (const Ref& r) {
                return std::any_of (notes.begin(), notes.end(), [&] (const Ref& o) { return o.at == r.end && o.note->tieStop && samePitch (*o.note, *r.note); });
            };
            for (auto& r : notes)
                if (r.note->tieStart && r.note->tieStartSides != 3 && ! lands (r))
                    for (const auto& o : notes)
                        if (&o != &r && o.at == r.at && o.end != r.end && o.note->tieStart && samePitch (*o.note, *r.note) && lands (o)) { r.note->tieStart = false; break; }
            for (auto& r : notes)
                if (r.note->tieStart)
                    for (const auto& o : notes)
                        if (o.note->tieStart && others (r, o, r.note->tieStartSides)) { r.note->tieStart = false; break; }
            for (auto& r : notes)
                if (r.note->tieStop && r.note->tieStopSides != 3)
                    for (const auto& o : notes)
                        if (o.voice != r.voice && o.at == r.at && o.note->tieStop && samePitch (*o.note, *r.note))
                        {
                            auto from = [&] (int voice) {
                                return std::any_of (notes.begin(), notes.end(), [&] (const Ref& q) { return q.end == r.at && q.voice == voice && q.note->tieStart && samePitch (*q.note, *r.note); });
                            };
                            if (from (o.voice) && ! from (r.voice)) { r.note->tieStop = false; break; }
                        }
            for (auto& r : notes)
                if (r.note->tieStop)
                    for (const auto& o : notes)
                        if (o.note->tieStop && others (r, o, r.note->tieStopSides)) { r.note->tieStop = false; break; }
            // A curve cut by the end of a line, and one cut by the start of the next, on the same side of
            // the same note: together they say what neither says alone (0039).
            for (auto& r : notes)
                for (auto& o : notes)
                {
                    if (o.at != r.end || o.bar != r.bar + 1 || ! samePitch (*o.note, *r.note)) continue;
                    const int from = r.note->cutStart | (r.note->tieStart ? r.note->tieStartSides : 0);
                    const int to = o.note->cutStop | (o.note->tieStop ? o.note->tieStopSides : 0);
                    if ((from & to) == 0 || (r.note->tieStart && o.note->tieStop)) continue;
                    r.note->tieStart = o.note->tieStop = true;
                    // alone each half was kept as the end of a slur: it is not one
                    auto noSlur = [&] (size_t bar, int number) {
                        const auto name = ":" + std::to_string (number);
                        for (auto& e : part.measures[bar].events)
                            if (number > 0 && e.staff == staff)
                                e.articulations.erase (std::remove_if (e.articulations.begin(), e.articulations.end(), [&] (const std::string& x) {
                                    return x == "slur:start" + name || x == "slur:stop" + name; }), e.articulations.end());
                    };
                    if ((r.note->cutStart & from & to) != 0) noSlur (r.bar, r.note->cutStartSlur);
                    if ((o.note->cutStop & from & to) != 0) noSlur (o.bar, o.note->cutStopSlur);
                    r.note->tieStartSides |= from & to;
                    o.note->tieStopSides |= from & to;
                }
            for (auto& r : notes)
            {
                if (! r.note->tieStart || r.note->tieStartDrawn) continue;
                bool found = false, same = false;
                for (auto& o : notes)
                    if (o.at == r.end && samePitch (*o.note, *r.note)) { same = true; found = found || o.note->tieStop; }
                if (! found) { r.note->tieStart = false; dropped (r, "start", same); }
            }
            for (auto& r : notes)
            {
                if (! r.note->tieStop || r.note->tieStopDrawn) continue;
                bool found = false, same = false;
                for (auto& o : notes)
                    if (o.end == r.at && samePitch (*o.note, *r.note)) { same = true; found = found || o.note->tieStart; }
                if (! found) { r.note->tieStop = false; dropped (r, "stop", same); }
            }
        }

    // A tie read at one end only contradicts itself: say so there. A grace note
    // has no beat of its own, and a tie into another ending has its start elsewhere.
    for (auto& part : parts)
    {
        struct Ref { const Note* note; Fraction at, end; size_t bar; int staff; bool grace; };
        std::vector<Ref> notes;
        Fraction barStart;
        for (size_t b = 0; b < part.measures.size(); ++b)
        {
            Fraction longest;
            for (const auto& e : part.measures[b].events)
            {
                if (e.offset + e.duration > longest) longest = e.offset + e.duration;
                for (const auto& n : e.notes) notes.push_back ({ &n, barStart + e.offset, barStart + e.offset + e.duration, b, e.staff, e.grace });
            }
            barStart += longest;
        }
        auto sounds = [] (const Pitch& p) { static const int semitone[7] = { 0, 2, 4, 5, 7, 9, 11 }; return p.octave * 12 + semitone[p.step] + p.alter; };
        for (const auto& r : notes)
        {
            if (r.grace) continue;
            bool start = r.note->tieStart, stop = r.note->tieStop;
            // The other end is the nearest such note, straight away or after a gap
            // (notes held one by one into a chord).
            const Ref* next = nullptr;
            const Ref* before = nullptr;
            // A grace note at the same moment may be the other end (0032). In a group of them a
            // short slur looks the same, one time in three: there the mark stays.
            auto alone = [&] (const Ref& g) {
                return std::none_of (notes.begin(), notes.end(), [&] (const Ref& o) { return &o != &g && o.grace && o.at == g.at && o.staff == g.staff && std::abs (o.note->box.x0 - g.note->box.x0) > 0.5 * g.note->box.width(); });
            };
            for (const auto& o : notes)
            {
                if (! o.grace || ! (start || stop) || o.staff != r.staff || sounds (o.note->pitch) != sounds (r.note->pitch)) continue;
                if (stop && o.note->tieStart && o.at == r.at && alone (o)) stop = false;
                if (start && o.note->tieStop && o.at == r.end && alone (o)) start = false;
            }
            if (start || stop)
                for (const auto& o : notes)
                {
                    if (o.grace || &o == &r || sounds (o.note->pitch) != sounds (r.note->pitch)) continue;
                    if (start && o.at >= r.end && (next == nullptr || o.at < next->at || (o.at == next->at && o.note->tieStop))) next = &o;
                    if (stop && o.end <= r.at && (before == nullptr || o.end > before->end || (o.end == before->end && o.note->tieStart))) before = &o;
                }
            if (next != nullptr && next->note->tieStop && next->bar <= r.bar + 1) start = false;
            if (before != nullptr && before->note->tieStart && before->bar + 1 >= r.bar) stop = false;
            const Ref* partner = start && next != nullptr && next->at == r.end ? next : stop && before != nullptr && before->end == r.at ? before : nullptr;
            auto turns = [&] (size_t b) { return b >= part.measures.size() || part.measures[b].left.repeat || part.measures[b].left.ending != Barline::Ending::None || part.measures[b].right.repeat || part.measures[b].right.ending != Barline::Ending::None; };
            if (start && (turns (r.bar) || turns (r.bar + 1))) start = false;
            if (stop && (r.bar == 0 || turns (r.bar) || turns (r.bar - 1))) stop = false;
            if (! start && ! stop) continue;
            const Ref& at = partner != nullptr ? *partner : r;
            const auto& places = part.measures[at.bar].places;
            const auto place = static_cast<size_t> (at.staff - 1) < places.size() ? places[static_cast<size_t> (at.staff - 1)] : PlaceOnPage {};
            result.issues.push_back ({ Issue::Warning, place.page, place.box, static_cast<int> (at.bar), static_cast<int> (&part - parts.data()),
                                       "A tie was read at one end only, here or at the note it leads to or comes from. Check it.", { at.note->box } });
        }
    }

    joinHairpins (parts, result.issues);

    // In a bar cut short, as at a repeat, one staff can fill the time signature with groups of three
    // that have no number. The others, set against it, are then left with holes that no rest fills. If
    // as triplets the groups last exactly as long as what every other staff holds, they are triplets,
    // and the others follow on without the holes (0039).
    bool threes8 = false;      // in 6/8 and its like three eighths are a beat, and say nothing
    if (! parts.empty())
        for (size_t b = 0; b < parts.front().measures.size(); ++b)
        {
            for (const auto& part : parts)
                if (b < part.measures.size() && part.measures[b].time) { threes8 = part.measures[b].time->beatType >= 8 && part.measures[b].time->beats % 3 == 0; break; }
            if (threes8) continue;
            struct Line { std::vector<Event*> events; Fraction holds, end; bool tuplets = false; };
            std::map<std::pair<size_t, int>, std::map<int, Line>> staves;      // part and staff, then voice
            for (size_t p = 0; p < parts.size(); ++p)
                if (b < parts[p].measures.size())
                    for (auto& e : parts[p].measures[b].events)
                    {
                        if (e.measureRest) continue;
                        auto& line = staves[{ p, e.staff }][e.voice];
                        line.events.push_back (&e);
                        line.tuplets = line.tuplets || e.tuplet.active();
                        if (e.grace) continue;
                        line.holds += e.duration;
                        line.end = std::max (line.end, e.offset + e.duration);
                    }
            std::vector<Line*> full, holed, partial;
            for (auto& [at, voices] : staves)
                for (auto& [voice, line] : voices)
                {
                    std::stable_sort (line.events.begin(), line.events.end(), [] (const Event* a, const Event* c) { return a->offset < c->offset; });
                    (line.holds == line.end ? full : holed).push_back (&line);
                }
            if (full.empty() || holed.size() < 2) continue;
            const Fraction bar = full.front()->end;
            Fraction lasts;
            for (const auto* l : holed) lasts = std::max (lasts, l->holds);
            // a second voice need not fill the bar: its notes go with those of the others
            partial.assign (std::stable_partition (holed.begin(), holed.end(), [&] (const Line* l) { return l->holds == lasts; }), holed.end());
            holed.resize (holed.size() - partial.size());
            bool agree = lasts < bar && holed.size() >= 2;     // one hole alone can be a rest that was missed
            std::map<Fraction, Fraction> beats;
            for (const auto* l : holed)
            {
                agree = agree && l->end == bar && ! l->tuplets && l->events.front()->offset == Fraction();
                Fraction now;
                for (const auto* e : l->events)
                {
                    agree = agree && beats.emplace (e->offset, now).first->second == now;
                    if (! e->grace) now += e->duration;
                }
            }
            for (const auto* l : partial)
                for (const auto* e : l->events) agree = agree && beats.count (e->offset) > 0 && beats[e->offset] + e->duration <= lasts;
            std::vector<std::set<size_t>> threes;      // of each full line, its notes that are in a three
            for (const auto* l : full)
            {
                threes.emplace_back();
                // a line already as long as the others, or one of groups of three
                if (l->end == lasts) continue;
                const auto& events = l->events;
                Fraction saved;
                for (size_t i = 0; i < events.size();)
                {
                    size_t n = 1;
                    if (! events[i]->beams.empty() && events[i]->beams[0] == 1)
                        while (i + n < events.size() && ! events[i + n - 1]->beams.empty() && events[i + n - 1]->beams[0] != 3) ++n;
                    bool same = n == 3 || n == 6;
                    for (size_t k = i; k < i + n; ++k)
                        same = same && events[k]->type == events[i]->type && events[k]->dots == 0 && ! events[k]->grace && ! events[k]->rest;
                    if (same)
                        for (size_t k = i; k < i + n; ++k) { threes.back().insert (k); saved += events[k]->duration * Fraction (1, 3); }
                    i += n;
                }
                agree = agree && l->end == bar && ! l->tuplets && ! threes.back().empty() && bar - saved == lasts;
            }
            if (! agree) continue;
            std::map<std::pair<size_t, int>, std::map<Fraction, Fraction>> moved;      // where a dynamic or a word now stands
            auto close = [&] (Line& l, const std::set<size_t>& three)
            {
                Fraction now;
                size_t in = 0;
                for (size_t i = 0; i < l.events.size(); ++i)
                {
                    auto& e = *l.events[i];
                    e.offset = now;
                    if (three.count (i) > 0)
                    {
                        e.tuplet.actual = 3;
                        e.tuplet.normal = 2;
                        e.tuplet.shown = false;
                        e.tuplet.start = in % 3 == 0;
                        e.tuplet.stop = in % 3 == 2;
                        e.duration = e.duration * Fraction (2, 3);
                        ++in;
                    }
                    if (! e.grace) now += e.duration;
                }
            };
            std::map<const Event*, Fraction> before;
            for (auto& [at, voices] : staves) for (auto& [voice, line] : voices) for (const auto* e : line.events) before[e] = e->offset;
            for (size_t k = 0; k < full.size(); ++k) close (*full[k], threes[k]);
            for (size_t p = 0; p < parts.size(); ++p)      // said once for each part that has some
                for (auto& [at, voices] : staves)
                    if (at.first == p && std::any_of (voices.begin(), voices.end(), [] (const auto& v) { return std::any_of (v.second.events.begin(), v.second.events.end(), [] (const Event* e) { return e->tuplet.active(); }); }))
                    {
                        const auto& places = parts[p].measures[b].places;
                        const auto place = static_cast<size_t> (at.second - 1) < places.size() ? places[static_cast<size_t> (at.second - 1)] : PlaceOnPage {};
                        result.issues.push_back ({ Issue::Info, place.page, place.box, static_cast<int> (b), static_cast<int> (p),
                                                   "Triplets without a printed 3 were read as triplets: the bar only adds up with the other parts that way." });
                        break;
                    }
            for (auto* l : holed) close (*l, {});
            for (auto* l : partial) for (auto* e : l->events) e->offset = beats[e->offset];
            for (auto& [at, voices] : staves)
                for (auto& [voice, line] : voices)
                    for (const auto* e : line.events) moved[at].emplace (before[e], e->offset);
            for (size_t p = 0; p < parts.size(); ++p)
                if (b < parts[p].measures.size())
                    for (auto& d : parts[p].measures[b].directions)
                        if (const auto at = moved[{ p, d.staff }].find (d.offset); at != moved[{ p, d.staff }].end()) d.offset = at->second;
        }

    // The bar check, and the pickup.
    if (! parts.empty())
    {
        const size_t bars = parts.front().measures.size();
        std::vector<TimeSignature> timeOf (bars);
        {
            TimeSignature t;
            for (size_t b = 0; b < bars; ++b)
            {
                for (const auto& part : parts)
                    if (b < part.measures.size() && part.measures[b].time) { t = *part.measures[b].time; break; }
                timeOf[b] = t;
            }
        }
        // A part can count its bars by a time signature of its own, printed where the
        // others print theirs. One that prints none follows the others.
        std::vector<std::vector<TimeSignature>> ownTime (parts.size(), std::vector<TimeSignature> (bars));
        for (size_t p = 0; p < parts.size(); ++p)
        {
            TimeSignature t;
            for (size_t b = 0; b < bars; ++b)
            {
                if (b < parts[p].measures.size() && parts[p].measures[b].time) t = *parts[p].measures[b].time;
                else if (std::any_of (parts.begin(), parts.end(), [&] (const Part& o) { return b < o.measures.size() && o.measures[b].time; })) t = timeOf[b];
                ownTime[p][b] = t;
            }
        }
        bool pickup = false;
        for (size_t b = 0; b < bars; ++b)
        {
            const Fraction length = timeOf[b].length();
            Fraction most;
            bool any = false, mismatch = false;
            for (const auto& part : parts)
            {
                if (b >= part.measures.size()) continue;
                const auto& m = part.measures[b];
                std::map<std::pair<int, int>, Fraction> voiceEnd;
                for (const auto& e : m.events)
                {
                    if (e.grace) continue;
                    if (e.measureRest) { any = true; continue; }   // as long as its bar, whatever that is
                    auto& end = voiceEnd[{ e.staff, e.voice }];
                    if (e.offset + e.duration > end) end = e.offset + e.duration;
                }
                for (const auto& [k, end] : voiceEnd)
                {
                    any = true;
                    if (most != Fraction (0) && end != most && k.second == 1) mismatch = true;
                    if (end > most) most = end;
                }
            }
            if (! any) continue;
            const bool first = b == 0, last = b + 1 == bars;
            // The rests of parts and staves not shown in this system, and rests
            // that fill the bar, in a bar shorter than its time signature.
            auto restFor = [&] (Fraction lasts) {
                for (auto& part : parts)
                {
                    if (b >= part.measures.size()) continue;
                    auto& m = part.measures[b];
                    if (m.multiRest > 0) continue;
                    for (auto& e : m.events) if (e.measureRest) e.duration = lasts;
                    const bool empty = std::none_of (m.events.begin(), m.events.end(), [] (const Event& e) { return ! e.grace; });
                    if (empty && ! m.notShown) continue;
                    for (int st = 1; st <= part.staves; ++st)
                    {
                        if (! empty && (m.places.empty() || std::any_of (m.places.begin(), m.places.end(), [&] (const PlaceOnPage& at) { return at.staff == st; }))) continue;
                        Event e;
                        e.rest = true; e.measureRest = true; e.type = 0; e.duration = lasts; e.staff = st;
                        m.events.push_back (e);
                    }
                }
            };
            if (first && most < length && most > Fraction (0) && ! mismatch)
            {
                pickup = true;
                restFor (most);
                for (auto& part : parts)
                    if (! part.measures.empty()) { part.measures[0].implicit = true; part.measures[0].number = "0"; }
                continue;
            }
            // A bar split in two around a repeat (3 beats, then 1) is how it
            // was written, when every part agrees and the halves make a bar.
            auto lengthOf = [&] (size_t bar) {
                Fraction most;
                for (const auto& part : parts)
                {
                    if (bar >= part.measures.size()) continue;
                    for (const auto& e : part.measures[bar].events)
                        if (! e.grace && ! e.measureRest && e.voice == 1 && e.offset + e.duration > most) most = e.offset + e.duration;
                }
                return most > Fraction (0) ? most : timeOf[bar].length();
            };
            if (! mismatch && most < length && most > Fraction (0))
            {
                const Fraction before = b > 0 ? lengthOf (b - 1) : Fraction (0);
                const Fraction after = b + 1 < bars ? lengthOf (b + 1) : Fraction (0);
                // A bar is cut in two at a repeat, a double bar or an ending, or where a
                // line of music ends; two halves at an ordinary barline are two bars read short.
                auto cut = [&] (size_t bar) {     // between this bar and the next
                    for (const auto& part : parts)
                    {
                        if (bar + 1 >= part.measures.size()) continue;
                        const auto& a = part.measures[bar];
                        const auto& z = part.measures[bar + 1];
                        if (a.right.style != BarStyle::Regular || a.right.repeat || a.right.ending != Barline::Ending::None) return true;
                        if (z.hasLeft && (z.left.style != BarStyle::Regular || z.left.repeat || z.left.ending != Barline::Ending::None)) return true;
                        if (! a.places.empty() && ! z.places.empty() && (a.places.front().page != z.places.front().page || z.places.front().box.x0 < a.places.front().box.x0)) return true;
                    }
                    return false;
                };
                if ((b > 0 && before + most == length && timeOf[b - 1].length() == length && ! (b == 1 && pickup) && cut (b - 1))
                    || (cut (b) && after + most == length && b + 1 < bars && timeOf[b + 1].length() == length))
                {
                    restFor (most);
                    continue;
                }
            }
            // the last bar gives up what the pickup took
            if (last && pickup && ! mismatch && most > Fraction (0) && most < length) restFor (most);
            // A bar shorter than its time signature for no reason the page gives is marked where
            // it has notes; a staff that only rests there rests as long as they last (0034).
            else if (! mismatch && most > Fraction (0) && most < length)
            {
                // One staff alone may have been read short: then the others must say the same, or
                // not be shown at all. And not where the time signature is not every part's (0023).
                int sounding = 0;
                bool full = false, resting = false;
                for (size_t c = b + 1; c-- > 0;)
                {
                    const auto prints = [&] (const Part& part) { return c < part.measures.size() && part.measures[c].time; };
                    if (std::none_of (parts.begin(), parts.end(), prints)) continue;
                    full = ! std::all_of (parts.begin(), parts.end(), [&] (const Part& part) { return prints (part) || (c < part.measures.size() && part.measures[c].notShown); });
                    break;
                }
                for (size_t p = 0; p < parts.size(); ++p)
                    full = full || (b < parts[p].measures.size() && ownTime[p][b].length() == most
                                    && std::any_of (parts[p].measures[b].events.begin(), parts[p].measures[b].events.end(), [] (const Event& e) { return ! e.grace && ! e.measureRest; }));
                for (const auto& part : parts)
                {
                    if (b >= part.measures.size()) continue;
                    std::set<int> with;
                    for (const auto& e : part.measures[b].events)
                        if (! e.grace && ! e.measureRest) with.insert (e.staff);
                        else if (e.measureRest) resting = true;
                    sounding += static_cast<int> (with.size());
                }
                if (! full && (sounding > 1 || ! resting) && (most * Fraction (2)).d == 1) restFor (most);   // a bar of odd sixteenths is notes read wrong
            }
            for (size_t p = 0; p < parts.size(); ++p)
            {
                if (b >= parts[p].measures.size()) continue;
                auto& m = parts[p].measures[b];
                if (m.multiRest > 0 && ! (m.notShown && m.events.empty())) continue;
                const Fraction length = ownTime[p][b].length();
                std::map<std::pair<int, int>, Fraction> voiceEnd;
                bool hasEvents = false;
                for (const auto& e : m.events)
                {
                    if (e.grace) continue;
                    hasEvents = true;
                    auto& end = voiceEnd[{ e.staff, e.voice }];
                    if (e.offset + e.duration > end) end = e.offset + e.duration;
                }
                if (! hasEvents && m.notShown)
                {
                    // the part was not shown in this system: it rests
                    for (int st = 1; st <= parts[p].staves; ++st)
                    {
                        Event e;
                        e.rest = true; e.measureRest = true; e.type = 0; e.duration = length; e.staff = st;
                        m.events.push_back (e);
                    }
                    continue;
                }
                // a staff of it not printed here: a voice before it divides
                for (int st = 1; st <= parts[p].staves && ! m.places.empty(); ++st)
                {
                    if (std::any_of (m.places.begin(), m.places.end(), [&] (const PlaceOnPage& at) { return at.staff == st; })) continue;
                    Event e;
                    e.rest = true; e.measureRest = true; e.type = 0; e.duration = length; e.staff = st;
                    m.events.push_back (e);
                }
                if (! hasEvents)
                {
                    Event e;
                    e.rest = true; e.measureRest = true; e.hidden = true; e.type = 0; e.duration = length;
                    parts[p].measures[b].events.push_back (e);
                    result.issues.push_back ({ Issue::Warning, m.places.empty() ? -1 : m.places.front().page, m.places.empty() ? Box {} : m.places.front().box,
                                              static_cast<int> (b), static_cast<int> (p), "This bar has no notes or rests in it." });
                    continue;
                }
                for (const auto& [k, end] : voiceEnd)
                {
                    if (k.second != 1 || end == length) continue;
                    if (end < length && end == most && std::all_of (m.events.begin(), m.events.end(), [&] (const Event& e) { return e.staff != k.first || e.measureRest; })) continue;   // the staves with notes say it
                    if (last && pickup && end < length) continue;
                    const auto& place = static_cast<size_t> (k.first - 1) < m.places.size() ? m.places[static_cast<size_t> (k.first - 1)] : PlaceOnPage {};
                    if (place.settled && timeOf[b].length() == length) continue;   // a voice may end on the other staff
                    result.issues.push_back ({ Issue::Error, place.page, place.box, static_cast<int> (b), static_cast<int> (p),
                                              "The notes add up to " + end.str() + " quarter notes but the time signature ("
                                              + std::to_string (ownTime[p][b].beats) + "/" + std::to_string (ownTime[p][b].beatType) + ") needs " + length.str() + "." });
                }
            }
        }
        // renumber after a pickup
        if (pickup)
            for (auto& part : parts)
                for (size_t b = 1; b < part.measures.size(); ++b) part.measures[b].number = std::to_string (b);
        result.barsRead = static_cast<int> (bars);
    }

    // De-duplicate issues and count bars with problems.
    std::set<int> barsWithErrors;
    for (const auto& i : result.issues)
        if (i.level != Issue::Info && i.measureIndex >= 0)
            for (int b = i.measureIndex; b <= std::max (i.measureIndex, i.lastMeasure); ++b) barsWithErrors.insert (b);
    result.barsWithIssues = static_cast<int> (barsWithErrors.size());
    return result;
}

} // namespace ans
