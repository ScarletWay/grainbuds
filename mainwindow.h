/**************************************************************************
**
** Copyright (C) 2017 Wuxi Speedpro Ltd.
** Contact: http://www.speedpro.cn/
**
** This file (mainwindow.h) is part of the Speedpro Venus project.
**
**************************************************************************/
#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QtCore>
#include <QDateTime>
#include "grainbudscontroller.h"
#include "Common.h"

#include <QFileDialog>

#include "GxIAPI.h"
#include "DxImageProc.h"

#include <opencv2/opencv.hpp>
#include <opencv2/core.hpp>
#include <opencv2/highgui/highgui.hpp>
#include <opencv2/imgproc/imgproc.hpp>


#include "log4qt/logger.h"
#include "log4qt/patternlayout.h"
#include "log4qt/dailyrollingfileappender.h"

namespace Ui {
class MainWindow;
}

#define TEXT_LOG(s)  (QTime::currentTime().toString("hh:mm:ss.zzz: %1").arg(s))

using namespace Speedpro::Venus::GrainBuds;

enum bri_stat
{
    DEFAULT = -1,
    NORMAL,
    LESSTHAN,
    MORETHAN,
};

struct StickResult
{
    bool isGood = false;
    QDateTime time = QDateTime::currentDateTime();
};

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = 0);
    ~MainWindow();

signals:
    void sendAlgoResult(GrainBudsAlgoResults );
    void callAlgo(unsigned int *);
    void algoInit();
    void NewSerialportData(QByteArray);
    void saveImgFinished(QList<unsigned int*>);
    void setExpFinish(ALGO_TYPE,bool);

private slots:
    void updateLogPath();
    void SetTime();
    void handleNewMessage(GRAINBUDS_MSGCODE, const QString &);
    void trigger_once();
    void on_pushButton_clicked();
    // only for CCD_adapter
    void interruptedHandler(unsigned int * ptr_am, unsigned int* ptr_ac, unsigned int* ptr_bc);

    void on_rad_local_clicked();

    void on_rad_ftp_clicked();

    void on_rad_hw_clicked();

    void on_rad_software_clicked();

    void on_rad_once_clicked();

    void on_rad_noFile_clicked();

    void on_rad_SingleFile_clicked();

    void on_rad_multiFile_clicked();

    void on_rad_notCallAlgo_clicked();

    void on_rad_callAlgo_clicked();

    void on_btn_ftpReset_clicked();

    void on_btn_algoOK_clicked();

    void on_btn_algoReset_clicked();

    void uploadDone(QNetworkReply *);

    void uploadProgress(qint64 bsent, qint64 btotal);

    void syncClock(int, int);
    void getAlgoResult(const GrainBudsResult &);

    void on_btnReset_clicked();

    void on_rad_noImg_clicked();

    void on_rad_TrigImg_clicked();

    void on_rad_algoImg_clicked();

    void on_rad_SingleByAlgo_clicked();

    void on_rad_allAlgoImg_clicked();

    void on_btn_guide_clicked();

    void on_rad_showNolog_clicked();

    void on_rad_showalgoLog_clicked();

    void on_btn_reboot_clicked();

    void handleSaveImg(bool);

    void handleSetExp(ALGO_TYPE);

    void handleSticklvl(int);

    void updateOutput();

protected:
    void mousePressEvent(QMouseEvent *e) override {
        if (e->button() == Qt::LeftButton)
            m_dragPos = e->globalPos() - frameGeometry().topLeft();
    }
    void mouseMoveEvent(QMouseEvent *e) override {
        if (e->buttons() & Qt::LeftButton)
            move(e->globalPos() - m_dragPos);
    }

private :
    void SysInfo();
    void initCamera();
    void initAlgo();
    void initUI();
    void GetImage(unsigned int * ptr_am, unsigned int* ptr_ac, unsigned int* ptr_bc);
    void getFPGAResult();
    void terminate();
    void TestJson();
    bool isConnectedToNetwork();
    void saveSingle(QString,QByteArray);
    void generateStatus();

    bool isDirExist(QString);
    GX_STATUS CloseDevice(int);
    GX_STATUS openDevice(int );
    void slotSaveImageFile(QString);
    GX_STATUS setTrigger(GX_DEV_HANDLE m_hDevice, GX_FEATURE_ID emFeatureID);
    static void GX_STDC OnFrameCallbackFun(GX_FRAME_CALLBACK_PARAM* pFrame);
    static void GX_STDC OnDeviceOfflineCallbackFun(void* pUserParam);
    GX_STATUS resetCamera();
    GX_STATUS setCameraIp();
    void getLocalIp();
    bool setExp(ALGO_TYPE,cv::Mat &);
    void updateStatic();

