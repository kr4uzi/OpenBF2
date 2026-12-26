"""Read-only, provisional Windows scratch targets from original-to-original evidence."""
from match.pe import PE
from . import retail
from .retail_event import require


def targets(config):
    """Key executable Windows ranges by unique Linux method ID, without scoring."""
    report = retail.discover(config)
    pe, digest = retail._original(config, retail.PROGRAM, PE)
    declarations = report['declarations']
    require(not report['summary']['conflicts'] and report['program'] == retail.PROGRAM
            and report['program_sha256'] == digest and report['linux_program'] == retail.LINUX
            and declarations['program'] == retail.LINUX and declarations['original'] == report['linux_sha256'],
            'inconsistent original discovery')
    result = {}
    for name, location in retail.ranges(report)['functions'].items():
        method = declarations['methods'][name]
        if method['state'] != 'unique' or method['kind'] != 'method' or len(method['candidates']) != 1:
            continue
        target, = method['candidates']
        sid = target['symbol']
        require(sid not in result and sid == report['methods'][name]['linux_symbol']
                and target['prototype'] == method['prototype'], 'conflicting Linux method identity')
        rva, size = location['rva'], location['size']
        code = pe.read_range(rva, size, executable=True)
        result[sid] = dict(name=name, rva=rva, size=size, code=code, header=method['header'],
                           prototype=target['prototype'])
    return result
