"""Extract the selected x64 VS build tools to an isolated UE AutoSDK directory."""
from pathlib import Path
import os, sys, json, subprocess, concurrent.futures, hashlib, urllib.parse, zipfile
root=Path(os.environ['campus_build'])
download=root/'Microsoft'
dest=root/'SDK/HostWin64/Win64/VS2026'
download.mkdir(parents=True,exist_ok=True)
for catalog in Path(os.environ['PROGRAMDATA'],'Microsoft/VisualStudio/Packages/_Instances').glob('*/catalog.json'):
    packages=json.loads(catalog.read_text(encoding='utf-8-sig'))['packages']
    names=['Microsoft.VC.14.50.18.0.'+x+'.base' for x in ['CRT.Headers','CRT.Headers.Resources','CRT.x64.Desktop','CRT.x64.Store','CRT.x64.OneCore.Desktop','Tools.HostX64.TargetX64','Tools.HostX64.TargetX64.Res','CRT.Redist.X64','PGO.Headers','PGO.X64']]
    found=[p for p in packages if p['id'] in names and p.get('language','en-US')=='en-US']
    if len(found)>=6:break
else:raise RuntimeError('The Microsoft 14.50 toolset is not listed in the installed VS catalog.')
def fetch(x):
    p=x['payloads'][0]
    if not p['url'].startswith('https://download.visualstudio.microsoft.com/'):raise RuntimeError('unrecognized origin')
    target=download/p['fileName']
    if not target.is_file() or target.stat().st_size!=p['size']:
        subprocess.run(['curl.exe','--noproxy','*','--connect-timeout','20','-fsSL','--max-time','300','--retry','3',p['url'],'-o',str(target)],check=True)
    with target.open('rb') as f:
        if hashlib.file_digest(f,'sha256').hexdigest()!=p['sha256']:raise ValueError('not matching the installed VS catalog')
    print('verified',target.name,flush=True)
    return target
with concurrent.futures.ThreadPoolExecutor(5) as pool: files=list(pool.map(fetch,found))
for f in files:
    with zipfile.ZipFile(f) as z:
        roots=set()
        for info in z.infolist():
            rr=urllib.parse.unquote(info.filename).replace('\\','/')
            if '/VC/Tools/MSVC/' in rr:
                v=rr.split('/VC/Tools/MSVC/',1)[1]
                rel=Path(v)
            elif '/VC/Redist/MSVC/' in rr:
                rel=Path('14.50.35717/redist')/('/'.join(rr.split('/VC/Redist/MSVC/')[1].split('/')[1:]))
            else:continue
            if info.is_dir():continue
            out=dest/rel
            if not out.resolve().is_relative_to(dest.resolve()):raise RuntimeError('invalid path')
            out.parent.mkdir(parents=True,exist_ok=True)
            out.write_bytes(z.read(info))
            roots.add(str(rel).split(os.sep)[0])
        print(f.name,roots,flush=True)
print(list(dest.rglob('cl.exe')))


