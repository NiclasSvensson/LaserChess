#include <algorithm>
#include <cstring>
#include "models.h"
#include "raymath.h"

// Where the head tilts, in the units of the turret file
const Vector3 HEAD_PIVOT = {0, 1.62f, -0.01f};

static const Surface SURFACES[MATERIAL_COUNT] = {
    {{0.36f, 0.38f, 0.41f}, 1.0f, 0.30f, {0, 0, 0}},
    {{0.02f, 0.02f, 0.02f}, 0.0f, 0.30f, {0, 0, 0}},        // Light is added when drawing
    {{0.040f, 0.045f, 0.058f}, 0.6f, 0.55f, {0, 0, 0}},
    {{0.62f, 0.65f, 0.68f}, 0.25f, 0.42f, {0, 0, 0}},
    {{0.85f, 0.22f, 0.02f}, 0.1f, 0.45f, {0, 0, 0}},
    {{0.62f, 0.70f, 0.98f}, 1.0f, 0.05f, {0.012f, 0.014f, 0.05f}},
    {{0.02f, 0.02f, 0.02f}, 0.0f, 0.30f, {0.10f, 0.95f, 1.40f}},
    {{0.02f, 0.02f, 0.02f}, 0.0f, 0.30f, {2.60f, 0.35f, 1.50f}},
};

Vector3 PlayerLight(Side side) {
    switch (side) {
        case Side::Top: return {1.0f, 0.05f, 0.07f};
        case Side::Right: return {0.05f, 1.0f, 0.18f};
        case Side::Bottom: return {0.04f, 0.28f, 1.0f};
        default: return {1.0f, 0.58f, 0.03f};
    }
}

Color PlayerColor(Side side) {
    switch (side) {
        case Side::Top: return {255, 70, 88, 255};
        case Side::Right: return {64, 230, 114, 255};
        case Side::Bottom: return {78, 145, 255, 255};
        default: return {255, 202, 58, 255};
    }
}

// Joins meshes into one, so that they can be drawn in one go
static Mesh Join(const std::vector<const Mesh*> &meshes) {
    Mesh joined = {};
    for (const Mesh* mesh : meshes) {
        joined.vertexCount += mesh->vertexCount;
        joined.triangleCount += mesh->triangleCount;
    }
    joined.vertices = static_cast<float*>(MemAlloc(3*joined.vertexCount*sizeof(float)));
    joined.normals = static_cast<float*>(MemAlloc(3*joined.vertexCount*sizeof(float)));
    joined.indices = static_cast<unsigned short*>(MemAlloc(3*joined.triangleCount*sizeof(unsigned short)));

    int vertex = 0;
    int index = 0;
    for (const Mesh* mesh : meshes) {
        std::memcpy(joined.vertices + 3*vertex, mesh->vertices, 3*mesh->vertexCount*sizeof(float));
        std::memcpy(joined.normals + 3*vertex, mesh->normals, 3*mesh->vertexCount*sizeof(float));
        for (int i = 0; i < 3*mesh->triangleCount; i++)
            joined.indices[index++] = static_cast<unsigned short>(vertex + (mesh->indices ? mesh->indices[i] : i));
        vertex += mesh->vertexCount;
    }
    UploadMesh(&joined, false);
    return joined;
}

// One part per material, from some of the meshes in a file
static std::vector<Part> JoinByMaterial(const Model &model, int first, int count) {
    std::vector<Part> parts;
    for (int material = 0; material < MATERIAL_COUNT; material++) {
        std::vector<const Mesh*> meshes;
        for (int i = first; i < first + count; i++) {
            if (model.meshMaterial[i] == material + 1)      // 0 is raylib's own material
                meshes.push_back(&model.meshes[i]);
        }
        if (!meshes.empty())
            parts.push_back({Join(meshes), material});
    }
    return parts;
}

std::vector<Part> Models::Load(const std::string &file) {
    const Model model = LoadModel((std::string(ASSET_DIR) + "/" + file).c_str());
    std::vector<Part> parts;
    if (model.materialCount > 1)
        parts = JoinByMaterial(model, 0, model.meshCount);
    else
        TraceLog(LOG_ERROR, "Failed to load %s", file.c_str());
    UnloadModel(model);
    return parts;
}

