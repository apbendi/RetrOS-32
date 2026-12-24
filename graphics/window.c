/**
 * @file window.c
 * @author Joe Bayer (joexbayer)
 * @brief GFX Window API
 * @version 0.1
 * @date 2023-01-06
 * 
 * @copyright Copyright (c) 2023
 * 
 */
#include <gfx/window.h>
#include <libc.h>
#include <gfx/component.h>
#include <gfx/composition.h>
#include <gfx/theme.h>
#include <gfx/gfxlib.h>
#include <colors.h>
#include <serial.h>
#include <vbe.h>
#include <errors.h>
#include <kutils.h>
#include <math.h>

//#define __WINDOWS_95


/* prototype window ops */
static void gfx_default_click(struct window* window, int x, int y); 
static void gfx_default_mouse_down(struct window* window, int x, int y);
static void gfx_default_mouse_up(struct window* window, int x, int y);
static void gfx_default_hover(struct window* window, int x, int y);
static int gfx_window_resize(struct window* w, int width, int height);
static int gfx_window_maximize(struct window* window);

/* default window ops struct */
static struct window_ops default_window_ops = {
    .click = &gfx_default_click,
    .mousedown = &gfx_default_mouse_down,
    .mouseup = &gfx_default_mouse_up,
    .hover = &gfx_default_hover,
    .resize = &gfx_window_resize,
    .move = &kernel_gfx_set_position,
    .destroy = &gfx_destroy_window,
    .maximize = &gfx_window_maximize
};

/**
 * The title bar's buttons are squares, this far from the window's right side and from the title bar's top and bottom,
 * lines included, and with this much space between them
 */
#define GFX_WINDOW_BUTTON_INSET 3
#define GFX_WINDOW_BUTTON_SIZE (GFX_WINDOW_TITLE_HEIGHT - 2*GFX_WINDOW_BUTTON_INSET)
#define GFX_WINDOW_BUTTON_GAP 2

/* A title's space around it, clear of the title bar's stripes, and the stripes' from the window's sides */
#define GFX_WINDOW_TITLE_PADDING 8
#define GFX_WINDOW_STRIPE_INSET 6

/* The buttons' symbols, a byte for each row, its highest bit on the left */
#define GFX_WINDOW_SYMBOL_SIZE 8
static const uint8_t exit_symbol[GFX_WINDOW_SYMBOL_SIZE] =     { 0xC3, 0xE7, 0x7E, 0x3C, 0x3C, 0x7E, 0xE7, 0xC3 };
/* The minimize button's line is at the top, where only the title bar will be left, and at the bottom once it is */
static const uint8_t minimize_symbol[GFX_WINDOW_SYMBOL_SIZE] = { 0xFF, 0xFF, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 };
static const uint8_t open_symbol[GFX_WINDOW_SYMBOL_SIZE] =     { 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xFF, 0xFF };
static const uint8_t maximize_symbol[GFX_WINDOW_SYMBOL_SIZE] = { 0xFF, 0xFF, 0x81, 0x81, 0x81, 0x81, 0x81, 0xFF };
/* On a maximized window's maximize button: one window over another */
static const uint8_t restore_symbol[GFX_WINDOW_SYMBOL_SIZE] =  { 0x3F, 0x3F, 0x21, 0xFD, 0xFD, 0x87, 0x84, 0xFC };

/* default windows draw ops */
static struct window_draw_ops default_window_draw_ops = {
    .draw = &gfx_draw_window,
    .rect = &kernel_gfx_draw_rectangle,
    .textf = &kernel_gfx_draw_format_text,
    .text = &kernel_gfx_draw_text,
    .line = &kernel_gfx_draw_line,
    .circle = &kernel_gfx_draw_circle,
    .box = &kernel_gfx_draw_contoured_box,
    .image = &kernel_gfx_draw_image
};

/* Whether the window's title bar has the button. One that can't be resized has no maximize button. */
static bool_t gfx_window_has_button(struct window* window, window_button_t button)
{
    if(button == GFX_WINDOW_NO_BUTTON || HAS_FLAG(window->flags, GFX_HIDE_HEADER) || HAS_FLAG(window->flags, GFX_NO_OPTIONS)){
        return false;
    }
    return button != GFX_WINDOW_MAXIMIZE_BUTTON || window->is_resizable;
}

/* The title bar's buttons, from left to right. A window may have only some of them (gfx_window_has_button). */
#define GFX_WINDOW_BUTTONS 3
static const window_button_t title_bar_buttons[GFX_WINDOW_BUTTONS] = {
    GFX_WINDOW_MINIMIZE_BUTTON, GFX_WINDOW_MAXIMIZE_BUTTON, GFX_WINDOW_EXIT_BUTTON
};

/**
 * Where a title bar button is on the screen. Drawing and clicks both use it, so they agree. The buttons are at the title
 * bar's right end, and one the window doesn't have leaves no space.
 */
