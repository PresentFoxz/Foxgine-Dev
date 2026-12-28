#ifndef FOX_DRAW_H
#define FOX_DRAW_H

#include "fox_library.h"
#include "fox_structs.h"
#include "fox_mesh.h"

Pixel_t color_to_pixel(Color_t color);

void clear_buf(Pixel_t col, float zFix);
void draw_tri(TriRend_t tri, Pixel_t col);
void draw_tri_z(TriRend_t tri, float z1, float z2, float z3, Pixel_t col);

void draw_pixel(int x, int y, Pixel_t col);
void draw_rect(int x, int y, int w, int h, Pixel_t col);
void outline_z(Pixel_t col, int t, float threshold);

#endif