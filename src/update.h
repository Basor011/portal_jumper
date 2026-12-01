#pragma once

const int view_size = 512;
const int player_width = 60;
const int player_height = 64;
const int object_size = 32;
//const int food_count = 5;
//const int enemy_count = 3;
const float player_speed = 180.0f;
const float pickup_duration = 0.8f;

const int cell_size = 64;
const int max_room = 48;
const int hitbox_width = 40;
const int hitbox_height = 40;
const int hitbox_offset_x = (player_width - hitbox_width) / 2;
const int hitbox_offset_y = (player_height - hitbox_height) / 2;


const int max_food = 32;
const int max_enemies = 8;
const int max_portals=3;




const unsigned char WALL = 0;
const unsigned char FLOOR = 1;

enum Outcome { PLAYING = 0, WON = 1, LOST = -1 };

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
    float x,y;
    unsigned int destination; //seed
};

struct Enemy {
    float x, y;
    float min_x, max_x;
    float speed;
    int direction;
};

struct Room {
    int width,height;
    unsigned char cells[max_room*max_room];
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
    Enemy enemies[max_enemies];
    int enemy_count;
    int score;
    Outcome outcome;
    unsigned int seed;
    float time;
    Portal portals[max_portals];
    int portal_count;
    unsigned int room_version;
};



void initialize_state(State& state);
void update(State& state, const Input& input, float dt);
int find_closest_food(const State& state);
