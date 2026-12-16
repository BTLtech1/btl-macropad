"""The control page (one self-contained HTML file, served to your own browser only)."""
PAGE = r"""<!doctype html><html lang="en"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>BTL Music</title>
<style>
:root{--bg:#f4f3ef;--card:#fff;--ink:#1c1b19;--mute:#6b675f;--line:#d9d5cb;--acc:#c2410c;--ok:#15803d;--bad:#b91c1c}
@media(prefers-color-scheme:dark){:root{--bg:#141311;--card:#1e1c19;--ink:#f1eee7;--mute:#a39e93;--line:#38342e;--acc:#fb923c;--ok:#4ade80;--bad:#f87171}}
*{box-sizing:border-box}body{margin:0;background:var(--bg);color:var(--ink);font:16px/1.5 system-ui,Segoe UI,sans-serif}
main{max-width:640px;margin:0 auto;padding:20px 16px 40px}
h1{font-size:22px;margin:0 0 2px}.sub{color:var(--mute);font-size:14px}
.card{background:var(--card);border:1px solid var(--line);border-radius:10px;padding:16px;margin-top:14px}
.card h2{font-size:15px;margin:0 0 10px;text-transform:uppercase;letter-spacing:.04em;color:var(--mute)}
#status{font-weight:600}#status.ok{color:var(--ok)}#status.bad{color:var(--bad)}
.lamps{display:grid;grid-template-columns:repeat(auto-fit,minmax(92px,1fr));gap:8px}
.lamp{border:1px solid var(--line);border-radius:8px;padding:12px 4px 8px;text-align:center;font-size:13px;color:var(--mute);transition:background .35s,color .35s,border-color .35s}
.lamp i{display:block;width:22px;height:22px;border-radius:50%;margin:0 auto 6px;background:var(--line);transition:background .35s,box-shadow .35s}
.lamp.on{color:var(--ink);border-color:var(--c);transition:none}.lamp.on i{background:var(--c);box-shadow:0 0 14px var(--c);transition:none}
.bars{display:grid;grid-template-columns:70px 1fr;gap:6px 10px;align-items:center;margin-top:14px;font-size:13px;color:var(--mute)}
.bar{height:10px;border-radius:5px;background:var(--line);overflow:hidden}.bar b{display:block;height:100%;width:0;background:var(--acc);border-radius:5px}
label{display:block;font-weight:600;margin-top:12px}label:first-of-type{margin-top:0}
input[type=range]{width:100%;accent-color:var(--acc)}
.ends{display:flex;justify-content:space-between;font-size:13px;color:var(--mute)}
.row{display:flex;gap:10px;align-items:center;justify-content:space-between;flex-wrap:wrap}
button{font:inherit;padding:8px 14px;border-radius:8px;border:1px solid var(--line);background:var(--card);color:var(--ink);cursor:pointer}
button:hover{border-color:var(--acc)}#err{color:var(--bad);font-size:14px;margin-top:8px;white-space:pre-wrap}
.chk{display:flex;gap:8px;align-items:center;font-weight:400;margin-top:14px}
#padbox{position:relative;margin:14px auto 6px;touch-action:none;user-select:none}
.pk,.pd{position:absolute;display:flex;align-items:center;justify-content:center;text-align:center;border:1px solid var(--line);background:var(--bg);cursor:pointer;font-size:11px;line-height:1.15;overflow:hidden;padding:2px}
.pk{border-radius:7px}.pd{border-radius:50%;border-width:2px}.pk span,.pd span{max-height:100%;overflow:hidden;overflow-wrap:anywhere}
.pk:hover,.pd:hover{border-color:var(--acc)}.pk.hit,.pd.hit{background:var(--acc);color:#fff}.pk.held{background:var(--ok);color:#fff}
.pd .notch{position:absolute;inset:3px;border-radius:50%;pointer-events:none}.pd .notch:before{content:"";position:absolute;left:50%;top:0;width:4px;height:9px;margin-left:-2px;border-radius:2px;background:var(--acc)}
.pd{touch-action:none}.pd.locked{border-color:var(--acc);box-shadow:0 0 0 2px var(--acc)}
.pd .lock{position:absolute;left:50%;bottom:4px;margin-left:-8px;width:16px;height:16px;display:flex;align-items:center;justify-content:center;color:var(--mute);opacity:.55;border-radius:50%}.pd .lock:hover{opacity:1;color:var(--acc)}.pd .lock.on{opacity:1;color:#fff;background:var(--acc)}.pk.sel,.pd.sel{border-color:var(--acc);box-shadow:0 0 0 2px var(--acc)}
.pk i{position:absolute;right:3px;bottom:1px;font-style:normal;font-size:9px;color:var(--mute)}
.pd b{position:absolute;left:6px;bottom:2px;font-size:15px;padding:0 3px;color:var(--mute)}.pd b:hover{color:var(--acc)}
.prow{display:flex;gap:10px;align-items:center;margin-top:8px;flex-wrap:wrap}.prow span{min-width:130px;font-weight:600}
.prow select,.prow input[type=text],.prow input[type=number]{font:inherit;padding:6px;border-radius:8px;border:1px solid var(--line);background:var(--card);color:var(--ink);max-width:100%}
#paim{font:inherit;padding:6px;border-radius:8px;border:1px solid var(--line);background:var(--card);color:var(--ink)}
</style></head><body><main>
<h1>BTL Music <span id="ver" style="font-size:14px;font-weight:400;color:var(--mute)"></span></h1><div class="sub">Windows PC only. Listens to what this computer is playing and makes your lights follow it, on their own or through a BTL Macropad.</div>

<div class="card" id="updcard" style="display:none;border-color:var(--acc)"><div class="row"><div><b id="updtxt"></b><div class="sub" id="updsub"></div></div><span><button id="updnow">Update now</button> <a id="updlink" target="_blank" rel="noopener"><button>Download it</button></a></span></div></div>

<div class="card"><h2>Listening</h2>
<div id="status">Starting…</div><div class="sub" id="device"></div><div id="err"></div></div>

<div class="card"><h2>What it hears</h2>
<div class="lamps">
<div class="lamp" id="l_beat" style="--c:#fb923c"><i></i><span id="bpm">Beat</span></div>
<div class="lamp" id="l_kick" style="--c:#ef4444"><i></i>Bass hit</div>
<div class="lamp" id="l_clap" style="--c:#e5e5e5"><i></i>Clap / snare</div>
<div class="lamp" id="l_hat" style="--c:#eab308"><i></i>Hi-hat</div>
<div class="lamp" id="l_note" style="--c:#38bdf8"><i></i>Soft note</div>
<div class="lamp" id="l_change" style="--c:#a855f7"><i></i>Chord change</div>
</div>
<div class="bars"><span>Volume</span><div class="bar"><b id="b_volume"></b></div><span>Bass</span><div class="bar"><b id="b_bass"></b></div>
<span>Middle</span><div class="bar"><b id="b_mid"></b></div><span>Treble</span><div class="bar"><b id="b_high"></b></div></div>
<div class="sub" style="margin-top:10px">The Beat lamp follows the song's pulse once it has heard a few seconds of it, and stays dark for music without a steady beat. Slow songs are followed at their own tempo once it has heard them for a few seconds (it may show double at first). Very fast music, above about 160 BPM, is followed at half speed, so 200 shows as 100. Each other lamp should blink for its own sound. If a lamp blinks for the wrong thing, or not at all, change "How much it picks up" below.</div>
<div class="row" style="margin-top:12px;justify-content:flex-start"><button id="clip">Save the last 20 seconds</button><span class="sub" id="clipmsg">For troubleshooting on your own: saves what it just heard as a sound file in your Downloads folder, so you can play it back and compare it with what the lamps did.</span></div>
<div class="sub" style="margin-top:10px">Picking sounds out of music is hard, and this is a work in progress. If you'd like to put time into making it better, you're welcome to: it's open source, in the <code>pc-app</code> folder of the <a href="https://github.com/BTLtech1/btl-macropad" target="_blank" rel="noopener">BTL Macropad project on GitHub</a>, and improvements are gladly taken.</div></div>

<div class="card"><h2>Play on your lights</h2>
<div class="sub">No pad needed: this sends the light show straight to your WLED lights over Wi-Fi.</div>
<label class="chk"><input type="checkbox" id="lon"> <b>Play on the lights ticked below</b></label>
<div id="lstat" class="sub" style="margin-top:6px"></div>
<div id="lights" style="margin-top:8px"></div>
<div class="row" style="margin-top:10px;justify-content:flex-start"><button id="find">Find my lights</button><span class="sub" id="findmsg"></span></div>
<div class="row" style="margin-top:8px;justify-content:flex-start"><input id="addr" placeholder="or type a light's address, like 192.168.1.50" style="flex:1;min-width:200px;font:inherit;padding:8px;border-radius:8px;border:1px solid var(--line);background:var(--card);color:var(--ink)"><button id="add">Add</button></div>
<label for="lmode" style="margin-top:12px">What to play</label><select id="lmode" style="width:100%;font:inherit;padding:8px;border-radius:8px;border:1px solid var(--line);background:var(--card);color:var(--ink)"></select>
<div id="ldials"></div>
<div id="fbox" class="row" style="display:none;margin-top:12px;padding:10px;border:1px solid var(--acc);border-radius:8px"><b id="fled"></b><span><button data-f="from">Toy starts here</button> <button data-f="to">Toy ends here</button> <button data-f="wall">Corner here</button></span></div>
<details id="parts" style="margin-top:12px"><summary style="cursor:pointer;font-weight:600">Where the toy plays on each light, and its corners</summary>
<div class="sub" style="margin-top:6px">For each light: which LEDs the toy uses (the rest stay dark while it plays), and the LED numbers where the strip goes round a corner. <b>Music bars</b> treat the corners as walls. To find the numbers, pick <b>LED finder</b> above: it lights one LED you move with the mouse wheel, shows its number, and the buttons fill it in here. WLED counts LEDs from 0.</div>
<div id="partrows"></div>
<label for="brep" style="margin-top:10px">Music bars with corners</label><select id="brep" style="width:100%;font:inherit;padding:8px;border-radius:8px;border:1px solid var(--line);background:var(--card);color:var(--ink)"><option value="0">Share the bars out across the walls (no bar goes round a corner)</option><option value="1">Every wall shows all the bars</option></select>
</details>
<div id="mbox" tabindex="0" style="margin-top:12px;border:2px dashed var(--line);border-radius:10px;padding:14px;text-align:center;cursor:pointer;outline:none">
<b id="mtitle">Play with your mouse: click here</b><b id="mfind" style="display:none;font-size:20px;color:var(--acc)"></b><div class="sub" id="mhint">Then the mouse wheel is the toy's dial, and Shift + wheel (or the A and D keys) is the second dial. Esc lets go.</div></div>
<label class="chk"><input type="checkbox" id="lflip"> Flip the toy end for end (whatever is picked above runs the other way along the strip)</label>
<div class="row" style="margin-top:12px;justify-content:flex-start"><span>The lights' own effects (when this isn't playing):</span><button id="revon">Run them the other way</button><button id="revoff">Back to normal</button></div>
<div class="sub">This flips the direction of the normal WLED effects on the ticked lights. A WLED preset that has its own direction saved will set it back when you pick it.</div>
<div class="sub" style="margin-top:8px">With Music, the lights are only taken over while something is playing; a few seconds after it stops they go back to what they were doing. The other choices play by themselves until you untick the box. A BTL Macropad running its own toy on the same light steps aside while this is playing (pad firmware 1.22.2 on).</div></div>

<div class="card"><h2>Pad simulator</h2>
<div class="sub">An on-screen BTL Macropad for your lights, with the same key actions as the real one. Click a key (hold it for its hold action); turn a dial by dragging round its edge or scrolling over it, and click it to push it in. It's also a way to try a layout before you build a real pad: arrange it, use it for a while, then save the drawing for the case.</div>
<div class="row" style="justify-content:flex-start;margin-top:10px"><span>Acts on</span><select id="paim"></select><button id="pmode"></button><button id="plock" title="Turns the mouse wheel into the pad's dials wherever the pointer is: the wheel turns the first dial, Shift + wheel the second. Esc (or this button) lets go.">Lock the mouse wheel to the pad</button></div>
<div class="sub" id="pmodehint" style="margin-top:6px"></div>
<div id="padbox"></div>
<div id="phint" style="text-align:center;min-height:2.6em;font-size:15px;color:var(--mute);line-height:1.35"></div>
<div class="sub" id="pmsg"></div>
<input type="checkbox" id="pedit" hidden>
<div class="row" style="justify-content:flex-start;margin-top:12px"><button id="parr" title="Design your own pad: add keys and dials, drag them where you want them, and click one to choose what it does (and what it does when held). The drawing for a 3D-printed case comes from this layout.">✎ Arrange and set up</button><span class="sub" id="parrsub">Add keys and dials, move them around, and choose what each one does.</span></div>
<div id="pbanner" style="display:none;margin-top:10px;padding:10px 12px;border:1px solid var(--acc);border-radius:10px"><b>Setting up.</b> Drag a key or dial to move it (hold Alt for fine steps) · click one to choose what it does · the keys don't fire while you're here. <button id="pdone" style="margin-left:8px">Done</button></div>
<div id="ptools" style="display:none">
<div class="row" style="justify-content:flex-start;margin-top:10px"><button id="paddkey">Add a key</button><button id="padddial">Add a dial</button><button id="psvg">Save drawing (SVG)</button><button id="pdxf">Save drawing (DXF)</button></div>
<div class="sub" id="ppins" style="margin-top:8px"></div>
<div id="ped" style="margin-top:8px;border-top:1px solid var(--line);padding-top:8px"></div>
<div class="sub" style="margin-top:8px">The drawing is at real size in millimetres: a 14 mm square hole for each key switch (keys sit 19.05 mm apart by default) and a 7 mm hole for each dial, with the knob's outline dashed. Import it into your CAD program as a sketch and build the case around it.</div>
</div></div>

<div class="card"><h2>Settings</h2>
<label for="sens">How much it picks up</label><input type="range" id="sens" min="0.3" max="3" step="0.05">
<div class="ends"><span>Only the obvious hits</span><span>Every little sound</span></div>
<label for="delay">Delay the lights: <span id="delayv"></span></label><input type="range" id="delay" min="0" max="600" step="10">
<div class="sub">For a Bluetooth speaker. It plays a moment late, so the lights run ahead of the sound; slide this up until they land together. Leave at 0 for wired speakers and headphones.</div>
<div class="row" style="margin-top:14px;justify-content:flex-start"><button id="chk">Check for updates now</button><span class="sub" id="chkmsg"></span></div>
<label class="chk"><input type="checkbox" id="autoupd"> Install new versions by itself (it checks a few times a day and restarts in a few seconds)</label>
<label class="chk"><input type="checkbox" id="auto"> Start with Windows (stays in the background; open BTL Music again to see this page)</label></div>

<div class="card"><div class="row"><div class="sub" id="foot"></div><button id="quit">Quit BTL Music</button></div>
<div class="sub" style="margin-top:8px">Have a BTL Macropad? Start its light toy and pick the <b>Music</b> mode. The pad's own page says whether it can hear this app.</div></div>
</main><script>
const $=s=>document.querySelector(s),KINDS=["beat","kick","clap","hat","note","change"];
let last=null,touched=0,gone=0;
async function post(path,body){try{return await (await fetch(path,{method:"POST",headers:{"Content-Type":"application/json"},body:JSON.stringify(body||{})})).json()}catch(e){return null}}
function flash(k){const e=$("#l_"+k);e.classList.add("on");clearTimeout(e._t);e._t=setTimeout(()=>e.classList.remove("on"),k=="change"?600:120)}
function show(s){
  const ok=s.status=="listening";
  $("#status").textContent=!ok?s.status:s.silent?"Listening, but nothing is playing":"Listening";
  $("#status").className=ok?"ok":"bad";
  $("#device").textContent=s.device?"Sound from: "+s.device:"";
  $("#err").textContent=s.error||"";
  if(last)for(const k of KINDS)if(s.counts[k]!=last.counts[k])flash(k);
  $("#bpm").textContent=s.bpm?"Beat · "+Math.round(s.bpm)+" BPM":"Beat (none yet)";
  for(const k of["volume","bass","mid","high"])$("#b_"+k).style.width=Math.round(Math.min(1,s.levels[k])*100)+"%";
  if(Date.now()-touched>1500){$("#sens").value=s.settings.sensitivity;$("#delay").value=s.settings.delay_ms;$("#auto").checked=s.autostart}
  $("#delayv").textContent=(+$("#delay").value)+" ms";
  showLights(s);padShow(s);
  $("#ver").textContent="version "+s.version+(s.update?"":s.latest?(s.just_updated?" · just updated":" · up to date"):s.checked?" · couldn't check for updates":"");
  $("#updcard").style.display=s.update?"":"none";if(s.update){$("#updtxt").textContent="Version "+s.latest+" is out (you have "+s.version+").";$("#updlink").href=s.download;
    $("#updsub").textContent=s.updating||s.update_error||(s.can_update?"Update now swaps it in and restarts by itself; it takes a few seconds and your settings are kept.":"Download it, quit this one (button at the bottom), then open the new file. Your settings are kept.");
    $("#updsub").style.color=s.update_error&&!s.updating?"var(--bad)":"";$("#updnow").style.display=s.can_update&&!s.updating?"":"none";$("#updlink").style.display=!s.can_update||s.update_error?"":"none"}
  if(Date.now()-touched>1500)$("#autoupd").checked=s.settings.auto_update;
  $("#foot").textContent="Version "+s.version+" · "+s.sent+" messages sent · sending on "+(s.networks.length?s.networks.join(", "):"no network");
  last=s}
let curMode=19,playing=false,mOn=false,mAcc=[0,0],mPx=[0,0],mBusy=false;
function mSet(on){mOn=on;const b=$("#mbox");b.style.borderStyle=on?"solid":"dashed";b.style.borderColor=on?"var(--acc)":"var(--line)";
  $("#mtitle").textContent=on?(playing?"Your mouse wheel is the toy's dial":"Tick \"Play on the lights\" first, then scroll"):"Play with your mouse: click here";if(on)b.focus()}
function mAdd(d,px){const per=curMode==22?100:50;mPx[d]+=px;const n=Math.trunc(mPx[d]/per);if(n){mPx[d]-=n*per;mAcc[d]+=n}}      // one mouse notch = 2 clicks (LED finder: 1, so a notch is one LED)
async function mPump(){if(mBusy)return;for(const d of[0,1]){if(!mAcc[d])continue;const n=mAcc[d];mAcc[d]=0;dTouched=0;mBusy=true;await post("/turn",{d,n});mBusy=false}}
setInterval(mPump,33);
$("#mbox").addEventListener("click",()=>mSet(true));
document.addEventListener("click",e=>{if(mOn&&!$("#mbox").contains(e.target))mSet(false)});
document.addEventListener("keydown",e=>{if(!mOn)return;if(e.key=="Escape"){mSet(false);return}
  const k={ArrowUp:1,ArrowRight:1,ArrowDown:-1,ArrowLeft:-1}[e.key];if(k){e.preventDefault();mAcc[e.shiftKey?1:0]+=k}
  const k2={d:1,w:1,a:-1,s:-1}[(e.key||"").toLowerCase()];if(k2&&!e.ctrlKey&&!e.metaKey&&!e.altKey){e.preventDefault();mAcc[1]+=k2}});
window.addEventListener("wheel",e=>{if(!mOn)return;e.preventDefault();let dy=e.deltaY||e.deltaX;if(e.deltaMode==1)dy*=33;else if(e.deltaMode==2)dy*=400;mAdd(e.shiftKey?1:0,-dy)},{passive:false});
$("#revon").addEventListener("click",()=>post("/reverse",{on:true}));$("#revoff").addEventListener("click",()=>post("/reverse",{on:false}));
// ---------- the on-screen pad ----------
const PX=3.2,ACTL={none:"Nothing",preset:"WLED preset",save:"Save current look to preset",cycle:"Cycle through presets",all:"All WLED lights on/off",allon:"All WLED lights on",alloff:"All WLED lights off",light:"One light on/off",
  toggle:"On/off (the lights it acts on)",on:"On (the lights it acts on)",off:"Off (the lights it acts on)",bri:"Set brightness",color:"Set color",fx:"Set effect",fxnext:"Next effect",fxprev:"Previous effect",pal:"Set palette",palnext:"Next palette",
  toy:"Start light toy",toynext:"Next toy mode",toystop:"Stop light toy",sleep:"Sleep timer: lights off after a set time",pause:"Pause / resume motion",aim:"Which light: step to the next",aimlight:"Which light: pick one",
  mirror:"Other lights copy the first one (on/off)",url:"Call a web address (Shelly, etc.)",json:"Custom WLED command"},
  ROLEL={bri:"Brightness",speed:"Effect speed",fx:"Effect",pal:"Palette",toy:"Toy dial",toy2:"Toy's 2nd dial",ix:"Effect setting: intensity",c1:"Effect setting: custom 1",c2:"Effect setting: custom 2",c3:"Effect setting: custom 3"};
const ROLEH={bri:"How bright the lights are. It stops at its dimmest rather than switching them off.",speed:"How fast the current WLED effect moves.",fx:"Steps through WLED's effects (the animation: Rainbow, Fire, Twinkle and so on), one per click.",
  pal:"Steps through WLED's palettes, one per click. A palette is the set of colours an effect paints with (Ocean, Sunset, Party...), so the same effect can look warm, cool or rainbow.",
  toy:"Plays the light show picked under Play on your lights, like the pad's toy dial: in Ball it flicks the ball, in Beams it sets the speed, and so on.",toy2:"The toy's second dial: what it does depends on the mode (a second player, how many beams, how many drops...).",
  ix:"The WLED effect's 2nd slider (Intensity, or the effect's own name for it). Stops at the ends.",
  c1:"The WLED effect's 3rd slider. On PS Hourglass it picks the colour mode (two clicks per mode). Goes round from the end to the start.",
  c2:"The WLED effect's 4th slider. Goes round from the end to the start.",c3:"The WLED effect's 5th slider (0 to 31). Goes round from the end to the start."},
  ACTH={none:"Does nothing.",preset:"Loads one of the presets saved on your WLED lights: a look you saved there, or a playlist.",toggle:"Switches the lights on if they're off, off if they're on.",on:"Switches the lights on.",off:"Switches the lights off.",bri:"Sets the brightness to the level below.",
  fx:"Switches to one WLED effect (the animation).",fxnext:"Steps to WLED's next effect.",fxprev:"Steps back to the previous effect.",pal:"Switches to one WLED palette: the set of colours an effect paints with.",palnext:"Steps to the next palette (the set of colours an effect paints with).",
  color:"Shows one solid colour.",toy:"Starts one of this app's light shows (Music, Beams, a game...) on the ticked lights.",toystop:"Stops this app's light show; the lights go back to what they were doing.",save:"Saves what the lights are showing right now into a WLED preset slot (it replaces what was there).",
  cycle:"Each press loads the next preset in your list, round and round.",all:"Every light in your list (ticked or not): if any is on, all go off; otherwise all come on.",allon:"Every light in your list comes on.",alloff:"Every light in your list goes off.",
  light:"Switches one light on or off.",toynext:"Starts this app's light show, or steps it to the next mode.",sleep:"The lights fade out over the minutes you set, then switch off (WLED's nightlight). Press again to cancel.",
  pause:"Freezes the effects where they are; press again to carry on.",url:"Calls a web address, to control something else on your network (a Shelly switch, say).",aim:"Steps which light the pad acts on: all, then each light in turn. The light it picks winks.",
  aimlight:"Makes the pad act on one light from now on (or all of them). It winks.",mirror:"The other ticked lights copy the first one's look and keep following it.",json:"Sends your own WLED command, for anything not listed here."};
let pWheel=null,PI=null,pSel=null,pEdit=false,pTouched=0,pNames={fx:[],pal:[],presets:{}},pKey="",pDrag=null,pOrg={x:0,y:0},pSaveT=0,pAimKey="",pAcc={},pBusy=false;
const mk=(t,a,...kids)=>{const e=document.createElement(t);for(const[k,v]of Object.entries(a||{})){if(k=="style")e.style.cssText=v;else if(k.startsWith("on"))e.addEventListener(k.slice(2),v);else if(k=="text")e.textContent=v;else e[k]=v}e.append(...kids);return e};
function toyName(n){for(const[,l]of(last&&last.show?last.show.modes:[]))for(const[k,v]of l)if(k==n)return v.replace(/ \(.*/,"");return"Toy "+n}
function lightName(i){const l=last&&last.settings.lights[i];return l?l.name:"Light "+(i+1)}
function actText(a){switch(a.t){case"preset":return pNames.presets[a.n]||"Preset "+a.n;case"bri":return a.n+"%";case"fx":return pNames.fx[a.n]||"Effect "+a.n;case"pal":return pNames.pal[a.n]||"Palette "+a.n;
  case"color":return"";case"toy":return toyName(a.n);case"aimlight":return a.n>0?lightName(a.n-1):"All lights";case"json":return"Custom";default:return ACTL[a.t]||""}}
function padBounds(){let x0=1e9,y0=1e9,x1=-1e9,y1=-1e9;const m=PI.mm;for(const k of PAD.keys){x0=Math.min(x0,k.x-m.key/2);y0=Math.min(y0,k.y-m.key/2);x1=Math.max(x1,k.x+m.key/2);y1=Math.max(y1,k.y+m.key/2)}
  for(const d of PAD.dials){x0=Math.min(x0,d.x-m.dial/2);y0=Math.min(y0,d.y-m.dial/2);x1=Math.max(x1,d.x+m.dial/2);y1=Math.max(y1,d.y+m.dial/2)}
  if(x0>x1)x0=y0=0,x1=y1=40;return{x0,y0,x1,y1}}
function padDraw(){if(!PAD||!PI)return;const box=$("#padbox"),b=padBounds(),m=PI.mm,pad=pEdit?12:4;pOrg={x:b.x0-pad,y:b.y0-pad};box.textContent="";
  box.style.width=Math.max(200,(b.x1-b.x0+2*pad)*PX)+"px";box.style.height=(b.y1-b.y0+2*pad)*PX+"px";
  const place=(e,it,size)=>{e.style.left=(it.x-size/2-pOrg.x)*PX+"px";e.style.top=(it.y-size/2-pOrg.y)*PX+"px";e.style.width=e.style.height=size*PX+"px"};
  for(const k of PAD.keys){const e=mk("div",{className:"pk"+(pEdit&&pSel&&pSel.id==k.id?" sel":"")});place(e,k,m.key);e.dataset.id=k.id;hint(e,()=>(k.label||actText(k.act)||ACTL[k.act.t])+": click"+(k.hold&&k.hold.t!="none"?" · hold for "+(actText(k.hold)||ACTL[k.hold.t]):"")+(k.num!==""?" · number-pad "+k.num:""));
    if(k.act.t=="color")e.style.background=k.act.c;
    e.append(mk("span",{text:k.label||actText(k.act)}));if(k.num!=="")e.append(mk("i",{text:k.num,title:"Number-pad key "+k.num}));
    padItem(e,k,"key");box.append(e)}
  for(const d of PAD.dials){const e=mk("div",{className:"pd"+(pEdit&&pSel&&pSel.id==d.id?" sel":"")});place(e,d,m.dial);e.dataset.id=d.id;hint(e,()=>{const o=PAD.dials.length>1?PAD.dials.find(x=>x.id==otherDial(d.id)):null;return ROLEL[d.role]+": keep the pointer on the knob and scroll to turn it"+(o?" (hold Shift to turn "+ROLEL[o.role]+")":"")+" · or drag round its edge · click to push it in · the little mouse (or the lock button) keeps the wheel on it, so the pointer can wander"});e.append(mk("span",{text:ROLEL[d.role]}));
    e.append(mk("div",{className:"notch",style:"transform:rotate("+(pRot[d.id]||0)+"deg)"}));
    if(!pEdit){const lk=mk("i",{className:"lock"+(pWheel==d.id?" on":""),title:pWheel==d.id?"The mouse wheel turns this dial wherever the pointer is. Click again (or Esc) to let go.":"Lock the mouse wheel to this dial: then scrolling anywhere turns it",
      innerHTML:'<svg viewBox="0 0 10 14" width="9" height="12"><rect x="1" y="1" width="8" height="12" rx="4" fill="none" stroke="currentColor" stroke-width="1.3"/><line x1="5" y1="3" x2="5" y2="6" stroke="currentColor" stroke-width="1.3"/></svg>'});
      lk.addEventListener("pointerdown",ev=>ev.stopPropagation());lk.addEventListener("click",ev=>{ev.stopPropagation();setLock(pWheel==d.id?null:d.id)});e.append(lk);if(pWheel==d.id)e.classList.add("locked")}
    if(!pEdit)e.append(mk("b",{text:"−",title:"Turn down",onclick:ev=>{ev.stopPropagation();padTurn(d.id,-1);spin(d.id,-1)}}),mk("b",{text:"+",title:"Turn up",style:"right:6px;left:auto",onclick:ev=>{ev.stopPropagation();padTurn(d.id,1);spin(d.id,1)}}));
    e.addEventListener("wheel",ev=>{if(pEdit)return;ev.preventDefault();ev.stopPropagation();wheelTurn(ev,d.id)},{passive:false});
    padItem(e,d,"dial");box.append(e)}
  padTools()}
function padItem(e,it,kind){e.addEventListener("pointerdown",ev=>{if(!pEdit||ev.button)return;ev.preventDefault();e.setPointerCapture(ev.pointerId);pDrag={it,e,kind,sx:ev.clientX,sy:ev.clientY,ox:it.x,oy:it.y,moved:false}});
  e.addEventListener("pointermove",ev=>{if(!pDrag||pDrag.e!=e)return;const dx=(ev.clientX-pDrag.sx)/PX,dy=(ev.clientY-pDrag.sy)/PX;if(Math.abs(dx)+Math.abs(dy)>1)pDrag.moved=true;if(!pDrag.moved)return;
    const g=ev.altKey?0.5:PI.mm.pitch/4,size=kind=="key"?PI.mm.key:PI.mm.dial;it.x=pDrag.ox+Math.round(dx/g)*g;it.y=pDrag.oy+Math.round(dy/g)*g;e.style.left=(it.x-size/2-pOrg.x)*PX+"px";e.style.top=(it.y-size/2-pOrg.y)*PX+"px"});
  e.addEventListener("pointerup",()=>{if(!pDrag||pDrag.e!=e)return;const moved=pDrag.moved;pDrag=null;pSel={kind,id:it.id};if(moved){it.x=+it.x.toFixed(2);it.y=+it.y.toFixed(2);padSave()}padDraw()});
  if(kind=="key"){let t=null,held=false;
    e.addEventListener("pointerdown",ev=>{if(pEdit||ev.button)return;held=false;e.classList.add("hit");const h=it.hold&&it.hold.t!="none";
      t=setTimeout(()=>{t=null;if(h){held=true;e.classList.add("held");post("/pad/press",{id:it.id,hold:true})}},500)});
    const up=send=>{if(pEdit)return;e.classList.remove("hit","held");if(t){clearTimeout(t);t=null;if(send)post("/pad/press",{id:it.id})}};
    e.addEventListener("pointerup",()=>up(!held));e.addEventListener("pointerleave",()=>{if(t){clearTimeout(t);t=null}e.classList.remove("hit","held")})}
  if(kind=="dial"){let g=null;const STEP=Math.PI/10;                      // a click per 18 degrees, like a real dial's detents
    const ang=ev=>{const r=e.getBoundingClientRect();return Math.atan2(ev.clientY-(r.top+r.height/2),ev.clientX-(r.left+r.width/2))};
    e.addEventListener("pointerdown",ev=>{if(pEdit||ev.button||ev.target.tagName=="B")return;ev.preventDefault();e.setPointerCapture(ev.pointerId);g={a:ang(ev),acc:0,total:0,t:performance.now()}});
    e.addEventListener("pointermove",ev=>{if(!g)return;const a=ang(ev);let d=a-g.a;if(d>Math.PI)d-=2*Math.PI;if(d<-Math.PI)d+=2*Math.PI;g.a=a;g.acc+=d;g.total+=Math.abs(d);
      while(Math.abs(g.acc)>=STEP){const s=Math.sign(g.acc);g.acc-=s*STEP;padTurn(it.id,s);spin(it.id,s)}});
    e.addEventListener("pointerup",()=>{if(!g)return;const click=g.total<0.15&&performance.now()-g.t<700;g=null;
      if(click){e.classList.add("hit");setTimeout(()=>e.classList.remove("hit"),160);post("/pad/push",{id:it.id})}})}}
// The wheel locked to a dial (its little mouse button): scrolling anywhere on the page turns it, until it's let go
// One wheel notch = one click of the dial; with Shift held, the pad's other dial turns instead (its second controller)
function otherDial(id){const ds=PAD.dials;if(ds.length<2)return id;const i=ds.findIndex(d=>d.id==id);return ds[(i+1)%ds.length].id}
function wheelTurn(ev,id){let dy=ev.deltaY||ev.deltaX;if(ev.deltaMode==1)dy*=33;if(!dy)return;const n=-Math.sign(dy)*Math.max(1,Math.round(Math.abs(dy)/100));
  const t=ev.shiftKey?otherDial(id):id;padTurn(t,n);spin(t,Math.sign(n))}
window.addEventListener("wheel",ev=>{if(pWheel==null||pEdit||mOn)return;if(!PAD.dials.some(d=>d.id==pWheel)){setLock(null);return}ev.preventDefault();wheelTurn(ev,pWheel)},{passive:false});
// The lock button: the wheel turns the pad's dials wherever the pointer is (first dial; Shift = the second), till Esc or a second click
function setLock(id){pWheel=id;const b=$("#plock");if(b){const on=id!=null;b.textContent=on?"Mouse wheel: locked to the pad (Esc lets go)":"Lock the mouse wheel to the pad";b.style.borderColor=on?"var(--acc)":"";b.style.color=on?"var(--acc)":""}padDraw()}
document.addEventListener("keydown",ev=>{if(ev.key=="Escape"&&pWheel!=null)setLock(null)});
// A quiet line under the pad says how to use whatever the mouse is over (and the same as a tooltip)
function hint(e,text){e.addEventListener("pointerenter",()=>{if(pEdit)return;const t=text();$("#phint").textContent=t;e.title=t});e.addEventListener("pointerleave",()=>{$("#phint").textContent=""})}
// the notch on each dial turns as you turn it
const pRot={};function spin(id,s){pRot[id]=(pRot[id]||0)+s*18;const n=document.querySelector('.pd[data-id="'+id+'"] .notch');if(n)n.style.transform="rotate("+pRot[id]+"deg)"}
function padTurn(id,n){pAcc[id]=(pAcc[id]||0)+n}
setInterval(async()=>{if(pBusy)return;for(const id of Object.keys(pAcc)){const n=pAcc[id];delete pAcc[id];if(!n)continue;pBusy=true;await post("/pad/turn",{id:+id,n});pBusy=false}},40);
function padSave(){pTouched=Date.now();clearTimeout(pSaveT);pSaveT=setTimeout(()=>{pKey=JSON.stringify(PAD);post("/pad/save",{pad:PAD})},250)}
function padSel(){if(!pSel)return null;return(pSel.kind=="key"?PAD.keys:PAD.dials).find(x=>x.id==pSel.id)||null}
function selOf(list,val,set){const s=mk("select",{onchange:()=>set(s.value)});for(const[v,t]of list){const o=new Option(t,v);if(String(v)==String(val))o.selected=true;s.append(o)}return s}
function padTools(){const t=$("#ptools");t.style.display=pEdit?"":"none";if(!pEdit)return;
  const n=PI.max_keys,pins=PAD.keys.length+3*PAD.dials.length,pl=$("#ppins");
  pl.textContent="As a real pad this needs "+pins+" of an ESP32 DevKit's "+PI.pins_max+" usable pins (1 per key, 3 per dial)."+(pins>PI.pins_max?" That's "+(pins-PI.pins_max)+" too many for one board.":"")+(PAD.dials.length>PI.real_dials?" The pad's firmware reads "+PI.real_dials+" dials.":"");
  pl.style.color=pins>PI.pins_max||PAD.dials.length>PI.real_dials?"var(--bad)":"";
  const ed=$("#ped"),it=padSel();ed.textContent="";if(!it){ed.append(mk("div",{className:"sub",text:"Drag keys and dials to move them (hold Alt for fine steps). Click one to set what it does."}));return}
  const row=(label,ctl)=>mk("div",{className:"prow"},mk("span",{text:label}),ctl),ch=()=>{padSave();padDraw()};
  if(pSel.kind=="dial"){const sl=selOf(PI.roles.map(r=>[r,ROLEL[r]]),it.role,v=>{it.role=v;ch()});[...sl.options].forEach(o=>o.title=ROLEH[o.value]||"");ed.append(row("This dial turns",sl),mk("div",{className:"sub",style:"margin-top:4px",text:ROLEH[it.role]||""}))}
  else{ed.append(...actEd("When pressed",it.act,v=>{it.act=v;ch()},ch,row));
    ed.append(...actEd("When held",it.hold||{t:"none"},v=>{it.hold=v;ch()},ch,row));
    ed.append(row("Name on the key",mk("input",{type:"text",maxLength:14,value:it.label,placeholder:"(what it does)",onchange:e=>{it.label=e.target.value;ch()}})));
    ed.append(row("Number-pad key",selOf(PI.nums.map(x=>[x,x===""?"None":x]),it.num,v=>{if(v!=="")for(const k of PAD.keys)if(k.num===v)k.num="";it.num=v;ch()})))}
  ed.append(mk("button",{text:"Remove this "+pSel.kind,onclick:()=>{if(pSel.kind=="key")PAD.keys=PAD.keys.filter(k=>k.id!=it.id);else PAD.dials=PAD.dials.filter(d=>d.id!=it.id);pSel=null;ch()}}))}
// Presets: every ticked light has its own numbered list, and a key sends the number to every light it acts on.
// So the picker shows each number with what it is on each light, and flags the ones that differ or switch a light off.
const PL=()=>(pNames.lights||[]).filter(l=>l.ok);
function presetIds(){const s=new Set(Object.keys(pNames.presets));for(const l of PL())for(const k of Object.keys(l.presets))s.add(k);return[...s].map(Number).sort((a,b)=>a-b)}
function pDesc(p){return!p?"nothing saved":p.name+(p.off?" (turns the light off)":"")+(p.playlist?" (a playlist)":"")}
function presetLabel(n){const L=PL();if(L.length<2){const p=L[0]?L[0].presets[n]:null;return n+": "+(p?pDesc(p):pNames.presets[n]||"nothing saved")}
  const ps=L.map(l=>l.presets[n]),same=ps.every(p=>p&&ps[0]&&p.name==ps[0].name&&p.off==ps[0].off);
  if(same)return n+": "+pDesc(ps[0]);return n+": "+L.map((l,i)=>l.name+": "+pDesc(ps[i])).join(" · ")}
function presetDetail(n){const L=PL();if(L.length<2)return null;const ps=L.map(l=>l.presets[n]);if(ps.every(p=>p&&ps[0]&&p.name==ps[0].name&&p.off==ps[0].off&&!p.off))return null;
  const bits=[mk("b",{text:"Preset "+n+" isn't the same on every light: "})];
  L.forEach((l,i)=>bits.push((i?"; ":"")+l.name+": "+pDesc(ps[i])));
  bits.push(". Each WLED light keeps its own presets. To make this key do the same everywhere, save the look you want under number "+n+" on each light, or set \"Acts on\" to one light.");return bits}
// The settings for one action (pressed or held): what it does, and its details
function actEd(label,a,setA,ch,row){const out=[];
  const ks=selOf(PI.acts.map(x=>[x,ACTL[x]]),a.t,v=>{const n={t:v};if(v=="preset"||v=="save")n.n=1;if(v=="bri")n.n=50;if(v=="fx"||v=="pal"||v=="aimlight")n.n=0;if(v=="light")n.n=1;if(v=="sleep")n.n=30;if(v=="toy")n.n=19;if(v=="color")n.c="#ff8800";if(v=="json")n.b='{"on":true}';if(v=="cycle")n.l="1,2,3";if(v=="url"){n.u="";n.m="GET";n.b=""}setA(n)});
  [...ks.options].forEach(o=>o.title=ACTH[o.value]||"");out.push(row(label,ks),mk("div",{className:"sub",style:"margin-top:4px",text:ACTH[a.t]||""}));
  const numIn=(lo,hi)=>mk("input",{type:"number",min:lo,max:hi,value:a.n,style:"width:90px",onchange:e=>{a.n=Math.max(lo,Math.min(hi,+e.target.value||lo));ch()}});
  const txt=(k,ph,w)=>mk("input",{type:"text",value:a[k]||"",placeholder:ph,style:"flex:1;min-width:"+(w||180)+"px",onchange:e=>{a[k]=e.target.value;ch()}});
  if(a.t=="preset"||a.t=="save"){const ids=presetIds();out.push(row(a.t=="save"?"Into preset":"Preset",ids.length&&a.t=="preset"?selOf(ids.map(i=>[i,presetLabel(i)]),a.n,v=>{a.n=+v;ch()}):numIn(1,250)));
    const det=presetDetail(a.n);if(det)out.push(mk("div",{className:"sub",style:"margin-top:4px"},...det))}
  if(a.t=="cycle")out.push(row("Presets, in order",txt("l","e.g. 1, 4, 7",120)));
  if(a.t=="fx"||a.t=="pal"){const L=pNames[a.t];out.push(row(a.t=="fx"?"Effect":"Palette",L.length?selOf(L.map((x,i)=>[i,x]).filter(x=>x[1]!="RSVD"&&x[1]!="-").sort((p,q)=>p[1].localeCompare(q[1])),a.n,v=>{a.n=+v;ch()}):numIn(0,255)))}
  if(a.t=="bri")out.push(row("Brightness "+a.n+"%",mk("input",{type:"range",min:1,max:100,value:a.n,onchange:e=>{a.n=+e.target.value;ch()}})));
  if(a.t=="color")out.push(row("Colour",mk("input",{type:"color",value:a.c,onchange:e=>{a.c=e.target.value;ch()}})));
  if(a.t=="sleep")out.push(row("Minutes",numIn(1,255)));
  if(a.t=="toy"){const s=mk("select",{onchange:()=>{a.n=+s.value;ch()}});for(const[g,l]of last.show?last.show.modes:[]){const og=mk("optgroup",{label:g});for(const[k,v]of l){const o=new Option(v,k);if(k==a.n)o.selected=true;og.append(o)}s.append(og)}out.push(row("Mode",s))}
  if(a.t=="aimlight")out.push(row("Light",selOf([[0,"All ticked lights"],...last.settings.lights.map((l,i)=>[i+1,l.name])],a.n,v=>{a.n=+v;ch()})));
  if(a.t=="light")out.push(row("Light",selOf(last.settings.lights.map((l,i)=>[i+1,l.name]),a.n,v=>{a.n=+v;ch()})));
  if(a.t=="url"){out.push(row("Address",txt("u","http://192.168.1.50/relay/0?turn=toggle")),row("Send as",selOf([["GET","GET (just call it)"],["POST","POST (with a body)"]],a.m,v=>{a.m=v;ch()})));if(a.m=="POST")out.push(row("Body",txt("b","{}")))}
  if(a.t=="json")out.push(row("Command",mk("input",{type:"text",value:a.b,style:"flex:1;min-width:180px",onchange:e=>{try{if(typeof JSON.parse(e.target.value)!="object")throw 0;a.b=e.target.value;ch()}catch(x){e.target.style.borderColor="var(--bad)"}}})));
  return out}
function padAdd(kind){const b=padBounds(),m=PI.mm,all=[...PAD.keys,...PAD.dials],id=Math.max(kind=="key"?0:100,...all.map(x=>x.id))+1;
  if(kind=="key"){if(PAD.keys.length>=PI.max_keys)return;const ys=PAD.keys.map(k=>k.y),y=ys.length?Math.max(...ys):0,rowx=PAD.keys.filter(k=>k.y==y).map(k=>k.x);
    PAD.keys.push({id,x:rowx.length?+(Math.max(...rowx)+m.pitch).toFixed(2):0,y,label:"",act:{t:"none"},num:""})}
  else{if(PAD.dials.length>=PI.max_dials)return;PAD.dials.push({id,x:+(b.x1+m.dial/2+6).toFixed(2),y:+(b.y0+m.dial/2).toFixed(2),role:"bri"})}
  pSel={kind,id};padSave();padDraw()}
// The drawing for the case, at real size in millimetres: a 14 mm square hole per key switch, a 7 mm hole per dial.
function padShapes(){const m=PI.mm,b=padBounds(),sq=[],ci=[];for(const k of PAD.keys)sq.push({x:k.x-b.x0-m.cutout/2,y:k.y-b.y0-m.cutout/2,s:m.cutout});
  for(const d of PAD.dials)ci.push({x:d.x-b.x0,y:d.y-b.y0,r:m.hole/2,knob:m.dial/2});return{w:b.x1-b.x0,h:b.y1-b.y0,sq,ci}}
function padSvg(){const s=padShapes(),f=v=>+v.toFixed(3);let o='<svg xmlns="http://www.w3.org/2000/svg" width="'+f(s.w)+'mm" height="'+f(s.h)+'mm" viewBox="0 0 '+f(s.w)+' '+f(s.h)+'" fill="none" stroke="#000" stroke-width="0.1">\n';
  for(const q of s.sq)o+='<rect x="'+f(q.x)+'" y="'+f(q.y)+'" width="'+q.s+'" height="'+q.s+'"/>\n';
  for(const c of s.ci)o+='<circle cx="'+f(c.x)+'" cy="'+f(c.y)+'" r="'+c.r+'"/>\n<circle cx="'+f(c.x)+'" cy="'+f(c.y)+'" r="'+c.knob+'" stroke-dasharray="1 1"/>\n';
  return o+"</svg>\n"}
function padDxf(){const s=padShapes(),f=v=>(+v.toFixed(3)).toString(),Y=y=>s.h-y;let e="";
  const line=(x1,y1,x2,y2)=>{e+="0\nLINE\n8\nCUTOUTS\n10\n"+f(x1)+"\n20\n"+f(Y(y1))+"\n11\n"+f(x2)+"\n21\n"+f(Y(y2))+"\n"};
  for(const q of s.sq){line(q.x,q.y,q.x+q.s,q.y);line(q.x+q.s,q.y,q.x+q.s,q.y+q.s);line(q.x+q.s,q.y+q.s,q.x,q.y+q.s);line(q.x,q.y+q.s,q.x,q.y)}
  for(const c of s.ci){e+="0\nCIRCLE\n8\nCUTOUTS\n10\n"+f(c.x)+"\n20\n"+f(Y(c.y))+"\n40\n"+f(c.r)+"\n0\nCIRCLE\n8\nKNOBS\n10\n"+f(c.x)+"\n20\n"+f(Y(c.y))+"\n40\n"+f(c.knob)+"\n"}
  return"0\nSECTION\n2\nHEADER\n9\n$INSUNITS\n70\n4\n0\nENDSEC\n0\nSECTION\n2\nENTITIES\n"+e+"0\nENDSEC\n0\nEOF\n"}
function padDownload(name,text,type){const a=mk("a",{href:URL.createObjectURL(new Blob([text],{type})),download:name});document.body.append(a);a.click();a.remove()}
function padShow(s){const p=s.pad;if(!p)return;PI=p;
  const k=JSON.stringify(p.layout);if(k!=pKey&&Date.now()-pTouched>1500&&!pDrag){pKey=k;PAD=JSON.parse(k);padDraw()}
  const ak=JSON.stringify(s.settings.lights.map(l=>l.name)),sel=$("#paim");if(ak!=pAimKey){pAimKey=ak;sel.textContent="";sel.append(new Option("All ticked lights",-1));s.settings.lights.forEach((l,i)=>sel.append(new Option(l.name,i)))}
  if(document.activeElement!=sel)sel.value=String(p.aim);
  const np=p.numpad,mb=$("#pmode");mb.textContent=np.mode?"Number pad: ON (click to turn off)":"Number pad: off (click to turn on)";mb.disabled=!np.available;mb.style.borderColor=np.mode?"var(--ok)":"";mb.dataset.on=np.mode?"1":"";
  $("#pmodehint").textContent=!np.available?(np.error||"The number pad can only be used when the app runs on Windows."):np.error||(np.mode?"The number pad now runs the pad and won't type numbers anywhere until you turn this off. NumLock has to be on. + and − turn the first dial.":"Turn it on and the keyboard's number-pad keys press the pad's keys (the small number on each), from any program. Ctrl+Alt+numpad * switches it on and off.");
  $("#pmsg").textContent=p.error||(s.settings.lights.some(l=>l.use)?"":"No lights ticked yet: find and tick them under Play on your lights.")}
$("#paim").addEventListener("change",e=>post("/pad/aim",{i:+e.target.value}));
$("#pmode").addEventListener("click",e=>post("/pad/mode",{on:!e.target.dataset.on}));
function setEdit(on){const c=$("#pedit");c.checked=on;c.dispatchEvent(new Event("change"));$("#parr").style.display=$("#parrsub").style.display=on?"none":"";$("#pbanner").style.display=on?"":"none";if(on)setLock(null)}
$("#parr").addEventListener("click",()=>setEdit(true));$("#pdone").addEventListener("click",()=>setEdit(false));
$("#plock").addEventListener("click",()=>{if(pWheel!=null)setLock(null);else if(PAD&&PAD.dials.length)setLock(PAD.dials[0].id)});
$("#pedit").addEventListener("change",async e=>{pEdit=e.target.checked;pSel=null;padDraw();if(pEdit){try{pNames=await(await fetch("/pad/names")).json();padDraw()}catch(x){}}});
$("#paddkey").addEventListener("click",()=>padAdd("key"));$("#padddial").addEventListener("click",()=>padAdd("dial"));
$("#psvg").addEventListener("click",()=>padDownload("btl-pad-layout.svg",padSvg(),"image/svg+xml"));$("#pdxf").addEventListener("click",()=>padDownload("btl-pad-layout.dxf",padDxf(),"application/dxf"));
fetch("/pad/names").then(r=>r.json()).then(n=>{pNames=n;padDraw()}).catch(()=>{});
let dkey="",dTouched=0;
function showDials(w){const box=$("#ldials"),key=w.mode+":"+w.dials.length;
  if(key!=dkey){dkey=key;box.textContent="";
    for(const d of w.dials){const note=w.mode==20&&d.which==1?mk("div",{className:"sub",id:"barnote"}):null;const lab=document.createElement("label");lab.textContent=d.label;const num=document.createElement("span");num.id="dv"+d.which;lab.append(num);
      const r=document.createElement("input");r.type="range";r.min=d.min;r.max=d.max;r.step=1;r.value=d.value;r.id="dial"+d.which;
      r.addEventListener("input",()=>{dTouched=Date.now();if(d.base!=null)num.textContent=": "+(d.base+ +r.value);if(note)barNote(note,d.base+ +r.value);clearTimeout(r._t);r._t=setTimeout(()=>post("/dial",{mode:w.mode,which:d.which,value:+r.value}),80)});
      const ends=document.createElement("div");ends.className="ends";const a=document.createElement("span"),b=document.createElement("span");a.textContent=d.ends[0];b.textContent=d.ends[1];ends.append(a,b);
      box.append(lab,r,ends);if(note)box.append(note)}}
  if(Date.now()-dTouched>1500)for(const d of w.dials){const r=$("#dial"+d.which);if(r){r.value=d.value;$("#dv"+d.which).textContent=d.base!=null?": "+(d.base+d.value):"";const bn=$("#barnote");if(bn&&w.mode==20&&d.which==1)barNote(bn,d.base+d.value)}}}
// What each bar shows. The app hears six pitch ranges; with n bars, each bar sits at its place along those six,
// so 6 bars is one range each, fewer bars skip some, and more bars put blends of two neighbours in between.
const BANDS=[["deep bass",35,90],["bass",90,250],["low mids",250,700],["mids",700,2000],["upper mids",2000,6000],["treble",6000,16000]];
function hz(f){return f>=1000?(f/1000).toFixed(f<10000?1:0).replace(/\.0$/,"")+" kHz":Math.round(f)+" Hz"}
function barNote(e,n){const parts=[];for(let k=0;k<n;k++){const at=n>1?k*5/(n-1):0,i=Math.round(at);
    if(Math.abs(at-i)<0.05){const b=BANDS[i];parts.push(b[0]+" ("+hz(b[1])+"–"+hz(b[2])+")")}
    else{const lo=Math.floor(at),f=at-lo,A=BANDS[lo][0],B=BANDS[lo+1][0];parts.push(f<0.35?"mostly "+A+", some "+B:f>0.65?"mostly "+B+", some "+A:A+" + "+B)}}
  e.innerHTML="";e.append(mk("b",{text:"Left to right: "}),parts.join(" · ")+".",mk("br"),
    n==6?"One bar per pitch range the app hears.":n<6?"Fewer bars than ranges, so some ranges aren't shown.":"The app hears six ranges, so above 6 the extra bars are blends of their two neighbours: smoother to look at, but no new detail.")}
let pkey="",fAt=null;
function setParts(f){if(!last)return;touched=Date.now();pkey="";post("/set",{lights:last.settings.lights.map(f)})}
function showParts(w,S){const fb=$("#fbox"),on=w.on&&w.mode==22,lit=w.lights.filter(l=>l.use&&l.finder>=0);fb.style.display=on&&lit.length?"":"none";
  if(on&&lit.length){fAt=lit[0];$("#fled").textContent=lit.map(l=>"LED "+l.finder+" on "+l.name).join(" · ")}else fAt=null;
  {const mf=$("#mfind");mf.style.display=fAt?"block":"none";if(fAt)mf.textContent=lit.map(l=>"LED "+l.finder).join(" · ")}
  if(document.activeElement&&document.activeElement.closest("#partrows"))return;
  if(Date.now()-touched>1500)$("#brep").value=S.settings.bar_repeat?"1":"0";
  const ls=S.settings.lights,key=JSON.stringify([ls,w.lights.map(l=>l.leds)]);if(key==pkey)return;pkey=key;const box=$("#partrows");box.textContent="";
  ls.forEach(l=>{const n=(w.lights.find(x=>x.addr==l.addr)||{}).leds||0;
    const num=(v,ph,k)=>mk("input",{type:"number",min:0,value:v==null||v<0?"":v,placeholder:ph,style:"width:84px;font:inherit;padding:6px;border-radius:8px;border:1px solid var(--line);background:var(--card);color:var(--ink)",onchange:e=>setParts(x=>x.addr==l.addr?{...x,[k]:e.target.value===""?(k=="to"?-1:0):+e.target.value}:x)});
    box.append(mk("div",{style:"margin-top:10px;font-weight:600",text:l.name+(n?" ("+n+" LEDs)":"")}),mk("div",{className:"prow"},mk("span",{text:"Toy from LED",style:"min-width:0;font-weight:400"}),num(l.from||0,"0","from"),mk("span",{text:"to",style:"min-width:0;font-weight:400"}),num(l.to,n?String(n-1):"the end","to"),
      mk("span",{text:"corners at",style:"min-width:0;font-weight:400"}),mk("input",{type:"text",value:l.walls||"",placeholder:"e.g. 120, 240",style:"width:150px;font:inherit;padding:6px;border-radius:8px;border:1px solid var(--line);background:var(--card);color:var(--ink)",onchange:e=>setParts(x=>x.addr==l.addr?{...x,walls:e.target.value}:x)})))})}
$("#brep").addEventListener("change",e=>{touched=Date.now();post("/set",{bar_repeat:e.target.value=="1"})});
document.querySelectorAll("#fbox button").forEach(b=>b.addEventListener("click",()=>{if(!fAt)return;const what=b.dataset.f,n=fAt.finder;$("#parts").open=true;
  setParts(x=>{if(x.addr!=fAt.addr)return x;if(what=="from")return{...x,from:n};if(what=="to")return{...x,to:n};const w=String(x.walls||"").split(/[^0-9]+/).filter(v=>v!=="").map(Number);if(!w.includes(n))w.push(n);return{...x,walls:w.sort((a,c)=>a-c).join(", ")}})}));
let lkey="";
function showLights(s){const w=s.show,box=$("#lights");if(!w){box.textContent="";return}
  if(Date.now()-touched>1500)$("#lon").checked=w.on;
  const m=$("#lmode");if(!m.options.length){for(const[g,list]of w.modes){const og=document.createElement("optgroup");og.label=g;for(const[k,v]of list)og.append(new Option(v,k));m.append(og)}}
  curMode=w.mode;playing=w.playing;
  if(Date.now()-touched>1500){m.value=w.mode;$("#lflip").checked=w.flip}
  showDials(w);
  const use=w.lights.filter(l=>l.use);
  $("#lstat").textContent=!w.engine?w.engine_error:!w.on?(use.length?"Off. Tick the box above to start playing on your lights.":"Press Find my lights to get started."):!use.length?"No lights ticked yet. Press Find my lights.":use.some(l=>l.held)&&!w.playing?"Paused: "+(use.every(l=>l.held_by=="off")?(use.length>1?"these lights are":"this light is")+" switched off. It plays again when you switch "+(use.length>1?"them":"it")+" on.":"your BTL Macropad (or another app) is playing on "+(use.length>1?"these lights":"this light")+". It plays again when that stops."):w.playing?"Playing on "+use.filter(l=>l.state=="on"&&!l.held).length+" light"+(use.filter(l=>l.state=="on"&&!l.held).length==1?"":"s")+(use.some(l=>l.held)?"; the others are paused (switched off, or something else is playing on them).":"."):w.waiting?"Waiting for music. The lights are doing their own thing until then.":"Connecting…";
  $("#lstat").style.color=!w.engine?"var(--bad)":w.playing?"var(--ok)":"";
  showParts(w,s);const key=JSON.stringify(w.lights.map(l=>({...l,finder:0})));if(key==lkey)return;lkey=key;box.textContent="";
  for(const l of w.lights){const row=document.createElement("label");row.className="chk";row.style.marginTop="6px";
    const c=document.createElement("input");c.type="checkbox";c.checked=l.use;c.addEventListener("change",()=>setLights(x=>x.addr==l.addr?{...x,use:c.checked}:x));
    const t=document.createElement("span");t.textContent=l.name+(l.leds?" · "+l.leds+" LEDs":"")+" · "+l.addr+(l.state=="failed"?" · "+l.error:"")+(l.held?(l.held_by=="off"?" · paused: switched off (plays again when it's on)":" · paused: your BTL Macropad is playing here"):"");if(l.state=="failed")t.style.color="var(--bad)";
    const x=document.createElement("button");x.textContent="Remove";x.style.marginLeft="auto";x.style.padding="2px 8px";x.addEventListener("click",e=>{e.preventDefault();setLights(y=>y.addr==l.addr?null:y)});
    row.append(c,t,x);box.append(row)}}
function setLights(f){if(!last)return;touched=Date.now();lkey="";post("/set",{lights:last.settings.lights.map(f).filter(Boolean)})}
$("#lon").addEventListener("change",e=>{touched=Date.now();post("/set",{lights_on:e.target.checked})});
$("#lflip").addEventListener("change",e=>{touched=Date.now();post("/set",{lights_flip:e.target.checked})});
$("#lmode").addEventListener("change",e=>{touched=Date.now();post("/set",{light_mode:+e.target.value})});
let finding=false;
$("#find").addEventListener("click",async()=>{finding=true;$("#findmsg").textContent="Looking… (a few seconds)";await post("/find")});
$("#add").addEventListener("click",async()=>{const r=await post("/light",{addr:$("#addr").value});$("#findmsg").textContent=!r?"Couldn't add it.":r.error||"Added.";if(r&&r.ok)$("#addr").value=""});
function findDone(s){if(finding&&s.show&&!s.show.scanning&&s.show.found>=0){finding=false;$("#findmsg").textContent=s.show.found?"Found "+s.show.found+" light"+(s.show.found==1?"":"s")+"."+(s.show.on?"":" Tick the box at the top of this card to start."):"Didn't find any. Are they on, and on the same Wi-Fi as this computer? You can type an address instead."}}
async function tick(){try{const s=await (await fetch("/state")).json();gone=0;show(s);findDone(s);checkDone(s)}catch(e){if(++gone>3){$("#status").textContent="BTL Music isn't running. Start it again.";$("#status").className="bad"}}}
setInterval(tick,100);tick();
let pend=null;function send(){touched=Date.now();$("#delayv").textContent=(+$("#delay").value)+" ms";clearTimeout(pend);pend=setTimeout(()=>post("/set",{sensitivity:+$("#sens").value,delay_ms:+$("#delay").value}),150)}
$("#sens").addEventListener("input",send);$("#delay").addEventListener("input",send);
let checking=0;
$("#chk").addEventListener("click",async()=>{checking=Date.now();$("#chkmsg").textContent="Checking…";await post("/check")});
function checkDone(s){if(!checking||Date.now()-checking<700||!s.checked)return;
  if(s.updating){$("#chkmsg").textContent="Version "+s.latest+" found. "+s.updating;return}
  checking=0;$("#chkmsg").textContent=s.update?(s.update_error||"Version "+s.latest+" is out: see the top of this page."):s.latest?"You have the newest version ("+s.version+").":"Couldn't reach the update page. Is this computer online?"}
$("#updnow").addEventListener("click",()=>post("/update"));
$("#autoupd").addEventListener("change",e=>{touched=Date.now();post("/set",{auto_update:e.target.checked})});
$("#auto").addEventListener("change",e=>{touched=Date.now();post("/set",{autostart:e.target.checked})});
$("#clip").addEventListener("click",async()=>{const r=await post("/clip");$("#clipmsg").textContent=!r?"Couldn't save.":r.error?r.error:"Saved: "+r.path});
$("#quit").addEventListener("click",async()=>{await post("/quit");$("#status").textContent="BTL Music has quit. You can close this tab.";$("#status").className="bad"});
</script></body></html>"""
