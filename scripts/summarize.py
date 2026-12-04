#!/usr/bin/env python3
"""scripts/summarize.py  (Người 3)

Đọc results/raw/{dot,merge,sort}.csv và results/raw/loadbalance.csv, ghi:
  results/summary/<problem>_summary.csv   (cột đúng mục 7.4)
  results/summary/loadbalance_summary.csv (bổ sung, cho mục cân bằng tải)
  results/summary/check_report.txt        (kiểm tra chất lượng số liệu)

Cách dùng:  python scripts/summarize.py [--root results] [--metric alg|compute|total] [--strict]

ĐỊNH NGHĨA (ghi nguyên vào mục 2.6 của báo cáo):
- Đại lượng thống kê mặc định (--metric alg) là thời gian thuật toán
      t_alg = t_partition_ms + t_compute_ms,
  tức thời gian của đúng một lời gọi hàm merge/sort/dot. t_init và t_io không đưa vào
  vì dữ liệu chỉ sinh một lần và giống hệt nhau cho mọi thuật toán.
- Mỗi nhóm cấu hình (tag, problem, algo, dist, n, m, threads) có R lần đo (R = 5):
    median, Q1, Q3 : phân vị 50/25/75 %, nội suy tuyến tính (numpy "linear", Hyndman–Fan loại 7);
    iqr = Q3 − Q1;  min, max;  std: độ lệch chuẩn mẫu (chia R − 1).
  Chỉ dùng các lần đo có correct = 1. Lần đo sai bị loại và được liệt kê trong check_report.txt.
- Speedup S(p) = T_seq / T_par(p), trong đó T_seq là MEDIAN của bản tuần tự cùng bài,
  cùng phân phối, cùng kích thước, cùng lượt (tag); T_par(p) là median của dòng đang xét.
  Bản tuần tự: dot → seq, merge → seq, sort → ms_seq. Nếu lượt không có bản tuần tự
  (S3) thì lấy từ lượt khác cùng (bài, phân phối, n) và ghi rõ trong check_report.txt.
  Efficiency E(p) = S(p) / p.
- Băng thông hiệu dụng (GB/s, 1 GB = 1e9 byte) = số byte tối thiểu phải đọc + ghi / median:
    merge: đọc A, B và ghi C  → 4(n+m) + 4(n+m) = 8(n+m) byte (int32);
    dot  : đọc x, y           → 16 n byte (double);
    sort : để trống (số lượt đọc/ghi phụ thuộc cutoff và số mức đệ quy, không có một con số chuẩn).
  Đây là CẬN DƯỚI của lưu lượng thật (chưa tính write-allocate khi ghi C và lưu lượng cache).
- Với problem = sort, cột m chứa cutoff của ms_par (0 với ms_seq, std_sort), xem bench_main.cpp.
"""
import argparse
import os
import sys

import numpy as np
import pandas as pd

RAW_COLS = ["tag", "problem", "algo", "dist", "n", "m", "threads", "run", "t_init_ms", "t_io_ms",
            "t_partition_ms", "t_compute_ms", "t_total_ms", "correct", "timestamp"]
SUM_COLS = ["tag", "problem", "algo", "dist", "n", "m", "threads", "runs", "median_ms", "q1_ms",
            "q3_ms", "iqr_ms", "min_ms", "max_ms", "std_ms", "speedup", "efficiency", "gbps"]
LB_COLS = ["tag", "algo", "dist", "n", "m", "threads", "run", "thread_id", "elems", "time_ms"]
KEY = ["tag", "problem", "algo", "dist", "n", "m", "threads"]
SEQ_ALGO = {"dot": "seq", "merge": "seq", "sort": "ms_seq"}
MIN_RUNS = 5
INFO = set()  # ghi chú (không phải cảnh báo)


def read_csv_checked(path, cols):
    df = pd.read_csv(path)
    if list(df.columns) != cols:
        sys.exit(f"summarize: {path} sai header.\n  co : {list(df.columns)}\n  can: {cols}")
    return df


def metric_series(df, metric):
    if metric == "alg":
        return df["t_partition_ms"] + df["t_compute_ms"]
    if metric == "compute":
        return df["t_compute_ms"]
    return df["t_total_ms"]


def stats_of(x):
    x = np.asarray(x, dtype=float)
    q1, med, q3 = np.percentile(x, [25, 50, 75])  # mặc định method="linear"
    return pd.Series({
        "runs": len(x), "median_ms": med, "q1_ms": q1, "q3_ms": q3, "iqr_ms": q3 - q1,
        "min_ms": x.min(), "max_ms": x.max(),
        "std_ms": x.std(ddof=1) if len(x) > 1 else np.nan,
    })


def bytes_moved(problem, n, m):
    if problem == "merge":
        return 8.0 * (n + m)
    if problem == "dot":
        return 16.0 * n
    return np.nan


