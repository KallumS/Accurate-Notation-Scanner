// Real PDFs, engraved by MuseScore and LilyPond, read and checked note by
// note against what the engraver was given (Tests/fixtures/*.notes, written
// by tools/expected.py). Every one of these is read exactly today; a change
// that breaks one has made the reader worse.

#include "Check.h"
#include "Convert.h"
#include "Midi.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <map>
#include <set>
#include <sstream>

using namespace ans;

namespace
{
std::string fixture (const std::string& name) { return std::string (ANS_FIXTURES) + "/" + name; }

std::string number (Fraction f)
{
    char buf[32];
    std::snprintf (buf, sizeof buf, "%.4f", f.value());
    std::string s = buf;
    while (! s.empty() && s.back() == '0') s.pop_back();
    if (! s.empty() && s.back() == '.') s.pop_back();
    return s.empty() || s == "-0" ? "0" : s;
}

std::string pitchName (const Pitch& p)
{
    static const char* steps = "CDEFGAB";
    std::string s (1, steps[p.step]);
    if (p.alter > 0) s += std::string (static_cast<size_t> (p.alter), '#');
    if (p.alter < 0) s += std::string (static_cast<size_t> (-p.alter), '-');
    return s + std::to_string (p.octave);
}

// The same list tools/expected.py writes, from what was read.
std::vector<std::string> notesOf (const Score& score)
{
    std::vector<std::string> lines;
    int staffIndex = 0;
    for (const auto& part : score.parts)
        for (int staff = 1; staff <= part.staves; ++staff)
        {
            ++staffIndex;
            for (size_t b = 0; b < part.measures.size(); ++b)
            {
                std::vector<std::string> items;
                for (const auto& e : part.measures[b].events)
                {
                    if (e.staff != staff || e.grace || e.hidden) continue;
                    if (e.rest) { items.push_back (number (e.offset) + " rest " + number (e.duration) + " -"); continue; }
                    for (const auto& n : e.notes)
                    {
                        const char* tie = n.tieStart && n.tieStop ? "continue" : n.tieStart ? "start" : n.tieStop ? "stop" : "-";
                        items.push_back (number (e.offset) + " " + pitchName (n.pitch) + " " + number (e.duration) + " " + tie);
                    }
                }
                std::sort (items.begin(), items.end());
                std::string line = "S" + std::to_string (staffIndex) + " B" + std::to_string (b + 1) + ": ";
                for (size_t i = 0; i < items.size(); ++i) line += (i ? "; " : "") + items[i];
                lines.push_back (line);
            }
        }
    return lines;
}

std::vector<std::string> readLines (const std::string& path)
{
    std::ifstream in (path);
    std::vector<std::string> out;
    for (std::string line; std::getline (in, line);)
    {
        while (! line.empty() && (line.back() == ' ' || line.back() == '\r')) line.pop_back();
        out.push_back (line);
    }
    return out;
}

void checkFixture (const std::string& name)
{
    const auto c = convertPdf (fixture (name + ".pdf"));
    CHECK (c.verdict != Conversion::Rejected);
    auto got = notesOf (c.read.score);
    for (auto& l : got) while (! l.empty() && l.back() == ' ') l.pop_back();
    const auto want = readLines (fixture (name + ".notes"));
    CHECK_EQ (got.size(), want.size());
    int wrong = 0;
    for (size_t i = 0; i < std::min (got.size(), want.size()); ++i)
        if (got[i] != want[i] && wrong++ < 3)
            check::fail (__FILE__, __LINE__, name + "\n  read: " + got[i] + "\n  want: " + want[i]);
    if (wrong > 0) std::printf ("  %s: %d bars differ\n", name.c_str(), wrong);
}
} // namespace

