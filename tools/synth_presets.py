# Midnight Zero factory synth presets. Copyright (C) 2026 LexLongcoding, AGPL-3.0-or-later. Run tools/build_presets.py.
from pathlib import Path
import re
P = []
_alg = None
def algos():
    global _alg
    if _alg is None:
        t = (Path(__file__).parent.parent / 'Source/dsp/Algorithms.h').read_text(); _alg = []
        for m in re.finditer(r'makeRouting \(\{(.*?)\}, \{([\d,]+)\}, (\d), (\d)\)', t):
            mods = [0]*8
            for a, b in re.findall(r'\{(\d),(\d)\}', m[1]): mods[int(b)-1] |= 1 << (int(a)-1)
            _alg.append((mods, sum(1 << (int(c)-1) for c in m[2].split(',')), int(m[3])-1, int(m[4])-1))
        assert len(_alg) == 56, len(_alg)
    return _alg
SRC = dict(lfo1=1, lfo2=2, env=3, vel=4, key=5, wheel=6, press=7, rnd=8, peg=9)
DST = dict(pitch=1, fm=2, cut=3, res=4, vol=5, pan=6, fb=7, lfo1rate=8, odd=9, even=10, uni=11)
W = dict(sin=0, sq2=1, half=2, full=3, camel=4, saw=5, sqr=6, glass=7)
def O(ratio, lvl, env=None, **k): return dict(ratio=ratio, lvl=lvl, env=env, **k)
# envelopes: rates then levels
def pl(d1=50, l2=75, d2=28, rel=50, a=99): return (a, d1, d2, rel, 99, l2, 0, 0)          # struck / plucked
def su(a=80, d1=40, s=90, rel=48, l2=None): return (a, d1, 30, rel, 99, l2 if l2 is not None else s, s, 0)  # held
def sw(a=35, d=20, s=80, rel=34, peak=99): return (a, d, 20, rel, peak, s, s, 0)           # slow swell
ON = (99, 99, 99, 60, 99, 99, 99, 0)
def fx(*a):
    o = {}
    for x in a: o.update(x)
    return o
def ens(mix=.45, depth=.5, rate=.45): return dict(fx_ch_on=1, fx_ch_type=1, fx_ch_mix=mix, fx_ch_depth=depth, fx_ch_rate=rate)
def cho(mix=.4, depth=.45, rate=.6): return dict(fx_ch_on=1, fx_ch_type=0, fx_ch_mix=mix, fx_ch_depth=depth, fx_ch_rate=rate)
def fla(mix=.4, depth=.5, rate=.15): return dict(fx_ch_on=1, fx_ch_type=2, fx_ch_mix=mix, fx_ch_depth=depth, fx_ch_rate=rate)
def pha(mix=.4, rate=.14, depth=.6, fb=.35): return dict(fx_ph_on=1, fx_ph_mix=mix, fx_ph_rate=rate, fx_ph_depth=depth, fx_ph_fb=fb)
def dly(mix=.22, div=3, fb=.4, tone=.5, typ=1): return dict(fx_dl_on=1, fx_dl_mix=mix, fx_dl_div=div, fx_dl_fb=fb, fx_dl_tone=tone, fx_dl_type=typ)
def rev(mix=.3, dec=3.5, size=.65, damp=.4, shim=0, mod=.4): return dict(fx_rv_on=1, fx_rv_mix=mix, fx_rv_decay=dec, fx_rv_size=size, fx_rv_damp=damp, fx_rv_shim=shim, fx_rv_mod=mod)
def vin(v=.25): return dict(fx_vintage=v)
def eq(lo=0, hi=0): return dict(fx_low=lo, fx_high=hi)
def flt(cut, res=.1, env=0, a=.005, d=.6, s=.5, r=.6, typ=0, drive=.15, key=.35, vel=0): return dict(filt_on=1, filt_type=typ, cutoff=cut, reso=res, fenv=env, fa=a, fd=d, fs=s, fr=r, fdrive=drive, fkey=key, fvel=vel)
def uni(n=2, det=.25, spread=.8): return dict(unison=n, unidetune=det, unispread=spread)
def mx(*slots):
    o = {}
    for i, (s, d, a) in enumerate(slots): o[f'm{i+1}_src'] = SRC[s]; o[f'm{i+1}_dst'] = DST[d]; o[f'm{i+1}_amt'] = a
    return o
def vib(pmd=6, rate=36, delay=45, pms=3): return dict(lfo_pmd=pmd, lfo_rate=rate, lfo_delay=delay, lfo_pms=pms, lfo_wave=4)
def trem(amd=40, rate=35): return dict(lfo_amd=amd, lfo_rate=rate, lfo_wave=4)
def arp(rate=1, typ=0, rng=2, gate=.5, steps=None, swing=0, n=16):
    o = dict(arp_on=1, arp_rate=rate, arp_type=typ, arp_range=rng, arp_gate=gate, arp_swing=swing, arp_len=n)
    if steps:
        for i, c in enumerate(steps): o[f'arp_s{i+1}'] = {'x': .8, 'X': 1, 'o': .5, '.': 0}[c]
    return o

def add(cat, name, algo, ops, *mods, **g):
    d = {}
    mask, car, fs, fd = algos()[algo-1]
    d['algo'] = algo-1; d['carriers'] = car
    for i in range(8): d[f'mod{i+1}'] = mask[i]
    d['fbsrc'] = fs; d['fbdst'] = fd
    for i in range(1, 9):
        o = ops.get(i); p = f'o{i}_'
        if o is None: d[p+'level'] = 0; continue
        r = o['ratio']
        if o.get('hz'):
            import math
            l = math.log10(r); c = int(l); d[p+'fixed'] = 1; d[p+'coarse'] = c; d[p+'fine'] = min(99, round((l-c)*100))
        elif r < 1: d[p+'coarse'] = 0; d[p+'fine'] = round((r/.5-1)*100)
        else: c = int(r+1e-6); c = min(31, c); d[p+'coarse'] = c; d[p+'fine'] = min(99, round((r/c-1)*100))
        d[p+'level'] = o['lvl']
        e = o['env'] or ON
        # Envelope levels above are written on a comfortable scale; the DX one is steep (0.75 dB a step), so ease them.
        ease = .68 if (car >> (i-1)) & 1 else .40
        for k in range(4): d[f'{p}r{k+1}'] = e[k]; d[f'{p}l{k+1}'] = e[4+k] if e[4+k] == 0 else round(99-(99-e[4+k])*ease)
        for a, b in (('det','det'),('vel','vel'),('ams','ams'),('rs','rs'),('pan','pan'),('ld','ld'),('rd','rd'),('lc','lc'),('rc','rc'),('bp','bp')):
            if a in o: d[p+b] = o[a]
        if 'w' in o: d[p+'wave'] = W[o['w']]
    for m in mods: d.update(m)
    d.update(g)
    P.append((name, cat, d))

# =============================================================================================== ELECTRIC PIANOS
def ep(name, tine=14, tl=58, bark=79, bl=88, body=1.0, l2=76, d2=24, det=3, *m, tw='sin', bw='sin', soft=0, **g):
    add('E-Pianos', name, 5, {1: O(1, 96, pl(29, 50, 20, 50, 95), vel=2, rs=2), 2: O(tine, tl+4, pl(48, 60, 28, 60), vel=6, rs=3, w=tw),
        3: O(body, 97, pl(26, 72, 18, 48, 96), vel=2, det=-det+2, rs=2), 4: O(1, bark, pl(34, 72, 22, 50, 95), vel=5, det=1, rd=14, rs=1),
        5: O(1, 93, pl(25, 74, 17, 48, 94-soft), vel=2, det=det, rs=2), 6: O(1, bl-16, pl(30, l2, d2, 50, 95), vel=6, det=-1, w=bw, rd=10)}, *m, feedback=4, **g)
ep('Midnight Tines', 14, 60, 74, 88, 1, 76, 24, 3, ens(.42, .5), rev(.2, 2.6), trem(0))
ep('Eighty-Four Suitcase', 14, 54, 78, 90, 1, 78, 22, 2, cho(.4), rev(.16, 2), eq(.12, .1), o1_ams=0)
ep('Glass Ballad', 14, 66, 70, 82, 1, 70, 26, 4, ens(.55, .6), rev(.32, 4, .75, .3), eq(0, .25))
ep('Hotel Lobby 3AM', 13, 50, 72, 84, 1, 70, 20, 3, pha(.45, .12), rev(.24, 3), vin(.2), eq(.2, -.15))
ep('Stage Tremolo', 14, 52, 80, 92, 1, 78, 24, 2, cho(.3), rev(.16, 1.8), mx(('lfo2','pan',.5), ('wheel','fm',.35)), lfo2_rate=4.6)
ep('Bark and Bite', 14, 56, 90, 98, 1, 82, 28, 2, rev(.14, 1.6), eq(.1, .1), fx_vintage=.1)
ep('Reed Room', 7, 48, 82, 88, 1, 80, 30, 1, trem(0), rev(.15, 1.5), mx(('lfo2','vol',-.14), ('wheel','fm',.3)), tw='half', bw='half', lfo2_rate=5.4)
ep('Tape Tines', 14, 48, 74, 84, 1, 72, 20, 3, flt(3800, .05, .1, d=1.2, s=.4), vin(.45), ens(.3, .4), rev(.2, 2.4), drift=.4)
ep('Crystal Tine', 14, 72, 68, 78, 1, 66, 26, 4, ens(.4), rev(.35, 5, .8, .25, .15), eq(-.1, .3))
ep('Nightclub Wurl', 3, 58, 80, 86, 1, 82, 32, 1, rev(.15, 1.4), mx(('lfo2','vol',-.2), ('wheel','fm',.3)), tw='half', lfo2_rate=5.8, fx_low=.1)
ep('Rain on Neon', 14, 62, 72, 82, 1, 70, 22, 5, ens(.45, .6), dly(.24, 3, .45, .45), rev(.35, 5.5, .8, .4, .1))
ep('Dream Suitcase', 14, 55, 70, 80, 1, 72, 18, 6, pha(.3, .1), ens(.4, .7, .3), rev(.4, 6.5, .85, .35, .2), soft=20, bloom=.12)
add('E-Pianos', 'Eight-Op Grand Tine', 43, {1: O(1, 97, pl(27, 70, 18, 48, 96), vel=2, rs=2), 2: O(1, 76, pl(32, 74, 22), vel=5, rd=12),
    3: O(1, 95, pl(27, 72, 18, 48, 96), vel=2, det=3), 4: O(14, 60, pl(50, 58, 30), vel=6, rs=3), 5: O(3, 40, pl(60, 40, 30), vel=5), 6: O(1, 64, pl(36, 60, 24), vel=4),
    7: O(1, 88, pl(24, 74, 17, 48, 92), det=-4, pan=.3), 8: O(5, 52, pl(56, 40, 30), vel=6)}, ens(.35), rev(.24, 3.2), feedback=2)
add('E-Pianos', 'Velvet Reeds', 33, {1: O(1, 97, pl(30, 74, 22, 52, 97), vel=2), 2: O(2, 66, pl(44, 60, 30), vel=6, w='half'), 3: O(1, 90, pl(28, 74, 22, 52, 97), det=2, vel=2), 4: O(1, 78, pl(38, 70, 26), vel=5),
    5: O(2, 74, pl(38, 60, 28), vel=3), 6: O(5, 54, pl(56, 40, 30), vel=6)}, flt(4200, .05, .12, d=.9, s=.3, vel=.4), cho(.25), rev(.18, 2), mx(('lfo2','pan',.35), ('wheel','fm',.3)), lfo2_rate=5)
add('E-Pianos', 'Toy Piano Memory', 5, {1: O(1, 92, pl(44, 60, 30, 55), vel=2), 2: O(5.4, 66, pl(54, 50, 32), vel=5), 3: O(2, 90, pl(48, 50, 32, 55), vel=2), 4: O(7.1, 60, pl(58, 40, 34), vel=5), 5: O(1, 80, pl(40, 60, 28, 55), det=5), 6: O(1, 60, pl(50, 40, 30))}, vin(.4), rev(.34, 4), dly(.16, 3), drift=.5)

