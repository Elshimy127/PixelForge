#pragma once

#include "../../core/ImageBuffer.h"

#include <cstddef>
#include <string>

namespace pixelforge {

enum class ExportFormat {
    PNG,
    BMP,
    PPM,
    ASCII
};

/// @brief Strategy Pattern: Abstract serialization strategy for exporting rendered images.
class IExportStrategy {
public:
    virtual ~IExportStrategy() = default;

    virtual bool exportImage(const ImageBuffer& image, const std::string& filePath, std::string& outError) const = 0;
    virtual std::string getFormatName() const = 0;
    virtual std::string getFileExtension() const = 0;
    virtual std::string getDescription() const = 0;
    virtual size_t estimateFileSize(const ImageBuffer& image) const = 0;
    virtual ExportFormat getFormat() const = 0;
};

}  // namespace pixelforge
