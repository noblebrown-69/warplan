WarPlan

Native GTK bullet-journal app for Linux (Ubuntu/Mint).

One binary + ./Docs/ folder — Dropbox-ready, human-readable, no database.

Features:
- Enter = new bullet line (• )
- Tab = indent (nested sub-bullet)
- Edit menu → Indent / Outdent (reliable fallback)
- File menu → Save / Save As / Open / Quit
- Auto-saves to ./Docs/WarPlan_YYYY-MM-DD.html on close
- Same flat-HTML format as Shoin/Monastery

Build & Run:
  ./build_and_run.sh

One-time setup:
  sudo apt install libgtk-3-dev -y

Built with pure C++17/20 + GTK3. Zero extra dependencies.
