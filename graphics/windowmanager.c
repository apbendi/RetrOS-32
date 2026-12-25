/**
 * @file windowmanager.c
 * @author Joe Bayer (joexbayer)
 * @brief Window manager implementation
 * @version 0.1
 * @date 2023-11-12
 * 
 * @copyright Copyright (c) 2023
 * 
 */

#include <windowmanager.h>
#include <libc.h>
#include <errors.h>
#include <gfx/window.h>
#include <gfx/gfxlib.h>
#include <gfx/events.h>
#include <sync.h>
#include <assert.h>
#include <memory.h>
#include <mouse.h>
#include <math.h>
#include <timer.h>
#include <math.h>
#include <vbe.h>
#include <pcb.h>

/* default static prototype functions for windowmanager ops */

static int wm_default_add(struct windowmanager* wm, struct window* window);
static int wm_default_remove(struct windowmanager* wm, struct window* window);
static int wm_default_draw(struct windowmanager* wm, uint8_t* buffer, struct window* window);
static int wm_default_push_front(struct windowmanager* wm, struct window* window);
static int wm_default_push_back(struct windowmanager* wm, struct window* window);
static int wm_default_mouse_event(struct windowmanager* wm, int x, int y, char flags);
static int wm_default_workspace(struct windowmanager* wm, int workspace);

/* default windowmanager ops struct */
static struct windowmanager_ops wm_default_wm_ops = {
    .add = wm_default_add,
    .remove = wm_default_remove,
    .draw = wm_default_draw,
    .push_front = wm_default_push_front,
    .push_back = wm_default_push_back,
    .mouse_event = wm_default_mouse_event,
    .workspace = wm_default_workspace,
    .init = init_windowmanager,
    .destroy = wm_destroy
};

/* init new window manager with default ops and rest 0 */
int init_windowmanager(struct windowmanager* wm, int flags)
{
    ERR_ON_NULL(wm);

    wm->composition_buffer_size = VBE_SIZE();
    wm->composition_buffer = kalloc(VBE_SIZE());
    if(wm->composition_buffer == NULL){
        dbgprintf("Failed to allocate composition buffer\n");
        return -ERROR_ALLOC;
    }
    memset(wm->composition_buffer, 0x0, VBE_SIZE());


    wm->spinlock = SPINLOCK_UNLOCKED;
    wm->windows = NULL;
    wm->window_count = 0;
    wm->mouse_state = 0;
    wm->pressed_window = NULL;

    /* workspaces */
    wm->workspace = 0;
    for(int i = 0; i < WM_MAX_WORKSPACES; i++){
        wm->workspaces[i] = NULL;
    }

    /* flags */
    wm->flags = flags;
    
    /* state */
    wm->state = WM_INITIALIZED;

    dbgprintf("Initialized window manager\n");

    return ERROR_OK;
}

/**
 * The window with the keyboard: the frontmost on the workspace that can take it, or NULL if there's none. The
 * taskbar can't (GFX_NO_FOCUS), so a click on it leaves the keyboard where it was (#22).
 * The window server calls it without the lock, and mustn't keep the window past the frame (#16).
 */
struct window* wm_focused_window(struct windowmanager* wm)
{
    ERR_ON_NULL_PTR(wm);

    for(struct window* i = wm->windows; i != NULL; i = i->next){
        if(!i->removed && !HAS_FLAG(i->flags, GFX_NO_FOCUS)){
            return i;
        }
    }
    return NULL;
}

/**
 * Sets in_focus on the window with the keyboard, and on no other on the workspace. Every change to the list ends with
 * this, while it holds wm->spinlock. A window whose focus changes is redrawn, since its title bar shows it (#180).
 */
static void __wm_update_focus(struct windowmanager* wm)
{
    struct window* focused = wm_focused_window(wm);
    for(struct window* i = wm->windows; i != NULL; i = i->next){
        byte_t in_focus = i == focused;
        if(i->in_focus != in_focus){
            i->in_focus = in_focus;
            i->changed = 1;
        }
    }
}

/* default static functions for windowmanager ops */

