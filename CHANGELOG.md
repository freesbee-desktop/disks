# Changelog

## Unreleased

- Build: built as C++20 (C++17 before), the standard Freesbee and its apps
  follow.

## 0.45.0

- New: first public release of Disks (`freesbee-disks`), a read-only view of
  disks, ZFS pools, datasets and snapshots, and boot environments:
  - **Physical Disks:** lists drives, partition bars, GPT/MBR partition tables, mount points, and optional SMART health readings.
  - **OpenZFS Pools:** displays pool health, capacity, fragmentation, scrub history, and vdev error counters.
  - **Datasets & Snapshots:** shows ZFS datasets and snapshots with read-only **Browse in Files** access to `.zfs/snapshot/`.
  - **Boot Environments:** lists `bectl` boot environments, active/next-boot states, automatic vs. manual badges, and a clear explanation on non-ZFS setups.
  - **Offline demo & localization:** includes `--demo` and `--demo-no-zfs` modes, Brazilian Portuguese (`pt_BR`) translations, integrated `F1` Help documentation, and core parser/security unit tests.
