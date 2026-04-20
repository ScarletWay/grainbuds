/**************************************************************************
**
** Copyright (C) 2018 Wuxi Speedpro Ltd.
** Contact: http://www.speedpro.cn/
**
** This file (GrainBudsSetting.h) is part of the Speedpro Venus project.
**
**************************************************************************/
#ifndef GRAINBUDSSETTING_H
#define GRAINBUDSSETTING_H

#include <stable.h>
#include <venus_common/singleton.h>
#include <grainbudsconstants.h>

namespace Speedpro { namespace Venus { namespace GrainBuds {
class GrainBudsSetting: public QObject
{
    Q_OBJECT

public:
    explicit GrainBudsSetting(QObject *parent = 0);
    ~GrainBudsSetting();

signals:
    void settingChanged(const QString & group, const QString & name, const QVariant & newValue);

public:
    // General settings [group]

    // [r/w] output image or not
    bool outImg(); void setOutImg(bool v_);
#define SP_GRAINBUDS_OUTIMG (SP_VENUS_GRAINBUDS_SETTING_INSTANCE.outImg())


    // [r] blindgrab plc ip/port
    QString blindGrabIp();
#define SP_GRAINBUDS_BLINDGRAB_IP (SP_VENUS_GRAINBUDS_SETTING_INSTANCE.blindGrabIp())
    int blindGrabPort();
#define SP_GRAINBUDS_BLINDGRAB_PORT (SP_VENUS_GRAINBUDS_SETTING_INSTANCE.blindGrabPort())

    // [r] chain left plc ip/port
    QString chainLeftPlcIp();
#define SP_GRAINBUDS_CHAINLEFT_PLC_IP (SP_VENUS_GRAINBUDS_SETTING_INSTANCE.chainLeftPlcIp())
    int chainLeftPlcPort();
#define SP_GRAINBUDS_CHAINLEFT_PLC_PORT (SP_VENUS_GRAINBUDS_SETTING_INSTANCE.chainLeftPlcPort())

    // [r] chain right plc ip/port
    QString chainRightPlcIp();
#define SP_GRAINBUDS_CHAINRIGHT_PLC_IP (SP_VENUS_GRAINBUDS_SETTING_INSTANCE.chainRightPlcIp())
    int chainRightPlcPort();
#define SP_GRAINBUDS_CHAINRIGHT_PLC_PORT (SP_VENUS_GRAINBUDS_SETTING_INSTANCE.chainRightPlcPort())
    int contDefCnt();
#define SP_GRAINBUDS_CONT_DEF_CNT (SP_VENUS_GRAINBUDS_SETTING_INSTANCE.contDefCnt())
    // [r]
    bool faketest();
#define SP_GRAINBUDS_ISfaketest (SP_VENUS_GRAINBUDS_SETTING_INSTANCE.faketest())

    bool isStream();
#define SP_GRAINBUDS_ISSTREAM (SP_VENUS_GRAINBUDS_SETTING_INSTANCE.isStream())

    bool fakepic();
#define SP_GRAINBUDS_ISFAKEPIC (SP_VENUS_GRAINBUDS_SETTING_INSTANCE.fakepic())

    bool isStaticImgBmp();
#define SP_GRAINBUDS_ISSTATICIMGBMP (SP_VENUS_GRAINBUDS_SETTING_INSTANCE.isStaticImgBmp())

    int paramStatCnt();
#define SP_GRAINBUDS_PARAMSTATCNT (SP_VENUS_GRAINBUDS_SETTING_INSTANCE.paramStatCnt())

    int camOffsetCnt();
#define SP_GRAINBUDS_CAM_OFFSET_CNT (SP_VENUS_GRAINBUDS_SETTING_INSTANCE.camOffsetCnt())

    // [r] set c1 expo
    int c1expo();
#define SP_GRAINBUDS_C1EXPO (SP_VENUS_GRAINBUDS_SETTING_INSTANCE.c1expo())

    // [r] set c2 expo
    int c2expo();
#define SP_GRAINBUDS_C2EXPO (SP_VENUS_GRAINBUDS_SETTING_INSTANCE.c2expo())

