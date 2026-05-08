"""
正确识别虚线并覆盖：
1. 先找到实心图案区域
2. 在实心图案外边缘外围找虚线（半透明像素）
3. 沿虚线位置画黑实线覆盖
"""
from PIL import Image, ImageDraw
import os

def add_border_over_dotted(input_path, output_path, thickness=3):
    img = Image.open(input_path).convert("RGBA")
    width, height = img.size
    pixels = img.load()

    # 1. 找到实心图案区域 (alpha > 200)
    solid_min_x, solid_min_y = width, height
    solid_max_x, solid_max_y = 0, 0

    for y in range(height):
        for x in range(width):
            if pixels[x, y][3] > 200:
                solid_min_x = min(solid_min_x, x)
                solid_max_x = max(solid_max_x, x)
                solid_min_y = min(solid_min_y, y)
                solid_max_y = max(solid_max_y, y)

    print(f"实心区域: ({solid_min_x},{solid_min_y}) to ({solid_max_x},{solid_max_y})")

    # 2. 在实心区域外围1-5像素范围内，找虚线（中等透明度半透明像素）
    dotted_pixels = []

    for y in range(solid_min_y - 5, solid_max_y + 6):
        for x in range(solid_min_x - 5, solid_max_x + 6):
            if y < 0 or y >= height or x < 0 or x >= width:
                continue
            alpha = pixels[x, y][3]
            # 虚线特征：半透明(50-180)
            if 50 < alpha < 200:
                dotted_pixels.append((x, y))

    print(f"找到虚线像素: {len(dotted_pixels)}")

    # 3. 沿虚线位置画黑线
    result = img.copy()
    draw = ImageDraw.Draw(result)

    for x, y in dotted_pixels:
        draw.rectangle((x-thickness, y-thickness, x+thickness, y+thickness), fill=(0, 0, 0, 255))

    result.save(output_path, "PNG")
    print(f"Processed: {os.path.basename(input_path)}")

def main():
    base_path = r"C:\Users\Chunjie Hao\source\repos\sheep\sheep\card_icons"

    for i in range(1, 17):
        input_file = os.path.join(base_path, f"card_{i}.png")
        output_file = os.path.join(base_path, f"card_{i}_new.png")

        if os.path.exists(input_file):
            add_border_over_dotted(input_file, output_file, thickness=3)
        else:
            print(f"File not found: {input_file}")

if __name__ == "__main__":
    main()