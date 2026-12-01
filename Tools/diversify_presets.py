# One-off pass: gives every factory preset a clearly different character ("sound type"), so the folders stop sounding alike.
# Names, patterns, pattern lengths and tempos are untouched. Afterwards: run Tests/preset_calibrate and apply with --apply-calib
# (calibration of ALL 120 presets). Do not re-run over already-diversified presets.
import re, sys, json, random
F = ["wave","tune","sub","cutoff","res","envmod","decay","accent","slide","level","distModel","drive","distTone","distMix",
     "eqLow","eqMid","eqMidHz","eqHigh","chRate","chDepth","chMix","dlySync","dlyTime","dlyFb","dlyMix","revSize","revDamp","revMix",
     "limOn","limGain","limCeil","lfoShape","lfoTarget","lfoRate","lfoDepth","tempo"]
INT = {"wave","distModel","dlySync","limOn","lfoShape","lfoTarget"}
LOG = {"cutoff"}
# sound types: target values (blended into the existing preset) + choices for discrete settings
T = {
 "pluck":    dict(sub=.08, cutoff=.75, res=.72, envmod=.85, decay=.12, accent=.8, drive=.28, distMix=.8, chMix=0, dlyMix=.08, revMix=.06, lfoTarget=0, lfoDepth=0, wave=[0], dist=[2,0,7,1]),
 "screamer": dict(sub=.10, cutoff=1.7, res=.90, envmod=.92, decay=.22, accent=.95, drive=.55, distMix=1.0, distTone=.7, chMix=0, dlyMix=.12, revMix=.08, wave=[0], dist=[8,6,4,9,7]),
 "fatsub":   dict(sub=.75, cutoff=.5, res=.35, envmod=.45, decay=.22, accent=.5, drive=.22, distMix=.6, distTone=.45, eqLow=2.5, chMix=0, dlyMix=0, revMix=.03, wave=[1,1,0], dist=[1,0,2,10]),
 "sweeper":  dict(sub=.15, cutoff=.9, res=.82, envmod=.3, decay=.95, accent=.45, slide=.16, drive=.2, distMix=.7, chMix=.2, dlySync=3, dlyMix=.28, dlyFb=.5, revMix=.2, lfoTarget=1, lfoShape=0, lfoRate=.35, lfoDepth=.55, wave=[0], dist=[0,1,3,10]),
 "dub":      dict(sub=.2, cutoff=.85, res=.7, envmod=.6, decay=.3, accent=.6, drive=.25, distMix=.8, chMix=.1, dlySync=3, dlyMix=.42, dlyFb=.62, revSize=.75, revMix=.38, wave=[0,1], dist=[1,0,2,7]),
 "dirty":    dict(sub=.2, cutoff=.8, res=.52, envmod=.6, decay=.2, accent=.7, drive=.78, distMix=1.0, distTone=.35, eqHigh=3.0, chMix=0, dlyMix=.05, revMix=.04, wave=[0,1], dist=[18,19,15,16,13,9]),
 "hollow":   dict(sub=.05, cutoff=1.5, res=.25, envmod=.4, decay=.3, accent=.55, drive=.12, distMix=.35, distTone=.7, chMix=.45, chDepth=.6, revMix=.25, wave=[1], dist=[0,3,14,10]),
 "wobble":   dict(sub=.15, cutoff=.7, res=.78, envmod=.4, decay=.45, accent=.55, drive=.3, distMix=.9, chMix=.1, dlySync=2, dlyMix=.2, revMix=.12, lfoTarget=1, lfoShape=1, lfoRate=2.6, lfoDepth=.5, wave=[0,1], dist=[7,2,11,12]),
 "dry":      dict(sub=.12, cutoff=.9, res=.80, envmod=.78, decay=.16, accent=.85, drive=.08, distMix=.3, distTone=.85, chMix=0, dlyMix=0, revMix=0, lfoTarget=0, lfoDepth=0, wave=[0], dist=[0,1,2]),
 "wide":     dict(sub=.12, cutoff=1.1, res=.65, envmod=.5, decay=.5, accent=.6, drive=.2, distMix=.6, chMix=.55, chDepth=.7, chRate=.45, revSize=.8, revMix=.42, dlyMix=.15, wave=[0,1], dist=[1,0,12,14]),
 "pitch":    dict(sub=.1, cutoff=1.0, res=.7, envmod=.7, decay=.3, accent=.7, drive=.35, distMix=.9, lfoTarget=3, lfoShape=0, lfoRate=5.5, lfoDepth=.18, chMix=.15, dlyMix=.12, revMix=.1, wave=[0], dist=[6,7,8,3]),
}
POOLS = {
 0: ["pluck","screamer","sweeper","dry","dub","dirty","hollow","wobble"],            # Classic 303
 1: ["screamer","sweeper","wobble","dub","wide","pluck","dirty","pitch"],              # Squelch Leads
 2: ["dirty","pluck","dub","dry","screamer","hollow","wobble","pitch"],                # Warehouse
 3: ["sweeper","wobble","dub","wide","hollow","pluck","pitch","dry"],                  # Hypnotic
 4: ["fatsub","dry","dirty","hollow","pluck","fatsub","wobble","dub"],                 # Rolling Bass
 5: ["screamer","dirty","pluck","dub","sweeper","dry","pitch","wobble"],               # Dark Acid
}
STRENGTH = {0: .55, 1: .8, 2: .8, 3: .8, 4: .8, 5: .55}      # Classic 303 and Dark Acid keep more of the tuned acid core
pat = re.compile(r'(\{ "([^"]+)", (\d+), \{ )([^}]*)( \} \})')
src = open('Source/Presets.cpp').read()
def fnum(v):
    s = f"{float(v):.3f}".rstrip('0'); s = s + '0' if s.endswith('.') else s
    return s + "f"
