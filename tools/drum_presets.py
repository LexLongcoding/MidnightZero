# Midnight Zero factory drum voices and kits. Copyright (C) 2026 LexLongcoding, AGPL-3.0-or-later.
MODEL = dict(kick=0, snare=1, clap=2, hat=3, cym=4, tom=5, block=6, bell=7, shaker=8, zap=9, glass=10)
FIELDS = ['model', 'tune', 'decay', 'sweep', 'stime', 'fm', 'ratio', 'noise', 'tone', 'drive']
VOICES = []
def group(cat, model, text):
    for line in text.strip().splitlines():
        name, vals = line.split(':'); v = vals.split(); m = model
        if v[0] in MODEL: m = v.pop(0)
        assert len(v) == 9, line
        VOICES.append((name.strip(), cat, [MODEL[m]] + [float(x) for x in v]))
#            tune decay sweep stime  fm  ratio noise tone drive
group('Kicks', 'kick', '''
Analog Boom:        0  .80 .38 .030 .10 1.00 .10 .30 .10
Eight-Oh Long:     -1 1.60 .34 .032 .04 1.00 .06 .20 .06
Eight-Oh Short:     1  .42 .36 .028 .06 1.00 .10 .30 .08
Nine-Oh Punch:      2  .40 .62 .036 .14 1.00 .34 .55 .22
Nine-Oh Hard:       3  .34 .70 .030 .22 1.50 .45 .70 .42
Digital Eighties:   4  .30 .48 .022 .42 1.41 .40 .65 .14
Gated Arena:        1  .36 .55 .045 .30  .50 .50 .55 .30
Lindrive Tight:     5  .19 .42 .020 .26 2.00 .42 .60 .16
Velvet Thud:       -2  .34 .30 .026 .06 1.00 .05 .20 .04
Midnight Floor:    -1  .55 .50 .034 .12 1.00 .18 .35 .20
Warehouse Weight:  -3  .70 .58 .040 .20 1.00 .22 .40 .48
Techno Piston:      0  .38 .66 .026 .18 2.00 .30 .60 .55
Concrete Techno:   -2  .48 .72 .030 .34 1.50 .26 .50 .75
Cyber Kick:         2  .32 .80 .018 .60 2.76 .30 .75 .50
Neon Click:         3  .26 .74 .014 .18 3.00 .60 .85 .20
Dark Pulse:        -4  .60 .44 .050 .26  .50 .10 .25 .35
Coldwave Thump:     1  .28 .40 .030 .32 1.41 .24 .45 .20
Tape Kick:         -1  .36 .34 .038 .10 1.00 .14 .25 .38
Sub Drop:          -6 2.60 .48 .120 .05 1.00 .04 .20 .10
Cinematic Impact:  -8 3.20 .62 .090 .45  .50 .55 .35 .60
Industrial Slam:   -1  .42 .78 .022 .80 1.83 .70 .70 .85
Synthwave Kick:     2  .33 .58 .032 .20 1.00 .42 .60 .26
House Heart:        1  .36 .52 .034 .10 1.00 .30 .50 .18
Lo-Fi Knock:        3  .20 .36 .022 .24 1.50 .30 .30 .50
Broken Beat Kick:   4  .24 .60 .018 .36 2.50 .36 .55 .34
Trap Glide:        -5 1.90 .56 .055 .06 1.00 .24 .40 .28
Rubber Kick:        0  .40 .86 .070 .14 1.00 .08 .35 .12
Wooden Heart:       6  .16 .30 .016 .34 1.41 .22 .50 .08''')
group('Snares', 'snare', '''
Analog Snap:        0  .16 .30 .020 .10 1.00 .55 .55 .08
Eight-Oh Snare:     1  .14 .14 .016 .04 1.00 .50 .62 .04
Nine-Oh Snare:      2  .22 .40 .022 .12 1.00 .70 .68 .12
Gated Eighties:    -2  .38 .42 .030 .30 1.20 .85 .55 .30
Digital Crack:      3  .16 .50 .014 .55 1.50 .60 .75 .20
Arena Gate:        -3  .46 .36 .034 .40  .90 .95 .60 .36
Velvet Brush:       2  .12 .10 .020 .05 1.00 .80 .40 .02
Neon Snare:         1  .24 .44 .024 .26 1.41 .76 .70 .22
Cyber Snare:        4  .20 .72 .016 .80 2.30 .66 .82 .45
Dark Room:         -4  .28 .34 .030 .22  .80 .70 .38 .25
Coldwave Slap:      2  .18 .46 .018 .45 1.83 .72 .62 .26
Industrial Plate:  -1  .34 .60 .022 .95 2.76 .70 .66 .70
Rimshot Alley:      6  .11 .30 .010 .36 1.70 .42 .72 .16
Lo-Fi Paper:        0  .13 .22 .018 .16 1.20 .74 .32 .40
Trap Crisp:         5  .15 .52 .012 .14 1.00 .82 .88 .18
Tight Funk:         4  .10 .34 .012 .20 1.30 .60 .66 .10
Fat Backbeat:      -5  .30 .40 .036 .18  .70 .66 .48 .28
Noise Blade:        3  .20 .10 .010 .30 3.00 1.0 .90 .30
Static Snare:       0  .26 .62 .020 .70 4.10 .90 .74 .38
Ghost Snare:       -2  .20 .16 .024 .10 1.00 .60 .30 .02
Laser Snare:        6  .22 .95 .040 .50 1.60 .50 .72 .24
Synthwave Snare:   -1  .32 .38 .028 .24 1.10 .88 .64 .24
Shibuya Snare:      5  .19 .56 .015 .42 2.00 .70 .80 .16
Marble Snare:       7  .17 .20 .012 .62 3.51 .46 .68 .10''')
group('Claps', 'clap', '''
Analog Clap:        0  .20 .30 .020 .10 1.00 .70 .55 .10
Nine-Oh Clap:       2  .26 .20 .016 .08 1.00 .80 .65 .14
Neon Clap:          3  .30 .10 .030 .20 1.20 .70 .72 .16
Wide Hands:        -2  .36 .05 .060 .10  .90 .80 .55 .08
Tight Snap:         8  .08 .60 .006 .20 1.50 .60 .80 .10
Digital Clap:       5  .16 .30 .018 .70 1.70 .50 .78 .24
Dungeon Clap:      -6  .44 .10 .050 .30  .70 .76 .38 .30
Gated Applause:     0  .52 .02 .110 .14 1.00 .90 .60 .20
Lo-Fi Clap:        -1  .15 .40 .024 .16 1.00 .64 .32 .46
Cyber Clap:         6  .22 .50 .012 .95 2.40 .60 .85 .50''')
group('Rims & Wood', 'block', '''
Classic Rim:        0  .045 .10 .006 .30 1.00 .35 .55 .10
Eight-Oh Rim:       7  .030 .05 .004 .12 1.00 .20 .60 .06
Side Stick:        -5  .060 .14 .008 .40 1.20 .50 .50 .08
Hardwood Clave:    16  .055 .02 .004 .05 1.00 .05 .60 .02
Eight-Oh Clave:    19  .040 .00 .004 .02 1.00 .02 .55 .02
Temple Block:      -4  .110 .16 .010 .22 1.00 .10 .45 .04
Low Block:        -12  .140 .20 .014 .20 1.00 .12 .40 .06
Metal Tick:        12  .035 .10 .004 .80 2.70 .30 .75 .12
Digital Knock:      2  .070 .60 .012 .70 1.90 .30 .60 .24
Bone Tap:           9  .050 .30 .008 .50 3.30 .20 .55 .10
Relay Click:       22  .018 .40 .003 .60 4.00 .60 .80 .20
Neon Rim:           4  .080 .28 .008 .46 1.60 .40 .65 .14''')
group('Closed Hats', 'hat', '''
Analog Tick:        0  .045 .20 .010 .10 1.00 .25 .55 .04
Eight-Oh Hat:       2  .040 .10 .010 .02 1.00 .10 .60 .02
Nine-Oh Hat:       -2  .060 .30 .010 .30 1.20 .50 .62 .08
Digital Hat:        5  .050 .30 .010 .60 1.60 .30 .70 .10
Silk Hat:           4  .035 .05 .010 .16 1.00 .55 .50 .00
Chrome Hat:         7  .055 .40 .010 .85 2.30 .10 .72 .12
Cyber Hat:         10  .040 .70 .010 1.0 3.10 .20 .82 .30
Dark Hat:          -7  .065 .20 .010 .40  .90 .40 .30 .10
Lo-Fi Hat:         -4  .050 .20 .010 .24 1.10 .60 .28 .40
Razor Hat:         12  .028 .60 .010 .50 1.90 .30 .92 .16
Tape Hat:          -3  .055 .10 .010 .14 1.00 .70 .38 .14
Neon Hat:           3  .048 .36 .010 .45 1.41 .35 .66 .08
Trap Hat:           8  .032 .40 .010 .20 1.30 .40 .84 .08
Iron Hat:          -9  .080 .50 .010 .95 1.77 .15 .48 .34''')
group('Open Hats', 'hat', '''
Analog Open:        0  .42 .06 .010 .10 1.00 .25 .55 .04
Eight-Oh Open:      2  .55 .04 .010 .02 1.00 .10 .60 .02
Nine-Oh Open:      -2  .48 .10 .010 .30 1.20 .50 .62 .08
Digital Open:       5  .40 .10 .010 .60 1.60 .30 .70 .10
Silk Open:          4  .30 .02 .010 .16 1.00 .55 .50 .00
Chrome Open:        7  .52 .16 .010 .85 2.30 .10 .72 .12
Cyber Open:        10  .36 .30 .010 1.0 3.10 .20 .82 .30
Dark Open:         -7  .60 .06 .010 .40  .90 .40 .30 .10
Lo-Fi Open:        -4  .34 .06 .010 .24 1.10 .60 .28 .40
Neon Open:          3  .46 .12 .010 .45 1.41 .35 .66 .08
Iron Open:         -9  .70 .20 .010 .95 1.77 .15 .48 .34
Washed Open:       -1  .90 .02 .010 .36 1.30 .60 .54 .04''')
group('Cymbals', 'cym', '''
Analog Crash:       0 1.70 .30 .080 .10 1.00 .40 .55 .04
Nine-Oh Crash:      3 1.90 .40 .080 .30 1.20 .55 .60 .08
Digital Crash:      6 1.60 .50 .060 .75 1.70 .30 .70 .12
Slow Wash:         -3 3.40 .02 .200 .40 1.10 .60 .50 .02
Dark Crash:        -8 2.60 .30 .100 .50  .90 .45 .30 .16
Chrome Splash:     12  .70 .50 .040 .80 2.20 .20 .75 .10
Cyber Crash:        9 1.40 .70 .050 1.0 3.00 .30 .82 .36
Trash China:       -5 1.10 .60 .040 .95 1.50 .50 .50 .55
Neon Crash:         4 2.20 .34 .080 .52 1.41 .40 .66 .06
Ride Ping:          7 1.10 .80 .030 .26 1.00 .04 .62 .02
Nine-Oh Ride:       4 1.30 .60 .030 .34 1.20 .10 .64 .06
Digital Ride:      10 1.00 .90 .024 .70 1.90 .04 .70 .06
Dark Ride:         -4 1.80 .50 .040 .44  .90 .12 .40 .08
Bell Ride:         14 1.40 .95 .020 .50 2.00 .00 .58 .04
Iron Ride:         -8 1.50 .70 .030 .95 1.77 .10 .52 .30''')
group('Toms', 'tom', '''
Analog Tom:         0  .34 .40 .050 .06 1.00 .12 .45 .06
Eight-Oh Tom:      -2  .46 .24 .040 .02 1.00 .06 .35 .02
Nine-Oh Tom:        0  .40 .52 .046 .12 1.00 .24 .55 .10
Simmer Tom:         0  .52 .72 .080 .16 1.00 .50 .60 .14
Digital Tom:        2  .32 .44 .030 .55 1.41 .26 .65 .12
Gated Tom:         -3  .42 .50 .050 .30  .50 .48 .55 .30
Dark Tom:          -6  .60 .36 .060 .28  .50 .20 .30 .20
Cyber Tom:          3  .28 .90 .026 .85 2.76 .30 .75 .42
Neon Tom:           0  .46 .60 .070 .24 1.00 .36 .60 .14
Taiko Night:       -9  .95 .34 .040 .20  .50 .40 .30 .24
Wood Tom:           4  .22 .24 .020 .30 1.50 .24 .45 .04
Iron Tom:          -4  .50 .60 .036 .95 1.83 .30 .55 .60
Bubble Tom:         6  .26 .95 .120 .08 1.00 .02 .40 .02''')
group('Bells & Metal', 'bell', '''
Eight-Oh Cowbell:   0  .26 .00 .010 .06 1.00 .02 .50 .10
Digital Cowbell:    3  .22 .10 .010 .60 1.00 .06 .60 .14
Agogo High:         9  .24 .06 .010 .34 1.50 .04 .60 .04
Triangle Neon:     24 1.10 .00 .010 .46 2.10 .02 .70 .00
Temple Bell:       -7 1.80 .02 .010 .44 1.90 .02 .40 .02
Alarm Bell:         6  .60 .06 .010 .90 2.60 .04 .70 .20
Broken Pipe:       -3  .44 .20 .020 .95 1.32 .20 .50 .46
Glass Ping:         0 glass''' .replace('\nGlass Ping:         0 glass', ''))
group('Bells & Metal', 'glass', '''
Glass Ping:         0  .50 .10 .010 .30 1.00 .06 .60 .00
Crystal Chip:       7  .30 .20 .010 .50 1.60 .10 .75 .02
Ice Bell:          12 1.30 .04 .010 .24 1.00 .02 .60 .00
Neon Tube:         -5  .90 .30 .010 .70 1.41 .08 .55 .08
Bottle Hit:       -12  .22 .40 .010 .40 1.10 .30 .45 .06''')
group('Percussion', 'tom', '''
Eight-Oh Conga:     9  .18 .06 .010 .02 1.00 .04 .40 .02
Digital Conga:      8  .20 .16 .012 .36 1.41 .14 .55 .04
Bongo High:        16  .12 .10 .008 .16 1.20 .16 .55 .02
Tabla Dream:        5  .34 .50 .090 .26 2.00 .08 .45 .02
Neon Conga:        10  .22 .28 .018 .24 1.50 .12 .60 .06
Log Pulse:          2  .24 .14 .012 .50 2.00 .08 .50 .04
Talking Drum:       3  .40 .90 .140 .12 1.00 .04 .40 .02
Slit Drum:         -2  .30 .10 .012 .60 1.77 .06 .45 .06''')
group('Shakers', 'shaker', '''
Eight-Oh Maraca:    4  .035 .10 .002 .02 1.00 .80 .70 .00
Night Shaker:       0  .090 .10 .030 .10 1.00 .60 .55 .00
Neon Tambourine:    8  .160 .10 .004 .60 1.40 .40 .72 .04
Cabasa Loop:       -3  .070 .10 .020 .04 1.00 .70 .45 .02
Rain Grain:        -6  .400 .10 .060 .02 1.00 .10 .40 .00
Sand Dial:          2  .120 .10 .050 .30 1.00 .40 .60 .06
Static Dust:       10  .180 .10 .002 .01 2.00 .05 .80 .20
Insect Shaker:      6  .060 .10 .010 .90 2.40 .20 .80 .16''')
group('Zaps & FX', 'zap', '''
Laser One:          0  .22 .60 .060 .10 1.00 .02 .70 .04
Arcade Zap:         7  .16 .80 .030 .40 2.00 .04 .80 .10
Down Elevator:     -5  .70 .70 .300 .16 1.00 .02 .50 .06
Data Burst:        12  .12 .50 .020 .95 5.30 .20 .85 .20
Robot Hiccup:       3  .20 .40 .040 .80 3.10 .06 .60 .16
Radio Blip:        19  .08 .06 .010 .30 1.50 .02 .70 .02
Alien Drop:        -9 1.20 .85 .400 .50 1.41 .04 .55 .14
Steam Valve:        0  .50 .10 .050 .30 7.00 1.0 .60 .10
Glitch Tooth:      15  .05 .95 .008 1.0 7.70 .40 .90 .50
Neon Riser Hit:     2  .90 .30 .200 .60  .50 .10 .60 .10
Sub Zap:          -14  .60 .78 .090 .20 1.00 .02 .40 .20
Spark Gap:          9  .10 .70 .012 .70 4.40 .60 .90 .36''')
V = {v[0]: v for v in VOICES}
assert len(V) == len(VOICES), 'duplicate voice name'

