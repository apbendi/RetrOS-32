/**
 * @file taskbar.c
 * @author Joe Bayer (joexbayer)
 * @brief Taskbar for the GUI
 * @version 0.1
 * @date 2024-01-10
 * 
 * @copyright Copyright (c) 2024
 * 
 */

#include <kthreads.h>
#include <pcb.h>
#include <gfx/window.h>
#include <gfx/events.h>
#include <gfx/gfxlib.h>
#include <vbe.h>
#include <colors.h>
#include <rtc.h>
#include <timefmt.h>
#include <timer.h>
#include <gfx/component.h>
#include <kutils.h>
#include <kthreads.h>
#include <gfx/composition.h>
#include <gfx/icons.h>
#include <images.h>
#include <scheduler.h>
#include <msgbox.h>
#include <lib/bevel.h>
#include <windowmanager.h>
#include <palette.h>

/* The Start button, as it's drawn. It also takes clicks from there to the screen's corner. */
#define TASKBAR_START_X 4
#define TASKBAR_START_Y 5
#define TASKBAR_START_WIDTH 88
#define TASKBAR_START_HEIGHT 24

#define TASKBAR_MENU_X TASKBAR_START_X
#define TASKBAR_MENU_WIDTH 152
#define TASKBAR_MENU_PADDING 4
#define TASKBAR_ITEM_HEIGHT 24
/* The space a divider takes above its item */
#define TASKBAR_DIVIDER_HEIGHT 6

/* In the menu's items, how far the icon and the name are from the left */
#define TASKBAR_ICON_X 8
#define TASKBAR_NAME_X 32
#define TASKBAR_ICON_SIZE 16

/* The workspaces' field, right of the Start button on its rows, with a cell for each inside its edge and a pixel of space */
#define TASKBAR_WORKSPACES_X (TASKBAR_START_X + TASKBAR_START_WIDTH + 6)
#define TASKBAR_WORKSPACE_INSET 2
#define TASKBAR_WORKSPACE_WIDTH 22
#define TASKBAR_WORKSPACE_HEIGHT (TASKBAR_START_HEIGHT - 2*TASKBAR_WORKSPACE_INSET)
#define TASKBAR_WORKSPACES_WIDTH (WM_MAX_WORKSPACES*TASKBAR_WORKSPACE_WIDTH + 2*TASKBAR_WORKSPACE_INSET)

/* The clock's field, on the Start button's rows, and as far from the screen's right side as the button is from its left */
#define TASKBAR_CLOCK_RIGHT TASKBAR_START_X
/* Text wraps to the left edge within 10 px of the window's right one (#29), so this and TASKBAR_CLOCK_RIGHT keep it clear */
#define TASKBAR_CLOCK_PADDING 9
/* The date, 2 spaces and the time */
#define TASKBAR_CLOCK_GAP 2
#define TASKBAR_CLOCK_WIDTH(length) ((length)*8 + 2*TASKBAR_CLOCK_PADDING)
/* The widest it can be, in any of the [time] formats in sysutil/default.cfg */
#define TASKBAR_CLOCK_MAX_WIDTH TASKBAR_CLOCK_WIDTH(TIME_FORMAT_DATE_MAX + TASKBAR_CLOCK_GAP + TIME_FORMAT_TIME_MAX)

/* How far down something is, to be centered in a height */
#define TASKBAR_CENTER(height, size) (((height) - (size)) / 2)

/* prototypes to callbacks */
static void __callback taskbar_terminal();
static void __callback taskbar_editor();
static void __callback taskbar_finder();
static void __callback taskbar_cube();
static void __callback taskbar_colors();
static void __callback taskbar_clock();
static void __callback taskbar_wolfstein();
static void __callback taskbar_calc();
static void __callback taskbar_users();
static void __callback taskbar_sysinf();
static void __callback taskbar_about();
static void __callback taskbar_readme();
static void __callback taskbar_reboot();
static void __callback taskbar_shutdown();

