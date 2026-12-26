import cv2 as cv
import numpy as np

cv.setNumThreads(3)
y, x = np.mgrid[:352, :576].astype("f")
X = x * 2.5 - 170
Y = y * 2.5 - 60
cam = np.loadtxt("keys/针位.csv", delimiter=",", dtype="f")


def blur(q, r):
    return cv.GaussianBlur(q, (0, 0), r)


def pull(q, u):
    return cv.remap(
        q,
        x - 0.4 * u[:, :, 0],
        y - 0.4 * u[:, :, 1],
        cv.INTER_LINEAR,
        borderMode=cv.BORDER_REFLECT,
    )


def cap(q, r):
    return q * (r / np.sqrt(r * r + (q * q).sum(2, keepdims=True)))


def grad(q):
    return np.dstack([cv.Sobel(q, -1, 1, 0), cv.Sobel(q, -1, 0, 1)]) * 0.05


def vel(i, a):
    _u, _v, _cx, _cy, _z, _si, on, _lift, tx, ty = cam[i]
    if i < 53 or i > 650 or on < 0.06:
        return
    delta = cam[i, 8:] - cam[i - 1, 8:]
    length = np.linalg.norm(delta)
    if length < 0.02 or length > 72:
        return
    dx, dy = delta / length
    r = np.s_[
        max(0, int((ty + 60) * 0.4) - 30) : max(0, int((ty + 60) * 0.4) + 31),
        max(0, int((tx + 170) * 0.4) - 30) : max(0, int((tx + 170) * 0.4) + 31),
    ]
    xx = X[r] - tx
    yy = Y[r] - ty
    along = np.minimum(0, np.maximum(-length, xx * dx + yy * dy))
    xx -= along * dx
    yy -= along * dy
    lateral = -xx * dy + yy * dx
    rr = xx * xx + yy * yy
    k = np.exp(-rr / 152)
    # Local entrainment under the stylus plus slower compensating return flow.
    push = k - 0.138 * np.exp(-rr / 919)
    normal = -0.47 * lateral / 9 * k
    speed = min(2.35, length * 0.196) * on * (0.65 if i > 443 else 1)
    a[r] += np.dstack([dx * push - dy * normal, dy * push + dx * normal]) * speed


def material(coat):
    coat = coat[:, :, 3]
    base = cv.remap(blur(coat, 4.6), X * 3, Y * 3, cv.INTER_LINEAR)
    load = base * 0
    dense = np.zeros((352, 576, 2), "f")
    rim = dense.copy()
    moment = rim.copy()
    drag = rim.copy()
    last = rim.copy()
    signal_in = yield
    for i in range(948):
        field, b = signal_in
        h = field[:, :, 0]
        d = field[:, :, 4:6]
        f = min(1.0, max(0.0, (i - 693) / 50))
        f = f * f * (3 - 2 * f)
        if i < 711 and b is not None:
            _u, _v, cx, cy, z, si, *_ = cam[i]
            m = cv.remap(
                cv.resize(b, (640, 360), interpolation=3),
                320 + 0.5 * z * (X - cx),
                180 + 0.5 * z * si * (Y - cy),
                cv.INTER_LINEAR,
                borderMode=cv.BORDER_REFLECT,
            )
            R, G, B = cv.split(m.astype("f"))
            signal = np.maximum.reduce(
                [(R - G - 18) / 72, (B - G - 10) / 37, (79 - G) / 42]
            )
            now = (1 - f) * np.clip(signal, 0, 1) + f * base
        else:
            now = base
        load = 0.32 * load + 0.68 * blur(now, 0.92)
        d = d * np.float32([1 - 0.55 * f, 1 - 0.78 * f])
        local = blur(d, 0.87)
        slow = blur(local, 5.4)
        # Orbital change drives the deposit. The cross-gradient component stirs without dilution.
        g = grad(blur(h, 1.72) - blur(h, 6.3))
        curl = np.dstack([-g[:, :, 1], g[:, :, 0]])
        a = cap(
            0.88 * (local - last) + 0.14 * (local - slow) + 0.97 * curl + 0.035 * slow,
            0.62,
        )
        last = local
        if 53 <= i <= 650:
            vel(i, a)
        # Couple nearby particles through internal friction. Keep the two relaxation times distinct.
        thick = load[:, :, None]
        b = pull(dense, moment)
        e = pull(rim, drag)
        moment = (
            0.71 * pull(moment, moment)
            + (0.26 - 0.094 * thick) * a
            - 0.020 * b
            + 0.009 * (e - b)
            + 0.046 * cv.Laplacian(b, -1)
        )
        drag = (
            0.75 * pull(drag, drag)
            + 0.41 * a
            - 0.014 * e
            + 0.024 * (b - e)
            + 0.032 * cv.Laplacian(e, -1)
        )
        moment = cap(moment, 1.14)
        drag = cap(drag, 2.16)
        dense = cap(b + moment, 3.86)
        rim = cap(e + drag, 7.75)
        s = blur(dense, 0.72)
        e = blur(rim - s, 0.42)
        comp = -0.05 * (cv.Sobel(s[:, :, 0], -1, 1, 0) + cv.Sobel(s[:, :, 1], -1, 0, 1))
        result = np.dstack([s, e, comp, load]).astype("f")
        assert np.isfinite(result).all()
        signal_in = yield result


