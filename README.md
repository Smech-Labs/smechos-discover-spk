# smechos-discover-spk

A [Plasma Discover](https://invent.kde.org/plasma/discover) backend for **spk**, the package manager of SmechOS.

Discover finds applications through AppStream and installs them through a backend. SmechOS has no DNF and no
PackageKit, so Discover talks to spk instead: this backend runs `spk --json` for everything it reads and a small
privileged helper (KAuth: polkit asks for the administrator password, and remembers it for the session) for everything that changes the system.

Version 0.1.0. It needs spk 2.7.1 or newer, and is built inside Discover 6.8.4. Release test, on a Fedora Rawhide
test system without SmechOS packages: Discover picks spk as its backend, installs Firefox, and Firefox launches.

## How it works

| Piece | What it does |
| ----- | ------------ |
| `SpkBackend` | Loads packages with `spk --json -C list all` (from the metadata cache, no network, no root) and the AppStream catalog, and answers Discover's searches. |
| `SpkResource` | One package: AppStream name, icon, summary and screenshots when the catalog has them, otherwise spk's data. |
| `SpkTransaction` | Install and remove, through the KAuth helper; progress comes from spk's JSON events. |
| `SpkUpdater` | Upgrades, from `spk --json -C list updates`; refreshing metadata runs as root. |
| `spk_kauth_helper` | Runs `/usr/bin/spk --json -y install|remove|update|upgrade` as root. Package names from the caller must be plain names (never an option), and the program path is fixed. |

AppStream data (the catalog Discover needs to show Firefox as an application) comes from the repository, not from
this backend.

## Tests

- `SpkBackend/autotests/SpkBackendTest.cpp` loads the plugin as Discover does and checks that Firefox is found by its
  AppStream URL and by search, with the AppStream name and the spk package data. Run it in a Discover build with
  `-DBUILD_TESTING=ON`, `SPK_BACKEND_PLUGIN` (the plugin) and `SPK_BINARY` (a spk wrapper from `tests/make-test-env.sh`).
- `tests/spk-firefox.qml` is the full GUI test (open Firefox, press Install) for a VM with polkit and a system bus.
  The headless setups tried so far do not run Discover's QML test runner at all, even for its own dummy backend.

## Building

The backend is not a standalone library: Discover's plugin API is private. It is built inside Discover's source tree:

```
cp -r SpkBackend discover-6.8.4/libdiscover/backends/
# add to libdiscover/backends/CMakeLists.txt:
#   option(BUILD_SpkBackend "Build the SmechOS spk backend" ON)
#   if (BUILD_SpkBackend AND AppStreamQt_FOUND)
#       add_subdirectory(SpkBackend)
#   endif()
```

`smechos-rpm-recipes` carries this as a patch on the `plasma-discover` recipe.

## License and credits

The backend is derived from Discover's `AlpineApkBackend` by Alexey Minnekhanov (2020) and keeps its license:
`GPL-2.0-only OR GPL-3.0-only OR LicenseRef-KDE-Accepted-GPL`, see `LICENSES/`. Discover is KDE's.
Contributions need a sign-off, see `DCO.md`.
