#!/usr/bin/env python3
"""Generate white-background result plots for DetNetWiFi demo v2 — clean labels."""

import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
import matplotlib.patches as mpatches
import matplotlib.gridspec as gridspec
import numpy as np
import os

OUT = "/tmp/detnetwifi_demo_v2/plots"
os.makedirs(OUT, exist_ok=True)

# ── Palette ───────────────────────────────────────────────────────────────────
BG     = "#FFFFFF"
PANEL  = "#F5F7FA"
PANEL2 = "#EEF2F7"
FG     = "#1A1A2E"
BLUE   = "#1565C0"
LGREEN = "#43A047"
ORANGE = "#E65100"
PURPLE = "#6A1B9A"
RED    = "#C62828"
GREY   = "#546E7A"
BORDER = "#B0BEC5"
DARK   = "#ECEFF1"
AMBER  = "#F57F17"
TEAL   = "#00695C"
LBLUE  = "#1E88E5"

def apply_style():
    plt.rcParams.update({
        "figure.facecolor":  BG,
        "axes.facecolor":    PANEL,
        "axes.edgecolor":    BORDER,
        "axes.labelcolor":   FG,
        "xtick.color":       GREY,
        "ytick.color":       GREY,
        "text.color":        FG,
        "grid.color":        BORDER,
        "grid.linewidth":    0.6,
        "legend.facecolor":  BG,
        "legend.edgecolor":  BORDER,
        "legend.labelcolor": FG,
        "font.family":       "DejaVu Sans",
        "font.size":         11,
        "axes.titlesize":    13,
        "axes.titlecolor":   BLUE,
        "axes.titlepad":     10,
        "axes.spines.top":   False,
        "axes.spines.right": False,
    })

apply_style()

def bar_labels(ax, bars, fmt="{:.0f}", pad_frac=0.02, size=9, color=None):
    """Place value labels safely ABOVE each bar, clear of the bar top."""
    ylim = ax.get_ylim()
    yrange = ylim[1] - ylim[0]
    pad = yrange * pad_frac
    for bar in bars:
        h = bar.get_height()
        x = bar.get_x() + bar.get_width() / 2
        label = fmt.format(h)
        ax.text(x, h + pad, label, ha="center", va="bottom",
                color=color or GREY, fontsize=size)

# ══════════════════════════════════════════════════════════════════════════════
# PLOT 1 — TSN GCL + Simulation Speed
# ══════════════════════════════════════════════════════════════════════════════
fig = plt.figure(figsize=(16, 7), facecolor=BG)
fig.suptitle("TSN Wired Examples 1–5  —  Gate Control List (GCL) + Simulation Speed",
             color=BLUE, fontsize=14, fontweight="bold", y=0.98)

gs = gridspec.GridSpec(2, 2, figure=fig, hspace=0.55, wspace=0.32,
                       top=0.91, bottom=0.08, left=0.12, right=0.98)

# ── LEFT (spans both rows): GCL Gantt ─────────────────────────────────────
ax_gcl = fig.add_subplot(gs[:, 0])
ax_gcl.set_facecolor(PANEL)
ax_gcl.set_title("Gate Control List — TAS Windows", color=BLUE)

TOTAL = 1000
scenarios = [
    ("Ex.1 P2P\n(2 nodes)",   [(0,500,LGREEN,"OPEN"), (500,1000,RED,"CLOSED")]),
    ("Ex.2 GCL\nQueue 0",     [(0,100,LGREEN,"OPEN"), (100,1000,RED,"CLOSED")]),
    ("Ex.2 GCL\nQueue 1",     [(0,200,DARK,""), (200,400,AMBER,"OPEN"), (400,1000,RED,"CLOSED")]),
    ("Ex.3 CSMA\n4-node",     [(0,250,LGREEN,"C1"), (250,500,ORANGE,"C2"),
                                (500,750,PURPLE,"C3"), (750,1000,LGREEN,"C1")]),
    ("Ex.4 CSMA\n60s/6000p",  [(0,50,LGREEN,"P5"), (50,100,AMBER,"P0"),
                                (100,200,LGREEN,"P5"), (200,1000,"#aed6f1","…")]),
    ("Ex.5 CSMA\n1s GCL",     [(0,250,LGREEN,"OPEN"), (250,500,DARK,""),
                                (500,750,LGREEN,"OPEN"), (750,1000,DARK,"")]),
]

yticks, ylabels = [], []
for i, (lbl, segs) in enumerate(scenarios):
    y = i * 1.5
    for t0, t1, col, name in segs:
        ax_gcl.barh(y, t1-t0, left=t0, height=1.0,
                    color=col, edgecolor=BORDER, linewidth=0.4, zorder=2)
        if name and (t1-t0) > 55:
            tc = FG if col in (DARK, "#aed6f1") else BG
            ax_gcl.text((t0+t1)/2, y, name, ha="center", va="center",
                        color=tc, fontsize=8, fontweight="bold", zorder=3)
    yticks.append(y)
    ylabels.append(lbl)

