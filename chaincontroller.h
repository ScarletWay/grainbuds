/**************************************************************************
**
** Copyright (C) 2018 Wuxi Speedpro Ltd.
** Contact: http://www.speedpro.cn/
**
** This file (chaincontroller.h) is part of the Speedpro Venus project.
**
** ChainController handles per-chain inspection: camera, algo threads,
** result combination, and chain PLC communication.
**
**************************************************************************/
#ifndef CHAINCONTROLLER_H
#define CHAINCONTROLLER_H

#include <QObject>
#include <QTimer>
#include "stable.h"
#include "QSerialPort"
#include <math.h>
#include <time.h>
#include "imagelabel.h"

#include <QtCore>
#include <QtNetwork>
#include <QDebug>
#include <QScrollBar>
#include "algoadapter.h"
#include "imagehandler.h"
#include "grainbudsclientmsgcode.h"
#include "grainbudsalgoresults.h"
#include "qunsortedmap.h"
#include "net_adapter/net_module.h"
#include <opencv2/core.hpp>

using namespace Speedpro::Venus::Adapter;

namespace Speedpro { namespace Venus { namespace GrainBuds {

// These enums were previously in grainbudscontroller.h.
// They are shared by ChainController (and the legacy GrainBudsController header
// will be replaced, so we define them here as the single source of truth).

enum CCD_WORKSTATUS
{
    NORMAL=1,
    NODEVICE,
    NOMMAP
};

enum FILE_FORMAT
{
    FILE_FORMAT_RAW32=1,
    FILE_FORMAT_RAW8=2,
    FILE_FORMAT_BMP=4,
    FILE_FORMAT_BMP8=8
};

enum CAMERA_HEAD
{
    CAMERA_HEAD_1=1,
    CAMERA_HEAD_2=2
};

enum SAVE_FILE_OPTION
{
    NO_FILE=1,
    SINGLE_FILE=2,
    SINGLE_ALGO_FILE=4,
    MULTI_FILE=8
};

enum APP_ALARM_TYPE
{
    NO_ALARM = 0,
    CAM_OFFLINE = 240,
    AC_LIGHT_OFF = 241,
    AM_LIGHT_OFF = 242,
    RES_MATE = 243,
    QUALITY_UNUSUAL = 244,
    INCOMP_FRAME = 245,
    TRIG_ERR = 246,
    LIGHT_ERR = 247,
};

// Auto-exposure state machine phases
enum AutoExpPhase
{
    AE_IDLE = 0,
    AE_COARSE_FRONT,    // Coarse search with front (AC) light
    AE_COARSE_BACK,     // Coarse search with back (AM) light
    AE_FINE_TUNE,       // Fine-tune exposure on standard side
    AE_MEASURE_FRONT,   // Measure front light with final params
    AE_MEASURE_BACK,    // Measure back light with final params
};

struct AutoExpState
{
    AutoExpPhase phase = AE_IDLE;
    // Coarse search state
    double searchExp = 0;
    double searchGain = 0;
    int searchCount = 0;
    bool needSetCamera = true;  // Need to set camera before next read
    // Found parameters
    double frontExp = 0, frontGain = 0;
    double backExp = 0, backGain = 0;
    bool frontFound = false, backFound = false;
    // Standard side selection
    bool standardIsFront = true;
    // Fine-tune state
    int fineTuneIter = 0;
    double fineTuneExp = 0;
    double fineTuneGain = 0;
    double fineTuneTarget = 0;
    // Final results
    double resultExp = 0;
    double resultGain = 0;
    // Measurement results
    double frontActualLight = 0;
    double backActualLight = 0;
    // Brightness compensation coefficients persisted to settings
    double frontCoef = 1.0;
    double backCoef = 1.0;

