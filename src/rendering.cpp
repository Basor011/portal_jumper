#include "rendering.h"
#include <glad/gl.h>
#include <stb_image.h>
#include <stb_image_write.h>
#include <cstddef>
#include <cstdio>
#include <cmath>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

static GLuint quad_vao = 0, quad_vbo = 0, quad_ebo = 0;
static GLuint particle_vao = 0, particle_vbo = 0;
static GLuint background_program = 0, sprite_program = 0, effect_program = 0;
static GLuint portal_program = 0, particle_program = 0, popup_program = 0;
static GLuint scene_texture = 0, old_scene_texture = 0, scene_framebuffer = 0;
static GLuint room_texture = 0;
static int viewport_x = 0, viewport_y = 0, viewport_size = view_size;

struct Textures {
    GLuint character, food;
};
static Textures textures = {};

struct SpriteDraw {
    GLuint texture;
    float x, y, width, height;
    int frame;
    bool atlas;
};

static GLuint compile_shader(GLenum type, const char* filename) {
    std::string path = std::string(RG_SHADER_DIR) + "/" + filename;
    std::ifstream file(path.c_str(), std::ios::binary);
    if (!file) { printf("Ne mogu da otvorim shader: %s\n", path.c_str()); return 0; }
    std::stringstream buffer;
    buffer << file.rdbuf();
    std::string text = buffer.str();
    const char* source = text.c_str();

    GLuint shader = glCreateShader(type);
    glShaderSource(shader, 1, &source, NULL);
    glCompileShader(shader);
    GLint ok = 0;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &ok);
    if (!ok) {
        char log[4096];
        glGetShaderInfoLog(shader, sizeof(log), NULL, log);
        printf("%s\n%s\n", path.c_str(), log);
        glDeleteShader(shader);
        return 0;
    }
    return shader;
}

static GLuint make_program(const char* vertex_file, const char* fragment_file) {
    GLuint vertex = compile_shader(GL_VERTEX_SHADER, vertex_file);
    GLuint fragment = compile_shader(GL_FRAGMENT_SHADER, fragment_file);
    if (!vertex || !fragment) {
        glDeleteShader(vertex); glDeleteShader(fragment);
        return 0;
    }
    GLuint program = glCreateProgram();
    glAttachShader(program, vertex);
    glAttachShader(program, fragment);
    glLinkProgram(program);
    glDeleteShader(vertex); glDeleteShader(fragment);
    GLint ok = 0;
    glGetProgramiv(program, GL_LINK_STATUS, &ok);
    if (!ok) {
        char log[4096];
        glGetProgramInfoLog(program, sizeof(log), NULL, log);
        printf("Povezivanje programa: %s\n", log);
        glDeleteProgram(program);
        return 0;
    }
    return program;
}

static void reload_program(GLuint& program, const char* vertex_file, const char* fragment_file) {
    GLuint replacement = make_program(vertex_file, fragment_file);
    if (replacement) {
        glDeleteProgram(program);
        program = replacement;
    }
}

static bool compile_shaders() {
    background_program = make_program("fullscreen.vert", "background.frag");
    sprite_program = make_program("sprite.vert", "sprite.frag");
    effect_program = make_program("fullscreen.vert", "effect.frag");
    portal_program = make_program("sprite.vert", "portal.frag");
    particle_program = make_program("particle.vert", "particle.frag");
    popup_program = make_program("sprite.vert", "popup.frag");
    return background_program && sprite_program && effect_program && portal_program
        && particle_program && popup_program;
}

static void init_quad() {
    float vertices[] = {
        // x, y, u, v
        -1.0f, -1.0f, 0.0f, 0.0f,
         1.0f, -1.0f, 1.0f, 0.0f,
         1.0f,  1.0f, 1.0f, 1.0f,
        -1.0f,  1.0f, 0.0f, 1.0f
    };
    unsigned int indices[] = {0, 1, 2, 0, 2, 3};
    glGenVertexArrays(1, &quad_vao);
    glGenBuffers(1, &quad_vbo);
    glGenBuffers(1, &quad_ebo);
    glBindVertexArray(quad_vao);
    glBindBuffer(GL_ARRAY_BUFFER, quad_vbo);
    glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, quad_ebo);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(indices), indices, GL_STATIC_DRAW);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void*)(2 * sizeof(float)));
    glEnableVertexAttribArray(1);
}

