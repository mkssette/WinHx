package winhx.core;

/**
 * Window title bar style.
 * Classic uses the standard Windows frame; Modern lets your UI extend behind the caption buttons.
 */
enum abstract WindowTitleBar(Int) from Int to Int
{
  var Classic = 0;
  var Modern = 1;
}
