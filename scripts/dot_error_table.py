#!/usr/bin/env python3
"""dot_error_table.py - Bảng sai số làm tròn của tích vô hướng cho mục 1.5. Chủ sở hữu: Người 1.

Đọc results/raw/dot_error.csv (do bin/dot_error sinh), ghi results/tables/tab_dot_error.tex và .csv.
Chạy từ thư mục gốc repo:  python3 scripts/dot_error_table.py
Mỗi ô là sai số tương đối LỚN NHẤT qua 3 lần chạy, với n = 1e8.
"""
import os
import sys

import pandas as pd

ROOT = sys.argv[1] if len(sys.argv) > 1 else "results"
src = os.path.join(ROOT, "raw", "dot_error.csv")
out = os.path.join(ROOT, "tables")
os.makedirs(out, exist_ok=True)

d = pd.read_csv(src, float_precision="round_trip")  # đọc đúng tới bit cuối, nếu không nunique gộp hai số lệch 1 ulp
N = int(d.n.max())
d = d[d.n == N]
g = d.groupby(["dist", "algo", "threads"]).agg(err=("rel_err", "max"), nres=("result", "nunique")).reset_index()


def sci(e):
    """1.6e-14 -> $1{,}6\\cdot 10^{-14}$"""
    m, ex = f"{e:.1e}".split("e")
    return f"${m.replace('.', '{,}')}\\cdot 10^{{{int(ex)}}}$"


cols = [("random01", "reduction"), ("random01", "partial_pad"), ("signed", "reduction"), ("signed", "partial_pad")]
threads = sorted(g.threads.unique())
rows, plain = [], []
for p in threads:
    r, c = [str(p)], [p]
    for dist, algo in cols:
        x = g[(g.dist == dist) & (g.algo == algo) & (g.threads == p)]
        e = float(x.err.iloc[0])
        star = "$^{*}$" if int(x.nres.iloc[0]) > 1 else ""
        r.append(sci(e) + star)
        c.append(e)
    rows.append(r)
    plain.append(c)
seq = [g[(g.dist == dist) & (g.algo == "seq")].err.iloc[0] for dist, _ in cols]
rows.insert(0, ["seq"] + [sci(e) for e in seq])
plain.insert(0, ["seq"] + list(seq))

cond = d.groupby("dist").cond.first()
with open(os.path.join(out, "tab_dot_error.tex"), "w", encoding="utf-8") as f:
    f.write("% tab_dot_error.tex - sinh boi scripts/dot_error_table.py, KHONG sua tay. "
            f"n = {N:.0e}, sai so tuong doi lon nhat qua 3 lan chay.\n")
    f.write("\\begin{tabular}{rllll}\n\\toprule\n")
    f.write(" & \\multicolumn{2}{c}{random01 ($\\kappa = "
            + f"{cond['random01']:.0f}".replace(".", "{,}") + "$)} & \\multicolumn{2}{c}{signed ($\\kappa \\approx "
            + f"{cond['signed']:.0f}" + "$)} \\\\\n")
    f.write("\\cmidrule(lr){2-3}\\cmidrule(lr){4-5}\n")
    f.write("$p$ & reduction & partial\\_pad & reduction & partial\\_pad \\\\\n\\midrule\n")
    for r in rows:
        f.write(" & ".join(r) + " \\\\\n")
    f.write("\\bottomrule\n\\end{tabular}\n")
pd.DataFrame(plain, columns=["p"] + [f"{a}_{b}" for a, b in cols]).to_csv(
    os.path.join(out, "tab_dot_error.csv"), index=False)
print("tables: tab_dot_error xong")
