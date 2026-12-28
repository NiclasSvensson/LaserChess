#include <algorithm>
#include <cmath>
#include "renderer.h"
#include "raymath.h"
#include "rlgl.h"
#include "shaders.h"

const int SHADOW_SIZE = 2048;
const int SHADOW_SLOT = 10;
const int BLUR_LEVELS = 5;
const int MAX_LIGHTS = 12;
const Vector3 SUN_DIRECTION = {-0.45f, 0.80f, 0.40f};

static void Set(Shader shader, const char* name, float value) {
    SetShaderValue(shader, GetShaderLocation(shader, name), &value, SHADER_UNIFORM_FLOAT);
}

static void Set(Shader shader, const char* name, int value) {
    SetShaderValue(shader, GetShaderLocation(shader, name), &value, SHADER_UNIFORM_INT);
}

static void Set(Shader shader, const char* name, Vector2 value) {
    SetShaderValue(shader, GetShaderLocation(shader, name), &value, SHADER_UNIFORM_VEC2);
}

static void Set(Shader shader, const char* name, Vector3 value) {
    SetShaderValue(shader, GetShaderLocation(shader, name), &value, SHADER_UNIFORM_VEC3);
}

static void Set(Shader shader, const char* name, Matrix value) {
    SetShaderValueMatrix(shader, GetShaderLocation(shader, name), value);
}

Shader Renderer::LoadInstanced(const char* fragment) {
    Shader shader = LoadShaderFromMemory(INSTANCED_VS, fragment);
    shader.locs[SHADER_LOC_MATRIX_MODEL] = GetShaderLocationAttrib(shader, "instanceTransform");
    return shader;
}

Renderer::Renderer(int width, int height)
    : width(width), height(height), player_color({0, 0, 0}), player_direction({0, 0, 1})
{
    lit = LoadInstanced(LIT_FS);
    depth = LoadInstanced(DEPTH_FS);
    glow = LoadInstanced(GLOW_FS);
    sky = LoadShaderFromMemory(nullptr, SKY_FS);
    shrink = LoadShaderFromMemory(nullptr, SHRINK_FS);
    grow = LoadShaderFromMemory(nullptr, GROW_FS);
    tone = LoadShaderFromMemory(nullptr, TONE_FS);
    smooth = LoadShaderFromMemory(nullptr, SMOOTH_FS);
    material = LoadMaterialDefault();

    // raylib's own render textures can't hold light brighter than white
    auto load_target = [](int w, int h, int format, bool with_depth) {
        Target target{{}, w, h};
        target.texture.id = rlLoadFramebuffer();
        rlEnableFramebuffer(target.texture.id);
        target.texture.texture = {rlLoadTexture(nullptr, w, h, format, 1), w, h, 1, format};
        rlFramebufferAttach(target.texture.id, target.texture.texture.id,
                            RL_ATTACHMENT_COLOR_CHANNEL0, RL_ATTACHMENT_TEXTURE2D, 0);
        if (with_depth) {
            target.texture.depth = {rlLoadTextureDepth(w, h, true), w, h, 1, 19};
            rlFramebufferAttach(target.texture.id, target.texture.depth.id,
                                RL_ATTACHMENT_DEPTH, RL_ATTACHMENT_RENDERBUFFER, 0);
        }
        if (!rlFramebufferComplete(target.texture.id))
            TraceLog(LOG_ERROR, "Failed to create a render target");
        rlDisableFramebuffer();
        SetTextureFilter(target.texture.texture, TEXTURE_FILTER_BILINEAR);
        SetTextureWrap(target.texture.texture, TEXTURE_WRAP_CLAMP);
        return target;
    };

    scene = load_target(width, height, PIXELFORMAT_UNCOMPRESSED_R16G16B16A16, true);
    picture = load_target(width, height, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8, false);
    for (int i = 1; i <= BLUR_LEVELS; i++)
        blur.push_back(load_target(width >> i, height >> i, PIXELFORMAT_UNCOMPRESSED_R16G16B16A16, false));

    shadow_buffer = rlLoadFramebuffer();
    rlEnableFramebuffer(shadow_buffer);
    shadow_map = rlLoadTextureDepth(SHADOW_SIZE, SHADOW_SIZE, false);
    rlFramebufferAttach(shadow_buffer, shadow_map, RL_ATTACHMENT_DEPTH, RL_ATTACHMENT_TEXTURE2D, 0);
    if (!rlFramebufferComplete(shadow_buffer))
        TraceLog(LOG_ERROR, "Failed to create the shadow map");
    rlDisableFramebuffer();
}

