"""Two small scores written by hand, for things the reader once got wrong."""
import sys
D=12
def note(p,dur,typ,voice=1,staff=1,stem=None,beam=None,dot=0,chord=False,tie="",tup=None,trem=0,extra="",rest=False):
    s="<note>"+("<chord/>" if chord else "")
    if rest: s+="<rest/>"
    else:
        st,al,oc=p[0],p.count("#")-p.count("b"),p[-1]; s+=f"<pitch><step>{st}</step>"+(f"<alter>{al}</alter>" if al else "")+f"<octave>{oc}</octave></pitch>"
    s+=f"<duration>{dur}</duration>"+"".join(f'<tie type="{t}"/>' for t in tie.split())+f"<voice>{voice}</voice><type>{typ}</type>"+"<dot/>"*dot
    if tup: s+=f"<time-modification><actual-notes>{tup[0]}</actual-notes><normal-notes>{tup[1]}</normal-notes></time-modification>"
    if stem: s+=f"<stem>{stem}</stem>"
    s+=f"<staff>{staff}</staff>"
    for k,b in enumerate((beam or "").split(),1): s+=f'<beam number="{k}">{ {"b":"begin","c":"continue","e":"end"}[b] }</beam>'
    n="".join(f'<tied type="{t}"/>' for t in tie.split())+(f"<ornaments><tremolo type=\"single\">{trem}</tremolo></ornaments>" if trem else "")
    if tup and len(tup)>2: n+=f'<tuplet type="{tup[2]}" bracket="no"/>'
    n+=extra
    return s+(f"<notations>{n}</notations>" if n else "")+"</note>"
R=lambda dur,typ,**k: note("",dur,typ,rest=True,**k)
back=lambda d:f"<backup><duration>{d}</duration></backup>"
def direction(x,staff=1,place="above"): return f'<direction placement="{place}"><direction-type>{x}</direction-type><staff>{staff}</staff></direction>'
def doc(title,parts):
    pl="".join(f'<score-part id="P{i}"><part-name>{n}</part-name></score-part>' for i,(n,_) in enumerate(parts,1))
    body="".join(f'<part id="P{i}">'+"".join(f'<measure number="{k}">{m}</measure>' for k,m in enumerate(ms,1))+"</part>" for i,(_,ms) in enumerate(parts,1))
    return f'<?xml version="1.0" encoding="UTF-8"?><score-partwise version="3.1"><work><work-title>{title}</work-title></work><part-list>{pl}</part-list>{body}</score-partwise>'
def attr(clefs,staves=1,beats=4,typ=4): return f"<attributes><divisions>{D}</divisions><key><fifths>0</fifths></key><time><beats>{beats}</beats><beat-type>{typ}</beat-type></time>"+(f"<staves>{staves}</staves>" if staves>1 else "")+"".join(f'<clef number="{i}"><sign>{c[0]}</sign><line>{c[1]}</line></clef>' for i,c in enumerate(clefs,1))+"</attributes>"
q=lambda ps,**k:"".join(note(p,12,"quarter",**k) for p in ps.split())
# --- piano
P=[]
slur=lambda t:f'<slur type="{t}" number="1"/>'
P.append(attr(["G2","F4"],2)+direction('<octave-shift type="down" size="8"/>')+q("C6 D6 E6 F6")+back(48)+q("C3 D3 E3 F3",voice=5,staff=2))
P.append(q("G6 A6")+direction('<octave-shift type="stop" size="8"/>')+q("G5 F5")+back(48)+direction('<octave-shift type="up" size="8"/>',2,"below")+q("C2 B1 A1 G1",voice=5,staff=2)+direction('<octave-shift type="stop" size="8"/>',2,"below"))
# voices a second apart: the lower one is moved aside
P.append(note("E5",36,"half",dot=1,stem="up")+note("G5",36,"half",dot=1,stem="up",chord=True)+q("A5",stem="up")+back(48)+note("D5",6,"eighth",voice=2,stem="down")+R(6,"eighth",voice=2)+q("B4 D5 C5",voice=2,stem="down")+back(48)+note("C3",48,"whole",voice=5,staff=2))
# a beam from the lower staff to the upper
P.append(note("G5",48,"whole")+back(48)+note("C3",6,"eighth",voice=5,staff=2,stem="up",beam="b")+note("G3",6,"eighth",voice=5,staff=2,stem="up",beam="c")+note("C4",6,"eighth",voice=5,staff=1,stem="down",beam="c")+note("E4",6,"eighth",voice=5,staff=1,stem="down",beam="e")+q("C3 G2",voice=5,staff=2))
# a tie with the other voice moving under it; a slur between equal notes
P.append(note("C5",48,"whole",tie="start",stem=None)+back(48)+q("E4 F4 G4 F4",voice=2,stem="down")+back(48)+note("C3",48,"whole",voice=5,staff=2))
P.append(note("C5",24,"half",tie="stop",stem="up")+note("B4",24,"half",stem="up")+back(48)+q("E4 F4 G4 F4",voice=2,stem="down")+back(48)+note("G3",24,"half",voice=5,staff=2,extra=slur("start"))+note("G3",24,"half",voice=5,staff=2,extra=slur("stop")))
# eighth and three sixteenths in one beam, the 3 over the three
def trip(a,b,c,d,**k): return note(a,6,"eighth",beam="b",**k)+note(b,2,"16th",beam="c b",tup=(3,2,"start"),**k)+note(c,2,"16th",beam="c c",tup=(3,2),**k)+note(d,2,"16th",beam="e e",tup=(3,2,"stop"),**k)
P.append(trip("F4","G4","A4","G4")+trip("F4","E4","D4","E4")+q("C4 G4")+back(48)+q("C3 E3 G3 C3",voice=5,staff=2))
P.append(note("C5",48,"whole")+back(48)+note("C3",48,"whole",voice=5,staff=2))
open(sys.argv[1]+"/piano.musicxml","w").write(doc("Piano things",[("Piano",P)]))
# --- quartet: long dashed lines, high notes, bar numbers 8 and 15, strokes
def quartet():
    out=[]
    for name,clef,base in (("Violin 1","G2",["C5","D5","E5","F5"]),("Violin 2","G2",["E4","F4","G4","A4"]),("Viola","C3",["C4","D4","E4","F4"]),("Violoncello","F4",["C3","D3","E3","F3"])):
        ms=[]
        for b in range(1,22):
            m=("<print new-system=\"yes\"/>" if b in(8,15) else "")+(attr([clef]) if b==1 else "")
            if b==8: m+=direction("<words>cresc.</words>",1,"below")+direction('<dashes type="start" number="1"/>',1,"below")
            if b==3 and name=="Violin 1":
                m+="".join(note(p,6,"eighth",stem="down",beam=x) for p,x in zip("C7 D7 C7 D7 C7 D7 C7 D7".split(),"bcccccce")); 
            elif b==5: m+="".join(note(p,6,"eighth",trem=1,beam=x) for p,x in zip([base[0],base[1]]*2,"bcce"))+"".join(note(base[k],12,"quarter",trem=2+k%2) for k in (2,3))
            else: m+=q(" ".join(base[(k+b)%4] for k in range(4)))
            if b==14: m+=direction('<dashes type="stop" number="1"/>',1,"below")
            ms.append(m)
        out.append((name,ms))
    return out
open(sys.argv[1]+"/quartet.musicxml","w").write(doc("Quartet things",quartet()))
