/**************************************************************************
**
** Copyright (C) 2018 Wuxi Speedpro Ltd.
** Contact: http://www.speedpro.cn/
**
** This file (GrainBudsSetting.cpp) is part of the Speedpro Venus project.
**
**************************************************************************/
#include "grainbudssetting.h"
using namespace Speedpro::Venus::GrainBuds;

GrainBudsSetting::GrainBudsSetting(QObject * parent) : QObject (parent)
{
    // set globle level dirs
#ifdef _OSX
    _settingDir = QDir(QApplication::applicationDirPath() + QDir::separator() + "..");
#else
    _settingDir = QDir(QApplication::applicationDirPath());
#endif

    _settingFilePath = _settingDir.filePath("grainbuds.ini");
    _settings = new QSettings(_settingFilePath, QSettings::IniFormat);
    _settings->setIniCodec(QTextCodec::codecForName("UTF-8"));
    _algosettings = new QSettings(_settingDir.filePath("algo.ini"), QSettings::IniFormat);
    _algosettings->setIniCodec(QTextCodec::codecForName("UTF-8"));
}

GrainBudsSetting::~GrainBudsSetting()
{
    delete _settings;
}


void GrainBudsSetting::setSetting(QString group, QString name, int v)
{
    _settings->beginGroup(group);
    _settings->setValue(name, v);
    _settings->endGroup();
}

void GrainBudsSetting::setSetting(QString group, QString name, QString v)
{
    _settings->beginGroup(group);
    _settings->setValue(name, v);
    _settings->endGroup();
}

QVariant GrainBudsSetting::getSetting(QString group, QString name)
{
    _settings->beginGroup(group);
    QVariant v = _settings->value(name);
    _settings->endGroup();
    return v;

}

bool GrainBudsSetting::outImg()
{
    return _settings->value("OutImg",false).toBool();
}

void GrainBudsSetting::setOutImg(bool v_)
{
    _settings->setValue("OutImg", v_);
    emit settingChanged(GRAINBUDS_SETTING_GENERAL, "OutImg", v_);
}

QString GrainBudsSetting::ftp_ip()
{
    return _settings->value("ftp_ip","0.0.0.0").toString();
}

void GrainBudsSetting::setFtp_ip(QString v_)
{
    _settings->setValue("ftp_ip", v_);
    emit settingChanged(GRAINBUDS_SETTING_GENERAL, "ftp_ip", v_);
}

QString GrainBudsSetting::ftp_user()
{
    return _settings->value("ftp_user","").toString();
}

void GrainBudsSetting::setFtp_user(QString v_)
{
    _settings->setValue("ftp_user", v_);
    emit settingChanged(GRAINBUDS_SETTING_GENERAL, "ftp_user", v_);
}

QString GrainBudsSetting::ftp_passwd()
{
    return _settings->value("ftp_passwd","").toString();
}

void GrainBudsSetting::setFtp_passwd(QString v_)
{
    _settings->setValue("ftp_passwd", v_);
    emit settingChanged(GRAINBUDS_SETTING_GENERAL, "ftp_passwd", v_);
}

bool GrainBudsSetting::isShowImg()
{
    return _settings->value("isShowImg",false).toBool();
}

QString GrainBudsSetting::plcIp()
{
    return _settings->value("plcIp",false).toString();
}

void GrainBudsSetting::setPlc_ip(QString v_)
{
    _settings->setValue("plcIp", v_);
}

int GrainBudsSetting::plcPort()
{
    return _settings->value("plcPort",false).toInt();
}

uint16_t GrainBudsSetting::slaveAddr()
{
    return _settings->value("slaveAddr",-1).toInt();
}

QString GrainBudsSetting::chainName()
{
    return _settings->value("chainName","").toString();
}

int GrainBudsSetting::contDefCnt()
{
    return _settings->value("contDefCnt").toInt();
}

bool GrainBudsSetting::faketest()
{
    return _settings->value("faketest",false).toBool();
}

bool GrainBudsSetting::isStream()
{
    return _settings->value("isStream",false).toBool();
}

bool GrainBudsSetting::fakepic()
{
    return _settings->value("fakepic",false).toBool();
}

bool GrainBudsSetting::isStaticImgBmp()
{
    return _settings->value("isStaticImgBmp",false).toBool();
}

int GrainBudsSetting::paramStatCnt()
{
    return _settings->value("paramStatCnt", 1000).toInt();
}

int GrainBudsSetting::camOffsetCnt()
{
    return _settings->value("camOffsetCnt", 1000).toInt();
}

int GrainBudsSetting::bowOffsetCnt()
{
    return _settings->value("bowOffsetCnt", 1000).toInt();
}


