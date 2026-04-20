/**************************************************************************
**
** Copyright (C) 2018 Wuxi Speedpro Ltd.
** Contact: http://www.speedpro.cn/
**
** This file (GrainBudsController.h) is part of the Speedpro Venus project.
**
** GrainBudsController is the "general" — it creates and owns two
** ChainControllers (Left / Right), manages the BlindGrab PLC, and
** serves as the bridge between chains and MainWindow.
**
**************************************************************************/
#ifndef GrainBudsController_H
#define GrainBudsController_H

#include <QObject>
#include <QTimer>
#include <QThread>
#include "chaincontroller.h"
#include "imagehandler.h"
#include "net_adapter/net_module.h"

using namespace Speedpro::Venus::Adapter;

namespace Speedpro { namespace Venus { namespace GrainBuds {

class GrainBudsController : public QObject
{
    Q_OBJECT
public:
    explicit GrainBudsController(QObject *parent = 0);
    ~GrainBudsController();

    ChainController * chainController(CameraSource src) const;

signals:
    // Forwarded from ChainControllers to MainWindow
    void newMessage(CameraSource src, GRAINBUDS_MSGCODE code, const QString & s);
    void stickLevel(CameraSource src, int finalLevel, int frontLevel, int backLevel);
    void syncClock(CameraSource src, int redun, int fpga);
    void algoResult(CameraSource src, const GrainBudsResult & r);
    void newFrame(CameraSource src, const QImage &image, ALGO_TYPE type);
    void newTrig(CameraSource src, unsigned int * ptr_am, unsigned int * ptr_ac);
    void plcOnlineChanged(CameraSource src, bool connected);
    void cameraOnlineChanged(CameraSource src, bool connected);

    // BlindGrab PLC signals
    void blindGrabParamRead(const QByteArray &);
    void blindGrabReady();
    void blindGrabConnectedChanged(bool connected);
    void blindGrabProductTypeRead(const QByteArray &);
    void blindGrabStatusChanged(int state);

    // Internal signal for BlindGrab net_module
    void executeBlindGrabData(const net_parameter &);


    // Broadcast to both chains
    void algoInit();

public slots:
    void init();
    void resetStatus();
    void sendBlindGrabParam(const QByteArray &data);
    void sendBlindGrabProductType(const QByteArray &data);
    void setImageSaveLevelMask(CameraSource src, int levelMask);

private slots:
    void pollBlindGrabReady();
    void pollBlindGrabStatus();
    void readBlindGrabProductType();
    void handleBlindGrabNetwork(const net_result &);
    void blindGrabPlcConnectState(bool);

private:
    void initChain(CameraSource src);
    void initBlindGrabPlc();

private:
    // Two chain controllers and their threads
    ChainController * _chains[2] = {nullptr, nullptr};
    QThread * _chainThreads[2] = {nullptr, nullptr};

    // BlindGrab PLC
    net_module * _netBlindGrab = nullptr;
    QTimer * _blindGrabReadyTimer = nullptr;
    QTimer * _blindGrabStatusTimer = nullptr;
    QTimer * _blindGrabReconnectTimer = nullptr;
    int _blindGrabTimeoutCnt = 0;
    static constexpr int _blindGrabMaxTimeoutCnt = 2;
    bool _blindGrabOnline = false;
    int _blindGrabState = -1;  // last known BlindGrabRunState (-1 = unknown)

    void setBlindGrabOnline(bool online);
    void tryReconnectBlindGrab();

    // Async image handler (low-priority thread)
    ImageHandler * _imageHandler = nullptr;
};

} } }
#endif // GrainBudsController_H
