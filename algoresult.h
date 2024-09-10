/**************************************************************************
**
** Copyright (C) 2018 Wuxi Speedpro Ltd.
** Contact: http://www.speedpro.cn/
**
** This file (algoresult.h) is part of the Speedpro Venus project.
**
**************************************************************************/
#ifndef ALGORESULT_H
#define ALGORESULT_H
#include <QDateTime>
#include <KFSFeature.h>
namespace Speedpro { namespace Venus { namespace GrainBuds {

#define DEFECTSLOTCOUNT 4
#define DEFECTCOUNT     48

enum ALGO_TYPE
{
    DEFAULT = -1,
    AM = 1,
    AC = 2,
    BC = 3,
    CRK = 4
};

struct GrainBudsResult
{
    ALGO_TYPE type;
    int defect;
    int level;
    float length = 0.0;
    float width = 0.0;
    RES res;
    QDateTime time;
};


class AlgoResult
{
public:
    AlgoResult();
};

} } }
#endif // ALGORESULT_H
