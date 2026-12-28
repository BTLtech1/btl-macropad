// BTL Macropad - settings page served by the macropad (http://btl-macropad-xxxx.local)
#pragma once
static const char WEB_PAGE[] = R"BTLPAGE(<!doctype html>
<html lang="en"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>BTL Macropad for WLED</title>
<!-- icon: a dial with a ring of light (same on the pad and the install page) -->
<link rel="icon" href="data:image/svg+xml,%3Csvg xmlns='http://www.w3.org/2000/svg' viewBox='0 0 64 64'%3E%3Cdefs%3E%3ClinearGradient id='g' x1='0' y1='0' x2='1' y2='1'%3E%3Cstop offset='0' stop-color='%23ffb02e'/%3E%3Cstop offset='.5' stop-color='%23ff4f8b'/%3E%3Cstop offset='1' stop-color='%235b7cff'/%3E%3C/linearGradient%3E%3C/defs%3E%3Crect width='64' height='64' rx='14' fill='%2315171c'/%3E%3Ccircle cx='32' cy='32' r='22' fill='none' stroke='url(%23g)' stroke-width='7'/%3E%3Ccircle cx='32' cy='32' r='13' fill='%23e9ebef'/%3E%3Crect x='29.5' y='20' width='5' height='10' rx='2.5' fill='%2315171c'/%3E%3C/svg%3E">
<style>
:root{--bg:#f4f4f2;--card:#fff;--ink:#1b1b1b;--mute:#666;--line:#d6d6d2;--acc:#0b6bcb;--ok:#1a7f37;--bad:#c62828;--hi:#ffe08a}
@media (prefers-color-scheme:dark){:root{--bg:#141414;--card:#1f1f1f;--ink:#ececec;--mute:#9a9a9a;--line:#333;--acc:#5aa9ff;--ok:#4cc26a;--bad:#ff6b6b;--hi:#6b5500}}
*{box-sizing:border-box}body{margin:0;background:var(--bg);color:var(--ink);font:15px/1.45 system-ui,-apple-system,"Segoe UI",Roboto,sans-serif}
header{padding:16px;border-bottom:1px solid var(--line);background:var(--card)}
a{color:var(--acc)}a:visited{color:var(--acc)}
h1{margin:0;font-size:20px;letter-spacing:.2px}h2{font-size:16px;margin:0 0 10px}h3{font-size:14px;margin:0 0 8px}
.sub{color:var(--mute);font-size:13px}#batTop{margin-top:6px}.cell{display:inline-block;width:30px;height:14px;border:1.5px solid var(--mute);border-radius:3px;padding:1.5px;margin-right:7px;vertical-align:-2px}.cell[hidden]{display:none}.cell i{display:block;height:100%;background:var(--ok)}.cell.low i{background:var(--bad)}main{max-width:820px;margin:0 auto;padding:12px 16px 120px}
section{background:var(--card);border:1px solid var(--line);border-radius:6px;padding:14px;margin:12px 0}
.grid{display:grid;grid-template-columns:repeat(auto-fill,minmax(240px,1fr));gap:12px}
.ctl{border:1px solid var(--line);border-radius:6px;padding:12px}
label{display:block;font-size:13px;color:var(--mute);margin:8px 0 3px}
input,select,textarea,button{font:inherit;color:inherit}
input[type=text],input[type=number],input[type=password],select,textarea{width:100%;padding:7px 8px;border:1px solid var(--line);border-radius:4px;background:var(--bg)}
textarea{min-height:60px;font-family:ui-monospace,Consolas,monospace;font-size:13px}
input[type=color]{width:100%;height:36px;border:1px solid var(--line);border-radius:4px;background:none;padding:2px}
input[type=range]{width:100%}
button{padding:7px 12px;border:1px solid var(--line);border-radius:4px;background:var(--bg);cursor:pointer}
button.pri{background:var(--acc);border-color:var(--acc);color:#fff;font-weight:600}
button.sm{padding:4px 9px;font-size:13px}button.bad{color:var(--bad)}
.row{display:flex;gap:8px;align-items:center;flex-wrap:wrap}.row>*{flex:1}.row>button{flex:0 0 auto}
.act{border-left:3px solid var(--line);padding-left:9px;margin-top:8px}
.cladd{border:1px dashed var(--line);border-radius:6px;padding:8px 10px;margin-top:10px}.cladd .act{border-left:0;padding-left:0}.cladd>button{margin-top:8px}
.chk{display:flex;gap:6px;align-items:center;margin-top:8px;color:var(--ink);font-size:14px}
details summary{cursor:pointer;color:var(--mute);font-size:13px;margin-top:8px}
.pins{display:grid;grid-template-columns:repeat(auto-fill,minmax(150px,1fr));gap:6px}
.pin{border:1px solid var(--line);border-radius:4px;padding:6px 8px;font-size:13px;transition:background .25s}
.pin b{font-family:ui-monospace,Consolas,monospace}.pin.low{border-color:var(--acc)}.pin.hit{background:var(--hi)}
#bar{position:fixed;left:0;right:0;bottom:0;background:var(--card);border-top:1px solid var(--line);padding:10px 16px}
#bar .in{max-width:820px;margin:0 auto;display:flex;gap:10px;align-items:center}
#msg{flex:1;font-size:14px}.ok{color:var(--ok)}.err{color:var(--bad)}
.shbox{border:1px dashed var(--line);border-radius:6px;padding:8px 10px;margin:8px 0}
.updok{color:var(--ok);font-weight:700;font-size:18px;opacity:0;transition:opacity 1s;display:none;margin-right:6px}.updok.on{opacity:1}
.lights li{margin:4px 0}ul{padding-left:18px;margin:6px 0}
.pad .dials{display:flex;justify-content:space-around;gap:10px;margin-bottom:12px}.pad .dl{flex:1;max-width:220px;overflow-wrap:anywhere;text-align:center;font-size:12px;color:var(--mute)}
.pad .knob{width:58px;height:58px;border-radius:50%;border:3px solid var(--line);margin:0 auto 6px;display:flex;align-items:center;justify-content:center;font-weight:700;font-size:15px;color:var(--ink);background:var(--bg);transition:background .25s}
.pad .keys{display:grid;gap:8px}.pad .kb{border:1px solid var(--line);border-radius:8px;padding:7px;min-height:78px;font-size:12px;color:var(--mute);background:var(--bg);transition:background .25s;overflow:hidden;overflow-wrap:anywhere}
.pad .kb b{display:block;font-size:17px;color:var(--ink)}.pad .kb i{font-style:normal;color:var(--ink)}.pad .pn{font-family:ui-monospace,Consolas,monospace;font-size:11px;margin-top:3px}
.pad .kb,.pad .dl{cursor:pointer}.pad .dl{border:1px solid transparent;border-radius:8px;padding:6px}.pad .selb{border-color:var(--acc)!important;box-shadow:0 0 0 2px var(--acc)}
#editor .ctl{display:none}#editor .ctl.sel,#editor.all .ctl{display:block}#editor:not(.all) .grid{display:block;margin:0}
.chip{display:inline-block;font-family:ui-monospace,Consolas,monospace;font-size:12px;border:1px solid var(--line);border-radius:5px;padding:1px 6px;margin:0 3px 3px 0;transition:background .25s}.chip.hit{background:var(--hi)}.chip.low{border-color:var(--acc)}
.pad .hit{background:var(--hi)}.pad .low{border-color:var(--acc)}
.mbox{border:2px dashed var(--line);border-radius:10px;padding:26px 14px;text-align:center;cursor:pointer;user-select:none;touch-action:none;color:var(--mute);background:var(--bg);transition:border-color .2s,background .2s}
.mbox:focus{outline:none}.mbox.on{border:2px solid var(--acc);color:var(--ink);background:var(--card)}.mbox b{display:block;font-size:16px;color:var(--ink);margin-bottom:4px}
.mrows{display:flex;justify-content:center;gap:10px;flex-wrap:wrap;margin:12px 0 8px}.mrow{font-size:20px;font-weight:600;padding:8px 14px;border:1px solid var(--line);border-radius:8px;color:var(--ink);transition:background .15s,border-color .15s}
.mrow kbd{font:inherit;font-size:15px;padding:1px 8px;border:1px solid currentColor;border-radius:5px;margin-right:2px}.mrow.act{background:var(--acc);border-color:var(--acc);color:#fff}.mrow span{font-weight:400}
.look{display:flex;align-items:center;gap:8px;padding:6px 0;border-bottom:1px solid var(--line)}.look span.t{flex:1;min-width:0;overflow-wrap:anywhere}.look b{color:var(--mute);font-weight:400;width:22px}
.sw{display:inline-block;width:14px;height:14px;border-radius:3px;border:1px solid var(--line);vertical-align:-2px;margin-right:2px}
body.touch .mrows,body.touch #mhint{display:none}#mtouch{display:none;margin-top:8px;font-size:13px}body.touch #mtouch{display:block}body.touch .mbox{min-height:132px}
.mpair{display:grid;grid-template-columns:repeat(auto-fit,minmax(min(100%,240px),1fr));gap:10px;margin-top:10px}.revl{display:flex;gap:6px;align-items:center;justify-content:center;font-size:13px;color:var(--mute);margin-top:4px}
.sim{display:flex;flex-direction:column;align-items:center;gap:14px;margin-top:12px}.simd{display:flex;gap:28px;justify-content:center;flex-wrap:wrap}.simd>div{text-align:center;max-width:150px}
.sknob{width:104px;height:104px;margin:0 auto 6px;border-radius:50%;border:2px solid var(--line);background:var(--card);position:relative;touch-action:none;user-select:none;-webkit-user-select:none;cursor:grab}
.sknob i{position:absolute;left:50%;top:7px;width:5px;height:20px;margin-left:-2.5px;border-radius:3px;background:var(--acc)}.sknob.down,.skeys button.down{border-color:var(--acc);box-shadow:0 0 0 2px var(--acc)}
.simd .lab{font-size:13px;color:var(--mute)}.simd .lab b{color:var(--ink)}
.skeys{display:grid;gap:8px;width:100%;max-width:440px}.skeys button{min-height:66px;padding:6px 4px;font-size:13px;line-height:1.25;touch-action:manipulation;user-select:none;-webkit-user-select:none;-webkit-touch-callout:none;overflow-wrap:anywhere}
.skeys button b{display:block;font-size:18px}.skeys .sub{font-size:12px}
.chips{display:flex;flex-wrap:wrap;gap:6px}.chips button.cur{background:var(--acc);border-color:var(--acc);color:#fff}.chips button.skip{opacity:.6}
.ord{display:flex;align-items:center;gap:6px;padding:3px 0;border-bottom:1px solid var(--line)}.ord span{flex:1}.ord.off span{color:var(--mute)}.ord b{width:22px;color:var(--mute);font-weight:400;font-size:13px}
#updbanner{max-width:820px;margin:12px auto 0;padding:10px 14px;border:1px solid var(--acc);border-radius:6px;background:var(--card);display:flex;gap:8px;align-items:center;flex-wrap:wrap}
#updbanner[hidden]{display:none}#updbanner span{flex:1;min-width:200px}.pbar{height:6px;background:var(--line);border-radius:3px;overflow:hidden;margin-top:8px}.pbar i{display:block;height:100%;width:0;background:var(--acc);transition:width .4s}
/* Patterns: a colourful frame and a little LED strip whose colours drift slowly (a gentle drift, never a flash) */
#patsec{border:2px solid transparent;background:linear-gradient(var(--card),var(--card)) padding-box,linear-gradient(90deg,#ffb02e,#ff4f8b,#8a5cff,#2ec5ff,#4cd964) border-box}
#patsec h2{background:linear-gradient(90deg,#ffb02e,#ff4f8b,#8a5cff,#2ec5ff);-webkit-background-clip:text;background-clip:text;color:transparent;display:inline-block}
.patstrip{height:12px;border-radius:6px;margin:2px 0 12px;background:radial-gradient(circle,transparent 0 3px,#0b0b0b 4px) 0 0/14px 12px,linear-gradient(90deg,#ff4f4f,#ffb02e,#ffe14d,#4cd964,#2ec5ff,#8a5cff,#ff4f8b,#ff4f4f) 0 0/200% 100%;box-shadow:0 0 16px rgba(255,110,170,.35);animation:patdrift 20s linear infinite}
@keyframes patdrift{to{background-position:0 0,-200% 0}}
@media (prefers-reduced-motion:reduce){.patstrip{animation:none}}
.patbtn{display:inline-block;background:linear-gradient(90deg,#ffb02e,#ff4f8b,#8a5cff);color:#fff;font-weight:700;padding:10px 18px;border-radius:6px;box-shadow:0 2px 14px rgba(255,79,139,.35);text-decoration:none}
.patbtn.alt{background:linear-gradient(90deg,#2ec5ff,#8a5cff)}
.patplayer{margin-top:12px;padding:12px;border:1px solid var(--line);border-radius:6px}
.patplayer[hidden]{display:none}
#patnow{font-weight:600}
</style></head><body>
<header><h1>BTL Macropad for WLED</h1><div class="sub" id="who">Loading…</div><div class="sub" id="batTop" hidden><span class="cell"><i></i></span><b></b></div></header>
<div id="updbanner" hidden><span id="updbtext"></span><button class="sm pri" onclick="updRun()">Update now</button><button class="sm" onclick="updLater()">Later</button></div>
<main>
<section><h2>Lights</h2>
<div class="sub">WLED lights this pad controls. The first one is the main light (brightness, toy, presets). "All lights on/off" also reaches every WLED light found on your network.</div>
<div id="lights"></div>
<div class="row" style="margin-top:8px"><button class="sm" onclick="addLight()">Add light</button><button class="sm" onclick="findLights()">Find lights on my network</button></div>
<div id="found" class="sub"></div>
<label style="display:block;margin-top:10px"><input type="checkbox" id="deep"> Deeper colours, like WLED's own effects</label><div class="sub">For patterns, toys and BTL Music played from the pad. WLED deepens the colours of its own effects before they reach the LEDs; this does the same without making anything darker. Untick it for the softer, paler colours of earlier versions.</div>
<div class="row" id="aimrow" style="margin-top:10px;display:none"><span>Keys and dials act on</span><select id="aimsel" onchange="setAim(+this.value)"></select></div>
<div class="sub" id="aimhelp" style="display:none">Normally everything goes to all your lights at once. Pick one here, or give a key the <b>Which light</b> action, to change effects, presets and brightness on just that light. The light you pick winks so you can see which it is. The toy has its own choice of light, further down.</div>
</section>

<section id="padsec"><h2>Map your pad</h2>
<div class="sub">Your pad, seen from the front. <b>Press a key or turn a dial</b> and it lights up here. <b>Click one</b> to change what it does.</div>
<div id="modelRow" hidden><label>Which board is this?</label><select id="model"><option value="0">Another S3 board, or not sure</option><option value="1">ESP32-S3 SuperMini</option><option value="2">LILYGO T-Energy-S3 (battery holder on the back)</option></select><div class="sub" id="modelNote"></div></div>
<div class="row" style="margin-top:10px"><button class="sm" id="wizStart" onclick="wizBegin()">Map your pad: press every key and dial in order</button></div>
<div id="wiz" hidden style="margin-top:10px;border:2px solid var(--acc);border-radius:8px;padding:12px">
<b id="wizTitle"></b><div id="wizText" style="margin:6px 0"></div><div class="sub" id="wizFound"></div>
<div class="row" style="margin-top:10px"><button class="sm pri" id="wizNext" onclick="wizNext()"></button><button class="sm" id="wizUndo" onclick="wizUndo()">Undo last key</button><button class="sm" onclick="wizEnd(false)">Cancel</button></div></div>
<div class="pad" id="pad" style="margin-top:12px"></div>
<div class="sub" id="spare" style="margin-top:8px"></div>
<div id="editor" style="margin-top:12px"><div class="grid" id="dials"></div><div class="grid" id="keys" style="margin-top:10px"></div></div>
<div class="row" style="margin-top:10px"><button class="sm" id="addKey" onclick="addKey()">Add key</button><button class="sm" id="showAll" onclick="toggleAll()">Show every key and dial</button></div>
<div class="sub" id="budget" style="margin-top:10px"></div>
<details style="margin-top:10px"><summary>Keys or dials in the wrong order? (wired from the back)</summary>
<div class="row" style="margin-top:10px"><label style="margin:0;flex:0 0 auto">Keys per row</label><select id="padCols" style="flex:0 0 70px"></select><label class="chk" style="margin:0;flex:1"><input type="checkbox" id="dial1Right"> Dial 1 is on the right</label></div>
<div class="row" style="margin-top:8px"><button class="sm" onclick="padFlip(true)">Mirror keys left ↔ right</button><button class="sm" onclick="padFlip(false)">Flip keys top ↔ bottom</button><button class="sm" onclick="dialSwap()">Swap the two dials</button></div>
<div class="sub" style="margin-top:6px">Set <b>Keys per row</b> to match your pad, then press your top-left key. If a different box lights up, mirror or flip until box 1 does. Nothing is rewired: only which pin belongs to which key number changes, and each number keeps its actions. <b>Swap the two dials</b> does the same for the knobs. Then <b>Save</b>.</div></details>
<details><summary>Saving presets from the pad</summary>
<label>"Save to preset" by holding a key</label><select id="presetSave"><option value="1">Only while Dial 1 is pushed in (safe)</option><option value="0">Never from the pad</option><option value="2">Always (holding a key alone saves)</option></select>
<div class="sub">Applies to keys whose hold action is <b>Save current look to preset</b>. To save: push Dial 1 in and keep it in, hold the key for 1.5 s until the blue LED blinks twice, then let go of both.</div></details>
<details id="pinbox"><summary>Wiring checker: every pin</summary>
<div class="sub" style="margin:8px 0">All the board's pins, in pin order (not the pad's layout). Highlighted = changing right now. Outlined = connected to ground (pressed, or a dial resting on a contact).</div>
<div class="pins" id="pins"></div><div class="sub" id="dialdbg" style="margin-top:8px"></div></details>
<div class="sub" style="margin-top:8px">Wiring: each key's other leg and each dial's middle pin go to <b>GND</b>; a dial's push button has its own two pins (one to its push pin, one to GND). <a id="wireA" href="https://btltech1.github.io/btl-macropad/#wiring" target="_blank" rel="noopener">Wiring diagram</a></div>
</section>

<section id="simsec"><h2>Pad simulator</h2>
<div class="sub">The pad on your screen, for a phone or tablet as much as a computer. Tap a key; keep your finger on it for its hold action. Drag your finger round a dial to turn it, tap it to push it, keep your finger on it for its hold action. It uses your saved settings. Tip: add this page to your phone's home screen.</div>
<div class="sim"><div class="simd" id="simd"></div><div class="skeys" id="skeys"></div></div>
</section>

<section><h2>BTL Music <span style="font-size:13px;font-weight:400;color:var(--mute)">Windows PC only</span></h2>
<div class="sub">A small Windows app (no Mac, phone or tablet version) that listens to what your computer is playing and makes the lights follow it, through this pad's <b>Music</b> and <b>Music bars</b> toy modes or straight to the lights by itself. It can also play the other toy modes with your mouse wheel.</div>
<div class="row" style="margin-top:8px"><a href="http://127.0.0.1:8777/" target="_blank" rel="noopener"><button class="sm">Open BTL Music</button></a><a href="https://btltech1.github.io/btl-macropad/#music" target="_blank" rel="noopener"><button class="sm">Download it (Windows)</button></a></div>
<div class="sub" style="margin-top:6px" id="musicin2"></div>
<div class="sub"><b>Open shows "This site can't be reached"?</b> Then BTL Music isn't running on this computer. Open BTL-Music.exe (it's probably in your Downloads folder), give it a few seconds, then refresh that tab. To have it always running, tick "Start with Windows" in its Settings. On a phone, tablet or Mac neither button does anything useful: it's a Windows app.</div></section>
<section><h2>Play with your mouse</h2>
<div class="sub">No dial yet, or just for fun: click the box and your mouse wheel turns the toy dial. Works with any mouse or trackpad on this computer, or drag in the box on a phone.</div>
<div class="mpair"><div><div id="mbox" class="mbox" tabindex="0"><b id="mtitle">Click here to take control</b>
<div class="mrows"><div class="mrow" id="mr1"><kbd>Scroll</kbd> <span id="m1name">toy dial</span><span id="m1what"></span></div><div class="mrow" id="mr2"><kbd>Shift</kbd> + <kbd>Scroll</kbd> or <kbd>A</kbd> <kbd>D</kbd> <span id="m2name">2nd dial</span><span id="m2what"></span></div></div>
<b id="mfind" style="display:none;font-size:20px;color:var(--acc)"></b>
<span id="mhint">Click to start · then click = next mode · right-click = click the 2nd dial · Esc = let go</span><span id="mtouch">Drag left or right to turn · tap = next mode</span></div>
<label class="revl"><input type="checkbox" id="mrev1" onchange="setRev(0,this.checked)"> Reverse this box</label></div>
<div><div id="mbox2" class="mbox"><b>Player 2: drag here</b><span id="b2what">the 2nd dial</span><span style="display:block;margin-top:8px;font-size:13px">Drag left or right to turn · tap = click it</span></div>
<label class="revl"><input type="checkbox" id="mrev2" onchange="setRev(1,this.checked)"> Reverse this box</label></div></div>
<div class="chips" id="mmodes" style="margin-top:10px"></div>
<details id="mhelpbox" style="display:none;margin-top:4px"><summary id="mhelpsum"></summary><div class="sub" id="mhelp" style="margin-top:6px"></div></details>
<div class="row mbtns" style="margin-top:8px"><button class="sm" onclick="webPush(toyDial())">Next mode</button><button class="sm" onclick="webPush(otherDial())">Click the 2nd dial</button><button class="sm" onclick="post('/api/test',{t:'toystop'})">Stop the toy</button></div>
<div class="sub" style="margin-top:6px">Arrow keys work too (Shift + arrows = 2nd dial). Esc or a click outside the box lets go.</div>
<div class="sub" style="margin-top:6px"><b>Two players on one phone:</b> each person drags their own box, at the same time. Facing each other across the phone? Tick <b>Reverse this box</b> on one side so both of you push "away" the same way. <b>On one computer,</b> one person uses the mouse wheel and the other the <kbd>A</kbd> and <kbd>D</kbd> keys (a browser can't tell two mice apart, so a second mouse just moves the same dial). Or open this page on a second computer or phone and tick this there: <label style="white-space:nowrap"><input type="checkbox" id="mp2" onchange="setP2(this.checked)"> this device is player 2</label></div>
</section>


<section id="patsec"><h2>Patterns and toys</h2>
<div class="patstrip" aria-hidden="true"></div>
<div class="sub">Browse light patterns and light toys on the <b>BTL Patterns</b> website, try them on a virtual strip, then press <b>Play on my lights</b> there: this page opens and plays it on your lights.</div>
<div class="row" style="justify-content:flex-start;gap:8px;margin-top:10px;flex-wrap:wrap"><a class="patbtn" id="patopen" href="https://btlstudios.org/patterns/" target="_blank" rel="noopener">Browse light patterns</a><a class="patbtn alt" href="https://btlstudios.org/patterns/#/toys" target="_blank" rel="noopener">Light toys</a></div>
<div id="patplayer" class="patplayer" hidden><div id="patnow"></div><div class="row" style="justify-content:flex-start;gap:8px;margin-top:8px"><button type="button" id="patgo" hidden>Play it</button><button type="button" id="patnext" hidden>Next</button><button type="button" id="patstop">Stop</button></div>
<div class="sub" id="patnote" style="margin-top:6px">It plays where your light toy plays (same light, same part of the strip). The pattern runs in this page, so keep it open (on a phone, keep the screen on). The brightness dial still works; a key for another look stops it.</div></div>
<div class="patplayer" id="patsaved"><b>On this pad</b>
<div class="sub" style="margin-top:4px">Patterns saved here play from the pad itself: no page open, no internet. A new pad comes with a few. To add one, quickest: press <b>Copy for my pad</b> on the BTL Patterns website, then paste it into the box below. Or use <b>Save to my pad</b> there, or load a board file (.btlp) you downloaded. <b>No internet where your lights are?</b> While you have it, star the patterns you like on the website, open Favourites there and press <b>One file for my pad</b>. Later, load that one file here: every pattern in it goes on. To step through them from the pad, give a key the action <b>Next stored pattern</b>.</div>
<div id="patlist" style="margin-top:8px"></div>
<div class="row" style="justify-content:flex-start;gap:8px;margin-top:8px"><input type="text" id="patpaste" placeholder="Paste a pattern here (Ctrl+V)" style="flex:1 1 220px" autocomplete="off"><button type="button" class="sm" id="patfilebtn">Load a board file</button><input type="file" id="patfile" hidden><span class="sub" id="patsavemsg"></span></div><div id="patset" hidden style="margin-top:8px"></div></div>
</section>

<section><h2>Notepad</h2>
<div class="sub">Seen a look you like? Give a key the <b>Notepad: remember this look</b> action (its hold is a good place). Pressing it writes down what the main light is showing: effect, palette, colours, speed and brightness, or the toy mode if the toy is playing. The blue LED blinks 3 times. Notes stay through unplugging and updates; the newest is on top. Handy with a WLED playlist that plays effects at random: when one you like comes up, note it, so you can find it again.</div>
<div id="looks" style="margin-top:8px"></div>
<div class="row" style="margin-top:8px"><button class="sm" onclick="lookAdd()">Note what's showing now</button></div>
</section>

<section><h2>Light toy</h2>
<label>Mode it starts in</label><select id="toyMode"></select>
<label>Modes the toy dial's push steps through, in order (the blue LED blinks the number)</label><div id="toyOrder"></div>
<label>Quick pushes of the toy dial (one push always steps to the next mode)</label><select id="toyClicks"><option value="2,3">2 pushes = next light, 3 = back to the first mode</option><option value="3,2">2 pushes = back to the first mode, 3 = next light</option><option value="0,3">3 pushes = back to the first mode</option><option value="0,2">2 pushes = back to the first mode</option><option value="2,0">2 pushes = next light</option><option value="0,0">Off</option></select>
<label>Plays on</label><select id="toyTarget"></select>
<div class="sub" style="margin-top:4px">"Same picture" scales the toy to each light. "One long strip" joins your lights end to end, in the order of the Lights list, so the light travels from one to the next. Give a key the <b>Toy: next light (or all)</b> action to switch while you play.</div>
<div id="finderbox" class="row" style="display:none;margin-top:12px;padding:10px;border:1px solid var(--acc);border-radius:8px"><b id="finderled"></b><span><button class="sm" onclick="useFinder('from')">Toy starts here</button> <button class="sm" onclick="useFinder('to')">Toy ends here</button> <button class="sm" onclick="useFinder('wall')">Corner here</button></span></div>
<label style="margin-top:14px">Where the toy plays, and where the strip turns a corner</label>
<div class="sub">For each light: which LEDs the toy uses (the rest stay dark while it plays), and the LED numbers where the strip goes round a corner. <b>Music bars</b> treat the corners as walls. Use the <b>LED finder</b> mode to find the numbers: it lights one LED that you move with the toy dial (the other dial moves 10 at a time), shows its number above, and the buttons fill it in here. WLED counts from 0. Remember to save.</div>
<div id="strips"></div>
<label>Music bars with corners</label><select id="barRepeat" onchange="C.barRepeat=this.value=='1';touch()"><option value="0">Share the bars out across the walls (no bar goes round a corner)</option><option value="1">Every wall shows all the bars</option></select>
<label class="chk" style="margin-top:12px"><input type="checkbox" id="toyFlip"> Flip the toy end for end (everything runs the other way along the strip: Music bars fill the other way, Pac-Man starts from the other end)</label>
<div class="sub" style="margin-top:12px">The lights' normal effects (not the toy) can run the other way too: <button class="sm" onclick="revFx(true)">Run them the other way</button> <button class="sm" onclick="revFx(false)">Back to normal</button> A WLED preset with its own direction saved sets it back when you pick it.</div>
<label class="chk" style="margin-top:12px"><input type="checkbox" id="toyDual"> While the toy plays, the other dial plays too</label>
<label class="chk" style="margin-top:12px"><input type="checkbox" id="selfPlay"> Games play themselves until you join in</label>
<div class="sub">For every game (Pinball needs 60 LEDs or more). Turn a dial or press a game key and you're playing; leave it for 15 seconds and the game carries on by itself. It keeps going until you stop it, so leave this off on a battery pad.</div>
<details class="sub"><summary style="cursor:pointer">What the other dial does in each mode</summary><div>Follow: a second player from the far end. Draw &amp; erase: an eraser head from the far end (click the dial to switch to trail length and back). Paint: how long the paint lasts (turn down for a fading tail, all the way up = forever). Swarm: a second swarm. Fireworks: a second launcher at the far end. Campfire: douses the fire. Spring: moves where it's tied (the band keeps bouncing as it's pulled along). Ball, Swing: tail length. Bounce: gravity. Rain, Rain vs Fire: how much. When the toy stops it's back to its normal job (brightness); while playing, double-click it to switch (1 blink = normal job, 2 = toy).</div></details>
<div class="sub" style="margin-top:6px">Push the toy dial to start the toy; push again for the next mode. With the toy off, turning it shifts the colour of what's showing. The mode that's playing has its own <b>How it works</b> box under <b>Play with your mouse</b>.</div>
<details class="sub" style="margin-top:6px"><summary style="cursor:pointer">How every mode works</summary><div id="modehelp"><p data-mode="Ball"><b>Ball</b>: flick it and it flies and bounces.</p><p data-mode="Follow"><b>Follow</b>: tracks the dial.</p><p data-mode="Paint"><b>Paint</b>: leaves a trail.</p><p data-mode="Fireworks"><b>Fireworks</b>: flick to launch (harder = higher), turn to steer.</p><p data-mode="Swing"><b>Swing</b> (an extra: not on the dial, start it from a key or the website): turn in rhythm to pump it higher.</p><p data-mode="Spring"><b>Spring</b>: turn to stretch, stop to let it snap back.</p><p data-mode="Bounce"><b>Bounce</b>: turn one way to throw the ball up, the other way to slam it down so it bounces higher.</p><p data-mode="Campfire"><b>Campfire</b>: turn to stoke the fire.</p><p data-mode="Rain and wind"><b>Rain</b>: the dial blows the wind.</p><p data-mode="Swarm"><b>Swarm</b>: fireflies chase the dial.</p><p data-mode="Rain vs Fire"><b>Rain vs Fire</b>: the dial moves where they clash; near the ends it explodes.</p><p data-mode="Draw & erase"><b>Draw &amp; erase</b>: every LED you pass flips on or off, so going back over your trail erases it.</p><p data-mode="Laser pointer"><b>Laser pointer</b>: one red dot, no trail; flick to make it dart (cats chase it).</p><p data-mode="Pac-Man"><b>Pac-Man</b>: plays by itself, like the WLED effect. Pac-Man (yellow) runs up the strip from the first LED eating the white dots, with four ghosts close behind in a tight row. At a blinking orange power dot the ghosts turn blue and everything turns round: they run back to the start with him behind them, and all flash white together once the first of them is nearly there. Left alone, nobody catches anybody. Turn the toy dial one way and he speeds up, up to a third faster, easing back over a couple of seconds once you stop: enough to catch a ghost or two on the way back. When he eats one, everything stops for a second, and the ghost becomes a pair of pale eyes that hurries home past the others. Turn the dial the other way and he slows down, gently (a few clicks back won't get him caught); keep at it while they're chasing him and they catch him, and the game starts over. Back at the start all four ghosts return in their colours; after the last power dot at the far end, all the dots return too.</p><p data-mode="Beams"><b>Beams</b>: plays by itself. Beams in random colours, lengths and speeds cross the strip from both ends. Where two overlap they blend into a new colour (red + green = yellow) instead of washing out to white, and they slow down while passing through each other. Turn the toy dial to make them slower (down to a crawl) or faster; the other dial sets how many beams are on the strip, one click per beam, 1 to 20. Hold the toy dial to stop.</p><p data-mode="Fusion"><b>Fusion</b>: plays by itself until you join in. A few big coloured balls drift and bounce off each other, and every bump blends their colours toward each other: sparks in the colour they're heading for fly off the bump. Once two balls are close enough in colour they merge into one bigger ball, with a ring of sparks. A ball that grows to five turns unstable and flickers: it absorbs nothing more and just bounces. About one in three shatters straight away into small ones in fresh colours; the rest take one or two more hits first. Turn the toy dial and the nearest ball becomes yours (it gets a white core): flick it at the others. Yours absorbs much more easily, so ram something once or twice and it's swallowed; grow until you burst. Leave the dial alone for a few seconds and your ball goes back to drifting. The other dial sets how fast the rest move.</p><p data-mode="Pinball"><b>Pinball</b>: each dial is a paddle (white with red edges) at one end of the strip. Push a paddle into the balls to knock them about; they bounce off each other and off the paddles. The plunger: keep turning a paddle backwards into its own corner and it winds up (it turns red). It stays wound for as long as you leave it there; turn the dial back the other way and it fires out, a short way only (about two and a half feet at most). The ball that launch hits turns hot and flies straight through the other balls, mixing colours as it passes. New balls (up to 10): a hot ball that reaches the other paddle while still hot pops one out there, and a ball left resting against a paddle for 3 seconds (it pulses faster and faster) buds one off. Pack every ball into one solid block, in the middle or by shoving them all the way to one side, and hold it: the block heats up to white, locks in and starts shaking, then white light with specks of colour spreads out from the block to fill the whole strip and dissolves away; then a fresh set is served.</p><p data-mode="Pong"><b>Pong</b>: a white ball flies between a blue paddle at one end and an orange one at the other. A paddle resting at its end is an open goal: flick your dial (either way) to swing it out as the ball arrives. The harder you swing, the faster the ball goes back, and it slows as it rolls like a real ball, so soft shots and smashes both work. Miss and the other side scores; the score shows as dots at each end between points. First to 5 wins. The computer plays the orange end until someone turns the second dial.</p><p data-mode="Music"><b>Music</b>: the lights follow what a computer is playing. It needs the BTL Music app running on that computer (same Wi-Fi); the app listens to the sound and tells the pad what it hears, and each thing gets its own light: once it has the song's beat, every beat sends two soft pulses out from the middle (bigger on the first beat of the bar) and a bass hit is a swell in the middle; a clap or snare opens a few pastel blooms, hi-hats are faint single glints, a soft note opens a slow bloom, and a chord change sweeps a new colour along the strip. Between hits the strip glows in the chord's colour and brightens as the music swells. The toy dial makes the hits bigger and a little brighter, or smaller and dimmer; the other dial sets the glow (all the way down = hits only). It is calm on purpose: nothing flashes white, everything fades in and out, each kind of event shows at most about three times a second however fast the music is, and the strip never drops to black between hits. With no app running you get one slow breathing dot in the middle. <span id="musicin"></span></p><p data-mode="LED finder"><b>LED finder</b>: for setting up. One bright LED that you move with the toy dial, one LED a click (the other dial moves ten; click it to switch between a white and a red light), with a faint mark every 50 LEDs. The page shows its number, ready to fill in where the toy starts and ends or where the strip turns a corner.</p><p data-mode="Matrix"><b>Matrix</b>: plays by itself. Green code rain: bright pale-green heads fall along the strip from the far end, leaving green trails that fade and flicker. The toy dial sets how fast it falls, the other dial how many drops are falling; click the other dial and it sets how long the trails are instead (click again to go back). Tick "Flip the toy end for end" if it falls the wrong way on your strip.</p><p data-mode="Music bars"><b>Music bars</b>: the same app, drawn as level bars. The strip is split into sections with dark LEDs between them, and each section is a bar for one pitch range, bass at the start of the strip through to treble at the end, red through to violet. A bar fills with how loud its range is; a brighter LED hangs at its recent peak and sinks slowly. The toy dial sets how tall the bars reach, the other dial how many bars there are (2 to 8, 6 to start).</p></div></details>
</section>

<section><h2>Settings</h2>
<label>Wi-Fi power</label><select id="wifiPower"><option value="0">Full (longest range)</option><option value="1">Automatic (as low as the signal allows)</option><option value="2">Medium</option><option value="3">Low (same room as the router)</option><option value="4">Lowest (right next to the router)</option></select>
<div class="sub" id="wifiNow"></div>
<div id="sleepBox" hidden><label>Sleep when idle (battery pads): minutes, 0 = never</label><input type="number" id="sleepMin" min="0" max="240" step="1" placeholder="0">
<div class="sub">For a pad running on a battery. Any number of minutes from 1 to 240 (4 hours); 0 keeps it awake. After this long with no press, the pad switches its Wi-Fi off and sleeps; this page can't reach it until it wakes. Press any key or turn a dial to wake it: it takes a few seconds to rejoin Wi-Fi, and that first press does nothing else. It never sleeps while a toy or pattern is playing, or while a computer is using it as a keyboard.</div>
<label>Battery level pin</label><select id="batPin"></select>
<label>What it measures</label><select id="batMode"><option value="0">The board's 5V pin (S3 or C3 SuperMini with a battery added)</option><option value="1">The battery itself (boards with a battery reading built in)</option></select>
<div class="sub" id="batNow"></div>
<div class="sub">Optional. Shows the battery level at the top of this page (it reads a little high while charging) and, when it measures the 5V pin, keeps the pad awake while it's on USB power. Wiring for the 5V pin: two 100 kΩ resistors in a row from the board's <b>5V</b> pin to <b>GND</b>, and a wire from the point between them to the pin picked here. Never wire 5V or a battery straight to a pin. Changing the pin restarts the pad.</div></div>
<details id="otherBox"><summary>Other lights (Shelly plugs and similar)</summary>
<label><input type="checkbox" id="otherAll"> Include these when a key switches all WLED lights on or off</label>
<div class="sub">Off unless you tick it. Works with the "All WLED lights on", "off" and "on/off" actions.</div>
<label>Web addresses that turn them off (one per line)</label><textarea id="otherOff" rows="4" placeholder="http://192.168.1.106/rpc/Switch.Set?id=0&on=false"></textarea>
<label>Web addresses that turn them on (one per line)</label><textarea id="otherOn" rows="4" placeholder="http://192.168.1.106/rpc/Switch.Set?id=0&on=true"></textarea><div id="othershelly"></div>
<div class="sub" id="otherNow"></div>
<div class="sub">Each address is what you'd open in a browser to switch that light. For a newer Shelly (Plus, Pro, Gen3): <code>/rpc/Switch.Set?id=0&amp;on=false</code> after its address; for an older Shelly: <code>/relay/0?turn=off</code>. Open one in your phone's browser first: if the light switches, it will work here. A light that doesn't answer makes the pad's LED blink three times.</div>
</details>
<label>Settings page password (optional; user name "btl")</label><input type="password" id="pagePass" placeholder="No password">
<details><summary>Change Wi-Fi network</summary>
<label>Wi-Fi name</label><input type="text" id="wssid"><label>Wi-Fi password</label><input type="password" id="wpass">
<div class="row" style="margin-top:8px"><button class="sm" onclick="saveWifi()">Save Wi-Fi &amp; restart</button></div></details>
<details id="updbox"><summary id="updsum">Update firmware</summary>
<div class="sub" id="fwinfo" style="margin:8px 0"></div>
<div class="row"><button class="sm" id="updcheck" onclick="updCheck()">Check for updates</button><button class="sm pri" id="updgo" onclick="updRun()" hidden>Update now</button></div>
<div style="margin-top:6px"><span id="updok" class="updok" aria-hidden="true">✓</span><span id="updmsg" class="sub"></span></div><div class="pbar" id="updbarw" hidden><i id="updbar"></i></div>
<details><summary>Or install from a file</summary>
<div class="sub" style="margin:8px 0">Choose a BTL Macropad update file (.bin). Your settings are kept.</div>
<input type="file" id="fw" accept=".bin"><div class="row" style="margin-top:8px"><button class="sm" onclick="upload()">Upload update</button></div><div id="upst" class="sub"></div></details></details>
<details><summary>Factory reset</summary>
<div class="sub" style="margin:8px 0">Erases Wi-Fi and all button settings. Can't open this page? Push both dials in at the same time and keep them in for 10 seconds. No dials on your pad? Plug it into a computer and reinstall from the install page, choosing to erase the device.</div>
<button class="sm bad" onclick="factory()">Erase everything</button></details>
</section>
</main>
<div id="bar"><div class="in"><span id="msg"></span><button class="pri" onclick="save()">Save</button></div></div>
<script>
// Opened as btl-macropad.local, the page moves to the pad's number (http://192.168.x.x/) once it knows it.
// On Windows, looking the .local name up again after a minute or so can take 10-30 s, and every request
// waited for it (dials and the simulator felt stuck). This page's saved choices come along in the address.
const KEEP=["btlP2","btlRev","updLater"];
(()=>{try{const q=new URLSearchParams(location.search),k=q.get("keep");if(k){const o=JSON.parse(k);KEEP.forEach(n=>{if(typeof o[n]=="string"&&localStorage.getItem(n)==null)localStorage.setItem(n,o[n])});history.replaceState(null,"",location.pathname+location.hash)}}catch(e){}})();
function goByNumber(ip){
  if(!/\.local$/i.test(location.hostname)||!/^(\d{1,3}\.){3}\d{1,3}$/.test(ip||"")||ip=="0.0.0.0")return;
  let keep={};try{KEEP.forEach(n=>{const v=localStorage.getItem(n);if(v!=null)keep[n]=v})}catch(e){}
  const qs=Object.keys(keep).length?"?keep="+encodeURIComponent(JSON.stringify(keep)):"";
  location.replace("http://"+ip+location.pathname+qs+location.hash);
}
const $=s=>document.querySelector(s);
const ACTS=[["none","Nothing"],["preset","WLED preset"],["save","Save current look to preset"],["cycle","Cycle through presets"],["all","All WLED lights on/off"],["allon","All WLED lights on"],["alloff","All WLED lights off"],["light","One light on/off"],["bri","Set brightness"],["color","Set color"],["fx","Set effect"],["fxnext","Next effect"],["fxprev","Previous effect"],["pal","Set palette"],["toy","Start light toy"],["toynext","Next toy mode"],["toystop","Stop light toy"],["patplay","Play a stored pattern (pick which)"],["patnext","Next stored pattern (saved on this pad)"],["toylight","Toy: next light (or all)"],["sleep","Sleep timer: all lights off after a set time"],["pause","Pause / resume motion (toy and all lights)"],["note","Notepad: remember this look"],["music","WLED music effect on/off"],["btlmusic","BTL Music on/off"],["mirror","Other lights copy the main light (on/off)"],["aim","Which light: step to the next (hold + key 1-9 = jump to it)"],["aimlight","Which light: pick one"],["url","Call a web address (Shelly, etc.)"],["json","Custom WLED command"],["keys","Keyboard: press a shortcut"],["type","Keyboard: type text"],["media","Keyboard: volume / media key"]];
const KBACT=["keys","type","media"],MEDIA=[["volup","Volume up"],["voldown","Volume down"],["mute","Mute"],["play","Play / pause"],["next","Next track"],["prev","Previous track"],["stop","Stop"]];
const KBNOTE="Only on a pad that's plugged into the computer with its USB cable. Only a real press on the pad sends keys: Test and the pad on this page don't.";
const ROLES=[["none","Nothing"],["bri","Brightness"],["toy","Light toy (move the light)"],["speed","Effect speed"],["fx","Step through effects"],["pal","Step through palettes"],["ix","Effect setting: intensity"],["c1","Effect setting: custom 1 (e.g. Hourglass colours)"],["c2","Effect setting: custom 2"],["c3","Effect setting: custom 3"],["vol","Computer volume (USB keyboard)"]];
const SLIDERS={ix:"The effect's 2nd slider in WLED (called Intensity, or the effect's own name for it). Stops at the ends.",c1:"The effect's 3rd slider in WLED. On PS Hourglass this is the colour mode: set Change per click to 32 to step through the 8 colour modes. Goes round from the end back to the start.",c2:"The effect's 4th slider in WLED. Goes round from the end back to the start.",c3:"The effect's 5th slider in WLED (it only goes from 0 to 31). Goes round from the end back to the start."};
// WLED's sound-reactive effects that suit a strip (ids are fixed in WLED)
const MUSICFX=[[132,"Gravimeter (volume bar)"],[156,"Gravcenter"],[157,"Gravcentric"],[158,"Gravfreq"],[159,"DJ Light"],[137,"Freqwave"],[138,"Freqmatrix"],[141,"Freqpixels"],[140,"Waterfall"],[130,"Juggles"],[131,"Matripix"],[135,"Midnoise"],[136,"Noisemeter"],[128,"Pixels"],[129,"Pixelwave"],[133,"Plasmoid"],[134,"Puddles"],[144,"Puddlepeak"],[148,"Ripple Peak"],[143,"Noisefire"],[145,"Noisemove"],[163,"Blurz"],[185,"Rocktaves"]];
const TOYS=["Ball (flick it)","Follow","Paint",null,"Fireworks (flick to launch)","Swing (pump it)","Spring (stretch and let go)","Bounce (throw it up, slam it down)","Campfire (stoke it)","Rain and wind","Swarm (fireflies)","Rain vs Fire","Draw & erase","Laser pointer (one red dot)","Pac-Man (eat the pellets, dodge the ghosts)","Beams (dials set speed and how many)","Fusion (ram, blend, absorb, burst)","Pinball (a paddle on each dial)","Pong (swing out to hit it back, push into your wall twice for ice)","Music (needs the BTL Music app)","Music bars (level bars, needs the BTL Music app)","Matrix (green code rain)","LED finder (for setting up)","Colour drop (turn to match colours and pop them)","Stacker (press a key to stop the bar)","Simon (repeat the colours on Keys 1-4)","Rhythm (press the matching key as each colour lands)","Breakout (wind down, swing up into the ball)","Invaders (a key fires at them)","Missile command (aim each side with its dial, stop to fire)","Jump (a key jumps the barrels)","Tug of war (spin your dial fast)","Lander (tap to thrust through the gaps, strip hung straight up)","Kaboom (slide the bucket under what falls)","Egg catch (move down with the egg to catch it gently, strip hung straight up)"];
const AUTO=[9,10,11,14,15,16,19,20,21];// these play by themselves and never time out
function toyOpts(s,sel){const a=el("optgroup",{label:"You play these (they stop when left alone)"}),b=el("optgroup",{label:"Run on their own (until you stop them)"});
  TOYS.forEach((n,i)=>{if(n)(AUTO.includes(i)?b:a).append(opt(i,n,sel))});s.append(a,b)}
let C=null,M=null,FX=[],PAL=[],PRE={},FOUND=[],NAMES={},LEDS={},dirty=false;
const lname=h=>NAMES[h]||h;
function el(t,a={},...k){const e=document.createElement(t);for(const[x,v]of Object.entries(a)){if(x=="on")for(const[ev,f]of Object.entries(v))e.addEventListener(ev,f);else if(x in e&&x!="list")e[x]=v;else e.setAttribute(x,v)}for(const c of k)if(c!=null)e.append(c);return e}
function opt(v,t,sel){const o=el("option",{value:v},t);if(String(v)===String(sel))o.selected=true;return o}
function msg(t,c){const m=$("#msg");m.textContent=t;m.className=c||""}
function touch(){dirty=true;msg("Unsaved changes","");budget();if(C){renderPad();renderModes()}}
function budget(){if(!C||!M)return;const used=new Set();C.dials.forEach(x=>[x.a,x.b,x.sw].forEach(p=>{if(p>=0)used.add(p)}));C.keys.forEach(k=>{if(k.pin>=0)used.add(k.pin)});
  const safe=okPins().length,free=okPins().filter(p=>!used.has(p)).length,b=$("#budget");b.innerHTML="";
  b.append(el("b",{},"Pins: "+used.size+" in use, "+free+" safe pin"+(free==1?"":"s")+" free on this "+M.boardName+". "),
    // the pad takes at most M.maxKeys keys, whatever the pins would allow (an S3 has 18 safe pins, the limit is 15)
    (()=>{const mk=M.maxKeys||15,f=n=>Math.min(mk,n);return "Each dial uses 3 pins, each key uses 1, so this board fits 2 dials + "+f(safe-6)+" keys, 1 dial + "+f(safe-3)+" keys, or "+f(safe)+" keys"+(safe>mk?" (the pad takes up to "+mk+" keys)":"")+". "})(),
    "Want more keys than pins? A key matrix (keys wired in rows and columns, one diode per key) could fit up to "+(Math.floor(safe/2)*Math.ceil(safe/2))+", but it isn't supported yet: ",
    el("a",{href:"https://github.com/BTLtech1/btl-macropad/issues",target:"_blank"},"request it on GitHub"),".")}
// Patterns: "Play on my lights" on the BTL Patterns website opens this page at #patterns/<route>. A hidden
// copy of the website's player.html plays it, sealed off (it's an https page and can't reach anything on
// your home network), and sends each frame here by postMessage; this page passes the newest one to the pad
// (/api/frame), dropping any that pile up, so the lights never lag behind. #toy/<n> starts a light toy:
// those run on the pad itself.
const PAT_URL="https://btltech1.github.io/btl-macropad/patterns/",PAT_ORIGIN="https://btltech1.github.io";
let patFrame=null,patBusy=false,patNext=null,patStart=false,patLen=0,patRoute="",patReady=false,patMode="play",patDials=0;
function patShow(text,ask,many,toy){$("#patplayer").hidden=false;$("#patnote").hidden=!!toy;$("#patnow").textContent=text;$("#patgo").hidden=!ask;$("#patnext").hidden=!many;$("#patstop").hidden=!!ask}
function patPlay(route,ok){patRoute=route;patShow("Getting the pattern…");
  if(!patFrame){patFrame=el("iframe",{src:PAT_URL+"player.html",title:"BTL Patterns player",referrerpolicy:"no-referrer",style:"display:none"});document.body.append(patFrame)}
  patMode="play";if(patReady)patSay({type:"play",route,ok:!!ok});else patFrame._pending={type:"play",route,ok}}
// Save to my pad: the website's player turns the pattern into a board file, this page hands it to the pad.
function patSave(route,ok){patRoute=route;patMode="save";patShow("Getting the pattern ready for the pad…",false,false,true);$("#patstop").hidden=true;
  if(!patFrame){patFrame=el("iframe",{src:PAT_URL+"player.html",title:"BTL Patterns player",referrerpolicy:"no-referrer",style:"display:none"});document.body.append(patFrame)}
  if(patReady)patSay({type:"compile",route,ok:!!ok});else patFrame._pending={type:"compile",route,ok}}
async function patStore(id,bytes,name){
  try{const r=await post("/api/patterns/save",{id,file:patB64(bytes)});
    if(r.ok){patShow("Saved to the pad: "+name+". Press Play in the list, or use a key set to Next stored pattern.",false,false,true);$("#patstop").hidden=true}
    else patShow("Couldn't save "+name+": "+(r.err||"the pad said no"),false,false,true)}
  catch(e){patShow("Couldn't save "+name+": "+e.message,false,false,true)}
  loadStored()}
let STORED=[];   // the patterns stored on the pad [{id,name}], for "Play a stored pattern"
async function loadStored(){const box=$("#patlist");if(!box)return;let d;try{d=await api("/api/patterns")}catch(e){box.textContent="";return}
  const had=JSON.stringify(STORED);STORED=d.patterns.map(p=>({id:p.id,name:p.name}));if(C&&had!=JSON.stringify(STORED))renderKeys();
  box.innerHTML="";
  if(!d.patterns.length){box.append(el("div",{class:"sub"},"Nothing saved yet."));return}
  d.patterns.forEach(p=>{const on=d.playing==p.id;
    const play=el("button",{type:"button",class:"sm"},on?"Stop":"Play");
    play.onclick=async()=>{play.disabled=true;try{if(on)await post("/api/frame/stop",{});else{const r=await post("/api/patterns/play",{id:p.id});if(!r.ok)$("#patsavemsg").textContent=r.err||"It didn't start"}}catch(e){}loadStored()};
    const rm=el("button",{type:"button",class:"sm"},"Remove");
    rm.onclick=async()=>{if(rm.dataset.sure!="1"){rm.dataset.sure="1";rm.textContent="Remove: sure?";setTimeout(()=>{rm.dataset.sure="";rm.textContent="Remove"},3000);return}await post("/api/patterns/delete",{id:p.id}).catch(()=>{});loadStored()};
    box.append(el("div",{class:"row",style:"justify-content:flex-start;gap:8px;margin:4px 0;align-items:center"},el("span",{style:"flex:1 1 auto"},(p.flashing?"⚠ ":"")+p.name+(on?"  (playing"+(d.own?(d.frameMs?", "+d.own+(d.own==1?" light plays":" lights play")+" its own copy":" on the lights themselves: they carry on if the pad is off"):"")+(d.frameMs?", "+Math.round(d.frameMs)+" ms a frame":"")+")":"")),play,rm))});
  box.append(el("div",{class:"sub"},d.patterns.length+" of "+d.max+" saved."+(d.error?" Last problem: "+d.error:"")))}
$("#patfilebtn").onclick=()=>$("#patfile").click();
// A board file from a .btlp file or pasted from the website's Copy for my pad ("BTLP:" + the file in base64)
async function patStoreBytes(b){const msg=$("#patsavemsg");
  try{if(b.length>24576)throw new Error("That's too big for a board pattern.");
    if(b[0]!=0x42||b[1]!=0x54||b[2]!=0x4c||b[3]!=0x50)throw new Error("That isn't a board pattern.");
    const n=b[5]|(b[6]<<8),meta=JSON.parse(new TextDecoder().decode(b.subarray(7,7+n)));
    if(!/^[a-z0-9-]{1,48}$/.test(meta.id||""))throw new Error("The pattern has no proper name.");
    msg.textContent="Saving…";const r=await post("/api/patterns/save",{id:meta.id,file:patB64(b)});msg.textContent=r.ok?"Saved: "+(meta.name||meta.id)+(meta.flashing?" (⚠ it flashes)":""):"Couldn't save it: "+(r.err||"the pad said no")}
  catch(x){msg.textContent=x.message}loadStored()}
// One file with several patterns (the website's One file for my pad): "BTLS", 1, how many, then each one's length
// (two bytes, low first) and its board file. Saves them one after another. When they don't all fit it asks first:
// only what fits, or take some off (the ones no key uses go first).
function patSplit(b){const out=[];let at=6;if(b[4]!=1)throw new Error("This file is from a newer website: update the pad first.");
  for(let i=0;i<b[5];i++){const n=b[at]|(b[at+1]<<8),f=b.subarray(at+2,at+2+n);if(n<8||f.length!=n)throw new Error("That file is damaged: download it again.");
    const meta=JSON.parse(new TextDecoder().decode(f.subarray(7,7+(f[5]|(f[6]<<8)))));if(!/^[a-z0-9-]{1,48}$/.test(meta.id||""))throw new Error("A pattern in it has no proper name.");
    out.push({id:meta.id,name:String(meta.name||meta.id).slice(0,48),flashing:!!meta.flashing,file:f});at+=2+n}
  if(!out.length)throw new Error("There are no patterns in that file.");return out}
async function patSet(b){const msg=$("#patsavemsg"),box=$("#patset");box.hidden=true;box.innerHTML="";
  let L,d;try{L=patSplit(b);d=await api("/api/patterns")}catch(x){msg.textContent=x.message;return}
  const isIn=id=>L.some(p=>p.id==id),has=id=>d.patterns.some(p=>p.id==id),over=d.patterns.length+L.filter(p=>!has(p.id)).length-d.max;
  if(over<=0)return patSetGo(L,[]);
  const keys=JSON.stringify(C&&C.keys||[]),used=id=>keys.includes('"s":'+JSON.stringify(id)),off=d.patterns.filter(p=>!isIn(p.id)).reverse().sort((a,c)=>used(a.id)-used(c.id)).slice(0,over);
  let room=d.max-d.patterns.length;const fit=L.filter(p=>has(p.id)||room-->0);
  const names=l=>l.map(p=>p.name+(used(p.id)?" (a key plays it)":"")).join(", "),go=(t,f)=>el("button",{type:"button",class:"sm",on:{click:()=>{box.hidden=true;f()}}},t);
  msg.textContent="";box.append(el("div",{},"They don't all fit: a pad holds "+d.max+". To make room, "+(off.length==1?"this one comes":"these come")+" off the pad: "+names(off)+"."),
    el("div",{class:"row",style:"justify-content:flex-start;gap:8px;margin-top:8px"},go("Take "+(off.length==1?"it":"them")+" off and save "+(L.length==1?L[0].name:"all "+L.length),()=>patSetGo(L,off)),fit.length?go("Only save the "+fit.length+" that fit"+(fit.length==1?"s":""),()=>patSetGo(fit,[])):"",go("Cancel",()=>{})));box.hidden=false}
async function patSetGo(L,off){const msg=$("#patsavemsg"),bad=[],btn=$("#patfilebtn");let n=0;btn.disabled=true;
  try{for(const p of off)await post("/api/patterns/delete",{id:p.id});
    for(const p of L){msg.textContent="Saving "+(n+bad.length+1)+" of "+L.length+": "+p.name+"…";
      try{const r=await post("/api/patterns/save",{id:p.id,file:patB64(p.file)});if(r.ok)n++;else bad.push(p.name+" ("+(r.err||"the pad said no")+")")}catch(x){bad.push(p.name+" ("+x.message+")")}}
    const fl=L.filter(p=>p.flashing).map(p=>p.name);
    msg.textContent="Saved "+n+" of "+L.length+"."+(bad.length?" Not saved: "+bad.join(", ")+".":"")+(fl.length?" ⚠ Flashing: "+fl.join(", ")+".":"")}
  catch(x){msg.textContent=x.message}btn.disabled=false;loadStored()}
$("#patfile").onchange=async e=>{const f=e.target.files[0];e.target.value="";if(!f)return;
  const top=new Uint8Array(await f.slice(0,4).arrayBuffer());if(String.fromCharCode(...top)=="BTLS"&&f.size<4e5){patSet(new Uint8Array(await f.arrayBuffer()));return}
  if(f.size>24576){$("#patsavemsg").textContent="That file is too big for a board pattern.";return}
  patStoreBytes(new Uint8Array(await f.arrayBuffer()))};
$("#patpaste").addEventListener("input",e=>{const t=e.target.value.trim().replace(/^BTLP:/,"").replace(/\s+/g,"");if(t.length<16)return;e.target.value="";
  let b;try{const s=atob(t);b=new Uint8Array(s.length);for(let i=0;i<s.length;i++)b[i]=s.charCodeAt(i)}catch(x){$("#patsavemsg").textContent="That isn't a pattern copied from the website.";return}
  patStoreBytes(b)});
function patSay(m){try{patFrame.contentWindow.postMessage(Object.assign({btlfx:1},m),PAT_ORIGIN)}catch(e){}}
function patB64(u){let s="";for(let i=0;i<u.length;i+=0x8000)s+=String.fromCharCode.apply(null,u.subarray(i,i+0x8000));return btoa(s)}
async function patSend(){if(patBusy||!patNext)return;const rgb=patNext;patNext=null;patBusy=true;
  try{const st=patStart;patStart=false;const j=await api("/api/frame?dials="+patDials+(st?"&start=1":""),{method:"POST",headers:{"Content-Type":"text/plain"},body:patB64(rgb)});
    if(!j.ok){patSay({type:"stopped",why:j.stopped});patShow(j.stopped||"Stopped on the pad")}
    else{if(j.len&&j.len!=patLen){patLen=j.len;patSay({type:"pad",len:patLen})}
      if(patDials&&(j.d||j.d2||j.t2))patSay({type:"input",turn:j.d|0,turn2:j.d2|0,tap2:!!j.t2})}}catch(e){}   // a played pattern: the pad's dials go back to it
  patBusy=false;if(patNext)patSend()}
window.addEventListener("message",async e=>{if(!patFrame||e.source!==patFrame.contentWindow||e.origin!==PAT_ORIGIN)return;const m=e.data||{};if(!m.btlfx)return;
  if(m.type=="hello"){let s=lastSt;if(!s)try{s=await api("/api/status")}catch(x){}patLen=(s&&s.frameLen)||patLen||60;patReady=true;patSay({type:"pad",len:patLen});
    const p=patFrame._pending;if(p){patFrame._pending=null;patSay({type:p.type||"play",route:p.route,ok:!!p.ok})}}
  else if(m.type=="compiled"&&ArrayBuffer.isView(m.file)&&m.file.length<=24576&&/^[a-z0-9-]{1,48}$/.test(m.id||"")){patStore(m.id,new Uint8Array(m.file.buffer,m.file.byteOffset,m.file.byteLength),String(m.name||m.id).slice(0,48))}
  else if(m.type=="asksave"){patShow("⚠ "+String(m.name||"This pattern").slice(0,48)+" contains flashing (faster than 3 a second), which can trigger seizures in people with photosensitive epilepsy. Save it to the pad anyway?",true);$("#patgo").textContent="Save it"}
  else if(m.type=="start"){patStart=true;patDials=0}
  else if(m.type=="frame"&&ArrayBuffer.isView(m.rgb)&&m.rgb.length<=6144){patNext=new Uint8Array(m.rgb.buffer,m.rgb.byteOffset,m.rgb.byteLength);patSend()}
  else if(m.type=="now"){patDials=(m.dials|0)&3;   // 1 = it reads the dial, 2 = the second dial: the pad hands those dials to it while it plays
    patShow("Playing on your lights: "+String(m.name||"").slice(0,48)+(m.of>1?" ("+m.idx+" of "+m.of+")":"")+(patDials?". You play this one: turn the pad's "+(patDials==3?"dials":"dial")+", or the dials on this page.":""),false,m.of>1)}
  else if(m.type=="ask"){patShow("⚠ "+String(m.name||"This pattern").slice(0,48)+" contains flashing (faster than 3 a second), which can trigger seizures in people with photosensitive epilepsy.",true)}
  else if(m.type=="error"){const w=String(m.why||"Something went wrong").slice(0,200);if(patMode=="save"){patShow(w,false,false,true);$("#patstop").hidden=true}else patShow(w)}
  else if(m.type=="stop"){patNext=null;patStart=false;post("/api/frame/stop",{}).catch(()=>{})}});
// Every request gives up after a while (20 s, or what's asked), so one stuck request can't hold up the
// ones after it (the simulator's dials wait for each turn to be answered before sending the next).
async function api(p,o,ms){o=Object.assign({},o||{});let t=null;if(window.AbortController){const c=new AbortController();o.signal=c.signal;t=setTimeout(()=>c.abort(),ms||20000)}
  let r;try{r=await fetch(p,o)}catch(e){if(e&&e.name=="AbortError")throw new Error("The pad didn't answer in time");throw e}finally{if(t)clearTimeout(t)}
  if(!r.ok)throw new Error((await r.text())||r.status);const ct=r.headers.get("content-type")||"";return ct.includes("json")?r.json():r.text()}
function post(p,b,ms){return api(p,{method:"POST",headers:{"Content-Type":"application/json"},body:JSON.stringify(b)},ms)}
function pinName(n){n=+n;if(n<0)return"— not used —";if(M.board=="esp32"){if(n==16)return"RX2 (GPIO 16)";if(n==17)return"TX2 (GPIO 17)";return"D"+n}return"GPIO "+n+(s3Model()==1&&(n==21||n>13&&n<19)?" (small pad on the back)":"")}
// Which S3 board it is (picked above "Your pad"): the T-Energy doesn't bring out 15 and 16, and has its battery on 3
function s3Model(){return M&&C&&M.board=="s3"?C.model||0:0}
function okPins(){return s3Model()==2?M.ok.filter(p=>p!=15&&p!=16):M.ok}
function wireLink(){const u="https://btltech1.github.io/btl-macropad/",f=M.board=="esp32"?"wiring-esp32.png":M.board=="c3"?"wiring-c3.svg":["#wiring","wiring-s3-supermini.svg","wiring-t-energy.svg"][s3Model()];
  $("#wireA").href=u+f;$("#wireA").textContent=f[0]=="#"?"Wiring for each board":"Wiring diagram for this board";$("#modelRow").hidden=M.board!="s3";$("#model").value=String(s3Model());$("#model").onchange=e=>pickBoard(+e.target.value)}
function pickBoard(v){C.model=v;const did=[];if(v==2){const used=new Set();C.dials.forEach(d=>[d.a,d.b,d.sw].forEach(q=>used.add(q)));C.keys.forEach(k=>used.add(k.pin));used.add(C.batPin);
    C.keys.forEach((k,i)=>{if(k.pin!=15&&k.pin!=16)return;const q=[1,2,21].find(p=>!used.has(p));if(q===undefined){did.push("Key "+(i+1)+" is on GPIO "+k.pin+", which this board doesn't have: move it");return}used.add(q);k.pin=q;did.push("Key "+(i+1)+" moved to GPIO "+q)});
    if(C.batPin!=3&&!used.has(3)){C.batPin=3;C.batMode=1;C.selfPlay=false;did.push("battery level turned on")}}
  renderAll();touch();$("#modelNote").textContent=(did.length?did.join(", ")+". ":"")+"Press Save to keep this."}
function pinSel(val,set){const s=el("select",{on:{change:e=>{set(+e.target.value);touch()}}});s.append(opt(-1,"— not used —",val));for(const p of M.ok)if(p==val||okPins().includes(p))s.append(opt(p,pinName(p),val));for(const p of M.warn)s.append(opt(p,pinName(p)+" (boot pin, avoid)",val));return s}
function numSel(list,val,set,first){// list: array of names (index=id) or object id->name
  const ent=Array.isArray(list)?list.map((n,i)=>[i,n]).filter(x=>x[1]&&x[1]!="RSVD"&&x[1]!="-"):Object.entries(list).map(([i,o])=>[+i,o]);
  if(!ent.length){return el("input",{type:"number",value:val,min:first,on:{input:e=>{set(+e.target.value);touch()}}})}
  const s=el("select",{on:{change:e=>{set(+e.target.value);touch()}}});let has=false;
  for(const[i,n]of ent){if(i<first)continue;if(i==val)has=true;s.append(opt(i,i+": "+n,val))}
  if(!has)s.prepend(opt(val,val+": (not found)",val));return s}
function actEditor(a,title,testable){
  const box=el("div",{class:"act"});const params=el("div");
  const type=el("select",{on:{change:e=>{a.t=e.target.value;a.n=a.t=="bri"?128:1;delete a.s;delete a.s2;delete a.b;if(a.t=="url")a.s2="GET";if(a.t=="json")a.s2="main";if(a.t=="color")a.s="FF8800";if(a.t=="toy")a.n=0;if(a.t=="btlmusic")a.n=19;if(a.t=="sleep")a.n=45;if(a.t=="media")a.s="volup";draw();touch()}}});
  for(const[i,t]of ACTS)if(!KBACT.includes(i)||(M&&M.kb)||a.t==i)type.append(opt(i,t,a.t||"none"));
  function draw(){params.innerHTML="";const t=a.t||"none";
    if(t=="preset"||t=="save"){params.append(el("label",{},"Preset"),numSel(PRE,a.n||1,v=>a.n=v,1))}
    if(t=="cycle"){params.append(el("label",{},"Preset numbers, in order"),el("input",{type:"text",value:a.s||"",placeholder:"e.g. 1,2,5",on:{input:e=>{a.s=e.target.value;touch()}}}))}
    if(t=="light"){const id="dl"+Math.random().toString(36).slice(2);const dl=el("datalist",{id});for(const h of new Set([...C.lights,...FOUND]))if(h)dl.append(el("option",{value:h,label:NAMES[h]||""}));const nm=el("div",{class:"sub"},a.s&&NAMES[a.s]?NAMES[a.s]:"");params.append(el("label",{},"Light IP address"),el("input",{type:"text",value:a.s||"",list:id,placeholder:"192.168.1.128",on:{input:e=>{a.s=e.target.value.trim();nm.textContent=NAMES[a.s]||"";touch()}}}),dl,nm)}
    if(t=="bri"){const v=el("span",{},String(a.n||128));params.append(el("label",{},"Brightness ",v),el("input",{type:"range",min:1,max:255,value:a.n||128,on:{input:e=>{a.n=+e.target.value;v.textContent=a.n;touch()}}}))}
    if(t=="color"){params.append(el("label",{},"Color"),el("input",{type:"color",value:"#"+(a.s||"FF8800"),on:{input:e=>{a.s=e.target.value.slice(1).toUpperCase();touch()}}}))}
    if(t=="fx"){params.append(el("label",{},"Effect"),numSel(FX,a.n||0,v=>a.n=v,0))}
    if(t=="pal"){params.append(el("label",{},"Palette"),numSel(PAL,a.n||0,v=>a.n=v,0))}
    if(t=="sleep"){params.append(el("label",{},"Minutes until every light fades off"),el("input",{type:"number",min:1,max:255,value:a.n||45,on:{input:e=>{a.n=Math.max(1,Math.min(255,+e.target.value||45));touch()}}}),el("div",{class:"sub"},"Press again to cancel. The timer runs on the lights themselves (WLED nightlight)."))}
    if(t=="aimlight"){const s=el("select",{on:{change:e=>{a.n=+e.target.value;touch()}}});s.append(opt(0,"All my lights",a.n||0));C.lights.forEach((h,i)=>{if(h)s.append(opt(i+1,"Light "+(i+1)+(NAMES[h]?": "+NAMES[h]:" ("+h+")"),a.n||0))});params.append(el("label",{},"Which"),s)}
    if(t=="aim"){params.append(el("div",{class:"sub"},"Press: all my lights → light 1 → light 2 … → all. The light that's picked winks. Hold it: every other light dims so you can see which is picked. Hold it and press key 1-9: jump straight to that light."))}
    if(t=="music"){const s=el("select",{on:{change:e=>{a.n=+e.target.value;touch()}}});if(!a.n)a.n=132;MUSICFX.forEach(([i,n])=>s.append(opt(i,n,a.n)));
      params.append(el("label",{},"Music effect"),s,el("div",{class:"sub"},"Press once and every light switches to this effect and listens for sound; press again and they go back to what they were showing. The first press also switches on \"receive sound\" in each light's own WLED settings, so nobody has to open them. The sound has to come from somewhere: an app on a computer that streams what it's playing to the lights, or a WLED light with a microphone set to send. The pad's LED blinks twice for on, once for off, three times if no light could do it (needs WLED 0.15 or newer on an ESP32)."))}
    if(t=="patplay"){const s=el("select",{on:{change:e=>{a.s=e.target.value;touch()}}});
      if(!a.s&&STORED.length)a.s=STORED[0].id;
      for(const p of STORED)s.append(opt(p.id,p.name,a.s||""));
      if(a.s&&!STORED.some(p=>p.id==a.s))s.append(opt(a.s,a.s+" (not stored on the pad now)",a.s));
      params.append(el("label",{},"Pattern"),STORED.length||a.s?s:el("div",{class:"sub"},"Nothing stored yet: save one with Copy for my pad (or Save to my pad) on the BTL Patterns website."),
        el("div",{class:"sub",style:"margin-top:4px"},"Plays on your lights straight from the pad: always this one."))}
    if(t=="toy"){const s=el("select",{on:{change:e=>{a.n=+e.target.value;touch()}}});toyOpts(s,a.n||0);params.append(el("label",{},"Mode"),s)}
  // BTL Music on/off: the light toy's two music modes (19 = Music, 20 = Music bars, as in toy_logic.h)
  if(t=="btlmusic"){const s=el("select",{on:{change:e=>{a.n=+e.target.value;touch()}}});if(a.n!=20)a.n=19;[[19,"Music: kicks, claps and chords each get their own light"],[20,"Music bars: level bars, bass to treble"]].forEach(([i,n])=>s.append(opt(i,n,a.n)));
    params.append(el("label",{},"Show it as"),s,el("div",{class:"sub",style:"margin-top:4px"},"Press once and the lights follow the BTL Music app on your computer; press again and they go back to what they were showing. The app has to be running on a computer on the same Wi-Fi. The pad's LED blinks twice for on, once for off, three times if it can't hear the app."))}
    if(t=="url"){const m=el("select",{on:{change:e=>{a.s2=e.target.value;if(a.s2=="POST"){a.s=(urlLines(a.s)[0]||"");a.b=""}draw();touch()}}});m.append(opt("GET","GET",a.s2),opt("POST","POST",a.s2));
      if(a.s2=="POST"){params.append(el("label",{},"Web address"),el("input",{type:"text",value:a.s||"",maxlength:95,placeholder:"http://192.168.1.50/relay/0?turn=toggle",on:{input:e=>{a.s=e.target.value;touch()}}}),el("label",{},"Method"),m,
        el("label",{},"Body (optional)"),el("textarea",{value:a.b||"",on:{input:e=>{a.b=e.target.value;touch()}}}))}
      else{const note=el("div",{class:"sub"});
        // the list is kept in two fields (95 + 191 characters): whole lines go in the first until it's full, the rest in the second
        const pack=v=>{const ls=urlLines(v).map(shortUrl);let s="",b="",over=0;for(const l of ls){if(!b&&(s?s.length+1:0)+l.length<=95)s+=(s?"\n":"")+l;else if((b?b.length+1:0)+l.length<=191)b+=(b?"\n":"")+l;else over++}a.s=s;a.b=b;
          note.textContent=(ls.length?ls.length+(ls.length==1?" address":" addresses")+". ":"")+(over?over+(over==1?" doesn't":" don't")+" fit: there's room for about 9 (short addresses). ":"")+"One press calls them all. Open one in your phone's browser first: if the light switches, it will work here."+(ls.some(l=>/^https:/i.test(l))?" The pad can't call https:// addresses: use http:// instead (home devices like Shelly answer it).":"");note.className=ls.some(l=>/^https:/i.test(l))?"sub err":"sub"};
        const ta=el("textarea",{rows:4,value:[a.s||"",a.b||""].filter(Boolean).join("\n"),placeholder:"http://192.168.1.106/rpc/Switch.Toggle?id=0\nhttp://192.168.1.107/rpc/Switch.Toggle?id=0",on:{input:e=>{pack(e.target.value);touch()}}});
        pack(ta.value);params.append(el("label",{},"Web addresses (one per line)"),ta,note,
          shellyPicker(lines=>{const have=urlLines(ta.value),keys=new Set(have.map(urlKey)),add=lines.map(shortUrl).filter(l=>!keys.has(urlKey(l)));
            ta.value=[...have,...add].join("\n");pack(ta.value);touch();return lines.length-add.length}),el("label",{},"Method"),m)}
      // a shoutout: Home Assistant's webhooks turn one key into anything Home Assistant can do
      params.append(el("div",{class:"sub",style:"margin-top:4px"},"Have Home Assistant? Make an automation with a Webhook trigger, then POST here to http://homeassistant.local:8123/api/webhook/your-id: this key can then do anything Home Assistant can (TV, Hue, thermostat, a message to your phone)."))}
    if(t=="keys"){params.append(el("label",{},"Shortcut"),el("input",{type:"text",value:a.s||"",maxlength:90,placeholder:"ctrl+shift+m",on:{input:e=>{a.s=e.target.value;touch()}}}),el("div",{class:"sub"},"Join keys with +. Holders: ctrl, shift, alt, win (cmd on a Mac). Keys: letters, numbers, f1 to f24, enter, esc, tab, space, backspace, delete, home, end, pageup, pagedown, up, down, left, right, printscreen. "+KBNOTE))}
    if(t=="type"){params.append(el("label",{},"Text to type"),el("textarea",{value:a.b||"",maxlength:190,on:{input:e=>{a.b=e.target.value;touch()}}}),el("div",{class:"sub"},"Up to 190 characters, typed as on a US keyboard (letters with accents and emoji are left out). Anyone who presses the key types it, so don't keep a password here. "+KBNOTE))}
    if(t=="media"){const m=el("select",{on:{change:e=>{a.s=e.target.value;touch()}}});for(const[i,n]of MEDIA)m.append(opt(i,n,a.s||"volup"));if(!a.s)a.s="volup";params.append(el("label",{},"Key"),m,el("div",{class:"sub"},KBNOTE))}
    if(t=="json"){const g=el("select",{on:{change:e=>{a.s2=e.target.value;touch()}}});g.append(opt("main","My lights (from the list above)",a.s2),opt("all","Every WLED light found",a.s2));
      params.append(el("label",{},"WLED JSON command"),el("textarea",{value:a.b||"",placeholder:'{"on":true,"bri":200}',on:{input:e=>{a.b=e.target.value;touch()}}}),el("label",{},"Send to"),g)}
  }
  draw();
  const head=el("div",{class:"row"},el("div",{},el("label",{},title),type));
  if(testable)head.append(el("button",{class:"sm",title:"Try this action now",on:{click:()=>test(a)}},"Test"));
  box.append(head,params);return box}
async function test(a){try{const r=await post("/api/test",a);msg(r.ok?"Test sent":"Test failed: "+(r.err||"no reply"),r.ok?"ok":"err")}catch(e){msg("Test failed: "+e.message,"err")}}
function renderLights(){setTimeout(renderTarget,0);const d=$("#lights");d.innerHTML="";if(!C.lights.length)d.append(el("div",{class:"sub",style:"margin-top:8px"},"No lights yet. Add one or use Find lights."));
  C.lights.forEach((h,i)=>{d.append(el("div",{class:"row",style:"margin-top:8px"},el("input",{type:"text",value:h,placeholder:"192.168.1.50",on:{input:e=>{C.lights[i]=e.target.value.trim();touch()}}}),h&&NAMES[h]!==undefined?el("button",{class:"sm",title:"Give this light a name. It's saved on the light, so the WLED app shows it too",on:{click:()=>renameLight(h)}},"Rename"):null,el("button",{class:"sm",on:{click:()=>{C.lights.splice(i,1);renderLights();touch()}}},"Remove")));
    if(h&&(NAMES[h]||LEDS[h]))d.append(el("div",{class:"sub",style:"margin-top:2px"},(i==0?"Main light · ":"Light "+(i+1)+" · ")+(NAMES[h]||"")+(LEDS[h]?" · "+LEDS[h]+" LEDs":"")))})}
async function renameLight(h){const n=prompt("A name for this light (it's saved on the light, so the WLED app shows it too):",NAMES[h]||"");if(n===null||!n.trim())return;
  try{const r=await post("/api/lights/rename",{ip:h,name:n.trim()});if(!r.ok){msg(r.err||"Couldn't rename it","err");return}gotNames(r);msg("Renamed","ok")}catch(e){msg("Couldn't rename it: "+e.message,"err")}}
function addLight(){if(C.lights.length>=4){msg("Up to 4 lights","err");return}C.lights.push("");renderLights();touch()}
async function findLights(){$("#found").textContent="Searching…";try{const r=await post("/api/discover",{});FOUND=r.found||[];gotNames(r);showFound()}catch(e){$("#found").textContent="Search failed"}}
function gotNames(r){const n=JSON.stringify([r.names||{},r.ledCounts||{}]);if(n==gotNames.last)return;gotNames.last=n;NAMES=r.names||{};LEDS=r.ledCounts||{};if(C&&!(document.activeElement&&document.activeElement.closest&&document.activeElement.closest("#strips")))renderStrips();
  if(C){renderLights();showFound();renderPad()}}
function showFound(){const f=$("#found");f.innerHTML="";if(!FOUND.length){f.textContent="No WLED lights found yet.";return}
  f.append(el("div",{style:"margin-top:8px"},"Found on your network:"));const ul=el("ul",{class:"lights"});
  for(const h of FOUND){const li=el("li",{},(NAMES[h]?NAMES[h]+" · ":"")+h+" ");if(!C.lights.includes(h))li.append(el("button",{class:"sm",on:{click:()=>{if(C.lights.length<4){C.lights.push(h);renderLights();showFound();touch()}}}},"Add"));else li.append(el("span",{class:"sub"},"(added)"));ul.append(li)}f.append(ul)}
function briMinSel(){const s=el("select",{on:{change:e=>{C.briMin=+e.target.value;touch()}}});const v=C.briMin||5;for(const n of[1,3,5,10,15,20,30,40,60,80,100])s.append(opt(n,n+" of 255"+(n==5?" (normal)":""),v));if(![1,3,5,10,15,20,30,40,60,80,100].includes(v))s.append(opt(v,v+" of 255",v));return s}
function renderDials(){const d=$("#dials");d.innerHTML="";C.dials.forEach((x,i)=>{const role=el("select",{on:{change:e=>{x.role=e.target.value;touch();renderDials()}}});for(const[r,t]of ROLES)if(r!="vol"||(M&&M.kb)||x.role==r)role.append(opt(r,t,x.role));
  const sl=SLIDERS[x.role],stp=sl?el("select",{on:{change:e=>{x.step=+e.target.value;touch()}}}):null;
  if(stp)for(const v of[0,1,2,4,8,16,32,64])stp.append(opt(v,v?String(v):"Auto",x.step||0));
  d.append(el("div",{class:"ctl","data-id":"d"+i},el("h3",{},"Dial "+(i+1)),el("label",{},"Turning it"),role,
    sl?el("div",{class:"sub",style:"margin:4px 0"},sl):null,sl?el("label",{},"Change per click"):null,stp,
    x.role=="bri"?el("label",{},"Lowest it goes (it never turns the lights off; a push does)"):null,x.role=="bri"?briMinSel():null,
    x.role=="bri"?el("div",{class:"sub",style:"margin:4px 0"},"Lights go black at the bottom of the dial? Raise this. It happens when WLED's \"Global brightness factor\" is turned down."):null,
    el("label",{class:"chk"},el("input",{type:"checkbox",checked:!!x.rev,on:{change:e=>{x.rev=e.target.checked;touch()}}}),"Reverse direction"),
    actEditor(x.push,"Push",true),actEditor(x.hold,"Hold (1.2 s)",true),
    el("details",{},el("summary",{},"Wiring"),el("label",{},"A pin"),pinSel(x.a,v=>x.a=v),el("label",{},"B pin"),pinSel(x.b,v=>x.b=v),el("label",{},"Push pin"),pinSel(x.sw,v=>x.sw=v))))});applySel()}
// Extra presses: 2 to 5 quick presses of a key, each its own action (k.clicks = [{c:2,do:{...}}]). The pad keeps
// at most M.maxClicks of them across all keys. A key with any waits a moment after a press to see if another
// comes; keys without them still act at once. An entry left on "Nothing" is dropped on Save.
function clicksEditor(k){
  const max=(M&&M.maxClicks)||15,total=extrasUsed(),box=el("div",{class:"act"});
  const list=(k.clicks||[]).sort((a,b)=>a.c-b.c);
  box.append(el("b",{},"More presses"),el("div",{class:"sub",style:"margin:2px 0 6px"},
    "Give this key something else to do on 2 to 5 quick presses. A key with these waits a moment (about a third of a second) after a press to see if another is coming; keys without them react at once. Up to "+max+" extra actions across the whole pad, these and \"And also\" together ("+(max-total)+" left)."));
  list.forEach((e,j)=>box.append(actEditor(e.do,e.c+" quick presses",true),
    el("button",{class:"sm bad",style:"margin:2px 0 8px",on:{click:()=>{list.splice(j,1);if(!list.length)delete k.clicks;renderKeys();touch()}}},"Remove "+e.c+" presses")));
  // Adding one: just how many presses and Add. The new entry then appears above, under its own heading, where
  // its action is picked (nothing can be set up before it exists). One left on "Nothing" is dropped on Save.
  const free=[2,3,4,5].filter(n=>!list.some(e=>e.c==n));
  if(free.length&&total<max){const pick=el("select",{});for(const n of free)pick.append(opt(n,n+" quick presses",free[0]));
    box.append(el("div",{class:"row",style:"gap:8px;justify-content:flex-start;margin-top:6px"},pick,
      el("button",{class:"sm",on:{click:()=>{(k.clicks=k.clicks||[]).push({c:+pick.value,do:{t:"none",n:1}});renderKeys();touch()}}},"Add")))}
  else if(free.length)box.append(el("div",{class:"sub"},"All "+max+" extra presses are in use on this pad. Remove one from another key to add one here."));
  return box}
// Find Shelly devices: the pad searches the network (announcements, then every address), the page lists each
// Shelly's switches with tick boxes, and writes the web addresses for the ticked ones. onAdd(lines) gets the
// addresses for the chosen action; with both, onAdd(offLines, onLines) gets both lists (Other lights).
function shellyUrl(d,o,act){const b="http://"+d.ip;
  if(o.k=="l")return d.gen>=2?(act=="toggle"?b+"/rpc/Light.Toggle?id="+o.id:b+"/rpc/Light.Set?id="+o.id+"&on="+(act=="on")):b+"/light/"+o.id+"?turn="+act;
  if(d.gen==2||d.gen==3)return act=="toggle"?b+"/rpc/Switch.Toggle?id="+o.id:b+"/rpc/Switch.Set?id="+o.id+"&on="+(act=="on");
  return b+"/relay/"+o.id+"?turn="+act}   // Gen1 and Gen4 take the short form
// A friendly name from the device's app id: "PlugUSG4" -> "Shelly Plug US", "S2PMG4" -> "Shelly 2PM", "S1G4" -> "Shelly 1"
function shellyKind(d){const a=(d.app||"").replace(/G\d$/,"").replace(/^Plus/,"Plus ").replace(/^Plug(?=[A-Z])/,"Plug ").replace(/^S(?=\d)/,"");return a?"Shelly "+a:(d.model||"Shelly")}
function shellySaved(){try{return JSON.parse(localStorage.getItem("shellyFound")||"[]")}catch(e){return[]}}
function shellySave(f){try{localStorage.setItem("shellyFound",JSON.stringify(f))}catch(e){}}
function shellyPicker(onAdd,both){const box=el("div",{class:"shbox"}),st=el("div",{class:"sub"}),list=el("div",{}),ticked=new Set();
  const act=el("select",{});act.append(opt("off","Turn off","off"),opt("on","Turn on","off"),opt("toggle","Switch on/off (toggle)","off"));
  const add=el("button",{class:"sm",hidden:true},both?"Add the ticked ones (off and on)":"Add the ticked ones");let found=shellySaved(),timer=0;
  const go=el("button",{class:"sm",on:{click:async()=>{go.disabled=true;st.textContent="Searching your network…";
    try{const r=await post("/api/shelly/find",{more:found.length>0,ips:found.map(d=>d.ip)});if(!r.ok&&r.err!="Already searching"){st.textContent=r.err||"Couldn't search";go.disabled=false;return}}catch(e){st.textContent=e.message;go.disabled=false;return}
    const poll=async()=>{let d;try{d=await api("/api/shelly")}catch(e){timer=setTimeout(poll,1500);return}found=d.devs||[];draw();
      if(d.state=="searching"){st.textContent="Searching your network… "+d.scanned+" of "+d.total+" addresses · "+found.length+" found";timer=setTimeout(poll,800)}
      else{go.disabled=false;go.textContent="Search again (keeps these)";shellySave(found);st.textContent=found.length?"Found "+found.length+" Shelly device"+(found.length>1?"s":"")+". Tick the switches you want.":"No Shelly devices found. Are they on the same Wi-Fi as the pad?";if(found.length)st.textContent+=" One missing? Search again: a device that was asleep usually answers the second time."}};
    poll()}}},"Find Shelly devices");
  function draw(){list.innerHTML="";
    const keys=[];for(const d of found)for(const o of d.outs)keys.push(d.ip+"/"+o.k+o.id);
    if(keys.length>1){const all=keys.every(k=>ticked.has(k));
      list.append(el("button",{class:"sm",style:"margin:4px 0",on:{click:()=>{if(all)ticked.clear();else keys.forEach(k=>ticked.add(k));draw()}}},all?"Untick all":"Tick all"))}
    for(const d of found)for(const o of d.outs){const key=d.ip+"/"+o.k+o.id;
    const label=(o.name||d.name||shellyKind(d))+(d.outs.length>1&&!o.name?" · output "+(o.id+1):"")+" · "+d.ip;
    const cb=el("input",{type:"checkbox",checked:ticked.has(key),on:{change:e=>{e.target.checked?ticked.add(key):ticked.delete(key);draw()}}});
    list.append(el("label",{style:"display:flex;gap:8px;align-items:center;margin:4px 0"},cb,el("span",{},label)))}
    add.hidden=!ticked.size}
  add.onclick=()=>{const pick=[];for(const d of found)for(const o of d.outs)if(ticked.has(d.ip+"/"+o.k+o.id))pick.push([d,o]);
    const dup=both?onAdd(pick.map(([d,o])=>shellyUrl(d,o,"off")),pick.map(([d,o])=>shellyUrl(d,o,"on"))):onAdd(pick.map(([d,o])=>shellyUrl(d,o,act.value)));
    ticked.clear();draw();st.textContent=(dup>0?"Added; "+dup+" already there, so not added twice. ":"Added. ")+"Press Save to keep it."};
  // the last search's results, straight away: from this browser (they survive the pad restarting), then from
  // the pad if it searched since (another box, another browser)
  const shown=()=>{if(!found.length)return;draw();go.textContent="Search again (keeps these)";
    st.textContent="From your last search: "+found.length+" Shelly device"+(found.length>1?"s":"")+". Tick the switches you want, or search again for new ones."};
  shown();api("/api/shelly").then(d=>{if(d&&d.state=="done"&&d.devs&&d.devs.length&&!go.disabled){found=d.devs;shellySave(found);shown()}}).catch(()=>{});
  box.append(el("div",{class:"row",style:"justify-content:flex-start;gap:8px"},go),st,list);
  if(!both)box.append(el("div",{class:"row",style:"justify-content:flex-start;gap:8px;margin-top:4px"},act,add));else box.append(add);
  return box}
// Extra actions in use across the pad: More presses and "And also" share the pad's list of M.maxClicks.
function extrasUsed(){return C.keys.reduce((s,x)=>s+((x.clicks||[]).length)+((x.also||[]).length),0)}
// "And also": more actions after a key's press (or hold), in order, such as switching a Shelly plug as well
// (k.also = [{h: false for the press / true for the hold, do: {...}}]). An entry left on "Nothing" is dropped on Save.
function alsoEditor(k,hold){const max=(M&&M.maxClicks)||15,used=extrasUsed(),box=el("div",{}),list=k.also||[];
  list.forEach((e,j)=>{if(!!e.h!==hold)return;
    box.append(actEditor(e.do,"And also",true),el("button",{class:"sm bad",style:"margin:2px 0 6px",on:{click:()=>{list.splice(j,1);if(!list.length)delete k.also;renderKeys();touch()}}},"Remove this one"))});
  box.append(el("button",{class:"sm",style:"margin:4px 0 2px",disabled:used>=max,
    title:used>=max?"All "+max+" extra actions on this pad are in use":"Another action on the same "+(hold?"hold":"press")+", such as switching a Shelly plug too",
    on:{click:()=>{(k.also=k.also||[]).push({h:hold,do:{t:"none",n:1}});renderKeys();touch()}}},"+ And also"));
  return box}
function renderKeys(){const d=$("#keys");d.innerHTML="";C.keys.forEach((k,i)=>{const sum=el("summary",{},"Wiring: "+pinName(k.pin)),wired=el("span",{class:"sub",style:"flex:1"},"Wired to "+pinName(k.pin));
  const det=el("button",{class:"sm",title:"Then press the real key on the pad",on:{click:()=>{learn=(learn===i?null:i);renderKeys();if(learn!==null)msg("Now press the real key on the pad…","")}}},learn===i?"Waiting: press the key on the pad… (cancel)":"Detect pin");
  d.append(el("div",{class:"ctl","data-id":"k"+i},el("h3",{},"Key "+(i+1)),el("div",{class:"row"},el("input",{type:"text",value:k.name||"",placeholder:"Key "+(i+1),on:{input:e=>{k.name=e.target.value;touch()}}}),el("button",{class:"sm bad",title:"Remove key",on:{click:()=>{C.keys.splice(i,1);SEL=null;learn=null;renderKeys();touch()}}},"✕")),
    actEditor(k.press,"Press",true),alsoEditor(k,false),actEditor(k.hold,"Hold (1.5 s)",true),alsoEditor(k,true),clicksEditor(k),
    el("div",{class:"row",style:"margin-top:8px"},wired,det),
    el("details",{},sum,el("label",{},"Pin"),pinSel(k.pin,v=>{k.pin=v;sum.textContent="Wiring: "+pinName(v);wired.textContent="Wired to "+pinName(v)}))))});
  $("#addKey").disabled=C.keys.length>=(M.maxKeys||15);budget();applySel()}
function addKey(){if(C.keys.length>=(M.maxKeys||15))return;const n=C.keys.length+1;C.keys.push({pin:-1,name:"Key "+n,press:{t:"preset",n:n},hold:{t:"none",n:1}});SEL="k"+(n-1);renderKeys();touch()}
// Which key or dial is open for editing (clicked in the picture), and "Detect pin" waiting for a key press
let SEL=null,learn=null,showAll=false;
function applySel(){document.querySelectorAll("#editor .ctl").forEach(c=>c.classList.toggle("sel",c.dataset.id===SEL));
  document.querySelectorAll("#pad [data-id]").forEach(b=>b.classList.toggle("selb",b.dataset.id===SEL));
  $("#editor").classList.toggle("all",showAll);$("#showAll").textContent=showAll?"Show only the one I click":"Show every key and dial"}
function pick(id){SEL=(SEL===id&&!showAll)?null:id;applySel();const c=document.querySelector('#editor .ctl[data-id="'+id+'"]');if(c&&SEL)c.scrollIntoView({behavior:"smooth",block:"nearest"})}
function toggleAll(){showAll=!showAll;applySel()}
function learned(pin){const i=learn;learn=null;const k=C.keys[i];if(!k)return;
  if(C.dials.some(d=>[d.a,d.b,d.sw].includes(pin))){msg(pinShort(pin)+" belongs to a dial, so it wasn't changed","err");renderKeys();return}
  const other=C.keys.find((o,j)=>j!==i&&o.pin===pin);if(other)other.pin=k.pin;   // trade places with the key that had it
  k.pin=pin;renderKeys();touch();msg("Key "+(i+1)+" is on "+pinShort(pin)+(other?" (swapped with the key that had it)":"")+". Save to keep it.","ok")}
function renderTarget(){const s=$("#toyTarget");if(!s)return;s.innerHTML="";const n=C.lights.filter(x=>x).length;
  C.lights.forEach((h,i)=>{if(h)s.append(opt(i,"Light "+(i+1)+": "+(NAMES[h]?NAMES[h]+" ("+h+")":h),C.toyTarget))});
  if(n>=2){s.append(opt(-1,"All lights, same picture",C.toyTarget),opt(-2,"All lights as one long strip",C.toyTarget))}
  if(!n)s.append(opt(0,"Add a light first",0));s.disabled=n<2;s.onchange=e=>{C.toyTarget=+e.target.value;touch()}}
function renderAll(){wireLink();renderLights();renderTarget();renderDials();renderKeys();const t=$("#toyMode");t.innerHTML="";toyOpts(t,C.toyMode);t.onchange=e=>{C.toyMode=+e.target.value;touch()};
  const pc=$("#padCols");pc.innerHTML="";for(let n=1;n<=8;n++)pc.append(opt(n,String(n),C.padCols||3));pc.onchange=e=>{C.padCols=+e.target.value;touch()};
  $("#dial1Right").checked=!!C.dial1Right;$("#dial1Right").onchange=e=>{C.dial1Right=e.target.checked;touch()};renderPad();
  const ps=$("#presetSave");ps.value=String(C.presetSave===undefined?1:C.presetSave);ps.onchange=e=>{C.presetSave=+e.target.value;touch()};
  loadLooks();renderOrder();renderModes();const tc=$("#toyClicks");const lv=C.toyLightClicks===undefined?2:C.toyLightClicks,rv=C.toyResetClicks===undefined?3:C.toyResetClicks;
  tc.value=lv+","+rv;if(tc.selectedIndex<0)tc.value="2,3";tc.onchange=e=>{const[l,r]=e.target.value.split(",").map(Number);C.toyLightClicks=l;C.toyResetClicks=r;touch()};
  renderStrips();$("#barRepeat").value=C.barRepeat?"1":"0";$("#toyFlip").checked=!!C.toyFlip;$("#toyFlip").onchange=e=>{C.toyFlip=e.target.checked;touch()};$("#toyDual").checked=C.toyDual!==false;$("#toyDual").onchange=e=>{C.toyDual=e.target.checked;touch()};$("#selfPlay").checked=!!C.selfPlay;$("#selfPlay").onchange=e=>{C.selfPlay=e.target.checked;touch()};
  $("#wifiPower").value=String(C.wifiPower||0);$("#wifiPower").onchange=e=>{C.wifiPower=+e.target.value;touch();wifiLine()};
  {const bp=$("#batPin");bp.innerHTML="";const adc=M.board=="s3"?[1,2,3,4,5,6,7,8,9,10]:M.board=="c3"?[0,1,2,3,4]:[32,33,34,35,36,39],used=new Set([C.led]);C.dials.forEach(d=>[d.a,d.b,d.sw].forEach(q=>used.add(q)));C.keys.forEach(k=>used.add(k.pin));
    bp.append(opt(-1,"None",C.batPin));for(const g of adc)if(!used.has(g)||g==C.batPin)bp.append(opt(g,pinName(g)+(M.board=="s3"&&g==3?" (built in on the LILYGO T-Energy-S3)":""),C.batPin));bp.onchange=e=>{C.batPin=+e.target.value;if(M.board=="s3"&&C.batPin==3){C.batMode=1;$("#batMode").value="1"}touch()};
    $("#batMode").value=String(C.batMode||0);$("#batMode").onchange=e=>{C.batMode=+e.target.value;touch()}}
  {const oa=$("#otherAll"),of=$("#otherOff"),on=$("#otherOn"),show=()=>{const f=urlLines(C.otherOff||"").length,o=urlLines(C.otherOn||"").length;$("#otherNow").textContent=(f||o)?f+" to turn off, "+o+" to turn on"+(C.otherAll?". Included with the all-lights keys.":". Not included yet: tick the box above."):""};
    oa.checked=!!C.otherAll;of.value=C.otherOff||"";on.value=C.otherOn||"";if(C.otherAll||C.otherOff||C.otherOn)$("#otherBox").open=true;
    oa.onchange=e=>{C.otherAll=e.target.checked;show();touch()};of.oninput=e=>{C.otherOff=e.target.value.slice(0,299);show();touch()};on.oninput=e=>{C.otherOn=e.target.value.slice(0,299);show();touch()};show()}
  {const box=$("#othershelly");box.innerHTML="";box.append(shellyPicker((offs,ons)=>{const of=$("#otherOff"),on=$("#otherOn");
    const merge=(t,ls)=>{const have=urlLines(t.value).map(shortUrl),keys=new Set(have.map(urlKey));return [...have,...ls.map(shortUrl).filter(l=>!keys.has(urlKey(l)))].join("\n").slice(0,299)};
    of.value=merge(of,offs);on.value=merge(on,ons);
    of.dispatchEvent(new Event("input"));on.dispatchEvent(new Event("input"))},true))}
  {const dp=$("#deep");dp.checked=C.deep!==false;dp.onchange=e=>{C.deep=e.target.checked;touch()}}
  $("#sleepBox").hidden=!(M&&M.sleep);{const sm=$("#sleepMin");sm.value=String(C.sleepMin||0);sm.oninput=e=>{C.sleepMin=Math.max(0,Math.min(240,Math.round(+e.target.value||0)));touch()};sm.onchange=e=>{e.target.value=String(C.sleepMin||0)}}
  $("#pagePass").value=C.pagePass||"";$("#pagePass").oninput=e=>{C.pagePass=e.target.value;touch()}}
// Toy mode order: tick the modes to use, move them up/down
const EXTRA=[5];  // toys that are off the dial (too much like another one); a key or the website can still start them
function allModes(){return TOYS.map((n,i)=>n&&!EXTRA.includes(i)?i:null).filter(x=>x!==null)}
function renderOrder(){const box=$("#toyOrder");if(!box)return;box.innerHTML="";
  let ord=(C.toyOrder&&C.toyOrder.length)?C.toyOrder.filter(i=>TOYS[i]&&!EXTRA.includes(i)):allModes();
  const off=allModes().filter(i=>!ord.includes(i));
  const set=o=>{C.toyOrder=o;touch();renderOrder()};
  ord.forEach((m,k)=>box.append(el("div",{class:"ord"},el("b",{},String(k+1)),
    el("input",{type:"checkbox",checked:true,title:"Use this mode",on:{change:()=>{if(ord.length<2){renderOrder();msg("Keep at least one mode","err");return}set(ord.filter(x=>x!==m))}}}),
    el("span",{},TOYS[m]),
    el("button",{class:"sm",title:"Move up",disabled:k==0,on:{click:()=>{const o=ord.slice();[o[k-1],o[k]]=[o[k],o[k-1]];set(o)}}},"↑"),
    el("button",{class:"sm",title:"Move down",disabled:k==ord.length-1,on:{click:()=>{const o=ord.slice();[o[k+1],o[k]]=[o[k],o[k+1]];set(o)}}},"↓"))));
  off.forEach(m=>box.append(el("div",{class:"ord off"},el("b",{},""),
    el("input",{type:"checkbox",checked:false,title:"Use this mode",on:{change:()=>set(ord.concat([m]))}}),
    el("span",{},TOYS[m]+" (skipped)"))))}
// "Your pad": a picture of the dials and keys with what they do, lit up live as you press them
function actText(a){if(!a||!a.t||a.t=="none")return"—";const n=a.n;
  switch(a.t){case"preset":return PRE[n]||("Preset "+n);case"save":return"Save to preset "+n;case"bri":return"Brightness "+Math.round((n||0)/2.55)+"%";
    case"color":return"Color #"+(a.s||"");case"fx":return FX[n]||("Effect "+n);case"pal":return PAL[n]||("Palette "+n);case"toy":return"Toy: "+(TOYS[n]||"Ball");
    case"sleep":return"Lights off in "+(n||45)+" min";case"light":return(a.s?lname(a.s):"Light")+" on/off";case"cycle":return"Cycle presets "+(a.s||"");case"pause":return"Pause / resume";case"note":return"Note this look";case"mirror":return"Others copy main light";case"aim":return"Which light: next";case"aimlight":return"Aim at "+(n>0?(NAMES[C.lights[n-1]]||("light "+n)):"all my lights");case"music":return"Music mode"+((MUSICFX.find(x=>x[0]==n)||[])[1]?": "+MUSICFX.find(x=>x[0]==n)[1]:"");
    case"keys":return"Keys: "+(a.s||"");case"type":return"Type: "+((a.b||"").length>14?(a.b||"").slice(0,14)+"…":(a.b||""));case"media":return(MEDIA.find(x=>x[0]==a.s)||[0,"Media key"])[1];case"toylight":return"Toy: next light";case"patplay":return"Play "+(((STORED.find(p=>p.id==a.s)||{}).name)||a.s||"a pattern");case"url":{const n=urlLines(a.s).length+(a.s2=="POST"?0:urlLines(a.b).length);return n>1?n+" web addresses":"Web address"}case"json":return"Custom command";case"all":return"All lights on/off"}
  const f=ACTS.find(x=>x[0]==a.t);return f?f[1]:a.t}
let padEls={},padPrev={},padTimer=null,padSeen=false;
function renderPad(){const box=$("#pad");if(!box||!C)return;box.innerHTML="";padEls={};
  const reg=(p,e)=>{if(p>=0)(padEls[p]=padEls[p]||[]).push(e)};
  const role=r=>{const f=ROLES.find(x=>x[0]==r);return f?f[1].replace(" (move the light)",""):"Nothing"};
  const dials=el("div",{class:"dials"});const order=C.dial1Right?[1,0]:[0,1];
  for(const i of order){const x=C.dials[i];if(!x)continue;const knob=el("div",{class:"knob"},String(i+1));
    reg(x.a,knob);reg(x.b,knob);reg(x.sw,knob);
    dials.append(el("div",{class:"dl","data-id":"d"+i,title:"Click to change Dial "+(i+1),on:{click:()=>pick("d"+i)}},knob,el("div",{},el("i",{},"Dial "+(i+1)+": "+role(x.role))),
      el("div",{},"push: "+actText(x.push)),x.hold&&x.hold.t&&x.hold.t!="none"?el("div",{},"hold: "+actText(x.hold)):null,
      el("div",{class:"pn"},"A "+pinShort(x.a)+" · B "+pinShort(x.b)+" · push "+pinShort(x.sw))))}
  const keys=el("div",{class:"keys",style:"grid-template-columns:repeat("+(C.padCols||3)+",minmax(0,1fr))"});
  C.keys.forEach((k,i)=>{const b=el("div",{class:"kb","data-id":"k"+i,title:"Click to change Key "+(i+1),on:{click:()=>pick("k"+i)}},el("b",{},String(i+1)),k.name&&k.name!=("Key "+(i+1))?el("i",{},k.name):null,
      el("div",{},actText(k.press)),k.hold&&k.hold.t&&k.hold.t!="none"?el("div",{},"hold: "+actText(k.hold)):null,el("div",{class:"pn"},pinShort(k.pin)));
    reg(k.pin,b);keys.append(b)});
  box.append(dials,keys);
  const sp=$("#spare");sp.innerHTML="";const used=new Set();C.dials.forEach(x=>[x.a,x.b,x.sw].forEach(q=>used.add(q)));C.keys.forEach(k=>used.add(k.pin));
  used.add(C.batPin);const free=[...okPins(),...(M.warn||[])].filter(q=>!used.has(q));
  if(free.length){sp.append("Pins with nothing assigned: ");for(const q of free){const c=el("span",{class:"chip"},pinShort(q));reg(q,c);sp.append(c)}
    sp.append(el("div",{},"If pressing a key lights one of these up, that key is wired there: click the key above, then Detect pin."))}
  applySel();renderSim()}
// Renumber the keys by swapping their pins row by row (actions and names stay with the key numbers)
function padFlip(mirror){const n=C.padCols||3,rows=[];for(let i=0;i<C.keys.length;i+=n)rows.push(C.keys.slice(i,i+n).map(k=>k.pin));
  if(mirror)rows.forEach(r=>r.reverse());else rows.reverse();
  rows.flat().forEach((p,i)=>C.keys[i].pin=p);renderKeys();touch();msg("Keys renumbered. Press a key to check, then Save.","")}
// Swap which physical knob is Dial 1 / Dial 2: trade their pins (and each knob's turn direction, which belongs to its wiring)
function dialSwap(){const a=C.dials[0],b=C.dials[1];if(!a||!b)return;
  for(const k of["a","b","sw","rev"]){const t=a[k];a[k]=b[k];b[k]=t}
  C.dial1Right=!C.dial1Right;$("#dial1Right").checked=C.dial1Right;
  renderDials();touch();msg("Dials swapped. Turn one to check, then Save.","")}
function pinShort(n){n=+n;if(n<0)return"—";if(M&&M.board=="esp32"){if(n==16)return"RX2";if(n==17)return"TX2";return"D"+n}return"G"+n}
// "Map my pad": press every key in order, then turn and push each dial; the pins are filled in from what the pad saw
let wiz=null;
const WIZ=[["keys","Step 1 of 5: the keys","Press every <b>key</b> once, in order: start at the top-left as you look at the pad, go left to right, then the next row down. <b>Don't touch the dials yet</b>; they come next. Pressed a wrong one? Use Undo. Your lights may change while you do this.","Done, that's all my keys"],
  ["turn0","Step 2 of 5: turn Dial 1","Turn the dial you want as <b>Dial 1</b> (brightness, unless you change it) a few clicks.","My pad has no dials"],
  ["push0","Step 3 of 5: push Dial 1","Push that same dial in like a button.","It has no push button"],
  ["turn1","Step 4 of 5: turn Dial 2","Turn the dial you want as <b>Dial 2</b> (the light toy, unless you change it) a few clicks.","My pad has no second dial"],
  ["push1","Step 5 of 5: push Dial 2","Push that same dial in like a button.","It has no push button"]];
function wizBegin(){wiz={i:0,keys:[],d:[{a:-1,b:-1,sw:-1},{a:-1,b:-1,sw:-1}],seen:new Set(),last:null,acc:{}};learn=null;$("#wiz").hidden=false;$("#wizStart").hidden=true;wizShow();$("#wiz").scrollIntoView({behavior:"smooth",block:"nearest"})}
function wizUndo(){if(wiz&&wiz.i==0&&wiz.keys.length){wiz.seen.delete(wiz.keys.pop());wizShow()}}
// a pin that was pressed during the keys step by mistake (a dial push, a turned dial) can still become a dial pin: it's taken back off the keys
function wizTake(pin){const k=wiz.keys.indexOf(pin);if(k>=0)wiz.keys.splice(k,1);wiz.seen.add(pin)}
function wizDialPin(pin){return wiz.d.some(x=>x.a==pin||x.b==pin||x.sw==pin)}
function wizShow(){const w=WIZ[wiz.i];$("#wizUndo").hidden=wiz.i!=0;$("#wizTitle").textContent=w[1];$("#wizText").innerHTML=w[2];$("#wizNext").textContent=w[3];
  const d=x=>x.a<0?"not found":("A "+pinShort(x.a)+", B "+pinShort(x.b)+(x.sw>=0?", push "+pinShort(x.sw):""));
  $("#wizFound").textContent="Keys: "+(wiz.keys.length?wiz.keys.map((q,i)=>(i+1)+" = "+pinShort(q)).join(", "):"none yet")+(wiz.i>0?" · Dial 1: "+d(wiz.d[0]):"")+(wiz.i>2?" · Dial 2: "+d(wiz.d[1]):"")}
function wizGo(i){wiz.acc={};wiz.i=i;if(i>=WIZ.length)wizEnd(true);else wizShow()}
function wizNext(){const k=WIZ[wiz.i][0];      // the button skips what the step was waiting for
  if(k=="keys")wizGo(1);else if(k=="turn0")wizEnd(true);else if(k=="push0")wizGo(3);else if(k=="turn1")wizEnd(true);else wizEnd(true)}
function wizFeed(pins){const first=!wiz.last;const last=wiz.last||{};wiz.last={};const k=WIZ[wiz.i][0];
  for(const q of pins){const dlt=first?0:q.c-(last[q.g]??q.c);wiz.last[q.g]=q.c;if(dlt<=0)continue;
    if(k=="keys"){if(!wiz.seen.has(q.g)&&wiz.keys.length<(M.maxKeys||15)){wiz.keys.push(q.g);wiz.seen.add(q.g)}}
    else if(wizDialPin(q.g))continue;
    else if(k=="push0"||k=="push1"){wizTake(q.g);wiz.d[k=="push0"?0:1].sw=q.g;wizGo(wiz.i+1);return}
    else wiz.acc[q.g]=(wiz.acc[q.g]||0)+dlt}
  if(k=="turn0"||k=="turn1"){const two=Object.entries(wiz.acc).filter(e=>e[1]>=3).sort((x,y)=>y[1]-x[1]).slice(0,2).map(e=>+e[0]).sort((x,y)=>x-y);
    if(two.length==2){const dd=wiz.d[k=="turn0"?0:1];dd.a=two[0];dd.b=two[1];two.forEach(wizTake);wizGo(wiz.i+1);return}}
  wizShow()}
function wizEnd(apply){const w=wiz;wiz=null;$("#wiz").hidden=true;$("#wizStart").hidden=false;if(!apply||!w)return;
  if(w.keys.length)C.keys=w.keys.map((pin,i)=>C.keys[i]?Object.assign(C.keys[i],{pin}):{pin,name:"Key "+(i+1),press:{t:"preset",n:i+1},hold:{t:"none",n:1}});
  else C.keys.forEach(k=>{if(w.seen.has(k.pin))k.pin=-1});
  w.d.forEach((x,j)=>{if(C.dials[j])Object.assign(C.dials[j],{a:x.a,b:x.b,sw:x.sw})});
  SEL=null;renderDials();renderKeys();touch();
  msg("Mapped "+w.keys.length+" key"+(w.keys.length==1?"":"s")+" and "+w.d.filter(x=>x.a>=0).length+" dial(s). Turn each dial: if it goes the wrong way, click it and tick Reverse direction. Then Save.","ok")}
async function pollPad(){if(document.hidden||!padSeen)return;try{const r=await api("/api/pins");if(wiz){wizFeed(r.pins);return}for(const p of r.pins){const els=padEls[p.g]||[];
  const hit=padPrev[p.g]!==undefined&&p.c!=padPrev[p.g];padPrev[p.g]=p.c;
  if(hit&&learn!==null){learned(p.g);return}
  for(const e of els){e.classList.toggle("low",p.v==0);if(hit){e.classList.add("hit");clearTimeout(e._t);e._t=setTimeout(()=>e.classList.remove("hit"),450)}}}}catch(e){}}
if("IntersectionObserver"in window)new IntersectionObserver(es=>{padSeen=es[0].isIntersecting;if(padSeen&&!padTimer)padTimer=setInterval(pollPad,350);if(!padSeen&&padTimer){clearInterval(padTimer);padTimer=null}}).observe($("#padsec"));
// Play with your mouse: wheel / drag / keys -> dial turns sent to the pad (~30 per second, never piling up)
const toyDial=()=>{const i=C?C.dials.findIndex(x=>x.role=="toy"):-1;return i<0?1:i};
const otherDial=()=>1-toyDial();
let p2=false;try{p2=localStorage.getItem("btlP2")=="1"}catch(e){}      // this device plays the 2nd dial
const mMain=()=>p2?otherDial():toyDial(),mAlt=()=>p2?toyDial():otherDial();
let mRev=[false,false];try{mRev=JSON.parse(localStorage.getItem("btlRev")||"[false,false]")}catch(e){}   // per box: flip left/right
const rv=b=>mRev[b]?-1:1;
function setRev(b,on){mRev[b]=on;try{localStorage.setItem("btlRev",JSON.stringify(mRev))}catch(e){}}
function setP2(on){p2=on;try{localStorage.setItem("btlP2",on?"1":"0")}catch(e){}markMode()}
const isTouch=()=>document.body.classList.contains("touch");   // phone or tablet: drag boxes, no keyboard hints
let mOn=false,mAcc=[0,0],mPx=[0,0],mBusy=false,mDrag=null;
let curMode=-1,toyOn=false;
const shortMode=m=>(TOYS[m]||"").replace(/ \(.*$/,"");
// one button per mode, in your order (skipped ones after, dimmed); click = play it
function renderModes(){const box=$("#mmodes");if(!box||!C)return;box.innerHTML="";
  const all=allModes(),ord=(C.toyOrder&&C.toyOrder.length)?C.toyOrder.filter(i=>TOYS[i]&&!EXTRA.includes(i)):all,rest=all.filter(i=>!ord.includes(i));
  for(const m of[...ord,...rest])box.append(el("button",{class:"sm"+(m==curMode&&toyOn?" cur":"")+(ord.includes(m)?"":" skip"),"data-m":m,title:TOYS[m],
    on:{click:async e=>{e.stopPropagation();curMode=m;toyOn=true;markMode();try{await post("/api/test",{t:"toy",n:m})}catch(err){msg(err.message,"err")}}}},shortMode(m)))}
// what the 2nd dial does in each mode (Draw & erase: eraser, or trail length after a click)
const SECOND={0:"tail length",1:"second player",2:"how long the paint lasts",4:"launcher at the far end",5:"tail length",6:"where it's tied",7:"gravity",8:"douses the fire",9:"how much rain",10:"second swarm",11:"how much rain and fire",12:"eraser",13:"fine moves",14:"hurries the ghosts (the only way he gets caught)",15:"how many beams (1-20)",16:"how fast the other balls drift",17:"the paddle at the far end",18:"the far paddle (the computer plays it until you do)",19:"how bright the glow between hits is",20:"how many bars",21:"how many drops (click it: tail length)",22:"10 LEDs a click (click it: red or white)"};
let shiftHeld=false;
function showModeHelp(){const h=$("#mhelp");if(!h)return;const name=toyOn&&curMode>=0?shortMode(curMode):"",p=name&&[...document.querySelectorAll("#modehelp p")].find(x=>x.dataset.mode==name);
  $("#mhelpbox").style.display=p?"":"none";if(!p)return;$("#mhelpsum").textContent="How "+name+" works";
  h.innerHTML=p.innerHTML.replace(/^<b>[^<]*<\/b>:\s*/,"").replace(/ id="[^"]*"/g,"")}
function markMode(){showModeHelp();document.querySelectorAll("#mmodes button").forEach(b=>b.classList.toggle("cur",toyOn&&+b.dataset.m==curMode));
  if(mOn)$("#mtitle").textContent=(isTouch()?"Player 1: the ":"Your mouse wheel is the ")+(p2?"2nd dial (player 2)":"toy dial")+(toyOn&&curMode>=0?" · "+shortMode(curMode):"");
  $("#mp2").checked=p2;$("#m1name").textContent=p2?"2nd dial":"toy dial";$("#m2name").textContent=p2?"toy dial":"2nd dial";
  let w="";if(lastSt&&toyOn){if(!lastSt.dual){const o=C&&C.dials[otherDial()];w=o?ROLES.find(r=>r[0]==o.role)?.[1]||"":""}else w=curMode==12&&lastSt.alt?"trail length":curMode==21&&lastSt.alt?"tail length (click it: how many drops)":(SECOND[curMode]||"")}
  w=w?": "+w.replace(" (move the light)","").toLowerCase():"";$("#m2what").textContent=p2?"":w;$("#m1what").textContent=p2?w:"";$("#b2what").textContent=p2?"the toy dial":"the 2nd dial"+w;
  $("#mr1").classList.toggle("act",mOn&&!shiftHeld);$("#mr2").classList.toggle("act",mOn&&shiftHeld)}
function mSet(on){mOn=on;const b=$("#mbox");b.classList.toggle("on",on);
  if(on&&!toyOn&&curMode>=0)post("/api/test",{t:"toy",n:curMode}).catch(()=>{});   // the toy starts with a push; taking the mouse is this page's push
  $("#mtitle").textContent=isTouch()?"Player 1: drag here":on?"Your mouse wheel is the toy dial":"Click here to take control";if(on)markMode();
  $("#mhint").textContent=on?"Click = next mode · right-click = click the 2nd dial · Esc = let go":"Click to start · then click = next mode · right-click = click the 2nd dial · Esc = let go";
  markMode();if(on)b.focus()}
let mLast=0;
function mAdd(d,px){let per=curMode==22?100:50;  // a mouse notch (100) = 2 clicks (LED finder: 1, so a notch is one LED)
  if(curMode==13){const now=performance.now(),gap=now-mLast;mLast=now;      // laser: 1 LED per slow notch, more the faster you scroll
    per=gap<45?18:gap<90?30:gap<170?50:100}
  mPx[d]+=px;const n=Math.trunc(mPx[d]/per);if(n){mPx[d]-=n*per;mAcc[d]+=n}}
async function mPump(){if(mBusy)return;for(const d of[0,1]){if(!mAcc[d])continue;let n=mAcc[d];mAcc[d]=0;
    if(C&&C.dials[d]&&C.dials[d].rev)n=-n;                // the pad flips reversed dials; undo that so up is up
    mBusy=true;try{await post("/api/turn",{d,n},3000)}catch(e){}mBusy=false}}   // a turn that takes over 3 s is dropped, so later ones still go
setInterval(mPump,33);
let aimKey="";
function showAim(s){const n=(C&&C.lights||[]).filter(h=>h).length,row=$("#aimrow");if(!row)return;row.style.display=$("#aimhelp").style.display=n>1?"":"none";if(n<2)return;
  const key=C.lights.join("|")+JSON.stringify(NAMES),sel=$("#aimsel");
  if(key!=aimKey){aimKey=key;sel.innerHTML="";sel.append(opt(-1,"All my lights",-1));C.lights.forEach((h,i)=>{if(h)sel.append(opt(i,"Light "+(i+1)+(NAMES[h]?": "+NAMES[h]:" ("+h+")"),-1))})}
  if(document.activeElement!=sel)sel.value=String(s.aim===undefined?-1:s.aim)}
async function setAim(i){try{await post("/api/aim",{i});msg(i<0?"Keys and dials act on all your lights":"Aimed at light "+(i+1),"ok")}catch(e){msg(e.message,"err")}}
// Per light: where the toy plays and where the corners are (C.strips, keyed by the light's address)
function strip(h){C.strips=C.strips||{};return C.strips[h]||(C.strips[h]={from:0,to:-1,walls:""})}
function renderStrips(){const box=$("#strips");if(!box||!C)return;box.innerHTML="";
  C.lights.forEach((h,i)=>{if(!h)return;const s=strip(h),n=LEDS[h]||0;
    const num=(v,ph,set)=>el("input",{type:"number",min:0,max:n?n-1:5000,value:v<0?"":v,placeholder:ph,style:"width:84px",on:{change:e=>{set(e.target.value===""?-1:Math.max(0,+e.target.value));touch()}}});
    box.append(el("div",{style:"margin-top:10px;font-weight:600"},"Light "+(i+1)+(NAMES[h]?": "+NAMES[h]:"")+(n?" ("+n+" LEDs)":"")),el("div",{class:"row",style:"margin-top:4px;justify-content:flex-start;gap:8px"},
      el("span",{},"Toy from LED"),num(s.from,"0",v=>s.from=v<0?0:v),el("span",{},"to"),num(s.to,n?String(n-1):"the end",v=>s.to=v),
      el("span",{},"corners at"),el("input",{type:"text",value:s.walls,placeholder:"e.g. 120, 240",style:"width:150px",on:{change:e=>{s.walls=e.target.value.replace(/[^0-9, ]/g,"");touch()}}})))})}
let finderAt=null;
function showFinder(s){const b=$("#finderbox");if(!b)return;const on=s.toy&&s.toyMode==22&&s.finderLed!==undefined;b.style.display=on?"":"none";if(!on){finderAt=null;const mf=$("#mfind");if(mf)mf.style.display="none";return}
  finderAt={l:s.finderLight,n:s.finderLed};{const mf=$("#mfind");if(mf){mf.style.display="";mf.textContent="LED "+s.finderLed}}const h=s.finderLight>=0?C.lights[s.finderLight]:null;
  $("#finderled").textContent="LED "+s.finderLed+(s.finderLight>=0?" on light "+(s.finderLight+1)+(NAMES[h]?" ("+NAMES[h]+")":""):" (on each light)")}
function useFinder(what){if(!finderAt||!C)return;const h=C.lights[finderAt.l>=0?finderAt.l:0];if(!h)return;const s=strip(h),n=finderAt.n;
  if(what=="from")s.from=n;else if(what=="to")s.to=n;else{const w=s.walls.split(/[^0-9]+/).filter(x=>x!=="").map(Number);if(!w.includes(n))w.push(n);s.walls=w.sort((a,b)=>a-b).join(", ")}
  renderStrips();touch();msg("Filled in: press Save to keep it","")}
async function revFx(on){try{await post("/api/test",{t:"json",b:JSON.stringify({seg:{rev:on}}),s2:"all"});msg(on?"Normal effects reversed":"Normal effects back to normal","ok")}catch(e){msg(e.message,"err")}}
async function webPush(d){try{await post("/api/push",{d})}catch(e){msg(e.message,"err")}}
(function(){const b=$("#mbox");if(matchMedia("(pointer:coarse)").matches){document.body.classList.add("touch");$("#mtitle").textContent="Player 1: drag here"}
  b.addEventListener("click",e=>{if(e.pointerType&&e.pointerType!="mouse")return;if(!mOn){mSet(true);return}webPush(toyDial())});   // touch is handled below
  b.addEventListener("contextmenu",e=>{e.preventDefault();if(mOn)webPush(otherDial())});
  document.addEventListener("click",e=>{if(mOn&&!b.contains(e.target)&&!e.target.closest("#mmodes,.mbtns"))mSet(false)});   // mode buttons keep control
  const sh=e=>{if(e.shiftKey!=shiftHeld){shiftHeld=e.shiftKey;markMode()}};
  document.addEventListener("keyup",sh);window.addEventListener("blur",()=>{shiftHeld=false;markMode()});
  document.addEventListener("keydown",e=>{sh(e);if(!mOn)return;if(e.key=="Escape"){mSet(false);return}
    const k={ArrowUp:1,ArrowRight:1,ArrowDown:-1,ArrowLeft:-1}[e.key];if(k){e.preventDefault();mAcc[e.shiftKey?mAlt():mMain()]+=k}
    const k2={d:1,w:1,a:-1,s:-1}[(e.key||"").toLowerCase()];if(k2&&!e.ctrlKey&&!e.metaKey&&!e.altKey){e.preventDefault();mAcc[mAlt()]+=k2}   // a second person on the same keyboard
    if(e.key==" "||e.key=="Enter"){e.preventDefault();webPush(toyDial())}});
  window.addEventListener("wheel",e=>{if(!mOn)return;e.preventDefault();sh(e);
    let dy=e.deltaY||e.deltaX;if(e.deltaMode==1)dy*=33;else if(e.deltaMode==2)dy*=400;
    mAdd(e.shiftKey?mAlt():mMain(),-dy*rv(e.shiftKey?1:0))},{passive:false});   // wheel up = turn up
  b.addEventListener("pointerdown",e=>{if(e.pointerType=="mouse")return;const first=!mOn;if(first)mSet(true);mDrag={x:e.clientX,t:Date.now(),moved:false,first};b.setPointerCapture(e.pointerId)});
  b.addEventListener("pointermove",e=>{if(!mDrag)return;const dx=e.clientX-mDrag.x;mDrag.x=e.clientX;if(Math.abs(dx)>0)mDrag.moved=true;mAdd(mMain(),dx*4*rv(0))});
  b.addEventListener("pointerup",e=>{if(!mDrag)return;const tap=!mDrag.moved&&!mDrag.first&&Date.now()-mDrag.t<300;mDrag=null;if(tap)webPush(toyDial())});
  b.addEventListener("pointercancel",()=>{mDrag=null});
  // Player 2's box: its own finger (or mouse drag) turns the other dial, at the same time as box 1
  const b2=$("#mbox2");let d2=null;
  b2.addEventListener("pointerdown",e=>{d2={x:e.clientX,t:Date.now(),moved:false};b2.classList.add("on");b2.setPointerCapture(e.pointerId)});
  b2.addEventListener("pointermove",e=>{if(!d2)return;const dx=e.clientX-d2.x;d2.x=e.clientX;if(dx)d2.moved=true;mAdd(mAlt(),dx*4*rv(1))});
  const up2=tap=>{if(!d2)return;const t=tap&&!d2.moved&&Date.now()-d2.t<300;d2=null;b2.classList.remove("on");if(t)webPush(mAlt())};
  b2.addEventListener("pointerup",()=>up2(true));b2.addEventListener("pointercancel",()=>up2(false));
  $("#mrev1").checked=mRev[0];$("#mrev2").checked=mRev[1];
})();
// Pad simulator: keys and dials you can tap on a phone. A press goes to /api/key (the key's own
// action), a dial turn joins the play box's queue so it reaches the pad the same way.
const buzz=ms=>{try{navigator.vibrate&&navigator.vibrate(ms)}catch(e){}};
function simPress(t,tap,hold){let tm=null,fired=false,on=false;
  const end=go=>{if(!on)return;on=false;clearTimeout(tm);t.classList.remove("down");if(go&&!fired){buzz(8);tap()}};
  t.addEventListener("pointerdown",e=>{on=true;fired=false;t.classList.add("down");t.setPointerCapture(e.pointerId);
    if(hold)tm=setTimeout(()=>{fired=true;buzz(30);hold()},600)});
  t.addEventListener("pointerup",()=>end(true));t.addEventListener("pointercancel",()=>end(false));
  t.addEventListener("contextmenu",e=>e.preventDefault())}
async function simKey(i,hold){if(dirty)msg("The pad uses your saved settings: press Save first to try your changes","");
  try{await post("/api/key",{k:i,hold})}catch(e){msg(e.message,"err")}}
function simKnob(k,i){let g=null,rot=0;const ang=e=>{const r=k.getBoundingClientRect();return Math.atan2(e.clientY-r.top-r.height/2,e.clientX-r.left-r.width/2)*57.3};
  const spin=deg=>{rot+=deg;k.style.transform="rotate("+rot+"deg)"};
  k.addEventListener("pointerdown",e=>{g={a:ang(e),acc:0,moved:false,fired:false,t:Date.now()};k.classList.add("down");k.setPointerCapture(e.pointerId);
    g.tm=setTimeout(()=>{if(g&&!g.moved){g.fired=true;buzz(30);post("/api/push",{d:i,hold:true}).catch(err=>msg(err.message,"err"))}},600)});
  k.addEventListener("pointermove",e=>{if(!g)return;const a=ang(e);let d=a-g.a;g.a=a;if(d>180)d-=360;if(d<-180)d+=360;   // clockwise = turn up
    g.acc+=d;if(Math.abs(g.acc)>6&&!g.moved){g.moved=true;clearTimeout(g.tm)}if(!g.moved)return;
    const n=Math.trunc(g.acc/15);if(n){g.acc-=n*15;mAcc[i]+=n;spin(n*15);buzz(4)}});
  const end=tap=>{if(!g)return;clearTimeout(g.tm);const t=tap&&!g.moved&&!g.fired;g=null;k.classList.remove("down");if(t){buzz(8);webPush(i)}};
  k.addEventListener("pointerup",()=>end(true));k.addEventListener("pointercancel",()=>end(false));
  k.addEventListener("wheel",e=>{e.preventDefault();e.stopPropagation();let dy=e.deltaY||e.deltaX;if(e.deltaMode==1)dy*=33;mAdd(e.shiftKey?1-i:i,-dy);spin(dy<0?15:-15)},{passive:false});   // Shift + scroll turns the other dial, like the play box
  k.addEventListener("contextmenu",e=>e.preventDefault())}
function renderSim(){const d=$("#simd"),ks=$("#skeys");if(!d||!C)return;d.innerHTML="";ks.innerHTML="";
  const has=a=>a&&a.t&&a.t!="none";
  for(const i of(C.dial1Right?[1,0]:[0,1])){const x=C.dials[i];if(!x)continue;const r=ROLES.find(q=>q[0]==x.role),k=el("div",{class:"sknob",title:"Drag round to turn, tap to push"},el("i"));
    d.append(el("div",{},k,el("div",{class:"lab"},el("b",{},"Dial "+(i+1)),el("div",{},r?r[1].replace(" (move the light)",""):""),el("div",{},"tap: "+actText(x.push)),has(x.hold)?el("div",{},"hold: "+actText(x.hold)):null)));simKnob(k,i)}
  ks.style.gridTemplateColumns="repeat("+(C.padCols||3)+",minmax(0,1fr))";
  C.keys.forEach((key,i)=>{const b=el("button",{type:"button"},el("b",{},String(i+1)),actText(key.press),has(key.hold)?el("div",{class:"sub"},"hold: "+actText(key.hold)):null);
    simPress(b,()=>simKey(i,false),has(key.hold)?()=>simKey(i,true):null);ks.append(b)})}
// Notepad: looks the pad was told to remember
const hex=c=>"#"+[0,1,2].map(i=>((c&&c[i])||0).toString(16).padStart(2,"0")).join("");
async function loadLooks(){const box=$("#looks");try{const L=await api("/api/looks");box.innerHTML="";
  if(!L.length){box.append(el("div",{class:"sub"},"Nothing noted yet."));return}
  for(let i=L.length-1;i>=0;i--){const e=L[i];const t=el("span",{class:"t"});
    if(e.toy!==undefined)t.textContent="Light toy: "+shortMode(e.toy);
    else{(e.col||[]).slice(0,3).forEach(c=>{if(c&&(c[0]||c[1]||c[2]))t.append(el("i",{class:"sw",style:"background:"+hex(c),title:hex(c)}))});
      t.append(" "+(FX[e.fx]||("Effect "+e.fx))+" · "+(PAL[e.pal]||("Palette "+e.pal))+" · speed "+e.sx+" · intensity "+e.ix+" · brightness "+Math.round(e.bri/2.55)+"%"+(e.ps?" · from preset "+e.ps+(PRE[e.ps]?": "+PRE[e.ps]:""):"")+(e.pl?" · playlist "+e.pl+(PRE[e.pl]?": "+PRE[e.pl]:""):""))}
    box.append(el("div",{class:"look"},el("b",{},String(i+1)),t,
      el("button",{class:"sm",on:{click:async()=>{try{const r=await post("/api/looks",{show:i});msg(r.ok?"Showing it":r.err,r.ok?"ok":"err")}catch(x){msg(x.message,"err")}}}},"Show it"),
      el("button",{class:"sm bad",title:"Delete this note",on:{click:async()=>{if(!confirm("Delete this note?"))return;try{await post("/api/looks",{del:i});loadLooks()}catch(x){msg(x.message,"err")}}}},"✕")))}
  }catch(e){box.textContent="Couldn't load the notes"}}
async function lookAdd(){try{const r=await post("/api/looks",{add:true});if(r.ok){msg("Noted","ok");loadLooks()}else msg(r.err,"err")}catch(e){msg(e.message,"err")}}
setInterval(()=>{if(!document.hidden)loadLooks()},15000);
let savedWifi=0;
// the web addresses in a list: anything starting with http, split on spaces and line breaks
// web addresses in a list: with http:// or https://, or the short form without http:// (like the pad accepts:
// an address with a dot or :port before the first "/"). shortUrl drops http:// so more fit in one action.
const urlLines=v=>String(v||"").split(/\s+/).filter(x=>/^https?:\/\//.test(x)||(/^[A-Za-z0-9][A-Za-z0-9.:-]*\/./.test(x)&&/[.:]/.test(x.split("/")[0])));
const shortUrl=u=>u.replace(/^http:\/\//,"");
// the same switch and action, however it's written: .../relay/0?turn=off and .../rpc/Switch.Set?id=0&on=false
function urlKey(u){u=shortUrl(u);const m=/^([^\/]+)\/(?:relay\/(\d+)\?turn=(on|off|toggle)|rpc\/Switch\.(Set|Toggle)\?id=(\d+)(?:&on=(true|false))?)$/.exec(u);
  if(!m)return u;return m[1]+"|"+(m[2]!==undefined?m[2]+"|"+m[3]:m[5]+"|"+(m[4]=="Toggle"?"toggle":m[6]=="true"?"on":"off"))}
// battery pads: the level at the top of the page. A reading under 2.5 V isn't a working cell: say there is none.
function batTop(s){const t=$("#batTop"),none=s.batMv<2500,has=s.usbPower||s.batMv!==undefined;t.hidden=!has;if(!has)return;const c=t.querySelector(".cell"),low=!s.usbPower&&s.batPct<=10;
  c.hidden=!!s.usbPower||none;c.classList.toggle("low",low);c.firstChild.style.width=(s.batPct||0)+"%";
  t.querySelector("b").textContent=s.usbPower?"On USB power":none?"No battery found":"Battery about "+s.batPct+"% ("+(s.batMv/1000).toFixed(2)+" V)"+(low?": charge it soon":"")}
function batLine(){const s=lastSt,b=$("#batNow");if(!b||!s)return;batTop(s);b.textContent=s.usbPower?"Now: on USB power.":s.batMv<2500?"Now: no battery found (is it in, and the right way round?).":s.batMv!==undefined?"Now: battery at "+(s.batMv/1000).toFixed(2)+" V, about "+s.batPct+"%"+(s.batPct<=10?" (low: charge it soon)":"")+".":(C&&C.batPin>=0?"Now: no reading yet.":"")}
function wifiLine(){const s=lastSt;if(!s||s.txPower===undefined||!C)return;const pending=(C.wifiPower||0)!=savedWifi;
  const w=$("#wifiNow");w.className=pending?"sub err":"sub";
  w.textContent=(pending?"Not applied yet: press Save to switch. ":"")+"Sending at "+s.txPower+" dBm now"+((C.wifiPower||0)==1&&!pending?" (automatic: it steps down every 10 s while the signal is strong)":"")+". Router signal here: "+s.rssi+" dBm ("+(s.rssi>-55?"strong":s.rssi>-68?"good":s.rssi>-78?"weak":"very weak")+"). "+(s.txBoost?"The pad lost Wi-Fi on the lower setting, so it went back to full power by itself. Pick a higher setting, or move it closer to the router.":"If the signal ever gets too weak on a low setting, the pad goes back to full power by itself.")}
async function save(){try{const r=await post("/api/config",C);if(!r.ok){msg(r.err||"Not saved","err");return}dirty=false;$("#modelNote").textContent="";savedWifi=C.wifiPower||0;setTimeout(status,600);
  if(r.restart){msg("Saved. Restarting to apply new wiring…","ok");setTimeout(()=>location.reload(),6000)}else msg("Saved","ok")}catch(e){msg("Not saved: "+e.message,"err")}}
async function saveWifi(){const s=$("#wssid").value.trim();if(!s){msg("Enter a Wi-Fi name","err");return}
  if(!confirm("The pad will restart and join "+s+". If the password is wrong it opens its setup network again."))return;
  try{await post("/api/wifi",{ssid:s,pass:$("#wpass").value});msg("Restarting…","ok")}catch(e){msg(e.message,"err")}}
function upload(){const f=$("#fw").files[0];if(!f){msg("Choose a .bin file first","err");return}const fd=new FormData();fd.append("update",f,f.name);
  const x=new XMLHttpRequest();x.open("POST","/update");x.upload.onprogress=e=>{if(e.lengthComputable)$("#upst").textContent="Uploading "+Math.round(e.loaded*100/e.total)+"%"};
  x.onload=()=>{if(x.status==200){$("#upst").textContent="Updated! Restarting…";setTimeout(()=>location.reload(),9000)}else $("#upst").textContent="Update failed: "+x.responseText};
  x.onerror=()=>$("#upst").textContent="Upload failed";x.send(fd)}
async function factory(){if(!confirm("Erase Wi-Fi and every button setting? This can't be undone."))return;try{await post("/api/reset",{});msg("Erased. The pad is restarting into setup mode.","ok")}catch(e){msg(e.message,"err")}}
// Wiring checker
let pinTimer=null,pinPrev={};
function usedBy(p){const u=[];C.dials.forEach((x,i)=>{if(x.a==p)u.push("Dial "+(i+1)+" A");if(x.b==p)u.push("Dial "+(i+1)+" B");if(x.sw==p)u.push("Dial "+(i+1)+" push")});C.keys.forEach((k,i)=>{if(k.pin==p)u.push(k.name||"Key "+(i+1))});return u.join(", ")||"not used"}
async function pollDbg(){try{const g=await api("/api/debug");$("#dialdbg").textContent=g.dials.map((x,i)=>"Dial "+(i+1)+": "+x.clicks+" clicks counted"+(x.garbled?" ("+x.garbled+" garbled signals)":"")+(x.half?", half-step dial":"")).join(" · ")+" · toy "+(g.toy.active?(g.toy.paused?"paused":"playing"):"off")+(g.loopMaxMs>200?" · pad stalled "+Math.round(g.loopMaxMs)+" ms":"")}catch(e){}}
async function pollPins(){pollDbg();try{const r=await api("/api/pins");const d=$("#pins");d.innerHTML="";for(const p of r.pins){const hit=pinPrev[p.g]!==undefined&&p.c!=pinPrev[p.g];pinPrev[p.g]=p.c;
  d.append(el("div",{class:"pin"+(p.v==0?" low":"")+(hit?" hit":"")},el("b",{},pinName(p.g)),el("div",{class:"sub"},usedBy(p.g))))}}catch(e){}}
$("#pinbox").addEventListener("toggle",e=>{if(e.target.open){pollPins();pinTimer=setInterval(pollPins,300)}else{clearInterval(pinTimer)}});
let stTimer=null,updating=false,updAsked=false,lastSt=null;let updOkWas="",updOkT=0;
async function status(){let fast=false;try{const s=await api("/api/status");if(!lastSt)goByNumber(s.ip);lastSt=s;showAim(s);showFinder(s);if(s.toy&&s.toyMode==22)fast=true;{const mi2=$("#musicin2");if(mi2)mi2.textContent=s.musicApp?"This pad can hear the app right now"+(s.musicBpm?" ("+s.musicBpm+" BPM).":"."):"This pad can't hear the app right now (it's closed, or on another network).";const mi=$("#musicin");if(mi)mi.innerHTML=s.musicApp?"<b>BTL Music app: heard right now"+(s.musicBpm?", following the beat at "+s.musicBpm+" BPM":", no steady beat")+".</b>":"<b>BTL Music app: not heard.</b>"}$("#who").textContent=s.name+" · "+s.ip+" · "+s.host+".local · v"+s.version+" · "+s.boardName+(s.toy?" · toy playing":"")+(s.sleepLeft>0?" · lights off in "+Math.ceil(s.sleepLeft/60)+" min":"")+(s.paused?" · paused":"")+(s.toy&&s.dual?" · both dials play":"");FOUND=s.found||FOUND;gotNames(s);
  wifiLine();batLine();
  if(s.toyMode!==undefined){curMode=s.toyMode;toyOn=!!s.toy;markMode()}
  fast=renderUpd(s)||fast}catch(e){$("#who").textContent=updating?"Installing the update… the pad restarts in a moment":"Can't reach the pad";fast=updating}
  clearTimeout(stTimer);stTimer=setTimeout(status,finderAt?350:fast?1000:8000)}
// Firmware update over Wi-Fi: the pad downloads the newest GitHub build itself
function renderUpd(s){const st=s.updState||"",busy=s.updBusy;
  if(updating&&!busy&&s.uptime<90){updating=false;msg("Updated to v"+s.version+". Reloading…","ok");setTimeout(()=>location.reload(),1500);return false}
  if(st=="failed"&&!busy)updating=false;
  if(!updAsked&&!st&&!busy){updAsked=true;post("/api/update/check",{}).catch(()=>{})}
  $("#fwinfo").textContent="This pad: v"+s.version+" · build "+(s.fwBuild||"?");
  const checking=st=="checking"||(busy&&st!="downloading"&&st!="done");
  $("#updcheck").textContent=checking?"Checking…":"Check for updates";$("#updcheck").disabled=busy;
  $("#updgo").hidden=st!="available";$("#updgo").disabled=busy;
  $("#updbarw").hidden=!(st=="downloading"||st=="done");$("#updbar").style.width=Math.max(0,s.updPct||0)+"%";
  const m=$("#updmsg");m.className=st=="failed"?"sub err":(st=="available"||st=="done")?"sub ok":"sub";
  m.textContent=checking?"Checking GitHub for a newer version… a few seconds.":({uptodate:"Up to date (newest is "+s.updLatest+").",
    available:"A newer version is ready: "+s.updLatest+". Takes about a minute and keeps your Wi-Fi, lights, dials and keys.",
    downloading:"Downloading and installing… "+Math.max(0,s.updPct)+"%. Leave the pad plugged in.",done:"Installed. Restarting…",
    failed:"That didn't work: "+(s.updErr||"unknown error")+". Nothing was changed; try again."}[st]||"");
  // a green check when it says up to date, fading away after 10 seconds (shown again on the next check)
  {const ok=$("#updok");if(st=="uptodate"&&!checking&&updOkWas!="uptodate"){ok.style.display="inline-block";ok.classList.remove("on");void ok.offsetWidth;ok.classList.add("on");
     clearTimeout(updOkT);updOkT=setTimeout(()=>{ok.classList.remove("on");setTimeout(()=>{if(!ok.classList.contains("on"))ok.style.display="none"},1100)},10000)}
   if(st!="uptodate"||checking){ok.classList.remove("on");ok.style.display="none"}updOkWas=checking?"checking":st}
  $("#updsum").textContent="Update firmware"+(st=="available"?" · update ready":"");
  if(st=="downloading"||st=="done")updating=true;
  let later="";try{later=localStorage.getItem("updLater")||""}catch(e){}
  $("#updbanner").hidden=!(st=="available"&&s.updLatest!==later)||updating;
  $("#updbtext").textContent="Update ready: v"+s.updLatest+". It takes about a minute and keeps all your settings.";
  return busy||updating}
async function updCheck(){try{const r=await post("/api/update/check",{});if(!r.ok){msg(r.err,"err");return}$("#updcheck").textContent="Checking…";$("#updcheck").disabled=true;status()}catch(e){msg(e.message,"err")}}
async function updRun(){if(!confirm("Install the newer firmware now? The pad restarts when it's done (about a minute)."))return;
  try{const r=await post("/api/update/run",{});if(!r.ok){msg(r.err,"err");return}updating=true;$("#updbanner").hidden=true;$("#updbox").open=true;$("#updbox").scrollIntoView({behavior:"smooth"});msg("Updating… leave the pad plugged in","ok");status()}catch(e){msg(e.message,"err")}}
function updLater(){try{localStorage.setItem("updLater",lastSt?lastSt.updLatest:"")}catch(e){}$("#updbanner").hidden=true}
window.addEventListener("beforeunload",e=>{if(dirty){e.preventDefault();e.returnValue=""}});
$("#patgo").onclick=()=>{$("#patgo").textContent="Play it";if(patMode=="save")patSave(patRoute,true);else patPlay(patRoute,true)};
$("#patnext").onclick=()=>patSay({type:"next"});
const patStopNow=()=>{patSay({type:"stop"});patNext=null;post("/api/frame/stop",{}).catch(()=>{});patShow("Stopped.");loadStored()};
$("#patstop").onclick=patStopNow;loadStored();
// Opened from the website: #patterns/p/<id>, /s/<code> or /l/<seconds>/<ids> (+ "&ok": flashing already agreed there), or #toy/<n>
// A link from the website (#patterns/..., #save/..., #toy/n) acts once: the address forgets it straight away, so
// this page reloading (by itself after a pad update, or a refresh) doesn't play it again over whatever a key
// started since (seen: Candle from a key taken over by an old Play on my lights tab after an update).
async function patHash(){const h=location.hash;let m;
  if(/^#(patterns|save|toy)\//.test(h))history.replaceState(null,"",location.pathname+location.search);
  if((m=/^#patterns(\/(?:(?:p|s)\/[A-Za-z0-9_-]+|l\/\d+\/[a-z0-9,-]+))(&ok)?$/.exec(h))){patPlay(m[1],!!m[2]);$("#patsec").scrollIntoView()}
  else if((m=/^#save(\/(?:p|s)\/[A-Za-z0-9_-]+)(&ok)?$/.exec(h))){patSave(m[1],!!m[2]);$("#patsec").scrollIntoView()}
  else if((m=/^#toy\/(\d+)$/.exec(h))){const n=+m[1],name=TOYS[n];if(!name){patShow("No toy number "+n);return}
    try{const r=await post("/api/test",{t:"toy",n});patShow(r.ok?"Playing the "+name.replace(/ \(.*$/,"")+" toy on your lights: play it with your dials.":"Couldn't start the toy: "+(r.err||"no answer"),false,false,true)}catch(e){patShow("Couldn't start the toy: "+e.message)}
    $("#patstop").onclick=async()=>{await post("/api/test",{t:"toystop"}).catch(()=>{});patShow("Stopped.");$("#patstop").onclick=patStopNow};$("#patsec").scrollIntoView()}}
window.addEventListener("hashchange",patHash);patHash();
(async()=>{try{M=await api("/api/meta");C=await api("/api/config");savedWifi=C.wifiPower||0;renderAll();status();
  const [fx,pal,pre]=await Promise.allSettled([api("/api/wled?p=/json/eff"),api("/api/wled?p=/json/pal"),api("/api/wled?p=/presets.json")]);
  if(fx.status=="fulfilled"&&Array.isArray(fx.value))FX=fx.value;if(pal.status=="fulfilled"&&Array.isArray(pal.value))PAL=pal.value;
  if(pre.status=="fulfilled"&&typeof pre.value=="object"){for(const[i,o]of Object.entries(pre.value))if(+i>0&&o&&o.n!==undefined)PRE[i]=o.n||("Preset "+i)}
  renderAll();msg("")}catch(e){msg("Couldn't load settings: "+e.message,"err")}})();
</script></body></html>)BTLPAGE";
