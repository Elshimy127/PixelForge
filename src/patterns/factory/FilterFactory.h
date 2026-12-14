#pragma once

#include "../decorator/ImageFilterDecorator.h"

#include <memory>
#include <string>
#include <vector>

namespace pixelforge {

enum class FilterType {
    Grayscale,
    Sepia,
    Brightness,
    Contrast,
    Invert,
    BoxBlur,
    Vignette,
    Pixelate,
    FrameBorder,
    Watermark
};

struct FilterMetadata {
    FilterType type;
    std::string name;
    std::string category;
    std::string description;
    std::string paramLabel;
    std::string paramUnit;
    float defaultParam;
    float minParam;
    float maxParam;
};

struct FilterLayerSpec {
    FilterType type;
    float param = 0.0f;
    bool enabled = true;
};

/// @brief Factory Pattern: Centralizes creation, metadata catalog, and preset assembly for filter decorators.
class FilterFactory {
public:
    static std::shared_ptr<ImageFilterDecorator> createFilter(
        FilterType type,
        std::shared_ptr<IImageSource> source,
        float param);

    static std::shared_ptr<ImageFilterDecorator> createDefaultFilter(
        FilterType type,
        std::shared_ptr<IImageSource> source);

    static const std::vector<FilterMetadata>& getCatalog();
    static const FilterMetadata& getMetadata(FilterType type);

    static std::vector<std::string> getPresetNames();
    static std::vector<FilterLayerSpec> createPresetLayers(const std::string& presetName);
};

}  // namespace pixelforge
