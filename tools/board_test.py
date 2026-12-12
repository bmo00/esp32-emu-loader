#!/usr/bin/env python3
"""Tests on a real board, over USB (serial port, esptool) and over the network (web API).

Commands:
  ports                                       serial ports found
  chip     --port P                           chip, MAC and flash size (esptool)
  backup   --port P [--out F]                 the whole flash to a file (esptool read_flash)
  verify   --port P --image F                 the loader partition (0x220000) holds loader-<v>.bin
  monitor  --port P [--seconds N] [--reset] [--out F]
                                              serial output with times and a summary of what it saw;
                                              --reset restarts the board first (to watch a boot)
  web      --host H [--write]                 the web API: reads everything; with --write it also
                                              creates, checks, renames and deletes a test folder on
                                              the card (/_board_test) and writes a setting back
                                              with its own value
  flash    --host H --path P [--entry E]      flashes an image from the WiFi mode and waits for the
                                              board to come back with it loaded
  log      --host H                           /loader.old.log and /loader.log
  memory   --host H [--save F] [--baseline F] the memory of the WiFi mode now (free internal RAM, its
                                              largest block and its lowest since the start; PSRAM;
                                              the two tightest stacks) as a Markdown table; --save
                                              keeps the numbers, --baseline compares with a file
                                              saved before. A board with PSRAM and one without (or
                                              the build of tools/build_nopsram.sh) give the two
                                              columns that no build on a PC can

Every line the loader logs also goes out of the serial port at 115200 baud, with or without the log
file. pyserial and esptool come with ESP-IDF (. .tools/env.sh), or: pip install pyserial esptool
"""

import argparse
import contextlib
import importlib.util
import json
import os
import re
import subprocess
import sys
import time
import urllib.error
import urllib.parse
import urllib.request
import zlib
from collections.abc import Callable
from pathlib import Path
from typing import TYPE_CHECKING, Any

if TYPE_CHECKING:
    import serial

SERIAL_BAUD = 115200
ESPTOOL_BAUD = "460800"
FLASH_SIZE = 0x400000
LOADER_PARTITION = 0x220000
TEST_FOLDER = "_board_test"
TEST_FILE_SIZE = 70000
# what the summary of the serial output counts, and which of them are worth reading first
PATTERNS = [
    ("panic", r"Guru Meditation|abort\(\)|panic|Backtrace:"),
    ("watchdog", r"wdt|watchdog"),
    ("brownout", r"[Bb]rownout"),
    ("reset", r"^rst:0x"),
    ("loader", r"^loader: "),
    ("boot", r"^loader: version "),
    ("fingerprint", r"^loader: fingerprint "),
    ("video sync", r"^loader: video sync"),
    ("joystick sync", r"^loader: joystick sync"),
    ("reset button", r"^loader: reset button"),
    ("bluetooth", r"^loader: Bluetooth|^loader: bluetooth"),
    ("error", r"(?i)\berror\b|failed|fail:"),
]
WORTH_READING = ("panic", "watchdog", "brownout", "error")


# ---- USB: esptool and the serial port ----


def esptool_command() -> list[str]:
    """Returns how to run esptool: as a module (pip install esptool), or the script inside ESP-IDF."""
    if importlib.util.find_spec("esptool"):
        return [sys.executable, "-m", "esptool"]
    script = Path(os.environ.get("IDF_PATH", ""), "components", "esptool_py", "esptool", "esptool.py")
    if script.exists():
        return [sys.executable, str(script)]
    sys.exit("esptool not found: pip install esptool, or . .tools/env.sh")


def esptool(port: str, *args: str, capture: bool = False) -> subprocess.CompletedProcess:
    """Runs esptool on the board at `port`; capture: keep its output instead of showing it."""
    command = [*esptool_command(), "--chip", "esp32", "--port", port, *args]
    print("$", " ".join(command))
    return subprocess.run(command, capture_output=capture, text=capture, check=False)


