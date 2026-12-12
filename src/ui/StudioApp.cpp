#include "StudioApp.h"
#include "FileDialog.h"
#include "../core/ImageLoader.h"
#include "../patterns/factory/FilterFactory.h"
#include "../patterns/factory/StrategyFactory.h"
#include "../patterns/strategy/ExportStrategies.h"

#include "imgui.h"

#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>

namespace pixelforge {

namespace {

ImVec2 fitAspect(int imgW, int imgH, float maxW, float maxH) {
    if (imgW <= 0 || imgH <= 0 || maxW <= 1.0f || maxH <= 1.0f) {
        return ImVec2(1.0f, 1.0f);
    }
    const float scaleX = maxW / static_cast<float>(imgW);
    const float scaleY = maxH / static_cast<float>(imgH);
    const float scale = std::min(scaleX, scaleY);
    return ImVec2(
        std::max(1.0f, static_cast<float>(imgW) * scale),
        std::max(1.0f, static_cast<float>(imgH) * scale));
}

void drawCheckerboard(ImDrawList* drawList, ImVec2 minPos, ImVec2 maxPos) {
    constexpr float kTile = 16.0f;
    const ImU32 colA = IM_COL32(28, 31, 39, 255);
    const ImU32 colB = IM_COL32(36, 40, 50, 255);
    drawList->AddRectFilled(minPos, maxPos, colA);
    drawList->PushClipRect(minPos, maxPos, true);
    for (float y = minPos.y; y < maxPos.y; y += kTile) {
        const int row = static_cast<int>((y - minPos.y) / kTile);
        for (float x = minPos.x; x < maxPos.x; x += kTile) {
            const int col = static_cast<int>((x - minPos.x) / kTile);
            if (((row + col) & 1) == 0) {
                drawList->AddRectFilled(
                    ImVec2(x, y),
                    ImVec2(std::min(x + kTile, maxPos.x), std::min(y + kTile, maxPos.y)),
                    colB);
            }
        }
    }
    drawList->PopClipRect();
}

std::string formatBytes(size_t bytes) {
    char buf[64]{};
    if (bytes >= 1024 * 1024) {
        std::snprintf(buf, sizeof(buf), "%.2f MB", static_cast<double>(bytes) / (1024.0 * 1024.0));
    } else if (bytes >= 1024) {
        std::snprintf(buf, sizeof(buf), "%.1f KB", static_cast<double>(bytes) / 1024.0);
    } else {
        std::snprintf(buf, sizeof(buf), "%zu B", bytes);
    }
    return buf;
}

}  // namespace

StudioApp::StudioApp(
    ImageDocument& document,
    CanvasTextureObserver& canvasObserver,
    HistogramObserver& histogramObserver,
    ActivityLogObserver& logObserver,
    void* hwnd)
    : document_(document),
      canvasObserver_(canvasObserver),
      histogramObserver_(histogramObserver),
      logObserver_(logObserver),
      hwnd_(hwnd) {}

void StudioApp::applyStudioTheme() {
    ImGuiStyle& style = ImGui::GetStyle();
    style.WindowPadding = ImVec2(10.0f, 10.0f);
    style.FramePadding = ImVec2(8.0f, 5.0f);
    style.ItemSpacing = ImVec2(8.0f, 6.0f);
    style.ScrollbarSize = 11.0f;
    style.WindowRounding = 0.0f;
    style.ChildRounding = 6.0f;
    style.FrameRounding = 5.0f;
    style.PopupRounding = 6.0f;
    style.GrabRounding = 4.0f;
    style.TabRounding = 5.0f;
    style.WindowBorderSize = 0.0f;
    style.ChildBorderSize = 1.0f;
    style.FrameBorderSize = 0.0f;

    ImVec4* c = style.Colors;
    c[ImGuiCol_Text] = ImVec4(0.93f, 0.94f, 0.97f, 1.00f);
    c[ImGuiCol_TextDisabled] = ImVec4(0.54f, 0.58f, 0.67f, 1.00f);
    c[ImGuiCol_WindowBg] = ImVec4(0.075f, 0.082f, 0.106f, 1.00f);
    c[ImGuiCol_ChildBg] = ImVec4(0.106f, 0.118f, 0.153f, 1.00f);
    c[ImGuiCol_PopupBg] = ImVec4(0.118f, 0.130f, 0.169f, 0.98f);
    c[ImGuiCol_Border] = ImVec4(0.200f, 0.224f, 0.286f, 1.00f);
    c[ImGuiCol_FrameBg] = ImVec4(0.149f, 0.165f, 0.212f, 1.00f);
    c[ImGuiCol_FrameBgHovered] = ImVec4(0.196f, 0.220f, 0.282f, 1.00f);
    c[ImGuiCol_FrameBgActive] = ImVec4(0.235f, 0.267f, 0.345f, 1.00f);
    c[ImGuiCol_TitleBg] = ImVec4(0.090f, 0.102f, 0.133f, 1.00f);
    c[ImGuiCol_TitleBgActive] = ImVec4(0.125f, 0.141f, 0.188f, 1.00f);
    c[ImGuiCol_Button] = ImVec4(0.184f, 0.208f, 0.271f, 1.00f);
    c[ImGuiCol_ButtonHovered] = ImVec4(0.294f, 0.420f, 0.820f, 1.00f);
    c[ImGuiCol_ButtonActive] = ImVec4(0.357f, 0.486f, 0.980f, 1.00f);
    c[ImGuiCol_Header] = ImVec4(0.220f, 0.255f, 0.345f, 1.00f);
    c[ImGuiCol_HeaderHovered] = ImVec4(0.282f, 0.357f, 0.561f, 1.00f);
    c[ImGuiCol_HeaderActive] = ImVec4(0.357f, 0.486f, 0.980f, 1.00f);
    c[ImGuiCol_SliderGrab] = ImVec4(0.220f, 0.741f, 0.973f, 1.00f);
    c[ImGuiCol_SliderGrabActive] = ImVec4(0.357f, 0.820f, 1.000f, 1.00f);
    c[ImGuiCol_CheckMark] = ImVec4(0.220f, 0.741f, 0.973f, 1.00f);
    c[ImGuiCol_Separator] = ImVec4(0.200f, 0.224f, 0.286f, 1.00f);
}

void StudioApp::renderFrame() {
    const ImGuiViewport* vp = ImGui::GetMainViewport();
    ImGui::SetNextWindowPos(vp->WorkPos);
    ImGui::SetNextWindowSize(vp->WorkSize);

    constexpr ImGuiWindowFlags kRootFlags =
        ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoCollapse |
        ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove |
        ImGuiWindowFlags_NoBringToFrontOnFocus | ImGuiWindowFlags_NoNavFocus |
        ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse;

    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(10.0f, 8.0f));
    ImGui::Begin("PixelForgeStudioRoot", nullptr, kRootFlags);
    ImGui::PopStyleVar();

