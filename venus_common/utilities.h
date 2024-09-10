/**************************************************************************
**
** Copyright (C) 2017 Wuxi Speedpro Ltd.
** Contact: http://www.speedpro.cn/
**
** This file (utilities) is part of the Speedpro Venus project.
**
**************************************************************************/
#ifndef VENUS_UTILITIES_H
#define VENUS_UTILITIES_H

#include <venus_common/stable.h>

namespace Speedpro { namespace Venus { namespace Common {

class Utilities
{
    INITIATE_LOG4QT(Utilities)
public:
    /*
     * Convert QList<T> to array
     */
    template<class T> static T * QListToArray(const QList<T> & list_)
    {
        T * array = new T[list_.count()];
        for (int i = 0; i < list_.count(); ++i)
        {
            array[i] = list_[i];
        }
        return array;
    }

    /*
     * Test and chech if device has network connection, including LAN and WAN connections
     */
    static bool isConnectedToNetwork()
    {
        QList<QNetworkInterface> ifaces = QNetworkInterface::allInterfaces();
        bool result = false;

        for (int i = 0; i < ifaces.count(); i++)
        {
            QNetworkInterface iface = ifaces.at(i);
            if (iface.flags().testFlag(QNetworkInterface::IsUp) && !iface.flags().testFlag(QNetworkInterface::IsLoopBack))
            {
                // details of connection
                SP_LOG_DEBUG("Test network connections -> name: " + iface.name() + ", mac: " + iface.hardwareAddress());

                // this loop is important
                for (int j = 0; j < iface.addressEntries().count(); j++)
                {
                    SP_LOG_DEBUG(" -> " + iface.addressEntries().at(j).ip().toString() + " / " + iface.addressEntries().at(j).netmask().toString());
                    if (result == false) result = true;
                }
            }
        }

        return result;
    }

    /*
     * Get all ip addresses of current device
     */
    static QStringList getIps()
    {
        QStringList addresses;
        foreach (const QHostAddress &address, QNetworkInterface::allAddresses())
        {
            if (address.protocol() == QAbstractSocket::IPv4Protocol && !address.isLoopback())
                addresses << address.toString();
        }
        return addresses;
    }

    /*
     * Generate formatted (with date) file name
     */
    static QString getDatedFileName(const QString & name_)
    {
        return QString("%0." + (name_)).arg(QDate::currentDate().toString(DATE_FORMAT));
    }

    /*
     * Get date from formatted file anme
     */
    static QDate getDateFromFileName(const QString & fileName_)
    {
        if (fileName_.length() < 10) return QDate();
        return QDate::fromString(fileName_.left(10), DATE_FORMAT);
    }

    /*
     * Clean history data files
     */
    static void cleanHistoryData(int days, const QList<QDir> & dirs)
    {
        QDate historyDay = QDate::currentDate().addDays(-1 * days);
        QStringList fileList;
        foreach (QDir dir, dirs)
        {
            dir.setFilter(QDir::Files | QDir::NoSymLinks | QDir::TypeMask);
            QFileInfoList list = dir.entryInfoList();
            foreach(QFileInfo fileInfo, list)
            {
                QDate fileDate = getDateFromFileName(fileInfo.fileName());
                if (fileDate.isValid() && fileDate < historyDay) {
                    fileList.append(fileInfo.filePath());
                }
            }
        }

        foreach (QString file, fileList)
        {
            QFile::remove(file);
            SP_LOG_DEBUG("Removed history data file: " + file);
        }
    }

    /*
     * Load file list which match mask and in date range
     */
    static QList<QFileInfo> loadFileList(QDir dir, const QString & fileMasks, const QDate & fromDate = DEFAULT_DATE, const QDate & toDate = DEFAULT_TO_DATE)
    {
        QList<QFileInfo> fileList;
        QStringList filters;
        foreach (QString mask, fileMasks.split('|', QString::SkipEmptyParts)) filters << "*" + mask;
        dir.setFilter(QDir::Files | QDir::NoSymLinks | QDir::TypeMask);
        dir.setNameFilters(filters);
        QFileInfoList list = dir.entryInfoList();
        foreach (QFileInfo fileInfo, list)
        {
            QDate fileDate = getDateFromFileName(fileInfo.fileName());
            if (fromDate.isNull() || toDate.isNull() || (fileDate >= fromDate && fileDate <= toDate))
            {
                fileList.append(fileInfo);
            }
        }

        return fileList;
    }

    /*
     * Apply date time value to system (inlcuding software/OS, and hardware)
     */
#ifdef _XILINX
    static void applySysDateTime(QDateTime date_time_)
#else
    static void applySysDateTime(QDateTime)
#endif
    {
#ifdef _XILINX
        QString dateTime = "\"" + date_time_.toString(DATE_TIME_FORMAT) + "\"";
        QString command = "date -s " + dateTime;
        system(command.toStdString().c_str());
        command = "hwclock -w";
        system(command.toStdString().c_str());
#endif
    }


    /*
     * Apply date time value to system (inlcuding software/OS, and hardware)
     */
#ifdef _XILINX
    static void setupWiFi(const QString & name_, const QString & pass_)
#else
    static void setupWiFi(const QString &, const QString &)
#endif
    {
#ifdef _XILINX
        // setup /etc/wpa_supplicant.conf
        QFile wpa("/etc/wpa_supplicant.conf");
        if (wpa.open(QIODevice::OpenModeFlag::WriteOnly))
        {
            // ssid MUST BE a new line
            // psk MUST BE a new line
            QString conf = QString("network={ \n ssid=\"%1\"  \n psk=\"%2\" \n}").arg(name_).arg(pass_);
            wpa.write(conf.toLocal8Bit());

            wpa.close();
            SP_LOG_DEBUG("save wifi config file success. ");
        }
        else
        {
            SP_LOG_ERROR("Open wifi config file failed. ");
            return;
        }

        QString command = "killall -s 9 wpa_supplicant";
        system(command.toStdString().c_str());
        command = QString("wpa_supplicant -i wlan0 -c /etc/wpa_supplicant.conf -B");
        system(command.toStdString().c_str());

        if (isConnectedToNetwork())
            SP_LOG_DEBUG("setting wifi success. ");
        else
            SP_LOG_DEBUG("setting wifi failed. ");

#endif
    }
};

} } }

#endif // VENUS_UTILITIES_H