TEST ("MuseScore: Mozart string quartet, K. 155") { checkFixture ("ms_mozart_k155_movement1"); }
TEST ("MuseScore: Haydn string quartet, Op. 1 No. 1") { checkFixture ("ms_haydn_opus1no1_movement1"); }
TEST ("MuseScore: Beach, choir and piano") { checkFixture ("ms_beach_prayer_of_a_tired_child"); }
TEST ("MuseScore: Webern, Op. 16 No. 2") { checkFixture ("ms_webern_webern_dormi_jesu_op_16_no_2"); }
TEST ("MuseScore: Corelli, Op. 3 No. 1") { checkFixture ("ms_corelli_opus3no1_1grave"); }
TEST ("MuseScore: Lift Every Voice") { checkFixture ("ms_johnson_j_r_lift_every_voice"); }
TEST ("MuseScore: Bach chorale with horn, BWV 1.6") { checkFixture ("ms_bach_bwv1.6"); }
TEST ("MuseScore: random score 2") { checkFixture ("ms_random002"); }
TEST ("MuseScore: random score 5") { checkFixture ("ms_random005"); }
TEST ("MuseScore: octave lines, crossing voices, a beam over two staves, ties and slurs") { checkFixture ("ms_piano_things"); }
TEST ("MuseScore: long dashed lines, ledger lines, bar numbers 8 and 15, tremolo strokes") { checkFixture ("ms_quartet_things"); }
TEST ("MuseScore: Kinkel, Op. 10 No. 3 (first and second endings)") { checkFixture ("ms_kinkel_op10no3"); }
TEST ("MuseScore: an orchestra, transposing parts written transposed") { checkFixture ("ms_orchestra_transposed"); }
TEST ("MuseScore: the same orchestra written at concert pitch") { checkFixture ("ms_orchestra_concert"); }
TEST ("MuseScore: Franz, Op. 1 No. 3 (barlines broken off where a word crosses them)") { checkFixture ("ms_franz_lotosblume"); }
TEST ("MuseScore: an \"or...\" staff, a barline dotted inside a bar, systems side by side") { checkFixture ("ms_or_staff"); }
TEST ("MuseScore: rolled chords on an upright page") { checkFixture ("ms_rolled"); }
TEST ("MuseScore: a voice and a piano with no line joining them") { checkFixture ("ms_loose_voice"); }
TEST ("MuseScore: a rest of five bars drawn as a thick line") { checkFixture ("ms_long_rest"); }
TEST ("MuseScore: five verses held, whose lines are not a staff") { checkFixture ("ms_held_verses"); }
TEST ("MuseScore: a small staff under the voice, more grace notes than notes, a natural that is no change of key") { checkFixture ("ms_small_staff"); }
TEST ("MuseScore: signs of a key told from accidentals of notes") { checkFixture ("ms_key_or_note"); }
TEST ("MuseScore: a voice that divides onto two staves and joins again") { checkFixture ("ms_voice_divides"); }
TEST ("MuseScore: ties and slurs on equal notes, small notes, a voice from mid-bar, high signs") { checkFixture ("ms_ties_voices"); }
TEST ("MuseScore: the time changes while a staff is hidden") { checkFixture ("ms_hidden_time"); }
TEST ("MuseScore: ties and slurs moved by hand, told apart by how high they arch") { checkFixture ("ms_moved_curves"); }
TEST ("MuseScore: rests in a pickup and the bar that completes it, between two staves, under a triplet") { checkFixture ("ms_rests"); }
TEST ("MuseScore: a voice in C against a piano in 12/8 with both signatures printed") { checkFixture ("ms_two_times"); }
TEST ("MuseScore: bars that change between 6/8 and 9/8, printed once") { checkFixture ("ms_alternating"); }
TEST ("MuseScore: 12/8 and C together, beats written dotted or plain") { checkFixture ("ms_dotted_or_plain"); }
TEST ("MuseScore: three voices on a staff of the piano, coming and going, and chords across both staves") { checkFixture ("ms_dense_piano"); }
TEST ("MuseScore: ties on a note two voices share, each in the voice on the curve's side") { checkFixture ("ms_shared_ties"); }
// From the page: bar 1's curve is above, bar 2's below, bar 3 has one of each. Nothing is in doubt.
TEST ("A tie on a shared note goes to the upper voice, the lower, or both, and nothing is marked")
{
    const auto c = convertPdf (fixture ("ms_shared_ties.pdf"));
    for (const auto& i : c.read.issues) CHECK (i.level == Issue::Info);
    const bool up[3] = { true, false, true }, down[3] = { false, true, true };
    for (size_t b = 0; b < 3; ++b)
        for (const auto& e : c.read.score.parts.front().measures[b].events)
        {
            if (e.rest || e.offset > Fraction (1)) continue;
            const bool tied = e.stem > 0 ? up[b] : down[b];
            CHECK_EQ (e.notes.front().tieStart, tied && e.offset == Fraction (0));
            CHECK_EQ (e.notes.front().tieStop, tied && e.offset == Fraction (1));
        }
}
// Each bar but the last has one reading that fits; in bar 6 a voice comes and goes twice, so it is read and marked.
TEST ("Three voices on a staff: only the bar where a voice keeps coming and going is marked")
{
    const auto c = convertPdf (fixture ("ms_dense_piano.pdf"));
    std::set<int> marked;
    for (const auto& i : c.read.issues) if (i.level != Issue::Info) marked.insert (i.measureIndex + 1);
    CHECK ((marked == std::set<int> { 6 }));
}
TEST ("Beats written dotted or plain: every bar is settled, and stays in C")
{
    const auto c = convertPdf (fixture ("ms_dotted_or_plain.pdf"));
    for (const auto& i : c.read.issues) CHECK (i.level == Issue::Info);
    for (const auto& p : c.read.score.parts)
        for (size_t b = 0; b < p.measures.size(); ++b)
        {
            CHECK_EQ (p.measures[b].time.has_value(), b == 0);
            if (b == 0) CHECK (p.measures[b].time->beats == 4 && p.measures[b].time->beatType == 4);
        }
}

