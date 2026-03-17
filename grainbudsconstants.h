/**************************************************************************
**
** Copyright (C) 2018 Wuxi Speedpro Ltd.
** Contact: http://www.speedpro.cn/
**
** This file (GRAINBUDSconstants) is part of the Speedpro Venus project.
**
**************************************************************************/
#ifndef GRAINBUDSCONSTANTS_H
#define GRAINBUDSCONSTANTS_H

#ifndef SP_VENUS_GRAINBUDS_SETTING_INSTANCE
#define SP_VENUS_GRAINBUDS_SETTING_INSTANCE (Singleton<Speedpro::Venus::GrainBuds::GrainBudsSetting>::instance())
#endif

namespace Speedpro { namespace Venus { namespace GrainBuds {

enum CameraSource
{
    CAM_LEFT = 0,
    CAM_RIGHT = 1
};

inline QString cameraSourceLabel(CameraSource src)
{
    return src == CAM_LEFT ? QStringLiteral("Left") : QStringLiteral("Right");
}

} } }

// serialport items
#define GRAINBUDS_SETTING_GENERAL           "General"
#define GRAINBUDS_SETTING_BAUD_RATE         "baudRate"
#define GRAINBUDS_SETTING_DATA_BITS         "dataBits"
#define GRAINBUDS_SETTING_PARITY            "parity"
#define GRAINBUDS_SETTING_STOP_BITS         "stopBits"
#define GRAINBUDS_SETTING_FLOW_CONTROL      "flowControl"

#define GRAINBUDS_MSG_HELLO                 "HELLO"
#define GRAINBUDS_MSG_ALGOR                 "ALGORESULT"
#define GRAINBUDS_MSG_ALGOP                 "ALGOPARAMETER"
#define GRAINBUDS_MSG_SYSCOMM               "SYSCOMM"
#define GRAINBUDS_MSG_SYNC                  "SYNC"
#define GRAINBUDS_MSG_RESET                 "RESET"
#define GRAINBUDS_CLIENT_FRONT              "Front"
#define GRAINBUDS_CLIENT_BACK               "Back"
#define GRAINBUDS_CNT_FOR_WRITE_DB          "WRITEDBCNT"


#endif // GRAINBUDSCONSTANTS_H