/* prototype to taskbar thread */
static void __kthread_entry taskbar(void);

/* An item in the Start menu */
struct taskbar_item {
    const char* name;
    /* An image in ICONS_DIR */
    const char* icon;
    void (*callback)(void);
    /* Whether there's a divider above it */
    bool_t divided;
};

static const struct taskbar_item taskbar_items[] = {
    { .name = "Terminal",  .icon = "terminal_16", .callback = &taskbar_terminal },
    { .name = "Finder",    .icon = "finder_16",   .callback = &taskbar_finder },
    { .name = "SysInfo",   .icon = "desktop_16",  .callback = &taskbar_sysinf },
    { .name = "Editor",    .icon = "editor_16",   .callback = &taskbar_editor },
    { .name = "Cube",      .icon = "bin_16",      .callback = &taskbar_cube },
    { .name = "Colors",    .icon = "bin_16",      .callback = &taskbar_colors },
    { .name = "Clock",     .icon = "clock_16",    .callback = &taskbar_clock },
    { .name = "Calc",      .icon = "calc_16",     .callback = &taskbar_calc },
    { .name = "Users",     .icon = "bin_16",      .callback = &taskbar_users },
    { .name = "Wolfstein", .icon = "bin_16",      .callback = &taskbar_wolfstein },
    { .name = "Readme",    .icon = "desktop_16",  .callback = &taskbar_readme, .divided = true },
    { .name = "About",     .icon = "desktop_16",  .callback = &taskbar_about },
    { .name = "Reboot",    .icon = "desktop_16",  .callback = &taskbar_reboot, .divided = true },
    { .name = "Shutdown",  .icon = "desktop_16",  .callback = &taskbar_shutdown },
};
#define TASKBAR_ITEMS ((int)(sizeof(taskbar_items) / sizeof(taskbar_items[0])))

static bool_t taskbar_menu_open = false;

/* The desktop as the workspaces were last drawn, with a workspace of -1 before they are */
static struct gfx_desktop taskbar_desktop = { .workspace = -1 };

/**
 * Where everything is in the taskbar's window, which holds the bar and room for the open menu. Drawing, clicks and
 * erasing all use these, so they can't disagree.
 */

/* An item's top, from the menu's. For TASKBAR_ITEMS, where the last item ends. */
static int taskbar_item_offset(int item)
{
    int y = TASKBAR_MENU_PADDING;
    for (int i = 0; i < TASKBAR_ITEMS && i <= item; i++){
        if(taskbar_items[i].divided) y += TASKBAR_DIVIDER_HEIGHT;
        if(i < item) y += TASKBAR_ITEM_HEIGHT;
    }
    return y;
}

static int taskbar_menu_height(void)
{
    return taskbar_item_offset(TASKBAR_ITEMS) + TASKBAR_MENU_PADDING;
}

/* The menu's top row in the window. It opens upward, so it ends where the bar starts. */
static int taskbar_menu_y(void)
{
    return 0;
}

/* The bar's top row in the window */
static int taskbar_bar_y(void)
{
    return taskbar_menu_y() + taskbar_menu_height();
}

/* The item at x, y in the window while the menu is open, or -1 */
static int taskbar_item_at(int x, int y)
{
    int left = TASKBAR_MENU_X + TASKBAR_MENU_PADDING;
    if(x < left || x >= TASKBAR_MENU_X + TASKBAR_MENU_WIDTH - TASKBAR_MENU_PADDING) return -1;

    for (int i = 0; i < TASKBAR_ITEMS; i++){
        int top = taskbar_menu_y() + taskbar_item_offset(i);
        if(y >= top && y < top + TASKBAR_ITEM_HEIGHT) return i;
    }
    return -1;
}

/* Whether a click at x, y is on the Start button, or between it and the screen's corner, where the mouse stops */
static bool_t taskbar_over_start(int x, int y)
{
    return x < TASKBAR_START_X + TASKBAR_START_WIDTH && y >= taskbar_bar_y() + TASKBAR_START_Y;
}

