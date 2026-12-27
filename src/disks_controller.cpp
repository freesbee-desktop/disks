#include "disks_controller.h"
#include "storage_parsers.h"

#include <QDesktopServices>
#include <QDir>
#include <QFileInfo>
#include <QProcess>
#include <QStandardPaths>
#include <QThread>
#include <QUrl>

using namespace freesbee::disks;

DisksController::DisksController(std::unique_ptr<StorageBackend> backend,
                                 bool startDark,
                                 const QString &initialPage,
                                 QObject *parent)
    : QObject(parent)
    , m_backend(std::move(backend))
    , m_startDark(startDark)
    , m_initialPage(initialPage)
{
    refresh();
}

// A reading under way finishes first (each command has its own timeout).
DisksController::~DisksController()
{
    if (m_worker)
        m_worker->wait();
}

QString DisksController::appVersion() const
{
    return QStringLiteral(DISKS_VERSION);
}

bool DisksController::allPoolsOnline() const
{
    if (m_snapshot.pools.isEmpty())
        return false;
    for (const PoolInfo &p : m_snapshot.pools) {
        if (p.health != QStringLiteral("ONLINE"))
            return false;
    }
    return true;
}

void DisksController::setSelectedDiskIndex(int idx)
{
    const int clamped = m_disksModel.isEmpty() ? -1 : qBound(0, idx, static_cast<int>(m_disksModel.size()) - 1);
    if (m_selectedDiskIndex == clamped)
        return;
    m_selectedDiskIndex = clamped;
    emit selectedDiskChanged();
}

QVariantMap DisksController::selectedDisk() const
{
    if (m_selectedDiskIndex >= 0 && m_selectedDiskIndex < m_disksModel.size())
        return m_disksModel[m_selectedDiskIndex].toMap();
    return {};
}

void DisksController::setSelectedDatasetIndex(int idx)
{
    const int clamped = m_datasetsModel.isEmpty() ? -1 : qBound(0, idx, static_cast<int>(m_datasetsModel.size()) - 1);
    if (m_selectedDatasetIndex == clamped)
        return;
    m_selectedDatasetIndex = clamped;
    emit selectedDatasetChanged();
}

QVariantMap DisksController::selectedDataset() const
{
    if (m_selectedDatasetIndex >= 0 && m_selectedDatasetIndex < m_datasetsModel.size())
        return m_datasetsModel[m_selectedDatasetIndex].toMap();
    return {};
}

void DisksController::setSelectedBeIndex(int idx)
{
    const int clamped = m_beModel.isEmpty() ? -1 : qBound(0, idx, static_cast<int>(m_beModel.size()) - 1);
    if (m_selectedBeIndex == clamped)
        return;
    m_selectedBeIndex = clamped;
    emit selectedBeChanged();
}

QVariantMap DisksController::selectedBe() const
{
    if (m_selectedBeIndex >= 0 && m_selectedBeIndex < m_beModel.size())
        return m_beModel[m_selectedBeIndex].toMap();
    return {};
}

void DisksController::refresh()
{
    if (!m_backend || m_loading)
        return;

    // The demo answers at once and its screenshots need the data on the
    // first frame; the real reading runs many commands, so it gets a thread.
    if (m_backend->isDemo()) {
        apply(m_backend->query());
        return;
    }

    m_loading = true;
    emit loadingChanged();
    freesbee::disks::StorageBackend *backend = m_backend.get();
    QPointer<DisksController> self(this);
    m_worker = QThread::create([backend, self]() {
        const StorageSnapshot snapshot = backend->query();
        if (!self)
            return;
        QMetaObject::invokeMethod(self, [self, snapshot]() {
            if (self)
                self->apply(snapshot);
        }, Qt::QueuedConnection);
    });
    connect(m_worker, &QThread::finished, m_worker, &QObject::deleteLater);
    m_worker->start();
}

