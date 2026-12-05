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

// ClickGUI. The panel itself is not saved open: it always starts closed so a
// crash inside the overlay can never lock the player out of the game.
MACRO_CONFIG_INT(FexClickGui, fex_clickgui, 0, 0, 1, CFGFLAG_CLIENT, "Show the FeX ClickGUI overlay (F7)")
MACRO_CONFIG_INT(FexClickGuiGlass, fex_clickgui_glass, 0, 0, 2, CFGFLAG_CLIENT | CFGFLAG_SAVE, "ClickGUI surface: 0 liquid glass, 1 frosted glass, 2 solid")
MACRO_CONFIG_INT(FexClickGuiDynamics, fex_clickgui_dynamics, 1, 0, 1, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Animate the ClickGUI gradient and its opening motion")

// FeX Fast input. The value is measured in game ticks instead of milliseconds:
// FeX motion kit. Shared by the menu, the ClickGUI and the HUD, so it belongs
// next to the other FeX settings.
MACRO_CONFIG_INT(FexUiAnimations, fex_ui_animations, 1, 0, 1, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Enable the FeX spring animation kit")
MACRO_CONFIG_INT(FexUiMotion, fex_ui_motion, 2, 0, 2, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Motion profile: 0 = off, 1 = reduced, 2 = full")
MACRO_CONFIG_INT(FexUiAnimDebug, fex_ui_anim_debug, 0, 0, 1, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Show the FeX animation debug overlay")
MACRO_CONFIG_INT(FexUiAnimSpeed, fex_ui_anim_speed, 100, 50, 200, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Scale all FeX spring speeds in percent")

// 1.00 is the normal lead without fast input, every extra tick removes another
// tick of visible input delay. Stored in hundredths so 1.25 is exact.
MACRO_CONFIG_INT(FexFastInput, fex_fastinput, 0, 0, 1, CFGFLAG_CLIENT | CFGFLAG_SAVE, "FeX Fast input: predict your input earlier than the next tick")
MACRO_CONFIG_INT(FexFastInputTicks, fex_fastinput_ticks, 200, 100, 300, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Fast input lead in hundredths of a tick (100 = normal, 200 = one extra tick)")
MACRO_CONFIG_INT(FexFastInputSmoothing, fex_fastinput_smoothing, 65, 0, 100, CFGFLAG_CLIENT | CFGFLAG_SAVE, "How softly the fast input lead follows its target (0 = instant)")
MACRO_CONFIG_INT(FexFastInputAutoMargin, fex_fastinput_auto_margin, 1, 0, 1, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Automatically keep a safety margin to the predicted tick when the lead lags")
MACRO_CONFIG_INT(FexFastInputOthers, fex_fastinput_others, 0, 0, 1, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Apply the FeX fast input lead to other players too")
MACRO_CONFIG_INT(FexFastInputRepredictHook, fex_fastinput_repredict_hook, 0, 0, 1, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Repredict a hook when its direction changes inside the same tick")
