"""Testa logica, sensor.cpp e agenda do main.cpp sem placa; requer g++."""
from pathlib import Path
import os
import shutil
import subprocess
import tempfile

root = Path(__file__).resolve().parents[1]
bundled = Path.home() / ".platformio/packages/toolchain-gccmingw32/bin/g++.exe"
compiler = os.environ.get("CXX") or (str(bundled) if bundled.exists() else shutil.which("g++"))
if not compiler:
    raise SystemExit("Instale um compilador C++ (g++) e adicione ao PATH.")
test_env = os.environ.copy()
test_env["PATH"] = str(Path(compiler).parent) + os.pathsep + test_env.get("PATH", "")
with tempfile.TemporaryDirectory(prefix="iot-test-") as temp:
    exe = Path(temp) / "testes.exe"
    subprocess.run([compiler, "-std=c++11", "-Wall", "-Wextra", "-Werror",
                    "-DSENSOR_SIMULADO=0", "-I", str(root / "test/host"),
                    "-I", str(root / "include"), str(root / "test/host/test_main.cpp"),
                    str(root / "src/sensor.cpp"), "-o", str(exe)], check=True, env=test_env)
    subprocess.run([str(exe)], check=True, env=test_env)
    loop_exe = Path(temp) / "testes-loop.exe"
    subprocess.run([compiler, "-std=c++11", "-Wall", "-Wextra", "-Werror",
                    "-DSENSOR_SIMULADO=0", "-I", str(root / "test/host"),
                    "-I", str(root / "include"), str(root / "test/host/test_loop.cpp"),
                    str(root / "src/main.cpp"), "-o", str(loop_exe)], check=True, env=test_env)
    subprocess.run([str(loop_exe)], check=True, env=test_env)
