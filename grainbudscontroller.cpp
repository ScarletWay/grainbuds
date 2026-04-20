/**************************************************************************
**
** Copyright (C) 2018 Wuxi Speedpro Ltd.
** Contact: http://www.speedpro.cn/
**
** This file (grainbudscontroller.cpp) is part of the Speedpro Venus project.
**
** GrainBudsController is the "general" — creates ChainControllers,
** manages BlindGrab PLC, bridges chains ↔ MainWindow.
**
**************************************************************************/
#include "grainbudscontroller.h"
#include "Common.h"

using namespace Speedpro::Venus::GrainBuds;

GrainBudsController::GrainBudsController(QObject *parent)
    : QObject(parent)
{
    qRegisterMetaType<GRAINBUDS_MSGCODE>("GRAINBUDS_MSGCODE");
    qRegisterMetaType<GRAINBUDS_ERRTYPE>("GRAINBUDS_ERRTYPE");
    qRegisterMetaType<ALGO_TYPE>("ALGO_TYPE");
    qRegisterMetaType<CameraSource>("CameraSource");
    qRegisterMetaType<QList<unsigned int*>>("QList<unsigned int*>");
    qRegisterMetaType<GX_FRAME_CALLBACK_PARAM>("GX_FRAME_CALLBACK_PARAM &");
    qRegisterMetaType<net_parameter>("net_parameter");
    qRegisterMetaType<net_result>("net_result");
    qRegisterMetaType<GX_FRAME_CALLBACK_PARAM>("FRAME_MSG &");
}

GrainBudsController::~GrainBudsController()
{
    for (int i = 0; i < 2; ++i) {
        if (_chainThreads[i]) {
            _chainThreads[i]->quit();
            _chainThreads[i]->wait();
            delete _chains[i];
            delete _chainThreads[i];
        }
    }
    delete _imageHandler;
    if (_blindGrabReadyTimer) _blindGrabReadyTimer->stop();
    if (_blindGrabReconnectTimer) _blindGrabReconnectTimer->stop();
    delete _netBlindGrab;
    delete _blindGrabReadyTimer;
    delete _blindGrabReconnectTimer;
}

ChainController * GrainBudsController::chainController(CameraSource src) const
{
    return _chains[src];
}

void GrainBudsController::init()
{
    // Create shared image handler on a low-priority thread
    _imageHandler = new ImageHandler();
    _imageHandler->start();

    // Forward display-ready QImage from ImageHandler to MainWindow
    connect(_imageHandler, &ImageHandler::imageReady, this, &GrainBudsController::newFrame);

    // Create left and right chain controllers on their own threads
    initChain(CAM_LEFT);
    initChain(CAM_RIGHT);

    // Initialize BlindGrab PLC (shared resource, managed here)
    initBlindGrabPlc();
}

void GrainBudsController::initChain(CameraSource src)
{
    ChainController * chain = new ChainController(src);
    QThread * thread = new QThread();
    chain->moveToThread(thread);

    _chains[src] = chain;
    _chainThreads[src] = thread;

    connect(thread, &QThread::started, chain, &ChainController::init);

    // Forward chain signals with CameraSource tag
    connect(chain, &ChainController::newMessage, this, [this, src](GRAINBUDS_MSGCODE code, const QString & msg) {
        emit newMessage(src, code, msg);
    });
    connect(chain, &ChainController::stickLevel, this, [this, src](int finalLevel, int frontLevel, int backLevel) {
        emit stickLevel(src, finalLevel, frontLevel, backLevel);
    });
    connect(chain, &ChainController::syncClock, this, [this, src](int redun, int fpga) {
        emit syncClock(src, redun, fpga);
    });
    connect(chain, &ChainController::algoResult, this, [this, src](const GrainBudsResult & r) {
        emit algoResult(src, r);
    });
    connect(chain, &ChainController::newTrig, this, [this, src](unsigned int * am, unsigned int * ac) {
        emit newTrig(src, am, ac);
    });
    connect(chain, &ChainController::plcOnlineChanged, this, [this, src](bool connected) {
        emit plcOnlineChanged(src, connected);
    });
    connect(chain, &ChainController::cameraOnlineChanged, this, [this, src](bool connected) {
        emit cameraOnlineChanged(src, connected);
    });

    // Forward algoInit broadcast down to chains
    connect(this, &GrainBudsController::algoInit, chain, &ChainController::algoInit);

    // Wire chain new-image signal to the shared ImageHandler
    connect(chain, &ChainController::newImage, _imageHandler, &ImageHandler::handleImage);

    // Wire ImageHandler QImage output back to MainWindow via newFrame
    // (connected once in init(), not per-chain, since ImageHandler is shared)

    thread->start();
}

