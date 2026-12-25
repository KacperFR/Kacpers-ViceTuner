<p align="center">
  <img src="assets/banner.jpg?v=2.2.0" alt="ViceTuner — GTA VI FPS Unlocker, Frame Generation, PS5 ReShade & Live Tuner" width="100%" />
</p>

<p align="center">
  <a href="https://github.com/KacperFR/Kacpers-ViceTuner/releases/latest"><img src="https://img.shields.io/github/v/release/KacperFR/Kacpers-ViceTuner?style=flat-square&color=ff3b9a&label=version" alt="Latest Version" /></a>
  <a href="https://github.com/KacperFR/Kacpers-ViceTuner/releases"><img src="https://img.shields.io/github/downloads/KacperFR/Kacpers-ViceTuner/total?style=flat-square&color=ff8a2b&label=downloads" alt="Total Downloads" /></a>
  <img src="https://img.shields.io/badge/Edition-Pro%20FrameGen%20Custom-ff3b9a?style=flat-square" alt="Pro FrameGen Custom Edition" />
  <img src="https://img.shields.io/badge/PS5%20Base%2FSlim%2FPro-14.00--14.42%20%2F%20ElNino-22d3ee?style=flat-square" alt="PS5 Base/Slim/Pro 14.00-14.42 / ElNino" />
  <a href="https://github.com/KacperFR/Kacpers-ViceTuner/actions/workflows/build.yml"><img src="https://img.shields.io/github/actions/workflow/status/KacperFR/Kacpers-ViceTuner/build.yml?branch=main&style=flat-square&label=build%20%26%20tests" alt="Build and Tests" /></a>
</p>

# Kacpers ViceTuner — Upgraded Custom Edition *(Better FrameGen & PS5 14.00–14.42 / ElNino)*

> [!IMPORTANT]
> # PS5 14.00–14.42 COMPATIBILITY GUIDE (RETAIL PSN / DISC vs. DECRYPTED FSELF / FPKG!)
>
> ## ✅ **GOOD NEWS (`v2.6.0` / upstream `v2.4.3b`):** RETAIL PSN & DISC COPIES OF GTA VI NOW WORK VIA **SAFE XOM DATA-ONLY MODE**!
>
> On PS5 **14.00–14.42**, normal PSN / retail disc eboots still have hardware **XOM (Execute-Only Memory)** on `.text` (code), so no payload can patch executable code without a hypervisor exploit — **however, `v2.6.0` automatically switches to Safe XOM Data-Only Mode (RAM-only data patching, zero crashes / zero kernel panics)** on retail copies (`01.000`–`01.002` & `01.003.001`) AND automatically detects readable **FW 14.xx FPKGs** (`prot=0x4` with `kstuff-ng` / `ElKerninoStuff`) to run in **Full Mode + Pro FrameGen**!
>
> ### Quick Check: What works on my GTA VI copy on PS5 14.00–14.42?
>
> | Your GTA VI copy on PS5 14.00–14.42 | Mode | What Works |
> |---|---|---|
> | **Normal PSN / Retail Disc / Official `.pkg`** *(hardware XOM `.text`, `01.000`–`01.002` & `01.003.001`)* | 🟡 **Safe XOM Data-Only Mode** | ✅ Live **FPS Cap (`30 / 40 / 60 FPS`)** with normal 1.0x speed, live **FPS Counter & Frame-Time Graph**, **Motion Blur**, **LOD Scale**, **Auto-FPS Dynamic LOD**, **Low Shadows (T1–T3)**, **Low Reflections**, **Low Volumetrics**, **Low RT BVH**, and **PS5 Pro Live PSSR Render Scale (`50% / 59% / 67%`) & Half-Res RT** *(toggle graphics tweaks in Web UI once in-game)*.<br>❌ Pro FrameGen, VRR LFC, 120 Hz hook, ReShade, Camera FOV, Skip Intro & Weather Fix still require decrypted `.text` (Full Mode). |
> | **Decrypted FPKG / FSELF build** *(e.g. `kstuff-ng` / `ElKerninoStuff` / decrypted dump)* | ✅ **Full Mode (100% Unlocked)** | ✅ Everything: **Pro FrameGen Suite** (Smooth 2x/3x, MOTION 2x, Low-Lat, Adaptive Cap, Anti-Ghosting, HUD Guard, Scene-Cut Guard, Split-Screen), **VRR LFC**, **120 Hz**, **DRS**, **PS5 ReShade**, **Camera FOV/Ultrawide**, **Skip Intro**, **Close Game Fix**, **Dynamic Weather**, **DualSense Shortcuts** & **Auto-AOB**. |

