#include <QDebug>
#include <QByteArray>
#include <QFile>
#include <iostream>
#include <QTextStream>
#include <QBuffer>
#include "mainwindow.h"
#include "ui_mainwindow.h"

//-------------------------------------------------------------------
//
MainWindow::MainWindow(QWidget *parent) :
    QMainWindow(parent),
    ui(new Ui::MainWindow),
    memory_(new QSharedMemory("myMemory",this))
{
    ui->setupUi(this);
    ui->disconnectShButton->setEnabled(false);
    connections();
}

//-------------------------------------------------------------------
//
MainWindow::~MainWindow()
{
    delete ui;
}

//-------------------------------------------------------------------
//
void MainWindow::connections()
{
    connect (ui->sendButton, &QPushButton::clicked, this, &MainWindow::sendToParent);
    connect (ui->catchButton, &QPushButton::clicked, this, &MainWindow::receiveFromParentProcess);
    connect (ui->catchButtonStr, &QPushButton::clicked, this, &MainWindow::receiveStrFromParentProcess);
    //разделяемая память
    connect (ui->connectShButton, &QPushButton::clicked, this, &MainWindow::attachShMem);
    connect (ui->disconnectShButton, &QPushButton::clicked, this, &MainWindow::disconnectShMem);
    connect (ui->write, &QPushButton::clicked, this, &MainWindow::writeToShMem);
    connect (ui->read, &QPushButton::clicked, this, &MainWindow::readFromShMem);
}

//-------------------------------------------------------------------
//
void MainWindow::sendToParent()
{
    QString str = ui->sendEdit->toPlainText() + '\n';   // !!!!!  "\n"
    QByteArray bArr = str.toUtf8();

    //std::cout.write(bArr.data(), bArr.size());        //
    //std::cout.flush();                                //или std::cout << bArr.date();

    //--через QTextStream
    QTextStream stream(stdout);
    stream.setCodec("UTF-8");
    stream << bArr;
    stream.flush();
}

//-------------------------------------------------------------------
//
void MainWindow::receiveFromParentProcess()
{
    QTextStream stream (stdin);
    stream.setCodec("UTF-8");
    QString str, time;


    //  strAll = stream.readAll();
    //  while (!stream.atEnd())
    {
        //   QString str;
        stream >> str >> time;
        // str = stream.readLine();
        //  strAll.append(str);
    }
    ui->reseiveEdit->setText(time + ": " + str);
}

//-------------------------------------------------------------------
//
void MainWindow::receiveStrFromParentProcess()
{
    QFile file;
    bool b =file.open(stdin, QIODevice::ReadOnly | QIODevice::Unbuffered);  //важно

    if (!b) return;

    int size;
    file.read(reinterpret_cast<char*>(&size), sizeof(size));
    char* str = new char[size + 1];
    file.read(str, size);
    str[size] = '\0';
    ui->reseiveEditStr->setText(QString::fromUtf8(str));
}

//-------------------------------------------------------------------
//
void MainWindow::shMemEnable(bool enable)
{
    ui->connectShButton->setEnabled(enable);
    ui->disconnectShButton->setEnabled(!enable);
}

//-------------------------------------------------------------------
//
void MainWindow::attachShMem()
{
    bool b = memory_->attach();
    if (b)
        shMemEnable(false);
}

//-------------------------------------------------------------------
//
void MainWindow::disconnectShMem()
{

    bool b = memory_->detach();
    shMemEnable(true);
}

//-------------------------------------------------------------------
//
void MainWindow::writeToShMem()
{
    if (!memory_ || !memory_->isAttached()) return;

    QBuffer buffer;
    buffer.open(QBuffer::WriteOnly);
    QDataStream stream(&buffer);
    stream.setVersion(QDataStream::Qt_5_10);

    stream << ui->writeShEdit->text();
    int size = buffer.size();

    memory_->lock();
    QByteArray bArr = buffer.data();
    char *source = bArr.data();
    char *dest = static_cast<char*>(memory_->data());
    memcpy(dest, source, size);

    memory_->unlock();
    buffer.close();
}

//-------------------------------------------------------------------
//
void MainWindow::readFromShMem()
{
    if (!memory_ || !memory_->isAttached()) return;

    QBuffer buffer;

    QDataStream stream(&buffer);
    stream.setVersion(QDataStream::Qt_5_10);

    memory_->lock();
    int size  = memory_->size();
    char *mem = static_cast<char*>(memory_->data());
    QByteArray bArr (mem, size);

    buffer.setData(bArr);
    buffer.open(QBuffer::ReadOnly);

    QString str;
    stream >> str;
    ui->readShEdit->setText(str);

    memory_->unlock();
    buffer.close();
}