void GrainBudsSetting::setIsShowImg(bool v_)
{
    _settings->setValue("isShowImg", v_);
    emit settingChanged(GRAINBUDS_SETTING_GENERAL, "isShowImg", v_);
}

int GrainBudsSetting::c1expo()
{
    return getSetting("Camera", "c1exposeTime").toInt();
}

int GrainBudsSetting::c2expo()
{
    return getSetting("Camera", "c2exposeTime").toInt();
}


int GrainBudsSetting::c1leveltran()
{
    return getSetting("Camera", "c1levelTran").toInt();
}
int GrainBudsSetting::c2leveltran()
{
    return getSetting("Camera", "c2levelTran").toInt();
}

int GrainBudsSetting::c1darkCorner()
{
    return getSetting("Camera", "c1darkCorner").toInt();
}
int GrainBudsSetting::c2darkCorner()
{
    return getSetting("Camera", "c2darkCorner").toInt();
}

int GrainBudsSetting::ROIX()
{
    return getSetting("Camera", "ROIX").toInt();
}

int GrainBudsSetting::ROIY()
{
    return getSetting("Camera", "ROIY").toInt();
}

int GrainBudsSetting::c2ColorType()
{
    return getSetting("Camera", "c2ColorType").toInt();
}

int GrainBudsSetting::c1gain_r()
{
    return  getSetting("Camera", "c1gain_r").toInt();
}

void GrainBudsSetting::setC1Gain_r(int v)
{
    setSetting("Camera","c1gain_r",v);
}

int GrainBudsSetting::c1gain_g1()
{
    return getSetting("Camera", "c1gain_g1").toInt();
}

void GrainBudsSetting::setC1Gain_g1(int v)
{
    setSetting("Camera","c1gain_g1",v);
}

int GrainBudsSetting::c1gain_g2()
{
    return getSetting("Camera", "c1gain_g2").toInt();
}

void GrainBudsSetting::setC1Gain_g2(int v)
{
    setSetting("Camera", "c1gain_g2",v);
}

int GrainBudsSetting::c1gain_b()
{
    return getSetting("Camera", "c1gain_b").toInt();
}

void GrainBudsSetting::setC1Gain_b(int v)
{
    setSetting("Camera","c1gain_b",v);
}

int GrainBudsSetting::c1gain_BW()
{
    return getSetting("Camera", "c1gain_BW").toInt();
}


int GrainBudsSetting::c2gain_r()
{
    return  getSetting("Camera", "c2gain_r").toInt();
}

void GrainBudsSetting::setC2Gain_r(int v)
{
    setSetting("Camera","c2gain_r",v);
}


int GrainBudsSetting::c2gain_g1()
{
    return getSetting("Camera", "c2gain_g1").toInt();
}

void GrainBudsSetting::setC2Gain_g1(int v)
{
    setSetting("Camera","c2gain_g1",v);
}

int GrainBudsSetting::c2gain_g2()
{
    return getSetting("Camera", "c2gain_g2").toInt();
}

void GrainBudsSetting::setC2Gain_g2(int v)
{
    setSetting("Camera", "c2gain_g2",v);
}

int GrainBudsSetting::c2gain_b()
{
    return getSetting("Camera", "c2gain_b").toInt();
}

void GrainBudsSetting::setC2Gain_b(int v)
{
    setSetting("Camera","c2gain_b",v);
}

int GrainBudsSetting::c2gain_BW()
{
    return getSetting("Camera", "c2gain_BW").toInt();
}


bool GrainBudsSetting::outfeat()
{
    return _algosettings->value("outfeat",false).toBool();
}

bool GrainBudsSetting::training()
{
    return _algosettings->value("training",false).toBool();
}

int GrainBudsSetting::deltacnt()
{
    return getSetting("Camera", "deltaCnt").toInt();
}

void GrainBudsSetting::setAlgoType(QString v_)
{
    return _settings->setValue("algoType",v_);
}

QString GrainBudsSetting::algoType()
{
    return _settings->value("algoType","").toString();
}

bool GrainBudsSetting::algoFirst()
{
    return _settings->value("algoFirst",false).toBool();
}

bool GrainBudsSetting::saveErrPicByTrig()
{
    return _settings->value("saveErrPicByTrig",false).toBool();
}

bool GrainBudsSetting::saveAllPic()
{
    return _settings->value("saveAllPic",false).toBool();
}

bool GrainBudsSetting::isAutoTrig()
{
    return _settings->value("isAutoTrig",false).toBool();
}

