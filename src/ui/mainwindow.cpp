#include "mainwindow.h"
#include "ui_mainwindow.h"
#include <QMessageBox>
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QSqlError>
#include <QStandardPaths>
#include <QDir>
#include <QDebug>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);

    initUi();
    initDatabase();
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

void MainWindow::on_btnGenerate_clicked()
{
    QMessageBox::information(this, "提示", "生成 SQL 功能待实现");
}

void MainWindow::on_btnExecute_clicked()
{
    QMessageBox::information(this, "提示", "执行 SQL 功能待实现");
}

void MainWindow::on_btnCancel_clicked()
{
    QMessageBox::information(this, "提示", "中断功能待实现");
}