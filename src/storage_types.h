#pragma once

#include <QString>
#include <QVector>
#include <QtGlobal>

namespace freesbee::disks {

struct PartitionInfo {
    QString device;        // e.g. "nvd0p3"
    int index = 0;
    QString type;          // e.g. "freebsd-zfs", "efi", "freebsd-swap"
    QString role;          // e.g. "ZFS Pool: zroot", "EFI System (/boot/efi)"
    quint64 sizeBytes = 0;
    double fraction = 0.0; // Proportional size on disk [0..1]
};

struct SmartSummary {
    bool available = false;
    bool toolInstalled = false;
    bool healthy = true;
    int temperatureC = -1;
    int wearPercent = -1;
    quint64 powerOnHours = 0;
    QString statusText;
    bool needsRoot = false;    // smartctl could not open the device as this user
};

struct DiskInfo {
    QString name;          // e.g. "nvd0", "da0"
    QString model;         // e.g. "Samsung 990 PRO 1TB"
    QString serial;
    QString bus;           // "NVMe", "USB", "SATA", "VirtIO", "Disk"
    QString scheme;        // "GPT", "MBR", "Raw"
    quint64 sizeBytes = 0;
    quint64 sectorSize = 512;
    bool removable = false;
    QString summaryNote;   // e.g. "System pool (zroot)" or "exFAT (/media/usb)"
    SmartSummary smart;
    QVector<PartitionInfo> partitions;
};

struct PoolVdev {
    QString name;          // e.g. "nvd0p3", "mirror-0", "ada0p1"
    int indentLevel = 0;
    QString state;         // "ONLINE", "DEGRADED", "FAULTED", "OFFLINE"
    quint64 readErrors = 0;
    quint64 writeErrors = 0;
    quint64 cksumErrors = 0;
};

struct PoolInfo {
    QString name;
    QString health;        // "ONLINE", "DEGRADED", "FAULTED", "UNAVAIL"
    quint64 totalBytes = 0;
    quint64 allocatedBytes = 0;
    quint64 freeBytes = 0;
    QString scrubSummary;
    QVector<PoolVdev> vdevs;

    double usedFraction() const {
        if (totalBytes == 0)
            return 0.0;
        return qBound(0.0, static_cast<double>(allocatedBytes) / static_cast<double>(totalBytes), 1.0);
    }
};

struct SnapshotInfo {
    QString fullName;      // e.g. "zroot/usr/home@weekly-2026-12-26"
    QString dataset;       // e.g. "zroot/usr/home"
    QString shortName;     // e.g. "weekly-2026-12-26"
    quint64 usedBytes = 0;
    quint64 referencedBytes = 0;
    QString createdText;
    QString browsePath;    // e.g. "/usr/home/.zfs/snapshot/weekly-2026-12-26"
};

struct DatasetInfo {
    QString name;
    QString mountPoint;
    quint64 usedBytes = 0;
    quint64 availableBytes = 0;
    quint64 referencedBytes = 0;
    quint64 snapshotsBytes = 0;
    QVector<SnapshotInfo> snapshots;
    qint64 createdSecs = 0;    // creation, seconds since the epoch (0: unknown)
};

struct BootEnvironmentInfo {
    QString name;
    bool activeNow = false;    // 'N' in bectl list -H
    bool activeNext = false;   // 'R' in bectl list -H
    bool activeOnce = false;   // 'T' in bectl list -H
    bool automatic = false;    // freesbee-* created by Updates
    QString mountPoint;
    QString spaceText;
    QString createdText;
};

struct StorageSnapshot {
    QString osRelease;
    QString zfsSummary;
    bool hasZfs = false;
    bool hasBootEnvironments = false;
    bool smartctlInstalled = false;
    QString beUnavailableReason;

    QVector<DiskInfo> disks;
    QVector<PoolInfo> pools;
    QVector<DatasetInfo> datasets;
    QVector<BootEnvironmentInfo> bootEnvironments;
};

} // namespace freesbee::disks
