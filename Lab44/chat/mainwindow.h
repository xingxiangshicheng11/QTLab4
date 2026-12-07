#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QString>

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

private:
    void doLogin(const QString &nickname, const QString &host);
    void appendChat(const QString &text, const QString &color = QString());
    void setLoggedIn(bool loggedIn);

    Ui::MainWindow *ui;
    bool m_loggedIn = false;
    QString m_nickname;
};
#endif // MAINWINDOW_H
