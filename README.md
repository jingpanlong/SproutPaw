# 芽团 SproutPaw 4.3

芽团是一只在 Windows 桌面上追逐鼠标的小猫。本版在 4.2 源码上继续开发。交互灵感来自 [enorsona/cat-cursor](https://github.com/enorsona/cat-cursor)，角色、绘制、动作与设置面板沿用芽团自己的实现。

- 开源仓库：<https://github.com/jingpanlong/SproutPaw>（MIT License）
- 免安装 EXE 下载：仓库 [Releases](https://github.com/jingpanlong/SproutPaw/releases) 中的 `SproutPaw-4.3.exe`
- 项目介绍与演示图：<https://www.jingpanlong.com/posts/sproutpaw-intro/>

## 开始使用

1. 先右键单击通知区域的旧猫头，选择「退出芽团」。4.x 各版本共用单实例标记。如果旧版还在运行，再次启动只会打开旧版设置。
2. 在 Windows 10 或 11 的 x64 桌面上双击 `SproutPaw-4.3.exe`。程序免安装，运行时只使用 Windows 系统库。
3. 新用户第一次打开会显示设置。若从之前的 4.x 版本升级，单击托盘中的猫头即可打开设置。点击任意头像换猫。在面板上滚动滚轮可以试翻滚，点小猫或「逗一逗」可依次预览九种动作。把鼠标移到桌面上即可看到跟随的小猫。
4. 关闭面板后小猫继续运行。单击通知区域的猫头或再次启动程序可打开设置。右键单击猫头可隐藏或退出。

## 4.3 修复右键后再点左键时小猫消失的问题

- 打开右键菜单或用左键将其关闭时，暂缓新的全屏隐藏判断，排除菜单、工具窗口和临时覆盖层。已触发的真正全屏隐藏和手动隐藏仍然有效。
- 菜单关闭后重新检查小猫的窗口层级，若窗口意外最小化则恢复显示，不抢走当前窗口的焦点。
- 升级后若自启动选项显示「旧路径」，请在新版中先关闭再开启该选项，以免下次登录时打开旧版。

## 4.2 新增登录自启动

1. 将 EXE 放到准备长期使用的文件夹，双击运行。
2. 打开设置，在「全屏时自动隐藏」下方开启「登录 Windows 时自动启动」。也可右键托盘猫头，勾选同名菜单项。默认关闭，两处状态同步。
3. 下次登录当前 Windows 账户时，芽团会直接显示桌面小猫和托盘图标。正常情况下不会弹出设置面板。若托盘图标创建失败，程序会显示面板，方便你控制和退出。
4. 不再需要自启动时，关闭开关。退出芽团只结束当前会话，不会取消下次登录启动。删除 EXE 前请先关闭开关。

开关只管理当前用户的 Windows 启动项，使用 HKCU 下的 `Software\Microsoft\Windows\CurrentVersion\Run` 中名为 `SproutPaw` 的值。只在用户操作开关时修改，不会在启动时自动重建。状态按实际登记的命令读取。如果 Windows 的启动应用管理或组织策略禁用了该项，程序不会绕过限制。若提示「旧路径」，请从新位置运行程序，先关闭再重新开启开关。若路径过长，请改用较短的文件夹。若无法读取该项或遇到同名冲突，程序会显示「暂不可用」。

## 4.1 的变化

- 鼠标进入设置面板时，小猫会尽量在面板旁边跟随。设置被别的窗口遮住时，原来的位置不再触发隐藏。
- 跨显示器时直接把小猫放到当前屏幕的工作区内。屏幕缩放、工作区或任务栏位置变化后会重新校正位置。
- 鼠标坐标、显示器信息或绘制出现临时错误时，保留上一帧并重试。窗口意外隐藏后会尝试重新显示。
- 开启「全屏时自动隐藏」时，程序会检查前台窗口的客户区是否持续覆盖当前显示器，排除普通最大化窗口和桌面外壳。退出全屏后自动恢复。若想在无边框应用中也保持显示，可在设置或托盘菜单中关闭此选项。
- 设置页和「关于」页上方有 English / 中文 按钮，托盘右键菜单也可以切换语言。设置、猫咪名称、标题、托盘和提示一同切换，重启保留选择。
- 在设置底部点击「关于」或从托盘右键菜单进入「关于芽团」。点击「返回设置」或按 Esc 返回。账号名在两种语言下都保持中文，点「复制」才会将该名称写入系统剪贴板。

### 联系作者

| 平台 | 搜索名称 |
| --- | --- |
| 微信公众号 | 景同志 |
| 小红书 | 景同学 |

### English quick start

Quit the previous version from the system tray before running SproutPaw 4.3. Click the cat icon in the tray to open Settings. Choose **English** beside the play button. The language is saved. To launch at sign-in, enable **Start when I sign in to Windows** in Settings or the tray menu. This is off by default and applies only to the current account. Turn it off before deleting the executable. If you move the file, switch it off and back on from the new location. Open **About** to copy the author's account names for WeChat (景同志) and Xiaohongshu (景同学). Press Esc to return to Settings. To keep the cat visible in borderless apps, turn off **Hide in full screen**. Press Ctrl + Alt + M to show or hide the cat manually.

## 这一版的小猫

| 品种与花色 | 外形特点 |
| --- | --- |
| 布偶、橘白、银斑 | 蓝眼与白色面纹、暖橘条纹、银底深纹。保留 3.0 的前三个选项 |
| 英短蓝、暹罗、三花 | 圆脸短耳和铜色眼睛、深色脸耳与蓝眼睛、左右不对称的橘黑色块 |
| 奶牛、金渐层、缅因 | 黑白围脖、金色渐变与绿眼睛、耳尖簇毛和长颊毛 |
| 孟加拉、波斯、孟买 | 玫瑰状斑纹、蓬松白毛和短鼻、深色短毛和琥珀眼睛 |

角色按品种和花色做了风格化设计。脸宽、口鼻深度、耳形、体型、毛长、尾巴和眼睛分别调整。胡须、颊毛和胸毛在局部坐标中生长。毛色跟随表面运动。程序用深度缓冲、接触阴影、虹膜反光和预乘透明度合成角色。四档原始尺寸均使用每像素 2×2 采样，高 DPI 下限制内部绘制分辨率。

## 怎么逗猫

| 操作 | 反应 |
| --- | --- |
| 在猫脸附近慢慢移动 | 眼神跟随，轻轻转头和抖耳 |
| 拉开距离或画圈 | 起步追逐，转弯时侧倾，停步后坐好 |
| 单击左键或按住拖动 | 收力再拍爪，拖动时伸出双爪 |
| 右键或 Ctrl 加左键 | 摆动前爪，露出肉垫 |
| 按下中键 | 屈腿蓄力、跳起、收腿缓冲 |
| 向上或向下滚动滚轮 | 趴下，沿身体长轴朝对应方向滚动，仰躺时交替蹬爪，再翻回去坐好 |
| 快速左右摇动鼠标 | 冒出爱心 |
| 持续静置 | 轮换踩奶、伸懒腰、歪头观察。约 5 秒开始舔爪，随后打哈欠，约 11 秒抱尾入睡 |

一次完整翻滚约 2 秒。持续滚动时，小猫可以趴在地上接着翻。每次只保留一个续滚请求，反向输入在下一圈生效。靠近屏幕边缘时会限制位移。跳跃和翻滚会先完成当前动作。Ctrl 加滚轮缩放时不触发翻滚。小猫不拦截正常的鼠标点击和滚动。

## 设置与隐私

- 四档大小、三档步调、全屏自动隐藏。Ctrl + Alt + M 快速隐藏或唤回。若热键已被占用，可用托盘菜单。设置面板支持 Tab、Shift + Tab、方向键、回车、空格和 Esc。
- 位置在 `%LOCALAPPDATA%\SproutPaw\settings.ini`。沿用 4.0 到 4.2 的偏好，未设置的选项可继承 3.0 的设置。4.3 的普通设置只写入 `[kitten4]` 小节。新用户默认使用布偶、标准大小、轻快步调。
- 通过 Windows 查询指针位置和鼠标原始输入，不保存轨迹，不联网。自启动由你选择开启或关闭。

## 预览和验证范围

演示视频为每秒 50 帧的无声离线渲染，使用程序的动作控制和绘制代码。布偶连续上滚、下滚，橘白追逐并回应点击与摇动。四只猫并排的镜头展示面板动作，银斑一段压缩了开始舔爪前的等待时间。视频背景、字幕和指针提示仅用于演示。桌面一次显示一只猫，具体大小由设置和屏幕 DPI 决定。

发行程序在 Linux 上交叉编译，未经数字签名。已进行离线渲染与 Win32 模拟测试，没有在真实 Windows 桌面上运行验证。实际帧率取决于 CPU、分辨率、缩放与系统负载。独占全屏、远程桌面和部分触控板手势可能影响显示或输入。

## 构建与测试

源码已包含图标和面板资源，仅编译程序无需 Node.js。

### Windows

安装 Visual Studio 2022 的 C++ 桌面开发工具和 Windows SDK。在 x64 Native Tools 命令提示符进入解压目录后运行以下命令。

```bat
build.bat
```

仓库 Release 中的 `SproutPaw-4.3.exe` 即使用此路径由 Visual Studio 2022 BuildTools（MSVC 14.44）编译生成，`SHA256SUMS.txt` 对应该文件。若改用下方 Linux 交叉编译路径，产物摘要会与 `SHA256SUMS.txt` 不同，属正常差异。

### Linux x86-64

交付版使用 Debian 13、GCC 14.2、GNU binutils 2.44、Python 3 和 libLLVM-19。只编译可执行 `python3 cross.py`。要运行测试并检查文件摘要，可执行以下命令。

```sh
sh verify.sh
sha256sum -c SHA256SUMS.txt
```

- `cross.py` 生成使用 Microsoft x64 调用约定的汇编，通过 LLVM 汇编为 COFF，再由 GNU ld 链接。
- `base.h`、`motion.h` 定义三维坐标、动作时序、跟随、滚轮合并和静置状态。
- `coat.h`、`paint.h` 定义 12 套参数、花纹、毛发着色、光照和透明合成。
- `kitten.h`、`feet.h` 定义脸、耳朵、表情、尾巴、四肢和沿脊柱翻滚的姿态。
- `startup.h` 管理当前用户的登录启动项，检查带引号的程序路径和启动参数。
- `app.c`、`win.h`、`core.h` 管理输入、窗口、托盘和选项。
- `tests.c` 检查 128 个界面资源、80 组页面、语言和缩放组合、216,000 组运动采样、56 组尺寸与透明度、248 帧双向翻滚、7,680 帧单动作和 3,000 帧组合动作。
- `simulation.c` 使用交付版程序的汇编模拟中英文手动启动和登录自启动，使用内存中的模拟注册表检查开关、路径变化、读写失败、冲突处理和取消注册。另检查 Win32 消息、关于页、账号复制、面板遮挡、临时故障恢复、切换所有猫咪、两位数选项写入、鼠标操作、Ctrl 缩放、托盘、多显示器、全屏隐藏和退出。新增右键后点左键的回归用例，覆盖原始输入与轮询、连续点击、拖动、关闭菜单时的临时前台窗口、最小化及置顶恢复。逐帧检查屏幕坐标、窗口状态和非透明像素。模拟函数不链接进发行程序。

### 重新绘制资源和视频

准备 Node.js 24、npm、GCC 及 Noto Sans CJK SC 和 Nunito 字体。执行以下命令可重新生成头像、托盘图标与面板，然后编译测试。字体或依赖版本差异可能改变资源和程序摘要。

```sh
npm install
mkdir -p build
gcc -O3 -fno-math-errno heads.c -o build/heads
./build/heads
npm run art
sh verify.sh
```

另装带 libx264 的 FFmpeg 后，执行 `sh film.sh` 即可生成演示视频，临时帧数据约需 600 MB 空间。

## 开源许可

本项目以 MIT License 开源，详见 [LICENSE](LICENSE)。可以自由使用、修改与再分发，请保留版权与许可声明。角色设计、面板资源与源码一同开源；交互灵感来自 [enorsona/cat-cursor](https://github.com/enorsona/cat-cursor)。
