#include "cameracapture.h"
#include <cstdio>
#include <cstring>
#include <fcntl.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <unistd.h>
#include <errno.h>
#include <signal.h>
#include <linux/videodev2.h>
#include <rga/RockchipRga.h>
#include <rga/RgaApi.h>
#include <QProcess>

CameraCapture::CameraCapture(QObject *parent)
    : QObject(parent), m_fd(-1), m_isRunning(false), m_workerThread(nullptr),
      m_isRecordingVideo(false), m_ffmpegPipe(nullptr)
{
    memset(m_buffers, 0, sizeof(m_buffers));
    signal(SIGPIPE, SIG_IGN);
}

CameraCapture::~CameraCapture() {
    stopRecording();
    stopCamera();
}

bool CameraCapture::startCamera() {
    if (m_isRunning) return true;
    if (!m_workerThread) {
        m_workerThread = new QThread();
        this->moveToThread(m_workerThread);
        connect(m_workerThread, &QThread::started, this, &CameraCapture::cameraWorker);
    }
    m_isRunning = true;
    m_workerThread->start();
    return true;
}

void CameraCapture::stopCamera() {
    if (!m_isRunning) return;
    m_isRunning = false;
    if (m_workerThread) {
        m_workerThread->quit();
        m_workerThread->wait(1000);
    }
}

//void CameraCapture::startRecording(const QString &path) {
//    QString finalPath = path;
//    if (finalPath.contains(".")) {
//        finalPath = finalPath.left(finalPath.lastIndexOf('.')) + ".ts";
//    } else {
//        finalPath += ".ts";
//    }

//    int frameSize = CAM_WIDTH * CAM_HEIGHT * 3 / 2;

//    QString cmd = QString(
//        "gst-launch-1.0 -e fdsrc do-timestamp=true blocksize=%1 ! "
//        "video/x-raw,format=NV12,width=%2,height=%3,framerate=30/1 ! "
//        "mpph264enc ! h264parse ! mpegtsmux ! "
//        "filesink location=%4"
//    ).arg(frameSize).arg(CAM_WIDTH).arg(CAM_HEIGHT).arg(finalPath);

//    m_ffmpegPipe = popen(cmd.toStdString().c_str(), "w");

//    if (m_ffmpegPipe) {
//        setvbuf(m_ffmpegPipe, NULL, _IONBF, 0);
//        QThread::msleep(100);
//        m_isRecordingVideo = true;
//        printf("[SUCCESS] REC START (TS Mode): %s\n", finalPath.toLocal8Bit().data());
//    } else {
//        printf("[ERROR] Failed to open pipe!\n");
//    }
//}
void CameraCapture::startRecording(const QString &path) {
    // 1. 顺从你传进来的名字（通常你在 Widget 里传的就是 .mp4）
    QString finalPath = path;
    if (!finalPath.endsWith(".mp4")) {
        finalPath += ".mp4";
    }

    int frameSize = CAM_WIDTH * CAM_HEIGHT * 3 / 2;

    // 2. 【核心大招】：管道里用回最稳的 mpegtsmux，但保存位置是 .mp4 后缀！
    QString cmd = QString(
        "gst-launch-1.0 -e fdsrc do-timestamp=true blocksize=%1 ! "
        "video/x-raw,format=NV12,width=%2,height=%3,framerate=30/1 ! "
        "mpph264enc ! h264parse ! mpegtsmux ! "
        "filesink location=%4"
    ).arg(frameSize).arg(CAM_WIDTH).arg(CAM_HEIGHT).arg(finalPath);

    m_ffmpegPipe = popen(cmd.toStdString().c_str(), "w");

    if (m_ffmpegPipe) {
        setvbuf(m_ffmpegPipe, NULL, _IONBF, 0);
        QThread::msleep(100);
        m_isRecordingVideo = true;
        printf("[SUCCESS] REC START (Fake MP4 Mode): %s\n", finalPath.toLocal8Bit().data());
    } else {
        printf("[ERROR] Failed to open pipe!\n");
    }
}

void CameraCapture::stopRecording() {
    if (!m_isRecordingVideo) return;

    m_isRecordingVideo = false;
    if (m_ffmpegPipe) {
        // 因为我们用回了 TS 流封装，它不怕突然断流，直接 pclose 就行了！
        fflush(m_ffmpegPipe);
        pclose(m_ffmpegPipe);
        m_ffmpegPipe = nullptr;
        printf("[VIDEO] Stop recording. File saved safely.\n");
    }
}

