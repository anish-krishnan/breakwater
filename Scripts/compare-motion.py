"""Side by side motion checkpoints from SampleMotionOnce editor passes."""
from pathlib import Path
from tempfile import TemporaryDirectory
from base64 import b64encode
from argparse import ArgumentParser
import subprocess
import struct

parser=ArgumentParser(description=__doc__)
parser.add_argument('before',type=Path)
parser.add_argument('after',type=Path)
parser.add_argument('output',type=Path)
args=parser.parse_args()
page=['''<!doctype html><html lang="en"><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>Breakwater • Motion study</title>
<style>
body{background:#0e181d;color:#f3ecde;margin:2em auto;width:95%;max-width:1760px;font:16px system-ui}
h1{font:normal clamp(32px,4vw,60px) Georgia;margin:.3em 0}
small{color:#9fbec7;letter-spacing:.15em}nav,.row,footer{display:flex;gap:1em;align-items:center;flex-wrap:wrap}
button{border:0;border-radius:1.4em;background:#223b40;color:inherit;font:inherit;padding:.6em 1em;cursor:pointer}
button[aria-pressed=true]{background:#ffbf8c;color:#132328}
figure{margin:1em 0;flex:1 1 min(440px,95%)}img{width:100%;border-radius:.4em}
figcaption{margin-bottom:.6em;color:#d1dfda}
input{flex:1;accent-color:#ffbf8c}output{font-variant-numeric:tabular-nums}p{color:#abc6ca}
</style>
<small>UNREAL ENGINE 5.9 &nbsp; / &nbsp; MAC REPLAY</small>
<h1>Breakwater</h1>
<p>Use the slider to step through four matched moments from the 60 Hz simulation. These are sampled frames.</p>
<nav>''']
scenes=[(23,'Pedestrian avoidance',[4,8,12,15]),(20,'Vehicle impact',[12,24,36,48]),
        (21,'Gravel entry',[14,28,42,56])]
for i,(_,label,_) in enumerate(scenes):
    page.append(f'<button onclick="selectScene({i})">{label}</button>')
page.append('</nav>')
with TemporaryDirectory() as folder:
    jpg=Path(folder)/'frame.jpg'
    for scene,label,ticks in scenes:
        for tick in ticks:
            name=f'Chase-{scene}.png' if tick==ticks[-1] else f'Sample-{scene}-{tick:03d}.png'
            page.append(f'<section hidden data-tick="{tick}"><div class="row">')
            for root,tag in ((args.before,"First pass"),(args.after,"Revised")):
                path=root/name
                data=path.read_bytes()
                assert data[:8]==b'\x89PNG\r\n\x1a\n' and data[-8:-4]==b'IEND'
                assert struct.unpack('>II',data[16:24])==(2027,1090)
                subprocess.run(['sips','-Z','1200','-s','format','jpeg','-s','formatOptions','91',str(path),
                                '--out',str(jpg)],check=True,stdout=subprocess.DEVNULL)
                src=b64encode(jpg.read_bytes()).decode()
                assert len(src)>40000, name
                page.append(f'<figure><figcaption>{tag}</figcaption><img alt="{label} at tick {tick}" src="data:image/jpeg;base64,{src}"></figure>')
            page.append('</div></section>')
page.append('''<footer><span>Start</span><input type="range" aria-label="Sample" min="0" max="3" value="3" oninput="show()"><output></output></footer>
<script>
let scene=0;
function show(){
  const index=scene*4+Number(document.querySelector('input').value);
  document.querySelectorAll('section').forEach((s,i)=>{
    s.hidden=i!==index;
    if(!s.hidden)document.querySelector('output').value=(Number(s.dataset.tick)/60).toFixed(3)+' s';
  });
}
function selectScene(i){
  scene=i;
  document.querySelectorAll('button').forEach((b,j)=>b.setAttribute('aria-pressed',String(i===j)));
  show();
}
selectScene(0);
</script></html>''')
args.output.write_text(''.join(page))