    renderTopToolbar();
    ImGui::Spacing();

    const float availW = ImGui::GetContentRegionAvail().x;
    const float availH = ImGui::GetContentRegionAvail().y;
    const float leftW = std::min(305.0f, availW * 0.26f);
    const float rightW = std::min(335.0f, availW * 0.28f);
    const float centerW = std::max(240.0f, availW - leftW - rightW - 16.0f);

    renderLeftSidebar(leftW, availH);
    ImGui::SameLine();
    renderCenterViewport(centerW, availH);
    ImGui::SameLine();
    renderRightSidebar(rightW, availH);

    if (showPatternInspector_) {
        renderPatternInspectorModal();
    }
    if (showAsciiPreview_) {
        renderAsciiPreviewModal();
    }

    ImGui::End();
}

void StudioApp::renderTopToolbar() {
    ImGui::BeginChild("TopToolbar", ImVec2(0.0f, 48.0f), true, ImGuiWindowFlags_NoScrollbar);

    ImGui::AlignTextToFramePadding();
    ImGui::TextColored(ImVec4(0.22f, 0.74f, 0.97f, 1.0f), "PIXELFORGE");
    ImGui::SameLine();
    ImGui::TextDisabled("|");
    ImGui::SameLine();

    if (ImGui::Button("Open Image...")) {
        std::string path;
        if (FileDialog::openImageFile(hwnd_, path)) {
            ImageBuffer loaded;
            std::string err;
            if (ImageLoader::loadFromFile(path, loaded, err)) {
                const size_t slash = path.find_last_of("\\/");
                const std::string shortName = (slash == std::string::npos) ? path : path.substr(slash + 1);
                document_.setBaseImage(std::move(loaded), shortName);
                selectedPresetIdx_ = -1;
                statusMessage_ = "Loaded " + shortName;
                statusIsError_ = false;
            } else {
                statusMessage_ = err;
                statusIsError_ = true;
            }
        }
    }

    ImGui::SameLine();
    ImGui::SetNextItemWidth(160.0f);
    const auto samples = ImageLoader::getSampleNames();
    const char* samplePreview = (selectedSampleIdx_ >= 0 && selectedSampleIdx_ < static_cast<int>(samples.size()))
                                    ? samples[selectedSampleIdx_].c_str()
                                    : "Sample";
    if (ImGui::BeginCombo("##SampleCombo", samplePreview)) {
        for (int i = 0; i < static_cast<int>(samples.size()); ++i) {
            const bool selected = (i == selectedSampleIdx_);
            if (ImGui::Selectable(samples[i].c_str(), selected)) {
                selectedSampleIdx_ = i;
                document_.setBaseImage(ImageLoader::generateSample(samples[i]), samples[i]);
                statusMessage_ = "Loaded sample: " + samples[i];
                statusIsError_ = false;
            }
        }
        ImGui::EndCombo();
    }

    ImGui::SameLine();
    ImGui::SetNextItemWidth(150.0f);
    const auto presets = FilterFactory::getPresetNames();
    const char* presetLabel = (selectedPresetIdx_ >= 0 && selectedPresetIdx_ < static_cast<int>(presets.size()))
                                  ? presets[selectedPresetIdx_].c_str()
                                  : "Apply Preset...";
    if (ImGui::BeginCombo("##PresetCombo", presetLabel)) {
        for (int i = 0; i < static_cast<int>(presets.size()); ++i) {
            const bool selected = (i == selectedPresetIdx_);
            if (ImGui::Selectable(presets[i].c_str(), selected)) {
                selectedPresetIdx_ = i;
                document_.applyPreset(presets[i]);
                statusMessage_ = "Applied preset: " + presets[i];
                statusIsError_ = false;
            }
        }
        ImGui::EndCombo();
    }

    ImGui::SameLine();
    if (ImGui::Button("Reset")) {
        selectedPresetIdx_ = -1;
        activeEnhancement_ = EnhancementType::None;
        document_.clearFilters();
        statusMessage_ = "Pipeline reset to original image.";
        statusIsError_ = false;
    }

    ImGui::SameLine();
    ImGui::TextDisabled("|");
    ImGui::SameLine();
    ImGui::SetNextItemWidth(130.0f);
    const char* compareLabels[] = {"Processed", "Split Wipe", "Side-by-Side"};
    int compareIdx = static_cast<int>(compareMode_);
    if (ImGui::Combo("##CompareMode", &compareIdx, compareLabels, 3)) {
        compareMode_ = static_cast<CompareMode>(compareIdx);
    }

    ImGui::SameLine();
    const float buttonW = 148.0f;
    const float rightEdge = ImGui::GetWindowContentRegionMax().x;
    if (ImGui::GetCursorPosX() + buttonW < rightEdge) {
        ImGui::SetCursorPosX(rightEdge - buttonW);
    }
    ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.24f, 0.36f, 0.72f, 1.0f));
    if (ImGui::Button("Pattern Inspector", ImVec2(buttonW, 0.0f))) {
        showPatternInspector_ = true;
    }
    ImGui::PopStyleColor();

    ImGui::EndChild();
}

