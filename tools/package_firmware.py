"""Package the 4 MB / 2 MB LittleFS WF42 build without flashing any device."""
import argparse
import hashlib
import json
from pathlib import Path
import zipfile

FS_START = 0x200000
FS_END = 0x3FA000
APP_LIMIT = 1044464


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--build-dir', type=Path, default=Path('.pio/build/esp8266_wf42'))
    parser.add_argument('--output-dir', type=Path, required=True)
    args = parser.parse_args()
    app = (args.build_dir / 'firmware.bin').read_bytes()
    fs = (args.build_dir / 'littlefs.bin').read_bytes()
    if not app or app[0] != 0xE9 or len(app) > APP_LIMIT:
        raise ValueError('Invalid or oversized ESP8266 application image')
    if len(fs) != FS_END - FS_START:
        raise ValueError('LittleFS image does not match the 4m2m linker layout')
    combined = app + b'\xff' * (FS_START - len(app)) + fs
    assert combined[:len(app)] == app
    assert combined[FS_START:FS_END] == fs

    instructions = '''WF42 程序＋字库完整烧录包

适用硬件：ESP8266 / ESP-12E，4 MB Flash，WF42 400×300。
文件系统：2 MB LittleFS 分区，起始地址 0x200000。

整体烧录：选择 WF42-full-4MB.bin，烧录地址填 0x000000。
Flash 模式选 DIO，Flash 大小选 4MB，频率 40MHz。
此镜像包含应用程序、全部 9 个字体/图标资源文件和中间空白区域。
不需要再分别烧录字库。最后的芯片校准/系统参数区域未打包。

命令行示例（需要已安装 esptool；COM5 换成实际串口）：
python -m esptool --chip esp8266 --port COM5 --baud 460800 write_flash --flash_mode dio --flash_freq 40m --flash_size 4MB 0x000000 WF42-full-4MB.bin

也可分开烧录 split/ 目录中的两个文件：
firmware.bin -> 0x000000
littlefs.bin -> 0x200000
不要在整体镜像以外的地址烧录，也不要把 littlefs.bin 写到 0x000000。

注意：整体烧录会覆盖现有 LittleFS，包括已保存的 WiFi、城市配置和自行上传的文件。
包内没有旧设备的 WiFi 密码。烧录完成后需要重新配网：连接
Epaper Weather Station，浏览器打开 http://192.168.4.1，保存后关闭 AP。
屏幕在配网/联网过程中保持原画面，取得天气数据后才刷新。
首次配网窗口为 5 分钟；超时后休眠 1 小时，可按 EN 重试。
程序中的天气服务器地址：http://192.168.0.143（HTTP 默认 80 端口）。
若服务器地址不同，需要修改源程序中的 server 常量后重新编译打包。

已完成：固件编译、LittleFS 构建、解包后逐文件比对、镜像偏移核验。
未执行实际烧录或实机显示测试。
'''
    payloads = {
        'WF42-full-4MB.bin': combined,
        'split/firmware.bin': app,
        'split/littlefs.bin': fs,
        '烧录说明.txt': instructions.encode('utf-8-sig'),
    }
    manifest = {
        'chip': 'esp8266', 'flash_bytes': 0x400000,
        'filesystem': {'type': 'littlefs', 'offset': FS_START, 'end': FS_END},
        'images': {name: {'bytes': len(data), 'sha256': hashlib.sha256(data).hexdigest()}
                   for name, data in payloads.items()},
    }
    payloads['manifest.json'] = (json.dumps(manifest, ensure_ascii=False, indent=2)+'\n').encode('utf-8')
    args.output_dir.mkdir(parents=True, exist_ok=True)
    archive = args.output_dir / 'WeatherStation-WF42-完整烧录包.zip'
    with zipfile.ZipFile(archive, 'w', compression=zipfile.ZIP_DEFLATED) as out:
        for name, data in payloads.items():
            out.writestr(name, data)
    (args.output_dir / 'WF42-full-4MB.bin').write_bytes(combined)
    (args.output_dir / '完整烧录说明.txt').write_bytes(payloads['烧录说明.txt'])
    print(f'Combined image: {len(combined)} bytes; LittleFS offset: 0x{FS_START:X}')
    print(f'Archive: {archive.resolve()}')


if __name__ == '__main__':
    main()
