/**************************************************************************
**
** Copyright (C) 2017 Wuxi Speedpro Ltd.
** Contact: http://www.speedpro.cn/
**
** This file (mainwindow.cpp) is part of the Speedpro Venus project.
**
**************************************************************************/
#include "mainwindow.h"
#include "ui_mainwindow.h"
#include "licensetimeguard.h"
#include "licensemanager.h"
#include "licensedialog.h"
#include <QSettings>
#include <QCloseEvent>


int MainWindow::_frontTrigCnt = 0;
int MainWindow::_backTrigCnt = 0;
int MainWindow::_faInpFrmCnt = 0;
int MainWindow::_fbInpFrmCnt = 0;

extern char * VERSION;
extern std::atomic_flag isbusy;

extern Log4Qt::Logger * _logger;

const QMap<QString, Log4Qt::Level::Value> Log_Level_map = {
    { "ALL" ,   Log4Qt::Level::ALL_INT   },
    { "TRACE"    ,   Log4Qt::Level::TRACE_INT      },
    { "DEBUG"    ,   Log4Qt::Level::DEBUG_INT   },
    { "INFO"    ,   Log4Qt::Level::INFO_INT   },
    { "WARN"    ,   Log4Qt::Level::WARN_INT      },
    { "ERROR"    ,   Log4Qt::Level::ERROR_INT  },
    { "FATAL"   ,   Log4Qt::Level::FATAL_INT   },
    { "OFF"    ,   Log4Qt::Level::OFF_INT     }
};