def cmd_ports(_: argparse.Namespace) -> None:
    """Lists the serial ports."""
    from serial.tools import list_ports  # noqa: PLC0415 (pyserial is only needed by the USB commands)

    for port in list_ports.comports():
        print(f"{port.device:16} {port.description}  {port.hwid}")


def cmd_chip(args: argparse.Namespace) -> None:
    """Prints the chip, its MAC and the flash."""
    for what in ("chip_id", "read_mac", "flash_id"):
        result = esptool(args.port, what, capture=True)
        for line in result.stdout.splitlines():
            if re.search(r"Chip is|MAC:|Detected flash size|Manufacturer|Device|Crystal|Features", line):
                print("  " + line.strip())
        if result.returncode:
            print(result.stdout[-800:], result.stderr[-800:])
            sys.exit(result.returncode)


def cmd_backup(args: argparse.Namespace) -> None:
    """Copies the whole flash to a file and checks its size."""
    out = args.out or time.strftime("backup-%Y%m%d-%H%M%S.bin")
    result = esptool(args.port, "--baud", ESPTOOL_BAUD, "read_flash", "0", hex(FLASH_SIZE), out)
    if result.returncode:
        sys.exit(result.returncode)
    size = Path(out).stat().st_size
    print(f"{out}: {size} bytes", "ok" if size == FLASH_SIZE else f"EXPECTED {FLASH_SIZE}")


def cmd_verify(args: argparse.Namespace) -> None:
    """Checks that the loader partition holds the image given."""
    result = esptool(args.port, "--baud", ESPTOOL_BAUD, "verify_flash", hex(LOADER_PARTITION), args.image)
    print("the loader partition holds", args.image if result.returncode == 0 else "SOMETHING ELSE")
    sys.exit(result.returncode)


def reset_board(port: "serial.Serial") -> None:
    """Restarts the board: EN low through RTS, as its auto-reset circuit does, with IO0 high (DTR)."""
    port.dtr = False
    port.rts = True
    time.sleep(0.15)
    port.rts = False


def cmd_monitor(args: argparse.Namespace) -> None:
    """Shows the serial output with times, then a summary of what it saw."""
    import serial  # noqa: PLC0415 (pyserial is only needed by the USB commands)

    port = serial.Serial(args.port, SERIAL_BAUD, timeout=0.2)
    if args.reset:
        reset_board(port)
    counts = dict.fromkeys((name for name, _ in PATTERNS), 0)
    worth = []
    start = time.time()
    pending = b""
    with contextlib.ExitStack() as stack:
        out = stack.enter_context(Path(args.out).open("a", encoding="utf-8")) if args.out else None
        with contextlib.suppress(KeyboardInterrupt):
            while args.seconds <= 0 or time.time() - start < args.seconds:
                pending += port.read(4096)
                while b"\n" in pending:
                    raw, pending = pending.split(b"\n", 1)
                    line = raw.decode("utf-8", "replace").rstrip("\r")
                    stamp = f"{time.time() - start:8.2f}"
                    print(stamp, line, flush=True)
                    if out:
                        out.write(f"{stamp} {line}\n")
                    for name, pattern in PATTERNS:
                        if re.search(pattern, line):
                            counts[name] += 1
                            if name in WORTH_READING:
                                worth.append(f"{stamp} {line}")
    print("\n--- summary:", ", ".join(f"{name} {count}" for name, count in counts.items() if count))
    for line in worth[-20:]:
        print("   ", line)


# ---- Network: the web API of the WiFi mode ----


