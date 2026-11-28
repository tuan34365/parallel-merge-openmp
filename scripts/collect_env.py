#!/usr/bin/env python3
"""scripts/collect_env.py  (Người 3)

Sinh results/env.json mô tả máy đo, theo khóa bắt buộc ở mục 7.4:
  cpu_model, physical_cores, logical_cores, ram_gb, os, compiler,
  compiler_version, flags, openmp_version, date
và vài khóa bổ sung (không bắt buộc) giúp viết mục 2.6:
  threads_list, cxx_path, python_version, pandas_version, matplotlib_version, git_commit, notes

Cách dùng (Git Bash, thư mục gốc repo):
  python scripts/collect_env.py --out results/env.json --threads 1,2,4,8,12,24

Chạy được trên Windows (PowerShell/CIM) và Linux (/proc). Khóa nào không đọc được
thì ghi null và in cảnh báo, KHÔNG đoán giá trị.
"""
import argparse
import datetime as dt
import json
import os
import platform
import re
import shutil
import subprocess
import sys

FLAGS_DEFAULT = "-std=c++17 -O2 -fopenmp"

# Giá trị macro _OPENMP -> phiên bản đặc tả OpenMP (theo đặc tả OpenMP chính thức).
OPENMP_SPEC = {
    "199810": "1.0", "200203": "2.0", "200505": "2.5", "200805": "3.0",
    "201107": "3.1", "201307": "4.0", "201511": "4.5", "201811": "5.0",
    "202011": "5.1", "202111": "5.2", "202411": "6.0",
}


def run(cmd, timeout=30):
    """Chạy lệnh, trả stdout (str) hoặc None nếu lỗi."""
    try:
        r = subprocess.run(cmd, capture_output=True, text=True, timeout=timeout,
                           input="", encoding="utf-8", errors="replace")
        return r.stdout if r.returncode == 0 else None
    except (OSError, subprocess.SubprocessError):
        return None


def powershell_json(query):
    exe = shutil.which("powershell") or shutil.which("powershell.exe") or shutil.which("pwsh")
    if not exe:
        return None
    out = run([exe, "-NoProfile", "-NonInteractive", "-Command",
               query + " | ConvertTo-Json -Compress"])
    if not out or not out.strip():
        return None
    try:
        return json.loads(out)
    except json.JSONDecodeError:
        return None


def as_list(x):
    return x if isinstance(x, list) else [x]


def cpu_windows():
    info = {}
    procs = powershell_json("Get-CimInstance Win32_Processor | "
                            "Select-Object Name,NumberOfCores,NumberOfLogicalProcessors,MaxClockSpeed")
    if procs:
        procs = as_list(procs)
        info["cpu_model"] = " + ".join(sorted({p["Name"].strip() for p in procs}))
        info["physical_cores"] = sum(int(p["NumberOfCores"]) for p in procs)
        info["logical_cores"] = sum(int(p["NumberOfLogicalProcessors"]) for p in procs)
        info["cpu_max_mhz"] = max(int(p.get("MaxClockSpeed") or 0) for p in procs) or None
    cs = powershell_json("Get-CimInstance Win32_ComputerSystem | Select-Object TotalPhysicalMemory")
    if cs:
        info["ram_gb"] = round(int(as_list(cs)[0]["TotalPhysicalMemory"]) / 2**30, 1)
    osi = powershell_json("Get-CimInstance Win32_OperatingSystem | Select-Object Caption,Version")
    if osi:
        o = as_list(osi)[0]
        info["os"] = f"{o['Caption'].strip()} (build {o['Version']})"
    plan = run(["powercfg", "/getactivescheme"])
    if plan:
        info["power_plan"] = plan.strip()
    return info


def cpu_linux():
    info = {}
    try:
        txt = open("/proc/cpuinfo", encoding="utf-8", errors="replace").read()
        m = re.search(r"^model name\s*:\s*(.+)$", txt, re.M)
        if m:
            info["cpu_model"] = m.group(1).strip()
        # Số lõi vật lý = số cặp (physical id, core id) khác nhau.
        cores, pid = set(), None
        for line in txt.splitlines():
            if line.startswith("physical id"):
                pid = line.split(":")[1].strip()
            elif line.startswith("core id"):
                cores.add((pid, line.split(":")[1].strip()))
        if cores:
            info["physical_cores"] = len(cores)
        info["logical_cores"] = txt.count("\nprocessor") + (1 if txt.startswith("processor") else 0)
    except OSError:
        pass
    try:
        for line in open("/proc/meminfo", encoding="utf-8"):
            if line.startswith("MemTotal:"):
                info["ram_gb"] = round(int(line.split()[1]) / 2**20, 1)
    except OSError:
        pass
    info["os"] = platform.platform()
    return info


