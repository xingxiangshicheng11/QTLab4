#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QString>
#include <QList>
#include <QHash>
#include <QByteArray>
#include <QJsonObject>
#include <QJsonDocument>
#include <QTcpServer>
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
    void on_btnToggle_clicked();
    void onNewConnection();
    void onClientReadyRead();
    void onClientDisconnected();

private:
    void startServer();
    void stopServer();
    void updateUi(bool running);
    void processLine(QTcpSocket *socket, const QByteArray &line);
    void handleLogin(QTcpSocket *socket, const QString &nickname);
    void handleLogout(QTcpSocket *socket);
    void handleText(QTcpSocket *socket, const QString &txt);
    void broadcastUserList(QTcpSocket *except = nullptr);
    void sendJson(QTcpSocket *target, const QJsonObject &obj);
    void broadcastJson(const QJsonObject &obj, QTcpSocket *except = nullptr);
    void broadcastRaw(const QByteArray &data, QTcpSocket *except = nullptr);
    void appendLog(const QString &msg, const QString &level = QStringLiteral("INFO"));

    Ui::MainWindow *ui;
    QTcpServer *m_server = nullptr;
    QList<QTcpSocket *> m_clients;
    QHash<QTcpSocket *, QByteArray> m_buffers;
    QHash<QTcpSocket *, QString> m_users;
    bool m_running = false;
};
#endif // MAINWINDOW_H