class Api:
    """The web API of the board."""

    def __init__(self, host: str) -> None:
        self.base = host if host.startswith("http") else "http://" + host

    def call(self, method: str, path: str, body: bytes | None = None, timeout: float = 30) -> tuple[int, Any]:
        """Returns the HTTP status and the answer: decoded JSON, or the bytes received."""
        request = urllib.request.Request(self.base + path, data=body, method=method)
        if body is not None:
            request.add_header("Content-Type", "application/octet-stream")
        try:
            with urllib.request.urlopen(request, timeout=timeout) as response:
                data = response.read()
                is_json = "json" in response.headers.get("Content-Type", "")
                return response.status, json.loads(data) if is_json else data
        except urllib.error.HTTPError as e:
            data = e.read()
            try:
                return e.code, json.loads(data)
            except ValueError:
                return e.code, data


def query(**values: str | int | None) -> str:
    """Returns the query string of the values given (None values are left out)."""
    return urllib.parse.urlencode({key: value for key, value in values.items() if value is not None})


class Checks:
    """The results of the web checks, printed as they come."""

    def __init__(self) -> None:
        self.results: list[tuple[str, bool]] = []

    def check(self, name: str, ok: bool, detail: object = "") -> None:
        """Records and prints a result."""
        self.results.append((name, ok))
        print(f"{'ok  ' if ok else 'FAIL'} {name}{': ' + str(detail) if detail else ''}", flush=True)

    def finish(self) -> None:
        """Prints how many passed and exits with 1 if any failed."""
        failed = [name for name, ok in self.results if not ok]
        passed = len(self.results) - len(failed)
        print(
            f"\n{passed} of {len(self.results)} passed" + (": failed " + ", ".join(failed) if failed else "")
        )
        sys.exit(1 if failed else 0)


def network_name(network: dict | None) -> str:
    """Returns the network of the board as /api/info gives it: the one joined, or its own."""
    if not network:
        return "none"
    return "own network" if network.get("ap") else f"{network.get('ssid')} ({network.get('rssi')} dBm)"


def check_reading(api: Api, checks: Checks) -> dict:
    """Reads every part of the API; returns the settings of the board (empty if not read)."""
    status, info = api.call("GET", "/api/info")
    if isinstance(info, dict):
        detail = (
            f"version {info.get('version')}, board {info.get('board')}, psram {info.get('psram')}, "
            f"loaded {info.get('loaded') or 'none'}, network {network_name(info.get('network'))}"
        )
    else:
        info, detail = {}, status
    checks.check("info", status == 200 and "version" in info, detail)

    status, settings = api.call("GET", "/api/settings")
    settings = settings if isinstance(settings, dict) else {}
    checks.check(
        "settings", status == 200 and bool(settings), f"{len(settings)} keys" if settings else status
    )

    status, db = api.call("GET", "/api/db")
    count = len(db) if isinstance(db, list) else status
    checks.check(
        "fingerprint list", status == 200 and isinstance(db, list) and len(db) > 50, f"{count} entries"
    )

    emulators = [e.get("key") for e in info.get("emulators", [])] or ["espectrum", "cpcesp", "mspx"]
    for emulator in emulators:
        status, files = api.call("GET", "/api/list?" + query(emu=emulator), timeout=60)
        if status == 200 and isinstance(files, list | dict):
            items = files if isinstance(files, list) else files.get("files", [])
            recognised = sum(1 for f in items if isinstance(f, dict) and f.get("check") in (2, 3))
            checks.check(f"list {emulator}", True, f"{len(items)} files, {recognised} recognised")
        else:
            checks.check(f"list {emulator}", False, status)

    status, root = api.call("GET", "/api/sd?" + query(op="list", dir=""))
    checks.check("card root", status == 200, len(root) if isinstance(root, list) else root)
    status, _ = api.call("GET", "/api/shots")
    checks.check("screenshots", status == 200)
    status, log = api.call("GET", "/api/log", timeout=60)
    checks.check("log", status == 200, f"{len(log)} bytes" if isinstance(log, bytes) else "")
    status, answer = api.call("POST", "/api/sd?" + query(op="mkdir", path=".loader/_x"))
    checks.check("/.loader is read only", status != 200, answer)
    return settings


