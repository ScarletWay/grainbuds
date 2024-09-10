#include "spdiroperation.h"

spDirOperation::spDirOperation(QObject *parent) : QObject(parent)
{

}

QStringList spDirOperation::getEntryList(QString path, QDir::Filters filter, QStringList nameFilter, QDir::SortFlags sort)
{
    QStringList l;
    if (dirExsist(path))
    {
        QDir dir;
        dir.setPath(path);
        dir.setFilter(filter);
        dir.setSorting(sort);
        l = dir.entryList(nameFilter);
    }
    return l;
}

bool spDirOperation::dirExsist(QString path)
{
    bool ret = false;
    QDir dir(path);
    if(dir.exists())
    {
        ret = true;
    }
    return ret;
}

bool spDirOperation::checkDir(QString fullPath)
{
    bool ret = false;
    QDir dir(fullPath);
    if(dir.exists())
    {
        ret = true;
    }
    else
    {
        ret = dir.mkpath(fullPath);
    }
    return ret;
}
