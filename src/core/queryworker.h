#ifndef QUERYWORKER_H
#define QUERYWORKER_H

#include <QObject>
#include <QSqlDatabase>
#include <QVariantList>

class QueryWorker : public QObject
{
    Q_OBJECT
public:
    explicit QueryWorker(QObject *parent = nullptr);
    ~QueryWorker();

public slots:
    void executeQuery(const QString &dbPath, const QString &sql);
    void cancelQuery(); // 用于中断

signals:
    // 返回：表头列表、数据列表、耗时(ms)、是否被截断
    void queryFinished(const QStringList &headers, const QList<QVariantList> &data, qint64 timeMs, bool isTruncated);
    void queryFailed(const QString &errorMsg);
    void queryCancelled();

private:
    QSqlDatabase m_db;
    QString m_connectionName;
    void* m_sqliteHandle; // 存放 sqlite3* 指针
};

#endif // QUERYWORKER_H