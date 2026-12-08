---
name: soundscape-device-interop
description: OCP.1 device communication, DeviceController, remote objects, dbpr projects, flashing/out-of-sync behaviour, level metering, OSC and MIDI control.
---

# Soundscape device interop

Engines: DS100, DS100D, DS100M, DS110, vCore. User-facing strings say "Soundscape processing engine", never only "DS100".

## Layers
`NanoOcp1::SoundscapeController` (submodule) holds protocol logic; `DeviceController` adapts it to JUCE and delivers callbacks on the message thread. Protocol fixes belong in NanoOcp (its own commit and pointer update), JUCE and UI concerns here.

## Adding a remote object
Cover all of: enum and NanoOcp object definition, subscription and initial GetValue, database-complete check, UI state, and if relevant dbpr compare and sync. Check the OCA type and value range with the owner rather than guessing (an `OcaSwitch` is an integer position).

## Facts that have caused bugs
- Packets and subscriptions get lost in practice although TCP is used: unanswered requests are retried, and the connect button state must match the real state.
- Object counts depend on the configured IO size (function groups are limited by output count); `BadONo` points to this.
- A loudspeaker whose six position values are all zero does not exist. Device order is hor, vert, rot, then x, y, z. The third angle is irrelevant for the 2D rendering.
- The data coordinate system is rotated 90 degrees against screen coordinates; isometric scale must be preserved.
- Device echoes of own writes must not start flashing (inhibit counter).
- Level meter objects update every ~40 ms each: never log them (`IsFlickering`) and rate-limit repaints.
- d&b R1 forces object Z to 0 on connect. With R1 running in parallel, height and LFE positions legitimately flash. Ask about R1 before debugging position mismatches.

## Control semantics
- Manual mode: changes only make the indicator flash; double-click sends. Live mode: send immediately. Recall, refit, MIDI and OSC follow the same rule.
- Out of sync (dbpr or parameter panel): panel flashes; sync writes everything including unused entries (cleared). Flashing stops when data matches or on disconnect/clear.

## dbpr projects
SQLite via SQLiteCpp. Only a single device is supported (unique `DeviceId`), the upmix channel range must be En-Scene enabled (`InputMode` 1). Empty names count as not set; function group mode 0 means absent. Report load failures to the user with the reason (iOS file access).