void GrainBudsController::resetStatus()
{
    for (int i = 0; i < 2; ++i) {
        if (_chains[i])
            QMetaObject::invokeMethod(_chains[i], "resetStatus", Qt::QueuedConnection);
    }
}

void GrainBudsController::setImageSaveLevelMask(CameraSource src, int levelMask)
{
    if (_imageHandler)
        _imageHandler->setImageSaveLevelMask(src, levelMask);
}

// --- BlindGrab PLC management ---

void GrainBudsController::initBlindGrabPlc()
{
    _netBlindGrab = new net_module(NET_ADAPTER_TYPE::MODBUS, SP_GRAINBUDS_BLINDGRAB_IP, SP_GRAINBUDS_BLINDGRAB_PORT, QThread::Priority::TimeCriticalPriority);
    _netBlindGrab->setSlaveAddress(SP_GRAINBUDS_BLINDGRAB_SLAVE_ADDR);
    connect(_netBlindGrab, &net_module::result, this, &GrainBudsController::handleBlindGrabNetwork);
    connect(this, &GrainBudsController::executeBlindGrabData, _netBlindGrab, &net_module::execute);
    connect(_netBlindGrab, &net_module::connectState, this, &GrainBudsController::blindGrabPlcConnectState);

    // 200ms poll for BlindGrab PLC ready signal after param write
    _blindGrabReadyTimer = new QTimer;
    _blindGrabReadyTimer->setInterval(200);
    connect(_blindGrabReadyTimer, &QTimer::timeout, this, &GrainBudsController::pollBlindGrabReady);

    // 1s poll for BlindGrab status + register dump 0x4000–0x40FF (started on connect)
    _blindGrabStatusTimer = new QTimer;
    _blindGrabStatusTimer->setInterval(1000);
    connect(_blindGrabStatusTimer, &QTimer::timeout, this, &GrainBudsController::pollBlindGrabStatus);

    // Reconnect timer for BlindGrab PLC
    _blindGrabReconnectTimer = new QTimer;
    _blindGrabReconnectTimer->setInterval(2000);
    connect(_blindGrabReconnectTimer, &QTimer::timeout, this, &GrainBudsController::tryReconnectBlindGrab);
}



void GrainBudsController::pollBlindGrabReady()
{
    net_parameter netp(NET_ACTIONS::READ_BLINDGRAB_READY, CALLER::PROC_CTL);
    emit executeBlindGrabData(netp);
}

void GrainBudsController::pollBlindGrabStatus()
{
    net_parameter netp(NET_ACTIONS::READ_BLINDGRAB_STATUS, CALLER::PROC_CTL);
    emit executeBlindGrabData(netp);
}

void GrainBudsController::sendBlindGrabParam(const QByteArray &data)
{
    net_parameter netp(NET_ACTIONS::WRITE_BLINDGRAB_PARAM, CALLER::PROC_CTL);
    netp.setValue(NET_PARAS::BLINDGRAB_DATA, data);
    emit executeBlindGrabData(netp);

    // Start polling for PLC ready after writing params
    if (_blindGrabReadyTimer)
        _blindGrabReadyTimer->start();
}

void GrainBudsController::sendBlindGrabProductType(const QByteArray &data)
{
    net_parameter netp(NET_ACTIONS::WRITE_BLINDGRAB_PRODUCT_TYPE, CALLER::PROC_CTL);
    netp.setValue(NET_PARAS::BLINDGRAB_DATA, data);
    emit executeBlindGrabData(netp);
}

