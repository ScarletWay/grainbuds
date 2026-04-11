/**************************************************************************
**
** Copyright (C) 2019 Wuxi Speedpro Ltd.
** Contact: http://www.speedpro.cn/
**
** This file (net_modbus.cpp) is part of the Speedpro Venus project.
**
**************************************************************************/
#include "net_modbus.h"
#include <unistd.h>
using namespace Speedpro::Venus::Adapter;

#define SP_VENUS_PLC_SERVER_ADDRESS 12

net_Modbus::net_Modbus(PLC_TYPE type)
{
    _plcType = type;
    _slaveID = type;
}

void net_Modbus::setConnectionInfo(const QString &ip, int port)
{
    _customIp = ip;
    _customPort = port;
}

net_Modbus::~net_Modbus()
{
    if (_modbusDevice) {
        _modbusDevice->disconnect();
        delete _modbusDevice;
    }
    delete _connectedTimer;
}

void net_Modbus::init()
{

}

void ::net_Modbus::initObject()
{
    _connectedTimer = new QTimer();
    _connectedTimer->setInterval(500);
    connect(_connectedTimer, &QTimer::timeout, this, &net_Modbus::connectToServer);

    _modbusDevice = new QModbusTcpClient;
    _modbusDevice->setConnectionParameter(QModbusDevice::NetworkPortParameter, _customPort);
    SP_LOG_INFO(QString::number(_customPort));
    _modbusDevice->setConnectionParameter(QModbusDevice::NetworkAddressParameter, _customIp);
    SP_LOG_INFO(_customIp);
    _modbusDevice->setTimeout(_replyOutTime);
    _modbusDevice->setNumberOfRetries(0);
    connect(_modbusDevice,&QModbusClient::stateChanged,this,&net_Modbus::onStateChanged);
    _connectedTimer->start();
}

void net_Modbus::connectToServer()
{
    _modbusDevice->connectDevice();
    SP_LOG_INFO("connecting to server" + _customIp);
}

void net_Modbus::onStateChanged(int state)
{
    switch (state) {
    case QModbusDevice::UnconnectedState:
        SP_LOG_WARN("unconnect to plc");
        _isConnected = false;
        _connectedTimer->start();
        emit connectState(false);
        break;
    case QModbusDevice::ConnectingState:
        SP_LOG_INFO("connecting to plc");
        _isConnected = false;
        break;
    case QModbusDevice::ConnectedState:
        SP_LOG_INFO("connect to plc success");
        _connectedTimer->stop();
        _isConnected = true;
        emit connectState(true);
        break;
    case QModbusDevice::ClosingState:
        SP_LOG_WARN("connect close");
        _isConnected = false;
        emit connectState(false);
        break;
    default:
        break;
    }
}

void net_Modbus::writeData(const QByteArray & data_)
{
    _writeDataList.append(data_);

}

QModbusDataUnit net_Modbus::allRequest() const
{
    const auto table = QModbusDataUnit::HoldingRegisters;
    return QModbusDataUnit(table, _startAllRegisterAddress, _allRegisterCount);
}

QModbusDataUnit net_Modbus::readRequest() const
{
    const auto table = QModbusDataUnit::HoldingRegisters;
    return QModbusDataUnit(table, _startReadRegisterAddress, _readRegisterCount);
}

QModbusDataUnit net_Modbus::writeRequest(int startAddr, int count) const
{
    const auto table = QModbusDataUnit::HoldingRegisters;
    return QModbusDataUnit(table, startAddr, count);
}

void net_Modbus::handleRead()
{
    QByteArray rdata;
    int startAddress = -1;
    auto reply = qobject_cast<QModbusReply *>(sender());
    if (!reply)
        return;
    if (reply->error() == QModbusDevice::NoError)
    {
        const QModbusDataUnit unit = reply->result();
        for (int i = 0; i < _allRegisterCount; i++)
        {
            _writeData[i] = unit.value(i);
        }
        if(!_writeDataList.isEmpty())
        {
            for (int i = 0; i < _writeRegisterCount; i++)
            {
                if(unit.value(i) != 0 || unit.value(i + 9) !=0)
                    i += 9;
                else
                {
                    startAddress = i;
                    break;
                }
            }
            if(startAddress > -1)
            {
                handleWriteData(startAddress);
                _realWriteStartAddr = startAddress;
            }
            else
                _realWriteStartAddr = _startReadRegisterAddress;
        }
        else
            _realWriteStartAddr = _startReadRegisterAddress;
        _realWriteCount = _writeRegisterCount - _realWriteStartAddr;

        for (uint i = _startReadRegisterAddress; i < unit.valueCount(); i++)
        {
            if((i % 10) == 0 && (_writeData[i] != 2 || _writeData[i + 9] != 3))
            {
                _readRegisterCount += i - 50;
                break;
            }
            else if((i % 10) == 0 && _writeData[i] == 2 && _writeData[i + 9] == 3)
            {
                for(int k = 0; k < 10; k++)
                    rdata.append(_writeData[i + k] & 0xff);
                _writeData[i] = 0;
                _writeData[i + 9] = 0;
            }
            i += 9;
        }

        setRegisterHasReaded();

    }
    else if (reply->error() == QModbusDevice::ProtocolError)
    {
        SP_LOG_ERROR(tr("Read response error: %1 (Mobus exception: 0x%2)").arg(reply->errorString()).arg(reply->rawResult().exceptionCode(), -1, 16));
    }
    else
    {
        SP_LOG_ERROR(tr("Read response error: %1 (code: 0x%2)").arg(reply->errorString()).arg(reply->error(), -1, 16));
    }
    if(reply)
    {
        reply->deleteLater();
    }
}

