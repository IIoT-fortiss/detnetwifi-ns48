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
```

Pass command-line arguments after `--`:

```bash
./ns3 run tsn-example1 -- --PrintHelp
```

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

`demo/detnetwifi_demo.mp4` — recorded simulation run showing DetNet flows over a Wi-Fi 6 access point with FTM-based synchronisation and TWT sleep cycles.

## Authors and Version History

| Version | Authors | Year |
|---------|---------|------|
| **ns-3.34** (original) | Sugandh Mohan, Ahmed Ansari, Rute C. Sofia | 2023 |
| **ns-3.36** port | Samyuktha Indrasena, Sai Geetha Mada, Rute C. Sofia | 2024–2025 |
| **ns-3.48** port | Rute C. Sofia | 2026 |

The original ns-3.34 implementation was developed at **fortiss GmbH**.
The `tsnwifi` module also includes contributions from
Chitiphat Chongaraemsang (fortiss GmbH).

The wired TSN examples (`tsn-example1`–`tsn-example5`) are based on work by
Luca Wendling and Dennis Krummacker (TU Kaiserslautern, 2020).

## License

GNU General Public License version 2 — see individual source files for copyright notices.
