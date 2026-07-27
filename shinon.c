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
#include <time.h>
#include <poll.h>
#include <unistd.h>


#include "res/main_2.xpm"
#include "res/top_button.xpm"

#include "sofd/libsofd.h"
#include "miniaudio/miniaudio.h"
#include "audio/audio.h"

/*
    gcc -Wall -Wextra -Wno-unused-variable -std=gnu99 -D \
    HAVE_X11 -lX11 -lXext -lm -lXpm -lpthread -o menu \
    miniaudio/miniaudio.c audio/audio.c sofd/libsofd.c shinon.c
*/

/*
    TODO: 
        Create playlist/directory in bottom part with scrollbar 
        Create playlist file read/write file
        Have drag and drop of files as well

        Create play/pause/stop/volume (+20 -20 db)
        Make time windows (bottom & top) - top using pixmap maybe
        Fix all text related issues & add font
        Fix bottom-part sprite + events
        Create bottom playlist movement/highlight logic
        Make back forward song buttons and logic 
        Create volume bar 
        Create scroll bar
        Create seek bar
        Add drag and drop
        Create multi-win menu
        Create playlist file logic
        Get metadata -> Cover window at right (maybe as new window)
        Filter, FadeIn, FadeOut, Shuffle, Repeat, Lowpass
        Create frequency sliders (maybe)
        Create a cursor
        Final: 
            FFT visualization
            Notifications
            Small graph of Slider changes
            Presets
            Window resizing
*/

#define list_append(xs, x)\
    do {\
        if (xs.count >= xs.capacity) {\
            if (xs.capacity == 0) xs.capacity = 10; else xs.capacity *= 2;\
            xs.songs = realloc(xs.songs, xs.capacity*(sizeof(*xs.songs)));\
        }\
        xs.songs[xs.count++] = x;\
    } while(0)

static int screen;
static int d_depth;
static XpmAttributes xpm_attr;

#define LABEL_WIDTH 90
#define LABEL_HEIGHT 24

#define BUTTON_WIDTH 15
#define BUTTON_HEIGHT 14

#define TB_WIDTH 154
#define TB_HEIGHT 7

#define TB_X_DIS 111
#define TB_Y_DIS 27

#define PL_WIDTH 243
#define PL_HEIGHT 52

#define PL_X_DIS 14
#define PL_Y_DIS 255

#define PL_TIME_DIS 221
#define SC_X_DIS 260

#define TB_DEF_LEN 25

static uint32_t tb_ticker = 0;

