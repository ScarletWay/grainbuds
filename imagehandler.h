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
#include "algoadapter.h"
#include "grainbudsconstants.h"
#include "settingsdialog.h"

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
    bool       isDefectSave = false;  // true = deferred defect-only save
    int        algoLevel = 0;         // algo result level (for defect filename)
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

    void setImageSaveMode(CameraSource src, ImageSaveMode mode);

signals:
    /// Emitted after processing, carrying the display-ready QImage.
    void imageReady(CameraSource src, const QImage &image, ALGO_TYPE type);

public slots:
    /// Receives a new image request: save to ramdisk, optionally to local disk, emit QImage.
    void handleImage(const SaveImageRequest &req);

private:
    QThread _workerThread;
    ImageSaveMode _saveMode[2] = { ImageSave_None, ImageSave_None };
};

} } }

Q_DECLARE_METATYPE(Speedpro::Venus::GrainBuds::SaveImageRequest)

#endif // IMAGEHANDLER_H
