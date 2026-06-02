/**************************************************************************
**
** Copyright (C) 2018 Wuxi Speedpro Ltd.
** Contact: http://www.speedpro.cn/
**
** This file (chaincontroller.cpp) is part of the Speedpro Venus project.
**
**************************************************************************/
#include "chaincontroller.h"
#include "Common.h"
#include <QMutex>
#include <math.h>
#include <opencv2/opencv.hpp>
#include <opencv2/imgproc/imgproc.hpp>
#include <unistd.h>
using namespace Speedpro::Venus::GrainBuds;



#ifdef _TEST
#define STARTIP 83
#else
#define STARTIP 50
#endif

#define FRAME_CNT_EVERY_CYCLE 2
#define MAX_INP_FRAME_CNT 2
#define MAX_CONT_TRIG_ERR_CNT 2
#define MIN_FEEDING_INTVL 100
#define CAM_ERR_LVL (-99)
#define ALGO_PAT_DIR(cname) QString("/mnt/pat_dir/grainbuds/%0/%1/").arg(SP_GRAINBUDS_LINE_ID).arg(cname)
//int ZWCnt = 0;

namespace {

QString alarmName(APP_ALARM_TYPE alarm)
{
    switch (alarm) {
    case NO_ALARM:
        return QStringLiteral("NO_ALARM");
    case CAM_OFFLINE:
        return QStringLiteral("CAM_OFFLINE");
    case AC_LIGHT_OFF:
        return QStringLiteral("AC_LIGHT_OFF");
    case AM_LIGHT_OFF:
        return QStringLiteral("AM_LIGHT_OFF");
    case RES_MATE:
        return QStringLiteral("RES_MATE");
    case QUALITY_UNUSUAL:
        return QStringLiteral("QUALITY_UNUSUAL");
    case INCOMP_FRAME:
        return QStringLiteral("INCOMP_FRAME");
    case TRIG_ERR:
        return QStringLiteral("TRIG_ERR");
    case LIGHT_ERR:
        return QStringLiteral("LIGHT_ERR");
    default:
        return QStringLiteral("UNKNOWN_ALARM");
    }
}

QString alarmDescription(APP_ALARM_TYPE alarm)
{
    switch (alarm) {
    case NO_ALARM:
        return QStringLiteral("清除报警");
    case CAM_OFFLINE:
        return QStringLiteral("相机离线");
    case AC_LIGHT_OFF:
        return QStringLiteral("正光未开启");
    case AM_LIGHT_OFF:
        return QStringLiteral("背光未开启");
    case RES_MATE:
        return QStringLiteral("剩料报警");
    case QUALITY_UNUSUAL:
        return QStringLiteral("连续不良过多");
    case INCOMP_FRAME:
        return QStringLiteral("不完整帧过多");
    case TRIG_ERR:
        return QStringLiteral("触发同步异常");
    case LIGHT_ERR:
        return QStringLiteral("亮度异常");
    default:
        return QStringLiteral("未知报警");
    }
}

QString formatAlarmLog(APP_ALARM_TYPE alarm)
{
    return QStringLiteral("%1(%2, %3)")
        .arg(static_cast<int>(alarm))
        .arg(alarmName(alarm))
        .arg(alarmDescription(alarm));
}

}

ChainController::ChainController(CameraSource camSource, QObject *parent) : QObject(parent), _cameraSource(camSource)
{
    qRegisterMetaType<GRAINBUDS_MSGCODE>("GRAINBUDS_MSGCODE");
    qRegisterMetaType<GRAINBUDS_ERRTYPE>("GRAINBUDS_ERRTYPE");
    qRegisterMetaType<ALGO_TYPE>("ALGO_TYPE");
    qRegisterMetaType<CameraSource>("CameraSource");
    qRegisterMetaType<QList<unsigned int*>>("QList<unsigned int*>");
    qRegisterMetaType<GX_FRAME_CALLBACK_PARAM>("GX_FRAME_CALLBACK_PARAM &");
    qRegisterMetaType<net_parameter>("net_parameter");
    qRegisterMetaType<net_result>("net_result ");
    qRegisterMetaType<ImageInfo>("ImageInfo &");
    qRegisterMetaType<SaveImgResult>("SaveImgResult &");
    qRegisterMetaType<GX_FRAME_CALLBACK_PARAM>("FRAME_MSG &");
}

ChainController::~ChainController()
{

}

void ChainController::writeAlarm(APP_ALARM_TYPE alarm)
{
    QByteArray data;
    data.append(static_cast<char>(alarm));
    net_parameter netp(NET_ACTIONS::WRITE_ALARM, CALLER::PROC_CTL);
    netp.setValue(NET_PARAS::ALARM_MSG, data);
    _pendingAlarmWrites.append(alarm);
    SP_LOG_INFO(cameraLabel() + " 写报警: " + formatAlarmLog(alarm));
    emit executeModbusDate(netp);
}

void ChainController::initSystem(QJsonObject json)
{
}

void ChainController::reset()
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
        _algoInitStat = 0;
        emit algoInit();
    }


    resetStatus();

    //发送复位完成信号
    net_parameter netp(NET_ACTIONS::RESET_FINISH, CALLER::PROC_CTL);
    emit executeModbusDate(netp);
}

void ChainController::resetStatus()
{
    _waitTrigSync = true;
    _stickNo = 0;
    _isLastResult = false;
    _lastResult = 0;
    _lasQueryTrigCnt = -1;
    _curIndex = 0;
    //clear all result
    _amlvlList.clear();
    _aclvlList.clear();

    //clear copyed image data and list
    clearFrameQueues();

    _totalAcTrigCnt = 0;
    _totalAmTrigCnt = 0;
    _isMeetFLD = false;

    //重置设备id,sn和型号
    _lineId = SP_GRAINBUDS_LINE_ID;

    _contDefCnt = 0;
    //复位棒子个数，清空算法队列
    _totalResultCnt = SP_GRAINBUDS_CAM_OFFSET_CNT;
    _algoResList.clear();
    for(int i = 0; i < SP_GRAINBUDS_CAM_OFFSET_CNT; i ++)
    {
        _algoResList.append(0);
    }
    _contResMate = 0;

    //清除之前保存的亮度
    _amBriList.clear();
}

bool ChainController::hasPendingAlgoWork() const
{
    return !_amImgList.isEmpty() || !_acImgList.isEmpty()
        || !_amlvlList.isEmpty() || !_aclvlList.isEmpty();
}

void ChainController::releaseFrameBuffer(const FRAME_MSG &frame)
{
    delete[] static_cast<const char*>(frame.pImgBuf);
}

void ChainController::clearFrameQueues()
{
    foreach (FRAME_MSG p, _amImgList) {
        releaseFrameBuffer(p);
    }

    foreach (FRAME_MSG p, _acImgList) {
        releaseFrameBuffer(p);
    }

    _amImgList.clear();
    _acImgList.clear();
}

void ChainController::resetQueue()
{
    reset();
}