Renderer::~Renderer() {
    for (Shader shader : {lit, depth, glow, sky, shrink, grow, tone, smooth})
        UnloadShader(shader);
    MemFree(material.maps);         // UnloadMaterial would unload a shader again
    UnloadRenderTexture(scene.texture);
    UnloadRenderTexture(picture.texture);
    for (Target &target : blur)
        UnloadRenderTexture(target.texture);
    rlUnloadTexture(shadow_map);
    rlUnloadFramebuffer(shadow_buffer);
}

void Renderer::Add(const Mesh &mesh, const Surface &s, const Matrix &transform) {
    const Key key(&mesh, s.color.x, s.color.y, s.color.z, s.metallic, s.roughness,
                  s.emission.x, s.emission.y, s.emission.z);
    solids[key].push_back(transform);
}

void Renderer::AddGlow(const Mesh &mesh, Vector3 color, const Matrix &transform, bool swirl) {
    glows.push_back({&mesh, transform, color, swirl});
}

void Renderer::AddLight(Vector3 position, Vector3 color, float reach) {
    if (lights.size() < MAX_LIGHTS)
        lights.push_back({position, color, reach});
}

void Renderer::SetPlayerLight(Vector3 color, Vector3 direction) {
    player_color = color;
    player_direction = direction;
}

void Renderer::DrawSolids(Shader shader, bool colors) {
    const int color = GetShaderLocation(shader, "baseColor");
    const int metallic = GetShaderLocation(shader, "metallic");
    const int roughness = GetShaderLocation(shader, "roughness");
    const int emission = GetShaderLocation(shader, "emission");

    material.shader = shader;
    for (const auto &[key, transforms] : solids) {
        if (colors) {
            const Vector3 base = {std::get<1>(key), std::get<2>(key), std::get<3>(key)};
            const Vector3 light = {std::get<6>(key), std::get<7>(key), std::get<8>(key)};
            SetShaderValue(shader, color, &base, SHADER_UNIFORM_VEC3);
            SetShaderValue(shader, metallic, &std::get<4>(key), SHADER_UNIFORM_FLOAT);
            SetShaderValue(shader, roughness, &std::get<5>(key), SHADER_UNIFORM_FLOAT);
            SetShaderValue(shader, emission, &light, SHADER_UNIFORM_VEC3);
        }
        DrawMeshInstanced(*std::get<0>(key), material, transforms.data(), static_cast<int>(transforms.size()));
    }
}

// Draws onto the window when there is no target
void Renderer::DrawFullscreen(Shader shader, const Target &from, const Target *to) {
    if (to)
        BeginTextureMode(to->texture);
    BeginShaderMode(shader);
    const float w = to ? to->width : width;
    const float h = to ? to->height : height;
    // Render textures are upside down
    DrawTexturePro(from.texture.texture, {0, 0, static_cast<float>(from.width), -static_cast<float>(from.height)},
                   {0, 0, w, h}, {0, 0}, 0, WHITE);
    EndShaderMode();
    if (to)
        EndTextureMode();
}

