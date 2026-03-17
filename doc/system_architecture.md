# System Architecture Overview

This document describes the high-level architecture of the Qt-based Grainbuds inspection system.

## 1. System Overview

The Grainbuds system is an automated grain stick (棒) quality inspection system. It inspects sticks carried by **two independent chain machines** — a **Left Chain** and a **Right Chain** — and classifies each stick into quality levels, sending results back to the chain machine PLCs via Modbus TCP.

Each chain machine has its own camera and runs its own independent inspection pipeline. The two pipelines share a single MainWindow GUI for display and control.

### Physical Layout

```
┌──────────────────────────────────────────────────────────┐
│                    Inspection System                     │
│                                                          │
│   ┌─────────────────┐          ┌─────────────────┐      │
│   │   Left Chain     │          │   Right Chain    │      │
│   │   Machine (PLC)  │          │   Machine (PLC)  │      │
│   │                  │          │                  │      │
│   │  ┌────────────┐ │          │ ┌────────────┐  │      │
│   │  │  Camera L   │ │          │ │  Camera R   │ │      │
│   │  └────────────┘ │          │ └────────────┘  │      │
│   └────────┬────────┘          └────────┬────────┘      │
│            │                            │                │
│            ▼                            ▼                │
│   ┌─────────────────────────────────────────────┐       │
│   │          Grainbuds Application (Qt)          │       │
│   │   ┌──────────────┐  ┌──────────────┐        │       │
│   │   │ Controller L  │  │ Controller R  │        │       │
│   │   └──────────────┘  └──────────────┘        │       │
│   │              ┌──────────┐                    │       │
│   │              │MainWindow│                    │       │
│   │              └──────────┘                    │       │
│   └─────────────────────────────────────────────┘       │
└──────────────────────────────────────────────────────────┘
```

## 2. Dual-Chain Inspection Pipeline

Each chain machine passes sticks through its camera one by one. The camera captures **two images per stick** in alternating fashion:

| Image | Short Name | Lighting       | Algorithm      | Purpose                        |
|-------|------------|----------------|----------------|--------------------------------|
| 1     | **m** (AM) | Mono-color (backlight) | BLD (blda) | Backlight defect detection     |
| 2     | **c** (AC) | Color (frontlight)     | FLD (flda) | Frontlight defect detection    |

The two images alternate: every camera frame callback toggles between AM and AC via the `_isMeetFLD` flag in `GrainBudsController`.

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
              │  (FORNT_RESULT)      │
              │  → Chain Machine PLC │
              └─────────────────────┘
