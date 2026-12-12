#!/bin/sh
# Keep the configuration rooted at the checkout when invoked from another folder.
recon_root=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd) || exit 2
cd "$recon_root" || exit 2
exec python3 -c 'import sys; sys.version_info >= (3, 11) or (print("recon: Python 3.11 or newer is required", file=sys.stderr), sys.exit(2)); from recon.__main__ import main; sys.exit(main())' "$@"