# =============================================================================================== BASS
def bass(name, algo, ops, *m, **g): add('Bass', name, algo, ops, *m, **{**dict(voicemode=2, feedback=5), **g})
bass('Solid State Bass', 16, {1: O(1, 99, su(95, 35, 88, 60), vel=2), 2: O(1, 84, su(99, 42, 62, 60, 76), vel=4), 3: O(1, 78, pl(48, 62, 30), vel=5), 4: O(5, 66, pl(62, 30, 40), vel=5), 5: O(1, 80, pl(40, 72, 28), vel=3), 6: O(1, 70, pl(48, 50, 30))}, eq(.15))
bass('Slap Circuit', 16, {1: O(1, 99, pl(34, 80, 26, 62), vel=3), 2: O(1, 80, pl(44, 66, 30), vel=5), 3: O(3, 74, pl(60, 40, 38), vel=6), 4: O(9, 74, pl(70, 20, 50), vel=6), 5: O(1, 82, pl(44, 60, 32), vel=4), 6: O(6, 62, pl(66, 20, 50), vel=5)}, eq(.15, .1), feedback=6)
bass('Round Midnight Bass', 5, {1: O(1, 99, pl(26, 84, 22, 56, 94), vel=2), 2: O(1, 72, pl(40, 60, 26), vel=4), 3: O(1, 86, pl(28, 80, 24, 56), det=1), 4: O(2, 60, pl(52, 40, 30), vel=5)}, eq(.15, -.1), feedback=2)
bass('Rubber Coupe', 1, {1: O(.5, 99, su(94, 32, 84, 62), vel=2), 2: O(1, 82, pl(46, 64, 32, 60), vel=5), 3: O(1, 90, su(94, 32, 80, 62), vel=2), 4: O(1, 78, pl(52, 60, 34), vel=5), 5: O(3, 58, pl(62, 30, 40), vel=4)}, eq(.1))
bass('Outrun Bass', 33, {1: O(1, 97, su(99, 38, 86, 62), w='saw'), 2: O(1, 74, pl(46, 62, 34), vel=4), 3: O(.5, 97, su(99, 36, 88, 62)), 4: O(.5, 70, pl(44, 60, 30)), 5: O(1, 90, su(99, 38, 84, 62), det=5, w='saw', pan=.2), 6: O(2, 62, pl(50, 50, 34))}, flt(700, .25, .42, d=.28, s=.25, r=.2, drive=.45, vel=.3), eq(.1), cho(.12), voicemode=1)
bass('Night Drive Sixteenths', 5, {1: O(1, 99, pl(46, 70, 34, 66), vel=2), 2: O(1, 82, pl(54, 55, 38, 66), vel=5), 3: O(.5, 97, pl(44, 74, 32, 66)), 4: O(1, 70, pl(56, 40, 40)), 5: O(2, 78, pl(56, 50, 40, 66), det=4), 6: O(1, 74, pl(58, 40, 40))}, flt(1500, .2, .3, d=.18, s=.2, r=.15, drive=.35), arp(1, 0, 1, .55, 'XoxoXoxoXoxoXoxo'), voicemode=0)
bass('Black Glass Sub', 5, {1: O(.5, 99, su(88, 30, 95, 56)), 2: O(.5, 54, su(90, 30, 80, 50)), 3: O(1, 74, pl(40, 60, 26, 56)), 4: O(3, 56, pl(60, 30, 40), vel=4)}, eq(.12, -.2), feedback=0)
bass('Reese Undercity', 40, {1: O(1, 92, su(90, 30, 94, 54), det=-7, w='saw', pan=-.5), 2: O(1, 92, su(90, 30, 94, 54), det=7, w='saw', pan=.5), 3: O(.5, 95, su(90, 30, 95, 54)), 4: O(1, 58, su(80, 30, 80, 50)), 5: O(1, 88, su(90, 30, 94, 54), det=3, w='saw')}, flt(620, .18, .12, d=1.2, s=.5, r=.4, drive=.6), mx(('lfo2','cut',.12), ('wheel','cut',.5)), uni(2, .35, .6), lfo2_rate=.18, feedback=3, voicemode=1)
bass('Growl Engine', 41, {1: O(1, 99, su(94, 34, 92, 58)), 2: O(1, 84, su(92, 36, 84, 58)), 3: O(2, 74, su(88, 36, 80, 58)), 4: O(1, 70, su(88, 36, 80, 58))}, mx(('lfo1','fm',.32), ('wheel','lfo1rate',.7), ('vel','fm',.2)), flt(2600, .15, .1, drive=.5), eq(.15), lfo_rate=34, lfo_wave=4, lfo_sync=1, feedback=3, voicemode=1)
bass('Tape Stop Bass', 5, {1: O(1, 99, pl(32, 78, 24, 50)), 2: O(1, 78, pl(38, 66, 26, 50), vel=5), 3: O(.5, 92, pl(30, 80, 24, 50)), 4: O(1.5, 58, pl(48, 40, 30))}, vin(.5), flt(2100, .1, .15), pr4=26, pl4=30, pl3=50)
bass('Pick and Mute', 16, {1: O(1, 99, pl(44, 74, 32, 68), vel=3), 2: O(2, 74, pl(58, 40, 38), vel=5), 3: O(1, 76, pl(54, 50, 36), vel=4), 4: O(7, 70, pl(74, 10, 55), vel=6), 5: O(3, 64, pl(62, 30, 40), vel=5)}, eq(.1, .15), rev(.06, .8), feedback=4)
bass('Fretless Fog', 5, {1: O(1, 99, sw(62, 26, 88, 50), vel=2), 2: O(1, 70, su(66, 34, 66, 50, 78), vel=5), 3: O(1, 84, sw(58, 26, 86, 50), det=2), 4: O(2, 48, su(70, 40, 40, 50))}, cho(.3, .5, .3), rev(.14, 1.8), vib(8, 34, 40), glide=.07, feedback=1)
bass('Cassette Moog', 1, {1: O(1, 97, su(97, 36, 84, 62), w='saw'), 3: O(.5, 97, su(97, 36, 86, 62), w='sqr'), 2: O(1, 50, pl(50, 40, 30))}, flt(480, .35, .5, d=.35, s=.2, r=.2, drive=.5), vin(.2), feedback=0, voicemode=1, glide=.03)
bass('Dungeon Pluck Bass', 34, {1: O(1, 97, pl(42, 72, 30, 62)), 2: O(1.41, 74, pl(56, 40, 36), vel=5), 3: O(1, 66, pl(56, 40, 36)), 5: O(.5, 97, pl(38, 76, 28, 62)), 6: O(1, 74, pl(52, 50, 34), vel=4)}, flt(1900, .2, .2, d=.2, s=.2), dly(.12, 3, .3, .3), eq(.12), feedback=0)
bass('Acid Rain FM', 16, {1: O(1, 99, su(99, 40, 82, 64)), 2: O(1, 88, pl(50, 66, 34, 64), vel=5), 3: O(3, 60, pl(56, 50, 36), vel=5)}, flt(420, .72, .55, d=.22, s=.1, r=.12, drive=.55, typ=0, vel=.5), dly(.16, 3, .35, .4), glide=.05, feedback=6)
bass('Lately After Dark', 18, {1: O(.5, 99, su(96, 36, 86, 60)), 2: O(.5, 82, pl(44, 68, 30, 60), vel=5), 3: O(1, 72, pl(48, 60, 32), vel=4), 4: O(5, 62, pl(66, 20, 44), vel=5), 5: O(1, 60, pl(50, 40, 34))}, eq(.12, .05), feedback=5)
bass('Low Orbit', 35, {1: O(.5, 99, su(84, 24, 94, 44)), 2: O(1, 66, sw(40, 24, 80, 44)), 3: O(1.5, 50, sw(30, 20, 80, 40)), 4: O(1, 80, su(84, 24, 90, 44), det=4), 5: O(1, 66, sw(44, 24, 76, 44)), 7: O(2, 60, sw(40, 22, 80, 40), det=-4), 8: O(3, 50, sw(30, 20, 80, 40))}, flt(900, .12, .1), rev(.12, 2.5), mx(('lfo2','fm',.12), ('wheel','cut',.5)), lfo2_rate=.12, feedback=2)
bass('Iron Mainframe', 34, {1: O(1, 97, su(99, 38, 88, 64)), 2: O(3, 80, su(99, 44, 70, 64), vel=4), 3: O(1, 70, su(99, 40, 70, 64)), 4: O(2, 60, pl(50, 50, 34)), 5: O(.5, 97, su(99, 34, 92, 64)), 6: O(1, 74, su(99, 40, 72, 64))}, flt(3200, .15, .15, drive=.75), vin(.35), eq(.15), feedback=6, voicemode=1)
bass('Upright Ghost', 5, {1: O(1, 99, pl(28, 78, 26, 58, 92), vel=3), 2: O(1, 66, pl(44, 50, 28), vel=5), 3: O(2, 70, pl(46, 50, 30, 58), vel=3), 4: O(1, 62, pl(50, 40, 30)), 5: O(1, 70, pl(70, 10, 50, 70), vel=5), 6: O(4.7, 80, pl(76, 10, 60), vel=5)}, rev(.12, 1.5), eq(.1, -.1), feedback=1)
bass('Wobble Alley', 37, {1: O(1, 97, su(95, 30, 95, 60)), 2: O(1, 80, su()), 3: O(2, 70, su()), 4: O(3, 60, su()), 5: O(.5, 97, su(95, 30, 95, 60)), 6: O(1, 60, su())}, flt(520, .35, .05, drive=.55), mx(('lfo2','cut',.42), ('wheel','fm',.4), ('lfo2','fm',.18)), lfo2_rate=3.5, feedback=4, voicemode=1)

# =============================================================================================== BRASS
def br(name, algo=22, a=62, idx=80, top=70, *m, sus=88, rel=52, fb=6, **g):
    ops = {1: O(1, 95, su(a+6, 40, 95, rel), vel=2), 2: O(1, idx, su(a, 34, sus, rel, 94), vel=3), 3: O(1, 95, su(a+4, 40, 95, rel), det=-2, vel=2), 4: O(1, 95, su(a+5, 40, 95, rel), det=2, vel=2), 5: O(1, 93, su(a+2, 40, 95, rel), det=4, vel=2), 6: O(1, top, su(a-4, 34, sus, rel, 94), vel=3, rd=8)}
    add('Brass', name, algo, ops, *m, feedback=fb, **g)
br('Marquee Brass', 22, 62, 82, 80, rev(.18, 2), pr1=80, pl4=48, pr2=80)
br('Soft Horns at Dusk', 22, 46, 74, 72, flt(4200, .05, .1), ens(.3), rev(.28, 3.2), fb=4, rel=44)
br('Stadium Stabs', 22, 78, 86, 84, uni(2, .3), rev(.24, 2.4), eq(.05, .15), rel=58, fb=7)
br('Jump Cut Brass', 22, 80, 84, 82, flt(5200, .08, .25, d=.4, s=.5, drive=.3), uni(3, .32), cho(.25), rev(.2, 2), rel=58, fb=6)
br('Analog Sunset Horns', 22, 58, 76, 76, flt(1400, .12, .42, a=.12, d=.9, s=.55, r=.5, drive=.25), uni(3, .3), ens(.35), rev(.3, 3.5), fb=5)
br('Fanfare for No One', 22, 50, 82, 78, uni(2, .2), rev(.42, 6, .85), dly(.12, 5, .3), rel=42, fb=5)
br('Muted Alley Trumpet', 22, 60, 78, 88, flt(2600, .35, .1, typ=3), vib(7, 36, 50), rev(.3, 3), dly(.16, 3), voicemode=1, glide=.03, fb=5)
br('Cinema Swell Brass', 22, 34, 86, 84, uni(3, .28), rev(.4, 5.5, .85), mx(('wheel','fm',.4), ('press','fm',.3)), rel=36, fb=6)
br('Blade Horns', 22, 50, 80, 80, flt(900, .22, .55, a=.35, d=1.8, s=.5, r=.9, drive=.35), uni(4, .35, 1), ens(.4), dly(.15, 5, .4), rev(.42, 7, .9, .4, .08), fb=6, rel=38, glide=.05)
add('Brass', 'Eight-Op Section', 40, {1: O(1, 92, su(64, 40, 95, 50), det=-3, pan=-.6), 2: O(1, 92, su(60, 40, 95, 50), det=3, pan=.6), 3: O(2, 80, su(58, 40, 90, 50), det=1), 4: O(1, 82, su(58, 32, 86, 50, 95), vel=4),
    5: O(1, 92, su(62, 40, 95, 50), det=-5, pan=.3), 6: O(1, 90, su(59, 40, 95, 50), det=5, pan=-.3), 7: O(.5, 84, su(60, 40, 95, 50)), 8: O(1, 80, su(54, 32, 86, 50, 95), vel=4)}, rev(.25, 2.8), feedback=6)
add('Brass', 'Pocket Synth Brass', 22, {1: O(1, 95, su(84, 40, 92, 62)), 2: O(1, 84, su(80, 40, 78, 62, 90), vel=3), 3: O(1, 92, su(84, 40, 92, 62), det=3), 6: O(1, 82, su(76, 40, 78, 62, 90), vel=3), 4: O(2, 78, su(80, 40, 88, 62), det=-3), 5: O(1, 88, su(82, 40, 92, 62), det=-4)}, vin(.4), cho(.35), rev(.14, 1.4), feedback=6)

