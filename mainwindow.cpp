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
#include <QSettings>


int MainWindow::_frontTrigCnt = 0;
int MainWindow::_backTrigCnt = 0;
int MainWindow::_faInpFrmCnt = 0;
int MainWindow::_fbInpFrmCnt = 0;

extern char * VERSION;
extern std::atomic_flag isbusy;

extern Log4Qt::Logger * _logger;

#define IPSTR "%0.%1.%2.%3"
#ifdef _TEST
#define STARTIP 83
#else
#define STARTIP 50
#endif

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

MainWindow* MainWindow::_mypoint = nullptr;

//Device offline callback function.
void GX_STDC MainWindow::GX_STDC OnDeviceOfflineCallbackFun(void* pUserParam)
{
    //After receiving the offline notification, the user needs to notify
    //the main thread actively to stop acquiring or closing the device.
    SP_LOG_ERROR("front camera offline");
    emit _mypoint->camOffLine(0);
    return;
}

void GX_STDC MainWindow::OnFrameCallbackFun(GX_FRAME_CALLBACK_PARAM* pFrame)
{
    _frontTrigCnt++;
    SP_LOG_INFO("trig count is:" + QString::number(_frontTrigCnt));
    if (pFrame->status == GX_FRAME_STATUS_SUCCESS)
    {
        //对图像进行某些操作
        emit _mypoint->newImage(*pFrame);
    }
    else if (pFrame->status == GX_FRAME_STATUS_INCOMPLETE)
    {
        _faInpFrmCnt++;
        emit _mypoint->newImage(*pFrame);
        SP_LOG_INFO("incomplete frame" + QString::number(_faInpFrmCnt));
    }
    //    SP_PRINT("front camera incomplete frame is: " + QString::number(fInpFrm));
    return;
}

float calcLight(cv::Mat img)
{
    // 定义截取区域
    cv::Rect region_of_interest(SP_GRAINBUDS_BRI_X_POINT, SP_GRAINBUDS_BRI_Y_POINT, 32, 32); // x, y, width, height
    // 截取图像的一部分
    cv::Mat image = img(region_of_interest);
    cv::Mat imgGray;
    cv::cvtColor(image, imgGray, CV_BGR2GRAY);
    cv::Scalar grayScalar = cv::mean(imgGray);
    float imgGrayLight = grayScalar.val[0];
    return imgGrayLight;
}



MainWindow::MainWindow(QWidget *parent) :
    QMainWindow(parent),
    ui(new Ui::MainWindow),
    softTrigTimer(new QTimer),
    streamTrigTimer(new QTimer),
    _callAlgoTimer(new QTimer),
    logTimer(new QTimer)
{
    ui->setupUi(this);
    connect(this,&MainWindow::newImage,this,&MainWindow::slotShowImage);
    connect(this,&MainWindow::camOffLine,this,&MainWindow::handleCameraOffline);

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
    updateLogPath();//立即生成日志文件夹
    connect(logTimer, &QTimer::timeout, this, &MainWindow::updateLogPath);
    logTimer->setInterval(5 * 60 * 1000);
    logTimer->start();
    SP_LOG_INFO("log init success");

    _mypoint = this;
    QFile themeFile("default_style.qss");
    if (themeFile.open(QIODevice::ReadOnly | QIODevice::Text))
    {
        this->setStyleSheet(QString(themeFile.readAll()));
    }

    imglbl = new ImageLabel();
    ui->grid_img->addWidget(imglbl,0,0);

    startupTime = QDateTime::currentDateTime();

    connect(softTrigTimer, &QTimer::timeout, this, &MainWindow::trigger_once);
    softTrigTimer->setInterval(200);

    connect(_callAlgoTimer, &QTimer::timeout, this, &MainWindow::handleTestAlgo);
    _callAlgoTimer->setInterval(150);

    _findCamTimer = new QTimer();
    connect(_findCamTimer, &QTimer::timeout, this, &MainWindow::findCamera);
    _findCamTimer->setInterval(1000);

    _algoIni = new QSettings("algo.ini", QSettings::IniFormat);
    _appIni = new QSettings("grainbuds.ini", QSettings::IniFormat);


    controller = new GrainBudsController();
    tcontroller = new QThread();
    controller->moveToThread(tcontroller);
    connect(tcontroller, &QThread::started, controller, &GrainBudsController::init);
    connect(controller, &GrainBudsController::newMessage, this, &MainWindow::handleNewMessage);
    connect(controller, &GrainBudsController::RemoteAction, this, &MainWindow::handleRemoteAction);
    connect(controller, &GrainBudsController::algoResult, this, &MainWindow::getAlgoResult);
    connect(controller, &GrainBudsController::syncClock, this, &MainWindow::syncClock);
    connect(controller, &GrainBudsController::newTrig, this, &MainWindow::interruptedHandler);
    connect(this, &MainWindow::algoInit, controller, &GrainBudsController::algoInit);
    connect(this,&MainWindow::newImage,controller,&GrainBudsController::handleNewImage);
    connect(this,&MainWindow::camInit,controller,&GrainBudsController::handleCamInit);

    connect(controller, &GrainBudsController::setExp, this, &MainWindow::handleSetExp);
    connect(this,&MainWindow::setExpFinish,controller,&GrainBudsController::handleSetExpFinish);
    tcontroller->start();

    //init camera
    initCamera();

    // fourth, init UI
    initUI();

    picData8bit = new char[SIZE];

    _url.setScheme("ftp");
    _url.setPort(21);

    _nam=new QNetworkAccessManager();

    connect(_nam, &QNetworkAccessManager::finished, this, &MainWindow::uploadDone);


    generateStatus();

    ver.append("version:" + QString(VERSION));
    ui->lbl_ver->setText(ver.join("\n"));

    //    initAlgo();

    ui->rad_noImg->click();

    if(!SP_VENUS_GRAINBUDS_SETTING_INSTANCE.isAutoTrig())
        on_rad_hw_clicked();
    //ui->rad_SingleFile->click();
    //ui->rad_notCallAlgo->click();
    setWindowTitle("grainbuds_front");
}

MainWindow::~MainWindow()
{
    if(!SP_VENUS_GRAINBUDS_SETTING_INSTANCE.isAutoTrig())
    {
        GX_STATUS status;
        for(int i = 0; i < _usedCamCnt; i++)
        {
            CloseDevice(i);
        }
        status = GXCloseLib();
    }

    if(picData8bit)
        delete []picData8bit;
    delete ui;

}

void MainWindow::handleNewMessage(GRAINBUDS_MSGCODE code, const QString & msg)
{
    switch (code) {
    case GRAINBUDS_MSGCODE::CCD_CONFIG_VAL:
        _status = msg;
        break;
    case GRAINBUDS_MSGCODE::ALGO_INIT_SUCCESS:
        if(msg == "success" && SP_VENUS_GRAINBUDS_SETTING_INSTANCE.isAutoTrig())
        {
            _algoInitSuccess = true;
            _callAlgoTimer->start();
        }
        else
            _algoInitSuccess = false;
        break;
    case GRAINBUDS_MSGCODE::RESET_SYSTEM:
        _isMeetFrontFLD = false;
        _isMeetBackFLD = false;
        _frontTrigCnt = 0;
        _backTrigCnt = 0;
        break;
    default:
        break;
    }
    ui->txt_spMsg->append(TEXT_LOG(msg));
    ui->txt_spMsg->verticalScrollBar()->setValue(ui->txt_spMsg->verticalScrollBar()->maximum());
}