MainWindow::MainWindow(LicenseTimeGuard *timeGuard, LicenseManager *licenseManager, QWidget *parent) :
    QMainWindow(parent),
    ui(new Ui::MainWindow),
    logTimer(new QTimer),
    outputTimer(new QTimer),
    _timeGuard(timeGuard),
    _licenseManager(licenseManager)
{
    ui->setupUi(this);
    setWindowFlags(Qt::FramelessWindowHint);
    showMaximized();

    //log
    _logger = Log4Qt::Logger::rootLogger();
    switch (Log_Level_map[SP_GRAINBUDS_GET_LOG_LEVEL]) {
    case Log4Qt::Level::ALL_INT:
        _logger->setLevel(Log4Qt::Level::ALL_INT);
        break;
    case Log4Qt::Level::TRACE_INT:
        _logger->setLevel(Log4Qt::Level::TRACE_INT);
        break;
    case Log4Qt::Level::DEBUG_INT:
        _logger->setLevel(Log4Qt::Level::DEBUG_INT);
        break;
    case Log4Qt::Level::INFO_INT:
        _logger->setLevel(Log4Qt::Level::INFO_INT);
        break;
    case Log4Qt::Level::WARN_INT:
        _logger->setLevel(Log4Qt::Level::WARN_INT);
        break;
    case Log4Qt::Level::ERROR_INT:
        _logger->setLevel(Log4Qt::Level::ERROR_INT);
        break;
    case Log4Qt::Level::FATAL_INT:
        _logger->setLevel(Log4Qt::Level::FATAL_INT);
        break;
    case Log4Qt::Level::OFF_INT:
        _logger->setLevel(Log4Qt::Level::OFF_INT);
        break;
    default:
        break;
    }
    updateLogPath();
    connect(logTimer, &QTimer::timeout, this, &MainWindow::updateLogPath);
    logTimer->setInterval(5 * 60 * 1000);
    logTimer->start();
    SP_LOG_INFO("log init success");

    connect(outputTimer, &QTimer::timeout, this, &MainWindow::updateOutput);
    outputTimer->setInterval(5 * 1000);
    outputTimer->start();

    QFile themeFile("default_style.qss");
    if (themeFile.open(QIODevice::ReadOnly | QIODevice::Text))
    {
        this->setStyleSheet(QString(themeFile.readAll()));
    }

    startupTime = QDateTime::currentDateTime();

    _algoIni = new QSettings("algo.ini", QSettings::IniFormat);
    _appIni = new QSettings("grainbuds.ini", QSettings::IniFormat);

    // Setup left camera panel
    _panels[CAM_LEFT].source = CAM_LEFT;
    _panels[CAM_LEFT].imglbl = ui->imglbl_left;
    _panels[CAM_LEFT].lblpos = ui->lblpos_left;
    _panels[CAM_LEFT].lblIncome = ui->lblIncome_left;
    _panels[CAM_LEFT].lblGood = ui->lblGood_left;
    _panels[CAM_LEFT].lblRate = ui->lblRate_left;
    _panels[CAM_LEFT].lblInputHour = ui->lblInputHour_left;
    _panels[CAM_LEFT].txt_spMsg = ui->txt_spMsg_left;
    _panels[CAM_LEFT].btnReset = ui->btnReset_left;

    // Setup right camera panel
    _panels[CAM_RIGHT].source = CAM_RIGHT;
    _panels[CAM_RIGHT].imglbl = ui->imglbl_right;
    _panels[CAM_RIGHT].lblpos = ui->lblpos_right;
    _panels[CAM_RIGHT].lblIncome = ui->lblIncome_right;
    _panels[CAM_RIGHT].lblGood = ui->lblGood_right;
    _panels[CAM_RIGHT].lblRate = ui->lblRate_right;
    _panels[CAM_RIGHT].lblInputHour = ui->lblInputHour_right;
    _panels[CAM_RIGHT].txt_spMsg = ui->txt_spMsg_right;
    _panels[CAM_RIGHT].btnReset = ui->btnReset_right;

    // Initialize both controllers (skip if time tampering or license invalid)
    if (!_timeGuard || !_timeGuard->isTimeTampered()) {
        LicenseManager::LicenseStatus st = _licenseManager ? _licenseManager->checkLicense()
                                                           : LicenseManager::Invalid;
        if (st == LicenseManager::Valid || st == LicenseManager::Forever) {
            initController(_panels[CAM_LEFT], CAM_LEFT);
            initController(_panels[CAM_RIGHT], CAM_RIGHT);
        }
    }

    // Connect reset buttons
    connect(ui->btnReset_left, &QPushButton::clicked, this, [this]() {
        CameraPanel & p = _panels[CAM_LEFT];
        p.totalcnt = 0;
        p.goodcnt = 0;
        p.lblIncome->setText("0");
        p.lblGood->setText("0");
        p.lblRate->setText("N/A");
        p.txt_spMsg->append(TEXT_LOG("reset count (left)"));
    });
    connect(ui->btnReset_right, &QPushButton::clicked, this, [this]() {
        CameraPanel & p = _panels[CAM_RIGHT];
        p.totalcnt = 0;
        p.goodcnt = 0;
        p.lblIncome->setText("0");
        p.lblGood->setText("0");
        p.lblRate->setText("N/A");
        p.txt_spMsg->append(TEXT_LOG("reset count (right)"));
    });

    // fourth, init UI
    initUI();

    picData8bit = new char[SIZE];

    _url.setScheme("ftp");
    _url.setPort(21);

    _nam = new QNetworkAccessManager();
    connect(_nam, &QNetworkAccessManager::finished, this, &MainWindow::uploadDone);

    // Set FTP settings
    QString ip = SP_GRAINBUDS_FTP_IP;
    QString user = SP_GRAINBUDS_FTP_USER;
    QString pass = SP_GRAINBUDS_FTP_PASSWD;
    _url.setHost(ip);
    _url.setUserName(user);
    _url.setPassword(pass);

    ver.append("version:" + QString(VERSION));
    ui->lbl_ver->setText(ver.join("\n"));

    if(!SP_VENUS_GRAINBUDS_SETTING_INSTANCE.isAutoTrig() && (!_timeGuard || !_timeGuard->isTimeTampered()))
    {
        // Set hardware trigger for both controllers (only if controllers were initialized)
        for(int i = 0; i < 2; ++i)
            if (_panels[i].controller)
                QMetaObject::invokeMethod(_panels[i].controller, "setTriggerHW", Qt::QueuedConnection);
    }

    setWindowTitle("grainbuds_dual");

    // Show license activation window if license is invalid/expired
    showLicenseWindow();
}

void MainWindow::initController(CameraPanel & panel, CameraSource camSource)
{
    panel.controller = new GrainBudsController(camSource);
    panel.tcontroller = new QThread();
    panel.controller->moveToThread(panel.tcontroller);

    CameraSource src = panel.source;

    connect(panel.tcontroller, &QThread::started, panel.controller, &GrainBudsController::init);

    connect(panel.controller, &GrainBudsController::newMessage, this, [this, src](GRAINBUDS_MSGCODE code, const QString & msg) {
        handleNewMessage(src, code, msg);
    });
    connect(panel.controller, &GrainBudsController::algoResult, this, [this, src](const GrainBudsResult & r) {
        handleGetAlgoResult(src, r);
    });
    connect(panel.controller, &GrainBudsController::syncClock, this, [this, src](int redun, int fpga) {
        handleSyncClock(src, redun, fpga);
    });
    connect(panel.controller, &GrainBudsController::newTrig, this, [this, src](unsigned int * am, unsigned int * ac, unsigned int * bc) {
        handleInterrupted(src, am, ac, bc);
    });
    connect(panel.controller, &GrainBudsController::stickLevel, this, [this, src](int lvl) {
        handleSticklvl(src, lvl);
    });
    connect(this, &MainWindow::algoInit, panel.controller, &GrainBudsController::algoInit);
    connect(panel.controller, &GrainBudsController::newFrame, this, [this, src](GX_FRAME_CALLBACK_PARAM & pf) {
        handleShowImage(src, pf);
    });

    panel.tcontroller->start();
}

