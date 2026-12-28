"""HEAF player build. Never pick binaries from a game directory."""
import hashlib, os, shutil, subprocess, re, json
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
CSC=Path(os.environ['WINDIR'])/'Microsoft.NET/Framework64/v4.0.30319/csc.exe'
def compile_setup(out,number,fixture=None):
    channel=(out if fixture else ROOT/'installer')/'channel.json'
    cfg=json.loads(channel.read_text('utf-8-sig')) if channel.exists() else {}
    repo=cfg.get('repository','')
    key=cfg.get('publicKey','')
    if channel.exists() and (not re.fullmatch('[A-Za-z0-9_-]+/[A-Za-z0-9_-][A-Za-z0-9_.-]+',repo) or not re.fullmatch('<RSAKeyValue><Modulus>[a-zA-Z0-9+/=]+</Modulus><Exponent>AQAB</Exponent></RSAKeyValue>',key)):
        raise ValueError('invalid release channel')
    flags=[] if not fixture else ['/define:FIXTURE']
    def digest(file):
        return hashlib.sha256((out/'payload'/file).read_bytes()).hexdigest().upper()
    gen=out/'Build.cs'
    gen.write_text('static class Build { public const int Number=%d; public const string Loader="%s", Core="%s"; }'%(
        number,digest('version.dll'),digest('hoi4_perf_accel.dll')),encoding='ascii')
    with gen.open('a',encoding='ascii') as f:
        f.write('static class Channel {public static readonly string Repo="%s",Key="%s";}'%(repo,key))
    subprocess.run([CSC,*flags,'/r:Microsoft.CSharp.dll','/nologo','/platform:x64','/optimize+','/out:'+str(out/'Setup.exe'),ROOT/'installer/Setup.cs',ROOT/'installer/Updates.cs',gen,*([fixture] if fixture else [])],check=True)
    gen.unlink()
def package(frozen=None):
    general=ROOT/'src/general'
    core=frozen/'hoi4_perf_accel.dll' if frozen else general/'src/build/hoi4_perf_accel.dll'
    data=core.read_bytes()
    required=[b'player-balanced-215',b'CommandPlacement:',b'DevicePlacement:',b'SupplyPrep:',b'TickPlacement:',b'TickSpeed:',b'HOI4 Engine Acceleration & Fixes',b'1.0.3\x00',b'Winter180_Front',b'Optional_LandPool',b'HQ184_ResidualPlacement',b'HQ126Damage',b'HQ126Units',b'WinterDelete',b'[HEAF] Optional adapter bound']
    forbidden=[b'-private',b'hlym_hq',b'HLYM_SUPPLY_TRACE',b'HLYM-Perf-HQ198',b'HLYM-Research-Private']
    forbidden.extend([b'PlaceRow:',b'CutTiming:',b'StageTiming:',b'study-HQ',b'Pipe279:',b'Boot283:',b'Study275:',b'Gap288:',b'Gap289:'])
    if not all(x in data for x in required) or any(x in data for x in forbidden):raise ValueError('unexpected core identity')
    revision=int((ROOT/'installer/revision.txt').read_text('ascii'))
    out=ROOT/f'dist/integrated-rc200i-r{revision}'
    (out/'payload').mkdir(parents=True,exist_ok=False)
    shutil.copyfile(frozen/'version.dll' if frozen else ROOT/'build/version.dll',out/'payload/version.dll')
    shutil.copyfile(core,out/'payload'/core.name)
    compile_setup(out,revision)
    for name,action in [('自动安装并授权以后自动更新','optin'),('取消自动更新','disable'),('自动安装','install'),('更新','update'),('自动卸载','remove'),('检查冲突','check')]:
        (out/(name+'.bat')).write_text('@echo off\n"%~dp0Setup.exe" '+action+'\nset "rc=%errorlevel%"\npause\nexit /b %rc%\n',encoding='ascii')
    for file in ['README.md','NOTICE.md']:shutil.copy(ROOT/file,out/file)
    for file in general.rglob('*'):
        if file.name in ('COPYING','LICENSE','LICENSE.md') and 'build' not in file.parts:
            dst=out/'licenses'/file.relative_to(general)
            dst.parent.mkdir(parents=True,exist_ok=True)
            shutil.copyfile(file,dst)
    print('STAGING ONLY:',out)
if __name__=='__main__':package()
