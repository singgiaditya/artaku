# Technical Specification — `artaku`

**Product:** Artaku (Financial Command Center)  
**Target Platform:** Omarchy Linux (Wayland / Hyprland)  
**Stack:** C++17, Qt 6 (Qt Quick / QML + Material Dark), SQLite (`QtSql`), `qmake6`  
**Reference PRD:** [0001_PRD.md](./0001_PRD.md)  
**Status:** Draft Specification

---

## 1. System Architecture Overview

`artaku` dibangun sebagai satu binary native berbasis **Omarchy App** architecture:
- **Single window, keyboard-driven** untuk mode GUI (`artaku` atau `artaku open`).
- **Headless CLI** untuk integrasi AI agent dan otomasi (`QT_QPA_PLATFORM=offscreen`, output `--json`).
- **C++17** memegang seluruh state, database SQLite, kalkulasi finansial deterministik, file portal, dan proses eksternal.
- **QML** hanya menangani layout, transisi, dan keyboard shortcuts.

```text
+-----------------------------------------------------------------------+
|                           artaku (Binary)                             |
|                                                                       |
|  CLI Mode (--json / headless)          GUI Mode (QGuiApplication)     |
|  - artaku status --json                - Main.qml (Material Dark)     |
|  - artaku propose --json               - Keyboard Shortcuts           |
|  - artaku skill install                - Persona 5 Command Center UI  |
|             |                                       |                 |
|             +-------------------+-------------------+                 |
|                                 v                                     |
|                    C++ Core (src/backend.{h,cpp})                     |
|   +--------------------+  +------------------+  +------------------+  |
|   | Calculation Engine |  | Roadmap & AI     |  | Omarchy System   |  |
|   | (Deterministic)    |  | Proposal Manager |  | Theme/Translator |  |
|   +--------------------+  +------------------+  +------------------+  |
|             |                      |                                  |
|             +----------+-----------+                                  |
|                        v                                              |
|             SQLite Storage (src/database.{h,cpp})                     |
|             ~/.local/share/artaku/artaku.db                           |
+-----------------------------------------------------------------------+
```

---

## 2. Project Structure (`omarchy-app` Convention)

Semua source code di `src/` tetap **flat** tanpa nested subdirectory selain `src/i18n/` untuk file terjemahan.

```text
artaku/
├── artaku.pro                  # qmake6 project (QT += core gui qml quick quickcontrols2 dbus sql)
├── bin/
│   ├── build                   # qmake6 + make -> build/artaku
│   ├── test                    # build & run Qt Test offscreen
│   └── install                 # makepkg -fsi -> install ke sistem & launcher
├── docs/
│   ├── 0001_PRD.md
│   └── 0002_TECH_SPEC.md
├── src/
│   ├── main.cpp                # CLI dispatch vs QGuiApplication + QML engine
│   ├── cli.{h,cpp}             # Headless CLI commands (--json, skill install)
│   ├── backend.{h,cpp}         # QObject utama: state, Q_PROPERTY, Q_INVOKABLE
│   ├── database.{h,cpp}        # SQLite connection, schema migration, queries
│   ├── calculator.{h,cpp}      # Deterministic financial calculation engine
│   ├── filepicker.h            # Abstract interface untuk export/backup
│   ├── portalfilepicker.{h,cpp}# Implementasi xdg-desktop-portal (D-Bus)
│   ├── theme.{h,cpp}           # Live watcher colors.toml + hyprctl rounding
│   ├── translator.{h,cpp}      # Live watcher ~/.config/omarchy/language + i18n
│   ├── resources.qrc           # Compile QML & i18n JSON ke dalam binary
│   ├── Main.qml                # ApplicationWindow, navigasi, global shortcuts
│   ├── OverviewView.qml        # Dashboard command center
│   ├── RecordsView.qml         # Daftar & filter transaksi
│   ├── GoalsView.qml           # Target & progress goal
│   ├── RoadmapView.qml         # Alokasi bulanan & versi roadmap (Phase 2)
│   ├── AgentsView.qml          # Workspace & approval proposal AI (Phase 3)
│   ├── SettingsView.qml        # Pengaturan tema (Omarchy vs Artaku), bahasa & backup
│   ├── ShortcutOverlay.qml     # Overlay bantuan shortcut (`?`)
│   └── i18n/
│       └── id.json             # Terjemahan (plus bahasa Omarchy lainnya)
├── tests/
│   ├── artaku_tests.pro
│   └── artaku_tests.cpp        # Unit test backend, calculator, database, CLI
└── pkgbuild/
    ├── PKGBUILD
    ├── artaku.desktop
    └── artaku.svg
```

---

## 3. SQLite Database Schema

