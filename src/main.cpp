#include "update.h"
#include "rendering.h"
#include <glad/gl.h>
#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>
#include <cstdio>

static GLFWwindow* open_window(int width = 768, int height = 768);
static Input read_input(GLFWwindow* window);
static void show_status(GLFWwindow* window, const State& state, double dt);int main() {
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
    rendering_upload_room(state.room);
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
        if (input.restart_pressed) rendering_upload_room(state.room);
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

static Input read_input(GLFWwindow* window) {
    Input input = {};
    input.up = glfwGetKey(window, GLFW_KEY_UP) == GLFW_PRESS
            || glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS;
    input.down = glfwGetKey(window, GLFW_KEY_DOWN) == GLFW_PRESS
              || glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS;
    input.left = glfwGetKey(window, GLFW_KEY_LEFT) == GLFW_PRESS
              || glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS;
    input.right = glfwGetKey(window, GLFW_KEY_RIGHT) == GLFW_PRESS
               || glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS;

    static bool previous_restart = false, previous_reload = false, previous_save = false;
    bool restart = glfwGetKey(window, GLFW_KEY_R) == GLFW_PRESS;
    bool reload = glfwGetKey(window, GLFW_KEY_F5) == GLFW_PRESS;
    bool save = glfwGetKey(window, GLFW_KEY_P) == GLFW_PRESS;
    input.restart_pressed = restart && !previous_restart;
    input.reload_pressed = reload && !previous_reload;
    input.save_pressed = save && !previous_save;
    previous_restart = restart;
    previous_reload = reload;
    previous_save = save;
    if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
        glfwSetWindowShouldClose(window, true);
    return input;
}

static void show_status(GLFWwindow* window, const State& state, double dt) {
    static double elapsed = 0;
    static int frames = 0;
    static float fps = 0;
    static int previous_score = -1;
    static Outcome previous_outcome = PLAYING;
    elapsed += dt;
    frames++;
    bool refresh = elapsed >= 0.5;
    if (refresh) {
        fps = (float)(frames / elapsed);
        elapsed = 0;
        frames = 0;
    }
    if (!refresh && state.score == previous_score && state.outcome == previous_outcome) return;
    char title[160];
    const char* status = "WASD/strelice, R reset";
    if (state.outcome == LOST) status = "KRAJ IGRE! R za novu igru";
    snprintf(title, sizeof(title), "Poeni %d - %.0f FPS - %s", state.score, fps, status);
    glfwSetWindowTitle(window, title);
    previous_score = state.score;
    previous_outcome = state.outcome;
}

static void on_error(int code, const char* message) {
    printf("GLFW %d: %s\n", code, message);
}

static GLFWwindow* open_window(int width, int height) {
    glfwSetErrorCallback(on_error);
    if (!glfwInit()) return NULL;
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
#ifdef __APPLE__
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, true);
#endif
    GLFWwindow* window = glfwCreateWindow(width, height, "Portal jumper", NULL, NULL);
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
