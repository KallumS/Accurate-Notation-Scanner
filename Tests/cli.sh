#!/bin/sh
# The command-line converter's files and exit statuses.
#   sh Tests/cli.sh path/to/notation-scan path/to/fixtures
scan=$1 fixtures=$2 failed=0
work=$(mktemp -d) || exit 1
trap 'rm -rf "$work"' EXIT
wanted() { if [ "$2" != "$3" ]; then echo "FAIL $1: got $2, wanted $3"; failed=1; fi; }
there() { if [ ! -s "$work/$1" ]; then echo "FAIL $1 was not written"; failed=1; fi; }

clean=$fixtures/ly_bach_bwv187.7.pdf
cd "$work" || exit 1
mkdir -p in.folder
cp "$clean" score.pdf; cp "$clean" in.folder/score; cp "$clean" .hidden

"$scan" score.pdf -q;            wanted "a clean score" $? 0;           there score.musicxml
"$scan" in.folder/score -q;      wanted "a dot in the folder only" $? 0; there in.folder/score.musicxml
"$scan" .hidden -q;              wanted "a name that starts with a dot" $? 0; there .hidden.musicxml
"$scan" "$fixtures/damaged_lost_page.pdf" -o lost.musicxml -q; wanted "a lost page" $? 1; there lost.musicxml
"$scan" "$fixtures/scanned.pdf" -o scan.musicxml -q 2>/dev/null; wanted "a scan" $? 2

for option in -o --report --midi --chords; do
    "$scan" score.pdf -q $option nowhere/file 2>err; wanted "$option into a folder that is not there" $? 3
    grep -q "nowhere/file could not be written" err || { echo "FAIL $option did not say so"; failed=1; }
done

[ $failed = 0 ] && echo "command-line tests passed"
exit $failed
