# PixelForge — Complete Code Flow & Design Patterns Guide

This guide walks through **PixelForge** step by step from the moment you click a button to the moment new pixels appear on your screen—showing the **exact input, code executed, and resulting state in memory** at every stage.

---

## 1. Project Folder Map

```text
PixelForge/
├── CMakeLists.txt              # Compiles pixelforge_core (.lib), PixelForge.exe, PixelForgeTests.exe
├── build.bat                   # One-click MSVC 2022 + CMake release build script
├── assets/logo.png             # PixelForge hexagonal aperture logo
├── third_party/imgui/          # Dear ImGui v1.91.8 UI library (Win32 + DirectX 11 backends)
├── tests/test_patterns.cpp     # Headless unit tests for all 4 design patterns
├── docs/                       # Report PDF, Word submission links, Demo MP4, and this guide
├── build/                      # Compiled binaries (PixelForge.exe, PixelForgeTests.exe)
└── src/
    ├── main.cpp                # App entry point: Win32 window + DirectX 11 + Dear ImGui + 60 FPS loop
    ├── core/                   # Pixel, ImageBuffer, GdiPlusSession, ImageLoader
    ├── patterns/
    │   ├── decorator/          # IImageSource, BaseImageSource, ImageFilterDecorator, 10 ConcreteFilters
    │   ├── factory/            # FilterFactory, StrategyFactory
    │   ├── strategy/           # IEnhancementStrategy (4 kernels), IExportStrategy (4 codecs)
    │   └── observer/           # IDocumentObserver, DocumentEvent, ImageDocument (Subject)
    └── ui/                     # CanvasTextureObserver, HistogramObserver, ActivityLogObserver, StudioApp, FileDialog
```

### Architecture Split (Why `pixelforge_core` Is Separate)
- **`pixelforge_core` (`src/core/` + `src/patterns/`)** is pure C++17 + GDI+. It has **zero** DirectX 11 or Dear ImGui code.
- **`PixelForge.exe` (`src/main.cpp` + `src/ui/`)** links `pixelforge_core` and adds the visual UI + GPU rendering.
- **`PixelForgeTests.exe` (`tests/test_patterns.cpp`)** links *only* `pixelforge_core` to test all 4 patterns headlessly without opening a window.

---

## 2. End-to-End Flow Overview

```mermaid
flowchart LR
    UI["StudioApp (UI Click / Slider)"] --> Doc["ImageDocument (Subject)"]
    Doc --> Fac["1. Factory (FilterFactory / StrategyFactory)"]
    Fac --> Dec["2. Decorator Chain (Base -> Filters)"]
    Dec --> Str["3. Strategy (Enhancement / Export)"]
    Str --> Obs["4. Observer Broadcast (DocumentEvent)"]
    Obs --> O1["CanvasTextureObserver (DirectX 11 GPU)"]
    Obs --> O2["HistogramObserver (256-bin RGB)"]
    Obs --> O3["ActivityLogObserver (Event History)"]
    O1 --> Render["StudioApp::renderFrame()"]
    O2 --> Render
    O3 --> Render
```

---

## 3. Step-by-Step Trace (With Exact Inputs & Results)

Assume you loaded **Sunset Landscape** (`800×500`), where pixel `(100, 100)` is a warm sunset orange:
`RGB = (200, 100, 50)`.

Now you click **`Sepia`** in the Filter Catalog, and later click **`Sobel Edges`** in Enhancement Algorithm.

---

### Step 1 — Startup & Wiring (`src/main.cpp`)
- **Input:** User launches `PixelForge.exe`.
- **What executes:**
  1. Creates Win32 window + DirectX 11 device/swapchain (`CreateDeviceD3D`) + Dear ImGui context.
  2. Creates `ImageDocument document` (the brain) and the 3 concrete Observers:
     ```cpp
     document.attachObserver(&canvasObserver);
     document.attachObserver(&histogramObserver);
     document.attachObserver(&logObserver);
     ```
  3. Loads the default scene (`Sunset Landscape`) and enters the 60 FPS loop calling `studio.renderFrame()`.
- **Result:**
  - `document.observers_` holds 3 pointers: `[&canvasObserver, &histogramObserver, &logObserver]`.
  - `baseSource_` holds the unmodified `800×500` `ImageBuffer`.

---

