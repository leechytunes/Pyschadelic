# Rebuilds ONLY presets 100..119 (the "Dark Acid" folder) inside Source/Presets.cpp. Other presets are left untouched.
# NOTE: presets 0-19 and 100-119 were voiced afterwards by Tools/voice_phoscyon_style.py - do not re-run this generator over them unless you re-run that too.
# usage: python3 Tools/gen_hard_techno.py [calib.json]      (calib.json = output of Tests/preset_calibrate)
import random, math, json, re, sys
rnd = random.Random(150150); U = rnd.uniform
NOTES = ["C","C#","D","D#","E","F","F#","G","G#","A","A#","B"]
FIELDS = ["wave","tune","sub","cutoff","res","envmod","decay","accent","slide","level","distModel","drive","distTone","distMix",
          "eqLow","eqMid","eqMidHz","eqHigh","chRate","chDepth","chMix","dlySync","dlyTime","dlyFb","dlyMix","revSize","revDamp","revMix",
          "limOn","limGain","limCeil","lfoShape","lfoTarget","lfoRate","lfoDepth","tempo"]
INTS = {"wave","distModel","dlySync","limOn","lfoShape","lfoTarget"}
NAMES = ["Warehouse 303","Peak Time Acid","Rave Squelch","Fast Lane 303","Hard Acid Roll",            # A  classic 303 line, fast
         "Open Gate","Resonant Stab","Square Squeal","Accent Rise","Hype Line",                       # B  squelchy stabs and leads
         "Rolling 303","Low Roller","Under Pressure","Midnight Roller","Tight Low End",               # C  rolling acid bass
         "Gritty 303","Pedal Push","Concrete Acid","Basement 303","Hard Edge Acid"]                   # D  303 with a little grit
CAT = "Dark Acid"

def tok(semi, o=0, acc=False, sld=False):
    return NOTES[semi % 12] + ("^" if o>0 else "v" if o<0 else "") + ("*" if acc else "") + ("~" if sld else "")
def pattern(g, root):
    t = []
    scale = [0,0,0,0,1,3,5,7,10] if g != 3 else [0,0,1,1,3,6,7,11]
    for i in range(16):
        dens = {0:.95, 1:.62, 2:.97, 3:.70}[g]
        if i % 4 == 0 and g in (0,2): dens = 1.0
        if rnd.random() > dens: t.append("-"); continue
        deg = 0 if rnd.random() < (.62 if g in (0,2) else .35) else rnd.choice(scale)
        o = 0
        if g == 2 and rnd.random() < .18: o = -1
        elif rnd.random() < (.30 if g == 1 else .12): o = 1
        off = i % 4 == 2                                    # the "and" of each beat, between the kicks
        acc = (rnd.random() < (.8 if off else .12)) and not (t and t[-1].endswith("*"))
        sld = (i > 0 and t[-1] != "-" and rnd.random() < {0:.20, 1:.30, 2:.10, 3:.20}[g])
        t.append(tok(root + deg, o, acc, sld))
    return " ".join(t)

def sound(g):
    # TB-303 recipe: saw or square, NO sub, 18-24 dB ladder, moderate resonance, filter envelope does the squelch,
    # short decay + strong accent on the off-beat notes, ~60 ms slide, only a touch of drive and almost no effects.
    if g == 0: return dict(wave=0, sub=0.0, cutoff=U(380,760), res=U(.66,.82), envmod=U(.55,.75), decay=U(.20,.38), accent=U(.72,.90), slide=U(.055,.07),
                           distModel=rnd.choice([2,6,0]), drive=U(.15,.32), distTone=U(.55,.75), tempo=U(148,158), dly=U(.04,.09), rev=U(.02,.06), dsync=rnd.choice([3,2]), eqLow=U(.5,1.5), lim=U(2,3.5))
    if g == 1: return dict(wave=rnd.choice([0,1]), sub=0.0, cutoff=U(700,1300), res=U(.74,.88), envmod=U(.62,.82), decay=U(.16,.32), accent=U(.80,.95), slide=U(.07,.12),
                           distModel=rnd.choice([7,6,2]), drive=U(.20,.38), distTone=U(.55,.72), tempo=U(148,156), dly=U(.10,.20), rev=U(.06,.14), dsync=rnd.choice([3,4]), eqLow=U(0,1), lim=U(2,3.5))
    if g == 2: return dict(wave=0, sub=U(.08,.28), cutoff=U(220,420), res=U(.50,.70), envmod=U(.40,.60), decay=U(.12,.24), accent=U(.70,.88), slide=U(.05,.065),
                           distModel=rnd.choice([0,1,6]), drive=U(.20,.35), distTone=U(.50,.70), tempo=U(148,156), dly=U(.03,.08), rev=U(.02,.05), dsync=rnd.choice([3,0]), eqLow=U(1,2.5), lim=U(2.5,4))
    return dict(wave=rnd.choice([0,0,1]), sub=0.0, cutoff=U(450,900), res=U(.70,.85), envmod=U(.55,.78), decay=U(.18,.34), accent=U(.80,.95), slide=U(.055,.075),
                distModel=rnd.choice([7,5,4,3]), drive=U(.35,.50), distTone=U(.45,.62), tempo=U(150,160), dly=U(.06,.14), rev=U(.04,.10), dsync=rnd.choice([2,3]), eqLow=U(.5,2), lim=U(2.5,4))

