<div align="center">

  <img src="assets/banner.svg" width="100%" alt="MemLess Banner" />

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
    <img src="https://img.shields.io/badge/i18n-31%20Languages-06b6d4?style=for-the-badge&labelColor=1e1e2e" alt="31 Languages" />
    <img src="https://img.shields.io/badge/Platform-Win%207%20SP1%20--%20Win%2011-f59e0b?style=for-the-badge&labelColor=1e1e2e" alt="Windows 7 SP1 - Windows 11" />
    <img src="https://img.shields.io/badge/Portable%20%26%20Setup-~397%20KB-ec4899?style=for-the-badge&labelColor=1e1e2e" alt="Portable & Setup" />
  </div>

</div>

---

## ✨ Features

* **Real-Time Memory Graph & Table** — Compact Task Manager-style RAM graph with collapsible 4-column breakdown (*Physical RAM*, *Page File*, *Commit Charge*, *System Cache*, *Kernel Pools*).
* **8 Cleaning Regions** — *Working set*, *System file cache*, *Modified file cache*, *Modified page list*, *Standby list*, *Standby list (no priority)*, *Registry cache (Win 8.1+)*, and *Combine memory (Win 10+)*.
* **One-Click & Quick Dropdown** — **Less Memory** split button cleans all selected targets or triggers any single region directly from the dropdown.
* **Smart Auto-Clean & Game Mode** — Clean automatically by RAM `%` threshold or minute interval, with **Fullscreen Auto-Pause** and **Process Exclusion / Whitelist**.
* **Customizable System Tray** — Live `%` icon (*Solid box* or *Transparent text*), custom font (`ChooseFont`), custom *Normal / Warning / Critical* colors, custom *Left & Middle* click actions, and quick submenus.
* **31 Languages (i18n)** — Full built-in localization across the app, Settings, About dialog, and 3-slide Installer, with external `i18n\<Language>.ini` override support.
* **Portable & 3-Slide Installer** — Available as standalone `MemLess.v1.0.0-Portable.exe` or `MemLess.v1.0.0-Setup.exe` (auto-stops running instances on update, optional Startup, UAC-free Task Scheduler, Desktop & Start Menu shortcuts).
* **Auto-Update Check** — Silently checks GitHub Releases (`nimidz/memless`) on startup (toggleable in *Settings → General*, default ON).
* **Zero-Blink UAC & Built-In RAM Benchmark** — Silent elevated flush worker plus *Hold RAM* and *Stress & Verify* benchmark modes with live bandwidth (`GB/s`) and error counter.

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

Outputs `build\MemLess.v1.0.0-Portable.exe` and `build\MemLess.v1.0.0-Setup.exe`.
