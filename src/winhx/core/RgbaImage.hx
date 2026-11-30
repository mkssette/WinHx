package winhx.core;

import haxe.io.Bytes;

/** Raw image pixels returned by WinHx.loadPngRgba and accepted by savePngRgba (4 bytes per pixel: R, G, B, A). */
typedef RgbaImage = {
  var width:Int;
  var height:Int;
  var rgba:Bytes;
}
