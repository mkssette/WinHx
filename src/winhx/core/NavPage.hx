package winhx.core;

enum abstract NavTransition(Int) from Int to Int
{
  var None = 0;
  var DrillIn = 1;
  var Back = 2;
  var Entrance = 3;
}

enum abstract NavBackVisibility(Int) from Int to Int
{
  var Collapsed = 0;
  var Visible = 1;
  var Auto = 2;
}

typedef NavPage =
{
  var title:String;
  var content:Widget;
  @:optional var subtitle:String;
  @:optional var tag:String;
  @:optional var onEnter:Void->Void;
  @:optional var onLeave:Void->Void;
}
