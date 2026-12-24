/**
 * @file gfxlib.c
 * @author Joe Bayer (joexbayer)
 * @brief GFX library for rending to a framebuffer.
 * @version 0.1
 * @date 2023-01-06
 * 
 * @copyright Copyright (c) 2023
 * 
 */
#include <gfx/gfxlib.h>
#include <gfx/events.h>
#include <pcb.h>
#include <font8.h>
#include <vbe.h>
#include <args.h>
#include <vbe.h>
#include <serial.h>
#include <scheduler.h>
#include <kutils.h>
#include <gfx/composition.h>
#include <timer.h>

/**
 * Every function here that writes a window's pixels holds w->buffer_lock from its bounds check
 * through its last pixel. A resize replaces the buffer on the window server thread, and the lock
 * keeps it from doing that in the middle of a draw. The lock isn't reentrant, so a function
 * that holds it must not call another one that takes it.
 */

/* Programs copy events in and out by this size, and flags took padding that was already there */
_Static_assert(sizeof(struct gfx_event) == 6, "struct gfx_event must stay 6 bytes");

int gfx_get_window_width()
{
	return $process->current->gfx_window->inner_width;
}

int gfx_get_window_height()
{
	return $process->current->gfx_window->inner_height;
}

int gfx_push_event(struct window* w, struct gfx_event* e)
{
	ERR_ON_NULL(w);

	SPINLOCK(w,  {
		/* A drag sends a move every frame, so a move replaces one at the end of the queue, rather than pushing older events out */
		int last = (w->events.head + GFX_MAX_EVENTS - 1) % GFX_MAX_EVENTS;
		if(e->event == GFX_EVENT_MOUSE_MOVE && w->events.head != w->events.tail && w->events.list[last].event == GFX_EVENT_MOUSE_MOVE){
			memcpy(&w->events.list[last], e, sizeof(*e));
		} else {
			int next_head = (w->events.head + 1) % GFX_MAX_EVENTS;
			/* When full, drop the oldest event. Letting head catch up to tail would make the queue look empty. */
			if(next_head == w->events.tail){
				w->events.tail = (w->events.tail + 1) % GFX_MAX_EVENTS;
			}

			memcpy(&w->events.list[w->events.head], e, sizeof(*e));
			w->events.head = next_head;
		}
	});

	/* TODO: Check for a block reason */
	pcb_wake(w->owner);

	return 0;
}

/**
 * Takes the oldest event from w's queue, without waiting: for a thread reading a window that isn't its own, like a
 * program reading the keys typed in its shell's window.
 * @return 0, or -1 if there was none
 */
int gfx_window_get_event(struct window* w, struct gfx_event* event)
{
	ERR_ON_NULL(w);

	int ret = -1;
	SPINLOCK(w, {
		if(w->events.tail != w->events.head){
			memcpy(event, &w->events.list[w->events.tail], sizeof(struct gfx_event));
			w->events.tail = (w->events.tail + 1) % GFX_MAX_EVENTS;
			ret = 0;
		}
	});
	return ret;
}

int kernel_gfx_draw_contoured_box(struct window* w, int x, int y, int width, int height, color_t color) 
{
	kernel_gfx_draw_rectangle(w, x, y, width, height, color);
	kernel_gfx_draw_rectangle(w, x, y, width-1, 1, COLOR_FACE_LIGHT);
	kernel_gfx_draw_rectangle(w, x, y, 1, height, COLOR_FACE_LIGHT);
	kernel_gfx_draw_rectangle(w, x+width-1, y, 1, height, COLOR_FACE_SHADOW);
	kernel_gfx_draw_rectangle(w, x, y+height-1, width-1, 1, COLOR_FACE_SHADOW);
	kernel_gfx_draw_rectangle(w, x, y+height, width-1, 1, COLOR_FACE_LIGHT);

	return 0;
}

int gfx_button(int x, int y, int width, int height, char* name)
{
	return gfx_button_ext(x, y, width, height, name, COLOR_FACE);
}

