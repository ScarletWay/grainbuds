#ifndef LOGGINGMANAGER_H
#define LOGGINGMANAGER_H

#include <QString>
#include <QtGlobal>

namespace LoggingManager {

enum LogSeverity {
    FatalLevel = 1,
    ErrorLevel = 2,
    WarnLevel = 3,
    InfoLevel = 4,
    DebugLevel = 5,
    TraceLevel = 6
};

void install(const QString &logDir, const QString &logFileName);
bool refresh(const QString &logDir);
void log(LogSeverity severity, const QString &message,
         const char *file = nullptr, int line = 0, const char *function = nullptr);
QString logRoot();
QString logFilePath();

}

#ifdef _DISABLE_LOG
#define INITIATE_LOG4QT(ClassName)
#define SP_LOG_ERROR(s) do {} while (false)
#define SP_LOG_WARN(s) do {} while (false)
#define SP_LOG_INFO(s) do {} while (false)
#define SP_LOG_DEBUG(s) do {} while (false)
#define SP_LOG_FATAL(s) do {} while (false)
#define SP_LOG_TRACE(s) do {} while (false)
#else
#define INITIATE_LOG4QT(ClassName)
#define SP_LOG_ERROR(s) do { LoggingManager::log(LoggingManager::ErrorLevel, QString(s), __FILE__, __LINE__, Q_FUNC_INFO); } while (false)
#define SP_LOG_WARN(s) do { LoggingManager::log(LoggingManager::WarnLevel, QString(s), __FILE__, __LINE__, Q_FUNC_INFO); } while (false)
#define SP_LOG_INFO(s) do { LoggingManager::log(LoggingManager::InfoLevel, QString(s), __FILE__, __LINE__, Q_FUNC_INFO); } while (false)
#define SP_LOG_DEBUG(s) do { LoggingManager::log(LoggingManager::DebugLevel, QString(s), __FILE__, __LINE__, Q_FUNC_INFO); } while (false)
#define SP_LOG_FATAL(s) do { LoggingManager::log(LoggingManager::FatalLevel, QString(s), __FILE__, __LINE__, Q_FUNC_INFO); } while (false)
#define SP_LOG_TRACE(s) do { LoggingManager::log(LoggingManager::TraceLevel, QString(s), __FILE__, __LINE__, Q_FUNC_INFO); } while (false)
#endif

#endif // LOGGINGMANAGER_H
