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
#include "res/top_button.xpm"
#include "menu.h"

// TODO: clean up main(), create proper menu logic
//       add the different buttons (play, pause, etc)
//       add directory handling + text scrolling
//       add volume bar & scrolling text on top
//       then work on libav parts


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


static size_t label_num = 5;
Label labels[5] = {
    {.action = REG, .text = "Hello", .sub_win = 0},
    {.action = REG, .text = "World", .sub_win = 0},
    {.action = REG, .text = "Menu",  .sub_win = 0},
    {.action = REG, .text = "Made",  .sub_win = 0},
    {.action = EXIT, .text = "Exit",  .sub_win = 0}
};

struct Label_Colors l_colors = {
    0xffffff, 0x1d1d1d,
    0x224eb7, 0xffffff
};


void init_label_gc(Display *disp) {
    unsigned long value_mask = GCForeground | GCBackground | GCFillStyle;
    XGCValues *values = malloc(sizeof(XGCValues));
    values->foreground = l_colors.fg;
    values->background = l_colors.bg;
    values->fill_style = FillSolid;
    
    for (size_t i = 0; i < label_num; i++) {
        labels[i].gc = XCreateGC(disp, labels[i].win, value_mask, values);
    }

    free(values);
}

void map_labels(Display *disp) {
    for (size_t i = 0; i < label_num; i++) {
        XMapWindow(disp, labels[i].win);
        XClearWindow(disp, labels[i].win);
        XDrawImageString(disp, labels[i].win, labels[i].gc, 2, 14, labels[i].text, strlen(labels[i].text));
    }   
}

void unmap_labels(Display *disp) {
    for (size_t i = 0; i < label_num; i++) {
        XClearWindow(disp, labels[i].win);
        XUnmapWindow(disp, labels[i].win);
    }   
}

void create_base_win(Display *disp, Base_window *b_win) {
    screen = DefaultScreen(disp);
    unsigned long temp_mask;

    d_depth = DefaultDepth(disp, screen);

    b_win->attr.border_pixel = 0x0;
    b_win->attr.background_pixel = 0xFFFFFF;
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
    XSetForeground(disp, gc, BlackPixel(disp, screen));
    XSetBackground(disp, gc, WhitePixel(disp, screen));

    screen = DefaultScreen(disp);

    XSetWindowAttributes button_attr;
    button_attr.border_pixel = 0x0;
    button_attr.background_pixel = 0xFFFFFF;
    button_attr.event_mask = ButtonPressMask | ExposureMask;

    XSetWindowAttributes label_attr;
    label_attr.border_pixel = 0x0;
    label_attr.background_pixel = 0xFFFFFF;
    label_attr.event_mask = ButtonPressMask | ExposureMask | EnterWindowMask | LeaveWindowMask;

    unsigned long temp_mask = CWBackPixel | CWBorderPixel | CWEventMask;


    struct Window_specs button = {15, 14, 0, 0, 0, DefaultDepth(disp, screen), button_attr};
    Window button_win = XCreateWindow(
        disp, base_win.win, 
        button.pos_x, button.pos_y, 
        button.win_width, button.win_height,
        button.border_width, button.depth, 
        InputOutput, DefaultVisual(disp, screen),
        temp_mask, &button.attr
    );

    Pixmap p_top_button, top_button_mask;
    status = XpmCreatePixmapFromData(disp, button_win, xpm_button, &p_top_button, &top_button_mask, &xpm_attr);

    int top_button = 10;
    int y_place = top_button;
    for (size_t i = 0; i < label_num; i++) {
        labels[i].win = create_label_win(disp, base_win.win, label_attr, temp_mask, top_button, y_place );

        y_place += LABEL_HEIGHT;
    }

    init_label_gc(disp);

    XSetClipOrigin(disp, gc, 0, 0);
    XMapWindow(disp, button_win);
    XMapWindow(disp, base_win.win);

    uintptr_t prev = 0;

    char *clicked = "CLICKED!";
    _Bool mapped = 0x0;
    int current_label = 0;

    for (;;) {
        while (XPending(disp)) {
            XNextEvent(disp, &event);
            switch (event.type) {
            case Expose:
                if (event.xexpose.count == 0) {
                    XSetClipOrigin(disp, gc, 0, 0);
                    XCopyArea(disp, p_main, base_win.win, gc, 0, 0, 275, 348, 0, 0);
                    XCopyArea(disp, p_top_button, button_win, gc, 0, 0, 15, 14, 0, 0);

                }
                break;
            case ButtonPress:
                if (event.xbutton.button == Button1) {
                    if (button_win == event.xbutton.window) {
                        mapped ? unmap_labels(disp) : map_labels(disp);
                        mapped ^= 0x1;
                    } 

                    if (labels[current_label].win == event.xbutton.window) {
                        if (labels[current_label].action == EXIT) {
                            goto end;
                        }
                        XDrawImageString(disp, labels[current_label].win, labels[current_label].gc, 2, 14, clicked, strlen(clicked));
                    } 
                    if (base_win.win == event.xbutton.window) {
                        if (mapped) unmap_labels(disp);
                        mapped ^= 0x1;
                    }
                }   
                break;
            case EnterNotify:
                for (size_t i = 0; i < label_num; i++) {
                    if (labels[i].win == event.xcrossing.window) {
                        current_label = i;
                        break;
                    } 
                }   
                XSetWindowBackground(disp, event.xcrossing.window, l_colors.highlight_bg);
                XSetForeground(disp, labels[current_label].gc, l_colors.highlight_fg);
                XSetBackground(disp, labels[current_label].gc, l_colors.highlight_bg);
                XClearWindow(disp, event.xcrossing.window);
                XDrawImageString(disp, labels[current_label].win, labels[current_label].gc, 2, 14, labels[current_label].text, strlen(labels[current_label].text));

                break;
            case LeaveNotify:
                XSetWindowBackground(disp, event.xcrossing.window, l_colors.bg);
                XSetForeground(disp, labels[current_label].gc, l_colors.fg);
                XSetBackground(disp, labels[current_label].gc, l_colors.bg);
                XClearWindow(disp, event.xcrossing.window);
                XDrawImageString(disp, labels[current_label].win, labels[current_label].gc, 2, 14, labels[current_label].text, strlen(labels[current_label].text));
                break;
            }

        }
    }
end:
    for (size_t i = 0; i < 5; i++) {
        XUnmapWindow(disp, labels[i].win);
        XDestroyWindow(disp, labels[i].win);
    }
    XUnmapWindow(disp, base_win.win);
    XDestroyWindow(disp, base_win.win);
    XCloseDisplay(disp);

    return 0;
}