void StudioApp::renderLeftSidebar(float width, float height) {
    ImGui::BeginChild("LeftSidebar", ImVec2(width, height), false);

    const float catalogH = std::max(210.0f, height * 0.43f);
    ImGui::BeginChild("CatalogCard", ImVec2(0.0f, catalogH), true);
    renderFilterCatalog();
    ImGui::EndChild();

    ImGui::Spacing();
    ImGui::BeginChild("StackCard", ImVec2(0.0f, 0.0f), true);
    renderFilterStack();
    ImGui::EndChild();

    ImGui::EndChild();
}

void StudioApp::renderFilterCatalog() {
    ImGui::TextColored(ImVec4(0.55f, 0.78f, 1.0f, 1.0f), "FILTER CATALOG  [Factory]");
    ImGui::TextDisabled("Click to wrap a new Decorator layer");
    ImGui::Separator();

    const auto& catalog = FilterFactory::getCatalog();
    const std::array<const char*, 3> categories = {"Color", "Spatial", "Overlay"};
    const float btnWidth = (ImGui::GetContentRegionAvail().x - 8.0f) * 0.5f;

    for (const char* cat : categories) {
        ImGui::Spacing();
        ImGui::TextDisabled("%s", cat);
        int col = 0;
        for (const auto& meta : catalog) {
            if (meta.category != cat) {
                continue;
            }
            if (col % 2 == 1) {
                ImGui::SameLine();
            }
            if (ImGui::Button(meta.name.c_str(), ImVec2(btnWidth, 0.0f))) {
                selectedPresetIdx_ = -1;
                document_.addFilter(meta.type);
            }
            if (ImGui::IsItemHovered()) {
                ImGui::SetTooltip("%s\nDefault %s: %.0f", meta.description.c_str(), meta.paramLabel.c_str(), meta.defaultParam);
            }
            ++col;
        }
    }
}