    void reset() { *this = AutoExpState(); }
};

#define Err_Result (0xffffffff)
#define Result_cnt   20
#define Img_width    1280
#define Img_height   960
#define Valid_height 480
#define VALID_SIZE   (Img_width * Valid_height)
#define VALID_SIZE32   (Img_width * Valid_height * 4)
#define SIZE         (Img_width * Img_height)
#define SIZE32       (Img_width * Img_height * 4)

class ChainController : public QObject
{
    Q_OBJECT
public:
    explicit ChainController(CameraSource camSource, QObject *parent = 0);
    ~ChainController();
    void setCallAlg(bool iscall) {_callAlg = iscall;}
    void setSaveImg(bool isSaveImg) {_saveImg = isSaveImg;}
    CameraSource cameraSource() const { return _cameraSource; }
    QString cameraLabel() const { return cameraSourceLabel(_cameraSource); }

signals:
    void newNetData(const QByteArray &);
    void newSerialportData(QByteArray);
    void newMessage(GRAINBUDS_MSGCODE, const QString & s);
    void newTrig(unsigned int * ptr_am, unsigned int* ptr_ac);
    void callAlgo(unsigned int *,ALGO_TYPE);

    void callac(FRAME_MSG &);
    void callam(FRAME_MSG &);

    void RemoteAction(QJsonObject);
    void algoResult(const GrainBudsResult &);
    void syncClock(int, int);
    void DbInitParam(int);
    void algoInit();

    void executeModbusDate(const net_parameter &);


    void writePlcIp(QString,QString,int);
    void writeIpToDB(QString,QString,int);
    void updateCurVerToDB(QString,int);
    void needUpdatePlc(QString,int);
    void getDevVerFromDB(QString);
    void lostImage(GX_FRAME_CALLBACK_PARAM &);
    void newFrame(GX_FRAME_CALLBACK_PARAM &);
    void showFrame(GX_FRAME_CALLBACK_PARAM &, ALGO_TYPE type);
    void stickLevel(int finalLevel, int frontLevel, int backLevel);
    void plcOnlineChanged(bool connected);
    void cameraOnlineChanged(bool connected);
    void newImage(const SaveImageRequest &req);

public slots:
    void init();
    void setTriggerHW();
    void setTriggerSW();
    void singleTrigger();
    void resetStatus();


private slots:
    void handleNewImage(GX_FRAME_CALLBACK_PARAM &);
    void handleCamInit(bool r_);
    void handleSetExpFinish(ALGO_TYPE,bool);
    void handleSerialportInit(bool);
    void resetQueue();
    void InitReady(ALGO_TYPE,QStringList);
    void initSystem(QJsonObject);

    void getAlgoResult(const GrainBudsResult &);
    void HandleRemoteAction(QJsonObject);

    void newConnection();
    void socketDisconnect();
    void getPlcCmd();
    void devVerReady(QStringList);

    void handleNetwork(const net_result &);
    void plcConnectState(bool);

    void handleTrigCntCalc();
    void findCamera();
    void handleCameraOffline(int);
    void triggerOnce();
    void handleTestAlgoTimer();

private:
    void reset();
    void generateStatus();
    bool hasPendingAlgoWork() const;
    static void releaseFrameBuffer(const FRAME_MSG &frame);
    void clearFrameQueues();

    void writeAlarm(APP_ALARM_TYPE alarm);
    void writeHeartBeat();
    float calcAvgBri(ALGO_TYPE);
    void startAdjustMode();
    void initCamera();
    GX_STATUS openDevice(int no_);
    GX_STATUS CloseDevice(int no_);
    GX_STATUS resetCamera();
    GX_STATUS matchCamera();
    bool setExpCamera(ALGO_TYPE t_, cv::Mat& mat);
    bool isCoarseSearchMatched(double brightness, double targetLight) const;
    bool handleCoarseSearch(cv::Mat& mat, double targetLight);
    void handleFineTune(cv::Mat& mat);
    void handleMeasure(cv::Mat& mat);
    void switchToPhase(AutoExpPhase nextPhase);
    void autoExpFail(const QString& reason);
    float calcLightInternal(cv::Mat img);
    static void GX_STDC OnFrameCallbackFun(GX_FRAME_CALLBACK_PARAM* pFrame);
    static void GX_STDC OnDeviceOfflineCallbackFun(void* pUserParam);

private:
    algoAdapter * algo_ac = nullptr;
    QThread * talgo_ac = nullptr;
    algoAdapter * algo_am = nullptr;
    QThread * talgo_am = nullptr;