void MainWindow::initCamera()
{
#ifdef _TEST
    _usedCamCnt = 1;
#endif
    SP_LOG_INFO("init camera");
    getLocalIp();
    if(SP_VENUS_GRAINBUDS_SETTING_INSTANCE.isAutoTrig())
    {
        return;
    }
    for(int i = 0; i < _needCamCnt; i++)
    {
        _camStats[i] = -1;
        _hDevice[i] = nullptr;
    }

    //初始化库
    GX_STATUS status = GXInitLib();
    if (status != GX_STATUS_SUCCESS)
    {
        SP_LOG_ERROR("相机库初始化失败");
        //        emit camInit(false);
        return;
    }
    else
        SP_LOG_INFO("相机库初始化成功");
    _findCamTimer->start();
    //reset camera
    //    status = resetCamera();
    //    if(status == GX_STATUS_SUCCESS)
    //    {
    //        emit camInit(true);
    //    }
    //    else
    //    {
    //        emit camInit(false);
    //        SP_LOG_INFO("相机复位失败");
    //    }
}

GX_STATUS MainWindow::openDevice(int no_)
{
    SP_LOG_INFO("open device " + QString::number(no_));
    //打开设备
    QString name = SP_GRAINBUDS_CHAIN_NAME;
    GX_STATUS stat = GX_STATUS_SUCCESS;
    bool bImplementPacketSize = false;
    _stOpenParam[no_].accessMode = GX_ACCESS_EXCLUSIVE;
    _stOpenParam[no_].openMode = GX_OPEN_USERID;
    _stOpenParam[no_].pszContent = (char*)name.toStdString().c_str();
    //      SP_LOG_INFO("device name:" + name + "************************")
    stat = GXOpenDevice(&_stOpenParam[no_], &_hDevice[no_]);
    _camStats[no_] = stat;
    if (stat == GX_STATUS_SUCCESS)
    {
        //Defines the handle to the offline callback function.
        GX_EVENT_CALLBACK_HANDLE hCB;
        //Registers device offline callback function.
        if(no_ == 0)
            GXRegisterDeviceOfflineCallback(_hDevice[no_],NULL,OnDeviceOfflineCallbackFun, &hCB);

        // 判断设备是否支持流通道数据包功能
        stat = GXIsImplemented(_hDevice[no_], GX_INT_GEV_PACKETSIZE,&bImplementPacketSize);
        if (bImplementPacketSize)
        {
            // 设置为当前设备的流通道包长值
            int64_t packetSize = 8192;
#ifdef _TEST
            packetSize = 1492;
#endif
            stat = GXSetInt (_hDevice[no_], GX_INT_GEV_PACKETSIZE, packetSize);
            if (stat != GX_STATUS_SUCCESS)
            {
                SP_LOG_ERROR("设置最优包长失败");
                return stat;
            }
            //set packet delay
            int64_t nPacketDelay = 40000;//32000;
#ifdef _TEST
            nPacketDelay = 0;
#endif
            stat = GXSetInt(_hDevice[no_], GX_INT_GEV_PACKETDELAY, nPacketDelay);
            if (stat != GX_STATUS_SUCCESS)
            {
                SP_LOG_ERROR("设置包间隔失败");
                return stat;
            }
        }
        //设置采集 buffer 个数
        stat = GXSetAcqusitionBufferNumber(_hDevice[no_],20);
        if (stat != GX_STATUS_SUCCESS)
        {
            SP_LOG_ERROR("设置采集ｂｕｆｆｅｒ失败");
            return stat;
        }

        //设置是否触发
        stat = GXSetEnum(_hDevice[no_], GX_ENUM_TRIGGER_MODE, GX_TRIGGER_MODE_ON);
        if (stat != GX_STATUS_SUCCESS) {
            SP_LOG_ERROR("设置是否触发失败");
            return stat;
        }

        //设置触发模式
        stat = GXSetEnum(_hDevice[no_], GX_ENUM_TRIGGER_SOURCE,GX_TRIGGER_SOURCE_LINE0);
        if (stat != GX_STATUS_SUCCESS) {
            SP_LOG_ERROR("设置硬件触发模式失败");
            return stat;
        }

        int64_t nValue = 0;
        stat = GXGetInt(_hDevice[no_], GX_INT_ESTIMATED_BANDWIDTH, &nValue);
        if(stat == GX_STATUS_SUCCESS)
            SP_LOG_INFO("预估带宽:" + QString::number(nValue));

        //设置曝光
        stat = GXSetFloat(_hDevice[0], GX_FLOAT_EXPOSURE_TIME,SP_GRAINBUDS_AM_EXP);
        if(stat != GX_STATUS_SUCCESS)
        {
            SP_LOG_WARN("设置曝光失败");
        }

        //设置增益
        stat = GXSetFloat(_hDevice[0], GX_FLOAT_GAIN,SP_GRAINBUDS_AM_GAIN);
        if(stat != GX_STATUS_SUCCESS)
        {
            SP_LOG_WARN("设置增益失败");
        }

        //注册图像处理回调函数
        if(no_ == 0)
            stat = GXRegisterCaptureCallback(_hDevice[no_], NULL,OnFrameCallbackFun);

        //开采
        stat = GXSendCommand(_hDevice[no_], GX_COMMAND_ACQUISITION_START);
        if(stat != GX_STATUS_SUCCESS)
        {
            //            GX_VERIFY_NO_RET(stat);
            SP_LOG_INFO("camera " + QString::number(no_) + " 采集失败");
            return stat;
        }
        else
            SP_LOG_INFO("camera " + QString::number(no_) + " 采集成功");

        SP_LOG_INFO("camera " + QString::number(no_) + " open success");
    }
    return stat;
}
void MainWindow::initUI()
{
    // save file option
    if(_isSaveLocal)
        ui->rad_local->setChecked(true);
    else
        ui->rad_ftp->setChecked(true);

    if(_saveOption == SAVE_FILE_OPTION::NO_FILE)
    {
        ui->rad_noFile->setChecked(true);
        controller->setSaveImg(false);
    }
    else if(_saveOption == SAVE_FILE_OPTION::SINGLE_FILE)
    {
        ui->rad_SingleFile->setChecked(true);
        controller->setSaveImg(true);
    }
    else if(_saveOption == SAVE_FILE_OPTION::MULTI_FILE)
    {
        ui->rad_multiFile->setChecked(true);
        controller->setSaveImg(false);
    }

    switch (_showImg) {
    case SHOWIMG_ENUM::SHOWNOIMG:
        ui->rad_algoImg->setChecked(true);
        controller->setShowImg(true);
        break;
    case SHOWIMG_ENUM::SHOWIMGBYTRIG:
        ui->rad_TrigImg->setChecked(true);
        controller->setShowImg(true);
        break;
    case SHOWIMG_ENUM::SHOWIMGBYALGO:
        ui->rad_algoImg->setChecked(true);
        controller->setShowImg(true);
        break;
    case SHOWIMG_ENUM::SHOWALLIMGBYALGO:
        ui->rad_allAlgoImg->setChecked(true);
        controller->setShowImg(true);
        break;
    default:
        break;
    }

    // file format mode
    if ((_file_Format & FILE_FORMAT::FILE_FORMAT_RAW32) == FILE_FORMAT::FILE_FORMAT_RAW32)
        ui->chk_raw32->setChecked(true);
    if ((_file_Format & FILE_FORMAT::FILE_FORMAT_RAW8) == FILE_FORMAT::FILE_FORMAT_RAW8)
        ui->chk_raw8->setChecked(true);
    if ((_file_Format & FILE_FORMAT::FILE_FORMAT_BMP) == FILE_FORMAT::FILE_FORMAT_BMP)
        ui->chk_bmp->setChecked(true);
    if ((_file_Format & FILE_FORMAT::FILE_FORMAT_BMP8) == FILE_FORMAT::FILE_FORMAT_BMP8)
        ui->chk_bmp8->setChecked(true);

    // set ftp settings
    on_btn_ftpReset_clicked();

    if(_callAlg)
        ui->rad_callAlgo->setChecked(true);
    else
        ui->rad_notCallAlgo->setChecked(true);

    ui->txt_ftpAddr->setText(SP_GRAINBUDS_FTP_IP);
    ui->txt_ftpUser->setText(SP_GRAINBUDS_FTP_USER);
    ui->txt_ftppass->setText(SP_GRAINBUDS_FTP_PASSWD);

    _url.setHost(ui->txt_ftpAddr->text());
    _url.setUserName(ui->txt_ftpUser->text());
    _url.setPassword(ui->txt_ftppass->text());

    ui->lbl_ver->setText(ver.join("\n"));
}