def currents():
    a = np.zeros((*x.shape, 2), "f")
    b = a.copy()
    q = a.copy()
    r = a.copy()
    tail = a.copy()
    old = a.copy()
    lag = a.copy()
    hook = a.copy()
    blend = a.copy()
    z = yield
    for i in range(948):
        base = z[:, :, :2]
        slip = z[:, :, 2:4]
        rho = blur(z[:, :, 5], 0.82)
        d = rho[:, :, None]
        # Stretch acts preferentially along an interface. Smooth the material normal, never the pigment colours.
        normal = grad(rho)
        normal /= np.sqrt(0.0016 + (normal**2).sum(2, keepdims=True))
        diff = base - old
        old = base
        wind = blur(diff, 1.48)
        # Thick and mobile parcels remain coupled by traction and internal shear.
        bulk = blur(base, 1.37)
        target = 0.68 * base + 0.44 * bulk
        den = blur(d[:, :, 0], 2.1)[:, :, None]
        v = cap(0.71 * wind + 0.29 * q, 0.43)
        adv = pull(a, v)
        q = (
            0.58 * pull(q, v)
            + (0.218 - 0.064 * den) * (target - adv)
            + 0.038 * cv.Laplacian(adv, -1)
            + 0.031 * wind
        )
        a = adv + cap(q, 0.36)
        # The rim sees the tangential stress first, then carries a small trailing sheet.
        load = slip * (0.93 + 0.22 * den) + 0.54 * (base - a) + 0.25 * (base - bulk)
        load -= normal * (normal * load).sum(2, keepdims=True) * 0.47
        rim = pull(b, v + r * 0.47)
        rate = 0.128 - 0.052 * den
        r = (
            (0.67 + 0.044 * den) * pull(r, v)
            + rate * (load - rim)
            + 0.03 * cv.Laplacian(rim, -1)
        )
        b = rim + cap(r, 0.39)
        # Integrate the strained end separately so a reversal of the current does not flip fine filaments.
        lag = pull(lag, v + 0.46 * r)
        ext = blur(0.93 * b + 0.41 * (base - a), 0.6)
        drag = ext - lag
        tension = (lag * lag).sum(2, keepdims=True)
        hook = (
            0.797 * pull(hook, v + 0.26 * r)
            + (0.061 + 0.022 * den) * drag
            - 0.014 * lag * np.minimum(2.0, tension)
            + 0.037 * cv.Laplacian(lag, -1)
        )
        lag += cap(hook, 0.31)
        tail = 0.848 * pull(tail, v + 0.45 * hook) + 0.152 * lag
        neck = lag - tail
        bend = cap(1.53 * tail - 0.45 * b + 0.93 * neck, 1.5)
        core = 0.15 * base + 0.85 * a
        edge = cap(0.19 * slip + 0.69 * b + 0.32 * lag, 1.78)
        comp = (
            -(cv.Sobel(core[:, :, 0], -1, 1, 0) + cv.Sobel(core[:, :, 1], -1, 0, 1))
            * 0.05
        )
        hot = np.clip((neck**2).sum(2) * 1.65 + (b**2).sum(2) * 0.29, 0, 1)
        blend = 0.84 * pull(blend, v) + 0.16 * np.dstack([hot, comp])
        out = np.dstack([core, edge, comp, z[:, :, 5], bend, blend]).astype("f")
        assert np.isfinite(out).all()
        z = yield np.ascontiguousarray(out)


