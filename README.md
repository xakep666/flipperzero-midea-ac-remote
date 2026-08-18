# Midea AC Remote

Midea Electric AC remote control for Flipper Zero.

> This is a fork of [xakep666/flipperzero-midea-ac-remote](https://github.com/xakep666/flipperzero-midea-ac-remote)
> by [@xakep666](https://github.com/xakep666), extended with a scheduling/timer scene and a reverse-engineered
> native AC timer. Verified against an Ariston AC unit, which uses the same Midea protocol.

Compatible with `RG10B(B)/BGEF` remote type and probably others similar: `RG10B(B1)/BGEFU1`, `RG10B1(B)/BGEF`, `RG10B2(B)/BGCEF`,
`RG10B10(B)/BGEF`, and Ariston units using the same protocol family.

Based on [Mitsubishi AC Remote](https://github.com/achistyakov/flipperzero-mitsubishi-ac-remote) code by [@achistyakov](https://github.com/achistyakov).

Protocol description [here](./lib/hvac_midea/README.md).

![Screenshot](img/screenshot.png)

![Screenshot silent mode](img/screenshot_silent_mode.png)

Black top-right corner of the button indicates long-press availability. Actions:
* "Swing" button: sends command to toggle vertical swing instead of horizontal one (if supported)
* "LED" button: sends command to change between desired and ambient temperature indication (if supported)
* "Fan" button: toggle silent mode if supported, reset on power off, if mode or fan power changed or if "Turbo"/"Clean" pressed.

## Timer / scheduling

From the main remote screen, press Up (while already on the top row) or Down (while already on the bottom row)
to open the Timer page. Two ways to schedule ON/OFF:

* **Flipper-side scheduler**: add any number of absolute (HH:MM) or relative ("in N minutes") ON/OFF entries.
  Requires the Flipper to stay powered on with the app in the foreground for the whole scheduled window - external
  apps on Flipper Zero cannot run in the background (this is a platform limitation, not specific to this app).
  Entries persist across an app restart.
* **Native AC timer**: sends the AC's own built-in sleep-timer command (reverse-engineered from the original
  remote), so the AC handles the countdown itself and the Flipper doesn't need to stay on. Currently supports
  0.5h-8.0h in half-hour steps for a single ON slot and a single OFF slot (the AC's own hardware limit - no queue
  of multiple events). The real remote's range goes up to 24h with a coarser 1h step past 10h, but that part of
  the encoding hasn't been captured/verified yet.

## Building
```shell
# Clone repository
git clone https://github.com/dannydenovi/flipperzero-midea-ac-remote.git
cd flipperzero-midea-ac-remote

# Build the application
ufbt build

# Build and launch the application
ufbt launch
```

## TODO
- [ ] Publish to Flipper App Catalog
- [x] Support Silent mode
- [ ] Support Night mode
- [x] Support timers setting (Flipper-side scheduler + native AC timer up to 8h)
- [ ] Native AC timer: cover 8.5h-24h range (1h-step encoding past 10h unknown)
- [ ] Support external IR emitter (?)