def summarize_problem(df, problem, metric, report):
    df = df.copy()
    df["value_ms"] = metric_series(df, metric)

    # --- kiểm tra chất lượng
    bad = df[df["correct"] != 1]
    if len(bad):
        report.append(f"[{problem}] {len(bad)} lan do co correct = 0 (da loai khoi thong ke):")
        report.extend("    " + ",".join(map(str, r)) for r in bad[KEY + ["run"]].values.tolist())
    dup = df.groupby(KEY + ["run"]).size()
    dup = dup[dup > 1]
    if len(dup):
        report.append(f"[{problem}] {len(dup)} (cau hinh, run) xuat hien nhieu lan: co the da tron "
                      "hai lan chay khac nhau. Hay chay lai CA luot do bang run_all.sh --only <tag>.")
        report.extend("    " + ",".join(map(str, k)) for k in dup.index.tolist()[:20])
    neg = df[df["value_ms"] <= 0]
    if len(neg):
        report.append(f"[{problem}] {len(neg)} lan do co thoi gian <= 0 ms (do phan giai dong ho?).")

    good = df[df["correct"] == 1]
    if good.empty:
        report.append(f"[{problem}] khong co lan do dung nao.")
        return pd.DataFrame(columns=SUM_COLS)
    s = good.groupby(KEY, sort=True)["value_ms"].apply(stats_of).unstack().reset_index()
    few = s[s["runs"] < MIN_RUNS]
    if len(few):
        report.append(f"[{problem}] {len(few)} cau hinh co it hon {MIN_RUNS} lan do dung.")

    # --- speedup so với median bản tuần tự
    seq = s[s["algo"] == SEQ_ALGO[problem]]
    match = ["dist", "n"] if problem == "sort" else ["dist", "n", "m"]   # sort: m là cutoff
    speedups = []
    for _, r in s.iterrows():
        cand = seq[(seq["tag"] == r["tag"])]
        for c in match:
            cand = cand[cand[c] == r[c]]
        if cand.empty:  # lượt không có bản tuần tự (S3): mượn từ lượt khác
            cand = seq
            for c in match:
                cand = cand[cand[c] == r[c]]
            if not cand.empty:
                INFO.add(f"[{problem}] luot {r['tag']} khong co ban tuan tu: T_seq "
                         f"({r['dist']}, n={r['n']}) lay tu luot {cand.iloc[0]['tag']}.")
        if cand.empty:
            speedups.append(np.nan)
            report.append(f"[{problem}] {r['tag']} {r['algo']} {r['dist']} n={r['n']}: "
                          "khong co ban tuan tu de tinh speedup.")
        elif not (r["median_ms"] > 0 and cand.iloc[0]["median_ms"] > 0):
            speedups.append(np.nan)   # median = 0: đồng hồ quá thô, không tính được tỉ số
            report.append(f"[{problem}] {r['tag']} {r['algo']} {r['dist']} n={r['n']} p={r['threads']}: "
                          "median = 0 ms, bo qua speedup (do phan giai dong ho?).")
        else:
            speedups.append(cand.iloc[0]["median_ms"] / r["median_ms"])
    s["speedup"] = speedups
    s["efficiency"] = s["speedup"] / s["threads"]
    s["gbps"] = [bytes_moved(problem, n, m) / (med * 1e-3) / 1e9 if med > 0 else np.nan
                 for n, m, med in zip(s["n"], s["m"], s["median_ms"])]
    s["runs"] = s["runs"].astype(int)
    plausibility(s, problem, report)
    return s[SUM_COLS]


# Ngưỡng kiểm tra độ hợp lý (chỉ cảnh báo, không loại số liệu). Đặt ở đây để ghi vào mục 2.6.7.
SPREAD_MAX = 0.10     # IQR/median > 10 %: phép đo dao động mạnh
SPREAD_MIN_MS = 1.0   # chỉ xét cấu hình có median >= 1 ms (phép đo rất ngắn vốn dao động tương đối lớn)
SLOW_MAX = 2.0        # bản song song (p <= L) chậm hơn bản tuần tự quá 2 lần ở kích thước lớn nhất
GROW_MIN = 2.0        # n tăng 10 lần mà median tăng chưa tới 2 lần: có thể bị chặn dưới bởi nhiễu
GROW_FROM_MS = 0.1    # chỉ xét khi median ở n nhỏ >= 0,1 ms (dưới mức này chi phí tạo luồng chiếm phần lớn)