void net_Modbus::setRegisterHasReaded()
{
    if(_realWriteCount == 0)
        return;
    QModbusDataUnit writeUnit = writeRequest(_realWriteStartAddr,_realWriteCount);
    if (auto *reply = _modbusDevice->sendWriteRequest(writeUnit,SP_VENUS_PLC_SERVER_ADDRESS))
    {
        if (!reply->isFinished())
        {
            connect(reply, &QModbusReply::finished, this, [this, reply]()
            {
                if (reply->error() == QModbusDevice::ProtocolError)
                {
                    SP_LOG_ERROR(tr("Write response error: %1 (Mobus exception: 0x%2)").arg(reply->errorString()).arg(reply->rawResult().exceptionCode(), -1, 16));
                }
                else if (reply->error() != QModbusDevice::NoError)
                {
                    SP_LOG_ERROR(tr("Write response error: %1 (code: 0x%2)").arg(reply->errorString()).arg(reply->error(), -1, 16));
                }
                reply->deleteLater();
            });
        }
        else
        {
            // broadcast replies return immediately
            reply->deleteLater();
        }
    }
    else
    {
        SP_LOG_ERROR((tr("Write error: ") + _modbusDevice->errorString()));
    }
}

void net_Modbus::readHoldingRegister(int start_add,quint16 numbers)
{
    _lastRegAddr = start_add;
    QModbusDataUnit ReadUnit(QModbusDataUnit::HoldingRegisters,start_add,numbers);
    if (auto *reply = _modbusDevice->sendReadRequest(ReadUnit,_slaveID))
    {
        if (!reply->isFinished())
        {
            QObject::connect(reply, &QModbusReply::finished,this,&net_Modbus::reply_ReadHoldingRegister);

        }
        else
        {
            SP_LOG_WARN("Read holding reply error");
            net_result res;
            res.setValue(NET_RES_READ_TIMEOUT, _lastRegAddr);
            emit result(res);
            delete reply;
            handleNextData(false);
        }
    }
    else
    {
        SP_LOG_WARN("Read holding error");
        net_result res;
        res.setValue(NET_RES_READ_TIMEOUT, _lastRegAddr);
        emit result(res);
        handleNextData(false);
    }
}

