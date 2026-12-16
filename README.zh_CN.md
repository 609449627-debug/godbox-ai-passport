<p align="right">
  <strong>简体中文</strong> · <a href="README.md">English</a>
</p>

# 口袋里的上帝 3.0 · 风车湾

风车湾第一年，桃桃病了，木生在等一场雨。八位居民里已有五人祷告。你可以赐下一场丰收，也可以先看看他们十年后过得怎样。

[玩法说明与 13 种神迹](docs/development/godbox.zh_CN.md) · [开发、构建与烧录](docs/development/godbox-development.zh_CN.md) · [图集与字体](assets/README.zh_CN.md#godbox)

<p align="center">
  <img src="assets/images/godbox/screens/01-windmill.png" alt="风车湾的第一年" width="31%">
  <img src="assets/images/godbox/screens/02-residents.png" alt="查看桃桃的家人和健康" width="31%">
  <img src="assets/images/godbox/screens/05-stars.png" alt="星际文明的流星雨" width="31%">
</p>

上图由固件绘图代码在电脑上渲染。游戏在 FoloToy AI Passport 上离线运行，界面为简体中文。

## 玩第一局

上下选神迹，短按确定施放，双击推进一年，长按打开文明志。想先治好桃桃，开局按两次下键，再短按确定。想让时间自己流动，在文明志中开启「自动演化」，每八秒过去一年。

- 祷告达到半数再施放「神判」可赐福，五年里每年获得三倍知识。未达半数则降罚，知识停滞五年，村民照常长大、患病和离世。
- 翻阅名册追踪亲人，查看编年史回顾时代变化。首局从农耕村落起步，重新创世才从原始部落开始。
- 关机前可选「立即存档」。确认灭世会永久清空当前文明，最近七个旧纪元只留下摘要。

## 编译与复现

硬件为 ESP32-C3、8 MB Flash、无 PSRAM、240 × 320 彩屏。使用 ESP-IDF **v5.5.3**。解压源码后，在已激活的 ESP-IDF 环境中从此目录运行以下命令。

```sh
idf.py set-target esp32c3
idf.py build
idf.py merge-bin -o FoloToy-AI-Passport-full.bin
python tools/verify_firmware.py build
```

**完整镜像从 0x0 写入，会替换原固件并覆盖 NVS 中的设置和进度。** 不要将单独的应用镜像写到 0x0。首次构建需要下载依赖。查看[开发说明](docs/development/godbox-development.zh_CN.md)了解主机测试、已验证的镜像哈希、分区和存档兼容性。

游戏入口在 [main/main.c](main/main.c)，世界规则在 [gb_world.c](main/gb_world.c)，按键和时钟在 [gb_session.c](main/gb_session.c)。源码保留了原模板的驱动、文档和回归测试。实际编译的游戏文件以 [main/CMakeLists.txt](main/CMakeLists.txt) 为准。

## 致谢与许可

基于 FoloToy AI Passport 开发模板，代码与原创像素画沿用 [MIT 许可](LICENSE)。思源黑体点阵子集遵循 [SIL OFL 1.1](assets/fonts/OFL.txt)。ESP-IDF 和 Espressif 按键组件采用 [Apache 2.0](licenses/Apache-2.0.txt)。依赖各自的版权及许可声明仍适用。

