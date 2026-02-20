#include <QDebug>
#include <QMessageBox>
#include <QByteArray>
#include <QTextStream>
#include <QTime>
#include <QBuffer>
#include <iostream>
#include "mainwindow.h"
#include "ui_mainwindow.h"

//-------------------------------------------------------------------
//
MainWindow::MainWindow(QWidget *parent) :
    QMainWindow(parent),
    ui(new Ui::MainWindow),
    prWthChild_(new QProcess(this)),
    memory_(new QSharedMemory("myMemory",this))
{
    ui->setupUi(this);
    connections();
    ui->programName->addItems({"mspaint.exe", "calc.exe", "cmd.exe", "notepad.exe", "childProcess.exe"});
    startEnable(true);
}

//-------------------------------------------------------------------
//
MainWindow::~MainWindow()
{
    delete ui;
}

//-------------------------------------------------------------------
//
void MainWindow::connections(){
    connect(ui->startDetached, &QPushButton::clicked, this, &MainWindow::onStartDetached);
    connect(ui->execute, &QPushButton::clicked, this, &MainWindow::onExecute);
    connect(ui->executWithParams, &QPushButton::clicked, this, &MainWindow::onExecute);

    //взаимодействие с дочерним
    connect (ui->start, &QPushButton::clicked, this, &MainWindow::onStart);
    connect (ui->kill, &QPushButton::clicked, this, &MainWindow::onKill);
    connect (prWthChild_, &QProcess::errorOccurred, this, &MainWindow::onErrorStart);
    connect (prWthChild_, SIGNAL(finished(int,QProcess::ExitStatus)), this, SLOT(onFinished(int, QProcess::ExitStatus))); //только в старом стиле

    //обмен данными с дочерним
    connect (prWthChild_, &QProcess::readyReadStandardOutput, this, &MainWindow::onReadyReadStandardOutput);
    connect (ui->sendToChild, &QPushButton::clicked, this, &MainWindow::sendToChild);
    connect (ui->sendToClStr, &QPushButton::clicked, this, &MainWindow::sendToChildStr);

    //разделяемая память
    connect (ui->createShMem, &QPushButton::clicked, this, &MainWindow::createShMemory);
    connect (ui->exitShMem, &QPushButton::clicked, this, &MainWindow::closeShMemory);
    connect (ui->write, &QPushButton::clicked, this, &MainWindow::writeToShMemory);
    connect (ui->read, &QPushButton::clicked, this, &MainWindow::readFromShMemory);
}

//-------------------------------------------------------------------
//
void MainWindow::startEnable(bool enable)
{
    ui->start->setEnabled(enable);
    ui->kill->setEnabled(!enable);
}

//-------------------------------------------------------------------
//
void MainWindow::onStartDetached()
{
    QStringList strList = ui->arguments->text().split(" ");
    bool success = QProcess::startDetached(ui->programName->currentText(), strList);
    ui->success->setText(success ? "Успешно" : "Не удалось открыть приложение");
}

//-------------------------------------------------------------------
//
void MainWindow::onExecute()
{
    QString command (ui->programName->currentText());
    if (sender()->objectName() == "executWithParams")
       command += " " + ui->arguments->text();

    QProcess process;

    int success= process.execute(command);
    switch (success) {
    case -2:
        ui->success->setText("Process cannot be started");
        break;
    case -1:
        ui->success->setText("Process crashed");
        break;
    default:
        ui->success->setText("Process code: " + QString::number(success));
        break;
    }
}

//-------------------------------------------------------------------
//
void MainWindow::onStart()
{
   // prWthChild_.setProgram(ui->programName->currentText());
   // prWthChild_.setArguments(ui->arguments->text().split(" "));
    clearExitStatus();
    startEnable(false);
    prWthChild_->start(ui->programName->currentText(), QStringList(ui->arguments->text().split(" ")), QIODevice::ReadWrite);
    //prWthChild_->waitForFinished(5000);
    bool success =  prWthChild_->waitForStarted();
    ui->exitCode->setText(success ? "Успешный запуск" : "Ошибка запуска");
}

//-------------------------------------------------------------------
//
void MainWindow::onKill()
{
    prWthChild_->kill();
    startEnable(true);
}

//-------------------------------------------------------------------
//
void MainWindow::onErrorStart(QProcess::ProcessError error)
{
    QString errorStr;
    switch (error) {
    case QProcess::FailedToStart:
            errorStr = "Не удалось запустить процесс. "
                       "Либо вызываемая программа отсутствует, либо у вас не хватает прав для её запуска.";
        break;
    case QProcess::Crashed:
        errorStr ="Процесс аварийно завершился через некоторое время после успешного запуска.";
        break;
    case QProcess::Timedout:
        errorStr ="Последняя вызванная функция waitFor... () завершилась по таймауту. "
                  "Состояние QProcess не изменилось, и вы можете попробовать вызвать waitFor... () ещё раз.";
        break;
    case QProcess::WriteError:
        errorStr ="Произошла ошибка при попытке записи в процесс. "
                  "Например, процесс может быть не запущен, или он мог закрыть канал ввода.";
        break;
    case QProcess::ReadError:
        errorStr ="Произошла ошибка при попытке чтения из процесса. Например, процесс может быть не запущен.";
        break;
    case QProcess::UnknownError:
        errorStr ="Произошла неизвестная ошибка. Это значение возвращается функцией error() по умолчанию.";
        break;
    default:
        break;
    }

    QMessageBox::warning(this, "Ошибка запуска процесса", errorStr);
    startEnable(true);
}