---

> **A heavily upgraded custom edition of ViceTuner featuring significantly better Frame Generation than the original — plus full PS5 FW 14.00–14.42 (`BreadJS/elnino`) support.**

**Author / Maintainer:** **[Kacper (@KacperFR)](https://github.com/KacperFR)** *(upgraded custom fork of [HSgod/ViceTuner](https://github.com/HSgod/ViceTuner) under GPL-3.0)*

**Kacpers ViceTuner** takes everything from the original ViceTuner and overhauls the native PS5 Oberon (`gfx1013`) Frame Generation engine, frame pacer, and Web UI. **The Frame Generation here is noticeably better than the original ViceTuner**—cleaner, smoother, and far more stable—with live anti-ghosting, universal HUD protection, scene-cut stability guards, adaptive output FPS capping, automatic dip bypass, selectable pacing damping, and a built-in GPU split-screen comparison overlay. Everything is packed into a single `.elf` payload for jailbroken **PS5** & **PS5 Pro** consoles (with **full firmware support from 14.00 all the way to 14.42 via [BreadJS/elnino](https://github.com/BreadJS/elnino)**), without modifying any game files on disk.

### Why Kacpers ViceTuner vs. Original ViceTuner?

| Upgrade | Original ViceTuner (`v2.4.3b`) | **Kacpers ViceTuner `v2.6.0` (Pro FG + `v2.4.3b` Sync)** |
|---|---|---|
| **Overall Frame Generation Quality** | Standard baseline FG | **Noticeably better than original** — cleaner motion, tighter pacing, less ghosting & smarter guards |
| **Retail PSN / Disc GTA VI (XOM Data-Only Mode)** | Supported (`v2.4.3b`) | **Included (`v2.6.0`)** — safe RAM-only FPS Cap (`30/40/60`), live telemetry, Motion Blur, LOD, Shadows/Reflections/Volumetrics/BVH & Pro PSSR Render Scale |
| **FW 14.xx FPKG Full Mode & FG Cave Fix** | Supported (`v2.4.3b`) | **Included (`v2.6.0`)** — safe read-only `.text` probe + `prot=0x4` `libc.prx` cave fix + DMAP `vm_pmap` 14.23+ & Auto-AOB |
| **Skip Intro (`skip_intro`) & Close Fix (`close_fix`)** | Supported (`v2.4.3b`) | **Included (`v2.6.0`)** — opt-in Rockstar startup logo skip + opt-in `01.000`–`01.002` exit crash fix |
| **Adaptive FG Output FPS Cap (`fg_target_fps`)** | Fixed 2x / 3x only (45 FPS -> 90 FPS) | **Exact target cap** (`48/60/72/80/90/100/120` — e.g. 45 real FPS + 2x + Cap 60 = **locked 60 FPS**) |
| **Auto-Bypass Base FPS Floor (`fg_min_fps`)** | None (stutters compound on dips) | **Automatic bypass** below `20–40` real FPS so heavy scenes stay smooth |
| **Live GPU Anti-Ghosting (`fg_anti_ghost`)** | Fixed shader thresholds | **4 live GPU profiles** (`Balanced`, `Strict`, `Ultra Clean`, `Fluid`) across every FG mode |
| **Universal HUD Protection (`fg_hud_guard`)** | Enhanced HUD in MOTION 2x only | **4 live levels** (`Standard`, `Enhanced Edge` in **all** FG modes, `Aggressive Safe`, `Minimal / No-HUD`) |
| **Scene-Cut & Fast-Pan Guard (`fg_scene_cut`)** | Fixed 1200 px MV limit | **Live MV spike clamping** (`OFF / 1200 px`, `Balanced / 320 px`, `Strict / 180 px`) — no cut flashes or whip-pan smear |
| **Pacing Stability Mode (`fg_pacing`)** | Single EMA pacing curve | **3 live modes** (`Adaptive` VRR, `Strict Stable` anti-judder for fixed-Hz TVs, `Snappy` fast recovery) |
| **Live Split-Screen & Guard Debug (`fg_debug`)** | None | **Real-time GPU Split-Screen** (Native vs FG) + **Motion/Guard Tint** visualizer |
| **Web UI & 1-Click Presets (`:6160`)** | Standard UI | **Upgraded Miami-Neon Pro UI**, XOM Quick Tuning panel, live FG Engine Status bar & **Adaptive 60 Cap / 40→80 Clean FG / Zero-Lag Action** presets |

### What's New in Kacpers ViceTuner `v2.6.0` *(Synced with Upstream `v2.4.3` + `v2.4.3b`)*
- **Retail PSN & Disc GTA VI Support — Safe XOM Data-Only Mode:** Automatically detects hardware execute-only `.text` on retail PSN/disc copies (`01.000`–`01.002` & `01.003.001`), verifies builds safely via read-only vtables (never DMAP-reading XOM pages), and unlocks live **30 / 40 / 60 FPS**, **Live FPS Counter & Frame-Time Graph**, **Motion Blur**, **LOD Scale**, **Auto-FPS Dynamic LOD**, **Low Shadows (`T1`–`T3`)**, **Low Reflections**, **Low Volumetrics**, **Low RT BVH**, and **PS5 Pro Live PSSR Render Scale (`50% / 59% / 67%`) & Half-Res RT** via `CSettingsManager` with zero crashes.
- **Full Mode & Frame Generation Fixed on FW 14.xx FPKGs (`#129`, `#132`):** Installed PS5 FPKGs (e.g. FW 14.23 / 14.40 / 14.42 with `kstuff-ng` / `ElKerninoStuff`) whose `.text` carries `prot=0x4` now run a safe read-only `mdbg_copyout` check first and automatically launch in **Full Mode** with **Pro FrameGen** and **VRR LFC** — plus fixed `libc.prx` code-cave detection (removes the false `"Occupied .text cave / VI-Patch"` warning).
- **New Optional `Skip Intro` Toggle (`skip_intro=1`, `#115`):** Opt-in switch in **Tuning → Graphics, Memory & Extras → Skip Intro** (OFF by default; Full Mode / FSELF only) to skip the Rockstar logo movie on game startup without affecting in-game cutscenes. *(Credits: `giusepper11`, `ZiZc3` & `VI-Patch` contributors, `lowbit`)*
- **Restored Opt-In `Close Game Fix` (`close_fix=1`):** Re-added opt-in `CE-108255-1` exit crash fix for users on older `01.000`–`01.002` builds (auto-skipped on `01.003+`).
- **PS5 Pro XOM Loading-Screen Crash Fix (`#132`):** No longer auto-triggers `CSettingsManager::ApplySettings` during boot/loading from leftover Full-Mode configs; live XOM graphics & Pro PSSR Render Scale tweaks apply cleanly when toggled in the Web UI once in-game.
- **XOM `fg=1 + refresh_hz=60` Cap Fix (`#131`) & Background Log Spam Fix (`#130`):** XOM Data-Only Mode no longer falsely clamps your FPS cap to 30 when `fg=1` is saved, and exited processes are now pruned from the skipped PID list so `vicetuner.log` never floods after opening 16+ apps.
- **Better XOM Build-Mismatch Diagnostics:** Logs safe read-only VMA/vtable diagnostics in `/data/vicetuner/vicetuner.log` if an unmapped retail build is detected.

### Kacpers ViceTuner Pro FrameGen Features (`v2.5.x` — All Preserved in `v2.6.0`)
- **Full PS5 FW 14.00–14.42 (`BreadJS/elnino`) Support & Safe XOM Guard (`v2.5.4`):** Rebuilds `ps5-payload-sdk`'s `crt1.o` from commit `dfcd88c` (adding full **14.00–14.42** kernel offsets including `14.23` / `14.40` / `14.42` and `kernel_procio`/`rtld` fixes), probes `vm_pmap + 0x20` (`0x308` on 14.23+) first in DMAP `ptwalk`, adds RIP-tolerant Auto-AOB support for shifted decrypted builds, and safely detects hypervisor-locked XOM retail PSN eboots without kernel-panicking.
- **Superior Frame Generation vs. Original:** Upgrades the core FG pipeline with live GPU anti-ghosting, universal HUD protection, scene-cut guards, adaptive capping, and better pacing—making it visibly cleaner and smoother than the original ViceTuner.
- **Adaptive FG Output FPS Cap (`fg_target_fps`):** Set a live target output ceiling (`OFF`, `48`, `60`, `72`, `80`, `90`, `100`, `120` in Web UI or `40..120` in `config.txt`) so FrameGen only generates the frames needed to reach your target FPS—e.g. at **45 real FPS** with **2x FG** and `fg_target_fps=60`, it generates 15 FG frames/s for **60 FPS** instead of jumping to 90 FPS (and at 60+ real FPS passes native frames straight through with zero GPU overhead).
- **Auto-Bypass Floor (`fg_min_fps`):** Automatically pauses FG during heavy dips below a configurable real-FPS floor (`20`–`40 FPS`) so FrameGen never compounds stutters, then seamlessly resumes as soon as real FPS recovers.
- **Live GPU Anti-Ghosting Strength (`fg_anti_ghost`):** 4 live GPU shader profiles (`Balanced`, `Strict`, `Ultra Clean`, `Fluid`) that dynamically scale bidirectional & temporal rejection thresholds across Smooth 2x, Smooth 3x, MOTION 2x, and Low-Latency 2x.
- **Universal HUD Protection Level (`fg_hud_guard`):** `Standard`, `Enhanced Edge` (pixel-level stroke guard now available in **ALL** FG modes, not just MOTION 2x), `Aggressive Safe` (stronger static text/menu lock), and `Minimal / No-HUD` (edge-to-edge FG without minimap/reticle cutouts).
- **Scene-Cut & Whip-Pan Stability Guard (`fg_scene_cut`):** Clamps extreme motion-vector spikes (`OFF / 1200 px`, `Balanced / 320 px`, `Strict / 180 px`) so camera cuts, interior transitions, and explosions never flash or smear.
- **Pacing Stability Mode (`fg_pacing`):** Choose between `Adaptive` (VRR), `Strict Stable` (heavily damped anti-judder for fixed-Hz TVs), or `Snappy` (fast recovery after heavy load).
- **Live Compare / Debug Overlay (`fg_debug`):** Instant GPU **Split-Screen Compare** (Left = native real frame, Right = FrameGen + Post-FX with cyan center divider) and **Motion/Guard Tint** visualizer (Green = FG-warped, Magenta = protected native) for zero-guesswork live tuning.
- **Upgraded Pro Web UI:** New Miami-neon `PRO FG` header, live FG Engine Status badge strip, and 1-click **Adaptive 60 Cap**, **40 → 80 Clean FG**, **40 → 120 Smooth 3x**, **30 → 60 Butter TV**, and **Zero-Lag Action** presets.

## Features

| Feature | What you get in-game |
|---|---|
| **FPS Unlocker, DRS & 120 Hz** | Unlock 30 FPS up to `40 / 60 FPS` (or `30 -> 60` / `30 -> 90` / `40 -> 80` / `40 -> 120 FPS` with FrameGen) with exact 1.0x `fwTimer` speed, custom `TAA2U` (Base PS5) / `PSSR` (PS5 Pro) render scale (`res_pct`), **Live Dynamic Resolution Scaling (`drs`)**, `1080p`/`1440p` output, automatic HDMI 120 Hz with 60 Hz fallback (with 30 s wait + `RegisterBuffers2` fallback), **universal 120 FPS in Map menu**, **DualSense `L1 + R1` shortcuts** (30 FPS Minigame toggle, live ReShade preset cycling, live FG mode switch, live Render Scale `%` cycling), `pro_highres`/`base_highres`, and zero-cost AOB fallback. |
| **Native Frame Generation (`fg=1`), Reflex & GPU Post-Processing** | Upgraded 100% native PS5 Oberon GPU compute shader (`gfx1013`, 64 MB RAM) — **better than the original ViceTuner** — with **four live-switchable FG modes**: **Low-Latency 2x** (`fg_mode=0`: forward `N -> N+0.5` + DualSense ATW, 0 ms holdback), **Smooth 2x** (`fg_mode=1`, default: zero-stall 4-slot FIFO ring, bidirectional `N-1 <-> N` via real MV + Depth with 3×3 foreground dilation, symmetric 120 Hz/VRR pacing & instant Options/Pause bypass), **MOTION 2x** (`fg_mode=3`, optional Enhanced HUD), and **Smooth 3x** (`fg_mode=2`, `30 -> 90` & `40 -> 120 FPS` on 120 Hz, zero extra VRAM). Includes **PS5 Reflex / Anti-Lag** (`reflex=1`: GPU EOP queue cap, `-15` to `-25 ms` input lag), **Native PS5 GPU RCAS Sharpening** (`fg_sharpness=0..100`), **Depth-Based GPU Effects** (`fg_depth_fx`: Foreground-Only RCAS & Photo-Mode Depth Bokeh DoF), **VRR LFC** (`lfc=1`), and automatic PS5 HDMI VRR detection. |
| **Web UI (`:6160`), Telemetry & Media Tile** | Redesigned PS5-native 4-tab Web UI (**Quick / Tuning / Visuals / System** at `http://<PS5-IP>:6160`) with **hardware-filtered PS5 Fat/Slim & Pro presets** (`CFI-7xxx` / 18 GB / PSSR Pro detection), live **VRR ON/OFF** status badge, **Live Frame-Time Graph**, **CPU/SoC temperatures**, live `/api/diagnostics` & 1-click **Copy/Download Bug Report** (LAN IP auto-redacted), DualSense-friendly `−`/`+` steppers, and a PS5 home Media Tile shortcut. Automatically migrates legacy `/data/gtavi-unlockfps/fps.txt`. |
| **PS5 ReShade & Live Telemetry** | Real-time PostFX calibration—not just simple color tints. Switch between **16 zero-flicker Timecycle profiles** (*Stock, Vice City Neon, Crisp & Clear, Filmic Cinema, Clear Night, Miami Sunset, OLED True Black, Natural Daylight, Gritty Liberty, Neo-Noir B&W, Cyberpunk 2084, 80s VHS Retro, Tropical HDR, Teal & Orange, Vintage Sepia, Emerald Cinema*) and fine-tune **Saturation, Exposure, Color Temperature, and Bloom** plus **4 toggles** (*Vignette, Film Grain, Chromatic Aberration, Lens Distortion*)—all persisted in `config.txt`—alongside a **Live FPS counter**. |
| **Live Camera & World Controls** | Adjust camera FOV (`0.70x–1.40x`) and **21:9 / 32:9 Ultrawide** simultaneously live, toggle **Anti-Downgrade** (Sky Fix, LOD Lock, Action-Mode Quality Lock), and toggle **Dynamic Weather (All 181 Cycles)** (`weather_fix=1`, zero code cave, reversible live). |

## Requirements & Compatibility

- Jailbroken PlayStation 5 or PS5 Pro (**full FW 14.00–14.42 support via `BreadJS/elnino`**)
- **Grand Theft Auto VI (`PPSA01547`, `PPSA29660`, `PPSA38500` — `v01.000.000` – `v01.003.001`)**
- **Compatible with `VI-Patch` & `CheatRunner`:** FrameGen and VRR LFC run from a clean game-private `.prx` tail (`libc.prx`), and all small `eboot.bin` hooks sit in `0x08F6B400–0x08F6B62F` — completely clear of `VI-Patch`'s `caves.map` (Gyro Aim, Custom Radio, Freecam, Gore, Character Swap, etc.), `RawAim`, and `CheatRunner`. When running alongside `VI-Patch`, simply disable duplicate features (FPS/Res, 120 Hz, Weather Fix, FOV/Ultrawide) in one of the two mods.

## Download

- **Direct download:** Grab the latest prebuilt `KacpersViceTuner_v*.elf` from [**Releases**](https://github.com/KacperFR/Kacpers-ViceTuner/releases/latest).
- **PS5 Payload Manager (auto-updates):**
  1. Open **PS5 Payload Manager** -> **Settings** -> enable **Multiple Payload Sources**.
  2. Go to **Manage Sources** -> **+ Add Source**.
  3. Paste:
     ```
     [https://raw.githubusercontent.com/KacperFR/Kacpers-ViceTuner/main/repo.json](https://raw.githubusercontent.com/KacperFR/Kacpers-ViceTuner/main/repo.json)
     ```

## Usage

1. Send `KacpersViceTuner_v*.elf` to your PS5 via **PS5 Payload Manager** (PLDMGR), `etaHEN`, or `elfldr` (port `9021`).
2. A PS5 notification appears with your Web UI address: **`Kacpers ViceTuner v2.6.0` / `Ready at http://<PS5-IP>:6160`**.
3. Open `http://<PS5-IP>:6160` on your phone, PC, or PS5 browser (`http://127.0.0.1:6160`) to pick a 1-click preset (**Quick** tab) or adjust boot options (**Tuning** tab) before launching GTAVI *(or edit `/data/vicetuner/config.txt` directly)*.
4. Launch **GTAVI** *(start the payload **before** launching the game so 120 Hz negotiation, Frame Generation, `TAA2U`/`PSSR` scaling, and boot quality tweaks apply before init)*.
5. Use the **Quick**, **Tuning**, **Visuals**, and **System** tabs live in-game—most options apply instantly without restarting. Sending the payload again automatically replaces any running daemon instance.

## Configuration & Presets

Settings are stored in `/data/vicetuner/config.txt` *(existing `/data/gtavi-unlockfps/fps.txt` configs are migrated automatically on first run)*.

- **[SETUP.md](SETUP.md)** — full list of all config options, `res_pct` resolution reference table, and memory limit guide.
- **[SETTINGS.md](SETTINGS.md)** — ready-to-use presets for **PS5 Fat/Slim** & **PS5 Pro** and how to combine `output_res` with `res_pct`.

Logs are saved to `/data/vicetuner/vicetuner.log`.

## Frame Generation

<p align="center">
  <img src="assets/fg_how_it_works.svg?v=2.2.0" alt="How ViceTuner Dual-Mode Frame Generation Works" width="100%" />
</p>

Enable **`fg=1`** in the Web UI (**Quick** or **Tuning -> Frame Generation & Post-FX**) or `config.txt` **before launching GTAVI** (required at boot to reserve 64 MB from the Main Pool for the 3rd and 4th swapchain buffers (`buf[2]` & `buf[3]`); once launched with `fg=1`, pausing/resuming FG, switching modes, Reflex, ATW, RCAS Sharpness, and Depth Effects all apply live):

- **Mode 1 — `Smooth 2x` (`fg_mode=1`, default — recommended sweet spot for `30 -> 60` & `40 -> 80 FPS`):** Zero-stall 4-slot FIFO ring with bidirectional interpolation (`N-1 <-> N`) using GTA VI's real motion vectors, 3×3 foreground MV dilation, per-slot velocity/depth snapshots with GPU barrier sync, symmetric 120 Hz/VRR pacing (zero-skip `30 -> 60` & `40 -> 80`), dual-buffer `buf[2..3]` ping-pong, uniform RCAS/Depth FX on both real and generated frames, and instant 0-ms Options/Pause bypass on both 60 Hz and 120 Hz displays.
- **Mode 2 — `Low-Latency 2x` (`fg_mode=0`, zero holdback for `30 -> 60` & `40 -> 80 FPS`):** Forward extrapolation (`N -> N+0.5`) combined with 120 Hz HDMI scanout (`8.3 ms`) and live **DualSense ATW** right-stick camera prediction (`-8` to `12.5 ms` camera turn latency). Real frames present immediately with **0 ms holdback**.
- **Mode 3 | `MOTION 2x` (`fg_mode=3`)** uses a five-sample depth cross and adjusts the blend toward the newer frame when colors disagree. A local filter limits yellow trails during Focus (L3 + R3). Enable **Enhanced HUD** to protect translucent overlays more aggressively. Some moving edges may then update at base FPS.
- **Mode 4 | `Smooth 3x` (`fg_mode=2`, `30 -> 90` & `40 -> 120 FPS` on 120 Hz):** Emits 2 bidirectional intermediate frames per real frame pair (`t = 0.333, 0.667`) using `buf[2]` (`t = 0.333`) and `buf[3]` (`t = 0.667`) with GPU-adaptive VRR pacing within the shared 64 MB FG allocation. Automatically falls back to Smooth 2x on 60 Hz TVs or whenever adaptive base frame times exceed `36 ms` (~28 FPS).
- **PS5 Reflex / Anti-Lag (`reflex=1`):** Syncs the CPU to Frame `N-1`'s GPU EOP fence right after submitting Frame `N`, capping the CPU render queue to 1 frame (`-15` to `-25 ms` input lag) with zero GPU bubble. Requires active Frame Generation (`fg=1`); most noticeable in GPU-bound scenarios (~99% GPU load, e.g. Low-Latency 2x).
- **Native PS5 GPU Post-Processing (`gfx1013`):** Requires active `fg=1`. Runs **uniformly on both real and generated frames in Smooth 2x** (zero sharpness/DoF flicker between frames; 0.000 ms GPU cost when OFF). Includes RIS-style **Motion-Aware RCAS Sharpening** (`fg_sharpness=0..100`, with noise floor, halo ceiling & motion-adaptive clarity) plus live **Depth-Based GPU Effects** (`fg_depth_fx=1` Foreground-Only RCAS — requires `fg_sharpness > 0`, `fg_depth_fx=2` Photo-Mode Background Bokeh DoF with live Focus Distance).
- **100% native on PS5 (64 MB RAM — incompatible with `base_highres=1` on Base PS5, which is automatically skipped when `fg=1` to prevent `CE-108255-1`):** Runs directly on `libSceAgcDriver` (`gfx1013` Oberon compute shader) in both HDR and SDR — no PC, capture card, external DLLs, or 1 GiB memory cuts needed.
- **VRR LFC (`lfc=1`):** Zero-artifact low-framerate compensation for 120 Hz VRR displays: the console repeats each real frame through its flip rate (no GPU cost, no 3rd buffer), keeping VRR smooth down to ~22 FPS. ViceTuner automatically detects your PS5's HDMI VRR state via `libSceRegMgr` and shows a live `VRR ON / OFF` badge in the Web UI.
- **DualSense In-Game Shortcuts (`L1 + R1` held, `L2`/`R2` released — toggleable live via **DualSense Shortcuts** / `shortcuts=1/0` in Web UI for phone cheat codes):**
  - **`L1 + R1 + D-Pad Up`:** Cycle **FrameGen Mode** (`Low-Latency 2x -> Smooth 2x -> MOTION 2x -> Smooth 3x` on 120 Hz, or `Low-Latency 2x -> Smooth 2x -> MOTION 2x` on 60 Hz) live.
  - **`L1 + R1 + D-Pad Down`:** Toggle **30 FPS Minigame Mode** (for frame-stepped `.ysc` minigames like safe cracking / hotwiring).
  - **`L1 + R1 + D-Pad Left / Right`:** Cycle through all **16 ReShade presets** live with a PS5 toast.
  - **`L1 + R1 + R3`:** Cycle **live Render Scale `%`** in 5% steps from `45%` up to your boot `res_pct` ceiling (requires `res_pct > 0` at launch) so you can compare sharpness vs FPS in real time.
- **Warmup & 120 Hz tip:** Allow ~15–20 seconds after loading into gameplay for FG pacing to lock in. On some 120 Hz monitors/TVs, disabling VRR in PS5 display settings (fixed 120 Hz) can further reduce panel overdrive ghosting.

## Community & Bug Reports

Have a bug to report, need help with settings, or want to share test results? Join the Discord server: https://discord.gg/Gv3dtgbc8.

## Known Issues

- **Expanded HUD (D-Pad Down)** leaves FG enabled. When GTA VI clears motion vectors, affected pixels reuse the real frame. Motion can look like base FPS until valid vectors return. Enhanced HUD cannot recover missing vectors.
- **`lod_lock=1` driving micro-stutter / rubberbanding:** Enabling `lod_lock=1` (Anti-Downgrade) can cause brief game-clock slowdowns or rubberbanding while driving fast as world streaming catches up. Keep `lod_lock=0` if you notice uneven driving motion.
- **Frame Generation color checks (#104, #105)** use the VideoOut buffer format at registration. If the format is unknown, FG stays inactive until supported buffers register. Test both SDR and HDR at 40 to 80 FPS during startup, expanded HUD, inventory, cutscenes and nitro. Record the display settings and the swap format in the log if colors change.
- **HDR mismatch (PS5 System vs GTA VI in-game):** Keep **HDR** matched between PS5 System Settings and GTA VI in-game settings (both ON or both OFF, or PS5 HDR set to *On When Supported*) when using Frame Generation to avoid viewport/camera placement issues or crashes on HDR↔SDR mismatch.
- **Frame Generation ghosting:** Some ghosting can still appear in both **Smooth** (`fg_mode=1`) and **Low-Latency** (`fg_mode=0`) modes — noticeably reduced in **Smooth** (mostly subtle around the character silhouette during camera pans), and more visible in **Low-Latency** due to single-frame forward extrapolation. Report any bugs via **GitHub Issues** or **Discord** and attach `/data/vicetuner/vicetuner.log`.

## Thermals & Temperatures

Unlocking the 30 FPS cap (especially combined with a lower `res_pct`) removes the idle time between frames, so the PS5 CPU/SoC runs at sustained full load—similar to native 60 FPS titles. Seeing **5–8 °C higher CPU temperatures** compared to stock 30 FPS is expected.

- The PS5's Zen 2 APU is rated up to ~100–105 °C `TjMax` with built-in hardware thermal protection.
- If your console reaches **~88–90 °C** (especially if it already runs at 80–83 °C at stock 30 FPS), check for **dust buildup, restricted airflow, or dry/shifted liquid metal** on older PS5 Fat units.
- **Recommended steps if temps are high:**
  - Adjust your fan curve / target temperature via **etaHEN / PS5 Fan Control**.
  - Ensure open ventilation and clean the heatsink/fan of dust.
  - Optionally raise `res_pct` (e.g. `55`–`60`) or lower `fps` to reduce sustained CPU load.

## Building from Source

### Docker (macOS / Linux / Windows)
```sh
chmod +x build.sh
./build.sh
