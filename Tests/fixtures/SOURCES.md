# Where the fixtures come from

Each `.pdf` was engraved from a freely licensed score; each `.notes` file is
what the engraver was given, bar by bar (`tools/expected.py truth.musicxml`).

| File | Engraver | Source | Licence |
|---|---|---|---|
| `ms_*` (except below) | MuseScore 3 | music21's corpus and random scores (`tools/randomscore.py`) | music21 corpus terms / made here |
| `ms_kinkel_op10no3` | MuseScore 3 | OpenScore Lieder: Johanna Kinkel, Op. 10 No. 3 | CC0 |
| `ms_franz_lotosblume` | MuseScore 3.6.2 | OpenScore Lieder: Robert Franz, Op. 1 No. 3 | CC0 |
| `ms_or_staff`, `ms_rolled`, `ms_loose_voice`, `ms_long_rest`, `ms_held_verses`, `ms_key_or_note`, `ms_small_staff`, `ms_voice_divides`, `ms_ties_voices`, `ms_hidden_time`, `ms_moved_curves`, `ms_rests`, `ms_two_times`, `ms_alternating`, `ms_dotted_or_plain`, `ms_dense_piano`, `ms_shared_ties`, `ms_cut_ties`, `ms_two_spellings`, `ms_small_notes`, `ms_chord_ties`, `ms_group_numbers`, `ms_octave_between`, `ms_whose_rests`, `ms_new_keys`, `ms_unsure_sign`, `ms_near_next_line`, `ms_far_ties`, `ms_flat_halves`, `ms_cut_short`, `ms_far_dots`, `ms_either_curve`, `ms_unsure_curves`, `ms_unsure_places`, `ms_small_unsure` and `ms_whose_line` (the last five have no `.notes`: the page cannot be told; used for their marks) | MuseScore 3.6.2 | made here (`tools/layoutscore.py`) | made here |
| `ly_bach_*`, `ly_monteverdi_*` | LilyPond | music21's corpus, through musicxml2ly | music21 corpus terms |
| `ly_carcassi_op60no24` | LilyPond | Mutopia Project: Carcassi, Op. 60 No. 24 (no `.notes`: its truth is MIDI; used for endings) | CC BY-SA 3.0, credited on the page |
| `ms_orchestra_transposed`, `ms_orchestra_concert` | MuseScore 3 | made here (`tools/transposingscore.py`): the same orchestra written transposed and at concert pitch | made here |
| `ms_piano_things`, `ms_quartet_things` | MuseScore 3.6.2 | made here (`tools/thingsscore.py`) | made here |
| `ms_hairpins` | MuseScore 3.6.2 | made here (`tools/hairpinscore.py`; no `.notes`: used for hairpins) | made here |
| `ly_hairpins` | LilyPond 2.24.4 | made here (`tools/ly_hairpins.ly`; no `.notes`) | made here |
| `scanned.pdf` | - | a picture of a page, to be refused | made here |
| `damaged_lost_page`, `damaged_cut_page`, `mixed_scanned_page` | LilyPond, then spoilt | `ly_bach_bwv187.7` with its second page's object removed; with that page's drawing cut off at 60% of its data; with a picture added as a third page | as `ly_bach_*` |
