#pragma once

#include "storage_types.h"

#include <memory>

namespace freesbee::disks {

// Stage 1 read-only backend interface. Implemented for FreeBSD (geom/gpart/
// zpool/zfs/bectl/smartctl), Linux (/sys/block read-only fallback), and
// deterministic Demo modes (--demo / --demo-no-zfs).
class StorageBackend {
public:
    virtual ~StorageBackend() = default;

    virtual StorageSnapshot query() = 0;
    virtual bool isDemo() const { return false; }
};

std::unique_ptr<StorageBackend> createStorageBackend(bool demoMode, bool demoNoZfs);

} // namespace freesbee::disks
