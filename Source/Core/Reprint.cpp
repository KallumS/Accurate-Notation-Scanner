#include "Reprint.h"
#include "Midi.h"

#include <algorithm>
#include <cmath>
#include <map>
#include <tuple>

namespace ans
{

namespace
{
int diatonic (const Pitch& p) { return p.octave * 7 + p.step; }

// The diatonic number on the staff's bottom line.
int bottomLine (const Clef& c)
{
    int onItsLine = 32;                                   // G4
    if (c.sign == ClefSign::F) onItsLine = 24;            // F3
    else if (c.sign == ClefSign::C) onItsLine = 28;       // C4
    const int line = c.sign == ClefSign::Percussion || c.sign == ClefSign::Tab ? 2 : c.line;
    return onItsLine - (line - 1) * 2 + 7 * c.octave;
}

const char* clefName (const Clef& c)
{
    switch (c.sign)
    {
        case ClefSign::G: return c.octave == -1 ? "gClef8vb" : c.octave == 1 ? "gClef8va" : c.octave == -2 ? "gClef15mb" : c.octave == 2 ? "gClef15ma" : "gClef";
        case ClefSign::F: return c.octave == -1 ? "fClef8vb" : c.octave == 1 ? "fClef8va" : c.octave == -2 ? "fClef15mb" : c.octave == 2 ? "fClef15ma" : "fClef";
        case ClefSign::C: return "cClef";
        case ClefSign::Percussion: return "unpitchedPercussionClef1";
        case ClefSign::Tab: break;
    }
    return "6stringTabClef";
}

std::string headName (const Note& n, int type)
{
    const char* value = type <= 0 ? "Whole" : type == 1 ? "Half" : "Black";
    if (n.notehead == "x") return std::string ("noteheadX") + value;
    if (n.notehead == "diamond") return std::string ("noteheadDiamond") + value;
    if (n.notehead == "triangle") return std::string ("noteheadTriangleUp") + value;
    if (n.notehead == "slash") return type <= 0 ? "noteheadSlashWhiteWhole" : type == 1 ? "noteheadSlashWhiteHalf" : "noteheadSlashHorizontalEnds";
    return type < 0 ? "noteheadDoubleWhole" : std::string ("notehead") + value;
}

const char* accidentalName (int a)
{
    switch (a)
    {
        case -2: return "accidentalDoubleFlat";
        case -1: return "accidentalFlat";
        case 1: return "accidentalSharp";
        case 2: return "accidentalDoubleSharp";
        default: return "accidentalNatural";
    }
}

std::string restName (int type)
{
    static const char* names[] = { "restDoubleWhole", "restWhole", "restHalf", "restQuarter", "rest8th", "rest16th", "rest32nd", "rest64th", "rest128th", "rest256th" };
    return names[std::clamp (type + 1, 0, 9)];
}

const char* flagName (int type, bool up)
{
    static const char* ups[] = { "flag8thUp", "flag16thUp", "flag32ndUp", "flag64thUp", "flag128thUp" };
    static const char* downs[] = { "flag8thDown", "flag16thDown", "flag32ndDown", "flag64thDown", "flag128thDown" };
    const int i = std::clamp (type - 3, 0, 4);
    return up ? ups[i] : downs[i];
}

// What a mark over or under a note looks like; "" for one with no picture here.
std::string markName (const std::string& art, bool above)
{
    const auto kind = art.substr (art.find (':') + 1);
    auto sided = [above] (const char* s) { return std::string (s) + (above ? "Above" : "Below"); };
    if (art.rfind ("fermata", 0) == 0) return sided ("fermata");
    if (kind == "staccato") return sided ("articStaccato");
    if (kind == "staccatissimo") return sided ("articStaccatissimo");
    if (kind == "accent") return sided ("articAccent");
    if (kind == "soft-accent") return sided ("articSoftAccent");
    if (kind == "tenuto") return sided ("articTenuto");
    if (kind == "strong-accent") return sided ("articMarcato");
    if (kind == "stress") return sided ("articStress");
    if (kind == "detached-legato") return sided ("articTenutoStaccato");
    if (kind == "accent+staccato") return sided ("articAccentStaccato");
    if (kind == "accent+tenuto") return sided ("articTenutoAccent");
    if (kind == "strong-accent+staccato") return sided ("articMarcatoStaccato");
    if (kind == "trill-mark") return "ornamentTrill";
    if (kind == "turn") return "ornamentTurn";
    if (kind == "inverted-turn") return "ornamentTurnInverted";
    if (kind == "mordent") return "ornamentMordent";
    if (kind == "inverted-mordent") return "ornamentShortTrill";
    if (kind == "up-bow") return "stringsUpBow";
    if (kind == "down-bow") return "stringsDownBow";
    if (kind == "harmonic") return "stringsHarmonic";
    if (kind == "breath-mark") return "breathMarkComma";
    if (kind == "caesura") return "caesura";
    return {};
}

const char* dynamicName (char c)
{
    switch (c)
    {
        case 'p': return "dynamicPiano";
        case 'm': return "dynamicMezzo";
        case 'f': return "dynamicForte";
        case 'r': return "dynamicRinforzando";
        case 's': return "dynamicSforzando";
        case 'z': return "dynamicZ";
        case 'n': return "dynamicNiente";
        default: return "";
    }
}

// One staff of one bar: where it is, and heights on it.
struct Staff
{
    Box box;            // two spaces above the staff to two below (PlaceOnPage)
    double space = 5;
    explicit Staff (const Box& b) : box (b), space (b.height() / 8.0) {}
    double top() const { return box.y0 + 2 * space; }
    double bottom() const { return box.y1 - 2 * space; }
    double y (double line) const { return bottom() - line * space * 0.5; }   // half-spaces above the bottom line
};

// What runs on along one staff of one part.
struct Running
{
    Clef clef;
    int octaves = 0;            // under an 8va line: how much lower it is written
    double lastX = 1e9, lastY = -1;
    int lastPage = -1;
    struct { int type = 0; double x = 0, y = 0; bool cut = false, here = false; } hairpin;   // one still open: type as Direction's
    double lastRight = 0;       // where the last bar ended
    std::map<std::tuple<int, int>, std::tuple<double, double, int, double>> slurs;   // number, voice -> from
};

class Drawer
{
public:
    Drawer (const Score& s, int p) : score (s), page (p) {}

