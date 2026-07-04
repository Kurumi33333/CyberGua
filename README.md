# CyberGua

ESP32-S3 / LILYGO T-Display-S3 based cyber divination terminal.

## Current stage

`ai/v0.1-foundation` introduces the v0.1 engineering foundation:

- `main.cpp` only keeps the Arduino entrypoint.
- `CyberGuaApp` owns the app lifecycle and page state machine.
- `InputDriver` handles two-button debounce and short/long press events.
- `DisplayDriver` owns TFT_eSPI and Sprite double buffering.
- `UiPages` renders Boot / title / casting / summary / triple / detail / history / settings pages.
- `RandomSource` centralizes entropy and random generation.
- `GuaEngine` returns structured `GuaResult` data for the UI.

## Commands

```bash
pio run
pio run -t upload
pio device monitor
```

## Button map

| Button | Short press | Long press |
|---|---|---|
| SIDE | Next page | Settings / Home |
| BOOT | Cast / Confirm / Detail next | Recast |

The reset key is not used by the app.
