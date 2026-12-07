#include "mainwindow.h"
#include "ui_mainwindow.h"

#include <QCoreApplication>
#include <QDateTime>
#include <QDebug>
#include <QStringList>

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
        QString nickname = ui->editNickname->text().trimmed();
        if (nickname.isEmpty())
            nickname = QStringLiteral("访客");
        doLogin(nickname, ui->editHost->text().trimmed());
    }
}

MainWindow::~MainWindow()
{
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

    ui->labTips->clear();
    doLogin(nickname, host);
}

void MainWindow::on_btnExit_clicked()
{
    if (m_loggedIn)
        qDebug().noquote() << QStringLiteral("[client] %1 logout").arg(m_nickname);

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

    appendChat(QStringLiteral("%1：%2").arg(m_nickname, text), QStringLiteral("#1565c0"));
    ui->editMessage->clear();
    ui->editMessage->setFocus();
    qDebug().noquote() << QStringLiteral("[client] send: %1").arg(text);
}

void MainWindow::on_editMessage_returnPressed()
{
    on_btnSend_clicked();
}

void MainWindow::doLogin(const QString &nickname, const QString &host)
{
    m_nickname = nickname;
    setLoggedIn(true);

    ui->textChat->clear();
    ui->listUsers->clear();
    ui->listUsers->addItem(nickname);
    appendChat(QStringLiteral("欢迎 %1 进入聊天室（模拟登录 %2:8888）")
                   .arg(nickname, host),
               QStringLiteral("#888888"));

    ui->stackedWidget->setCurrentWidget(ui->pageChat);
    ui->editMessage->setFocus();
    qDebug().noquote()
        << QStringLiteral("[client] login nickname=%1 host=%2 port=8888")
               .arg(nickname, host);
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
