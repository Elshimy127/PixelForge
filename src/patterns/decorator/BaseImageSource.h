#pragma once

#include "IImageSource.h"

#include <string>
#include <utility>

namespace pixelforge {

/// @brief Decorator Pattern: Concrete Component wrapping the unmodified base image.
class BaseImageSource final : public IImageSource {
public:
    BaseImageSource(ImageBuffer image, std::string name)
        : baseImage_(std::move(image)), name_(std::move(name)) {}

    ImageBuffer render() const override {
        return baseImage_.clone();
    }

    std::string describe() const override {
        return name_.empty() ? "BaseImage" : name_;
    }

    const ImageBuffer& baseImage() const { return baseImage_; }
    const std::string& name() const { return name_; }

private:
    ImageBuffer baseImage_;
    std::string name_;
};

}  // namespace pixelforge