/* The workspace whose cell is at x, y, or down to the screen's bottom from it, or -1 */
static int taskbar_workspace_at(int x, int y)
{
    int left = TASKBAR_WORKSPACES_X + TASKBAR_WORKSPACE_INSET;
    if(x < left || y < taskbar_bar_y() + TASKBAR_START_Y) return -1;

    int workspace = (x - left) / TASKBAR_WORKSPACE_WIDTH;
    return workspace < WM_MAX_WORKSPACES ? workspace : -1;
}

/* The fill function for lib/bevel.h, which draws the Start button as the Editor's buttons are */
static void taskbar_fill(void* context, int x, int y, int width, int height, unsigned char color)
{
    struct window* w = context;
    w->draw->rect(w, x, y, width, height, color);
}

/**
 * Draws the Start button: the sun, rising from its face's bottom left corner, and the name. They're one image, built
 * into the kernel so the button has its name with no disk. While the menu is open it's pressed in, with its face a pixel
 * down and right.
 */
static void taskbar_draw_start(struct window* w)
{
    int x = TASKBAR_START_X, y = taskbar_bar_y() + TASKBAR_START_Y;
    int offset = taskbar_menu_open ? 1 : 0;

    bevel_paint(&taskbar_fill, w, x, y, TASKBAR_START_WIDTH, TASKBAR_START_HEIGHT, taskbar_menu_open);
    /* The face starts inside the light edge, and ends above the Ink and the shadow */
    w->draw->image(w, x + 1 + offset, y + TASKBAR_START_HEIGHT - 2 - start_logo.height + offset, &start_logo);
}

/* A sunken field, like the Editor's status line's: a shadow along the top and left, and light along the bottom and right */
static void taskbar_draw_field(struct window* w, int x, int y, int width, int height)
{
    w->draw->rect(w, x, y, width, height, COLOR_FACE);
    w->draw->rect(w, x, y, width, 1, COLOR_FACE_SHADOW);
    w->draw->rect(w, x, y, 1, height, COLOR_FACE_SHADOW);
    w->draw->rect(w, x+1, y+height-1, width-1, 1, COLOR_FACE_LIGHT);
    w->draw->rect(w, x+width-1, y+1, 1, height-1, COLOR_FACE_LIGHT);
}

/* White, or on a light color, which the shell's bg can set, Ink */
static color_t taskbar_text_on(color_t background)
{
    const uint8_t* rgb = vga_palette[background];
    /* The usual weights for how bright red, green and blue look, of 63 each, against a bit over half */
    return 3*rgb[0] + 6*rgb[1] + rgb[2] > 350 ? COLOR_INK : COLOR_FACE_LIGHT;
}

/**
 * Draws the workspaces' numbers in a field: the current one on a box in the desktop's color, like a small desktop, and
 * the others in Ink if they have windows, or a quiet color if they're empty.
 * @return whether anything had changed since the last time, so it was drawn
 */
