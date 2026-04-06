# Algo Description

## Algo Output Levels (`res.level`)

| Level | Meaning   |
|-------|-----------|
| -4    | Light off |
| -1    | No stick  |
| 0     | Best      |
| 1, 2  | Good      |
| 3     | Bad       |

## `res.stat` Bit Map

`stat` is an `int` (32-bit), reset to `0` at the start of each detection cycle.

All bits are set using: `stat |= (1 << (0 - ERR_xxx))`, with enums defined in `kfs.h`:

```cpp
enum {
    ERR_UKNOW     = -1,  // bit 1, 0x02
    ERR_EMPTY      = -2,  // bit 2, 0x04
    ERR_RESIDUAL   = -3,  // bit 3, 0x08
    ERR_LIGHT_OFF  = -4,  // bit 4, 0x10
    ERR_WRONG_DIR  = -5,  // bit 5, 0x20
    ERR_LEN        = 5
};
```

| Bit | Mask   | Constant        | Meaning                                        | Set by        |
|-----|--------|-----------------|------------------------------------------------|---------------|
| 0   | `0x01` | —               | Unused                                         | —             |
| 1   | `0x02` | `ERR_UKNOW`    | Unknown error (defined but never set in code)  | —             |
| 2   | `0x04` | `ERR_EMPTY`    | No object / empty frame                        | BLD, FLD      |
| 3   | `0x08` | `ERR_RESIDUAL` | Residual material / debris in frame            | BLD, FLD      |
| 4   | `0x10` | `ERR_LIGHT_OFF`| Light source off / image too dark              | BLD, FLD      |
| 5   | `0x20` | `ERR_WRONG_DIR`| Stick head facing wrong direction (left)       | BLD only      |
| 6–31| —      | —               | Unused                                         | —             |

- `stat == 0` means no errors, head facing right (default/expected direction).
- `ERR_WRONG_DIR` is only set by BLD (`kfs_bld.cpp`), condition: `m_asa.m_asp[0].dir == false`.

## PLC Result Protocol

The combined result sent to PLC encodes both quality and head direction:

| PLC Value | Quality | Head Direction |
|-----------|---------|----------------|
| 6         | Bad     | Left           |
| 5         | Bad     | Right          |
| 4         | Good    | Left           |
| 3         | Good    | Right          |
| 2         | Best    | Left           |
| 1         | Best    | Right          |
| 0         | No stick| —              |

## Mapping: Algo Level → PLC Value

1. Map algo level to quality rank: `-1`→0 (no stick), `0`→1 (best), `{1,2}`→2 (good), `3`→3 (bad)
2. Read head direction from `res.stat & 0x20`: clear = right, set = left
3. Encode: `plc_value = rank * 2 - (headLeft ? 0 : 1)`
