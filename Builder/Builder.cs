// StS3D offline builder for Windows. No admin rights, downloads or Steam credentials.
using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.Drawing;

using System.Globalization;
using System.IO;
using System.IO.Compression;
using System.Reflection;
using System.Runtime.InteropServices;
using System.Security.Cryptography;
using System.Text;
using System.Text.RegularExpressions;
using System.Threading;
using System.Threading.Tasks;
using System.Windows.Forms;
using Microsoft.Win32;

namespace StS3D {
static class Steam {
    internal const string Jar = "desktop-1.0.jar";
    internal const string Java = @"jre\bin\java.exe";
    internal const string FileName = "StS3D-1.0.4.cia";
    internal static string Folder(string value) {
        string path = Path.GetFullPath(value.Trim('"'));
        return File.Exists(path) ? Path.GetDirectoryName(path) : path;
    }
    internal static bool Valid(string dir) {
        return !String.IsNullOrEmpty(dir) && File.Exists(Path.Combine(dir,Jar)) && File.Exists(Path.Combine(dir,Java));
    }
    static void Add(List<string> roots, string dir) {
        if(!String.IsNullOrWhiteSpace(dir) && !roots.Contains(dir)) roots.Add(dir);
    }
    internal static string Find() {
        var roots=new List<string>();
        foreach(string key in new[]{@"HKEY_CURRENT_USER\Software\Valve\Steam",@"HKEY_LOCAL_MACHINE\SOFTWARE\WOW6432Node\Valve\Steam",@"HKEY_LOCAL_MACHINE\SOFTWARE\Valve\Steam"}) {
            try { Add(roots,Registry.GetValue(key,key.Contains("CURRENT_USER")?"SteamPath":"InstallPath",null) as string); } catch {}
        }
        Add(roots,Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.ProgramFilesX86),"Steam"));
        foreach(var drive in DriveInfo.GetDrives()) {
            try {
                if(drive.DriveType!=DriveType.Fixed || !drive.IsReady)continue;
                Add(roots,Path.Combine(drive.Name,"Steam"));
                Add(roots,Path.Combine(drive.Name,"SteamLibrary"));
            } catch {}
        }
        var libs=new List<string>();
        foreach(var root in roots) {
            Add(libs,root);
            try {
                var vdf=File.ReadAllText(Path.Combine(root,@"steamapps\libraryfolders.vdf"));
                foreach(Match m in Regex.Matches(vdf,"\"(?:path|[0-9]+)\"\\s*\"([^\"]+)\"",RegexOptions.IgnoreCase)){
                    string s=m.Groups[1].Value.Replace(@"\\",@"\");
                    if(Path.IsPathRooted(s))Add(libs,s);
                }
            } catch {}
        }
        foreach(var l in libs) {
            try {
                var apps=Path.Combine(l,"steamapps");
                string manifest=Path.Combine(apps,"appmanifest_646570.acf");
                string game="SlayTheSpire";
                if(File.Exists(manifest)) {
                    var match=Regex.Match(File.ReadAllText(manifest),"\"installdir\"\\s*\"([^\"/\\\\]+)\"",RegexOptions.IgnoreCase);
                    if(match.Success)game=match.Groups[1].Value;
                }
                string dir=Path.Combine(apps,"common",game);
                if(Valid(dir))return Path.GetFullPath(dir);
            } catch {}
        }
        return "";
    }
    internal static string Unique(string path) {
        if(!File.Exists(path))return path;
        string basePath=Path.Combine(Path.GetDirectoryName(path),Path.GetFileNameWithoutExtension(path));
        string ext=Path.GetExtension(path);
        int n=2;
        while(File.Exists(basePath+" ("+n+")"+ext))n++;
        return basePath+" ("+n+")"+ext;
    }
}

