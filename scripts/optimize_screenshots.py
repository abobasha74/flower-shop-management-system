"""Resize and palette-optimize generated GUI screenshots to keep them review-friendly."""
from io import BytesIO
from pathlib import Path

from PIL import Image


SCREENSHOTS = (
    "01-dashboard.png",
    "02-products.png",
    "03-pos.png",
    "04-inventory.png",
    "05-customers.png",
    "06-sales-history.png",
    "07-reports.png",
    "08-settings.png",
    "09-invoice.png",
)
MAX_BYTES = 500 * 1024
SCREENSHOT_DIR = Path(__file__).resolve().parents[1] / "docs" / "screenshots"


def optimize_screenshot(path: Path) -> int:
    with Image.open(path) as screenshot:
        original = screenshot.convert("RGB")

    max_width = min(original.width, 1440)
    for width in range(max_width, 399, -40):
        height = round(original.height * width / original.width)
        resized = original.resize((width, height), Image.Resampling.LANCZOS)
        indexed = resized.quantize(
            colors=256,
            method=Image.Quantize.MEDIANCUT,
            dither=Image.Dither.NONE,
        )
        optimized = BytesIO()
        indexed.save(optimized, format="PNG", optimize=True, compress_level=9)
        content = optimized.getvalue()
        if len(content) <= MAX_BYTES:
            path.write_bytes(content)
            return len(content)

    raise RuntimeError(f"Could not optimize {path.name} below 500 KiB")


def main() -> None:
    for filename in SCREENSHOTS:
        path = SCREENSHOT_DIR / filename
        if not path.is_file():
            raise FileNotFoundError(f"Missing screenshot: {path}")
        size = optimize_screenshot(path)
        print(f"{filename}: {size:,} bytes")


if __name__ == "__main__":
    main()
