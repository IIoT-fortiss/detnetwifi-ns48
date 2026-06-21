#!/usr/bin/env python3
"""DetNetWiFi ns-3.48 demo v2 — frames show topology + parameters (results are in plots)."""

import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
import matplotlib.patches as mpatches
import matplotlib.gridspec as gridspec
import matplotlib.patches as FancyArrowPatch
import numpy as np
import subprocess, os, sys

HOME  = os.path.expanduser("~")
DEMO  = "."          # current directory
WORK  = "."
FRAMD = "./frames"
SEGSD = "./segments"
PLOTD = "./plots"
OUT   = "./detnetwifi_demo_v2.mp4"
FINAL = "./detnetwifi_demo_v2.mp4"
for d in (FRAMD, SEGSD, PLOTD): os.makedirs(d, exist_ok=True)

W, H = 1920, 1080

# ── Same palette as make_plots_v2.py ─────────────────────────────────────────
BG     = "#FFFFFF"; PANEL  = "#F5F7FA"; PANEL2 = "#EEF2F7"; FG = "#1A1A2E"
BLUE   = "#1565C0"; LBLUE  = "#1E88E5"; LGREEN = "#43A047"; ORANGE = "#E65100"
PURPLE = "#6A1B9A"; RED    = "#C62828"; GREY   = "#546E7A"; BORDER = "#B0BEC5"
DARK   = "#ECEFF1"; AMBER  = "#F57F17"; TEAL   = "#00695C"; LGREY  = "#B0BEC5"

def style():
    plt.rcParams.update({
        "figure.facecolor": BG, "axes.facecolor": PANEL,
        "axes.edgecolor": BORDER, "axes.labelcolor": FG,
        "xtick.color": GREY, "ytick.color": GREY, "text.color": FG,
        "grid.color": BORDER, "grid.linewidth": 0.7,
        "legend.facecolor": BG, "legend.edgecolor": BORDER,
        "font.family": "DejaVu Sans", "font.size": 10,
        "axes.titlesize": 12, "axes.titlecolor": BLUE, "axes.titlepad": 8,
        "axes.spines.top": False, "axes.spines.right": False,
    })
style()

# ── Video helpers ─────────────────────────────────────────────────────────────
def run(cmd):
    r = subprocess.run(cmd, capture_output=True, text=True)
    if r.returncode != 0:
        print("ERR:", r.stderr[-1000:])
        raise RuntimeError(f"failed: {cmd[0]}")
    return r

def fdur(p):
    r = run(["ffprobe","-v","error","-show_entries","format=duration",
             "-of","default=noprint_wrappers=1:nokey=1", p])
    return float(r.stdout.strip())

