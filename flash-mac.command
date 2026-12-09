#!/bin/zsh
cd -- "$(dirname -- "$0")" || exit 1
if ! command -v python3 >/dev/null 2>&1; then
  print 'Python 3 is required. Install it from python.org, then reopen this file.'
  read '?Press Enter to close. '
  exit 1
fi
if [[ ! -x .flash-env/bin/python ]]; then
  python3 -m venv .flash-env || exit 1
fi
if ! .flash-env/bin/python -c 'import esptool, serial' >/dev/null 2>&1; then
  .flash-env/bin/python -m pip install 'esptool==4.9.0' || exit 1
fi
.flash-env/bin/python tools/flash.py
read '?Press Enter to close. '
