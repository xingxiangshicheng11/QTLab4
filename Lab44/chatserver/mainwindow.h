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
    void on_btnToggle_clicked();

private:
    void appendLog(const QString &msg, const QString &level = QStringLiteral("INFO"));
    void setRunning(bool running);

    Ui::MainWindow *ui;
    bool m_running = false;
};
#endif // MAINWINDOW_H
