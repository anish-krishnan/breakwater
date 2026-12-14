"""Create an offline split view from unmodified Unreal viewport PNG files."""
import argparse
import base64
from pathlib import Path
import struct
import subprocess
from tempfile import TemporaryDirectory

parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument('before', type=Path)
parser.add_argument('after', type=Path)
parser.add_argument('output', type=Path)
parser.add_argument('--details', action='store_true', help='Include road surface and vehicle close-up')
parser.add_argument('--promenade', action='store_true', help='Compare paving, foliage, faces and interactions')
parser.add_argument('--portraits', action='store_true', help='Compare six walkers and two crossing shots')
parser.add_argument('--boulevard', action='store_true', help='Compare twilight road surfaces and wet gutters')
parser.add_argument('--seafront', action='store_true', help='Compare wet streets on the driving circuit')
parser.add_argument('--waterfront', action='store_true', help='Compare the new waterfront against the previous capture')
parser.add_argument('--golden', action='store_true', help='Residents, furnished rooms and coastal lighting')
parser.add_argument('--orbit', action='store_true', help='Show the playable camera and compare the waterfront')
parser.add_argument('--district', action='store_true', help='Compare shipyard, cast, vehicles and light on the expanded circuit')
parser.add_argument('--full', action='store_true', help='Compare all 23 reference cameras including the interiors')
parser.add_argument('--compact', action='store_true', help='Use high quality JPEG previews via macOS sips')
args = parser.parse_args()
shots = [(12, 'Market & bridge'), (14, 'Harbor'), (5, 'Street portrait')]
if args.details:
    shots = [(14, 'Harbor'), (12, 'Market & bridge'), (3, 'Asphalt'),
             (17, 'Wheels & lights'), (5, 'Street portrait')]
if args.promenade:
    shots = [(4, 'Promenade'), (13, 'Ferry bend'), (6, 'Portrait'), (18, 'Salt Market'),
             (20, 'Traffic'), (21, 'Gravel'), (23, 'Crossing')]

if args.portraits:
    shots = [(i, 'Walker ' + str(i - 4)) for i in range(5, 11)]
    shots.extend([(23, 'Avoidance'), (24, 'Recovery')])

if args.boulevard:
    shots = [(12, 'Salt Market'), (3, 'Road surface'), (4, 'Promenade'),
             (13, 'Ferry bend'), (17, 'Rear lights'), (18, 'Stalls')]

if args.seafront:
    shots = [(12, 'Salt Market'), (16, 'Shipyard'), (13, 'Ferry bend'),
             (14, 'Harbor'), (15, 'West terminal'), (3, 'Wheel paths')]

if args.orbit:
    # Negative numbers select a single walkthrough frame from the new run.
    shots = [(-100, 'On foot'), (-136, 'Sprint'), (-60, 'Car orbit'), (-228, 'Looking back'),
             (12, 'Market'), (18, 'Waterfront'), (17, 'Car details')]

if args.golden:
    shots = [(7, 'Rim light'), (6, 'Hair'), (5, 'Skin'), (10, 'Beard'), (9, 'Wavy hair'), (8,'Beanie'),
             (-2, 'Suite'), (-4, 'Reception'), (-3, 'Café'), (-1, 'Façade'),
             (18, 'Market'), (14, 'Bay'), (1, 'Boulevard')]

if args.waterfront:
    args.golden=True
    shots=[(17,'Coupe'),(3,'Promenade'),(12,'Market'),(14,'Bay'),(1,'Boulevard'),
           (-5,'Inside Azure'),(-4,'Reception'),(-2,'Suite'),(-3,'Café'),(-1,'Façade'),
           (6,'Eyes'),(5,'Skin'),(7,'Rim light'),(10,'Beard'),(9,'Wavy hair'),(8,'Beanie')]

if args.district:
    args.golden=True
    shots=[(11,'Boat repair'),(18,'Salt Market'),(12,'Promenade'),(17,'Coupe'),
           (9,'Driver'),(10,'Eyes'),(7,'Hair'),(14,'Bay'),(15,'Ferry terminal'),
           (16,'Dock road'),(-5,'Azure lobby'),(-3,'Café')]

