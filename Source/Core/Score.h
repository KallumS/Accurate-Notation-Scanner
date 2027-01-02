/*
    Score - the music as written on the page, ready to be saved as MusicXML.

    It keeps what the engraver showed, not what it sounds like: the spelling
    of every note, which notes carry accidentals, ties, dots, tuplets,
    voices, clefs. Durations are exact fractions of a quarter note, so a
    triplet is exactly a third and nothing is rounded.
*/

#pragma once

#include "Ink.h"

#include <cstdlib>
#include <numeric>
#include <optional>
#include <string>
#include <vector>

namespace ans
{

struct Fraction
{
    long long n = 0, d = 1;

    Fraction() = default;
    Fraction (long long num, long long den = 1) : n (num), d (den) { normalise(); }

    void normalise()
    {
        if (d < 0) { n = -n; d = -d; }
        const long long g = std::gcd (n < 0 ? -n : n, d);
        if (g > 1) { n /= g; d /= g; }
        if (n == 0) d = 1;
    }
    friend Fraction operator+ (Fraction a, Fraction b) { return { a.n * b.d + b.n * a.d, a.d * b.d }; }
    friend Fraction operator- (Fraction a, Fraction b) { return { a.n * b.d - b.n * a.d, a.d * b.d }; }
    friend Fraction operator* (Fraction a, Fraction b) { return { a.n * b.n, a.d * b.d }; }
    friend Fraction operator/ (Fraction a, Fraction b) { return { a.n * b.d, a.d * b.n }; }
    Fraction& operator+= (Fraction b) { return *this = *this + b; }
    Fraction& operator-= (Fraction b) { return *this = *this - b; }
    friend bool operator== (Fraction a, Fraction b) { return a.n == b.n && a.d == b.d; }
    friend bool operator!= (Fraction a, Fraction b) { return ! (a == b); }
    friend bool operator< (Fraction a, Fraction b) { return a.n * b.d < b.n * a.d; }
    friend bool operator> (Fraction a, Fraction b) { return b < a; }
    friend bool operator<= (Fraction a, Fraction b) { return ! (b < a); }
    friend bool operator>= (Fraction a, Fraction b) { return ! (a < b); }
    double value() const { return static_cast<double> (n) / static_cast<double> (d); }
    std::string str() const { return d == 1 ? std::to_string (n) : std::to_string (n) + "/" + std::to_string (d); }
};

enum class ClefSign { G, F, C, Percussion, Tab };

struct Clef
{
    ClefSign sign = ClefSign::G;
    int line = 2;          // staff line the clef sits on, 1 = bottom
    int octave = 0;        // -1: sounds an octave lower (treble 8vb), +1 higher
    friend bool operator== (const Clef& a, const Clef& b) { return a.sign == b.sign && a.line == b.line && a.octave == b.octave; }
    friend bool operator!= (const Clef& a, const Clef& b) { return ! (a == b); }
};

struct TimeSignature
{
    int beats = 4, beatType = 4;
    enum Symbol { Numbers, Common, Cut } symbol = Numbers;
    // Two printed side by side that the bars change between (6/8 9/8), as printed;
    // this one is the bar's own. Where it changes later the page prints nothing (0025).
    std::vector<TimeSignature> alternating {};
    bool printed = true;
    Fraction length() const { return Fraction (beats * 4, beatType); }
    // The two count the same beats (12/8 C): any beat may be written dotted or plain (0026).
    bool dottedOrPlain() const { return alternating.size() == 2 && sameBeats (alternating[0], alternating[1]); }
    static bool sameBeats (const TimeSignature& a, const TimeSignature& b)
    {
        auto count = [] (const TimeSignature& t) { return t.beatType >= 8 && t.beats % 3 == 0 ? t.beats / 3 : t.beats; };
        const auto x = a.length() < b.length() ? a.length() : b.length(), y = a.length() < b.length() ? b.length() : a.length();
        return count (a) == count (b) && y * Fraction (2) == x * Fraction (3);
    }
    friend bool operator== (const TimeSignature& a, const TimeSignature& b) { return a.beats == b.beats && a.beatType == b.beatType && a.symbol == b.symbol; }
};

struct Pitch
{
    int step = 0;      // 0 = C ... 6 = B
    int octave = 4;    // scientific: middle C is C4
    int alter = 0;     // -2..2 semitones
};

struct Note
{
    Pitch pitch;
    bool accidentalShown = false;
    int accidental = 0;            // what is shown: -2 double flat ... 0 natural ... 2 double sharp
    bool cautionary = false;       // in brackets
    bool tieStart = false, tieStop = false;
    bool tieStartDrawn = false, tieStopDrawn = false;   // both its ends are on the page, drawn as a tie
    int cutStart = 0, cutStop = 0;                      // a curve cut by the line's end that alone does not say it is a tie: its side, as below
    int cutStartSlur = 0, cutStopSlur = 0;              // the number of the slur it was kept as
    int tieStartSides = 0, tieStopSides = 0;            // where those curves are: 1 above the note, 2 below, 3 one of each
    std::string notehead;          // "", "x", "diamond", "triangle", "slash"
    int line = 0;                  // staff position, half-spaces above the bottom line (for checking)
    Box box;                       // the printed notehead
};

struct Tuplet
{
    int actual = 0, normal = 0;    // 3 in the time of 2: actual 3, normal 2
    bool start = false, stop = false;
    bool bracket = false;
    bool shown = true;             // its number is printed
    bool active() const { return actual > 0; }
};

struct Event
{
    bool rest = false;
    bool measureRest = false;      // a whole rest filling the bar
    bool hidden = false;           // not printed: a bar left empty on the page
    bool grace = false, graceSlash = false;
    int type = 2;                  // log2 of the note value: -1 breve, 0 whole, 1 half, 2 quarter, 3 eighth...
    int dots = 0;
    Tuplet tuplet;
    int tremolo = 0;               // tremolo strokes
    int tremoloType = 0;           // 1 on one note, 2 first of two notes, 3 second of two
    Fraction duration;             // in quarter notes; zero for a grace note
    Fraction offset;               // from the start of the bar
    int voice = 1;                 // within its staff, 1-based
    int staff = 1;                 // within its part, 1-based
    int stem = 0;                  // 1 up, -1 down, 0 none
    std::vector<int> beams;        // per beam level: 0 none, 1 begin, 2 continue, 3 end, 4 forward hook, 5 backward hook
    std::vector<Note> notes;       // empty for a rest
    std::vector<std::string> articulations; // MusicXML names: "staccato", "accent", "tenuto", "fermata"...
    double x = 0;                  // where it is on the page
    Box box;                       // its printed noteheads, or the printed rest; empty if nothing is printed
    double stemX = 0, stemEnd = 0; // the printed stem and its free end, when stem is not 0
};

struct Direction
{
    Fraction offset;
    int staff = 1;
    bool below = true;
    std::string dynamics;          // "p", "mf", "sfz"...
    std::string words;
    int octaveShift = 0;           // an 8va line: 1 sounds an octave higher, -1 lower, 2 is 15ma
    bool octaveStop = false;       // where that line ends (Pitch is always what sounds)
    int hairpin = 0;               // 1 a crescendo's, -1 a diminuendo's (0019)
    bool hairpinStop = false;      // where it ends
    bool hairpinCut = false;       // this end is drawn open, as where a line of music breaks it (used while reading)
};

struct ClefChange
{
    Fraction offset;
    int staff = 1;
    Clef clef;
};

enum class BarStyle { Regular, LightLight, LightHeavy, HeavyLight, Heavy, Dashed };

struct Barline
{
    BarStyle style = BarStyle::Regular;
    bool repeat = false;           // forward on a left barline, backward on a right one