// A private job keeps worker processes scoped to this build, including on cancel.
sealed class Family : IDisposable {
    [DllImport("kernel32.dll",CharSet=CharSet.Unicode)] static extern IntPtr CreateJobObject(IntPtr attr,string name);
    [DllImport("kernel32.dll")] static extern bool AssignProcessToJobObject(IntPtr job,IntPtr process);
    [DllImport("kernel32.dll")] static extern bool TerminateJobObject(IntPtr job,uint code);
    [DllImport("kernel32.dll")] static extern bool CloseHandle(IntPtr handle);
    IntPtr job=CreateJobObject(IntPtr.Zero,null);
    public void Attach(Process p) {
        if(job==IntPtr.Zero || !AssignProcessToJobObject(job,p.Handle)) {
            if(!p.HasExited)p.Kill();
            throw new Failed("process");
        }
    }
    public void Kill(){ if(job!=IntPtr.Zero)TerminateJobObject(job,1); }
    public void Dispose(){ if(job!=IntPtr.Zero){CloseHandle(job);job=IntPtr.Zero;} }
}
sealed class Failed : Exception { public Failed(string code):base(code){} }

sealed class Builder {
    readonly Action<int,string> progress;
    readonly CancellationToken token;
    internal readonly StringBuilder log=new StringBuilder();
    internal string dest;
    internal Builder(Action<int,string> p,CancellationToken t){progress=p;token=t;}
    internal static string Hash(string path) {
        using(var h=SHA256.Create())using(var f=File.OpenRead(path))
            return BitConverter.ToString(h.ComputeHash(f)).Replace("-","").ToLowerInvariant();
    }
    void Copy(string src,string output) {
        using(var input=File.OpenRead(src))using(var dest=new FileStream(output,FileMode.CreateNew,FileAccess.Write)){
            byte[] buffer=new byte[1024*1024];int size;
            while((size=input.Read(buffer,0,buffer.Length))>0) {
                token.ThrowIfCancellationRequested();
                dest.Write(buffer,0,size);
            }
        }
    }
    void Unpack(string root) {
        using(var input=Assembly.GetExecutingAssembly().GetManifestResourceStream("converter"))
        using(var archive=new ZipArchive(input,ZipArchiveMode.Read)) {
            foreach(var entry in archive.Entries) {
                token.ThrowIfCancellationRequested();
                string path=Path.GetFullPath(Path.Combine(root,entry.FullName));
                if(!path.StartsWith(root+Path.DirectorySeparatorChar,StringComparison.OrdinalIgnoreCase))throw new Failed("payload");
                Directory.CreateDirectory(Path.GetDirectoryName(path));
                using(var dst=new FileStream(path,FileMode.CreateNew,FileAccess.Write))using(var src=entry.Open())src.CopyTo(dst);
            }
        }
    }
    void Line(object sender,DataReceivedEventArgs e){
        if(e.Data==null)return;
        lock(log)log.AppendLine(e.Data);
        var m=Regex.Match(e.Data,@"^@([0-9]+)\|([a-z]+)$");
        if(m.Success) progress(Int32.Parse(m.Groups[1].Value),m.Groups[2].Value);
    }
    static void CheckSpace(string path,long min) {
        string drive=Path.GetPathRoot(path);
        if(drive.Length==3 && new DriveInfo(drive).AvailableFreeSpace<min)throw new Failed("space");
    }
    internal void Run(string src,string output) {
        if(!Steam.Valid(src))throw new Failed("missing");
        src=Path.GetFullPath(src);
        output=Path.GetFullPath(output);
        string ext=Path.GetExtension(output).ToLowerInvariant();
        if((ext!=".cia" && ext!=".3dsx")||!Directory.Exists(Path.GetDirectoryName(output))
            || output.StartsWith(src.TrimEnd('\\')+"\\",StringComparison.OrdinalIgnoreCase))throw new Failed("destination");
        CheckSpace(Path.GetTempPath(),2200L*1024*1024);
        CheckSpace(output,110L*1024*1024);
        string id=Guid.NewGuid().ToString("N");
        string root=Path.GetFullPath(Path.Combine(Path.GetTempPath(),"StS3D-"+id));
        string temp=Path.Combine(Path.GetDirectoryName(output),".sts-"+id+".part");
        if(Directory.Exists(root)||File.Exists(temp))throw new Failed("destination");
        Directory.CreateDirectory(root);
        try {
            using(File.Create(temp)){}
            File.Delete(temp);
            progress(1,"verify");
            string jar=Path.Combine(root,Steam.Jar);
            var java=Path.Combine(src,Steam.Java);
            Copy(Path.Combine(src,Steam.Jar),jar);
            if(Hash(jar)!="cfad868ac8d65a88e71a0bf096fb09f78811e553effe0787c5309a655e081673")throw new Failed("version");
            if(Hash(java)!="b4b477631cd2641763a29cfa7d051b7ea57820646c8587cb72b03552af4893e6")throw new Failed("java");
            progress(3,"tools");
            Unpack(root);
            string tools=Path.Combine(root,"tools"),app=Path.Combine(root,"app");
            var psi=new ProcessStartInfo(Path.Combine(tools,@"runtime\python.exe"),"-I -X utf8 -B -u pipeline.py convert");
            psi.UseShellExecute=false;psi.WorkingDirectory=app;psi.CreateNoWindow=true;
            psi.RedirectStandardError=true;psi.RedirectStandardOutput=true;
            psi.StandardErrorEncoding=psi.StandardOutputEncoding=Encoding.UTF8;
            psi.EnvironmentVariables["STS3D_TOOLS"]=tools;
            psi.EnvironmentVariables["STS3D_FORMAT"]=ext.Substring(1);
            psi.EnvironmentVariables["STS_STEAM_JAVA"]=java;
            psi.EnvironmentVariables["TEMP"]=psi.EnvironmentVariables["TMP"]=root;
            psi.EnvironmentVariables["PATH"]=tools+";"+Environment.SystemDirectory;
            using(var family=new Family())using(var proc=new Process()) {
                token.ThrowIfCancellationRequested();
                proc.StartInfo=psi;proc.OutputDataReceived+=Line;proc.ErrorDataReceived+=Line;
                proc.Start();family.Attach(proc);
                proc.BeginOutputReadLine();proc.BeginErrorReadLine();
                using(token.Register(family.Kill))proc.WaitForExit();
                token.ThrowIfCancellationRequested();
                if(proc.ExitCode!=0)throw new Failed("process");
            }
            string result=Path.Combine(app,@"build\result"+ext);
            string digest=File.ReadAllText(Path.Combine(app,@"build\result.sha256")).Trim();
            if(Hash(result)!=digest)throw new Failed("mismatch");
            progress(99,"copy");
            Copy(result,temp);
            if(Hash(temp)!=digest)throw new Failed("mismatch");
            token.ThrowIfCancellationRequested();
            dest=Steam.Unique(output);
            File.Move(temp,dest);
            progress(100,"done");
        } finally {
            try { if(File.Exists(temp))File.Delete(temp); } catch {}
            for(int i=0;i<6;i++)try {
                if(Directory.Exists(root))Directory.Delete(root,true);
                break;
            } catch(IOException){ Thread.Sleep(250); } catch(UnauthorizedAccessException){ Thread.Sleep(250); }
        }
    }
}

