# Midea AC Remote

Midea Electric AC remote control for Flipper Zero.

Fork of [xakep666/flipperzero-midea-ac-remote](https://github.com/xakep666/flipperzero-midea-ac-remote), adding a
Timer page with a Flipper-side ON/OFF scheduler and a reverse-engineered native AC timer.

Compatible with "RG10B(B)/BGEF" remote type and probably others similar: "RG10B(B1)/BGEFU1", "RG10B1(B)/BGEF", "RG10B2(B)/BGCEF",
"RG10B10(B)/BGEF", and Ariston units using the same protocol family.

Based on [Mitsubishi AC Remote](https://github.com/achistyakov/flipperzero-mitsubishi-ac-remote) code by [@achistyakov](https://github.com/achistyakov).

Black top-right corner of the button indicates long-press availability. Actions:
* "Swing" button: sends command to toggle vertical swing instead of horizontal one (if supported)
* "LED" button: sends command to change between desired and ambient temperature indication (if supported)
* "Fan" button: toggle silent mode if supported, reset on power off, if mode or fan power changed or if "Turbo"/"Clean" pressed.

From the main screen, press Up/Down past the top/bottom row to open the Timer page: schedule any number of
absolute or relative ON/OFF entries (Flipper must stay on), or use the native AC timer (0.5h-8h, AC handles it,
no need to keep the Flipper on).