void GrainBudsController::readBlindGrabProductType()
{
    net_parameter netp(NET_ACTIONS::READ_BLINDGRAB_PRODUCT_TYPE, CALLER::PROC_CTL);
    emit executeBlindGrabData(netp);
}

void GrainBudsController::handleBlindGrabNetwork(const net_result &r)
{
    if (r.hasContent(NET_RESULTS::NET_RES_READ_FEED_MSG)) {
        QByteArray arr;
        r.getValue(NET_RESULTS::NET_RES_READ_FEED_MSG, arr);
        if (arr.size() >= 8)
            emit blindGrabParamRead(arr);
    }
    if (r.hasContent(NET_RESULTS::NET_RES_BLINDGRAB_PRODUCT_TYPE)) {
        QByteArray arr;
        r.getValue(NET_RESULTS::NET_RES_BLINDGRAB_PRODUCT_TYPE, arr);
        emit blindGrabProductTypeRead(arr);
    }
    if (r.hasContent(NET_RESULTS::NET_RES_BLINDGRAB_STATUS)) {
        uint16_t val = 0;
        r.getValue(NET_RESULTS::NET_RES_BLINDGRAB_STATUS, val);
        int state = val & 0x0F; // bits [3:0]
        _blindGrabState = state;
        emit blindGrabStatusChanged(state);

        // Only read parameters when PLC is in standby
        if (state == BlindGrabRunState::STATE_STDBY) {
            net_parameter netp(NET_ACTIONS::READ_BLINDGRAB_PARAM, CALLER::PROC_CTL);
            emit executeBlindGrabData(netp);
        }
    }
    if (r.hasContent(NET_RESULTS::NET_RES_CMD)) {
        uint16_t val = 0;
        r.getValue(NET_RESULTS::NET_RES_CMD, val);
        if (val & 0x01) {
            if (_blindGrabReadyTimer)
                _blindGrabReadyTimer->stop();
            emit blindGrabReady();
        }
    }
    bool isTimeout = r.hasContent(NET_RESULTS::NET_RES_READ_TIMEOUT) || r.hasContent(NET_RESULTS::NET_RES_WRITE_TIMEOUT);
    if (isTimeout) {
        SP_LOG_WARN("BlindGrab PLC communication timeout");
        _blindGrabTimeoutCnt++;
        if (_blindGrabTimeoutCnt >= _blindGrabMaxTimeoutCnt) {
            _blindGrabTimeoutCnt = 0;
            setBlindGrabOnline(false);
            if (_blindGrabStatusTimer) _blindGrabStatusTimer->stop();
            if (_blindGrabReadyTimer) _blindGrabReadyTimer->stop();
            if (_blindGrabReconnectTimer) _blindGrabReconnectTimer->start();
        }
    } else {
        _blindGrabTimeoutCnt = 0;
        setBlindGrabOnline(true);
    }
}

void GrainBudsController::blindGrabPlcConnectState(bool connected)
{
    setBlindGrabOnline(connected);
    if (!connected) {
        SP_LOG_WARN("BlindGrab PLC disconnected");
        if (_blindGrabReadyTimer) _blindGrabReadyTimer->stop();
        if (_blindGrabStatusTimer) _blindGrabStatusTimer->stop();
        if (_blindGrabReconnectTimer) _blindGrabReconnectTimer->start();
    } else {
        SP_LOG_INFO("BlindGrab PLC connected");
        if (_blindGrabReconnectTimer) _blindGrabReconnectTimer->stop();
        _blindGrabTimeoutCnt = 0;
        if (_blindGrabStatusTimer) _blindGrabStatusTimer->start();
        // Read product type from PLC to check if it matches current selection
        readBlindGrabProductType();
    }
}

void GrainBudsController::setBlindGrabOnline(bool online)
{
    if (_blindGrabOnline != online) {
        _blindGrabOnline = online;
        emit blindGrabConnectedChanged(online);
    }
}

void GrainBudsController::tryReconnectBlindGrab()
{
    // Keep polling status to detect when PLC comes back
    if (_blindGrabStatusTimer && !_blindGrabStatusTimer->isActive())
        _blindGrabStatusTimer->start();
}