    int c1leveltran();
#define SP_GRAINBUDS_C1LEVELTRAN (SP_VENUS_GRAINBUDS_SETTING_INSTANCE.c1leveltran())
    int c2leveltran();
#define SP_GRAINBUDS_C2LEVELTRAN (SP_VENUS_GRAINBUDS_SETTING_INSTANCE.c2leveltran())

    int c1darkCorner();
#define SP_GRAINBUDS_C1DARKCORNER (SP_VENUS_GRAINBUDS_SETTING_INSTANCE.c1darkCorner())
    int c2darkCorner();
#define SP_GRAINBUDS_C2DARKCORNER (SP_VENUS_GRAINBUDS_SETTING_INSTANCE.c2darkCorner())

    int ROIX();
#define SP_GRAINBUDS_ROIX (SP_VENUS_GRAINBUDS_SETTING_INSTANCE.ROIX())

    int ROIY();
#define SP_GRAINBUDS_ROIY (SP_VENUS_GRAINBUDS_SETTING_INSTANCE.ROIY())

    int c2ColorType();
#define SP_GRAINBUDS_C2COLORTYPE (SP_VENUS_GRAINBUDS_SETTING_INSTANCE.c2ColorType())

    int c1gain_r(); void setC1Gain_r(int);
#define SP_GRAINBUDS_C1GAIN_R (SP_VENUS_GRAINBUDS_SETTING_INSTANCE.c1gain_r())
    int c1gain_g1(); void setC1Gain_g1(int);
#define SP_GRAINBUDS_C1GAIN_G1 (SP_VENUS_GRAINBUDS_SETTING_INSTANCE.c1gain_g1())
    int c1gain_g2(); void setC1Gain_g2(int);
#define SP_GRAINBUDS_C1GAIN_G2 (SP_VENUS_GRAINBUDS_SETTING_INSTANCE.c1gain_g2())
    int c1gain_b(); void setC1Gain_b(int);
#define SP_GRAINBUDS_C1GAIN_B (SP_VENUS_GRAINBUDS_SETTING_INSTANCE.c1gain_b())
    int c1gain_BW();
#define SP_GRAINBUDS_C1GAIN_BW (SP_VENUS_GRAINBUDS_SETTING_INSTANCE.c1gain_BW())   

    int c2gain_r(); void setC2Gain_r(int);
#define SP_GRAINBUDS_C2GAIN_R (SP_VENUS_GRAINBUDS_SETTING_INSTANCE.c2gain_r())
    int c2gain_g1(); void setC2Gain_g1(int);
#define SP_GRAINBUDS_C2GAIN_G1 (SP_VENUS_GRAINBUDS_SETTING_INSTANCE.c2gain_g1())
    int c2gain_g2(); void setC2Gain_g2(int);
#define SP_GRAINBUDS_C2GAIN_G2 (SP_VENUS_GRAINBUDS_SETTING_INSTANCE.c2gain_g2())
    int c2gain_b(); void setC2Gain_b(int);
#define SP_GRAINBUDS_C2GAIN_B (SP_VENUS_GRAINBUDS_SETTING_INSTANCE.c2gain_b())
    int c2gain_BW();
#define SP_GRAINBUDS_C2GAIN_BW (SP_VENUS_GRAINBUDS_SETTING_INSTANCE.c2gain_BW())

    bool outfeat();
#define SP_GRAINBUDS_ALGO_OUTFEAT (SP_VENUS_GRAINBUDS_SETTING_INSTANCE.outfeat())

    bool training();
#define SP_GRAINBUDS_ALGO_TRAINING (SP_VENUS_GRAINBUDS_SETTING_INSTANCE.training())

    int deltacnt();
#define SP_GRAINBUDS_DELTACNT (SP_VENUS_GRAINBUDS_SETTING_INSTANCE.deltacnt())

    void setAlgoType(QString);
    QString algoType();
#define SP_GRAINBUDS_ALGOTYPE (SP_VENUS_GRAINBUDS_SETTING_INSTANCE.algoType())

    bool algoFirst();
#define SP_GRAINBUDS_ALGO_FIRST (SP_VENUS_GRAINBUDS_SETTING_INSTANCE.algoFirst())