typedef enum {
    REG,
    OPEN_DIR,
    URL,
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

struct Color_Pairs {
    int bg;
    int fg;
};

struct Label_Colors {
    struct Color_Pairs normal;
    struct Color_Pairs highlight;
};

typedef struct {
    struct Color_Pairs normal;
    struct Color_Pairs highlight;
    int play_fg;
} Song_colors;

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

typedef struct {
    char *text;
    size_t text_len;
    GC gc;
    GC string_gc;
    Window win;
    Pixmap buffer;
} Titlebar;


struct Window_specs tb_specs = {
    TB_WIDTH, TB_HEIGHT,
    TB_X_DIS, TB_Y_DIS,
    0, 0, 0 
};

typedef struct {
    struct Window_specs specs;
    Window win;
    Pixmap map;
    Pixmap mask;
} Button;

typedef struct {
    const char *link;
    const char *name;
    const char *type;
    uint8_t flags;
} Song;

typedef struct {
    uint16_t count;
    uint16_t capacity;
    Song *songs;
} Playlist;

static Playlist def_pl = {.count = 0, .capacity = 0};
// memset(&default_pl, 0, sizeof(Playlist));

typedef struct {
    GC main_gc;
    GC text_gc;
} SGC;

typedef struct {
    struct Window_specs specs;
    Song_colors colors;
    Window win;
    SGC gc;
    Playlist *curr_playlist;
    Pixmap buffer;
} Playlist_editor;

static Playlist_editor pl_editor = {
    .colors = (Song_colors) {{0xc3b9b0, 0x1d1d1d}, {0x224eb7, 0xffffff}, 0xffffff}
};

#if 0
void read_playlist_from_file();
void write_playlist_to_file();
#endif

Button button;
Titlebar titlebar;

static size_t label_num = 5;
Label labels[5] = {
    {.win = 0, .action = URL, .text = "Shinon", .sub_win = 0},
    {.win = 0, .action = OPEN_DIR, .text = "File", .sub_win = 0},
    {.win = 0, .action = REG, .text = "Playlist",  .sub_win = 0},
    {.win = 0, .action = REG, .text = "Made",  .sub_win = 0},
    {.win = 0, .action = EXIT, .text = "Exit",  .sub_win = 0}
};

struct Label_Colors l_colors = {
    {0xffffff, 0x1d1d1d},
    {0x224eb7, 0xffffff}
};
struct Color_Pairs tb_colors = {0xcab49d, 0x62584c};

void change_menu_color(_Bool enter, Display *disp, int current_label) {
    struct Color_Pairs *ch_colors = &l_colors.normal + enter;

    XSetWindowBackground(disp, labels[current_label].win, ch_colors->bg);
    XSetForeground(disp, labels[current_label].gc, ch_colors->fg);
    XSetBackground(disp, labels[current_label].gc, ch_colors->bg);

    XClearWindow(disp, labels[current_label].win);
    XDrawImageString(
        disp, labels[current_label].win, 
        labels[current_label].gc, 2, 14, 
        labels[current_label].text, 
        strlen(labels[current_label].text)
    );
}

void init_label_gc(Display *disp) {
    unsigned long value_mask = GCForeground | GCBackground | GCFillStyle;
    XGCValues *values = malloc(sizeof(XGCValues));
    values->foreground = l_colors.normal.fg;
    values->background = l_colors.normal.bg;
    values->fill_style = FillSolid;
    
    for (size_t i = 0; i < label_num; i++) {
        labels[i].gc = XCreateGC(disp, labels[i].win, value_mask, values);
    }

    free(values);
}

Window create_label_win(Display *disp, Window base_win, XSetWindowAttributes attr, unsigned long mask, int init_x, int init_y) {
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

void init_labels(Display *disp, Window base_win, uint16_t top_pos) {
    XSetWindowAttributes label_attr;
    label_attr.border_pixel = 0x0;
    label_attr.background_pixel = 0xFFFFFF;
    label_attr.event_mask = ButtonPressMask | ExposureMask | EnterWindowMask | LeaveWindowMask;
    unsigned long temp_mask = CWBackPixel | CWBorderPixel | CWEventMask;

    int y_place = top_pos;
    for (size_t i = 0; i < label_num; i++) {
        labels[i].win = create_label_win(disp, base_win, label_attr, temp_mask, top_pos, y_place);
        y_place += LABEL_HEIGHT;
    }

    init_label_gc(disp);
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

void redraw_labels(Display *disp) {
    for (size_t i = 0; i < label_num; i++) {
        XClearWindow(disp, labels[i].win);
        XDrawImageString(disp, labels[i].win, labels[i].gc, 2, 14, labels[i].text, strlen(labels[i].text));
    }
}

void create_base_win(Display *disp, Base_window *b_win) {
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

Window create_win_from_specs(Display *disp, Window root_win, struct Window_specs specs) {
    unsigned long temp_mask = CWBackPixel | CWBorderPixel | CWEventMask;

    Window win = XCreateWindow(
        disp, root_win, 
        specs.pos_x, specs.pos_y, 
        specs.win_width, specs.win_height,
        specs.border_width, specs.depth, 
        InputOutput, DefaultVisual(disp, screen),
        temp_mask, &specs.attr
    );

    return win;
}

static int fib_filter_audio_filename(const char *name) {
	const int l3 = strlen(name) - 3;
	const int l4 = l3 - 1;
	const int l5 = l4 - 1;

    if (
        ((l4 > 0 ) && (
            !strcasecmp(&name[l4], ".mp2") || 
            !strcasecmp(&name[l4], ".mp3") || 
            !strcasecmp(&name[l4], ".ogg") || 
            !strcasecmp(&name[l4], ".wav")
        )) || ((l5 > 0) && (
            !strcasecmp(&name[l5], ".flac")
        ))
    ) {
        return 1;
    }
	return 0;
}

// assumes ext has allocated buffer already
char *rmv_file_ext(char *name, char *ext) {
    const int l3 = strlen(name) - 3;
	const int l4 = l3 - 1;
	const int l5 = l4 - 1;

    char *to_ret = malloc(l3 + 1);

    if (
        (l4 > 0 ) && (
            !strcasecmp(&name[l4], ".mp2") || 
            !strcasecmp(&name[l4], ".mp3") || 
            !strcasecmp(&name[l4], ".ogg") || 
            !strcasecmp(&name[l4], ".wav")
        )
    ) {
            strncpy(to_ret, name, l4);
            to_ret[l4] = '\0';
            strcpy(ext, &name[l4+1]);
            return to_ret;
    } 
    if (
        (l5 > 0) && (
            !strcasecmp(&name[l5], ".flac")
        )
    ) {
            strncpy(to_ret, name, l5);
            to_ret[l5] = '\0';
            strcpy(ext, &name[l5+1]);
            return to_ret;
    } 

    free(to_ret);
	return name;
}

void init_titlebar(Display *disp, Window root_win, char *given_text) {
    tb_specs.depth = DefaultDepth(disp, screen);
    titlebar.text = given_text;
    titlebar.text_len = strlen(given_text);

    unsigned long value_mask = GCBackground | GCForeground | GCFillStyle;
    XGCValues values, string_values;
    values.foreground = tb_colors.bg;
    values.background = tb_colors.bg;
    values.fill_style = FillSolid;

    string_values.foreground = tb_colors.fg;
    string_values.background = tb_colors.bg;
    string_values.fill_style = FillSolid;

    tb_specs.attr.border_pixel = 0x0;
    tb_specs.attr.background_pixel = tb_colors.bg;
    tb_specs.attr.event_mask = ButtonPressMask | ExposureMask;

    titlebar.win = create_win_from_specs(disp, root_win, tb_specs);

    titlebar.gc = XCreateGC(disp, titlebar.win, value_mask, &values);
    titlebar.string_gc = XCreateGC(disp, root_win, value_mask, &string_values);

    titlebar.buffer = XCreatePixmap(disp, titlebar.win, tb_specs.win_width, tb_specs.win_height, tb_specs.depth);
    XFillRectangle(disp, titlebar.buffer, titlebar.gc, 0, 0, tb_specs.win_width, tb_specs.win_height);

    XDrawImageString(disp, titlebar.buffer, titlebar.string_gc, 0, 7, titlebar.text, titlebar.text_len);
}

void init_sgc(Display *disp, struct Color_Pairs colors, Window root_win, Window main_win, SGC *gc) {
    unsigned long value_mask = GCForeground | GCBackground | GCFillStyle;
    XGCValues *values = malloc(sizeof(XGCValues));
    values->foreground = colors.fg;
    values->background = colors.bg;
    values->fill_style = FillSolid;

    gc->main_gc = XCreateGC(disp, main_win, value_mask, values);
    gc->text_gc = XCreateGC(disp, root_win, value_mask, values);

    free(values);
}

void init_pl_editor(Display *disp, Window root_win) {
    XSetWindowAttributes attr;
    memset(&attr, 0, sizeof(attr));
    attr.border_pixel = 0x0;
    attr.background_pixel = pl_editor.colors.normal.bg;
    // enter notify changes color of menu labels
    attr.event_mask = ButtonPressMask | ExposureMask;

    struct Window_specs temp_specs = {
        PL_WIDTH, PL_HEIGHT,
        PL_X_DIS, PL_Y_DIS,
        0, DefaultDepth(disp, screen),
        attr
    };
    pl_editor.specs = temp_specs;

    pl_editor.win = create_win_from_specs(disp, root_win, pl_editor.specs);
    init_sgc(disp, pl_editor.colors.normal, root_win, pl_editor.win, &pl_editor.gc);
    // pl_editor.gc = *nrm;

    pl_editor.curr_playlist = &def_pl;

    pl_editor.buffer = XCreatePixmap(disp, pl_editor.win, pl_editor.specs.win_width, pl_editor.specs.win_height, pl_editor.specs.depth);    
    XFillRectangle(disp, pl_editor.buffer, pl_editor.gc.main_gc, 0, 0, tb_specs.win_width, tb_specs.win_height);
}

void anim_poll(void) {
    struct pollfd ufd;
    ufd.fd = -1;
    ufd.events = POLLIN;
    poll(&ufd, 1, 5);
}

_Bool calc_titlebar_ticker(void) {
    // 4 5 (uneven?)
    if (tb_ticker++ >> 6 & 0x1) {
        return True;
    }
    return False;
}

char *rev_string(char *to_rev) {
    char temp, *src, *dest;
    size_t len;

    if (to_rev != NULL) {
        len = strlen(to_rev);
        if (len > 1) {
            src = to_rev;
            dest = src + len - 1;
            while (src < dest) {
                temp = *src;
                *src++ = *dest;
                *dest-- = temp;
            }
        }
    }
    return to_rev;
}

char *get_song_title(char *link) {
    _Bool add_str = True;
    char *buf_str = malloc(sizeof(char) * (strlen(link) + 1));
    size_t x = 0;
    for (size_t i = strlen(link) - 1; add_str; --i) {
        if (link[i] == '/') {
            add_str = False;
        } else {
            buf_str[x] = link[i];
            x++;
        }
    }
    buf_str[x] = '\0';
    buf_str = rev_string(buf_str);
    return buf_str;
}

// #define create_song(link) (Song) {link, get_song_title(link),  0}
Song create_song(char *link) {
    char *ext = malloc(sizeof(*ext) * 6);
    char *title = rmv_file_ext(get_song_title(link), ext);
    return (Song) {link, title, ext, 0};
}

void circular_text(char **temp_char) {
    char *n_str = malloc(sizeof(char) * (titlebar.text_len+1));
    n_str = strcpy(n_str, titlebar.text + 1);
    n_str = strcat(n_str, *temp_char);
    *temp_char[0] = n_str[0];
    titlebar.text = n_str;
}

void init_button(Display *disp, Window base_win) {
    XSetWindowAttributes button_attr;
    button_attr.border_pixel = 0x0;
    button_attr.background_pixel = 0xFFFFFF;
    button_attr.event_mask = ButtonPressMask | ExposureMask;
    struct Window_specs t_specs = {BUTTON_WIDTH, BUTTON_HEIGHT, 0, 0, 0, DefaultDepth(disp, screen), button_attr};
    button.specs = t_specs;
    button.win = create_win_from_specs(disp, base_win, button.specs);

    int status = XpmCreatePixmapFromData(disp, button.win, xpm_button, &button.map, &button.mask, &xpm_attr);
    assert(!status);
}

char *conv_sec_print(float f_sec) {
    int min = f_sec / 60;
    int sec = f_sec - (60 * min);
    int c_len = snprintf(NULL, 0, "%02d:%02d", min, sec) + 1;
    char *to_ret = malloc(c_len);
    snprintf(to_ret, c_len, "%02d:%02d", min, sec);

    return to_ret;
} 

float len, cursor;
char *c_len, *c_cursor;

void draw_pl(Display *disp) {
    XFillRectangle(disp, pl_editor.buffer, pl_editor.gc.main_gc, 0, 0, pl_editor.specs.win_width, pl_editor.specs.win_height);
    size_t i;
    for (i = 0; i < def_pl.count; i++) {
        XDrawImageString(disp, pl_editor.buffer, pl_editor.gc.main_gc, 0, 15 * (i+1), pl_editor.curr_playlist->songs[i].name, strlen(pl_editor.curr_playlist->songs[i].name));
    }
    c_len = conv_sec_print(len);
    c_cursor = conv_sec_print(cursor);

    int t_buf_len = snprintf(NULL, 0, "%s - %s", c_cursor, c_len);
    char *t_buf = malloc(t_buf_len + 1);
    snprintf(t_buf, t_buf_len + 1, "%s - %s", c_cursor, c_len);

    XDrawImageString(disp, pl_editor.buffer, pl_editor.gc.main_gc, 0, 15 * (i+1), t_buf, t_buf_len);
    // XDrawImageString(disp, pl_editor.buffer, pl_editor.gc.main_gc, 0, 15 * (i+2), c_cursor, strlen(c_cursor));
    free(t_buf);
}

void sh_cleanup(Display *disp, char *fn, Base_window base_win, GC gc) {
    x_fib_close(disp);
	x_fib_save_recent("/tmp/sofd.recent");
	x_fib_free_recent();

    uninit_data();

    free(fn);
    free(c_len);
    free(c_cursor);

    for (size_t i = 0; i < 5; i++) {
        XFreeGC(disp, labels[i].gc);
        XUnmapWindow(disp, labels[i].win);
        XDestroyWindow(disp, labels[i].win);
    }

    XUnmapWindow(disp, button.win);
    XUnmapWindow(disp, titlebar.win);
    XUnmapWindow(disp, pl_editor.win);
    XUnmapWindow(disp, base_win.win);

    XFreeGC(disp, gc);

    XDestroyWindow(disp, button.win);
    XDestroyWindow(disp, titlebar.win);
    XDestroyWindow(disp, pl_editor.win);
    XDestroyWindow(disp, base_win.win);
    
    XCloseDisplay(disp);
}

void handle_label_actions(Display *disp, char *fn, Base_window base_win, int current_label, GC gc) {
    char *clicked = "CLICKED!";

    switch (labels[current_label].action) {
    case EXIT:
        sh_cleanup(disp, fn, base_win, gc);
        exit(1);
        break;
    case OPEN_DIR:
        x_fib_show(disp, 0, 300, 300);
        break;
    case URL:
        char *site_url = "https://github.com/chuanerke/Shinon";
        // error check later
        execl("/usr/bin/xdg-open", "xdg-open", site_url, (char *)NULL);
        break;
    default:
        XDrawImageString(disp, labels[current_label].win, labels[current_label].gc, 2, 14, clicked, strlen(clicked));
    }
}

void get_cursor_pos(Display *disp, Window win, int *cursor_x, int *cursor_y) {
    Window root_ret, child_ret;
    int win_x, win_y;
    unsigned int mask_ret;

    _Bool x_ret = XQueryPointer(
        disp, win, &root_ret, &child_ret, &win_x, 
        &win_y, cursor_x, cursor_y, &mask_ret
    );
}

int main() {
    Display *disp;
    if ((disp = XOpenDisplay("")) == NULL) {
        fprintf(stderr, "Could not open display\n");
        return -1;
    }
    screen = DefaultScreen(disp);

    Base_window base_win = {
        .win_name = "Shinon", 
        .icon_name = "Sh",
        .win_width = 275,
        .win_height = 348
    };

    // its own func
    create_base_win(disp, &base_win);
    set_hints(disp, base_win.win, base_win.win_width, base_win.win_height);
    GC gc = XCreateGC(disp, base_win.win, 0, NULL);
    XSetForeground(disp, gc, BlackPixel(disp, screen));
    XSetBackground(disp, gc, WhitePixel(disp, screen));

    // its own func (for xpm)
    xpm_attr.color_key = XPM_COLOR;
    xpm_attr.valuemask = XpmColorKey | XpmColorTable;
    Pixmap p_main, main_mask;
    int status = XpmCreatePixmapFromData(disp, base_win.win, xpm_main, &p_main, &main_mask, &xpm_attr);
    assert(!status);

    init_button(disp, base_win.win);
    init_labels(disp, base_win.win, button.specs.win_width);
    // char *title = "My Way (2008 Remastered)...";
    char *title = malloc(sizeof(*title) * 2);
    strcpy(title, " ");

    init_titlebar(disp, base_win.win, title);
    init_pl_editor(disp, base_win.win);

    XSetClipOrigin(disp, gc, 0, 0);
    XMapWindow(disp, button.win);

    XMapWindow(disp, base_win.win);
    XMapWindow(disp, titlebar.win);
    XMapWindow(disp, pl_editor.win);

    XCopyArea(disp, titlebar.buffer, titlebar.win, titlebar.gc, 0, 0, tb_specs.win_width, tb_specs.win_height, 0, 0);

    x_fib_cfg_filter_callback(fib_filter_audio_filename);
    x_fib_configure(1, "Open File");
    x_fib_load_recent("/tmp/sofd.recent");
    char *fn = NULL;

    _Bool mapped = 0x0;
    int current_label = 0;

    // implement circular buffer instead?
    char *temp_char = malloc(sizeof(*temp_char) * 2);
    temp_char[0] = titlebar.text[0];
    temp_char[1] = '\0';

    _Bool change = False;
    _Bool playing = False;
    _Bool added = False;

    XEvent event;
    for (;;) {
        XFillRectangle(disp, titlebar.buffer, titlebar.gc, 0, 0, tb_specs.win_width, tb_specs.win_height);
        XDrawImageString(disp, titlebar.buffer, titlebar.string_gc, 0, 7, titlebar.text, titlebar.text_len);

        if (added) {
            cursor = get_cursor();
            draw_pl(disp);
        }
        
        if (change != calc_titlebar_ticker()) {
            change ^= 0x1;
            if (titlebar.text_len >= TB_DEF_LEN) circular_text(&temp_char);
            // printf("%s\n", titlebar.text);
            XCopyArea(disp, titlebar.buffer, titlebar.win, titlebar.gc, 0, 0, tb_specs.win_width, tb_specs.win_height, 0, 0);
            if (added) {
                XCopyArea(
                    disp, pl_editor.buffer, pl_editor.win, 
                    pl_editor.gc.main_gc, 0, 0, 
                    pl_editor.specs.win_width, pl_editor.specs.win_height, 0, 0
                );
            }
        }

        while (XPending(disp)) {
            XNextEvent(disp, &event);
            if (x_fib_handle_events(disp, &event)) {
				if (x_fib_status() > 0) {
                    // TODO: string can be smaller than window width, 
                    // leading to circular anim only in left side portion
					fn = x_fib_filename();
                    if (playing) 
                        uninit_data(); 
                    else 
                        playing = True;

                    init_file(fn);
                    len = get_length();
                    cursor = get_cursor();
                    // no error handling
                    char *ext = malloc(sizeof(*ext) * 6);
                    char *buf_str = rmv_file_ext(get_song_title(fn), ext);
                    Song song = create_song(fn);
                    printf("%s\n", song.name);
                    printf("%s\n", ext);
                    list_append(def_pl, song);
                    draw_pl(disp);

                    added = True;
                    XCopyArea(
                        disp, pl_editor.buffer, pl_editor.win, 
                        pl_editor.gc.main_gc, 0, 0, 
                        pl_editor.specs.win_width, pl_editor.specs.win_height, 0, 0
                    );
                    if (titlebar.text_len < strlen(buf_str)) {
                        char *tmp;
                        if ((tmp = realloc(titlebar.text, sizeof(*buf_str) * (strlen(buf_str) + 1))) != NULL) {
                            titlebar.text = tmp;
                        } else {
                            perror("realloc");
                            return -1;
                        }
                    }
                    // titlebar.text[0] = '\0';
                    // strncat(titlebar.text, buf_str, strlen(buf_str) - 1);
                    strcpy(titlebar.text, buf_str);
                    free(buf_str);
                    titlebar.text_len = strlen(titlebar.text);
                    temp_char[0] = titlebar.text[0];

                    tb_ticker = 0;
					x_fib_add_recent(fn, time(NULL));
				}
			}

            switch (event.type) {
            case Expose:
                if (event.xexpose.count == 0) {
                    XSetClipOrigin(disp, gc, 0, 0);
                    XCopyArea(disp, p_main, base_win.win, gc, 0, 0, 275, 348, 0, 0);
                    XCopyArea(disp, button.map, button.win, gc, 0, 0, 15, 14, 0, 0);
                    if (added) {
                        XCopyArea(
                            disp, pl_editor.buffer, pl_editor.win, 
                            pl_editor.gc.main_gc, 0, 0, 
                            pl_editor.specs.win_width, pl_editor.specs.win_height, 0, 0
                        );
                    }
                    if (mapped) {
                        redraw_labels(disp);
                    }
                }
                break;
            case ButtonPress:
                if (event.xbutton.button == Button1) {
                    if (button.win == event.xbutton.window) {
                        mapped ? unmap_labels(disp) : map_labels(disp);
                        mapped ^= 0x1;
                    } 

                    if (pl_editor.win == event.xbutton.window) {
                        int cursor_x, cursor_y;
                        // may have to make 3 windows
                        get_cursor_pos(disp, pl_editor.win, &cursor_x, &cursor_y);
                        printf("%d - %d\n", cursor_x, cursor_y);
                    }

                    if (labels[current_label].win == event.xbutton.window) {
                        handle_label_actions(disp, fn, base_win, current_label, gc);
                    } 

                    if (base_win.win == event.xbutton.window) {
                        if (mapped) {
                            unmap_labels(disp);
                            mapped ^= 0x1;
                        }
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
                change_menu_color(True, disp, current_label);
                break;
            case LeaveNotify:
                // if (event.xcrossing.root == )
                change_menu_color(False, disp, current_label);
                break;
            }
        }
        anim_poll();
    }

    return 0;
}