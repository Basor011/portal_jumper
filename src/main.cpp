#include "update.h"
#include "rendering.h"
#include <glad/gl.h>
#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>
#include <cstdio>

static GLFWwindow* open_window();
static Input read_input(GLFWwindow* window);
static void show_status(GLFWwindow* window, const State& state, double dt);

int main() {
    GLFWwindow* window = open_window();
    if (!window) return 1;
    if (!rendering_init()) {
        rendering_cleanup();
        glfwDestroyWindow(window);
        glfwTerminate();
        return 1;
    }

    State state = {};
    initialize_state(state);
    double previous = glfwGetTime();

    while (!glfwWindowShouldClose(window)) {
        double now = glfwGetTime();
        double dt = now - previous;
        previous = now;
        glfwPollEvents();
        Input input = read_input(window);

        int width, height;
        glfwGetFramebufferSize(window, &width, &height);
        if (width == 0 || height == 0) {
            glfwWaitEvents();
            previous = glfwGetTime();
            continue;
        }

        if (input.reload_pressed) rendering_reload();
        update(state, input, (float)dt);
        rendering_draw(state, width, height);
        if (input.save_pressed) rendering_save_png(RG_OUTPUT_DIR "/rezultat.png");
        show_status(window, state, dt);
        glfwSwapBuffers(window);
    }

    rendering_cleanup();
    glfwDestroyWindow(window);
    glfwTerminate();
    return 0;
}

static bool held(GLFWwindow* window, int key) {
    return glfwGetKey(window, key) == GLFW_PRESS;
}

// True only on the frame the key goes down; was_down remembers the previous frame.
static bool pressed_once(GLFWwindow* window, int key, bool& was_down) {
    bool down = held(window, key);
    bool pressed = down && !was_down;
    was_down = down;
    return pressed;
}

static Input read_input(GLFWwindow* window) {
    Input input = {};
    input.up = held(window, GLFW_KEY_UP) || held(window, GLFW_KEY_W);
    input.down = held(window, GLFW_KEY_DOWN) || held(window, GLFW_KEY_S);
    input.left = held(window, GLFW_KEY_LEFT) || held(window, GLFW_KEY_A);
    input.right = held(window, GLFW_KEY_RIGHT) || held(window, GLFW_KEY_D);

    static bool restart_down = false, reload_down = false, save_down = false;
    input.restart_pressed = pressed_once(window, GLFW_KEY_R, restart_down);
    input.reload_pressed = pressed_once(window, GLFW_KEY_F5, reload_down);
    input.save_pressed = pressed_once(window, GLFW_KEY_P, save_down);

    if (held(window, GLFW_KEY_ESCAPE)) glfwSetWindowShouldClose(window, true);
    return input;
}

// Refreshes the window title twice a second.
static void show_status(GLFWwindow* window, const State& state, double dt) {
    static double elapsed = 0;
    static int frames = 0;
    elapsed += dt;
    frames++;
    if (elapsed < 0.5) return;

    char title[160];
    snprintf(title, sizeof(title), "Seed %u - Poeni %d - %.0f FPS - WASD/strelice, R reset",
             state.seed, state.score, frames / elapsed);
    glfwSetWindowTitle(window, title);
    elapsed = 0;
    frames = 0;
}

static void on_error(int code, const char* message) {
    printf("GLFW %d: %s\n", code, message);
}

static GLFWwindow* open_window() {
    glfwSetErrorCallback(on_error);
    if (!glfwInit()) return NULL;
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
#ifdef __APPLE__
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, true);
#endif
    GLFWwindow* window = glfwCreateWindow(768, 768, "Portal jumper", NULL, NULL);
    if (!window) {
        glfwTerminate();
        return NULL;
    }
    glfwMakeContextCurrent(window);
    if (!gladLoadGL((GLADloadfunc)glfwGetProcAddress) || !GLAD_GL_VERSION_3_3) {
        printf("Potreban je OpenGL 3.3 Core.\n");
        glfwDestroyWindow(window);
        glfwTerminate();
        return NULL;
    }
    glfwSwapInterval(1);
    return window;
}