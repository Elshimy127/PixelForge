#pragma once

#include "../strategy/IEnhancementStrategy.h"
#include "../strategy/IExportStrategy.h"

#include <memory>

namespace pixelforge {

/// @brief Factory Pattern: Instantiates concrete Strategy implementations for enhancement and export.
class StrategyFactory {
public:
    static std::unique_ptr<IEnhancementStrategy> createEnhancer(EnhancementType type);
    static std::unique_ptr<IExportStrategy> createExporter(ExportFormat format);
};

}  // namespace pixelforge
