# Soul Knight PSP-3008 - Build Status

## ✅ Build Status: SUCCESS

Latest GitHub Actions run (`databaseId: 51993893137`):
- **Status**: completed
- **Conclusion**: success
- **Artifact**: `SoulKnight_PSP_3008` downloaded successfully

## Changes Made

### 1. `.github/workflows/build.yml`
- Changed artifact path from `EBOOT.PBP` to `.` (uploads all files)
- This ensures `EBOOT.PBP` is always included regardless of where the Makefile places it

### 2. `Makefile`
- Set `TARGET = EBOOT` producing standard `EBOOT.PBP` filename
- Added `$(BUILDDIR)` rule to create `build/` directory
- Removed `LOGO.PNG` dependency (asset not available)
- Maintains `PSP_LARGE_MEMORY = 1` flag for 52-56MB RAM access

### 3. Generated Assets
- `src/gfx/data/ICON0.PNG` (144x80) - pre-generated with Python PIL
- `src/gfx/data/PIC1.PNG` (480x272) - pre-generated with Python PIL
- `generate_icons.py` - Python script for future icon generation

## Workflow Steps
```yaml
- name: Checkout code
  uses: actions/checkout@v4

- name: Copy XMB icons
  run: cp src/gfx/data/ICON0.PNG src/gfx/data/PIC1.PNG .

- name: Build EBOOT.PBP
  run: make

- name: Upload EBOOT artifact
  uses: actions/upload-artifact@v4
  with:
    name: SoulKnight_PSP_3008
    path: .  # Uploads all files including EBOOT.PBP
```

## To Download EBOOT.PBP
```bash
# Via GitHub CLI (successful)
.\gh.exe run download <RUN_ID> -D .

# Or via web interface:
# 1. Go to: https://github.com/maxdildo/soulknight_psp3008/actions
# 2. Click latest successful run
# 3. Click "Artifacts" tab
# 4. Download "SoulKnight_PSP_3008" artifact
```