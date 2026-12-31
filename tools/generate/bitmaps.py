import os
from argparse import ArgumentParser
from itertools import batched
from pathlib import Path

from PIL import Image


def to_bit(v: int) -> str:
    assert v in [0, 255]
    return "1" if v == 255 else "0"


def convert(img_filename: Path, out_filename: Path):
    img = Image.open(img_filename).convert("1")
    data = img.get_flattened_data()

    ITEMS_PER_ROW = 6

    if img.size[0] % 8 != 0:
        raise RuntimeError("image width must be a multiple of 8")

    byte_data = ("".join(map(to_bit, batch)) for batch in batched(data, 8))

    items = (f"0b{b}," for b in byte_data)
    lines = (" ".join(row) for row in batched(items, ITEMS_PER_ROW))

    var_name = img_filename.stem.upper()

    with open(out_filename, "w") as out_file:
        out_file.writelines(
            [
                "#include <Arduino.h>\n",
                '#include "generated/bitmaps.hpp"\n',
                "\n",
                f"const int16_t {var_name}_WIDTH = {img.width};\n",
                f"const int16_t {var_name}_HEIGHT = {img.height};\n",
                "\n",
                f"constexpr auto {var_name}_ARR = std::to_array<const uint8_t>({{\n",
            ]
        )
        out_file.writelines(f"    {line}\n" for line in lines)
        out_file.writelines(
            [
                "});\n",
                "\n",
                f"const std::span<const uint8_t> {var_name}{{{var_name}_ARR}};\n",
            ]
        )


def main():
    parser = ArgumentParser()
    _ = parser.add_argument("--input", "-i", type=Path, default=Path("data/bitmaps"))
    _ = parser.add_argument(
        "--output", "-o", type=Path, default=Path("src/generated/bitmaps")
    )

    args = parser.parse_args()

    os.makedirs(args.output, exist_ok=True)

    for file in args.input.iterdir():
        out_path = args.output / f"{file.stem}.cpp"
        print(f"{file} -> {out_path}")
        convert(file, out_path)


if __name__ == "__main__":
    main()