def veins(raw):
    # Preserve mineral boundaries even where two opaque colours are touching.
    pigment = cv.remap(
        cv.resize(raw, (1280, 720), interpolation=3), X, Y, cv.INTER_CUBIC
    )
    R, _G, B, D = cv.split(pigment)
    ink = blur(np.clip(0.9 * D + (R - B) * 0.003, 0, 1), 0.92)
    gold = blur((R - B) * 0.0054, 0.85)
    grad0 = grad(ink) + grad(gold)
    grad1 = grad(blur(ink, 2.2)) + 0.66 * grad(blur(gold, 1.4))
    n = 0.67 * grad0 + 0.33 * grad1
    amp = np.sqrt((n * n).sum(2, keepdims=True))
    n = n / np.sqrt(0.0013 + amp**2)
    rim = np.clip(amp * 8.6, 0, 1)
    skin = np.clip(1.12 - blur(ink, 2.1)[:, :, None], 0.14, 1)
    slow = np.zeros_like(n)
    tether = slow.copy()
    momentum = slow.copy()
    sway = slow.copy()
    last = slow.copy()
    roll = slow.copy()
    signal = yield
    for i in range(700, 948):
        m, z = signal
        h = z[:, :, 0]
        u = m[:, :, :2]
        slip = m[:, :, 2:4]
        late = m[:, :, 6:8]
        # Remove common drift without inverting the short ripples. Let a local pressure difference turn the film along a contour.
        broad = blur(u, 9.1)
        shear = slip - blur(slip, 4.5)
        g = grad(blur(h, 0.84) - blur(h, 2.48))
        curl = np.dstack([-g[:, :, 1], g[:, :, 0]])
        carrier = blur((u - last) * 0.88 + 0.15 * shear + 0.46 * curl, 0.69)
        last = u
        slow = 0.856 * pull(slow, carrier) + 0.144 * blur(carrier, 1.62)
        strain = blur(
            1.52 * (carrier - slow) + 0.74 * shear + 0.57 * curl + 0.4 * (slip - late),
            0.83,
        )
        along = strain - n * (strain * n).sum(2, keepdims=True)
        load = strain * 0.48 + along * (0.59 + 0.55 * rim)
        v = cap(0.62 * carrier + 0.34 * slow + 0.41 * momentum, 0.58)
        b = pull(tether, v)
        pressure = (b * b).sum(2, keepdims=True)
        # The thinnest vein can slip. Its endpoint hangs back in a reversal and relaxes along the local tangential flow.
        momentum = (
            (0.772 + 0.052 * skin) * pull(momentum, v)
            + load * (0.062 + 0.051 * skin)
            - (0.052 + 0.008 * pressure) * b
            + 0.047 * cv.Laplacian(b, -1)
        )
        tether = cap(b + momentum, 2.1)
        roll = 0.865 * pull(roll, v * 0.85) + 0.135 * tether
        swing = blur(tether - 0.63 * roll, 0.71)
        sway = 0.71 * pull(sway, carrier) + 0.29 * (0.48 * tether + 0.72 * roll)
        d = np.clip((i - 743) / 15, 0, 1)
        d = float(d * d * (3 - 2 * d))
        core = (u - 0.58 * broad) * 0.89 + 0.11 * blur(u, 1.2) + 0.27 * slow
        edge = cap(0.79 * slip + 0.25 * shear + 0.58 * blur(tether, 0.75), 1.74)
        tip = cap(0.72 * late + 0.57 * sway + 0.21 * roll, 1.59)

        def mix(a, b, d=d):
            return a + (b - a) * d

        m[:, :, :2] = mix(u, core)
        m[:, :, 2:4] = mix(slip, edge)
        m[:, :, 6:8] = mix(late, tip)
        m[:, :, 8] += np.minimum(0.45, np.linalg.norm(swing, axis=2) * 0.42) * d
        signal = yield np.ascontiguousarray(
            np.dstack([m, swing * d, sway * d]), dtype="f"
        )