static struct gfx_rect gfx_window_button_rect(struct window* window, window_button_t button)
{
    int from_right = 0;
    for (int i = GFX_WINDOW_BUTTONS-1; i >= 0 && title_bar_buttons[i] != button; i--){
        if(gfx_window_has_button(window, title_bar_buttons[i])) from_right++;
    }

    int x = window->x + window->width - GFX_WINDOW_BUTTON_INSET - GFX_WINDOW_BUTTON_SIZE - from_right*(GFX_WINDOW_BUTTON_SIZE + GFX_WINDOW_BUTTON_GAP);
    int y = window->y + GFX_WINDOW_BUTTON_INSET;
    return (struct gfx_rect){ x, y, x + GFX_WINDOW_BUTTON_SIZE, y + GFX_WINDOW_BUTTON_SIZE };
}

/* Where the title bar's buttons start, on the screen: left of it, the title bar is for the title and for dragging */
static int gfx_window_buttons_left(struct window* window)
{
    for (int i = 0; i < GFX_WINDOW_BUTTONS; i++){
        if(gfx_window_has_button(window, title_bar_buttons[i])) return gfx_window_button_rect(window, title_bar_buttons[i]).x0;
    }
    return window->x + window->width;
}

static void gfx_draw_window_button(uint8_t* buffer, struct window* window, window_button_t button, const uint8_t* symbol)
{
    if(!gfx_window_has_button(window, button)) return;

    struct gfx_rect rect = gfx_window_button_rect(window, button);
    vesa_inner_box(buffer, rect.x0, rect.y0, GFX_WINDOW_BUTTON_SIZE-1, GFX_WINDOW_BUTTON_SIZE-1, COLOR_FACE);

    int inset = (GFX_WINDOW_BUTTON_SIZE - GFX_WINDOW_SYMBOL_SIZE) / 2;
    for (int row = 0; row < GFX_WINDOW_SYMBOL_SIZE; row++){
        for (int column = 0; column < GFX_WINDOW_SYMBOL_SIZE; column++){
            if(symbol[row] & (0x80 >> column)){
                vesa_line_horizontal(buffer, rect.x0 + inset + column, rect.y0 + inset + row, 1, COLOR_INK);
            }
        }
    }
}

/**
 * Draws the title, centered in the window, and the stripes on either side of it if the window has the keyboard. A title
 * that would run into the buttons moves left, and one that doesn't fit before them loses its end.
 */
static void gfx_draw_window_title(uint8_t* buffer, struct window* window, color_t background, color_t text, color_t light, color_t shadow)
{
    int left = window->x + GFX_WINDOW_STRIPE_INSET;
    int right = MIN(gfx_window_buttons_left(window) - GFX_WINDOW_BUTTON_INSET, window->x + window->width - GFX_WINDOW_STRIPE_INSET);

    if(window->in_focus){
        /* Pairs of lines with a row between them, as many as fit */
        int pairs = (GFX_WINDOW_TITLE_HEIGHT - 5) / 3;
        int y = window->y + (GFX_WINDOW_TITLE_HEIGHT - (pairs*3 - 1)) / 2;
        for (int i = 0; i < pairs; i++){
            vesa_line_horizontal(buffer, left, y + i*3, right - left, light);
            vesa_line_horizontal(buffer, left, y + i*3 + 1, right - left, shadow);
        }
    }

    char title[GFX_MAX_WINDOW_NAME_SIZE];
    int length = MIN((int)strlen(window->name), (right - left - 2*GFX_WINDOW_TITLE_PADDING) / 8);
    length = CLAMP(length, 0, GFX_MAX_WINDOW_NAME_SIZE - 1);
    if(length == 0) return;
    memcpy(title, window->name, length);
    title[length] = 0;

    int width = length*8 + 2*GFX_WINDOW_TITLE_PADDING;
    int x = MAX(MIN(window->x + (window->width - width)/2, right - width), left);
    vesa_fillrect(buffer, x, window->y + 2, width, GFX_WINDOW_TITLE_HEIGHT - 4, background);
    vesa_write_str(buffer, x + GFX_WINDOW_TITLE_PADDING, window->y + (GFX_WINDOW_TITLE_HEIGHT - 8)/2, title, text);
}

/* Whether x, y on the screen is on the window's grip */
static bool_t gfx_window_over_grip(struct window* window, int x, int y)
{
    int from_right = window->x + window->width - 1 - x, from_bottom = window->y + window->height - 1 - y;
    return gfx_window_has_grip(window) && from_right >= 0 && from_bottom >= 0 &&
        MAX(from_right, from_bottom) < GFX_WINDOW_GRIP_SIZE && MIN(from_right, from_bottom) < GFX_WINDOW_BORDER;
}

