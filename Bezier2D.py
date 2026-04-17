import math
import numpy as np
import matplotlib.pyplot as plt

# Define control points
control_points = np.array([
    [-4, -4],
    [-2,  4],
    [ 2, -4],
    [ 4,  4]
])

def bezier_curve(points, num=100):
    n = len(points) - 1
    t = np.linspace(0, 1, num)
    curve = np.zeros((num, 2))

    for i in range(n + 1):
        binomial = math.comb(n, i)
        curve += binomial * ((1 - t) ** (n - i)).reshape(-1,1) \
                 * (t ** i).reshape(-1,1) * points[i]

    return curve

# Generate curve
curve = bezier_curve(control_points)

# Plot
plt.figure(figsize=(8,8))

# Grid and axes
plt.axhline(0)
plt.axvline(0)
plt.grid(True)

# Control polygon
plt.plot(control_points[:,0], control_points[:,1], 'ro--', label='Control Polygon')

# Bézier curve
plt.plot(curve[:,0], curve[:,1], 'k', linewidth=2, label='Bezier Curve')

plt.xlim(-5,5)
plt.ylim(-5,5)
plt.gca().set_aspect('equal', adjustable='box')

plt.title("2D Bézier Curve with Scale")
plt.legend()
plt.show()