#include "loggingmanager.h"

#include <QDir>
#include <QDateTime>
#include <QFile>
#include <QFileInfo>
#include <QMutex>
#include <QTextStream>
#include <QThread>

#include <cstdio>

namespace {

QMutex g_logMutex;
QString g_logRoot;
QString g_logFileName;
QString g_logFilePath;
QtMessageHandler g_previousHandler = nullptr;

static const qint64 MAX_LOG_SIZE = 10 * 1024 * 1024; // 10 MB
static const int MAX_LOG_FILES = 5;                   // active + 4 rotated

void rotateLogFiles()
{
    // Caller must hold g_logMutex.
    if (g_logFilePath.isEmpty())
        return;

    // Remove the oldest rotated file (e.g. xm.log.4)
    const QString oldest = g_logFilePath + QLatin1Char('.') + QString::number(MAX_LOG_FILES - 1);
    QFile::remove(oldest);

    // Shift xm.log.3 → .4, xm.log.2 → .3, xm.log.1 → .2
    for (int i = MAX_LOG_FILES - 2; i >= 1; --i) {
        const QString src = g_logFilePath + QLatin1Char('.') + QString::number(i);
        const QString dst = g_logFilePath + QLatin1Char('.') + QString::number(i + 1);
        QFile::rename(src, dst);
    }

    // Rename the active file: xm.log → xm.log.1
    QFile::rename(g_logFilePath, g_logFilePath + QStringLiteral(".1"));
}

LoggingManager::LogSeverity qtTypeToSeverity(QtMsgType type, const QString &message)
{
    if (message.startsWith(QStringLiteral("[TRACE] ")))
        return LoggingManager::TraceLevel;

    switch (type) {
    case QtDebugMsg:
        return LoggingManager::DebugLevel;
    case QtInfoMsg:
        return LoggingManager::InfoLevel;
    case QtWarningMsg:
        return LoggingManager::WarnLevel;
    case QtCriticalMsg:
        return LoggingManager::ErrorLevel;
    case QtFatalMsg:
        return LoggingManager::FatalLevel;
    }

    return LoggingManager::InfoLevel;
}

QString severityToString(LoggingManager::LogSeverity severity)
{
    switch (severity) {
    case LoggingManager::FatalLevel:
        return QStringLiteral("FATAL");
    case LoggingManager::ErrorLevel:
        return QStringLiteral("ERROR");
    case LoggingManager::WarnLevel:
        return QStringLiteral("WARN");
    case LoggingManager::InfoLevel:
        return QStringLiteral("INFO");
    case LoggingManager::DebugLevel:
        return QStringLiteral("DEBUG");
    case LoggingManager::TraceLevel:
        return QStringLiteral("TRACE");
    }

    return QStringLiteral("INFO");
}

QString messageTextForWrite(LoggingManager::LogSeverity severity, const QString &message)
{
    if (severity == LoggingManager::TraceLevel && message.startsWith(QStringLiteral("[TRACE] ")))
        return message.mid(8);

    return message;
}

QString componentFromContext(const QMessageLogContext &context)
{
    if (context.category && *context.category && QByteArray(context.category) != "default")
        return QString::fromUtf8(context.category);
    if (context.function && *context.function)
        return QString::fromUtf8(context.function);
    if (context.file && *context.file)
        return QFileInfo(QString::fromUtf8(context.file)).fileName();

    return QStringLiteral("app");
}

void writeLogLine(LoggingManager::LogSeverity severity, const QString &component, const QString &message)
{
    QMutexLocker locker(&g_logMutex);

    const QString line = QStringLiteral("%1 - [0x%2] [%3] - %4")
                             .arg(QDateTime::currentDateTime().toString(QStringLiteral("yyyy-MM-dd HH:mm:ss.zzz")))
                             .arg(reinterpret_cast<quintptr>(QThread::currentThreadId()), 0, 16)
                             .arg(severityToString(severity))
                             .arg(messageTextForWrite(severity, message));

    if (!g_logFilePath.isEmpty()) {
        const QFileInfo info(g_logFilePath);
        QDir().mkpath(info.path());

        if (info.exists() && info.size() >= MAX_LOG_SIZE)
            rotateLogFiles();

        QFile file(g_logFilePath);
        if (file.open(QIODevice::WriteOnly | QIODevice::Append | QIODevice::Text)) {
            QTextStream stream(&file);
            stream << line << '\n';
            stream.flush();
        }
    }

    FILE *consoleStream = (severity <= LoggingManager::WarnLevel) ? stderr : stdout;
    std::fprintf(consoleStream, "%s\n", line.toLocal8Bit().constData());
    std::fflush(consoleStream);
}

void messageHandler(QtMsgType type, const QMessageLogContext &context, const QString &message)
{
    const LoggingManager::LogSeverity severity = qtTypeToSeverity(type, message);
    writeLogLine(severity, componentFromContext(context), message);

    if (g_previousHandler)
        g_previousHandler(type, context, message);

    if (type == QtFatalMsg)
        std::abort();
}

}

void LoggingManager::install(const QString &logDir, const QString &logFileName)
{
    {
        QMutexLocker locker(&g_logMutex);
        g_logFileName = logFileName;
    }
    refresh(logDir);
    g_previousHandler = qInstallMessageHandler(messageHandler);
}

bool LoggingManager::refresh(const QString &logDir)
{
    QMutexLocker locker(&g_logMutex);
    g_logRoot = logDir;

    if (logDir.isEmpty()) {
        g_logFilePath.clear();
        return true;
    }

    if (!QDir().mkpath(logDir))
        return false;

    g_logFilePath = QDir(logDir).filePath(g_logFileName);
    return true;
}

void LoggingManager::log(LogSeverity severity, const QString &message,
                         const char *file, int line, const char *function)
{
    Q_UNUSED(line);

    QString component;
    if (function && *function)
        component = QString::fromUtf8(function);
    else if (file && *file)
        component = QFileInfo(QString::fromUtf8(file)).fileName();
    else
        component = QStringLiteral("app");

    writeLogLine(severity, component, message);
}

QString LoggingManager::logRoot()
{
    QMutexLocker locker(&g_logMutex);
    return g_logRoot;
}

QString LoggingManager::logFilePath()
{
    QMutexLocker locker(&g_logMutex);
    return g_logFilePath;
}
