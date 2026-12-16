<p align="right">
  <strong>简体中文</strong> · <a href="README.md">English</a>
</p>

# 资源目录（Assets）

本目录集中存放可复用的资源（字库、图片、音乐等），按资源类型分子目录管理。每个资源放在其类型对应的子目录，并记录放置路径、命名方式、集成方式与来源/许可。二进制资源（字体、图片、音频）不属于纯 markdown 文档，请勿与文档混放。涉及版权/授权的资源需注明来源与许可。

## 字库（fonts）

可复用的字库文件与生成的字库源码放在 `fonts/`。

- 命名要能反映字族、字重、字级与格式。
- 记录来源、许可、字符范围、转换命令与目标放置路径。
- 添加字库前评估 Flash 与内部 RAM 影响；ESP32-C3 无 PSRAM。
- 不提交许可不允许分发的字库。

## 图片（images）

可复用的源图与生成的显示资产放在 `images/`。

| 文件 | 尺寸与格式 | 用途与来源 |
| --- | --- | --- |
| [`images/home.jpg`](images/home.jpg) | 3840 × 2160，JPEG | 嵌入中英文项目 README 的产品主图，突出 AI Passport 产品形象与开放、人人可创作的理念。 |
| [`images/readme-hardware-specs.png`](images/readme-hardware-specs.png) | 2172 × 724，PNG RGBA | 保留为可选技术参考图，不再用于首页主视觉。于 2026-09-17 使用内置图像生成工具为本仓库生成；已根据文档中的硬件能力契约核对图中的六项标签与参数。 |
| [`images/logo-wordmark.png`](images/logo-wordmark.png) | 1648 × 336，PNG RGBA | 从仓库原始 `images/logo.png` 中精确裁切并去除背景的黑色字标；用于中英文项目 README 的浅色主题。 |
| [`images/logo-wordmark-dark.png`](images/logo-wordmark-dark.png) | 1648 × 336，PNG RGBA | 提取字标的白色版本；README 使用 `<picture>` 在 GitHub 深色主题下显示。 |

- 使用描述性命名，并记录尺寸、像素格式、转换步骤与目标路径。
- 优先采用适合 240 × 320 RGB565 显示的格式，并纳入 Flash 与内部 RAM 考量。
- 许可允许时保留可编辑源文件，并记录来源与许可。
- 图片中不得包含设备二维码秘密、凭证或个人数据。

## GODBOX

[风车湾](../docs/development/godbox.zh_CN.md)使用下列已生成的资源构建。修改文案或画面后，在仓库根目录执行对应命令。

**字库。** 游戏使用 Adobe [思源黑体简体中文 Medium](https://github.com/adobe-fonts/source-han-sans) 2.005 版的点阵子集。分发子集时请保留 [SIL OFL 1.1 许可](fonts/OFL.txt)。安装 Pillow 12.2 后，将原版 `SourceHanSansCN-Medium.otf` 传给[生成器](../tools/gb_font.py)。脚本校验源字体的 SHA-256，收集可打印 ASCII 字符和 `main/gb_*.[ch]` 字符串中的非 ASCII 字符，生成 12、14、18 像素三档字形，每像素用 4 位记录覆盖度。

```bash
python3 tools/gb_font.py --font /path/to/SourceHanSansCN-Medium.otf
python3 tools/gb_font.py
```

第二条命令检查[字符清单](fonts/gb_font.chars)和[渲染器](../main/gb_draw.c)使用的[点阵数据](fonts/gb_font.inc)，无需源字体。

**像素画。** [原创绘图源码](../tools/godbox_art/)沿用仓库的 [MIT 许可](../LICENSE)。准备好 Node.js、`playwright-core` 和 Chrome 后，可导出七幅 240 × 320 场景、人物动作、头像、树木、绵羊和图标。游戏将[图集](images/godbox/gb_art.bin)按[声明的顺序](../main/gb_art.h)以小端 RGB565 图块嵌入 Flash。第二条命令在本地重绘图块，逐字节核对图集。

```bash
node tools/godbox_art/export.cjs
node tools/godbox_art/export.cjs --check
```

## 音乐与音效（music）

可复用的音乐与音效源码放在 `music/`。

- 记录来源、许可、采样率、位深、声道、转换命令与目标路径。
- 与当前 BSP 音频路径匹配时优先采用 16 kHz、16 位单声道 PCM。
- 嵌入音频前评估 Flash 与内部 RAM 成本；长录音应流式或分块。
- 无再分发许可不提交媒体文件。