/********************************************
 * 函数名称：ReadReady_HoldingRegisters()
 * 功能：槽函数，发送请求成功后，接收数据将其存储在Hold_Bufer[]数组中
 * 工作方式：
 * 参数：无参数
 * 返回值：没有返回值
 * 备注：
 * 修改记录
*********************************************/
void net_Modbus::reply_ReadHoldingRegister()
{
    bool sucs = false;
    net_result res;
    QModbusReply *reply = qobject_cast<QModbusReply *>(sender());
    if (!reply){
        SP_LOG_WARN("Read holding response error");
        emit connectState(false);
        return ;
    }
    if (reply->error() == QModbusDevice::NoError)
    {
        sucs = true;
        const QModbusDataUnit unit = reply->result();
        int startAddr = unit.startAddress();

        // Handle block-by-block blindgrab param reads (TLV blocks)
        if (_blindGrabBlockIdx >= 0
            && _blindGrabBlockIdx < BLINDGRAB_REG_BLOCK_COUNT
            && startAddr == BLINDGRAB_REG_BLOCKS[_blindGrabBlockIdx].addr)
        {
            // Append TLV record: [2B addr][2B len_in_bytes][data]
            uint16_t addr = BLINDGRAB_REG_BLOCKS[_blindGrabBlockIdx].addr;
            uint16_t dataLen = unit.valueCount() * 2;
            _blindGrabParamBuf.append(static_cast<char>((addr >> 8) & 0xFF));
            _blindGrabParamBuf.append(static_cast<char>(addr & 0xFF));
            _blindGrabParamBuf.append(static_cast<char>((dataLen >> 8) & 0xFF));
            _blindGrabParamBuf.append(static_cast<char>(dataLen & 0xFF));
            for (uint16_t i = 0; i < unit.valueCount(); i++)
            {
                _blindGrabParamBuf.append(static_cast<char>((unit.value(i) & 0xFF00) >> 8));
                _blindGrabParamBuf.append(static_cast<char>(unit.value(i) & 0xFF));
            }
            _blindGrabBlockIdx++;
            if (_blindGrabBlockIdx < BLINDGRAB_REG_BLOCK_COUNT)
            {
                // More blocks to read
                readHoldingRegister(BLINDGRAB_REG_BLOCKS[_blindGrabBlockIdx].addr,
                                    BLINDGRAB_REG_BLOCKS[_blindGrabBlockIdx].regCount);
                reply->deleteLater();
                return;
            }
            // All blocks received — emit full TLV block data result
            res.setValue(NET_RESULTS::NET_RES_READ_FEED_MSG, _blindGrabParamBuf);
            emit result(res);
            _blindGrabParamBuf.clear();
            _blindGrabBlockIdx = -1;
        }
        else
        {
        switch (startAddr) {
        case REG_ADDR::STATUS_REG:
        {
            quint16 val = unit.value(0);
            PackStatInfo info_;
            info_.valid = true;
            info_.packStat = static_cast<PackStat>(BIT16_M_TO_N(val,0,2));
            info_.frontChainStat = static_cast<ChainStat>(BIT16_M_TO_N(val,4,4));
            info_.backChainStat = static_cast<ChainStat>(BIT16_M_TO_N(val,5,5));
            info_.alarmMsg = BIT16_M_TO_N(val,8,15);
            res.setValue(NET_RESULTS::NET_RES_DEV_STATUS, info_);
            emit result(res);
            break;
        }
        case REG_ADDR::DEV_SN_REG:
        {
            QByteArray sn;
            for(uint16_t i = 0; i< unit.valueCount(); )
            {
                sn[i] = unit.value(i);
                i++;
            }
            printf("%s\n",sn.data());
            res.setValue(NET_RESULTS::NET_RES_DEV_SN, QString(sn));
            emit result(res);
            break;
        }
        case REG_ADDR::DEV_TYPE_REG:
        {
            quint16 val = unit.value(0);
            PLC_TYPE type = static_cast<PLC_TYPE>(BIT16_M_TO_N(val,0,7));
            res.setValue(NET_RESULTS::NET_RES_DEV_TYPE, QString(type));
            emit result(res);
            break;
        }
        case REG_ADDR::CMD_REG:
        {
            quint16 val = unit.value(0);
            res.setValue(NET_RESULTS::NET_RES_CMD, val);
            emit result(res);
            break;
        }
        case REG_ADDR::TRIG_REG:
        {
            uint32_t val = unit.value(0) << 16 |unit.value(1);
            res.setValue(NET_RESULTS::NET_RES_TRIG, val);
            emit result(res);
            break;
        }
        case REG_ADDR::DEV_FIRM_REG:
        {
            uint32_t val = unit.value(0) << 16 |unit.value(1);
            res.setValue(NET_RESULTS::NET_RES_FIRM_VER, val);
            emit result(res);
            break;
        }
        case REG_ADDR::FEED_MSG_REG:
        {
            QByteArray arr;
            for(uint16_t i = 0; i< unit.valueCount(); i++)
            {
                arr.append((unit.value(i) & 0xFF00) >> 8);
                arr.append(unit.value(i) & 0xFF);
            }
            res.setValue(NET_RESULTS::NET_RES_READ_FEED_MSG, arr);
            emit result(res);
            break;
        }
        case REG_ADDR::BLINDGRAB_READY_REG:
        {
            quint16 val = unit.value(0);
            res.setValue(NET_RESULTS::NET_RES_CMD, val);
            emit result(res);
            break;
        }
        case REG_ADDR::BLINDGRAB_STATUS_REG:
        {
            quint16 val = unit.value(0);
            res.setValue(NET_RESULTS::NET_RES_BLINDGRAB_STATUS, val);
            emit result(res);
            break;
        }
        case REG_ADDR::BLINDGRAB_PRODUCT_TYPE_REG:
        {
            QByteArray arr;
            for(uint16_t i = 0; i < unit.valueCount(); i++)
            {
                arr.append((unit.value(i) & 0xFF00) >> 8);
                arr.append(unit.value(i) & 0xFF);
            }
            res.setValue(NET_RESULTS::NET_RES_BLINDGRAB_PRODUCT_TYPE, arr);
            emit result(res);
            break;
        }
        default:
            break;
        }
        }
    }
    else if (reply->error() == QModbusDevice::ProtocolError)
    {
        SP_LOG_ERROR(tr("Read holding response error: %1 (Mobus exception: 0x%2)").arg(reply->errorString()).arg(reply->rawResult().exceptionCode(), -1, 16));
        _blindGrabBlockIdx = -1;
        _blindGrabParamBuf.clear();
        res.setValue(NET_RES_READ_TIMEOUT,_lastRegAddr);
        emit result(res);
    }
    else
    {
        SP_LOG_ERROR(tr("Read holding response error: %1 (code: 0x%2)").arg(reply->errorString()).arg(reply->error(), -1, 16));
        _blindGrabBlockIdx = -1;
        _blindGrabParamBuf.clear();
        res.setValue(NET_RES_READ_TIMEOUT,_lastRegAddr);
        emit result(res);
    }
    reply->deleteLater(); // delete the reply
    //handle next modbus data
    handleNextData(sucs);

}

