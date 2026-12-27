#pragma once

#include "backend/storage_backend.h"

namespace freesbee::disks {

class FreeBsdBackend final : public StorageBackend {
public:
    StorageSnapshot query() override;
};

} // namespace freesbee::disks
