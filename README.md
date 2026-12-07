# zmk-hud

A 160×68 landscape HUD status screen for the [nice!view](https://nicekeyboards.com/nice-view),
built for ZMK main (Zephyr 4.1 / LVGL 9).

Repository: <https://github.com/a741725193/zmk-hud>

The module replaces the nice!view custom widget. It does not change the
nice_view shield, SPI wiring, or display overlay — only the status screen.

## What it shows

### Central half

```
battery  [0][1][2][3][4]                 ⚡ USB
LOWER                                     BT
[S] [C] [A] [G]                     [CAPS]
```

- Battery icon only (no percentage)
- Five BLE channel slots, fixed 0–4:
  - current profile: inverted
  - connected current profile: solid underline
  - bonded but not connected: dashed underline
  - open / never bonded: no underline
- Current layer name (auto-shrinks for long names)
- Output badge: `BT` or `USB`
- 7×10 charging bolt left of the output badge when USB is powered
- Modifier chips `S / C / A / G` and `CAPS`, inverted when active

USB mode only changes the output badge; the channel display is unchanged.

### Peripheral half

```
battery                                      LINK
────────────────────────────────────────────────
                  VELVET46
```

- Battery icon only
- `LINK` / `NO LINK`
- Lower area: custom text, keyboard name, or default artwork

Bottom text precedence:

1. `CONFIG_ZMK_HUD_PERIPHERAL_TEXT` if non-empty
2. `CONFIG_ZMK_KEYBOARD_NAME` if
   `CONFIG_ZMK_HUD_PERIPHERAL_TEXT_FROM_KEYBOARD_NAME=y`
3. built-in static artwork

This means each keyboard shows its own name without extra configuration.
Changing `CONFIG_ZMK_KEYBOARD_NAME` changes both the BLE/USB device name and
the peripheral screen text. Set `CONFIG_ZMK_HUD_PERIPHERAL_TEXT` if you want
a different screen text without changing the device name.

## Requirements

- ZMK main / Zephyr 4.1 / LVGL 9 (tested against the `cormoran` `main+dya` tree)
- nice!view shield (`nice_view`), 160×68, 1 bpp

## Installation

Add the module to `config/west.yml`:

```yml
manifest:
  remotes:
    - name: zmkfirmware
      url-base: https://github.com/zmkfirmware
    - name: a741725193
      url-base: https://github.com/a741725193
  projects:
    - name: zmk
      remote: zmkfirmware
      revision: main
      import: app/west.yml
    - name: zmk-hud
      remote: a741725193
      revision: main
  self:
    path: config
```

Keep using the `nice_view` shield in `build.yaml`:

```yml
include:
  - board: nice_nano//zmk
    shield: velvet_left nice_view
  - board: nice_nano//zmk
    shield: velvet_right nice_view
```

## CI test build

This repo includes a minimal `config/` and `build.yaml` used only to
compile-test the module in GitHub Actions with Corne halves + `nice_view`.
It is **not** a full keyboard config and does not produce a firmware for a
specific keyboard.

The real firmware is built from the zmk-config repo that includes this module.

## Required Kconfig

```conf
CONFIG_ZMK_DISPLAY=y

# Use the custom status screen provided by this module.
CONFIG_ZMK_DISPLAY_STATUS_SCREEN_CUSTOM=y
CONFIG_ZMK_DISPLAY_STATUS_SCREEN_BUILT_IN=n

# The nice_view shield implies its own custom widget; turn it off so the
# module's zmk_display_status_screen() is the only one linked.
CONFIG_NICE_VIEW_WIDGET_STATUS=n

CONFIG_ZMK_HUD=y

# Always-on screen (no idle blanking).
CONFIG_ZMK_DISPLAY_BLANK_ON_IDLE=n

# Recommended; raise if the screen renders partially or icons go missing.
CONFIG_LV_Z_MEM_POOL_SIZE=12288
```

Do **not** add `CONFIG_ZMK_DISPLAY_INVERT`. The nice!view panel polarity is
already handled: LVGL draws white background / black foreground, which appears
as black background / white pixels on the physical display.

If the display thread crashes under heavy updates, raise:

```conf
CONFIG_ZMK_DISPLAY_DEDICATED_THREAD_STACK_SIZE=6144
```

## Options

| Option | Type | Default | Description |
| --- | --- | --- | --- |
| `CONFIG_ZMK_HUD` | bool | n | Enable the module |
| `CONFIG_ZMK_HUD_PERIPHERAL_TEXT` | string | `""` | Custom single-line ASCII text for the peripheral lower area |
| `CONFIG_ZMK_HUD_PERIPHERAL_TEXT_FROM_KEYBOARD_NAME` | bool | y | Fall back to `CONFIG_ZMK_KEYBOARD_NAME` when the custom text is empty |

Example:

```conf
CONFIG_ZMK_KEYBOARD_NAME="Velvet46"

# Optional override; leave unset to show "Velvet46".
# CONFIG_ZMK_HUD_PERIPHERAL_TEXT="ELASH"

# Set to n to show the default artwork instead of the keyboard name.
CONFIG_ZMK_HUD_PERIPHERAL_TEXT_FROM_KEYBOARD_NAME=y
```

## Layer names

The HUD shows the highest active layer name from the keymap. Set
`display-name` on the layers you want to see:

```dts
layer_1 {
    display-name = "LOWER";
    bindings = <...>;
};
```

If a layer has no `display-name`, the screen shows `LAYER n`. The label
auto-shrinks (18 / 16 / 14 / 12 px) and is clipped at 108 px.

Keep names short; long names are readable but get small.

## Notes

- The HUD is event-driven: no animation, no timers. It redraws only when
  battery, layer, modifiers, caps, output, USB power, or BLE state changes.
- Fonts are ASCII (Montserrat). Chinese or other non-ASCII text needs a
  separate CJK font or bitmap and will noticeably increase flash usage.
- The charging bolt appears when `zmk_usb_is_powered()` is true, whether the
  output is `USB` or `BT`.
- Battery percentage is intentionally not shown; the battery icon is the
  level indicator.

## License

MIT