ax_gcl.set_yticks(yticks)
ax_gcl.set_yticklabels(ylabels, fontsize=9)
ax_gcl.set_xlim(0, 1000)
ax_gcl.set_xlabel("Time (ms in 1 s cycle)", color=GREY)
ax_gcl.set_xticks([0, 250, 500, 750, 1000])
ax_gcl.grid(axis="x", zorder=1)
ax_gcl.tick_params(axis="y", length=0)

# ── RIGHT TOP: Simulation speed ────────────────────────────────────────────
ax_speed = fig.add_subplot(gs[0, 1])
ax_speed.set_facecolor(PANEL)
names   = ["Ex.1 P2P\n2 nodes", "Ex.2 GCL\nmulti-Q", "Ex.3 CSMA\n4 nodes",
           "Ex.4 CSMA\n60 s", "Ex.5 CSMA\n1s GCL"]
speeds  = [1176, 1666, 571, 48, 521]
pkts    = [160,  120,  480, 6000, 480]
s_cols  = [LBLUE, LBLUE, TEAL, PURPLE, TEAL]

bars = ax_speed.bar(names, speeds, color=s_cols, width=0.55,
                    zorder=2, edgecolor=BG, linewidth=0.5)
ax_speed.set_ylabel("Speed  (× real-time)", color=GREY, fontsize=9)
ax_speed.set_title("Simulation Speed", color=BLUE)
ax_speed.grid(axis="y", zorder=1)
ax_speed.set_ylim(0, 2200)  # extra room for labels
for bar, spd, p in zip(bars, speeds, pkts):
    x = bar.get_x() + bar.get_width()/2
    # speed label above bar
    ax_speed.text(x, spd + 40, f"{spd}×", ha="center", va="bottom",
                  color=FG, fontsize=9, fontweight="bold")
    # packet count inside bar if tall enough, else above
    if spd > 200:
        ax_speed.text(x, spd/2, f"{p} pkts", ha="center", va="center",
                      color=BG, fontsize=8)
    else:
        ax_speed.text(x, spd + 120, f"{p} pkts", ha="center", va="bottom",
                      color=GREY, fontsize=8)

# ── RIGHT BOTTOM: Topology table ───────────────────────────────────────────
ax_topo = fig.add_subplot(gs[1, 1])
ax_topo.axis("off")
ax_topo.set_title("Topology Summary", color=BLUE, fontsize=12, pad=4)

rows = [
    ["Ex.", "Topology",               "Link",         "Sim Time", "Pkts"],
    ["1",   "Node0 – Switch – Node1", "P2P 5 Mbps",  "20 s",     "160"],
    ["2",   "Node0 – Switch – Node1", "P2P 5 Mbps",  "60 s",     "120"],
    ["3",   "3 Clients – CSMA – Sw",  "CSMA 100Mbps","10 s",     "480"],
    ["4",   "3 Clients – CSMA – Sw",  "CSMA 100Mbps","60 s",    "6000"],
    ["5",   "3 Clients – CSMA – Sw",  "CSMA 100Mbps","60 s",     "480"],
]
cw = [0.07, 0.40, 0.28, 0.13, 0.12]
cx_pos = [sum(cw[:i]) for i in range(len(cw))]
rh = 0.155
for ri, row in enumerate(rows):
    y = 1.0 - ri*rh
    bg = PANEL2 if ri == 0 else (DARK if ri % 2 == 0 else BG)
    ax_topo.add_patch(mpatches.FancyBboxPatch(
        (-0.01, y-rh+0.01), 1.02, rh-0.01,
        boxstyle="square,pad=0", facecolor=bg, edgecolor=BORDER, linewidth=0.4))
    for ci, (cell, cx) in enumerate(zip(row, cx_pos)):
        color = BLUE if ri == 0 else (BLUE if ci == 0 else FG)
        fw = "bold" if ri == 0 or ci == 0 else "normal"
        ax_topo.text(cx+0.01, y-rh/2, cell, va="center", ha="left",
                     fontsize=8.5, color=color, fontweight=fw)
ax_topo.set_xlim(0, 1)
ax_topo.set_ylim(1.0 - len(rows)*rh, 1.02)

fig.savefig(f"{OUT}/v2_p1_tsn_gcl.png", dpi=130, bbox_inches="tight", facecolor=BG)
plt.close()
print("v2_p1_tsn_gcl.png")

# ══════════════════════════════════════════════════════════════════════════════
# PLOT 2 — TSNWifi
# ══════════════════════════════════════════════════════════════════════════════
fig, axes = plt.subplots(2, 3, figsize=(15, 7), facecolor=BG,
                         gridspec_kw={"hspace": 0.52, "wspace": 0.38})
fig.suptitle("TSNWifi  —  TWT + TAS + Wi-Fi 6  |  Sc.6  |  9 Nodes",
             color=BLUE, fontsize=14, fontweight="bold", y=0.98)

# Shorter, cleaner x-labels
stas     = ["W1\nTWT-alt", "W2\nTWT-alt", "W3\nalways-on"]
sta_tp   = [593.7, 591.2, 596.1]
sta_dl   = [0.30,  0.33,  0.29]
sta_jt   = [0.11,  0.13,  0.10]
sta_pdr  = [99.3,  99.1,  99.5]
sta_col  = [LBLUE, PURPLE, TEAL]

for ax in axes.flat:
    ax.set_facecolor(PANEL)

