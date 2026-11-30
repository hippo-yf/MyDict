# 拾词 MyDict Qt 1.8.3

## 本次更新

- 窗口控件样式集中到 `styles.qss`，按全局字体、导航、查词、词性、单词本、复习、提示等十个区域分组，加入中文注释。
- 支持样式热重载：保存后自动刷新；编辑器替换文件保存时也能继续监听。
- 控件字体、字号、字重、颜色、单词本行高及内边距改由 QSS 管理，不再与 JSON 重复配置。
- `settings.json` 保留功能设置、窗口位置大小及释义富文本排版。
- Ctrl +/-、Ctrl [/] 调整单词本字号和行高后直接保存至 QSS，释义缩放和行距仍保存至 JSON。
- 修复首次导出的样式文件只读问题，完善 QSS 字体加载、字体别名匹配和原生字体热切换。
- 增加样式迁移、分组整理工具，以及热重载、单词本排版和快捷键测试。

## 升级与配置

- Windows x64、Linux x64、macOS arm64 和 x64 均提供运行包及 SHA256 校验文件，随包包含运行依赖。
- 请保留自己的 `settings.json`、`styles.qss`、字体及词库。开发目录的增量部署不会覆盖已有个人 QSS。
- 从旧 JSON 样式迁移时，可在源码目录运行 `python tools/Migrate-Styles.py --data-dir <设置目录>`，先写入 QSS，再移除旧控件样式字段。原 JSON 备份为 `settings.json.bak`。
- 删除 `styles.qss` 后，程序回退到内置默认主题；下次启动会重新生成默认文件。
- 释义正文不是普通窗口控件，其中文字体、语法配色与段落排版继续在 JSON 的 `Styles` 中配置。

详细配置说明见 [样式配置说明](https://github.com/hippo-yf/MyDict/blob/qt-v1.8.3/docs/STYLING.md)。