int gfx_button_ext(int x, int y, int width, int height, char* name, color_t color)
{
	kernel_gfx_draw_rectangle($process->current->gfx_window, x, y, width, height, color);
	kernel_gfx_draw_rectangle($process->current->gfx_window, x, y, width-1, 1, COLOR_FACE_LIGHT);
	kernel_gfx_draw_rectangle($process->current->gfx_window, x, y, 1, height, COLOR_FACE_LIGHT);
	kernel_gfx_draw_rectangle($process->current->gfx_window, x+width-1, y, 1, height, COLOR_FACE_SHADOW);
	kernel_gfx_draw_rectangle($process->current->gfx_window, x, y+height-1, width-1, 1, COLOR_FACE_SHADOW);
	kernel_gfx_draw_rectangle($process->current->gfx_window, x, y+height, width-1, 1, COLOR_FACE_LIGHT);

	// /* center the text */
	// int text_width = strlen(name)*PIXELS_PER_CHAR;
	// int text_height = 8;
	// int text_x = x + (width/2) - (text_width/2);
	// int text_y = y + (height/2) - (text_height/2);

	kernel_gfx_draw_text($process->current->gfx_window, x+4, y+4, name, COLOR_INK);

	return 0;
}

int gfx_event_loop(struct gfx_event* event, gfx_event_flag_t flags)
{

	ERR_ON_NULL($process->current->gfx_window);
	/**
	 * The gfx event loop is PCB specific,
	 * checks if there is an event if true return.
	 * Else block.
	 */
	while(1){
		if($process->current->gfx_window->events.tail == $process->current->gfx_window->events.head){
			/* A program killed while it waits exits when the call returns (pcb_kill) */
			if($process->current->kill_pending){
				return -1;
			}

			if(flags & GFX_EVENT_BLOCKING){
				/* FIXME: Should not global block, perhaps window manager block queue? */
				$process->current->state = BLOCKED;
				kernel_yield();
			} else {
				return -1;
			}
			continue;
		}
		
		SPINLOCK($process->current->gfx_window, {
			memcpy(event, &$process->current->gfx_window->events.list[$process->current->gfx_window->events.tail], sizeof(struct gfx_event));
			$process->current->gfx_window->events.tail = ($process->current->gfx_window->events.tail + 1) % GFX_MAX_EVENTS;
		});
		return 0;
	}
}

/**
 * @brief Draws a rectangle onto the inner framebufferfor currently running process.
 * 
 * @param w window to draw to
 * @param x coordinate
 * @param y coordiante
 * @param width of rectangle
 * @param height of rectangle
 * @param color
 * @return int 0 on success, less than 0 on error
 */
int kernel_gfx_draw_rectangle(struct window* w, int x, int y, int width, int height, color_t color)
{
	ERR_ON_NULL(w);

	spin_lock(&w->buffer_lock);

	/* only draw rectangle inside window. Compared without adding, so an app's huge width can't wrap around and fit */
	if(x < 0 || y < 0 || width > w->inner_width - x || height > w->inner_height - y){
		spin_unlock(&w->buffer_lock);
		return -2;
	}

	/**
	 * A row at a time: a window's buffer is a byte a pixel, pitch bytes a row. Setting each pixel with putpixel took 15
	 * instructions a pixel, and the Editor fills 140,000 to 250,000 pixels a frame. An empty or negative size draws
	 * nothing, as the loops did.
	 */
	uint8_t* row = w->inner + y*w->pitch + x;
	for(int j = 0; j < height && width > 0; j++, row += w->pitch){
		memset(row, color, width);
	}

	spin_unlock(&w->buffer_lock);
	return 0;
}

int kernel_gfx_draw_pixel(struct window* w, int x, int y, color_t color)
{
	ERR_ON_NULL(w);

	spin_lock(&w->buffer_lock);

	/* only draw rectangle inside window */
	if(x < 0 || y < 0 || x >= w->inner_width || y >= w->inner_height){
		spin_unlock(&w->buffer_lock);
		return -2;
	}

	putpixel(w->inner, x, y, color, w->pitch);

	spin_unlock(&w->buffer_lock);
	return 0;
}

/**
 * Draws an image into a window's content at x, y, leaving the window as it is where the image is COLOR_TRANSPARENT.
 * Whatever falls outside the content isn't drawn.
 */
int kernel_gfx_draw_image(struct window* w, int x, int y, const struct image* image)
{
	ERR_ON_NULL(w);
	ERR_ON_NULL(image);

	spin_lock(&w->buffer_lock);

	/* The rows and columns of the image that land inside the window */
	int left = x < 0 ? -x : 0;
	int top = y < 0 ? -y : 0;
	int right = image->width < w->inner_width - x ? image->width : w->inner_width - x;
	int bottom = image->height < w->inner_height - y ? image->height : w->inner_height - y;

	for (int row = top; row < bottom; row++){
		const uint8_t* source = image->pixels + row * image->width;
		for (int column = left; column < right; column++){
			if(source[column] != COLOR_TRANSPARENT){
				putpixel(w->inner, x + column, y + row, source[column], w->pitch);
			}
		}
	}

	spin_unlock(&w->buffer_lock);
	return 0;
}

