#ifndef __WINDOW_H
#define __WINDOW_H

#include <stdint.h>
#include <image.h>
#include <gfx/events.h>
struct window;
#include <gfx/component.h>
#include <terminal.h>
#include <pcb.h>
#include <colors.h>
#include <sync.h>
#include <kutils.h>

#define GFX_MAX_WINDOW_NAME_SIZE 20
/**
 * A window's frame, drawn within its x, y, width and height, around its content: the title bar above it, and borders
 * at the sides and below. Each includes the lines at its edges. A window without a title bar has no frame. Use the
 * functions below, which know that, rather than these sizes.
 */
#define GFX_WINDOW_TITLE_HEIGHT 20
#define GFX_WINDOW_BORDER 5
/**
 * The grip in the bottom right corner of a window that can be resized: a triangle whose sides along the window's edges
 * are this long. It covers the content's corner too, by gfx_window_grip_inner of its last column and row.
 */
#define GFX_WINDOW_GRIP_SIZE 20
/* Smallest content a window can have, leaving room for the title bar's buttons and drag area */
#define GFX_WINDOW_MIN_INNER_WIDTH 112
#define GFX_WINDOW_MIN_INNER_HEIGHT 32
#define GFX_MAX_EVENTS 10

#define WINDOW_GET_PIXEL(w, x, y) w->inner[x + y * w->pitch]

/* A rectangle of the screen, from x0, y0 up to x1, y1, not including them. Empty when x1 <= x0 or y1 <= y0. */
struct gfx_rect {
    int x0, y0, x1, y1;
};

typedef enum window_states {
    GFX_WINDOW_MOVING,
    GFX_WINDOW_STATIC
} window_state_t;

/* The buttons on a window's title bar */
typedef enum window_buttons {
    GFX_WINDOW_NO_BUTTON,
    GFX_WINDOW_EXIT_BUTTON,
    GFX_WINDOW_MINIMIZE_BUTTON,
    GFX_WINDOW_MAXIMIZE_BUTTON
} window_button_t;

typedef enum window_flags {
    GFX_IS_RESIZABLE = 1 << 0,
    GFX_IS_IMMUATABLE = 1 << 1,
    GFX_IS_MOVABLE = 1 << 2,
    GFX_IS_TRANSPARENT = 1 << 3,
    GFX_IS_HIDDEN = 1 << 4,
    GFX_HIDE_HEADER = 1 << 5,
    GFX_HIDE_BORDER = 1 << 6,
    GFX_NO_OPTIONS = 1 << 7,
    /* The window gets a GFX_EVENT_PRESS_OUTSIDE for each press that isn't on it */
    GFX_NOTIFY_OUTSIDE_PRESS = 1 << 8,
    /* The window never gets the keyboard, even in front: it stays with the frontmost window that can take it */
    GFX_NO_FOCUS = 1 << 9,
} window_flag_t;

/* window ops */
struct window_ops {
    void (*click)(struct window*, int x, int y);
    void (*hover)(struct window*, int x, int y);
    void (*mousedown)(struct window*, int x, int y);
    void (*mouseup)(struct window*, int x, int y);
    int (*resize)(struct window*, int width, int height);
    void (*move)(struct window*, int x, int y);
    int (*destroy)(struct window*);
    int (*maximize)(struct window*);
};

/* window draw ops */
struct window_draw_ops {
    void (*draw)(uint8_t*, struct window*);
    int (*rect)(struct window*, int x, int y, int width, int height, color_t color);
    int (*textf)(struct window*, int x, int y, color_t color, const char* fmt, ...);
    int (*text)(struct window*, int x, int y, const char* text, color_t color);
    void (*line)(struct window*, int x1, int y1, int x2, int y2, color_t color);
    void (*circle)(struct window*, int x, int y, int radius, color_t color, bool_t fill);
    int (*box)(struct window*, int x, int y, int width, int height, color_t color);
    int (*image)(struct window*, int x, int y, const struct image* image);
};

struct window {
    struct window* next;

    char name[GFX_MAX_WINDOW_NAME_SIZE];
    char header[GFX_MAX_WINDOW_NAME_SIZE];

    /* TODO: create proper buttons */
    char buttons[5][GFX_MAX_WINDOW_NAME_SIZE];
    
    /* Where the window is on the screen, and its size, frame included. inner_width and inner_height are its content's. */
    uint16_t x, y;
    uint16_t width, height, inner_width, inner_height;
    uint16_t pitch;

    /* draw ops */
    struct window_draw_ops* draw;

    /* ops */
    struct window_ops* ops;

    struct {
        struct gfx_event list[GFX_MAX_EVENTS];
        uint8_t head;
        uint8_t tail;
    } events;

    struct {
        uint8_t border;
        uint8_t header;
        uint8_t text;
    } color;

    /* While moving, where the window was grabbed, relative to x and y. y is negative on the frame drawn above y. */
    struct {
        char state;
        int16_t x;
        int16_t y;
    } is_moving; 

