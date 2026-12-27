#!/usr/bin/env python3
"""scripts/tables.py  (Người 3)

Xuất mọi bảng số của báo cáo từ results/summary/*.csv, results/raw/merge.csv,
results/raw/loadbalance.csv và results/env.json, ghi vào results/tables/:
  <tên>.tex   khối tabular (booktabs) để \\input trong docs/report/*.tex
  <tên>.csv   cùng nội dung, đã làm tròn (để đối chiếu hoặc dán vào Word)
Không có số nào nhập tay: chạy lại sau mỗi lần đo là bảng tự cập nhật.

Cách dùng:  python scripts/tables.py [--root results] [--decimal ,]

Quy tắc làm tròn (thống nhất cho cả báo cáo):
  thời gian (ms)        3 chữ số có nghĩa
  speedup, efficiency   2 chữ số thập phân
  GB/s                  1 chữ số thập phân
  tỉ số mất cân bằng    2 chữ số thập phân
  tỉ lệ phần trăm       1 chữ số thập phân
  T_sync (ms)           2 chữ số thập phân (nhiều giá trị nhỏ hơn 0,1 ms)

Bảng                     Nguồn                          Dùng cho
  tab_env                env.json                       2.6.1
  tab_dot_D1             dot_summary (D1)               1.6
  tab_dot_D2             dot_summary (D2)               1.6
  tab_merge_M1           merge_summary (M1)             2.7.2 (RQ2)
  tab_merge_M2           merge_summary (M2)             2.7.3
  tab_v1_vs_v2           merge_summary (M2)             2.7.4 (RQ1)
  tab_loadbalance        loadbalance_summary (M2)       2.7.5
  tab_breakdown          raw/merge.csv (M2, p = L)      2.7.6
  tab_bandwidth          merge_summary (M2)             2.7.8 (RQ3)
  tab_sort_S1            sort_summary (S1)              2.7.9
  tab_sort_S2            sort_summary (S2)              2.7.9
  tab_cutoff_S3          sort_summary (S3)              2.7.10 (RQ4)
  tab_sync               raw/merge + loadbalance (M2)   2.7.7 (chi phí đồng bộ)
  tab_overhead           raw/merge + loadbalance (M2)   2.7.7 (phân rã chi phí phụ)
  tab_karp_flatt         *_summary (D2, M2, S2)         2.7.11
  tab_mem_bound          *_summary (D2, M2)             2.7.8 (Roofline)
  tab_brent              sort_summary (S2)              2.7.9 (work-span)
Bảng nào thiếu dữ liệu nguồn thì bỏ qua và in ra, không dừng.
"""
import argparse
import json
import math
import os
import re

import numpy as np
import pandas as pd

# Tên phân phối giữ nguyên tiếng Anh như trong code và CSV (không dịch); dạng LaTeX vì in vào bảng .tex.
DIST_VI = {"random": "random", "nearly_sorted": "nearly\\_sorted", "dup_heavy": "dup\\_heavy"}
DISTS = ["random", "nearly_sorted", "dup_heavy"]
ALGO_VI = {
    ("dot", "seq"): "seq", ("dot", "reduction"): "reduction", ("dot", "partial"): "partial",
    ("dot", "partial_pad"): "partial\\_pad",
    ("merge", "seq"): "seq", ("merge", "naive"): "v1", ("merge", "path"): "v2",
    ("sort", "ms_seq"): "ms\\_seq", ("sort", "ms_par"): "ms\\_par", ("sort", "std_sort"): "std::sort",
}
DEC = ","   # dấu thập phân trong .tex, đặt lại bằng --decimal


# ------------------------------------------------------------------ định dạng số
def _nan(v):
    return v is None or (isinstance(v, float) and math.isnan(v))


def f_time(v):
    """3 chữ số có nghĩa, không dùng dạng mũ (thời gian từ 0,001 ms đến vài chục nghìn ms)."""
    if _nan(v):
        return "--"
    if v == 0:
        return "0"
    d = max(0, 2 - int(math.floor(math.log10(abs(v)))))
    return f"{round(v, d):.{d}f}"


def f_dec(k):
    return lambda v: "--" if _nan(v) else f"{v:.{k}f}"


f_sp, f_bw, f_pct = f_dec(2), f_dec(1), f_dec(1)