# =============================================================================================== BELLS & MALLETS
def B(name, algo, ops, *m, **g): add('Bells & Mallets', name, algo, ops, *m, **g)
B('Tubular Skyline', 5, {1: O(1, 95, pl(28, 74, 20, 32), rs=2), 2: O(3.5, 80, pl(26, 72, 18, 32), vel=3), 3: O(1, 92, pl(27, 74, 19, 32), det=-5), 4: O(3.5, 76, pl(26, 72, 18, 32), det=-2, vel=3), 5: O(.5, 84, pl(34, 60, 22, 32)), 6: O(.5, 74, pl(50, 30, 30))}, rev(.32, 5, .8))
B('Vibraphone Noir', 5, {1: O(1, 97, pl(26, 72, 20, 44), vel=2), 2: O(4, 56, pl(50, 50, 28), vel=5), 3: O(1, 86, pl(26, 72, 20, 44), det=3), 4: O(10, 44, pl(62, 20, 40), vel=5)}, mx(('lfo2','vol',-.16), ('wheel','fm',.3)), rev(.26, 3), lfo2_rate=5.2, feedback=0)
B('Marimba Wood', 5, {1: O(1, 98, pl(42, 60, 34, 52), rs=3, vel=2), 2: O(4, 66, pl(60, 20, 44), vel=5, rs=3), 3: O(1, 80, pl(46, 50, 36, 52), rs=3), 4: O(9.8, 60, pl(72, 10, 55), vel=5)}, rev(.18, 1.8), feedback=0)
B('Kalimba Window', 5, {1: O(1, 97, pl(38, 62, 30, 48), rs=2, vel=2), 2: O(5.4, 58, pl(60, 30, 40), vel=5), 3: O(1, 84, pl(38, 60, 30, 48), det=4), 4: O(3, 58, pl(56, 30, 38), vel=4), 5: O(6.3, 62, pl(60, 20, 44), vel=5)}, dly(.2, 3, .4), rev(.3, 3.5), feedback=0)
B('Music Box Attic', 54, {1: O(4, 90, pl(36, 60, 26, 40)), 2: O(5, 52, pl(54, 40, 32), vel=4), 4: O(2, 84, pl(34, 62, 26, 40), det=3), 5: O(9, 54, pl(58, 30, 36), vel=4), 6: O(8, 66, pl(42, 50, 30, 40), det=-3), 7: O(3, 50, pl(50, 30, 34))}, vin(.3), rev(.4, 5), drift=.4, transpose=-12)
B('Frozen Glockenspiel', 5, {1: O(4, 92, pl(32, 62, 24, 40)), 2: O(3.99, 54, pl(56, 30, 34), vel=5), 3: O(11, 72, pl(44, 40, 32, 44)), 4: O(5, 48, pl(60, 20, 40)), 5: O(4, 84, pl(32, 62, 24, 40), det=5)}, rev(.4, 6, .8, .2, .15), transpose=-12)
B('Tibetan Orbit', 42, {1: O(1, 96, pl(24, 84, 12, 26, 62)), 2: O(2.71, 66, pl(18, 80, 10, 26, 50)), 3: O(5.2, 58, pl(18, 78, 10, 26, 44)), 4: O(1.005, 62, pl(16, 80, 10, 26, 40)), 6: O(3.93, 50, pl(18, 70, 10, 26, 40))}, mx(('lfo2','fm',.1), ('wheel','fm',.3)), rev(.45, 9, .95), lfo2_rate=.22)
B('Gamelan Circuit', 53, {1: O(1, 92, pl(34, 66, 24, 42)), 2: O(1.51, 86, pl(34, 64, 24, 42), pan=.4), 3: O(2.76, 80, pl(36, 60, 26, 42), pan=-.4), 5: O(2.17, 70, pl(44, 50, 28), vel=5), 6: O(3.42, 66, pl(46, 50, 30), vel=5), 7: O(1.41, 64, pl(44, 50, 28))}, dly(.16, 1, .4), rev(.3, 4))
B('Porcelain Rain', 33, {1: O(3, 90, pl(40, 56, 30, 44)), 2: O(7.1, 60, pl(56, 30, 36), vel=5), 3: O(5, 80, pl(42, 50, 30, 44), pan=-.5), 4: O(3.3, 56, pl(56, 30, 36)), 5: O(7, 72, pl(44, 46, 32, 44), pan=.5), 6: O(2, 52, pl(56, 30, 36)), 7: O(1, 84, pl(36, 60, 28, 44))}, dly(.28, 3, .5, .6), rev(.42, 6, .85, .25, .2))
B('Church of Static', 54, {1: O(1, 95, pl(24, 78, 15, 28)), 2: O(2.4, 76, pl(28, 68, 18, 28), vel=3), 3: O(1.19, 60, pl(34, 50, 22)), 4: O(2, 86, pl(26, 74, 16, 28), det=-4), 5: O(5.95, 66, pl(34, 56, 22)), 6: O(3, 78, pl(30, 66, 18, 28)), 7: O(1.5, 62, pl(34, 50, 22)), 8: O(7.2, 54, pl(50, 30, 30))}, vin(.25), rev(.46, 8, .95, .45), feedback=2)
B('Steel Drum Sunset', 5, {1: O(1, 97, pl(38, 66, 28, 46), vel=2), 2: O(2.01, 72, pl(44, 60, 28), vel=5), 3: O(2, 86, pl(42, 60, 30, 46)), 4: O(3, 62, pl(48, 50, 30), vel=4), 5: O(4.02, 66, pl(48, 50, 32))}, cho(.3), rev(.22, 2.4), feedback=1)
B('Celesta Dust', 5, {1: O(2, 92, pl(34, 60, 28, 46)), 2: O(8, 48, pl(58, 30, 38), vel=5), 3: O(4, 78, pl(38, 56, 30, 46), det=2), 4: O(1, 50, pl(50, 40, 30)), 5: O(2, 80, pl(34, 60, 28, 46), det=-3)}, ens(.25), rev(.32, 3.6), vin(.15), feedback=0)
B('Data Chimes', 38, {1: O(1, 78, pl(30, 66, 22, 36)), 2: O(2.76, 76, pl(32, 62, 24, 36), pan=-.6), 3: O(5.4, 70, pl(36, 56, 26, 38), pan=.6), 4: O(8.93, 62, pl(40, 50, 28, 40), pan=-.3), 5: O(3.5, 72, pl(33, 60, 24, 36), pan=.3), 6: O(6.7, 64, pl(38, 50, 28, 38)), 8: O(1.41, 52, pl(48, 40, 28), vel=5)}, dly(.22, 1, .45), rev(.36, 5, .8, .3, .1))
B('Deep Temple Gong', 51, {1: O(.5, 98, sw(70, 16, 0, 22)), 2: O(1.41, 72, pl(20, 82, 12, 22, 58)), 3: O(2.23, 68, pl(20, 80, 12, 22, 50)), 4: O(.73, 66, pl(18, 80, 12, 22, 44)), 5: O(3.67, 58, pl(22, 70, 14, 22, 44))}, rev(.42, 10, 1, .5), feedback=3)

# =============================================================================================== KEYS & ORGANS
def K(name, algo, ops, *m, **g): add('Keys & Organs', name, algo, ops, *m, **g)
K('Clav Funk Unit', 5, {1: O(1, 97, pl(36, 76, 28, 72), vel=3), 2: O(3, 78, pl(42, 68, 30), vel=5), 3: O(1, 90, pl(38, 72, 28, 72), vel=3), 4: O(5, 70, pl(50, 56, 32), vel=6), 5: O(2, 78, pl(48, 56, 32, 72)), 6: O(8, 66, pl(60, 30, 40), vel=5)}, flt(3400, .35, .3, d=.2, s=.3, r=.1, typ=3, vel=.5), eq(.1, .15), feedback=6)
K('Harpsichord Hologram', 33, {1: O(1, 90, pl(32, 74, 24, 62), w='saw'), 2: O(4, 70, pl(40, 60, 28)), 3: O(2, 86, pl(34, 72, 26, 62), w='saw', det=3), 4: O(3, 66, pl(44, 56, 30)), 5: O(4, 70, pl(40, 60, 30, 62)), 6: O(6, 58, pl(56, 30, 38))}, ens(.25), rev(.22, 2.2), feedback=4)
K('Full Drawbar Cathedral', 47, {1: O(.5, 88, ON), 2: O(1.5, 84, ON), 3: O(1, 92, ON), 4: O(2, 86, ON), 5: O(3, 80, ON), 6: O(4, 78, ON), 7: O(6, 70, ON), 8: O(8, 70, ON)}, ens(.4, .45, 1.1), rev(.42, 6.5, .95), eq(.05))
K('Jazz Percussion Organ', 48, {1: O(.5, 90, ON), 2: O(1.5, 84, ON), 3: O(1, 92, ON), 4: O(3, 84, pl(56, 50, 40, 70)), 7: O(1, 60, ON), 8: O(1, 64, ON)}, cho(.4, .3, 5.6), rev(.12, 1.4), mx(('wheel','fm',.4), ('lfo2','vol',.05)), lfo2_rate=5.8, feedback=4)
K('Haunted Combo Organ', 47, {1: O(1, 90, ON, w='sqr'), 2: O(2, 82, ON, w='half'), 3: O(4, 74, ON), 4: O(1, 78, ON, det=6), 5: O(8, 58, ON)}, vib(10, 40, 0, 4), vin(.45), rev(.28, 3.2), eq(-.1, .1))
K('Pipe Dream', 40, {1: O(1, 90, su(60, 40, 98, 50)), 2: O(2, 86, su(58, 40, 98, 50), det=2), 3: O(4, 76, su(62, 40, 98, 50), det=-2), 4: O(1, 48, su(70, 50, 60, 50)), 5: O(.5, 90, su(56, 40, 98, 50)), 6: O(3, 72, su(60, 40, 98, 50)), 7: O(8, 58, su(66, 40, 98, 50)), 8: O(5, 44, su(76, 60, 50, 50))}, rev(.5, 8, 1, .35))
K('Accordion Metro', 33, {1: O(1, 90, su(70, 50, 95, 60), w='saw', det=-4), 2: O(2, 56, su()), 3: O(1, 90, su(70, 50, 95, 60), w='saw', det=5), 4: O(3, 54, su()), 5: O(2, 80, su(70, 50, 95, 60), w='saw')}, rev(.16, 1.8), feedback=2)
K('Digital Piano One', 33, {1: O(1, 96, pl(30, 72, 22, 56), vel=3, rs=2), 2: O(1, 78, pl(42, 62, 26), vel=5, rd=16), 3: O(1, 90, pl(29, 74, 21, 56), det=3, vel=3, rs=2), 4: O(3, 66, pl(48, 52, 30), vel=6, rd=20), 5: O(2, 80, pl(36, 62, 26, 56), vel=3, rs=2), 6: O(7, 58, pl(62, 30, 40), vel=6, rd=20), 7: O(1, 74, pl(70, 10, 50), vel=5), 8: O(3.7, 72, pl(74, 10, 60), vel=5)}, rev(.18, 2), feedback=1)
K('House Piano Stab', 33, {1: O(1, 95, pl(34, 78, 26, 60), vel=2), 2: O(1, 86, pl(40, 70, 28), vel=3), 3: O(2, 88, pl(36, 72, 28, 60), det=4), 4: O(1, 78, pl(44, 62, 30), vel=4), 5: O(1, 88, pl(34, 76, 26, 60), det=-5), 6: O(5, 62, pl(54, 40, 34), vel=4)}, cho(.3), rev(.2, 1.8), eq(0, .2), feedback=3)
K('Felt and Static', 33, {1: O(1, 97, pl(30, 70, 22, 48, 90), vel=3), 2: O(1, 64, pl(44, 50, 28), vel=6), 3: O(1, 86, pl(28, 72, 20, 48, 86), det=4), 4: O(2, 52, pl(48, 40, 30), vel=5), 5: O(3, 58, pl(68, 10, 50), vel=4)}, flt(2600, .02, .08), vin(.35), rev(.3, 3.6), drift=.35, feedback=0)

# =============================================================================================== STRINGS
def S(name, algo, ops, *m, **g): add('Strings', name, algo, ops, *m, **g)
def strops(a=48, rel=42, idx=68, w='sin'):
    return {1: O(1, 90, su(a, 30, 95, rel), det=-3, pan=-.5), 2: O(1, 90, su(a-3, 30, 95, rel), det=3, pan=.5), 3: O(2, 80, su(a-2, 30, 94, rel), det=-2, pan=.3), 4: O(1, 88, su(a+1, 30, 95, rel), det=5, pan=-.3), 5: O(2, 76, su(a-4, 30, 94, rel), det=4),
            6: O(1, idx, su(a-2, 28, 90, rel, 96), w=w, vel=2), 7: O(1, idx-2, su(a-4, 28, 90, rel, 96), w=w, vel=2), 8: O(2, idx-8, su(a-2, 28, 90, rel, 96), w=w)}