void ChainController::init()
{
    _isLastResult = false;
    _lastResult = 0;
    _lasQueryTrigCnt = -1;
    _curIndex = 0;
    _redunCntBC = 0;
    //clear all result
    _amlvlList.clear();
    _aclvlList.clear();

    resetQueue();

    talgo_ac = new QThread();
    algo_ac = new algoAdapter(ALGO_TYPE::AC, _cameraSource);
    connect(talgo_ac, &QThread::started, algo_ac, &algoAdapter::init);
    connect(this, &ChainController::callac, algo_ac, &algoAdapter::callAlgo);
    connect(algo_ac, &algoAdapter::resultReady, this, &ChainController::getAlgoResult);
    connect(algo_ac, &algoAdapter::InitReady, this, &ChainController::InitReady);
    connect(this, &ChainController::algoInit, algo_ac, &algoAdapter::algoInit);
    algo_ac->moveToThread(talgo_ac);
    talgo_ac->start(QThread::NormalPriority);

    talgo_am = new QThread();
    algo_am = new algoAdapter(ALGO_TYPE::AM, _cameraSource);
    connect(talgo_am, &QThread::started, algo_am, &algoAdapter::init);
    connect(this, &ChainController::callam, algo_am, &algoAdapter::callAlgo);
    connect(algo_am, &algoAdapter::resultReady, this, &ChainController::getAlgoResult);
    connect(algo_am, &algoAdapter::InitReady, this, &ChainController::InitReady);
    connect(this, &ChainController::algoInit, algo_am, &algoAdapter::algoInit);
    algo_am->moveToThread(talgo_am);
    talgo_am->start(QThread::NormalPriority);
    emit algoInit();

    // Select PLC IP/port based on which chain this controller manages
    QString plcIp = (_cameraSource == CAM_LEFT) ? SP_GRAINBUDS_CHAINLEFT_PLC_IP : SP_GRAINBUDS_CHAINRIGHT_PLC_IP;
    int plcPort = (_cameraSource == CAM_LEFT) ? SP_GRAINBUDS_CHAINLEFT_PLC_PORT : SP_GRAINBUDS_CHAINRIGHT_PLC_PORT;
    _netModbus = new net_module(NET_ADAPTER_TYPE::MODBUS, plcIp, plcPort, QThread::Priority::TimeCriticalPriority);
    _netModbus->setSlaveAddress(_cameraSource == CAM_LEFT ? SP_GRAINBUDS_CHAINLEFT_SLAVE_ADDR : SP_GRAINBUDS_CHAINRIGHT_SLAVE_ADDR);
    _netModbus->setLabel(cameraLabel());
    connect(_netModbus, &net_module::result, this, &ChainController::handleNetwork);
    connect(this,&ChainController::executeModbusDate,_netModbus,&net_module::execute);
    connect(_netModbus,&net_module::connectState,this,&ChainController::plcConnectState);

    //read plc status
    _getCmdTimer = new QTimer;
    _getCmdTimer->setInterval(150);
    connect(_getCmdTimer,&QTimer::timeout,this,&ChainController::getPlcCmd);

    // initObject() already creates the QModbusTcpClient and starts connecting

    _trigCalcTimer = new QTimer;
    _trigCalcTimer->setInterval(50);
    connect(_trigCalcTimer,&QTimer::timeout,this,&ChainController::handleTrigCntCalc);
    connect(this,&ChainController::lostImage,this,&ChainController::handleNewImage);

    // Connect camera frame signal to image handler
    connect(this, &ChainController::newFrame, this, &ChainController::handleNewImage);

    // Soft trigger timer
    _softTrigTimer = new QTimer;
    _softTrigTimer->setInterval(200);
    connect(_softTrigTimer, &QTimer::timeout, this, &ChainController::triggerOnce);

    // Auto test algo timer
    _callAlgoTimer = new QTimer;
    _callAlgoTimer->setInterval(150);
    connect(_callAlgoTimer, &QTimer::timeout, this, &ChainController::handleTestAlgoTimer);

    // Init camera
    initCamera();
}