void MainWindow::terminate()
{
    std::cout << "terminated!" << std::endl;
    exit(-1);
}


void MainWindow::SetTime()
{
    QString time = QDateTime::currentDateTime().toString("yyyy/MM/dd hh:mm:ss");
    //    QDateTime end = QDateTime::currentDateTime();

    //    QString duration = "Has started ";
    //    int p = startupTime.daysTo(end);
    //    duration += QString::number(p) + " days ";
    //    end.addDays(-1 * p);
    //    p = startupTime.secsTo(end);
    //    int h = p / 3600;
    //    duration += QString::number(h) + " hours ";
    //    p= p % 3600;
    //    int m = p / 60;
    //    duration += QString::number(m) + " minutes ";
    //    p= p % 60;
    //    duration += QString::number(p) + " secs ";
    //    time = time + "       " + duration;
    ui->label->setText(time + "  " + _status);
}


void MainWindow::updateLogPath()
{
    QDir dir;
    QString path = QCoreApplication::applicationDirPath() + "/logs/" + QDate::currentDate().toString("yyyy") + "/" + QDate::currentDate().toString("MM");
    if(!dir.mkpath(path))
        qDebug()<<"log path create fail";
    if(_logPath.isEmpty() || _logPath.compare(path) != 0)
    {
        _logPath = path;
        _logger->removeAllAppenders();
        //控制日志文本格式
        Log4Qt::PatternLayout * lay=new Log4Qt::PatternLayout(Log4Qt::PatternLayout::TTCC_CONVERSION_PATTERN);
        lay->setConversionPattern("%-d{MM-dd HH:mm:ss.zzz} [%c]-[%p] %m%n");
        lay->activateOptions();

        //控制日志输出方式，控制台、文件、日滚动等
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


void MainWindow::initAlgo()
{
    emit algoInit();
}

void MainWindow::GetImage(unsigned int * ptr_am, unsigned int* ptr_ac, unsigned int* ptr_bc)
{
    SP_LOG_INFO("Get Image.");
    softTrigTimer->stop();

    unsigned int * pccd = nullptr;  // use to show img and save img
    bool isArgbData = false;

    if (redunCnt == 0)
    {
        ++signalCnt;
    }
    else
    {
        --redunCnt;
    }

    if (_showImg != SHOWIMG_ENUM::SHOWNOIMG && !_callAlg)
    {
        //set ARGB data
        switch (_showImg) {
        case SHOWIMG_ENUM::SHOWALLIMGBYALGO:
        case SHOWIMG_ENUM::SHOWIMGBYALGO:
        case SHOWIMG_ENUM::SHOWIMGBYTRIG:
        {
            if(ptr_am != nullptr)
                pccd = ptr_am;
            else if(ptr_ac != nullptr)
                pccd = ptr_ac;
            else
                return;
            int j = 0;
            for(int i = 0; i < VALID_SIZE; ++i)
            {
                argbData[j] = pccd[i] | 0xFF000000;
                j++;
            }
            if(ptr_bc != nullptr)
            {
                pccd = ptr_bc;
                for(int i = 0; i < VALID_SIZE; ++i)
                {
                    if(pccd)
                        argbData[j] = pccd[i] | 0xFF000000;
                    else
                        argbData[j] = 0xff000000;
                    j++;
                }
            }
            SP_LOG_INFO("make c1 and c2 argb img.");
            isArgbData = true;

            break;
        }
        default:
            break;
        }

        if (isArgbData)
        {
            QImage img(reinterpret_cast<unsigned char *>(argbData), Img_width, Img_height, QImage::Format_ARGB32);
            //            QImage img(reinterpret_cast<unsigned char *>(argbData), Img_width, Img_height, QImage::Format_ARGB32);
            imglbl->setScaledContents(true);
            imglbl->setPixmap(QPixmap::fromImage(img));
            SP_LOG_INFO("show img.");
        }
    }

    // Save file
    if((_saveOption != SAVE_FILE_OPTION::NO_FILE))
    {
        QDateTime start = QDateTime::currentDateTime();
        QString fileName = start.toString("yyyyMMddHHmmsszzz");
        if(_saveOption == SAVE_FILE_OPTION::MULTI_FILE)
            fileName = fileName + QString("(%1)").arg(_multiFileIndexNo ++);

        if((_file_Format & FILE_FORMAT_RAW32) == FILE_FORMAT_RAW32)
        {
            if(ptr_am != nullptr)
                _mapImgs.insert(fileName + "_am.32.raw", ptr_am);
            if(ptr_ac != nullptr)
                _mapImgs.insert(fileName + "_ac.32.raw", ptr_ac);
            if(ptr_bc != nullptr)
                _mapImgs.insert(fileName + "_bc.32.raw", ptr_bc);
        }

        if((_file_Format & FILE_FORMAT_BMP) == FILE_FORMAT_BMP)
        {
            if(ptr_am != nullptr)
            {
                _mapImgs.insert(fileName + "_am.24.bmp",ptr_am);
            }
            if(ptr_ac != nullptr)
            {
                _mapImgs.insert(fileName + "_ac.24.bmp",ptr_ac);
            }
            if(ptr_bc != nullptr)
            {
                _mapImgs.insert(fileName + "_bc.24.bmp",ptr_bc);
            }
        }

        //立即存图
        if(SP_GRAINBUDS_SAVE_ERR_PIC_BY_TRIG && !_callAlg)
        {
            handleSaveImg(true);
        }
    }

    //不存图且不调用算法的时候直接释放图像内存
    if(_saveOption == SAVE_FILE_OPTION::NO_FILE && !_callAlg)
    {
        if(ptr_am)
        {
            delete ptr_am;
            std::cout<<"delete:"<<ptr_am<<endl;
        }
        if(ptr_ac)
        {
            delete ptr_ac;
            std::cout<<"delete:"<<ptr_ac<<endl;
        }
        if(ptr_bc)
        {
            delete ptr_bc;
            std::cout<<"delete:"<<ptr_bc<<endl;
        }
    }

    if(_isTimerTrigger)
        softTrigTimer->start();
    SP_LOG_INFO("Get Image finished!");
}

void MainWindow::TestJson()
{
    std::string res = "{\"n\":1,\"bi\":[{\"iarea\":2345.1,\"iper\":109.2,\"oarea\":6566.0,\"oper\":140}]}";

    int n;
    std::cout << QDateTime::currentDateTime().toString("hh:mm:ss.zzz").toStdString() << std::endl;
    //for(int i = 0; i < 1000; ++i)
    //{
    QJsonObject obj = QJsonDocument::fromJson(QString::fromStdString(res).toUtf8()).object();
    n = obj["n"].toInt();
    //}
    std::cout << QDateTime::currentDateTime().toString("hh:mm:ss.zzz").toStdString() << std::endl;
    std::cout << n << std::endl;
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
            // details of connection
            SP_LOG_INFO("Test network connections -> name: " + iface.name() + ", mac: " + iface.hardwareAddress());

            // this loop is important
            for (int j = 0; j < iface.addressEntries().count(); j++)
            {
                if(!iface.addressEntries().at(j).ip().toIPv4Address())
                    continue;
                QString ip = iface.addressEntries().at(j).ip().toString();
                ver.append(ip);
                SP_LOG_INFO(" -> " + ip + " / " + iface.addressEntries().at(j).netmask().toString());
                controller->setCamIP(ip);
                result = true;
            }
        }
    }

    if (!result)
        ver.append("network not avaliable!");

    return result;
}

