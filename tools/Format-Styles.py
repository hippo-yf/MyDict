"""整理项目的平面 QSS 规则；保留属性值，合并同名选择器，并按区域分组。"""
from pathlib import Path
import re

ROOT = Path(__file__).resolve().parent.parent
GROUPS = [
    ('01 · 全局字体与窗口', '界面中文字体改 QWidget 的 font-family；窗口最小尺寸使用 min-width / min-height。'),
    ('02 · 通用按钮', '默认、悬停、按下、禁用状态；具体按钮的规则会覆盖这些默认值。'),
    ('03 · 顶部栏与导航', '查词 / 单词本 / 今日词汇标签，以及同步、鹦鹉、关闭按钮。'),
    ('04 · 查词工具栏与输入框', '查询按钮、DeepSeek、剪贴板查词；:focus 表示输入焦点。'),
    ('05 · 词性标签', '字体、字号、字重、圆角与内边距；[active=true] 为选中状态。'),
    ('06 · 内容框', '只控制查词和今日词汇的外框；正文 HTML 排版仍在 settings.json 中设置。'),
    ('07 · 单词本', '英文词头 bookWord，中文摘要 bookSummary，序号 bookRowNumber，收藏 rowFavorite。'),
    ('08 · 复习', '题目、选项和答题反馈；correct 为正确答案，wrong 为所选错误答案。'),
    ('09 · 提示与菜单', '普通提示、错误提示、鼠标悬停提示和菜单选中效果。'),
    ('10 · 确认对话框', '取消收藏与保留收藏按钮；:default / :focus 表示默认按钮或键盘焦点。'),
]


def parse(text):
    text = re.sub(r'/\*.*?\*/', '', text, flags=re.S)
    result = {}
    for match in re.finditer(r'([^{}]+)\{([^{}]*)\}', text):
        selector = re.sub(r'\s+', ' ', match[1].strip())
        selector = re.sub(r'\s*,\s*', ', ', selector)
        declarations = result.setdefault(selector, {})
        for declaration in match[2].split(';'):
            if declaration.strip():
                key, value = declaration.split(':', 1)
                declarations[key.strip()] = value.strip()
    return result


def group(selector):
    if any(k in selector for k in ('QMessageBox', '#confirmUnfavorite', '#keepFavorite')): return 9
    if any(k in selector for k in ('QToolTip', 'QMenu', '#notice')): return 8
    if any(k in selector for k in ('review', 'answerState')): return 7
    if any(k in selector for k in ('QListWidget', '#book', '#rowFavorite', '#emptyBook')): return 6
    if '#partOfSpeechLabel' in selector: return 4
    if 'QTextBrowser' in selector: return 5
    if any(k in selector for k in ('#titleBar', '#birdToggle', '#close')): return 2
    if any(k in selector for k in ('QLineEdit', '#queryButton', '#deepSeekButton', '#clipboardLookupButton')): return 3
    if selector.startswith('QPushButton'): return 1
    return 0


NOTES = {
    'QWidget': '全局界面字体；单词本、词性标签可在各自分组单独覆盖。',
    'QLabel#bookWord': '英文单词：font-size 字号；font-weight 字重；min-height 最小行高。',
    'QLabel#bookSummary': '中文摘要：可独立设置字体、字号和最小行高。',
    'QFrame#bookRow': '整条单词的内边距；四个值依次为上、右、下、左。',
    'QLabel#partOfSpeechLabel': '词性标签的默认外观；文字基线仍由程序统一对齐。',
    'QTextBrowser#reviewWord': '释义选择模式的题目；选词填空模式由下方 sentenceQuestion 规则覆盖。',
}


def format_file(path):
    original = parse(path.read_text(encoding='utf-8-sig'))
    sections = [[] for _ in GROUPS]
    for selector, values in original.items():
        rule = ''
        if selector in NOTES: rule += '/* ' + NOTES[selector] + ' */\n'
        rule += selector.replace(', ', ',\n') + ' {\n'
        rule += ''.join(f'    {key}: {value};\n' for key, value in values.items())
        sections[group(selector)].append(rule + '}')
    result = '''/*
 * 拾词 MyDict · 窗口样式
 *
 * 使用方法：修改后保存，程序自动刷新；本地编译不会覆盖已有的 bin/styles.qss。
 * 查找方法：搜索下方 01–10 分组，或搜索控件名称，如 bookSummary。
 *
 * 常用属性：font-family 字体；font-size 字号；color 文字颜色；background 背景。
 * 字重：400 常规 / 600 半粗 / 700 粗体 / 900 特粗。
 * 尺寸：通常使用 px；保留 pt 的属性为点单位。
 * padding：两个值为上下、左右；四个值为上、右、下、左。
 * 状态：:hover 悬停；:pressed 按下；:checked 开启；:disabled 禁用。
 *
 * 单词本字号和行高快捷键会直接更新本文件对应属性。
 * 释义正文的中文字体、语法配色与段落行距仍由 settings.json 的 Styles 控制。
 * 本文件不使用 CSS 变量或 JSON 占位符。
 */
'''
    for (title, description), rules in zip(GROUPS, sections):
        result += f'\n/* ==========================================================================\n * {title}\n * {description}\n * ========================================================================== */\n\n'
        result += '\n\n'.join(rules) + '\n'
    assert parse(result) == original, 'Formatting changed selector/property values'
    path.write_text(result, encoding='utf-8')
    print(f'{path.name}: {len(original)} selectors, values preserved')


if __name__ == '__main__':
    for path in (ROOT / 'styles.qss', ROOT / 'bin/styles.qss'):
        format_file(path)
