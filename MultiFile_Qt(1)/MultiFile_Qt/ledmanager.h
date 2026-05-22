#ifndef LEDMANAGER_H
#define LEDMANAGER_H

#include <QObject>
#include <QString>

class LedManager : public QObject
{
    Q_OBJECT
public:
    explicit LedManager(QObject *parent = nullptr);
    ~LedManager();

    // 初始化PWM（导出、设置周期等）
    void initPwm();
    // 设置占空比 (0-100)
    void setDutyCycle(int percent);

private:
    void writeToFile(const QString &path, const QString &value);
    const QString pwmPath = "/sys/class/pwm/pwmchip1/pwm0"; // 根据你实际的PWM路径修改
    const long period = 1000000; // 周期设为 1ms (1,000,000 ns)
};

#endif // LEDMANAGER_H