void StudioApp::renderFilterStack() {
    const auto& layers = document_.layers();
    ImGui::TextColored(ImVec4(0.55f, 0.78f, 1.0f, 1.0f), "FILTER STACK  [Decorator]");
    ImGui::TextDisabled("%zu active layer(s) wrapping base image", layers.size());
    ImGui::Separator();

    if (layers.empty()) {
        ImGui::Spacing();
        ImGui::TextWrapped("No filter decorators attached yet. Add one from the catalog or apply a preset.");
        return;
    }

    for (size_t i = 0; i < layers.size(); ++i) {
        const auto& spec = layers[i];
        const auto& meta = FilterFactory::getMetadata(spec.type);

        ImGui::PushID(static_cast<int>(i));
        ImGui::BeginChild("LayerBox", ImVec2(0.0f, 70.0f), true, ImGuiWindowFlags_NoScrollbar);

        bool enabled = spec.enabled;
        if (ImGui::Checkbox("##Enabled", &enabled)) {
            document_.setFilterEnabled(i, enabled);
        }
        ImGui::SameLine();
        ImGui::Text("%zu. %s", i + 1, meta.name.c_str());

        // Right-aligned reorder and remove controls
        const float ctrlWidth = 84.0f;
        ImGui::SameLine(std::max(0.0f, ImGui::GetWindowContentRegionMax().x - ctrlWidth));
        ImGui::BeginDisabled(i == 0);
        if (ImGui::SmallButton("^")) {
            document_.moveFilterUp(i);
            ImGui::EndDisabled();
            ImGui::EndChild();
            ImGui::PopID();
            break;
        }
        ImGui::EndDisabled();

        ImGui::SameLine();
        ImGui::BeginDisabled(i + 1 >= layers.size());
        if (ImGui::SmallButton("v")) {
            document_.moveFilterDown(i);
            ImGui::EndDisabled();
            ImGui::EndChild();
            ImGui::PopID();
            break;
        }
        ImGui::EndDisabled();

        ImGui::SameLine();
        ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.45f, 0.16f, 0.18f, 1.0f));
        if (ImGui::SmallButton("X")) {
            document_.removeFilter(i);
            ImGui::PopStyleColor();
            ImGui::EndChild();
            ImGui::PopID();
            break;
        }
        ImGui::PopStyleColor();

        float param = spec.param;
        ImGui::SetNextItemWidth(-1.0f);
        std::string sliderFormat = meta.paramLabel + ": %.0f";
        if (ImGui::SliderFloat("##Param", &param, meta.minParam, meta.maxParam, sliderFormat.c_str())) {
            document_.setFilterParam(i, param);
        }

        ImGui::EndChild();
        ImGui::PopID();
    }
}

