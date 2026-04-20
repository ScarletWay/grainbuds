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
#include "settingsdialog.h"
#include <QSettings>
#include <QCloseEvent>
#include <QJsonObject>
#include <QComboBox>
#include <QPushButton>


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

    // Setup status bar: settings button (left), license label (right), version label (far right)
    _statusSettingsBtn = new QPushButton(QStringLiteral("⚙ 设置"), this);
    _statusSettingsBtn->setFlat(true);
    _statusSettingsBtn->setCursor(Qt::PointingHandCursor);
    _statusSettingsBtn->setStyleSheet("QPushButton { font-size: 12pt; padding: 2px 10px; }"
                                      "QPushButton:hover { background: #ddd; }");
    connect(_statusSettingsBtn, &QPushButton::clicked, this, [this]() {
        if (!_settingsDialog) {
            _settingsDialog = new SettingsDialog(_licenseManager, this);
            connect(_settingsDialog, &SettingsDialog::imageSaveLevelsLeftChanged, this, [this](int mask) {
                _imageSaveLevelMaskLeft = mask;
                if (_controller)
                    _controller->setImageSaveLevelMask(CAM_LEFT, mask);
            });
            connect(_settingsDialog, &SettingsDialog::imageSaveLevelsRightChanged, this, [this](int mask) {
                _imageSaveLevelMaskRight = mask;
                if (_controller)
                    _controller->setImageSaveLevelMask(CAM_RIGHT, mask);
            });
        }
        _settingsDialog->refreshLicenseInfo();
        _settingsDialog->exec();
    });

    _statusVersionLabel = new QLabel(this);
    _statusLicenseLabel = new QLabel(this);
    ui->statusbar->addWidget(_statusSettingsBtn);
    ui->statusbar->addPermanentWidget(_statusLicenseLabel);
    ui->statusbar->addPermanentWidget(_statusVersionLabel);

    // Setup realtime clock
    _clockTimer = new QTimer(this);
    connect(_clockTimer, &QTimer::timeout, this, [this]() {
        ui->lbl_clock->setText(QDateTime::currentDateTime().toString("yyyy-MM-dd HH:mm:ss"));
    });
    _clockTimer->start(500);
    ui->lbl_clock->setText(QDateTime::currentDateTime().toString("yyyy-MM-dd HH:mm:ss"));

    //log
    _logger = Log4Qt::Logger::rootLogger();
    _logger->setLevel(Log_Level_map.value(SP_GRAINBUDS_GET_LOG_LEVEL, Log4Qt::Level::INFO_INT));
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
    _panels[CAM_LEFT].imglbl_ac = ui->imglbl_ac_left;
    _panels[CAM_LEFT].imglbl_am = ui->imglbl_am_left;
    _panels[CAM_LEFT].lblIncome = ui->lblIncome_left;
    _panels[CAM_LEFT].lblGood = ui->lblGood_left;
    _panels[CAM_LEFT].lblRate = ui->lblRate_left;
    _panels[CAM_LEFT].lblInputHour = ui->lblInputHour_left;
    _panels[CAM_LEFT].txt_spMsg = ui->txt_spMsg_left;
    _panels[CAM_LEFT].btnReset = ui->btnReset_left;

    // Setup right camera panel
    _panels[CAM_RIGHT].source = CAM_RIGHT;
    _panels[CAM_RIGHT].imglbl_ac = ui->imglbl_ac_right;
    _panels[CAM_RIGHT].imglbl_am = ui->imglbl_am_right;
    _panels[CAM_RIGHT].lblIncome = ui->lblIncome_right;
    _panels[CAM_RIGHT].lblGood = ui->lblGood_right;
    _panels[CAM_RIGHT].lblRate = ui->lblRate_right;
    _panels[CAM_RIGHT].lblInputHour = ui->lblInputHour_right;
    _panels[CAM_RIGHT].txt_spMsg = ui->txt_spMsg_right;
    _panels[CAM_RIGHT].btnReset = ui->btnReset_right;

    // Connect runtime time-tampering detection to stop inspection
    if (_timeGuard) {
        connect(_timeGuard, &LicenseTimeGuard::timeTamperingDetected, this, [this]() {
            if (_controller) {
                _controller->deleteLater();
                _controller = nullptr;
            }
            _statusLicenseLabel->setStyleSheet("color: red; font-weight: bold;");
            _statusLicenseLabel->setText(QStringLiteral("License: 异常"));
            if (_panels[0].txt_spMsg) {
                _panels[0].txt_spMsg->append(TEXT_LOG(QStringLiteral("系统时间异常，检测已停止")));
                SP_LOG_INFO(QStringLiteral("系统时间异常，检测已停止"));
            }
        });
        connect(_timeGuard, &LicenseTimeGuard::daysRemainingUpdated, this, [this](int /*daysLeft*/) {
            updateLicenseLabel();
        });
    }

    // Initialize controller (skip if time tampering or license invalid)
    if (!_timeGuard || !_timeGuard->isTimeTampered()) {
        LicenseManager::LicenseStatus st = _licenseManager ? _licenseManager->checkLicense()
                                                           : LicenseManager::Invalid;
        if (st == LicenseManager::Valid || st == LicenseManager::Forever) {
            initController();
            // Start time guard only after license is confirmed valid
            if (_timeGuard)
                _timeGuard->start();
        }
    }

    // Connect reset buttons
    auto resetPanel = [this](CameraSource src) {
        CameraPanel & p = _panels[src];
        p.totalcnt = 0;
        p.goodcnt = 0;
        p.lblIncome->setText("0");
        p.lblGood->setText("0");
        p.lblRate->setText("N/A");
        p.txt_spMsg->append(TEXT_LOG(QString("reset count (%1)").arg(cameraSourceLabel(src))));
        SP_LOG_INFO(QString("reset count (%1)").arg(cameraSourceLabel(src)));
    };
    connect(ui->btnReset_left, &QPushButton::clicked, this, [=]() { resetPanel(CAM_LEFT); });
    connect(ui->btnReset_right, &QPushButton::clicked, this, [=]() { resetPanel(CAM_RIGHT); });

    // fourth, init UI
    initUI();

    // Initialize AlgoType combobox
    initAlgoTypeCombobox();

    picData8bit = new char[SIZE];



    ver.append("version:" + QString(VERSION));
    _statusVersionLabel->setText(ver.join("  "));

    if(!SP_VENUS_GRAINBUDS_SETTING_INSTANCE.isAutoTrig() && (!_timeGuard || !_timeGuard->isTimeTampered()))
    {
        // Set hardware trigger for both chains (only if controller was initialized)
        if (_controller) {
            for(int i = 0; i < 2; ++i) {
                ChainController * chain = _controller->chainController(static_cast<CameraSource>(i));
                if (chain)
                    QMetaObject::invokeMethod(chain, "setTriggerHW", Qt::QueuedConnection);
            }
        }
    }

    setWindowTitle("grainbuds_dual");

    // Show license activation window if license is invalid/expired
    showLicenseWindow();
}

