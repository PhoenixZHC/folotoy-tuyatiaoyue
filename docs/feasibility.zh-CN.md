# AI Passport 竖屏跳跃游戏选型与显示预算

**2.11.0 采用 32 行分块、双缓冲与异步 DMA。** 当前构建使用 ESP-IDF 5.5.4。两块 240 × 32 的 RGB565 缓冲共占 30 KiB，每条带仅传有变化的横向范围。实机测量与模拟器结果分开列在[验收报告](acceptance.zh-CN.md)。

以下保留立项时基于 AI Passport [上游 b2c65ce](https://github.com/FoloToy/ai-passport/commit/b2c65ce162dfe18803af60040a038ff136132af3) 的方案比较。20 行和固定远景用于早期估算，正式版采用滚动背景和像素比较。

## 1. 开源调研

本次查阅了候选项目的公开说明、文件结构和许可信息，没有找到可直接用于 AI Passport 两种版本的现成工程。成品使用独立的 C 游戏逻辑、飞鼠邮差角色、合成音乐和原创关卡。

| 项目 | 可参考的内容 | 采用边界 |
| --- | --- | --- |
| [TechAlberto / doodle-jump-wii](https://github.com/TechAlberto/doodle-jump-wii/tree/4465869add9d5ff9fe2d3203e9512e6d226d13d8) | C，MIT。输入、逻辑、显示、音频分层，带自动回放和耗时统计 | Wii 的 GX 显示、音频和手柄接口依赖专用平台。优先参考测试设计 |
| [lucasHeig / doodleJump-arduino](https://github.com/lucasHeig/doodleJump-arduino/tree/f1edd7534d41a8bd6e8af3419db846b802f15fb4) | MIT。Arduino Uno、LSM9DS1，适合参考小型设备的倾斜操控 | 5 × 8 LED 点阵，无法用来预测彩屏开销 |
| [rvh2509 / BallJump](https://github.com/rvh2509/BallJump/tree/774fa44b54bb27f8a4bb33224b8b1f8cdbf46ae1) | ESP32，支持摇杆和 LIS3DH 双输入 | SSD1306 单色 OLED，未发现明确许可证。仅参考公开描述 |
| [WHY badge 示例](https://github.com/matteohoeren/why-badge-crude-doodlejump) | ESP32-P4 徽章，仓库根许可 GPL-3.0 | 作者注明体感未完成，素材因崩溃停用，移植优先级低 |
| [云桥疾跑](https://github.com/lewangdev/skyrail-dash/tree/1250bfe6eb08cdfe67b00e171012204751149d87) 与 [驭风龙歌](https://github.com/lewangdev/skybond/tree/66caedb7cd6a80ed0d0d7f209cc54efedc2c47d2) | 同款硬件。前者参考体感校准与按键回退，后者参考 RGB565 分段发送和完成通知 | 具体经验见上游[体感说明](https://github.com/FoloToy/ai-passport/blob/b2c65ce162dfe18803af60040a038ff136132af3/docs/reference/lewangdev/motion-input-games.zh_CN.md)和[显示说明](https://github.com/FoloToy/ai-passport/blob/b2c65ce162dfe18803af60040a038ff136132af3/docs/reference/lewangdev/direct-rgb565-games.zh_CN.md)。横屏参数需换算，其他游戏菜单的实测 FPS 不能当成本项目结果 |

若实际复用 MIT 代码，保留对应版权声明和许可文本。仓库许可不能替代第三方图像、音乐、商标的授权。本评估没有引入第三方游戏代码或资源。

## 2. 两个版本共用一套游戏逻辑

根据[产品规格](https://github.com/FoloToy/ai-passport/blob/b2c65ce162dfe18803af60040a038ff136132af3/docs/hardware-design/specifications.zh_CN.md)，两版均采用 ESP32-C3、8 MB Flash、无 PSRAM、ST7789P3。输入层统一输出有符号横移量和独立的确认事件。角色自动弹起，左右控制空中落点，向上越过取景线时移动镜头。固定步长计算下落过程中脚底是否穿过平台顶面，避免掉帧时穿透。按可达跳高、横移能力和反应时间保留至少一条可达路线。

- **标准版。** 上键向左、下键向右，确定负责开始、暂停或重试。三键共用 ADC，无法可靠组合。方向用按下和释放事件，避免等待单击判定。[默认按键锁](https://github.com/FoloToy/ai-passport/blob/b2c65ce162dfe18803af60040a038ff136132af3/components/bsp/include/bsp_pins.h#L67-L78)约 40 ms 确认按下、120 ms 确认松开或换键。假设横移速度 150 px/s，仅松开延迟就会多走约 18 px。先测原版，再试游戏专用去抖档，记录误触、长按断触、反向响应和过冲。菜单可保留原参数。
- **Motion 版。** 当前[体感接口](https://github.com/FoloToy/ai-passport/blob/b2c65ce162dfe18803af60040a038ff136132af3/components/bsp/include/bsp_motion.h)已提供 QMI8658A 驱动。先试 `bsp_motion_init(BSP_MOTION_ACCEL)`，独立任务连续取得新样本后再开启体感。开局握稳校准，以重力侧向分量控制速度，加小死区、低通和限幅。实机确认竖屏轴向。初始化失败保留按键，单次重复采样跳过，持续失联时暂停并切回按键，恢复后由玩家选择切回。
- **共同策略。** 运行时只维护可见物体和少量预生成平台。物理与显示解耦，渲染时冻结一份场景快照。慢帧可跳过一次显示，脏区对比上一次完整送出的画面。音效单独送 I2S，最高分在结算时写入。

## 3. 分块绘制、双缓冲和 DMA

[屏幕配置](https://github.com/FoloToy/ai-passport/blob/b2c65ce162dfe18803af60040a038ff136132af3/components/bsp/include/bsp_pins.h#L11-L28)为 80 MHz 单数据线 SPI、RGB565。[BSP 初始化](https://github.com/FoloToy/ai-passport/blob/b2c65ce162dfe18803af60040a038ff136132af3/components/bsp/src/bsp_display.c#L146-L176)已设置 `SPI_DMA_CH_AUTO`、单笔上限 38,400 B 和队列深度 10。直接调用 `bsp_display_init()`，通过 `bsp_display_panel()` 与 `bsp_display_io()` 控制屏幕。游戏独占送屏，不启动 LVGL 刷屏任务。

**推荐先用两块 240 × 20 的片内 DMA 缓冲。** 每块 9,600 B，合计 18.75 KiB，全屏 16 笔。整屏一帧为 150 KiB，全帧双缓冲需 300 KiB。启动时一次分配并对齐，留出任务栈、音频和 DMA 描述符空间。素材存在 Flash，按面板字节序预转换，避免重复交换。圆角按 BSP 的 30 px 遮罩处理。

1. 先合成 A，调用 `esp_lcd_panel_draw_bitmap()` 异步送出。立即在 B 合成下一块。
2. `on_color_trans_done` 在中断中只发送完成通知。显示任务在 B 已画好且 A 已完成后提交 B，再复用 A。信号量初始为空，最多一块在途。最后一块也要收尾，超时或提交失败时先确认总线空闲再复用。
3. [ST7789 驱动](https://github.com/espressif/esp-idf/blob/v5.5.3/components/esp_lcd/src/esp_lcd_panel_st7789.c#L201-L228)每次设置列和行窗口，[SPI 驱动](https://github.com/espressif/esp-idf/blob/v5.5.3/components/esp_lcd/spi/esp_lcd_panel_io_spi.c#L205-L222)发窗口命令前会等待已排队事务。队列深度 10 不代表可并行发送十个窗口。收益来自绘制与传输重叠。双缓冲可避免覆盖在途内存，屏幕扫描撕裂仍要实测。

## 4. 最有价值的优化是让背景固定

80 MHz 下整屏像素传输下限为 `240 × 320 × 16 ÷ 80,000,000 = 15.36 ms`。30、40、50、60 FPS 的全屏像素带宽占用分别为 46.08%、61.44%、76.80%、92.16%。60 FPS 每帧只剩约 1.31 ms 的总线时间给命令和空隙，CPU 可在 DMA 期间并行绘制。若实机只能稳定使用 40 MHz，整屏下限升至 30.72 ms。

保持远景固定，仅移动平台和角色。按新旧包围框、阴影和计分变化标记脏区，每条取横向最小覆盖范围。重画窗口内的背景及所有相交物体，按实际窗口宽度紧密排布像素。全景变化、切页或脏区过碎时改用全宽条带。先把全宽路径做成正确性对照，再增加局部路径。

用 [display_budget.py](display_budget.py) 做了 1,600 帧合成负载估算。固定背景，20 × 24 的物体每帧横移 5 px，8 个 40 × 8 的平台每帧纵移 3 px，另更新 60 × 12 的分数区。表内为均值，未计指令、绘制、调度、等待和音频。

| 每块行数 | 两块内存 | 每帧窗口 | 传输面积占比 | 纯像素耗时下限 |
| ---: | ---: | ---: | ---: | ---: |
| 16 | 15 KiB | 14.40 | 14.95% | 2.30 ms |
| 20 | 18.75 KiB | 12.75 | 16.33% | 2.51 ms |
| 32 | 30 KiB | 10.00 | 22.64% | 3.48 ms |
| 40 | 37.5 KiB | 8.00 | 29.75% | 4.57 ms |

20 行是折中起点。对同样的场景，16 行传的数据更少，32 行窗口更少。实际最优值取决于换窗和绘制成本。若背景也逐像素滚动，按整屏预算重新评估。运行 `python3 docs/display_budget.py` 可复算。

## 5. 立项时的原型验证计划

- 用同一段固定输入回放，对比全宽和局部路径的逐帧结果。覆盖跨条带、背景恢复、快速反向、暂停、重开和跳过显示。模拟延迟回调和提交失败，检查在途缓冲未被改写。
- 真机对比单缓冲串行、双缓冲全宽、双缓冲局部三组，分别测试 16、20、32 行。每组持续卷屏并播放音效，记录从开始绘制到最后一块 DMA 完成的 P50、P95、P99、最慢帧和超时率，同时记录最小剩余堆、最大连续 DMA 块。
- 建议首轮以 30 FPS 下 P99 ≤ 33.33 ms 为目标，单独统计调度迟到。用慢动作录像测按下、松开和反向到可见位移的时间，检查拖影与撕裂。两版分别验证，Motion 版另测校准、掉线回退和恢复。稳定后才上调显示帧率。
