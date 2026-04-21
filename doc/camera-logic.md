# Camera System Logic

## Overview

The grainbuds application uses **Daheng Galaxy GigE Vision** industrial cameras for dual-chain grain inspection. Each chain (LEFT / RIGHT) has its own camera, algorithm threads, and PLC communication, managed by a dedicated `ChainController` instance.

**SDK:** Galaxy GigE Vision SDK (`GxIAPI.h`, `DxImageProc.h`)  
**Camera Count:** 2 (LEFT chain camera UserID = `"L"`, RIGHT chain camera UserID = `"R"`)  
**Image Resolution:** 1280 × 960 (full frame), 1280 × 480 (valid processing area)  
**Pixel Format:** Bayer GB8 or Bayer RG8 (8-bit, converted to RGB via OpenCV)

---

## 1. Camera Lifecycle

```
GXInitLib()
    │
    ▼
initCamera()          ← Create discovery timer
    │
    ▼
findCamera()          ← Periodic scan via GXUpdateDeviceList()
    │
    ▼
resetCamera()         ← Match camera by UserID, prepare to open
    │
    ├── matchCamera()  ← Find device by UserID ("L" or "R"), extract MAC
    ├── CloseDevice()  ← Close any existing handle
    └── openDevice()   ← Open with exclusive access, configure, start capture
         │
         ├── Network tuning (packet size, delay)
         ├── Trigger configuration (hardware Line0 or software)
         ├── Exposure & gain setup
         ├── Register callbacks (frame ready, device offline)
         └── GXSendCommand(ACQUISITION_START)
              │
              ▼
         Frame capture loop (callback-driven)
              │
              ▼
         CloseDevice()
              │
              ├── GXSendCommand(ACQUISITION_STOP)
              ├── GXUnregisterCaptureCallback()
              └── GXCloseDevice()
```

### 1.1 SDK Initialization

`GXInitLib()` is called once per process, protected by a static mutex for thread safety (chaincontroller.cpp).

### 1.2 Camera Discovery

`initCamera()` creates a periodic timer (`_findCamTimer`):
- **Production mode:** 500 ms interval
- **Test mode:** 1000 ms interval

The timer triggers `findCamera()`, which calls `GXUpdateDeviceList()` to scan for attached cameras and invokes `resetCamera()` when devices are found.

### 1.3 Camera Matching

`matchCamera()` enumerates all devices via `GXGetAllDeviceBaseInfo()` and matches by the camera's UserID field:
- LEFT chain looks for UserID `"L"`
- RIGHT chain looks for UserID `"R"`

On match, the device index and MAC address are recorded for opening.

### 1.4 Device Open

`openDevice(int no_)` performs the following:

| Step | API Call | Value |
|------|----------|-------|
| Open | `GXOpenDevice()` | `GX_ACCESS_EXCLUSIVE`, index-based |
| Packet size | `GXSetInt(GX_INT_GEV_PACKETSIZE)` | 8192 (prod) / 1492 (test) |
| Packet delay | `GXSetInt(GX_INT_GEV_PACKETDELAY)` | 40000 (prod) / 0 (test) |
| Buffer count | `GXSetAcqusitionBufferNumber()` | 20 frame buffers |
| Trigger mode | `GXSetEnum(GX_ENUM_TRIGGER_MODE)` | `GX_TRIGGER_MODE_ON` |
| Trigger source | `GXSetEnum(GX_ENUM_TRIGGER_SOURCE)` | `GX_TRIGGER_SOURCE_LINE0` (hardware) |
| Exposure | `GXSetFloat(GX_FLOAT_EXPOSURE_TIME)` | From per-chain INI `leftExp` / `rightExp` |
| Gain | `GXSetFloat(GX_FLOAT_GAIN)` | From per-chain INI `leftGain` / `rightGain` |
| Bandwidth | `GXGetInt(GX_INT_ESTIMATED_BANDWIDTH)` | Monitor link speed |
| Offline callback | `GXRegisterDeviceOfflineCallback()` | `OnDeviceOfflineCallbackFun` |
| Frame callback | `GXRegisterCaptureCallback()` | `OnFrameCallbackFun` (device 0 only) |
| Start | `GXSendCommand(GX_COMMAND_ACQUISITION_START)` | — |

