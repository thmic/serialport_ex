#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QSerialPort>
#include <QSerialPortInfo>
#include <QComboBox>
#include <QTextEdit>
#include <QPushButton>
#include <QLabel>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGroupBox>
#include <QMessageBox>
#include <QDateTime>
#include <QMenu>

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
    void refreshPorts();
    void openPort();
    void closePort();
    void sendData();
    void receiveData();
    void handleError(QSerialPort::SerialPortError error);
    void clearReceiveArea();
    void onPortSelected(int index);

private:
    void setupUI();
    void updateUIState(bool isOpen);
    void appendMessage(const QString &message, const QString &prefix = "接收");
    void showStatusMessage(const QString &message, int /*timeout*/ = 3000);

    // UI 控件
    QComboBox *m_portCombo;
    QComboBox *m_baudCombo;
    QComboBox *m_dataBitsCombo;
    QComboBox *m_stopBitsCombo;
    QComboBox *m_parityCombo;
    QPushButton *m_openBtn;
    QTextEdit *m_receiveEdit;
    QTextEdit *m_sendEdit;
    QPushButton *m_sendBtn;
    QLabel *m_statusLabel;

    // 串口对象
    QSerialPort *m_serialPort;

    // 状态变量
    bool m_isPortOpen;
};

#endif // MAINWINDOW_H
