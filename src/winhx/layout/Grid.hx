package winhx.layout;

import winhx.backend.WinHxNative;
import winhx.core.Widget;

/**
 * Table-like container made of rows and columns.
 * Add your columns and rows first, position each child with setGridCell(), then call add().
 */
class Grid extends Widget
{
  public function new()
  {
    super(WinHxNative.createGrid());
  }

  /**
   * Adds a column. Set star = true to share leftover width proportionally (like 1 and 2 for 1/3 vs 2/3),
   * or leave px <= 0 with star = false to shrink-wrap the column around its children.
   */
  public function addColumn(px:Float = 0, star:Bool = false):Grid
  {
    WinHxNative.gridAddCol(handle, px, star ? 1 : 0);
    return this;
  }

  /**
   * Adds a row. Same rules as addColumn(): fixed pixels, proportional star shares, or auto-fit when px <= 0.
   */
  public function addRow(px:Float = 0, star:Bool = false):Grid
  {
    WinHxNative.gridAddRow(handle, px, star ? 1 : 0);
    return this;
  }

  /** Attaches a child widget to the grid (set its row and column with child.setGridCell()). */
  public function add(child:Widget):Grid
  {
    WinHxNative.panelAdd(handle, child.handle);
    return this;
  }

  /** Removes all children from the grid. */
  public function clear():Void
  {
    WinHxNative.panelClear(handle);
  }
}
