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

#include "res/test_2.xpm"
#include "menu.h"

static int screen;
static int d_depth;
static XpmAttributes xpm_attr;


typedef struct {
    char *win_name;
    char *icon_name;
    Pixmap icon;

    uint16_t win_width;
    uint16_t win_height;
    
    XSetWindowAttributes attr;
    Window win;
} Base_window;

struct Window_specs {
    uint16_t win_width;
    uint16_t win_height;

    uint16_t pos_x;
    uint16_t pos_y;

    uint16_t border_width;
    uint16_t depth;

    XSetWindowAttributes attr;
};



void create_base_win(Display *disp, Base_window *b_win) {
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

void set_hints(Display *disp, Window win, uint16_t win_width, uint16_t win_height) {
    XWMHints *wm_hints = XAllocWMHints();
    assert(wm_hints != NULL);
    XSizeHints *wm_size = XAllocSizeHints();
    assert(wm_size != NULL);

    wm_size->flags = USPosition | USSize | PMaxSize;
    wm_size->max_width = win_width;
    wm_size->max_height = win_height;

    wm_hints->initial_state = NormalState;
    wm_hints->flags = StateHint;

    XSetWMHints(disp, win, wm_hints);
    XSetWMNormalHints(disp, win, wm_size);

    XFree(wm_hints);
    XFree(wm_size);
}

int main() {
    Display *disp;
    disp = XOpenDisplay("");
    Base_window base_win = {
        .win_name = "Shinon", 
        .icon_name = "Sh",
        .win_width = 275,
        .win_height = 348
    };

    create_base_win(disp, &base_win);
    set_hints(disp, base_win.win, base_win.win_width, base_win.win_height);
    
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

    struct Window_specs menu_win_specs = {
        100, 100, 300, 348, 1, d_depth
    };


    screen = DefaultScreen(disp);

    menu_win_specs.attr.border_pixel = 0x0;
    menu_win_specs.attr.background_pixel = 0xFFFFFF;
    menu_win_specs.attr.event_mask = ButtonPressMask | ExposureMask;
    
    unsigned long temp_mask = CWBackPixel | CWBorderPixel | CWEventMask;
    int top_button = 10;

    Menu_List list = {0};

    int y_place = top_button;
    for (size_t i = 0; i < 5; i++) {
        labels[i].win = create_label_win(disp, base_win.win, menu_win_specs.attr, temp_mask, top_button, y_place );
        y_place += LABEL_HEIGHT;
        append_label(&list, &labels[i]);
    }
    // Window menu_win = XCreateWindow(
    //     disp, base_win.win, menu_win_specs.pos_x, menu_win_specs.pos_y, menu_win_specs.win_width, menu_win_specs.win_height, menu_win_specs.border_width, 
    //     menu_win_specs.depth, InputOutput, DefaultVisual(disp, screen), 
    //     temp_mask, &menu_win_specs.attr
    // );

    // XSetClipMask(disp, gc, main_mask);
    XSetClipOrigin(disp, gc, 0, 0);
    XMapWindow(disp, base_win.win);
    // XMapWindow(disp, menu_win);

    uintptr_t prev = 0;
    for (M_Node *iter = list.start; iter; iter = next_node(iter, &prev)) {
        XMapWindow(disp, iter->label->win);
    }

    for (;;) {
        while (XPending(disp)) {
            XNextEvent(disp, &event);
            switch (event.type) {
            case Expose:
                if (event.xexpose.count == 0) {
                    XSetClipOrigin(disp, gc, 0, 0);
                    XCopyArea(disp, p_main, base_win.win, gc, 0, 0, 275, 348, 0, 0);
                }
                break;
            case ButtonPress:
                if (event.xbutton.button == Button1) {

                }
                break;
            }
        }
    }
    prev = 0;
    for (M_Node *iter = list.start; iter; iter = next_node(iter, &prev)) {
        XUnmapWindow(disp, iter->label->win);
        XDestroyWindow(disp, iter->label->win);
    }
    XUnmapWindow(disp, base_win.win);
    XDestroyWindow(disp, base_win.win);
    XCloseDisplay(disp);

    return 0;
}
