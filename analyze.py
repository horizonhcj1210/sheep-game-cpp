"""
详细分析虚线边框的位置和分布
"""
from PIL import Image
import os

def detailed_analyze(input_path):
    img = Image.open(input_path).convert("RGBA")
    width, height = img.size
    pixels = img.load()

    print(f"\n=== 分析 {os.path.basename(input_path)} ===")

    # 统计不同alpha范围的像素分布
    alpha_ranges = {
        "透明(0-10)": 0,
        "很半透明(11-50)": 0,
        "半透明(51-128)": 0,
        "较半透明(129-180)": 0,
        "较实心(181-220)": 0,
        "很实心(221-255)": 0,
    }

    for y in range(height):
        for x in range(width):
            alpha = pixels[x, y][3]
            if alpha <= 10:
                alpha_ranges["透明(0-10)"] += 1
            elif alpha <= 50:
                alpha_ranges["很半透明(11-50)"] += 1
            elif alpha <= 128:
                alpha_ranges["半透明(51-128)"] += 1
            elif alpha <= 180:
                alpha_ranges["较半透明(129-180)"] += 1
            elif alpha <= 220:
                alpha_ranges["较实心(181-220)"] += 1
            else:
                alpha_ranges["很实心(221-255)"] += 1

    for k, v in alpha_ranges.items():
        print(f"  {k}: {v}")

    # 找到固体区域
    min_x, min_y = width, height
    max_x, max_y = 0, 0
    for y in range(height):
        for x in range(width):
            if pixels[x, y][3] > 200:
                min_x = min(min_x, x)
                max_x = max(max_x, x)
                min_y = min(min_y, y)
                max_y = max(max_y, y)

    # 在固体区域外围1像素范围内，找所有非透明像素（这应该包含虚线）
    border_pixels = []
    for y in range(min_y - 5, max_y + 6):
        for x in range(min_x - 5, max_x + 6):
            if y < 0 or y >= height or x < 0 or x >= width:
                continue
            alpha = pixels[x, y][3]
            if 10 < alpha <= 220:  # 非完全透明也非完全实心
                if x < min_x or x > max_x or y < min_y or y > max_y:
                    border_pixels.append((x, y, pixels[x, y]))

    print(f"固体区域边界外的半透明像素数量: {len(border_pixels)}")
    if border_pixels:
        print("样本（前10个）:")
        for i, (x, y, c) in enumerate(border_pixels[:10]):
            print(f"  ({x},{y}): RGBA{c}")

def main():
    base_path = r"C:\Users\Chunjie Hao\source\repos\sheep\sheep\card_icons"

    for i in [1, 2]:
        input_file = os.path.join(base_path, f"card_{i}.png")
        if os.path.exists(input_file):
            detailed_analyze(input_file)

if __name__ == "__main__":
    main()