/**
 * @brief Draws a character to the framebuffer of currently running process.
 * 
 * @param x coordinate
 * @param y coordiante
 * @param c character
 * @param color 
 * @return int 0 on success, less than 0 on error.
 */
int kernel_gfx_draw_char(struct window* w, int x, int y, unsigned char c, unsigned char color)
{

	ERR_ON_NULL(w);

	/* font8x8_basic has only the 128 ASCII characters; anything above draws as a blank (#83) */
	if(c >= 128) return 0;

	spin_lock(&w->buffer_lock);

	/**
	 * A row of the font is its 8 pixels, bit 0 the leftmost. A character wholly inside the window, as text nearly always
	 * is, is drawn without checking each pixel, and each row stops after its last set bit.
	 */
	if(x >= 0 && y >= 0 && x <= w->inner_width - 8 && y <= w->inner_height - 8){
		uint8_t* row = w->inner + y*w->pitch + x;
		for (int l = 0; l < 8; l++, row += w->pitch) {
			unsigned int bits = font8x8_basic[c][l];
			for (int i = 0; bits != 0; i++, bits >>= 1) {
				if (bits & 1) {
					row[i] = color;
				}
			}
		}
	} else {
		for (int l = 0; l < 8; l++) {
			for (int i = 0; i < 8; i++) {
				if (font8x8_basic[c][l] & (1 << i)) {

					if((x)+i < 0 || (y)+l < 0 || (x)+i >= w->inner_width || (y)+l >= w->inner_height)
						continue;
					putpixel(w->inner, (x)+i, (y)+l, color, w->pitch);
				}
			}
		}
	}
	spin_unlock(&w->buffer_lock);

	return 0;
}

/**
 * Moves the window, setting x and y together with interrupts off, so the window server never takes half a move. Marks
 * it changed, so where it was and where it is are both redrawn (#180).
 */
void kernel_gfx_set_position(struct window* w, int x, int y)
{
	ENTER_CRITICAL();
	w->x = x;
	w->y = y;
	w->changed = 1;
	LEAVE_CRITICAL();
}

void gfx_commit()
{
	if($process->current->gfx_window == NULL)
		return;
	$process->current->gfx_window->changed = 1;
	gfx_composition_wake();
}

/**
 * Marks w as partway through drawing a frame, which the window server doesn't show until gfx_frame_end (window.h's
 * drawing). Called before the frame's pixels are written: an app's draw calls (gfx_syscall_hook) and a terminal's
 * commit. The time is set first, so the window server never sees drawing with an old one.
 */
void gfx_frame_begin(struct window* w)
{
	if(w->drawing){
		return;
	}
	w->drawing_since = timer_get_ms();
	COMPILER_BARRIER();
	w->drawing = true;
}

/* Ends the frame w is partway through drawing, if it is, so the window server shows it */
void gfx_frame_end(struct window* w)
{
	if(!w->drawing){
		return;
	}
	w->changed = 1;
	w->drawing = false;
	gfx_composition_wake();
}

/**
 * Ends an app's frame as it reads its next event, and waits until the window server has shown it, up to
 * GFX_PRESENT_WAIT_MS. Otherwise, with an event already waiting, as during a drag, the app would start its next frame
 * before the window server ran, and the window would stay partway drawn for as long as the drag went on.
 *
 * The window server lets it go after copying the frame, or at once if the window isn't on screen (__ws_release_presenters).
 * Events pushed to the window wake its owner too, so it waits again until presenter is cleared. With interrupts off
 * from the frame's end to the wait, the window server can't take the frame before presenter is set.
 */
void gfx_present(void)
{
	struct pcb* current = $process->current;
	struct window* w = current->gfx_window;
	if(w == NULL || !w->drawing){
		return;
	}

	uint32_t deadline = timer_get_ms() + GFX_PRESENT_WAIT_MS;

	ENTER_CRITICAL();
	w->presenter = current;
	gfx_frame_end(w);
	while(w->presenter == current && !current->kill_pending){
		int left = (int)(deadline - timer_get_ms());
		if(left <= 0){
			break;
		}
		kernel_wait(left);
	}
	w->presenter = NULL;
	LEAVE_CRITICAL();
}

/**
 * @brief kernel_gfx_draw_char wrapper for strings
 * 
 * @param x 
 * @param y 
 * @param str string to write.
 * @param color 
 * @return int 0 on success, less than 0 on error.
 */
int kernel_gfx_draw_text(struct window* w, int x, int y, const char* str, unsigned char color)
{
	ERR_ON_NULL(w);

	for (int i = 0; i < strlen(str); i++){
		if(x+(i*8) >= w->inner_width-10){
			y += 8;
			x = 0;
		}
		kernel_gfx_draw_char(w, x+(i*8), y, str[i], color);
	}

	return 0;
}