    bool saveErrPicByTrig();
#define SP_GRAINBUDS_SAVE_ERR_PIC_BY_TRIG (SP_VENUS_GRAINBUDS_SETTING_INSTANCE.saveErrPicByTrig())

    bool saveAllPic();
#define SP_GRAINBUDS_SAVE_ALL_PIC (SP_VENUS_GRAINBUDS_SETTING_INSTANCE.saveAllPic())

    bool isAutoTrig();
#define SP_GRAINBUDS_ISAUTOTRIG (SP_VENUS_GRAINBUDS_SETTING_INSTANCE.isAutoTrig())

    QString getCamNames();
#define SP_GRAINBUDS_GET_CAMNAMES (SP_VENUS_GRAINBUDS_SETTING_INSTANCE.getCamNames())

    QString getLogLevel();
#define SP_GRAINBUDS_GET_LOG_LEVEL (SP_VENUS_GRAINBUDS_SETTING_INSTANCE.getLogLevel())

    QString devId();
#define SP_GRAINBUDS_DEV_ID (SP_VENUS_GRAINBUDS_SETTING_INSTANCE.devId())

    QString devSn();
#define SP_GRAINBUDS_DEV_SN (SP_VENUS_GRAINBUDS_SETTING_INSTANCE.devSn())

    QString lineId();
#define SP_GRAINBUDS_LINE_ID (SP_VENUS_GRAINBUDS_SETTING_INSTANCE.lineId())

    double amExp(); void setAmExp(double);
#define SP_GRAINBUDS_AM_EXP (SP_VENUS_GRAINBUDS_SETTING_INSTANCE.amExp())

    double amGain(); void setAmGain(double);
#define SP_GRAINBUDS_AM_GAIN (SP_VENUS_GRAINBUDS_SETTING_INSTANCE.amGain())

    float amLightMaxBri();
#define SP_GRAINBUDS_AM_LIGHT_MAX_BRI (SP_VENUS_GRAINBUDS_SETTING_INSTANCE.amLightMaxBri())

    float amLightMinBri();
#define SP_GRAINBUDS_AM_LIGHT_MIN_BRI (SP_VENUS_GRAINBUDS_SETTING_INSTANCE.amLightMinBri())

    int defaultAlgoLvl();
#define SP_GRAINBUDS_DEFAULT_ALGO_LVL (SP_VENUS_GRAINBUDS_SETTING_INSTANCE.defaultAlgoLvl())

    int briCalcCnt();
#define SP_GRAINBUDS_BRI_CALC_CNT (SP_VENUS_GRAINBUDS_SETTING_INSTANCE.briCalcCnt())

    int briXpoint();
#define SP_GRAINBUDS_BRI_X_POINT (SP_VENUS_GRAINBUDS_SETTING_INSTANCE.briXpoint())

    int briYpoint();
#define SP_GRAINBUDS_BRI_Y_POINT (SP_VENUS_GRAINBUDS_SETTING_INSTANCE.briYpoint())

    float backLightMaxBri();
#define SP_GRAINBUDS_BACK_LIGHT_MAX_BRI (SP_VENUS_GRAINBUDS_SETTING_INSTANCE.backLightMaxBri())

    float frontLightMaxBri();
#define SP_GRAINBUDS_FRONT_LIGHT_MAX_BRI (SP_VENUS_GRAINBUDS_SETTING_INSTANCE.frontLightMaxBri())

    float backLightMinBri();
#define SP_GRAINBUDS_BACK_LIGHT_MIN_BRI (SP_VENUS_GRAINBUDS_SETTING_INSTANCE.backLightMinBri())

    float frontLightMinBri();
#define SP_GRAINBUDS_FRONT_LIGHT_MIN_BRI (SP_VENUS_GRAINBUDS_SETTING_INSTANCE.frontLightMinBri())

    double backCoef(); void setBackCoef(double);
#define SP_GRAINBUDS_BACK_COEF (SP_VENUS_GRAINBUDS_SETTING_INSTANCE.backCoef())

    double frontCoef(); void setFrontCoef(double);
#define SP_GRAINBUDS_FRONT_COEF (SP_VENUS_GRAINBUDS_SETTING_INSTANCE.frontCoef())

