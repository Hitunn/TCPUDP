
#include "mainwindow.h"
#include "ui_mainwindow.h"
#include<QVBoxLayout>
#include<QHBoxLayout>
#include<QDateTime>
#include<QMessageBox>
#include<QtEndian>//大小端

MainWindow::MainWindow(QWidget *parent) :
    QMainWindow(parent),m_tcpClient(nullptr),m_tcpServer(nullptr),m_udpSocket(nullptr)
  ,m_currentMode(0)

{
    setupUI();//手控界面

}

MainWindow::~MainWindow()
{

}
//界面函数创建
void MainWindow:: setupUI(){
    //主窗口
    QWidget*central=new QWidget(this);
    setCentralWidget(central);
    QVBoxLayout *mainLayout=new QVBoxLayout;
    central->setLayout(mainLayout);
    //第一行//模式选择
    QHBoxLayout*modeLayout=new QHBoxLayout;
    modeLayout->addWidget(new QLabel("模式选择"));
    m_modeCombo=new QComboBox;
    m_modeCombo->addItems({"TCP服务器,TCP客户端,UDP模式"});
    modeLayout->addWidget(m_modeCombo);
    modeLayout->addStretch();
    mainLayout->addLayout(modeLayout);
    //第二行IP地址加端口
    QHBoxLayout*addrLayout=new QHBoxLayout;
    addrLayout->addWidget(new QLabel("Ip地址:"));
    m_ipEdit=new QLineEdit;//默认本地Ip
    m_ipEdit->setText("127.0.0.1");
    addrLayout->addWidget(m_ipEdit);
    m_portSpin=new QSpinBox;
    m_portSpin->setRange(1,65535);
    m_portSpin->setValue(502);//默认监听端口
    addrLayout->addWidget(m_portSpin);
    addrLayout->addStretch();
    mainLayout->addLayout(addrLayout);
    //控制按钮
    QHBoxLayout*btnLayout=new QHBoxLayout;
    m_startBtn=new QPushButton("启动");
    m_stopBtn=new QPushButton("停止");
    m_sendBtn=new QPushButton("发送");
    m_clearLogBtn=new QPushButton("清空日志");
    btnLayout->addWidget(m_startBtn);
    btnLayout->addWidget(m_stopBtn);
    btnLayout->addWidget(m_sendBtn);
    btnLayout->addWidget(m_clearLogBtn);
    btnLayout->addStretch();
    mainLayout->addLayout(btnLayout);
    //设备名输入,仅客户端展示
    QHBoxLayout*deviceNameLayout=new QHBoxLayout;
    deviceNameLayout->addWidget(new QLabel("本机名称:"));
    m_deviceName=new QLineEdit;
    m_deviceName->setPlaceholderText("例如PLC-1");
    deviceNameLayout->addWidget(m_deviceName);
    deviceNameLayout->addStretch();
    mainLayout->addLayout(deviceNameLayout);
    //目标设备+发送内容
    QHBoxLayout*sendLayout=new QHBoxLayout;
    sendLayout->addWidget(new QLabel("目标对象"));
    m_deviceCombo=new QComboBox;
    m_deviceCombo->addItem("广播");
    sendLayout->addWidget(m_deviceCombo);
    sendLayout->addWidget(new QLabel("发送16进制:"));
    m_sendEdit=new QLineEdit;
    m_sendEdit->setPlaceholderText("如000000001");//手动模拟一下MODBUSTCP真实帧,以便测试
    sendLayout->addWidget(m_sendEdit);
    mainLayout->addLayout(sendLayout);
    //日志区
    mainLayout->addWidget(new QLabel("日志"));
    m_logEdit=new QTextEdit;
    m_logEdit->setReadOnly(true);
    mainLayout->addWidget(m_logEdit);
























}


















