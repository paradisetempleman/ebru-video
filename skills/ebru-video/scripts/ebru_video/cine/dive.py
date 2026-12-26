import ctypes as ct
from math import sin

import cv2 as cv
import numpy as np

from . import microbubble, swell
from .compiler import load

lib = load("undersea")
lib.sky.argtypes = [ct.c_void_p, ct.c_int, ct.c_int, ct.c_void_p, ct.c_float]
lib.volume.argtypes = [ct.c_void_p]
lib.volume.restype = lib.sky.restype = None
lib.strata23.restype = ct.c_void_p
bins = np.ctypeslib.as_array(
    ct.cast(lib.strata23(), ct.POINTER(ct.c_float)), shape=(4, 1080, 1920, 2)
)
rng = np.random.default_rng(326)
noise = rng.standard_normal((512, 512), dtype="f")
particles = rng.uniform(0, 1, (430, 8))


def S(a, b, x):
    v = (
        float(np.clip((x - a) / (b - a), 0, 1))
        if np.isscalar(x)
        else np.clip((x - a) / (b - a), 0, 1)
    )
    return v * v * (3 - 2 * v)


def bubble(b, x, y, r, amp, defocus=0.0):
    h, w = b.shape[:2]
    P = round(r + max(3, defocus * 3))
    i, j = max(0, int(x) - P), max(0, int(y) - P)
    u, v = min(w, int(x) + P + 1), min(h, int(y) + P + 1)
    if i >= u or j >= v:
        return
    q = b[j:v, i:u]
    if r < 1.64:
        q += (
            np.exp(
                -(
                    (np.arange(j, v)[:, None] - y) ** 2
                    + (np.arange(i, u)[None, :] - x) ** 2
                )
                / 1.43
            )[:, :, None]
            * np.float32([112, 133, 121])
            * amp
        )
        return
    X = (np.arange(i, u, dtype="f")[None, :] - x) / r
    Y = (np.arange(j, v, dtype="f")[:, None] - y) / r
    R = np.hypot(X, Y)
    fade = S(1 + 0.9 / r, 1 - 0.7 / r, R)
    val = (
        np.exp(-(((R - 0.86) * 11) ** 2)) * (0.42 + 0.21 * Y)
        + 1.28 * np.exp(-((X + 0.44) ** 2 + (Y + 0.63) ** 2) * 28)
        + 0.57 * np.exp(-((X - 0.37) ** 2 + (Y - 0.72) ** 2) * 15)
    )
    val = (
        val
        - 0.58 * np.exp(-(((R - 0.996) * 19) ** 2))
        - 0.14 * np.exp(-(((Y + 0.27) * 5) ** 2))
    )
    delta = val[:, :, None] * np.float32([166, 201, 222]) * fade[:, :, None] * amp
    if defocus > 0.35:
        delta = cv.GaussianBlur(delta, (0, 0), defocus)
    if r > 3 and defocus < 1.7:
        # Refract the background visible through the bubble, including its rim.
        yy, xx = np.indices(q.shape[:2], dtype="f")
        bend = 0.165 * np.minimum(1, R**2) * np.exp(-(((R - 0.73) / 0.39) ** 2))
        q[:] = cv.remap(
            q,
            (xx + X * bend * r).astype("f"),
            (yy + Y * bend * r).astype("f"),
            cv.INTER_LINEAR,
            borderMode=cv.BORDER_REFLECT,
        )
    q += delta


