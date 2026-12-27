# Security

## Reporting a problem

Please do not report security problems in public issues or pull requests.
Write to **security@freesbee.dev** instead, with what you found, how to
reproduce it, and the Disks version or commit. You will get an answer within
a week. Once a fix is out, the problem is described in the release notes, with
credit to you if you want it.

Freesbee is a one-person project for now: there is no bug bounty.

## Supported versions

Only the latest release, and the `main` branch, get security fixes.

## Threat model and boundaries

Stage 1 of `freesbee-disks` is strictly read-only and runs entirely as an
unprivileged user process with no privilege escalation, no network access,
and no shell execution.

- **No shell invocation or PATH reliance:** on FreeBSD, storage metadata is
  collected by invoking fixed absolute system paths (`/sbin/geom`,
  `/sbin/gpart`, `/sbin/zpool`, `/sbin/zfs`, `/sbin/bectl`, and optionally
  `/usr/local/sbin/smartctl`) directly via `QProcess` with explicit argument
  lists. No user-controlled strings are passed to a shell.
- **Bounded command output:** every subprocess call enforces a strict timeout
  and caps captured stdout at 4 MiB so a malformed or stalled tool cannot
  exhaust memory or hang the UI.
- **Plain-text rendering and input sanitization:** drive descriptions, serial
  numbers, partition labels, ZFS dataset names, snapshot names, and boot
  environment names are treated as untrusted text, sanitized of control and
  bidirectional override characters, and rendered exclusively with
  `Text.PlainText`.
- **Snapshot browsing confinement:** the **Browse in Files** action only
  opens local directories whose canonical path matches an existing
  `<mountpoint>/.zfs/snapshot/<snapshot>` directory without path traversal
  (`..`), control characters, or arbitrary URL schemes.
- **External links:** `freesbee-disks` makes no network requests of its own.
  Documentation and About links are restricted to `https://` URLs with a
  non-empty host, no embedded credentials, and no control characters.
- **Future write operations (Stage 2):** any future privileged storage action
  (creating or destroying snapshots, scrubbing pools, managing boot
  environments, formatting drives) will be routed through `freesbee-helperd`
  with explicit authorization rather than running `freesbee-disks` as root.
