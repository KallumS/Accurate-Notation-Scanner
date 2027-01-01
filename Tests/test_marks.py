"""The benchmark's own arithmetic, on cases worked out by hand.

    python3 Tests/test_marks.py
"""
import os, sys, unittest
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "tools"))
from marks import coverage, report_lines


def bar(staff, n, same, read=0):
    return {"staff": staff, "truth": n, "read": n if read == 0 else read, "same": same}


def mark(part, n, level="warning"):
    return {"part": part, "bar": n, "level": level}


def counts(bars, issues, staves=(1, 1), **report):
    c = coverage({"bar_list": bars}, dict(report, staves=list(staves), issues=issues))
    return c["wrong"], c["marked"], c["near"], c["silent"]


class Marks(unittest.TestCase):
    def test_the_bar_itself(self):
        self.assertEqual(counts([bar(1, 5, False)], [mark(1, 5)]), (1, 1, 0, 0))

    def test_a_mark_next_door_is_not_a_mark(self):
        self.assertEqual(counts([bar(1, 5, False)], [mark(1, 4)]), (1, 0, 1, 0))

    def test_a_mark_in_another_part_is_not_a_mark(self):
        self.assertEqual(counts([bar(1, 5, False)], [mark(2, 5)]), (1, 0, 1, 0))

    def test_a_mark_over_several_bars_is_on_each_of_them(self):
        bars = [bar(1, n, False) for n in (3, 4, 6, 7)]
        self.assertEqual(counts(bars, [dict(mark(1, 4), lastBar=6)]), (4, 2, 2, 0))

    def test_nothing_near(self):
        self.assertEqual(counts([bar(1, 5, False)], [mark(1, 9)]), (1, 0, 0, 1))

    def test_a_note_for_information_is_not_a_mark(self):
        self.assertEqual(counts([bar(1, 5, False)], [mark(1, 5, "info")]), (1, 0, 0, 1))

    def test_a_page_mark_does_not_cover_bar_one(self):
        self.assertEqual(counts([bar(1, 1, False)], [mark(0, 0, "error")]), (1, 0, 0, 1))

    def test_both_staves_of_a_piano_are_one_part(self):
        # voice (staff 1), piano (staves 2 and 3), then a cello (staff 4, part 3)
        bars = [bar(3, 5, False), bar(4, 5, False)]
        self.assertEqual(counts(bars, [mark(2, 5)], staves=(1, 2, 1)), (2, 1, 1, 0))

    def test_marks_are_on_the_bars_as_read(self):
        # a bar lost early on: the truth's bar 6 is the reader's bar 5
        self.assertEqual(counts([bar(1, 6, False, read=5)], [mark(1, 5)]), (1, 1, 0, 0))

    def test_a_lost_bar_is_silent_unless_a_page_is_said_to_be_missing(self):
        lost = [bar(1, 6, False, read=None)]
        self.assertEqual(counts(lost, []), (1, 0, 0, 1))
        self.assertEqual(counts(lost, [], pagesMissing=[2]), (1, 1, 0, 0))

    def test_extra_notes_lower_the_precision(self):
        # the review's example: all 100 notes read, and 10 that were not printed
        row = {"matched": 100, "total": 100, "extra": 10, "exact": False, "verdict": "clean",
               "coverage": coverage({"bar_list": [bar(1, 1, False), bar(1, 2, True)]}, {"staves": [1], "issues": [mark(1, 2)]})}
        text = "\n".join(report_lines([row]))
        for name, value in (("recall", "100.00%"), ("precision", "90.91%"), ("F1", "95.24%"), ("silent error rate", "50.00%"),
                            ("false warnings", "100.00%"), ("clean and exact", "0.00%")):
            line = next(l for l in text.splitlines() if l.strip().startswith(name))
            self.assertIn(" " + value, line)


if __name__ == "__main__":
    unittest.main()
