# Disks

Disks shows physical drives, ZFS pools, datasets, snapshots, and boot environments on Freesbee.

## Sections

### Disks
- Lists physical drives and removable USB media (`geom disk list`, `gpart show`), including model, serial number, partition scheme, and proportional partition layout.
- Shows SMART drive health and temperature when `smartmontools` is installed (`pkg install smartmontools`). Reading it needs administrator rights, so for now a normal user sees a note instead.

### Pools
- Displays imported ZFS pools (`zpool list`, `zpool status`) with health state (`ONLINE`, `DEGRADED`, `FAULTED`), capacity bar, last scrub summary, vdev topology, and `READ` / `WRITE` / `CKSUM` error counters.

### Datasets & Snapshots
- Shows space usage per ZFS dataset (`Used`, `Snapshots`, `Available`) and lists snapshots for the selected dataset.
- Click **Browse in Files** on a snapshot to inspect its read-only `.zfs/snapshot/` directory directly in Files without a reboot.

### Boot Environments
- Lists FreeBSD ZFS boot environments (`bectl list`) with **Running** and **Boots next** indicators, space usage, creation date, and whether each environment was created manually or automatically by Updates (`freesbee-*`).
- If the system does not use ZFS boot environments, Disks explains why and links to the FreeBSD ZFS Handbook.

## Keyboard Shortcuts

| Shortcut | Action |
| --- | --- |
| `Ctrl+1` | Open Disks |
| `Ctrl+2` | Open Pools |
| `Ctrl+3` | Open Datasets & Snapshots |
| `Ctrl+4` | Open Boot Environments |
| `Ctrl+R` / `F5` | Refresh |
| `F1` | Open Help |
| `Ctrl+Q` | Quit |