void net_Modbus::writeHoldingRegister(int startAddress,QByteArray & data_)
{
    _lastRegAddr = startAddress;
    QString hexStr = data_.toHex().data();
    int cnt = data_.count() / 2;
    QModbusDataUnit unit =  QModbusDataUnit(QModbusDataUnit::HoldingRegisters, startAddress, cnt);

    for(int i = 0;i < cnt; i++)
    {
        int j = 4*i;
        QString str = hexStr.mid(j,4);
        bool ok;
        int hex = str.toInt(&ok,16);
        uint16_t val = hex;
        unit.setValue(i,val);
    }

    if (auto *reply = _modbusDevice->sendWriteRequest(unit,_slaveID))
    {
        if (!reply->isFinished())
        {
            connect(reply, &QModbusReply::finished, this, [this, reply]()
            {
                bool sucs = false;
                net_result res;
                if (reply->error() == QModbusDevice::ProtocolError)
                {
                    SP_LOG_ERROR(tr("Write holding response error: %1 (Mobus exception: 0x%2)").arg(reply->errorString()).arg(reply->rawResult().exceptionCode(), -1, 16));
                    res.setValue(NET_RES_WRITE_TIMEOUT,_lastRegAddr);
                    _blindGrabWriteBlockIdx = -1;
                    _blindGrabWriteBuf.clear();
                    emit result(res);
                }
                else if (reply->error() != QModbusDevice::NoError)
                {
                    SP_LOG_ERROR(tr("Write holding response error: %1 (code: 0x%2)").arg(reply->errorString()).arg(reply->error(), -1, 16));
                    res.setValue(NET_RES_WRITE_TIMEOUT,_lastRegAddr);
                    _blindGrabWriteBlockIdx = -1;
                    _blindGrabWriteBuf.clear();
                    emit result(res);
                }
                else
                {
                    sucs = true;
                    QModbusDataUnit unit = reply->result();
                    uint16_t val = unit.value(0);
                    if(_lastRegAddr == RESULT_REG)
                        res.setValue(NET_RESULTS::NET_RES_RESULT, val);
                    else if(_lastRegAddr == CMD_REG)
                        res.setValue(NET_RESULTS::NET_RES_CMD,val);
                    else if(_lastRegAddr == HEARTBEAT_REG)
                        res.setValue(NET_RESULTS::NET_RES_HEARTBEAT,val);

                    // Chain block-by-block blindgrab param writes
                    if (_blindGrabWriteBlockIdx >= 0) {
                        // Advance offset past current record
                        int offset = 0;
                        for (int b = 0; b <= _blindGrabWriteBlockIdx && offset + 4 <= _blindGrabWriteBuf.size(); b++) {
                            uint16_t len = (static_cast<uint8_t>(_blindGrabWriteBuf[offset + 2]) << 8) |
                                            static_cast<uint8_t>(_blindGrabWriteBuf[offset + 3]);
                            offset += 4 + len;
                        }
                        _blindGrabWriteBlockIdx++;
                        if (offset + 4 <= _blindGrabWriteBuf.size()) {
                            uint16_t nextAddr = (static_cast<uint8_t>(_blindGrabWriteBuf[offset]) << 8) |
                                                 static_cast<uint8_t>(_blindGrabWriteBuf[offset + 1]);
                            uint16_t nextLen  = (static_cast<uint8_t>(_blindGrabWriteBuf[offset + 2]) << 8) |
                                                 static_cast<uint8_t>(_blindGrabWriteBuf[offset + 3]);
                            QByteArray blockData = _blindGrabWriteBuf.mid(offset + 4, nextLen);
                            reply->deleteLater();
                            writeHoldingRegister(nextAddr, blockData);
                            return;
                        }
                        // All blocks written
                        _blindGrabWriteBlockIdx = -1;
                        _blindGrabWriteBuf.clear();
                    }

                    emit result(res);
                }
                reply->deleteLater();
                //handle next modbus data
                handleNextData(sucs);
            });
        }
        else
        {
            // broadcast replies return immediately
            SP_LOG_WARN("Write holding reg reply fail");
            net_result res;
            res.setValue(NET_RES_WRITE_TIMEOUT, _lastRegAddr);
            emit result(res);
            reply->deleteLater();
            handleNextData(false);
        }
    }
    else
    {
        SP_LOG_ERROR((tr("Write holding reg error: ") + _modbusDevice->errorString()));
        net_result res;
        res.setValue(NET_RES_WRITE_TIMEOUT, _lastRegAddr);
        emit result(res);
        handleNextData(false);
    }

}


