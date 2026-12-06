# Copyright (c) 2026 faffa81 - Licensed under the zlib/libpng license (see LICENSE_CUSTOM.md)

# FeX calendar versioning.
#
# The version lives in the VERSION file at the repository root so the build
# system and release tooling share a single source of truth.
#
# Format: YEAR.RELEASE[.PATCH][-TAG], e.g. 2026.1 (first FeX release of 2026)
# or 2026.1-beta (the beta of that release). The numeric part feeds the project
# and package versions, the tag is only part of the displayed version.
#
# Can be checked without configuring the whole project:
#   cmake -P cmake/FeXVersion.cmake

set(FEX_VERSION_FILE "${CMAKE_CURRENT_LIST_DIR}/../VERSION")

if(NOT EXISTS "${FEX_VERSION_FILE}")
  message(FATAL_ERROR "FeX version file not found: ${FEX_VERSION_FILE}")
endif()

file(STRINGS "${FEX_VERSION_FILE}" FEX_VERSION LIMIT_COUNT 1)
string(STRIP "${FEX_VERSION}" FEX_VERSION)

if(NOT FEX_VERSION MATCHES "^([0-9]+)\\.([0-9]+)(\\.([0-9]+))?(-[A-Za-z0-9.]+)?$")
  message(FATAL_ERROR
    "Invalid FeX version '${FEX_VERSION}' in ${FEX_VERSION_FILE}. "
    "Expected YEAR.RELEASE[.PATCH][-TAG], e.g. 2026.1 or 2026.1-beta")
endif()

set(FEX_VERSION_MAJOR "${CMAKE_MATCH_1}")
set(FEX_VERSION_MINOR "${CMAKE_MATCH_2}")
set(FEX_VERSION_PATCH "${CMAKE_MATCH_4}")
if(FEX_VERSION_PATCH STREQUAL "")
  set(FEX_VERSION_PATCH "0")
endif()

message(STATUS "FeX version: ${FEX_VERSION} (project version ${FEX_VERSION_MAJOR}.${FEX_VERSION_MINOR}.${FEX_VERSION_PATCH})")
