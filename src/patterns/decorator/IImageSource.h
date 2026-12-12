#pragma once

#include "../../core/ImageBuffer.h"

#include <string>

namespace pixelforge {

/// @brief Decorator Pattern: Abstract Component representing any renderable image source.
class IImageSource {
public:
    virtual ~IImageSource() = default;

    /// @brief Produces the rendered image at this stage of the decorator pipeline.
    virtual ImageBuffer render() const = 0;

    /// @brief Returns a human-readable description of the pipeline up to this node.
    virtual std::string describe() const = 0;
};

}  // namespace pixelforge