void Renderer::Render(const Camera3D &camera, float radius, float time) {
    // The shadow map: how far the sun can see
    const Vector3 sun = Vector3Normalize(SUN_DIRECTION);
    const Matrix sun_view = MatrixLookAt(Vector3Scale(sun, 2*radius), {0, 0, 0}, {0, 0, 1});
    const Matrix sun_projection = MatrixOrtho(-radius, radius, -radius, radius, 0.1, 4*radius);
    const Matrix sun_matrix = MatrixMultiply(sun_view, sun_projection);

    rlDrawRenderBatchActive();
    rlEnableFramebuffer(shadow_buffer);
    rlViewport(0, 0, SHADOW_SIZE, SHADOW_SIZE);
    rlEnableDepthTest();
    rlEnableDepthMask();
    rlDisableBackfaceCulling();
    rlClearScreenBuffers();
    Set(depth, "viewProjection", sun_matrix);
    DrawSolids(depth, false);
    rlDisableDepthTest();
    rlDisableFramebuffer();

    // The scene, starting with the sky
    const Matrix view = GetCameraMatrix(camera);
    const Matrix projection = MatrixPerspective(camera.fovy*DEG2RAD, static_cast<double>(width)/height, 0.1, 300);
    const Matrix matrix = MatrixMultiply(view, projection);

    Set(sky, "inverseViewProjection", MatrixInvert(matrix));
    Set(sky, "eye", camera.position);
    Set(sky, "playerColor", player_color);
    Set(sky, "playerDirection", player_direction);
    Set(sky, "time", time);

    BeginTextureMode(scene.texture);
    ClearBackground(BLACK);
    BeginShaderMode(sky);
    DrawTexturePro(picture.texture.texture, {0, 0, static_cast<float>(width), -static_cast<float>(height)},
                   {0, 0, static_cast<float>(width), static_cast<float>(height)}, {0, 0}, 0, WHITE);
    EndShaderMode();
    rlDrawRenderBatchActive();

    Set(lit, "viewProjection", matrix);
    Set(lit, "eye", camera.position);
    Set(lit, "sunDirection", sun);
    Set(lit, "playerColor", player_color);
    Set(lit, "playerDirection", player_direction);
    Set(lit, "shadowMatrix", sun_matrix);
    Set(lit, "lightCount", static_cast<int>(lights.size()));
    if (!lights.empty()) {
        std::vector<Vector4> positions;
        std::vector<Vector3> colors;
        for (const Light &light : lights) {
            positions.push_back({light.position.x, light.position.y, light.position.z, light.reach});
            colors.push_back(light.color);
        }
        const int count = static_cast<int>(lights.size());
        SetShaderValueV(lit, GetShaderLocation(lit, "lightPosition"), positions.data(), SHADER_UNIFORM_VEC4, count);
        SetShaderValueV(lit, GetShaderLocation(lit, "lightColor"), colors.data(), SHADER_UNIFORM_VEC3, count);
    }
    Set(lit, "shadowMap", SHADOW_SLOT);
    rlActiveTextureSlot(SHADOW_SLOT);
    rlEnableTexture(shadow_map);
    rlActiveTextureSlot(0);

    rlEnableDepthTest();
    rlEnableDepthMask();
    rlDisableBackfaceCulling();
    rlDisableColorBlend();
    DrawSolids(lit, true);

    // Glowing things are added on top, but still hidden behind solid things
    rlEnableColorBlend();
    rlSetBlendMode(RL_BLEND_ADDITIVE);
    rlDisableDepthMask();
    material.shader = glow;
    Set(glow, "viewProjection", matrix);
    Set(glow, "time", time);
    for (const Glow &item : glows) {
        Set(glow, "glowColor", item.color);
        Set(glow, "swirl", item.swirl ? 1 : 0);
        DrawMeshInstanced(*item.mesh, material, &item.transform, 1);
    }
    rlSetBlendMode(RL_BLEND_ALPHA);
    rlEnableDepthMask();
    rlDisableDepthTest();
    rlEnableBackfaceCulling();

    rlActiveTextureSlot(SHADOW_SLOT);
    rlDisableTexture();
    rlActiveTextureSlot(0);
    EndTextureMode();

    // Shrink the bright parts step by step, then add them together again
    const Target *from = &scene;
    for (Target &to : blur) {
        Set(shrink, "texel", Vector2{1.0f/from->width, 1.0f/from->height});
        Set(shrink, "threshold", from == &scene ? 1.0f : 0.0f);
        DrawFullscreen(shrink, *from, &to);
        from = &to;
    }
    for (int i = BLUR_LEVELS - 1; i > 0; i--) {
        Set(grow, "texel", Vector2{1.0f/blur[i].width, 1.0f/blur[i].height});
        BeginBlendMode(BLEND_ADDITIVE);
        DrawFullscreen(grow, blur[i], &blur[i - 1]);
        EndBlendMode();
    }

    BeginTextureMode(picture.texture);
    BeginShaderMode(tone);
    SetShaderValueTexture(tone, GetShaderLocation(tone, "bloom"), blur[0].texture.texture);
    DrawTexturePro(scene.texture.texture, {0, 0, static_cast<float>(width), -static_cast<float>(height)},
                   {0, 0, static_cast<float>(width), static_cast<float>(height)}, {0, 0}, 0, WHITE);
    EndShaderMode();
    EndTextureMode();

    Set(smooth, "texel", Vector2{1.0f/width, 1.0f/height});
    DrawFullscreen(smooth, picture, nullptr);

    solids.clear();
    glows.clear();
    lights.clear();
}
