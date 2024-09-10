/**************************************************************************
**
** Copyright (C) 2019 Wuxi Speedpro Ltd.
** Contact: http://www.speedpro.cn/
**
** This file (dbadapter.h) is part of the Speedpro Venus project.
**
**************************************************************************/
#ifndef DBADAPTER_H
#define DBADAPTER_H

#include <stable.h>
#include <QtSql>

namespace Speedpro { namespace Venus { namespace GrainBuds {

class DBAdapter : public QObject
{
    Q_OBJECT

public:
    explicit DBAdapter(QObject *parent = nullptr);

public slots:
    void writeIp(QString,QString,int);
    void updateCurVer(QString,int);
    void needUpdatePlc(QString,int);
    void init();
    void handleGetVer(QString);

signals:
    void writeDbResult(bool);
    void initReady(bool);
    void sendDevVer(QStringList);

private:
    bool  isready = false;
    QSqlDatabase * _db = nullptr;
};

} } }
#endif // DBADAPTER_H
