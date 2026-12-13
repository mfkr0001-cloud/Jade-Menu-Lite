<div align="center">
  <img src="logo.png" alt="Emerald Lite" width="120" height="120">
  <h1>Emerald Lite</h1>
  <p>An independent emerald-themed Geometry Dash menu based on Eclipse Menu.</p>
  <p><b>Geometry Dash 2.2091 · Geode SDK 6.1.0 · Android ARM64</b></p>
</div>

## Interface

Emerald Lite keeps the upstream Eclipse functionality while adding an emerald visual identity and responsive menu layouts. On Android, choose between **PC View** and **Mobile View** in the menu settings. Mobile View uses a category sidebar and a two-column module area; PC View keeps the desktop-oriented window layouts.

## Features

- Existing Eclipse-based gameplay and utility modules, subject to their upstream dependencies.
- Android PC View and Mobile View selectors.
- Emerald Lite theme preset.
- Tabbed, Panel, Sidebar, and Cocos UI layout options where supported by the platform.
- Cross-platform build configuration for Windows, macOS, Android, and iOS.

## Build

This repository uses the Geode SDK and the GitHub Actions workflow in `.github/workflows/multi-platform.yml`. The Android targets include Android32 and Android64.

## Attribution and license

Emerald Lite is an independent modification based on Eclipse Menu. The upstream project and its contributors retain their respective copyrights. This project preserves the upstream license and attribution notices in `LICENSE.md`; see that file for the applicable Eclipse Public License 2.0 terms.
