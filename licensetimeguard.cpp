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
#include <QFileInfo>
#include <QtGlobal>
#if defined(Q_OS_UNIX)
#include <errno.h>
#include <fcntl.h>
#include <unistd.h>
#endif
#include "loggingmanager.h"

// The runtime file stores the last-known system time.
// Format: two lines — ISO datetime string, then its HMAC for integrity.
static const char * RUNTIME_FILENAME = ".sp_calib.dat";
static const int TIMER_INTERVAL_MS = 2 * 60 * 1000; // 2 minutes
static const int TIME_DRIFT_TOLERANCE_SECS = 5 * 60; // allow 5 minutes backward drift (NTP)
static const QByteArray HMAC_KEY = QByteArrayLiteral("SPXM_TIME_GUARD_KEY");

struct RuntimeRecord
{
    QString path;
    QDateTime recordedAt;
    bool exists;
    bool valid;

    RuntimeRecord()
        : exists(false)
        , valid(false)
    {
    }
};

static QByteArray computeHmac(const QByteArray &data)
{
    return QMessageAuthenticationCode::hash(data, HMAC_KEY, QCryptographicHash::Sha256).toHex();
}

static RuntimeRecord readRuntimeRecordFile(const QString &path)
{
    RuntimeRecord record;
    record.path = path;
    record.exists = QFile::exists(path);
    if (!record.exists)
        return record;

    QFile file(path);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        qWarning() << "LicenseTimeGuard: failed to open runtime file" << path << ':' << file.errorString();
        return record;
    }

    QTextStream in(&file);
    QString dateStr = in.readLine().trimmed();
    QString hmacStr = in.readLine().trimmed();
    file.close();

    if (dateStr.isEmpty() || hmacStr.isEmpty()) {
        qWarning() << "LicenseTimeGuard: runtime file is incomplete:" << path;
        return record;
    }

    const QByteArray expectedHmac = computeHmac(dateStr.toUtf8());
    if (hmacStr.toUtf8() != expectedHmac) {
        qWarning() << "LicenseTimeGuard: runtime file integrity check failed:" << path;
        return record;
    }

    const QDateTime parsed = QDateTime::fromString(dateStr, Qt::ISODate);
    if (!parsed.isValid()) {
        qWarning() << "LicenseTimeGuard: runtime file timestamp is invalid:" << path << dateStr;
        return record;
    }

    record.recordedAt = parsed;
    record.valid = true;
    return record;
}

static bool isRecordReasonable(const RuntimeRecord &record, const QDateTime &now)
{
    if (!record.valid)
        return false;

    return now.secsTo(record.recordedAt) <= TIME_DRIFT_TOLERANCE_SECS;
}

static RuntimeRecord pickBestRuntimeRecord(const RuntimeRecord &mainRecord,
                                           const RuntimeRecord &tmpRecord,
                                           const QDateTime &now)
{
    const bool mainOk = isRecordReasonable(mainRecord, now);
    const bool tmpOk = isRecordReasonable(tmpRecord, now);

    if (mainOk && tmpOk)
        return mainRecord.recordedAt >= tmpRecord.recordedAt ? mainRecord : tmpRecord;

    if (mainOk)
        return mainRecord;

    if (tmpOk)
        return tmpRecord;

    return RuntimeRecord();
}

static bool fsyncDirectoryForPath(const QString &filePath)
{
#if defined(Q_OS_UNIX)
    const QString dirPath = QFileInfo(filePath).absolutePath();
    const QByteArray encodedDir = QFile::encodeName(dirPath);
    const int dirFd = ::open(encodedDir.constData(), O_RDONLY | O_DIRECTORY);
    if (dirFd < 0) {
        qWarning() << "LicenseTimeGuard: failed to open runtime directory for fsync:" << dirPath << strerror(errno);
        return false;
    }

    const bool ok = (::fsync(dirFd) == 0);
    if (!ok)
        qWarning() << "LicenseTimeGuard: failed to fsync runtime directory:" << dirPath << strerror(errno);
    ::close(dirFd);
    return ok;
#else
    Q_UNUSED(filePath);
    return true;
#endif
}

static bool fsyncOpenFile(QFile &file, const QString &path)
{
    if (!file.flush()) {
        qWarning() << "LicenseTimeGuard: failed to flush runtime file:" << path << file.errorString();
        return false;
    }

#if defined(Q_OS_UNIX)
    const int fd = file.handle();
    if (fd < 0) {
        qWarning() << "LicenseTimeGuard: failed to get file descriptor for runtime file:" << path;
        return false;
    }

    if (::fsync(fd) != 0) {
        qWarning() << "LicenseTimeGuard: failed to fsync runtime file:" << path << strerror(errno);
        return false;
    }
#else
    Q_UNUSED(path);
#endif

    return true;
}

static bool replaceRuntimeFileAtomically(const QString &fromPath,
                                         const QString &toPath,
                                         bool syncDirectory)
{
#if defined(Q_OS_UNIX)
    const QByteArray encodedFrom = QFile::encodeName(fromPath);
    const QByteArray encodedTo = QFile::encodeName(toPath);
    if (::rename(encodedFrom.constData(), encodedTo.constData()) != 0) {
        qWarning() << "LicenseTimeGuard: failed to replace runtime file:" << fromPath << "->" << toPath << strerror(errno);
        return false;
    }

    return !syncDirectory || fsyncDirectoryForPath(toPath);
#else
    QFile::remove(toPath);
    if (!QFile::rename(fromPath, toPath)) {
        qWarning() << "LicenseTimeGuard: failed to replace runtime file:" << fromPath << "->" << toPath;
        return false;
    }
    return true;
#endif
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
    const QString target = runtimeFilePath();
    return QFile::exists(target) || QFile::exists(target + ".tmp");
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
    writeTimeToFile(now, true);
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

    writeTimeToFile(now, false);

    // Calculate and emit remaining license days
    if (_licenseManager) {
        int daysLeft = _licenseManager->daysRemaining();
        emit daysRemainingUpdated(daysLeft);
    }
}

QDateTime LicenseTimeGuard::readLastRecordedTime() const
{
    const QString target = runtimeFilePath();
    const RuntimeRecord mainRecord = readRuntimeRecordFile(target);
    const RuntimeRecord tmpRecord = readRuntimeRecordFile(target + ".tmp");
    const RuntimeRecord bestRecord = pickBestRuntimeRecord(mainRecord, tmpRecord,
                                                           QDateTime::currentDateTime());

    if (bestRecord.valid) {
        if (bestRecord.path != target) {
            qWarning() << "LicenseTimeGuard: using runtime recovery record from" << bestRecord.path;
        }
        return bestRecord.recordedAt;
    }

    if (mainRecord.exists || tmpRecord.exists) {
        qWarning() << "LicenseTimeGuard: no valid runtime record found in" << target
                   << "or" << target + ".tmp";
    }

    return QDateTime();
}

void LicenseTimeGuard::writeTimeToFile(const QDateTime &dt, bool syncDirectory)
{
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

    if (!fsyncOpenFile(file, tmpPath)) {
        file.close();
        return;
    }

    file.close();

    if (!replaceRuntimeFileAtomically(tmpPath, target, syncDirectory))
        qWarning() << "LicenseTimeGuard: runtime file replace did not complete cleanly";
}
