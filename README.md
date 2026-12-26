<p align="center">
  <img src="assets/kacper-banner.png" alt="Kacper's ViceTuner — Pro FrameGen, 120Hz & VRR, PS5 ReShade & Live Tuner" width="100%" />
</p>

<p align="center">
  <a href="https://github.com/KacperFR/Kacpers-ViceTuner/releases/latest"><img src="https://img.shields.io/github/v/release/KacperFR/Kacpers-ViceTuner?style=flat-square&color=ff3b9a&label=version" alt="Latest Version" /></a>
  <a href="https://github.com/KacperFR/Kacpers-ViceTuner/releases"><img src="https://img.shields.io/github/downloads/KacperFR/Kacpers-ViceTuner/total?style=flat-square&color=ff8a2b&label=downloads" alt="Total Downloads" /></a>
  <img src="https://img.shields.io/badge/Edition-Pro%20FrameGen%20Custom-ff3b9a?style=flat-square" alt="Pro FrameGen Custom Edition" />
  <img src="https://img.shields.io/badge/PS5%20Base%2FSlim%2FPro-14.00--14.42%20%2F%20ElNino-22d3ee?style=flat-square" alt="PS5 Base/Slim/Pro 14.00-14.42 / ElNino" />
  <a href="https://github.com/KacperFR/Kacpers-ViceTuner/actions/workflows/build.yml"><img src="https://img.shields.io/github/actions/workflow/status/KacperFR/Kacpers-ViceTuner/build.yml?branch=main&style=flat-square&label=build%20%26%20tests" alt="Build and Tests" /></a>
</p>

# Kacpers ViceTuner — Custom Edition *(FGNG Frame Gen + Pro FG & PS5 14.00–14.42 / ElNino)*

> [!TIP]
> ## HUGE ANNOUNCEMENT — FGNG FRAME GEN IS NOW LIVE ON KACPER'S VICETUNER (`v2.7.3`)!
>
> **FGNG is the best Frame Gen out there — and we got it running natively right inside Kacper's ViceTuner!**
>
> - **True Next-Gen Frame Generation for GTA VI:** Switch live in-game between **MOTION** (native motion-vector + depth interpolation) and **AMD FidelityFX FSR 3.1**, backed by **Exact 4K UI Layer Masks** (razor-sharp HUD & minimap), **Anti-Lag Pacer**, **VRR Even-Flip Pacing**, **Auto 10-bit HDR**, and an **In-Game FPS / Stats / Frame-Time Graph Overlay**.
> - **Verified Rock-Solid on GTA VI `01.003.001` & `01.000`–`01.002` (Base PS5 & PS5 Pro, FW `14.xx`):** Battle-tested on Base PS5 (`CFI-1216A`, FW `14.23`) with zero kernel panics, smooth `30→60` / `40→120` / `60→120` pacing, and **FGNG Frame Gen** right as the **#1 first tab** in the Web UI.
> - **1 Frame Gen At Once + Automatic Visuals/Tuning Lock:** Enabling **FGNG** automatically disables ViceTuner's built-in Frame Gen **and locks Visuals, Quick & Tuning** so nothing can conflict — **do NOT change options in Visuals or other tabs while FGNG is ON** (changing them breaks FGNG; turn FGNG OFF first if you want to customize Visuals).
> - **Zero Lossless Scaling or PC Needed:** Everything is bundled inside a single `.elf` payload *(requires decrypted FSELF/FPKG Full Mode, 4K output, and ShadowMountPlus / kraken-mount)*.