def plausibility(s, problem, report):
    """Phát hiện số liệu khả nghi do máy bận (tiến trình nền, hạ xung, luồng bị hệ điều hành
    tạm dừng). Gặp cảnh báo ở đây thì nên chạy lại CẢ lượt đó bằng run_all.sh --only <tag>."""
    seq_algo = SEQ_ALGO[problem]
    sp = s[(s["median_ms"] >= SPREAD_MIN_MS) & (s["iqr_ms"] / s["median_ms"] > SPREAD_MAX)]
    if len(sp):
        report.append(f"[{problem}] {len(sp)} cau hinh co IQR/median > {SPREAD_MAX:.0%} (do dao dong manh, chi xet median >= {SPREAD_MIN_MS:g} ms):")
        report.extend(f"    {r.tag} {r.algo} {r.dist} n={r.n} p={r.threads}: "
                      f"IQR/median = {r.iqr_ms / r.median_ms:.0%}" for r in sp.itertuples())
    # p = 1 và dot partial/partial_pad (volatile có chủ ý để lộ false sharing) không xét.
    par = s[(s["algo"] != seq_algo) & s["speedup"].notna() & (s["threads"] > 1)
            & ~((problem == "dot") & s["algo"].isin(["partial", "partial_pad"]))]
    for (tag, dist), g in par.groupby(["tag", "dist"]):
        g = g[g["n"] == g["n"].max()]
        slow = g[g["speedup"] < 1.0 / SLOW_MAX]
        for r in slow.itertuples():
            report.append(f"[{problem}] {tag} {r.algo} {dist} n={r.n} p={r.threads}: speedup = "
                          f"{r.speedup:.2f} (cham hon ban tuan tu > {SLOW_MAX:g} lan) - kha nghi may ban.")
    grp = ["tag", "algo", "dist", "threads"] + (["m"] if problem == "sort" else [])  # sort: m = cutoff
    for key, g in s.groupby(grp):
        tag, algo, dist, p = key[:4]
        g = g.sort_values("n")
        if len(g) < 2:
            continue
        n0, t0 = g["n"].iloc[:-1].values, g["median_ms"].iloc[:-1].values
        n1, t1 = g["n"].iloc[1:].values, g["median_ms"].iloc[1:].values
        for a, ta, b, tb in zip(n0, t0, n1, t1):
            if b >= 10 * a and ta >= GROW_FROM_MS and tb / ta < GROW_MIN:
                report.append(f"[{problem}] {tag} {algo} {dist} p={p}: n {a} -> {b} ma median chi "
                              f"{ta:.4g} -> {tb:.4g} ms (thoi gian bi chan duoi? may ban?).")


def summarize_loadbalance(lb):
    """Độ mất cân bằng mỗi lần đo = max/mean theo luồng, thời gian chờ W; báo cáo median qua các lần đo."""
    g = lb.groupby(["tag", "algo", "dist", "n", "m", "threads", "run"])
    per_run = g.agg(p_used=("thread_id", "nunique"),
                    elems_max=("elems", "max"), elems_mean=("elems", "mean"),
                    time_max=("time_ms", "max"), time_mean=("time_ms", "mean")).reset_index()
    per_run["imb_elems"] = per_run["elems_max"] / per_run["elems_mean"]
    per_run["imb_time"] = per_run["time_max"] / per_run["time_mean"]
    # W = tổng thời gian các luồng chờ ở rào chắn cuối vùng song song = sum_i (max_j tau_j - tau_i)
    per_run["wait"] = per_run["p_used"] * (per_run["time_max"] - per_run["time_mean"])
    out = per_run.groupby(["tag", "algo", "dist", "n", "m", "threads"]).agg(
        runs=("run", "nunique"), p_used=("p_used", "median"),
        imb_elems_median=("imb_elems", "median"), imb_time_median=("imb_time", "median"),
        max_thread_time_ms_median=("time_max", "median"),
        mean_thread_time_ms_median=("time_mean", "median"),
        wait_ms_median=("wait", "median")).reset_index()
    return out


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--root", default="results")
    ap.add_argument("--metric", choices=["alg", "compute", "total"], default="alg")
    ap.add_argument("--strict", action="store_true", help="thoat ma 1 neu check_report co canh bao")
    a = ap.parse_args()

    raw, out = os.path.join(a.root, "raw"), os.path.join(a.root, "summary")
    os.makedirs(out, exist_ok=True)
    report = [f"metric = {a.metric}"]
    n_files = 0
    for problem in ["dot", "merge", "sort"]:
        path = os.path.join(raw, f"{problem}.csv")
        if not os.path.exists(path):
            report.append(f"[{problem}] chua co {path}")
            continue
        n_files += 1
        df = read_csv_checked(path, RAW_COLS)
        s = summarize_problem(df, problem, a.metric, report)
        dst = os.path.join(out, f"{problem}_summary.csv")
        s.to_csv(dst, index=False, float_format="%.6f")
        print(f"summarize: {dst}: {len(s)} cau hinh tu {len(df)} dong raw")

    lb_path = os.path.join(raw, "loadbalance.csv")
    if os.path.exists(lb_path):
        lb = read_csv_checked(lb_path, LB_COLS)
        if len(lb):
            dst = os.path.join(out, "loadbalance_summary.csv")
            summarize_loadbalance(lb).to_csv(dst, index=False, float_format="%.6f")
            print(f"summarize: {dst}")

    warnings = len(report) - 1
    with open(os.path.join(out, "check_report.txt"), "w", encoding="utf-8") as f:
        f.write("\n".join(report) + "\n" + ("KHONG CO CANH BAO\n" if warnings == 0 else ""))
        if INFO:
            f.write("\nGhi chu:\n" + "\n".join(sorted(INFO)) + "\n")
    print(f"summarize: {warnings} canh bao, xem {os.path.join(out, 'check_report.txt')}")
    if n_files == 0:
        sys.exit("summarize: khong co file raw nao.")
    if a.strict and warnings:
        sys.exit(1)


if __name__ == "__main__":
    main()
