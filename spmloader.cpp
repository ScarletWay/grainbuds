/**************************************************************************
**
** Copyright (C) 2017 Wuxi Speedpro Ltd.
** Contact: http://www.speedpro.cn/
**
** This file (spmloader.cpp) is part of the Speedpro Venus project.
**
**************************************************************************/
#include "spmloader.h"
#include <QDir>
#include <QFile>
#include <QProcess>
#include <QJsonDocument>
#include <QJsonArray>
#include <QTemporaryDir>
#include <QDirIterator>

SpmLoader::SpmLoader(QObject *parent)
    : QObject(parent)
{
}

bool SpmLoader::load(const QString &spmFilePath)
{
    _types.clear();
    _spmFilePath = spmFilePath;

    if (!QFile::exists(spmFilePath))
        return false;

    QTemporaryDir tempDir;
    if (!tempDir.isValid())
        return false;

    // Unzip the .spm file (which is a standard zip archive)
    QProcess unzip;
    unzip.setWorkingDirectory(tempDir.path());
    unzip.start("unzip", QStringList() << "-o" << spmFilePath << "-d" << tempDir.path());
    if (!unzip.waitForFinished(10000))
        return false;
    if (unzip.exitCode() != 0)
        return false;

    // Each product type has its own folder containing algo.json and blindgrab.bin
    QDir extractedDir(tempDir.path());
    QStringList typeDirs = extractedDir.entryList(QDir::Dirs | QDir::NoDotAndDotDot, QDir::Name);

    for (const QString &dirName : typeDirs) {
        QString typeDir = extractedDir.filePath(dirName);

        AlgoTypeEntry entry;
        entry.name = dirName;

        // Read algo.json
        QFile algoFile(typeDir + "/algo.json");
        if (algoFile.open(QIODevice::ReadOnly)) {
            QJsonParseError parseError;
            QJsonDocument doc = QJsonDocument::fromJson(algoFile.readAll(), &parseError);
            algoFile.close();
            if (parseError.error == QJsonParseError::NoError)
                entry.algoParams = doc.object();
        }

        // Read chain.json
        QFile chainFile(typeDir + "/chain.json");
        if (chainFile.open(QIODevice::ReadOnly)) {
            QJsonParseError parseError;
            QJsonDocument doc = QJsonDocument::fromJson(chainFile.readAll(), &parseError);
            chainFile.close();
            if (parseError.error == QJsonParseError::NoError)
                entry.chainMachineSettings = doc.object();
        }

        // Read blindgrab.bin
        QFile binFile(typeDir + "/blindgrab.bin");
        if (binFile.open(QIODevice::ReadOnly)) {
            entry.blindGrabData = binFile.readAll();
            binFile.close();
        }

        if (!entry.name.isEmpty())
            _types.append(entry);
    }

    return !_types.isEmpty();
}

QStringList SpmLoader::typeNames() const
{
    QStringList names;
    for (const auto &entry : _types)
        names.append(entry.name);
    return names;
}

int SpmLoader::count() const
{
    return _types.count();
}

SpmLoader::AlgoTypeEntry SpmLoader::typeAt(int index) const
{
    if (index >= 0 && index < _types.count())
        return _types.at(index);
    return AlgoTypeEntry();
}

SpmLoader::AlgoTypeEntry SpmLoader::typeByName(const QString &name) const
{
    for (const auto &entry : _types) {
        if (entry.name == name)
            return entry;
    }
    return AlgoTypeEntry();
}

void SpmLoader::updateChainMachineSettings(int index, const QJsonObject &settings)
{
    if (index >= 0 && index < _types.count())
        _types[index].chainMachineSettings = settings;
}

void SpmLoader::updateBlindGrabData(int index, const QByteArray &data)
{
    if (index >= 0 && index < _types.count())
        _types[index].blindGrabData = data;
}

bool SpmLoader::save()
{
    if (_spmFilePath.isEmpty() || _types.isEmpty())
        return false;

    QTemporaryDir tempDir;
    if (!tempDir.isValid())
        return false;

    QStringList filesToZip;

    for (const auto &entry : _types) {
        QString typeDir = tempDir.path() + "/" + entry.name;
        QDir().mkpath(typeDir);

        // Write algo.json
        QFile algoFile(typeDir + "/algo.json");
        if (!algoFile.open(QIODevice::WriteOnly))
            return false;
        algoFile.write(QJsonDocument(entry.algoParams).toJson());
        algoFile.close();
        filesToZip << entry.name + "/algo.json";

        // Write chain.json
        QFile chainFile(typeDir + "/chain.json");
        if (!chainFile.open(QIODevice::WriteOnly))
            return false;
        chainFile.write(QJsonDocument(entry.chainMachineSettings).toJson());
        chainFile.close();
        filesToZip << entry.name + "/chain.json";

        // Write blindgrab.bin
        QFile binFile(typeDir + "/blindgrab.bin");
        if (!binFile.open(QIODevice::WriteOnly))
            return false;
        binFile.write(entry.blindGrabData);
        binFile.close();
        filesToZip << entry.name + "/blindgrab.bin";
    }

    // Remove old .spm and create new one
    QFile::remove(_spmFilePath);
    QProcess zip;
    zip.setWorkingDirectory(tempDir.path());
    zip.start("zip", QStringList() << "-r" << _spmFilePath << filesToZip);
    if (!zip.waitForFinished(10000))
        return false;
    return zip.exitCode() == 0;
}

QString SpmLoader::blindGrabProductName(const QByteArray &data)
{
    if (data.size() < BLINDGRAB_PRODUCT_NAME_SIZE)
        return QString();
    QByteArray header = data.left(BLINDGRAB_PRODUCT_NAME_SIZE);
    int nullPos = header.indexOf('\0');
    if (nullPos >= 0)
        header.truncate(nullPos);
    return QString::fromUtf8(header).trimmed();
}

QByteArray SpmLoader::blindGrabBlockData(const QByteArray &data)
{
    if (data.size() <= BLINDGRAB_PRODUCT_NAME_SIZE)
        return QByteArray();
    return data.mid(BLINDGRAB_PRODUCT_NAME_SIZE);
}

QByteArray SpmLoader::buildBlindGrabData(const QString &productName, const QByteArray &blockData)
{
    QByteArray nameBytes = productName.toUtf8().left(BLINDGRAB_PRODUCT_NAME_SIZE);
    while (nameBytes.size() < BLINDGRAB_PRODUCT_NAME_SIZE)
        nameBytes.append('\0');
    return nameBytes + blockData;
}
