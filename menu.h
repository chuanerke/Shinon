#ifndef MENU_H
#define MENU_H

#define LABEL_WIDTH 90
#define LABEL_HEIGHT 24


typedef enum {
    REG,
    OPEN_DIR,
    PARENT,
    EXIT
} Action;

typedef struct {
    Window win;
    Action action;
    char *text;
    GC gc;
    uintptr_t sub_win;
} Label;    

struct Label_Colors {
    int bg;
    int fg;
    int highlight_bg;
    int highlight_fg;
};


Window create_label_win(Display *disp, Window base_win, XSetWindowAttributes attr, unsigned long mask, int init_x, int init_y);

#endif