#pragma once

#include "ImageBuffer.h"

#include <string>
#include <vector>

namespace pixelforge {

/// @brief Loads raster images from disk via GDI+ and generates built-in procedural studio scenes.
class ImageLoader {
public:
    static bool loadFromFile(const std::string& path, ImageBuffer& outImage, std::string& outError);

    static std::vector<std::string> getSampleNames();
    static ImageBuffer generateSample(const std::string& sampleName);

    static ImageBuffer generateSunsetLandscape(int width = 800, int height = 500);
    static ImageBuffer generateStudioColorChart(int width = 800, int height = 500);
    static ImageBuffer generateNeonCityGrid(int width = 800, int height = 500);
};

}  // namespace pixelforge
