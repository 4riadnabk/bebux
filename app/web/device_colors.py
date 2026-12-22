#!/usr/bin/env python3
"""The emulator in the FM-1's own colours: an off-white body, black knobs, blue buttons and a blue keybed.

    python3 app/web/device_colors.py app/build/emu/index.html     (after tools/build.py app --web)

fm1-base's page draws a dark panel; this adds, after the page's script, a short script that recolours the drawing
the page has just made, and the light colours as CSS. fm1-base itself is left as it is.
"""
import sys

CSS = """<style id="bebux-device">
:root { --ground: #e7ebf0; --accent: #3f6082; --card: #f7f8fa; --panel-lit: #f6f1e4; --panel-lit-ink: #2e4b68;
        --panel-lit-white: #a9c3e0; --panel-lit-black: #d7e5f4; --panel-dim: #5d7fa3; --panel-dim-white: #6f8fb1;
        --panel-dim-black: #7a99b9; }
@media (prefers-color-scheme: dark) { :root:not([data-theme="light"]) { --ground: #161a20; --accent: #8fb3da; --card: #20262e; } }
:root[data-theme="dark"] { --ground: #161a20; --accent: #8fb3da; --card: #20262e; }
.start { background: rgba(30, 45, 65, .16); }
.start button { background: #3f6082; color: #ffffff; }
</style>
"""

SCRIPT = """<script id="bebux-device-colors">
(function () {                         /* the FM-1's colours, over fm1-base's drawing (web/fm1panel.js) */
  const svg = document.getElementById("panel");
  if (!svg) return;
  const BODY = "#f1f0ec", EDGE = "#d6d3cb", KNOB_BED = "#e1dfd8", BTN = "#3f6082", BTN_EDGE = "#33506e",
        BTN_TRAY = "#6584a6", KEYBED = "#3d5d7b", KEY_W = "#5a7b9e", KEY_B = "#53739a", ON_BODY = "#3b3f45",
        ON_BLUE = "#ffffff";
  const fill = (e) => (e.getAttribute("fill") || "").toLowerCase();
  svg.querySelectorAll("rect, circle").forEach((e) => {
    const f = fill(e), w = +e.getAttribute("width") || 0;
    if (f === "#3a3d42") { e.setAttribute("fill", BODY); e.setAttribute("stroke", EDGE); e.setAttribute("stroke-width", 3); }
    else if (f === "#26282c" && e.tagName === "circle") e.setAttribute("fill", KNOB_BED);       // around each knob
    else if (f === "#26282c" && w > 900) e.setAttribute("fill", KEYBED);                        // the keys' bed
    else if (f === "#26282c" && w > 300) e.setAttribute("fill", BTN_TRAY);                      // the 12 buttons
    else if (f === "#26282c") e.setAttribute("fill", BODY);                                     // OCT- OCT+: on the body
    else if (f === "#2e3135") { e.setAttribute("fill", BTN); e.setAttribute("stroke", BTN_EDGE); }
    else if (f === "#d9dadc") e.setAttribute("fill", KEY_W);
    else if (f === "#c9cacd") e.setAttribute("fill", KEY_B);
  });
  svg.querySelectorAll("text").forEach((t) => {        /* white on the buttons, dark grey on the body */
    const g = t.parentNode, face = g && g.querySelector && g.querySelector(".btnface");
    t.setAttribute("fill", face ? ON_BLUE : ON_BODY);
  });
})();
</script>
"""


def main():
    path = sys.argv[1]
    with open(path, encoding="utf-8") as f:
        page = f.read()
    if "bebux-device-colors" in page:
        return
    if "</head>" not in page or "</body>" not in page:
        sys.exit("device_colors: %s is not the emulator's page" % path)
    page = page.replace("</head>", CSS + "</head>", 1)
    i = page.rfind("</body>")
    page = page[:i] + SCRIPT + page[i:]
    with open(path, "w", encoding="utf-8") as f:
        f.write(page)
    print("device_colors: the FM-1's colours in", path)


if __name__ == "__main__":
    main()