void net_Modbus::handleWriteData(int v_)
{
    QByteArray data;
    int registerIndex = v_;
    int k = 0;
    for(int i = 0; i < _writeDataList.count(); i++)
    {
        data = _writeDataList[i];
        SP_LOG_DEBUG(tr("Send data: ") + data.toHex());
        for (; k < _fixDataLen; k++)
        {
            if(k < data.size() - 1)
                _writeData[registerIndex + k] = data[k];
            else if(k == 9)
            {
                _writeData[registerIndex + k] = 3;
                registerIndex += 10;
                k = 0;
                break;
            }
            else
                _writeData[registerIndex + k] = 0;
        }
    }
    _writeDataList.clear();
}


void net_Modbus::init(const net_parameter &)
{

}

void net_Modbus::execute(const net_parameter & p)
{
    int caller_key = p.callerKey();
    switch (p.action())
    {
    case NET_ACTIONS::RECONNECT:
        if(_modbusDevice)
        {
            _netList.clear();
            _modbusDevice->disconnectDevice();
            _connectedTimer->start();
        }
        break;
    case NET_ACTIONS::GET_DEV_STATUS:
        if(_netList.isEmpty() || caller_key == DIRECT_EXEC)
        {
            _lastAction = p.action();
            readHoldingRegister(STATUS_REG,1);
            if(caller_key != DIRECT_EXEC)
                _netList.append(p);
        }
        else
            _netList.append(p);
        break;
    case NET_ACTIONS::GET_DEV_SN:
        break;
    case NET_ACTIONS::GET_DEV_TYPE:
        break;
    case NET_ACTIONS::GET_DEV_NAME:
        break;
    case NET_ACTIONS::GET_DEV_IP:
        break;
    case NET_ACTIONS::GET_DEV_MASK:
        break;
    case NET_ACTIONS::GET_DEV_GATEWAY:
        break;
    case NET_ACTIONS::GET_DEV_MAC:
        break;
    case NET_ACTIONS::GET_HWD_VER:
        break;
    case NET_ACTIONS::GET_FIRM_VER:
        if(_netList.isEmpty() || caller_key == DIRECT_EXEC)
        {
            _lastAction = p.action();
            readHoldingRegister(DEV_FIRM_REG,2);
            if(caller_key != DIRECT_EXEC)
                _netList.append(p);
        }
        else
            _netList.append(p);
        break;
    case NET_ACTIONS::GET_APP_VER:
        break;
    case NET_ACTIONS::DOWN_CTL:
        break;
    case NET_ACTIONS::DOWN_SIZE:
        break;
    case NET_ACTIONS:: DOWN_OFFSET:
        break;
    case NET_ACTIONS::PACK_SIZE:
        break;
    case NET_ACTIONS::WRITE_RESULT:
        if(_netList.isEmpty() || caller_key == DIRECT_EXEC)
        {
            _lastAction = p.action();
            QByteArray data;
            int algoRes;
            p.getValue(NET_PARAS::ALGO_RESULT, algoRes);
            data.append(0x90);
            data.append(static_cast<uint8_t>(algoRes));
            writeHoldingRegister(RESULT_REG,data);
            if(caller_key != DIRECT_EXEC)
                _netList.append(p);
            SP_LOG_INFO(_label + " 发送算法结果");
        }
        else
            _netList.append(p);
        break;
    case NET_ACTIONS::WRITE_HEARTBEAT:
        if(_netList.isEmpty() || caller_key == DIRECT_EXEC)
        {
            _lastAction = p.action();
            QByteArray data;
            p.getValue(NET_PARAS::STATUS_MSG,data);
            QList<quint16> vals;
            vals.append(data[0]);
            vals.append(data[1]);
            vals.append(data[2]);
            modbus_write_coils(HEARTBEAT_REG,3,vals);
            if(caller_key != DIRECT_EXEC)
                _netList.append(p);
        }
        else
            _netList.append(p);
        break;
    case NET_ACTIONS::WRITE_ALARM:
        if(_netList.isEmpty() || caller_key == DIRECT_EXEC)
        {
            _lastAction = p.action();
            QByteArray data;
            p.getValue(NET_PARAS::ALARM_MSG,data);
            QList<quint16> vals;
            for(int i = 0; i < 8; i++)
            {
                quint16 v = (data[0] & (1 << i)) >> i;
                vals.append(v);
            }
            modbus_write_coils(ALARM_REG,8,vals);
            if(caller_key != DIRECT_EXEC)
                _netList.append(p);
        }
        else
            _netList.append(p);
        break;
    case NET_ACTIONS::READ_CMD:
        if(_netList.isEmpty() || caller_key == DIRECT_EXEC)
        {
            _lastAction = p.action();
            readHoldingRegister(CMD_REG,1);
            if(caller_key != DIRECT_EXEC)
                _netList.append(p);
        }
        else
            _netList.append(p);
        break;
    case NET_ACTIONS::WRITE_CMD:
        if(_netList.isEmpty() || caller_key == DIRECT_EXEC)
        {
            _lastAction = p.action();
            QByteArray data;
            RESET_TYPE rt;
            p.getValue(NET_PARAS::RESET_RESULT, rt);
            if(rt == RESET_TYPE::RESET_CAMERA)
            {
                data.append(0xb0);
                data.append(QChar(0));
            }
            else
            {
                data.append(0xf0);
                data.append(1);
            }
            writeHoldingRegister(CMD_REG,data);
            if(caller_key != DIRECT_EXEC)
                _netList.append(p);
            SP_LOG_INFO(_label + " 写PLC命令");
        }
        else
            _netList.append(p);
        break;
    case NET_ACTIONS::READ_TRIG:
        if(_netList.isEmpty() || caller_key == DIRECT_EXEC)
        {
            _lastAction = p.action();
            readHoldingRegister(TRIG_REG,2);
            if(caller_key != DIRECT_EXEC)
                _netList.append(p);
            SP_LOG_INFO("读前PLC节拍计数");
        }
        else
            _netList.append(p);
        break;
    case NET_ACTIONS::READ_FEED_MSG:
        if(_netList.isEmpty() || caller_key == DIRECT_EXEC)
        {
            _lastAction = p.action();
            readHoldingRegister(FEED_MSG_REG,24);
            if(caller_key != DIRECT_EXEC)
                _netList.append(p);
        }
        else
            _netList.append(p);
        break;
    case NET_ACTIONS::OPEN_AM_LIGHT:
        if(_netList.isEmpty() || caller_key == DIRECT_EXEC)
        {
            SP_LOG_INFO("打开背光");
            _lastAction = p.action();
            QList<quint16> vals;
            vals.append(1);
            modbus_write_coils(AM_LIGHT_REG,1,vals);
            if(caller_key != DIRECT_EXEC)
                _netList.append(p);
        }
        else
            _netList.append(p);
        break;
    case NET_ACTIONS::CLOSE_AM_LIGHT:
        if(_netList.isEmpty() || caller_key == DIRECT_EXEC)
        {
            _lastAction = p.action();
            QList<quint16> vals;
            vals.append(0);
            modbus_write_coils(AM_LIGHT_REG,1,vals);
            if(caller_key != DIRECT_EXEC)
                _netList.append(p);
        }
        else
            _netList.append(p);
        break;
    case NET_ACTIONS::OPEN_AC_LIGHT:
        if(_netList.isEmpty() || caller_key == DIRECT_EXEC)
        {
            SP_LOG_INFO("打开正光");
            _lastAction = p.action();
            QList<quint16> vals;
            vals.append(1);
            modbus_write_coils(AC_LIGHT_REG,1,vals);
            if(caller_key != DIRECT_EXEC)
                _netList.append(p);
        }
        else
            _netList.append(p);
        break;
    case NET_ACTIONS::CLOSE_AC_LIGHT:
        if(_netList.isEmpty() || caller_key == DIRECT_EXEC)
        {
            _lastAction = p.action();
            QList<quint16> vals;
            vals.append(0);
            modbus_write_coils(AC_LIGHT_REG,1,vals);
            if(caller_key != DIRECT_EXEC)
                _netList.append(p);
        }
        else
            _netList.append(p);
        break;
    case NET_ACTIONS::SET_EXP_MODE_STAT:
        if(_netList.isEmpty() || caller_key == DIRECT_EXEC)
        {
            _lastAction = p.action();
            QByteArray data;
            p.getValue(NET_PARAS::EXP_MODE_STAT,data);
            if(data.length() == 3)
            {
                QList<quint16> vals;
                vals.append(data[0]);
                vals.append(data[1]);
                vals.append(data[2]);
                modbus_write_coils(EXP_MODE_STAT_REG,3,vals);
                if(caller_key != DIRECT_EXEC)
                    _netList.append(p);
            }
        }
        else
            _netList.append(p);
        break;
    case NET_ACTIONS::RESET_FINISH:
        if(_netList.isEmpty() || caller_key == DIRECT_EXEC)
        {
            _lastAction = p.action();
            QList<quint16> vals;
            vals.append(0);
            modbus_write_coils(RESET_REG,1,vals);
            if(caller_key != DIRECT_EXEC)
                _netList.append(p);
        }
        else
            _netList.append(p);
        break;
    case NET_ACTIONS::WRITE_BLINDGRAB_PARAM:
        if(_netList.isEmpty() || caller_key == DIRECT_EXEC)
        {
            _lastAction = p.action();
            QByteArray data;
            p.getValue(NET_PARAS::BLINDGRAB_DATA, data);
            // Parse TLV block data and write block by block
            _blindGrabWriteBuf = data;
            _blindGrabWriteBlockIdx = 0;
            // Write first block from TLV
            if (_blindGrabWriteBuf.size() >= 4) {
                uint16_t addr = (static_cast<uint8_t>(_blindGrabWriteBuf[0]) << 8) |
                                 static_cast<uint8_t>(_blindGrabWriteBuf[1]);
                uint16_t len  = (static_cast<uint8_t>(_blindGrabWriteBuf[2]) << 8) |
                                 static_cast<uint8_t>(_blindGrabWriteBuf[3]);
                QByteArray blockData = _blindGrabWriteBuf.mid(4, len);
                writeHoldingRegister(addr, blockData);
            }
            if(caller_key != DIRECT_EXEC)
                _netList.append(p);
            SP_LOG_INFO("写盲抓参数");
        }
        else
            _netList.append(p);
        break;
    case NET_ACTIONS::READ_BLINDGRAB_READY:
        if(_netList.isEmpty() || caller_key == DIRECT_EXEC)
        {
            _lastAction = p.action();
            readHoldingRegister(BLINDGRAB_READY_REG, 1);
            if(caller_key != DIRECT_EXEC)
                _netList.append(p);
            SP_LOG_DEBUG("读盲抓就绪");
        }
        else
            _netList.append(p);
        break;
    case NET_ACTIONS::READ_BLINDGRAB_PARAM:
        if(_netList.isEmpty() || caller_key == DIRECT_EXEC)
        {
            _lastAction = p.action();
            // Read register blocks per TLV layout, starting with block 0
            _blindGrabParamBuf.clear();
            _blindGrabBlockIdx = 0;
            readHoldingRegister(BLINDGRAB_REG_BLOCKS[0].addr,
                                BLINDGRAB_REG_BLOCKS[0].regCount);
            if(caller_key != DIRECT_EXEC)
                _netList.append(p);
        }
        else
            _netList.append(p);
        break;
    case NET_ACTIONS::READ_BLINDGRAB_PRODUCT_TYPE:
        if(_netList.isEmpty() || caller_key == DIRECT_EXEC)
        {
            _lastAction = p.action();
            readHoldingRegister(BLINDGRAB_PRODUCT_TYPE_REG, 8);
            if(caller_key != DIRECT_EXEC)
                _netList.append(p);
        }
        else
            _netList.append(p);
        break;
    case NET_ACTIONS::WRITE_BLINDGRAB_PRODUCT_TYPE:
        if(_netList.isEmpty() || caller_key == DIRECT_EXEC)
        {
            _lastAction = p.action();
            QByteArray data;
            p.getValue(NET_PARAS::BLINDGRAB_DATA, data);
            writeHoldingRegister(BLINDGRAB_PRODUCT_TYPE_REG, data);
            if(caller_key != DIRECT_EXEC)
                _netList.append(p);
            SP_LOG_INFO("写盲抓产品类型");
        }
        else
            _netList.append(p);
        break;
    case NET_ACTIONS::READ_BLINDGRAB_STATUS:
        if(_netList.isEmpty() || caller_key == DIRECT_EXEC)
        {
            _lastAction = p.action();
            readHoldingRegister(BLINDGRAB_STATUS_REG, 1);
            if(caller_key != DIRECT_EXEC)
                _netList.append(p);
        }
        else
            _netList.append(p);
        break;
    default:
        break;
    }
}

