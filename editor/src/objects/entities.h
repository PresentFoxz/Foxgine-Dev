#ifndef ENTITIES_H
#define ENTITIES_H

#include "entities_structs.h"

const int subStep = 4;

static Vec2i mouse_move(SDL_Window* window, bool menu, Vec2i *OFFSETS) {
    Vec2i newPos;
    SDL_GetMouseState(&newPos.x, &newPos.y);

    if (!menu) {
        int centerX = OFFSETS[0].x + MAIN_SCREEN_W / 2;
        int centerY = OFFSETS[0].y + MAIN_SCREEN_H / 2;

        Vec2i move = { newPos.x - centerX, newPos.y - centerY };
        SDL_WarpMouseInWindow(window, centerX, centerY);
        return move;
    }

    return newPos;
}

static void rotate_camera(Camera_t *cam, Vec2i mouse, bool menu) {
    float mouseSensitivity = 0.003f;

    if (!menu) {
        cam->rot.y += mouse.x * mouseSensitivity;
        cam->rot.x += mouse.y * mouseSensitivity;
    }

    if (cam->rot.y < DEG2RAD(0.0f)) cam->rot.y += DEG2RAD(360.0f);
    if (cam->rot.y > DEG2RAD(360.0f)) cam->rot.y -= DEG2RAD(0.0f);

    if (cam->rot.x > DEG2RAD(90.0f)) cam->rot.x = DEG2RAD(90.0f); 
    if (cam->rot.x < DEG2RAD(-90.0f)) cam->rot.x = DEG2RAD(-90.0f);
}

static void move_cam_to(Camera_t *cam, Vec3f pos) { cam->pos = pos; }

static void move_camera(Camera_t *cam, KeyInputs inputs, float dt) {
    float yaw = cam->rot.y;
    float moveSpd = 5.0f * dt;

    if (inputs.up) {
        cam->pos.x += moveSpd * sin(yaw);
        cam->pos.z += moveSpd * cos(yaw);
    } if (inputs.down) {
        cam->pos.x -= moveSpd * sin(yaw);
        cam->pos.z -= moveSpd * cos(yaw);
    } if (inputs.left) {
        cam->pos.x -= moveSpd * cos(yaw);
        cam->pos.z += moveSpd * sin(yaw);
    } if (inputs.right) {
        cam->pos.x += moveSpd * cos(yaw);
        cam->pos.z -= moveSpd * sin(yaw);
    }
    
    if (inputs.jump) { cam->pos.y += moveSpd; }
    if (inputs.crouch) { cam->pos.y -= moveSpd; }
}

static void runAnimation(Entity_t *ent, MeshAnimations mesh, float dt) {
    Objects_t *obj = &ent->object;

    obj->maxIDX = mesh.frameCounts[obj->currentAnim];
    if (obj->maxIDX <= 0) return;

    if (obj->frameIDX >= obj->maxIDX) obj->frameIDX = 0;

    obj->maxFrames = mesh.ModelAnimations[obj->currentAnim][obj->frameIDX].heldFrameCount;
    obj->currentFrame++;

    if (obj->currentFrame >= obj->maxFrames) {
        obj->currentFrame = 0;
        obj->frameIDX++;

        if (obj->frameIDX >= obj->maxIDX) obj->frameIDX = 0;
    }
}

#endif