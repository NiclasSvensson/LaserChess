#ifndef SHADERS
#define SHADERS

// Draws many copies of a mesh at once, each with its own instanceTransform
const char* const INSTANCED_VS = R"(#version 330
in vec3 vertexPosition;
in vec3 vertexNormal;
in mat4 instanceTransform;
uniform mat4 viewProjection;
out vec3 position;
out vec3 normal;
out vec3 local;
void main() {
    vec4 world = instanceTransform*vec4(vertexPosition, 1.0);
    position = world.xyz;
    normal = mat3(instanceTransform)*vertexNormal;
    local = vertexPosition;
    gl_Position = viewProjection*world;
})";

const char* const DEPTH_FS = R"(#version 330
void main() {})";

const char* const LIT_FS = R"(#version 330
in vec3 position;
in vec3 normal;
out vec4 result;

uniform vec3 baseColor;
uniform float metallic;
uniform float roughness;
uniform vec3 emission;
uniform vec3 eye;
uniform vec3 sunDirection;      // Towards the sun
uniform vec3 playerColor;       // Light from the side of the active player
uniform vec3 playerDirection;
uniform mat4 shadowMatrix;
uniform sampler2D shadowMap;
uniform int lightCount;
uniform vec4 lightPosition[12]; // w = reach
uniform vec3 lightColor[12];

// What a shiny surface would see: dark space with a large soft lamp above
vec3 surroundings(vec3 dir, float blur) {
    vec3 color = mix(vec3(0.012, 0.014, 0.03), vec3(0.20, 0.23, 0.32), smoothstep(-0.3, 1.0, dir.y));
    float lamp = dot(dir, normalize(vec3(-0.35, 0.85, 0.3)));
    color += vec3(1.5, 1.6, 1.8)*smoothstep(0.80 - 0.5*blur, 0.93 + 0.07*blur, lamp)*(1.0 - 0.9*blur);
    color += playerColor*pow(max(dot(dir, playerDirection), 0.0), 2.0)*0.7;
    return color;
}

float shadow(vec3 n) {
    vec4 p = shadowMatrix*vec4(position + n*0.04, 1.0);
    vec3 uv = p.xyz/p.w*0.5 + 0.5;
    if (uv.x < 0.0 || uv.x > 1.0 || uv.y < 0.0 || uv.y > 1.0) return 1.0;
    vec2 texel = 1.0/vec2(textureSize(shadowMap, 0));
    float lit = 0.0;
    for (int x = -1; x <= 1; x++)
        for (int y = -1; y <= 1; y++)
            lit += uv.z - 0.0012 < texture(shadowMap, uv.xy + vec2(x, y)*1.2*texel).r ? 1.0 : 0.0;
    return lit/9.0;
}

vec3 shade(vec3 n, vec3 v, vec3 l, vec3 f0, vec3 diffuse) {
    vec3 h = normalize(v + l);
    float nl = max(dot(n, l), 0.0);
    float nv = max(dot(n, v), 0.05);
    float nh = max(dot(n, h), 0.0);
    float a = roughness*roughness;
    float d = nh*nh*(a*a - 1.0) + 1.0;
    float k = (roughness + 1.0)*(roughness + 1.0)/8.0;
    float spec = a*a/(3.14159*d*d)/(4.0*(nl*(1.0 - k) + k)*(nv*(1.0 - k) + k));
    vec3 f = f0 + (1.0 - f0)*pow(1.0 - max(dot(h, v), 0.0), 5.0);
    return (diffuse/3.14159*(1.0 - f) + f*min(spec, 12.0))*nl;
}

