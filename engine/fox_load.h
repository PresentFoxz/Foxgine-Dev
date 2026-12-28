#ifndef FOX_LOAD_H
#define FOX_LOAD_H

#include "fox_library.h"
#include "fox_mesh.h"
#include "fox_structs.h"
#include "fox_scene.h"
#include "fox_mesh.h"

static void load_scene(const char *filename, Mesh *map, Mesh **modelObjects, MeshAnimations **animModels, SpriteAnimList_t **animSprites, Objects_t **objList, Entity_t **entList, Entity_t *player, Camera_t *cam, int *modelObjMax, int *modelMax, int *spriteMax, int *objMax, int *entMax, const float ASPECT_RATIO) {
    *modelObjMax = 1;
    *modelMax    = 1;
    *spriteMax   = 0;
    *objMax      = 0;
    *entMax      = 1;
    
    *modelObjects = fox_malloc(sizeof(Mesh) * *modelObjMax);
    *animModels   = fox_malloc(sizeof(MeshAnimations) * *modelMax);
    *animSprites  = fox_malloc(sizeof(SpriteAnimList_t) * *spriteMax);
    *objList      = fox_malloc(sizeof(Objects_t) * *objMax);
    *entList      = fox_malloc(sizeof(Entity_t) * *entMax);

    if (!*modelObjects || !*animModels || !*animSprites || !*objList || !*entList) return;

    memset(*modelObjects, 0, sizeof(Mesh) * *modelObjMax);
    memset(*animModels, 0, sizeof(MeshAnimations) * *modelMax);
    memset(*animSprites, 0, sizeof(SpriteAnimList_t) * *spriteMax);
    memset(*objList, 0, sizeof(Objects_t) * *objMax);
    memset(*entList, 0, sizeof(Entity_t) * *entMax);

    *cam = (Camera_t){
        .pos = {0.0f, 0.0f, -2.0f},
        .fov = DEG2RAD(90.0f), .nearPlane = 0.001f, .farPlane = 1000.0f,
        .aspect = ASPECT_RATIO
    };

    *player = (Entity_t){
        .radius = 0.8f, .height = 1.8f, .gravity = -5.8f, .maxGrav = -20.36f,
        .friction = 0.95f, .speed = 25.32f,
        .object = { .pos = {0, 10, 0}, .size = {1, 1, 1}, .isAnimated = true }
    };

    (*entList)[0] = *player;
    (*entList)[0].object.pos = (Vec3f){0, 1, 0};
    (*entList)[0].object.isAnimated = false;

    load_mesh(map, "mesh/Castle.fox");
    load_mesh(&(*modelObjects)[0], "mesh/Lennox.fox");
    load_modelAnimation(&(*animModels)[0], "mesh/lennox/lennox.vul");

    reset_triCount();
    add_triCount(map->triCount);
    add_objCount(*objMax + *entMax + 1);
    alloc_mesh();
}

#endif