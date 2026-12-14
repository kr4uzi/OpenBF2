"""Opt-in bounded measurements using two offline commands and actual Linux kits."""
import argparse
import json
from pathlib import Path
import shutil
import sys
import time
from unittest.mock import patch

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT))
from recon import chat, journal, loop
from recon.config import Config, ReconError
from recon.lifetime import CommandInterrupted, command_signals
from recon.util import atomic_json, digest

FIXTURES = ROOT/'tests/fixtures/pilot'


def prepare():
    config = Config(ROOT)
    name = 'bf2-linux-ia32'
    target = ROOT/'targets'/name
    spec = json.loads((target/'pilot.json').read_bytes())
    original = config.original(name)
    if not (target/'disasm.json').is_file():
        raise ReconError('first run recon disasm '+name)
    config.root = ROOT/'cache/pilot'/digest(spec)
    config.data['originals']['linux_ia32'] = str(original.parent)
    config.data['tiers'] = dict(small=dict(models=['offline-chat'], attempts=2, batch=1, max_code_bytes=128),
                                large=dict(models=['offline-agent'], attempts=2, batch=1))
    config.data['models'] = {}
    config.local['models'] = {}
    for mode in ('chat', 'agent'):
        entry = 'offline-'+mode
        local = dict(model=entry, effort='fixture')
        config.local['models'][entry] = local
        model = dict(local, argv=[sys.executable, str(FIXTURES/'submit.py'), mode, '{model}'],
                     enabled=True, time_limit=240, efforts=['fixture'], kind='command')
        if mode == 'chat':
            model.update(kind='chat', transport='command', stdin=True, answer='stdout')
        config.data['models'][entry] = model
    root = config.root
    for directory in ('toolchains', 'cache/disasm'):
        path = root/directory
        path.parent.mkdir(parents=True, exist_ok=True)
        if not path.exists():
            path.symlink_to(ROOT/directory, target_is_directory=True)
    (root/'src').mkdir(exist_ok=True)
    desc = dict(version=1, units={}, defaults={}, option_sets={})
    for row in spec['tasks']:
        file = row['file']
        shutil.copyfile(FIXTURES/file, root/'src'/file)
        desc['units'][row['unit']] = dict(kind='source', source='src/'+file, name=file,
                                          bodies={row['symbol']:'target'})
    atomic_json(root/'profile.json', spec['profile'])
    atomic_json(root/'targets'/name/'build.json', desc)
    shutil.copyfile(target/'disasm.json', root/'targets'/name/'disasm.json')
    return config, spec['tasks']


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--stop-after-answer', action='store_true')
    args = parser.parse_args()
    config, tasks = prepare()
    with journal.run_lock(config.root), command_signals():
        for row in tasks:
            started = time.monotonic()
            # Escaping is for the adapter's existing argv format-map syntax.
            for model in config.data['models'].values():
                model['argv'][-1] = json.dumps(row['candidates']).replace('{', '{{').replace('}', '}}')
            config.validate()
            task = dict(profile='profile.json', experiment='1', unit=row['unit'], symbol=row['symbol'],
                        declarations=(FIXTURES/row['file']).read_text())
            if args.stop_after_answer:
                with patch.object(chat, 'parse', side_effect=CommandInterrupted):
                    try:
                        loop.solve(config, task, pilot=True, both=True)
                    except CommandInterrupted:
                        print('Stopped after saving the offline answer, before parsing. Resume without the switch.')
                        return 130
                raise ReconError('interruption check requires a fresh pilot')
            result = loop.solve(config, task, pilot=True, both=True)
            print(json.dumps(dict(result, elapsed=round(time.monotonic()-started, 3)), indent=2), flush=True)
    return 0


if __name__ == '__main__':
    try:
        sys.exit(main())
    except (ReconError, OSError, ValueError) as error:
        sys.exit(str(error))
