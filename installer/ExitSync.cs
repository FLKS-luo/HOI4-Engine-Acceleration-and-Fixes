// HEAF Workshop opt-in: local files only. No scheduler, network, launcher or script execution.
using System;
using System.Diagnostics;
using System.IO;
using System.Linq;
using System.Security.Cryptography;
using System.Text;
using System.Text.RegularExpressions;
using System.Threading;

static class ExitSync {
    const string Helper="HEAF.ExitSync.exe", Record=".engine-accelerator.rc";
    const string Item="3866234882";
    static readonly string Home=AppDomain.CurrentDomain.BaseDirectory.TrimEnd('\\');
    static readonly string Root=Path.GetDirectoryName(Home);
    static readonly string[] Names={"version.dll",@"plugins\hoi4_perf_accel.dll",Record};
    static readonly string[] Backup={"version.dll.bak","hoi4_perf_accel.dll.bak","state.bak"};
    static string At(string name){ return Path.Combine(Root,name); }
    static string Local(string name){ return Path.Combine(Home,name); }
    static void Require(bool ok,string code){ if(!ok) throw new InvalidDataException(code); }
    static void Plain(string path){
        for(string p=Path.GetFullPath(path);p!=null;p=Path.GetDirectoryName(p)){
            try {Require((File.GetAttributes(p)&FileAttributes.ReparsePoint)==0,"linked-path");}
            catch(FileNotFoundException){}catch(DirectoryNotFoundException){}
        }
    }
    static byte[] Read(string path,int max){
        Plain(path);
        using(var f=File.OpenRead(path)){
            Require(f.Length>0 && f.Length<=max,"invalid-file-size");
            using(var r=new BinaryReader(f)){
                var bytes=r.ReadBytes((int)f.Length);
                Require(bytes.Length==f.Length,"short-read");
                return bytes;
            }
        }
    }
    static string Digest(string path){
        Plain(path);
        using(var h=SHA256.Create())using(var f=File.OpenRead(path))
            return BitConverter.ToString(h.ComputeHash(f)).Replace("-","");
    }
    static string[] Receipt(string file){
        var a=Encoding.ASCII.GetString(Read(file,1024)).Replace("\r\n","\n").TrimEnd('\n').Split('\n');
        Require(a.Length==10 && a[0]=="HEA2" && Regex.IsMatch(a[1],@"\A[1-9][0-9]{0,7}\z") &&
                a.Skip(2).Take(2).All(v=>Regex.IsMatch(v,@"\A[A-F0-9]{64}\z")) &&
                a.Skip(4).All(v=>v=="-"),"unmanaged-install");
        return a;
    }
    static string Source(){
        var dir=new UTF8Encoding(false,true).GetString(Read(Local("consent.txt"),2048)).TrimEnd('\r','\n','\\');
        Require(Regex.IsMatch(dir,@"^[A-Za-z]:\\") && dir.IndexOfAny(new[]{'\n','\r'})<0 &&
                dir.EndsWith(@"\steamapps\workshop\content\394360\"+Item,StringComparison.OrdinalIgnoreCase) &&
                Path.GetFullPath(dir)==dir && new DriveInfo(dir.Substring(0,3)).DriveType==DriveType.Fixed,
                "invalid-workshop-path");
        var descriptor=Encoding.UTF8.GetString(Read(Path.Combine(dir,"descriptor.mod"),8192));
        var ids=descriptor.Split('\n').Select(x=>x.Trim()).Where(x=>x.StartsWith("remote_file_id")).ToArray();
        Require(ids.Length==1 && ids[0]=="remote_file_id=\""+Item+"\"","wrong-workshop-item");
        return dir;
    }
    static string[] Signed(string dir) {
        var raw=Read(Path.Combine(dir,"hea.txt"),2048);
        var sig=Read(Path.Combine(dir,"hea.sig"),1024);
        using(var rsa=new RSACryptoServiceProvider(new CspParameters(24))){
            rsa.PersistKeyInCsp=false;
            rsa.FromXmlString(Trust.Public);
            Require(rsa.KeySize>=3072 && rsa.VerifyData(raw,"SHA256",sig),"invalid-signature");
        }
        var record=Receipt(Path.Combine(dir,"revision.txt"));
        Require(Encoding.ASCII.GetString(raw)=="HEA1|"+Trust.Stamp+"|"+String.Join("|",record.Skip(1).Take(3)),
                "manifest-mismatch");
        Require(Digest(Local(Helper))==Digest(Path.Combine(dir,Helper)),"helper-changed-use-menu");
        return record;
    }
    static void CheckGame(){
        var file=At("hoi4.exe"); Plain(file);
        using(var b=new BinaryReader(File.OpenRead(file))){
            Require(b.ReadUInt16()==0x5a4d,"invalid-game");
            b.BaseStream.Position=60;
            long nt=b.ReadUInt32();
            b.BaseStream.Position=nt;
            Require(b.ReadUInt32()==0x4550 && b.ReadUInt16()==0x8664,"invalid-game");
            b.ReadUInt16();
            Require(b.ReadUInt32()==Convert.ToUInt32(Trust.Stamp,16),"game-build-changed");
            b.BaseStream.Position=nt+24;
            Require(b.ReadUInt16()==0x20b,"invalid-game");
            b.BaseStream.Position=nt+80;
            Require(b.ReadUInt32()==Trust.Size,"image-changed");
        }
        string old=Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData),
                                @"HOI4 Engine Accelerator\game.txt");
        if(File.Exists(old)) Require(!String.Equals(Path.GetFullPath(File.ReadAllText(old).Trim()).TrimEnd('\\'),
                                                     Root,StringComparison.OrdinalIgnoreCase),"other-updater");
        Plain(At("plugins"));
        Require(!File.Exists(At("hoi4mt.dll")) && !File.Exists(At("hoi4_perf_accel.dll")) &&
          !Directory.GetFiles(At("plugins"),"*.dll").Any(x=>!String.Equals(x,At(Names[1]),StringComparison.OrdinalIgnoreCase)),
          "other-plugin");
    }
    static bool Busy(params string[] names){
        bool found=false;
        foreach(string name in names)foreach(var p in Process.GetProcessesByName(name))using(p) found=true;
        return found;
    }
    static void Stopped(){
        Require(!Busy("hoi4","dowser","Paradox Launcher","bootstrapper-v2"),"game-or-launcher-busy");
    }
    static void Installed(string[] old){
        Require(Receipt(At(Record)).SequenceEqual(old),"installation-changed");
        for(int i=0;i<2;i++) Require(Digest(At(Names[i]))==old[i+2],"installed-files-modified");
    }
    static void Apply(string dir,string[] old,string[] next){
        // Keep the authorizing record locked while committing. Revocation while
        // waiting must abort; the package is independently revalidated after wait.
        Plain(Local("consent.txt"));
        using(var authorization=File.OpenRead(Local("consent.txt"))){
            Require(Source()==dir && Signed(dir).SequenceEqual(next),"source-changed");
            CheckGame(); Installed(old); Stopped();
            string txn=At(".heaf-offline-txn");
            string backup=At(".heaf-backup-sync-r"+old[1]+"-"+Guid.NewGuid().ToString("N"));
            string prep=Local("pending-"+Guid.NewGuid().ToString("N"));
            Plain(txn);
            Require(!Directory.Exists(txn)&&!File.Exists(txn),"unfinished-transaction");
            Directory.CreateDirectory(prep);
            try{
                for(int i=0;i<2;i++){
                    string file=Path.Combine(dir,"HEAF",Names[i]);
                    Plain(file);
                    string to=Path.Combine(prep,"new"+i);
                    File.Copy(file,to);
                    Require(Digest(to)==next[2+i],"invalid-payload");
                }
                File.WriteAllLines(Path.Combine(prep,"new2"),next,Encoding.ASCII);
                Directory.Move(prep,txn); // atomic exclusion with the manual menu
            } finally {
                if(Directory.Exists(prep)){
                    for(int i=0;i<3;i++)File.Delete(Path.Combine(prep,"new"+i));
                    Directory.Delete(prep);
                }
            }
            int away=0,live=0;
            int[] order={1,2,0}; // never expose a new loader before its core and receipt
            try {
                Installed(old);CheckGame();Stopped();
                for(;away<3;away++)File.Move(At(Names[away]),Path.Combine(txn,Backup[away]));
                Stopped();
                for(;live<3;live++){
                    int i=order[live];
                    File.Move(Path.Combine(txn,"new"+i),At(Names[i]));
                }
                Installed(next);
                Directory.Move(txn,backup);
            }catch{
                // Restore only our own displacements. Never overwrite a foreign file.
                try{
                    while(live>0){
                        int i=order[--live];
                        File.Move(At(Names[i]),Path.Combine(txn,"new"+i));
                    }
                    while(away>0){
                        int i=--away;
                        File.Move(Path.Combine(txn,Backup[i]),At(Names[i]));
                    }
                    Installed(old);
                    Directory.Move(txn,backup);
                }catch{ throw new InvalidDataException("recovery-needed-keep-transaction"); }
                throw;
            }
        }
    }
    static int Report(string message,int code){
        try{
            string path=Local("status.txt");
            Plain(path);
            string temp=Local("result-"+Guid.NewGuid().ToString("N"));
            File.WriteAllText(temp,DateTime.Now.ToString("s")+" "+message+"\r\n",Encoding.ASCII);
            if(File.Exists(path)) File.Replace(temp,path,null); else File.Move(temp,path);
        }catch{}
        return code;
    }
    static int Main(string[] args){
        int pid;
        if(args.Length!=2 || args[0]!="--wait" || !Int32.TryParse(args[1],out pid)|| pid<=0 ||
           !String.Equals(Path.GetFileName(Home),"HEAF.ExitSync",StringComparison.OrdinalIgnoreCase))return 2;
        try{
            Plain(Home);
            if(!File.Exists(Local("consent.txt")))return 1;
            string dir=Source();
            var old=Receipt(At(Record));
            var local=Receipt(Path.Combine(dir,"revision.txt"));
            int n=Int32.Parse(local[1]),installed=Int32.Parse(old[1]);
            if(n<installed)return Report("older-package-ignored",1);
            if(n==installed)return local.SequenceEqual(old)?0:Report("different-build-same-revision",2);
            var next=Signed(dir);
            Require(local.SequenceEqual(next),"package-changed");
            CheckGame();Installed(old);
            Report("waiting-for-exit r"+installed+" -> r"+n,0);
            Process owner=null;
            try{ owner=Process.GetProcessById(pid); }catch(ArgumentException){}
            if(owner!=null)using(owner){
                while(!owner.WaitForExit(1000)){
                    if(!File.Exists(Local("consent.txt")))return Report("opt-out",1);
                }
            }
            // A quick relaunch cancels rather than waiting through a second session.
            for(int i=0;i<120 && Busy("dowser","Paradox Launcher","bootstrapper-v2");i++){
                if(Busy("hoi4") || !File.Exists(Local("consent.txt")))return Report("deferred",1);
                Thread.Sleep(1000);
            }
            Stopped();
            Apply(dir,old,next);
            return Report("updated r"+installed+" -> r"+n,0);
        }catch(InvalidDataException e){return Report("stopped "+e.Message,2);}
        catch(Exception e){return Report("stopped "+e.GetType().Name,2);}
    }
}
