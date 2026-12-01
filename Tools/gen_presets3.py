import random, math, json, os, sys
rnd = random.Random(20260601)
CALIB = json.load(open('/home/claude/tools/calib.json')) if os.path.exists('/home/claude/tools/calib.json') else {}
NOTES = ["C","C#","D","D#","E","F","F#","G","G#","A","A#","B"]
SC = {"minor":[0,2,3,5,7,8,10], "phryg":[0,1,3,5,7,8,10], "penta":[0,3,5,7,10], "blues":[0,3,5,6,7,10], "harm":[0,2,3,5,7,8,11]}
U = rnd.uniform
def tok(semi, o=0, acc=False, sld=False):
    return NOTES[semi % 12] + ("^" if o>0 else "v" if o<0 else "") + ("*" if acc else "") + ("~" if sld else "")

# ------------------------------------------------------------------ patterns
def gen_generic(root, scale, dens, up, down, acc, sld, n=16):
    t=[]
    for i in range(n):
        if rnd.random() > dens and i % 4: t.append("-"); continue
        deg = rnd.choice(scale + [0,0,0]); r = rnd.random()
        o = 1 if r < up else (-1 if r > 1-down else 0)
        t.append(tok(root+deg, o, rnd.random()<acc and not (t and t[-1].endswith("*")), i>0 and t[-1]!="-" and rnd.random()<sld))
    return t
