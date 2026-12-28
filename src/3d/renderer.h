#ifndef RENDERER
#define RENDERER

#include <map>
#include <tuple>
#include <vector>
#include "raylib.h"

// How a surface looks. Colors are light intensities, not screen colors, and
// emission above 1 glows.
struct Surface {
    Vector3 color;
    float metallic;
    float roughness;
    Vector3 emission;
};

// Collects everything in the scene during a frame, and then draws it all with
// shadows, reflections and glow. Copies of the same mesh are drawn together.
class Renderer {
    private:
        struct Target {
            RenderTexture2D texture;
            int width;
            int height;
        };

        struct Light {
            Vector3 position;
            Vector3 color;
            float reach;
        };

        using Key = std::tuple<const Mesh*, float, float, float, float, float, float, float, float>;
        std::map<Key, std::vector<Matrix>> solids;

        struct Glow {
            const Mesh* mesh;
            Matrix transform;
            Vector3 color;
            bool swirl;
        };
        std::vector<Glow> glows;
        std::vector<Light> lights;

        int width;
        int height;
        Shader lit, depth, glow, sky, shrink, grow, tone, smooth;
        Material material;
        Target scene;               // Light intensities, before they become colors
        Target picture;             // Screen colors
        std::vector<Target> blur;   // Smaller and smaller, for the glow
        unsigned int shadow_buffer;
        unsigned int shadow_map;

        Vector3 player_color;
        Vector3 player_direction;

        Shader LoadInstanced(const char* fragment);
        void DrawSolids(Shader shader, bool colors);
        void DrawFullscreen(Shader shader, const Target &from, const Target *to);

    public:
        Renderer(int width, int height);
        ~Renderer();
        Renderer(const Renderer&) = delete;
        Renderer& operator=(const Renderer&) = delete;

        // The meshes have to stay alive until Render
        void Add(const Mesh &mesh, const Surface &surface, const Matrix &transform);
        void AddGlow(const Mesh &mesh, Vector3 color, const Matrix &transform, bool swirl = false);
        // Only the first 12 lights are used
        void AddLight(Vector3 position, Vector3 color, float reach);
        // Colored light from the side of the active player
        void SetPlayerLight(Vector3 color, Vector3 direction);

        // Radius is how far from the middle the scene reaches, for the shadows
        void Render(const Camera3D &camera, float radius, float time);
};

#endif
