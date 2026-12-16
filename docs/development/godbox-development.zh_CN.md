<p align="right">
  <strong>简体中文</strong> · <a href="godbox-development.md">English</a>
</p>

# 口袋里的上帝 3.0 · 开发说明

《风车湾》是一款为 FoloToy AI Passport 设计的离线文明模拟游戏。目标板为 **ESP32-C3、8 MB Flash、无 PSRAM、240 × 320 彩屏、三个按键**。游戏无需账号、云服务或网络配置。想直接体验游戏，请看[玩法说明](godbox.zh_CN.md)。

## 从源码包构建

1. 解压后进入含有 `CMakeLists.txt`、`main/` 和 `dependencies.lock` 的目录。使用一个新的工作目录，避免覆盖已有的 `sdkconfig`。下文命令均从该目录执行。
2. 参照[环境搭建](engineering/environment-setup.zh_CN.md)安装 **ESP-IDF v5.5.3** 和 ESP32-C3 工具链。Windows 打开该版本的 ESP-IDF 终端。Linux 和 macOS 在当前终端加载对应安装目录中的 `export.sh`。首次构建通常要联网下载锁定的组件。字体和图集已包含在源码中，常规构建无须重新生成。
3. 确认第一条命令输出 `ESP-IDF v5.5.3`。在新工作目录中设置目标、编译、合并并校验镜像。任一步失败都应先解决错误。

~~~bash
idf.py --version
idf.py set-target esp32c3
idf.py build
idf.py merge-bin -o FoloToy-AI-Passport-full.bin
python tools/verify_firmware.py build
~~~

ESP-IDF 5.5.3 将上述相对输出名写入 `build/`。校验通过的完整镜像是 `build/FoloToy-AI-Passport-full.bin`。在已激活 ESP-IDF 的 Bash 中还可以直接运行 `bash tools/validate.sh --firmware`，它会从[默认配置](../../sdkconfig.defaults)独立构建、校验并在 `build/firmware/<SHA-256>/` 中保留调试归档。以上命令均不会刷写设备。

## 真机安装和存档风险

**完整镜像会替换原固件，并可能清空设置和游戏进度。** 先保存需要保留的数据。用支持数据传输的 USB 线连接 AI Passport，执行 `python -m serial.tools.list_ports -v` 确认设备，把下面两处 `PORT` 换成对应串口。仅在设备为空或接受完整覆盖时执行。

~~~bash
python -m esptool --chip esp32c3 --port PORT --baud 460800 write_flash 0x0 build/FoloToy-AI-Passport-full.bin
python -m esptool --chip esp32c3 --port PORT verify_flash 0x0 build/FoloToy-AI-Passport-full.bin
~~~

- 完整镜像从 `0x0` 开始写入。单独的应用镜像 `FoloToy-AI-Passport.bin` 只对应本项目的 `0x10000`，严禁将它写入 `0x0`。安装无须整片擦除。
- [分区表](../../partitions.csv)依次为 NVS（`0x9000`）、PHY（`0xF000`）和单个 factory 应用（`0x10000`，大小 `0x7F0000`），没有 OTA 槽。完整镜像的填充区会覆盖 NVS。开发中若要保留进度，先核对分区、写入范围和存档结构兼容性，再考虑 `idf.py -p PORT flash` 分段写入。详见[存储与刷写规则](engineering/firmware-layout.zh_CN.md)。
- 本地构建后可用 `idf.py -p PORT monitor` 查看日志，打开监视器可能重启设备。首次正常启动会显示 `GODBOX: 3.0 ready`、`NVS=ok`、`world=new year=1 pop=8`。成功恢复存档时会显示 `world=restored`。

## 代码从哪里读起

| 模块 | 职责和改动入口 |
| --- | --- |
| [gb_world.c](../../main/gb_world.c) 与 [gb_world.h](../../main/gb_world.h) | 纯 C 世界模型。由 `gb_cast` 处理神迹，`gb_advance` 推进年份，`gb_pray` 轮换祷告。亲缘使用稳定的居民 ID。 |
| [gb_session.c](../../main/gb_session.c) 与 [gb_session.h](../../main/gb_session.h) | 将按键与毫秒时钟转换为页面切换、灭世确认和存档请求。自动演化周期由 `GB_AUTO_MS` 控制，默认 8,000 毫秒。 |
| [gb_draw.c](../../main/gb_draw.c)、[gb_motion.c](../../main/gb_motion.c) 与 [gb_art.h](../../main/gb_art.h) | 页面排版、文字、动画与图块寻址。以同一个时间戳渲染一帧，直接向 LCD 发送 RGB565 数据。 |
| [main.c](../../main/main.c) 与 [BSP](../../components/bsp/) | 按键回调只发队列事件。一个 FreeRTOS 工作任务负责模拟、绘图、读取电量与 NVS 操作。LCD 传输完成回调通过信号量通知任务。 |