static class Words {
    internal static bool ru=CultureInfo.CurrentUICulture.TwoLetterISOLanguageName=="ru";
    internal static string T(string a,string b){return ru?a:b;}
    internal static string Message(string code) {
        switch(code){
        case "missing":return T("Выберите папку SlayTheSpire с desktop-1.0.jar и папкой jre.","Select the SlayTheSpire folder containing desktop-1.0.jar and jre.");
        case "version":return T("Архив игры отличается от поддерживаемой версии. В Steam выберите обычную ветку и проверьте целостность файлов. Сохраните моды отдельно.","Unsupported game archive. Use the standard Windows Steam branch and verify game files after backing up any mods.");
        case "java":return T("Версия Java в папке игры отличается. Проверьте файлы игры в Steam.","The bundled Java runtime differs. Verify game files in Steam.");
        case "destination":return T("Выберите доступную папку вне каталога игры.","Choose a writable folder outside the game installation.");
        case "space":return T("Нужно 2,2 ГБ свободного места для сборки и 110 МБ для результата.","Free 2.2 GB of temporary space and 110 MB for the output.");
        case "verify":return T("Проверяем файлы Steam","Checking Steam files");
        case "tools":return T("Подготавливаем инструменты","Preparing tools");
        case "unpack":return T("Читаем ресурсы игры","Reading game resources");
        case "models":return T("Собираем модели персонажей","Building character models");
        case "poses":return T("Готовим анимации","Rendering animations");
        case "art":return T("Собираем карты и интерфейс","Building cards and interface");
        case "fonts":return T("Подготавливаем языки и шрифты","Preparing languages and fonts");
        case "assets":return T("Упаковываем текстуры","Packing textures");
        case "audio":return T("Конвертируем музыку и звуки","Converting music and sound");
        case "home":return T("Создаём баннер HOME Menu","Creating the HOME Menu banner");
        case "homebrew":return T("Собираем 3DSX","Building 3DSX");
        case "pack":return T("Собираем CIA","Building CIA");
        case "check":return T("Проверяем готовый файл","Verifying the result");
        case "copy":return T("Сохраняем файл","Saving the file");
        case "done":return T("Готово. Файл проверен.","Done. File verified.");
        case "cancel":return T("Сборка отменена.","Build canceled.");
        case "stopping":return T("Останавливаем сборку…","Stopping the build…");
        case "mismatch":return T("Результат не прошёл проверку. Файл не сохранён.","Verification failed. No file was saved.");
        case "access":return T("Нет доступа к папке или файлу. Выберите другую папку сохранения.","Cannot access a file or folder. Try a different output folder.");
        default:return T("Сборка остановлена. Откройте подробности ошибки.","Build failed. Open details to see the error.");
        }
    }
}

