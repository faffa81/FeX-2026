# Changelog

All notable changes to FeX are documented in this file.

The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.1.0/).
Versions use year-based versioning (`YEAR.RELEASE[.PATCH]`), starting at 2026.1.

## [Unreleased]

## [2026.1] - 2026-12-04

### Added

- FeX identity: the client is now FeX, forked from Tater Client 10.9.0
  (DDNet 20.1 base).
- `VERSION` file plus `cmake/FeXVersion.cmake` as the single source of truth for
  the FeX version.
- New FeX application icon for Windows (`FeX.ico`), macOS (`FeX.icns`) and Linux.
- `AGENTS.md` (agent and contributor rules) and `ROADMAP.md` (planned features).

### Changed

- The client executable is now `FeX.exe` instead of `DDNet.exe`.
- The client reports itself as `FeX 2026.1` instead of `TClient 10.9.0`, including
  the window title, desktop notifications and Vulkan application name.
- The web build's page title, favicon and script name follow FeX.
- The settings tab is now FeX, and the TClient config file button reads `FeX Settings`.
- Windows version information now carries the FeX version.
- CPack packages are named `FeX-2026.1-<platform>` and bundle `FeX.exe`.
- The Linux desktop entry now launches FeX.

### Fixed

- The Tater Client update check is disabled. FeX has no update feed, and the
  upstream service must never replace `FeX.exe` with a Tater Client build.

### Removed

- The unused upstream DDNet client icon resources.

### Notes

- The DDNet protocol version (20.1) is unchanged for server compatibility.
