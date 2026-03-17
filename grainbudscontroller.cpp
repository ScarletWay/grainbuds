/**************************************************************************
**
** Copyright (C) 2018 Wuxi Speedpro Ltd.
** Contact: http://www.speedpro.cn/
**
** This file (grainbudscontroller.cpp) is part of the Speedpro Venus project.
**
**************************************************************************/
#include "grainbudscontroller.h"
#include "Common.h"
#include <math.h>
#include <opencv2/opencv.hpp>
#include <opencv2/imgproc/imgproc.hpp>
#include <unistd.h>
using namespace Speedpro::Venus::GrainBuds;

GrainBudsController* GrainBudsController::_mypoint = nullptr;
int GrainBudsController::_frontTrigCnt = 0;
int GrainBudsController::_faInpFrmCnt = 0;

#ifdef _TEST
#define STARTIP 83
#else
#define STARTIP 50
#endif
#define IPSTR "%0.%1.%2.%3"

#define FRAME_CNT_EVERY_CYCLE 2
#define MAX_INP_FRAME_CNT 2
#define MAX_CONT_TRIG_ERR_CNT 2
#define MIN_FEEDING_INTVL 100
#define CAM_ERR_LVL (-1)
#define ALGO_PAT_DIR(cname) QString("/mnt/pat_dir/grainbuds/%0/%1/").arg(SP_GRAINBUDS_LINE_ID).arg(cname)
//int ZWCnt = 0;

GrainBudsController::GrainBudsController(CameraSource camSource, QObject *parent) : QObject(parent), _cameraSource(camSource)
{
    qRegisterMetaType<GRAINBUDS_MSGCODE>("GRAINBUDS_MSGCODE");
    qRegisterMetaType<GRAINBUDS_ERRTYPE>("GRAINBUDS_ERRTYPE");
    qRegisterMetaType<ALGO_TYPE>("ALGO_TYPE");
    qRegisterMetaType<QList<unsigned int*>>("QList<unsigned int*>");
    qRegisterMetaType<GX_FRAME_CALLBACK_PARAM>("GX_FRAME_CALLBACK_PARAM &");
    qRegisterMetaType<net_parameter>("net_parameter");
    qRegisterMetaType<net_result>("net_result ");
    qRegisterMetaType<ImageInfo>("ImageInfo &");
    qRegisterMetaType<SaveImgResult>("SaveImgResult &");
    qRegisterMetaType<GX_FRAME_CALLBACK_PARAM>("FRAME_MSG &");
}

GrainBudsController::~GrainBudsController()
{

}

void GrainBudsController::initSystem(QJsonObject json)
{
}

void GrainBudsController::reset()
{
    if(_acImgList.isEmpty() && _amImgList.isEmpty())
    {
        //复位时重新读取ini文件
        SP_VENUS_GRAINBUDS_SETTING_INSTANCE.settingReset();
        //复位时重新初始化算法
        int ret = 0;
        QString fn;
        QStringList l = spDirOperation::getEntryList(ALGO_PAT_DIR(cameraLabel()),QDir::Dirs | QDir::NoDotAndDotDot,QStringList("*"),QDir::Time);
        if(!l.isEmpty())
        {
            QString cmd;
            fn = l.first();
            if(spDirOperation::dirExsist(fn))
            {
                cmd = QString("rm -rf \"%0\" ").arg(fn);
                ret = system(cmd.toStdString().c_str());
            }
            if(ret == 0)
            {
                QString cmd = QString("cp -r \"%0%1\" ./").arg(ALGO_PAT_DIR(cameraLabel())).arg(fn);
                ret = system(cmd.toStdString().c_str());
                SP_VENUS_GRAINBUDS_SETTING_INSTANCE.setAlgoType(fn);
                SP_LOG_INFO("get latest algo pram from nas success");
            }
        }
        if(ret != 0)
        {
            SP_LOG_WARN("get algo param from nas failed");
        }
        emit algoInit();
    }


    _waitTrigSync = true;
    _stickNo = 0;//SP_GRAINBUDS_CAM_OFFSET_CNT + SP_GRAINBUDS_BOW_OFFSET_CNT;
    _isLastResult = false;
    _lastResult = 0;
    _lasQueryTrigCnt = -1;
    _curIndex = 0;
    //clear all result
    _amlvlList.clear();
    _aclvlList.clear();

    //clear copyed image data and list
    foreach (FRAME_MSG p, _amImgList) {
        delete p.pImgBuf;
    }

    foreach (FRAME_MSG p, _acImgList) {
        delete p.pImgBuf;
    }

    _amImgList.clear();
    _acImgList.clear();

    _totalAcTrigCnt = 0;
    _totalAmTrigCnt = 0;
    _isMeetFLD = false;

    //重置设备id,sn和型号
    _lineId = SP_GRAINBUDS_LINE_ID;

    _contDefCnt = 0;
    //复位棒子个数，清空算法队列和弓弯队列,并给
    _totalResultCnt = SP_GRAINBUDS_CAM_OFFSET_CNT;
    _algoResList.clear();
//    ZWCnt = 0;
    _bowResList.clear();
    for(int i = 0; i < SP_GRAINBUDS_CAM_OFFSET_CNT; i ++)
    {
        _algoResList.append(0);
    }
    for(int i = 0; i < SP_GRAINBUDS_BOW_OFFSET_CNT + SP_GRAINBUDS_CAM_OFFSET_CNT; i++)
        _bowResList.append(0);
    _contResMate = 0;

    //发送复位完成信号
    net_parameter netp(NET_ACTIONS::RESET_FINISH, CALLER::PROC_CTL);
    emit executeModbusDate(netp);

    //清除之前保存的亮度
    _amBriList.clear();
}

void GrainBudsController::resetQueue()
{
    reset();
}

void GrainBudsController::init()
{
    _mypoint = this;

    _isLastResult = false;
    _lastResult = 0;
    _lasQueryTrigCnt = -1;
    _curIndex = 0;
    _redunCntBC = 0;
    //clear all result
    _amlvlList.clear();
    _aclvlList.clear();

    if(_lastReadBowTime.isNull())
    {
        _lastReadBowTime = QDateTime::currentDateTime();
    }

    resetQueue();

    talgo_ac = new QThread();
    algo_ac = new algoAdapter(ALGO_TYPE::AC, _cameraSource);
    connect(talgo_ac, &QThread::started, algo_ac, &algoAdapter::init);
    connect(this, &GrainBudsController::callac, algo_ac, &algoAdapter::callAlgo);
    connect(algo_ac, &algoAdapter::resultReady, this, &GrainBudsController::getAlgoResult);
    connect(algo_ac, &algoAdapter::InitReady, this, &GrainBudsController::InitReady);
    connect(algo_ac, &algoAdapter::staticAddrReady, this, &GrainBudsController::staticAddrReady);
    connect(this, &GrainBudsController::algoInit, algo_ac, &algoAdapter::algoInit);
    algo_ac->moveToThread(talgo_ac);
    talgo_ac->start(QThread::NormalPriority);

    talgo_am = new QThread();
    algo_am = new algoAdapter(ALGO_TYPE::AM, _cameraSource);
    connect(talgo_am, &QThread::started, algo_am, &algoAdapter::init);
    connect(this, &GrainBudsController::callam, algo_am, &algoAdapter::callAlgo);
    connect(algo_am, &algoAdapter::resultReady, this, &GrainBudsController::getAlgoResult);
    connect(algo_am, &algoAdapter::InitReady, this, &GrainBudsController::InitReady);
    connect(algo_am, &algoAdapter::staticAddrReady, this, &GrainBudsController::staticAddrReady);
    connect(this, &GrainBudsController::algoInit, algo_am, &algoAdapter::algoInit);
    algo_am->moveToThread(talgo_am);
    talgo_am->start(QThread::NormalPriority);
    emit algoInit();

    _netUdp = new net_module(NET_ADAPTER_TYPE::UDP, QThread::Priority::TimeCriticalPriority);
    connect(_netUdp, &net_module::result, this, &GrainBudsController::handleUdp);
    connect(this,&GrainBudsController::executeUdpDate,_netUdp,&net_module::execute);

    _netModbus = new net_module(NET_ADAPTER_TYPE::MODBUS, QThread::Priority::TimeCriticalPriority);
    connect(_netModbus, &net_module::result, this, &GrainBudsController::handleNetwork);
    connect(this,&GrainBudsController::executeModbusDate,_netModbus,&net_module::execute);
    connect(_netModbus,&net_module::connectState,this,&GrainBudsController::plcConnectState);

    _netFtp = new net_module(NET_ADAPTER_TYPE::FTPUPLOADER, QThread::Priority::IdlePriority);
    connect(_netFtp, &net_module::result, this, &GrainBudsController::handleSaveImg);
    connect(this,&GrainBudsController::executeFtpUpload,_netFtp,&net_module::execute);

    //read plc status
    _getCmdTimer = new QTimer;
    _getCmdTimer->setInterval(150);
    connect(_getCmdTimer,&QTimer::timeout,this,&GrainBudsController::getPlcCmd);

    //find all device every 5 minute
    _findAllDevTimer = new QTimer;
#ifdef _TEST
    _findAllDevTimer->setInterval(1000);
#else
    _findAllDevTimer->setInterval(500);
#endif
    connect(_findAllDevTimer,&QTimer::timeout,this,&GrainBudsController::findDevs);
    _findAllDevTimer->start();

    _trigCalcTimer = new QTimer;
    _trigCalcTimer->setInterval(50);
    connect(_trigCalcTimer,&QTimer::timeout,this,&GrainBudsController::handleTrigCntCalc);
    connect(this,&GrainBudsController::lostImage,this,&GrainBudsController::handleNewImage);

    // Connect camera frame signal to image handler
    connect(this, &GrainBudsController::newFrame, this, &GrainBudsController::handleNewImage);

    // Soft trigger timer
    _softTrigTimer = new QTimer;
    _softTrigTimer->setInterval(200);
    connect(_softTrigTimer, &QTimer::timeout, this, &GrainBudsController::triggerOnce);

    // Auto test algo timer
    _callAlgoTimer = new QTimer;
    _callAlgoTimer->setInterval(150);
    connect(_callAlgoTimer, &QTimer::timeout, this, &GrainBudsController::handleTestAlgoTimer);

    // Init camera
    initCamera();
}