void ChainController::getAlgoResult(const GrainBudsResult & r_)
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
                writeAlarm(_algoAlarm);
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
                writeAlarm(_algoAlarm);
                _contResMate = 0;
            }
        }
        else
        {
            if(r_.level != -1)
                _contResMate = 0;
        }
        //等级大于等于0(识别出完整的棒)时，计算棒子的亮度
        if(r_.level >= 0)
        {
            _amBriList.append(r_.res.mark[0]);
            //如果亮度个数大于计算的个数，先将第一个亮度值移除，再添加最新的亮度值，计算平均亮度
            if(_amBriList.count() > SP_GRAINBUDS_BRI_CALC_CNT)
            {
                _amBriList.removeFirst();
                float avgBri = calcAvgBri(ALGO_TYPE::AM);
                if(avgBri > SP_GRAINBUDS_AM_LIGHT_MAX_BRI || avgBri < SP_GRAINBUDS_AM_LIGHT_MIN_BRI)
                {
                    SP_LOG_INFO("alarm avgBri:" + QString::number(avgBri));
                    _algoAlarm = APP_ALARM_TYPE::LIGHT_ERR;
                    if(_camAlarm == NO_ALARM)
                    {
                        writeAlarm(_algoAlarm);
                    }
                    _amBriList.clear();
                }
            }
        }

        if(_amImgList.isEmpty())
        {
            SP_LOG_WARN(cameraLabel() + " AM result without pending image; drop result");
            break;
        }
        _amlvlList.append(r_);

        {
            FRAME_MSG imgMsg = _amImgList.takeFirst();
            // Always emit defect save; ImageHandler checks the level mask
            {
                SaveImageRequest req;
                req.imageData = imgMsg.rgbImageData;
                req.nWidth = imgMsg.nWidth;
                req.nHeight = imgMsg.nHeight;
                req.type = r_.type;
                req.cameraSource = _cameraSource;
                req.chainName = cameraLabel();
                req.isDefectSave = true;
                req.algoLevel = r_.level;
                emit newImage(req);
            }
            releaseFrameBuffer(imgMsg);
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
                writeAlarm(_algoAlarm);
            }
        }
        if(_acImgList.isEmpty())
        {
            SP_LOG_WARN(cameraLabel() + " AC result without pending image; drop result");
            break;
        }
        _aclvlList.append(r_);
        {
            FRAME_MSG imgMsg = _acImgList.takeFirst();
            // Always emit defect save; ImageHandler checks the level mask
            {
                SaveImageRequest req;
                req.imageData = imgMsg.rgbImageData;
                req.nWidth = imgMsg.nWidth;
                req.nHeight = imgMsg.nHeight;
                req.type = r_.type;
                req.cameraSource = _cameraSource;
                req.chainName = cameraLabel();
                req.isDefectSave = true;
                req.algoLevel = r_.level;
                emit newImage(req);
            }
            releaseFrameBuffer(imgMsg);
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
        // Algo output levels: -2=no stick, -1=abnormal, 0=最优, 1/2=中档, 3=差档
        // Head direction: res.stat bit 5 (0x20): clear=right, set=left
        // PLC protocol (lower value = better product quality):
        // 2: 最优, head left    1: 最优, head right
        // 4: 中档, head left    3: 中档, head right
        // 6: 差档, head left    5: 差档, head right
        // 0: no stick
        while(!_amlvlList.isEmpty() && !_aclvlList.isEmpty())
        {
            GrainBudsResult amRes = _amlvlList.takeFirst();
            GrainBudsResult acRes = _aclvlList.takeFirst();

            int lvl_am = amRes.level;
            int lvl_ac = acRes.level;
            // // TEST: force algo level to 0 (top grade) to debug PLC quality abnormal alarm
            // if (lvl_am >= 0) lvl_am = 0;
            // if (lvl_ac >= 0) lvl_ac = 0;
            const int raw_lvl_am = lvl_am;
            const int raw_lvl_ac = lvl_ac;

            bool headLeft = false;
            if(raw_lvl_am != -2)
                headLeft = (amRes.res.stat & 0x20);
            else if(raw_lvl_ac != -2)
                headLeft = (acRes.res.stat & 0x20);

            int lvl;
            if(raw_lvl_ac == -2 && raw_lvl_am == -1)
            {
                lvl = 0;
            }
            else if(raw_lvl_am == -1 || raw_lvl_ac == -1)
            {
                lvl = headLeft ? 6 : 5;
            }
            else
            {
                // Handle error conditions: -3=residual, -4=light off → error; -2=no stick → valid
                if(lvl_am < 0 && lvl_am != -2)
                    lvl_am = CAM_ERR_LVL;
                if(lvl_ac < 0 && lvl_ac != -2)
                    lvl_ac = CAM_ERR_LVL;
                if(lvl_ac >= 0 && (acRes.res.stat & 0x8))
                    lvl_ac = CAM_ERR_LVL;

                if(lvl_am == CAM_ERR_LVL || lvl_ac == CAM_ERR_LVL)
                {
                    lvl = SP_GRAINBUDS_DEFAULT_ALGO_LVL;
                }
                else
                {
                // Map algo level to PLC quality rank:
                // -2 (no stick)→0, 0→1 (最优), {1,2}→2 (中档), 3→3 (差档)
                auto qualityRank = [](int algoLvl) -> int {
                    if(algoLvl == -2) return 0;  // no stick (empty)
                    if(algoLvl == 0)  return 1;  // top grade (PLC)
                    if(algoLvl <= 2)  return 2;  // mid grade (PLC)
                    return 3;                    // bad grade (PLC)
                };
                int q_am = qualityRank(lvl_am);
                int q_ac = qualityRank(lvl_ac);

                    // Determine stick head direction from stat field bit 5 (0x20)
                    // 0x20 set = wrong direction (head left), clear = head right
                    headLeft = false;
                    if(q_am > 0) headLeft = (amRes.res.stat & 0x20);
                    else if(q_ac > 0) headLeft = (acRes.res.stat & 0x20);

                    if(q_am == 0 && q_ac == 0)
                    {
                        lvl = 0; // no stick
                    }
                    else
                    {
                        // Take worse quality (higher rank); if one is 0 (no stick), use the other
                        int q;
                        if (q_am == 0) q = q_ac;
                        else if (q_ac == 0) q = q_am;
                        else q = std::max(q_am, q_ac);

                        // Encode back: rank + direction → PLC protocol level
                        // 2/1: 最优 L/R, 4/3: 中档 L/R, 6/5: 差档 L/R, 0: no stick
                        lvl = q * 2 - (headLeft ? 0 : 1);
                    }
                }
            }

            SP_LOG_INFO(QString("综合结果=%1, 正光算法结果=%2, 背光算法结果=%3")
                .arg(lvl)
                .arg(raw_lvl_ac)
                .arg(raw_lvl_am));
            _totalResultCnt++;
            SP_LOG_INFO("stick cnt is:" + QString::number(_totalResultCnt));
            //发送结果SP_LOG_INFO
            net_parameter netp(NET_ACTIONS::WRITE_RESULT, CALLER::PROC_CTL);
            netp.setValue(NET_PARAS::ALGO_RESULT, lvl);
            emit executeModbusDate(netp);
            //将等级添加到算法结果队列
            _algoResList.append(lvl);

            emit stickLevel(lvl, raw_lvl_ac, raw_lvl_am);

            // QUALITY_UNUSUAL counts consecutive PLC 中档/差档 results and resets on 最优.
            if(lvl >= 1 && lvl <= 2) // top grade product (PLC 1/2)
            {
                _contDefCnt = 0;
                if(_algoAlarm == QUALITY_UNUSUAL)
                {
                    _algoAlarm = NO_ALARM;
                }
            }
            else if(lvl >= 3 && lvl <= 6) // mid or bad grade product (PLC 3/4 or 5/6)
            {
                _contDefCnt++;
            }
            if(_contDefCnt > SP_GRAINBUDS_CONT_DEF_CNT)
            {
                _algoAlarm = QUALITY_UNUSUAL;
                _contDefCnt = 0;
                if(_camAlarm == NO_ALARM)
                {
                    writeAlarm(_algoAlarm);
                }
            }


        }
        if(_amImgList.isEmpty() && _acImgList.isEmpty()
                && _amlvlList.isEmpty() && _aclvlList.isEmpty())
        {
            _curIndex = 0;
        }
    }

    if(_amImgList.isEmpty() && _acImgList.isEmpty())
        _algoBusy = false;
    else
        _algoBusy = true;
}

void ChainController::InitReady(ALGO_TYPE type_,QStringList featList)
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
        emit newMessage(GRAINBUDS_MSGCODE::ALGO_INIT_SUCCESS, "algo init success");
    }
}




void ChainController::generateStatus()
{
    QString _status = QString("Black:0x%1,Expo:%2,Gain:%3,LevelTran:0x%4").arg(_darkCorner,0, 16 )
            .arg(_expoTime).arg(_gain).arg(_levelTran,0,16);
    emit newMessage(GRAINBUDS_MSGCODE::CCD_CONFIG_VAL, _status);
}

void ChainController::handleSerialportInit(bool isSuccess)
{
    if (isSuccess)
        emit newMessage(GRAINBUDS_MSGCODE::SP_OPEN_SUCCESS, "Open serialport success!");
    else
        emit newMessage(GRAINBUDS_MSGCODE::SP_OPEN_FAILED, "Open serialport failed!");
}




void ChainController::HandleRemoteAction(QJsonObject settings)
{
    emit RemoteAction(settings);
}



void ChainController::newConnection()
{
    _isClientConnect = true;

    SP_LOG_INFO("new socket comming...");
}

void ChainController::socketDisconnect()
{
    _isClientConnect = false;
    SP_LOG_INFO("socket closed...");
}