### 1.5 Device Close

`CloseDevice(int no_)`:
1. `GXSendCommand(GX_COMMAND_ACQUISITION_STOP)`
2. `GXUnregisterCaptureCallback()`
3. `GXCloseDevice()`

### 1.6 Device Reset

If a camera becomes unresponsive, `GXGigEResetDevice()` can be called for manufacturer-specific reconnect.

---

## 2. Trigger Modes

### 2.1 Hardware Trigger (Default)

```cpp
GXSetEnum(GX_ENUM_TRIGGER_SOURCE, GX_TRIGGER_SOURCE_LINE0)
```
External signal on Line0 triggers frame capture. This is the normal production mode — the PLC controls trigger timing.

### 2.2 Software Trigger

```cpp
GXSetEnum(GX_ENUM_TRIGGER_SOURCE, GX_TRIGGER_SOURCE_SOFTWARE)
```
Used for testing/calibration. A single trigger is issued via `GXSendCommand(GX_COMMAND_TRIGGER_SOFTWARE)`.

### 2.3 Trigger Count Validation

`handleTrigCntCalc()` verifies that exactly 2 frames arrive per cycle (`FRAME_CNT_EVERY_CYCLE = 2`):
- Frame count < 2 → lost frame alarm
- Frame count > 2 → extra frame alarm
- Consecutive miscount > `MAX_CONT_TRIG_ERR_CNT` (2) → `TRIG_ERR` alarm (code 246)

---

## 3. Frame Callback & Acquisition

### 3.1 Frame Callback

`OnFrameCallbackFun()` is a static C-style callback invoked by the Galaxy SDK on each captured frame:

```
OnFrameCallbackFun(GX_FRAME_CALLBACK_PARAM* pFrame)
    │
    ├── Increment _frontTrigCnt
    │
    ├── If pFrame->status == GX_FRAME_STATUS_SUCCESS
    │   └── emit newFrame(*pFrame)
    │
    └── If pFrame->status == GX_FRAME_STATUS_INCOMPLETE
        ├── Increment _faInpFrmCnt
        └── emit newFrame(*pFrame)    ← still emitted, marked incomplete
```

### 3.2 Frame Data Structure

```cpp
struct GX_FRAME_CALLBACK_PARAM {
    void*    pUserParam;     // User context (ChainController pointer)
    int32_t  status;         // GX_FRAME_STATUS_SUCCESS or INCOMPLETE
    void*    pImgBuf;        // Raw Bayer 8-bit image data
    int32_t  nImgSize;       // Total bytes
    int32_t  nWidth;         // 1280
    int32_t  nHeight;        // 960
    int32_t  nPixelFormat;   // GX_PIXEL_FORMAT_BAYER_GB8 or BAYER_RG8
    uint64_t nFrameID;       // Unique frame ID
    uint64_t nTimestamp;     // Host timestamp
    int32_t  nOffsetX;       // ROI X offset
    int32_t  nOffsetY;       // ROI Y offset
};
```

### 3.3 Device Offline Callback

`OnDeviceOfflineCallbackFun()` is triggered when the camera loses its GigE connection. It emits `handleCameraOffline(0)`, which signals `cameraOnlineChanged(false)` to the UI.

---

## 4. Image Processing Pipeline

### 4.1 handleNewImage() Flow

`handleNewImage()` is the main slot connected to the `newFrame` signal. It has two operating modes:

#### Exposure Adjustment Mode (`_setExpMode == true`)

1. Capture frame for brightness measurement
2. Convert Bayer → RGB via OpenCV
3. Measure brightness in 32×32 ROI at (`briXpoint`, `briYpoint`)
4. Adjust exposure/gain via `calcLightInternal()` and `setExpCamera()`

#### Normal Acquisition Mode