def pat_for(kind):
    if kind=="classic": return gen_generic(rnd.choice([0,2,3,5,7,9,10]), SC[rnd.choice(["minor","phryg","penta","blues"])], U(.72,.92), .22,.08,.28,.18)
    if kind=="lead":    return gen_generic(rnd.randrange(12), SC[rnd.choice(["harm","minor","penta","blues"])], U(.62,.85), .45,.0,.30,.30)
    if kind=="warehouse":
        root=rnd.choice([0,1,2,3,5,7,10]); t=[]
        for i in range(16):
            if rnd.random()<.06 and i%4: t.append("-"); continue
            r=rnd.random(); d=0 if r<.65 else (7 if r<.80 else (10 if r<.90 else rnd.choice([1,3])))
            t.append(tok(root+d, 1 if rnd.random()<.12 else 0, rnd.random()<(.5 if i%4==2 else .1), rnd.random()<.04 and t and t[-1]!="-"))
        return t
    if kind=="hypnotic":
        L=rnd.choice([4,8]); m=gen_generic(rnd.choice([0,2,3,5,7,9,10]), SC[rnd.choice(["minor","phryg","penta"])], .72,.15,.05,.25,.2,n=L)
        t=(m*(16//L))[:16]
        for _ in range(rnd.choice([1,2])):
            j=rnd.randrange(12,16); t[j]="-" if rnd.random()<.4 else tok(rnd.choice([0,3,5,7,10]))
        return t
    if kind=="rolling":
        root=rnd.choice([0,1,2,3,5,7,8,10]); t=[]
        for b in range(4):
            for k in range(4):
                if k==0: t.append("-" if rnd.random()<.75 else tok(root)); continue
                if rnd.random()<.12: t.append("-"); continue
                r=rnd.random(); d,o=(0,0) if r<.62 else ((7,0) if r<.74 else (0,1))
                t.append(tok(root+d,o,k==3 and rnd.random()<.2, rnd.random()<.08 and t[-1]!="-"))
        return t
    if kind=="dark":    # relentless 16ths, heavy accents + slides
        root=rnd.choice([0,1,2,3,5,7,10]); t=[]
        for i in range(16):
            if rnd.random()<.04 and i%4: t.append("-"); continue
            r=rnd.random(); d=0 if r<.55 else (rnd.choice([1,3,7,10,12]))
            t.append(tok(root+d, 1 if d==12 or rnd.random()<.1 else 0, rnd.random()<(.45 if i%2 else .12), i>0 and t[-1]!="-" and rnd.random()<.22))
        return t
    if kind=="anthem":  # melodic mainstage line, big octave jumps
        return gen_generic(rnd.choice([0,2,5,7,9]), SC[rnd.choice(["minor","harm","penta"])], U(.7,.88), .5,.0,.30,.28)

used_pat=set()
def new_pattern(kind):
    for _ in range(800):
        t=pat_for(kind); s=" ".join(t)
        if len(t)==16 and sum(x!="-" for x in t)>=6 and s not in used_pat: used_pat.add(s); return s
    raise SystemExit("pattern gen failed")

# ------------------------------------------------------------------ names
NAMES = [
 ["Silver Bassline","Chicago Basement","Tape Hiss Acid","Rubber Sequence","Early Morning Groove","Vinyl Squelch","Old School Zap","Basement Tapes","Classic Resonance","Dusty Machine","Sunrise Bassline","Cassette Acid","First Take","Vintage Burble","Warm Squeeze","Retro Pulse","Analog Itch","Small Room Acid","Plain Jane Saw","Square One"],
 ["Razor Lead","Laser Squelch","Neon Scream","Fizzing Lead","Chrome Whistle","Piercing Slime","Toxic Hook","Glass Squelch","Synapse Lead","Flare Gun","Electric Eel","Lightning Bug","Acid Siren","Sizzle Wire","Spark Plug","Wet Whistle","Hyper Hook","Burning Lead","Stinger","Mirrorball Squeal"],
 ["Concrete Floor","Loading Dock","Steel Shutters","Basement Rave","Hard Floor Stomp","Forklift","Smoke Machine","After Hours","Strobe Room","Industrial Pulse","Rust Belt","Freight Train","Sweat Drip","Bunker Party","Crowbar","Gaffer Tape","Drum Cage","Sub Station","Brick Wall","Last Orders"],
 ["Spiral Staircase","Slow Blink","Pendulum","Moth Light","Tidal Loop","Trance Fog","Lava Dream","Mantra","Orbit Decay","Heat Haze","Sleepwalker","Echo Garden","Kaleidoscope","Deep Focus","Crystal Gaze","Hypno Wheel","Fading Signal","Moon Drift","Velvet Loop","Dream Engine"],
 ["Rolling Thunder","Low Tide Roll","Offbeat Engine","Tire Roll","Gravel Road","Sub Rumbler","Bass Tumble","Night Bus","Drive Shaft","Heavy Roller","Round Bounce","Mud Slide","Subway Rumble","Rubber Roll","Kick Chaser","Wheel Spin","Undertow Roll","Pumping Iron","Dark Cruise","Tumbleweed"],
 ["Obsidian Squeal","Iron Cathedral","Black Strobe","Furnace Floor","Dead Channel","Hex Chamber","Carbon Scream","Night Shift Roller","Cold Steel Rave","Riot Lights","Zero Hour Acid","Doomsday Slide","Void Runner","Mainstage Inferno","Euphoria Overload","Peak Time Lead","Sunburst Anthem","Siren Surge","Skyline Rave","Final Drop Lead"],
]
CATS = ["Classic 303","Squelch Leads","Warehouse","Hypnotic","Rolling Bass","Dark Acid"]
assert all(len(n)==20 for n in NAMES) and len({x for n in NAMES for x in n})==120

# ------------------------------------------------------------------ sound design
FIELDS = ["wave","tune","sub","cutoff","res","envmod","decay","accent","slide","level","distModel","drive","distTone","distMix",
          "eqLow","eqMid","eqMidHz","eqHigh","chRate","chDepth","chMix","dlySync","dlyTime","dlyFb","dlyMix","revSize","revDamp","revMix",
          "limOn","limGain","limCeil","lfoShape","lfoTarget","lfoRate","lfoDepth","tempo"]
INTS = {"wave","distModel","dlySync","limOn","lfoShape","lfoTarget"}

def strat(lo, hi, log=False, n=20):
    v=[]
    for k in range(n):
        t=(k+rnd.uniform(.1,.9))/n
        v.append(math.exp(math.log(lo)+(math.log(hi)-math.log(lo))*t) if log else lo+(hi-lo)*t)
    rnd.shuffle(v); return v
def mixed(items):          # list with each item used ~evenly, shuffled
    out=[items[i % len(items)] for i in range(20)]; rnd.shuffle(out); return out

# per-category style: (cutoff, res, env, decay, accent, slide, sub, drive, tone, dly, rev, chorusMix, tempo, models, kinds)
STYLE = [
 dict(cut=(350,1100),res=(.60,.85),env=(.40,.75),dec=(.20,.60),acc=(.5,.8),sld=(.05,.09),sub=(0,.12),drv=(.05,.30),tone=(.55,.85),dly=(.05,.20),rev=(.03,.12),ch=0.0,bpm=(118,135),models=[0,1,2,3,6,7],kind=["classic"]),
 dict(cut=(700,2500),res=(.78,.92),env=(.60,.90),dec=(.25,.70),acc=(.6,.9),sld=(.06,.15),sub=(0,.15),drv=(.15,.45),tone=(.50,.80),dly=(.15,.40),rev=(.10,.30),ch=.35,bpm=(126,140),models=[3,7,10,13,14,17],kind=["lead"]),
 dict(cut=(500,2200),res=(.50,.82),env=(.50,.90),dec=(.10,.35),acc=(.7,1.0),sld=(.03,.07),sub=(0,.30),drv=(.35,.75),tone=(.45,.75),dly=(.10,.30),rev=(.08,.25),ch=0.0,bpm=(135,150),models=[4,5,7,8,11,19],kind=["warehouse"]),
 dict(cut=(300,1000),res=(.70,.90),env=(.20,.55),dec=(.50,1.4),acc=(.3,.6),sld=(.10,.25),sub=(.10,.50),drv=(.05,.30),tone=(.50,.80),dly=(.30,.60),rev=(.30,.60),ch=.5,bpm=(112,128),models=[0,2,10,12,14,17],kind=["hypnotic"]),
 dict(cut=(180,550),res=(.30,.62),env=(.20,.50),dec=(.12,.35),acc=(.3,.6),sld=(.04,.10),sub=(.40,1.0),drv=(.10,.40),tone=(.45,.75),dly=(0,.20),rev=(0,.15),ch=0.0,bpm=(125,140),models=[0,1,2,7,10,11],kind=["rolling"]),
]
rows=[]; patterns=[]
def finish(d):
    for k in FIELDS: assert k in d, k
    return d
def base_fx(dly, rev, ch):
    return dict(eqLow=round(U(0,3),1), eqMid=round(U(-2,2),1), eqMidHz=round(math.exp(U(math.log(500),math.log(3000)))/10)*10, eqHigh=round(U(-3,1),1),
                chRate=round(U(.4,1.6),2), chDepth=round(U(.3,.7),2), chMix=ch,
                dlySync=rnd.choice([0,2,3,4,3,2]), dlyTime=round(U(180,420)), dlyFb=round(U(.25,.55),2), dlyMix=dly,
                revSize=round(U(.35,.8),2), revDamp=round(U(.4,.8),2), revMix=rev, limOn=1, limGain=round(U(0,2.5),1), limCeil=-1.0)

for c,s in enumerate(STYLE):
    cut=strat(*s['cut'],True); res=strat(*s['res']); env=strat(*s['env']); dec=strat(*s['dec'],True); acc=strat(*s['acc']); sld=strat(*s['sld'])
    sub=strat(*s['sub']); drv=strat(*s['drv']); tone=strat(*s['tone']); dly=strat(*s['dly']); rev=strat(*s['rev']); bpm=strat(*s['bpm'])
    models=mixed(s['models']); waves=mixed([0,0,0,1] if c!=4 else [1,0,1,0,0]); lfoflag=mixed([1,0,0,0,1,0] if c!=3 else [1,1,1,0])
    for i in range(20):
        d=dict(wave=waves[i], tune=0.0, sub=round(sub[i],2), cutoff=float(round(cut[i]/5)*5), res=round(res[i],2), envmod=round(env[i],2),
               decay=round(min(2.0,max(.05,dec[i])),2), accent=round(acc[i],2), slide=round(sld[i],3), level=-6.0,
               distModel=models[i], drive=round(drv[i],2), distTone=round(tone[i],2), distMix=round(U(.75,1.0),2), tempo=float(round(bpm[i])))
        d.update(base_fx(round(dly[i],2), round(rev[i],2), round(U(.15,.45),2) if (s['ch'] and rnd.random()<s['ch']) else 0.0))
        if lfoflag[i]:
            lt=rnd.choice([1,1,2,3]); d.update(lfoTarget=lt, lfoShape=rnd.choice([0,1,0,2]), lfoRate=round(math.exp(U(math.log(.1),math.log(2.0) if c==3 else math.log(5.0))),2),
                                                lfoDepth=round(U(.03,.12) if lt==3 else U(.12,.45),2))
        else: d.update(lfoTarget=0, lfoShape=0, lfoRate=1.0, lfoDepth=0.0)
        rows.append([c, NAMES[c][i], dict(d), s['kind'][0]])

# ------------------------------------------------------------------ Dark Acid (cat 5): 4 sub-styles x 5
DARK = []
def dark(sub_i, n_in):
    g=sub_i
    if g==0:  # aggressive warehouse
        return dict(wave=0, sub=U(0,.2), cutoff=U(500,1200), res=U(.80,.95), envmod=U(.65,.95), decay=U(.12,.30), accent=U(.85,1.0), slide=U(.03,.07),
                    distModel=rnd.choice([4,8,9,19,7]), drive=U(.55,.85), distTone=U(.40,.60), tempo=U(142,152), kind="dark", ch=0, dly=U(.10,.22), rev=U(.08,.18), dsync=rnd.choice([0,2,3]))
    if g==1:  # industrial rave
        return dict(wave=1, sub=U(.1,.4), cutoff=U(700,1800), res=U(.70,.90), envmod=U(.50,.85), decay=U(.10,.28), accent=U(.8,1.0), slide=U(.03,.06),
                    distModel=rnd.choice([12,13,17,19,15]), drive=U(.50,.80), distTone=U(.40,.60), tempo=U(140,150), kind="warehouse", ch=0, dly=U(.12,.28), rev=U(.10,.22), dsync=rnd.choice([2,4,0]))
    if g==2:  # dark rolling basslines
        return dict(wave=rnd.choice([0,1]), sub=U(.4,.8), cutoff=U(200,480), res=U(.65,.88), envmod=U(.35,.65), decay=U(.14,.34), accent=U(.7,.95), slide=U(.05,.10),
                    distModel=rnd.choice([9,7,1,8,2]), drive=U(.5,.80), distTone=U(.40,.60), tempo=U(135,146), kind="rolling", ch=0, dly=U(.05,.18), rev=U(.05,.15), dsync=rnd.choice([3,4,0]))
    return dict(wave=0, sub=U(0,.15), cutoff=U(1500,3200), res=U(.74,.90), envmod=U(.55,.85), decay=U(.28,.60), accent=U(.7,.95), slide=U(.08,.18),   # euphoric mainstage leads
                distModel=rnd.choice([14,3,7,10,13]), drive=U(.30,.55), distTone=U(.45,.70), tempo=U(140,150), kind="anthem", ch=U(.2,.45), dly=U(.25,.40), rev=U(.28,.45), dsync=rnd.choice([3,4,3]))
for i in range(20):
    g=i//5; x=dark(g,i%5)
    d=dict(wave=x['wave'], tune=0.0, sub=round(x['sub'],2), cutoff=float(round(x['cutoff']/5)*5), res=round(x['res'],2), envmod=round(x['envmod'],2), decay=round(x['decay'],2),
           accent=round(x['accent'],2), slide=round(x['slide'],3), level=-6.0, distModel=x['distModel'], drive=round(x['drive'],2), distTone=round(x['distTone'],2),
           distMix=round(U(.8,1.0),2), tempo=float(round(x['tempo'])))
    fx=base_fx(round(x['dly'],2), round(x['rev'],2), round(x['ch'],2)); fx['dlySync']=x['dsync']; fx['eqLow']=round(U(1,3.5),1); fx['limGain']=round(U(2,4),1)
    d.update(fx)
    if g in (0,2) and rnd.random()<.6: d.update(lfoTarget=1, lfoShape=rnd.choice([1,2]), lfoRate=round(U(.3,3),2), lfoDepth=round(U(.1,.3),2))
    elif g==3: d.update(lfoTarget=rnd.choice([1,3]), lfoShape=0, lfoRate=round(U(.3,1.2),2), lfoDepth=round(U(.08,.2),2))
    else: d.update(lfoTarget=0, lfoShape=0, lfoRate=1.0, lfoDepth=0.0)
    rows.append([5, NAMES[5][i], d, x['kind']])

# ------------------------------------------------------------------ the 11 hand-designed "premium & clean" sounds
def P(**k): return k
HAND = {
 "Sunrise Bassline": P(wave=0,sub=.08,cutoff=620,res=.68,envmod=.55,decay=.38,accent=.60,slide=.07,distModel=1,drive=.18,distTone=.75,distMix=.80,eqLow=1.5,eqMid=0,eqMidHz=1000,eqHigh=-1,chMix=0,dlySync=3,dlyFb=.35,dlyMix=.12,revSize=.45,revDamp=.6,revMix=.12,limGain=1.5,lfoTarget=0,tempo=124),
 "Fizzing Lead":     P(wave=0,sub=0,cutoff=1500,res=.82,envmod=.75,decay=.38,accent=.75,slide=.10,distModel=10,drive=.22,distTone=.58,distMix=.85,eqLow=0,eqMid=2,eqMidHz=2000,eqHigh=-2.5,chRate=.6,chDepth=.4,chMix=.20,dlySync=2,dlyFb=.38,dlyMix=.20,revSize=.55,revDamp=.6,revMix=.20,limGain=1.0,lfoTarget=0,tempo=130),
 "Chrome Whistle":   P(wave=1,sub=0,cutoff=2200,res=.88,envmod=.55,decay=.30,accent=.70,slide=.14,distModel=3,drive=.15,distTone=.50,distMix=.90,eqLow=0,eqMid=0,eqMidHz=1500,eqHigh=-3.5,chRate=.5,chDepth=.45,chMix=.28,dlySync=5,dlyFb=.40,dlyMix=.22,revSize=.65,revDamp=.65,revMix=.25,limGain=1.0,lfoTarget=0,tempo=134),
 "Piercing Slime":   P(wave=0,sub=.10,cutoff=900,res=.86,envmod=.85,decay=.55,accent=.85,slide=.15,distModel=6,drive=.28,distTone=.52,distMix=.75,eqLow=0.5,eqMid=1.5,eqMidHz=1200,eqHigh=-2,chMix=0,dlySync=2,dlyFb=.35,dlyMix=.18,revSize=.5,revDamp=.55,revMix=.15,limGain=1.5,lfoShape=0,lfoTarget=1,lfoRate=.35,lfoDepth=.20,tempo=128),
 "Steel Shutters":   P(wave=0,sub=.15,cutoff=1100,res=.62,envmod=.70,decay=.16,accent=.85,slide=.04,distModel=7,drive=.42,distTone=.55,distMix=.85,eqLow=2,eqMid=-1.5,eqMidHz=400,eqHigh=-1.5,chMix=0,dlySync=1,dlyFb=.30,dlyMix=.10,revSize=.35,revDamp=.6,revMix=.12,limGain=3,lfoTarget=0,tempo=142),
 "Rust Belt":        P(wave=0,sub=.25,cutoff=700,res=.58,envmod=.60,decay=.20,accent=.80,slide=.05,distModel=5,drive=.48,distTone=.48,distMix=.85,eqLow=2.5,eqMid=0,eqMidHz=800,eqHigh=-3,chMix=0,dlySync=2,dlyFb=.30,dlyMix=.10,revSize=.35,revDamp=.65,revMix=.10,limGain=3,lfoTarget=0,tempo=138),
 "Sweat Drip":       P(wave=0,sub=.10,cutoff=850,res=.72,envmod=.65,decay=.13,accent=.90,slide=.03,distModel=0,drive=.38,distTone=.60,distMix=.90,eqLow=1,eqMid=1,eqMidHz=1800,eqHigh=-1,chMix=0,dlySync=1,dlyFb=.45,dlyMix=.22,revSize=.50,revDamp=.55,revMix=.22,limGain=2.5,lfoTarget=0,tempo=146),
 "Gaffer Tape":      P(wave=1,sub=.35,cutoff=650,res=.55,envmod=.55,decay=.22,accent=.70,slide=.05,distModel=11,drive=.45,distTone=.52,distMix=.85,eqLow=2,eqMid=-1,eqMidHz=600,eqHigh=-2,chMix=0,dlySync=4,dlyFb=.30,dlyMix=.10,revSize=.30,revDamp=.7,revMix=.10,limGain=2.5,lfoTarget=0,tempo=136),
 "Bunker Party":     P(wave=0,sub=.05,cutoff=1500,res=.66,envmod=.80,decay=.18,accent=.90,slide=.04,distModel=3,drive=.52,distTone=.58,distMix=.85,eqLow=1,eqMid=1,eqMidHz=1500,eqHigh=-1.5,chRate=.7,chDepth=.4,chMix=.15,dlySync=2,dlyFb=.38,dlyMix=.15,revSize=.55,revDamp=.55,revMix=.20,limGain=3,lfoTarget=0,tempo=144),
 "Last Orders":      P(wave=0,sub=.30,cutoff=480,res=.70,envmod=.60,decay=.30,accent=.75,slide=.06,distModel=1,drive=.48,distTone=.48,distMix=.85,eqLow=2,eqMid=0,eqMidHz=1000,eqHigh=-2,chMix=0,dlySync=5,dlyFb=.40,dlyMix=.20,revSize=.60,revDamp=.60,revMix=.25,limGain=2.5,lfoTarget=0,tempo=140),
 "Velvet Loop":      P(wave=0,sub=.20,cutoff=520,res=.75,envmod=.38,decay=.90,accent=.40,slide=.20,distModel=0,drive=.12,distTone=.60,distMix=.90,eqLow=1,eqMid=0,eqMidHz=1000,eqHigh=-2,chRate=.35,chDepth=.5,chMix=.30,dlySync=5,dlyFb=.50,dlyMix=.30,revSize=.70,revDamp=.60,revMix=.40,limGain=1.0,lfoShape=1,lfoTarget=1,lfoRate=.20,lfoDepth=.18,tempo=118),
}
HAND_NAMES=set(HAND)
for r in rows:
    if r[1] in HAND:
        r[2].update(HAND[r[1]])

# ------------------------------------------------------------------ patterns (after all rows exist, in a stable order)
for r in rows:
    r.append(new_pattern(r[3]))
# apply calibration output (level / tone / drive repaired by the offline checker)
for r in rows:
    cal = CALIB.get(r[1])
    if cal: r[2].update(cal)

def fnum(k,v):
    if k in INTS: return str(int(v))
    s=f"{float(v):.3f}".rstrip('0'); s=s+'0' if s.endswith('.') else s
    return s+"f"
out='#include "Presets.h"\n#include <algorithm>\n\n// 120 factory presets in 6 folders of 20 (generated by tools/gen_presets3.py, levels set by the offline checker).\n// Pattern text: "-" rest | C..B (+ \'#\') | ^ octave up | v octave down | * accent | ~ slide\nnamespace\n{\n'
out+='const char* kCategories[] = { '+", ".join(f'"{c}"' for c in CATS)+' };\n\nconst char* kPatterns[] =\n{\n'
for i,r in enumerate(rows): out+=f'    /*{i:3d}*/ "{r[4]}",\n'
out+='};\n\nconst FactoryPreset kFactory[] =\n{\n // name, pattern, Patch{ '+", ".join(FIELDS)+' }\n'
for c in range(6):
    out+=f"\n // ===== {CATS[c].upper()} =====\n"
    for i,r in enumerate([x for x in rows if x[0]==c]):
        idx=rows.index(r)
        out+=' { "%s", %d, { %s } },\n' % (r[1], idx, ", ".join(fnum(k,r[2][k]) for k in FIELDS))
out+='''};
}

namespace Presets
{
int numFactory() { return (int) (sizeof (kFactory) / sizeof (kFactory[0])); }
const FactoryPreset& factory (int index) { return kFactory[std::clamp (index, 0, numFactory() - 1)]; }
const char* patternText (int index)
{
    const int n = (int) (sizeof (kPatterns) / sizeof (kPatterns[0]));
    return kPatterns[std::clamp (index, 0, n - 1)];
}
int numCategories() { return (int) (sizeof (kCategories) / sizeof (kCategories[0])); }
int perCategory()   { return numFactory() / numCategories(); }
int categoryOf (int index) { return std::clamp (index / perCategory(), 0, numCategories() - 1); }
const char* categoryName (int category) { return kCategories[std::clamp (category, 0, numCategories() - 1)]; }
}
'''
open('/home/claude/Psychedelic/Source/Presets.cpp','w').write(out)
json.dump({"hand":sorted(HAND_NAMES)}, open('/home/claude/tools/hand.json','w'))
print(len(rows),"presets,",len(set(r[4] for r in rows)),"unique patterns,", "calibrated" if CALIB else "uncalibrated")
