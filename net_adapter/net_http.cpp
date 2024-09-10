/**************************************************************************
**
** Copyright (C) 2023 Wuxi Speedpro Ltd.
** Contact: http://www.speedpro.cn/
**
** This file (net_udp.cpp) is part of the Speedpro Venus project.
**
**************************************************************************/
#include "net_http.h"
using namespace Speedpro::Venus::Adapter;

net_http::net_http()
{

}

net_http::~net_http()
{
    if(_netMang)
        delete _netMang;
}


void net_http::init(const net_parameter &)
{

}


void net_http::initObject()
{
    _grafana_url = QString("http://%1:%2/singleupload").arg(SP_GRAINBUDS_GRAFANA_IP).arg(SP_GRAINBUDS_GRAFANA_PORT);
    _netMang = new QNetworkAccessManager();
    connect(_netMang,&QNetworkAccessManager::finished,this,&net_http::replyFinished);
    _initFinish = true;
    _reTryTime = new QTimer();
    _reTryTime->setInterval(5000);
    connect(_reTryTime,&QTimer::timeout,this,&net_http::handleTimeOut);
    if(!_netList.isEmpty())
        postData(_grafana_url,_netList.first());
}

void net_http::getHtml(QString url)
{
    _netMang->get(QNetworkRequest(QUrl(url)));
}

void net_http::postData(QString url, QByteArray data)
{
    QNetworkRequest request;
    request.setUrl(QUrl(url));
    request.setHeader(QNetworkRequest::ContentTypeHeader,"application/json");
    _netMang->post(request,data);
}

void net_http::execute(const net_parameter & p)
{
    switch (p.action())
    {
    case NET_ACTIONS::UPLOAD_HTTP_DATA:
    {
        QByteArray data;
        p.getValue(NET_PARAS::HTTP_DATA, data);
        if(_initFinish && _netList.isEmpty())
        {
//            SP_LOG_INFO(data);
            postData(_grafana_url,data);
            _netList.append(data);
        }
        else
            _netList.append(data);
        break;
    }
    case NET_ACTIONS::RESET_HTTP_SERVER_MSG:
        _grafana_url = QString("http://%1:%2/singleupload").arg(SP_GRAINBUDS_GRAFANA_IP).arg(SP_GRAINBUDS_GRAFANA_PORT);
        break;
    default:
        break;
    }
}

void net_http::replyFinished(QNetworkReply *reply)
{
    if (reply->error() != QNetworkReply::NoError)
    {
        QVariant statusCodeV = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute);
        SP_LOG_ERROR(QString("request protobuf Http found error ....code: %1 %2").arg(QString::number(statusCodeV.toInt())).arg(QString::number((int)reply->error())));
        SP_LOG_ERROR(qPrintable(reply->errorString()));
        _reTryTime->start();//重发，直到消息发送成功
    }
    else
    {
        _reTryTime->stop();
        if(!_netList.isEmpty())
        {
            _netList.removeFirst();
            if(!_netList.isEmpty())
                postData(_grafana_url,_netList.first());
        }
    }
}


void net_http::handleTimeOut()
{
    if(!_netList.isEmpty())
        postData(_grafana_url,_netList.first());
}
