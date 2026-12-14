#include "mainwindow.h"
#include "ui_mainwindow.h"
#include <QMessageBox>
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QSqlError>
#include <QStandardPaths>
#include <QDir>
#include <QDebug>
#include <QStandardItemModel>
#include <QStandardItem>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
    , m_aiService(new AIService(this))
{
    ui->setupUi(this);

    initUi();
    initDatabase();


    //信号槽绑定
    connect(m_aiService, &AIService::sqlGenerated, this, [this](const QString &sql, const QString &explanation, bool isDegraded){
        ui->txtSqlEditor->setPlainText(sql);
        statusBar()->showMessage(isDegraded ? "本地降级模式已启用" : "AI 生成成功: " + explanation);
    });
    connect(m_aiService, &AIService::errorOccurred, this, [this](const QString &err){
        statusBar()->showMessage(err);
    });
}

MainWindow::~MainWindow()
{
    delete ui;
}

void MainWindow::initUi()
{
    // 这里可以设置表格的一些初始属性
    ui->tableViewResult->setAlternatingRowColors(true);
    ui->tableViewResult->setSortingEnabled(true);
    statusBar()->showMessage("就绪");
}

void MainWindow::initDatabase()
{
    // 1. 确定应用数据存储路径 (例如 C:/Users/xxx/AppData/Roaming/WIT/NL2SQL_Workbench)
    QString dataPath = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    QDir dir(dataPath);
    if (!dir.exists()) {
        dir.mkpath(".");
    }

    QString dbPath = dataPath + "/workbench.db";

    // 2. 连接本地应用数据库
    QSqlDatabase db = QSqlDatabase::addDatabase("QSQLITE", "workbench_conn");
    db.setDatabaseName(dbPath);

    if (!db.open()) {
        QMessageBox::critical(this, "错误", "无法创建或打开本地工作台数据库！\n" + db.lastError().text());
        return;
    }

    // 3. 建表（实际项目中最好读取 build.sql 文件执行，这里为了演示简单，直接放在代码里简化处理）
    // 建议你按照前面的 SQL 脚本在这里执行 QSqlQuery query(db); query.exec(...)
    qDebug() << "本地数据库初始化成功：" << dbPath;
}

// 实现生成按钮槽函数（右键按钮->转到槽）
void MainWindow::on_btnGenerate_clicked()
{
    QString nl = ui->txtNaturalLang->text().trimmed();
    if (nl.isEmpty()) {
        QMessageBox::warning(this, "提示", "请输入自然语言问题。");
        return;
    }

    // 获取简化后的 Schema (这里先用纯文本暴力拼接作为演示)
    // 进阶做法：只提取匹配关键词的表结构
    QString schemaContext = "表名: users (id INTEGER, name TEXT, age INTEGER)\n"; // 替换为你测试库的真实结构

    statusBar()->showMessage("正在请求 AI 生成 SQL...");
    m_aiService->generateSQL(nl, schemaContext);
}

void MainWindow::on_btnExecute_clicked()
{
    QString rawSql = ui->txtSqlEditor->toPlainText();
    QString errorMsg;
    // 1. 安全护栏校验
    QString safeSql = SQLGuard::processAndValidate(rawSql, errorMsg);
    if (safeSql.isEmpty()) {
        QMessageBox::critical(this, "安全拦截", errorMsg);
        return;
    }

    // 如果追加了 LIMIT，在编辑器中更新并提示
    if (safeSql != rawSql.trimmed()) {
        ui->txtSqlEditor->setPlainText(safeSql);
    }

    // 2. 准备异步执行
    QString dbPath = "你的数据库路径"; // 这里你需要记录之前在左侧选择的 dbPath！
    // TODO: 在类里增加一个 QString m_currentDbPath; 在打开数据库时保存它。

    ui->btnExecute->setEnabled(false);
    ui->btnCancel->setEnabled(true);
    statusBar()->showMessage("正在执行查询...");

    // 创建线程和 Worker
    m_workerThread = new QThread(this);
    m_worker = new QueryWorker();
    m_worker->moveToThread(m_workerThread);

    // 绑定信号槽
    connect(m_workerThread, &QThread::started, this, [this, dbPath, safeSql]() {
        m_worker->executeQuery(dbPath, safeSql);
    });

    // 接收结果
    connect(m_worker, &QueryWorker::queryFinished, this, [this](const QStringList &headers, const QList<QVariantList> &data, qint64 timeMs, bool isTruncated) {
        // 恢复 UI 状态
        ui->btnExecute->setEnabled(true);
        ui->btnCancel->setEnabled(false);

        // 显示到表格
        QStandardItemModel *model = new QStandardItemModel(this);
        model->setHorizontalHeaderLabels(headers);
        for (const QVariantList &row : data) {
            QList<QStandardItem*> items;
            for (const QVariant &val : row) {
                items << new QStandardItem(val.toString());
            }
            model->appendRow(items);
        }
        ui->tableViewResult->setModel(model);

        QString msg = QString("执行成功，耗时 %1 ms").arg(timeMs);
        if (isTruncated) msg += " (结果已截断)";
        statusBar()->showMessage(msg);

        m_workerThread->quit();
        m_workerThread->wait();
        m_worker->deleteLater();
        m_workerThread->deleteLater();
    });

    // 接收错误
    connect(m_worker, &QueryWorker::queryFailed, this, [this](const QString &err) {
        ui->btnExecute->setEnabled(true);
        ui->btnCancel->setEnabled(false);
        QMessageBox::warning(this, "执行出错", err);
        statusBar()->showMessage("执行失败");

        m_workerThread->quit();
        m_workerThread->wait();
        m_worker->deleteLater();
        m_workerThread->deleteLater();
    });

    // 接收取消
    connect(m_worker, &QueryWorker::queryCancelled, this, [this]() {
        ui->btnExecute->setEnabled(true);
        ui->btnCancel->setEnabled(false);
        statusBar()->showMessage("查询已被用户中断");
        QMessageBox::information(this, "已中断", "查询已被强制终止。");
    });

    // 启动线程
    m_workerThread->start();
}

void MainWindow::on_btnCancel_clicked()
{
    if (m_workerThread && m_workerThread->isRunning()) {
        // 请求中断该工作线程
        m_workerThread->requestInterruption();
        statusBar()->showMessage("正在尝试中断查询...");
    }
}
