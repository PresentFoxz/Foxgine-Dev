#ifndef FOX_SCENE_H
#define FOX_SCENE_H

#include "fox_structs.h"
#include "fox_mesh.h"

void alloc_mesh();
void add_triCount(int size);
void add_objCount(int size);
void reset_triCount();
void reset_objCount();

bool check_renderable(const Mesh *mesh, const Camera_t *cam, Vec3f addBoundPos);
void camera_update_frustum(Camera_t *cam, float aspect_ratio);
void camera_build_view_frustum(const Camera_t *cam, float aspect, Plane out[6]);

void add_mesh_scene(Mesh model, Vec3f pos, Camera_t cam, bool vertUse);
void add_obj_scene(Vec3f pos, float distMod, Camera_t cam, int idx, MODEL_SCENE type);
void add_mesh_obj(Mesh model, Vec3f pos, Vec3f rot, Vec3f size, Camera_t cam, bool vertUse);

void draw_bounds(Camera_t cam, Mesh *mesh, Vec3f addBoundPos);
void computeMatrixModel(Mesh *model, Vec3f rot, Vec3f size);
void draw_scene(Camera_t cam, Objects_t *objects, Entity_t *entities, Entity_t player, SpriteAnimList_t *AnimSprites, MeshAnimations *allAnims, Mesh *models);
void computeCamData(Camera_t *cam);

extern RendMesh fullMesh;
extern ObjectOrdering *triDist;
extern int triDistAmt;

#endif