#include <algorithm>
#include <cmath>
#include <cstdio>
#include <random>
#include <stdexcept>
#include <string>
#include <vector>
using namespace std;

const int W = 1080, H = 1920, fps = 30;
const int animationSeconds = 19, cardSeconds = 1, soundLoopSeconds = 8;
using Byte = unsigned char;
struct Color {
    Byte r, g, b;
};
using Frame = vector<Color>;
mt19937 gen(19711214);
float random01() {
    return generate_canonical<float, 24>(gen);
}
Byte toByte(float v) {
    return clamp(int(v + 0.5f), 0, 255);
}
Color mix(Color a, Color b, float s) {
    return {toByte(a.r + s * (b.r - a.r)), toByte(a.g + s * (b.g - a.g)),
            toByte(a.b + s * (b.b - a.b))};
}
struct Gray {
    int w, h;
    vector<Byte> a;
    Gray(int width, int height) : w(width), h(height), a(w * h) {}
    Gray(string name) {
        FILE *file = fopen(("work/" + name + ".pgm").c_str(), "rb");
        if (!file) {
            throw runtime_error(name);
        }
        if (fscanf(file, "P5\n%d %d\n255", &w, &h) != 2 || w <= 0 || h <= 0) {
            fclose(file);
            throw runtime_error("Invalid bitmap: " + name);
        }
        fgetc(file);
        a.resize(w * h);
        if (fread(a.data(), 1, w * h, file) != a.size()) {
            throw runtime_error("missing data");
        }
        fclose(file);
    }
    float get(float x, float y) const {
        int i = int(x), j = int(y);
        if (x < 0 || y < 0 || i >= w - 1 || j >= h - 1) {
            return 0;
        }
        float u = x - i, v = y - j;
        auto p = &a[j * w + i];
        return (p[0] * (1 - u) + p[1] * u) * (1 - v) + (p[w] * (1 - u) + p[w + 1] * u) * v;
    }
    void place(const Gray &src, int cx, int cy, int width, int height = 0) {
        if (!height) {
            height = round(float(src.h) * width / src.w);
        }
        for (int j = 0; j < height; j++) {
            for (int i = 0; i < width; i++) {
                int x = cx - width / 2 + i, y = cy - height / 2 + j;
                if (x < 0 || x >= w || y < 0 || y >= h) {
                    continue;
                }
                float value = 0;
                for (float u : {.25f, .75f}) {
                    for (float v : {.25f, .75f}) {
                        value += src.get((i + u) * src.w / width, (j + v) * src.h / height);
                    }
                }
                a[y * w + x] = toByte(value * .25f);
            }
        }
    }
    void pgm(string name) {
        FILE *file = fopen(("work/" + name + ".pgm").c_str(), "wb");
        if (!file) {
            throw runtime_error("Cannot write " + name);
        }
        fprintf(file, "P5\n%d %d\n255\n", w, h);
        fwrite(a.data(), 1, a.size(), file);
        fclose(file);
    }
};
void still(const Frame &img, string name) {
    FILE *f = fopen(("work/" + name + ".ppm").c_str(), "wb");
    if (!f) {
        throw runtime_error("Cannot write " + name);
    }
    fprintf(f, "P6\n%d %d\n255\n", W, H);
    fwrite(img.data(), 3, W * H, f);
    fclose(f);
}
struct Piece {
    int x, y;
    float opacity;
};
struct Glyph {
    vector<Piece> strokes;
    Glyph(const Gray &src, float size, float angle, float fx, float fy) {
        float scale = max(src.h, src.w) / size;
        float co = cos(angle) * scale, si = sin(angle) * scale;
        for (int y = -13; y <= 13; y++) {
            for (int x = -13; x <= 13; x++) {
                float sum = 0;
                for (float u : {-.375f, -.125f, .125f, .375f}) {
                    for (float v : {-.375f, -.125f, .125f, .375f}) {
                        float xx = x + u - fx, yy = y + v - fy;
                        sum +=
                            src.get(src.w * .5f + co * xx + si * yy, src.h * .5f - si * xx + co * yy);
                    }
                }
                if (sum > 22) {
                    strokes.push_back({x, y, sum / (255 * 16)});
                }
            }
        }
    }
};
struct Particle {
    float x, y, alpha, phase;
    int glyph;
};
vector<Glyph> atlas;
// Cache rotated glyphs at quarter-pixel offsets for smooth subpixel movement.
void makeAtlas() {
    for (int i = 0; i < 38; i++) {
        Gray g("letter" + to_string(i));
        for (float size : {10.5f, 12.5f, 14.5f, 16.5f}) {
            for (float angle : {-.28f, -.09f, 0.f, .12f, .27f}) {
                for (int j = 0; j < 4; j++) {
                    for (int k = 0; k < 4; k++) {
                        atlas.emplace_back(g, size, angle, k * .25f, j * .25f);
                    }
                }
            }
        }
    }
}
// Reject nearby points with a spatial grid so the letters stay evenly scattered.
vector<Particle> field(int width, int height, float gap) {
    int cols = ceil(width / gap), rows = ceil(height / gap);
    vector<vector<int>> grid(cols * rows);
    vector<Particle> points;
    for (int k = 0; k < 35 * cols * rows; k++) {
        float x = random01() * width, y = random01() * height;
        int col = min(cols - 1, int(x / gap)), row = min(rows - 1, int(y / gap));
        bool valid = true;
        for (int i = max(0, row - 1); i <= min(rows - 1, row + 1) && valid; i++) {
            for (int j = max(0, col - 1); j <= min(cols - 1, col + 1) && valid; j++) {
                for (int n : grid[i * cols + j]) {
                    auto &p = points[n];
                    if ((p.x - x) * (p.x - x) + (p.y - y) * (p.y - y) < gap * gap) {
                        valid = false;
                        break;
                    }
                }
            }
        }
        if (!valid) {
            continue;
        }
        grid[row * cols + col].push_back(int(points.size()));
        int rot = gen() % 5;
        if (random01() < .26) {
            rot = 2;
        }
        int index = ((gen() % 38) * 4 + gen() % 4) * 5 + rot;
        points.push_back({x, y, .36f + random01() * .64f, random01() * 6.283f, index});
    }
    for (auto &p : points) {
        p.x -= 24;
        p.y -= 24;
    }
    return points;
}
void stamp(Frame &img, const Particle &p, float x, float y, Color ink, float intensity) {
    int x4 = int(round(4 * x)) + 64, y4 = int(round(4 * y)) + 64;
    int cx = (x4 >> 2) - 16, cy = (y4 >> 2) - 16;
    auto &glyph = atlas[p.glyph * 16 + (y4 & 3) * 4 + (x4 & 3)];
    for (auto part : glyph.strokes) {
        int i = part.x + cx, j = part.y + cy;
        if ((unsigned)i >= W || (unsigned)j >= H) {
            continue;
        }
        Color &dst = img[j * W + i];
        dst = mix(dst, ink, part.opacity * intensity);
    }
}
Frame paper() {
    Frame paper(W * H);
    normal_distribution<float> noise(0, 1);
    for (int y = 0; y < H; y++) {
        for (int x = 0; x < W; x++) {
            float u = (x - 540) / 640.f, v = (y - 890) / 1100.f;
            float shade = exp(-1.6f * (u * u + v * v));
            float grain = noise(gen) * 1.65f + .38f * sin(y * .65f);
            paper[y * W + x] = {toByte(14 + 8 * shade + grain), toByte(16 + 8 * shade + grain),
                                toByte(16 + 7 * shade + grain)};
        }
    }
    return paper;
}
Frame endCard(const Frame &bg, const vector<Particle> &points) {
    Frame card = bg;
    const int cx = W / 2, cy = 639, rad = 185;
    for (int y = cy - rad; y <= cy + rad; y++) {
        for (int x = cx - rad; x <= cx + rad; x++) {
            float dist = hypot(x - cx, y - cy);
            int i = y * W + x;
            float grain = (random01() - .5f) * 14;
            Color red = {toByte(155 - 32.f * (y - cy) / rad + grain), toByte(27 + grain),
                         toByte(35 + grain)};
            card[i] = mix(card[i], red, clamp(rad - dist + .5f, 0.f, 1.f));
        }
    }
    for (auto p : points) {
        if (hypot(p.x - cx, p.y - cy) < rad - 7) {
            stamp(card, p, p.x, p.y, {255, 78, 60}, p.alpha * .94f);
        }
    }
    auto write = [&](string text, int y, int width, Color color) {
        Gray glyphs(W, H);
        glyphs.place(Gray(text), 540, y, width);
        for (int i = 0; i < W * H; i++) {
            if (glyphs.a[i]) {
                card[i] = mix(card[i], color, (glyphs.a[i] / 255.f) * (.942f + .058f * random01()));
            }
        }
    };
    write("title", 999, 756, {255, 245, 221});
    write("date", 1217, 376, {223, 207, 179});
    write("tribute", 1318, 489, {245, 235, 215});
    return card;
}
int main(int argc, char **argv) {
    bool draft = argc == 2 && string(argv[1]) == "--draft";
    if (argc != 1 && !draft) {
        fprintf(stderr, "Usage: render [--draft]\n");
        return 2;
    }
    Gray mask(W, H);
    mask.place(Gray("first"), 540, 682, 792, 448);
    mask.place(Gray("last"), 540, 1180, 918, 450);
    // Widen thin strokes slightly so they survive phone-sized playback.
    Gray type = mask;
    for (int i = 4 * W; i < (H - 4) * W; i++) {
        if (type.a[i] > 127) {
            for (int v = -3; v <= 3; v++) {
                for (int u = -3; u <= 3; u++) {
                    if (u * u + v * v <= 10) {
                        mask.a[i + u + v * W] = 255;
                    }
                }
            }
        }
    }
    mask.pgm("shape");
    makeAtlas();
    Frame bg = paper();
    // The background streams right against the name's letters. Keep both
    // fields equally bright so the name is revealed by motion, not contrast.
    const float bgSpeed = 120, bgTravel = animationSeconds * bgSpeed + 40;
    vector<Particle> outside = field(W + 48 + int(bgTravel), H + 48, 12.65f);
    // Cover the full journey, including the extra impulse from every sound beat.
    const float maxTravel = animationSeconds * (105 + 110);
    vector<Particle> inside = field(W + int(maxTravel) + 48,
                                   H + int(.114f * maxTravel) + 48, 12.65f);
    Frame card = endCard(bg, outside);
    still(card, "card");
    vector<float> beats;
    FILE *timing = fopen("assets/beats.txt", "r");
    if (!timing) {
        throw runtime_error("Cannot open assets/beats.txt");
    }
    float beat;
    while (fscanf(timing, "%f", &beat) == 1) {
        beats.push_back(beat);
    }
    fclose(timing);
    const vector<float> firstBeats = beats;
    for (int offset = soundLoopSeconds; offset < animationSeconds; offset += soundLoopSeconds) {
        for (float b : firstBeats) {
            if (offset + b < animationSeconds) {
                beats.push_back(offset + b);
            }
        }
    }
    float travel = 0;
    for (int frame = 0; frame < animationSeconds * fps; frame++) {
        float t = frame / float(fps), speed = 105;
        for (float b : beats) {
            if (t >= b) {
                speed += 110 * expf(-(t - b) / .089f);
            }
        }
        travel += speed / fps;
        if (draft && frame != 0 && frame != 72 && frame != 73 && frame != 155 && frame != 233 &&
            frame != animationSeconds * fps - 1) {
            continue;
        }
        Frame img = bg;
        // Accept whole glyphs by their centers. Clipping individual strokes
        // at the mask edge would leave a visible outline on pause.
        auto draw = [&](const Particle &p, float x, float y, bool active) {
            if (x < -12 || x >= W + 12 || y < -12 || y >= H + 12) {
                return;
            }
            bool in = mask.a[clamp(int(y), 0, H - 1) * W + clamp(int(x), 0, W - 1)] > 127;
            if (active != in) {
                return;
            }
            float edge = clamp(min({x, W - x, y, H - y}) / 265.f, 0.f, 1.f);
            float alpha = (.62f + .38f * edge) * p.alpha;
            stamp(img, p, x, y, {255, 245, 218}, alpha);
        };
        for (auto &p : outside) {
            draw(p, p.x - bgTravel + bgSpeed * t, p.y, false);
        }
        for (auto &p : inside) {
            draw(p, p.x - travel, p.y - .114f * travel, true);
        }
        if (draft) {
            still(img, "still" + to_string(frame));
        } else {
            fwrite(img.data(), 3, W * H, stdout);
        }
    }
    if (!draft) {
        for (int i = 0; i < cardSeconds * fps; i++) {
            fwrite(card.data(), 3, W * H, stdout);
        }
    }
    return fflush(stdout) || ferror(stdout) ? 1 : 0;
}