/**
 * @brief wm_default_add adds a window to the windowmanager
 * adds the window to the end of the list
 * @param wm  windowmanager
 * @param window  window to add
 * @return int  0 on success, error code otherwise
 */
static int wm_default_add(struct windowmanager* wm, struct window* window)
{
    ERR_ON_NULL(wm);
    ERR_ON_NULL(window);

    /**
     * Under the lock: windows are added on whichever thread opens them, often several at once at boot, and
     * removed on the cleanup worker. Unlocked, two adds could both read the same front window, and the first
     * window added would be lost (#37).
     */
    spin_lock(&wm->spinlock);

    /* A window being destroyed is out of the lists for good (#16). A workspace switch re-adds the taskbar's window. */
    if(window->removed){
        spin_unlock(&wm->spinlock);
        return -ERROR_WINDOW_NOT_FOUND;
    }

    /* Set next before publishing the window, so a walk without the lock never sees the list cut short */
    window->next = wm->windows;
    COMPILER_BARRIER();
    wm->windows = window;
    wm->window_count++;

    __wm_update_focus(wm);

    spin_unlock(&wm->spinlock);

    return ERROR_OK;
}

static int wm_default_workspace(struct windowmanager* wm, int workspace)
{
    ERR_ON_NULL(wm);

    dbgprintf("Switching to workspace %d\n", workspace);

    if(workspace < 0 || workspace >= WM_MAX_WORKSPACES){
        return -ERROR_INVALID_ARGUMENTS;
    }

    /* Under the lock, so a window being removed on another thread is found in exactly one list */
    spin_lock(&wm->spinlock);

    /* store current windows in workspace */
    wm->workspaces[wm->workspace] = wm->windows;

    /* set new workspace */
    wm->windows = wm->workspaces[workspace];
    wm->workspace = workspace;

    __wm_update_focus(wm);

    spin_unlock(&wm->spinlock);

    return ERROR_OK;
}

/**
 * Takes a window out of whichever list holds it: the active one, or another workspace's saved list. The caller
 * holds wm->spinlock. The window keeps its next pointer, so a walk that's on it still reaches the rest of the list.
 * @return ERROR_OK, or -ERROR_WINDOW_NOT_FOUND if it wasn't in any list
 */
static int __wm_unlink(struct windowmanager* wm, struct window* window)
{
    /* -1 is the active list. The active workspace's saved slot is stale until the next switch, so it's skipped. */
    for(int workspace = -1; workspace < WM_MAX_WORKSPACES; workspace++){
        if(workspace == wm->workspace){
            continue;
        }
        struct window** link = workspace < 0 ? &wm->windows : &wm->workspaces[workspace];
        for(; *link != NULL; link = &(*link)->next){
            if(*link == window){
                *link = window->next;
                return ERROR_OK;
            }
        }
    }
    return -ERROR_WINDOW_NOT_FOUND;
}

/**
 * @brief wm_default_remove removes a window from the windowmanager
 * 
 * @param wm windowmanager
 * @param window window to remove
 * @return int 0 on success, -ERROR_WINDOW_NOT_FOUND if it wasn't in any list
 */
static int wm_default_remove(struct windowmanager* wm, struct window* window)
{
    ERR_ON_NULL(wm);
    ERR_ON_NULL(window);

    spin_lock(&wm->spinlock);

    if(wm->windows == window){
        dbgprintf("Removing front window %s\n", window->name);
    } else {
        dbgprintf("Removing window %s\n", window->name);
    }

    /* A window on another workspace is in that workspace's saved list, so look there too */
    int ret = __wm_unlink(wm, window);
    if(ret == ERROR_OK){
        wm->window_count--;
    }

    __wm_update_focus(wm);

    spin_unlock(&wm->spinlock);

    return ret;
}

