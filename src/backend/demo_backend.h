#pragma once

#include "backend/storage_backend.h"

namespace freesbee::disks {

class DemoBackend final : public StorageBackend {
public:
    explicit DemoBackend(bool withoutZfs = false);

    StorageSnapshot query() override;
    bool isDemo() const override { return true; }

private:
    bool m_withoutZfs = false;
};

} // namespace freesbee::disks
