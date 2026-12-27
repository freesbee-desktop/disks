#include "backend/demo_backend.h"
#include "storage_parsers.h"

#include <QCoreApplication>
#include <QDateTime>

namespace freesbee::disks {

namespace {
constexpr quint64 MiB = 1024ULL * 1024ULL;
constexpr quint64 GiB = 1024ULL * MiB;
constexpr quint64 TiB = 1024ULL * GiB;

// Sample dates shown like real ones: in the locale's short format.
QString demoWhen(const char *isoDateTime)
{
    return formatTimestamp(QDateTime::fromString(QString::fromLatin1(isoDateTime), QStringLiteral("yyyy-MM-dd HH:mm"))
                               .toSecsSinceEpoch());
}
}

DemoBackend::DemoBackend(bool withoutZfs)
    : m_withoutZfs(withoutZfs)
{
}

StorageSnapshot DemoBackend::query()
{
    StorageSnapshot snap;
    snap.osRelease = QStringLiteral("FreeBSD 15.1-RELEASE");
    snap.smartctlInstalled = true;

    DiskInfo nvme;
    nvme.name = QStringLiteral("nvd0");
    nvme.model = QStringLiteral("Samsung 990 PRO 1TB");
    nvme.serial = QStringLiteral("S73VNJ0W812401");
    nvme.bus = QStringLiteral("NVMe");
    nvme.scheme = QStringLiteral("GPT");
    nvme.sizeBytes = static_cast<quint64>(931.5 * GiB);
    nvme.sectorSize = 512;
    nvme.removable = false;
    nvme.summaryNote = m_withoutZfs ? QCoreApplication::translate("DemoBackend", "UFS Root (/)") : QCoreApplication::translate("DemoBackend", "System pool (zroot)");
    nvme.smart = {true, true, true, 36, 2, 1420, QStringLiteral("PASSED")};
    nvme.partitions = {
        {QStringLiteral("nvd0p1"), 1, QStringLiteral("efi"), QCoreApplication::translate("DemoBackend", "EFI System (/boot/efi)"), 260ULL * MiB, 0.0},
        {QStringLiteral("nvd0p2"), 2, QStringLiteral("freebsd-swap"), QCoreApplication::translate("DemoBackend", "Swap (active)"), 4ULL * GiB, 0.0},
        {QStringLiteral("nvd0p3"), 3, m_withoutZfs ? QStringLiteral("freebsd-ufs") : QStringLiteral("freebsd-zfs"),
         m_withoutZfs ? QCoreApplication::translate("DemoBackend", "FreeBSD UFS (/)") : QStringLiteral("ZFS Pool: zroot"),
         static_cast<quint64>(927.2 * GiB), 0.0},
    };

    DiskInfo usb;
    usb.name = QStringLiteral("da0");
    usb.model = QStringLiteral("SanDisk Extreme Pro");
    usb.serial = QStringLiteral("4C530001220918");
    usb.bus = QStringLiteral("USB");
    usb.scheme = QStringLiteral("GPT");
    usb.sizeBytes = static_cast<quint64>(119.2 * GiB);
    usb.sectorSize = 512;
    usb.removable = true;
    usb.summaryNote = QStringLiteral("exFAT (/media/usb)");
    usb.smart = {false, true, true, -1, -1, 0, {}};
    usb.partitions = {
        {QStringLiteral("da0p1"), 1, QStringLiteral("ms-basic-data"), QStringLiteral("exFAT (/media/usb)"),
         static_cast<quint64>(119.2 * GiB), 1.0},
    };

    snap.disks = {nvme, usb};

    if (m_withoutZfs) {
        snap.hasZfs = false;
        snap.hasBootEnvironments = false;
        snap.zfsSummary = QCoreApplication::translate("DemoBackend", "No ZFS pools detected");
        snap.beUnavailableReason = QCoreApplication::translate(
            "DemoBackend",
            "Boot environments require FreeBSD installed on a ZFS root pool with a zroot/ROOT dataset layout.");
        enrichStorageSnapshot(snap);
        return snap;
    }

    snap.hasZfs = true;
    snap.hasBootEnvironments = true;
    snap.zfsSummary = QStringLiteral("OpenZFS 2.3 · 2 pools");

    PoolInfo zroot;
    zroot.name = QStringLiteral("zroot");
    zroot.health = QStringLiteral("ONLINE");
    zroot.totalBytes = 920ULL * GiB;
    zroot.allocatedBytes = static_cast<quint64>(248.4 * GiB);
    zroot.freeBytes = zroot.totalBytes - zroot.allocatedBytes;
    zroot.scrubSummary = QStringLiteral("scrub repaired 0B in 00:14:22 with 0 errors on Sun Dec 22");
    zroot.vdevs = {
        {QStringLiteral("nvd0p3"), 0, QStringLiteral("ONLINE"), 0, 0, 0},
    };

    PoolInfo tank;
    tank.name = QStringLiteral("tank");
    tank.health = QStringLiteral("ONLINE");
    tank.totalBytes = static_cast<quint64>(1.82 * TiB);
    tank.allocatedBytes = static_cast<quint64>(1.42 * TiB);
    tank.freeBytes = tank.totalBytes - tank.allocatedBytes;
    tank.scrubSummary = QStringLiteral("scrub repaired 0B in 01:12:04 with 0 errors on Thu Dec 19");
    tank.vdevs = {
        {QStringLiteral("mirror-0"), 0, QStringLiteral("ONLINE"), 0, 0, 0},
        {QStringLiteral("ada0p1"), 1, QStringLiteral("ONLINE"), 0, 0, 0},
        {QStringLiteral("ada1p1"), 1, QStringLiteral("ONLINE"), 0, 0, 0},
    };
    snap.pools = {zroot, tank};

    DatasetInfo dsRoot{QStringLiteral("zroot/ROOT/default"), QStringLiteral("/"),
                       static_cast<quint64>(14.8 * GiB), 671ULL * GiB, static_cast<quint64>(12.4 * GiB),
                       static_cast<quint64>(2.4 * GiB), {
                           {QStringLiteral("zroot/ROOT/default@freesbee-2026-12-25"), QStringLiteral("zroot/ROOT/default"),
                            QStringLiteral("freesbee-2026-12-25"), static_cast<quint64>(1.5 * GiB),
                            static_cast<quint64>(12.4 * GiB), demoWhen("2026-12-25 18:40"),
                            QStringLiteral("/.zfs/snapshot/freesbee-2026-12-25")},
                           {QStringLiteral("zroot/ROOT/default@before-15.1-upgrade"), QStringLiteral("zroot/ROOT/default"),
                            QStringLiteral("before-15.1-upgrade"), 920ULL * MiB,
                            static_cast<quint64>(11.9 * GiB), demoWhen("2026-12-10 21:05"),
                            QStringLiteral("/.zfs/snapshot/before-15.1-upgrade")},
                       }};

    DatasetInfo dsHome{QStringLiteral("zroot/usr/home"), QStringLiteral("/usr/home"),
                       static_cast<quint64>(142.6 * GiB), 671ULL * GiB, static_cast<quint64>(138.4 * GiB),
                       static_cast<quint64>(4.2 * GiB), {
                           {QStringLiteral("zroot/usr/home@weekly-2026-12-26"), QStringLiteral("zroot/usr/home"),
                            QStringLiteral("weekly-2026-12-26"), static_cast<quint64>(1.4 * GiB),
                            static_cast<quint64>(138.4 * GiB), demoWhen("2026-12-26 03:00"),
                            QStringLiteral("/usr/home/.zfs/snapshot/weekly-2026-12-26")},
                           {QStringLiteral("zroot/usr/home@pre-upgrade-2026-12-20"), QStringLiteral("zroot/usr/home"),
                            QStringLiteral("pre-upgrade-2026-12-20"), 680ULL * MiB,
                            static_cast<quint64>(136.1 * GiB), demoWhen("2026-12-20 14:12"),
                            QStringLiteral("/usr/home/.zfs/snapshot/pre-upgrade-2026-12-20")},
                           {QStringLiteral("zroot/usr/home@weekly-2026-12-19"), QStringLiteral("zroot/usr/home"),
                            QStringLiteral("weekly-2026-12-19"), static_cast<quint64>(2.1 * GiB),
                            static_cast<quint64>(135.8 * GiB), demoWhen("2026-12-19 03:00"),
                            QStringLiteral("/usr/home/.zfs/snapshot/weekly-2026-12-19")},
                       }};

    DatasetInfo dsLog{QStringLiteral("zroot/var/log"), QStringLiteral("/var/log"),
                      static_cast<quint64>(3.4 * GiB), 671ULL * GiB, static_cast<quint64>(3.3 * GiB),
                      120ULL * MiB, {}};

    DatasetInfo dsMedia{QStringLiteral("tank/media"), QStringLiteral("/tank/media"),
                        static_cast<quint64>(1.42 * TiB), 402ULL * GiB, static_cast<quint64>(1.40 * TiB),
                        static_cast<quint64>(18.5 * GiB), {
                            {QStringLiteral("tank/media@monthly-2026-12"), QStringLiteral("tank/media"),
                             QStringLiteral("monthly-2026-12"), static_cast<quint64>(18.5 * GiB),
                             static_cast<quint64>(1.40 * TiB), demoWhen("2026-12-01 00:00"),
                             QStringLiteral("/tank/media/.zfs/snapshot/monthly-2026-12")},
                        }};

    DatasetInfo dsJails{QStringLiteral("zroot/jails"), QStringLiteral("/jails"),
                        static_cast<quint64>(22.1 * GiB), 671ULL * GiB, static_cast<quint64>(21.0 * GiB),
                        static_cast<quint64>(1.1 * GiB), {}};

    snap.datasets = {dsRoot, dsHome, dsLog, dsMedia, dsJails};

    snap.bootEnvironments = {
        {QStringLiteral("default"), true, true, false, false, QStringLiteral("/"),
         formatBytes(static_cast<quint64>(14.8 * GiB)), demoWhen("2026-11-02 09:15")},
        {QStringLiteral("freesbee-2026-12-25-1840"), false, false, false, true, QStringLiteral("-"),
         formatBytes(static_cast<quint64>(2.1 * GiB)), demoWhen("2026-12-25 18:40")},
        {QStringLiteral("freesbee-2026-12-18-0912"), false, false, false, true, QStringLiteral("-"),
         formatBytes(static_cast<quint64>(1.6 * GiB)), demoWhen("2026-12-18 09:12")},
        {QStringLiteral("pre-gpu-driver"), false, false, false, false, QStringLiteral("-"),
         formatBytes(840ULL * MiB), demoWhen("2026-12-10 21:05")},
    };

    enrichStorageSnapshot(snap);
    return snap;
}

} // namespace freesbee::disks
