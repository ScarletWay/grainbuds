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

    // Find the JSON file inside the extracted directory
    QString jsonFilePath;
    QDirIterator it(tempDir.path(), QStringList() << "*.json", QDir::Files, QDirIterator::Subdirectories);
    if (it.hasNext()) {
        jsonFilePath = it.next();
    }
    if (jsonFilePath.isEmpty())
        return false;

    QFile jsonFile(jsonFilePath);
    if (!jsonFile.open(QIODevice::ReadOnly))
        return false;

    QJsonParseError parseError;
    QJsonDocument doc = QJsonDocument::fromJson(jsonFile.readAll(), &parseError);
    jsonFile.close();

    if (parseError.error != QJsonParseError::NoError)
        return false;

    QJsonObject root = doc.object();
    QJsonArray typesArray = root.value("types").toArray();

    for (const QJsonValue &val : typesArray) {
        QJsonObject obj = val.toObject();
        AlgoTypeEntry entry;
        entry.name = obj.value("name").toString();
        entry.algoParams = obj.value("algoParams").toObject();
        entry.chainMachineSettings = obj.value("chainMachineSettings").toObject();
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