    Reprint draw()
    {
        // The bars are numbered over the first part.
        for (const auto& part : score.parts) { firstPart = &part == &score.parts.front(); drawPart (part); }
        return std::move (out);
    }

private:
    const Score& score;
    const int page;
    Reprint out;
    bool firstPart = true;

    void symbol (const std::string& name, double x, double y, double space) { if (! name.empty()) out.symbols.push_back ({ name, x, y, space }); }
    void line (double x0, double y0, double x1, double y1, double w, bool dashed = false) { out.lines.push_back ({ x0, y0, x1, y1, w, dashed }); }

    // Where a moment of the bar is: at its first note there, or between its neighbours.
    static double xAt (const Measure& m, const Staff& st, Fraction at)
    {
        double before = st.box.x0 + st.space, after = st.box.x1;
        Fraction beforeAt (-1), afterAt (1000000);
        for (const auto& e : m.events)
        {
            if (e.box.empty() || e.grace || e.measureRest) continue;
            if (e.offset <= at && e.offset > beforeAt) { beforeAt = e.offset; before = e.box.x0; }
            else if (e.offset == beforeAt) before = std::min (before, e.box.x0);
            else if (e.offset > at && e.offset < afterAt) { afterAt = e.offset; after = e.box.x0; }
            if (e.offset + e.duration > at && e.offset + e.duration < afterAt) { afterAt = e.offset + e.duration; if (! (e.offset > at)) after = st.box.x1; }
        }
        if (beforeAt == at || beforeAt < Fraction (0) || afterAt <= beforeAt) return before;
        return before + (after - before) * ((at - beforeAt) / (afterAt - beforeAt)).value();
    }

    double drawKey (int key, int old, const Clef& clef, const Staff& st, double x)
    {
        static const int sharps[7] = { 8, 5, 9, 6, 3, 7, 4 }, flats[7] = { 4, 7, 3, 6, 2, 5, 1 };   // on a treble staff
        int shift = ((bottomLine (Clef {}) - bottomLine (clef)) % 7 + 7) % 7;
        if (shift > 3) shift -= 7;
        const int shown = key != 0 ? key : old;
        for (int i = 0; i < std::min (7, std::abs (shown)); ++i, x += st.space)
            symbol (key == 0 ? "accidentalNatural" : key > 0 ? "accidentalSharp" : "accidentalFlat", x, st.y ((shown > 0 ? sharps[i] : flats[i]) + shift), st.space);
        return x + 0.6 * st.space;
    }

