#include "mainwindow.h"
#include "ui_mainwindow.h"

#include <QCoreApplication>
#include <QDateTime>
#include <QDebug>
#include <QHostAddress>
#include <QJsonArray>
#include <QJsonParseError>
#include <QJsonValue>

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
    m_buffers.clear();
    m_users.clear();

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
        m_buffers.insert(socket, QByteArray());

        const QString peer = QStringLiteral("%1:%2")
                                 .arg(socket->peerAddress().toString())
                                 .arg(socket->peerPort());
        socket->setProperty("peer", peer);

        connect(socket, &QTcpSocket::readyRead, this, &MainWindow::onClientReadyRead);
        connect(socket, &QTcpSocket::disconnected, this, &MainWindow::onClientDisconnected);

        appendLog(QStringLiteral("新客户端连接：%1").arg(peer));
    }
}

void MainWindow::onClientReadyRead()
{
    QTcpSocket *socket = qobject_cast<QTcpSocket *>(sender());
    if (!socket)
        return;

    QByteArray &buffer = m_buffers[socket];
    buffer.append(socket->readAll());

    int idx = buffer.indexOf('\n');
    while (idx >= 0) {
        QByteArray line = buffer.left(idx);
        buffer.remove(0, idx + 1);
        if (line.endsWith('\r'))
            line.chop(1);
        if (!line.trimmed().isEmpty())
            processLine(socket, line);
        idx = buffer.indexOf('\n');
    }
}

void MainWindow::processLine(QTcpSocket *socket, const QByteArray &line)
{
    QJsonParseError parseError;
    const QJsonDocument doc = QJsonDocument::fromJson(line, &parseError);
    const QString type = doc.isObject()
                             ? doc.object().value(QStringLiteral("type")).toString()
                             : QString();

    if (parseError.error != QJsonParseError::NoError || type.isEmpty()) {
        appendLog(QStringLiteral("非JSON数据，按文本转发：%1").arg(QString::fromUtf8(line)),
                  QStringLiteral("WARN"));
        broadcastRaw(line + '\n', socket);
        return;
    }

    if (type == QStringLiteral("login")) {
        handleLogin(socket, doc.object().value(QStringLiteral("sender")).toString());
    } else if (type == QStringLiteral("logout")) {
        handleLogout(socket);
    } else if (type == QStringLiteral("txt")) {
        handleText(socket, doc.object().value(QStringLiteral("txt")).toString());
    } else {
        appendLog(QStringLiteral("收到未知类型 JSON：%1").arg(QString::fromUtf8(line)),
                  QStringLiteral("WARN"));
    }
}

void MainWindow::handleLogin(QTcpSocket *socket, const QString &nickname)
{
    const QString name = nickname.trimmed();
    if (name.isEmpty()) {
        appendLog(QStringLiteral("登录失败：昵称为空"), QStringLiteral("WARN"));
        return;
    }

    m_users[socket] = name;
    appendLog(QStringLiteral("用户登录：%1（%2:%3）")
                  .arg(name, socket->peerAddress().toString())
                  .arg(socket->peerPort()),
              QStringLiteral("SUCCESS"));

    broadcastUserList();
}

void MainWindow::handleLogout(QTcpSocket *socket)
{
    const QString name = m_users.take(socket);
    if (name.isEmpty())
        return;

    socket->setProperty("loggedOut", true);
    appendLog(QStringLiteral("用户退出：%1").arg(name), QStringLiteral("WARN"));
    broadcastUserList(socket);
}

void MainWindow::handleText(QTcpSocket *socket, const QString &txt)
{
    const QString sender = m_users.value(socket);
    if (sender.isEmpty()) {
        appendLog(QStringLiteral("未登录客户端发送消息，已忽略"), QStringLiteral("WARN"));
        return;
    }

    QJsonObject obj;
    obj.insert(QStringLiteral("type"), QStringLiteral("txt"));
    obj.insert(QStringLiteral("sender"), sender);
    obj.insert(QStringLiteral("txt"), txt);

    appendLog(QStringLiteral("转发消息 %1：%2").arg(sender, txt));

    broadcastJson(obj, socket);
}

void MainWindow::broadcastUserList(QTcpSocket *except)
{
    QJsonArray users;
    for (const QString &name : m_users)
        users.append(name);

    QJsonObject obj;
    obj.insert(QStringLiteral("type"), QStringLiteral("userlist"));
    obj.insert(QStringLiteral("userlist"), users);

    for (QTcpSocket *socket : m_clients) {
        if (socket == except)
            continue;
        sendJson(socket, obj);
    }
}

void MainWindow::sendJson(QTcpSocket *target, const QJsonObject &obj)
{
    if (!target || target->state() != QAbstractSocket::ConnectedState)
        return;

    target->write(QJsonDocument(obj).toJson(QJsonDocument::Compact) + '\n');
    target->flush();
}

void MainWindow::broadcastJson(const QJsonObject &obj, QTcpSocket *except)
{
    const QByteArray data = QJsonDocument(obj).toJson(QJsonDocument::Compact) + '\n';
    for (QTcpSocket *socket : m_clients) {
        if (socket == except)
            continue;
        if (socket->state() == QAbstractSocket::ConnectedState) {
            socket->write(data);
            socket->flush();
        }
    }
}

void MainWindow::broadcastRaw(const QByteArray &data, QTcpSocket *except)
{
    for (QTcpSocket *socket : m_clients) {
        if (socket == except)
            continue;
        if (socket->state() == QAbstractSocket::ConnectedState) {
            socket->write(data);
            socket->flush();
        }
    }
}

void MainWindow::onClientDisconnected()
{
    QTcpSocket *socket = qobject_cast<QTcpSocket *>(sender());
    if (!socket)
        return;

    const QString peer = socket->property("peer").toString();
    const bool loggedOut = socket->property("loggedOut").toBool();
    const QString name = m_users.take(socket);

    m_clients.removeAll(socket);
    m_buffers.remove(socket);

    if (!name.isEmpty()) {
        appendLog(QStringLiteral("用户退出：%1（%2）").arg(name, peer), QStringLiteral("WARN"));
        broadcastUserList(socket);
    } else if (!loggedOut) {
        appendLog(QStringLiteral("客户端断开：%1").arg(peer));
    }

    socket->deleteLater();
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
