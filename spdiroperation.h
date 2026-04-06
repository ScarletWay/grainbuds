#ifndef SPDIROPERATION_H
#define SPDIROPERATION_H

#include <QObject>
#include <QDir>

class spDirOperation : public QObject
{
    Q_OBJECT
public:
    explicit spDirOperation(QObject *parent = nullptr);
    static bool dirExsist(QString);
    static QStringList getEntryList(QString path, QDir::Filters filter, QStringList nameFilter, QDir::SortFlags sort);
};

#endif // SPDIROPERATION_H
