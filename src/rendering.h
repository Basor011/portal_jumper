#pragma once
#include "update.h"

bool rendering_init();
void rendering_draw(const State& state, int width, int height);
void rendering_reload();
bool rendering_save_png(const char* path);
void rendering_cleanup();
void rendering_upload_room(const Room& room);