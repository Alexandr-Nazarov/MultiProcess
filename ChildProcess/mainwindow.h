#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QSharedMemory>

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
     * @brief Чигналы-слоты
     */
    void connections();
    /**
     * @brief Отправка родительскому
     */
    void sendToParent();
    /**
     * @brief Прием данных от родительского процесса QTextStream
     */
    void receiveFromParentProcess();
    /**
     * @brief Прием данных от родительского процесса строки и размера
     */
    void receiveStrFromParentProcess();
    /**
     * @brief Активировать кнопку ShMemory
     * @param enable
     */
    void shMemEnable(bool enable);
    /**
     * @brief Подключиться к разделяемой памяти
     */
    void attachShMem();
    /**
     * @brief Отсоединение от разделяемой памяти
     */
    void disconnectShMem();
    /**
     * @brief Запись в разделяемую память
     */
    void writeToShMem();
    /**
     * @brief Чтение из разделяемой памяти
     */
    void readFromShMem();


private:
    Ui::MainWindow *ui;
    QSharedMemory *memory_;          //< Разделяемая память
};

#endif // MAINWINDOW_H
