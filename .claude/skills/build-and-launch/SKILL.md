---
name: build-and-launch
description: Building the app(s) and launching them for testing on macOS, Linux or Windows.
---

# Build and launch

## macOS
`Resources/Deployment/macOS/build_Umsci_CI.sh` (run from its directory) builds Projucer, exports and builds unsigned/ad hoc. `build_Umsci.sh` needs the owner's provisioning profile. For a quick rebuild:

    xcodebuild -project Builds/MacOSX/Umsci.xcodeproj -scheme "Umsci - App" -configuration Debug build

Re-export with Projucer after any `.jucer` change.

## Launching for the owner
- Back up `~/Library/Umsci` first.
- The scene is only visible when connected to a signal engine or simulation. The owner can start a vCore simulation on `127.0.0.1:50014`; ask for it instead of declaring something untestable.
- The owner usually debugs in Xcode (iOS device logs are pasted back).

## Linux / Windows
Scripts in `Resources/Deployment/Linux` and `Resources/Deployment/Windows` (also used by CI). Windows uses the VS2026 exporter on GitHub.

After launching, say what to look at, wait for the owner's verdict, then quit and restore configurations.
