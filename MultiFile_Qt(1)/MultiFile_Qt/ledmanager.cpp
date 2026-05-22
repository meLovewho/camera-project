#include "ledmanager.h"
#include <QFile>
#include <QDebug>

LedManager::LedManager(QObject *parent) : QObject(parent) {
    initPwm();
}

LedManager::~LedManager() {
    setDutyCycle(0); // 退出时关灯
}

void LedManager::writeToFile(const QString &path, const QString &value) {
    QFile file(path);
    if (file.open(QIODevice::WriteOnly)) {
        file.write(value.toUtf8());
        file.close();
    }
}

void LedManager::initPwm() {
    // 1. 检查是否已经导出过，避免重复导出报错
    if (!QFile::exists(pwmPath)) {
        writeToFile("/sys/class/pwm/pwmchip1/export", "0");
    }

    // 2. 先设置周期 (1ms)
    writeToFile(pwmPath + "/period", QString::number(period));

    // 3. 初始亮度设为 0 (防止一启动就暴亮)
    setDutyCycle(0);

    // 4. 最后使能 PWM
    writeToFile(pwmPath + "/enable", "1");
}

void LedManager::setDutyCycle(int percent) {
    // 将 0-100% 转换为具体的纳秒数值
    long duty = (period * percent) / 100;
    writeToFile(pwmPath + "/duty_cycle", QString::number(duty));
}
