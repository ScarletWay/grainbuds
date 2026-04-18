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

#include <QMetaType>
#include <QString>
#include <cstdint>

#ifndef SP_VENUS_GRAINBUDS_SETTING_INSTANCE
#define SP_VENUS_GRAINBUDS_SETTING_INSTANCE (Singleton<Speedpro::Venus::GrainBuds::GrainBudsSetting>::instance())
#endif

namespace Speedpro { namespace Venus { namespace GrainBuds {

enum CameraSource
{
    CAM_LEFT = 0,
    CAM_RIGHT = 1
};

// BlindGrab PLC running state — register 0x0005, bits [3:0]
enum BlindGrabRunState
{
    STATE_STDBY    = 0,
    STATE_HOMING   = 1,
    STATE_RUN      = 2,
    STATE_STOPPING = 3,
    STATE_ERR      = 4,
};

// BlindGrab TLV register block layout — matches blindgrab.bin record order
struct BlindGrabRegBlock {
    uint16_t addr;
    uint16_t regCount;
};

static const BlindGrabRegBlock BLINDGRAB_REG_BLOCKS[] = {
    { 0x4030, 5 },  // LTRAN_A
    { 0x4037, 1 },  // LTRAN_B
    { 0x4080, 5 },  // RTRAN_A
    { 0x4087, 1 },  // RTRAN_B
    { 0x40B0, 2 },  // PLA
    { 0x40D0, 2 },  // PRA
    { 0x40F0, 4 },  // SPL
    { 0x40F8, 4 },  // SPR
    { 0x8001, 7 },  // BG
};
static const int BLINDGRAB_REG_BLOCK_COUNT = 9;
static const int BLINDGRAB_PRODUCT_NAME_SIZE = 16;

// Fixed Modbus slave addresses (hardware configuration, not user-configurable)
constexpr uint16_t SP_GRAINBUDS_BLINDGRAB_SLAVE_ADDR  = 1;
constexpr uint16_t SP_GRAINBUDS_CHAINLEFT_SLAVE_ADDR  = 2;
constexpr uint16_t SP_GRAINBUDS_CHAINRIGHT_SLAVE_ADDR = 3;

inline QString cameraSourceLabel(CameraSource src)
{
    return src == CAM_LEFT ? QStringLiteral("Left") : QStringLiteral("Right");
}

} } }

Q_DECLARE_METATYPE(Speedpro::Venus::GrainBuds::CameraSource)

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

