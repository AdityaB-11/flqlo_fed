sudo dnf install -y gcc make SDL2-devel SDL2_ttf-devel fonts-liberation
Once installed, run this to build and install the screensaver:
cd ~/Desktop/Code/Projects/test_opencode/fliqlo-fedora
make
sudo make install
Here's what the project contains:
fliqlo-fedora/
  fliqlo.c          # Main source - flip clock with SDL2
  Makefile           # Build system
  fliqlo.desktop     # Xscreensaver desktop entry
  install.sh         # One-shot installer (installs deps + builds)
  uninstall.sh       # Uninstaller
Features:
- Fliqlo-style flip animation on digit changes
- Black background, large white monospace numerals
- 12h/24h toggle (press 2 or use -12/-24)
- Seconds display toggle (press S or use -s)
- Fullscreen toggle (press F or use -f)
- Xscreensaver integration via -root flag
- AM/PM indicator in 12h mode
- Rounded card panels with center divider
Usage:
fliqlo                # Windowed, 24h, no seconds
fliqlo -f             # Fullscreen
fliqlo -f -12 -s      # Fullscreen, 12h, with seconds
Xscreensaver setup: After installing, add this line to the programs: section in ~/.xscreensaver:
fliqlo -root \n\
Then run xscreensaver-demo to select it.