void StudioApp::renderCenterViewport(float width, float height) {
    ImGui::BeginChild("CenterViewport", ImVec2(width, height), true, ImGuiWindowFlags_NoScrollbar);

    const float footerH = 54.0f;
    const float splitBarH = (compareMode_ == CompareMode::SplitWipe) ? 28.0f : 0.0f;
    const float canvasH = std::max(120.0f, ImGui::GetContentRegionAvail().y - footerH - splitBarH);
    const float canvasW = ImGui::GetContentRegionAvail().x;

    ImGui::BeginChild("CanvasArea", ImVec2(canvasW, canvasH), false, ImGuiWindowFlags_NoScrollbar);
    const ImVec2 areaPos = ImGui::GetCursorScreenPos();
    const ImVec2 areaSize = ImGui::GetContentRegionAvail();
    ImDrawList* drawList = ImGui::GetWindowDrawList();
    drawCheckerboard(drawList, areaPos, ImVec2(areaPos.x + areaSize.x, areaPos.y + areaSize.y));

    const int imgW = canvasObserver_.imageWidth();
    const int imgH = canvasObserver_.imageHeight();
    const ImTextureID origTex = static_cast<ImTextureID>(reinterpret_cast<std::uintptr_t>(canvasObserver_.originalSRV()));
    const ImTextureID procTex = static_cast<ImTextureID>(reinterpret_cast<std::uintptr_t>(canvasObserver_.processedSRV()));

    if (imgW > 0 && imgH > 0 && canvasObserver_.processedSRV() != nullptr) {
        if (compareMode_ == CompareMode::Processed) {
            const ImVec2 fitted = fitAspect(imgW, imgH, areaSize.x - 24.0f, areaSize.y - 24.0f);
            const ImVec2 pos(
                areaPos.x + (areaSize.x - fitted.x) * 0.5f,
                areaPos.y + (areaSize.y - fitted.y) * 0.5f);
            ImGui::SetCursorScreenPos(pos);
            ImGui::Image(procTex, fitted);
            drawList->AddRect(pos, ImVec2(pos.x + fitted.x, pos.y + fitted.y), IM_COL32(72, 84, 110, 200));
        } else if (compareMode_ == CompareMode::SplitWipe && canvasObserver_.originalSRV() != nullptr) {
            const ImVec2 fitted = fitAspect(imgW, imgH, areaSize.x - 24.0f, areaSize.y - 24.0f);
            const ImVec2 pos(
                areaPos.x + (areaSize.x - fitted.x) * 0.5f,
                areaPos.y + (areaSize.y - fitted.y) * 0.5f);
            const ImVec2 endPos(pos.x + fitted.x, pos.y + fitted.y);
            const float splitX = pos.x + fitted.x * splitRatio_;

            // Left: Original
            if (splitRatio_ > 0.005f) {
                drawList->AddImage(
                    origTex,
                    pos,
                    ImVec2(splitX, endPos.y),
                    ImVec2(0.0f, 0.0f),
                    ImVec2(splitRatio_, 1.0f));
            }
            // Right: Processed
            if (splitRatio_ < 0.995f) {
                drawList->AddImage(
                    procTex,
                    ImVec2(splitX, pos.y),
                    endPos,
                    ImVec2(splitRatio_, 0.0f),
                    ImVec2(1.0f, 1.0f));
            }

            drawList->AddRect(pos, endPos, IM_COL32(72, 84, 110, 200));
            drawList->AddLine(ImVec2(splitX, pos.y), ImVec2(splitX, endPos.y), IM_COL32(56, 189, 248, 255), 2.5f);
            drawList->AddText(ImVec2(pos.x + 10.0f, pos.y + 8.0f), IM_COL32(255, 255, 255, 230), "ORIGINAL");
            drawList->AddText(ImVec2(endPos.x - 86.0f, pos.y + 8.0f), IM_COL32(56, 189, 248, 245), "PROCESSED");

            // Allow dragging directly on canvas to wipe
            ImGui::SetCursorScreenPos(pos);
            ImGui::InvisibleButton("##WipeDrag", fitted);
            if (ImGui::IsItemActive() && ImGui::IsMouseDragging(ImGuiMouseButton_Left)) {
                const float mouseX = ImGui::GetIO().MousePos.x;
                splitRatio_ = std::clamp((mouseX - pos.x) / fitted.x, 0.0f, 1.0f);
            }
        } else if (compareMode_ == CompareMode::SideBySide && canvasObserver_.originalSRV() != nullptr) {
            const float halfW = (areaSize.x - 36.0f) * 0.5f;
            const ImVec2 fitted = fitAspect(imgW, imgH, halfW, areaSize.y - 42.0f);
            const float topY = areaPos.y + (areaSize.y - fitted.y) * 0.5f;
            const float leftX = areaPos.x + 12.0f + (halfW - fitted.x) * 0.5f;
            const float rightX = areaPos.x + 24.0f + halfW + (halfW - fitted.x) * 0.5f;

            drawList->AddText(ImVec2(leftX, topY - 18.0f), IM_COL32(190, 198, 214, 255), "Original");
            drawList->AddImage(origTex, ImVec2(leftX, topY), ImVec2(leftX + fitted.x, topY + fitted.y));
            drawList->AddRect(ImVec2(leftX, topY), ImVec2(leftX + fitted.x, topY + fitted.y), IM_COL32(72, 84, 110, 200));

            drawList->AddText(ImVec2(rightX, topY - 18.0f), IM_COL32(56, 189, 248, 255), "Processed");
            drawList->AddImage(procTex, ImVec2(rightX, topY), ImVec2(rightX + fitted.x, topY + fitted.y));
            drawList->AddRect(ImVec2(rightX, topY), ImVec2(rightX + fitted.x, topY + fitted.y), IM_COL32(56, 189, 248, 200));
        }
    }
    ImGui::EndChild();

    if (compareMode_ == CompareMode::SplitWipe) {
        ImGui::SetNextItemWidth(-1.0f);
        ImGui::SliderFloat("##SplitWipeSlider", &splitRatio_, 0.0f, 1.0f, "Split Wipe: %.0f%%");
    }

    ImGui::Separator();
    ImGui::Text(
        "%dx%d px  |  Render: %.2f ms  |  Enhancement: %s",
        imgW,
        imgH,
        document_.lastRenderTimeMs(),
        document_.enhancementStrategy().getName().c_str());

    const std::string desc = document_.pipelineDescription();
    ImGui::TextColored(ImVec4(0.62f, 0.72f, 0.88f, 1.0f), "Pipeline: %s", desc.c_str());

    ImGui::EndChild();
}

