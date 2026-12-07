# Copyright (c) 2026 The ZMK Contributors
# SPDX-License-Identifier: MIT

if(CONFIG_ZMK_HUD)

  if(NOT CONFIG_ZMK_DISPLAY_STATUS_SCREEN_CUSTOM)
    message(FATAL_ERROR
      "ZMK_HUD requires CONFIG_ZMK_DISPLAY_STATUS_SCREEN_CUSTOM=y. "
      "Also set CONFIG_NICE_VIEW_WIDGET_STATUS=n.")
  endif()

  if(CONFIG_NICE_VIEW_WIDGET_STATUS)
    message(FATAL_ERROR
      "ZMK_HUD and the nice_view custom widget both provide "
      "zmk_display_status_screen(). Set CONFIG_NICE_VIEW_WIDGET_STATUS=n.")
  endif()

  zephyr_library()
  zephyr_library_sources(
    src/hud_screen.c
    src/hud_draw.c
    src/fonts/unscii_12.c
  )
  zephyr_library_include_directories(${CMAKE_SOURCE_DIR}/include)
  zephyr_include_directories(include)

endif()