void net_Modbus::handleNextData(bool isSuccess_)
{
    //handle next modbus data
    if(!_netList.isEmpty())
        _netList.removeFirst();
    if(!_netList.isEmpty())
    {
        net_parameter p = _netList.first();
        p.setCallerKey(DIRECT_EXEC);
        execute(p);
    }
}


bool net_Modbus::modbus_read_coils(quint16 readStartAddr, quint16 readNum)
{
    _lastRegAddr = readStartAddr;
    if(_modbusDevice->state() != QModbusDevice::ConnectedState)
        return false;
    QModbusDataUnit data(QModbusDataUnit::Coils, readStartAddr, readNum);

    auto reply = _modbusDevice->sendReadRequest(data, _slaveID);
    if (nullptr == reply)
    {
        SP_LOG_WARN("发送读线圈失败: " + _modbusDevice->errorString());
        net_result res;
        res.setValue(NET_RES_READ_TIMEOUT, _lastRegAddr);
        emit result(res);
        handleNextData(false);
    }
    else
    {
        if (!reply->isFinished())
        {
            connect(reply, &QModbusReply::finished, this, &net_Modbus::reply_ReadCoils);
        }
        else
        {
            SP_LOG_WARN("read coil reply error...");
            net_result res;
            res.setValue(NET_RES_READ_TIMEOUT, _lastRegAddr);
            emit result(res);
            delete reply;
            handleNextData(false);
        }
    }
}

