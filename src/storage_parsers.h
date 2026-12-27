#pragma once

#include "storage_types.h"

#include <QHash>
#include <QString>
#include <QVector>

namespace freesbee::disks {

QString formatBytes(quint64 bytes);           // locale-aware: "4,2 GiB" in pt_BR
QString formatTimestamp(qint64 secsSinceEpoch); // the locale's short date and time
QString smartBadgeText(const SmartSummary &smart);  // the card's pill; empty when unknown
QString smartDetailText(const SmartSummary &smart); // the detail line under the partitions
// True when a dataset under <pool>/ROOT/ is mounted at "/": the system has
// boot environments even if bectl could not list them.
bool hasBootEnvironmentLayout(const StorageSnapshot &snap);
QString sanitizeText(const QString &raw, int maxLength = 160);
bool isSafeExternalUrl(const QString &url);
bool isSafeSnapshotBrowsePath(const QString &mountPoint, const QString &snapShortName, QString *resolvedPath = nullptr);
QString classifyDiskBus(const QString &deviceName, const QString &descr);

// FreeBSD CLI output parsers (pure functions, unit-tested in tests/test_disks.cpp).
QVector<DiskInfo> parseGeomDiskList(const QString &output);
QHash<QString, QPair<QString, QVector<PartitionInfo>>> parseGpartShow(const QString &output);
QVector<PoolInfo> parseZpoolList(const QString &output);
void applyZpoolStatus(const QString &output, QVector<PoolInfo> &pools);
QVector<DatasetInfo> parseZfsDatasets(const QString &output);
QVector<SnapshotInfo> parseZfsSnapshots(const QString &output);
QVector<BootEnvironmentInfo> parseBectlList(const QString &output);
SmartSummary parseSmartctlOutput(const QString &output, bool toolInstalled);

// Links partitions to pools/swap and attaches snapshots to their parent datasets.
void enrichStorageSnapshot(StorageSnapshot &snap);

} // namespace freesbee::disks