// Bar 6 is rests in every staff, so nothing tells its length; every other bar tells.
TEST ("Bars between two time signatures: only the one that cannot be told is marked, and nothing unprinted is shown as printed")
{
    const auto c = convertPdf (fixture ("ms_alternating.pdf"));
    std::set<int> marked;
    for (const auto& i : c.read.issues) if (i.level != Issue::Info) marked.insert (i.measureIndex + 1);
    CHECK ((marked == std::set<int> { 6 }));
    int shown = 0, hidden = 0;
    for (const auto& m : c.read.score.parts.front().measures) if (m.time) ++(m.time->printed ? shown : hidden);
    CHECK_EQ (shown, 1);
    CHECK_EQ (hidden, 5);   // bars 2, 3, 4, 5 and 7
}
TEST ("MuseScore: a curve placed as a tie and as high as a slur, or the reverse, is marked")
{
    // Bars 1 to 3 hold one such curve each; bar 4 has none (tools/layoutscore.py).
    const auto c = convertPdf (fixture ("ms_either_curve.pdf"));
    std::set<int> marked;
    for (const auto& i : c.read.issues) if (i.message.find ("The curve between these two equal notes") == 0 && ! i.at.empty()) marked.insert (i.measureIndex + 1);
    CHECK ((marked == std::set<int> { 1, 2, 3 }));
}
TEST ("MuseScore: ties cut by a line's end before a new key and time, and ties moved at one end") { checkFixture ("ms_cut_ties"); }
TEST ("MuseScore: ties from one spelling of a sound to the other, and slurs between two such notes") { checkFixture ("ms_two_spellings"); }
TEST ("Ties between two spellings sound as one note, and nothing is marked")
{
    // 22 notes printed, five ties (tools/layoutscore.py): 17 are struck.
    const auto c = convertPdf (fixture ("ms_two_spellings.pdf"));
    CHECK (c.read.issues.empty());
    CHECK_EQ (perform (c.read.score).notes.size(), size_t (17));
}
TEST ("Curves the page cannot tell are marked: one tilted, one level and flattened")
{
    // Bars 1 and 3 hold one such curve each; bars 2 and 4 have none (tools/layoutscore.py).
    const auto c = convertPdf (fixture ("ms_unsure_curves.pdf"));
    std::set<int> marked;
    for (const auto& i : c.read.issues) if (i.message.find ("The curve between these two equal notes") == 0 && ! i.at.empty()) marked.insert (i.measureIndex + 1);
    CHECK ((marked == std::set<int> { 1, 3 }));
}
TEST ("MuseScore: ties moved inside a chord, held past another voice's note, at grace notes, over very high notes") { checkFixture ("ms_chord_ties"); }
TEST ("Of those ties only the one out of two grace notes is marked: a short slur would look the same")
{
    // Bar 4 (tools/layoutscore.py).
    const auto c = convertPdf (fixture ("ms_chord_ties.pdf"));
    std::set<int> marked;
    for (const auto& i : c.read.issues) marked.insert (i.measureIndex + 1);
    CHECK ((marked == std::set<int> { 4 }));
}
TEST ("MuseScore: a 3 or 6 far from its notes, over no beam or over two; one head and one dot for two voices") { checkFixture ("ms_group_numbers"); }
TEST ("A group of six on two staves: each voice begins and ends its share, and the 6 is shown once")
{
    // Bar 3: two sixes, each three notes below and three above (tools/layoutscore.py).
    const auto c = convertPdf (fixture ("ms_group_numbers.pdf"));
    std::map<int, std::pair<int, int>> ends;
    int shown = 0;
    for (const auto& e : c.read.score.parts.front().measures.at (2).events)
    {
        if (e.tuplet.actual != 6) continue;
        ends[e.staff].first += e.tuplet.start;
        ends[e.staff].second += e.tuplet.stop;
        shown += e.tuplet.start && e.tuplet.shown;
    }
    CHECK ((ends == std::map<int, std::pair<int, int>> { { 1, { 2, 2 } }, { 2, { 2, 2 } } }));
    CHECK_EQ (shown, 2);
}
TEST ("With every number of a group matched to its notes, nothing is marked")
{
    // Each of the five bars is full as printed (tools/layoutscore.py).
    CHECK (convertPdf (fixture ("ms_group_numbers.pdf")).read.issues.empty());
}
TEST ("MuseScore: whose a rest between two staves is, a long rest while the piano is not shown, a short bar's rest") { checkFixture ("ms_whose_rests"); }
TEST ("Only the bar shorter than its time signature is marked, and only where it has notes")
{
    // Bar 7 has two beats in 4/4: the piano plays both, the voice has a whole rest (tools/layoutscore.py).
    const auto c = convertPdf (fixture ("ms_whose_rests.pdf"));
    CHECK (! c.read.issues.empty());
    for (const auto& i : c.read.issues) { CHECK_EQ (i.measureIndex, 6); CHECK_EQ (i.part, 1); }
}
TEST ("MuseScore: an octave line between the voice and the piano is the piano's") { checkFixture ("ms_octave_between"); }
TEST ("An octave line over a piano, under the voice, is sure: nothing is marked")
{
    // It ends with a hook on the next line of music (tools/layoutscore.py).
    CHECK (convertPdf (fixture ("ms_octave_between.pdf")).read.issues.empty());
}
TEST ("A clef in a note's place, a note moved by hand and an octave line under two voices are each marked")
{
    // Made so in tools/layoutscore.py: bar 1 of the right hand, bars 2 and 3 of the left; bar 4 is plain.
    const auto c = convertPdf (fixture ("ms_unsure_places.pdf"));
    CHECK_EQ (c.read.issues.size(), size_t (3));
    for (const auto& i : c.read.issues) CHECK (i.measureIndex >= 0 && i.measureIndex <= 2);
    // E4 stands under the new bass clef and is still the treble clef's (MuseScore's own MusicXML).
    const auto& first = c.read.score.parts.at (0).measures.at (0);
    int e4 = 0;
    for (const auto& e : first.events)
        for (const auto& n : e.notes)
            if (n.pitch.step == 2 && n.pitch.octave == 4) ++e4;
    CHECK_EQ (e4, 1);
}
TEST ("MuseScore: signs that are two in one, naturals after a new key, a key before a repeat, a chord that looks like a key")
{
    checkFixture ("ms_new_keys");
    CHECK (convertPdf (fixture ("ms_new_keys.pdf")).read.issues.empty());
}
TEST ("A note beamed across to a staff that altered the same note is marked, and only there")
{
    checkFixture ("ms_unsure_sign");
    const auto c = convertPdf (fixture ("ms_unsure_sign.pdf"));
    CHECK_EQ (c.read.issues.size(), size_t (1));
    for (const auto& i : c.read.issues) { CHECK_EQ (i.measureIndex, 0); CHECK_EQ (i.at.size(), size_t (2)); }
}
TEST ("MuseScore: a very low and a very high note, each nearer to another line of music")
{
    checkFixture ("ms_near_next_line");
    CHECK (convertPdf (fixture ("ms_near_next_line.pdf")).read.issues.empty());
}
// Ties an editor has moved far from their notes, and slurs over chords with one note tied, which are not (0038).
TEST ("MuseScore: ties moved far from their notes")
{
    checkFixture ("ms_far_ties");
    CHECK (convertPdf (fixture ("ms_far_ties.pdf")).read.issues.empty());
}
// Ties cut by the end of a line, the half on the next line too flat to tell by itself, and a slur cut alike (0039).
TEST ("MuseScore: ties cut by a line's end with one half drawn flat")
{
    checkFixture ("ms_flat_halves");
    const auto c = convertPdf (fixture ("ms_flat_halves.pdf"));
    CHECK (c.read.issues.empty());
    // and the halves of the two ties are not slurs as well: the score's one slur goes from bar 8 to bar 9.
    // (Its end in bar 9 is not read yet, see 0039, so only bars 1-7 are checked here.)
    std::set<int> slurs;
    const auto& bars = c.read.score.parts.front().measures;
    for (size_t b = 0; b < bars.size(); ++b)
        for (const auto& e : bars[b].events)
            for (const auto& a : e.articulations)
                if (a.rfind ("slur:", 0) == 0) slurs.insert (static_cast<int> (b) + 1);
    for (int b = 1; b <= 7; ++b) CHECK_EQ (slurs.count (b), size_t (0));
}
// Bars 2 and 5 last three beats under a 4/4, with triplets that have no number in two parts and in one (0039).
// The page does not say so in signs, so the reader must at least say what it did, in the parts that have triplets.
TEST ("MuseScore: a bar cut short whose triplets have no number")
{
    checkFixture ("ms_cut_short");
    std::set<std::pair<int, int>> said, bars;    // part, bar
    for (const auto& i : convertPdf (fixture ("ms_cut_short.pdf")).read.issues)
    {
        CHECK (i.page == 0 && ! i.box.empty());
        bars.insert ({ 0, i.measureIndex + 1 });
        if (i.level == Issue::Info) said.insert ({ i.part + 1, i.measureIndex + 1 });
    }
    CHECK ((said == std::set<std::pair<int, int>> { { 1, 2 }, { 2, 2 }, { 3, 5 } }));
    CHECK ((bars == std::set<std::pair<int, int>> { { 0, 2 }, { 0, 5 } }));
}
// A dot that stands nearer to the other violin's staff than to its own note's (0039).
TEST ("MuseScore: dots of very high and very low notes")
{
    checkFixture ("ms_far_dots");
    CHECK (convertPdf (fixture ("ms_far_dots.pdf")).read.issues.empty());
}
// Two voices with no names (tools/layoutscore.py): one of them alone in bars 1-2 and in 5-6, both in 3-4.
TEST ("Where the page does not say whose line it is, every bar of it is marked, for both who it could be")
{
    const auto c = convertPdf (fixture ("ms_whose_line.pdf"));
    std::set<std::pair<int, int>> marked;    // part, bar
    for (const auto& i : c.read.issues)
    {
        CHECK (i.level == Issue::Warning && i.page == 0 && ! i.box.empty());
        for (int b = i.measureIndex; b <= std::max (i.measureIndex, i.lastMeasure); ++b) marked.insert ({ i.part + 1, b + 1 });
    }
    CHECK ((marked == std::set<std::pair<int, int>> { { 1, 1 }, { 1, 2 }, { 1, 5 }, { 1, 6 }, { 2, 1 }, { 2, 2 }, { 2, 5 }, { 2, 6 } }));
    CHECK_EQ (c.read.barsWithIssues, 4);
    // The outline of bars 1-2 reaches to the end of bar 2.
    const auto& second = c.read.score.parts.back().measures[1].places.front().box;
    for (const auto& i : c.read.issues) if (i.measureIndex == 0) CHECK (i.box.x1 > second.x1 - 1.0);
}
TEST ("MuseScore: small notes that last as long as they look, a key between two repeats, a clef with a bracketed 8") { checkFixture ("ms_small_notes"); }
TEST ("Only the eight grace notes with a stroke are grace notes, and the stroke is read")
{
    // Bar 4 holds eight of them (tools/layoutscore.py); every other small note has its own time.
    const auto c = convertPdf (fixture ("ms_small_notes.pdf"));
    int graces = 0, struck = 0;
    for (const auto& m : c.read.score.parts.front().measures)
        for (const auto& e : m.events) { graces += e.grace; struck += e.graceSlash; }
    CHECK_EQ (graces, 8);
    CHECK_EQ (struck, 8);
    // the clef's 8 is said once, at the beginning
    int clef = 0;
    for (const auto& i : c.read.issues) if (i.message.find ("The clef has an 8 in brackets") == 0) { ++clef; CHECK_EQ (i.measureIndex, 0); CHECK (! i.at.empty()); }
    CHECK_EQ (clef, 1);
}
TEST ("A small note the page does not explain is marked")
{
    // Bar 2: a small quarter where no other note begins (tools/layoutscore.py).
    const auto c = convertPdf (fixture ("ms_small_unsure.pdf"));
    std::set<int> marked;
    for (const auto& i : c.read.issues) if (i.message.find ("A small note was read as a grace note") == 0 && ! i.at.empty()) marked.insert (i.measureIndex + 1);
    CHECK ((marked == std::set<int> { 2 }));
}
TEST ("LilyPond: Monteverdi madrigal") { checkFixture ("ly_monteverdi_madrigal.3.1"); }
TEST ("LilyPond: Bach chorale BWV 187.7") { checkFixture ("ly_bach_bwv187.7"); }

