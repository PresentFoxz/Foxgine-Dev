#include "fox_scene.h"
#include "fox_draw.h"
#include "fox_3D.h"

#include <stdio.h>
#include <math.h>

static int maxTrianglesInScene = 0;
static int maxObjectsInScene = 0;
const float one_third = 0.33333333f;

RendMesh fullMesh;
ObjectOrdering *triDist;
int triDistAmt = 0;

void reset_triCount() { maxTrianglesInScene = 0; }
void reset_objCount() { maxTrianglesInScene = 0; }
void add_triCount(int size) { maxTrianglesInScene += size; }
void add_objCount(int size) { maxObjectsInScene += size; }

void alloc_mesh() {
    if (fullMesh.tris) {
        fox_free(fullMesh.tris);
        fullMesh.tris = NULL;
    }
    if (triDist) {
        fox_free(triDist);
        triDist = NULL;
    }

    fullMesh.tris = fox_malloc(sizeof(Triangle_t) * maxTrianglesInScene);
    triDist = fox_malloc(sizeof(ObjectOrdering) * (maxTrianglesInScene + maxObjectsInScene));

    if (fullMesh.tris == NULL || triDist == NULL) {
        printf("Failed to allocate\n");
        fullMesh.triCount = 0;
        triDist = 0;
        return;
    }

    fullMesh.triCount = 0;
    triDistAmt = 0;
}

static void quickSortIndices(ObjectOrdering *triSort, int left, int right) {
    if (left >= right) return;

    float pivot = triSort[(left + right) >> 1].dist;
    int i = left;
    int j = right;

    while (i <= j) {
        while (triSort[i].dist > pivot) i++;
        while (triSort[j].dist < pivot) j--;

        if (i <= j) {
            ObjectOrdering tmp = triSort[i];
            triSort[i] = triSort[j];
            triSort[j] = tmp;
            i++;
            j--;
        }
    }

    if (left < j) quickSortIndices(triSort, left, j);
    if (i < right) quickSortIndices(triSort, i, right);
}

void renderTriangle(Triangle_t tri3D, const Camera_t *cam) {
    Pixel_t col = tri3D.color;
    Vec3f triangle[3] = { tri3D.p0, tri3D.p1, tri3D.p2 };

    Triangle_t clipped[MAX_CLIP_TRIS];
    int count = TriangleClipping(triangle, cam->viewPlanes, 6, clipped);
    if (!count) return;

    for (int c = 0; c < count; c++) {
        Vec3f tmp[3] = { clipped[c].p0, clipped[c].p1, clipped[c].p2 };
        Vec2i triSpace[3];
        bool OOB = false;

        for (int z = 0; z < 3; z++) {
            triSpace[z] = vert_to_screen(tmp[z], cam->focal, cam->nearPlane);
            if (triSpace[z].x == -999 && triSpace[z].y == -999) {
                OOB = true;
                break;
            }
        }
        if (OOB) continue;

        draw_tri_z((TriRend_t){ .p0 = triSpace[0], .p1 = triSpace[1], .p2 = triSpace[2] },
                   tmp[0].z, tmp[1].z, tmp[2].z, col);
    }
}

void computeMatrixModel(Mesh *model, Vec3f rot, Vec3f size) {
    model->rotated = false;
    if (rot.x != 0 || rot.y != 0 || rot.z != 0) {
        if (size.x == 1.0f && size.y == 1.0f && size.z == 1.0f) { computeRotMatrix(&model->matrix, rot.x, rot.y, rot.z); }
        else { computeRotScaleMatrix(&model->matrix, rot.x, rot.y, rot.z, size.x, size.y, size.z); }

        model->rotated = true;
    }
}

void add_obj_scene(Vec3f pos, float distMod, Camera_t cam, int idx, MODEL_SCENE type) {
    Vec3f camSpace = pos;
    rotateVertexInPlace(&camSpace, cam.pos, &cam.matrix);

    float dist = camSpace.x*camSpace.x + camSpace.y*camSpace.y + camSpace.z*camSpace.z;
    float newDist = (dist - distMod);
    if (newDist < 0.001f) newDist = 0.002f;
    if (cam.farPlane && newDist > cam.renderRadiusSq) return;

    triDist[triDistAmt++] = (ObjectOrdering){ .idx = idx, .type = type, .obj = O_Object, .dist = newDist };
}

