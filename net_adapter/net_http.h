/**************************************************************************
**
** Copyright (C) 2023 Wuxi Speedpro Ltd.
** Contact: http://www.speedpro.cn/
**
** This file (net_http.h) is part of the Speedpro Venus project.
**
**************************************************************************/
#ifndef NET_HTTP_H
#define NET_HTTP_H

#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <net_adapter/net_adapter.h>
#include <net_adapter/net_parameter.h>

namespace Speedpro { namespace Venus { namespace Adapter {
class net_http : public net_adapter
{
    Q_OBJECT

public:
    explicit net_http();
    ~net_http();
    void getHtml(QString url);
    void postData(QString url, QByteArray data);

public slots:
    void init(const net_parameter &);
    void initObject();
    void execute(const net_parameter &);
    void handleTimeOut();

signals:
    void postRetData(const QByteArray &);
    void postError(int);

private slots:
    void replyFinished(QNetworkReply *reply);

private:
    QList <QByteArray> _netList;
    QNetworkAccessManager * _netMang = nullptr;
    QString _grafana_url;
    bool _initFinish = false;
    QTimer* _reTryTime = nullptr;
};
} } }
#endif // NET_HTTP_H
