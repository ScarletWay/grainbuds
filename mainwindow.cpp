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
#include <QJsonObject>
#include <QComboBox>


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
            // Start time guard only after license is confirmed valid
            if (_timeGuard)
                _timeGuard->start();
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

    // Initialize BlindGrab PLC and AlgoType combobox
    initBlindGrabPlc();
    initAlgoTypeCombobox();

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
    connect(panel.controller, &GrainBudsController::plcOnlineChanged, this, [this, src](bool connected) {
        QLabel *lbl = (src == CAM_LEFT) ? ui->lbl_plcStatus_left : ui->lbl_plcStatus_right;
        lbl->setStyleSheet(connected ? "color: green;" : "color: red;");
    });
    connect(this, &MainWindow::algoInit, panel.controller, &GrainBudsController::algoInit);
    connect(panel.controller, &GrainBudsController::newFrame, this, [this, src](GX_FRAME_CALLBACK_PARAM & pf) {
        handleShowImage(src, pf);
    });

    // Only LEFT controller manages BlindGrab PLC - connect its param read signal
    if (camSource == CAM_LEFT) {
        connect(panel.controller, &GrainBudsController::blindGrabParamRead,
                this, &MainWindow::handleBlindGrabParamRead);
    }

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

    // Start controllers and time guard now that license is valid
    if (!_timeGuard || !_timeGuard->isTimeTampered()) {
        if (_timeGuard)
            _timeGuard->start();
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

void MainWindow::initBlindGrabPlc()
{
    _blindGrabModbus = new net_module(NET_ADAPTER_TYPE::MODBUS, QThread::Priority::TimeCriticalPriority);
    connect(_blindGrabModbus, &net_module::result, this, &MainWindow::handleBlindGrabResult);
    connect(this, &MainWindow::executeBlindGrabData, _blindGrabModbus, &net_module::execute);
    connect(_blindGrabModbus, &net_module::connectState, this, &MainWindow::blindGrabConnectState);

    // Timer for polling BlindGrab PLC ready signal after param write
    _blindGrabReadyTimer = new QTimer(this);
    _blindGrabReadyTimer->setInterval(200);
    connect(_blindGrabReadyTimer, &QTimer::timeout, this, &MainWindow::pollBlindGrabReady);
}

void MainWindow::initAlgoTypeCombobox()
{
    _spmLoader = new SpmLoader(this);

    // Find .spm file in application directory
    QString spmFile;
    QDir appDir(QCoreApplication::applicationDirPath());
    QStringList spmFiles = appDir.entryList(QStringList() << "*.spm", QDir::Files);
    if (!spmFiles.isEmpty())
        spmFile = appDir.absoluteFilePath(spmFiles.first());

    if (!spmFile.isEmpty() && _spmLoader->load(spmFile)) {
        // Populate combo box from spm file
        ui->cmb_algoType->addItems(_spmLoader->typeNames());

        // Select current algo type from settings
        QString currentType = SP_GRAINBUDS_ALGOTYPE;
        int idx = _spmLoader->typeNames().indexOf(currentType);
        if (idx >= 0)
            ui->cmb_algoType->setCurrentIndex(idx);

        connect(ui->cmb_algoType, QOverload<int>::of(&QComboBox::currentIndexChanged),
                this, &MainWindow::onAlgoTypeChanged);
    } else {
        // No .spm file found - disable the combobox
        ui->cmb_algoType->setEnabled(false);
        ui->cmb_algoType->addItem(SP_GRAINBUDS_ALGOTYPE);
    }
}

void MainWindow::onAlgoTypeChanged(int index)
{
    if (!_spmLoader || index < 0 || index >= _spmLoader->count())
        return;

    SpmLoader::AlgoTypeEntry entry = _spmLoader->typeAt(index);
    if (entry.name.isEmpty())
        return;

    // Disable combobox until PLC confirms ready
    ui->cmb_algoType->setEnabled(false);

    // Update settings
    SP_VENUS_GRAINBUDS_SETTING_INSTANCE.setAlgoType(entry.name);

    // Apply algoParams to algo.ini
    if (_algoIni) {
        for (auto it = entry.algoParams.constBegin(); it != entry.algoParams.constEnd(); ++it) {
            _algoIni->setValue(it.key(), it.value().toVariant());
        }
        _algoIni->sync();
    }

    // Apply chainMachineSettings to grainbuds.ini
    if (_appIni) {
        for (auto it = entry.chainMachineSettings.constBegin(); it != entry.chainMachineSettings.constEnd(); ++it) {
            _appIni->setValue(it.key(), it.value().toVariant());
        }
        _appIni->sync();
    }

    // Reset controller status (clear result queues, image queues, counters)
    for (int i = 0; i < 2; ++i) {
        if (_panels[i].controller)
            _panels[i].controller->resetStatus();
    }

    // Reinit algos with new parameters
    emit algoInit();

    // Send chainMachineSettings to BlindGrab PLC
    sendChainMachineSettings(entry.chainMachineSettings);

    for (int i = 0; i < 2; ++i) {
        if (_panels[i].txt_spMsg)
            _panels[i].txt_spMsg->append(TEXT_LOG(QString("产品类型切换: %1").arg(entry.name)));
    }
}

void MainWindow::sendChainMachineSettings(const QJsonObject &settings)
{
    // Encode chainMachineSettings as register data for BlindGrab PLC
    // Format: each JSON key-value is written as consecutive 16-bit holding registers
    // starting at BLINDGRAB_PARAM_REG (0x4000)
    QByteArray data;

    // Pack settings into register data (each value as 16-bit big-endian)
    int slaveAddr = settings.value("slaveAddr").toInt(0);
    int contDefCnt = settings.value("contDefCnt").toInt(0);
    int camOffsetCnt = settings.value("camOffsetCnt").toInt(0);
    int bowOffsetCnt = settings.value("bowOffsetCnt").toInt(0);

    // Register layout: [slaveAddr][contDefCnt][camOffsetCnt][bowOffsetCnt]
    data.append(static_cast<char>((slaveAddr >> 8) & 0xFF));
    data.append(static_cast<char>(slaveAddr & 0xFF));
    data.append(static_cast<char>((contDefCnt >> 8) & 0xFF));
    data.append(static_cast<char>(contDefCnt & 0xFF));
    data.append(static_cast<char>((camOffsetCnt >> 8) & 0xFF));
    data.append(static_cast<char>(camOffsetCnt & 0xFF));
    data.append(static_cast<char>((bowOffsetCnt >> 8) & 0xFF));
    data.append(static_cast<char>(bowOffsetCnt & 0xFF));

    net_parameter netp(NET_ACTIONS::WRITE_BLINDGRAB_PARAM, CALLER::PROC_CTL);
    netp.setValue(NET_PARAS::BLINDGRAB_DATA, data);
    emit executeBlindGrabData(netp);

    // Start polling for PLC ready after writing params
    _blindGrabReadyTimer->start();
}

void MainWindow::handleBlindGrabResult(const net_result &r)
{
    if (r.hasContent(NET_RESULTS::NET_RES_FRONT_CMD)) {
        // BlindGrab PLC ready register: b[0] = 1 means ready
        uint16_t val = 0;
        r.getValue(NET_RESULTS::NET_RES_FRONT_CMD, val);
        if (val & 0x01) {
            // PLC is ready - re-enable the combobox
            _blindGrabReadyTimer->stop();
            ui->cmb_algoType->setEnabled(true);
            for (int i = 0; i < 2; ++i) {
                if (_panels[i].txt_spMsg)
                    _panels[i].txt_spMsg->append(TEXT_LOG("盲抓PLC就绪"));
            }
        }
    }
    if (r.hasContent(NET_RESULTS::NET_RES_WRITE_TIMEOUT) || r.hasContent(NET_RESULTS::NET_RES_READ_TIMEOUT)) {
        SP_LOG_WARN("BlindGrab PLC communication timeout");
    }
}

void MainWindow::blindGrabConnectState(bool connected)
{
    _blindGrabConnected = connected;
    ui->lbl_plcStatus_blindGrab->setStyleSheet(connected ? "color: green;" : "color: red;");
    if (connected) {
        SP_LOG_INFO("BlindGrab PLC connected");
    } else {
        SP_LOG_WARN("BlindGrab PLC disconnected");
    }
}

void MainWindow::pollBlindGrabReady()
{
    net_parameter netp(NET_ACTIONS::READ_BLINDGRAB_READY, CALLER::PROC_CTL);
    emit executeBlindGrabData(netp);
}

void MainWindow::handleBlindGrabParamRead(const QByteArray &plcData)
{
    if (plcData.size() < 8 || !_spmLoader || _spmLoader->count() == 0)
        return;

    // Decode 4 registers from PLC: [slaveAddr][contDefCnt][camOffsetCnt][bowOffsetCnt]
    int plcSlaveAddr   = (static_cast<uchar>(plcData[0]) << 8) | static_cast<uchar>(plcData[1]);
    int plcContDefCnt  = (static_cast<uchar>(plcData[2]) << 8) | static_cast<uchar>(plcData[3]);
    int plcCamOffset   = (static_cast<uchar>(plcData[4]) << 8) | static_cast<uchar>(plcData[5]);
    int plcBowOffset   = (static_cast<uchar>(plcData[6]) << 8) | static_cast<uchar>(plcData[7]);

    // Compare with current combobox selection
    int curIdx = ui->cmb_algoType->currentIndex();
    if (curIdx < 0 || curIdx >= _spmLoader->count())
        return;

    SpmLoader::AlgoTypeEntry curEntry = _spmLoader->typeAt(curIdx);
    QJsonObject curSettings = curEntry.chainMachineSettings;
    if (plcSlaveAddr  == curSettings.value("slaveAddr").toInt(0) &&
        plcContDefCnt == curSettings.value("contDefCnt").toInt(0) &&
        plcCamOffset  == curSettings.value("camOffsetCnt").toInt(0) &&
        plcBowOffset  == curSettings.value("bowOffsetCnt").toInt(0)) {
        return; // PLC matches current selection, nothing to do
    }

    // Find the matching algo type entry from spm
    int matchIdx = -1;
    for (int i = 0; i < _spmLoader->count(); ++i) {
        QJsonObject s = _spmLoader->typeAt(i).chainMachineSettings;
        if (s.value("slaveAddr").toInt(0)    == plcSlaveAddr &&
            s.value("contDefCnt").toInt(0)   == plcContDefCnt &&
            s.value("camOffsetCnt").toInt(0)  == plcCamOffset &&
            s.value("bowOffsetCnt").toInt(0)  == plcBowOffset) {
            matchIdx = i;
            break;
        }
    }

    if (matchIdx < 0 || matchIdx == curIdx)
        return;

    SpmLoader::AlgoTypeEntry newEntry = _spmLoader->typeAt(matchIdx);
    SP_LOG_INFO("BlindGrab PLC settings differ, syncing to: " + newEntry.name);

    // Save to settings files
    SP_VENUS_GRAINBUDS_SETTING_INSTANCE.setAlgoType(newEntry.name);
    if (_algoIni) {
        for (auto it = newEntry.algoParams.constBegin(); it != newEntry.algoParams.constEnd(); ++it)
            _algoIni->setValue(it.key(), it.value().toVariant());
        _algoIni->sync();
    }
    if (_appIni) {
        for (auto it = newEntry.chainMachineSettings.constBegin(); it != newEntry.chainMachineSettings.constEnd(); ++it)
            _appIni->setValue(it.key(), it.value().toVariant());
        _appIni->sync();
    }

    // Update combobox without triggering onAlgoTypeChanged
    ui->cmb_algoType->blockSignals(true);
    ui->cmb_algoType->setCurrentIndex(matchIdx);
    ui->cmb_algoType->blockSignals(false);

    // Reinit algos with new parameters
    emit algoInit();

    for (int i = 0; i < 2; ++i) {
        if (_panels[i].txt_spMsg)
            _panels[i].txt_spMsg->append(TEXT_LOG(QString("盲抓PLC参数变更, 同步为: %1").arg(newEntry.name)));
    }
}
