# 来源与许可

- [离线试听页](../dist/Music.html)与无损 WAV 由本项目的 C 混音器导出，MP3 选段用 FFmpeg 编码。乐谱、波表和效果声由 `tools/score.py` 生成。
- 游戏逻辑、中文文案、手绘像素精灵、背景生成器、图标、15 首原创配乐及 29 个合成音效均为本项目制作。没有导入商业游戏的代码、美术、音乐、地图或第三方复刻工程代码。
- 板级组件来自 [FoloToy AI Passport](https://github.com/FoloToy/ai-passport/tree/b2c65ce162dfe18803af60040a038ff136132af3)，MIT，见 [版权说明](../components/board/LICENSE)。从本地已有的同款设备依赖副本提取，驱动源文件与上游该提交的 Git 对象核对一致。显示头删去未用的 LVGL 部分，构建列表仅选用板端所需模块。ADC 采样、输入层和屏幕提交策略由本项目实现。
- Espressif esp_codec_dev 1.6.2 取自本机缓存的裁剪版，[许可证](../components/esp_codec_dev/LICENSE)。编译环境为 ESP-IDF v5.5.4。依赖各自遵循随附的许可声明。
- 栅格字形使用 Noto Sans CJK SC 字体，遵循 SIL Open Font License。见 [字体声明](Noto-CJK-copyright.txt)。工程不分发原字体文件。
- 电脑验收使用 [PassportSim](https://github.com/BlackHole1/passportsim) 1.0.3 Web 发行版，WASM ABI 3，MIT。离线播放器内置该运行时，附带其许可与 esp-rom-elfs 声明，未使用发行包内的演示固件。

## 2.12.0 分发文件

- 更衣室五个部位图标、邮封条纹展示台、色格与锁标记由项目用 RGB565 绘图函数制作，复用现有角色和字体。

- [ESP-IDF 许可](ESP-IDF-LICENSE.txt)与[板级组件许可](../components/board/LICENSE)随源码保留。各依赖的许可适用于对应组件。
- 试玩页沿用 [PassportSim 许可](../dist/evidence/sim-LICENSE)、[第三方声明](../dist/evidence/sim-THIRD_PARTY.md)、[esp-rom-elfs 许可](../dist/evidence/licenses-esp-rom-elfs.LICENSE)和[补充声明](../dist/evidence/licenses-esp-rom-elfs.NOTICE)。网页可离线使用。
- [立项调研](feasibility.zh-CN.md)列出的其他游戏仅为参考。项目没有为自制代码、美术和音乐另行指定开源许可。
