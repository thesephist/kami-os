# Cine camera design sheet

> **Archived.** The fork retired this viewer after upstream unified Camera. Commit `3647768` retains the original renderer, export commands, and screenshot tests. See [current capture behavior](../capture-performance.md).

The November 2026 sheet showed seven screens covering Home, the viewfinder, saved feedback, shutter and Color adjustments, Settings, and editing. It documented the two-second wheel readout, the switch from Auto to manual shutter, and the hold gesture that restored Auto.

## How the sheet was made

The November 12 export combined full device captures for Home and two Settings states with four viewfinder illustrations. The renderer used the firmware’s image and chrome routines, Instrument font, RGB565 compositing, and photographer overlay. It reduced a supplied photograph to 224×168 pixels. The unified Camera now uses a 256×192 preview buffer.

Screens were 280×240 pixels and enlarged with nearest-neighbor sampling. The two themes used white annotations on black or black annotations on transparent. Source-rendered menus used the app’s scene builder, list layout, status icons, and representative clock and battery values. Native captures preserved the device’s actual status values. A November 9 menu pixel comparison applied only to the earlier menu layout.

## Color emulation

The renderer treated the supplied photograph as Sunny. It read the signed Q7 matrices from `cine_isp.h` and `cine_film_matrices.h`, estimated the input to the Sunny matrix, applied the selected matrix, and converted YUV to RGB. Mono removed chroma and mapped the Sunny gamma knots to the Mono curve. The final segment approximated the sensor’s separate end slope.

The Color and shutter adjustment illustrations used Mono. Startup, saved feedback, and Settings used Sunny. The emulation affected only the photo region. It could not reconstruct sensor white balance, clipped highlights, ISP processing order, or JPEG artifacts. See the [profile data](../cine-color-modes.md) for the on-device implementation.
