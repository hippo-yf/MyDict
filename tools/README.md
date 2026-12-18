# 拾词工具

在解压后的根目录打开终端。这里可以看到并列的 `tools/` 和 `bin/`。先启动一次拾词，生成设置和词库，再退出程序。

## 复制 4 万多条 AI 释义

安装 Git 和 Python 3。首次使用时下载[公共缓存](https://gitee.com/hippo-yf/MyDict-Cache)。

```sh
git clone --depth 1 https://gitee.com/hippo-yf/MyDict-Cache.git MyDict-Cache
```

从下方选择一条命令。若自定义过数据目录，将 `--data-dir` 后的路径改为包含 `settings.json` 的目录。

```sh
# Windows（PowerShell）
python tools/copy-word-cache.py MyDict-Cache/yance --data-dir bin

# macOS
python3 tools/copy-word-cache.py MyDict-Cache/yance --data-dir "$HOME/Library/Application Support/hippo-yf/MyDictQt"

# Linux
python3 tools/copy-word-cache.py MyDict-Cache/yance --data-dir "${XDG_DATA_HOME:-$HOME/.local/share}/hippo-yf/MyDictQt"
```

脚本只补充缺少的 AI 释义，保留本机已有释义、收藏和复习记录。保持自己的用户名，切换到蓝色鲸鱼图标的 AI 查词模式即可查看缓存。更新时先退出拾词，运行 `git -C MyDict-Cache pull --ff-only`，再执行同一条复制命令。

## Windows 批量查词

将 UTF-8 词表保存为根目录下的 `words.txt`，每行一个单词或短语。先预览，确认内容后再使用已配置密钥的服务查询。

```powershell
.\tools\Batch-Lookup.cmd -WordList .\words.txt -DryRun
.\tools\Batch-Lookup.cmd -WordList .\words.txt -Provider TeleAI -Concurrency 6
```

可将 `TeleAI` 改为 `DeepSeek`。脚本读取 `bin/settings.json`，跳过已有词条，默认只写缓存。添加 `-Favorite` 可收藏新词。日志和失败清单保存在词表旁，重试时可直接把 `.failed.txt` 文件作为词表。

其余脚本用于开发、构建、打包和测试，部分需要源码目录及编译环境。