    void drawTime (const TimeSignature& t, const Staff& st, double x)
    {
        if (t.symbol != TimeSignature::Numbers) { symbol (t.symbol == TimeSignature::Common ? "timeSigCommon" : "timeSigCutCommon", x, st.y (4), st.space); return; }
        const auto top = std::to_string (t.beats), low = std::to_string (t.beatType);
        const double w = 1.75 * st.space, wide = std::max (top.size(), low.size()) * w;
        auto row = [&] (const std::string& digits, double line) {
            double dx = x + (wide - digits.size() * w) * 0.5;
            for (char c : digits) { symbol (std::string ("timeSig") + c, dx, st.y (line), st.space); dx += w; }
        };
        row (top, 6);
        row (low, 2);
    }

    void drawBarline (const Barline& b, const Staff& st, double yEnd, bool atLeft, double after = 0)
    {
        const double x = atLeft ? st.box.x0 + after : st.box.x1, thin = 0.16 * st.space, thick = 0.5 * st.space;
        const double in = atLeft ? 1 : -1;
        auto stroke = [&] (double off, double w, bool dashed = false) { line (x + in * off * st.space, st.top(), x + in * off * st.space, yEnd, w, dashed); };
        switch (b.style)
        {
            case BarStyle::LightLight: stroke (0.1, thin); stroke (0.6, thin); break;
            case BarStyle::LightHeavy:
            case BarStyle::HeavyLight: stroke (0.25, thick); stroke (0.9, thin); break;
            case BarStyle::Heavy: stroke (0.25, thick); break;
            case BarStyle::Dashed: stroke (0, thin, true); break;
            case BarStyle::Regular: stroke (0, thin); break;
        }
        if (b.repeat)
            for (int l : { 3, 5 }) symbol ("augmentationDot", x + in * 1.4 * st.space - 0.2 * st.space, st.y (l), st.space);
    }

    // Closed at its point; open there where a line break cut it.
    void drawHairpin (const Running& r, double x1, bool cutHere, double sp)
    {
        const auto& h = r.hairpin;
        if (! h.here || x1 <= h.x) return;
        const double wide = 0.6 * sp, half = 0.3 * sp;
        const double left = h.type > 0 ? (h.cut ? half : 0) : wide, right = h.type > 0 ? (cutHere ? 0.75 * wide : wide) : (cutHere ? half : 0);
        for (double side : { -1.0, 1.0 }) line (h.x, h.y + side * left, x1, h.y + side * right, 0.13 * sp);
    }

    // A curve from one note to another, or to the edge of its line of music.
    void tieOrSlur (double x0, double y0, double x1, double y1, bool above, double space, double height)
    {
        out.curves.push_back ({ x0, y0, x1, y1, (above ? -1 : 1) * std::min (height, 0.6 + 0.09 * std::abs (x1 - x0) / space) * space, 0.18 * space });
    }

    struct Placed { const Event* e = nullptr; const Note* n = nullptr; Fraction at, end; Staff st { Box {} }; double y = 0; int page = -1; bool above = true; };

    void drawPart (const Part& part)
    {
        std::map<int, Running> run;
        std::vector<Placed> tied;
        int key = 0;
        Fraction barStart;
        for (size_t b = 0; b < part.measures.size(); ++b)
        {
            const auto& m = part.measures[b];
            const int oldKey = key;
            if (m.key) key = *m.key;
            Fraction length;
            for (const auto& e : m.events) if (! e.grace) length = std::max (length, e.offset + e.duration, [] (Fraction a, Fraction c) { return a < c; });

            // A clef given while its staff is not printed holds when it is.
            for (const auto& c : m.clefs)
                if (std::none_of (m.places.begin(), m.places.end(), [&] (const PlaceOnPage& pl) { return pl.staff == c.staff; })) run[c.staff].clef = c.clef;

            double partBottom = -1;
            for (const auto& pl : m.places) if (pl.page == page) partBottom = std::max (partBottom, Staff (pl.box).bottom());
            for (size_t k = 0; k < m.places.size(); ++k)
            {
                const auto& pl = m.places[k];
                const Staff st (pl.box);
                auto& r = run[pl.staff];
                const bool opens = r.lastPage != pl.page || pl.box.x0 < r.lastX || std::abs (pl.box.y0 - r.lastY) > 0.5;   // a new line of music
                if (opens && r.hairpin.type != 0)   // over a line break: to the end of one line, on from the start of the next
                {
                    drawHairpin (r, r.lastRight, true, st.space);
                    r.hairpin = { r.hairpin.type, st.box.x0 + 5 * st.space, r.hairpin.y - r.lastY + pl.box.y0, true, pl.page == page };
                }
                r.lastRight = pl.box.x1;
                r.lastPage = pl.page; r.lastX = pl.box.x0; r.lastY = pl.box.y0;
                drawStaff (m, b, pl, st, r, opens, k == 0, k == 0 ? partBottom : st.bottom(), key, oldKey, barStart, tied);
            }
            barStart += length;
        }
        drawTies (tied);
    }

