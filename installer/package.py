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
    loader,core=digest('version.dll'),digest('hoi4_perf_accel.dll')
    gen=out/'Build.cs'
    gen.write_text('static class Build { public const int Number=%d; public const string Loader="%s", Core="%s"; }'%(
        number,loader,core),encoding='ascii')
    with gen.open('a',encoding='ascii') as f:
        f.write('static class Channel {public static readonly string Repo="%s",Key="%s";}'%(repo,key))
    subprocess.run([CSC,*flags,'/r:Microsoft.CSharp.dll','/nologo','/platform:x64','/optimize+','/out:'+str(out/'Setup.exe'),ROOT/'installer/Setup.cs',ROOT/'installer/Updates.cs',gen,*([fixture] if fixture else [])],check=True)
    gen.unlink()
    return loader,core

def player_revision():
    value=(ROOT/'installer/revision.txt').read_text('ascii').strip()
    if not re.fullmatch('[1-9][0-9]{0,7}',value):
        raise ValueError('invalid player revision')
    return int(value)

# Explicit supported game label; a new PE must never inherit an old label.
# The game binder, ZIP installer and legacy opt-in updater keep independent
# runtime checks. Validate their agreement BEFORE writing any player output.
GAME_VERSION, GAME_CODE, STAMP, SIZE = '1.20.2.1.0f3f', 'cd8b', '6B201DE4', '038B5000'
SOURCE = ROOT/'src/general/src/games/hoi4'

def product_version():
    lines = re.findall(r'(?m)^#define HOI4_PERF_VERSION_STR "(\d+\.\d+\.\d+)"$',
                       (SOURCE/'hoi4_version.h').read_text('utf-8-sig'))
    if len(lines)!=1: raise ValueError('invalid product version')
    return lines[0]

def check_profile():
    def require(f,marks):
        s=f.read_text('utf-8-sig')
        if not all(m in s for m in marks): raise ValueError('target identity drift: '+f.name)
    if not re.fullmatch(r'\d+\.\d+\.\d+\.\d+\.[a-f0-9]{4}',GAME_VERSION) or not re.fullmatch('[0-9a-f]{4}',GAME_CODE):
        raise ValueError('invalid game label')
    v=product_version()
    require(SOURCE/'mp_guard.h',[f'stamp=0x{int(STAMP,16):x}, imageSize=0x{int(SIZE,16):x},'])
    require(ROOT/'installer/Setup.cs',[f'f.ReadUInt32()==0x{STAMP.lower()},',f' v{v} '])
    require(ROOT/'installer/Updates.cs',[f'fields[1]=="{STAMP}"'])
    require(ROOT/'README.md',[f'HOI4 {GAME_VERSION} ({GAME_CODE})',f'v{v} r{player_revision()}'])
    return v

def validate_core(data,revision):
    required=[f'player-balanced-{revision}\0'.encode(),b'MPGuard: v=2',b'[MPBuild]',b'MPFeatures:',b'policy=native-only',b'CommandPlacement:',b'DevicePlacement:',b'SupplyPrep:',b'TickPlacement:',b'TickSpeed:',b'HOI4 Engine Acceleration & Fixes',product_version().encode()+b'\x00',b'Winter180_Front',b'Optional_LandPool',b'HQ184_ResidualPlacement',b'HQ126Damage',b'HQ126Units',b'WinterDelete',b'[HEAF] Optional adapter bound']
    forbidden=[b'-private',b'hlym_hq',b'HLYM_SUPPLY_TRACE',b'HLYM-Perf-HQ198',b'HLYM-Research-Private']
    forbidden.extend([b'PlaceRow:',b'CutTiming:',b'StageTiming:',b'study-HQ',b'Pipe279:',b'Boot283:',b'Study275:',b'Gap288:',b'Gap289:'])
    forbidden.extend([b'private-post-',b'lab-mp',b'mp_transfer_accel',
                      b'HOI4_MpSendPendingChunks',b'HOI4_MpOnChunkReceived',b'HOI4_MpStartTransfer',
                      b'HOI4_MpTransferDtor',b'HOI4_MpSteamSendPacket',b'HOI4_MP_SendChunk',b'HOI4_MP_RecvChunk'])
    if not all(x in data for x in required) or any(x in data for x in forbidden):raise ValueError('unexpected core identity')

def package(frozen=None):
    check_profile()
    general=ROOT/'src/general'
    core=frozen/'hoi4_perf_accel.dll' if frozen else general/'src/build/hoi4_perf_accel.dll'
    revision=player_revision()
    validate_core(core.read_bytes(),revision)
    out=ROOT/f'dist/integrated-rc200i-r{revision}'
    (out/'payload').mkdir(parents=True,exist_ok=False)
    shutil.copyfile(frozen/'version.dll' if frozen else ROOT/'build/version.dll',out/'payload/version.dll')
    shutil.copyfile(core,out/'payload'/core.name)
    loader,core_id=compile_setup(out,revision)
    # Local test receipt only. A release still requires the signed update manifest.
    proof=ROOT/'build'/f'candidate-r{revision}.txt'
    proof.parent.mkdir(exist_ok=True)
    proof.write_text('HEA2\n'+str(revision)+'\n'+loader+'\n'+core_id+'\n'+'-\n'*6,encoding='ascii')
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
