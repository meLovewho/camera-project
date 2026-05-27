# 泰山派运动相机 | Tspi-Action

#### 介绍
基于立创泰山派设计的高清防抖运动相机。外接ov8858高清摄像头，扩展板设计包括2.3寸屏幕接口，ICM42688P，相机按键等内容。可实现预览，拍照，录像，后期防抖处理等多种功能。

#### 相关链接
硬件开源地址：https://oshwhub.com/lzp21/hd-smart-motion-camera

演示视频：https://www.bilibili.com/video/BV1Qgq6BtEfx/?spm_id_from=333.1387.0.0


#### 驱动教程

ov8858驱动适配：[泰山派移植OV8858驱动并添加自动聚焦功能_泰山派 摄像头 绿-CSDN博客](https://blog.csdn.net/qq_53686293/article/details/153208692?spm=1001.2014.3001.5501)

2.3寸屏幕驱动适配：[泰山派移植2.3寸MIPI触摸屏及MIPI屏幕移植心得-CSDN博客](https://blog.csdn.net/qq_53686293/article/details/156202739?spm=1001.2014.3001.5502)

#### 目录说明

**00_内核和根文件**：内含内核文件和根文件系统的压缩文件

- `boot.7z`  ： 内核镜像
- `rootfs.7z`  ： 根文件系统

**01_设备树代码**：内含适配的设备树代码

- `tspi-rk3566-csi-ov8858.dtsi`  ： ov8858摄像头设备树文件
- `tspi-rk3566-dsi-23-v10.dtsi`  ： 2.3寸屏幕设备树文件
- `tspi-rk3566-user-v10-linux.dts`  ： 泰山派用户设备树文件

**02_驱动代码**：icm42688p驱动、触摸驱动

**03_python后处理**：将视频文件和imu数据文件导出后，用python进行数据格式转换处理，后续再用Gyroflow进行防抖处理。

#### 使用说明

1.镜像烧录，00目录中提供了内核镜像与根文件系统，首先烧录立创的buildroot系统镜像，然后再单独烧录系统内核和根文件系统。

2.设备树修改，直接将设备树代码中的三个文件拷贝替换至SDK目录`/kernel/arch/arm64/boot/dts/rockchip`下



