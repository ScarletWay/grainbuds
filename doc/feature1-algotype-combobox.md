# Feature 1: AlgoType Combobox with .spm Package

## Overview
Add a combobox at the top of the window for users to switch algo types. The options come from a `.spm` file (a zip file with `.spm` extension, no encryption). When unzipped, it contains a JSON file describing an array of algo types, each with algo parameters and chain machine settings.

## .spm File Format
- File extension: `.spm`
- Actual format: standard zip archive (no encryption)
- Contents: a single JSON file (e.g., `algotypes.json`)

### JSON Schema
```json
{
  "types": [
    {
      "name": "160-spoon",
      "algoParams": {
        "outfeat": false,
        "training": false
      },
      "chainMachineSettings": {
        "slaveAddr": 6,
        "contDefCnt": 30,
        "camOffsetCnt": 11,
        "bowOffsetCnt": 8
      }
    },
    {
      "name": "200-chopstick",
      "algoParams": {
        "outfeat": true,
        "training": false
      },
      "chainMachineSettings": {
        "slaveAddr": 7,
        "contDefCnt": 25,
        "camOffsetCnt": 9,
        "bowOffsetCnt": 6
      }
    }
  ]
}
```

> **TODO**: Confirm the exact keys for `algoParams` and `chainMachineSettings` with the hardware/algo team.

## New Files
- `spmloader.h` / `spmloader.cpp` — Class to load and parse `.spm` files

## Implementation Steps

### 1. Create `SpmLoader` class
```cpp
class SpmLoader : public QObject {
    Q_OBJECT
public:
    struct AlgoTypeEntry {
        QString name;
        QJsonObject algoParams;
        QJsonObject chainMachineSettings;
    };

    explicit SpmLoader(QObject *parent = nullptr);

    bool load(const QString &spmFilePath);
    QStringList typeNames() const;
    AlgoTypeEntry typeAt(int index) const;
    AlgoTypeEntry typeByName(const QString &name) const;

private:
    QList<AlgoTypeEntry> _types;
};
```

**Loading logic:**
1. Copy `.spm` file to a temp directory.
2. Use `QProcess` to run `unzip -o <file> -d <tempdir>`.
3. Find the JSON file in the temp directory.
4. Parse with `QJsonDocument`.
5. Populate `_types` list.
6. Clean up temp directory.

### 2. Add UI Widgets
In `MainWindow` constructor or `initUI()`, add programmatically:
- `QLabel("AlgoType:")` at the top-left area of the window
- `QComboBox` next to it, populated from `SpmLoader::typeNames()`

Alternatively, add them in `mainwindow.ui` via Qt Designer.

### 3. Wire Combobox Signal
```cpp
connect(_algoTypeCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
        this, &MainWindow::onAlgoTypeChanged);
```

### 4. Implement `onAlgoTypeChanged(int index)`
1. Get `AlgoTypeEntry` from `SpmLoader`.
2. Update `grainbuds.ini`:
   - `GrainBudsSetting::setAlgoType(entry.name)`
3. Apply `algoParams` to `algo.ini`:
   - Iterate `entry.algoParams` keys and write to `_algoIni`.
4. Apply `chainMachineSettings`:
   - Update relevant settings (slaveAddr, contDefCnt, etc.) via `GrainBudsSetting`.
5. Reinitialize algos:
   - Emit `algoInit()` to reinitialize both algo adapters.
6. Reset controller status:
   - Call `GrainBudsController::resetStatus()` on both controllers (left/right panels).
   - This clears result queues (`_amlvlList`, `_aclvlList`), image queues (`_amImgList`, `_acImgList`), algo result list (`_algoResList`), bow result list (`_bowResList`), brightness history (`_amBriList`), and resets all related counters (`_stickNo`, trigger counts, defect counts, etc.).
   - `resetStatus()` is a public slot extracted from the private `reset()` method, containing only the queue/counter cleanup — without NAS sync or `algoInit` emission.

### 5. Update `grainbuds.pro`
Add `spmloader.h` and `spmloader.cpp` to HEADERS and SOURCES.

## .spm File Location
- Default: scan the application directory for `*.spm` files.
- If multiple `.spm` files exist, use the first one found (or make configurable in `grainbuds.ini` with key `spmFile`).

## Open Questions
1. **Exact JSON schema** — What are the precise algo parameter keys and chain machine setting keys?
2. **Hot-swap vs restart** — Can algo type be changed at runtime, or does it require restart? (Current plan: hot-swap via `algoInit()` signal.)
3. **Multiple .spm files** — Should the app support loading from multiple `.spm` files or just one?
4. **Algo directory structure** — The current algo loading expects directories like `pat_dir + algoType + "/AM"`. Should the `.spm` also contain the algo model files, or just the configuration?
