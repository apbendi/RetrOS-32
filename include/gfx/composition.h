#ifndef FCA672BC_C2FD_4772_BC32_C01EF99BEA47
#define FCA672BC_C2FD_4772_BC32_C01EF99BEA47

#include <gfx/window.h>

void gfx_composition_add_window(struct window* w);
void gfx_composition_remove_window(struct window* w);


void gfx_compositor_main();
void gfx_set_fullscreen(struct window* w);
int gfx_set_background_color(color_t color);

/* What the taskbar shows of the desktop */
struct gfx_desktop {
    /* From 0. One asked for with gfx_set_workspace counts right away. */
    int workspace;
    /* A bit for each workspace with windows on it, the taskbar aside: 1 << workspace */
    int occupied;
    color_t background;
};
int gfx_get_desktop(struct gfx_desktop* desktop);
int gfx_set_workspace(int workspace);

void gfx_composition_redraw(void);
void gfx_composition_wake(void);

/* The taskbar's bar, along the bottom of the screen, its edge included. Maximized windows end above it. */
#define GFX_TASKBAR_HEIGHT 32
int gfx_set_taskbar(pid_t pid);

struct wm_window_info;
int gfx_get_windows(struct wm_window_info* out, int max);
int gfx_check_screen(struct gfx_rect* diff);

#endif /* FCA672BC_C2FD_4772_BC32_C01EF99BEA47 */