MainWindow::~MainWindow()
{
    if(picData8bit)
        delete []picData8bit;
    for(int i = 0; i < 2; ++i)
    {
        if(_panels[i].argbData)
            delete [] _panels[i].argbData;
    }
    delete ui;
}

CameraPanel & MainWindow::panelFor(CameraSource src)
{
    return _panels[src];
}

void MainWindow::handleNewMessage(CameraSource src, GRAINBUDS_MSGCODE code, const QString & msg)
{
    CameraPanel & panel = panelFor(src);
    switch (code) {
    case GRAINBUDS_MSGCODE::CCD_CONFIG_VAL:
        panel.status = msg;
        break;
    case GRAINBUDS_MSGCODE::ALGO_INIT_SUCCESS:
        break;
    case GRAINBUDS_MSGCODE::RESET_SYSTEM:
        panel.isMeetFrontFLD = false;
        panel.isMeetBackFLD = false;
        _frontTrigCnt = 0;
        _backTrigCnt = 0;
        break;
    default:
        break;
    }
    panel.txt_spMsg->append(TEXT_LOG(msg));
    panel.txt_spMsg->verticalScrollBar()->setValue(panel.txt_spMsg->verticalScrollBar()->maximum());
}

void MainWindow::initUI()
{
    // Show red license warning if time tampering detected
    if (_timeGuard && _timeGuard->isTimeTampered()) {
        ui->lbl_license->setStyleSheet("color: red; font-weight: bold;");
        ui->lbl_license->setText(QStringLiteral("License: 异常"));
        return;
    }

    // Update license label from LicenseManager
    updateLicenseLabel();

    ui->lbl_ver->setText(ver.join("\n"));
}

void MainWindow::updateLicenseLabel()
{
    if (!_licenseManager) {
        ui->lbl_license->setText("");
        return;
    }

    LicenseManager::LicenseStatus st = _licenseManager->checkLicense();
    switch (st) {
    case LicenseManager::Forever:
        ui->lbl_license->setStyleSheet("color: green; font-weight: bold;");
        ui->lbl_license->setText("License: FOREVER");
        break;
    case LicenseManager::Valid: {
        int days = _licenseManager->daysRemaining();
        QDate exp = _licenseManager->expireDate();
        QString text = QString("License: %1 days left (exp: %2)")
                           .arg(days)
                           .arg(exp.toString("yyyy-MM-dd"));
        if (days < 30)
            ui->lbl_license->setStyleSheet("color: red; font-weight: bold;");
        else if (days < 90)
            ui->lbl_license->setStyleSheet("color: orange; font-weight: bold;");
        else
            ui->lbl_license->setStyleSheet("color: green; font-weight: bold;");
        ui->lbl_license->setText(text);
        break;
    }
    case LicenseManager::Expired:
        ui->lbl_license->setStyleSheet("color: red; font-weight: bold;");
        ui->lbl_license->setText(QStringLiteral("License: 已过期"));
        break;
    case LicenseManager::Invalid:
    default:
        ui->lbl_license->setStyleSheet("color: red; font-weight: bold;");
        ui->lbl_license->setText(QStringLiteral("License: 无效"));
        break;
    }
}

void MainWindow::closeEvent(QCloseEvent *event)
{
    // Prevent accidental closing — the application should not be easy to close
    event->ignore();
}

void MainWindow::showLicenseWindow()
{
    if (!_licenseManager || (_timeGuard && _timeGuard->isTimeTampered()))
        return;

    LicenseManager::LicenseStatus st = _licenseManager->checkLicense();
    if (st == LicenseManager::Invalid || st == LicenseManager::Expired) {
        _licenseDialog = new LicenseDialog(_licenseManager, _timeGuard, this);
        connect(_licenseDialog, &LicenseDialog::activated, this, &MainWindow::onLicenseActivated);
        _licenseDialog->show();
    }
}

