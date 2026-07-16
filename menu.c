#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>

#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/Xos.h>

/*
    NULL -> FILES -> Skins (Open, Default, etc) -> NULL
*/


// enum Token_Type {
//     LEFT_PAREN, RIGHT_PAREN, 
//     LEFT_CURLY, RIGHT_CURLY,
//     COMMA, STRING,
//     EOF
// };

/*
    Large window upon which the labels reside, so as to allow
    margin border when mouse is on a label
*/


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

// Label labels[] = {
//     {.action = REG, .text = "Hello"},
//     {.action = REG, .text = "World"},
//     {.action = REG, .text = "Menu"},
//     {.action = REG, .text = "Made"},
//     {.action = EXIT, .text = "Exit"}
// };

typedef struct {
    Label *label;
    uintptr_t xored;
} M_Node;


M_Node *create_node(Label *label) {
    M_Node *node = malloc(sizeof(*node));
    memset(node, 0, sizeof(*node));
    node->label = label;
    return node;
}

typedef struct {
    M_Node *start;
    M_Node *end;
} Menu_List;

void append_label(Menu_List *ll, Label *label) {
    if (ll->end == NULL) {
        assert(ll->start == NULL);
        ll->end = create_node(label);
        ll->start = ll->end;
    } else {
        M_Node *node = create_node(label);
        node->xored = (uintptr_t)ll->end;
        ll->end->xored ^= (uintptr_t)node;
        ll->end = node;
    }
}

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


M_Node *next_node(M_Node *node, uintptr_t *prev)
{
    M_Node *next = (M_Node*)(node->xored^(*prev));
    *prev = (uintptr_t)node;
    return next;
}