void ChainController::handleNewImage(GX_FRAME_CALLBACK_PARAM& pframe)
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

        setExpCamera(AM, mat);
        return;
    }
    //copy image
    int rawSize = pframe.nWidth * pframe.nHeight;
    void * pRaw = new char[rawSize];
    if(pframe.status == GX_FRAME_STATUS_SUCCESS)
    {
        memcpy(pRaw, pframe.pImgBuf, rawSize);
    }
    else
    {
        memset(pRaw, 255, rawSize);//不是完整的帧，则把此帧填为白图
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

    // Convert Bayer to RGB once; all downstream consumers get the converted image
    cv::Mat tmp(pframe.nHeight, pframe.nWidth, CV_8UC1, pRaw);
    cv::Mat mat;
    if (pframe.nPixelFormat == GX_PIXEL_FORMAT_BAYER_GB8)
        cv::cvtColor(tmp, mat, cv::COLOR_BayerGB2RGB);
    else if (pframe.nPixelFormat == GX_PIXEL_FORMAT_BAYER_RG8)
        cv::cvtColor(tmp, mat, cv::COLOR_BayerRG2RGB);
    else
        tmp.copyTo(mat);
    delete[] static_cast<char*>(pRaw);

    // Apply the same software gain the algo grades on, so every downstream
    // consumer — algo, saved image, and main-window display — sees an
    // identical buffer. (_isMeetFLD still holds this frame's value here;
    // it is toggled at the end of this function.)
    double softGain = _isMeetFLD ? SP_GRAINBUDS_FRONT_COEF(_cameraSource)
                                 : SP_GRAINBUDS_BACK_COEF(_cameraSource);
    if (softGain != 1.0)
        mat.convertTo(mat, -1, softGain);

    int picSize = mat.total() * mat.elemSize();
    void * p = new char[picSize];
    memcpy(p, mat.data, picSize);
    pframe.pImgBuf = p;
    pframe.nPixelFormat = 0; // mark as already converted RGB

    ALGO_TYPE frameType = _isMeetFLD ? ALGO_TYPE::AC : ALGO_TYPE::AM;

    FRAME_MSG fm;
    fm.pImgBuf = pframe.pImgBuf;
    fm.nWidth = pframe.nWidth;
    fm.nHeight = pframe.nHeight;
    fm.nPixelFormat = pframe.nPixelFormat;
    fm.time = QDateTime::currentDateTime();;
    fm.rgbImageData = QByteArray(static_cast<const char*>(p), picSize);
    // Keep the ramdisk filename index tied to capture order; algo results arrive asynchronously.
    fm.groupId = _curIndex;
    fm.slotId = _isMeetFLD ? 1 : 0;

    _aTrigCnt++;
    
    if (_isMeetFLD)
    {
        fm.type = ALGO_TYPE::AC;
        _totalAcTrigCnt++;
        {
            SaveImageRequest req;
            req.imageData = QByteArray(static_cast<const char*>(fm.pImgBuf), fm.nWidth * fm.nHeight * 3);
            req.nWidth = fm.nWidth;
            req.nHeight = fm.nHeight;
            req.type = ALGO_TYPE::AC;
            req.cameraSource = _cameraSource;
            req.chainName = cameraLabel();
            req.savePath = SP_GRAINBUDS_RAMDISK_PATH;
            req.runtimeIndex = fm.groupId;
            emit newImage(req);
        }
        if(_acImgList.isEmpty())
            emit callac(fm);
        _acImgList.append(fm);
        _curIndex++;

    }
    else
    {
        fm.type = ALGO_TYPE::AM;
        _totalAmTrigCnt++;
        {
            SaveImageRequest req;
            req.imageData = QByteArray(static_cast<const char*>(fm.pImgBuf), fm.nWidth * fm.nHeight * 3);
            req.nWidth = fm.nWidth;
            req.nHeight = fm.nHeight;
            req.type = ALGO_TYPE::AM;
            req.cameraSource = _cameraSource;
            req.chainName = cameraLabel();
            req.savePath = SP_GRAINBUDS_RAMDISK_PATH;
            req.runtimeIndex = fm.groupId;
            emit newImage(req);
        }
        if(_amImgList.isEmpty())
            emit callam(fm);
        _amImgList.append(fm);
    }
    _isMeetFLD = !_isMeetFLD;
}

void ChainController::getPlcCmd()
{
    writeHeartBeat();
    net_parameter netp(NET_ACTIONS::READ_CMD, CALLER::PROC_CTL);
    emit executeModbusDate(netp);

    QDateTime curTime = QDateTime::currentDateTime();
    qint64 intvTime = _lastModbusResponseTime.secsTo(curTime);
    if(intvTime > 10)
    {
        SP_LOG_WARN("timeout...");
        plcConnectState(false);
        // Force-disconnect the stale socket; net_Modbus::_connectedTimer will auto-retry
        net_parameter reconnect(NET_ACTIONS::RECONNECT, CALLER::PROC_CTL);
        emit executeModbusDate(reconnect);
    }

}

void ChainController::writeHeartBeat()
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
    net_parameter netp(NET_ACTIONS::WRITE_HEARTBEAT, CALLER::PROC_CTL);
    netp.setValue(NET_PARAS::STATUS_MSG,data);
    emit executeModbusDate(netp);
}

void ChainController::handleNetwork(const net_result & r_)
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
                        net_parameter netp(NET_ACTIONS::READ_TRIG, CALLER::PROC_CTL);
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
        int feedCnt,grabCnt;
        r_.getValue(NET_RESULTS::NET_RES_READ_FEED_MSG,arr);
        //上料数＝当前上料数－上次上料数，这次的上料数就是下次的上料数
        int sno = ((static_cast<uchar>(arr[0]) << 24) & 0xff000000) | ((static_cast<uchar>(arr[1]) << 16) & 0xff0000) | ((static_cast<uchar>(arr[2]) << 8) & 0xff00) | static_cast<uchar>(arr[3]);
        feedCnt = sno - _feedCnt;
        _feedCnt = sno;

        //抓取数＝当前抓取数－上次抓取数，这次的抓取数就是下次的抓取数
        uint16_t gCnt = ((static_cast<uchar>(arr[4]) << 8) & 0xff00) | static_cast<uchar>(arr[5]);
        grabCnt = gCnt - _grabCnt;
        _grabCnt = gCnt;


    }
    else if(r_.hasContent(NET_RESULTS::NET_RES_HEARTBEAT))
    {
    }
    else if(r_.hasContent(NET_RESULTS::NET_RES_ALARM))
    {
        APP_ALARM_TYPE alarm = NO_ALARM;
        if(!_pendingAlarmWrites.isEmpty())
            alarm = _pendingAlarmWrites.takeFirst();
        else if(_camAlarm != NO_ALARM)
            alarm = _camAlarm;
        else
            alarm = _algoAlarm;
        SP_LOG_DEBUG(cameraLabel() + " 写报警成功: " + formatAlarmLog(alarm));
    }
    else if(r_.hasContent(NET_RESULTS::NET_RES_RESULT))
    {
        SP_LOG_DEBUG(cameraLabel() + " 写结果成功");
    }
    else if(r_.hasContent(NET_RESULTS::NET_RES_CMD))
    {
        uint16_t cmd;
        r_.getValue(NET_RESULTS::NET_RES_CMD, cmd);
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
        if(_setExpMode)
            singleTrigger();
    }
    else if(r_.hasContent(NET_RESULTS::NET_RES_OPEN_AM_LIGHT))
    {
        if(_setExpMode)
            singleTrigger();
    }
    else
    {

    }

    if(isTimeOut)
    {
        _continusQueryStatTimeOut++;
        if(_continusQueryStatTimeOut > _maxTimeOutCnt)
        {
            _continusQueryStatTimeOut = 0;
            _getCmdTimer->stop();
            setPlcOnline(false);
            // Force-disconnect the stale socket; net_Modbus::_connectedTimer will auto-retry
            net_parameter netp(NET_ACTIONS::RECONNECT, CALLER::PROC_CTL);
            emit executeModbusDate(netp);
        }
    }
    else
    {
        setPlcOnline(true);
        _continusQueryStatTimeOut = 0;
    }
}

