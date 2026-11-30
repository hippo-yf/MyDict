# 界面样式配置

`styles.qss` 是窗口控件外观的唯一配置入口，包含字体、字号、字重、颜色、单词本行高和内边距。`settings.json` 只保留功能设置、窗口位置大小及释义富文本排版，不重复保存控件样式。

## 文件位置与热重载

- Windows 本机运行目录：`bin/styles.qss`，与 `settings.json` 同目录。
- 指定 `--data-dir` 时，使用该目录内的 `styles.qss`。
- macOS / Linux 使用设置所在的数据目录；首次启动会写入内置默认样式。
- 保存后约 180 毫秒开始刷新，无需重启；支持编辑器通过替换文件的方式保存。
- 文件删除时回退到内置样式；下次启动时重新创建默认文件。
- 本地增量编译只在文件不存在时复制默认样式，不覆盖个人修改。

文件是一份完整主题。可以直接修改已有规则，也可以在文件末尾追加优先级相同或更高的规则。QSS 与网页 CSS 不完全相同，不支持网页的 flex、grid、CSS 变量等功能。

## 常用选择器

| 选择器 | 控件 |
| --- | --- |
| `QWidget#titleBar` | 顶部栏 |
| `QPushButton[tab=true]` | 页面选项卡 |
| `QPushButton#queryButton` | 查询按钮 |
| `QLineEdit#queryInput` | 查词输入框 |
| `QLabel#partOfSpeechLabel` | 词性标签 |
| `QLabel#partOfSpeechLabel[active=true]` | 当前词性标签 |
| `QLabel#bookWord` | 单词本英文词头 |
| `QLabel#bookSummary` | 单词本中文摘要 |
| `QLabel#bookRowNumber` | 单词本序号 |
| `QPushButton#rowFavorite` | 每条单词的收藏按钮 |
| `QPushButton[reviewChoice=true]` | 复习选项 |
| `QPushButton[answerState="correct"]` | 正确答案 |
| `QPushButton[answerState="wrong"]` | 选错的答案 |
| `QLabel#notice[error=true]` | 错误提示 |

例如修改词性标签：

```css
QLabel#partOfSpeechLabel {
    font-family: "Microsoft YaHei";
    font-size: 17px;
    font-weight: bold;
    border-radius: 5px;
    padding: 6px 10px;
    background-color: #DCEED9;
    color: #315E35;
}
QLabel#partOfSpeechLabel:hover {
    background-color: #C3E2BD;
}
```

选中状态另有规则；要改变选中颜色，请修改 `[active=true]` 的规则。

## JSON 与 QSS 的边界

主题使用具体 CSS 值，不再使用 `%1` 等 JSON 占位符。单词本英文与中文分别修改 `QLabel#bookWord` 和 `QLabel#bookSummary` 的 `font-family`、`font-size`、`font-weight`、`min-height`；条目间距修改 `QFrame#bookRow` 的 `padding`。

`min-height` 是最小行高：字体变大时控件可随内容增高，避免裁切。`padding` 两个值表示上下、左右，四个值表示上、右、下、左。

释义正文由 `QTextDocument` 渲染，继续修改 JSON 的 `Styles → 03_词条与释义`；QSS 不会更改其中的 HTML 段落、语法配色或行距。窗口控件字体和富文本字体控制的是不同区域，可以独立设置。

Ctrl +/- 同时更新 JSON 中的释义缩放和 QSS 中的单词本字号；Ctrl [/] 同时更新释义行距与单词本最小行高。快捷键不会向 JSON 写回已迁出的单词本样式字段。

旧版配置可运行 `python tools/Migrate-Styles.py --data-dir bin` 迁移：保留现有字体和尺寸，先写入 QSS，再移除 JSON 中的旧控件字段。原 JSON 保存为 `settings.json.bak`；功能配置和词库不会变化。

窗口布局、图标绘制、点击行为和文字基线算法仍由 C++ 控制。编辑时保持合法 QSS 语法；Qt 对无法识别的属性或规则可能忽略并输出日志。
