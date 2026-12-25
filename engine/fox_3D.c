#include "fox_3D.h"

#define EPSILON 1
Vec2i vert_to_screen(Vec3f v, float focal, float nearPlane) {
    Vec2i out;

    float z = v.z;
    if (z < nearPlane + EPSILON) z = nearPlane + EPSILON;

    int index = (int)(z * DIV_LUT_PRECISION);
    float invZ = div_lut_check(index) * DIV_LUT_PRECISION;

    float x = (v.x * focal) * invZ;
    float y = (v.y * focal) * invZ;

    out.x = (int)((x + 1.0f) * (SCREEN_W * 0.5f));
    out.y = (int)((1.0f - y) * (SCREEN_H * 0.5f));

    return out;
}

void draw_line(Vec2i start, Vec2i end, uint32_t color) {
    int dx = abs(end.x - start.x);
    int dy = abs(end.y - start.y);
    int sx = (start.x < end.x) ? 1 : -1;
    int sy = (start.y < end.y) ? 1 : -1;
    int err = dx - dy;

    while (true) {
        if (start.x >= 0 && start.x < SCREEN_W && start.y >= 0 && start.y < SCREEN_H) {
            mainBuffer[start.y * SCREEN_W + start.x] = color;
        }

        if (start.x == end.x && start.y == end.y) break;

        int err2 = err * 2;
        if (err2 > -dy) { err -= dy; start.x += sx; }
        if (err2 < dx) { err += dx; start.y += sy; }
    }
}

float dot(float x, float y, float z, float mx, float my, float mz) { return x * mx + y * my + z * mz; }

void rotateVertex(Vec3f v, Mat3x3 *m, Vec3f* out) {
    out->x = dot(v.x, v.y, v.z, m->x[0][0], m->x[0][1], m->x[0][2]);
    out->y = dot(v.x, v.y, v.z, m->x[1][0], m->x[1][1], m->x[1][2]);
    out->z = dot(v.x, v.y, v.z, m->x[2][0], m->x[2][1], m->x[2][2]);
}

void rotateVertexInPlace(Vec3f* v, Vec3f camPos, Mat3x3* m) {
    float x = v->x - camPos.x;
    float y = v->y - camPos.y;
    float z = v->z - camPos.z;

    v->x = dot(x, y, z, m->x[0][0], m->x[1][0], m->x[2][0]);
    v->y = dot(x, y, z, m->x[0][1], m->x[1][1], m->x[2][1]);
    v->z = dot(x, y, z, m->x[0][2], m->x[1][2], m->x[2][2]);
}

Vec3f lerpVertex(Vec3f a, Vec3f b, float t) {
    Vec3f r;

    r.x = a.x + (b.x - a.x) * t;
    r.y = a.y + (b.y - a.y) * t;
    r.z = a.z + (b.z - a.z) * t;

    return r;
}

static inline float plane_dist(const Plane *p, Vec3f v) { return vec3f_dot(p->normal, v) + p->distance; }

int TriangleClipping(const Vec3f verts[3], const Plane *planes, int planeCount, Triangle_t out[MAX_CLIP_TRIS]) {
    Vec3f bufA[MAX_CLIP_VERTS], bufB[MAX_CLIP_VERTS];
    Vec3f *src = bufA, *dst = bufB;
    int srcCount = 3;

    src[0] = verts[0]; src[1] = verts[1]; src[2] = verts[2];

    for (int p = 0; p < planeCount; p++) {
        int dstCount = 0;

        for (int i = 0; i < srcCount; i++) {
            Vec3f a = src[i];
            Vec3f b = src[(i + 1) % srcCount];

            float da = plane_dist(&planes[p], a);
            float db = plane_dist(&planes[p], b);
            bool aIn = da >= 0.0f;
            bool bIn = db >= 0.0f;

            if (aIn) dst[dstCount++] = a;

            if (aIn != bIn) {
                float t = da / (da - db);
                dst[dstCount++] = lerpVertex(a, b, t);
            }
        }

        if (dstCount < 3) return 0;

        Vec3f *tmp = src; src = dst; dst = tmp;
        srcCount = dstCount;
    }
    
    int n = 0;
    for (int i = 1; i < srcCount - 1; i++) {
        out[n++] = (Triangle_t){ src[0], src[i], src[i + 1] };
    }
    return n;
}

void computeCamMatrix(Mat3x3 *out, float x, float y, float z) {
    Mat3x3 temp;
    computeRotMatrix(&temp, x, y, z);
    for(int i = 0; i < 3; i++) { for(int j = 0; j < 3; j++) { out->x[i][j] = temp.x[j][i]; } }
}

void computeRotMatrix(Mat3x3 *out, float angleX, float angleY, float angleZ) {
    float sinX = sinf(angleX), cosX = cosf(angleX);
    float sinY = sinf(angleY), cosY = cosf(angleY);
    float sinZ = sinf(angleZ), cosZ = cosf(angleZ);

    out->x[0][0] = cosY * cosZ;
    out->x[0][1] = -cosY * sinZ;
    out->x[0][2] = sinY;

    out->x[1][0] = sinX * sinY * cosZ + cosX * sinZ;
    out->x[1][1] = -sinX * sinY * sinZ + cosX * cosZ;
    out->x[1][2] = -sinX * cosY;

    out->x[2][0] = -cosX * sinY * cosZ + sinX * sinZ;
    out->x[2][1] = cosX * sinY * sinZ + sinX * cosZ;
    out->x[2][2] = cosX * cosY;
}

void computeRotScaleMatrix(Mat3x3 *out, float angleX, float angleY, float angleZ, float sx, float sy, float sz) {
    float sinX = sinf(angleX), cosX = cosf(angleX);
    float sinY = sinf(angleY), cosY = cosf(angleY);
    float sinZ = sinf(angleZ), cosZ = cosf(angleZ);

    out->x[0][0] = (cosY * cosZ) * sx;
    out->x[0][1] = (-cosY * sinZ) * sx;
    out->x[0][2] = sinY * sx;

    out->x[1][0] = (sinX * sinY * cosZ + cosX * sinZ) * sy;
    out->x[1][1] = (-sinX * sinY * sinZ + cosX * cosZ) * sy;
    out->x[1][2] = (-sinX * cosY) * sy;

    out->x[2][0] = (-cosX * sinY * cosZ + sinX * sinZ) * sz;
    out->x[2][1] = (cosX * sinY * sinZ + sinX * cosZ) * sz;
    out->x[2][2] = (cosX * cosY) * sz;
}