void add_mesh_scene(Mesh model, Vec3f pos, Camera_t cam, bool vertUse) {
    if (fullMesh.tris == NULL) return;
    if (triDist == NULL) return;
    if (fullMesh.triCount >= maxTrianglesInScene) return;

    // if (rot.x != 0 || rot.y != 0 || rot.z != 0) { model.rotated = true; }

    bool triFacing = false;
    for (int t = 0; t < model.triCount; t++) {
        if (fullMesh.triCount >= maxTrianglesInScene) return;

        Vec3f triStore[3];
        float sumX = 0, sumY = 0, sumZ = 0;
        TriIndex tri = model.tris[t];
        Vec3f verts[3] = {model.verts[tri.a], model.verts[tri.b], model.verts[tri.c]};
        for (int v = 0; v < 3; v++) {
            if (model.rotated) { rotateVertex(verts[v], &model.matrix, &triStore[v]); }
            else { triStore[v] = verts[v]; }
            
            triStore[v].x += pos.x;
            triStore[v].y += pos.y;
            triStore[v].z += pos.z;

            sumX += triStore[v].x;
            sumY += triStore[v].y;
            sumZ += triStore[v].z;
            
            rotateVertexInPlace(&triStore[v], cam.pos, &cam.matrix);
        }

        Vec3f center = {sumX * one_third, sumY * one_third, sumZ * one_third};
        Vec3f fVect = {center.x - cam.pos.x, center.y - cam.pos.y, center.z - cam.pos.z};

        Vec3f normal = tri.normal;
        if (model.rotated) {
            Vec3f rotatedNormal;
            rotateVertex(normal, &model.matrix, &rotatedNormal);
            normal = rotatedNormal;
        }

        float dot = (normal.x * fVect.x) + (normal.y * fVect.y) + (normal.z * fVect.z);
        if (!(dot < 0) && tri.bfc) continue;
        if (triStore[0].z < cam.nearPlane && triStore[1].z < cam.nearPlane && triStore[2].z < cam.nearPlane) continue;

        float dist;
        if (vertUse) {
            float z0 = triStore[0].z;
            float z1 = triStore[1].z;
            float z2 = triStore[2].z;
            if (tri.size) { dist = fmaxf(z0, fmaxf(z1, z2)); }
            else { dist = fminf(z0, fminf(z1, z2)); }
        } else {
            dist = (fVect.x * fVect.x) + (fVect.y * fVect.y) + (fVect.z * fVect.z);
        }
        if (cam.farPlane && dist > cam.renderRadiusSq) continue;

        triDist[triDistAmt++] = (ObjectOrdering){ .idx = fullMesh.triCount, .obj = O_Triangle, .dist = dist };
        fullMesh.tris[fullMesh.triCount++] = (Triangle_t){ .p0 = triStore[0], .p1 = triStore[1], .p2 = triStore[2], .color = tri.color };
    }
}

void add_mesh_obj(Mesh model, Vec3f pos, Vec3f rot, Vec3f size, Camera_t cam, bool vertUse) {
    RendMesh newMesh;
    ObjectOrdering *newDist;
    int newDistAmt = 0;

    newMesh.tris = fox_malloc(sizeof(Triangle_t) * model.triCount);
    newDist = fox_malloc(sizeof(Triangle_t) * model.triCount);
    newMesh.triCount = 0;

    if (newMesh.tris == NULL) return;
    if (newDist == NULL) return;

    bool triFacing = false;
    for (int t = 0; t < model.triCount; t++) {
        Vec3f triStore[3];
        float sumX = 0, sumY = 0, sumZ = 0;
        TriIndex tri = model.tris[t];
        Vec3f verts[3] = {model.verts[tri.a], model.verts[tri.b], model.verts[tri.c]};
        for (int v = 0; v < 3; v++) {
            if (model.rotated) { rotateVertex(verts[v], &model.matrix, &triStore[v]); }
            else { triStore[v] = verts[v]; }
            
            triStore[v].x += pos.x;
            triStore[v].y += pos.y;
            triStore[v].z += pos.z;

            sumX += triStore[v].x;
            sumY += triStore[v].y;
            sumZ += triStore[v].z;
            
            rotateVertexInPlace(&triStore[v], cam.pos, &cam.matrix);
        }

        Vec3f center = {sumX * one_third, sumY * one_third, sumZ * one_third};
        Vec3f fVect = {center.x - cam.pos.x, center.y - cam.pos.y, center.z - cam.pos.z};

        Vec3f normal = tri.normal;
        if (model.rotated) {
            Vec3f rotatedNormal;
            rotateVertex(normal, &model.matrix, &rotatedNormal);
            normal = rotatedNormal;
        }

        float dot = (normal.x * fVect.x) + (normal.y * fVect.y) + (normal.z * fVect.z);
        if (!(dot < 0) && tri.bfc) continue;
        if (triStore[0].z < cam.nearPlane && triStore[1].z < cam.nearPlane && triStore[2].z < cam.nearPlane) continue;

        float dist;
        if (vertUse) {
            float z0 = triStore[0].z;
            float z1 = triStore[1].z;
            float z2 = triStore[2].z;
            if (tri.size) { dist = fmaxf(z0, fmaxf(z1, z2)); }
            else { dist = fminf(z0, fminf(z1, z2)); }
        } else {
            dist = (fVect.x * fVect.x) + (fVect.y * fVect.y) + (fVect.z * fVect.z);
        }
        if (cam.farPlane && dist > cam.renderRadiusSq) continue;

        newDist[newDistAmt++] = (ObjectOrdering){ .idx = newMesh.triCount, .obj = O_Triangle, .dist = dist };
        newMesh.tris[newMesh.triCount++] = (Triangle_t){ .p0 = triStore[0], .p1 = triStore[1], .p2 = triStore[2], .color = tri.color };
    }

    // if (newDistAmt > 1) quickSortIndices(newDist, 0, newDistAmt - 1);
    for (int t=0; t < newDistAmt; t++) { renderTriangle(newMesh.tris[newDist[t].idx], &cam); }

    fox_free(newMesh.tris);
    fox_free(newDist);
}

