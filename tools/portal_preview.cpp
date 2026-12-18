// Host-side preview of the Rift boot portal.
//   g++ -O2 -o portal_preview portal_preview.cpp ../overlay/src/modules/rift/rift_portal.cpp -I../overlay/src/modules/rift
//   ./portal_preview <outdir> [fps] [w] [h]
// Writes frame_XXXX.ppm files; tools/make_preview.py turns them into a GIF / contact sheet.
#include "rift_portal.h"
#include <stdio.h>
#include <stdlib.h>
#include <vector>

int main(int argc, char **argv) {
    const char *dir = argc > 1 ? argv[1] : ".";
    int fps = argc > 2 ? atoi(argv[2]) : 25;
    int w = argc > 3 ? atoi(argv[3]) : 240;
    int h = argc > 4 ? atoi(argv[4]) : 135;
    RiftPortal portal;
    if (!portal.begin(w, h)) return 1;
    std::vector<uint16_t> fb((size_t)w * h);
    int frame = 0;
    for (uint32_t t = 0; t <= RiftPortal::kTotalMs; t += 1000 / fps, frame++) {
        portal.renderAt(fb.data(), t);
        char name[512];
        snprintf(name, sizeof name, "%s/frame_%04d.ppm", dir, frame);
        FILE *f = fopen(name, "wb");
        if (!f) return 2;
        fprintf(f, "P6\n%d %d\n255\n", w, h);
        for (uint16_t c : fb) {
            unsigned char px[3] = {(unsigned char)((c >> 8) & 0xF8), (unsigned char)((c >> 3) & 0xFC), (unsigned char)((c << 3) & 0xF8)};
            fwrite(px, 1, 3, f);
        }
        fclose(f);
    }
    printf("%d frames\n", frame);
    return 0;
}
