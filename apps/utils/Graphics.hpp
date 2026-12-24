/**
 * @file Graphics.hpp
 * @author Joe Bayer (joexbayer)
 * @brief Graphics library for C++
 * @version 0.1
 * @date 2024-01-10
 * 
 * @copyright Copyright (c) 2024
 * 
 */

#ifndef __GRAPHICS_CPP_H
#define __GRAPHICS_CPP_H

#include <lib/graphics.h>
#include <colors.h>
#include <args.h>

#include <utils/Thread.hpp>

class Window {
public:
	Window(int width, int height, const char* name, int flags) {
		gfx_create_window(width, height, flags);
		gfx_set_title(name);
	}

    void drawRect(int x, int y, int width, int height, unsigned char color)
    {
        gfx_draw_rectangle(x, y, width, height, color);
    }

    void drawCircle(int x, int y, int r, unsigned char color, char fill)
    {
        gfx_draw_circle(x, y, r, color, fill);
    }

    void drawLine(int x0, int y0, int x1, int y1, unsigned char color)
    {
        gfx_draw_line(x0, y0, x1, y1, color);
    }

    void drawText(int x, int y, const char* text, unsigned char color)
    {
        gfx_draw_text(x, y, text, color);
    }

    void drawChar(int x, int y, char data, unsigned char color)
    {
        gfx_draw_char(x, y, data, color);
    }

    void drawHeaderTable(int start, int width)
    {
        drawRect(start, 0, width, 10, COLOR_FACE);

        drawRect(start+1, 1, width-1, 1, COLOR_FACE_LIGHT);
        drawRect(start+1, 1, 1, 10, COLOR_FACE_LIGHT);

        drawRect(start+1+width-2, 1, 1, 10, COLOR_FACE_SHADOW);
        drawRect(start+1, 10, width-1, 1, COLOR_FACE_SHADOW); 
        drawRect(start+1, 11, width-1, 1, COLOR_BLACK);
        drawRect(start+1, 12, width-1, 1, COLOR_FACE_LIGHT); 
    }

    void drawContouredRect(int x, int y, int width, int height) {
        drawRect(x, y, width, height, COLOR_FACE);
        
        // Top Inner Border
        drawRect(x, y, width-1, 1, COLOR_FACE_LIGHT);
        
        // Left Inner Border
        drawRect(x, y, 1, height, COLOR_FACE_LIGHT);
        
        // Right Inner Border
        drawRect(x+width-1, y, 1, height, COLOR_FACE_SHADOW);
        
        // Bottom Inner Borders
        drawRect(x, y+height-1, width-1, 1, COLOR_FACE_SHADOW);
        drawRect(x, y+height, width-1, 1, COLOR_FACE_LIGHT);
    }

    void drawContouredBox(int x, int y, int width, int height, color_t color) {
        drawRect(x, y, width, height, color);
        
        // Top Inner Border
        drawRect(x, y, width-1, 1, COLOR_FACE_LIGHT);
        
        // Left Inner Border
        drawRect(x, y, 1, height, COLOR_FACE_LIGHT);
        
        // Right Inner Border
        drawRect(x+width-1, y, 1, height, COLOR_FACE_SHADOW);
        
        // Bottom Inner Borders
        drawRect(x, y+height-1, width-1, 1, COLOR_FACE_SHADOW);
        drawRect(x, y+height, width-1, 1, COLOR_FACE_LIGHT);
    }

    void drawFormatText(int x, int y, unsigned char color, const char* fmt, ...)
    {
        va_list args;
        va_start(args, fmt);
        gfx_draw_format_text(x, y, color, fmt, args);
        va_end(args);
    }

    void drawPixel(int x, int y, unsigned char color)
    {
        gfx_draw_pixel(x, y, color);
    }

    /* Draws an image in one call, leaving the window as it is where the image is COLOR_TRANSPARENT */
    int drawImage(int x, int y, const struct image* image)
    {
        return gfx_draw_image(x, y, image);
    }
	
	void setTitle(const char* name){
		gfx_set_title(name);
	}

    void setHeader(const char* header)
    {
        gfx_set_header(header);
    }

    /**
     * Shows what's been drawn since the last event read, without reading an event, as while the app loads (#210).
     * Waits until it's shown, up to GFX_PRESENT_WAIT_MS (gfx_end_frame)
     */
    void endFrame()
    {
        gfx_end_frame();
    }

private:
	
};

#endif // __GRAPHICS!



