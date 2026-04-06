/**************************************************************************
**
** Copyright (C) 2026 Wuxi Speedpro Ltd.
** Contact: http://www.speedpro.cn/
**
** This file (licensemanager.h) is part of the Speedpro Venus project.
**
**************************************************************************/
#ifndef LICENSEMANAGER_H
#define LICENSEMANAGER_H

#include <QObject>
#include <QDate>
#include <QSettings>
#include <QCryptographicHash>

class LicenseManager : public QObject
{
    Q_OBJECT

public:
    enum LicenseStatus { Valid, Expired, Forever, Invalid };

    explicit LicenseManager(QSettings *settings, QObject *parent = nullptr);

    // Read /etc/machine-id, return full ID (trimmed)
    QString machineId() const;

    // First 8 chars of machine-id, upper case (for display)
    QString machineIdShort() const;

    // Validate a license code by brute-force search over expire dates.
    // Returns the expire date encoded in the code, QDate(9999,12,31) for forever,
    // or invalid QDate if the code is invalid.
    QDate validateCode(const QString &licenseCode) const;

    // Check current license status from stored INI
    LicenseStatus checkLicense() const;

    // Get days remaining (-1 = forever, 0 = expired/invalid)
    int daysRemaining() const;

    // Get expire date (invalid QDate if forever or no license)
    QDate expireDate() const;

    // Activate with a license code, returns true if valid
    bool activate(const QString &licenseCode);

private:
    QString computeHash(const QString &input) const;
    // Quick verify a license code against a known expire date string (yyyyMMdd or FOREVER)
    bool verifyCode(const QString &licenseCode, const QString &expireDateStr) const;
    QSettings *_settings;
};

#endif // LICENSEMANAGER_H
