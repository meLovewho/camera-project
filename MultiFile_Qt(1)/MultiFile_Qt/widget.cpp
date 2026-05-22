#include "widget.h"
#include <QIcon>
#include <QPalette>
#include <QDebug>
#include <QPainter>
#include <cstdio>
#include <unistd.h>

Widget::Widget(QWidget *parent)
    : QWidget(parent), m_isRecording(false), m_isBusy(false), m_fpsCount(0), m_recSeconds(0)
{
//    this->setFixedSize(800, 480);
    this->setFixedSize(552, 368);
    this->setWindowFlags(Qt::FramelessWindowHint);
    this->setAttribute(Qt::WA_OpaquePaintEvent);
    this->setAttribute(Qt::WA_NoSystemBackground, false);

    m_maskWidget = new QWidget(this);
//    m_maskWidget->setGeometry(680, 0, 120, 480);
    m_maskWidget->setGeometry(432, 0, 120, 368);
    m_maskWidget->setAutoFillBackground(true);
    QPalette pal = m_maskWidget->palette();
//    pal.setColor(QPalette::Window, QColor(0, 0, 0, 0));
    m_maskWidget->setStyleSheet("background-color: transparent;");
    m_maskWidget->setPalette(pal);

    // --- OSD 位置调整：FPS 在上，REC 在下 ---
    m_fpsLabel = new QLabel(this);
    m_fpsLabel->setText("FPS: 0");
    m_fpsLabel->setStyleSheet("color: #00FF00; font: bold 22px; background: transparent;");
    m_fpsLabel->setGeometry(20, 10, 150, 30);
    m_fpsLabel->show();

    m_redDot = new QLabel(this);
//    m_redDot->setGeometry(20, 52, 12, 12);
    m_redDot->setGeometry(20, 42, 12, 12);
    m_redDot->setStyleSheet("background-color: red; border-radius: 6px;");
    m_redDot->hide();

    m_recLabel = new QLabel(this);
    m_recLabel->setText("REC 00:00");
    m_recLabel->setStyleSheet("color: red; font: bold 22px; background: transparent;");
    /*m_recLabel->setGeometry(38, 45, 180, 30);*/ // 宽度拓宽以容纳时间
    m_recLabel->setGeometry(38, 35, 180, 30);
    m_recLabel->hide();

    m_tipLabel = new QLabel(this);
    /*m_tipLabel->setGeometry(0, 420, 450, 30);*/ // 放在左下角
    m_tipLabel->setGeometry(0, 315, 400, 30);
    m_tipLabel->setStyleSheet("color: #FFFFFF; background-color: rgba(0, 0, 0, 160); "
                              "border-radius: 8px; padding-left: 12px; font: bold 18px;");
    m_tipLabel->hide(); // 初始隐藏

    m_fpsTimer = new QTimer(this);
    connect(m_fpsTimer, &QTimer::timeout, this, &Widget::updateFps);
    m_fpsTimer->start(1000);

    m_captureBtn = new QPushButton(m_maskWidget);
    m_recordBtn = new QPushButton(m_maskWidget);
    m_exitBtn = new QPushButton(m_maskWidget);

    m_captureBtn->setFixedSize(64, 64);
    m_recordBtn->setFixedSize(64, 64);
    m_exitBtn->setFixedSize(64, 64);
    m_captureBtn->setIcon(QIcon(":/Image/camera.svg"));
    m_captureBtn->setIconSize(QSize(44, 44));
    m_recordBtn->setIcon(QIcon(":/Image/video.svg"));
    m_recordBtn->setIconSize(QSize(44, 44));
    m_exitBtn->setIcon(QIcon(":/Image/exit.svg"));
    m_exitBtn->setIconSize(QSize(44, 44));

//    m_captureBtn->move(20, 60);
//    m_recordBtn->move(20, 200);
//    m_exitBtn->move(20, 340);
    m_captureBtn->move(28, 45);
    m_recordBtn->move(28, 145);
    m_exitBtn->move(28, 245);

    m_btnStyle = "QPushButton { background-color: transparent; border: none; border-radius: 32px; }"
                 "QPushButton:pressed { background-color: rgba(255,255,255,80); }";

    m_captureBtn->setStyleSheet(m_btnStyle);
    m_recordBtn->setStyleSheet(m_btnStyle);
    m_exitBtn->setStyleSheet(m_btnStyle);

    connect(m_captureBtn, &QPushButton::clicked, this, &Widget::onCaptureClicked);
    connect(m_recordBtn, &QPushButton::clicked, this, &Widget::onRecordClicked);
    connect(m_exitBtn, &QPushButton::clicked, this, &Widget::onExitClicked);

    m_camera = new CameraCapture();
    connect(m_camera, &CameraCapture::previewFrameUpdated, this, &Widget::updatePreview);
    m_camera->startCamera();

    // 【新增】：实例化泰山派 MPU6050 采集线程
    m_imuWorker = new ImuWorker(this);
}

