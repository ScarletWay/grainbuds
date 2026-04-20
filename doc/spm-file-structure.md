# SPM File Structure

## Overview

An `.spm` file is the algorithm type preset file used by the GrainBuds application. It stores one or more algorithm type configurations, each containing algorithm parameters and BlindGrab machine settings.

## Container Format

The `.spm` file is a standard **ZIP archive** with one folder per product type. Each folder contains:

- `algo.json` — Algorithm parameters (JSON)
- `chain.json` — Chain machine settings (JSON)
- `blindgrab.bin` — BlindGrab PLC register dump (binary)

```
sample.spm (zip)
├── 140-spoon/
│   ├── algo.json
│   ├── chain.json
│   └── blindgrab.bin
└── 160-spoon/
    ├── algo.json
    ├── chain.json
    └── blindgrab.bin
```

The application uses the system `unzip`/`zip` commands to extract and create `.spm` files. The folder name is the product type name.

## algo.json

Each product type's `algo.json` contains the algorithm parameters:

```json
{
    "outfeat": "",
    "training": ""
}
```

| Field      | Type   | Description                  |
|------------|--------|------------------------------|
| `outfeat`  | string | Output feature configuration |
| `training` | string | Training data configuration  |

## chain.json

Each product type's `chain.json` contains the chain machine settings:

```json
{
    "slaveAddr": "",
    "contDefCnt": "",
    "camOffsetCnt": ""
}
```

| Field          | Type   | Description                                   |
|----------------|--------|-----------------------------------------------|
| `slaveAddr`    | string | Modbus slave address of the chain machine     |
| `contDefCnt`   | string | Threshold for consecutive Second/Bad results before `QUALITY_UNUSUAL`; Best resets the counter |
| `camOffsetCnt` | string | Camera offset count for chain synchronization |

## blindgrab.bin

The `blindgrab.bin` file uses a TLV (Tag-Length-Value) binary format. The first 16 bytes store the product type name (UTF-8, null-padded). The rest is a sequence of register block records, each containing: 2-byte register address, 2-byte data length, and the data content. All multi-byte values are **big-endian**, matching Modbus register format. The file is read until EOF (no sentinel).

```
┌──────────────────────────────────┐
│  Product Type (16 bytes, fixed)  │  UTF-8, null-padded
├──────┬──────┬────────────────────┤
│ Addr │ Len  │ Data               │  Record 1
│ 2B   │ 2B   │ Len bytes          │
├──────┼──────┼────────────────────┤
│ Addr │ Len  │ Data               │  Record 2
│ 2B   │ 2B   │ Len bytes          │
├──────┼──────┼────────────────────┤
│ ...  │ ...  │ ...                │
└──────┴──────┴────────────────────┘
```

### Register Block Records

| Register | Address | Size | Description |
|----------|---------|------|-------------|
| Product Type | — | 16 bytes | UTF-8 null-padded |
| LTRAN_A | 0x4030–0x4034 | 5 regs | 左中间传送 |
| LTRAN_B | 0x4037 | 1 reg | 左中间传送 |
| RTRAN_A | 0x4080–0x4084 | 5 regs | 右中间传送 |
| RTRAN_B | 0x4087 | 1 reg | 右中间传送 |
| PLA | 0x40B0–0x40B1 | 2 regs | 左包装 |
| PRA | 0x40D0–0x40D1 | 2 regs | 右包装 |
| SPL | 0x40F0–0x40F3 | 4 regs | 左小包装 |
| SPR | 0x40F8–0x40FB | 4 regs | 右小包装 |
| BG | 0x8001–0x8007 | 7 regs | 盲抓参数 |

> **Note:** LTRAN and RTRAN each skip gap registers at offsets +5, +6 (not readable/writable), so they are stored as two separate records (A: 5 regs, B: 1 reg). Total data payload: 31 regs × 2 = 62 bytes. Total file size with headers: 16 + 9×(2+2) + 62 = **114 bytes**.

## Implementation

The SPM file is managed by the `SpmLoader` class (`spmloader.h` / `spmloader.cpp`):

- **`load(spmFilePath)`** — Extracts the zip, iterates over product type folders, reads `algo.json`, `chain.json`, and `blindgrab.bin` from each.
- **`save()`** — Creates a folder per type, writes all three files into each, and creates a new zip archive.
- **`typeNames()`** — Returns the list of all type names.
- **`typeAt(index)`** / **`typeByName(name)`** — Retrieve a specific entry by index or name.
- **`updateChainMachineSettings(index, settings)`** — Updates the `chainMachineSettings` JSON for a given type entry.
