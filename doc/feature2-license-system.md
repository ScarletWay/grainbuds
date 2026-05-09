# Feature 2: License System with Machine-ID Binding

## Overview
Add a license validation system. A label at the top-right of the window shows remaining license days and expiry date. When no valid license exists, a dialog prompts the user with the first 8 characters of the machine-id to request a license key.

## Algorithm

### License Code Generation (issuer side)

> **Note:** `machine_id_short` is the **first 8 characters** of `/etc/machine-id`, uppercased. Only the short form is used for license binding — not the full machine-id.

```
input_string = machine_id_short + "SPXM" + expire_date_string
hash = SHA256(input_string)
license_code = UPPER(first 8 characters of hex(hash))
```

Where `expire_date_string` is one of:
- `"YYYYMMDD"` — an expiration date between `20260401` and `20760401` (e.g. `"20270401"` for a one-year license)
- `"FOREVERSPLIC"` — for permanent licenses

### License Code Validation (application side)

**On startup (quick verification):**
```
code = stored_license_code from INI
expire_date_str = stored_expire_date from INI ("YYYYMMDD" or "FOREVER")

if expire_date_str == "FOREVER":
    candidate = UPPER(first8HexChars(SHA256(machine_id_short + "SPXM" + "FOREVERSPLIC")))
else:
    candidate = UPPER(first8HexChars(SHA256(machine_id_short + "SPXM" + expire_date_str)))

if candidate == UPPER(code):
    if expire_date_str == "FOREVER" → VALID (forever)
    if today <= expire_date → VALID
    else → EXPIRED
else → INVALID (show license dialog)
```

**On new activation (brute-force search):**
```
for date = 2026-04-01 to 2076-04-01:
    candidate = UPPER(first8HexChars(SHA256(machine_id_short + "SPXM" + date.toString("yyyyMMdd"))))
    if candidate == UPPER(user_input_license_code):
        expire_date = date
        → VALID (date-limited)

candidate = UPPER(first8HexChars(SHA256(machine_id_short + "SPXM" + "FOREVERSPLIC")))
if candidate == UPPER(user_input_license_code):
    → VALID (forever)

→ INVALID
```

## New Files
- `licensemanager.h` / `licensemanager.cpp` — License validation and storage
- `licensedialog.h` / `licensedialog.cpp` / `licensedialog.ui` — Non-closable license activation window

## Implementation Steps

### 1. Create `LicenseManager` class
```cpp
class LicenseManager : public QObject {
    Q_OBJECT
public:
    enum LicenseStatus { Valid, Expired, Forever, Invalid };

    explicit LicenseManager(QSettings *settings, QObject *parent = nullptr);

    // Read /etc/machine-id, return full ID
    QString machineId() const;
    // First 8 chars of machine-id, upper case (for display)
    QString machineIdShort() const;

    // Validate a license code by brute-force search over expire dates.
    // Returns the expire date encoded in the code, QDate(9999,12,31) for forever,
    // or invalid QDate if the code is invalid.
    QDate validateCode(const QString &licenseCode) const;

    // Check current license status from stored INI
    LicenseStatus checkLicense() const;

    // Get days remaining (-1 = forever, 0 = expired)
    int daysRemaining() const;

    // Get expire date (invalid QDate if forever or no license)
    QDate expireDate() const;

    // Activate with a license code, returns true if valid
    bool activate(const QString &licenseCode);

private:
    QString computeHash(const QString &input) const;
    bool verifyCode(const QString &licenseCode, const QString &expireDateStr) const;
    QSettings *_settings;
};
```

### 2. `computeHash()` Implementation
```cpp
QString LicenseManager::computeHash(const QString &input) const {
    QByteArray hash = QCryptographicHash::hash(
        input.toUtf8(), QCryptographicHash::Sha256);
    return QString(hash.toHex()).left(8).toUpper();
}
```

### 3. `validateCode()` Implementation
```cpp
QDate LicenseManager::validateCode(const QString &licenseCode) const {
    QString mid = machineIdShort();
    if (mid.isEmpty()) return QDate();
    QString code = licenseCode.toUpper();
    // Try each date from 20260401 to 20760401
    QDate startDate(2026, 4, 1);
    QDate endDate(2076, 4, 1);
    for (QDate d = startDate; d <= endDate; d = d.addDays(1)) {
        QString candidate = mid + "SPXM" + d.toString("yyyyMMdd");
        if (computeHash(candidate) == code)
            return d;
    }
    // Try forever
    QString foreverCandidate = mid + "SPXM" + "FOREVERSPLIC";
    if (computeHash(foreverCandidate) == code)
        return QDate(9999, 12, 31); // forever sentinel
    return QDate(); // invalid
}
```

### 4. License Storage in `grainbuds.ini`
```ini
[License]
licenseCode=AB12CD34
expireDate=20270401
```
- `expireDate=FOREVER` means permanent license.
- On each startup, directly verify the stored `licenseCode` against the stored `expireDate` and current machine ID (O(1) hash check). If verification fails, show the license activation dialog.
- The expire date is embedded in the license code itself — no separate activation date is needed.