Lokasi database default: `~/.local/share/artaku/artaku.db` (atau path kustom via argumen/env untuk kebutuhan testing).  
Pragma wajib saat koneksi dibuka:
- `PRAGMA foreign_keys = ON;`
- `PRAGMA journal_mode = WAL;` (aman untuk baca-tulis konkuren antara GUI dan CLI `--json`).

### 3.1. Tabel Phase 1 (Financial Foundation)

```sql
-- Profil finansial dasar (single-user local)
CREATE TABLE IF NOT EXISTS user_profile (
    id INTEGER PRIMARY KEY CHECK (id = 1),
    currency TEXT NOT NULL DEFAULT 'IDR',
    monthly_essential_expenses INTEGER NOT NULL DEFAULT 0, -- untuk hitung coverage dana darurat
    theme_mode TEXT NOT NULL DEFAULT 'omarchy' CHECK (theme_mode IN ('omarchy', 'artaku')),
    reduced_motion INTEGER NOT NULL DEFAULT 0,
    created_at TEXT NOT NULL,
    updated_at TEXT NOT NULL
);

-- Kategori transaksi & goal
CREATE TABLE IF NOT EXISTS categories (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    name TEXT NOT NULL UNIQUE,
    kind TEXT NOT NULL CHECK (kind IN ('income', 'expense', 'goal')),
    color TEXT
);

-- Catatan transaksi (Income, Expense, Savings/Investment Contribution, Withdrawal, Debt Payment)
CREATE TABLE IF NOT EXISTS transactions (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    amount INTEGER NOT NULL CHECK (amount > 0), -- disimpan dalam satuan terkecil (Rupiah integer)
    tx_date TEXT NOT NULL,                      -- ISO-8601: YYYY-MM-DD
    category_id INTEGER REFERENCES categories(id),
    description TEXT NOT NULL,
    tx_type TEXT NOT NULL CHECK (tx_type IN (
        'income', 'expense', 'savings_contribution',
        'investment_contribution', 'withdrawal', 'debt_payment'
    )),
    status TEXT NOT NULL DEFAULT 'confirmed' CHECK (status IN ('planned', 'confirmed')),
    recurrence TEXT NOT NULL DEFAULT 'none' CHECK (recurrence IN ('none', 'weekly', 'monthly', 'yearly', 'custom')),
    goal_id INTEGER REFERENCES goals(id) ON DELETE SET NULL,
    notes TEXT,
    created_at TEXT NOT NULL
);

-- Target finansial
CREATE TABLE IF NOT EXISTS goals (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    name TEXT NOT NULL,
    description TEXT,
    category TEXT NOT NULL,
    target_amount INTEGER NOT NULL CHECK (target_amount >= 0),
    current_amount INTEGER NOT NULL DEFAULT 0 CHECK (current_amount >= 0),
    monthly_target INTEGER NOT NULL DEFAULT 0,
    target_date TEXT,                           -- ISO-8601: YYYY-MM-DD (opsional)
    priority INTEGER NOT NULL DEFAULT 1,
    status TEXT NOT NULL DEFAULT 'active' CHECK (status IN ('active', 'paused', 'completed', 'archived')),
    created_at TEXT NOT NULL,
    updated_at TEXT NOT NULL
);
```

### 3.2. Tabel Phase 2 & 3 (Roadmap Versioning & AI Proposals)

```sql
-- Versi roadmap (Original, Active, Historical)
CREATE TABLE IF NOT EXISTS roadmap_versions (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    version_number INTEGER NOT NULL UNIQUE,
    label TEXT NOT NULL,                        -- e.g. 'Original', 'Approved Update'
    reason TEXT,
    source TEXT NOT NULL CHECK (source IN ('user', 'ai_approved')),
    agent_name TEXT,
    is_active INTEGER NOT NULL DEFAULT 0,
    created_at TEXT NOT NULL
);

-- Alokasi bulanan per goal dalam suatu versi roadmap
CREATE TABLE IF NOT EXISTS roadmap_allocations (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    roadmap_version_id INTEGER NOT NULL REFERENCES roadmap_versions(id) ON DELETE CASCADE,
    goal_id INTEGER NOT NULL REFERENCES goals(id) ON DELETE CASCADE,
    priority INTEGER NOT NULL,
    monthly_allocation INTEGER NOT NULL CHECK (monthly_allocation >= 0)
);

-- Proposal perubahan roadmap dari AI Agent (Human-in-the-loop)
CREATE TABLE IF NOT EXISTS agent_proposals (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    agent_name TEXT NOT NULL,
    summary TEXT NOT NULL,
    reasoning TEXT NOT NULL,
    assumptions_json TEXT NOT NULL,
    proposed_allocations_json TEXT NOT NULL,     -- diff alokasi yang diajukan
    status TEXT NOT NULL DEFAULT 'pending' CHECK (status IN ('pending', 'approved', 'rejected')),
    created_at TEXT NOT NULL,
    decided_at TEXT
);

-- Audit log untuk aksi sensitif (approval, delete, restore, export)
CREATE TABLE IF NOT EXISTS audit_logs (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    actor TEXT NOT NULL,                        -- 'user' atau nama agent
    action TEXT NOT NULL,
    detail_json TEXT,
    created_at TEXT NOT NULL
);
```