S('Silver Ensemble', 45, strops(48, 42, 78), ens(.6, .5), rev(.28, 3), feedback=5)
S('Solina Ghosts', 45, strops(52, 44, 80, 'saw'), ens(.8, .65, .6), pha(.25, .1), rev(.3, 3.5), flt(5200, .05), feedback=4)
S('Midnight Quartet', 45, strops(56, 50, 76), vib(7, 38, 45), rev(.22, 2.2), eq(.05, -.05), feedback=5)
S('Slow Curtain', 45, strops(32, 32, 76), ens(.5, .6, .3), rev(.42, 6, .9), feedback=4)
S('Tremolo Thriller', 45, strops(58, 50, 80), trem(70, 58), rev(.3, 3.4), feedback=5, o1_ams=2, o2_ams=2, o3_ams=2, o4_ams=2, o5_ams=2)
S('Glass Violins', 45, strops(44, 40, 72, 'glass'), ens(.45), rev(.4, 5, .85, .2, .15), feedback=3, transpose=12)
S('Celluloid Strings', 45, strops(46, 40, 78), vin(.5), flt(3200, .04), ens(.55, .7, .35), rev(.34, 4), drift=.6, feedback=5)
S('Eight-Op Symphonic', 33, {1: O(1, 92, su(44, 30, 95, 40), pan=-.6, det=-4), 2: O(1, 78, su(42, 28, 90, 40, 96), vel=3), 3: O(1, 92, su(42, 30, 95, 40), pan=.6, det=4), 4: O(1, 78, su(40, 28, 90, 40, 96), vel=3), 5: O(2, 84, su(40, 30, 94, 40), det=2), 6: O(2, 70, su(38, 28, 90, 40)), 7: O(.5, 90, su(42, 30, 95, 40)), 8: O(.5, 74, su(40, 28, 90, 40))}, uni(2, .3, 1), vib(4, 36, 50), rev(.34, 4.2, .85), feedback=5)
S('Pizzicato Panic', 33, {1: O(1, 96, pl(48, 56, 38, 58), vel=3), 2: O(1, 80, pl(56, 40, 40), vel=4), 3: O(1, 90, pl(50, 52, 38, 58), det=4, pan=.4), 4: O(2, 70, pl(60, 30, 42), vel=4), 5: O(2, 80, pl(52, 46, 40, 58), pan=-.4), 6: O(3, 58, pl(62, 20, 46))}, rev(.32, 3), feedback=3)

# =============================================================================================== PLUCKS & GUITARS
def L(name, algo, ops, *m, **g): add('Plucks & Guitars', name, algo, ops, *m, **g)
L('Chrome Pluck', 5, {1: O(1, 97, pl(42, 66, 32, 50), vel=2), 2: O(3, 76, pl(54, 46, 34), vel=5), 3: O(2, 86, pl(46, 58, 34, 50), det=4), 4: O(1, 74, pl(54, 46, 34), vel=4), 5: O(1, 88, pl(40, 66, 30, 50), det=-4), 6: O(5, 60, pl(62, 30, 40), vel=5)}, cho(.3), dly(.24, 3, .42), rev(.24, 3), feedback=4)
L('Koto Rainwater', 5, {1: O(1, 97, pl(36, 68, 28, 46), vel=3), 2: O(3, 74, pl(50, 52, 32), vel=6), 3: O(1, 86, pl(38, 64, 28, 46), det=3), 4: O(7, 60, pl(60, 30, 40), vel=6), 5: O(2, 74, pl(44, 54, 32, 46))}, rev(.28, 3), dly(.14, 3), pr4=99, pl4=53, pr1=70, feedback=5)
L('Nylon Balcony', 5, {1: O(1, 98, pl(34, 68, 26, 48), vel=3, rs=2), 2: O(1, 68, pl(48, 50, 30), vel=5), 3: O(1, 84, pl(34, 66, 26, 48), det=2), 4: O(3, 60, pl(54, 36, 34), vel=6), 5: O(2, 66, pl(56, 30, 38), vel=4), 6: O(6.3, 62, pl(70, 10, 50), vel=5)}, rev(.22, 2.4), feedback=1)
L('Steel String Haze', 33, {1: O(1, 95, pl(32, 74, 23, 48), vel=2), 2: O(1, 76, pl(42, 62, 27), vel=5), 3: O(1, 90, pl(32, 74, 23, 48), det=5, pan=.4), 4: O(3, 66, pl(46, 54, 30), vel=6), 5: O(2, 80, pl(36, 66, 26, 48), pan=-.4), 6: O(2, 66, pl(46, 50, 30), vel=5), 7: O(4, 62, pl(48, 40, 34)), 8: O(7, 56, pl(60, 30, 40), vel=6)}, ens(.35), rev(.3, 3.6), feedback=4)
L('Muted Funk Guitar', 5, {1: O(1, 98, pl(56, 50, 44, 72), vel=3), 2: O(3, 74, pl(66, 30, 48), vel=6), 3: O(2, 82, pl(60, 40, 46, 72)), 4: O(5, 66, pl(70, 20, 52), vel=6)}, flt(2800, .3, .2, d=.1, s=.3, typ=3), cho(.25), rev(.1, 1), feedback=5)
L('Power Chord Hologram', 41, {1: O(1, 97, su(97, 26, 88, 56)), 2: O(1, 88, su(97, 26, 86, 56), vel=2), 3: O(2, 72, su(97, 30, 78, 56)), 4: O(1, 66, su(97, 30, 70, 56))}, flt(3400, .1, .05, drive=.8), uni(2, .25), dly(.14, 3), rev(.2, 2.2), feedback=6)
L('Harp of Wires', 33, {1: O(1, 95, pl(30, 70, 24, 40), rs=2), 2: O(2, 62, pl(48, 46, 30), vel=5), 3: O(2, 84, pl(32, 66, 25, 40), det=3, rs=2), 4: O(1, 58, pl(48, 40, 30)), 5: O(4, 66, pl(40, 54, 30, 42)), 6: O(3, 48, pl(56, 30, 36))}, ens(.25), rev(.36, 4.5, .8, .25, .08), feedback=0)
L('Polaroid Pluck', 5, {1: O(1, 97, pl(44, 62, 32, 48)), 2: O(2, 76, pl(54, 44, 34), vel=5), 3: O(1, 90, pl(42, 64, 30, 48), det=6), 4: O(1, 72, pl(50, 46, 32))}, vin(.4), flt(3600, .15, .25, d=.3, s=.2), cho(.4), dly(.2, 2, .4, .35, 2), rev(.26, 3), drift=.5, feedback=3)
L('Sitar Signal', 16, {1: O(1, 97, pl(30, 78, 22, 48), vel=2), 2: O(1, 78, pl(30, 74, 22), vel=3), 3: O(3, 74, pl(28, 76, 20), vel=4), 4: O(5, 64, pl(34, 66, 24)), 5: O(7, 66, pl(34, 66, 24), vel=4), 6: O(1, 56, pl(40, 50, 26))}, rev(.24, 2.8), pr1=60, pl4=46, feedback=6)

# =============================================================================================== WINDS & VOICES
def V(name, algo, ops, *m, **g): add('Winds & Voices', name, algo, ops, *m, **g)
V('Moonlit Flute', 5, {1: O(1, 97, su(62, 40, 96, 56), vel=1), 2: O(1, 58, su(66, 40, 80, 56, 90), vel=4), 3: O(2, 74, su(60, 40, 90, 56)), 4: O(1, 50, su(70, 40, 60, 56)), 5: O(1, 62, su(70, 60, 60, 60, 80)), 6: O(11.3, 88, su(80, 40, 88, 60))}, vib(9, 36, 45), rev(.32, 3.5), dly(.12, 5), feedback=7)
V('Pan Flute Freeway', 5, {1: O(1, 97, su(66, 36, 92, 54)), 2: O(3, 54, su(76, 50, 50, 54, 80), vel=5), 3: O(1, 74, su(74, 56, 62, 58, 80)), 4: O(7.7, 92, su(82, 40, 90, 58)), 5: O(3, 58, su(60, 40, 86, 54))}, vib(6, 35, 50), rev(.34, 4), dly(.16, 3), feedback=6)
V('Saxophone Skyline', 1, {1: O(1, 97, su(70, 36, 95, 58), vel=2), 2: O(1, 80, su(66, 34, 88, 58, 95), vel=4), 3: O(2, 72, su(68, 36, 92, 58)), 4: O(1, 76, su(66, 34, 86, 58), vel=3), 5: O(3, 58, su(70, 40, 80, 58)), 6: O(1, 66, su(74, 40, 80, 58))}, vib(10, 37, 48), flt(3600, .12, .1), rev(.34, 3.5), dly(.2, 3, .4, .4, 2), feedback=6, voicemode=2, glide=.05)
V('Clarinet Streetlight', 5, {1: O(1, 97, su(68, 40, 96, 60)), 2: O(2, 72, su(64, 40, 88, 60, 94), vel=3), 3: O(1, 60, su(70, 40, 90, 60)), 4: O(4, 50, su(68, 40, 80, 60))}, vib(4, 36, 55), rev(.22, 2.4), feedback=1)
V('Harmonica Blue', 5, {1: O(1, 95, su(68, 40, 96, 60), vel=2), 2: O(1, 82, su(64, 40, 90, 60, 95), vel=3, w='half'), 3: O(2, 80, su(66, 40, 94, 60), det=3), 4: O(2, 72, su(62, 40, 88, 60))}, vib(12, 39, 30), rev(.26, 3), eq(0, .1), feedback=4)
def choir(name, f1, f2, f3, a, rel, *m, **g):
    add('Winds & Voices', name, 33, {1: O(1, 92, su(a, 30, 95, rel), det=-3, pan=-.4), 2: O(f1, 70, su(a-2, 30, 90, rel)), 3: O(f2, 82, su(a-2, 30, 94, rel), det=3, pan=.4), 4: O(1, 72, su(a-2, 30, 90, rel)), 5: O(f3, 68, su(a-4, 30, 92, rel), det=5), 6: O(1, 64, su(a-4, 30, 90, rel)), 7: O(1, 86, su(a, 30, 95, rel), det=6), 8: O(1, 58, su(a, 30, 90, rel))}, *m, **g)
choir('Choir of Pixels', 1, 3, 5, 46, 42, vib(5, 36, 40), ens(.5), rev(.4, 5, .85), feedback=2)
choir('Aah Motel', 2, 3, 4, 50, 44, vib(6, 37, 35), ens(.55, .6), vin(.35), rev(.34, 4), feedback=1)
choir('Ooh in the Static', 1, 2, 3, 42, 40, vib(4, 34, 45), flt(2200, .1), ens(.5), rev(.42, 6, .9), feedback=0)
choir('Synthetic Nun', 1, 4, 7, 38, 36, ens(.4), rev(.5, 9, 1, .35, .2), feedback=2, drift=.3)
V('Whistle Past Midnight', 32, {1: O(1, 97, su(60, 40, 97, 58)), 2: O(2, 50, su(60, 40, 90, 58)), 6: O(3.01, 36, su(70, 40, 70, 58))}, vib(12, 38, 35, 4), rev(.45, 5.5, .85), dly(.18, 3), voicemode=2, glide=.09, feedback=4)