> [!IMPORTANT]
> ## PS5 14.00–14.42 Compatibility Guide (Retail PSN / Disc vs. Decrypted FSELF / FPKG)
>
> **Retail PSN and disc copies of GTA VI are now supported in `v2.6.0` (upstream `v2.4.3b`) via Safe XOM Data-Only Mode.**
>
> On PS5 **14.00–14.42**, retail PSN and disc eboots remain protected by hardware **XOM (Execute-Only Memory)** on `.text`, so executable code cannot be patched without a hypervisor exploit. To handle this safely, **`v2.6.0` automatically enters Safe XOM Data-Only Mode (RAM-only data patching with no crashes or kernel panics)** on retail copies (`01.000`–`01.002` & `01.003.001`), while automatically detecting readable **FW 14.xx FPKGs** (`prot=0x4` with `kstuff-ng` / `ElKerninoStuff`) to run in **Full Mode with Pro FrameGen**.
>
> ### Compatibility Summary (PS5 14.00–14.42)
>
> | GTA VI Copy on PS5 14.00–14.42 | Operating Mode | Feature Support |
> |---|---|---|
> | **Retail PSN / Disc / Official `.pkg`** *(hardware XOM `.text`, `01.000`–`01.002` & `01.003.001`)* | **Safe XOM Data-Only Mode** | **Supported:** Live **FPS Cap (`30 / 40 / 60 FPS`)** with 1.0x speed, live **FPS Counter & Frame-Time Graph**, **Motion Blur**, **LOD Scale**, **Auto-FPS Dynamic LOD**, **Low Shadows (T1–T3)**, **Low Reflections**, **Low Volumetrics**, **Low RT BVH**, and **PS5 Pro Live PSSR Render Scale (`50% / 59% / 67%`) & Half-Res RT** *(toggle graphics tweaks in the Web UI once in-game)*.<br>**Unavailable:** Pro FrameGen, VRR LFC, 120 Hz hook, ReShade, Camera FOV, Skip Intro, and Weather Fix require decrypted `.text` (Full Mode). |
> | **Decrypted FPKG / FSELF build** *(e.g. `kstuff-ng` / `ElKerninoStuff` / decrypted dump)* | **Full Mode** | **Full feature set:** **Pro FrameGen Suite** (Smooth 2x/3x, MOTION 2x, Low-Lat, Adaptive Cap, Anti-Ghosting, HUD Guard, Scene-Cut Guard, Split-Screen), **VRR LFC**, **120 Hz**, **DRS**, **PS5 ReShade**, **Camera FOV/Ultrawide**, **Skip Intro**, **Close Game Fix**, **Dynamic Weather**, **DualSense Shortcuts**, and **Auto-AOB**. |

---

> **An upgraded custom fork of ViceTuner featuring an enhanced native Frame Generation pipeline and full PS5 FW 14.00–14.42 (`BreadJS/elnino`) support.**