static bool_t taskbar_draw_workspaces(struct window* w)
{
    struct gfx_desktop now;
    if(gfx_get_desktop(&now) < 0) return false;
    if(now.workspace == taskbar_desktop.workspace && now.occupied == taskbar_desktop.occupied && now.background == taskbar_desktop.background){
        return false;
    }
    taskbar_desktop = now;

    int y = taskbar_bar_y() + TASKBAR_START_Y;
    taskbar_draw_field(w, TASKBAR_WORKSPACES_X, y, TASKBAR_WORKSPACES_WIDTH, TASKBAR_START_HEIGHT);

    for (int i = 0; i < WM_MAX_WORKSPACES; i++){
        int left = TASKBAR_WORKSPACES_X + TASKBAR_WORKSPACE_INSET + i*TASKBAR_WORKSPACE_WIDTH, top = y + TASKBAR_WORKSPACE_INSET;
        color_t color = now.occupied & (1 << i) ? COLOR_INK : COLOR_FACE_TEXT_QUIET;

        if(i == now.workspace){
            w->draw->rect(w, left, top, TASKBAR_WORKSPACE_WIDTH, TASKBAR_WORKSPACE_HEIGHT, COLOR_INK);
            w->draw->rect(w, left+1, top+1, TASKBAR_WORKSPACE_WIDTH-2, TASKBAR_WORKSPACE_HEIGHT-2, now.background);
            color = taskbar_text_on(now.background);
        }

        /* Numbered from 1, like Alt+1 to Alt+4 */
        char number[2] = { '1' + i, 0 };
        w->draw->text(w, left + TASKBAR_CENTER(TASKBAR_WORKSPACE_WIDTH, 8), top + TASKBAR_CENTER(TASKBAR_WORKSPACE_HEIGHT, 8), number, color);
    }
    return true;
}

/**
 * Draws the date and time, e.g. "Oct 18, 2026  2:05 PM" or "18 Oct 2026  14:05", in a field. The field is
 * as wide as its text needs, and its right side stays where it is, so the time does too.
 */
static void taskbar_draw_clock(struct window* w, const struct time* time)
{
    char time_text[TIME_FORMAT_TIME_MAX + 1];
    char date_text[TIME_FORMAT_DATE_MAX + 1];
    int length = time_format_date(date_text, sizeof(date_text), time, TIME_DATE_LONG);
    int time_offset = (length + TASKBAR_CLOCK_GAP) * 8;
    length += TASKBAR_CLOCK_GAP + time_format_time(time_text, sizeof(time_text), time, false);

    int right = w->inner_width - TASKBAR_CLOCK_RIGHT;
    int width = TASKBAR_CLOCK_WIDTH(length), height = TASKBAR_START_HEIGHT;
    int x = right - width, y = taskbar_bar_y() + TASKBAR_START_Y;

    /* The last one may have been wider */
    w->draw->rect(w, right - TASKBAR_CLOCK_MAX_WIDTH, y, TASKBAR_CLOCK_MAX_WIDTH, height, COLOR_FACE);
    taskbar_draw_field(w, x, y, width, height);

    int text_x = x + TASKBAR_CLOCK_PADDING, text_y = y + TASKBAR_CENTER(height, 8);
    w->draw->text(w, text_x, text_y, date_text, COLOR_INK);
    w->draw->text(w, text_x + time_offset, text_y, time_text, COLOR_INK);
}

static void taskbar_open_menu(struct window* w)
{
    int x = TASKBAR_MENU_X, y = taskbar_menu_y();
    int width = TASKBAR_MENU_WIDTH, height = taskbar_menu_height();

    w->draw->rect(w, x, y, width, height, COLOR_FACE);
    /* Its edges: Ink around it, but for the bar's below it, with light inside the top one and a shadow inside the right */
    w->draw->rect(w, x, y+1, width, 1, COLOR_FACE_LIGHT);
    w->draw->rect(w, x+width-2, y+1, 1, height-1, COLOR_FACE_SHADOW);
    w->draw->rect(w, x, y, 1, height, COLOR_INK);
    w->draw->rect(w, x+width-1, y, 1, height, COLOR_INK);
    w->draw->rect(w, x, y, width, 1, COLOR_INK);

    for (int i = 0; i < TASKBAR_ITEMS; i++){
        int left = x + TASKBAR_MENU_PADDING, top = y + taskbar_item_offset(i);
        int item_width = width - 2*TASKBAR_MENU_PADDING;

        if(taskbar_items[i].divided){
            w->draw->rect(w, left, top - TASKBAR_DIVIDER_HEIGHT/2 - 1, item_width, 1, COLOR_FACE_SHADOW);
            w->draw->rect(w, left, top - TASKBAR_DIVIDER_HEIGHT/2, item_width, 1, COLOR_FACE_LIGHT);
        }
        w->draw->box(w, left, top, item_width, TASKBAR_ITEM_HEIGHT, COLOR_FACE);
        w->draw->image(w, x + TASKBAR_ICON_X, top + TASKBAR_CENTER(TASKBAR_ITEM_HEIGHT, TASKBAR_ICON_SIZE), icon_get(taskbar_items[i].icon));
        w->draw->text(w, x + TASKBAR_NAME_X, top + TASKBAR_CENTER(TASKBAR_ITEM_HEIGHT, 8), taskbar_items[i].name, COLOR_INK);
    }

    taskbar_menu_open = true;
    taskbar_draw_start(w);
}

