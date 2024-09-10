/****************************************************************************
**
** Copyright (C) 2017 Wuxi Speedpro Ltd.
** Contact: http://www.speedpro.cn/
**
** This file is part of the Speedpro Venus project.
**
****************************************************************************/
#include "globalsetting.h"
#include <QApplication>
#include <QStandardPaths>
#include <QTextCodec>

using namespace Speedpro::Venus::Common;
GlobalSetting::GlobalSetting(QObject *parent) : QObject(parent)
{
#ifdef _OSX
    _globalSettingDir = QDir(QString("%0%1%2%1").arg(QApplication::applicationDirPath(), QDir::separator(), ".."));
#else
    _globalSettingDir = QDir(QApplication::applicationDirPath());
#endif
    _globalDataDir = QDir(QString("%0%1%2%1").arg(QApplication::applicationDirPath(), QDir::separator(), GLOBAL_DATA_FOLDER));
    QString path = _globalSettingDir.filePath(GLOBAL_SETTING_FILE_NAME);
    _settings = new QSettings(path, QSettings::IniFormat);
    _settings->setIniCodec(QTextCodec::codecForName(SP_VENUS_CODE_NAME));

    // initialize setting value cahce
    initializeCache();
}

GlobalSetting::~GlobalSetting() { delete _settings; }

void GlobalSetting::initializeCache()
{
    isDebugLogEnabled(false);
    logStoreDuration(false);
    dbConfig(false);
}

// Gneral [group]
bool GlobalSetting::isDebugLogEnabled(bool c_) { if (!c_) _cache.isDebugLogEnabled = _settings->value(generalGroup(COMMONSETTING_IS_DEBUG_LOG_ENABLED), false).toBool(); return _cache.isDebugLogEnabled; }
void GlobalSetting::setIsDebugLogEnabled(bool v_) { _cache.isDebugLogEnabled = v_; setGeneralGroupValue(COMMONSETTING_IS_DEBUG_LOG_ENABLED, v_); }

int GlobalSetting::logStoreDuration(bool c_) { if (!c_) _cache.logStoreDuration = _settings->value(generalGroup(COMMONSETTING_LOG_STORE_DURATION), 10).toInt(); return _cache.logStoreDuration; }
void GlobalSetting::setLogStoreDuration(int v_) { _cache.logStoreDuration = v_; setGeneralGroupValue(COMMONSETTING_LOG_STORE_DURATION, v_); }

QString GlobalSetting::dbConfig(bool c_) { if (!c_) _cache.dbConfig = _settings->value(generalGroup(COMMONSETTING_DB_CONFIG), "").toString(); return _cache.dbConfig; }