*Catatan:* Semua nilai uang disimpan sebagai `INTEGER` (Rupiah penuh tanpa floating-point) untuk menghindari error pembulatan aritmetika.

---

## 4. Deterministic Calculation Engine (`src/calculator.{h,cpp}`)

Seluruh perhitungan dilakukan di C++ secara deterministik (bukan oleh AI):

| Metrik | Formula |
|---|---|
| **Monthly Income** | Sum `transactions` (`tx_type = 'income'`, `status = 'confirmed'`) pada bulan terpilih |
| **Monthly Expenses** | Sum `transactions` (`tx_type = 'expense'`, `status = 'confirmed'`) pada bulan terpilih |
| **Monthly Cash Flow** | `Monthly Income - Monthly Expenses` |
| **Available Planning Budget** | `Monthly Cash Flow - Planned Obligations` |
| **Goal Progress (%)** | `(current_amount / target_amount) * 100.0` (0 jika `target_amount == 0`) |
| **Estimated Goal Completion** | `ceil((target_amount - current_amount) / monthly_allocation)` bulan |
| **Emergency Fund Coverage** | `emergency_fund_balance / monthly_essential_expenses` (dalam satuan bulan) |

---

## 5. C++ ↔ QML Interface (`src/backend.{h,cpp}`)

`Backend` diekspos ke QML melalui `engine.rootContext()->setContextProperty("backend", &backend)`.

### 5.1. `Q_PROPERTY` (Reaktif ke QML)
- `monthlyIncome` (`qint64`, `NOTIFY dataChanged`)
- `monthlyExpenses` (`qint64`, `NOTIFY dataChanged`)
- `monthlyCashFlow` (`qint64`, `NOTIFY dataChanged`)
- `totalSavings` (`qint64`, `NOTIFY dataChanged`)
- `emergencyFundCoverage` (`double`, `NOTIFY dataChanged`)
- `selectedMonth` (`QString` `YYYY-MM`, `NOTIFY periodChanged`)
- `transactions` (`QVariantList`, `NOTIFY dataChanged`)
- `goals` (`QVariantList`, `NOTIFY dataChanged`)
- `activeRoadmap` (`QVariantList`, `NOTIFY roadmapChanged`)
- `pendingProposals` (`QVariantList`, `NOTIFY proposalsChanged`)
- `lastError` (`QString`, `NOTIFY errorOccurred`)
- `canUndo` / `canRedo` (`bool`, `NOTIFY historyChanged`)
- `themeMode` (`QString`: `"omarchy"` atau `"artaku"`, `NOTIFY settingsChanged`)
- `reducedMotion` (`bool`, `NOTIFY settingsChanged`)

### 5.2. `Q_INVOKABLE` (Aksi dari QML)
- **Records:** `addTransaction(...)`, `updateTransaction(id, ...)`, `deleteTransaction(id)`, `confirmPlannedTransaction(id)`
- **Goals:** `addGoal(...)`, `updateGoal(id, ...)`, `setGoalStatus(id, status)`, `contributeToGoal(goalId, amount, date)`
- **Roadmap (Phase 2):** `saveRoadmapAllocations(allocations, reason)`, `restoreRoadmapVersion(versionId)`
- **AI Proposals (Phase 3):** `approveProposal(proposalId)`, `rejectProposal(proposalId)`
- **Data Portability & Undo:** `exportJson()`, `importBackup()`, `undo()`, `redo()`
- **Settings:** `setThemeMode(mode)`, `setReducedMotion(enabled)`

---

## 6. Headless CLI & AI Agent Contract (`src/cli.{h,cpp}`)

Mengikuti konvensi **Agents can drive it** dari `omarchy-app`, `artaku` mendukung mode tanpa display (`QT_QPA_PLATFORM=offscreen` diset sebelum `QGuiApplication` dibuat).

### 6.1. Daftar Subcommand
- `artaku` / `artaku open` — Menjalankan GUI normal.
- `artaku status --json [--month YYYY-MM]` — Mengembalikan ringkasan finansial deterministik, daftar goal aktif, dan alokasi roadmap aktif.
- `artaku records --json [--month YYYY-MM] [--type income|expense|...]` — Mengembalikan daftar transaksi (tanpa field `notes` pribadi secara default untuk **data minimization**).
- `artaku propose --json --file <proposal.json>` (atau via stdin) — Memvalidasi skema proposal dari AI agent, menghitung dampak proyeksi, lalu menyimpannya ke `agent_proposals` dengan status `pending` (tidak pernah mengubah roadmap aktif secara langsung).
- `artaku skill install` — Memasang skill agent `artaku` ke direktori skill user agar agent eksternal tahu cara memanggil CLI ini.