void MainWindow::trigger_once()
{
    // Send software trigger
    GX_STATUS emStatus = GXSendCommand(_hDevice[0], GX_COMMAND_TRIGGER_SOFTWARE);
    if(emStatus != GX_STATUS_SUCCESS)
        ui->txt_spMsg->append(TEXT_LOG("软触发失败!"));
    else
        ui->txt_spMsg->append(TEXT_LOG("软触发成功!"));
}



void MainWindow::interruptedHandler(unsigned int * ptr_am, unsigned int* ptr_ac, unsigned int* ptr_bc)
{
    GetImage(ptr_am,ptr_ac,ptr_bc);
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
        generateStatus();
        reply->deleteLater();
    }
    if(!_mapImgs.isEmpty())
    {
        _savedList.append(_mapImgs.first());
        _mapImgs.remove(_mapImgs.firstKey());
        if(_mapImgs.count() == 0)
        {
            emit saveImgFinished(_savedList);
            _savedList.clear();
        }
    }
    SP_LOG_INFO("save image reply released!");
}
void MainWindow::uploadProgress(qint64 bsent, qint64 btotal)
{
    if (bsent == btotal)
        --_bufferedCount;
    _ftpStatus = QString("ftp progress:%1%").arg(QString::number(100.0 * bsent / btotal,'f', 2));
    generateStatus();
}

void MainWindow::syncClock(int redun_, int fpga)
{
    //system("poke 0x43c20008 0x00440003");  // release ccd buffer, image will be refreshed by trigger
    redunCnt = redun_;
    redunCntFPGA = fpga;
    signalCnt = -1;
    _frontTrigCnt = 0;
    _backTrigCnt = 0;

    _secondTimeCallalgo = false;
    _isAlgoSkiped = false;
    _isAlgoFinish = true;
    _algoImgCap = false;
    _fpgaImgCap = false;
    SP_LOG_INFO("MainWindow algo redun:" + QString::number(redun_) + "  FPGA redun:" + QString::number(fpga));
}

void MainWindow::getAlgoResult( const GrainBudsResult & v_)
{
    if (!_showalgoResult)
        return;
    QStringList desc;
    ui->txt_algoResult->append("algo result:----------");
    ui->txt_algoResult->append(desc.join("\n"));
    ui->txt_algoResult->verticalScrollBar()->setValue(ui->txt_algoResult->verticalScrollBar()->maximum());

}

void MainWindow::handleRemoteAction(QJsonObject settings)
{
    if (settings.contains("openftp"))
    {
        bool openftp = settings["openftp"].toBool();
        if(openftp)
        {
            _saveOption = SAVE_FILE_OPTION::SINGLE_ALGO_FILE;
            ui->rad_ftp->setChecked(true);
            on_rad_ftp_clicked();
            ui->txt_ftpAddr->setText(settings["ftpaddr"].toString());
            ui->txt_ftpUser->setText(settings["ftpuser"].toString());
            ui->txt_ftppass->setText(settings["ftppass"].toString());

            if(settings.contains("imgbmp"))
            {
                bool imgbmp = settings["imgbmp"].toBool();
                ui->chk_bmp->setChecked(imgbmp);
                on_chk_bmp_stateChanged(imgbmp);
            }
            else
            {
                ui->chk_bmp->setChecked(false);
                on_chk_bmp_stateChanged(false);
            }

            if(settings.contains("imgbmp8"))
            {
                bool imgbmp = settings["imgbmp8"].toBool();
                ui->chk_bmp8->setChecked(imgbmp);
                on_chk_bmp8_stateChanged(imgbmp);
            }
            else
            {
                ui->chk_bmp8->setChecked(false);
                on_chk_bmp8_stateChanged(false);
            }

            if(settings.contains("imgraw"))
            {
                bool imgbmp = settings["imgraw"].toBool();
                ui->chk_bmp8->setChecked(imgbmp);
                on_chk_bmp8_stateChanged(imgbmp);
            }
            else
            {
                ui->chk_raw32->setChecked(false);
                on_chk_raw32_stateChanged(false);
            }

            if(settings.contains("imgraw8"))
            {
                bool imgbmp = settings["imgraw8"].toBool();
                ui->chk_raw8->setChecked(imgbmp);
                on_chk_raw8_stateChanged(imgbmp);
            }
            else
            {
                ui->chk_raw8->setChecked(false);
                on_chk_raw8_stateChanged(false);
            }

            bool imgh1 = settings["imgh1"].toBool();
            bool imgh2 = settings["imgh2"].toBool();

            ui->rad_camera1->setChecked(imgh1);
            on_rad_camera1_clicked();
            ui->rad_camera2->setChecked(imgh2);
            on_rad_camera2_clicked();

            if (imgh1)
                on_rad_camera1_clicked();

            if (imgh2)
                on_rad_camera2_clicked();


            this->on_btn_ftpOK_clicked();
        }
        else
        {
            _saveOption = SAVE_FILE_OPTION::NO_FILE;
            ui->rad_local->setChecked(true);
            on_rad_local_clicked();
            ui->rad_noFile->setChecked(true);
            on_rad_noFile_clicked();
        }
    }
    else
    {
        _saveOption = SAVE_FILE_OPTION::NO_FILE;
    }
}

void MainWindow::generateStatus()
{
    _status = QString("Black:0x%1,Expo:%2,Gain:%3,LevelTran:0x%4").arg(_darkCorner,0, 16 )
            .arg(_expoTime).arg(_gain).arg(_levelTran,0,16);
    if(_saveOption != SAVE_FILE_OPTION::NO_FILE && !_isSaveLocal)
        _status = _status + ";" + _ftpStatus;
}

void MainWindow::on_rad_local_clicked()
{
    _isSaveLocal = true;
}

void MainWindow::on_rad_ftp_clicked()
{
    _isSaveLocal = false;
}


void MainWindow::on_rad_hw_clicked()
{
    GX_STATUS emStatus = GX_STATUS_SUCCESS;
    for(int i = 0; i < _usedCamCnt; i++)
    {
        if(!_hDevice[i])
            continue;
        emStatus = GXSetEnum(_hDevice[i], GX_ENUM_TRIGGER_SOURCE, GX_TRIGGER_SOURCE_LINE0);
        if (emStatus != GX_STATUS_SUCCESS)
        {
            //            GX_VERIFY_NO_RET(emStatus);
        }
    }
    ui->rad_hw->setChecked(true);
}

void MainWindow::on_rad_software_clicked()
{
    _isTimerTrigger = true;
    GX_STATUS emStatus = GX_STATUS_SUCCESS;
    for(int i = 0; i < _usedCamCnt; i++)
    {
        emStatus = GXSetEnum(_hDevice[i], GX_ENUM_TRIGGER_SOURCE, GX_TRIGGER_SOURCE_SOFTWARE);
        if (emStatus != GX_STATUS_SUCCESS)
        {
            ui->txt_spMsg->append(TEXT_LOG("设置软触发失败!"));
            continue;
        }
    }
    softTrigTimer->start();
    ui->rad_software->setChecked(true);
}