static void init_particles() {
    glGenVertexArrays(1, &particle_vao);
    glGenBuffers(1, &particle_vbo);
    glBindVertexArray(particle_vao);
    glBindBuffer(GL_ARRAY_BUFFER, particle_vbo);
    glBufferData(GL_ARRAY_BUFFER, sizeof(Particle) * max_particles, NULL, GL_DYNAMIC_DRAW);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, sizeof(Particle), (void*)offsetof(Particle, x));
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 1, GL_FLOAT, GL_FALSE, sizeof(Particle), (void*)offsetof(Particle, size));
    glEnableVertexAttribArray(1);
}

static void set_nearest_clamp() {
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
}

// pixels may be NULL for an empty texture (the scene textures).
static GLuint make_texture(int width, int height, const unsigned char* pixels) {
    GLuint texture = 0;
    glGenTextures(1, &texture);
    glBindTexture(GL_TEXTURE_2D, texture);
    set_nearest_clamp();
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, width, height, 0,
                 GL_RGBA, GL_UNSIGNED_BYTE, pixels);
    return texture;
}

static void make_food_pixels(unsigned char* pixels) {
    for (int y = 0; y < 32; ++y)
        for (int x = 0; x < 32; ++x) {
            int i = (y * 32 + x) * 4;
            float dx = x - 15.5f;
            float dy = y - 17.0f;
            float distance = sqrtf(dx * dx + dy * dy);
            bool fruit = distance < 11.5f;
            bool stem = x >= 15 && x <= 16 && y >= 2 && y <= 9;
            bool leaf = x >= 17 && x <= 25 && y >= 5 && y <= 8 && x + y < 32;
            unsigned char green = 0;
            if (fruit) {
                float highlight = 12.0f - distance;
                green = (unsigned char)(114.0f + 7.0f * highlight);
            }
            pixels[i] = fruit ? 238 : 0;
            pixels[i + 1] = green;
            pixels[i + 2] = fruit ? 34 : 0;
            pixels[i + 3] = fruit || stem || leaf ? 255 : 0;
            if (stem || leaf) {
                pixels[i] = 42;
                pixels[i + 1] = 160;
                pixels[i + 2] = 65;
            }
        }
}

static bool load_textures() {
    const char* path = RG_ASSET_DIR "/character.png";
    int width, height, channels;
    unsigned char* pixels = stbi_load(path, &width, &height, &channels, 4);
    if (!pixels) {
        printf("%s: %s\n", path, stbi_failure_reason());
        return false;
    }
    if (width != 600 || height != 256) {
        printf("Sprite sheet mora biti 600 x 256.\n");
        stbi_image_free(pixels);
        return false;
    }
    textures.character = make_texture(width, height, pixels);
    stbi_image_free(pixels);

    unsigned char generated[32 * 32 * 4];
    make_food_pixels(generated);
    textures.food = make_texture(32, 32, generated);
    return true;
}

static bool load_resources() {
    init_quad();
    init_particles();
    glEnable(GL_PROGRAM_POINT_SIZE);
    if (!load_textures()) return false;
    scene_texture = make_texture(view_size, view_size, NULL);
    old_scene_texture = make_texture(view_size, view_size, NULL);
    glGenFramebuffers(1, &scene_framebuffer);
    glBindFramebuffer(GL_FRAMEBUFFER, scene_framebuffer);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0,
                           GL_TEXTURE_2D, scene_texture, 0);
    bool complete = glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE;
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    if (!complete) printf("Ne mogu da napravim framebuffer.\n");
    return complete;
}

bool rendering_init() {
    return compile_shaders() && load_resources();
}

static void begin_scene_pass() {
    glBindFramebuffer(GL_FRAMEBUFFER, scene_framebuffer);
    glViewport(0, 0, view_size, view_size);
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_BLEND);
    glClearColor(0.05f, 0.08f, 0.12f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);
}

// The room layout is a width x height texture on unit 1, one red byte per cell.
static void upload_room(const Room& room) {
    if (!room_texture) glGenTextures(1, &room_texture);
    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D, room_texture);
    set_nearest_clamp();
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_R8, room.width, room.height, 0,
                 GL_RED, GL_UNSIGNED_BYTE, room.cells);
    glActiveTexture(GL_TEXTURE0);
}

// Called when a new room starts: scene_framebuffer still holds the last frame of the old one.
static void remember_old_scene() {
    glBindFramebuffer(GL_READ_FRAMEBUFFER, scene_framebuffer);
    glBindTexture(GL_TEXTURE_2D, old_scene_texture);
    glCopyTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, 0, 0, view_size, view_size);
    glBindFramebuffer(GL_READ_FRAMEBUFFER, 0);
}