def underwater(t, dye_rgb=None, density=1.0, bubbles=1.0):
    sky4 = np.empty((2160, 3840, 3), np.uint8)
    vol = np.empty((1080, 1920, 3), np.float32)
    lib.sky(sky4.ctypes.data, 3840, 2160, noise.ctypes.data, t)
    lib.volume(vol.ctypes.data)
    base = cv.resize(sky4, (1920, 1080), interpolation=cv.INTER_AREA)
    b = base.astype("f")
    fine = cv.GaussianBlur(vol, (0, 0), 1.61)
    smooth = cv.GaussianBlur(vol, (0, 0), 5.17)
    np.clip(fine[:, :, 1] / (fine[:, :, 0] + 1e-5), 0, 1)
    den = fine[:, :, 0] * 0.58 + smooth[:, :, 0] * 0.42
    opacity = 1 - np.exp(-den * 3.91)
    rim = np.clip(den / (smooth[:, :, 0] + 0.045) - 0.9, 0, 1)
    # Integrate upstream extinction along the direction of the incident light.
    # The receiver moves with the actual suspended parcel density.
    small = cv.resize(den, (320, 180), interpolation=cv.INTER_AREA)
    depth = np.zeros_like(small)
    for dx, dy, blur, w in (
        (2, 4, 2.7, 0.34),
        (6, 12, 4.2, 0.28),
        (12, 25, 7.5, 0.24),
        (21, 44, 11, 0.14),
    ):
        depth[dy:, dx:] += w * cv.GaussianBlur(small, (0, 0), blur)[:-dy, :-dx]
    shade = 1 - np.exp(
        -cv.resize(depth, (1920, 1080), interpolation=cv.INTER_CUBIC) * 2.65
    )
    b *= 1 - shade[:, :, None] * np.float32([0.086, 0.122, 0.061])
    # Far to near, keep the light captured at each suspended parcel.
    optical = np.float32([5.1, 3.36, 2.19])
    slope = cv.GaussianBlur(den, (0, 0), 7.45)
    gx = cv.Sobel(slope, cv.CV_32F, 1, 0)
    gy = cv.Sobel(slope, cv.CV_32F, 0, 1)
    soft = np.clip(0.39 * gx + 0.71 * gy, -0.6, 0.8)
    # The weaker refractive bend through dilute ink is spatially continuous.
    j, i = np.indices(den.shape, dtype="f")
    b = cv.remap(
        b,
        i - 2.22 * np.tanh(2.1 * gx),
        j - 2.61 * np.tanh(2.1 * gy),
        cv.INTER_LINEAR,
        borderMode=cv.BORDER_REFLECT,
    )
    for k in [3, 2, 1, 0]:
        layer = cv.GaussianBlur(bins[k], (0, 0), (1.98, 1.24, 1.58, 3.04)[k])
        layer = layer * 0.795 + cv.GaussianBlur(layer, (0, 0), 4.16) * 0.205
        amt = layer[:, :, 0]
        # A front cloud refracts deeper dye. The ray bend depends on optical
        # thickness of this particular layer instead of a single screen warp.
        if k < 3:
            lens = cv.GaussianBlur(amt, (0, 0), 4.85 + k * 0.99)
            px = cv.Sobel(lens, cv.CV_32F, 1, 0)
            py = cv.Sobel(lens, cv.CV_32F, 0, 1)
            b = cv.remap(
                b,
                i - (3.48 - 0.66 * k) * np.tanh(2.36 * px),
                j - (4.23 - 0.54 * k) * np.tanh(2.61 * py),
                cv.INTER_LINEAR,
                borderMode=cv.BORDER_REFLECT,
            )

        light = np.clip(layer[:, :, 1] / (amt + 0.00002), 0, 1)
        hue = np.clip(
            light * (1.015 - 0.063 * shade)
            + 0.16 * rim
            + 0.058 * (1 - shade)
            + 0.21 * soft,
            0,
            1,
        )
        dye = (
            np.float32([1, 13, 45])
            + hue[:, :, None] ** 2 * np.float32([41, 166, 196])
            + np.exp(-den[:, :, None] * 3.36) * np.float32([5, 77, 119])
        )
        dye += np.float32([6, 13, 12]) * (k * 0.225)
        if dye_rgb is not None:
            dye = (
                np.float32(dye_rgb)[None, None, :] * (0.43 + 0.64 * hue[:, :, None])
                + np.float32([48, 62, 63]) * hue[:, :, None] ** 3
            )
        extinction = np.exp(-amt[:, :, None] * optical * density)
        # Optical energy passes through the dilute edge before it reaches
        # the denser lobe. Mix transmittance at approximately linear exposure.
        composite = b * extinction + dye * (1 - extinction)
        scatter = np.sqrt(
            np.maximum(0, (b * b * extinction + dye * dye * (1 - extinction)))
        )
        b = composite + (scatter - composite) * 0.61
    response = (1 - np.exp(-1.98 * np.maximum(0, soft))) * (1 - 0.85 * shade) * opacity
    b += np.float32([94, 128, 119]) * response[:, :, None]
    # Local contrast is limited by optical depth. Leave the clear water alone.
    glint = np.clip(fine[:, :, 0] - smooth[:, :, 0], 0, 0.34) * (1 - 0.61 * shade)
    b += np.float32([35, 65, 74]) * glint[:, :, None]
    # A grazing mineral highlight is confined to the outer, light-facing film.
    film = np.clip(fine[:, :, 2] / (0.005 + fine[:, :, 0]), 0, 1)
    gloss = np.maximum(0, soft) * film * np.exp(-2.26 * den) * (1 - 0.65 * shade)
    b += np.float32([120, 156, 135]) * gloss[:, :, None]
    # Ray integration on the full camera sensor. The finite volume is
    # solved on a 1920-wide density grid; high-angle glints are retained at UHD.
    transmission = np.exp(-4.2 * den)
    effect = b - base.astype("f")
    b = sky4.astype("f") + cv.resize(effect, (3840, 2160), interpolation=cv.INTER_CUBIC)
    residual = sky4.astype("f") - cv.resize(
        base.astype("f"), (3840, 2160), interpolation=cv.INTER_CUBIC
    )
    b -= residual * cv.resize(1 - transmission, (3840, 2160))[:, :, None]
    opacity = cv.resize(opacity, (3840, 2160))
    rise = S(1.01, 2.02, t)
    for i, (p, q, z, a, v, h, k, l) in enumerate(particles):
        X = (
            p * 1520
            - 120
            + 13 * sin(t * 2 + a * 9)
            + rise * (p - 0.49) * (230 + z * 455)
        )
        Y = ((q * 1080 - t * (25 + v * 145)) % 1080) - 180 + rise * (180 + 390 * z)
        r = (0.58 + 10.4 * a**8) * (1 + rise) * (0.61 + 0.66 * k)
        if i < 96:
            u = t - l * 0.36
            if u <= 0:
                continue
            X = 614 + (p - 0.5) * 2 * (46 + 316 * u) + 23 * sin(u * 4 + h * 5)
            Y = (
                271
                + np.sin(p * 6.28) * 45
                + u * 178 * (1 - u * 0.99)
                + v * 116 * u
                + rise * (100 + z * 430)
            )
            r *= S(0.01, 0.12, u) * 0.73
        if l > bubbles:
            continue
        if X < 0 or X > 1280 or Y < 0 or Y > 720:
            continue
        if r < 1.2:
            bubble(b, 3 * X, 3 * Y, 3 * r, (0.13 + 0.35 * h) * S(0.10, 0.8, r), 1.65)
        else:
            plane = 0.52 + 0.13 * S(0.22, 1.34, t) - 0.21 * rise
            defocus = 0.26 + 12.4 * abs(z - plane) ** 2
            through = (
                1
                - 0.74
                * float(opacity[min(2159, int(3 * Y)), min(3839, int(3 * X))])
                * z
            )
            bubble(b, 3 * X, 3 * Y, 3 * r, (0.24 + 0.54 * k) * through, defocus * 2.61)
    if bubbles > 0.01:
        microbubble.scatter(b, t, rise, opacity)
    small = cv.resize(np.maximum(b - 181, 0), (320, 180), interpolation=cv.INTER_AREA)
    bloom = cv.GaussianBlur(small, (0, 0), 5.5)
    return b + 0.161 * cv.resize(bloom, (3840, 2160), interpolation=cv.INTER_CUBIC)


