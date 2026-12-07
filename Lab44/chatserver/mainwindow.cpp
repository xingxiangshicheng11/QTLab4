#include "mainwindow.h"
#include "ui_mainwindow.h"

#include <QCoreApplication>
#include <QDateTime>
#include <QDebug>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);

    ui->btnToggle->setText(QStringLiteral("启动服务器"));
    ui->btnToggle->setStyleSheet(QStringLiteral("color: #2e7d32;"));
    appendLog(QStringLiteral("服务器程序已启动，端口 8888，点击“启动服务器”开始监听。"));

    if (QCoreApplication::arguments().contains(QStringLiteral("--auto-start")))
        on_btnToggle_clicked();
}

MainWindow::~MainWindow()
{
    delete ui;
}

void MainWindow::on_btnToggle_clicked()
{
    setRunning(!m_running);
}

void MainWindow::setRunning(bool running)
{
    m_running = running;
    ui->btnToggle->setText(running ? QStringLiteral("停止服务器")
                                   : QStringLiteral("启动服务器"));
    ui->btnToggle->setStyleSheet(running ? QStringLiteral("color: #c62828;")
                                         : QStringLiteral("color: #2e7d32;"));

    if (running)
        appendLog(QStringLiteral("服务器已启动，正在监听端口 8888（占位，尚未真正监听）。"),
                  QStringLiteral("SUCCESS"));
    else
        appendLog(QStringLiteral("服务器已停止。"), QStringLiteral("WARN"));

    qDebug().noquote() << QStringLiteral("[server] running = %1").arg(running);
}

void MainWindow::appendLog(const QString &msg, const QString &level)
{
    const QString ts = QDateTime::currentDateTime().toString(QStringLiteral("HH:mm:ss"));

    QString color = QStringLiteral("#333333");
    if (level == QStringLiteral("SUCCESS"))
        color = QStringLiteral("#2e7d32");
    else if (level == QStringLiteral("WARN"))
        color = QStringLiteral("#c62828");

    const QString line = QStringLiteral("[%1][%2] %3").arg(ts, level, msg);
    ui->textLog->append(QStringLiteral("<span style='color:%1'>%2</span>")
                            .arg(color, line.toHtmlEscaped()));
    qDebug().noquote() << line;
}
