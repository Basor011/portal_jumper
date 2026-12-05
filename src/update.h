#pragma once

const int view_size = 512;
const int cell_size = 64;
const int max_room = 48;

const int player_width = 60;
const int player_height = 64;
const float player_speed = 180.0f;
const int hitbox_width = 40;
const int hitbox_height = 40;
const int hitbox_offset_x = (player_width - hitbox_width) / 2;
const int hitbox_offset_y = (player_height - hitbox_height) / 2;

const int object_size = 32;
const int max_food = 32;
const int max_portals = 3;
const int max_particles = 400;

const float pickup_duration = 0.8f;
const float transition_duration = 0.9f;

const unsigned char WALL = 0;
const unsigned char FLOOR = 1;

struct Input {
    bool up, down, left, right;
    bool restart_pressed, reload_pressed, save_pressed;
};

struct Camera {
    float x, y;
};

struct Food {
    float x, y;
    bool active;
};

struct Portal {
    float x, y;
    unsigned int destination;   // seed room u portalu
};

struct Particle {
    float x, y, size, fall_speed;
};

struct ParticleStyle {
    float wind_x;
    int count;
    int shape;   // 0 circle, 1 square, 2 diamond
};

struct Room {
    int width, height;
    unsigned char cells[max_room * max_room];
};

struct Palette {
    float floor_color[3];
    float wall_color[3];
};

struct State {
    float player_x, player_y;
    float animation_time;
    float pickup_time;
    int direction;
    bool moving;
    Camera camera;
    Room room;
    Food food[max_food];
    int food_count;
    int score;
    unsigned int seed;
    float time;
    Portal portals[max_portals];
    int portal_count;
    unsigned int room_version;
    ParticleStyle particle_style;
    Particle particles[max_particles];
    Palette palette;
    float transition_time;
};

void initialize_state(State& state);
void update(State& state, const Input& input, float dt);