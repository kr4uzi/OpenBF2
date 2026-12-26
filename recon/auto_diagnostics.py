"""Stage evidence-backed diagnostic edits before the joint object comparison."""
from . import auto_assert_lines, auto_camera_diagnostic


def refresh(config, baseline, files, desc):
    """Only revisit mapped, unchanged sources. The joint replay requires identical old objects."""
    if not hasattr(config, 'original_folder'):
        return files
    paths = {r.get('source') for r in desc.get('units', {}).values() if r.get('kind') == 'source'}
    candidates = {p: files[p] for p in paths if p in files and files[p] == baseline.get(p)}
    edits = auto_assert_lines.edits(config, candidates)
    path = auto_camera_diagnostic.PATH
    if path in candidates:
        updated = auto_camera_diagnostic.replace(config, candidates[path])
        if updated != candidates[path]:
            edits[path] = updated
    from . import auto_similarity_notes
    return auto_similarity_notes.stage(config, files | edits if edits else files, desc)
