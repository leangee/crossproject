#include "logger.h"
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QMutex>
#include <QMutexLocker>
#include <QMessageLogContext>
#include <QStandardPaths>
#include <QTextStream>
#include <QDebug>
namespace {
QMutex logMutex;
QFile *logFile = nullptr;
void messageHandler(QtMsgType type,const QMessageLogContext &context,const QString &message){
    QMutexLocker lock(&logMutex);
    if(!logFile || !logFile->isOpen()) return;
    QString level;
    switch(type){
    case QtDebugMsg: level="DEBUG"; break;
    case QtInfoMsg: level="INFO"; break;
    case QtWarningMsg: level="WARNING"; break;
    case QtCriticalMsg: level="CRITICAL"; break;
    case QtFatalMsg: level="FATAL"; break;
    }
    QTextStream out(logFile);
    out<<QDateTime::currentDateTime().toString(Qt::ISODateWithMs)<<" ["<<level<<"] "
       <<context.file<<":"<<context.line<<" "<<message<<"\n";
    out.flush();
    logFile->flush();
}
}
namespace AppLogger {
void install(){
    const QString dir=QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    if(!QDir().mkpath(dir)) return;
    logFile=new QFile(QDir(dir).filePath("shopping-list.log"));
    if(logFile->open(QIODevice::WriteOnly|QIODevice::Append|QIODevice::Text))
        qInstallMessageHandler(messageHandler);
    else
        qWarning()<<"Не удалось открыть журнал:"<<logFile->errorString();
}
}
