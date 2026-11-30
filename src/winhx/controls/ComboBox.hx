package winhx.controls;

import winhx.WinHx;
import winhx.backend.WinHxNative;
import winhx.core.Widget;
import winhx.core.WinHxEvent;

/**
 * Dropdown menu for picking one option from a list of strings.
 */
class ComboBox extends Widget
{
  /** List of choices currently loaded in the dropdown. */
  public var items:Array<String> = [];

  /** Zero-based index of the currently selected option. */
  public var selectedIndex(get, set):Int;

  /** String text of the currently selected option. */
  public var selectedValue(get, never):String;

  /** Fires when the user picks a different item, passing (index, text). */
  public var onChange:Null<Int->String->Void> = null;

  public function new(items:Array<String>, initialIndex:Int = 0, ?onChange:Int->String->Void)
  {
    super(WinHxNative.createCombo());
    this.onChange = onChange;
    setItems(items, initialIndex);
    WinHx.registerHandler(handle, (evt, _) ->
    {
      if (evt == WinHxEvent.ComboChanged && this.onChange != null)
      {
        this.onChange(selectedIndex, selectedValue);
      }
    });
  }

  /** Replaces all options in the dropdown and selects selectIdx. Empty arrays default to a "(none)" placeholder. */
  public function setItems(newItems:Array<String>, selectIdx:Int = 0):Void
  {
    items = newItems.length > 0 ? newItems : ["(none)"];
    WinHxNative.comboClear(handle);
    for (it in items) WinHxNative.comboAdd(handle, it);
    selectedIndex = selectIdx;
  }

  function get_selectedIndex():Int return WinHxNative.comboSelected(handle);

  function set_selectedIndex(idx:Int):Int
  {
    var clamped:Int = idx < 0 ? 0 : (idx >= items.length ? items.length - 1 : idx);
    WinHxNative.comboSelect(handle, clamped);
    return clamped;
  }

  function get_selectedValue():String
  {
    var i:Int = selectedIndex;
    return (i >= 0 && i < items.length) ? items[i] : "";
  }
}
