/**************************************************************************
**
** Copyright (C) 2018 Wuxi Speedpro Ltd.
** Contact: http://www.speedpro.cn/
**
** This file (net_ftpuploader.cpp) is part of the Speedpro Venus project.
**
**************************************************************************/
#include "net_ftpuploader.h"
#include <opencv2/opencv.hpp>
#include <opencv2/core.hpp>
#include <opencv2/highgui/highgui.hpp>
#include <opencv2/imgproc/imgproc.hpp>
#include <GxIAPI.h>
#include <QImage>

#define MAX_QUEUE_CNT 100

#define STR_LIST_LINE "kfs_image/autumnbegins/"
#define STR_LIST_PIC_PATH "kfs_image/autumnbegins/%0"
#define STR_UPLOAD_PATH "kfs_image/autumnbegins/%0/%1/"
#define SMB_UPLOAD_PATH "/mnt/kfs_image/grainbuds/%1/%2/%3/%4/"

using namespace Speedpro::Venus::Adapter;

net_FtpUploader::net_FtpUploader() : net_adapter()
{
}

net_FtpUploader::~net_FtpUploader()
{
    delete _nam;

}

void net_FtpUploader::init(const net_parameter &)
{
    initObject();
}

void net_FtpUploader::initObject()
{
    //    _qFtp= new QFtp();
    //    connect(_qFtp,&QFtp::stateChanged,this,&net_FtpUploader::ftp_stateChanged);
    //    connect(_qFtp,&QFtp::listInfo,this,&net_FtpUploader::ftp_listInfo);
    //    connect(_qFtp,&QFtp::commandStarted,this,&net_FtpUploader::ftp_commandStarted);
    //    connect(_qFtp,&QFtp::commandFinished,this,&net_FtpUploader::ftp_commandFinished);


    //    _totalTryTimes = 0;
    //    _qFtp->connectToHost(SP_AUTUMNBEGINS_FTP_IP);
    //    while(!b_connect_finished)  			// while循环用来等待执行完成或者判断执行失败
    //    {
    //        ++_totalTryTimes;
    //        QApplication::processEvents();		// 用来保证槽函数可以执行到槽函数
    //        usleep(100 * 1000);

    //        if(_totalTryTimes >= 60)
    //        {
    //            //            resetFtp();						// 用来重置QFtp保证下次可以重新访问，执行操作
    //            _totalTryTimes = 0;
    //            SP_LOG_INFO(QString("connect ftp faile"));
    //            return ;
    //        }
    //    }

    //    _totalTryTimes = 0;
    //    _qFtp->login(SP_AUTUMNBEGINS_FTP_USER, SP_AUTUMNBEGINS_FTP_PASSWD);
    //    while(!b_login_finished)
    //    {
    //        ++_totalTryTimes;
    //        QApplication::processEvents();
    //        usleep(100000);

    //        if(_totalTryTimes >= 60)
    //        {
    //            //            resetFtp();
    //            _totalTryTimes = 0;
    //            SP_LOG_INFO(QString("login Ftp fail"));
    //            return;
    //        }
    //    }

    //    //build line
    //    if(!_lineName.isEmpty())
    //    {
    //        //list line dir
    //        _totalTryTimes = 0;
    //        _qFtp->list(STR_LIST_LINE);
    //        while(!b_list_finished)
    //        {
    //            ++_totalTryTimes;
    //            QApplication::processEvents();
    //            usleep(100000);

    //            if(_totalTryTimes >= 60)
    //            {
    //                //            resetFtp();
    //                _totalTryTimes = 0;
    //                SP_LOG_INFO(QString("list dir fail"));
    //                return;
    //            }
    //        }

    //        if(!_dirList.contains(_lineName))
    //        {
    //            b_creatdir = false;
    //            b_creatdir_finished = false;
    //            _qFtp->mkdir(QString(STR_LIST_LINE) + _lineName);
    //            while(!b_creatdir_finished)
    //            {
    //                ++_totalTryTimes;
    //                QApplication::processEvents();
    //                usleep(100000);

    //                if(_totalTryTimes >= 60)
    //                {
    //                    //            resetFtp();
    //                    _totalTryTimes = 0;
    //                    SP_LOG_INFO(QString("ftp 创建line目录失败"));
    //                    return;
    //                }
    //            }
    //        }

    //        QString folderName = QDateTime::currentDateTime().toString("yyyyMMdd");
    //        QString uploadPath = QString(STR_UPLOAD_PATH).arg(_lineName).arg(folderName);
    //        if(_curFolderName != folderName)
    //        {
    //            //list picture dir
    //            _totalTryTimes = 0;
    //            b_list_finished = false;
    //            _qFtp->list(QString(STR_LIST_PIC_PATH).arg(_lineName));
    //            while(!b_list_finished)
    //            {
    //                ++_totalTryTimes;
    //                QApplication::processEvents();
    //                usleep(100000);

    //                if(_totalTryTimes >= 60)
    //                {
    //                    //            resetFtp();
    //                    _totalTryTimes = 0;
    //                    SP_LOG_INFO(QString("list dir fail"));
    //                    return;
    //                }
    //            }

    //            if(!_dirList.contains(folderName))
    //            {
    //                _totalTryTimes = 0;
    //                b_creatdir_finished = false;
    //                _qFtp->mkdir(uploadPath);
    //                while(!b_creatdir_finished)
    //                {
    //                    ++_totalTryTimes;
    //                    QApplication::processEvents();
    //                    usleep(100000);

    //                    if(_totalTryTimes >= 60)
    //                    {
    //                        //            resetFtp();
    //                        _totalTryTimes = 0;
    //                        SP_LOG_INFO(QString("ftp 创建目录失败"));
    //                        return;
    //                    }
    //                }
    //            }
    //            _curFolderName = folderName;
    //        }
    //    }


    //    resetCount();
    //    _ip = SP_AUTUMNBEGINS_FTP_IP;
    //    QString user = SP_AUTUMNBEGINS_FTP_USER;
    //    QString pass = SP_AUTUMNBEGINS_FTP_PASSWD;

    //    _url = QUrl();
    //    _url.setScheme("ftp");
    //    _url.setPort(21);
    //    _url.setHost(_ip);
    //    _url.setUserName(user);
    //    _url.setPassword(pass);

    //    //    SP_LOG_INFO("ftp setting:" + _ip + user + pass);

    //    _nam=new QNetworkAccessManager();
    //    connect(_nam, &QNetworkAccessManager::finished, this, &net_FtpUploader::uploadDone);
    //    SP_LOG_INFO(QString("Thread object is started: %0 ").arg(this->metaObject()->className()));
}

