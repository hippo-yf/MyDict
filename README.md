# 拾词 MyDict — C++ / Qt

本仓库当前仅维护 Qt Widgets 版本：C++17、Qt 6、CMake、Conda，支持 Windows、macOS、Linux。作者 **Yance Feng & Codex**，应用源码 MIT 许可。保留逐义双语释义、DeepSeek、收藏/查询统一 SQLite、历史、分页、字体样式热更新、复习、今日词汇、动画、导入和 Gitee 同步。

跨平台接入与缓存格式见 [共享词库说明](docs/SHARED_WORDBOOK.md)，配置参考 [共享用户示例](configs/shared-user.example.json)。已有 C# 公共格式缓存仍兼容；C# 和原生 C++ 客户端源码、构建及开发分支已移除，旧发布标签保留。

## Qt 1.8.3 下载

[下载 Qt 1.8.3](https://github.com/hippo-yf/MyDict/releases/tag/qt-v1.8.3)。提供 Windows x64 便携 ZIP、Linux x64 压缩包，以及 macOS arm64 / x64 的 `.app` 压缩包，随包提供 SHA256 校验值和运行库，无需安装 Conda。

Windows 解压后运行 `bin/MyDictQt.exe`，Linux 解压后运行顶层 `MyDictQt` 启动脚本。macOS 按处理器选择对应压缩包，解压后运行 `.app`。macOS 使用临时签名，尚未经过 Apple 公证，首次启动可能需要在系统安全设置中允许打开。

支持「今日词汇」、释义选择与选词填空复习，按复习权重排列收藏词汇，支持页码跳转。今日词汇包含新闻来源、配图、逐句双语摘要、语法样式、例句及词形派生，点击生成前先同步缓存，收藏由星形按钮手动控制。缓存保留已查询和取消收藏的词，只增加或更新。

1.8.3 将窗口控件样式集中到带中文分组注释的 `styles.qss`，保存后自动刷新；单词本字体、字号、字重及行高也在此配置。JSON 只保留功能及释义富文本排版。升级时请保留自己的设置、样式、字体和词库文件，详见 [1.8.3 更新说明](docs/RELEASE-1.8.3.md)。后续更新说明与 README 均使用中文。

## 界面预览

以下为 **Qt 1.8.2** 使用独立演示词库渲染的界面截图（720 × 720）。词条和新闻均为演示内容，不含个人词库、账号或 API 设置。

| 查词 | 单词本 |
| :---: | :---: |
| ![Qt 查词页面](screenshots/qt-main.png) | ![Qt 单词本页面](screenshots/qt-words.png) |

| 选词填空 | 今日词汇 |
| :---: | :---: |
| ![Qt 选词填空页面](screenshots/qt-review.png) | ![Qt 今日词汇页面](screenshots/qt-daily.png) |

查词支持逐义中文、词形变化、搭配和语法配色；单词本显示来源图标与收藏状态。复习可以随时切换到查词页面，返回后继续；今日词汇展示逐句双语摘要与用法。

## 编译和程序

界面外观可编辑设置目录中的 `styles.qss`，保存后自动刷新；功能及释义排版保留在 `settings.json`。选择器、示例和兼容规则见 [样式配置说明](docs/STYLING.md)。本地编译不会覆盖已有的个人 QSS 文件。

| 平台 | 架构 | 本次验证 |
| --- | --- | --- |
| Windows 10/11 | x64 | VS2022 + Conda Qt6 本机编译、离线测试、脱离 Conda 启动验证 |
| Linux | x64 | Debian 12 / WSL + Conda Qt6 原生编译、离线测试、脱离 Conda 启动验证 |
| macOS | Apple Silicon arm64、Intel x64 | GitHub Actions 原生编译、离线测试、打包、脱离 Conda 启动验证 |

三平台自动构建入口：[GitHub Actions](https://github.com/hippo-yf/MyDict/actions/workflows/qt-build.yml)。每个成功任务提供程序压缩包、SHA256 和测试结果。不同平台的二进制由对应平台编译，macOS 的两个架构分别打包。

本地编译目录是 `build/windows`、`build/linux`；便携包位于 `dist/`。`MyDictQt` 是 GUI，`MyDictTool` 是命令行导入/维护工具。开发目录内先前复制的 C# 文件保留在本机，Qt 的 CMake 只编译 `src/` 中的 C++，不编译这些 C# 文件。

## 建立 Conda 环境

```sh
conda env create -f environment.yml
conda activate mydict-qt
```

Windows 另需 VS2022 的“使用 C++ 的桌面开发”组件和 Windows SDK。macOS 另需 Xcode Command Line Tools (`xcode-select --install`)。Linux 可使用 Conda 编译器：

```sh
conda install -c conda-forge cxx-compiler patchelf
```

Windows：

```powershell
.\build-qt.ps1
# 已有 Qt Conda 环境可直接复用：
.\build-qt.ps1 -QtPrefix C:\path\to\conda\envs\mydict-qt -Package
```

macOS / Linux：

```sh
bash build-qt.sh
python tools/package-qt.py --build build/darwin --prefix "$CONDA_PREFIX"
# Linux 的默认构建目录是 build/linux
```

直接使用 CMake：

```sh
cmake -S . -B build/native -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH="$CONDA_PREFIX" -DBUILD_TESTING=ON
cmake --build build/native --parallel 4
QT_QPA_PLATFORM=offscreen ctest --test-dir build/native --output-on-failure
```

Windows 的 `CMAKE_PREFIX_PATH` 使用 Conda 环境下的 `Library`，生成器使用 `Visual Studio 17 2022` 和 `-A x64`。源码兼容 Qt5.15 / Qt6 的公共 API，但本次实际构建和发布使用 Qt6。

## 操作规则

- 深紫色顶栏、查词/单词本两个完整页面，无设置按钮。支持窗口拖动、边缘缩放、最小化、最大化及窗口位置恢复。
- 自动识别中英文。普通在线查询在输入停止后防抖触发；DeepSeek 模式下输入只读缓存，点击查询、回车或点击未缓存的释义单词才联网。已有 DeepSeek 释义时，手动重新查询先确认；取消保持原内容。
- 输入栏来源按钮在蓝色 DeepSeek 鲸鱼与白色在线词典地球图标之间循环，同时决定查询来源和页面显示来源。普通在线服务仍由 JSON 的 `Provider` 配置；`DeepSeek.Enabled` 保存这两类来源的选择。切换立即读取对应来源的缓存，无该来源时保留单词并提示查询，不发起 API 调用，也不弹出开关状态提示。查询按钮会更新所选来源。Alt+左右键跳转历史；Ctrl+R 在 DeepSeek 模式下不发起付费调用。
- 逐个含义显示对应中文、双语例句、音标、词形、派生及双语搭配；例句和解释使用语法分段颜色、粗体及斜体。英文词 hover 下划线，点击继续查词。词性标签可过滤，All 显示全部。隐藏旧 AI 提示、来源/模型/时间长文字和例句“句法”说明。
- 查词星标可以收藏和取消收藏。单词本每页只读取 50 条摘要与来源元数据，点击词条再读取完整释义。右侧最多两个来源图标（DeepSeek、普通在线），和星标/X 垂直居中。
- X 只移除未收藏词；收藏词必须先取消收藏，数据库事务同样阻止直接删除。删除包含全部来源和历史，保留同步删除标记，防止旧快照复活。
- 单词本摘要仍优先 DeepSeek；完整正文只显示来源按钮所选的那一类释义，组内读取最新查询结果。历史、单词本打开、启动恢复及同步刷新均遵循该选择，缺少所选来源时不自动显示另一类释义。
- Ctrl+加号/减号调整解释与单词本字号，Ctrl+[ / ] 调整行距。设置保存到 `settings.json`，外部修改后热更新。字体优先从 `fonts/` 按名称匹配，再由系统匹配。

字体目录只索引 OpenType 名称元数据，不会注册全部附带字体。Qt 仅注册当前界面、正文、英文词头所需的本地字体族及其粗体、斜体变体；当前词条有音标时才加入音标字体。修改字体设置或切换词条后重新计算所需字体，取消不再使用的本地字体注册。仅当界面或正文经过系统回退仍缺少常用中文字形时，才加载附带的 Noto Sans SC。未被使用的 Nerd Font、Noto、其他 `fonts/` 文件和 C# 专用字体设置均不会导致提前加载。此策略不改变 Qt 的系统字体渲染后端。

Windows 版默认使用 FreeType 字体后端，避免部分系统上 DirectWrite 字体数据库初始化造成数百 MB 的额外占用，同时支持音标、中文、粗斜体和可变字体。解释区优先使用本地字体中实际提供的粗斜体，避免系统里同名旧字体的合成样式干扰。macOS/Linux 继续使用各自的默认后端。排查显示差异时可运行 `MyDictQt.exe -platform windows:fontengine=directwrite` 或 `MyDictQt.exe -platform windows:fontengine=gdi`；显式的 `QT_QPA_PLATFORM` 平台参数也会保留（裸 `windows` 使用本程序的 FreeType 默认值）。设置在创建窗口前生效，不需要修改个人 `settings.json`。

Windows 自动测试额外通过真实窗口验证 1x/1.5x 额外缩放下的字形与字体热更新，报告记录包含系统缩放在内的实际 DPR。打包测试同时验证原生窗口启动，记录私有内存和工作集，并以 384 MB 私有内存上限防止启动占用回退；该上限是回归保护，不是通常的运行占用。实测值仍取决于系统字体、词条与显示缩放。

Windows 本机可运行 `./tools/Measure-Memory.ps1 -QtPrefix <Conda环境目录> -CompareDirectWrite`，在独立测试目录对照默认后端与 DirectWrite。可另加 `-DataSnapshot <words-shared.sqlite路径> -Username <该词库身份>` 测量已有词库；脚本通过 SQLite 只读备份创建副本，关闭网络功能，保存采样报告并退出所有测试窗口，不改动原词库。

2026-11-04 同机、同一 Release 构建和全部附带字体的 20 秒启动对照：空词库的私有内存由 DirectWrite 的 618.8 MB 降至默认后端的 42.4 MB；5929 词 SQLite 副本由 612.5 MB 降至 42.6 MB，工作集约 77.7 MB。这里只恢复启动时所需内容，不预载完整词库；后续渲染和操作的占用会随当前内容变化。
- 在线 HTTP 及解析在独立 QThread；SQLite、分页、迁移、导出和同步在后台执行。启动先显示界面，完整释义按需载入。

## 设置和数据目录

程序首次启动生成 `settings.json`。示例见 [`settings.qt.example.json`](settings.qt.example.json)，每组带中文说明。默认 `username` 留空以隔离不同设备，`CacheSync` 和 DeepSeek 默认关闭，密钥为空；普通来源支持 MyMemory、LibreTranslate、Free Dictionary API 和 Wiktionary。

共享时，同一个人在 C# 和三平台 Qt 的本地设置中手动填写**相同的 `username` 和 `CacheSync.Repository`**，各设备保留独立的 `DeviceId`、SSH 路径及 API 密钥。`username` 是词库身份，不是 Gitee 登录名；留空生成的本机身份不能保证跨设备相同。不要复制整份真实设置，也不要把示例中的 `your-user` 作为所有人的默认身份。

```json
{
  "DeepSeek": {
    "Enabled": false,
    "ApiKey": "在此填写自己的密钥",
    "Endpoint": "https://api.deepseek.com/chat/completions",
    "Model": "deepseek-flash",
    "TimeoutSeconds": 90,
    "MaxTokens": 8192
  }
}
```

模型名称由用户按服务提供方实际支持情况配置。测试不使用真实 API Key，也不会消耗付费额度。旧 Windows `ProtectedApiKey` 不可跨平台解密，请在 Qt 配置中重新填写 `ApiKey`。

Windows 默认在程序旁保存；macOS / Linux 默认在 Qt 的系统用户数据目录（通常 `~/Library/Application Support/hippo-yf/MyDictQt`、`~/.local/share/hippo-yf/MyDictQt`）。所有平台均可指定：

```sh
MyDictQt --data-dir /path/to/mydict-data
MyDictTool --data-dir /path/to/mydict-data --check
```

词库统一为：

```text
<data-dir>/profiles/<username>/words-shared.sqlite
```

单个 SQLite 文件保存所有来源、收藏、历史、删除事件和导入错误。分页不解码 BLOB。C# 与 Qt 的公共载荷使用 `MYDICT-JSON1` 加换行作为前缀，随后是 UTF-8 JSON，字段采用相同的 PascalCase；数据库 `payload_format` 为 `mydict-json-v1`。JSON 仍保存在 SQLite BLOB 中，不生成独立 JSON 查询缓存。

旧本地 `words-qt.sqlite`、C# 的 `words.sqlite` 和远端旧快照均保留。Qt 启动显示窗口后，在后台只读导入旧 Qt 库；新版 C# 可读取旧二进制 XML、旧 Qt JSON 和公共 JSON，并把旧内容转换为公共快照。Qt 不尝试解析旧 .NET 二进制 XML，需要由新版 C# 完成这一步转换。历史和导入错误属于本地状态，不在设备间合并。

## 接入现有共享词库

三平台 Qt 使用相同 username 和 Gitee 仓库地址，各自配置本机 SSH 权限，启用 CacheSync 后点击同步即可。现有 `words-shared.sqlite` 和公共快照直接兼容，旧 Qt 库仍在后台只读导入，无需删除或重新查询。

已经导出的 `mydict-portable-v1` NDJSON 迁移文件仍可导入。旧 .NET 二进制 XML 需要先使用历史版本工具转换；当前 Qt 源码树不再附带 C# 导出工具。原始旧库应保留。

Qt 目标配置 `username` 应与源库相同，再执行：

```sh
MyDictTool --data-dir /path/to/qt-data --import-json /path/to/mydict-migration.ndjson --check
```

也可在单词本的“⋯”菜单选择迁移文件。导入为一个事务，错误回滚，重复导入幂等。此方式用于离线搬运；启用公共同步后无需为每次设备间交换重复导出。

## 导入编号单词本

```sh
MyDictTool --data-dir /path/to/data --import-wordbook /path/to/1.txt --dry-run
MyDictTool --data-dir /path/to/data --import-wordbook /path/to/1.txt --concurrency 4 --delay-ms 1500 --retries 2
```

输入格式为 `1, word [音标] 英译中`，自动规范化去重。并发范围 1–32，请求启动间隔全局共享。已有 DeepSeek 结果直接复用；`--force-refresh` 才重新付费查询。可用 `--limit 5` 先处理少量。每个成功结果立即保存并收藏，错误写入 SQLite；重复执行可续传。执行时必须关闭正在使用同一词库的 GUI。退出码 0 成功、2 部分失败、1 停止/配置错误。

CSV 导出支持筛选后的单词本界面导出，或：

```sh
MyDictTool --data-dir /path/to/data --export-csv /path/to/words.csv --favorites-only
```

## Gitee 同步

`CacheSync` 默认关闭，配置自己的 Git/SSH 权限后启用。手动顶部“同步”可立即执行。启动自动只拉取；本地内容变更约 30 分钟后批量同步；关闭取消网络，不丢已提交本地事务。

公共快照位置统一为：

```text
users/<username>/shared/cs-<device-hash>.sqlite
users/<username>/shared/qt-<device-hash>.sqlite
```

C# 与 Qt 每个客户端写自己的分片，并按来源查询时间、收藏事件及删除标记合并其他分片。这里的 `cs`/`qt` 只区分写入客户端，公共数据格式相同；无需为每个平台创建独立词库。旧 `users/<username>/*.sqlite` 和 `qt-users/<username>/*.sqlite` 保留为兼容读取来源，不会因升级被删除或原地覆盖。

共享身份相同才会交换数据，不共享 API Key、SSH 私钥、`settings.json`、字体或窗口状态。不生成 JSON 快照。具体配置和升级检查见 [共享词库说明](docs/SHARED_WORDBOOK.md)。旧版 1.5.1 不读取公共 JSON；旧版数据兼容说明仅用于历史迁移。

## 测试与代码入口

`src/core.*` 存储/配置；`services.*` 在线协议/解析；`mainwindow.*` 窗口异步协调；`entryrenderer.*` 富文本；`sync.*` Git/SSH；`importer.*` 有界批量导入。`tests/*_test.cpp` 覆盖 SQLite/时间精度/删除冲突、DeepSeek 格式纠正和取消、普通来源逐义翻译、UI 交互、离线 Git 同步及导入。

`tools/smoke-package.py` 用临时数据清除 Conda 路径后验证便携包。C#→Qt 小型迁移 fixture 已验证原库 SHA256 不变，重复导入不重复记录。所有自动测试使用合成数据或 mock HTTP，不查询真实个人词库。

跨平台系统字体、窗口管理和抗锯齿会有差异；不随包分发 Windows 专有字体。macOS 包使用临时签名，不包含 Apple Developer 公证；首次运行的系统处理取决于用户的 macOS 安全设置。

许可详见 `LICENSE`、`QT-NOTICES.md` 与包中的 `third-party-licenses`。不要发布 `settings.json`、个人 SQLite、迁移文件、`fonts/local/` 或 SSH 私钥。


### 今日词汇

顶部“今日词汇”优先轮换新华社英文网、China Daily Global 和 CGTN，保留原有 RSS 来源作为备用。先在本地从近期真实报道中筛选通用学习词汇，排除近期已学的词并固定新闻与单词，再由 DeepSeek 生成语境介绍、精准中文释义、搭配、原创双语例句和用法区别。来源链接及报道日期单独标出，不能获取可靠报道时不会编造当日内容。首次打开才在后台生成，启动窗口不等待网络。没有密钥时显示设置提示，已有专题仍可离线浏览。

`settings.json` 可选 `DailyWord` 组的完整字段与中文说明见 `settings.qt.example.json`。未配置该组时使用内置默认值，不需改动已有设置。默认每天最多两次模型请求，失败请求也计入；成功后当日不重复生成。新闻抓取失败不消耗模型次数。日期按 Asia/Shanghai 划分。首次使用须已配置 DeepSeek.ApiKey 和 Endpoint，今日词汇与查词来源开关相互独立。

往期每批加载 20 条，通过左右按钮翻页，在下拉框选择日期。专题内单词可点入查词，回到专题保留位置；查看专题自动收藏该词并进入原有单词本和复习。专题页无收藏开关，在单词本可取消收藏，缓存继续保留；再次查看专题会重新收藏。专题单独存于同一 SQLite 的 daily_articles 表，随 Qt 用户快照同步，旧版本不含此表的快照仍可读取。同一天不同设备生成的内容按生成时间确定同一份结果，优先复用已同步内容；离线多设备仍可能分别消耗一次请求。专题释义使用独立来源，不覆盖已有完整词典释义。

开发调试可运行 `MyDictTool --data-dir <独立测试目录> --daily-word`，会实际调用配置的 API。部署到既有 Windows Release 目录时仅覆盖变更的程序及必要依赖，不清空目录，不覆盖用户 settings.json、SQLite 或用户自行添加的文件。

RSS 摘要保留订阅源提供的完整文本；新华社和 China Daily 提取新闻正文中的完整段落（最多 6000 字符，在段落边界停止），不混入导航和相关文章。CGTN 仅重复标题、没有完整摘要的条目会跳过。摘要，逐句显示语法配色及中文翻译。首次查看尚未补全的专题时，后台调用 DeepSeek 补全并写回 SQLite；摘要补全也计入 DailyWord.MaxRequestsPerDay（默认两次），后续读取不重复调用。旧的 1200 字符截断摘要会先尝试从原 RSS 恢复；不能恢复时明确提示，不把残缺文本当作完整摘要。

## 项目目录调整

Qt 项目现位于仓库根目录，源码为 `src/`，测试为 `tests/`，运行目录为 `build/windows/Release/`。原根目录的旧文件已隔离至未跟踪的 `local-data/retired-root/`，以保留个人设置、词库及凭据，不参与构建发布。

旧 CMake 缓存包含移动前的绝对路径。重新编译请使用新目录：`./build-qt.ps1 -QtPrefix <Conda目录> -BuildDirectory build/windows-root`。现有 Release 程序和数据不变。

### 本机运行目录

固定运行入口为 `bin/MyDictQt.exe`。Windows 本机完整 CMake 构建或 `build-qt.ps1` 构建后，增量部署到 `bin`；也可运行 `tools/Update-RunDirectory.ps1` 手动更新。按文件内容校验，仅复制变化文件，不清空目录、不删除额外文件、不覆盖 settings.json、profiles 和缓存。程序被占用时更新会报错，请关闭后重试。
