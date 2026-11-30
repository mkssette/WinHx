package winhx.controls;

import winhx.WinHx;
import winhx.backend.WinHxNative;
import winhx.core.NavPage;
import winhx.core.Widget;
import winhx.core.WinHxEvent;

/**
 * Main app shell with a collapsible left sidebar, a content area, a Back button, and a BreadcrumbBar header.
 * Keeps a page stack per tab so you can drill into subpages and walk back through them.
 */
class NavView extends Widget
{
  /** Fires when the user picks a sidebar item, passing the item's tag string. */
  public var onSelectionChanged:Null<String->Void> = null;

  /** Return true to cancel the default goBack() action when the Back button is clicked. */
  public var onBackRequested:Null<Void->Bool> = null;

  /** Fires whenever the displayed page changes (root switch, push, or back). */
  public var onNavigated:Null<NavPage->Void> = null;

  /** When true, NavView updates the Back button automatically based on stack depth. */
  public var autoBackButton:Bool = true;

  /** Controls whether the Back button hides automatically or stays visible/collapsed. */
  public var backButtonMode:NavBackVisibility = NavBackVisibility.Auto;

  /** When true, NavView draws and updates the top BreadcrumbBar header from the page stack. */
  public var autoBreadcrumb(default, set):Bool = true;

  /** Header BreadcrumbBar created by NavView when autoBreadcrumb is enabled. */
  public var breadcrumb(default, null):Null<BreadcrumbBar> = null;

  /** True when there is at least one parent page above the current subpage to return to. */
  public var canGoBack(get, never):Bool;

  /** Number of pages currently on the navigation stack (1 means you're on a root page). */
  public var depth(get, never):Int;

  /** The page currently shown inside the content area. */
  public var currentPage(get, never):Null<NavPage>;

  var stack:Array<NavPage> = [];

  public function new()
  {
    super(WinHxNative.createNavView());
    WinHx.registerHandler(handle, (evt, payload) ->
    {
      if (evt == WinHxEvent.NavChanged && onSelectionChanged != null)
      {
        onSelectionChanged(payload);
        return;
      }
      if (evt == WinHxEvent.NavBack)
      {
        if (onBackRequested != null && onBackRequested()) return;
        goBack();
      }
    });
  }

  /** Adds a button to the left sidebar menu with an ID tag, label, and optional icon. */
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

  /** Swaps the right-side content directly without touching the page stack or breadcrumbs. */
  public function setContent(child:Widget, transition:NavTransition = NavTransition.Entrance):Void
  {
    WinHxNative.navSetContentTransition(handle, child.handle, transition);
  }

  /** Clears the current page stack and sets a new top-level tab page. Usually called inside onSelectionChanged. */
  public function setRootPage(title:String, content:Widget, ?subtitle:String, ?tag:String, transition:NavTransition = NavTransition.Entrance, ?onEnter:Void->Void, ?onLeave:Void->Void):Void
  {
    notifyLeave(currentPage);

    var page:NavPage = { title: title, content: content, subtitle: subtitle, tag: tag, onEnter: onEnter, onLeave: onLeave };
    stack = [page];
    applyCurrentPage(transition);
  }

  /** Opens a child page on top of the current one, updating the breadcrumb trail and Back button. */
  public function pushSubpage(title:String, content:Widget, ?subtitle:String, ?tag:String, transition:NavTransition = NavTransition.DrillIn, ?onEnter:Void->Void, ?onLeave:Void->Void):Void
  {
    notifyLeave(currentPage);

    var page:NavPage = { title: title, content: content, subtitle: subtitle, tag: tag, onEnter: onEnter, onLeave: onLeave };
    stack.push(page);
    applyCurrentPage(transition);
  }

  /** Steps back one page if possible. Returns false when already at the root page. */
  public function goBack(transition:NavTransition = NavTransition.Back):Bool
  {
    if (!canGoBack) return false;
    notifyLeave(stack.pop());
    applyCurrentPage(transition);
    return true;
  }

  /** Jumps back directly to an earlier page in the stack by index (0 is the root page). */
  public function popToIndex(index:Int, transition:NavTransition = NavTransition.Back):Bool
  {
    if (index < 0 || index >= stack.length - 1) return false;
    notifyLeave(currentPage);
    stack.resize(index + 1);
    applyCurrentPage(transition);
    return true;
  }

  /** Jumps all the way back to the root page of the current tab. */
  public function popToRoot(transition:NavTransition = NavTransition.Back):Bool
  {
    return popToIndex(0, transition);
  }

  /** Manually sets whether the Back button is visible and clickable. */
  public function setBackButton(visibility:NavBackVisibility, enabled:Bool):Void
  {
    WinHxNative.navSetBackButton(handle, visibility, enabled ? 1 : 0);
  }

  /** Replaces the header widget above the page content (pass null to clear it). */
  public function setHeader(?header:Widget):Void
  {
    WinHxNative.navSetHeader(handle, header != null ? header.handle : 0);
  }

  /** Programmatically selects a sidebar tab by its tag and fires onSelectionChanged. */
  public function selectTag(tag:String):Void
  {
    WinHxNative.navSelectTag(handle, tag);
  }

  /** Sets how wide the expanded left sidebar is in pixels. */
  public function setPaneWidth(w:Float):Void
  {
    WinHxNative.navSetPaneWidth(handle, w);
  }

  function notifyLeave(page:Null<NavPage>):Void
  {
    if (page != null && page.onLeave != null) page.onLeave();
  }

  function applyCurrentPage(transition:NavTransition):Void
  {
    var page = currentPage;
    if (page == null) return;

    WinHxNative.navSetContentTransition(handle, page.content.handle, transition);
    syncBackButton();
    syncBreadcrumb();

    if (page.onEnter != null) page.onEnter();
    if (onNavigated != null) onNavigated(page);
  }

  function syncBackButton():Void
  {
    if (!autoBackButton) return;
    var vis = switch (backButtonMode)
    {
      case Auto: canGoBack ? NavBackVisibility.Visible : NavBackVisibility.Collapsed;
      default: backButtonMode;
    };
    setBackButton(vis, canGoBack);
  }

  function ensureBreadcrumb():Void
  {
    if (breadcrumb != null) return;
    breadcrumb = new BreadcrumbBar(26.0);
    breadcrumb.setMargin(20, 12, 20, 6);
    breadcrumb.onItemClick = idx -> popToIndex(idx);
    setHeader(breadcrumb);
  }

  function syncBreadcrumb():Void
  {
    if (!autoBreadcrumb) return;
    ensureBreadcrumb();
    var titles = [for (p in stack) p.title];
    var page = currentPage;
    breadcrumb.setItems(titles, page != null ? page.subtitle : null);
  }

  function set_autoBreadcrumb(v:Bool):Bool
  {
    autoBreadcrumb = v;
    if (!v)
    {
      setHeader(null);
      return false;
    }
    if (stack.length > 0) syncBreadcrumb();
    return true;
  }

  inline function get_canGoBack():Bool
  {
    return stack.length > 1;
  }

  inline function get_depth():Int
  {
    return stack.length;
  }

  inline function get_currentPage():Null<NavPage>
  {
    return stack.length > 0 ? stack[stack.length - 1] : null;
  }
}
