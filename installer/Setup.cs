using System;
using System.IO;
using System.Diagnostics;
using System.Security.Cryptography;
using System.Linq;
using System.Collections.Generic;
using System.Threading;

static partial class Setup {
    static string pkg=AppDomain.CurrentDomain.BaseDirectory, root;
    static string At(string f){return Path.Combine(root,f);}
    static void Need(bool ok,string msg){if(!ok)throw new IOException(msg);}
    static void Check(string path){
        for(string p=Path.GetFullPath(path);p!=null;p=Path.GetDirectoryName(p)){
            try{Need((File.GetAttributes(p)&FileAttributes.ReparsePoint)==0,"不支持链接路径："+p);}
            catch(FileNotFoundException){}catch(DirectoryNotFoundException){}
        }
    }
    static string Hash(string path){
        Check(path);
        if(!File.Exists(path))return "-";
        using(var sha=SHA256.Create())using(var f=File.OpenRead(path))
            return BitConverter.ToString(sha.ComputeHash(f)).Replace("-","");
    }
    static void Stopped(){
        foreach(var p in new[]{"hoi4","dowser","Paradox Launcher","bootstrapper-v2"})
            Need(Process.GetProcessesByName(p).Length==0,"请完全退出游戏和启动器："+p);
    }
    static void ValidateGame(bool remove){
        string exe=At("hoi4.exe");Check(exe);
        using(var f=new BinaryReader(File.OpenRead(exe))){
            Need(f.ReadUInt16()==0x5a4d,"请选择包含 hoi4.exe 的目录");
            f.BaseStream.Position=60;f.BaseStream.Position=f.ReadUInt32();
            Need(f.ReadUInt32()==0x4550 && f.ReadUInt16()==0x8664,"需要 Windows x64");
            f.ReadUInt16();
            Need(remove||f.ReadUInt32()==0x6b201de4,"未验证此游戏版本，请等待新版组件");
        }
    }
    // Only these exact locations may be displaced. Never move a plugin by wildcard.
    static readonly string[] slots={"version.dll",@"plugins\hoi4_perf_accel.dll",
        @"plugins\hoi4_perf_accel.ini","hoi4_perf_accel.dll","hoi4mt.dll",@"plugins\hoi4mt.dll"};
    static string Saved(string entry,int index){
        var parts=entry.Split(':'); Guid id;
        Need(parts.Length==2&&Guid.TryParseExact(parts[0],"N",out id),"备份记录异常");
        string path=At(".hea-"+parts[0]+@"\"+index+".bak");
        Need(parts[1].Length==64&&Hash(path)==parts[1],"备份缺失或损坏，未执行替换："+path);
        return path;
    }
    static int Run(string action,string dir){
        bool remove=action=="remove",scan=action=="check";
        Need(scan||remove||action=="disable"||action=="daily"||action=="install"||action=="update","参数：install / update / check / remove");
        root=Path.GetFullPath(dir);
        Console.WriteLine("HOI4 引擎加速与综合修复 v1.0.3 • 安装器 "+number+"\n"+root);
        if(action=="disable"){
            if(!Authorized()){Console.WriteLine("该目录未授权自动更新。");return 0;}
            Console.Write("输入 YES 取消自动更新：");
            if(Console.ReadLine()!="YES")return 1;
            Disable();return 0;
        }
        bool daily=action=="daily";
        if(daily)Need(channel&&Authorized(),"未授权自动更新");
        ValidateGame(remove);
        string plugins=At("plugins"); Check(plugins);
        int count=slots.Length;
        var files=slots.Select(At).Concat(new[]{At(".engine-accelerator.rc")}).ToArray();
        var old=files.Select(Hash).ToArray();
        var backups=Enumerable.Repeat("-",count).ToArray();
        var previous=Enumerable.Repeat("-",count).ToArray();
        int installed=0;
        bool managed=old[count]!="-";
        if(managed){
            var state=File.ReadAllLines(files[count]);
            Need(((state.Length==4&&state[0]=="HEA1")||(state.Length==4+count&&state[0]=="HEA2"))&&
                int.TryParse(state[1],out installed)&&installed>0,"安装记录异常");
            previous[0]=state[2]; previous[1]=state[3];
            if(state[0]=="HEA2")Array.Copy(state,4,backups,0,count);
            Console.WriteLine("已安装："+installed);
        }else if(remove){
            if(Authorized())return Run("disable",dir);
            Console.WriteLine("没有本程序管理的安装。");return 0;
        }
        Need((!daily&&action!="update")||managed,"未找到已管理的安装，请先运行自动安装。");
        var affected=new List<string>();
        var restore=new string[count];
        bool repair=false;
        string tx=Guid.NewGuid().ToString("N"),work=At(".hea-"+tx);
        for(int i=0;i<count;i++){
            if(backups[i]!="-")restore[i]=Saved(backups[i],i);
            if(old[i]==previous[i])continue;
            if(i==2&&managed&&old[1]==previous[1]&&!remove)continue;
            if(remove){
                // An unrelated file created later is not ours to remove.
                Need(i>=2&&restore[i]==null,"文件已改变，不能覆盖后装版本："+files[i]);
                continue;
            }
            repair=true;
            if(old[i]=="-")continue;
            affected.Add(slots[i]);
            backups[i]=tx+":"+old[i];
        }
        Func<string[]> others=()=>Directory.Exists(plugins)?
            Directory.GetFiles(plugins,"*.dll").Except(files,StringComparer.OrdinalIgnoreCase)
                .OrderBy(p=>p,StringComparer.OrdinalIgnoreCase).ToArray():new string[0];
        var extra=others();
        if(extra.Length!=0)Console.WriteLine("其他插件未判定为冲突，不修改："+String.Join("；",extra));
        if(File.Exists(At("hoi4mt.toml")))Console.WriteLine("检测到 HOI4-MT 配置，将保留原配置文件。");
        if(daily){
            Need(!repair&&extra.Length==0,"检测到第三方文件或安装变化，请手动检查冲突。");
        }
        if(daily||(action=="update"&&channel&&installed>=number)){
            try{if(!Download(installed))return 0;}
            catch(System.Net.WebException){
                throw new IOException("暂时无法获取新版，当前安装未更改。请稍后重试，或从新版完整安装包运行更新.bat。");
            }
        }
        string[] src={Path.Combine(pkg,"payload","version.dll"),Path.Combine(pkg,"payload","hoi4_perf_accel.dll")};
        if(!remove){
            if(affected.Count!=0){
                Console.WriteLine("【冲突警告】本组件优先。确认安装将备份并替换或停用以下文件：\n  "+
                    String.Join("\n  ",affected)+"\n原加载器、HOI4-MT 或依赖这些文件的其他插件可能部分或完全失效。卸载时将尝试恢复备份。");
            }
            Need(Hash(src[0])==loader&&Hash(src[1])==core,"安装包不完整或校验失败");
            if(scan){Console.WriteLine("检查结束，未写入。");return affected.Count==0?0:2;}
            Need(installed<number||(installed==number&&previous[0]==loader&&previous[1]==core),"拒绝降级或同版本替换");
            if(installed==number&&!repair){Console.WriteLine("已经是此版本。");return 0;}
        }
        Stopped();
        bool keepLoader=remove&&extra.Length!=0&&restore[0]==null;
        if(remove){
            Console.WriteLine("卸载本组件。"+(keepLoader?"将保留共享加载器。":""));
            for(int i=0;i<count;i++)if(restore[i]!=null)Console.WriteLine("恢复："+slots[i]);
        }else Console.WriteLine("引擎加速与综合修复，目标版本："+number+"。");
        if(!daily){
        Console.Write("输入 YES 确认，其他输入取消：");
        if(Console.ReadLine()!="YES"){Console.WriteLine("已取消");return 1;}
        }
        Stopped();ValidateGame(remove);
        if(daily)Need(Authorized(),"授权已撤销");
        if(remove)Disable();
        Need(files.Select(Hash).SequenceEqual(old)&&others().SequenceEqual(extra),"确认期间文件发生变化，请重试");
        Directory.CreateDirectory(work);
        var undo=new Stack<Action>();
        try{
            if(!remove&&!Directory.Exists(plugins)){
                Directory.CreateDirectory(plugins);undo.Push(()=>Directory.Delete(plugins,false));
            }
            var next=Enumerable.Range(0,count+1).Select(i=>Path.Combine(work,i+".new")).ToArray();
            var expected=Enumerable.Repeat("-",count+1).ToArray();
            if(!remove){
                expected[0]=loader;expected[1]=core;
                for(int i=0;i<2;i++)File.Copy(src[i],next[i]);
                File.WriteAllLines(next[count],new[]{"HEA2",number.ToString(),loader,core}.Concat(backups));
                expected[count]=Hash(next[count]);
            }else for(int i=0;i<count;i++)if(restore[i]!=null){
                File.Copy(restore[i],next[i]);expected[i]=backups[i].Split(':')[1];
            }
            for(int i=0;i<=count;i++){
                if(i==2&&managed&&old[1]==previous[1]&&!remove)continue;
                if(remove&&((i==0&&keepLoader)||(i>=2&&i<count&&restore[i]==null)))continue;
                string dest=files[i], backup=Path.Combine(work,i+".bak");
                Need(Hash(next[i])==expected[i]&&Hash(dest)==old[i],"暂存校验失败或文件已改变："+dest);
                if(old[i]!="-"){
                    File.Move(dest,backup);undo.Push(()=>File.Move(backup,dest));
                    Need(Hash(backup)==old[i],"备份校验失败："+backup);
                }
                if(expected[i]!="-"){
                    string stage=next[i];File.Move(stage,dest);undo.Push(()=>File.Move(dest,stage));
                }
                Need(Hash(dest)==expected[i],"写入校验失败："+dest);
            }
        }catch{
            Console.WriteLine("操作失败，回退中。备份目录："+work);
            var errors=new List<Exception>();
            while(undo.Count!=0)try{undo.Pop()();}catch(Exception e){errors.Add(e);}
            if(errors.Count!=0)throw new AggregateException("回退未完成，请保留备份并检查文件。",errors);
            throw;
        }
        if(affected.Count!=0)Console.WriteLine("已由本组件接管，原文件已备份："+String.Join("；",affected));
        if(remove)Console.WriteLine("卸载成功。");
        else if(action=="update"||daily)Console.WriteLine("更新成功！下次启动游戏时将自动加载新版本。");
        else {
            Console.WriteLine("安装成功！\n感谢使用 HOI4 引擎加速与综合修复。");
            Console.WriteLine("插件将在下次启动游戏时自动加载。");
        }
        return 0;
    }

    // QQ / direct downloads are not necessarily inside the Steam library.
    static string FindGame(){
        string local=Path.GetFullPath(Path.Combine(pkg,@"..\..\..\..\common\Hearts of Iron IV"));
        if(File.Exists(Path.Combine(local,"hoi4.exe")))return local;
        try{
            string steam=Microsoft.Win32.Registry.GetValue(@"HKEY_CURRENT_USER\Software\Valve\Steam","SteamPath",null) as string;
            if(String.IsNullOrWhiteSpace(steam))return local;
            var libraries=new List<string>{steam};
            string vdf=Path.Combine(steam,@"steamapps\libraryfolders.vdf");
            if(File.Exists(vdf))foreach(string line in File.ReadLines(vdf)){
                string[] parts=line.Split('"');
                if(parts.Length==5&&parts[1]=="path")libraries.Add(parts[3].Replace(@"\\",@"\"));
            }
            var games=libraries.Where(x=>x.Length>=3&&x[1]==':'&&(x[2]=='\\'||x[2]=='/'))
                .Select(x=>Path.GetFullPath(Path.Combine(x,@"steamapps\common\Hearts of Iron IV")))
                .Where(x=>File.Exists(Path.Combine(x,"hoi4.exe"))).Distinct(StringComparer.OrdinalIgnoreCase).ToArray();
            if(games.Length==1)return games[0];
        }catch(IOException){}catch(UnauthorizedAccessException){}catch(ArgumentException){}
         catch(NotSupportedException){}catch(System.Security.SecurityException){}
        return local;
    }
    static int Main(string[] args){
        try{
            using(var gate=new Mutex(false,"Local\\HEAPlayerSetup")){
                Need(gate.WaitOne(0),"另一个安装程序正在运行");
                string op=args.Length==0?"check":args[0];
                if(op=="daily"){
                    Check(consent);Need(File.Exists(consent),"无授权");
                    var log=Path.Combine(home,"last-update.log");Check(log);
                    var writer=new StreamWriter(log,false,System.Text.Encoding.UTF8){AutoFlush=true};
                    Console.SetOut(writer);Console.SetError(writer);Console.WriteLine(DateTime.Now);
                    return Run(op,File.ReadAllText(consent));
                }
                string dir=args.Length>1?args[1]:(op=="disable"?pkg:FindGame());
                if(op=="disable"&&File.Exists(consent))dir=File.ReadAllText(consent);
                if(op!="disable"&&!File.Exists(Path.Combine(dir,"hoi4.exe"))){
                    Console.Write("请输入包含 hoi4.exe 的游戏目录：");dir=(Console.ReadLine()??"").Trim().Trim('"');
                    Need(dir.Length>0,"未指定游戏目录");
                }
                if(op!="optin")return Run(op,dir);
                Need(channel,"内测包没有绑定 GitHub 仓库及签名公钥。请运行自动安装，不会创建任务。");
                int result=Run("install",dir);if(result!=0)return result;
                Console.WriteLine("已安装。是否授权当前用户每日检查 GitHub "+Channel.Repo+" 的签名更新？");
                Console.Write("创建计划任务并自动更新两个 DLL。输入 AUTO 授权，其他输入仅保留安装：");
                if(Console.ReadLine()=="AUTO"){
                    try{Enable();}
                    catch(Exception e){Console.Error.WriteLine("安装已完成，但自动更新设置失败。可使用更新.bat 手动更新。"+e.Message);return 3;}
                }else Console.WriteLine("未新增授权。");
                return 0;
            }
        }catch(Exception e){Console.Error.WriteLine(e.Message);return 3;}
        finally{Clean();}
    }
}
