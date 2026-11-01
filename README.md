# big-qt-theme

The Qt application style and the KWin window decoration of the Big desktop.

The style draws Qt programs as libadwaita draws GTK ones, so both toolkits
share one look: Adwaita metrics and state overlays, the depth relief and
translucency BigStyle publishes, an accent-filled default button and a tinted
current sidebar row. The decoration is the frame the Big compositor draws, for
sessions that run KWin.

BigStyle writes the settings to `~/.config/big-qt-themerc`; neither part has a
settings page of its own.

High contrast follows the settings portal's `org.freedesktop.appearance
contrast`: the style lays the colour scheme `HighContrastColorScheme` names over
the program, sets the relief aside, rings controls in `HighContrastEdgeAlpha`
of the text colour and widens the caret; turning it off hands the program back
its own palette.

## Origin

The code descends from [Klassy](https://github.com/paulmcauley/klassy) by Paul A
McAuley, itself derived from KDE's [Breeze](https://invent.kde.org/plasma/breeze).
The window decoration starts from Breeze's, so fixes made there can be carried
over.

## Build

```sh
cmake -B build -DCMAKE_INSTALL_PREFIX=/usr -DKDE_INSTALL_USE_QT_SYS_PATHS=ON
cmake --build build
cmake --install build
```

`-DBUILD_QT5=OFF` builds the Qt 6 style only. With `BUILD_TESTING` on and PyQt6
installed, `ctest --test-dir build` renders each surface of the style in every
mode.

## Using it

- Application style: `Big` (`widgetStyle=Big` in `kdeglobals`).
- Window decoration: `org.biglinux.big-decoration` (`library=` under
  `[org.kde.kdecoration2]` in `kwinrc`).