def compose(top, t, dye_rgb=None, density=1.0, bubbles=1.0):
    if t > 2.36:
        return top
    if t < 1.31:
        return cv.resize(
            np.clip(underwater(t, dye_rgb, density, bubbles), 0, 255).astype("uint8"),
            top.shape[1::-1],
            interpolation=cv.INTER_CUBIC,
        )
    h, w = top.shape[:2]
    x = np.linspace(0, 1280, w, dtype="f")[None, :]
    y = np.linspace(0, 720, h, dtype="f")[:, None]
    climb = S(1.245, 2.325, t)
    tilt = S(1.55, 2.36, t)
    edge = (
        -183
        + 1195 * climb
        + 49 * np.sin(x * 0.0067 + 3 * t)
        + 12 * np.cos(0.014 * x - 7 * t)
        + 5 * np.sin(0.035 * x + t * 5)
        - 0.044 * (x - 640)
    )
    fac = cv.resize(glass[:, :, 3], (w, h))
    edge = edge + 12 * fac[int(np.clip(edge.mean() * h / 720, 0, h - 1)), :][None, :]
    depth = edge - y
    front = np.exp(-((depth / 23) ** 2))
    film = cv.resize(glass[:, :, 4], (w, h))
    slope = np.tanh(2.15 * fac + 1.4 * film)
    zone = front * (0.67 + 0.23 * slope)
    # Lens reprojects the same floating patch as the viewpoint changes elevation.
    cy = 360 + 27 * (1 - tilt)
    warpY = 360 + (y - cy) / (0.37 + 0.63 * tilt) + zone * (13 * slope + 18 * film)
    # Gradually flatten the grazing rays near the far surface, without a stretched horizon.
    np.minimum(0, warpY)
    farY = warpY.copy()

    warpX = x + zone * (17 * fac - 5 * slope)
    sky = cv.remap(
        top,
        warpX * w / 1280,
        warpY * h / 720,
        cv.INTER_LINEAR,
        borderMode=cv.BORDER_REPLICATE,
    ).astype("f")
    # Sample the transmitted surface rather than reflecting the pigment if a ray
    # falls outside the top image. The pigment can only intersect a ray once.
    horizon = S(64, -58, farY)
    near = S(654, 755, farY)
    ext = np.maximum(horizon, near)[:, :, None]
    plane = wide[:, :, :3]
    tint = cv.remap(
        plane,
        warpX * 1.5,
        1320 + farY * 1.5,
        cv.INTER_LINEAR,
        borderMode=cv.BORDER_REPLICATE,
    )
    soft = cv.GaussianBlur(tint, (0, 0), 1.8 * w / 1280)
    tint = tint + (soft - tint) * S(-25, -449, farY)[:, :, None]
    sky = sky * (1 - ext) + tint * ext
    if t <= 2.27:
        below = cv.remap(
            underwater(t, dye_rgb, density, bubbles),
            3 * (x + zone * (16 * fac - 6 * slope)),
            3 * (y + zone * (18 + 7 * film)),
            cv.INTER_LINEAR,
            borderMode=cv.BORDER_REFLECT,
        )
        m = S(-6, 12, depth)[:, :, None]
        sky = sky * m + below * (1 - m)
        sky *= 1 - 0.22 * np.exp(-(((depth + 9) / 7) ** 2))[:, :, None]
        sky += np.float32([47, 91, 103]) * (front * (0.18 + 0.19 * fac))[:, :, None]
        sky += (
            np.float32([222, 177, 101])
            * (
                (0.038 + 0.024 * slope) * front
                + 0.16 * np.exp(-(((depth - 5 + fac * 4) / 3.3) ** 2))
            )[:, :, None]
        )
        sky += (
            np.float32([255, 218, 159])
            * (
                np.exp(-(((x - 525) / 219) ** 2) - ((depth - 23) / 69) ** 2)
                * (0.17 + 0.085 * slope)
            )[:, :, None]
        )
        sky = sky - 0.33 * np.maximum(0, sky - 216) * S(2.27, 1.99, t)
        if t > 1.61:
            # Beads on the lens move down at their own rate and drain.
            for step, item in enumerate(particles[101:159]):
                a, b, v, d, m, f, g, l = item
                xc = w * a
                yc = h * (b - 0.48 + 0.77 * (t - 1.61))
                if yc >= edge[0, min(w - 1, int(xc))] * h / 720 - 14:
                    continue
                bubble(
                    sky,
                    xc,
                    yc,
                    (2 + 16 * v**4) * w / 1280,
                    0.26 * S(2.2, 1.88, t),
                    0.46 + 3 * m,
                )
        # A short trail of spray lifts from the moving crest. Each impact is integrated at its own time.
        if t > 1.59:
            wisps = np.exp(-(((depth - 33 - 17 * fac) / 58) ** 2)) * S(
                -0.59, 0.88, fac + 0.29 * np.cos(x * 0.031 + t * 3)
            )
            sky += np.float32([34, 47, 54]) * (wisps * S(2.12, 1.86, t))[:, :, None]
            for a, b, v, d, m, f, g, l in particles[162:208]:
                st = 1.6 + 0.32 * d
                age = t - st
                if age < 0:
                    continue
                up = 173 + 384 * m
                speed = (a - 0.5) * 470
                gravity = 2410
                hit = 2 * up / gravity
                x0 = 123 + 970 * b
                y0 = 130 + 420 * S(1.60, 1.95, st) + 67 * (g - 0.48)
                xx = (x0 + speed * min(age, hit)) * w / 1280
                yy = (y0 - age * up + 0.5 * gravity * age**2) * h / 720
                if yy >= edge[0, min(w - 1, max(0, int(xx)))] * h / 720 - 8:
                    continue
                gain = S(2.25, 2.02, t) * S(0.0, 0.053, age)
                if age < hit:
                    bubble(
                        sky,
                        xx,
                        yy,
                        (0.86 + 3.9 * l**3) * w / 1280,
                        0.73 * gain,
                        0.64 * f,
                    )
                elif age - hit < 0.24:
                    j = int(y0 * h / 720)
                    i = int(xx)
                    if j < 32 or j > h - 32 or i < 60 or i > w - 60:
                        continue
                    # Each impact follows the local surface normal. Only the facing
                    # part of the small wave reflects the lamp into the camera.
                    patch = sky[j - 32 : j + 32, i - 60 : i + 60]
                    vx = fac[j - 32 : j + 32, i - 60 : i + 60]
                    vy = film[j - 32 : j + 32, i - 60 : i + 60]
                    py, px = np.mgrid[-32:32, -60:60].astype("f")
                    u = px + (vx - vx[32, 60]) * 5.9
                    v = (py + (vy - vy[32, 60]) * 4.2) * (2.13 + 0.29 * vx[32, 60])
                    rr = np.hypot(u, v) + 0.001
                    r = rr * 1280 / w - (130 + 36 * l) * (age - hit)
                    rise = np.exp(-(((r + 1) / 1.64) ** 2)) - 0.59 * np.exp(
                        -(((r - 1.35) / 2) ** 2)
                    )
                    flow = rise * gain * S(0.24, 0.021, age - hit)
                    high = flow * np.clip(
                        0.22
                        + 0.59 * (-0.42 * u - 0.77 * v) / rr
                        + 0.48 * vx
                        - 0.32 * vy,
                        0.015,
                        0.91,
                    )
                    qx = px + 60 + u / rr * flow * 1.41
                    qy = py + 32 + v / rr * flow * 0.78
                    patch[:] = cv.remap(
                        patch,
                        qx.astype("f"),
                        qy.astype("f"),
                        cv.INTER_LINEAR,
                        borderMode=cv.BORDER_REFLECT,
                    )
                    patch += np.float32([58, 72, 68]) * high[:, :, None]
    return np.clip(sky, 0, 255).astype("uint8")