```
handleNewImage(GX_FRAME_CALLBACK_PARAM)
    │
    ├── 1. Copy raw Bayer frame buffer
    │      If status != SUCCESS → fill buffer with white (0xFF)
    │      Track _contInpFrameCnt for incomplete frames
    │
    ├── 2. Convert Bayer → RGB via OpenCV (in ChainController)
    │      Sets nPixelFormat = 0 to mark as already converted
    │
    ├── 3. Create FRAME_MSG structure:
    │      { type, nWidth, nHeight, nPixelFormat(=0), pImgBuf(RGB), time }
    │
    ├── 4. Alternate between AM and AC:
    │      if (_isMeetFLD)
    │          fm.type = ALGO_TYPE::AC  → emit callac(fm)
    │          append to _acImgList
    │      else
    │          fm.type = ALGO_TYPE::AM  → emit callam(fm)
    │          append to _amImgList
    │      toggle _isMeetFLD
    │
    └── 5. Emit newImage(SaveImageRequest) → ImageHandler thread
           ImageHandler saves to ramdisk (SP_GRAINBUDS_RAMDISK_PATH,
           default /mnt/ramdisk), optionally to local disk, then
           emits imageReady(QImage) → GrainBudsController::newFrame
           → MainWindow::handleShowImage
```

### 4.2 Bayer to RGB Conversion

Performed in `ChainController::handleNewImage()` using OpenCV, **before** the frame is dispatched to algorithm threads or the image handler:

```cpp
cv::Mat tmp(pframe.nHeight, pframe.nWidth, CV_8UC1, pRaw);
cv::Mat mat;
if (pframe.nPixelFormat == GX_PIXEL_FORMAT_BAYER_GB8)
    cv::cvtColor(tmp, mat, cv::COLOR_BayerGB2RGB);
else if (pframe.nPixelFormat == GX_PIXEL_FORMAT_BAYER_RG8)
    cv::cvtColor(tmp, mat, cv::COLOR_BayerRG2RGB);
else
    tmp.copyTo(mat);
pframe.nPixelFormat = 0; // mark as already converted RGB
```

All downstream consumers (algorithm threads, ImageHandler, UI) receive pre-converted RGB data.

### 4.3 Frame Alternation (Dual-Light Inspection)

Frames alternate between two light sources:
- **AM (Backlight):** Shadow/shape analysis for defect detection
- **AC (Frontlight):** Color/texture analysis

Each frame is routed to a separate algorithm thread. The toggle `_isMeetFLD` flips after every frame.

### 4.4 Algorithm Input

The `algoAdapter` receives `FRAME_MSG` and feeds it to the algorithm:

```cpp
// Image provided to algorithm
_am_u.w   = 1280;
_am_u.h   = 376;     // Valid processing height (not full 960)
_am_u.d   = 24;      // 24-bit RGB
_am_u.spp = 3;       // 3 samples per pixel (R, G, B)
```

### 4.5 Algorithm Result Handling

`getAlgoResult()` processes results from algorithm threads:
- Checks for light-off condition (`level == -4`)
- Checks for leftover material (`res.stat & 0x8`)
- Monitors brightness over rolling 50-frame average
- Dequeues processed frames from `_amImgList` / `_acImgList`
- Emits next queued frame to algorithm if available

---

## 5. Image Display in UI

The display pipeline goes through the `ImageHandler` (dedicated low-priority thread):

1. `ChainController::handleNewImage()` creates a `SaveImageRequest` with an owned copy of the RGB image data.
2. Emits `newImage(SaveImageRequest)` → `ImageHandler::handleImage()` on the worker thread.
3. `ImageHandler` saves images to ramdisk and optionally to local disk, then converts to `QImage` and emits `imageReady(CameraSource, QImage, ALGO_TYPE)`.
4. `GrainBudsController` forwards `imageReady` → `newFrame(CameraSource, QImage, ALGO_TYPE)` to MainWindow.
5. `MainWindow::handleShowImage()` picks the target label based on `ALGO_TYPE`:
   - `ALGO_TYPE::AM` → `imglbl_am` (backlight image label)
   - `ALGO_TYPE::AC` → `imglbl_ac` (frontlight image label)
