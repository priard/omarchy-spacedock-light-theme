# Artwork and verification

## Horizon and Drift

The [renderer](horizon.cpp) shares the camera paths and noise functions of
[Spacedock Dark](https://github.com/priard/omarchy-spacedock-dark-theme/tree/v1.2.2/artwork).
A higher sun illuminates the cloud bands in Light. The outer rings shift
to blue against the pale sky, with warm dust in the inner bands. The
renderer integrates opacity over each pixel to keep the narrow rings
steady as the camera moves.

Horizon stops at 4.1 seconds and holds through the end of the intro.
The unlock camera starts at rest with room above the planet for a clock.
It reaches the same pose at 1.94 seconds. Drift renders a single orbit
on the half-open interval [0, 16) so the loop never repeats its first frame.

## Liftoff

The [morning painting](liftoff-wide.png) follows the rocket and crescent
from the night launch in Spacedock Dark. The [print script](paintings.sh)
combines the enlarged frame with some of the original brush texture.
It lightens the blue sky, then [the print pass](liftoff.cpp) fits two
detail paintings to the panorama. The [launch](liftoff/launch-wide.png)
contains the rocket windows, etched lunar surface, lattice towers and
control room. The [tracking station](liftoff/tracking.png) covers the two
radio dishes and their support frames.

The print pass uses the same fixed grain pattern as Spacedock Dark, with
a lighter touch in daylight. A single exposure change affects all three
channels. It peaks in the midtones and falls away near the brightest
exhaust and deepest shadows. All three sizes come from the same
uncompressed print. The rocket sits 60% of the way across
the panorama and around 72% across the two smaller prints.

## Rebuild the wallpapers

Run commands from the repository root. Rendering uses GCC with C++20 and
OpenMP, Qt 6 Gui, pkg-config, ImageMagick 7 and FFmpeg with libx264,
libx265 and HEVC NVENC. The intro uses an NVIDIA encoder. The other
video targets use software encoders.

For Liftoff, keep the [Real-ESRGAN executable and its models](https://github.com/xinntao/Real-ESRGAN/releases/tag/v0.2.5.0)
together. Put `realesrgan-ncnn-vulkan` on PATH or set `REALESRGAN` to its
full path. The default is `GRAIN=0.65`. Set `GRAIN=0` to skip the added print grain.

```sh
artwork/render.sh paintings
artwork/render.sh stills
artwork/render.sh intro
artwork/render.sh loop
artwork/render.sh unlock
```

Run `artwork/render.sh` with no arguments to rebuild all five targets.
Intermediate frames and compiled tools stay under `build/`.

## Checks

```sh
artwork/check-colors.py
artwork/check.sh
artwork/check-extras.sh
```

The palette check uses Python 3.11 or newer. It measures the terminal
inks against ivory and secondary surfaces, then composites translucent
shell components before testing their text. The full check includes the
palette check and needs Omarchy 4.6.1, ImageMagick, FFmpeg and Bash.
The Omarchy preview receives a decoded poster for Drift so it can treat
every top-level wallpaper as an image. The report goes to the terminal
and the desktop preview to `build/desktop.png`.

The checks cover the theme picker, login intro with the global toggle on
and off, display crops, video formats, decoded last frames and the loop
boundary. If `build/horizon` exists, the checks also compare the uncompressed
frames at zero and sixteen seconds, the camera poses at the two transitions
and the clearance of the outer ring and near moon in a 16:10 crop.

The extras check uses a disposable home with Qt Multimedia available.
It exercises Omarchy’s native screensaver renderer, About animation,
installation, backups and removal. A local stand-in handles Lock Explorer IPC.
To test switching in both directions, point `SPACEDOCK_DARK_DIR` at a trusted
Dark checkout. This runs its installer and hooks inside the test profile.

## Desktop previews

Open the [local gallery](../docs/index.html) from a checkout. The stills
show a staged desktop in headless Sway. Foot, JetBrains Mono and Neovim
with Aether use Omarchy’s generated colors. The windows, borders, status
line and terminal output are staged. The [Spacedock plugin](https://github.com/priard/spacedock)
0.13.1 shows eight sample workspaces and simulated devices. The picker
uses a separate camera to fit the planet, title and dock inside the card.

The unlock preview combines a capture from Lock Explorer 2.1.0 with the
actual unlock clip and still. The clock and input field fade over 250 ms.
No password was entered. The [design](../extras/lock/Spacedock-Light-Horizon.qml)
uses Lock Explorer’s components and follows its clip layout.
[Lock Explorer license](../extras/lock/Lock-Explorer-LICENSE.txt)

The four screensaver images come from the native Omarchy renderer, which
chooses its own colors on black. The About logo uses Omarchy’s highlight
animation. The gallery also includes a 16:9 H.264 preview of Drift for players
without 10-bit HEVC support.

The palette and desktop previews use Omarchy’s Papercraft icons. The
recolored Neovim mark is by Jason Long
([CC BY 3.0](https://creativecommons.org/licenses/by/3.0/)).
The footprint in the recolored Foot icon is by Lennard Hofmann
([CC BY-SA 4.0](https://creativecommons.org/licenses/by-sa/4.0/)).

## Release archive

Run `artwork/package.sh` from a committed checkout. It archives the runtime
files and optional extras from HEAD, creates a SHA-256 checksum and
compares the extracted files with the checkout. The compressed archive and
checksum are in `build/releases/`. The gallery, alternate editions and
rendering sources remain in the full repository.
