"""
bezier_clip.py
Clips a cubic Bézier curve against an axis-aligned rectangle
using recursive subdivision (De Casteljau's algorithm),then visualises the result with matplotlib.
"""

import matplotlib.pyplot as plt
import matplotlib.patches as patches
import numpy as np

#  1. Core math 
def de_casteljau(points: list[tuple], t: float) -> list[list[tuple]]:
    """
    Evaluate a Bézier curve at parameter t using De Casteljau's algorithm.
    Returns all intermediate point arrays (useful for subdivision).

    points : list of (x, y) control points  [P0, P1, P2, P3]
    t      : parameter in [0, 1]
    """
    levels = [points]
    current = points
    while len(current) > 1:
        current = [
            ((1 - t) * current[i][0] + t * current[i + 1][0],
             (1 - t) * current[i][1] + t * current[i + 1][1])
            for i in range(len(current) - 1)
        ]
        levels.append(current)
    return levels


def subdivide(points: list[tuple], t: float = 0.5):
    """
    Split a cubic Bézier into two sub-curves at parameter t.
    Returns (left_curve, right_curve), each a list of 4 control points.
    """
    levels = de_casteljau(points, t)
    # Left  curve: first point of each level
    left  = [levels[i][0]  for i in range(len(levels))]
    # Right curve: last  point of each level (reversed for correct winding)
    right = [levels[i][-1] for i in range(len(levels) - 1, -1, -1)]
    return left, right

# 2. Bounding-box helpers 
def bounding_box(points: list[tuple]) -> tuple:
    """Return (xmin, xmax, ymin, ymax) of a set of control points."""
    xs = [p[0] for p in points]
    ys = [p[1] for p in points]
    return min(xs), max(xs), min(ys), max(ys)


def is_outside_rect(points, xmin, xmax, ymin, ymax) -> bool:
    """True if the convex hull of control points is entirely outside the rect."""
    bx0, bx1, by0, by1 = bounding_box(points)
    return bx1 < xmin or bx0 > xmax or by1 < ymin or by0 > ymax


def is_inside_rect(points, xmin, xmax, ymin, ymax) -> bool:
    """True if ALL control points lie inside the rect (conservative test)."""
    return all(xmin <= p[0] <= xmax and ymin <= p[1] <= ymax for p in points)


# 3. Recursive clipper 

def clip_bezier(points: list[tuple],
                xmin: float, xmax: float,
                ymin: float, ymax: float,
                depth: int = 0,
                max_depth: int = 12) -> list[list[tuple]]:
    """
    Recursively clip a cubic Bézier against an axis-aligned rectangle.

    Strategy (Bézier clipping via subdivision):
      1. If the curve's bounding box is entirely OUTSIDE → discard.
      2. If all control points are INSIDE  → keep the whole segment.
      3. Otherwise → subdivide at t=0.5 and recurse on both halves.
      4. Stop recursing after max_depth levels (flat enough to treat as a line).

    Returns a list of curve segments (each = 4 control points) that lie inside.
    """
    # Base cases
    if is_outside_rect(points, xmin, xmax, ymin, ymax):
        return []                          # entirely outside → discard

    if is_inside_rect(points, xmin, xmax, ymin, ymax):
        return [points]                    # entirely inside  → keep

    if depth >= max_depth:
        # Flat enough: keep only if midpoint is inside
        mid = points[len(points) // 2]
        if xmin <= mid[0] <= xmax and ymin <= mid[1] <= ymax:
            return [points]
        return []

    #  Subdivide and recurse
    left, right = subdivide(points)
    return (clip_bezier(left,  xmin, xmax, ymin, ymax, depth + 1, max_depth) +
            clip_bezier(right, xmin, xmax, ymin, ymax, depth + 1, max_depth))


# 4. Sampling a segment for drawing 

def sample_bezier(points: list[tuple], n: int = 80):
    """Sample n+1 points along a Bézier for plotting."""
    xs, ys = [], []
    for i in range(n + 1):
        t = i / n
        levels = de_casteljau(points, t)
        px, py = levels[-1][0]
        xs.append(px)
        ys.append(py)
    return xs, ys


#  5. Demo 

def main():
    # Define a cubic Bézier that crosses the clipping rectangle 
    control_points = [(-1.5, 0.5), (0.5, 3.5), (3.5, -1.5), (5.0, 2.0)]

    # Clipping rectangle 
    rect = dict(xmin=0.0, xmax=3.0, ymin=0.0, ymax=2.5)

    # Run clipping 

    clipped_segments = clip_bezier(control_points, **rect)

    # Plot 
    fig, axes = plt.subplots(1, 2, figsize=(13, 5))
    fig.patch.set_facecolor("#0d0d0d")
    for ax in axes:
        ax.set_facecolor("#1a1a2e")
        ax.set_xlim(-2, 5.5)
        ax.set_ylim(-2, 4)
        ax.set_aspect("equal")
        ax.tick_params(colors="#888")
        ax.spines[:].set_color("#333")
        for spine in ax.spines.values():
            spine.set_edgecolor("#333")

        # Draw clipping rectangle
        r = patches.Rectangle(
            (rect["xmin"], rect["ymin"]),
            rect["xmax"] - rect["xmin"],
            rect["ymax"] - rect["ymin"],
            linewidth=2, edgecolor="#e0c060", facecolor="#e0c02012",
            linestyle="--", zorder=2
        )
        ax.add_patch(r)
        ax.text(rect["xmin"] + 0.05, rect["ymax"] + 0.1,
                "Clipping Rectangle", color="#e0c060", fontsize=8)

    # Left panel: original curve + control polygon
    ax0 = axes[0]
    ax0.set_title("Original Bézier Curve", color="white", fontsize=12)
    xs, ys = sample_bezier(control_points)
    ax0.plot(xs, ys, color="#4fc3f7", lw=2.5, label="Bézier curve", zorder=3)
    cpx = [p[0] for p in control_points]
    cpy = [p[1] for p in control_points]
    ax0.plot(cpx, cpy, "o--", color="#ff7043", lw=1,
             markersize=7, label="Control polygon", zorder=4)
    for i, (px, py) in enumerate(control_points):
        ax0.text(px + 0.08, py + 0.08, f"P{i}", color="#ff7043", fontsize=9)
    ax0.legend(facecolor="#111", edgecolor="#555", labelcolor="white", fontsize=8)

    # Right panel: clipped segments only
    ax1 = axes[1]
    ax1.set_title("After Clipping (visible segments only)", color="white", fontsize=12)

    # Draw full curve faded for reference
    ax1.plot(xs, ys, color="#4fc3f7", lw=1.5, alpha=0.2, zorder=2)

    if clipped_segments:
        for seg in clipped_segments:
            sxs, sys = sample_bezier(seg)
            ax1.plot(sxs, sys, color="#a5d6a7", lw=3, zorder=4)
        ax1.plot([], [], color="#a5d6a7", lw=3, label=f"{len(clipped_segments)} clipped segment(s)")
    else:
        ax1.text(0.5, 0.5, "Nothing inside rect", transform=ax1.transAxes,
                 color="white", ha="center")

    ax1.legend(facecolor="#111", edgecolor="#555", labelcolor="white", fontsize=8)

    plt.tight_layout()
    plt.show()
    print(f"\nDone. {len(clipped_segments)} segment(s) retained after clipping.")


if __name__ == "__main__":
    main()