/**
 * Draws the grip: the corner of the border as a piece of its own, darker than the rest, with an Ink line across the
 * border at each end. It's between the border's outer and inner Ink lines, so it covers none of the content.
 */
static void gfx_draw_window_grip(uint8_t* buffer, struct window* window, color_t light, color_t shadow)
{
    int right = window->x + window->width - 1, bottom = window->y + window->height - 1;
    int left = right - GFX_WINDOW_GRIP_SIZE + 1, top = bottom - GFX_WINDOW_GRIP_SIZE + 1;
    int thickness = GFX_WINDOW_BORDER - 2;
    int inner_right = right - thickness, inner_bottom = bottom - thickness;

    vesa_fillrect(buffer, inner_right, top, thickness, GFX_WINDOW_GRIP_SIZE-1, shadow);
    vesa_fillrect(buffer, left, inner_bottom, GFX_WINDOW_GRIP_SIZE-1, thickness, shadow);

    /* Lit along the content and after each line */
    vesa_line_vertical(buffer, inner_right, top+1, inner_bottom-top, light);
    vesa_line_horizontal(buffer, left+1, inner_bottom, inner_right-left, light);
    vesa_line_horizontal(buffer, inner_right, top+1, thickness, light);
    vesa_line_vertical(buffer, left+1, inner_bottom, thickness, light);

    vesa_line_horizontal(buffer, inner_right, top, thickness, COLOR_INK);
    vesa_line_vertical(buffer, left, inner_bottom, thickness, COLOR_INK);
}

/**
 * The rectangle of the screen gfx_draw_window can draw the window into: its frame and content, or only its outline while
 * it's moved or resized. Clipped to the screen. It's never smaller than what's drawn, since the window server redraws
 * only rectangles like it (#180).
 */
struct gfx_rect gfx_window_extent(struct window* window)
{
    struct gfx_rect rect;

    if((window->is_moving.state == GFX_WINDOW_MOVING || window->resize) && !HAS_FLAG(window->flags, GFX_IS_IMMUATABLE)){
        /* As gfx_draw_window draws the outline: at the size the window gets on release, during a resize */
        int width = window->resize ? window->pending_size.width+gfx_window_frame_width(window) : window->width;
        int height = window->resize ? window->pending_size.height+gfx_window_frame_height(window) : gfx_window_shown_height(window);
        rect = (struct gfx_rect){ window->x, window->y, window->x+width, window->y+height };
    } else {
        rect = (struct gfx_rect){ window->x, window->y, window->x+window->width, window->y+gfx_window_shown_height(window) };
    }

    rect.x0 = MAX(rect.x0, 0);
    rect.y0 = MAX(rect.y0, 0);
    rect.x1 = MIN(rect.x1, vbe_info->width);
    rect.y1 = MIN(rect.y1, vbe_info->height);
    return rect;
}

/**
 * Draws the window into a screen-sized buffer, clipped to the vesa_* helpers' clip rectangle. It doesn't clear the
 * window's changed: the window manager does that as the window server takes the changes, before drawing, so a commit
 * made while the window is drawn is drawn again in the next frame.
 */