    // A volta (first/second-time bracket): starts on a left barline, stops
    // (with a hook down) or is left open (discontinue) on a right one.
    enum class Ending { None, Start, Stop, Discontinue };
    Ending ending = Ending::None;
    std::string endingNumber;      // MusicXML's: "1", "2", "1, 2"
    std::string endingText;        // as printed: "1.", "1., 2."
};

// Where a bar is on the page, per staff: for showing what was read.
struct PlaceOnPage
{
    int page = 0;
    Box box;
    bool settled = false;          // the beats of this staff's bar are settled by the whole part (0017)
    int staff = 1;                 // within its part, 1-based
};

struct Measure
{
    std::string number;
    bool implicit = false;         // a pickup: not counted
    std::optional<int> key;        // fifths, when it changes (or is first given) here
    std::optional<TimeSignature> time;
    std::vector<ClefChange> clefs; // offset 0 entries are the bar's starting clefs
    std::vector<Event> events;     // staff by staff, voice by voice, in time order
    std::vector<Direction> directions;
    Barline left, right;
    bool hasLeft = false;
    int multiRest = 0;             // the first bar of a multi-bar rest: how many bars
    bool notShown = false;         // the part's staves were hidden in this system
    std::vector<PlaceOnPage> places;
};

struct Part
{
    std::string name, abbreviation;
    int staves = 1;
    std::string instrument;        // Noterator's id ("cl", "hn"), from the printed name; "" when it names none
    int transpose = 0;             // written minus sounding, in semitones, as this page writes it
    std::string instrumentNote;    // how that was told, in plain words
    std::vector<Measure> measures;
};

struct Score
{
    std::string title, composer;
    double quartersPerMinute = 0;   // from the first metronome mark or tempo word; 0 if none
    std::vector<Part> parts;
};

// Something the reader could not be sure of, or had to leave out. Every one
// is shown to the user, with where it is on the page.
struct Issue
{
    enum Level { Info, Warning, Error } level = Warning;
    int page = -1;
    Box box;
    int measureIndex = -1;         // 0-based bar in the score, or -1
    int part = -1;                 // 0-based, or -1
    std::string message;
    std::vector<Box> at = {};      // the very notes it is about (0018); empty when it is about the whole bar
    int lastMeasure = -1;          // for several bars in a row: the last of them (0037)
};

} // namespace ans
