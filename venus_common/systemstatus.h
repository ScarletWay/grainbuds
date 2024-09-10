/**************************************************************************
**
** Copyright (C) 2017 Wuxi Speedpro Ltd.
** Contact: http://www.speedpro.cn/
**
** This file (systemstatus) is part of the Speedpro Venus project.
**
**************************************************************************/
#ifndef SP_VENUS_SYSTEMSTATUS_H
#define SP_VENUS_SYSTEMSTATUS_H

#include <venus_common/globalsetting.h>
#include <venus_common/stable.h>

namespace Speedpro { namespace Venus { namespace Common {

class SystemStatus : public QObject
{
    Q_OBJECT
public:
    explicit SystemStatus(QObject *parent = 0) : QObject(parent)
    { connect(SP_VENUS_GLOBAL_SETTING_INSTANCE, &GlobalSetting::settingChanged, this, &SystemStatus::settingChanged); }
    ~SystemStatus() {}

    void turnOn() { SP_VENUS_GLOBAL_SETTING_INSTANCE->setSystemStatus(true); }
    void turnOff() { SP_VENUS_GLOBAL_SETTING_INSTANCE->setSystemStatus(false); }
    bool systemStatus() { return SP_VENUS_GLOBAL_SETTING_INSTANCE->systemStatus(); }
    bool isOn() { return systemStatus(); }
    bool isOff() { return !systemStatus(); }

private slots:
    void settingChanged(const QString & group, const QString & name, const QVariant & newValue)
    {
        if (group == "SYS_LEVEL" && name == "STATUS")
        {
            bool v = newValue.toBool();
            emit systemStatusChanged(v);
            if (v) emit systemOn(); else emit systemOff();
        }
    }

signals:
    void systemOn();
    void systemOff();
    void systemStatusChanged(bool);
};

#define SP_VENUS_SYSSTATUS_INSTANCE Speedpro::Venus::Common::ObjectFactory::object<Speedpro::Venus::Common::SystemStatus>(Speedpro::Venus::Common::OBJ_LIFECYCLES::SINGLETON)

} } }

#endif // SP_VENUS_SYSTEMSTATUS_H
