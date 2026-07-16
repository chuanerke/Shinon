#ifndef MENU_H
#define MENU_H

#define LABEL_WIDTH 90
#define LABEL_HEIGHT 23


typedef enum {
    EXIT,
    REG,
} Action;

typedef struct {
    Window win;
    Action action;
    char *text;
    // uintptr_t sub_win;
} Label;

typedef struct {
    Label *label;
    uintptr_t xored;
} M_Node;

typedef struct {
    M_Node *start;
    M_Node *end;
} Menu_List;



Label labels[] = {
    {.action = REG, .text = "Hello"},
    {.action = REG, .text = "World"},
    {.action = REG, .text = "Menu"},
    {.action = REG, .text = "Made"},
    {.action = EXIT, .text = "Exit"}
};
M_Node *create_node(Label *label);
void append_label(Menu_List *ll, Label *label);
Window create_label_win(Display *disp, Window base_win, XSetWindowAttributes attr, unsigned long mask, int init_x, int init_y);
M_Node *next_node(M_Node *node, uintptr_t *prev);

#endif