### 5. Activation Window (`.ui`-based, non-closable)
A `QWidget` window (with `.ui` form file `licensedialog.ui`) shown on top of `MainWindow` when no valid license exists:
- **Window flags:** `Qt::Window | Qt::CustomizeWindowHint | Qt::WindowTitleHint | Qt::WindowStaysOnTopHint` — no close button, cannot be closed.
- **`closeEvent` override:** calls `event->ignore()` to prevent any attempt to close.
- **Layout (defined in `licensedialog.ui`):**
  - `QLabel lblMachineId`: "机器码: `AB12CD34`" (first 8 chars, selectable by mouse)
  - `QLabel lblCode` + `QLineEdit edtCode`: license code input (8 hex chars)
  - `QLabel lblError`: inline error message (red), visible only when non-empty
  - `QPushButton btnActivate`: "激活" — validates and saves
  - No cancel button — the window cannot be dismissed without a valid license.
- On successful activation: emits `activated()` signal, MainWindow hides the license window, starts camera controllers, and updates license label.
- On invalid code: shows error inline in `lblError`.

### 5a. Application Close Protection
- **MainWindow** overrides `closeEvent` and calls `event->ignore()` — the application cannot be closed by the user via window controls.
- The main window uses `Qt::FramelessWindowHint` (already set) — no close button visible.
- The license window uses custom window flags that omit the close button.
- Combined, the application is not easy to close during normal operation.

### 6. License Label in MainWindow
Add a `QLabel` at the status bar (right side) of the window:
- **Forever:** `"License: 永久授权"` (green text)
- **Valid (temporary):** `"License: 临时授权"` — color varies by days remaining:
  - < 30 days: Red text
  - 30–90 days: Orange text
  - > 90 days: Green text
- **Expired:** `"License: 已过期"` (red text)
- **Invalid:** `"License: 无效"` (red text)
- **Time tampered:** `"License: 异常"` (red text, set by LicenseTimeGuard)

### 7. Startup Flow (in `main.cpp` and `MainWindow` constructor)
```
1. Create QSettings for grainbuds.ini
2. Create LicenseManager (takes QSettings pointer)
3. Create LicenseTimeGuard (takes LicenseManager pointer)
4. Call timeGuard.checkTimeIntegrity()
5. If failed → show generic "系统异常" / "系统环境异常，请联系供应商。" message box
6. Create MainWindow (pass timeGuard + licenseManager pointers)
7. MainWindow constructor:
   a. Sets up UI (frameless window, status bar with settings/version/license labels)
   b. Checks time tampering flag: if tampered → red license label "异常", skip controller init
   c. Checks license: if Valid or Forever → initController(), start timeGuard
   d. Connects LicenseTimeGuard::timeTamperingDetected → destroy controller, show red label
   e. Connects LicenseTimeGuard::daysRemainingUpdated → refresh license label
   f. Calls showLicenseWindow() at end of constructor
8. showLicenseWindow():
   a. If license Invalid or Expired → creates LicenseDialog (non-closable)
   b. On activation: hides dialog, updates label, starts controller + timeGuard
9. MainWindow.closeEvent() ignores close — app cannot be closed via window controls
```

### 8. Update `grainbuds.pro`
Add `licensemanager.h`, `licensemanager.cpp`, `licensetimeguard.h`, `licensetimeguard.cpp` to HEADERS and SOURCES.
Add `licensedialog.ui` to FORMS.

### 9. System Time Tampering Detection (`LicenseTimeGuard`)

A background worker prevents users from circumventing time-limited licenses by rolling back the system clock.

#### New Files
- `licensetimeguard.h` / `licensetimeguard.cpp`

#### Class Design
```cpp
class LicenseTimeGuard : public QObject {
    Q_OBJECT
public:
    explicit LicenseTimeGuard(LicenseManager *licenseManager = nullptr, QObject *parent = nullptr);

    bool checkTimeIntegrity();         // Startup check (sets _timeTampered)
    bool recordActivationTime();       // Call on license activation; returns false if <2min since last record
    void start();                      // Start 2-minute background timer
    void stop();
    bool hasRuntimeRecord() const;
    bool isTimeTampered() const;       // True if startup check failed

signals:
    void timeTamperingDetected();       // Emitted on runtime time tampering detection
    void daysRemainingUpdated(int daysLeft);  // Emitted every 2 minutes with license days remaining
};
```

#### Runtime Files (`.sp_calib.dat` / `.sp_calib.dat.tmp`)
Stored in the application directory. The visible runtime record is `.sp_calib.dat`; `.sp_calib.dat.tmp` is a recovery file used during atomic replacement. The filename is intentionally obscure to avoid revealing license logic. Each file contains two lines:
1. ISO 8601 datetime of the last recorded system time
2. HMAC (SHA-256) of the datetime for integrity verification

