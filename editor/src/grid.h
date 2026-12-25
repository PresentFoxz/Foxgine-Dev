#ifndef GRID_H
#define GRID_H

#include "fox_library.h"
#include "fox_3D.h"
#include "fox_draw.h"

static inline void draw_world_line(Camera_t cam, Vec3f a, Vec3f b, uint32_t color) {
    rotateVertexInPlace(&a, cam.pos, &cam.matrix);
    rotateVertexInPlace(&b, cam.pos, &cam.matrix);

    if (a.z < cam.nearPlane && b.z < cam.nearPlane) return;

    if (a.z < cam.nearPlane || b.z < cam.nearPlane) {
        float t = (cam.nearPlane - a.z) / (b.z - a.z);
        Vec3f hit = {
            a.x + (b.x - a.x) * t,
            a.y + (b.y - a.y) * t,
            cam.nearPlane
        };
        if (a.z < cam.nearPlane) a = hit;
        else b = hit;
    }

    draw_line(vert_to_screen(a, cam.focal, cam.nearPlane), vert_to_screen(b, cam.focal, cam.nearPlane), color);
}

static inline void draw_grid(Camera_t cam, float cellSize, int cellCount) {
    int halfCells = cellCount / 2;
    float half = halfCells * cellSize;

    float cx = floorf(cam.pos.x / cellSize) * cellSize;
    float cz = floorf(cam.pos.z / cellSize) * cellSize;

    for (int i = -halfCells; i <= halfCells; i++) {
        float x = cx + i * cellSize;
        float z = cz + i * cellSize;

        draw_world_line(cam, (Vec3f){x, 0.0f, cz - half}, (Vec3f){x, 0.0f, cz + half}, 0xFFFFFFFF);
        draw_world_line(cam, (Vec3f){cx - half, 0.0f, z}, (Vec3f){cx + half, 0.0f, z}, 0xFFFFFFFF);
    }
}

#endif