void MainWindow::on_rad_once_clicked()
{
    GX_STATUS emStatus = GX_STATUS_SUCCESS;
    for(int i = 0; i < _usedCamCnt; i++)
    {
        if(_camReady)
        {
            emStatus = GXSetEnum(_hDevice[i], GX_ENUM_TRIGGER_SOURCE, GX_TRIGGER_SOURCE_SOFTWARE);
            if (emStatus != GX_STATUS_SUCCESS)
            {
                ui->txt_spMsg->append(TEXT_LOG("设置软触发失败!"));
                continue;
            }
            // Send software trigger
            emStatus = GXSendCommand(_hDevice[i], GX_COMMAND_TRIGGER_SOFTWARE);
            //        usleep(30000);
            //        emStatus = GXSendCommand(_hDevice[i], GX_COMMAND_TRIGGER_SOFTWARE);
        }
        else
        {
            SP_LOG_WARN("camera not ready");
            ui->txt_spMsg->append(TEXT_LOG("camera not ready"));
        }
    }
    ui->rad_once->setChecked(true);
}


void MainWindow::on_chk_raw32_stateChanged(int)
{
    if(ui->chk_raw32->isChecked())
        _file_Format = _file_Format | FILE_FORMAT::FILE_FORMAT_RAW32;
    else
        _file_Format = _file_Format & ( ~ FILE_FORMAT::FILE_FORMAT_RAW32);
}

void MainWindow::on_chk_raw8_stateChanged(int)
{
    if(ui->chk_raw8->isChecked())
        _file_Format = _file_Format | FILE_FORMAT::FILE_FORMAT_RAW8;
    else
        _file_Format = _file_Format & ( ~ FILE_FORMAT::FILE_FORMAT_RAW8);

}

void MainWindow::on_chk_bmp_stateChanged(int)
{
    if(ui->chk_bmp->isChecked())
        _file_Format = _file_Format | FILE_FORMAT::FILE_FORMAT_BMP;
    else
        _file_Format = _file_Format & (~FILE_FORMAT::FILE_FORMAT_BMP);
}

void MainWindow::on_chk_bmp8_stateChanged(int)
{
    if(ui->chk_bmp8->isChecked())
        _file_Format = _file_Format | FILE_FORMAT::FILE_FORMAT_BMP8;
    else
        _file_Format = _file_Format & (~FILE_FORMAT::FILE_FORMAT_BMP8);
}

void MainWindow::on_rad_noFile_clicked()
{
    _saveOption = SAVE_FILE_OPTION::NO_FILE;
    controller->setSaveImg(false);
}

void MainWindow::on_rad_SingleFile_clicked()
{
    _saveOption = SAVE_FILE_OPTION::SINGLE_FILE;
    controller->setSaveImg(true);
}

void MainWindow::on_rad_multiFile_clicked()
{
    _saveOption = SAVE_FILE_OPTION::MULTI_FILE;
    controller->setSaveImg(false);
}

void MainWindow::on_rad_SingleByAlgo_clicked()
{
    _saveOption = SAVE_FILE_OPTION::SINGLE_ALGO_FILE;
    controller->setSaveImg(false);
}

void MainWindow::on_rad_notCallAlgo_clicked()
{
    controller->setCallAlg(false);
    _callAlg = false;
    ui->txt_spMsg->append(TEXT_LOG("don't call algo"));
    ui->txt_spMsg->verticalScrollBar()->setValue(ui->txt_spMsg->verticalScrollBar()->maximum());
}

void MainWindow::on_rad_callAlgo_clicked()
{
    controller->setCallAlg(true);
    _callAlg = true;
    ui->txt_spMsg->append(TEXT_LOG("call algo"));
    ui->txt_spMsg->verticalScrollBar()->setValue(ui->txt_spMsg->verticalScrollBar()->maximum());
}

void MainWindow::on_btn_ftpOK_clicked()
{
    QString ip = ui->txt_ftpAddr->text();
    QString user = ui->txt_ftpUser->text();
    QString pass = ui->txt_ftppass->text();

    SP_VENUS_GRAINBUDS_SETTING_INSTANCE.setFtp_ip(ip);
    SP_VENUS_GRAINBUDS_SETTING_INSTANCE.setFtp_user(user);
    SP_VENUS_GRAINBUDS_SETTING_INSTANCE.setFtp_passwd(pass);
    _appIni->sync();

    _url.setHost(ip);
    _url.setUserName(user);
    _url.setPassword(pass);
}

void MainWindow::on_btn_ftpReset_clicked()
{
    QString ip = SP_GRAINBUDS_FTP_IP;
    QString user = SP_GRAINBUDS_FTP_USER;
    QString pass = SP_GRAINBUDS_FTP_PASSWD;

    QLineEdit * ftpaddr = ui->txt_ftpAddr;
    ftpaddr->setText(ip);
    ui->txt_ftpUser->setText(user);
    ui->txt_ftppass->setText(pass);

    _url.setHost(ip);
    _url.setUserName(user);
    _url.setPassword(pass);

}

void MainWindow::on_btn_algoOK_clicked()
{
    //    initAlgo();
}

void MainWindow::on_btn_algoReset_clicked()
{
    //    initAlgo();
}

void MainWindow::on_rad_camera1_clicked()
{
    chead = CAMERA_HEAD_1;
    ui->txt_spMsg->append(TEXT_LOG("switch to head 1"));
    ui->txt_spMsg->verticalScrollBar()->setValue(ui->txt_spMsg->verticalScrollBar()->maximum());

}

void MainWindow::on_rad_camera2_clicked()
{
    chead = CAMERA_HEAD_2;
    ui->txt_spMsg->append(TEXT_LOG("switch to head 2"));
    ui->txt_spMsg->verticalScrollBar()->setValue(ui->txt_spMsg->verticalScrollBar()->maximum());

}

void MainWindow::on_rad_noImg_clicked()
{
    _showImg = SHOWIMG_ENUM::SHOWNOIMG;
    ui->txt_spMsg->append(TEXT_LOG("switch to show no img"));
    ui->txt_spMsg->verticalScrollBar()->setValue(ui->txt_spMsg->verticalScrollBar()->maximum());
    controller->setShowImg(false);
}

void MainWindow::on_rad_TrigImg_clicked()
{
    _showImg = SHOWIMG_ENUM::SHOWIMGBYTRIG;
    ui->txt_spMsg->append(TEXT_LOG("switch to show img by trig"));
    ui->txt_spMsg->verticalScrollBar()->setValue(ui->txt_spMsg->verticalScrollBar()->maximum());
    controller->setShowImg(true);
}

void MainWindow::on_rad_algoImg_clicked()
{
    _showImg = SHOWIMG_ENUM::SHOWIMGBYALGO;
    ui->txt_spMsg->append(TEXT_LOG("switch to show img by algo"));
    ui->txt_spMsg->verticalScrollBar()->setValue(ui->txt_spMsg->verticalScrollBar()->maximum());
    controller->setShowImg(true);
}

void MainWindow::on_rad_allAlgoImg_clicked()
{
    _showImg = SHOWIMG_ENUM::SHOWALLIMGBYALGO;
    ui->txt_spMsg->append(TEXT_LOG("show all img by algo"));
    ui->txt_spMsg->verticalScrollBar()->setValue(ui->txt_spMsg->verticalScrollBar()->maximum());
    controller->setShowImg(true);
}

void MainWindow::on_btn_writeReg_clicked()
{
    QString text = ui->textEdit->toPlainText();
    bool isok = false;
    int i = 0;
    int i2c[2];
    foreach (QString t, text.split(",")) {
        int reg = t.toInt(&isok, 16);
        if(isok)
        {
            i2c[i] = reg;
        }
        else
            break;
        ++i;
    }

    if(i == 2)
    {
        ui->txt_spMsg->append(TEXT_LOG("write " + text));
        ui->txt_spMsg->verticalScrollBar()->setValue(ui->txt_spMsg->verticalScrollBar()->maximum());
    }
    else
    {
        ui->textEdit->append("<font color='red'> error!</font>");
    }

}

