# Navigation & Subpages

[`NavView`](api/winhx/controls/NavView.html) sets up a classic Windows sidebar app with built-in subpage navigation, animated transitions, a Back button, and a [`BreadcrumbBar`](api/winhx/controls/BreadcrumbBar.html) header.

## Sidebar tabs

Add items by tag, wire `onSelectionChanged`, attach `nav` as the window root, and select the first tab:

```haxe
var nav = new NavView();
nav.addItem("home", "Home", WinSymbol.Home);
nav.addItem("settings", "Settings", WinSymbol.Settings);

var homePage = buildHomePage();
var settingsPage = buildSettingsPage();

nav.onSelectionChanged = (tag:String) -> switch (tag)
{
  case "home":
    nav.setRootPage("Home", homePage, "Overview and status", tag);
  case "settings":
    nav.setRootPage("Settings", settingsPage, "Preferences", tag);
};

WinHx.setRoot(nav);
nav.selectTag("home");
```

Keeping your root pages in variables (`homePage`, `settingsPage`) lets users switch tabs without losing what they typed or selected.

## Subpages and breadcrumbs

Inside any tab, push child routes onto the stack with `pushSubpage()`:

```haxe
nav.pushSubpage(
  "Audio Output",
  audioPanel,
  "Select playback device",
  "audio",
  NavTransition.DrillIn,
  () -> trace("entered audio"),
  () -> trace("left audio")
);
```

`NavView` handles the rest automatically:
- Updates the top `BreadcrumbBar` (`Settings > Audio Output`).
- Clicking any earlier item in the breadcrumb jumps back to that level.
- Shows and enables the top-left Back button automatically (`autoBackButton` / `backButtonMode`).
- Lets you navigate from code via `nav.goBack()`, `nav.popToIndex(idx)`, or `nav.popToRoot()`.

If you want to intercept the Back button (for example, to warn about unsaved changes), assign `nav.onBackRequested` and return `true` to cancel going back.
