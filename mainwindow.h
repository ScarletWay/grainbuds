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
#include <QLabel>
#include <QStatusBar>
#include "grainbudscontroller.h"
#include "Common.h"
#include "spmloader.h"
#include "net_adapter/net_module.h"

class LicenseTimeGuard;
class LicenseManager;
class LicenseDialog;
class SettingsDialog;

#include "settingsdialog.h"

#include "GxIAPI.h"
#include "DxImageProc.h"

#include <opencv2/opencv.hpp>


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

    // UI widget pointers (set in initUI from ui->)
    QLabel * imglbl_ac = nullptr;   // AC (front-light) image
    QLabel * imglbl_am = nullptr;   // AM (back-light) image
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
    void algoInit();

private slots:
    void updateLogPath();
    void on_pushButton_clicked();

    void on_btn_reboot_clicked();



    void updateOutput();
    void onAlgoTypeChanged(int index);
    void handleBlindGrabParamRead(const QByteArray &plcData);
    void handleBlindGrabProductTypeRead(const QByteArray &plcData);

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
    void initController();
    void initAlgoTypeCombobox();
    void sendBlindGrabProductType(const QString &name);
    void writeBlindGrabParamsToPlc(const SpmLoader::AlgoTypeEntry &entry);
    void terminate();
    void updateLicenseLabel();
    void showLicenseWindow();
    void onLicenseActivated();
    bool isConnectedToNetwork();
    bool isDirExist(QString);
    void updateStatic(CameraPanel & panel);

    // Per-camera signal handlers
    void handleNewMessage(CameraSource src, GRAINBUDS_MSGCODE code, const QString & msg);
    void handleSticklvl(CameraSource src, int finalLevel, int frontLevel, int backLevel);
    void handleShowImage(CameraSource src, const QImage &image, ALGO_TYPE type);

    CameraPanel & panelFor(CameraSource src);

private:
    Ui::MainWindow *ui;
    QPoint m_dragPos;

    GrainBudsController * _controller = nullptr;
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
    SAVE_FILE_OPTION _saveOption = SAVE_FILE_OPTION::NO_FILE;
    bool _callAlg = true;
    QSettings * _algoIni = nullptr;
    QSettings * _appIni = nullptr;
    char *picData8bit = nullptr;

    LicenseTimeGuard *_timeGuard = nullptr;
    LicenseManager *_licenseManager = nullptr;
    LicenseDialog *_licenseDialog = nullptr;

    QLabel *_statusLicenseLabel = nullptr;
    QLabel *_statusVersionLabel = nullptr;
    QPushButton *_statusSettingsBtn = nullptr;
    QTimer *_clockTimer = nullptr;

    SettingsDialog *_settingsDialog = nullptr;
    int _imageSaveLevelMaskLeft = 0;
    int _imageSaveLevelMaskRight = 0;

    QStringList ver;

    QString _logPath;

    // AlgoType combobox & BlindGrab PLC
    SpmLoader *_spmLoader = nullptr;
    bool _blindGrabConnected = false;
    bool _pendingBlindGrabSync = false;
    QString _plcProductType;  // last known product type from PLC
};

#endif // MAINWINDOW_H
