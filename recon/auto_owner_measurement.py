"""Private analysis for independent owner comparisons of a single original."""
from match.measurement import Measurement as _Measurement


class Measurement(_Measurement):
    """Reuse the matcher's layout and runtime identity only within one batch."""

    def provider(self, obj):
        # The matcher caches the startup proof by object identity. The caller
        # reads the actual file on each comparison, even for an unchanged path.
        if getattr(self, '_provider', None) is None or self._provider.data != obj.data:
            self._provider = obj
        return self._provider