void main() {
    vec3 n = normalize(gl_FrontFacing ? normal : -normal);
    vec3 v = normalize(eye - position);
    vec3 f0 = mix(vec3(0.04), baseColor, metallic);
    vec3 diffuse = baseColor*(1.0 - metallic);

    vec3 color = shade(n, v, sunDirection, f0, diffuse)*vec3(3.6, 3.5, 3.3)*shadow(n);

    // Light from everywhere, and reflections
    vec3 fill = mix(vec3(0.05, 0.05, 0.09), vec3(0.26, 0.29, 0.38), n.y*0.5 + 0.5);
    fill += playerColor*max(dot(n, playerDirection)*0.6 + 0.4, 0.0)*0.35;
    vec3 f = f0 + (max(vec3(1.0 - roughness), f0) - f0)*pow(1.0 - max(dot(n, v), 0.0), 5.0);
    color += diffuse*fill + f*surroundings(reflect(-v, n), roughness);

    for (int i = 0; i < lightCount; i++) {
        vec3 to = lightPosition[i].xyz - position;
        float distance = length(to);
        float fade = max(1.0 - distance/lightPosition[i].w, 0.0);
        if (fade > 0.0)
            color += shade(n, v, to/distance, f0, diffuse)*lightColor[i]*fade*fade/(0.3 + distance*distance);
    }

    result = vec4(color + emission, 1.0);
})";

// See-through light that is added on top of everything
const char* const GLOW_FS = R"(#version 330
in vec3 local;
out vec4 result;
uniform vec3 glowColor;
uniform float time;
uniform int swirl;
void main() {
    vec3 color = glowColor;
    if (swirl == 1) {
        float radius = length(local.xz)*2.0;
        if (radius > 1.0) discard;
        float angle = atan(local.z, local.x);
        float arms = sin(angle*3.0 + 9.0*radius - 7.0*time)*0.5 + 0.5;
        float rings = sin(26.0*radius + 5.0*time)*0.5 + 0.5;
        color *= 0.12 + 1.3*arms*arms*radius + 0.25*rings*radius + 1.6*pow(radius, 8.0);
    }
    result = vec4(color, 1.0);
})";

const char* const SKY_FS = R"(#version 330
in vec2 fragTexCoord;
out vec4 result;
uniform mat4 inverseViewProjection;
uniform vec3 eye;
uniform vec3 playerColor;
uniform vec3 playerDirection;
uniform float time;

float hash(vec3 p) {
    p = fract(p*vec3(0.1031, 0.1030, 0.0973));
    p += dot(p, p.yxz + 33.33);
    return fract((p.x + p.y)*p.z);
}

float noise(vec3 p) {
    vec3 i = floor(p), f = fract(p);
    f = f*f*(3.0 - 2.0*f);
    return mix(mix(mix(hash(i), hash(i + vec3(1,0,0)), f.x),
                   mix(hash(i + vec3(0,1,0)), hash(i + vec3(1,1,0)), f.x), f.y),
               mix(mix(hash(i + vec3(0,0,1)), hash(i + vec3(1,0,1)), f.x),
                   mix(hash(i + vec3(0,1,1)), hash(i + vec3(1,1,1)), f.x), f.y), f.z);
}

void main() {
    vec4 far = inverseViewProjection*vec4(fragTexCoord*2.0 - 1.0, 1.0, 1.0);
    vec3 dir = normalize(far.xyz/far.w - eye);

    float cloud = 0.55*noise(dir*2.5) + 0.3*noise(dir*6.0 + 4.0) + 0.15*noise(dir*14.0);
    cloud = smoothstep(0.38, 0.85, cloud);
    vec3 color = vec3(0.004, 0.004, 0.013) + vec3(0.014, 0.006, 0.036)*cloud;

    // The sky is lit from the side of the player whose turn it is
    float side = max(dot(normalize(dir.xz + 1e-4), playerDirection.xz)*0.5 + 0.5, 0.0);
    color += playerColor*(0.038 + 0.050*side*side)*(0.25 + 0.9*cloud);

    for (int layer = 0; layer < 2; layer++) {
        float scale = layer == 0 ? 70.0 : 130.0;
        vec3 cell = floor(dir*scale);
        float pick = hash(cell + float(layer)*17.0);
        if (pick > 0.985) {
            vec3 middle = (cell + 0.5)/scale;
            float size = distance(dir, normalize(middle))*scale;
            float twinkle = 0.7 + 0.3*sin(time*(1.0 + 3.0*hash(cell + 5.0)) + pick*900.0);
            color += vec3(0.8, 0.9, 1.0)*smoothstep(0.22, 0.0, size)*twinkle*(layer == 0 ? 1.1 : 0.6);
        }
    }
    result = vec4(color, 1.0);
})";

