![Spacedock Light for Omarchy. An orange rocket rises past a pale crescent over sunlit mesas.](docs/cover.webp)

**Spacedock Light** brings the two worlds of [Spacedock Dark](https://github.com/priard/omarchy-spacedock-dark-theme) into daylight.
The terminal looks like navy ink on ivory paper. A copper edge marks the active window.
Behind it, the rings of Horizon turn from gold to blue.

[Install](#install) · [Colors](#colors) · [Wallpapers](#wallpapers) · [Login](#login-and-motion) · [Unlock](#unlock) · [Screensavers](#screensavers) · [About](#about) · [Download v1.0.1](https://github.com/priard/omarchy-spacedock-light-theme/releases/tag/v1.0.1)

![Horizon on a 32:9 desktop with Neovim on the left, Foot on the right and the Spacedock plugin below.](docs/desktop.webp)

## Install

Tested with Omarchy 4.6.1. This command installs and applies the theme.
It replaces an existing `spacedock-light` folder, so save any local changes first.
You can keep Spacedock Dark alongside it.

```sh
omarchy theme install https://github.com/priard/omarchy-spacedock-light-theme.git
```

Press **Ctrl + Shift + Super + Space** to find [the planet cover](preview.png)
in the theme picker. The [Spacedock plugin](https://github.com/priard/spacedock)
adds the dock shown here. The theme works on its own.

The base install includes the palette, shell, keyboard accent, wallpapers
and login intro. The [unlock design](#unlock), [screensavers](#screensavers)
and [About logo](#about) are optional.

<details>
<summary>Install the release archive without changing the current desktop</summary>

Download the [theme archive](https://github.com/priard/omarchy-spacedock-light-theme/releases/download/v1.0.1/spacedock-light-1.0.1.tar.gz)
and [checksum](https://github.com/priard/omarchy-spacedock-light-theme/releases/download/v1.0.1/spacedock-light-1.0.1.tar.gz.sha256).
From the download directory, verify the archive and extract it into a new folder.

```sh
dest="$HOME/.config/omarchy/themes/spacedock-light"
sha256sum -c spacedock-light-1.0.1.tar.gz.sha256 &&
  mkdir -p "$HOME/.config/omarchy/themes" &&
  mkdir "$dest" &&
  tar -xzf spacedock-light-1.0.1.tar.gz --strip-components=1 -C "$dest"
```

When ready, select **Spacedock Light** in the picker or run `omarchy theme set spacedock-light`.

</details>

<details>
<summary>Update a Git installation</summary>

With Spacedock Light active, pull the changes and refresh the palette.

```sh
git -C ~/.config/omarchy/themes/spacedock-light pull --ff-only &&
  omarchy theme refresh
```

Run the install command for each optional extra again to refresh its copy outside the theme folder.

</details>

## Colors

![Spacedock Light terminal palette and color samples](docs/palette.png)

The [palette](colors.toml) gives regular text **13.77:1** contrast on ivory.
Selected text in Foot measures **12.93:1** on turquoise. The lowest contrast
among the 15 ANSI inks on ivory is **5.79:1**.

The [shell](shell.toml) carries these colors through the bar, menus, launcher,
notifications and password prompts. Omarchy uses the splash colors for boot
and sign-in. Supported keyboards pick up the [orange backlight](keyboard.rgb).

![Neovim in Foot showing Lua syntax on the 16:9 edition of Liftoff.](docs/editor.webp)

The staged previews use the Spacedock plugin, Papercraft icons and Neovim
with Aether. [How the previews were made](artwork/README.md#desktop-previews)

## Wallpapers

**Horizon** puts a banded planet in the center of the desktop.
**Liftoff** follows a rocket above a desert launch station. Both panoramas
fill 32:9, 21:9, 16:9 and 16:10 displays with a center crop.

| Display | Resolution | Horizon | Liftoff |
| --- | --- | --- | --- |
| 32:9 · Installed | 7680 × 2160 | [Panorama](backgrounds/1-horizon.webp) | [Panorama](backgrounds/3-liftoff.webp) |
| 16:9 | 3840 × 2160 | [Planet](editions/16x9/1-horizon.webp) | [Launch](editions/16x9/3-liftoff.webp) |
| 16:10 | 3456 × 2160 | [Planet](editions/16x10/1-horizon.webp) | [Launch](editions/16x10/3-liftoff.webp) |

Open [the gallery](docs/index.html) locally from a checkout to compare the
crops. The alternate Liftoff editions leave space for an editor on the left.
Try one from the repository root with `omarchy theme bg set "$PWD/editions/16x10/3-liftoff.webp"`.

<details>
<summary>See Liftoff at full resolution</summary>

These two crops come straight from the finished wallpaper. Look for the
support wires on the dishes, the two windows on the rocket and the small
craters along the inner edge of the crescent.

![Radio dishes, antenna lattice and control room windows on the left mesa.](docs/station-detail.png)

![A slender orange rocket, a cratered crescent and two lattice towers above the launch station.](docs/launch-detail.png)

</details>

## Login and motion

![The camera pulls back from a close view of the cloud bands and comes to rest on Horizon.](docs/arrival.webp)

**[Horizon](backgrounds/intros/1-horizon.mp4)** starts close to the clouds.
Over 4.5 seconds the camera pulls back, then Omarchy switches to the
matching still. The startup animation plays once per session after sign-in.

With Spacedock Light active and Hyprland animations on, select the installed
Horizon panorama and enable background intros globally.

```sh
omarchy theme bg set ~/.local/state/omarchy/current/theme/backgrounds/1-horizon.webp
omarchy theme bg intro enable
```

Use `omarchy theme bg intro disable` to turn intros off for all themes.
To replay just this clip over Horizon, run

```sh
owe intro --start first-frame ~/.local/state/omarchy/current/theme/backgrounds/intros/1-horizon.mp4
```

**[Drift](backgrounds/4-drift.mp4)** keeps moving. A moon crosses the rings
while the planet turns through a silent 16-second loop.
[Watch the 16:9 preview](docs/drift.mp4) or switch to Drift with

```sh
omarchy theme bg set ~/.local/state/omarchy/current/theme/backgrounds/4-drift.mp4
```

Both wallpaper videos use 10-bit HEVC. Horizon runs at 5120 × 1440 and 60 fps.
Drift runs at 3840 × 1080 and 30 fps. Use `omarchy theme bg next` to cycle through the backgrounds.

## Unlock

![The clock and password field fade away as the planet recedes into Horizon.](docs/unlock.webp)

**Spacedock Light Horizon** holds the first frame while the screen is locked.
After authentication, a two-second animation ends at the same camera position
as the Horizon wallpaper. The login intro setting works independently.

[Wide lock screen](docs/unlock-wide.webp) · [H.264 clip](extras/lock/spacedock-light-horizon.mp4) · [Design](extras/lock/Spacedock-Light-Horizon.qml)

<details>
<summary>Set up Lock Explorer and Qt Multimedia</summary>

This optional design uses [Lock Explorer](https://github.com/SirJul1337/omarchy-lock-explorer),
tested with version 2.1.0. The plugin takes over the lock screen.
Review it before enabling it. For a fresh install, run

```sh
omarchy pkg add qt6-multimedia qt6-multimedia-ffmpeg
omarchy plugin add https://github.com/SirJul1337/omarchy-lock-explorer.git --enable
```

If the plugin was already running when you added Qt Multimedia, run
`omarchy restart shell` once.

</details>

With Lock Explorer ready, select **Horizon** in Spacedock Light.
Install the design and preview it without locking the session. Press Escape to close.

```sh
cd ~/.config/omarchy/themes/spacedock-light/extras
./install unlock
./install preview unlock
```

Pick **Spacedock Light Horizon** in Lock Explorer or run

```sh
omarchy-shell lock setDesign my-spacedock-light-horizon
```

For the smoothest transition, keep Horizon as the wallpaper, leave
**Unlock video ends as your wallpaper** off and use **1×** clip speed.
**Reduce motion** can skip playback. With another wallpaper selected,
the desktop will return to that image. Turn on **Design follows the theme**
in Lock Explorer before choosing a design to remember it per theme.

## Screensavers

![Four Omarchy screensavers showing a ringed planet, a rocket, a black hole and the Spacedock wordmark.](docs/screensavers.png)

Preview a drawing before installing it. Replace `orbital` with any name in the table.

```sh
cd ~/.config/omarchy/themes/spacedock-light/extras
./install preview orbital
./install screensaver orbital
```

| Drawing | Preview |
| --- | --- |
| [orbital](extras/branding/orbital.txt) | Characters fly in from four sides to draw the rings. |
| [liftoff](extras/branding/liftoff.txt) | Fireworks trace the launch. |
| [singularity](extras/branding/singularity.txt) | Characters collapse into a black hole and scatter. |
| [spacedock](extras/branding/spacedock.txt) | Beams of light sweep across the lettering. |

During idle time the [Omarchy screensaver](https://github.com/omacom/omarchy-screensaver)
chooses its effects and colors on a black background. The helper leaves the idle timer and screensaver toggle alone.

## About

<p align="center">
  <img src="docs/about.webp" width="370" alt="The animated About logo with a ringed planet, two moons and the Spacedock Light signature.">
</p>

The [About logo](extras/branding/about.txt) fits in 43 columns and uses
Omarchy’s own highlight animation. To install it and open About, run

```sh
~/.config/omarchy/themes/spacedock-light/extras/install about
omarchy launch about
```

[Lettering studies and color swatches](artwork/wordmarks)

## Install or remove the extras

With Lock Explorer ready, `~/.config/omarchy/themes/spacedock-light/extras/install all`
installs the unlock design, Orbital and the About logo. Select the new lock design
when you want to use it. About and the screensavers also work independently of Lock Explorer.

The [branding helper](extras/branding-hook) saves your previous files under
`~/.local/state/omarchy/spacedock-light/`. Two theme hooks restore them when
you leave Light and apply your selections when you return. This lets you switch
directly between Light and Dark. If you edit an active file, the helper keeps
your edits and reports the location of the saved copy.

To uninstall, choose another lock design first. Run these commands before
deleting the theme folder.

```sh
cd ~/.config/omarchy/themes/spacedock-light/extras
./install status
./install remove
```

Use `./install remove unlock`, `./install remove screensaver` or `./install remove about`
to remove a single component. Lock Explorer stays installed.

[Artwork and verification](artwork/README.md) · [Changelog](CHANGELOG.md) · [Spacedock Dark](https://github.com/priard/omarchy-spacedock-dark-theme)