void GrainBudsController::getAlgoResult(const GrainBudsResult & r_)
{
    _algoAlarm = APP_ALARM_TYPE::NO_ALARM;
    
    ImageInfo img;
    if(SP_GRAINBUDS_SAVE_ALL_PIC)
        img.lineName = "a" + SP_GRAINBUDS_LINE_ID;
    else
        img.lineName = SP_GRAINBUDS_LINE_ID;
    img.chainName = cameraLabel();
    QString picName = QString::number(_totalResultCnt + 1) + "-" + fn_type_map[r_.type] + "-" + r_.time.toString("hh_mm_ss.zzz") + ".tif";
    img.type = r_.type;
    img.time = r_.time;
    img.res = r_.res;
    img.picName = picName;
    //将结果添加到各相机的结果列表中，释放第一个拷贝的的图像地址，计算下一个棒子
    switch (r_.type) {
    case ALGO_TYPE::AM:
        //判断AM光源是否开启
        if(r_.level == -4)
        {
            _algoAlarm = APP_ALARM_TYPE::AM_LIGHT_OFF;
            if(_camAlarm == NO_ALARM)
            {
                QByteArray data;
                data.append(_algoAlarm);
                net_parameter netp(NET_ACTIONS::FRONT_ALARM, CALLER::PROC_CTL);
                netp.setValue(NET_PARAS::ALARM_MSG,data);
                emit executeModbusDate(netp);
            }
        }
        //判断是否有剩料
        if(r_.res.stat & 0x8)
        {
            SP_LOG_INFO("res mate");
            _contResMate++;
            _algoAlarm = APP_ALARM_TYPE::RES_MATE;
            if(_camAlarm == NO_ALARM && _contResMate >= 3)
            {
                QByteArray data;
                data.append(_algoAlarm);
                net_parameter netp(NET_ACTIONS::FRONT_ALARM, CALLER::PROC_CTL);
                netp.setValue(NET_PARAS::ALARM_MSG,data);
                emit executeModbusDate(netp);
                _contResMate = 0;
            }
        }
        else
        {
            if(r_.level != 0)
                _contResMate = 0;
        }
        //等级大于0(识别出完整的棒)时，计算棒子的亮度
        if(r_.level > 0)
        {
            _amBriList.append(r_.res.mark[0]);
            //如果亮度个数大于计算的个数，先将第一个亮度值移除，再添加最新的亮度值，计算平均亮度
            if(_amBriList.count() > SP_GRAINBUDS_BRI_CALC_CNT)
            {
                _amBriList.removeFirst();
                float avgBri = calcAvgBri(ALGO_TYPE::AM);
                //                SP_LOG_INFO("avgBri is:" + QString::number(avgBri));
                if(avgBri > SP_GRAINBUDS_AM_LIGHT_MAX_BRI || avgBri < SP_GRAINBUDS_AM_LIGHT_MIN_BRI)
                {
                    SP_LOG_INFO("alarm avgBri:" + QString::number(avgBri));
                    _algoAlarm = APP_ALARM_TYPE::LIGHT_ERR;
                    if(_camAlarm == NO_ALARM)
                    {
                        QByteArray data;
                        data.append(_algoAlarm);
                        net_parameter netp(NET_ACTIONS::FRONT_ALARM, CALLER::PROC_CTL);
                        netp.setValue(NET_PARAS::ALARM_MSG,data);
                    }
                    _amBriList.clear();
                }
            }
        }

        _amlvlList.append(r_);

        if(SP_GRAINBUDS_SAVE_ALL_PIC || (SP_GRAINBUDS_SAVE_ERR_PIC_BY_TRIG && (r_.level > 0 && r_.level < 5)))
        {
            FRAME_MSG fmp = _amImgList.takeFirst();
            img.width = fmp.nWidth;
            img.height = fmp.nHeight;
            img.imgdata = const_cast<void *>(fmp.pImgBuf);
            img.nPixelFormat = fmp.nPixelFormat;
            img.featNameList = _bldFeatNameList;
            net_parameter netp(NET_ACTIONS::SAVE_IMAGE, CALLER::PROC_CTL);
            netp.setValue(NET_PARAS::IMAGEINFO_DATA, img);
            emit executeFtpUpload(netp);
        }
        else
        {
            FRAME_MSG imgMsg = _amImgList.takeFirst();
            delete imgMsg.pImgBuf;
        }
        //如果图像队列不为空，计算下一帧图像
        if(!_amImgList.isEmpty())
            emit callam(_amImgList.first());
        break;
    case ALGO_TYPE::AC:
        //判断AC光源是否开启
        if(r_.level == -4)
        {
            _algoAlarm = APP_ALARM_TYPE::AC_LIGHT_OFF;
            if(_camAlarm == NO_ALARM)
            {
                QByteArray data;
                data.append(_algoAlarm);
                net_parameter netp(NET_ACTIONS::FRONT_ALARM, CALLER::PROC_CTL);
                netp.setValue(NET_PARAS::ALARM_MSG,data);
                emit executeModbusDate(netp);
            }
        }
        _aclvlList.append(r_);
        if(SP_GRAINBUDS_SAVE_ALL_PIC || (SP_GRAINBUDS_SAVE_ERR_PIC_BY_TRIG && (r_.level > 0 && r_.level < 5)))
        {
            FRAME_MSG fmp = _acImgList.takeFirst();
            img.width = fmp.nWidth;
            img.height = fmp.nHeight;
            img.imgdata = const_cast<void *>(fmp.pImgBuf);
            img.nPixelFormat = fmp.nPixelFormat;
            img.featNameList = _fldFeatNameList;
            net_parameter netp(NET_ACTIONS::SAVE_IMAGE, CALLER::PROC_CTL);
            netp.setValue(NET_PARAS::IMAGEINFO_DATA, img);
            emit executeFtpUpload(netp);
        }
        else
        {
            FRAME_MSG imgMsg = _acImgList.takeFirst();
            delete imgMsg.pImgBuf;
            //            SP_LOG_INFO("new addr is:" + QString::number((unsigned int)imgMsg.pImgBuf,16));
        }
        //如果图像队列不为空，计算下一帧图像
        if(!_acImgList.isEmpty())
            emit callac(_acImgList.first());
        break;
    default:
        break;
    }



    //若初始化未结束
    if(!_resetFinish)
    {
        if(_amImgList.isEmpty() && _acImgList.isEmpty())
        {
            resetQueue();
            _resetFinish = true;
        }
    }
    else
    {
        //如果有两个相机结果都不为空，则将计算最终等级并添加到等级列表
        // Algo result protocol:
        // 6: good, head left    5: good, head right
        // 4: second, head left  3: second, head right
        // 2: bad, head left     1: bad, head right
        // 0: no stick
        while(!_amlvlList.isEmpty() && !_aclvlList.isEmpty())
        {
            GrainBudsResult amRes = _amlvlList.takeFirst();
            GrainBudsResult acRes = _aclvlList.takeFirst();

            int lvl_am = amRes.level;
            int lvl_ac = acRes.level;

            // Handle error conditions (e.g., light off)
            if(lvl_am < 0)
                lvl_am = CAM_ERR_LVL;
            if(lvl_ac < 0 || (lvl_ac > 0 && (acRes.res.stat & 0x8)))
                lvl_ac = CAM_ERR_LVL;

            int lvl;
            if(lvl_am == CAM_ERR_LVL || lvl_ac == CAM_ERR_LVL)
            {
                lvl = SP_GRAINBUDS_DEFAULT_ALGO_LVL;
            }
            else
            {
                // Extract quality rank: 0→0, {1,2}→1(bad), {3,4}→2(second), {5,6}→3(good)
                int q_am = (lvl_am <= 0) ? 0 : (lvl_am - 1) / 2 + 1;
                int q_ac = (lvl_ac <= 0) ? 0 : (lvl_ac - 1) / 2 + 1;

                // Determine stick head direction from a non-zero result
                bool headLeft = true;
                if (lvl_am > 0) headLeft = (lvl_am % 2 == 0);
                else if (lvl_ac > 0) headLeft = (lvl_ac % 2 == 0);

                if(q_am == 0 && q_ac == 0)
                {
                    lvl = 0; // no stick
                }
                else
                {
                    // Take worse quality (lower rank); if one is 0 (no stick), use the other
                    int q;
                    if (q_am == 0) q = q_ac;
                    else if (q_ac == 0) q = q_am;
                    else q = std::min(q_am, q_ac);

                    // Encode back: rank + direction → protocol level
                    lvl = q * 2 - (headLeft ? 0 : 1);
                }
            }

            SP_LOG_INFO("stick lvl is:" + QString::number(lvl) + " from am..ac " + QString::number(lvl_am) + " : " + QString::number(lvl_ac));
            _totalResultCnt++;
            SP_LOG_INFO("stick cnt is:" + QString::number(_totalResultCnt));
            //发送结果SP_LOG_INFO
            net_parameter netp(NET_ACTIONS::FORNT_RESULT, CALLER::PROC_CTL);
            netp.setValue(NET_PARAS::ALGO_RESULT, lvl);
            emit executeModbusDate(netp);
            //将等级添加到算法结果队列
            _algoResList.append(lvl);

            emit stickLevel(lvl);

            if(lvl >= 5) // good stick
            {
                _contDefCnt = 0;
                if(_algoAlarm == QUALITY_UNUSUAL)
                {
                    _algoAlarm = NO_ALARM;
                }
            }
            else if(lvl >= 1 && lvl <= 4) // defective stick (bad or second level)
            {
                _contDefCnt++;
            }
            if(_contDefCnt > SP_GRAINBUDS_CONT_DEF_CNT)
            {
                _algoAlarm = QUALITY_UNUSUAL;
                _contDefCnt = 0;
                if(_camAlarm == NO_ALARM)
                {
                    QByteArray data;
                    data.append(_algoAlarm);
                    net_parameter netp(NET_ACTIONS::FRONT_ALARM, CALLER::PROC_CTL);
                    netp.setValue(NET_PARAS::ALARM_MSG,data);
                    emit executeModbusDate(netp);
                }
            }


        }
    }

    if(_amImgList.isEmpty() && _acImgList.isEmpty())
        _algoBusy = false;
    else
        _algoBusy = true;
}

