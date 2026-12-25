# 海窗 · Sea Window

一扇可以横向拉宽的桌面小窗。偶尔有小鱼从窗边飞快穿过，甩几下尾巴，再顺势滑行。成群的小鱼跟着前排转弯、加速，遇到大鱼时分开绕行，再慢慢聚拢。海底常住着一只螃蟹，有时它闭上眼睛装睡，等小鱼靠近再出钳。

![海窗运行画面，青蓝和紫色的鱼群游过海草、珊瑚和螃蟹](桌面海窗.gif)

**[下载 Mac 通用版](https://github.com/fyin15926/sea-window/releases/latest/download/SeaWindow-macOS.zip)** · [版本说明与源码](https://github.com/fyin15926/sea-window/releases)

支持 macOS 13 及以上（Apple 芯片和 Intel）及 Windows 10/11 x64（试用版）。两个平台共用字符笔画和模拟逻辑，离线运行，无需连接开发板或安装额外运行环境。

## 安装

### Windows x64（试用版）

1. 按下方说明构建 `SeaWindow-Windows-x64.zip`。若仓库启用了 **Actions → Windows x64**，也可从成功的构建下载同名构件。上方的下载链接只含 Mac 版。
2. 解压到任意可写目录，双击 `SeaWindow.exe`。应用不需要管理员权限，未做商业代码签名。
3. 单击任务栏通知区域的海窗图标打开菜单。隐藏或启用鼠标穿透后也可重新双击 EXE，找回窗口并取消穿透。
4. 卸载时从托盘菜单退出，再删除 EXE。窗口位置、偏好和成长记录仅保存在当前用户的 `HKEY_CURRENT_USER\Software\SeaWindow` 下，删除 EXE 不会重置存档。

### macOS

1. 下载上面的 ZIP，解压后将「海窗」拖到「应用程序」文件夹。压缩包里还附有中文图文指南。
2. 双击打开，在屏幕右下角找到海窗。点屏幕顶部菜单栏的小螃蟹即可管理浮窗。
3. 当前版本使用本地签名，未经 Apple 公证。如果 macOS 提示无法验证开发者，请先确认来源可信，再参考 [Apple 的打开说明](https://support.apple.com/zh-cn/guide/mac-help/mh40616/mac)。

## 操作

| 想做什么 | 怎么操作 |
| --- | --- |
| 投喂 | 在螃蟹左边或右边单击，星星落向那一侧。小鱼也可能抢先吃掉它 |
| 移动和缩放 | 拖画面中间移动，拖左右边缘调宽，拖右下角等比缩放 |
| 展开海景 | 右键选择「横向视野」，可选比例或「铺满屏宽」 |
| 认鱼 | 右键打开「此刻的海窗」，查看打开菜单时可见的鱼种、数量和行为 |
| 和螃蟹互动 | 右键选择「装睡伏击」或「唤海马」，还可以查看捕猎经验 |
| 让画面融入桌面 | 切换「透明背景」「保持置顶」「鼠标穿透」 |
| 找回窗口或退出 | 点 Mac 菜单栏或 Windows 系统托盘的图标，可以取消穿透、移回右下角或退出 |

小螃蟹会轮流用两只钳子翻沙，有时会引来觅食的小鱼。吃饱后它偶尔会擦擦眼睛。拉宽海窗，留意它靠近张开的珍珠贝时会发生什么。

## 观察海里的邻居

每次打开海窗，鱼遇见谁、能否接近食物、哪里有掩体，都会改变接下来发生的事。没有按时间表轮播的剧情。

- 黄尾乌尾鮗沿弧线结群游过。蓝鳍鲹追逐落单的小鱼，东星斑会在礁边等候。清洁鱼会接近愿意停下来的大鱼，替它清理嘴边和鳃盖。
- 蓝绿雀鲷受惊时钻回珊瑚，危险过去再探头。雷达鱼悬在洞口附近，库达海马卷尾攀附，等浮游生物靠近。
- 拉到约 2∶1 或更宽，留意成对觅食的人字蝶鱼和沙洞旁的虾虎鱼。虾虎鱼甩尾示警时，枪虾会先缩回洞里。
- 飞鱼偶尔冲出画面上沿。座头鲸有时带着幼鲸经过，幼鲸会自己上浮。鲸不抢投喂的星星。

角色沿用字符画风，体型比例、动作节奏和相遇频率为桌面观赏做了取舍。

螃蟹的成长记录、窗口位置和偏好保存在当前系统用户账户中，不跨系统同步。每次启动都会重新生成海里的访客。隐藏窗口、暂停或显示器休眠时，模拟也会暂停。

## 从源码构建

### Windows x64

需要 Python 3.9+ 和 [Zig 0.14.1](https://ziglang.org/download/)，把 `zig` 加入 PATH。在本分支的仓库根目录执行：

```powershell
python -B windows/build.py --test
.\build\SeaWindow.exe
```

产物为 `build/SeaWindow-Windows-x64.zip`，只打包 EXE，不带测试程序或个人成长快照。也可以从其他系统交叉编译；如需独立资源编译器，可传 `--rc 路径` 指向兼容 rc 的可执行文件。

只有在 Windows 上，`--test` 才会实际运行物种与螃蟹行为测试、像素与动画测试和隐藏分层窗口自测。自测不会读写用户的注册表存档。发布前请在 Windows 桌面验证：

- 拖动、左右调宽、右下角等比缩放；多屏移动后断开副屏，窗口应仍可见。
- 透明背景下拖动空白处；打开鼠标穿透后，通过托盘或重新运行 EXE 恢复。
- 左右定向投喂，查看「此刻的海窗」中的物种和行为；暂停、隐藏、唤醒、退出重开，确认偏好和成长记录保留。

### macOS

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
./build/crab-tests
./build/species-tests
./build/test
```

新克隆的项目默认从零开始养螃蟹。构建分享版时加上 `--share`，会忽略可选的本机成长快照。程序启动时仍会读取当前用户已有的海窗存档。

## 代码导览

- [App.m](App.m) 管理原生浮窗、菜单栏和偏好设置。
- [Engine.c](Engine.c) 管理模拟、海窗宽度和字符绘制回调，Mac 端使用 Core Graphics。
- [windows/App.c](windows/App.c) 管理 Win32 分层窗口、系统托盘、交互和偏好设置。
- [windows/Raster.c](windows/Raster.c) 将共享的字符笔画绘制到预乘透明度位图。Windows 图标由原版 [Artwork.m](Artwork.m) 生成的图标集封装而成。
- [sea/letters.py](sea/letters.py) 和 [bake.py](bake.py) 提供字符笔画并生成构建所需的绘制数据。
- [sea/shoals.h](sea/shoals.h) 和 [sea/encounters.h](sea/encounters.h) 控制鱼群轨迹、避让和捕猎。
- [sea/habitat.h](sea/habitat.h) 和 [sea/neighbors.h](sea/neighbors.h) 处理栖息地、避险、觅食和共生行为。
- [sea/shore.h](sea/shore.h) 让螃蟹和海床共用同一组珍珠贝位置。
- [sea/resident.h](sea/resident.h)、[sea/seahorse.h](sea/seahorse.h) 和 [sea/coast.h](sea/coast.h) 负责螃蟹、海马和海床。