    float standAcBri();
#define SP_GRAINBUDS_STAND_AC_BRI (SP_VENUS_GRAINBUDS_SETTING_INSTANCE.standAcBri())

    QString ramdiskPath();
#define SP_GRAINBUDS_RAMDISK_PATH (SP_VENUS_GRAINBUDS_SETTING_INSTANCE.ramdiskPath())

    //camera group
    double amMaxGain();
#define SP_GRAINBUDS_AM_MAX_GAIN (SP_VENUS_GRAINBUDS_SETTING_INSTANCE.amMaxGain())

    double amMinGain();
#define SP_GRAINBUDS_AM_MIN_GAIN (SP_VENUS_GRAINBUDS_SETTING_INSTANCE.amMinGain())

    double amMaxExp();
#define SP_GRAINBUDS_AM_MAX_EXP (SP_VENUS_GRAINBUDS_SETTING_INSTANCE.amMaxExp())

    double amMinExp();
#define SP_GRAINBUDS_AM_MIN_EXP (SP_VENUS_GRAINBUDS_SETTING_INSTANCE.amMinExp())

    double amMaxBri();
#define SP_GRAINBUDS_AM_MAX_BRI (SP_VENUS_GRAINBUDS_SETTING_INSTANCE.amMaxBri())

    double amMinBri();
#define SP_GRAINBUDS_AM_MIN_BRI (SP_VENUS_GRAINBUDS_SETTING_INSTANCE.amMinBri())

    // Auto-exposure parameters
    double expStep();
#define SP_GRAINBUDS_EXP_STEP (SP_VENUS_GRAINBUDS_SETTING_INSTANCE.expStep())

        double defaultGain();
    #define SP_GRAINBUDS_DEFAULT_GAIN (SP_VENUS_GRAINBUDS_SETTING_INSTANCE.defaultGain())

    double gainStep();
#define SP_GRAINBUDS_GAIN_STEP (SP_VENUS_GRAINBUDS_SETTING_INSTANCE.gainStep())

    double frontTargetLight();
#define SP_GRAINBUDS_FRONT_TARGET_LIGHT (SP_VENUS_GRAINBUDS_SETTING_INSTANCE.frontTargetLight())

    double backTargetLight();
#define SP_GRAINBUDS_BACK_TARGET_LIGHT (SP_VENUS_GRAINBUDS_SETTING_INSTANCE.backTargetLight())

    double lightTolerance();
#define SP_GRAINBUDS_LIGHT_TOLERANCE (SP_VENUS_GRAINBUDS_SETTING_INSTANCE.lightTolerance())

    double lightTuneTolerance();
#define SP_GRAINBUDS_LIGHT_TUNE_TOLERANCE (SP_VENUS_GRAINBUDS_SETTING_INSTANCE.lightTuneTolerance())

    double maxSoftGain();
#define SP_GRAINBUDS_MAX_SOFT_GAIN (SP_VENUS_GRAINBUDS_SETTING_INSTANCE.maxSoftGain())

    int maxSearchCount();
#define SP_GRAINBUDS_MAX_SEARCH_COUNT (SP_VENUS_GRAINBUDS_SETTING_INSTANCE.maxSearchCount())

    double frontSoftGain(); void setFrontSoftGain(double);
#define SP_GRAINBUDS_FRONT_SOFT_GAIN (SP_VENUS_GRAINBUDS_SETTING_INSTANCE.frontSoftGain())

    double backSoftGain(); void setBackSoftGain(double);
#define SP_GRAINBUDS_BACK_SOFT_GAIN (SP_VENUS_GRAINBUDS_SETTING_INSTANCE.backSoftGain())

    void settingReset();

private:
    void setSetting(QString group, QString name, int v);
    void setSetting(QString group, QString name, QString v);
    QVariant getSetting(QString group, QString name);

private:
    QSettings *_settings;
    QSettings *_algosettings;
    QDir       _settingDir;
    QString    _settingFilePath;

};

#define GrainBudsSettings (Singleton<Speedpro::Venus::GrainBuds::GrainBudsSetting>::instance())
} } }
#endif // GrainBudsSetting_H
