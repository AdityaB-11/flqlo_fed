#!/bin/bash
#
# Fliqlo for Fedora - Installer
# Installs dependencies and builds the flip clock screensaver
#

set -e

RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
NC='\033[0m'

info()  { echo -e "${GREEN}[INFO]${NC} $*"; }
warn()  { echo -e "${YELLOW}[WARN]${NC} $*"; }
error() { echo -e "${RED}[ERROR]${NC} $*"; exit 1; }

# Check for root
check_root() {
    if [ "$EUID" -ne 0 ]; then
        error "Please run as root (sudo ./install.sh)"
    fi
}

# Detect package manager
detect_pkg() {
    if command -v dnf &>/dev/null; then
        PKG="dnf"
    elif command -v apt &>/dev/null; then
        PKG="apt"
    elif command -v pacman &>/dev/null; then
        PKG="pacman"
    else
        error "No supported package manager found (dnf, apt, pacman)"
    fi
    info "Using package manager: $PKG"
}

# Install dependencies
install_deps() {
    info "Installing build dependencies..."

    case "$PKG" in
        dnf)
            dnf install -y gcc make SDL2-devel SDL2_ttf-devel fonts-liberation
            ;;
        apt)
            apt update
            apt install -y build-essential libsdl2-dev libsdl2-ttf-dev fonts-liberation
            ;;
        pacman)
            pacman -S --noconfirm sdl2 sdl2_ttf gcc make ttf-liberation
            ;;
    esac

    info "Dependencies installed."
}

# Build
build() {
    info "Building fliqlo..."
    make clean
    make
    info "Build successful."
}

# Install
install_app() {
    info "Installing fliqlo..."
    make install
    info "Installation complete."
}

# Configure xscreensaver
configure_xscreensaver() {
    if [ -f "$HOME/.xscreensaver" ]; then
        if ! grep -q "fliqlo" "$HOME/.xscreensaver" 2>/dev/null; then
            warn "To add fliqlo to xscreensaver, add this line under 'programs:' in ~/.xscreensaver:"
            warn "    fliqlo -root \\\\n\\\\"
        else
            info "fliqlo already configured in ~/.xscreensaver"
        fi
    else
        warn "xscreensaver not configured. Install it with:"
        warn "    sudo $PKG install xscreensaver"
        warn "Then add fliqlo to ~/.xscreensaver"
    fi
}

main() {
    echo ""
    echo "========================================="
    echo "  Fliqlo for Fedora - Flip Clock Saver"
    echo "========================================="
    echo ""

    check_root
    detect_pkg
    install_deps
    build
    install_app
    configure_xscreensaver

    echo ""
    info "Done! You can run fliqlo directly or configure it as a screensaver."
    info "Run 'fliqlo --help' for usage options."
    echo ""
}

main "$@"
