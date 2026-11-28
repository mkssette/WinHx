package winhx.controls;

import winhx.WinHx;
import winhx.backend.WinHxNative;
import winhx.core.NavPage;
import winhx.core.Widget;
import winhx.core.WinHxEvent;

class NavView extends Widget
{
  public var onSelectionChanged:Null<String->Void> = null;
  // Return true to cancel default stack pop.
  public var onBackRequested:Null<Void->Bool> = null;
  public var onNavigated:Null<NavPage->Void> = null;
  public var autoBackButton:Bool = true;
  public var backButtonMode:NavBackVisibility = NavBackVisibility.Auto;
  public var autoBreadcrumb(default, set):Bool = true;
  public var breadcrumb(default, null):Null<BreadcrumbBar> = null;

  public var canGoBack(get, never):Bool;
  public var depth(get, never):Int;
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

  public function setContent(child:Widget, transition:NavTransition = NavTransition.Entrance):Void
  {
    WinHxNative.navSetContentTransition(handle, child.handle, transition);
  }

  public function setRootPage(title:String, content:Widget, ?subtitle:String, ?tag:String, transition:NavTransition = NavTransition.Entrance, ?onEnter:Void->Void, ?onLeave:Void->Void):Void
  {
    notifyLeave(currentPage);

    var page:NavPage = { title: title, content: content, subtitle: subtitle, tag: tag, onEnter: onEnter, onLeave: onLeave };
    stack = [page];
    applyCurrentPage(transition);
  }

  public function pushSubpage(title:String, content:Widget, ?subtitle:String, ?tag:String, transition:NavTransition = NavTransition.DrillIn, ?onEnter:Void->Void, ?onLeave:Void->Void):Void
  {
    notifyLeave(currentPage);

    var page:NavPage = { title: title, content: content, subtitle: subtitle, tag: tag, onEnter: onEnter, onLeave: onLeave };
    stack.push(page);
    applyCurrentPage(transition);
  }

  public function goBack(transition:NavTransition = NavTransition.Back):Bool
  {
    if (!canGoBack) return false;
    notifyLeave(stack.pop());
    applyCurrentPage(transition);
    return true;
  }

  public function popToIndex(index:Int, transition:NavTransition = NavTransition.Back):Bool
  {
    if (index < 0 || index >= stack.length - 1) return false;
    notifyLeave(currentPage);
    stack.resize(index + 1);
    applyCurrentPage(transition);
    return true;
  }

  public function popToRoot(transition:NavTransition = NavTransition.Back):Bool
  {
    return popToIndex(0, transition);
  }

  public function setBackButton(visibility:NavBackVisibility, enabled:Bool):Void
  {
    WinHxNative.navSetBackButton(handle, visibility, enabled ? 1 : 0);
  }

  public function setHeader(?header:Widget):Void
  {
    WinHxNative.navSetHeader(handle, header != null ? header.handle : 0);
  }

  public function selectTag(tag:String):Void
  {
    WinHxNative.navSelectTag(handle, tag);
  }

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