void StudioApp::renderRightSidebar(float width, float height) {
    ImGui::BeginChild("RightSidebar", ImVec2(width, height), false);

    ImGui::BeginChild("EnhancementCard", ImVec2(0.0f, 148.0f), true, ImGuiWindowFlags_NoScrollbar);
    renderEnhancementSection();
    ImGui::EndChild();

    ImGui::Spacing();
    ImGui::BeginChild("ExportCard", ImVec2(0.0f, 175.0f), true, ImGuiWindowFlags_NoScrollbar);
    renderExportSection();
    ImGui::EndChild();

    ImGui::Spacing();
    ImGui::BeginChild("HistogramCard", ImVec2(0.0f, 165.0f), true, ImGuiWindowFlags_NoScrollbar);
    renderHistogramSection();
    ImGui::EndChild();

    ImGui::Spacing();
    ImGui::BeginChild("LogCard", ImVec2(0.0f, 0.0f), true);
    renderActivityLogSection();
    ImGui::EndChild();

    ImGui::EndChild();
}

void StudioApp::renderEnhancementSection() {
    ImGui::TextColored(ImVec4(0.55f, 0.78f, 1.0f, 1.0f), "ENHANCEMENT  [Strategy]");
    ImGui::Separator();

    struct Option {
        EnhancementType type;
        const char* label;
    };
    const Option options[] = {
        {EnhancementType::None, "None"},
        {EnhancementType::AutoLevels, "Auto-Levels"},
        {EnhancementType::Sharpen, "Sharpen (3x3)"},
        {EnhancementType::SobelEdge, "Sobel Edges"}
    };

    for (int i = 0; i < 4; ++i) {
        if (i == 1 || i == 3) {
            ImGui::SameLine(155.0f);
        }
        const bool active = (activeEnhancement_ == options[i].type);
        if (ImGui::RadioButton(options[i].label, active)) {
            activeEnhancement_ = options[i].type;
            document_.setEnhancementStrategy(StrategyFactory::createEnhancer(activeEnhancement_));
        }
    }

    ImGui::Spacing();
    ImGui::TextWrapped("%s", document_.enhancementStrategy().getDescription().c_str());
}

void StudioApp::renderExportSection() {
    ImGui::TextColored(ImVec4(0.55f, 0.78f, 1.0f, 1.0f), "EXPORT ENGINE  [Strategy + Factory]");
    ImGui::Separator();

    const char* formatNames[] = {"PNG (Lossless)", "BMP (24-bit)", "PPM (Binary P6)", "ASCII Art (.txt)"};
    int fmtIdx = static_cast<int>(activeExportFormat_);
    ImGui::SetNextItemWidth(-1.0f);
    if (ImGui::Combo("##ExportFormat", &fmtIdx, formatNames, 4)) {
        activeExportFormat_ = static_cast<ExportFormat>(fmtIdx);
        document_.setExportStrategy(StrategyFactory::createExporter(activeExportFormat_));
    }

    const auto& exporter = document_.exportStrategy();
    const std::string estSize = formatBytes(exporter.estimateFileSize(document_.processedImage()));
    ImGui::TextDisabled("Est. size: %s (.%s)", estSize.c_str(), exporter.getFileExtension().c_str());
    ImGui::TextWrapped("%s", exporter.getDescription().c_str());

    const float avail = ImGui::GetContentRegionAvail().x;
    const float previewBtnW = (activeExportFormat_ == ExportFormat::ASCII) ? 105.0f : 0.0f;
    const float exportBtnW = (previewBtnW > 0.0f) ? (avail - previewBtnW - 6.0f) : avail;

    ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.16f, 0.50f, 0.38f, 1.0f));
    if (ImGui::Button("Export Image...", ImVec2(exportBtnW, 0.0f))) {
        std::string savePath;
        if (FileDialog::saveFile(hwnd_, exporter.getFileExtension(), exporter.getFormatName(), savePath)) {
            std::string err;
            if (document_.exportCurrentImage(savePath, err)) {
                statusMessage_ = "Saved to " + savePath;
                statusIsError_ = false;
            } else {
                statusMessage_ = err;
                statusIsError_ = true;
            }
        }
    }
    ImGui::PopStyleColor();

    if (previewBtnW > 0.0f) {
        ImGui::SameLine();
        if (ImGui::Button("Preview ASCII", ImVec2(previewBtnW, 0.0f))) {
            asciiPreviewCache_ = AsciiArtExportStrategy::renderToString(document_.processedImage(), 88);
            showAsciiPreview_ = true;
        }
    }

    if (!statusMessage_.empty()) {
        const ImVec4 col = statusIsError_ ? ImVec4(1.0f, 0.42f, 0.42f, 1.0f) : ImVec4(0.38f, 0.88f, 0.62f, 1.0f);
        ImGui::TextColored(col, "%s", statusMessage_.c_str());
    }
}

