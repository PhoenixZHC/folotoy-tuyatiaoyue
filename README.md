# 云端邮差 · Cloud Post 2.12.0

AI Passport 离线竖屏游戏，支持标准版与 Motion 版。飞鼠邮差从晨风港出发，在十二个天区送信，也可以选择无尽飞行。角色、画面、音效和旋律为本项目原创。字体使用 Noto Sans CJK SC 的栅格字形。

[简体中文](docs/quick-start.zh-CN.md) · [English](docs/quick-start.en.md) · [图鉴与挑战](docs/field-guide.zh-CN.md) · [验收报告](docs/acceptance.zh-CN.md)

![从第一关起跳到送达](dist/preview.png)

## 开始游戏

- **电脑试玩**　下载 [CloudPost.html](dist/CloudPost.html)，在 GitHub 文件页点 Download raw file，保存后用 Chrome 或 Edge 打开。方向键控制左右，回车确认或暂停。网页模拟标准版，存档留在当前浏览器。
- **实体设备**　标准版和 Motion 版共用下方固件。首次安装前先核对芯片、Flash 容量和写入地址。合并镜像会覆盖原存档。
- **第一关**　上键向左，下键向右。踩云自动起跳，收够 10 张邮票点亮集票星，从上方落到热气球的红白吊篮完成投递。可看[首关按键跟练](dist/StampFlight.html)。
- **Switch to English**　From the first menu item, press Up and then OK. On the offline player, click English on the title screen.

12 个天区共 60 条航线，每条最多 3 星。还可以尝试无尽飞行、七种挑战和十二位守卫。[中文录像](dist/first-flight.mp4) · [英文录像](dist/first-flight-en.mp4) · [原声试听](dist/Music.html) · [双语界面](dist/languages.png)

## 2.12 更衣室

从首页进入「俱乐部与挑战 → 更衣室」。上方高亮当前部位，下方金框表示正在看哪款，勾表示实际穿戴，锁表示尚未解锁。按上下键试穿，按确定穿戴或保留当前款，自动进入下一项。想提前离开，选最右侧的回箭头并确定。从第一格按上可直接到回箭头。

![试穿、锁定进度、尾焰、落地与退出](dist/evidence/wardrobe.png)

## 2.11 体感灵敏度

- 新存档默认高灵敏度。连续两次体感失利后，结算页底部出现「设置 > 灵敏度」。从「再来一次」按上、确定即可直达。调整后选择「返回结算」，按确定重试原关卡。仅用方向键的失败不会触发提示。
- [中英文画面和模拟器操作](dist/evidence/sensitivity.png) · [Motion 版启动与校准](dist/evidence/motion211.json) · [验收报告](docs/acceptance.zh-CN.md)

## 固件与数据

| 文件 | 地址 | 用法 |
| --- | --- | --- |
| [合并镜像](dist/cloudpost-full.bin) | 0x0 | 包含引导程序、分区表和应用，写入范围覆盖 NVS，可能清除原有配置与存档 |
| [仅应用镜像](dist/cloudpost.bin) | 0x10000 | 仅适用于匹配本项目引导程序和 [分区表](partitions.csv) 的板子 |

目标为 8 MiB Flash 的 ESP32-C3。烧录前核对设备与分区。合并镜像没有填充至整片 Flash，仍会覆盖镜像地址范围内的原数据。不同固件间的数据兼容性不作保证。Motion 实机首次从 0x0 安装 2.10.0，随后只更新 0x10000 的 2.11.0 应用，保留进度和音量。标准版实机记录来自 2.10.0。

## 验证范围

2.12.0 正式固件在 PassportSim 验证了双语更衣室的 80 种状态，分组通过 60 关，首轮 176 星，补玩后的各关最佳合计 180 星。2.12.0 尚未上板。Motion 实机在 2.11.0 确认启动、校准及旧存档恢复。连续失败入口已用模拟体感验证。约 30 FPS 来自 Motion 版 2.10.0 的首关实测。各版本、设备和测试方法见[验收报告](docs/acceptance.zh-CN.md)。

下载仓库后在根目录运行 `(cd dist && sha256sum -c SHA256SUMS)` 核对公开交付物。完整调试包、源码副本和合并 ZIP 仅在本地生成。

## 怎么玩

- 首页用上、下选择，确定进入。「投递航线」默认选中最新解锁的一关。第一关往上或最后一条已解锁的航线往下可选择返回首页。长按会连续翻关。
- 起飞后自动弹跳。上键往左，下键往右，松手减速。先短按下键移向右上方的第一朵绿云。角色下落时用脚去接云的上沿，可以穿过屏幕左右两边。按确定暂停，可继续、重试或退出。
- Motion 版开机拿稳约半秒，首页显示「体感」后左右倾斜。实体方向键可优先接管。想重新定中心，在设置中关闭「优先体感」，保持常用握姿再打开。灵敏度分低、中、高。传感器中断时自动暂停，确认后改用按键，信号恢复后下一局才能切回体感。
- 蓝云横移，金云弹得高，紫云向上吹，带断口的粉台弹一次后碎裂。收集红邮票争取星级。蓝盾抵挡一次碰撞，羽翼自动飞升。两次未防护碰撞或掉出画面会结束一局。
- 平台上的金条标出精准落点。连续落在比之前更高的金条上，每三连会吸附附近邮票 5 秒，每六连还会获得一层护盾。磁铁下的黄条表示剩余时间。落偏、回踩老平台或受伤会断连，已获得的磁吸仍然有效。想保命可以随时放弃连击。结算页显示本局最高连击和历史最佳，首页选中手册也能看到最佳连击。
- 左上双箭头旁的数字是脚下距起点的高度，落下时会变小。下方绿色进度条随现高变化。邮票飞入顶栏，达到目标时分数旁点亮星星。每次起飞和重试都从零开始。镜头随最高点上升，沿途从地面景观升到浮岛、星空。
- 看到热气球的双箭头向下跳动时，把飞鼠移到热气球下方红白横条的上空，松开方向键让它落稳。上升时可以穿过，落偏了可借下方绿云再跳一次。落入已解锁的篮筐即过关，无需按确定，也不要求集齐邮票。
- 落篮、邮票达标、全程无伤各计一星，只有送达后才结算。第一关终点为 2850，收够 10 张邮票可得集票星。每关保留单局最高星级，可重玩补星。想持续往上跳，可在首页直接选无尽模式，途中没有驿站。无尽保留最高高度纪录，另以得分排名，每千高度随机出现奖励段，结算或从暂停菜单退出时写入存档。
- 设置可分别开关音乐、音效。菜单连续闲置约 60 秒降背光并静音，约五分钟关背光。首次按键恢复，第二次才执行操作。能读到有效电量时，首页显示电池图标。进行中的飞行不会因没有按键而休眠。