static int wm_default_push_back(struct windowmanager* wm, struct window* window)
{
    ERR_ON_NULL(wm);
    ERR_ON_NULL(window);

    if(wm->window_count < 2){
        return ERROR_OK;
    }

    dbgprintf("Pushing window %s to back\n", window->name);

    spin_lock(&wm->spinlock);

    /**
     * Unlink and relink under one hold of the lock. A window destroyed since the caller found it is out of the
     * lists for good, and waiting to be freed (#16), so it must not be put back.
     */
    if(window->removed || __wm_unlink(wm, window) < 0){
        spin_unlock(&wm->spinlock);
        return ERROR_OK;
    }

    struct window* i;
    for (i = wm->windows; i != NULL && i->next != NULL; i = i->next);
    if (i){
        i->next = window;
    } else {
        wm->windows = window;
    }

    window->next = NULL;
    window->changed = 1;

    /**
     * The taskbar comes to the front only when it's clicked, for its menu. If it's in front now, it goes behind the
     * window just pushed back, so the window Alt+Tab moves to is in front of it (#89). Only the window server thread
     * calls push_back, so nothing walks the list meanwhile.
     */
    struct window* front = wm->windows;
    if(front != window && HAS_FLAG(front->flags, GFX_NO_FOCUS)){
        wm->windows = front->next;
        front->next = NULL;
        window->next = front;
        front->changed = 1;
    }

    __wm_update_focus(wm);

    spin_unlock(&wm->spinlock);

    return ERROR_OK;
}

/**
 * @brief wm_default_push_front pushes a window to the front of the windowmanager
 * Used to bring a window to the front of the screen
 * @param wm windowmanager
 * @param window window to push 
 * @return int 0 on success, error code otherwise 
 */
static int wm_default_push_front(struct windowmanager* wm, struct window* window)
{
    ERR_ON_NULL(wm);

    if(window == wm->windows){
        return ERROR_OK;
    }

    dbgprintf("Pushing window %s to front\n", window->name);

    spin_lock(&wm->spinlock);

    /* As in push_back: a destroyed window must not be put back */
    if(window->removed || __wm_unlink(wm, window) < 0){
        spin_unlock(&wm->spinlock);
        return ERROR_OK;
    }

    /* As in add: next first, so a walk without the lock never sees the list cut short */
    window->next = wm->windows;
    COMPILER_BARRIER();
    wm->windows = window;

    window->changed = 1;

    __wm_update_focus(wm);

    spin_unlock(&wm->spinlock);

    return ERROR_OK;

}

/**
 * @brief wm_default_draw draws the windows from back to front recursively
 * TODO: add a max depth to this to prevent stack overflow
 * @warning this can cause a stack overflow if there are too many windows
 * @param wm windowmanager
 * @param buffer screen-sized buffer to draw into, clipped to the vesa_* clip rectangle
 * @param window window to recursively draw from 
 * @return int 0 on success, error code otherwise
 */
static int wm_default_draw(struct windowmanager* wm, uint8_t* buffer, struct window* window)
{
    ERR_ON_NULL(wm);
    ERR_ON_NULL(window);

    if (wm->window_count == 0 || window == NULL) {
        return ERROR_OK;
    }
    if(window->next != NULL){
        wm->ops->draw(wm, buffer, window->next);
    }

    /**
     * Not a window being destroyed: ws_remove adds where it was to the next frame's redraws before it's out of the
     * list, so a frame in between would draw it there again, using up the redraw and leaving it on screen
     */
    if(!window->removed){
        window->draw->draw(buffer, window);
    }

    return ERROR_OK;
}

/**
 * Sends a press, move or release at x, y on the screen to w, relative to its content, and with the modifier keys held.
 * Outside the content, that's negative or past its size, so it's stored as an int16_t. A press also has its count of
 * clicks, 1 to 3.
 */
static void __wm_push_mouse(struct window* w, uint8_t event, int x, int y, int clicks)
{
    /* A fullscreen window's content starts at the screen's top left corner, not inside a frame */
    int left = w->is_fullscreen ? 0 : gfx_window_inner_left(w), top = w->is_fullscreen ? 0 : gfx_window_inner_top(w);
    struct gfx_event e = {
        .data = (uint16_t)(int16_t)(x - (w->x + left)),
        .data2 = (uint16_t)(int16_t)(y - (w->y + top)),
        .flags = kb_get_modifiers() | (clicks << GFX_EVENT_CLICKS_SHIFT),
        .event = event
    };
    gfx_push_event(w, &e);
}

