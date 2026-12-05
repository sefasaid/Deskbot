"""Convert simulator raw frames to PNG screenshots, GIF animations and a contact sheet.

    python shots.py out ../../media/screenshots
"""
import sys
from pathlib import Path

from PIL import Image, ImageDraw, ImageFont

W, H = 320, 172
SCALE = 2


def load(p: Path) -> Image.Image:
    return Image.frombytes("RGB", (W, H), p.read_bytes())


def device(img: Image.Image) -> Image.Image:
    """Put the screen into a simple mock of the robot's front panel (gray shell, black bezel)."""
    s = img.resize((W * SCALE, H * SCALE), Image.NEAREST)
    pad, bez = 46, 18
    out = Image.new("RGB", (s.width + 2 * (pad + bez), s.height + 2 * (pad + bez)), (236, 238, 241))
    d = ImageDraw.Draw(out)
    d.rounded_rectangle([0, 0, out.width - 1, out.height - 1], 60, fill=(206, 210, 216))
    d.rounded_rectangle([pad, pad, out.width - pad, out.height - pad], 26, fill=(16, 17, 20))
    out.paste(s, (pad + bez, pad + bez))
    return out


def main():
    src = Path(sys.argv[1] if len(sys.argv) > 1 else "out")
    dst = Path(sys.argv[2] if len(sys.argv) > 2 else "shots")
    dst.mkdir(parents=True, exist_ok=True)
    stills = sorted(p for p in src.glob("*.rgb") if not p.stem.startswith("anim_"))
    for p in stills:
        device(load(p)).save(dst / f"{p.stem}.png")
    # GIFs
    groups = {}
    for p in sorted(src.glob("anim_*.rgb")):
        groups.setdefault(p.stem.rsplit("_", 1)[0], []).append(p)
    for name, frames in groups.items():
        step = 2 if len(frames) > 200 else 1          # keep long GIFs small: every other frame
        imgs = [device(load(p)).resize((420, 280), Image.LANCZOS) for p in frames[::step]]
        ms = (80 if name == "anim_bosta" else 40) * step
        imgs[0].save(dst / f"{name}.gif", save_all=True, append_images=imgs[1:], duration=ms, loop=0, optimize=True)
    # contact sheet of emotions
    emo = [p for p in stills if p.stem.startswith("1")]
    cols, tw, th = 5, W, H
    rows = (len(emo) + cols - 1) // cols
    sheet = Image.new("RGB", (cols * (tw + 16) + 16, rows * (th + 40) + 16), (24, 26, 30))
    d = ImageDraw.Draw(sheet)
    try:
        f = ImageFont.truetype(str(Path(__file__).parent.parent / "tools/fonts/Nunito.ttf"), 18)
    except OSError:
        f = None
    for i, p in enumerate(emo):
        x, y = 16 + (i % cols) * (tw + 16), 16 + (i // cols) * (th + 40)
        sheet.paste(load(p), (x, y))
        d.text((x, y + th + 6), p.stem.split("_", 1)[1].replace("_", " "), fill=(200, 210, 220), font=f)
    sheet.save(dst / "00_tum_duygular.png")
    print(f"{len(stills)} PNG, {len(groups)} GIF -> {dst}")


if __name__ == "__main__":
    main()
