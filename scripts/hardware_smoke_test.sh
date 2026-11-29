#!/usr/bin/env bash
set -eu

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROOT_DIR="$(cd "${SCRIPT_DIR}/.." && pwd)"
PORT="${PORT:-${1:-}}"

if [ -z "${PORT}" ]; then
  echo "Usage: PORT=/dev/ttyUSB0 ./scripts/hardware_smoke_test.sh"
  echo "       ./scripts/hardware_smoke_test.sh /dev/ttyUSB0"
  exit 2
fi

cd "${ROOT_DIR}"

if [ ! -d .venv ]; then
  echo "Virtual environment not found. Run ./scripts/bootstrap.sh first."
  exit 1
fi

. .venv/bin/activate

echo "==> Building project"
pio run -e d1mini_debug

echo "==> Uploading firmware to ${PORT}"
pio run -e d1mini_debug -t upload --upload-port "${PORT}"

echo "==> Running hardware smoke test"
python3 - "${PORT}" <<'PY'
import sys
import time

try:
    import serial
except ImportError as exc:
    print("pyserial is required for the hardware smoke test.")
    print("Install it with: python -m pip install pyserial")
    raise SystemExit(1) from exc

port = sys.argv[1]

ser = serial.Serial(port, 115200, timeout=1)
ser.reset_input_buffer()
ser.reset_output_buffer()
ser.write(b'\r')

time.sleep(1.0)

boot_text = []
end = time.time() + 12
while time.time() < end:
    try:
        chunk = ser.read(ser.in_waiting or 1)
        if chunk:
            boot_text.append(chunk.decode(errors='replace'))
        if 'AIS 0.81 Startup' in ''.join(boot_text):
            break
    except Exception:
        pass
    time.sleep(0.05)

boot = ''.join(boot_text)
print('--- boot output ---')
print(boot[-2000:])

ser.write(b'?\r')
response = []
end = time.time() + 4
while time.time() < end:
    try:
        chunk = ser.read(ser.in_waiting or 1)
        if chunk:
            response.append(chunk.decode(errors='replace'))
        text = ''.join(response)
        if 'COMMANDS' in text:
            break
    except Exception:
        pass
    time.sleep(0.05)

reply = ''.join(response)
print('--- command response ---')
print(reply[:2000])

ser.close()

if 'AIS 0.81 Startup' not in boot:
    print('FAIL: board did not emit the startup banner.')
    raise SystemExit(1)

if 'COMMANDS' not in reply:
    print('FAIL: board did not respond to serial command help request.')
    raise SystemExit(1)

print('PASS: hardware smoke test succeeded.')
PY