/* Whether x, y on the screen is over w's content, not its title bar or border */
static bool_t __wm_over_content(struct window* w, int x, int y)
{
    if(HAS_FLAG(w->flags, GFX_IS_HIDDEN)) return false;

    int cx = x - (w->x + gfx_window_inner_left(w));
    int cy = y - (w->y + gfx_window_inner_top(w));
    return cx >= 0 && cy >= 0 && cx < w->inner_width && cy < w->inner_height;
}

/**
 * Counts a press on a window, and returns it: 1, or one more than the last if that was on the same window, soon
 * after and near it. A fourth starts again. The caller holds interrupts off, so ws_remove can't clear the state
 * between the check and the update.
 */
static int __wm_count_press(struct windowmanager* wm, struct window* window, int x, int y)
{
    int now = timer_get_ms();
    bool_t again = window == wm->click_window && now - wm->click_tick <= WM_MULTI_CLICK_MS
        && ABS(x - wm->click_x) <= WM_MULTI_CLICK_DISTANCE && ABS(y - wm->click_y) <= WM_MULTI_CLICK_DISTANCE;
    wm->click_count = again && wm->click_count < 3 ? wm->click_count + 1 : 1;
    wm->click_window = window;
    wm->click_tick = now;
    wm->click_x = x;
    wm->click_y = y;

    return wm->click_count;
}

/* Tells the windows that asked, with GFX_NOTIFY_OUTSIDE_PRESS, about a press on window, or on the desktop if it's NULL */
static void __wm_notify_outside_press(struct windowmanager* wm, struct window* window)
{
    struct gfx_event e = {
        .event = GFX_EVENT_PRESS_OUTSIDE
    };
    for (struct window* i = wm->windows; i != NULL; i = i->next){
        if(i != window && HAS_FLAG(i->flags, GFX_NOTIFY_OUTSIDE_PRESS)){
            gfx_push_event(i, &e);
        }
    }
}