QString GrainBudsSetting::getCamNames()
{
    return getSetting("Camera","camNames").toString();
}

QString GrainBudsSetting::getLogLevel()
{
    return _settings->value("logLevel").toString();
}

QString GrainBudsSetting::grafana_ip()
{
    return _settings->value("grafana_ip","").toString();
}

QString GrainBudsSetting::grafana_port()
{
    return _settings->value("grafana_port","").toString();
}

QString GrainBudsSetting::devId()
{
    return _settings->value("devId","").toString();
}

QString GrainBudsSetting::devSn()
{
    return _settings->value("devSn","").toString();
}

QString GrainBudsSetting::lineId()
{
    return _settings->value("lineId","").toString();
}

void GrainBudsSetting::settingReset()
{
    if(_settings)
    {
        _settings->deleteLater();
    }
    _settings = new QSettings(_settingFilePath, QSettings::IniFormat);
    _settings->setIniCodec(QTextCodec::codecForName("UTF-8"));
}

double GrainBudsSetting::amMaxGain()
{
    return getSetting("Camera","amMaxGain").toDouble();
}

double GrainBudsSetting::amMinGain()
{
    return getSetting("Camera","amMinGain").toDouble();
}

double GrainBudsSetting::amMaxExp()
{
    return getSetting("Camera","amMaxExp").toDouble();
}

double GrainBudsSetting::amMinExp()
{
    return getSetting("Camera","amMinExp").toDouble();
}

double GrainBudsSetting::amMaxBri()
{
    return getSetting("Camera","amMaxBri").toDouble();
}

double GrainBudsSetting::amMinBri()
{
    return getSetting("Camera","amMinBri").toDouble();
}

double GrainBudsSetting::amExp()
{
    return _settings->value("amExp",1).toDouble();
}

void GrainBudsSetting::setAmExp(double v_)
{
    _settings->setValue("amExp", v_);
    _settings->sync();
}


double GrainBudsSetting::amGain()
{
    return _settings->value("amGain",1).toDouble();
}

void GrainBudsSetting::setAmGain(double v_)
{
    _settings->setValue("amGain", v_);
    _settings->sync();
}

float GrainBudsSetting::amLightMaxBri()
{
    return _settings->value("amLightMaxBri",80).toFloat();
}

float GrainBudsSetting::amLightMinBri()
{
    return _settings->value("amLightMinBri",20).toFloat();
}

int GrainBudsSetting::briCalcCnt()
{
    return _settings->value("briCalcCnt",50).toInt();
}

QString GrainBudsSetting::elecMeterServer()
{
    return _settings->value("elecMeterServer","").toString();
}

int GrainBudsSetting::elecMeterPort()
{
    return _settings->value("elecMeterPort",0).toInt();
}

int GrainBudsSetting::uploadElec()
{
    return _settings->value("uploadElec",0).toInt();
}

void GrainBudsSetting::setUploadElec(int v_)
{
    _settings->setValue("uploadElec", v_);
    _settings->sync();
}

int GrainBudsSetting::devElec()
{
    return _settings->value("devElec",0).toInt();
}

void GrainBudsSetting::setDevElec(int v_)
{
    _settings->setValue("devElec", v_);
    _settings->sync();
}

int GrainBudsSetting::briXpoint()
{
    return _settings->value("briXpoint",0).toInt();
}

int GrainBudsSetting::briYpoint()
{
    return _settings->value("briYpoint",0).toInt();
}

float GrainBudsSetting::frontLightMinBri()
{
    return _settings->value("frontLightMinBri",0).toInt();
}

float GrainBudsSetting::frontLightMaxBri()
{
    return _settings->value("frontLightMaxBri",0).toInt();
}

float GrainBudsSetting::backLightMinBri()
{
    return _settings->value("backLightMinBri",0).toInt();
}

float GrainBudsSetting::backLightMaxBri()
{
    return _settings->value("backLightMaxBri",0).toInt();
}

double GrainBudsSetting::backCoef()
{
    return _settings->value("backCoef",1).toDouble();
}

void GrainBudsSetting::setBackCoef(double v_)
{
    _settings->setValue("backCoef", v_);
    _settings->sync();
}

double GrainBudsSetting::frontCoef()
{
    return _settings->value("frontCoef",1).toDouble();
}

void GrainBudsSetting::setFrontCoef(double v_)
{
    _settings->setValue("frontCoef", v_);
    _settings->sync();
}

float GrainBudsSetting::standAcBri()
{
    return _settings->value("standAcBri",240).toDouble();
}

int GrainBudsSetting::defaultAlgoLvl()
{
    return _settings->value("defaultAlgoLvl",0).toInt();
}