**内存预算。** 一帧 RGB565 需要 153,600 字节。当前实现把一帧分成八次传输，复用 19,200 字节的 240 × 40 行 DMA 缓冲区，每次传输完成后才能复用。图集占用 2,238,724 字节，和三档字库一起留在 Flash。若改变条带高度，需保证整除屏幕高度，并检查 SPI 传输上限和可用内存。

**存档兼容。** NVS 命名空间为 `godbox`，键为 `bay`。记录包含版本 `0x47420101`、CRC32 和 `gb_save_t` 的二进制内容。世界模型占 2,940 字节，另存自动演化开关。读取时校验长度、版本、CRC、开关及 `gb_world_valid`。记录无效会新建世界，后续保存可能覆盖旧记录。NVS 无法初始化时仍可在内存中游玩。改变结构布局、枚举含义或数组上限时，应更新格式版本，若须保留旧存档则实现迁移并测试。单独修改应用版本号不会转换旧数据。

## 做一次小改动

- **调整神迹。** 例如把智慧之光的五年加速改为三年。先检查 `decree`，它同时服务于神判、智慧和丰收。只改智慧时应在对应分支传入独立时长，同时修改提示、帮助和测试。新增神迹还需核对枚举顺序、祷告匹配范围、图标映射和动画。
- **调整演化。** 年度知识增长由 `gb_rate` 计算。让文明停滞时保持每年结算，确保人口年龄、疾病、粮食和亲缘仍会变化。用固定种子检查相同操作是否产生相同结果。
- **修改文字和美术。** [素材说明](../../assets/README.zh_CN.md#godbox)列出命令和许可。改中文后用 Pillow 12.2 和思源黑体 CN Medium 2.005 重新生成字库，保留 [OFL](../../assets/fonts/OFL.txt)。改像素画后用 Node.js、`playwright-core` 和 Chrome 运行 `node tools/godbox_art/export.cjs`，再加 `--check` 核对图集。最后在真机上检查字形、裁切和颜色。

## 主机测试与实测范围

解压的源码包可用 Bash、Python 3 和支持 C11 的主机编译器执行以下测试，无需连接设备。渲染测试从项目根目录读取实际图集。

~~~bash
python3 tools/gb_font.py
cc -std=c11 -Wall -Wextra -Werror -Imain \
  tests/test_gb_world.c main/gb_world.c -o test_gb_world
./test_gb_world
cc -std=c11 -Wall -Wextra -Werror -DGB_ART_HOST \
  -Imain -Iassets/fonts -Icomponents/bsp/src \
  tests/test_gb_session.c main/gb_draw.c main/gb_motion.c main/gb_session.c \
  main/gb_world.c components/bsp/src/bsp_display_rounding.c -o test_gb_session
./test_gb_session
~~~

完整 Git 工作树保留 `.github/` 后，可运行 `bash tools/validate.sh --static` 进行仓库检查和主机测试。它使用 Git 枚举文件，并需要 actionlint，缺失时脚本会尝试下载。激活 ESP-IDF 后运行 `bash tools/validate.sh` 可执行[全部检查](engineering/build-and-test.zh_CN.md)。直接解压的 ZIP 没有 Git 元数据，可按上文分别测试和构建。

3.0 已通过完整构建和主机测试，包括千年人口模拟、祷告奖惩、灭世重生、存档计时、菜单暂停和绘制边界。真机通过写入校验和启动检查，启动后观察 12 秒，前 40 帧用时 3,954 毫秒。详细按键与显示检查、断电恢复和长时间运行请按[真机检查清单](godbox.zh_CN.md#真机检查)另行验证。

真机实测的完整镜像为 2,819,536 字节。下列 SHA-256 仅标识该镜像。重新构建时，构建时间等元数据可能使哈希不同。

~~~text
063209a1e20d3ada4f4fef5a168944565f03fc799f9954155194a2c4df8bdc7e
~~~