void draw_scene(Camera_t cam, Objects_t *objects, Entity_t *entities, Entity_t player, SpriteAnimList_t *AnimSprites, MeshAnimations *allAnims, Mesh *models) {
    if (fullMesh.tris == NULL || triDist == NULL) return;

    // if (triDistAmt > 1) quickSortIndices(triDist, 0, triDistAmt - 1);
    for (int t=0; t < triDistAmt; t++) {
        if (triDist[t].obj == O_Triangle) {
            renderTriangle(fullMesh.tris[triDist[t].idx], &cam);
        } else if (triDist[t].obj == O_Object) {
            int index = triDist[t].idx;

            Mesh modelObj;
            Objects_t *obj = NULL;

            if (triDist[t].type == OBJECT) {
                if (objects == NULL || index < 0) continue;
                obj = &objects[index];
            } else if (triDist[t].type == ENTITY) {
                if (entities == NULL || index < 0) continue;
                obj = &entities[index].object;
            } else if (triDist[t].type == PLAYER) {
                obj = &player.object;
            } else { continue; }
            
            if (obj->isSprite && AnimSprites == NULL) continue;

            if (allAnims == NULL) continue;

            if (obj->isAnimated) { modelObj = allAnims[obj->modelID].ModelAnimations[obj->currentAnim][obj->frameIDX].ModelFrame; }
            else { modelObj = models[obj->modelID]; }

            computeMatrixModel(&modelObj, obj->rot, obj->size);
            add_mesh_obj(modelObj, obj->pos, obj->rot, obj->size, cam, false);
        }
    }

    fullMesh.triCount = 0;
    triDistAmt = 0;
}

void computeCamData(Camera_t *cam) {
    computeCamMatrix(&cam->matrix, -cam->rot.x, -cam->rot.y, -cam->rot.z);
    cam->focal = div_lut_check(tanf(cam->fov * 0.5f));
    cam->renderRadiusSq = cam->farPlane ? (cam->farPlane * cam->farPlane) : 0.0f;
    camera_build_view_frustum(cam, cam->aspect, cam->viewPlanes);
}