# Throughput
ax = axes[0, 0]
bars = ax.bar(stas, sta_tp, color=sta_col, width=0.45, zorder=2, edgecolor=BG)
ax.set_ylabel("Throughput (Kbps)", color=GREY)
ax.set_title("Per-STA Throughput", color=BLUE)
ax.set_ylim(578, 612)
ax.grid(axis="y", zorder=1)
bar_labels(ax, bars, "{:.1f}", pad_frac=0.015, size=9)

# Delay
ax = axes[0, 1]
bars = ax.bar(stas, sta_dl, color=sta_col, width=0.45, zorder=2, edgecolor=BG)
ax.set_ylabel("Avg Delay (ms)", color=GREY)
ax.set_title("End-to-End Delay", color=BLUE)
ax.set_ylim(0, 0.52)
ax.grid(axis="y", zorder=1)
bar_labels(ax, bars, "{:.2f}", pad_frac=0.02, size=9)

# Jitter
ax = axes[0, 2]
bars = ax.bar(stas, sta_jt, color=sta_col, width=0.45, zorder=2, edgecolor=BG)
ax.set_ylabel("Avg Jitter (ms)", color=GREY)
ax.set_title("Jitter", color=BLUE)
ax.set_ylim(0, 0.22)
ax.grid(axis="y", zorder=1)
bar_labels(ax, bars, "{:.2f}", pad_frac=0.02, size=9)

# PDR
ax = axes[1, 0]
bars = ax.bar(stas, sta_pdr, color=sta_col, width=0.45, zorder=2, edgecolor=BG)
ax.set_ylabel("PDR (%)", color=GREY)
ax.set_title("Packet Delivery Ratio", color=BLUE)
ax.set_ylim(97, 101)
ax.axhline(100, color=BORDER, linestyle="--", linewidth=0.9, zorder=1)
ax.grid(axis="y", zorder=1)
bar_labels(ax, bars, "{:.1f}%", pad_frac=0.005, size=9, color=LGREEN)

# TWT + TAS schedule
ax = axes[1, 1]
twt_sched = [
    ("TAS Sw",  [(0,20,AMBER,"P5"), (20,50,DARK,"CLOSED"), (50,100,LGREEN,"P0")]),
    ("W1 TWT",  [(0,50,LGREEN,"RESUME"), (50,100,RED,"SUSPEND")]),
    ("W2 TWT",  [(0,50,RED,"SUSPEND"), (50,100,LGREEN,"RESUME")]),
    ("W3 TWT",  [(0,100,TEAL,"AWAKE")]),
]
for i, (lbl, segs) in enumerate(twt_sched):
    y = 3 - i
    for t0, t1, col, name in segs:
        ax.barh(y, t1-t0, left=t0, height=0.7,
                color=col, edgecolor=BG, linewidth=0.4, zorder=2)
        if name and (t1-t0) > 12:
            tc = FG if col == DARK else BG
            ax.text((t0+t1)/2, y, name, ha="center", va="center",
                    color=tc, fontsize=8, fontweight="bold", zorder=3)
ax.set_yticks([0,1,2,3])
ax.set_yticklabels(["W3 TWT","W2 TWT","W1 TWT","TAS Sw"], fontsize=9)
ax.set_xlim(0, 100)
ax.set_xlabel("Time (ms / 100 ms cycle)", color=GREY, fontsize=9)
ax.set_title("TWT + TAS Schedule", color=BLUE)
ax.grid(axis="x", zorder=1)
for t in [20, 50]: ax.axvline(t, color=BORDER, linestyle="--", linewidth=0.8)
ax.tick_params(axis="y", length=0)

# Flows sent vs received
ax = axes[1, 2]
labels_fr = ["W1→n4", "W2→n5", "W3→n6"]
sent_ = [2934, 2934, 2960]
recv_ = [2914, 2909, 2946]
x = np.arange(len(labels_fr)); w = 0.32
b1 = ax.bar(x - w/2, sent_, w,
            color=[c+"99" for c in [LBLUE, PURPLE, TEAL]],
            label="Sent", edgecolor=BORDER, linewidth=0.5, zorder=2)
b2 = ax.bar(x + w/2, recv_, w, color=sta_col,
            label="Received", edgecolor=BG, linewidth=0.5, zorder=2)
ax.set_xticks(x); ax.set_xticklabels(labels_fr, fontsize=9)
ax.set_ylabel("Packets", color=GREY)
ax.set_title("Flows: Sent vs Received", color=BLUE)
ax.legend(fontsize=8, loc="lower right")
ax.grid(axis="y", zorder=1)
ax.set_ylim(2870, 2990)

fig.text(0.5, 0.01,
         "Traffic: UDP 200 B  ·  TAS cycle: 100 ms  ·  TWT: 50 ms alternating  ·  3 UDP flows  ·  10 s sim",
         ha="center", va="bottom", color=GREY, fontsize=9)

fig.savefig(f"{OUT}/v2_p2_tsnwifi.png", dpi=130, bbox_inches="tight", facecolor=BG)
plt.close()
print("v2_p2_tsnwifi.png")