void GrainBudsController::InitReady(ALGO_TYPE type_,QStringList featList)
{
    switch (type_) {
    case ALGO_TYPE::AM:
        _algoInitStat |= 1;
        _bldFeatNameList = featList;

        break;
    case ALGO_TYPE::AC:
        _algoInitStat |= 1 << 1;
        _fldFeatNameList = featList;
        break;
    default:
        break;
    }
    if(_algoInitStat == 0x03)
    {
        _algoResetFinish = true;
        _algoInitSuccess = true;
        if(SP_VENUS_GRAINBUDS_SETTING_INSTANCE.isAutoTrig())
            _callAlgoTimer->start();
        emit newMessage(GRAINBUDS_MSGCODE::ALGO_INIT_SUCCESS,"success");
    }
}

void GrainBudsController::interruptedHandler()
{
    triggerhandler();
}

void GrainBudsController::triggerhandler()
{

}

void GrainBudsController::initCCD()
{
    SP_LOG_INFO("init camera.");
    //resetQueue();
}


void GrainBudsController::generateStatus()
{
    QString _status = QString("Black:0x%1,Expo:%2,Gain:%3,LevelTran:0x%4").arg(_darkCorner,0, 16 )
            .arg(_expoTime).arg(_gain).arg(_levelTran,0,16);
    emit newMessage(GRAINBUDS_MSGCODE::CCD_CONFIG_VAL, _status);
}

void GrainBudsController::handleSerialportInit(bool isSuccess)
{
    if (isSuccess)
        emit newMessage(GRAINBUDS_MSGCODE::SP_OPEN_SUCCESS, "Open serialport success!");
    else
        emit newMessage(GRAINBUDS_MSGCODE::SP_OPEN_FAILED, "Open serialport failed!");
}


void GrainBudsController::closeImgBuffer(bool open)
{

}

void GrainBudsController::HandleRemoteAction(QJsonObject settings)
{
    if (settings.contains("algobowsetting"))
    {
        QJsonObject algobowsetting = settings["algobowsetting"].toObject();
        bool isTrain = algobowsetting["isTrain"].toBool();
        int trainCnt = algobowsetting["trainCnt"].toInt();
        SP_LOG_INFO("handle algo bow setting: " + QString("isTrain:%1, trainCnt:%2").arg(isTrain).arg(trainCnt));
    }
    emit RemoteAction(settings);
}

void GrainBudsController::staticAddrReady(QList<unsigned int*> l_)
{
    //    _staticAddrList = l_;
}

void GrainBudsController::newConnection()
{
    _isClientConnect = true;

    SP_LOG_INFO("new socket comming...");
}

void GrainBudsController::socketDisconnect()
{
    _isClientConnect = false;
    SP_LOG_INFO("socket closed...");
}

void GrainBudsController::handleNewImage(GX_FRAME_CALLBACK_PARAM& pframe)
{
    if(_setExpMode)
    {
        //设置曝光模式下，处理曝光调整
        cv::Mat tmp(pframe.nHeight, pframe.nWidth, CV_8UC1, (void*)pframe.pImgBuf);
        cv::Mat mat;
        if (pframe.nPixelFormat == GX_PIXEL_FORMAT_BAYER_GB8)
            cv::cvtColor(tmp, mat, cv::COLOR_BayerGB2RGB);
        else if (pframe.nPixelFormat == GX_PIXEL_FORMAT_BAYER_RG8)
            cv::cvtColor(tmp, mat, cv::COLOR_BayerRG2RGB);
        else
            tmp.copyTo(mat);

        if(_adjustType == ALGO_TYPE::AM)
        {
            setExpCamera(AM, mat);
        }
        else
        {
            float bri = calcLightInternal(mat);
            SP_LOG_INFO("adjust ac light is:" + QString::number(bri));
            if(bri < 240)
            {
                handleSetExpFinish(AC, true);
                SP_VENUS_GRAINBUDS_SETTING_INSTANCE.setFrontCoef(SP_GRAINBUDS_STAND_AC_BRI / bri);
            }
            else
            {
                handleSetExpFinish(AC, false);
                SP_VENUS_GRAINBUDS_SETTING_INSTANCE.setBackCoef(SP_GRAINBUDS_BACK_COEF * bri / SP_GRAINBUDS_STAND_AC_BRI);
            }
            setTriggerHW();
            SP_LOG_INFO("曝光设置完成");
        }
        return;
    }
    //copy image
    int picSize = pframe.nWidth * pframe.nHeight;
    void * p = new char[ picSize];
    if(pframe.status == GX_FRAME_STATUS_SUCCESS)
    {
        memcpy(p,pframe.pImgBuf,picSize);
    }
    else
    {
        memset(p,255,picSize);//不是完整的帧，则把此帧填为白图
        //        SP_LOG_INFO("new addr is:" + QString::number((unsigned int)p,16));
        if(pframe.status == GX_FRAME_STATUS_INCOMPLETE)
        {
            _contInpFrameCnt++;
            if(_contInpFrameCnt > MAX_INP_FRAME_CNT)
            {
                _camAlarm = INCOMP_FRAME;
                _contInpFrameCnt = 0;
            }
        }
    }
    pframe.pImgBuf = p;

    FRAME_MSG fm;
    fm.pImgBuf = pframe.pImgBuf;
    fm.nWidth = pframe.nWidth;
    fm.nHeight = pframe.nHeight;
    fm.nPixelFormat = pframe.nPixelFormat;
    fm.time = QDateTime::currentDateTime();;

    //    QDateTime curTime = QDateTime::currentDateTime();
    //    if(!_lastTrigTime.isValid() || (_lastTrigTime.msecsTo(curTime) > MIN_FEEDING_INTVL))//new cycle
    //    {
    //        _aTrigCnt = 0;
    //        _bTrigCnt = 0;
    //        _trigCalcTimer->start();
    //    }
    //    _lastTrigTime = curTime;

    _aTrigCnt++;
    //    if(_aTrigCnt > FRAME_CNT_EVERY_CYCLE)
    //    {
    //        delete pframe.pImgBuf;
    //        return;
    //    }
    if (_isMeetFLD)
    {
        fm.type = ALGO_TYPE::AC;
        _totalAcTrigCnt++;
        if(_acImgList.isEmpty())
            emit callac(fm);
        _acImgList.append(fm);

    }
    else
    {
        fm.type = ALGO_TYPE::AM;
        _totalAmTrigCnt++;
        if(_amImgList.isEmpty())
            emit callam(fm);
        _amImgList.append(fm);
    }
    _isMeetFLD = !_isMeetFLD;
}

