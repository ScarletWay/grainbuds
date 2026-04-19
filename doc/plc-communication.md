# GrainBuds PLC Communication Protocol

## Overview

The GrainBuds application communicates with **3 PLCs** via **Modbus TCP**, acting as the Modbus master for each connection. The system uses Qt's `QModbusTcpClient` to maintain 3 independent Modbus master instances:

| PLC Instance   | Physical Unit      | Primary Data Direction                   |
|----------------|--------------------|------------------------------------------|
| **ChainLeft**  | Left chain machine | App → PLC: algo results, heartbeat, alarms. |
| **ChainRight** | Right chain machine| App → PLC: algo results, heartbeat, alarms. |
| **BlindGrab**  | Blind grab machine | App → PLC: process parameters. PLC → App: feed/grab counts. |

The BlindGrab machine places sticks onto both the Left and Right chains. The chain PLCs receive stick quality inspection results, while the BlindGrab PLC receives process parameters from the application.

---

## 1. Connection Configuration

All 3 PLC connections are configured in `grainbuds.ini`:

### ChainLeft PLC

| Parameter  | Key              | Default Value    |
|------------|------------------|------------------|
| PLC IP     | `chainLeftPlcIp`    | `0.0.0.0`    |
| PLC Port   | `chainLeftPlcPort`  | `502`            |
| Slave Addr | (hardcoded)      | `2`              |
| Timeout    | (hardcoded)      | `100 ms`         |
| Retries    | (hardcoded)      | `0`              |

### ChainRight PLC

| Parameter  | Key              | Default Value    |
|------------|------------------|------------------|
| PLC IP     | `chainRightPlcIp`   | `0.0.0.0`    |
| PLC Port   | `chainRightPlcPort` | `502`            |
| Slave Addr | (hardcoded)      | `3`              |
| Timeout    | (hardcoded)      | `100 ms`         |
| Retries    | (hardcoded)      | `0`              |

### BlindGrab PLC

| Parameter  | Key              | Default Value    |
|------------|------------------|------------------|
| PLC IP     | `blindGrabIp`    | `0.0.0.0`    |
| PLC Port   | `blindGrabPort`  | `502`            |
| Slave Addr | (hardcoded)      | `1`              |
| Timeout    | (hardcoded)      | `100 ms`         |
| Retries    | (hardcoded)      | `0`              |

Settings are read via `GrainBudsSetting` singleton.

### Connection Establishment (per PLC)

Each of the 3 Modbus master instances follows the same connection lifecycle:

1. On startup, each `ChainController` creates its own `net_module(MODBUS)` instance with the PLC IP and port from INI and a hardcoded slave address (Left=2, Right=3). The `GrainBudsController` creates the BlindGrab instance with slave address 1.
2. `net_Modbus::initObject()` creates a `QModbusTcpClient`, configures it with the PLC's IP/port, and starts a **500ms reconnect timer** that calls `connectToServer()`.
3. On successful connection (`ConnectedState`), the reconnect timer stops and a `connectState(true)` signal is emitted.
6. The controller's `plcConnectState(true)` handler starts the **150ms polling timer** (`_getCmdTimer`).

---

## 2. Register Address Map

Defined in `net_parameter.h` as `enum REG_ADDR`.

### 2.1 Chain PLC Registers (ChainLeft & ChainRight)

Both chain PLCs use the same register layout. Each chain controller talks to its own PLC independently.

