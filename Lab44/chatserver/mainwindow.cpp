#include "mainwindow.h"
#include "ui_mainwindow.h"

#include <QCoreApplication>
#include <QDateTime>
#include <QDebug>
#include <QHostAddress>

namespace {
const quint16 kPort = 8888;
}

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);

    m_server = new QTcpServer(this);
    connect(m_server, &QTcpServer::newConnection, this, &MainWindow::onNewConnection);

    ui->btnToggle->setText(QStringLiteral("启动服务器"));
    ui->btnToggle->setStyleSheet(QStringLiteral("color: #2e7d32;"));
    appendLog(QStringLiteral("服务器程序已启动，端口 %1，点击“启动服务器”开始监听。").arg(kPort));

    if (QCoreApplication::arguments().contains(QStringLiteral("--auto-start")))
        on_btnToggle_clicked();
}

MainWindow::~MainWindow()
{
    stopServer();
    delete ui;
}

void MainWindow::on_btnToggle_clicked()
{
    if (m_running)
        stopServer();
    else
        startServer();
}

void MainWindow::startServer()
{
    if (m_running)
        return;

    if (!m_server->listen(QHostAddress::AnyIPv4, kPort)) {
        appendLog(QStringLiteral("服务器启动失败：%1").arg(m_server->errorString()),
                  QStringLiteral("WARN"));
        updateUi(false);
        return;
    }

    updateUi(true);
    appendLog(QStringLiteral("服务器已启动，正在监听端口 %1。").arg(kPort),
              QStringLiteral("SUCCESS"));
}

void MainWindow::stopServer()
{
    const bool wasRunning = m_running;

    for (QTcpSocket *socket : m_clients) {
        socket->disconnect(this);
        socket->abort();
        socket->deleteLater();
    }
    m_clients.clear();

    if (m_server->isListening())
        m_server->close();

    updateUi(false);

    if (wasRunning)
        appendLog(QStringLiteral("服务器已停止。"), QStringLiteral("WARN"));
}

void MainWindow::updateUi(bool running)
{
    m_running = running;
    ui->btnToggle->setText(running ? QStringLiteral("停止服务器")
                                   : QStringLiteral("启动服务器"));
    ui->btnToggle->setStyleSheet(running ? QStringLiteral("color: #c62828;")
                                         : QStringLiteral("color: #2e7d32;"));
    qDebug().noquote() << QStringLiteral("[server] running = %1").arg(running);
}

void MainWindow::onNewConnection()
{
    while (m_server->hasPendingConnections()) {
        QTcpSocket *socket = m_server->nextPendingConnection();
        m_clients.append(socket);

        connect(socket, &QTcpSocket::readyRead, this, &MainWindow::onClientReadyRead);
        connect(socket, &QTcpSocket::disconnected, this, &MainWindow::onClientDisconnected);

        appendLog(QStringLiteral("新客户端连接：%1:%2")
                      .arg(socket->peerAddress().toString())
                      .arg(socket->peerPort()));
    }
}

void MainWindow::onClientReadyRead()
{
    QTcpSocket *socket = qobject_cast<QTcpSocket *>(sender());
    if (!socket)
        return;

    const QByteArray data = socket->readAll();
    const QString peer = QStringLiteral("%1:%2")
                             .arg(socket->peerAddress().toString())
                             .arg(socket->peerPort());

    appendLog(QStringLiteral("收到 %1 数据：%2").arg(peer, QString::fromUtf8(data)));

    broadcastData(data, socket);
}

void MainWindow::onClientDisconnected()
{
    QTcpSocket *socket = qobject_cast<QTcpSocket *>(sender());
    if (!socket)
        return;

    const QString peer = QStringLiteral("%1:%2")
                             .arg(socket->peerAddress().toString())
                             .arg(socket->peerPort());

    m_clients.removeAll(socket);
    appendLog(QStringLiteral("客户端断开：%1").arg(peer));
    socket->deleteLater();
}

void MainWindow::broadcastData(const QByteArray &data, QTcpSocket *except)
{
    for (QTcpSocket *socket : m_clients) {
        if (socket == except)
            continue;
        if (socket->state() == QAbstractSocket::ConnectedState)
            socket->write(data);
    }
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
