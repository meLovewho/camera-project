QT       += core gui widgets svg

CONFIG += c++11
# 强制交叉编译模式
CONFIG += cross_compile

# ==============================================================================
# 泰山派RK3566交叉编译工具链配置
# ==============================================================================
SDK_PATH = /home/zjs/tspi_linux_sdk
SYSROOT_PATH = $$SDK_PATH/buildroot/output/rockchip_rk3566/host/aarch64-buildroot-linux-gnu/sysroot

QMAKE_CC = $$SDK_PATH/buildroot/output/rockchip_rk3566/host/bin/aarch64-buildroot-linux-gnu-gcc
QMAKE_CXX = $$SDK_PATH/buildroot/output/rockchip_rk3566/host/bin/aarch64-buildroot-linux-gnu-g++
QMAKE_LINK = $$QMAKE_CXX
QMAKE_STRIP = $$SDK_PATH/buildroot/output/rockchip_rk3566/host/bin/aarch64-buildroot-linux-gnu-strip

# 头文件路径
INCLUDEPATH += $$SDK_PATH/external/rockit/mpi/sdk/include \
               $$SDK_PATH/external/linux-rga/include \
               $$SDK_PATH/external/mpp/inc \
               $$SYSROOT_PATH/usr/include \
               $$SYSROOT_PATH/usr/include/qt5 \
               $$SYSROOT_PATH/usr/include/rga

# 库文件路径 (注意链接顺序：mpi -> mpp -> rga)
LIBS += -L$$SYSROOT_PATH/usr/lib \
        -lrockchip_mpp -lrga -ljpeg -lpthread -ldl \
        -lQt5Core -lQt5Gui -lQt5Widgets -lQt5Multimedia

DEFINES += PHOTO_PATH=\\\"/media/sdcard0/Photos/\\\"

# 架构参数
QMAKE_CFLAGS += --sysroot=$$SYSROOT_PATH -march=armv8-a -fPIC
QMAKE_CXXFLAGS += --sysroot=$$SYSROOT_PATH -march=armv8-a -fPIC
QMAKE_LFLAGS += --sysroot=$$SYSROOT_PATH -fPIC

DEFINES += __FLOAT128__=double

SOURCES += main.cpp widget.cpp cameracapture.cpp ledmanager.cpp \
    imuworker.cpp
HEADERS += widget.h cameracapture.h ledmanager.h \
    imuworker.h

target.path = /userdata/qt_camera
INSTALLS += target

RESOURCES += \
    Image.qrc
