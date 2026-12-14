"""Compile two synthetic callers to illustrate a limit of instruction matching."""
from pathlib import Path
from types import SimpleNamespace

import prepare_abi as abi
from match import ELF
from recon import build, calibration, profiles
from recon.config import Config
from recon.util import dumps

TYPED = '''class Reader {
public:
    virtual void reset() = 0;
    virtual int size() const = 0;
};
int length(const Reader* r) { return r->size(); }
'''

# Illustration only. The manual access assumes a particular layout and ABI.
RAW = '''class Reader;
int length(const Reader* r) {
    typedef int (*Size)(const Reader*);
    const void* p = r;
    return (*static_cast<Size* const*>(p))[1](r);
}
'''


def compile_caller(config, doc, text):
    with calibration.workspace(config) as tmp:
        root, work = Path(tmp)/'tree', Path(tmp)/'obj'
        root.mkdir()
        work.mkdir()
        (root/'dispatch.cpp').write_text(text)
        command = ['g++-3.3', *doc['options'], *('-D'+m for m in doc['macros']),
                   '-c', '/checkout/dispatch.cpp', '-o', 'unit.o']
        result = build.compile_step(SimpleNamespace(kit_config=config, root=root), doc['kit'], command, work)
        if result.returncode:
            raise ValueError('example compilation failed '+str(result.stdout)+str(result.stderr))
        obj = ELF.read(work/'unit.o')
        fn, = [s for s in obj.symtab if s.kind == 2 and s.section]
        code = obj.bytes(fn.section, fn.value, fn.size)
        fields = [r for r in obj.relocations.get(fn.section, []) if fn.value <= r.offset < fn.value+fn.size]
        if not code or fields:
            raise ValueError('expected one nonempty caller with no relocations')
        return dict(name=fn.name, size=fn.size, code=code.hex(), relocations=len(fields))


def main():
    config = Config(abi.ROOT)
    doc, _ = profiles.component(config, dict(path='cache/dice-abi-ordered.json',
                                            sha256=abi.PINS['dice-abi-ordered']))
    typed = compile_caller(config, doc, TYPED)
    raw = compile_caller(config, doc, RAW)
    print(dumps(dict(typed=typed, raw=raw, same_caller=typed == raw)), end='')


if __name__ == '__main__':
    main()
