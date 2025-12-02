# Cannabis Work Station (Win32)

Strain browser and Cannabis calculator. A fast, single-file Win32 desktop app for browsing a cannabis strains CSV and running grow tools. The CSV is embedded into the executable for easy redistribution; you can also open and edit CSVs from disk.

## Features
- Embedded CSV: Resource-embedded database (`DBCSV`) for single-file distribution; falls back to `db/*.csv` if not embedded.
- Unicode + Robust CSV: Handles UTF-8 with BOM, quoted fields, and large files; headers and rows are Unicode.
- Search & Filters: Instant search across all columns, dedicated Breeders window with live search, and an Advanced Search dialog (category checkboxes: Name/Breeder/Effects/Flavors/Ailments).
- Columns & Sorting: Show/hide columns, click headers to sort ascending/descending; column mapping preserves model order.
- Editors & Save: In-place cell edit, Add New Strain dialog with basic validation; Save, Save As; dirty-state prompts.
- Export & Backup: Export Filtered View (respects current columns and sorting), Quick Backup with timestamp and rotation, manual Backup.
- Performance UI: Two distinct progress bars (Processing vs Rendering) to avoid overlap, single-instance loading dialog.
- Multithreaded Filtering: Parallel filtering for big datasets with adaptive thread count; live CPU/threads readout.
- Persistent Settings: INI at `%APPDATA%\CannaWS\settings.ini` stores window placement, visible columns, breeder UI prefs, last breeder.
- Wine-friendly UI: Avoids unstable controls, uses ListBox/GroupBox where appropriate; BTNFACE theme for a consistent look.
- Calculators: Punnett Square (multi-locus), Nutrient Levels (ppm from N-P-K labels), NPK Ratio, Yield & Height (heuristic), Growth Timelines, Light (PPFD/DLI), Grams per area, Measurement converter, Water.
- Help & Docs: Help → Documentation opens embedded HTML docs; Help → About shows app icon and credits.
- Program Icon: `res/appicon.ico` embedded and used for the app and About.

## Complete Feature List
- Single-file EXE with embedded CSV and embedded HTML documentation
- Unicode CSV parsing with BOM handling and robust quoted-field parsing
- Fast search across all columns; Advanced Search with category scoping
- Breeders window with live filtering
- Columns dialog with scrollable checklist; single-click toggles; resizable
- Click-to-sort headers; toggle ascending/descending
- In-place cell editing; Add New Strain full-row editor; basic validation
- Save / Save As with UTF-8 BOM; dirty-state prompts
- Export Filtered View (respects visibility and sort); Quick Backup with rotation; manual Backup
- Dual progress bars for processing vs rendering; single-instance loading dialog
- Multithreaded filtering with adaptive threads and CPU/thread readout
- Persistent settings (window placement, columns, breeder prefs, last breeder)
- Wine-friendly controls and consistent theme
- Calculators suite (Punnett, Nutrient, NPK, Yield & Height, Timelines, Light, Grams/area, Measurement, Water)
- Help → Documentation (embedded), Help → About (with icon)

## Keyboard Shortcuts
- Ctrl+O: Open CSV…
- Ctrl+S: Save
- Ctrl+R: Reload CSV…
- Ctrl+E: Export Filtered View…
- Ctrl+B: Breeders…
- Ctrl+W: Water Calculator
- Ctrl+N: Add New Strain…
- Ctrl+L: Columns…
- Ctrl+Shift+B: Quick Backup (timestamp)
- F1: About
Tip: Help → Documentation has no default shortcut.

## Build (MinGW cross-compile on macOS/Linux)
Prereqs: `x86_64-w64-mingw32-g++` and `windres` (Homebrew or your distro). The build produces a statically linked, single `.exe`.

```zsh
# From repo root
make
```

Output: `cannaWorkStation.exe`

Notes
- `res/app.rc` embeds the CSV at `db/strains-kushy_api.2017-11-14.csv` as COFF object via `windres` and links it in (`DBCSV` RCDATA).
- Static link: `-static-libgcc -static-libstdc++` for simple redistribution.
- The loading dialog is single-instance and shows two bars for processing vs rendering.

