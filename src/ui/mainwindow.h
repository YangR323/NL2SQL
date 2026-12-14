#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include "aiservice.h"

#include <QMainWindow>

#include "queryworker.h"
#include "sqlguard.h"
#include <QThread>

QT_BEGIN_NAMESPACE
namespace Ui { class MainWindow; }
QT_END_NAMESPACE

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private slots:
    // 把 .ui 中的按钮右键 -> 转到槽，生成对应的函数
    void on_btnGenerate_clicked();
    void on_btnExecute_clicked();
    void on_btnCancel_clicked();

private:
    Ui::MainWindow *ui;

    void initUi();
    void initDatabase();

    AIService *m_aiService;

    QThread *m_workerThread;
    QueryWorker *m_worker;
};
#endif // MAINWINDOW_H