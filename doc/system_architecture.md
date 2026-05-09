# System Architecture Overview

This document describes the high-level architecture of the Qt-based Grainbuds inspection system.

## 1. System Overview

The Grainbuds system is an automated grain stick (棒) quality inspection system. It consists of **3 physical machines** controlled by **3 independent PLCs**:

| Machine          | PLC            | Role                                                      |
|------------------|----------------|-----------------------------------------------------------|
| **BlindGrab**    | BlindGrab PLC  | Picks sticks and places them onto both chain conveyors    |
| **Left Chain**   | ChainLeft PLC  | Carries sticks past Camera L for inspection and sorting   |
| **Right Chain**  | ChainRight PLC | Carries sticks past Camera R for inspection and sorting   |

The application acts as **Modbus TCP master** to all 3 PLCs simultaneously (3 independent `QModbusTcpClient` instances). Algorithm inspection results are written to the **chain PLCs**. The **BlindGrab PLC** communication is bidirectional: the app writes process parameters on product type change, and a background worker continuously reads chain machine settings to detect changes — recording them to the `.spm` configuration file.

Each chain machine has its own camera and runs its own independent inspection pipeline. The two inspection pipelines share a single MainWindow GUI for display and control.

### Physical Layout

```
┌──────────────────────────────────────────────────────────────────────┐
│                         Inspection System                           │
│                                                                      │
│                    ┌─────────────────────┐                           │
│                    │   BlindGrab Machine  │                           │
│                    │       (PLC)          │                           │
│                    │  Picks sticks and    │                           │
│                    │  places on chains    │                           │
│                    └─────────┬────────────┘                           │
│                       ┌──────┴──────┐                                │
│                       ▼             ▼                                │
│   ┌─────────────────────┐    ┌─────────────────────┐                │
│   │   Left Chain         │    │   Right Chain        │                │
│   │   Machine (PLC)      │    │   Machine (PLC)      │                │
│   │                      │    │                      │                │
│   │  ┌────────────┐     │    │  ┌────────────┐     │                │
│   │  │  Camera L   │     │    │  │  Camera R   │     │                │
│   │  └────────────┘     │    │  └────────────┘     │                │
│   └──────────┬───────────┘    └──────────┬───────────┘                │
│              │                           │                           │
│              ▼                           ▼                           │
│   ┌──────────────────────────────────────────────────────┐          │
│   │             Grainbuds Application (Qt)                │          │
│   │                                                      │          │
│   │   ┌──────────────┐  ┌──────────────┐                │          │
│   │   │ Controller L  │  │ Controller R  │                │          │
│   │   │ → ChainLeft   │  │ → ChainRight  │                │          │
│   │   │   PLC         │  │   PLC         │                │          │
│   │   └──────────────┘  └──────────────┘                │          │
│   │                                                      │          │
│   │            ┌────────────────────┐                    │          │
│   │            │ BlindGrab Modbus   │                    │          │
│   │            │ (process params)   │                    │          │
│   │            └────────────────────┘                    │          │
│   │                                                      │          │
│   │              ┌──────────┐                            │          │
│   │              │MainWindow│                            │          │
│   │              └──────────┘                            │          │
│   └──────────────────────────────────────────────────────┘          │
└──────────────────────────────────────────────────────────────────────┘
```

## 2. Dual-Chain Inspection Pipeline

Each chain machine passes sticks through its camera one by one. The camera captures **two images per stick** in alternating fashion:

| Image | Short Name | Lighting       | Algorithm      | Purpose                        |
|-------|------------|----------------|----------------|--------------------------------|
| 1     | **m** (AM) | Mono-color (backlight) | BLD (blda) | Backlight defect detection     |
| 2     | **c** (AC) | Color (frontlight)     | FLD (flda) | Frontlight defect detection    |

The two images alternate: every camera frame callback toggles between AM and AC via the `_isMeetFLD` flag in `ChainController`.

### Per-Stick Processing Flow

