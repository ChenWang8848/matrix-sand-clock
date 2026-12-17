# ESP8266 七星虫点阵时钟与重力沙漏

32×8 点阵屏工程，包含网络时钟、拾音律动、重力流体和可调沙漏。固件支持浏览器 OTA。

![外壳正面](diagrams/front.png)

| 目录 | 内容 |
| --- | --- |
| [firmware](firmware) | ESP8266 NodeMCU PlatformIO 源码、最新 OTA 固件及升级步骤 |
| [docs](docs) | 使用手册、重力校准、装配说明和原始设计参考 |
| [enclosure](enclosure) | Blender 源文件、生成脚本及三件打印 STL |
| [diagrams](diagrams) | 接线、电源分线、外壳安装及模型示意图 |

最新操作以 [固件说明](firmware/README.md) 为准。Word 使用手册记录的是早期 OTA 版本，长按操作以新固件说明为准。

进入 firmware 目录后运行 pio run 编译。正常使用时可从 MIC 界面按住 2.5 秒进入 OTA。屏幕显示 A 和 B 两组本次升级使用的数字。
