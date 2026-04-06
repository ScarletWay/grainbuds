/**************************************************************************
**
** Copyright (C) 2026 Wuxi Speedpro Ltd.
** Contact: http://www.speedpro.cn/
**
** This file (licensemanager.cpp) is part of the Speedpro Venus project.
**
**************************************************************************/
#include "licensemanager.h"
#include <QFile>
#include <QTextStream>
#include <QDebug>
#include "libs/log4qt/inc.h"

LicenseManager::LicenseManager(QSettings *settings, QObject *parent)
    : QObject(parent)
    , _settings(settings)
{
}

QString LicenseManager::machineId() const
{
    QFile file("/etc/machine-id");
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        SP_LOG_ERROR("LicenseManager: failed to read /etc/machine-id");
        return QString();
    }
    QTextStream in(&file);
    QString id = in.readLine().trimmed();
    file.close();
    return id;
}

QString LicenseManager::machineIdShort() const
{
    return machineId().left(8).toUpper();
}

QString LicenseManager::computeHash(const QString &input) const
{
    QByteArray hash = QCryptographicHash::hash(
        input.toUtf8(), QCryptographicHash::Sha256);
    return QString(hash.toHex()).left(8).toUpper();
}

bool LicenseManager::verifyCode(const QString &licenseCode, const QString &expireDateStr) const
{
    QString mid = machineIdShort();
    if (mid.isEmpty())
        return false;

    QString code = licenseCode.toUpper();
    QString candidate;
    if (expireDateStr == "FOREVER")
        candidate = mid + "SPXM" + "FOREVERSPLIC";
    else
        candidate = mid + "SPXM" + expireDateStr;

    return computeHash(candidate) == code;
}

QDate LicenseManager::validateCode(const QString &licenseCode) const
{
    QString mid = machineIdShort();
    if (mid.isEmpty()) {
        SP_LOG_WARN("LicenseManager::validateCode - machine ID is empty, cannot validate");
        return QDate();
    }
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
    SP_LOG_WARN(QString("LicenseManager::validateCode - invalid code for machine [%1]").arg(mid));
    return QDate(); // invalid
}

LicenseManager::LicenseStatus LicenseManager::checkLicense() const
{
    QString code = _settings->value("License/licenseCode").toString();
    if (code.isEmpty()) {
        SP_LOG_INFO("LicenseManager::checkLicense - no license code stored");
        return Invalid;
    }

    QString expireDateStr = _settings->value("License/expireDate").toString();
    if (expireDateStr.isEmpty()) {
        SP_LOG_WARN("LicenseManager::checkLicense - no expire date stored");
        return Invalid;
    }

    // Quick verify the stored code + expireDate against current machine ID
    if (!verifyCode(code, expireDateStr)) {
        SP_LOG_WARN(QString("LicenseManager::checkLicense - stored code does not match this machine [%1]")
                    .arg(machineIdShort()));
        return Invalid;
    }

    if (expireDateStr == "FOREVER")
        return Forever;

    QDate expire = QDate::fromString(expireDateStr, "yyyyMMdd");
    if (!expire.isValid()) {
        SP_LOG_WARN("LicenseManager::checkLicense - invalid expire date in settings");
        return Invalid;
    }

    if (QDate::currentDate() > expire) {
        SP_LOG_INFO(QString("LicenseManager::checkLicense - license expired on %1")
                    .arg(expire.toString("yyyy-MM-dd")));
        return Expired;
    }

    return Valid;
}

int LicenseManager::daysRemaining() const
{
    QString code = _settings->value("License/licenseCode").toString();
    QString expireDateStr = _settings->value("License/expireDate").toString();
    if (code.isEmpty() || expireDateStr.isEmpty())
        return 0;

    if (!verifyCode(code, expireDateStr))
        return 0;

    if (expireDateStr == "FOREVER")
        return -1;

    QDate expire = QDate::fromString(expireDateStr, "yyyyMMdd");
    if (!expire.isValid())
        return 0;

    int remaining = QDate::currentDate().daysTo(expire);
    return remaining > 0 ? remaining : 0;
}

QDate LicenseManager::expireDate() const
{
    QString code = _settings->value("License/licenseCode").toString();
    QString expireDateStr = _settings->value("License/expireDate").toString();
    if (code.isEmpty() || expireDateStr.isEmpty())
        return QDate();

    if (!verifyCode(code, expireDateStr))
        return QDate();

    if (expireDateStr == "FOREVER")
        return QDate();

    return QDate::fromString(expireDateStr, "yyyyMMdd");
}

bool LicenseManager::activate(const QString &licenseCode)
{
    QDate expDate = validateCode(licenseCode);
    if (!expDate.isValid()) {
        SP_LOG_WARN(QString("LicenseManager::activate - activation failed for machine [%1]")
                    .arg(machineIdShort()));
        return false;
    }

    QString expireDateStr;
    if (expDate == QDate(9999, 12, 31)) {
        expireDateStr = "FOREVER";
    } else {
        expireDateStr = expDate.toString("yyyyMMdd");
    }

    SP_LOG_INFO(QString("LicenseManager::activate - activated for machine [%1], expireDate=%2")
                .arg(machineIdShort()).arg(expireDateStr));
    _settings->setValue("License/licenseCode", licenseCode.toUpper());
    _settings->setValue("License/expireDate", expireDateStr);
    _settings->remove("License/activationDate");
    _settings->remove("License/expireDays");
    _settings->sync();
    return true;
}
