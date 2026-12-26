"""One original-image analysis per caller during a bounded comparison batch."""
from contextlib import contextmanager
from contextvars import ContextVar
from hashlib import sha256
from pathlib import Path
from threading import get_ident

from match import ELF
from .util import file_hash


_active = ContextVar('automatic_original_analysis', default=None)


@contextmanager
def batch():
    """Never share a mutable runtime cache with another worker or a subsequent pass."""
    token = _active.set((get_ident(), {}))
    try:
        yield
    finally:
        _active.reset(token)


def original_hash(path):
    """Reopen the original for every queue and compare all bytes before reusing its digest."""
    active = _active.get()
    path = Path(path)
    if active is None or active[0] != get_ident() or path.stat().st_size > 32 << 20:
        return file_hash(path)
    data = path.read_bytes()
    cache = active[1]
    previous = cache.get('queue_original')
    if previous is not None and previous[0] == data:
        return previous[1]
    result = sha256(data).hexdigest()
    cache['queue_original'] = data, result
    return result


def _image_cache(image):
    active = _active.get()
    if active is None or active[0] != get_ident() or not isinstance(image, ELF):
        return None

    # Replacing an ELF instance invalidates the indexes even for identical bytes.
    # Hold at most one original per batch. Do not retain candidate reports.
    cache = active[1]
    if cache.get('image') is not image or cache.get('data') is not image.data:
        cache.clear()
        cache.update(image=image, data=image.data)
    return cache


def for_image(image):
    cache = _image_cache(image)
    if cache is None:
        return None
    if 'analysis' not in cache:
        from .auto_owner_measurement import Measurement
        cache['analysis'] = Measurement(image)
    return cache['analysis']


def declaration_index(image):
    """Share the original symbol lookup only. Each caller still describes its own table."""
    from . import type_evidence
    cache = _image_cache(image)
    if cache is None or not isinstance(image.data, bytes):
        return type_evidence.TypeEvidence(image)
    if 'declarations' not in cache:
        cache['declarations'] = type_evidence.TypeEvidence(image)
    return cache['declarations']
