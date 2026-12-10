#include "update.h"
#include <cmath>
#include <random>

using Rng = std::mt19937;

static int random_int(Rng& rng, int low, int high) {
    return low + (int)(rng() % (unsigned int)(high - low + 1));
}

static float random_float(Rng& rng) {
    return (rng() & 0xFFFFFF) / 16777216.0f;
}

static float random_float(Rng& rng, float low, float high) {
    return low + (high - low) * random_float(rng);
}

template <class T>
static T clamp(T value, T low, T high) {
    return value < low ? low : (value > high ? high : value);
}

static float distance_squared(float x1, float y1, float x2, float y2) {
    float dx = x1 - x2;
    float dy = y1 - y2;
    return dx * dx + dy * dy;
}

static void add_food(State& state, int cell_x, int cell_y) {
    if (state.food_count >= max_food) return;
    float offset = (cell_size - object_size) / 2.0f;   // center the 32 px item in its 64 px cell
    state.food[state.food_count++] = {cell_x * (float)cell_size + offset,
                                      cell_y * (float)cell_size + offset, true};
}

static bool is_wall(const Room& room, int cell_x, int cell_y) {
    if (cell_x < 0 || cell_y < 0 || cell_x >= room.width || cell_y >= room.height)
        return true;   // outside
    return room.cells[cell_y * room.width + cell_x] == WALL;
}

// x, y = top left
static bool hits_wall(const Room& room, float x, float y) {
    int first_x = (int)floorf(x / cell_size);
    int last_x  = (int)floorf((x + hitbox_width - 0.001f) / cell_size); // da mogu da dodirnem
    int first_y = (int)floorf(y / cell_size);
    int last_y  = (int)floorf((y + hitbox_height - 0.001f) / cell_size);
    for (int cell_y = first_y; cell_y <= last_y; cell_y++)
        for (int cell_x = first_x; cell_x <= last_x; cell_x++)
            if (is_wall(room, cell_x, cell_y)) return true;
    return false;
}

static int count_wall_neighbors(const Room& room, int cell_x, int cell_y) {
    int count = 0;
    for (int dy = -1; dy <= 1; dy++)
        for (int dx = -1; dx <= 1; dx++) {
            if (dx == 0 && dy == 0) continue;
            if (is_wall(room, cell_x + dx, cell_y + dy)) count++;   // outside = wall
        }
    return count;
}

static void smooth_room(Room& room) {
    unsigned char next[max_room * max_room];
    for (int y = 0; y < room.height; y++)
        for (int x = 0; x < room.width; x++) {
            int index = y * room.width + x;
            int walls = count_wall_neighbors(room, x, y);
            if (walls > 4) next[index] = WALL;
            else if (walls < 4) next[index] = FLOOR;
            else next[index] = room.cells[index];
        }
    for (int y = 0; y < room.height; y++)
        for (int x = 0; x < room.width; x++) {
            bool border = x == 0 || y == 0 || x == room.width - 1 || y == room.height - 1;
            int index = y * room.width + x;
            room.cells[index] = border ? WALL : next[index];
        }
}

/// Flood fill: walls off every floor region except the biggest one.
static int keep_largest_region(Room& room) {
    int cell_count = room.width * room.height;
    int region[max_room * max_room];
    int queue[max_room * max_room];
    for (int i = 0; i < cell_count; i++) region[i] = -1;

    const int step_x[4] = {1, -1, 0, 0};
    const int step_y[4] = {0, 0, 1, -1};
    int best_region = -1, best_size = 0, region_count = 0;

    for (int start = 0; start < cell_count; start++) {
        if (room.cells[start] != FLOOR || region[start] != -1) continue;
        int head = 0, tail = 0;
        queue[tail++] = start;
        region[start] = region_count;
        while (head < tail) {
            int current = queue[head++];
            int cell_x = current % room.width;
            int cell_y = current / room.width;
            for (int d = 0; d < 4; d++) {
                int nx = cell_x + step_x[d];
                int ny = cell_y + step_y[d];
                if (nx < 0 || ny < 0 || nx >= room.width || ny >= room.height) continue;
                int neighbor = ny * room.width + nx;
                if (room.cells[neighbor] == FLOOR && region[neighbor] == -1) {
                    region[neighbor] = region_count;
                    queue[tail++] = neighbor;
                }
            }
        }
        if (tail > best_size) {
            best_size = tail;
            best_region = region_count;
        }
        region_count++;
    }
    for (int i = 0; i < cell_count; i++)
        if (room.cells[i] == FLOOR && region[i] != best_region) room.cells[i] = WALL;
    return best_size;
}