    void drawStaff (const Measure& m, size_t bar, const PlaceOnPage& pl, const Staff& st, Running& r, bool opens, bool firstStaff, double partBottom,
                    int key, int oldKey, Fraction barStart, std::vector<Placed>& tied)
    {
        const bool here = pl.page == page;
        const double sp = st.space;

        std::vector<const ClefChange*> clefs;
        for (const auto& c : m.clefs) if (c.staff == pl.staff) clefs.push_back (&c);
        std::stable_sort (clefs.begin(), clefs.end(), [] (auto* a, auto* c) { return a->offset < c->offset; });
        size_t nextClef = 0;
        if (opens && ! clefs.empty()) { r.clef = clefs.front()->clef; nextClef = 1; }

        if (here)
        {
            for (int l = 0; l <= 8; l += 2) line (st.box.x0, st.y (l), st.box.x1, st.y (l), 0.11 * sp);
            drawBarline (m.right, st, partBottom, false);
            const bool newKey = opens || (m.key && key != oldKey);
            auto timeWide = [&] (const TimeSignature& t) { return (1.75 * static_cast<double> (std::max (std::to_string (t.beats).size(), std::to_string (t.beatType).size())) + 0.5) * sp; };
            double first = st.box.x0 + 0.6 * sp;
            if (! opens && m.hasLeft && m.left.repeat)
            {
                // Signatures printed before the barline of the repeat (0036): there is no room for them after it.
                double wide = newKey ? (std::min (7, std::abs (key != 0 ? key : oldKey)) + 0.6) * sp : 0, head = st.box.x1;
                if (m.time && m.time->printed)
                {
                    if (m.time->alternating.empty()) wide += timeWide (*m.time);
                    for (const auto& t : m.time->alternating) wide += timeWide (t);
                }
                for (const auto& e : m.events) if (! e.box.empty() && ! e.measureRest) head = std::min (head, e.box.x0);
                if (wide > 0 && first + wide + 1.6 * sp > head) first = st.box.x0 - wide;
            }
            double x = first;
            if (opens)
            {
                line (st.box.x0, st.top(), st.box.x0, partBottom, 0.16 * sp);
                symbol (clefName (r.clef), x, st.y ((r.clef.sign == ClefSign::Percussion || r.clef.sign == ClefSign::Tab ? 2 : r.clef.line - 1) * 2), sp);
                x += 3.1 * sp;
                if (firstStaff && firstPart) out.words.push_back ({ std::to_string (bar + 1), st.box.x0, st.top() - 2.2 * sp, 1.7 * sp });
            }
            if (newKey) x = drawKey (key, opens ? 0 : oldKey, r.clef, st, x);
            if (m.time && m.time->printed)
            {
                const auto& several = m.time->alternating;
                for (const auto& t : several.empty() ? std::vector<TimeSignature> { *m.time } : several)
                {
                    drawTime (t, st, x);
                    x += timeWide (t);
                }
            }
            // A repeat begins after the signatures, as engravers print it.
            if (m.hasLeft && (m.left.repeat || m.left.style != BarStyle::Regular)) drawBarline (m.left, st, partBottom, true, x > first ? std::max (0.0, x - st.box.x0) : 0);
            if (m.multiRest > 0)
            {
                line (st.box.x0 + 2 * sp, st.y (4), st.box.x1 - 2 * sp, st.y (4), sp);
                for (double at : { st.box.x0 + 2 * sp, st.box.x1 - 2 * sp }) line (at, st.y (2), at, st.y (6), 0.2 * sp);
                const auto digits = std::to_string (m.multiRest);
                for (size_t i = 0; i < digits.size(); ++i)
                    symbol (std::string ("timeSig") + digits[i], st.box.cx() + (static_cast<double> (i) - digits.size() * 0.5) * 1.75 * sp, st.y (11), sp);
            }
        }

        // Octave lines: what they do to where the notes are written.
        struct Turn { Fraction at; int octaves; bool below; };
        std::vector<Turn> turns;
        for (const auto& d : m.directions)
            if (d.staff == pl.staff && d.octaveShift != 0) turns.push_back ({ d.offset, d.octaveStop ? 0 : d.octaveShift, d.below });
        std::stable_sort (turns.begin(), turns.end(), [] (const Turn& a, const Turn& c) { return a.at < c.at || (a.at == c.at && a.octaves == 0 && c.octaves != 0); });
        const int octavesBefore = r.octaves;
        auto octavesAt = [&] (Fraction at) { int o = octavesBefore; for (const auto& t : turns) if (t.at <= at) o = t.octaves; return o; };

        // Events in time order, so a clef change in the bar reaches the notes after it.
        std::vector<const Event*> events;
        for (const auto& e : m.events) if (e.staff == pl.staff) events.push_back (&e);
        std::stable_sort (events.begin(), events.end(), [] (auto* a, auto* c) { return a->offset < c->offset; });
        bool severalVoices = false;
        for (const auto* e : events) severalVoices = severalVoices || e->voice > 1;

        std::map<int, std::vector<std::pair<const Event*, double>>> byVoice;   // with its stem's note end
        for (const auto* e : events)
        {
            while (nextClef < clefs.size() && clefs[nextClef]->offset <= e->offset)
            {
                r.clef = clefs[nextClef++]->clef;
                if (here) symbol (clefName (r.clef), std::max (st.box.x0 + 0.3 * sp, e->box.x0 - 2.6 * sp), st.y ((r.clef.line - 1) * 2), 0.7 * sp);
            }
            if (e->hidden || e->box.empty()) continue;
            if (e->rest) { if (here) drawRest (*e, st, severalVoices); continue; }

            const int base = bottomLine (r.clef) + 7 * octavesAt (e->offset);
            double high = 1e9, low = -1e9, right = -1e9, left = 1e9;
            const double size = e->grace ? 0.62 * sp : sp;
            std::vector<int> stepsUsed;
            std::vector<std::pair<int, const Note*>> notes;
            for (const auto& n : e->notes) notes.push_back ({ diatonic (n.pitch) - base, &n });
            std::sort (notes.begin(), notes.end(), [] (auto& a, auto& c) { return a.first > c.first; });
            for (const auto& [l, n] : notes)
            {
                const double y = st.y (l);
                high = std::min (high, y); low = std::max (low, y);
                left = std::min (left, n->box.x0); right = std::max (right, n->box.x1);
            }
            int column = 0, lastAccidental = 1000;
            for (size_t i = 0; i < notes.size(); ++i)
            {
                const auto& [l, n] = notes[i];
                const double y = st.y (l);
                const bool above = e->stem == 0 ? (notes.size() > 1 ? i * 2 < notes.size() : ! severalVoices || e->voice == 1) : e->stem < 0;
                // Between two voices a tie is on its own voice's side (0028); a whole note alone has it where its stem would leave room.
                if (n->tieStart || n->tieStop)
                    tied.push_back ({ e, n, barStart + e->offset, barStart + e->offset + e->duration, st, y, pl.page, e->stem == 0 ? (notes.size() > 1 || severalVoices ? above : l >= 4) : notes.size() > 1 ? i * 2 < notes.size() : severalVoices ? e->stem > 0 : above });
                if (! here) continue;
                symbol (headName (*n, e->type), n->box.x0, y, size);
                for (int ledger = 10; ledger <= l; ledger += 2) line (n->box.x0 - 0.35 * sp, st.y (ledger), n->box.x1 + 0.35 * sp, st.y (ledger), 0.13 * sp);
                for (int ledger = -2; ledger >= l; ledger -= 2) line (n->box.x0 - 0.35 * sp, st.y (ledger), n->box.x1 + 0.35 * sp, st.y (ledger), 0.13 * sp);
                if (n->accidentalShown)
                {
                    column = lastAccidental - l < 6 ? column + 1 : 0;
                    lastAccidental = l;
                    const double x = left - (1.25 + 1.1 * column + (n->cautionary ? 0.5 : 0.0)) * size;
                    symbol (accidentalName (n->accidental), x, y, size);
                    if (n->cautionary) { symbol ("accidentalParensLeft", x - 0.6 * size, y, size); symbol ("accidentalParensRight", x + 1.05 * size, y, size); }
                }
                for (int d = 0; d < e->dots; ++d)
                {
                    const int space = l % 2 == 0 ? (severalVoices && e->voice > 1 ? l - 1 : l + 1) : l;
                    if (d == 0 && std::find (stepsUsed.begin(), stepsUsed.end(), space) != stepsUsed.end()) break;
                    if (d == 0) stepsUsed.push_back (space);
                    symbol ("augmentationDot", right + (0.35 + 0.7 * d) * sp, st.y (space), size);
                }
            }
            if (here && e->stem != 0)
            {
                line (e->stemX, e->stem > 0 ? low : high, e->stemX, e->stemEnd, 0.12 * sp);
                if (e->beams.empty() && e->type >= 3) symbol (flagName (e->type, e->stem > 0), e->stemX - 0.06 * sp, e->stemEnd, size);
                if (e->graceSlash)
                {
                    const double y = e->stemEnd + (e->stem > 0 ? 1.0 : -1.0) * sp;
                    line (e->stemX - 0.5 * sp, y + 0.4 * sp, e->stemX + 0.8 * sp, y - 0.4 * sp, 0.1 * sp);
                }
                if (e->tremolo > 0 && e->tremoloType == 1)
                    symbol ("tremolo" + std::to_string (std::min (5, e->tremolo)), e->stemX, ((e->stem > 0 ? high : low) + e->stemEnd) * 0.5, sp);
            }
            if (! e->grace) byVoice[e->voice].push_back ({ e, e->stem > 0 ? low : high });
            drawMarks (*e, st, r, high, low, (left + right) * 0.5, here, severalVoices);
        }
        while (nextClef < clefs.size())   // a clef after the last note, for the next bar
        {
            r.clef = clefs[nextClef++]->clef;
            if (here) symbol (clefName (r.clef), st.box.x1 - 2.6 * sp, st.y ((r.clef.line - 1) * 2), 0.7 * sp);
        }
        for (const auto& d : m.directions)
        {
            if (d.staff != pl.staff || d.hairpin == 0) continue;
            double x = xAt (m, st, d.offset);
            if (d.hairpinStop) { drawHairpin (r, x - 0.5 * sp, false, sp); r.hairpin.type = 0; continue; }
            for (const auto& other : m.directions)   // after a dynamic at the same moment, as printed
                if (other.staff == d.staff && other.offset == d.offset && other.below == d.below) x += 1.5 * sp * static_cast<double> (other.dynamics.size());
            r.hairpin = { d.hairpin, x, (d.below ? st.bottom() + 3.8 * sp : st.top() - 3.0 * sp), false, here };
        }

        if (here)
        {
            for (int voice = 1; voice <= 8; ++voice)
                for (bool grace : { false, true })
                {
                    std::vector<const Event*> beamed;
                    for (const auto& e : m.events)
                        if (e.staff == pl.staff && e.voice == voice && e.grace == grace && ! e.beams.empty() && e.stem != 0) beamed.push_back (&e);
                    std::stable_sort (beamed.begin(), beamed.end(), [] (auto* a, auto* c) { return a->x < c->x; });
                    drawBeams (beamed, st);
                }
            drawTuplets (m, pl.staff, st);
            for (const auto& d : m.directions)
            {
                if (d.staff != pl.staff) continue;
                double x = xAt (m, st, d.offset);
                const double y = d.below ? st.bottom() + 4.2 * sp : st.top() - 2.6 * sp;
                for (char c : d.dynamics) { symbol (dynamicName (c), x, y, sp); x += (c == 'm' ? 1.7 : c == 'f' ? 1.2 : 1.25) * sp; }
                if (! d.words.empty()) out.words.push_back ({ d.words, x, y, 2 * sp });
            }
            // the octave lines over or under this bar
            Fraction from;
            int now = octavesBefore;
            bool below = now < 0;
            auto stretch = [&] (Fraction a, Fraction z, bool starts, bool ends) {
                const double y = below ? st.bottom() + 3.2 * sp : st.top() - 3.2 * sp;
                double x0 = a == Fraction (0) && ! starts ? st.box.x0 : xAt (m, st, a);
                const double x1 = ends ? xAt (m, st, z) - (z < contentOf (m) ? 0.8 * sp : 1.0 * sp) : st.box.x1;
                if (starts)
                {
                    symbol (std::abs (now) == 1 ? "ottava" : std::abs (now) == 2 ? "quindicesima" : "ventiduesima", x0, y + 0.8 * sp, sp);
                    x0 += (std::abs (now) == 1 ? 1.8 : 3) * sp;
                }
                if (x1 > x0) line (x0, y, x1, y, 0.12 * sp, true);
                if (ends) line (std::max (x0, x1), y, std::max (x0, x1), y + (below ? -1 : 1) * sp, 0.12 * sp);
            };
            bool startsHere = false;
            for (const auto& t : turns)
            {
                if (now != 0) stretch (from, t.at, startsHere, true);
                now = t.octaves; from = t.at; below = now < 0; startsHere = now != 0;
            }
            if (now != 0) stretch (from, contentOf (m), startsHere, false);
        }
        if (! turns.empty()) r.octaves = turns.back().octaves;
    }