void gfx_draw_window(uint8_t* buffer, struct window* window)
{
    /* Nothing to do when the window is outside the part of the screen being redrawn (#180) */
    struct gfx_rect extent = gfx_window_extent(window);
    if(extent.x1 <= vesa_clip.x0 || extent.y1 <= vesa_clip.y0 || extent.x0 >= vesa_clip_right() || extent.y0 >= vesa_clip_bottom()){
        return;
    }

    struct gfx_theme* theme = kernel_gfx_current_theme();
    int background_color = window->in_focus ? window->color.border == 0 ? theme->window.border : window->color.border : theme->window.border;

    color_t border_light = window->color.border == 0 ? theme->window.border_accent_light : window->color.border;
    color_t border_dark = window->color.border == 0 ? theme->window.border_accent_dark : window->color.border;

    if((window->is_moving.state == GFX_WINDOW_MOVING || window->resize) && !HAS_FLAG(window->flags, GFX_IS_IMMUATABLE)){
        /* During a resize, the outline shows the size the window gets on release */
        int width = window->resize ? window->pending_size.width+gfx_window_frame_width(window) : window->width;
        int height = window->resize ? window->pending_size.height+gfx_window_frame_height(window) : gfx_window_shown_height(window);

        vesa_striped_line_horizontal(buffer, window->x, window->y, width, COLOR_INK, 2);
        vesa_striped_line_horizontal(buffer, window->x+2, window->y, width-2, COLOR_VGA_LIGHTEST_GRAY, 4);
        
        /* Bottom and right edges go on the window's last row and column, not past them, so they stay on screen */
        vesa_striped_line_horizontal(buffer, window->x, window->y+height-1, width, COLOR_INK, 2);
        vesa_striped_line_horizontal(buffer, window->x+2, window->y+height-1, width-2, COLOR_VGA_LIGHTEST_GRAY, 4);

        vesa_striped_line_vertical(buffer, window->x, window->y, height, COLOR_INK, 2);
        vesa_striped_line_vertical(buffer, window->x, window->y+2, height-2, COLOR_VGA_LIGHTEST_GRAY, 4);

        vesa_striped_line_vertical(buffer, window->x+width-1, window->y, height, COLOR_INK, 2);
        vesa_striped_line_vertical(buffer, window->x+width-1, window->y+2, height-2, COLOR_VGA_LIGHTEST_GRAY, 4);

        return;
    }

    /**
     * Copy the window's content into the screen buffer, if it isn't minimized. Only the part inside the clip rectangle
     * is copied, so a window partly off screen is cut off instead of writing past the buffer (#4). The source is
     * indexed by the window's own row and column, so the visible part stays aligned.
     *
     * A row at a time, since a pixel is a byte in both, and the window server copies every window whenever one
     * changes. A transparent window still goes pixel by pixel, leaving what's under its transparent pixels.
     */
    if(window->inner != NULL && !HAS_FLAG(window->flags, GFX_IS_HIDDEN)){
        int left = window->x+gfx_window_inner_left(window);
        int top = window->y+gfx_window_inner_top(window);
        int x_start = vesa_clip_x_start(left), x_end = vesa_clip_x_end(left+window->inner_width);
        int y_start = vesa_clip_y_start(top), y_end = vesa_clip_y_end(top+window->inner_height);
        int width = x_end - x_start;
        bool_t transparent = HAS_FLAG(window->flags, GFX_IS_TRANSPARENT);

        for (int j = y_start; j < y_end && width > 0; j++){
            uint8_t* source = window->inner + (j-top)*window->pitch + (x_start-left);
            uint8_t* dest = buffer + j*vbe_info->pitch + x_start;
            if(!transparent){
                memcpy(dest, source, width);
                continue;
            }
            for (int i = 0; i < width; i++){
                if(source[i] != COLOR_TRANSPARENT){
                    dest[i] = source[i];
                }
            }
        }
    }

    /* A window without a title bar has no frame at all */
    if(HAS_FLAG(window->flags, GFX_HIDE_HEADER)) return;

    /* The frame's edges on the screen: right and bottom are its last column and row */
    int left = window->x, top = window->y;
    int right = window->x + window->width - 1, bottom = window->y + window->height - 1;
    int title_bottom = top + GFX_WINDOW_TITLE_HEIGHT - 1;

#ifdef __WINDOWS_95
    color_t header_color = window->in_focus ? 0x1 : COLOR_VGA_DARK_GRAY;
    color_t header_text_color = window->in_focus ? 0x0f : COLOR_VGA_LIGHT_GRAY;
#else
    color_t header_color = theme->window.background;
    color_t header_text_color = window->in_focus ? COLOR_INK : COLOR_FACE_TEXT_QUIET;
#endif // __WINDOWS_95

    /* The title bar, from the line along the window's top to the one above its content */
    vesa_fillrect(buffer, left, top, window->width, GFX_WINDOW_TITLE_HEIGHT, header_color);
    vesa_line_horizontal(buffer, left, top, window->width, border_dark);
    vesa_line_horizontal(buffer, left, top+1, window->width, border_light);
    vesa_line_horizontal(buffer, left, title_bottom-1, window->width, background_color);
    vesa_line_horizontal(buffer, left, title_bottom, window->width, border_dark);

    /* Its sides, which the borders below continue. They're all there is of them when the window's minimized. */
    vesa_line_vertical(buffer, left+1, top+1, GFX_WINDOW_TITLE_HEIGHT-2, border_light);
    vesa_line_vertical(buffer, right-1, top+1, GFX_WINDOW_TITLE_HEIGHT-2, background_color);
    vesa_line_vertical(buffer, left, top, GFX_WINDOW_TITLE_HEIGHT, border_dark);
    vesa_line_vertical(buffer, right, top, GFX_WINDOW_TITLE_HEIGHT, border_dark);

    gfx_draw_window_title(buffer, window, header_color, header_text_color, border_light, background_color);

    if(!HAS_FLAG(window->flags, GFX_HIDE_BORDER) && !HAS_FLAG(window->flags, GFX_IS_HIDDEN)){
        int sides = bottom - title_bottom + 1;

        /* Each border from the outside in: Ink, then light or shadow, the face, shadow or light, and Ink around the content */
        vesa_fillrect(buffer, left, title_bottom, GFX_WINDOW_BORDER, sides, theme->window.background);
        vesa_fillrect(buffer, right-GFX_WINDOW_BORDER+1, title_bottom, GFX_WINDOW_BORDER, sides, theme->window.background);
        vesa_fillrect(buffer, left, bottom-GFX_WINDOW_BORDER+1, window->width, GFX_WINDOW_BORDER, theme->window.background);

        int inner_left = left+GFX_WINDOW_BORDER-1, inner_right = right-GFX_WINDOW_BORDER+1, inner_bottom = bottom-GFX_WINDOW_BORDER+1;
        int inner_width = inner_right - inner_left + 1, inner_height = inner_bottom - title_bottom + 1;

        /* Around the content */
        vesa_line_vertical(buffer, inner_left-1, title_bottom, inner_height, background_color);
        vesa_line_vertical(buffer, inner_right+1, title_bottom, inner_height, border_light);
        vesa_line_horizontal(buffer, inner_left, inner_bottom+1, inner_width, border_light);
        vesa_line_vertical(buffer, inner_left, title_bottom, inner_height, border_dark);
        vesa_line_vertical(buffer, inner_right, title_bottom, inner_height, border_dark);
        vesa_line_horizontal(buffer, inner_left, title_bottom, inner_width, border_dark);
        vesa_line_horizontal(buffer, inner_left, inner_bottom, inner_width, border_dark);

        /* Around the window */
        vesa_line_vertical(buffer, left+1, top+1, window->height-2, border_light);
        vesa_line_vertical(buffer, right-1, top+1, window->height-2, background_color);
        vesa_line_horizontal(buffer, left+1, bottom-1, window->width-2, background_color);
        vesa_line_vertical(buffer, left, top, window->height, border_dark);
        vesa_line_vertical(buffer, right, top, window->height, border_dark);
        vesa_line_horizontal(buffer, left, bottom, window->width, border_dark);

        if(gfx_window_has_grip(window)){
            gfx_draw_window_grip(buffer, window, COLOR_FACE_TRACK, background_color);
        }
    }

    gfx_draw_window_button(buffer, window, GFX_WINDOW_MINIMIZE_BUTTON, HAS_FLAG(window->flags, GFX_IS_HIDDEN) ? open_symbol : minimize_symbol);
    gfx_draw_window_button(buffer, window, GFX_WINDOW_MAXIMIZE_BUTTON, window->is_maximized.state ? restore_symbol : maximize_symbol);
    gfx_draw_window_button(buffer, window, GFX_WINDOW_EXIT_BUTTON, exit_symbol);
}