void camera_update_frustum(Camera_t *cam, float aspect_ratio) {
    Vec3f right   = vec3f_normalize((Vec3f){ cam->matrix.x[0][0], cam->matrix.x[1][0], cam->matrix.x[2][0] });
    Vec3f up      = vec3f_normalize((Vec3f){ cam->matrix.x[0][1], cam->matrix.x[1][1], cam->matrix.x[2][1] });
    Vec3f forward = vec3f_normalize((Vec3f){ cam->matrix.x[0][2], cam->matrix.x[1][2], cam->matrix.x[2][2] });

    float tan_v = tanf(cam->fov * 0.5f);
    float tan_h = tan_v * aspect_ratio;
    
    Vec3f near_pt = vec3f_add(cam->pos, vec3f_scale(forward, cam->nearPlane));
    cam->frustum.planes[0] = plane_from_point_normal(near_pt, forward);

    Vec3f far_pt = vec3f_add(cam->pos, vec3f_scale(forward, cam->farPlane));
    cam->frustum.planes[1] = plane_from_point_normal(far_pt, vec3f_scale(forward, -1.0f));
    
    Vec3f right_n  = vec3f_normalize(vec3f_sub(vec3f_scale(forward, tan_h), right));
    Vec3f left_n   = vec3f_normalize(vec3f_add(vec3f_scale(forward, tan_h), right));
    Vec3f top_n    = vec3f_normalize(vec3f_sub(vec3f_scale(forward, tan_v), up));
    Vec3f bottom_n = vec3f_normalize(vec3f_add(vec3f_scale(forward, tan_v), up));

    cam->frustum.planes[2] = plane_from_point_normal(cam->pos, right_n);
    cam->frustum.planes[3] = plane_from_point_normal(cam->pos, left_n);
    cam->frustum.planes[4] = plane_from_point_normal(cam->pos, top_n);
    cam->frustum.planes[5] = plane_from_point_normal(cam->pos, bottom_n);
}

void camera_build_view_frustum(const Camera_t *cam, float aspect, Plane out[6]) {
    float tan_v = tanf(cam->fov * 0.5f);
    float tan_h = tan_v * aspect;
    Vec3f origin = { 0.0f, 0.0f, 0.0f };
    
    out[0] = plane_from_point_normal((Vec3f){ 0.0f, 0.0f, cam->nearPlane }, (Vec3f){ 0.0f, 0.0f,  1.0f });
    out[1] = plane_from_point_normal((Vec3f){ 0.0f, 0.0f, cam->farPlane  }, (Vec3f){ 0.0f, 0.0f, -1.0f });
    
    out[2] = plane_from_point_normal(origin, vec3f_normalize((Vec3f){ -tan_h, 0.0f, 1.0f }));
    out[3] = plane_from_point_normal(origin, vec3f_normalize((Vec3f){  tan_h, 0.0f, 1.0f }));
    out[4] = plane_from_point_normal(origin, vec3f_normalize((Vec3f){ 0.0f, -tan_v, 1.0f }));
    out[5] = plane_from_point_normal(origin, vec3f_normalize((Vec3f){ 0.0f,  tan_v, 1.0f }));
}

bool check_renderable(const Mesh *mesh, const Camera_t *cam, Vec3f addBoundPos) {
    if (!mesh) return false;
    if (mesh->vertCount <= 0 || mesh->triCount <= 0) return false;
    
    Vec3f center = {
        ((mesh->bounds.min.x + mesh->bounds.max.x) * 0.5f) + addBoundPos.x,
        ((mesh->bounds.min.y + mesh->bounds.max.y) * 0.5f) + addBoundPos.y,
        ((mesh->bounds.min.z + mesh->bounds.max.z) * 0.5f) + addBoundPos.z
    };
    
    float dx = center.x - cam->pos.x;
    float dy = center.y - cam->pos.y;
    float dz = center.z - cam->pos.z;
    
    Vec3f extents = {
        (mesh->bounds.max.x - mesh->bounds.min.x) * 0.5f,
        (mesh->bounds.max.y - mesh->bounds.min.y) * 0.5f,
        (mesh->bounds.max.z - mesh->bounds.min.z) * 0.5f
    };
    
    for (int i = 0; i < 6; i++) {
        const Plane *p = &cam->frustum.planes[i];

        float r = extents.x * fabsf(p->normal.x) + extents.y * fabsf(p->normal.y) + extents.z * fabsf(p->normal.z);
        float d = vec3f_dot(p->normal, center) + p->distance;

        if (d < -r) return false;
    } return true;
}

void draw_bounds(Camera_t cam, Mesh *mesh, Vec3f addBoundPos) {
    if (!mesh) return;

    for (int i = 0; i < 8; i++) {
        Vec3f v = mesh->aabb[i];

        v.x += addBoundPos.x;
        v.y += addBoundPos.y;
        v.z += addBoundPos.z;

        rotateVertexInPlace(&v, cam.pos, &cam.matrix);
        Vec2i p = vert_to_screen(v, cam.focal, cam.nearPlane);

        if (p.x < 0 || p.x >= SCREEN_W || p.y < 0 || p.y >= SCREEN_H) continue;
        
        draw_rect(p.x - 2, p.y - 2, 4, 4, color_to_pixel((Color_t){255, 0, 0, 255}));
    }
}