6. Scales and displays via `QPixmap::fromImage()`.

Each `CameraPanel` has **two image labels**: `imglbl_ac` (frontlight) and `imglbl_am` (backlight), showing both lighting views simultaneously.

`cameraOnlineChanged(bool)` updates the camera status indicator (green = online, red = offline).

---

## 6. Camera Parameter Management

### 6.1 Exposure & Gain

| Parameter | INI Key | Range | Unit |
|-----------|---------|-------|------|
| Exposure Time | `leftExp` / `rightExp` | `amMinExp` (250) – `amMaxExp` (420) | μs (×100) |
| Master Gain | `leftGain` / `rightGain` | `amMinGain` (1) – `amMaxGain` (11) | dB |

Set via `GXSetFloat(GX_FLOAT_EXPOSURE_TIME)` and `GXSetFloat(GX_FLOAT_GAIN)`.

### 6.2 White Balance / Color Gain

Per-camera color channel gains stored in INI, managed by `GrainBudsSetting`:

| Camera 1 (Left) | Camera 2 (Right) | Channel |
|-----------------|------------------|---------|
| `c1gain_r` | `c2gain_r` | Red |
| `c1gain_g1` | `c2gain_g1` | Green 1 |
| `c1gain_g2` | `c2gain_g2` | Green 2 |
| `c1gain_b` | `c2gain_b` | Blue |
| `c1gain_BW` | `c2gain_BW` | Monochrome |

### 6.3 ROI (Region of Interest)

| Parameter | INI Key | Description |
|-----------|---------|-------------|
| X offset | `ROIX` | Horizontal offset |
| Y offset | `ROIY` | Vertical offset |

Image dimensions: 1280 × 960 full frame → 1280 × 480 valid height for algorithm processing.

### 6.4 Other Camera Settings

| Parameter | INI Key | Description |
|-----------|---------|-------------|
| Dark corner | `c1darkCorner`, `c2darkCorner` | Dark corner correction |
| Camera names | `camNames` | Display names |
| Camera offset count | `camOffsetCnt` | Frame offset count (11) |

---

## 7. Brightness Monitoring & Exposure Calibration

### 7.1 Brightness Measurement

`calcLightInternal()` measures brightness in a 32×32 pixel ROI:

```cpp
cv::Rect roi(briXpoint, briYpoint, 32, 32);
cv::Mat imgGray;
cvtColor(img, imgGray, COLOR_BGR2GRAY);
float brightness = cv::mean(imgGray(roi)).val[0];
```

### 7.2 Brightness Thresholds

| Threshold | INI Key | Default | Purpose |
|-----------|---------|---------|---------|
| AM max brightness | `amMaxBri` | 50 | Upper target for backlight calibration |
| AM min brightness | `amMinBri` | 46 | Lower target for backlight calibration |
| AC standard brightness | `standAcBri` | 240 | Frontlight target brightness |
| Light max brightness | `amLightMaxBri` | 80 | Runtime monitoring upper limit |
| Light min brightness | `amLightMinBri` | 20 | Runtime monitoring lower limit |
| Smoothing window | `briCalcCnt` | 50 | Number of frames for rolling average |
| ROI center X | `briXpoint` | 0 | Measurement region X |
| ROI center Y | `briYpoint` | 0 | Measurement region Y |

### 7.3 Exposure Calibration Flow

`startAdjustMode()` performs auto-calibration:

1. **AM (Backlight) Calibration:**
   - Open backlight source
   - Capture frames, measure brightness in 32×32 ROI
   - Iteratively adjust exposure/gain via `setExpCamera()` until brightness is within [amMinBri, amMaxBri]
   - Uses binary search approach on exposure/gain values

2. **AC (Frontlight) Calibration:**
   - Open frontlight source
   - Measure brightness, compare to standard (`standAcBri` = 240)
    - Calculate and persist chain-specific front/back coefficients for brightness compensation in algorithm preprocessing

`setExpCamera()` iteratively calls `GXSetFloat(GX_FLOAT_EXPOSURE_TIME)` and `GXSetFloat(GX_FLOAT_GAIN)`, checking bounds from INI.