void gfx_window_set_resizable()
{
    $process->current->gfx_window->is_resizable = 1;
}

/**
 * @brief Limit a content size to what a resize allows.
 * Keep the title bar usable, but staying on screen wins: drawing is clipped (#4), so a window past
 * the edge would just be cut off, with its resize corner out of reach.
 * Used by both the resize outline and the resize itself, so they agree.
 */
static void gfx_window_clamp_size(struct window* w, int* width, int* height)
{
    *width = MIN(MAX(*width, GFX_WINDOW_MIN_INNER_WIDTH), vbe_info->width - w->x - gfx_window_frame_width(w));
    *height = MIN(MAX(*height, GFX_WINDOW_MIN_INNER_HEIGHT), vbe_info->height - w->y - gfx_window_frame_height(w));
}

/* under construction */
static int gfx_window_resize(struct window* w, int width, int height)
{
    /**
     * A fullscreen window's buffer is the window server's composition buffer. Resizing would free it
     * while the window server still draws into it. F10 gives the window its own buffer back first.
     */
    if(w->is_fullscreen){
        return -ERROR_INVALID_ARGUMENTS;
    }

    /* Width and height are the content's, not the window's. */
    gfx_window_clamp_size(w, &width, &height);
    if(width <= 0 || height <= 0){
        return -ERROR_INVALID_ARGUMENTS;
    }
    if(width == w->inner_width && height == w->inner_height){
        return ERROR_OK;
    }

    /**
     * Allocate new inner buffer, copy over old buffer, free old buffer, update struct.
     * Window buffers can be large, so running out of memory here keeps the old size instead of panicking.
     */
    uint8_t* new_buffer = kalloc_try(width*height);
    if(new_buffer == NULL){
        warningf("Not enough memory to resize %s to %dx%d\n", w->name, width, height);
        return -ERROR_ALLOC;
    }

    /**
     * The owner may be drawing into the buffer on its own thread. Every draw holds buffer_lock,
     * so taking it waits for a draw in progress to finish, and keeps new ones out until the swap is done.
     */
    spin_lock(&w->buffer_lock);

    uint8_t* old = w->inner;

    /**
     * kalloc doesn't clear memory. Keep the part of the old content that still fits, and clear
     * the rest the way gfx_new_window does, so until the app redraws, the window shows its
     * last frame instead of leftover memory.
     */
    uint8_t fill = HAS_FLAG(w->flags, GFX_IS_TRANSPARENT) ? 255 : 0;
    int copy_width = MIN(width, w->inner_width);
    int copy_height = MIN(height, w->inner_height);
    for(int row = 0; row < height; row++){
        uint8_t* dest = new_buffer + row*width;
        int copied = 0;
        if(row < copy_height){
            memcpy(dest, old + row*w->pitch, copy_width);
            copied = copy_width;
        }
        memset(dest + copied, fill, width - copied);
    }

    w->inner_height = height;
    w->inner_width = width;
    w->width = width + gfx_window_frame_width(w);
    w->height = height + gfx_window_frame_height(w);
    w->pitch = width;

    /* Copy over */
    w->inner = new_buffer;

    spin_unlock(&w->buffer_lock);

    struct gfx_event e = {
        .data = width,
        .data2 = height,
        .event = GFX_EVENT_RESOLUTION
    };
    gfx_push_event(w, &e);

    w->changed = 1;

    /* Safe to free: any draw that started after the unlock uses the new buffer */
    kfree(old);

    return ERROR_OK;
}

