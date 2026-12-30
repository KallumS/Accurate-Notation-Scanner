"""The hairpin fixture, written by hand: python3 tools/hairpinscore.py > ms_hairpins.musicxml
Two violins close together (marks half way between them) and a piano; one
hairpin over a line break; dynamics before and after."""
D = 2
def n(p, d, t): return f"<note><pitch><step>{p[0]}</step><octave>{p[1]}</octave></pitch><duration>{d}</duration><voice>1</voice><type>{t}</type></note>"
def dr(x): return f'<direction placement="below"><direction-type>{x}</direction-type></direction>'
W = lambda t: dr(f'<wedge type="{t}" number="1"/>')
dyn = lambda t: dr(f"<dynamics><{t}/></dynamics>")
c, d, s = W("crescendo"), W("diminuendo"), W("stop")
q = lambda *ps: [n(p, D, "quarter") for p in ps]
a, b, e, f = q("C5", "D5", "E5", "F5")
g, h, i, j = q("E4", "F4", "G4", "A4")
v1 = [dyn("p") + c + a + b + e + s + dyn("f") + f,      # 1: p < f, beats 0 to 3
      d + a + b + s + c + e + f + s,                    # 2: > 0 to 2, < 2 to the bar's end
      a + b + d + e + f,                                # 3: > from 2 ...
      a + s + b + e + f,                                # 4: ... to bar 4 beat 1
      c + a + b + e + f,                                # 5: < over the line break ...
      '<print new-system="yes"/>' + a + b + s + dyn("ff") + e + f,   # 6: ... to beat 2
      d + a + b + e + f,                                # 7: > over the next line break ...
      '<print new-system="yes"/>' + a + b + e + s + dyn("pp") + f]   # 8: ... to beat 3
v2 = [c + g + h + i + j + s, g + h + i + j, dyn("mf") + g + h + d + i + j + s, g + h + i + j, c + g + h + i + j, '<print new-system="yes"/>' + g + h + i + j + s, g + h + i + j,
      '<print new-system="yes"/>' + d + g + s + h + i + j]
attr = f"<attributes><divisions>{D}</divisions><key><fifths>0</fifths></key><time><beats>4</beats><beat-type>4</beat-type></time><clef><sign>G</sign><line>2</line></clef></attributes>"
print('<?xml version="1.0" encoding="UTF-8"?><score-partwise version="3.1"><work><work-title>Hairpins</work-title></work><part-list>'
      '<score-part id="P1"><part-name>Violin 1</part-name></score-part><score-part id="P2"><part-name>Violin 2</part-name></score-part></part-list>'
      + "".join(f'<part id="P{k}">' + "".join(f'<measure number="{m}">{attr if m == 1 else ""}{x}</measure>' for m, x in enumerate(ms, 1)) + "</part>" for k, ms in enumerate((v1, v2), 1))
      + "</score-partwise>")
