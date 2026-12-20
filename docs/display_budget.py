"""AI Passport 竖屏传输量估算。只计算像素载荷，不模拟 CPU 和屏幕扫描。"""

from statistics import mean

WIDTH, HEIGHT = 240, 320
SPI_HZ = 80_000_000
FRAMES = 1600  # 横向往返周期 80 帧，平台移动周期 320 帧，取五个完整周期


def rectangles(frame, scrolling):
    """固定屏幕背景上的变化区域，坐标为 x, y, w, h，底部超出的部分裁掉。"""
    yield 10 + abs(200 - (frame * 5) % 400), 135, 20, 24
    if scrolling:
        for i in range(8):
            yield 12 + (i * 67) % 176, (i * 40 + 3 * frame) % HEIGHT, 40, 8
        yield 90, 8, 60, 12  # 假设每帧刷新计分区


def traffic(rows, frame, scrolling):
    """每个水平条带取所有新旧矩形的最左到最右范围，发一个连续窗口。"""
    bounds = list(rectangles(frame - 1, scrolling)) + list(rectangles(frame, scrolling))
    pixels = windows = 0
    for top in range(0, HEIGHT, rows):
        bottom = min(HEIGHT, top + rows)
        spans = [(x, x + w) for x, y, w, h in bounds if y < bottom and y + h > top]
        if not spans:
            continue
        left = min(a for a, _ in spans)
        right = max(b for _, b in spans)
        assert 0 <= left < right <= WIDTH
        pixels += (bottom - top) * (right - left)
        windows += 1
    assert 0 < pixels <= WIDTH * HEIGHT
    return pixels, windows


def wire_ms(pixels):
    return pixels * 16 * 1000 / SPI_HZ


if __name__ == "__main__":
    area = WIDTH * HEIGHT
    print(f"整屏像素传输下限 {wire_ms(area):.2f} ms")
    print("行数  双缓冲KiB  场景       平均窗口  平均面积   峰值面积   平均像素传输ms")
    for rows in (16, 20, 32, 40):
        for scrolling in (False, True):
            samples = (traffic(rows, k, scrolling) for k in range(1, FRAMES + 1))
            pixels, windows = zip(*samples)
            scene = "平台滚动" if scrolling else "仅横移  "
            print(f"{rows:4}  {WIDTH * rows * 4 / 1024:9.2f}  {scene}   "
                  f"{mean(windows):8.2f}  {mean(pixels) / area:8.2%}   "
                  f"{max(pixels) / area:8.2%}   {wire_ms(mean(pixels)):8.3f}")
