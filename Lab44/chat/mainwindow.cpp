#include "mainwindow.h"
#include "ui_mainwindow.h"

#include <QCoreApplication>
#include <QDateTime>
#include <QDebug>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonParseError>
#include <QJsonValue>
#include <QStringList>

namespace {
const quint16 kPort = 8888;
}

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);

    ui->stackedWidget->setCurrentWidget(ui->pageLogin);
    setLoggedIn(false);

    const QStringList args = QCoreApplication::arguments();
    const int nickIdx = args.indexOf(QStringLiteral("--nickname"));
    if (nickIdx >= 0 && nickIdx + 1 < args.size())
        ui->editNickname->setText(args.at(nickIdx + 1));

    if (args.contains(QStringLiteral("--chat"))) {
        if (ui->editNickname->text().trimmed().isEmpty())
            ui->editNickname->setText(QStringLiteral("访客"));
        on_btnLogin_clicked();
    }
}

MainWindow::~MainWindow()
{
    resetSocket();
    delete ui;
}

void MainWindow::on_btnLogin_clicked()
{
    const QString host = ui->editHost->text().trimmed();
    const QString nickname = ui->editNickname->text().trimmed();

    if (host.isEmpty()) {
        ui->labTips->setText(QStringLiteral("请输入服务器地址"));
        ui->editHost->setFocus();
        return;
    }
    if (nickname.isEmpty()) {
        ui->labTips->setText(QStringLiteral("请输入昵称"));
        ui->editNickname->setFocus();
        return;
    }

    attemptConnect(host, nickname);
}

void MainWindow::attemptConnect(const QString &host, const QString &nickname)
{
    resetSocket();

    m_nickname.clear();
    m_recvBuffer.clear();
    m_pendingNickname = nickname;
    m_socket = new QTcpSocket(this);

    connect(m_socket, &QTcpSocket::connected, this, &MainWindow::onSocketConnected);
    connect(m_socket, &QTcpSocket::disconnected, this, &MainWindow::onSocketDisconnected);
    connect(m_socket, &QTcpSocket::readyRead, this, &MainWindow::onSocketReadyRead);
    connect(m_socket, QOverload<QAbstractSocket::SocketError>::of(&QAbstractSocket::error),
            this, &MainWindow::onSocketError);

    ui->btnLogin->setEnabled(false);
    ui->labTips->setText(QStringLiteral("正在连接服务器 %1:%2 ...").arg(host).arg(kPort));
    qDebug().noquote() << QStringLiteral("[client] connecting %1:%2").arg(host).arg(kPort);

    m_socket->connectToHost(host, kPort);
}

void MainWindow::onSocketConnected()
{
    m_nickname = m_pendingNickname;
    m_recvBuffer.clear();
    setLoggedIn(true);

    ui->textChat->clear();
    ui->listUsers->clear();
    appendChat(QStringLiteral("已连接到服务器，欢迎 %1 进入聊天室。").arg(m_nickname),
               QStringLiteral("#888888"));

    ui->labTips->clear();
    ui->btnLogin->setEnabled(true);
    ui->stackedWidget->setCurrentWidget(ui->pageChat);
    ui->editMessage->setFocus();

    QJsonObject login;
    login.insert(QStringLiteral("type"), QStringLiteral("login"));
    login.insert(QStringLiteral("sender"), m_nickname);
    sendJson(login);

    qDebug().noquote() << QStringLiteral("[client] connected as %1").arg(m_nickname);
}

void MainWindow::onSocketDisconnected()
{
    const bool wasLoggedIn = m_loggedIn;
    const bool userExiting = m_userExiting;
    m_userExiting = false;

    setLoggedIn(false);
    ui->btnLogin->setEnabled(true);
    ui->stackedWidget->setCurrentWidget(ui->pageLogin);

    if (wasLoggedIn && !userExiting)
        ui->labTips->setText(QStringLiteral("与服务器断开连接"));
    else if (userExiting)
        ui->labTips->clear();

    qDebug().noquote() << QStringLiteral("[client] disconnected");
    resetSocket();
}

void MainWindow::onSocketReadyRead()
{
    if (!m_socket)
        return;

    m_recvBuffer.append(m_socket->readAll());

    int idx = m_recvBuffer.indexOf('\n');
    while (idx >= 0) {
        QByteArray line = m_recvBuffer.left(idx);
        m_recvBuffer.remove(0, idx + 1);
        if (line.endsWith('\r'))
            line.chop(1);
        if (!line.trimmed().isEmpty())
            processLine(line);
        idx = m_recvBuffer.indexOf('\n');
    }
}