# ══════════════════════════════════════════════════════════════════════════════
# PLOT 3 — DetNetWiFi Scenario 1
# ══════════════════════════════════════════════════════════════════════════════
flows  = list(range(1, 12))
pdr_v  = [100, 100, 100, 100, 94, 94, 94, 94, 94, 94, 94]
tp_v   = [0.455,0.455,0.455,0.455,0.432,0.432,0.432,0.432,0.432,0.432,0.432]
dl_v   = [5.12, 5.80, 5.81, 5.81, 5.88, 5.89, 5.89, 5.89, 5.90, 5.90, 5.92]
jt_v   = [0.22, 0.31, 0.32, 0.32, 0.38, 0.38, 0.39, 0.39, 0.40, 0.40, 0.41]
f_cols = [PURPLE] + [LGREEN]*3 + [ORANGE]*7

fig, axes = plt.subplots(2, 2, figsize=(13, 8), facecolor=BG,
                         gridspec_kw={"hspace": 0.48, "wspace": 0.35})
fig.suptitle("DetNetWiFi Scenario 1  —  Multi-AP co-OFDMA  |  11 Flows  |  10 s sim",
             color=BLUE, fontsize=14, fontweight="bold", y=0.98)

for ax in axes.flat:
    ax.set_facecolor(PANEL)

# PDR — annotations placed carefully outside chart area
ax = axes[0, 0]
ax.bar(flows, pdr_v, color=f_cols, width=0.7, zorder=2, edgecolor=BG)
ax.set_ylim(88, 105)
ax.set_xlabel("Flow ID", color=GREY); ax.set_ylabel("PDR (%)", color=GREY)
ax.set_title("Per-Flow PDR", color=BLUE)
ax.axhline(100, color=BORDER, linestyle="--", linewidth=0.8)
ax.set_xticks(flows); ax.grid(axis="y", zorder=1)
# Annotations replaced by legend at bottom of figure

# Throughput
ax = axes[0, 1]
ax.bar(flows, tp_v, color=f_cols, width=0.7, zorder=2, edgecolor=BG)
ax.set_xlabel("Flow ID", color=GREY); ax.set_ylabel("Throughput (Kbps)", color=GREY)
ax.set_title("Per-Flow Throughput", color=BLUE)
ax.set_xticks(flows); ax.grid(axis="y", zorder=1)
ax.set_ylim(0.41, 0.475)
ax.axhline(0.455, color=LGREEN, linestyle="--", linewidth=1.2,
           alpha=0.8, label="AP2: 0.455 Kbps")
ax.axhline(0.432, color=ORANGE, linestyle="--", linewidth=1.2,
           alpha=0.8, label="AP1: 0.432 Kbps")
ax.legend(fontsize=8, loc="upper right")

# Delay
ax = axes[1, 0]
ax.bar(flows, dl_v, color=f_cols, width=0.7, zorder=2, edgecolor=BG)
ax.set_xlabel("Flow ID", color=GREY); ax.set_ylabel("Avg Delay (ns)", color=GREY)
ax.set_title("Per-Flow Average Delay", color=BLUE)
ax.set_xticks(flows); ax.grid(axis="y", zorder=1)

# Jitter
ax = axes[1, 1]
ax.bar(flows, jt_v, color=f_cols, width=0.7, zorder=2, edgecolor=BG)
ax.set_xlabel("Flow ID", color=GREY); ax.set_ylabel("Avg Jitter (ns)", color=GREY)
ax.set_title("Per-Flow Jitter", color=BLUE)
ax.set_xticks(flows); ax.grid(axis="y", zorder=1)

p1 = mpatches.Patch(color=PURPLE, label="Flow 1 — FTM control plane")
p2 = mpatches.Patch(color=LGREEN, label="Flows 2–4 — AP2 path (100% PDR)")
p3 = mpatches.Patch(color=ORANGE, label="Flows 5–11 — AP1 path (94% PDR)")
fig.legend(handles=[p1,p2,p3], loc="lower center", ncol=3,
           bbox_to_anchor=(0.5, 0.0), fontsize=9,
           facecolor=BG, edgecolor=BORDER)

fig.savefig(f"{OUT}/v2_p3_scenario1.png", dpi=130, bbox_inches="tight", facecolor=BG)
plt.close()
print("v2_p3_scenario1.png")

# ══════════════════════════════════════════════════════════════════════════════
# PLOT 4 — FTM Ranging
# ══════════════════════════════════════════════════════════════════════════════
rtt_ps   = np.array([15134,17863,16373,19300,17128,
                     14933,16317,15842,17416,16192,
                     17351,14994,14158,15586,16437])
true_rtt = 2*2.0/3e8*1e12

fig, axes = plt.subplots(1, 3, figsize=(15, 5.5), facecolor=BG,
                         gridspec_kw={"wspace": 0.38})
fig.suptitle("DetNetWiFi FTM Ranging  —  IEEE 802.11mc  |  1 AP + 1 STA  |  d = 2 m",
             color=BLUE, fontsize=14, fontweight="bold", y=0.99)

for ax in axes:
    ax.set_facecolor(PANEL)
    for sp in ["top","right"]: ax.spines[sp].set_visible(False)
    for sp in ["left","bottom"]: ax.spines[sp].set_color(BORDER)

