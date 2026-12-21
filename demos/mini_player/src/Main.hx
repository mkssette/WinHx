import audio.Id3Parser;
import audio.LimePlayer;
import haxe.Timer;
import haxe.io.Path;
import winhx.WinHx;
import winhx.backend.WinHxNative;
import winhx.controls.Button;
import winhx.controls.ButtonKind;
import winhx.controls.Icon;
import winhx.controls.Slider;
import winhx.controls.TextBlock;
import winhx.controls.WinSymbol;
import winhx.core.Widget;
import winhx.core.WindowBackdrop;
import winhx.layout.Border;
import winhx.layout.Grid;
import winhx.layout.StackPanel;
import winhx.media.MediaControls;

class Main
{
  static var player:LimePlayer;
  static var isPlaying:Bool = false;
  static var isPaused:Bool = false;
  static var syncingSlider:Bool = false;
  static var isDark:Bool = true;

  static var coverBorder:Border;
  static var coverPlaceholder:Icon;
  static var titleLabel:TextBlock;
  static var artistLabel:TextBlock;
  static var timeLabel:TextBlock;
  static var progressSlider:Slider;
  static var playPauseBtn:Button;
  static var playPauseIcon:Icon;

  static function main():Void
  {
    var winId:Int = WinHx.initWindow("WinHx Audio Player", 580, 134, null, false, false);
    WinHx.setBackdrop(WindowBackdrop.Mica);
    isDark = WinHx.isSystemDark();

    player = new LimePlayer();

    WinHx.onDropFile = (path:String) ->
    {
      if (!isSupportedAudio(path)) return;
      loadAndPlay(path);
    };

    buildUi();
    initMediaControls();
    WinHxNative.showWindow(winId);

    var lastPoll:Float = Timer.stamp();
    while (WinHx.pumpEvents())
    {
      var now:Float = Timer.stamp();
      if (now - lastPoll >= 0.2)
      {
        lastPoll = now;
        updatePlaybackState();
      }
      Sys.sleep(0.016);
    }

    player.shutdown();
  }

  static function buildUi():Void
  {
    var shellBg:Int = isDark ? 0xD8202026 : 0xD8F3F3F5;
    var coverBg:Int = isDark ? 0x992D2D36 : 0xCCFFFFFF;
    var borderCol:Int = isDark ? 0x22FFFFFF : 0x18000000;
    var primaryFg:Int = isDark ? 0xFFFFFFFF : 0xFF18181B;
    var mutedFg:Int = isDark ? 0xFFB0B0BC : 0xFF52525B;

    var root:Grid = new Grid();
    root.addColumn(68, false); 
    root.addColumn(1, true);   
    root.addColumn(256, false); 
    root.addRow(1, true);

  
    coverPlaceholder = new Icon(WinSymbol.MusicNote, 26);
    coverPlaceholder.setForeground(mutedFg);
    coverPlaceholder.setAlignment(HAlign.Center, VAlign.Center);

    coverBorder = new Border();
    coverBorder.setSize(64, 64);
    coverBorder.setBackground(coverBg);
    coverBorder.setBorder(borderCol, 1, 8);
    coverBorder.setChild(coverPlaceholder);
    coverBorder.setAlignment(HAlign.Left, VAlign.Center);
    coverBorder.setGridCell(0, 0);
    root.add(coverBorder);

    var infoStack:StackPanel = new StackPanel(true, 2);
    infoStack.setAlignment(HAlign.Stretch, VAlign.Center);
    infoStack.setMargin(10, 0, 12, 0);

    titleLabel = new TextBlock("No track loaded");
    titleLabel.setFont("Segoe UI", 15, true);
    titleLabel.setForeground(primaryFg);

    artistLabel = new TextBlock("Drop or open an MP3");
    artistLabel.setFont("Segoe UI", 12);
    artistLabel.setForeground(mutedFg);

    infoStack.add(titleLabel).add(artistLabel);
    infoStack.setGridCell(0, 1);
    root.add(infoStack);


    var rightStack:StackPanel = new StackPanel(true, 6);
    rightStack.setAlignment(HAlign.Stretch, VAlign.Center);

    progressSlider = new Slider(0.0, 100.0, 0.0, 1.0, (val:Float) ->
    {
      if (syncingSlider || !player.isOpen) return;
      seekPlayback(Std.int(val * 0.01 * player.lengthMs));
    });

    var controlsRow:Grid = new Grid();
    controlsRow.addColumn(1, true);
    controlsRow.addColumn(50, false);
    controlsRow.addColumn(52, false);
    controlsRow.addRow(0, false);

    timeLabel = new TextBlock("00:00");
    timeLabel.setFont("Segoe UI", 11);
    timeLabel.setForeground(mutedFg);
    timeLabel.setAlignment(HAlign.Left, VAlign.Center);
    timeLabel.setGridCell(0, 0);

    var openBtn:Button = new Button("", openFileDialog);
    openBtn.setContent(new Icon(WinSymbol.Folder, 14));
    openBtn.setWidth(44);
    openBtn.setGridCell(0, 1);

    playPauseIcon = new Icon(WinSymbol.PlaySolid, 14);
    playPauseBtn = new Button("", togglePlayPause, ButtonKind.Accent);
    playPauseBtn.setContent(playPauseIcon);
    playPauseBtn.setWidth(48);
    playPauseBtn.setGridCell(0, 2);

    controlsRow.add(timeLabel).add(openBtn).add(playPauseBtn);
    rightStack.add(progressSlider).add(controlsRow);
    rightStack.setGridCell(0, 2);
    root.add(rightStack);

    var shell:Border = new Border();
    shell.setPadding(14, 12, 14, 12);
    shell.setBackground(shellBg);
    shell.setChild(root);

    WinHx.setRoot(shell);
  }

