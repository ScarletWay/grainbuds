/**************************************************************************
**
** Copyright (C) 2018 Wuxi Speedpro Ltd.
** Contact: http://www.speedpro.cn/
**
** This file (imagehandler.h) is part of the Speedpro Venus project.
**
** ImageHandler handles asynchronous image persistence and display
** conversion. It runs on a dedicated low-priority thread so that
** saving never blocks the inspection pipeline.
**
**************************************************************************/
#ifndef IMAGEHANDLER_H
#define IMAGEHANDLER_H

#include <QObject>
#include <QThread>
#include <QImage>
#include <atomic>
#include "algoadapter.h"
#include "grainbudsconstants.h"
#include "settingsdialog.h"

// For levelToBit() — defined in settingsdialog.h

namespace Speedpro { namespace Venus { namespace GrainBuds {

struct SaveImageRequest
{
    QByteArray imageData;   // owned copy of the pixel buffer
    int32_t    nWidth;
    int32_t    nHeight;
    ALGO_TYPE  type;
    CameraSource cameraSource;
    QString    chainName;
    QString    savePath;    // ramdisk directory
    int        runtimeIndex = 0;       // capture-pair sequence used for ramdisk filenames
    bool       isDefectSave = false;  // true = deferred defect-only save
    int        algoLevel = 0;         // algo result level (for defect filename)
};

/// Performs blocking cv::imwrite on a dedicated thread so it never stalls display.
class DiskWriter : public QObject
{
    Q_OBJECT
public:
    explicit DiskWriter(QObject *parent = nullptr) : QObject(parent) {}
public slots:
    void saveImage(const QByteArray &data, int width, int height, const QString &filePath);
};

class ImageHandler : public QObject
{
    Q_OBJECT
public:
    explicit ImageHandler(QObject *parent = nullptr);
    ~ImageHandler();

    /// Start the internal worker thread (LowPriority).
    void start();
    /// Stop the worker thread gracefully.
    void stop();

    void setImageSaveLevelMask(CameraSource src, int levelMask);

signals:
    /// Emitted after processing, carrying the display-ready QImage.
    void imageReady(CameraSource src, const QImage &image, ALGO_TYPE type);
    /// Internal: schedule a disk write on the disk-writer thread.
    void diskWriteRequested(const QByteArray &data, int width, int height, const QString &filePath);

public slots:
    /// Receives a new image request: save to ramdisk, optionally to local disk, emit QImage.
    void handleImage(const SaveImageRequest &req);

private:
    QThread _workerThread;
    QThread _diskWriteThread;
    DiskWriter *_diskWriter = nullptr;
    std::atomic<int> _saveLevelMask[2];  // stores level bitmask; atomic for cross-thread safety
};

} } }

Q_DECLARE_METATYPE(Speedpro::Venus::GrainBuds::SaveImageRequest)

#endif // IMAGEHANDLER_H
