/**************************************************************************
**
** Copyright (C) 2019 Wuxi Speedpro Ltd.
** Contact: http://www.speedpro.cn/
**
** This file (dbadapter.cpp) is part of the Speedpro Venus project.
**
**************************************************************************/
#include "dbadapter.h"

using namespace Speedpro::Venus::GrainBuds;

#define UPDATEPLCIPSQL  "UPDATE `fw_plcdevice` SET IP = '%1',Status = %2 WHERE DeviceName = '%3';"
#define WRITECURVERSQL "UPDATE `fw_plcdevice` SET curVer = '%1' WHERE DeviceName = '%2';"
#define WRITEUPDATESTATSQL "UPDATE `fw_plcdevice` SET needUpdate = '%1' WHERE DeviceName = '%2';"
#define GETPLCVER  "SELECT DeviceName,updateVer,curVer FROM `fw_plcdevice` WHERE DeviceName LIKE '%1%';"

DBAdapter::DBAdapter(QObject *parent) : QObject(parent)
{
    qRegisterMetaType<QString>("QString");
}

void DBAdapter::init()
{
    if(_db != nullptr)
    {
        delete _db;
        _db = nullptr;
    }
    _db = new QSqlDatabase(QSqlDatabase::addDatabase("QMYSQL", "conncheck"));
    _db->setHostName("192.168.30.252");
    _db->setPort(3306);
    _db->setDatabaseName("smes");
    _db->setUserName("root");
    _db->setPassword("Diss@421487");
    _db->setConnectOptions("MYSQL_OPT_CONNECT_TIMEOUT=10;CLIENT_IGNORE_SPACE=1;MYSQL_OPT_RECONNECT=1;");

    _db->open();
    if(_db->lastError().isValid())
    {
        SP_LOG_INFO("open host db failed:" + _db->lastError().text());
        isready = false;
        emit initReady(false);
    }
    else
    {
        SP_LOG_INFO("open host db success.");
        isready = true;
        emit initReady(true);
    }
}

void DBAdapter::writeIp(QString devName,QString ip,int status)
{
    if (isready)
    {
        if(_db->isOpen())
        {
            QString sql = QString(UPDATEPLCIPSQL).arg(ip).arg(status).arg(devName);
            QSqlQuery chk = _db->exec(sql);
            if(chk.lastError().isValid())
            {
                SP_LOG_INFO(chk.lastError().text());
            }
        }
        else if(_db->open())
        {
            QString sql = QString(UPDATEPLCIPSQL).arg(ip).arg(status).arg(devName);
            QSqlQuery chk = _db->exec(sql);
            if(chk.lastError().isValid())
            {
                SP_LOG_INFO(chk.lastError().text());
            }
        }
        else
        {
            SP_LOG_INFO("reopen host db failed:" + _db->lastError().text());
        }
    }
    else
    {
        // when not ready, init again
        init();
    }
}

void DBAdapter::updateCurVer(QString devName,int ver)
{
    if (isready)
    {
        if(_db->isOpen())
        {
            QString sql = QString(WRITECURVERSQL).arg(ver).arg(devName);
            QSqlQuery chk = _db->exec(sql);
            if(chk.lastError().isValid())
            {
                SP_LOG_INFO(chk.lastError().text());
            }
        }
        else if(_db->open())
        {
            QString sql = QString(WRITECURVERSQL).arg(ver).arg(devName);
            QSqlQuery chk = _db->exec(sql);
            if(chk.lastError().isValid())
            {
                SP_LOG_INFO(chk.lastError().text());
            }
        }
        else
        {
            SP_LOG_INFO("reopen host db failed:" + _db->lastError().text());
        }
    }
    else
    {
        // when not ready, init again
        init();
    }
}

void DBAdapter::needUpdatePlc(QString devName,int needUpdate)
{
    if (isready)
    {
        if(_db->isOpen())
        {
            QString sql = QString(WRITEUPDATESTATSQL).arg(needUpdate).arg(devName);
            QSqlQuery chk = _db->exec(sql);
            if(chk.lastError().isValid())
            {
                SP_LOG_INFO(chk.lastError().text());
            }
        }
        else if(_db->open())
        {
            QString sql = QString(WRITEUPDATESTATSQL).arg(needUpdate).arg(devName);
            QSqlQuery chk = _db->exec(sql);
            if(chk.lastError().isValid())
            {
                SP_LOG_INFO(chk.lastError().text());
            }
        }
        else
        {
            SP_LOG_INFO("reopen host db failed:" + _db->lastError().text());
        }
    }
    else
    {
        // when not ready, init again
        init();
    }
}

void DBAdapter::handleGetVer(QString devName)
{
    if (isready)
    {
        if(_db->isOpen())
        {
            QString sql = QString(GETPLCVER).arg(devName);
            QSqlQuery chk = _db->exec(sql);
            if(chk.lastError().isValid())
            {
                SP_LOG_INFO(chk.lastError().text());
            }
            else
            {
                QStringList l;
                while (chk.next()) {
                    QString verMsg;
                    QString dn = chk.value("DeviceName").toString();
                    qDebug()<<dn;
                    verMsg = dn;
                    verMsg += "|";
                    int updateVer = chk.value("updateVer").toInt();
                    qDebug()<<updateVer;
                    verMsg += QString::number(updateVer);
                    verMsg += "|";
                    int curVer = chk.value("curVer").toInt();
                    qDebug()<<curVer;
                    verMsg += QString::number(curVer);
                    l.append(verMsg);
                }
                emit sendDevVer(l);
            }
        }
        else if(_db->open())
        {
            QString sql = QString(GETPLCVER).arg(devName);
            QSqlQuery chk = _db->exec(sql);
            if(chk.lastError().isValid())
            {
                SP_LOG_INFO(chk.lastError().text());
            }
            else
            {
                QStringList l;
                while (chk.next()) {
                    QString verMsg;
                    QString dn = chk.value("DeviceName").toString();
                    qDebug()<<dn;
                    verMsg = dn;
                    verMsg += "|";
                    int ver = chk.value("updateVer").toInt();
                    qDebug()<<ver;
                    verMsg += QString::number(ver);
                    l.append(verMsg);
                }
                emit sendDevVer(l);
            }
        }
        else
        {
            SP_LOG_INFO("reopen host db failed:" + _db->lastError().text());
        }
    }
    else
    {
        // when not ready, init again
        init();
    }
}