void ChainController::plcConnectState(bool state)
{
    _continusQueryStatTimeOut = 0;
    if(state)
    {
        _getCmdTimer->start();
        setPlcOnline(true);
        _lastModbusResponseTime = QDateTime::currentDateTime();
        if(hasPendingAlgoWork())
        {
            _resetFinish = false;
            SP_LOG_WARN(cameraLabel() + " PLC reconnected while algo work is pending; defer reset");
        }
        else
        {
            reset();
            _resetFinish = true;
        }
    }
    else
    {
        _getCmdTimer->stop();
        setPlcOnline(false);
    }
}





void ChainController::devVerReady(QStringList l_)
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
}

void ChainController::handleCamInit(bool r_)
{
    _camInitRes = r_;
    emit cameraOnlineChanged(r_);
    if(!_camInitRes)
    {
        _camAlarm = CAM_OFFLINE;
        writeAlarm(CAM_OFFLINE);

    }
    else
    {
        _camAlarm = NO_ALARM;
        if(_algoAlarm == NO_ALARM)
        {
            writeAlarm(NO_ALARM);
        }
    }
}

void ChainController::handleTrigCntCalc()
{
    _trigCalcTimer->stop();
    //判断A相机trig是否正常，不正常的做处理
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
            SP_LOG_INFO("handle " + cameraLabel() + " camera A lost");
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

    //判断B相机trig是否正常，不正常的做处理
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
            SP_LOG_INFO("handle " + cameraLabel() + " camera B lost");
            emit lostImage(pframe);
        }
    }
    else if(_bTrigCnt > FRAME_CNT_EVERY_CYCLE)
    {
        _contBTrigErr++;
        if(_contBTrigErr > MAX_CONT_TRIG_ERR_CNT)
        {
            _camAlarm = APP_ALARM_TYPE::TRIG_ERR;
        }
        return;
    }
    else
        _contBTrigErr = 0;
}

void ChainController::handleSetExpFinish(ALGO_TYPE type_,bool v_)
{
    // This is now only used for legacy compatibility.
    // The new auto-exposure state machine handles its own transitions.
    if(!v_)
    {
        QByteArray data;
        data.append(QChar(0));
        data.append(1);
        data.append(1);
        net_parameter netp1(NET_ACTIONS::SET_EXP_MODE_STAT, CALLER::PROC_CTL);
        netp1.setValue(NET_PARAS::EXP_MODE_STAT,data);
        emit executeModbusDate(netp1);
        SP_LOG_INFO("关闭设置模式");
        _setExpMode = false;
        _aeState.reset();
    }
}

float ChainController::calcAvgBri(ALGO_TYPE t_)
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

void ChainController::startAdjustMode()
{
    SP_LOG_INFO("进入设置模式");
    _setExpMode = true;
    _aeState.reset();
    //自动曝光状态为：设置中
    QByteArray data;
    data.append(1);
    data.append(QChar(0));
    data.append(1);
    net_parameter netp1(NET_ACTIONS::SET_EXP_MODE_STAT, CALLER::PROC_CTL);
    netp1.setValue(NET_PARAS::EXP_MODE_STAT,data);
    emit executeModbusDate(netp1);
    //① 开始粗搜索正光
    switchToPhase(AE_COARSE_FRONT);
}

// --- Camera functions (moved from MainWindow) ---

void GX_STDC ChainController::OnDeviceOfflineCallbackFun(void* pUserParam)
{
    ChainController* self = static_cast<ChainController*>(pUserParam);
    SP_LOG_ERROR((self ? self->cameraLabel() : QStringLiteral("Unknown")) + " camera offline");
    if(!self)
        return;

    // The SDK invokes this callback from its own thread, so queue camera
    // recovery back to the ChainController thread before touching Qt timers.
    QMetaObject::invokeMethod(
        self,
        "handleCameraOffline",
        Qt::QueuedConnection,
        Q_ARG(int, 0));
    return;
}

void GX_STDC ChainController::OnFrameCallbackFun(GX_FRAME_CALLBACK_PARAM* pFrame)
{
    ChainController* self = static_cast<ChainController*>(pFrame->pUserParam);
    if(!self)
        return;
    self->_frontTrigCnt++;
    SP_LOG_INFO("trig count is:" + QString::number(self->_frontTrigCnt));
    if (pFrame->status == GX_FRAME_STATUS_SUCCESS)
    {
        emit self->newFrame(*pFrame);
    }
    else if (pFrame->status == GX_FRAME_STATUS_INCOMPLETE)
    {
        self->_faInpFrmCnt++;
        emit self->newFrame(*pFrame);
        SP_LOG_INFO("incomplete frame" + QString::number(self->_faInpFrmCnt));
    }
    return;
}

float ChainController::calcLightInternal(cv::Mat img)
{
    cv::Rect region_of_interest(SP_GRAINBUDS_BRI_X_POINT, SP_GRAINBUDS_BRI_Y_POINT, 32, 32);
    cv::Mat image = img(region_of_interest);
    cv::Mat imgGray;
    cv::cvtColor(image, imgGray, cv::COLOR_BGR2GRAY);
    cv::Scalar grayScalar = cv::mean(imgGray);
    float imgGrayLight = grayScalar.val[0];
    return imgGrayLight;
}

void ChainController::initCamera()
{
#ifdef _TEST
    _usedCamCnt = 1;
#endif
    SP_LOG_INFO("init camera");
    if(SP_VENUS_GRAINBUDS_SETTING_INSTANCE.isAutoTrig())
    {
        return;
    }
    for(int i = 0; i < _needCamCnt; i++)
    {
        _camStats[i] = -1;
        _hDevice[i] = nullptr;
    }

    static QMutex gxInitMutex;
    static bool gxLibInitialized = false;
    {
        QMutexLocker locker(&gxInitMutex);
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
    }

    _findCamTimer = new QTimer;
    _findCamTimer->setInterval(1000);
    connect(_findCamTimer, &QTimer::timeout, this, &ChainController::findCamera);
    _findCamTimer->start();
}