    bool _isLastResult = false;
    int  _lastResult = 0;
    int  _redunCntBC = 0;
    int  _lasQueryTrigCnt = -1;
    int  _curIndex = 0;
    bool _isMeetFLD = false;
    bool _algoResetFinish = false;
    bool _camResetFinish = false;
    bool _camInitRes = false;
    bool _resetFinish = true;
    QList<FRAME_MSG> _amImgList;
    QList<FRAME_MSG> _acImgList;
    QList<GrainBudsResult> _amlvlList;
    QList<GrainBudsResult> _aclvlList;
    int _needResCnt = 0;

private:
    int _darkCorner;
    int _expoTime = 30;
    int _levelTran;
    QString _gain;
    int rgbgain[4] {33,26,26,38};
    bool  _callAlg = true;
    bool  _isAlgoCalling = false;
    bool  _isBackLight = false;
    int   _isSingleDebug = false;
    bool  _isReady = false;
    bool  _isAMIdle = true;
    bool  _showImg  = true;
    bool  _saveImg  = false;
    QList<unsigned int*> _staticAddrList;

    QThread * _tnet = nullptr;
    bool _isClientConnect = false;
    int _stickNo = 0;
    int _totalResultCnt = 0;
    uchar _algoInitStat = 0;

    int _totalAcTrigCnt = 0;
    int _totalAmTrigCnt = 0;

    net_module * _netModbus = nullptr;



    net_module * _netTcpClient = nullptr;
    QTimer * _getCmdTimer = nullptr;
    bool    _waitTrigSync = true;
    int     _continusQueryStatTimeOut = 0;
    int     _maxTimeOutCnt = 2;
    QMap<QString,int> _updateVerMap;
    QMap<QString,int> _curVerMap;

    bool _algoBusy = false;
    int _contInpFrameCnt = 0;
    int _contFrontTrigErr = 0;
    int _contBackTrigErr = 0;
    APP_ALARM_TYPE _camAlarm = APP_ALARM_TYPE::NO_ALARM;
    APP_ALARM_TYPE _algoAlarm = APP_ALARM_TYPE::NO_ALARM;
    QList<APP_ALARM_TYPE> _pendingAlarmWrites;
    QDateTime _lastTrigTime;
    uint8_t _aTrigCnt = 0;
    uint8_t _bTrigCnt = 0;
    uint8_t _contATrigErr = 0;
    uint8_t _contBTrigErr = 0;
    QTimer* _trigCalcTimer = nullptr;
    int _grabCnt = 0;
    int _feedCnt = 0;
    QString _lineId;
    int _contDefCnt = 0;
    QStringList _bldFeatNameList;
    QStringList _fldFeatNameList;
    QList<int> _algoResList;
    int _contResMate = 0;
    bool _setExpMode = false;
    QList<float>    _amBriList;
    bool _isPlcOnline = false;
    void setPlcOnline(bool online) {
        if (_isPlcOnline != online) {
            _isPlcOnline = online;
            emit plcOnlineChanged(_isPlcOnline);
        }
    }
    QDateTime _lastModbusResponseTime;

    // Camera members
    int _frontTrigCnt = 0;
    int _faInpFrmCnt = 0;
    GX_STATUS _camStats[2];
    GX_DEV_HANDLE _hDevice[2];
    GX_OPEN_PARAM _stOpenParam[2];
    uint32_t _nDeviceNum = 0;
    int _needCamCnt = 1;
    int _usedCamCnt = 0;
    bool _camReady = false;

    QVector<QString> _macArry;
    int _matchedDeviceIndex = -1;
    GX_ACCESS_STATUS_CMD _matchedAccessStatus = GX_ACCESS_STATUS_UNKNOWN;
    QTimer * _findCamTimer = nullptr;
    QTimer * _softTrigTimer = nullptr;
    QTimer * _callAlgoTimer = nullptr;
    bool _algoInitSuccess = false;
    AutoExpState _aeState;
    int _sendTrigCnt = 0;
    CameraSource _cameraSource;
};

} } }
#endif // CHAINCONTROLLER_H