void GrainBudsController::getPlcCmd()
{
    writeHeartBeat();
    net_parameter netp(NET_ACTIONS::READ_FRONT_CMD, CALLER::PROC_CTL);
    emit executeModbusDate(netp);
    net_parameter netp1(NET_ACTIONS::READ_BOW_MSG, CALLER::PROC_CTL);
    emit executeModbusDate(netp1);

    QDateTime curTime = QDateTime::currentDateTime();
    qint64 intvTime = _lastModbusResponseTime.secsTo(curTime);
    if(intvTime > 10)
    {
        SP_LOG_WARN("timeout...");
        plcConnectState(false);
    }

}

void GrainBudsController::writeHeartBeat()
{
    QByteArray data;
    //b0:相机使能
    //b1:心跳(上位机写1)
    //b2:上位机离线(plc用)
    //b3:上位机就绪,1:就绪,0:未就绪
    //b15-b8:上位机报警
    data.append(QChar(1));
    data.append(QChar(0));
    if(!_algoBusy && _camInitRes && _algoResetFinish)
        data.append(1);
    else
        data.append(QChar(0));
    net_parameter netp(NET_ACTIONS::FRONT_STATUS, CALLER::PROC_CTL);
    netp.setValue(NET_PARAS::STATUS_MSG,data);
    emit executeModbusDate(netp);
}

void GrainBudsController::findDevs()
{
    net_parameter netp(NET_ACTIONS::RESEARCH_IP, CALLER::PROC_CTL);
    emit executeUdpDate(netp);
}

void GrainBudsController::handleUdp(const net_result & r_)
{
    if(r_.hasContent(NET_RESULTS::NET_RES_DEV_ADDR))
    {
        r_.getValue(NET_RESULTS::NET_RES_DEV_ADDR, _plcAddr);
    }
    else if(r_.hasContent(NET_RESULTS::NET_RES_DEV_IP))
    {
        QMap<PLC_TYPE,QString> ipMap;
        r_.getValue(NET_RESULTS::NET_RES_DEV_IP, ipMap);
        QString plcIp = ipMap.value(ipMap.firstKey());
        //set line name
        QStringList l = plcIp.split(".");
        ipToLineName(l[2]);
        if(ipMap.firstKey() == PLC_TYPE::PACK)
        {
            if(_plcAddr == SP_GRAINBUDS_SLAVE_ADDR && plcIp == SP_GRAINBUDS_PLC_IP)
            {
                SP_LOG_INFO("plc slave_id is: " + QString::number(_plcAddr));
                SP_LOG_INFO("plc ip is:" + plcIp);
                SP_LOG_INFO("plc type is:" + QString::number(ipMap.firstKey()));
                net_parameter netp(NET_ACTIONS::PLC_FINDED, CALLER::PROC_CTL);
                netp.setValue(NET_PARAS::SLAVE_ADDR,_plcAddr);
                emit executeModbusDate(netp);
                _findAllDevTimer->stop();
            }
        }
    }
    else if(r_.hasContent(NET_RESULTS::NET_RES_FIRM_VER))
    {
        QMap<PLC_TYPE,int> vp;
        r_.getValue(NET_RESULTS::NET_RES_FIRM_VER, vp);
        int plcVer = vp.value(vp.firstKey());
        int curVer = _curVerMap["WS01" + _lineName + "-" + dev_name_map[vp.firstKey()]];
        if(curVer != plcVer)
            emit updateCurVerToDB("WS01" + _lineName + "-" + dev_name_map[vp.firstKey()],plcVer);

        int updateVer = _updateVerMap["WS01" + _lineName + "-" + dev_name_map[vp.firstKey()]];
        if(updateVer == plcVer)
            emit needUpdatePlc("WS01" + _lineName + "-" + dev_name_map[vp.firstKey()],0);
        else if(updateVer != 0 && updateVer != plcVer)
            emit needUpdatePlc("WS01" + _lineName + "-" + dev_name_map[vp.firstKey()],1);
    }
}

void GrainBudsController::handleNetwork(const net_result & r_)
{
    _lastModbusResponseTime = QDateTime::currentDateTime();;
    bool startQueryPlcStat = true;
    bool isTimeOut = false;

    if(r_.hasContent(NET_RESULTS::NET_RES_READ_TIMEOUT))
    {
        uint32_t addr;
        r_.getValue(NET_RESULTS::NET_RES_READ_TIMEOUT,addr);
        SP_LOG_INFO("read reg " + QString::number(addr) + " timeout");

        isTimeOut = true;
    }
    else if(r_.hasContent(NET_RESULTS::NET_RES_WRITE_TIMEOUT))
    {
        uint32_t addr;
        r_.getValue(NET_RESULTS::NET_RES_WRITE_TIMEOUT,addr);
        SP_LOG_INFO("write reg " + QString::number(addr) + " timeout");
        isTimeOut = true;
    }
    else if(r_.hasContent(NET_RESULTS::NET_RES_DEV_STATUS))
    {
        PackStatInfo stat;
        r_.getValue(NET_RESULTS::NET_RES_DEV_STATUS, stat);
        if(stat.valid)
        {
            if(stat.packStat == WAIT_CAM_RESET)//等待相机复位
            {
                //                SP_LOG_INFO("等待相机复位");
                //                net_parameter netp(NET_ACTIONS::READ_FRONT_CMD, CALLER::PROC_CTL);//获取前相机ＣＭＤ
                //                emit executeModbusDate(netp);
                //                startQueryPlcStat = false;
            }
            else
            {
                //链条运动状态
                if(stat.frontChainStat == ChainStat::STOP)
                {
                    if(_waitTrigSync)//获取前相机trig计数
                    {
                        _waitTrigSync = false;
                        SP_LOG_INFO("链条静止");
                        net_parameter netp(NET_ACTIONS::FRONT_TRIG, CALLER::PROC_CTL);
                        emit executeModbusDate(netp);
                        startQueryPlcStat = false;
                    }
                }
                else
                {
                    _waitTrigSync = true;
                }
            }
            //            if(startQueryPlcStat)
            //                _readPlcStatTimer->start();
        }
    }
    else if(r_.hasContent(NET_RESULTS::NET_RES_READ_FEED_MSG))
    {
        QByteArray arr;
        int feedCnt,grabCnt,bowCnt,thinCnt;
        r_.getValue(NET_RESULTS::NET_RES_READ_FEED_MSG,arr);
        //上料数＝当前上料数－上次上料数，这次的上料数就是下次的上料数
        int sno = ((static_cast<uchar>(arr[0]) << 24) & 0xff000000) | ((static_cast<uchar>(arr[1]) << 16) & 0xff0000) | ((static_cast<uchar>(arr[2]) << 8) & 0xff00) | static_cast<uchar>(arr[3]);
        feedCnt = sno - _feedCnt;
        _feedCnt = sno;

        //抓取数＝当前抓取数－上次抓取数，这次的抓取数就是下次的抓取数
        uint16_t gCnt = ((static_cast<uchar>(arr[4]) << 8) & 0xff00) | static_cast<uchar>(arr[5]);
        grabCnt = gCnt - _grabCnt;
        _grabCnt = gCnt;

        //弓弯数＝当前弓弯数－上次弓弯数，这次的弓弯数就是下次的弓弯数
        uint16_t bCnt = ((static_cast<uchar>(arr[44]) << 8) & 0xff00) | static_cast<uchar>(arr[45]);
        bowCnt = bCnt - _bowCnt;
        _bowCnt = bCnt;
        //薄料数＝当前薄料数－上次薄料数，这次的薄料数就是下次的薄料数
        uint16_t tCnt = ((static_cast<uchar>(arr[46]) << 8) & 0xff00) | static_cast<uchar>(arr[47]);
        thinCnt = tCnt - _thinCnt;
        _thinCnt = tCnt;


    }
    else if(r_.hasContent(NET_RESULTS::NET_RES_READ_BOW_MSG))
    {
        QByteArray arr;
        r_.getValue(NET_RESULTS::NET_RES_READ_BOW_MSG,arr);
        int bowCnt = 0;
        int lvl = - 5;
        int k = 0;
        if(arr[2] & 0x80)//1:有弓弯
        {
            SP_LOG_INFO(tr("recv bow data: ") + arr.toHex());
            bowCnt = (arr[2] & 0x7f);
            int bowResult = -1;
            SP_LOG_INFO("read bow cnt is:" + QString::number(bowCnt));
            for(int i = 0; i < bowCnt; i++)
            {
                _stickNo++;
                if(i < 8)
                {
                    bowResult = (arr[1] & (1 << i)) >> i;
                    if(bowResult > 0)
                    {
                        SP_LOG_INFO("stick " + QString::number(_stickNo + SP_GRAINBUDS_CAM_OFFSET_CNT + SP_GRAINBUDS_BOW_OFFSET_CNT) + " is bow");
                    }
                    else
                        SP_LOG_INFO("stick " + QString::number(_stickNo + SP_GRAINBUDS_CAM_OFFSET_CNT + SP_GRAINBUDS_BOW_OFFSET_CNT) + " is not bow");
                    _bowResList.append(bowResult * 10);
                }
                else if( i < 16)
                {
                    k = i -8;
                    bowResult = (arr[0] & (1 << k)) >> k;
                    if(bowResult > 0)
                    {
                        SP_LOG_INFO("stick " + QString::number(_stickNo + SP_GRAINBUDS_CAM_OFFSET_CNT + SP_GRAINBUDS_BOW_OFFSET_CNT) + " is bow");
                    }
                    else
                        SP_LOG_INFO("stick " + QString::number(_stickNo + SP_GRAINBUDS_CAM_OFFSET_CNT + SP_GRAINBUDS_BOW_OFFSET_CNT) + " is not bow");
                    _bowResList.append(bowResult * 10);
                }
                else
                {
                    k = i - 16;
                    bowResult = (arr[3] & (1 << k)) >> k;
                    if(bowResult > 0)
                    {
                        SP_LOG_INFO("stick " + QString::number(_stickNo + SP_GRAINBUDS_CAM_OFFSET_CNT + SP_GRAINBUDS_BOW_OFFSET_CNT) + " is bow");
                    }
                    else
                        SP_LOG_INFO("stick " + QString::number(_stickNo + SP_GRAINBUDS_CAM_OFFSET_CNT + SP_GRAINBUDS_BOW_OFFSET_CNT) + " is not bow");
                    _bowResList.append(bowResult * 10);
                }
                if(!_algoResList.isEmpty() && !_bowResList.isEmpty())
                {
                    lvl = _algoResList.takeFirst() + _bowResList.takeFirst();
                    SP_LOG_INFO(QString("upload stickno is:%0,lvl is:%1").arg(_stickNo).arg(QString::number(lvl)));
                }
            }
            //清空弓弯寄存器
            net_parameter netp(NET_ACTIONS::CLEAR_BOW_MSG, CALLER::PROC_CTL);
            emit executeModbusDate(netp);

            _lastReadBowTime = QDateTime::currentDateTime();
        }
    }
    else if(r_.hasContent(NET_RESULTS::NET_RES_CLEAR_BOW_MSG))
    {
        SP_LOG_DEBUG("清除弓弯成功");
    }
    else if(r_.hasContent(NET_RESULTS::NET_RES_FRONT_STATUS))
    {
        SP_LOG_DEBUG("写心跳成功");
    }
    else if(r_.hasContent(NET_RESULTS::NET_RES_FRONT_ALARM))
    {
        SP_LOG_DEBUG("写报警成功");
    }
    else if(r_.hasContent(NET_RESULTS::NET_RES_FORNT_RESULT))
    {
        SP_LOG_DEBUG("写结果成功");
    }
    else if(r_.hasContent(NET_RESULTS::NET_RES_FRONT_CMD))
    {
        uint16_t cmd;
        r_.getValue(NET_RESULTS::NET_RES_FRONT_CMD, cmd);
        SP_LOG_DEBUG("cmd is:0x" + QString::number(cmd,16));
        if(cmd & 0x20)//bit5是设置位
        {
            if(!_setExpMode)
            {
                startAdjustMode();
            }
        }

        if(cmd & 0x10)
        {
            SP_LOG_INFO("复位");
            _algoResetFinish = false;
            emit newMessage(GRAINBUDS_MSGCODE::RESET_SYSTEM, "");
            if(_acImgList.isEmpty() && _amImgList.isEmpty())//没有正在计算中的图片
            {
                resetQueue();
                _resetFinish = true;
            }
            else
            {
                _resetFinish = false;
                SP_LOG_INFO("复位中...");
            }
        }
    }
    else if(r_.hasContent(NET_RESULTS::NET_RES_OPEN_AC_LIGHT))
    {
        _adjustType = ALGO_TYPE::AC;
        singleTrigger();
    }
    else
    {

    }

    if(isTimeOut)
    {
        _isPlcOnline = false;
        _continusQueryStatTimeOut++;
        if(_continusQueryStatTimeOut > _maxTimeOutCnt)
        {
            _continusQueryStatTimeOut = 0;
            _getCmdTimer->stop();
            _findAllDevTimer->start();
        }
    }
    else
    {
        _isPlcOnline = true;
        _continusQueryStatTimeOut = 0;
    }
}