GX_STATUS ChainController::openDevice(int no_)
{
    SP_LOG_INFO("open device " + QString::number(no_));
    QString indexStr = QString::number(_matchedDeviceIndex);
    std::string indexStdStr = indexStr.toStdString();
    GX_STATUS stat = GX_STATUS_SUCCESS;
    bool bImplementPacketSize = false;
    _stOpenParam[no_].accessMode = GX_ACCESS_EXCLUSIVE;
    _stOpenParam[no_].openMode = GX_OPEN_INDEX;
    _stOpenParam[no_].pszContent = (char*)indexStdStr.c_str();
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

        stat = GXSetFloat(_hDevice[0], GX_FLOAT_EXPOSURE_TIME,SP_GRAINBUDS_AM_EXP(_cameraSource));
        if(stat != GX_STATUS_SUCCESS)
        {
            SP_LOG_WARN("设置曝光失败");
        }

        stat = GXSetFloat(_hDevice[0], GX_FLOAT_GAIN,SP_GRAINBUDS_AM_GAIN(_cameraSource));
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

GX_STATUS ChainController::CloseDevice(int no_)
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

GX_STATUS ChainController::matchCamera()
{
    SP_LOG_INFO("match camera by UserID");
    GX_STATUS status;
    _usedCamCnt = 0;

    GX_DEVICE_BASE_INFO *pBaseinfo = new GX_DEVICE_BASE_INFO[_nDeviceNum];
    GX_DEVICE_BASE_INFO *ptr = pBaseinfo;
    size_t nSize = _nDeviceNum * sizeof(GX_DEVICE_BASE_INFO);
    status = GXGetAllDeviceBaseInfo(pBaseinfo, &nSize);
    SP_LOG_INFO("get all dev info");
    if(status != GX_STATUS_SUCCESS)
    {
        delete []ptr;
        return status;
    }
    QString targetUserID = (_cameraSource == CAM_LEFT) ? "L" : "R";
    _matchedDeviceIndex = -1;
    _matchedAccessStatus = GX_ACCESS_STATUS_UNKNOWN;
    for(int i = 0; i < _nDeviceNum; i++)
    {
        QString userID = QString(pBaseinfo->szUserID).trimmed();
        if(userID == targetUserID)
        {
            _matchedDeviceIndex = i + 1; // 1-based index for GXOpenDevice
            _matchedAccessStatus = pBaseinfo->accessStatus;
            _usedCamCnt++;
            QString macField = QString(pBaseinfo->szDeviceID);
            int startIndex = macField.indexOf("(", 0);
            int endIndex = macField.indexOf(")", startIndex);
            _macArry[0] = macField.mid(startIndex + 1, endIndex - startIndex - 1);
            SP_LOG_DEBUG("matched camera userID:" + userID + ", MAC:" + _macArry[0] + ", accessStatus:" + QString::number(_matchedAccessStatus));
            break;
        }
        pBaseinfo++;
    }
    delete []ptr;
    if(_matchedDeviceIndex < 0)
    {
        SP_LOG_ERROR("未找到UserID为" + targetUserID + "的相机");
        return GX_STATUS_ERROR;
    }
    SP_LOG_INFO("match camera success");
    return GX_STATUS_SUCCESS;
}

GX_STATUS ChainController::resetCamera()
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
        status = matchCamera();
        if(status != GX_STATUS_SUCCESS)
        {
            SP_LOG_ERROR("相机匹配失败");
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

        // Check access status first; only reset if the camera is not accessible
        if(_matchedAccessStatus != GX_ACCESS_STATUS_READWRITE)
        {
            SP_LOG_INFO("camera " + QString::number(i) + " access status: " + QString::number(_matchedAccessStatus) + ", resetting");
            status = GXGigEResetDevice(_macArry[i].toStdString().c_str(), GX_MANUFACTURER_SPECIFIC_RECONNECT);
            if(status != GX_STATUS_SUCCESS)
            {
                SP_LOG_INFO("camera " + QString::number(i) + " 复位失败");
                return status;
            }
            SP_LOG_INFO("reset相机成功");
            // Re-enumerate and re-match after reset
            status = GXUpdateDeviceList(&_nDeviceNum, 1000);
            if(status != GX_STATUS_SUCCESS || _nDeviceNum < _needCamCnt)
            {
                SP_LOG_ERROR("相机离线");
                return GX_STATUS_ERROR;
            }
            status = matchCamera();
            if(status != GX_STATUS_SUCCESS)
            {
                SP_LOG_ERROR("相机匹配失败");
                return status;
            }
        }

        status = openDevice(i);
        if(status != GX_STATUS_SUCCESS)
        {
            SP_LOG_INFO("camera " + QString::number(i) + " 打开失败");
            return status;
        }
    }
    SP_LOG_INFO("相机复位成功");
    return status;
}

static QMutex gxSdkMutex;

