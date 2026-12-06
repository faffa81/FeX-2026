/* (c) Magnus Auvinen. See licence.txt in the root of the distribution for more information. */
/* If you are missing that file, acquire a complete release at teeworlds.com.                */
#ifndef GAME_VERSION_H
#define GAME_VERSION_H

// ddnet
#define GAME_NAME "DDNet"
#define DDNET_VERSION_NUMBER 20010
extern const char *GIT_SHORTREV_HASH;
#ifndef GAME_RELEASE_VERSION_INTERNAL
#define GAME_RELEASE_VERSION_INTERNAL 20.1
#endif
#define GAME_RELEASE_VERSION STRINGIFY(GAME_RELEASE_VERSION_INTERNAL)

// teeworlds
#define CLIENT_VERSION7 0x0705
// For compatibility with DDNet client 15.8 and older we need to include the prefix `0.6` in the version string
// because this was used for a "Compatible version" filter in the server browser.
#define GAME_VERSION "0.6, " GAME_RELEASE_VERSION
#define GAME_NETVERSION "0.6 626fce9a778df4d4"
#define GAME_NETVERSION7 "0.7 802f1be60a05665f"

// FeX: year-based versioning YEAR.RELEASE[.PATCH].
// The root VERSION file is the single source of truth: CMake reads it and
// passes it as FEX_VERSION. There is deliberately no fallback here so the
// version cannot silently drift from VERSION.
#ifndef FEX_VERSION
#error "FEX_VERSION is not defined; configure with CMake so cmake/FeXVersion.cmake supplies it"
#endif

// The build number is bumped only when the maintainer asks for a new build, so
// every shipped binary of the same release has a distinct, traceable number.
#ifndef FEX_BUILD_NUMBER
#error "FEX_BUILD_NUMBER is not defined; configure with CMake so cmake/FeXVersion.cmake supplies it"
#endif
#define FEX_BUILD_NUMBER_STR STRINGIFY(FEX_BUILD_NUMBER)
#define FEX_VERSION_FULL FEX_VERSION " build " FEX_BUILD_NUMBER_STR

// custom
#define CLIENT_NAME "FeX"
#define CLIENT_RELEASE_VERSION FEX_VERSION
#define CLIENT_BUILD_NUMBER FEX_BUILD_NUMBER

#endif