void StudioApp::renderHistogramSection() {
    ImGui::TextColored(ImVec4(0.55f, 0.78f, 1.0f, 1.0f), "RGB HISTOGRAM  [Observer #2]");
    ImGui::Separator();

    const ImVec2 graphPos = ImGui::GetCursorScreenPos();
    const float graphW = ImGui::GetContentRegionAvail().x;
    const float graphH = 82.0f;
    ImDrawList* drawList = ImGui::GetWindowDrawList();

    drawList->AddRectFilled(graphPos, ImVec2(graphPos.x + graphW, graphPos.y + graphH), IM_COL32(16, 18, 24, 255), 4.0f);
    drawList->AddRect(graphPos, ImVec2(graphPos.x + graphW, graphPos.y + graphH), IM_COL32(48, 54, 70, 255), 4.0f);

    const auto drawChannel = [&](const std::array<float, 256>& bins, ImU32 fillCol, ImU32 lineCol) {
        const float stepX = graphW / 255.0f;
        for (int i = 0; i < 255; ++i) {
            const float x0 = graphPos.x + i * stepX;
            const float x1 = graphPos.x + (i + 1) * stepX;
            const float y0 = graphPos.y + graphH - bins[i] * (graphH - 6.0f) - 2.0f;
            const float y1 = graphPos.y + graphH - bins[i + 1] * (graphH - 6.0f) - 2.0f;
            drawList->AddQuadFilled(
                ImVec2(x0, graphPos.y + graphH - 2.0f),
                ImVec2(x0, y0),
                ImVec2(x1, y1),
                ImVec2(x1, graphPos.y + graphH - 2.0f),
                fillCol);
            drawList->AddLine(ImVec2(x0, y0), ImVec2(x1, y1), lineCol, 1.2f);
        }
    };

    drawChannel(histogramObserver_.lumaBins(), IM_COL32(200, 210, 230, 36), IM_COL32(220, 228, 242, 170));
    drawChannel(histogramObserver_.redBins(), IM_COL32(240, 72, 72, 48), IM_COL32(250, 96, 96, 220));
    drawChannel(histogramObserver_.greenBins(), IM_COL32(72, 215, 115, 48), IM_COL32(82, 230, 128, 220));
    drawChannel(histogramObserver_.blueBins(), IM_COL32(72, 148, 255, 48), IM_COL32(96, 170, 255, 220));

    ImGui::Dummy(ImVec2(graphW, graphH + 2.0f));
    ImGui::Text(
        "Mean RGB: %.0f / %.0f / %.0f   Luma: %.0f",
        histogramObserver_.meanRed(),
        histogramObserver_.meanGreen(),
        histogramObserver_.meanBlue(),
        histogramObserver_.meanLuma());
    ImGui::TextDisabled(
        "Shadows %.0f%%  |  Midtones %.0f%%  |  Highlights %.0f%%",
        histogramObserver_.shadowPct(),
        histogramObserver_.midtonePct(),
        histogramObserver_.highlightPct());
}

void StudioApp::renderActivityLogSection() {
    ImGui::TextColored(ImVec4(0.55f, 0.78f, 1.0f, 1.0f), "EVENT LOG  [Observer #3]");
    ImGui::SameLine();
    ImGui::TextDisabled("(%zu)", logObserver_.notificationCount());
    ImGui::SameLine(std::max(0.0f, ImGui::GetWindowContentRegionMax().x - 52.0f));
    if (ImGui::SmallButton("Clear")) {
        logObserver_.clear();
    }
    ImGui::Separator();

    ImGui::BeginChild("LogScrollArea", ImVec2(0.0f, 0.0f), false);
    const auto& entries = logObserver_.entries();
    for (auto it = entries.rbegin(); it != entries.rend(); ++it) {
        ImGui::TextDisabled("[%s]", it->timestamp.c_str());
        ImGui::SameLine();
        ImGui::TextColored(ImVec4(0.22f, 0.74f, 0.97f, 1.0f), "%s", documentEventTypeToString(it->type));
        ImGui::SameLine();
        ImGui::TextWrapped("%s (%.1f ms)", it->summary.c_str(), it->renderTimeMs);
    }
    ImGui::EndChild();
}