    /* Pointer to inner memory where applications draw. */
    uint8_t* inner;
    uint8_t is_resizable;
    uint8_t resize;

    /**
     * The title bar button the press was on, a window_button_t, until its release. A button acts only on a release
     * over the one pressed, so a drag from the content or another button that ends on it does nothing.
     */
    uint8_t pressed_button;

    /* Set while F10 has the window fullscreen. inner is then the window server's composition buffer, which must not be replaced or freed. */
    uint8_t is_fullscreen;

    /**
     * Set when the window is destroyed and taken out of the window lists. The window server frees it at the start
     * of its next frame, since it may still hold a pointer from the current one (#16). Until then it must not be
     * put back in a list or kept anywhere. next_free links the windows waiting to be freed.
     */
    uint8_t removed;
    struct window* next_free;

    /* Content size the outline shows during a resize. The buffer is only resized to it on release. */
    struct {
        uint16_t width;
        uint16_t height;
    } pending_size;

    /* While resizing, how much bigger the content was than the mouse's position on the screen when it was grabbed */
    struct {
        int width;
        int height;
    } resize_from;

    struct pcb* owner;
    spinlock_t spinlock;

    /**
     * Held while drawing into inner or replacing it. Drawing runs on the owner's thread and resizing
     * on the window server's, so this keeps a resize from swapping the buffer in the middle of a draw.
     */
    spinlock_t buffer_lock;

    /* Whether the window has the keyboard, which its title bar shows. Set by the window manager (__wm_update_focus). */
    byte_t in_focus;
    
    /* Where the window was, and its size, before it was maximized, to restore it to */
    struct {
        uint16_t x;
        uint16_t y;
        uint16_t width;
        uint16_t height;
        byte_t state;
    } is_maximized;

    /* window_flag_t */
    uint16_t flags;
    char changed;

    /**
     * Where the window server last drew the window, its extent then (#180). When the window changes, that's redrawn
     * along with its extent now, so a moved or shrunk window leaves nothing behind. Empty until it's first drawn.
     * Only the window server writes it, with interrupts off.
     */
    struct gfx_rect drawn;

    /**
     * Set while a frame is partway drawn into the window: from an app's first draw call to the event read or sleep
     * that ends its frame, or through a terminal's commit (gfx_frame_begin, gfx_frame_end). The window server shows
     * the window only once it's clear, so a half-drawn frame never reaches the screen, unless the frame takes longer
     * than WS_FRAME_MAX_MS. drawing_since is when it began, which the window server moves on each time it shows one
     * that long.
     */
    bool_t drawing;
    uint32_t drawing_since;

    /**
     * The app thread that ended its frame by reading an event, waiting until the window server has shown it, so it
     * doesn't start its next frame while the window server copies this one (gfx_present). NULL when none is.
     */
    struct pcb* presenter;
};


struct window* gfx_new_window(int width, int height, window_flag_t flags);

/* Where a window's content starts, from its x and y */
static inline int gfx_window_inner_left(const struct window* w)
{
    return HAS_FLAG(w->flags, GFX_HIDE_HEADER) ? 0 : GFX_WINDOW_BORDER;
}

static inline int gfx_window_inner_top(const struct window* w)
{
    return HAS_FLAG(w->flags, GFX_HIDE_HEADER) ? 0 : GFX_WINDOW_TITLE_HEIGHT;
}

/* How much bigger a window is than its content */
static inline int gfx_window_frame_width(const struct window* w)
{
    return HAS_FLAG(w->flags, GFX_HIDE_HEADER) ? 0 : 2*GFX_WINDOW_BORDER;
}

static inline int gfx_window_frame_height(const struct window* w)
{
    return HAS_FLAG(w->flags, GFX_HIDE_HEADER) ? 0 : GFX_WINDOW_TITLE_HEIGHT + GFX_WINDOW_BORDER;
}

/* How much of the window's height is on the screen: only its title bar, when it's minimized */
static inline int gfx_window_shown_height(const struct window* w)
{
    return HAS_FLAG(w->flags, GFX_IS_HIDDEN) ? gfx_window_inner_top(w) : w->height;
}

/* Whether the window's corner can be dragged to resize it, and shows the grip */
static inline bool_t gfx_window_has_grip(const struct window* w)
{
    return w->is_resizable && !HAS_FLAG(w->flags, GFX_HIDE_HEADER) && !w->is_maximized.state && !w->is_fullscreen;
}

/* How many of the content's last column's and row's pixels the grip covers, 0 without one */
static inline int gfx_window_grip_inner(const struct window* w)
{
    return gfx_window_has_grip(w) ? GFX_WINDOW_GRIP_SIZE - 2*GFX_WINDOW_BORDER + 1 : 0;
}

void gfx_draw_window(uint8_t* buffer, struct window* window);
struct gfx_rect gfx_window_extent(struct window* window);
int gfx_destroy_window(struct window* w);
void gfx_window_set_resizable();


#endif //  __WINDOW_H   