def f_n(v):
    """1e7 -> 10^7, 5e7 -> 5·10^7 (dạng LaTeX)."""
    v = int(v)
    e = int(math.floor(math.log10(v))) if v > 0 else 0
    mant = v / 10 ** e
    if v < 10000:
        return str(v)
    return f"$10^{{{e}}}$" if mant == 1 else f"${mant:g}\\cdot 10^{{{e}}}$"


def f_n_plain(v):
    v = int(v)
    e = int(math.floor(math.log10(v))) if v > 0 else 0
    mant = v / 10 ** e
    return str(v) if v < 10000 else (f"1e{e}" if mant == 1 else f"{mant:g}e{e}")


# ------------------------------------------------------------------ ghi bảng
def write_table(out, name, header, rows, note, align=None, groups=None, convert=True, top=None):
    """header: list ô tiêu đề (đã là LaTeX); rows: list list (chuỗi đã định dạng, '.' thập phân).
    groups: list (chỉ số hàng bắt đầu nhóm) để chèn \\midrule giữa các khối (ví dụ theo dist).
    top: list (nhãn, số cột) cho dòng tiêu đề gộp phía trên; trong CSV nhãn được ghép vào tên cột."""
    if not rows:
        print(f"tables: BO QUA {name}: khong co du lieu ({note})")
        return
    align = align or ("l" + "r" * (len(header) - 1))
    groups = set(groups or [])
    # CSV: giữ dấu chấm, bỏ ký hiệu LaTeX.
    def plain(s):
        s = re.sub(r"\$([\d.]+)\\cdot 10\^\{(\d+)\}\$", r"\1e\2", s)   # $5\cdot 10^{7}$ -> 5e7
        s = re.sub(r"\$10\^\{(\d+)\}\$", r"1e\1", s)                    # $10^{5}$ -> 1e5
        return (s.replace("$", "").replace("\\_", "_").replace("\\%", "%")
                 .replace("{", "").replace("}", "").replace("\\", ""))
    cols = [plain(h) for h in header]
    if top:
        lab = [plain(t) for t, k in top for _ in range(k)]
        cols = [f"{c} ({t})" if t else c for c, t in zip(cols, lab)]
    pd.DataFrame([[plain(c) for c in r] for r in rows], columns=cols) \
      .to_csv(os.path.join(out, name + ".csv"), index=False)

    def tex(c):
        if convert and DEC != "." and any(ch.isdigit() for ch in c) and "$" not in c:
            # số thập phân: 1.23 -> 1{,}23 (dấu phẩy không thêm khoảng trắng trong math mode)
            import re
            c = re.sub(r"(\d)\.(\d)", lambda m: m.group(1) + "{" + DEC + "}" + m.group(2), c)
        return c
    lines = [f"% {name}.tex – sinh bởi scripts/tables.py, KHÔNG sửa tay. {note}",
             f"\\begin{{tabular}}{{{align}}}", "\\toprule"]
    if top:
        start, rules = 1, []
        for t, k in top:
            if t:
                rules.append(f"\\cmidrule(lr){{{start}-{start + k - 1}}}")
            start += k
        lines += [" & ".join(f"\\multicolumn{{{k}}}{{c}}{{{t}}}" for t, k in top) + " \\\\", " ".join(rules)]
    lines += [" & ".join(header) + " \\\\", "\\midrule"]
    for i, r in enumerate(rows):
        if i in groups and i > 0:
            lines.append("\\midrule")
        lines.append(" & ".join(tex(c) for c in r) + " \\\\")
    lines += ["\\bottomrule", "\\end{tabular}"]
    with open(os.path.join(out, name + ".tex"), "w", encoding="utf-8") as f:
        f.write("\n".join(lines) + "\n")
    print(f"tables: {name} ({len(rows)} dong)")


def med(s, **kw):
    """median_ms của đúng một dòng khớp điều kiện, NaN nếu không có."""
    q = s
    for k, v in kw.items():
        q = q[q[k] == v]
    return float(q["median_ms"].iloc[0]) if len(q) == 1 else float("nan")


def col(s, c, **kw):
    q = s
    for k, v in kw.items():
        q = q[q[k] == v]
    return float(q[c].iloc[0]) if len(q) == 1 else float("nan")


