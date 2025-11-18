/**************************************************************************
**
** Copyright (C) 2023 Wuxi Speedpro Ltd.
** Contact: http://www.speedpro.cn/
**
** This file (net_udp.cpp) is part of the Speedpro Venus project.
**
**************************************************************************/
#include "net_udp.h"
using namespace Speedpro::Venus::Adapter;

net_udp::net_udp()
{

}

net_udp::~net_udp()
{

}

void net_udp::init()
{}

void net_udp::init(const net_parameter &)
{

}

void net_udp::initObject()
{
    QString ip;
    foreach (QNetworkInterface netInterface, QNetworkInterface::allInterfaces())
    {
        QList<QNetworkAddressEntry> entryList = netInterface.addressEntries();
        //遍历每一个IP地址(每个包含一个IP地址，一个子网掩码和一个广播地址)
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
            if(l[0] == "192" && l[1] =="168")//ip for data(plc)
#else
            if(l[0] == "192" && l[1] =="168" && QString(l[2]).length() < 3)//ip for data(plc)
#endif
            {
                _localIp = ip;

                SP_LOG_INFO("local ip is:" + ip);
            }
            else
            {
                SP_LOG_INFO("ip is :" + ip);
                ip.clear();
            }
        }
    }

    m_pUdpServer = new QUdpSocket();
    m_pUdpServer->bind(QHostAddress(_localIp));
    connect(m_pUdpServer, &QUdpSocket::readyRead, this, &net_udp::newUdpData);

    _timer = new QTimer();
    connect(_timer,&QTimer::timeout,this,&net_udp::getDevType);
    _timer->setInterval(500);
}

void net_udp::getDevType()
{
    if(!_localIp.isEmpty())
    {
        QByteArray sendData;
        //事物处理标识(包序)
        sendData.append(QChar(0));
        sendData.append(0x01);
        //协议标识(modbus－－00 00)
        sendData.append(QChar(0));
        sendData.append(QChar(0));
        //长度
        sendData.append(QChar(0));
        sendData.append(QChar(6));
        //设备地址，链条机是１，所有设备是0
        sendData.append(QChar(0));
        //功能码
        sendData.append(0x03);
        //寄存器起始地址，高位在前
        sendData.append(0x9C);
        sendData.append(0x60);
        //寄存器数量,高位在前
        sendData.append(QChar(0));
        sendData.append(0x01);
        qint64 sendSize = m_pUdpServer->writeDatagram(sendData,QHostAddress::Broadcast,777);
        if(sendSize < 0)
            SP_LOG_ERROR("udp查询IP失败");
    }
}

void net_udp::getFirmVer(PLC_TYPE type_)
{
    QByteArray sendData;
    //事物处理标识(包序)
    sendData.append(QChar(0));
    sendData.append(0x01);
    //协议标识(modbus－－00 00)
    sendData.append(QChar(0));
    sendData.append(QChar(0));
    //长度
    sendData.append(QChar(0));
    sendData.append(QChar(6));
    //设备地址
    sendData.append(static_cast<QChar>(type_));
    //功能码
    sendData.append(0x03);
    //寄存器起始地址，高位在前
    sendData.append(0x9C);
    sendData.append(0x7D);
    //寄存器数量,高位在前
    sendData.append(QChar(0));
    sendData.append(0x02);
    qint64 sendSize = m_pUdpServer->writeDatagram(sendData,QHostAddress::Broadcast,777);
    if(sendSize < 0)
        SP_LOG_ERROR("udp查询固件版本失败");
}

void net_udp::newUdpData()
{
    QByteArray recvData;
    QHostAddress host;// = Q_NULLPTR;
    quint16 port;// = Q_NULLPTR;
    recvData.resize(m_pUdpServer->pendingDatagramSize());
    m_pUdpServer->readDatagram(recvData.data(),recvData.size(),&host,&port);
    SP_LOG_DEBUG("recv udp:" + recvData.toHex());
    //data[0]、data[1]包序
    //data[2]和data[3] --protocol 0:modbus
    //data[4]和data[5] --length
    //data[6] --addrd
    //data[7] --func 03
    //data[8] --character num
    //data[9]data[10] --regsister val
    //00 01 00 00 00 05 01 03 02 00 0a
    if(recvData.size() == 11 && recvData[7] == 0x03)
    {
        net_result res;
        res.setValue(NET_RESULTS::NET_RES_DEV_ADDR, (uint16_t)recvData[6]);
        emit result(res);

        net_result res1;
        QMap<PLC_TYPE,QString> itmap;
        itmap.insert((PLC_TYPE)((int)recvData[10]),host.toString());
        res1.setValue(NET_RESULTS::NET_RES_DEV_IP, itmap);
        emit result(res1);
    }
    else if(recvData.size() == 13 && recvData[7] == 0x03)
    {
        net_result res;
        QMap<PLC_TYPE,int> vtmap;
        uint v = 0;
        v =  (static_cast<uint>(recvData[9]) << 24) | (static_cast<uint>(recvData[10]) << 16 & 0xff0000) | (static_cast<uint>(recvData[11]) << 8 & 0xff00) | (static_cast<uint>(recvData[12]) & 0xff) ;
        vtmap.insert(static_cast<PLC_TYPE>((int)recvData[6]),v);
        res.setValue(NET_RESULTS::NET_RES_FIRM_VER, vtmap);
        emit result(res);
    }
}

void net_udp::execute(const net_parameter & p)
{
    switch (p.action())
    {
    case NET_ACTIONS::RESEARCH_IP:
        getDevType();
        break;
    case NET_ACTIONS::PLC_CONNECTED:
        _timer->stop();
        break;
    case NET_ACTIONS::GET_FIRM_VER:
    {
        PLC_TYPE type;
        p.getValue(NET_PARAS::SLAVE_TYPE,type);
        getFirmVer(type);
    }
        break;
    default:
        break;
    }
}
