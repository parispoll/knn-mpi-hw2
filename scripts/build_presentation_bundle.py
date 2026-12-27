"""Package the reviewed slide renders into a portable HTML and five-page PDF.

Usage: python scripts/build_presentation_bundle.py RENDER_DIRECTORY
The editable original remains in Spaces; the PDF/HTML require no account.
"""
from pathlib import Path
import json
import re
import shutil
import sys
from reportlab.pdfgen.canvas import Canvas

root=Path(__file__).resolve().parents[1]
out=root/'deliverables'
assets=out/'slides'
assets.mkdir(exist_ok=True)
source=Path(sys.argv[1])
pdf=Canvas(str(out/'presentation-11209.pdf'),pagesize=(1280,720))
pdf.setTitle('All-kNN με MPI - Πολλεζέλ Πάρης 11209')
pdf.setAuthor('Πολλεζέλ Πάρης, ΑΕΜ 11209')
for i in range(1,6):
    image=source/f'slide-{i}.png'
    assert image.is_file(),f'Missing reviewed slide {i}'
    if image.resolve() != (assets/image.name).resolve():
        shutil.copyfile(image,assets/image.name)
    pdf.drawImage(str(image),0,0,width=1280,height=720)
    pdf.showPage()
pdf.save()
script=(out/'speaker-script.md').read_text(encoding='utf-8-sig')
parts=re.split(r'^## ',script,flags=re.M)[1:6]
notes=[p.strip() for p in parts]
html='''<!doctype html><html lang="el"><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>All-kNN MPI — Πολλεζέλ Πάρης 11209</title>
<style>body{margin:0;background:#102b3b;color:white;font:18px Arial}main{height:calc(100vh - 65px);display:flex;align-items:center;justify-content:center}img{max-width:100%;max-height:100%;object-fit:contain}nav{height:65px;display:flex;align-items:center;justify-content:center;gap:15px}button{background:#d9f0ed;border:0;border-radius:4px;padding:12px 16px;font:16px Arial;color:#153549;cursor:pointer}dialog{max-width:850px;max-height:75vh;background:#f7fafc;color:#153549;border:0;padding:24px;line-height:1.55}pre{white-space:pre-wrap;font:18px Arial;line-height:1.6}dialog::backdrop{background:#0009}</style>
<main><img id="slide" alt="Διαφάνεια παρουσίασης"></main>
<nav><button id="prev">Προηγούμενη</button><span id="count"></span><button id="next">Επόμενη</button><button id="notes">Κείμενο ομιλητή</button><button id="full">Πλήρης οθόνη</button></nav>
<dialog id="modal"><button id="close">Κλείσιμο</button><pre id="note"></pre></dialog>
<script>
const notes=NOTES;let index=0;
function show(){document.querySelector('#slide').src=`slides/slide-${index+1}.png`;document.querySelector('#count').textContent=`${index+1} / 5`;document.querySelector('#note').textContent=notes[index]||'';}
function move(d){index=Math.max(0,Math.min(4,index+d));show();}
document.querySelector('#prev').onclick=()=>move(-1);document.querySelector('#next').onclick=()=>move(1);
document.querySelector('#notes').onclick=()=>document.querySelector('#modal').showModal();
document.querySelector('#close').onclick=()=>document.querySelector('#modal').close();
document.querySelector('#full').onclick=()=>document.fullscreenElement?document.exitFullscreen():document.documentElement.requestFullscreen();
document.onkeydown=e=>{if(document.querySelector('#modal').open)return;if(e.key==='ArrowRight'||e.key===' ')move(1);if(e.key==='ArrowLeft')move(-1);};show();
</script></html>'''
(out/'presentation.html').write_text(html.replace('NOTES',json.dumps(notes,ensure_ascii=False)),encoding='utf-8')
print('Created five-slide PDF and HTML, with speaker notes.')
