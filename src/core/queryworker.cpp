#include "queryworker.h"
#include <QSqlQuery>
#include <QSqlError>
#include <QSqlRecord>
#include <QElapsedTimer>
#include <QUuid>
#include <QDebug>
#include <QThread>
#include <QTimer>

QueryWorker::QueryWorker(QObject *parent) : QObject(parent)
{
    m_connectionName = "worker_conn_" + QUuid::createUuid().toString();
}

QueryWorker::~QueryWorker()
{
    if (m_db.isOpen()) m_db.close();
    if (QSqlDatabase::contains(m_connectionName)) {
        QSqlDatabase::removeDatabase(m_connectionName);
    }
}

void QueryWorker::executeQuery(const QString &dbPath, const QString &sql)
{
    QTimer *timeoutTimer = new QTimer(this);
    timeoutTimer->setSingleShot(true);
    connect(timeoutTimer, &QTimer::timeout, this, [this]() {
        QThread::currentThread()->requestInterruption(); // 触发超时中断
        qDebug() << "查询超时，已自动发出中断请求";
    });
    timeoutTimer->start(10000); // 10秒超时

    m_db = QSqlDatabase::addDatabase("QSQLITE", m_connectionName);
    m_db.setDatabaseName(dbPath);
    m_db.setConnectOptions("QSQLITE_OPEN_READONLY");

    if (!m_db.open()) {
        emit queryFailed("无法打开数据库: " + m_db.lastError().text());
        return;
    }

    QSqlQuery query(m_db);
    QElapsedTimer timer;
    timer.start();

    // 执行查询
    if (!query.exec(sql)) {
        emit queryFailed("执行失败: " + query.lastError().text());
        return;
    }

    QStringList headers;
    QSqlRecord rec = query.record();
    for (int i = 0; i < rec.count(); ++i) {
        headers << rec.fieldName(i);
    }

    QList<QVariantList> data;
    int count = 0;
    bool isTruncated = false;

    // 逐行读取数据（在此处检查是否请求了中断或超时）
    while (query.next()) {
        // 检查当前线程是否被请求中断（由主线程触发）
        if (QThread::currentThread()->isInterruptionRequested()) {
            m_db.close();
            emit queryCancelled();
            return;
        }

        QVariantList row;
        for (int i = 0; i < rec.count(); ++i) {
            row << query.value(i);
        }
        data << row;
        count++;
        if (count >= 1000) {
            isTruncated = true;
            break;
        }
    }

    qint64 elapsed = timer.elapsed();
    emit queryFinished(headers, data, elapsed, isTruncated);
    m_db.close();
}

void QueryWorker::cancelQuery()
{
    // 这里不再调用 sqlite3_interrupt，而是请求线程中断
    QThread::currentThread()->requestInterruption();
}