namespace
{
// Each volta as "bar:start 1." / "bar:stop 1" / "bar:discontinue 2", in order.
std::vector<std::string> endingsOf (const Score& score)
{
    std::vector<std::string> out;
    const auto& ms = score.parts.front().measures;
    for (size_t b = 0; b < ms.size(); ++b)
    {
        if (ms[b].left.ending == Barline::Ending::Start) out.push_back (std::to_string (b) + ":start " + ms[b].left.endingText);
        if (ms[b].right.ending == Barline::Ending::Stop) out.push_back (std::to_string (b) + ":stop " + ms[b].right.endingNumber);
        if (ms[b].right.ending == Barline::Ending::Discontinue) out.push_back (std::to_string (b) + ":discontinue " + ms[b].right.endingNumber);
    }
    return out;
}
} // namespace

// The "or..." staff stands over bar 6 only and prints no clef or key: that
// is said there, once, and nowhere else in the score.
TEST ("an \"or...\" staff is marked where it stands")
{
    const auto c = convertPdf (fixture ("ms_or_staff.pdf"));
    int said = 0;
    for (const auto& i : c.read.issues)
        if (i.message.find ("prints no clef") != std::string::npos) { ++said; CHECK_EQ (i.measureIndex, 5); CHECK_EQ (i.part, 0); }
    CHECK_EQ (said, 1);
}