def compiler_info(cxx):
    info = {"compiler": None, "compiler_version": None, "openmp_version": None}
    path = shutil.which(cxx)
    if not path:
        return info
    info["cxx_path"] = path
    first = (run([cxx, "--version"]) or "").splitlines()
    if first:
        info["compiler"] = first[0].strip()           # ví dụ: g++.exe (Rev2, Built by MSYS2 project) 14.2.0
    info["compiler_version"] = (run([cxx, "-dumpfullversion"]) or run([cxx, "-dumpversion"]) or "").strip() or None
    # Đọc macro _OPENMP bằng bộ tiền xử lý: không cần biên dịch/chạy chương trình nào.
    try:
        r = subprocess.run([cxx, "-fopenmp", "-dM", "-E", "-x", "c++", "-"], input="",
                           capture_output=True, text=True, timeout=30)
        m = re.search(r"#define _OPENMP (\d+)", r.stdout)
        if m:
            v = m.group(1)
            info["openmp_version"] = f"{OPENMP_SPEC.get(v, '?')} (_OPENMP={v})"
    except (OSError, subprocess.SubprocessError):
        pass
    return info


def module_version(name):
    try:
        return __import__(name).__version__
    except Exception:  # noqa: BLE001 - chỉ để ghi thông tin
        return None


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--out", default="results/env.json")
    ap.add_argument("--cxx", default=os.environ.get("CXX", "g++"))
    ap.add_argument("--flags", default=FLAGS_DEFAULT, help="cờ biên dịch đã dùng cho bin/bench")
    ap.add_argument("--threads", default=None, help="danh sách số luồng T của lượt đo")
    ap.add_argument("--notes", default="", help="ghi chú điều kiện đo (cắm sạc, Best performance...)")
    a = ap.parse_args()

    env = {k: None for k in ["cpu_model", "physical_cores", "logical_cores", "ram_gb", "os",
                             "compiler", "compiler_version", "flags", "openmp_version", "date"]}
    # Python của MSYS2/Cygwin (platform.system() = "MSYS_NT-..."/"CYGWIN_NT-...") vẫn chạy trên
    # Windows: thử đọc qua PowerShell/CIM trước, không được mới dùng /proc giả lập.
    sysname = platform.system()
    on_windows = sysname == "Windows" or os.name == "nt" or sysname.startswith(("MSYS", "CYGWIN", "MINGW"))
    info = cpu_windows() if on_windows else {}
    if not info.get("cpu_model"):
        info = {**cpu_linux(), **info}
    env.update(info)
    if env.get("logical_cores") is None:
        env["logical_cores"] = os.cpu_count()
    env.update(compiler_info(a.cxx))
    env["flags"] = a.flags
    env["date"] = dt.datetime.now().astimezone().isoformat(timespec="seconds")
    env["threads_list"] = a.threads
    env["python_version"] = platform.python_version()
    env["pandas_version"] = module_version("pandas")
    env["matplotlib_version"] = module_version("matplotlib")
    commit = run(["git", "rev-parse", "--short", "HEAD"])
    env["git_commit"] = commit.strip() if commit else None
    env["notes"] = a.notes

    missing = [k for k in ["cpu_model", "physical_cores", "logical_cores", "ram_gb", "os",
                           "compiler", "compiler_version", "openmp_version"] if env.get(k) is None]
    for k in missing:
        print(f"collect_env: CANH BAO: khong doc duoc '{k}', ghi null. Hay dien tay tu Task Manager/msinfo32.",
              file=sys.stderr)

    os.makedirs(os.path.dirname(a.out) or ".", exist_ok=True)
    with open(a.out, "w", encoding="utf-8") as f:
        json.dump(env, f, ensure_ascii=False, indent=2)
    print(f"collect_env: da ghi {a.out}")
    for k in ["cpu_model", "physical_cores", "logical_cores", "ram_gb", "os", "compiler_version", "openmp_version"]:
        print(f"  {k:16s}: {env.get(k)}")


if __name__ == "__main__":
    main()