void MainWindow::onLicenseActivated()
{
    if (_licenseDialog) {
        _licenseDialog->hide();
        _licenseDialog->deleteLater();
        _licenseDialog = nullptr;
    }
    updateLicenseLabel();

    // Start controllers now that license is valid
    if (!_timeGuard || !_timeGuard->isTimeTampered()) {
        if (!_panels[CAM_LEFT].controller)
            initController(_panels[CAM_LEFT], CAM_LEFT);
        if (!_panels[CAM_RIGHT].controller)
            initController(_panels[CAM_RIGHT], CAM_RIGHT);

        if (!SP_VENUS_GRAINBUDS_SETTING_INSTANCE.isAutoTrig()) {
            for (int i = 0; i < 2; ++i)
                QMetaObject::invokeMethod(_panels[i].controller, "setTriggerHW", Qt::QueuedConnection);
        }
    }
}

void MainWindow::terminate()
{
    std::cout << "terminated!" << std::endl;
    exit(-1);
}


void MainWindow::SetTime()
{
    QString time = QDateTime::currentDateTime().toString("yyyy/MM/dd hh:mm:ss");
    Q_UNUSED(time);
}


void MainWindow::updateLogPath()
{
    QDir dir;
    QString path = QCoreApplication::applicationDirPath() + "/logs/";
    if(!dir.mkpath(path))
        qDebug()<<"log path create fail";
    if(_logPath.isEmpty() || _logPath.compare(path) != 0)
    {
        _logPath = path;
        _logger->removeAllAppenders();
        Log4Qt::PatternLayout * lay=new Log4Qt::PatternLayout(Log4Qt::PatternLayout::TTCC_CONVERSION_PATTERN);
        lay->setConversionPattern("%-d{MM-dd HH:mm:ss.zzz} [%c]-[%p] %m%n");
        lay->activateOptions();

        Log4Qt::DailyRollingFileAppender* apend= new Log4Qt::DailyRollingFileAppender(lay,path+"/xm.log","yyyy-MM-dd'.log'");
        apend->setAppendFile(true);
        apend->activateOptions();
        _logger->addAppender(apend);
    }
}

void MainWindow::on_pushButton_clicked()
{
    this->close();
    QApplication::exit();
}


bool MainWindow::isConnectedToNetwork()
{
    QList<QNetworkInterface> ifaces = QNetworkInterface::allInterfaces();
    bool result = false;

    for (int i = 0; i < ifaces.count(); i++)
    {
        QNetworkInterface iface = ifaces.at(i);
        if (iface.flags().testFlag(QNetworkInterface::IsUp) && !iface.flags().testFlag(QNetworkInterface::IsLoopBack))
        {
            SP_LOG_INFO("Test network connections -> name: " + iface.name() + ", mac: " + iface.hardwareAddress());
            for (int j = 0; j < iface.addressEntries().count(); j++)
            {
                if(!iface.addressEntries().at(j).ip().toIPv4Address())
                    continue;
                QString ip = iface.addressEntries().at(j).ip().toString();
                ver.append(ip);
                SP_LOG_INFO(" -> " + ip + " / " + iface.addressEntries().at(j).netmask().toString());
                result = true;
            }
        }
    }

    if (!result)
        ver.append("network not avaliable!");

    return result;
}


void MainWindow::handleInterrupted(CameraSource src, unsigned int * ptr_am, unsigned int* ptr_ac, unsigned int* ptr_bc)
{
    Q_UNUSED(src);
    Q_UNUSED(ptr_am);
    Q_UNUSED(ptr_ac);
    Q_UNUSED(ptr_bc);
    // Image handling is done via newFrame signal path now
}

void MainWindow::uploadDone(QNetworkReply * reply)
{
    if(!reply->error())
    {
        reply->deleteLater();
    }
    else
    {
        _ftpStatus = reply->errorString();
        reply->deleteLater();
    }
    SP_LOG_INFO("save image reply released!");
}

void MainWindow::uploadProgress(qint64 bsent, qint64 btotal)
{
    if (bsent == btotal)
        --_bufferedCount;
    _ftpStatus = QString("ftp progress:%1%").arg(QString::number(100.0 * bsent / btotal,'f', 2));
}

void MainWindow::handleSyncClock(CameraSource src, int redun_, int fpga)
{
    CameraPanel & panel = panelFor(src);
    panel.redunCnt = redun_;
    panel.redunCntFPGA = fpga;
    panel.signalCnt = -1;
    _frontTrigCnt = 0;
    _backTrigCnt = 0;

    panel.secondTimeCallalgo = false;
    panel.isAlgoSkiped = false;
    panel.isAlgoFinish = true;
    panel.algoImgCap = false;
    panel.fpgaImgCap = false;
    SP_LOG_INFO("MainWindow algo redun:" + QString::number(redun_) + "  FPGA redun:" + QString::number(fpga));
}