void MainWindow::processLine(const QByteArray &line)
{
    QJsonParseError parseError;
    const QJsonDocument doc = QJsonDocument::fromJson(line, &parseError);

    if (parseError.error != QJsonParseError::NoError || !doc.isObject()) {
        appendChat(QString::fromUtf8(line), QStringLiteral("#888888"));
        return;
    }

    const QJsonObject obj = doc.object();
    const QString type = obj.value(QStringLiteral("type")).toString();

    if (type == QStringLiteral("userlist")) {
        QStringList users;
        const QJsonArray array = obj.value(QStringLiteral("userlist")).toArray();
        for (const QJsonValue &value : array)
            users.append(value.toString());
        updateUserList(users);
    } else if (type == QStringLiteral("txt")) {
        const QString sender = obj.value(QStringLiteral("sender")).toString();
        const QString txt = obj.value(QStringLiteral("txt")).toString();
        appendChat(QStringLiteral("%1：%2").arg(sender, txt), QStringLiteral("#333333"));
    } else {
        appendChat(QString::fromUtf8(line), QStringLiteral("#888888"));
    }
}

void MainWindow::updateUserList(const QStringList &users)
{
    ui->listUsers->clear();
    for (const QString &name : users)
        ui->listUsers->addItem(name);
}

void MainWindow::onSocketError(QAbstractSocket::SocketError error)
{
    Q_UNUSED(error)

    const QString err = m_socket ? m_socket->errorString() : QStringLiteral("未知错误");
    qDebug().noquote() << QStringLiteral("[client] socket error: %1").arg(err);

    if (!m_loggedIn) {
        ui->labTips->setText(QStringLiteral("连接失败：%1").arg(err));
        ui->btnLogin->setEnabled(true);
        resetSocket();
    }
}

void MainWindow::on_btnExit_clicked()
{
    if (m_socket && m_socket->state() == QAbstractSocket::ConnectedState) {
        QJsonObject obj;
        obj.insert(QStringLiteral("type"), QStringLiteral("logout"));
        obj.insert(QStringLiteral("sender"), m_nickname);
        sendJson(obj);
    }

    if (m_socket && m_socket->state() != QAbstractSocket::UnconnectedState) {
        m_userExiting = true;
        m_socket->disconnectFromHost();
        return;
    }

    setLoggedIn(false);
    m_nickname.clear();
    ui->listUsers->clear();
    ui->editMessage->clear();
    ui->labTips->clear();
    ui->stackedWidget->setCurrentWidget(ui->pageLogin);
}

void MainWindow::on_btnSend_clicked()
{
    const QString text = ui->editMessage->text().trimmed();
    if (text.isEmpty() || !m_loggedIn)
        return;
    if (!m_socket || m_socket->state() != QAbstractSocket::ConnectedState)
        return;

    QJsonObject obj;
    obj.insert(QStringLiteral("type"), QStringLiteral("txt"));
    obj.insert(QStringLiteral("sender"), m_nickname);
    obj.insert(QStringLiteral("txt"), text);
    sendJson(obj);

    appendChat(QStringLiteral("%1：%2").arg(m_nickname, text), QStringLiteral("#1565c0"));
    ui->editMessage->clear();
    ui->editMessage->setFocus();
    qDebug().noquote() << QStringLiteral("[client] send: %1").arg(text);
}

void MainWindow::on_editMessage_returnPressed()
{
    on_btnSend_clicked();
}

void MainWindow::resetSocket()
{
    m_recvBuffer.clear();

    if (!m_socket)
        return;

    QTcpSocket *socket = m_socket;
    m_socket = nullptr;
    socket->disconnect(this);
    socket->abort();
    socket->deleteLater();
}

void MainWindow::sendJson(const QJsonObject &obj)
{
    if (!m_socket || m_socket->state() != QAbstractSocket::ConnectedState)
        return;

    m_socket->write(QJsonDocument(obj).toJson(QJsonDocument::Compact) + '\n');
    m_socket->flush();
}

void MainWindow::appendChat(const QString &text, const QString &color)
{
    const QString ts = QDateTime::currentDateTime().toString(QStringLiteral("HH:mm:ss"));
    const QString c = color.isEmpty() ? QStringLiteral("#333333") : color;
    ui->textChat->append(QStringLiteral("<span style='color:%1'>[%2] %3</span>")
                            .arg(c, ts, text.toHtmlEscaped()));
}

void MainWindow::setLoggedIn(bool loggedIn)
{
    m_loggedIn = loggedIn;
    ui->btnSend->setEnabled(loggedIn);
    ui->editMessage->setEnabled(loggedIn);
}