  static function openFileDialog():Void
  {
    var path:String = WinHx.openFile("Select Audio File", "Audio Files", "*.mp3;*.ogg;*.wav;*.flac");
    if (path == "") return;
    loadAndPlay(path);
  }

  static function loadAndPlay(path:String):Void
  {
    if (!player.open(path))
    {
      artistLabel.text = player.lastError != "" ? player.lastError : "Failed to open file";
      return;
    }

    var meta:TrackMeta = Id3Parser.read(path);
    titleLabel.text = meta.title;
    artistLabel.text = meta.artist;

    if (meta.coverPath != "")
    {
      coverBorder.setBackgroundImage(meta.coverPath, 1.0);
      coverPlaceholder.setVisible(false);
    }
    else
    {
      var coverBg:Int = isDark ? 0x992D2D36 : 0xCCFFFFFF;
      coverBorder.setBackground(coverBg);
      coverPlaceholder.setVisible(true);
    }

    player.play();
    isPlaying = true;
    isPaused = false;
    playPauseIcon.glyph = WinSymbol.Pause;
    updateTimeText(0, player.lengthMs);
    syncSlider(0);

    MediaControls.setMusic({title: meta.title, artist: meta.artist}, false);
    if (meta.coverPath != "") MediaControls.setThumbnailFile(meta.coverPath);
    else MediaControls.clearThumbnail();
    MediaControls.setStatus(Playing);
    MediaControls.setTimeline(0, player.lengthMs);
  }

  static function initMediaControls():Void
  {
    MediaControls.init("WinHx Audio Player");
    MediaControls.setButtons({play: true, pause: true, stop: true, previous: true});
    MediaControls.setStatus(Closed);
    MediaControls.onPlay = () -> if (player.isOpen && (!isPlaying || isPaused)) resumePlayback();
    MediaControls.onPause = () -> if (player.isOpen && isPlaying && !isPaused) pausePlayback();
    MediaControls.onStop = stopPlayback;
    MediaControls.onPrevious = () -> if (player.isOpen) seekPlayback(0);
    MediaControls.onSeek = (posMs:Float) -> if (player.isOpen) seekPlayback(Std.int(posMs));
  }

  static function pausePlayback():Void
  {
    player.pause();
    isPaused = true;
    playPauseIcon.glyph = WinSymbol.PlaySolid;
    MediaControls.setStatus(Paused);
    MediaControls.setTimeline(player.getPositionMs(), player.lengthMs);
  }

  static function resumePlayback():Void
  {
    if (isPaused) player.resume();
    else player.play();

    isPlaying = true;
    isPaused = false;
    playPauseIcon.glyph = WinSymbol.Pause;
    MediaControls.setStatus(Playing);
    MediaControls.setTimeline(player.getPositionMs(), player.lengthMs);
  }

  static function stopPlayback():Void
  {
    if (!player.isOpen) return;
    player.stop();
    isPlaying = false;
    isPaused = false;
    playPauseIcon.glyph = WinSymbol.PlaySolid;
    updateTimeText(0, player.lengthMs);
    syncSlider(0);
    MediaControls.setStatus(Stopped);
    MediaControls.setTimeline(0, player.lengthMs);
  }

  static function seekPlayback(targetMs:Int):Void
  {
    var clamped:Int = targetMs < 0 ? 0 : (targetMs > player.lengthMs ? player.lengthMs : targetMs);
    player.seek(clamped, isPlaying && !isPaused);
    updateTimeText(clamped, player.lengthMs);
    syncSlider(calcPercent(clamped, player.lengthMs));
    MediaControls.setTimeline(clamped, player.lengthMs);
  }

  static function togglePlayPause():Void
  {
    if (!player.isOpen)
    {
      openFileDialog();
      return;
    }

    if (isPlaying && !isPaused)
    {
      pausePlayback();
      return;
    }

    resumePlayback();
  }

  static function updatePlaybackState():Void
  {
    if (!player.isOpen || !isPlaying || isPaused) return;

    if (player.consumeCompleted())
    {
      stopPlayback();
      return;
    }

    var posMs:Int = player.getPositionMs();
    updateTimeText(posMs, player.lengthMs);
    syncSlider(calcPercent(posMs, player.lengthMs));
    MediaControls.setTimeline(posMs, player.lengthMs);
  }

  static function updateTimeText(posMs:Int, totalMs:Int):Void
  {
    timeLabel.text = '${formatTime(posMs)} / ${formatTime(totalMs)}';
  }

  static function syncSlider(pct:Int):Void
  {
    syncingSlider = true;
    progressSlider.value = pct;
    syncingSlider = false;
  }

  static function calcPercent(part:Int, total:Int):Int
  {
    if (total <= 0 || part <= 0) return 0;
    if (part >= total) return 100;

    var target:Float = part * 100.0;
    var low:Int = 0;
    var high:Int = 100;
    while (low < high)
    {
      var mid:Int = (low + high + 1) >> 1;
      if (mid * total <= target) low = mid;
      else high = mid - 1;
    }
    return low;
  }

  static function formatTime(ms:Int):String
  {
    if (ms <= 0) return "00:00";
    var secs:Int = Std.int(ms * 0.001);
    var mins:Int = 0;
    while (secs >= 60)
    {
      secs -= 60;
      mins++;
    }
    var mStr:String = mins < 10 ? '0$mins' : '$mins';
    var sStr:String = secs < 10 ? '0$secs' : '$secs';
    return '$mStr:$sStr';
  }

  static function isSupportedAudio(path:String):Bool
  {
    var ext:String = Path.extension(path).toLowerCase();
    return ext == "mp3" || ext == "ogg" || ext == "wav" || ext == "flac";
  }
}