```
                      Camera (GX API)
                           │
                           │ OnFrameCallbackFun (hardware callback)
                           ▼
                  ┌──────────────────┐
                  │  handleNewImage  │
                  │ (copy frame data)│
                  └────────┬─────────┘
                           │
              ┌────────────┴────────────┐
              │ _isMeetFLD toggle       │
              ▼                         ▼
     ┌────────────────┐       ┌────────────────┐
     │  AM (m) image   │       │  AC (c) image   │
     │  _amImgList     │       │  _acImgList     │
     └───────┬────────┘       └───────┬────────┘
             │ emit callam()          │ emit callac()
             ▼                        ▼
     ┌────────────────┐       ┌────────────────┐
     │  algo_am (BLD)  │       │  algo_ac (FLD)  │
     │  (own QThread)  │       │  (own QThread)  │
     └───────┬────────┘       └───────┬────────┘
             │ resultReady            │ resultReady
             ▼                        ▼
     ┌────────────────┐       ┌────────────────┐
     │  _amlvlList     │       │  _aclvlList     │
     └───────┬────────┘       └───────┬────────┘
             │                        │
             └───────────┬────────────┘
                         │ Both results available?
                         ▼
              ┌──────────────────────────┐
              │   Combine AM + AC        │
              │   worse quality wins     │
              │   + stick head direction │
              │   → final level (0-6)    │
              └─────────┬────────────────┘
                        │
                        ▼
              ┌─────────────────────┐
              │  Send via Modbus TCP │
              │  (WRITE_RESULT)      │
              │  → ChainLeft/Right   │
              │    PLC               │
              └─────────────────────┘
```

## 3. Algo Result Protocol

The algorithm returns a result code (0–6) that encodes **both quality and stick head direction**. The application does not need to determine the stick head direction — it is provided by the algorithm.

### Result Code Table

| Code | Quality      | Stick Head Direction |
|------|-------------|----------------------|
| **6** | Bad / 差档    | Left                |
| **5** | Bad / 差档    | Right               |
| **4** | Mid / 中档    | Left                |
| **3** | Mid / 中档    | Right               |
| **2** | Top / 最优    | Left                |
| **1** | Top / 最优    | Right               |
| **0** | No Stick     | N/A                 |

### Encoding Scheme

The code encodes two pieces of information:
- **Quality rank**: `(code - 1) / 2 + 1` for code > 0 → 1 (top/最优), 2 (mid/中档), 3 (bad/差档)
- **Direction**: even codes = head left, odd codes = head right (for code > 0)

### Result Combination Logic

When both the AM result and AC result are available for a stick (both `_amlvlList` and `_aclvlList` are non-empty), the controller combines them:

1. Take the first pending result from each list.
2. If either result indicates a camera/algo error (negative level), fall back to `SP_GRAINBUDS_DEFAULT_ALGO_LVL`.
3. Extract quality rank from each: rank 0 (no stick), 1 (top/最优), 2 (mid/中档), 3 (bad/差档).
4. Determine stick head direction from the non-zero result (both should agree).
5. Take the **worse quality** (higher rank). If one algo sees no stick but the other detects one, use the detected result.
6. Re-encode the combined quality rank + direction back into a 0–6 protocol code.
7. The final level is sent to the chain machine PLC via Modbus TCP.
8. The `stickLevel` signal updates the MainWindow statistics (qualified = levels 1–4; bad/差档 = levels 5–6).

## 4. Software Architecture Layers

### 4.1 GUI Layer (MainWindow)
- **mainwindow.cpp / .h / .ui** — Single window with **two camera panels** (`CameraPanel _panels[2]`), one for Left and one for Right.
- Each `CameraPanel` holds UI widget pointers: two image labels (`imglbl_ac` for frontlight, `imglbl_am` for backlight), position label, income/good/rate counters, message log, and reset button.
- MainWindow creates a single `GrainBudsController` (the "general") and connects to its `CameraSource`-tagged signals. It does **not** create controllers or threads directly.
- Camera frames are displayed on the corresponding image label via `handleShowImage()`, which receives pre-converted RGB `QImage` from `ImageHandler` through `GrainBudsController::newFrame`. The `ALGO_TYPE` determines which label is used: AM → `imglbl_am`, AC → `imglbl_ac`.

#### SettingsDialog
- **settingsdialog.cpp / .h / .ui** — Modal dialog opened from MainWindow for runtime configuration.
- **Image Save Mode**: Independent radio-button groups for Left and Right cameras, each with three options:

  | Mode | Enum | Behaviour |
  |------|------|-----------|
  | No Save | `ImageSave_None` | No images saved to local disk |
  | Defect Only | `ImageSave_DefectOnly` | Save only defect images (algo level not in {0, -2, -4}) |
  | Save All | `ImageSave_All` | Save every captured image |

  Mode changes emit `imageSaveModeLeftChanged` / `imageSaveModeRightChanged` signals, consumed by `ImageHandler` via `GrainBudsController`. The setting is runtime-only and defaults to `ImageSave_None` on startup.