wide = np.zeros((2880, 1920, 5), "f")
glass = wide[1320:2400]
lib.surface.argtypes = [
    ct.c_void_p,
    ct.c_int,
    ct.c_int,
    ct.c_void_p,
    ct.c_float,
    ct.c_float,
    ct.c_float,
    ct.c_float,
    ct.c_float,
    ct.c_void_p,
]
lib.surface.restype = None

lib.sheet(ct.c_void_p(swell.wave.ctypes.data))


def optics(t, q):
    if t <= 12.25:
        swell.update(t)
    if t < 1.3 or t > 12.2:
        return
    si = (
        0.594
        + 0.058 * S(0.8, 3.5, t)
        + 0.101 * S(4.38, 7.5, t)
        + 0.055 * S(10.1, 13.6, t)
        + 0.066 * S(18.9, 23.8, t)
        + 0.126 * S(24.9, 27.88, t)
    )
    caustic = np.zeros(1, "f")
    caustic *= 0.54 * S(7.97, 4.62, t)
    dst = wide if t <= 2.36 else glass
    lib.surface(
        dst.ctypes.data,
        1920,
        len(dst),
        noise.ctypes.data,
        t,
        *q[3:6],
        si,
        caustic.ctypes.data,
    )


def surface_frame(
    rgb,
    progress,
    *,
    pigment=None,
    density=1.0,
    bubbles=1.0,
    framing=(148.0, 560.0, 3.14),
):
    """View the current painting from beneath the surface and cross the waterline.
    The volume is solved on the original HD grid. Only the submerged part
    is centre-cropped for a different lens aspect. The surface remains registered.
    """
    from ..scene import check, colors

    check(
        rgb.ndim == 3 and rgb.shape[2] == 3 and rgb.dtype == np.uint8,
        "expected RGB uint8",
    )
    check(
        len(framing) == 3
        and np.isfinite([*framing, progress, density, bubbles]).all()
        and framing[-1] > 0,
        "invalid framing or exposure",
    )
    if progress < 0 or progress >= 1:
        return rgb
    t = 2.36 * progress
    col = None if pigment is None else colors([pigment])[0]
    optics(t, [0, 0, 0, *framing])
    h, w = rgb.shape[:2]
    if w * 9 == h * 16:
        return compose(rgb, t, col, density, bubbles)
    # Render a virtual 16:9 gate and retain the central aperture.
    # Limit the intermediate canvas when working on very tall scenes.
    factor = min(1.0, 1080 / h, 1920 / w)
    ww, hh = round(w * factor), round(h * factor)
    a, b = max(ww, round(hh * 16 / 9)), max(hh, round(ww * 9 / 16))
    left, up = (a - ww) // 2, (b - hh) // 2
    top = cv.copyMakeBorder(
        cv.resize(rgb, (ww, hh)),
        up,
        b - hh - up,
        left,
        a - ww - left,
        cv.BORDER_REPLICATE,
    )
    result = compose(top, t, col, density, bubbles)[up : up + hh, left : left + ww]
    mix = S(2.08, 2.36, t)
    return cv.addWeighted(
        cv.resize(result, (w, h), interpolation=cv.INTER_CUBIC), 1 - mix, rgb, mix, 0
    )