| Register Name       | Address       | R/W    | Data Type         | Description                          |
|---------------------|---------------|--------|-------------------|--------------------------------------|
| `STATUS_REG`        | 0x18 (24)     | Read   | Holding Register  | Chain machine status (16-bit). b[0] = `1` means the chain machine has finished resetting. |
| `CMD_REG`           | 67            | R/W    | Holding Register  | Camera command word from PLC. b[4] = `1` means the application needs to reset the controller status. |
| `RESULT_REG`        | 68            | Write  | Holding Register  | Stick quality result (16-bit)        |
| `AC_LIGHT_REG`      | 995           | Write  | Coil              | Normal (AC) light control: `1`=ON, `0`=OFF |
| `AM_LIGHT_REG`      | 996           | Write  | Coil              | Backlight (AM) control: `1`=ON, `0`=OFF |
| `HEARTBEAT_REG`     | 1073          | Write  | Coil (×3)         | Heartbeat & app-ready status (3 coils) |
| `RESET_REG`         | 1076          | Write  | Coil              | Reset complete acknowledgment: writes `0` after app finishes reset |
| `EXP_MODE_STAT_REG` | 1077          | Write  | Coil (×3)         | Exposure mode status (3 bits)        |
| `ALARM_REG`         | 1080          | Write  | Coil (×8)         | Camera alarm flags (8 bits from alarm byte) |
| `FEED_MSG_REG`      | 0x4010 (16400)| Read   | Holding Register (×24) | Feeding message data            |
| `TRIG_REG`          | 0x402D (16429)| Read   | Holding Register (×2)  | PLC trigger beat count (32-bit) |
| `DEV_SN_REG`        | 0x9C40 (40000)| Read   | Holding Register  | Device serial number                 |
| `DEV_TYPE_REG`      | 0x9C50 (40016)| Read   | Holding Register  | Device type                          |
| `DEV_IP_REG`        | 0x9C70 (40048)| Read   | Holding Register  | Device IP address                    |
| `DEV_FIRM_REG`      | 0x9C7D (40061)| Read   | Holding Register (×2)  | PLC firmware version (32-bit)   |

### 2.2 BlindGrab PLC Registers

The BlindGrab PLC register range stores process parameters for the grab machine.

| Register Name          | Address Range       | R/W   | Data Type         | Description                          |
|------------------------|---------------------|-------|-------------------|--------------------------------------|
| `BLINDGRAB_STATUS_REG` | 0x0005              | Read  | Holding Register (1 reg) | BlindGrab running status. Bits [3:0] encode the machine state: 0=Standby, 1=Homing, 2=Run, 3=Stopping, 4=Error. The algo type combobox is only enabled when state is 0 (Standby). |
| `BLINDGRAB_PRODUCT_TYPE_REG` | 0x8009 – 0x8010 | R/W  | Holding Registers (×8) | Product type name (16 bytes, null-padded UTF-8). Read on connect to check if PLC product matches current selection; written when they differ. |

#### BlindGrab Process Parameter Registers (detailed)

The process parameters are split across multiple non-contiguous register blocks. Gap registers between defined fields are **not readable/writable** and must be skipped.

| Group | Description | Addr (hex) | Addr (dec) | Size | Registers | Content |
|-------|-------------|------------|------------|------|-----------|---------|
| **LTRAN_A** | 左中间传送 (regs +0 to +4) | 0x4030–0x4034 | 16432–16436 | 5 regs (10 bytes) | `D_TRAN_A_PK_POS`, `D_TRAN_B_PK_POS`, `D_TRAN_A_PKWAIT_POS`, `D_TRAN_B_PKWAIT_POS`, `D_TRAN_PACK` | Transfer A/B pick positions, chain wait positions, grab rate thresholds |
| **LTRAN_B** | 左中间传送 (reg +7) | 0x4037 | 16439 | 1 reg (2 bytes) | `D_TRAN_SHORT_TIME` | Short time parameter |
| **RTRAN_A** | 右中间传送 (regs +0 to +4) | 0x4080–0x4084 | 16512–16516 | 5 regs (10 bytes) | `D_TRAN_A_PK_POS`, `D_TRAN_B_PK_POS`, `D_TRAN_A_PKWAIT_POS`, `D_TRAN_B_PKWAIT_POS`, `D_TRAN_PACK` | Transfer A/B pick positions, chain wait positions, grab rate thresholds |
| **RTRAN_B** | 右中间传送 (reg +7) | 0x4087 | 16519 | 1 reg (2 bytes) | `D_TRAN_SHORT_TIME` | Short time parameter |
| **PLA** | 左包装 (Pack Left) | 0x40B0–0x40B1 | 16560–16561 | 2 regs (4 bytes) | `D_PACK_THICK`, `D_PACK_NUM` | Pack thickness, pack count |
| **PRA** | 右包装 (Pack Right) | 0x40D0–0x40D1 | 16592–16593 | 2 regs (4 bytes) | `D_PACK_THICK`, `D_PACK_NUM` | Pack thickness, pack count |
| **SPL** | 左小包装 (Small Pack Left) | 0x40F0–0x40F3 | 16624–16627 | 4 regs (8 bytes) | `D_SPACK_PK_POS`, `D_SPACK_PD_POS`, `D_SPACK_THICK`, `D_SPACK_NUM` | Small pack pick/put positions, thickness, count |
| **SPR** | 右小包装 (Small Pack Right) | 0x40F8–0x40FB | 16632–16635 | 4 regs (8 bytes) | `D_SPACK_PK_POS`, `D_SPACK_PD_POS`, `D_SPACK_THICK`, `D_SPACK_NUM` | Small pack pick/put positions, thickness, count |
| **BG** | 盲抓参数 | 0x8001–0x8007 | 32769–32775 | 7 regs (14 bytes) | `M_BGA_LEFT_POS`, `M_BGA_RIGHT_POS`, `M_BGB_LEFT_POS`, `M_BGB_RIGHT_POS`, `M_BG_PICK_TIMES`, `M_BG_WIND_TIME`, `M_BG_OFFSET_POS` | A/B left/right positions (0.1mm), pick times, wind time, offset distance |

