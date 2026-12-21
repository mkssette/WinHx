package audio;

import haxe.io.Bytes;
import haxe.io.Path;
import sys.FileSystem;
import sys.io.File;

typedef TrackMeta =
{
  var title:String;
  var artist:String;
  var coverPath:String;
}

class Id3Parser
{
  public static function read(filePath:String):TrackMeta
  {
    var fallbackTitle:String = Path.withoutDirectory(Path.withoutExtension(filePath));
    var meta:TrackMeta = {title: fallbackTitle, artist: "Unknown Artist", coverPath: ""};

    if (!FileSystem.exists(filePath)) return meta;

    var ext:String = Path.extension(filePath).toLowerCase();
    if (ext == "mp3") parseMp3Id3(filePath, meta);
    if (meta.coverPath == "") meta.coverPath = findFolderCover(filePath);
    return meta;
  }

  static function parseMp3Id3(filePath:String, meta:TrackMeta):Void
  {
    var bytes:Bytes = File.getBytes(filePath);
    if (bytes.length < 10) return;
    if (bytes.get(0) != 0x49 || bytes.get(1) != 0x44 || bytes.get(2) != 0x33) return;

    var major:Int = bytes.get(3);
    if (major < 3 || major > 4) return;

    var tagSize:Int = readSynchsafe(bytes, 6);
    var limit:Int = 10 + tagSize;
    if (limit > bytes.length) limit = bytes.length;

    var pos:Int = 10;
    if ((bytes.get(5) & 0x40) != 0 && pos + 4 <= limit)
    {
      var extSize:Int = major == 4 ? readSynchsafe(bytes, pos) : readInt32BE(bytes, pos);
      pos += extSize;
    }

    while (pos + 10 <= limit)
    {
      if (bytes.get(pos) == 0) break;

      var frameId:String = bytes.getString(pos, 4);
      var frameSize:Int = major == 4 ? readSynchsafe(bytes, pos + 4) : readInt32BE(bytes, pos + 4);
      pos += 10;

      if (frameSize <= 0 || pos + frameSize > limit) break;

      if (frameId == "TIT2")
      {
        var t:String = decodeTextFrame(bytes, pos, frameSize);
        if (t != "") meta.title = t;
      }
      else if (frameId == "TPE1")
      {
        var a:String = decodeTextFrame(bytes, pos, frameSize);
        if (a != "") meta.artist = a;
      }
      else if (frameId == "APIC" && meta.coverPath == "")
      {
        meta.coverPath = extractApic(bytes, pos, frameSize);
      }

      pos += frameSize;
    }
  }

  static function decodeTextFrame(bytes:Bytes, offset:Int, len:Int):String
  {
    if (len <= 1) return "";
    var enc:Int = bytes.get(offset);
    return decodeString(bytes, offset + 1, len - 1, enc);
  }

  static function extractApic(bytes:Bytes, offset:Int, len:Int):String
  {
    if (len < 4) return "";
    var end:Int = offset + len;
    var enc:Int = bytes.get(offset);
    var pos:Int = offset + 1;

    var mimeStart:Int = pos;
    while (pos < end && bytes.get(pos) != 0) pos++;
    var mime:String = bytes.getString(mimeStart, pos - mimeStart).toLowerCase();
    pos++;

    if (pos >= end) return "";
    pos++;

    if (enc == 1 || enc == 2)
    {
      while (pos + 1 < end && (bytes.get(pos) != 0 || bytes.get(pos + 1) != 0)) pos += 2;
      pos += 2;
    }
    else
    {
      while (pos < end && bytes.get(pos) != 0) pos++;
      pos++;
    }

    if (pos >= end) return "";

    var imgLen:Int = end - pos;
    if (imgLen <= 0) return "";

    var ext:String = mime.indexOf("png") != -1 ? "png" : "jpg";
    var tempDir:String = Sys.getEnv("TEMP") ?? ".";
    var outPath:String = Path.join([tempDir, 'winhx_mp3_cover.$ext']);
    File.saveBytes(outPath, bytes.sub(pos, imgLen));
    return outPath;
  }

  static function decodeString(bytes:Bytes, offset:Int, len:Int, enc:Int):String
  {
    if (len <= 0) return "";
    if (enc == 0 || enc == 3)
    {
      var raw:String = bytes.getString(offset, len);
      return cleanNulls(raw);
    }

    var littleEndian:Bool = true;
    var start:Int = offset;
    var end:Int = offset + len;

    if (len >= 2)
    {
      var b0:Int = bytes.get(start);
      var b1:Int = bytes.get(start + 1);
      if (b0 == 0xFF && b1 == 0xFE)
      {
        littleEndian = true;
        start += 2;
      }
      else if (b0 == 0xFE && b1 == 0xFF)
      {
        littleEndian = false;
        start += 2;
      }
      else if (enc == 2)
      {
        littleEndian = false;
      }
    }

    var buf:StringBuf = new StringBuf();
    var p:Int = start;
    while (p + 1 < end)
    {
      var lo:Int = bytes.get(p);
      var hi:Int = bytes.get(p + 1);
      var code:Int = littleEndian ? (lo | (hi << 8)) : ((lo << 8) | hi);
      if (code == 0) break;
      buf.addChar(code);
      p += 2;
    }
    return StringTools.trim(buf.toString());
  }

  static function cleanNulls(s:String):String
  {
    var idx:Int = s.indexOf("\x00");
    var trimmed:String = idx != -1 ? s.substr(0, idx) : s;
    return StringTools.trim(trimmed);
  }

  static function findFolderCover(filePath:String):String
  {
    var dir:String = Path.directory(filePath);
    var base:String = Path.withoutExtension(Path.withoutDirectory(filePath));
    var candidates:Array<String> = [
      '$base.jpg', '$base.png',
      "cover.jpg", "cover.png",
      "folder.jpg", "folder.png"
    ];
    for (name in candidates)
    {
      var full:String = Path.join([dir, name]);
      if (FileSystem.exists(full)) return full;
    }
    return "";
  }

  static function readSynchsafe(bytes:Bytes, offset:Int):Int
  {
    return ((bytes.get(offset) & 0x7F) << 21)
      | ((bytes.get(offset + 1) & 0x7F) << 14)
      | ((bytes.get(offset + 2) & 0x7F) << 7)
      | (bytes.get(offset + 3) & 0x7F);
  }

  static function readInt32BE(bytes:Bytes, offset:Int):Int
  {
    return (bytes.get(offset) << 24)
      | (bytes.get(offset + 1) << 16)
      | (bytes.get(offset + 2) << 8)
      | bytes.get(offset + 3);
  }
}
