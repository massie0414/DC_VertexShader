#ifndef HUD_H
#define HUD_H

#include "vertex_shader.h"

bool hud_init(void);
void hud_background(void);
void hud_draw(const Uniforms *uniforms, bool paused);
void hud_shutdown(void);

#endif
