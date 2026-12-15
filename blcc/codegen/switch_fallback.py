from __future__ import annotations

class _SwitchFallback(Exception):
    """internal signal: case markers nested under if/loop bodies
    (see _switch_marks) — constant dispatch falls back to the shipped
    chain; never escapes _stmt_switch."""