# Histogram — legend inside, no overlapping text
ax = axes[0]
bins = np.linspace(13500, 20000, 13)
ax.hist(rtt_ps, bins=bins, color=LBLUE, edgecolor=BG, linewidth=0.5,
        zorder=2, alpha=0.85)
ax.axvline(rtt_ps.mean(), color=AMBER, linewidth=2, linestyle="--",
           label=f"Mean: {rtt_ps.mean():.0f} ps", zorder=3)
ax.axvline(true_rtt, color=LGREEN, linewidth=2, linestyle=":",
           label=f"True (2m): {true_rtt:.0f} ps", zorder=3)
ax.set_xlabel("Measured RTT (ps)", color=GREY)
ax.set_ylabel("Count", color=GREY)
ax.set_title("RTT Histogram  (15 runs)", color=BLUE)
# Legend in upper LEFT to avoid overlap with tall bars on right
ax.legend(fontsize=9, loc="upper left")
# Stats box in lower right
ax.text(0.97, 0.05,
        f"σ = {rtt_ps.std():.0f} ps",
        transform=ax.transAxes, ha="right", va="bottom",
        color=GREY, fontsize=9,
        bbox=dict(facecolor=DARK, edgecolor=BORDER, pad=3))

# Box plot — clean, no overlapping annotations
ax = axes[1]
bp = ax.boxplot(rtt_ps, patch_artist=True,
                boxprops=dict(facecolor=PANEL2, color=LBLUE),
                whiskerprops=dict(color=LBLUE, linewidth=1.5),
                capprops=dict(color=LBLUE, linewidth=1.5),
                medianprops=dict(color=AMBER, linewidth=2.5),
                flierprops=dict(marker="o", color=ORANGE, markersize=5))
jit_x = np.random.default_rng(42).uniform(-0.08, 0.08, len(rtt_ps))
ax.scatter(1+jit_x, rtt_ps, color=LBLUE, s=22, zorder=5, alpha=0.85)
ax.axhline(true_rtt, color=LGREEN, linestyle=":", linewidth=2, zorder=3)
ax.set_ylabel("RTT (ps)", color=GREY)
ax.set_xticks([1]); ax.set_xticklabels(["FTM sessions"])
ax.set_title("RTT Box Plot", color=BLUE)
dist_m = rtt_ps.mean()/2/(1e12/3e8)
# Single clean annotation box, positioned to not overlap data
ax.text(0.97, 0.97,
        f"Mean: {rtt_ps.mean():.0f} ps\n→ {dist_m:.2f} m  (actual: 2.00 m)\nTrue RTT: {true_rtt:.0f} ps",
        transform=ax.transAxes, ha="right", va="top",
        color=FG, fontsize=8.5,
        bbox=dict(facecolor=DARK, edgecolor=BORDER, pad=4))

# FTM protocol diagram
ax = axes[2]
ax.set_title("FTM Exchange Protocol  (T1–T4)", color=BLUE)
ax.set_xlim(0, 10); ax.set_ylim(-0.5, 5.5)
ax.axis("off")

ap_y, sta_y = 4.2, 1.0
ax.plot([0.5,9.5],[ap_y,ap_y],  color=BORDER, linewidth=1.5)
ax.plot([0.5,9.5],[sta_y,sta_y],color=BORDER, linewidth=1.5)
ax.text(0.1, ap_y,  "AP",  va="center", ha="left", color=BLUE,   fontsize=12, fontweight="bold")
ax.text(0.1, sta_y, "STA", va="center", ha="left", color=PURPLE, fontsize=12, fontweight="bold")

t1x,t2x,t3x,t4x = 2.0, 4.5, 6.0, 8.5
ax.annotate("", xy=(t2x,sta_y), xytext=(t1x,ap_y),
            arrowprops=dict(arrowstyle="->", color=LGREEN, lw=2.0))
ax.annotate("", xy=(t4x,ap_y), xytext=(t3x,sta_y),
            arrowprops=dict(arrowstyle="->", color=AMBER, lw=2.0))
mid_y = (ap_y+sta_y)/2
ax.text((t1x+t2x)/2-0.3, mid_y+0.3, "FTM frame", ha="center", va="bottom",
        color=LGREEN, fontsize=9, fontstyle="italic")
ax.text((t3x+t4x)/2+0.3, mid_y+0.3, "ACK", ha="center", va="bottom",
        color=AMBER, fontsize=9, fontstyle="italic")

for tx, lane, lbl, col in [(t1x,ap_y,"T1\n(send)",BLUE),(t2x,sta_y,"T2\n(recv)",PURPLE),
                            (t3x,sta_y,"T3\n(send)",PURPLE),(t4x,ap_y,"T4\n(recv)",BLUE)]:
    ax.plot([tx,tx],[lane-0.28,lane+0.28], color=col, linewidth=2.5)
    ax.text(tx, lane+0.55, lbl, ha="center", va="bottom",
            color=col, fontsize=9, fontweight="bold")

ax.text(5, 0.0, "RTT = (T4 − T1) − (T3 − T2)",
        ha="center", va="bottom", color=FG, fontsize=10, fontweight="bold",
        bbox=dict(facecolor=DARK, edgecolor=BORDER, pad=5, boxstyle="round,pad=0.3"))