    static Fraction contentOf (const Measure& m)
    {
        Fraction most;
        for (const auto& e : m.events) if (! e.grace && e.offset + e.duration > most) most = e.offset + e.duration;
        return most;
    }

    void drawRest (const Event& e, const Staff& st, bool severalVoices)
    {
        const double sp = st.space;
        // As high as the print has it, to the nearest space, where voices share the staff.
        double lift = 0;
        if (severalVoices) lift = std::round ((e.box.cy() - st.y (e.type == 0 ? 5.5 : 4)) / sp) * sp;
        symbol (restName (e.type), e.box.x0, st.y (e.type == 0 ? 6 : 4) + lift, sp);
        for (int d = 0; d < e.dots; ++d) symbol ("augmentationDot", e.box.x1 + (0.35 + 0.7 * d) * sp, st.y (5) + lift, sp);
    }

    void drawMarks (const Event& e, const Staff& st, Running& r, double high, double low, double x, bool here, bool severalVoices)
    {
        const double sp = st.space;
        const bool above = severalVoices ? e.voice == 1 : e.stem < 0;
        double up = std::min (high, e.stem > 0 ? e.stemEnd : high) - 1.0 * sp, down = std::max (low, e.stem < 0 ? e.stemEnd : low) + 1.0 * sp;
        for (const auto& a : e.articulations)
        {
            if (a.rfind ("slur:", 0) == 0)
            {
                const bool start = a.compare (5, 5, "start") == 0;
                const int number = std::atoi (a.c_str() + a.rfind (':') + 1);
                const double y = above ? high - 1.0 * sp : low + 1.0 * sp;
                const auto where = std::make_tuple (number, 0);
                if (start) { r.slurs[where] = std::make_tuple (x, y, here ? page : -1, st.box.y0); continue; }
                const auto from = r.slurs.find (where);
                if (from == r.slurs.end()) { if (here) tieOrSlur (st.box.x0, y, x, y, above, sp, 3); continue; }
                const auto [x0, y0, onPage, row] = from->second;
                r.slurs.erase (from);
                if (here && onPage == page && std::abs (row - st.box.y0) < 0.5) tieOrSlur (x0, y0, x, y, above, sp, 3);
                else
                {
                    // over a line break: out to the edge of one line, in from the start of the next
                    if (onPage == page) tieOrSlur (x0, y0, x0 + 3 * sp, y0, above, sp, 3);
                    if (here) tieOrSlur (x - 3 * sp, y, x, y, above, sp, 3);
                }
                continue;
            }
            if (! here) continue;
            const bool over = a.rfind ("articulations", 0) == 0 ? above : a != "fermata:inverted";
            const auto name = markName (a, over);
            double& y = over ? up : down;
            // on the note's side of the stem, close to it
            if (over && e.stem < 0) y = std::min (y, high - sp);
            if (! name.empty()) symbol (name, x - 0.5 * sp, y, sp);
            else out.words.push_back ({ a.substr (a.find (':') + 1), x, y, 1.6 * sp });
            y += (over ? -1.3 : 1.3) * sp;
        }
    }