void GrainBudsController::plcConnectState(bool state)
{
    _continusQueryStatTimeOut = 0;
    if(state)
    {
        net_parameter netp(NET_ACTIONS::PLC_CONNECTED, CALLER::PROC_CTL);
        emit executeUdpDate(netp);
        _getCmdTimer->start();
        _continusQueryStatTimeOut = 0;
        _findAllDevTimer->stop();
        _isPlcOnline = true;
        _lastModbusResponseTime = QDateTime::currentDateTime();
    }
    else
    {
        _getCmdTimer->stop();
        _findAllDevTimer->start();
        _plcAddr = -1;
        _isPlcOnline = false;
    }
}

bool GrainBudsController::isIpOnline(QString ip_)
{
    bool onLine = false;
    QProcess *cmd = new QProcess;
#ifdef _LINUX
    QString strArg = "ping -s 1 -c 1 " + ip_;        //linux平台下的格式
#else
    QString strArg = "ping " + ip_ + " -n 1 -w " + QString::number(10) ;  //windows下的格式
#endif
    cmd->start(strArg);
    cmd->waitForReadyRead();
    cmd->waitForFinished();
    QString retStr = cmd->readAll();
    if (retStr.indexOf("TTL",0,Qt::CaseInsensitive) != -1)
    {
        SP_LOG_INFO(ip_ + " is online!");
        onLine = true;
    }
    return onLine;
}

void GrainBudsController::handleSaveImg(const net_result &)
{

}

bool GrainBudsController::ipToLineName(QString ip_)
{
    bool ret = true;
    _lineName.clear();
    int no = ip_.toInt() - 1 -28;
    if(no > 71)
    {
        return false;
    }
    int lno = no / 12;
    switch (lno) {
    case 0:
        _lineName = "A";
        break;
    case 1:
        _lineName = "B";
        break;
    case 2:
        _lineName = "C";
        break;
    case 3:
        _lineName = "D";
        break;
    case 4:
        _lineName = "E";
        break;
    case 5:
        _lineName = "F";
        break;
    default:
        ret = false;
        break;
    }

    int sno = no % 12;
    int lr =  sno / 6;
    if(lr > 0)
        _lineName += "R";
    else
        _lineName += "L";
    sno = sno % 6;
    switch (sno) {
    case 0:
        _lineName += "1";
        break;
    case 1:
        _lineName += "2";
        break;
    case 2:
        _lineName += "3";
        break;
    case 3:
        _lineName += "4";
        break;
    case 4:
        _lineName += "5";
        break;
    case 5:
        _lineName += "6";
        break;
    default:
        ret = false;
        break;
    }
    return ret;
}

void GrainBudsController::devVerReady(QStringList l_)
{
    if(!l_.isEmpty())
    {
        foreach (QString s, l_) {
            QStringList nmList = s.split("|");
            QString dn = nmList[0];
            dn = dn.mid(dn.indexOf('_'));
            int uVer = QString(nmList[1]).toInt();
            int cVer = QString(nmList[2]).toInt();
            _updateVerMap.insert(dn,uVer);
            _curVerMap.insert(dn,cVer);
        }
    }
    int a = 0;
    a++;
}

void GrainBudsController::handleCamInit(bool r_)
{
    _camInitRes = r_;
    if(!_camInitRes)
    {
        _camAlarm = CAM_OFFLINE;
        QByteArray data;
        data.append(CAM_OFFLINE);
        net_parameter netp(NET_ACTIONS::FRONT_ALARM, CALLER::PROC_CTL);
        netp.setValue(NET_PARAS::ALARM_MSG,data);
        emit executeModbusDate(netp);

    }
    else
    {
        _camAlarm = NO_ALARM;
        if(_algoAlarm == NO_ALARM)
        {
            QByteArray data;
            data.append(QChar(0));
            net_parameter netp(NET_ACTIONS::FRONT_ALARM, CALLER::PROC_CTL);
            netp.setValue(NET_PARAS::ALARM_MSG,data);
            emit executeModbusDate(netp);
        }
    }
}

