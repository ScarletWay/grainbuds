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

net_Modbus::~net_Modbus()
{
    _modbusDevice->disconnect();
    delete _modbusDevice;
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
//    _modbusDevice->setConnectionParameter(QModbusDevice::NetworkPortParameter, SP_GRAINBUDS_PLC_PORT);
    _modbusDevice->setConnectionParameter(QModbusDevice::NetworkPortParameter, SP_GRAINBUDS_PLC_PORT);
    SP_LOG_INFO(QString::number(SP_GRAINBUDS_PLC_PORT));
//    _modbusDevice->setConnectionParameter(QModbusDevice::NetworkAddressParameter, SP_GRAINBUDS_PLC_IP);
    _modbusDevice->setConnectionParameter(QModbusDevice::NetworkAddressParameter, SP_GRAINBUDS_PLC_IP);
    SP_LOG_INFO(SP_GRAINBUDS_PLC_IP);
    _modbusDevice->setTimeout(_replyOutTime);
    _modbusDevice->setNumberOfRetries(0);
    connect(_modbusDevice,&QModbusClient::stateChanged,this,&net_Modbus::onStateChanged);
}

void net_Modbus::connectToServer()
{
    _modbusDevice->connectDevice();
    SP_LOG_INFO("connecting to server" + SP_GRAINBUDS_PLC_IP);
}