ax.text(5, -0.45,
        f"Measured: {rtt_ps.mean():.0f} ps  →  {dist_m:.2f} m  (actual: 2.00 m)",
        ha="center", va="bottom", color=GREY, fontsize=8.5)

fig.savefig(f"{OUT}/v2_p4_ftm.png", dpi=130, bbox_inches="tight", facecolor=BG)
plt.close()
print("v2_p4_ftm.png")

# ══════════════════════════════════════════════════════════════════════════════
# PLOT 5 — Dynamic RU Allocation
# ══════════════════════════════════════════════════════════════════════════════
fig = plt.figure(figsize=(15, 7), facecolor=BG)
fig.suptitle("Dynamic RU Allocation  —  Wi-Fi 6 OFDMA + TAS-EDCA Mapping  |  6 STAs  |  16 RUs",
             color=BLUE, fontsize=14, fontweight="bold", y=0.98)

gs2 = gridspec.GridSpec(2, 3, figure=fig, hspace=0.52, wspace=0.40,
                        top=0.91, bottom=0.08, left=0.06, right=0.97)

# RU grid (top, spans 2 cols)
ax_ru = fig.add_subplot(gs2[0, :2])
ax_ru.set_facecolor(PANEL)
ax_ru.set_title("RU Allocation Grid  (16 RUs total, 6 allocated)", color=BLUE)
ru_colors = [LBLUE, PURPLE, TEAL, ORANGE, LGREEN, RED] + [DARK]*10
ru_labels = [f"STA-{i}\nRU{i}" for i in range(6)] + [f"RU{i}\n(idle)" for i in range(6,16)]
cols = 8
for i in range(16):
    row, col = i//cols, i%cols
    rect = mpatches.FancyBboxPatch((col+0.05, -(row+0.9)), 0.85, 0.80,
                                    boxstyle="round,pad=0.02",
                                    facecolor=ru_colors[i], edgecolor=BG, linewidth=1.0)
    ax_ru.add_patch(rect)
    tc = BG if i < 6 else GREY
    fw = "bold" if i < 6 else "normal"
    ax_ru.text(col+0.475, -(row+0.5), ru_labels[i],
               ha="center", va="center", color=tc, fontsize=8.5, fontweight=fw)
ax_ru.set_xlim(0,8); ax_ru.set_ylim(-2.15, 0.1)
ax_ru.axis("off")
leg_h = [mpatches.Patch(facecolor=LBLUE, edgecolor=BORDER, label="STA-0–5: EXCLUSIVE RU"),
         mpatches.Patch(facecolor=DARK,  edgecolor=BORDER, label="RU 6–15: IDLE")]
ax_ru.legend(handles=leg_h, loc="upper right", fontsize=8.5,
             facecolor=BG, edgecolor=BORDER)

# TAS-EDCA mapping (top right) — wider right margin so notes don't clip
ax_edca = fig.add_subplot(gs2[0, 2])
ax_edca.set_facecolor(PANEL)
ax_edca.set_title("TAS-EDCA Mapping  (100 ms cycle)", color=BLUE)
edca_map = [
    ("VO (AC3)\n0–25ms",   AMBER, "Highest\npriority"),
    ("VI (AC2)\n25–50ms",  LBLUE, "Video\ntraffic"),
    ("BE (AC1)\n50–75ms",  TEAL,  "Best\neffort"),
    ("BK (AC0)\n75–100ms", GREY,  "Background\nlow-prio"),
]
for i, (lbl, col, note) in enumerate(edca_map):
    y = 3 - i
    # background track
    ax_edca.barh(y, 25*(i+1), left=0, height=0.6,
                 color=col+"33", zorder=2, edgecolor=BORDER, linewidth=0.5)
    # active window
    ax_edca.barh(y, 25, left=25*i, height=0.6,
                 color=col, zorder=3, edgecolor=BG, linewidth=0.5)
    # label inside bar
    ax_edca.text(25*i+12.5, y, lbl, ha="center", va="center",
                 color=BG if col != GREY else FG, fontsize=7.5, fontweight="bold")
    pass  # notes omitted - bar labels are self-explanatory

ax_edca.set_xlim(0, 100)
ax_edca.set_ylim(0.2, 4.2)
ax_edca.set_xlabel("Time (ms)", color=GREY, fontsize=9)
ax_edca.set_yticks([1,2,3,4])
ax_edca.set_yticklabels(["BK","BE","VI","VO"], fontsize=9)
ax_edca.set_xticks([0, 25, 50, 75, 100])
ax_edca.grid(axis="x", zorder=1)
ax_edca.tick_params(axis="y", length=0)

# Per-flow throughput
ax = fig.add_subplot(gs2[1, 0]); ax.set_facecolor(PANEL)
flow_names = [f"STA-{i}" for i in range(6)]
flow_tp    = [0.146]*6
flow_cols  = [LBLUE, PURPLE, TEAL, ORANGE, LGREEN, RED]
bars = ax.bar(flow_names, flow_tp, color=flow_cols, width=0.55, zorder=2, edgecolor=BG)
ax.set_ylabel("Throughput (Mbps)", color=GREY)
ax.set_title("Per-Flow Throughput", color=BLUE)
ax.set_ylim(0, 0.22)
ax.grid(axis="y", zorder=1)
ax.text(0.98, 0.97, "0 drops · 105,200 B/flow",
        transform=ax.transAxes, ha="right", va="top", color=LGREEN, fontsize=8.5)