//-------------------------------------------------------------------
//
void MainWindow::onFinished(int exitCode, QProcess::ExitStatus exitStatus)
{
    startEnable(true);
    ui->exitCode->setText(QString::number(exitCode));
    ui->exitStatus->setText(exitStatus == QProcess::ExitStatus::NormalExit ? "Normal exit" : "Crashed");

}

//-------------------------------------------------------------------
//
void MainWindow::clearExitStatus()
{
    ui->exitCode->clear();
    ui->exitStatus->clear();
}

//-------------------------------------------------------------------
//
void MainWindow::onReadyReadStandardOutput()
{
    QByteArray bArr = prWthChild_->readAllStandardOutput();
    QTextStream stream (bArr);
    stream.setCodec("UTF-8");
    ui->reseiveEdit->setText(stream.readAll());
}

//-------------------------------------------------------------------
//
void MainWindow::sendToChild()
{
   // QString str = ui->sendEdit->toPlainText() /*+ '\n'*/;      // !!!!!  "\n" //через textEdit многострочный никак не получилось
    QString str = ui->sendEdit->text();
    QString time = QTime::currentTime().toString();

   // QByteArray bArr = str.toUtf8();

    QTextStream streamOut(prWthChild_);
    streamOut.setCodec("UTF-8");
    streamOut << str <<' ' << time << '\n' << flush;
   // streamOut << bArr;
   // streamOut << ui->sendEdit->toPlainText() <<'\n';
   // streamOut.flush();
   // ui->exitStatus->setText("Передано байт: " + QString::number(bArr.size()));

  //  quint64 ret = prWthChild_->write(bArr);
    //  ui->exitStatus->setText("Передано байт: " + QString::number(ret);
}

//-------------------------------------------------------------------
//
void MainWindow::sendToChildStr()
{
    QString str = ui->sendEditStr->text() + '\n';  // !!! "\n"
    QByteArray bArr = str.toUtf8();

    const char *ch = bArr.data();
    int num = strlen(ch);

    prWthChild_->write(reinterpret_cast<char*>(&num), sizeof(num));

    prWthChild_->write(ch, bArr.size());
}

//-------------------------------------------------------------------
//
void MainWindow::createShMemory()
{
    shMemEnable(false);
    bool b = memory_->create(1024);
    ui->exitStatus->setText(b ? "Выделена разделяемая память" : "Разделяемая память уже существует");

}

//-------------------------------------------------------------------
//
void MainWindow::shMemEnable(bool enable)
{
    ui->createShMem->setEnabled(enable);
    ui->exitShMem->setEnabled(!enable);
}

//-------------------------------------------------------------------
//
void MainWindow::closeShMemory()
{
    bool b = memory_->detach();
    ui->exitStatus->setText(b ? "Разделяемая память отсоединена" : "Разделяемая память или не присоединена или заблокирована");
    shMemEnable(true);
}

//-------------------------------------------------------------------
//простая структура
//void MainWindow::writeToShMemory()
//{
//    if (!memory_ || !memory_->isAttached()) return;

//    if (memory_->lock())
//    {
//    QString str = ui->writeEdit->text();
//   // const char* cStr = str.toStdString().c_str();
//    //получение указателя на начало блока разделяемой памяти
//    void *ptr = memory_->data();
//    char *pView = static_cast<char*>(ptr);
//    //получение указателя на строку данных
//    QByteArray bArr = str.toUtf8();
//    char *source = bArr.data();
//    //копирование данных в разделяемую память
//    strcpy(pView, source);
//    memory_->unlock();
//    }
//}

//-------------------------------------------------------------------
//простая структура
//void MainWindow::readFromShMemory()
//{
//    if (!memory_ || !memory_->isAttached()) return;

//    if (memory_->lock())
//    {
//        //получение указателя на начало общей памяти
//        void *ptr = memory_->data();
//        char *pView = static_cast<char*>(ptr);
//        //получение данных из общей памяти
//        QString str;
//        str = QString::fromUtf8(pView);
//        ui->readEdit->setText(str);

//        memory_->unlock();
//    }
//}

//-------------------------------------------------------------------
//для сложных структур
void MainWindow::writeToShMemory()
{
    if (!memory_ || !memory_->isAttached()) return;

    QBuffer buffer;
    buffer.open(QBuffer::WriteOnly);
    QDataStream stream(&buffer);
    stream.setVersion(QDataStream::Qt_5_10);

    stream << ui->writeEdit->text();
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
//для сложных структур
void MainWindow::readFromShMemory()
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
    ui->readEdit->setText(str);

    memory_->unlock();
    buffer.close();

}

