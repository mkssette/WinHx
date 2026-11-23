package winhx.layout;

import winhx.backend.WinHxNative;
import winhx.core.Widget;

class ScrollViewer extends Widget
{
  public function new()
  {
    super(WinHxNative.createScrollViewer());
  }

  public function setContent(child:Widget):ScrollViewer
  {
    WinHxNative.scrollSetContent(handle, child.handle);
    return this;
  }
}