void GrainBudsController::handleTrigCntCalc()
{
    _trigCalcTimer->stop();
    //判断前相机trig是否正常，不正常的做处理
    if(_aTrigCnt < FRAME_CNT_EVERY_CYCLE)
    {
        _contATrigErr++;
        if(_contATrigErr > MAX_CONT_TRIG_ERR_CNT)
        {
            _camAlarm = APP_ALARM_TYPE::TRIG_ERR;
        }

        GX_FRAME_CALLBACK_PARAM pframe;
        pframe.nWidth = 1280;
        pframe.nHeight = 400;
        pframe.status = GX_FRAME_STATUS_INCOMPLETE;
        int lostCnt =  FRAME_CNT_EVERY_CYCLE - _aTrigCnt;
        for(int i = 0; i < lostCnt; i++)
        {
            SP_LOG_INFO("handle  front camer lost");
            emit lostImage(pframe);
        }
    }
    else if(_aTrigCnt > FRAME_CNT_EVERY_CYCLE)
    {
        _contATrigErr++;
        if(_contATrigErr > MAX_CONT_TRIG_ERR_CNT)
        {
            _camAlarm = APP_ALARM_TYPE::TRIG_ERR;
        }
        return;
    }
    else
        _contATrigErr = 0;

    //判断后相机trig是否正常，不正常的做处理
    if(_bTrigCnt < FRAME_CNT_EVERY_CYCLE)
    {
        _contBTrigErr++;
        if(_contBTrigErr > MAX_CONT_TRIG_ERR_CNT)
        {
            _camAlarm = APP_ALARM_TYPE::TRIG_ERR;
        }

        GX_FRAME_CALLBACK_PARAM pframe;
        pframe.nWidth = 1280;
        pframe.nHeight = 400;
        pframe.status = GX_FRAME_STATUS_INCOMPLETE;
        int lostCnt =  FRAME_CNT_EVERY_CYCLE - _bTrigCnt;
        for(int i = 0; i < lostCnt; i++)
        {
            SP_LOG_INFO("handle  back camer lost");
            emit lostImage(pframe);
        }
    }
    else if(_aTrigCnt > FRAME_CNT_EVERY_CYCLE)
    {
        _contATrigErr++;
        if(_contATrigErr > MAX_CONT_TRIG_ERR_CNT)
        {
            _camAlarm = APP_ALARM_TYPE::TRIG_ERR;
        }
        return;
    }
    else
        _contATrigErr = 0;
}

void GrainBudsController::handleSetExpFinish(ALGO_TYPE type_,bool v_)
{
    if(type_ == ALGO_TYPE::AM)
    {
        //关闭背光
        net_parameter netp(NET_ACTIONS::CLOSE_AM_LIGHT, CALLER::PROC_CTL);
        emit executeModbusDate(netp);
        if(v_)
        {
            net_parameter netp(NET_ACTIONS::OPEN_AC_LIGHT, CALLER::PROC_CTL);
            emit executeModbusDate(netp);
            SP_LOG_WARN("set am success");
        }
        else
        {
            //自动曝光设置失败
            QByteArray data;
            data.append(QChar(0));
            data.append(1);
            data.append(1);
            net_parameter netp1(NET_ACTIONS::SET_EXP_MODE_STAT, CALLER::PROC_CTL);
            netp1.setValue(NET_PARAS::EXP_MODE_STAT,data);
            emit executeModbusDate(netp1);
            SP_LOG_INFO("关闭设置模式");
            _setExpMode = false;
            SP_LOG_WARN("set am failed");
        }

    }
    else
    {
        //关闭正光
        net_parameter netp(NET_ACTIONS::CLOSE_AC_LIGHT, CALLER::PROC_CTL);
        emit executeModbusDate(netp);
        //发送校验结果
        QByteArray data;
        data.append(QChar(0));
        if(v_)
        {
            SP_LOG_WARN("set ac success");
            data.append(QChar(0));
            data.append(1);
            net_parameter netp1(NET_ACTIONS::SET_EXP_MODE_STAT, CALLER::PROC_CTL);
            netp1.setValue(NET_PARAS::EXP_MODE_STAT,data);
            emit executeModbusDate(netp1);
            SP_LOG_INFO("关闭设置模式");
            _setExpMode = false;
        }
        else
        {
            //            data.append(1);
            //            data.append(1);
            SP_LOG_WARN("set ac failed");
            startAdjustMode();
        }

    }
}

float GrainBudsController::calcAvgBri(ALGO_TYPE t_)
{
    float totalBri = 0;
    switch (t_) {
    case ALGO_TYPE::AM:
        foreach (float v, _amBriList) {
            totalBri += v;
        }
        break;
    default:
        break;
    }
    return totalBri / _amBriList.count();
}

void GrainBudsController::getElecMeterData()
{
    net_parameter netp(NET_ACTIONS::READ_ELECT_METER, CALLER::PROC_CTL);
    QByteArray data;
    if(_isPlcOnline)
    {
        if(_lastElecIndex == _elecIndex)
        {
            _readAutmElecFailCnt++;
            if(_readAutmElecFailCnt == 5)
            {
                int errNo = 0;
                QString errName;
                switch (_elecIndex) {
                case 0:
                    errNo = 9001;
                    //                    errName = ipc_num_name_map[errNo];
                    break;
                case 1:
                    errNo = 9002;
                    //                    errName = ipc_num_name_map[errNo];
                    break;
                case 2:
                    errNo = 9003;
                    //                    errName = ipc_num_name_map[errNo];
                    break;
                default:
                    break;
                }
                if(errName.isEmpty())
                {
                    errName = "未知错误" + QString::number(errNo);
                }
                else
                    SP_LOG_INFO("发生报警: " + errName);
                _readElecMeterTimer->setInterval(1800000);
            }
        }
        _lastElecIndex = _elecIndex;
    }
    else
    {
        _lastElecIndex = -1;
        _readAutmElecFailCnt = 0;
    }
    switch (_elecIndex) {
    case 0://上料
        data.append(0x01);
        data.append(0x03);
        data.append(QChar(0));
        data.append(QChar(0));
        data.append(QChar(0));
        data.append(0x02);
        data.append(0xC4);
        data.append(0x0B);
        break;
    case 1://设备
        data.append(0x02);
        data.append(0x03);
        data.append(QChar(0));
        data.append(QChar(0));
        data.append(QChar(0));
        data.append(0x02);
        data.append(0xC4);
        data.append(0x38);
        break;
    default:
        break;
    }
    if(!data.isEmpty())
    {
        netp.setValue(NET_PARAS::TCP_DATA,data);
        emit readElec(netp);
    }
}


void GrainBudsController::handleReadElec(const net_result & r_)
{
    bool dataErr = false;;
    QByteArray data;
    if(r_.hasContent(NET_RESULTS::NET_RES_TCP_DATA))
    {
        r_.getValue(NET_RESULTS::NET_RES_TCP_DATA, data);
    }
    if(data.length() == 9)
    {
        uchar * p = (uchar*)data.data();
        ushort crc = mbcrc::calcCRC16(p,7);
        ushort* recvcrc = (ushort*)&p[7];
        if(crc != *recvcrc)
        {
            _readElecMeterTimer->start(300);
            dataErr = true;
        }
    }
    else
    {
        _readElecMeterTimer->start(300);
        dataErr = true;
    }
    if(dataErr)
        return;
    uint32_t value = (static_cast<uint8_t>(data[3]) << 24 * 0xff000000)  | (static_cast<uint8_t>(data[4]) << 16 & 0xff0000) | (static_cast<uint8_t>(data[5]) << 8 & 0xff00) | (static_cast<uint8_t>(data[6]) & 0xff);
    switch (data[0]) {
    case 1:
        if(_lastElecMeter[0] != -1)
        {
            int rval = value - _lastElecMeter[0];
            if(rval > 10000 || rval < 0)
                rval = 0;
            SP_LOG_INFO("upload elec value is:" + QString::number(value) + ",real value is:" + QString::number(rval));
            SP_VENUS_GRAINBUDS_SETTING_INSTANCE.setUploadElec(value);
        }
        _lastElecMeter[0] = value;
        break;
    case 2:
        if(_lastElecMeter[1] != -1)
        {
            int rval = value - _lastElecMeter[1];
            if(rval > 10000 || rval < 0)
                rval = 0;
            SP_LOG_INFO("dev elec value is:" + QString::number(value) + ",real value is:" + QString::number(rval));
            SP_VENUS_GRAINBUDS_SETTING_INSTANCE.setDevElec(value);
        }
        _lastElecMeter[1] = value;
        break;
    default:
        break;
    }

    _elecIndex = data[0] % 2;
    if(_elecIndex == 0)
    {
#ifdef _TEST
        _readElecMeterTimer->setInterval(60000);
#else
        _readElecMeterTimer->setInterval(1800000);
#endif
    }
    else
    {
        _readElecMeterTimer->setInterval(500);
    }
    _readElecMeterTimer->start();
    _readAutmElecFailCnt = 0;
}

void GrainBudsController::elecConnectState(bool state)
{
    if(state)
    {
        _elecIndex = 0;
#ifdef _TEST
        _readElecMeterTimer->setInterval(5000);
#else
        _readElecMeterTimer->setInterval(500);
#endif
        _readElecMeterTimer->start();
    }
    else
    {
        _readElecMeterTimer->stop();
        net_parameter netTcp(NET_ACTIONS::RECONNECT_TCP, CALLER::PROC_CTL);
        emit readElec(netTcp);
    }
}

