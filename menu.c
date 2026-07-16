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




M_Node *create_node(Label *label) {
    M_Node *node = malloc(sizeof(*node));
    memset(node, 0, sizeof(*node));
    node->label = label;
    return node;
}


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
