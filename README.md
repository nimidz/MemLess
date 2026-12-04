<div align="center">

  <img src="res/memless_github.png" width="220" alt="MemLess" />

  <p align="center">
    <strong>Less Memory Usage, More Performance.</strong>
    <br />
    <em>Lightweight Native Win32 Memory Monitor, Cleaner &amp; Benchmark Utility for Windows 7 SP1 – Windows 11.</em>
  </p>

  <p align="center">
    <a href="#-features"><b>Features</b></a> •
    <a href="#-screenshots"><b>Screenshots</b></a> •
    <a href="#-requirements"><b>Requirements</b></a> •
    <a href="#-build"><b>Build</b></a>
  </p>

  <div align="center">
    <img src="https://img.shields.io/badge/Version-v1.0.0-6366f1?style=for-the-badge&logo=windows&logoColor=white&labelColor=1e1e2e" alt="Version v1.0.0" />
    <img src="https://img.shields.io/badge/Language-Native%20Win32%20C-00C48C?style=for-the-badge&logo=c&logoColor=white&labelColor=1e1e2e" alt="Native Win32 C" />
    <img src="https://img.shields.io/badge/Platform-Win%207%20SP1%20--%20Win%2011-f59e0b?style=for-the-badge&labelColor=1e1e2e" alt="Windows 7 SP1 - Windows 11" />
    <img src="https://img.shields.io/badge/Binary-~223%20KB%20Portable-ec4899?style=for-the-badge&labelColor=1e1e2e" alt="Portable Binary" />
  </div>

</div>

---

## ✨ Features

* **Real-Time Memory Graph & Table** — Compact Task Manager-style RAM graph with collapsible 4-column breakdown (*Physical RAM*, *Page File*, *Commit Charge*, *System Cache*, *Kernel Pools*).
* **8 Cleaning Regions** — *Working set*, *System file cache*, *Modified file cache*, *Modified page list*, *Standby list*, *Standby list (no priority)*, *Registry cache (Win 8.1+)*, and *Combine memory (Win 10+)*.
* **One-Click & Quick Dropdown** — **Less Memory** split button cleans all selected targets or triggers any single region directly from the dropdown.
* **Smart Auto-Clean & Game Mode** — Clean automatically by RAM `%` threshold or minute interval, with **Fullscreen Auto-Pause** and **Process Exclusion / Whitelist**.
* **Customizable System Tray** — Live `%` icon (*Solid box* or *Transparent text*), custom font (`ChooseFont`), custom *Normal / Warning / Critical* colors, custom *Left & Middle* click actions, and quick submenus.
* **Zero-Blink UAC & Startup** — Runs elevated flush tasks silently without restarting the main window, plus optional **Task Scheduler** startup (appears in *Task Manager → Startup apps*, skips UAC).
* **Built-In RAM Benchmark** — *Hold RAM* or *Stress & Verify* mode with target `%`, duration, live bandwidth (`GB/s`), and error counter.

---

## 📸 Screenshots

<div align="center">
  <table>
    <tr>
      <td align="center"><b>Main Monitor</b></td>
      <td align="center"><b>System Tray Menu</b></td>
    </tr>
    <tr>
      <td align="center" valign="middle">
        <img src="assets/screenshot-main.png" height="280" alt="MemLess Main Window" />
      </td>
      <td align="center" valign="middle">
        <img src="assets/screenshot-tray.png" height="178" alt="MemLess Tray Menu" />
      </td>
    </tr>
  </table>
</div>

---

## 💻 Requirements

* **OS:** Windows 7 SP1, Windows 8 / 8.1, Windows 10, Windows 11 (x64)
* **Runtime:** None (static CRT `/MT` standalone `.exe`, portable `MemLess.ini`)

---

## 🛠️ Build

Requires **Visual Studio 2022 Build Tools** (MSVC + Windows SDK):

```bat
build.bat
```

Output binary is generated at `build\MemLess.exe`.
