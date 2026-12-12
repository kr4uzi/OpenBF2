"""One isolated executor invocation. Input and output use a single JSON object."""
import json
import sys
from .executors import execute


def main():
    try:
        request = json.load(sys.stdin)
        from .lifetime import watch
        watch(request['lifetime_fd'])
        result = execute(request['executor'], request['job'], test_mode=request['test_mode'], settings=request['settings'])
        if not isinstance(result, dict) or type(result.get('ok')) is not bool:
            raise ValueError('executor result must contain boolean ok')
        if 'reason' in result and not isinstance(result['reason'], str):
            raise ValueError('executor result reason must be a string')
        if 'cost' in result and not isinstance(result['cost'], dict):
            raise ValueError('executor result cost must be an object')
        json.dump(result, sys.stdout, sort_keys=True, allow_nan=False)
        sys.stdout.write('\n')
        return 0
    except Exception as error:
        print(f'executor: {type(error).__name__}: {error}', file=sys.stderr)
        return 1


if __name__ == '__main__':
    sys.exit(main())
