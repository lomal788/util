"""Read-only consistency check of the stored backup and the working images."""
from pathlib import Path
import hashlib, zipfile

code=Path(__file__).resolve().parent
archive=code.parent.parent/'SPAS_20261220_173008_original.zip'

def check(data, expected, name):
    if hashlib.sha256(data).hexdigest()!=expected:
        raise ValueError(f'Mismatched SHA256 for {name}')

check(archive.read_bytes(),'5910cbf05bfc1d9168bb3dc520226c0c61dae5ddb295200b22440636d7a2477a',archive)
with zipfile.ZipFile(archive) as z:
    for letter, size, digest in (
            ('P',393216,'2f1b8495e553e00842da4bec71815c429a72836fcaf79820afb3b848c071ab1b'),
            ('D',32768,'4f67a4aa248f076e4779f25913af0b26ccc48ad502658f30473b2a4c43cd2d8d')):
        name=letter+'-Flash.bin'
        blob=(code/'input'/name).read_bytes()
        check(blob,digest,name)
        if not (len(blob)==size and blob==z.read(name)==z.read(letter+'-pass1.raw')==z.read(letter+'-pass2.raw')):
            raise ValueError('Backup mismatch: '+name)
        print('PASS',name,size,'bytes, working copy = archive = pass1 = pass2')
