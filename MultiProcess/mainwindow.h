#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QProcess>
#include <QSharedMemory>
#include <QMainWindow>

namespace Ui {
class MainWindow;
}

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = 0);
    ~MainWindow();

private:
    /**
     * @brief Настройка сигналов-слотов
     */
    void connections();
    /**
     * @brief Активация кнопки старт
     * @param active
     */
    void startEnable(bool enable);


private slots:
    /**
     * @brief Запуск обособленного процесса
     */
    void onStartDetached();
    /**
     * @brief Запуск процесса и ожидание его завершения
     */
    void onExecute();
    /**
     * @brief Запуск дочернего процесса с возможностью взаимодействия
     */
    void onStart();
    /**
     * @brief onKill
     * @return
     */
    void onKill();
    /**
     * @brief Обработка ошибки старта
     */
    void onErrorStart(QProcess::ProcessError error);
    /**
     * @brief Обработка завершения процесса
     * @param exitCode
     * @param exitStatus
     */
    void onFinished(int exitCode, QProcess::ExitStatus exitStatus);
    /**
     * @brief Очистка строк состояния запуска
     */
    void clearExitStatus();
    /**
     * @brief Слот приема "стандартного вывода" от дочернего процесса
     */
    void onReadyReadStandardOutput();
    /**
     * @brief Отправка сообщения дочернему QTextStream
     */
    void sendToChild();
    /**
     * @brief Отправка сообщения дочернему строки и размера
     */
    void sendToChildStr();
    /**
     * @brief Создать сегмент shMemory
     */
    void createShMemory();
    /**
     * @brief Активировать кнопку ShMemory
     * @param enable
     */
    void shMemEnable(bool enable);
    /**
     * @brief Отключить ShMemory
     */
    void closeShMemory();
    /**
     * @brief Запись в разделяемую память
     */
    void writeToShMemory();
    /**
     * @brief Чтение из разделяемой памяти
     */
    void readFromShMemory();


private:
    Ui::MainWindow *ui;
    QProcess *prWthChild_;           //< Прооцесс взаимодействия с дочерним
    QSharedMemory *memory_;          //< Разделяемая память
};

#endif // MAINWINDOW_H
