# Big Qt theme (big-qt-theme)

The Qt application style and KWin window decoration that make Qt programs look like GTK ones on the Big desktop.

- Qt programs drawn as libadwaita draws GTK ones: Adwaita shapes and state
  overlays, an accent-filled default button and a tinted current sidebar row.
- Denser spacing than libadwaita's: Qt programs show more options per window,
  and at GTK's spacing their dialogs do not fit a 720p screen.
- The relief, translucency and layout BigStyle publishes, in both toolkits.
- High contrast from the settings portal, with no restart.
- A window frame that matches the Big compositor's, for sessions that run KWin.

## Install

No package repository carries it yet. Build and install it from source:

```sh
cmake -B build -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX=/usr -DKDE_INSTALL_USE_QT_SYS_PATHS=ON
cmake --build build
sudo cmake --install build
```

It needs Qt 6, KDecoration 3 and KDE Frameworks 6 (KColorScheme, KConfig,
KCoreAddons, KGuiAddons, KIconThemes, KWindowSystem, FrameworkIntegration). The
Qt 5 style builds too, with the Frameworks 5 counterparts; `-DBUILD_QT5=OFF`
skips it. [pkgbuild/PKGBUILD](pkgbuild/PKGBUILD) builds the
`big-qt-theme` and `big-qt-theme-qt5` packages.

Flatpak programs on the KDE runtime take the style from the
`org.kde.KStyle.Big` extension, built once and published for each runtime
version: [packaging/flatpak/README.md](packaging/flatpak/README.md).

## Use

- Application style: `Big`, set as `widgetStyle=Big` under `[KDE]` in `kdeglobals`.
- Window decoration: `org.biglinux.big-decoration`, set as `library=` under
  `[org.kde.kdecoration2]` in `kwinrc`.

BigStyle writes the settings to `~/.config/big-qt-themerc`. The
[settings reference](docs/settings.md) lists every key, its range and default,
and when a change applies.

High contrast follows the settings portal's `org.freedesktop.appearance
contrast`: the style lays the colour scheme `HighContrastColorScheme` names over
the program, sets the relief aside, rings controls in `HighContrastEdgeAlpha` of
the text colour, widens the caret and makes windows, menus and bars opaque, the
title bar too. Turning it off hands the program back its own palette. Reduced
motion, from the same portal, stops every animation.

## Platform theme

`big` is the Qt platform theme: the part of Qt that takes a desktop's settings.
Under it a Qt program gets the colours, fonts, icons and widget style that
`kdeglobals` holds, follows them when BigStyle changes them, and opens the
desktop's own file chooser through xdg-desktop-portal. A widget program loads
neither Qt Quick nor GTK for it.

- On the BigLinux desktops (`XDG_CURRENT_DESKTOP` is `big-compositor:big` or
  `big:KDE`) Qt picks it with nothing set.
- On any other desktop, export `QT_QPA_PLATFORMTHEME=big`.
- On Plasma (`XDG_CURRENT_DESKTOP=KDE`) it steps aside even when the variable
  names it, and Plasma's own theme stays in charge.

Without a file chooser in the portal, Qt draws its own file dialog.

## Test

With `BUILD_TESTING` on, `ctest` renders each surface of the style in five modes
(plain, compact, elevated, translucent, high contrast) and checks the
decoration's frame shadow and title bar shape:

```sh
cmake -B build -DBUILD_TESTING=ON
cmake --build build
ctest --test-dir build --no-tests=error
```

The style tests need PyQt6. Configuring with `BUILD_TESTING` on needs Python 3
and `dbus-run-session`, which the decoration's high-contrast mode runs under.
Without PyQt6 the build still configures, and ctest fails one test that names
what is missing. The test of which desktops select the platform theme starts a
headless `weston`, and fails by name without it.

## Origin

The code descends from [Klassy](https://github.com/paulmcauley/klassy) by Paul A
McAuley, itself derived from KDE's [Breeze](https://invent.kde.org/plasma/breeze).
The window decoration starts from Breeze's, so fixes made there can be carried
over.

## License

GPL-2.0-or-later, with parts under GPL-2.0-only OR GPL-3.0-only, MIT and the
other licenses in [LICENSES](LICENSES); files name theirs in an SPDX header.