void net_FtpUploader::execute(const net_parameter & p_)
{
    switch (p_.action()) {
    case NET_ACTIONS::RESET_COUNT:
        //        resetCount();
        break;
    case NET_ACTIONS::SAVE_IMAGE:
    {
        SP_LOG_DEBUG("save image");
        ImageInfo img;
        p_.getValue(NET_PARAS::IMAGEINFO_DATA, img);
        if(_saveBySmb)
        {
            QString folderName = img.time.toString("yyyyMMdd");
            QString uploadPath = QString(SMB_UPLOAD_PATH).arg(img.lineName).arg(SP_GRAINBUDS_CHAIN_NAME).arg(folderName).arg(QString(fn_type_map[img.type]));
            //            QString fileName;
            //            fileName = uploadPath + img.time.toString("hh_mm_ss.zzz") + "-" + QString(fn_type_map[img.type]) + ".tif";
            //            if(isDirExist(uploadPath))
            //            {
            //                cv::Mat mat;// = new Mat;
            //                cv::Mat tmp(img.height, img.width, CV_8UC1, (void*)img.imgdata);
            //                if (img.nPixelFormat == GX_PIXEL_FORMAT_BAYER_RG8)
            //                {
            //                    cv::cvtColor(tmp, mat, cv::COLOR_BayerRG2RGB);
            //                }
            //                else if (img.nPixelFormat == GX_PIXEL_FORMAT_BAYER_GB8)
            //                {
            //                    cv::cvtColor(tmp, mat, cv::COLOR_BayerGB2RGB);
            //                }
            //                else
            //                {
            //                    tmp.copyTo(mat);
            //                }
            //                cv::imwrite(fileName.toStdString(),mat);
            //            }
            //            else
            //                SP_LOG_WARN("远程图像文件夹创建失败");

            if(isDirExist(uploadPath))
            {
                outputCSV(uploadPath,img);
                writePic(uploadPath,img);
            }
            else
            {
                if(!createDir(uploadPath))
                {
                    SP_LOG_WARN("远程图像文件夹创建失败");
                }
            }

            delete img.imgdata;//拷贝完数据以后删除controller中分配的内存空间

        }
        else
        {
            _imgList.append(img);
            if(_uploadEnable && _curentInterval == 0)
            {
                saveImg(_imgList.takeFirst());
            }
        }
    }
        break;
    default:
        break;
    }
}