static bool try_generate_room(Room& room, unsigned int seed) {
    Rng rng(seed);
    room.width = random_int(rng, 14, 40);
    room.height = random_int(rng, 12, 32);
    for (int y = 0; y < room.height; y++)
        for (int x = 0; x < room.width; x++) {
            bool border = x == 0 || y == 0 || x == room.width - 1 || y == room.height - 1;
            bool wall = border || random_float(rng) < 0.45f;
            room.cells[y * room.width + x] = wall ? WALL : FLOOR;
        }
    for (int pass = 0; pass < 4; pass++) smooth_room(room);
    int largest = keep_largest_region(room);
    return largest >= room.width * room.height * 3 / 10;   // reject mostly empty rooms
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

static unsigned int generate_room(Room& room, unsigned int seed) {
    for (int attempt = 0; attempt < 100; attempt++)
        if (try_generate_room(room, seed + attempt)) return seed + attempt;
    make_test_room(room);
    return seed + 100;
}

// za jabuke, portale i igraca na pocetku
static bool random_free_cell(const Room& room, const unsigned char* taken,
                             Rng& rng, int& cell_x, int& cell_y) {
    for (int attempt = 0; attempt < 1000; attempt++) {
        int x = random_int(rng, 0, room.width - 1);
        int y = random_int(rng, 0, room.height - 1);
        int index = y * room.width + x;
        if (room.cells[index] == FLOOR && !taken[index]) {
            cell_x = x;
            cell_y = y;
            return true;
        }
    }
    return false;
}

static void populate_room(State& state, unsigned int seed) {
    Rng rng(seed * 7919u + 13u);
    const Room& room = state.room;
    unsigned char taken[max_room * max_room] = {};

    int floor_count = 0;
    for (int i = 0; i < room.width * room.height; i++)
        if (room.cells[i] == FLOOR) floor_count++;

    // Cells that portals should keep their distance from: the spawn and earlier portals.
    int spread_x[max_portals + 1], spread_y[max_portals + 1];
    int spread_count = 0;

    int cell_x = 1, cell_y = 1;
    if (random_free_cell(room, taken, rng, cell_x, cell_y)) {
        state.player_x = cell_x * (float)cell_size + (cell_size - player_width) / 2.0f;
        state.player_y = cell_y * (float)cell_size + (cell_size - player_height) / 2.0f;
        taken[cell_y * room.width + cell_x] = 1;
    }
    spread_x[spread_count] = cell_x;
    spread_y[spread_count] = cell_y;
    spread_count++;

    // bigger room gets more portals
    int portals_wanted = clamp(floor_count / 100, 1, max_portals);
    for (int i = 0; i < portals_wanted; i++) {
        // Best-candidate sampling: try 30 random cells, keep the one farthest from
        // everything placed so far.
        int best_x = -1, best_y = -1, best_score = -1;
        for (int candidate = 0; candidate < 30; candidate++) {
            int x, y;
            if (!random_free_cell(room, taken, rng, x, y)) continue;
            int score = 1 << 30;
            for (int k = 0; k < spread_count; k++) {
                int dx = x - spread_x[k];
                int dy = y - spread_y[k];
                int distance = dx * dx + dy * dy;
                if (distance < score) score = distance;
            }
            if (score > best_score) {
                best_score = score;
                best_x = x;
                best_y = y;
            }
        }
        if (best_x < 0) break;
        Portal& portal = state.portals[state.portal_count++];
        portal.x = best_x * (float)cell_size;
        portal.y = best_y * (float)cell_size;
        portal.destination = rng();
        taken[best_y * room.width + best_x] = 1;
        spread_x[spread_count] = best_x;
        spread_y[spread_count] = best_y;
        spread_count++;
    }

    int food_wanted = clamp(floor_count / 25, 3, max_food);
    for (int i = 0; i < food_wanted; i++)
        if (random_free_cell(room, taken, rng, cell_x, cell_y)) {
            add_food(state, cell_x, cell_y);
            taken[cell_y * room.width + cell_x] = 1;
        }
}

static void randomize_particles(State& state, unsigned int seed) {
    Rng rng(seed * 104729u + 31u);
    ParticleStyle& style = state.particle_style;

    style.wind_x = random_float(rng, -0.06f, 0.06f);
    style.count = random_int(rng, 100, max_particles);
    style.shape = random_int(rng, 0, 2);
    for (int i = 0; i < max_particles; i++) {
        Particle& particle = state.particles[i];
        particle.x = random_float(rng);
        particle.y = random_float(rng);
        particle.size = random_float(rng, 3.0f, 8.0f);
        particle.fall_speed = random_float(rng, 0.04f, 0.10f);
    }
}

static void randomize_palette(State& state, unsigned int seed) {
    Rng rng(seed * 15485863u + 17u);
    for (int i = 0; i < 3; i++) {
        state.palette.floor_color[i] = random_float(rng, 0.05f, 0.30f);   // dark floor
        state.palette.wall_color[i] = random_float(rng, 0.25f, 0.65f);    // light walls
    }
}

static void update_camera(State& state) {
    float max_x = (float)(state.room.width * cell_size - view_size);
    float max_y = (float)(state.room.height * cell_size - view_size);
    state.camera.x = clamp(state.player_x + player_width / 2.0f - view_size / 2.0f, 0.0f, max_x);
    state.camera.y = clamp(state.player_y + player_height / 2.0f - view_size / 2.0f, 0.0f, max_y);
}

static void load_room(State& state, unsigned int seed) {
    state.seed = generate_room(state.room, seed);
    state.food_count = 0;
    state.portal_count = 0;
    populate_room(state, state.seed);
    randomize_particles(state, state.seed);
    randomize_palette(state, state.seed);
    state.room_version++;
    update_camera(state);
}

static void start_game(State& state, unsigned int seed) {
    unsigned int version = state.room_version;
    state = {};
    state.room_version = version;
    load_room(state, seed);
}

void initialize_state(State& state) {
    start_game(state, 1);
}

static void move_player(State& state, const Input& input, float dt) {
    float dx = input.right - input.left;
    float dy = input.down - input.up;
    state.moving = dx != 0.0f || dy != 0.0f;
    if (!state.moving) return;

    float length = sqrtf(dx * dx + dy * dy);
    float step_x = dx / length * player_speed * dt;
    float step_y = dy / length * player_speed * dt;

    if (!hits_wall(state.room, state.player_x + step_x + hitbox_offset_x,
                               state.player_y + hitbox_offset_y))
        state.player_x += step_x;
    if (!hits_wall(state.room, state.player_x + hitbox_offset_x,
                               state.player_y + step_y + hitbox_offset_y))
        state.player_y += step_y;

    state.animation_time += dt;
    if (dy > 0.0f) state.direction = 0;
    else if (dy < 0.0f) state.direction = 2;
    else if (dx < 0.0f) state.direction = 1;
    else state.direction = 3;
}

static void update_particles(State& state, float dt) {
    for (int i = 0; i < state.particle_style.count; i++) {
        Particle& particle = state.particles[i];
        particle.x += state.particle_style.wind_x * dt;
        particle.y -= particle.fall_speed * dt;
        particle.x -= floorf(particle.x);   // wrap to 0..1
        particle.y -= floorf(particle.y);
    }
}

static bool check_portals(State& state) {
    float player_x = state.player_x + player_width / 2.0f;
    float player_y = state.player_y + player_height / 2.0f;
    const float trigger_radius = 26.0f;
    for (int i = 0; i < state.portal_count; i++) {
        float portal_x = state.portals[i].x + cell_size / 2.0f;
        float portal_y = state.portals[i].y + cell_size / 2.0f;
        if (distance_squared(player_x, player_y, portal_x, portal_y) < trigger_radius * trigger_radius) {
            unsigned int destination = state.portals[i].destination;
            load_room(state, destination);
            state.transition_time = transition_duration;
            return true;
        }
    }
    return false;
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
        if (distance_squared(player_x, player_y, food_x, food_y) < pickup_radius * pickup_radius) {
            food.active = false;
            state.score++;
            state.pickup_time = pickup_duration;
        }
    }
}

void update(State& state, const Input& input, float dt) {
    if (input.restart_pressed) {
        start_game(state, state.seed + 1);
        return;
    }
    state.time += dt;
    state.pickup_time = fmaxf(state.pickup_time - dt, 0.0f);
    state.transition_time = fmaxf(state.transition_time - dt, 0.0f);
    update_particles(state, dt);

    const float max_step = 1.0f / 120.0f;
    while (dt > 0.0f) {
        float step = dt < max_step ? dt : max_step;
        move_player(state, input, step);
        collect_food(state);
        if (check_portals(state)) break;     // new room je loaded
        dt -= step;
    }
    update_camera(state);
}