### 6.2. Aturan CLI
- Output sukses: JSON valid di `stdout`, exit code `0`.
- Output error: JSON error atau pesan jelas di `stderr`, exit code `1`.
- AI agent **dilarang** memodifikasi `transactions`, `goals`, atau `roadmap_versions` langsung via CLI; jalur mutasi dari agent hanya melalui `propose` yang menunggu approval user di GUI.

---

## 7. UI/UX, Theme & Keyboard Navigation

### 7.1. Dual Theme Mode: Omarchy System vs Artaku Signature (Persona 5)
Untuk menghindari benturan antara identitas visual Persona 5 dan konvensi desktop Omarchy, aplikasi menyediakan pengaturan **`themeMode`** di `SettingsView.qml` (tersimpan di SQLite `user_profile.theme_mode`):

1. **`omarchy` (Default — Mengikuti Tema Komputer Omarchy):**
   - Aksen utama mengikuti `theme.accent` dari `~/.local/state/omarchy/current/theme/colors.toml` secara live.
   - Corner radius mengikuti `theme.radius` dari `hyprctl` (`Math.min(4, theme.radius)` untuk badge/chip).
   - Menggunakan `Material.theme: Material.Dark` dengan kontras tinggi agar menyatu dengan tema desktop user.
2. **`artaku` (Signature Persona 5 Command Center):**
   - Menggunakan palet khas Persona 5: **Deep Black** (`#0D0D0F`), **Charcoal Gray** (`#18181C`), **Crimson Red** (`#DC143C`), dan **Off White**.
   - Sudut tajam (`radius: 0`), tipografi high-contrast, panel berlapis, dan indikator progres yang tegas.

Di kedua mode, **Reduced Motion** juga dapat diatur di Settings, dan komponen kecil tetap menjaga keterbacaan finansial (hijau untuk status positif, amber untuk peringatan/pending).

### 7.2. Keyboard Shortcuts (`Shortcut { context: Qt.ApplicationShortcut }`)
| Shortcut | Aksi |
|---|---|
| `1` – `6` | Pindah halaman (`Overview`, `Records`, `Goals`, `Roadmap`, `AI Agents`, `Settings`) |
| `N` | Tambah transaksi baru (atau goal baru jika di tab Goals) |
| `Ctrl+Z` / `Ctrl+Shift+Z` | Undo / Redo aksi terakhir |
| `Ctrl+E` | Export data JSON via `xdg-desktop-portal` |
| `?` | Tampilkan / tutup overlay daftar shortcut |
| `Q` | Keluar aplikasi (konfirmasi jika ada perubahan/dialog belum tersimpan) |

---

## 8. Security, Privacy & Reliability

1. **Atomic Save & Backup:** Export JSON dan backup file ditulis ke file sementara di sebelah target lalu di-rename secara atomik (`QSaveFile`).
2. **Portal File Picker:** Semua dialog buka/simpan file menggunakan `org.freedesktop.portal.FileChooser` via D-Bus.
3. **Data Minimization:** Perintah `artaku status --json` dan `artaku records --json` hanya mengekspos angka agregat, kategori, dan metadata goal yang diperlukan untuk analisis—tidak mengirim catatan personal (`notes`) kecuali diminta eksplisit oleh user.
4. **Local-Only & Offline-First:** Tidak ada telemetri atau sinkronisasi cloud; seluruh data berada di `~/.local/share/artaku/artaku.db`.

---

## 9. Verifikasi & Testing Plan

1. **Unit Tests (`bin/test`):**
   - `Calculator`: cash flow, goal progress, ETA bulan, pembagian nol (`target_amount == 0`).
   - `Database`: migrasi skema di temp directory, insert/update/delete transaksi, constraint integritas.
   - `CLI`: validasi output `--json` untuk `status` dan penolakan payload invalid pada `propose`.
   - `Theme` & `Translator`: uji dengan temp directory & fake `hyprctl`.
2. **Offscreen QML Verification:**
   - Render `qrc:/Main.qml` dengan `QT_QPA_PLATFORM=offscreen` dan `QT_FORCE_STDERR_LOGGING=1` untuk memastikan nol QML warning dan layout tidak terpotong (termasuk saat ganti bahasa).
3. **System Integration:**
   - `bin/build` → jalankan `build/artaku` langsung.
   - `bin/install` → verifikasi muncul di Omarchy launcher (`Super + Space`) dengan ikon dan `.desktop` yang sesuai.