void net_Modbus::reply_ReadCoils()
{
    bool sucs = false;
    net_result res;
    QModbusReply *reply = qobject_cast<QModbusReply *>(sender());
    if (!reply){
        SP_LOG_WARN("read coil reply is null");
        //handle next modbus data
        handleNextData();
        emit connectState(false);
        return ;
    }
    if (reply->error() == QModbusDevice::NoError)
    {
        sucs = true;
        const QModbusDataUnit unit = reply->result();
        switch (unit.startAddress()) {
        case REG_ADDR::CMD_REG:
        {
            if(unit.values().count() == 8)
            {
                quint16 val = 0;//
                for(int i = 0; i < unit.values().count(); i++)
                    val |= (unit.value(i) << i);
                res.setValue(NET_RESULTS::NET_RES_CMD, val);
                emit result(res);
            }
            break;
        }
        default:
            break;
        }
    }
    else if (reply->error() == QModbusDevice::ProtocolError)
    {
        SP_LOG_ERROR(tr("Read coil response Protocol error: %1 (Mobus exception: 0x%2)").arg(reply->errorString()).arg(reply->rawResult().exceptionCode(), -1, 16));
        res.setValue(NET_RES_READ_TIMEOUT,_lastRegAddr);
        emit result(res);
    }
    else
    {
        SP_LOG_ERROR(tr("Read coil response error: %1 (code: 0x%2)").arg(reply->errorString()).arg(reply->error(), -1, 16));
        res.setValue(NET_RES_READ_TIMEOUT,_lastRegAddr);
        emit result(res);
    }
    reply->deleteLater(); // delete the reply
    //handle next modbus data
    handleNextData(sucs);
}

