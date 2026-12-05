// RookStudio's website: menus, the download's steps, the copy of a link, the guide's search. Everything else works
// without it.
(function () {
  "use strict";

  function closeMenus(except) {
    document.querySelectorAll("details.dd[open]").forEach(function (d) {
      if (d !== except) d.removeAttribute("open");
    });
  }

  document.addEventListener("click", function (e) {
    var menu = e.target.closest("details.dd");
    closeMenus(menu);

    // A language chosen in the menu is kept: the next visit of the home page does not follow the browser's.
    var lang = e.target.closest("a[data-lang]");
    if (lang) {
      try { localStorage.setItem("rs-lang", lang.getAttribute("data-lang")); } catch (err) { /* private mode */ }
    }

    // The home page's button: the download page starts the file and shows its first steps.
    var start = e.target.closest("a[data-start]");
    if (start && e.button === 0 && !e.ctrlKey && !e.metaKey && !e.shiftKey && !e.altKey) {
      e.preventDefault();
      location.href = start.getAttribute("data-dl") + "#start-" + start.getAttribute("data-start");
      return;
    }

    var copy = e.target.closest("button[data-copy]");
    if (copy) {
      var done = function () {
        var label = copy.querySelector("span");
        if (label) label.textContent = copy.getAttribute("data-done");
      };
      if (navigator.clipboard) navigator.clipboard.writeText(copy.getAttribute("data-copy")).then(done, done);
      else done();
    }
  });

  document.addEventListener("keydown", function (e) {
    if (e.key === "Escape") {
      var open = document.querySelector("details.dd[open]");
      if (open) {
        open.removeAttribute("open");
        open.querySelector("summary").focus();
      }
    }
    if (e.key === "/" && !/^(INPUT|TEXTAREA|SELECT)$/.test(document.activeElement.tagName)) {
      var input = document.querySelector("#search input");
      if (input) {
        e.preventDefault();
        input.focus();
      }
    }
  });

  var started = /^#start-(win|mac|linux)$/.exec(location.hash);
  if (started) {
    var card = document.getElementById(started[1]);
    var file = card && card.querySelector("a[data-file]");
    if (file) {
      document.getElementById("started-file").textContent = file.getAttribute("data-file");
      document.getElementById("started").hidden = false;
      card.classList.add("chosen");
      history.replaceState(null, "", location.pathname);
      location.assign(file.href);
    }
  }

  // Called when Pagefind's script has loaded (guide pages).
  window.rsSearch = function () {
    var el = document.getElementById("search");
    if (!el || !window.PagefindUI) return;
    new window.PagefindUI({
      element: "#search",
      showSubResults: true,
      showImages: false,
      resetStyles: false,
      translations: { placeholder: el.getAttribute("data-placeholder") }
    });
  };

  // On a phone, the guide's list of sections starts folded.
  if (window.matchMedia("(max-width: 760px)").matches) {
    document.querySelectorAll("details.secs[open]").forEach(function (d) { d.removeAttribute("open"); });
  }
})();
