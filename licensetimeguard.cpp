/**************************************************************************
**
** Copyright (C) 2026 Wuxi Speedpro Ltd.
** Contact: http://www.speedpro.cn/
**
** This file (licensetimeguard.cpp) is part of the Speedpro Venus project.
**
**************************************************************************/
#include "licensetimeguard.h"
#include "licensemanager.h"
#include <QFile>
#include <QTextStream>
#include <QDataStream>
#include <QMessageAuthenticationCode>
#include <QDebug>
#include <QDir>
#include "libs/log4qt/inc.h"

// The runtime file stores the last-known system time.
// Format: two lines — ISO datetime string, then its HMAC for integrity.
static const char * RUNTIME_FILENAME = ".sp_calib.dat";
static const int TIMER_INTERVAL_MS = 2 * 60 * 1000; // 2 minutes
static const int TIME_DRIFT_TOLERANCE_SECS = 5 * 60; // allow 5 minutes backward drift (NTP)
static const QByteArray HMAC_KEY = QByteArrayLiteral("SPXM_TIME_GUARD_KEY");

static QByteArray computeHmac(const QByteArray &data)
{
    return QMessageAuthenticationCode::hash(data, HMAC_KEY, QCryptographicHash::Sha256).toHex();
}

static const int ACTIVATION_MIN_INTERVAL_SECS = 110; // ~2 minutes

LicenseTimeGuard::LicenseTimeGuard(LicenseManager *licenseManager, QObject *parent)
    : QObject(parent)
    , _timer(new QTimer(this))
    , _timeTampered(false)
    , _licenseManager(licenseManager)
{
    connect(_timer, &QTimer::timeout, this, &LicenseTimeGuard::writeCurrentTime);
}

LicenseTimeGuard::~LicenseTimeGuard()
{
    stop();
}

QString LicenseTimeGuard::runtimeFilePath() const
{
    return QApplication::applicationDirPath() + QDir::separator() + RUNTIME_FILENAME;
}

bool LicenseTimeGuard::hasRuntimeRecord() const
{
    return QFile::exists(runtimeFilePath());
}

bool LicenseTimeGuard::checkTimeIntegrity()
{
    if (!hasRuntimeRecord())
        return true; // No record yet — first run, nothing to compare

    QDateTime lastRecorded = readLastRecordedTime();
    if (!lastRecorded.isValid()) {
        // File is corrupt or tampered — treat as tampering
        qWarning() << "LicenseTimeGuard: runtime file is corrupt";
        _timeTampered = true;
        return false;
    }

    QDateTime now = QDateTime::currentDateTime();
    qint64 drift = now.secsTo(lastRecorded);
    if (drift > TIME_DRIFT_TOLERANCE_SECS) {
        qWarning() << "LicenseTimeGuard: system time" << now
                    << "is" << drift << "seconds earlier than last recorded runtime" << lastRecorded
                    << "— possible time tampering (tolerance:" << TIME_DRIFT_TOLERANCE_SECS << "s)";
        _timeTampered = true;
        return false;
    }

    return true;
}

bool LicenseTimeGuard::recordActivationTime()
{
    QDateTime now = QDateTime::currentDateTime();
    if (hasRuntimeRecord()) {
        QDateTime lastRecorded = readLastRecordedTime();
        if (lastRecorded.isValid()) {
            qint64 elapsed = lastRecorded.secsTo(now);
            if (elapsed < ACTIVATION_MIN_INTERVAL_SECS) {
                qWarning() << "LicenseTimeGuard: activation rejected, only"
                           << elapsed << "seconds since last record (need"
                           << ACTIVATION_MIN_INTERVAL_SECS << ")";
                return false;
            }
        }
    }
    writeTimeToFile(now);
    return true;
}

bool LicenseTimeGuard::isTimeTampered() const
{
    return _timeTampered;
}

void LicenseTimeGuard::start()
{
    // Write immediately on start, then every 2 minutes
    writeCurrentTime();
    _timer->start(TIMER_INTERVAL_MS);
}

void LicenseTimeGuard::stop()
{
    _timer->stop();
}

void LicenseTimeGuard::writeCurrentTime()
{
    QDateTime now = QDateTime::currentDateTime();

    // Runtime tampering check: detect if clock moved backwards since last write
    QDateTime lastRecorded = readLastRecordedTime();
    if (lastRecorded.isValid()) {
        qint64 drift = now.secsTo(lastRecorded);
        if (drift > TIME_DRIFT_TOLERANCE_SECS) {
            qWarning() << "LicenseTimeGuard: runtime time tampering detected —"
                       << "system time" << now << "is" << drift
                       << "seconds behind last recorded" << lastRecorded;
            _timeTampered = true;
            _timer->stop();
            emit timeTamperingDetected();
            return;
        }
    }

    writeTimeToFile(now);

    // Calculate and emit remaining license days
    if (_licenseManager) {
        int daysLeft = _licenseManager->daysRemaining();
        emit daysRemainingUpdated(daysLeft);
    }
}

QDateTime LicenseTimeGuard::readLastRecordedTime() const
{
    QFile file(runtimeFilePath());
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
        return QDateTime();

    QTextStream in(&file);
    QString dateStr = in.readLine().trimmed();
    QString hmacStr = in.readLine().trimmed();
    file.close();

    if (dateStr.isEmpty() || hmacStr.isEmpty())
        return QDateTime();

    // Verify integrity
    QByteArray expectedHmac = computeHmac(dateStr.toUtf8());
    if (hmacStr.toUtf8() != expectedHmac) {
        qWarning() << "LicenseTimeGuard: runtime file integrity check failed";
        return QDateTime();
    }

    return QDateTime::fromString(dateStr, Qt::ISODate);
}

void LicenseTimeGuard::writeTimeToFile(const QDateTime &dt)
{
    // Atomic write: write to temp file then rename to prevent corruption on crash/power loss
    QString target = runtimeFilePath();
    QString tmpPath = target + ".tmp";

    QFile file(tmpPath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text | QIODevice::Truncate)) {
        qWarning() << "LicenseTimeGuard: failed to write runtime file:" << file.errorString();
        return;
    }

    QString dateStr = dt.toString(Qt::ISODate);
    QByteArray hmac = computeHmac(dateStr.toUtf8());

    QTextStream out(&file);
    out << dateStr << "\n";
    out << QString::fromUtf8(hmac) << "\n";
    out.flush();
    file.close();

    // Remove old file and rename temp to target (atomic on most filesystems)
    QFile::remove(target);
    QFile::rename(tmpPath, target);
}