void DisksController::apply(const StorageSnapshot &snapshot)
{
    m_snapshot = snapshot;
    rebuildModels();

    if (m_disksModel.isEmpty())
        m_selectedDiskIndex = -1;
    else if (m_selectedDiskIndex < 0 || m_selectedDiskIndex >= m_disksModel.size())
        m_selectedDiskIndex = 0;

    // Default to first dataset that has snapshots (e.g. zroot/usr/home in demo).
    if (m_datasetsModel.isEmpty()) {
        m_selectedDatasetIndex = -1;
    } else if (m_selectedDatasetIndex < 0 || m_selectedDatasetIndex >= m_datasetsModel.size()) {
        m_selectedDatasetIndex = 0;
        for (int i = 0; i < m_snapshot.datasets.size(); ++i) {
            if (!m_snapshot.datasets[i].snapshots.isEmpty()) {
                m_selectedDatasetIndex = i;
                break;
            }
        }
    }

    if (m_beModel.isEmpty())
        m_selectedBeIndex = -1;
    else if (m_selectedBeIndex < 0 || m_selectedBeIndex >= m_beModel.size())
        m_selectedBeIndex = 0;

    emit snapshotChanged();
    emit selectedDiskChanged();
    emit selectedDatasetChanged();
    emit selectedBeChanged();

    m_loaded = true;
    m_loading = false;
    emit loadingChanged();
}

void DisksController::rebuildModels()
{
    // 1. Disks
    m_disksModel.clear();
    for (const DiskInfo &d : m_snapshot.disks) {
        QVariantMap dm;
        dm.insert(QStringLiteral("name"), d.name);
        dm.insert(QStringLiteral("model"), d.model);
        dm.insert(QStringLiteral("serial"), d.serial.isEmpty() ? QStringLiteral("—") : d.serial);
        dm.insert(QStringLiteral("bus"), d.bus);
        dm.insert(QStringLiteral("scheme"), d.scheme.isEmpty() ? QStringLiteral("Raw") : d.scheme);
        dm.insert(QStringLiteral("sizeText"), formatBytes(d.sizeBytes));
        dm.insert(QStringLiteral("sectorText"), QStringLiteral("%1 B").arg(d.sectorSize));
        dm.insert(QStringLiteral("removable"), d.removable);
        dm.insert(QStringLiteral("summaryNote"), d.summaryNote);

        dm.insert(QStringLiteral("smartAvailable"), d.smart.available);
        dm.insert(QStringLiteral("smartToolInstalled"), d.smart.toolInstalled);
        dm.insert(QStringLiteral("smartHealthy"), d.smart.healthy);

        dm.insert(QStringLiteral("smartBadge"), smartBadgeText(d.smart));
        dm.insert(QStringLiteral("smartDetail"), smartDetailText(d.smart));

        QVariantList parts;
        for (const PartitionInfo &p : d.partitions) {
            QVariantMap pm;
            pm.insert(QStringLiteral("device"), p.device);
            pm.insert(QStringLiteral("type"), p.type);
            pm.insert(QStringLiteral("role"), p.role);
            pm.insert(QStringLiteral("sizeText"), formatBytes(p.sizeBytes));
            pm.insert(QStringLiteral("fraction"), p.fraction);
            parts.append(pm);
        }
        dm.insert(QStringLiteral("partitions"), parts);
        m_disksModel.append(dm);
    }

    // 2. Pools
    m_poolsModel.clear();
    for (const PoolInfo &p : m_snapshot.pools) {
        QVariantMap pm;
        pm.insert(QStringLiteral("name"), p.name);
        pm.insert(QStringLiteral("health"), p.health);
        pm.insert(QStringLiteral("online"), p.health == QStringLiteral("ONLINE"));
        pm.insert(QStringLiteral("usageSummary"),
                  QStringLiteral("%1 / %2").arg(formatBytes(p.allocatedBytes), formatBytes(p.totalBytes)));
        pm.insert(QStringLiteral("usedFraction"), p.usedFraction());
        pm.insert(QStringLiteral("scrubSummary"),
                  p.scrubSummary.isEmpty() ? tr("No scrub recorded yet.") : p.scrubSummary);

        QVariantList vdevs;
        for (const PoolVdev &v : p.vdevs) {
            QVariantMap vm;
            vm.insert(QStringLiteral("name"), v.indentLevel > 0 ? (QStringLiteral("  ") + v.name) : v.name);
            vm.insert(QStringLiteral("state"), v.state);
            vm.insert(QStringLiteral("online"), v.state == QStringLiteral("ONLINE"));
            vm.insert(QStringLiteral("readErrors"), QString::number(v.readErrors));
            vm.insert(QStringLiteral("writeErrors"), QString::number(v.writeErrors));
            vm.insert(QStringLiteral("cksumErrors"), QString::number(v.cksumErrors));
            vdevs.append(vm);
        }
        pm.insert(QStringLiteral("vdevs"), vdevs);
        m_poolsModel.append(pm);
    }

    // 3. Datasets & Snapshots
    m_datasetsModel.clear();
    for (const DatasetInfo &ds : m_snapshot.datasets) {
        QVariantMap dsm;
        dsm.insert(QStringLiteral("name"), ds.name);
        dsm.insert(QStringLiteral("mountPoint"), ds.mountPoint);
        dsm.insert(QStringLiteral("usedText"), formatBytes(ds.usedBytes));
        dsm.insert(QStringLiteral("snapshotsText"), formatBytes(ds.snapshotsBytes));
        dsm.insert(QStringLiteral("availableText"), formatBytes(ds.availableBytes));
        dsm.insert(QStringLiteral("snapshotCount"), ds.snapshots.size());

        QVariantList snaps;
        for (const SnapshotInfo &s : ds.snapshots) {
            QVariantMap sm;
            sm.insert(QStringLiteral("fullName"), s.fullName);
            sm.insert(QStringLiteral("shortName"), QLatin1Char('@') + s.shortName);
            sm.insert(QStringLiteral("createdText"), s.createdText);
            sm.insert(QStringLiteral("usedText"), formatBytes(s.usedBytes));
            sm.insert(QStringLiteral("browsePath"), s.browsePath);
            sm.insert(QStringLiteral("canBrowse"), !s.browsePath.isEmpty());
            snaps.append(sm);
        }
        dsm.insert(QStringLiteral("snapshots"), snaps);
        m_datasetsModel.append(dsm);
    }

    // 4. Boot Environments
    m_beModel.clear();
    for (const BootEnvironmentInfo &be : m_snapshot.bootEnvironments) {
        QVariantMap bm;
        bm.insert(QStringLiteral("name"), be.name);
        bm.insert(QStringLiteral("activeNow"), be.activeNow);
        bm.insert(QStringLiteral("activeNext"), be.activeNext);
        bm.insert(QStringLiteral("activeOnce"), be.activeOnce);
        bm.insert(QStringLiteral("automatic"), be.automatic);
        bm.insert(QStringLiteral("originText"), be.automatic ? tr("Updates") : tr("Manual"));
        bm.insert(QStringLiteral("spaceText"), be.spaceText);
        bm.insert(QStringLiteral("createdText"), be.createdText);
        m_beModel.append(bm);
    }
}