static void taskbar_close_menu(struct window* w)
{
    w->draw->rect(w, TASKBAR_MENU_X, taskbar_menu_y(), TASKBAR_MENU_WIDTH, taskbar_menu_height(), COLOR_TRANSPARENT);
    taskbar_menu_open = false;
    taskbar_draw_start(w);
}

/**
 * @brief taskbar_mouse_event handles a click on the taskbar
 * With the menu open, closes it, running the item clicked, if any. Otherwise a click on the Start button opens it. A
 * click on a workspace switches to it either way.
 * @param w window
 * @param x x position of mouse
 * @param y y position of mouse
 */
static void taskbar_mouse_event(struct window* w, int x, int y)
{
    if(taskbar_menu_open){
        int item = taskbar_item_at(x, y);
        taskbar_close_menu(w);
        if(item >= 0){
            dbgprintf("Clicked option %s\n", taskbar_items[item].name);
            taskbar_items[item].callback();
            return;
        }
        /* The Start button has closed the menu. A click on a workspace does both. */
        if(taskbar_over_start(x, y)) return;
    }

    if(taskbar_over_start(x, y)){
        taskbar_open_menu(w);
        return;
    }

    int workspace = taskbar_workspace_at(x, y);
    if(workspace >= 0){
        gfx_set_workspace(workspace);
    }
}

/**
 * @brief taskbar is the main taskbar thread
 */
static void __kthread_entry taskbar(void)
{
    struct window* w = gfx_new_window(vbe_info->width, GFX_TASKBAR_HEIGHT + taskbar_menu_height(), GFX_IS_IMMUATABLE | GFX_HIDE_HEADER | GFX_HIDE_BORDER | GFX_IS_TRANSPARENT | GFX_NOTIFY_OUTSIDE_PRESS | GFX_NO_FOCUS);
    if(w == NULL){
        warningf("Failed to create window for taskbar");
        return;
    }

    /* At the bottom of the screen */
    w->ops->move(w, 0, vbe_info->height - w->height);
    struct time time;
    struct gfx_event event;

    /* The bar, with an Ink line and a light one along its top */
    int bar_y = taskbar_bar_y();
    w->draw->rect(w, 0, bar_y, vbe_info->width, GFX_TASKBAR_HEIGHT, COLOR_FACE);
    w->draw->rect(w, 0, bar_y, vbe_info->width, 1, COLOR_INK);
    w->draw->rect(w, 0, bar_y+1, vbe_info->width, 1, COLOR_FACE_LIGHT);

    taskbar_draw_start(w);

    /* Minute of the last clock redraw, -1 to draw right away */
    int last_minute = -1;

    while (1){
        bool_t changed = false;

        /* Handle pending events without waiting for one, so the clock keeps updating when nothing happens */
        while(gfx_event_loop(&event, GFX_EVENT_NONBLOCKING) != -1){
            if(event.event == GFX_EVENT_MOUSE){
                taskbar_mouse_event(w, event.data, event.data2);
                dbgprintf("Mouse event: %d %d\n", event.data, event.data2);
                changed = true;
            } else if(event.event == GFX_EVENT_PRESS_OUTSIDE && taskbar_menu_open){
                taskbar_close_menu(w);
                changed = true;
            }
        }

        /* Looked at every time, since keys switch workspaces, windows come and go, and the shell's bg changes the color */
        if(taskbar_draw_workspaces(w)){
            changed = true;
        }

        get_current_time(&time);
        if(time.minute != last_minute){
            last_minute = time.minute;
            taskbar_draw_clock(w, &time);
            changed = true;
        }

        /* Kernel drawing doesn't mark the window changed, so without this the screen waits for another change */
        if(changed){
            gfx_commit();
        }

        /* Events don't wake a sleeping thread, so this is also the longest a click waits */
        kernel_sleep(50);
    }
}
EXPORT_KTHREAD(taskbar);