/* The title bar button at x, y on the screen */
static window_button_t gfx_window_button_at(struct window* window, int x, int y)
{
    for (int i = 0; i < GFX_WINDOW_BUTTONS; i++){
        struct gfx_rect rect = gfx_window_button_rect(window, title_bar_buttons[i]);
        if(gfx_window_has_button(window, title_bar_buttons[i]) && x >= rect.x0 && x < rect.x1 && y >= rect.y0 && y < rect.y1){
            return title_bar_buttons[i];
        }
    }
    return GFX_WINDOW_NO_BUTTON;
}

/**
 * Shows a minimized window's content again. Its title bar can be dragged to where the whole window doesn't fit, so the
 * window moves back onto the screen, or if it was maximized, back to where that puts it.
 */
static void gfx_window_unminimize(struct window* window)
{
    if(!HAS_FLAG(window->flags, GFX_IS_HIDDEN)) return;

    int y = window->is_maximized.state ? 0 : MIN(window->y, vbe_info->height - window->height);
    window->ops->move(window, window->x, MAX(y, 0));
    window->flags &= ~GFX_IS_HIDDEN;
    window->changed = 1;
}

/**
 * @brief Default handler for click event from mouse on given window: a release over it. It clicks a title bar button
 * only if the press was on that button too (pressed_button).
 *
 * @param window Window that was clicked.
 * @param x
 * @param y
 */
static void gfx_default_click(struct window* window, int x, int y)
{
    window_button_t button = gfx_window_button_at(window, x, y);
    if(button == GFX_WINDOW_NO_BUTTON || button != window->pressed_button) return;

    /* Exit button */
    if (button == GFX_WINDOW_EXIT_BUTTON) {
        dbgprintf("[GFX WINDOW] Clicked %s exit button\n", window->name);
        struct gfx_event e = {
            .data = 0,
            .data2 = 0,
            .event = GFX_EVENT_EXIT
        };
        gfx_push_event(window, &e);
        return; 
    }

    /* Minimize button */
    if (button == GFX_WINDOW_MINIMIZE_BUTTON) {
        dbgprintf("[GFX WINDOW] Clicked %s minimize button\n", window->name);
        
        /* toggle IS_HIDDEN flag */
        if(HAS_FLAG(window->flags, GFX_IS_HIDDEN)){
            gfx_window_unminimize(window);
        } else {
            window->flags |= GFX_IS_HIDDEN;
        }

        window->changed = true;
        return;
    }

    /* Full screen button */
    if (button == GFX_WINDOW_MAXIMIZE_BUTTON) {
        dbgprintf("[GFX WINDOW] Clicked %s full screen button\n", window->name);

        /* A minimized window opens, maximized, whether it was before or not */
        bool_t minimized = HAS_FLAG(window->flags, GFX_IS_HIDDEN) != 0;
        gfx_window_unminimize(window);
        if(minimized && window->is_maximized.state) return;

        if(window->is_maximized.state == 0){
            window->is_maximized.x = window->x;
            window->is_maximized.y = window->y;
            window->is_maximized.width = window->width;
            window->is_maximized.height = window->height;

            /* Set first, so it's right by the time the owner hears of its new size */
            window->is_maximized.state = 1;

            /* Without enough memory for the bigger buffer, the window stays as it is */
            if(window->ops->maximize(window) < 0){
                window->is_maximized.state = 0;
                return;
            }

        } else {
            /**
             * Back where it was, then the size it was, as gfx_window_maximize moves before it resizes: resizing keeps
             * the window on screen from where it is. Both fitted the screen when they were saved
             */
            int x = window->x, y = window->y;
            window->ops->move(window, window->is_maximized.x, window->is_maximized.y);
            window->is_maximized.state = 0;

            /* resize sets width and height, and leaves them alone if it fails */
            if(window->ops->resize(window, window->is_maximized.width-gfx_window_frame_width(window), window->is_maximized.height-gfx_window_frame_height(window)) < 0){
                window->ops->move(window, x, y);
                window->is_maximized.state = 1;
                return;
            }
        }

        /* gfx_window_resize sent the window its one GFX_EVENT_RESOLUTION */
        window->is_moving.state = GFX_WINDOW_STATIC;

        window->resize = 0;

        return;
    }

}