# ------------------------------------------------------------------ từng bảng
def tab_env(env, out):
    keys = [("cpu_model", "CPU"), ("physical_cores", "Số lõi vật lý"),
            ("logical_cores", "Số luồng logic $L$"), ("ram_gb", "RAM (GB)"),
            ("os", "Hệ điều hành"), ("compiler", "Trình biên dịch"), ("flags", "Cờ biên dịch"),
            ("openmp_version", "OpenMP"), ("threads_list", "Tập số luồng $T$"),
            ("python_version", "Python"), ("git_commit", "Commit mã nguồn đã đo"),
            ("date", "Thời điểm đo")]
    rows = []
    for k, lab in keys:
        v = env.get(k)
        v = "--" if v is None else str(v)
        v = v.replace("_", "\\_").replace("#", "\\#").replace("%", "\\%").replace("&", "\\&")
        v = v.replace("~", "\\textasciitilde{}")
        if k in ("flags", "git_commit"):
            v = f"\\texttt{{{v}}}"
        elif k == "threads_list" and v != "--":
            v = "$\\{" + ",\\ ".join(v.split(",")) + "\\}$"
        elif k == "ram_gb" and v != "--":
            v = v.replace(".", "{" + DEC + "}")
        rows.append([lab, v])
    write_table(out, "tab_env", ["Thành phần", "Giá trị"], rows, "Nguồn: env.json.",
                align="l>{\\raggedright\\arraybackslash}p{0.62\\linewidth}", convert=False)


def tab_dot(s, out):
    algos = ["seq", "reduction", "partial", "partial_pad"]
    d1 = s[s["tag"] == "D1"]
    if len(d1):
        rows = []
        for n in sorted(d1["n"].unique()):
            rows.append([f_n(n)] + [f_time(med(d1, algo=a, n=n)) for a in algos])
        par1 = d1[d1["algo"] != "seq"]
        p = int(par1["threads"].iloc[0]) if len(par1) else 0
        write_table(out, "tab_dot_D1", ["$n$"] + [ALGO_VI[("dot", a)] for a in algos], rows,
                    f"D1: median (ms), random, p = {p} (seq: 1 luong).")
    d2 = s[s["tag"] == "D2"]
    if len(d2):
        par = algos[1:]
        rows = []
        for p in sorted(d2[d2["algo"] != "seq"]["threads"].unique()):
            r = [str(p)]
            for a in par:
                r += [f_time(med(d2, algo=a, threads=p)), f_sp(col(d2, "speedup", algo=a, threads=p))]
            rows.append(r)
        hdr = ["$p$"]
        for a in par:
            hdr += [f"{ALGO_VI[('dot', a)]} (ms)", "$S$"]
        n = int(d2["n"].iloc[0])
        tseq = med(d2, algo="seq")
        write_table(out, "tab_dot_D2", hdr, rows,
                    f"D2: n = {f_n_plain(n)}, random; T_seq = {f_time(tseq)} ms.", align="r" + "rr" * len(par))


