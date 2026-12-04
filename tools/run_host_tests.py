#!/usr/bin/env python3
"""Compila y ejecuta los tests host (gcc nativo, C89 estricto). No toca el vehículo."""
import pathlib
import subprocess
import sys

ROOT = pathlib.Path(__file__).resolve().parent.parent
OUT = ROOT / "out" / "host"

TESTS = {
    "test_input": ["tests/host/test_input.c", "src/runtime/input.c"],
    "test_requests": ["tests/host/test_requests.c", "src/runtime/requests.c"],
    "test_input_map": ["tests/host/test_input_map.c", "src/bootstrap/input_map.c", "src/runtime/input.c"],
    "test_gfx_sdk": ["tests/host/test_gfx_sdk.c"],
    "test_loader": ["tests/host/test_loader.c", "src/bootstrap/loader.c"],
    "test_gfx_pixels": ["tests/host/test_gfx_pixels.c", "src/gfx/pixels.c"],
    "test_gfx_lmgr": ["tests/host/test_gfx_lmgr.c", "src/gfx/lmgr.c", "src/gfx/pixels.c"],
    "test_gfx_qnx": ["tests/host/test_gfx_qnx.c"],
    "test_plugins": ["tests/host/test_plugins.c", "src/runtime/plugin_ini.c",
                     "src/runtime/catalog.c", "src/runtime/menu.c", "src/runtime/cic_hmi.c"],
    "test_modules": ["tests/host/test_modules.c", "src/runtime/modules.c",
                     "examples/native-demo/native_demo.c"],
}

FLAGS = ["-std=c89", "-pedantic", "-Wall", "-Wextra", "-Werror", "-O1",
         "-I", str(ROOT / "include"), "-I", str(ROOT / "src")]


def main() -> int:
    OUT.mkdir(parents=True, exist_ok=True)
    rc = 0
    for name, srcs in TESTS.items():
        exe = OUT / (name + ".exe")
        extra = ["-std=gnu99"] if name in ("test_gfx_qnx", "test_gfx_sdk") else []
        if name == "test_plugins":
            extra = ["-Wno-pedantic"]  # cic_hmi.c convierte dlsym a punteros a función
        cmd = ["gcc", *FLAGS, *extra, *[str(ROOT / s) for s in srcs], "-o", str(exe)]
        if subprocess.call(cmd) != 0:
            print(f"BUILD FAIL {name}")
            rc = 1
            continue
        if subprocess.call([str(exe)], cwd=ROOT) != 0:
            rc = 1
    if subprocess.call([sys.executable, str(ROOT / 'tests/host/test_gfx_tools.py')]) != 0:
        rc = 1
    if subprocess.call([sys.executable, str(ROOT / 'tests/host/test_gfx_launcher.py')]) != 0:
        rc = 1
    if subprocess.call([sys.executable, str(ROOT / 'tests/host/test_installer.py')]) != 0:
        rc = 1
    if subprocess.call([sys.executable, str(ROOT / 'tests/host/test_lvgl_sdk.py')]) != 0:
        rc = 1
    return rc


if __name__ == "__main__":
    sys.exit(main())
