#ifndef CAMERACAPTURE_H
#define CAMERACAPTURE_H

#include <QObject>
#include <QThread>
#include <QImage>
#include <QString>

// 引入瑞芯微 RGA 硬件加速库头文件
#include <rga/RgaApi.h>
#include <rga/im2d.h>
#include <rga/rga.h>

#define CAM_WIDTH   1280
#define CAM_HEIGHT  720
// 修改点：将预览分辨率直接设为屏幕大小，让 RGA 硬件去缩放，不占用 CPU
//#define DISP_WIDTH  800
//#define DISP_HEIGHT 480
#define DISP_WIDTH  552
#define DISP_HEIGHT 368

class CameraCapture : public QObject
{
    Q_OBJECT
public:
    explicit CameraCapture(QObject *parent = nullptr);
    ~CameraCapture();

    bool startCamera();
    void stopCamera();

public slots:
    void startRecording(const QString &path);
    void stopRecording();

signals:
    void previewFrameUpdated(const QImage &frame);

private slots:
    void cameraWorker();

private:
    bool initV4L2();
    void uninitV4L2();

    int m_fd;
    bool m_isRunning;
    QThread *m_workerThread;

    bool m_isRecordingVideo;
    FILE *m_ffmpegPipe;

    struct {
        void *start;
        size_t length;
        int fd;
    } m_buffers[4];
};

#endif // CAMERACAPTURE_H
