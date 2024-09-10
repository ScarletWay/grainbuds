#ifndef GRAINBUDSALGORESULTS_H
#define GRAINBUDSALGORESULTS_H

#include <QList>
#include <QImage>
#include <stable.h>
#include "algoresult.h"

namespace Speedpro { namespace Venus { namespace GrainBuds {

enum GRAINBUDS_ERRTYPE
{
    GRAINBUDS_ERRTYPE_OK = 0,
    GRAINBUDS_ERRTYPE_ALGO_TIMEOUT = 1,
    GRAINBUDS_ERRTYPE_ALGO_INIT_OK = 2,
    GRAINBUDS_ERRTYPE_ALGO_INIT_NG = 4,
    GRAINBUDS_ERRTYPE_TRIG_COUNT = 8,
    GRAINBUDS_ERRTYPE_ALGO_MISS = 0x10,
    GRAINBUDS_ERRTYPE_BOW_MISS = 0x20,
    GRAINBUDS_ERRTYPE_SYS_ERR = 0xF0
};

class GrainBudsAlgoResults
{
public:
    GrainBudsAlgoResults();

    void setAlgoResults(QList<GrainBudsResult> v_) { _defects = v_;  _reCalc = true;}
    void setFPGAResults(QList<int> v_) { _defectsFPGA = v_;  _reCalc = true;}
    void setTrigCnt(int v_) { _trigcnt = v_;  _reCalc = true;}
    QList<GrainBudsResult> algoResult() { return _defects; }
    QList<int> FPGAResult() { return _defectsFPGA; }
    GRAINBUDS_ERRTYPE Message() { return _messge; }
    void SetMessage(GRAINBUDS_ERRTYPE s) { _messge = s; }
    int index() { return _index; }
    void setIndex(int s) { _index = s; }


    QByteArray serialize();

private:
    QList<GrainBudsResult>               _defects;         //
    QList<int>               _defectsFPGA;     //
    QByteArray               _data;            // serialize data
    bool                     _reCalc = true;   // re calculate serialize data
    GRAINBUDS_ERRTYPE            _messge = GRAINBUDS_ERRTYPE_OK;            // error type description
    int                      _trigcnt = 0;
    int                      _index = 0;
};

} } }
#endif // GRAINBUDSALGORESULTS_H
