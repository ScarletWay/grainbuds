/****************************************************************************
**
** Copyright (C) 2017 Wuxi Speedpro Ltd.
** Contact: http://www.speedpro.cn/
**
** This file is part of the Speedpro Venus project.
**
****************************************************************************/
#ifndef GLOBALSETTING_H
#define GLOBALSETTING_H

#include <QSettings>
#include <QDir>
#include <venus_common/objectfactory.h>
#include <venus_common/stable.h>

namespace Speedpro { namespace Venus { namespace Common {

#ifndef SP_VENUS_GLOBAL_SETTING_INSTANCE
#define SP_VENUS_GLOBAL_SETTING_INSTANCE Speedpro::Venus::Common::ObjectFactory::object<Speedpro::Venus::Common::GlobalSetting>(Speedpro::Venus::Common::OBJ_LIFECYCLES::SINGLETON)
#endif

#ifndef GLOBAL_SETTING_FILE_NAME
#define GLOBAL_SETTING_FILE_NAME ("Venus_Global_Setting.ini")
#endif

#ifndef GLOBAL_DATA_FOLDER
#define GLOBAL_DATA_FOLDER ("data")
#endif

#ifndef GLOBAL_SETTING_GENERAL_GROUP
#define GLOBAL_SETTING_GENERAL_GROUP "General"
#endif

class GlobalSetting : public QObject
{
    Q_OBJECT
public:
    explicit GlobalSetting(QObject *parent = 0);
    ~GlobalSetting();

    QDir globalDataDir() { return _globalDataDir; }
#define SP_VENUS_GLOBAL_DATA_DIR (SP_VENUS_GLOBAL_SETTING_INSTANCE->globalDataDir())
    QDir globalSettingDir() { return _globalSettingDir; }
#define SP_VENUS_GLOBAL_SETTING_DIR (SP_VENUS_GLOBAL_SETTING_INSTANCE->globalSettingDir())
    // system status, [on/off]
    bool systemStatus() { return _sysStatus; }
    void setSystemStatus(bool v_) { if (v_ != _sysStatus) { _sysStatus = v_; emit settingChanged("SYS_LEVEL", "STATUS", v_); } }
#define SP_VENUS_SYSTEM_STATUS (SP_VENUS_GLOBAL_SETTING_INSTANCE->systemStatus())

    // [r/w] whether is in development mode
    bool isDevMode() { return _isDevMode; } void setIsDevMode(bool v_) { _isDevMode = v_; }
#define SP_VENUS_IS_DEV_MODE (SP_VENUS_GLOBAL_SETTING_INSTANCE->isDevMode())

    // [r/w] debug mode for system
#define COMMONSETTING_IS_DEBUG_LOG_ENABLED "isDebugLogEnabled"
    bool isDebugLogEnabled(bool c_ = true); void setIsDebugLogEnabled(bool);
#define SP_VENUS_IS_DEBUG_LOG_ENABLED (SP_VENUS_GLOBAL_SETTING_INSTANCE->isDebugLogEnabled())

    // [r/w] log store duration, in DAY
#define COMMONSETTING_LOG_STORE_DURATION "logStoreDuration"
    int logStoreDuration(bool c_ = true); void setLogStoreDuration(int);
#define SP_VENUS_LOG_STORE_DURATION (SP_VENUS_GLOBAL_SETTING_INSTANCE->logStoreDuration())

    // [r] database config path
#define COMMONSETTING_DB_CONFIG "dbConfig"
    QString dbConfig(bool c_ = true);
#define SP_VENUS_DB_CONFIG (SP_VENUS_GLOBAL_SETTING_INSTANCE->dbConfig())

signals:
    void settingChanged(const QString & group, const QString & name, const QVariant & newValue);

private:
    QSettings *_settings;
    bool       _isDevMode = false;
    bool       _sysStatus = false;

    QDir       _globalSettingDir, _globalDataDir;

    QString generalGroup(const QString & n) { return n; }
    void setGeneralGroupValue(const QString & n, const QVariant & v) { _settings->setValue(generalGroup(n), v); _settings->sync(); emit settingChanged(GLOBAL_SETTING_GENERAL_GROUP, n, v); }

// cache fields
private:
    struct globalSettingCache
    {
        bool    isDebugLogEnabled;
        int     logStoreDuration;
        QString dbConfig;
    } _cache;
    void initializeCache();
};

} } }

#endif // GLOBALSETTING_H
