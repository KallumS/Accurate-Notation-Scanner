// notation-scan: the converter without the window.
//
//   notation-scan score.pdf                  writes score.musicxml beside it
//   notation-scan score.pdf -o out.musicxml  writes there
//   notation-scan score.pdf --report r.json  also writes the report
//   notation-scan score.pdf --midi s.mid     also writes a MIDI file
//   notation-scan score.pdf --stdout         prints the MusicXML
//   notation-scan score.pdf --chords c.txt   also writes the chords each bar
//                                            outlines ("-" prints them), one
//                                            line per bar: number, then
//                                            onset:name in quarter notes
//
// Exit status: 0 every bar passed the checks, 1 converted with things to look
// at, 2 not converted (a scan, no music, or not a PDF), 3 a file could not be
// written.

#include "Convert.h"
#include "Harmony.h"
#include "Midi.h"

#include <cstdio>
#include <cstring>
#include <fstream>
#include <string>

namespace
{
// False, having said so, when the file did not reach the disk whole.
bool writeFile (const std::string& path, const std::string& bytes)
{
    std::ofstream out (path, std::ios::binary);
    out.write (bytes.data(), static_cast<std::streamsize> (bytes.size()));
    out.close();
    if (out) return true;
    std::fprintf (stderr, "%s could not be written. Check that its folder exists and can be written to.\n", path.c_str());
    return false;
}
} // namespace

int main (int argc, char** argv)
{
    std::string input, output, report, midi, chords;
    bool toStdout = false, quiet = false;
    for (int i = 1; i < argc; ++i)
    {
        const std::string a = argv[i];
        if ((a == "-o" || a == "--output") && i + 1 < argc) output = argv[++i];
        else if (a == "--report" && i + 1 < argc) report = argv[++i];
        else if (a == "--midi" && i + 1 < argc) midi = argv[++i];
        else if (a == "--chords" && i + 1 < argc) chords = argv[++i];
        else if (a == "--stdout") toStdout = true;
        else if (a == "-q" || a == "--quiet") quiet = true;
        else if (a == "-h" || a == "--help")
        {
            std::printf ("usage: notation-scan score.pdf [-o out.musicxml] [--report report.json] [--midi out.mid] [--chords out.txt|-] [--stdout] [-q]\n");
            return 0;
        }
        else input = a;
    }
    if (input.empty())
    {
        std::fprintf (stderr, "usage: notation-scan score.pdf [-o out.musicxml] [--report report.json]\n");
        return 2;
    }
    if (output.empty() && ! toStdout)
    {
        output = input;
        const auto slash = output.find_last_of ('/');
        const auto dot = output.find_last_of ('.');
        const auto name = slash == std::string::npos ? 0 : slash + 1;
        if (dot != std::string::npos && dot > name) output.erase (dot);
        output += ".musicxml";
    }

    const auto c = ans::convertPdf (input);
    bool written = true;
    if (! report.empty()) written = writeFile (report, ans::reportJson (c)) && written;

    if (c.verdict == ans::Conversion::Rejected)
    {
        std::fprintf (stderr, "%s\n", c.summary().c_str());
        return written ? 2 : 3;
    }
    if (! midi.empty()) written = writeFile (midi, ans::toMidiFile (c.read.score, ans::perform (c.read.score))) && written;
    if (! chords.empty())
    {
        std::string text;
        int bar = -1;
        const auto& measures = c.read.score.parts.front().measures;
        for (const auto& ch : ans::outlineChords (c.read.score))
        {
            if (ch.bar != bar)
            {
                if (bar >= 0) text += "\n";
                bar = ch.bar;
                text += "bar " + std::to_string (bar + 1) + " (" + measures[static_cast<size_t> (bar)].number + "):";
            }
            text += " " + ch.offset.str() + ":" + ch.name;
        }
        if (bar >= 0) text += "\n";
        if (chords == "-") std::fwrite (text.data(), 1, text.size(), stdout);
        else written = writeFile (chords, text) && written;
    }
    if (toStdout) std::fwrite (c.musicXml.data(), 1, c.musicXml.size(), stdout);
    else written = writeFile (output, c.musicXml) && written;

    if (! quiet)
    {
        std::fprintf (stderr, "%s\n", c.summary().c_str());
        for (const auto& i : c.read.issues)
        {
            std::string where = "page " + std::to_string (i.page + 1);
            if (i.lastMeasure > i.measureIndex) where += ", bars " + std::to_string (i.measureIndex + 1) + "-" + std::to_string (i.lastMeasure + 1);
            else if (i.measureIndex >= 0) where += ", bar " + std::to_string (i.measureIndex + 1);
            if (i.part >= 0) where += ", part " + std::to_string (i.part + 1);
            std::fprintf (stderr, "  %s: %s: %s\n",
                          i.level == ans::Issue::Error ? "problem" : i.level == ans::Issue::Warning ? "check" : "note",
                          where.c_str(), i.message.c_str());
        }
    }
    if (! written) return 3;
    return c.verdict == ans::Conversion::Clean ? 0 : 1;
}