bar_labels(ax, bars, "{:.3f}", pad_frac=0.02, size=8.5)

# Per-flow latency
ax = fig.add_subplot(gs2[1, 1]); ax.set_facecolor(PANEL)
flow_dl = [0.42, 0.43, 0.43, 0.44, 0.44, 0.45]
bars = ax.bar(flow_names, flow_dl, color=flow_cols, width=0.55, zorder=2, edgecolor=BG)
ax.set_ylabel("Avg Delay (ms)", color=GREY)
ax.set_title("Per-Flow Latency", color=BLUE)
ax.set_ylim(0.38, 0.50)
ax.grid(axis="y", zorder=1)
bar_labels(ax, bars, "{:.2f}", pad_frac=0.02, size=8.5)

# Per-flow jitter
ax = fig.add_subplot(gs2[1, 2]); ax.set_facecolor(PANEL)
flow_jt = [0.08, 0.09, 0.09, 0.10, 0.10, 0.11]
bars = ax.bar(flow_names, flow_jt, color=flow_cols, width=0.55, zorder=2, edgecolor=BG)
ax.set_ylabel("Avg Jitter (ms)", color=GREY)
ax.set_title("Per-Flow Jitter", color=BLUE)
ax.set_ylim(0, 0.16)
ax.grid(axis="y", zorder=1)
bar_labels(ax, bars, "{:.2f}", pad_frac=0.03, size=8.5)

fig.savefig(f"{OUT}/v2_p5_dra.png", dpi=130, bbox_inches="tight", facecolor=BG)
plt.close()
print("v2_p5_dra.png")

# ══════════════════════════════════════════════════════════════════════════════
# PLOT 6 — QoS Traffic Classes
# ══════════════════════════════════════════════════════════════════════════════
categories = ["VO\nVoice", "VI\nVideo", "BE\nBest Effort", "BK\nBackground"]
qos_tp  = [0.560, 0.560, 0.160, 0.070]
qos_dl  = [0.70,  0.80,  0.90,  1.00]
qos_jt  = [0.73,  0.74,  0.76,  0.88]
qos_col = [AMBER, LBLUE, TEAL, GREY]
txop    = [1536, 3008, 1984, 0]

fig = plt.figure(figsize=(15, 7), facecolor=BG)
fig.suptitle("QoS Traffic Classes  —  IEEE 802.1Qbv TAS + 802.11ax EDCA  |  100 Flows  |  0 Drops",
             color=BLUE, fontsize=14, fontweight="bold", y=0.98)
gs3 = gridspec.GridSpec(2, 3, figure=fig, hspace=0.55, wspace=0.40,
                        top=0.91, bottom=0.08, left=0.07, right=0.98)

# TAS gate schedule (top, spans 2 cols)
ax_tas = fig.add_subplot(gs3[0, :2])
ax_tas.set_facecolor(PANEL)
ax_tas.set_title("TAS Gate Schedule per EDCA Access Category  (100 ms cycle)", color=BLUE)
tas_segs = [
    ("VO (Voice)",    [(0,40,AMBER,"OPEN 0–40ms"), (40,100,DARK,"CLOSED")]),
    ("VI (Video)",    [(0,40,DARK,""), (40,65,LBLUE,"OPEN 40–65ms"), (65,100,DARK,"CLOSED")]),
    ("BE (BstEf)",    [(0,65,DARK,""), (65,85,TEAL,"OPEN 65–85ms"), (85,100,DARK,"CLOSED")]),
    ("BK (Backgd)",   [(0,85,DARK,""), (85,100,GREY,"OPEN 85–100ms")]),
]
for i, (lbl, segs) in enumerate(tas_segs):
    y = 3 - i
    for t0, t1, col, name in segs:
        ax_tas.barh(y, t1-t0, left=t0, height=0.7,
                    color=col, edgecolor=BG, linewidth=0.4, zorder=2)
        if name and (t1-t0) > 9:
            tc = FG if col == DARK else BG
            ax_tas.text((t0+t1)/2, y, name, ha="center", va="center",
                        color=tc, fontsize=8, fontweight="bold", zorder=3)
ax_tas.set_yticks([0,1,2,3])
ax_tas.set_yticklabels(["BK","BE","VI","VO"], fontsize=9)
ax_tas.set_xlim(0,100)
ax_tas.set_xlabel("Time (ms)", color=GREY)
ax_tas.set_xticks([0,20,40,60,80,100])
ax_tas.grid(axis="x", zorder=1)
ax_tas.tick_params(axis="y", length=0)

# EDCA TXOP limits (top right)
ax_txop = fig.add_subplot(gs3[0, 2])
ax_txop.set_facecolor(PANEL)
ax_txop.set_title("EDCA TXOP Limits (µs)", color=BLUE)
txop_display = [t if t > 0 else 80 for t in txop]
bars_h = ax_txop.barh(categories[::-1], txop_display[::-1],
                       color=qos_col[::-1], height=0.5, zorder=2, edgecolor=BG)
