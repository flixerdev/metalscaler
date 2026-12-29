# MetalScaler HUD prototype

Standalone macOS AppKit/Core Graphics design prototype. Uses the official banner-dark.svg logo geometry and palette. All telemetry is simulated; this is not an in-game renderer or performance benchmark.

Build and test on macOS:

```sh
swiftc -O -warnings-as-errors HUD.swift -o /tmp/MetalScalerHUD
/tmp/MetalScalerHUD --self-test
/tmp/MetalScalerHUD
```

Ctrl+Shift+F10 toggles visibility; F11 cycles modes; F12 cycles corners (same modifiers). Global keyboard monitoring may require macOS permissions. The self-test invokes the event handler directly and checks window visibility, mode/position cycles and timer lifecycle. Physical keyboard delivery and fullscreen compatibility remain unverified. Quit with Ctrl+C in the launching terminal.

The desktop prototype uses a 60 Hz timer and Core Graphics redraws, not the planned allocation-free native Metal pass. It stops its timer after hiding. No GPU overhead claim is made. Future integration must use verified displayed-frame telemetry, preserve temporal history and native fallback, and render after final game composition. Do not couple this prototype to the active temporal mission.