def _srt_time(secs):
    h=int(secs//3600); m=int((secs%3600)//60); s=secs%60
    return f"{h:02d}:{m:02d}:{s:06.3f}".replace(".",",")

def seg(name, frm, caption, pad=0.3):
    words = len(caption.split())
    d = max(4.0, min(12.0, words/2.3)) + pad
    out  = f"{SEGSD}/{name}.mp4"
    srt  = f"{SEGSD}/{name}.srt"
    with open(srt,"w") as fh:
        fh.write("1\n00:00:00,000 --> " + _srt_time(d-pad) + "\n" + caption + "\n")
    sty = ("FontName=DejaVu Sans,FontSize=6,PrimaryColour=&H00000000,"
           "OutlineColour=&H00FFFFFF,BackColour=&H44FFFFFF,"
           "Outline=0,Shadow=0,BorderStyle=4,Alignment=2,MarginV=6,WrapStyle=1")
    run(["ffmpeg","-y","-loop","1","-framerate","24","-i",frm,
         "-vf",f"subtitles={srt}:force_style='{sty}'",
         "-c:v","libx264","-preset","fast","-tune","stillimage",
         "-an","-pix_fmt","yuv420p","-t",f"{d:.3f}",out])
    return out

def still(name, frm, sec):
    out = f"{SEGSD}/{name}.mp4"
    run(["ffmpeg","-y","-loop","1","-framerate","24","-i",frm,
         "-c:v","libx264","-preset","fast","-tune","stillimage",
         "-an","-pix_fmt","yuv420p","-t",f"{sec:.3f}",out])
    return out

def concat(segs_list, out):
    lst = f"{WORK}/concat.txt"
    with open(lst,"w") as fh:
        for sv in segs_list: fh.write(f"file '{os.path.abspath(sv)}'\n")
    run(["ffmpeg","-y","-f","concat","-safe","0","-i",lst,"-c:v","copy","-an",out])

def plot_frame(name):
    src = f"{PLOTD}/{name}.png"
    dst = f"{FRAMD}/plt_{name}.png"
    run(["convert",src,"-resize",f"{W}x{H}","-background","white",
         "-gravity","center","-extent",f"{W}x{H}",dst])
    return dst

def save_frame(fig, name):
    path = f"{FRAMD}/{name}.png"
    fig.savefig(path, dpi=100, bbox_inches=None, facecolor=BG)
    plt.close(fig)
    run(["convert", path, "-resize", f"{W}x{H}!", "-background","white", path])
    return path

def make_fig(title, subtitle=""):
    fig = plt.figure(figsize=(19.2, 10.8), dpi=100, facecolor=BG)
    fig.suptitle(title, color=BLUE, fontsize=16, fontweight="bold", y=0.977)
    if subtitle:
        fig.text(0.5, 0.956, subtitle, ha="center", va="top", color=GREY, fontsize=11)
    fig.text(0.5, 0.008,
             "DetNetWiFi  ·  ns-3.48  ·  IEEE 802.11ax OFDMA  ·  TSN / IEEE 802.1Qbv  ·  IEEE 802.11mc FTM",
             ha="center", va="bottom", color=GREY, fontsize=9,
             bbox=dict(facecolor=PANEL2, edgecolor=BORDER, pad=3, linewidth=0.5))
    return fig

# ── Drawing helpers ───────────────────────────────────────────────────────────
def node(ax, x, y, w, h, label, color, fontsize=10, textcolor="white"):
    """Draw a node box on an axes with normalised [0,1] coordinates."""
    ax.add_patch(mpatches.FancyBboxPatch(
        (x-w/2, y-h/2), w, h, boxstyle="round,pad=0.01",
        facecolor=color, edgecolor=BORDER, linewidth=1.0, zorder=3))
    ax.text(x, y, label, ha="center", va="center",
            fontsize=fontsize, color=textcolor, fontweight="bold", zorder=4)

def link(ax, x1,y1, x2,y2, color=GREY, lw=1.5, label="", lc=GREY, ls="-"):
    ax.annotate("", xy=(x2,y2), xytext=(x1,y1),
                arrowprops=dict(arrowstyle="-|>", color=color,
                                lw=lw, mutation_scale=12), zorder=2)
    if label:
        mx, my = (x1+x2)/2, (y1+y2)/2
        ax.text(mx, my+0.03, label, ha="center", va="bottom",
                fontsize=8, color=lc, style="italic")

def wlink(ax, x1,y1, x2,y2, color=GREY):
    """Wireless link — dashed."""
    ax.plot([x1,x2],[y1,y2], color=color, lw=1.2, ls="--", zorder=2, alpha=0.7)

def param_table(ax, rows, title=None, col_xs=None, row_h=0.072,
                hdr_bg=PANEL2, even_bg=DARK, odd_bg=BG, fontsize=10):
    """Key-value table on axis-off axes — same style as make_plots_v2 tables."""
    ax.axis("off"); ax.set_xlim(0,1)
    n = len(rows); ax.set_ylim(1.0-n*row_h, 1.02)
    if title: ax.set_title(title, color=BLUE, fontsize=12, pad=6)
    if col_xs is None: col_xs = [0.0, 0.35]
    for ri, row in enumerate(rows):
        y = 1.0 - ri*row_h
        if ri == 0: bg = hdr_bg
        else: bg = even_bg if ri%2==0 else odd_bg
        ax.add_patch(mpatches.FancyBboxPatch(
            (-0.01, y-row_h+0.005), 1.02, row_h-0.005,
            boxstyle="square,pad=0", facecolor=bg,
            edgecolor=BORDER, linewidth=0.4))
        if isinstance(row, str):
            ax.text(col_xs[0]+0.01, y-row_h/2, row,
                    va="center", ha="left", fontsize=fontsize,
                    color=BLUE, fontweight="bold")
        else:
            cells = list(row)
            for ci, (cell, cx) in enumerate(zip(cells, col_xs)):
                color = BLUE if ri==0 else FG
                fw = "bold" if ri==0 or ci==0 else "normal"
                ax.text(cx+0.01, y-row_h/2, str(cell),
                        va="center", ha="left",
                        fontsize=fontsize, color=color, fontweight=fw)

def gcl_chart(ax, rows, total, xlabel="Time (ms)"):
    """Horizontal gate bars — identical to make_plots_v2 GCL style."""
    ax.set_facecolor(PANEL)
    yticks, ylabels = [], []
    for i, (lbl, segs) in enumerate(rows):
        y = i*1.4
        for t0,t1,col,name in segs:
            ax.barh(y, t1-t0, left=t0, height=0.9,
                    color=col, edgecolor=BORDER, linewidth=0.5, zorder=2)
            if name and (t1-t0) > total*0.06:
                tc = FG if col in (DARK,LGREY,"#aed6f1") else BG
                ax.text((t0+t1)/2, y, name, ha="center", va="center",
                        color=tc, fontsize=7.5, fontweight="bold")
        yticks.append(y); ylabels.append(lbl)
    ax.set_yticks(yticks); ax.set_yticklabels(ylabels, fontsize=9)
    ax.set_xlim(0, total); ax.set_xlabel(xlabel, color=GREY)
    ax.grid(axis="x", zorder=1); ax.tick_params(axis="y", length=0)
    for sp in ax.spines.values(): sp.set_edgecolor(BORDER)

# ══════════════════════════════════════════════════════════════════════════════
# FRAME 0 — Title / overview
# ══════════════════════════════════════════════════════════════════════════════
def frame_title():
    fig = make_fig(
        "DetNetWiFi  —  Deterministic Networking over Wi-Fi  |  ns-3.48",
        "Scenario Overview: TSN · TSNWiFi · Scenario 1 · FTM · DRA · QoS")

    gs = gridspec.GridSpec(2, 3, figure=fig,
                           top=0.91, bottom=0.06, left=0.03, right=0.99,
                           hspace=0.14, wspace=0.06)
    modules = [
        (gs[0,0], LBLUE,  "TSN Wired Examples  (Ex.1-5)",
         [("Topology","P2P (2 nodes) and CSMA (4+ nodes)"),
          ("Standard","IEEE 802.1Qbv Time-Aware Shaper"),
          ("GCL","Gate Control List, 1 s cycle"),
          ("Traffic","UDP Echo, 64 B, 250 ms interval"),
          ("Links","P2P 5 Mbps / CSMA 100 Mbps")]),
        (gs[0,1], PURPLE, "TSNWiFi + DRA + QoS  (Sc.6-8)",
         [("Topology","3 STAs → AP → 2 Switches → 3 Hosts"),
          ("Standard","802.11ax OFDMA + 802.1Qbv TAS"),
          ("TWT","50 ms alternating awake windows"),
          ("DRA","16 RUs, 6 allocated exclusively"),
          ("QoS","5 traffic classes, TAS + EDCA TXOP")]),
        (gs[0,2], TEAL,   "DetNetWiFi + FTM  (Sc.9-10)",
         [("Topology","2 APs, 3 STAs, 2 Switches, 3 Hosts"),
          ("co-OFDMA","Probabilistic RU sharing AP1+AP2"),
          ("Flows","11 flows, 10 s simulation"),
          ("FTM","IEEE 802.11mc, d=2m, 15 runs"),
          ("Fixes","5 ns-3.36 FTM bugs resolved")]),
        (gs[1,0], LBLUE,  "IEEE 802.1Qbv  Time-Aware Shaper",
         [("Function","Gate scheduling for deterministic egress"),
          ("Cycle","1 s (TSN) / 100 ms (WiFi scenarios)"),
          ("Queues","8 priority queues per switch port"),
          ("Mapping","Static IP flow-to-queue mapping"),
          ("Result","Sub-ms bounded latency")]),
        (gs[1,1], PURPLE, "IEEE 802.11ax  Wi-Fi 6",
         [("OFDMA","Multi-user resource unit allocation"),
          ("TWT","Target Wake Time power/schedule mgmt"),
          ("Frame","HE MU-PPDU format"),
          ("Channel","2.4 GHz, YansWifi channel model"),
          ("Mode","Infrastructure BSS")]),
        (gs[1,2], TEAL,   "IEEE 802.11mc  FTM Ranging",
         [("Protocol","T1/T2/T3/T4 four-timestamp exchange"),
          ("Formula","RTT = (T4-T1) - (T3-T2)"),
          ("Model","WirelessFtmErrorModel indoor"),
          ("Map","10×10 indoor environment"),
          ("Precision","Picosecond-level RTT measurement")]),
    ]
    for spec, col, title, items in modules:
        ax = fig.add_subplot(spec)
        ax.axis("off"); ax.set_xlim(0,1); ax.set_ylim(0,1)
        ax.add_patch(mpatches.FancyBboxPatch((0,0.86),1,0.14,
            boxstyle="square,pad=0", facecolor=col, linewidth=0))
        ax.text(0.5,0.93, title, ha="center", va="center",
                color=BG, fontsize=10.5, fontweight="bold")
        ax.add_patch(mpatches.FancyBboxPatch((0,0),1,0.86,
            boxstyle="square,pad=0", facecolor=DARK,
            edgecolor=BORDER, linewidth=0.8))
        for i,(k,v) in enumerate(items):
            y = 0.76 - i*0.148
            ax.text(0.03, y, k+":", color=col, fontsize=9.5,
                    fontweight="bold", va="center")
            ax.text(0.30, y, v, color=FG, fontsize=9.5, va="center")
    return save_frame(fig, "00_title")

# ══════════════════════════════════════════════════════════════════════════════
# FRAME 1 — TSN Examples 1-5: topology + GCL + parameters
# ══════════════════════════════════════════════════════════════════════════════
def frame_tsn():
    fig = make_fig(
        "TSN Wired Examples 1–5  —  IEEE 802.1Qbv Time-Aware Shaper  |  Wired Topologies",
        "TAS gate scheduling on P2P and CSMA links  ·  ns-3.48 tsn module")

    gs = gridspec.GridSpec(2, 2, figure=fig,
                           top=0.91, bottom=0.07, left=0.04, right=0.99,
                           hspace=0.52, wspace=0.30)

    # TOP LEFT: P2P topology (Ex.1 & 2)
    ax_p2p = fig.add_subplot(gs[0,0])
    ax_p2p.set_facecolor(PANEL); ax_p2p.axis("off")
    ax_p2p.set_xlim(0,1); ax_p2p.set_ylim(0,1)
    ax_p2p.set_title("Examples 1 & 2  —  P2P Topology  (2 nodes)", color=LBLUE, fontsize=11)
    # Nodes
    node(ax_p2p, 0.18, 0.55, 0.22, 0.22, "Node 0\n(TAS Client)", LBLUE, fontsize=10)
    node(ax_p2p, 0.82, 0.55, 0.22, 0.22, "Node 1\n(TAS Server)", LBLUE, fontsize=10)
    # Link
    ax_p2p.annotate("", xy=(0.71,0.55), xytext=(0.29,0.55),
        arrowprops=dict(arrowstyle="<->", color=LBLUE, lw=2))
    ax_p2p.text(0.5, 0.63, "5 Mbps P2P", ha="center", fontsize=9, color=GREY)
    # Parameters below
    ax_p2p.text(0.5, 0.25, "Ex.1: UDP Echo, 20 s, 160 pkts, TAS 500ms open/closed",
                ha="center", fontsize=9, color=FG, va="center")
    ax_p2p.text(0.5, 0.12, "Ex.2: Multi-entry GCL, 60 s, 120 pkts, Q0 + Q1 gates",
                ha="center", fontsize=9, color=FG, va="center")

    # TOP RIGHT: CSMA topology (Ex.3, 4, 5)
    ax_csma = fig.add_subplot(gs[0,1])
    ax_csma.set_facecolor(PANEL); ax_csma.axis("off")
    ax_csma.set_xlim(0,1); ax_csma.set_ylim(0,1)
    ax_csma.set_title("Examples 3, 4, 5  —  CSMA Bus Topology  (4+ nodes)", color=TEAL, fontsize=11)
    # CSMA bus
    ax_csma.plot([0.22,0.78],[0.55,0.55], color=LGREY, lw=3, zorder=1)
    ax_csma.text(0.50, 0.62, "100 Mbps CSMA bus", ha="center", fontsize=9, color=GREY)
    # Clients
    for x,lbl in [(0.10,"C1"),(0.28,"C2"),(0.46,"C3")]:
        node(ax_csma, x, 0.78, 0.14, 0.18, lbl, TEAL, fontsize=10)
        ax_csma.plot([x,x],[0.69,0.55], color=LGREY, lw=1.5, zorder=1)
    # Switch + Host
    node(ax_csma, 0.70, 0.55, 0.14, 0.18, "Sw\n(TAS)", ORANGE, fontsize=9)
    node(ax_csma, 0.90, 0.55, 0.14, 0.18, "Host", LGREEN, fontsize=10)
    ax_csma.annotate("", xy=(0.83,0.55), xytext=(0.77,0.55),
        arrowprops=dict(arrowstyle="-|>", color=ORANGE, lw=1.5))
    ax_csma.text(0.5, 0.25, "Ex.3: 4 nodes, 10 s, 480 pkts, multi-client GCL",
                 ha="center", fontsize=9, color=FG)
    ax_csma.text(0.5, 0.12, "Ex.4: 6000 pkts, 60 s  |  Ex.5: alt GCL schedule, 480 pkts",
                 ha="center", fontsize=9, color=FG)

    # BOTTOM LEFT: GCL schedule
    ax_gcl = fig.add_subplot(gs[1,0])
    gcl_chart(ax_gcl, [
        ("Ex.1  P2P",     [(0,500,LGREEN,"OPEN"),(500,1000,RED,"CLOSED")]),
        ("Ex.2  Q0",      [(0,100,LGREEN,"OPEN"),(100,1000,RED,"CLOSED")]),
        ("Ex.2  Q1",      [(0,200,DARK,""),(200,400,AMBER,"OPEN"),(400,1000,RED,"CLOSED")]),
        ("Ex.3  CSMA",    [(0,250,LGREEN,"C1"),(250,500,ORANGE,"C2"),(500,750,PURPLE,"C3"),(750,1000,LGREEN,"C1")]),
        ("Ex.4  CSMA",    [(0,50,LGREEN,"P5"),(50,100,AMBER,"P0"),(100,200,LGREEN,"P5"),(200,1000,LGREY,"...")]),
        ("Ex.5  CSMA",    [(0,250,LGREEN,"OPEN"),(250,500,DARK,""),(500,750,LGREEN,"OPEN"),(750,1000,DARK,"")]),
    ], 1000, xlabel="Time (ms in 1 s cycle)")
    ax_gcl.set_title("Gate Control List (GCL) — 1 s cycle", color=BLUE)
    ax_gcl.set_xticks([0,250,500,750,1000])

    # BOTTOM RIGHT: key parameters table
    ax_par = fig.add_subplot(gs[1,1])
    param_table(ax_par, [
        ["Parameter",        "Value"],
        ["Standard",         "IEEE 802.1Qbv Time-Aware Shaper"],
        ["GCL cycle",        "1 s (500 ms open / 500 ms closed for Ex.1)"],
        ["Priority queues",  "8 per port  (queue 0 = highest priority)"],
        ["IP filter",        "Static flow-to-queue mapping"],
        ["Traffic type",     "UDP Echo, 64 B packets, 250 ms interval"],
        ["TAS gate OPEN",    "Packets forwarded immediately"],
        ["TAS gate CLOSED",  "Packets held in queue"],
        ["Latency bound",    "Gate window + link propagation delay"],
        ["Exit status",      "All 5 scenarios: return code 0, 0 errors"],
    ], title="Key Parameters", col_xs=[0.0, 0.38], row_h=0.092, fontsize=10)
    return save_frame(fig, "01_tsn")

# ══════════════════════════════════════════════════════════════════════════════
# FRAME 2 — TSNWifi: topology + TWT/TAS schedule + parameters
# ══════════════════════════════════════════════════════════════════════════════
def frame_tsnwifi():
    fig = make_fig(
        "TSNWifi  —  Ethernet-Wi-Fi 6 TSN  |  TWT + TAS  |  Sc.6  |  9 Nodes",
        "W0 (CBR) + W1 (Video) + W2 via AP → Sw0 → Sw1 → 3 Hosts  |  802.11ax  |  TAS 100 ms cycle")

    gs = gridspec.GridSpec(2, 2, figure=fig,
                           top=0.91, bottom=0.07, left=0.04, right=0.99,
                           hspace=0.50, wspace=0.28)

    # TOP LEFT: network topology diagram
    ax_t = fig.add_subplot(gs[0,0])
    ax_t.set_facecolor(PANEL); ax_t.axis("off")
    ax_t.set_xlim(0,1); ax_t.set_ylim(0,1)
    ax_t.set_title("Network Topology  (9 nodes)", color=BLUE, fontsize=11)
    # STAs
    for y,lbl,col in [(0.82,"W0 (CBR)",LBLUE),(0.55,"W1 (Video)",PURPLE),(0.28,"W2",TEAL)]:
        node(ax_t, 0.10, y, 0.17, 0.18, lbl, col, fontsize=9)
        ax_t.plot([0.19,0.30],[y,0.55], color=LGREY, lw=1.2, ls="--", zorder=1)
    # AP
    node(ax_t, 0.38, 0.55, 0.14, 0.18, "AP", ORANGE, fontsize=10)
    ax_t.text(0.24, 0.72, "Wi-Fi 802.11ax", ha="center", fontsize=8, color=GREY)
    # Sw0, Sw1
    ax_t.annotate("",xy=(0.55,0.55),xytext=(0.45,0.55),
        arrowprops=dict(arrowstyle="-|>",color=ORANGE,lw=1.5))
    node(ax_t, 0.62, 0.55, 0.13, 0.18, "Sw0\n(TAS)", AMBER, fontsize=9)
    ax_t.annotate("",xy=(0.78,0.55),xytext=(0.69,0.55),
        arrowprops=dict(arrowstyle="-|>",color=AMBER,lw=1.5))
    node(ax_t, 0.84, 0.55, 0.13, 0.18, "Sw1\n(TAS)", AMBER, fontsize=9)
    # Hosts
    for y,lbl in [(0.82,"n3"),(0.55,"n4"),(0.28,"n5")]:
        node(ax_t, 0.97, y, 0.10, 0.16, lbl, LGREEN, fontsize=9)
        ax_t.plot([0.91,0.92],[0.55,y], color=LGREY, lw=1.2, zorder=1)
    ax_t.text(0.72,0.35,"CSMA 100 Mbps", ha="center", fontsize=8, color=GREY)
    ax_t.text(0.50,0.15,"IP: 192.168.1.0 (Wi-Fi) / 192.168.5.0 (LAN)",
              ha="center", fontsize=8.5, color=GREY)

    # TOP RIGHT: parameters
    ax_par = fig.add_subplot(gs[0,1])
    param_table(ax_par, [
        ["Parameter",       "Value"],
        ["Nodes",           "9  (3 STA + AP + 2 Sw + 3 Host)"],
        ["Simulation time", "10 s"],
        ["Wi-Fi standard",  "802.11ax  2.4 GHz  HE MU-PPDU"],
        ["Sw0 TAS",         "Q1: 50 ms open → Q5: 50 ms open"],
        ["Sw1 TAS",         "Q1: 20ms → Q5: 50ms → Q1: 30ms"],
        ["Wired links",     "CSMA 100 Mbps"],
        ["Wired priority",  "StaPrio = 5  (maps to Q5 gate)"],
        ["Flow F1",         "UdpClient  W0 → wireNode0  port 9   Q1"],
        ["Flow F2",         "VideoStream W1 → wireNode1  port 5000  Q5"],
    ], title="Simulation Parameters", col_xs=[0.0,0.36], row_h=0.092, fontsize=10)

    # BOTTOM LEFT: TWT + TAS schedule
    ax_sched = fig.add_subplot(gs[1,0])
    gcl_chart(ax_sched, [
        ("TAS Sw0", [(0,50,LGREEN,"Q1 open 50ms"),(50,100,AMBER,"Q5 open 50ms")]),
        ("TAS Sw1", [(0,20,LGREEN,"Q1 20ms"),(20,70,AMBER,"Q5 50ms"),(70,100,LGREEN,"Q1 30ms")]),
        ("W0 TWT",  [(0,50,LBLUE,"AWAKE"),(50,100,RED,"SLEEP")]),
        ("W1 TWT",  [(0,50,RED,"SLEEP"),(50,100,PURPLE,"AWAKE")]),
        ("W2",      [(0,100,TEAL,"ALWAYS AWAKE")]),
    ], 100, xlabel="Time  (ms / 100 ms cycle)")
    ax_sched.set_title("TWT + TAS Schedule  (100 ms cycle)", color=BLUE)
    ax_sched.set_xticks([0,20,50,70,100])
    for t in [20,50,70]:
        ax_sched.axvline(t, color=BORDER, ls="--", lw=0.8)

    # BOTTOM RIGHT: TWT / TAS rationale
    ax_r = fig.add_subplot(gs[1,1])
    param_table(ax_r, [
        ["Design choice",    "Rationale"],
        ["TWT alternating",  "W0 and W1 never contend for channel"],
        ["Q5 gate (TAS)",    "Opens when W1 is awake → VideoStream priority"],
        ["Q1 gate (TAS)",    "Opens when W0 is awake → CBR traffic"],
        ["Sw1 three-phase",  "20ms Q1, 50ms Q5, 30ms Q1 per cycle"],
        ["StaPrio=5",        "Wired-side tag ensures Q5 gate forwarding"],
        ["802.11ax HE PPDU", "Multi-user OFDMA for parallel transmissions"],
        ["W2 always awake",  "Best-effort traffic, no TWT constraint"],
    ], title="TWT + TAS Design Rationale", col_xs=[0.0,0.40], row_h=0.112, fontsize=10)
    return save_frame(fig, "02_tsnwifi")

# ══════════════════════════════════════════════════════════════════════════════
# FRAME 3 — DetNetWiFi Scenario 1: multi-AP topology + parameters
# ══════════════════════════════════════════════════════════════════════════════
def frame_scenario1():
    fig = make_fig(
        "DetNetWiFi Scenario 1  —  Multi-AP co-OFDMA + FTM  |  2 APs  |  11 Flows",
        "Two overlapping BSSs sharing a channel  ·  Co-OFDMA probability model  ·  FTM time sync")

    gs = gridspec.GridSpec(2, 2, figure=fig,
                           top=0.91, bottom=0.07, left=0.04, right=0.99,
                           hspace=0.50, wspace=0.28)

    # TOP LEFT: topology
    ax_t = fig.add_subplot(gs[0,0])
    ax_t.set_facecolor(PANEL); ax_t.axis("off")
    ax_t.set_xlim(0,1); ax_t.set_ylim(0,1)
    ax_t.set_title("Multi-AP Network Topology", color=BLUE, fontsize=11)
    # BSS1
    node(ax_t, 0.10, 0.78, 0.14, 0.16, "W3", TEAL,   fontsize=10)
    node(ax_t, 0.10, 0.55, 0.16, 0.16, "W2\n(shared)", ORANGE, fontsize=9)
    node(ax_t, 0.33, 0.68, 0.14, 0.18, "AP1\nBSS1", LBLUE, fontsize=9)
    ax_t.plot([0.17,0.26],[0.78,0.68], color=LGREY, lw=1.2, ls="--")
    ax_t.plot([0.18,0.26],[0.55,0.66], color=LGREY, lw=1.2, ls="--")
    ax_t.text(0.22,0.87,"BSS1", fontsize=8, color=LBLUE, ha="center")
    # BSS2
    node(ax_t, 0.10, 0.28, 0.14, 0.16, "W1", PURPLE, fontsize=10)
    node(ax_t, 0.33, 0.28, 0.14, 0.18, "AP2\nBSS2", PURPLE, fontsize=9)
    ax_t.plot([0.17,0.26],[0.28,0.28], color=LGREY, lw=1.2, ls="--")
    ax_t.text(0.22,0.17,"BSS2", fontsize=8, color=PURPLE, ha="center")
    # Overlap zone
    circle1 = plt.Circle((0.33,0.55), 0.20, fill=False, color=LBLUE, lw=1, ls=":", alpha=0.6)
    circle2 = plt.Circle((0.33,0.40), 0.20, fill=False, color=PURPLE, lw=1, ls=":", alpha=0.6)
    ax_t.add_patch(circle1); ax_t.add_patch(circle2)
    # Switches + hosts
    ax_t.annotate("",xy=(0.57,0.50),xytext=(0.40,0.65),
        arrowprops=dict(arrowstyle="-|>",color=AMBER,lw=1.5))
    ax_t.annotate("",xy=(0.57,0.50),xytext=(0.40,0.35),
        arrowprops=dict(arrowstyle="-|>",color=AMBER,lw=1.5))
    node(ax_t, 0.64, 0.50, 0.13, 0.17, "Sw0\n(TAS)", AMBER, fontsize=9)
    ax_t.annotate("",xy=(0.78,0.50),xytext=(0.71,0.50),
        arrowprops=dict(arrowstyle="-|>",color=AMBER,lw=1.5))
    node(ax_t, 0.84, 0.50, 0.13, 0.17, "Sw1\n(TAS)", AMBER, fontsize=9)
    for y,lbl in [(0.75,"ETH1"),(0.50,"ETH2"),(0.25,"ETH3")]:
        node(ax_t, 0.97, y, 0.11, 0.15, lbl, LGREEN, fontsize=9)
        ax_t.plot([0.91,0.91],[0.50,y], color=LGREY, lw=1.2)
    ax_t.text(0.50, 0.07, "Wi-Fi 192.168.1.0  (802.11ax)   |   LAN 192.168.5.0  (CSMA)",
              ha="center", fontsize=8.5, color=GREY)

    # TOP RIGHT: parameters
    ax_par = fig.add_subplot(gs[0,1])
    param_table(ax_par, [
        ["Parameter",       "Value"],
        ["APs",             "2  (AP1 = BSS1,  AP2 = BSS2)"],
        ["STAs",            "W1→AP2,  W2→AP1+AP2,  W3→AP1"],
        ["Switches",        "Sw0 + Sw1  (both TAS enabled)"],
        ["Wired hosts",     "ETH1, ETH2, ETH3"],
        ["Total flows",     "11  (F1=FTM ctrl, F2-F4 via AP2, F5-F11 via AP1)"],
        ["Simulation time", "10 s"],
        ["Channel model",   "Co-OFDMA probabilistic RU sharing"],
        ["FTM sessions",    "AP1↔W3  and  AP2↔W1  (clock synchronisation)"],
        ["Wi-Fi standard",  "IEEE 802.11ax  2.4 GHz"],
    ], title="Scenario Configuration", col_xs=[0.0,0.32], row_h=0.092, fontsize=10)

    # BOTTOM LEFT: co-OFDMA model
    ax_co = fig.add_subplot(gs[1,0])
    param_table(ax_co, [
        ["co-OFDMA Parameter",   "Value"],
        ["Model type",           "Probabilistic RU sharing between BSS1 and BSS2"],
        ["W2 association",       "Shared — connects to both AP1 and AP2"],
        ["RU contention",        "AP1 and AP2 compete for same resource units"],
        ["AP2 path (F2-F4)",     "No contention → 100% PDR expected"],
        ["AP1 path (F5-F11)",    "Contention with AP2 → ~6% packet loss"],
        ["FTM sync purpose",     "Align TAS gate cycles between APs and STAs"],
        ["FTM error model",      "WirelessFtmErrorModel  (indoor multipath)"],
    ], title="co-OFDMA Model + FTM", col_xs=[0.0,0.40], row_h=0.112, fontsize=10)

    # BOTTOM RIGHT: flow table
    ax_fl = fig.add_subplot(gs[1,1])
    param_table(ax_fl, [
        ["Flow", "Route",     "Path",  "Pkts sent"],
        ["F1",  "FTM ctrl",   "AP1+AP2","—"],
        ["F2",  "W1→ETH1",    "AP2",   "1981"],
        ["F3",  "W1→ETH2",    "AP2",   "1981"],
        ["F4",  "W1→ETH3",    "AP2",   "1981"],
        ["F5",  "W3→ETH1",    "AP1",   "1981"],
        ["F6",  "W3→ETH2",    "AP1",   "1981"],
        ["F7",  "W3→ETH3",    "AP1",   "1981"],
        ["F8",  "W3→ETH1",    "AP1",   "1981"],
        ["F9",  "W3→ETH2",    "AP1",   "1981"],
        ["F10", "W3→ETH3",    "AP1",   "1981"],
        ["F11", "W3→ETH1",    "AP1",   "1981"],
    ], title="Flow Configuration", col_xs=[0.0,0.14,0.46,0.66], row_h=0.080, fontsize=9.5)
    return save_frame(fig, "03_sc1")

# ══════════════════════════════════════════════════════════════════════════════
# FRAME 4 — FTM Ranging: topology + T1-T4 protocol + parameters
# ══════════════════════════════════════════════════════════════════════════════
def frame_ftm():
    fig = make_fig(
        "DetNetWiFi FTM Ranging  —  IEEE 802.11mc  |  1 AP + 1 STA  |  d = 2 m",
        "Fine Timing Measurement: T1/T2/T3/T4 four-timestamp exchange  ·  WirelessFtmErrorModel")

    gs = gridspec.GridSpec(2, 2, figure=fig,
                           top=0.91, bottom=0.07, left=0.05, right=0.99,
                           hspace=0.50, wspace=0.28)

    # TOP LEFT: minimal topology
    ax_t = fig.add_subplot(gs[0,0])
    ax_t.set_facecolor(PANEL); ax_t.axis("off")
    ax_t.set_xlim(0,1); ax_t.set_ylim(0,1)
    ax_t.set_title("Topology  (Minimal — 2 nodes)", color=BLUE, fontsize=11)
    node(ax_t, 0.22, 0.60, 0.28, 0.24, "STA\n(Initiator)", PURPLE, fontsize=11)
    node(ax_t, 0.78, 0.60, 0.28, 0.24, "AP\n(Responder)", LBLUE,  fontsize=11)
    ax_t.annotate("",xy=(0.64,0.62),xytext=(0.36,0.62),
        arrowprops=dict(arrowstyle="<->",color=LGREY,lw=2.5))
    ax_t.text(0.50, 0.71, "d = 2.0 m   (fixed)", ha="center", fontsize=10, color=GREY)
    ax_t.text(0.50, 0.33, "802.11mc FTM  ·  YansWifi  2.4 GHz", ha="center",
              fontsize=9.5, color=FG)
    ax_t.text(0.50, 0.20, "WirelessFtmErrorModel  ·  10×10 indoor map",
              ha="center", fontsize=9.5, color=FG)
    ax_t.text(0.50, 0.08, "True RTT = 2 × 2.0m / 3×10⁸ m/s = 13 333 ps",
              ha="center", fontsize=9.5, color=TEAL, fontweight="bold")

    # TOP RIGHT: T1-T4 protocol diagram using matplotlib
    ax_p = fig.add_subplot(gs[0,1])
    ax_p.set_facecolor(PANEL)
    ax_p.set_xlim(0,10); ax_p.set_ylim(0,5)
    ax_p.axis("off")
    ax_p.set_title("FTM Exchange Protocol  (T1–T4)", color=BLUE, fontsize=11)
    # Lanes
    ap_y, sta_y = 4.0, 1.2
    ax_p.plot([0.5,9.5],[ap_y,ap_y],  color=BORDER, lw=1.5)
    ax_p.plot([0.5,9.5],[sta_y,sta_y],color=BORDER, lw=1.5)
    ax_p.text(0.2, ap_y,  "AP",  va="center", color=LBLUE,  fontsize=12, fontweight="bold")
    ax_p.text(0.2, sta_y, "STA", va="center", color=PURPLE, fontsize=12, fontweight="bold")
    # Arrows
    t1x,t2x,t3x,t4x = 2.0,4.5,6.0,8.5
    ax_p.annotate("",xy=(t2x,sta_y),xytext=(t1x,ap_y),
        arrowprops=dict(arrowstyle="-|>",color=LGREEN,lw=2))
    ax_p.annotate("",xy=(t4x,ap_y),xytext=(t3x,sta_y),
        arrowprops=dict(arrowstyle="-|>",color=AMBER,lw=2))
    ax_p.text((t1x+t2x)/2, (ap_y+sta_y)/2+0.2, "FTM frame",
              ha="center", color=LGREEN, fontsize=9, style="italic")
    ax_p.text((t3x+t4x)/2, (ap_y+sta_y)/2+0.2, "ACK",
              ha="center", color=AMBER, fontsize=9, style="italic")
    for tx,lane,lbl,col in [(t1x,ap_y,"T1\n(send)",LBLUE),(t2x,sta_y,"T2\n(recv)",PURPLE),
                             (t3x,sta_y,"T3\n(send)",PURPLE),(t4x,ap_y,"T4\n(recv)",LBLUE)]:
        ax_p.plot([tx,tx],[lane-0.3,lane+0.3], color=col, lw=2.5)
        ax_p.text(tx, lane+0.6, lbl, ha="center", color=col, fontsize=9, fontweight="bold")
    ax_p.text(5.25, 0.4, "RTT = (T4 − T1) − (T3 − T2)",
              ha="center", fontsize=11, fontweight="bold", color=FG,
              bbox=dict(facecolor=DARK, edgecolor=BORDER, pad=5, boxstyle="round"))

    # BOTTOM LEFT: parameters
    ax_par = fig.add_subplot(gs[1,0])
    param_table(ax_par, [
        ["Parameter",       "Value"],
        ["STA distance",    "2.0 m  (fixed placement)"],
        ["FTM mode",        "ASAP  (As Soon As Possible)"],
        ["Bursts",          "1 burst per session"],
        ["Frames per burst","2 FTM frames"],
        ["Channel",         "YansWifi  2.4 GHz"],
        ["Error model",     "WirelessFtmErrorModel"],
        ["Indoor map",      "10×10 grid  (multipath simulation)"],
        ["Runs",            "15 independent simulations"],
        ["True RTT",        "13 333 ps  (2m at c = 3×10⁸ m/s)"],
    ], title="FTM Configuration", col_xs=[0.0,0.36], row_h=0.092, fontsize=10)

    # BOTTOM RIGHT: ns-3 fixes applied
    ax_fix = fig.add_subplot(gs[1,1])
    param_table(ax_fix, [
        ["Fix #",   "Description"],
        ["Fix 1",   "OffsetCorrection crash — IsNull() guard added"],
        ["Fix 2",   "EndSession use-after-free — Ptr<FtmSession> self-ref"],
        ["Fix 3",   "PhyRxBegin size guard — 10 bytes min (was 24)"],
        ["Fix 4",   "FTM_Enabled attribute — replaces FTM_Responder"],
        ["Fix 5",   "mgt-action-headers.cc — FTM_REQUEST/RESPONSE"],
        ["Source",  "ns-3.36 FTM subsystem → patched for ns-3.48"],
        ["Impact",  "Stable multi-burst FTM sessions, no crashes"],
    ], title="ns-3.36 → ns-3.48 Bug Fixes  (5 fixes)", col_xs=[0.0,0.16], row_h=0.112, fontsize=10)
    return save_frame(fig, "04_ftm")

# ══════════════════════════════════════════════════════════════════════════════
# FRAME 5 — DRA: topology + RU allocation scheme + EDCA mapping
# ══════════════════════════════════════════════════════════════════════════════
def frame_dra():
    fig = make_fig(
        "Dynamic RU Allocation  —  Wi-Fi 6 OFDMA + TAS-EDCA Mapping  |  6 STAs  |  16 RUs",
        "802.11ax OFDMA Resource Unit scheduling aligned with TAS gate windows")

    gs = gridspec.GridSpec(2, 2, figure=fig,
                           top=0.91, bottom=0.07, left=0.04, right=0.99,
                           hspace=0.50, wspace=0.28)

    # TOP LEFT: topology
    ax_t = fig.add_subplot(gs[0,0])
    ax_t.set_facecolor(PANEL); ax_t.axis("off")
    ax_t.set_xlim(0,1); ax_t.set_ylim(0,1)
    ax_t.set_title("Network Topology  (Dual-Connected STAs)", color=BLUE, fontsize=11)
    # STA group box
    ax_t.add_patch(mpatches.FancyBboxPatch((0.02,0.15),0.22,0.72,
        boxstyle="round,pad=0.01", facecolor=DARK, edgecolor=BORDER, lw=1))
    ax_t.text(0.13, 0.92, "6 STAs", ha="center", color=BLUE, fontsize=10, fontweight="bold")
    ax_t.text(0.13, 0.82, "STA-0 to STA-5", ha="center", color=FG, fontsize=9)
    ax_t.text(0.13, 0.71, "Dual-Connected:", ha="center", color=GREY, fontsize=8.5)
    ax_t.text(0.13, 0.61, "WiFi + LTE", ha="center", color=GREY, fontsize=8.5)
    cols6 = [LBLUE,PURPLE,TEAL,ORANGE,LGREEN,RED]
    for i,c in enumerate(cols6):
        ax_t.add_patch(mpatches.FancyBboxPatch((0.04+i*0.033,0.20),0.026,0.10,
            boxstyle="square,pad=0", facecolor=c, linewidth=0))
    # WiFi path
    ax_t.text(0.54, 0.82, "WiFi 802.11ax OFDMA", ha="center", fontsize=8, color=GREY)
    ax_t.plot([0.24,0.36],[0.62,0.62], color=BORDER, lw=1.5)
    node(ax_t, 0.44, 0.62, 0.13, 0.16, "AP", ORANGE, fontsize=10)
    ax_t.annotate("",xy=(0.58,0.62),xytext=(0.51,0.62),
        arrowprops=dict(arrowstyle="-|>",color=ORANGE,lw=1.5))
    node(ax_t, 0.66, 0.62, 0.13, 0.16, "Sw", AMBER, fontsize=10)
    ax_t.annotate("",xy=(0.79,0.62),xytext=(0.73,0.62),
        arrowprops=dict(arrowstyle="-|>",color=AMBER,lw=1.5))
    node(ax_t, 0.88, 0.62, 0.14, 0.16, "ETH", LGREEN, fontsize=10)
    # LTE path
    ax_t.text(0.54, 0.45, "LTE  LteHelper + EPC", ha="center", fontsize=8, color=GREY)
    ax_t.plot([0.24,0.36],[0.35,0.35], color=BORDER, lw=1.5)
    node(ax_t, 0.44, 0.35, 0.13, 0.16, "gNB", LBLUE, fontsize=10)
    ax_t.annotate("",xy=(0.58,0.35),xytext=(0.51,0.35),
        arrowprops=dict(arrowstyle="-|>",color=LBLUE,lw=1.5))
    node(ax_t, 0.68, 0.35, 0.16, 0.16, "P-GW", PURPLE, fontsize=10)

    # TOP RIGHT: RU allocation grid
    ax_ru = fig.add_subplot(gs[0,1])
    ax_ru.set_facecolor(PANEL); ax_ru.axis("off")
    ax_ru.set_title("RU Allocation Grid  (16 RUs, 6 allocated)", color=BLUE, fontsize=11)
    ax_ru.set_xlim(0,1); ax_ru.set_ylim(0,1)
    ru_colors = cols6 + [DARK]*10
    ru_labels = [f"STA-{i}\nRU{i}" for i in range(6)] + [f"RU{i}\n(idle)" for i in range(6,16)]
    for i in range(16):
        r,c = i//8, i%8
        x0 = 0.04 + c*0.118; y0 = 0.52 - r*0.46
        ax_ru.add_patch(mpatches.FancyBboxPatch((x0,y0),0.10,0.38,
            boxstyle="round,pad=0.01", facecolor=ru_colors[i],
            edgecolor=BG, linewidth=1.0))
        tc = BG if i<6 else GREY
        ax_ru.text(x0+0.05, y0+0.19, ru_labels[i], ha="center", va="center",
                   fontsize=7.5, color=tc, fontweight="bold" if i<6 else "normal")
    ax_ru.text(0.5, 0.10, "RU-0 to RU-5: EXCLUSIVE  ·  RU-6 to RU-15: IDLE (available for growth)",
               ha="center", fontsize=8.5, color=GREY)

    # BOTTOM LEFT: TAS-EDCA schedule
    ax_gcl = fig.add_subplot(gs[1,0])
    gcl_chart(ax_gcl, [
        ("VO (AC3)", [(0,25,AMBER,"0–25 ms"),(25,100,DARK,"")]),
        ("VI (AC2)", [(0,25,DARK,""),(25,50,LBLUE,"25–50 ms"),(50,100,DARK,"")]),
        ("BE (AC1)", [(0,50,DARK,""),(50,75,TEAL,"50–75 ms"),(75,100,DARK,"")]),
        ("BK (AC0)", [(0,75,DARK,""),(75,100,GREY,"75–100 ms")]),
    ], 100, xlabel="Time  (ms / 100 ms cycle)")
    ax_gcl.set_title("TAS-EDCA Mapping  (100 ms cycle)", color=BLUE)
    ax_gcl.set_xticks([0,25,50,75,100])

    # BOTTOM RIGHT: parameters
    ax_par = fig.add_subplot(gs[1,1])
    param_table(ax_par, [
        ["Parameter",        "Value"],
        ["STAs",             "6  (STA-0 through STA-5)"],
        ["Total RUs",        "16  (802.11ax OFDMA sub-channels)"],
        ["Allocated RUs",    "6  (1 exclusive per STA)"],
        ["Idle RUs",         "10  (available for growth)"],
        ["RU update period", "Every 1 s based on FlowMonitor feedback"],
        ["Traffic",          "UDP CBR  +  OnOff application"],
        ["Simulation time",  "10 s"],
        ["EDCA VO (AC3)",    "Highest priority  ·  TAS gate 0–25 ms"],
        ["EDCA VI (AC2)",    "Video traffic  ·  TAS gate 25–50 ms"],
        ["EDCA BE (AC1)",    "Best effort  ·  TAS gate 50–75 ms"],
        ["EDCA BK (AC0)",    "Background  ·  TAS gate 75–100 ms"],
    ], title="DRA Configuration", col_xs=[0.0,0.38], row_h=0.077, fontsize=10)
    return save_frame(fig, "05_dra")

# ══════════════════════════════════════════════════════════════════════════════
# FRAME 6 — QoS: topology + TAS schedule + EDCA TXOP parameters
# ══════════════════════════════════════════════════════════════════════════════
def frame_qos():
    fig = make_fig(
        "QoS Traffic Classes  —  IEEE 802.1Qbv TAS + 802.11ax EDCA  |  2 STAs  |  100 Flows",
        "5 traffic classes: Emergency(VO)  Voice(VO)  Video(VI)  Best-Effort  Background  |  TAS + EDCA TXOP")

    gs = gridspec.GridSpec(2, 2, figure=fig,
                           top=0.91, bottom=0.07, left=0.04, right=0.99,
                           hspace=0.50, wspace=0.28)

    # TOP LEFT: topology
    ax_t = fig.add_subplot(gs[0,0])
    ax_t.set_facecolor(PANEL); ax_t.axis("off")
    ax_t.set_xlim(0,1); ax_t.set_ylim(0,1)
    ax_t.set_title("Network Topology  (2 STAs, 5 traffic classes)", color=BLUE, fontsize=11)
    node(ax_t, 0.12, 0.72, 0.18, 0.20, "STA-0\n(Emrg+Voice)", AMBER,   fontsize=9)
    node(ax_t, 0.12, 0.35, 0.18, 0.20, "STA-1\n(Video+BE+BK)", LBLUE,  fontsize=9)
    node(ax_t, 0.42, 0.54, 0.16, 0.20, "AP",        ORANGE, fontsize=11)
    node(ax_t, 0.65, 0.54, 0.18, 0.20, "Sw (TAS)",  AMBER,  fontsize=10)
    node(ax_t, 0.88, 0.54, 0.16, 0.20, "Host",      LGREEN, fontsize=11)
    ax_t.plot([0.21,0.34],[0.72,0.56], color=LGREY, lw=1.2, ls="--")
    ax_t.plot([0.21,0.34],[0.35,0.52], color=LGREY, lw=1.2, ls="--")
    ax_t.annotate("",xy=(0.56,0.54),xytext=(0.50,0.54),
        arrowprops=dict(arrowstyle="-|>",color=ORANGE,lw=1.5))
    ax_t.annotate("",xy=(0.80,0.54),xytext=(0.74,0.54),
        arrowprops=dict(arrowstyle="-|>",color=AMBER,lw=1.5))
    ax_t.text(0.50, 0.88, "Wi-Fi 6  802.11ax  (2 STAs, 5 traffic classes)", ha="center",
              fontsize=9.5, color=FG)
    ax_t.text(0.50, 0.14, "100 flows total  ·  0 drops expected  ·  sub-ms delay all classes",
              ha="center", fontsize=9, color=TEAL, fontweight="bold")

    # TOP RIGHT: parameters + EDCA TXOP
    ax_par = fig.add_subplot(gs[0,1])
    param_table(ax_par, [
        ["Parameter",        "Value"],
        ["STAs",             "2  (STA-0 and STA-1)"],
        ["Traffic classes",  "5  (Emergency, Voice, Video, BE, Background)"],
        ["Total flows",      "100  (20 per class)"],
        ["Simulation time",  "60 s"],
        ["TAS cycle",        "100 ms"],
        ["Wi-Fi standard",   "802.11ax  2.4 GHz"],
        ["EDCA VO TXOP",     "1 536 µs  (Emergency + Voice)"],
        ["EDCA VI TXOP",     "3 008 µs  (Video)"],
        ["EDCA BE TXOP",     "1 984 µs  (Best Effort)"],
        ["EDCA BK TXOP",     "default  (Background)"],
    ], title="QoS Configuration", col_xs=[0.0,0.36], row_h=0.085, fontsize=10)

    # BOTTOM LEFT: TAS gate schedule
    ax_gcl = fig.add_subplot(gs[1,0])
    gcl_chart(ax_gcl, [
        ("Emergency (VO)", [(0,20,RED,"0–20 ms"),(20,100,DARK,"CLOSED")]),
        ("Voice (VO)",     [(0,20,DARK,""),(20,40,AMBER,"20–40 ms"),(40,100,DARK,"CLOSED")]),
        ("Video (VI)",     [(0,40,DARK,""),(40,65,LBLUE,"40–65 ms"),(65,100,DARK,"")]),
        ("Best Effort",    [(0,65,DARK,""),(65,85,TEAL,"65–85 ms"),(85,100,DARK,"")]),
        ("Background",     [(0,85,DARK,""),(85,100,GREY,"85–100 ms")]),
    ], 100, xlabel="Time  (ms / 100 ms cycle)")
    ax_gcl.set_title("TAS Gate Schedule  (100 ms cycle)", color=BLUE)
    ax_gcl.set_xticks([0,20,40,65,85,100])

    # BOTTOM RIGHT: class design rationale
    ax_r = fig.add_subplot(gs[1,1])
    param_table(ax_r, [
        ["Class",          "Gate window",  "TXOP",      "Design intent"],
        ["Emergency (VO)", "0–20 ms",      "1 536 µs",  "Highest priority, first gate"],
        ["Voice (VO)",     "20–40 ms",     "1 536 µs",  "Low latency voice traffic"],
        ["Video (VI)",     "40–65 ms",     "3 008 µs",  "Large TXOP for video bursts"],
        ["Best Effort",    "65–85 ms",     "1 984 µs",  "Default data traffic"],
        ["Background",     "85–100 ms",    "default",   "Lowest priority, last gate"],
    ], title="Traffic Class Design", col_xs=[0.0,0.25,0.44,0.58], row_h=0.155, fontsize=10)
    return save_frame(fig, "06_qos")

# ══════════════════════════════════════════════════════════════════════════════
# FRAME 7 — Summary
# ══════════════════════════════════════════════════════════════════════════════
def frame_summary():
    fig = make_fig(
        "DetNetWiFi ns-3.48  —  All Scenarios Summary",
        "6 scenario groups  ·  TSN · TSNWiFi · DetNetWiFi · FTM · DRA · QoS  ·  All scenarios: return code 0")

    gs = gridspec.GridSpec(1, 2, figure=fig,
                           top=0.91, bottom=0.06, left=0.03, right=0.99,
                           wspace=0.07)

    ax_l = fig.add_subplot(gs[0,0])
    param_table(ax_l, [
        ["Group",       "Sc.",   "Topology",                "Key parameter",       "Standard"],
        ["TSN",         "Ex.1",  "P2P 2 nodes",             "5 Mbps, 20 s",        "802.1Qbv"],
        ["TSN",         "Ex.2",  "P2P 2 nodes multi-GCL",   "5 Mbps, 60 s",        "802.1Qbv"],
        ["TSN",         "Ex.3",  "CSMA 4 nodes",            "100 Mbps, 10 s",      "802.1Qbv"],
        ["TSN",         "Ex.4",  "CSMA 4+ nodes",           "100 Mbps, 60 s",      "802.1Qbv"],
        ["TSN",         "Ex.5",  "CSMA alt GCL",            "100 Mbps, 60 s",      "802.1Qbv"],
        ["TSNWiFi",     "Sc.6",  "3 STA + AP + 2 Sw",      "TWT 50ms, TAS 100ms", "802.11ax+1Qbv"],
        ["DRA",         "Sc.7",  "6 STA dual WiFi+LTE",     "16 RUs, 1s update",   "802.11ax+1Qbv"],
        ["QoS",         "Sc.8",  "2 STA + AP + Sw",        "5 classes, 100 flows","802.11ax+1Qbv"],
        ["DetNetWiFi",  "Sc.9",  "2 AP + 3 STA + 2 Sw",   "11 flows, co-OFDMA",  "802.11ax+1Qbv"],
        ["FTM",         "Sc.10", "1 AP + 1 STA, d=2m",     "15 runs, ASAP mode",  "802.11mc"],
    ], title="Scenario Overview — Topologies & Parameters",
       col_xs=[0.0,0.14,0.25,0.52,0.76], row_h=0.083, fontsize=9.5)

    ax_r = fig.add_subplot(gs[0,1])
    param_table(ax_r, [
        ["Standard",         "Role in DetNetWiFi"],
        ["IEEE 802.1Qbv",    "Time-Aware Shaper — gate scheduling for deterministic egress queuing"],
        ["IEEE 802.11ax",    "Wi-Fi 6 — OFDMA multi-user, TWT power/schedule management"],
        ["IEEE 802.11mc",    "FTM ranging — T1/T2/T3/T4 timestamps, picosecond precision"],
        ["DetNet RFC 8655",  "Deterministic flow model over mixed wired + wireless segments"],
        ["─"*16,             "─"*52],
        ["ns-3 version",     "ns-3.48  (5 FTM bugs fixed from ns-3.36)"],
        ["Wired drops",      "0 across all scenarios"],
        ["Exit status",      "All scenarios return code 0"],
        ["Traffic",          "UDP Echo / CBR / VideoStream / OnOff"],
        ["─"*16,             "─"*52],
        ["P2P link",         "5 Mbps point-to-point"],
        ["CSMA link",        "100 Mbps shared bus"],
        ["Wi-Fi channel",    "802.11ax 2.4 GHz YansWifi"],
        ["TAS cycles",       "1 s (TSN wired)  /  100 ms (Wi-Fi scenarios)"],
        ["OFDMA RUs",        "16 total, 6 allocated exclusively (DRA scenario)"],
    ], title="Standards & Implementation", col_xs=[0.0,0.28], row_h=0.057, fontsize=9.5)
    return save_frame(fig, "07_summary")

# ══════════════════════════════════════════════════════════════════════════════
import os as _os
FRAMES_ONLY = _os.environ.get("FRAMES_ONLY","0") == "1"

CAPTIONS = {
    "title":       "DetNetWiFi demo. Six scenario groups on ns-3.48: TSN wired examples, TSNWifi, Scenario 1, FTM ranging, Dynamic RU Allocation, and QoS Traffic Classes.",
    "tsn":         "TSN wired examples 1 through 5. P2P topology for examples 1 and 2. CSMA bus with 4 or more nodes for examples 3, 4, and 5. All use IEEE 802.1Qbv Time-Aware Shaper with a 1 second gate cycle.",
    "tsn_plot":    "Simulation results. GCL chart shows gate windows. Bar chart shows speed from 48 to 1666 times real-time. Table shows topology summary.",
    "tsnwifi":     "TSNWifi Scenario 6. Three Wi-Fi 6 stations connect via access point to two TAS-enabled switches and three wired hosts. TWT alternates 50 millisecond awake windows for W0 and W1.",
    "tsnwifi_plot":"Measurement results. Per-STA throughput, delay, jitter, PDR, and flow counts.",
    "sc1":         "DetNetWiFi Scenario 1. Two access points share the same channel. 11 flows over 10 seconds. Co-OFDMA probabilistic model determines resource unit sharing. FTM synchronises clocks.",
    "sc1_plot":    "Per-flow PDR, throughput, delay, and jitter for all 11 flows across both AP paths.",
    "ftm":         "FTM Ranging scenario. One access point and one station at 2 metres. IEEE 802.11mc four-timestamp exchange measures round-trip time. 15 independent runs. 5 bugs fixed from ns-3.36.",
    "ftm_plot":    "RTT distribution histogram, box plot, and T1 through T4 protocol diagram.",
    "dra":         "Dynamic RU Allocation. Six dual-connected stations each receive one exclusive resource unit from 16 available. TAS gates align with EDCA access categories in a 100 millisecond cycle.",
    "dra_plot":    "RU allocation grid and per-flow throughput, latency, and jitter results.",
    "qos":         "QoS Traffic Classes. Five classes: Emergency, Voice, Video, Best Effort, and Background. TAS gate schedule and EDCA TXOP limits create strict priority ordering for 100 flows.",
    "qos_plot":    "Gate schedule, TXOP limits, throughput, delay, and jitter per traffic class.",
    "summary":     "All DetNetWiFi scenarios verified on ns-3.48. IEEE 802.1Qbv TAS, 802.11ax OFDMA and TWT, 802.11mc FTM, and DetNet RFC 8655 flow model.",
}

print("Rendering frames...")
ft   = frame_title()
ftsn = frame_tsn()
ftwi = frame_tsnwifi()
fsc1 = frame_scenario1()
fftm = frame_ftm()
fdra = frame_dra()
fqos = frame_qos()
fsum = frame_summary()

if FRAMES_ONLY:
    print("FRAMES_ONLY=1 — written to", FRAMD)
    sys.exit(0)

plot_files = ["v2_p1_tsn_gcl","v2_p2_tsnwifi","v2_p3_scenario1",
              "v2_p4_ftm","v2_p5_dra","v2_p6_qos"]
missing = [p for p in plot_files if not _os.path.exists(f"{PLOTD}/{p}.png")]
if missing:
    print(f"ERROR: Missing plots: {missing}\nRun make_plots_v2.py first.")
    sys.exit(1)

print("Scaling plot frames...")
pp_tsn = plot_frame("v2_p1_tsn_gcl")
pp_twi = plot_frame("v2_p2_tsnwifi")
pp_sc1 = plot_frame("v2_p3_scenario1")
pp_ftm = plot_frame("v2_p4_ftm")
pp_dra = plot_frame("v2_p5_dra")
pp_qos = plot_frame("v2_p6_qos")

print("Building segments...")
C = CAPTIONS
segs_list = [
    still("s00_hold",    ft,     1.5),
    seg(  "s00_title",   ft,     C["title"]),
    still("s01_hold",    ftsn,   0.8),
    seg(  "s01_tsn",     ftsn,   C["tsn"]),
    seg(  "s01_plt",     pp_tsn, C["tsn_plot"]),
    still("s02_hold",    ftwi,   0.8),
    seg(  "s02_twi",     ftwi,   C["tsnwifi"]),
    seg(  "s02_plt",     pp_twi, C["tsnwifi_plot"]),
    still("s03_hold",    fsc1,   0.8),
    seg(  "s03_sc1",     fsc1,   C["sc1"]),
    seg(  "s03_plt",     pp_sc1, C["sc1_plot"]),
    still("s04_hold",    fftm,   0.8),
    seg(  "s04_ftm",     fftm,   C["ftm"]),
    seg(  "s04_plt",     pp_ftm, C["ftm_plot"]),
    still("s05_hold",    fdra,   0.8),
    seg(  "s05_dra",     fdra,   C["dra"]),
    seg(  "s05_plt",     pp_dra, C["dra_plot"]),
    still("s06_hold",    fqos,   0.8),
    seg(  "s06_qos",     fqos,   C["qos"]),
    seg(  "s06_plt",     pp_qos, C["qos_plot"]),
    still("s07_hold",    fsum,   0.8),
    seg(  "s07_sum",     fsum,   C["summary"]),
]

print("Concatenating...")
concat(segs_list, OUT)
total = fdur(OUT)
print(f"Output: {_os.path.abspath(OUT)}")