    void drawBeams (const std::vector<const Event*>& beamed, const Staff& st)
    {
        const double sp = st.space;
        for (size_t i = 0; i < beamed.size(); ++i)
        {
            // one group: from a first beam's begin to its end
            size_t last = i;
            if (beamed[i]->beams.front() == 1)
                while (last + 1 < beamed.size() && beamed[last]->beams.front() != 3) ++last;
            const auto& a = *beamed[i];
            const auto& z = *beamed[last];
            const double slope = z.stemX - a.stemX > 1e-6 ? (z.stemEnd - a.stemEnd) / (z.stemX - a.stemX) : 0;
            const double in = a.stem > 0 ? 1 : -1;
            auto at = [&] (double x, size_t level) { return a.stemEnd + slope * (x - a.stemX) + in * (0.25 + 0.75 * static_cast<double> (level)) * sp; };
            auto beam = [&] (double x0, double x1, size_t level) { line (x0, at (x0, level), x1, at (x1, level), 0.5 * sp); };
            for (size_t level = 0; level < 6; ++level)
            {
                double from = 0;
                for (size_t k = i; k <= last; ++k)
                {
                    const auto& e = *beamed[k];
                    if (level >= e.beams.size()) continue;
                    if (e.beams[level] == 1) from = e.stemX;
                    else if (e.beams[level] == 3) beam (from, e.stemX, level);
                    else if (e.beams[level] == 4) beam (e.stemX, e.stemX + 1.1 * sp, level);
                    else if (e.beams[level] == 5) beam (e.stemX - 1.1 * sp, e.stemX, level);
                }
            }
            i = last;
        }
    }

