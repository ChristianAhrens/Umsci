# Umsci Changelog
All notable changes to Umsci will be documented in this file.

The format is based on [Keep a Changelog](http://keepachangelog.com/en/1.0.0/)
and this project adheres to [Semantic Versioning](http://semver.org/spec/v2.0.0.html).

## [Unreleased]

## [0.7.0] 2026-11-29
### Added
- Linux: deb (Debian, Ubuntu, Raspberry Pi OS) and rpm (Fedora, openSUSE) packages for x64 and arm64 that install the required libraries by themselves and add Umsci with its icon to the application menu

### Changed
- Redesigned controls: rounded buttons, sliders, combo boxes, text fields (also in dialogs), tabs and tree views, shared with Mema, Mema.Mo and Mema.Re
- The toolbar buttons in the upper left corner sit on a see-through plate
- Panels and the parameter strip divider are recessed rounded boxes with a neutral outline; the accent stays on the indicator, the soundobjects and the level shapes
- The level meter shows faint rings with dB labels (-12, -24, -48, -96 dB over the range of -120 to 0 dB) for the floor and the height ring, each with its own labels on a line tilted to one side
- The rings and spokes of the level meter, the "Normal / Height" annotation and the sound object numbers are neutral and readable; "Re-fit to bounding cube" is a normal button
- The hint to double-click the upmix indicator has a backdrop and no longer disappears into the scene
- Linux downloads are packages instead of zip files with a script to install the dependencies

## [0.6.4] 2026-11-28
### Added
- Buttons, sliders, combo boxes, tick boxes and scroll bars now show hover, pressed, focus and disabled states

### Changed
- Umsci has a consistent look; tooltips, links, popup menus and call outs follow the light or dark palette and stay readable
- The accent colour is stored by name; an accent colour saved by an earlier version resets to green
- The Spread slider of the upmix parameters looks like the other sliders
- Updated to JUCE 9.0.6

### Fixed
- "Follow host" now follows the dark mode of the operating system
- The connecting indicator is redrawn when the connection status changes
- The layout is updated when the level meter is switched on
- A new configuration starts with the correct control size
- Added missing spaces in tooltips and menu titles
- Fullscreen detection works on iOS, Android and Linux

## [0.6.3] 2026-09-09
### Added
- Added Github Workflows CI definitions for linux/macOS/windows
- Added unit testing infrastructure, incl. basic test coverage

### Changed
- Changed submodule JUCE to tag 9.0.2

### Fixed
- Fixed iOS rotation / window size change adaption issue

## [0.6.2] 2026-08-15
### Added
- Added optional solid-bar instead of dots-with-line upmix indicator shape
- Added optional hiding of bed channel labels from upmix indicator

### Changed
- Changed submodule JUCE to new major release 9
- Changed submodule NanoOcp to latest JUCEless release

### Fixed
- Fixed dbpr project handling
- Fixed upmix settings popup layouting
- Fixed NanoOcp connect deadlock
- Fixed NanoOcp OOB crash

## [0.5.0] 2026-05-30
### Added
- Added optional custom external parameter controls via OSC

### Changed
- Changed submodule JUCE to tag 8.0.13
- Changed github pages deployment to dedicated product page and deploy doxygen to subdirectory

### Fixed
- Fixed app liquid-glass icons to comply with macOS/iOS/iPadOS 26 mask (finally make use of .icon assets supported by JUCE 8.0.13)

## [0.4.2] 2026-05-13
### Added

### Changed
- Changed LFE/Positionless channels to be positioned with center but shown attached

### Fixed
- Fixed iOS launchscreen icon
- Fixed levelmeter hold painting
- Fixed access violation in spread slider painting
- Fixed occasional connection establishment failure (OCA ONo resolving)

## [0.4.0] 2026-05-10
### Added
- Added dedicated overlay panel for upmix spread and delay-mode control/monitoring
- Added optional LFE channel positioning as a sound object alongside the centre channel
- Added optional radial level metering overlay for all supported upmix bed formats, including configurable visibility, 2-second peak hold, and a timer-throttled repaint path that avoids flooding the UI with OCP.1 meter updates
- Added support for 9.1 surround as a selectable upmix channel format

### Changed
- Changed upmix indicator rectangle mode to support independent horizontal and vertical scaling

### Fixed

## [0.3.1] 2026-04-26
### Added

### Changed

### Fixed
- Fixed snapshot and dbpr panels to not be affected by --noconfigui cmdln parameter
- Fixed loudspeaker 2d position rendering regarding 6DOF hor/vert angles

## [0.3.0] 2026-04-12
### Added
- Added dbpr project panel: load a d&b audiotechnik .dbpr project file via a floating side panel, compare its data against the connected Soundscape processing engine, and sync or clear it with dedicated buttons

### Changed
- Changed upmix indicator snapshot store/recall to a dedicated floating side panel, consistent with the dbpr panel design and accessible at all times without opening a menu

### Fixed
- Fixed connection establishment getting stuck in permanent 'Reading' state: Umsci now retries dropped OCP.1 `getValues` queries so that a connection always reaches the subscribed state
- Fixed stale loudspeaker icon painting after a device change invalidates previously valid speaker positions

## [0.2.4] 2026-03-26
### Added
- Added single upmix indicator state store & recall as dedicated buttons on UI
- Added basic osc external control for upmix rotation, translation, height translation, angle stretch, offset x and offset y

### Changed

### Fixed
- Fixed upmix indicator corruption when using stretch handle to pull >=180deg

## [0.2.3] 2026-03-22
### Added
- Added two finger pinch-zoom support

### Changed

### Fixed
- Fixed 'refit to bounding cube' to scale with Control size settings
- Fixed 'refit to bounding cube' button to not accidentally trigger Upmix modifier rotation
- Fixed iOS native device insets handling (e.g. iPad top-bar overlap) by integrating updated JUCE-AppBasics
- Fixed upmix stretch handle rot/pos in rectangle control mode
- Fixed lower right corner height annotation value display.
- Fixed Connection settings dialog discovered device dropdown cropping

## [0.2.2] 2026-03-16
### Added
- Added commandline parameter --noupdates
- Added commandline parameter --noconfigui
- Added basic midi external control for rot, trans, htrans, anglestretch, offset xy

### Changed
- Changed company website and about dialog link to github pages url
- Changed VS build to statically link vs runtime
- Updated readme

### Fixed

## [0.2.1] 2026-03-09
### Added
- Added upmix control angle stretch parameter
- Added upmix control offset xy parameter
- Added mousewheel / pinch zoom, incl. doubleclick to zoom-and-recenter

### Changed

### Fixed
- Fixed automatic fitting of upmix control indicator to speaker system dimensions

## [0.2.0] 2026-03-06
### Added
- Added support for z-Axis (default 1.2m normal layer, auto-fit to speaker system height for height layer)
- Added support for notarized macOS build
- Added upmix control indicator live update mode
- Added upmix control indicator switching between circular and rectangle shape
- Added button to manually trigger re-fitting the upmix control indicator to speaker system
- Added user setting for control elements size (S, M, L)
- Added filtering for upmix control relevant only or all soundobjects#
- Added support for basic zeroconf discovery of device connection parameters (IP, port, IOsize)
- Added support for persisting upmix control indicator parameters in xml config

### Changed
- Changed upmix control settings to be done in separate dedicated dialog

### Fixed
- Fixed performance when receiving or sending OCP.1 data changes
- Fixed initial startup OCP.1 autoconnect

## [0.1.0] 2026-03-02
### Added
- Added initial v0.1.0 featureset

### Changed

### Fixed
