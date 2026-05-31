#!/usr/bin/env python3
"""从 HZK16 字库文件生成 16x16 中文点阵字库 C 头文件"""
import struct
import urllib.request
import os

# 项目用到的汉字
chars = '拍照切换模式语音识别帮助茄子人脸检测开启关闭摄像头相册设置电量电压运行秒低电源连接保存失败命令系统启动初始化就绪触摸音频电池卡未到已拍照片模式点击返回'

# 下载 HZK16 字库
hzk_path = 'tools/HZK16'
if not os.path.exists(hzk_path):
    print('Downloading HZK16 font...')
    url = 'https://raw.githubusercontent.com/rozhuk-im/cc1101-esp32-rf-remote/master/tools/HZK16'
    try:
        urllib.request.urlretrieve(url, hzk_path)
        print('Downloaded!')
    except:
        # 备选下载地址
        url = 'https://github.com/tomjschneider/HZK16/raw/master/HZK16'
        urllib.request.urlretrieve(url, hzk_path)
        print('Downloaded from mirror!')

with open(hzk_path, 'rb') as f:
    font_data = f.read()

print(f'HZK16 size: {len(font_data)} bytes')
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
    q = gb[0] - 0xA0  # 区码
    w = gb[1] - 0xA0  # 位码
    offset = ((q - 1) * 94 + (w - 1)) * 32

    if offset + 32 > len(font_data):
        print(f'WARNING: {ch} offset {offset} out of range')
        data = [0] * 32
            else:
        data = list(font_data[offset:offset+32])
    data_str = ', '.join(f'0x{b:02X}' for b in data)
    lines.append(f'// {ch} (区{q:02d}位{w:02d})')
    lines.append(f'static const uint8_t font_{i:02d}[32] PROGMEM = {{{data_str}}};')
    lines.append('')
    
lines.append('// 字库查找表')
lines.append('const ChineseChar chinese_font_table[] = {')
    for i, ch in enumerate(chars):
    gb = ch.encode('gb2312')
    code = (gb[0] << 8) | gb[1]
    lines.append(f'    {{0x{code:04X}, font_{i:02d}}},')
lines.append('};')
lines.append('')
lines.append(f'const int chinese_font_count = {len(chars)};')
lines.append('')
lines.append('#endif // CHINESE_FONT_H')

with open('src/device/chinese_font.h', 'w', encoding='utf-8') as out:
    out.write('\n'.join(lines))

print(f'Generated chinese_font.h with {len(chars)} characters')
print(f'File size: {os.path.getsize("src/device/chinese_font.h")} bytes')

