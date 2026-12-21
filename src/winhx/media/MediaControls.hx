package winhx.media;

import cpp.Pointer;
import cpp.RawPointer;
import cpp.UInt8;
import haxe.io.Bytes;
import winhx.WinHx;
import winhx.backend.WinHxNative;
import winhx.core.RgbaImage;
import winhx.core.WinHxEvent;

enum abstract MediaPlaybackStatus(Int) from Int to Int
{
  var Closed = 0;
  var Changing = 1;
  var Stopped = 2;
  var Playing = 3;
  var Paused = 4;
}

enum abstract MediaPlaybackType(Int) from Int to Int
{
  var Unknown = 0;
  var Music = 1;
  var Video = 2;
  var Image = 3;
}

enum abstract MediaButton(Int) from Int to Int
{
  var Play = 0;
  var Pause = 1;
  var Stop = 2;
  var Record = 3;
  var FastForward = 4;
  var Rewind = 5;
  var Next = 6;
  var Previous = 7;
  var ChannelUp = 8;
  var ChannelDown = 9;
}

enum abstract MediaRepeatMode(Int) from Int to Int
{
  var None = 0;
  var Track = 1;
  var List = 2;
}

typedef MediaMusicInfo =
{
  var title:String;
  @:optional var artist:String;
  @:optional var albumTitle:String;
  @:optional var albumArtist:String;
  @:optional var trackNumber:Int;
  @:optional var albumTrackCount:Int;
  @:optional var genres:Array<String>;
}

typedef MediaVideoInfo =
{
  var title:String;
  @:optional var subtitle:String;
  @:optional var genres:Array<String>;
}

typedef MediaButtons =
{
  @:optional var play:Bool;
  @:optional var pause:Bool;
  @:optional var stop:Bool;
  @:optional var next:Bool;
  @:optional var previous:Bool;
  @:optional var fastForward:Bool;
  @:optional var rewind:Bool;
  @:optional var record:Bool;
  @:optional var channelUp:Bool;
  @:optional var channelDown:Bool;
}

/**
 * Windows System Media Transport Controls (SMTC) integration for media keys,
 * lock screen / taskbar flyout metadata, album art thumbnails, and timeline seeking.
 */
class MediaControls
{
  public static var onButton:Null<MediaButton->Void> = null;
  public static var onPlay:Null<Void->Void> = null;
  public static var onPause:Null<Void->Void> = null;
  public static var onStop:Null<Void->Void> = null;
  public static var onNext:Null<Void->Void> = null;
  public static var onPrevious:Null<Void->Void> = null;
  public static var onFastForward:Null<Void->Void> = null;
  public static var onRewind:Null<Void->Void> = null;
  public static var onSeek:Null<Float->Void> = null;
  public static var onPlaybackRateChange:Null<Float->Void> = null;
  public static var onShuffleChange:Null<Bool->Void> = null;
  public static var onRepeatModeChange:Null<MediaRepeatMode->Void> = null;

  static var initialized:Bool = false;

  /**
   * Binds SMTC to the active WinHx or process window (or a hidden host window if none exists).
   */
  public static function init(?appTitle:String):Bool
  {
    WinHx.onMediaEvent = handleNativeEvent;
    var ok = WinHxNative.mediaInit(WinHx.getNativeCallback(), appTitle ?? "") != 0;
    if (ok) initialized = true;
    return ok;
  }

  /**
   * Flushes queued SMTC callbacks on the caller thread when not using WinHx.run() or WinHx.pumpEvents().
   */
  public static function poll():Void
  {
    if (!initialized) return;
    WinHxNative.mediaPoll();
  }

  public static function setEnabled(enabled:Bool):Void
  {
    ensureInit();
    WinHxNative.mediaSetEnabled(enabled ? 1 : 0);
  }

  public static function setStatus(status:MediaPlaybackStatus):Void
  {
    ensureInit();
    WinHxNative.mediaSetStatus(status);
  }

  public static function setButtons(cfg:MediaButtons):Void
  {
    ensureInit();
    WinHxNative.mediaSetButtons(
      (cfg.play ?? false) ? 1 : 0,
      (cfg.pause ?? false) ? 1 : 0,
      (cfg.stop ?? false) ? 1 : 0,
      (cfg.next ?? false) ? 1 : 0,
      (cfg.previous ?? false) ? 1 : 0,
      (cfg.fastForward ?? false) ? 1 : 0,
      (cfg.rewind ?? false) ? 1 : 0,
      (cfg.record ?? false) ? 1 : 0,
      (cfg.channelUp ?? false) ? 1 : 0,
      (cfg.channelDown ?? false) ? 1 : 0
    );
  }

  public static function setPlaybackType(type:MediaPlaybackType):Void
  {
    ensureInit();
    WinHxNative.mediaSetPlaybackType(type);
  }

