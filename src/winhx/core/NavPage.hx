package winhx.core;

/** Slide/fade animations used when NavView switches between pages. */
enum abstract NavTransition(Int) from Int to Int
{
  var None = 0;
  var DrillIn = 1;
  var Back = 2;
  var Entrance = 3;
}

/** Controls when the top-left Back button inside NavView is shown. */
enum abstract NavBackVisibility(Int) from Int to Int
{
  var Collapsed = 0;
  var Visible = 1;
  /** Shows the button automatically only when there is a previous page to go back to. */
  var Auto = 2;
}

/** One entry stored in a NavView page stack. */
typedef NavPage =
{
  var title:String;
  var content:Widget;
  @:optional var subtitle:String;
  @:optional var tag:String;
  /** Called right after this page becomes visible. */
  @:optional var onEnter:Void->Void;
  /** Called right before leaving this page. */
  @:optional var onLeave:Void->Void;
}
