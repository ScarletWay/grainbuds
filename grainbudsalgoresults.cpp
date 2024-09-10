#include "grainbudsalgoresults.h"

using namespace Speedpro::Venus::GrainBuds;


GrainBudsAlgoResults::GrainBudsAlgoResults()
{

}


QByteArray GrainBudsAlgoResults::serialize()
{
    if(_reCalc)
    {
        _data.clear();
        QJsonObject json;
        QJsonArray allSticksdefect;
        foreach (GrainBudsResult s, _defects) {
            QJsonObject res;
            res["defect"] = s.defect;
            res["level"] = s.level;
            allSticksdefect.append(res);
        }

        QJsonArray bowResult;
        foreach (int s, _defectsFPGA) {
            bowResult.append(s);
        }

        json["msgType"] = GRAINBUDS_MSG_ALGOR;

        if(_trigcnt > 0)
        {
            QJsonObject trigJson;
            trigJson["trigCnt"] = _trigcnt;
            allSticksdefect.append(trigJson);
        }
        json["iccsresult"] = allSticksdefect;
        json["bowresult"] = bowResult;
        json["errType"] = _messge;
        json["index"] = _index;

        _data = (QJsonDocument(json)).toJson(QJsonDocument::JsonFormat::Compact);
        _reCalc = false;
    }
    return _data;

}