void MainWindow::initController()
{
    _controller = new GrainBudsController(this);

    // Forward chain signals to MainWindow handlers
    connect(_controller, &GrainBudsController::newMessage, this, [this](CameraSource src, GRAINBUDS_MSGCODE code, const QString & msg) {
        handleNewMessage(src, code, msg);
    });
    connect(_controller, &GrainBudsController::stickLevel, this, [this](CameraSource src, int finalLevel, int frontLevel, int backLevel) {
        handleSticklvl(src, finalLevel, frontLevel, backLevel);
    });
    connect(_controller, &GrainBudsController::plcOnlineChanged, this, [this](CameraSource src, bool connected) {
        QLabel *lbl = (src == CAM_LEFT) ? ui->lbl_plcStatus_left : ui->lbl_plcStatus_right;
        lbl->setStyleSheet(connected ? "color: green;" : "color: red;");
    });
    connect(_controller, &GrainBudsController::cameraOnlineChanged, this, [this](CameraSource src, bool connected) {
        QLabel *lbl = (src == CAM_LEFT) ? ui->lbl_camStatus_left : ui->lbl_camStatus_right;
        lbl->setStyleSheet(connected ? "color: green;" : "color: red;");
    });
    connect(this, &MainWindow::algoInit, _controller, &GrainBudsController::algoInit);
    connect(_controller, &GrainBudsController::newFrame, this, [this](CameraSource src, const QImage &image, ALGO_TYPE type) {
        handleShowImage(src, image, type);
    });

    // BlindGrab PLC signals
    connect(_controller, &GrainBudsController::blindGrabParamRead,
            this, &MainWindow::handleBlindGrabParamRead);
    connect(_controller, &GrainBudsController::blindGrabProductTypeRead,
            this, &MainWindow::handleBlindGrabProductTypeRead);
    connect(_controller, &GrainBudsController::blindGrabReady,
            this, [this]() {
        if (_panels[0].txt_spMsg) {
            _panels[0].txt_spMsg->append(TEXT_LOG("盲抓PLC就绪"));
            SP_LOG_INFO(QStringLiteral("盲抓PLC就绪"));
        }
    });
    connect(_controller, &GrainBudsController::blindGrabConnectedChanged,
            this, [this](bool connected) {
        _blindGrabConnected = connected;
        ui->lbl_plcStatus_blindGrab->setStyleSheet(connected ? "color: green;" : "color: red;");
        if (!connected)
            ui->cmb_algoType->setEnabled(false);
    });
    connect(_controller, &GrainBudsController::blindGrabStatusChanged,
            this, [this](int state) {
        // Only allow algo type change when BlindGrab is in standby
        bool canChange = (state == BlindGrabRunState::STATE_STDBY);
        ui->cmb_algoType->setEnabled(canChange);
        // If a product sync is pending and PLC is now standby, perform the write
        if (canChange && _pendingBlindGrabSync) {
            _pendingBlindGrabSync = false;
            int curIdx = ui->cmb_algoType->currentIndex();
            if (_spmLoader && curIdx >= 0 && curIdx < _spmLoader->count()) {
                SpmLoader::AlgoTypeEntry curEntry = _spmLoader->typeAt(curIdx);
                sendBlindGrabProductType(curEntry.name);
                writeBlindGrabParamsToPlc(curEntry);
                if (_panels[0].txt_spMsg) {
                    _panels[0].txt_spMsg->append(TEXT_LOG(
                        QString("盲抓PLC就绪, 已同步产品: %1").arg(curEntry.name)));
                    SP_LOG_INFO(QString("盲抓PLC就绪, 已同步产品: %1").arg(curEntry.name));
                }
            }
        }
    });

    // Use queued invocation so init() runs after event loop starts
    QMetaObject::invokeMethod(_controller, "init", Qt::QueuedConnection);
}

