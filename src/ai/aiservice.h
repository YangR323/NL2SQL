#ifndef AISERVICE_H
#define AISERVICE_H

#include <QObject>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QJsonObject>
#include <QTimer>

class AIService : public QObject
{
    Q_OBJECT
public:
    explicit AIService(QObject *parent = nullptr);

    // 核心方法：传入自然语言和数据库表结构，请求生成SQL
    void generateSQL(const QString &naturalLanguage, const QString &schemaContext);

signals:
    // 成功信号：返回 SQL、解释、是否为降级模式
    void sqlGenerated(const QString &sql, const QString &explanation, bool isDegraded);
    // 失败信号
    void errorOccurred(const QString &errorMsg);

private slots:
    void onNetworkReplyFinished();
    void onNetworkTimeout();

private:
    QNetworkAccessManager *m_networkManager;
    QNetworkReply *m_currentReply;
    QTimer *m_timeoutTimer;

    QString getApiKey();
    void fallbackGenerateSQL(const QString &naturalLanguage);
};

#endif // AISERVICE_H