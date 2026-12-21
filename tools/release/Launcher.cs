using System;
using System.ComponentModel;
using System.Runtime.InteropServices;
using System.Collections.Generic;
using System.Diagnostics;
using System.IO;
using System.IO.Compression;
using System.Linq;
using System.Reflection;
using System.Security.Cryptography;
using System.Text.RegularExpressions;
using System.Threading.Tasks;
using System.Web.Script.Serialization;
using System.Windows.Forms;
using Microsoft.Win32;

// Windows preview bootstrap. Each play session owns its DF and viewer processes.
namespace DF3D.Release {
 public class PayloadFile { public string path; public string sha256; public long size; }
 public class GameVersion { public string version; public string steamBuildId; public uint peTimestamp; }
 public class Manifest { public int formatVersion; public string version; public GameVersion dwarfFortress; public string viewerExecutable; public string bridgeRoot; public List<PayloadFile> files; }
 public class Change { public string relative; public string backup; public string beforeHash; public string installedHash; }
 public class ShimRecord { public string installation; public string originalHash; public string stagedHash; }
 public class Transaction { public string destination; public List<Change> changes = new List<Change>(); public bool complete; }
 public static class Package {
  public static readonly string Home = Path.Combine(Environment.GetEnvironmentVariable("LOCALAPPDATA") ?? Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData), "DF3D");
  public static readonly JavaScriptSerializer Json = new JavaScriptSerializer { MaxJsonLength = 64000000 };
  public static string Hash(Stream stream) { using(var h=SHA256.Create()) return BitConverter.ToString(h.ComputeHash(stream)).Replace("-", "").ToLowerInvariant(); }
  public static string HashFile(string path) { using(var f=File.OpenRead(path)) return Hash(f); }
  public static string Inside(string root,string relative) {
   if(string.IsNullOrWhiteSpace(relative)||Path.IsPathRooted(relative)||relative.IndexOf(':')>=0) throw new IOException("Invalid package path");
   root=Path.GetFullPath(root).TrimEnd(Path.DirectorySeparatorChar)+Path.DirectorySeparatorChar;
   string path=Path.GetFullPath(Path.Combine(root,relative.Replace('/',Path.DirectorySeparatorChar)));
   if(!path.StartsWith(root,StringComparison.OrdinalIgnoreCase)) throw new IOException("Path escapes destination");
   for(string p=Path.GetDirectoryName(path);p!=null && p.Length>=root.Length-1;p=Path.GetDirectoryName(p))
    if(Directory.Exists(p)&&(File.GetAttributes(p)&FileAttributes.ReparsePoint)!=0) throw new IOException("Linked installation folders are not supported: "+p);
   if(File.Exists(path)&&(File.GetAttributes(path)&FileAttributes.ReparsePoint)!=0) throw new IOException("Linked target file: "+path);
   return path;
  }
  public static void AtomicJson(string path,object value) {
   Directory.CreateDirectory(Path.GetDirectoryName(path)); string tmp=path+".tmp";
   File.WriteAllText(tmp,Json.Serialize(value));
   if(File.Exists(path)) File.Replace(tmp,path,null); else File.Move(tmp,path);
  }
  public static Manifest ReadManifest(string root) {
   var m=Json.Deserialize<Manifest>(File.ReadAllText(Inside(root,"manifest.json")));
   if(m.formatVersion!=1||m.files==null||m.dwarfFortress==null) throw new IOException("Unsupported package manifest");
   var seen=new HashSet<string>(StringComparer.OrdinalIgnoreCase);
   foreach(var f in m.files) {
    string p=Inside(root,f.path);
    if(!seen.Add(p)||!File.Exists(p)||new FileInfo(p).Length!=f.size||!string.Equals(HashFile(p),f.sha256,StringComparison.OrdinalIgnoreCase)) throw new IOException("Package verification failed: "+f.path);
   }
   if(!seen.Contains(Inside(root,m.viewerExecutable))) throw new IOException("Viewer is absent from manifest");
   return m;
  }
  public static string Extract(string destination=null) { Manifest verified; return Extract(destination,out verified); }
  // Also returns the manifest it verified, so a caller need not hash the payload again.
  public static string Extract(string destination,out Manifest verified) {
   using(var source=Assembly.GetExecutingAssembly().GetManifestResourceStream("DF3D.Payload.zip")) {
    if(source==null) throw new IOException("Embedded payload missing");
    string id=Hash(source); source.Position=0;
    string target=destination ?? Path.Combine(Home,"versions",id);
    if(Directory.Exists(target) && File.Exists(Path.Combine(target,"manifest.json"))) { using(var zip=new ZipArchive(source,ZipArchiveMode.Read,true)) using(var entry=zip.GetEntry("manifest.json").Open()) { if(Hash(entry)!=HashFile(Path.Combine(target,"manifest.json")))throw new IOException("Cached manifest changed. Remove the affected version folder and relaunch."); } verified=ReadManifest(target); return target; }
    string staging=target+".extract-"+Guid.NewGuid().ToString("N"); Directory.CreateDirectory(staging);
    using(var zip=new ZipArchive(source,ZipArchiveMode.Read)) foreach(var entry in zip.Entries) {
     string p=Inside(staging,entry.FullName);
     if(entry.FullName.EndsWith("/")) { Directory.CreateDirectory(p); continue; }
     Directory.CreateDirectory(Path.GetDirectoryName(p)); entry.ExtractToFile(p,false);
    }
    verified=ReadManifest(staging); Directory.CreateDirectory(Path.GetDirectoryName(Path.GetFullPath(target)));
    Directory.Move(staging,target); return target;
   }
  }
  public static uint PeTimestamp(string path) {
   using(var f=new BinaryReader(File.OpenRead(path))) {
    if(f.ReadUInt16()!=0x5a4d) throw new IOException("Not a Windows executable");
    f.BaseStream.Position=0x3c; int offset=f.ReadInt32();
    if(offset<0||offset>f.BaseStream.Length-12) throw new IOException("Invalid executable header");
    f.BaseStream.Position=offset; if(f.ReadUInt32()!=0x4550) throw new IOException("Invalid PE header");
    f.ReadUInt16();f.ReadUInt16();return f.ReadUInt32();
   }
  }
  // DF3D runs its own runtime from outside the game folder, so whatever DFHack the
  // installation holds is neither required nor an obstacle. Only the game itself is checked.
  public static void ValidateGame(string path,Manifest m) {
   if(!File.Exists(Inside(path,"Dwarf Fortress.exe")))throw new IOException("Choose Dwarf Fortress.exe.");
   if(PeTimestamp(Inside(path,"Dwarf Fortress.exe"))!=m.dwarfFortress.peTimestamp)
    throw new IOException("Unsupported DF version. Requires DF "+m.dwarfFortress.version+" (Steam build "+m.dwarfFortress.steamBuildId+").");
   if(!Directory.Exists(Path.Combine(path,"data","vanilla"))) throw new IOException("Dwarf Fortress data/vanilla folder is missing");
  }
  // DF loads dfhooks.dll from its own folder, so that one file must be DF3D's build while a
  // session runs. It behaves like the stock shim unless DFHOOKS_LIBRARY is set. The file that
  // was there is kept and put back afterwards, unless something else replaced ours meanwhile.
  static string ShimFolder(string installation) {
   string normal=Path.GetFullPath(installation).TrimEnd(Path.DirectorySeparatorChar,Path.AltDirectorySeparatorChar).ToLowerInvariant();
   using(var bytes=new MemoryStream(System.Text.Encoding.UTF8.GetBytes(normal)))
    return Path.Combine(Home,"shim",Hash(bytes).Substring(0,16));
  }
  // The kept copy is deleted only once the game folder verifiably holds the original again.
  // A file that is neither what was staged nor the original was put there by something else:
  // it stays, and the kept copy is set aside under its hash instead of being lost.
  public static void RestoreShim(string installation) {
   string folder=ShimFolder(installation),record=Path.Combine(folder,"record.json"),backup=Path.Combine(folder,"dfhooks.dll");
   if(!File.Exists(record))return;
   var r=Json.Deserialize<ShimRecord>(File.ReadAllText(record));
   string target=Inside(installation,"dfhooks.dll");
   string current=File.Exists(target)?HashFile(target):null;
   bool kept=r.originalHash!=null&&File.Exists(backup)&&HashFile(backup)==r.originalHash;
   if(current==r.stagedHash) {
    if(r.originalHash==null)File.Delete(target);
    else if(kept) {
     File.Copy(backup,target,true);
     if(HashFile(target)!=r.originalHash)throw new IOException("dfhooks.dll was not restored. The original is kept at "+backup);
     File.Delete(backup);
    }
    // Otherwise the kept copy is gone or damaged. The runtime's shim behaves like the stock
    // one outside a DF3D session, so it stays, and launching is not blocked over it.
    else Program.Log("The kept copy of dfhooks.dll for "+installation+" is missing or damaged; DF3D's shim stays in place.");
   } else if(kept) {
    if(current==r.originalHash)File.Delete(backup);
    else {string aside=Path.Combine(folder,"dfhooks."+r.originalHash.Substring(0,16)+".dll");if(File.Exists(aside))File.Delete(backup);else File.Move(backup,aside);}
   }
   File.Delete(record);
  }
  // Every installation with a record, not only the one about to be played: a player who
  // switched installations after a session without cleanup still gets the first one restored.
  public static void RestoreAllShims() {
   string all=Path.Combine(Home,"shim");
   if(!Directory.Exists(all)||Process.GetProcessesByName("Dwarf Fortress").Length!=0)return;
   foreach(string record in Directory.GetFiles(all,"record.json",SearchOption.AllDirectories)) {
    try {
     var r=Json.Deserialize<ShimRecord>(File.ReadAllText(record));
     if(r!=null&&!string.IsNullOrWhiteSpace(r.installation)&&Directory.Exists(r.installation))RestoreShim(r.installation);
    } catch(Exception ex){Program.Log("Could not put back dfhooks.dll from "+record+": "+ex);}
   }
  }
  public static void StageShim(string root,Manifest m,string installation) {
   RestoreShim(installation); // A session that ended without cleanup.
   string ours=Inside(root,m.bridgeRoot+"/dfhooks.dll"),target=Inside(installation,"dfhooks.dll"),oursHash=HashFile(ours);
   // A development lane keeps its own staging beside the file. Staging over it would bury
   // the original under two layers of records.
   if(File.Exists(target+".df3d-staged")||File.Exists(target+".df3d-backup"))
    throw new IOException("A DF3D development session left dfhooks.dll staged in this installation. Run any DF3D lane, or restore dfhooks.dll.df3d-backup by hand, then try again.");
   if(File.Exists(target)&&HashFile(target)==oursHash)return;
   string folder=ShimFolder(installation),backup=Path.Combine(folder,"dfhooks.dll");Directory.CreateDirectory(folder);
   var r=new ShimRecord{installation=Path.GetFullPath(installation),stagedHash=oursHash};
   if(File.Exists(target)) {
    r.originalHash=HashFile(target);File.Copy(target,backup,true);
    if(HashFile(backup)!=r.originalHash)throw new IOException("Could not keep a copy of dfhooks.dll; nothing was changed.");
   }
   AtomicJson(Path.Combine(folder,"record.json"),r); // Recovery intent is durable before the write.
   File.Copy(ours,target,true);
  }
  public static void RequireClosed() {
   if(Process.GetProcessesByName("Dwarf Fortress").Length!=0) throw new IOException("Close Dwarf Fortress first.");
  }
  // Earlier DF3D versions installed their DFHack into the game folder and recorded each change
  // in a transaction journal. Nothing is installed there now; this undoes such an installation.
  public static void Restore(string journal) {
   RequireClosed(); var t=Json.Deserialize<Transaction>(File.ReadAllText(journal));
   // Validate the whole restoration before writing anything. Never overwrite later user changes.
   foreach(var c in t.changes) {
    string target=Inside(t.destination,c.relative);
    if(File.Exists(target)) { string h=HashFile(target); if(!h.Equals(c.installedHash,StringComparison.OrdinalIgnoreCase)&&h!=c.beforeHash) throw new IOException("File changed since setup; automatic restore stopped: "+target); }
    if(c.backup!=null && (!File.Exists(c.backup)||HashFile(c.backup)!=c.beforeHash)) throw new IOException("Backup verification failed: "+c.relative);
   }
   foreach(var c in t.changes.AsEnumerable().Reverse()) {
    string target=Inside(t.destination,c.relative);
    if(c.backup==null) { if(File.Exists(target))File.Delete(target); }
    else {
     Directory.CreateDirectory(Path.GetDirectoryName(target));string temp=target+".df3d-restore-"+Guid.NewGuid().ToString("N");
     File.Copy(c.backup,temp);if(File.Exists(target))File.Replace(temp,target,null);else File.Move(temp,target);
    }
   }
   File.Move(journal,journal+".restored");
  }
  public static IEnumerable<string> Discover() {
   string supplied=Environment.GetEnvironmentVariable("DF3D_DF_PATH");
   if(!string.IsNullOrWhiteSpace(supplied))return new[]{Path.GetFullPath(supplied)};
   var roots=new HashSet<string>(StringComparer.OrdinalIgnoreCase);
   string steamRoot=Environment.GetEnvironmentVariable("DF3D_STEAM_ROOT");
   if(!string.IsNullOrWhiteSpace(steamRoot))roots.Add(steamRoot);
   else {
    using(var key=Registry.CurrentUser.OpenSubKey(@"Software\Valve\Steam")) { if(key!=null&&key.GetValue("SteamPath")!=null)roots.Add(key.GetValue("SteamPath").ToString()); }
    foreach(string registryPath in new[]{@"Software\Valve\Steam",@"Software\WOW6432Node\Valve\Steam"})using(var key=Registry.LocalMachine.OpenSubKey(registryPath)){if(key!=null&&key.GetValue("InstallPath")!=null)roots.Add(key.GetValue("InstallPath").ToString());}
    roots.Add(Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.ProgramFilesX86),"Steam"));
   }
   foreach(var root in roots.ToArray()) {
    string vdf=Path.Combine(root,"steamapps","libraryfolders.vdf");
    if(File.Exists(vdf)) foreach(Match match in Regex.Matches(File.ReadAllText(vdf),"\"(?:path|[0-9]+)\"\\s+\"([^\"]+)\"")) {string candidate=match.Groups[1].Value.Replace(@"\\",@"\");if(Path.IsPathRooted(candidate))roots.Add(candidate);}
   }
   var found=new List<string>();
   foreach(string library in roots){
    string manifest=Path.Combine(library,"steamapps","appmanifest_975370.acf");if(!File.Exists(manifest))continue;
    string text=File.ReadAllText(manifest);
    if(!Regex.IsMatch(text,"\"appid\"\\s+\"975370\""))continue;
    var match=Regex.Match(text,"\"installdir\"\\s+\"([^\"]+)\"");if(!match.Success)continue;
    string directory=Path.GetFullPath(Path.Combine(library,"steamapps","common",match.Groups[1].Value.Replace(@"\\",@"\")));
    if(File.Exists(Path.Combine(directory,"Dwarf Fortress.exe")))found.Add(directory);
   }
   return found.Distinct(StringComparer.OrdinalIgnoreCase);
  }
 }
 public sealed class OwnedSession : IDisposable {
    [DllImport("user32.dll", CharSet=CharSet.Unicode, SetLastError=true)]
    static extern IntPtr CreateDesktop(string name,IntPtr device,IntPtr mode,uint flags,uint access,IntPtr security);
    [DllImport("user32.dll", SetLastError=true)]
    static extern bool CloseDesktop(IntPtr desktop);
    [StructLayout(LayoutKind.Sequential, CharSet=CharSet.Unicode)]
    struct STARTUPINFO {
        public int cb; public string lpReserved; public string lpDesktop; public string lpTitle;
        public int dwX, dwY, dwXSize, dwYSize, dwXCountChars, dwYCountChars, dwFillAttribute, dwFlags;
        public short wShowWindow, cbReserved2; public IntPtr lpReserved2, hStdInput, hStdOutput, hStdError;
    }
    [StructLayout(LayoutKind.Sequential)]
    struct PROCESS_INFORMATION { public IntPtr hProcess, hThread; public int dwProcessId, dwThreadId; }
    [DllImport("kernel32.dll", CharSet=CharSet.Unicode, SetLastError=true)]
    static extern bool CreateProcess(string app, string cmd, IntPtr pa, IntPtr ta, bool inherit, uint flags, IntPtr env, string cwd, ref STARTUPINFO si, out PROCESS_INFORMATION pi);
    [DllImport("kernel32.dll", CharSet=CharSet.Unicode, SetLastError=true)]
    static extern IntPtr CreateJobObject(IntPtr attrs, string name);
    [DllImport("kernel32.dll", SetLastError=true)]
    static extern bool SetInformationJobObject(IntPtr job, int infoClass, IntPtr info, uint len);
    [DllImport("kernel32.dll", SetLastError=true)]
    static extern bool AssignProcessToJobObject(IntPtr job, IntPtr process);
    [DllImport("kernel32.dll", SetLastError=true)]
    static extern uint ResumeThread(IntPtr thread);
    [DllImport("kernel32.dll", SetLastError=true)]
    static extern bool TerminateProcess(IntPtr process, uint code);
    [DllImport("kernel32.dll", SetLastError=true)]
    static extern bool CloseHandle(IntPtr h);

    [StructLayout(LayoutKind.Sequential)]
    struct JOBOBJECT_BASIC_LIMIT_INFORMATION {
        public long PerProcessUserTimeLimit, PerJobUserTimeLimit; public uint LimitFlags;
        public UIntPtr MinimumWorkingSetSize, MaximumWorkingSetSize; public uint ActiveProcessLimit;
        public UIntPtr Affinity; public uint PriorityClass, SchedulingClass;
    }
    [StructLayout(LayoutKind.Sequential)]
    struct IO_COUNTERS { public ulong a, b, c, d, e, f; }
    [StructLayout(LayoutKind.Sequential)]
    struct JOBOBJECT_EXTENDED_LIMIT_INFORMATION {
        public JOBOBJECT_BASIC_LIMIT_INFORMATION Basic; public IO_COUNTERS Io;
        public UIntPtr ProcessMemoryLimit, JobMemoryLimit, PeakProcessMemoryUsed, PeakJobMemoryUsed;
    }


    IntPtr job, desktop;
    string desktopName;
    static OwnedSession launcherLifetime;
    // Intentionally held until process exit, not disposed: this job includes
    // the launcher itself. Windows closes its handle even after a hard kill,
    // taking every descendant with it (including helpers outside a play job).
    public static void ContainLauncher() {
        if(launcherLifetime!=null)return;
        var lifetime=new OwnedSession();
        using(var current=Process.GetCurrentProcess()) {
            if(!AssignProcessToJobObject(lifetime.job,current.Handle)) {
                int error=Marshal.GetLastWin32Error();lifetime.Dispose();
                throw new Win32Exception(error,"Cannot contain launcher process tree");
            }
        }
        launcherLifetime=lifetime;
    }
    public OwnedSession() {
        job=CreateJobObject(IntPtr.Zero,null);
        if(job==IntPtr.Zero)throw new Win32Exception(Marshal.GetLastWin32Error());
        var limits=new JOBOBJECT_EXTENDED_LIMIT_INFORMATION();limits.Basic.LimitFlags=0x2000;
        int size=Marshal.SizeOf(limits);IntPtr buffer=Marshal.AllocHGlobal(size);
        try {Marshal.StructureToPtr(limits,buffer,false);if(!SetInformationJobObject(job,9,buffer,(uint)size))throw new Win32Exception(Marshal.GetLastWin32Error());}
        catch {Dispose();throw;}
        finally {Marshal.FreeHGlobal(buffer);}
    }
    public Process Start(ProcessStartInfo start, bool hiddenDesktop=false) {
        if(job==IntPtr.Zero)throw new ObjectDisposedException("OwnedSession");
        if(hiddenDesktop && desktop==IntPtr.Zero) {
            desktopName="df3d_"+Guid.NewGuid().ToString("N");
            desktop=CreateDesktop(desktopName,IntPtr.Zero,IntPtr.Zero,0,0x10000000,IntPtr.Zero);
            if(desktop==IntPtr.Zero)throw new Win32Exception(Marshal.GetLastWin32Error());
        }
        string env=string.Join("\0",start.EnvironmentVariables.Keys.Cast<string>().OrderBy(k=>k,StringComparer.OrdinalIgnoreCase).Select(k=>k+"="+start.EnvironmentVariables[k]))+"\0\0";
        IntPtr environment=Marshal.StringToHGlobalUni(env);
        var si=new STARTUPINFO();si.cb=Marshal.SizeOf(si);
        si.lpDesktop=hiddenDesktop?desktopName:null;
        PROCESS_INFORMATION pi;
        try {if(!CreateProcess(start.FileName,"\""+start.FileName+"\" "+start.Arguments,IntPtr.Zero,IntPtr.Zero,false,0x404,environment,start.WorkingDirectory,ref si,out pi))throw new Win32Exception(Marshal.GetLastWin32Error());}
        finally {Marshal.FreeHGlobal(environment);}
        try {
            if(!AssignProcessToJobObject(job,pi.hProcess))throw new Win32Exception(Marshal.GetLastWin32Error());
            var process=Process.GetProcessById(pi.dwProcessId);
            // Hold a handle to this exact process, independent of future PID reuse.
            var handle=process.Handle;
            if(ResumeThread(pi.hThread)==uint.MaxValue){process.Dispose();throw new Win32Exception(Marshal.GetLastWin32Error());}
            return process;
        } catch {TerminateProcess(pi.hProcess,1);throw;}
        finally {CloseHandle(pi.hThread);CloseHandle(pi.hProcess);}
    }
    public void Dispose(){if(job!=IntPtr.Zero){CloseHandle(job);job=IntPtr.Zero;}if(desktop!=IntPtr.Zero){CloseDesktop(desktop);desktop=IntPtr.Zero;}}
 }
 public sealed class Launcher : Form {
  TextBox path=new TextBox(); CheckBox acknowledge=new CheckBox();
  int commandPort=5000; string root; Manifest manifest; Process game,audioGuard; bool playing; OwnedSession playSession; bool busy;
  string settings=Path.Combine(Package.Home,"launcher.json");
  string runtimeHack,stagedInstallation;
  Process appProcess; OwnedSession appSession; Timer poll; string channel;
  Dictionary<string,Dictionary<string,object>> inspections=new Dictionary<string,Dictionary<string,object>>(StringComparer.OrdinalIgnoreCase);
  Dictionary<string,string> saved=new Dictionary<string,string>();
  protected override void SetVisibleCore(bool value){base.SetVisibleCore(false);}
  public Launcher(string payload, string setupScript="res://scripts/setup_launcher.gd", Manifest verified=null) {
   OwnedSession.ContainLauncher();
   root=payload;manifest=verified??Package.ReadManifest(root);
   Say("DF3D "+manifest.version+" launcher started on "+Environment.OSVersion);
   Package.RestoreAllShims();
   try {if(File.Exists(settings))saved=Package.Json.Deserialize<Dictionary<string,string>>(File.ReadAllText(settings));}catch{}
   if(saved==null)saved=new Dictionary<string,string>();
   channel=Path.Combine(Package.Home,"setup",Guid.NewGuid().ToString("N"));Directory.CreateDirectory(channel);
   foreach(string candidate in Package.Discover().Concat(saved.ContainsKey("installation")?new[]{saved["installation"]}:new string[0]).Where(x=>!string.IsNullOrWhiteSpace(x)).Distinct(StringComparer.OrdinalIgnoreCase)) InspectTarget(candidate);
   appSession=new OwnedSession();
   var info=StartInfo(Package.Inside(root,manifest.viewerExecutable),"--log-file \""+Path.Combine(channel,"ui.log")+"\"",Path.GetDirectoryName(Package.Inside(root,manifest.viewerExecutable)));
   foreach(string key in info.EnvironmentVariables.Keys.Cast<string>().Where(x=>x.StartsWith("DF3D_") && x!="DF3D_CACHE_DIR" && !(setupScript!="res://scripts/setup_launcher.gd" && x.StartsWith("DF3D_SETUP_"))).ToArray())info.EnvironmentVariables.Remove(key);
   info.EnvironmentVariables["DF3D_PROFILE"]="off";info.EnvironmentVariables["DF3D_RELEASE"]="1";
   info.EnvironmentVariables["DF3D_SETUP_CHANNEL"]=channel;
   info.EnvironmentVariables["DF3D_SETUP_SCRIPT"]=setupScript;
   info.EnvironmentVariables["DF3D_SETUP_ICON"]=Path.Combine(root,"helpers","godot-icon.png");
   appProcess=appSession.Start(info);
   poll=new Timer {Interval=100};poll.Tick+=async(s,e)=>await PollSetup();poll.Start();
   FormClosed+=(s,e)=>{poll.Stop();CleanupPlay();appSession.Dispose();appProcess.Dispose();};
  }
  Dictionary<string,object> InspectTarget(string target) {
   var result=new Dictionary<string,object>();
   try {target=Path.GetFullPath(target);Package.ValidateGame(target,manifest);result["ok"]=true;}
   catch(IOException ex){result["ok"]=false;result["error"]=ex.Message;}
   catch(UnauthorizedAccessException ex){result["ok"]=false;result["error"]=ex.Message;}
   catch(ArgumentException){result["ok"]=false;result["error"]="Choose Dwarf Fortress.exe.";}
   inspections[target]=result;return result;
  }
  async Task PollSetup() {
   if(appProcess.HasExited){if(!busy||game!=null){CleanupPlay();Environment.Exit(0);}return;}
   if(playing && game.HasExited){CleanupPlay();Environment.Exit(0);}
   if(playing && !File.Exists(Path.Combine(channel,"request.json")))return;
   string request=Path.Combine(channel,"request.json");
   if(busy||!File.Exists(request))return;
   busy=true;
   // Claim the request by renaming it, so one that cannot be consumed is never answered and
   // then run again. A locked file (a scanner, for example) is retried on the next tick.
   string taken=request+".taken";
   try {File.Delete(taken);File.Move(request,taken);}
   catch(IOException){busy=false;return;}
   catch(UnauthorizedAccessException){busy=false;return;}
   var response=new Dictionary<string,object>();
   try {
    var r=Package.Json.Deserialize<Dictionary<string,string>>(await Retry(()=>File.ReadAllText(taken)));
    try{File.Delete(taken);}catch(IOException){}catch(UnauthorizedAccessException){}
    string action=r["action"];
    response["ok"]=true;
    if(action=="bootstrap") {
     response["suggestions"]=inspections.Keys.ToArray();
     response["inspections"]=inspections;
     response["installation"]=saved.ContainsKey("installation")?saved["installation"]:"";
     response["accepted"]=saved.ContainsKey("acknowledgment")&&saved["acknowledgment"]=="1";
    } else if(action=="target") {
     path.Text="";acknowledge.Checked=false;
     string target=Path.GetFullPath(r["path"]);
     var inspection=inspections.ContainsKey(target)?inspections[target]:InspectTarget(target);
     if(!(bool)inspection["ok"])throw new IOException((string)inspection["error"]);
     path.Text=target;acknowledge.Checked=saved.ContainsKey("installation")&&string.Equals(saved["installation"],target,StringComparison.OrdinalIgnoreCase)&&saved.ContainsKey("acknowledgment")&&saved["acknowledgment"]=="1";
     response["accepted"]=acknowledge.Checked;
     var saves=new List<string>{Path.Combine(target,"save")};
     string user=Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.ApplicationData),"Bay 12 Games","Dwarf Fortress","save");
     if(Directory.Exists(user))saves.Add(user);
     response["saves"]=saves;
    } else if(action=="accept") {
     Package.ValidateGame(path.Text,manifest);acknowledge.Checked=true;SaveSettings();
    } else if(action=="play") {await StartGame();}
    else if(action=="abort-play") {CleanupPlay();}
    else if(action=="restore") {
     // This controller has no visible window. A topmost invisible owner keeps the dialog
     // above the setup window, which blocks input until the dialog closes.
     using(var owner=new Form {TopMost=true,ShowInTaskbar=false,FormBorderStyle=FormBorderStyle.None,Opacity=0,StartPosition=FormStartPosition.CenterScreen})
     using(var picker=new OpenFileDialog {Title="Select installation backup",InitialDirectory=Path.Combine(Package.Home,"backups"),Filter="DF3D transaction|transaction.json"}) {
      owner.Show();owner.Activate();
      if(picker.ShowDialog(owner)==DialogResult.OK){string journal=picker.FileName;await Task.Run(()=>Package.Restore(journal));inspections.Clear();}
     }
    } else throw new IOException("Unknown setup action");
   } catch(Exception ex){
    response["ok"]=false;response["error"]=ex.Message;
    // An IOException carries a message written for the player. Anything else is unexpected: keep its trace.
    Say(ex is IOException?ex.Message:"Unexpected setup error: "+ex);
   }
   try {await Retry(()=>{Package.AtomicJson(Path.Combine(channel,"response.json"),response);return true;});}
   catch(Exception ex) {
    // The window waits for this answer and nothing else will ever arrive. Ending the session
    // closes it; leaving it would trap the player in a window that cannot respond.
    Say("Could not answer the setup window; ending the session: "+ex);
    CleanupPlay();Environment.Exit(1);
   }
   busy=false;
  }
  // File operations in the shared channel can briefly collide with the setup window or a scanner.
  static async Task<T> Retry<T>(Func<T> operation) {
   for(int attempt=0;;attempt++) {
    try {return operation();}
    catch(IOException){if(attempt==40)throw;}
    catch(UnauthorizedAccessException){if(attempt==40)throw;}
    await Task.Delay(50);
   }
  }
  static void Tail(string source,string destination,DateTime since) {
   if(!File.Exists(source)||File.GetLastWriteTimeUtc(source)<since)return;
   using(var input=new FileStream(source,FileMode.Open,FileAccess.Read,FileShare.ReadWrite|FileShare.Delete))
   using(var output=File.Create(destination)) {
    if(input.Length>262144)input.Position=input.Length-262144;
    input.CopyTo(output);
   }
  }
  // Keeps what a failed startup left behind, because the next attempt overwrites DF's own logs.
  // Never throws: the startup error it annotates must still reach the player.
  string Diagnose(Exception error,string installation,string gameState,DateTime since) {
   string log=Path.Combine(Package.Home,"launcher.log");
   try {
    string all=Path.Combine(Package.Home,"diagnostics");
    string folder=Path.Combine(all,DateTime.UtcNow.ToString("yyyyMMdd-HHmmss"));Directory.CreateDirectory(folder);
    File.WriteAllLines(Path.Combine(folder,"summary.txt"),new[]{
     "time (UTC): "+DateTime.UtcNow.ToString("o"),"DF3D: "+manifest.version,"Windows: "+Environment.OSVersion+(Environment.Is64BitOperatingSystem?" x64":" x86"),
     "Dwarf Fortress process: "+gameState,"DFHack port: "+commandPort,"error: "+error});
    foreach(string name in new[]{"stderr.log","stdout.log","errorlog.txt"}) {
     try{Tail(Path.Combine(installation,name),Path.Combine(folder,"df-"+name),since);}catch(IOException){}catch(UnauthorizedAccessException){}
    }
    try{Tail(Path.Combine(channel,"ui.log"),Path.Combine(folder,"ui.log"),DateTime.MinValue);}catch(IOException){}catch(UnauthorizedAccessException){}
    try{Tail(log,Path.Combine(folder,"launcher.log"),DateTime.MinValue);}catch(IOException){}catch(UnauthorizedAccessException){}
    foreach(string old in Directory.GetDirectories(all).OrderByDescending(x=>x,StringComparer.Ordinal).Skip(5)) {
     try{Directory.Delete(old,true);}catch(IOException){}catch(UnauthorizedAccessException){}
    }
    return folder;
   } catch(Exception ex){Say("Could not keep startup diagnostics: "+ex);return log;}
  }
  void Check(){if(!acknowledge.Checked)throw new IOException("Confirm that you understand DF3D is unstable first.");}
  void SaveSettings(){saved=new Dictionary<string,string>{{"installation",Path.GetFullPath(path.Text)},{"acknowledgment",acknowledge.Checked?"1":"0"}};Package.AtomicJson(settings,saved);}
  void Say(string text){Program.Log(text);}
  // Startup stage for the setup window. Best effort: a missed update must not fail the launch.
  void Stage(string text){Say(text);try{Package.AtomicJson(Path.Combine(channel,"status.json"),new Dictionary<string,string>{{"stage",text}});}catch(IOException){}catch(UnauthorizedAccessException){}}
  static ProcessStartInfo StartInfo(string exe,string args,string cwd){return new ProcessStartInfo(exe,args){WorkingDirectory=cwd,UseShellExecute=false};}
  async Task<string> Command(string installation,string command){var p=StartInfo(Path.Combine(runtimeHack,"dfhack-run.exe"),command,installation);p.CreateNoWindow=true;p.RedirectStandardOutput=true;p.RedirectStandardError=true;p.EnvironmentVariables["DFHACK_PORT"]=commandPort.ToString();using(var proc=Process.Start(p)){var output=proc.StandardOutput.ReadToEndAsync();var error=proc.StandardError.ReadToEndAsync();if(!await Task.Run(()=>proc.WaitForExit(4000))){proc.Kill();throw new IOException("DFHack command timed out");}string result=await output+await error;if(proc.ExitCode!=0)throw new IOException(result.Trim());return result;}}
  async Task GuardAudio(){
   string folder=Path.Combine(Package.Home,"audio",Guid.NewGuid().ToString("N"));Directory.CreateDirectory(folder);string statusFile=Path.Combine(folder,"status");
   string args="--guard "+appProcess.Id+" "+appProcess.StartTime.ToFileTimeUtc()+" "+game.Id+" "+game.StartTime.ToFileTimeUtc()+" \""+statusFile+"\" \""+Path.Combine(folder,"stop")+"\"";
   var info=StartInfo(Package.Inside(root,"helpers/audio_guard.exe"),args,folder);info.CreateNoWindow=true;audioGuard=Process.Start(info);var guard=audioGuard;
   var until=DateTime.UtcNow.AddSeconds(15);while(!File.Exists(statusFile)&&!guard.HasExited&&DateTime.UtcNow<until)await Task.Delay(100);
   if(!File.Exists(statusFile)||File.ReadAllText(statusFile).Trim()!="READY")Say("Native audio takeover was not confirmed. Check Windows Volume Mixer. "+folder);
  }
  void CleanupPlay(){
   playing=false;
   if(playSession!=null){playSession.Dispose();playSession=null;}
   if(game!=null){game.WaitForExit(5000);game.Dispose();game=null;}
   // DF holds the shim open while it runs. A failure here is retried by the next launch.
   if(stagedInstallation!=null){try{Package.RestoreShim(stagedInstallation);}catch(Exception ex){Say("Could not put back dfhooks.dll: "+ex);}stagedInstallation=null;}
   if(audioGuard!=null){try{if(!audioGuard.WaitForExit(5000)){try{audioGuard.Kill();}catch(InvalidOperationException){}audioGuard.WaitForExit(5000);}}finally{audioGuard.Dispose();audioGuard=null;}}
  }
  async Task StartGame(){
   Check();string installation=Path.GetFullPath(path.Text);
   Package.ValidateGame(installation,manifest);
   if(playSession!=null)throw new IOException("DF3D is already running.");
   Package.RequireClosed();
   runtimeHack=Package.Inside(root,manifest.bridgeRoot+"/hack");
   // DF3D's DFHack keeps its own configuration, so a player's DFHack settings and init scripts
   // are neither used nor changed. The runtime's own defaults populate this folder.
   string config=Path.Combine(Package.Home,"dfhack-config");
   commandPort=5000;
   playSession=new OwnedSession();
   var since=DateTime.UtcNow;
   try {
    var si=StartInfo(Path.Combine(installation,"Dwarf Fortress.exe"),"",installation);
    si.EnvironmentVariables["DFHACK_DISABLE_CONSOLE"]="1";si.EnvironmentVariables["DFHACK_PORT"]="5000";
    si.EnvironmentVariables["DFHOOKS_LIBRARY"]=Path.Combine(runtimeHack,"dfhooks_dfhack.dll");
    si.EnvironmentVariables["DFHACK_CONFIG_PATH"]=config;
    stagedInstallation=installation;Package.StageShim(root,manifest,installation);
    Stage("Starting Dwarf Fortress...");
    game=playSession.Start(si,true);
    string stage="Waiting for Dwarf Fortress to load...";Stage(stage);
    string lastError="";bool ready=false,answered=false,slow=false;var started=DateTime.UtcNow;var deadline=started.AddSeconds(120);
    while(DateTime.UtcNow<deadline){
     if(game.HasExited)throw new IOException("Dwarf Fortress closed "+(answered?"while the DF3D bridge was starting.":"before it finished loading.")+(lastError==""?"":" Last error: "+lastError));
     try{
      await Command(installation,"enable df3d");
      if(!answered){answered=true;stage="Starting the DF3D bridge...";Stage(stage+(slow?" Still waiting; this can take up to two minutes.":""));}
      string result=await Command(installation,"df3d status");if(Regex.IsMatch(result,@"mirroring enabled:\s+yes")){ready=true;break;}
     }
     // Record each distinct failure once: the last one alone hides what came before it.
     catch(IOException ex){if(ex.Message!=lastError){lastError=ex.Message;Say("Bridge not ready: "+lastError);}}
     if(!slow&&DateTime.UtcNow>started.AddSeconds(30)){slow=true;Stage(stage+" Still waiting; this can take up to two minutes.");}
     await Task.Delay(500);
    }
    if(!ready)throw new IOException((answered?"The DF3D bridge did not report ready within two minutes.":"Dwarf Fortress did not respond within two minutes.")+(lastError==""?"":" Last error: "+lastError));
    SaveSettings();Stage("Preparing audio...");await GuardAudio();
    if(game.HasExited)throw new IOException("Dwarf Fortress closed during startup.");
    playing=true;
    Say("Dwarf Fortress ready. The DF3D window will enter the game.");
   } catch(Exception ex) {
    string state="not started";
    try{if(game!=null)state=game.HasExited?"exited with code "+game.ExitCode:"still running when startup failed";}
    catch(InvalidOperationException){state="unknown";}catch(Win32Exception){state="unknown";}
    CleanupPlay();
    if(!(ex is IOException))Say("Unexpected startup error: "+ex);
    throw new IOException(ex.Message+" Details: "+Diagnose(ex,installation,state,since),ex);
   }
  }

 }
 public static class Program {
  // Logging must never turn a reported problem into a second failure.
  public static void Log(string text){try{Directory.CreateDirectory(Package.Home);File.AppendAllText(Path.Combine(Package.Home,"launcher.log"),DateTime.UtcNow.ToString("o")+" "+text+Environment.NewLine);}catch(IOException){}catch(UnauthorizedAccessException){}}
  [STAThread] public static int Main(string[] args){try{Directory.CreateDirectory(Package.Home);if(args.Length>0&&args[0]=="--extract-only"){if(args.Length!=2)return 2;Package.Extract(args[1]);return 0;}if(args.Length>0&&args[0]=="--self-test"){SelfTest();return 0;}Application.EnableVisualStyles();Application.SetCompatibleTextRenderingDefault(false);bool created;using(var mutex=new System.Threading.Mutex(true,@"Local\DF3D.ReleaseLauncher",out created)){if(!created){MessageBox.Show("DF3D launcher is already open.");return 1;}Application.ThreadException+=(s,e)=>Log("Unexpected launcher error: "+e.Exception);AppDomain.CurrentDomain.UnhandledException+=(s,e)=>Log("Fatal launcher error: "+e.ExceptionObject);Manifest verified;string payload=Package.Extract(null,out verified);Application.Run(new Launcher(payload,"res://scripts/setup_launcher.gd",verified));}return 0;}catch(Exception ex){Log("Launcher failed: "+ex);if(args.Length==0)MessageBox.Show(ex.Message,"DF3D setup");return 1;}}
  static void InstallationTests(string temp) {
   string source=Path.Combine(temp,"source"), dest=Path.Combine(temp,"game");Directory.CreateDirectory(Path.Combine(source,"bridge"));Directory.CreateDirectory(Path.Combine(dest,"data","vanilla"));
   using(var pe=new BinaryWriter(File.Create(Path.Combine(dest,"Dwarf Fortress.exe")))){pe.Write((ushort)0x5a4d);pe.BaseStream.Position=0x3c;pe.Write(128);pe.BaseStream.Position=128;pe.Write((uint)0x4550);pe.Write((ushort)0);pe.Write((ushort)0);pe.Write((uint)1234);}
   var manifest=new Manifest {version="test.1",bridgeRoot="bridge",dwarfFortress=new GameVersion {peTimestamp=1234},files=new List<PayloadFile>()};
   Package.ValidateGame(dest,manifest);
   string shim=Path.Combine(dest,"dfhooks.dll");File.WriteAllText(Path.Combine(source,"bridge","dfhooks.dll"),"runtime shim");
   // No shim in the game folder: one is added for the session and removed afterwards.
   Package.StageShim(source,manifest,dest);if(File.ReadAllText(shim)!="runtime shim")throw new Exception("Shim not staged");
   Package.RestoreShim(dest);if(File.Exists(shim))throw new Exception("Added shim left behind");
   // The player's shim is put back, including by the next staging after a session without cleanup.
   File.WriteAllText(shim,"player shim");Package.StageShim(source,manifest,dest);
   Package.StageShim(source,manifest,dest);if(File.ReadAllText(shim)!="runtime shim")throw new Exception("Restaging lost the runtime shim");
   Package.RestoreShim(dest);if(File.ReadAllText(shim)!="player shim")throw new Exception("Player shim not restored");
   // A file someone else replaced meanwhile is theirs.
   Package.StageShim(source,manifest,dest);File.WriteAllText(shim,"replaced by another tool");
   Package.RestoreShim(dest);if(File.ReadAllText(shim)!="replaced by another tool")throw new Exception("Restore overwrote a later change");
   Package.RestoreShim(dest);
   // An earlier in-game installation is undone from its journal and never over later user edits.
   string folder=Path.Combine(temp,"legacy"),added=Path.Combine(dest,"added.dll"),replaced=Path.Combine(dest,"test.dll"),backup=Path.Combine(folder,"original","test.dll");
   Directory.CreateDirectory(Path.GetDirectoryName(backup));File.WriteAllText(backup,"original");File.WriteAllText(replaced,"new");File.WriteAllText(added,"added");
   var legacy=new Transaction{destination=Path.GetFullPath(dest),complete=true};
   legacy.changes.Add(new Change{relative="test.dll",backup=backup,beforeHash=Package.HashFile(backup),installedHash=Package.HashFile(replaced)});
   legacy.changes.Add(new Change{relative="added.dll",installedHash=Package.HashFile(added)});
   string journal=Path.Combine(folder,"transaction.json");Package.AtomicJson(journal,legacy);
   File.WriteAllText(replaced,"user edit");bool refused=false;try{Package.Restore(journal);}catch(IOException){refused=true;}if(!refused)throw new Exception("Restore overwrote user edit");
   File.WriteAllText(replaced,"new");Package.Restore(journal);
   if(File.ReadAllText(replaced)!="original"||File.Exists(added))throw new Exception("Restore failed");
   manifest.dwarfFortress.peTimestamp=999;refused=false;try{Package.ValidateGame(dest,manifest);}catch(IOException){refused=true;}if(!refused)throw new Exception("Wrong version accepted");
  }
  static void DiscoveryTests(string temp) {
   string oldRoot=Environment.GetEnvironmentVariable("DF3D_STEAM_ROOT"),oldDf=Environment.GetEnvironmentVariable("DF3D_DF_PATH");
   try {
    string steam=Path.Combine(temp,"Steam root"),library=Path.Combine(temp,"Secondary library"),game=Path.Combine(library,"steamapps","common","Custom DF folder");
    Directory.CreateDirectory(Path.Combine(steam,"steamapps"));Directory.CreateDirectory(game);
    File.WriteAllText(Path.Combine(game,"Dwarf Fortress.exe"),"stand-in");
    File.WriteAllText(Path.Combine(steam,"steamapps","libraryfolders.vdf"),"\"libraryfolders\" { \"1\" { \"path\" \""+library.Replace(@"\",@"\\")+"\" } }");
    string manifest=Path.Combine(library,"steamapps","appmanifest_975370.acf");
    File.WriteAllText(manifest,"\"AppState\" { \"appid\" \"975370\" \"installdir\" \"Custom DF folder\" }");
    Environment.SetEnvironmentVariable("DF3D_STEAM_ROOT",steam);Environment.SetEnvironmentVariable("DF3D_DF_PATH",null);
    if(Package.Discover().Single()!=game)throw new Exception("Secondary library discovery failed");
    File.WriteAllText(manifest,"\"AppState\" { \"appid\" \"wrong\" \"installdir\" \"Custom DF folder\" }");
    if(Package.Discover().Any())throw new Exception("Wrong Steam app accepted");
    string missing=Path.Combine(temp,"Explicit missing installation");Environment.SetEnvironmentVariable("DF3D_DF_PATH",missing);
    if(Package.Discover().Single()!=missing)throw new Exception("Explicit override was silently replaced");
   } finally {Environment.SetEnvironmentVariable("DF3D_STEAM_ROOT",oldRoot);Environment.SetEnvironmentVariable("DF3D_DF_PATH",oldDf);}
  }
  static void SelfTest(){string temp=Path.Combine(Path.GetTempPath(),"df3d-launcher-test-"+Guid.NewGuid().ToString("N"));Directory.CreateDirectory(temp);foreach(string bad in new[]{"../escape","C:/escape","/escape","a/../../escape","file:stream"}){bool rejected=false;try{Package.Inside(temp,bad);}catch(IOException){rejected=true;}if(!rejected)throw new Exception("Unsafe path accepted");}Package.AtomicJson(Path.Combine(temp,"test.json"),new Dictionary<string,int>{{"value",1}});Package.AtomicJson(Path.Combine(temp,"test.json"),new Dictionary<string,int>{{"value",2}});if(!File.ReadAllText(Path.Combine(temp,"test.json")).Contains("2"))throw new Exception("Atomic update failed");DiscoveryTests(temp);InstallationTests(temp);string extracted=Package.Extract(Path.Combine(temp,"payload"));Package.ReadManifest(extracted);File.WriteAllText(Path.Combine(Package.Home,"self-test.txt"),"PASS "+extracted);}
 }
}
