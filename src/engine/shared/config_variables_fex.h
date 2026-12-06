// Copyright (c) 2026 faffa81 - Licensed under the zlib/libpng license (see LICENSE_CUSTOM.md)

// FeX-only config variables. Included from config_includes.h under the FEX
// config domain, so everything here is saved to FeX/configs/settings_fex.cfg
// instead of mixing into the DDNet or TClient settings.

// Discord rich presence. The presence text is built from these format strings so
// players can decide what their profile shows; %client% and %version% expand to
// FeX and the running release, the rest to their current server and player.
MACRO_CONFIG_INT(FexRpc, fex_rpc, 1, 0, 1, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Show what you are playing on Discord (FeX rich presence)")
MACRO_CONFIG_STR(FexRpcAppId, fex_rpc_app_id, 32, "1325361453988970527", CFGFLAG_CLIENT | CFGFLAG_SAVE, "Discord application id used for the rich presence")
MACRO_CONFIG_STR(FexRpcDetails, fex_rpc_details, 96, "%client% %version%", CFGFLAG_CLIENT | CFGFLAG_SAVE, "Rich presence first line. Placeholders: %client% %version% %server% %map% %players% %name% %clan% %skin%")
MACRO_CONFIG_STR(FexRpcState, fex_rpc_state, 96, "%map% %players%", CFGFLAG_CLIENT | CFGFLAG_SAVE, "Rich presence second line, same placeholders as fex_rpc_details")
MACRO_CONFIG_STR(FexRpcLargeImage, fex_rpc_large_image, 128, "fex", CFGFLAG_CLIENT | CFGFLAG_SAVE, "Rich presence picture: an asset key from the Discord application or an https image URL")
MACRO_CONFIG_STR(FexRpcLargeText, fex_rpc_large_text, 96, "%name% (%clan%)", CFGFLAG_CLIENT | CFGFLAG_SAVE, "Text shown when hovering the rich presence picture, same placeholders as fex_rpc_details")
MACRO_CONFIG_INT(FexRpcShowPlayers, fex_rpc_show_players, 1, 0, 1, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Show the server player count next to the rich presence")
MACRO_CONFIG_INT(FexRpcShowTime, fex_rpc_show_time, 1, 0, 1, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Show how long you have been playing in the rich presence")

// Updates. The updater compares the newest release tag with this build's version
// and only offers an update when they differ.
MACRO_CONFIG_STR(FexUpdaterRepo, fex_updater_repo, 64, "faffa81/FeX-2026", CFGFLAG_CLIENT | CFGFLAG_SAVE, "GitHub repository (owner/name) the updater reads releases from")

// Build watermark. The release version and build number are baked in at compile
// time, so this only decides whether the small bottom-of-screen label is shown.
// It is not tied to the HUD editor: it stays visible in menus and on any server.
MACRO_CONFIG_INT(FexVersionWatermark, fex_version_watermark, 1, 0, 1, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Show the FeX version and build number at the bottom of the screen")

// ClickGUI. The panel itself is not saved open: it always starts closed so a
// crash inside the overlay can never lock the player out of the game.
MACRO_CONFIG_INT(FexClickGui, fex_clickgui, 0, 0, 1, CFGFLAG_CLIENT, "Show the FeX ClickGUI overlay (right shift)")
MACRO_CONFIG_INT(FexClickGuiGlass, fex_clickgui_glass, 0, 0, 2, CFGFLAG_CLIENT | CFGFLAG_SAVE, "ClickGUI surface: 0 liquid glass, 1 frosted glass, 2 solid")
MACRO_CONFIG_INT(FexClickGuiDynamics, fex_clickgui_dynamics, 1, 0, 1, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Animate the ClickGUI gradient and its opening motion")
MACRO_CONFIG_INT(FexCursor, fex_cursor, 2, 0, 2, CFGFLAG_CLIENT | CFGFLAG_SAVE, "ClickGUI cursor: 0 = default arrow, 1 = FeX dot with a ring, 2 = FeX halo")
MACRO_CONFIG_COL(FexCursorColor, fex_cursor_color, 0xFFFFFFFF, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Classic FeX cursor colour")
MACRO_CONFIG_INT(FexCursorSize, fex_cursor_size, 22, 8, 64, CFGFLAG_CLIENT | CFGFLAG_SAVE, "ClickGUI cursor size")
// The halo cursor is built from the shared FeX colour system, so the outer ring
// and the inner dot can each be solid or cycle through the rainbow.
MACRO_CONFIG_COL(FexCursorOuterColor, fex_cursor_outer_color, 0x8CFFFFFF, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Halo cursor: outer ring colour")
MACRO_CONFIG_INT(FexCursorOuterAlpha, fex_cursor_outer_alpha, 55, 0, 100, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Halo cursor: outer ring opacity in percent")
MACRO_CONFIG_INT(FexCursorOuterRainbow, fex_cursor_outer_rainbow, 0, 0, 1, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Halo cursor: cycle the outer ring through the rainbow")
MACRO_CONFIG_COL(FexCursorInnerColor, fex_cursor_inner_color, 0xFFFFFFFF, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Halo cursor: inner dot colour")
MACRO_CONFIG_INT(FexCursorInnerAlpha, fex_cursor_inner_alpha, 100, 0, 100, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Halo cursor: inner dot opacity in percent")
MACRO_CONFIG_INT(FexCursorInnerRainbow, fex_cursor_inner_rainbow, 0, 0, 1, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Halo cursor: cycle the inner dot through the rainbow")
MACRO_CONFIG_INT(FexCursorRainbowSpeed, fex_cursor_rainbow_speed, 100, 0, 300, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Halo cursor: rainbow speed in percent")
MACRO_CONFIG_INT(FexCursorGlow, fex_cursor_glow, 70, 0, 100, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Halo cursor: soft glow strength in percent")

// FeX Fast input. The value is measured in game ticks instead of milliseconds:
// FeX UI look and menu. This is the customization the ClickGUI deliberately
// does not expose; it lives on the FeX settings page and is saved with FeX.
MACRO_CONFIG_INT(UiTheme, ui_theme, 0, 0, 2, CFGFLAG_CLIENT | CFGFLAG_SAVE, "UI theme: 0 = liquid glass, 1 = frosted glass, 2 = normal")
MACRO_CONFIG_INT(UiGlassStrength, ui_glass_strength, 80, 0, 200, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Glass refraction and blur strength in percent; frosted glass is capped at 50%")
MACRO_CONFIG_INT(UiGlassOpacityLiquid, ui_glass_opacity_liquid, 100, 0, 100, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Opacity of liquid glass surfaces in percent")
MACRO_CONFIG_INT(UiGlassOpacityFrosted, ui_glass_opacity_frosted, 100, 0, 100, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Opacity of frosted glass surfaces in percent")
MACRO_CONFIG_INT(UiGlassOpacitySolid, ui_glass_opacity_solid, 100, 0, 100, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Opacity of normal (solid) surfaces in percent")
MACRO_CONFIG_INT(UiShine, ui_shine, 65, 0, 100, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Strength of the animated light on glass panels and buttons in percent")
MACRO_CONFIG_INT(UiButtonStyle, ui_button_style, 0, 0, 2, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Button style: 0 = soft, 1 = glass, 2 = outline")
MACRO_CONFIG_INT(UiMenuBackground, ui_menu_background, 0, 0, 4, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Main menu background: 0 = menu map, 1 = aurora, 2 = dusk, 3 = mint, 4 = accent")
MACRO_CONFIG_COL(UiMenuBackgroundColor, ui_menu_background_color, 0xFF5B8DFF, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Accent colour used by the accent menu background")
MACRO_CONFIG_INT(UiMenuBackgroundDim, ui_menu_background_dim, 12, 0, 80, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Dim the main menu background by this percentage")
MACRO_CONFIG_INT(UiMenuScene, ui_menu_scene, 1, 0, 1, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Use the animated map scene as the menu background instead of the classic camera orbit")
MACRO_CONFIG_INT(UiMenuTee, ui_menu_tee, 1, 0, 1, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Show your tee in the menu scene")
MACRO_CONFIG_INT(UiMenuWidgets, ui_menu_widgets, 11, 0, 11, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Main menu widgets bitmask: 1 = clock, 2 = play card, 8 = news")
MACRO_CONFIG_INT(UiSettingsCategory, ui_settings_category, 0, 0, 3, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Last opened settings category")
MACRO_CONFIG_INT(UiWidgetClockTheme, ui_widget_clock_theme, 0, 0, 3, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Clock widget surface: 0 = follow UI theme, 1 = liquid, 2 = frosted, 3 = normal")

// Stretched projection. This changes only the aspect the UI and world are
// projected with, never the window resolution or the video mode. The scope
// decides which layers receive the projection.
MACRO_CONFIG_INT(FexAspectPreset, fex_aspect_preset, 0, 0, 9, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Stretched aspect preset: 0 = off, 1 = 4:3, 2 = 3:2, 3 = 5:4, 4 = 1:1, 5 = 16:10, 6 = 16:9, 7 = 21:9, 8 = 32:9, 9 = 9:16")
MACRO_CONFIG_INT(FexAspectScope, fex_aspect_scope, 0, 0, 3, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Stretched aspect scope: 0 = everything, 1 = game only, 2 = HUD only, 3 = menus only")

// FeX motion kit. Shared by the menu, the ClickGUI and the HUD, so it belongs
// next to the other FeX settings.
MACRO_CONFIG_INT(FexUiAnimations, fex_ui_animations, 1, 0, 1, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Enable the FeX spring animation kit")
MACRO_CONFIG_INT(FexUiMotion, fex_ui_motion, 2, 0, 2, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Motion profile: 0 = off, 1 = reduced, 2 = full")
MACRO_CONFIG_INT(FexUiAnimDebug, fex_ui_anim_debug, 0, 0, 1, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Show the FeX animation debug overlay")
MACRO_CONFIG_INT(FexUiAnimSpeed, fex_ui_anim_speed, 100, 50, 200, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Scale all FeX spring speeds in percent")

// 1.00 is the normal lead without fast input, every extra tick removes another
// tick of visible input delay, up to the 5.00 cap (four extra ticks). Stored in
// hundredths so 1.25 is exact.
MACRO_CONFIG_INT(FexFastInput, fex_fastinput, 0, 0, 1, CFGFLAG_CLIENT | CFGFLAG_SAVE, "FeX Fast input: predict your input earlier than the next tick")
MACRO_CONFIG_INT(FexFastInputTicks, fex_fastinput_ticks, 200, 100, 500, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Fast input lead in hundredths of a tick (100 = normal, 200 = one extra tick, 500 = four)")
// ClickGUI hotkeys. `action:key;` with the action index used by the binds page.
MACRO_CONFIG_STR(FexClickGuiBinds, fex_clickgui_binds, 512, "", CFGFLAG_CLIENT | CFGFLAG_SAVE, "ClickGUI hotkeys as action:key;... (edited on the ClickGUI binds page)")
MACRO_CONFIG_INT(FexFastInputSmoothing, fex_fastinput_smoothing, 65, 0, 100, CFGFLAG_CLIENT | CFGFLAG_SAVE, "How softly the fast input lead follows its target (0 = instant)")
MACRO_CONFIG_INT(FexFastInputAutoMargin, fex_fastinput_auto_margin, 1, 0, 1, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Reserve one extra predicted tick so the lead stays inside the prediction window")
MACRO_CONFIG_INT(FexFastInputOthers, fex_fastinput_others, 0, 0, 1, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Apply the FeX fast input lead to other players too")
MACRO_CONFIG_INT(FexFastInputRepredictHook, fex_fastinput_repredict_hook, 0, 0, 1, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Repredict a hook when its direction changes inside the same tick")

// 1v1. A local score keeper for duels: one or two names per side, the points
// needed to win and whether a side that is frozen in a team loses the point.
MACRO_CONFIG_INT(FexDuelEnable, fex_duel_enable, 0, 0, 1, CFGFLAG_CLIENT | CFGFLAG_SAVE, "1v1: a match is running")
MACRO_CONFIG_STR(FexDuelOwnName, fex_duel_own_name, 32, "", CFGFLAG_CLIENT | CFGFLAG_SAVE, "1v1: your name, empty for your local player")
MACRO_CONFIG_STR(FexDuelMateName, fex_duel_mate_name, 32, "", CFGFLAG_CLIENT | CFGFLAG_SAVE, "1v1: your teammate's name (optional)")
MACRO_CONFIG_STR(FexDuelEnemyName, fex_duel_enemy_name, 32, "", CFGFLAG_CLIENT | CFGFLAG_SAVE, "1v1: the enemy's name")
MACRO_CONFIG_STR(FexDuelEnemyMateName, fex_duel_enemy_mate_name, 32, "", CFGFLAG_CLIENT | CFGFLAG_SAVE, "1v1: the second enemy's name (optional)")
MACRO_CONFIG_INT(FexDuelMaxScore, fex_duel_max_score, 5, 1, 100, CFGFLAG_CLIENT | CFGFLAG_SAVE, "1v1: points needed to win the match")
MACRO_CONFIG_INT(FexDuelDelay, fex_duel_delay, 2, 0, 30, CFGFLAG_CLIENT | CFGFLAG_SAVE, "1v1: seconds a side has to stay frozen before the other side scores")
MACRO_CONFIG_INT(FexDuelFreezeMode, fex_duel_freeze_mode, 1, 0, 1, CFGFLAG_CLIENT | CFGFLAG_SAVE, "1v1: give a side the point when the other side is frozen in a team")
MACRO_CONFIG_INT(FexDuelHud, fex_duel_hud, 1, 0, 1, CFGFLAG_CLIENT | CFGFLAG_SAVE, "1v1: show the score on screen")

// HUD editor. One string holds every element so a reset is a single assignment
// and an appended element falls back to its default. Offsets are in HUD units
// (the HUD draws in a 300-unit-high space), scale is percent.
MACRO_CONFIG_STR(FeXHudLayout, fex_hud_layout, 1024, "", CFGFLAG_CLIENT | CFGFLAG_SAVE, "FeX HUD layout as id:x:y:scale:visible;... (see /fex_hud_layout)")
MACRO_CONFIG_STR(FeXHudStyle, fex_hud_style, 2048, "", CFGFLAG_CLIENT | CFGFLAG_SAVE, "FeX HUD backgrounds as id:mode:bg:text:pad:round:opacity:anchor;...")
MACRO_CONFIG_STR(FeXHudLinks, fex_hud_links, 512, "", CFGFLAG_CLIENT | CFGFLAG_SAVE, "FeX HUD connections as from>to;...")
MACRO_CONFIG_INT(FeXHudEditorSnap, fex_hud_editor_snap, 1, 0, 1, CFGFLAG_CLIENT | CFGFLAG_SAVE, "HUD editor: snap moved elements to the grid")
MACRO_CONFIG_INT(FeXHudEditorGrid, fex_hud_editor_grid, 8, 2, 32, CFGFLAG_CLIENT | CFGFLAG_SAVE, "HUD editor grid size in HUD units")
MACRO_CONFIG_INT(FeXHudEditorGridReveal, fex_hud_editor_grid_reveal, 90, 20, 220, CFGFLAG_CLIENT | CFGFLAG_SAVE, "HUD editor: radius of the grid disc around the cursor, in UI pixels")
