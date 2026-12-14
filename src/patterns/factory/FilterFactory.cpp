#include "FilterFactory.h"
#include "../decorator/ConcreteFilters.h"

#include <stdexcept>
#include <utility>

namespace pixelforge {

const std::vector<FilterMetadata>& FilterFactory::getCatalog() {
    static const std::vector<FilterMetadata> kCatalog = {
        {FilterType::Grayscale,   "Grayscale",    "Color",    "Desaturates pixels using perceptual Rec.601 luminance.",   "Intensity",  "%",  100.0f,   0.0f, 100.0f},
        {FilterType::Sepia,       "Sepia",        "Color",    "Applies warm vintage sepia tone transformation.",           "Intensity",  "%",   80.0f,   0.0f, 100.0f},
        {FilterType::Brightness,  "Brightness",   "Color",    "Shifts RGB intensity linearly up or down.",               "Exposure",   "",    15.0f, -100.0f, 100.0f},
        {FilterType::Contrast,    "Contrast",     "Color",    "Expands or compresses tonal contrast around midpoint.",    "Boost",      "",    25.0f, -100.0f, 100.0f},
        {FilterType::Invert,      "Invert",       "Color",    "Inverts color channels for negative film look.",          "Blend",      "%",  100.0f,   0.0f, 100.0f},
        {FilterType::BoxBlur,     "Box Blur",     "Spatial",  "Fast two-pass separable box blur convolution.",           "Radius",     "px",   3.0f,   1.0f,  12.0f},
        {FilterType::Vignette,    "Vignette",     "Spatial",  "Darkens frame corners radially toward edges.",            "Falloff",    "%",   55.0f,   0.0f, 100.0f},
        {FilterType::Pixelate,    "Pixelate",     "Spatial",  "Downsamples pixels into crisp mosaic blocks.",            "Block Size", "px",   8.0f,   2.0f,  24.0f},
        {FilterType::FrameBorder, "Frame Border", "Overlay",  "Draws a studio charcoal frame with warm inner matte.",    "Width",      "px",  16.0f,   4.0f,  40.0f},
        {FilterType::Watermark,   "Watermark",    "Overlay",  "Stamps a PixelForge signature in the bottom-right corner.", "Opacity",    "%",   70.0f,  10.0f, 100.0f}
    };
    return kCatalog;
}

const FilterMetadata& FilterFactory::getMetadata(FilterType type) {
    for (const auto& meta : getCatalog()) {
        if (meta.type == type) {
            return meta;
        }
    }
    throw std::invalid_argument("Unknown FilterType requested from FilterFactory.");
}

std::shared_ptr<ImageFilterDecorator> FilterFactory::createFilter(
    FilterType type,
    std::shared_ptr<IImageSource> source,
    float param) {
    switch (type) {
        case FilterType::Grayscale:
            return std::make_shared<GrayscaleDecorator>(std::move(source), param);
        case FilterType::Sepia:
            return std::make_shared<SepiaDecorator>(std::move(source), param);
        case FilterType::Brightness:
            return std::make_shared<BrightnessDecorator>(std::move(source), param);
        case FilterType::Contrast:
            return std::make_shared<ContrastDecorator>(std::move(source), param);
        case FilterType::Invert:
            return std::make_shared<InvertDecorator>(std::move(source), param);
        case FilterType::BoxBlur:
            return std::make_shared<BoxBlurDecorator>(std::move(source), param);
        case FilterType::Vignette:
            return std::make_shared<VignetteDecorator>(std::move(source), param);
        case FilterType::Pixelate:
            return std::make_shared<PixelateDecorator>(std::move(source), param);
        case FilterType::FrameBorder:
            return std::make_shared<FrameBorderDecorator>(std::move(source), param);
        case FilterType::Watermark:
            return std::make_shared<WatermarkDecorator>(std::move(source), param);
    }
    throw std::invalid_argument("Unhandled FilterType in FilterFactory::createFilter.");
}

std::shared_ptr<ImageFilterDecorator> FilterFactory::createDefaultFilter(
    FilterType type,
    std::shared_ptr<IImageSource> source) {
    const auto& meta = getMetadata(type);
    return createFilter(type, std::move(source), meta.defaultParam);
}

std::vector<std::string> FilterFactory::getPresetNames() {
    return {"Vintage Film", "Noir Cinema", "Retro Arcade", "Gallery Print"};
}

std::vector<FilterLayerSpec> FilterFactory::createPresetLayers(const std::string& presetName) {
    if (presetName == "Vintage Film") {
        return {
            {FilterType::Sepia, 70.0f, true},
            {FilterType::Contrast, 15.0f, true},
            {FilterType::Vignette, 55.0f, true},
            {FilterType::FrameBorder, 14.0f, true}
        };
    }
    if (presetName == "Noir Cinema") {
        return {
            {FilterType::Grayscale, 100.0f, true},
            {FilterType::Contrast, 35.0f, true},
            {FilterType::Vignette, 70.0f, true}
        };
    }
    if (presetName == "Retro Arcade") {
        return {
            {FilterType::Pixelate, 8.0f, true},
            {FilterType::Contrast, 25.0f, true},
            {FilterType::FrameBorder, 10.0f, true}
        };
    }
    if (presetName == "Gallery Print") {
        return {
            {FilterType::Brightness, 8.0f, true},
            {FilterType::Contrast, 12.0f, true},
            {FilterType::FrameBorder, 24.0f, true},
            {FilterType::Watermark, 65.0f, true}
        };
    }
    return {};
}

}  // namespace pixelforge