def tab_merge(s, lbs, raw, L, out):
    m1 = s[s["tag"] == "M1"]
    if len(m1):
        rows, groups = [], []
        for d in DISTS:
            g = m1[m1["dist"] == d]
            if g.empty:
                continue
            groups.append(len(rows))
            for i, n in enumerate(sorted(g["n"].unique())):
                rows.append([DIST_VI[d] if i == 0 else "", f_n(n),
                             f_time(med(g, algo="seq", n=n)), f_time(med(g, algo="naive", n=n)),
                             f_time(med(g, algo="path", n=n)),
                             f_sp(col(g, "speedup", algo="naive", n=n)),
                             f_sp(col(g, "speedup", algo="path", n=n))])
        par1 = m1[m1["algo"] != "seq"]
        p = int(par1["threads"].iloc[0]) if len(par1) else 0
        write_table(out, "tab_merge_M1",
                    ["Phân phối", "$n = m$", "seq (ms)", "v1 (ms)", "v2 (ms)", "$S_{v1}$", "$S_{v2}$"],
                    rows, f"M1: median, p = {p}.", align="llrrrrr", groups=groups)

    m2 = s[s["tag"] == "M2"]
    if m2.empty:
        return
    n2 = int(m2["n"].iloc[0])
    ps = sorted(m2[m2["algo"] != "seq"]["threads"].unique())
    if not ps:
        print("tables: BO QUA tab_merge_M2, tab_v1_vs_v2, tab_bandwidth, tab_loadbalance, tab_breakdown: "
              "luot M2 khong co ban song song nao (xem run_all.log)")
        return

    rows, groups = [], []
    for d in DISTS:
        g = m2[m2["dist"] == d]
        if g.empty:
            continue
        groups.append(len(rows))
        for i, p in enumerate(ps):
            r = [DIST_VI[d] if i == 0 else "", str(p)]
            for a in ("naive", "path"):
                r += [f_time(med(g, algo=a, threads=p)), f_sp(col(g, "speedup", algo=a, threads=p)),
                      f_sp(col(g, "efficiency", algo=a, threads=p))]
            rows.append(r)
    write_table(out, "tab_merge_M2",
                ["Phân phối", "$p$", "v1 (ms)", "$S$", "$E$", "v2 (ms)", "$S$", "$E$"], rows,
                f"M2: median, n = m = {f_n_plain(n2)}.", align="lrrrrrrr", groups=groups)

    # RQ1: tỉ số median(v1)/median(v2) > 1 nghĩa là v2 nhanh hơn
    rows = []
    for d in DISTS:
        g = m2[m2["dist"] == d]
        if g.empty:
            continue
        rows.append([DIST_VI[d]] + [f_sp(med(g, algo="naive", threads=p) / med(g, algo="path", threads=p))
                                    for p in ps])
    write_table(out, "tab_v1_vs_v2", ["Phân phối"] + [f"$p={p}$" for p in ps], rows,
                f"M2: median(v1)/median(v2), n = m = {f_n_plain(n2)}; > 1: v2 nhanh hon.")

    # băng thông hiệu dụng
    rows, groups = [], []
    for d in DISTS:
        g = m2[m2["dist"] == d]
        if g.empty:
            continue
        groups.append(len(rows))
        rows.append([DIST_VI[d], "1 (seq)", f_bw(col(g, "gbps", algo="seq")), ""])
        for p in ps:
            rows.append(["", str(p), f_bw(col(g, "gbps", algo="naive", threads=p)),
                         f_bw(col(g, "gbps", algo="path", threads=p))])
    for r in rows:   # dòng seq: một giá trị chung cho cả hai cột
        if r[1] == "1 (seq)":
            r[3] = r[2]
    write_table(out, "tab_bandwidth", ["Phân phối", "$p$", "v1 (GB/s)", "v2 (GB/s)"], rows,
                f"M2: 8(n+m) byte / median, n = m = {f_n_plain(n2)}; can duoi cua luu luong that.",
                align="lrrr", groups=groups)

    # cân bằng tải
    if lbs is not None and len(lbs):
        lb = lbs[lbs["tag"] == "M2"]
        lps = sorted(p for p in lb["threads"].unique() if p > 1)
        rows, groups = [], []
        for d in DISTS:
            g = lb[lb["dist"] == d]
            if g.empty:
                continue
            groups.append(len(rows))
            for i, p in enumerate(lps):
                r = [DIST_VI[d] if i == 0 else "", str(p)]
                for a in ("naive", "path"):
                    q = g[(g["algo"] == a) & (g["threads"] == p)]
                    if len(q):
                        r += [f_sp(q["imb_elems_median"].iloc[0]), f_sp(q["imb_time_median"].iloc[0]),
                              f_time(q["wait_ms_median"].iloc[0]) if "wait_ms_median" in q else "--"]
                    else:
                        r += ["--", "--", "--"]
                rows.append(r)
        hdr = ["Phân phối", "$p$", "$\\lambda_e$ v1", "$\\lambda_\\tau$ v1", "$W$ v1 (ms)",
               "$\\lambda_e$ v2", "$\\lambda_\\tau$ v2", "$W$ v2 (ms)"]
        write_table(out, "tab_loadbalance", hdr, rows,
                    "M2: lambda = max/mean theo luong (e: so phan tu, tau: thoi gian tron), "
                    "W = tong thoi gian cho; median qua cac lan do.",
                    align="lrrrrrrr", groups=groups)

    # phân rã thời gian tại p = L
    if raw is not None and len(raw):
        r2 = raw[(raw["tag"] == "M2") & (raw["correct"] == 1) & (raw["algo"] != "seq")]
        pL = L if L in r2["threads"].unique() else (max(r2["threads"]) if len(r2) else None)
        r2 = r2[r2["threads"] == pL]
        rows, groups = [], []
        for d in DISTS:
            g = r2[r2["dist"] == d]
            if g.empty:
                continue
            groups.append(len(rows))
            for i, a in enumerate(("naive", "path")):
                q = g[g["algo"] == a]
                tp, tc = q["t_partition_ms"].median(), q["t_compute_ms"].median()
                ta = (q["t_partition_ms"] + q["t_compute_ms"]).median()
                rows.append([DIST_VI[d] if i == 0 else "", "v1" if a == "naive" else "v2",
                             f_time(q["t_init_ms"].median()), f_time(tp), f_time(tc), f_time(ta),
                             f_pct(100 * tp / (tp + tc)) if tp + tc > 0 else "--"])
        write_table(out, "tab_breakdown",
                    ["Phân phối", "Bản", "$t_{init}$", "$t_{partition}$", "$t_{compute}$",
                     "$t_{alg}$", "partition (\\%)"], rows,
                    f"M2: median tung pha (ms), p = {pL}, n = m = {f_n_plain(n2)}.",
                    align="llrrrrr", groups=groups)


