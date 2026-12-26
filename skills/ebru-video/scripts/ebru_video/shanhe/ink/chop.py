import cv2 as cv
import numpy as np


def seal():
    a = cv.imread("art/seal9.png")
    raw = cv.resize(
        np.clip((245 - a[130:1129, 126:1125, 1].astype("f")) * 1.19, 0, 255).astype(
            np.uint8
        ),
        (320, 320),
        interpolation=cv.INTER_AREA,
    )
    # Only the carved openings are retained. Discard the rectangular ink pad.
    _, labs, st, _ = cv.connectedComponentsWithStats((raw < 103).astype("uint8"))
    keep = np.flatnonzero((st[:, 4] > 55) & (st[:, 0] > 0) & (st[:, 1] > 0))
    keep = keep[keep > 0]
    assert len(keep) >= 12
    white = cv.dilate(
        np.isin(labs, keep).astype("uint8"),
        cv.getStructuringElement(cv.MORPH_ELLIPSE, (5, 5)),
    )
    return np.ascontiguousarray(
        cv.erode(
            np.where(white > 0, raw, 255).astype("uint8"),
            cv.getStructuringElement(cv.MORPH_ELLIPSE, (3, 3)),
        )
    )
