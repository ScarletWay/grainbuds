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
#include <QByteArray>

class SpmLoader : public QObject
{
    Q_OBJECT
public:
    // Product name header size in blindgrab.bin TLV format
    static const int BLINDGRAB_PRODUCT_NAME_SIZE = 16;

    struct AlgoTypeEntry {
        QString name;
        QJsonObject algoParams;
        QJsonObject chainMachineSettings;
        QByteArray blindGrabData;           // TLV format: 16-byte header + block records
    };

    // Extract product name from blindGrabData header (first 16 bytes)
    static QString blindGrabProductName(const QByteArray &data);
    // Return block data portion (skipping the 16-byte header)
    static QByteArray blindGrabBlockData(const QByteArray &data);
    // Build full TLV data from product name + block data
    static QByteArray buildBlindGrabData(const QString &productName, const QByteArray &blockData);

    explicit SpmLoader(QObject *parent = nullptr);

    bool load(const QString &spmFilePath);
    bool save();
    void updateChainMachineSettings(int index, const QJsonObject &settings);
    void updateBlindGrabData(int index, const QByteArray &data);
    QStringList typeNames() const;
    int count() const;
    AlgoTypeEntry typeAt(int index) const;
    AlgoTypeEntry typeByName(const QString &name) const;

private:
    QList<AlgoTypeEntry> _types;
    QString _spmFilePath;
};

#endif // SPMLOADER_H
