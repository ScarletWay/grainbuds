/**************************************************************************
**
** Copyright (C) 2023 Wuxi Speedpro Ltd.
** Contact: http://www.speedpro.cn/
**
** This file (net_udp.h) is part of the Speedpro Venus project.
**
**************************************************************************/
#ifndef NET_UDP_H
#define NET_UDP_H


#include <QNetworkInterface>
#include <QUdpSocket>
#include <QTimer>
#include <net_adapter/net_adapter.h>
#include <net_adapter/net_parameter.h>

namespace Speedpro { namespace Venus { namespace Adapter {
class net_udp : public net_adapter
{
    Q_OBJECT

public:
    explicit net_udp();
    void getFirmVer(PLC_TYPE);
    ~net_udp();

public slots:
    void init();
    void init(const net_parameter &);
    void initObject();
    void execute(const net_parameter &);

private slots:
    void getDevType();
    void newUdpData();

private:
    QUdpSocket * m_pUdpServer = nullptr;
    QTimer * _timer = nullptr;
    QString _localIp;
};
} } }
#endif // NET_UDP_H
