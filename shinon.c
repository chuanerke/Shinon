#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/Xos.h>
#include <X11/Xcms.h>
#include <X11/xpm.h>

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <error.h>
#include <string.h>
#include <unistd.h>
#include <assert.h>

#include "res/test.xpm"

static int screen;
static int d_depth;
static XpmAttributes xpm_attr;


struct Base_window {
    char *win_name;
    char *icon_name;
    Pixmap icon;

    uint16_t win_width;
    uint16_t win_height;
    
    XSetWindowAttributes attr;
    Window win;
};

typedef struct Base_window Base_window;




// void set_win_values(Base_window *win, char *win_name, char *icon_name, char *icon_bitmap, int16_t win_width, int16_t win_height) {

// }

void create_win(Display *disp, Base_window *b_win) {
    screen = DefaultScreen(disp);
    unsigned long temp_mask;



    d_depth = DefaultDepth(disp, screen);

    b_win->attr.border_pixel = 0x0;
    b_win->attr.background_pixel = 0xA020F0;
    b_win->attr.event_mask = ButtonPressMask | ExposureMask;
    
    temp_mask = CWBackPixel | CWBorderPixel | CWEventMask;
    
    b_win->win = XCreateWindow(
        disp, RootWindow(disp, screen), 0, 0, b_win->win_width, b_win->win_height, 2, 
        d_depth, InputOutput, DefaultVisual(disp, screen), 
        temp_mask, &b_win->attr
    );

    XTextProperty win_name, icon_name;
    XStringListToTextProperty(&(b_win->win_name), 1, &win_name);
    XSetWMName(disp, b_win->win, &win_name);
    XStringListToTextProperty(&(b_win->icon_name), 1, &icon_name);
    XSetWMIconName(disp, b_win->win, &icon_name);

}


void set_hints(Display *disp, Base_window b_win) {
    XWMHints *wm_hints = XAllocWMHints();
    assert(wm_hints != NULL);
    XSizeHints *wm_size = XAllocSizeHints();
    assert(wm_size != NULL);

    wm_size->flags = USPosition | USSize | PMaxSize;
    wm_size->max_width = b_win.win_width;
    wm_size->max_height = b_win.win_height;

    wm_hints->initial_state = NormalState;
    wm_hints->flags = StateHint;

    XSetWMHints(disp, b_win.win, wm_hints);
    XSetWMNormalHints(disp, b_win.win, wm_size);

    XFree(wm_hints);
    XFree(wm_size);
}

// GC create_gc() {

// }


// void redraw() {

// }

// void free_resources() [

// ]

// void handle_errors() {

// }

int main() {
    Display *disp;
    disp = XOpenDisplay("");
    struct Base_window base_win = {
        .win_name = "Shinon", 
        .icon_name = "Sh",
        .win_width = 275,
        .win_height = 232
    };

    create_win(disp, &base_win);
    set_hints(disp, base_win);
    

    GC gc;
    gc = XCreateGC(disp, base_win.win, 0, NULL);
    XEvent event;


    xpm_attr.color_key = XPM_COLOR;
    xpm_attr.valuemask = XpmColorKey | XpmColorTable;

    Pixmap p_main, main_mask;
    int status = XpmCreatePixmapFromData(disp, base_win.win, xpm_main, &p_main, &main_mask, &xpm_attr);
    printf("%d\n", status);
        XSetForeground(disp, gc, WhitePixel(disp, screen));
    XSetBackground(disp, gc, BlackPixel(disp, screen));

    XSetClipMask(disp, gc, main_mask);
    XSetClipOrigin(disp, gc, 0, 0);
    XMapWindow(disp, base_win.win);

    for (;;) {
        while (XPending(disp)) {
            XNextEvent(disp, &event);
            switch (event.type) {
            case Expose:
                if (event.xexpose.count == 0) {
                    XSetClipOrigin(disp, gc, 0, 0);
                    XCopyArea(disp, p_main, base_win.win, gc, 0, 0, 275, 232, 0, 0);
                }
                break;
            case ButtonPress:
                if (event.xbutton.button == Button1) {

                }
                break;
            }
        }
    }
    XUnmapWindow(disp, base_win.win);
    XDestroyWindow(disp, base_win.win);
    XCloseDisplay(disp);

    return 0;
}
    XEvent event;

