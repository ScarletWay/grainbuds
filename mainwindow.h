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
#include <QTextEdit>
#include "grainbudscontroller.h"
#include "Common.h"
#include "spmloader.h"
#include "net_adapter/net_module.h"

class LicenseTimeGuard;
class LicenseManager;
class LicenseDialog;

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

// Per-camera UI references and state
struct CameraPanel
{
    CameraSource source;
    GrainBudsController * controller = nullptr;
    QThread * tcontroller = nullptr;

    // UI widget pointers (set in initUI from ui->)
    QLabel * imglbl = nullptr;
    QLabel * lblpos = nullptr;
    QLabel * lblIncome = nullptr;
    QLabel * lblGood = nullptr;
    QLabel * lblRate = nullptr;
    QLabel * lblInputHour = nullptr;
    QTextEdit * txt_spMsg = nullptr;
    QPushButton * btnReset = nullptr;

    // Per-camera state
    unsigned int * argbData = nullptr;
    int totalcnt = 0;
    int goodcnt = 0;
    QList<StickResult> historyData;
    bool isMeetFrontFLD = false;
    bool isMeetBackFLD = false;
    int redunCnt = 0;
    int redunCntFPGA = 0;
    int signalCnt = -1;
    bool secondTimeCallalgo = false;
    bool isAlgoSkiped = false;
    bool isAlgoFinish = true;
    bool algoImgCap = false;
    bool fpgaImgCap = false;
    QMap<QString, unsigned int*> mapImgs;
    int multiFileIndexNo = 1;
    QList<unsigned int*> savedList;
    QString status;
};

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(LicenseTimeGuard *timeGuard = nullptr,
                        LicenseManager *licenseManager = nullptr,
                        QWidget *parent = 0);
    ~MainWindow();

signals:
    void sendAlgoResult(GrainBudsAlgoResults );
    void callAlgo(unsigned int *);
    void algoInit();
    void NewSerialportData(QByteArray);
    void saveImgFinished(QList<unsigned int*>);
    void executeBlindGrabData(const net_parameter &);

private slots:
    void updateLogPath();
    void SetTime();
    void on_pushButton_clicked();

    void on_btn_reboot_clicked();

    void uploadDone(QNetworkReply *);
    void uploadProgress(qint64 bsent, qint64 btotal);

    void updateOutput();
    void onAlgoTypeChanged(int index);
    void handleBlindGrabResult(const net_result &);
    void blindGrabConnectState(bool);
    void pollBlindGrabReady();
    void handleBlindGrabParamRead(const QByteArray &plcData);

protected:
    void closeEvent(QCloseEvent *event) override;
    void mousePressEvent(QMouseEvent *e) override {
        if (e->button() == Qt::LeftButton)
            m_dragPos = e->globalPos() - frameGeometry().topLeft();
    }
    void mouseMoveEvent(QMouseEvent *e) override {
        if (e->buttons() & Qt::LeftButton)
            move(e->globalPos() - m_dragPos);
    }

private:
    void initUI();
    void initController(CameraPanel & panel, CameraSource camSource);
    void initBlindGrabPlc();
    void initAlgoTypeCombobox();
    void sendChainMachineSettings(const QJsonObject &settings);
    void terminate();
    void updateLicenseLabel();
    void showLicenseWindow();
    void onLicenseActivated();
    bool isConnectedToNetwork();
    void generateStatus(CameraPanel & panel);
    bool isDirExist(QString);
    void updateStatic(CameraPanel & panel);

    // Per-camera signal handlers
    void handleNewMessage(CameraSource src, GRAINBUDS_MSGCODE code, const QString & msg);
    void handleSticklvl(CameraSource src, int lvl);
    void handleSyncClock(CameraSource src, int redun_, int fpga);
    void handleGetAlgoResult(CameraSource src, const GrainBudsResult & v_);
    void handleShowImage(CameraSource src, GX_FRAME_CALLBACK_PARAM & pFrame);
    void handleInterrupted(CameraSource src, unsigned int * ptr_am, unsigned int* ptr_ac, unsigned int* ptr_bc);

    CameraPanel & panelFor(CameraSource src);

private:
    Ui::MainWindow *ui;
    QPoint m_dragPos;

    CameraPanel _panels[2];  // [0]=LEFT, [1]=RIGHT

    QTimer *logTimer;
    QTimer *outputTimer;
    QDateTime startupTime;

    // Shared settings (affect both cameras)
    bool _isSaveLocal = false;
    char _file_Format = FILE_FORMAT::FILE_FORMAT_BMP;
    int _darkCorner;
    int _expoTime = 30;
    int _levelTran;
    QString _gain;
    QString _ftpStatus;
    SAVE_FILE_OPTION _saveOption = SAVE_FILE_OPTION::NO_FILE;
    bool _callAlg = true;
    QSettings * _algoIni = nullptr;
    QSettings * _appIni = nullptr;
    QUrl _url;

    char *picData8bit = nullptr;
    QNetworkAccessManager * _nam = nullptr;

    LicenseTimeGuard *_timeGuard = nullptr;
    LicenseManager *_licenseManager = nullptr;
    LicenseDialog *_licenseDialog = nullptr;

    QStringList ver;
    int _bufferedCount = 0;


    static int _frontTrigCnt;
    static int _backTrigCnt;
    static int _faInpFrmCnt;
    static int _fbInpFrmCnt;
    QString _logPath;

    // AlgoType combobox & BlindGrab PLC
    SpmLoader *_spmLoader = nullptr;
    net_module *_blindGrabModbus = nullptr;
    QTimer *_blindGrabReadyTimer = nullptr;
    bool _blindGrabConnected = false;
};

#endif // MAINWINDOW_H
