package winhx.cli;

import haxe.io.Path;
import sys.FileSystem;
import sys.io.File;

/**
 * Haxelib CLI entry point (`haxelib run winhx create [name] [--nav|--simple]`) to scaffold starter projects.
 */
class Run
{
  public static function main():Void
  {
    var libRoot:String = Path.removeTrailingSlashes(Sys.getCwd());
    var args:Array<String> = Sys.args();
    var callerCwd:String = (args.length > 0 && FileSystem.exists(args[args.length - 1]) && FileSystem.isDirectory(args[args.length - 1]))
      ? Path.removeTrailingSlashes(args.pop())
      : libRoot;

    var cmd:String = args.length > 0 ? args[0].toLowerCase() : "help";
    if (cmd == "create" || cmd == "new" || cmd == "init")
    {
      var force:Bool = false;
      var useNav:Bool = false;
      var targetArg:Null<String> = null;

      for (i in 1...args.length)
      {
        var a:String = args[i];
        var low:String = a.toLowerCase();
        if (low == "--force" || low == "-f") { force = true; continue; }
        if (low == "--nav" || low == "-nav") { useNav = true; continue; }
        if (low == "--simple" || low == "-simple") { useNav = false; continue; }
        if (!StringTools.startsWith(a, "-") && targetArg == null) targetArg = a;
      }

      runCreate(libRoot, callerCwd, targetArg, useNav ? "nav" : "simple", force);
      return;
    }

    printHelp();
  }

  static function runCreate(libRoot:String, callerCwd:String, targetArg:Null<String>, variant:String, force:Bool):Void
  {
    var tplDir:String = Path.join([libRoot, "template", variant]);
    if (!FileSystem.exists(tplDir) || !FileSystem.isDirectory(tplDir))
    {
      Sys.println('Error: template "$variant" not found at "$tplDir".');
      Sys.exit(1);
      return;
    }

    var destDir:String = (targetArg == null || targetArg == "." || targetArg == "")
      ? callerCwd
      : (Path.isAbsolute(targetArg) ? Path.removeTrailingSlashes(targetArg) : Path.join([callerCwd, targetArg]));

    var appName:String = Path.withoutDirectory(destDir);
    if (appName == "") appName = "My WinHx App";

    var created:Int = copyTree(tplDir, destDir, appName, force);
    Sys.println('WinHx ($variant) template ready in "$destDir" ($created file(s) written).');
    if (destDir != callerCwd)
    {
      Sys.println('Next steps:');
      Sys.println('  cd "$destDir"');
    }
    Sys.println('  haxe build.hxml');
    Sys.println('  .\\export\\Main.exe');
  }

  static function copyTree(srcDir:String, dstDir:String, appName:String, force:Bool):Int
  {
    if (!FileSystem.exists(dstDir)) FileSystem.createDirectory(dstDir);
    var count:Int = 0;

    for (entry in FileSystem.readDirectory(srcDir))
    {
      if (entry == "export" || entry == ".haxelib") continue;
      var srcPath:String = Path.join([srcDir, entry]);
      var dstPath:String = Path.join([dstDir, entry]);

      if (FileSystem.isDirectory(srcPath))
      {
        count += copyTree(srcPath, dstPath, appName, force);
        continue;
      }

      if (FileSystem.exists(dstPath) && !force)
      {
        Sys.println('Skipped existing file: $dstPath (use --force to overwrite)');
        continue;
      }

      if (entry == "Main.hx")
      {
        var content:String = File.getContent(srcPath);
        File.saveContent(dstPath, StringTools.replace(content, "My WinHx App", appName));
      }
      else
      {
        File.copy(srcPath, dstPath);
      }
      count++;
    }
    return count;
  }

  static function printHelp():Void
  {
    Sys.println("WinHx - Native WinUI (XAML Islands) + Win32 bindings for Haxe hxcpp");
    Sys.println("");
    Sys.println("Usage:");
    Sys.println("  haxelib run winhx create [project-name] [--simple | --nav] [--force]");
    Sys.println("  haxelib run winhx help");
  }
}
