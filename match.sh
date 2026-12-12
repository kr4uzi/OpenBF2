#!/bin/sh
# Keep the configuration rooted at the checkout when invoked from another folder.
match_root=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd) || exit 2
cd "$match_root" || exit 2
exec python3 -c 'import sys; sys.version_info >= (3, 11) or (print("match: Python 3.11 or newer is required", file=sys.stderr), sys.exit(2)); from match.__main__ import main; sys.exit(main())' "$@"