static void gfx_default_hover(struct window* window, int x, int y)
{
    if(window->is_moving.state == GFX_WINDOW_MOVING && !HAS_FLAG(window->flags, GFX_IS_IMMUATABLE)){

        /**
         * Keep the point where the window was grabbed under the cursor. Each axis is clamped on its own,
         * so a window pushed against an edge slides along it instead of stopping.
         * The whole window stays on screen. Drawing is clipped to the screen (#4), but a window cut off at an edge
         * can't be dragged back; #18 covers that.
         */
        window->x = MAX(MIN(x - window->is_moving.x, vbe_info->width - window->width), 0);
        window->y = MAX(MIN(y - window->is_moving.y, vbe_info->height - gfx_window_shown_height(window)), 0);

        window->changed = 1;
    }

    /**
     * Only the outline follows the cursor. Reallocating the buffer on every move fragmented the
     * small kernel heap, so gfx_default_mouse_up resizes it once, on release.
     */
    if(window->resize && window->is_resizable){
        /* By as much as the mouse has moved since it grabbed the corner, so a click that doesn't move changes nothing (#222) */
        int width = x + window->resize_from.width;
        int height = y + window->resize_from.height;
        gfx_window_clamp_size(window, &width, &height);
        if(width > 0 && height > 0){
            window->pending_size.width = width;
            window->pending_size.height = height;
            window->changed = 1;
        }
    }
}

static void gfx_default_mouse_down(struct window* window, int x, int y)
{
    window->pressed_button = gfx_window_button_at(window, x, y);

    /**
     * A maximized window stays where it is, at its size, until it's restored. Moved or resized, it would still count as
     * maximized, and its maximize button would restore it to where it was before (#237). Minimized, its title bar
     * can be moved: it opens where it was (gfx_window_unminimize).
     */
    if(window->is_maximized.state && !HAS_FLAG(window->flags, GFX_IS_HIDDEN)) return;

    /* The title bar, left of its buttons */
    if(x < gfx_window_buttons_left(window) && y < window->y + gfx_window_inner_top(window)){
        window->is_moving.state = GFX_WINDOW_MOVING;
        window->is_moving.x = x - window->x;
        window->is_moving.y = y - window->y;
    }

    if(gfx_window_over_grip(window, x, y)){
        dbgprintf("Clicked resize\n");
        window->resize = 1;

        /* Until the cursor moves, the outline shows the current size */
        window->pending_size.width = window->inner_width;
        window->pending_size.height = window->inner_height;
        window->resize_from.width = window->inner_width - x;
        window->resize_from.height = window->inner_height - y;
    }
}

/* Only called for the window that got the press, so a release anywhere ends its drag or resize. */
static void gfx_default_mouse_up(struct window* window, int x, int y)
{
    /* After the click, which the window manager sends first */
    window->pressed_button = GFX_WINDOW_NO_BUTTON;

    if(window->is_moving.state == GFX_WINDOW_MOVING){
        window->is_moving.state = GFX_WINDOW_STATIC;

        window->changed = 1;
    }

    if(window->resize){
        dbgprintf("Unclicked resize\n");
        window->resize = 0;

        /* Resize the buffer once, to the size the outline showed. Without enough memory, the window keeps its old size. */
        window->ops->resize(window, window->pending_size.width, window->pending_size.height);
        window->changed = 1;
    }
}

int kernel_gfx_window_border_color(uint8_t color)
{
    if($process->current->gfx_window == NULL) return -1;
    $process->current->gfx_window->color.border = color;

    return ERROR_OK;
}

int gfx_destroy_window(struct window* w)
{
    ERR_ON_NULL(w);

    /* First, since once the window is queued for freeing, the window server may free it at any moment */
    w->owner->gfx_window = NULL;

    /**
     * Takes the window off the screen and out of the window lists. The window server may be partway through
     * a frame that uses it, so the window server frees it and its buffer itself, at the start of its next
     * frame (#16).
     */
    gfx_composition_remove_window(w);

    return ERROR_OK;
}


static int gfx_window_maximize(struct window* window)
{
    ERR_ON_NULL(window);

    int x = window->x, y = window->y;

    /* Move first, since resizing keeps the window on screen from where it is */
    window->ops->move(window, 0, 0);

    /* From the top of the screen to the taskbar, whose top line is the window's bottom one too, so it isn't doubled */
    int height = vbe_info->height - GFX_TASKBAR_HEIGHT + 1;
    int ret = gfx_window_resize(window, vbe_info->width - gfx_window_frame_width(window), height - gfx_window_frame_height(window));
    if(ret < 0){
        window->ops->move(window, x, y);
        return ret;
    }

    window->changed = 1;

    return ERROR_OK;
}