> **Note:** LTRAN and RTRAN each have a 2-register gap (offsets +5, +6) between `D_TRAN_PACK` (+4) and `D_TRAN_SHORT_TIME` (+7). These gap registers are not accessible and must be stored/transmitted as separate blocks.

---

## 3. Stick Quality Result Protocol

Written to `RESULT_REG` (address 68). The result is a single 16-bit holding register:

### Register Bit Layout

| Bits    | Field          | Description                                    |
|---------|----------------|------------------------------------------------|
| b[15]   | New Result     | `1` = new result available (新结果)              |
| b[14:12]| Result Count   | Number of camera results, fixed to `1`         |
| b[11:0] | Camera Result  | 12-bit camera quality result (see table below) |

### Camera Result Encoding (b[11:0])

The lower 12 bits encode both **quality level** and **stick head direction**:

| Code | Quality        | Head Direction |
|------|----------------|----------------|
| 6    | Bad            | Left           |
| 5    | Bad            | Right          |
| 4    | Second         | Left           |
| 3    | Second         | Right          |
| 2    | Best           | Left           |
| 1    | Best           | Right          |
| 0    | No Stick       | N/A            |

**Encoding rule:** `code = quality_rank * 2 - (headLeft ? 0 : 1)`

Where `quality_rank`: 3 = bad, 2 = second, 1 = best, 0 = no stick.

> **Note:** The algo output levels directly correspond to PLC quality ranks: algo level 0 (Best) → PLC rank 1 (Best), algo level 3 (Bad) → PLC rank 3 (Bad). See [algo-desc.md](algo-desc.md) for the full mapping.

**Modbus data format:** 1 holding register (16 bits) written to address 68:
- b[15]: `1` (new result flag)
- b[14:12]: `001` (result count = 1)
- b[11:0]: result code (0–6)

Example: Bad quality, head left (code 6) → `0x9006` (`1 001 0000 0000 0110`)

---

## 4. Complete Data Flow: Algorithm → PLC

### Step 1: Camera Trigger & Image Dispatch

Camera frames arrive at `ChainController::handleNewImage()`. Frames alternate between AM (backlight) and AC (color) algorithms:

```
Frame N   → AM algo (algoAdapter on talgo_am thread)
Frame N+1 → AC algo (algoAdapter on talgo_ac thread)
```

Each algo runs on its own `QThread` via signal-slot:
- `emit callam(frame)` → `algoAdapter::callAlgo()` on AM thread
- `emit callac(frame)` → `algoAdapter::callAlgo()` on AC thread

### Step 2: Algorithm Result Collection

When each algorithm finishes, it emits `resultReady(GrainBudsResult)` back to the controller's `getAlgoResult()` slot.

`GrainBudsResult` contains:
- `type`: `AM` or `AC`
- `level`: quality code (0–6 or negative for error)
- `defect`: defect classification
- `length`, `width`: measurements
- `res`: feature data struct (`RES`)

The controller accumulates results in two queues:
- `_amlvlList` — AM (backlight) results
- `_aclvlList` — AC (color) results

### Step 3: Result Combination Logic

When both `_amlvlList` and `_aclvlList` are non-empty, the controller combines them:

