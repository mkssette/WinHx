(function () {
  var isEs = document.documentElement.lang === "es";
  var root = typeof path_to_root === "string" ? path_to_root : "./";
  var seg = window.location.pathname.replace(/\/+$/, "").split("/").pop() || "";
  var file = (!seg || (isEs && seg === "es")) ? "index.html" : (seg.endsWith(".html") ? seg : seg + ".html");

  var enUrl = isEs ? root + "../" + file : root + file;
  var esUrl = isEs ? root + file : root + "es/" + file;

  var saved = localStorage.getItem("winhx_lang");
  if (!saved && !isEs) {
    var navLang = (navigator.language || "").toLowerCase();
    if (navLang.indexOf("es") === 0) {
      localStorage.setItem("winhx_lang", "es");
      window.location.replace(esUrl + window.location.hash);
      return;
    }
    localStorage.setItem("winhx_lang", "en");
  }

  if (isEs) {
    var searchInput = document.getElementById("mdbook-searchbar");
    if (searchInput) searchInput.placeholder = "Buscar en esta guía...";

    var setTip = function (sel, text) {
      var el = document.querySelector(sel);
      if (el) {
        el.title = text;
        el.setAttribute("aria-label", text);
      }
    };
    setTip("#mdbook-sidebar-toggle", "Mostrar u ocultar índice");
    setTip("#mdbook-theme-toggle", "Cambiar tema");
    setTip("#mdbook-search-toggle", "Buscar ( / )");
    setTip(".right-buttons a[href*='print.html']", "Imprimir guía");
    setTip(".right-buttons a[href*='github.com']", "Repositorio en GitHub");
    setTip("a.nav-chapters.previous", "Capítulo anterior");
    setTip("a.nav-chapters.next", "Siguiente capítulo");
  }

  var rightButtons = document.querySelector(".right-buttons");
  if (!rightButtons) return;

  var wrap = document.createElement("div");
  wrap.className = "winhx-lang-wrap";

  var btn = document.createElement("button");
  btn.type = "button";
  btn.className = "winhx-lang-btn";
  btn.textContent = (isEs ? "ES" : "EN") + " ▾";
  btn.title = isEs ? "Cambiar idioma" : "Switch language";
  btn.setAttribute("aria-haspopup", "true");
  btn.setAttribute("aria-expanded", "false");

  var menu = document.createElement("div");
  menu.className = "winhx-lang-menu";
  menu.setAttribute("role", "menu");

  var makeOption = function (code, label, href, current) {
    var a = document.createElement("a");
    a.href = href + window.location.hash;
    a.textContent = label;
    if (current) a.className = "current";
    a.addEventListener("click", function () {
      localStorage.setItem("winhx_lang", code);
    });
    return a;
  };

  menu.appendChild(makeOption("en", "English", enUrl, !isEs));
  menu.appendChild(makeOption("es", "Español", esUrl, isEs));

  btn.addEventListener("click", function (e) {
    e.stopPropagation();
    var open = menu.classList.toggle("open");
    btn.setAttribute("aria-expanded", open ? "true" : "false");
  });

  document.addEventListener("click", function () {
    menu.classList.remove("open");
    btn.setAttribute("aria-expanded", "false");
  });

  wrap.appendChild(btn);
  wrap.appendChild(menu);
  rightButtons.insertBefore(wrap, rightButtons.firstChild);
})();
