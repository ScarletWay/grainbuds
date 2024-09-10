/**************************************************************************
**
** Copyright (C) 2018 Wuxi Speedpro Ltd.
** Contact: http://www.speedpro.cn/
**
** This file (net_ftpuploader.h) is part of the Speedpro Venus project.
**
**************************************************************************/
#ifndef NET_FTPUPLOADER_H
#define NET_FTPUPLOADER_H

#include "net_adapter.h"
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QFtp>

namespace Speedpro { namespace Venus { namespace Adapter {

class net_FtpUploader : public net_adapter
{
    Q_OBJECT

public:
    net_FtpUploader();
    ~net_FtpUploader();

public slots:
    void init(const net_parameter &);
    void initObject();
    void execute(const net_parameter &);

private slots:
    void uploadDone(QNetworkReply *);
    void saveImg(const ImageInfo &);
    void readReady();

    void ftp_listInfo(const QUrlInfo&);
    void ftp_commandStarted(int);
    void ftp_commandFinished(int, bool);
    void ftp_stateChanged(int);

private:
    void resetCount();
    void resetFtp();
    bool isDirExist(QString fullPath);
    bool createDir(QString fullPath);
    void writePic(QString path,ImageInfo img_);
    void outputCSV(QString,ImageInfo);

private:
    QNetworkAccessManager * _nam = nullptr;
    QUrl _url;
    int _imgCnt = 0;
    QString  _ip;
    bool _uploadEnable = false;
    int _curentInterval = 0;
    QList<ImageInfo> _imgList;
    QNetworkReply *_myNetworkReply;
    QFtp * _qFtp = nullptr;
    int _totalTryTimes = 0;
    bool b_connect_finished = false;
    bool b_login_finished = false;
    bool b_list_finished = false;
    bool b_creatdir_finished =false;
    bool b_setdir_finished = false;
    bool b_FirstOK = true;
    bool b_connect = false;
    bool b_login = false;
    bool b_list = false;
    bool b_creatdir = false;
    bool b_setdir = false;
    QVector<QString> _dirList;
    QString _curFolderName;
    QString _lineName;
    bool _saveBySmb = true;
    int _amcnt = 0;
    int _accnt = 0;
    int _alcnt = 0;
    int _bmcnt = 0;
    int _bccnt = 0;
    int _blcnt = 0;
};

} } }
#endif // NET_FTPUPLOADER_H
