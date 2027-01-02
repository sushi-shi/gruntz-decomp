"""gruntz.core.score - how a score is percent."""

from __future__ import annotations

from decimal import ROUND_FLOOR, Decimal


def percent(value: float, places: int = 2) -> str:
    """A percentage for a reader, rounded down below 100: one that is not
    exact never reads as 100. A file that a program reads keeps its number."""
    if not value < 100.0:                  # 100, and what is no number
        return f"{value:.{places}f}"
    # repr gives the decimals that the report or the ledger has; the binary
    # number may be a little less.
    return str(Decimal(repr(float(value))).quantize(Decimal(1).scaleb(-places), ROUND_FLOOR))