```cpp
// In ChainController::getAlgoResult()

GrainBudsResult amRes = _amlvlList.takeFirst();
GrainBudsResult acRes = _aclvlList.takeFirst();
int lvl_am = amRes.level;
int lvl_ac = acRes.level;

// 1. Handle error conditions: level < -1 means algo error (e.g. -4 = light off)
//    Level -1 (no stick) is valid, not an error.
if (lvl_am < -1)  lvl_am = CAM_ERR_LVL;  // -99
if (lvl_ac < -1 || (lvl_ac >= 0 && (acRes.res.stat & 0x8)))
    lvl_ac = CAM_ERR_LVL;

// 2. If either camera errored, use default level from config
if (lvl_am == CAM_ERR_LVL || lvl_ac == CAM_ERR_LVL) {
    lvl = SP_GRAINBUDS_DEFAULT_ALGO_LVL;  // from grainbuds.ini (default: 0)
}
else {
    // 3. Map algo level to quality rank:
    //    -1 (no stick)→0, 0 (best)→1, {1,2} (good)→2, 3 (bad)→3
    auto qualityRank = [](int algoLvl) -> int {
        if (algoLvl == -1) return 0; // no stick
        if (algoLvl == 0)  return 1; // best (maps to PLC "bad")
        if (algoLvl <= 2)  return 2; // good (maps to PLC "second")
        return 3;                    // bad (maps to PLC "good")
    };
    int q_am = qualityRank(lvl_am);
    int q_ac = qualityRank(lvl_ac);

    // 4. Determine head direction from stat field bit 5 (0x20)
    //    0x20 set = wrong direction (head left), clear = head right
    bool headLeft = false;
    if (q_am > 0) headLeft = (amRes.res.stat & 0x20);
    else if (q_ac > 0) headLeft = (acRes.res.stat & 0x20);

    if (q_am == 0 && q_ac == 0) {
        lvl = 0; // no stick
    } else {
        // 5. Take worse quality (lower rank); if one is 0 (no stick), use the other
        int q;
        if (q_am == 0) q = q_ac;
        else if (q_ac == 0) q = q_am;
        else q = std::min(q_am, q_ac);

        // 6. Encode back to protocol
        lvl = q * 2 - (headLeft ? 0 : 1);
    }
}
```

### Step 4: Send Result to Chain PLC Modbus Module

The result is sent to the **chain PLC** (ChainLeft or ChainRight) corresponding to this controller:

```cpp
// Still in ChainController::getAlgoResult()
net_parameter netp(NET_ACTIONS::WRITE_RESULT, CALLER::PROC_CTL);
netp.setValue(NET_PARAS::ALGO_RESULT, lvl);
emit executeModbusDate(netp);        // signal → chain PLC's net_module::execute()
```

Note: Each `ChainController` (Left/Right) has its own `_netModbus` instance connected to the corresponding chain PLC. Algo results are **never** sent to the BlindGrab PLC.

### Step 5: net_module Routes to Worker Thread

```cpp
// net_module::execute()
void net_module::execute(const net_parameter & p_) {
    emit execNet(p_);  // cross-thread signal → net_Modbus::execute()
}
```

The Modbus adapter runs on a `QThread` at `TimeCriticalPriority`.

### Step 6: Modbus Write Execution

```cpp
// net_Modbus::execute(), case RESULT:
int algoRes;
p.getValue(NET_PARAS::ALGO_RESULT, algoRes);
uint16_t regVal = 0x9000 | (algoRes & 0x0FFF);  // b[15]=1, b[14:12]=001, b[11:0]=result
writeHoldingRegister(RESULT_REG, regVal);         // register 68
```

### Step 7: Low-Level Register Write

```cpp
// net_Modbus::writeHoldingRegister()
void net_Modbus::writeHoldingRegister(int startAddress, QByteArray & data_) {
    QString hexStr = data_.toHex().data();
    int cnt = data_.count() / 2;   // = 1 register (2 bytes)
    QModbusDataUnit unit(QModbusDataUnit::HoldingRegisters, startAddress, cnt);

    for (int i = 0; i < cnt; i++) {
        QString str = hexStr.mid(4 * i, 4);
        uint16_t val = str.toInt(&ok, 16);
        unit.setValue(i, val);
    }

    _modbusDevice->sendWriteRequest(unit, _slaveID);
    // On success: emits result(NET_RES_RESULT) back to controller
}
```

### Step 8: Write Confirmation

The reply lambda checks for errors and emits a `net_result` signal:
- On success: `res.setValue(NET_RES_RESULT, val)` → controller logs "写结果成功"
- On error: `res.setValue(NET_RES_WRITE_TIMEOUT, _lastRegAddr)` → controller logs timeout

---

## 5. Command Queue System

