#include "mainwindow.h"
#include <QApplication>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , m_serialPort(new QSerialPort(this))
    , m_isPortOpen(false)
{
    setupUI();
    refreshPorts();
    
    // 连接信号槽
    connect(m_serialPort, &QSerialPort::readyRead, this, &MainWindow::receiveData);
    connect(m_serialPort, &QSerialPort::errorOccurred, this, &MainWindow::handleError);
    connect(m_openBtn, &QPushButton::clicked, this, [this]() {
        m_isPortOpen ? closePort() : openPort();
    });
    connect(m_sendBtn, &QPushButton::clicked, this, &MainWindow::sendData);
    connect(m_portCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), 
            this, &MainWindow::onPortSelected);
    
    // 设置初始状态
    updateUIState(false);
}

MainWindow::~MainWindow()
{
    if (m_serialPort && m_serialPort->isOpen()) {
        m_serialPort->close();
    }
}

void MainWindow::setupUI()
{
    // 设置窗口标题和大小
    setWindowTitle("串口调试工具 v1.0");
    resize(800, 600);
    
    // 创建中央widget
    QWidget *centralWidget = new QWidget(this);
    setCentralWidget(centralWidget);
    
    // 创建布局
    QVBoxLayout *mainLayout = new QVBoxLayout(centralWidget);
    
    // === 串口配置区域 ===
    QGroupBox *configGroup = new QGroupBox("串口配置", centralWidget);
    QHBoxLayout *configLayout = new QHBoxLayout(configGroup);
    
    // 串口选择
    configLayout->addWidget(new QLabel("串口:"));
    m_portCombo = new QComboBox();
    m_portCombo->setMinimumWidth(150);
    configLayout->addWidget(m_portCombo);
    
    // 波特率
    configLayout->addWidget(new QLabel("波特率:"));
    m_baudCombo = new QComboBox();
    // 设置常用标准波特率（这些是大多数串口设备都支持的）
    m_baudCombo->addItems({"1200", "2400", "4800", "9600", "19200", "38400", 
                          "57600", "115200", "230400", "460800", "921600"});
    m_baudCombo->setCurrentText("9600");
    m_baudCombo->setMinimumWidth(100);
    configLayout->addWidget(m_baudCombo);
    
    // 数据位
    configLayout->addWidget(new QLabel("数据位:"));
    m_dataBitsCombo = new QComboBox();
    m_dataBitsCombo->addItems({"5", "6", "7", "8"});
    m_dataBitsCombo->setCurrentText("8");
    m_dataBitsCombo->setMinimumWidth(80);
    configLayout->addWidget(m_dataBitsCombo);
    
    // 停止位
    configLayout->addWidget(new QLabel("停止位:"));
    m_stopBitsCombo = new QComboBox();
    m_stopBitsCombo->addItems({"1", "1.5", "2"});
    m_stopBitsCombo->setCurrentText("1");
    m_stopBitsCombo->setMinimumWidth(80);
    configLayout->addWidget(m_stopBitsCombo);
    
    // 校验位
    configLayout->addWidget(new QLabel("校验:"));
    m_parityCombo = new QComboBox();
    m_parityCombo->addItems({"无校验", "奇校验", "偶校验"});
    m_parityCombo->setCurrentText("无校验");
    m_parityCombo->setMinimumWidth(100);
    configLayout->addWidget(m_parityCombo);
    
    configLayout->addStretch();
    mainLayout->addWidget(configGroup);
    
    // 打开/关闭按钮
    m_openBtn = new QPushButton("打开串口");
    m_openBtn->setMinimumHeight(35);
    m_openBtn->setStyleSheet("font-size: 14px; font-weight: bold;");
    mainLayout->addWidget(m_openBtn, 0, Qt::AlignCenter);
    
    // === 数据接收区域 ===
    QGroupBox *receiveGroup = new QGroupBox("数据接收", centralWidget);
    QVBoxLayout *receiveLayout = new QVBoxLayout(receiveGroup);
    
    m_receiveEdit = new QTextEdit();
    m_receiveEdit->setReadOnly(true);
    m_receiveEdit->setPlaceholderText("接收数据显示区域...");
    receiveLayout->addWidget(m_receiveEdit);
    
    mainLayout->addWidget(receiveGroup);
    
    // === 数据发送区域 ===
    QGroupBox *sendGroup = new QGroupBox("数据发送", centralWidget);
    QVBoxLayout *sendLayout = new QVBoxLayout(sendGroup);
    
    m_sendEdit = new QTextEdit();
    m_sendEdit->setPlaceholderText("请输入要发送的数据...");
    m_sendEdit->setMaximumHeight(100);
    sendLayout->addWidget(m_sendEdit);
    
    m_sendBtn = new QPushButton("发送数据");
    m_sendBtn->setMinimumHeight(35);
    m_sendBtn->setStyleSheet("font-size: 14px; font-weight: bold;");
    sendLayout->addWidget(m_sendBtn, 0, Qt::AlignRight);
    
    mainLayout->addWidget(sendGroup);
    
    // === 状态栏 ===
    m_statusLabel = new QLabel("就绪");
    m_statusLabel->setStyleSheet("color: gray; font-style: italic;");
    mainLayout->addWidget(m_statusLabel);
    
    // 设置右键菜单
    m_receiveEdit->setContextMenuPolicy(Qt::CustomContextMenu);
    connect(m_receiveEdit, &QWidget::customContextMenuRequested, this, [this](const QPoint &pos) {
        QMenu *menu = new QMenu(this);
        QAction *copyAction = menu->addAction("复制");
        QAction *clearAction = menu->addAction("清空接收区");
        QAction *selectedAction = menu->exec(m_receiveEdit->mapToGlobal(pos));
        
        if (selectedAction == copyAction) {
            m_receiveEdit->copy();
        } else if (selectedAction == clearAction) {
            clearReceiveArea();
        }
        
        menu->deleteLater();
    });
}

