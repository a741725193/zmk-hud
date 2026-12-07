# zmk-hud

A 160×68 landscape HUD status screen for the [nice!view](https://nicekeyboards.com/nice-view),
built for ZMK main (Zephyr 4.1 / LVGL 9).

Repository: <https://github.com/a741725193/zmk-hud>

The module replaces **only the status screen**. It does not change the
`nice_view` shield, SPI wiring, display overlay, or the nice!view panel driver.
It is mutually exclusive with ZMK's in-tree nice_view status widget, because
both implement `zmk_display_status_screen()`.

## Relation to nice!view / ZMK

- The nice!view hardware, `nice_view` shield, and Sharp memory LCD driver come
  from ZMK (MIT).
- ZMK's stock nice!view status screen lives in
  `app/boards/shields/nice_view/` and is enabled by
  `CONFIG_NICE_VIEW_WIDGET_STATUS`.
- `zmk-hud` is a separate MIT module. Its layout, drawing helpers, event
  listeners, font wiring, and Kconfig options are original code; no files were
  copied from the stock nice_view widget.
- It uses ZMK's public display/LVGL APIs and the normal `nice_view` shield, so
  the display driver and device tree are unchanged.

## What it shows

### Central half

```
battery  [0][1][2][3][4]                  BT ⚡
BASE
────────────────────────────────────────────────
[S] [C] [A] [G]                            [CAPS]
```

- Battery icon only (no percentage)
- Five BLE channel slots, fixed 0–4:
  - current profile: inverted fill
  - connected current profile: solid 2 px underline
  - bonded but not connected: four dashes, 2 px gaps
  - open / never bonded: no underline
- Current layer name (fixed 16 px by default, clipped at 108 px)
- Output badge: `BT` or `USB`
- Charging bolt left of the output badge when USB is powered
- Modifier chips `S / C / A / G` (unscii 16) and `CAPS` (unscii 12),
  inverted when active, no outline

USB mode only changes the output badge; the channel display is unchanged.

### Peripheral half

```
battery                                      LINK
────────────────────────────────────────────────
                  Velvet46
```

- Battery icon only
- `LINK` / `NO LINK`
- Lower area: custom text, keyboard name, or the built-in artwork

Bottom text precedence:

1. `CONFIG_ZMK_HUD_PERIPHERAL_TEXT` if non-empty
2. `CONFIG_ZMK_KEYBOARD_NAME` if
   `CONFIG_ZMK_HUD_PERIPHERAL_TEXT_FROM_KEYBOARD_NAME=y`
3. built-in static artwork

This means each keyboard can show its own name without extra configuration.
Changing `CONFIG_ZMK_KEYBOARD_NAME` changes both the BLE/USB device name and the
peripheral screen text. Set `CONFIG_ZMK_HUD_PERIPHERAL_TEXT` if you want a
different screen text without changing the device name.

## Requirements

- ZMK main / Zephyr 4.1 / LVGL 9
  (tested against the `cormoran` `main+dya` tree)
- nice!view shield (`nice_view`), 160×68, 1 bpp
- The module is written for the 160×68 landscape layout. Other resolutions need
  coordinate changes in `src/hud_screen.c` and `src/hud_draw.c`.

## Using it on another keyboard

Yes, the module is reusable, provided the keyboard also uses a nice!view.
Adding the module alone is **not** enough: the display node itself must exist
too. `zmk-hud` only provides `zmk_display_status_screen()`; it does not define
the SPI bus, CS pin, or panel node.

Checklist:

1. Add the module to `config/west.yml` (see Installation).
2. Make sure the display is described in devicetree:
   - If the PCB exposes the OLED header, add the `nice_view_adapter` shield
     before `nice_view`, e.g.
     `shield: mykb_left nice_view_adapter nice_view`.
   - If the PCB has a dedicated nice!view connector, add `nice_view` and
     provide a `nice_view_spi` alias in the keyboard overlay. The `nice_view`
     shield itself does **not** define this alias.
3. Enable the Kconfig from the next section.
4. Set `CONFIG_ZMK_KEYBOARD_NAME`; the peripheral screen picks it up.
5. Split halves are detected automatically via
   `CONFIG_ZMK_SPLIT_ROLE_CENTRAL`.

### If the keyboard has no display support yet

The nice!view shield expects a `nice_view_spi` label that points at the SPI bus
used by the panel. For a nice_nano-style board it looks like this (see ZMK's
`nice_view_adapter` board overlay as a template):

```dts
&pinctrl {
    spi0_default: spi0_default {
        group1 {
            psels = <NRF_PSEL(SPIM_SCK, 0, 20)>,
                    <NRF_PSEL(SPIM_MOSI, 0, 17)>,
                    <NRF_PSEL(SPIM_MISO, 0, 25)>;
        };
    };
    spi0_sleep: spi0_sleep {
        group1 {
            psels = <NRF_PSEL(SPIM_SCK, 0, 20)>,
                    <NRF_PSEL(SPIM_MOSI, 0, 17)>,
                    <NRF_PSEL(SPIM_MISO, 0, 25)>;
            low-power-enable;
        };
    };
};

nice_view_spi: &spi0 {
    compatible = "nordic,nrf-spim";
    pinctrl-0 = <&spi0_default>;
    pinctrl-1 = <&spi0_sleep>;
    pinctrl-names = "default", "sleep";
    cs-gpios = <&gpio0 6 GPIO_ACTIVE_HIGH>;
};
```

Use the actual SCK / MOSI / CS pins from your PCB. Then add `nice_view` to the
shield list. The panel driver (`sharp,ls0xx`) comes from Zephyr, so any board
with a usable SPI bus and enough flash/RAM can drive it.

**Pin conflicts:** nice!view uses SPI. Check that SCK / MOSI / CS are not shared
with a trackball or another SPI device. The nice_nano adapter uses
SCK `P0.20`, MOSI `P0.17`, CS on `pro_micro` D1, and disables `pro_micro_i2c`.

### Split keyboard with a screen on one half only

`CONFIG_ZMK_HUD` requires `CONFIG_ZMK_DISPLAY_STATUS_SCREEN_CUSTOM`, which is
normally provided by the `nice_view` shield. If only one half has a display,
enable the HUD options in a shield-specific file such as
`config/mykeyboard_left.conf`, not in the shared `.conf` — otherwise the
display-less half fails the CMake check. Put common keyboard settings in
`config/mykeyboard.conf`.

### Resource requirements

The full Velvet46 central build uses roughly 537 KB of flash and 83.7% of RAM
on a nice_nano (nRF52840, 1 MB / 256 KB). Smaller parts such as nRF52832
(512 KB / 64 KB) are unlikely to fit; nRF52840-class hardware is recommended.

Things that are keyboard-independent:

- Central/peripheral screen selection
- Battery, BLE channels, layer name, output, modifiers, CAPS, LINK
- Bottom name fallback

Things that are fixed by this implementation:

- 160×68 coordinates and the 24/45 px divider positions
- Five BLE slots (0–4), matching the common 5-profile ZMK setup
- Layer label is fixed at 16 px in the default "simple" mode
- ASCII text only; CJK needs a separate font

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

Corne-style shields that need the adapter use:

```yml
shield: corne_left nice_view_adapter nice_view
```

## CI test build

This repo includes a minimal `config/` and `build.yaml` used only to
compile-test the module in GitHub Actions with Corne halves + `nice_view`.
It is **not** a full keyboard config and does not produce firmware for a
specific keyboard.

The real firmware is built from the zmk-config repo that includes this module.

## Required Kconfig

```conf
CONFIG_ZMK_DISPLAY=y

# Use the custom status screen provided by this module.
CONFIG_ZMK_DISPLAY_STATUS_SCREEN_CUSTOM=y
CONFIG_ZMK_DISPLAY_STATUS_SCREEN_BUILT_IN=n

# The nice_view shield implies its own widget; turn it off so the module's
# zmk_display_status_screen() is the only one linked.
CONFIG_NICE_VIEW_WIDGET_STATUS=n

CONFIG_ZMK_HUD=y

# Always-on screen (no idle blanking).
CONFIG_ZMK_DISPLAY_BLANK_ON_IDLE=n
```

Do **not** add `CONFIG_ZMK_DISPLAY_INVERT`. The nice!view panel polarity is
already handled: LVGL draws white background / black foreground, which appears
as black background / white pixels on the physical display.

The module selects the LVGL fonts it needs (Montserrat 12/14/16/18/20/24/28,
unscii 16) and compiles its generated `unscii_12.c`.

## Options

| Option | Type | Default | Description |
| --- | --- | --- | --- |
| `CONFIG_ZMK_HUD` | bool | n | Enable the module |
| `CONFIG_ZMK_HUD_PERIPHERAL_TEXT` | string | `""` | Custom single-line ASCII text for the peripheral lower area |
| `CONFIG_ZMK_HUD_PERIPHERAL_TEXT_FROM_KEYBOARD_NAME` | bool | y | Fall back to `CONFIG_ZMK_KEYBOARD_NAME` when the custom text is empty |
| `CONFIG_ZMK_HUD_CENTRAL_CHANNELS` | bool | y | Show the five BLE channel slots |
| `CONFIG_ZMK_HUD_CENTRAL_LAYER` | bool | y | Show the layer name |
| `CONFIG_ZMK_HUD_CENTRAL_LAYER_SIMPLE` | bool | y | Use a fixed 16 px layer font (no runtime measurement) |
| `CONFIG_ZMK_HUD_CENTRAL_LAYER_STATIC` | bool | n | Show a fixed `LAYER` label without the layer listener (diagnostic) |
| `CONFIG_ZMK_HUD_CENTRAL_OUTPUT` | bool | y | Show the BT/USB badge and charging bolt |
| `CONFIG_ZMK_HUD_CENTRAL_MODS` | bool | y | Show the S/C/A/G modifier chips |
| `CONFIG_ZMK_HUD_CENTRAL_CAPS` | bool | y | Show the CAPS chip |

Example:

```conf
CONFIG_ZMK_KEYBOARD_NAME="Velvet46"

# Optional override; leave unset to show "Velvet46".
# CONFIG_ZMK_HUD_PERIPHERAL_TEXT="ELASH"

# Set to n to show the built-in artwork instead of the keyboard name.
CONFIG_ZMK_HUD_PERIPHERAL_TEXT_FROM_KEYBOARD_NAME=y
```

## Fonts and 1 bpp rendering

| Element | Font |
| --- | --- |
| Channel digits `0–4` | LVGL `unscii_16` (1 bpp) |
| Modifier chips `S/C/A/G` | LVGL `unscii_16` (1 bpp) |
| `CAPS` | generated `unscii_12` (1 bpp) |
| Layer name, `BT/USB`, `LINK`, keyboard name | LVGL Montserrat (12/16/28) |

Active channel digits and active modifier chips are drawn as a filled block with
contrasting text. unscii stays crisp at 1 bpp; Montserrat is 4 bpp and becomes
visibly thin when inverted, so it is used only for non-inverted labels.

`src/fonts/unscii_12.c` is generated from the ASCII range of the unscii-16
font with `lv_font_conv` (1 bpp, `0x20–0x7F`). The ASCII subset of unscii is
public domain / CC0. Montserrat is licensed under the SIL Open Font License
1.1 and comes with LVGL.

## Layer names

The HUD shows the highest active layer name from the keymap. Set
`display-name` (or `label`) on the layers you want to see:

```dts
layer_1 {
    display-name = "LOWER";
    bindings = <...>;
};
```

If a layer has no name, the screen shows `LAYER n`.

By default (`CONFIG_ZMK_HUD_CENTRAL_LAYER_SIMPLE=y`) the layer name is drawn
with a fixed Montserrat 16 font and clipped at 108 px. The auto-fit path
(18/16/14/12 px) is still available with `..._LAYER_SIMPLE=n`, but it caused a
boot loop on the tested Velvet46 build, so keep the simple path unless you can
test it on your hardware.

## Memory and performance

- Event-driven: no animation, no timers. Redraws only when battery, layer,
  modifiers, CAPS, output, USB power, or BLE state changes.
- Tested on nice_nano (nRF52840) with the Velvet46 config:
  - `CONFIG_LV_Z_MEM_POOL_SIZE=20480`
  - `CONFIG_ZMK_DISPLAY_DEDICATED_THREAD_STACK_SIZE=8192`
  - `CONFIG_MAIN_STACK_SIZE=8192`
  - central firmware RAM usage ≈ 83.7%
- If the display renders partially or icons go missing, raise the LVGL pool
  first. If the display thread crashes under heavy updates, raise the display
  thread stack.

## Notes

- Battery percentage is intentionally not shown; the battery icon is the level
  indicator.
- The charging bolt appears when `zmk_usb_is_powered()` is true, whether the
  output is USB or BT.
- Modifier state is derived from `zmk_keycode_state_changed` and
  `zmk_hid_get_explicit_mods()`; this fork never raises
  `zmk_modifiers_state_changed`, so the module does not rely on that event.
- Fonts are ASCII; Chinese or other non-ASCII text needs a separate CJK font or
  bitmap and will noticeably increase flash usage.

## License

MIT. See `LICENSE`.

Font notes:

- Montserrat: SIL Open Font License 1.1, via LVGL.
- unscii ASCII subset: public domain / CC0.
- Generated `src/fonts/unscii_12.c`: derived from the unscii ASCII subset.
