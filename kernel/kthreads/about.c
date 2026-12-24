/**
 * @file about.c
 * @author Joe Bayer (joexbayer)
 * @brief About and readme threads
 * @version 0.1
 * @date 2024-01-10
 * 
 * @copyright Copyright (c) 2024
 * 
 */

#include <kthreads.h>
#include <gfx/window.h>
#include <gfx/gfxlib.h>
#include <kernel.h>
#include <colors.h>
#include <gfx/icons.h>

#define WIDTH  200
#define HEIGHT 250

#define SECTION(w, x, y, width, height, header)\
    w->draw->box(w, x, y, width, height, COLOR_FACE);\
    w->draw->rect(w, x+6, y-3, strlen(header)*8, 8, COLOR_FACE);\
    w->draw->text(w, x+6, y-3, header, COLOR_INK);

void __kthread_entry about(int argc, char* argv[])
{
    struct window* w = gfx_new_window(WIDTH, HEIGHT, 0);
    if(w == NULL){
        warningf("Failed to create window for about");
        return;
    }

    kernel_gfx_set_title("About");

    w->draw->rect(w, 0, 0, WIDTH, HEIGHT, COLOR_FACE);

    w->ops->move(w, 50, 50);

    SECTION(w, 12, 12, WIDTH-24, HEIGHT-24, "About");

    /* draw logo in middle */
    const struct image* logo = icon_get("logo");
    w->draw->image(w, (WIDTH/2) - (logo->width/2), 30, logo);

    /* about page information from kernel.h */
    w->draw->textf(w, 16, 150, COLOR_INK,  "Kernel:   %s", KERNEL_NAME);
    w->draw->textf(w, 16, 160, COLOR_INK,  "Version:  %s", KERNEL_VERSION);
    w->draw->textf(w, 16, 170, COLOR_INK,  "Build:    %s", KERNEL_RELEASE);
    w->draw->textf(w, 16, 180, COLOR_INK,  "Built on: %s",  KERNEL_DATE);
    w->draw->textf(w, 16, 190, COLOR_INK,  "Arch:     %s",  "i386");

    /* Kernel drawing doesn't mark the window changed */
    gfx_commit();

    while (1){
        struct gfx_event event;
        int ret = gfx_event_loop(&event, GFX_EVENT_BLOCKING);
        if(ret == -1) continue;

        switch (event.event){
        case GFX_EVENT_EXIT:
            return;
        default:
            break;
        }

    }
}
EXPORT_KTHREAD(about);

static const char* readme_text[] = {
    "Welcome to the RetrOS-32",
    "kernel readme.\n",
    " ", 
    "Scroll using arrow keys!",
    " ",
    "Bugs: Yes, there are a lot!",
    "Please report them to the",
    "github page. Known bugs",
    "are hang on boot after",
    "Starting OS, occasional",
    "hangs and freezes.",
    " ",
    "Users: There are 3 default",
    "users: system, admin and",
    "guest. Guest has no password",
    "and admin has the password",
    "admin. To add a new user,",
    "use the 'admin' command.",
    "admin create <name> <pass>.",
    " ",
    "Processes can be started",
    "via the taskbar at the",
    "screen's top or using the",
    "command line.",
    "Command Line Usage:",
    "exec <path> <args>",
    "Binaries are located in /bin.",
    "The 'exec' command can start",
    "kernel threads or shell",
    "commands as threads.",
    " ",
    "The C compiler is TinyCC,",
    "in /bin/tcc.o. To compile:",
    "exec /bin/tcc.o x.c -o x",
    "or run at once with -run.",
    " ",
    "Networking: The kernel",
    "supports Ethernet, IPv4,",
    "ARP, ICMP, UDP, TCP,",
    "DHCP and DNS. The kernel",
    "will automatically attempt",
    "to get an IP address and",
    "DNS server from the",
    "DHCP server.",
    " ",
    "A looback interface is",
    "also supported.",
};

// Function to display a window with scrollable text from a string array
void __kthread_entry display_note(const char* title, const char** text_array, int num_strings)
{
    const int width = 250;
    const int height = 300;

    int from = 0;
    int to = 28;

    struct window* w = gfx_new_window(width, height, 0);
    if (w == NULL) {
        warningf("Failed to create window for text display");
        return;
    }

    kernel_gfx_set_title(title);

    w->ops->move(w, 50, 50);
    while (1) {
        w->draw->rect(w, 0, 0, width, height, COLOR_FACE);
        w->draw->box(w, 10, 10, width - 20, height - 20, COLOR_PAPER);

        // Draw the text from the provided array
        for (int i = from; i < to && i < num_strings; i++) {
            w->draw->text(w, 12, 12 + (i - from) * 10, text_array[i], COLOR_INK);
        }

        gfx_commit();

        struct gfx_event event;
        int ret = gfx_event_loop(&event, GFX_EVENT_BLOCKING);
        if (ret == -1) continue;

        switch (event.event) {
            case GFX_EVENT_EXIT:
                return;
            case GFX_EVENT_KEYBOARD: {
                switch (event.data) {
                    case KEY_DOWN:
                        if (to < num_strings) {
                            from++;
                            to++;
                        }
                        break;
                    case KEY_UP:
                        if (from > 0) {
                            from--;
                            to--;
                        }
                        break;
                }
            }
            break;
            default:
                break;
        }
    }
}

static const char* workspaces_text[] = {
    "Workspace readme.\n",
    " ",
    "Workspaces represent virtual",
    "desktops that you can switch",
    "between. Each workspace has",
    "its own set of windows and",
    "applications. You can switch",
    "between workspaces with",
    "Alt+1 to Alt+4.",
    " ",
    "You can see the current",
    "workspace number in the",
    "bottom left corner of the",
    "screen.",
    " ",
    "Processes in the background",
    "will continue to run even",
    "when you switch workspaces.",
    "There are 4 workspaces",
    "available.",
};

void __kthread_entry workspaces(int argc, char* argv[])
{
    display_note("Workspaces", workspaces_text, sizeof(workspaces_text) / sizeof(workspaces_text[0]));
}
EXPORT_KTHREAD(workspaces);

void __kthread_entry readme(int argc, char* argv[])
{
    display_note("Readme", readme_text, sizeof(readme_text) / sizeof(readme_text[0]));
}
EXPORT_KTHREAD(readme);