void MainWindow::on_btn_guide_clicked()
{
    ui->txt_spMsg->append(TEXT_LOG("run guide "));
    ui->txt_spMsg->verticalScrollBar()->setValue(ui->txt_spMsg->verticalScrollBar()->maximum());
    _appIni->setValue("isRunGuideApp", true);
    _appIni->sync();
    system("reboot");
}

void MainWindow::on_rad_showNolog_clicked()
{
    _showalgoResult = false;
}

void MainWindow::on_rad_showalgoLog_clicked()
{
    _showalgoResult = true;
}

void MainWindow::on_btn_reboot_clicked()
{
    QString program = QApplication::applicationFilePath();
    QStringList arguments = QApplication::arguments();
    QString workingDirectory = QDir::currentPath();
    QProcess::startDetached(program, arguments, workingDirectory);
    QApplication::exit();
}


void MainWindow::handleSaveImg(bool issave_)
{
    if(!issave_)
    {
        emit saveImgFinished(_mapImgs.values());
        _mapImgs.clear();
    }
    QByteArray arr;
    unsigned int* ptr = nullptr;
    int i = 1;
    foreach (QString key, _mapImgs.keys()) {
        SP_LOG_INFO(QString::number(i++));
        arr.clear();
        ptr = _mapImgs[key];
        if((_file_Format & FILE_FORMAT_BMP) == FILE_FORMAT_BMP)
        {
            for(int i = 0; i < VALID_SIZE; ++i)
                ptr[i] = ptr[i] | 0xFF000000;
            QImage img(reinterpret_cast<uchar *>(ptr),Img_width, Valid_height, QImage::Format_ARGB32);
            QBuffer buffer(&arr);
            buffer.open(QIODevice::WriteOnly);
            img.save(&buffer, "bmp");
            buffer.close();
        }
        else if((_file_Format & FILE_FORMAT_RAW32) == FILE_FORMAT_RAW32)
        {
            arr = QByteArray(reinterpret_cast<char *>(ptr), VALID_SIZE32);
        }
        saveSingle(key,arr);
    }
}

void MainWindow::saveSingle(QString fn_, QByteArray arr_)
{
    if(_isSaveLocal)
    {
        QFile f(fn_);
        f.open(QIODevice::OpenModeFlag::WriteOnly);
        f.write(arr_);
        f.close();
    }
    else
    {
        _url.setPath(fn_);
        QNetworkReply * reply = _nam->put(QNetworkRequest(_url), arr_);
        connect(reply, &QNetworkReply::uploadProgress, this, &MainWindow::uploadProgress);
    }
}

GX_STATUS MainWindow::CloseDevice(int no_)
{
    SP_LOG_INFO("close device " + QString::number(no_));
    GX_STATUS emStatus = GX_STATUS_SUCCESS;
    if(_hDevice[no_] != nullptr)
    {
        //停采
        emStatus = GXSendCommand(_hDevice[no_], GX_COMMAND_ACQUISITION_STOP);
        if (emStatus != GX_STATUS_SUCCESS)
        {
            _camStats[no_] = emStatus;
        }
        //注册图像处理回调函数
        emStatus = GXUnregisterCaptureCallback(_hDevice[no_]);
        if (emStatus != GX_STATUS_SUCCESS)
        {
            _camStats[no_] = emStatus;
        }

        emStatus = GXCloseDevice(_hDevice[no_]);
        if (emStatus != GX_STATUS_SUCCESS)
        {
            _camStats[no_] = emStatus;
        }
        _hDevice[no_] = nullptr;
    }
    return emStatus;
}


GX_STATUS MainWindow::setTrigger(GX_DEV_HANDLE m_hDevice, GX_FEATURE_ID emFeatureID)
{
    GX_STATUS emStatus = GX_STATUS_SUCCESS;
    uint32_t ui32EntryNums = 0;
    GX_ENUM_DESCRIPTION* pEnumDescription;
    size_t nSize;
    int64_t i64CurrentValue = 0;

    // Get entry quantity firstly
    emStatus = GXGetEnumEntryNums(m_hDevice, emFeatureID, &ui32EntryNums);
    if (emStatus != GX_STATUS_SUCCESS)
    {
        return emStatus;
    }

    try
    {
        // Alloc memory for struct GX_ENUM_DESCRIPTION
        pEnumDescription = new GX_ENUM_DESCRIPTION[ui32EntryNums];
        nSize =  ui32EntryNums * sizeof(GX_ENUM_DESCRIPTION);
    }
    catch (std::bad_alloc &e)
    {
        SP_LOG_ERROR("Allocate Enum Description Failed!");
        return emStatus;
    }

    // Get description from device
    emStatus = GXGetEnumDescription(m_hDevice, emFeatureID, pEnumDescription, &nSize);
    if (emStatus != GX_STATUS_SUCCESS)
    {
        RELEASE_ALLOC_ARR(pEnumDescription);
        return emStatus;
    }

    // Get current setting
    emStatus = GXGetEnum(m_hDevice, emFeatureID, &i64CurrentValue);
    if (emStatus != GX_STATUS_SUCCESS)
    {
        RELEASE_ALLOC_ARR(pEnumDescription);
        return emStatus;
    }

    // Release memory for struct GX_ENUM_DESCRIPTION
    RELEASE_ALLOC_ARR(pEnumDescription);

    return GX_STATUS_SUCCESS;
}

void MainWindow::slotShowImage(GX_FRAME_CALLBACK_PARAM &pf)
{
    QString imgType;
    QString path = QApplication::applicationDirPath() + "/%0/";
    QString fileName = "%0_" + QDateTime::currentDateTime().toString("yyyyMMddHHmmsszzz") + ".tif";

    if (_isMeetFrontFLD)
    {
        imgType = "ac";
        path = path.arg(imgType);
        if(isDirExist(path))
            fileName = path + fileName.arg(imgType);
    }
    else
    {
        imgType = "am";
        path = path.arg(imgType);
        if(isDirExist(path))
            fileName = path + fileName.arg(imgType);
    }
    //    _isMeetFrontFLD = !_isMeetFrontFLD;

    if(_setMode || _saveOption != SAVE_FILE_OPTION::NO_FILE || _showImg == SHOWIMG_ENUM::SHOWIMGBYTRIG)
    {
        SP_LOG_INFO("show img start");
        QImage image;
        cv::Mat mat;// = new Mat;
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

        if(_setMode)
        {
            if(_adjustType == ALGO_TYPE::AM)
            {
                setExp(AM, mat);
            }
            else
            {
                float bri = calcLight(mat);
                SP_LOG_INFO("adjust ac light is:" + QString::number(bri));
                if(bri < 240)
                {
                    emit setExpFinish(AC,true);
                    SP_VENUS_GRAINBUDS_SETTING_INSTANCE.setFrontCoef(SP_GRAINBUDS_STAND_AC_BRI / bri);
                }
                else
                {
                    emit setExpFinish(AC,false);
                    SP_VENUS_GRAINBUDS_SETTING_INSTANCE.setBackCoef(SP_GRAINBUDS_BACK_COEF * bri / SP_GRAINBUDS_STAND_AC_BRI );
                }

                _setMode = false;
                on_rad_hw_clicked();
                SP_LOG_INFO("曝光设置完成");
            }
        }
        if (_saveOption != SAVE_FILE_OPTION::NO_FILE)
        {
            cv::imwrite(fileName.toStdString(),mat);
            SP_LOG_INFO("save img end");
        }

        // Display the image
        if(_showImg == SHOWIMG_ENUM::SHOWIMGBYTRIG)
        {
            switch(mat.type())
            {
            case CV_8UC1:
                // QImage构造：数据，宽度，高度，每行多少字节，存储结构
                image = QImage((const unsigned char*)mat.data, mat.cols, mat.rows, mat.step, QImage::Format_Grayscale8);
                break;
            case CV_8UC3:
                image = QImage((const unsigned char*)mat.data, mat.cols, mat.rows, mat.step, QImage::Format_RGB888);
                image = image.rgbSwapped(); // BRG转为RGB
                break;
            case CV_8UC4:
                image = QImage((const unsigned char*)mat.data, mat.cols, mat.rows, mat.step, QImage::Format_ARGB32);
                break;

            default:
                break;
            }
            QImage objImgScaled = image.scaled(imglbl->width(),imglbl->height(),Qt::IgnoreAspectRatio, Qt::FastTransformation);
            imglbl->setPixmap(QPixmap::fromImage(objImgScaled));
            SP_LOG_INFO("show img end");
        }
    }
}

