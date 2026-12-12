#!/bin/sh
# Keep the configuration rooted at the checkout when invoked from another folder.
recon_root=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd) || exit 2
cd "$recon_root" || exit 2
exec python3 -m recon "$@"
