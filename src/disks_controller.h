#pragma once

#include "backend/storage_backend.h"

#include <QObject>
#include <QPointer>
#include <QVariantList>
#include <QVariantMap>
#include <QtQml/qqmlregistration.h>
#include <memory>

class QThread;

class DisksController final : public QObject {
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Provided by main.cpp")

    Q_PROPERTY(QString appVersion READ appVersion CONSTANT)
    Q_PROPERTY(bool demoMode READ demoMode CONSTANT)
    Q_PROPERTY(bool startDark READ startDark CONSTANT)
    Q_PROPERTY(QString initialPage READ initialPage CONSTANT)

    Q_PROPERTY(QString osRelease READ osRelease NOTIFY snapshotChanged)
    Q_PROPERTY(QString zfsSummary READ zfsSummary NOTIFY snapshotChanged)
    Q_PROPERTY(bool hasZfs READ hasZfs NOTIFY snapshotChanged)
    Q_PROPERTY(bool hasBootEnvironments READ hasBootEnvironments NOTIFY snapshotChanged)
    Q_PROPERTY(bool smartctlInstalled READ smartctlInstalled NOTIFY snapshotChanged)
    Q_PROPERTY(QString beUnavailableReason READ beUnavailableReason NOTIFY snapshotChanged)
    Q_PROPERTY(bool allPoolsOnline READ allPoolsOnline NOTIFY snapshotChanged)
    // loaded: the first reading arrived; loading: a reading is under way
    // (geom, zpool, zfs, bectl and smartctl run off the UI thread).
    Q_PROPERTY(bool loaded READ loaded NOTIFY loadingChanged)
    Q_PROPERTY(bool loading READ loading NOTIFY loadingChanged)

    // Disks
    Q_PROPERTY(QVariantList disks READ disks NOTIFY snapshotChanged)
    Q_PROPERTY(int selectedDiskIndex READ selectedDiskIndex WRITE setSelectedDiskIndex NOTIFY selectedDiskChanged)
    Q_PROPERTY(QVariantMap selectedDisk READ selectedDisk NOTIFY selectedDiskChanged)

    // Pools
    Q_PROPERTY(QVariantList pools READ pools NOTIFY snapshotChanged)

    // Datasets & Snapshots
    Q_PROPERTY(QVariantList datasets READ datasets NOTIFY snapshotChanged)
    Q_PROPERTY(int selectedDatasetIndex READ selectedDatasetIndex WRITE setSelectedDatasetIndex NOTIFY selectedDatasetChanged)
    Q_PROPERTY(QVariantMap selectedDataset READ selectedDataset NOTIFY selectedDatasetChanged)

    // Boot Environments
    Q_PROPERTY(QVariantList bootEnvironments READ bootEnvironments NOTIFY snapshotChanged)
    Q_PROPERTY(int selectedBeIndex READ selectedBeIndex WRITE setSelectedBeIndex NOTIFY selectedBeChanged)
    Q_PROPERTY(QVariantMap selectedBe READ selectedBe NOTIFY selectedBeChanged)

    // Feedback banner
    Q_PROPERTY(QString statusMessage READ statusMessage NOTIFY statusMessageChanged)

public:
    explicit DisksController(std::unique_ptr<freesbee::disks::StorageBackend> backend,
                             bool startDark,
                             const QString &initialPage,
                             QObject *parent = nullptr);
    ~DisksController() override;

    QString appVersion() const;
    bool demoMode() const { return m_backend && m_backend->isDemo(); }
    bool startDark() const { return m_startDark; }
    QString initialPage() const { return m_initialPage; }

    QString osRelease() const { return m_snapshot.osRelease; }
    QString zfsSummary() const { return m_snapshot.zfsSummary; }
    bool hasZfs() const { return m_snapshot.hasZfs; }
    bool hasBootEnvironments() const { return m_snapshot.hasBootEnvironments; }
    bool smartctlInstalled() const { return m_snapshot.smartctlInstalled; }
    QString beUnavailableReason() const { return m_snapshot.beUnavailableReason; }
    bool allPoolsOnline() const;
    bool loaded() const { return m_loaded; }
    bool loading() const { return m_loading; }

    QVariantList disks() const { return m_disksModel; }
    int selectedDiskIndex() const { return m_selectedDiskIndex; }
    void setSelectedDiskIndex(int idx);
    QVariantMap selectedDisk() const;

    QVariantList pools() const { return m_poolsModel; }

    QVariantList datasets() const { return m_datasetsModel; }
    int selectedDatasetIndex() const { return m_selectedDatasetIndex; }
    void setSelectedDatasetIndex(int idx);
    QVariantMap selectedDataset() const;

    QVariantList bootEnvironments() const { return m_beModel; }
    int selectedBeIndex() const { return m_selectedBeIndex; }
    void setSelectedBeIndex(int idx);
    QVariantMap selectedBe() const;

    QString statusMessage() const { return m_statusMessage; }

    Q_INVOKABLE void refresh();
    Q_INVOKABLE void browseSnapshot(const QString &browsePath);
    Q_INVOKABLE void clearStatusMessage();
    Q_INVOKABLE void openExternalUrl(const QString &url);

signals:
    void snapshotChanged();
    void selectedDiskChanged();
    void selectedDatasetChanged();
    void selectedBeChanged();
    void statusMessageChanged();
    void loadingChanged();

private:
    void rebuildModels();
    void apply(const freesbee::disks::StorageSnapshot &snapshot);
    void setStatus(const QString &msg);

    std::unique_ptr<freesbee::disks::StorageBackend> m_backend;
    bool m_startDark = false;
    QString m_initialPage;
    freesbee::disks::StorageSnapshot m_snapshot;

    QVariantList m_disksModel;
    QVariantList m_poolsModel;
    QVariantList m_datasetsModel;
    QVariantList m_beModel;

    int m_selectedDiskIndex = 0;
    int m_selectedDatasetIndex = 0;
    int m_selectedBeIndex = 0;
    QString m_statusMessage;
    bool m_loaded = false;
    bool m_loading = false;
    QPointer<QThread> m_worker;
};
