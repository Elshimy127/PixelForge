#pragma once

#include "../patterns/observer/ImageDocument.h"
#include "ActivityLogObserver.h"
#include "CanvasTextureObserver.h"
#include "HistogramObserver.h"

#include <string>

struct ImFont;

namespace pixelforge {

enum class CompareMode {
    Processed,
    SplitWipe,
    SideBySide
};

/// @brief Dear ImGui studio presentation layer bound to ImageDocument via Observers and Factories.
class StudioApp {
public:
    StudioApp(
        ImageDocument& document,
        CanvasTextureObserver& canvasObserver,
        HistogramObserver& histogramObserver,
        ActivityLogObserver& logObserver,
        void* hwnd);

    static void applyStudioTheme();
    void setMonospaceFont(ImFont* font) { monoFont_ = font; }
    void renderFrame();

private:
    void renderTopToolbar();
    void renderLeftSidebar(float width, float height);
    void renderCenterViewport(float width, float height);
    void renderRightSidebar(float width, float height);

    void renderFilterCatalog();
    void renderFilterStack();
    void renderEnhancementSection();
    void renderExportSection();
    void renderHistogramSection();
    void renderActivityLogSection();

    void renderPatternInspectorModal();
    void renderAsciiPreviewModal();

    ImageDocument& document_;
    CanvasTextureObserver& canvasObserver_;
    HistogramObserver& histogramObserver_;
    ActivityLogObserver& logObserver_;
    void* hwnd_ = nullptr;
    ImFont* monoFont_ = nullptr;

    int selectedSampleIdx_ = 0;
    int selectedPresetIdx_ = -1;
    CompareMode compareMode_ = CompareMode::Processed;
    float splitRatio_ = 0.5f;

    EnhancementType activeEnhancement_ = EnhancementType::None;
    ExportFormat activeExportFormat_ = ExportFormat::PNG;

    bool showPatternInspector_ = false;
    bool showAsciiPreview_ = false;
    std::string asciiPreviewCache_;

    std::string statusMessage_;
    bool statusIsError_ = false;
};

}  // namespace pixelforge