    void drawTuplets (const Measure& m, int staff, const Staff& st)
    {
        const double sp = st.space;
        std::map<int, const Event*> open;
        std::vector<const Event*> events;
        for (const auto& e : m.events) if (e.staff == staff && ! e.grace && ! e.box.empty()) events.push_back (&e);
        std::stable_sort (events.begin(), events.end(), [] (auto* a, auto* c) { return a->offset < c->offset; });
        for (const auto* e : events)
        {
            if (! e->tuplet.active() || ! e->tuplet.shown) continue;
            if (e->tuplet.start) open[e->voice] = e;
            if (! e->tuplet.stop || open[e->voice] == nullptr) continue;
            const auto* a = open[e->voice];
            open[e->voice] = nullptr;
            const bool above = a->stem >= 0;
            double y = above ? 1e9 : -1e9;
            for (const auto* x : events)
                if (x->voice == e->voice && x->offset >= a->offset && x->offset <= e->offset)
                    for (double edge : { x->box.y0, x->box.y1, x->stem != 0 ? x->stemEnd : x->box.cy() })
                        y = above ? std::min (y, edge) : std::max (y, edge);
            const auto digits = std::to_string (a->tuplet.actual);
            const double mid = (a->box.x0 + e->box.x1) * 0.5;
            y += above ? -0.6 * sp : 1.9 * sp;
            for (size_t i = 0; i < digits.size(); ++i)
                symbol (std::string ("tuplet") + digits[i], mid + (static_cast<double> (i) - digits.size() * 0.5) * 1.1 * sp, y, sp);
            if (a->tuplet.bracket)
            {
                const double by = y - 0.6 * sp, gap = (0.4 + 0.6 * digits.size()) * sp, hook = above ? 0.8 * sp : -0.8 * sp;
                line (a->box.x0, by, mid - gap, by, 0.12 * sp);
                line (mid + gap, by, e->box.x1, by, 0.12 * sp);
                line (a->box.x0, by, a->box.x0, by + hook, 0.12 * sp);
                line (e->box.x1, by, e->box.x1, by + hook, 0.12 * sp);
            }
        }
    }

