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

LicenseManager::LicenseManager(QSettings *settings, QObject *parent)
    : QObject(parent)
    , _settings(settings)
{
}

QString LicenseManager::machineId() const
{
    QFile file("/etc/machine-id");
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
        return QString();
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

int LicenseManager::validateCode(const QString &licenseCode) const
{
    QString mid = machineIdShort();
    if (mid.isEmpty())
        return 0;
    QString code = licenseCode.toUpper();
    // Try 1..720 days
    for (int days = 1; days <= 720; ++days) {
        QString candidate = mid + "SPXM" + QString::number(days) + "Days";
        if (computeHash(candidate) == code)
            return days;
    }
    // Try forever
    QString foreverCandidate = mid + "SPXM" + "FOREVERSPLIC";
    if (computeHash(foreverCandidate) == code)
        return -1; // forever
    return 0; // invalid
}

LicenseManager::LicenseStatus LicenseManager::checkLicense() const
{
    QString code = _settings->value("License/licenseCode").toString();
    if (code.isEmpty())
        return Invalid;

    int expireDays = _settings->value("License/expireDays", 0).toInt();
    if (expireDays == -1)
        return Forever;

    QDate activation = QDate::fromString(
        _settings->value("License/activationDate").toString(), "yyyy-MM-dd");
    if (!activation.isValid())
        return Invalid;

    QDate expire = activation.addDays(expireDays);
    if (QDate::currentDate() > expire)
        return Expired;

    return Valid;
}

int LicenseManager::daysRemaining() const
{
    LicenseStatus st = checkLicense();
    if (st == Forever)
        return -1;
    if (st != Valid)
        return 0;

    QDate activation = QDate::fromString(
        _settings->value("License/activationDate").toString(), "yyyy-MM-dd");
    int expireDays = _settings->value("License/expireDays", 0).toInt();
    QDate expire = activation.addDays(expireDays);
    int remaining = QDate::currentDate().daysTo(expire);
    return remaining > 0 ? remaining : 0;
}

QDate LicenseManager::expireDate() const
{
    LicenseStatus st = checkLicense();
    if (st == Forever || st == Invalid)
        return QDate();

    QDate activation = QDate::fromString(
        _settings->value("License/activationDate").toString(), "yyyy-MM-dd");
    int expireDays = _settings->value("License/expireDays", 0).toInt();
    return activation.addDays(expireDays);
}

bool LicenseManager::activate(const QString &licenseCode)
{
    int days = validateCode(licenseCode);
    if (days == 0)
        return false;

    _settings->setValue("License/licenseCode", licenseCode.toUpper());
    _settings->setValue("License/activationDate",
                        QDate::currentDate().toString("yyyy-MM-dd"));
    _settings->setValue("License/expireDays", days);
    _settings->sync();
    return true;
}