/* A title or header has to fit with its terminating 0, and a thread without a window has none to set */
int kernel_gfx_set_title(const char* title)
{
	if(title == NULL || $process->current->gfx_window == NULL || strlen(title) >= GFX_MAX_WINDOW_NAME_SIZE)
		return -1;
	
	memset($process->current->gfx_window->name, 0, GFX_MAX_WINDOW_NAME_SIZE);
	memcpy($process->current->gfx_window->name, title, strlen(title));
	/* The window server draws it, so the window has to be composited again */
	$process->current->gfx_window->changed = 1;

	return 0;
}

int kernel_gfx_set_header(const char* header)
{
	if(header == NULL || $process->current->gfx_window == NULL || strlen(header) >= GFX_MAX_WINDOW_NAME_SIZE)
		return -1;
	
	memset($process->current->gfx_window->header, 0, GFX_MAX_WINDOW_NAME_SIZE);
	memcpy($process->current->gfx_window->header, header, strlen(header));
	$process->current->gfx_window->changed = 1;

	return 0;
}

#define ABS(N) ((N<0)?(-N):(N))

/* Line coordinates beyond this are rejected, so one line can't keep the pixel loop running for long */
#define GFX_LINE_MAX_COORD 4096
#define GFX_LINE_COORD_OK(v) ((v) >= -GFX_LINE_MAX_COORD && (v) <= GFX_LINE_MAX_COORD)

/* Writes one pixel of a window's content, skipping it if it's outside the window. The caller holds w->buffer_lock. */
static void __window_put_pixel(struct window* w, int x, int y, unsigned char color)
{
	if(x < 0 || y < 0 || x >= w->inner_width || y >= w->inner_height) return;
	putpixel(w->inner, x, y, color, w->pitch);
}

/**
plotLine(x0, y0, x1, y1)
	dx = abs(x1 - x0)
	sx = x0 < x1 ? 1 : -1
	dy = -abs(y1 - y0)
	sy = y0 < y1 ? 1 : -1
	error = dx + dy
	
	while true
		plot(x0, y0)
		if x0 == x1 && y0 == y1 break
		e2 = 2 * error
		if e2 >= dy
			if x0 == x1 break
			error = error + dy
			x0 = x0 + sx
		end if
		if e2 <= dx
			if y0 == y1 break
			error = error + dx
			y0 = y0 + sy
		end if
	end while
*/

void kernel_gfx_draw_line(struct window* w, int x0, int y0, int x1, int y1, unsigned char color)
{  
	/**
	 * x is the row and y the column (see the pixel write below), and callers rely on that.
	 * Every pixel is clipped to the window, so a line crossing an edge is cut off there
	 * instead of being dropped.
	 */
	if(!GFX_LINE_COORD_OK(x0) || !GFX_LINE_COORD_OK(y0) || !GFX_LINE_COORD_OK(x1) || !GFX_LINE_COORD_OK(y1))
		return;

	int dx, dy, sx, sy, error;
	int t1 = x1-x0;
	int t2 = y1-y0;
	dx= ABS(t1);
	sx = x0 < x1 ? 1 : -1;
	dy=-(ABS(t2));  
	sy = y0 < y1 ? 1 : -1;

	error = dx + dy;

	spin_lock(&w->buffer_lock);
	while(1)
	{
		/* Row x0, column y0 */
		__window_put_pixel(w, y0, x0, color);
		if (x0 == x1 && y0 == y1) break;
		int e2 = 2*error;

		if( e2 >= dy){
			if (x0 == x1) break;
			error = error + dy;
			x0 = x0 + sx;
		}

		if( e2 <= dx){
			if (y0 == y1) break;
			error = error + dx;
			y0 = y0 + sy;
		}
	}
	spin_unlock(&w->buffer_lock);
}

static void kernel_gfx_draw_circle_helper(struct window* w, int xc, int yc, int x, int y, unsigned char color, bool_t fill)
{
    // Draw the circle outline
    __window_put_pixel(w, xc + x, yc + y, color);
    __window_put_pixel(w, xc - x, yc + y, color);
    __window_put_pixel(w, xc + x, yc - y, color);
    __window_put_pixel(w, xc - x, yc - y, color);
    __window_put_pixel(w, xc + y, yc + x, color);
    __window_put_pixel(w, xc - y, yc + x, color);
    __window_put_pixel(w, xc + y, yc - x, color);
    __window_put_pixel(w, xc - y, yc - x, color);

    // Fill the circle if the flag is set
    if (fill)
    {
        for (int i = xc - x; i <= xc + x; i++) {
            for (int j = yc - y + 1; j < yc + y; j++) {
                __window_put_pixel(w, i, j, color);
            }
        }

        for (int i = xc - y; i <= xc + y; i++) {
            for (int j = yc - x + 1; j < yc + x; j++) {
                __window_put_pixel(w, i, j, color);
            }
        }
    }
}

