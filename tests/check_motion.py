# check_motion.py <directory> [picture.png]: the pairs of frames SART_MOTIONDUMP wrote. The second frame of each is made
# again from the first moved along its motion; the error left is compared with the one without motion, apart for the pixels
# the camera's motion covers and those of the models drawn for theirs.
import sys, os, re, numpy as np

def load(path):
    data = open(path, "rb").read()
    at = 24
    out = [np.frombuffer(data, "<u4", 4), np.frombuffer(data, "<f4", 2, 16)]
    while at < len(data):
        w, h = np.frombuffer(data, "<u4", 2, at)
        out.append(np.frombuffer(data, "<f2", w * h * 4, at + 8).reshape(h, w, 4).astype(np.float32))
        at += 8 + w * h * 8
    return out

def shown(picture):
    c = np.nan_to_num(np.clip(picture[..., :3], 0, 60000))
    return np.sqrt(c / (c + 0.5))

def moved(picture, motion):
    h, w = picture.shape[:2]
    y, x = np.mgrid[0:h, 0:w].astype(np.float32)
    x += motion[..., 0] * w
    y += motion[..., 1] * h
    inside = (x >= 0) & (y >= 0) & (x <= w - 1) & (y <= h - 1)
    x = np.clip(x, 0, w - 1.001); y = np.clip(y, 0, h - 1.001)
    i = x.astype(int); j = y.astype(int); u = (x - i)[..., None]; v = (y - j)[..., None]
    return ((picture[j, i] * (1 - u) + picture[j, i + 1] * u) * (1 - v) + (picture[j + 1, i] * (1 - u) + picture[j + 1, i + 1] * u) * v), inside

names = sorted(n for n in os.listdir(sys.argv[1]) if n.endswith(".motion"))
rows = []
print("frame_view  models still drawn unmade | camera pixels: error without, with | model pixels: share, error without, with | widest motion, pixels")
for name in names:
    frame, view = re.match(r"(\d+)_(\d+)", name).groups()
    before = "%05d_%s.motion" % (int(frame) - 1, view)
    if before not in names:
        continue
    stats, jitter, picture, motion = load(os.path.join(sys.argv[1], name))
    first = shown(load(os.path.join(sys.argv[1], before))[2])
    second = shown(picture)
    # (the pictures are each moved by their jitter, which the motion leaves out)
    drawn = motion.copy()
    drawn[..., 0] -= jitter[0] * 0.5
    drawn[..., 1] += jitter[1] * 0.5
    made, inside = moved(first, drawn)
    without = np.abs(second - first).mean(2); with_ = np.abs(second - made).mean(2)
    model = motion[..., 2] > 0.5
    parts = []
    for mask in (inside & ~model, inside & model):
        parts.append((without[mask].mean(), with_[mask].mean()) if mask.any() else (0, 0))
    size = np.hypot(motion[..., 0] * motion.shape[1], motion[..., 1] * motion.shape[0])
    print("%s_%s  %4d %4d %4d %3d | %.4f %.4f | %4.1f%% %.4f %.4f | %.1f" % ((frame, view) + tuple(stats) + parts[0] + (100 * model.mean(),) + parts[1] + (size.max(),)))
    colour = np.stack([np.clip(0.5 + motion[..., 0] * 20, 0, 1), np.clip(0.5 + motion[..., 1] * 20, 0, 1), model * 1.0], 2)
    rows.append(np.concatenate([second, colour, np.repeat(np.clip(without * 5, 0, 1)[..., None], 3, 2), np.repeat(np.clip(with_ * 5, 0, 1)[..., None], 3, 2)], 1))
if len(sys.argv) > 2 and rows:
    from PIL import Image
    rows = [r for r in rows if r.shape == rows[-1].shape][-6:]
    Image.fromarray((np.concatenate(rows, 0) * 255).astype(np.uint8)).save(sys.argv[2])
