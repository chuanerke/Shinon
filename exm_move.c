#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/Xos.h>

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <error.h>
#include <string.h>
#include <unistd.h>

#define neko_width 33
#define neko_height 33
static unsigned char neko_bits[] = {
    0xff,0xff,0xff,0xff,0x01,0xff,0xff,0xff,0xff,0x01,0xff,0xff,0xff,0xff,0x01,
    0xff,0xff,0xff,0xff,0x01,0xff,0xef,0xef,0xff,0x01,0xff,0xcf,0xe7,0xff,0x01,
    0xff,0xc7,0xc7,0xff,0x01,0xff,0x87,0xc3,0xff,0x01,0xff,0x83,0x83,0xff,0x01,
    0xff,0x03,0x80,0xff,0x01,0xff,0x23,0x88,0xff,0x01,0xff,0x23,0x88,0xff,0x01,
    0xff,0x23,0x88,0xff,0x01,0xff,0x03,0x80,0xff,0x01,0xff,0x3b,0xb9,0xff,0x01,
    0xff,0x07,0xc0,0xff,0x01,0xff,0x0f,0xe0,0xff,0x01,0xff,0x7f,0xfc,0xff,0x01,
    0xff,0x7f,0xfc,0xff,0x01,0xff,0x3f,0xf8,0xff,0x01,0xff,0x1f,0xf0,0xff,0x01,
    0xff,0x0f,0xe0,0xff,0x01,0xff,0x0f,0xe0,0xff,0x01,0xff,0x0c,0x61,0xfe,0x01,
    0x7f,0x18,0x31,0xfc,0x01,0x7f,0x10,0x11,0xfc,0x01,0xff,0x11,0x11,0xff,0x01,
    0x7f,0x90,0x13,0x8c,0x01,0xff,0xff,0xff,0xff,0x01,0xff,0xff,0xff,0xff,0x01,
    0xff,0xff,0xff,0xff,0x01,0xff,0xff,0xff,0xff,0x01,0xff,0xff,0xff,0xff,0x01 
};



#define S_WIDTH 275
#define S_HEIGHT 430
#define B_WIDTH 5

// #define WIN_NAME "Shinon"
// #define ICON_NAME "Sh"

static Display *disp;
static int screen;
static Window win, rover;  
static GC gc;
static XSetWindowAttributes attr;
static XWindowChanges alter;
static XSizeHints wmsize;
static XWMHints wmhints;
static XTextProperty x_win_name, x_icon_name;
static uint32_t value_mask;

static char *win_name = "Shinon";
static char *icon_name = "Sh";


uint32_t black, white;

void init_x() {
    disp = XOpenDisplay((char *)0);
    screen = DefaultScreen(disp);


    black = BlackPixel(disp, screen);
    white = WhitePixel(disp, screen);

    attr.background_pixel = WhitePixel(disp, screen);
    attr.border_pixel = BlackPixel(disp, screen);
    attr.event_mask = ExposureMask | ButtonPressMask | KeyPressMask | StructureNotifyMask;
    
    value_mask = CWBackPixel | CWBorderPixel | CWEventMask;

    // win = XCreateSimpleWindow(disp, DefaultRootWindow(disp), 0, 0, S_WIDTH, S_HEIGHT, B_WIDTH, white, black);
    win = XCreateWindow(
        disp, RootWindow(disp, screen), 200, 200, S_WIDTH, S_HEIGHT, 
        B_WIDTH, DefaultDepth(disp, screen), InputOutput, DefaultVisual(disp, screen),
        value_mask, &attr
    );

    wmsize.flags = USPosition | USSize;
    XSetWMNormalHints(disp, win, &wmsize);
    wmhints.initial_state = NormalState;
    wmhints.flags = StateHint;
    XSetWMHints(disp, win, &wmhints);
    XStringListToTextProperty(&win_name, 1, &x_win_name);
    XSetWMName(disp, win, &x_win_name);
    XStringListToTextProperty(&icon_name, 1, &x_icon_name);
    XSetWMIconName(disp, win, &x_icon_name);

    attr.background_pixel = BlackPixel(disp, screen);

    rover = XCreateWindow(
        disp, win, 100, 30, 50, 70, 2, DefaultDepth(disp, screen), InputOutput,
        DefaultVisual(disp, screen), value_mask, &attr
    );

    value_mask = CWX | CWY;

    XMapWindow(disp, win);
}

void close_x() {
    // XFreeGC(disp, gc);
    XDestroyWindow(disp, win);
    XCloseDisplay(disp);

    exit(1);
}

int main() {

    init_x();

    XEvent event;
    KeySym key;
    
    int x, y;
    x = 11; 
    y = 12;

    char text[255];
    while (1) {
        alter.x = x;
        alter.y = y;

        XConfigureWindow(disp, rover, value_mask, &alter);
        XFlush(disp);
        XNextEvent(disp, &event);
        

        // if (event.type == Expose && event.xexpose.count == 0) {


        // }
        if (event.type == ConfigureNotify) {
            XMapWindow(disp, rover);
            sleep(1);
            x += 5;
            y += 6;
        }
        if (event.type == KeyPress && XLookupString(&event.xkey, text, 255, &key, 0) == 1) {
            if (text[0] == 'q') {
                close_x();
            }
            printf("%c\n", text[0]);
        }
    }

    return 0;
}