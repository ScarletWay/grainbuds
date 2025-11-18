/**************************************************************************
**
** Copyright (C) 2018 Wuxi Speedpro Ltd.
** Contact: http://www.speedpro.cn/
**
** This file (grainbudscontroller.cpp) is part of the Speedpro Venus project.
**
**************************************************************************/
#include "grainbudscontroller.h"
#include <math.h>
using namespace Speedpro::Venus::GrainBuds;

#define MAXDBQUERYINTERVAL 20
#define FRAME_CNT_EVERY_CYCLE 2
#define MAX_INP_FRAME_CNT 2
#define MAX_CONT_TRIG_ERR_CNT 2
#define MIN_FEEDING_INTVL 100
#define CAM_ERR_LVL 5
#define ALGO_PAT_DIR QString("/mnt/pat_dir/grainbuds/%0/%1/").arg(SP_GRAINBUDS_LINE_ID).arg(SP_GRAINBUDS_CHAIN_NAME)
//int ZWCnt = 0;

GrainBudsController::GrainBudsController(QObject *parent) : QObject(parent)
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
        QStringList l = spDirOperation::getEntryList(ALGO_PAT_DIR,QDir::Dirs | QDir::NoDotAndDotDot,QStringList("*"),QDir::Time);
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
                QString cmd = QString("cp -r \"%0%1\" ./").arg(ALGO_PAT_DIR).arg(fn);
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

    _dbQueryInterval = MAXDBQUERYINTERVAL;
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
    _devId= SP_GRAINBUDS_DEV_ID;
    _lineId = SP_GRAINBUDS_LINE_ID;
    _devSn = SP_GRAINBUDS_DEV_SN;
    _specs = SP_GRAINBUDS_ALGOTYPE;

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
    //init database
    //    _db = new DBAdapter();
    //    _tdb = new QThread();
    //    _db->moveToThread(_tdb);
    //    connect(_tdb, &QThread::started, _db, &DBAdapter::init);
    //    connect(this, &GrainBudsController::writeIpToDB, _db, &DBAdapter::writeIp);
    //    connect(this, &GrainBudsController::updateCurVerToDB, _db, &DBAdapter::updateCurVer);
    //    connect(this, &GrainBudsController::needUpdatePlc, _db, &DBAdapter::needUpdatePlc);
    //    connect(this,&GrainBudsController::getDevVerFromDB,_db,&DBAdapter::handleGetVer);
    //    connect(_db,&DBAdapter::sendDevVer,this,&GrainBudsController::devVerReady);
    //    _tdb->start();

    talgo_ac = new QThread();
    algo_ac = new algoAdapter(ALGO_TYPE::AC);
    connect(talgo_ac, &QThread::started, algo_ac, &algoAdapter::init);
    connect(this, &GrainBudsController::callac, algo_ac, &algoAdapter::callAlgo);
    connect(algo_ac, &algoAdapter::resultReady, this, &GrainBudsController::getAlgoResult);
    connect(algo_ac, &algoAdapter::InitReady, this, &GrainBudsController::InitReady);
    connect(algo_ac, &algoAdapter::staticAddrReady, this, &GrainBudsController::staticAddrReady);
    connect(this, &GrainBudsController::algoInit, algo_ac, &algoAdapter::algoInit);
    algo_ac->moveToThread(talgo_ac);
    talgo_ac->start(QThread::NormalPriority);

    talgo_am = new QThread();
    algo_am = new algoAdapter(ALGO_TYPE::AM);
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

    _netHttp = new net_module(NET_ADAPTER_TYPE::HTTP, QThread::Priority::IdlePriority);
    connect(this,&GrainBudsController::executeHttpUpload,_netHttp,&net_module::execute);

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

    if(SP_GRAINBUDS_CHAIN_NAME == "LF")
    {
        _netTcpClient = new net_module(NET_ADAPTER_TYPE::TCP_CLIENT, QThread::Priority::IdlePriority);
        connect(_netTcpClient, &net_module::result, this, &GrainBudsController::handleReadElec);
        connect(this,&GrainBudsController::readElec,_netTcpClient,&net_module::execute);
        connect(_netTcpClient,&net_module::connectState,this,&GrainBudsController::elecConnectState);
        net_parameter netTcp(NET_ACTIONS::RECONNECT_TCP, CALLER::PROC_CTL);
        emit readElec(netTcp);
        //read elec meter
        _lastElecMeter[0] = SP_GRAINBUDS_UPLOAD_ELEC;
        _lastElecMeter[1] = SP_GRAINBUDS_DEV_ELEC;
        _readElecMeterTimer = new QTimer;
        connect(_readElecMeterTimer,&QTimer::timeout,this,&GrainBudsController::getElecMeterData);
    }
}