void net_Modbus::onStateChanged(int state)
{
    switch (state) {
    case QModbusDevice::UnconnectedState:
        SP_LOG_WARN("unconnect to plc");
        _isConnected = false;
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
    //    SP_LOG_INFO("start handle modbus");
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

bool net_Modbus::findStartWriteRegister()
{
    // _isWriteData = true;
    return _isWriteData;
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
            emit connectState(false);
            delete reply;
        }
    }
    else
    {
        SP_LOG_WARN("Read holding error");
        emit connectState(false);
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
        switch (unit.startAddress()) {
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
        case REG_ADDR::FRONT_CMD_REG:
        {
            quint16 val = unit.value(0);
            SP_LOG_DEBUG("cmd val is:0x" + QString::number(val,16));
            res.setValue(NET_RESULTS::NET_RES_FRONT_CMD, val);
            emit result(res);
            break;
        }
        case REG_ADDR::FRONT_TRIG_REG:
        {
            uint32_t val = unit.value(0) << 16 |unit.value(1);
            res.setValue(NET_RESULTS::NET_RES_FRONT_TRIG, val);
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
        case REG_ADDR::BOW_MSG_REG:
        {
            QByteArray arr;
            for(uint16_t i = 0; i< unit.valueCount(); i++)
            {
                arr.append((unit.value(i) & 0xFF00) >> 8);
                arr.append(unit.value(i) & 0xFF);
            }
            res.setValue(NET_RESULTS::NET_RES_READ_BOW_MSG, arr);
            emit result(res);
            break;
        }
        case REG_ADDR::BLINDGRAB_READY_REG:
        {
            quint16 val = unit.value(0);
            res.setValue(NET_RESULTS::NET_RES_FRONT_CMD, val);
            emit result(res);
            break;
        }
        case REG_ADDR::BLINDGRAB_PARAM_REG:
        {
            QByteArray arr;
            for(uint16_t i = 0; i < unit.valueCount(); i++)
            {
                arr.append((unit.value(i) & 0xFF00) >> 8);
                arr.append(unit.value(i) & 0xFF);
            }
            res.setValue(NET_RESULTS::NET_RES_READ_FEED_MSG, arr);
            emit result(res);
            break;
        }
        default:
            break;
        }
    }
    else if (reply->error() == QModbusDevice::ProtocolError)
    {
        SP_LOG_ERROR(tr("Read holding response error: %1 (Mobus exception: 0x%2)").arg(reply->errorString()).arg(reply->rawResult().exceptionCode(), -1, 16));
        res.setValue(NET_RES_READ_TIMEOUT,_lastRegAddr);
        emit result(res);
    }
    else
    {
        SP_LOG_ERROR(tr("Read holding response error: %1 (code: 0x%2)").arg(reply->errorString()).arg(reply->error(), -1, 16));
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
                    emit result(res);
                }
                else if (reply->error() != QModbusDevice::NoError)
                {
                    SP_LOG_ERROR(tr("Write holding response error: %1 (code: 0x%2)").arg(reply->errorString()).arg(reply->error(), -1, 16));
                    res.setValue(NET_RES_WRITE_TIMEOUT,_lastRegAddr);
                    emit result(res);
                }
                else
                {
                    sucs = true;
                    QModbusDataUnit unit = reply->result();
                    uint16_t val = unit.value(0);
                    if(_lastRegAddr == FRONT_RESULT_REG)
                        res.setValue(NET_RESULTS::NET_RES_FORNT_RESULT, val);
                    else if(_lastRegAddr == FRONT_CMD_REG)
                        res.setValue(NET_RESULTS::NET_RES_FRONT_CMD,val);
                    else if(_lastRegAddr == FRONT_STATUS_REG)
                        res.setValue(NET_RESULTS::NET_RES_FRONT_STATUS,val);
                    else if(_lastRegAddr == BOW_MSG_REG)
                        res.setValue(NET_RESULTS::NET_RES_CLEAR_BOW_MSG,val);
                    emit result(res);
                    //                    SP_LOG_INFO("write holding register success");
                }
                reply->deleteLater();
                //handle next modbus data
                handleNextData(sucs);
            });
        }
        else
        {
            // broadcast replies return immediately
            SP_LOG_WARN("writet holding reg reply fail");
            reply->deleteLater();
            emit connectState(false);
        }
    }
    else
    {
        emit connectState(false);
        SP_LOG_ERROR((tr("Write holding reg error: ") + _modbusDevice->errorString()));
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
    case NET_ACTIONS::PLC_FINDED:
        if(_modbusDevice)
        {
            uint16_t addr;
            p.getValue(NET_PARAS::SLAVE_ADDR, addr);
            _slaveID = addr;
            _netList.clear();

            disconnect(_modbusDevice,&QModbusClient::stateChanged,this,&net_Modbus::onStateChanged);
            _modbusDevice = new QModbusTcpClient;
            _modbusDevice->setConnectionParameter(QModbusDevice::NetworkPortParameter, SP_GRAINBUDS_PLC_PORT);
            _modbusDevice->setConnectionParameter(QModbusDevice::NetworkAddressParameter, SP_GRAINBUDS_PLC_IP);
            _modbusDevice->setTimeout(_replyOutTime);
            _modbusDevice->setNumberOfRetries(1);
            connect(_modbusDevice,&QModbusClient::stateChanged,this,&net_Modbus::onStateChanged);
            _connectedTimer->start();
            _netList.clear();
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
        //        SP_LOG_INFO("MODBUS ACTION read stat regsist");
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
    case NET_ACTIONS::FORNT_RESULT:
        if(_netList.isEmpty() || caller_key == DIRECT_EXEC)
        {
            _lastAction = p.action();
            QByteArray data;
            int algoRes;
            p.getValue(NET_PARAS::ALGO_RESULT, algoRes);
            data.append(0x90);
            data.append(static_cast<uint8_t>(algoRes));
            writeHoldingRegister(FRONT_RESULT_REG,data);
            if(caller_key != DIRECT_EXEC)
                _netList.append(p);
            SP_LOG_INFO("发送算法结果");
        }
        else
            _netList.append(p);
        break;
    case NET_ACTIONS::FRONT_STATUS:
        if(_netList.isEmpty() || caller_key == DIRECT_EXEC)
        {
            _lastAction = p.action();
            QByteArray data;
            p.getValue(NET_PARAS::STATUS_MSG,data);
            QList<quint16> vals;
            vals.append(data[0]);
            vals.append(data[1]);
            vals.append(data[2]);
            modbus_write_coils(FRONT_STATUS_REG,3,vals);
            if(caller_key != DIRECT_EXEC)
                _netList.append(p);
        }
        else
            _netList.append(p);
        break;
    case NET_ACTIONS::FRONT_ALARM:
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
            modbus_write_coils(FRONT_ALARM_REG,8,vals);
            if(caller_key != DIRECT_EXEC)
                _netList.append(p);
        }
        else
            _netList.append(p);
        break;
    case NET_ACTIONS::READ_FRONT_CMD:
        if(_netList.isEmpty() || caller_key == DIRECT_EXEC)
        {
            _lastAction = p.action();
            readHoldingRegister(FRONT_CMD_REG,1);
            //            modbus_read_coils(FRONT_CMD_REG,8);
            if(caller_key != DIRECT_EXEC)
                _netList.append(p);
            SP_LOG_DEBUG("读前道相机命令");
        }
        else
            _netList.append(p);
        break;
    case NET_ACTIONS::WRITE_FRONT_CMD:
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
            writeHoldingRegister(FRONT_CMD_REG,data);
            if(caller_key != DIRECT_EXEC)
                _netList.append(p);
            SP_LOG_INFO("写前道相机命令");
        }
        else
            _netList.append(p);
        break;
    case NET_ACTIONS::FRONT_TRIG:
        if(_netList.isEmpty() || caller_key == DIRECT_EXEC)
        {
            _lastAction = p.action();
            readHoldingRegister(FRONT_TRIG_REG,2);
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
    case NET_ACTIONS::READ_BOW_MSG:
        if(_netList.isEmpty() || caller_key == DIRECT_EXEC)
        {
            _lastAction = p.action();
            readHoldingRegister(BOW_MSG_REG,2);
            if(caller_key != DIRECT_EXEC)
                _netList.append(p);
        }
        else
            _netList.append(p);
        break;
    case NET_ACTIONS::CLEAR_BOW_MSG:
        if(_netList.isEmpty() || caller_key == DIRECT_EXEC)
        {
            _lastAction = p.action();
            QByteArray data;
            data.append(QChar(0));
            data.append(QChar(0));
            data.append(QChar(0));
            data.append(QChar(0));
            writeHoldingRegister(BOW_MSG_REG,data);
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
            writeHoldingRegister(BLINDGRAB_PARAM_REG, data);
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
            readHoldingRegister(BLINDGRAB_PARAM_REG, 4);
            if(caller_key != DIRECT_EXEC)
                _netList.append(p);
            SP_LOG_DEBUG("读盲抓参数");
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
    if(isSuccess_ && !_netList.isEmpty())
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
        emit connectState(false);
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
            //broadcast replies return immediately
            delete reply;
            emit connectState(false);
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
        case REG_ADDR::FRONT_CMD_REG:
        {
            if(unit.values().count() == 8)
            {
                quint16 val = 0;//
                for(int i = 0; i < unit.values().count(); i++)
                    val |= (unit.value(i) << i);
                res.setValue(NET_RESULTS::NET_RES_FRONT_CMD, val);
                //            SP_LOG_INFO("val in read cmd:0x" + QString::number(val,16));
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
                    if(_lastAction == NET_ACTIONS::FRONT_ALARM)
                        res.setValue(NET_RESULTS::NET_RES_FRONT_ALARM, _lastRegAddr);
                    else if(_lastAction == NET_ACTIONS::FRONT_STATUS)
                        res.setValue(NET_RESULTS::NET_RES_FRONT_STATUS, _lastRegAddr);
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
            reply->deleteLater();
            //handle next modbus data
            //handleNextData();
            emit connectState(false);
        }
    }
    else
    {
        emit connectState(false);
        SP_LOG_ERROR((tr("Write coil error: ") + _modbusDevice->errorString()));
        //handleNextData();
    }
    return true;
}