On read, `LicenseTimeGuard` checks both files. If one copy is corrupt, has an invalid HMAC, or contains a timestamp that is unreasonably ahead of the current system time, the other copy is used if valid. If both are valid, the newer reasonable timestamp is chosen.

#### Behavior
1. **On license activation:** `recordActivationTime()` verifies that the current system time is at least ~2 minutes (110 seconds) after the last recorded time. Returns `false` if the interval is too short (prevents rapid manipulation). On success it writes the new timestamp using the durable path: write `.tmp`, `fsync()` the file, `rename()` over `.sp_calib.dat`, then `fsync()` the parent directory.
2. **Background timer:** Every 2 minutes, `writeCurrentTime()` writes the current datetime using the lighter runtime path: write `.tmp`, `fsync()` the file, then `rename()` over `.sp_calib.dat` without a directory `fsync()`. It also performs a runtime tampering check (compares current time against last recorded time). If tampering is detected at runtime, it sets `_timeTampered`, stops the timer, and emits `timeTamperingDetected()`. Additionally emits `daysRemainingUpdated(int)` each cycle using `LicenseManager::daysRemaining()`.
3. **On startup:** `checkTimeIntegrity()` reads the file and compares:
   - If system time is more than **5 minutes** earlier than the last recorded time → **tampering detected** → sets `_timeTampered` flag. A 5-minute tolerance (`TIME_DRIFT_TOLERANCE_SECS = 300`) is allowed to handle NTP corrections.
    - If one runtime file is corrupt or has an HMAC mismatch, the other file is used if valid.
    - If both runtime files are invalid, missing, or unreasonable → treated as tampering when a record should exist.
    - If neither file exists → first run, check passes.
4. **On tampering detected:** Shows a generic "系统环境异常" (System environment abnormal) message box — no details are exposed to the customer. The app continues to show but with:
   - License label displayed in **red** text ("License: 异常")
   - Inspection flow (camera controllers) **not started**
   - Background timer **not started** (no further time writes)
   - If tampering is detected at **runtime** (in `writeCurrentTime`), the controller is destroyed and a message is logged to both panel message areas.

#### Integration Flow (in `main.cpp`)
```
1. Create QSettings("grainbuds.ini")
2. Create LicenseManager(&appSettings)
3. Create LicenseTimeGuard(&licenseManager)
4. Call checkTimeIntegrity()
5. If failed → show generic "系统异常" / "系统环境异常，请联系供应商。" message box
6. Create MainWindow (pass &timeGuard, &licenseManager)
7. MainWindow constructor checks isTimeTampered():
   - If tampered → shows red license label, skips initController()
   - If OK + license valid → initController(), timeGuard.start()
   - If OK + license invalid → showLicenseWindow() creates non-closable dialog
8. When LicenseManager::activate() succeeds → call timeGuard.recordActivationTime()
   (returns false if current time is not ≥110s after last record)
9. On successful activation: hide dialog, initController(), timeGuard.start()
```

## Security Considerations
- 8 hex chars = 32-bit hash space. Acceptable for offline product key (not cryptographic secret).
- Machine-id binding prevents key sharing between machines.
- Brute-force validation (~18,263 iterations of SHA-256 for 50 years of daily dates) is trivially fast.
- The salt "SPXM" is embedded in the binary — acceptable for this use case.
- **Time tampering detection:** `LicenseTimeGuard` records runtime timestamps with HMAC integrity checks in an obscurely-named runtime file pair (`.sp_calib.dat` and `.sp_calib.dat.tmp`). Startup recovery checks both copies and prefers the newest reasonable valid timestamp. Rolling back the system clock by more than 5 minutes causes the app to enter degraded mode (red label, no inspection) on next startup. The `recordActivationTime()` method also requires at least ~2 minutes since the last recorded time to prevent rapid manipulation. Activation writes use full durability (`fsync` on file and directory), while periodic runtime writes use a lighter `fsync`-file-plus-rename path. Runtime tampering (clock rolled back while app is running) is also detected every 2 minutes, immediately stopping inspection.

## License Generation Tool
A separate command-line tool or script for generating license codes:
```python
#!/usr/bin/env python3
import hashlib, sys
from datetime import date, timedelta

machine_id = sys.argv[1]  # first 8 chars of /etc/machine-id, uppercased
expire = sys.argv[2]       # "FOREVER" or a date string "YYYYMMDD"

if expire == "FOREVER":
    suffix = "FOREVERSPLIC"
else:
    suffix = expire  # e.g. "20270401"

input_str = machine_id.upper()[:8] + "SPXM" + suffix
hash_hex = hashlib.sha256(input_str.encode()).hexdigest()[:8].upper()
print(f"License code: {hash_hex}")
print(f"Expire: {expire}")
```

Usage examples:
```bash
# Generate a 1-year license expiring 2027-04-01
python3 gen_license.py AB12CD34 20270401

# Generate a permanent license
python3 gen_license.py AB12CD34 FOREVER
```
