s---

# 🕒 Fliqlo - Flip Clock Screensaver  
A Fliqlo-style flip clock screensaver built with SDL2, featuring animated digit transitions and customizable settings.  
Perfect for Linux systems with Xscreensaver support.

---

## 📦 Project Structure  
```
fliqlo-fedora/
├── fliqlo.c          # Main source - flip clock with SDL2
├── Makefile          # Build system
├── fliqlo.desktop    # Xscreensaver desktop entry
├── install.sh        # One-shot installer (installs deps + builds)
├── uninstall.sh      # Uninstaller
```

---

## 🛠️ Installation  

### 1. Install Dependencies  
Run the following command to install required packages:  
```bash
sudo dnf install -y gcc make SDL2-devel SDL2_ttf-devel fonts-liberation
```

### 2. Build and Install  
Navigate to the project directory and build the screensaver:  
```bash
cd ~/Desktop/Code/Projects/test_opencode/fliqlo-fedora
make
sudo make install
```

> 📌 Alternatively, use the one-shot installer:  
> ```bash
# ./install.sh
```

---

## 📌 Features  
- Fliqlo-style flip animation on digit changes  
- Black background with large white monospace numerals  
- 12h/24h toggle (press `2` or use `-12/-24`)  
- Seconds display toggle (press `S` or use `-s`)  
- Fullscreen toggle (press `F` or use `-f`)  
- Xscreensaver integration via `-root` flag  
- AM/PM indicator in 12h mode  
- Rounded card panels with a center divider  

---

## 🖥️ Usage  
Run the screensaver with custom options:  
```bash
fliqlo                # Windowed, 24h, no seconds  
fliqlo -f             # Fullscreen  
fliqlo -f -12 -s      # Fullscreen, 12h, with seconds  
```

---

## 🖥️ Xscreensaver Setup  
1. Add the following line to the `programs:` section in `~/.xscreensaver`:  
   ```
   fliqlo -root \n\
   ```
2. Run `xscreensaver-demo` to select the screensaver from the list.

---

## 🧹 Uninstallation  
To remove the screensaver and dependencies:  
```bash
sudo ./uninstall.sh
```

---

## 📝 Notes  
- The `fonts-liberation` package provides the Liberation fonts used for the monospace numerals.  
- Ensure all dependencies are installed before building.  

---

## 📚 License  
This project is open-source and follows the [MIT License](LICENSE).  

---