`net_Modbus` maintains an internal queue (`_netList`) to serialize Modbus requests:

1. If `_netList` is empty (no pending request), execute immediately.
2. Otherwise, append to `_netList` and wait.
3. After each read/write reply, `handleNextData()` removes the completed request and executes the next one:

```cpp
void net_Modbus::handleNextData(bool isSuccess_) {
    if (isSuccess_ && !_netList.isEmpty())
        _netList.removeFirst();
    if (!_netList.isEmpty()) {
        net_parameter p = _netList.first();
        p.setCallerKey(DIRECT_EXEC);   // bypass queue check
        execute(p);
    }
}
```

This ensures only one Modbus transaction is in-flight at a time.

---

## 6. Periodic Communication Cycle

Each controller runs its own independent **150ms timer** for its chain PLC. The BlindGrab PLC communication runs on a separate cycle.

### 6.1 Chain PLC Polling (per ChainLeft / ChainRight)

A **150ms timer** in `GrainBudsController::getPlcCmd()` performs:

#### 6.1.1 Read Status (every cycle)

Read from `STATUS_REG` (0x18) as 1 holding register (16-bit):

| Bit  | Field             | Description                                           |
|------|-------------------|-------------------------------------------------------|
| b[0] | Reset finished    | `1` = chain machine has finished resetting            |

#### 6.1.2 Read / Write Command Register (every cycle)

Read `CMD_REG` (67) as 1 holding register (16-bit):

| Bit  | Field             | Description                                           |
|------|-------------------|-------------------------------------------------------|
| b[4] | Reset request     | `1` = application needs to reset the controller status. After the reset is complete, the application writes `0` to `RESET_REG` (coil 1076). |

#### 6.1.3 Connection Watchdog

If no Modbus response for >10 seconds:
```cpp
qint64 intvTime = _lastModbusResponseTime.secsTo(curTime);
if (intvTime > 10) {
    plcConnectState(false);  // stop polling, trigger auto-reconnect
}
```

### 6.2 BlindGrab PLC Polling

The BlindGrab Modbus master instance communicates with the blind grab machine on its own cycle:

#### 6.2.1 Read Running Status & Process Parameters

The application uses a single **1000 ms** polling timer (`_blindGrabStatusTimer`) that reads both the running status and process parameters each cycle. The timer is started only after the BlindGrab PLC connection is established (not at init time).

**Status read:** Polls `BLINDGRAB_STATUS_REG` (0x0005) to read the machine running state. Bits [3:0] of the 16-bit register encode the state:

| Value | State          | Description                              |
|-------|----------------|------------------------------------------|
| 0     | `STATE_STDBY`  | Standby — algo type change is allowed    |
| 1     | `STATE_HOMING` | Homing — algo type change is blocked     |
| 2     | `STATE_RUN`    | Running — algo type change is blocked    |
| 3     | `STATE_STOPPING` | Stopping — algo type change is blocked |
| 4     | `STATE_ERR`    | Error — algo type change is blocked      |

The algo type combobox (`cmb_algoType`) is **enabled only** when the state is `STATE_STDBY` (0). In all other states the combobox is disabled to prevent product type changes while the machine is active.

**Parameter read:** In the same polling cycle, the BlindGrab process parameter register blocks (see §2.2 detailed table) are read back. The read data is forwarded to `MainWindow::handleBlindGrabParamRead()`, which compares the PLC-side parameters against the current `.spm` product configuration and auto-switches or updates as needed (see [Feature 1](feature1-algotype-combobox.md) §4a).

#### 6.2.2 Write Process Parameters

Process parameters (e.g., grabbing speed, feeding intervals, threshold adjustments) are written to the BlindGrab PLC process parameter register blocks (see §2.2 detailed table) as needed to coordinate the feeding of sticks onto both chain machines.

---

## 7. Reset Handshake via Registers 0x18, 67, and 1076

The chain PLC and application coordinate resets through three registers:

1. **Register 0x18 (STATUS_REG)** – holding register, read by the application:
   - b[0] = `1`: the chain machine has finished resetting and is ready.

2. **Register 67 (CMD_REG)** – holding register, read by the application:
   - b[4] = `1`: signals that the application needs to reset the controller status (e.g., reload settings, reinitialize algo parameters, clear result queues).

3. **Register 1076 (RESET_REG)** – coil, written by the application:
   - After the application completes the reset, it writes `0` to this coil to acknowledge completion.

