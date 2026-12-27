#pragma once

#include "backend/storage_backend.h"

namespace freesbee::disks {

// Lightweight read-only Linux /sys/block backend so developers on Linux
// workstations can inspect local disks live (use --demo for FreeBSD ZFS + BE).
class LinuxBackend final : public StorageBackend {
public:
    StorageSnapshot query() override;
};

} // namespace freesbee::disks
