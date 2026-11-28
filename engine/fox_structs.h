#ifndef FOX_STRUCTS_H
#define FOX_STRUCTS_H

#include <stdint.h>
#include <stdbool.h> 
#include <math.h>

typedef struct { uint8_t r, g, b, a; } Color_t;

typedef struct { float x, y; } Vec2f;
typedef struct { float x, y, z; } Vec3f;
typedef struct { float x, y, z, w; } Vec4;

typedef struct { int x, y; } Vec2i;
typedef struct { int x, y, z; } Vec3i;

typedef struct { float x[3][3]; } Mat3x3;
typedef struct { float x[4][4]; } Mat4x4;

typedef struct { int32_t x[3][3]; } Mat3x3_i;
typedef struct { int32_t x[3][3]; } Mat4x4_i;

typedef struct { Vec3f min, max; } MinMax3;
typedef struct { Vec2f min, max; } MinMax2;

typedef struct {
    Vec3f normal;
    float distance;
} Plane;

typedef struct {
    Plane planes[6];
} Frustum;

typedef struct {
    Vec3f min;
    Vec3f max;
} AABB;

typedef struct {
    Vec3f pos;
    Vec3f normal;
    Vec3f slopeNormal;
    
    int floor, ceiling, wall, slope, oob;
} VectMf;

typedef struct {
    Vec3f pos;
    Vec3f size;
    int type, id;
} Triggers;

typedef enum {
    OBJECT,
    ENTITY,
    PLAYER
} MODEL_SCENE;

#ifdef PLATFORM_WIN
typedef struct {
    bool up;
    bool down;
    bool left;
    bool right;
    bool jump;
    bool crouch;

    bool pause;
    bool just_pause;

    bool just_up;
    bool just_down;
    bool just_left;
    bool just_right;
    bool just_jump;
    bool just_crouch;

    bool MB1;
    bool MB2;
    bool just_MB1;
    bool just_MB2;
} KeyInputs;
#endif

typedef struct {
    Vec3f pos;
    Vec3f rot;
    int prevCrank;

    float fov, nearPlane, farPlane;
    float renderRadiusSq;
    float focal;
    Mat3x3 matrix;

    float aspect;
    Frustum frustum;
    Plane viewPlanes[6];
} Camera_t;

typedef struct {
    Vec3f pos;
    Vec3f rot;
    Vec3f size;

    Mat3x3 matrix;

    Vec3f fVect;
    Vec3f moveVect;
    Vec3f velocity;

    bool isSprite;
    bool isAnimated;
    
    int modelID;
    int currentAnim;
    int currentFrame;
    int maxFrames;
    int frameIDX;
    int maxIDX;
    
    float distMod;
} Objects_t;

typedef struct {
    Objects_t object;

    float speed;
    float jumpPower;
    float airSpeed;
    float gravity;
    float friction;
    float airFriction;
    float maxGrav;

    int coyote;
    int grounded;

    float radius;
    float height;
} Entity_t;

static inline Vec3f vec3f_add(Vec3f a, Vec3f b) { return (Vec3f){ a.x + b.x, a.y + b.y, a.z + b.z }; }
static inline Vec3f vec3f_sub(Vec3f a, Vec3f b) { return (Vec3f){ a.x - b.x, a.y - b.y, a.z - b.z }; }
static inline Vec3f vec3f_scale(Vec3f v, float s) { return (Vec3f){ v.x * s, v.y * s, v.z * s }; }
static inline float vec3f_dot(Vec3f a, Vec3f b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
static inline Vec3f vec3f_cross(Vec3f a, Vec3f b) {
    return (Vec3f){
        a.y * b.z - a.z * b.y,
        a.z * b.x - a.x * b.z,
        a.x * b.y - a.y * b.x
    };
}
static inline Vec3f vec3f_normalize(Vec3f v) {
    float len = sqrtf(v.x * v.x + v.y * v.y + v.z * v.z);
    if (len > 0.0f) {
        float inv = 1.0f / len;
        return (Vec3f){ v.x * inv, v.y * inv, v.z * inv };
    }
    return (Vec3f){ 0.0f, 0.0f, 0.0f };
}
static inline Plane plane_from_point_normal(Vec3f pt, Vec3f normal) {
    return (Plane){
        .normal = normal,
        .distance = -vec3f_dot(normal, pt)
    };
}

#endif