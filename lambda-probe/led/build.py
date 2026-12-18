#!/usr/bin/env python3
"""LED probes (Andy: λ Ebb needs LEDs, and an LED you click to cycle through three settings,
each with its own colour).

Every variant has the same slot (four arrows 2 x 2 and the pop-out button, no detail panel) and
a 48 x 90 pop-out window with a full-window background picture, the Offset knob and:

  drawn    Probe LED Drawn: LEDs painted by live drawings (led_row.sksl, led_one.sksl), green
           for positive and red for negative, transparent outside the LED. Over the background
           picture: does the picture show around them? Is a full-window SVG drawn?
  svgsize  Probe SVG Size: how an SVG's own width and height decide its drawn size: the
           background at 10x its size, and one circle at 8, 24, 48 and 200 px and with no
           size, each in a 12 x 12 rect (and one 20 x 8).
  button   Probe LED Button: a clean mock-up of LED buttons (A to E) on a 48 x 60 plate whose
           background uses 4 viewBox units per grid unit and outlines every control's rect.
  click    Probe LED Click: round LED buttons in the clones' style, the LED drawn over or under
           a popup, on a drawn plate; and popups 3, 2 and 6 alone, to see if one click steps.
  cycle-read, cycle-count
           Probe Cycle Read and Probe Cycle Count: an LED clicked to cycle a three-way Mode, as
           in Polarity's Step Sequencer: a trigger under the LED fires a second core
           (writer.nitro in the workspace) that sends the next mode to a settable decimal. Read:
           the writer reads Mode (a loop in the graph). Count: it keeps its own count.
  ebb-check
           Probe Ebb Check: the λ Ebb Nitro DSP run through a fixed script and compared with the
           C++ port (../ebb-check); the window shows the result as one drawing.
  native   Probe LED Builtin: Bitwig's own LED item (1723) bound to a value_led_atom (189) fed
           from each output, and thirteen LEDs with colour indices 0 to 12 (14 is not a colour). The atom's fields and
           types are guesses from the codec's names list (value#477).
  styles   Probe Cycle Styles: a three-way Mode with an LED that changes colour (green, amber,
           red pictures, one shown per Mode value), then button groups (1712) with
           button_style 0..4 and popups (1714) with style 0..7: does any one click cycle Mode?
  toggle   Probe Cycle Toggle: the same LED, and toggle buttons (1702) style 0..3 bound to Mode:
           does a click step through the three values?
"""
import importlib.util
from pathlib import Path
import sys

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parents[1] / "lambda-common"))
import modulator_build  # noqa: E402


def load(name, path):
    spec = importlib.util.spec_from_file_location(name, path)
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


scope = load("probe_scope_build", HERE.parent / "scope" / "build.py")
selector = load("probe_selector_build", HERE.parent / "selector" / "build.py")
m, v, obj = modulator_build.m, modulator_build.v, modulator_build.obj
WIDTH, HEIGHT = 48, 90
NS = 'xmlns="http://www.w3.org/2000/svg"'
# 3 px per grid unit. A dark panel, a lighter band behind the LED rows (to show transparency),
# a border, and text drawn by the SVG itself.
BACKGROUND = (f'<svg {NS} width="144" height="270" viewBox="0 0 144 270">'
              '<rect width="144" height="270" fill="#26262a"/>'
              '<rect x="0" y="12" width="144" height="66" fill="#4a4a52"/>'
              '<rect x="1.5" y="1.5" width="141" height="267" fill="none" stroke="#9a9aa0" stroke-width="1"/>'
              '<text x="72" y="262" fill="#d0d0d0" font-size="12" text-anchor="middle" '
              'font-family="sans-serif">SVG TEXT</text></svg>')
COLOURS = ("#33ff55", "#ffaa00", "#ff3322")  # Mode 0, 1, 2


def led_picture(colour):
    return (f'<svg {NS} width="16" height="16" viewBox="0 0 16 16">'
            f'<circle cx="8" cy="8" r="6.5" fill="{colour}" stroke="#111111" stroke-width="1"/></svg>')