    void drawTies (const std::vector<Placed>& tied)
    {
        std::vector<bool> met (tied.size(), false);
        auto half = [&] (const Placed& p, bool out_) {
            if (p.page != page) return;
            const double sp = p.st.space, y = p.y + (p.above ? -0.6 : 0.6) * sp;
            const double x0 = out_ ? p.n->box.x1 : p.n->box.x0 - 2.5 * sp, x1 = out_ ? p.n->box.x1 + 2.5 * sp : p.n->box.x0;
            tieOrSlur (x0, y, x1, y, p.above, sp, 1.4);
        };
        for (const auto& a : tied)
        {
            if (! a.n->tieStart) continue;
            const Placed* z = nullptr;
            for (size_t i = 0; i < tied.size() && z == nullptr; ++i)
                if (! met[i] && tied[i].n->tieStop && tied[i].at == a.end && diatonic (tied[i].n->pitch) == diatonic (a.n->pitch) && tied[i].n->pitch.alter == a.n->pitch.alter)
                { z = &tied[i]; met[i] = true; }
            for (size_t i = 0; i < tied.size() && z == nullptr; ++i)   // or the same sound, spelled another way (0030)
                if (! met[i] && tied[i].n->tieStop && tied[i].at == a.end && midiPitch (tied[i].n->pitch) == midiPitch (a.n->pitch))
                { z = &tied[i]; met[i] = true; }
            if (z != nullptr && z->page == a.page && std::abs (z->st.box.y0 - a.st.box.y0) < 0.5)
            {
                if (a.page != page) continue;
                const double sp = a.st.space, off = (a.above ? -0.6 : 0.6) * sp;
                tieOrSlur (a.n->box.x1 - 0.2 * sp, a.y + off, z->n->box.x0 + 0.2 * sp, z->y + off, a.above, sp, 1.4);
                continue;
            }
            half (a, true);
            if (z != nullptr) half (*z, false);
        }
        for (size_t i = 0; i < tied.size(); ++i)
            if (tied[i].n->tieStop && ! met[i]) half (tied[i], false);
    }
};
} // namespace

Reprint reprint (const Score& score, int page) { return Drawer (score, page).draw(); }

} // namespace ans
