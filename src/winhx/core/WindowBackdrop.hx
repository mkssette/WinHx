package winhx.core;

/**
 * Background material behind the window.
 * Mica and TabbedMica fall back to Acrylic automatically on Windows 10.
 */
enum WindowBackdrop
{
  Solid;
  Mica;
  Acrylic;
  TabbedMica;
}