void MainWindow::refreshPorts()
{
    m_portCombo->clear();
    
    const QList<QSerialPortInfo> ports = QSerialPortInfo::availablePorts();
    if (ports.isEmpty()) {
        m_portCombo->addItem("无可用串口");
        m_portCombo->setEnabled(false);
        return;
    }
    
    m_portCombo->setEnabled(true);
    for (const QSerialPortInfo &port : ports) {
        QString portName = port.portName();
        QString description = port.description();
        if (!description.isEmpty()) {
            portName += " (" + description + ")";
        }
        m_portCombo->addItem(portName, port.systemLocation());
    }
}

void MainWindow::openPort()
{
    // 检查是否选择了串口
    if (m_portCombo->count() == 0 || m_portCombo->currentText() == "无可用串口") {
        QMessageBox::warning(this, "错误", "请先选择串口");
        return;
    }
    
    // 获取选中的串口
    QString portName = m_portCombo->currentData().toString();
    if (portName.isEmpty()) {
        // 如果没有存储systemLocation，使用portName
        portName = m_portCombo->currentText();
        // 移除描述部分
        int parenIndex = portName.indexOf('(');
        if (parenIndex != -1) {
            portName = portName.left(parenIndex).trimmed();
        }
    }
    
    m_serialPort->setPortName(portName);
    
    // 设置波特率
    bool ok;
    int baudRate = m_baudCombo->currentText().toInt(&ok);
    if (!ok) {
        QMessageBox::warning(this, "错误", "波特率设置无效");
        return;
    }
    m_serialPort->setBaudRate(baudRate);
    
    // 设置数据位
    int dataBits = m_dataBitsCombo->currentText().toInt(&ok);
    if (!ok) {
        QMessageBox::warning(this, "错误", "数据位设置无效");
        return;
    }
    m_serialPort->setDataBits(static_cast<QSerialPort::DataBits>(dataBits));
    
    // 设置停止位
    QString stopBitsStr = m_stopBitsCombo->currentText();
    if (stopBitsStr == "1") {
        m_serialPort->setStopBits(QSerialPort::OneStop);
    } else if (stopBitsStr == "1.5") {
        m_serialPort->setStopBits(QSerialPort::OneAndHalfStop);
    } else if (stopBitsStr == "2") {
        m_serialPort->setStopBits(QSerialPort::TwoStop);
    }
    
    // 设置校验位
    QString parityStr = m_parityCombo->currentText();
    if (parityStr == "无校验") {
        m_serialPort->setParity(QSerialPort::NoParity);
    } else if (parityStr == "奇校验") {
        m_serialPort->setParity(QSerialPort::OddParity);
    } else if (parityStr == "偶校验") {
        m_serialPort->setParity(QSerialPort::EvenParity);
    }
    
    // 尝试打开串口
    if (!m_serialPort->open(QIODevice::ReadWrite)) {
        QString errorMsg = "打开串口失败: " + m_serialPort->errorString();
        QMessageBox::warning(this, "错误", errorMsg);
        return;
    }
    
    m_isPortOpen = true;
    QString successMsg = QString("串口 %1 已打开，波特率: %2")
                        .arg(m_portCombo->currentText().split('(').first())
                        .arg(baudRate);
    appendMessage(successMsg, "系统");
    showStatusMessage(successMsg);
    updateUIState(true);
}