void DisksController::browseSnapshot(const QString &browsePath)
{
    if (demoMode()) {
        setStatus(tr("Demo mode: would open %1 in Files.").arg(sanitizeText(browsePath, 120)));
        return;
    }

    // Only allow opening snapshot directories enumerated in the current snapshot list.
    QString allowedPath;
    for (const DatasetInfo &ds : m_snapshot.datasets) {
        for (const SnapshotInfo &s : ds.snapshots) {
            if (!s.browsePath.isEmpty() && s.browsePath == browsePath) {
                allowedPath = s.browsePath;
                break;
            }
        }
        if (!allowedPath.isEmpty())
            break;
    }

    const QString clean = QDir::cleanPath(allowedPath);
    const QFileInfo fi(clean);
    if (clean.isEmpty() || !clean.startsWith(QLatin1Char('/'))
        || !clean.contains(QStringLiteral("/.zfs/snapshot/"))
        || !fi.exists() || !fi.isDir() || fi.isSymLink()) {
        setStatus(tr("Snapshot directory is not mounted: %1").arg(sanitizeText(browsePath, 120)));
        return;
    }

    const QString fm = QStandardPaths::findExecutable(QStringLiteral("freesbee-filemanager"));
    if (!fm.isEmpty() && QProcess::startDetached(fm, {clean})) {
        return;
    }
    const QString xdg = QStandardPaths::findExecutable(QStringLiteral("xdg-open"));
    if (!xdg.isEmpty() && QProcess::startDetached(xdg, {clean})) {
        return;
    }
    setStatus(tr("Could not launch Files for %1.").arg(sanitizeText(clean, 120)));
}

void DisksController::setStatus(const QString &msg)
{
    m_statusMessage = msg;
    emit statusMessageChanged();
}

void DisksController::clearStatusMessage()
{
    if (m_statusMessage.isEmpty())
        return;
    m_statusMessage.clear();
    emit statusMessageChanged();
}

void DisksController::openExternalUrl(const QString &url)
{
    if (!isSafeExternalUrl(url))
        return;
    QDesktopServices::openUrl(QUrl(url, QUrl::StrictMode));
}
