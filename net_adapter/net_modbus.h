/**************************************************************************
**
** Copyright (C) 2019 Wuxi Speedpro Ltd.
** Contact: http://www.speedpro.cn/
**
** This file (net_modbus.h) is part of the Speedpro Venus project.
**
**************************************************************************/
#ifndef NET_MODBUS_H
#define NET_MODBUS_H

#include <QModbusDataUnit>
#include <QModbusClient>
#include <QModbusTcpClient>
#include <QModbusReply>
#include <QTimer>
#include "stable.h"
#include <net_adapter/net_adapter.h>
#include <net_adapter/net_parameter.h>
#include "grainbudsconstants.h"

using namespace Speedpro::Venus::GrainBuds;

#define BIT16_M_TO_N(x, m, n)  ((quint16)(x << (15-(n))) >> ((15 - (n)) + (m)))

#define BIT32_M_TO_N(x, m, n)  ((unsigned int)(x << (31-(n))) >> ((31 - (n)) + (m)))

using namespace Speedpro::Venus::Adapter;

namespace Speedpro { namespace Venus { namespace Adapter {

class net_Modbus: public net_adapter
{
    Q_OBJECT

public:
    net_Modbus(PLC_TYPE type = PLC_TYPE::PACK);
    ~net_Modbus();

    void setConnectionInfo(const QString &ip, int port);
    void setSlaveAddress(uint16_t addr) { _slaveID = addr; }
    void setLabel(const QString &label) { _label = label; }

signals:
    void writeReadFinish();

public slots:
    void init();
    void init(const net_parameter &);
    void initObject();
    void execute(const net_parameter &);

public slots:
    void connectToServer();
    void writeData(const QByteArray &);
private slots:
    void handleRead();
    void onStateChanged(int state);
    void reply_ReadHoldingRegister();
    void reply_ReadCoils();
private:
    QModbusDataUnit allRequest() const;
    QModbusDataUnit readRequest() const;
    QModbusDataUnit writeRequest(int, int ) const;
    void setRegisterHasReaded();
    void readHoldingRegister(int,quint16);
    void writeHoldingRegister(int,QByteArray &);
    bool modbus_read_coils(quint16 readStartAddr, quint16 readNum);
    bool modbus_write_coils(quint16 writeStartAddr, quint16 writeNum, QList<quint16> writeValue);
    void handleWriteData(int );
    void handleNextData(bool isSuccess_ = true);

private:
    QList <QByteArray> _writeDataList;
    QModbusClient * _modbusDevice;
    QTimer     * _connectedTimer;
    int  _replyOutTime = 100;
    bool _isConnected = false;
    int _allRegisterCount = 100;
    int _readRegisterCount = 50;
    int _writeRegisterCount = 50;
    int _startReadRegisterAddress = 50;
    int _startWriteRegisterAddress = 0;
    int _startAllRegisterAddress = 0;
    int _fixDataLen = 10;
    unsigned short _writeData[100];
    bool _isFirstRun = true;
    bool _isWriteData = true;
    int _realWriteStartAddr = 50;
    int _realWriteCount = 0;
    PLC_TYPE _plcType;
    int _slaveID;
    QString _customIp;
    int _customPort = 0;
    NET_ACTIONS _lastAction;
    uint32_t _lastRegAddr = -1;
    QList <net_parameter> _netList;
    QString _label;

    // Block-by-block blindgrab param read state (TLV blocks)
    QByteArray _blindGrabParamBuf;
    int _blindGrabBlockIdx = -1;

    // Block-by-block blindgrab param write state (TLV blocks)
    QByteArray _blindGrabWriteBuf;
    int _blindGrabWriteBlockIdx = -1;
};

} } }
#endif // NET_MODBUS_H