void MainWindow::handleGetAlgoResult(CameraSource src, const GrainBudsResult & v_)
{
    Q_UNUSED(src);
    Q_UNUSED(v_);
}

void MainWindow::generateStatus(CameraPanel & panel)
{
    panel.status = QString("Black:0x%1,Expo:%2,Gain:%3,LevelTran:0x%4").arg(_darkCorner,0, 16 )
            .arg(_expoTime).arg(_gain).arg(_levelTran,0,16);
    if(_saveOption != SAVE_FILE_OPTION::NO_FILE && !_isSaveLocal)
        panel.status = panel.status + ";" + _ftpStatus;
}


void MainWindow::on_btn_reboot_clicked()
{
    QString program = QApplication::applicationFilePath();
    QStringList arguments = QApplication::arguments();
    QString workingDirectory = QDir::currentPath();
    QProcess::startDetached(program, arguments, workingDirectory);
    QApplication::exit();
}


void MainWindow::handleShowImage(CameraSource src, GX_FRAME_CALLBACK_PARAM &pf)
{
    CameraPanel & panel = panelFor(src);

    SP_LOG_INFO("show img start");
    QImage image;
    cv::Mat mat;
    cv::Mat tmp(pf.nHeight, pf.nWidth, CV_8UC1, (void*)pf.pImgBuf);
    if (pf.nPixelFormat == GX_PIXEL_FORMAT_BAYER_GB8)
    {
        cv::cvtColor(tmp, mat, cv::COLOR_BayerGB2RGB);
    }
    else if (pf.nPixelFormat == GX_PIXEL_FORMAT_BAYER_RG8)
    {
        cv::cvtColor(tmp, mat, cv::COLOR_BayerRG2RGB);
    }
    else
    {
        tmp.copyTo(mat);
    }

    switch(mat.type())
    {
    case CV_8UC1:
        image = QImage((const unsigned char*)mat.data, mat.cols, mat.rows, mat.step, QImage::Format_Grayscale8);
        break;
    case CV_8UC3:
        image = QImage((const unsigned char*)mat.data, mat.cols, mat.rows, mat.step, QImage::Format_RGB888);
        image = image.rgbSwapped();
        break;
    case CV_8UC4:
        image = QImage((const unsigned char*)mat.data, mat.cols, mat.rows, mat.step, QImage::Format_ARGB32);
        break;
    default:
        break;
    }
    QImage objImgScaled = image.scaled(panel.imglbl->width(), panel.imglbl->height(), Qt::IgnoreAspectRatio, Qt::FastTransformation);
    panel.imglbl->setPixmap(QPixmap::fromImage(objImgScaled));
    SP_LOG_INFO("show img end");
}

bool MainWindow::isDirExist(QString fullPath)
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

void MainWindow::updateStatic(CameraPanel & panel)
{
    panel.lblIncome->setText(QString::number(int(panel.totalcnt*1.03+0.5)));
    panel.lblGood->setText(QString::number(panel.goodcnt));
    if(panel.totalcnt == 0)
    {
        panel.lblRate->setText("N/A");
    }
    else
    {
        panel.lblRate->setText(QString::number(panel.goodcnt * 100.0 / int(panel.totalcnt * 1.03 + 0.5), 'g', 3));
    }
}

void MainWindow::handleSticklvl(CameraSource src, int lvl)
{
    CameraPanel & panel = panelFor(src);
    // New algo result protocol: 0=no stick, 1-2=bad, 3-4=second, 5-6=good
    if(lvl >= 1) // valid stick (not 0/no-stick)
    {
        panel.totalcnt++;
        if(lvl >= 5) // good (5=head right, 6=head left)
            panel.goodcnt++;

        updateStatic(panel);

        StickResult sr;
        sr.isGood = lvl >= 5;
        panel.historyData.append(sr);
    }
}

void MainWindow::updateOutput()
{
    const QDateTime now = QDateTime::currentDateTime();
    const QDateTime threshold = now.addSecs(-5 * 60);

    for(int i = 0; i < 2; ++i)
    {
        CameraPanel & panel = _panels[i];

        while(panel.historyData.count() > 0 && panel.historyData[0].time < threshold)
        {
            panel.historyData.pop_front();
        }

        int IntCnt = 0;
        for(const auto& item : panel.historyData)
        {
            ++IntCnt;
        }

        panel.lblInputHour->setText(QString::number(int(IntCnt * 12 * 1.03+0.5)));
    }
}