/* Starts a program from the Start menu, and says in a message box why if it can't */
static void taskbar_start_program(char* program, char* title)
{
    int pid = pcb_create_process(program, 0, NULL, 0);
    if(pid >= 0) return;

    warningf("Couldn't start %s: %s\n", program, error_get_string(pid));

    /* The message box keeps a pointer to its text, so these are literals. About 25 characters fit on its line. */
    char* message;
    switch (pid){
    case -ERROR_ALLOC:
        message = "Not enough memory.";
        break;
    case -ERROR_PCB_FULL:
        message = "Too many programs open.";
        break;
    case -ERROR_FILE_NOT_FOUND:
        message = "Program not found.";
        break;
    case -ERROR_FILE_TOO_LARGE:
        message = "Program too large.";
        break;
    default:
        message = "Couldn't start it.";
        break;
    }
    msgbox_show(msgbox_create(MSGBOX_TYPE_ERROR, MSGBOX_BUTTON_OK, title, message, NULL));
}


static void __callback taskbar_wolfstein()
{
    taskbar_start_program("/bin/wolf3d.o", "Wolfstein");
}

static void __callback taskbar_terminal()
{
    dbgprintf("Starting terminal %d\n", __cli_cnt);
    start("shell",  0, NULL);
    dbgprintf("Started terminal %d\n", __cli_cnt);
}

static void __callback taskbar_finder()
{
    taskbar_start_program("/bin/finder.o", "Finder");
}

static void __callback taskbar_editor()
{
    taskbar_start_program("/bin/edit.o", "Editor");
}

static void __callback taskbar_cube()
{
    taskbar_start_program("/bin/cube.o", "Cube");
}

static void __callback taskbar_colors()
{
    taskbar_start_program("/bin/colors.o", "Colors");
}

static void __callback taskbar_clock()
{
    start("kclock", 0, NULL);
}

static void __callback taskbar_users()
{
    taskbar_start_program("/bin/users.o", "Users");
}

static void __callback taskbar_calc()
{
    taskbar_start_program("/bin/calc.o", "Calc");
}

static void __callback taskbar_sysinf()
{
    start("sysinf", 0, NULL); 
}

static void __callback taskbar_about()
{
    start("about", 0, NULL);
}

static void __callback taskbar_readme()
{
    start("readme", 0, NULL);
}

static void __callback __reboot(int opt)
{
    if(opt == MSGBOX_OK) system_reboot();
}

static void __callback __shutdown(int opt)
{
    if(opt == MSGBOX_OK) system_shutdown();
}

static void __callback taskbar_reboot(){
    struct msgbox* box = msgbox_create(
        MSGBOX_TYPE_INFO,
        MSGBOX_BUTTON_OK | MSGBOX_BUTTON_CANCEL, 
        "Reboot", "Do you want to reboot?",
        &__reboot
    );
    msgbox_show(box);

    //reboot();
}

static void __callback taskbar_shutdown()
{
     struct msgbox* box = msgbox_create(
        MSGBOX_TYPE_INFO,
        MSGBOX_BUTTON_OK | MSGBOX_BUTTON_CANCEL,
        "Shutdown", "Do you want to shutdown?",
        &__shutdown
    );
    msgbox_show(box);
}