static int wm_default_mouse_event(struct windowmanager* wm, int x, int y, char flags)
{
    ERR_ON_NULL(wm);

    if (wm->window_count == 0) {
        return ERROR_OK;
    }
    /**
     * Walks the list without the lock. Other threads do add and remove windows meanwhile, but a removed window
     * keeps its next pointer, and isn't freed until the window server's next frame (#16).
     */

    /* find the window under the mouse, from front to back. */
    struct window* window = NULL;
    struct window* moving = NULL;
    uint16_t x2 = 0, y2 = 0;
    for (struct window* i = wm->windows; i != NULL; i = i->next){
        /* if mouse is in window, up to the last column and row shown: a minimized window is only its title bar */
        int right = i->x+i->width-1;
        int bottom = i->y+gfx_window_shown_height(i)-1;

        if(gfx_point_in_rectangle(i->x, i->y, right, bottom, x, y)){
            /* get coordinates inside of the window, within its content */
            x2 = CLAMP( (x - (i->x+gfx_window_inner_left(i))), 0,  i->inner_width - 1);
            y2 = CLAMP( (y - (i->y+gfx_window_inner_top(i))), 0,  i->inner_height - 1);

            /* check if the pixel is transparent (255) */
            if(WINDOW_GET_PIXEL(i, x2, y2) == 255 && HAS_FLAG(i->flags, GFX_IS_TRANSPARENT)){
                continue;
            }

            window = i;
            break;
        }
        /**
         * @brief Special edge case:
         * When a window is moving or resizing (only 1 window should be at a time)
         * and the mouse is not in the window, the window should snap to the mouse.
         * A window keeps its old size until a resize is released, so while it grows the mouse is always outside it.
         */
        if(i->is_moving.state == GFX_WINDOW_MOVING || i->resize){
            moving = i;
            break;
        }
    }

    /* A release goes to the window that got the press, wherever the mouse is now. */
    if(!(flags & MOUSE_LEFT) && wm->mouse_state == 1){
        struct window* pressed = wm->pressed_window;
        bool_t dragging = wm->dragging;
        wm->mouse_state = 0;
        wm->pressed_window = NULL;
        wm->dragging = 0;

        if(pressed != NULL){
            if(dragging){
                __wm_push_mouse(pressed, GFX_EVENT_MOUSE_UP, x, y, 0);
            }

            /* It's only a click if the mouse is still over the pressed window. Its buttons check that the press was on them too. */
            if(pressed == window){
                pressed->ops->click(pressed, x, y);
            }
            pressed->ops->mouseup(pressed, x, y);

            /* And only a click for the window's owner if the press was on its content, not the title bar or the grip */
            if(pressed == window && dragging && !HAS_FLAG(pressed->flags, GFX_IS_HIDDEN)){
                struct gfx_event e = {
                    .data = x2,
                    .data2 = y2,
                    .event = GFX_EVENT_MOUSE
                };
                gfx_push_event(pressed, &e);
            }
        }
    }

    /**
     * While the button is held after a press on a window's content, moves go to that window, wherever the mouse is.
     * pressed_window is cleared if the window is destroyed, and it isn't freed before the next frame (#16).
     */
    struct window* pressed = wm->pressed_window;
    if((flags & MOUSE_LEFT) && wm->dragging && pressed != NULL && (x != wm->drag_x || y != wm->drag_y)){
        wm->drag_x = x;
        wm->drag_y = y;
        __wm_push_mouse(pressed, GFX_EVENT_MOUSE_MOVE, x, y, 0);
    }

    if(moving != NULL){
        moving->ops->hover(moving, x, y);
        return ERROR_OK;
    }

    /**
     * A press is only the button going down, wherever that is. One on the desktop is over no window, and stays that way
     * until it's released: dragged into a window, it isn't a press there (#221).
     */
    bool_t press = (flags & MOUSE_LEFT) && wm->mouse_state == 0;
    if(press){
        wm->mouse_state = 1;
        __wm_notify_outside_press(wm, window);
    }

    if(window == NULL){
        return ERROR_OK;
    }

    /* on click when left mouse down */
    if(press){
        /**
         * The window may have been destroyed since the walk above found it. Then it's waiting to be freed (#16),
         * so don't keep a pointer to it past this frame. ws_remove sets removed and clears pressed_window with
         * interrupts off, so checking and setting with interrupts off sees one or the other.
         */
        ENTER_CRITICAL();
        if(!window->removed){
            wm->pressed_window = window;
        }
        LEAVE_CRITICAL();
        window->ops->mousedown(window, x, y);

        /* A press on the content, rather than one that grabbed the title bar or the corner, starts a drag for the window */
        bool_t drag = 0;
        int clicks = 0;
        if(wm->pressed_window == window && window->is_moving.state != GFX_WINDOW_MOVING && !window->resize && __wm_over_content(window, x, y)){
            /* ws_remove may have cleared the press since the check above, so check again with interrupts off */
            ENTER_CRITICAL();
            if(wm->pressed_window == window && !window->removed){
                clicks = __wm_count_press(wm, window, x, y);

                wm->dragging = 1;
                wm->drag_x = x;
                wm->drag_y = y;
                drag = 1;
            }
            LEAVE_CRITICAL();
        }

        if(drag){
            __wm_push_mouse(window, GFX_EVENT_MOUSE_DOWN, x, y, clicks);
        }

        /* If clicked window is not in front, push it. */
        if(window != wm->windows){
            wm->ops->push_front(wm, window);
        }
    }

    /* always send a hover event */
    window->ops->hover(window, x, y);

    return ERROR_OK;
}

/**
 * Clears the mouse state when entering or leaving fullscreen. A press can't carry over from one mode to the other:
 * a window it was moving stops following the cursor where it is, and a resize outline is dropped. mouse_state is left
 * set, so the rest of a held press is ignored until its release.
 *
 * If the press was a drag on a window's content, returns that window and the coordinates for the MOUSE_UP it still
 * needs. Otherwise returns NULL.
 */
struct window* wm_reset_mouse(struct windowmanager* wm, int x, int y, int* rel_x, int* rel_y)
{
    ERR_ON_NULL_PTR(wm);

    struct window* pressed = wm->pressed_window;
    struct window* drag = NULL;

    if(pressed != NULL && wm->dragging){
        drag = pressed;
        if(rel_x != NULL && rel_y != NULL){
            *rel_x = x - (pressed->x + (pressed->is_fullscreen ? 0 : gfx_window_inner_left(pressed)));
            *rel_y = y - (pressed->y + (pressed->is_fullscreen ? 0 : gfx_window_inner_top(pressed)));
        }
    }