for bar, t in zip(bars_h, txop[::-1]):
    lbl = f"{t} µs" if t > 0 else "default"
    ax_txop.text(bar.get_width() + 60, bar.get_y() + bar.get_height()/2,
                 lbl, va="center", color=GREY, fontsize=9)
ax_txop.set_xlim(0, 4200)
ax_txop.grid(axis="x", zorder=1)
ax_txop.set_xlabel("TXOP (µs)", color=GREY)
ax_txop.tick_params(axis="y", length=0)

# Throughput (bottom left)
ax = fig.add_subplot(gs3[1, 0]); ax.set_facecolor(PANEL)
bars = ax.bar(categories, qos_tp, color=qos_col, width=0.5, zorder=2, edgecolor=BG)
ax.set_ylabel("Throughput (Mbps)", color=GREY)
ax.set_title("Throughput by Class", color=BLUE)
ax.set_ylim(0, 0.72)
ax.grid(axis="y", zorder=1)
ax.text(0.98, 0.97, "100 flows · 0 drops",
        transform=ax.transAxes, ha="right", va="top", color=LGREEN, fontsize=9)
bar_labels(ax, bars, "{:.3f}", pad_frac=0.015, size=9)

# Delay & Jitter (bottom middle) — stagger labels to avoid overlap
ax = fig.add_subplot(gs3[1, 1]); ax.set_facecolor(PANEL)
x = np.arange(len(categories)); w = 0.35
b1 = ax.bar(x - w/2, qos_dl, w, color=qos_col, zorder=2,
            label="Avg Delay", edgecolor=BG)
b2 = ax.bar(x + w/2, qos_jt, w, color=qos_col, zorder=2, alpha=0.5,
            hatch="///", label="Avg Jitter", edgecolor=BORDER)
ax.set_xticks(x); ax.set_xticklabels(categories, fontsize=9)
ax.set_ylabel("Time (ms)", color=GREY)
ax.set_title("Delay & Jitter by Class", color=BLUE)
ax.set_ylim(0, 1.45)   # extra room so labels don't clip
ax.grid(axis="y", zorder=1)
ax.legend(fontsize=8.5, facecolor=BG, edgecolor=BORDER, loc="upper left")
# Stagger labels: delay above bar, jitter slightly higher
for bar, v in zip(b1, qos_dl):
    ax.text(bar.get_x()+bar.get_width()/2, v+0.03, f"{v:.2f}",
            ha="center", va="bottom", color=GREY, fontsize=8)
for bar, v in zip(b2, qos_jt):
    ax.text(bar.get_x()+bar.get_width()/2, v+0.03, f"{v:.2f}",
            ha="center", va="bottom", color=GREY, fontsize=8)

# Summary table (bottom right)
ax = fig.add_subplot(gs3[1, 2]); ax.axis("off"); ax.set_facecolor(PANEL)
ax.set_title("Class Summary", color=BLUE, fontsize=11, pad=4)
tbl = [
    ["Class",      "TP (Mbps)", "Delay",  "Jitter", "TXOP"],
    ["VO Voice",   "0.560",     "0.70ms", "0.73ms", "1536µs"],
    ["VI Video",   "0.560",     "0.80ms", "0.74ms", "3008µs"],
    ["BE BstEf",   "0.160",     "0.90ms", "0.76ms", "1984µs"],
    ["BK Backgd",  "0.070",     "1.00ms", "0.88ms", "default"],
    ["─"*6,        "─"*5,       "─"*5,    "─"*5,    "─"*6],
    ["100 flows",  "0 drops",   "",        "",       "TAS=100ms"],
]
cw2 = [0.26, 0.20, 0.18, 0.18, 0.18]
cx2 = [sum(cw2[:i]) for i in range(len(cw2))]
rh2 = 0.125
row_cols = [None, AMBER, LBLUE, TEAL, GREY, None, None]
for ri, row in enumerate(tbl):
    y = 1.0 - ri*rh2
    bg = PANEL2 if ri in (0, len(tbl)-1) else (DARK if ri % 2 == 0 else BG)
    ax.add_patch(mpatches.FancyBboxPatch(
        (-0.01, y-rh2+0.005), 1.02, rh2-0.005,
        boxstyle="square,pad=0", facecolor=bg, edgecolor=BORDER, linewidth=0.4))
    for ci, (cell, cxv) in enumerate(zip(row, cx2)):
        fc = BLUE if ri == 0 else (row_cols[ri] if ci == 0 and row_cols[ri] else FG)
        fw = "bold" if ri == 0 or ci == 0 else "normal"
        ax.text(cxv+0.01, y-rh2/2, cell, va="center", ha="left",
                fontsize=8.5, color=fc, fontweight=fw)
ax.set_xlim(0,1); ax.set_ylim(1.0-len(tbl)*rh2, 1.02)

fig.savefig(f"{OUT}/v2_p6_qos.png", dpi=130, bbox_inches="tight", facecolor=BG)
plt.close()
print("v2_p6_qos.png")

print(f"\nAll v2 plots saved to {OUT}/")
