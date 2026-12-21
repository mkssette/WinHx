package audio;

import haxe.io.Path;
import hxdr_libs.Flac;
import hxdr_libs.Mp3;
import hxdr_libs.Wav;
import lime.media.AudioBuffer;
import lime.media.AudioManager;
import lime.media.AudioSource;
import sys.FileSystem;
import sys.io.File;

class LimePlayer
{
  public var isOpen(default, null):Bool = false;
  public var lengthMs(default, null):Int = 0;
  public var volume(default, null):Int = 80;
  public var lastError(default, null):String = "";
  public var onTrackEnd:Null<Void->Void> = null;

  var source:Null<AudioSource> = null;
  var completed:Bool = false;

  public function new()
  {
    AudioManager.init();
  }

  public function open(path:String):Bool
  {
    close();
    lastError = "";
    if (path == null || path == "" || !FileSystem.exists(path))
    {
      lastError = "File not found";
      return false;
    }

    var buffer:Null<AudioBuffer> = loadBuffer(path);
    if (buffer == null || buffer.data == null || buffer.data.length == 0)
    {
      lastError = "Could not decode audio";
      return false;
    }

    source = new AudioSource(buffer);
    source.gain = volume * 0.01;
    source.onComplete.add(() -> completed = true);
    lengthMs = source.length;
    isOpen = true;
    completed = false;
    return true;
  }

  function loadBuffer(path:String):Null<AudioBuffer>
  {
    var ext:String = Path.extension(path).toLowerCase();
    return switch (ext)
    {
      case "mp3": Mp3.fromBytes(File.getBytes(path));
      case "wav": Wav.fromBytes(File.getBytes(path));
      case "flac": Flac.fromBytes(File.getBytes(path));
      default: AudioBuffer.fromFile(path);
    };
  }

  public function play(?fromMs:Int):Void
  {
    if (source == null) return;
    completed = false;
    if (fromMs != null) source.currentTime = fromMs;
    source.play();
  }

  public function pause():Void
  {
    if (source == null) return;
    source.pause();
  }

  public function resume():Void
  {
    if (source == null) return;
    source.play();
  }

  public function stop():Void
  {
    if (source == null) return;
    completed = false;
    source.stop();
  }

  public function seek(ms:Int, resumePlayback:Bool):Void
  {
    if (source == null) return;
    var clamped:Int = ms < 0 ? 0 : (ms > lengthMs ? lengthMs : ms);
    completed = false;
    source.currentTime = clamped;
    if (resumePlayback) source.play();
  }

  public function setVolume(vol:Int):Void
  {
    volume = vol < 0 ? 0 : (vol > 100 ? 100 : vol);
    if (source != null) source.gain = volume * 0.01;
  }

  public function getPositionMs():Int
  {
    return source?.currentTime ?? 0;
  }

  public function consumeCompleted():Bool
  {
    if (completed)
    {
      completed = false;
      return true;
    }
    if (source != null && lengthMs > 0 && source.currentTime >= lengthMs)
    {
      return true;
    }
    return false;
  }

  public function close():Void
  {
    if (source != null)
    {
      source.stop();
      source.dispose();
      source = null;
    }
    isOpen = false;
    lengthMs = 0;
    completed = false;
  }

  public function shutdown():Void
  {
    close();
    AudioManager.shutdown();
  }
}