---

## 8. Threading Architecture

With 3 PLC instances, the Modbus threads are tripled:

```
┌───────────────────────────┐
│    Main Thread             │  GUI, MainWindow
└───────────────────────────┘

── Left Chain Pipeline ──────────────────────────────────
┌───────────────────────────┐
│  Controller Thread (Left)  │  GrainBudsController(CAM_LEFT)
│                            │  - Camera callbacks, result combination
│                            │  - ChainLeft PLC polling (150ms)
└───────────────────────────┘
┌───────────────────────────┐
│  Modbus Thread (ChainLeft) │  net_module → net_Modbus
│  (TimeCritical)            │  - Algo results → ChainLeft PLC
│                            │  - Heartbeat, alarms, commands
└───────────────────────────┘
┌───────────────────────────┐
│  AM Algo Thread (Left)     │  algoAdapter (BLD)
└───────────────────────────┘
┌───────────────────────────┐
│  AC Algo Thread (Left)     │  algoAdapter (FLD)
└───────────────────────────┘

── Right Chain Pipeline ─────────────────────────────────
┌───────────────────────────┐
│  Controller Thread (Right)│  GrainBudsController(CAM_RIGHT)
│                            │  - Camera callbacks, result combination
│                            │  - ChainRight PLC polling (150ms)
└───────────────────────────┘
┌───────────────────────────┐
│  Modbus Thread (ChainRight)│  net_module → net_Modbus
│  (TimeCritical)            │  - Algo results → ChainRight PLC
│                            │  - Heartbeat, alarms, commands
└───────────────────────────┘
┌───────────────────────────┐
│  AM Algo Thread (Right)    │  algoAdapter (BLD)
└───────────────────────────┘
┌───────────────────────────┐
│  AC Algo Thread (Right)    │  algoAdapter (FLD)
└───────────────────────────┘

── BlindGrab Pipeline ───────────────────────────────────
┌───────────────────────────┐
│  Modbus Thread (BlindGrab) │  net_module → net_Modbus
│  (TimeCritical)            │  - Process params → BlindGrab PLC
│                            │  - Feed/grab counts ← BlindGrab PLC
└───────────────────────────┘

```

All cross-thread communication uses Qt signal-slot with `QueuedConnection` (automatic for cross-thread connections).

---

## 9. Reset Sequence

When the application reads register 67 and finds b[4] = `1`:

1. Controller sets `_algoResetFinish = false`
2. Emits `RESET_SYSTEM` message to UI
3. If no algo computation in progress → immediate reset
4. Otherwise sets `_resetFinish = false`, waits for algo queues to drain
5. `reset()` performs:
   - Reloads INI settings
   - Reinitializes algo parameters from NAS
   - Clears all result queues (`_amlvlList`, `_aclvlList`, `_algoResList`)
   - Writes `0` to `RESET_REG` (coil 1076) to signal reset completion

---

## 10. Command Summary

All Modbus commands (actions) the application uses to communicate with PLCs:

### 10.1 Chain PLC Commands (ChainLeft / ChainRight)

| #  | Action              | Direction | Register            | Description                     |
|----|---------------------|-----------|---------------------|---------------------------------|
| 1  | `RECONNECT`         | —         | —                   | Disconnect and reconnect PLC    |
| 2  | `STATUS`            | Read      | `STATUS_REG` (0x18) | Read chain machine status (b[0] = reset finished) |
| 3  | `CMD`               | Read      | `CMD_REG` (67)      | Read camera command word (b[4] = reset request) |
| 4  | `RESET_FINISH`      | Write     | `RESET_REG` (1076, coil) | Write `0` to acknowledge reset completion  |
| 5  | `RESULT`            | Write     | `RESULT_REG` (68)   | Write algo result (16-bit)      |
| 6  | `HEARTBEAT`         | Write     | `HEARTBEAT_REG` (1073, coil ×3) | Write heartbeat & app-ready status |
| 7  | `ALARM`             | Write     | `ALARM_REG` (1080, coil ×8) | Write camera alarm flags |
| 8  | `LIGHT_CTRL`        | Write     | `AC_LIGHT_REG` (995) / `AM_LIGHT_REG` (996, coils) | Light on/off control |

### 10.2 BlindGrab PLC Commands

