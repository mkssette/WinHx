# Navegación y subpáginas

[`NavView`](../api/winhx/controls/NavView.html) arma una app con menú lateral, pila de subpáginas, transiciones animadas, botón de Atrás y encabezado [`BreadcrumbBar`](../api/winhx/controls/BreadcrumbBar.html).

## Pestañas del menú lateral

Registra las pestañas con un tag único, conecta `onSelectionChanged`, pon `nav` como raíz de la ventana y selecciona la primera pestaña:

```haxe
var nav = new NavView();
nav.addItem("home", "Inicio", WinSymbol.Home);
nav.addItem("settings", "Ajustes", WinSymbol.Settings);

var homePage = buildHomePage();
var settingsPage = buildSettingsPage();

nav.onSelectionChanged = (tag:String) -> switch (tag)
{
  case "home":
    nav.setRootPage("Inicio", homePage, "Resumen general", tag);
  case "settings":
    nav.setRootPage("Ajustes", settingsPage, "Preferencias", tag);
};

WinHx.setRoot(nav);
nav.selectTag("home");
```

Guardar tus vistas principales en variables (`homePage`, `settingsPage`) permite cambiar de pestaña sin perder lo que el usuario ya escribió o seleccionó.

## Subpáginas y breadcrumbs

Dentro de cualquier sección puedes abrir páginas anidadas con `pushSubpage()`:

```haxe
nav.pushSubpage(
  "Salida de audio",
  audioPanel,
  "Elige dispositivo",
  "audio",
  NavTransition.DrillIn,
  () -> trace("entró a audio"),
  () -> trace("salió de audio")
);
```

`NavView` se encarga de todo lo demás:
- Actualiza el `BreadcrumbBar` de arriba (`Ajustes > Salida de audio`).
- Al hacer clic en cualquier paso anterior de la ruta, regresa directo a ese nivel.
- Muestra y habilita automáticamente el botón de Atrás (`autoBackButton` / `backButtonMode`).
- Permite volver desde código con `nav.goBack()`, `nav.popToIndex(idx)` o `nav.popToRoot()`.

Si necesitas interceptar el botón de Atrás (por ejemplo, para confirmar cambios sin guardar), asigna `nav.onBackRequested` y devuelve `true` para cancelar el regreso.