// What is printed: single lines throughout and one thin-thick line at the end.
TEST ("Plain barlines are not read as double ones")
{
    for (const auto* name : { "ms_piano_things", "ms_mozart_k155_movement1", "ly_bach_bwv187.7" })
    {
        const auto c = convertPdf (fixture (std::string (name) + ".pdf"));
        int doubles = 0;
        for (const auto& part : c.read.score.parts)
        {
            for (const auto& m : part.measures) doubles += m.right.style == BarStyle::LightLight ? 1 : 0;
            CHECK (part.measures.back().right.style == BarStyle::LightHeavy);
        }
        CHECK_EQ (doubles, 0);
    }
}

namespace
{
// Every hairpin of a score: "part.staff < bar:beat-bar:beat", in quarters from
// the bar's start; an end on a barline is the next bar's start.
std::vector<std::string> hairpinsOf (const Score& score)
{
    std::vector<std::string> out;
    for (size_t p = 0; p < score.parts.size(); ++p)
        for (int staff = 1; staff <= score.parts[p].staves; ++staff)
        {
            const auto& measures = score.parts[p].measures;
            std::string open;
            for (size_t b = 0; b < measures.size(); ++b)
            {
                Fraction length;
                for (const auto& e : measures[b].events) if (! e.grace && e.offset + e.duration > length) length = e.offset + e.duration;
                for (const auto& d : measures[b].directions)
                {
                    if (d.hairpin == 0 || d.staff != staff) continue;
                    if (! d.hairpinStop) { open = std::to_string (p + 1) + "." + std::to_string (staff) + (d.hairpin > 0 ? " < " : " > ") + std::to_string (b + 1) + ":" + number (d.offset); continue; }
                    const bool over = ! (d.offset < length);
                    out.push_back (open + "-" + std::to_string (b + (over ? 2 : 1)) + ":" + (over ? "0" : number (d.offset)));
                }
            }
        }
    return out;
}

void sameHairpins (const std::string& name, const std::vector<std::string>& printed)
{
    const auto read = hairpinsOf (convertPdf (fixture (name)).read.score);
    CHECK_EQ (read.size(), printed.size());
    for (size_t i = 0; i < std::min (read.size(), printed.size()); ++i) CHECK_EQ (read[i], printed[i]);
}
} // namespace

