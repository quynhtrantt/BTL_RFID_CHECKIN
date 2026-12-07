"""Build and run the real network C modules against a mock UART on Windows/MSVC."""
from pathlib import Path
import os
import subprocess
import json

test_dir = Path(__file__).resolve().parent
firmware = test_dir.parent.parent
output = firmware / "build" / "network-tests"
output.mkdir(parents=True, exist_ok=True)
vswhere = Path(os.environ.get("ProgramFiles(x86)", "C:/Program Files (x86)")) / "Microsoft Visual Studio/Installer/vswhere.exe"
compilers = subprocess.check_output([str(vswhere), "-latest", "-products", "*", "-find", "VC/Tools/MSVC/**/bin/Hostx64/x64/cl.exe"], text=True).splitlines()
if not compilers:
    raise SystemExit("MSVC C compiler not found")
compiler = Path(compilers[0])
msvc = compiler.parent.parent.parent.parent
sdk = Path("C:/Program Files (x86)/Windows Kits/10")
version = max((sdk / "Include").iterdir(), key=lambda p: tuple(map(int, p.name.split("."))))
env = os.environ.copy()
env["INCLUDE"] = ";".join(map(str, [msvc / "include", version / "ucrt"]))
env["LIB"] = ";".join(map(str, [msvc / "lib/x64", sdk / "Lib" / version.name / "ucrt/x64", sdk / "Lib" / version.name / "um/x64"]))
fixtures = output / "http-bodies.jsonl"
env["NETWORK_TEST_FIXTURES"] = str(fixtures)
app = firmware / "Dev/M0_APP/app_network"
driver = firmware / "Dev/M3_DRIVER/COMPONENT/driver_esp"
exe = output / "test_network.exe"
args = [str(compiler), "/nologo", "/std:c11", "/W4", "/MD", "/D_CRT_SECURE_NO_WARNINGS", "/I" + str(test_dir / "stubs"), "/I" + str(app), "/I" + str(driver), "/I" + str(firmware / "Dev/M2_BSP/bsp_esp"), "/Fe:" + str(exe), "/Fo:" + str(output) + "/", str(test_dir / "test_network.c"), str(app / "network_protocol.c"), str(app / "app_network.c")]
subprocess.run(args, env=env, check=True)
subprocess.run([str(exe)], env=env, check=True)
bodies = [json.loads(line) for line in fixtures.read_text(encoding="utf-8").splitlines()]
events = [value for body in bodies for key,value in body.items() if key.startswith("events/door-01/")]
assert events and all(e["type"] in {"access_granted", "access_denied"} for e in events)
assert any(e["timestamp"] == 1796433300000 for e in events)
assert any(e["name"] == 'Test "name"' for e in events)
print(f"PASS strict JSON decoding: {len(bodies)} captured HTTP bodies, {len(events)} event upload attempts")
trace_exe = output / "test_trace.exe"
trace_args = [str(compiler), "/nologo", "/std:c11", "/W4", "/MD", "/I" + str(test_dir / "stubs"), "/I" + str(app), "/I" + str(driver), "/Fe:" + str(trace_exe), "/Fo:" + str(output) + "/", str(test_dir / "test_trace.c"), str(driver / "esp_trace.c"), str(app / "network_trace.c")]
subprocess.run(trace_args,env=env,check=True)
subprocess.run([str(trace_exe)],check=True)
