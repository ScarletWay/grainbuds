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
#include <opencv2/opencv.hpp>

using namespace Speedpro::Venus::GrainBuds;

ImageHandler::ImageHandler(QObject *parent) : QObject(parent)
{
    qRegisterMetaType<SaveImageRequest>("SaveImageRequest");
    qRegisterMetaType<SaveImageRequest>("SaveImageRequest &");
}

ImageHandler::~ImageHandler()
{
    stop();
}

void ImageHandler::start()
{
    this->moveToThread(&_workerThread);
    _workerThread.start(QThread::LowPriority);
}

void ImageHandler::stop()
{
    if (_workerThread.isRunning())
    {
        _workerThread.quit();
        _workerThread.wait();
    }
}

void ImageHandler::setImageSaveMode(CameraSource src, ImageSaveMode mode)
{
    _saveMode[src] = mode;
}

void ImageHandler::handleImage(const SaveImageRequest &req)
{
    if (req.imageData.isEmpty())
        return;

    cv::Mat img(req.nHeight, req.nWidth, CV_8UC3,
                const_cast<char*>(req.imageData.data()));

    QString typeName = (req.type == ALGO_TYPE::AM) ? "am" : "ac";
    QString fileName = QString("chain%1_%2.tif").arg(req.chainName.toLower(), typeName);

    // 1. Always save to ramdisk
    if (!req.savePath.isEmpty())
    {
        QDir ramDir(req.savePath);
        if (!ramDir.exists())
            ramDir.mkpath(".");
        QString ramFilePath = ramDir.filePath(fileName);
        cv::imwrite(ramFilePath.toStdString(), img);
    }

    // 2. Optionally save to local disk based on user's save mode
    ImageSaveMode mode = _saveMode[req.cameraSource];
    if (mode != ImageSave_None)
    {
        QString localBase = QCoreApplication::applicationDirPath() + "/images/"
                          + req.chainName.toLower() + "/"
                          + QDate::currentDate().toString("yyyy-MM-dd");
        QDir localDir(localBase);
        if (!localDir.exists())
            localDir.mkpath(".");

        QString ts = QDateTime::currentDateTime().toString("HHmmss_zzz");
        QString localFileName = QString("chain%1_%2_%3.tif").arg(req.chainName.toLower(), typeName, ts);
        QString localFilePath = localDir.filePath(localFileName);
        cv::imwrite(localFilePath.toStdString(), img);
    }

    // 3. Convert to QImage and emit for display
    QImage image((const uchar*)img.data, img.cols, img.rows, img.step, QImage::Format_RGB888);
    image = image.rgbSwapped().copy(); // deep copy; cv::Mat goes out of scope
    emit imageReady(req.cameraSource, image, req.type);
}