// using Bresenham's algorithm
void kernel_gfx_draw_circle(struct window* w, int xc, int yc, int r, unsigned char color, bool_t fill)
{
    int x = 0, y = r;
    int d = 3 - 2 * r;

    spin_lock(&w->buffer_lock);
    kernel_gfx_draw_circle_helper(w, xc, yc, x, y, color, fill);

    while (y >= x)
    {
        x++;

        if (d > 0)
        {
            y--;
            d = d + 4 * (x - y) + 10;
        }
        else
        {
            d = d + 4 * x + 6;
        }

        kernel_gfx_draw_circle_helper(w, xc, yc, x, y, color, fill);
    }
    spin_unlock(&w->buffer_lock);
}


int kernel_gfx_draw_section(int x, int y, int width, int height, const char* name)
{

	return 0;
}

#define GFX_MAX_FMT 50
int kernel_gfx_draw_format_text(struct window* w, int x, int y, unsigned char color, const char* fmt, ...)
{
	va_list args;

	int x_offset = 0;
	int written = 0;
	char str[GFX_MAX_FMT];
	int num = 0;

	va_start(args, fmt);

	while (*fmt != '\0') {

		if(x+(x_offset*PIXELS_PER_CHAR) >= w->inner_width){
			y += 8;
			written += x_offset;
			x_offset = 0;
		}

		switch (*fmt)
		{
			case '%':
				memset(str, 0, GFX_MAX_FMT);
				switch (*(fmt+1))
				{
					case 'd':
						num = va_arg(args, int);
						itoa(num, str);
						kernel_gfx_draw_text(w, x+(x_offset*PIXELS_PER_CHAR), y, str, color);
						x_offset += strlen(str);
						break;
					case 'i':
						num = va_arg(args, int);
						unsigned int bytes[4];
						bytes[0] = (num >> 24) & 0xFF;
						bytes[1] = (num >> 16) & 0xFF;
						bytes[2] = (num >> 8) & 0xFF;
						bytes[3] = num & 0xFF;
						x_offset +=  kernel_gfx_draw_format_text(w, x+(x_offset*PIXELS_PER_CHAR), y, color, "%d.%d.%d.%d", bytes[3], bytes[2], bytes[1], bytes[0]);
						break;
					case 'p': ; /* p for padded int */
						num = va_arg(args, int);
						itoa(num, str);

						if(strlen(str) < 6){
							int pad = 6-strlen(str);
							for (int i = 0; i < pad; i++){
								kernel_gfx_draw_char(w, x+(x_offset*PIXELS_PER_CHAR), y,'0', color);
								x_offset++;
							}
						}
								dbgprintf("OFFSET %d\n", strlen(str));

						kernel_gfx_draw_text(w, x+(x_offset*PIXELS_PER_CHAR), y, str, color);
						x_offset += strlen(str);
						break;
					case 'x':
					case 'X': ;
						num = va_arg(args, int);
						itohex(num, str);
						kernel_gfx_draw_text(w, x+(x_offset*PIXELS_PER_CHAR), y, str, color);
						x_offset += strlen(str);
						break;
					case 's': ;
						char* str_arg = va_arg(args, char *);
						kernel_gfx_draw_text(w, x+(x_offset*PIXELS_PER_CHAR), y, str_arg, color);
						x_offset += strlen(str_arg);
						break;
					case 'c': ;
						char char_arg = (char)va_arg(args, int);
						kernel_gfx_draw_char(w, x+(x_offset*PIXELS_PER_CHAR), y, char_arg, color);
						x_offset++;
						break;
					default:
						kernel_gfx_draw_char(w, x+(x_offset*PIXELS_PER_CHAR), y, *fmt, color);
						fmt--;
						x_offset++;
						written++;
						break;
				}
				fmt++;
				break;
			case '\n':
				y += 8;
				written += x_offset;
				x_offset = 0;
				break;
			default:  

				kernel_gfx_draw_char(w, x+(x_offset*PIXELS_PER_CHAR), y, *fmt, color);
				x_offset++;
				written++;
			}
		fmt++;
	}
	written += x_offset;
	gfx_commit();
	return written;
}
