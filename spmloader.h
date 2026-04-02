/**************************************************************************
**
** Copyright (C) 2017 Wuxi Speedpro Ltd.
** Contact: http://www.speedpro.cn/
**
** This file (spmloader.h) is part of the Speedpro Venus project.
**
**************************************************************************/
#ifndef SPMLOADER_H
#define SPMLOADER_H

#include <QObject>
#include <QJsonObject>
#include <QStringList>

class SpmLoader : public QObject
{
    Q_OBJECT
public:
    struct AlgoTypeEntry {
        QString name;
        QJsonObject algoParams;
        QJsonObject chainMachineSettings;
    };

    explicit SpmLoader(QObject *parent = nullptr);

    bool load(const QString &spmFilePath);
    bool save();
    void updateChainMachineSettings(int index, const QJsonObject &settings);
    QStringList typeNames() const;
    int count() const;
    AlgoTypeEntry typeAt(int index) const;
    AlgoTypeEntry typeByName(const QString &name) const;

private:
    QList<AlgoTypeEntry> _types;
    QString _spmFilePath;
};

#endif // SPMLOADER_H