void net_FtpUploader::resetCount()
{
    if(_curentInterval <= 0)
    {
        _imgCnt = 0;
        _uploadEnable = true;
        _curentInterval =0;
    }
    else
    {
        _uploadEnable = false;
    }

}

void net_FtpUploader::uploadDone(QNetworkReply * reply)
{
    SaveImgResult imgRes;
    QString path = reply->url().path();
    int index = path.lastIndexOf("/");
    imgRes.fn = path.right(path.length() - index - 1);
    if(reply->error())
    {

        imgRes.isSuccess = false;
        SP_LOG_ERROR(reply->errorString());
        SP_LOG_WARN("FTP 上传失败!");
    }
    else
    {
        imgRes.isSuccess = true;
        SP_LOG_INFO("pic upload finished!");
    }
    reply->deleteLater();
    net_result res;
    res.setValue(NET_RESULTS::NET_RES_SAVE_IMG,imgRes);
    _curentInterval--;
    if(!_imgList.isEmpty())
        saveImg(_imgList.takeFirst());
}

void net_FtpUploader::saveImg(const ImageInfo & imgInfo)
{
    _imgCnt++;
    cv::Mat mat;// = new Mat;
    cv::Mat tmp(imgInfo.height, imgInfo.width, CV_8UC1, (void*)imgInfo.imgdata);
    if (imgInfo.nPixelFormat == GX_PIXEL_FORMAT_BAYER_RG8)
    {
        cv::cvtColor(tmp, mat, cv::COLOR_BayerRG2RGB);
    }
    else
    {
        tmp.copyTo(mat);
    }

    SP_LOG_INFO("拷贝完图像后释放controller中copy的图像空间");
    delete imgInfo.imgdata;//拷贝完数据以后删除controller中分配的内存空间
    printf("delete am:%p\n",imgInfo.imgdata);
    if(_lineName != imgInfo.lineName)
    {
        //list line dir
        _totalTryTimes = 0;
        _qFtp->list(STR_LIST_LINE);
        while(!b_list_finished)
        {
            ++_totalTryTimes;
            QApplication::processEvents();
            usleep(100000);

            if(_totalTryTimes >= 60)
            {
                //            resetFtp();
                _totalTryTimes = 0;
                SP_LOG_INFO(QString("list dir fail"));
                return;
            }
        }

        if(!_dirList.contains(imgInfo.lineName))
        {
            b_creatdir = false;
            b_creatdir_finished = false;
            _qFtp->mkdir(QString(STR_LIST_LINE) + imgInfo.lineName);
            while(!b_creatdir_finished)
            {
                ++_totalTryTimes;
                QApplication::processEvents();
                usleep(100000);

                if(_totalTryTimes >= 60)
                {
                    //            resetFtp();
                    _totalTryTimes = 0;
                    SP_LOG_INFO(QString("ftp 创建line目录失败"));
                    return;
                }
            }
        }

        _lineName = imgInfo.lineName;
    }

    QString folderName = imgInfo.time.toString("yyyyMMdd");
    QString uploadPath = QString(STR_UPLOAD_PATH).arg(_lineName).arg(folderName);
    if(_curFolderName != folderName)
    {
        //list picture dir
        _totalTryTimes = 0;
        b_list_finished = false;
        _qFtp->list(QString(STR_LIST_PIC_PATH).arg(_lineName));
        while(!b_list_finished)
        {
            ++_totalTryTimes;
            QApplication::processEvents();
            usleep(100000);

            if(_totalTryTimes >= 60)
            {
                //            resetFtp();
                _totalTryTimes = 0;
                SP_LOG_INFO(QString("list dir fail"));
                return;
            }
        }

        if(!_dirList.contains(folderName))
        {
            _totalTryTimes = 0;
            b_creatdir_finished = false;
            _qFtp->mkdir(uploadPath);
            while(!b_creatdir_finished)
            {
                ++_totalTryTimes;
                QApplication::processEvents();
                usleep(100000);

                if(_totalTryTimes >= 60)
                {
                    //            resetFtp();
                    _totalTryTimes = 0;
                    SP_LOG_INFO(QString("ftp 创建目录失败"));
                    return;
                }
            }
        }
        _curFolderName = folderName;
    }

    QString fileName;
    fileName = QString(fn_type_map[imgInfo.type]) + "-" + imgInfo.time.toString("hh_mm_ss.zzz") + ".bmp";

    if(_curFolderName != folderName)
    {
        if(!_dirList.contains(folderName))
        {
            _totalTryTimes = 0;
            _qFtp->mkdir(uploadPath);
            while(!b_creatdir_finished)
            {
                ++_totalTryTimes;
                QApplication::processEvents();
                usleep(100000);

                if(_totalTryTimes >= 60)
                {
                    //            resetFtp();
                    _totalTryTimes = 0;
                    SP_LOG_INFO(QString("ftp 创建目录失败"));
                    return;
                }
            }
        }
    }

    _url.setPath(uploadPath + fileName);
    QImage qimg((const unsigned char*)mat.data, mat.cols, mat.rows, mat.step,QImage::Format_Grayscale8);
    QByteArray arr;
    QBuffer buffer(&arr);
    buffer.open(QIODevice::WriteOnly);
    qimg.save(&buffer, "bmp");
    buffer.close();
    _nam->put(QNetworkRequest(_url),arr);
    _curentInterval++;

}