bool net_Modbus::modbus_write_coils(quint16 writeStartAddr, quint16 writeNum, QList<quint16> writeValue)
{
    _lastRegAddr = writeStartAddr;
    QModbusDataUnit writeData(QModbusDataUnit::Coils, writeStartAddr, writeNum);
    for (int i = 0; i < writeData.valueCount(); i++)
    {
        writeData.setValue(i, writeValue[i]);
    }

    if (auto *reply = _modbusDevice->sendWriteRequest(writeData,_slaveID))
    {
        if (!reply->isFinished())
        {
            connect(reply, &QModbusReply::finished, this, [this, reply]()
            {
                bool sucs = false;
                net_result res;
                if (reply->error() == QModbusDevice::ProtocolError)
                {
                    SP_LOG_ERROR(tr("Write coil response error: %1 (Mobus exception: 0x%2)").arg(reply->errorString()).arg(reply->rawResult().exceptionCode(), -1, 16));
                    res.setValue(NET_RES_WRITE_TIMEOUT,_lastRegAddr);
                    emit result(res);
                }
                else if (reply->error() != QModbusDevice::NoError)
                {
                    SP_LOG_ERROR(tr("Write coil response error: %1 (code: 0x%2)").arg(reply->errorString()).arg(reply->error(), -1, 16));
                    res.setValue(NET_RES_WRITE_TIMEOUT,_lastRegAddr);
                    emit result(res);
                }
                else
                {
                    if(_lastAction == NET_ACTIONS::WRITE_ALARM)
                        res.setValue(NET_RESULTS::NET_RES_ALARM, _lastRegAddr);
                    else if(_lastAction == NET_ACTIONS::WRITE_HEARTBEAT)
                        res.setValue(NET_RESULTS::NET_RES_HEARTBEAT, _lastRegAddr);
                    else if(_lastAction == NET_ACTIONS::OPEN_AM_LIGHT)
                        res.setValue(NET_RESULTS::NET_RES_OPEN_AM_LIGHT, _lastRegAddr);
                    else if(_lastAction == NET_ACTIONS::CLOSE_AM_LIGHT)
                        res.setValue(NET_RESULTS::NET_RES_CLOSE_AM_LIGHT, _lastRegAddr);
                    else if(_lastAction == NET_ACTIONS::OPEN_AC_LIGHT)
                        res.setValue(NET_RESULTS::NET_RES_OPEN_AC_LIGHT, _lastRegAddr);
                    else if(_lastAction == NET_ACTIONS::CLOSE_AC_LIGHT)
                        res.setValue(NET_RESULTS::NET_RES_CLOSE_AC_LIGHT, _lastRegAddr);
                    else if(_lastAction == NET_ACTIONS::RESET_FINISH)
                        res.setValue(NET_RESULTS::NET_RES_RESET_FINISH, _lastRegAddr);
                    emit result(res);
                    sucs = true;
                }
                reply->deleteLater();
                //handle next modbus data
                handleNextData(sucs);
            });
        }
        else
        {
            // broadcast replies return immediately
            SP_LOG_WARN("net writet coil reply error");
            net_result res;
            res.setValue(NET_RES_WRITE_TIMEOUT, _lastRegAddr);
            emit result(res);
            reply->deleteLater();
            handleNextData(false);
        }
    }
    else
    {
        SP_LOG_ERROR((tr("Write coil error: ") + _modbusDevice->errorString()));
        net_result res;
        res.setValue(NET_RES_WRITE_TIMEOUT, _lastRegAddr);
        emit result(res);
        handleNextData(false);
    }
    return true;
}