- **License Info**: Displays current license status, expiry date, and remaining days (read from `LicenseManager`). Status is color-coded: green (valid / >90 days), orange (<90 days), red (expired / invalid).

### 4.2 General Controller (GrainBudsController)
- **grainbudscontroller.cpp / .h** — "General" coordinator that lives on the **main thread**.
- Creates and owns **two `ChainController` instances** (Left / Right), each on its own `QThread`.
- Creates and owns a shared **`ImageHandler`** on a low-priority thread. Both chains emit `newImage(SaveImageRequest)` to this handler, which saves images to ramdisk/local disk and emits display-ready `QImage` signals forwarded to MainWindow as `newFrame(CameraSource, QImage, ALGO_TYPE)`.
- Manages the **BlindGrab PLC** via a dedicated `net_module` (Modbus TCP). Writes process parameters on product type change; polls running status and chain machine settings every 1 second (combined in a single timer, started only after PLC connects) to detect external PLC changes. Changes are recorded to the `.spm` file.
- **Bridges chain ↔ MainWindow**: forwards each `ChainController` signal (e.g. `newMessage`, `stickLevel`, `plcOnlineChanged`) to MainWindow by re-emitting with a `CameraSource` tag.
- Broadcasts `algoInit` signal down to both chains when the product type changes.
- Exposes `chainController(CameraSource)` for direct access to a chain (e.g. for `setTriggerHW`).

### 4.3 Chain Controller (ChainController)
- **chaincontroller.cpp / .h** — One instance per chain, running on its own `QThread`.
- Constructed with `CameraSource` enum: `CAM_LEFT (0)` or `CAM_RIGHT (1)`.
- Owns two `algoAdapter` instances (`algo_ac` for FLD, `algo_am` for BLD), each on its own thread.
- Owns a `net_module` for Modbus TCP communication with **its chain PLC** (ChainLeft or ChainRight). Selects the correct PLC IP/port based on its `CameraSource`. Algorithm results, heartbeat, and alarms are sent to the chain PLC.
- Manages image queues (`_amImgList`, `_acImgList`) and result queues (`_amlvlList`, `_aclvlList`).
- Handles camera initialization, trigger management, exposure adjustment, and alarm detection.
- Has **no knowledge of BlindGrab** — that concern is entirely in `GrainBudsController`.