void net_FtpUploader::readReady()
{
    SP_LOG_INFO(_myNetworkReply->readAll());
}


void net_FtpUploader::ftp_listInfo(const QUrlInfo& info_)
{
    if(info_.isDir())
    {
        SP_LOG_INFO(info_.name() + " is a dir");
        _dirList.push_back(info_.name());
    }
    else
        SP_LOG_INFO(info_.name());

}

void net_FtpUploader::resetFtp()
{
    // 第一次连接不执行该操作，主要用来清楚上次一次的连接，防止是真卡了或者还有正在执行的操作
    if(!b_FirstOK)
    {
        disconnect(_qFtp,&QFtp::stateChanged,this,&net_FtpUploader::ftp_stateChanged);
        disconnect(_qFtp,&QFtp::listInfo,this,&net_FtpUploader::ftp_listInfo);
        disconnect(_qFtp,&QFtp::commandStarted,this,&net_FtpUploader::ftp_commandStarted);
        disconnect(_qFtp,&QFtp::commandFinished,this,&net_FtpUploader::ftp_commandFinished);
        _qFtp->state();
        _qFtp->abort();
        _qFtp->deleteLater();
        _qFtp = nullptr;
    }
    _qFtp = new QFtp();
    connect(_qFtp,&QFtp::stateChanged,this,&net_FtpUploader::ftp_stateChanged);
    connect(_qFtp,&QFtp::listInfo,this,&net_FtpUploader::ftp_listInfo);
    connect(_qFtp,&QFtp::commandStarted,this,&net_FtpUploader::ftp_commandStarted);
    connect(_qFtp,&QFtp::commandFinished,this,&net_FtpUploader::ftp_commandFinished);
}

void net_FtpUploader::ftp_commandStarted(int cmd_)
{
    Q_UNUSED(cmd_);
    if(_qFtp->currentCommand() == QFtp::ConnectToHost){
        SP_LOG_INFO("正在连接到ftp服务器…");
    }
    else if (_qFtp->currentCommand() == QFtp::Login){
        SP_LOG_INFO("正在登录ftp服务器…");
    }
    else if(_qFtp->currentCommand() == QFtp::List)
    {
        SP_LOG_INFO("正在list ftp目录...");
    }
    else if (_qFtp->currentCommand() == QFtp::Close){
        SP_LOG_INFO("正在关闭ftp连接…");
    }
    else
    {

    }

}

