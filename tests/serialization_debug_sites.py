"""Check editor diagnostics independently of serialization candidates and scoring."""
import argparse
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))

from recon.serialization_debug_sites import collect
from recon.config import Config, ReconError
from recon.util import dumps


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--installer', type=Path, required=True)
    args = parser.parse_args()
    try:
        print(dumps(collect(Config(Path(__file__).resolve().parents[1]), args.installer)), end='')
    except (OSError, ValueError, ReconError, KeyError, IndexError) as error:
        parser.error(str(error))
