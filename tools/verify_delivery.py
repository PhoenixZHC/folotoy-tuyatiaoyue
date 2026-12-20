"""Check a packaged Cloud Post release in place, including its offline player and source."""
from pathlib import Path
from io import BytesIO
from zipfile import ZipFile
from hashlib import sha256
from base64 import b64encode
from posixpath import dirname, normpath, join
import re, sys, json, wave

def verify(path):
    with ZipFile(path) as pkg:
        files=set(pkg.namelist())
        assert len(files)==len(pkg.namelist())
        assert all(f==normpath(f) and not f.startswith(('/', '../')) for f in files)
        assert pkg.testzip() is None
        sums=pkg.read('dist/SHA256SUMS').decode().splitlines()
        checked=set()
        for entry in sums:
            digest,name=entry.split('  ',1)
            target='dist/'+name
            assert target not in checked and sha256(pkg.read(target)).hexdigest()==digest,target
            checked.add(target)
        assert checked=={f for f in files if f.startswith('dist/') and f!='dist/SHA256SUMS'}
        links=0
        for f in files:
            if not f.endswith('.md'):continue
            for url in re.findall(r'\]\(([^)]+)\)',pkg.read(f).decode()):
                if url.startswith(('https://','http://','#')):continue
                target=normpath(join(dirname(f),url.split('#')[0]))
                assert target in files,(f,url)
                links+=1
        html=pkg.read('dist/CloudPost.html')
        manifest=json.loads(pkg.read('dist/evidence/manifest.json'))
        with ZipFile(BytesIO(pkg.read('dist/CloudPost-debug.zip'))) as debug:
            assert debug.testzip() is None
            for f,digest in manifest.items():
                blob=debug.read(f)
                assert sha256(blob).hexdigest()==digest,f
                if f in ['cloudpost-full.bin','cloudpost.bin']:
                    assert pkg.read('dist/'+f)==blob
                if f in ['cloudpost-full.bin','cloudpost-web.elf' if 'cloudpost-web.elf' in manifest else 'cloudpost.elf']:
                    assert b64encode(blob) in html
        with ZipFile(BytesIO(pkg.read('dist/CloudPost-source.zip'))) as source:
            assert source.testzip() is None
            if 'dist/evidence/soundtrack.json' in files:
                tracks=json.loads(pkg.read('dist/evidence/soundtrack.json'))
                for name,digest in tracks['hashes'].items():
                    data=pkg.read(name) if name.startswith('dist/') else source.read('cloudpost/'+name)
                    assert sha256(data).hexdigest()==digest,name
                with ZipFile(BytesIO(pkg.read('dist/CloudPost-audio.zip'))) as audio:
                    expected={p+f'{i:02d}' for p,n in [('track',15),('fx',29)] for i in range(1,n+1)}
                    for name in audio.namelist():
                        key=name.split(' ')[0].replace('/','')
                        expected.remove(key)
                        with wave.open(BytesIO(audio.read(name))) as w:
                            assert (w.getframerate(),w.getnchannels(),w.getsampwidth())==(16000,1,2)
                            assert sha256(w.readframes(w.getnframes())).hexdigest()==tracks['assets'][key]['sha256']
                    assert not expected
            version=re.search(rb'set\(PROJECT_VER "([0-9.]+)"\)',source.read('cloudpost/CMakeLists.txt'))[1].decode()
            assert path.name=='CloudPost-'+version+'.zip'
            for f in files:
                if f in ('README.md','partitions.csv') or f.startswith('docs/'):
                    assert source.read('cloudpost/'+f)==pkg.read(f),f
        print(f'Cloud Post {version} · {len(checked)} file digests · {links} local links · source, debug images and offline player OK')

if __name__=='__main__':
    verify(Path(sys.argv[1]))