Widget::~Widget() {
    // 退出时确保陀螺仪线程完全关闭
    if (m_imuWorker) {
        m_imuWorker->stopRecording();
    }

    if(m_camera) {
        m_camera->stopCamera();
        delete m_camera;
    }
}

void Widget::paintEvent(QPaintEvent *event) {
    Q_UNUSED(event);
    QPainter painter(this);
    if (!m_currentFrame.isNull()) {
        painter.drawImage(rect(), m_currentFrame);
    } else {
        painter.fillRect(rect(), Qt::black);
    }
}

void Widget::updatePreview(const QImage &frame) {
    m_currentFrame = frame;
    m_fpsCount++;
    update();
}

void Widget::updateFps() {
    m_fpsLabel->setText(QString("FPS: %1").arg(m_fpsCount));
    m_fpsCount = 0;

    if (m_isRecording) {
        m_recSeconds++;
        // 格式化时间为 MM:SS
        QString timeStr = QString("%1:%2")
                          .arg(m_recSeconds / 60, 2, 10, QChar('0'))
                          .arg(m_recSeconds % 60, 2, 10, QChar('0'));
        m_recLabel->setText(QString("REC %1").arg(timeStr));

        // 只有红点闪烁，文字保持不动，这样视觉更稳
        m_redDot->setVisible(!m_redDot->isVisible());
    }
}

void Widget::onRecordClicked() {
    if (m_isBusy) return;

    if (!m_isRecording) {
        m_isRecording = true;
        m_recSeconds = 0;
        m_redDot->show();
        m_recLabel->show();

        // --- 新增：录像时禁用其他操作 ---
        m_captureBtn->setEnabled(false);
        m_exitBtn->setEnabled(false);

        // 录制按钮变红表示正在工作
        m_recordBtn->setStyleSheet("QPushButton { background-color: rgba(255, 0, 0, 160); border-radius: 32px; }");

        QString savePath = "/media/sdcard0/Movies/";
        QDir dir;
        if (!dir.exists(savePath)) dir.mkpath(savePath);

        // 1. 生成标准的 MP4 视频路径
        QString fileName = savePath + "VID_" + QDateTime::currentDateTime().toString("yyyyMMdd_HHmmss") + ".mp4";

        // 2. 启动硬件视频录像
        m_camera->startRecording(fileName);

        //传入相同的视频路径，内部会自动在同目录下生成完全同名的.csv文件
        m_imuWorker->startRecording(fileName);

    } else {
        m_isRecording = false;

        // --- 新增：停止录像后恢复操作 ---
        m_captureBtn->setEnabled(true);
        m_exitBtn->setEnabled(true);

        m_recordBtn->setStyleSheet(m_btnStyle);
        m_redDot->hide();
        m_recLabel->hide();

        //停止硬件视频录制
        m_camera->stopRecording();

        //同步停止陀螺仪数据采集，安全关闭文件流
        m_imuWorker->stopRecording();
    }
}

void Widget::onCaptureClicked() {
    // 1. 基础安全检查
    if (m_currentFrame.isNull() || m_isBusy || m_isRecording) return;

    m_isBusy = true;

    // 2. 按钮视觉反馈：瞬间改变按钮背景色，模拟点击感
    m_captureBtn->setStyleSheet("QPushButton { background-color: rgba(255, 255, 255, 150); border-radius: 32px; }");

    // 强制刷新 UI 让按钮颜色立即改变
    QApplication::processEvents();

    QString savePath = "/media/sdcard0/Photos/";
    QDir dir;
    if (!dir.exists(savePath)) dir.mkpath(savePath);

    QString baseName = "IMG_" + QDateTime::currentDateTime().toString("yyyyMMdd_HHmmss") + ".jpg";
    QString fileName = savePath + baseName;

    // 3. 执行保存（不再清空 m_currentFrame，画面不会闪烁）
    if (m_currentFrame.save(fileName, "JPG", 95)) {
        // 提示信息上移并显示内容（去掉了问号图标）
        m_tipLabel->setText("Photo Saved: " + baseName);
        m_tipLabel->show();
        QTimer::singleShot(2500, m_tipLabel, &QLabel::hide);

        qDebug() << "Photo Saved:" << fileName;
    }

    // 4. 恢复按钮样式
    usleep(100000); // 稍微停顿 0.1 秒，让用户看到按钮闪烁了一下
    m_captureBtn->setStyleSheet(m_btnStyle);

    m_isBusy = false;
}

void Widget::onExitClicked() {
    if (m_isRecording || m_isBusy) return; // 正在录像或拍照时，禁止退出
    qApp->quit();
}