void StudioApp::renderPatternInspectorModal() {
    ImGui::OpenPopup("Design Pattern Architecture Inspector");
    ImGui::SetNextWindowSize(ImVec2(660.0f, 470.0f), ImGuiCond_Appearing);
    if (ImGui::BeginPopupModal("Design Pattern Architecture Inspector", &showPatternInspector_, ImGuiWindowFlags_NoCollapse)) {
        ImGui::TextWrapped("Live runtime inspection of the 4 Software Design Patterns powering PixelForge:");
        ImGui::Separator();

        ImGui::TextColored(ImVec4(0.22f, 0.74f, 0.97f, 1.0f), "1. DECORATOR PATTERN (IImageSource -> ImageFilterDecorator)");
        ImGui::TextWrapped("Problem solved: Avoids class explosion when combining and reordering filters at runtime.");
        ImGui::Text("Active layers: %zu", document_.layers().size());
        ImGui::TextWrapped("Live chain: %s", document_.pipelineDescription().c_str());
        ImGui::Spacing();

        ImGui::TextColored(ImVec4(0.22f, 0.74f, 0.97f, 1.0f), "2. FACTORY PATTERN (FilterFactory & StrategyFactory)");
        ImGui::TextWrapped("Problem solved: Decouples UI controls and presets from concrete filter/strategy classes.");
        ImGui::Text(
            "Registered catalog filters: %zu  |  Built-in presets: %zu",
            FilterFactory::getCatalog().size(),
            FilterFactory::getPresetNames().size());
        ImGui::Spacing();

        ImGui::TextColored(ImVec4(0.22f, 0.74f, 0.97f, 1.0f), "3. STRATEGY PATTERN (IEnhancementStrategy & IExportStrategy)");
        ImGui::TextWrapped("Problem solved: Swaps processing & export algorithms dynamically with zero if/else chains.");
        ImGui::Text("Active Enhancement: %s", document_.enhancementStrategy().getName().c_str());
        ImGui::Text("Active Exporter:    %s", document_.exportStrategy().getFormatName().c_str());
        ImGui::Spacing();

        ImGui::TextColored(ImVec4(0.22f, 0.74f, 0.97f, 1.0f), "4. OBSERVER PATTERN (ImageDocument -> IDocumentObserver)");
        ImGui::TextWrapped("Problem solved: Keeps domain image logic completely decoupled from DirectX 11, Histogram, and Logging UI.");
        ImGui::Text("Attached Observers: %zu", document_.observerCount());
        ImGui::BulletText("CanvasTextureObserver (GPU uploads: %zu)", canvasObserver_.uploadCount());
        ImGui::BulletText("HistogramObserver (histogram updates: %zu)", histogramObserver_.updateCount());
        ImGui::BulletText("ActivityLogObserver (notifications logged: %zu)", logObserver_.notificationCount());

        ImGui::Separator();
        if (ImGui::Button("Close", ImVec2(120.0f, 0.0f))) {
            showPatternInspector_ = false;
            ImGui::CloseCurrentPopup();
        }
        ImGui::EndPopup();
    }
}

void StudioApp::renderAsciiPreviewModal() {
    ImGui::OpenPopup("ASCII Art Export Preview");
    ImGui::SetNextWindowSize(ImVec2(760.0f, 540.0f), ImGuiCond_Appearing);
    if (ImGui::BeginPopupModal("ASCII Art Export Preview", &showAsciiPreview_, ImGuiWindowFlags_NoCollapse)) {
        if (ImGui::Button("Copy to Clipboard")) {
            ImGui::SetClipboardText(asciiPreviewCache_.c_str());
        }
        ImGui::SameLine();
        if (ImGui::Button("Close")) {
            showAsciiPreview_ = false;
            ImGui::CloseCurrentPopup();
        }
        ImGui::Separator();
        ImGui::BeginChild("AsciiScroll", ImVec2(0.0f, 0.0f), true, ImGuiWindowFlags_HorizontalScrollbar);
        if (monoFont_) {
            ImGui::PushFont(monoFont_);
        }
        ImGui::TextUnformatted(asciiPreviewCache_.c_str());
        if (monoFont_) {
            ImGui::PopFont();
        }
        ImGui::EndChild();
        ImGui::EndPopup();
    }
}

}  // namespace pixelforge
