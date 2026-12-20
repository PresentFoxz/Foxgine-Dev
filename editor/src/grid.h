#ifndef GRID_H
#define GRID_H

#include "fox_library.h"

static void draw_grid(Camera_t cam, float gridSize, int gridCount) {
    float halfGrid = (gridSize * gridCount) / 2.0f;

    for (int i=0; i <= gridCount; i++) {
        float pos = -halfGrid + (i * gridSize);

        Vec3f start = {pos, 0.0f, -halfGrid};
        Vec3f end   = {pos, 0.0f, halfGrid};
        draw_line_3d(start, end, cam, (Pixel_t){255, 255, 255, 255});

        start = {-halfGrid, 0.0f, pos};
        end   = {halfGrid, 0.0f, pos};
        draw_line_3d(start, end, cam, (Pixel_t){255, 255, 255, 255});
    }
}

#endif