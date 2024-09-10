/**************************************************************************
**
** Copyright (C) 2017 Wuxi Speedpro Ltd.
** Contact: http://www.speedpro.cn/
**
** This file (objectmanager.h) is part of the Speedpro Venus project.
**
**************************************************************************/
#ifndef OBJECTFACTORY_H
#define OBJECTFACTORY_H

#include <venus_common/stable.h>
#include <venus_common/singleton.h>

namespace Speedpro { namespace Venus { namespace Common {

enum OBJ_LIFECYCLES
{
    SINGLETON,
    ONE_CALL,
    SERVICE
};

class ObjectFactory
{
public:
    template<class T> static T * object(OBJ_LIFECYCLES l_ = OBJ_LIFECYCLES::ONE_CALL, const QString & key_ = "")
    {
        T * obj = nullptr;
        if (l_ == OBJ_LIFECYCLES::ONE_CALL)
        {
            obj = new T();
        } else if (l_ == OBJ_LIFECYCLES::SINGLETON) {
            QString k = getKey<T>(key_);
            if (!_oc.contains(k))
            {
                T * o = &(Singleton<T>::instance());
                obj = o;
                _oc.insert(k, o);
            } else {
                obj = reinterpret_cast<T *>(_oc[k]);
            }
        } else if (l_ == OBJ_LIFECYCLES::SERVICE) {
            if (_oc.contains(key_))
            {
                obj = reinterpret_cast<T *>(_oc[key_]);
            }
        }

        return obj;
    }

    template<class S> static S * service(const QString & name_ = "")
    {
        QString k = getKey<S>(name_);
        return object<S>(OBJ_LIFECYCLES::SERVICE, k);
    }

    template<class S> static bool registerService(void * service_, const QString & name_ = "")
    {
        QString k = getKey<S>(name_);
        _oc[k] = service_;
        return true;
    }

    template<class S> static bool unregisterService(const QString & name_ = "")
    {
        QString k = getKey<S>(name_);
        S * s = object<S>(OBJ_LIFECYCLES::SERVICE, k);
        if (s != nullptr)
        {
            _oc.remove(k);
            delete s;
            return true;
        }
        return false;
    }

private:
    template<class S> static const QString getKey(const QString & name_)
    {
        return typeid(S).name() + name_;
    }

private:
    static QMap<QString, void *> _oc;
};

} } }

#endif // OBJECTFACTORY_H
