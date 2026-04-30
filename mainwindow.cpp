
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
    //界面信号槽
    connect(m_modeCombo,static_cast<void(QComboBox::*)(int)>(&QComboBox::currentIndexChanged),
            this,&MainWindow::onModeChanged);
    connect(m_startBtn,&QPushButton::clicked,this,&MainWindow::onStart);
    connect(m_stopBtn,  &QPushButton::clicked, this, &MainWindow::onStop);
    connect(m_sendBtn,  &QPushButton::clicked, this, &MainWindow::onSend);
    connect(m_clearLogBtn, &QPushButton::clicked, this, &MainWindow::onClearLog);
}

MainWindow::~MainWindow()
{
    onStop();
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
    m_modeCombo->addItems({"TCP服务器","TCP客户端","UDP模式"});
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
void MainWindow::updateUi(){
    bool isServer=(m_currentMode==0);
    bool isClient=(m_currentMode==1);
    bool isUdp=(m_currentMode==2);
    //IP输入只在非服务器模式下显示
    m_ipEdit->setVisible(isClient||isUdp);
    //设备名称只在客户端模式下显示
    m_deviceName->setVisible(isClient);
    //服务器模式条件判断
    if(isServer){
        bool isRunning=(m_tcpServer&&m_tcpServer->isListening());
        m_startBtn->setText(isRunning?"已启动":"启动服务器");
        m_startBtn->setEnabled(!isRunning);
        m_stopBtn->setEnabled(isRunning);
    }
    //客户端模式
    else if(isClient){
        bool isConnected=(m_tcpClient&&m_tcpClient->state()==QAbstractSocket::ConnectedState);
        m_startBtn->setText(isConnected?"已连接":"连接");
        m_startBtn->setEnabled(!isConnected);
        m_stopBtn->setEnabled(isConnected);
        appenlog(QString("isConnected=%1, state=%2").arg(isConnected).arg(m_tcpClient ? m_tcpClient->state() : -1));
    }
    //UDP模式
    else{
        bool isBind=(m_udpSocket&&m_udpSocket->state()==QUdpSocket::BoundState);
        m_startBtn->setText(isBind?"已绑定":"绑定");
        m_startBtn->setEnabled(!isBind);
        m_stopBtn->setEnabled(isBind);
    }
    //发送按钮,仅在可通信时可用(模拟帧...)
    bool canSend=false;
    if(isServer){
        canSend=(m_tcpServer&&m_tcpServer->isListening());
        m_sendBtn->setEnabled(canSend);
    }
    else if(isClient){
        canSend=(m_tcpClient&&m_tcpClient->state()==QAbstractSocket::ConnectedState);
        m_sendBtn->setEnabled(canSend);
    }
    else{
        canSend=(m_udpSocket&&m_udpSocket->state()==QUdpSocket::BoundState);
        m_sendBtn->setEnabled(canSend);
    }
}

//日志区
void MainWindow::appenlog(const QString &msg){
    QString time=QDateTime::currentDateTime().toString();
    m_logEdit->append(QString("[%1]:""%2").arg(time).arg(msg));
}

//切换使用模式
void MainWindow::onModeChanged(int index){
    m_currentMode=index;
    onStop();
    updateUi();
}

//启动槽函数
void MainWindow::onStart(){
    quint16 port=static_cast<quint16>(m_portSpin->value());
    //模式
    switch(m_currentMode){
    case 0://tcp服务器
        if(m_tcpServer)return;
        m_tcpServer=new QTcpServer(this);
        connect(m_tcpServer,&QTcpServer::newConnection,this,&MainWindow::onNewconnection);
        if(!m_tcpServer->listen(QHostAddress::Any,port)){
            QString erro=m_tcpServer->errorString();
            appenlog(QString("服务器启动失败:%1").arg(erro));
        }else {
            appenlog(QString("服务器启动成功,端口为:%1").arg(port));
        }
        break;
    case 1://TCP客户端
        if(m_tcpClient)return;
        m_tcpClient=new QTcpSocket(this);
        connect(m_tcpClient,&QTcpSocket::readyRead,this,&MainWindow::onSocketReadyread);
        connect(m_tcpClient,&QTcpSocket::disconnected,this,&MainWindow::onSocketDisconnected);
        connect(m_tcpClient, &QTcpSocket::stateChanged, this, [this](){
             updateUi();
         });

        //错误处理
        connect(m_tcpClient,static_cast<void(QTcpSocket::*)(QAbstractSocket::SocketError)>
                ( &QTcpSocket::error),this,[this](){
            QString erro=m_tcpClient->errorString();
            appenlog(QString("客户端错误:%1").arg(erro));
            // 清理并置空
                     m_tcpClient->deleteLater();
                     m_tcpClient = nullptr;
                     updateUi();
        });
        //连接成功后,注册设备ID
        connect(m_tcpClient,&QTcpSocket::connected,this,[this](){
            appenlog("已连接到服务器");
            QString devName=m_deviceName->text();
            if (!devName.isEmpty()) {
                QByteArray pdu = "ID:" + devName.toUtf8();   // PDU 部分
                quint16 pduLen = static_cast<quint16>(pdu.size());   // 长度 = PDU 字节数
                QByteArray frame;
                //模拟MODbus帧
                // 事务 ID (2字节，大端，通常为0)
                frame.append(static_cast<char>(0x00));
                frame.append(static_cast<char>(0x00));
                // 协议 ID (2字节，大端，固定为0)
                frame.append(static_cast<char>(0x00));
                frame.append(static_cast<char>(0x00));
                // 长度字段 (2字节，大端，表示后续 PDU 的字节数)
                frame.append(static_cast<char>((pduLen >> 8) & 0xFF));
                frame.append(static_cast<char>(pduLen & 0xFF));
                // 单元 ID (1字节，设为0)
                frame.append(static_cast<char>(0x00));
                // 附加 PDU
                frame.append(pdu);
                // 发送
                m_tcpClient->write(frame);
                appenlog("已发送设备注册: " + devName);
            }
        });
        m_tcpClient->connectToHost(m_ipEdit->text(),port);
        appenlog(QString("正在连接:%1:%2").arg(m_ipEdit->text()).arg(port));

        break;
    case 2:
        if(m_udpSocket)return;
        m_udpSocket=new QUdpSocket(this);
        connect(m_udpSocket,&QUdpSocket::readyRead,this,&MainWindow::onUdpReadread);
        if(!m_udpSocket->bind(port)){
            appenlog("UDP绑定端口失败:"+m_udpSocket->errorString());
        }else{
            appenlog(QString("UDP绑定端口%1成功").arg(port));
        }
        break;
    } updateUi();
}

//停止按钮槽函数
void MainWindow::onStop(){
    switch(m_currentMode){
    case 0:
        if(m_tcpServer){
            m_tcpServer->close();
            //清理通信的套接字
            for(QTcpSocket*socket:m_tcpClients){
                socket->disconnectFromHost();
            socket->deleteLater();}
        }
        m_tcpClients.clear();
        m_deviceMap.clear();
        m_buffer.clear();
        m_deviceCombo->clear();
        m_deviceCombo->addItem("广播");
        delete m_tcpServer;
        m_tcpServer=nullptr;
        appenlog("tcp服务器已停止");
        break;updateUi();
        //客户端模式停止
        case 1:
            if(m_tcpClient){
                // 清理客户端对象，支持下次重新连接
                          m_tcpClient->deleteLater();
                          m_tcpClient = nullptr;
                      }
                      appenlog("客户端已停止");
            break;
            updateUi();
            //UDP模式
        case 2:
            if(m_udpSocket){
                m_udpSocket->close();
                delete m_udpSocket;
                m_udpSocket=nullptr;
                appenlog("udp模式已停止");
            }
            break;
    } updateUi();
}

//服务器模式下,有新客户端连接的槽函数
void MainWindow::onNewconnection(){
    while(m_tcpServer->hasPendingConnections()){
        QTcpSocket*client=m_tcpServer->nextPendingConnection();
        m_tcpClients.append(client);
        //每个客户端套接字都建立缓冲区
        m_buffer[client]=QByteArray();
        connect(client,&QTcpSocket::readyRead,this,&MainWindow::onSocketReadyread);
        connect(client,&QTcpSocket::disconnected,this,&MainWindow::onSocketDisconnected);
        connect(client,static_cast<void(QTcpSocket::*)(QAbstractSocket::SocketError)>(&QTcpSocket::error),
                this,[this,client](){
            appenlog("客户端错误"+client->errorString());
        });
        appenlog(QString("新客户端连接%1:%2").arg(client->peerAddress().toString()).arg(client->peerPort()));
    }
}

//TCP客户端断开连接的槽函数
void MainWindow::onSocketDisconnected(){
    //区分当前发射信号的套接字
    QTcpSocket*socket=qobject_cast<QTcpSocket*>(sender());
    //健壮性
    if(!socket)return;
    //服务器模式
    if(m_currentMode==0){
        m_tcpClients.removeOne(socket);
        //从设备映射中删除断开的套接字
        for(auto it=m_deviceMap.begin();it!=m_deviceMap.end();++it){
            if(it.value()==socket){
                m_deviceCombo->removeItem(m_deviceCombo->findText(it.key()));
                m_deviceMap.erase(it);

                break;
            }
        }
        m_buffer.remove(socket);
        appenlog("客户端已断开");
           updateUi();
        socket->deleteLater();
    }
    //客户端模式
    else{
        m_tcpClient->deleteLater();
        m_tcpClient=nullptr;
           updateUi();
        m_buffer.remove(socket);
        appenlog("与服务器断开");
    }
}

//TCP数据到达解析完整帧的接收函数
void MainWindow::onSocketReadyread(){
    QTcpSocket*socket=qobject_cast<QTcpSocket*>(sender());
    if(!socket)return;
    //追加数据到该socket的数据缓冲区
    m_buffer[socket].append(socket->readAll());
    //循环处理粘包的完整帧
    while(m_buffer[socket].size()>=7){
        quint16 len =qFromBigEndian<quint16>(m_buffer[socket].data()+4);
        //完整帧长度
        quint32 framelen=len+7;
        if(m_buffer[socket].size()<framelen)
        break;
        QByteArray frame=m_buffer[socket].left(framelen);
        m_buffer[socket].remove(0,framelen);
        //交给解析函数
        praseModbusFrame(frame,socket);
    }
}

//UDP数据到达,只做普通原始显示
void MainWindow::onUdpReadread(){
    QUdpSocket*socket=qobject_cast<QUdpSocket*>(sender());
    if(!socket)return;
    while(socket->hasPendingDatagrams()){
        QByteArray buf;
        buf.resize(socket->pendingDatagramSize());
        QHostAddress senderIP;
        quint16 senderPort;
        socket->readDatagram(buf.data(),buf.size(),&senderIP,&senderPort);
        QString Hex=buf.toHex().toUpper();
        appenlog(QString("UDP收到数据%1:%2:%3").arg((senderIP).toString()).arg(senderPort).arg(Hex));
    }
}

//MODbus TCP协议帧解析,含对用户注册处理
void MainWindow::praseModbusFrame(const QByteArray &frame, QTcpSocket *socket){
    if(frame.size()<7)return;
    //提取PDU
    QByteArray Pdu=frame.mid(7);
    //判断是否是特殊的注册消息
    if(Pdu.startsWith("ID:")){
        QString deviceId=Pdu.mid(3);
        if(!m_deviceMap.contains(deviceId)){
            m_deviceMap[deviceId]=socket;
            m_deviceCombo->addItem(deviceId);
            appenlog(QString("设备注册成功:%1").arg(deviceId));
        }
        return;
    }
    //普通MODbus帧,显示MBAP信息
    quint16 transId=qFromBigEndian<quint16>(frame.data());
    quint16 protoId=qFromBigEndian<quint16>(frame.data()+2);
    quint16 length=qFromBigEndian<quint16>(frame.data()+4);
    quint16 unitId=qFromBigEndian<quint16>(frame[6]);
    appenlog(QString("Modbus TCP 帧: 事务ID=%1 协议ID=%2 长度=%3 单元ID=%4")
             .arg(transId).arg(protoId).arg(length).arg(unitId));
    //解析PDU
    prasePdu(Pdu,socket);
}

//pdu解析,03/06
void MainWindow::prasePdu(const QByteArray &Pdu, QTcpSocket *socket){
    if(Pdu.isEmpty())return;
    quint8 func=static_cast<quint8>(Pdu[0]);
    switch (func){
    case 0x03://读03响应
        if(Pdu.size()>=2){
            quint8 byteCount=static_cast<quint8>(Pdu[1]);
            if(Pdu.size()>=2+byteCount){
                for(int i=0;i<byteCount;i+=2){
                    quint16 regVal=qFromBigEndian<quint16>(Pdu.data()+2+i);
                    appenlog(QString("寄存器的值为:%1").arg(regVal));
                }
            }else {
                appenlog("寄存器响应长度不足");
            }
        }
        break;
    case 0x06:
        if(Pdu.size()>=5){
            quint16 regAddr=qFromBigEndian<quint16>(Pdu.data()+1);
            quint16 regValue=qFromBigEndian<quint16>(Pdu.data()+3);
            appenlog(QString("寄存器首地址:%1: 值为:%2").arg(QString::number(regAddr,16)
                                                     .arg(regValue,16)));
        }else {
            appenlog("06响应长度不足");
        }
        break;
    default:
        appenlog(QString("未知功能码:").arg(func));
        break;
    }
}

//不同模式下的发送
void MainWindow::onSend(){
    QString hexStr=m_sendEdit->text().trimmed();
    if(hexStr.isEmpty())return;
    QByteArray data=QByteArray::fromHex(hexStr.toUtf8());
    if(data.isEmpty()){
        appenlog("无效16进制数据");
        return;
    }
    switch(m_currentMode){
    case 0:{//tcp服务器模式
        QString target=m_deviceCombo->currentText();
        if(target=="广播"){
            for(QTcpSocket*client:m_tcpClients){
                if(client->state()==QTcpSocket::ConnectedState)
                    client->write(data);
            }
            appenlog(QString("广播放送%1").arg(data.size()));
        }else{
            QTcpSocket*socket=m_deviceMap.value(target,nullptr);
            if(socket&&socket->state()==QTcpSocket::ConnectedState){
                socket->write(data);
                appenlog(QString("向设备:%1发送:%2").arg(target).arg(data.size()));
            }else{
                appenlog("设备:"+target+"不在线");
            }
        }break;
    }
    case 1://tcp客户端
        if(m_tcpClient&&m_tcpClient->state()==QTcpSocket::ConnectedState){
            m_tcpClient->write(data);
            appenlog(QString("发送数据%1").arg(data.size()));
        }else{
            appenlog("未连接服务器");
        }
        break;
    case 2://UDP模式
        if(m_udpSocket&&m_udpSocket->state()==QUdpSocket::BoundState){
            m_udpSocket->writeDatagram(data,QHostAddress(m_ipEdit->text()),m_portSpin->value());
            appenlog(QString("UDP 发送到 %1:%2 %3 字节")
                     .arg(m_ipEdit->text()).arg(m_portSpin->value()).arg(data.size()));
        }else {
           appenlog("UDP 未绑定");
        }
        break;
        m_sendEdit->clear();
    }
}
void MainWindow::onClearLog(){
    m_logEdit->clear();
}




