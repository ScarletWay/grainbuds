# Algo Description

## Algo Output Levels (`res.level`)

| Level | Meaning                                                    |
|-------|------------------------------------------------------------|
| 0     | Best                                                       |
| 1     | Good                                                       |
| 2     | Fair                                                       |
| 3     | Bad                                                        |
| -1    | Unknown reason                                             |
| -2    | No stick (empty)                                           |
| -3    | Residual (other sticks may affect the ROI area)            |
| -4    | Light is off                                               |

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

The combined result sent to PLC encodes both quality and head direction. Lower PLC value = better product quality.

> **Note:** The combined PLC quality mapping is unified as: Top/最优 (codes 1–2), Mid/中档 (codes 3–4), Bad/差档 (codes 5–6). Algo level 0 maps to Top/最优, algo levels 1–2 map to Mid/中档, and algo level 3 maps to Bad/差档.

| PLC Value | Quality (PLC) | Head Direction |
|-----------|---------------|----------------|
| 6         | Bad / 差档    | Left           |
| 5         | Bad / 差档    | Right          |
| 4         | Mid / 中档    | Left           |
| 3         | Mid / 中档    | Right          |
| 2         | Top / 最优    | Left           |
| 1         | Top / 最优    | Right          |
| 0         | No stick      | —              |

## Mapping: Algo Level → PLC Value

1. Map algo level to quality rank: `-2`→0 (no stick), `0`→1 (Top / 最优), `{1,2}`→2 (Mid / 中档), `3`→3 (Bad / 差档). Levels `-1`, `-3`, `-4` are errors and fall back to the default level.
2. Read head direction from `res.stat & 0x20`: clear = right, set = left
3. Encode: `plc_value = rank * 2 - (headLeft ? 0 : 1)`
