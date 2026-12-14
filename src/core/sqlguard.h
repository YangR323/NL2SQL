#ifndef SQLGUARD_H
#define SQLGUARD_H

#include <QString>

class SQLGuard
{
public:
    // 校验并处理 SQL
    // 返回值：处理后的 SQL（自动补全 LIMIT 等）
    // 如果校验失败，返回空字符串，并给 errorMsg 赋值
    static QString processAndValidate(const QString &rawSql, QString &errorMsg);

private:
    static bool isSelectStatement(const QString &sql);
    static bool containsDangerousKeywords(const QString &sql);
};

#endif // SQLGUARD_H