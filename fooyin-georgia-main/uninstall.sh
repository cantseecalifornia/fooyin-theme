#!/usr/bin/env bash
# Removes fooyin-georgia (plugin, fonts, background service). Add --purge to also remove caches and the layout.
exec "$(dirname "$0")/install.sh" --uninstall "$@"
