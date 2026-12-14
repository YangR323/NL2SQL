#include "sqlguard.h"
#include <QRegularExpression>

QString SQLGuard::processAndValidate(const QString &rawSql, QString &errorMsg)
{
    QString sql = rawSql.trimmed();
    if (sql.isEmpty()) {
        errorMsg = "SQL 语句不能为空";
        return "";
    }

    // 1. 判断是否为 SELECT 语句 (不区分大小写)
    if (!isSelectStatement(sql)) {
        errorMsg = "安全拦截：仅允许执行 SELECT 查询语句！";
        return "";
    }

    // 2. 拦截危险关键字（防止通过 UNION 注入或子查询写操作）
    if (containsDangerousKeywords(sql)) {
        errorMsg = "安全拦截：检测到危险操作关键字！";
        return "";
    }

    // 3. 自动追加 LIMIT（如果原本没有），防止全表扫描撑爆内存
    // 简单正则检查是否包含 LIMIT 关键字（此处不考虑 LIMIT 在子查询中的极端情况）
    QRegularExpression limitRegex("\\bLIMIT\\b", QRegularExpression::CaseInsensitiveOption);
    if (!sql.contains(limitRegex)) {
        // 去掉末尾的分号，追加 LIMIT
        if (sql.endsWith(";")) {
            sql.chop(1);
        }
        sql += " LIMIT 1000";
    }

    return sql;
}

bool SQLGuard::isSelectStatement(const QString &sql)
{
    // 必须以 SELECT 或 WITH 开头（WITH 可能是 CTE，但最终通常是 SELECT）
    QRegularExpression re("^\\s*(SELECT|WITH)\\b", QRegularExpression::CaseInsensitiveOption);
    return sql.contains(re);
}

bool SQLGuard::containsDangerousKeywords(const QString &sql)
{
    // 匹配写操作、DDL操作、跨库操作等
    QStringList dangerous = {
        "INSERT", "UPDATE", "DELETE", "DROP", "ALTER", "TRUNCATE",
        "CREATE", "ATTACH", "DETACH", "PRAGMA", "REPLACE"
    };

    // 使用单词边界匹配，防止误伤（例如 SELECT update_time 会被误判）
    for (const QString &kw : dangerous) {
        QRegularExpression re("\\b" + kw + "\\b", QRegularExpression::CaseInsensitiveOption);
        if (sql.contains(re)) {
            return true;
        }
    }
    return false;
}