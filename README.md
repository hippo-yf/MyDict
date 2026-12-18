# 拾词 MyDict

跨平台中英词典，使用 C++17、Qt 6.8+、SQLite 和 CMake，支持 Windows、macOS、Linux。作者 **Yance Feng & Codex**，源码使用 MIT 许可。

支持逐义双语释义、DeepSeek、普通在线词典、收藏、查询历史、复习、每日文章、编号词本导入和 Gitee 分片同步。

## 下载与运行

AI 查词默认使用 DeepSeek。使用电信天翼 AI 时，在 `settings.json` 中将 `AIProvider` 改为 `TeleAI`，填写独立的 `TeleAI.ApiKey`；默认模型为 `xing4.1-preview`。所有大模型查询结果统一记录为 `DeepSeek`，同时保存实际接口地址和模型。该选项仅控制 AI 查词，每日文章仍使用原 DeepSeek 配置。

[Qt 1.9.0 发布页](https://github.com/hippo-yf/MyDict/releases/tag/qt-v1.9.0) 提供 Windows x64、Linux x64 和 macOS arm64 / x64 程序包。发布说明见 [1.9.0 更新记录](docs/RELEASE-1.9.0.md)。

本地开发运行目录为 `bin/`：

```text
bin/
├─ MyDictQt.exe
├─ MyDictTool.exe
├─ settings.json
├─ styles.qss
├─ profiles/<username>/words-shared.sqlite
└─ cache-sync/<username>/
```

Windows 默认使用程序目录保存数据；macOS / Linux 默认使用系统用户数据目录。可通过 `--data-dir` 指定独立目录。

| 查词 | 单词本 |
| --- | --- |
| ![查词](screenshots/qt-main.png) | ![单词本](screenshots/qt-words.png) |

| 复习 | 每日文章 |
| --- | --- |
| ![复习](screenshots/qt-review.png) | ![每日文章](screenshots/qt-daily.png) |

## 构建

使用 [environment.yml](environment.yml) 安装依赖。Windows 需要 Visual Studio 2022 C++ 桌面开发工具，macOS 需要 Xcode 命令行工具，Linux 需要 C++17 编译器。

```sh
conda env create -f environment.yml
conda activate mydict-qt
```

Windows：

```powershell
.\build-qt.ps1 -QtPrefix $env:CONDA_PREFIX
# 同时生成便携包
.\build-qt.ps1 -QtPrefix $env:CONDA_PREFIX -Package
```

构建脚本运行测试并增量更新 `bin/`，保留个人设置、词库和已有 QSS。默认构建目录为 `build/windows-root`。

macOS / Linux：

```sh
./build-qt.sh
```

也可使用 CMake；Windows 的 Qt 前缀为 Conda 环境下的 `Library`：

```sh
cmake -S . -B build/local -DCMAKE_PREFIX_PATH="$CONDA_PREFIX" -DBUILD_TESTING=ON
cmake --build build/local --parallel
ctest --test-dir build/local --output-on-failure
```

[GitHub Actions](https://github.com/hippo-yf/MyDict/actions/workflows/qt-build.yml) 提供三平台构建、测试和打包。

## 配置与查词

首次启动生成 `settings.json`，参考 [配置示例](settings.qt.example.json)。同一个人在各设备使用相同 `username` 和 `CacheSync.Repository`；其他用户使用不同身份。`username` 不是 Gitee 登录名，留空生成本机身份。

DeepSeek 和 Gitee 同步默认关闭，按需配置本机 API Key 和 SSH 权限。普通在线来源包括 MyMemory、LibreTranslate、Free Dictionary API 和 Wiktionary。DeepSeek 模式优先读取缓存，手动查询可调用 API；已有释义再次查询需要确认。

本地 SQLite 保存词条、各来源释义、收藏、复习状态、每日文章和查询历史。载荷格式为 `mydict-json-v1`，BLOB 使用 `MYDICT-JSON1` 加换行前缀及 UTF-8 JSON。词条按规范化词头和翻译方向区分，各来源保留独立查询时间。取消收藏保留释义缓存。

当前程序只读取当前格式的本地数据库和同步分片。查询历史、导入错误、请求限额及界面状态留在本机。后台执行数据库操作、分页、导出和同步，避免阻塞窗口。

界面外观编辑 `styles.qss`，释义排版编辑 `settings.json` 的 `Styles`，保存后热更新。详见 [样式配置](docs/STYLING.md)。字体按实际显示需求加载，个人字体放在 `fonts/local/`。

## 编号词本导入与导出

`MyDictTool` 可读取编号词本，通过 DeepSeek 查询并收藏；需要本机 API Key。先使用 `--dry-run` 检查输入：

```sh
MyDictTool --data-dir /path/to/data --import-wordbook /path/to/words.txt --dry-run
MyDictTool --data-dir /path/to/data --import-wordbook /path/to/words.txt --concurrency 2 --delay-ms 1500
MyDictTool --data-dir /path/to/data --export-csv /path/to/words.csv --favorites-only
MyDictTool --data-dir /path/to/data --check
```

导入默认复用已有 DeepSeek 释义，失败会记录到本地数据库；`--force-refresh` 会重新调用 API。完整参数见 `MyDictTool --help`。界面提供单词本 CSV 导出。

## Gitee 缓存同步

配置见 [共享词库说明](docs/SHARED_WORDBOOK.md) 和 [共享用户示例](configs/shared-user.example.json)。各设备交替使用，启动自动只拉取；本地变更约 30 分钟后批量同步，顶部“同步”可立即执行。关闭程序取消网络等待，本地已提交事务保留。

本地与 Gitee 使用同一层用户名目录：

```text
cache-sync/                 # Gitee 根目录不含这一层
├─ .git/                    # 本地同步元数据
└─ yance/
   ├─ words-000001.sqlite   # 最多 1000 个词及其全部释义来源
   ├─ words-000002.sqlite   # 后续词条分片
   ├─ weights.sqlite       # 复习权重、作答计数
   ├─ favorites.sqlite     # 收藏状态
   └─ daily.sqlite         # 每日文章
```

词条所在分片保持稳定，新词追加到末片或新片。复习、收藏、每日文章分别更新独立文件；释义更新只改变对应词条分片。内容未变化的文件不重写，重复同步不产生空提交。全部文件从同一本地读事务生成，以一次 Git 提交发布。

同步只读取 `<username>/words-*.sqlite`、`weights.sqlite`、`favorites.sqlite` 和 `daily.sqlite`，不会扫描其他目录或自动转换其他格式。不同用户互不合并，不同步 API Key、SSH 私钥或设置文件。

首次拉取仅下载最新快照，后续增量拉取。网络操作最多等待 5 分钟，其他 Git 操作最多 45 秒。失败追加到数据目录中的 `cache-sync.log`，每行 JSON 记录 UTC 时间、用户、操作及错误详情。正常关闭导致的取消不记为失败。

## 复习与每日文章

复习从收藏中选词，支持选义和例句填空；作答影响权重与计数。单词本按复习状态排序，查询历史可前后导航。

每日文章由用户手动生成，先同步并复用已有内容，再按配置选择新闻来源、生成释义、逐句翻译和语法标注。文章及图片保存在 `daily.sqlite` 对应的数据表中；查看专题可收藏对应词条，在单词本取消收藏不会删除缓存。

## 测试与许可

测试覆盖存储、来源切换、同步分片、权重与收藏更新隔离、空库恢复、导入、每日文章、字体和界面。`tools/smoke-package.py` 使用临时数据验证便携包。

许可见 [LICENSE](LICENSE)、[QT-NOTICES.md](QT-NOTICES.md) 和 `third-party-licenses`。不要提交个人设置、数据库、日志、API Key 或 SSH 私钥。