# =============================================================================================== PADS
def D(name, algo, ops, *m, cat='Pads', **g): add(cat, name, algo, ops, *m, **{**dict(drift=.35), **g})
def pairs(a=34, rel=32, r=((1,1),(1,2),(2,1),(1,3)), lv=(92,90,80,84), ml=(70,66,62,58), det=(-3,3,-2,5), pan=(-.6,.6,.3,-.3), w=('sin',)*4, mw=('sin',)*4, ma=-6, s=95, ms=88, pk=99):
    o = {}
    for i in range(4):
        o[2*i+1] = O(r[i][0], lv[i], sw(a-i*2, 20, s, rel, pk), det=det[i], pan=pan[i], w=w[i]); o[2*i+2] = O(r[i][1], ml[i], sw(max(12, a+ma-i*2), 16, ms, rel), det=-det[i]//2, w=mw[i], vel=2)
    return o
D('Afterglow', 33, pairs(), ens(.5, .6, .3), rev(.45, 7, .9, .35, .15), mx(('lfo2','fm',.12), ('wheel','fm',.4)), lfo2_rate=.11, feedback=3)
D('Velvet Skyline', 33, pairs(36, 34, ((1,1),(1,1),(2,2),(.5,1)), (90,90,78,90), (72,70,60,62)), flt(2600, .08, .18, a=2.2, d=4, s=.6, r=2.5), uni(2, .3, 1), ens(.45), rev(.4, 6, .85), feedback=4)
D('Warm Tape Horizon', 33, pairs(38, 34, ((1,1),(1,1),(2,1),(.5,.5)), (92,92,74,88), (74,72,60,66)), flt(1800, .06, .12, a=1.5, s=.7), vin(.45), ens(.55, .7, .25), rev(.36, 5), drift=.8, feedback=4)
D('Aurora Machine', 53, {1: O(1, 90, sw(30, 18, 94, 30), pan=-.6), 2: O(1, 90, sw(28, 18, 94, 30), pan=.6, det=4), 3: O(2, 82, sw(26, 18, 92, 30), pan=-.2, det=-4), 4: O(3, 70, sw(24, 18, 90, 30), pan=.3), 5: O(1, 64, sw(20, 14, 88, 30)), 6: O(2, 58, sw(18, 14, 88, 30)), 7: O(1, 60, sw(16, 14, 88, 30)), 8: O(5, 48, sw(14, 14, 84, 30))}, mx(('lfo2','odd',.22), ('lfo2','even',-.22), ('wheel','fm',.4)), rev(.5, 9, .95, .3, .3), ens(.3), lfo2_rate=.09, feedback=2)
D('Glass Cathedral', 39, {1: O(1, 88, sw(34, 18, 94, 30), pan=-.6), 2: O(2, 82, sw(32, 18, 92, 30), pan=.6, det=3), 3: O(5, 62, sw(26, 18, 88, 30)), 4: O(1, 88, sw(32, 18, 94, 30), det=-5, pan=.2), 5: O(3, 72, sw(30, 18, 90, 30), pan=-.3), 6: O(7, 54, sw(24, 18, 86, 30), pan=.4), 7: O(3.5, 50, sw(24, 14, 84, 30)), 8: O(1.41, 46, sw(20, 14, 80, 30))}, rev(.52, 10, 1, .2, .25), ens(.3), feedback=1)
D('Soft Focus', 33, pairs(40, 34, ((1,1),(1,1),(2,1),(1,2)), (94,94,70,80), (62,60,50,52)), ens(.6, .7, .3), rev(.42, 6), feedback=1)
D('Breathing City', 33, pairs(36, 34, ((1,1),(1,2),(2,1),(.5,1)), (90,90,78,88), (74,68,64,64)), flt(1300, .18, 0), mx(('lfo2','cut',.28), ('lfo2','pan',.18), ('wheel','cut',.4)), ens(.4), rev(.42, 6.5, .9), lfo2_rate=.16, feedback=4)
D('Crystal Fog', 33, pairs(32, 30, ((1,3.5),(1,1),(2,7),(1,5)), (90,92,74,82), (54,64,46,50)), rev(.5, 9, .95, .25, .2), ens(.35), mx(('lfo2','fm',.16), ('wheel','fm',.35)), lfo2_rate=.14, feedback=2)
D('Digital Velour', 33, pairs(42, 36, ((1,1),(1,1),(1,2),(2,3)), (92,90,86,72), (76,74,66,54)), flt(3000, .05, .1, a=1.2), uni(2, .22, 1), cho(.4), rev(.34, 4.5), feedback=5)
D('Moon Over Shibuya', 33, pairs(34, 32, ((1,1),(1,4),(2,1),(4,1)), (92,88,80,60), (68,52,60,48)), ens(.5), dly(.18, 5, .5, .4), rev(.46, 7.5, .9, .3, .22), feedback=2)
D('Analog Soul', 33, pairs(40, 34, ((1,1),(1,1),(.5,1),(1,1)), (90,90,88,88), (40,40,50,40), w=('saw','saw','sqr','saw')), flt(1100, .15, .3, a=1.4, d=3, s=.55, r=2, drive=.3), uni(2, .35, 1), ens(.4), rev(.36, 5), feedback=0)
D('Underwater Neon', 33, pairs(34, 32, ((1,1),(1,2),(2,1),(1,1)), (92,90,74,86), (70,62,60,60)), flt(850, .2, .1), pha(.4, .08, .8, .4), ens(.4), rev(.48, 8, .95, .55), mx(('lfo2','cut',.2), ('wheel','cut',.5)), lfo2_rate=.1, feedback=3)
D('Halogen Dawn', 40, {1: O(1, 90, sw(34, 18, 95, 32), pan=-.6, det=-4), 2: O(1, 90, sw(33, 18, 95, 32), pan=.6, det=4), 3: O(2, 80, sw(28, 18, 92, 32)), 4: O(1, 72, sw(20, 14, 90, 32)), 5: O(3, 70, sw(24, 18, 90, 32), pan=.3), 6: O(4, 62, sw(22, 18, 88, 32), pan=-.3), 7: O(.5, 84, sw(34, 18, 95, 32)), 8: O(1, 62, sw(16, 14, 90, 32))}, rev(.44, 7, .9, .3, .18), ens(.4), feedback=5)
D('Permafrost', 54, {1: O(1, 92, sw(28, 16, 94, 28), pan=-.4), 2: O(2.76, 54, sw(20, 14, 84, 28)), 3: O(5.4, 48, sw(16, 12, 80, 28)), 4: O(2, 84, sw(26, 16, 92, 28), det=5, pan=.5), 5: O(3.51, 48, sw(18, 14, 84, 28)), 6: O(1, 88, sw(28, 16, 94, 28), det=-5), 7: O(1, 60, sw(20, 14, 86, 28)), 8: O(7.1, 40, sw(16, 12, 80, 28))}, rev(.55, 12, 1, .2, .28), feedback=1)
D('Silk Highway', 33, pairs(44, 36, ((1,1),(1,1),(2,2),(1,3)), (92,92,80,76), (72,70,62,50)), ens(.55, .6, .5), rev(.34, 4.2), dly(.12, 3), feedback=4)
D('Lunar Tides', 33, pairs(30, 28, ((1,1),(1.5,1.5),(2,1),(.5,1)), (90,80,78,90), (66,60,58,60)), mx(('lfo2','odd',.3), ('lfo2','even',-.3), ('wheel','fm',.3)), rev(.48, 9, .95, .35, .12), ens(.35), lfo2_rate=.07, feedback=2)
D('Sleeping Satellites', 38, {1: O(1, 82, sw(32, 18, 94, 30), pan=-.7), 2: O(1, 82, sw(30, 18, 94, 30), pan=.7, det=5), 3: O(2, 78, sw(28, 18, 92, 30), pan=-.3, det=-4), 4: O(3, 70, sw(26, 18, 90, 30), pan=.3), 5: O(4, 66, sw(24, 18, 90, 30)), 6: O(6, 56, sw(22, 18, 88, 30), pan=-.5), 7: O(.5, 82, sw(32, 18, 95, 30)), 8: O(1, 52, sw(18, 14, 88, 30))}, rev(.5, 9, .95, .3, .25), pha(.25, .07), mx(('lfo2','fm',.2), ('wheel','fm',.4)), lfo2_rate=.13, feedback=3)
D('Paper Lantern', 5, {1: O(1, 94, sw(42, 20, 92, 36)), 2: O(3, 52, sw(38, 18, 74, 36)), 3: O(1, 90, sw(40, 20, 92, 36), det=5), 4: O(1, 62, sw(34, 18, 82, 36)), 5: O(2, 76, sw(38, 20, 88, 36), det=-4), 6: O(5, 46, sw(36, 18, 70, 36))}, ens(.5), rev(.38, 5), flt(4200), feedback=1)
D('Infrared Bloom', 37, {1: O(1, 94, sw(32, 18, 95, 30), pan=-.3), 2: O(1, 74, sw(18, 12, 92, 30)), 3: O(2, 64, sw(14, 12, 90, 30)), 4: O(3, 56, sw(12, 10, 88, 30)), 5: O(1, 94, sw(30, 18, 95, 30), pan=.3, det=6), 6: O(1, 72, sw(16, 12, 92, 30), det=-3), 7: O(4, 54, sw(12, 10, 88, 30)), 8: O(.5, 60, sw(14, 12, 90, 30))}, flt(3800, .1), uni(2, .25, 1), rev(.44, 7, .9), ens(.35), feedback=3)

# =============================================================================================== LEADS
def Z(name, algo, ops, *m, cat='Leads', **g): add(cat, name, algo, ops, *m, **{**dict(voicemode=2, glide=.05, bend=2), **g})
Z('Neon Lead', 33, {1: O(1, 95, su(92, 40, 95, 58), w='saw'), 2: O(1, 58, su()), 3: O(1, 93, su(92, 40, 95, 58), w='saw', det=6), 4: O(2, 52, su()), 5: O(2, 80, su(92, 40, 94, 58), w='sqr', det=-4)}, flt(3800, .15, .15, drive=.3), uni(2, .25), vib(7, 38, 50), cho(.25), dly(.24, 3, .42), rev(.24, 3), feedback=3)
Z('Solo Over Sunset', 1, {1: O(1, 97, su(86, 36, 96, 54), vel=2), 2: O(1, 78, su(80, 34, 88, 54, 94), vel=4), 3: O(1, 90, su(86, 36, 96, 54), det=5), 4: O(1, 74, su(78, 34, 86, 54), vel=4), 5: O(2, 58, su(76, 34, 80, 54))}, vib(9, 38, 45), dly(.26, 3, .45, .45, 2), rev(.28, 3.5), feedback=5)
Z('Square Heart', 5, {1: O(1, 97, su(92, 40, 97, 60)), 2: O(2, 78, su(92, 40, 92, 60)), 3: O(1, 80, su(92, 40, 97, 60), det=6), 4: O(2, 74, su(92, 40, 92, 60))}, vib(7, 38, 45), dly(.22, 3), rev(.22, 2.6), cho(.2), feedback=1)
Z('Sync or Swim', 16, {1: O(1, 97, su(95, 36, 95, 58)), 2: O(2.5, 82, su(95, 26, 78, 58, 78), vel=3), 3: O(1, 78, su(90, 36, 88, 58)), 5: O(5, 66, su(95, 30, 70, 58), vel=3)}, mx(('env','fm',.35), ('wheel','fm',.5)), dly(.22, 3), rev(.2, 2.4), eq(0, .1), fd=1.2, fs=.2, feedback=5)
Z('Hollow Moon Lead', 5, {1: O(1, 97, su(78, 40, 97, 52)), 2: O(2, 70, su(74, 40, 88, 52)), 3: O(3, 74, su(76, 40, 94, 52)), 4: O(2, 60, su(74, 40, 86, 52)), 5: O(1, 82, su(76, 40, 97, 52), det=5)}, vib(8, 36, 45), ens(.3), dly(.24, 3, .5), rev(.36, 5, .8), feedback=1, glide=.09)
Z('Laser Eyes', 51, {1: O(1, 97, su(96, 40, 95, 60)), 2: O(1, 76, su(96, 40, 90, 60)), 3: O(2, 68, su(96, 40, 88, 60)), 4: O(3, 62, su(96, 40, 86, 60)), 5: O(5, 54, su(96, 40, 80, 60))}, uni(2, .28), dly(.2, 3), rev(.2, 2.2), vib(6, 39, 45), feedback=6)
Z('Theremin Tears', 5, {1: O(1, 98, su(58, 40, 98, 50)), 2: O(1, 54, su(56, 40, 90, 50)), 3: O(2, 60, su(56, 40, 94, 50))}, vib(20, 39, 20, 4), rev(.45, 5.5, .85), dly(.16, 5), glide=.16, feedback=0)
Z('Supernova Lead', 53, {1: O(1, 92, su(94, 40, 96, 54), w='saw', pan=-.5), 2: O(1, 92, su(94, 40, 96, 54), w='saw', pan=.5, det=7), 3: O(2, 80, su(94, 40, 95, 54), w='saw', det=-5), 4: O(.5, 84, su(94, 40, 96, 54), w='saw'), 5: O(1, 50, su()), 6: O(2, 46, su())}, uni(3, .4, 1), flt(6500, .1, .1), dly(.2, 3), rev(.28, 3.5), voicemode=0, glide=0, feedback=0)
Z('Broken Hologram', 41, {1: O(1, 97, su(94, 36, 95, 58)), 2: O(1.41, 72, su(94, 32, 80, 58), vel=4), 3: O(1, 68, su(94, 36, 84, 58)), 4: O(3, 56, su(94, 30, 70, 58))}, mx(('lfo2','fm',.14), ('wheel','fm',.5)), vin(.35), dly(.24, 1, .5), rev(.24, 3), lfo2_rate=5.4, feedback=5)
Z('Portamento Prayer', 33, {1: O(1, 96, su(80, 36, 97, 50)), 2: O(1, 70, su(70, 30, 88, 50)), 3: O(1, 92, su(80, 36, 97, 50), det=6), 4: O(1, 66, su(70, 30, 86, 50)), 5: O(2, 74, su(76, 36, 94, 50)), 6: O(1, 58, su(70, 30, 80, 50))}, vib(7, 36, 50), ens(.35), dly(.24, 5, .45), rev(.36, 5), glide=.22, feedback=3)
Z('Eight-Bit Romance', 5, {1: O(1, 97, su(99, 50, 97, 70), w='sqr'), 3: O(2, 70, pl(50, 60, 36, 70), w='sqr')}, vib(8, 40, 35), vin(.7), dly(.22, 2, .4, .4), rev(.14, 1.6), feedback=0, voicemode=1)
Z('Vocal Coil', 33, {1: O(1, 95, su(84, 36, 96, 54)), 2: O(1, 78, su(80, 30, 88, 54), vel=3), 3: O(3, 82, su(82, 36, 94, 54), det=2), 4: O(1, 72, su(78, 30, 86, 54), vel=3), 5: O(5, 66, su(80, 36, 92, 54)), 6: O(1, 62, su(76, 30, 84, 54))}, mx(('wheel','even',.3), ('lfo2','fm',.08)), vib(7, 37, 45), dly(.2, 3), rev(.28, 3.4), feedback=4, lfo2_rate=.5)
Z('Chrome Whip', 16, {1: O(1, 97, su(97, 36, 94, 60)), 2: O(1, 84, su(97, 30, 82, 60, 88), vel=4), 3: O(4, 66, su(97, 34, 70, 60), vel=5), 5: O(2, 72, su(97, 34, 78, 60), vel=3)}, pr1=72, pl4=62, dist=0) if False else None
Z('Chrome Whip', 16, {1: O(1, 97, su(97, 36, 94, 60)), 2: O(1, 84, su(97, 30, 82, 60, 88), vel=4), 3: O(4, 66, su(97, 34, 70, 60), vel=5), 5: O(2, 72, su(97, 34, 78, 60), vel=3)}, pha(.25, .3), dly(.2, 3), rev(.2, 2.4), pr1=72, pl4=62, feedback=6)

# =============================================================================================== SYNTHWAVE
def SW(name, algo, ops, *m, **g): add('Synthwave', name, algo, ops, *m, **g)
def saws(a=90, d=36, s=90, rel=48, w='saw', o4='sqr', det=6):
    return {1: O(1, 92, su(a, d, s, rel), w=w, det=-det, pan=-.4), 2: O(1, 40, su()), 3: O(1, 92, su(a, d, s, rel), w=w, det=det, pan=.4), 4: O(1, 40, su()), 5: O(.5, 86, su(a, d, s, rel), w=o4), 7: O(2, 74, su(a, d, s, rel), w=w, det=3)}
SW('Sunset Boulevard Poly', 33, saws(84, 30, 90, 44), flt(1500, .15, .4, a=.02, d=.9, s=.4, r=.8, drive=.3), ens(.45), dly(.14, 3), rev(.28, 3.2))
SW('Testarossa Stabs', 33, saws(98, 40, 80, 58), flt(2200, .18, .4, d=.35, s=.25, r=.3, drive=.4), cho(.35), rev(.26, 2.4), eq(.05, .1))
SW('VHS Memories', 33, saws(70, 28, 92, 42), flt(1700, .08, .2, a=.2, d=1.5, s=.6), vin(.6), ens(.55, .8, .3), rev(.32, 4), drift=.9)
SW('Arcade Chords', 5, {1: O(1, 95, pl(36, 76, 28, 52)), 2: O(1, 82, pl(42, 64, 30), vel=4), 3: O(2, 86, pl(38, 70, 30, 52), det=4), 4: O(1, 76, pl(46, 56, 32)), 5: O(1, 90, pl(36, 74, 28, 52), det=-5), 6: O(3, 60, pl(52, 40, 36))}, cho(.4), dly(.2, 3, .4), rev(.24, 2.6), feedback=4)
SW('Palm Tree Shadows', 33, pairs(56, 44, ((1,1),(1,1),(2,1),(.5,.5)), (92,92,78,88), (74,72,66,62)), flt(2400, .12, .3, a=.4, d=1.6, s=.45, r=1), uni(2, .3, 1), ens(.4), dly(.16, 3), rev(.32, 4), feedback=5)
SW('Miami Nights Arp', 5, {1: O(1, 97, pl(48, 62, 36, 58)), 2: O(1, 80, pl(56, 46, 38), vel=4), 3: O(2, 84, pl(50, 56, 38, 58), det=5), 4: O(3, 66, pl(60, 34, 42)), 5: O(1, 86, pl(48, 62, 36, 58), det=-5, w='saw')}, flt(2600, .25, .3, d=.22, s=.25), arp(1, 0, 2, .45, 'XxoxXxoxXxoxXxox'), cho(.3), dly(.28, 3, .5), rev(.26, 3), feedback=4)
SW('Grid Runner', 33, saws(99, 44, 74, 62), flt(1200, .3, .45, d=.2, s=.2, r=.15, drive=.5), arp(1, 2, 2, .5, 'X.xxX.xxX.xxX.xo'), dly(.2, 3), rev(.18, 2))
SW('Cassette Futurism', 33, pairs(60, 42, ((1,1),(1,3),(2,1),(1,1)), (92,88,80,86), (74,56,64,66)), vin(.55), cho(.45, .6, .35), dly(.18, 2, .4, .35, 2), rev(.3, 3.6), drift=.8, feedback=4)
SW('Heartbreak Coupe', 5, {1: O(1, 96, pl(28, 76, 20, 44)), 2: O(14, 54, pl(50, 50, 30), vel=5), 3: O(1, 92, sw(54, 24, 90, 40), det=5), 4: O(1, 68, sw(44, 22, 84, 40)), 5: O(1, 90, sw(52, 24, 90, 40), det=-5), 6: O(1, 64, sw(40, 22, 84, 40))}, ens(.5), dly(.16, 3), rev(.36, 5), feedback=3)
SW('Gated Dreams', 33, pairs(70, 46, ((1,1),(1,1),(2,2),(.5,1)), (92,92,80,88), (74,72,64,62)), arp(1, 5, 1, .55, 'XoxXoxXoXoxXoxXx'), flt(3000, .1, .1), uni(2, .3, 1), dly(.16, 3), rev(.34, 4), feedback=4)
SW('Laser Disc', 38, {1: O(1, 86, pl(34, 74, 26, 46), pan=-.5), 2: O(2, 82, pl(36, 70, 27, 46), pan=.5), 3: O(3, 74, pl(38, 64, 28, 46)), 4: O(4, 70, pl(40, 60, 29, 46), pan=-.2), 5: O(6, 60, pl(44, 50, 32, 46)), 8: O(1, 66, pl(44, 60, 28), vel=5)}, cho(.35), dly(.24, 3, .45), rev(.3, 3.6), feedback=5)
SW('Chrome Horizon', 33, saws(64, 26, 94, 40, det=7), flt(2800, .1, .3, a=.9, d=2.5, s=.6, r=1.6, drive=.25), uni(2, .4, 1), ens(.45), rev(.4, 5.5, .85))

# =============================================================================================== DARKWAVE
def DW(name, algo, ops, *m, **g): add('Darkwave', name, algo, ops, *m, **g)
DW('Crypt Choir', 33, pairs(38, 32, ((1,1),(1,3),(2,1),(.5,1)), (90,84,74,90), (72,56,60,64)), flt(1500, .15, .1), ens(.45), rev(.5, 9, 1, .5), feedback=3)
DW('Cold Marble', 33, pairs(48, 40, ((1,1),(1,1),(2,2),(1,2)), (92,92,78,84), (76,74,64,62), w=('sqr','sin','sin','sin')), flt(2100, .1, .1), cho(.5, .5, .35), rev(.34, 4.2), feedback=5)
DW('Black Lace Strings', 45, strops(50, 42, 80, 'saw'), ens(.7, .7, .55), flt(2600, .1), pha(.3, .1), rev(.4, 5.5), feedback=5)
DW('Funeral Organ', 47, {1: O(.5, 90, ON), 2: O(1, 92, ON, w='half'), 3: O(1.5, 74, ON), 4: O(2, 80, ON), 5: O(3, 66, ON), 6: O(1, 80, ON, det=6)}, vin(.4), flt(1900), ens(.4), rev(.5, 8, 1, .5))
DW('Bat Cave Bass', 5, {1: O(1, 97, su(96, 36, 86, 60)), 2: O(1, 82, pl(44, 66, 30), vel=4), 3: O(.5, 95, su(96, 34, 90, 60)), 4: O(1, 70, su(96, 36, 70, 60)), 5: O(1, 88, su(96, 36, 86, 60), det=6), 6: O(2, 66, pl(50, 50, 34))}, flt(1700, .2, .2, d=.3, s=.3, drive=.4), cho(.4, .6, .4), rev(.14, 1.8), voicemode=1, feedback=5)
DW('Nocturne in Ash', 5, {1: O(1, 96, pl(27, 72, 20, 42)), 2: O(3, 60, pl(44, 52, 26), vel=5), 3: O(1, 88, sw(38, 20, 88, 34), det=5), 4: O(1, 62, sw(30, 18, 82, 34)), 5: O(1.5, 72, sw(30, 18, 84, 34)), 6: O(1, 56, sw(24, 16, 80, 34))}, vin(.3), rev(.48, 8, .95, .5), dly(.14, 5, .45, .3), feedback=2)
DW('Wax and Wire', 5, {1: O(1, 97, pl(42, 66, 30, 50)), 2: O(1.41, 74, pl(48, 56, 30), vel=5), 3: O(1, 90, pl(40, 68, 30, 50), det=6), 4: O(1, 76, pl(48, 56, 30)), 5: O(2, 74, pl(46, 54, 32, 50))}, cho(.5, .6, .4), flt(3000, .15, .15), rev(.34, 4), feedback=5)
DW('Cathedral Ruins', 54, {1: O(.5, 94, sw(28, 16, 94, 28)), 2: O(1, 68, sw(20, 14, 88, 28)), 3: O(2.24, 54, sw(16, 12, 84, 28)), 4: O(1, 90, sw(26, 16, 94, 28), det=6, pan=.5), 5: O(1.19, 60, sw(18, 12, 86, 28)), 6: O(1.5, 80, sw(24, 16, 92, 28), pan=-.5), 7: O(1, 60, sw(16, 12, 86, 28)), 8: O(3.3, 46, sw(14, 12, 80, 28))}, flt(1700, .1), rev(.55, 12, 1, .55), feedback=3, drift=.5)
DW('Bone Harpsichord', 33, {1: O(1, 92, pl(32, 74, 24, 56), w='saw'), 2: O(3, 70, pl(40, 58, 28)), 3: O(1, 90, pl(32, 74, 24, 56), w='saw', det=7), 4: O(5, 60, pl(48, 46, 32)), 5: O(.5, 84, pl(30, 74, 22, 56))}, flt(2600, .12, .15), pha(.3, .12), rev(.44, 6, .9, .45), feedback=3)
DW('Vampire Lead', 5, {1: O(1, 97, su(80, 36, 96, 52)), 2: O(1, 80, su(74, 32, 88, 52), vel=4), 3: O(1, 90, su(80, 36, 96, 52), det=7), 4: O(3, 60, su(74, 32, 80, 52)), 5: O(.5, 84, su(80, 36, 96, 52))}, vib(10, 37, 40), flt(2800, .15), ens(.4), dly(.24, 5, .5, .35), rev(.42, 6), voicemode=2, glide=.08, feedback=5)
DW('Leather Sequence', 5, {1: O(1, 97, pl(52, 60, 40, 66)), 2: O(1, 84, pl(58, 46, 42, 66), vel=4), 3: O(.5, 95, pl(50, 64, 38, 66)), 4: O(1, 72, pl(58, 40, 42)), 5: O(1, 84, pl(52, 58, 40, 66), det=7, w='sqr')}, flt(1300, .3, .35, d=.16, s=.15, r=.1, drive=.55), arp(1, 0, 1, .5, 'X.xxX.x.X.xxX.xX'), dly(.12, 2, .3, .3), voicemode=0, feedback=5)
DW('Suburban Ghosts', 33, pairs(42, 34, ((1,1),(1,2),(2,1),(1,1)), (92,88,74,90), (68,62,58,64)), vin(.5), pha(.35, .1, .7), ens(.4), rev(.44, 6.5, .9, .5), drift=.8, feedback=3)

# =============================================================================================== CYBERWAVE
def CW(name, algo, ops, *m, **g): add('Cyberwave', name, algo, ops, *m, **g)
CW('Mainframe Dawn', 53, {1: O(1, 90, sw(44, 20, 93, 38), pan=-.6), 2: O(2, 84, sw(42, 20, 92, 38), pan=.6, det=3), 3: O(1, 88, sw(40, 20, 93, 38), det=-6), 4: O(4, 66, sw(36, 20, 88, 38)), 5: O(1, 66, sw(30, 16, 86, 38)), 6: O(3, 56, sw(26, 16, 84, 38)), 7: O(2, 60, sw(28, 16, 84, 38)), 8: O(7, 44, sw(22, 16, 80, 38))}, mx(('lfo2','odd',.2), ('wheel','fm',.4), ('lfo1','fm',.06)), dly(.16, 1, .45), rev(.4, 5.5, .85, .25, .15), lfo_rate=50, lfo_wave=5, lfo2_rate=.2, feedback=3)
CW('Neural Pluck', 34, {1: O(1, 96, pl(46, 62, 34, 50)), 2: O(3, 72, pl(56, 46, 36), vel=5), 3: O(1.5, 62, pl(60, 34, 40), vel=4), 4: O(7, 52, pl(66, 20, 46)), 5: O(2, 86, pl(48, 58, 34, 50), det=4), 6: O(5, 62, pl(58, 40, 38), vel=5), 7: O(2, 54, pl(60, 30, 40))}, dly(.28, 1, .5, .6), rev(.32, 4, .8, .25), feedback=3)
CW('Ghost in the Router', 56, {1: O(1, 92, sw(40, 20, 90, 34), pan=-.5), 2: O(1, 92, sw(38, 20, 90, 34), pan=.5, det=6), 3: O(1.41, 62, sw(26, 16, 82, 34)), 4: O(2.82, 56, sw(24, 16, 80, 34)), 5: O(1, 60, sw(22, 16, 80, 34)), 6: O(3, 54, sw(20, 14, 80, 34)), 7: O(5, 58, sw(24, 16, 80, 34)), 8: O(1, 50, sw(20, 14, 80, 34))}, mx(('lfo1','fm',.16), ('lfo2','pan',.3), ('wheel','fm',.4)), rev(.42, 6, .9, .3), dly(.16, 1, .5), lfo_rate=46, lfo_wave=5, lfo2_rate=.4, feedback=4)
CW('Holo Billboard', 38, {1: O(1, 84, su(86, 34, 90, 44), pan=-.5), 2: O(2, 82, su(86, 32, 88, 44), pan=.5), 3: O(3, 76, su(86, 30, 84, 44)), 4: O(4, 70, su(86, 30, 82, 44), pan=-.3), 5: O(5, 64, su(86, 30, 80, 44), pan=.3), 6: O(7, 58, su(86, 28, 76, 44)), 7: O(.5, 80, su(86, 34, 92, 44)), 8: O(1, 64, su(80, 28, 80, 44, 90), vel=5)}, uni(2, .22, 1), dly(.2, 3), rev(.32, 3.8), feedback=5)
CW('Chrome Synapse', 34, {1: O(1, 95, su(95, 34, 88, 54)), 2: O(2, 78, su(95, 30, 76, 54), vel=4), 3: O(1, 66, su(95, 30, 74, 54)), 4: O(5, 54, pl(50, 50, 34)), 5: O(1, 92, su(95, 34, 88, 54), det=7), 6: O(3, 72, su(95, 30, 72, 54), vel=4), 7: O(1, 60, su(95, 30, 70, 54))}, flt(4200, .12, .2, d=.5, s=.4, drive=.45), fla(.3, .5, .12), dly(.18, 3), rev(.22, 2.6), feedback=6)
CW('Zero Day Bass', 46, {1: O(1, 97, su(99, 36, 90, 62)), 2: O(1, 84, su(99, 34, 80, 62), vel=4), 3: O(2, 72, su(99, 34, 76, 62)), 4: O(7, 60, pl(56, 40, 40), vel=5), 5: O(.5, 97, su(99, 36, 94, 62)), 6: O(1, 72, su(99, 34, 78, 62)), 8: O(3, 56, pl(56, 40, 40))}, flt(2400, .2, .25, d=.25, s=.35, drive=.7), mx(('lfo2','fm',.1), ('wheel','fm',.5)), eq(.12), voicemode=1, lfo2_rate=.7, feedback=6)
CW('Binary Rainfall', 38, {1: O(2, 82, pl(50, 54, 38, 48), pan=-.7), 2: O(3, 80, pl(52, 50, 38, 48), pan=.7), 3: O(5, 72, pl(54, 46, 40, 48), pan=-.3), 4: O(7, 66, pl(56, 40, 42, 48), pan=.3), 5: O(1, 84, pl(48, 58, 36, 48)), 8: O(3.5, 58, pl(58, 40, 38), vel=5)}, arp(1, 4, 3, .4, 'XxoxxoXxoxXxoxxo'), dly(.32, 1, .55, .65), rev(.36, 4.5, .85, .2), feedback=2)
CW('Synthetic Skin', 33, pairs(46, 38, ((1,1),(1,5),(2,3),(1,1)), (92,86,76,88), (74,50,52,68)), pha(.3, .12), ens(.35), rev(.36, 4.8), feedback=4)
CW('Overclocked Lead', 52, {1: O(1, 97, su(97, 36, 95, 58)), 2: O(1, 82, su(97, 32, 86, 58), vel=3), 3: O(2, 68, su(97, 32, 80, 58)), 4: O(1, 58, su(97, 32, 80, 58)), 5: O(1, 90, su(97, 36, 95, 58), det=7), 6: O(2, 70, su(97, 32, 82, 58)), 7: O(2, 76, su(97, 36, 94, 58), det=-6), 8: O(1, 58, su(97, 32, 80, 58))}, uni(2, .3, .9), flt(5200, .1, .1, drive=.4), dly(.22, 3), rev(.22, 2.6), vib(6, 39, 45), voicemode=2, glide=.04, feedback=5)
CW('Drone Traffic', 42, {1: O(1, 95, sw(36, 18, 94, 32)), 2: O(1, 72, sw(26, 14, 88, 32)), 3: O(1.5, 66, sw(24, 14, 86, 32)), 4: O(3, 54, sw(20, 14, 84, 32)), 5: O(.5, 58, sw(22, 14, 86, 32)), 6: O(7, 46, sw(18, 12, 80, 32)), 7: O(1, 54, sw(20, 12, 84, 32)), 8: O(11, 40, sw(16, 12, 78, 32))}, mx(('lfo2','pan',.4), ('lfo2','pitch',.06), ('wheel','fm',.4)), flt(3000, .1), rev(.42, 6, .9), lfo2_rate=.14, feedback=5)
CW('Encrypted Bells', 54, {1: O(1, 94, pl(34, 66, 24, 40)), 2: O(3.14, 66, pl(44, 56, 28), vel=5), 3: O(7.07, 54, pl(54, 40, 32)), 4: O(2, 84, pl(36, 62, 26, 40), det=5, pan=.5), 5: O(5.66, 58, pl(48, 50, 30), vel=5), 6: O(4, 74, pl(40, 56, 28, 40), pan=-.5), 7: O(1.41, 58, pl(48, 44, 30)), 8: O(9, 44, pl(60, 30, 38))}, fla(.25), dly(.26, 1, .5), rev(.36, 5, .85, .2, .1), feedback=2)
CW('Terminal Velocity', 33, saws(99, 42, 78, 60, det=7), flt(1600, .35, .45, d=.25, s=.2, r=.2, drive=.6), arp(1, 3, 2, .5, 'XxXoxXxoXxXoxXxo'), dly(.22, 1, .45), rev(.2, 2.2), vin(.2))

# =============================================================================================== CINEMATIC
def C(name, algo, ops, *m, **g): add('Cinematic', name, algo, ops, *m, **{**dict(drift=.4), **g})
C('Opening Titles', 33, pairs(24, 28, ((1,1),(1,1),(.5,1),(2,1)), (92,92,92,78), (82,80,72,68), ma=-10), flt(1200, .15, .45, a=3.5, d=5, s=.7, r=3, drive=.25), uni(3, .35, 1), rev(.45, 8, .95, .35, .1), feedback=5)
C('Event Horizon', 41, {1: O(.5, 98, sw(26, 14, 95, 26)), 2: O(.5, 78, sw(14, 10, 92, 26)), 3: O(1, 68, sw(12, 10, 90, 26)), 4: O(1.5, 60, sw(10, 10, 88, 26)), 5: O(.5, 56, sw(10, 10, 88, 26)), 6: O(3, 50, sw(10, 10, 84, 26))}, uni(3, .3, 1), flt(1600, .15), rev(.5, 12, 1, .5), mx(('lfo2','fm',.18), ('wheel','fm',.5)), lfo2_rate=.08, feedback=4)
C('Rain-Soaked Rooftop', 5, {1: O(1, 95, pl(26, 74, 18, 34)), 2: O(3.5, 58, pl(40, 56, 24), vel=5), 3: O(1, 92, sw(28, 16, 92, 28), det=5, pan=.5), 4: O(1, 66, sw(20, 14, 86, 28)), 5: O(2, 80, sw(26, 16, 90, 28), det=-5, pan=-.5), 6: O(1, 60, sw(18, 14, 84, 28))}, ens(.4), dly(.22, 5, .5, .4), rev(.52, 9, .95, .3, .22), feedback=3)
C('Tears in Neon Rain', 22, {1: O(1, 95, su(50, 30, 96, 40), vel=2), 2: O(1, 78, su(44, 26, 88, 40, 95), vel=4), 3: O(1, 92, su(48, 30, 96, 40), det=-4), 4: O(1, 92, su(49, 30, 96, 40), det=4), 5: O(.5, 86, su(50, 30, 96, 40)), 6: O(1, 80, su(42, 26, 88, 40, 95), vel=4)}, flt(1100, .25, .5, a=.6, d=2.4, s=.5, r=1.5, drive=.3), uni(2, .3, 1), vib(6, 35, 50), ens(.35), dly(.18, 5, .45), rev(.5, 9, 1, .35, .12), glide=.06, feedback=6)
C('Slow Motion Glass', 54, {1: O(2, 86, pl(22, 80, 14, 28, 60)), 2: O(3.99, 54, pl(26, 66, 16, 28, 60)), 3: O(7, 44, pl(30, 50, 18)), 4: O(3, 78, pl(22, 76, 14, 28, 54), pan=.6), 5: O(5.01, 50, pl(26, 60, 16)), 6: O(1, 90, sw(26, 16, 92, 28), pan=-.3), 7: O(1, 58, sw(18, 14, 84, 28)), 8: O(9, 40, sw(16, 12, 74, 28))}, rev(.55, 11, 1, .15, .35), dly(.18, 5, .55, .6), feedback=1)
C('The Last Transmission', 56, {1: O(1, 92, sw(30, 16, 92, 28), pan=-.4), 2: O(1.5, 84, sw(26, 16, 90, 28), pan=.4), 3: O(1, 68, sw(18, 12, 86, 28)), 4: O(2.01, 62, sw(16, 12, 84, 28)), 5: O(3, 58, sw(14, 12, 82, 28)), 6: O(1, 56, sw(14, 12, 82, 28)), 7: O(6.7, 60, sw(20, 14, 78, 28), pan=.7), 8: O(11.3, 66, sw(20, 14, 82, 28))}, vin(.6), mx(('lfo1','fm',.12), ('lfo2','pan',.3), ('wheel','fm',.4)), rev(.5, 9, .95, .4), lfo_rate=30, lfo_wave=5, lfo2_rate=.13, feedback=5)
C('Tension Bed', 53, {1: O(.5, 94, sw(24, 14, 94, 28)), 2: O(1, 88, sw(22, 14, 92, 28), pan=.5, det=7), 3: O(1.06, 78, sw(18, 12, 90, 28), pan=-.5), 4: O(2.12, 66, sw(16, 12, 88, 28)), 5: O(1, 64, sw(14, 10, 88, 28)), 6: O(1.41, 60, sw(12, 10, 88, 28)), 7: O(2, 56, sw(12, 10, 86, 28)), 8: O(3, 50, sw(10, 10, 84, 28))}, flt(1500, .15), mx(('lfo2','fm',.2), ('wheel','fm',.5)), rev(.48, 9, 1, .5), lfo2_rate=.1, feedback=4)
C('Weightless', 33, pairs(26, 26, ((1,1),(1,2),(2,1),(3,1)), (92,90,78,66), (60,52,52,44)), ens(.4, .7, .2), rev(.6, 14, 1, .25, .4), feedback=0)
C('Monolith Brass', 22, {1: O(.5, 96, su(56, 30, 95, 40), vel=2), 2: O(.5, 88, su(48, 24, 86, 40, 95), vel=4), 3: O(1, 90, su(54, 30, 95, 40), det=-5), 4: O(1, 90, su(55, 30, 95, 40), det=5), 5: O(.5, 92, su(54, 30, 95, 40), det=3), 6: O(.5, 88, su(46, 24, 86, 40, 95), vel=4)}, uni(3, .3, 1), flt(3200, .1, .1, drive=.5), rev(.45, 7, 1, .45), eq(.15), feedback=7)
C('Snowfall on Tokyo', 38, {1: O(1, 84, sw(30, 16, 92, 28), pan=-.4), 2: O(2, 80, pl(28, 72, 20, 32), pan=.5), 3: O(4, 74, pl(32, 62, 22, 34), pan=-.6), 4: O(5, 66, pl(34, 58, 24, 34), pan=.3), 5: O(8, 58, pl(38, 50, 26, 36), pan=.7), 6: O(1, 84, sw(28, 16, 92, 28), det=6, pan=.4), 7: O(.5, 80, sw(30, 16, 94, 28)), 8: O(2, 48, sw(24, 14, 78, 28))}, dly(.26, 3, .55, .55), rev(.54, 10, 1, .2, .35), feedback=1)
C('Heart of the Reactor', 34, {1: O(.5, 97, sw(40, 18, 95, 32)), 2: O(.5, 82, sw(28, 14, 90, 32)), 3: O(1.5, 66, sw(22, 12, 86, 32)), 4: O(5, 52, sw(18, 12, 82, 32)), 5: O(.5, 95, sw(38, 18, 95, 32), det=6), 6: O(1, 76, sw(26, 14, 88, 32)), 7: O(2, 62, sw(20, 12, 86, 32)), 8: O(1, 56, sw(18, 12, 84, 32))}, mx(('lfo1','fm',.25), ('wheel','fm',.5)), flt(2200, .15, 0, drive=.5), rev(.36, 6, .95), eq(.1), lfo_rate=22, lfo_wave=4, feedback=5)
C('Memory of Water', 5, {1: O(1, 94, sw(34, 18, 92, 30)), 2: O(2, 56, sw(26, 16, 80, 30)), 3: O(1.5, 80, sw(30, 18, 90, 30), pan=.5), 4: O(1, 54, sw(24, 16, 80, 30)), 5: O(2, 80, sw(30, 18, 90, 30), det=6, pan=-.5), 6: O(4, 46, sw(24, 16, 74, 30))}, mx(('lfo1','pitch',.05), ('lfo2','vol',.08), ('wheel','fm',.3)), flt(3200), pha(.35, .07, .7), rev(.52, 10, 1, .35, .25), lfo_rate=18, lfo2_rate=.23, feedback=1)

# =============================================================================================== ATMOSPHERES & FX
def A(name, algo, ops, *m, **g): add('Atmospheres & FX', name, algo, ops, *m, **{**dict(drift=.5), **g})
A('City at a Distance', 56, {1: O(.5, 90, sw(24, 12, 92, 26)), 2: O(1.01, 82, sw(22, 12, 90, 26), pan=.6), 3: O(.75, 76, sw(12, 10, 88, 26)), 4: O(1.5, 70, sw(12, 10, 88, 26)), 5: O(13.7, 72, sw(12, 10, 88, 26)), 6: O(1, 60, sw(12, 10, 86, 26)), 7: O(5.33, 62, sw(16, 12, 84, 26), pan=-.7), 8: O(17.1, 74, sw(14, 10, 88, 26))}, flt(1500, .15), mx(('lfo2','cut',.2), ('lfo2','pan',.35), ('wheel','fm',.4)), rev(.55, 12, 1, .5), lfo2_rate=.06, feedback=7)
A('Radio Between Stations', 41, {1: O(1, 90, su(80, 30, 95, 44)), 2: O(3.7, 74, su(80, 30, 92, 44)), 3: O(11.3, 80, su()), 4: O(7.1, 84, su())}, mx(('lfo1','fm',.3), ('lfo1','cut',.25), ('wheel','cut',.5)), flt(2400, .4, 0, typ=3), vin(.7), dly(.2, 1, .5), rev(.36, 5), lfo_rate=48, lfo_wave=5, feedback=7)
A('Descending Airlock', 34, {1: O(1, 94, sw(60, 16, 0, 30)), 2: O(1.5, 78, sw(50, 14, 0, 30)), 3: O(4, 64, sw(50, 14, 0, 30)), 5: O(.5, 92, sw(56, 16, 0, 30)), 6: O(2.7, 72, sw(50, 14, 0, 30))}, rev(.5, 9, 1, .4), dly(.2, 3, .5), pr1=99, pr2=20, pr3=12, pl1=72, pl2=40, pl3=10, pl4=50, feedback=5)
A('Rising Signal', 34, {1: O(1, 94, sw(22, 10, 95, 40)), 2: O(1, 82, sw(12, 8, 95, 40)), 3: O(2, 70, sw(10, 8, 95, 40)), 5: O(1, 92, sw(22, 10, 95, 40), det=7), 6: O(3, 74, sw(10, 8, 95, 40))}, uni(3, .4, 1), rev(.45, 7, .95), flt(600, .3, .65, a=6, d=4, s=1), pr1=8, pl4=30, pl1=62, pl2=62, pl3=62, feedback=5)
A('Insects of Neon', 53, {1: O(5.1, 78, su(60, 30, 90, 40), pan=-.8), 2: O(6.7, 76, su(60, 30, 90, 40), pan=.8), 3: O(9.3, 72, su(60, 30, 90, 40), pan=-.3), 4: O(11.9, 68, su(60, 30, 90, 40), pan=.3), 5: O(3, 66, su()), 6: O(13, 62, su()), 7: O(7, 60, su()), 8: O(2, 64, su())}, mx(('lfo1','fm',.4), ('lfo2','odd',.5), ('lfo2','even',-.5)), dly(.24, 1, .55, .7), rev(.4, 5), lfo_rate=66, lfo_wave=5, lfo2_rate=7, feedback=4, transpose=-12)
A('Engine Room Hum', 55, {1: O(.5, 96, sw(34, 14, 95, 30)), 2: O(.51, 76, sw(28, 12, 92, 30)), 3: O(1.02, 66, sw(24, 12, 90, 30)), 4: O(.5, 92, sw(32, 14, 95, 30), det=7), 5: O(1.5, 68, sw(24, 12, 90, 30)), 6: O(9.7, 62, sw(20, 10, 88, 30)), 7: O(3.01, 56, sw(20, 10, 86, 30)), 8: O(1, 50, sw(20, 10, 84, 30))}, flt(900, .1, 0, drive=.4), rev(.35, 6, 1, .55), mx(('lfo2','fm',.12), ('wheel','cut',.5)), lfo2_rate=2.2, feedback=5, transpose=-12)
A('Starfield Drift', 38, {1: O(3, 74, pl(24, 74, 14, 26, 50), pan=-.8), 2: O(5, 72, pl(26, 70, 14, 26, 46), pan=.8), 3: O(8, 66, pl(28, 66, 16, 28, 42), pan=-.4), 4: O(12, 60, pl(30, 60, 18, 30, 40), pan=.5), 5: O(1, 82, sw(24, 14, 90, 26)), 6: O(2, 76, sw(20, 12, 88, 26), det=7), 8: O(2.41, 46, sw(20, 12, 76, 26))}, dly(.28, 5, .6, .6), rev(.6, 14, 1, .15, .45), feedback=1)
A('Metal Lullaby', 42, {1: O(1, 92, pl(26, 76, 16, 30, 70)), 2: O(1.41, 68, pl(24, 70, 14, 30, 60)), 3: O(3.73, 60, pl(26, 64, 16)), 4: O(5.19, 52, pl(30, 50, 18)), 6: O(2.09, 54, pl(28, 56, 16))}, vin(.3), dly(.22, 3, .5, .45), rev(.5, 9, 1, .35, .15), feedback=2)
A('Dial-Up Seance', 52, {1: O(1, 86, su(90, 40, 92, 50)), 2: O(5.3, 84, su()), 3: O(2, 76, su()), 4: O(13, 74, su()), 5: O(3.1, 76, su(90, 40, 90, 50), pan=.6), 6: O(7, 80, su()), 7: O(2.2, 74, su(90, 40, 90, 50), pan=-.6), 8: O(9.1, 76, su())}, mx(('lfo1','pitch',.25), ('lfo1','fm',.3), ('wheel','fm',.4)), vin(.6), dly(.2, 1, .5), rev(.4, 6), lfo_rate=58, lfo_wave=5, feedback=6)

# =============================================================================================== ARPS & SEQUENCES
def Q(name, algo, ops, *m, **g): add('Arps & Sequences', name, algo, ops, *m, **g)
def seqops(r2=1, m=78, w='sin', sub=True):
    o = {1: O(1, 97, pl(50, 60, 38, 60), w=w), 2: O(r2, m, pl(58, 44, 40), vel=5), 3: O(2, 82, pl(52, 54, 40, 60), det=5), 4: O(1, 70, pl(60, 36, 42), vel=4), 5: O(1, 88, pl(50, 58, 38, 60), det=-5, w=w)}
    if sub: o[6] = O(3, 58, pl(62, 26, 44), vel=5)
    return o
Q('Berlin at 3AM', 5, seqops(1, 80), arp(1, 0, 2, .45, 'XoxoXoxxXoxoXxox'), flt(1400, .3, .35, d=.2, s=.2), dly(.26, 3, .5), rev(.28, 3.5), feedback=4)
Q('Crystal Sequencer', 5, seqops(3.5, 66), arp(1, 2, 3, .4), dly(.3, 1, .5, .6), rev(.36, 5, .85, .2, .1), feedback=1)
Q('Pulse Dial', 5, seqops(2, 78, 'sqr'), arp(1, 0, 1, .35, 'XX.XX.XXoXX.XX.X'), cho(.3), dly(.22, 3), rev(.2, 2.4), feedback=2)
Q('Moonbase Polyrhythm', 5, seqops(5, 64), arp(1, 3, 2, .5, 'X..x..X..x..X...', n=12), dly(.3, 1, .5), rev(.34, 4.5), feedback=2)
Q('Marble Run', 5, {1: O(1, 96, pl(44, 56, 34, 48)), 2: O(4, 64, pl(60, 24, 44), vel=5), 3: O(3, 78, pl(50, 46, 36, 48)), 4: O(1, 50, pl(56, 30, 40))}, arp(2, 4, 2, .5), dly(.26, 3, .45), rev(.3, 3.5), feedback=0)
Q('Slow Escalator', 33, pairs(60, 40, ((1,1),(1,2),(2,1),(1,1)), (92,88,80,86), (72,60,62,60)), arp(3, 2, 2, .9), ens(.4), dly(.2, 5, .5), rev(.42, 6, .9, .3, .15), feedback=3)
Q('Hex Editor', 34, {1: O(1, 96, pl(54, 54, 42, 64)), 2: O(3, 76, pl(60, 40, 44), vel=5), 3: O(1.41, 64, pl(62, 30, 46)), 5: O(2, 84, pl(56, 48, 42, 64), pan=.4), 6: O(7, 60, pl(64, 24, 48), vel=5)}, arp(1, 4, 2, .3, 'XoXxoXoxXoXxoXxo'), vin(.35), dly(.26, 1, .5), rev(.24, 3), feedback=4)
Q('Trance Gate Choir', 33, pairs(72, 50, ((1,1),(3,1),(5,1),(1,1)), (92,82,66,86), (70,70,60,56)), arp(1, 5, 1, .6, 'X.xX.xX.X.xX.xXx'), ens(.35), dly(.18, 3), rev(.38, 5), feedback=2)
Q('Night Bus Loop', 5, seqops(1, 74, 'saw'), arp(1, 1, 2, .5, 'x.xoX.xox.xoX.xx', swing=.3), flt(1800, .2, .3, d=.25, s=.2), vin(.4), dly(.2, 2, .4, .4, 2), rev(.24, 3), feedback=2)
Q('Quarter Moon Chords', 5, {1: O(1, 95, pl(34, 72, 26, 46)), 2: O(1, 74, pl(40, 60, 28), vel=4), 3: O(1, 90, pl(34, 72, 26, 46), det=5), 4: O(3, 56, pl(48, 40, 32)), 5: O(2, 80, pl(36, 66, 27, 46), det=-4)}, arp(5, 5, 1, .8), ens(.4), dly(.3, 3, .5), rev(.36, 5), feedback=2)
P[:] = [p for p in P if p]
