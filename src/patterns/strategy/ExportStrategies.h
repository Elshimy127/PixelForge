#pragma once

#include "IExportStrategy.h"

namespace pixelforge {

class PngExportStrategy final : public IExportStrategy {
public:
    bool exportImage(const ImageBuffer& image, const std::string& filePath, std::string& outError) const override;
    std::string getFormatName() const override { return "PNG (Lossless)"; }
    std::string getFileExtension() const override { return "png"; }
    std::string getDescription() const override {
        return "Compressed lossless RGBA image encoded via Windows GDI+.";
    }
    size_t estimateFileSize(const ImageBuffer& image) const override;
    ExportFormat getFormat() const override { return ExportFormat::PNG; }
};

class BmpExportStrategy final : public IExportStrategy {
public:
    bool exportImage(const ImageBuffer& image, const std::string& filePath, std::string& outError) const override;
    std::string getFormatName() const override { return "BMP (24-bit Bitmap)"; }
    std::string getFileExtension() const override { return "bmp"; }
    std::string getDescription() const override {
        return "Uncompressed 24-bit BGR Windows Bitmap written directly in C++.";
    }
    size_t estimateFileSize(const ImageBuffer& image) const override;
    ExportFormat getFormat() const override { return ExportFormat::BMP; }
};

class PpmExportStrategy final : public IExportStrategy {
public:
    bool exportImage(const ImageBuffer& image, const std::string& filePath, std::string& outError) const override;
    std::string getFormatName() const override { return "PPM (Binary P6)"; }
    std::string getFileExtension() const override { return "ppm"; }
    std::string getDescription() const override {
        return "Minimalist Portable Pixmap (P6) raw RGB raster format.";
    }
    size_t estimateFileSize(const ImageBuffer& image) const override;
    ExportFormat getFormat() const override { return ExportFormat::PPM; }
};

class AsciiArtExportStrategy final : public IExportStrategy {
public:
    bool exportImage(const ImageBuffer& image, const std::string& filePath, std::string& outError) const override;
    std::string getFormatName() const override { return "ASCII Art (.txt)"; }
    std::string getFileExtension() const override { return "txt"; }
    std::string getDescription() const override {
        return "Converts luminance into a 96-column character-art text portrait.";
    }
    size_t estimateFileSize(const ImageBuffer& image) const override;
    ExportFormat getFormat() const override { return ExportFormat::ASCII; }

    static std::string renderToString(const ImageBuffer& image, int columns = 96);
};

}  // namespace pixelforge
