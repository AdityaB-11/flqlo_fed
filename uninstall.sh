#!/bin/bash
#
# Fliqlo for Fedora - Uninstaller
#

set -e

RED='\033[0;31m'
GREEN='\033[0;32m'
NC='\033[0m'

info()  { echo -e "${GREEN}[INFO]${NC} $*"; }
error() { echo -e "${RED}[ERROR]${NC} $*"; exit 1; }

if [ "$EUID" -ne 0 ]; then
    error "Please run as root (sudo ./uninstall.sh)"
fi

info "Uninstalling fliqlo..."
make uninstall
info "Fliqlo uninstalled."
echo ""
info "To remove from xscreensaver, delete the 'fliqlo' line from ~/.xscreensaver"