def tab_sort(s, out):
    s1 = s[s["tag"] == "S1"]
    if len(s1):
        rows, groups = [], []
        for d in DISTS:
            g = s1[s1["dist"] == d]
            if g.empty:
                continue
            groups.append(len(rows))
            for i, n in enumerate(sorted(g["n"].unique())):
                rows.append([DIST_VI[d] if i == 0 else "", f_n(n),
                             f_time(med(g, algo="ms_seq", n=n)), f_time(med(g, algo="ms_par", n=n)),
                             f_time(med(g, algo="std_sort", n=n)),
                             f_sp(col(g, "speedup", algo="ms_par", n=n))])
        par1 = s1[s1["algo"] == "ms_par"]
        p = int(par1["threads"].iloc[0]) if len(par1) else 0
        cut = int(par1["m"].iloc[0]) if len(par1) else 0
        write_table(out, "tab_sort_S1",
                    ["Phân phối", "$n$", "ms\\_seq (ms)", "ms\\_par (ms)", "std::sort (ms)", "$S$"],
                    rows, f"S1: median, p = {p}, cutoff = {cut}.", align="llrrrr", groups=groups)
    s2 = s[s["tag"] == "S2"]
    if len(s2):
        ps = sorted(s2[s2["algo"] == "ms_par"]["threads"].unique())
        rows = []
        for d in DISTS:
            g = s2[s2["dist"] == d]
            if g.empty:
                continue
            for i, p in enumerate(ps):
                rows.append([DIST_VI[d] if i == 0 else "", str(p),
                             f_time(med(g, algo="ms_par", threads=p)),
                             f_sp(col(g, "speedup", algo="ms_par", threads=p)),
                             f_sp(col(g, "efficiency", algo="ms_par", threads=p))])
        groups = list(range(0, len(rows), len(ps))) if ps else []
        write_table(out, "tab_sort_S2", ["Phân phối", "$p$", "ms\\_par (ms)", "$S$", "$E$"], rows,
                    f"S2: median, n = {f_n_plain(s2['n'].iloc[0])}.", align="lrrrr", groups=groups)
    s3 = s[s["tag"] == "S3"]
    if len(s3):
        rows = [[str(int(c)), f_time(col(s3, "median_ms", m=c)), f_time(col(s3, "iqr_ms", m=c)),
                 f_sp(col(s3, "speedup", m=c))] for c in sorted(s3["m"].unique())]
        write_table(out, "tab_cutoff_S3", ["cutoff", "median (ms)", "IQR (ms)", "$S$"], rows,
                    f"S3: ms_par, random, n = {f_n_plain(s3['n'].iloc[0])}, p = {int(s3['threads'].iloc[0])}.")


# ------------------------------------------------------------------ mô hình chi phí
def m2_runs(raw, lb):
    """Mỗi lần đo song song của M2 một dòng: t_alg, tổng, trung bình và lớn nhất của thời gian trộn tau_i (ms)."""
    key = ["algo", "dist", "n", "m", "threads", "run"]
    r = raw[(raw["tag"] == "M2") & (raw["correct"] == 1) & (raw["algo"] != "seq")].copy()
    r["t_alg"] = r["t_partition_ms"] + r["t_compute_ms"]
    g = lb[lb["tag"] == "M2"].groupby(key)["time_ms"].agg(tau_sum="sum", tau_mean="mean", tau_max="max")
    r = r[key + ["t_alg"]].merge(g.reset_index(), on=key)
    r["t_sync"] = r["t_alg"] - r["tau_max"]
    return r