private slots:
    void slotShowImage(GX_FRAME_CALLBACK_PARAM& pFrame);
    void handleTestAlgo();
    void handleCameraOffline(int);
    void findCamera();

private:
    Ui::MainWindow *ui;
    QPoint m_dragPos;
    GrainBudsController * controller = nullptr;
    QThread * tcontroller = nullptr;
    ImageLabel * imglbl;
    QTimer *softTrigTimer;
    QTimer *streamTrigTimer;
    QTimer *logTimer;
    QTimer *outputTimer;
    int rgbgain[4] {33,26,26,38};
    QDateTime startupTime;
    unsigned int * argbData = nullptr;

    QMap<QString, unsigned int*> _mapImgs;
    int _multiFileIndexNo = 1;

    int _curTotal = 0;
    algoAdapter * algo = nullptr;
    QThread * talgo = nullptr;
    QThread * tserialport = nullptr;

    QString cap_time;

    // new version variables
    bool _isSaveLocal = false;
    bool _secondTimeCallalgo = false;
    bool _isTimerTrigger = false;
    char _file_Format = FILE_FORMAT::FILE_FORMAT_BMP;
    int _darkCorner;
    int _expoTime = 30;  // default value
    int _levelTran;
    QString _gain;
    QString _status;
    QString _ftpStatus;
    SAVE_FILE_OPTION _saveOption = SAVE_FILE_OPTION::NO_FILE;
    bool _callAlg= true;
    QSettings * _algoIni = nullptr;
    QSettings * _appIni = nullptr;
    QUrl _url;

    char *picData8bit=nullptr;   // raw 8bit
    QNetworkAccessManager * _nam = nullptr;

    QString  strver = "v1.1.2018.09041779";
    QStringList ver;

    int       redunCnt = 0;
    int       redunCntFPGA = 0;
    int       signalCnt = -1;
    bool      _isAlgoSkiped = false;
    bool      _isAlgoFinish = true;
    bool      _algoImgCap = false;
    bool      _fpgaImgCap = false;
    int       _bufferedCount = 0;
    CAMERA_HEAD     chead = CAMERA_HEAD_1;
    SHOWIMG_ENUM    _showImg = SHOWIMG_ENUM::SHOWIMGBYTRIG;
    QByteArray     _syncTrig;
    int            _trigCnt = 0;
    bool       _showalgoResult = false;
    QList<unsigned int*> _savedList;

private:
    static MainWindow* _mypoint;
    GX_STATUS _camStats[2];
    GX_DEV_HANDLE _hDevice[2];
    GX_OPEN_PARAM _stOpenParam[2];
    uint32_t _nDeviceNum = 0;
    QString _camerName[2] = {"FA","FB"};
    int _needCamCnt = 1;
    int _usedCamCnt = 0;
    QImage m_objImageForSave;
    bool _algoInitSuccess = false;
    QTimer * _callAlgoTimer;
    int _sendTrigCnt = 0;

    bool _isMeetFrontFLD = false;
    bool _isMeetBackFLD = false;
    static int _frontTrigCnt;
    static int _backTrigCnt;
    static int _faInpFrmCnt;
    static int _fbInpFrmCnt;
    QString _logPath;
    QString _localIp;
    QMap<QString,QString> _macIpMap;
    QVector<QString> _macArry;
    QTimer * _findCamTimer = nullptr;
    ALGO_TYPE _adjustType = ALGO_TYPE::DEFAULT;
    bool _setMode = false;
    bool _camReady = false;
    double _curExp = -1;
    double _curGain = -1;
    bool _firstAdjust;
    int _totalcnt = 0;
    int _goodcnt = 0;
    QList<StickResult> historyData;

signals:
    void camOffLine(int);
    void newImage(GX_FRAME_CALLBACK_PARAM &);
    void camInit(bool);
};

#endif // MAINWINDOW_H
