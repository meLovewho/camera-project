#ifndef IMUWORKER_H
#define IMUWORKER_H

#include <QThread>
#include <QFile>
#include <QTextStream>
#include <atomic> // 引入原子变量

class ImuWorker : public QThread
{
    Q_OBJECT
public:
    ImuWorker(QObject *parent = nullptr);
    ~ImuWorker();

    void startRecording(const QString &videoPath);
    void stopRecording();

protected:
    void run() override;

private:
    std::atomic<bool> m_isRecording; // 改为原子布尔量，确保跨线程安全
    std::atomic<int> m_iioFd;        // 改为原子量，防止释放时死锁

    QFile m_csvFile;
    QTextStream m_csvStream;

    qint64 m_startTimeUs;            // <-- 补上这个声明，解决报错！
};

#endif // IMUWORKER_H
