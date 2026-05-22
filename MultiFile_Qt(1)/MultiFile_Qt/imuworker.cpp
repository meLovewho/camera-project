#include "imuworker.h"
#include <QDateTime>
#include <QFileInfo>
#include <QDebug>
#include <QProcess>
#include <fcntl.h>
#include <unistd.h>
#include <endian.h>

ImuWorker::ImuWorker(QObject *parent)
    : QThread(parent), m_isRecording(false), m_iioFd(-1), m_startTimeUs(0)
{
    // 【唯一一次初始化】：配置硬件环境
    QProcess::execute("sh", QStringList() << "-c" << "echo 0 > /sys/bus/iio/devices/iio:device0/buffer/enable");
    QProcess::execute("sh", QStringList() << "-c" << "echo 1 > /sys/bus/iio/devices/iio:device0/scan_elements/in_accel_x_en");
    QProcess::execute("sh", QStringList() << "-c" << "echo 1 > /sys/bus/iio/devices/iio:device0/scan_elements/in_accel_y_en");
    QProcess::execute("sh", QStringList() << "-c" << "echo 1 > /sys/bus/iio/devices/iio:device0/scan_elements/in_accel_z_en");
    QProcess::execute("sh", QStringList() << "-c" << "echo 1 > /sys/bus/iio/devices/iio:device0/scan_elements/in_anglvel_x_en");
    QProcess::execute("sh", QStringList() << "-c" << "echo 1 > /sys/bus/iio/devices/iio:device0/scan_elements/in_anglvel_y_en");
    QProcess::execute("sh", QStringList() << "-c" << "echo 1 > /sys/bus/iio/devices/iio:device0/scan_elements/in_anglvel_z_en");
    QProcess::execute("sh", QStringList() << "-c" << "echo 200 > /sys/bus/iio/devices/iio:device0/sampling_frequency");
    QProcess::execute("sh", QStringList() << "-c" << "echo 1 > /sys/bus/iio/devices/iio:device0/buffer/enable");

    ::usleep(50000);

    m_iioFd = ::open("/dev/iio:device0", O_RDONLY);
    if (m_iioFd < 0) {
        qDebug() << "错误：初始化时打不开 /dev/iio:device0！";
    } else {
        m_isRecording = false;
        this->start(QThread::HighPriority); // 让线程在后台直接跑起来，持续排空 buffer
    }
}

ImuWorker::~ImuWorker()
{
    // App 退出时，先安全停止当前的录像文件流（如果还在录的话）
    stopRecording();

    // 让后台常驻线程退出整个 while 循环
    int fd = m_iioFd.load();
    m_iioFd = -1;
    if (fd >= 0) {
        ::close(fd); // 触发底层 read 异常从而打破 run 循环
    }

    this->wait(2000); // 优雅地等待子线程结束
    if (this->isRunning()) {
        this->terminate(); // 实在退不出再暴力终止
        this->wait();
    }
}

void ImuWorker::startRecording(const QString &videoPath)
{
    if (m_iioFd < 0) return;

    QFileInfo info(videoPath);
    QString csvPath = info.absolutePath() + "/" + info.baseName() + ".csv";

    m_csvFile.setFileName(csvPath);
    // 注意：多线程下 QFile 的写入必须确保单一调用，或者带上 QIODevice::Unbuffered
    if (m_csvFile.open(QIODevice::WriteOnly | QIODevice::Text)) {
        m_csvStream.setDevice(&m_csvFile);
        m_csvStream << "timestamp_us,gyro_x,gyro_y,gyro_z,accel_x,accel_y,accel_z\n";

        m_startTimeUs = QDateTime::currentMSecsSinceEpoch() * 1000;
        m_isRecording = true; // 闸门拉开，run 开始写数据
    }
}

void ImuWorker::stopRecording()
{
    if (!m_isRecording) return;

    // 1. 瞬间关上写入闸门，后台 run() 看到 false 就立刻不再碰 m_csvStream
    m_isRecording = false;

    // 2. 稍微延迟确保 run 里面的那一发 m_csvStream 彻底结束
    ::usleep(10000);

    // 3. 在主线程安全关闭文件
    if (m_csvFile.isOpen()) {
        m_csvStream.flush(); // 强制刷盘
        m_csvFile.close();
    }
}

void ImuWorker::run()
{
    char buffer[12];
    qint64 lastTimeUs = 0; // 新增：用于记录上一帧的时间戳

    while (m_iioFd >= 0) {
        int fd = m_iioFd.load();
        if (fd < 0) break;

        int bytesRead = ::read(fd, buffer, 12);

        if (bytesRead == 12) {
            if (m_isRecording) {
                short* rawData = reinterpret_cast<short*>(buffer);

                short ax = be16toh(rawData[0]);
                short ay = be16toh(rawData[1]);
                short az = be16toh(rawData[2]);
                short gx = be16toh(rawData[3]);
                short gy = be16toh(rawData[4]);
                short gz = be16toh(rawData[5]);

                qint64 nowTimeUs = QDateTime::currentMSecsSinceEpoch() * 1000;
                qint64 relativeTimeUs = nowTimeUs - m_startTimeUs;

                // ======= 【核心修复：防重叠保护】 =======
                if (relativeTimeUs <= lastTimeUs) {
                    relativeTimeUs = lastTimeUs + 1; // 强行递增 1 微秒，规避孪生时间戳
                }
                lastTimeUs = relativeTimeUs; // 更新上一帧记录
                // =====================================

                if (m_isRecording) {
                    // 使用 Qt 标准的 endl，它会写入 "\n" 并安全清空单行流缓存
                    m_csvStream << relativeTimeUs << ","
                                << gx << "," << gy << "," << gz << ","
                                << ax << "," << ay << "," << az << Qt::endl;
                }
            }
        } else if (bytesRead < 0) {
            break;
        }
    }
}
