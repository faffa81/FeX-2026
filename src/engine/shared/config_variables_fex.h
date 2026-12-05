// FeX-only config variables. Included from config_variables_fex.h through
// config_includes.h, so they are declared together with the rest of the config.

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
MACRO_CONFIG_STR(FexUpdaterRepo, fex_updater_repo, 64, "faffa81/FeX", CFGFLAG_CLIENT | CFGFLAG_SAVE, "GitHub repository (owner/name) the updater reads releases from")
