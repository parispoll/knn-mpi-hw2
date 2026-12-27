"""Join transport chunks only after validating their sizes and original SHA256.

Temporary chunks exist solely to transfer the large MAT through GitHub's web UI.
The original MAT is retained locally. A workflow commits the reassembled file.
"""
import hashlib
import json
from pathlib import Path
import sys

root=Path(sys.argv[1]) if len(sys.argv)>1 else Path(__file__).resolve().parents[1]
manifest=json.loads((root/'personal-upload-manifest.json').read_text(encoding='utf-8'))
target=root/'knn-personal.mat'
temporary=root/'knn-personal.mat.upload-tmp'
digest=hashlib.sha256()
total=0
with temporary.open('xb') as output:
    for part in manifest['parts']:
        path=root/part['name']
        assert path.name==part['name'] and path.name.startswith('knn-personal-upload-')
        data=path.read_bytes()
        assert len(data)==part['bytes'],f'Wrong size: {path.name}'
        assert hashlib.sha256(data).hexdigest()==part['sha256'],f'Wrong hash: {path.name}'
        digest.update(data)
        total+=len(data)
        output.write(data)
assert total==manifest['bytes']==83889440,'Wrong MAT size'
assert digest.hexdigest()==manifest['sha256']=='b5e666e2efdb86d8e297cc5f46cb91b02bd3a0b371c05be3c298cc72f39aa6a1','Wrong original SHA256'
if target.exists():
    assert hashlib.sha256(target.read_bytes()).hexdigest()==digest.hexdigest(),'Existing MAT differs'
    temporary.unlink()
else:
    temporary.replace(target)
print(f'PASS restored personal MAT: {total} bytes, SHA256 {digest.hexdigest()}')
