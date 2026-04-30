#ifndef MAINWINDOW_H
#define MAINWINDOW_H
#include <QMainWindow>
#include<QTcpServer>
#include<QTcpSocket>
#include<QUdpSocket>
#include<Qlist>
#include<QComboBox>
#include<QLineEdit>
#include<QSpinBox>
#include<QPushButton>
#include<QTextEdit>
#include<QMap>
#include<QLabel>

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = 0);
    ~MainWindow();

private:
      //更新UI和手动创建UI的槽函数
    void setupUI();//UI界面入口
    void updateUi();//UI更新函数
    void appenlog(const QString&msg);
    void praseModbusFrame(const QByteArray&frame,QTcpSocket*socket);
    void prasePdu(const QByteArray&Pdu,QTcpSocket*socket);


    //UI控件
    QComboBox *m_modeCombo;
    QComboBox*m_deviceCombo;
    QLineEdit*m_ipEdit;
    QSpinBox*m_portSpin;
    QPushButton*m_startBtn;
    QPushButton*m_stopBtn;
    QPushButton*m_sendBtn;
    QPushButton*m_clearLogBtn;
    QLineEdit*m_sendEdit;
    QLineEdit*m_deviceName;//用户注册的本机设备名称
    QTextEdit*m_logEdit;
    //套接字指针
    QTcpServer*m_tcpServer;
   QList< QTcpSocket*>m_tcpClients;//服务器响应的客户端套接字数组
   QTcpSocket*m_tcpClient;//客户端套接字
    QUdpSocket*m_udpSocket;
    //辅助数据
    QMap<QTcpSocket*,QByteArray>m_buffer;//每个套接字的粘包缓冲区
    QMap<QString,QTcpSocket*>m_deviceMap;//设备注册的MAP容器
    int m_currentMode;//当前所用的模式

private slots:
    void onModeChanged(int index);
    void onStart();
    void onStop();
    void onNewconnection();
    void onSocketReadyread();
    void onSocketDisconnected();
    void onUdpReadread();
    void onSend();
    void onClearLog();

};

#endif // MAINWINDOW_H
