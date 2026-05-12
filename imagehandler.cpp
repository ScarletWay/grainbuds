/**************************************************************************
**
** Copyright (C) 2018 Wuxi Speedpro Ltd.
** Contact: http://www.speedpro.cn/
**
** This file (imagehandler.cpp) is part of the Speedpro Venus project.
**
**************************************************************************/
#include "imagehandler.h"
#include "Common.h"
#include <QDir>
#include <QCoreApplication>
#include <QDateTime>
#include <QFileInfo>
#include <opencv2/opencv.hpp>

using namespace Speedpro::Venus::GrainBuds;

// --- DiskWriter (runs on its own thread) ---

void DiskWriter::saveImage(const QByteArray &data, int width, int height, const QString &filePath)
{
    QFileInfo fileInfo(filePath);
    QDir dir = fileInfo.dir();
    if (!dir.exists() && !dir.mkpath("."))
    {
        SP_LOG_WARN("Failed to create image directory: " + dir.absolutePath());
        return;
    }

    cv::Mat img(height, width, CV_8UC3, const_cast<char*>(data.data()));
    if (!cv::imwrite(filePath.toStdString(), img))
        SP_LOG_WARN("Failed to write image: " + filePath);
}

// --- ImageHandler ---

ImageHandler::ImageHandler(QObject *parent) : QObject(parent)
{
    qRegisterMetaType<SaveImageRequest>("SaveImageRequest");
    qRegisterMetaType<SaveImageRequest>("SaveImageRequest &");
    qRegisterMetaType<CameraSource>("CameraSource");

    _saveLevelMask[0].store(0);
    _saveLevelMask[1].store(0);

    _diskWriter = new DiskWriter();
    _diskWriter->moveToThread(&_diskWriteThread);
    connect(&_diskWriteThread, &QThread::finished, _diskWriter, &QObject::deleteLater);
    connect(this, &ImageHandler::diskWriteRequested, _diskWriter, &DiskWriter::saveImage, Qt::QueuedConnection);
}

ImageHandler::~ImageHandler()
{
    stop();
}

void ImageHandler::start()
{
    this->moveToThread(&_workerThread);
    _workerThread.start(QThread::LowPriority);
    _diskWriteThread.start(QThread::LowPriority);
}

void ImageHandler::stop()
{
    if (_workerThread.isRunning())
    {
        _workerThread.quit();
        _workerThread.wait();
    }
    if (_diskWriteThread.isRunning())
    {
        _diskWriteThread.quit();
        _diskWriteThread.wait();
    }
}

void ImageHandler::setImageSaveLevelMask(CameraSource src, int levelMask)
{
    _saveLevelMask[src].store(levelMask);
}

void ImageHandler::handleImage(const SaveImageRequest &req)
{
    if (req.imageData.isEmpty())
        return;

    cv::Mat img(req.nHeight, req.nWidth, CV_8UC3,
                const_cast<char*>(req.imageData.data()));

    QString typeName = (req.type == ALGO_TYPE::AM) ? "am" : "ac";
    QString fileName = QString("chain%1_%2_%3.tif")
                       .arg(req.chainName.toLower())
                       .arg(typeName)
                       .arg(req.runtimeIndex, 2, 10, QChar('0'));

    // 1. Always save to ramdisk and emit for display (skip for deferred defect saves)
    if (!req.isDefectSave)
    {
        QImage image((const uchar*)img.data, img.cols, img.rows, img.step, QImage::Format_RGB888);
        image = image.rgbSwapped().copy(); // deep copy; cv::Mat goes out of scope
        emit imageReady(req.cameraSource, image, req.type);

        if (!req.savePath.isEmpty())
        {
            QDir ramDir(req.savePath);
            QString ramFilePath = ramDir.filePath(fileName);
            emit diskWriteRequested(req.imageData, req.nWidth, req.nHeight, ramFilePath);
        }
    }

    // 2. Optionally save to local disk (non-blocking — delegated to DiskWriter thread)
    int mask = _saveLevelMask[req.cameraSource].load();
    bool shouldSaveLocal = false;
    if (req.isDefectSave) {
        // Deferred save after algo: check if this level's checkbox is enabled
        shouldSaveLocal = (mask & levelToBit(req.algoLevel)) != 0;
    } else {
        // Normal flow (before algo): save only when ALL levels are enabled
        shouldSaveLocal = (mask == LevelMask_All);
    }

    if (shouldSaveLocal)
    {
        QString localBase = QCoreApplication::applicationDirPath() + "/images/"
                          + req.chainName.toLower() + "/"
                          + QDate::currentDate().toString("yyyy-MM-dd") + "/"
                          + typeName;
        QDir localDir(localBase);

        QString ts = QDateTime::currentDateTime().toString("HHmmss_zzz");
        QString localFileName;
        if (req.isDefectSave)
            localFileName = QString("chain%1_%2_defect_%3_%4.tif").arg(req.chainName.toLower(), typeName, QString::number(req.algoLevel), ts);
        else
            localFileName = QString("chain%1_%2_%3.tif").arg(req.chainName.toLower(), typeName, ts);
        QString localFilePath = localDir.filePath(localFileName);

        // Delegate blocking cv::imwrite to the disk-writer thread
        emit diskWriteRequested(req.imageData, req.nWidth, req.nHeight, localFilePath);
    }
}
