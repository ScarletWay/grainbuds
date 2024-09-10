#ifndef CCDADAPTER_H
#define CCDADAPTER_H
#include "qobject.h"

namespace Speedpro { namespace Venus { namespace GrainBuds {

class CCDAdapter : public QObject
{
    Q_OBJECT


public:
    CCDAdapter();
};

} } }

#endif // CCDADAPTER_H