def tab_model(dot, merge, sort, raw, lb, L, out):
    """Bảng cho các mô hình: chi phí đồng bộ, phân rã chi phí phụ, Karp-Flatt, giới hạn băng thông, Brent."""
    m2 = merge[merge["tag"] == "M2"] if merge is not None else None
    if raw is not None and lb is not None and m2 is not None and len(m2):
        r = m2_runs(raw, lb)
        ps = sorted(r["threads"].unique())
        rows = []
        for d in DISTS:
            for i, a in enumerate(("naive", "path")):
                q = r[(r["dist"] == d) & (r["algo"] == a)]
                cells = []
                for p in ps:
                    h = q[q["threads"] == p]
                    cells.append(f"{f_dec(2)(h['t_sync'].median())} ({f_pct(100 * (h['t_sync'] / h['t_alg']).median())})")
                rows.append([DIST_VI[d] if i == 0 else "", "v1" if a == "naive" else "v2"] + cells)
        write_table(out, "tab_sync", ["Phân phối", "Bản"] + [f"$p={p}$" for p in ps], rows,
                    "M2: median cua T_sync = t_alg - max tau_i (ms), trong ngoac: % cua t_alg.",
                    align="ll" + "r" * len(ps), groups=range(0, len(rows), 2))

        # p.T_p = T_seq + (tong tau_i - T_seq) + p.(max - mean) + p.T_sync, tính trên lần đo có t_alg là trung vị
        # nên các phần cộng lại đúng bằng 100% và phần đầu đúng bằng efficiency ở tab_merge_M2.
        P = [p for p in (L // 2, L) if p in ps]
        rows = []
        for d in DISTS:
            tseq = med(m2, algo="seq", dist=d)
            for i, a in enumerate(("naive", "path")):
                row = [DIST_VI[d] if i == 0 else "", "v1" if a == "naive" else "v2"]
                for p in P:
                    h = r[(r["dist"] == d) & (r["algo"] == a) & (r["threads"] == p)].sort_values("t_alg")
                    x = h.iloc[len(h) // 2]
                    cost = p * x["t_alg"]
                    row += [f_pct(100 * v / cost) for v in (
                        tseq, x["tau_sum"] - tseq, p * (x["tau_max"] - x["tau_mean"]), p * x["t_sync"])]
                rows.append(row)
        write_table(out, "tab_overhead",
                    ["Phân phối", "Bản"] + ["có ích", "phình", "lệch", "đồng bộ"] * len(P), rows,
                    f"M2, p = {P}: % cua p.T_p, lan do co t_alg la trung vi.",
                    align="ll" + "rrrr" * len(P), groups=range(0, len(rows), 2),
                    top=[("", 2)] + [(f"$p={p}$", 4) for p in P])

    # tỉ lệ tuần tự thực nghiệm Karp-Flatt: f = (1/S - 1/p) / (1 - 1/p)
    series = [(dot, "D2", "reduction", "random", "dot, reduction")]
    series += [(merge, "M2", "naive", "nearly_sorted", "merge v1, " + DIST_VI["nearly_sorted"])]
    series += [(merge, "M2", "path", d, "merge v2, " + DIST_VI[d]) for d in DISTS]
    series += [(sort, "S2", "ms_par", d, "merge sort, " + DIST_VI[d]) for d in DISTS]
    rows, ps = [], [2, 4, 8, L, 2 * L]
    for s, tag, a, d, lab in series:
        if s is None:
            continue
        g = s[s["tag"] == tag]
        S = [col(g, "speedup", algo=a, dist=d, threads=p) for p in ps]
        rows.append([lab] + [f_sp((1 / v - 1 / p) / (1 - 1 / p)) for v, p in zip(S, ps)])
    write_table(out, "tab_karp_flatt", ["Bài, dữ liệu"] + [f"$p={p}$" for p in ps], rows,
                "D2, M2, S2: f = (1/S - 1/p)/(1 - 1/p), S = ti so trung vi.")

    # giới hạn băng thông: T_mem = Q/B với Q là số byte qua RAM (merge: 12 byte/phần tử, kể cả write-allocate)
    if dot is not None and m2 is not None and len(m2):
        d2 = dot[dot["tag"] == "D2"]
        B = d2["gbps"].max()
        items = [("dot, reduction", d2, "reduction", "random", 16 * float(d2["n"].iloc[0]))]
        items += [("merge v2, " + DIST_VI[d], m2, "path", d, 12 * float(m2["n"].iloc[0] + m2["m"].iloc[0]))
                  for d in DISTS]
        rows = []
        for lab, s, a, d, byte in items:
            tseq = med(s, algo="seq", dist=d)
            tmem = byte / B / 1e6                        # GB/s = 1e6 byte/ms
            par = s[(s["algo"] == a) & (s["dist"] == d) & (s["threads"] > 1)]
            rows.append([lab, f_time(tseq), f_dec(2)(byte / 1e9), f_time(tmem), f_dec(1)(tseq / tmem),
                         f_sp(par["speedup"].max())])
        write_table(out, "tab_mem_bound",
                    ["Bài, dữ liệu", "$T_{seq}$ (ms)", "$Q$ (GB)", "$T_{mem}$ (ms)", "$S_{mem}$", "$S$ đo lớn nhất"],
                    rows, f"D2, M2: T_mem = Q/B voi B = {B:.1f} GB/s (dot, reduction, lon nhat); S_mem = T_seq/T_mem.")

    # work-span của merge sort: T_1/n = log2(n/32), T_inf/n = (log2 p + 2)/p, cận dưới S >= T_1/(T_1/p + T_inf)
    if sort is not None and len(sort[sort["tag"] == "S2"]):
        s2 = sort[sort["tag"] == "S2"]
        n = int(s2["n"].iloc[0])
        w = math.log2(n / 32)
        rows = []
        for p in ps:
            span = (math.log2(p) + 2) / p
            rows.append([str(p), f_dec(3)(span), f_dec(1)(w / span), f_dec(1)(w / (w / p + span))] +
                        [f_sp(col(s2, "speedup", algo="ms_par", dist=d, threads=p)) for d in DISTS])
        write_table(out, "tab_brent",
                    ["$p$", "$T_\\infty/n$", "$T_1/T_\\infty$", "cận dưới $S$"] +
                    [DIST_VI[d] for d in DISTS], rows,
                    f"S2: n = {f_n_plain(n)}, T_1/n = log2(n/32) = {w:.1f}.", align="r" * 7,
                    top=[("", 1), ("Lý thuyết", 3), ("$S$ đo", 3)])


# ------------------------------------------------------------------ main
def main():
    global DEC
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--root", default="results")
    ap.add_argument("--decimal", default=",", help="dau thap phan trong file .tex (mac dinh ',')")
    a = ap.parse_args()
    DEC = a.decimal
    summ, out = os.path.join(a.root, "summary"), os.path.join(a.root, "tables")
    os.makedirs(out, exist_ok=True)

    def load(path):
        return pd.read_csv(path) if os.path.exists(path) else None

    env_path = os.path.join(a.root, "env.json")
    env = json.load(open(env_path, encoding="utf-8")) if os.path.exists(env_path) else {}
    L = int(env.get("logical_cores") or 0)
    if env:
        tab_env(env, out)
    else:
        print(f"tables: bo qua tab_env (chua co {env_path})")
    dot, merge, sort = (load(os.path.join(summ, f"{p}_summary.csv")) for p in ("dot", "merge", "sort"))
    lbs = load(os.path.join(summ, "loadbalance_summary.csv"))
    raw = load(os.path.join(a.root, "raw", "merge.csv"))
    if dot is not None:
        tab_dot(dot, out)
    if merge is not None:
        tab_merge(merge, lbs, raw, L, out)
    if sort is not None:
        tab_sort(sort, out)
    tab_model(dot, merge, sort, raw, load(os.path.join(a.root, "raw", "loadbalance.csv")), L, out)
    if dot is None and merge is None and sort is None:
        raise SystemExit("tables: chua co file summary nao. Chay summarize.py truoc.")
    print(f"tables: xong, xem {out}/")


if __name__ == "__main__":
    np.seterr(all="ignore")
    main()
