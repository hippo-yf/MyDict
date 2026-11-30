"""将旧 JSON 控件样式迁移到同目录 QSS，保留功能配置及释义排版。"""
import argparse
import json
import re
from pathlib import Path

root = Path(__file__).resolve().parent.parent


def migrate(directory):
    path = directory / 'settings.json'
    data = json.loads(path.read_text(encoding='utf-8-sig'))
    flat = {}
    def flatten(obj):
        for k, v in obj.items():
            if isinstance(v, dict):
                flatten(v)
            elif not k.endswith('_说明'):
                flat[k] = v
    flatten(data.get('Styles', {}))
    theme = directory / 'styles.qss'
    sheet = (theme if theme.exists() else root / 'styles.qss').read_text(encoding='utf-8-sig')
    if not any('.book.' in k or '.mainwindow.' in k for k in flat) and '%1' not in sheet:
        return
    def value(k, fallback):
        return flat.get(k, fallback)
    def number(k, fallback):
        return float(value(k, fallback))
    # 旧 QSS 占位符先固化，今后不再依赖 JSON。
    colors = [('color.cf5f3fa', '#F5F3FA'), ('color.c272438', '#272438'),
              ('color.c30234d', '#30234D'), ('color.c5c4bb7', '#5C4BB7')]
    values = [str(value(k, v)) for k, v in colors]
    scale = number('number.doc.scale', .9)
    values += [str(round(n * scale)) for n in (32, 18, 23)]
    for i, v in enumerate(values, 1):
        sheet = sheet.replace('%' + str(i), v)
    ui = str(value('font.mainwindow.window.1.fontfamily', 'Calibri'))
    body = str(value('font.doc.body', 'Microsoft YaHei'))
    ui = ui.replace('"', '').replace('\n', '')
    body = body.replace('"', '').replace('\n', '')
    padding = [float(x) for x in str(value('thickness.book.row_padding', '8,2')).split(',')]
    if len(padding) == 2:
        left, top = padding; right, bottom = left, top
    elif len(padding) == 4:
        left, top, right, bottom = padding
    else:
        raise ValueError('单词本内边距必须是两个或四个数值')
    sheet += f'''
/* 从旧 JSON 迁入的控件样式；此处是这些属性的唯一配置入口。 */
QWidget {{ font-family: "{ui}"; font-size: {number('number.mainwindow.window.1.fontsize',14):g}px; }}
QMainWindow#MyDictWindow {{ min-width: {number('number.mainwindow.window.1.minwidth',480):g}px; min-height: {number('number.mainwindow.window.1.minheight',480):g}px; }}
QLabel#partOfSpeechLabel {{ font-family: "{ui}"; font-size: {round(18*scale)}px; font-weight: 900; }}
/* 单词本：font-size 为字号，min-height 为最小行高；400 常规、600 半粗、700 粗体。 */
QLabel#bookWord {{ font-family: "{body}"; font-size: {round(number('number.book.word_size',12.6))}px; font-weight: {number('number.book.word_weight',400):g}; min-height: {number('number.book.word_line_height',13.5):g}px; }}
QLabel#bookSummary {{ font-family: "{body}"; font-size: {round(number('number.book.translation_size',10.8))}px; min-height: {number('number.book.translation_line_height',12.15):g}px; }}
/* 顺序为上、右、下、左；与旧 JSON 的顺序不同。 */
QFrame#bookRow {{ padding: {top:g}px {right:g}px {bottom:g}px {left:g}px; background: transparent; }}
'''
    allowed = set(json.loads((root / 'styles.defaults.json').read_text(encoding='utf-8')))
    def clean(obj):
        result = {}
        for k, v in obj.items():
            if isinstance(v, dict):
                nested = clean(v)
                if nested: result[k] = nested
            elif k.removesuffix('_说明') in allowed or '.doc.' in k or '.grammar.' in k or '.daily.' in k:
                result[k] = v
        return result
    data['Styles'] = clean(data.get('Styles', {}))
    for obj in [data] + [v for k, v in data.items() if k.startswith('01_') and isinstance(v, dict)]:
        for k in ('FontName', 'FontSize', 'DefinitionFontName'):
            obj.pop(k, None); obj.pop(k + '_说明', None)
    # 先落盘 QSS，再删 JSON 旧字段，避免中断造成样式丢失。
    theme.write_text(sheet, encoding='utf-8')
    path.with_suffix('.json.bak').write_bytes(path.read_bytes())
    path.write_text(json.dumps(data, ensure_ascii=False, indent=2) + '\n', encoding='utf-8')
    print('已迁移控件样式至 styles.qss；功能设置和词库保持不变。')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--data-dir', type=Path, default=root / 'bin')
    migrate(parser.parse_args().data_dir)
