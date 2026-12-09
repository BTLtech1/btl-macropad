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
<div class="row" style="margin-top:12px;justify-content:flex-start"><button id="clip">Save the last 20 seconds</button><span class="sub" id="clipmsg">For troubleshooting on your own: saves what it just heard as a sound file in your Downloads folder, so you can play it back and compare it with what the lamps did.</span></div></div>

<div class="card"><h2>Play on your lights</h2>
<div class="sub">No pad needed: this sends the light show straight to your WLED lights over Wi-Fi.</div>
<label class="chk"><input type="checkbox" id="lon"> <b>Play on the lights ticked below</b></label>
<div id="lstat" class="sub" style="margin-top:6px"></div>
<div id="lights" style="margin-top:8px"></div>
<div class="row" style="margin-top:10px;justify-content:flex-start"><button id="find">Find my lights</button><span class="sub" id="findmsg"></span></div>
<div class="row" style="margin-top:8px;justify-content:flex-start"><input id="addr" placeholder="or type a light's address, like 192.168.1.50" style="flex:1;min-width:200px;font:inherit;padding:8px;border-radius:8px;border:1px solid var(--line);background:var(--card);color:var(--ink)"><button id="add">Add</button></div>
<label for="lmode" style="margin-top:12px">What to play</label><select id="lmode" style="width:100%;font:inherit;padding:8px;border-radius:8px;border:1px solid var(--line);background:var(--card);color:var(--ink)"></select>
<div id="ldials"></div>
<div id="mbox" tabindex="0" style="margin-top:12px;border:2px dashed var(--line);border-radius:10px;padding:14px;text-align:center;cursor:pointer;outline:none">
<b id="mtitle">Play with your mouse: click here</b><div class="sub" id="mhint">Then the mouse wheel is the toy's dial, and Shift + wheel (or the A and D keys) is the second dial. Esc lets go.</div></div>
<label class="chk"><input type="checkbox" id="lflip"> Flip the toy end for end (whatever is picked above runs the other way along the strip)</label>
<div class="row" style="margin-top:12px;justify-content:flex-start"><span>The lights' own effects (when this isn't playing):</span><button id="revon">Run them the other way</button><button id="revoff">Back to normal</button></div>
<div class="sub">This flips the direction of the normal WLED effects on the ticked lights. A WLED preset that has its own direction saved will set it back when you pick it.</div>
<div class="sub" style="margin-top:8px">With Music, the lights are only taken over while something is playing; a few seconds after it stops they go back to what they were doing. The other choices play by themselves until you untick the box. A BTL Macropad running its own toy on the same light steps aside while this is playing (pad firmware 1.22.2 on).</div></div>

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
  showLights(s);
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
function mAdd(d,px){mPx[d]+=px;const n=Math.trunc(mPx[d]/50);if(n){mPx[d]-=n*50;mAcc[d]+=n}}      // one mouse notch = 2 clicks
async function mPump(){if(mBusy)return;for(const d of[0,1]){if(!mAcc[d])continue;const n=mAcc[d];mAcc[d]=0;dTouched=0;mBusy=true;await post("/turn",{d,n});mBusy=false}}
setInterval(mPump,33);
$("#mbox").addEventListener("click",()=>mSet(true));
document.addEventListener("click",e=>{if(mOn&&!$("#mbox").contains(e.target))mSet(false)});
document.addEventListener("keydown",e=>{if(!mOn)return;if(e.key=="Escape"){mSet(false);return}
  const k={ArrowUp:1,ArrowRight:1,ArrowDown:-1,ArrowLeft:-1}[e.key];if(k){e.preventDefault();mAcc[e.shiftKey?1:0]+=k}
  const k2={d:1,w:1,a:-1,s:-1}[(e.key||"").toLowerCase()];if(k2&&!e.ctrlKey&&!e.metaKey&&!e.altKey){e.preventDefault();mAcc[1]+=k2}});
window.addEventListener("wheel",e=>{if(!mOn)return;e.preventDefault();let dy=e.deltaY||e.deltaX;if(e.deltaMode==1)dy*=33;else if(e.deltaMode==2)dy*=400;mAdd(e.shiftKey?1:0,-dy)},{passive:false});
$("#revon").addEventListener("click",()=>post("/reverse",{on:true}));$("#revoff").addEventListener("click",()=>post("/reverse",{on:false}));
let dkey="",dTouched=0;
function showDials(w){const box=$("#ldials"),key=w.mode+":"+w.dials.length;
  if(key!=dkey){dkey=key;box.textContent="";
    for(const d of w.dials){const lab=document.createElement("label");lab.textContent=d.label;const num=document.createElement("span");num.id="dv"+d.which;lab.append(num);
      const r=document.createElement("input");r.type="range";r.min=d.min;r.max=d.max;r.step=1;r.value=d.value;r.id="dial"+d.which;
      r.addEventListener("input",()=>{dTouched=Date.now();if(d.base!=null)num.textContent=": "+(d.base+ +r.value);clearTimeout(r._t);r._t=setTimeout(()=>post("/dial",{mode:w.mode,which:d.which,value:+r.value}),80)});
      const ends=document.createElement("div");ends.className="ends";const a=document.createElement("span"),b=document.createElement("span");a.textContent=d.ends[0];b.textContent=d.ends[1];ends.append(a,b);
      box.append(lab,r,ends)}}
  if(Date.now()-dTouched>1500)for(const d of w.dials){const r=$("#dial"+d.which);if(r){r.value=d.value;$("#dv"+d.which).textContent=d.base!=null?": "+(d.base+d.value):""}}}
let lkey="";
function showLights(s){const w=s.show,box=$("#lights");if(!w){box.textContent="";return}
  if(Date.now()-touched>1500)$("#lon").checked=w.on;
  const m=$("#lmode");if(!m.options.length){for(const[g,list]of w.modes){const og=document.createElement("optgroup");og.label=g;for(const[k,v]of list)og.append(new Option(v,k));m.append(og)}}
  curMode=w.mode;playing=w.playing;
  if(Date.now()-touched>1500){m.value=w.mode;$("#lflip").checked=w.flip}
  showDials(w);
  const use=w.lights.filter(l=>l.use);
  $("#lstat").textContent=!w.engine?w.engine_error:!w.on?(use.length?"Off. Tick the box above to start playing on your lights.":"Press Find my lights to get started."):!use.length?"No lights ticked yet. Press Find my lights.":w.playing?"Playing on "+use.filter(l=>l.state=="on").length+" light"+(use.filter(l=>l.state=="on").length==1?"":"s")+".":w.waiting?"Waiting for music. The lights are doing their own thing until then.":"Connecting…";
  $("#lstat").style.color=!w.engine?"var(--bad)":w.playing?"var(--ok)":"";
  const key=JSON.stringify(w.lights);if(key==lkey)return;lkey=key;box.textContent="";
  for(const l of w.lights){const row=document.createElement("label");row.className="chk";row.style.marginTop="6px";
    const c=document.createElement("input");c.type="checkbox";c.checked=l.use;c.addEventListener("change",()=>setLights(x=>x.addr==l.addr?{...x,use:c.checked}:x));
    const t=document.createElement("span");t.textContent=l.name+(l.leds?" · "+l.leds+" LEDs":"")+" · "+l.addr+(l.state=="failed"?" · "+l.error:"");if(l.state=="failed")t.style.color="var(--bad)";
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
