#include "aiservice.h"
#include <QNetworkRequest>
#include <QJsonDocument>
#include <QJsonArray>
#include <QJsonObject>
#include <QSettings>
#include <QDebug>
#include <QRegularExpression>

AIService::AIService(QObject *parent) : QObject(parent), m_currentReply(nullptr)
{
    m_networkManager = new QNetworkAccessManager(this);

    // 设置全局超时定时器 (30秒)
    m_timeoutTimer = new QTimer(this);
    m_timeoutTimer->setSingleShot(true);
    connect(m_timeoutTimer, &QTimer::timeout, this, &AIService::onNetworkTimeout);
}

void AIService::generateSQL(const QString &naturalLanguage, const QString &schemaContext)
{
    QString apiKey = getApiKey();

    // 如果没有配置 Key，直接走降级模式
    if (apiKey.isEmpty()) {
        qDebug() << "未找到 API Key，进入降级模式";
        fallbackGenerateSQL(naturalLanguage);
        return;
    }

    // 构造 Prompt (要求模型输出 JSON 格式，满足可追溯可复核要求)
    QString prompt = QString(
                         "你是一个专业的SQLite数据库助手。请根据以下表结构，将用户的自然语言转换成一句只读的SQL查询语句。\n"
                         "要求：\n"
                         "1. 只能使用 SELECT 语句。\n"
                         "2. 输出必须是合法的 JSON 格式，包含两个字段：\"sql\" (SQL语句) 和 \"explanation\" (查询意图解释)。\n"
                         "3. 不要输出任何额外的 Markdown 标记（如 ```json）。\n\n"
                         "表结构如下：\n%1\n\n"
                         "用户问题：%2"
                         ).arg(schemaContext, naturalLanguage);

    // 构造 HTTP 请求 (以兼容 OpenAI 的格式为例，你可以换成智谱、通义千问等兼容接口)
    QUrl url("https://api.openai.com/v1/chat/completions"); // 请替换为你实际使用的 API 地址
    QNetworkRequest request(url);
    request.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");
    request.setRawHeader("Authorization", ("Bearer " + apiKey).toUtf8());

    QJsonObject messageObj;
    messageObj["role"] = "user";
    messageObj["content"] = prompt;

    QJsonArray messagesArray;
    messagesArray.append(messageObj);

    QJsonObject rootObj;
    rootObj["model"] = "gpt-3.5-turbo"; // 根据你的 Key 支持的模型修改
    rootObj["messages"] = messagesArray;
    rootObj["temperature"] = 0.1;

    QJsonDocument doc(rootObj);
    QByteArray data = doc.toJson();

    // 发起异步 POST 请求
    m_currentReply = m_networkManager->post(request, data);
    connect(m_currentReply, &QNetworkReply::finished, this, &AIService::onNetworkReplyFinished);

    // 启动超时计时器
    m_timeoutTimer->start(30000);
}

void AIService::onNetworkReplyFinished()
{
    m_timeoutTimer->stop(); // 收到响应，停止计时

    // 获取发出信号的 reply
    QNetworkReply *reply = qobject_cast<QNetworkReply *>(sender());
    if (!reply) return;

    reply->deleteLater();

    // 如果发信号的是当前的请求，清空成员变量
    if (reply == m_currentReply) {
        m_currentReply = nullptr;
    }

    if (reply->error() != QNetworkReply::NoError) {
        qDebug() << "网络请求失败:" << reply->errorString();
        // 失败时走降级方案
        emit errorOccurred("网络请求失败，已切换到本地降级模式。");
        return;
    }

    QByteArray responseData = reply->readAll();
    QJsonDocument jsonDoc = QJsonDocument::fromJson(responseData);
    QJsonObject jsonObj = jsonDoc.object();

    // 提取模型回复的文本
    QString content = jsonObj["choices"].toArray()[0].toObject()["message"].toObject()["content"].toString();

    // 解析模型返回的 JSON
    QJsonDocument sqlDoc = QJsonDocument::fromJson(content.toUtf8());
    if (sqlDoc.isObject()) {
        QJsonObject sqlObj = sqlDoc.object();
        QString sql = sqlObj["sql"].toString();
        QString explanation = sqlObj["explanation"].toString();

        if (!sql.isEmpty()) {
            emit sqlGenerated(sql, explanation, false); // false 表示非降级
            return;
        }
    }

    // 如果 JSON 解析失败，按错误处理
    qDebug() << "无法解析模型返回的内容:" << content;
    emit errorOccurred("模型返回格式异常，已切换到本地降级模式。");
}

void AIService::onNetworkTimeout()
{
    if (m_currentReply) {
        m_currentReply->abort(); // 强制中断
        qDebug() << "网络请求超时";
        emit errorOccurred("网络请求超时，已切换到本地降级模式。");
    }
}

QString AIService::getApiKey()
{
    // 从配置文件读取（后续你可以通过设置界面写入这个值）
    QSettings settings("config.ini", QSettings::IniFormat);
    return settings.value("API/Key").toString();
}

void AIService::fallbackGenerateSQL(const QString &naturalLanguage)
{
    // 简单粗暴的降级策略：正则匹配“查某表”或“某表最近N条”
    // 实际使用时需要根据你测试的数据库表名来定制
    QString sql = "";
    QString explanation = "（本地降级模式）未能连接到 AI 接口，根据关键词猜测您的意图。";

    if (naturalLanguage.contains("最近") && naturalLanguage.contains("条")) {
        // 尝试提取数字
        QRegularExpression re("(\\d+)条");
        QRegularExpressionMatch match = re.match(naturalLanguage);
        int limit = match.hasMatch() ? match.captured(1).toInt() : 10;

        // 简单提取表名逻辑（这里只做演示，实际需根据你的 schemaContext 匹配）
        sql = QString("SELECT * FROM 你的测试表名 LIMIT %1;").arg(limit);
        explanation += QString("自动生成查询最近 %1 条记录的语句。").arg(limit);
    } else {
        // 兜底
        sql = "SELECT * FROM 你的测试表名 LIMIT 10;";
        explanation += "兜底返回前10条记录。";
    }

    emit sqlGenerated(sql, explanation, true); // true 表示降级
}