---

## 8. Threading Model

```
Main Thread (Qt Event Loop)
├── MainWindow (UI display, status labels)
└── GrainBudsController (Coordinator, lives on main thread)
    │
    ├── ImageHandler ──────────── QThread (LowPriority)
    │   (shared: saves images, converts to QImage for display)
    │
    ├── ChainController[LEFT] ── QThread
    │   ├── algoAdapter [AC] ──── QThread (NormalPriority)
    │   ├── algoAdapter [AM] ──── QThread (NormalPriority)
    │   └── net_module [Modbus] ─ QThread (TimeCriticalPriority)
    │
    └── ChainController[RIGHT] ─ QThread
        ├── algoAdapter [AC] ──── QThread (NormalPriority)
        ├── algoAdapter [AM] ──── QThread (NormalPriority)
        └── net_module [Modbus] ─ QThread (TimeCriticalPriority)
```

- **Camera callbacks** (`OnFrameCallbackFun`, `OnDeviceOfflineCallbackFun`) are C-style callbacks from the SDK, which cross-thread emit Qt signals to the ChainController's event loop.
- **Frame processing** (`handleNewImage`) runs on the ChainController thread. Bayer→RGB conversion is performed here before dispatching.
- **Image persistence & display**: `SaveImageRequest` signals are sent to the shared `ImageHandler` thread, which saves to ramdisk/disk and emits display-ready `QImage` back to `GrainBudsController` → `MainWindow`.
- **Algorithm calls** are emitted as signals to algorithm adapter threads.
- **Queue management**: `_amImgList` and `_acImgList` hold frames awaiting processing; at most 2 frames in flight (one being processed, one queued).

---

## 9. Error Handling & Alarms

### 9.1 Alarm Codes

| Code | Enum | Description | Trigger Condition |
|------|------|-------------|-------------------|
| 0 | `NO_ALARM` | No alarm | — |
| 240 | `CAM_OFFLINE` | Camera disconnected | Device offline callback or no response |
| 241 | `AC_LIGHT_OFF` | Frontlight off | Algorithm returns level = −4 |
| 242 | `AM_LIGHT_OFF` | Backlight off | Algorithm returns level = −4 |
| 243 | `RES_MATE` | Leftover material detected | `res.stat & 0x8` for 3 consecutive frames |
| 244 | `QUALITY_UNUSUAL` | Defect rate too high | More than `contDefCnt` consecutive Second/Bad sticks; Best resets the counter |
| 245 | `INCOMP_FRAME` | Incomplete frame received | >2 consecutive `GX_FRAME_STATUS_INCOMPLETE` |
| 246 | `TRIG_ERR` | Trigger synchronization error | Wrong frame count per cycle |
| 247 | `LIGHT_ERR` | Brightness out of range | Average brightness > 80 or < 20 |

### 9.2 Incomplete Frame Handling

When `GX_FRAME_STATUS_INCOMPLETE` is received:
- Frame buffer is filled with white (0xFF) to prevent corrupt data in pipeline
- `_contInpFrameCnt` is incremented
- If consecutive incomplete frames exceed threshold → `INCOMP_FRAME` alarm

---

## 10. PLC Communication (Camera-Related)

### 10.1 Heartbeat

`writeHeartBeat()` writes status to the chain PLC via Modbus every ~150 ms:

| Bit | Meaning |
|-----|---------|
| b0 | Camera enabled |
| b1 | Heartbeat toggle (set to 1 each cycle) |
| b2 | PC offline flag |
| b3 | PC ready (1 only if not busy AND camera ready AND algo reset done) |
| b15–b8 | Alarm code (from `APP_ALARM_TYPE`) |

### 10.2 Trigger Synchronization

- PLC CMD register bit 4 = 1 → camera reset requested
- PLC trigger count is read to synchronize frame acquisition
- Camera writes result codes and alarm status back to PLC

---

## 11. Configuration Reference (grainbuds.ini)

### [General] Section — Camera-Related Keys

