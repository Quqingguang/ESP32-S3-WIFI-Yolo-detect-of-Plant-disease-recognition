#!/usr/bin/env python3
import urllib.request
import os

chars = '拍照切换模式语音识别帮助茄子人脸检测开启关闭摄像头相册设置电量电压运行秒低电源连接保存失败命令系统启动初始化就绪触摸音频电池卡未到已拍照片模式点击返回'

hzk_path = 'tools/HZK16'
if not os.path.exists(hzk_path):
    print('Downloading HZK16...')
    try:
        urllib.request.urlretrieve('https://raw.githubusercontent.com/rozhuk-im/cc1101-esp32-rf-remote/master/tools/HZK16', hzk_path)
    except:
        urllib.request.urlretrieve('https://github.com/tomjschneider/HZK16/raw/master/HZK16', hzk_path)
    print('Downloaded!')

with open(hzk_path, 'rb') as f:
    font_data = f.read()
print('HZK16 size:', len(font_data))

lines = []
lines.append('#ifndef CHINESE_FONT_H')
lines.append('#define CHINESE_FONT_H')
lines.append('#include <Arduino.h>')
lines.append('')
lines.append('// 16x16 中文字库 (从 HZK16 提取)')
lines.append('// 每个汉字 32 字节 (16行 x 16bit/行)')
lines.append('')

for i, ch in enumerate(chars):
    gb = ch.encode('gb2312')
    q = gb[0] - 0xA0
    w = gb[1] - 0xA0
    offset = ((q - 1) * 94 + (w - 1)) * 32
    if offset + 32 > len(font_data):
        data = [0] * 32
    else:
        data = list(font_data[offset:offset+32])
    data_str = ', '.join('0x{:02X}'.format(b) for b in data)
    lines.append('// {} (区{:02d}位{:02d})'.format(ch, q, w))
    lines.append('static const uint8_t font_{:02d}[32] PROGMEM = {{{}}};'.format(i, data_str))
    lines.append('')

lines.append('const ChineseChar chinese_font_table[] = {')
for i, ch in enumerate(chars):
    gb = ch.encode('gb2312')
    code = (gb[0] << 8) | gb[1]
    lines.append('    {{0x{:04X}, font_{:02d}}},'.format(code, i))
lines.append('};')
lines.append('')
lines.append('const int chinese_font_count = {};'.format(len(chars)))
lines.append('')
lines.append('#endif // CHINESE_FONT_H')

with open('src/device/chinese_font.h', 'w', encoding='utf-8') as out:
    out.write('\n'.join(lines))

print('Generated! {} bytes'.format(os.path.getsize('src/device/chinese_font.h')))