void GrainBudsController::getAlgoResult(const GrainBudsResult & r_)
{
    _algoAlarm = APP_ALARM_TYPE::NO_ALARM;
    //    if(r_.type == ALGO_TYPE::AM)
    //    {
    //        if(r_.level > -1)
    //        {
    //            _amBriList.append(r_.res.mark[0]);
    //            //如果亮度个数大于计算的个数，先将第一个亮度值移除，再添加最新的亮度值，计算平均亮度
    //            if(_amBriList.count() > SP_GRAINBUDS_BRI_CALC_CNT)
    //            {
    //                _amBriList.removeFirst();
    //                float avgBri = calcAvgBri(ALGO_TYPE::AM);
    //                //                SP_LOG_INFO("avgBri is:" + QString::number(avgBri));
    //                if(avgBri > SP_GRAINBUDS_AM_LIGHT_MAX_BRI || avgBri < SP_GRAINBUDS_AM_LIGHT_MIN_BRI)
    //                {
    //                    SP_LOG_INFO("alarm avgBri:" + QString::number(avgBri));
    //                    _algoAlarm = APP_ALARM_TYPE::LIGHT_ERR;
    //                    if(_camAlarm == NO_ALARM)
    //                    {
    //                        QByteArray data;
    //                        data.append(_algoAlarm);
    //                        net_parameter netp(NET_ACTIONS::FRONT_ALARM, CALLER::PROC_CTL);
    //                        netp.setValue(NET_PARAS::ALARM_MSG,data);
    //                    }
    //                    _amBriList.clear();
    //                }
    //            }
    //        }
    //        else
    //        {

    //        }

    //        //判断是否有剩料
    //        if(r_.res.stat & 0x8)
    //        {
    //            SP_LOG_INFO("res mate");
    //            _contResMate++;
    //            _algoAlarm = APP_ALARM_TYPE::RES_MATE;
    //            if(_camAlarm == NO_ALARM && _contResMate >= 3)
    //            {
    //                QByteArray data;
    //                data.append(_algoAlarm);
    //                net_parameter netp(NET_ACTIONS::FRONT_ALARM, CALLER::PROC_CTL);
    //                netp.setValue(NET_PARAS::ALARM_MSG,data);
    //                emit executeModbusDate(netp);
    //                _contResMate = 0;
    //            }
    //        }
    //        else
    //        {
    //            if(r_.level != -2)
    //                _contResMate = 0;
    //        }
    //    }
    //    else
    //    {
    //        if(r_.level > -1)
    //        {
    //            SP_LOG_INFO("ac bri is:" + QString::number(r_.res.mark[0]));
    //        }
    //    }

    //    //判断光源是否有光源未开启
    //    if(/*r_.res.stat & 0x10*/r_.level == -4)
    //    {
    //        if(r_.type == AM)
    //            _algoAlarm = APP_ALARM_TYPE::AM_LIGHT_OFF;
    //        else
    //            _algoAlarm = AC_LIGHT_OFF;
    //        if(_camAlarm == NO_ALARM)
    //        {
    //            QByteArray data;
    //            data.append(_algoAlarm);
    //            net_parameter netp(NET_ACTIONS::FRONT_ALARM, CALLER::PROC_CTL);
    //            netp.setValue(NET_PARAS::ALARM_MSG,data);
    //            emit executeModbusDate(netp);
    //        }
    //    }
    //    else
    //    {
    //        //        _algoAlarm = NO_ALARM;
    //    }
    ImageInfo img;
    if(SP_GRAINBUDS_SAVE_ALL_PIC)
        img.lineName = "a" + SP_GRAINBUDS_LINE_ID;
    else
        img.lineName = SP_GRAINBUDS_LINE_ID;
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
            if(r_.level != -2)
                _contResMate = 0;
        }
        //等级大于-1(识别出完整的棒)时，计算棒子的亮度
        if(r_.level > -1)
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

        if(r_.level != -2 && (SP_GRAINBUDS_SAVE_ALL_PIC || (SP_GRAINBUDS_SAVE_ERR_PIC_BY_TRIG && (r_.level != 0 && r_.level != -2))))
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
        if(r_.level != -2 && (SP_GRAINBUDS_SAVE_ALL_PIC || (SP_GRAINBUDS_SAVE_ERR_PIC_BY_TRIG && (r_.level != 0 && r_.level != -2))))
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
        while(!_amlvlList.isEmpty() && !_aclvlList.isEmpty())
        {
            int lvl = 3;
            GrainBudsResult amRes = _amlvlList.takeFirst();
            GrainBudsResult acRes = _aclvlList.takeFirst();

            int lvl_am = amRes.level;
            int lvl_ac = acRes.level;
            if((amRes.level > -2 && (amRes.res.stat & 0x8 )) || amRes.level == -4)
            {
                lvl_am = CAM_ERR_LVL;
            }
            if((acRes.level > -2 && (acRes.res.stat & 0x8)) || acRes.level == -4)
            {
                lvl_ac = CAM_ERR_LVL;
            }
            //            SP_LOG_INFO("lvl_am:"+QString::number(lvl_am)+",lvl_ac:"+QString::number(lvl_ac));
            if(lvl_am < -2)//-4,-3都变为空料，不做处理，不做统计
                lvl_am = -2;
            else if(lvl_am == -1)//-1是不良品
                lvl_am = 3;

            if(lvl_ac < -2)//-4,-3都变为空料，不做处理，不做统计
                lvl_ac = -2;
            else if(lvl_ac == -1)//-1是不良品
                lvl_ac = 3;

//            lvl = std::max(lvl_am,lvl_ac);
//
            lvl = lvl_ac;
//
//
            if(lvl == 0)
                lvl = 0;
            else if(lvl == -2)
                lvl = 3;
            else if(lvl == CAM_ERR_LVL)
            {
                lvl = SP_GRAINBUDS_DEFAULT_ALGO_LVL;
            }
            else
            {
                lvl = 2;
                if(amRes.res.stat & 0x32)
                {
                    lvl = 1;
                }
            }


            ///////
//            int tmp = ((ZWCnt+5) % 20)/5;
//            lvl = tmp;
//            if(lvl == 2 || lvl ==3){
//                lvl = 5-lvl;
//            }
//            ZWCnt ++;
            ///////


            SP_LOG_INFO("stick lvl is:" + QString::number(lvl));
            _totalResultCnt++;
            SP_LOG_INFO("stick cnt is:" + QString::number(_totalResultCnt));
            //发送结果SP_LOG_INFO
            net_parameter netp(NET_ACTIONS::FORNT_RESULT, CALLER::PROC_CTL);
            netp.setValue(NET_PARAS::ALGO_RESULT, lvl);
            emit executeModbusDate(netp);
            //将等级添加到算法结果队列
            _algoResList.append(lvl);

            emit stickLevel(lvl);

            if(lvl == 0)
            {
                _contDefCnt = 0;
                if(_algoAlarm == QUALITY_UNUSUAL)
                {
                    _algoAlarm = NO_ALARM;
                }
            }
            else if(lvl > 0 && lvl < 3)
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

            //上传数据到influxdb
            QJsonArray dataArray;
            QJsonObject dataObj;

            dataObj.insert("pname", "LVL-0-0");
            dataObj.insert("pvalue", amRes.level);
            dataArray.append(dataObj);
            if(amRes.level > -1)//上传am等级
            {
                //上传ＡＭ亮度
                dataObj.insert("pname", "AM-GVAL");
                dataObj.insert("pvalue", amRes.res.mark[0]);
                dataArray.append(dataObj);
                if(amRes.level > 0)//上传不良品的等级
                {
                    //上传算法参数
                    for(int i = 0; i < _bldFeatNameList.count(); i++)
                    {
                        dataObj.insert("pname", "AM-lvl-" + _bldFeatNameList[i]);
                        dataObj.insert("pvalue", amRes.res.grd[i]);
                        dataArray.append(dataObj);
                    }
                }
            }

            dataObj.insert("pname", "LVL-1-0");
            dataObj.insert("pvalue", acRes.level);
            dataArray.append(dataObj);
            if(acRes.level > -1)//上传ac等级和亮度
            {
                //上传ＡC亮度
                dataObj.insert("pname", "AC-GVAL");
                dataObj.insert("pvalue", acRes.res.mark[0]);
                dataArray.append(dataObj);
                if(acRes.level > 0)//上传不良品的等级
                {
                    //上传算法参数
                    for(int i = 0; i < _fldFeatNameList.count(); i++)
                    {
                        dataObj.insert("pname", "AC-lvl-" + _fldFeatNameList[i]);
                        dataObj.insert("pvalue", acRes.res.grd[i]);
                        dataArray.append(dataObj);
                    }
                }
            }

            uploadDashBoardMsg(dataArray);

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
    if(_setExpMode)//设置曝光模式下，直接返回，不调用算法
        return;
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

        QJsonArray dataArray;
        QJsonObject dataObj;
        if(grabCnt > 0 && grabCnt < 10)
        {
            dataObj.insert("pname", "feedCnt");
            dataObj.insert("pvalue", feedCnt);
            dataArray.append(dataObj);

            dataObj.insert("pname", "grabCnt");
            dataObj.insert("pvalue", grabCnt);
            dataArray.append(dataObj);

            dataObj.insert("pname", "bowCnt");
            dataObj.insert("pvalue", bowCnt);
            dataArray.append(dataObj);

            dataObj.insert("pname", "thinCnt");
            dataObj.insert("pvalue", thinCnt);
            dataArray.append(dataObj);
            uploadDashBoardMsg(dataArray);
        }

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
                    QJsonArray dataArray;
                    QJsonObject dataObj;
                    int cno = -1;
                    if(SP_GRAINBUDS_CHAIN_NAME == "LF")
                    {
                        cno = 1;
                    }
                    else if(SP_GRAINBUDS_CHAIN_NAME == "LB")
                    {
                        cno = 2;
                    }
                    else if(SP_GRAINBUDS_CHAIN_NAME == "RF")
                    {
                        cno = 3;
                    }
                    if(SP_GRAINBUDS_CHAIN_NAME == "RB")
                    {
                        cno = 4;
                    }
                    dataObj.insert("pname", "chainNo");
                    dataObj.insert("pvalue", cno);
                    dataArray.append(dataObj);
                    dataObj.insert("pname", "LEVEL");
                    dataObj.insert("pvalue", lvl);
                    dataArray.append(dataObj);
                    dataObj.insert("pname", "stkNo");
                    dataObj.insert("pvalue", _stickNo);
                    dataArray.append(dataObj);
                    uploadDashBoardMsg(dataArray);
                }
            }
            //清空弓弯寄存器
            net_parameter netp(NET_ACTIONS::CLEAR_BOW_MSG, CALLER::PROC_CTL);
            emit executeModbusDate(netp);

            //有弓弯结果说明链条在生产
            QDateTime curTime = QDateTime::currentDateTime();
            qint64 intvTime = _lastReadBowTime.msecsTo(curTime);
            if(intvTime > 120000)
            {
                QJsonArray dataArray;
                QJsonObject dataObj;
                dataObj.insert("pname", "stopTime");
                dataObj.insert("pvalue", intvTime);
                dataArray.append(dataObj);
                uploadDashBoardMsg(dataArray);
            }
            else
            {
                QJsonArray dataArray;
                QJsonObject dataObj;
                dataObj.insert("pname", "runTime");
                dataObj.insert("pvalue", intvTime);
                dataArray.append(dataObj);
                uploadDashBoardMsg(dataArray);
            }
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
        emit setExp(AC);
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

