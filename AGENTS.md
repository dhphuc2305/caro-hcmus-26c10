# AGENTS.md

## Project Overview
Graphical Caro (Gomoku) game in C/C++ for Windows using **Raylib 5.5**, structured as a modular **MVC architecture** under `src/` (HCMUS *Cơ sở lập trình* Caro project). Features full Vietnamese Unicode diacritics (synthesized for pixel fonts and preserved natively for `Fz*` Vietnamized fonts), 16 built-in themes (Default Christmas + 12 Zodiac portraits + 15 Anime themes) + Random Mix mode (excluding default Christmas), 7 MP3 soundtrack tracks + procedural 16-bit SFX, binary file persistence (`settings.bin`, `stats.bin`, `replays.bin`, `saves/gamelist.bin`, `saves/*.dat`), max 10 sequentially numbered save slots inside `saves/`, drill-down per-saved-file Statistics screen, interactive Match Replay viewer on every round (hidden on match-over), in-match Exit confirmation modal (`Save & Exit`, `Continue Playing`, `Back to Main Menu`), post-match setup updates (fixed player names, editable avatars & consecutive win count), and bilingual UI (Tiếng Việt có dấu / English).

## Build & Run
- **Compiler:** `g++` (MSYS2 UCRT64 on Windows) with Raylib 5.5 (`C:\msys64\ucrt64`)
- **Build command:**
  ```powershell
  g++ -Wall -Isrc src/main.cpp src/model/board_logic.cpp src/model/bot_ai.cpp src/model/storage.cpp src/view/view_core.cpp src/view/view_themes.cpp src/view/view_audio.cpp src/view/view_board_vfx.cpp src/view/view_screens.cpp src/control/control.cpp -o run.exe -lraylib -lopengl32 -lgdi32 -lwinmm
  ```
- **Run:**
  ```powershell
  .\run.exe
  ```

## Modular MVC File Structure
```text
src/
├── main.cpp                  # Entry point: initializes Model, View, runs Controller, cleans up
├── model/
│   ├── model.h               # Public Model API & shared structs (_POINT, MoveRecord, SaveMeta, GameStats, GameConfig, ReplayRecord)
│   ├── board_logic.cpp       # 15x15 grid, ResetGame, ResetData, CheckBoard, CheckWin, GetWinningLine, replay move history
│   ├── bot_ai.cpp            # Easy / Medium / Hard Bot AI (tactical scan + Minimax Alpha-Beta)
│   └── storage.cpp           # Binary I/O: settings.bin, stats.bin, gamelist.bin, replays.bin, *.dat (MAX_SAVES = 10)
├── view/
│   ├── view.h                # Public View API callable by Controller
│   ├── view_internal.h       # Private cross-module declarations shared within src/view/
│   ├── view_core.cpp         # Window, VirtualCanvas, Fonts/Viet synthesizer, Localization (Tr), CARO logo, UI widgets
│   ├── view_themes.cpp       # 16 built-in themes + themes/ scan, Random Mix LRU cache, Avatars, Bot portraits (Easy/Medium/Hard)
│   ├── view_audio.cpp        # 7-track MP3 BGM streaming + procedural 16-bit SFX synthesizer
│   ├── view_board_vfx.cpp    # Board & replay board rendering, piece pop, particles, energy slash, side cards, victory modal
│   └── view_screens.cpp      # Pure UI layouts for Menu, Mode Select, Setup, Gameplay HUD, Load, Settings, Stats/Replays, Replay Viewer, Info
└── control/
    ├── control.h             # Public Controller API (Play, StartGame, ExitGame)
    └── control.cpp           # Main loop, screen state machine, timers, input, post-match edit lock, replay playback controller
```

## Runtime Assets & Binary Data Files
- `assets/logo_caro.png`: Transparent 16-bit pixel-art `"CARO"` title logo for Main Menu.
- `themes/`: `00_christmas` (aurora village + 12 Zodiac portraits) + `01_jojo`..`15_seven_deadly_sins`.
- `fonts/`: 7 fonts (`04B_30__.TTF`, `Fz Dom Casual.ttf`, `FZ-Orcish.ttf`, `FzPatuaOne.ttf`, `Minecraft.ttf`, `upheavtt.ttf`, `VCR_OSD_MONO_1.001.ttf`).
- `music/`: 7 MP3 tracks (`Beautiful In White.mp3`, `Believer.mp3`, `Canon in D.mp3`, `Golden Hour.mp3`, `Memories.mp3`, `Noi nay co anh.mp3`, `Perfect.mp3`).
- `saves/`: Dedicated save folder storing `saves/gamelist.bin` and up to 10 binary `saves/<name>.dat` match saves.
- `settings.bin`, `stats.bin`, `replays.bin`: Versioned binary runtime persistence files.

## Conventions & Guidelines for Agents
1. **Strict MVC Boundaries:** Keep `src/model/` free of Raylib headers. `src/control/` interacts with `src/view/` strictly through `src/view/view.h` and with `src/model/` strictly through `src/model/model.h`.
2. **Avoid `<windows.h>` in Raylib files:** Never include `<windows.h>` in files that include `raylib.h` (`src/view/` and `src/control/`).
3. **Board Representation:** `_A[i][j].c` uses `0` for empty, `-1` for Player 1 (`_TURN == true`, `'X'`), and `1` for Player 2 / Bot (`_TURN == false`, `'O'`).
4. **Bilingual UTF-8 Strings:** Use `Tr("Tiếng Việt có dấu", "English")` for all user-facing UI text.
5. **Verification:** After any code change, compile with the `g++ -Wall -Isrc ...` command above and confirm exit code `0` with zero warnings.