bool CameraCapture::initV4L2() {
    m_fd = open("/dev/video0", O_RDWR);
    if (m_fd < 0) return false;

    struct v4l2_format fmt;
    memset(&fmt, 0, sizeof(fmt));
    fmt.type = V4L2_BUF_TYPE_VIDEO_CAPTURE_MPLANE;
    fmt.fmt.pix_mp.width = CAM_WIDTH;
    fmt.fmt.pix_mp.height = CAM_HEIGHT;
    fmt.fmt.pix_mp.pixelformat = V4L2_PIX_FMT_NV12;
    fmt.fmt.pix_mp.field = V4L2_FIELD_ANY;
    if (ioctl(m_fd, VIDIOC_S_FMT, &fmt) < 0) return false;

    struct v4l2_requestbuffers req;
    memset(&req, 0, sizeof(req));
    req.count = 4;
    req.type = V4L2_BUF_TYPE_VIDEO_CAPTURE_MPLANE;
    req.memory = V4L2_MEMORY_MMAP;
    if (ioctl(m_fd, VIDIOC_REQBUFS, &req) < 0) return false;

    for (int i = 0; i < 4; i++) {
        struct v4l2_buffer buf;
        struct v4l2_plane planes[1];
        memset(&buf, 0, sizeof(buf));
        memset(planes, 0, sizeof(planes));
        buf.type = V4L2_BUF_TYPE_VIDEO_CAPTURE_MPLANE;
        buf.memory = V4L2_MEMORY_MMAP;
        buf.m.planes = planes;
        buf.index = i;
        buf.length = 1;

        if (ioctl(m_fd, VIDIOC_QUERYBUF, &buf) < 0) return false;

        m_buffers[i].length = buf.m.planes[0].length;
        m_buffers[i].start = mmap(NULL, buf.m.planes[0].length,
                                  PROT_READ | PROT_WRITE, MAP_SHARED,
                                  m_fd, buf.m.planes[0].m.mem_offset);

        // --- 核心新增：导出 FD ---
        struct v4l2_exportbuffer expbuf;
        memset(&expbuf, 0, sizeof(expbuf));
        expbuf.type = V4L2_BUF_TYPE_VIDEO_CAPTURE_MPLANE;
        expbuf.index = i;
        expbuf.plane = 0; // NV12 在 Plane 模式下通常都在 plane 0
        if (ioctl(m_fd, VIDIOC_EXPBUF, &expbuf) < 0) {
            perror("RGA: Export buffer FD failed");
            return false;
        }
        m_buffers[i].fd = expbuf.fd; // 保存这个 FD
        // -----------------------

        if (ioctl(m_fd, VIDIOC_QBUF, &buf) < 0) return false;
    }

    enum v4l2_buf_type type = V4L2_BUF_TYPE_VIDEO_CAPTURE_MPLANE;
    if (ioctl(m_fd, VIDIOC_STREAMON, &type) < 0) return false;
    return true;
}

void CameraCapture::uninitV4L2() {
    enum v4l2_buf_type type = V4L2_BUF_TYPE_VIDEO_CAPTURE_MPLANE;
    if (m_fd != -1) ioctl(m_fd, VIDIOC_STREAMOFF, &type);
    for (int i = 0; i < 4; i++) {
        if (m_buffers[i].start) munmap(m_buffers[i].start, m_buffers[i].length);
    }
    if (m_fd != -1) close(m_fd);
    m_fd = -1;
}

void CameraCapture::cameraWorker() {
    if (!initV4L2()) { m_isRunning = false; return; }

    RockchipRga& rkRga = RockchipRga::get();
    rkRga.RkRgaInit();

    static uchar *rgbBuffer = nullptr;
    if (!rgbBuffer) {
        // 增加对齐到 4096，减少 MMU 映射压力
        posix_memalign((void**)&rgbBuffer, 4096, DISP_WIDTH * DISP_HEIGHT * 3);
    }

    while (m_isRunning) {
        struct v4l2_buffer buf;
        struct v4l2_plane planes[1];
        memset(&buf, 0, sizeof(buf));
        memset(planes, 0, sizeof(planes));

        buf.type = V4L2_BUF_TYPE_VIDEO_CAPTURE_MPLANE;
        buf.memory = V4L2_MEMORY_MMAP;
        buf.length = 1;
        buf.m.planes = planes;
        // ... (省略 DQBUF 标准代码) ...

        if (ioctl(m_fd, VIDIOC_DQBUF, &buf) == 0) {
            rga_info_t src_info;
            rga_info_t dst_info;
            memset(&src_info, 0, sizeof(rga_info_t));
            memset(&dst_info, 0, sizeof(rga_info_t));

            // --- 源端配置 (使用 FD) ---
            src_info.fd = m_buffers[buf.index].fd; // 关键：用 FD 替代虚拟地址
            src_info.mmuFlag = 1;
            // 泰山派 NV12 跨距通常等于宽度，如果画面还是花的，尝试将 CAM_WIDTH 改为 ALIGN(CAM_WIDTH, 16)
            rga_set_rect(&src_info.rect, 0, 0, CAM_WIDTH, CAM_HEIGHT,
                         CAM_WIDTH, CAM_HEIGHT, RK_FORMAT_YCbCr_420_SP);

            // --- 目标端配置 (使用虚拟地址) ---
            dst_info.fd = -1;
            dst_info.virAddr = rgbBuffer;
            dst_info.mmuFlag = 1;
            // 关键：RGB888 格式在 RGA 1.0 库中，wstride 应该设为宽度
            rga_set_rect(&dst_info.rect, 0, 0, DISP_WIDTH, DISP_HEIGHT,
                         DISP_WIDTH, DISP_HEIGHT, RK_FORMAT_RGB_888);

            // 执行转换
            if (rkRga.RkRgaBlit(&src_info, &dst_info, NULL) < 0) {
                // 如果还报错，尝试把 src_info.virAddr 也填上 m_buffers[buf.index].start 做双重保障
                src_info.virAddr = m_buffers[buf.index].start;
                rkRga.RkRgaBlit(&src_info, &dst_info, NULL);
            }

            // 发送给 UI (copy 确保线程安全)
            QImage cleanPreviewImg(rgbBuffer, DISP_WIDTH, DISP_HEIGHT, QImage::Format_RGB888);
            emit previewFrameUpdated(cleanPreviewImg.copy());

            // 录像 (录像用 fwrite 虚拟地址是没问题的)
            if (m_isRecordingVideo && m_ffmpegPipe) {
                fwrite(m_buffers[buf.index].start, 1, CAM_WIDTH * CAM_HEIGHT * 3 / 2, m_ffmpegPipe);
                fflush(m_ffmpegPipe);
            }

            buf.m.planes = planes;
            ioctl(m_fd, VIDIOC_QBUF, &buf);
        }
    }
    rkRga.RkRgaDeInit();
    uninitV4L2();
}
