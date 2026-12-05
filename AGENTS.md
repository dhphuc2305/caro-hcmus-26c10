# AGENTS.md

## Project Overview
Graphical Caro (Gomoku) game in C/C++ for Windows using **Raylib 5.5**, built following an MVC-style separation across `.cpp` files (HCMUS *Cơ sở lập trình* Caro project). Features full Vietnamese Unicode diacritics (automatically synthesized for pixel fonts lacking Vietnamese glyphs), 12 built-in themes + extensible `themes/<folder>/` system (up to 32 themes, each with its own background, X/O pieces, UI palette, and 6 characters), 2-step New Game setup (`2 Người Chơi` / `Dễ` / `Trung Bình` / `Khó` -> Names, Avatars, Consecutive Wins target), centered 15x15 gameplay board with left/right player portrait & individual stats panels and top 30s turn timer, 20-slot Save/Load with scrollable metadata cards, overall match statistics, custom pixel fonts (`fonts/`), multiple music tracks (`music/` + `bgm.wav`), volume slider, and bilingual UI (Tiếng Việt có dấu / English).

## Build & Run
- **Compiler:** `g++` (MSYS2 UCRT64 on Windows) with Raylib 5.5 (`C:\msys64\ucrt64`)
- **Build command:**
  ```powershell
  g++ main.cpp model.cpp view.cpp control.cpp -o run.exe -lraylib -lopengl32 -lgdi32 -lwinmm
  ```
- **Run:**
  ```powershell
  .\run.exe
  ```

## File Structure
- `main.cpp`: Entry point (`main()`). Initializes `srand`, loads `settings.txt`, initializes Raylib window/themes/audio/fonts (`InitRaylibView`), runs `Play()`, and cleans up (`CloseRaylibView`).
- `model.cpp`: Game state, constants, win/draw logic, file I/O, statistics, and PvE Bot AI.
  - Constants: `BOARD_SIZE` (`15`), `MAX_SAVES` (`20`), `LEFT` (`3`), `TOP` (`1`), `OPTION_HIGH` (`2`), `OPTION_WIDTH` (`20`).
  - Global state: `_A[BOARD_SIZE][BOARD_SIZE]`, `_TURN`, `_COMMAND`, `_X`, `_Y`, `Score1`, `Score2`, `Step1`, `Step2`, `isLoadGame`, `GameMode` (`1` = 2 Players, `2` = Vs Bot), `BotMode` (`1` = Easy, `2` = Medium, `3` = Hard), `BestOfMode` (`0` = Free, `N > 0` = consecutive wins required to win match), `Streak1`, `Streak2`, `MatchDraws`, `Player1_avatar`, `Player2_avatar`, `MatchPlaytimeSec`, `LastMoveR`, `LastMoveC`, `Player1_name`, `Player2_name`, `FileName[MAX_SAVES][100]`, `Language` (`0` = Tiếng Việt, `1` = English), `MusicEnabled`, `MusicVolume`, `SelectedMusicIndex`, `SelectedFontIndex`, `SelectedThemeIndex`, `Stats`.
  - Core logic: `ResetGame`, `ResetData`, `CheckBoard`, `CheckTick`, `MakeRandomMove`, `CheckWin`, `GetWinningLine`, `WinTest`, `TestBoard`, `isfull`, `SaveData`, `LoadData`, `GetSavedFileList`, `GetSaveMetadata`, `DeleteSaveFile`, `SaveSettings`, `LoadSettings`, `LoadStats`, `SaveStats`, `ResetStats`, `RecordMatchResult`, `Bot`.
- `view.cpp`: Raylib rendering, Vietnamese pixel-glyph atlas synthesizer, multi-theme engine (12 built-in + `themes/` directory scan), dynamic font/music loading, themed X/O pieces & avatars, UI components, and audio streaming.
  - Lifecycle, Themes & Audio: `InitRaylibView`, `CloseRaylibView`, `ScanThemes`, `LoadSelectedTheme`, `GetCurrentThemeName`, `ScanFonts`, `LoadSelectedFont`, `ScanMusic`, `StartBackgroundMusic`, `StopBackgroundMusic`, `UpdateMusicLoop`, `SetMusicVol`, `ToggleMusic`.
  - Rendering & UI: `Tr(vi, en)`, `DrawTextU`, `MeasureTextU`, `DrawTextCentered`, `DrawFestiveBackground`, `DrawCard`, `DrawButton`, `DrawCrimsonButton`, `GetAvatarName`, `DrawAvatar`, `DrawPieceIcon`, `DrawBoardRaylib`, `DrawPlayerSideCard`.
- `control.cpp`: Raylib frame-driven state machine, menus, UTF-8 text input, mouse + keyboard handling, 30s turn timer, and game loops.
  - Screens: `SCR_MAIN_MENU`, `SCR_MODE_SELECT`, `SCR_NEW_GAME_SETUP`, `SCR_GAMEPLAY`, `SCR_LOAD_GAME`, `SCR_SETTINGS`, `SCR_STATS`, `SCR_HOW_TO_PLAY`, `SCR_ABOUT`.
- `themes/`: Directory scanned at startup for theme asset overrides (`00_doraemon`, `01_tet`..`12_retro`) and custom additional theme folders (`background.png`/`bg.png`/`bg_menu.png`/`bg_game.png`, `x.png`, `o.png`, `char1.png`..`char8.png`, `theme.txt`).
- `fonts/`: Directory scanned case-insensitively at startup for `.ttf` / `.otf` fonts (`Minecraft.ttf`, `upheavtt.ttf`, `VCR_OSD_MONO_1.001.ttf`, `04B_30__.TTF`).
- `music/`: Directory scanned at startup for `.wav` / `.mp3` / `.ogg` tracks (`battle_8bit.wav`, `chill_arcade.wav`, `tet_festive.wav`, plus `bgm.wav` in root).
- `settings.txt`: Persists `<Language> <MusicEnabled> <MusicVolume> <SelectedMusicIndex> <SelectedFontIndex> <SelectedThemeIndex>`.
- `stats.txt`: Persists cumulative match statistics.
- `run.exe`: Compiled Windows executable.

## Conventions & Guidelines for Agents
1. **No Header Files:** There are no `.h` files. Shared `#define` macros, `struct _POINT`, `extern` globals, and function prototypes are declared directly at the top of `main.cpp`, `model.cpp`, `view.cpp`, and `control.cpp`. If you change a constant, struct, global variable, or function signature, update its declarations in all files that reference it.
2. **Avoid `<windows.h>` in Raylib files:** `view.cpp` and `control.cpp` use `raylib.h`, which conflicts with `<windows.h>` symbol names (`CloseWindow`, `ShowCursor`, `Rectangle`, `DrawText`, `PlaySound`). Keep Windows-specific headers out of files that include `raylib.h`.
3. **Board Representation:** `_A[i][j].c` uses `0` for empty, `-1` for Player 1 (`_TURN == true`, `'X'`), and `1` for Player 2 / Bot (`_TURN == false`, `'O'`).
4. **Bilingual UTF-8 Strings:** Use `Tr("Tiếng Việt có dấu", "English")` from `view.cpp` for all user-facing UI text so both `Language == 0` and `Language == 1` stay consistent.
5. **Verification:** After any code change, run `g++ main.cpp model.cpp view.cpp control.cpp -o run.exe -lraylib -lopengl32 -lgdi32 -lwinmm` and confirm it compiles cleanly with exit code `0`.