if args.full:
    args.golden = args.district = True
    shots = [(1, 'Boulevard'), (12, 'Promenade'), (18, 'Salt Market'), (13, 'Ferry bend'),
             (11, 'Boat repair'), (14, 'Bay'), (15, 'Terminal'), (16, 'Dock road'),
             (2, 'Traffic'), (3, 'Asphalt'), (4, 'Quayside'), (17, 'Coupe')]
    shots += [(n, f'Resident {n-4}') for n in range(5, 11)]
    shots += [(-1, 'Façade'), (-5, 'Lobby'), (-4, 'Reception'), (-2, 'Suite'), (-3, 'Café')]

def preview(path):
    if not args.compact:
        return 'png', path.read_bytes()
    with TemporaryDirectory() as tmp:
        target = Path(tmp) / 'preview.jpg'
        subprocess.run(['sips','-s','format','jpeg','-s','formatOptions','93',
                        str(path),'--out',str(target)], check=True, stdout=subprocess.DEVNULL)
        return 'jpeg', target.read_bytes()
html = """<!doctype html>
<html lang="en"><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>Breakwater • Replay comparison</title>
<style>
*{box-sizing:border-box}body{background:#0e181d;color:#f3ecde;margin:0 auto;width:94%;max-width:1520px;font:16px system-ui}
header,nav,footer{display:flex;align-items:center;justify-content:space-between;gap:10px;flex-wrap:wrap}
header{margin:24px 0 12px}h1{font:normal clamp(30px,4vw,58px) Georgia;margin:0}
small{color:#b5c7cd;letter-spacing:2px;font-size:11px}
button{border:none;background:#203338;color:inherit;padding:10px 16px;border-radius:30px;cursor:pointer;font:inherit}
button[aria-pressed=true]{background:#ffbf8c;color:#132328}
.frame{margin:18px 0 12px;position:relative;--cut:50%;overflow:hidden;isolation:isolate;border-radius:6px}
img{display:block;width:100%}.old{position:absolute;inset:0;clip-path:inset(0 calc(100% - var(--cut)) 0 0)}
.rule{position:absolute;left:var(--cut);border-left:2px solid white;top:0;bottom:0;filter:drop-shadow(0 0 4px black)}
.rule:after{position:absolute;top:50%;transform:translate(-50%,-50%);content:'‹  ›';text-align:center;line-height:38px;width:38px;height:38px;border-radius:50%;color:#102125;background:white;font-weight:bold}
input{position:absolute;inset:0;width:100%;height:100%;opacity:0;cursor:ew-resize;margin:0}
.frame:focus-within{outline:3px solid #ffbf8c}p{color:#b5c7cd;line-height:1.55}footer{font-weight:600}
nav{justify-content:flex-start;gap:7px}nav button{font-size:14px;padding:9px 13px}
.zoom .portrait img{transform-origin:50% 27%;transform:scale(2.2)}
.toolbar{display:flex;gap:6px;align-items:center;flex-wrap:wrap;justify-content:center}
.toolbar button{font-size:13px;border-radius:5px;padding:7px 12px}
@media(max-width:700px){nav{flex-wrap:nowrap;overflow-x:auto;padding:6px 0}nav button{white-space:nowrap}
footer{font-size:14px}.toolbar{order:3;width:100%}.frame{margin-top:8px}}
</style><header><h1>Breakwater</h1><small>UNREAL ENGINE 5.9 &nbsp; / &nbsp; MAC PLAYBACK</small></header>
<nav aria-label="Camera views">"""
for i, (_, label) in enumerate(shots):
    html += f'<button type="button" aria-pressed="{str(i == 0).lower()}" onclick="selectShot({i})">{label}</button>'
