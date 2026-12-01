# One-off "voicing" pass: pushes presets 0..19 (Classic 303) and 100..119 (Dark Acid) toward a bigger, hotter, more squelchy acid sound.
# Names, patterns and pattern lengths are untouched. Run once, then run Tests/preset_calibrate to re-level, then apply with --apply-calib.
import re, json, sys
FIELDS = ["wave","tune","sub","cutoff","res","envmod","decay","accent","slide","level","distModel","drive","distTone","distMix"]
src = open('Source/Presets.cpp').read()
def clamp(x, lo, hi): return max(lo, min(hi, x))
def fnum(v):
    s = f"{float(v):.3f}".rstrip('0'); s = s + '0' if s.endswith('.') else s
    return s + "f"
pat = re.compile(r'(\{ "([^"]+)", (\d+), \{ )([^}]*)( \} \})')
calib = json.load(open(sys.argv[2])) if len(sys.argv) > 2 and sys.argv[1] == '--apply-calib' else None
changed = 0
def fix(m):
    global changed
    name, idx = m.group(2), int(m.group(3))
    if not (idx < 20 or 100 <= idx < 120): return m.group(0)
    parts = [x.strip() for x in m.group(4).split(',')]
    v = {k: parts[i] for i, k in enumerate(FIELDS)}
    f = {k: float(v[k].rstrip('f')) for k in FIELDS if k not in ('wave', 'distModel')}
    if calib is None:
        classic = idx < 20
        f['sub']     = clamp(max(f['sub'], 0.10) + (0.07 if f['sub'] < 0.12 else 0.04), 0.0, 0.40)      # more body / low end
        f['res']     = clamp(f['res'] + 0.05, 0.0, 0.90)                                                   # more squelch
        f['envmod']  = clamp(f['envmod'] + 0.07, 0.0, 0.92)                                                # bigger filter sweep
        f['decay']   = clamp(f['decay'] * 0.88, 0.08, 1.0)                                                 # snappier
        f['accent']  = clamp(f['accent'] + 0.09, 0.0, 1.0)                                                 # accents hit harder
        f['drive']   = clamp(f['drive'] + (0.10 if classic else 0.06), 0.0, 0.7)                           # hotter, more grit
        f['distMix'] = clamp(max(f['distMix'], 0.92), 0.0, 1.0)
    else:
        c = calib[name]; f['level'] = c['level']; f['distTone'] = c['distTone']; f['drive'] = c['drive']
    vals = []
    for k in FIELDS:
        if k in ('wave', 'distModel'): vals.append(v[k])
        else: vals.append(fnum(f[k]))
    rest = parts[len(FIELDS):]
    changed += 1
    return m.group(1) + ", ".join(vals + rest) + m.group(5)
out = pat.sub(fix, src)
open('Source/Presets.cpp', 'w').write(out)
print("voiced", changed, "presets", "(calibrated)" if calib else "")