calib = json.load(open(sys.argv[1])) if len(sys.argv) > 1 else {}
src = open('Source/Presets.cpp').read()
others = {n for n, i in re.findall(r'\{ "([^"]+)", (\d+), \{', src) if not (100 <= int(i) <= 119)}
assert not (set(NAMES) & others), set(NAMES) & others

pats, lines, used = [], [], set(re.findall(r'/\*\s*\d+\*/ "([^"]+)"', src))
for i, name in enumerate(NAMES):
    g = i // 5; x = sound(g)
    root = rnd.choice([0,1,2,3,5,7,9]) if g != 2 else rnd.choice([0,1,2,3,5,7])
    for _ in range(400):
        p = pattern(g, root)
        if p not in used and sum(s != "-" for s in p.split()) >= 7 and "*" in p: break
    used.add(p); pats.append(p)
    d = dict(wave=x['wave'], tune=0.0, sub=round(x['sub'],2), cutoff=float(round(x['cutoff']/5)*5), res=round(x['res'],2), envmod=round(x['envmod'],2),
             decay=round(x['decay'],2), accent=round(x['accent'],2), slide=round(x['slide'],3), level=-6.0, distModel=x['distModel'], drive=round(x['drive'],2),
             distTone=round(x['distTone'],2), distMix=round(U(.88,1.0),2), tempo=float(round(x['tempo'])),
             eqLow=round(x['eqLow'],1), eqMid=round(U(-1.5,1.5),1), eqMidHz=float(round(math.exp(U(math.log(600),math.log(2600)))/10)*10), eqHigh=round(U(-3,0),1),
             chRate=round(U(.4,1.2),2), chDepth=round(U(.3,.6),2), chMix=0.0,
             dlySync=x['dsync'], dlyTime=float(round(U(180,360))), dlyFb=round(U(.25,.45),2), dlyMix=round(x['dly'],2),
             revSize=round(U(.3,.6),2), revDamp=round(U(.5,.85),2), revMix=round(x['rev'],2), limOn=1, limGain=round(x['lim'],1), limCeil=-1.0,
             lfoShape=0, lfoTarget=0, lfoRate=1.0, lfoDepth=0.0)
    d.update(calib.get(name, {}))
    def fnum(k, v):
        if k in INTS: return str(int(v))
        s = f"{float(v):.3f}".rstrip('0'); s = s + '0' if s.endswith('.') else s
        return s + "f"
    lines.append(' { "%s", %d, { %s } },' % (name, 100 + i, ", ".join(fnum(k, d[k]) for k in FIELDS)))

a = src.index("// ===== DARK ACID =====") if "// ===== DARK ACID =====" in src else src.index("// ===== HARD TECHNO =====")
b = src.index("};", a)
src = src[:a] + "// ===== HARD TECHNO =====\n" + "\n".join(lines) + "\n" + src[b:]
for i, p in enumerate(pats):
    src, n = re.subn(r'(/\*%d\*/ )"[^"]*"' % (100 + i), lambda m: m.group(1) + '"' + p + '"', src)
    assert n == 1, i
src = src.replace('"Hard Techno"', '"%s"' % CAT)
open('Source/Presets.cpp', 'w').write(src)
print("rewrote", len(lines), "presets;", "with calibration" if calib else "uncalibrated")
