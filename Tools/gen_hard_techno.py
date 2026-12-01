# Rebuilds ONLY presets 100..119 (the "Hard Techno" folder) inside Source/Presets.cpp. Other presets are left untouched.
# usage: python3 Tools/gen_hard_techno.py [calib.json]      (calib.json = output of Tests/preset_calibrate)
import random, math, json, re, sys
rnd = random.Random(150150); U = rnd.uniform
NOTES = ["C","C#","D","D#","E","F","F#","G","G#","A","A#","B"]
FIELDS = ["wave","tune","sub","cutoff","res","envmod","decay","accent","slide","level","distModel","drive","distTone","distMix",
          "eqLow","eqMid","eqMidHz","eqHigh","chRate","chDepth","chMix","dlySync","dlyTime","dlyFb","dlyMix","revSize","revDamp","revMix",
          "limOn","limGain","limCeil","lfoShape","lfoTarget","lfoRate","lfoDepth","tempo"]
INTS = {"wave","distModel","dlySync","limOn","lfoShape","lfoTarget"}
NAMES = ["Hammerhead","Pressure Drop","Brutal Squelch","Meltdown 303","Overdrive Engine",          # A  hard driving 303
         "Alarm Bells","Rave Siren","Screech Owl","Laser Cage","Hard Hook",                          # B  rave stabs / screaming leads
         "Kick Rumble","Underpass","Sub Pounder","Rolling Dread","Bass Cannon",                      # C  rumbling acid bass
         "Scrapyard","Factory Fault","Metal Gate","Sparks Fly","Terminal Velocity"]                  # D  industrial
CAT = "Hard Techno"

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
        sld = (i > 0 and t[-1] != "-" and rnd.random() < {0:.10, 1:.30, 2:.06, 3:.12}[g])
        t.append(tok(root + deg, o, acc, sld))
    return " ".join(t)

def sound(g):
    if g == 0: return dict(wave=0, sub=U(0,.15), cutoff=U(650,1400), res=U(.78,.92), envmod=U(.65,.92), decay=U(.10,.24), accent=U(.88,1.0), slide=U(.03,.06),
                           distModel=rnd.choice([4,5,6,7,8]), drive=U(.55,.85), distTone=U(.40,.60), tempo=U(150,158), dly=U(.06,.14), rev=U(.04,.12), dsync=rnd.choice([3,2]), eqLow=U(1.5,3), lim=U(3,5))
    if g == 1: return dict(wave=0, sub=0, cutoff=U(1500,3000), res=U(.80,.93), envmod=U(.70,.95), decay=U(.18,.40), accent=U(.85,1.0), slide=U(.08,.16),
                           distModel=rnd.choice([3,7,10,14,13]), drive=U(.35,.65), distTone=U(.42,.62), tempo=U(148,156), dly=U(.20,.34), rev=U(.14,.28), dsync=rnd.choice([3,4,2]), eqLow=U(0,1.5), lim=U(2.5,4))
    if g == 2: return dict(wave=rnd.choice([0,1]), sub=U(.45,.85), cutoff=U(200,520), res=U(.60,.85), envmod=U(.40,.70), decay=U(.14,.30), accent=U(.80,.98), slide=U(.04,.08),
                           distModel=rnd.choice([9,7,5,1,8]), drive=U(.55,.85), distTone=U(.38,.55), tempo=U(148,156), dly=U(.04,.12), rev=U(.03,.10), dsync=rnd.choice([3,0]), eqLow=U(2,3.5), lim=U(3.5,5))
    return dict(wave=rnd.choice([0,1]), sub=U(.1,.4), cutoff=U(800,2000), res=U(.72,.90), envmod=U(.55,.88), decay=U(.10,.26), accent=U(.85,1.0), slide=U(.03,.07),
                distModel=rnd.choice([19,16,17,12,15]), drive=U(.50,.80), distTone=U(.38,.58), tempo=U(150,160), dly=U(.10,.22), rev=U(.08,.20), dsync=rnd.choice([2,4]), eqLow=U(1,3), lim=U(3,5))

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
    if g in (0, 2) and rnd.random() < .5: d.update(lfoTarget=1, lfoShape=2, lfoRate=round(U(.5,4),2), lfoDepth=round(U(.08,.2),2))
    if g == 3: d.update(lfoTarget=1, lfoShape=3, lfoRate=round(U(2,8),2), lfoDepth=round(U(.08,.18),2))
    if g == 1 and rnd.random() < .5: d.update(chMix=round(U(.15,.3),2))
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
src = src.replace('"Dark Acid"', '"%s"' % CAT)
open('Source/Presets.cpp', 'w').write(src)
print("rewrote", len(lines), "presets;", "with calibration" if calib else "uncalibrated")
