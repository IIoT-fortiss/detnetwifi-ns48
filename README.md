# detnetwifi — DetNet/TSN over Wi-Fi for ns-3.48

Extensions to ns-3.48 that enable **DetNet/TSN over Wi-Fi** simulation.  
Originally developed at [fortiss GmbH](https://www.fortiss.org); subsequently
ported to ns-3.36 and ns-3.48.

## What is included

| Path | Purpose |
|------|---------|
| `src/tsnwifi/` | New `tsnwifi` ns-3 module: Wi-Fi setup, FTM-based time synchronisation, TWT sleep/awake cycle, STA priority, action-frame injection |
| `src/wifi/model/` | Modified ns-3.48 wifi model files that add FTM (802.11mc) support and TSN hooks into AP/STA MAC and FTM manager/session |
| `src/wifi/helper/` | Modified ns-3.48 wifi helper files |
| `scratch/tsn-example1…5/` | Example simulations (wired TSN topology) |
| `scratch/Dynamic-RU-Allocation/` | Wi-Fi 6 dynamic resource-unit allocation example |
| `scratch/QoS-Traffic-Classes/` | QoS traffic class shaping example |
| `scratch/TSNWifi/` | Mixed wired+wireless TSN scenario with TWT scheduling |
| `scratch/DetNetWifi-Scenario1/` | Multi-AP co-OFDMA coordination scenario with FTM sync |
| `scratch/DetNetWifi-FTM-example/` | Standalone FTM ranging example (1 AP, 1 STA) |
| `src/wifi/ftm_map/` | FTM error map files for wireless ranging error model |
| `demo/detnetwifi_demo.mp4` | Recorded demonstration |

## Prerequisites

- **ns-3.48** (stock release — includes the built-in `tsn` and `clock` modules)
- C++17 compiler (GCC 9+ or Clang 10+)
- CMake ≥ 3.25
- Standard ns-3.48 build dependencies (see the [ns-3 installation guide](https://www.nsnam.org/docs/tutorial/html/getting-started.html))

Download ns-3.48:

```bash
wget https://www.nsnam.org/releases/ns-allinone-3.48.tar.bz2
tar xjf ns-allinone-3.48.tar.bz2
# The ns-3.48 tree is at ns-allinone-3.48/ns-3.48/
```

## Installation

Clone this repository next to your ns-3.48 directory and run the install script:

```bash
git clone <this-repo-url> detnetwifi-ns48
cd detnetwifi-ns48
./install.sh /path/to/ns-allinone-3.48/ns-3.48
```

The script:
1. Copies `src/tsnwifi/` into `ns-3.48/src/tsnwifi/` (new module)
2. Overwrites the modified `src/wifi/model/` and `src/wifi/helper/` files
3. Copies all `scratch/` examples into `ns-3.48/scratch/`

### Manual installation

If you prefer, copy the files by hand:

```bash
NS3=/path/to/ns-allinone-3.48/ns-3.48

# New module
cp -r src/tsnwifi   $NS3/src/

# Modified wifi files
cp src/wifi/model/* $NS3/src/wifi/model/
cp src/wifi/helper/* $NS3/src/wifi/helper/

# Examples
cp -r scratch/*     $NS3/scratch/
```

## Build

```bash
cd /path/to/ns-allinone-3.48/ns-3.48
./ns3 configure --enable-examples --enable-tests
./ns3 build
```

A successful build will include the `tsnwifi` module:

```
-- Configuring done
...
tsnwifi
```

## Running examples

All examples are run from the ns-3.48 root with `./ns3 run`:

```bash
cd /path/to/ns-allinone-3.48/ns-3.48

# Wired TSN examples (TAS queue disc, DetNet flows)
./ns3 run tsn-example1
./ns3 run tsn-example2
./ns3 run tsn-example3
./ns3 run tsn-example4
./ns3 run tsn-example5

# Wi-Fi 6 Dynamic RU Allocation
./ns3 run DRA

# QoS Traffic Classes with Time-Aware Shaper
./ns3 run QoS_Traffic_classes

# Mixed wired+wireless TSN with TWT scheduling
./ns3 run TSNWifi

# Multi-AP co-OFDMA with FTM time synchronisation
./ns3 run DetNetWiFi_Scenario1

# Standalone FTM ranging (accepts optional CLI params)
./ns3 run DetNetWifi-FTM-example
./ns3 run DetNetWifi-FTM-example -- --ftms=5 --burst_exponent=1 --dist=5
```

Pass command-line arguments after `--`:

```bash
./ns3 run tsn-example1 -- --PrintHelp
```

## Scenario descriptions

### `TSNWifi`

**Topology:** three wireless STAs (W1, W2, W3) connect to a single Wi-Fi 6 AP; the AP bridges to a two-switch wired TSN backbone that serves three wired ethernet hosts (n4, n5, n6).

```
Wifi 192.168.1.0                         LAN 192.168.5.0
    W1 ----\                                /--- n4
    W2 ----- AP ---- Switch0 ---- Switch1 ----- n5
    W3 ----/                                \--- n6
```

**Key elements:**
- `WifiSetup` configures an IEEE 802.11ax (Wi-Fi 6) infrastructure BSS
- `SleepCycleApplication` implements TWT (Target Wake Time) scheduling: W1 and W2 alternate 50 ms awake/sleep windows offset by 50 ms; W3 is always awake
- `SendActionFrameApplication` injects 802.11 Action frames to signal TWT parameters
- `SwitchTraceApplication` traces bridged packet forwarding at the AP
- TAS (Time-Aware Shaper) queue discipline on Switch0/Switch1 alternates priority-5 and priority-0 gate windows (20 ms / 30 ms) in a 100 ms cycle
- Flow monitor collects per-flow PDR, delay, jitter, and throughput statistics

---

### `DetNetWifi-Scenario1` (`DetNetWiFI_Scenario1`)

**Topology:** two overlapping BSSs — AP1 serves W3, AP2 serves W1; W2 is shared/visible to both. Both APs connect to the same two-switch wired backbone, which in turn connects three wired ethernet hosts.

```
    W3 -- AP1 ----\                       /---- ETH1
                   +-- Switch0 -- Switch1 ----- ETH2
    W1 -- AP2 ----/                       \---- ETH3
         (W2 overlaps both BSSs)
```

**Key elements:**
- Co-OFDMA probabilistic sharing: the two APs share the primary channel based on tunable probabilities, modelling multi-AP coordination in overlapping coverage areas
- `FtmSync` helper: FTM-based time synchronisation between STAs and APs; uses `LocalClock` / `PerfectClockModelImpl` to maintain per-node clocks and measures RTT via 802.11mc FTM exchanges
- TWT awake/sleep scheduling (same pattern as `TSNWifi`)
- `StaPriority` sets per-STA QoS priority for traffic classification
- Custom packet header (`myheader.h`) tags DetNet flows for end-to-end tracking
- TAS queue disciplines on both switches; flow monitor reports aggregate PDR/delay/jitter/throughput

---

### `DetNetWifi-FTM-example` (`ftm-example`)

**Topology:** minimal two-node scenario — one STA and one AP on a shared channel.

```
    STA (192.168.x.x) <------ 802.11n ------> AP
            (FTM Initiator)              (FTM Responder)
```

**Key elements:**
- Demonstrates the full IEEE 802.11mc Fine Timing Measurement (FTM) exchange: STA initiates a session, AP responds; T1/T2/T3/T4 timestamps are captured at PHY-layer transmission/reception events
- `WirelessFtmErrorModel` adds realistic ranging errors using a pre-computed map (`src/wifi/ftm_map/10x10.map`)
- `FtmParams` configures burst count, burst duration, FTMs-per-burst, and inter-burst period via CLI args (`--ftms`, `--burst_exponent`, `--burst_duration`, `--burst_period`)
- `SessionOver` callback prints the mean measured RTT in picoseconds
- Fixed-RSS loss model and 802.11n PHY; time resolution set to picoseconds for accurate FTM timestamps

---

### `Dynamic-RU-Allocation` (`DRA`)

Wi-Fi 6 (802.11ax) OFDMA resource-unit scheduling example. Demonstrates dynamic RU allocation across multiple STAs sharing uplink/downlink OFDMA transmissions.

---

### `QoS-Traffic-Classes` (`QoS_Traffic_classes`)

Mixed-priority traffic shaping over a Wi-Fi link with a Time-Aware Shaper (TAS) queue discipline. Validates that high-priority (priority 5) frames are consistently dequeued ahead of best-effort traffic during gate-open windows.

---

### `tsn-example1` – `tsn-example5`

Wired TSN topology examples using the built-in `tsn` module. Each example configures a linear chain of TSN bridges with TAS queue disciplines and DetNet flows; they serve as baselines for comparing wired vs. wireless TSN behaviour.

---

## Module overview

### `tsnwifi`

The module lives at `src/tsnwifi/` and exposes:

| Class / helper | File | Description |
|----------------|------|-------------|
| `WifiSetup` | `model/wifi-setup.h` | Configures IEEE 802.11ax (Wi-Fi 6) infrastructure BSS with optional channel width, MCS, guard interval and frequency band |
| `SleepCycleApplication` | `model/sleep-cycle-application.h` | Models TWT (Target Wake Time) sleep/awake cycles on STA nodes |
| `StaPriority` | `model/Sta-priority.h` | Sets per-STA traffic priority for QoS classification |
| `SwitchTraceApplication` | `model/switch-trace-application.h` | Traces packet forwarding through the Wi-Fi AP acting as a bridge/switch |
| `SendActionFrameApplication` | `model/send-action-frame-application.h` | Injects 802.11 Action frames for signalling |
| `FtmSync` (helper) | `helper/ftm_sync.h` | Time synchronisation using FTM (802.11mc Fine Timing Measurement) |
| `FtmSelection` (helper) | `helper/ftm_selection.h` | Selects the best FTM responder among available STAs |

### Modified `wifi` files

The following files extend the stock ns-3.48 `wifi` module:

- **`ap-wifi-mac.{cc,h}`**, **`sta-wifi-mac.{cc,h}`**, **`wifi-mac.{cc,h}`** — add TWT association, action-frame callbacks, and per-flow priority queuing hooks
- **`ftm-manager.{cc,h}`**, **`ftm-session.{cc,h}`**, **`ftm-error-model.cc`** — extend FTM with ranging error models and session callbacks used by `FtmSync`
- **`wifi-helper.{cc,h}`**, **`wifi-mac-helper.{cc,h}`** — expose configuration options for the above extensions

## Demo

`demo/detnetwifi_demo.mp4` — 3-minute narrated video covering all 10 scenarios with matplotlib result plots.

`demo/plots/` — standalone result plots (dark-theme PNG, 130 dpi):

| File | Content |
|------|---------|
| `p1_tsn_speed.png` | TSN wired scenarios — simulation speed comparison (×real-time) |
| `p2_wireless_compare.png` | TSNWifi vs DetNetWiFi Sc.1 — PDR and throughput side-by-side |
| `p3_scenario1_flows.png` | DetNetWiFi Sc.1 — per-flow PDR, throughput, and delay for all 11 flows |
| `p4_qos.png` | QoS Traffic Classes — throughput and delay by access category (VO/VI/BE/BK) |
| `p5_ftm_rtt.png` | FTM ranging — RTT distribution histogram + box plot (15 runs, d=2 m) |
| `p6_dashboard.png` | All-scenarios overview dashboard |
| `p7_twt_schedule.png` | TSNWifi TWT + TAS gate schedule (100 ms cycle) |

To regenerate plots and video (requires `matplotlib`, `ffmpeg`, `espeak-ng`, `imagemagick`):

```bash
python3 demo/make_plots.py     # produces demo/plots/*.png
python3 demo/make_video.py     # produces detnetwifi_demo.mp4
```

## Authors and Version History

| Version | Authors | Year |
|---------|---------|------|
| **ns-3.34** (original) | Sugandh Mohan, Ahmed Ansari, Chitiphat Chongaraemsang, Rute C. Sofia | 2023 |
| **ns-3.36** port | Samyuktha Indrasena, Sai Geetha Mada, Rute C. Sofia | 2024–2025 |
| **ns-3.48** port | Rute C. Sofia | 2026 |

The original ns-3.34 implementation was developed at **fortiss GmbH**.

The wired TSN examples (`tsn-example1`–`tsn-example5`) are based on work by
Luca Wendling and Dennis Krummacker (TU Kaiserslautern, 2020).

## License

GNU General Public License version 2 — see individual source files for copyright notices.
