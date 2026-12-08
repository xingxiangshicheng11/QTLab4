#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QString>
#include <QStringList>
#include <QByteArray>
#include <QJsonObject>
#include <QTcpSocket>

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
    void on_btnLogin_clicked();
    void on_btnExit_clicked();
    void on_btnSend_clicked();
    void on_editMessage_returnPressed();

    void onSocketConnected();
    void onSocketDisconnected();
    void onSocketReadyRead();
    void onSocketError(QAbstractSocket::SocketError error);

private:
    void attemptConnect(const QString &host, const QString &nickname);
    void resetSocket();
    void processLine(const QByteArray &line);
    void updateUserList(const QStringList &users);
    void sendJson(const QJsonObject &obj);
    void appendChat(const QString &text, const QString &color = QString());
    void setLoggedIn(bool loggedIn);

    Ui::MainWindow *ui;
    QTcpSocket *m_socket = nullptr;
    QByteArray m_recvBuffer;
    QString m_pendingNickname;
    QString m_nickname;
    bool m_loggedIn = false;
    bool m_userExiting = false;
};
#endif // MAINWINDOW_H
