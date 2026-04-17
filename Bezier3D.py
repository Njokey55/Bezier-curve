import math
import numpy as np
import matplotlib.pyplot as plt
from mpl_toolkits.mplot3d import Axes3D

# Define 3D control points
control_points = np.array([
    [-4, -4, -2],
    [-2,  4,  2],
    [ 2, -4, -2],
    [ 4,  4,  2]
])

def bezier_curve_3d(points, num=100):
    n = len(points) - 1
    t = np.linspace(0, 1, num)
    curve = np.zeros((num, 3))

    for i in range(n + 1):
        binomial = math.comb(n, i)
        curve += binomial * ((1 - t) ** (n - i)).reshape(-1,1) \
                 * (t ** i).reshape(-1,1) * points[i]

    return curve

curve = bezier_curve_3d(control_points)

fig = plt.figure(figsize=(10,8))
ax = fig.add_subplot(111, projection='3d')

# Draw reference planes
plane_range = np.linspace(-5,5,10)
X, Y = np.meshgrid(plane_range, plane_range)

# XY plane
ax.plot_surface(X, Y, np.zeros_like(X), alpha=0.1)

# XZ plane
ax.plot_surface(X, np.zeros_like(X), Y, alpha=0.1)

# YZ plane
ax.plot_surface(np.zeros_like(X), X, Y, alpha=0.1)

# Control polygon
ax.plot(control_points[:,0], control_points[:,1], control_points[:,2],
        'ro--', label='Control Polygon')

# Bézier curve
ax.plot(curve[:,0], curve[:,1], curve[:,2],
        'k', linewidth=3, label='Bezier Curve')

# Axes limits
ax.set_xlim(-5,5)
ax.set_ylim(-5,5)
ax.set_zlim(-5,5)

ax.set_title("3D Bézier Curve with Reference Planes")
ax.legend()

plt.show()