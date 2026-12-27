#include "backend/linux_backend.h"
#include "backend/demo_backend.h"
#include "storage_parsers.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QHash>

namespace freesbee::disks {

namespace {

QString readSmallFile(const QString &path)
{
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly))
        return {};
    return sanitizeText(QString::fromUtf8(f.read(4096)), 120);
}

QHash<QString, QPair<QString, QString>> readMountMap()
{
    QHash<QString, QPair<QString, QString>> map;
    QFile f(QStringLiteral("/proc/mounts"));
    if (!f.open(QIODevice::ReadOnly))
        return map;
    const QByteArray raw = f.read(256 * 1024);
    for (const QByteArray &line : raw.split('\n')) {
        const QList<QByteArray> parts = line.split(' ');
        if (parts.size() < 3)
            continue;
        if (!parts[0].startsWith("/dev/"))
            continue;
        const QString dev = sanitizeText(QString::fromLocal8Bit(parts[0].mid(5)), 64);
        const QString mp = sanitizeText(QString::fromLocal8Bit(parts[1]), 128);
        const QString fs = sanitizeText(QString::fromLocal8Bit(parts[2]), 32);
        if (!dev.isEmpty())
            map.insert(dev, qMakePair(fs, mp));
    }
    return map;
}

} // namespace

StorageSnapshot LinuxBackend::query()
{
    StorageSnapshot snap;
    snap.osRelease = QStringLiteral("Linux");

    const QString osRel = readSmallFile(QStringLiteral("/etc/os-release"));
    if (!osRel.isEmpty()) {
        QFile f(QStringLiteral("/etc/os-release"));
        if (f.open(QIODevice::ReadOnly)) {
            for (const QByteArray &line : f.read(16384).split('\n')) {
                if (line.startsWith("PRETTY_NAME=")) {
                    QString val = QString::fromUtf8(line.mid(12)).trimmed();
                    if (val.startsWith(QLatin1Char('"')) && val.endsWith(QLatin1Char('"')) && val.size() >= 2)
                        val = val.mid(1, val.size() - 2);
                    snap.osRelease = sanitizeText(val, 48);
                    break;
                }
            }
        }
    }

    const auto mounts = readMountMap();
    const QDir blockDir(QStringLiteral("/sys/block"));
    const QStringList entries = blockDir.entryList(QDir::Dirs | QDir::NoDotAndDotDot, QDir::Name);

    for (const QString &name : entries) {
        if (name.startsWith(QStringLiteral("loop")) ||
            name.startsWith(QStringLiteral("ram")) ||
            name.startsWith(QStringLiteral("zram")) ||
            name.startsWith(QStringLiteral("dm-"))) {
            continue;
        }

        const QString base = blockDir.filePath(name);
        const quint64 sectors = readSmallFile(base + QStringLiteral("/size")).toULongLong();
        if (sectors == 0)
            continue;

        DiskInfo d;
        d.name = sanitizeText(name, 32);
        d.sizeBytes = sectors * 512ULL;
        d.sectorSize = qMax<quint64>(512, readSmallFile(base + QStringLiteral("/queue/logical_block_size")).toULongLong());
        d.model = readSmallFile(base + QStringLiteral("/device/model"));
        if (d.model.isEmpty())
            d.model = d.name;
        d.serial = readSmallFile(base + QStringLiteral("/device/serial"));
        d.removable = (readSmallFile(base + QStringLiteral("/removable")) == QStringLiteral("1"));
        d.bus = d.removable ? QStringLiteral("USB") : classifyDiskBus(d.name, d.model);
        d.scheme = QStringLiteral("GPT");

        const QDir devDir(base);
        const QStringList subEntries = devDir.entryList(QDir::Dirs | QDir::NoDotAndDotDot, QDir::Name);
        int partIdx = 0;
        for (const QString &sub : subEntries) {
            if (!sub.startsWith(name))
                continue;
            const quint64 pSec = readSmallFile(devDir.filePath(sub + QStringLiteral("/size"))).toULongLong();
            if (pSec == 0)
                continue;
            PartitionInfo p;
            p.device = sanitizeText(sub, 48);
            p.index = ++partIdx;
            p.sizeBytes = pSec * 512ULL;
            auto mit = mounts.constFind(p.device);
            if (mit != mounts.constEnd()) {
                p.type = mit->first;
                p.role = QStringLiteral("%1 (%2)").arg(mit->first, mit->second);
            } else {
                p.type = QStringLiteral("partition");
                p.role = QCoreApplication::translate("LinuxBackend", "Unmounted partition");
            }
            d.partitions.append(p);
        }

        snap.disks.append(d);
    }

    snap.hasZfs = false;
    snap.hasBootEnvironments = false;
    snap.zfsSummary = QCoreApplication::translate("LinuxBackend", "Linux development mode");
    snap.beUnavailableReason = QCoreApplication::translate(
        "LinuxBackend",
        "ZFS Boot Environments (bectl) are available on FreeBSD. Run freesbee-disks --demo to preview the full FreeBSD ZFS interface.");

    enrichStorageSnapshot(snap);
    return snap;
}

std::unique_ptr<StorageBackend> createStorageBackend(bool demoMode, bool demoNoZfs)
{
    if (demoMode || demoNoZfs)
        return std::make_unique<DemoBackend>(demoNoZfs);
    return std::make_unique<LinuxBackend>();
}

} // namespace freesbee::disks
