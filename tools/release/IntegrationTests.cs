using System;
using System.Collections.Generic;
using System.IO;
using System.Linq;
using DF3D.Release;

// The game folder holds no DF3D installation. A session stages one file there, the dfhooks shim,
// and whatever DFHack the folder already holds is neither required nor an obstacle.
public static class IntegrationTests {
 static void Require(bool value,string message){if(!value)throw new Exception(message);}
 static void Write(string root,string path,string value){string file=Path.Combine(root,path);Directory.CreateDirectory(Path.GetDirectoryName(file));File.WriteAllText(file,value);}
 static string Read(string root,string path){return File.ReadAllText(Path.Combine(root,path));}
 static void Refused(Action action,string reason){bool refused=false;try{action();}catch(IOException){refused=true;}Require(refused,reason);}
 public static void Run(string temp){
  string game=Path.Combine(temp,"session game"),payload=Path.Combine(temp,"session payload");
  Directory.CreateDirectory(Path.Combine(game,"data/vanilla"));
  using(var pe=new BinaryWriter(File.Create(Path.Combine(game,"Dwarf Fortress.exe")))){pe.Write((ushort)0x5a4d);pe.BaseStream.Position=0x3c;pe.Write(128);pe.BaseStream.Position=128;pe.Write((uint)0x4550);pe.Write((ushort)0);pe.Write((ushort)0);pe.Write((uint)1234);}
  var manifest=new Manifest{version="0.1.0-rc.9",bridgeRoot="bridge",dwarfFortress=new GameVersion{peTimestamp=1234},files=new List<PayloadFile>()};
  Write(payload,"bridge/dfhooks.dll","runtime shim");
  // A clean game, another DFHack and an earlier DF3D installation are all acceptable.
  Package.ValidateGame(game,manifest);
  Write(game,"hack/dfhack.dll","the player's DFHack");Write(game,"dfhooks_dfhack.ini","hack/dfhooks_dfhack.dll");Write(game,"df3d-install.json","{\"formatVersion\":1,\"version\":\"0.1.0-rc.8\"}");
  Package.ValidateGame(game,manifest);
  manifest.dwarfFortress.peTimestamp=999;Refused(()=>Package.ValidateGame(game,manifest),"Wrong game version accepted");manifest.dwarfFortress.peTimestamp=1234;
  // No shim present: added for the session, removed afterwards.
  Package.StageShim(payload,manifest,game);Require(Read(game,"dfhooks.dll")=="runtime shim","Shim not staged");
  Package.RestoreShim(game);Require(!File.Exists(Path.Combine(game,"dfhooks.dll")),"Added shim left behind");
  // The player's shim: replaced for the session, put back afterwards.
  Write(game,"dfhooks.dll","player shim");
  Package.StageShim(payload,manifest,game);Require(Read(game,"dfhooks.dll")=="runtime shim","Player shim not replaced");
  Package.RestoreShim(game);Require(Read(game,"dfhooks.dll")=="player shim","Player shim not restored");
  // A session that ended without cleanup is recovered by the next one and still restores the original.
  Package.StageShim(payload,manifest,game);Package.StageShim(payload,manifest,game);
  Require(Read(game,"dfhooks.dll")=="runtime shim","Restaging lost the runtime shim");
  Package.RestoreShim(game);Require(Read(game,"dfhooks.dll")=="player shim","Recovery lost the player's shim");
  // The runtime's own shim already in place needs no change and no record.
  Write(game,"dfhooks.dll","runtime shim");Package.StageShim(payload,manifest,game);Package.RestoreShim(game);
  Require(Read(game,"dfhooks.dll")=="runtime shim","An identical shim was removed");
  // Someone else replacing the file during a session keeps their file.
  Write(game,"dfhooks.dll","player shim");Package.StageShim(payload,manifest,game);Write(game,"dfhooks.dll","updated by another tool");
  Package.RestoreShim(game);Require(Read(game,"dfhooks.dll")=="updated by another tool","Restore overwrote a later change");
  // ...and the original that was replaced is set aside, not deleted or overwritten by a later session.
  Require(Directory.GetFiles(Path.Combine(Package.Home,"shim"),"dfhooks.*.dll",SearchOption.AllDirectories).Any(f=>File.ReadAllText(f)=="player shim"),"A replaced original was not kept aside");
  Package.StageShim(payload,manifest,game);Package.RestoreShim(game);
  Require(Read(game,"dfhooks.dll")=="updated by another tool","A later session lost the current file");
  // A trailing separator names the same installation.
  Package.StageShim(payload,manifest,game+Path.DirectorySeparatorChar);Package.RestoreShim(game);
  Require(Read(game,"dfhooks.dll")=="updated by another tool","A trailing separator split the record");
  // Every recorded installation is restored at launcher start, not only the one being played.
  Package.StageShim(payload,manifest,game);Package.RestoreAllShims();
  Require(Read(game,"dfhooks.dll")=="updated by another tool","Recorded installations were not restored at start");
  // A lost kept copy must not block launching: the shim stays and the record is dropped.
  Package.StageShim(payload,manifest,game);
  foreach(string kept in Directory.GetFiles(Path.Combine(Package.Home,"shim"),"dfhooks.dll",SearchOption.AllDirectories))File.Delete(kept);
  Package.RestoreShim(game);Require(Read(game,"dfhooks.dll")=="runtime shim","A lost kept copy changed the game folder");
  Package.StageShim(payload,manifest,game);Package.RestoreShim(game);
  Write(game,"dfhooks.dll","updated by another tool");
  // A development lane's unfinished staging is never staged over.
  Write(game,"dfhooks.dll.df3d-staged","lane");Refused(()=>Package.StageShim(payload,manifest,game),"Staged over a lane's staging");
  File.Delete(Path.Combine(game,"dfhooks.dll.df3d-staged"));
  // Staging and restoring touched nothing else.
  Require(Read(game,"hack/dfhack.dll")=="the player's DFHack"&&Read(game,"dfhooks_dfhack.ini")=="hack/dfhooks_dfhack.dll","A session changed the player's DFHack");
  Require(Directory.GetFiles(game,"dfhooks.dll*").Length==1,"Staging left files beside the shim");
 }
}