MainWindow::~MainWindow()
{
    delete logTimer;
    delete outputTimer;
    delete _algoIni;
    delete _appIni;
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
        break;
    case GRAINBUDS_MSGCODE::ALGO_INIT_SUCCESS:
        break;
    case GRAINBUDS_MSGCODE::RESET_SYSTEM:
        break;
    default:
        break;
    }
    panel.txt_spMsg->append(TEXT_LOG(msg));
    SP_LOG_INFO(msg);
    panel.txt_spMsg->verticalScrollBar()->setValue(panel.txt_spMsg->verticalScrollBar()->maximum());
}

void MainWindow::initUI()
{
    // Show red license warning if time tampering detected
    if (_timeGuard && _timeGuard->isTimeTampered()) {
        _statusLicenseLabel->setStyleSheet("color: red; font-weight: bold;");
        _statusLicenseLabel->setText(QStringLiteral("License: 异常"));
        return;
    }

    // Update license label from LicenseManager
    updateLicenseLabel();

    _statusVersionLabel->setText(ver.join("  "));
}

void MainWindow::updateLicenseLabel()
{
    if (!_licenseManager) {
        _statusLicenseLabel->setText("");
        return;
    }

    LicenseManager::LicenseStatus st = _licenseManager->checkLicense();
    switch (st) {
    case LicenseManager::Forever:
        _statusLicenseLabel->setStyleSheet("color: green; font-weight: bold;");
        _statusLicenseLabel->setText(QStringLiteral("License: 永久授权"));
        break;
    case LicenseManager::Valid: {
        QDate exp = _licenseManager->expireDate();
        int days = exp.isValid() ? QDate::currentDate().daysTo(exp) : 0;
        if (days < 30)
            _statusLicenseLabel->setStyleSheet("color: red; font-weight: bold;");
        else if (days < 90)
            _statusLicenseLabel->setStyleSheet("color: orange; font-weight: bold;");
        else
            _statusLicenseLabel->setStyleSheet("color: green; font-weight: bold;");
        _statusLicenseLabel->setText(QStringLiteral("License: 临时授权"));
        break;
    }
    case LicenseManager::Expired:
        _statusLicenseLabel->setStyleSheet("color: red; font-weight: bold;");
        _statusLicenseLabel->setText(QStringLiteral("License: 已过期"));
        break;
    case LicenseManager::Invalid:
    default:
        _statusLicenseLabel->setStyleSheet("color: red; font-weight: bold;");
        _statusLicenseLabel->setText(QStringLiteral("License: 无效"));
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

    // Start controller and time guard now that license is valid
    if (!_timeGuard || !_timeGuard->isTimeTampered()) {
        if (_timeGuard)
            _timeGuard->start();
        if (!_controller)
            initController();

        if (!SP_VENUS_GRAINBUDS_SETTING_INSTANCE.isAutoTrig() && _controller) {
            for (int i = 0; i < 2; ++i) {
                ChainController * chain = _controller->chainController(static_cast<CameraSource>(i));
                if (chain)
                    QMetaObject::invokeMethod(chain, "setTriggerHW", Qt::QueuedConnection);
            }
        }
    }
}

void MainWindow::terminate()
{
    std::cout << "terminated!" << std::endl;
    exit(-1);
}


void MainWindow::updateLogPath()
{
    QDir dir;
    QString path = QCoreApplication::applicationDirPath() + "/logs/";
    if(!dir.mkpath(path))
        SP_LOG_WARN("log path create fail");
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


void MainWindow::handleShowImage(CameraSource src, const QImage &image, ALGO_TYPE type)
{
    CameraPanel & panel = panelFor(src);

    // Pick the target label based on algorithm type
    QLabel *targetLabel = (type == ALGO_TYPE::AM) ? panel.imglbl_am : panel.imglbl_ac;

    try {
        QImage objImgScaled = image.scaled(targetLabel->width(), targetLabel->height(), Qt::IgnoreAspectRatio, Qt::FastTransformation);
        targetLabel->setPixmap(QPixmap::fromImage(objImgScaled));
    } catch (const std::exception& e) {
        SP_LOG_WARN("handleShowImage exception: " + QString(e.what()));
    }
}

void MainWindow::on_btn_reboot_clicked()
{
    QString program = QApplication::applicationFilePath();
    QStringList arguments = QApplication::arguments();
    QString workingDirectory = QDir::currentPath();
    QProcess::startDetached(program, arguments, workingDirectory);
    QApplication::exit();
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

void MainWindow::handleSticklvl(CameraSource src, int finalLevel, int frontLevel, int backLevel)
{
    CameraPanel & panel = panelFor(src);
    auto formatDisplayLevel = [](int level, bool isFinal) -> QString {
        if(isFinal)
            return level == 0 ? QStringLiteral("----") : QString::number(level);
        return level == -2 ? QStringLiteral("----") : QString::number(level);
    };

    const QString resultText = QStringLiteral("综合结果%1，正光%2，背光%3")
        .arg(formatDisplayLevel(finalLevel, true))
        .arg(formatDisplayLevel(frontLevel, false))
        .arg(formatDisplayLevel(backLevel, false));
    panel.txt_spMsg->append(TEXT_LOG(resultText));
    SP_LOG_INFO(resultText);
    panel.txt_spMsg->verticalScrollBar()->setValue(panel.txt_spMsg->verticalScrollBar()->maximum());

    // Algo result protocol: 0=no stick, 1-2=best, 3-4=good, 5-6=bad
    if(finalLevel >= 1) // valid stick (not 0/no-stick)
    {
        panel.totalcnt++;
        if(finalLevel <= 4) // good (1-4: best + good)
            panel.goodcnt++;

        updateStatic(panel);

        StickResult sr;
        sr.isGood = finalLevel <= 4;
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
    if (_controller)
        _controller->resetStatus();

    // Reinit algos with new parameters
    emit algoInit();

    // Write the product type name to BlindGrab PLC
    sendBlindGrabProductType(entry.name);

    // Write blindgrab TLV block parameters to PLC (with product name check)
    writeBlindGrabParamsToPlc(entry);

    if (_panels[0].txt_spMsg) {
        _panels[0].txt_spMsg->append(TEXT_LOG(QString("产品类型切换: %1").arg(entry.name)));
        SP_LOG_INFO(QString("产品类型切换: %1").arg(entry.name));
    }
}

void MainWindow::handleBlindGrabParamRead(const QByteArray &plcData)
{
    if (plcData.isEmpty() || !_spmLoader || _spmLoader->count() == 0)
        return;

    // plcData contains TLV block records (without the 16-byte product name header)
    int curIdx = ui->cmb_algoType->currentIndex();
    if (curIdx < 0 || curIdx >= _spmLoader->count())
        return;

    SpmLoader::AlgoTypeEntry curEntry = _spmLoader->typeAt(curIdx);
    QByteArray spmBlockData = SpmLoader::blindGrabBlockData(curEntry.blindGrabData);

    // Compare PLC block data with SPM block data — PLC is authority, save to SPM if different
    if (!spmBlockData.isEmpty() && plcData != spmBlockData) {
        SP_LOG_INFO(QString("BlindGrab register blocks differ from SPM (%1), saving")
                    .arg(curEntry.name));
        QByteArray fullData = SpmLoader::buildBlindGrabData(curEntry.name, plcData);
        _spmLoader->updateBlindGrabData(curIdx, fullData);
        _spmLoader->save();
    } else if (spmBlockData.isEmpty()) {
        // No SPM data yet — store PLC data as initial
        QByteArray fullData = SpmLoader::buildBlindGrabData(curEntry.name, plcData);
        _spmLoader->updateBlindGrabData(curIdx, fullData);
        _spmLoader->save();
    }
}

void MainWindow::sendBlindGrabProductType(const QString &name)
{
    // Encode product name as 16 bytes (8 registers), null-padded
    QByteArray nameBytes = name.toUtf8().left(16);
    while (nameBytes.size() < 16)
        nameBytes.append('\0');

    // Update local tracking so subsequent writeBlindGrabParamsToPlc checks pass
    _plcProductType = name;

    if (_controller)
        _controller->sendBlindGrabProductType(nameBytes);
}

void MainWindow::handleBlindGrabProductTypeRead(const QByteArray &plcData)
{
    if (!_spmLoader || _spmLoader->count() == 0)
        return;

    // Decode product type name from PLC registers (null-terminated ASCII)
    QByteArray trimmed = plcData;
    int nullPos = trimmed.indexOf('\0');
    if (nullPos >= 0)
        trimmed.truncate(nullPos);
    _plcProductType = QString::fromUtf8(trimmed).trimmed();

    // Compare with current selection
    int curIdx = ui->cmb_algoType->currentIndex();
    if (curIdx < 0 || curIdx >= _spmLoader->count())
        return;

    SpmLoader::AlgoTypeEntry curEntry = _spmLoader->typeAt(curIdx);
    if (_plcProductType == curEntry.name) {
        SP_LOG_INFO("BlindGrab PLC product type matches current selection: " + curEntry.name);
        return;
    }

    // Product type differs — defer write until PLC is in standby
    SP_LOG_INFO("BlindGrab PLC product type mismatch (PLC: " + _plcProductType +
                ", current: " + curEntry.name + "), waiting for standby to sync");
    _pendingBlindGrabSync = true;

    if (_panels[0].txt_spMsg) {
        _panels[0].txt_spMsg->append(TEXT_LOG(
            QString("盲抓PLC产品类型不一致, 等待就绪后同步: %1").arg(curEntry.name)));
        SP_LOG_INFO(QString("盲抓PLC产品类型不一致, 等待就绪后同步: %1").arg(curEntry.name));
    }
}

void MainWindow::writeBlindGrabParamsToPlc(const SpmLoader::AlgoTypeEntry &entry)
{
    // Check product name: PLC product must match bin file header before writing params
    QString binProductName = SpmLoader::blindGrabProductName(entry.blindGrabData);
    if (_plcProductType != binProductName) {
        QString msg = QString("盲抓PLC产品名称不一致 (PLC: %1, 文件: %2), 不写入参数")
                      .arg(_plcProductType, binProductName);
        SP_LOG_WARN(msg);
        if (_panels[0].txt_spMsg)
            _panels[0].txt_spMsg->append(TEXT_LOG(msg));
        return;
    }

    // Extract TLV block data (skip 16-byte product name header) and write to PLC
    QByteArray blockData = SpmLoader::blindGrabBlockData(entry.blindGrabData);
    if (!blockData.isEmpty() && _controller)
        _controller->sendBlindGrabParam(blockData);
}
