package winhx.layout;

import winhx.backend.WinHxNative;
import winhx.core.Widget;

/**
 * Wraps one child widget in a vertically scrollable area when content is taller than the window.
 */
class ScrollViewer extends Widget
{
  public function new()
  {
    super(WinHxNative.createScrollViewer());
  }

  /** Sets the scrollable child (usually a vertical StackPanel). */
  public function setContent(child:Widget):ScrollViewer
  {
    WinHxNative.scrollSetContent(handle, child.handle);
    return this;
  }
}