static void draw_background(const State& state) {
    glUseProgram(background_program);
    glUniform2f(glGetUniformLocation(background_program, "uCamera"),
                state.camera.x, state.camera.y);
    glUniform1i(glGetUniformLocation(background_program, "uRoom"), 1);   // texture unit 1
    glUniform2i(glGetUniformLocation(background_program, "uRoomSize"),
                state.room.width, state.room.height);
    glUniform3fv(glGetUniformLocation(background_program, "uFloorColor"), 1, state.palette.floor_color);
    glUniform3fv(glGetUniformLocation(background_program, "uWallColor"), 1, state.palette.wall_color);
    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D, room_texture);
    glBindVertexArray(quad_vao);
    glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0);
    glActiveTexture(GL_TEXTURE0);
}

static void draw_sprite(SpriteDraw sprite, const State& state) {
    glUseProgram(sprite_program);
    glUniform2f(glGetUniformLocation(sprite_program, "uWorld"), sprite.x, sprite.y);
    glUniform2f(glGetUniformLocation(sprite_program, "uCamera"),
                state.camera.x, state.camera.y);
    glUniform2f(glGetUniformLocation(sprite_program, "uSize"),
                sprite.width, sprite.height);
    glUniform1i(glGetUniformLocation(sprite_program, "uFrame"), sprite.frame);
    glUniform1i(glGetUniformLocation(sprite_program, "uAtlas"), sprite.atlas ? 1 : 0);
    glUniform1f(glGetUniformLocation(sprite_program, "uTime"), state.animation_time);
    glUniform1i(glGetUniformLocation(sprite_program, "uImage"), 0);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, sprite.texture);
    glBindVertexArray(quad_vao);
    glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0);
}

static void draw_food(const State& state) {
    for (int i = 0; i < state.food_count; ++i) {
        const Food& food = state.food[i];
        if (food.active)
            draw_sprite({textures.food, food.x, food.y, (float)object_size, (float)object_size, 0, false}, state);
    }
}

static void draw_character(const State& state) {
    int frame = 0;
    if (state.moving) frame = (int)(state.animation_time * 8.0f) % 10;
    int atlas_frame = state.direction * 10 + frame;
    draw_sprite({textures.character, state.player_x, state.player_y,
                 (float)player_width, (float)player_height, atlas_frame, true}, state);
}

static void draw_portals(const State& state) {
    glUseProgram(portal_program);
    glUniform2f(glGetUniformLocation(portal_program, "uCamera"), state.camera.x, state.camera.y);
    glUniform2f(glGetUniformLocation(portal_program, "uSize"), (float)cell_size, (float)cell_size);
    glUniform1f(glGetUniformLocation(portal_program, "uTime"), state.time);
    glUniform3f(glGetUniformLocation(portal_program, "uColor"), 0.70f, 0.35f, 1.0f);
    glBindVertexArray(quad_vao);
    for (int i = 0; i < state.portal_count; i++) {
        glUniform2f(glGetUniformLocation(portal_program, "uWorld"),
                    state.portals[i].x, state.portals[i].y);
        glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0);
    }
}

static void draw_particles(const State& state) {
    const ParticleStyle& style = state.particle_style;
    glUseProgram(particle_program);
    glUniform2f(glGetUniformLocation(particle_program, "uCamera"),
                state.camera.x / view_size, state.camera.y / view_size);
    glUniform3fv(glGetUniformLocation(particle_program, "uTint"), 1, state.palette.wall_color);
    glUniform1i(glGetUniformLocation(particle_program, "uShape"), style.shape);
    glBindVertexArray(particle_vao);
    glBindBuffer(GL_ARRAY_BUFFER, particle_vbo);
    glBufferSubData(GL_ARRAY_BUFFER, 0, sizeof(Particle) * style.count, state.particles);
    glDrawArrays(GL_POINTS, 0, style.count);
}