void Models::Unload(std::vector<Part> &parts) {
    for (Part &part : parts)
        UnloadMesh(part.mesh);
}

Models::Models() {
    tile = Load("models/tile.glb");
    mirror = Load("models/mirror.glb");
    pad = Load("models/pad.glb");
    back_mirror = Load("models/back_mirror.glb");
    portal = Load("models/portal.glb");

    // The file has five meshes each for the barrel, the head, the turning
    // yoke and the base, in that order
    const Model turret = LoadModel((std::string(ASSET_DIR) + "/models/laser_turret.glb").c_str());
    if (turret.meshCount == 20) {
        turret_barrel = JoinByMaterial(turret, 0, 5);
        turret_head = JoinByMaterial(turret, 5, 5);
        turret_body = JoinByMaterial(turret, 10, 10);
    } else {
        TraceLog(LOG_ERROR, "laser_turret.glb is missing or has other parts than expected");
    }
    UnloadModel(turret);

    cube = GenMeshCube(1, 1, 1);
    ball = GenMeshSphere(0.5f, 8, 10);
    rod = GenMeshCylinder(1, 1, 12);
    disc = GenMeshPlane(1, 1, 1, 1);
    ring = GenMeshTorus(0.06f, 2, 8, 40);
}

Models::~Models() {
    for (std::vector<Part>* parts : {&turret_body, &turret_head, &turret_barrel, &tile, &mirror,
                                     &pad, &back_mirror, &portal})
        Unload(*parts);
    for (Mesh mesh : {cube, ball, rod, disc, ring})
        UnloadMesh(mesh);
}

void Models::Draw(Renderer &renderer, const std::vector<Part> &parts, const Matrix &transform,
                  Vector3 light, float shade) const {
    for (const Part &part : parts) {
        Surface surface = SURFACES[part.material];
        surface.color = Vector3Scale(surface.color, shade);
        surface.emission = part.material == GLOW ? light : Vector3Scale(surface.emission, shade);
        renderer.Add(part.mesh, surface, transform);
    }
}

void Models::DrawTurret(Renderer &renderer, Side side, const TurretPose &pose) const {
    const Vector3 color = PlayerLight(side);

    // The transforms are applied from left to right
    const float size = TURRET_SCALE*pose.scale;
    const Matrix body = MatrixMultiply(
        MatrixMultiply(MatrixScale(size, size, size), MatrixRotateY(pose.yaw*DEG2RAD)),
        MatrixTranslate(pose.position.x, pose.position.y, pose.position.z)
    );
    Matrix head = MatrixTranslate(-HEAD_PIVOT.x, -HEAD_PIVOT.y, -HEAD_PIVOT.z);
    head = MatrixMultiply(head, MatrixRotateZ(pose.roll*DEG2RAD));
    head = MatrixMultiply(head, MatrixRotateX(-pose.pitch*DEG2RAD));
    head = MatrixMultiply(head, MatrixRotateY(pose.head_yaw*DEG2RAD));
    head = MatrixMultiply(head, MatrixTranslate(HEAD_PIVOT.x, HEAD_PIVOT.y, HEAD_PIVOT.z));
    head = MatrixMultiply(head, body);
    const Matrix barrel = MatrixMultiply(MatrixTranslate(0, 0, -pose.recoil), head);

    auto draw = [&](const std::vector<Part> &parts, const Matrix &transform) {
        for (const Part &part : parts) {
            Surface surface = SURFACES[part.material];
            if (part.material == ACCENT)
                surface.color = color;
            surface.color = Vector3Scale(surface.color, pose.shade);
            if (part.material == GLOW)
                surface.emission = Vector3Scale(color, pose.glow);
            renderer.Add(part.mesh, surface, transform);
        }
    };
    draw(turret_body, body);
    draw(turret_head, head);
    draw(turret_barrel, barrel);
}