def upload(api: Api, path: str, data: bytes, crc: int) -> tuple[int, Any]:
    """Uploads a file to the card with the CRC32 the board checks (in hexadecimal, as the page sends it)."""
    return api.call(
        "POST",
        "/api/sd?" + query(op="upload", path=path, mtime=int(time.time()), crc=f"{crc:08x}"),
        data,
        timeout=120,
    )


def check_writing(api: Api, checks: Checks, settings: dict) -> None:
    """Creates, checks, renames and deletes a test folder on the card, and writes a setting back."""
    data = os.urandom(TEST_FILE_SIZE)
    crc = zlib.crc32(data)
    api.call("POST", "/api/sd?" + query(op="delete", path=TEST_FOLDER))  # left by a previous run
    status, answer = api.call("POST", "/api/sd?" + query(op="mkdir", path=TEST_FOLDER))
    checks.check("new folder", status == 200, answer if status != 200 else "")
    status, answer = upload(api, f"{TEST_FOLDER}/test.bin", data, crc)
    checks.check("upload with CRC32", status == 200, answer if status != 200 else "")
    status, answer = upload(api, f"{TEST_FOLDER}/bad.bin", data, crc ^ 1)
    checks.check("upload with a wrong CRC32 is refused", status != 200, answer)
    status, back = api.call("GET", "/api/sd?" + query(op="get", path=f"{TEST_FOLDER}/test.bin"), timeout=120)
    checks.check("download is the same", status == 200 and back == data)
    rename = query(op="rename", path=f"{TEST_FOLDER}/test.bin", to=f"{TEST_FOLDER}/renamed.bin")
    status, answer = api.call("POST", "/api/sd?" + rename)
    checks.check("rename", status == 200, answer if status != 200 else "")
    status, listing = api.call("GET", "/api/sd?" + query(op="list", dir=TEST_FOLDER))
    names = [item.get("name") for item in listing] if isinstance(listing, list) else []
    checks.check("listed after rename", "renamed.bin" in names and "test.bin" not in names, names)
    status, answer = api.call("POST", "/api/sd?" + query(op="delete", path=TEST_FOLDER))
    checks.check("delete the folder", status == 200, answer if status != 200 else "")
    if "autoboot" in settings:
        status, answer = api.call("POST", "/api/settings?" + query(autoboot=settings["autoboot"]))
        written = isinstance(answer, dict) and answer.get("autoboot") == settings["autoboot"]
        checks.check("setting written back", status == 200 and written)


def cmd_web(args: argparse.Namespace) -> None:
    """Checks the web API, reading only unless --write."""
    api, checks = Api(args.host), Checks()
    settings = check_reading(api, checks)
    if args.write:
        check_writing(api, checks, settings)
    checks.finish()


def cmd_flash(args: argparse.Namespace) -> None:
    """Flashes an image from the WiFi mode and waits for the board to come back with it loaded."""
    api = Api(args.host)
    status, answer = api.call("POST", "/api/boot?" + query(path=args.path, entry=args.entry, then="flash"))
    print("boot request:", status, answer)
    if status != 200:
        sys.exit(1)
    wanted = answer.get("id") if isinstance(answer, dict) else None
    start = time.time()
    went_away = False
    while time.time() - start < args.timeout:
        time.sleep(3)
        try:
            status, info = api.call("GET", "/api/info", timeout=5)
        except OSError:
            went_away = True
            print(f"{time.time() - start:5.0f} s  not answering (flashing)")
            continue
        if status == 200 and went_away:
            print(f"{time.time() - start:5.0f} s  back: loaded {info.get('loaded')}")
            ok = not wanted or info.get("loaded") == wanted
            print("ok" if ok else f"FAIL: expected {wanted}")
            sys.exit(0 if ok else 1)
    print("FAIL: the board did not come back in", args.timeout, "s")
    sys.exit(1)


def cmd_log(args: argparse.Namespace) -> None:
    """Prints the log files of the card."""
    _, data = Api(args.host).call("GET", "/api/log", timeout=60)
    sys.stdout.write(data.decode("utf-8", "replace") if isinstance(data, bytes) else json.dumps(data))