| #  | Action                   | Direction | Register                    | Description                     |
|----|--------------------------|-----------|-----------------------------|---------------------------------|
| 1  | `RECONNECT`              | —         | —                           | Disconnect and reconnect PLC    |
| 2  | `WRITE_BLINDGRAB_PARAM`  | Write     | See §2.2 detailed table       | Write process parameters (multiple non-contiguous register blocks) |
| 3  | `READ_BLINDGRAB_PRODUCT_TYPE` | Read | 0x8009 – 0x8010            | Read product type name (8 regs = 16 bytes) |
| 4  | `WRITE_BLINDGRAB_PRODUCT_TYPE` | Write | 0x8009 – 0x8010           | Write product type name (8 regs = 16 bytes) |
| 5  | `READ_BLINDGRAB_STATUS`  | Read      | 0x0005                      | Read running status (bits [3:0]: 0=Standby, 1=Homing, 2=Run, 3=Stopping, 4=Error) |

---

## 11. Key Source Files

| File                            | Role                                                   |
|---------------------------------|--------------------------------------------------------|
| `grainbudscontroller.cpp/.h`    | Main controller: result combination, PLC polling, alarms |
| `net_adapter/net_modbus.cpp/.h` | Modbus TCP adapter: register R/W, command queue         |
| `net_adapter/net_module.cpp/.h` | Thread wrapper: routes signals to worker adapter        |
| `net_adapter/net_parameter.h`   | Actions, parameter enums, register addresses            |
| `net_adapter/net_result.h`      | Result enums (bitmask flags)                            |
| `algoadapter.cpp/.h`            | Algorithm wrapper: calls BLD/FLD algo on worker thread  |
| `algoresult.h`                  | GrainBudsResult struct definition                       |
| `grainbudsalgoresults.h`        | Result aggregation and serialization                    |
| `grainbudssetting.cpp/.h`       | INI config reader (PLC IP, port, slave addr, etc.)      |
| `grainbuds.ini`                 | Runtime configuration file                              |

---

## 12. Complete Communication Register Table

A single consolidated table of every Modbus communication between the App and all 3 PLCs, derived from `net_parameter.h` (`REG_ADDR` enum) and `net_modbus.cpp` (`execute()`).

### 12.1 Chain PLC Communications (ChainLeft slave=2 / ChainRight slave=3)

| # | Source | Destination | Slave Addr | Register (Name) | Register (Addr) | Modbus Type | Size | Content | Note |
|---|--------|-------------|------------|------------------|-----------------|-------------|------|---------|------|
| 1 | PLC | App | 2 / 3 | `STATUS_REG` | 0x18 (24) | Holding Register — Read | 1 reg (16-bit) | Chain machine status. b[0]=reset finished, b[4]=front chain stat, b[5]=back chain stat, b[8:15]=alarm msg | Polled every 150 ms |
| 2 | PLC | App | 2 / 3 | `CMD_REG` | 67 | Holding Register — Read | 1 reg (16-bit) | Camera command word from PLC | Polled every 150 ms |
| 3 | App | PLC | 2 / 3 | `CMD_REG` | 67 | Holding Register — Write | 1 reg (16-bit) | Camera reset cmd: `0xB000`; Trigger count reset cmd: `0xF001` | Written on reset request |
| 4 | App | PLC | 2 / 3 | `RESULT_REG` | 68 | Holding Register — Write | 1 reg (16-bit) | Stick quality result. Format: `0x90XX` where XX = quality code (0–6). b[15]=new result, b[14:12]=result count (1), b[11:0]=code | Written immediately per stick detection |
| 5 | App | PLC | 2 / 3 | `AC_LIGHT_REG` | 995 | Coil — Write | 1 coil | Normal (AC) light control: `1`=ON, `0`=OFF | On-demand |
| 6 | App | PLC | 2 / 3 | `AM_LIGHT_REG` | 996 | Coil — Write | 1 coil | Backlight (AM) control: `1`=ON, `0`=OFF | On-demand |
| 7 | App | PLC | 2 / 3 | `HEARTBEAT_REG` | 1073 | Coil — Write | 3 coils | Heartbeat & app-ready status (3 coils) | Every 150 ms |
| 8 | App | PLC | 2 / 3 | `RESET_REG` | 1076 | Coil — Write | 1 coil | Reset complete acknowledgment: writes `0` | Written after app finishes reset |
| 9 | App | PLC | 2 / 3 | `EXP_MODE_STAT_REG` | 1077 | Coil — Write | 3 coils | Exposure mode status (3 bits) | On mode change |
| 10 | App | PLC | 2 / 3 | `ALARM_REG` | 1080 | Coil — Write | 8 coils | Camera alarm flags (8 bits from alarm byte) | On alarm change |
| 11 | PLC | App | 2 / 3 | `FEED_MSG_REG` | 0x4010 (16400) | Holding Register — Read | 24 regs (48 bytes) | Feeding message data | Polled periodically |
| 12 | PLC | App | 2 / 3 | `TRIG_REG` | 0x402D (16429) | Holding Register — Read | 2 regs (32-bit) | PLC trigger beat count | Polled periodically |
| 13 | PLC | App | 2 / 3 | `DEV_FIRM_REG` | 0x9C7D (40061) | Holding Register — Read | 2 regs (32-bit) | PLC firmware version | Read on connection |