## Build (Visual Studio)
- Open `CannaWS.sln`.
- Build `Release|x64`.

Notes
- Links `comctl32`, `comdlg32`, `shlwapi`.
- `res\app.rc` embeds `res\app.ico` (optional) and the CSV (`..\db\strains-kushy_api.2017-11-14.csv`).

## Run
- Windows: Double-click `cannaWorkStation.exe`.
- macOS/Linux: Use Wine:

```zsh
wine cannaWorkStation.exe
```

## Usage
- Getting Started:
	1) Launch the app — the embedded CSV will load automatically.
	2) Use the search box for instant filtering across all columns.
	3) Click column headers to sort (click again to toggle asc/desc).
	4) Open View → Columns… and single‑click items to toggle visibility. The dialog is resizable and scrollable.
	5) Open Filters → Breeders… for breeder-only filtering, or Filters → Advanced Search… to limit search to specific categories.
	6) Double‑click any cell to edit. Use Edit → Add New Strain… to add a complete row.
	7) Save with File → Save / Save As…; you’ll be prompted on exit if there are unsaved edits.
	8) Export the current view via File → Export Filtered View…; Quick Backup creates timestamped backups with rotation.
	9) Help → Documentation opens offline HTML docs; Help → About shows credits and the app icon.

- Show All:
	- Filters → Show All clears search, breeder filter, Advanced Search selections, and sorting, and refreshes all views.

- Calculators Overview (Tools menu):
	- Punnett Square: Enter multi-locus genotypes (e.g., `AaBb` × `Aabb`). Outputs gametes, genotype frequencies, and a grid (when small).
	- Nutrient Levels: Enter N-P-K label (N-P2O5-K2O) and dose per L (g or mL + density). Outputs elemental N/P/K ppm and totals with guidance ranges.
	- NPK Ratio: Normalize N:P:K to a simple integer ratio and percentages.
	- Light Calculator: Provide watts and area; outputs W/sqft, estimated PPFD, and DLI (veg/flower) with target ranges.
	- Yield & Height (EXP): Heuristic yield based on PPFD and strain factor; rough height estimate.
	- Grams per Area: Compute g/sqft and g/m² from total grams and area.
	- Measurement: Convert between common mass, volume, length, area, and temperature units.
	- Water Calculator: Mix volumes and EC/TDS (basic guidance window).

## Data & Encoding
- CSV parsing supports quoted fields and embedded commas; UTF-8 BOM is detected and preserved on save (writes BOM).
- Embedded CSV takes precedence on startup; if missing, the app loads `db/*.csv`.

## Settings
- Stored under `%APPDATA%\CannaWS\settings.ini`.
- Persists: column visibility, breeder dropdown visible item count, last breeder, main window placement.

## Source Layout
- `src/main.cpp`: App entry, main window class registration, accelerator table, window placement persistence.
- `src/ui.cpp`: Core UI and logic — menus, loading dialog (dual progress bars), CSV load/save (embedded and on-disk), ListView population, sorting, filtering (Advanced Search, Breeders), columns visibility, editing, export/backup.
- `src/utils.{h,cpp}`: Settings INI helpers and small utilities.
- `src/theme.{h,cpp}`: UI theme, fonts, utility icon creation.
- `src/calc_windows.cpp`: Calculator windows (Water, etc.) and integrations.
- `src/calculators/*.cpp`: Calculator logic implementations (Punnett, nutrient, NPK, light, timelines, yield/height, grams per sqft, measurement).
- `res/app.rc`: Resource script embedding CSV (RCDATA `DBCSV`) and optional icons.
- `Makefile`: MinGW-w64 static build; compiles RC to COFF and links as `res/app.o`.

## Packaging
- The generated `cannaWorkStation.exe` is a single-file binary with embedded CSV, HTML docs, and app icon. Distribute it as-is.

## About
- Mentioned on overgrow.com and icmag.com forums. All tools and data are provided as-is.
- Help → About shows the program icon and credits.

---

For a richly formatted version of this README with navigation, see: `docs/index.html`.
