# 拾词 MyDict

拾词是一款适用于 Windows、macOS 和 Linux 的中英词典。它能自动识别中英文，按词义展示音标、词形和双语例句，还能用收藏的单词生成复习题。

[下载拾词 1.9.1](https://github.com/hippo-yf/MyDict/releases/tag/qt-v1.9.1) · [版本说明](docs/RELEASE-1.9.1.md) · [配置示例](settings.qt.example.json) · [工具说明](tools/README.md)

## 快速开始

下载对应平台的压缩包，完整解压后启动程序。首次运行会在数据目录中创建 `settings.json` 和本地词库。可用启动参数 `--data-dir` 指定其他目录。

| 平台 | 启动程序 | 默认数据目录 |
| --- | --- | --- |
| Windows | 双击 `bin/MyDictQt.exe` | 解压目录下的 `bin/` |
| macOS | 打开 `MyDictQt.app` | `~/Library/Application Support/hippo-yf/MyDictQt/` |
| Linux | 在解压目录运行 `./MyDictQt` | `~/.local/share/hippo-yf/MyDictQt/` |

首次查词无需密钥。联网后输入 `take off`，稍等片刻即可查看释义。点击输入框右侧的图标切换模式。

- **地球图标 · 在线词典（默认）**　优先显示缓存，未命中时自动联网查询。
- **蓝色鲸鱼 · AI 查词**　输入时只读缓存。按回车或点击「查询」可调用模型，已有 AI 释义时会先询问是否更新。

在 AI 模式下，点击例句中的生词或通过剪贴板查词时，如果没有缓存，程序会自动调用模型。

## 导入 4 万多条 AI 释义（可选）

我已将查好的单词和短语整理到 [MyDict-Cache](https://gitee.com/hippo-yf/MyDict-Cache)。导入后切换到蓝色鲸鱼，输入单词即可查看已有释义，**无需 API Key，也不消耗 Token**。

先启动一次拾词再退出，准备好 Git 和 Python 3。复制脚本随 1.9.1 程序包放在 `tools/` 目录中。

Windows 用户在解压目录打开终端，运行以下命令。macOS、Linux 或自定义数据目录的用户可参考[各平台复制命令](tools/README.md)。

```sh
git clone --depth 1 https://gitee.com/hippo-yf/MyDict-Cache.git MyDict-Cache
python tools/copy-word-cache.py MyDict-Cache/yance --data-dir bin
```

`yance` 是来源目录，无需更改自己的用户名或开启同步。脚本只补充缺少的 AI 释义，不会自动收藏或改变复习记录。更新时先退出拾词，运行 `git -C MyDict-Cache pull --ff-only`，再执行第二条命令。

## 日常使用

| 想做什么 | 操作 |
| --- | --- |
| 连续查词 | 点击释义或例句中的英文单词继续查词。用输入框左侧的箭头或 `Alt+←`、`Alt+→` 回看历史。 |
| 剪贴板查词 | 打开查词栏的剪贴板开关，在其他应用中复制英文单词或短语即可查询。 |
| 收藏与导出 | 点击星标收藏。「单词本」只显示收藏，可按单词或释义筛选，也可导出 CSV。取消收藏仍保留查词缓存。 |
| 复习 | 在「单词本」点击「复习」，选择「释义选择」或「选词填空」。答错或点击「不太熟」的词更容易再次出现。中途切到「查词」后，返回「单词本」可继续答题。 |
| 阅读今日词汇 | 在「今日词汇」浏览往期内容。点击「生成 / 重试」会先同步，当天没有缓存时才调用 DeepSeek 生成新闻讲解和双语例句。 |
| 调整字号和行距 | 按住 `Ctrl`，用 `+`、`-` 调整字号，用 `[`、`]` 调整行距。 |

## 主要设置

用文本编辑器打开数据目录中的 `settings.json`，参考字段旁的 `_说明` 修改，保存后自动生效。密钥只需填在本机，请勿分享含密钥的配置文件。

| 设置位置 | 用法 |
| --- | --- |
| `02_查询设置` | `Provider` 默认选用 `MyMemory`，也可选 `LibreTranslate`。`DelayMs` 是停止输入后的等待时间，默认 650 毫秒。`ShowExamples` 和 `ShowDerived` 控制例句与派生词显示。 |
| `03_窗口设置` | 窗口位置和大小自动保存。点击顶部图钉切换置顶，点击鹦鹉图标显示或隐藏动画。 |
| `DeepSeek` | `Enabled` 对应 AI 查词开关，默认关闭。要用 DeepSeek 查询新词，请填写本组的 `ApiKey`，用 `Model` 选择模型。 |
| `AIProvider`、`TeleAI` | 默认 AI 服务是 `DeepSeek`。使用天翼 AI 时，将 `AIProvider` 改为 `TeleAI` 并填写 `TeleAI.ApiKey`，默认模型为 `xing4.1-preview`。两种服务共用 AI 释义缓存。 |
| `ClipboardLookup` | `Enabled` 默认关闭。`Patterns` 可设置多个正则表达式，复制的文本完整匹配任意一条就会触发查询。 |
| `01_基本设置`、`CacheSync` | 同步默认关闭。各设备使用相同的 `username`，将 `Repository` 设为自己有读写权限的 Gitee SSH 仓库，再将 `CacheSync.Enabled` 设为 `true`。详见[共享词库说明](docs/SHARED_WORDBOOK.md)。 |
| `DailyWord` | 生成今日词汇需开启词库同步并配置 `DeepSeek.ApiKey`。`Difficulty` 控制选词难度，`MaxRequestsPerDay` 限制每天的请求次数。 |

窗口、按钮和单词本的外观在 [`styles.qss`](styles.qss) 中调整，释义字体和排版在 `settings.json` 的 `Styles` 中调整。详见[样式配置](docs/STYLING.md)。

## 界面预览

以下截图来自 Qt 1.8.2。

| 查词 | 单词本 |
| --- | --- |
| ![查词](screenshots/qt-main.png) | ![单词本](screenshots/qt-words.png) |

| 复习 | 今日词汇 |
| --- | --- |
| ![选词填空](screenshots/qt-review.png) | ![今日词汇](screenshots/qt-daily.png) |

[批量查询与失败重试](docs/BATCH-LOOKUP.md) · [考试与牛津词表](vocabulary-downloads/) · [跨平台构建和测试](https://github.com/hippo-yf/MyDict/actions/workflows/qt-build.yml)

<details>
<summary>从源码构建</summary>

项目使用 C++17、Qt 6.8+、SQLite 和 CMake。安装 Conda 和对应平台的编译工具后，在源码根目录创建环境。

```sh
conda env create -f environment.yml
conda activate mydict-qt
```

Windows 使用 Visual Studio 2022 的 C++ 桌面开发工具。在 PowerShell 中运行以下命令，去掉 `-Package` 可跳过打包。构建脚本增量更新 `bin/`，保留已有设置和词库。

```powershell
.\build-qt.ps1 -QtPrefix $env:CONDA_PREFIX -Package
```

macOS 安装 Xcode 命令行工具，Linux 安装 C++17 编译器，然后运行 `bash build-qt.sh`。

</details>

作者 **Yance Feng & Codex** · [MIT 许可](LICENSE) · [Qt 及第三方许可](QT-NOTICES.md)
