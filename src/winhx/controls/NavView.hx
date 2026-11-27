package winhx.controls;

import winhx.WinHx;
import winhx.backend.WinHxNative;
import winhx.core.Widget;
import winhx.core.WinHxEvent;

class NavView extends Widget
{
  public var onSelectionChanged:Null<String->Void> = null;

  public function new()
  {
    super(WinHxNative.createNavView());
    WinHx.registerHandler(handle, (evt, payload) ->
    {
      if (evt == WinHxEvent.NavChanged && onSelectionChanged != null) onSelectionChanged(payload);
    });
  }

  public function addItem(tag:String, label:String, ?icon:WinSymbol, ?fontFamily:String):Widget
  {
    var item = new Widget(WinHxNative.createNavItem(tag, label));
    if (icon != null)
    {
      var g:String = icon;
      WinHxNative.navItemSetIcon(item.handle, g);
    }
    if (fontFamily != null) item.setFont(fontFamily, 14, false);
    WinHxNative.navAddItem(handle, item.handle);
    return item;
  }

  public function setContent(child:Widget):Void
  {
    WinHxNative.navSetContent(handle, child.handle);
  }

  public function selectTag(tag:String):Void
  {
    WinHxNative.navSelectTag(handle, tag);
  }

  public function setPaneWidth(w:Float):Void
  {
    WinHxNative.navSetPaneWidth(handle, w);
  }
}