void MainWindow::slotSaveImageFile(QString fileName)
{
    if(!(m_objImageForSave.save(fileName)))
    {
        QMessageBox::about(this, tr("Save image"), tr("Save image faild!"));
    }
}

void MainWindow::handleTestAlgo()
{
    GX_FRAME_CALLBACK_PARAM  pfram;
    if(!_algoInitSuccess || !SP_VENUS_GRAINBUDS_SETTING_INSTANCE.isAutoTrig())
    {
        return;
    }
    static int cnt = 0;
    if(cnt == 60)
    {
        cnt = 0;
        return;
    }
    else
        cnt++;

    if(_algoInitSuccess && cnt < 21)
    {
        _sendTrigCnt++;;;

        SP_LOG_INFO("trig begin" + QString::number(_sendTrigCnt));
        emit _mypoint->newImage(pfram);
        emit _mypoint->newImage(pfram);
        usleep(60000);
        emit _mypoint->newImage(pfram);
    }
}

void MainWindow::findCamera()
{
    SP_LOG_DEBUG("find camera");
    GX_STATUS status = GXUpdateDeviceList(&_nDeviceNum, 1000);
    if ((status != GX_STATUS_SUCCESS)||(_nDeviceNum < _needCamCnt))
    {
        //camInit(false);
        return;
    }
    else
    {
        SP_LOG_INFO("dev count:" + QString::number(_nDeviceNum));
        _findCamTimer->stop();
        if(resetCamera() == GX_STATUS_SUCCESS)
        {
            emit camInit(true);
            _camReady = true;
        }
        else
            _findCamTimer->start();
    }
}

