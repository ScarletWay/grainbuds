/**************************************************************************
**
** Copyright (C) 2019 Wuxi Speedpro Ltd.
** Contact: http://www.speedpro.cn/
**
** This file (qunsortedmap.h) is part of the Speedpro Venus project.
**
**************************************************************************/
#ifndef QUNSORTEDMAP_H
#define QUNSORTEDMAP_H
#include "qlist.h"

namespace Speedpro { namespace Venus { namespace Common {
template <class Tkey, class TValue>
class QUnsortedMap
{
public:
    inline explicit QUnsortedMap(){}
    inline ~QUnsortedMap(){}

    void append(Tkey key, TValue value)
    {
        if(!_keys.contains(key))
        {
            _keys.append(key);
            _values.append(value);
        }
    }

    QList<Tkey> keys() const { return _keys; }
    //QList<Tkey> keys(const TValue &value) const;
    QList<TValue> values() const { return _values; }
    //QList<TValue> values(const Tkey &key) const;

    void clear() { _keys.clear(); _values.clear();}
    bool contains(Tkey key) { return _keys.contains(key); }
    int count() { return _keys.count(); }


    TValue &operator[](const Tkey &key)
    {
        return _values[_keys.indexOf(key)];
    }
    const TValue operator[](const Tkey &key) const
    {
        return _values.at(_keys.indexOf(key));
    }

private:
    QList<Tkey>      _keys;
    QList<TValue>    _values;
};
} } }
#endif // QUNSORTEDMAP_H