PADS = ['kick','rim','snare','clap','chh','ohh','ltom','mtom','htom','crash','ride','cowbell','conga','shaker','clave','zap']
LEVEL = dict(kick=.86, rim=.62, snare=.74, clap=.62, chh=.52, ohh=.50, ltom=.70, mtom=.68, htom=.66, crash=.50, ride=.44, cowbell=.44, conga=.62, shaker=.50, clave=.50, zap=.46)
PAN = dict(kick=0, rim=.12, snare=0, clap=.05, chh=.22, ohh=.22, ltom=-.4, mtom=-.05, htom=.35, crash=-.4, ride=.42, cowbell=-.3, conga=-.35, shaker=.45, clave=.35, zap=-.2)
SEND = dict(kick=.0, rim=.25, snare=.32, clap=.35, chh=.08, ohh=.14, ltom=.3, mtom=.3, htom=.3, crash=.3, ride=.18, cowbell=.2, conga=.28, shaker=.12, clave=.3, zap=.45)
KITS = []
def fxroom(mix=.35, dec=1.2, size=.4, damp=.45, shim=0): return dict(dfx_rv_on=1, dfx_rv_mix=mix, dfx_rv_decay=dec, dfx_rv_size=size, dfx_rv_damp=damp, dfx_rv_shim=shim, dfx_rv_mod=.25)
def fxdly(mix=.2, div=3, fb=.3, tone=.5): return dict(dfx_dl_on=1, dfx_dl_mix=mix, dfx_dl_div=div, dfx_dl_fb=fb, dfx_dl_tone=tone)
def eqd(lo=0, hi=0): return dict(dfx_low=lo, dfx_high=hi)
def vind(v): return dict(dfx_vintage=v)
TIGHT = fxroom(.22, .7, .25); ROOM = fxroom(.35, 1.3, .45); GATE = fxroom(.6, .9, .6, .3); HALL = fxroom(.45, 3.2, .8, .4); VAST = fxroom(.6, 7, .95, .45, .15)
def kit(cat, name, voices, *fxs, **over):
    names = [x.strip() for x in voices.split(',')]
    # kick, rim, snare, clap, closed, open, tom, crash, ride, bell, conga, shaker, clave, zap
    assert len(names) == 14, (name, len(names))
    k = dict(zip(['kick','rim','snare','clap','chh','ohh','tom','crash','ride','cowbell','conga','shaker','clave','zap'], names)); d = {}
    for p in PADS:
        v = V[k['tom'] if p in ('ltom','mtom','htom') else k[p]]
        vals = list(v[2]); vals[1] += dict(ltom=-5, htom=5).get(p, 0)
        if p == 'htom': vals[2] *= .82
        for f, x in zip(FIELDS, vals): d[f'{p}_{f}'] = round(x, 4)
        d[f'{p}_level'] = LEVEL[p]; d[f'{p}_pan'] = PAN[p]; d[f'{p}_send'] = SEND[p]
    for f in fxs: d.update(f)
    for a, b in over.items(): d[a] = b
    KITS.append((name, cat, d))