// Bloom: keep the brightest light, blur it by shrinking and growing the picture
const char* const SHRINK_FS = R"(#version 330
in vec2 fragTexCoord;
out vec4 result;
uniform sampler2D texture0;
uniform vec2 texel;
uniform float threshold;
void main() {
    vec3 color = texture(texture0, fragTexCoord).rgb*4.0;
    for (int x = -1; x <= 1; x += 2)
        for (int y = -1; y <= 1; y += 2)
            color += texture(texture0, fragTexCoord + vec2(x, y)*texel).rgb;
    color /= 8.0;
    float light = max(color.r, max(color.g, color.b));
    color *= max(light - threshold, 0.0)/max(light, 0.0001);
    result = vec4(min(color, vec3(30.0)), 1.0);
})";

const char* const GROW_FS = R"(#version 330
in vec2 fragTexCoord;
out vec4 result;
uniform sampler2D texture0;
uniform vec2 texel;
void main() {
    vec3 color = texture(texture0, fragTexCoord).rgb*4.0;
    for (int i = -1; i <= 1; i += 2) {
        color += texture(texture0, fragTexCoord + vec2(i, 0)*texel).rgb*2.0;
        color += texture(texture0, fragTexCoord + vec2(0, i)*texel).rgb*2.0;
        color += texture(texture0, fragTexCoord + vec2(i, i)*texel).rgb;
        color += texture(texture0, fragTexCoord + vec2(i, -i)*texel).rgb;
    }
    result = vec4(color/16.0*0.85, 1.0);
})";

// From light to screen colors
const char* const TONE_FS = R"(#version 330
in vec2 fragTexCoord;
out vec4 result;
uniform sampler2D texture0;
uniform sampler2D bloom;
void main() {
    vec3 color = texture(texture0, fragTexCoord).rgb + texture(bloom, fragTexCoord).rgb*0.55;
    vec2 middle = fragTexCoord - 0.5;
    color *= 1.0 - 0.55*dot(middle, middle);
    color = color*(2.51*color + 0.03)/(color*(2.43*color + 0.59) + 0.14);
    result = vec4(pow(clamp(color, 0.0, 1.0), vec3(1.0/2.2)), 1.0);
})";

// Smooths jagged edges (FXAA)
const char* const SMOOTH_FS = R"(#version 330
in vec2 fragTexCoord;
out vec4 result;
uniform sampler2D texture0;
uniform vec2 texel;
float luma(vec3 c) { return dot(c, vec3(0.299, 0.587, 0.114)); }
vec3 at(vec2 offset) { return texture(texture0, fragTexCoord + offset*texel).rgb; }
void main() {
    vec3 middle = at(vec2(0));
    float nw = luma(at(vec2(-1, -1))), ne = luma(at(vec2(1, -1)));
    float sw = luma(at(vec2(-1, 1))), se = luma(at(vec2(1, 1))), m = luma(middle);
    float low = min(m, min(min(nw, ne), min(sw, se)));
    float high = max(m, max(max(nw, ne), max(sw, se)));
    if (high - low < max(0.03, high*0.1)) { result = vec4(middle, 1.0); return; }
    vec2 dir = vec2(-((nw + ne) - (sw + se)), (nw + sw) - (ne + se));
    float reduce = max((nw + ne + sw + se)*0.03125, 0.0078125);
    dir = clamp(dir/(min(abs(dir.x), abs(dir.y)) + reduce), -8.0, 8.0);
    vec3 a = 0.5*(at(dir*(1.0/3.0 - 0.5)) + at(dir*(2.0/3.0 - 0.5)));
    vec3 b = a*0.5 + 0.25*(at(dir*-0.5) + at(dir*0.5));
    float l = luma(b);
    result = vec4(l < low || l > high ? a : b, 1.0);
})";

#endif