class ActionButton:Button {
    public ActionButton(){
        FlatStyle=FlatStyle.Flat;
        FlatAppearance.BorderSize=0;
        Cursor=Cursors.Hand;
        Font=new Font("Segoe UI",10,FontStyle.Bold);
        UseVisualStyleBackColor=false;
        BackColor=Color.FromArgb(45,63,78);ForeColor=Color.FromArgb(235,241,243);
    }
}
class Meter : Control {
    public int Percent;
    public Meter(){DoubleBuffered=true;}
    protected override void OnPaint(PaintEventArgs e){
        e.Graphics.Clear(Color.FromArgb(45,64,78));
        using(var b=new SolidBrush(Color.FromArgb(114,222,196)))
            e.Graphics.FillRectangle(b,0,0,Width*Percent/100,Height);
    }
}
sealed class MainWindow : Form {
    Color soft=Color.FromArgb(172,194,203),gold=Color.FromArgb(255,201,106),cyan=Color.FromArgb(123,225,201);
    Label title,sub,steamLabel,outputLabel,status,info,percent,elapsed;
    TextBox game,target;
    ActionButton browse,output,go,lang,details,cia,hbl;
    bool homebrew;
    string FormatName { get { return homebrew?"3DSX":"CIA"; } }
    void ChangeFormat(bool useHbl){
        if(busy||useHbl==homebrew)return;
        homebrew=useHbl;
        target.Text=Steam.Unique(Path.ChangeExtension(target.Text,homebrew?".3dsx":".cia"));
        ResetForm();
    }
    Meter bar=new Meter();
    bool busy,success,closeAfter;
    CancellationTokenSource cancel;
    Stopwatch clock=new Stopwatch();
    System.Windows.Forms.Timer timer=new System.Windows.Forms.Timer();
    string code="",report="";
    static string T(string a,string b){return Words.T(a,b);}
    Label Caption(int x,int y,int w,int h,float size,Color c,bool bold=false){
        Label l=new Label{Bounds=new Rectangle(x,y,w,h),Font=new Font("Segoe UI",size,bold?FontStyle.Bold:FontStyle.Regular),ForeColor=c,BackColor=Color.Transparent,AutoEllipsis=true,TextAlign=ContentAlignment.MiddleLeft};
        Controls.Add(l);return l;
    }
    TextBox Field(int y){
        var p=new Panel{Bounds=new Rectangle(32,y,462,40),BackColor=Color.FromArgb(29,45,58)};
        var f=new TextBox{Bounds=new Rectangle(11,10,438,23),ReadOnly=true,BorderStyle=BorderStyle.None,BackColor=p.BackColor,ForeColor=Color.White,Font=new Font("Segoe UI",10)};
        p.Controls.Add(f);Controls.Add(p);return f;
    }
    ActionButton Btn(int x,int y,int w,int h,EventHandler f){
        var b=new ActionButton{Bounds=new Rectangle(x,y,w,h)};
        b.Click+=f;Controls.Add(b);return b;
    }
    internal MainWindow(){
        Text="StS3D Builder  ·  1.0.4";
        AutoScaleMode=AutoScaleMode.None;
        FormBorderStyle=FormBorderStyle.FixedSingle;MaximizeBox=false;
        ClientSize=new Size(654,532);StartPosition=FormStartPosition.CenterScreen;
        BackColor=Color.FromArgb(16,27,38);DoubleBuffered=true;
        title=Caption(28,19,510,42,20,gold,true);title.Text="Slay the Spire    /    3DS";
        sub=Caption(30,63,550,24,10,soft);
        lang=Btn(552,30,70,34,(s,e)=>{Words.ru=!Words.ru;RefreshText();});
        steamLabel=Caption(29,109,570,24,10,Color.White,true);
        game=Field(139);
        browse=Btn(504,139,118,40,ChooseSource);
        outputLabel=Caption(29,194,570,24,10,Color.White,true);
        cia=Btn(32,224,284,40,(s,e)=>ChangeFormat(false));
        hbl=Btn(326,224,296,40,(s,e)=>ChangeFormat(true));
        cia.Text="CIA    /    HOME Menu";
        hbl.Text="3DSX    /    Homebrew Launcher";
        target=Field(278);
        output=Btn(504,278,118,40,ChooseDest);
        status=Caption(29,339,513,27,11,cyan,true);
        percent=Caption(546,338,78,28,11,Color.White,true);
        percent.TextAlign=ContentAlignment.MiddleRight;
        bar.Bounds=new Rectangle(32,374,590,6);Controls.Add(bar);
        info=Caption(30,387,594,45,10,soft);
        elapsed=Caption(30,447,224,51,10,soft);
        details=Btn(32,454,170,42,Details);
        go=Btn(355,446,267,56,ClickMain);
        go.Font=new Font("Segoe UI",12,FontStyle.Bold);
        AcceptButton=go;
        game.Text=Steam.Find();
        var desktop=Environment.GetFolderPath(Environment.SpecialFolder.DesktopDirectory);
        if(!Directory.Exists(desktop))desktop=AppDomain.CurrentDomain.BaseDirectory;
        target.Text=Steam.Unique(Path.Combine(desktop,Steam.FileName));
        timer.Interval=1000;timer.Tick+=(s,e)=>Elapsed();
        FormClosing+=(s,e)=>{if(busy){e.Cancel=true;if(Stop())closeAfter=true;}};
        AllowDrop=true;
        DragEnter+=(s,e)=>{if(!busy && e.Data.GetDataPresent(DataFormats.FileDrop))e.Effect=DragDropEffects.Copy;};
        DragDrop+=(s,e)=>{var paths=e.Data.GetData(DataFormats.FileDrop) as string[];if(!busy && paths!=null && paths.Length>0)SetSource(paths[0]);};
        RefreshText();
        using(Graphics g=CreateGraphics()){
            float factor=g.DpiX/96f;
            if(factor!=1)Scale(new SizeF(factor,factor));
        }
    }
    void RefreshText(){
        bool ok=Steam.Valid(game.Text);
        sub.Text=T("Сборка из вашей Steam-версии   ·   Old и New 3DS","Build from your Steam copy   ·   Old and New 3DS");
        lang.Text=T("EN","RU");
        game.AccessibleName=steamLabel.Text=T("1    Игра в Steam","1    Steam installation");
        target.AccessibleName=outputLabel.Text=T("2    Формат и место сохранения","2    Format and output file");
        cia.Enabled=hbl.Enabled=!busy;
        cia.BackColor=homebrew?Color.FromArgb(45,63,78):cyan;
        hbl.BackColor=homebrew?cyan:Color.FromArgb(45,63,78);
        cia.ForeColor=homebrew?Color.White:BackColor;
        hbl.ForeColor=homebrew?BackColor:Color.White;
        browse.Text=T("Выбрать","Browse");
        output.Text=T("Изменить","Change");
        browse.Enabled=output.Enabled=!busy;
        bool error=!busy && !success && report.Length>0;
        status.ForeColor=error||!ok?gold:cyan;
        status.Text=error?T("Не удалось собрать "+FormatName,"Build incomplete"):code!=""?Words.Message(code):ok?T("Игра найдена","Game found"):T("Укажите папку игры","Locate the game");
        info.Text=error?Words.Message(code):busy?T("Это займёт несколько минут. Можно свернуть окно.","This takes a few minutes. You can minimize this window."):
            success&&homebrew?T("Скопируйте файл .3dsx в папку /3ds/ на SD-карте и запустите через Homebrew Launcher.","Copy the .3dsx file to /3ds/ on your SD card and launch it from the Homebrew Launcher."):
            success?T("Скопируйте CIA на SD-карту и установите через FBI на вашей 3DS с CFW.","Copy the CIA to your SD card and install it with FBI on your 3DS with CFW."):
            !ok?T("В Steam откройте «Управление» → «Просмотреть локальные файлы». Перетащите сюда папку игры или desktop-1.0.jar.","In Steam go to Manage → Browse local files. Drop the game folder or desktop-1.0.jar here."):
            homebrew?T("Для Homebrew Launcher. Готовый файл .3dsx нужно скопировать в папку /3ds/ на SD-карте.","For the Homebrew Launcher. Copy the finished .3dsx file to /3ds/ on the SD card."):
            T("Для меню HOME. Готовый файл CIA нужно установить через FBI на консоли с CFW.","For the HOME Menu. Install the finished CIA with FBI on a console with CFW.");
        details.Text=T("Подробности","Details");details.Visible=error;elapsed.Visible=!error;
        go.Text=busy?T("Отменить","Cancel"):success?T("Показать в папке","Show in folder"):!ok?T("Найти игру","Locate game"):T("Собрать ","Build ")+FormatName;
        go.BackColor=busy?Color.FromArgb(52,70,83):success?cyan:gold;
        go.ForeColor=busy?Color.White:BackColor;
        go.Enabled=!busy||!cancel.IsCancellationRequested;
        percent.Text=busy||success?bar.Percent+"%":"";
        Elapsed();
    }
    void Elapsed(){
        elapsed.Text=(busy||success)?T("Время   ","Elapsed   ")+clock.Elapsed.ToString(@"hh\:mm\:ss"):T("Нужно 2,2 ГБ для сборки","2.2 GB of temporary storage");
    }
    void ResetForm(){
        code="";report="";success=false;bar.Percent=0;bar.Invalidate();RefreshText();
    }
    void SetSource(string path) {
        string dir=Steam.Folder(path);
        if(!Steam.Valid(dir)){MessageBox.Show(this,Words.Message("missing"),Text);return;}
        game.Text=dir;ResetForm();
    }
    void ChooseSource(object sender,EventArgs e){
        using(var d=new OpenFileDialog()){
            d.Title=T("Выберите desktop-1.0.jar или SlayTheSpire.exe","Select desktop-1.0.jar or SlayTheSpire.exe");
            d.Filter="Slay the Spire|desktop-1.0.jar;SlayTheSpire.exe";
            if(Directory.Exists(game.Text))d.InitialDirectory=game.Text;
            d.RestoreDirectory=true;
            if(d.ShowDialog(this)==DialogResult.OK)SetSource(d.FileName);
        }
    }
    void ChooseDest(object sender,EventArgs e) {
        using(var d=new SaveFileDialog()){
            d.Title=T("Куда сохранить ","Save ")+FormatName;
            d.DefaultExt=homebrew?"3dsx":"cia";
            d.Filter=FormatName+"|*."+d.DefaultExt;d.OverwritePrompt=false;
            d.InitialDirectory=Path.GetDirectoryName(target.Text);d.FileName=Path.GetFileName(target.Text);d.RestoreDirectory=true;
            if(d.ShowDialog(this)==DialogResult.OK){target.Text=Steam.Unique(Path.ChangeExtension(d.FileName,d.DefaultExt));ResetForm();}
        }
    }
    void Details(object sender,EventArgs e){
        using(var d=new Form{Text=Text,ClientSize=new Size(630,345),StartPosition=FormStartPosition.CenterParent}){
            d.Controls.Add(new TextBox{ReadOnly=true,Multiline=true,ScrollBars=ScrollBars.Both,Dock=DockStyle.Fill,Text=report});
            d.ShowDialog(this);
        }
    }
    bool Stop(){
        if(cancel.IsCancellationRequested)return true;
        if(MessageBox.Show(this,T("Остановить сборку и убрать временные файлы?","Cancel and clear temporary files?"),Text,MessageBoxButtons.YesNo,MessageBoxIcon.Question)!=DialogResult.Yes)return false;
        if(!busy)return true;
        cancel.Cancel();code="stopping";RefreshText();return true;
    }
    async void ClickMain(object sender,EventArgs e) {
        if(busy){Stop();return;}
        if(success){Process.Start("explorer.exe","/select,\""+target.Text+"\"");return;}
        if(!Steam.Valid(game.Text)){ChooseSource(sender,e);return;}
        string src=game.Text,outputName=target.Text;
        busy=true;cancel=new CancellationTokenSource();clock.Restart();timer.Start();ResetForm();
        Builder task=new Builder((v,k)=>BeginInvoke(new Action(()=>{
            if(!busy||cancel.IsCancellationRequested)return;
            code=k;bar.Percent=v;bar.Invalidate();RefreshText();
        })),cancel.Token);
        try {
            await Task.Run(()=>task.Run(src,outputName));
            success=true;target.Text=task.dest;code="done";
        } catch(OperationCanceledException){code="cancel";}
        catch(Exception ex) {
            code=ex is Failed?ex.Message:ex is UnauthorizedAccessException||ex is IOException?"access":"process";
            string diag=task.log.ToString();
            report=ex.Message+Environment.NewLine+diag.Substring(Math.Max(0,diag.Length-3000));
        } finally {
            timer.Stop();clock.Stop();busy=false;cancel.Dispose();RefreshText();
            if(closeAfter)Close();
        }
    }
}

static class Program {
    [DllImport("user32.dll")] static extern bool SetProcessDPIAware();
    [STAThread] static int Main(string[] args){
        SetProcessDPIAware();
        Application.EnableVisualStyles();
        Application.SetCompatibleTextRenderingDefault(false);
        if(args.Length>0 && args[0]=="--build"){
            var b=new Builder((p,k)=>Console.WriteLine(p+"% "+k),CancellationToken.None);
            try{
                string path=args.Length>1&&args[1]!="auto"?Steam.Folder(args[1]):Steam.Find();
                string output=args.Length>2?args[2]:Path.Combine(Environment.CurrentDirectory,Steam.FileName);
                b.Run(path,output);Console.WriteLine(b.dest);
                return 0;
            }catch(Exception ex){Console.Error.WriteLine(ex+"\n"+b.log);return 1;}
        }
        using(var win=new MainWindow()){
            Application.Run(win);
        }
        return 0;
    }
}
}