static void draw_pickup_popup(const State& state) {
    if (state.pickup_time <= 0.0f) return;
    float glow = state.pickup_time / pickup_duration;   // 1 -> 0
    glUseProgram(popup_program);
    glUniform2f(glGetUniformLocation(popup_program, "uWorld"),
                state.player_x + player_width / 2.0f - 30.0f,
                state.player_y - 36.0f - 24.0f * (1.0f - glow));   // floats upward
    glUniform2f(glGetUniformLocation(popup_program, "uCamera"), state.camera.x, state.camera.y);
    glUniform2f(glGetUniformLocation(popup_program, "uSize"), 60.0f, 36.0f);
    glUniform1f(glGetUniformLocation(popup_program, "uAlpha"), glow);
    glBindVertexArray(quad_vao);
    glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0);
}

// Draws the scene texture to the window, as a centered square.
static void show_scene(const State& state, int width, int height) {
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    viewport_size = width < height ? width : height;
    viewport_x = (width - viewport_size) / 2;
    viewport_y = (height - viewport_size) / 2;
    glViewport(0, 0, width, height);
    glClearColor(0.04f, 0.06f, 0.12f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);
    glViewport(viewport_x, viewport_y, viewport_size, viewport_size);
    glUseProgram(effect_program);
    float player_x = state.player_x + player_width / 2.0f - state.camera.x;
    float player_y = state.player_y + player_height / 2.0f - state.camera.y;
    // UV koordinate ekrana imaju Y osu usmerenu nagore.
    glUniform2f(glGetUniformLocation(effect_program, "uPlayerPosition"),
                player_x / view_size, 1.0f - player_y / view_size);
    glUniform1f(glGetUniformLocation(effect_program, "uPickupGlow"),
                state.pickup_time / pickup_duration);
    glUniform1i(glGetUniformLocation(effect_program, "uImage"), 0);
    glUniform1i(glGetUniformLocation(effect_program, "uOldImage"), 1);
    glUniform1f(glGetUniformLocation(effect_program, "uTransition"),
                1.0f - state.transition_time / transition_duration);
    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D, old_scene_texture);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, scene_texture);
    glBindVertexArray(quad_vao);
    glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0);
}

void rendering_draw(const State& state, int width, int height) {
    static unsigned int uploaded_room_version = 0xffffffffu;
    if (state.room_version != uploaded_room_version) {
        remember_old_scene();
        upload_room(state.room);
        uploaded_room_version = state.room_version;
    }
    begin_scene_pass();
    draw_background(state);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    draw_portals(state);
    draw_food(state);
    draw_character(state);
    draw_particles(state);
    draw_pickup_popup(state);
    glDisable(GL_BLEND);
    show_scene(state, width, height);
}

void rendering_reload() {
    reload_program(background_program, "fullscreen.vert", "background.frag");
    reload_program(sprite_program, "sprite.vert", "sprite.frag");
    reload_program(effect_program, "fullscreen.vert", "effect.frag");
    reload_program(portal_program, "sprite.vert", "portal.frag");
    reload_program(particle_program, "particle.vert", "particle.frag");
    reload_program(popup_program, "sprite.vert", "popup.frag");
}

void rendering_cleanup() {
    glDeleteProgram(background_program);
    glDeleteProgram(sprite_program);
    glDeleteProgram(effect_program);
    glDeleteProgram(portal_program);
    glDeleteProgram(particle_program);
    glDeleteProgram(popup_program);
    glDeleteTextures(1, &textures.character);
    glDeleteTextures(1, &textures.food);
    glDeleteTextures(1, &scene_texture);
    glDeleteTextures(1, &old_scene_texture);
    glDeleteTextures(1, &room_texture);
    glDeleteFramebuffers(1, &scene_framebuffer);
    glDeleteBuffers(1, &particle_vbo);
    glDeleteVertexArrays(1, &particle_vao);
    glDeleteBuffers(1, &quad_ebo);
    glDeleteBuffers(1, &quad_vbo);
    glDeleteVertexArrays(1, &quad_vao);
}

bool rendering_save_png(const char* path) {
    std::vector<unsigned char> pixels((size_t)viewport_size * viewport_size * 4);
    glPixelStorei(GL_PACK_ALIGNMENT, 1);
    glReadBuffer(GL_BACK);
    glReadPixels(viewport_x, viewport_y, viewport_size, viewport_size,
                 GL_RGBA, GL_UNSIGNED_BYTE, pixels.data());
    stbi_flip_vertically_on_write(1);
    int ok = stbi_write_png(path, viewport_size, viewport_size, 4,
                            pixels.data(), viewport_size * 4);
    stbi_flip_vertically_on_write(0);
    printf("%s: %s\n", ok ? "Sacuvano" : "Ne mogu da sacuvam", path);
    return ok != 0;
}