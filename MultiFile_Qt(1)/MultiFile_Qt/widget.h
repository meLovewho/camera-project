#ifndef WIDGET_H
#define WIDGET_H

#include <QWidget>
#include <QLabel>
#include <QPushButton>
#include <QDateTime>
#include <QDir>
#include <QApplication>
#include <QTimer>
#include <QPaintEvent>
#include "cameracapture.h"
#include "imuworker.h"

class Widget : public QWidget
{
    Q_OBJECT

public:
    Widget(QWidget *parent = nullptr);
    ~Widget();

protected:
    void paintEvent(QPaintEvent *event) override;

private slots:
    void onCaptureClicked();
    void onRecordClicked();
    void onExitClicked();
    void updatePreview(const QImage &frame);
    void updateFps();

private:
    QWidget *m_maskWidget;
    ImuWorker *m_imuWorker; // 陀螺仪采集线程指针

    QPushButton *m_captureBtn;
    QPushButton *m_recordBtn;
    QPushButton *m_exitBtn;

    QLabel *m_redDot;
    QLabel *m_recLabel;
    QLabel *m_fpsLabel;
    QTimer *m_fpsTimer;

    CameraCapture *m_camera;
    QImage m_currentFrame;
    QLabel *m_tipLabel;

    QString m_btnStyle;
    bool m_isRecording;
    bool m_isBusy;        // 新增：逻辑锁，防止操作冲突
    int m_fpsCount;
    int m_recSeconds;     // 新增：录像秒数计数器
};

#endif