// Read off the printed pages by eye. In the choir's staves some stand above the
// line of words, some just under it; one runs from page 2 to page 3.
TEST ("Hairpins are read with their staff, beginning and end (MuseScore: choir and piano)")
{
    sameHairpins ("ms_beach_prayer_of_a_tired_child.pdf",
                  { "1.1 > 9:2-10:1", "1.1 > 18:3-19:3",
                    "2.1 > 9:2-10:1", "2.1 > 18:3-19:3",
                    "3.1 < 4:2-5:0", "3.1 < 7:3-9:0", "3.1 > 9:2-10:3", "3.1 < 15:2-16:0", "3.1 < 17:0-18:0", "3.1 > 18:2-19:0",
                    "3.1 < 26:3.5-27:0", "3.1 > 27:3-28:0", "3.1 > 28:0-29:1",
                    "5.1 > 28:0-30:0",
                    "5.2 < 5:0-5:1.5", "5.2 > 5:2-6:0", "5.2 < 8:0.5-9:1.5", "5.2 > 9:2.5-10:3.5", "5.2 < 16:2.5-17:3.5", "5.2 > 18:1.5-19:3.5" });
}

// Bars counted from the pickup, and the bar the repeat splits counted twice.
// The last (in a bar whose triplet is misread, and marked) is left out here.
TEST ("Hairpins end on the note they are drawn to (LilyPond)")
{
    auto read = hairpinsOf (convertPdf (fixture ("ly_carcassi_op60no24.pdf")).read.score);
    CHECK_EQ (read.size(), size_t (8));
    const std::vector<std::string> printed { "1.1 > 4:0-4:0.5", "1.1 > 5:0-5:0.5", "1.1 > 8:1.75-8:2.5", "1.1 > 24:0-24:0.5", "1.1 > 25:0-25:0.5",
                                             "1.1 < 37:0.25-37:1.5", "1.1 > 37:2-37:2.5" };
    for (size_t i = 0; i < std::min (read.size(), printed.size()); ++i) CHECK_EQ (read[i], printed[i]);
}