    if(pressed != NULL){
        if(pressed->is_moving.state == GFX_WINDOW_MOVING){
            pressed->is_moving.state = GFX_WINDOW_STATIC;
            pressed->changed = 1;
        }
        if(pressed->resize){
            pressed->resize = 0;
            pressed->changed = 1;
        }
    }

    wm->pressed_window = NULL;
    wm->dragging = 0;
    wm->click_window = NULL;
    wm->click_count = 0;

    return drag;
}

/**
 * Sends the mouse to a fullscreen window. Its content covers the screen from its top left corner, so x and y on the
 * screen are where they are in the content. It has no title bar or resize corner while fullscreen, so the press, moves
 * and release go to its app without clicking its buttons, moving it or bringing it to the front.
 */
int wm_fullscreen_mouse_event(struct windowmanager* wm, struct window* window, int x, int y, char flags)
{
    ERR_ON_NULL(wm);
    ERR_ON_NULL(window);

    /* The release goes to the window that got the press, and is a click wherever the mouse is: it fills the screen */
    if(!(flags & MOUSE_LEFT) && wm->mouse_state == 1){
        struct window* pressed = wm->pressed_window;
        bool_t dragging = wm->dragging;
        wm->mouse_state = 0;
        wm->pressed_window = NULL;
        wm->dragging = 0;

        if(pressed == window){
            if(dragging){
                __wm_push_mouse(window, GFX_EVENT_MOUSE_UP, x, y, 0);
            }

            struct gfx_event e = {
                .data = CLAMP(x, 0, window->inner_width),
                .data2 = CLAMP(y, 0, window->inner_height),
                .event = GFX_EVENT_MOUSE
            };
            gfx_push_event(window, &e);
        }

        return ERROR_OK;
    }

    /* Moves go to the window while the button is held after a press on its content */
    if((flags & MOUSE_LEFT) && wm->dragging && wm->pressed_window == window && (x != wm->drag_x || y != wm->drag_y)){
        wm->drag_x = x;
        wm->drag_y = y;
        __wm_push_mouse(window, GFX_EVENT_MOUSE_MOVE, x, y, 0);
    }

    if((flags & MOUSE_LEFT) && wm->mouse_state == 0){
        /**
         * The window may have been destroyed since ws_draw found it fullscreen. Then it's waiting to be freed (#16),
         * so don't keep a pointer to it past this frame. ws_remove clears pressed_window and click_window with
         * interrupts off, so checking and setting with interrupts off sees one or the other.
         */
        ENTER_CRITICAL();
        if(window->removed){
            LEAVE_CRITICAL();
            return ERROR_OK;
        }

        wm->mouse_state = 1;
        wm->pressed_window = window;
        int clicks = __wm_count_press(wm, window, x, y);

        /* Every press on the content starts a drag: the window's content is the whole screen */
        wm->dragging = 1;
        wm->drag_x = x;
        wm->drag_y = y;

        LEAVE_CRITICAL();

        __wm_push_mouse(window, GFX_EVENT_MOUSE_DOWN, x, y, clicks);
    }

    return ERROR_OK;
}

/**
 * @brief Finds the workspaces with windows on them, not counting windows like the taskbar, which is on every one
 * @return int a bit for each workspace, 1 << workspace
 */
int wm_get_occupied(struct windowmanager* wm)
{
    int occupied = 0;

    spin_lock(&wm->spinlock);
    for(int workspace = 0; workspace < WM_MAX_WORKSPACES; workspace++){
        /* The active workspace's saved list is stale until the next switch */
        struct window* w = workspace == wm->workspace ? wm->windows : wm->workspaces[workspace];
        for(; w != NULL; w = w->next){
            if(!HAS_FLAG(w->flags, GFX_IS_IMMUATABLE)){
                occupied |= 1 << workspace;
                break;
            }
        }
    }
    spin_unlock(&wm->spinlock);

    return occupied;
}

