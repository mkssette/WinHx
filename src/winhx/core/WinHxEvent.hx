package winhx.core;

/** Event IDs sent back from native Windows controls to Haxe callbacks. */
enum abstract WinHxEvent(Int) from Int to Int
{
  var Click = 1;
  var Toggle = 2;
  var TextChanged = 3;
  var ComboChanged = 4;
  var NavChanged = 5;
  var DropFile = 6;
  var SliderChanged = 7;
  var CheckBox = 8;
  var NavBack = 9;
}