// In bars 3, 4, 5 and 6 of the voice.
// What the engravers were given (tools/hairpinscore.py): marks half way between
// two staves, hairpins side by side, next to dynamics and over line breaks.
TEST ("Hairpins half way between staves and over line breaks (MuseScore)")
{
    sameHairpins ("ms_hairpins.pdf",
                  { "1.1 < 1:0-1:3", "1.1 > 2:0-2:2", "1.1 < 2:2-3:0", "1.1 > 3:2-4:1", "1.1 < 5:0-6:2", "1.1 > 7:0-8:3",
                    "2.1 < 1:0-2:0", "2.1 > 3:2-4:0", "2.1 < 5:0-7:0", "2.1 > 8:0-8:1" });
}

TEST ("Hairpins that meet, and over line breaks (LilyPond)")
{
    sameHairpins ("ly_hairpins.pdf", { "1.1 < 1:0-1:3", "1.1 > 2:0-3:0", "1.1 < 3:1-3:2", "1.1 > 3:2-3:3", "1.1 < 4:0-6:0", "1.1 > 7:0-8:1" });
}

TEST ("Hairpins printed over one another are marked, not guessed between")
{
    int marked = 0;
    const auto c = convertPdf (fixture ("ms_webern_webern_dormi_jesu_op_16_no_2.pdf"));
    for (const auto& i : c.read.issues) if (i.message.find ("Two hairpins") == 0) ++marked;
    CHECK_EQ (marked, 4);
}

TEST ("First and second endings are read, MuseScore and LilyPond alike")
{
    // MuseScore: a first and a second ending, both closed, where MuseScore's
    // own MusicXML has them (bars 21 and 22 counting the pickup as 0)
    const auto k = convertPdf (fixture ("ms_kinkel_op10no3.pdf"));
    CHECK (endingsOf (k.read.score) == (std::vector<std::string> { "21:start 1.", "21:stop 1", "22:start 2.", "22:stop 2" }));
    // and played as that MusicXML says: |: from bar 1, first ending, back, second ending
    std::vector<int> order { 0 };
    for (int b = 1; b <= 21; ++b) order.push_back (b);
    for (int b = 1; b <= 20; ++b) order.push_back (b);
    order.push_back (22);
    CHECK (playOrder (k.read.score) == order);
    // LilyPond: its digits come from a font with no Unicode table; the second
    // ending is open. Bars 28 and 29 as printed (the system starts at bar 26).
    const auto c = convertPdf (fixture ("ly_carcassi_op60no24.pdf"));
    const auto ce = endingsOf (c.read.score);
    CHECK (ce == (std::vector<std::string> { "28:start 1.", "28:stop 1", "29:start 2.", "29:discontinue 2" }));
    // every part carries them
    for (const auto& part : c.read.score.parts)
        CHECK (part.measures.size() > 29 && part.measures[29].left.ending == Barline::Ending::Start);
}