| Key | Default | Description |
|-----|---------|-------------|
| `leftExp` / `rightExp` | 1 | Initial exposure for left/right chain |
| `leftGain` / `rightGain` | 1 | Initial gain (dB) for left/right chain |
| `isAutoTrig` | false | false = hardware trigger, true = software trigger |
| `isStream` | false | Stream mode enabled |
| `briXpoint` | 0 | Brightness ROI center X |
| `briYpoint` | 0 | Brightness ROI center Y |
| `briCalcCnt` | 50 | Brightness smoothing window (frames) |
| `amLightMaxBri` | 80 | Runtime light max brightness |
| `amLightMinBri` | 20 | Runtime light min brightness |
| `standAcBri` | 240 | Standard AC (frontlight) brightness |
| `leftBackCoef` / `rightBackCoef` | 1 | Backlight brightness compensation coefficient for left/right chain AM algorithm |
| `leftFrontCoef` / `rightFrontCoef` | 1 | Frontlight brightness compensation coefficient for left/right chain AC algorithm |
| `camOffsetCnt` | 11 | Camera offset frame count |
| `isShowImg` | true | Show camera image in UI |
| `saveAllPic` | false | Save all captured images |
| `saveErrPicByTrig` | false | Save error images per trigger |
| `ramdiskPath` | /mnt/ramdisk | RAM disk path for temp images |
| `fakepic` | false | Use fake pictures (testing) |
| `faketest` | false | Fake test mode |

### [Camera] Section

| Key | Default | Description |
|-----|---------|-------------|
| `amMaxBri` | 50 | Max AM brightness target |
| `amMinBri` | 46 | Min AM brightness target |
| `amMaxExp` | 420 | Max AM exposure |
| `amMinExp` | 250 | Min AM exposure |
| `amMaxGain` | 11 | Max AM gain (dB) |
| `amMinGain` | 1 | Min AM gain (dB) |
| `ROIX` | 0 | ROI X offset |
| `ROIY` | 0 | ROI Y offset |
| `c1expo` / `c2expo` | 30 | Per-camera exposure |
| `c1gain_r` / `c2gain_r` | 33 | Red channel gain |
| `c1gain_g1` / `c2gain_g1` | — | Green1 channel gain |
| `c1gain_g2` / `c2gain_g2` | — | Green2 channel gain |
| `c1gain_b` / `c2gain_b` | — | Blue channel gain |
| `c1gain_BW` / `c2gain_BW` | — | Monochrome gain |
| `c1darkCorner` / `c2darkCorner` | — | Dark corner correction |

---

## 12. Key Constants

```cpp
#define Img_width    1280      // Full frame width
#define Img_height   960       // Full frame height
#define Valid_height  480      // Valid processing height
#define VALID_SIZE   (1280 * 480)       // Valid area in bytes (grayscale)
#define VALID_SIZE32 (1280 * 480 * 4)   // Valid area in bytes (32-bit)
#define SIZE         (1280 * 960)       // Full frame in bytes
#define SIZE32       (1280 * 960 * 4)   // Full frame in bytes (32-bit)
```

---

## 13. Key Source Files

| File | Camera Responsibility |
|------|----------------------|
| `chaincontroller.h/.cpp` | Camera lifecycle, frame capture, Bayer→RGB conversion, trigger control, exposure calibration, alarm management |
| `algoadapter.h/.cpp` | Algorithm invocation with pre-converted RGB frames |
| `imagehandler.h/.cpp` | Async image persistence (ramdisk + local disk) and QImage conversion for UI display |
| `grainbudssetting.h/.cpp` | Camera parameter persistence (INI read/write) |
| `grainbudscontroller.h/.cpp` | Creates and coordinates LEFT/RIGHT ChainControllers, owns shared ImageHandler |
| `mainwindow.h/.cpp` | Camera image display (two labels per panel: AM + AC), online status UI |
| `imagelabel.h/.cpp` | Camera image rendering widget |
| `gxView/GxIAPI.h` | Galaxy camera SDK API definitions |
| `gxView/DxImageProc.h` | Galaxy image processing definitions |
| `grainbuds.ini` | Camera configuration parameters |
