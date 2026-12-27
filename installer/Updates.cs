using System;
using System.IO;
using System.Net;
using System.Text;
using System.Security.Cryptography;
using System.Security.Principal;
using System.Text.RegularExpressions;
using System.Linq;

[assembly: System.Runtime.Versioning.TargetFramework(".NETFramework,Version=v4.8")]
static partial class Setup {
#if FIXTURE
    static string home=Path.Combine(pkg,"home");
#else
    static string home=Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData),"HOI4 Engine Accelerator");
#endif
    static string tool=Path.Combine(home,"Updater.exe"), consent=Path.Combine(home,"game.txt");
    static string job="HOI4 Engine Accelerator - "+WindowsIdentity.GetCurrent().User.Value;
    static bool channel {get{return Channel.Repo.Length>0&&Channel.Key.Length>0;}}

    static int number=Build.Number;
    static string loader=Build.Loader, core=Build.Core;
    static string stage;
    static byte[] Fetch(string asset,int limit) {
#if FIXTURE
        return Fixture.Read(asset,limit);
#else
        ServicePointManager.SecurityProtocol=SecurityProtocolType.SystemDefault;
        var req=(HttpWebRequest)WebRequest.Create("https://github.com/"+Channel.Repo+"/releases/latest/download/"+asset);
        req.Timeout=30000;req.ReadWriteTimeout=30000;req.UserAgent="HOI4EngineAccelerator/1";
        using(var response=(HttpWebResponse)req.GetResponse()){
            Need(response.ResponseUri.Scheme=="https"&&response.StatusCode==HttpStatusCode.OK,"无法获取发行文件");
            using(var stream=response.GetResponseStream())using(var buf=new MemoryStream()){
                byte[] block=new byte[65536];int n;
                while((n=stream.Read(block,0,block.Length))>0){
                    Need(buf.Length+n<=limit,"发行文件超出限制");
                    buf.Write(block,0,n);
                }
                return buf.ToArray();
            }
        }
#endif
    }
    // The signed message carries no commands, URLs or paths. Only these two DLLs may change.
    static bool Download(int installed){
        Stopped();
        var manifest=Fetch("hea.txt",2048);
        var sig=Fetch("hea.sig",1024);
        using(var rsa=new RSACryptoServiceProvider(new CspParameters(24))){
            rsa.PersistKeyInCsp=false;
            rsa.FromXmlString(Channel.Key);

            Need(rsa.KeySize>=3072&&rsa.VerifyData(manifest,"SHA256",sig),"签名无效，保留原版。");
        }
        var fields=Encoding.ASCII.GetString(manifest).Split('|');
        int next=0;
        Need(fields.Length==5&&fields[0]=="HEA1"&&fields[1]=="6B201DE4"&&
             int.TryParse(fields[2],out next)&&next>0&&
             fields.Skip(3).All(x=>Regex.IsMatch(x,@"\A[A-F0-9]{64}\z")),"清单或游戏版本不匹配");
        if(next<=installed){Console.WriteLine("未发现较新版本。");return false;}
        stage=Path.Combine(Path.GetTempPath(),"hea-"+Guid.NewGuid().ToString("N"));
        Check(stage);Directory.CreateDirectory(Path.Combine(stage,"payload"));
        for(int i=0;i<2;i++){
            string name=Path.GetFileName(slots[i]),file=Path.Combine(stage,"payload",name);
            using(var output=new FileStream(file,FileMode.CreateNew,FileAccess.Write)){
                var bytes=Fetch(name,64*1024*1024);output.Write(bytes,0,bytes.Length);
            }
            Need(Hash(file)==fields[i+3],"发行文件与签名清单不一致。");
        }
        pkg=stage;number=next;loader=fields[3];core=fields[4];
        Console.WriteLine("已验证发行版本 "+number);return true;
    }
    static void Clean(){
        if(stage==null)return;
        try{
            Check(stage);
            for(int i=0;i<2;i++)File.Delete(Path.Combine(stage,"payload",Path.GetFileName(slots[i])));
            Directory.Delete(Path.Combine(stage,"payload"));Directory.Delete(stage);
        }catch(Exception e){Console.Error.WriteLine("临时文件未清理："+e.Message);}
    }
    static bool Authorized(){
        Check(consent);
        return File.Exists(consent)&&String.Equals(File.ReadAllText(consent),root,StringComparison.OrdinalIgnoreCase);
    }
    static void Task(bool enable){
#if FIXTURE
        Fixture.Task(enable);
#else
        dynamic scheduler=Activator.CreateInstance(Type.GetTypeFromProgID("Schedule.Service",true));
        scheduler.Connect();
        dynamic folder=scheduler.GetFolder(@"\");
        if(!enable){
            try{folder.DeleteTask(job,0);}
            catch(FileNotFoundException){}
            catch(System.Runtime.InteropServices.COMException ex){if((uint)ex.ErrorCode!=0x80070002u)throw;}
            return;
        }
        dynamic def=scheduler.NewTask(0);
        def.RegistrationInfo.Description="由玩家授权，每日检查钢铁雄心 IV 加速组件更新。通过取消自动更新或卸载移除。";
        def.Settings.StartWhenAvailable=true;
        def.Settings.ExecutionTimeLimit="PT5M";
        def.Settings.MultipleInstances=2;
        def.Principal.RunLevel=0;
        def.Principal.LogonType=3;
        dynamic trigger=def.Triggers.Create(2);
        trigger.StartBoundary=DateTime.Now.AddMinutes(10).ToString("yyyy-MM-ddTHH:mm:ss",System.Globalization.CultureInfo.InvariantCulture);
        trigger.DaysInterval=(short)1;
        dynamic action=def.Actions.Create(0);
        action.Path=tool;action.Arguments="daily";
        folder.RegisterTaskDefinition(job,def,6,WindowsIdentity.GetCurrent().Name,null,3,null);
#endif
    }
    static void Disable(){
        if(!Authorized())return;
        File.Move(consent,consent+".off");
        try{Task(false);}
        catch{File.Move(consent+".off",consent);throw;}
        File.Delete(consent+".off");Check(tool);File.Delete(tool);
        Console.WriteLine("已撤销自动更新并移除计划任务。");
    }
    static void Enable(){
        Need(channel,"尚未配置发行仓库及公钥。");
        Check(home);Directory.CreateDirectory(home);
        Need(!File.Exists(consent)||Authorized(),"已有另一游戏目录授权，请先在那里取消。");
        Disable();
        Check(tool);
        File.Copy(System.Reflection.Assembly.GetExecutingAssembly().Location,tool,false);
        try{
            File.WriteAllText(consent,root);
            Task(true);
        }catch{File.Delete(consent);File.Delete(tool);throw;}
        Console.WriteLine("已授权当前用户每日检查："+Channel.Repo);
    }
}