void net_FtpUploader::ftp_commandFinished(int cmd_, bool error)
{
    Q_UNUSED(cmd_);

    if(_qFtp->currentCommand() == QFtp::ConnectToHost)
    {
        if(error)
        {
            SP_LOG_ERROR("连接ftp服务器出现错误：%1" + _qFtp->errorString());
            b_connect = false;
        }
        else
        {
            SP_LOG_INFO("连接到ftp服务器成功");
            b_connect = true;
        }
        b_connect_finished = true;
    }
    else if(_qFtp->currentCommand() == QFtp::Login)
    {
        if(error)
        {
            SP_LOG_ERROR(tr("登录ftp服务器出现错误：%1").arg(_qFtp->errorString()));
            b_login = false;
        }
        else
        {
            SP_LOG_INFO("登录ftp服务器成功");
            b_login = true;
        }
        b_login_finished = true;
    }
    else if(_qFtp->currentCommand() == QFtp::List)//处理list命令完成时的情况：
    {
        if(error)
        {
            SP_LOG_ERROR(tr("ftp List command fail"));
            b_list = false;
        }
        else
        {
            SP_LOG_INFO(tr("ftp List command success"));
            b_list = true;
        }
        b_list_finished = true;
    }
    else if(_qFtp->currentCommand() == QFtp::Mkdir)
    {
        if(error)
        {
            SP_LOG_ERROR(tr("ftp目录创建失败"));
            b_creatdir = false;
        }
        else
        {
            SP_LOG_INFO(tr("ftp目录创建完成"));
            b_creatdir = true;
        }
        b_creatdir_finished = true;
    }
    else if(_qFtp->currentCommand() == QFtp::Cd)
    {
        if(error)
        {
            SP_LOG_ERROR(tr("ftp目录跳转失败"));
        }
        else
        {
            SP_LOG_INFO(tr("ftp目录跳转完成"));
            b_setdir = true;
        }
        b_setdir_finished = true;
    }
    else
    {

    }
}

void net_FtpUploader::ftp_stateChanged(int state)
{
    Q_UNUSED(state);

    if(state == QFtp::Unconnected)
    {
        SP_LOG_WARN("未连接到ftp服务器状态");
    }
    else if(state == QFtp::Connected)
    {
        SP_LOG_INFO("已经连接到主机状态");
    }
    else
    {

    }
}

bool net_FtpUploader::isDirExist(QString fullPath)
{
    QDir dir(fullPath);
    if(dir.exists())
    {
        return true;
    }
    else
    {
        bool ok = dir.mkpath(fullPath);
        return ok;
    }
}

void net_FtpUploader::writePic(QString path,ImageInfo img_)
{
    cv::Mat mat;// = new Mat;
    cv::Mat tmp(img_.height, img_.width, CV_8UC1, (void*)img_.imgdata);
    QString fileName = path + img_.picName;
    if (img_.nPixelFormat == GX_PIXEL_FORMAT_BAYER_RG8)
    {
        cv::cvtColor(tmp, mat, cv::COLOR_BayerRG2RGB);
    }
    else if (img_.nPixelFormat == GX_PIXEL_FORMAT_BAYER_GB8)
    {
        cv::cvtColor(tmp, mat, cv::COLOR_BayerGB2RGB);
    }
    else
    {
        tmp.copyTo(mat);
    }
    if(img_.type == 1)//1是am，用背光增益
    {
        cv::Mat result;
        mat.convertTo(result,-1,SP_GRAINBUDS_BACK_COEF);
        cv::imwrite(fileName.toStdString(),result);
    }
    else if(img_.type == 2)//1是ac，用背光增益
    {
        cv::Mat result;
        mat.convertTo(result,-1,SP_GRAINBUDS_FRONT_COEF);
        cv::imwrite(fileName.toStdString(),result);
    }
    else
        cv::imwrite(fileName.toStdString(),mat);
}


void net_FtpUploader::outputCSV(QString path,ImageInfo img_)
{
    bool csvFileExsist = false;
    QString csvName =  path + SP_GRAINBUDS_ALGOTYPE + ".csv";
    QFile file(csvName);
    if(file.exists())
        csvFileExsist = true;
    else
        csvFileExsist = false;
    if(file.open(QFile::Append))        // 打开文件
    {
        QTextStream out(&file);
        if(!csvFileExsist)
        {
            out << "name,"<<"lvl,"<<"stat,";
            for(int i = 0; i < img_.featNameList.count(); i++)
            {
                out<<img_.featNameList[i] + "," << img_.featNameList[i] + "-lvl,";
            }
            out<<"\n";
        }
        out<< img_.picName + "," << QString::number(img_.res.lvl) + "," << QString::number(img_.res.stat) + ",";
        if(img_.res.lvl > 0)
        {
            for(int i = 0; i < img_.featNameList.count(); i++)
            {
                out<< QString::number(img_.res.feat[i]) + "," << QString::number(img_.res.grd[i]) + ",";
            }
        }
        out<< "\n";
    }
    else
        SP_LOG_WARN("csv file open failed");
    file.close();
}

bool net_FtpUploader::createDir(QString fullPath)
{
    QDir dir(fullPath);
    bool ok = dir.mkpath(fullPath);
    return ok;
}

