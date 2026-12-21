from pathlib import Path
import subprocess,zipfile,hashlib,json,struct
base=Path('updater-test-results').resolve();base.mkdir(exist_ok=False)
exe=Path(__file__).resolve().parent/'build/artifacts/Windows Mania Updater.exe'
def run(args):
 r=subprocess.run([str(exe),*map(str,args)],timeout=45);return r.returncode
out=base/'selftest.txt';assert run(['--self-test',out])==0;print(out.read_text().strip())
assert run(['--test-metadata',Path(__file__).resolve().parent/'updater-public13.json'])==0
files={'WindowsMania/Windows Mania.exe':b'new-exe','WindowsMania/Game.dll':b'new-dll','WindowsMania/Windows Mania Updater.exe':b'new-helper','WindowsMania/Source/Desktop.c':b'new-source','WindowsMania/README.txt':b'new-doc','WindowsMania/Settings.ini':b'bad','WindowsMania/DesktopSettings.ini':b'bad','WindowsMania/DesktopLevel.bin':b'bad','WindowsMania/DesktopLevel5.bin':b'bad','WindowsMania/ControlProfiles.bin':b'bad','WindowsMania/Data.rsdk':b'bad'}
def archive(name,entries):
 p=base/(name+'.zip')
 with zipfile.ZipFile(p,'w',zipfile.ZIP_DEFLATED) as z:
  for k,v in entries.items(): z.writestr(k,v)
 return p
valid=archive('valid',files)
def fixture(name,z,fail=-1,digest=None,success=False):
 root=base/name;root.mkdir();(root/'.WindowsManiaUpdaterTest').write_bytes(b'')
 originals={'Windows Mania.exe':b'old-exe','Game.dll':b'old-dll','Windows Mania Updater.exe':b'old-helper','Settings.ini':b'my-settings','DesktopSettings.ini':b'my-desktop-settings','DesktopLevel.bin':b'my-layout','DesktopLevel5.bin':b'my-slot5','ControlProfiles.bin':b'my-profiles','Data.rsdk':b'my-data','custom.png':b'my-image'}
 for n,b in originals.items():(root/n).write_bytes(b)
 rc=run(['--test-install',z,root,'v1.4',digest or hashlib.sha256(z.read_bytes()).hexdigest(),fail])
 assert (rc==0)==success,(name,rc,(root/'updater-result.txt').read_text())
 for n,b in originals.items():
  expected=files.get('WindowsMania/'+n,b) if success and n in ('Game.dll','Windows Mania.exe','Windows Mania Updater.exe') else b
  assert (root/n).read_bytes()==expected,(name,n)
 if not success:assert not (root/'Source/Desktop.c').exists()
 print('UPDATER40 fixture='+name+' passed=1 '+(root/'updater-result.txt').read_text().strip())
fixture('success',valid,success=True)
for count in (0,1,2,4):fixture('rollback'+str(count),valid,count)
fixture('bad-hash',valid,digest='0'*64)
for name,extra in [('traversal','WindowsMania/../escaped.txt'),('absolute','C:/escaped.txt'),('ads','WindowsMania/Game.dll:evil'),('device','WindowsMania/CON.txt'),('unknown-runtime','WindowsMania/Unknown.dll'),('case-duplicate','WindowsMania/GAME.DLL')]:
 f=dict(files);f[extra]=b'evil';fixture(name,archive(name,f))
p=base/'corrupt.zip';data=bytearray(valid.read_bytes());index=data.find(b'PK\x01\x02');data[index+16]^=1;p.write_bytes(data);fixture('bad-crc',p)
p=base/'link.zip'
with zipfile.ZipFile(p,'w') as z:
 for k,v in files.items():z.writestr(k,v)
 entry=zipfile.ZipInfo('WindowsMania/Source/link');entry.create_system=3;entry.external_attr=0o120777<<16;z.writestr(entry,'../../escape')
fixture('symlink',p)
assert not (base/'escaped.txt').exists()
print('UPDATER40 ALL passed=1 metadata=1 install=1 preservation=1 rollback=4 hostilePackages=9')
