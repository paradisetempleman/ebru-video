import cv2 as cv
import numpy as np
import orbit
import sea39
import wind37

cv.setNumThreads(3)


def S(a, b, x):
    u = np.clip((x - a) / (b - a), 0, 1)
    return u * u * (3 - 2 * u)


def blur(x, s):
    return cv.GaussianBlur(x, (0, 0), s)


def grad(a):
    return (cv.Sobel(a, -1, 1, 0) * 0.125, cv.Sobel(a, -1, 0, 1) * 0.125)


y, x = np.mgrid[:384, :272].astype("f")
X = 660 + x * 2
Y = -22 + y * 2


def rem(q, u, v):
    return cv.remap(
        q,
        (u % q.shape[1]).astype("f"),
        (v % q.shape[0]).astype("f"),
        cv.INTER_CUBIC,
        borderMode=cv.BORDER_WRAP,
    )


def bend(q, v):
    return cv.remap(
        q,
        x - 0.5 * v[:, :, 0],
        y - 0.5 * v[:, :, 1],
        cv.INTER_LINEAR,
        borderMode=cv.BORDER_REFLECT,
    )


def cap(a, k):
    return k * np.tanh(a / k)


def calc(i):
    f = i + 15 * S(681, 711, i)
    r = np.clip((i - 882) / 65, 0.0, 1.0)
    t = float((f - 18 * r * r * (2 - r)) / 24.0)
    beta = S(696, 744, i)
    if beta < 1:
        orbit.update(t)
        z, dx, dy, rough = cv.split(rem(orbit.data, 0.5 * X + 40, 0.5 * Y + 30))
        h, nx, ny, p = cv.split(
            rem(sea39.frame(t), 0.5 * (X + 1.7 * z) + 2817, 0.5 * (Y + 0.47 * z) + 2033)
        )
        delta = blur(rough, 0.81)
        tx, ty = grad(0.5 * z + 0.85 * delta)
        a = np.dstack(
            [
                0.84 * z + 0.24 * h + 0.54 * delta,
                0.57 * tx + 0.91 * nx,
                0.57 * ty + 0.92 * ny,
                dx,
                dy,
                p,
            ]
        )
    else:
        a = 0
    if beta > 0:
        A, B = wind37.frame(t)
        h, nx, ny = cv.split(rem(A, 0.66 * X + 2255, 0.83 * Y + 2286))
        u, v = cv.split(rem(wind37.current(t), 0.66 * X + 2255, 0.83 * Y + 2286))
        _q, s, hf = cv.split(
            rem(B, 1.721 * X + 0.206 * Y + 4335, 2.089 * Y - 0.243 * X + 4129)
        )
        a = (1 - beta) * a + beta * np.dstack(
            [h, 0.69 * nx + 0.32 * s, 0.85 * ny + 0.41 * hf, u * 2, v * 2, hf]
        )
    return a.astype("f")