### Step 2 — User Clicks `"Sepia"` (`src/ui/StudioApp.cpp` → `src/patterns/observer/ImageDocument.cpp`)
- **Input:** Mouse click on the `Sepia` tile in `StudioApp::renderFilterCatalog()`.
- **What executes:**
  ```cpp
  document_.addFilter(FilterType::Sepia);
  ```
  Inside `ImageDocument::addFilter`:
  1. Looks up `FilterFactory::getMetadata(FilterType::Sepia)` → retrieves `defaultParam = 80.0f`.
  2. Appends `{FilterType::Sepia, 80.0f, true}` to `layerSpecs_`.
  3. Calls `rebuildAndRender(DocumentEventType::FilterAdded, "Added filter: Sepia")`.
- **Result:**
  - `layerSpecs_` = `[ { type: FilterType::Sepia, param: 80.0f, enabled: true } ]`.
  - No pixels have changed yet.

---

### Step 3 — Factory Creates the Filter Object (`src/patterns/factory/FilterFactory.cpp`)
- **Problem solved:** `StudioApp` and `ImageDocument` should not know concrete class names (`SepiaDecorator`, `VignetteDecorator`, etc.) or duplicate slider ranges.
- **Input:** `FilterType::Sepia`, `current` (`baseSource_`), `80.0f`.
- **What executes:**
  ```cpp
  std::shared_ptr<IImageSource> current = baseSource_;
  for (const auto& spec : layerSpecs_) {
      auto decorator = FilterFactory::createFilter(spec.type, current, spec.param);
      decorator->setEnabled(spec.enabled);
      current = std::move(decorator);
  }
  pipelineHead_ = std::move(current);
  ```
  Inside `FilterFactory::createFilter`:
  ```cpp
  case FilterType::Sepia:
      return std::make_shared<SepiaDecorator>(std::move(source), param);
  ```
- **Result in RAM:**
  - A lightweight `SepiaDecorator` (~32 bytes—no image copy inside!) is allocated on the heap:
    ```text
    pipelineHead_ -> SepiaDecorator {
                         wrapped_ -> BaseImageSource (original 800x500 pixels)
                         param_   = 80.0f
                         enabled_ = true
                     }
    ```
  - Returned to `ImageDocument` as `std::shared_ptr<ImageFilterDecorator>` (abstract base type).
  - *(If you add a 2nd filter like `Vignette`, the next loop iteration wraps `VignetteDecorator` around `SepiaDecorator`.)*

---

### Step 4 — Decorator Chain Renders (`src/patterns/decorator/ImageFilterDecorator.h` & `ConcreteFilters.cpp`)
- **Problem solved:** Combining and reordering 10 filters in any order (`Brightness -> Invert` ≠ `Invert -> Brightness`) without creating thousands of subclasses.
- **Input:** `pipelineHead_->render()` called by `ImageDocument`.
- **What executes (The U-Turn Call Stack):**

```mermaid
sequenceDiagram
    participant Doc as ImageDocument
    participant Vig as VignetteDecorator
    participant Sep as SepiaDecorator
    participant Base as BaseImageSource

    Doc->>Vig: render()
    Vig->>Sep: wrapped_->render()
    Sep->>Base: wrapped_->render()
    Base-->>Sep: returns clone of original ImageBuffer
    Note over Sep: if (enabled_) applyEffect(img) -> Sepia math
    Sep-->>Vig: returns sepia ImageBuffer
    Note over Vig: if (enabled_) applyEffect(img) -> darken corners
    Vig-->>Doc: returns final decorated ImageBuffer
```

- **Why `if (enabled_)` is checked inside `ImageFilterDecorator::render()`:**
  - Lets users **mute** a layer temporarily without losing its slider setting or stack position.
  - Keeps `describe()` transparent (`"Sunset Landscape -> [Sepia OFF] -> Vignette(55)"`).
  - Allows any decorator to be tested standalone in `tests/test_patterns.cpp` (`gray->setEnabled(false)`).
- **Result:**
  - Pixel `(100, 100)` in the cloned `ImageBuffer` transforms from `(200, 100, 50)` → **`(172, 138, 101)`** (80% sepia blend).
  - `baseSource_` STILL holds `(200, 100, 50)` completely untouched (non-destructive!).

---

