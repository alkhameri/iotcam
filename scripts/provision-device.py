"""Provision ignored .env settings over the physical USB connection; never print keys."""
import argparse
import json
from pathlib import Path
import secrets
import sys
import time

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT))
from uploader import config, required, SetupError


def settings():
    values = config()
    mapping = {'ssid': 'WIFI_SSID', 'password': 'WIFI_PASSWORD', 'ppkey': 'POSTPEER_API_KEY',
               'account': 'POSTPEER_ACCOUNT_ID', 'cloud': 'CLOUDINARY_CLOUD_NAME',
               'cloudkey': 'CLOUDINARY_API_KEY', 'secret': 'CLOUDINARY_API_SECRET'}
    result = {key: required(values, env) for key, env in mapping.items()}
    if not 1 <= len(result['ssid'].encode()) <= 32 or not 8 <= len(result['password'].encode()) <= 63:
        raise SetupError('Hotspot requires a 1-32 byte name and 8-63 byte password')
    localpass = values.get('CAMERA_LOCAL_PASSWORD', '')
    if len(localpass) < 12 or localpass == 'replace_locally':
        localpass = secrets.token_urlsafe(18)
        path = ROOT / '.env'
        lines = [line for line in path.read_text(encoding='utf-8-sig').splitlines()
                 if not line.startswith('CAMERA_LOCAL_PASSWORD=')]
        lines += ['CAMERA_LOCAL_PASSWORD=' + localpass]
        path.write_text('\n'.join(lines) + '\n', encoding='utf-8')
    result['localpass'] = localpass
    result['haptic'] = values.get('HAPTIC_ENABLED', 'true').lower() == 'true'
    return result


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--port', default='COM11')
    parser.add_argument('--check-only', action='store_true')
    args = parser.parse_args()
    try:
        payload = settings()
    except SetupError as exc:
        parser.error(str(exc))
    if args.check_only:
        print('Device settings ready; values remain private.')
        return
    import serial
    port = serial.Serial(port=None, baudrate=921600, timeout=.2)
    port.dtr = port.rts = False
    port.port = args.port
    port.open()
    try:
        port.reset_input_buffer()
        port.write(('CONFIG ' + json.dumps(payload, separators=(',', ':')) + '\n').encode())
        port.flush()
        end = time.monotonic() + 55
        saved = False
        log = bytearray()
        while time.monotonic() < end:
            raw = port.readline()
            log.extend(raw)
            line = raw.decode('ascii', errors='ignore').strip()
            if line == 'CONFIG SAVED':
                saved = True
                print('Device settings saved. Restarting; waiting for hotspot/API checks.', flush=True)
            elif line.startswith(('CONFIG REJECTED', 'NET ', 'READY ', 'ERROR ')):
                print(line, flush=True)
            if line.startswith('CONFIG REJECTED'):
                raise SystemExit(1)
        if not saved:
            raise SystemExit('No configuration acknowledgment; close the PC bridge and check the device state.')
    finally:
        port.close()
        if 'log' in locals():
            (ROOT / 'private').mkdir(exist_ok=True)
            (ROOT / 'private/provision-boot.log').write_bytes(log)


if __name__ == '__main__':
    main()