def make_extend(variant):
    def extend(body, main, items, pending, control, core, profile=None, port=None, **_):
        children = body["fields"]["child_components#173"]["value"]
        window, expressions = [], []
        size = {"w": WIDTH, "h": 60 if variant in ("button", "click", "cycle-read", "cycle-count") else HEIGHT}
        if variant == "ebb-check":
            size["h"] = 45

        def place(cid, name, model, rect, fields=None):
            item = m.panel_item(cid, name, model, pending, fields or {})
            item["fields"]["layout_settings#6226"] = v("Object", m.layout(*rect))
            window.append({"Object": item})
            return item

        def label(text, rect):
            place(1683, "label_panel_item", None, rect, {
                "text#6219": v("String", text), "color#6520": v("Byte", 6),
                "horizontal_alignment#6400": v("Byte", 0), "vertical_alignment#6401": v("Byte", 1),
                "font#7188": v("Byte", 0)})

        def image(markup, rect):
            return place(1719, "image_panel_item", None, rect, {
                "filename#6258": v("String", ""), "svg_data#6259": v("String", markup)})

        def drawing(shader):
            component = obj(5512, "", {
                "settings#6194": v("Object", m.settings(0, 0, [
                    m.connection(core, pending, 4),
                    *(scope.empty_connection() for _ in range(8))])),
                "channel_count#607": v("Byte", 0), "name#374": v("String", ""),
                "prevent_parent_from_sleeping#11002": v("Bool", False),
                "preset_identifier#701": v("String", "PANEL_DRAWING"),
                "#16316": v("WideString", shader)})
            children.append({"Object": component})
            return component

        def shown_when(item, condition, initially):
            item["fields"]["is_visible#6309"] = v("Bool", initially)
            reference = v("ObjectRef", 0)
            pending.append((reference, item))
            expressions.append({"Object": obj(1728, "panel_expression", {
                "expression#6274": v("String", condition),
                "attribute_id#6316": v("Int16", 6309), "panel_item#6275": reference})})

        image(BACKGROUND, (0, 0, WIDTH, HEIGHT))
        label("Offset", (2, 78, 10, 3))
        place(1687, "knob_panel_item", control, (12, 77, 8, 6), {
            "attribute_id#11012": v("Byte", 255), "title#6241": v("String", ""),
            "knob_size#6223": v("Byte", 1), "knob_style#7055": v("Byte", 3),
            "label_color#7056": v("Int16", 6), "pie_color#7057": v("Int16", 6),
            "show_value_popup#10569": v("Bool", True), "show_value_popup_above#12359": v("Bool", False)})

        if variant in ("cycle-read", "cycle-count"):
            # Click-to-cycle, from Polarity's Step Sequencer: a trigger (239) fires an
            # `event_inport void` in a second core (writer.nitro), which `send`s the next mode to a
            # settable decimal parameter (2037). The click targets sit UNDER the LEDs (Polarity
            # puts hit targets under his shader drawing). LED 1 is a drawing, LED 2 SVG pictures.
            import tempfile
            from devices.common.hybrid_controls import compiled_ports, make_port
            import compiler_profiles
            reads = variant == "cycle-read"
            window.clear()
            px = 4
            mode = scope.copy.deepcopy(control)
            mode["class_id"], mode["class_name"] = 2037, "settable_decimal_value_atom"
            mode["fields"].update({"preset_identifier#701": v("String", "MODE"),
                                   "name#374": v("String", "Mode"), "short_name#821": v("String", "Mode"),
                                   "allow_modulation#7490": v("Bool", False), "value#712": v("Double", 0.0)})
            mode["fields"]["value_type#702"]["value"]["fields"].update({
                "min#292": v("Double", 0.0), "max#293": v("Double", 2.0), "default_value#891": v("Double", 0.0),
                "value_origin#3014": v("Byte", 0), "unit#296": v("Byte", 0)})
            trigger = obj(239, "trigger_value_atom", {
                "settings#6194": v("Object", m.settings()),
                "channel_count#607": v("Byte", 0), "oversampling#608": v("Byte", 0),
                "preset_identifier#701": v("String", "CYCLE"),
                "name#374": v("String", "Cycle mode"), "short_name#821": v("String", "Cycle")})
            # The writer core: compiled here from the workspace's writer.nitro.
            inputs = modulator_build.BLUEPRINT / "local/host-tools/windows-x86_64-bitwig-6.1.10/compiler-inputs.json"
            with tempfile.TemporaryDirectory(prefix="writer-", dir=r"D:\Dev\tmp") as scratch:
                compiler_profiles.compile_source(WORKSPACE["path"] / "writer.nitro", Path(scratch) / "w.bin", inputs)
                binary = (Path(scratch) / "w.bin").read_bytes()
            _, signature = compiled_ports(compiler_profiles.unpack_ast(binary, profile))
            writer = scope.copy.deepcopy(core)
            writer["fields"]["code_storage#10421"] = v("ByteArray", list(b"\0" + binary))
            for incoming, key in ((True, "nitro_inputs#15756"), (False, "nitro_outputs#15757")):
                writer["fields"][key] = v("ObjectList", [make_port(port, entry) for entry in signature[incoming]])
            mode["fields"]["settings#6194"]["value"] = m.settings(0, 0, [m.connection(writer, pending, 0)])
            wires = [m.connection(trigger, pending)]
            if reads:
                # Mode feeds the writer and the writer writes Mode: the writer's wire owns Mode
                # inline, and the child list refers back to it, so no reference points forward.
                own = m.connection(mode, [], 0)
                own["Object"]["fields"]["source_component#248"] = v("Object", mode)
                wires.insert(0, own)
            writer["fields"]["settings#6194"]["value"] = m.settings(0, 0, wires)

            class ListRef(dict):
                def __setitem__(self, key, value):
                    super().__setitem__("ObjectRef" if key == "value" else key, value)

            children += [{"Object": trigger}, {"Object": writer}]
            if reads:
                entry = ListRef(ObjectRef=0)
                pending.append((entry, mode))
                children.append(entry)
            else:
                children.append({"Object": mode})

            def led_drawing():
                component = obj(5512, "", {
                    "settings#6194": v("Object", m.settings(0, 0, [
                        m.connection(writer, pending, 1), *(scope.empty_connection() for _ in range(8))])),
                    "channel_count#607": v("Byte", 0), "name#374": v("String", ""),
                    "prevent_parent_from_sleeping#11002": v("Bool", False),
                    "preset_identifier#701": v("String", "PANEL_DRAWING"),
                    "#16316": v("WideString", (HERE / "mode_led.sksl").read_text(encoding="utf-8"))})
                children.append({"Object": component})
                return component

            def svg_text(rect, text, colour="#C8C8C8", size_px=7):
                x, y, bw, bh = rect
                image(f'<svg {NS} viewBox="0 0 {bw * px} {bh * px}"><text x="{bw * px / 2}" y="{bh * px * 0.7}" '
                      f'fill="{colour}" font-size="{size_px}" font-family="sans-serif" '
                      f'text-anchor="middle">{text}</text></svg>', rect)

            def hit(rect):
                place(1880, "trigger_panel_item", trigger, rect,
                      {"title#6241": v("String", ""), "style#6694": v("Int32", 0)})

            place(5517, "", drawing((HERE / "plate.sksl").read_text(encoding="utf-8")), (0, 0, size["w"], size["h"]))
            svg_text((2, 1, 44, 4), "CLICK EACH LED", size_px=9)
            # LED 1: the click target under a drawn LED.
            hit((4, 7, 10, 10))
            place(5517, "", led_drawing(), (4, 7, 10, 10))
            svg_text((1, 18, 16, 3), "drawn LED", "#8A8C92", 6)
            # LED 2: the click target under SVG LED pictures (one lit ring per mode).
            hit((19, 7, 10, 10))
            vb = 'viewBox="0 0 40 40"'
            image(f'<svg {NS} {vb}><circle cx="20" cy="20" r="14" fill="#26272b" stroke="#55575C" '
                  f'stroke-width="3"/></svg>', (19, 7, 10, 10))
            for i, colour in enumerate(COLOURS):
                lit = image(f'<svg {NS} {vb}><circle cx="20" cy="20" r="14" fill="#26272b" stroke="{colour}" '
                            f'stroke-width="3"/></svg>', (19, 7, 10, 10))
                shown_when(lit, f"MODE == {i}", i == 0)
            svg_text((16, 18, 16, 3), "SVG LED", "#8A8C92", 6)
            # A trigger with nothing over it, to see what it looks like.
            hit((34, 10, 10, 4))
            svg_text((31, 18, 16, 3), "plain trigger", "#8A8C92", 6)
            # The Mode value, as a knob you can also turn (does the next click follow it?).
            svg_text((2, 24, 44, 3), "Mode (0 green, 1 amber, 2 red)", size_px=7)
            place(1687, "knob_panel_item", mode, (20, 28, 8, 6), {
                "attribute_id#11012": v("Byte", 255), "title#6241": v("String", ""),
                "knob_size#6223": v("Byte", 1), "knob_style#7055": v("Byte", 3),
                "label_color#7056": v("Int16", 6), "pie_color#7057": v("Int16", 6),
                "show_value_popup#10569": v("Bool", True), "show_value_popup_above#12359": v("Bool", False)})
        elif variant == "ebb-check":
            # Probe Ebb Check: the result of the self-check core as one drawing (result.sksl in the
            # workspace): disc grey while running, then green (pass) or red (fail); the progress
            # bar; the largest difference against the tolerance.
            window.clear()
            px = 4
            place(5517, "", drawing((WORKSPACE["path"] / "plate.sksl").read_text(encoding="utf-8")),
                  (0, 0, size["w"], size["h"]))
            place(5517, "", drawing((WORKSPACE["path"] / "result.sksl").read_text(encoding="utf-8")),
                  (4, 5, 40, 32))

            def svg_text(rect, text, colour="#C8C8C8", size_px=7):
                x, y, bw, bh = rect
                image(f'<svg {NS} viewBox="0 0 {bw * px} {bh * px}"><text x="{bw * px / 2}" y="{bh * px * 0.7}" '
                      f'fill="{colour}" font-size="{size_px}" font-family="sans-serif" '
                      f'text-anchor="middle">{text}</text></svg>', rect)

            svg_text((2, 1, 44, 4), "EBB SELF-CHECK", size_px=9)
            svg_text((2, 38, 44, 3), "green = Nitro matches C++", "#8A8C92", 6)
            svg_text((2, 41, 44, 3), "bottom bar: difference (tick = limit)", "#8A8C92", 6)
        elif variant == "click":
            # Andy: "an LED which you click on, and the graphic beneath", as on the clones: a round
            # LED button whose ring lights in the setting's colour, the legend printed in the same
            # colours. Buttons 1 and 2 draw the LED on top of a popup (does the click reach the
            # popup, and does one click step?); button 3 draws it under a plain-text popup, so
            # the name shows in the ring (fallback). The plate is a drawing, which fills exactly.
            mode = selector.mode_choice()
            children.insert(0, {"Object": mode})
            window.clear()
            px = 4
            place(5517, "", drawing((HERE / "plate.sksl").read_text(encoding="utf-8")), (0, 0, size["w"], size["h"]))

            def svg_text(rect, parts, size_px=7):
                """parts: [(text, colour)], spread evenly across the rect, centred."""
                x, y, bw, bh = rect
                step = bw * px / len(parts)
                spans = "".join(f'<text x="{step * (i + 0.5)}" y="{bh * px * 0.7}" fill="{c}" '
                                f'font-size="{size_px}" font-family="sans-serif" text-anchor="middle">{t}</text>'
                                for i, (t, c) in enumerate(parts))
                image(f'<svg {NS} viewBox="0 0 {bw * px} {bh * px}">{spans}</svg>', rect)

            def popup(rect, style):
                place(1714, "popup_chooser_panel_item", mode, rect, {
                    "attribute_id#11012": v("Int16", 457), "title#6241": v("String", ""),
                    "label_style#6262": v("Byte", 0), "style#6266": v("Byte", style),
                    "color#7528": v("Int16", 6)})

            def ring(rect):
                x, y, bw, bh = rect
                c, r = bw * px / 2, bw * px * 0.36
                vb = f'viewBox="0 0 {bw * px} {bh * px}"'
                image(f'<svg {NS} {vb}><circle cx="{c}" cy="{c}" r="{r}" fill="#26272b" stroke="#55575C" '
                      f'stroke-width="3"/></svg>', rect)
                for i, colour in enumerate(COLOURS):
                    lit = image(f'<svg {NS} {vb}><circle cx="{c}" cy="{c}" r="{r + 2}" fill="none" '
                                f'stroke="{colour}" stroke-opacity="0.3" stroke-width="5"/><circle cx="{c}" '
                                f'cy="{c}" r="{r}" fill="#26272b" stroke="{colour}" stroke-width="3"/></svg>', rect)
                    shown_when(lit, f"MODE == {i}", i == 0)

            legend = [("AD", COLOURS[0]), ("LOOP", COLOURS[1]), ("AR", COLOURS[2])]
            svg_text((4, 1, 40, 4), [("CLICK THE LED", "#C8C8C8")], 9)
            for n, x in enumerate((2, 18, 34)):
                svg_text((x - 1, 6, 14, 4), legend)
                rect = (x + 1, 10, 10, 10)
                if n < 2:
                    popup(rect, 3 if n == 0 else 2)   # under the LED
                    ring(rect)
                else:
                    ring(rect)
                    popup(rect, 3)                    # over the LED: its name shows in the ring
                svg_text((x - 1, 21, 14, 3), [(("LED over popup 3", "LED over popup 2",
                                                "name in ring")[n], "#8A8C92")], 5)
            svg_text((2, 27, 44, 3), [("Reference: does ONE click step?", "#C8C8C8")], 7)
            for x, style in ((2, 3), (18, 2), (33, 6)):
                popup((x, 31, 13, 3), style)
            svg_text((2, 34, 44, 3), [("popup 3", "#8A8C92"), ("popup 2", "#8A8C92"),
                                      ("stepper", "#8A8C92")], 6)
            place(1687, "knob_panel_item", control, (20, 50, 8, 6), {
                "attribute_id#11012": v("Byte", 255), "title#6241": v("String", ""),
                "knob_size#6223": v("Byte", 1), "knob_style#7055": v("Byte", 3),
                "label_color#7056": v("Int16", 6), "pie_color#7057": v("Int16", 6),
                "show_value_popup#10569": v("Bool", True), "show_value_popup_above#12359": v("Bool", False)})
        elif variant == "button":
            # Probe SVG Size: an image is drawn at its viewBox size in pixels (width and height
            # are ignored), and a grid unit is about 4 px. So this window's background uses
            # PX = 4 viewBox units per grid unit and outlines every control's rect: if the
            # outlines sit exactly on the controls, the scale is right.
            mode = selector.mode_choice()
            children.insert(0, {"Object": mode})
            window.clear()
            px, w, h = 4, size["w"], size["h"]
            outlines, texts = [], []

            def box(rect):
                x, y, bw, bh = rect
                outlines.append(f'<rect x="{x * px + 0.5}" y="{y * px + 0.5}" width="{bw * px - 1}" '
                                f'height="{bh * px - 1}" fill="none" stroke="#3A3B3F" stroke-width="1"/>')
                return rect

            def legend(text, x, y, size=9, anchor="start"):
                texts.append(f'<text x="{x * px}" y="{y * px}" fill="#C8C8C8" font-size="{size}" '
                             f'font-family="sans-serif" text-anchor="{anchor}">{text}</text>')

            def led_images(rect, i_lit):
                """A dim LED, and one lit copy per setting (its own colour), or only setting i_lit's."""
                x, y, bw, bh = rect
                vb = f'viewBox="0 0 {bw * px} {bh * px}"'
                cx, cy, r = bw * px / 2, bh * px / 2, min(bw, bh) * px * 0.38
                image(f'<svg {NS} {vb}><circle cx="{cx}" cy="{cy}" r="{r}" fill="#303034" '
                      f'stroke="#111111" stroke-width="1"/></svg>', rect)
                for i, colour in enumerate(COLOURS):
                    if i_lit is not None and i != i_lit:
                        continue
                    lit = image(f'<svg {NS} {vb}><circle cx="{cx}" cy="{cy}" r="{r + 1.5}" fill="{colour}" '
                                f'opacity="0.25"/><circle cx="{cx}" cy="{cy}" r="{r}" fill="{colour}" '
                                f'stroke="#111111" stroke-width="1"/></svg>', rect)
                    shown_when(lit, f"MODE == {i}", i == 0)

            def popup(rect, style):
                place(1714, "popup_chooser_panel_item", mode, box(rect), {
                    "attribute_id#11012": v("Int16", 457), "title#6241": v("String", ""),
                    "label_style#6262": v("Byte", 0), "style#6266": v("Byte", style),
                    "color#7528": v("Int16", 6)})

            def keys(rect, style):
                place(1712, "button_group_chooser_panel_item", mode, box(rect), {
                    "attribute_id#11012": v("Int16", 457), "title#6241": v("String", ""),
                    "is_horizontal#6255": v("Bool", True), "break_count#6256": v("Byte", 0),
                    "label_style#6257": v("Byte", 0), "button_style#7548": v("Byte", style),
                    "color#10143": v("Int16", 6)})

            legend("LED BUTTONS", w / 2, 4, 11, "middle")
            # A: one LED in the setting's colour, the setting's name beside it (plain-text popup).
            legend("A", 2, 10)
            led_images(box((6, 7, 4, 4)), None)
            popup((11, 8, 14, 3), 3)
            # B: one LED, a stepper beside it.
            legend("B", 2, 18)
            led_images(box((6, 15, 4, 4)), None)
            popup((11, 16, 20, 3), 6)
            # C: one LED, plain-text keys beside it.
            legend("C", 2, 26)
            led_images(box((6, 23, 4, 4)), None)
            keys((11, 23, 30, 4), 1)
            # D: as on the hardware's mode rows: one LED per setting, lit in its own colour when
            # selected, with plain-text keys under them.
            legend("D", 2, 35)
            for i in range(3):
                led_images(box((13 + i * 10, 31, 4, 4)), i)
            keys((9, 36, 30, 4), 1)
            # E: as D, framed keys.
            legend("E", 2, 46)
            for i in range(3):
                led_images(box((13 + i * 10, 42, 4, 4)), i)
            keys((9, 47, 30, 4), 0)
            label_rect = box((12, 54, 8, 6))
            place(1687, "knob_panel_item", control, label_rect, {
                "attribute_id#11012": v("Byte", 255), "title#6241": v("String", ""),
                "knob_size#6223": v("Byte", 1), "knob_style#7055": v("Byte", 3),
                "label_color#7056": v("Int16", 6), "pie_color#7057": v("Int16", 6),
                "show_value_popup#10569": v("Bool", True), "show_value_popup_above#12359": v("Bool", False)})
            legend("Offset", 2, 58)
            # Edge ticks every 4 grid units, to check the scale at a glance.
            ticks = "".join(f'<line x1="0" y1="{y * px}" x2="{px}" y2="{y * px}" stroke="#6A6C72" stroke-width="1"/>'
                            for y in range(0, h + 1, 4))
            background = (f'<svg {NS} viewBox="0 0 {w * px} {h * px}">'
                          f'<rect width="{w * px}" height="{h * px}" fill="#1E1F22"/>'
                          f'<rect x="0.5" y="0.5" width="{w * px - 1}" height="{h * px - 1}" fill="none" '
                          f'stroke="#8A8C92" stroke-width="1"/>{ticks}{"".join(outlines)}{"".join(texts)}</svg>')
            window.insert(0, {"Object": m.panel_item(1719, "image_panel_item", None, pending, {
                "filename#6258": v("String", ""), "svg_data#6259": v("String", background)})})
            window[0]["Object"]["fields"]["layout_settings#6226"] = v("Object", m.layout(0, 0, w, h))
        elif variant == "svgsize":
            # Probe LED Drawn showed a 144 x 270 px background drawn at about that size, centred
            # in its 48 x 90 rect, not filling it. Does a larger intrinsic size shrink to fit?
            # Each test image is the same circle, 12 x 12 rect, at a different intrinsic size.
            window.pop(0)
            window.insert(0, {"Object": m.panel_item(1719, "image_panel_item", None, pending, {
                "filename#6258": v("String", ""),
                "svg_data#6259": v("String", BACKGROUND.replace('width="144" height="270"',
                                                                'width="1440" height="2700"'))})})
            window[0]["Object"]["fields"]["layout_settings#6226"] = v("Object", m.layout(0, 0, WIDTH, HEIGHT))
            for i, px in enumerate((8, 24, 48, 200)):
                x, y = 2 + (i % 2) * 23, 6 + (i // 2) * 20
                label(f"{px} px", (x, y, 20, 3))
                image(f'<svg {NS} width="{px}" height="{px}" viewBox="0 0 16 16">'
                      '<rect x="0.5" y="0.5" width="15" height="15" fill="none" stroke="#ffffff" stroke-width="0.5"/>'
                      '<circle cx="8" cy="8" r="6" fill="#ffaa00"/></svg>', (x, y + 3, 12, 12))
            no_size = (f'<svg {NS} viewBox="0 0 16 16"><rect x="0.5" y="0.5" width="15" height="15" '
                       'fill="none" stroke="#ffffff" stroke-width="0.5"/><circle cx="8" cy="8" r="6" fill="#33ff55"/></svg>')
            label("no size", (2, 46, 20, 3))
            image(no_size, (2, 49, 12, 12))
            label("wide box", (25, 46, 20, 3))
            image(no_size, (25, 49, 20, 8))
        elif variant == "drawn":
            row = (HERE / "led_row.sksl").read_text(encoding="utf-8")
            one = (HERE / "led_one.sksl").read_text(encoding="utf-8")
            label("Drawn row: out 1 to 4", (2, 5, 44, 3))
            place(5517, "", drawing(row), (2, 8, 44, 8))
            label("Drawn singles: out 1 to 4", (2, 17, 44, 3))
            for i, lane in enumerate("xyzw"):
                place(5517, "", drawing(one.replace("audioLow.x;", f"audioLow.{lane};")), (3 + i * 11, 20, 6, 6))
        elif variant == "native":
            def led_atom(index):
                atom = obj(189, "value_led_atom", {
                    "settings#6194": v("Object", m.settings(0, 0, [m.connection(core, pending, index)])),
                    "channel_count#607": v("Byte", 0), "oversampling#608": v("Byte", 0),
                    "preset_identifier#701": v("String", f"LED{index + 1}"),
                    "value#477": v("Double", 0.0)})
                children.append({"Object": atom})
                return atom

            def led(atom, rect, colour):
                place(1723, "led_panel_item", atom, rect, {"color#10432": v("Int16", colour)})

            atoms = [led_atom(i) for i in range(4)]
            label("Built-in: out 1 to 4", (2, 5, 44, 3))
            for i, atom in enumerate(atoms):
                led(atom, (3 + i * 11, 8, 6, 6), 6)
            # Colour is an enum (display_color): 14 is "unknown enum value"; 0 to 12 even loaded.
            label("Colours 0-6, then 7-12 (gate)", (2, 17, 44, 3))
            for i in range(13):
                led(atoms[3], (2 + (i % 7) * 6, 20 + (i // 7) * 5, 4, 4), i)
        else:
            mode = selector.mode_choice()
            children.insert(0, {"Object": mode})
            label("LED colour follows Mode", (2, 5, 44, 3))
            for i, colour in enumerate(COLOURS):
                shown_when(image(led_picture(colour), (3, 8, 6, 6)), f"MODE == {i}", i == 0)
            place(1714, "popup_chooser_panel_item", mode, (12, 9, 14, 3), {
                "attribute_id#11012": v("Int16", 457), "title#6241": v("String", ""),
                "label_style#6262": v("Byte", 0), "style#6266": v("Byte", 7), "color#7528": v("Int16", 6)})
            if variant == "styles":
                for s in range(5):
                    y = 17 + s * 5
                    label(f"Buttons {s}", (2, y, 12, 3))
                    place(1712, "button_group_chooser_panel_item", mode, (15, y, 30, 4), {
                        "attribute_id#11012": v("Int16", 457), "title#6241": v("String", ""),
                        "is_horizontal#6255": v("Bool", True), "break_count#6256": v("Byte", 0),
                        "label_style#6257": v("Byte", 0), "button_style#7548": v("Byte", s),
                        "color#10143": v("Int16", 6)})
                for s in range(8):
                    y = 43 + s * 4
                    if s == 7:
                        continue  # style 7 is the normal popup, shown at the top
                    label(f"Popup {s}", (2, y, 12, 3))
                    place(1714, "popup_chooser_panel_item", mode, (15, y, 16, 3), {
                        "attribute_id#11012": v("Int16", 457), "title#6241": v("String", ""),
                        "label_style#6262": v("Byte", 0), "style#6266": v("Byte", s),
                        "color#7528": v("Int16", 6)})
            else:
                for s in range(4):
                    y = 17 + s * 6
                    label(f"Toggle {s}", (2, y, 12, 3))
                    place(1702, "toggle_button_panel_item", mode, (15, y, 14, 4), {
                        "attribute_id#11012": v("Int16", 457), "title#6241": v("String", "Mode"),
                        "icon_name#6239": v("String", ""), "style#6240": v("Byte", s),
                        "label_style#6267": v("Byte", 0), "invert_value#6552": v("Bool", False),
                        "is_selected#6719": v("Bool", False), "color#7527": v("Int16", 6),
                        "font#7530": v("Byte", 0)})

        front = scope.copy.deepcopy(main)
        front["fields"]["root_item#6212"]["value"]["fields"]["items#6221"] = v("ObjectList", window)
        front["fields"].update({"name#6211": v("String", "Front"), "width#6232": v("Byte", size["w"]),
                                "height#6233": v("Byte", size["h"]),
                                "expressions#6277": v("ObjectList", expressions)})

        # The slot: four arrows (2 x 2) and the pop-out button, which owns the window.
        arrows = [entry for entry in items if entry["Object"]["class_id"] == 1717]
        for i, arrow in enumerate(arrows):
            arrow["Object"]["fields"]["layout_settings#6226"] = v(
                "Object", m.layout((i % 2) * 9, (i // 2) * 6, 8, 5))
        opener = m.panel_item(1726, "popup_panel_button_panel_item", None, pending,
                              {"title#6241": v("String", "")})
        opener["fields"]["layout_settings#6226"] = v("Object", m.layout(0, 12, 17, 5))
        opener["fields"]["panel_to_show#6270"] = v("Object", front)
        items[:] = [*arrows, {"Object": opener}]

        class ListRef(dict):
            def __setitem__(self, key, value):
                super().__setitem__("ObjectRef" if key == "value" else key, value)

        entry = ListRef(ObjectRef=0)
        pending.append((entry, front))
        body["fields"]["panels#6213"]["value"].append(entry)

    return extend


WORKSPACE = {"path": HERE}  # the workspace being built (cycle variants read its writer.nitro)


def run(workspace, variant):
    WORKSPACE["path"] = Path(workspace)
    modulator_build.main(workspace, 4, extend=make_extend(variant), extra_outputs=1)


if __name__ == "__main__":
    run(HERE, "drawn")