### 4.4 Adapter Layer
- **algoadapter.cpp / .h** — Wraps the algorithm libraries (FLD/BLD). Each adapter runs `callAlgo()` on its own thread and emits `resultReady` with a `GrainBudsResult`.
- **net_adapter/** — Network modules:
  - `net_modbus` — Modbus TCP client for PLC communication. **3 instances** are created (one per PLC):
    - **ChainLeft**: owned by `ChainController(CAM_LEFT)` — sends algo results, heartbeat, alarms; reads commands from ChainLeft PLC.
    - **ChainRight**: owned by `ChainController(CAM_RIGHT)` — sends algo results, heartbeat, alarms; reads commands from ChainRight PLC.
    - **BlindGrab**: owned by `GrainBudsController` (the general) — writes process parameters on product type change; reads running status and chain machine settings every 1 second to detect PLC-side changes.

### 4.5 Algorithm / Core Layer
- **algo/** — Precompiled algorithm shared libraries (`libalgo.so`, `libkfs_bld.so`, `libkfs_fld.so`).
- `ALGO_TYPE::AM` (Mono-color / backlight) → BLD algorithm (`blda`)
- `ALGO_TYPE::AC` (Color / frontlight) → FLD algorithm (`flda`)
- Each algorithm processes a single frame and returns a `GrainBudsResult` containing: type, defect code, level, dimensions, and detailed feature results (`RES`).

### 4.6 License System
- See [Feature 2: License System](feature2-license-system.md) for detailed design.
- **LicenseManager** — validates license codes (SHA-256, machine-id-short binding), tracks expiry via `grainbuds.ini`.
- **LicenseDialog** — non-closable activation window shown when no valid license exists.
- **LicenseTimeGuard** — background worker that detects system clock tampering via timestamped runtime files (`.sp_calib.dat` plus recovery copy `.sp_calib.dat.tmp`), with startup recovery choosing the newest valid reasonable record.

### 4.7 Configuration & Utilities
- **grainbuds.ini** — Application settings (camera config, network, save options).
- **algo.ini** — Algorithm parameters.
- **`.spm` file** — Product type configuration package (a zip archive with `.spm` extension, containing a JSON file). Each entry defines a product type name, algo parameters, and chain machine settings (e.g. slaveAddr, contDefCnt, camOffsetCnt). The BlindGrab background worker updates this file when it detects PLC-side setting changes. See [Feature 1: AlgoType Combobox](feature1-algotype-combobox.md) for full `.spm` format and loading logic.
- **venus_common/** — Shared utilities: singleton, AES encryption, global settings, object factory.
- **GrainBudsSetting** — Singleton that provides runtime access to all INI settings.

### 4.8 External Libraries
- **libs/log4qt/** — Log4Qt logging framework (Qt port of Apache Log4j). Provides hierarchical loggers, multiple appender targets (console, file, rolling file), and configurable log levels. Used throughout the application for structured logging.
- **gxView/** — Galaxy camera SDK headers (GxIAPI, DxImageProc).
- **OpenCV** — Image format conversion (Bayer → RGB/Grayscale).

## 5. Communication Protocols

| Interface                  | Protocol      | Direction        | Purpose                                   |
|----------------------------|---------------|------------------|-------------------------------------------|
| Camera → App               | GX SDK (USB3) | Camera → Controller | Raw frame capture via hardware callback  |
| App ↔ ChainLeft PLC       | Modbus TCP    | Bidirectional    | Send algo results, heartbeat, alarms; read commands |
| App ↔ ChainRight PLC      | Modbus TCP    | Bidirectional    | Send algo results, heartbeat, alarms; read commands |
| App ↔ BlindGrab PLC       | Modbus TCP    | Bidirectional    | Write process params on product change; read status & chain machine settings (1s poll) |

All 3 Modbus connections are independent master instances with their own `QModbusTcpClient`, IP, port, and slave address.

## 6. Threading Model

```
┌─────────────────────────────────────────────────────────────┐
│  Main Thread (GUI)                                          │
│  └─ MainWindow                                              │
│      ├─ CameraPanel[LEFT]  (UI only, no controller)         │
│      ├─ CameraPanel[RIGHT] (UI only, no controller)         │
│      └─ GrainBudsController ("general", lives on main thread)│
│          ├─ ImageHandler → own thread (LowPriority)          │
│          │   └─ Save images, convert to QImage for display   │
│          ├─ BlindGrab net_module → own thread                │
│          │   └─ Write params / Read status+settings (1s poll)│
│          ├─ owns ChainController[LEFT]  → chain thread       │
│          └─ owns ChainController[RIGHT] → chain thread       │
├─────────────────────────────────────────────────────────────┤
│  Chain Thread (Left)                                        │
│  └─ ChainController(CAM_LEFT)                               │
│      ├─ Camera callback → handleNewImage (Bayer→RGB here)   │
│      ├─ Modbus TCP ChainLeft (net_module) → own thread      │
│      ├─ algo_am (BLD) → own thread                          │
│      └─ algo_ac (FLD) → own thread                          │
├─────────────────────────────────────────────────────────────┤
│  Chain Thread (Right)                                       │
│  └─ ChainController(CAM_RIGHT)                              │
│      ├─ Camera callback → handleNewImage (Bayer→RGB here)   │
│      ├─ Modbus TCP ChainRight (net_module) → own thread     │
│      ├─ algo_am (BLD) → own thread                          │
│      └─ algo_ac (FLD) → own thread                          │
└─────────────────────────────────────────────────────────────┘
```

## 7. Image Specifications

| Property        | Value                  |
|-----------------|------------------------|
| Width           | 1280 pixels            |
| Height          | 960 pixels (full) / 480 pixels (valid region) |
| Valid size      | 1280 × 480 = 614,400 pixels |
| Pixel format    | Bayer GB8 or Bayer RG8 (raw), converted to RGB/Grayscale |

## 8. Alarm System

The controller monitors for anomalies and sends alarm codes to the PLC via Modbus:

| Alarm Code | Meaning                |
|------------|------------------------|
| 240        | Camera offline         |
| 241        | AC (color) light off   |
| 242        | AM (mono) light off    |
| 243        | Residual material      |
| 244        | Quality unusual (consecutive Mid/Bad results; Top resets) |
| 245        | Incomplete frame       |
| 246        | Trigger error          |
| 247        | Light error (brightness out of range) |

## 9. Class Diagram

```mermaid
classDiagram
    class MainWindow {
        -GrainBudsController* _controller
        -CameraPanel _panels[2]
        +initController()
        +handleShowImage(src, image, type)
        +handleGetAlgoResult(src, result)
    }
    class CameraPanel {
        +CameraSource source
        +QLabel* imglbl_ac
        +QLabel* imglbl_am
        +int totalcnt
        +int goodcnt
    }
    class GrainBudsController {
        -ChainController* _chains[2]
        -QThread* _chainThreads[2]
        -net_module* _netBlindGrab
        -ImageHandler* _imageHandler
        +init()
        +resetStatus()
        +sendBlindGrabParam(data)
        +chainController(src) ChainController*
    }
    class ChainController {
        -CameraSource _cameraSource
        -algoAdapter* algo_ac
        -algoAdapter* algo_am
        -net_module* _netModbus
        -QList~FRAME_MSG~ _amImgList
        -QList~FRAME_MSG~ _acImgList
        -QList~GrainBudsResult~ _amlvlList
        -QList~GrainBudsResult~ _aclvlList
        +init()
        +handleNewImage(pFrame)
        +getAlgoResult(result)
        +resetStatus()
    }
    class algoAdapter {
        -ALGO_TYPE _algoType
        -CameraSource _cameraSource
        -FLDA::flda* _ac
        -BLDA::blda* _am
        +callAlgo(frameMsg)
        +init()
    }
    class net_module {
        +execute(net_parameter)
        +PLC_TARGET target
    }
    class GrainBudsResult {
        +ALGO_TYPE type
        +int defect
        +int level
        +float length
        +float width
    }

    MainWindow "1" *-- "1" GrainBudsController : _controller
    MainWindow "1" *-- "2" CameraPanel : UI panels
    GrainBudsController "1" *-- "2" ChainController : _chains[LEFT, RIGHT]
    GrainBudsController "1" *-- "1" net_module : BlindGrab PLC (Modbus TCP)
    ChainController "1" *-- "2" algoAdapter : algo_am, algo_ac
    ChainController "1" *-- "1" net_module : Chain PLC (Modbus TCP)
    algoAdapter ..> GrainBudsResult : emits resultReady
    ChainController ..> GrainBudsResult : combines AM+AC
```

## 10. Full Data Flow Summary

```
Stick enters Left/Right Chain Machine
        │
        ▼
Camera captures frame (hardware trigger from PLC)
        │
        ▼ OnFrameCallbackFun → newFrame signal
        │
ChainController.handleNewImage()
        │
        ├──► Bayer → RGB conversion (OpenCV, in ChainController)
        │
        ├──► Frame 1 (m/AM): mono-color image → _amImgList → algo_am (BLD thread)
        │                                                        │
        │                                                        ▼
        │                                                   GrainBudsResult(AM)
        │                                                        │
        │                                                   _amlvlList.append()
        │
        ├──► Frame 2 (c/AC): color image → _acImgList → algo_ac (FLD thread)
        │                                                        │
        │                                                        ▼
        │                                                   GrainBudsResult(AC)
        │                                                        │
        │                                                   _aclvlList.append()
        │
        ├──► emit newImage(SaveImageRequest) → ImageHandler (LowPriority thread)
        │       → save to ramdisk / local disk
        │       → emit imageReady(QImage) → GrainBudsController → MainWindow
        │
        ▼
Both results ready → combine: worse quality + direction → final level (0-6)
        │
        ├──► Modbus TCP → ChainLeft/ChainRight PLC (sorting command + head direction)
        ├──► ChainController emits stickLevel → GrainBudsController forwards → MainWindow (update statistics)
        └──► Log (stick level + algo details)

BlindGrab data flow (parallel, independent):

1. User changes product type via combobox:
   MainWindow → GrainBudsController.sendBlindGrabParam()
   GrainBudsController ──► BlindGrab PLC writes chain machine settings (slaveAddr, contDefCnt, camOffsetCnt)

2. Background worker (10-second polling, in GrainBudsController):
   App reads chain machine settings from BlindGrab PLC
   If values differ from current .spm entry:
     - If values match a different known product type → switch combobox (triggers full product switch)
     - If values don't match any known type → update current entry in .spm and save
```