void GrainBudsController::uploadDashBoardMsg(QJsonArray & dataArray)
{
    //upload msg to grafana
    QJsonObject obj;
    QByteArray data;
    obj.insert("deviceId",_devId);
    obj.insert("lineId",_lineId);
    obj.insert("deviceSn",_devSn);
    obj.insert("specs",_specs);
    obj.insert("data",QJsonValue(dataArray));
    data = QJsonDocument(obj).toJson();
    net_parameter netp(NET_ACTIONS::UPLOAD_HTTP_DATA, CALLER::PROC_CTL);
    netp.setValue(NET_PARAS::HTTP_DATA, data);
    emit executeHttpUpload(netp);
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
                QJsonArray dataArray;
                QJsonObject dataObj;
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
                dataObj.insert("pname", "Err");
                dataObj.insert("pvalue", QString::number(errNo));
                dataArray.append(dataObj);
                uploadDashBoardMsg(dataArray);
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
    QJsonArray dataArray;
    QJsonObject dataObj;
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
            dataObj.insert("pname", "uploadElec");
            dataObj.insert("pvalue", QString::number(rval));
            dataArray.append(dataObj);
            uploadDashBoardMsg(dataArray);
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
            dataObj.insert("pname", "devElec");
            dataObj.insert("pvalue", QString::number(rval));
            dataArray.append(dataObj);
            uploadDashBoardMsg(dataArray);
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
    emit setExp(AM);
}