void MainWindow::closePort()
{
    if (m_serialPort->isOpen()) {
        m_serialPort->close();
        m_isPortOpen = false;
        appendMessage("串口已关闭", "系统");
        showStatusMessage("串口已关闭");
        updateUIState(false);
    }
}

void MainWindow::sendData()
{
    if (!m_isPortOpen) {
        return;
    }
    
    QString sendData = m_sendEdit->toPlainText().trimmed();
    if (sendData.isEmpty()) {
        return;
    }
    
    QByteArray data = sendData.toUtf8();
    qint64 bytesWritten = m_serialPort->write(data);
    
    if (bytesWritten == -1) {
        QMessageBox::warning(this, "错误", "发送失败: " + m_serialPort->errorString());
        return;
    }
    
    // 显示发送内容
    appendMessage(sendData, "发送");
    
    // 清空输入框
    m_sendEdit->clear();

}

void MainWindow::receiveData()
{
    qDebug() << ">>> receiveData() triggered!";  // 添加这行
    
    if (!m_serialPort->isOpen()) {
        qDebug() << "!!! Port not open";
        return;
    }
    
    QByteArray data = m_serialPort->readAll();
    qDebug() << "Bytes available:" << data.size();  // 添加这行
    qDebug() << "Raw data:" << data.toHex();        // 十六进制显示
    
    if (!data.isEmpty()) {
        QString receivedText = QString::fromUtf8(data);
        appendMessage(receivedText, "接收");
    } else {
        qDebug() << "!!! Data is empty";
    }
}

void MainWindow::handleError(QSerialPort::SerialPortError error)
{
    if (error == QSerialPort::NoError) {
        return;
    }
    
    QString errorMsg;
    switch (error) {
    case QSerialPort::DeviceNotFoundError:
        errorMsg = "设备未找到";
        break;
    case QSerialPort::PermissionError:
        errorMsg = "权限不足，请检查权限";
        break;
    case QSerialPort::ResourceError:
        errorMsg = "串口已被其他程序占用";
        break;
    default:
        errorMsg = m_serialPort->errorString();
        break;
    }
    
    QMessageBox::warning(this, "串口错误", "串口错误: " + errorMsg);
    
    // 如果是严重错误，关闭串口
    if (error != QSerialPort::TimeoutError) {
        closePort();
    }
}

void MainWindow::clearReceiveArea()
{
    m_receiveEdit->clear();
}

void MainWindow::onPortSelected(int index)
{
    Q_UNUSED(index);
    // 保持标准波特率列表，因为大多数串口设备都支持这些标准波特率
    // 如果需要根据具体设备动态调整，可以在未来版本中实现
}

void MainWindow::updateUIState(bool isOpen)
{
    // 配置区域
    m_portCombo->setEnabled(!isOpen);
    m_baudCombo->setEnabled(!isOpen);
    m_dataBitsCombo->setEnabled(!isOpen);
    m_stopBitsCombo->setEnabled(!isOpen);
    m_parityCombo->setEnabled(!isOpen);
    
    // 按钮状态
    m_openBtn->setText(isOpen ? "关闭串口" : "打开串口");
    if (isOpen) {
        m_openBtn->setStyleSheet("background-color: #ff6b6b; color: white; font-size: 14px; font-weight: bold;");
    } else {
        m_openBtn->setStyleSheet("font-size: 14px; font-weight: bold;");
    }
    
    // 发送区域
    m_sendEdit->setEnabled(isOpen);
    m_sendBtn->setEnabled(isOpen);
}

void MainWindow::appendMessage(const QString &message, const QString &prefix)
{
    if (message.isEmpty()) {
        return;
    }
    
    QString timestamp = QDateTime::currentDateTime().toString("hh:mm:ss");
    QString formattedMessage = QString("[%1] %2: %3")
                              .arg(timestamp)
                              .arg(prefix)
                              .arg(message);
    
    // 添加到接收区
    m_receiveEdit->append(formattedMessage);
    
    // 自动滚动到底部
    QTextCursor cursor = m_receiveEdit->textCursor();
    cursor.movePosition(QTextCursor::End);
    m_receiveEdit->setTextCursor(cursor);
    
    // 限制行数（最多5000行）
    QTextDocument *doc = m_receiveEdit->document();
    if (doc->blockCount() > 5000) {
        QTextCursor removeCursor(doc);
        removeCursor.select(QTextCursor::LineUnderCursor);
        removeCursor.removeSelectedText();
    }
}

void MainWindow::showStatusMessage(const QString &message, int /*timeout*/)
{
    m_statusLabel->setText(message);
    // 这里可以添加定时器来自动清除状态消息
}
