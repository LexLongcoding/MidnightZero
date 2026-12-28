#!/usr/bin/env python3
"""Builds docs/MidnightZero-User-Manual.pdf from this file, the screenshots and the factory libraries. Needs Chrome or Chromium."""
import base64, html, os, re, shutil, subprocess, sys, tempfile
R = os.path.abspath(os.path.join(os.path.dirname(__file__), '..', '..')); V = open(f'{R}/VERSION').read().strip()
def b64(p): return base64.b64encode(open(f'{R}/{p}', 'rb').read()).decode()
def img(n, cap): return f'<figure><img src="data:image/png;base64,{b64("docs/images/" + n)}"><figcaption>{cap}</figcaption></figure>'
def lib(f):
    out = {}
    for n, c in re.findall(r'^\{ "((?:[^"\\]|\\.)*)", "([^"]*)"', open(f'{R}/Source/{f}.inc').read(), re.M): out.setdefault(c, []).append(n.replace("\\'", "'"))
    return out
def listing(d): return ''.join(f'<div class="cat"><h4>{html.escape(c)} <i>{len(n)}</i></h4><p>{" &middot; ".join(html.escape(x) for x in n)}</p></div>' for c, n in d.items())
def table(rows, head): return '<table><tr>' + ''.join(f'<th>{h}</th>' for h in head) + '</tr>' + ''.join('<tr>' + ''.join(f'<td>{c}</td>' for c in r) + '</tr>' for r in rows) + '</table>'
S, K, D = lib('FactorySynth'), lib('FactoryKits'), lib('FactoryVoices'); ns, nk, nd = (sum(map(len, x.values())) for x in (S, K, D))
gm = [('Kick','35, 36'),('Rim','37'),('Snare','38, 40'),('Clap','39'),('Closed Hat','42, 44'),('Open Hat','46'),('Low Tom','41, 43'),('Mid Tom','45, 47'),('High Tom','48, 50'),('Crash','49, 52, 55, 57'),('Ride','51, 53, 59'),('Cowbell','56, 67, 68'),('Conga','60 to 66'),('Shaker','54, 69, 70, 73, 74, 82'),('Clave','75, 76, 77'),('Zap','58, 71, 72, 78 to 81')]
body = f'''
<section class="cover"><img class="ic" src="data:image/png;base64,{b64('Resources/icon.png')}"><h1>MIDNIGHT ZERO</h1><p class="sub">Eight-operator FM synthesizer and drum machine</p><img class="hero" src="data:image/png;base64,{b64('docs/images/1-operators.png')}"><p class="ver">User manual &nbsp; Version {V} &nbsp; Windows and Linux &nbsp; VST3 and Standalone</p></section>

<h2 class="first">1. Start here</h2>
<p>Midnight Zero is two instruments behind one faceplate. The <b>SYNTH | DRUMS</b> switch at the top right chooses which one plays. The other is silent until you switch back, and both keep their settings.</p>
<ol><li>Load Midnight Zero on an instrument track, or open the Standalone app.</li><li>Play. The orange display shows the patch name. The two <b>TUNING</b> arrows beside it step through the library; clicking the display opens the whole list.</li><li>Turn <b>TIMBRE</b> to make the sound darker or brighter, and <b>BLOOM</b> to make it slower and softer. These two knobs work on every patch.</li><li>Switch to <b>DRUMS</b> and play a MIDI keyboard, a pad controller or a General MIDI drum track.</li></ol>
<h3>Loading DX7 patches</h3>
<p>Midnight Zero reads the DX7's own <b>.syx</b> files: 32-voice banks and single voices.</p>
<ul><li><b>Drag</b> one or more .syx files onto the window, or press <b>LOAD DX7 .SYX</b> on the PATCHES page.</li><li>The bank appears as its own category, in pink, and its first voice loads. It stays in your library.</li><li>With real hardware, <b>send a voice or bank dump</b> to Midnight Zero's MIDI input while its window is open. In a DAW this works only if the DAW passes SysEx to plugins; the Standalone always receives it.</li></ul>
<p>The six DX7 operators become operators 1 to 6. Operators 7 and 8 are spare, so you can build on a classic sound. The envelopes, algorithms, key scaling, velocity curves, feedback and LFO follow the original's behavior. Function settings that the DX7 kept outside its voices, such as portamento and pitch-bend range, are not part of a voice and stay as you set them.</p>

<h2>2. Installing</h2>
<h3>Windows (64-bit)</h3><ul><li><b>VST3:</b> copy the whole <code>Midnight Zero.vst3</code> folder to <code>C:\\Program Files\\Common Files\\VST3\\</code> and rescan in your DAW.</li><li><b>Standalone:</b> run <code>Midnight Zero.exe</code>. If Windows says it protected your PC, choose <b>More info</b>, then <b>Run anyway</b>. The app isn't signed with a paid certificate.</li></ul>
<h3>Linux (x86_64)</h3><ul><li><b>VST3:</b> copy <code>Midnight Zero.vst3</code> to <code>~/.vst3/</code> and rescan.</li><li><b>Standalone:</b> run <code>"./Midnight Zero"</code>. It uses ALSA or JACK.</li></ul>
<p>In the Standalone, <b>Options</b> then <b>Audio/MIDI Settings</b> chooses your audio output and MIDI input.</p>
<h3>Working with the controls</h3>
{table([('Drag','Change a knob. Hold Shift for fine steps. The display shows the value.'),('Double-click','Reset to the default.'),('Mouse wheel','Step up or down.'),('Right-click','Type a value, or learn a MIDI controller: choose Learn, then move a knob on your hardware.'),('Corner of the window','Resize. The size is saved with your project.'),('PANIC','Stops every note and playback at once.'),('SAVE','Saves the current patch or kit to your library.')],('Do this','To'))}

<h2>3. The synthesizer</h2>
{img('1-operators.png','OPERATORS: the algorithm on the left, the selected operator on the right.')}
<h3>Operators</h3>
<p>An operator is one oscillator with its own envelope. An orange <b>carrier</b> is heard. A cyan <b>modulator</b> is not heard itself; it bends the wave of the operator it feeds, which adds brightness and character. The louder the modulator, the brighter the result.</p>
<ul><li><b>Algorithm:</b> 1 to 32 are the DX7's own. 33 to 56 use all eight operators. The arrows step through them; the button opens the list.</li><li><b>Free patching:</b> drag from one operator to another to connect them, and drag again to disconnect. Right-click an operator to make it a carrier, move the feedback loop, switch it off or copy its settings. An asterisk after the number means you've changed the routing.</li><li><b>COARSE, FINE, DETUNE</b> set the pitch as a multiple of the note played. <b>FIXED</b> gives the operator one frequency on every key.</li><li><b>WAVE:</b> sine is the classic. Seven other shapes give richer starting points.</li><li><b>The green envelope</b> has four rates and four levels. Drag its points, or use the knobs. Higher rates are faster. The sound holds at level 3 until you let go, then moves to level 4.</li><li><b>LINK</b>, the chain button on the envelope, gives all eight operators one curve. It copies the envelope you are looking at to the others, and any change then moves all eight together. Each operator keeps its own LEVEL. Loading a patch brings back that patch's own envelopes and switches LINK off.</li><li><b>VELOCITY</b> sets how much playing harder raises this operator. On a modulator that means brighter.</li><li><b>Key scaling</b> raises or lowers the level away from the break point, so a patch can be bright in the bass and gentle at the top. <b>RATE SC</b> shortens the envelope on higher keys, as on a real piano.</li></ul>
{img('2-tone.png','TONE: analog-style filter, macros, voices and tuning.')}
<h3>Tone</h3>
<ul><li><b>Analog filter:</b> two ladder types and low-pass, band-pass, high-pass and notch, with drive and its own envelope. Press <b>ON</b> to use it; switched off, the sound skips it completely.</li><li><b>TIMBRE</b>, <b>BLOOM</b> and <b>DRIFT</b> reshape a whole patch without touching its operators.</li><li><b>Voices:</b> 16-note poly, mono or legato, with glide. <b>UNISON</b> stacks up to four copies of each note; it also uses more CPU.</li><li><b>HIGH QUALITY</b> runs the synth at twice the sample rate. Switch it off to save CPU.</li></ul>
{img('3-motion.png','MOTION: two LFOs, the pitch envelope and the modulation list.')}
<h3>Motion</h3>
<ul><li><b>LFO 1</b> is the DX7's: vibrato through VIBRATO and PITCH SENS, tremolo through TREMOLO and each operator's AMP MOD.</li><li><b>LFO 2</b> is free-running and goes wherever the modulation list sends it.</li><li><b>Modulation:</b> six connections. Sources are the LFOs, filter and pitch envelopes, velocity, key, mod wheel, pressure and random. In most patches the mod wheel adds FM.</li><li>For slow, shifting pads, send LFO 2 to <b>Odd Ops</b> by a positive amount and to <b>Even Ops</b> by the same negative amount.</li></ul>
{img('4-arp.png','ARP: sixteen steps, each with its own level.')}
<h3>Arpeggiator</h3>
<p>Hold a chord with <b>ARP ON</b>. Click a step to switch it on or off, or drag it to set how hard it plays. <b>LAST STEP</b> shortens the pattern, which is handy for odd rhythms. The types are Up, Down, Alt 1 (up and down, end notes once), Alt 2 (end notes twice), Random and Trigger, which repeats the whole chord. <b>LATCH</b> keeps playing after you let go. It follows your DAW's tempo unless you turn <b>FOLLOW DAW TEMPO</b> off.</p>
{img('5-effects.png','EFFECTS: the synth and the drums each have their own set.')}
<h3>Effects</h3>
<ul><li><b>Vintage DAC</b> adds the grain of early digital converters.</li><li><b>Chorus</b> has chorus, a wide ensemble and a flanger.</li><li><b>Delay</b> is stereo, ping-pong or tape, in time with the song or free.</li><li><b>Reverb:</b> turn up <b>SHIMMER</b> for a halo an octave higher, and <b>MOTION</b> to keep long tails alive.</li></ul>
{img('6-patches.png','PATCHES: search, browse by category, save your own.')}
<h3>Patches</h3>
<p>Click a name to load it, or type in the search box. <b>SAVE AS</b> puts your version in the <b>My Patches</b> category. Right-click one of your own patches to delete it. <b>OPEN FOLDER</b> shows the files, which you can copy to another computer or drag onto the window there.</p>

<h2>4. The drum machine</h2>
{img('7-pads.png','PADS: sixteen pads and the selected drum.')}
<h3>Pads</h3>
<p>Click a pad to hear and edit it; click nearer the top to hit harder. The sixteen drums are made with FM, using eleven models: kick, snare, clap, hat, cymbal, tom, block, bell, shaker, zap and glass. Any pad can use any model.</p>
{table([('TUNE, DECAY','Pitch and length.'),('SWEEP, SWP TIME','How far the pitch falls at the start, and how quickly.'),('FM, RATIO','How metallic or complex the tone is.'),('NOISE, TONE','The amount of noise, and dark to bright.'),('DRIVE','Warmth, then distortion.'),('LEVEL, PAN, FX SEND','The mix. FX SEND feeds the drum effects.')],('Control','What it does'))}
<h3>A different voice on every pad</h3>
<p>There are {nd} ready-made drum voices, and any of them can go on any pad.</p>
<ul><li><b>LOAD VOICE</b> lists them by type. The arrows step through them and play each one.</li><li><b>SAVE VOICE</b> keeps the drum you've edited under its own name. It joins the list for every pad and every project.</li><li>Loading a voice keeps the pad's level, pan and send, so your mix stays put.</li><li>To delete a saved voice or copy a sound to another pad, open the same <b>LOAD VOICE</b> menu.</li></ul>
<p>When the whole set sounds right, save it as a kit with <b>SAVE</b> or on the KITS page.</p>
{img('8-rack.png','RACK: every knob on every drum. Click a voice name to change it.')}
<h3>MIDI drum map</h3>
<p>The pads follow the General MIDI drum map, so ordinary drum tracks play the right sounds. Where several notes share a pad, most are tuned a little apart: the seven bongo, conga and timbale notes, for example, all play the Conga pad at different pitches.</p>
{table([(a[0],a[1],b[0],b[1]) for a,b in zip(gm[:8],gm[8:])],('Pad','Notes','Pad','Notes'))}
<p>With a 4x4 pad controller, right-click a pad and choose <b>All pads: notes 36-51</b>. The same menu can learn one note for one pad.</p>
<h3>Playing .mid files</h3>
<p>Drop a .mid file on the window, or press <b>LOAD .MID</b>, then <b>PLAY</b>. It loops at the current tempo. If the file has a drum channel (10), only that channel plays. <b>SEND TO SEQUENCER</b> writes it into the step sequencer so you can edit it: up to sixteen patterns, to the nearest sixteenth note.</p>
{img('9-sequencer.png','SEQUENCER: sixteen patterns of up to 64 steps, one line for each pad.')}
<h3>Sequencer</h3>
<ul><li><b>Click a step</b> for on, accent, then off. <b>Drag sideways</b> to paint; drag up or down on a lit step for velocity.</li><li><b>Right-click a step</b> for probability, rolls and shifting it early or late.</li><li><b>Each line</b> has mute (M), solo (S), swing on or off (SW), a hold-to-roll button (R) and its own length (LEN). Lines of different lengths drift against each other.</li><li><b>BAR 1-4</b> picks which sixteen steps you see.</li><li><b>INT / MIDI / BOTH</b> chooses what plays the pads: the sequencer following your DAW, only incoming MIDI, or both.</li><li><b>PLAY</b> runs the pattern without the DAW. <b>REC</b> writes what you play into it.</li><li><b>Pattern slots</b> run along the top. Each has a trigger key, notes 84 to 99 unless you change them: hold the key and that pattern plays. Right-click a slot to copy, paste or change its key.</li><li><b>Song mode</b>, at the bottom, chains patterns in order.</li><li><b>SAVE / LOAD</b> by the slots stores whole sets of patterns. Patterns are also saved with your project.</li></ul>
{img('11-kits.png','KITS: vintage machines to modern and cinematic sets.')}

<h2 class="flow">5. Where your files are</h2>
{table([('Windows','<code>%APPDATA%\\Midnight Zero</code>'),('Linux','<code>~/.config/Midnight Zero</code>')],('System','Folder'))}
<p>Inside are <code>Patches</code> (.mzpatch), <code>Kits</code> (.mzkit), <code>Drum Voices</code> (.mzvoice) and <code>DX7</code> (.syx). The plugin and the Standalone share them. To back up your sounds, copy the folder.</p>
<h3>If something isn't right</h3>
{table([('No sound from the keyboard','Check the SYNTH | DRUMS switch. Only the lit side plays.'),('A sequence plays when the DAW starts','Set INT / MIDI / BOTH on the SEQUENCER page to MIDI.'),('A pad plays the wrong drum','Right-click a pad and choose All pads: General MIDI drum map.'),('CPU is high','Lower UNISON, or turn HIGH QUALITY off on the TONE page.'),('A .syx file is refused','It may hold data for another synth, or DX7 function data rather than voices.')],('What happens','What to do'))}

<h2>6. The library</h2>
<h3>{ns} synth patches</h3>{listing(S)}
<h3>{nk} drum kits</h3>{listing(K)}
<h3>{nd} drum voices</h3>{listing(D)}

<h2 class="flow">7. License and credits</h2>
<p>Midnight Zero is free, open-source software: Copyright &copy; 2026 LexLongcoding, licensed under the GNU Affero General Public License, version 3 or later. The source code is at <b>github.com/LexLongcoding/MidnightZero</b>. Music you make with it is yours.</p>
<p>It is built with JUCE 8. The DX7-compatible envelopes and scaling follow Google's music-synthesizer-for-android (Apache License 2.0). The fonts are Michroma and Barlow (SIL Open Font License). The sequencer comes from Decu6000 and Dzira, also by LexLongcoding. Full notices come with every download.</p>
<p class="tm">DX7 is a trademark of Yamaha Corporation. VST is a trademark of Steinberg Media Technologies GmbH. Midnight Zero is not affiliated with or endorsed by either company; the names describe compatibility only.</p>
'''
css = f'''@font-face{{font-family:B;src:url(data:font/ttf;base64,{b64('Resources/Fonts/BarlowSemiCondensed-Medium.ttf')})}}@font-face{{font-family:B;font-weight:700;src:url(data:font/ttf;base64,{b64('Resources/Fonts/BarlowSemiCondensed-SemiBold.ttf')})}}@font-face{{font-family:M;src:url(data:font/ttf;base64,{b64('Resources/Fonts/Michroma-Regular.ttf')})}}
@page{{size:Letter;margin:17mm 18mm 18mm;@bottom-center{{content:"Midnight Zero   " counter(page);font:9pt sans-serif;color:#777}}}}@page:first{{margin:0;@bottom-center{{content:""}}}}
*{{box-sizing:border-box;-webkit-print-color-adjust:exact}}body{{margin:0;font:11.5pt/1.45 B,sans-serif;color:#22222c}}.cover{{height:279mm;width:216mm;background:linear-gradient(#0b0a18,#231740 60%,#6d2f5e 92%,#b9507e);color:#fff;text-align:center;padding:24mm 16mm;page-break-after:always}}.ic{{width:36mm}}h1{{font:32pt M;margin:9mm 0 1mm}}.sub{{font-size:16pt;margin:0 0 14mm;color:#d9cfe8}}.hero{{width:184mm;border-radius:3mm}}.ver{{margin-top:14mm;font-size:12pt}}
h2{{font:17pt M;color:#3a2360;border-bottom:.7mm solid #f0763a;padding-bottom:2mm;page-break-before:always;margin:0 0 4mm}}h2.first{{page-break-before:avoid}}h2.flow{{page-break-before:auto;page-break-after:avoid;margin-top:9mm}}h3{{font-size:14.5pt;margin:5.5mm 0 1.5mm;color:#a03a68;page-break-after:avoid}}p{{margin:0 0 2.5mm}}li{{margin-bottom:1.2mm}}ul,ol{{margin:0 0 3mm;padding-left:6mm}}
figure{{margin:3mm 0 3mm;page-break-inside:avoid;page-break-after:avoid;text-align:center}}figure img{{width:126mm;border-radius:2mm}}figcaption{{font-size:10pt;color:#666;margin-top:1mm}}table{{border-collapse:collapse;width:100%;margin:2mm 0 4mm;page-break-inside:avoid}}th{{text-align:left;background:#eee8f3;color:#3a2360}}td,th{{padding:1.4mm 2.5mm;border-bottom:.2mm solid #d8d3df;vertical-align:top}}code{{font:10pt monospace;background:#f3f0f6;padding:0 1mm}}
.cat{{page-break-inside:avoid;margin-bottom:2.5mm}}h4{{margin:0;font-size:11.5pt;color:#3a2360}}h4 i{{font-style:normal;color:#999}}.cat p{{font-size:10.5pt;line-height:1.35;margin:0}}.tm{{font-size:10pt;color:#666}}'''
chrome = next((c for c in map(shutil.which, ('google-chrome', 'chromium', 'chromium-browser', 'chrome')) if c), None) or sys.exit('Chrome or Chromium is needed')
with tempfile.TemporaryDirectory() as t:
    open(f'{t}/m.html', 'w').write(f'<!doctype html><html lang="en"><meta charset="utf-8"><title>Midnight Zero User Manual</title><style>{css}</style>{body}</html>')
    subprocess.run([chrome, '--headless', '--no-sandbox', '--disable-gpu', '--no-pdf-header-footer', f'--print-to-pdf={R}/docs/MidnightZero-User-Manual.pdf', f'file://{t}/m.html'], check=True, capture_output=True)