void ChainController::findCamera()
{
    QMutexLocker sdkLocker(&gxSdkMutex);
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

void ChainController::handleCameraOffline(int)
{
    _camReady = false;
    handleCamInit(false);
    if(_findCamTimer && !_findCamTimer->isActive())
        _findCamTimer->start();
}

void ChainController::triggerOnce()
{
    GX_STATUS emStatus = GXSendCommand(_hDevice[0], GX_COMMAND_TRIGGER_SOFTWARE);
    if(emStatus != GX_STATUS_SUCCESS)
        SP_LOG_WARN("软触发失败!");
    else
        SP_LOG_INFO("软触发成功!");
}

void ChainController::setTriggerHW()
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

void ChainController::setTriggerSW()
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

void ChainController::singleTrigger()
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

void ChainController::handleTestAlgoTimer()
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

void ChainController::autoExpFail(const QString& reason)
{
    SP_LOG_WARN("自动曝光失败: " + reason);
    _aeState.reset();
    _setExpMode = false;
    // Report failure status to PLC
    QByteArray data;
    data.append(QChar(0));
    data.append(1);
    data.append(1);
    net_parameter netp(NET_ACTIONS::SET_EXP_MODE_STAT, CALLER::PROC_CTL);
    netp.setValue(NET_PARAS::EXP_MODE_STAT, data);
    emit executeModbusDate(netp);
}

void ChainController::switchToPhase(AutoExpPhase nextPhase)
{
    _aeState.phase = nextPhase;
    const double initialGain = qMax(SP_GRAINBUDS_DEFAULT_GAIN, SP_GRAINBUDS_AM_MIN_GAIN);
    switch(nextPhase)
    {
    case AE_COARSE_FRONT:
    {
        SP_LOG_INFO("自动曝光: 开始粗搜索正光");
        _aeState.searchExp = SP_GRAINBUDS_AM_MIN_EXP;
        _aeState.searchGain = initialGain;
        _aeState.searchCount = 0;
        _aeState.needSetCamera = true;
        // Open front (AC) light, close back (AM) light
        net_parameter netp_close(NET_ACTIONS::CLOSE_AM_LIGHT, CALLER::PROC_CTL);
        emit executeModbusDate(netp_close);
        net_parameter netp_open(NET_ACTIONS::OPEN_AC_LIGHT, CALLER::PROC_CTL);
        emit executeModbusDate(netp_open);
        // Trigger will come from OPEN_AC_LIGHT response
        break;
    }
    case AE_COARSE_BACK:
    {
        SP_LOG_INFO("自动曝光: 开始粗搜索背光");
        _aeState.searchExp = SP_GRAINBUDS_AM_MIN_EXP;
        _aeState.searchGain = initialGain;
        _aeState.searchCount = 0;
        _aeState.needSetCamera = true;
        // Open back (AM) light, close front (AC) light
        net_parameter netp_close(NET_ACTIONS::CLOSE_AC_LIGHT, CALLER::PROC_CTL);
        emit executeModbusDate(netp_close);
        net_parameter netp_open(NET_ACTIONS::OPEN_AM_LIGHT, CALLER::PROC_CTL);
        emit executeModbusDate(netp_open);
        // Trigger will come from OPEN_AM_LIGHT response
        break;
    }
    case AE_FINE_TUNE:
    {
        // Determine standard side and set up fine-tune
        bool frontLower = false;
        if(_aeState.frontGain < _aeState.backGain)
            frontLower = true;
        else if(_aeState.frontGain == _aeState.backGain)
            frontLower = (_aeState.frontExp <= _aeState.backExp);

        _aeState.standardIsFront = frontLower;
        if(frontLower)
        {
            _aeState.fineTuneExp = _aeState.frontExp;
            _aeState.fineTuneGain = _aeState.frontGain;
            _aeState.fineTuneTarget = SP_GRAINBUDS_FRONT_TARGET_LIGHT;
            SP_LOG_INFO("自动曝光: 标准侧=正光, 开始精调");
        }
        else
        {
            _aeState.fineTuneExp = _aeState.backExp;
            _aeState.fineTuneGain = _aeState.backGain;
            _aeState.fineTuneTarget = SP_GRAINBUDS_BACK_TARGET_LIGHT;
            SP_LOG_INFO("自动曝光: 标准侧=背光, 开始精调");
        }
        _aeState.fineTuneIter = 0;
        _aeState.needSetCamera = true;

        // Ensure standard side light is on
        if(frontLower)
        {
            net_parameter netp_close(NET_ACTIONS::CLOSE_AM_LIGHT, CALLER::PROC_CTL);
            emit executeModbusDate(netp_close);
            net_parameter netp_open(NET_ACTIONS::OPEN_AC_LIGHT, CALLER::PROC_CTL);
            emit executeModbusDate(netp_open);
        }
        else
        {
            net_parameter netp_close(NET_ACTIONS::CLOSE_AC_LIGHT, CALLER::PROC_CTL);
            emit executeModbusDate(netp_close);
            net_parameter netp_open(NET_ACTIONS::OPEN_AM_LIGHT, CALLER::PROC_CTL);
            emit executeModbusDate(netp_open);
        }
        break;
    }
    case AE_MEASURE_FRONT:
    {
        SP_LOG_INFO("自动曝光: 测量正光亮度");
        _aeState.needSetCamera = true;
        net_parameter netp_close(NET_ACTIONS::CLOSE_AM_LIGHT, CALLER::PROC_CTL);
        emit executeModbusDate(netp_close);
        net_parameter netp_open(NET_ACTIONS::OPEN_AC_LIGHT, CALLER::PROC_CTL);
        emit executeModbusDate(netp_open);
        break;
    }
    case AE_MEASURE_BACK:
    {
        SP_LOG_INFO("自动曝光: 测量背光亮度");
        _aeState.needSetCamera = true;
        net_parameter netp_close(NET_ACTIONS::CLOSE_AC_LIGHT, CALLER::PROC_CTL);
        emit executeModbusDate(netp_close);
        net_parameter netp_open(NET_ACTIONS::OPEN_AM_LIGHT, CALLER::PROC_CTL);
        emit executeModbusDate(netp_open);
        break;
    }
    default:
        break;
    }
}

bool ChainController::isCoarseSearchMatched(double brightness, double targetLight) const
{
    return fabs(brightness - targetLight) <= SP_GRAINBUDS_LIGHT_TOLERANCE || brightness >= targetLight;
}

bool ChainController::handleCoarseSearch(cv::Mat& mat, double targetLight)
{
    GX_STATUS status;

    // On first call or after advancing, set camera params before measuring
    if(_aeState.needSetCamera)
    {
        status = GXSetFloat(_hDevice[0], GX_FLOAT_EXPOSURE_TIME, _aeState.searchExp);
        if(status != GX_STATUS_SUCCESS)
        {
            autoExpFail("设置曝光失败");
            return true;
        }
        status = GXSetFloat(_hDevice[0], GX_FLOAT_GAIN, _aeState.searchGain);
        if(status != GX_STATUS_SUCCESS)
        {
            autoExpFail("设置增益失败");
            return true;
        }
        _aeState.needSetCamera = false;
        singleTrigger();
        return false;
    }

    // Measure brightness from current frame
    float bri = calcLightInternal(mat);
    SP_LOG_INFO(QString("粗搜索: gain=%0, exp=%1, bri=%2, target=%3")
        .arg(_aeState.searchGain).arg(_aeState.searchExp).arg(bri).arg(targetLight));

    if(bri <= 0)
    {
        autoExpFail("亮度获取异常(<=0)");
        return true;
    }

    if(isCoarseSearchMatched(bri, targetLight))
    {
        return true; // Caller handles recording the result
    }

    // Advance to next (exposure, gain) combination
    _aeState.searchExp += SP_GRAINBUDS_EXP_STEP;
    _aeState.searchCount++;

    if(_aeState.searchExp > SP_GRAINBUDS_AM_MAX_EXP)
    {
        _aeState.searchExp = SP_GRAINBUDS_AM_MIN_EXP;
        _aeState.searchGain += SP_GRAINBUDS_GAIN_STEP;
    }

    if(_aeState.searchCount >= SP_GRAINBUDS_MAX_SEARCH_COUNT)
    {
        autoExpFail("粗搜索超过最大搜索次数");
        return true;
    }

    // Set camera for next trial and trigger
    status = GXSetFloat(_hDevice[0], GX_FLOAT_EXPOSURE_TIME, _aeState.searchExp);
    if(status != GX_STATUS_SUCCESS)
    {
        autoExpFail("设置曝光失败");
        return true;
    }
    status = GXSetFloat(_hDevice[0], GX_FLOAT_GAIN, _aeState.searchGain);
    if(status != GX_STATUS_SUCCESS)
    {
        autoExpFail("设置增益失败");
        return true;
    }
    singleTrigger();
    return false;
}

void ChainController::handleFineTune(cv::Mat& mat)
{
    GX_STATUS status;

    if(_aeState.needSetCamera)
    {
        status = GXSetFloat(_hDevice[0], GX_FLOAT_EXPOSURE_TIME, _aeState.fineTuneExp);
        if(status != GX_STATUS_SUCCESS)
        {
            autoExpFail("精调设置曝光失败");
            return;
        }
        status = GXSetFloat(_hDevice[0], GX_FLOAT_GAIN, _aeState.fineTuneGain);
        if(status != GX_STATUS_SUCCESS)
        {
            autoExpFail("精调设置增益失败");
            return;
        }
        _aeState.needSetCamera = false;
        singleTrigger();
        return;
    }

    float bri = calcLightInternal(mat);
    SP_LOG_INFO(QString("精调: iter=%0, exp=%1, gain=%2, bri=%3, target=%4")
        .arg(_aeState.fineTuneIter).arg(_aeState.fineTuneExp)
        .arg(_aeState.fineTuneGain).arg(bri).arg(_aeState.fineTuneTarget));

    if(bri <= 0)
    {
        autoExpFail("精调亮度获取异常(<=0)");
        return;
    }

    if(fabs(bri - _aeState.fineTuneTarget) <= SP_GRAINBUDS_LIGHT_TUNE_TOLERANCE)
    {
        // Converged - save final results
        _aeState.resultExp = _aeState.fineTuneExp;
        _aeState.resultGain = _aeState.fineTuneGain;
        SP_LOG_INFO(QString("精调收敛: exp=%0, gain=%1")
            .arg(_aeState.resultExp).arg(_aeState.resultGain));
        // Move to measurement phase
        switchToPhase(AE_MEASURE_FRONT);
        return;
    }

    _aeState.fineTuneIter++;
    if(_aeState.fineTuneIter >= 20)
    {
        autoExpFail("曝光精调未收敛(超过20次迭代)");
        return;
    }

    // Adjust: exposure = exposure * (target / actual)
    _aeState.fineTuneExp = _aeState.fineTuneExp * (_aeState.fineTuneTarget / bri);

    // Set camera with new exposure and trigger
    GX_STATUS st = GXSetFloat(_hDevice[0], GX_FLOAT_EXPOSURE_TIME, _aeState.fineTuneExp);
    if(st != GX_STATUS_SUCCESS)
    {
        autoExpFail("精调设置曝光失败");
        return;
    }
    singleTrigger();
}

void ChainController::handleMeasure(cv::Mat& mat)
{
    GX_STATUS status;

    if(_aeState.needSetCamera)
    {
        status = GXSetFloat(_hDevice[0], GX_FLOAT_EXPOSURE_TIME, _aeState.resultExp);
        if(status != GX_STATUS_SUCCESS)
        {
            autoExpFail("测量阶段设置曝光失败");
            return;
        }
        status = GXSetFloat(_hDevice[0], GX_FLOAT_GAIN, _aeState.resultGain);
        if(status != GX_STATUS_SUCCESS)
        {
            autoExpFail("测量阶段设置增益失败");
            return;
        }
        _aeState.needSetCamera = false;
        singleTrigger();
        return;
    }

    float bri = calcLightInternal(mat);

    if(_aeState.phase == AE_MEASURE_FRONT)
    {
        SP_LOG_INFO(QString("测量正光亮度: %0").arg(bri));
        if(bri <= 0)
        {
            autoExpFail("正光亮度获取异常");
            return;
        }
        _aeState.frontActualLight = bri;
        switchToPhase(AE_MEASURE_BACK);
    }
    else // AE_MEASURE_BACK
    {
        SP_LOG_INFO(QString("测量背光亮度: %0").arg(bri));
        if(bri <= 0)
        {
            autoExpFail("背光亮度获取异常");
            return;
        }
        _aeState.backActualLight = bri;

        // ⑥ Calculate brightness compensation coefficients
        if(_aeState.standardIsFront)
        {
            _aeState.frontCoef = 1.0;
            _aeState.backCoef = SP_GRAINBUDS_BACK_TARGET_LIGHT / _aeState.backActualLight;
        }
        else
        {
            _aeState.backCoef = 1.0;
            _aeState.frontCoef = SP_GRAINBUDS_FRONT_TARGET_LIGHT / _aeState.frontActualLight;
        }

        // Validate final exposure range
        double minAllowed = SP_GRAINBUDS_AM_MIN_EXP - 20;
        double maxAllowed = SP_GRAINBUDS_AM_MAX_EXP + 20;
        if(_aeState.resultExp < minAllowed || _aeState.resultExp > maxAllowed)
        {
            autoExpFail(QString("最终曝光(%0)超出允许范围[%1, %2]")
                .arg(_aeState.resultExp).arg(minAllowed).arg(maxAllowed));
            return;
        }

        // Validate brightness compensation coefficients
        if(_aeState.frontCoef > SP_GRAINBUDS_MAX_SOFT_GAIN)
        {
            autoExpFail(QString("正光补偿系数(%0)超出最大值(%1)")
                .arg(_aeState.frontCoef).arg(SP_GRAINBUDS_MAX_SOFT_GAIN));
            return;
        }
        if(_aeState.backCoef > SP_GRAINBUDS_MAX_SOFT_GAIN)
        {
            autoExpFail(QString("背光补偿系数(%0)超出最大值(%1)")
                .arg(_aeState.backCoef).arg(SP_GRAINBUDS_MAX_SOFT_GAIN));
            return;
        }

        // Success - save results
        SP_LOG_INFO(QString("自动曝光完成: exp=%0, gain=%1, frontCoef=%2, backCoef=%3")
            .arg(_aeState.resultExp).arg(_aeState.resultGain)
            .arg(_aeState.frontCoef).arg(_aeState.backCoef));

        SP_VENUS_GRAINBUDS_SETTING_INSTANCE.setAmExp(_cameraSource, _aeState.resultExp);
        SP_VENUS_GRAINBUDS_SETTING_INSTANCE.setAmGain(_cameraSource, _aeState.resultGain);
        SP_VENUS_GRAINBUDS_SETTING_INSTANCE.setFrontCoef(_cameraSource, _aeState.frontCoef);
        SP_VENUS_GRAINBUDS_SETTING_INSTANCE.setBackCoef(_cameraSource, _aeState.backCoef);

        // Close back light
        net_parameter netp_close(NET_ACTIONS::CLOSE_AM_LIGHT, CALLER::PROC_CTL);
        emit executeModbusDate(netp_close);

        // Report success
        _aeState.reset();
        _setExpMode = false;
        QByteArray data;
        data.append(QChar(0));
        data.append(QChar(0));
        data.append(1);
        net_parameter netp(NET_ACTIONS::SET_EXP_MODE_STAT, CALLER::PROC_CTL);
        netp.setValue(NET_PARAS::EXP_MODE_STAT, data);
        emit executeModbusDate(netp);
        setTriggerHW();
        SP_LOG_INFO("自动曝光设置完成");
    }
}

bool ChainController::setExpCamera(ALGO_TYPE t_, cv::Mat& mat)
{
    switch(_aeState.phase)
    {
    case AE_COARSE_FRONT:
    {
        bool done = handleCoarseSearch(mat, SP_GRAINBUDS_FRONT_TARGET_LIGHT);
        if(done && _setExpMode) // found (not failed)
        {
            float bri = calcLightInternal(mat);
            if(isCoarseSearchMatched(bri, SP_GRAINBUDS_FRONT_TARGET_LIGHT))
            {
                _aeState.frontExp = _aeState.searchExp;
                _aeState.frontGain = _aeState.searchGain;
                _aeState.frontFound = true;
                SP_LOG_INFO(QString("正光粗搜索完成: exp=%0, gain=%1")
                    .arg(_aeState.frontExp).arg(_aeState.frontGain));
                switchToPhase(AE_COARSE_BACK);
            }
            // If done but brightness check doesn't match, autoExpFail was already called
        }
        break;
    }
    case AE_COARSE_BACK:
    {
        bool done = handleCoarseSearch(mat, SP_GRAINBUDS_BACK_TARGET_LIGHT);
        if(done && _setExpMode)
        {
            float bri = calcLightInternal(mat);
            if(isCoarseSearchMatched(bri, SP_GRAINBUDS_BACK_TARGET_LIGHT))
            {
                _aeState.backExp = _aeState.searchExp;
                _aeState.backGain = _aeState.searchGain;
                _aeState.backFound = true;
                SP_LOG_INFO(QString("背光粗搜索完成: exp=%0, gain=%1")
                    .arg(_aeState.backExp).arg(_aeState.backGain));
                switchToPhase(AE_FINE_TUNE);
            }
        }
        break;
    }
    case AE_FINE_TUNE:
        handleFineTune(mat);
        break;
    case AE_MEASURE_FRONT:
    case AE_MEASURE_BACK:
        handleMeasure(mat);
        break;
    default:
        break;
    }
    return !_setExpMode; // true if finished (success or fail)
}