**Author / Maintainer:** **[Kacper (@KacperFR)](https://github.com/KacperFR)** *(custom fork of [HSgod/ViceTuner](https://github.com/HSgod/ViceTuner), licensed under GPL-3.0)*

**Kacpers ViceTuner** builds on the original ViceTuner with a reworked native PS5 Oberon (`gfx1013`) Frame Generation engine, improved frame pacer, and an expanded Web UI. Compared to upstream ViceTuner, it delivers **cleaner motion, tighter frame pacing, and reduced ghosting**, adding live anti-ghosting profiles, universal HUD protection, scene-cut stability guards, adaptive output FPS capping, automatic dip bypass, selectable pacing damping, and a real-time GPU split-screen comparison overlay. The entire payload ships as a single `.elf` for jailbroken **PS5** and **PS5 Pro** consoles (**FW 14.00–14.42 via [BreadJS/elnino](https://github.com/BreadJS/elnino)**) without modifying any game files on disk.

### Kacpers ViceTuner vs. Upstream ViceTuner

| Feature | Upstream ViceTuner (`v2.4.3b`) | **Kacpers ViceTuner `v2.6.0` (Pro FG + `v2.4.3b` Sync)** |
|---|---|---|
| **Frame Generation Pipeline** | Standard baseline FG | **Enhanced Pro FG** — cleaner motion, tighter pacing, reduced ghosting, and configurable guards |
| **Retail PSN / Disc GTA VI (XOM Data-Only Mode)** | Supported (`v2.4.3b`) | **Included (`v2.6.0`)** — RAM-only FPS Cap (`30/40/60`), live telemetry, Motion Blur, LOD, Shadows/Reflections/Volumetrics/BVH & Pro PSSR Render Scale |
| **FW 14.xx FPKG Full Mode & FG Cave Fix** | Supported (`v2.4.3b`) | **Included (`v2.6.0`)** — safe read-only `.text` probe, `prot=0x4` `libc.prx` cave fix, DMAP `vm_pmap` 14.23+ & Auto-AOB |
| **Skip Intro (`skip_intro`) & Close Fix (`close_fix`)** | Supported (`v2.4.3b`) | **Included (`v2.6.0`)** — opt-in Rockstar startup logo skip and opt-in `01.000`–`01.002` exit crash fix |
| **Adaptive FG Output FPS Cap (`fg_target_fps`)** | Fixed 2x / 3x only (45 FPS → 90 FPS) | **Exact target cap** (`48/60/72/80/90/100/120` — e.g. 45 real FPS + 2x + Cap 60 = **locked 60 FPS**) |
| **Auto-Bypass Base FPS Floor (`fg_min_fps`)** | None | **Automatic bypass** below `20–40` real FPS to avoid compounding stutter during heavy drops |
| **Live GPU Anti-Ghosting (`fg_anti_ghost`)** | Fixed shader thresholds | **4 live GPU profiles** (`Balanced`, `Strict`, `Ultra Clean`, `Fluid`) across all FG modes |
| **Universal HUD Protection (`fg_hud_guard`)** | Enhanced HUD in MOTION 2x only | **4 live levels** (`Standard`, `Enhanced Edge` in **all** FG modes, `Aggressive Safe`, `Minimal / No-HUD`) |
| **Scene-Cut & Fast-Pan Guard (`fg_scene_cut`)** | Fixed 1200 px MV limit | **Live MV spike clamping** (`OFF / 1200 px`, `Balanced / 320 px`, `Strict / 180 px`) to prevent cut flashes and whip-pan smear |
| **Pacing Stability Mode (`fg_pacing`)** | Single EMA pacing curve | **3 live modes** (`Adaptive` VRR, `Strict Stable` anti-judder for fixed-Hz displays, `Snappy` fast recovery) |
| **Live Split-Screen & Guard Debug (`fg_debug`)** | None | **Real-time GPU Split-Screen** (Native vs FG) and **Motion/Guard Tint** visualizer |
| **Web UI & Presets (`:6160`)** | Standard UI | **Redesigned Pro UI**, XOM Quick Tuning panel, live FG Engine Status bar, and **Adaptive 60 Cap / 40→80 Clean FG / Zero-Lag Action** presets |

### What's New in `v2.7.3` *(HUGE RELEASE: FGNG Frame Gen Tab #1 + GTA VI `01.003.001` & FW 14.xx Support)*
- **FGNG Frame Gen — The Best Frame Gen Out There, Now Running on Kacper's ViceTuner (`fgng=1`, First Tab):** Integrates [**Swordpdf/ps5-fgng v1.0.0**](https://github.com/Swordpdf/ps5-fgng) (by `bsk193` & `Swordpdf`, GPL-3.0) natively as the **first default tab** in Kacpers ViceTuner — featuring live-switchable **MOTION** (motion-vector + depth generator) and **AMD FidelityFX FSR 3.1** Frame Interpolation, **Exact UI Layer Masks**, **FGNG Anti-Lag Pacer**, **VRR Even-Flip Pacing**, **HDR 10-bit Auto-Detection**, **Scene Cut & HUD Rules**, **On-Screen FPS/Stats/Graph Overlay**, and 1-click FGNG presets (`MOTION 40→120`, `FSR 3.1 40→120`, `MOTION 30→60`, `FSR 3.1 30→60`, `MOTION 60→120`, `Unlocked`).
- **Automatic Visuals / Quick / Tuning Lock While FGNG Is Active:** Changing options in **Visuals** (ReShade profiles, sliders, Camera FOV/Ultrawide, Anti-Downgrade) or conflicting **Quick / Tuning** tabs breaks FGNG so it won't work. Kacpers ViceTuner now automatically locks those tabs (in both the Web UI and PS5 backend) with a clear warning banner whenever FGNG is ON, keeping FGNG 100% clean and bug-free.
- **Verified GTA VI `01.003.001` & `01.000`–`01.002` FGNG Support (Base PS5 & PS5 Pro, FW 14.xx):** Uses the verified trailing RW page past `__bss_end` (`0x0e6e3000` on `01.003.001`, `0x0e7c7000` on `01.000`–`01.002`), verified `sceAgcDcbSetFlip` / `scePadReadState` GOT slots and live `TAA2U`/`PSSR` upscaler pointers, COW-safe `mdbg_copyin`-first RW writes (`PTE_RW`-gated DMAP fallback), all-thread `SSTOP` holds with live `ALLPROC` checks, read-only `vm_entry` pre-flight verification before `kernel_mprotect`, and automatic 30 FPS base pacing for `30→60` on 60 Hz displays. *(Requires decrypted FSELF/FPKG Full Mode, 4K output, and ShadowMountPlus / kraken-mount so the game can read `/data/ps5-fg-ng/core.img`.)*
- **Strict 1 Frame Gen At Once Mutual Exclusion:** Enabling **FGNG Frame Gen** automatically disables ViceTuner's built-in Frame Gen (and vice versa) across the Web UI, `config.txt` loader/clamp, and PS5 runtime injector so the two engines can never conflict.

### What's New in `v2.6.0` *(Synced with Upstream `v2.4.3` + `v2.4.3b`)*
- **Retail PSN & Disc Support — Safe XOM Data-Only Mode:** Automatically detects hardware execute-only `.text` on retail PSN and disc copies (`01.000`–`01.002` & `01.003.001`), verifies builds safely via read-only vtables (never DMAP-reading XOM pages), and unlocks live **30 / 40 / 60 FPS**, **Live FPS Counter & Frame-Time Graph**, **Motion Blur**, **LOD Scale**, **Auto-FPS Dynamic LOD**, **Low Shadows (`T1`–`T3`)**, **Low Reflections**, **Low Volumetrics**, **Low RT BVH**, and **PS5 Pro Live PSSR Render Scale (`50% / 59% / 67%`) & Half-Res RT** via `CSettingsManager`.
- **Full Mode & Frame Generation on FW 14.xx FPKGs (`#129`, `#132`):** Installed PS5 FPKGs (e.g. FW 14.23 / 14.40 / 14.42 with `kstuff-ng` / `ElKerninoStuff`) whose `.text` carries `prot=0x4` now perform a safe read-only `mdbg_copyout` probe first and launch in **Full Mode** with **Pro FrameGen** and **VRR LFC**. Also fixes `libc.prx` code-cave detection to eliminate false `"Occupied .text cave / VI-Patch"` warnings.
- **Optional `Skip Intro` Toggle (`skip_intro=1`, `#115`):** Opt-in switch in **Tuning → Graphics, Memory & Extras → Skip Intro** (OFF by default; Full Mode / FSELF only) to skip the Rockstar startup logo without affecting in-game cutscenes. *(Credits: `giusepper11`, `ZiZc3` & `VI-Patch` contributors, `lowbit`)*
- **Restored Opt-In `Close Game Fix` (`close_fix=1`):** Re-added opt-in `CE-108255-1` exit crash fix for older `01.000`–`01.002` builds (automatically skipped on `01.003+`).
- **PS5 Pro XOM Loading-Screen Crash Fix (`#132`):** Prevents automatic `CSettingsManager::ApplySettings` calls during boot/loading from leftover Full-Mode configs; XOM graphics and Pro PSSR Render Scale tweaks apply cleanly once toggled in the Web UI in-game.
- **XOM `fg=1 + refresh_hz=60` Cap Fix (`#131`) & Background Log Pruning (`#130`):** XOM Data-Only Mode no longer clamps the FPS cap to 30 when `fg=1` is saved, and exited processes are now pruned from the skipped PID list to prevent log flooding in `vicetuner.log`.
- **Improved XOM Build-Mismatch Diagnostics:** Logs safe read-only VMA/vtable diagnostics to `/data/vicetuner/vicetuner.log` when an unmapped retail build is detected.

### Pro FrameGen Features (`v2.5.x` — Retained in `v2.6.0`)
- **PS5 FW 14.00–14.42 (`BreadJS/elnino`) Support & Safe XOM Guard (`v2.5.4`):** Rebuilds `ps5-payload-sdk`'s `crt1.o` from commit `dfcd88c` (adding **14.00–14.42** kernel offsets including `14.23` / `14.40` / `14.42` and `kernel_procio`/`rtld` fixes), probes `vm_pmap + 0x20` (`0x308` on 14.23+) first in DMAP `ptwalk`, adds RIP-tolerant Auto-AOB support for shifted decrypted builds, and safely detects hypervisor-locked XOM retail PSN eboots without kernel panics.
- **Upgraded Frame Generation Engine:** Extends the base FG pipeline with live GPU anti-ghosting, universal HUD protection, scene-cut guards, adaptive capping, and configurable pacing damping.
- **Adaptive FG Output FPS Cap (`fg_target_fps`):** Set a live target output ceiling (`OFF`, `48`, `60`, `72`, `80`, `90`, `100`, `120` in Web UI or `40..120` in `config.txt`) so FrameGen only generates the frames needed to reach the target FPS (e.g. at **45 real FPS** with **2x FG** and `fg_target_fps=60`, it generates 15 FG frames/s for **60 FPS** rather than doubling to 90 FPS; at 60+ real FPS it passes native frames through with no GPU overhead).
- **Auto-Bypass Floor (`fg_min_fps`):** Automatically pauses FG during heavy dips below a configurable real-FPS floor (`20`–`40 FPS`) so frame generation does not amplify stutter, then resumes seamlessly once real FPS recovers.
- **Live GPU Anti-Ghosting Strength (`fg_anti_ghost`):** 4 live GPU shader profiles (`Balanced`, `Strict`, `Ultra Clean`, `Fluid`) that dynamically scale bidirectional and temporal rejection thresholds across Smooth 2x, Smooth 3x, MOTION 2x, and Low-Latency 2x.
- **Universal HUD Protection Level (`fg_hud_guard`):** `Standard`, `Enhanced Edge` (pixel-level stroke guard available in **all** FG modes), `Aggressive Safe` (stronger static text/menu lock), and `Minimal / No-HUD` (edge-to-edge FG without minimap/reticle cutouts).
- **Scene-Cut & Whip-Pan Stability Guard (`fg_scene_cut`):** Clamps extreme motion-vector spikes (`OFF / 1200 px`, `Balanced / 320 px`, `Strict / 180 px`) to eliminate cut flashes and fast-pan smearing.
- **Pacing Stability Mode (`fg_pacing`):** Select between `Adaptive` (VRR), `Strict Stable` (heavily damped anti-judder for fixed-Hz displays), or `Snappy` (faster recovery after heavy load).
- **Live Compare / Debug Overlay (`fg_debug`):** Real-time GPU **Split-Screen Compare** (Left = native real frame, Right = FrameGen + Post-FX with cyan center divider) and **Motion/Guard Tint** visualizer (Green = FG-warped, Magenta = protected native).
- **Pro Web UI:** Redesigned `PRO FG` header, live FG Engine Status badge strip, and 1-click **Adaptive 60 Cap**, **40 → 80 Clean FG**, **40 → 120 Smooth 3x**, **30 → 60 Butter TV**, and **Zero-Lag Action** presets.

## Features

| Feature | Details |
|---|---|
| **FPS Unlocker, DRS & 120 Hz** | Unlock 30 FPS up to `40 / 60 FPS` (or `30 -> 60` / `30 -> 90` / `40 -> 80` / `40 -> 120 FPS` with FrameGen) with exact 1.0x `fwTimer` speed, custom `TAA2U` (Base PS5) / `PSSR` (PS5 Pro) render scale (`res_pct`), **Live Dynamic Resolution Scaling (`drs`)**, `1080p`/`1440p` output, automatic HDMI 120 Hz with 60 Hz fallback (30 s wait + `RegisterBuffers2` fallback), **120 FPS in Map menu**, **DualSense `L1 + R1` shortcuts** (30 FPS Minigame toggle, live ReShade preset cycling, live FG mode switch, live Render Scale `%` cycling), `pro_highres`/`base_highres`, and zero-cost AOB fallback. |
| **Native Frame Generation (`fg=1`), Reflex & GPU Post-Processing** | 100% native PS5 Oberon GPU compute shader (`gfx1013`, 64 MB RAM) with **four live-switchable FG modes**: **Low-Latency 2x** (`fg_mode=0`: forward `N -> N+0.5` + DualSense ATW, 0 ms holdback), **Smooth 2x** (`fg_mode=1`, default: zero-stall 4-slot FIFO ring, bidirectional `N-1 <-> N` via real MV + Depth with 3×3 foreground dilation, symmetric 120 Hz/VRR pacing & instant Options/Pause bypass), **MOTION 2x** (`fg_mode=3`, optional Enhanced HUD), and **Smooth 3x** (`fg_mode=2`, `30 -> 90` & `40 -> 120 FPS` on 120 Hz, zero extra VRAM). Includes **PS5 Reflex / Anti-Lag** (`reflex=1`: GPU EOP queue cap, `-15` to `-25 ms` input lag), **Native PS5 GPU RCAS Sharpening** (`fg_sharpness=0..100`), **Depth-Based GPU Effects** (`fg_depth_fx`: Foreground-Only RCAS & Photo-Mode Depth Bokeh DoF), **VRR LFC** (`lfc=1`), and automatic PS5 HDMI VRR detection. |
| **Web UI (`:6160`), Telemetry & Media Tile** | PS5-native 4-tab Web UI (**Quick / Tuning / Visuals / System** at `http://<PS5-IP>:6160`) with **hardware-filtered PS5 Fat/Slim & Pro presets** (`CFI-7xxx` / 18 GB / PSSR Pro detection), live **VRR ON/OFF** status badge, **Live Frame-Time Graph**, **CPU/SoC temperatures**, live `/api/diagnostics` & 1-click **Copy/Download Bug Report** (LAN IP auto-redacted), DualSense-friendly `−`/`+` steppers, and a PS5 home Media Tile shortcut. Automatically migrates legacy `/data/gtavi-unlockfps/fps.txt`. |
| **PS5 ReShade & Live Telemetry** | Real-time PostFX calibration with **16 zero-flicker Timecycle profiles** (*Stock, Vice City Neon, Crisp & Clear, Filmic Cinema, Clear Night, Miami Sunset, OLED True Black, Natural Daylight, Gritty Liberty, Neo-Noir B&W, Cyberpunk 2084, 80s VHS Retro, Tropical HDR, Teal & Orange, Vintage Sepia, Emerald Cinema*), adjustable **Saturation, Exposure, Color Temperature, and Bloom**, plus **4 toggles** (*Vignette, Film Grain, Chromatic Aberration, Lens Distortion*)—all persisted in `config.txt`—alongside a **Live FPS counter**. |
| **Live Camera & World Controls** | Adjust camera FOV (`0.70x–1.40x`) and **21:9 / 32:9 Ultrawide** live, toggle **Anti-Downgrade** (Sky Fix, LOD Lock, Action-Mode Quality Lock), and toggle **Dynamic Weather (All 181 Cycles)** (`weather_fix=1`, zero code cave, reversible live). |

## Requirements & Compatibility

- Jailbroken PlayStation 5 or PS5 Pro (**FW 14.00–14.42 support via `BreadJS/elnino`**)
- **Grand Theft Auto VI (`PPSA01547`, `PPSA29660`, `PPSA38500` — `v01.000.000` – `v01.003.001`)**
- **Compatible with `VI-Patch` & `CheatRunner`:** FrameGen and VRR LFC run from a game-private `.prx` tail (`libc.prx`), and all small `eboot.bin` hooks sit in `0x08F6B400–0x08F6B62F` — clear of `VI-Patch`'s `caves.map` (Gyro Aim, Custom Radio, Freecam, Gore, Character Swap, etc.), `RawAim`, and `CheatRunner`. When running alongside `VI-Patch`, disable duplicate features (FPS/Res, 120 Hz, Weather Fix, FOV/Ultrawide) in one of the two mods.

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
2. A PS5 notification displays your Web UI address: **`Kacpers ViceTuner v2.6.0` / `Ready at http://<PS5-IP>:6160`**.
3. Open `http://<PS5-IP>:6160` on a phone, PC, or the PS5 browser (`http://127.0.0.1:6160`) to select a 1-click preset (**Quick** tab) or adjust boot options (**Tuning** tab) before launching GTAVI *(or edit `/data/vicetuner/config.txt` directly)*.
4. Launch **GTAVI** *(start the payload **before** launching the game so 120 Hz negotiation, Frame Generation, `TAA2U`/`PSSR` scaling, and boot quality tweaks apply before init)*.
5. Use the **Quick**, **Tuning**, **Visuals**, and **System** tabs live in-game—most options apply immediately without restarting. Re-sending the payload automatically replaces any running daemon instance.

## Configuration & Presets

Settings are stored in `/data/vicetuner/config.txt` *(existing `/data/gtavi-unlockfps/fps.txt` configs are migrated automatically on first run)*.

- **[SETUP.md](SETUP.md)** — full list of configuration options, `res_pct` resolution reference table, and memory limit guide.
- **[SETTINGS.md](SETTINGS.md)** — ready-to-use presets for **PS5 Fat/Slim** & **PS5 Pro** and guidance on combining `output_res` with `res_pct`.

Logs are written to `/data/vicetuner/vicetuner.log`.

## Frame Generation

<p align="center">
  <img src="assets/fg_how_it_works.svg?v=2.2.0" alt="How ViceTuner Dual-Mode Frame Generation Works" width="100%" />
</p>

Enable **`fg=1`** in the Web UI (**Quick** or **Tuning -> Frame Generation & Post-FX**) or `config.txt` **before launching GTAVI** (required at boot to reserve 64 MB from the Main Pool for the 3rd and 4th swapchain buffers, `buf[2]` and `buf[3]`). Once launched with `fg=1`, pausing/resuming FG, switching modes, Reflex, ATW, RCAS Sharpness, and Depth Effects all apply live:

- **Mode 1 — `Smooth 2x` (`fg_mode=1`, default — recommended for `30 -> 60` & `40 -> 80 FPS`):** Zero-stall 4-slot FIFO ring with bidirectional interpolation (`N-1 <-> N`) using GTA VI's real motion vectors, 3×3 foreground MV dilation, per-slot velocity/depth snapshots with GPU barrier sync, symmetric 120 Hz/VRR pacing (zero-skip `30 -> 60` & `40 -> 80`), dual-buffer `buf[2..3]` ping-pong, uniform RCAS/Depth FX on both real and generated frames, and instant 0-ms Options/Pause bypass on both 60 Hz and 120 Hz displays.
- **Mode 2 — `Low-Latency 2x` (`fg_mode=0`, zero holdback for `30 -> 60` & `40 -> 80 FPS`):** Forward extrapolation (`N -> N+0.5`) combined with 120 Hz HDMI scanout (`8.3 ms`) and live **DualSense ATW** right-stick camera prediction (`-8` to `12.5 ms` camera turn latency). Real frames present immediately with **0 ms holdback**.
- **Mode 3 — `MOTION 2x` (`fg_mode=3`):** Uses a five-sample depth cross and adjusts the blend toward the newer frame when colors disagree. A local filter limits yellow trails during Focus (L3 + R3). Enable **Enhanced HUD** to protect translucent overlays more aggressively (some moving edges may update at base FPS).
- **Mode 4 — `Smooth 3x` (`fg_mode=2`, `30 -> 90` & `40 -> 120 FPS` on 120 Hz):** Emits 2 bidirectional intermediate frames per real frame pair (`t = 0.333, 0.667`) using `buf[2]` (`t = 0.333`) and `buf[3]` (`t = 0.667`) with GPU-adaptive VRR pacing within the shared 64 MB FG allocation. Automatically falls back to Smooth 2x on 60 Hz displays or when adaptive base frame times exceed `36 ms` (~28 FPS).
- **PS5 Reflex / Anti-Lag (`reflex=1`):** Syncs the CPU to Frame `N-1`'s GPU EOP fence right after submitting Frame `N`, capping the CPU render queue to 1 frame (`-15` to `-25 ms` input lag) with zero GPU bubble. Requires active Frame Generation (`fg=1`); most noticeable in GPU-bound scenarios (~99% GPU load, e.g. Low-Latency 2x).
- **Native PS5 GPU Post-Processing (`gfx1013`):** Requires active `fg=1`. Runs **uniformly on both real and generated frames in Smooth 2x** (no sharpness/DoF flicker between frames; 0.000 ms GPU cost when OFF). Includes RIS-style **Motion-Aware RCAS Sharpening** (`fg_sharpness=0..100`, with noise floor, halo ceiling & motion-adaptive clarity) plus live **Depth-Based GPU Effects** (`fg_depth_fx=1` Foreground-Only RCAS — requires `fg_sharpness > 0`, `fg_depth_fx=2` Photo-Mode Background Bokeh DoF with live Focus Distance).
- **Native PS5 Execution (64 MB RAM — incompatible with `base_highres=1` on Base PS5, automatically skipped when `fg=1` to prevent `CE-108255-1`):** Runs directly on `libSceAgcDriver` (`gfx1013` Oberon compute shader) in both HDR and SDR with no PC, capture card, external DLLs, or 1 GiB memory cuts required.
- **VRR LFC (`lfc=1`):** Zero-artifact low-framerate compensation for 120 Hz VRR displays: repeats each real frame through its flip rate (no GPU cost, no 3rd buffer), keeping VRR smooth down to ~22 FPS. ViceTuner automatically detects the PS5's HDMI VRR state via `libSceRegMgr` and displays a live `VRR ON / OFF` badge in the Web UI.
- **DualSense In-Game Shortcuts (`L1 + R1` held, `L2`/`R2` released — toggleable live via DualSense Shortcuts / `shortcuts=1/0` in Web UI):**
  - **`L1 + R1 + D-Pad Up`:** Cycle **FrameGen Mode** (`Low-Latency 2x -> Smooth 2x -> MOTION 2x -> Smooth 3x` on 120 Hz, or `Low-Latency 2x -> Smooth 2x -> MOTION 2x` on 60 Hz) live.
  - **`L1 + R1 + D-Pad Down`:** Toggle **30 FPS Minigame Mode** (for frame-stepped `.ysc` minigames such as safe cracking or hotwiring).
  - **`L1 + R1 + D-Pad Left / Right`:** Cycle through all **16 ReShade presets** live with a PS5 toast notification.
  - **`L1 + R1 + R3`:** Cycle **live Render Scale `%`** in 5% steps from `45%` up to the boot `res_pct` ceiling (requires `res_pct > 0` at launch).
- **Warmup & 120 Hz Tip:** Allow ~15–20 seconds after loading into gameplay for FG pacing to lock in. On some 120 Hz monitors/TVs, disabling VRR in PS5 display settings (fixed 120 Hz) can further reduce panel overdrive ghosting.

## Community & Bug Reports

For bug reports, configuration help, or test results, join the Discord server: https://discord.gg/Gv3dtgbc8.

## Known Issues

- **Expanded HUD (D-Pad Down):** Leaves FG enabled. When GTA VI clears motion vectors, affected pixels reuse the real frame. Motion can appear at base FPS until valid vectors return; Enhanced HUD cannot recover missing vectors.
- **`lod_lock=1` driving micro-stutter / rubberbanding:** Enabling `lod_lock=1` (Anti-Downgrade) can cause brief game-clock slowdowns or rubberbanding while driving fast as world streaming catches up. Keep `lod_lock=0` if you notice uneven motion.
- **Frame Generation color checks (#104, #105):** Uses the VideoOut buffer format at registration. If the format is unknown, FG stays inactive until supported buffers register. Test both SDR and HDR at 40–80 FPS during startup, expanded HUD, inventory, cutscenes, and nitro. Record display settings and swap format from the log if colors shift.
- **HDR mismatch (PS5 System vs. GTA VI in-game):** Keep **HDR** matched between PS5 System Settings and GTA VI in-game settings (both ON or both OFF, or PS5 HDR set to *On When Supported*) when using Frame Generation to avoid viewport/camera placement issues or crashes on HDR↔SDR mismatch.
- **Frame Generation ghosting:** Some ghosting may still appear in both **Smooth** (`fg_mode=1`) and **Low-Latency** (`fg_mode=0`) modes—noticeably reduced in **Smooth** (mostly subtle around the character silhouette during camera pans), and more visible in **Low-Latency** due to single-frame forward extrapolation. Report issues via **GitHub Issues** or **Discord** and attach `/data/vicetuner/vicetuner.log`.

## Thermals & Temperatures

Unlocking the 30 FPS cap (especially combined with a lower `res_pct`) removes idle time between frames, so the PS5 CPU/SoC runs at sustained full load—similar to native 60 FPS titles. **5–8 °C higher CPU temperatures** compared to stock 30 FPS are expected.

- The PS5's Zen 2 APU is rated up to ~100–105 °C `TjMax` with built-in hardware thermal protection.
- If your console reaches **~88–90 °C** (especially if it already runs at 80–83 °C at stock 30 FPS), check for **dust buildup, restricted airflow, or dry/shifted liquid metal** on older PS5 Fat units.
- **Recommended steps if temperatures are high:**
  - Adjust your fan curve / target temperature via **etaHEN / PS5 Fan Control**.
  - Ensure open ventilation and clean dust from the heatsink and fan.
  - Optionally raise `res_pct` (e.g. `55`–`60`) or lower `fps` to reduce sustained CPU load.

## Building from Source

### Docker (macOS / Linux / Windows)
```sh
chmod +x build.sh
./build.sh
