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
    // [r/w] ftp host ip address
    QString ftp_ip(); void setFtp_ip(QString v_);
#define SP_GRAINBUDS_FTP_IP (SP_VENUS_GRAINBUDS_SETTING_INSTANCE.ftp_ip())
    // [r/w] ftp host ip address
    QString ftp_user(); void setFtp_user(QString v_);
#define SP_GRAINBUDS_FTP_USER (SP_VENUS_GRAINBUDS_SETTING_INSTANCE.ftp_user())
    // [r/w] ftp host ip address
    QString ftp_passwd(); void setFtp_passwd(QString v_);
#define SP_GRAINBUDS_FTP_PASSWD (SP_VENUS_GRAINBUDS_SETTING_INSTANCE.ftp_passwd())

    // [r/w] set show img or not
    bool isShowImg(); void setIsShowImg(bool v_);
#define SP_GRAINBUDS_ISSHOWIMG (SP_VENUS_GRAINBUDS_SETTING_INSTANCE.isShowImg())

    // [r/w] plc ip
    QString plcIp();void setPlc_ip(QString v_);
#define SP_GRAINBUDS_PLC_IP (SP_VENUS_GRAINBUDS_SETTING_INSTANCE.plcIp())
    int plcPort();
#define SP_GRAINBUDS_PLC_PORT (SP_VENUS_GRAINBUDS_SETTING_INSTANCE.plcPort())
    uint16_t slaveAddr();
#define SP_GRAINBUDS_SLAVE_ADDR (SP_VENUS_GRAINBUDS_SETTING_INSTANCE.slaveAddr())
    QString chainName();
#define SP_GRAINBUDS_CHAIN_NAME (SP_VENUS_GRAINBUDS_SETTING_INSTANCE.chainName())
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

    int bowOffsetCnt();
#define SP_GRAINBUDS_BOW_OFFSET_CNT (SP_VENUS_GRAINBUDS_SETTING_INSTANCE.bowOffsetCnt())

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

    int c2BowStandard();
#define SP_GRAINBUDS_C2BOWSTANDARD (SP_VENUS_GRAINBUDS_SETTING_INSTANCE.c2BowStandard())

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

    QString grafana_ip();
#define SP_GRAINBUDS_GRAFANA_IP (SP_VENUS_GRAINBUDS_SETTING_INSTANCE.grafana_ip())

    QString grafana_port();
#define SP_GRAINBUDS_GRAFANA_PORT (SP_VENUS_GRAINBUDS_SETTING_INSTANCE.grafana_port())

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

    int uploadElec(); void setUploadElec(int);
#define SP_GRAINBUDS_UPLOAD_ELEC (SP_VENUS_GRAINBUDS_SETTING_INSTANCE.uploadElec())
    int devElec(); void setDevElec(int);
#define SP_GRAINBUDS_DEV_ELEC (SP_VENUS_GRAINBUDS_SETTING_INSTANCE.devElec())
    QString elecMeterServer();
#define SP_GRAINBUDS_ELEC_METER_SERVER (SP_VENUS_GRAINBUDS_SETTING_INSTANCE.elecMeterServer())
    int elecMeterPort();
#define SP_GRAINBUDS_ELEC_METER_PORT (SP_VENUS_GRAINBUDS_SETTING_INSTANCE.elecMeterPort())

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
