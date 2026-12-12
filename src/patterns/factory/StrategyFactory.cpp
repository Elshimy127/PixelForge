#include "StrategyFactory.h"
#include "../strategy/EnhancementStrategies.h"
#include "../strategy/ExportStrategies.h"

#include <stdexcept>

namespace pixelforge {

std::unique_ptr<IEnhancementStrategy> StrategyFactory::createEnhancer(EnhancementType type) {
    switch (type) {
        case EnhancementType::None:
            return std::make_unique<NoneEnhancementStrategy>();
        case EnhancementType::AutoLevels:
            return std::make_unique<AutoLevelsStrategy>();
        case EnhancementType::Sharpen:
            return std::make_unique<SharpenStrategy>();
        case EnhancementType::SobelEdge:
            return std::make_unique<SobelEdgeStrategy>();
    }
    throw std::invalid_argument("Unknown EnhancementType in StrategyFactory.");
}

std::unique_ptr<IExportStrategy> StrategyFactory::createExporter(ExportFormat format) {
    switch (format) {
        case ExportFormat::PNG:
            return std::make_unique<PngExportStrategy>();
        case ExportFormat::BMP:
            return std::make_unique<BmpExportStrategy>();
        case ExportFormat::PPM:
            return std::make_unique<PpmExportStrategy>();
        case ExportFormat::ASCII:
            return std::make_unique<AsciiArtExportStrategy>();
    }
    throw std::invalid_argument("Unknown ExportFormat in StrategyFactory.");
}

}  // namespace pixelforge
