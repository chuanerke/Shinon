#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>

#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/Xos.h>

#include "menu.h"

/*
    Large window upon which the labels reside, so as to allow
    margin border when mouse is on a label
*/


Window create_label_win(Display *disp, Window base_win, XSetWindowAttributes attr, unsigned long mask, int init_x, int init_y) {
    int screen = DefaultScreen(disp);

    Window l_win = XCreateWindow(
        disp, base_win, 
        init_x, init_y, 
        LABEL_WIDTH, LABEL_HEIGHT,
        1, DefaultDepth(disp, screen), 
        InputOutput, DefaultVisual(disp, screen),
        mask, &attr
    );



    return l_win;
}
