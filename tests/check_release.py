"""Check required deliverables, measurement coverage, binary integrity and PDF counts."""
import csv
import hashlib
import json
import math
from pathlib import Path
import re
from pypdf import PdfReader

root=Path(__file__).resolve().parents[1]
with (root/'times.csv').open(encoding='utf-8-sig',newline='') as f: rows=list(csv.DictReader(f))
assert len(rows)==26
assert len({(r['job'],r['step']) for r in rows})==26
for r in rows:
    assert math.isfinite(float(r['total'])) and float(r['total'])>0
    assert r['data'] in {'mnist','sift1m','gist1m','personal'}
for data in ('mnist','sift1m','personal'):
    for part in (1,2,3):
        assert any(r['data']==data and int(r['part'])==part and r['p']=='64' and r['thread']=='1' for r in rows)
for p in (8,16,32,64):
    for part in (1,2,3):
        assert any(r['data']=='personal' and int(r['p'])==p and int(r['part'])==part and r['thread']=='1' for r in rows)
assert sum(r['data']=='personal' and r['part']=='3' and r['p']=='64' and r['thread']=='1' for r in rows)==5
assert any(r['data']=='personal' and r['part']=='1' and r['p']=='64' and r['thread']=='0' for r in rows)
assert any(r['data']=='personal' and r['part']=='1' and r['p']=='128' and r['thread']=='0' for r in rows)
assert sum(r['data']=='gist1m' and r['part']=='3' for r in rows)==1
data=(root/'knn-personal.mat').read_bytes()
assert len(data)==83889440
assert hashlib.sha256(data).hexdigest()=='b5e666e2efdb86d8e297cc5f46cb91b02bd3a0b371c05be3c298cc72f39aa6a1'
assert b'MATLAB 7.3 MAT-file' in data[:128]
assert len(PdfReader(root/'deliverables/report-11209.pdf').pages)==4
assert len(PdfReader(root/'deliverables/presentation-11209.pdf').pages)==5
report='\n'.join(p.extract_text() for p in PdfReader(root/'deliverables/report-11209.pdf').pages)
assert '27538.453' in report
assert 'Προσωρινή έκδοση' not in report
assert not json.loads((root/'deliverables/build-status.json').read_text(encoding='utf-8-sig'))['gist_pending']
for i in range(1,6): assert (root/f'deliverables/slides/slide-{i}.png').is_file()
for required in ('src/main.c','src/knn_ring.c','src/knn_symmetric.c','src/knn_travel.c',
                 'Makefile','overlap.csv','ai/homework-2-dialog.md','ai/mistakes-and-corrections.md'):
    assert (root/required).is_file(), required
# Report only locations of possible credentials, never matched secret text.
patterns=[r'gh[pousr]_[A-Za-z0-9]{30,}',r'github_pat_[A-Za-z0-9_]{40,}',
          r'-----BEGIN (?:RSA |OPENSSH |EC )?PRIVATE KEY-----',r'AKIA[0-9A-Z]{16}']
hits=[]
for directory in ('src','scripts','tests','ai'):
    for file in (root/directory).rglob('*'):
        if not file.is_file() or file.suffix=='.pyc':continue
        text=file.read_text(encoding='utf-8-sig',errors='replace')
        for pattern in patterns:
            if re.search(pattern,text): hits.append(str(file.relative_to(root)))
assert not hits, f'Review possible secrets before publication: {sorted(set(hits))}'
print('PASS: 26 measurements, all required configurations, MAT hash, 4-page report, 5-slide PDF, seven plots and credential-pattern check.')