### 12.2 BlindGrab PLC Communications (slave=1)

| # | Source | Destination | Slave Addr | Register (Name) | Register (Addr) | Modbus Type | Size | Content | Note |
|---|--------|-------------|------------|------------------|-----------------|-------------|------|---------|------|
| 1 | App | PLC | 1 | `LTRAN_A` | 0x4030 (16432) | Holding Register — Write | 5 regs (0x4030–0x4034) | Left transfer: A/B pick positions, chain wait positions, grab rate thresholds | Written when params change |
| 2 | App | PLC | 1 | `LTRAN_B` | 0x4037 (16439) | Holding Register — Write | 1 reg | Left transfer: short time parameter | Written when params change |
| 3 | App | PLC | 1 | `RTRAN_A` | 0x4080 (16512) | Holding Register — Write | 5 regs (0x4080–0x4084) | Right transfer: A/B pick positions, chain wait positions, grab rate thresholds | Written when params change |
| 4 | App | PLC | 1 | `RTRAN_B` | 0x4087 (16519) | Holding Register — Write | 1 reg | Right transfer: short time parameter | Written when params change |
| 5 | App | PLC | 1 | `PLA` | 0x40B0 (16560) | Holding Register — Write | 2 regs (0x40B0–0x40B1) | Left pack: thickness, count | Written when params change |
| 6 | App | PLC | 1 | `PRA` | 0x40D0 (16592) | Holding Register — Write | 2 regs (0x40D0–0x40D1) | Right pack: thickness, count | Written when params change |
| 7 | App | PLC | 1 | `SPL` | 0x40F0 (16624) | Holding Register — Write | 4 regs (0x40F0–0x40F3) | Left small pack: pick/put positions, thickness, count | Written when params change |
| 8 | App | PLC | 1 | `SPR` | 0x40F8 (16632) | Holding Register — Write | 4 regs (0x40F8–0x40FB) | Right small pack: pick/put positions, thickness, count | Written when params change |
| 9 | App | PLC | 1 | `BG` | 0x8001 (32769) | Holding Register — Write | 7 regs (0x8001–0x8007) | BG positions (0.1mm), pick times, wind time, offset | Written when params change |
| 10 | PLC | App | 1 | (same blocks as #1–#9) | (same addresses) | Holding Register — Read | (same sizes) | Read back process parameters for verification | Polled every 1 s |
| 11 | PLC | App | 1 | `BLINDGRAB_READY_REG` | 0x4100 (16640) | Holding Register — Read | 1 reg (16-bit) | BlindGrab ready status: b[0]=1 means ready | Polled periodically |
| 12 | PLC | App | 1 | `BLINDGRAB_PRODUCT_TYPE_REG` | 0x8009 (32777) | Holding Register — Read | 8 regs (16 bytes) | Product type name (null-padded UTF-8). Read on PLC connect to verify product match. | Read once on connect |
| 13 | App | PLC | 1 | `BLINDGRAB_PRODUCT_TYPE_REG` | 0x8009 (32777) | Holding Register — Write | 8 regs (16 bytes) | Product type name (null-padded UTF-8). Written when PLC product differs from current selection, along with process parameters. | Written on mismatch |
| 14 | PLC | App | 1 | `BLINDGRAB_STATUS_REG` | 0x0005 (5) | Holding Register — Read | 1 reg (16-bit) | Running status: bits [3:0] = state (0=Standby, 1=Homing, 2=Run, 3=Stopping, 4=Error). Algo type combobox enabled only when state=0. | Polled every 1 s |