def cmd_memory(args: argparse.Namespace) -> None:
    """Prints the memory of the board as a Markdown table, next to a measure saved before."""
    status, stats = Api(args.host).call("GET", "/api/stats")
    if status != 200 or not isinstance(stats, dict):
        sys.exit(f"/api/stats: HTTP {status}")
    now = {
        "internal RAM free": stats["ram"],
        "largest free block": stats["ramLargest"],
        "lowest since the start": stats["ramMin"],
        "PSRAM free": stats["ps"] if stats["psram"] else None,
    }
    now.update({f"stack left, {s['name']}": s["free"] for s in stats.get("stacks", [])})
    before = json.loads(Path(args.baseline).read_text()) if args.baseline else {}
    print(f"| bytes ({'with' if stats['psram'] else 'without'} PSRAM) | now | before | change |")
    print("|---|--:|--:|--:|")
    for name, value in now.items():
        old = before.get(name)
        change = f"{value - old:+,d}" if value is not None and old is not None else "-"
        shown = "-" if value is None else f"{value:,d}"
        print(f"| {name} | {shown} | {'-' if old is None else format(old, ',d')} | {change} |")
    if args.save:
        Path(args.save).write_text(json.dumps(now, indent=1) + "\n")


# ---- Command line ----

COMMANDS: dict[str, Callable[[argparse.Namespace], None]] = {
    "ports": cmd_ports,
    "chip": cmd_chip,
    "backup": cmd_backup,
    "verify": cmd_verify,
    "monitor": cmd_monitor,
    "web": cmd_web,
    "flash": cmd_flash,
    "log": cmd_log,
    "memory": cmd_memory,
}


def parse_arguments() -> argparse.Namespace:
    """Returns the command and its options."""
    parser = argparse.ArgumentParser(
        description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter
    )
    commands = parser.add_subparsers(dest="command", required=True)
    commands.add_parser("ports", help="serial ports found")
    for name, text in (
        ("chip", "chip, MAC and flash"),
        ("backup", "the whole flash to a file"),
        ("verify", "the loader partition holds an image"),
        ("monitor", "serial output with a summary"),
    ):
        command = commands.add_parser(name, help=text)
        command.add_argument("--port", required=True, help="serial port of the board")
        if name == "backup":
            command.add_argument("--out", help="file to write (default: backup-<date>.bin)")
        if name == "verify":
            command.add_argument("--image", required=True, help="loader-<version>.bin of a release")
        if name == "monitor":
            command.add_argument("--seconds", type=float, default=0, help="stop after this time (0: Ctrl+C)")
            command.add_argument("--reset", action="store_true", help="restart the board first")
            command.add_argument("--out", help="also append the output to this file")
    command = commands.add_parser("web", help="check the web API")
    command.add_argument("--host", required=True, help="address of the board")
    command.add_argument("--write", action="store_true", help="also write a test folder on the card")
    command = commands.add_parser("flash", help="flash an image from the WiFi mode")
    command.add_argument("--host", required=True, help="address of the board")
    command.add_argument("--path", required=True, help="image, as the web page names it")
    command.add_argument("--entry", help="image inside a zip")
    command.add_argument("--timeout", type=float, default=180, help="seconds to wait for the board")
    command = commands.add_parser("log", help="print the log files")
    command.add_argument("--host", required=True, help="address of the board")
    command = commands.add_parser("memory", help="the memory of the WiFi mode, as a table")
    command.add_argument("--host", required=True, help="address of the board")
    command.add_argument("--save", help="write the numbers to this JSON file")
    command.add_argument("--baseline", help="JSON file of an earlier --save to compare with")
    return parser.parse_args()


def main() -> None:
    """Runs the command given on the command line."""
    args = parse_arguments()
    COMMANDS[args.command](args)


if __name__ == "__main__":
    main()
