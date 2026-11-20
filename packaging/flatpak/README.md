# Big Qt style for Flatpak (org.kde.KStyle.Big)

The Big application style for Qt programs installed with Flatpak, as an extension of the KDE runtime.

## How the extension reaches a program

The KDE runtime (`org.kde.Platform`) declares an `org.kde.KStyle` extension point.
Flatpak mounts each installed `org.kde.KStyle.*` extension whose branch equals the
runtime's version under `/usr/share/runtime/lib/plugins/<name>`, links the files of
its `styles/` directory into `/usr/share/runtime/lib/plugins/styles`, which is on
`QT_PLUGIN_PATH`, and adds its `lib/` to the library path. The manifest
[org.kde.KStyle.Big.yml](org.kde.KStyle.Big.yml) installs:

```text
/usr/share/runtime/lib/plugins/Big/
  styles/big-qt-theme6.so              the style Qt offers as "Big"
  big-qt-theme/big-qt-theme6-quick.so  the Qt Quick helper, loaded from beside the style
  lib/libbig-qt-theme-common6.so.1     the library both share
```

Only `styles/` is linked into the merged directory, so the style finds its Qt Quick
helper from its own real file; `tests/visual/test_qt_quick_extension_layout.py`
checks that layout.

## Build

The extension is built once, against the oldest runtime the project supports: Qt
loads a plugin built with an older minor version of Qt 6, never a newer one, and
`QT_MIN_VERSION` in the root `CMakeLists.txt` is 6.10.

```sh
flatpak install --user flathub org.kde.Sdk//6.10 org.kde.Platform//6.10
flatpak-builder --user --force-clean --state-dir=../kstyle-state --repo=../kstyle-repo ../kstyle-build packaging/flatpak/org.kde.KStyle.Big.yml
```

The state, build and repository directories sit outside the checkout:
`flatpak-builder` otherwise leaves its `.flatpak-builder` cache in it.

This commits `runtime/org.kde.KStyle.Big/x86_64/6.10` to the repository `../kstyle-repo`.

## Publish under later runtime versions

Flatpak mounts an extension only when its branch equals the runtime's extension
point version, so the 6.10 build serves the 6.11 runtime only under a branch named
6.11. Commit the same files under each later branch, without rebuilding:

```sh
flatpak build-commit-from --src-ref=runtime/org.kde.KStyle.Big/x86_64/6.10 ../kstyle-repo runtime/org.kde.KStyle.Big/x86_64/6.11
```

Repeat for each new runtime version the extension should reach; both refs then point
at the same files.

## What breaks at Qt 7

Qt refuses a plugin built against another major version, and the style links the
Qt 6 libraries. A Qt 7 runtime therefore needs a build against the oldest Qt 7
runtime, and `build-commit-from` restarts from that branch. Reusing one build across
minor versions also holds only while the style uses no private Qt API: a style
that includes Qt's private headers needs a build per minor version.

## Install and select it

The runtime never downloads a KStyle extension on its own (`no-autodownload`), so
the person installs the branch of each runtime their programs use:

```sh
flatpak remote-add --user --no-gpg-verify big-qt-theme ../kstyle-repo
flatpak install --user big-qt-theme org.kde.KStyle.Big//6.10 org.kde.KStyle.Big//6.11
```

The runtime lets every program read the host's `kdeglobals`, so `widgetStyle=Big`
under `[KDE]` there selects the style, as on the host; `QT_STYLE_OVERRIDE=Big`
selects it for one program. The style's own settings, `big-qt-themerc` in the
host's `~/.config`, are not in the sandbox, whose configuration directory is
`~/.var/app/<id>/config`: a Flatpak program draws with the style's defaults.