  public static function setMusic(info:MediaMusicInfo, autoUpdate:Bool = true):Void
  {
    ensureInit();
    var title:String = info.title;
    var artist:String = info.artist ?? "";
    var albumTitle:String = info.albumTitle ?? "";
    var albumArtist:String = info.albumArtist ?? "";
    var trackNumber:Int = info.trackNumber ?? 0;
    var albumTrackCount:Int = info.albumTrackCount ?? 0;
    var genresCsv:String = info.genres != null ? info.genres.join(",") : "";
    WinHxNative.mediaSetMusic(title, artist, albumTitle, albumArtist, trackNumber, albumTrackCount, genresCsv);
    if (autoUpdate) WinHxNative.mediaUpdateDisplay();
  }

  public static function setVideo(info:MediaVideoInfo, autoUpdate:Bool = true):Void
  {
    ensureInit();
    var title:String = info.title;
    var subtitle:String = info.subtitle ?? "";
    var genresCsv:String = info.genres != null ? info.genres.join(",") : "";
    WinHxNative.mediaSetVideo(title, subtitle, genresCsv);
    if (autoUpdate) WinHxNative.mediaUpdateDisplay();
  }

  public static function setThumbnailFile(path:String, autoUpdate:Bool = true):Void
  {
    ensureInit();
    WinHxNative.mediaSetThumbnailFile(path ?? "");
    if (autoUpdate) WinHxNative.mediaUpdateDisplay();
  }

  public static function setThumbnailBytes(bytes:Bytes, autoUpdate:Bool = true):Void
  {
    ensureInit();
    if (bytes == null || bytes.length <= 0)
    {
      clearThumbnail(autoUpdate);
      return;
    }
    var data = bytes.getData();
    var ptr:RawPointer<UInt8> = Pointer.arrayElem(data, 0).raw;
    WinHxNative.mediaSetThumbnailBytes(ptr, bytes.length);
    if (autoUpdate) WinHxNative.mediaUpdateDisplay();
  }

  public static function setThumbnailRgba(img:RgbaImage, autoUpdate:Bool = true):Void
  {
    ensureInit();
    if (img == null || img.width <= 0 || img.height <= 0 || img.rgba == null)
    {
      clearThumbnail(autoUpdate);
      return;
    }
    var data = img.rgba.getData();
    var ptr:RawPointer<UInt8> = Pointer.arrayElem(data, 0).raw;
    WinHxNative.mediaSetThumbnailRgba(img.width, img.height, ptr);
    if (autoUpdate) WinHxNative.mediaUpdateDisplay();
  }

  public static function clearThumbnail(autoUpdate:Bool = true):Void
  {
    ensureInit();
    WinHxNative.mediaClearThumbnail();
    if (autoUpdate) WinHxNative.mediaUpdateDisplay();
  }

  public static function updateDisplay():Void
  {
    ensureInit();
    WinHxNative.mediaUpdateDisplay();
  }

  public static function clearDisplay():Void
  {
    ensureInit();
    WinHxNative.mediaClearDisplay();
  }

  public static function setTimeline(positionMs:Float, durationMs:Float, startMs:Float = 0.0, ?minSeekMs:Float, ?maxSeekMs:Float):Void
  {
    ensureInit();
    WinHxNative.mediaSetTimeline(
      positionMs,
      durationMs,
      startMs,
      minSeekMs ?? startMs,
      maxSeekMs ?? durationMs
    );
  }

  public static function setShuffle(enabled:Bool):Void
  {
    ensureInit();
    WinHxNative.mediaSetShuffle(enabled ? 1 : 0);
  }

  public static function setRepeatMode(mode:MediaRepeatMode):Void
  {
    ensureInit();
    WinHxNative.mediaSetRepeatMode(mode);
  }

  public static function setPlaybackRate(rate:Float):Void
  {
    ensureInit();
    WinHxNative.mediaSetPlaybackRate(rate);
  }

  static function ensureInit():Void
  {
    if (!initialized) init();
  }

  static function handleNativeEvent(evt:WinHxEvent, payload:String):Void
  {
    switch (evt)
    {
      case MediaButton:
        var code = Std.parseInt(payload);
        if (code == null) return;
        var btn:MediaButton = code;
        if (onButton != null) onButton(btn);
        switch (btn)
        {
          case Play: if (onPlay != null) onPlay();
          case Pause: if (onPause != null) onPause();
          case Stop: if (onStop != null) onStop();
          case Next: if (onNext != null) onNext();
          case Previous: if (onPrevious != null) onPrevious();
          case FastForward: if (onFastForward != null) onFastForward();
          case Rewind: if (onRewind != null) onRewind();
          default:
        }
      case MediaSeek:
        var ms = Std.parseFloat(payload);
        if (!Math.isNaN(ms) && onSeek != null) onSeek(ms);
      case MediaRate:
        var rate = Std.parseFloat(payload);
        if (!Math.isNaN(rate) && onPlaybackRateChange != null) onPlaybackRateChange(rate);
      case MediaShuffle:
        if (onShuffleChange != null) onShuffleChange(payload == "1");
      case MediaRepeat:
        var mode = Std.parseInt(payload);
        if (mode != null && onRepeatModeChange != null) onRepeatModeChange(mode);
      default:
    }
  }
}
