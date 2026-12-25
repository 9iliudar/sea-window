#pragma once
#include <stdint.h>

// Top-down, premultiplied BGRA pixels for UpdateLayeredWindow.
void renderFrame(uint32_t *pixels,int width,int height,int glass,int through);
void releaseMasks(void);
