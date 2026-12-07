#include "mainwindow.h"
#include "ui_mainwindow.h"

#include <QCoreApplication>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);

    ui->stackedWidget->setCurrentWidget(ui->pageLogin);
    if (QCoreApplication::arguments().contains(QStringLiteral("--chat")))
        ui->stackedWidget->setCurrentWidget(ui->pageChat);
}

MainWindow::~MainWindow()
{
    delete ui;
}

void MainWindow::on_btnLogin_clicked()
{
    ui->stackedWidget->setCurrentWidget(ui->pageChat);
}

void MainWindow::on_btnExit_clicked()
{
    ui->stackedWidget->setCurrentWidget(ui->pageLogin);
}
