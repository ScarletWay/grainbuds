/**************************************************************************
**
** Copyright (C) 2026 Wuxi Speedpro Ltd.
** Contact: http://www.speedpro.cn/
**
** This file (licensetimeguard.h) is part of the Speedpro Venus project.
**
**************************************************************************/
#ifndef LICENSETIMEGUARD_H
#define LICENSETIMEGUARD_H

#include <QObject>
#include <QTimer>
#include <QDateTime>
#include <QDir>
#include <QApplication>

class LicenseManager;

class LicenseTimeGuard : public QObject
{
    Q_OBJECT

public:
    explicit LicenseTimeGuard(LicenseManager *licenseManager = nullptr, QObject *parent = nullptr);
    ~LicenseTimeGuard();

    // Check if system time is valid on startup.
    // Returns true if OK, false if time tampering detected.
    bool checkTimeIntegrity();

    // Record current time immediately (call when a license code is activated).
    // Returns false if current time is not at least ~2 minutes after the last record.
    bool recordActivationTime();

    // Start the background timer that writes time every 2 minutes.
    void start();

    // Stop the background timer.
    void stop();

    // Returns true if the runtime file exists (i.e. license was activated before).
    bool hasRuntimeRecord() const;

    // Returns true if time tampering was detected on startup.
    bool isTimeTampered() const;

signals:
    void timeTamperingDetected();
    void daysRemainingUpdated(int daysLeft);

private slots:
    void writeCurrentTime();

private:
    QDateTime readLastRecordedTime() const;
    void writeTimeToFile(const QDateTime &dt, bool syncDirectory);
    QString runtimeFilePath() const;

    QTimer *_timer;
    bool _timeTampered;
    LicenseManager *_licenseManager;
};

#endif // LICENSETIMEGUARD_H
