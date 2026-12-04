# Project Guidelines — MemLess

## Tech Stack & Target Platform
- **Bahasa:** C (Native Win32 C, sama seperti arsitektur aplikasi utilitas klasik Windows)
- **Target OS:** Windows Desktop dengan kompatibilitas penuh untuk **Windows 7 SP1** hingga **Windows 10/11**.
- **Compiler & Konfigurasi Build:**
  - Gunakan MSVC (`cl.exe` / Visual Studio / CMake) atau MinGW-w64 dengan definisi target minimum Windows 7 (`_WIN32_WINNT=0x0601`, `WINVER=0x0601`).
  - Gunakan static linking CRT (misal `/MT` di MSVC) agar menghasilkan `.exe` mandiri tanpa butuh instalasi VC++ Redistributable di Windows 7.
  - Jangan menggunakan Win32 API yang hanya tersedia di Windows 10/11 tanpa fallback atau pengecekan runtime.

## UI / Tampilan
- **Gaya Tampilan:** Tampilan desktop Windows **lawas / klasik (Native Win32)** bergaya aplikasi bawaan Windows 7 / Task Manager Windows 10 (kontrol standar seperti Menu Bar, Tab Control, ListView/Tabel, Status Bar, Progress Bar).
- **Teknologi UI:**
  - **Win32 API langsung** + **Windows Common Controls (`comctl32.dll` v6)** + **Resource Script (`resource.rc` & `resource.h`)** dan manifest aplikasi.
  - Hindari framework modern yang tidak mendukung Windows 7 (seperti WinUI 3, UWP, atau WebView2).
- **Karakteristik:** Sangat ringan (target ukuran kecil), responsif, hemat memori, dan menghasilkan binary (`.exe`) mandiri.

## Orisinalitas Kode
- Semua kode C dan resource UI ditulis dari nol (*clean-room*) mengacu pada dokumentasi resmi Windows API / NT API tanpa menyalin langsung kode sumber berlisensi GPLv3.

## Aturan Teknis Win32 & UI (Pencegahan Bug)
- **Urutan Header Windows:** `<windows.h>` wajib selalu di-include **paling atas** sebelum `<commctrl.h>`, `<psapi.h>`, `<shellapi.h>`, atau `<tlhelp32.h>` (sudah dijaga dengan `.clang-format` `SortIncludes: Never`).
- **Switch View / Kategori UI:** Setiap kali menyembunyikan/menampilkan sekumpulan kontrol Win32 (`ShowWindow`), wajib memanggil `RedrawWindow(hwndParent, NULL, NULL, RDW_ERASE | RDW_INVALIDATE | RDW_ALLCHILDREN)` agar kontrol lama (`GroupBox`/`ListView`) terhapus bersih dan tidak bertumpuk.
- **Kontrol Spinner (`msctls_updown32`):** Berikan koordinat dan ukuran eksplisit di sebelah kontrol `EDIT` (`UDM_SETBUDDY`), jangan mengandalkan `UDS_ALIGNRIGHT` dengan ukuran `0,0,0,0`.