void GrainBudsController::startAdjustMode()
{
    SP_LOG_INFO("进入设置模式");
    _setExpMode = true;
    //打开背光
    net_parameter netp(NET_ACTIONS::OPEN_AM_LIGHT, CALLER::PROC_CTL);
    emit executeModbusDate(netp);
    //自动曝光状态为：设置中
    QByteArray data;
    data.append(1);
    data.append(QChar(0));
    data.append(1);
    net_parameter netp1(NET_ACTIONS::SET_EXP_MODE_STAT, CALLER::PROC_CTL);
    netp1.setValue(NET_PARAS::EXP_MODE_STAT,data);
    emit executeModbusDate(netp1);
    //调整曝光
    _adjustType = ALGO_TYPE::AM;
    _firstAdjust = true;
    singleTrigger();
}

// --- Camera functions (moved from MainWindow) ---

void GX_STDC GrainBudsController::OnDeviceOfflineCallbackFun(void* pUserParam)
{
    SP_LOG_ERROR("front camera offline");
    GrainBudsController* self = static_cast<GrainBudsController*>(pUserParam);
    if(self)
        emit self->handleCameraOffline(0);
    return;
}

void GX_STDC GrainBudsController::OnFrameCallbackFun(GX_FRAME_CALLBACK_PARAM* pFrame)
{
    _frontTrigCnt++;
    SP_LOG_INFO("trig count is:" + QString::number(_frontTrigCnt));
    GrainBudsController* self = static_cast<GrainBudsController*>(pFrame->pUserParam);
    if(!self)
        return;
    if (pFrame->status == GX_FRAME_STATUS_SUCCESS)
    {
        emit self->newFrame(*pFrame);
    }
    else if (pFrame->status == GX_FRAME_STATUS_INCOMPLETE)
    {
        _faInpFrmCnt++;
        emit self->newFrame(*pFrame);
        SP_LOG_INFO("incomplete frame" + QString::number(_faInpFrmCnt));
    }
    return;
}

float GrainBudsController::calcLightInternal(cv::Mat img)
{
    cv::Rect region_of_interest(SP_GRAINBUDS_BRI_X_POINT, SP_GRAINBUDS_BRI_Y_POINT, 32, 32);
    cv::Mat image = img(region_of_interest);
    cv::Mat imgGray;
    cv::cvtColor(image, imgGray, cv::COLOR_BGR2GRAY);
    cv::Scalar grayScalar = cv::mean(imgGray);
    float imgGrayLight = grayScalar.val[0];
    return imgGrayLight;
}

void GrainBudsController::initCamera()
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

    static bool gxLibInitialized = false;
    if(!gxLibInitialized)
    {
        GX_STATUS status = GXInitLib();
        if (status != GX_STATUS_SUCCESS)
        {
            SP_LOG_ERROR("相机库初始化失败");
            return;
        }
        else
        {
            SP_LOG_INFO("相机库初始化成功");
            gxLibInitialized = true;
        }
    }

    _findCamTimer = new QTimer;
    _findCamTimer->setInterval(1000);
    connect(_findCamTimer, &QTimer::timeout, this, &GrainBudsController::findCamera);
    _findCamTimer->start();
}

