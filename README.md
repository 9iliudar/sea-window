# 海窗 · Sea Window

一扇可以横向拉宽的 macOS 桌面小窗。偶尔有小鱼从窗边飞快穿过，甩几下尾巴，再顺势滑行。成群的小鱼跟着前排转弯、加速，遇到大鱼时分开绕行，再慢慢聚拢。海底常住着一只螃蟹，有时它闭上眼睛装睡，等小鱼靠近再出钳。

![海窗运行画面，青蓝和紫色的鱼群游过海草、珊瑚和螃蟹](桌面海窗.gif)

**[下载 Mac 通用版](https://github.com/fyin15926/sea-window/releases/latest/download/SeaWindow-macOS.zip)** · [版本说明与源码](https://github.com/fyin15926/sea-window/releases)

支持 macOS 13 及以上，兼容 Apple 芯片和 Intel。全程离线运行，无需连接开发板或安装额外运行环境。画面中的鱼、海马、螃蟹和珊瑚都由字符组成，游动和捕猎由程序实时模拟。

## 安装

1. 下载上面的 ZIP，解压后将「海窗」拖到「应用程序」文件夹。压缩包里还附有中文图文指南。
2. 双击打开，在屏幕右下角找到海窗。点屏幕顶部菜单栏的小螃蟹即可管理浮窗。
3. 当前版本使用本地签名，未经 Apple 公证。如果 macOS 提示无法验证开发者，请先确认来源可信，再参考 [Apple 的打开说明](https://support.apple.com/zh-cn/guide/mac-help/mh40616/mac)。

## 操作

| 想做什么 | 怎么操作 |
| --- | --- |
| 投喂 | 单击画面落下一颗星，小鱼也可能抢先吃掉它 |
| 移动和缩放 | 拖画面中间移动，拖左右边缘调宽，拖右下角等比缩放 |
| 展开海景 | 右键选择「横向视野」，可选比例或「铺满屏宽」 |
| 和螃蟹互动 | 右键选择「装睡伏击」或「唤海马」，还可以查看捕猎经验 |
| 让画面融入桌面 | 切换「透明背景」「保持置顶」「鼠标穿透」 |
| 找回窗口或退出 | 点菜单栏的小螃蟹，可以取消穿透、移回右下角或退出 |

螃蟹的成长记录、窗口位置和偏好保存在当前 Mac 用户账户中。每次启动都会重新生成海里的访客。隐藏窗口、暂停或显示器休眠时，模拟也会暂停。

## 从源码构建

在安装了 Xcode Command Line Tools 和 Python 3 的 Mac 上运行以下命令。构建脚本只使用系统工具和 Python 标准库。

```bash
git clone https://github.com/fyin15926/sea-window.git
cd sea-window
bash build.sh
open build/海窗.app
```

运行测试需要登录 macOS 图形桌面。测试使用临时偏好设置，检查拖动、窗口缩放、透明背景、动画和存档恢复。

```bash
bash build.sh --share --test
./build/test
```

新克隆的项目默认从零开始养螃蟹。构建分享版时加上 `--share`，会忽略可选的本机成长快照。程序启动时仍会读取当前用户已有的海窗存档。

## 代码导览

- [App.m](App.m) 管理原生浮窗、菜单栏和偏好设置。
- [Engine.c](Engine.c) 用 Core Graphics 绘制字符，处理海窗宽度变化。
- [sea/letters.py](sea/letters.py) 和 [bake.py](bake.py) 提供字符笔画并生成构建所需的绘制数据。
- [sea/shoals.h](sea/shoals.h) 和 [sea/encounters.h](sea/encounters.h) 控制鱼群轨迹、避让和捕猎。
- [sea/resident.h](sea/resident.h)、[sea/seahorse.h](sea/seahorse.h) 和 [sea/coast.h](sea/coast.h) 负责螃蟹、海马和海床。