count = {}
def fix(m):
    name, idx = m.group(2), int(m.group(3))
    cat = idx // 20; k = idx % 20
    kind = POOLS[cat][(k * 3 + cat) % len(POOLS[cat])]
    count[kind] = count.get(kind, 0) + 1
    t = T[kind]; s = STRENGTH[cat]
    rnd = random.Random(idx * 7919 + 13)
    parts = [x.strip() for x in m.group(4).split(',')]
    v = {k_: parts[i] for i, k_ in enumerate(F)}
    f = {}
    for k_ in F:
        if k_ in INT: f[k_] = int(float(v[k_]))
        else: f[k_] = float(v[k_].rstrip('f'))
    j = lambda x, a: x * (1 + rnd.uniform(-a, a))
    for k_, tv in t.items():
        if k_ == "dist":
            f["distModel"] = tv[(k * 5 + cat) % len(tv)]
        elif k_ in INT:
            f[k_] = tv[rnd.randrange(len(tv))] if isinstance(tv, list) else tv
        elif k_ == "cutoff":
            f[k_] = max(150.0, f[k_] * (1 + (tv * j(1, .25) - 1) * s))      # tv is a MULTIPLIER of the existing cutoff
        else:
            f[k_] = f[k_] + (j(tv, .2) - f[k_]) * s
    f["tune"] = 0.0
    f["res"] = min(f["res"], 0.92); f["distMix"] = min(f["distMix"], 1.0)
    if kind in ("pluck", "screamer", "dry", "dirty", "pitch"): pass
    if f["lfoDepth"] < 0.02: f["lfoTarget"] = 0
    vals = []
    for k_ in F:
        if k_ in INT: vals.append(str(int(f[k_])))
        elif k_ == "cutoff": vals.append(f"{round(f[k_]/5)*5:.1f}f")
        elif k_ in ("eqMidHz", "dlyTime", "tempo"): vals.append(fnum(f[k_]) if k_ != "tempo" else parts[F.index("tempo")])
        else: vals.append(fnum(f[k_]))
    rest = parts[len(F):]
    return m.group(1) + ", ".join(vals + rest) + m.group(5)
if len(sys.argv) > 2 and sys.argv[1] == '--apply-calib':
    calib = json.load(open(sys.argv[2]))
    def fixc(m):
        parts = [x.strip() for x in m.group(4).split(',')]
        c = calib[m.group(2)]
        parts[F.index("level")] = fnum(c["level"]); parts[F.index("distTone")] = fnum(c["distTone"]); parts[F.index("drive")] = fnum(c["drive"])
        return m.group(1) + ", ".join(parts) + m.group(5)
    open('Source/Presets.cpp', 'w').write(pat.sub(fixc, src)); print("calibrated all"); sys.exit()
open('Source/Presets.cpp', 'w').write(pat.sub(fix, src))
print(count)