GX_STATUS GrainBudsController::openDevice(int no_)
{
    SP_LOG_INFO("open device " + QString::number(no_));
    QString indexStr = QString::number(_cameraSource + 1);
    GX_STATUS stat = GX_STATUS_SUCCESS;
    bool bImplementPacketSize = false;
    _stOpenParam[no_].accessMode = GX_ACCESS_EXCLUSIVE;
    _stOpenParam[no_].openMode = GX_OPEN_INDEX;
    _stOpenParam[no_].pszContent = (char*)indexStr.toStdString().c_str();
    stat = GXOpenDevice(&_stOpenParam[no_], &_hDevice[no_]);
    _camStats[no_] = stat;
    if (stat == GX_STATUS_SUCCESS)
    {
        GX_EVENT_CALLBACK_HANDLE hCB;
        if(no_ == 0)
            GXRegisterDeviceOfflineCallback(_hDevice[no_], this, OnDeviceOfflineCallbackFun, &hCB);

        stat = GXIsImplemented(_hDevice[no_], GX_INT_GEV_PACKETSIZE,&bImplementPacketSize);
        if (bImplementPacketSize)
        {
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
            int64_t nPacketDelay = 40000;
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
        stat = GXSetAcqusitionBufferNumber(_hDevice[no_],20);
        if (stat != GX_STATUS_SUCCESS)
        {
            SP_LOG_ERROR("设置采集buffer失败");
            return stat;
        }

        stat = GXSetEnum(_hDevice[no_], GX_ENUM_TRIGGER_MODE, GX_TRIGGER_MODE_ON);
        if (stat != GX_STATUS_SUCCESS) {
            SP_LOG_ERROR("设置是否触发失败");
            return stat;
        }

        stat = GXSetEnum(_hDevice[no_], GX_ENUM_TRIGGER_SOURCE,GX_TRIGGER_SOURCE_LINE0);
        if (stat != GX_STATUS_SUCCESS) {
            SP_LOG_ERROR("设置硬件触发模式失败");
            return stat;
        }

        int64_t nValue = 0;
        stat = GXGetInt(_hDevice[no_], GX_INT_ESTIMATED_BANDWIDTH, &nValue);
        if(stat == GX_STATUS_SUCCESS)
            SP_LOG_INFO("预估带宽:" + QString::number(nValue));

        stat = GXSetFloat(_hDevice[0], GX_FLOAT_EXPOSURE_TIME,SP_GRAINBUDS_AM_EXP);
        if(stat != GX_STATUS_SUCCESS)
        {
            SP_LOG_WARN("设置曝光失败");
        }

        stat = GXSetFloat(_hDevice[0], GX_FLOAT_GAIN,SP_GRAINBUDS_AM_GAIN);
        if(stat != GX_STATUS_SUCCESS)
        {
            SP_LOG_WARN("设置增益失败");
        }

        if(no_ == 0)
            stat = GXRegisterCaptureCallback(_hDevice[no_], this, OnFrameCallbackFun);

        stat = GXSendCommand(_hDevice[no_], GX_COMMAND_ACQUISITION_START);
        if(stat != GX_STATUS_SUCCESS)
        {
            SP_LOG_INFO("camera " + QString::number(no_) + " 采集失败");
            return stat;
        }
        else
            SP_LOG_INFO("camera " + QString::number(no_) + " 采集成功");

        SP_LOG_INFO("camera " + QString::number(no_) + " open success");
    }
    return stat;
}

GX_STATUS GrainBudsController::CloseDevice(int no_)
{
    SP_LOG_INFO("close device " + QString::number(no_));
    GX_STATUS emStatus = GX_STATUS_SUCCESS;
    if(_hDevice[no_] != nullptr)
    {
        emStatus = GXSendCommand(_hDevice[no_], GX_COMMAND_ACQUISITION_STOP);
        if (emStatus != GX_STATUS_SUCCESS)
        {
            _camStats[no_] = emStatus;
        }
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

GX_STATUS GrainBudsController::setCameraIp()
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
        if(i == _cameraSource)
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

void GrainBudsController::getLocalIp()
{
    QString ip;
    QStringList ipList;
    foreach (QNetworkInterface netInterface, QNetworkInterface::allInterfaces())
    {
        QList<QNetworkAddressEntry> entryList = netInterface.addressEntries();
        foreach(QNetworkAddressEntry entry, entryList)
        {
            ip = entry.ip().toString();
            QStringList l = ip.split(".");
            if(l.length() != 4)
            {
                ip.clear();
                continue;
            }
#ifdef _TEST
            if(l[0] == "192" && l[1] =="168" && QString(l[2]).length() == 2)
#else
            if(QString(l[2]).length() == 3)
#endif
            {
                ipList = l;
                SP_LOG_INFO("controller get local ip is:" + ip);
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

GX_STATUS GrainBudsController::resetCamera()
{
    SP_LOG_INFO("开始复位相机");
    _macArry.clear();
    _macArry<<""<<""<<""<<""<<""<<"";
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
            status = GXGigEResetDevice(_macArry[i].toStdString().c_str(),GX_MANUFACTURER_SPECIFIC_RECONNECT);
            if(status == GX_STATUS_SUCCESS)
            {
                SP_LOG_INFO("reset相机成功");
                status = openDevice(i);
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

void GrainBudsController::findCamera()
{
    SP_LOG_DEBUG("find camera");
    GX_STATUS status = GXUpdateDeviceList(&_nDeviceNum, 1000);
    if ((status != GX_STATUS_SUCCESS)||(_nDeviceNum < _needCamCnt))
    {
        return;
    }
    else
    {
        SP_LOG_INFO("dev count:" + QString::number(_nDeviceNum));
        _findCamTimer->stop();
        if(resetCamera() == GX_STATUS_SUCCESS)
        {
            handleCamInit(true);
            _camReady = true;
        }
        else
            _findCamTimer->start();
    }
}

void GrainBudsController::handleCameraOffline(int)
{
    _camReady = false;
    handleCamInit(false);
    _findCamTimer->start();
}

void GrainBudsController::triggerOnce()
{
    GX_STATUS emStatus = GXSendCommand(_hDevice[0], GX_COMMAND_TRIGGER_SOFTWARE);
    if(emStatus != GX_STATUS_SUCCESS)
        SP_LOG_WARN("软触发失败!");
    else
        SP_LOG_INFO("软触发成功!");
}

void GrainBudsController::setTriggerHW()
{
    _softTrigTimer->stop();
    GX_STATUS emStatus = GX_STATUS_SUCCESS;
    for(int i = 0; i < _usedCamCnt; i++)
    {
        if(!_hDevice[i])
            continue;
        emStatus = GXSetEnum(_hDevice[i], GX_ENUM_TRIGGER_SOURCE, GX_TRIGGER_SOURCE_LINE0);
        if (emStatus != GX_STATUS_SUCCESS)
        {
            SP_LOG_WARN("设置硬件触发失败");
        }
    }
}

void GrainBudsController::setTriggerSW()
{
    GX_STATUS emStatus = GX_STATUS_SUCCESS;
    for(int i = 0; i < _usedCamCnt; i++)
    {
        emStatus = GXSetEnum(_hDevice[i], GX_ENUM_TRIGGER_SOURCE, GX_TRIGGER_SOURCE_SOFTWARE);
        if (emStatus != GX_STATUS_SUCCESS)
        {
            SP_LOG_WARN("设置软触发失败!");
            continue;
        }
    }
    _softTrigTimer->start();
}

void GrainBudsController::singleTrigger()
{
    GX_STATUS emStatus = GX_STATUS_SUCCESS;
    for(int i = 0; i < _usedCamCnt; i++)
    {
        if(_camReady)
        {
            emStatus = GXSetEnum(_hDevice[i], GX_ENUM_TRIGGER_SOURCE, GX_TRIGGER_SOURCE_SOFTWARE);
            if (emStatus != GX_STATUS_SUCCESS)
            {
                SP_LOG_WARN("设置软触发失败!");
                continue;
            }
            emStatus = GXSendCommand(_hDevice[i], GX_COMMAND_TRIGGER_SOFTWARE);
        }
        else
        {
            SP_LOG_WARN("camera not ready");
        }
    }
}

void GrainBudsController::handleTestAlgoTimer()
{
    GX_FRAME_CALLBACK_PARAM pfram = {};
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
        _sendTrigCnt++;
        SP_LOG_INFO("trig begin" + QString::number(_sendTrigCnt));
        emit newFrame(pfram);
        emit newFrame(pfram);
        usleep(60000);
        emit newFrame(pfram);
    }
}

bool GrainBudsController::setExpCamera(ALGO_TYPE t_, cv::Mat& mat)
{
    bool finish = false;
    GX_STATUS status = GX_STATUS_ERROR;
    double exp = -1, gain = -1;
    double _curExp = -1, _curGain = -1;

    // Read current exposure/gain from settings as starting point
    // (these are tracked locally during adjustment)
    static double s_curExp = -1;
    static double s_curGain = -1;
    static bool s_firstAdjust = true;

    if(_firstAdjust)
    {
        s_firstAdjust = true;
        _firstAdjust = false;
    }

    if(s_firstAdjust)
    {
        status = GXGetFloat(_hDevice[0], GX_FLOAT_GAIN, &gain);
        if(status != GX_STATUS_SUCCESS)
        {
            SP_LOG_WARN("获取增益失败");
            singleTrigger();
            return false;
        }
        else
        {
            if(gain > SP_GRAINBUDS_AM_MAX_GAIN)
            {
                gain = SP_GRAINBUDS_AM_MAX_GAIN;
                status = GXSetFloat(_hDevice[0], GX_FLOAT_GAIN, gain);
                if(status != GX_STATUS_SUCCESS)
                    SP_LOG_WARN("设置增益失败");
                else
                    s_curGain = gain;
                singleTrigger();
                return false;
            }
            else if(gain < SP_GRAINBUDS_AM_MIN_GAIN)
            {
                gain = SP_GRAINBUDS_AM_MIN_GAIN;
                status = GXSetFloat(_hDevice[0], GX_FLOAT_GAIN, gain);
                if(status != GX_STATUS_SUCCESS)
                    SP_LOG_WARN("设置增益失败");
                else
                    s_curGain = gain;
                singleTrigger();
                return false;
            }
            else
            {
                s_curGain = gain;
            }
        }
        status = GXGetFloat(_hDevice[0], GX_FLOAT_EXPOSURE_TIME, &exp);
        if(status != GX_STATUS_SUCCESS)
        {
            SP_LOG_WARN("获取曝光失败");
            singleTrigger();
            return false;
        }
        else
        {
            if(exp > SP_GRAINBUDS_AM_MAX_EXP)
            {
                exp = SP_GRAINBUDS_AM_MAX_EXP;
                status = GXSetFloat(_hDevice[0], GX_FLOAT_EXPOSURE_TIME, exp);
                if(status != GX_STATUS_SUCCESS)
                    SP_LOG_WARN("设置曝光失败");
                else
                    s_curExp = exp;
                singleTrigger();
                return false;
            }
            else if(exp < SP_GRAINBUDS_AM_MIN_EXP)
            {
                exp = SP_GRAINBUDS_AM_MIN_EXP;
                status = GXSetFloat(_hDevice[0], GX_FLOAT_EXPOSURE_TIME, exp);
                if(status != GX_STATUS_SUCCESS)
                    SP_LOG_WARN("设置曝光失败");
                else
                    s_curExp = exp;
                singleTrigger();
                return false;
            }
            else
            {
                s_curExp = exp;
            }
        }
        s_firstAdjust = false;
    }

    cv::Mat result;
    mat.convertTo(result, -1, SP_GRAINBUDS_BACK_COEF);
    float bri = calcLightInternal(result);
    SP_LOG_INFO(QString("cur gain is:%0, expose is:%1,brightness is:%2").arg(QString::number(s_curGain)).arg(QString::number(s_curExp)).arg(QString::number(bri)));
    if(bri < SP_GRAINBUDS_AM_MIN_BRI)
    {
        if(abs(SP_GRAINBUDS_AM_MAX_EXP - s_curExp) < 5)
        {
            gain = s_curGain + 1;
            if(gain > SP_GRAINBUDS_AM_MAX_GAIN)
            {
                SP_LOG_WARN("没有找到合适的曝光和增益组合，亮度偏小，请调整光圈");
                _setExpMode = false;
                handleSetExpFinish(AM, false);
            }
            else
            {
                status = GXSetFloat(_hDevice[0], GX_FLOAT_GAIN, gain);
                if(status != GX_STATUS_SUCCESS)
                    SP_LOG_WARN("设置增益失败");
                else
                    s_curGain = gain;
            }
        }
        else
        {
            exp = s_curExp + 5;
            status = GXSetFloat(_hDevice[0], GX_FLOAT_EXPOSURE_TIME, exp);
            if(status != GX_STATUS_SUCCESS)
                SP_LOG_WARN("设置曝光失败");
            else
                s_curExp = exp;
        }
    }
    else if(bri > SP_GRAINBUDS_AM_MAX_BRI)
    {
        if(abs(s_curExp - SP_GRAINBUDS_AM_MIN_EXP) < 5)
        {
            gain = s_curGain - 1;
            if(gain < SP_GRAINBUDS_AM_MIN_GAIN)
            {
                SP_LOG_WARN("没有找到合适的曝光和增益组合，亮度偏大，请调整光圈");
                _setExpMode = false;
                handleSetExpFinish(AM, false);
            }
            else
            {
                status = GXSetFloat(_hDevice[0], GX_FLOAT_GAIN, gain);
                if(status != GX_STATUS_SUCCESS)
                    SP_LOG_WARN("设置增益失败");
                else
                    s_curGain = gain;
            }
        }
        else
        {
            exp = s_curExp - 5;
            status = GXSetFloat(_hDevice[0], GX_FLOAT_EXPOSURE_TIME, exp);
            if(status != GX_STATUS_SUCCESS)
                SP_LOG_WARN("设置曝光失败");
            else
                s_curExp = exp;
        }
    }
    else
    {
        SP_LOG_INFO(QString("cur ex is:%0,gain is:%1").arg(QString::number(s_curExp)).arg(QString::number(s_curGain)));
        SP_VENUS_GRAINBUDS_SETTING_INSTANCE.setAmExp(s_curExp);
        SP_VENUS_GRAINBUDS_SETTING_INSTANCE.setAmGain(s_curGain);
        handleSetExpFinish(AM, true);
        finish = true;
    }
    if(_setExpMode && !finish)
        singleTrigger();

    return finish;
}
