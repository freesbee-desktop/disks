#include "storage_parsers.h"

#include <QCoreApplication>
#include <QDateTime>
#include <QDir>
#include <QLocale>
#include <QRegularExpression>
#include <QUrl>

namespace freesbee::disks {

QString formatBytes(quint64 bytes)
{
    constexpr double KiB = 1024.0;
    constexpr double MiB = KiB * 1024.0;
    constexpr double GiB = MiB * 1024.0;
    constexpr double TiB = GiB * 1024.0;

    const double v = static_cast<double>(bytes);
    if (v >= TiB)
        return QLocale().toString(v / TiB, 'f', 2) + QStringLiteral(" TiB");
    if (v >= GiB)
        return QLocale().toString(v / GiB, 'f', v >= 100.0 * GiB ? 0 : 1) + QStringLiteral(" GiB");
    if (v >= MiB)
        return QLocale().toString(v / MiB, 'f', v >= 10.0 * MiB ? 0 : 1) + QStringLiteral(" MiB");
    if (v >= KiB)
        return QLocale().toString(v / KiB, 'f', 0) + QStringLiteral(" KiB");
    return QLocale().toString(bytes) + QStringLiteral(" B");
}

QString formatTimestamp(qint64 secsSinceEpoch)
{
    if (secsSinceEpoch <= 0)
        return {};
    return QLocale().toString(QDateTime::fromSecsSinceEpoch(secsSinceEpoch), QLocale::ShortFormat);
}

QString smartBadgeText(const SmartSummary &smart)
{
    if (!smart.available)
        return {};
    // A failing drive never reads "OK", whatever else it reports.
    if (smart.temperatureC >= 0) {
        return smart.healthy
            ? QCoreApplication::translate("StorageParsers", "SMART OK · %1°C").arg(smart.temperatureC)
            : QCoreApplication::translate("StorageParsers", "SMART Warning · %1°C").arg(smart.temperatureC);
    }
    return smart.healthy ? QCoreApplication::translate("StorageParsers", "SMART OK")
                         : QCoreApplication::translate("StorageParsers", "SMART Warning");
}

QString smartDetailText(const SmartSummary &smart)
{
    if (smart.available) {
        QStringList bits;
        bits << QCoreApplication::translate("StorageParsers", "SMART Health: %1")
                    .arg(smart.statusText.isEmpty() ? QStringLiteral("PASSED") : smart.statusText);
        if (smart.temperatureC >= 0)
            bits << QCoreApplication::translate("StorageParsers", "Temperature %1 °C").arg(smart.temperatureC);
        if (smart.wearPercent >= 0)
            bits << QCoreApplication::translate("StorageParsers", "Wear %1%").arg(smart.wearPercent);
        if (smart.powerOnHours > 0)
            bits << QCoreApplication::translate("StorageParsers", "Power-on %1 h").arg(QLocale().toString(smart.powerOnHours));
        return bits.join(QStringLiteral("  ·  "));
    }
    if (!smart.toolInstalled)
        return QCoreApplication::translate("StorageParsers", "SMART health unavailable — install smartmontools (pkg install smartmontools).");
    if (smart.needsRoot)
        return QCoreApplication::translate("StorageParsers", "Reading SMART health needs administrator rights; a later version of Disks will read it for you.");
    return QCoreApplication::translate("StorageParsers", "SMART health is not reported for this drive.");
}

bool hasBootEnvironmentLayout(const StorageSnapshot &snap)
{
    for (const DatasetInfo &ds : snap.datasets) {
        if (ds.mountPoint == QStringLiteral("/") && ds.name.contains(QStringLiteral("/ROOT/")))
            return true;
    }
    return false;
}

QString sanitizeText(const QString &raw, int maxLength)
{
    QString out;
    out.reserve(qMin(raw.size(), maxLength));
    for (const QChar ch : raw) {
        if (out.size() >= maxLength)
            break;
        const ushort code = ch.unicode();
        if (code < 0x20 || code == 0x7F) {
            if (code == '\t' || code == '\n' || code == '\r')
                out.append(QLatin1Char(' '));
            continue;
        }
        if ((code >= 0x202A && code <= 0x202E) || (code >= 0x2066 && code <= 0x2069))
            continue;
        out.append(ch);
    }
    return out.trimmed();
}

bool isSafeExternalUrl(const QString &url)
{
    if (url.isEmpty() || url.size() > 2048)
        return false;
    for (const QChar ch : url) {
        if (ch.unicode() <= 0x20 || ch.unicode() == 0x7F)
            return false;
    }
    const QUrl parsed(url, QUrl::StrictMode);
    if (!parsed.isValid() || parsed.scheme() != QStringLiteral("https"))
        return false;
    if (parsed.host().isEmpty() || !parsed.userInfo().isEmpty())
        return false;
    return true;
}

bool isSafeSnapshotBrowsePath(const QString &mountPoint, const QString &snapShortName, QString *resolvedPath)
{
    if (mountPoint.isEmpty() || mountPoint.size() > 512 || !mountPoint.startsWith(QLatin1Char('/')))
        return false;
    if (mountPoint == QStringLiteral("none") || mountPoint == QStringLiteral("legacy"))
        return false;
    for (const QChar ch : mountPoint) {
        if (ch.unicode() < 0x20 || ch.unicode() == 0x7F)
            return false;
    }
    const QStringList mountSegs = mountPoint.split(QLatin1Char('/'), Qt::SkipEmptyParts);
    for (const QString &seg : mountSegs) {
        if (seg == QStringLiteral(".") || seg == QStringLiteral(".."))
            return false;
    }
    if (snapShortName.isEmpty() || snapShortName.size() > 160)
        return false;
    if (snapShortName.contains(QLatin1Char('/')) ||
        snapShortName.contains(QLatin1Char('\\')) ||
        snapShortName.contains(QStringLiteral("..")) ||
        snapShortName == QStringLiteral(".")) {
        return false;
    }
    for (const QChar ch : snapShortName) {
        if (ch.unicode() < 0x20 || ch.unicode() == 0x7F)
            return false;
    }

    const QString cleanMount = QDir::cleanPath(mountPoint);
    if (!cleanMount.startsWith(QLatin1Char('/')))
        return false;
    const QString full = (cleanMount == QStringLiteral("/") ? QString() : cleanMount)
        + QStringLiteral("/.zfs/snapshot/") + snapShortName;
    if (resolvedPath)
        *resolvedPath = full;
    return true;
}

QString classifyDiskBus(const QString &deviceName, const QString &descr)
{
    const QString n = deviceName.toLower();
    const QString d = descr.toLower();
    if (n.startsWith(QStringLiteral("nvd")) || n.startsWith(QStringLiteral("nda")) || n.startsWith(QStringLiteral("nvme")))
        return QStringLiteral("NVMe");
    if (n.startsWith(QStringLiteral("vtbd")) || n.startsWith(QStringLiteral("vd")))
        return QStringLiteral("VirtIO");
    if (n.startsWith(QStringLiteral("da")) || d.contains(QStringLiteral("usb")) || d.contains(QStringLiteral("flash")))
        return QStringLiteral("USB");
    if (n.startsWith(QStringLiteral("ada")) || n.startsWith(QStringLiteral("sd")))
        return QStringLiteral("SATA");
    return QStringLiteral("Disk");
}

QVector<DiskInfo> parseGeomDiskList(const QString &output)
{
    QVector<DiskInfo> disks;
    DiskInfo current;
    bool active = false;

    auto flush = [&]() {
        if (active && !current.name.isEmpty()) {
            if (current.bus.isEmpty())
                current.bus = classifyDiskBus(current.name, current.model);
            current.removable = (current.bus == QStringLiteral("USB"));
            if (current.model.isEmpty())
                current.model = current.name;
            disks.append(current);
        }
        current = DiskInfo{};
        active = false;
    };

    for (const QString &rawLine : output.split(QLatin1Char('\n'))) {
        const QString line = rawLine.trimmed();
        if (line.startsWith(QStringLiteral("Geom name:"))) {
            flush();
            current.name = sanitizeText(line.mid(10), 32);
            active = !current.name.isEmpty();
            continue;
        }
        if (!active)
            continue;

        if (line.startsWith(QStringLiteral("Mediasize:"))) {
            const QStringList parts = line.mid(10).trimmed().split(QLatin1Char(' '), Qt::SkipEmptyParts);
            if (!parts.isEmpty())
                current.sizeBytes = parts[0].toULongLong();
        } else if (line.startsWith(QStringLiteral("Sectorsize:"))) {
            current.sectorSize = qMax<quint64>(512, line.mid(11).trimmed().toULongLong());
        } else if (line.startsWith(QStringLiteral("descr:"))) {
            current.model = sanitizeText(line.mid(6), 80);
        } else if (line.startsWith(QStringLiteral("ident:"))) {
            current.serial = sanitizeText(line.mid(6), 64);
        }
    }
    flush();
    return disks;
}

namespace {

quint64 parseHumanSizeToken(const QString &token)
{
    static const QRegularExpression re(QStringLiteral("^([0-9]+(?:\\.[0-9]+)?)([KMGTP]?)$"),
                                       QRegularExpression::CaseInsensitiveOption);
    const QRegularExpressionMatch m = re.match(token.trimmed());
    if (!m.hasMatch())
        return 0;
    const double val = m.captured(1).toDouble();
    const QString unit = m.captured(2).toUpper();
    double mult = 1.0;
    if (unit == QStringLiteral("K")) mult = 1024.0;
    else if (unit == QStringLiteral("M")) mult = 1024.0 * 1024.0;
    else if (unit == QStringLiteral("G")) mult = 1024.0 * 1024.0 * 1024.0;
    else if (unit == QStringLiteral("T")) mult = 1024.0 * 1024.0 * 1024.0 * 1024.0;
    else if (unit == QStringLiteral("P")) mult = 1024.0 * 1024.0 * 1024.0 * 1024.0 * 1024.0;
    return static_cast<quint64>(val * mult);
}

QString defaultPartitionRole(const QString &type)
{
    const QString t = type.toLower();
    if (t == QStringLiteral("efi"))
        return QCoreApplication::translate("StorageParsers", "EFI System");
    if (t.contains(QStringLiteral("swap")))
        return QCoreApplication::translate("StorageParsers", "Swap");
    if (t.contains(QStringLiteral("zfs")))
        return QCoreApplication::translate("StorageParsers", "FreeBSD ZFS");
    if (t.contains(QStringLiteral("ufs")))
        return QCoreApplication::translate("StorageParsers", "FreeBSD UFS");
    if (t.contains(QStringLiteral("boot")))
        return QCoreApplication::translate("StorageParsers", "FreeBSD Boot");
    if (t.contains(QStringLiteral("ms-basic")) || t.contains(QStringLiteral("fat")))
        return QCoreApplication::translate("StorageParsers", "FAT / exFAT");
    return type;
}

} // namespace

QHash<QString, QPair<QString, QVector<PartitionInfo>>> parseGpartShow(const QString &output)
{
    QHash<QString, QPair<QString, QVector<PartitionInfo>>> result;
    static const QRegularExpression headerRe(
        QStringLiteral("^=>\\s+\\d+\\s+\\d+\\s+(\\S+)\\s+(\\S+)\\s+\\(([^)]+)\\)"));
    static const QRegularExpression partRe(
        QStringLiteral("^\\s*\\d+\\s+\\d+\\s+(\\d+)\\s+(\\S+)\\s+\\(([^)]+)\\)"));

    QString currentDisk;
    QString currentScheme;
    QVector<PartitionInfo> currentParts;

    auto flush = [&]() {
        if (!currentDisk.isEmpty())
            result.insert(currentDisk, qMakePair(currentScheme, currentParts));
        currentDisk.clear();
        currentScheme.clear();
        currentParts.clear();
    };

    for (const QString &rawLine : output.split(QLatin1Char('\n'))) {
        const QRegularExpressionMatch hm = headerRe.match(rawLine.trimmed());
        if (hm.hasMatch()) {
            flush();
            currentDisk = sanitizeText(hm.captured(1), 32);
            currentScheme = sanitizeText(hm.captured(2), 16);
            continue;
        }
        if (currentDisk.isEmpty())
            continue;
        if (rawLine.contains(QStringLiteral("- free -")))
            continue;

        const QRegularExpressionMatch pm = partRe.match(rawLine);
        if (pm.hasMatch()) {
            PartitionInfo p;
            p.index = pm.captured(1).toInt();
            p.type = sanitizeText(pm.captured(2), 48);
            p.sizeBytes = parseHumanSizeToken(pm.captured(3));
            const QString sep = (currentScheme == QStringLiteral("MBR")) ? QStringLiteral("s") : QStringLiteral("p");
            p.device = currentDisk + sep + QString::number(p.index);
            p.role = defaultPartitionRole(p.type);
            currentParts.append(p);
        }
    }
    flush();
    return result;
}

QVector<PoolInfo> parseZpoolList(const QString &output)
{
    // Expected: zpool list -Hp -o name,size,alloc,free,health
    QVector<PoolInfo> pools;
    for (const QString &rawLine : output.split(QLatin1Char('\n'))) {
        const QString line = rawLine.trimmed();
        if (line.isEmpty())
            continue;
        const QStringList cols = line.split(QLatin1Char('\t'));
        if (cols.size() < 5)
            continue;

        PoolInfo p;
        p.name = sanitizeText(cols[0], 64);
        p.totalBytes = cols[1].toULongLong();
        p.allocatedBytes = cols[2].toULongLong();
        p.freeBytes = cols[3].toULongLong();
        p.health = sanitizeText(cols[4], 24);
        if (!p.name.isEmpty())
            pools.append(p);
    }
    return pools;
}

void applyZpoolStatus(const QString &output, QVector<PoolInfo> &pools)
{
    PoolInfo *current = nullptr;
    bool inConfig = false;
    bool sawPoolRow = false;

    for (const QString &rawLine : output.split(QLatin1Char('\n'))) {
        const QString trimmed = rawLine.trimmed();
        if (trimmed.startsWith(QStringLiteral("pool:"))) {
            const QString poolName = sanitizeText(trimmed.mid(5), 64);
            current = nullptr;
            for (PoolInfo &p : pools) {
                if (p.name == poolName) {
                    current = &p;
                    break;
                }
            }
            if (!current && !poolName.isEmpty()) {
                pools.append(PoolInfo{poolName, QStringLiteral("ONLINE"), 0, 0, 0, {}, {}});
                current = &pools.last();
            }
            inConfig = false;
            sawPoolRow = false;
            continue;
        }
        if (!current)
            continue;

        if (trimmed.startsWith(QStringLiteral("state:"))) {
            current->health = sanitizeText(trimmed.mid(6), 24);
        } else if (trimmed.startsWith(QStringLiteral("scan:"))) {
            current->scrubSummary = sanitizeText(trimmed.mid(5), 140);
        } else if (trimmed.startsWith(QStringLiteral("config:"))) {
            inConfig = true;
            sawPoolRow = false;
        } else if (trimmed.startsWith(QStringLiteral("errors:"))) {
            inConfig = false;
        } else if (inConfig && !trimmed.isEmpty()) {
            if (trimmed.startsWith(QStringLiteral("NAME")))
                continue;
            // Count leading spaces for topology indentation.
            int spaces = 0;
            while (spaces < rawLine.size() && (rawLine[spaces] == QLatin1Char(' ') || rawLine[spaces] == QLatin1Char('\t')))
                ++spaces;

            const QStringList cols = trimmed.split(QRegularExpression(QStringLiteral("\\s+")), Qt::SkipEmptyParts);
            if (cols.size() < 2)
                continue;

            const QString name = sanitizeText(cols[0], 64);
            if (!sawPoolRow && name == current->name) {
                sawPoolRow = true;
                continue;
            }

            PoolVdev v;
            v.name = name;
            v.indentLevel = spaces >= 6 ? 1 : 0;
            v.state = sanitizeText(cols[1], 24);
            if (cols.size() >= 5) {
                v.readErrors = cols[2].toULongLong();
                v.writeErrors = cols[3].toULongLong();
                v.cksumErrors = cols[4].toULongLong();
            }
            current->vdevs.append(v);
        }
    }
}

QVector<DatasetInfo> parseZfsDatasets(const QString &output)
{
    // Expected: zfs list -Hp -o name,used,avail,refer,usedsnap,mountpoint[,creation]
    QVector<DatasetInfo> out;
    for (const QString &rawLine : output.split(QLatin1Char('\n'))) {
        const QString line = rawLine.trimmed();
        if (line.isEmpty())
            continue;
        const QStringList cols = line.split(QLatin1Char('\t'));
        if (cols.size() < 6)
            continue;

        DatasetInfo ds;
        ds.name = sanitizeText(cols[0], 128);
        ds.usedBytes = cols[1].toULongLong();
        ds.availableBytes = cols[2].toULongLong();
        ds.referencedBytes = cols[3].toULongLong();
        ds.snapshotsBytes = cols[4].toULongLong();
        ds.mountPoint = sanitizeText(cols[5], 160);
        if (cols.size() > 6)
            ds.createdSecs = cols[6].toLongLong();
        if (!ds.name.isEmpty())
            out.append(ds);
    }
    return out;
}

QVector<SnapshotInfo> parseZfsSnapshots(const QString &output)
{
    // Expected: zfs list -Hp -t snapshot -o name,used,refer,creation
    QVector<SnapshotInfo> out;
    for (const QString &rawLine : output.split(QLatin1Char('\n'))) {
        const QString line = rawLine.trimmed();
        if (line.isEmpty())
            continue;
        const QStringList cols = line.split(QLatin1Char('\t'));
        if (cols.size() < 4)
            continue;

        const QString fullName = sanitizeText(cols[0], 200);
        const qsizetype at = fullName.indexOf(QLatin1Char('@'));
        if (at <= 0 || at + 1 >= fullName.size())
            continue;

        SnapshotInfo snap;
        snap.fullName = fullName;
        snap.dataset = fullName.left(at);
        snap.shortName = fullName.mid(at + 1);
        snap.usedBytes = cols[1].toULongLong();
        snap.referencedBytes = cols[2].toULongLong();

        bool okEpoch = false;
        const qint64 epoch = cols[3].toLongLong(&okEpoch);
        if (okEpoch && epoch > 0)
            snap.createdText = formatTimestamp(epoch);
        else
            snap.createdText = sanitizeText(cols[3], 48);

        out.append(snap);
    }
    return out;
}

QVector<BootEnvironmentInfo> parseBectlList(const QString &output)
{
    // Expected: bectl list -H
    // Columns (tab-separated): Name \t Active \t Mountpoint \t Space \t Created
    QVector<BootEnvironmentInfo> out;
    for (const QString &rawLine : output.split(QLatin1Char('\n'))) {
        const QString line = rawLine.trimmed();
        if (line.isEmpty())
            continue;
        const QStringList cols = line.split(QLatin1Char('\t'));
        if (cols.size() < 5)
            continue;

        BootEnvironmentInfo be;
        be.name = sanitizeText(cols[0], 96);
        const QString flags = cols[1].trimmed().toUpper();
        be.activeNow = flags.contains(QLatin1Char('N'));
        be.activeNext = flags.contains(QLatin1Char('R'));
        be.activeOnce = flags.contains(QLatin1Char('T'));
        // Exactly the names Updates gives them (freesbee-helperd's
        // Updates::newName), not any name that starts with "freesbee-".
        static const QRegularExpression automaticName(QStringLiteral("^freesbee-\\d{4}-\\d{2}-\\d{2}-\\d{4}$"));
        be.automatic = automaticName.match(be.name).hasMatch();
        be.mountPoint = sanitizeText(cols[2], 128);
        be.spaceText = sanitizeText(cols[3], 32);
        be.createdText = sanitizeText(cols[4], 48);
        if (!be.name.isEmpty())
            out.append(be);
    }
    return out;
}

SmartSummary parseSmartctlOutput(const QString &output, bool toolInstalled)
{
    SmartSummary s;
    s.toolInstalled = toolInstalled;
    if (!toolInstalled || output.trimmed().isEmpty())
        return s;
    // "Smartctl open device: /dev/ada0 failed: Permission denied"
    if (output.contains(QStringLiteral("Permission denied"), Qt::CaseInsensitive) ||
        output.contains(QStringLiteral("Operation not permitted"), Qt::CaseInsensitive)) {
        s.needsRoot = true;
        return s;
    }

    for (const QString &rawLine : output.split(QLatin1Char('\n'))) {
        const QString line = rawLine.trimmed();
        if (line.contains(QStringLiteral("SMART overall-health"), Qt::CaseInsensitive) ||
            line.contains(QStringLiteral("SMART Health Status"), Qt::CaseInsensitive)) {
            s.available = true;
            s.healthy = line.contains(QStringLiteral("PASSED"), Qt::CaseInsensitive) ||
                        line.contains(QStringLiteral("OK"), Qt::CaseInsensitive);
            s.statusText = s.healthy ? QStringLiteral("PASSED") : QStringLiteral("FAILED");
        } else if (line.startsWith(QStringLiteral("Temperature:"))) {
            static const QRegularExpression tempRe(QStringLiteral("(\\d+)\\s*Celsius"));
            const auto m = tempRe.match(line);
            if (m.hasMatch())
                s.temperatureC = m.captured(1).toInt();
        } else if (line.startsWith(QStringLiteral("Percentage Used:"))) {
            static const QRegularExpression pctRe(QStringLiteral("(\\d+)%"));
            const auto m = pctRe.match(line);
            if (m.hasMatch())
                s.wearPercent = m.captured(1).toInt();
        } else if (line.startsWith(QStringLiteral("Power On Hours:"))) {
            QString digits = line.mid(15);
            digits.remove(QLatin1Char(','));
            s.powerOnHours = digits.trimmed().toULongLong();
        }
    }
    return s;
}

void enrichStorageSnapshot(StorageSnapshot &snap)
{
    // Map device name -> pool name so physical disk partitions show their ZFS pool.
    QHash<QString, QString> vdevToPool;
    for (const PoolInfo &pool : snap.pools) {
        for (const PoolVdev &v : pool.vdevs) {
            QString base = v.name;
            if (base.endsWith(QStringLiteral(".eli")))
                base.chop(4);
            vdevToPool.insert(base, pool.name);
        }
    }

    for (DiskInfo &disk : snap.disks) {
        quint64 sumParts = 0;
        for (const PartitionInfo &p : disk.partitions)
            sumParts += p.sizeBytes;
        const quint64 denom = qMax(disk.sizeBytes, sumParts);

        QStringList diskPools;
        for (PartitionInfo &p : disk.partitions) {
            if (denom > 0)
                p.fraction = qBound(0.0, static_cast<double>(p.sizeBytes) / static_cast<double>(denom), 1.0);
            if (vdevToPool.contains(p.device)) {
                const QString poolName = vdevToPool.value(p.device);
                p.role = QCoreApplication::translate("StorageParsers", "ZFS Pool: %1").arg(poolName);
                if (!diskPools.contains(poolName))
                    diskPools.append(poolName);
            }
        }
        if (disk.summaryNote.isEmpty() && !diskPools.isEmpty())
            disk.summaryNote = QCoreApplication::translate("StorageParsers", "Pool: %1").arg(diskPools.join(QStringLiteral(", ")));
    }

    // bectl prints space and dates for people ("14.8G", "2026-11-02 09:15")
    // in its own format; the boot environment's dataset (<pool>/ROOT/<name>)
    // has the exact numbers, shown like everything else in the app.
    for (BootEnvironmentInfo &be : snap.bootEnvironments) {
        const QString suffix = QStringLiteral("/ROOT/") + be.name;
        for (const DatasetInfo &ds : snap.datasets) {
            if (!ds.name.endsWith(suffix))
                continue;
            be.spaceText = formatBytes(ds.usedBytes);
            if (ds.createdSecs > 0)
                be.createdText = formatTimestamp(ds.createdSecs);
            break;
        }
    }
}

} // namespace freesbee::disks
