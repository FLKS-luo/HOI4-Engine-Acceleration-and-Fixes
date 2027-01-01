"""Build the local-only Workshop helper, then pin that exact executable in the player."""
import hashlib, json, os, re, subprocess, sys
from pathlib import Path
from package import STAMP, SIZE

src = Path(__file__).resolve().parent
out = Path(sys.argv[1]).resolve()
out.mkdir(parents=True, exist_ok=True)
fx = Path(os.environ["SystemRoot"]) / "Microsoft.NET/Framework64/v4.0.30319"
sdks = subprocess.check_output(["dotnet", "--list-sdks"], text=True)
paths = re.findall(r"^(\d+\.\d+\.\d+) \[(.+)\]$", sdks, re.M)
version, base = max(paths, key=lambda v: tuple(map(int, v[0].split("."))))
compiler = Path(base) / version / "Roslyn/bincore/csc.dll"
public = json.loads((src/"channel.json").read_text("utf-8-sig"))["publicKey"]
(out/"Trust.cs").write_text(
    'static class Trust { public const string Public='+json.dumps(public)+
    '; public const string Stamp="'+STAMP+'"; public const uint Size=0x'+SIZE+'; }\n', encoding="ascii")
exe = out / "HEAF.ExitSync.exe"
subprocess.run(["dotnet","exec",str(compiler),"/nologo","/noconfig","/nostdlib+",
    "/deterministic+","/platform:x64","/target:winexe","/optimize+",
    *["/r:"+str(fx/n) for n in ("mscorlib.dll","System.dll","System.Core.dll")],
    "/out:"+exe.name,str(src/"ExitSync.cs"),"Trust.cs"], cwd=out,check=True)
pin = hashlib.sha256(exe.read_bytes()).hexdigest().upper()
(out/"sync_pin.h").write_text('#define HEAF_EXIT_PIN "'+pin+'"\n', encoding="ascii")
