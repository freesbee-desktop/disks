#include "backend/freebsd_backend.h"
#include "backend/demo_backend.h"
#include "storage_parsers.h"

#include <QCoreApplication>
#include <QFileInfo>
#include <QHash>
#include <QProcess>
#include <QRegularExpression>

#include <sys/types.h>
#include <sys/sysctl.h>

namespace freesbee::disks {

namespace {

constexpr qint64 kMaxCmdOutputBytes = 4LL * 1024LL * 1024LL;

bool runReadOnlyCommand(const QString &absPath,
                        const QStringList &args,
                        QString *stdoutOut,
                        int *exitCodeOut = nullptr,
                        bool withErrors = false)
{
    const QFileInfo fi(absPath);
    if (!fi.exists() || !fi.isExecutable())
        return false;

    QProcess proc;
    if (withErrors)
        proc.setProcessChannelMode(QProcess::MergedChannels); // to see "Permission denied"
    proc.start(absPath, args);
    if (!proc.waitForStarted(3000))
        return false;
    if (!proc.waitForFinished(8000)) {
        proc.kill();
        proc.waitForFinished(1000);
        return false;
    }

    if (exitCodeOut)
        *exitCodeOut = proc.exitCode();

    const QByteArray raw = proc.readAllStandardOutput().left(kMaxCmdOutputBytes);
    if (stdoutOut)
        *stdoutOut = QString::fromUtf8(raw);

    return proc.exitStatus() == QProcess::NormalExit && proc.exitCode() == 0;
}

QString readSysctlString(const char *name)
{
    size_t len = 0;
    if (::sysctlbyname(name, nullptr, &len, nullptr, 0) != 0 || len == 0 || len > 1024)
        return {};
    QByteArray buf(static_cast<int>(len), '\0');
    if (::sysctlbyname(name, buf.data(), &len, nullptr, 0) != 0)
        return {};
    return sanitizeText(QString::fromLocal8Bit(buf.constData()), 80);
}

bool isSafeDeviceLeafName(const QString &name)
{
    static const QRegularExpression re(QStringLiteral("^[a-zA-Z0-9]+$"));
    return re.match(name).hasMatch();
}

} // namespace

StorageSnapshot FreeBsdBackend::query()
{
    StorageSnapshot snap;
    const QString osType = readSysctlString("kern.ostype");
    const QString osRel = readSysctlString("kern.osrelease");
    snap.osRelease = (osType + QLatin1Char(' ') + osRel).trimmed();
    if (snap.osRelease.isEmpty())
        snap.osRelease = QStringLiteral("FreeBSD");

    // 1. Physical disks & partitions
    QString geomOut;
    if (runReadOnlyCommand(QStringLiteral("/sbin/geom"), {QStringLiteral("disk"), QStringLiteral("list")}, &geomOut))
        snap.disks = parseGeomDiskList(geomOut);

    QString gpartOut;
    if (runReadOnlyCommand(QStringLiteral("/sbin/gpart"), {QStringLiteral("show")}, &gpartOut)) {
        const auto partMap = parseGpartShow(gpartOut);
        for (DiskInfo &disk : snap.disks) {
            auto it = partMap.constFind(disk.name);
            if (it != partMap.constEnd()) {
                disk.scheme = it->first;
                disk.partitions = it->second;
            }
        }
    }

    // Optional SMART health via smartmontools
    const QString smartctlPath = QStringLiteral("/usr/local/sbin/smartctl");
    snap.smartctlInstalled = QFileInfo(smartctlPath).isExecutable();
    // smartctl needs root to reach the drive: once one says so, the others
    // would too, so they are not asked (each try can take seconds).
    bool smartNeedsRoot = false;
    for (DiskInfo &disk : snap.disks) {
        disk.smart.toolInstalled = snap.smartctlInstalled;
        if (smartNeedsRoot) {
            disk.smart.needsRoot = true;
            continue;
        }
        if (snap.smartctlInstalled && !disk.removable && isSafeDeviceLeafName(disk.name)) {
            QString smartOut;
            int ec = 0;
            runReadOnlyCommand(smartctlPath, {QStringLiteral("-H"), QStringLiteral("-A"),
                                              QStringLiteral("/dev/") + disk.name},
                               &smartOut, &ec, true);
            disk.smart = parseSmartctlOutput(smartOut, true);
            smartNeedsRoot = disk.smart.needsRoot;
        }
    }

    // 2. ZFS Pools
    QString zpoolListOut;
    if (runReadOnlyCommand(QStringLiteral("/sbin/zpool"),
                           {QStringLiteral("list"), QStringLiteral("-Hp"), QStringLiteral("-o"),
                            QStringLiteral("name,size,alloc,free,health")},
                           &zpoolListOut)) {
        snap.pools = parseZpoolList(zpoolListOut);
    }

    if (!snap.pools.isEmpty()) {
        snap.hasZfs = true;
        QString zpoolStatusOut;
        if (runReadOnlyCommand(QStringLiteral("/sbin/zpool"), {QStringLiteral("status")}, &zpoolStatusOut))
            applyZpoolStatus(zpoolStatusOut, snap.pools);

        snap.zfsSummary = snap.pools.size() == 1
            ? QCoreApplication::translate("FreeBsdBackend", "OpenZFS · 1 pool")
            : QCoreApplication::translate("FreeBsdBackend", "OpenZFS · %1 pools").arg(snap.pools.size());

        // 3. ZFS Datasets & Snapshots
        QString zfsOut;
        if (runReadOnlyCommand(QStringLiteral("/sbin/zfs"),
                               {QStringLiteral("list"), QStringLiteral("-Hp"), QStringLiteral("-o"),
                                QStringLiteral("name,used,avail,refer,usedsnap,mountpoint,creation")},
                               &zfsOut)) {
            snap.datasets = parseZfsDatasets(zfsOut);
        }

        QString snapOut;
        if (runReadOnlyCommand(QStringLiteral("/sbin/zfs"),
                               {QStringLiteral("list"), QStringLiteral("-Hp"), QStringLiteral("-t"),
                                QStringLiteral("snapshot"), QStringLiteral("-o"),
                                QStringLiteral("name,used,refer,creation")},
                               &snapOut)) {
            const auto allSnaps = parseZfsSnapshots(snapOut);
            QHash<QString, int> dsIdx;
            for (int i = 0; i < snap.datasets.size(); ++i)
                dsIdx.insert(snap.datasets[i].name, i);

            for (SnapshotInfo s : allSnaps) {
                auto it = dsIdx.constFind(s.dataset);
                if (it != dsIdx.constEnd()) {
                    QString browsePath;
                    if (isSafeSnapshotBrowsePath(snap.datasets[*it].mountPoint, s.shortName, &browsePath))
                        s.browsePath = browsePath;
                    snap.datasets[*it].snapshots.append(s);
                }
            }
        }
    } else {
        snap.hasZfs = false;
        snap.zfsSummary = QCoreApplication::translate("FreeBsdBackend", "No ZFS pools detected");
    }

    // 4. Boot Environments (bectl). The list is what counts: `bectl check`
    // alone can fail for a user on a system that has them.
    QString beListOut;
    if (runReadOnlyCommand(QStringLiteral("/sbin/bectl"), {QStringLiteral("list"), QStringLiteral("-H")}, &beListOut))
        snap.bootEnvironments = parseBectlList(beListOut);
    snap.hasBootEnvironments = !snap.bootEnvironments.isEmpty();
    if (!snap.hasBootEnvironments) {
        snap.beUnavailableReason = hasBootEnvironmentLayout(snap)
            ? QCoreApplication::translate(
                  "FreeBsdBackend",
                  "This computer has boot environments, but Disks could not read them (bectl list failed).")
            : QCoreApplication::translate(
                  "FreeBsdBackend",
                  "Boot environments require FreeBSD installed on a ZFS root pool with a zroot/ROOT dataset layout.");
    }

    enrichStorageSnapshot(snap);
    return snap;
}

std::unique_ptr<StorageBackend> createStorageBackend(bool demoMode, bool demoNoZfs)
{
    if (demoMode || demoNoZfs)
        return std::make_unique<DemoBackend>(demoNoZfs);
    return std::make_unique<FreeBsdBackend>();
}

} // namespace freesbee::disks
