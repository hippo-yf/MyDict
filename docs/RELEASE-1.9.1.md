# 拾词 MyDict Qt 1.9.1

## 本次更新

- AI 查词新增中国电信天翼 AI，默认仍使用 DeepSeek。两种服务的释义统一存入 DeepSeek 缓存，保留实际接口和模型信息。今日词汇仍由 DeepSeek 生成。
- 程序包新增 `tools/` 目录。使用 `copy-word-cache.py` 可从[公共词库](https://gitee.com/hippo-yf/MyDict-Cache)复制 4 万多条 AI 释义，只补充本机缺少的内容，保留收藏和复习记录。
- Windows 批量查词脚本支持单词和短语，可设置并发数、查看进度、跳过已有词条。失败项单独写入 `.failed.txt`，可直接作为词表重试。
- 修复了 Windows PowerShell 5.1 在部分中文系统中无法解析 `build-qt.ps1` 的问题。
- 源码仓库新增四六级、专四专八、托福、雅思和牛津词表，补充缓存数据库结构图、鹦鹉动画素材和预览页面。

## 从 1.9.0 升级

1. 退出拾词和批量查词工具，备份数据目录。更新程序时保留原有的 `settings.json`、`styles.qss`、`profiles/` 和 `cache-sync/`。词库格式不变，无需重新导入。
2. 继续使用 DeepSeek 无需更改配置。如需天翼 AI，请参照 `settings.example.json` 在原配置中补充 `TeleAI`，填写 `TeleAI.ApiKey`，将顶层 `AIProvider` 设为 `TeleAI`。默认模型为 `xing4.1-preview`。
3. 导入公共词库需要 Git 和 Python 3。复制命令和批量查询示例见程序包中的 `tools/README.md`。