html += '</nav>'
for i, (num, label) in enumerate(shots):
    frame = 'frame portrait' if args.golden and 5<=num<=10 else 'frame'
    html += f'<div class="{frame}"' + (' hidden' if i else '') + '>'
    sizes = []
    for folder,kind in ((args.after,'new'), (args.before,'old')):
        if num < 0 and kind == 'old' and not args.district and not (args.waterfront and num!=-5):
            break
        path = folder / (f'Walk-{-num:03}.png' if num < 0 else f'Chase-{num}.png')
        if args.golden and num<0:
            path = folder / f'Room-{-num}.png'
        data = path.read_bytes()
        assert data.startswith(b'\x89PNG') and data[-8:-4] == b'IEND'
        sizes.append(struct.unpack('>II', data[16:24]))
        fmt, data = preview(path)
        html += f'<div class="{kind}"><img alt="{label}, {kind} build" src="data:image/{fmt};base64,{base64.b64encode(data).decode()}"></div>'
    if len(sizes)==1:
        html += '</div>'
        continue
    assert sizes[0] == sizes[1], sizes
    html += """<div class="rule"></div><input aria-label="Earlier build percentage" type="range" value="50" min="0" max="100" oninput="this.parentNode.style.setProperty('--cut',this.value+'%')"></div>"""
if args.golden:
    html += '<p id="hint">New interior view from the Unreal viewport. Select a portrait or a street scene for the comparison slider.</p>'
if args.orbit:
    html += '<p id="hint">Drag in the game to orbit the car or the character. Choose Market, Waterfront or Car details here to compare builds.</p>'
html += '<section><footer><span>Earlier</span>'
if args.golden:
    html += """<div class="toolbar"><button onclick="reveal(100)">Earlier only</button>
    <button onclick="reveal(50)">Split</button><button onclick="reveal(0)">Updated only</button>
    <button id="zoom" aria-pressed="false" onclick="this.setAttribute('aria-pressed',document.body.classList.toggle('zoom'))">Zoom face</button></div>"""
html += """<span>Updated</span></footer>
<p>Drag across the frame or use the arrow keys to compare the same camera in two Unreal runs.
Moving traffic, people and foliage can differ between frames.</p></section>
<script>
function reveal(value){
  const slide=document.querySelector('.frame:not([hidden]) input');
  slide.value=value;
  slide.dispatchEvent(new Event('input'));
}
function selectShot(index){
  const frames = document.querySelectorAll('.frame');
  frames.forEach((el,i)=>el.hidden=i!==index);
  const comparing = !!frames[index].querySelector('input');
  document.querySelector('section').hidden = !comparing;
  const hint = document.getElementById('hint');
  if (hint) hint.hidden = comparing;
  const zoom = document.getElementById('zoom');
  if (zoom) zoom.hidden = !frames[index].classList.contains('portrait');
  document.querySelectorAll('nav button').forEach((el,i)=>el.setAttribute('aria-pressed',String(i===index)));
}
selectShot(0);
</script></html>"""
if args.seafront:
    html=html.replace('Replay comparison','After the rain').replace('MAC PLAYBACK','MAC PLAYBACK &nbsp; / &nbsp; AFTER THE RAIN')
    html=html.replace('Earlier</span>', 'Previous street</span>').replace('Updated</span>', 'Wet street</span>')
    html=html.replace('Moving traffic, people and foliage can differ between frames.',
        'Watch the curb, wheel paths and lane paint. The last view is a moving replay with slight camera drift. '
        'Traffic and pedestrians can differ between runs.')
if args.waterfront:
    html=html.replace('Replay comparison','Waterfront comparison').replace('MAC PLAYBACK','MAC PLAYBACK &nbsp; / &nbsp; WATERFRONT')
    html=html.replace('New interior view from the Unreal viewport. Select a portrait or a street scene for the comparison slider.', 'New walkable lobby. From the boulevard, enter Azure under the LOBBY sign and follow the passage to reception.')
if args.district:
    html=html.replace('Replay comparison','Waterfront • Before and after')
    html=html.replace('Moving traffic, people and foliage can differ between frames.',
                      'Camera positions are matched by shot. The timing of moving cars, people and foliage varies.')
args.output.write_text(html)
print(args.output, args.output.stat().st_size)