# ======================================================================= VINTAGE
kit('Vintage', 'Midnight Standard', 'Midnight Floor, Classic Rim, Neon Snare, Neon Clap, Neon Hat, Neon Open, Neon Tom, Neon Crash, Ride Ping, Eight-Oh Cowbell, Neon Conga, Night Shaker, Hardwood Clave, Laser One', ROOM)
kit('Vintage', 'Analog Eight', 'Eight-Oh Long, Eight-Oh Rim, Eight-Oh Snare, Analog Clap, Eight-Oh Hat, Eight-Oh Open, Eight-Oh Tom, Analog Crash, Ride Ping, Eight-Oh Cowbell, Eight-Oh Conga, Eight-Oh Maraca, Eight-Oh Clave, Radio Blip', TIGHT)
kit('Vintage', 'Analog Eight Short', 'Eight-Oh Short, Eight-Oh Rim, Eight-Oh Snare, Analog Clap, Eight-Oh Hat, Eight-Oh Open, Eight-Oh Tom, Analog Crash, Ride Ping, Eight-Oh Cowbell, Eight-Oh Conga, Eight-Oh Maraca, Eight-Oh Clave, Laser One', vind(.2), TIGHT)
kit('Vintage', 'Rave Nine', 'Nine-Oh Punch, Classic Rim, Nine-Oh Snare, Nine-Oh Clap, Nine-Oh Hat, Nine-Oh Open, Nine-Oh Tom, Nine-Oh Crash, Nine-Oh Ride, Digital Cowbell, Neon Conga, Night Shaker, Hardwood Clave, Arcade Zap', TIGHT)
kit('Vintage', 'Rave Nine Overdriven', 'Nine-Oh Hard, Digital Knock, Nine-Oh Snare, Nine-Oh Clap, Nine-Oh Hat, Nine-Oh Open, Nine-Oh Tom, Nine-Oh Crash, Nine-Oh Ride, Digital Cowbell, Digital Conga, Neon Tambourine, Eight-Oh Clave, Laser One', TIGHT, vind(.3), snare_drive=.35, clap_drive=.3)
kit('Vintage', 'Digital Rhythm 1985', 'Digital Eighties, Side Stick, Digital Crack, Digital Clap, Digital Hat, Digital Open, Digital Tom, Digital Crash, Digital Ride, Digital Cowbell, Digital Conga, Neon Tambourine, Hardwood Clave, Radio Blip', TIGHT, vind(.3))
kit('Vintage', 'Lin Tribute Studio', 'Lindrive Tight, Side Stick, Tight Funk, Analog Clap, Tape Hat, Silk Open, Analog Tom, Analog Crash, Ride Ping, Eight-Oh Cowbell, Eight-Oh Conga, Cabasa Loop, Hardwood Clave, Radio Blip', TIGHT, vind(.45))
kit('Vintage', 'Hexagon Pads', 'Digital Eighties, Digital Knock, Gated Eighties, Wide Hands, Digital Hat, Digital Open, Simmer Tom, Digital Crash, Digital Ride, Agogo High, Bongo High, Night Shaker, Temple Block, Laser One', ROOM, ltom_level=.78, mtom_level=.76, htom_level=.74)
kit('Vintage', 'Bedroom Preset Box', 'Eight-Oh Short, Eight-Oh Rim, Velvet Brush, Tight Snap, Eight-Oh Hat, Silk Open, Eight-Oh Tom, Analog Crash, Ride Ping, Agogo High, Bongo High, Eight-Oh Maraca, Eight-Oh Clave, Radio Blip', vind(.55), TIGHT, eqd(-.15, -.1))
kit('Vintage', 'Electro Boulevard', 'Eight-Oh Long, Metal Tick, Eight-Oh Snare, Neon Clap, Chrome Hat, Eight-Oh Open, Digital Tom, Digital Crash, Ride Ping, Eight-Oh Cowbell, Digital Conga, Eight-Oh Maraca, Eight-Oh Clave, Robot Hiccup', TIGHT, fxdly(.16, 3, .3))
kit('Vintage', 'New Romantic', 'Coldwave Thump, Classic Rim, Gated Eighties, Wide Hands, Analog Tick, Analog Open, Simmer Tom, Analog Crash, Ride Ping, Digital Cowbell, Wooden Heart, Night Shaker, Hardwood Clave, Laser One', GATE, vind(.25))
kit('Vintage', 'Jazz Computer', 'Velvet Thud, Side Stick, Velvet Brush, Tight Snap, Silk Hat, Silk Open, Wood Tom, Slow Wash, Ride Ping, Triangle Neon, Bongo High, Cabasa Loop, Hardwood Clave, Ice Bell', ROOM, ride_level=.52)
kit('Vintage', 'Tape Trade 1989', 'Tape Kick, Side Stick, Lo-Fi Paper, Lo-Fi Clap, Tape Hat, Lo-Fi Open, Analog Tom, Analog Crash, Dark Ride, Eight-Oh Cowbell, Eight-Oh Conga, Cabasa Loop, Temple Block, Radio Blip', vind(.6), TIGHT, eqd(.1, -.2))
# ======================================================================= SYNTHWAVE
kit('Synthwave', 'Outrun Arena', 'Synthwave Kick, Neon Rim, Arena Gate, Gated Applause, Neon Hat, Neon Open, Simmer Tom, Neon Crash, Digital Ride, Digital Cowbell, Neon Conga, Neon Tambourine, Hardwood Clave, Laser One', GATE)
kit('Synthwave', 'Sunset Gate', 'Gated Arena, Neon Rim, Synthwave Snare, Neon Clap, Neon Hat, Neon Open, Neon Tom, Neon Crash, Ride Ping, Digital Cowbell, Neon Conga, Neon Tambourine, Hardwood Clave, Neon Riser Hit', GATE, vind(.15))
kit('Synthwave', 'Testarossa', 'Synthwave Kick, Digital Knock, Gated Eighties, Nine-Oh Clap, Digital Hat, Neon Open, Simmer Tom, Digital Crash, Digital Ride, Eight-Oh Cowbell, Digital Conga, Night Shaker, Eight-Oh Clave, Arcade Zap', GATE, eqd(.08, .1))
kit('Synthwave', 'Neon Grid', 'Neon Click, Metal Tick, Neon Snare, Neon Clap, Chrome Hat, Chrome Open, Neon Tom, Neon Crash, Digital Ride, Triangle Neon, Neon Conga, Neon Tambourine, Metal Tick, Data Burst', ROOM, fxdly(.14))
kit('Synthwave', 'VHS Workout', 'Digital Eighties, Side Stick, Digital Crack, Digital Clap, Tape Hat, Digital Open, Digital Tom, Digital Crash, Digital Ride, Digital Cowbell, Digital Conga, Neon Tambourine, Hardwood Clave, Laser One', vind(.6), GATE)
kit('Synthwave', 'Highway Star Map', 'Midnight Floor, Neon Rim, Synthwave Snare, Wide Hands, Silk Hat, Washed Open, Neon Tom, Slow Wash, Bell Ride, Glass Ping, Neon Conga, Night Shaker, Temple Block, Alien Drop', HALL)
kit('Synthwave', 'Arcade Cabinet', 'Lindrive Tight, Relay Click, Digital Crack, Tight Snap, Digital Hat, Digital Open, Bubble Tom, Digital Crash, Digital Ride, Digital Cowbell, Digital Conga, Static Dust, Metal Tick, Arcade Zap', vind(.75), TIGHT)
kit('Synthwave', 'Slow Drive Home', 'Velvet Thud, Classic Rim, Dark Room, Wide Hands, Silk Hat, Silk Open, Neon Tom, Slow Wash, Dark Ride, Ice Bell, Neon Conga, Night Shaker, Temple Block, Down Elevator', HALL, vind(.2))
kit('Synthwave', 'Power Suit', 'Gated Arena, Digital Knock, Arena Gate, Nine-Oh Clap, Nine-Oh Hat, Nine-Oh Open, Gated Tom, Nine-Oh Crash, Nine-Oh Ride, Digital Cowbell, Digital Conga, Neon Tambourine, Digital Knock, Neon Riser Hit', GATE, eqd(.1, .1), snare_send=.5)
# ======================================================================= DARKWAVE
kit('Darkwave', 'Coldwave Basement', 'Coldwave Thump, Digital Knock, Coldwave Slap, Dungeon Clap, Dark Hat, Dark Open, Dark Tom, Dark Crash, Dark Ride, Broken Pipe, Slit Drum, Static Dust, Bone Tap, Robot Hiccup', GATE, vind(.35))
kit('Darkwave', 'Crypt Machine', 'Dark Pulse, Bone Tap, Dark Room, Dungeon Clap, Dark Hat, Dark Open, Dark Tom, Dark Crash, Dark Ride, Temple Bell, Slit Drum, Rain Grain, Low Block, Alien Drop', HALL, eqd(.1, -.15))
kit('Darkwave', 'Leather and Chrome', 'Techno Piston, Metal Tick, Coldwave Slap, Digital Clap, Chrome Hat, Chrome Open, Digital Tom, Digital Crash, Iron Ride, Alarm Bell, Digital Conga, Neon Tambourine, Metal Tick, Laser One', GATE)
kit('Darkwave', 'Ash Wednesday', 'Velvet Thud, Low Block, Ghost Snare, Dungeon Clap, Lo-Fi Hat, Lo-Fi Open, Taiko Night, Dark Crash, Dark Ride, Temple Bell, Log Pulse, Rain Grain, Bone Tap, Steam Valve', VAST, vind(.3))
kit('Darkwave', 'Minimal Synth 82', 'Eight-Oh Short, Eight-Oh Rim, Analog Snap, Analog Clap, Analog Tick, Analog Open, Analog Tom, Analog Crash, Ride Ping, Eight-Oh Cowbell, Eight-Oh Conga, Eight-Oh Maraca, Eight-Oh Clave, Laser One', vind(.35), ROOM, eqd(0, -.12))
kit('Darkwave', 'Black Lipstick', 'Coldwave Thump, Neon Rim, Gated Eighties, Gated Applause, Dark Hat, Neon Open, Gated Tom, Dark Crash, Dark Ride, Digital Cowbell, Slit Drum, Sand Dial, Bone Tap, Down Elevator', GATE, eqd(.05, -.05))
kit('Darkwave', 'Funeral Disco', 'House Heart, Classic Rim, Dark Room, Nine-Oh Clap, Nine-Oh Hat, Dark Open, Simmer Tom, Dark Crash, Dark Ride, Temple Bell, Neon Conga, Neon Tambourine, Low Block, Sub Zap', HALL)
# ======================================================================= CYBERWAVE
kit('Cyberwave', 'Chrome District', 'Cyber Kick, Metal Tick, Cyber Snare, Cyber Clap, Cyber Hat, Cyber Open, Cyber Tom, Cyber Crash, Iron Ride, Alarm Bell, Digital Conga, Insect Shaker, Relay Click, Glitch Tooth', TIGHT)
kit('Cyberwave', 'Neural Net', 'Neon Click, Relay Click, Shibuya Snare, Digital Clap, Razor Hat, Cyber Open, Bubble Tom, Chrome Splash, Digital Ride, Crystal Chip, Tabla Dream, Static Dust, Bone Tap, Data Burst', ROOM, fxdly(.22, 1, .45, .7))
kit('Cyberwave', 'Night City Patrol', 'Concrete Techno, Digital Knock, Static Snare, Cyber Clap, Chrome Hat, Chrome Open, Cyber Tom, Cyber Crash, Iron Ride, Broken Pipe, Slit Drum, Insect Shaker, Metal Tick, Alien Drop', GATE)
kit('Cyberwave', 'Hologram Funk', 'Broken Beat Kick, Neon Rim, Tight Funk, Tight Snap, Digital Hat, Digital Open, Digital Tom, Chrome Splash, Digital Ride, Agogo High, Digital Conga, Sand Dial, Hardwood Clave, Robot Hiccup', TIGHT, fxdly(.12, 1, .3))
kit('Cyberwave', 'Firmware Update', 'Lindrive Tight, Relay Click, Laser Snare, Cyber Clap, Razor Hat, Razor Hat, Bubble Tom, Chrome Splash, Bell Ride, Crystal Chip, Bongo High, Static Dust, Relay Click, Glitch Tooth', vind(.5), fxroom(.2, .6, .2), fxdly(.25, 1, .5, .7), ohh_decay=.22)
kit('Cyberwave', 'Android Heartbeat', 'Rubber Kick, Metal Tick, Marble Snare, Tight Snap, Silk Hat, Chrome Open, Bubble Tom, Chrome Splash, Bell Ride, Neon Tube, Talking Drum, Insect Shaker, Temple Block, Robot Hiccup', ROOM)
kit('Cyberwave', 'Shibuya Crossing', 'House Heart, Neon Rim, Shibuya Snare, Neon Clap, Trap Hat, Neon Open, Neon Tom, Neon Crash, Digital Ride, Glass Ping, Neon Conga, Neon Tambourine, Hardwood Clave, Radio Blip', ROOM, fxdly(.14, 3))
# ======================================================================= CLUB
kit('Club', 'Warehouse Techno', 'Warehouse Weight, Digital Knock, Dark Room, Nine-Oh Clap, Nine-Oh Hat, Nine-Oh Open, Dark Tom, Dark Crash, Nine-Oh Ride, Broken Pipe, Slit Drum, Night Shaker, Low Block, Steam Valve', HALL)
kit('Club', 'Peak Time', 'Techno Piston, Metal Tick, Nine-Oh Snare, Nine-Oh Clap, Razor Hat, Nine-Oh Open, Nine-Oh Tom, Nine-Oh Crash, Nine-Oh Ride, Alarm Bell, Digital Conga, Neon Tambourine, Hardwood Clave, Data Burst', TIGHT)
kit('Club', 'Deep House Parlor', 'House Heart, Classic Rim, Analog Snap, Nine-Oh Clap, Silk Hat, Nine-Oh Open, Analog Tom, Analog Crash, Nine-Oh Ride, Agogo High, Eight-Oh Conga, Night Shaker, Hardwood Clave, Glass Ping', ROOM)
kit('Club', 'Garage Shuffle', 'House Heart, Neon Rim, Trap Crisp, Tight Snap, Trap Hat, Silk Open, Wood Tom, Analog Crash, Ride Ping, Glass Ping, Bongo High, Cabasa Loop, Temple Block, Radio Blip', ROOM, chh_level=.48)
kit('Club', 'Trap Cathedral', 'Trap Glide, Eight-Oh Rim, Trap Crisp, Neon Clap, Trap Hat, Eight-Oh Open, Eight-Oh Tom, Neon Crash, Bell Ride, Eight-Oh Cowbell, Neon Conga, Static Dust, Eight-Oh Clave, Laser One', HALL)
kit('Club', 'Footwork Terminal', 'Eight-Oh Short, Eight-Oh Rim, Trap Crisp, Tight Snap, Razor Hat, Eight-Oh Open, Eight-Oh Tom, Chrome Splash, Ride Ping, Eight-Oh Cowbell, Bongo High, Eight-Oh Maraca, Eight-Oh Clave, Spark Gap', TIGHT)
kit('Club', 'Dub Chamber', 'Midnight Floor, Side Stick, Dark Room, Wide Hands, Tape Hat, Lo-Fi Open, Dark Tom, Slow Wash, Dark Ride, Temple Bell, Eight-Oh Conga, Cabasa Loop, Low Block, Down Elevator', HALL, fxdly(.35, 3, .6, .3), rim_send=.7, snare_send=.5)
kit('Club', 'Acid Basement', 'Nine-Oh Punch, Classic Rim, Nine-Oh Snare, Nine-Oh Clap, Nine-Oh Hat, Nine-Oh Open, Nine-Oh Tom, Nine-Oh Crash, Nine-Oh Ride, Eight-Oh Cowbell, Digital Conga, Eight-Oh Maraca, Eight-Oh Clave, Sub Zap', vind(.35), TIGHT, eqd(.08, -.05))
kit('Club', 'Breakbeat Lab', 'Broken Beat Kick, Side Stick, Rimshot Alley, Lo-Fi Clap, Tape Hat, Washed Open, Wood Tom, Trash China, Dark Ride, Agogo High, Bongo High, Cabasa Loop, Hardwood Clave, Robot Hiccup', vind(.4), ROOM)
# ======================================================================= INDUSTRIAL
kit('Industrial', 'Foundry', 'Industrial Slam, Metal Tick, Industrial Plate, Cyber Clap, Iron Hat, Iron Open, Iron Tom, Trash China, Iron Ride, Broken Pipe, Slit Drum, Static Dust, Digital Knock, Steam Valve', GATE)
kit('Industrial', 'Rust Cathedral', 'Concrete Techno, Bone Tap, Industrial Plate, Dungeon Clap, Iron Hat, Iron Open, Iron Tom, Trash China, Iron Ride, Temple Bell, Taiko Night, Rain Grain, Low Block, Alien Drop', VAST)
kit('Industrial', 'Power Station', 'Techno Piston, Relay Click, Static Snare, Cyber Clap, Cyber Hat, Iron Open, Cyber Tom, Cyber Crash, Iron Ride, Alarm Bell, Broken Beat Kick, Insect Shaker, Metal Tick, Spark Gap', TIGHT, vind(.4))
kit('Industrial', 'Riot Shield', 'Industrial Slam, Digital Knock, Noise Blade, Gated Applause, Iron Hat, Cyber Open, Iron Tom, Trash China, Iron Ride, Broken Pipe, Slit Drum, Static Dust, Bone Tap, Glitch Tooth', GATE, snare_drive=.7)
# ======================================================================= CINEMATIC
kit('Cinematic', 'Trailer Midnight', 'Cinematic Impact, Low Block, Fat Backbeat, Gated Applause, Dark Hat, Washed Open, Taiko Night, Slow Wash, Dark Ride, Temple Bell, Log Pulse, Rain Grain, Low Block, Alien Drop', VAST)
kit('Cinematic', 'Taiko Skyline', 'Sub Drop, Temple Block, Fat Backbeat, Wide Hands, Dark Hat, Dark Open, Taiko Night, Dark Crash, Dark Ride, Temple Bell, Slit Drum, Rain Grain, Low Block, Down Elevator', VAST, ltom_level=.86, mtom_level=.84, htom_level=.8)
kit('Cinematic', 'Glass Rain', 'Velvet Thud, Crystal Chip, Velvet Brush, Tight Snap, Silk Hat, Silk Open, Bubble Tom, Slow Wash, Bell Ride, Ice Bell, Neon Tube, Rain Grain, Glass Ping, Triangle Neon', VAST, fxdly(.24, 3, .5, .6))
kit('Cinematic', 'Zero Gravity', 'Sub Drop, Relay Click, Ghost Snare, Wide Hands, Silk Hat, Washed Open, Bubble Tom, Slow Wash, Bell Ride, Ice Bell, Talking Drum, Sand Dial, Glass Ping, Alien Drop', VAST, fxdly(.2, 5, .5))
kit('Cinematic', 'Interrogation Room', 'Dark Pulse, Relay Click, Dark Room, Dungeon Clap, Dark Hat, Dark Open, Dark Tom, Dark Crash, Dark Ride, Neon Tube, Slit Drum, Static Dust, Bone Tap, Steam Valve', HALL)
# ======================================================================= LO-FI & DREAMY
kit('Lo-Fi & Dreamy', 'Rainy Cassette', 'Lo-Fi Knock, Side Stick, Lo-Fi Paper, Lo-Fi Clap, Lo-Fi Hat, Lo-Fi Open, Wood Tom, Slow Wash, Dark Ride, Glass Ping, Bongo High, Cabasa Loop, Temple Block, Radio Blip', vind(.7), ROOM, eqd(.1, -.3))
kit('Lo-Fi & Dreamy', 'Pillow Machine', 'Velvet Thud, Temple Block, Velvet Brush, Wide Hands, Silk Hat, Silk Open, Eight-Oh Tom, Slow Wash, Ride Ping, Ice Bell, Eight-Oh Conga, Night Shaker, Low Block, Glass Ping', HALL, vind(.3), eqd(.05, -.2))
kit('Lo-Fi & Dreamy', 'Dream Sequence', 'Midnight Floor, Neon Rim, Ghost Snare, Neon Clap, Silk Hat, Washed Open, Neon Tom, Slow Wash, Bell Ride, Ice Bell, Tabla Dream, Night Shaker, Temple Block, Down Elevator', VAST)
kit('Lo-Fi & Dreamy', 'Boom Bap Hologram', 'Lo-Fi Knock, Side Stick, Tight Funk, Lo-Fi Clap, Tape Hat, Lo-Fi Open, Wood Tom, Analog Crash, Dark Ride, Agogo High, Digital Conga, Cabasa Loop, Hardwood Clave, Robot Hiccup', vind(.65), TIGHT)
kit('Lo-Fi & Dreamy', 'Moon Garden', 'Rubber Kick, Crystal Chip, Marble Snare, Tight Snap, Silk Hat, Silk Open, Bubble Tom, Slow Wash, Bell Ride, Triangle Neon, Tabla Dream, Rain Grain, Ice Bell, Radio Blip', HALL, fxdly(.24, 3, .5))
# ======================================================================= WORLD & PERC
kit('Percussion', 'Digital Rainforest', 'Wooden Heart, Temple Block, Marble Snare, Tight Snap, Silk Hat, Silk Open, Wood Tom, Chrome Splash, Bell Ride, Agogo High, Tabla Dream, Rain Grain, Hardwood Clave, Insect Shaker', ROOM, fxdly(.14, 1, .35))
kit('Percussion', 'Hand Drum Hologram', 'Taiko Night, Side Stick, Wood Tom, Wide Hands, Night Shaker, Neon Tambourine, Digital Conga, Slow Wash, Triangle Neon, Agogo High, Neon Conga, Cabasa Loop, Hardwood Clave, Talking Drum', ROOM)
kit('Percussion', 'Clockwork Orchard', 'Wooden Heart, Relay Click, Rimshot Alley, Tight Snap, Metal Tick, Triangle Neon, Log Pulse, Chrome Splash, Bell Ride, Glass Ping, Bongo High, Sand Dial, Bone Tap, Bottle Hit', TIGHT, fxdly(.18, 1, .4))