## 电脑操作与存档

用电脑上的 Chrome 或 Edge 打开 [CloudPost.html](dist/CloudPost.html)。文件内置 PassportSim、ESP32-C3 合并镜像与去除调试路径的 ELF，无需服务器、联网或安装工具。点击右上角「开启声音」允许浏览器播放。方向键左右或上下对应上、下两个按钮，回车或空格对应确定。也可以按住页面下方的按钮。飞行时可直接按住画面左半边或右半边，滑过中线换向，松开减速。网页模拟标准版。标题旁的绿色存档图标表示已在本地保存，红色表示无法写入。浏览器内的进度不会写回固件文件。若页面崩溃、清理浏览器数据、隐私模式退出或本地存储受限，最近进度可能丢失。

[双语画面](dist/languages.png) · [连击过程](dist/evidence/streaks.png) · [八种互动慢动作](dist/interactions.gif) · [中文首关回放](dist/first-flight.mp4) · [英文切换与连击录像](dist/first-flight-en.mp4) · [同一跳的三个高度](dist/evidence/height.png) · [十二天区](dist/evidence/zones.png)

## 工程目录

| 位置 | 内容 |
| --- | --- |
| `main/` | 游戏状态、输入、绘制、音频、板端任务和生成的资源 |
| `components/` | 板级驱动和音频编解码组件，附上游许可 |
| `tests/`、`tools/` | 主机测试、模拟器操作、资源生成、构建和打包 |
| `docs/` | 双语指南、需求、设计、[维护说明](docs/maintenance.zh-CN.md)及复测记录 |
| `dist/` | 固件、离线网页、原声、演示录像与 `evidence/` 验收材料 |

## 工程复现

1. 在 Linux 下准备 ESP-IDF 5.5.4、RISC-V 编译器、CMake、Ninja、主机 GCC、Node.js 24 和带 Pillow 的 Python 3。工程内已包含 BSP、codec 和生成的图形资源。若 IDF 安装在其他目录，请设置 IDF_PATH 和 IDF_PYTHON_ENV_PATH。运行构建脚本前使用普通终端，避免系统 Pillow 被 IDF 虚拟环境替代。
2. `bash tools/test.sh` 运行带 ASan、UBSan 的逻辑回归和主机渲染。同一次测试还会生成多套互动慢动作，预设碰撞起点，后续使用游戏自身的物理与渲染。修改文字或美术后先运行 `python3 tools/art.py`，需要系统的 Noto Sans CJK Black、Bold 和 Medium 集合字体。
   修改配乐或音效后运行 `python3 tools/score.py`，再运行 `bash tools/audio.sh` 测试混音器并生成离线试听页、选段和无损包。需 FFmpeg 支持 libmp3lame。
3. `bash tools/build.sh` 生成正式版 BIN 和 ELF。工程使用 ESP-IDF 原生最小构建与本地依赖，标准分区起点固定为 0x10000。该脚本显式关闭测试传感器。
4. `bash tools/accept.sh` 执行构建、主机测试、PassportSim 菜单交互、断电重启、闲置、双语往返、60 关模拟通关、首关录制、七种挑战与体感注入。需在 .work/sim 提供 PassportSim 1.0.3 的 Web 发行包文件，脚本也能从本机缓存解包。录制使用 FFmpeg 与 ffprobe，需支持 libx264 和 AAC。运行 `bash tools/replay.sh` 可用方向键自动玩家录制首关。运行 `bash tools/stamps.sh` 可单独重建首关跟练页。设置 RUN_SECTORS=1 可用主机通关存档分十二组并行跑全关、甲虫连踩、传送火箭支路及补星。设置 RUN_DISPLAY_LAB=1 可在隔离目录进行九组显示实验。设置 RUN_PERFECT=1 可额外运行模拟器补星挑战。设置 RUN_BROWSER=1 会在生成网页后运行浏览器回归，需要 Playwright 和 Chrome。
5. `python3 tools/release.py` 校验交付物、输出截图、报告、调试包和校验文件。本地生成的完整包可用 `python3 tools/verify_delivery.py dist/CloudPost-2.12.0.zip` 复核摘要、文档链接、源码包与内嵌固件。测试版独立构建至 build-motion，严禁将此目录的固件用于实体设备。

[中文快速上手](docs/quick-start.zh-CN.md) · [需求](docs/requirements.zh-CN.md) · [开发计划](docs/development.zh-CN.md) · [验收记录](docs/acceptance.zh-CN.md) · [硬件调研](docs/feasibility.zh-CN.md) · [来源与许可](docs/credits.zh-CN.md)
