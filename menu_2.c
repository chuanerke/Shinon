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
    Display *disp = XOpenDisplay("");
    int screen = DefaultScreen(disp);

    struct {
        Window id;
        int homemenu;
        int menudepth;
        int shown;
        int action;
    } W[13] = {
        { 0 , 1 , 1 , 0 , 2 } ,
        { 1 , 1 , 1 , 0 , 1100 } ,
        { 2 , 2 , 2 , 0 , 1000 } ,
        { 3 , 2 , 2 , 0 , 3 } ,
        { 4 , 2 , 2 , 0 , 4 } ,
        { 5 , 3 , 3 , 0 , 1000 } ,
        { 6 , 3 , 3 , 0 , 1000 } ,
        { 7 , 4 , 3 , 0 , 5 } ,
        { 8 , 4 , 3 , 0 , 1100 } ,
        { 9 , 5 , 4 , 0 , 1000 } ,
        { 10 , 5 , 4 , 0 , 1000 } ,
        { 11 , 5 , 4 , 0 , 1000 } ,
        { 12 , 0 , 0 , 0 , 0}
    };
    XSetWindowAttributes attr;
    unsigned int mask;
    // XTextProperty window_name, icon_name;
    XEvent event;

    GC gc;
    char *window_name = "Menu";
    char *icon_name = "Me";

    attr.border_pixel = 0xFF0000;
    attr.background_pixel = 0xFFDEAD;
    attr.event_mask = ExposureMask | EnterWindowMask;
    mask = CWBackPixel | CWBorderPixel | CWEventMask;

    Window base_win =  XCreateWindow(
        disp, RootWindow(disp, screen), 350, 400, 400, 400, 2, 
        DefaultDepth(disp, screen), InputOutput, DefaultVisual(disp, screen), 
        mask, &attr
    );
    
    set_hints(disp, base_win, 350, 400);

    attr.background_pixel = 0xFFFFF;
    attr.event_mask = ButtonPressMask | ButtonReleaseMask | ExposureMask | EnterWindowMask | LeaveWindowMask;
    mask = CWBackPixel | CWBorderPixel | CWEventMask;


    W[0].id = XCreateWindow(
        disp, base_win, 50, 50, 90, 20, 2, 
        DefaultDepth(disp, screen), InputOutput, DefaultVisual(disp, screen), 
        mask, &attr
    );

    W[1].id = XCreateWindow(
        disp, base_win, 250, 100, 70, 30, 2, 
        DefaultDepth(disp, screen), InputOutput, DefaultVisual(disp, screen), 
        mask, &attr
    );
    
    W[2].id = XCreateWindow(
        disp, base_win, 70, 60, 90, 20, 2, 
        DefaultDepth(disp, screen), InputOutput, DefaultVisual(disp, screen), 
        mask, &attr
    );

    W[3].id = XCreateWindow(
        disp, base_win, 70, 80, 90, 20, 2, 
        DefaultDepth(disp, screen), InputOutput, DefaultVisual(disp, screen), 
        mask, &attr
    );

    W[4].id = XCreateWindow(
        disp, base_win, 70, 100, 90, 20, 2, 
        DefaultDepth(disp, screen), InputOutput, DefaultVisual(disp, screen), 
        mask, &attr
    );

    W[5].id = XCreateWindow(
        disp, base_win, 140, 90, 60, 10, 2, 
        DefaultDepth(disp, screen), InputOutput, DefaultVisual(disp, screen), 
        mask, &attr
    );

    W[6].id = XCreateWindow(
        disp, base_win, 140, 100, 60, 10, 2, 
        DefaultDepth(disp, screen), InputOutput, DefaultVisual(disp, screen), 
        mask, &attr
    );

    W[7].id = XCreateWindow(
        disp, base_win, 140, 110, 60, 10, 2, 
        DefaultDepth(disp, screen), InputOutput, DefaultVisual(disp, screen), 
        mask, &attr
    );

    W[8].id = XCreateWindow(
        disp, base_win, 140, 120, 60, 10, 2, 
        DefaultDepth(disp, screen), InputOutput, DefaultVisual(disp, screen), 
        mask, &attr
    );

    W[9].id = XCreateWindow(
        disp, base_win, 200, 110, 100, 30, 2, 
        DefaultDepth(disp, screen), InputOutput, DefaultVisual(disp, screen), 
        mask, &attr
    );

    W[10].id = XCreateWindow(
        disp, base_win, 200, 140, 100, 30, 2, 
        DefaultDepth(disp, screen), InputOutput, DefaultVisual(disp, screen), 
        mask, &attr
    );

    W[11].id = XCreateWindow(
        disp, base_win, 200, 170, 100, 30, 2, 
        DefaultDepth(disp, screen), InputOutput, DefaultVisual(disp, screen), 
        mask, &attr
    );

    W[12].id = base_win;
    size_t i;

    XMapWindow(disp, base_win);
    for (i = 0; i < 2; i++) {
        XMapWindow(disp, W[i].id);
        W[i].shown = 1;
    }

    int done = 0;
    int window;

    while (done == 0) {
        XNextEvent(disp, &event);
        window = -1;

        for (i = 0; i < 13; i++) {
            if (W[i].id == event.xany.window) {
                window = i;
                break;
            }
        }

        switch (event.type) {
            case Expose:
                XMapWindow(disp, base_win);
                for (i = 0; i < 12; i++) {
                    if (W[i].shown == 1) XMapWindow(disp, W[i].id);
                }
                break;
            case ButtonPress:
                XUngrabPointer(disp, CurrentTime);
                switch (W[window].action) {
                    case 1000:
                        XBell(disp, 50);
                        break;
                    case 1100:
                        done = 1;
                        break;
                }
                break;
            case ButtonRelease:
                break;
            case EnterNotify:
                if (i == 12) {
                    for (i = 2; i < 12; i++) W[i].shown = 0;
                } else {
                    XSetWindowBackground ( disp , W[ window ].id , 0xFF0000 ) ;
                    XClearWindow ( disp , W[ window ].id ) ;
                    for ( i = 0 ; i < 12 ; i ++) {
                        if ( W[ i ].menudepth > W[ window ].menudepth ) W[ i ].shown = 0 ;
                        if ( W[ i ].homemenu == W[ window ].action ) W[ i ].shown = 1 ;
                    }
                }
                for (i = 0; i < 12; i++) {
                    if (W[i].shown == 1) XMapWindow(disp, W[i].id);
                    else XUnmapWindow(disp, W[i].id);
                }
                XFlush(disp);
                break;
            case LeaveNotify:
                XSetWindowBackground(disp, W[window].id, 0xfffff);
                XClearWindow(disp, W[window].id);
                break;
        }

    }


    XUnmapWindow(disp, base_win);
    XDestroyWindow(disp, base_win);
    XCloseDisplay(disp);



    return 0;
}