### Step 5 — Strategy Applies Algorithm or Exports (`src/patterns/strategy/`)
- **Problem solved:** Swapping whole post-processing algorithms or file export codecs at runtime without giant `if/else` or `switch` blocks in `ImageDocument`.
- **Input:** `cachedProcessed_` (the decorated `ImageBuffer` from Step 4).
- **What executes:**
  - **Enhancement Strategy:**
    ```cpp
    if (enhancementStrategy_ && !cachedProcessed_.empty()) {
        enhancementStrategy_->apply(cachedProcessed_);
    }
    ```
    When you click **`Sobel Edges`**, `StrategyFactory::createEnhancer(EnhancementType::SobelEdge)` plugs in `SobelEdgeStrategy`, and `apply()` computes the 2D gradient magnitude on every pixel.
  - **Export Strategy (when you click `Export Image...`):**
    ```cpp
    exportStrategy_->exportImage(cachedProcessed_, filePath, outError);
    ```
    Swaps seamlessly between `PngExportStrategy` (GDI+ PNG), `BmpExportStrategy` (24-bit raw BMP), `PpmExportStrategy` (binary P6 PPM), and `AsciiArtExportStrategy` (`.txt` character art).
- **Result:**
  - With `NoneEnhancementStrategy`: pixel `(100, 100)` stays `(172, 138, 101)`.
  - With `SobelEdgeStrategy`: flat sky becomes `(0, 0, 0)`, mountain edges become luminous cyan `(184, 240, 255)`.
  - With `BmpExportStrategy`: writes a valid 24-bit `.bmp` file starting with magic bytes `BM`.

---

### Step 6 — Observer Broadcasts & UI Draws (`src/patterns/observer/` → `src/ui/`)
- **Problem solved:** Keeps `ImageDocument` 100% decoupled from DirectX 11, Dear ImGui, and analytics panels so the core engine compiles and unit-tests headlessly.
- **Input:** `ImageDocument::notifyObservers(eventType, summary)` builds a `DocumentEvent`:
  ```text
  DocumentEvent {
      type                = DocumentEventType::FilterAdded
      summary             = "Added filter: Sepia"
      pipelineDescription = "Sunset Landscape -> Sepia(80)"
      enhancementName     = "None (Passthrough)"
      renderTimeMs        = 2.4
      originalImage       = &baseSource_->baseImage()
      processedImage      = &cachedProcessed_
  }
  ```
- **What executes:** Loops through `observers_` and calls `observer->onDocumentChanged(evt)` on each one.
- **Exact Result Produced by Each Observer:**

| Observer | File | What It Does on `onDocumentChanged` | Result Read by `StudioApp` |
| :--- | :--- | :--- | :--- |
| **1. `CanvasTextureObserver`** | `src/ui/CanvasTextureObserver.cpp` | Uploads RGBA bytes to DirectX 11 (`ID3D11Texture2D` via `UpdateSubresource`). | `processedSRV()` / `originalSRV()` drawn in Center Viewport (`Processed`, `Split Wipe`, `Side-by-Side`). |
| **2. `HistogramObserver`** | `src/ui/HistogramObserver.cpp` | Counts R, G, B, and Luminance bins (`0..255`) + Shadows/Midtones/Highlights %. | Smoothly morphed 256-bin RGB curves + 3-segment tonal bar in Right Sidebar. |
| **3. `ActivityLogObserver`** | `src/ui/ActivityLogObserver.cpp` | Stamps current `HH:MM:SS` time and pushes `ActivityLogEntry`. | Live color-coded event feed (`ADD`, `PARAM`, `REORDER`, `PRESET`, `STRATEGY`, `EXPORT`). |

- **On the very next frame (16 ms later):** `StudioApp::renderFrame()` reads all 3 observers and paints the updated studio screen!

---

## 4. Quick Pattern Summary Table

| Pattern | Files | One-Line Purpose | Concrete Result |
| :--- | :--- | :--- | :--- |
| **Decorator** | `src/patterns/decorator/` | Stacks multiple filters in order without modifying the original image. | `Base -> Sepia(80) -> Vignette(55)` produces a new `ImageBuffer` while preserving original pixels. |
| **Factory** | `src/patterns/factory/` | Centralizes creation & metadata so UI/Document never touch concrete classes. | Enum `FilterType::Sepia` → `shared_ptr<ImageFilterDecorator>`; `getCatalog()` populates all 10 UI buttons. |
| **Strategy** | `src/patterns/strategy/` | Swaps one algorithm or file codec at runtime with zero `if/else` in `ImageDocument`. | `apply()` transforms pixels (`AutoLevels`, `Sharpen`, `Sobel`); `exportImage()` writes `PNG`/`BMP`/`PPM`/`ASCII`. |
| **Observer** | `src/patterns/observer/` & `src/ui/` | Broadcasts finished image events to decoupled UI/test listeners. | 1 edit updates GPU texture, RGB histogram, and Event Log simultaneously (or `MockObserver` in unit tests). |

*(Note: **Singleton** was intentionally omitted so no pattern is forced—`ImageDocument` is owned cleanly in `main.cpp` and passed by reference, keeping unit tests isolated.)*
