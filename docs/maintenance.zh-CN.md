# 云端邮差 2.12.0 · 工程维护

[项目首页](../README.md) · [需求](requirements.zh-CN.md) · [设计与版本演进](development.zh-CN.md) · [验收报告](acceptance.zh-CN.md) · [来源与许可](credits.zh-CN.md)

## 选择文件

| 使用场景 | 使用文件 | 约束 |
| --- | --- | --- |
| 下载试玩 | [CloudPost.html](../dist/CloudPost.html) | 下载到本地，用 Chrome 或 Edge 打开。网页存档与设备独立 |
| 首次安装 | [cloudpost-full.bin](../dist/cloudpost-full.bin) | ESP32-C3、8 MiB，从 `0x0` 写入，覆盖引导程序、分区和 NVS |
| 保留游戏进度升级 | [cloudpost.bin](../dist/cloudpost.bin) | 从 `0x10000` 写入，先核实原有引导程序与[分区](../partitions.csv)匹配 |
| 核查发布文件 | [SHA256SUMS](../dist/SHA256SUMS) | 克隆后运行 `(cd dist && sha256sum -c SHA256SUMS)`，核对仓库内公开交付文件 |
| 定位错误 | [构建清单](../dist/evidence/manifest.json) | 用启动日志的版本与 ELF 摘要匹配原构建，重新编译后的 ELF 可能不同 |

实体板仅使用正式固件。全量镜像未填充到 8 MiB 末尾。应用更新会复位设备，请先结束当前游戏。串口重新连接也可能触发 USB 复位，建议一次连续采集。Motion 版启动后先拿稳，等到 `tilt ready=1` 再验证倾斜。首条首页记录可能早于校准。

## 维护入口

| 需求 | 实现 | 检查 |
| --- | --- | --- |
| 跳跃、道具、星级、挑战、结算 | `main/game.c`、`main/game.h` | `tests/unit.c`、`tests/gameplay.c`、`tests/modes.c` |
| 方向键、体感与恢复 | `main/control.c`、`main/main.c`、板级驱动 | `tests/controls_long.c`、`tests/sim.mjs` |
| 背景、动画、中英文字形 | `main/render.c`、`tools/art.py`、`tools/sprites.py` | `tests/shots.c`、`tests/effects.c` |
| 分块、双缓冲、DMA | `main/main.c` 的 draw 和完成回调 | `bash tools/display_host.sh` |
| 乐谱、音量与音效 | `main/sound.c`、`tools/score.py` | `bash tools/audio.sh` |
| 存档与电量计 | `main/main.c` | `bash tools/storage_host.sh` |

## 更衣室专项复测

完成正式构建、解包模拟器并运行主机测试后，执行 `WARDROBE=1 RESULT=.work/wardrobe node tests/sim.mjs`。正式验收脚本包含此步骤。打包阶段逐像素比对两种语言、五个部位、七个款式和返回项的静态区域。角色和粒子按时间变化，另看[混搭图](../dist/evidence/wardrobe.png)。核对早退保存用 [power 报告](../dist/evidence/power-report.json)。

## 从干净目录构建

1. 按[项目首页](../README.md)准备 ESP-IDF 5.5.4、主机工具与字体。仓库已包含 `main/art.inc` 和 `main/score.inc`，直接构建无需重新生成。修改文案后需要更新字形。
2. 执行 `bash tools/build.sh` 生成正式的合并镜像、应用和完整 ELF。对比发布文件时使用仓库里的原始 BIN，构建时间和本地路径均可能影响重建结果。
3. 单独验证游戏规则用 `bash tools/test.sh`。完整回归需 PassportSim 1.0.3 Web 压缩包，将 `SIM_ARCHIVE` 指向它，并准备 Playwright、Chrome、FFmpeg 及 ffprobe。建议在独立工作副本执行，运行会生成构建目录并更新 dist。

```bash
RUN_SECTORS=1 RUN_DISPLAY_LAB=1 RUN_BROWSER=1 bash tools/accept.sh
python3 tools/verify_delivery.py dist/CloudPost-2.12.0.zip
```

`build-motion/` 是模拟器注入传感器信号的专用构建，不能刷到设备。实机证据与历史基线来自对应版本的独立采集，重新跑模拟器不能生成实机记录。复核时按版本查阅[实机和电脑验收](acceptance.zh-CN.md)。

## 交付和归档

- 仓库包含正式源码、构建脚本、双语指南、固件、网页、原声和验收材料。仓库内的 NVS 测试样本由自动测试生成。保留已脱敏的实机摘要，原始实机串口文件只在本地归档。
- 公开网页使用同一合并镜像与移除 DWARF 的 ELF，保留模拟器用到的符号和固件存档标识。完整 ELF、MAP 和工程路径仅保留在本地调试包中。
- 本地完整 ZIP 内的校验清单另含调试和源码子包。Git 不跟踪这些本地归档。源码以仓库为准。
- 历史版本、开发缓存、旧录像源文件及构建目录移到项目外的「待清理」目录。回查时先看归档说明，避免覆盖现有代码。正常开发可以从源码重建 `build/`、`build-motion/`、`.work/` 与 `sdkconfig`。
