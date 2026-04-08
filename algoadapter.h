#ifndef ALGOADAPTER_H
#define ALGOADAPTER_H

#include "stable.h"

#include "flda.h"
#include "blda.h"
#include "crka.h"
#include "algoresult.h"
#include "GxIAPI.h"
#include "grainbudsconstants.h"

namespace Speedpro { namespace Venus { namespace GrainBuds {

typedef struct FRAME_MSG
{
    ALGO_TYPE       type;                                ///< algo type
    int32_t         nWidth;                              ///< Image width
    int32_t         nHeight;                             ///< Image height
    int32_t         nPixelFormat;                        ///< PixelFormat of image
    int32_t         groupId;                             ///< group id
    int32_t         slotId;                              ///< slot id
    const void     *pImgBuf;                             ///< The image data address (After the frame information is enabled, the pImgBuf contains image data and frame information data)
    QDateTime       time;                                ///< time of the pic recv
    QByteArray      rgbImageData;                        ///< RGB copy for deferred defect-image save
}FRAME_MSG;

class algoAdapter : public QObject
{
    Q_OBJECT
public:
    algoAdapter(ALGO_TYPE type_, CameraSource camSource = CAM_LEFT);
    ~algoAdapter();
    QString getStatData() { return _statString; }
    void setSingleDebug(bool);
    bool isAlgoRunning() {return _isAlgoRunning;}
    QList <unsigned int*> getStaticAddr();

public slots:
    void callAlgo(FRAME_MSG &);
    void init();
    void algoInit();
    void resetStatCnt();

signals:
    void resultReady(const GrainBudsResult &);
    void statDataReady(QString);
    void debugDataReady(QString);
    void InitReady(ALGO_TYPE,QStringList);
    void staticAddrReady(QList <unsigned int*>);

private:
    PIX _ac_u = { 0 };
    PIX _am_u = { 0 };
    FLDA::flda*     _ac = nullptr;
    BLDA::blda*     _am = nullptr;
    KFS::FLDParam*  _acPram = nullptr;
    KFS::BLDParam*  _amPram = nullptr;
    unsigned int *  _pFrame = nullptr;
    unsigned int *  _pFrame_ac = nullptr;
    unsigned int *  _pFrame_am = nullptr;
    IMG             _ac_rgbImg;
    IMG             _am_rgbImg;
    bool            _callStaticImg = SP_GRAINBUDS_ISFAKEPIC;
    bool            _isfaketest = SP_GRAINBUDS_ISfaketest;
    QList<int>      _paramList;
    QString         _statString;
    bool            _isSingleDebug = false;
    int             _serialId = 0;
    QString         _debugData;
    bool            _isFld = true;
    bool            _camerReay = false;
    bool            _isAlgoRunning = false;
    int             _imgWidth = 1280;
    int             _imgHeight = 480;
    int             _imgSize = 1280 * 480 * 4;
    ALGO_TYPE       _algoType;
    QString         _initTime;
    CameraSource    _cameraSource;
};

} } }
#endif // ALGOADAPTER_H
