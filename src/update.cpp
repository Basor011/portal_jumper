#include "update.h"
#include <cmath>

static void make_test_room(Room& room);
static void move_player(State& state, const Input& input, float dt);
static void update_camera(State& state);
static void add_food(State& state, int cell_x, int cell_y);
static void add_enemy(State& state, int cell_x, int cell_y, int patrol_cells, float speed);


static void add_food(State& state, int cell_x, int cell_y) {
    if (state.food_count >= max_food) return;
    float offset = (cell_size - object_size) / 2.0f;   // center the 32 px item in its 64 px cell
    state.food[state.food_count++] = {cell_x * (float)cell_size + offset,
                                      cell_y * (float)cell_size + offset, true};
}

static void add_enemy(State& state, int cell_x, int cell_y, int patrol_cells, float speed) {
    if (state.enemy_count >= max_enemies) return;
    float x = cell_x * (float)cell_size + (cell_size - object_size) / 2.0f;
    float y = cell_y * (float)cell_size + (cell_size - object_size) / 2.0f;
    state.enemies[state.enemy_count++] = {x, y, x, x + patrol_cells * (float)cell_size, speed, 1};
}

void initialize_state(State& state) {
    state = {};
    make_test_room(state.room);
    state.player_x = 2.0f * cell_size;
    state.player_y = 2.0f * cell_size;
    add_food(state, 4, 2);
    add_food(state, 9, 3);
    add_food(state, 13, 9);
    add_food(state, 8, 9);
    add_food(state, 2, 8);
    // add_enemy(state, 3, 9, 4, 80.0f);
    update_camera(state);
}


static void make_test_room(Room& room) {
    room.width = 16;
    room.height = 12;
    for (int y = 0; y < room.height; y++)
        for (int x = 0; x < room.width; x++) {
            bool border = x == 0 || y == 0 || x == room.width - 1 || y == room.height - 1;
            bool pillar_a = x == 6 && y >= 3 && y <= 7;
            bool pillar_b = x == 11 && y >= 4 && y <= 9;
            room.cells[y * room.width + x] = (border || pillar_a || pillar_b) ? WALL : FLOOR;
        }
}


static void move_player(State& state, const Input& input, float dt) {
    float dx = input.right - input.left;
    float dy = input.down - input.up;
    state.moving = dx != 0.0f || dy != 0.0f;
    if (state.moving) {
        float length = sqrtf(dx * dx + dy * dy);
        state.player_x += dx / length * player_speed * dt;
        state.player_y += dy / length * player_speed * dt;
        state.animation_time += dt;
        if (dy > 0.0f) state.direction = 0;
        else if (dy < 0.0f) state.direction = 2;
        else if (dx < 0.0f) state.direction = 1;
        else state.direction = 3;
    }
    float max_x = (float)(state.room.width * cell_size - player_width);
    float max_y = (float)(state.room.height * cell_size - player_height);
    if (state.player_x < 0.0f) state.player_x = 0.0f;
    if (state.player_y < 0.0f) state.player_y = 0.0f;
    if (state.player_x > max_x) state.player_x = max_x;
    if (state.player_y > max_y) state.player_y = max_y;
}

static void update_camera(State& state) {
    float room_width = (float)(state.room.width * cell_size);
    float room_height = (float)(state.room.height * cell_size);
    state.camera.x = state.player_x + player_width / 2.0f - view_size / 2.0f;
    state.camera.y = state.player_y + player_height / 2.0f - view_size / 2.0f;
    if (state.camera.x < 0.0f) state.camera.x = 0.0f;
    if (state.camera.y < 0.0f) state.camera.y = 0.0f;
    if (state.camera.x > room_width - view_size) state.camera.x = room_width - view_size;
    if (state.camera.y > room_height - view_size) state.camera.y = room_height - view_size;
}

static void update_enemies(State& state, float dt) {
    for (int i = 0; i < state.enemy_count; i++) {
        Enemy& enemy = state.enemies[i];
        enemy.x += enemy.direction * enemy.speed * dt;
        if (enemy.x > enemy.max_x) {
            enemy.x = enemy.max_x;
            enemy.direction = -1;
        } else if (enemy.x < enemy.min_x) {
            enemy.x = enemy.min_x;
            enemy.direction = 1;
        }
    }
}

static float distance_squared(float x1, float y1, float x2, float y2) {
    float dx = x1 - x2;
    float dy = y1 - y2;
    return dx * dx + dy * dy;
}

int find_closest_food(const State& state) {
    float player_x = state.player_x + player_width / 2.0f;
    float player_y = state.player_y + player_height / 2.0f;
    int closest = -1;
    float closest_distance = 0.0f;
    for (int i = 0; i < state.food_count; i++) {
        const Food& food = state.food[i];
        if (!food.active) continue;
        float food_x = food.x + object_size / 2.0f;
        float food_y = food.y + object_size / 2.0f;
        float distance = distance_squared(player_x, player_y, food_x, food_y);
        if (closest == -1 || distance < closest_distance) {
            closest = i;
            closest_distance = distance;
        }
    }
    return closest;
}

static void collect_food(State& state) {
    float player_x = state.player_x + player_width / 2.0f;
    float player_y = state.player_y + player_height / 2.0f;
    const float pickup_radius = 28.0f;
    for (int i = 0; i < state.food_count; i++) {
        Food& food = state.food[i];
        if (!food.active) continue;
        float food_x = food.x + object_size / 2.0f;
        float food_y = food.y + object_size / 2.0f;
        float separation = distance_squared(player_x, player_y, food_x, food_y);
        if (separation < pickup_radius * pickup_radius) {
            food.active = false;
            state.score++;
            state.pickup_time = pickup_duration;
        }
    }

}

static void check_enemies(State& state) {
    float player_x = state.player_x + player_width / 2.0f;
    float player_y = state.player_y + player_height / 2.0f;
    const float collision_radius = 31.0f;
    for (int i = 0; i < state.enemy_count; i++) {
        const Enemy& enemy = state.enemies[i];
        float enemy_x = enemy.x + object_size / 2.0f;
        float enemy_y = enemy.y + object_size / 2.0f;
        float separation = distance_squared(player_x, player_y, enemy_x, enemy_y);
        if (separation < collision_radius * collision_radius) {
            state.outcome = LOST;
            return;
        }
    }
}

void update(State& state, const Input& input, float dt) {
    if (input.restart_pressed) {
        initialize_state(state);
        return;
    }
    state.pickup_time -= dt;
    if (state.pickup_time < 0.0f) state.pickup_time = 0.0f;
    if (state.outcome != PLAYING) return;

    const float max_step = 1.0f / 120.0f;
    while (dt > 0.0f && state.outcome == PLAYING) {
        float step = dt < max_step ? dt : max_step;
        move_player(state, input, step);
        update_enemies(state, step);
        collect_food(state);
        if (state.outcome == PLAYING) check_enemies(state);
        dt -= step;
    }
    update_camera(state);
}