/**
 * @brief Creates a new window and attaches it to the process who called the function.
 * Allocates the inner buffer in the processes personal memory.
 * @param width 
 * @param height 
 * @return struct window* 
 */
struct window* gfx_new_window(int width, int height, window_flag_t flags)
{
    if($process->current->gfx_window != NULL)
        return $process->current->gfx_window;

    /**
     * Apps ask for their size through a system call, which is this function, so it's checked here. A size that isn't
     * positive is refused. Any other is kept between the smallest a resize allows, which the frame fits in, and the
     * screen: so a window never draws outside its own edges, and width*height can't overflow into a buffer smaller
     * than the window, which the drawing functions would then write past. The owner gets a GFX_EVENT_RESOLUTION
     * with the size it got, if that's not the size it asked for.
     */
    if(width <= 0 || height <= 0){
        warningf("%s asked for a window of %dx%d\n", $process->current->name, width, height);
        return NULL;
    }
    int frame_width = HAS_FLAG(flags, GFX_HIDE_HEADER) ? 0 : 2*GFX_WINDOW_BORDER;
    int frame_height = HAS_FLAG(flags, GFX_HIDE_HEADER) ? 0 : GFX_WINDOW_TITLE_HEIGHT + GFX_WINDOW_BORDER;
    int asked_width = width, asked_height = height;
    width = MIN(MAX(width, GFX_WINDOW_MIN_INNER_WIDTH), vbe_info->width - frame_width);
    height = MIN(MAX(height, GFX_WINDOW_MIN_INNER_HEIGHT), vbe_info->height - frame_height);

    struct window* w = create(struct window);
    if(w == NULL){
        warningf("window is NULL\n");
        return NULL;
    }

    /* kalloc_try, so running out of memory fails the new window instead of panicking. Apps exit when they don't get one. */
    w->inner = kalloc_try(width*height);
    if(w->inner == NULL){
        warningf("Inner window is NULL\n");
        kfree(w);
        return NULL;
    }
    memset(w->inner, HAS_FLAG(flags, GFX_IS_TRANSPARENT) ? 255 : 0, width*height);
    memset(w->events.list, 0, sizeof(struct gfx_event)*GFX_MAX_EVENTS);

    w->flags = flags;

    /* Set default ops */
    w->ops = &default_window_ops;
    w->draw = &default_window_draw_ops;

    w->inner_height = height;
    w->inner_width = width;

    w->width = width + frame_width;
    w->height = height + frame_height;

    w->owner = $process->current;
    w->pitch = w->inner_width;
    w->x = 32;
    w->y = 32;

    w->changed = 1;

    w->color.border = 0;
    w->color.header = 0;
    w->color.text = 0;
    w->spinlock = 0;
    w->buffer_lock = SPINLOCK_UNLOCKED;

    w->next = NULL;

    if(flags & GFX_IS_RESIZABLE){
        w->is_resizable = 1;
    } else {
        w->is_resizable = 0;
    }
    w->resize = 0;
    w->pressed_button = GFX_WINDOW_NO_BUTTON;
    w->is_fullscreen = 0;
    w->removed = 0;
    w->next_free = NULL;
    w->pending_size.width = 0;
    w->pending_size.height = 0;
    w->resize_from.width = 0;
    w->resize_from.height = 0;
    
    w->events.head = 0;
    w->events.tail = 0;

    w->is_maximized.state = 0;
    w->is_maximized.x = 0;
    w->is_maximized.y = 0;
    w->is_maximized.width = 0;
    w->is_maximized.height = 0;

    w->is_moving.state = GFX_WINDOW_STATIC;
    /**
     * Until the owner sets a title, the window has the owner's name. That can be longer than a window's name (#182), so
     * it keeps the end of it, as __pcb_set_name does of a long path: the program's file name.
     */
    const char* owner_name = $process->current->name;
    int name_length = strlen(owner_name);
    int name_skip = MAX(name_length - (GFX_MAX_WINDOW_NAME_SIZE - 1), 0);
    memcpy(w->name, owner_name + name_skip, name_length - name_skip + 1);
    memset(w->header, 0, GFX_MAX_WINDOW_NAME_SIZE);
    w->in_focus = 0;

    dbgprintf("[Window] Created new window for %s at 0x%x: inner 0x%x (total %x - %x)\n", $process->current->name, w, w->inner, sizeof(struct window), width*height);

    $process->current->gfx_window = w;
    gfx_composition_add_window(w);

    if(width != asked_width || height != asked_height){
        warningf("%s asked for a window of %dx%d, and got %dx%d\n", $process->current->name, asked_width, asked_height, width, height);
        struct gfx_event e = {
            .data = width,
            .data2 = height,
            .event = GFX_EVENT_RESOLUTION
        };
        gfx_push_event(w, &e);
    }

    return w;
}
