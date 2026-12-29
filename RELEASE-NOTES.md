# Sonic Screen Release Notes

SonicDE's display settings, on-screen display and panel applet for arranging monitors, changing resolution and switching screen layouts.

## 6.8.4 (2026-12-29)

- The Display Configuration page no longer shows the "Legacy applications (X11)" scaling choice, which had no effect in SonicDE's X11 session and whose buttons couldn't be changed.
- Switching back from "Only use external screen" to an extended desktop keeps your chosen primary screen and its panel, and turns the built-in screen back on at its usual resolution.
- Global scale can now go down to 75%, so everything on screen gets smaller and more fits. Scales below 100% take effect straight away, without restarting, and need a graphics driver that can scale the picture.
- On displays that don't report a refresh rate, such as some virtual ones, the Display Configuration page hides that setting and lets you change the resolution safely.
- Behind the scenes: the Display Configuration page no longer writes layout warnings to the system log, and neither the page nor the display service opens the old separate monitor setup log any more.

## 6.8.2 (2026-11-10)

- Now presents itself with SonicDE names and identity throughout the desktop.

## 6.8.0 (2026-10-20)

- Presentation mode in the display applet, which keeps your screen from sleeping or locking, works reliably again.

## 6.7.5.1 (2026-09-20)

- Presentation mode in the display applet, which keeps your screen from sleeping or locking, works reliably again.
- Behind the scenes: added safety tests.

## 6.7.5 (2026-09-12)

- Fewer legacy compatibility packages are needed: display settings no longer depend on the old Plasma and Qt 5 support libraries.

## 6.7.4 (2026-08-04)

- Behind the scenes: shared code formatting settings.

## 6.7.3 (2026-07-14)

- Behind the scenes: code formatting update.

## 6.7.2 (2026-06-27)

No SonicDE-specific changes in this release; it brings the package up to date with upstream.

## 6.7.1 (2026-06-23)

No SonicDE-specific changes in this release; it brings the package up to date with upstream.

## 6.7.0.1 (2026-06-21)

- The on-screen display and HDR calibration tool are now fully free of leftover Wayland parts.
- Behind the scenes: developer tooling update.

## 6.7.0 (2026-06-19)

No SonicDE-specific changes in this release; it brings the package up to date with upstream.

## 6.6.5 (2026-05-12)

No SonicDE-specific changes in this release; it brings the package up to date with upstream.

## 6.6.4 (2026-04-07)

No SonicDE-specific changes in this release; it brings the package up to date with upstream.

## 6.6.3.1 (2026-03-23)

- The on-screen display no longer needs an extra Wayland-only component.
- Behind the scenes: code style clean-ups.

## 6.6.3 (2026-03-18)

- Streamlined for SonicDE's X11 desktop: Wayland-specific code has been removed, including from the HDR calibration tool.
- Behind the scenes: documentation and community links, a developer tooling build fix and removal of an obsolete build switch.