void MainWindow::handleCameraOffline(int)
{
    _camReady = false;
    emit camInit(false);
    _findCamTimer->start();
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

GX_STATUS MainWindow::setCameraIp()
{
    SP_LOG_INFO("set camera ip");
    GX_STATUS status;
    QStringList ipList;
    _macIpMap.clear();
    _usedCamCnt = 0;
    if(!_localIp.isEmpty())
    {
        ipList = _localIp.split(".");
    }
    else
    {
        return GX_STATUS_ERROR;
    }

    for(int i = 1; i < _nDeviceNum + 1; i++)
    {
        GX_DEVICE_IP_INFO stIPInfo;
        //Gets the network information for the first device .
        status = GXGetDeviceIPInfo(i, &stIPInfo);
        if(status != GX_STATUS_SUCCESS)
        {
            SP_LOG_INFO("list ip info fail");
            return status;
        }
        else
        {
            _macIpMap.insert(QString(stIPInfo.szMAC),QString(stIPInfo.szIP));
        }
    }

    QString macAddr;
    int startIndex = 0;
    int endIndex = 0;
    QString newIp;
    QString gateWay;
    GX_DEVICE_BASE_INFO *pBaseinfo = new GX_DEVICE_BASE_INFO[_nDeviceNum];
    GX_DEVICE_BASE_INFO *ptr = pBaseinfo;
    size_t nSize = _nDeviceNum * sizeof(GX_DEVICE_BASE_INFO);
    //Gets the basic information of all devices.
    status = GXGetAllDeviceBaseInfo(pBaseinfo, &nSize);
    SP_LOG_INFO("get all dev info");
    if(status != GX_STATUS_SUCCESS)
    {
        return status;
    }
    for(int i = 0; i < _nDeviceNum; i++)
    {
        macAddr = pBaseinfo->szDeviceID;
        startIndex = macAddr.indexOf("(", 0);
        endIndex = macAddr.indexOf(")", startIndex);
        macAddr = macAddr.mid(startIndex + 1, endIndex - startIndex - 1);
        if(QString(pBaseinfo->szUserID) == SP_GRAINBUDS_CHAIN_NAME)
        {
            _usedCamCnt++;
            _macArry[0] = macAddr;
            newIp = QString(IPSTR).arg(ipList[0]).arg(ipList[1]).arg(ipList[2]).arg(QString::number(STARTIP + SP_GRAINBUDS_SLAVE_ADDR));
            SP_LOG_DEBUG("new ip:" + newIp);
            if(_macIpMap[macAddr] != newIp)
            {
                gateWay = QString(IPSTR).arg(ipList[0]).arg(ipList[1]).arg(ipList[2]).arg("1");
                status = GXGigEIpConfiguration(macAddr.toStdString().c_str(), GX_IP_CONFIGURE_STATIC_IP,newIp.toStdString().c_str(), "255.255.255.0",gateWay.toStdString().c_str(), pBaseinfo->szUserID);
                if(status != GX_STATUS_SUCCESS)
                {
                    return status;
                }
            }
        }
        pBaseinfo++;
    }
    delete []ptr;
    SP_LOG_INFO("set camera ip success");
    return status;
}

void MainWindow::getLocalIp()
{
    QString ip;
    QStringList ipList;
    foreach (QNetworkInterface netInterface, QNetworkInterface::allInterfaces())
    {
        QList<QNetworkAddressEntry> entryList = netInterface.addressEntries();
        //遍历每一个IP地址(每个包含一个IP地址，一个子网掩码和一个广播地址)
        foreach(QNetworkAddressEntry entry, entryList)
        {
            ip = entry.ip().toString();
            QStringList l = ip.split(".");
#ifdef _TEST
            if(l[0] == "192" && l[1] =="168" && QString(l[2]).length() == 2)//ip for data(plc)
#else
            if(l[0] == "20" && l[1] =="0" && QString(l[2]).length() == 3)//ip for camera
#endif
            {
                ipList = l;
                SP_LOG_INFO("mainwindow get local ip is:" + ip);
                _localIp = ip;
                break;
            }
            else
            {
                ip.clear();
            }
        }
    }
}

GX_STATUS MainWindow::resetCamera()
{
    SP_LOG_INFO("开始复位相机");
    _macArry.clear();
    _macArry<<""<<""<<""<<""<<""<<"";
    //枚举设备列表
    GX_STATUS status = GXUpdateDeviceList(&_nDeviceNum, 1000);
    if((status != GX_STATUS_SUCCESS)||(_nDeviceNum < _needCamCnt))
    {
        SP_LOG_ERROR("相机离线");
        return GX_STATUS_ERROR;
    }
    else
    {
        SP_LOG_INFO("dev count:" + QString::number(_nDeviceNum));
        status = setCameraIp();
        if(status != GX_STATUS_SUCCESS)
        {
            SP_LOG_ERROR("相机IP设置失败");
            return status;
        }
    }

    SP_LOG_DEBUG("usedcamcnt is:" + QString::number(_usedCamCnt) + ",needcnt is:" + QString::number(_needCamCnt));
    if(_usedCamCnt != _needCamCnt)
        return GX_STATUS_ERROR;
    for(int i = 0; i < _usedCamCnt; i++)
    {
        if(_hDevice[i] != nullptr)
        {
            status = CloseDevice(i);
            if(status != GX_STATUS_SUCCESS)
                SP_LOG_INFO("camera " + QString::number(i) + " 关闭失败");
        }

        status = openDevice(i);
        if(status != GX_STATUS_SUCCESS)
        {
            //相机打开失败，复位一次，然后打开
            status = GXGigEResetDevice(_macArry[i].toStdString().c_str(),GX_MANUFACTURER_SPECIFIC_RECONNECT);
            if(status == GX_STATUS_SUCCESS)
            {
                SP_LOG_INFO("reset相机成功");
                status = status = openDevice(i);
                if(status != GX_STATUS_SUCCESS)
                {
                    SP_LOG_INFO("camera " + QString::number(i) + " 打开失败");
                    return status;
                }
            }
            else
            {
                SP_LOG_INFO("camera " + QString::number(i) + " 复位失败");
                return status;
            }
        }
    }
    SP_LOG_INFO("相机复位成功");
    return status;
}


void MainWindow::handleSetExp(ALGO_TYPE t_)
{
    _adjustType = t_;
    if(t_ == AM)
    {
        _setMode = true;
        _firstAdjust = true;
    }
    on_rad_once_clicked();
}

bool MainWindow::setExp(ALGO_TYPE t_,cv::Mat& mat)
{
    bool finish = false;
    GX_STATUS status = GX_STATUS_ERROR;
    double exp = -1,gain = -1;

    if(_firstAdjust)
    {
        //获取增益
        status = GXGetFloat(_hDevice[0], GX_FLOAT_GAIN,&gain);
        if(status != GX_STATUS_SUCCESS)
        {
            SP_LOG_WARN("获取增益失败");
            on_rad_once_clicked();
            return false;
        }
        else
        {
            if(gain > SP_GRAINBUDS_AM_MAX_GAIN)
            {
                gain = SP_GRAINBUDS_AM_MAX_GAIN;
                status = GXSetFloat(_hDevice[0], GX_FLOAT_GAIN,gain);
                if(status != GX_STATUS_SUCCESS)
                {
                    SP_LOG_WARN("设置增益失败");
                }
                else
                    _curGain = gain;
                on_rad_once_clicked();
                return false;
            }
            else if(gain < SP_GRAINBUDS_AM_MIN_GAIN)
            {
                gain = SP_GRAINBUDS_AM_MIN_GAIN;
                status = GXSetFloat(_hDevice[0], GX_FLOAT_GAIN,gain);
                if(status != GX_STATUS_SUCCESS)
                {
                    SP_LOG_WARN("设置增益失败");
                }
                else
                    _curGain = gain;
                on_rad_once_clicked();
                return false;
            }
            else
            {
                _curGain = gain;
            }
        }
        //获取曝光
        status = GXGetFloat(_hDevice[0], GX_FLOAT_EXPOSURE_TIME,&exp);
        if(status != GX_STATUS_SUCCESS)
        {
            SP_LOG_WARN("获取曝光失败");
            on_rad_once_clicked();
            return false;
        }
        else
        {
            if(exp > SP_GRAINBUDS_AM_MAX_EXP)
            {
                exp = SP_GRAINBUDS_AM_MAX_EXP;
                status = GXSetFloat(_hDevice[0], GX_FLOAT_EXPOSURE_TIME,exp);
                if(status != GX_STATUS_SUCCESS)
                {
                    SP_LOG_WARN("设置曝光失败");
                }
                else
                    _curExp = exp;
                on_rad_once_clicked();
                return false;
            }
            else if(exp < SP_GRAINBUDS_AM_MIN_EXP)
            {
                exp = SP_GRAINBUDS_AM_MIN_EXP;
                status = GXSetFloat(_hDevice[0], GX_FLOAT_EXPOSURE_TIME,exp);
                if(status != GX_STATUS_SUCCESS)
                {
                    SP_LOG_WARN("设置曝光失败");
                }
                else
                    _curExp = exp;
                on_rad_once_clicked();
                return false;
            }
            else
            {
                _curExp = exp;
            }
        }
        _firstAdjust = false;
    }

    cv::Mat result;
    mat.convertTo(result,-1,SP_GRAINBUDS_BACK_COEF);
    float bri = calcLight(result);
    SP_LOG_INFO(QString("cur gain is:%0, expose is:%1,brightness is:%2").arg(QString::number(_curGain)).arg(QString::number(_curExp)).arg(QString::number(bri)));
    if(bri < SP_GRAINBUDS_AM_MIN_BRI)//亮度比最小亮度还要小,需要调大曝光或增益
    {
        if(abs(SP_GRAINBUDS_AM_MAX_EXP - _curExp) < 5)//当前已经接近最大曝光,将增益调大1
        {
            gain = _curGain + 1;
            if(gain > SP_GRAINBUDS_AM_MAX_GAIN)
            {
                SP_LOG_WARN("没有找到合适的曝光和增益组合，亮度偏小，请调整光圈");
                _setMode = false;
                emit setExpFinish(AM,false);
            }
            else
            {
                status = GXSetFloat(_hDevice[0], GX_FLOAT_GAIN,gain);
                if(status != GX_STATUS_SUCCESS)
                {
                    SP_LOG_WARN("设置增益失败");
                }
                else
                    _curGain = gain;
            }
        }
        else
        {
            exp = _curExp + 5; /*(SP_GRAINBUDS_AM_MAX_EXP + _curExp) / 2*/;
            status = GXSetFloat(_hDevice[0], GX_FLOAT_EXPOSURE_TIME,exp);
            if(status != GX_STATUS_SUCCESS)
            {
                SP_LOG_WARN("设置曝光失败");
            }
            else
                _curExp = exp;
        }
    }
    else if(bri > SP_GRAINBUDS_AM_MAX_BRI)
    {
        if(abs(_curExp - SP_GRAINBUDS_AM_MIN_EXP)  < 5)//当前已经接近最小曝光,将增益调小1
        {
            gain = _curGain - 1;
            if(gain < SP_GRAINBUDS_AM_MIN_GAIN)
            {
                SP_LOG_WARN("没有找到合适的曝光和增益组合，亮度偏大，请调整光圈");
                _setMode = false;
                emit setExpFinish(AM,false);
            }
            else
            {
                status = GXSetFloat(_hDevice[0], GX_FLOAT_GAIN,gain);
                if(status != GX_STATUS_SUCCESS)
                {
                    SP_LOG_WARN("设置增益失败");
                }
                else
                    _curGain = gain;
            }
        }
        else
        {
            exp = _curExp - 5; //(SP_GRAINBUDS_AM_MIN_EXP + _curExp) / 2;
            status = GXSetFloat(_hDevice[0], GX_FLOAT_EXPOSURE_TIME,exp);
            if(status != GX_STATUS_SUCCESS)
            {
                SP_LOG_WARN("设置曝光失败");
            }
            else
                _curExp = exp;
        }
    }
    else
    {
        SP_LOG_INFO(QString("cur ex is:%0,gain is:%1").arg(QString::number(_curExp)).arg(QString::number(_curGain)));
        SP_VENUS_GRAINBUDS_SETTING_INSTANCE.setAmExp(_curExp);
        SP_VENUS_GRAINBUDS_SETTING_INSTANCE.setAmGain(_curGain);
        emit setExpFinish(AM,true);
        finish = true;
    }
    if(_setMode && !finish)
        on_rad_once_clicked();
}

