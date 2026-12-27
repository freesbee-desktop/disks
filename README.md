# Disks

Disks, OpenZFS pools, datasets, snapshots, and boot environments for the [Freesbee](https://github.com/freesbee-desktop/freesbee) desktop.

![Disks screenshot](docs/screenshots/disks.png)

## Features

This first version is a read-only storage viewer for FreeBSD that never asks for a password:

- **Physical Disks:** inspects attached drives (`geom disk list`), proportional partition layouts (`gpart show`), mount points, and optional SMART health (`smartctl` when installed; reading it needs administrator rights, so a normal user sees a note instead).
- **OpenZFS Pools:** shows pool health (`ONLINE`, `DEGRADED`, `FAULTED`), capacity and fragmentation, last scrub summary, and per-vdev `READ` / `WRITE` / `CKSUM` error counters (`zpool list`, `zpool status`).
- **Datasets & Snapshots:** lists ZFS datasets with used, available, compression ratio, and mount points (`zfs list`), alongside snapshots with one-click **Browse in Files** into `<mountpoint>/.zfs/snapshot/<name>`.
- **Boot Environments:** displays FreeBSD boot environments (`bectl list`), clearly distinguishing the currently running environment, the next-boot target, automatic `freesbee-*` update snapshots, and manual entries, with a graceful explanation on non-ZFS systems.
- **Desktop integration:** built on `Freesbee.UI`, follows light and dark themes, ships with `pt_BR` translations, and opens integrated `F1` Help documentation.

## Building

### FreeBSD 15

```sh
pkg install cmake ninja git pkgconf qt6-base qt6-declarative qt6-tools
cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build --output-on-failure
```

To build against local checkouts of Freesbee and Mahina:

```sh
cmake -B build -G Ninja \
  -DFETCHCONTENT_SOURCE_DIR_FREESBEE=/path/to/freesbee \
  -DFETCHCONTENT_SOURCE_DIR_MAHINA=/path/to/mahina
cmake --build build
```

## Usage

```sh
./build/freesbee-disks                        # Inspect local disks, ZFS, and boot environments
./build/freesbee-disks --demo                 # Offline sample FreeBSD + OpenZFS machine
./build/freesbee-disks --demo --page pools    # Jump directly to Pools (disks|pools|datasets|be)
./build/freesbee-disks --demo-no-zfs          # Preview the non-ZFS / UFS fallback views
```

## Shortcuts

- `Ctrl+1` — Physical Disks
- `Ctrl+2` — OpenZFS Pools
- `Ctrl+3` — Datasets & Snapshots
- `Ctrl+4` — Boot Environments
- `Ctrl+R` / `F5` — Refresh storage data
- `F1` — Open Help
- `Ctrl+Q` — Quit

## Changelog

See [CHANGELOG.md](CHANGELOG.md).

## Security

> [!IMPORTANT]
> Please do not report security problems in public issues: email
> security@freesbee.dev instead. See [SECURITY.md](SECURITY.md).

## License

BSD-2-Clause. See [LICENSE](LICENSE).