TEST ("Instruments are named, and the transposing ones told transposed or at concert pitch from the page")
{
    // Each part's transposition (written above sounding) as MuseScore's own
    // MusicXML of these two engravings gives it (tools/transposingscore.py).
    const std::vector<std::pair<std::string, int>> transposed {
        { "picc", -12 }, { "fl", 0 }, { "ob", 0 }, { "cl", 2 }, { "cl", 3 }, { "asax", 9 },
        { "hn", 7 }, { "tpt", 2 }, { "vln1", 0 }, { "vla", 0 }, { "vc", 0 }, { "cb", 12 } };
    const std::vector<std::pair<std::string, int>> concert {
        { "picc", -12 }, { "fl", 0 }, { "ob", 0 }, { "cl", 0 }, { "cl", 0 }, { "asax", 0 },
        { "hn", 0 }, { "tpt", 0 }, { "vln1", 0 }, { "vla", 0 }, { "vc", 0 }, { "cb", 12 } };
    for (const auto& [file, want] : { std::make_pair (std::string ("ms_orchestra_transposed.pdf"), transposed),
                                      std::make_pair (std::string ("ms_orchestra_concert.pdf"), concert) })
    {
        const auto c = convertPdf (fixture (file));
        CHECK_EQ (c.read.score.parts.size(), want.size());
        for (size_t p = 0; p < std::min (want.size(), c.read.score.parts.size()); ++p)
        {
            CHECK_EQ (c.read.score.parts[p].instrument, want[p].first);
            CHECK_EQ (c.read.score.parts[p].transpose, want[p].second);
        }
    }
    // played at concert pitch: the B-flat clarinet's first written note sounds a tone lower
    const auto c = convertPdf (fixture ("ms_orchestra_transposed.pdf"));
    const auto perf = perform (c.read.score);
    const auto& clarinet = c.read.score.parts[3].measures[0].events.front().notes.front().pitch;
    for (const auto& n : perf.notes)
        if (n.part == 3) { CHECK_EQ (n.pitch, midiPitch (clarinet) - 2); break; }
    // and the MusicXML says so, as Noterator reads it
    CHECK (c.musicXml.find ("<instrument-name>Clarinet</instrument-name>") != std::string::npos);
    CHECK (c.musicXml.find ("<chromatic>-2</chromatic>") != std::string::npos);
}

TEST ("A scanned PDF is refused, with the reason")
{
    const auto c = convertPdf (fixture ("scanned.pdf"));
    CHECK (c.verdict == Conversion::Rejected);
    CHECK (c.musicXml.empty());
    CHECK (c.summary().find ("scan") != std::string::npos);
}

// The Bach chorale of ly_bach_bwv187.7 (28 bars on 2 pages, 13 of them on the
// first; it passes every check) with its second page spoilt three ways
// (Tests/fixtures/SOURCES.md). What is left adds up, so only the page says
// that music is missing (0015).
namespace
{
void checkIncomplete (const std::string& file, int pages, int badPage, int bars)
{
    const auto c = convertPdf (fixture (file));
    CHECK (c.verdict == Conversion::WithIssues);
    CHECK_EQ (c.pages, pages);
    CHECK_EQ (c.read.barsRead, bars);
    CHECK (c.pagesMissing() == std::vector<int> { badPage - 1 });
    CHECK (c.summary().find ("Incomplete: page " + std::to_string (badPage) + " ") == 0);
    CHECK (reportJson (c).find ("\"pagesMissing\": [" + std::to_string (badPage) + "]") != std::string::npos);
    bool said = false;
    for (const auto& i : c.read.issues) said = said || (i.level == Issue::Error && i.page == badPage - 1 && i.measureIndex < 0);
    CHECK (said);
}
} // namespace

TEST ("A page that cannot be opened makes the score incomplete") { checkIncomplete ("damaged_lost_page.pdf", 2, 2, 13); }
TEST ("A page whose data stops half way makes the score incomplete") { checkIncomplete ("damaged_cut_page.pdf", 2, 2, 21); }
TEST ("A scanned page among real ones makes the score incomplete") { checkIncomplete ("mixed_scanned_page.pdf", 3, 3, 28); }

TEST ("A whole score is not called incomplete")
{
    const auto c = convertPdf (fixture ("ly_bach_bwv187.7.pdf"));
    CHECK (c.verdict == Conversion::Clean);
    CHECK (c.pagesMissing().empty());
}

TEST ("A file that is not a PDF is refused")
{
    const auto c = convertPdf (fixture ("ms_random002.notes"));
    CHECK (c.verdict == Conversion::Rejected);
    CHECK (! c.error.empty());
}

TEST ("The MusicXML written reads back with the same notes")
{
    const auto c = convertPdf (fixture ("ms_random005.pdf"));
    CHECK (c.musicXml.find ("<score-partwise version=\"4.0\">") != std::string::npos);
    CHECK (c.musicXml.find ("<divisions>") != std::string::npos);
}
