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

namespace {

QString cameraScopedKey(const QString& baseKey, CameraSource source)
{
    const QString prefix = source == CAM_LEFT ? QStringLiteral("left") : QStringLiteral("right");
    if(baseKey == QStringLiteral("amExp"))
        return prefix + QStringLiteral("Exp");
    if(baseKey == QStringLiteral("amGain"))
        return prefix + QStringLiteral("Gain");
    return prefix + baseKey.left(1).toUpper() + baseKey.mid(1);
}

QString legacyCameraScopedKey(const QString& baseKey, CameraSource source)
{
    const QString prefix = source == CAM_LEFT ? QStringLiteral("left") : QStringLiteral("right");
    return prefix + baseKey.left(1).toUpper() + baseKey.mid(1);
}

double readScopedDouble(QSettings* settings, const QString& baseKey, CameraSource source, double defaultValue)
{
    const QString scopedKey = cameraScopedKey(baseKey, source);
    const QString legacyKey = legacyCameraScopedKey(baseKey, source);
    return settings->value(scopedKey, settings->value(legacyKey, settings->value(baseKey, defaultValue))).toDouble();
}

}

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
    delete _algosettings;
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



QString GrainBudsSetting::blindGrabIp()
{
    return _settings->value("blindGrabIp","0.0.0.0").toString();
}

int GrainBudsSetting::blindGrabPort()
{
    return _settings->value("blindGrabPort",502).toInt();
}

QString GrainBudsSetting::chainLeftPlcIp()
{
    return _settings->value("chainLeftPlcIp","0.0.0.0").toString();
}

int GrainBudsSetting::chainLeftPlcPort()
{
    return _settings->value("chainLeftPlcPort",502).toInt();
}

QString GrainBudsSetting::chainRightPlcIp()
{
    return _settings->value("chainRightPlcIp","0.0.0.0").toString();
}

int GrainBudsSetting::chainRightPlcPort()
{
    return _settings->value("chainRightPlcPort",502).toInt();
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
    return _settings->value("camOffsetCnt", 11).toInt();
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

double GrainBudsSetting::amExp(CameraSource source)
{
    return readScopedDouble(_settings, QStringLiteral("amExp"), source, 1);
}

void GrainBudsSetting::setAmExp(CameraSource source, double v_)
{
    _settings->setValue(cameraScopedKey(QStringLiteral("amExp"), source), v_);
    _settings->sync();
}


double GrainBudsSetting::amGain(CameraSource source)
{
    return readScopedDouble(_settings, QStringLiteral("amGain"), source, 1);
}

void GrainBudsSetting::setAmGain(CameraSource source, double v_)
{
    _settings->setValue(cameraScopedKey(QStringLiteral("amGain"), source), v_);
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
    return _settings->value("frontLightMinBri",0).toFloat();
}

float GrainBudsSetting::frontLightMaxBri()
{
    return _settings->value("frontLightMaxBri",0).toFloat();
}

float GrainBudsSetting::backLightMinBri()
{
    return _settings->value("backLightMinBri",0).toFloat();
}

float GrainBudsSetting::backLightMaxBri()
{
    return _settings->value("backLightMaxBri",0).toFloat();
}

double GrainBudsSetting::backCoef(CameraSource source)
{
    return readScopedDouble(_settings, QStringLiteral("backCoef"), source, 1);
}

void GrainBudsSetting::setBackCoef(CameraSource source, double v_)
{
    _settings->setValue(cameraScopedKey(QStringLiteral("backCoef"), source), v_);
    _settings->sync();
}

double GrainBudsSetting::frontCoef(CameraSource source)
{
    return readScopedDouble(_settings, QStringLiteral("frontCoef"), source, 1);
}

void GrainBudsSetting::setFrontCoef(CameraSource source, double v_)
{
    _settings->setValue(cameraScopedKey(QStringLiteral("frontCoef"), source), v_);
    _settings->sync();
}

float GrainBudsSetting::standAcBri()
{
    return _settings->value("standAcBri",240).toDouble();
}

QString GrainBudsSetting::ramdiskPath()
{
    return _settings->value("ramdiskPath","/mnt/ramdisk").toString();
}

int GrainBudsSetting::defaultAlgoLvl()
{
    return _settings->value("defaultAlgoLvl",0).toInt();
}

double GrainBudsSetting::expStep()
{
    return getSetting("Camera","expStep").toDouble();
}

double GrainBudsSetting::defaultGain()
{
    QVariant value = getSetting("Camera", "defaultGain");
    return value.isValid() ? value.toDouble() : 2.0;
}

double GrainBudsSetting::gainStep()
{
    return getSetting("Camera","gainStep").toDouble();
}

double GrainBudsSetting::frontTargetLight()
{
    return getSetting("Camera","frontTargetLight").toDouble();
}

double GrainBudsSetting::backTargetLight()
{
    return getSetting("Camera","backTargetLight").toDouble();
}

double GrainBudsSetting::lightTolerance()
{
    return getSetting("Camera","lightTolerance").toDouble();
}

double GrainBudsSetting::lightTuneTolerance()
{
    return getSetting("Camera","lightTuneTolerance").toDouble();
}

double GrainBudsSetting::maxSoftGain()
{
    return getSetting("Camera","maxSoftGain").toDouble();
}

int GrainBudsSetting::maxSearchCount()
{
    return getSetting("Camera","maxSearchCount").toInt();
}
