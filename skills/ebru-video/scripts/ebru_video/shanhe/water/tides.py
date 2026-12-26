import swell_field as layers
from swell_field import *

# Fixed world coordinates, including wake and the foreground outside the pigment.
y, x = np.mgrid[:352, :576].astype("f")
layers.X = -170 + 2.5 * x
layers.Y = -60 + 2.5 * y


def roll(q, v):
    return cv.remap(
        q,
        x - 0.4 * v[:, :, 0],
        y - 0.4 * v[:, :, 1],
        cv.INTER_LINEAR,
        borderMode=cv.BORDER_REFLECT,
    )


def waves():
    slow = np.zeros((*x.shape, 2), "f")
    current = slow.copy()
    travel = slow.copy()
    visc = slow.copy()
    for i in range(948):
        q = calc(i)
        h, nx, ny, _du, _dv, hf = cv.split(q)
        a = float(S(696, 744, i))
        vec = q[:, :, 3:5]
        shift = blur(vec, 1.23)
        short = shift - blur(shift, 6)
        gx, gy = grad(blur(h, 1.03) - blur(h, 4.6))
        v = np.dstack([-gy, gx])
        tide = (0.45 + 0.81 * a) * shift + (0.31 + 0.45 * a) * short + v * 0.84
        current = 0.67 * roll(current, tide * 0.2) + 0.33 * tide
        slow = 0.89 * roll(slow, current * 0.24) + 0.11 * blur(current, 0.9)
        slip = (current - slow) * 1.38 + 0.35 * v
        visc = (
            0.885 * roll(visc, current * 0.18)
            + 0.084 * slip
            - 0.025 * travel
            + 0.048 * cv.Laplacian(travel, -1)
        )
        travel = 0.991 * roll(travel, current * 0.18) + visc
        dye = 0.69 * current + 0.56 * slow + 0.32 * travel
        m = np.dstack([h, nx, ny, hf, dye, slip + 0.26 * travel]).astype("f")
        yield np.ascontiguousarray(m)
