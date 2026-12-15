"""Download open-license floral bouquet photos from Wikimedia Commons and prepare local assets."""
import os
import urllib.request
from PIL import Image, ImageDraw, ImageOps

os.makedirs(os.path.join("assets", "products"), exist_ok=True)

HEADERS = {"User-Agent": "FlowerShopManagementSystem/1.0 (https://commons.wikimedia.org)"}

# Carefully curated Wikimedia Commons floral photographs (CC0 / Unsplash / CC-BY)
PRODUCTS = {
    "bouquet_baladi.jpg": "https://upload.wikimedia.org/wikipedia/commons/thumb/0/00/Bouquet_de_roses_roses.jpg/960px-Bouquet_de_roses_roses.jpg",
    "bouquet_red.jpg": "https://upload.wikimedia.org/wikipedia/commons/thumb/5/54/Red_roses_from_bouquet_2.jpg/960px-Red_roses_from_bouquet_2.jpg",
    "bouquet_white.jpg": "https://upload.wikimedia.org/wikipedia/commons/thumb/2/21/White_rose_bridal_bouquet.jpg/960px-White_rose_bridal_bouquet.jpg",
    "bouquet_mix.jpg": "https://upload.wikimedia.org/wikipedia/commons/thumb/d/d6/Paper-wrapped_bouquet_%28Unsplash%29.jpg/960px-Paper-wrapped_bouquet_%28Unsplash%29.jpg",
    "bouquet_small.jpg": "https://upload.wikimedia.org/wikipedia/commons/thumb/0/04/Pastel_rose_bouquet_%28Unsplash%29.jpg/960px-Pastel_rose_bouquet_%28Unsplash%29.jpg",
    "bouquet_luxury.jpg": "https://upload.wikimedia.org/wikipedia/commons/thumb/8/8c/Bridesmaid_Bouquet_%28Unsplash%29.jpg/960px-Bridesmaid_Bouquet_%28Unsplash%29.jpg",
    "single_rose.jpg": "https://upload.wikimedia.org/wikipedia/commons/thumb/6/61/Rose_%28Unsplash%29.jpg/960px-Rose_%28Unsplash%29.jpg",
    "bouquet_damask.jpg": "https://upload.wikimedia.org/wikipedia/commons/thumb/9/94/Roses_at_the_florists_%28Unsplash%29.jpg/960px-Roses_at_the_florists_%28Unsplash%29.jpg",
    "bouquet_birthday.jpg": "https://upload.wikimedia.org/wikipedia/commons/thumb/5/55/Bridal_bouquet_%28Unsplash%29.jpg/960px-Bridal_bouquet_%28Unsplash%29.jpg",
    "natural_arrangement.jpg": "https://upload.wikimedia.org/wikipedia/commons/thumb/1/10/Elegant_Flower_Arrangement_in_Vase.jpg/960px-Elegant_Flower_Arrangement_in_Vase.jpg",
}


def download_and_square_crop(url: str, out_path: str, size: int = 640) -> None:
    req = urllib.request.Request(url, headers=HEADERS)
    with urllib.request.urlopen(req, timeout=30) as resp:
        raw = resp.read()
    tmp_path = out_path + ".tmp"
    with open(tmp_path, "wb") as f:
        f.write(raw)
    with Image.open(tmp_path) as img:
        img = ImageOps.exif_transpose(img).convert("RGB")
        fitted = ImageOps.fit(img, (size, size), method=Image.Resampling.LANCZOS, centering=(0.5, 0.5))
        fitted.save(out_path, "JPEG", quality=90, optimize=True)
    os.remove(tmp_path)


def draw_botanical_emblem(size: int = 512, transparent_bg: bool = True) -> Image.Image:
    scale = 2
    s = size * scale
    bg = (255, 255, 255, 0) if transparent_bg else (248, 247, 245, 255)
    img = Image.new("RGBA", (s, s), bg)
    draw = ImageDraw.Draw(img)

    cx, cy = s // 2, s // 2
    outer_r = int(s * 0.42)
    pink = (217, 108, 138, 255)       # #D96C8A
    pink_light = (242, 169, 189, 255)
    pink_deep = (191, 82, 114, 255)
    sage = (143, 175, 145, 255)       # #8FAF91
    sage_deep = (111, 145, 114, 255)
    gold_border = (212, 190, 152, 255)

    if not transparent_bg:
        draw.ellipse([cx - outer_r - 20, cy - outer_r - 20, cx + outer_r + 20, cy + outer_r + 20],
                     fill=(255, 255, 255, 255), outline=(233, 228, 225, 255), width=6)

    # Outer thin golden ring
    draw.ellipse([cx - outer_r, cy - outer_r, cx + outer_r, cy + outer_r],
                 outline=gold_border, width=10)

    # Left & right sage leaves
    draw.pieslice([cx - int(s * 0.25), cy + int(s * 0.04), cx - int(s * 0.02), cy + int(s * 0.24)],
                  start=170, end=350, fill=sage)
    draw.pieslice([cx + int(s * 0.02), cy + int(s * 0.04), cx + int(s * 0.25), cy + int(s * 0.24)],
                  start=190, end=370, fill=sage_deep)

    # Stem
    draw.rounded_rectangle([cx - 10, cy + int(s * 0.05), cx + 10, cy + int(s * 0.27)], radius=10, fill=sage_deep)

    # Stylized rose petals (layered)
    draw.ellipse([cx - int(s * 0.20), cy - int(s * 0.20), cx + int(s * 0.06), cy + int(s * 0.08)], fill=pink)
    draw.ellipse([cx - int(s * 0.06), cy - int(s * 0.20), cx + int(s * 0.20), cy + int(s * 0.08)], fill=pink_deep)
    draw.ellipse([cx - int(s * 0.14), cy - int(s * 0.25), cx + int(s * 0.14), cy + int(s * 0.04)], fill=pink)
    draw.ellipse([cx - int(s * 0.09), cy - int(s * 0.19), cx + int(s * 0.09), cy - int(s * 0.01)], fill=pink_light)
    draw.ellipse([cx - int(s * 0.045), cy - int(s * 0.14), cx + int(s * 0.045), cy - int(s * 0.05)], fill=pink_deep)

    return img.resize((size, size), Image.Resampling.LANCZOS)


def main() -> None:
    for filename, url in PRODUCTS.items():
        dst = os.path.join("assets", "products", filename)
        print(f"Fetching {filename}...")
        download_and_square_crop(url, dst)

    logo = draw_botanical_emblem(512, transparent_bg=True)
    logo.save(os.path.join("assets", "logo.png"), "PNG", optimize=True)

    placeholder = draw_botanical_emblem(640, transparent_bg=False)
    placeholder.convert("RGB").save(os.path.join("assets", "default_bouquet.png"), "PNG", optimize=True)
    print("All assets prepared successfully.")


if __name__ == "__main__":
    main()