```

## 3. Algo Result Protocol

The algorithm returns a result code (0–6) that encodes **both quality and stick head direction**. The application does not need to determine the stick head direction — it is provided by the algorithm.

### Result Code Table

| Code | Quality      | Stick Head Direction |
|------|-------------|----------------------|
| **6** | Good         | Left                |
| **5** | Good         | Right               |
| **4** | Second Level | Left                |
| **3** | Second Level | Right               |
| **2** | Bad          | Left                |
| **1** | Bad          | Right               |
| **0** | No Stick     | N/A                 |

### Encoding Scheme

The code encodes two pieces of information:
- **Quality rank**: `(code - 1) / 2 + 1` for code > 0 → 1 (bad), 2 (second), 3 (good)
- **Direction**: even codes = head left, odd codes = head right (for code > 0)

### Result Combination Logic

When both the AM result and AC result are available for a stick (both `_amlvlList` and `_aclvlList` are non-empty), the controller combines them:

1. Take the first pending result from each list.
2. If either result indicates a camera/algo error (negative level), fall back to `SP_GRAINBUDS_DEFAULT_ALGO_LVL`.
3. Extract quality rank from each: rank 0 (no stick), 1 (bad), 2 (second), 3 (good).
4. Determine stick head direction from the non-zero result (both should agree).
5. Take the **worse quality** (lower rank). If one algo sees no stick but the other detects one, use the detected result.
6. Re-encode the combined quality rank + direction back into a 0–6 protocol code.
7. The final level is sent to the chain machine PLC via Modbus TCP.
8. The `stickLevel` signal updates the MainWindow statistics (good = level 5 or 6).

## 4. Software Architecture Layers

### 4.1 GUI Layer (MainWindow)
- **mainwindow.cpp / .h / .ui** — Single window with **two camera panels** (`CameraPanel _panels[2]`), one for Left and one for Right.
- Each `CameraPanel` holds UI widget pointers: image label (`imglbl`), position label, income/good/rate counters, message log, and reset button.
- Camera frames are displayed on the corresponding `imglbl` via `handleShowImage()`, converting raw Bayer data to RGB using OpenCV.
- Display modes: No image / Trigger image / Algo image / All algo images.

### 4.2 Controller Layer (GrainBudsController)
- One `GrainBudsController` instance per chain, each running on its own `QThread`.
- Constructed with `CameraSource` enum: `CAM_LEFT (0)` or `CAM_RIGHT (1)`.
- Owns two `algoAdapter` instances (`algo_ac` for FLD, `algo_am` for BLD), each on its own thread.
- Owns a `net_module` for Modbus TCP communication with the PLC.
- Manages image queues (`_amImgList`, `_acImgList`) and result queues (`_amlvlList`, `_aclvlList`).
- Handles camera initialization, trigger management, exposure adjustment, and alarm detection.

### 4.3 Adapter Layer
- **algoadapter.cpp / .h** — Wraps the algorithm libraries (FLD/BLD). Each adapter runs `callAlgo()` on its own thread and emits `resultReady` with a `GrainBudsResult`.
- **net_adapter/** — Network modules:
  - `net_modbus` — Modbus TCP client for PLC communication (send results, read commands, heartbeat).
  - `net_udp` — UDP for device discovery.
  - `net_ftpuploader` — FTP upload for saving images.

### 4.4 Algorithm / Core Layer
- **algo/** — Precompiled algorithm shared libraries (`libalgo.so`, `libkfs_bld.so`, `libkfs_fld.so`).
- `ALGO_TYPE::AM` (Mono-color / backlight) → BLD algorithm (`blda`)
- `ALGO_TYPE::AC` (Color / frontlight) → FLD algorithm (`flda`)
- Each algorithm processes a single frame and returns a `GrainBudsResult` containing: type, defect code, level, dimensions, and detailed feature results (`RES`).

### 4.5 Configuration & Utilities
- **grainbuds.ini** — Application settings (camera config, network, save options).
- **algo.ini** — Algorithm parameters.
- **venus_common/** — Shared utilities: singleton, AES encryption, global settings, object factory.
- **GrainBudsSetting** — Singleton that provides runtime access to all INI settings.

### 4.6 External Libraries
- **libs/log4qt/** — Logging framework.
- **gxView/** — Galaxy camera SDK headers (GxIAPI, DxImageProc).
- **OpenCV** — Image format conversion (Bayer → RGB/Grayscale).

## 5. Communication Protocols

| Interface             | Protocol      | Direction        | Purpose                                   |
|-----------------------|---------------|------------------|-------------------------------------------|
| Camera → App          | GX SDK (USB3) | Camera → Controller | Raw frame capture via hardware callback  |
| App → PLC (per chain) | Modbus TCP    | Bidirectional    | Send stick level results, read commands, heartbeat, alarms |
| App → FTP Server      | FTP           | App → Server     | Upload defect images for archival          |

## 6. Threading Model

```
┌─────────────────────────────────────────────────────────────┐
│  Main Thread (GUI)                                          │
│  └─ MainWindow                                              │
│      ├─ CameraPanel[LEFT]                                   │
│      └─ CameraPanel[RIGHT]                                  │
├─────────────────────────────────────────────────────────────┤
│  Controller Thread (Left)                                   │
│  └─ GrainBudsController(CAM_LEFT)                           │
│      ├─ Camera callback → handleNewImage                    │
│      ├─ Modbus TCP (net_module) → own thread                │
│      ├─ algo_am (BLD) → own thread                          │
│      └─ algo_ac (FLD) → own thread                          │
├─────────────────────────────────────────────────────────────┤
│  Controller Thread (Right)                                  │
│  └─ GrainBudsController(CAM_RIGHT)                          │
│      ├─ Camera callback → handleNewImage                    │
│      ├─ Modbus TCP (net_module) → own thread                │
│      ├─ algo_am (BLD) → own thread                          │
│      └─ algo_ac (FLD) → own thread                          │
├─────────────────────────────────────────────────────────────┤
│  Background Threads (shared)                                │
│  ├─ FTP Uploader                                            │
│  └─ UDP Discovery                                           │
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
| 244        | Quality unusual (continuous defects) |
| 245        | Incomplete frame       |
| 246        | Trigger error          |
| 247        | Light error (brightness out of range) |

## 9. Class Diagram

```mermaid
classDiagram
    class MainWindow {
        -CameraPanel _panels[2]
        +initController(panel, camSource)
        +handleShowImage(src, pFrame)
        +handleGetAlgoResult(src, result)
    }
    class CameraPanel {
        +CameraSource source
        +GrainBudsController* controller
        +QLabel* imglbl
        +int totalcnt
        +int goodcnt
    }
    class GrainBudsController {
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
    }
    class GrainBudsResult {
        +ALGO_TYPE type
        +int defect
        +int level
        +float length
        +float width
    }

    MainWindow "1" *-- "2" CameraPanel
    CameraPanel "1" --> "1" GrainBudsController
    GrainBudsController "1" *-- "2" algoAdapter : algo_am, algo_ac
    GrainBudsController "1" *-- "1" net_module : Modbus TCP
    algoAdapter ..> GrainBudsResult : emits resultReady
    GrainBudsController ..> GrainBudsResult : combines AM+AC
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
Controller.handleNewImage()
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
        ▼
Both results ready → combine: worse quality + direction → final level (0-6)
        │
        ├──► Modbus TCP → PLC (chain machine receives sorting command + head direction)
        ├──► MainWindow (update statistics: income, good, rate)
        ├──► FTP/HTTP (upload images and telemetry if configured)
        └──► Log (stick level + algo details)
```