/**
 * @brief Copies the current workspace's windows, front to back, so they can be listed after the lock is released
 * 
 * @param wm windowmanager
 * @param out where to copy up to max windows
 * @param max how many fit in out
 * @return int how many windows there are, which can be more than max
 */
int wm_get_windows(struct windowmanager* wm, struct wm_window_info* out, int max)
{
    ERR_ON_NULL(wm);
    ERR_ON_NULL(out);

    int count = 0;
    spin_lock(&wm->spinlock);
    for (struct window* i = wm->windows; i != NULL; i = i->next){
        if(count < max){
            struct wm_window_info* info = &out[count];
            memcpy(info->name, i->name, GFX_MAX_WINDOW_NAME_SIZE);
            info->name[GFX_MAX_WINDOW_NAME_SIZE-1] = 0;
            info->x = i->x;
            info->y = i->y;
            info->width = i->width;
            info->height = i->height;
            info->pid = i->owner != NULL ? i->owner->pid : -1;
            info->flags = i->flags;
            info->maximized = i->is_maximized.state;
            info->in_focus = i->in_focus;
        }
        count++;
    }
    spin_unlock(&wm->spinlock);

    return count;
}

/**
 * @brief Logs the current workspace's windows to the serial log, front to back, one line each:
 * <index> "<title>" x=<x> y=<y> w=<width> h=<height> pid=<owner>, then any of
 * focused, minimized, maximized, no-title-bar and transparent.
 * x, y, w and h are the window's rectangle, frame included. The title bar is its first GFX_WINDOW_TITLE_HEIGHT rows,
 * all a minimized window shows.
 * The F12 key calls this, so tools can find windows whatever has focus.
 * 
 * @param wm windowmanager
 */
void wm_log_windows(struct windowmanager* wm)
{
    struct wm_window_info windows[WM_LIST_MAX_WINDOWS];
    int count = wm_get_windows(wm, windows, WM_LIST_MAX_WINDOWS);
    if(count < 0){
        return;
    }

    dbgprintf("%d windows in workspace %d, front to back\n", count, wm->workspace);
    for (int i = 0; i < count && i < WM_LIST_MAX_WINDOWS; i++){
        struct wm_window_info* w = &windows[i];
        dbgprintf("%d \"%s\" x=%d y=%d w=%d h=%d pid=%d%s%s%s%s%s\n", i, w->name, w->x, w->y, w->width, w->height, w->pid,
            w->in_focus ? " focused" : "",
            HAS_FLAG(w->flags, GFX_IS_HIDDEN) ? " minimized" : "",
            w->maximized ? " maximized" : "",
            HAS_FLAG(w->flags, GFX_HIDE_HEADER) ? " no-title-bar" : "",
            HAS_FLAG(w->flags, GFX_IS_TRANSPARENT) ? " transparent" : ""
        );
    }
    if(count > WM_LIST_MAX_WINDOWS){
        dbgprintf("and %d more\n", count - WM_LIST_MAX_WINDOWS);
    }
}

/**
 * @brief wm_init initializes a windowmanager
 * 
 * @param wm windowmanager
 * @return int 0 on success, error code otherwise
 */
struct windowmanager* wm_new(int flags)
{
    struct windowmanager* wm = create(struct windowmanager);
    if(wm == NULL){
        return NULL;
    }
    /* init krefs */
    kref_init(&wm->_krefs);
    
    wm->ops = &wm_default_wm_ops;

    /* init windowmanager */
    if(wm->ops->init(wm, flags) < 0){
        kfree(wm);
        return NULL;
    }

    kref_get(&wm->_krefs);
    return wm;
}

/**
 * @brief wm_destroy destroys a windowmanager
 * 
 * @param wm windowmanager
 * @return int 0 on success, error code otherwise
 */
int wm_destroy(struct windowmanager* wm)
{
    ERR_ON_NULL(wm);
    WM_VALIDATE(wm);

    /* check refs */
    if(kref_put(&wm->_krefs) > 0){
        return ERROR_OK;
    }

    /* free composition buffer */
    if(wm->composition_buffer != NULL){
        kfree(wm->composition_buffer);
    }

    /* free workspaces */
    // TODO

    /* free windows */

    /* free windowmanager */
    kfree(wm);

    return ERROR_OK;
}