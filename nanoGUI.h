/* nanoGUI.h - v1.0.0 - public domain / MIT - single header GUI toolkit for C
 *
 *   A stb-style, single-header library for building desktop GUI applications.
 *   The API is inspired by Python's tkinter: create widgets, pack / grid / place
 *   them, attach callbacks, call ng_mainloop().
 *
 *   Rendering and windowing live behind a tiny Platform Abstraction Layer (PAL),
 *   see `ng_platform`. Three front ends ship in the box:
 *
 *      NANOGUI_BACKEND_GL1     OpenGL 1.1 (fixed function) + GLFW for the window
 *      NANOGUI_BACKEND_WIN32   pure Win32 API (GDI + DIB section, WGL for GLView)
 *      NANOGUI_BACKEND_SOFT    software rasteriser / headless (renders to RAM,
 *                              can save PNG files - handy for tests & CI)
 *
 *   or define NANOGUI_BACKEND_CUSTOM and hand your own ng_platform to ng_create().
 *
 * ---------------------------------------------------------------------------
 *  QUICK START
 * ---------------------------------------------------------------------------
 *
 *      #define NANOGUI_IMPLEMENTATION      // in exactly ONE .c file
 *      #include "nanoGUI.h"
 *
 *      static void clicked(ng_widget *w, void *ud) { ng_set_text((ng_widget*)ud, "Clicked!"); }
 *
 *      int main(void) {
 *          ng_app *app = ng_create(NULL, "Hello nanoGUI", 360, 200);
 *          ng_widget *root = ng_root(app);
 *          ng_widget *lbl  = ng_label(root, "Hello, world");
 *          ng_widget *btn  = ng_button(root, "Press me");
 *          ng_pad(lbl, 12, 12);
 *          ng_pad(btn, 12, 12);
 *          ng_command(btn, clicked, lbl);
 *          ng_mainloop(app);
 *          ng_destroy(app);
 *          return 0;
 *      }
 *
 *   Build (Windows, MinGW):   gcc hello.c -DNANOGUI_BACKEND_WIN32 -lgdi32 -lopengl32 -luser32 -mwindows
 *   Build (Linux / macOS):    gcc hello.c -DNANOGUI_BACKEND_GL1 -lglfw -lGL -lm
 *   Build (headless):         gcc hello.c -DNANOGUI_BACKEND_SOFT -lm
 *
 * ---------------------------------------------------------------------------
 *  CONFIGURATION MACROS
 * ---------------------------------------------------------------------------
 *   NANOGUI_IMPLEMENTATION   emit the implementation in this translation unit
 *   NANOGUI_STATIC           make every API function static
 *   NG_MALLOC/NG_REALLOC/NG_FREE   override the allocator
 *   NG_ASSERT                override assert()
 * ---------------------------------------------------------------------------
 */
#ifndef NANOGUI_H
#define NANOGUI_H

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

#ifdef NANOGUI_STATIC
#define NGDEF static
#else
#define NGDEF extern
#endif

#define NANOGUI_VERSION_MAJOR 1
#define NANOGUI_VERSION_MINOR 0
#define NANOGUI_VERSION_PATCH 0
#define NANOGUI_VERSION_STRING "1.0.0"

/* ======================================================================== */
/*  Basic types                                                              */
/* ======================================================================== */

typedef struct ng_app    ng_app;
typedef struct ng_widget ng_widget;
typedef struct ng_tnode  ng_tnode;      /* tree view node (opaque) */
typedef struct ng_platform ng_platform;

typedef struct ng_color { unsigned char r, g, b, a; } ng_color;
typedef struct ng_rect  { int x, y, w, h; } ng_rect;

NGDEF ng_color ng_rgba(int r, int g, int b, int a);
NGDEF ng_color ng_rgb(int r, int g, int b);
NGDEF ng_color ng_hex(unsigned int rrggbb);                 /* ng_hex(0xFF8800) */
NGDEF ng_color ng_color_mix(ng_color a, ng_color b, float t);
NGDEF ng_color ng_color_alpha(ng_color c, int alpha);
NGDEF void     ng_hsv_to_rgb(float h, float s, float v, ng_color *out); /* h:0..360 s,v:0..1 */
NGDEF void     ng_rgb_to_hsv(ng_color c, float *h, float *s, float *v);

/* ======================================================================== */
/*  Constants                                                                */
/* ======================================================================== */

/* pack(): side */
enum { NG_TOP = 0, NG_BOTTOM, NG_LEFT, NG_RIGHT };
/* pack(): fill */
enum { NG_FILL_NONE = 0, NG_FILL_X = 1, NG_FILL_Y = 2, NG_FILL_BOTH = 3 };
/* pack(): anchor */
enum { NG_CENTER = 0, NG_N, NG_S, NG_E, NG_W, NG_NE, NG_NW, NG_SE, NG_SW };
/* grid(): sticky flags (or them together) */
enum { NG_STICKY_N = 1, NG_STICKY_S = 2, NG_STICKY_E = 4, NG_STICKY_W = 8,
       NG_STICKY_NS = 3, NG_STICKY_EW = 12, NG_STICKY_ALL = 15 };
/* text alignment */
enum { NG_ALIGN_LEFT = 0, NG_ALIGN_CENTER, NG_ALIGN_RIGHT };
/* fonts */
enum { NG_FONT_NORMAL = 0, NG_FONT_BOLD, NG_FONT_MONO, NG_FONT_SMALL, NG_FONT_COUNT };
/* mouse cursors */
enum { NG_CURSOR_ARROW = 0, NG_CURSOR_IBEAM, NG_CURSOR_HAND, NG_CURSOR_HRESIZE, NG_CURSOR_VRESIZE, NG_CURSOR_CROSS };
/* mouse buttons */
enum { NG_MOUSE_LEFT = 0, NG_MOUSE_RIGHT = 1, NG_MOUSE_MIDDLE = 2 };
/* modifier bits */
enum { NG_MOD_SHIFT = 1, NG_MOD_CTRL = 2, NG_MOD_ALT = 4 };
/* platform capability bits */
enum { NG_CAP_GL = 1, NG_CAP_TEXTURES = 2, NG_CAP_CLIPBOARD = 4, NG_CAP_CURSORS = 8 };

/* key codes: printable keys use their upper-case ASCII value */
enum {
    NG_KEY_BACKSPACE = 8, NG_KEY_TAB = 9, NG_KEY_ENTER = 13, NG_KEY_ESCAPE = 27,
    NG_KEY_SPACE = 32, NG_KEY_DELETE = 127,
    NG_KEY_LEFT = 256, NG_KEY_RIGHT, NG_KEY_UP, NG_KEY_DOWN,
    NG_KEY_HOME, NG_KEY_END, NG_KEY_PAGEUP, NG_KEY_PAGEDOWN, NG_KEY_INSERT,
    NG_KEY_F1 = 280, NG_KEY_F2, NG_KEY_F3, NG_KEY_F4, NG_KEY_F5, NG_KEY_F6,
    NG_KEY_F7, NG_KEY_F8, NG_KEY_F9, NG_KEY_F10, NG_KEY_F11, NG_KEY_F12
};

/* event types */
enum {
    NG_EV_NONE = 0,
    NG_EV_MOUSE_MOVE, NG_EV_MOUSE_DOWN, NG_EV_MOUSE_UP, NG_EV_WHEEL,
    NG_EV_KEY_DOWN, NG_EV_KEY_UP, NG_EV_CHAR,
    NG_EV_RESIZE, NG_EV_CLOSE, NG_EV_FOCUS_IN, NG_EV_FOCUS_OUT,
    NG_EV_MOUSE_ENTER, NG_EV_MOUSE_LEAVE
};

/* message boxes */
enum { NG_MB_OK = 0, NG_MB_OKCANCEL, NG_MB_YESNO, NG_MB_YESNOCANCEL };
enum { NG_RES_OK = 1, NG_RES_CANCEL, NG_RES_YES, NG_RES_NO };

/* built-in vector icons (drawn by the library, no image files needed) */
enum {
    NG_ICON_NONE = 0,
    NG_ICON_NEW, NG_ICON_OPEN, NG_ICON_SAVE, NG_ICON_CUT, NG_ICON_COPY, NG_ICON_PASTE,
    NG_ICON_UNDO, NG_ICON_REDO, NG_ICON_PLAY, NG_ICON_PAUSE, NG_ICON_STOP,
    NG_ICON_SETTINGS, NG_ICON_SEARCH, NG_ICON_PLUS, NG_ICON_MINUS, NG_ICON_CLOSE,
    NG_ICON_CHECK, NG_ICON_HOME, NG_ICON_FOLDER, NG_ICON_FILE, NG_ICON_REFRESH,
    NG_ICON_TRASH, NG_ICON_INFO, NG_ICON_WARNING, NG_ICON_ERROR, NG_ICON_QUESTION,
    NG_ICON_ARROW_UP, NG_ICON_ARROW_DOWN, NG_ICON_ARROW_LEFT, NG_ICON_ARROW_RIGHT,
    NG_ICON_STAR, NG_ICON_HEART, NG_ICON_LOCK, NG_ICON_USER, NG_ICON_CHART, NG_ICON_CODE,
    NG_ICON_COUNT
};

/* widget kinds (see ng_widget_type) */
enum {
    NG_W_WINDOW = 1, NG_W_FRAME, NG_W_LABELFRAME, NG_W_LABEL, NG_W_BUTTON,
    NG_W_CHECKBUTTON, NG_W_RADIOBUTTON, NG_W_SWITCH, NG_W_LINK, NG_W_SEPARATOR,
    NG_W_LED, NG_W_PROGRESSBAR, NG_W_IMAGE, NG_W_ENTRY, NG_W_TEXT, NG_W_SPINBOX,
    NG_W_SCALE, NG_W_KNOB, NG_W_SCROLLBAR, NG_W_SCROLLAREA, NG_W_LISTBOX,
    NG_W_COMBOBOX, NG_W_TABLE, NG_W_TREEVIEW, NG_W_NOTEBOOK, NG_W_PANED,
    NG_W_EXPANDER, NG_W_TOOLBAR, NG_W_STATUSBAR, NG_W_MENU, NG_W_MENUBAR,
    NG_W_CANVAS, NG_W_GLVIEW, NG_W_PROPEDITOR, NG_W_COLORPICKER, NG_W_CALENDAR,
    NG_W_CHART, NG_W_CONSOLE, NG_W_DIALOG, NG_W_CUSTOM, NG_W_OVERLAY,
    NG_W_COUNT
};

/* ======================================================================== */
/*  Events & callbacks                                                       */
/* ======================================================================== */

typedef struct ng_event {
    int type;            /* NG_EV_* */
    int x, y;            /* mouse position (window space for the platform, widget-local inside widget hooks) */
    int button;          /* NG_MOUSE_* */
    int clicks;          /* 1 = single, 2 = double, 3 = triple click (MOUSE_DOWN) */
    int dx, dy;          /* wheel delta (in "notches") */
    int key;             /* NG_KEY_* (KEY_DOWN / KEY_UP) */
    unsigned int ch;     /* unicode code point (CHAR) */
    int mods;            /* NG_MOD_* */
    int w, h;            /* new size (RESIZE) */
} ng_event;

typedef void (*ng_cb)(ng_widget *w, void *user);
typedef void (*ng_app_cb)(ng_app *app, void *user);
/* return non-zero to consume the event. Coordinates are widget-local. */
typedef int  (*ng_event_cb)(ng_widget *w, const ng_event *ev, void *user);
typedef void (*ng_draw_cb)(ng_widget *w, ng_app *app, int width, int height, void *user);
typedef void (*ng_gl_cb)(ng_widget *w, int width, int height, void *user);
typedef void (*ng_msg_cb)(ng_app *app, int result, void *user);
typedef void (*ng_prompt_cb)(ng_app *app, const char *text /* NULL = cancelled */, void *user);
typedef void (*ng_color_cb)(ng_app *app, ng_color color, int accepted, void *user);

/* ======================================================================== */
/*  Theme                                                                    */
/* ======================================================================== */

typedef struct ng_theme {
    ng_color bg, panel, panel_alt, fg, fg_dim, fg_disabled;
    ng_color border, border_light, input_bg;
    ng_color accent, accent_hover, accent_press, accent_fg;
    ng_color hover, pressed, selection, selection_fg, header;
    ng_color success, warning, danger;
    ng_color tooltip_bg, tooltip_fg, shadow;
    int radius;          /* corner radius in px */
    int padding;         /* default inner padding */
    int scrollbar_w;
} ng_theme;

NGDEF ng_theme ng_theme_light(void);
NGDEF ng_theme ng_theme_dark(void);
NGDEF ng_theme ng_theme_classic(void);   /* square, grey, "Win9x" flavoured */
NGDEF void     ng_set_theme(ng_app *app, const ng_theme *theme);
NGDEF const ng_theme *ng_get_theme(ng_app *app);

/* ======================================================================== */
/*  Platform Abstraction Layer                                               */
/* ======================================================================== */
/*
 * To port nanoGUI, fill an `ng_platform` and pass it to ng_create().
 * Required: init, shutdown, poll, begin_frame, end_frame, set_clip, clear_clip,
 *           fill_rect, line, text, text_size, time.
 * Optional (may be NULL): gradient_rect, textures, GL view hooks, cursor,
 *           clipboard, set_title, get_size.
 *
 * Window events are delivered by calling ng_push_event() from inside poll().
 * All coordinates are in pixels, origin top-left.
 */
struct ng_platform {
    const char *name;
    void       *user;                 /* backend private data */
    unsigned    caps;                 /* NG_CAP_* */

    int    (*init)(ng_platform *p, const char *title, int w, int h);
    void   (*shutdown)(ng_platform *p);
    /* wait up to wait_ms for events, push them with ng_push_event(). */
    void   (*poll)(ng_platform *p, ng_app *app, int wait_ms);
    void   (*get_size)(ng_platform *p, int *w, int *h);
    void   (*set_title)(ng_platform *p, const char *title);

    void   (*begin_frame)(ng_platform *p, int w, int h, ng_color clear);
    void   (*end_frame)(ng_platform *p);
    void   (*set_clip)(ng_platform *p, int x, int y, int w, int h);
    void   (*clear_clip)(ng_platform *p);

    void   (*fill_rect)(ng_platform *p, int x, int y, int w, int h, ng_color c);
    void   (*gradient_rect)(ng_platform *p, int x, int y, int w, int h, ng_color top, ng_color bottom);
    void   (*line)(ng_platform *p, int x0, int y0, int x1, int y1, ng_color c);
    void   (*text)(ng_platform *p, int x, int y, const char *s, int len, ng_color c, int font);
    void   (*text_size)(ng_platform *p, const char *s, int len, int font, int *w, int *h);

    int    (*texture_create)(ng_platform *p, const unsigned char *rgba, int w, int h); /* returns id > 0 */
    void   (*texture_destroy)(ng_platform *p, int id);
    void   (*texture_draw)(ng_platform *p, int id, int x, int y, int w, int h, ng_color tint);

    void   (*gl_begin)(ng_platform *p, int x, int y, int w, int h);  /* GLView: set viewport, scissor, matrices */
    void   (*gl_end)(ng_platform *p);

    double (*time)(ng_platform *p);                                  /* seconds, monotonic */
    void   (*set_cursor)(ng_platform *p, int cursor);
    const char *(*clipboard_get)(ng_platform *p);
    void   (*clipboard_set)(ng_platform *p, const char *text);
};

/* built-in front ends */
NGDEF ng_platform *ng_platform_gl1(void);       /* NANOGUI_BACKEND_GL1 */
NGDEF ng_platform *ng_platform_win32(void);     /* NANOGUI_BACKEND_WIN32 */
NGDEF ng_platform *ng_platform_soft(void);      /* headless software renderer */
NGDEF ng_platform *ng_platform_default(void);   /* picks one from the macros */
NGDEF void         ng_platform_free(ng_platform *p);

/* soft backend extras (work on any ng_app created with ng_platform_soft()) */
NGDEF const unsigned int *ng_soft_pixels(ng_app *app, int *w, int *h);   /* 0xAARRGGBB */
NGDEF int  ng_soft_save_png(ng_app *app, const char *path);              /* 0 on success */
NGDEF int  ng_soft_save_bmp(ng_app *app, const char *path);
NGDEF void ng_soft_resize(ng_app *app, int w, int h);

/* ======================================================================== */
/*  Application                                                              */
/* ======================================================================== */

NGDEF ng_app    *ng_create(ng_platform *plat /* NULL = default */, const char *title, int w, int h);
NGDEF void       ng_destroy(ng_app *app);
NGDEF ng_widget *ng_root(ng_app *app);
NGDEF void       ng_mainloop(ng_app *app);
NGDEF int        ng_step(ng_app *app, int wait_ms);       /* one iteration; returns 0 once the app wants to quit */
NGDEF void       ng_quit(ng_app *app);
NGDEF void       ng_invalidate(ng_app *app);              /* request a redraw */
NGDEF void       ng_relayout(ng_app *app);                /* request a layout pass */
NGDEF void       ng_render(ng_app *app);                  /* layout (if needed) + draw one frame now */
NGDEF void       ng_set_title(ng_app *app, const char *title);
NGDEF double     ng_time(ng_app *app);
NGDEF ng_platform *ng_get_platform(ng_app *app);
NGDEF void       ng_get_window_size(ng_app *app, int *w, int *h);
NGDEF void       ng_push_event(ng_app *app, const ng_event *ev);   /* used by platform back ends / tests */

NGDEF int  ng_after(ng_app *app, int ms, ng_app_cb cb, void *user);   /* one shot timer, returns id */
NGDEF int  ng_every(ng_app *app, int ms, ng_app_cb cb, void *user);   /* repeating timer */
NGDEF void ng_cancel_timer(ng_app *app, int id);
NGDEF void ng_accelerator(ng_app *app, int key, int mods, ng_app_cb cb, void *user); /* global shortcut */

NGDEF void ng_clipboard_set(ng_app *app, const char *text);
NGDEF const char *ng_clipboard_get(ng_app *app);

/* ======================================================================== */
/*  Common widget API                                                        */
/* ======================================================================== */

NGDEF int         ng_widget_type(const ng_widget *w);
NGDEF ng_widget  *ng_parent(const ng_widget *w);
NGDEF ng_widget  *ng_first_child(const ng_widget *w);
NGDEF ng_widget  *ng_next_sibling(const ng_widget *w);
NGDEF ng_app     *ng_app_of(const ng_widget *w);
NGDEF void        ng_destroy_widget(ng_widget *w);       /* deferred, safe inside callbacks */
NGDEF void        ng_set_userdata(ng_widget *w, void *p);
NGDEF void       *ng_get_userdata(const ng_widget *w);

/* geometry managers (tkinter style) */
NGDEF void ng_pack(ng_widget *w, int side, int fill, int expand);
NGDEF void ng_pad(ng_widget *w, int padx, int pady);        /* outer padding */
NGDEF void ng_ipad(ng_widget *w, int ipadx, int ipady);     /* inner padding (pack) */
NGDEF void ng_anchor(ng_widget *w, int anchor);
NGDEF void ng_grid(ng_widget *w, int row, int col, int rowspan, int colspan, int sticky);
NGDEF void ng_grid_weight(ng_widget *container, int is_column, int index, int weight);
NGDEF void ng_place(ng_widget *w, int x, int y, int width, int height);
NGDEF void ng_place_rel(ng_widget *w, float relx, float rely, float relw, float relh);
NGDEF void ng_set_padding(ng_widget *container, int left, int top, int right, int bottom);
NGDEF void ng_set_size(ng_widget *w, int width, int height);   /* requested size, 0 = automatic */

NGDEF void ng_show(ng_widget *w);
NGDEF void ng_hide(ng_widget *w);                  /* like pack_forget() */
NGDEF int  ng_is_visible(const ng_widget *w);
NGDEF void ng_enable(ng_widget *w, int enabled);
NGDEF int  ng_is_enabled(const ng_widget *w);
NGDEF void ng_focus(ng_widget *w);
NGDEF int  ng_has_focus(const ng_widget *w);
NGDEF ng_rect ng_get_rect(const ng_widget *w);     /* relative to parent */
NGDEF ng_rect ng_get_abs_rect(const ng_widget *w); /* window space */

NGDEF void        ng_set_text(ng_widget *w, const char *text);
NGDEF const char *ng_get_text(const ng_widget *w);
NGDEF void        ng_set_font(ng_widget *w, int font);
NGDEF void        ng_set_fg(ng_widget *w, ng_color c);
NGDEF void        ng_set_bg(ng_widget *w, ng_color c);
NGDEF void        ng_set_icon(ng_widget *w, int icon);
NGDEF void        ng_set_align(ng_widget *w, int align);
NGDEF void        ng_set_flat(ng_widget *w, int flat);
NGDEF void        ng_tooltip(ng_widget *w, const char *text);
NGDEF void        ng_set_value(ng_widget *w, double v);   /* scale, spinbox, knob, progress, check, switch, led ... */
NGDEF double      ng_get_value(const ng_widget *w);

NGDEF void ng_command(ng_widget *w, ng_cb cb, void *user);     /* primary action / value change */
NGDEF void ng_on_change(ng_widget *w, ng_cb cb, void *user);   /* text / selection changed */
NGDEF void ng_on_event(ng_widget *w, ng_event_cb cb, void *user); /* raw event hook (mouse, keys) */
NGDEF void ng_context_menu(ng_widget *w, ng_widget *menu);     /* popup on right click */

/* ======================================================================== */
/*  Drawing API (for custom widgets, canvas callbacks and glue code)        */
/*  Coordinates are local to the widget currently being drawn.               */
/* ======================================================================== */

NGDEF void ng_fill_rect(ng_app *a, int x, int y, int w, int h, ng_color c);
NGDEF void ng_draw_rect(ng_app *a, int x, int y, int w, int h, ng_color c);
NGDEF void ng_fill_round_rect(ng_app *a, int x, int y, int w, int h, int r, ng_color c);
NGDEF void ng_draw_round_rect(ng_app *a, int x, int y, int w, int h, int r, ng_color c);
NGDEF void ng_draw_gradient(ng_app *a, int x, int y, int w, int h, ng_color top, ng_color bottom);
NGDEF void ng_draw_line(ng_app *a, int x0, int y0, int x1, int y1, ng_color c);
NGDEF void ng_draw_line_w(ng_app *a, int x0, int y0, int x1, int y1, int width, ng_color c);
NGDEF void ng_fill_circle(ng_app *a, int cx, int cy, int r, ng_color c);
NGDEF void ng_draw_circle(ng_app *a, int cx, int cy, int r, ng_color c);
NGDEF void ng_fill_ellipse(ng_app *a, int cx, int cy, int rx, int ry, ng_color c);
NGDEF void ng_draw_ellipse(ng_app *a, int cx, int cy, int rx, int ry, ng_color c);
NGDEF void ng_fill_polygon(ng_app *a, const int *xy, int npoints, ng_color c);
NGDEF void ng_draw_polygon(ng_app *a, const int *xy, int npoints, ng_color c);
NGDEF void ng_draw_text(ng_app *a, int x, int y, const char *s, ng_color c, int font);
NGDEF void ng_draw_text_n(ng_app *a, int x, int y, const char *s, int len, ng_color c, int font);
NGDEF void ng_draw_icon(ng_app *a, int icon, int x, int y, int size, ng_color c);
NGDEF void ng_draw_arrow(ng_app *a, int cx, int cy, int size, int dir /*NG_TOP..*/, ng_color c);
NGDEF void ng_draw_shadow(ng_app *a, int x, int y, int w, int h, int spread);
NGDEF int  ng_text_width(ng_app *a, const char *s, int font);
NGDEF int  ng_text_height(ng_app *a, int font);
NGDEF void ng_push_clip(ng_app *a, int x, int y, int w, int h);
NGDEF void ng_pop_clip(ng_app *a);
NGDEF int  ng_texture_create(ng_app *a, const unsigned char *rgba, int w, int h);
NGDEF void ng_texture_destroy(ng_app *a, int tex);
NGDEF void ng_texture_draw(ng_app *a, int tex, int x, int y, int w, int h, ng_color tint);

/* ======================================================================== */
/*  Containers                                                               */
/* ======================================================================== */

NGDEF ng_widget *ng_frame(ng_widget *parent);
NGDEF ng_widget *ng_labelframe(ng_widget *parent, const char *title);        /* group box */
NGDEF ng_widget *ng_notebook(ng_widget *parent);                              /* tabs */
NGDEF ng_widget *ng_notebook_add(ng_widget *nb, const char *title);           /* returns page frame */
NGDEF void       ng_notebook_select(ng_widget *nb, int index);
NGDEF int        ng_notebook_selected(const ng_widget *nb);
NGDEF int        ng_notebook_count(const ng_widget *nb);
NGDEF ng_widget *ng_paned(ng_widget *parent, int horizontal);                 /* split view; every child is a pane */
NGDEF void       ng_paned_set_sash(ng_widget *p, int index, float fraction);  /* 0..1 position of sash */
NGDEF ng_widget *ng_scrollarea(ng_widget *parent);
NGDEF ng_widget *ng_scrollarea_content(ng_widget *sa);                        /* put your widgets in here */
NGDEF ng_widget *ng_expander(ng_widget *parent, const char *title);           /* collapsible section */
NGDEF ng_widget *ng_expander_content(ng_widget *e);
NGDEF void       ng_expander_set_open(ng_widget *e, int open);
NGDEF ng_widget *ng_toolbar(ng_widget *parent);
NGDEF ng_widget *ng_toolbar_add(ng_widget *tb, int icon, const char *label, const char *tip, ng_cb cb, void *user);
NGDEF void       ng_toolbar_separator(ng_widget *tb);
NGDEF ng_widget *ng_statusbar(ng_widget *parent);
NGDEF void       ng_statusbar_set(ng_widget *sb, int section, const char *text);  /* sections 0..7 */

/* ======================================================================== */
/*  Basic widgets                                                            */
/* ======================================================================== */

NGDEF ng_widget *ng_label(ng_widget *parent, const char *text);
NGDEF void       ng_label_set_wrap(ng_widget *w, int wrap_px);                /* 0 = no wrapping */
NGDEF ng_widget *ng_button(ng_widget *parent, const char *text);
NGDEF ng_widget *ng_checkbutton(ng_widget *parent, const char *text);
NGDEF void       ng_check_bind(ng_widget *w, int *var);                        /* keep *var in sync */
NGDEF ng_widget *ng_radiobutton(ng_widget *parent, const char *text, int *var, int value);
NGDEF ng_widget *ng_switch(ng_widget *parent, const char *text);               /* toggle switch */
NGDEF ng_widget *ng_link(ng_widget *parent, const char *text);                 /* hyperlink look, fires command */
NGDEF ng_widget *ng_separator(ng_widget *parent, int horizontal);
NGDEF ng_widget *ng_led(ng_widget *parent, ng_color color);
NGDEF ng_widget *ng_progressbar(ng_widget *parent);                            /* value 0..1 */
NGDEF void       ng_progressbar_set_indeterminate(ng_widget *w, int on);
NGDEF ng_widget *ng_image(ng_widget *parent, const unsigned char *rgba, int w, int h);
NGDEF void       ng_image_set(ng_widget *w, const unsigned char *rgba, int width, int height);

/* ======================================================================== */
/*  Input widgets                                                            */
/* ======================================================================== */

NGDEF ng_widget *ng_entry(ng_widget *parent);
NGDEF void       ng_entry_set_password(ng_widget *w, int on);
NGDEF void       ng_entry_set_placeholder(ng_widget *w, const char *text);
NGDEF void       ng_entry_set_readonly(ng_widget *w, int on);
NGDEF void       ng_entry_set_maxlen(ng_widget *w, int maxlen);
NGDEF void       ng_entry_select_all(ng_widget *w);
NGDEF ng_widget *ng_text(ng_widget *parent);                                   /* multi-line editor */
NGDEF void       ng_text_append(ng_widget *w, const char *text);
NGDEF void       ng_text_clear(ng_widget *w);
NGDEF void       ng_text_set_readonly(ng_widget *w, int on);
NGDEF void       ng_text_set_line_numbers(ng_widget *w, int on);
NGDEF int        ng_text_line_count(const ng_widget *w);
NGDEF ng_widget *ng_spinbox(ng_widget *parent, double from, double to, double step);
NGDEF ng_widget *ng_scale(ng_widget *parent, double from, double to);          /* slider */
NGDEF void       ng_scale_set_vertical(ng_widget *w, int vertical);
NGDEF void       ng_scale_set_step(ng_widget *w, double step);
NGDEF ng_widget *ng_knob(ng_widget *parent, double from, double to);
NGDEF ng_widget *ng_scrollbar(ng_widget *parent, int horizontal);
NGDEF void       ng_scrollbar_set(ng_widget *w, int pos, int range, int page);
NGDEF int        ng_scrollbar_pos(const ng_widget *w);

/* ======================================================================== */
/*  Lists                                                                    */
/* ======================================================================== */

NGDEF ng_widget *ng_listbox(ng_widget *parent);
NGDEF int        ng_listbox_add(ng_widget *w, const char *item);
NGDEF void       ng_listbox_insert(ng_widget *w, int index, const char *item);
NGDEF void       ng_listbox_remove(ng_widget *w, int index);
NGDEF void       ng_listbox_clear(ng_widget *w);
NGDEF int        ng_listbox_count(const ng_widget *w);
NGDEF const char *ng_listbox_get(const ng_widget *w, int index);
NGDEF int        ng_listbox_selected(const ng_widget *w);                       /* first selected or -1 */
NGDEF void       ng_listbox_select(ng_widget *w, int index);
NGDEF int        ng_listbox_is_selected(const ng_widget *w, int index);
NGDEF void       ng_listbox_set_multi(ng_widget *w, int multi);

NGDEF ng_widget *ng_combobox(ng_widget *parent);
NGDEF int        ng_combobox_add(ng_widget *w, const char *item);
NGDEF void       ng_combobox_clear(ng_widget *w);
NGDEF int        ng_combobox_selected(const ng_widget *w);
NGDEF void       ng_combobox_select(ng_widget *w, int index);
NGDEF int        ng_combobox_count(const ng_widget *w);

NGDEF ng_widget *ng_table(ng_widget *parent);                                   /* multi column list view */
NGDEF int        ng_table_column(ng_widget *w, const char *title, int width);
NGDEF int        ng_table_add_row(ng_widget *w, const char *const *cells);      /* one string per column */
NGDEF void       ng_table_set_cell(ng_widget *w, int row, int col, const char *text);
NGDEF const char *ng_table_get_cell(const ng_widget *w, int row, int col);
NGDEF void       ng_table_clear(ng_widget *w);
NGDEF int        ng_table_rows(const ng_widget *w);
NGDEF int        ng_table_selected(const ng_widget *w);
NGDEF void       ng_table_select(ng_widget *w, int row);
NGDEF void       ng_table_sort(ng_widget *w, int col, int ascending);

NGDEF ng_widget *ng_treeview(ng_widget *parent);
NGDEF ng_tnode  *ng_tree_add(ng_widget *tv, ng_tnode *parent /* NULL = root */, const char *text, int icon);
NGDEF void       ng_tree_remove(ng_widget *tv, ng_tnode *node);
NGDEF void       ng_tree_clear(ng_widget *tv);
NGDEF void       ng_tree_set_expanded(ng_widget *tv, ng_tnode *node, int expanded);
NGDEF void       ng_tree_select(ng_widget *tv, ng_tnode *node);
NGDEF ng_tnode  *ng_tree_selected(const ng_widget *tv);
NGDEF const char *ng_tree_node_text(const ng_tnode *node);
NGDEF void       ng_tree_node_set_text(ng_tnode *node, const char *text);
NGDEF void       ng_tree_node_set_userdata(ng_tnode *node, void *p);
NGDEF void      *ng_tree_node_userdata(const ng_tnode *node);
NGDEF ng_tnode  *ng_tree_node_parent(const ng_tnode *node);
NGDEF int        ng_tree_count(const ng_widget *tv);

/* ======================================================================== */
/*  Menus, dialogs, notifications                                            */
/* ======================================================================== */

NGDEF ng_widget *ng_menu(ng_app *app);                                           /* popup menu object */
NGDEF int        ng_menu_add(ng_widget *menu, const char *label, ng_cb cb, void *user);
NGDEF int        ng_menu_add_check(ng_widget *menu, const char *label, int *var, ng_cb cb, void *user);
NGDEF int        ng_menu_add_sub(ng_widget *menu, const char *label, ng_widget *submenu);
NGDEF void       ng_menu_add_separator(ng_widget *menu);
NGDEF void       ng_menu_set_shortcut(ng_widget *menu, int index, const char *text);  /* display only */
NGDEF void       ng_menu_set_enabled(ng_widget *menu, int index, int enabled);
NGDEF void       ng_menu_set_icon(ng_widget *menu, int index, int icon);
NGDEF void       ng_menu_popup(ng_widget *menu, int x, int y);                   /* window coordinates */
NGDEF ng_widget *ng_menubar(ng_widget *parent);
NGDEF void       ng_menubar_add(ng_widget *mb, const char *label, ng_widget *menu);

NGDEF ng_widget *ng_dialog(ng_app *app, const char *title, int w, int h, int modal);
NGDEF ng_widget *ng_dialog_content(ng_widget *dlg);                              /* frame to fill */
NGDEF void       ng_dialog_close(ng_widget *dlg);
NGDEF void       ng_messagebox(ng_app *app, const char *title, const char *message, int icon, int buttons, ng_msg_cb cb, void *user);
NGDEF void       ng_prompt(ng_app *app, const char *title, const char *message, const char *initial, ng_prompt_cb cb, void *user);
NGDEF void       ng_color_dialog(ng_app *app, ng_color initial, ng_color_cb cb, void *user);
NGDEF void       ng_toast(ng_app *app, const char *text, int ms);

/* ======================================================================== */
/*  Rich widgets                                                             */
/* ======================================================================== */

/* Canvas: retained item list (tkinter canvas) + optional immediate draw callback */
NGDEF ng_widget *ng_canvas(ng_widget *parent, int w, int h);
NGDEF int  ng_canvas_line(ng_widget *c, int x0, int y0, int x1, int y1, ng_color col, int width);
NGDEF int  ng_canvas_rect(ng_widget *c, int x0, int y0, int x1, int y1, ng_color fill, ng_color outline);
NGDEF int  ng_canvas_oval(ng_widget *c, int x0, int y0, int x1, int y1, ng_color fill, ng_color outline);
NGDEF int  ng_canvas_polygon(ng_widget *c, const int *xy, int npoints, ng_color fill, ng_color outline);
NGDEF int  ng_canvas_text(ng_widget *c, int x, int y, const char *text, ng_color col);
NGDEF void ng_canvas_move(ng_widget *c, int id, int dx, int dy);
NGDEF void ng_canvas_delete(ng_widget *c, int id);
NGDEF void ng_canvas_clear(ng_widget *c);
NGDEF void ng_canvas_set_color(ng_widget *c, int id, ng_color fill, ng_color outline);
NGDEF int  ng_canvas_item_at(const ng_widget *c, int x, int y);                  /* topmost item id or 0 */
NGDEF void ng_canvas_on_draw(ng_widget *c, ng_draw_cb cb, void *user);           /* drawn before items */
NGDEF void ng_canvas_set_background(ng_widget *c, ng_color col);

/* GLView: a viewport you can render into with raw OpenGL (GL1 / Win32 back ends) */
NGDEF ng_widget *ng_glview(ng_widget *parent, int w, int h);
NGDEF void ng_glview_on_render(ng_widget *w, ng_gl_cb cb, void *user);
NGDEF void ng_glview_set_continuous(ng_widget *w, int on);                       /* redraw every frame */

/* Property editor: binds directly to your variables */
NGDEF ng_widget *ng_propeditor(ng_widget *parent);
NGDEF void ng_prop_category(ng_widget *pe, const char *name);
NGDEF void ng_prop_int(ng_widget *pe, const char *name, int *ptr, int min, int max);
NGDEF void ng_prop_float(ng_widget *pe, const char *name, float *ptr, float min, float max);
NGDEF void ng_prop_bool(ng_widget *pe, const char *name, int *ptr);
NGDEF void ng_prop_string(ng_widget *pe, const char *name, char *buf, size_t capacity);
NGDEF void ng_prop_color(ng_widget *pe, const char *name, ng_color *ptr);
NGDEF void ng_prop_enum(ng_widget *pe, const char *name, int *ptr, const char *items /* "A|B|C" */);
NGDEF void ng_prop_clear(ng_widget *pe);

NGDEF ng_widget *ng_colorpicker(ng_widget *parent);
NGDEF void       ng_colorpicker_set(ng_widget *w, ng_color c);
NGDEF ng_color   ng_colorpicker_get(const ng_widget *w);

NGDEF ng_widget *ng_calendar(ng_widget *parent);
NGDEF void       ng_calendar_set(ng_widget *w, int year, int month, int day);
NGDEF void       ng_calendar_get(const ng_widget *w, int *year, int *month, int *day);

NGDEF ng_widget *ng_chart(ng_widget *parent);
NGDEF int        ng_chart_add_series(ng_widget *w, const char *name, ng_color color);
NGDEF void       ng_chart_push(ng_widget *w, int series, float value);
NGDEF void       ng_chart_clear(ng_widget *w);
NGDEF void       ng_chart_set_range(ng_widget *w, float min, float max);         /* min == max: auto */
NGDEF void       ng_chart_set_bars(ng_widget *w, int bars);

NGDEF ng_widget *ng_console(ng_widget *parent);                                  /* coloured log view */
NGDEF void       ng_console_print(ng_widget *w, ng_color c, const char *fmt, ...);
NGDEF void       ng_console_clear(ng_widget *w);

NGDEF ng_widget *ng_custom(ng_widget *parent, int w, int h);                     /* draw yourself, see ng_canvas_on_draw */
NGDEF void       ng_custom_on_draw(ng_widget *w, ng_draw_cb cb, void *user);

#ifdef __cplusplus
}
#endif

#endif /* NANOGUI_H */

/* ######################################################################## */
/* ##                                                                    ## */
/* ##                         IMPLEMENTATION                             ## */
/* ##                                                                    ## */
/* ######################################################################## */
#ifdef NANOGUI_IMPLEMENTATION

/* pick a default back end when the user did not choose one */
#if !defined(NANOGUI_BACKEND_GL1) && !defined(NANOGUI_BACKEND_WIN32) && !defined(NANOGUI_BACKEND_SOFT) && !defined(NANOGUI_BACKEND_CUSTOM)
#ifdef _WIN32
#define NANOGUI_BACKEND_WIN32
#else
#define NANOGUI_BACKEND_GL1
#endif
#endif

#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <stdarg.h>
#include <math.h>
#include <time.h>

#ifndef NG_MALLOC
#define NG_MALLOC(n)      malloc(n)
#define NG_REALLOC(p, n)  realloc(p, n)
#define NG_FREE(p)        free(p)
#endif
#ifndef NG_ASSERT
#include <assert.h>
#define NG_ASSERT(x) assert(x)
#endif

#ifdef NANOGUI_STATIC
#define NGAPI static
#else
#define NGAPI
#endif

/* ------------------------------------------------------------------------ */
/*  Internal types                                                           */
/* ------------------------------------------------------------------------ */

#define NGF_HIDDEN    0x0001
#define NGF_DISABLED  0x0002
#define NGF_HOVER     0x0004
#define NGF_PRESSED   0x0008
#define NGF_FOCUS     0x0010
#define NGF_CHECKED   0x0020
#define NGF_FLAT      0x0040
#define NGF_BOLD      0x0080

#define NGC_FOCUSABLE 0x0001
#define NGC_CONTAINER 0x0002

#define NGI_MGR_PACK  1
#define NGI_MGR_GRID  2
#define NGI_MGR_PLACE 3

#define NGI_MAXCLIP   128
#define NGI_MAXGRID   64

typedef struct ng_class {
    const char *name;
    unsigned    flags;
    void (*draw)(ng_widget *w, ng_app *a);                       /* local coordinates */
    int  (*event)(ng_widget *w, ng_app *a, const ng_event *ev);  /* widget-local mouse coords */
    void (*measure)(ng_widget *w, ng_app *a, int *pw, int *ph);  /* preferred size */
    void (*layout)(ng_widget *w, ng_app *a);                     /* custom child layout */
    void (*destroy)(ng_widget *w);
} ng_class;

struct ng_widget {
    ng_app *app;
    const ng_class *cls;
    int type;
    ng_widget *parent, *first, *last, *prev, *next;
    int x, y, w, h;
    int req_w, req_h;
    int ipad_l, ipad_t, ipad_r, ipad_b;
    unsigned flags;
    char *text;
    char *tip;
    int font, align, icon, cursor;
    ng_color fg, bg;
    int has_fg, has_bg;
    int mgr;
    struct { int side, fill, expand, anchor, padx, pady, ipadx, ipady; } pk;
    struct { int row, col, rowspan, colspan, sticky, padx, pady; } gd;
    struct { int x, y, w, h; float rx, ry, rw, rh; int rel; } pl;
    int *gweights;                  /* lazily allocated: [0..63] columns, [64..127] rows */
    ng_cb cmd;       void *cmd_ud;
    ng_cb chg;       void *chg_ud;
    ng_event_cb hook; void *hook_ud;
    ng_widget *ctx_menu;
    void *user;
    void *data;
};

typedef struct { int id; double due, interval; ng_app_cb cb; void *ud; int dead; } ngi_timer;
typedef struct { int key, mods; ng_app_cb cb; void *ud; } ngi_accel;
typedef struct { char text[128]; double until; } ngi_toast;

struct ng_app {
    ng_platform *plat;
    int own_plat;
    ng_theme theme;
    ng_widget *root, *overlay;
    int win_w, win_h;
    int mx, my;
    ng_widget *focus, *hover, *capture;
    int fh[NG_FONT_COUNT];
    int ox, oy;
    int clip[NGI_MAXCLIP][4];
    int nclip, clip_over;
    int quit, dirty, need_layout, animating;
    double wake_at;
    ngi_timer *timers; int ntimers, ctimers, next_timer;
    ngi_accel *accels; int naccels, caccels;
    ng_widget **dead; int ndead, cdead;
    ng_widget **orphans; int norph, corph;
    ngi_toast toasts[4]; int ntoasts;
    ng_widget *tip_w; double tip_since; int tip_x, tip_y;
    int cursor, cursor_req;
    int click_btn, click_x, click_y, click_count; double click_t;
    int modal_count, menu_count;
    int in_draw;
};

typedef struct { char *s; int len, cap; } ngi_buf;

/* ------------------------------------------------------------------------ */
/*  Small helpers                                                            */
/* ------------------------------------------------------------------------ */

#define NGI_GROW(arr, count, cap, T) do { if ((count) >= (cap)) { (cap) = (cap) ? (cap) * 2 : 8; \
    (arr) = (T *)NG_REALLOC((arr), sizeof(T) * (size_t)(cap)); } } while (0)

static int ngi_mini(int a, int b) { return a < b ? a : b; }
static int ngi_maxi(int a, int b) { return a > b ? a : b; }
static int ngi_clampi(int v, int lo, int hi) { return v < lo ? lo : (v > hi ? hi : v); }
static float ngi_clampf(float v, float lo, float hi) { return v < lo ? lo : (v > hi ? hi : v); }
static int ngi_inside(int px, int py, int x, int y, int w, int h) { return px >= x && py >= y && px < x + w && py < y + h; }

static char *ngi_strdup(const char *s) {
    size_t n; char *r;
    if (!s) return NULL;
    n = strlen(s);
    r = (char *)NG_MALLOC(n + 1);
    if (r) memcpy(r, s, n + 1);
    return r;
}
static void ngi_set_str(char **dst, const char *s) {
    char *n = ngi_strdup(s);
    if (*dst) NG_FREE(*dst);
    *dst = n;
}

static void ngi_buf_reserve(ngi_buf *b, int need) {
    if (need + 1 > b->cap) {
        int nc = b->cap ? b->cap : 32;
        while (nc < need + 1) nc *= 2;
        b->s = (char *)NG_REALLOC(b->s, (size_t)nc);
        b->cap = nc;
    }
    if (!b->s) { b->s = (char *)NG_MALLOC(1); b->cap = 1; b->len = 0; }
}
static void ngi_buf_set(ngi_buf *b, const char *s) {
    int n = s ? (int)strlen(s) : 0;
    ngi_buf_reserve(b, n);
    if (n) memcpy(b->s, s, (size_t)n);
    b->s[n] = 0; b->len = n;
}
static void ngi_buf_insert(ngi_buf *b, int pos, const char *s, int n) {
    if (n <= 0) return;
    pos = ngi_clampi(pos, 0, b->len);
    ngi_buf_reserve(b, b->len + n);
    memmove(b->s + pos + n, b->s + pos, (size_t)(b->len - pos));
    memcpy(b->s + pos, s, (size_t)n);
    b->len += n; b->s[b->len] = 0;
}
static void ngi_buf_erase(ngi_buf *b, int pos, int n) {
    if (!b->s || n <= 0) return;
    pos = ngi_clampi(pos, 0, b->len);
    if (pos + n > b->len) n = b->len - pos;
    memmove(b->s + pos, b->s + pos + n, (size_t)(b->len - pos - n));
    b->len -= n; b->s[b->len] = 0;
}
static void ngi_buf_free(ngi_buf *b) { if (b->s) NG_FREE(b->s); b->s = NULL; b->len = b->cap = 0; }
static const char *ngi_buf_cstr(const ngi_buf *b) { return b->s ? b->s : ""; }

static int ngi_utf8_next(const char *s, int len, int i) {
    if (i >= len) return len;
    i++;
    while (i < len && (s[i] & 0xC0) == 0x80) i++;
    return i;
}
static int ngi_utf8_prev(const char *s, int i) {
    if (i <= 0) return 0;
    i--;
    while (i > 0 && (s[i] & 0xC0) == 0x80) i--;
    return i;
}
static int ngi_utf8_encode(unsigned int cp, char *out) {
    if (cp < 0x80) { out[0] = (char)cp; return 1; }
    if (cp < 0x800) { out[0] = (char)(0xC0 | (cp >> 6)); out[1] = (char)(0x80 | (cp & 0x3F)); return 2; }
    if (cp < 0x10000) { out[0] = (char)(0xE0 | (cp >> 12)); out[1] = (char)(0x80 | ((cp >> 6) & 0x3F)); out[2] = (char)(0x80 | (cp & 0x3F)); return 3; }
    out[0] = (char)(0xF0 | (cp >> 18)); out[1] = (char)(0x80 | ((cp >> 12) & 0x3F));
    out[2] = (char)(0x80 | ((cp >> 6) & 0x3F)); out[3] = (char)(0x80 | (cp & 0x3F));
    return 4;
}

/* ------------------------------------------------------------------------ */
/*  Colours                                                                  */
/* ------------------------------------------------------------------------ */

NGAPI ng_color ng_rgba(int r, int g, int b, int a) {
    ng_color c;
    c.r = (unsigned char)ngi_clampi(r, 0, 255); c.g = (unsigned char)ngi_clampi(g, 0, 255);
    c.b = (unsigned char)ngi_clampi(b, 0, 255); c.a = (unsigned char)ngi_clampi(a, 0, 255);
    return c;
}
NGAPI ng_color ng_rgb(int r, int g, int b) { return ng_rgba(r, g, b, 255); }
NGAPI ng_color ng_hex(unsigned int v) { return ng_rgba((int)((v >> 16) & 255), (int)((v >> 8) & 255), (int)(v & 255), 255); }
NGAPI ng_color ng_color_mix(ng_color a, ng_color b, float t) {
    t = ngi_clampf(t, 0.f, 1.f);
    return ng_rgba((int)(a.r + (b.r - a.r) * t + .5f), (int)(a.g + (b.g - a.g) * t + .5f),
                   (int)(a.b + (b.b - a.b) * t + .5f), (int)(a.a + (b.a - a.a) * t + .5f));
}
NGAPI ng_color ng_color_alpha(ng_color c, int alpha) { c.a = (unsigned char)ngi_clampi(alpha, 0, 255); return c; }

NGAPI void ng_hsv_to_rgb(float h, float s, float v, ng_color *out) {
    float r = v, g = v, b = v;
    if (s > 0.f) {
        int i; float f, p, q, t;
        h = (float)fmod(h, 360.0); if (h < 0) h += 360.f;
        h /= 60.f; i = (int)h; f = h - (float)i;
        p = v * (1.f - s); q = v * (1.f - s * f); t = v * (1.f - s * (1.f - f));
        switch (i) {
            case 0: r = v; g = t; b = p; break;
            case 1: r = q; g = v; b = p; break;
            case 2: r = p; g = v; b = t; break;
            case 3: r = p; g = q; b = v; break;
            case 4: r = t; g = p; b = v; break;
            default: r = v; g = p; b = q; break;
        }
    }
    out->r = (unsigned char)(r * 255.f + .5f); out->g = (unsigned char)(g * 255.f + .5f);
    out->b = (unsigned char)(b * 255.f + .5f); out->a = 255;
}
NGAPI void ng_rgb_to_hsv(ng_color c, float *h, float *s, float *v) {
    float r = c.r / 255.f, g = c.g / 255.f, b = c.b / 255.f;
    float mx = r > g ? (r > b ? r : b) : (g > b ? g : b);
    float mn = r < g ? (r < b ? r : b) : (g < b ? g : b);
    float d = mx - mn, hh = 0.f;
    if (d > 0.f) {
        if (mx == r) hh = (float)fmod((g - b) / d, 6.0);
        else if (mx == g) hh = (b - r) / d + 2.f;
        else hh = (r - g) / d + 4.f;
        hh *= 60.f; if (hh < 0.f) hh += 360.f;
    }
    *h = hh; *s = mx > 0.f ? d / mx : 0.f; *v = mx;
}

static ng_color ngi_lighten(ng_color c, float t) { return ng_color_mix(c, ng_rgb(255, 255, 255), t); }
static ng_color ngi_darken(ng_color c, float t)  { return ng_color_mix(c, ng_rgb(0, 0, 0), t); }

/* ------------------------------------------------------------------------ */
/*  Themes                                                                   */
/* ------------------------------------------------------------------------ */

NGAPI ng_theme ng_theme_light(void) {
    ng_theme t;
    t.bg = ng_hex(0xF3F5F9); t.panel = ng_hex(0xFFFFFF); t.panel_alt = ng_hex(0xEBEEF4);
    t.fg = ng_hex(0x1E2430); t.fg_dim = ng_hex(0x667085); t.fg_disabled = ng_hex(0xA9B0BD);
    t.border = ng_hex(0xC4CAD6); t.border_light = ng_hex(0xE1E5EC); t.input_bg = ng_hex(0xFFFFFF);
    t.accent = ng_hex(0x2F6FED); t.accent_hover = ng_hex(0x4A84F5); t.accent_press = ng_hex(0x2459C4);
    t.accent_fg = ng_hex(0xFFFFFF);
    t.hover = ng_hex(0xE4E9F2); t.pressed = ng_hex(0xD3DAE7); t.selection = ng_hex(0x2F6FED);
    t.selection_fg = ng_hex(0xFFFFFF); t.header = ng_hex(0xE8ECF3);
    t.success = ng_hex(0x1FA463); t.warning = ng_hex(0xE8A317); t.danger = ng_hex(0xDB3B4B);
    t.tooltip_bg = ng_hex(0x20263A); t.tooltip_fg = ng_hex(0xF4F6FB); t.shadow = ng_rgba(10, 20, 50, 255);
    t.radius = 4; t.padding = 8; t.scrollbar_w = 12;
    return t;
}
NGAPI ng_theme ng_theme_dark(void) {
    ng_theme t;
    t.bg = ng_hex(0x1D2027); t.panel = ng_hex(0x262A33); t.panel_alt = ng_hex(0x2C313C);
    t.fg = ng_hex(0xE7EAF1); t.fg_dim = ng_hex(0x9AA3B4); t.fg_disabled = ng_hex(0x5B6372);
    t.border = ng_hex(0x434A5A); t.border_light = ng_hex(0x323845); t.input_bg = ng_hex(0x181B21);
    t.accent = ng_hex(0x4C8DFF); t.accent_hover = ng_hex(0x6AA0FF); t.accent_press = ng_hex(0x3A74DB);
    t.accent_fg = ng_hex(0xFFFFFF);
    t.hover = ng_hex(0x343A48); t.pressed = ng_hex(0x3F4757); t.selection = ng_hex(0x3C73D8);
    t.selection_fg = ng_hex(0xFFFFFF); t.header = ng_hex(0x2D323E);
    t.success = ng_hex(0x3DD68C); t.warning = ng_hex(0xF2B94B); t.danger = ng_hex(0xF2606E);
    t.tooltip_bg = ng_hex(0xEEF1F8); t.tooltip_fg = ng_hex(0x1D2027); t.shadow = ng_rgba(0, 0, 0, 255);
    t.radius = 4; t.padding = 8; t.scrollbar_w = 12;
    return t;
}
NGAPI ng_theme ng_theme_classic(void) {
    ng_theme t;
    t.bg = ng_hex(0xD4D0C8); t.panel = ng_hex(0xFFFFFF); t.panel_alt = ng_hex(0xE6E3DC);
    t.fg = ng_hex(0x000000); t.fg_dim = ng_hex(0x404040); t.fg_disabled = ng_hex(0x808080);
    t.border = ng_hex(0x404040); t.border_light = ng_hex(0xFFFFFF); t.input_bg = ng_hex(0xFFFFFF);
    t.accent = ng_hex(0x0A246A); t.accent_hover = ng_hex(0x1C3A92); t.accent_press = ng_hex(0x061849);
    t.accent_fg = ng_hex(0xFFFFFF);
    t.hover = ng_hex(0xDCD9D2); t.pressed = ng_hex(0xB9B5AB); t.selection = ng_hex(0x0A246A);
    t.selection_fg = ng_hex(0xFFFFFF); t.header = ng_hex(0xD4D0C8);
    t.success = ng_hex(0x008000); t.warning = ng_hex(0xB8860B); t.danger = ng_hex(0xB00020);
    t.tooltip_bg = ng_hex(0xFFFFE1); t.tooltip_fg = ng_hex(0x000000); t.shadow = ng_rgba(0, 0, 0, 255);
    t.radius = 0; t.padding = 6; t.scrollbar_w = 16;
    return t;
}

/* ------------------------------------------------------------------------ */
/*  Drawing primitives (all coordinates local to the widget being drawn)    */
/* ------------------------------------------------------------------------ */

NGAPI void ng_fill_rect(ng_app *a, int x, int y, int w, int h, ng_color c) {
    if (w <= 0 || h <= 0 || c.a == 0) return;
    a->plat->fill_rect(a->plat, a->ox + x, a->oy + y, w, h, c);
}
NGAPI void ng_draw_rect(ng_app *a, int x, int y, int w, int h, ng_color c) {
    if (w <= 0 || h <= 0) return;
    ng_fill_rect(a, x, y, w, 1, c);
    if (h > 1) ng_fill_rect(a, x, y + h - 1, w, 1, c);
    if (h > 2) { ng_fill_rect(a, x, y + 1, 1, h - 2, c); if (w > 1) ng_fill_rect(a, x + w - 1, y + 1, 1, h - 2, c); }
}
static int ngi_corner_inset(int r, int i) {
    float dy = (float)r - (float)i - 0.5f;
    float dx = (float)r - (float)sqrt((double)r * r - (double)dy * dy);
    return (int)(dx + 0.5f);
}
NGAPI void ng_fill_round_rect(ng_app *a, int x, int y, int w, int h, int r, ng_color c) {
    int i;
    if (r > w / 2) r = w / 2;
    if (r > h / 2) r = h / 2;
    if (r <= 1) { ng_fill_rect(a, x, y, w, h, c); return; }
    ng_fill_rect(a, x, y + r, w, h - 2 * r, c);
    for (i = 0; i < r; i++) {
        int in = ngi_corner_inset(r, i);
        ng_fill_rect(a, x + in, y + i, w - 2 * in, 1, c);
        ng_fill_rect(a, x + in, y + h - 1 - i, w - 2 * in, 1, c);
    }
}
NGAPI void ng_draw_round_rect(ng_app *a, int x, int y, int w, int h, int r, ng_color c) {
    int i;
    if (r > w / 2) r = w / 2;
    if (r > h / 2) r = h / 2;
    if (r <= 1) { ng_draw_rect(a, x, y, w, h, c); return; }
    {
        int in0 = ngi_corner_inset(r, 0);
        ng_fill_rect(a, x + in0, y, w - 2 * in0, 1, c);
        ng_fill_rect(a, x + in0, y + h - 1, w - 2 * in0, 1, c);
    }
    for (i = 1; i <= r; i++) {
        int in = ngi_corner_inset(r, i - 1);
        int nx = (i < r) ? ngi_corner_inset(r, i) : 0;
        int sw = in - nx + 1;
        if (i == r) { in = ngi_corner_inset(r, r - 1); nx = 0; sw = in + 1; }
        if (i < r) {
            ng_fill_rect(a, x + nx, y + i, sw, 1, c);
            ng_fill_rect(a, x + w - 1 - in, y + i, sw, 1, c);
            ng_fill_rect(a, x + nx, y + h - 1 - i, sw, 1, c);
            ng_fill_rect(a, x + w - 1 - in, y + h - 1 - i, sw, 1, c);
        }
    }
    ng_fill_rect(a, x, y + r, 1, h - 2 * r, c);
    ng_fill_rect(a, x + w - 1, y + r, 1, h - 2 * r, c);
}
NGAPI void ng_draw_gradient(ng_app *a, int x, int y, int w, int h, ng_color top, ng_color bottom) {
    if (w <= 0 || h <= 0) return;
    if (a->plat->gradient_rect) {
        a->plat->gradient_rect(a->plat, a->ox + x, a->oy + y, w, h, top, bottom);
    } else {
        int i;
        for (i = 0; i < h; i++)
            ng_fill_rect(a, x, y + i, w, 1, ng_color_mix(top, bottom, h > 1 ? (float)i / (float)(h - 1) : 0.f));
    }
}
NGAPI void ng_draw_line(ng_app *a, int x0, int y0, int x1, int y1, ng_color c) {
    if (c.a == 0) return;
    if (y0 == y1) { ng_fill_rect(a, x0 < x1 ? x0 : x1, y0, abs(x1 - x0) + 1, 1, c); return; }
    if (x0 == x1) { ng_fill_rect(a, x0, y0 < y1 ? y0 : y1, 1, abs(y1 - y0) + 1, c); return; }
    a->plat->line(a->plat, a->ox + x0, a->oy + y0, a->ox + x1, a->oy + y1, c);
}
NGAPI void ng_draw_line_w(ng_app *a, int x0, int y0, int x1, int y1, int width, ng_color c) {
    int i, dx = abs(x1 - x0), dy = abs(y1 - y0);
    if (width <= 1) { ng_draw_line(a, x0, y0, x1, y1, c); return; }
    for (i = -(width / 2); i < width - width / 2; i++) {
        if (dx >= dy) ng_draw_line(a, x0, y0 + i, x1, y1 + i, c);
        else ng_draw_line(a, x0 + i, y0, x1 + i, y1, c);
    }
}
NGAPI void ng_fill_ellipse(ng_app *a, int cx, int cy, int rx, int ry, ng_color c) {
    int y;
    if (rx <= 0 || ry <= 0) return;
    for (y = -ry; y <= ry; y++) {
        float t = (float)y / (float)ry;
        int hw = (int)((float)rx * (float)sqrt(1.0 - (double)t * t) + 0.5f);
        ng_fill_rect(a, cx - hw, cy + y, hw * 2 + 1, 1, c);
    }
}
NGAPI void ng_draw_ellipse(ng_app *a, int cx, int cy, int rx, int ry, ng_color c) {
    int i, n, px = 0, py = 0;
    if (rx <= 0 || ry <= 0) return;
    n = (rx + ry) * 2; if (n < 16) n = 16;
    for (i = 0; i <= n; i++) {
        double t = 6.283185307179586 * (double)i / (double)n;
        int x = cx + (int)floor(cos(t) * rx + 0.5), y = cy + (int)floor(sin(t) * ry + 0.5);
        if (i > 0) ng_draw_line(a, px, py, x, y, c);
        px = x; py = y;
    }
}
NGAPI void ng_fill_circle(ng_app *a, int cx, int cy, int r, ng_color c) { ng_fill_ellipse(a, cx, cy, r, r, c); }
NGAPI void ng_draw_circle(ng_app *a, int cx, int cy, int r, ng_color c) { ng_draw_ellipse(a, cx, cy, r, r, c); }

NGAPI void ng_fill_polygon(ng_app *a, const int *xy, int n, ng_color c) {
    int i, y, miny, maxy;
    float *xs;
    if (n < 3) return;
    miny = maxy = xy[1];
    for (i = 1; i < n; i++) { if (xy[i * 2 + 1] < miny) { miny = xy[i * 2 + 1]; } if (xy[i * 2 + 1] > maxy) maxy = xy[i * 2 + 1]; }
    xs = (float *)NG_MALLOC(sizeof(float) * (size_t)(n + 1));
    if (!xs) return;
    for (y = miny; y <= maxy; y++) {
        int cnt = 0, j, k;
        float fy = (float)y + 0.5f;
        for (i = 0; i < n; i++) {
            int j2 = (i + 1) % n;
            float y0 = (float)xy[i * 2 + 1], y1 = (float)xy[j2 * 2 + 1];
            if ((y0 <= fy && y1 > fy) || (y1 <= fy && y0 > fy)) {
                float t = (fy - y0) / (y1 - y0);
                xs[cnt++] = (float)xy[i * 2] + t * (float)(xy[j2 * 2] - xy[i * 2]);
            }
        }
        for (j = 1; j < cnt; j++) { float v = xs[j]; k = j - 1; while (k >= 0 && xs[k] > v) { xs[k + 1] = xs[k]; k--; } xs[k + 1] = v; }
        for (j = 0; j + 1 < cnt; j += 2) {
            int x0 = (int)floor(xs[j] + 0.5f), x1 = (int)floor(xs[j + 1] + 0.5f);
            if (x1 > x0) ng_fill_rect(a, x0, y, x1 - x0, 1, c);
        }
    }
    NG_FREE(xs);
}
NGAPI void ng_draw_polygon(ng_app *a, const int *xy, int n, ng_color c) {
    int i;
    for (i = 0; i < n; i++) { int j = (i + 1) % n; ng_draw_line(a, xy[i * 2], xy[i * 2 + 1], xy[j * 2], xy[j * 2 + 1], c); }
}

NGAPI int ng_text_width(ng_app *a, const char *s, int font) {
    int w = 0, h = 0;
    if (!s || !*s) return 0;
    a->plat->text_size(a->plat, s, (int)strlen(s), font, &w, &h);
    return w;
}
static int ngi_tw_n(ng_app *a, const char *s, int n, int font) {
    int w = 0, h = 0;
    if (!s || n <= 0) return 0;
    a->plat->text_size(a->plat, s, n, font, &w, &h);
    return w;
}
NGAPI int ng_text_height(ng_app *a, int font) { return a->fh[ngi_clampi(font, 0, NG_FONT_COUNT - 1)]; }

NGAPI void ng_draw_text_n(ng_app *a, int x, int y, const char *s, int len, ng_color c, int font) {
    if (!s || len <= 0 || c.a == 0) return;
    a->plat->text(a->plat, a->ox + x, a->oy + y, s, len, c, font);
}
NGAPI void ng_draw_text(ng_app *a, int x, int y, const char *s, ng_color c, int font) {
    if (s) ng_draw_text_n(a, x, y, s, (int)strlen(s), c, font);
}

NGAPI void ng_push_clip(ng_app *a, int x, int y, int w, int h) {
    int x0 = a->ox + x, y0 = a->oy + y, x1 = x0 + (w < 0 ? 0 : w), y1 = y0 + (h < 0 ? 0 : h);
    if (a->nclip > 0 && a->nclip <= NGI_MAXCLIP) {
        int *t = a->clip[a->nclip - 1];
        if (x0 < t[0]) x0 = t[0];
        if (y0 < t[1]) y0 = t[1];
        if (x1 > t[0] + t[2]) x1 = t[0] + t[2];
        if (y1 > t[1] + t[3]) y1 = t[1] + t[3];
    }
    if (x1 < x0) x1 = x0;
    if (y1 < y0) y1 = y0;
    if (a->nclip < NGI_MAXCLIP) {
        a->clip[a->nclip][0] = x0; a->clip[a->nclip][1] = y0;
        a->clip[a->nclip][2] = x1 - x0; a->clip[a->nclip][3] = y1 - y0;
        a->nclip++;
        a->plat->set_clip(a->plat, x0, y0, x1 - x0, y1 - y0);
    } else a->clip_over++;
}
NGAPI void ng_pop_clip(ng_app *a) {
    if (a->clip_over > 0) { a->clip_over--; return; }
    if (a->nclip > 0) a->nclip--;
    if (a->nclip > 0) {
        int *t = a->clip[a->nclip - 1];
        a->plat->set_clip(a->plat, t[0], t[1], t[2], t[3]);
    } else a->plat->clear_clip(a->plat);
}
static int ngi_clip_empty(ng_app *a) {
    if (a->nclip <= 0 || a->clip_over > 0) return 0;
    return a->clip[a->nclip - 1][2] <= 0 || a->clip[a->nclip - 1][3] <= 0;
}

NGAPI void ng_draw_shadow(ng_app *a, int x, int y, int w, int h, int spread) {
    int i;
    for (i = spread; i >= 1; i--) {
        int alpha = 26 / (i + 1) + 2;
        ng_fill_round_rect(a, x - i, y - i + 2, w + 2 * i, h + 2 * i, a->theme.radius + i,
                           ng_color_alpha(a->theme.shadow, alpha));
    }
}

NGAPI void ng_draw_arrow(ng_app *a, int cx, int cy, int s, int dir, ng_color c) {
    int p[6];
    switch (dir) {
        case NG_TOP:    p[0] = cx - s; p[1] = cy + s / 2 + 1; p[2] = cx + s; p[3] = cy + s / 2 + 1; p[4] = cx; p[5] = cy - s / 2 - 1; break;
        case NG_BOTTOM: p[0] = cx - s; p[1] = cy - s / 2; p[2] = cx + s; p[3] = cy - s / 2; p[4] = cx; p[5] = cy + s / 2 + 1; break;
        case NG_LEFT:   p[0] = cx + s / 2 + 1; p[1] = cy - s; p[2] = cx + s / 2 + 1; p[3] = cy + s; p[4] = cx - s / 2 - 1; p[5] = cy; break;
        default:        p[0] = cx - s / 2; p[1] = cy - s; p[2] = cx - s / 2; p[3] = cy + s; p[4] = cx + s / 2 + 1; p[5] = cy; break;
    }
    ng_fill_polygon(a, p, 3, c);
}

/* ------------------------------------------------------------------------ */
/*  Vector icons: tiny command language on a 16x16 grid                      */
/*    r x,y,w,h  rectangle outline      R x,y,w,h  filled rectangle           */
/*    l x0,y0,x1,y1 line                c cx,cy,r  circle outline             */
/*    C cx,cy,r  filled circle          p x0,y0,x1,y1,...  filled polygon      */
/* ------------------------------------------------------------------------ */

static const char *ngi_icon_defs[NG_ICON_COUNT] = {
    "",
    /* NEW      */ "l3,1,9,1;l9,1,13,5;l13,5,13,15;l13,15,3,15;l3,15,3,1;l9,1,9,5;l9,5,13,5;l8,8,8,12;l6,10,10,10",
    /* OPEN     */ "l1,3,6,3;l6,3,8,5;l8,5,14,5;l14,5,14,8;l1,3,1,13;l1,13,3,13;l3,13,5,8;l5,8,15,8;l15,8,13,13;l3,13,13,13",
    /* SAVE     */ "r2,2,12,12;r5,2,6,4;R4,9,8,5;R9,3,1,2",
    /* CUT      */ "c4,12,2;c12,12,2;l5,10,11,2;l11,10,5,2",
    /* COPY     */ "r2,2,8,9;r6,5,8,9",
    /* PASTE    */ "r3,3,10,11;R5,1,6,3;l5,7,11,7;l5,10,11,10",
    /* UNDO     */ "l3,6,7,2;l3,6,7,10;l3,6,10,6;l10,6,13,8;l13,8,13,11;l13,11,10,13;l10,13,6,13",
    /* REDO     */ "l13,6,9,2;l13,6,9,10;l13,6,6,6;l6,6,3,8;l3,8,3,11;l3,11,6,13;l6,13,10,13",
    /* PLAY     */ "p4,2,13,8,4,14",
    /* PAUSE    */ "R4,2,3,12;R9,2,3,12",
    /* STOP     */ "R3,3,10,10",
    /* SETTINGS */ "c8,8,3;c8,8,6;l8,1,8,3;l8,13,8,15;l1,8,3,8;l13,8,15,8;l3,3,4,4;l12,12,13,13;l3,13,4,12;l12,4,13,3",
    /* SEARCH   */ "c7,7,5;l11,11,15,15;l11,12,14,15",
    /* PLUS     */ "l8,3,8,13;l3,8,13,8",
    /* MINUS    */ "l3,8,13,8",
    /* CLOSE    */ "l3,3,13,13;l13,3,3,13",
    /* CHECK    */ "l3,8,6,12;l6,12,13,4;l3,9,6,13;l6,13,13,5",
    /* HOME     */ "l2,8,8,2;l8,2,14,8;l4,7,4,14;l12,7,12,14;l4,14,12,14;R7,10,2,4",
    /* FOLDER   */ "R1,3,6,2;r1,5,14,9",
    /* FILE     */ "l3,1,9,1;l9,1,13,5;l13,5,13,15;l3,15,13,15;l3,1,3,15;l9,1,9,5;l9,5,13,5;l5,9,11,9;l5,12,11,12",
    /* REFRESH  */ "c8,8,5;p10,1,15,1,15,6;R3,8,2,1",
    /* TRASH    */ "l2,4,14,4;r4,4,8,11;l6,1,10,1;l6,1,6,4;l10,1,10,4;l7,6,7,12;l9,6,9,12",
    /* INFO     */ "c8,8,7;R7,7,2,5;R7,4,2,2",
    /* WARNING  */ "l8,1,15,14;l15,14,1,14;l1,14,8,1;R7,5,2,5;R7,11,2,2",
    /* ERROR    */ "c8,8,7;l5,5,11,11;l11,5,5,11",
    /* QUESTION */ "c8,8,7;l6,6,8,4;l8,4,10,6;l10,6,8,8;l8,8,8,10;R7,11,2,2",
    /* UP       */ "l8,2,8,14;l3,7,8,2;l13,7,8,2",
    /* DOWN     */ "l8,2,8,14;l3,9,8,14;l13,9,8,14",
    /* LEFT     */ "l2,8,14,8;l7,3,2,8;l7,13,2,8",
    /* RIGHT    */ "l2,8,14,8;l9,3,14,8;l9,13,14,8",
    /* STAR     */ "p8,1,10,6,15,6,11,9,13,14,8,11,3,14,5,9,1,6,6,6",
    /* HEART    */ "p8,14,1,7,1,4,3,2,6,2,8,4,10,2,13,2,15,4,15,7",
    /* LOCK     */ "r3,7,10,8;l5,7,5,4;l11,7,11,4;l5,4,11,4;R7,10,2,3",
    /* USER     */ "C8,5,3;l2,14,3,10;l3,10,13,10;l13,10,14,14;l2,14,14,14",
    /* CHART    */ "l2,2,2,14;l2,14,14,14;R4,9,2,5;R7,5,2,9;R10,7,2,7",
    /* CODE     */ "l5,4,1,8;l1,8,5,12;l11,4,15,8;l15,8,11,12;l9,3,7,13"
};

NGAPI void ng_draw_icon(ng_app *a, int icon, int x, int y, int size, ng_color c) {
    const char *s;
    int th = size >= 24 ? 2 : 1;
    if (icon <= 0 || icon >= NG_ICON_COUNT) return;
    s = ngi_icon_defs[icon];
#define NGI_SC(v) ((v) * size / 16)
    while (*s) {
        char cmd = *s++;
        int v[40], n = 0;
        while (*s && *s != ';') {
            char *e; long val = strtol(s, &e, 10);
            if (e == s) { s++; continue; }
            if (n < 40) v[n++] = (int)val;
            s = e; if (*s == ',') s++;
        }
        if (*s == ';') s++;
        switch (cmd) {
            case 'r': if (n >= 4) ng_draw_rect(a, x + NGI_SC(v[0]), y + NGI_SC(v[1]), ngi_maxi(2, NGI_SC(v[0] + v[2]) - NGI_SC(v[0])), ngi_maxi(2, NGI_SC(v[1] + v[3]) - NGI_SC(v[1])), c); break;
            case 'R': if (n >= 4) ng_fill_rect(a, x + NGI_SC(v[0]), y + NGI_SC(v[1]), ngi_maxi(1, NGI_SC(v[0] + v[2]) - NGI_SC(v[0])), ngi_maxi(1, NGI_SC(v[1] + v[3]) - NGI_SC(v[1])), c); break;
            case 'l': if (n >= 4) ng_draw_line_w(a, x + NGI_SC(v[0]), y + NGI_SC(v[1]), x + NGI_SC(v[2]), y + NGI_SC(v[3]), th, c); break;
            case 'c': if (n >= 3) ng_draw_circle(a, x + NGI_SC(v[0]), y + NGI_SC(v[1]), ngi_maxi(1, NGI_SC(v[2])), c); break;
            case 'C': if (n >= 3) ng_fill_circle(a, x + NGI_SC(v[0]), y + NGI_SC(v[1]), ngi_maxi(1, NGI_SC(v[2])), c); break;
            case 'p': {
                int pts[40], i;
                for (i = 0; i + 1 < n; i += 2) { pts[i] = x + NGI_SC(v[i]); pts[i + 1] = y + NGI_SC(v[i + 1]); }
                ng_fill_polygon(a, pts, n / 2, c);
            } break;
            default: break;
        }
    }
#undef NGI_SC
}

/* texture helpers */
NGAPI int ng_texture_create(ng_app *a, const unsigned char *rgba, int w, int h) {
    if (!a->plat->texture_create) return 0;
    return a->plat->texture_create(a->plat, rgba, w, h);
}
NGAPI void ng_texture_destroy(ng_app *a, int tex) { if (tex > 0 && a->plat->texture_destroy) a->plat->texture_destroy(a->plat, tex); }
NGAPI void ng_texture_draw(ng_app *a, int tex, int x, int y, int w, int h, ng_color tint) {
    if (tex > 0 && a->plat->texture_draw) a->plat->texture_draw(a->plat, tex, a->ox + x, a->oy + y, w, h, tint);
}

/* ------------------------------------------------------------------------ */
/*  Widget infrastructure                                                    */
/* ------------------------------------------------------------------------ */

#define NGF_DEAD 0x0100

static void ngi_close_menus(ng_app *a);                    /* menus (defined later) */
static void ngi_menu_popup_at(ng_widget *menu, int x, int y);
static ng_widget *ngi_top_menu(ng_app *a);
static ng_widget *ngi_top_dialog(ng_app *a);
static void ngi_layout(ng_widget *w);
static void ngi_pref(ng_widget *w, int *pw, int *ph);

static void ngi_dirty(ng_app *a) { a->dirty = 1; }
static void ngi_dirty_layout(ng_app *a) { a->dirty = 1; a->need_layout = 1; }

static void ngi_attach(ng_widget *parent, ng_widget *w) {
    w->parent = parent; w->next = NULL; w->prev = parent->last;
    if (parent->last) parent->last->next = w; else parent->first = w;
    parent->last = w;
}
static void ngi_detach(ng_widget *w) {
    ng_widget *p = w->parent;
    if (!p) return;
    if (w->prev) w->prev->next = w->next; else p->first = w->next;
    if (w->next) w->next->prev = w->prev; else p->last = w->prev;
    w->parent = NULL; w->prev = w->next = NULL;
}

static ng_widget *ngi_alloc(ng_app *a, ng_widget *parent, int type, const ng_class *cls, size_t dsize) {
    ng_widget *w = (ng_widget *)NG_MALLOC(sizeof(ng_widget));
    if (!w) return NULL;
    memset(w, 0, sizeof(*w));
    w->app = a; w->cls = cls; w->type = type;
    w->mgr = NGI_MGR_PACK; w->pk.side = NG_TOP; w->pk.anchor = NG_CENTER;
    w->gd.rowspan = 1; w->gd.colspan = 1;
    w->font = NG_FONT_NORMAL;
    if (dsize) { w->data = NG_MALLOC(dsize); memset(w->data, 0, dsize); }
    if (parent) ngi_attach(parent, w);
    ngi_dirty_layout(a);
    return w;
}

static void ngi_remove_orphan(ng_app *a, ng_widget *w) {
    int i;
    for (i = 0; i < a->norph; i++)
        if (a->orphans[i] == w) { a->orphans[i] = a->orphans[--a->norph]; return; }
}
static void ngi_free_tree(ng_widget *w) {
    ng_app *a = w->app;
    while (w->first) { ng_widget *c = w->first; w->first = c->next; c->parent = NULL; ngi_free_tree(c); }
    if (a->focus == w) a->focus = NULL;
    if (a->hover == w) a->hover = NULL;
    if (a->capture == w) a->capture = NULL;
    if (a->tip_w == w) a->tip_w = NULL;
    if (w->cls && w->cls->destroy) w->cls->destroy(w);
    ngi_remove_orphan(a, w);
    if (w->text) NG_FREE(w->text);
    if (w->tip) NG_FREE(w->tip);
    if (w->gweights) NG_FREE(w->gweights);
    if (w->data) NG_FREE(w->data);
    NG_FREE(w);
}
static void ngi_flush_dead(ng_app *a) {
    int i, n;
    if (!a->ndead) return;
    n = a->ndead;
    for (i = 0; i < n; i++) {
        ng_widget *p;
        for (p = a->dead[i]->parent; p; p = p->parent)
            if (p->flags & NGF_DEAD) { a->dead[i] = NULL; break; }
    }
    for (i = 0; i < n; i++) {
        ng_widget *w = a->dead[i];
        if (!w) continue;
        ngi_detach(w);
        ngi_free_tree(w);
    }
    a->ndead = 0;
    ngi_dirty_layout(a);
}

NGAPI void ng_destroy_widget(ng_widget *w) {
    ng_app *a;
    if (!w || (w->flags & NGF_DEAD)) return;
    a = w->app;
    if (w == a->root || w == a->overlay) return;
    w->flags |= NGF_DEAD;
    NGI_GROW(a->dead, a->ndead, a->cdead, ng_widget *);
    a->dead[a->ndead++] = w;
    ngi_dirty(a);
}

static void ngi_abs_pos(const ng_widget *w, int *ax, int *ay) {
    int x = 0, y = 0;
    for (; w; w = w->parent) { x += w->x; y += w->y; }
    *ax = x; *ay = y;
}

/* ------------------------------------------------------------------------ */
/*  Layout: pack / grid / place                                              */
/* ------------------------------------------------------------------------ */

static void ngi_req(ng_widget *c, int padx, int pady, int ipx, int ipy, int *rw, int *rh) {
    int pw, ph;
    ngi_pref(c, &pw, &ph);
    *rw = pw + 2 * ipx + 2 * padx;
    *rh = ph + 2 * ipy + 2 * pady;
}
static void ngi_pack_req(ng_widget *c, int *rw, int *rh) {
    ngi_req(c, c->pk.padx, c->pk.pady, c->pk.ipadx, c->pk.ipady, rw, rh);
}

static int ngi_pack_collect(ng_widget *w, ng_widget ***out) {
    int n = 0; ng_widget *c; ng_widget **arr;
    for (c = w->first; c; c = c->next) if (!(c->flags & NGF_HIDDEN) && c->mgr == NGI_MGR_PACK) n++;
    *out = NULL;
    if (!n) return 0;
    arr = (ng_widget **)NG_MALLOC(sizeof(ng_widget *) * (size_t)n);
    n = 0;
    for (c = w->first; c; c = c->next) if (!(c->flags & NGF_HIDDEN) && c->mgr == NGI_MGR_PACK) arr[n++] = c;
    *out = arr;
    return n;
}

static int ngi_xexp(ng_widget **sl, int n, int i, int cavw) {
    int num = 0, mn = cavw, cur;
    for (; i < n; i++) {
        int rw, rh; ngi_pack_req(sl[i], &rw, &rh);
        if (sl[i]->pk.side == NG_TOP || sl[i]->pk.side == NG_BOTTOM) {
            if (num) { cur = (cavw - rw) / num; if (cur < mn) mn = cur; }
        } else { cavw -= rw; if (sl[i]->pk.expand) num++; }
    }
    if (num) { cur = cavw / num; if (cur < mn) mn = cur; }
    return mn < 0 ? 0 : mn;
}
static int ngi_yexp(ng_widget **sl, int n, int i, int cavh) {
    int num = 0, mn = cavh, cur;
    for (; i < n; i++) {
        int rw, rh; ngi_pack_req(sl[i], &rw, &rh);
        if (sl[i]->pk.side == NG_LEFT || sl[i]->pk.side == NG_RIGHT) {
            if (num) { cur = (cavh - rh) / num; if (cur < mn) mn = cur; }
        } else { cavh -= rh; if (sl[i]->pk.expand) num++; }
    }
    if (num) { cur = cavh / num; if (cur < mn) mn = cur; }
    return mn < 0 ? 0 : mn;
}

static void ngi_pack_measure(ng_widget *w, int *ow, int *oh) {
    ng_widget **sl; int n = ngi_pack_collect(w, &sl), i;
    int width = 0, height = 0, maxw = 0, maxh = 0;
    for (i = 0; i < n; i++) {
        int rw, rh, tmp; ngi_pack_req(sl[i], &rw, &rh);
        if (sl[i]->pk.side == NG_TOP || sl[i]->pk.side == NG_BOTTOM) {
            tmp = rw + width; if (tmp > maxw) maxw = tmp; height += rh;
        } else {
            tmp = rh + height; if (tmp > maxh) maxh = tmp; width += rw;
        }
    }
    if (width > maxw) maxw = width;
    if (height > maxh) maxh = height;
    if (sl) NG_FREE(sl);
    *ow = maxw; *oh = maxh;
}

static void ngi_place_in_parcel(ng_widget *s, int fx, int fy, int fw, int fh, int padx, int pady,
                                int ipx, int ipy, int anchor, int fillx, int filly) {
    int pw, ph, bw, bh, availw = fw - 2 * padx, availh = fh - 2 * pady, px, py;
    ngi_pref(s, &pw, &ph);
    bw = pw + 2 * ipx; bh = ph + 2 * ipy;
    if (fillx) bw = availw;
    if (filly) bh = availh;
    if (bw > availw) bw = availw;
    if (bh > availh) bh = availh;
    if (bw < 0) bw = 0;
    if (bh < 0) bh = 0;
    px = fx + padx; py = fy + pady;
    switch (anchor) {
        case NG_N:  px += (availw - bw) / 2; break;
        case NG_S:  px += (availw - bw) / 2; py += availh - bh; break;
        case NG_E:  px += availw - bw; py += (availh - bh) / 2; break;
        case NG_W:  py += (availh - bh) / 2; break;
        case NG_NE: px += availw - bw; break;
        case NG_NW: break;
        case NG_SE: px += availw - bw; py += availh - bh; break;
        case NG_SW: py += availh - bh; break;
        default:    px += (availw - bw) / 2; py += (availh - bh) / 2; break;
    }
    s->x = px; s->y = py; s->w = bw; s->h = bh;
}

static void ngi_pack_layout(ng_widget *w) {
    ng_widget **sl; int n = ngi_pack_collect(w, &sl), i;
    int cx = w->ipad_l, cy = w->ipad_t;
    int cw = w->w - w->ipad_l - w->ipad_r, ch = w->h - w->ipad_t - w->ipad_b;
    for (i = 0; i < n; i++) {
        ng_widget *s = sl[i];
        int rw, rh, fx, fy, fw, fh;
        ngi_pack_req(s, &rw, &rh);
        if (s->pk.side == NG_TOP || s->pk.side == NG_BOTTOM) {
            fw = cw; fh = rh;
            if (s->pk.expand) fh += ngi_yexp(sl, n, i, ch);
            if (fh > ch) fh = ch;
            if (fh < 0) fh = 0;
            fx = cx;
            if (s->pk.side == NG_TOP) { fy = cy; cy += fh; } else fy = cy + ch - fh;
            ch -= fh;
        } else {
            fh = ch; fw = rw;
            if (s->pk.expand) fw += ngi_xexp(sl, n, i, cw);
            if (fw > cw) fw = cw;
            if (fw < 0) fw = 0;
            fy = cy;
            if (s->pk.side == NG_LEFT) { fx = cx; cx += fw; } else fx = cx + cw - fw;
            cw -= fw;
        }
        ngi_place_in_parcel(s, fx, fy, fw, fh, s->pk.padx, s->pk.pady, s->pk.ipadx, s->pk.ipady,
                            s->pk.anchor, s->pk.fill & NG_FILL_X, s->pk.fill & NG_FILL_Y);
    }
    if (sl) NG_FREE(sl);
}

typedef struct { int ncols, nrows; int colw[NGI_MAXGRID], rowh[NGI_MAXGRID]; } ngi_gridinfo;

static void ngi_grid_calc(ng_widget *w, ngi_gridinfo *g) {
    ng_widget *c; int pass;
    memset(g, 0, sizeof(*g));
    for (pass = 0; pass < 2; pass++) {
        for (c = w->first; c; c = c->next) {
            int rw, rh, col, row, cs, rs, i, sum;
            if ((c->flags & NGF_HIDDEN) || c->mgr != NGI_MGR_GRID) continue;
            col = ngi_clampi(c->gd.col, 0, NGI_MAXGRID - 1); row = ngi_clampi(c->gd.row, 0, NGI_MAXGRID - 1);
            cs = ngi_clampi(c->gd.colspan, 1, NGI_MAXGRID - col); rs = ngi_clampi(c->gd.rowspan, 1, NGI_MAXGRID - row);
            ngi_req(c, c->gd.padx, c->gd.pady, 0, 0, &rw, &rh);
            if (col + cs > g->ncols) g->ncols = col + cs;
            if (row + rs > g->nrows) g->nrows = row + rs;
            if (pass == 0) {
                if (cs == 1 && rw > g->colw[col]) g->colw[col] = rw;
                if (rs == 1 && rh > g->rowh[row]) g->rowh[row] = rh;
            } else {
                if (cs > 1) { for (sum = 0, i = col; i < col + cs; i++) sum += g->colw[i]; if (sum < rw) g->colw[col + cs - 1] += rw - sum; }
                if (rs > 1) { for (sum = 0, i = row; i < row + rs; i++) sum += g->rowh[i]; if (sum < rh) g->rowh[row + rs - 1] += rh - sum; }
            }
        }
    }
}
static void ngi_grid_measure(ng_widget *w, int *ow, int *oh) {
    ngi_gridinfo g; int i, sw = 0, sh = 0;
    ngi_grid_calc(w, &g);
    for (i = 0; i < g.ncols; i++) sw += g.colw[i];
    for (i = 0; i < g.nrows; i++) sh += g.rowh[i];
    *ow = sw; *oh = sh;
}
static void ngi_distribute(int *sizes, int count, const int *weights, int extra) {
    int i, total = 0, given = 0, last = -1;
    if (extra <= 0) return;
    for (i = 0; i < count; i++) if (weights && weights[i] > 0) { total += weights[i]; last = i; }
    if (!total) return;
    for (i = 0; i < count; i++) if (weights[i] > 0) {
        int add = extra * weights[i] / total;
        sizes[i] += add; given += add;
    }
    if (last >= 0) sizes[last] += extra - given;
}
static void ngi_grid_layout(ng_widget *w) {
    ngi_gridinfo g; ng_widget *c; int i, sw = 0, sh = 0;
    int colx[NGI_MAXGRID + 1], rowy[NGI_MAXGRID + 1];
    int has = 0;
    for (c = w->first; c; c = c->next) if (c->mgr == NGI_MGR_GRID && !(c->flags & NGF_HIDDEN)) has = 1;
    if (!has) return;
    ngi_grid_calc(w, &g);
    for (i = 0; i < g.ncols; i++) sw += g.colw[i];
    for (i = 0; i < g.nrows; i++) sh += g.rowh[i];
    if (w->gweights) {
        ngi_distribute(g.colw, g.ncols, w->gweights, (w->w - w->ipad_l - w->ipad_r) - sw);
        ngi_distribute(g.rowh, g.nrows, w->gweights + NGI_MAXGRID, (w->h - w->ipad_t - w->ipad_b) - sh);
    }
    colx[0] = w->ipad_l; rowy[0] = w->ipad_t;
    for (i = 0; i < g.ncols; i++) colx[i + 1] = colx[i] + g.colw[i];
    for (i = 0; i < g.nrows; i++) rowy[i + 1] = rowy[i] + g.rowh[i];
    for (c = w->first; c; c = c->next) {
        int col, row, cs, rs, anchor = NG_CENTER, st;
        if ((c->flags & NGF_HIDDEN) || c->mgr != NGI_MGR_GRID) continue;
        col = ngi_clampi(c->gd.col, 0, NGI_MAXGRID - 1); row = ngi_clampi(c->gd.row, 0, NGI_MAXGRID - 1);
        cs = ngi_clampi(c->gd.colspan, 1, NGI_MAXGRID - col); rs = ngi_clampi(c->gd.rowspan, 1, NGI_MAXGRID - row);
        st = c->gd.sticky;
        if ((st & NG_STICKY_N) && !(st & NG_STICKY_S)) anchor = (st & NG_STICKY_W) && !(st & NG_STICKY_E) ? NG_NW : ((st & NG_STICKY_E) && !(st & NG_STICKY_W) ? NG_NE : NG_N);
        else if ((st & NG_STICKY_S) && !(st & NG_STICKY_N)) anchor = (st & NG_STICKY_W) && !(st & NG_STICKY_E) ? NG_SW : ((st & NG_STICKY_E) && !(st & NG_STICKY_W) ? NG_SE : NG_S);
        else if ((st & NG_STICKY_W) && !(st & NG_STICKY_E)) anchor = NG_W;
        else if ((st & NG_STICKY_E) && !(st & NG_STICKY_W)) anchor = NG_E;
        ngi_place_in_parcel(c, colx[col], rowy[row], colx[col + cs] - colx[col], rowy[row + rs] - rowy[row],
                            c->gd.padx, c->gd.pady, 0, 0, anchor,
                            (st & NG_STICKY_E) && (st & NG_STICKY_W), (st & NG_STICKY_N) && (st & NG_STICKY_S));
    }
}

static void ngi_place_measure(ng_widget *w, int *ow, int *oh) {
    ng_widget *c; int mw = 0, mh = 0;
    for (c = w->first; c; c = c->next) {
        int pw, ph;
        if ((c->flags & NGF_HIDDEN) || c->mgr != NGI_MGR_PLACE || c->pl.rel) continue;
        ngi_pref(c, &pw, &ph);
        if (c->pl.w > 0) pw = c->pl.w;
        if (c->pl.h > 0) ph = c->pl.h;
        if (c->pl.x + pw > mw) mw = c->pl.x + pw;
        if (c->pl.y + ph > mh) mh = c->pl.y + ph;
    }
    *ow = mw; *oh = mh;
}
static void ngi_place_layout(ng_widget *w) {
    ng_widget *c;
    for (c = w->first; c; c = c->next) {
        int pw, ph, W = w->w - w->ipad_l - w->ipad_r, H = w->h - w->ipad_t - w->ipad_b;
        if ((c->flags & NGF_HIDDEN) || c->mgr != NGI_MGR_PLACE) continue;
        ngi_pref(c, &pw, &ph);
        c->x = w->ipad_l + c->pl.x + (int)(c->pl.rx * (float)W);
        c->y = w->ipad_t + c->pl.y + (int)(c->pl.ry * (float)H);
        c->w = c->pl.w > 0 ? c->pl.w : (c->pl.rw > 0.f ? (int)(c->pl.rw * (float)W) : pw);
        c->h = c->pl.h > 0 ? c->pl.h : (c->pl.rh > 0.f ? (int)(c->pl.rh * (float)H) : ph);
    }
}

static void ngi_managers_measure(ng_widget *w, int *ow, int *oh) {
    int w1 = 0, h1 = 0, w2 = 0, h2 = 0, w3 = 0, h3 = 0;
    ngi_pack_measure(w, &w1, &h1);
    ngi_grid_measure(w, &w2, &h2);
    ngi_place_measure(w, &w3, &h3);
    *ow = ngi_maxi(w1, ngi_maxi(w2, w3)) + w->ipad_l + w->ipad_r;
    *oh = ngi_maxi(h1, ngi_maxi(h2, h3)) + w->ipad_t + w->ipad_b;
}
static void ngi_pref(ng_widget *w, int *pw, int *ph) {
    int cw = 0, ch = 0;
    if (w->cls->measure) w->cls->measure(w, w->app, &cw, &ch);
    else ngi_managers_measure(w, &cw, &ch);
    if (w->req_w > 0) cw = w->req_w;
    if (w->req_h > 0) ch = w->req_h;
    *pw = cw; *ph = ch;
}
static void ngi_layout_managers(ng_widget *w) {
    ngi_pack_layout(w);
    ngi_grid_layout(w);
    ngi_place_layout(w);
}
static void ngi_layout(ng_widget *w) {
    ng_widget *c;
    if (w->cls->layout) w->cls->layout(w, w->app); else ngi_layout_managers(w);
    for (c = w->first; c; c = c->next) if (!(c->flags & NGF_HIDDEN)) ngi_layout(c);
}

/* ------------------------------------------------------------------------ */
/*  Public geometry / property API                                           */
/* ------------------------------------------------------------------------ */

NGAPI void ng_pack(ng_widget *w, int side, int fill, int expand) {
    w->mgr = NGI_MGR_PACK; w->pk.side = side; w->pk.fill = fill; w->pk.expand = expand;
    ngi_dirty_layout(w->app);
}
NGAPI void ng_pad(ng_widget *w, int px, int py) {
    w->pk.padx = px; w->pk.pady = py; w->gd.padx = px; w->gd.pady = py;
    ngi_dirty_layout(w->app);
}
NGAPI void ng_ipad(ng_widget *w, int px, int py) { w->pk.ipadx = px; w->pk.ipady = py; ngi_dirty_layout(w->app); }
NGAPI void ng_anchor(ng_widget *w, int anchor) { w->pk.anchor = anchor; ngi_dirty_layout(w->app); }
NGAPI void ng_grid(ng_widget *w, int row, int col, int rowspan, int colspan, int sticky) {
    w->mgr = NGI_MGR_GRID; w->gd.row = row; w->gd.col = col;
    w->gd.rowspan = rowspan < 1 ? 1 : rowspan; w->gd.colspan = colspan < 1 ? 1 : colspan;
    w->gd.sticky = sticky;
    ngi_dirty_layout(w->app);
}
NGAPI void ng_grid_weight(ng_widget *c, int is_col, int index, int weight) {
    if (index < 0 || index >= NGI_MAXGRID) return;
    if (!c->gweights) { c->gweights = (int *)NG_MALLOC(sizeof(int) * NGI_MAXGRID * 2); memset(c->gweights, 0, sizeof(int) * NGI_MAXGRID * 2); }
    c->gweights[(is_col ? 0 : NGI_MAXGRID) + index] = weight;
    ngi_dirty_layout(c->app);
}
NGAPI void ng_place(ng_widget *w, int x, int y, int width, int height) {
    w->mgr = NGI_MGR_PLACE; w->pl.x = x; w->pl.y = y; w->pl.w = width; w->pl.h = height;
    w->pl.rx = w->pl.ry = w->pl.rw = w->pl.rh = 0.f; w->pl.rel = 0;
    ngi_dirty_layout(w->app);
}
NGAPI void ng_place_rel(ng_widget *w, float rx, float ry, float rw, float rh) {
    w->mgr = NGI_MGR_PLACE; w->pl.x = w->pl.y = w->pl.w = w->pl.h = 0;
    w->pl.rx = rx; w->pl.ry = ry; w->pl.rw = rw; w->pl.rh = rh; w->pl.rel = 1;
    ngi_dirty_layout(w->app);
}
NGAPI void ng_set_padding(ng_widget *c, int l, int t, int r, int b) {
    c->ipad_l = l; c->ipad_t = t; c->ipad_r = r; c->ipad_b = b; ngi_dirty_layout(c->app);
}
NGAPI void ng_set_size(ng_widget *w, int width, int height) { w->req_w = width; w->req_h = height; ngi_dirty_layout(w->app); }
NGAPI void ng_show(ng_widget *w) { w->flags &= ~NGF_HIDDEN; ngi_dirty_layout(w->app); }
NGAPI void ng_hide(ng_widget *w) { w->flags |= NGF_HIDDEN; ngi_dirty_layout(w->app); }
NGAPI int  ng_is_visible(const ng_widget *w) { return !(w->flags & NGF_HIDDEN); }
NGAPI void ng_enable(ng_widget *w, int en) { if (en) w->flags &= ~NGF_DISABLED; else w->flags |= NGF_DISABLED; ngi_dirty(w->app); }
NGAPI int  ng_is_enabled(const ng_widget *w) { return !(w->flags & NGF_DISABLED); }
NGAPI int  ng_has_focus(const ng_widget *w) { return (w->flags & NGF_FOCUS) != 0; }
NGAPI ng_rect ng_get_rect(const ng_widget *w) { ng_rect r; r.x = w->x; r.y = w->y; r.w = w->w; r.h = w->h; return r; }
NGAPI ng_rect ng_get_abs_rect(const ng_widget *w) { ng_rect r; ngi_abs_pos(w, &r.x, &r.y); r.w = w->w; r.h = w->h; return r; }
NGAPI int  ng_widget_type(const ng_widget *w) { return w->type; }
NGAPI ng_widget *ng_parent(const ng_widget *w) { return w->parent; }
NGAPI ng_widget *ng_first_child(const ng_widget *w) { return w->first; }
NGAPI ng_widget *ng_next_sibling(const ng_widget *w) { return w->next; }
NGAPI ng_app *ng_app_of(const ng_widget *w) { return w->app; }
NGAPI void ng_set_userdata(ng_widget *w, void *p) { w->user = p; }
NGAPI void *ng_get_userdata(const ng_widget *w) { return w->user; }
NGAPI void ng_set_font(ng_widget *w, int font) { w->font = ngi_clampi(font, 0, NG_FONT_COUNT - 1); ngi_dirty_layout(w->app); }
NGAPI void ng_set_fg(ng_widget *w, ng_color c) { w->fg = c; w->has_fg = 1; ngi_dirty(w->app); }
NGAPI void ng_set_bg(ng_widget *w, ng_color c) { w->bg = c; w->has_bg = 1; ngi_dirty(w->app); }
NGAPI void ng_set_icon(ng_widget *w, int icon) { w->icon = icon; ngi_dirty_layout(w->app); }
NGAPI void ng_set_align(ng_widget *w, int align) { w->align = align; ngi_dirty(w->app); }
NGAPI void ng_set_flat(ng_widget *w, int flat) { if (flat) w->flags |= NGF_FLAT; else w->flags &= ~NGF_FLAT; ngi_dirty(w->app); }
NGAPI void ng_tooltip(ng_widget *w, const char *text) { ngi_set_str(&w->tip, text); }
NGAPI void ng_command(ng_widget *w, ng_cb cb, void *ud) { w->cmd = cb; w->cmd_ud = ud; }
NGAPI void ng_on_change(ng_widget *w, ng_cb cb, void *ud) { w->chg = cb; w->chg_ud = ud; }
NGAPI void ng_on_event(ng_widget *w, ng_event_cb cb, void *ud) { w->hook = cb; w->hook_ud = ud; }
NGAPI void ng_context_menu(ng_widget *w, ng_widget *menu) { w->ctx_menu = menu; }

static void ngi_fire(ng_widget *w) { if (w->cmd) w->cmd(w, w->cmd_ud); }
static void ngi_fire_change(ng_widget *w) { if (w->chg) w->chg(w, w->chg_ud); }
static void ngi_fire_both(ng_widget *w) { ngi_fire_change(w); ngi_fire(w); }

static ng_color ngi_fgc(ng_widget *w) {
    ng_theme *t = &w->app->theme;
    if (w->flags & NGF_DISABLED) return t->fg_disabled;
    return w->has_fg ? w->fg : t->fg;
}

/* wake the render loop in `seconds` (used for caret blink etc.) */
static void ngi_wake(ng_app *a, double seconds) {
    double t = a->plat->time(a->plat) + seconds;
    if (a->wake_at <= 0 || t < a->wake_at) a->wake_at = t;
}

/* ------------------------------------------------------------------------ */
/*  Classes for the window root and the overlay                              */
/* ------------------------------------------------------------------------ */

static void ngi_window_draw(ng_widget *w, ng_app *a) {
    if (w->has_bg) ng_fill_rect(a, 0, 0, w->w, w->h, w->bg);
}
static const ng_class ngc_window = { "window", NGC_CONTAINER, ngi_window_draw, NULL, NULL, NULL, NULL };
static void ngi_frame_draw(ng_widget *w, ng_app *a) {
    if (w->has_bg) ng_fill_rect(a, 0, 0, w->w, w->h, w->bg);
}
static const ng_class ngc_frame = { "frame", NGC_CONTAINER, ngi_frame_draw, NULL, NULL, NULL, NULL };
static void ngi_noop_layout(ng_widget *w, ng_app *a) { (void)w; (void)a; }
static const ng_class ngc_overlay = { "overlay", NGC_CONTAINER, NULL, NULL, NULL, ngi_noop_layout, NULL };

NGAPI ng_widget *ng_frame(ng_widget *parent) { return ngi_alloc(parent->app, parent, NG_W_FRAME, &ngc_frame, 0); }

/* ------------------------------------------------------------------------ */
/*  Timers & accelerators                                                    */
/* ------------------------------------------------------------------------ */

static int ngi_add_timer(ng_app *a, int ms, int repeat, ng_app_cb cb, void *ud) {
    ngi_timer *t;
    NGI_GROW(a->timers, a->ntimers, a->ctimers, ngi_timer);
    t = &a->timers[a->ntimers++];
    t->id = ++a->next_timer; t->due = a->plat->time(a->plat) + (double)ms / 1000.0;
    t->interval = repeat ? (double)(ms < 1 ? 1 : ms) / 1000.0 : 0.0;
    t->cb = cb; t->ud = ud; t->dead = 0;
    return t->id;
}
NGAPI int ng_after(ng_app *a, int ms, ng_app_cb cb, void *ud) { return ngi_add_timer(a, ms, 0, cb, ud); }
NGAPI int ng_every(ng_app *a, int ms, ng_app_cb cb, void *ud) { return ngi_add_timer(a, ms, 1, cb, ud); }
NGAPI void ng_cancel_timer(ng_app *a, int id) {
    int i;
    for (i = 0; i < a->ntimers; i++) if (a->timers[i].id == id) a->timers[i].dead = 1;
}
static void ngi_run_timers(ng_app *a) {
    double now = a->plat->time(a->plat);
    int i;
    for (i = 0; i < a->ntimers; i++) {
        ngi_timer t = a->timers[i];
        if (t.dead || t.due > now) continue;
        if (t.interval > 0) { a->timers[i].due = now + t.interval; } else a->timers[i].dead = 1;
        a->dirty = 1;
        if (t.cb) t.cb(a, t.ud);
    }
    for (i = a->ntimers - 1; i >= 0; i--)
        if (a->timers[i].dead) { a->timers[i] = a->timers[--a->ntimers]; }
}
NGAPI void ng_accelerator(ng_app *a, int key, int mods, ng_app_cb cb, void *ud) {
    ngi_accel *ac;
    NGI_GROW(a->accels, a->naccels, a->caccels, ngi_accel);
    ac = &a->accels[a->naccels++];
    ac->key = key; ac->mods = mods; ac->cb = cb; ac->ud = ud;
}

/* ------------------------------------------------------------------------ */
/*  Event dispatch                                                           */
/* ------------------------------------------------------------------------ */

static int ngi_is_mouse_ev(int t) {
    return t == NG_EV_MOUSE_MOVE || t == NG_EV_MOUSE_DOWN || t == NG_EV_MOUSE_UP || t == NG_EV_WHEEL;
}
static int ngi_send(ng_widget *w, const ng_event *ev) {
    ng_event e = *ev;
    if (ngi_is_mouse_ev(e.type)) { int ax, ay; ngi_abs_pos(w, &ax, &ay); e.x -= ax; e.y -= ay; }
    if (w->flags & NGF_DISABLED) return (ngi_is_mouse_ev(e.type) || e.type == NG_EV_KEY_DOWN) ? 1 : 0;
    if (w->hook && w->hook(w, &e, w->hook_ud)) return 1;
    if (w->cls->event) return w->cls->event(w, w->app, &e);
    return 0;
}
static ng_widget *ngi_bubble(ng_widget *w, const ng_event *ev) {
    for (; w; w = w->parent) if (ngi_send(w, ev)) return w;
    return NULL;
}
static ng_widget *ngi_hit_in(ng_widget *w, int x, int y) {
    ng_widget *c;
    for (c = w->last; c; c = c->prev) {
        if (c->flags & NGF_HIDDEN) continue;
        if (ngi_inside(x, y, c->x, c->y, c->w, c->h)) return ngi_hit_in(c, x - c->x, y - c->y);
    }
    return w;
}
static ng_widget *ngi_pick(ng_app *a, int x, int y) {
    ng_widget *c;
    for (c = a->overlay->last; c; c = c->prev) {
        if (c->flags & NGF_HIDDEN) continue;
        if (ngi_inside(x, y, c->x, c->y, c->w, c->h)) return ngi_hit_in(c, x - c->x, y - c->y);
    }
    if (a->menu_count > 0 || a->modal_count > 0) return a->overlay;
    return ngi_hit_in(a->root, x, y);
}
static ng_widget *ngi_find_ancestor_type(ng_widget *w, int type) {
    for (; w; w = w->parent) if (w->type == type) return w;
    return NULL;
}

static void ngi_set_focus(ng_app *a, ng_widget *w) {
    ng_widget *old = a->focus;
    ng_event e;
    if (old == w) return;
    memset(&e, 0, sizeof(e));
    a->focus = w;
    if (old) { old->flags &= ~NGF_FOCUS; e.type = NG_EV_FOCUS_OUT; ngi_send(old, &e); }
    if (w) { w->flags |= NGF_FOCUS; e.type = NG_EV_FOCUS_IN; ngi_send(w, &e); }
    ngi_dirty(a);
}
NGAPI void ng_focus(ng_widget *w) { if (w->cls->flags & NGC_FOCUSABLE) ngi_set_focus(w->app, w); }

static void ngi_collect_focus(ng_widget *w, ng_widget **arr, int *n, int cap) {
    ng_widget *c;
    for (c = w->first; c; c = c->next) {
        if (c->flags & NGF_HIDDEN) continue;
        if ((c->cls->flags & NGC_FOCUSABLE) && !(c->flags & NGF_DISABLED) && *n < cap) arr[(*n)++] = c;
        ngi_collect_focus(c, arr, n, cap);
    }
}
static void ngi_focus_move(ng_app *a, int dir) {
    ng_widget *arr[256]; int n = 0, i, cur = -1;
    ng_widget *top = ngi_top_dialog(a);
    ngi_collect_focus(top ? top : a->root, arr, &n, 256);
    if (!n) return;
    for (i = 0; i < n; i++) if (arr[i] == a->focus) cur = i;
    cur = cur < 0 ? (dir > 0 ? 0 : n - 1) : (cur + dir + n) % n;
    ngi_set_focus(a, arr[cur]);
}

static void ngi_update_hover(ng_app *a, ng_widget *hit) {
    ng_widget *t;
    if (hit == a->hover) return;
    for (t = a->hover; t; t = t->parent) t->flags &= ~NGF_HOVER;
    for (t = hit; t; t = t->parent) t->flags |= NGF_HOVER;
    a->hover = hit;
    a->tip_w = NULL;
    for (t = hit; t; t = t->parent) if (t->tip) { a->tip_w = t; break; }
    a->tip_since = a->plat->time(a->plat);
    ngi_dirty(a);
}

static void ngi_dispatch(ng_app *a, const ng_event *ev0) {
    ng_event ev = *ev0;
    ng_widget *hit, *t;
    double now = a->plat->time(a->plat);
    switch (ev.type) {
    case NG_EV_RESIZE:
        a->win_w = ev.w; a->win_h = ev.h;
        a->root->w = ev.w; a->root->h = ev.h;
        ngi_dirty_layout(a);
        break;
    case NG_EV_CLOSE:
        a->quit = 1;
        break;
    case NG_EV_MOUSE_MOVE:
        a->mx = ev.x; a->my = ev.y;
        hit = ngi_pick(a, ev.x, ev.y);
        a->cursor_req = NG_CURSOR_ARROW;
        for (t = hit; t; t = t->parent) if (t->cursor) { a->cursor_req = t->cursor; break; }
        ngi_update_hover(a, hit);
        a->tip_since = now; a->tip_x = ev.x; a->tip_y = ev.y;
        if (a->capture) ngi_send(a->capture, &ev);
        else if (hit == a->overlay && a->menu_count > 0 && a->modal_count == 0) {
            ng_widget *bar = ngi_find_ancestor_type(ngi_hit_in(a->root, ev.x, ev.y), NG_W_MENUBAR);
            if (bar) ngi_send(bar, &ev);
        } else if (hit) ngi_bubble(hit, &ev);
        if (a->cursor_req != a->cursor) {
            a->cursor = a->cursor_req;
            if (a->plat->set_cursor) a->plat->set_cursor(a->plat, a->cursor);
        }
        ngi_dirty(a);
        break;
    case NG_EV_MOUSE_DOWN: {
        ng_widget *handler;
        a->mx = ev.x; a->my = ev.y;
        if (ev.button == a->click_btn && now - a->click_t < 0.4 && abs(ev.x - a->click_x) < 5 && abs(ev.y - a->click_y) < 5) a->click_count++;
        else a->click_count = 1;
        a->click_btn = ev.button; a->click_t = now; a->click_x = ev.x; a->click_y = ev.y;
        ev.clicks = a->click_count;
        a->tip_w = NULL;
        hit = ngi_pick(a, ev.x, ev.y);
        if (hit == a->overlay) {
            if (a->menu_count > 0) ngi_close_menus(a);
            ngi_dirty(a);
            break;
        }
        if (a->menu_count > 0 && !ngi_find_ancestor_type(hit, NG_W_MENU)) ngi_close_menus(a);
        if (ev.button == NG_MOUSE_RIGHT) {
            for (t = hit; t; t = t->parent)
                if (t->ctx_menu && !(t->flags & NGF_DISABLED)) { ngi_menu_popup_at(t->ctx_menu, ev.x, ev.y); ngi_dirty(a); return; }
        }
        for (t = hit; t && !((t->cls->flags & NGC_FOCUSABLE) && !(t->flags & NGF_DISABLED)); t = t->parent) {}
        ngi_set_focus(a, t);
        /* clicking a floating dialog raises it */
        { ng_widget *d = ngi_find_ancestor_type(hit, NG_W_DIALOG);
          if (d && d->parent == a->overlay && d != a->overlay->last) { ngi_detach(d); ngi_attach(a->overlay, d); } }
        handler = ngi_bubble(hit, &ev);
        if (handler && handler->type != NG_W_MENU) a->capture = handler;
        ngi_dirty(a);
        break; }
    case NG_EV_MOUSE_UP:
        a->mx = ev.x; a->my = ev.y;
        if (a->capture) {
            ng_widget *c = a->capture;
            a->capture = NULL;
            ngi_send(c, &ev);
        } else {
            hit = ngi_pick(a, ev.x, ev.y);
            if (hit && hit != a->overlay) ngi_bubble(hit, &ev);
        }
        ngi_dirty(a);
        break;
    case NG_EV_WHEEL:
        hit = ngi_pick(a, a->mx, a->my);
        if (hit && hit != a->overlay) { ev.x = a->mx; ev.y = a->my; ngi_bubble(hit, &ev); }
        ngi_dirty(a);
        break;
    case NG_EV_KEY_DOWN: {
        int i; ng_widget *m, *handled = NULL;
        for (i = 0; i < a->naccels; i++)
            if (a->accels[i].key == ev.key && a->accels[i].mods == (ev.mods & (NG_MOD_CTRL | NG_MOD_ALT | NG_MOD_SHIFT))) {
                if (a->accels[i].cb) a->accels[i].cb(a, a->accels[i].ud);
                ngi_dirty(a);
                return;
            }
        m = ngi_top_menu(a);
        if (m) { ngi_send(m, &ev); ngi_dirty(a); return; }
        if (a->focus) handled = ngi_bubble(a->focus, &ev);
        else { ng_widget *d = ngi_top_dialog(a); if (d) handled = ngi_bubble(d, &ev); }
        if (!handled && ev.key == NG_KEY_TAB) ngi_focus_move(a, (ev.mods & NG_MOD_SHIFT) ? -1 : 1);
        a->tip_w = NULL;
        ngi_dirty(a);
        break; }
    case NG_EV_KEY_UP:
        if (a->focus) ngi_bubble(a->focus, &ev);
        break;
    case NG_EV_CHAR:
        if (a->focus && !ngi_top_menu(a)) { ngi_bubble(a->focus, &ev); ngi_dirty(a); }
        break;
    default: break;
    }
}
NGAPI void ng_push_event(ng_app *a, const ng_event *ev) { ngi_dispatch(a, ev); }

/* ------------------------------------------------------------------------ */
/*  Rendering                                                                */
/* ------------------------------------------------------------------------ */

static void ngi_draw_widget(ng_app *a, ng_widget *w) {
    ng_widget *c; int sx = a->ox, sy = a->oy;
    if (w->flags & NGF_HIDDEN) return;
    a->ox += w->x; a->oy += w->y;
    ng_push_clip(a, 0, 0, w->w, w->h);
    if (!ngi_clip_empty(a)) {
        if (w->cls->draw) w->cls->draw(w, a);
        for (c = w->first; c; c = c->next) ngi_draw_widget(a, c);
    }
    ng_pop_clip(a);
    a->ox = sx; a->oy = sy;
}

static void ngi_draw_tooltip(ng_app *a) {
    double now = a->plat->time(a->plat);
    ng_widget *w = a->tip_w;
    int tw, th, x, y;
    if (!w || !w->tip || a->capture || a->menu_count > 0) return;
    if (now - a->tip_since < 0.5) { a->animating = 1; return; }
    tw = ng_text_width(a, w->tip, NG_FONT_NORMAL) + 14;
    th = a->fh[NG_FONT_NORMAL] + 10;
    x = a->tip_x + 12; y = a->tip_y + 20;
    if (x + tw > a->win_w - 4) x = a->win_w - tw - 4;
    if (y + th > a->win_h - 4) y = a->tip_y - th - 6;
    if (x < 2) x = 2;
    a->ox = a->oy = 0;
    ng_draw_shadow(a, x, y, tw, th, 4);
    ng_fill_round_rect(a, x, y, tw, th, 4, a->theme.tooltip_bg);
    ng_draw_text(a, x + 7, y + 5, w->tip, a->theme.tooltip_fg, NG_FONT_NORMAL);
}
static void ngi_draw_toasts(ng_app *a) {
    int i, y = a->win_h - 20;
    double now = a->plat->time(a->plat);
    for (i = a->ntoasts - 1; i >= 0; i--) {
        if (a->toasts[i].until < now) { a->toasts[i] = a->toasts[--a->ntoasts]; continue; }
    }
    for (i = 0; i < a->ntoasts; i++) {
        int tw = ng_text_width(a, a->toasts[i].text, NG_FONT_NORMAL) + 32, th = a->fh[NG_FONT_NORMAL] + 18;
        int x = (a->win_w - tw) / 2;
        y -= th + 8;
        ng_draw_shadow(a, x, y, tw, th, 5);
        ng_fill_round_rect(a, x, y, tw, th, a->theme.radius + 2, a->theme.tooltip_bg);
        ng_fill_rect(a, x + 6, y + 6, 3, th - 12, a->theme.accent);
        ng_draw_text(a, x + 16, y + 9, a->toasts[i].text, a->theme.tooltip_fg, NG_FONT_NORMAL);
        a->animating = 1;
    }
}
NGAPI void ng_toast(ng_app *a, const char *text, int ms) {
    ngi_toast *t;
    if (a->ntoasts >= 4) { memmove(&a->toasts[0], &a->toasts[1], sizeof(ngi_toast) * 3); a->ntoasts = 3; }
    t = &a->toasts[a->ntoasts++];
    strncpy(t->text, text ? text : "", sizeof(t->text) - 1); t->text[sizeof(t->text) - 1] = 0;
    t->until = a->plat->time(a->plat) + (double)ms / 1000.0;
    ngi_dirty(a);
}

NGAPI void ng_render(ng_app *a) {
    ng_widget *c;
    if (a->need_layout) {
        a->need_layout = 0;
        a->root->x = a->root->y = 0; a->root->w = a->win_w; a->root->h = a->win_h;
        ngi_layout(a->root);
        ngi_layout(a->overlay);
    }
    a->dirty = 0;
    a->in_draw = 1;
    a->ox = a->oy = 0; a->nclip = 0; a->clip_over = 0;
    a->plat->begin_frame(a->plat, a->win_w, a->win_h, a->theme.bg);
    ngi_draw_widget(a, a->root);
    a->ox = a->oy = 0;
    for (c = a->overlay->first; c; c = c->next) {
        if (c->type == NG_W_DIALOG && (c->flags & NGF_CHECKED) && !(c->flags & NGF_HIDDEN)) {
            a->plat->clear_clip(a->plat);
            ng_fill_rect(a, 0, 0, a->win_w, a->win_h, ng_rgba(10, 14, 25, 110));
        }
        a->ox = a->oy = 0;
        if ((c->type == NG_W_DIALOG || c->type == NG_W_MENU) && !(c->flags & NGF_HIDDEN)) {
            a->plat->clear_clip(a->plat);
            ng_draw_shadow(a, c->x, c->y, c->w, c->h, c->type == NG_W_MENU ? 5 : 8);
        }
        ngi_draw_widget(a, c);
    }
    a->ox = a->oy = 0; a->nclip = 0; a->clip_over = 0;
    a->plat->clear_clip(a->plat);
    ngi_draw_tooltip(a);
    ngi_draw_toasts(a);
    a->plat->end_frame(a->plat);
    a->in_draw = 0;
}

NGAPI int ng_step(ng_app *a, int wait_ms) {
    double now;
    if (a->quit) return 0;
    if (a->dirty || a->need_layout) wait_ms = 0;
    else if (a->animating && wait_ms > 8) wait_ms = 8;
    a->plat->poll(a->plat, a, wait_ms);
    ngi_run_timers(a);
    ngi_flush_dead(a);
    now = a->plat->time(a->plat);
    if (a->wake_at > 0 && now >= a->wake_at) { a->dirty = 1; a->wake_at = 0; }
    if (a->animating) { a->animating = 0; a->dirty = 1; }
    if (a->dirty || a->need_layout) ng_render(a);
    return !a->quit;
}
NGAPI void ng_mainloop(ng_app *a) { while (ng_step(a, 16)) {} }
NGAPI void ng_quit(ng_app *a) { a->quit = 1; }
NGAPI void ng_invalidate(ng_app *a) { if (a->in_draw) a->animating = 1; else a->dirty = 1; }
NGAPI void ng_relayout(ng_app *a) { ngi_dirty_layout(a); }
NGAPI double ng_time(ng_app *a) { return a->plat->time(a->plat); }
NGAPI ng_platform *ng_get_platform(ng_app *a) { return a->plat; }
NGAPI void ng_get_window_size(ng_app *a, int *w, int *h) { if (w) { *w = a->win_w; } if (h) *h = a->win_h; }
NGAPI ng_widget *ng_root(ng_app *a) { return a->root; }
NGAPI void ng_set_title(ng_app *a, const char *t) { if (a->plat->set_title) a->plat->set_title(a->plat, t); }
NGAPI void ng_set_theme(ng_app *a, const ng_theme *t) { a->theme = *t; ngi_dirty_layout(a); }
NGAPI const ng_theme *ng_get_theme(ng_app *a) { return &a->theme; }

static char *ngi_clip_fallback = NULL;
NGAPI void ng_clipboard_set(ng_app *a, const char *text) {
    if (a->plat->clipboard_set) a->plat->clipboard_set(a->plat, text);
    else ngi_set_str(&ngi_clip_fallback, text);
}
NGAPI const char *ng_clipboard_get(ng_app *a) {
    if (a->plat->clipboard_get) return a->plat->clipboard_get(a->plat);
    return ngi_clip_fallback ? ngi_clip_fallback : "";
}

static int ngi_is_builtin_platform(ng_platform *p);

NGAPI ng_app *ng_create(ng_platform *plat, const char *title, int w, int h) {
    ng_app *a; int i;
    a = (ng_app *)NG_MALLOC(sizeof(ng_app));
    if (!a) return NULL;
    memset(a, 0, sizeof(*a));
    if (!plat) plat = ng_platform_default();
    if (!plat) { NG_FREE(a); return NULL; }
    a->plat = plat;
    a->own_plat = ngi_is_builtin_platform(plat);
    if (!plat->init(plat, title ? title : "nanoGUI", w, h)) {
        if (a->own_plat) ng_platform_free(plat);
        NG_FREE(a);
        return NULL;
    }
    a->win_w = w; a->win_h = h;
    if (plat->get_size) plat->get_size(plat, &a->win_w, &a->win_h);
    a->theme = ng_theme_light();
    for (i = 0; i < NG_FONT_COUNT; i++) {
        int tw = 0, th = 8;
        plat->text_size(plat, "Ag", 2, i, &tw, &th);
        a->fh[i] = th;
    }
    a->root = ngi_alloc(a, NULL, NG_W_WINDOW, &ngc_window, 0);
    a->overlay = ngi_alloc(a, NULL, NG_W_OVERLAY, &ngc_overlay, 0);
    a->root->w = a->win_w; a->root->h = a->win_h;
    a->overlay->w = a->win_w; a->overlay->h = a->win_h;
    a->need_layout = 1; a->dirty = 1;
    a->click_btn = -1;
    return a;
}

NGAPI void ng_destroy(ng_app *a) {
    if (!a) return;
    a->ndead = 0;
    while (a->overlay->first) {
        ng_widget *c = a->overlay->first;
        ngi_detach(c);
        ngi_free_tree(c);
    }
    while (a->norph > 0) ngi_free_tree(a->orphans[a->norph - 1]);
    ngi_free_tree(a->root);
    ngi_free_tree(a->overlay);
    if (a->timers) NG_FREE(a->timers);
    if (a->accels) NG_FREE(a->accels);
    if (a->dead) NG_FREE(a->dead);
    if (a->orphans) NG_FREE(a->orphans);
    if (a->plat->shutdown) a->plat->shutdown(a->plat);
    if (a->own_plat) ng_platform_free(a->plat);
    NG_FREE(a);
}

/* ------------------------------------------------------------------------ */
/*  Shared widget helpers                                                    */
/* ------------------------------------------------------------------------ */

static int ngi_row_h(ng_app *a) { return a->fh[NG_FONT_NORMAL] + 14; }
static int ngi_icon_size(ng_app *a) { return ngi_maxi(14, a->fh[NG_FONT_NORMAL] + 4); }

static void ngi_draw_focus_ring(ng_app *a, int x, int y, int w, int h, int r) {
    ng_draw_round_rect(a, x, y, w, h, r, ng_color_alpha(a->theme.accent, 220));
}

/* line breaking for multi-line / wrapped labels */
static int ngi_line_break(ng_app *a, const char *s, int font, int maxw, int *outlen) {
    int i = 0, lastsp = -1;
    while (s[i] && s[i] != '\n') {
        if (maxw > 0 && i > 0 && ngi_tw_n(a, s, i + 1, font) > maxw) {
            if (lastsp > 0) { *outlen = lastsp; return lastsp + 1; }
            *outlen = i; return i;
        }
        if (s[i] == ' ') lastsp = i;
        i++;
    }
    *outlen = i;
    return s[i] == '\n' ? i + 1 : i;
}
static void ngi_text_block_size(ng_app *a, const char *s, int font, int maxw, int *ow, int *oh) {
    int w = 0, lines = 0;
    const char *p = s ? s : "";
    while (*p) {
        int len, used = ngi_line_break(a, p, font, maxw, &len);
        int lw = ngi_tw_n(a, p, len, font);
        if (lw > w) w = lw;
        lines++;
        if (used <= 0) break;
        p += used;
    }
    if (!lines) lines = 1;
    *ow = w; *oh = lines * (a->fh[font] + 2) - 2;
}
static void ngi_draw_text_block(ng_app *a, const char *s, int x, int y, int bw, int font, int maxw, int align, ng_color c) {
    const char *p = s ? s : "";
    while (*p) {
        int len, used = ngi_line_break(a, p, font, maxw, &len);
        int lw = ngi_tw_n(a, p, len, font);
        int dx = align == NG_ALIGN_CENTER ? (bw - lw) / 2 : (align == NG_ALIGN_RIGHT ? bw - lw : 0);
        ng_draw_text_n(a, x + dx, y, p, len, c, font);
        y += a->fh[font] + 2;
        if (used <= 0) break;
        p += used;
    }
}

/* ------------------------------------------------------------------------ */
/*  Label                                                                    */
/* ------------------------------------------------------------------------ */

typedef struct { int wrap; } ngi_label_t;

static void ngi_label_measure(ng_widget *w, ng_app *a, int *pw, int *ph) {
    ngi_label_t *d = (ngi_label_t *)w->data;
    int tw, th, isz = w->icon ? ngi_icon_size(a) : 0;
    ngi_text_block_size(a, w->text, w->font, d->wrap, &tw, &th);
    *pw = tw + (isz ? isz + 6 : 0);
    *ph = ngi_maxi(th, isz) + 4;
}
static void ngi_label_draw(ng_widget *w, ng_app *a) {
    ngi_label_t *d = (ngi_label_t *)w->data;
    int tw, th, isz = w->icon ? ngi_icon_size(a) : 0, x0, y0;
    ng_color c = ngi_fgc(w);
    if (w->has_bg) ng_fill_rect(a, 0, 0, w->w, w->h, w->bg);
    ngi_text_block_size(a, w->text, w->font, d->wrap, &tw, &th);
    x0 = w->align == NG_ALIGN_CENTER ? (w->w - tw - (isz ? isz + 6 : 0)) / 2 : (w->align == NG_ALIGN_RIGHT ? w->w - tw - (isz ? isz + 6 : 0) : 0);
    y0 = (w->h - ngi_maxi(th, isz)) / 2;
    if (isz) { ng_draw_icon(a, w->icon, x0, y0, isz, c); x0 += isz + 6; }
    ngi_draw_text_block(a, w->text, x0, y0, tw, w->font, d->wrap, w->align == NG_ALIGN_LEFT ? NG_ALIGN_LEFT : w->align, c);
}
static const ng_class ngc_label = { "label", 0, ngi_label_draw, NULL, ngi_label_measure, NULL, NULL };

NGAPI ng_widget *ng_label(ng_widget *parent, const char *text) {
    ng_widget *w = ngi_alloc(parent->app, parent, NG_W_LABEL, &ngc_label, sizeof(ngi_label_t));
    ngi_set_str(&w->text, text ? text : "");
    return w;
}
NGAPI void ng_label_set_wrap(ng_widget *w, int px) {
    if (w->type == NG_W_LABEL) { ((ngi_label_t *)w->data)->wrap = px; ngi_dirty_layout(w->app); }
}

/* ------------------------------------------------------------------------ */
/*  Button                                                                   */
/* ------------------------------------------------------------------------ */

static int ngi_activate_key(const ng_event *ev) {
    return ev->type == NG_EV_KEY_DOWN && (ev->key == NG_KEY_SPACE || ev->key == NG_KEY_ENTER);
}

static void ngi_button_measure(ng_widget *w, ng_app *a, int *pw, int *ph) {
    int tw = 0, th, isz = w->icon ? ngi_icon_size(a) : 0;
    if (w->text && *w->text) ngi_text_block_size(a, w->text, w->font, 0, &tw, &th);
    *pw = tw + (isz && tw ? isz + 6 : isz) + ((w->flags & NGF_FLAT) && !(w->text && *w->text) ? 12 : 26);
    *ph = ngi_row_h(a) + ((w->flags & NGF_FLAT) ? 2 : 0);
}
static void ngi_button_draw(ng_widget *w, ng_app *a) {
    ng_theme *t = &a->theme;
    ng_color fill, border, tc;
    int pressed = (w->flags & NGF_PRESSED) && (w->flags & NGF_HOVER);
    int hover = (w->flags & NGF_HOVER) != 0;
    int tw = 0, th = a->fh[w->font], isz = w->icon ? ngi_icon_size(a) : 0, x0, y0, has_text = w->text && *w->text;
    if (has_text) ngi_text_block_size(a, w->text, w->font, 0, &tw, &th);
    if (w->has_bg) {
        fill = pressed ? ngi_darken(w->bg, .2f) : (hover ? ngi_lighten(w->bg, .12f) : w->bg);
        border = ngi_darken(w->bg, .25f);
        tc = w->has_fg ? w->fg : t->accent_fg;
    } else if (w->flags & NGF_FLAT) {
        fill = pressed ? t->pressed : (hover ? t->hover : ng_color_alpha(t->panel, 0));
        border = ng_color_alpha(t->border, 0);
        tc = ngi_fgc(w);
    } else {
        fill = pressed ? t->pressed : (hover ? t->hover : t->panel);
        border = hover ? t->fg_disabled : t->border;
        tc = ngi_fgc(w);
    }
    if (w->flags & NGF_DISABLED) { fill = ng_color_mix(fill, t->bg, .5f); tc = t->fg_disabled; }
    if (t->radius == 0 && !(w->flags & NGF_FLAT) && !w->has_bg) {
        /* classic bevel */
        ng_fill_rect(a, 0, 0, w->w, w->h, fill);
        ng_draw_rect(a, 0, 0, w->w, w->h, ng_hex(0x000000));
        if (!pressed) { ng_fill_rect(a, 1, 1, w->w - 2, 1, t->border_light); ng_fill_rect(a, 1, 1, 1, w->h - 2, t->border_light);
                        ng_fill_rect(a, 1, w->h - 2, w->w - 2, 1, t->fg_disabled); ng_fill_rect(a, w->w - 2, 1, 1, w->h - 2, t->fg_disabled); }
        else { ng_draw_rect(a, 1, 1, w->w - 2, w->h - 2, t->fg_disabled); }
    } else {
        ng_fill_round_rect(a, 0, 0, w->w, w->h, t->radius, fill);
        if (border.a) ng_draw_round_rect(a, 0, 0, w->w, w->h, t->radius, border);
    }
    x0 = (w->w - tw - (isz && has_text ? isz + 6 : isz)) / 2 + (pressed ? 1 : 0);
    y0 = (w->h - ngi_maxi(th, isz)) / 2 + (pressed ? 1 : 0);
    if (isz) { ng_draw_icon(a, w->icon, x0, y0 + (ngi_maxi(th, isz) - isz) / 2, isz, tc); x0 += isz + (has_text ? 6 : 0); }
    if (has_text) ngi_draw_text_block(a, w->text, x0, y0 + (ngi_maxi(th, isz) - th) / 2, tw, w->font, 0, NG_ALIGN_LEFT, tc);
    if (w->flags & NGF_FOCUS) {
        if (t->radius == 0) ng_draw_rect(a, 3, 3, w->w - 6, w->h - 6, ng_color_alpha(t->fg, 140));
        else ngi_draw_focus_ring(a, -0, 0, w->w, w->h, t->radius);
    }
}
static int ngi_button_event(ng_widget *w, ng_app *a, const ng_event *ev) {
    (void)a;
    if (ev->type == NG_EV_MOUSE_DOWN && ev->button == NG_MOUSE_LEFT) { w->flags |= NGF_PRESSED; ngi_dirty(a); return 1; }
    if (ev->type == NG_EV_MOUSE_UP && (w->flags & NGF_PRESSED)) {
        w->flags &= ~NGF_PRESSED;
        if (ngi_inside(ev->x, ev->y, 0, 0, w->w, w->h)) ngi_fire(w);
        return 1;
    }
    if (ngi_activate_key(ev)) { ngi_fire(w); return 1; }
    return 0;
}
static const ng_class ngc_button = { "button", NGC_FOCUSABLE, ngi_button_draw, ngi_button_event, ngi_button_measure, NULL, NULL };

NGAPI ng_widget *ng_button(ng_widget *parent, const char *text) {
    ng_widget *w = ngi_alloc(parent->app, parent, NG_W_BUTTON, &ngc_button, 0);
    ngi_set_str(&w->text, text ? text : "");
    return w;
}

/* ------------------------------------------------------------------------ */
/*  Checkbutton / Radiobutton / Switch                                       */
/* ------------------------------------------------------------------------ */

typedef struct { int *var; int value; } ngi_toggle_t;

static int ngi_toggle_checked(ng_widget *w) {
    ngi_toggle_t *d = (ngi_toggle_t *)w->data;
    if (w->type == NG_W_RADIOBUTTON) return d->var && *d->var == d->value;
    if (d->var) { if (*d->var) w->flags |= NGF_CHECKED; else w->flags &= ~NGF_CHECKED; }
    return (w->flags & NGF_CHECKED) != 0;
}
static void ngi_toggle_measure(ng_widget *w, ng_app *a, int *pw, int *ph) {
    int tw, th;
    ngi_text_block_size(a, w->text, w->font, 0, &tw, &th);
    *pw = tw + (w->type == NG_W_SWITCH ? 44 : 24);
    *ph = ngi_maxi(th, 16) + 6;
}
static void ngi_toggle_draw(ng_widget *w, ng_app *a) {
    ng_theme *t = &a->theme;
    int on = ngi_toggle_checked(w), cy = w->h / 2, th = a->fh[w->font];
    int hover = (w->flags & NGF_HOVER) != 0, dis = (w->flags & NGF_DISABLED) != 0;
    ng_color tc = ngi_fgc(w);
    if (w->type == NG_W_CHECKBUTTON) {
        int bx = 0, by = cy - 7;
        ng_fill_round_rect(a, bx, by, 15, 15, ngi_mini(3, t->radius), on ? (dis ? t->fg_disabled : t->accent) : (hover ? t->hover : t->input_bg));
        ng_draw_round_rect(a, bx, by, 15, 15, ngi_mini(3, t->radius), on ? (dis ? t->fg_disabled : t->accent) : (dis ? t->border_light : t->border));
        if (on) { ng_draw_line(a, bx + 3, by + 7, bx + 6, by + 10, t->accent_fg); ng_draw_line(a, bx + 3, by + 8, bx + 6, by + 11, t->accent_fg);
                  ng_draw_line(a, bx + 6, by + 10, bx + 12, by + 4, t->accent_fg); ng_draw_line(a, bx + 6, by + 11, bx + 12, by + 5, t->accent_fg); }
        ng_draw_text(a, 23, cy - th / 2, w->text, tc, w->font);
        if (w->flags & NGF_FOCUS) ng_draw_rect(a, 21, cy - th / 2 - 2, ng_text_width(a, w->text, w->font) + 4, th + 4, ng_color_alpha(t->fg_dim, 140));
    } else if (w->type == NG_W_RADIOBUTTON) {
        ng_fill_circle(a, 7, cy, 7, hover ? t->hover : t->input_bg);
        ng_draw_circle(a, 7, cy, 7, on ? (dis ? t->fg_disabled : t->accent) : (dis ? t->border_light : t->border));
        if (on) ng_fill_circle(a, 7, cy, 3, dis ? t->fg_disabled : t->accent);
        ng_draw_text(a, 23, cy - th / 2, w->text, tc, w->font);
        if (w->flags & NGF_FOCUS) ng_draw_rect(a, 21, cy - th / 2 - 2, ng_text_width(a, w->text, w->font) + 4, th + 4, ng_color_alpha(t->fg_dim, 140));
    } else { /* switch */
        ng_color track = on ? (dis ? t->fg_disabled : t->accent) : (hover ? t->fg_disabled : t->border);
        ng_fill_round_rect(a, 0, cy - 8, 32, 16, 8, track);
        ng_fill_circle(a, on ? 24 : 8, cy, 6, ng_rgb(255, 255, 255));
        ng_draw_text(a, 40, cy - th / 2, w->text, tc, w->font);
    }
}
static void ngi_toggle_activate(ng_widget *w) {
    ngi_toggle_t *d = (ngi_toggle_t *)w->data;
    if (w->type == NG_W_RADIOBUTTON) { if (d->var) *d->var = d->value; }
    else {
        w->flags ^= NGF_CHECKED;
        if (d->var) *d->var = (w->flags & NGF_CHECKED) ? 1 : 0;
    }
    ngi_dirty(w->app);
    ngi_fire_both(w);
}
static int ngi_toggle_event(ng_widget *w, ng_app *a, const ng_event *ev) {
    if (ev->type == NG_EV_MOUSE_DOWN && ev->button == NG_MOUSE_LEFT) { w->flags |= NGF_PRESSED; return 1; }
    if (ev->type == NG_EV_MOUSE_UP && (w->flags & NGF_PRESSED)) {
        w->flags &= ~NGF_PRESSED;
        if (ngi_inside(ev->x, ev->y, 0, 0, w->w, w->h)) ngi_toggle_activate(w);
        ngi_dirty(a);
        return 1;
    }
    if (ev->type == NG_EV_KEY_DOWN && ev->key == NG_KEY_SPACE) { ngi_toggle_activate(w); return 1; }
    return 0;
}
static const ng_class ngc_toggle = { "toggle", NGC_FOCUSABLE, ngi_toggle_draw, ngi_toggle_event, ngi_toggle_measure, NULL, NULL };

static ng_widget *ngi_make_toggle(ng_widget *parent, int type, const char *text) {
    ng_widget *w = ngi_alloc(parent->app, parent, type, &ngc_toggle, sizeof(ngi_toggle_t));
    ngi_set_str(&w->text, text ? text : "");
    return w;
}
NGAPI ng_widget *ng_checkbutton(ng_widget *parent, const char *text) { return ngi_make_toggle(parent, NG_W_CHECKBUTTON, text); }
NGAPI ng_widget *ng_switch(ng_widget *parent, const char *text) { return ngi_make_toggle(parent, NG_W_SWITCH, text); }
NGAPI ng_widget *ng_radiobutton(ng_widget *parent, const char *text, int *var, int value) {
    ng_widget *w = ngi_make_toggle(parent, NG_W_RADIOBUTTON, text);
    ((ngi_toggle_t *)w->data)->var = var; ((ngi_toggle_t *)w->data)->value = value;
    return w;
}
NGAPI void ng_check_bind(ng_widget *w, int *var) {
    if (w->type == NG_W_CHECKBUTTON || w->type == NG_W_SWITCH) { ((ngi_toggle_t *)w->data)->var = var; ngi_dirty(w->app); }
}

/* ------------------------------------------------------------------------ */
/*  Link                                                                     */
/* ------------------------------------------------------------------------ */

static void ngi_link_measure(ng_widget *w, ng_app *a, int *pw, int *ph) {
    int tw, th; ngi_text_block_size(a, w->text, w->font, 0, &tw, &th);
    *pw = tw + 2; *ph = th + 6;
}
static void ngi_link_draw(ng_widget *w, ng_app *a) {
    ng_color c = (w->flags & NGF_DISABLED) ? a->theme.fg_disabled : ((w->flags & NGF_HOVER) ? a->theme.accent_hover : a->theme.accent);
    int th = a->fh[w->font], tw = ng_text_width(a, w->text, w->font), y = (w->h - th) / 2;
    ng_draw_text(a, 1, y, w->text, c, w->font);
    if ((w->flags & NGF_HOVER) || (w->flags & NGF_FOCUS)) ng_fill_rect(a, 1, y + th + 1, tw, 1, c);
}
static const ng_class ngc_link = { "link", NGC_FOCUSABLE, ngi_link_draw, ngi_button_event, ngi_link_measure, NULL, NULL };
NGAPI ng_widget *ng_link(ng_widget *parent, const char *text) {
    ng_widget *w = ngi_alloc(parent->app, parent, NG_W_LINK, &ngc_link, 0);
    ngi_set_str(&w->text, text ? text : "");
    w->cursor = NG_CURSOR_HAND;
    return w;
}

/* ------------------------------------------------------------------------ */
/*  Separator                                                                */
/* ------------------------------------------------------------------------ */

static void ngi_sep_measure(ng_widget *w, ng_app *a, int *pw, int *ph) {
    (void)a;
    if (w->align) { *pw = 3; *ph = 8; } else { *pw = 8; *ph = 3; }  /* align != 0 : vertical */
}
static void ngi_sep_draw(ng_widget *w, ng_app *a) {
    if (w->align) ng_fill_rect(a, w->w / 2, 0, 1, w->h, a->theme.border);
    else ng_fill_rect(a, 0, w->h / 2, w->w, 1, a->theme.border);
}
static const ng_class ngc_separator = { "separator", 0, ngi_sep_draw, NULL, ngi_sep_measure, NULL, NULL };
NGAPI ng_widget *ng_separator(ng_widget *parent, int horizontal) {
    ng_widget *w = ngi_alloc(parent->app, parent, NG_W_SEPARATOR, &ngc_separator, 0);
    w->align = horizontal ? 0 : 1;
    if (horizontal) { w->pk.fill = NG_FILL_X; } else { w->pk.fill = NG_FILL_Y; }
    return w;
}

/* ------------------------------------------------------------------------ */
/*  LED                                                                      */
/* ------------------------------------------------------------------------ */

typedef struct { ng_color color; } ngi_led_t;
static void ngi_led_measure(ng_widget *w, ng_app *a, int *pw, int *ph) { (void)w; (void)a; *pw = 18; *ph = 18; }
static void ngi_led_draw(ng_widget *w, ng_app *a) {
    ngi_led_t *d = (ngi_led_t *)w->data;
    int on = (w->flags & NGF_CHECKED) != 0, cx = w->w / 2, cy = w->h / 2;
    ng_color base = on ? d->color : ng_color_mix(d->color, a->theme.bg, .78f);
    if (on) { ng_fill_circle(a, cx, cy, 8, ng_color_alpha(d->color, 40)); ng_fill_circle(a, cx, cy, 7, ng_color_alpha(d->color, 60)); }
    ng_fill_circle(a, cx, cy, 5, ngi_darken(base, .3f));
    ng_fill_circle(a, cx, cy, 4, base);
    ng_fill_circle(a, cx - 1, cy - 2, 1, ngi_lighten(base, on ? .8f : .4f));
}
static const ng_class ngc_led = { "led", 0, ngi_led_draw, NULL, ngi_led_measure, NULL, NULL };
NGAPI ng_widget *ng_led(ng_widget *parent, ng_color color) {
    ng_widget *w = ngi_alloc(parent->app, parent, NG_W_LED, &ngc_led, sizeof(ngi_led_t));
    ((ngi_led_t *)w->data)->color = color;
    return w;
}

/* ------------------------------------------------------------------------ */
/*  Progress bar                                                             */
/* ------------------------------------------------------------------------ */

typedef struct { float value; int indeterminate; } ngi_progress_t;
static void ngi_progress_measure(ng_widget *w, ng_app *a, int *pw, int *ph) { (void)w; *pw = 160; *ph = ngi_maxi(14, a->fh[NG_FONT_SMALL] + 6); }
static void ngi_progress_draw(ng_widget *w, ng_app *a) {
    ngi_progress_t *d = (ngi_progress_t *)w->data;
    ng_theme *t = &a->theme;
    int r = ngi_mini(t->radius + 2, w->h / 2), fw;
    char buf[16];
    ng_fill_round_rect(a, 0, 0, w->w, w->h, r, t->panel_alt);
    ng_draw_round_rect(a, 0, 0, w->w, w->h, r, t->border_light);
    if (d->indeterminate) {
        double ph = fmod(ng_time(a) * 0.9, 1.0);
        int bw = w->w / 3, bx = (int)((double)(w->w + bw) * ph) - bw;
        int x0 = ngi_maxi(bx, 2), x1 = ngi_mini(bx + bw, w->w - 2);
        ng_fill_round_rect(a, x0, 2, ngi_maxi(0, x1 - x0), w->h - 4, r - 1, t->accent);
        a->animating = 1;
        return;
    }
    fw = (int)((float)(w->w - 4) * ngi_clampf(d->value, 0.f, 1.f));
    if (fw > 0) ng_fill_round_rect(a, 2, 2, fw, w->h - 4, ngi_maxi(r - 1, 0), t->accent);
    if (w->h >= 16) {
        int tw;
        snprintf(buf, sizeof buf, "%d%%", (int)(d->value * 100.f + .5f));
        tw = ng_text_width(a, buf, NG_FONT_SMALL);
        ng_draw_text(a, (w->w - tw) / 2, (w->h - a->fh[NG_FONT_SMALL]) / 2, buf,
                     fw > w->w / 2 ? t->accent_fg : t->fg_dim, NG_FONT_SMALL);
    }
}
static const ng_class ngc_progress = { "progressbar", 0, ngi_progress_draw, NULL, ngi_progress_measure, NULL, NULL };
NGAPI ng_widget *ng_progressbar(ng_widget *parent) {
    ng_widget *w = ngi_alloc(parent->app, parent, NG_W_PROGRESSBAR, &ngc_progress, sizeof(ngi_progress_t));
    w->pk.fill = NG_FILL_X;
    return w;
}
NGAPI void ng_progressbar_set_indeterminate(ng_widget *w, int on) {
    if (w->type == NG_W_PROGRESSBAR) { ((ngi_progress_t *)w->data)->indeterminate = on; ngi_dirty(w->app); }
}

/* ------------------------------------------------------------------------ */
/*  Image                                                                    */
/* ------------------------------------------------------------------------ */

typedef struct { int tex, iw, ih; } ngi_image_t;
static void ngi_image_measure(ng_widget *w, ng_app *a, int *pw, int *ph) {
    ngi_image_t *d = (ngi_image_t *)w->data; (void)a;
    *pw = d->iw; *ph = d->ih;
}
static void ngi_image_draw(ng_widget *w, ng_app *a) {
    ngi_image_t *d = (ngi_image_t *)w->data;
    if (d->tex > 0) ng_texture_draw(a, d->tex, 0, 0, w->w, w->h, ng_rgb(255, 255, 255));
    else {
        ng_fill_rect(a, 0, 0, w->w, w->h, a->theme.panel_alt);
        ng_draw_rect(a, 0, 0, w->w, w->h, a->theme.border);
        ng_draw_line(a, 0, 0, w->w - 1, w->h - 1, a->theme.border);
        ng_draw_line(a, w->w - 1, 0, 0, w->h - 1, a->theme.border);
    }
}
static void ngi_image_destroy(ng_widget *w) {
    ngi_image_t *d = (ngi_image_t *)w->data;
    if (d->tex > 0) ng_texture_destroy(w->app, d->tex);
}
static const ng_class ngc_image = { "image", 0, ngi_image_draw, NULL, ngi_image_measure, NULL, ngi_image_destroy };
NGAPI void ng_image_set(ng_widget *w, const unsigned char *rgba, int width, int height) {
    ngi_image_t *d;
    if (w->type != NG_W_IMAGE) return;
    d = (ngi_image_t *)w->data;
    if (d->tex > 0) ng_texture_destroy(w->app, d->tex);
    d->tex = rgba ? ng_texture_create(w->app, rgba, width, height) : 0;
    d->iw = width; d->ih = height;
    ngi_dirty_layout(w->app);
}
NGAPI ng_widget *ng_image(ng_widget *parent, const unsigned char *rgba, int width, int height) {
    ng_widget *w = ngi_alloc(parent->app, parent, NG_W_IMAGE, &ngc_image, sizeof(ngi_image_t));
    ng_image_set(w, rgba, width, height);
    return w;
}

/* ------------------------------------------------------------------------ */
/*  LabelFrame (group box)                                                   */
/* ------------------------------------------------------------------------ */

static void ngi_lframe_draw(ng_widget *w, ng_app *a) {
    ng_theme *t = &a->theme;
    int th = a->fh[NG_FONT_BOLD], tw = ng_text_width(a, w->text, NG_FONT_BOLD), top = th / 2 + 1;
    if (w->has_bg) ng_fill_rect(a, 0, top, w->w, w->h - top, w->bg);
    ng_draw_round_rect(a, 0, top, w->w, w->h - top, t->radius + 1, t->border);
    if (w->text && *w->text) {
        ng_fill_rect(a, 8, top - 1, tw + 8, 3, w->has_bg ? w->bg : t->bg);
        ng_draw_text(a, 12, 0, w->text, ngi_fgc(w), NG_FONT_BOLD);
    }
}
static const ng_class ngc_labelframe = { "labelframe", NGC_CONTAINER, ngi_lframe_draw, NULL, NULL, NULL, NULL };
NGAPI ng_widget *ng_labelframe(ng_widget *parent, const char *title) {
    ng_widget *w = ngi_alloc(parent->app, parent, NG_W_LABELFRAME, &ngc_labelframe, 0);
    int fh = parent->app->fh[NG_FONT_BOLD];
    ngi_set_str(&w->text, title ? title : "");
    ng_set_padding(w, 10, fh + 8, 10, 10);
    return w;
}

/* ------------------------------------------------------------------------ */
/*  Expander (collapsible section)                                           */
/* ------------------------------------------------------------------------ */

typedef struct { int open; ng_widget *content; } ngi_expander_t;
static int ngi_exp_head(ng_app *a) { return a->fh[NG_FONT_BOLD] + 12; }
static void ngi_exp_measure(ng_widget *w, ng_app *a, int *pw, int *ph) {
    ngi_expander_t *d = (ngi_expander_t *)w->data;
    int cw = 0, ch = 0, hh = ngi_exp_head(a);
    if (d->open) ngi_pref(d->content, &cw, &ch);
    *pw = ngi_maxi(cw, ng_text_width(a, w->text, NG_FONT_BOLD) + 36);
    *ph = hh + (d->open ? ch + 4 : 0);
}
static void ngi_exp_layout(ng_widget *w, ng_app *a) {
    ngi_expander_t *d = (ngi_expander_t *)w->data;
    int hh = ngi_exp_head(a);
    d->content->x = 0; d->content->y = hh + 2; d->content->w = w->w; d->content->h = ngi_maxi(0, w->h - hh - 2);
    if (d->open) d->content->flags &= ~NGF_HIDDEN; else d->content->flags |= NGF_HIDDEN;
}
static void ngi_exp_draw(ng_widget *w, ng_app *a) {
    ngi_expander_t *d = (ngi_expander_t *)w->data;
    ng_theme *t = &a->theme;
    int hh = ngi_exp_head(a);
    ng_fill_round_rect(a, 0, 0, w->w, hh, t->radius, (w->flags & NGF_HOVER) && w->app->hover == w ? t->hover : t->header);
    ng_draw_arrow(a, 12, hh / 2, 4, d->open ? NG_BOTTOM : NG_RIGHT, t->fg_dim);
    ng_draw_text(a, 26, (hh - a->fh[NG_FONT_BOLD]) / 2, w->text, ngi_fgc(w), NG_FONT_BOLD);
    if (w->flags & NGF_FOCUS) ng_draw_round_rect(a, 0, 0, w->w, hh, t->radius, t->accent);
}
static int ngi_exp_event(ng_widget *w, ng_app *a, const ng_event *ev) {
    ngi_expander_t *d = (ngi_expander_t *)w->data;
    if ((ev->type == NG_EV_MOUSE_DOWN && ev->button == NG_MOUSE_LEFT && ev->y < ngi_exp_head(a)) || ngi_activate_key(ev)) {
        d->open = !d->open; ngi_dirty_layout(a); ngi_fire(w); return 1;
    }
    return 0;
}
static const ng_class ngc_expander = { "expander", NGC_FOCUSABLE | NGC_CONTAINER, ngi_exp_draw, ngi_exp_event, ngi_exp_measure, ngi_exp_layout, NULL };
NGAPI ng_widget *ng_expander(ng_widget *parent, const char *title) {
    ng_widget *w = ngi_alloc(parent->app, parent, NG_W_EXPANDER, &ngc_expander, sizeof(ngi_expander_t));
    ngi_expander_t *d = (ngi_expander_t *)w->data;
    ngi_set_str(&w->text, title ? title : "");
    d->open = 1;
    d->content = ngi_alloc(parent->app, w, NG_W_FRAME, &ngc_frame, 0);
    ng_set_padding(d->content, 12, 6, 4, 6);
    return w;
}
NGAPI ng_widget *ng_expander_content(ng_widget *e) { return ((ngi_expander_t *)e->data)->content; }
NGAPI void ng_expander_set_open(ng_widget *e, int open) { ((ngi_expander_t *)e->data)->open = open; ngi_dirty_layout(e->app); }

/* ------------------------------------------------------------------------ */
/*  Scrollbar helper (used by the Scrollbar widget and every scrolling view) */
/* ------------------------------------------------------------------------ */

typedef struct { int horiz, pos, range, page, dragging, drag_off, hot; } ngi_sb;

static int ngi_sb_max(const ngi_sb *s) { return ngi_maxi(0, s->range - s->page); }
static void ngi_sb_clamp(ngi_sb *s) { s->pos = ngi_clampi(s->pos, 0, ngi_sb_max(s)); }
static void ngi_sb_geom(const ngi_sb *s, int len, int *tpos, int *tlen) {
    int maxp = ngi_sb_max(s), tl = len;
    if (s->range > s->page && s->range > 0) tl = (int)((long long)len * s->page / s->range);
    tl = ngi_clampi(tl, ngi_mini(18, len), len);
    *tlen = tl;
    *tpos = maxp > 0 ? (int)((long long)(len - tl) * s->pos / maxp) : 0;
}
static void ngi_sb_draw(ng_app *a, const ngi_sb *s, int x, int y, int w, int h, int hover) {
    ng_theme *t = &a->theme;
    int len = s->horiz ? w : h, tp, tl, r = ngi_mini(t->radius + 2, (s->horiz ? h : w) / 2);
    ng_color c;
    ng_fill_rect(a, x, y, w, h, ng_color_alpha(t->panel_alt, 200));
    if (s->range <= s->page) return;
    ngi_sb_geom(s, len, &tp, &tl);
    c = s->dragging ? t->fg_dim : (hover || s->hot ? t->fg_disabled : t->border);
    if (s->horiz) ng_fill_round_rect(a, x + tp + 1, y + 2, tl - 2, h - 4, r, c);
    else ng_fill_round_rect(a, x + 2, y + tp + 1, w - 4, tl - 2, r, c);
}
/* returns 0 = ignored, 1 = handled, 2 = handled and position changed */
static int ngi_sb_event(ngi_sb *s, const ng_event *ev, int x, int y, int w, int h) {
    int len = s->horiz ? w : h, tp, tl, m = s->horiz ? ev->x - x : ev->y - y, old = s->pos;
    ngi_sb_geom(s, len, &tp, &tl);
    if (ev->type == NG_EV_MOUSE_DOWN && ev->button == NG_MOUSE_LEFT && ngi_inside(ev->x, ev->y, x, y, w, h) && s->range > s->page) {
        if (m >= tp && m < tp + tl) { s->dragging = 1; s->drag_off = m - tp; return 1; }
        s->pos += (m < tp ? -s->page : s->page);
        ngi_sb_clamp(s);
        return s->pos != old ? 2 : 1;
    }
    if (ev->type == NG_EV_MOUSE_MOVE) {
        if (s->dragging) {
            int span = len - tl, maxp = ngi_sb_max(s);
            s->pos = span > 0 ? (int)((long long)(m - s->drag_off) * maxp / span) : 0;
            ngi_sb_clamp(s);
            return s->pos != old ? 2 : 1;
        }
        s->hot = ngi_inside(ev->x, ev->y, x, y, w, h);
        return 0;
    }
    if (ev->type == NG_EV_MOUSE_UP && s->dragging) { s->dragging = 0; return 1; }
    return 0;
}

/* standalone Scrollbar widget */
typedef struct { ngi_sb s; } ngi_scrollbar_t;
static void ngi_scrollbar_measure(ng_widget *w, ng_app *a, int *pw, int *ph) {
    ngi_scrollbar_t *d = (ngi_scrollbar_t *)w->data; int sw = a->theme.scrollbar_w;
    if (d->s.horiz) { *pw = 60; *ph = sw; } else { *pw = sw; *ph = 60; }
}
static void ngi_scrollbar_draw(ng_widget *w, ng_app *a) {
    ngi_scrollbar_t *d = (ngi_scrollbar_t *)w->data;
    ngi_sb_draw(a, &d->s, 0, 0, w->w, w->h, (w->flags & NGF_HOVER) != 0);
}
static int ngi_scrollbar_event(ng_widget *w, ng_app *a, const ng_event *ev) {
    ngi_scrollbar_t *d = (ngi_scrollbar_t *)w->data;
    int r;
    if (ev->type == NG_EV_WHEEL) { d->s.pos -= ev->dy * 3 * ngi_maxi(1, d->s.page / 10); ngi_sb_clamp(&d->s); ngi_fire_both(w); return 1; }
    r = ngi_sb_event(&d->s, ev, 0, 0, w->w, w->h);
    if (r == 2) ngi_fire_both(w);
    if (r) ngi_dirty(a);
    return r != 0;
}
static const ng_class ngc_scrollbar = { "scrollbar", 0, ngi_scrollbar_draw, ngi_scrollbar_event, ngi_scrollbar_measure, NULL, NULL };
NGAPI ng_widget *ng_scrollbar(ng_widget *parent, int horizontal) {
    ng_widget *w = ngi_alloc(parent->app, parent, NG_W_SCROLLBAR, &ngc_scrollbar, sizeof(ngi_scrollbar_t));
    ((ngi_scrollbar_t *)w->data)->s.horiz = horizontal;
    ((ngi_scrollbar_t *)w->data)->s.range = 100; ((ngi_scrollbar_t *)w->data)->s.page = 20;
    w->pk.fill = horizontal ? NG_FILL_X : NG_FILL_Y;
    return w;
}
NGAPI void ng_scrollbar_set(ng_widget *w, int pos, int range, int page) {
    ngi_scrollbar_t *d = (ngi_scrollbar_t *)w->data;
    d->s.pos = pos; d->s.range = range; d->s.page = page; ngi_sb_clamp(&d->s); ngi_dirty(w->app);
}
NGAPI int ng_scrollbar_pos(const ng_widget *w) { return ((ngi_scrollbar_t *)w->data)->s.pos; }

/* ------------------------------------------------------------------------ */
/*  Text editing helpers                                                     */
/* ------------------------------------------------------------------------ */

static int ngi_is_word(char c) { return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_' || (c & 0x80); }
static int ngi_word_prev(const ngi_buf *b, int i) {
    while (i > 0 && !ngi_is_word(b->s[i - 1])) i--;
    while (i > 0 && ngi_is_word(b->s[i - 1])) i--;
    return i;
}
static int ngi_word_next(const ngi_buf *b, int i) {
    while (i < b->len && ngi_is_word(b->s[i])) i++;
    while (i < b->len && !ngi_is_word(b->s[i])) i++;
    return i;
}
static void ngi_copy_range(ng_app *a, const ngi_buf *b, int lo, int hi) {
    char *tmp;
    if (hi <= lo) return;
    tmp = (char *)NG_MALLOC((size_t)(hi - lo + 1));
    memcpy(tmp, b->s + lo, (size_t)(hi - lo)); tmp[hi - lo] = 0;
    ng_clipboard_set(a, tmp);
    NG_FREE(tmp);
}

/* ------------------------------------------------------------------------ */
/*  Entry                                                                    */
/* ------------------------------------------------------------------------ */

typedef struct {
    ngi_buf buf; int cur, sel, scroll_x, password, readonly, maxlen, dragging, commit_on_blur;
    char *placeholder; double caret_t;
} ngi_entry_t;

static int ngi_entry_x(ng_widget *w, ng_app *a, int idx) {
    ngi_entry_t *d = (ngi_entry_t *)w->data;
    if (d->password) {
        int n = 0, i = 0;
        while (i < idx) { i = ngi_utf8_next(d->buf.s, d->buf.len, i); n++; }
        return n * ngi_tw_n(a, "*", 1, w->font);
    }
    return ngi_tw_n(a, d->buf.s, idx, w->font);
}
static int ngi_entry_index_at(ng_widget *w, ng_app *a, int px) {
    ngi_entry_t *d = (ngi_entry_t *)w->data;
    int i = 0, prevx = 0;
    while (i < d->buf.len) {
        int n = ngi_utf8_next(d->buf.s, d->buf.len, i), x = ngi_entry_x(w, a, n);
        if (px < (prevx + x) / 2) return i;
        prevx = x; i = n;
    }
    return d->buf.len;
}
static void ngi_entry_measure(ng_widget *w, ng_app *a, int *pw, int *ph) { (void)w; *pw = 150; *ph = ngi_row_h(a); }
static void ngi_entry_draw(ng_widget *w, ng_app *a) {
    ngi_entry_t *d = (ngi_entry_t *)w->data;
    ng_theme *t = &a->theme;
    int focus = (w->flags & NGF_FOCUS) != 0, th = a->fh[w->font], ty = (w->h - th) / 2, iw = w->w - 14;
    int cx = ngi_entry_x(w, a, d->cur);
    int flat = (w->flags & NGF_FLAT) != 0;
    if (!flat) {
        ng_fill_round_rect(a, 0, 0, w->w, w->h, t->radius, (w->flags & NGF_DISABLED) ? t->panel_alt : (w->has_bg ? w->bg : t->input_bg));
        ng_draw_round_rect(a, 0, 0, w->w, w->h, t->radius, focus ? t->accent : ((w->flags & NGF_HOVER) ? t->fg_disabled : t->border));
        if (focus && t->radius > 0) ng_draw_round_rect(a, 1, 1, w->w - 2, w->h - 2, ngi_maxi(t->radius - 1, 0), ng_color_alpha(t->accent, 90));
    }
    if (cx - d->scroll_x > iw) d->scroll_x = cx - iw;
    if (cx - d->scroll_x < 0) d->scroll_x = cx;
    if (ngi_entry_x(w, a, d->buf.len) - d->scroll_x < iw) d->scroll_x = ngi_maxi(0, ngi_entry_x(w, a, d->buf.len) - iw);
    ng_push_clip(a, 7, 1, iw, w->h - 2);
    if (d->sel != d->cur && focus) {
        int lo = ngi_mini(d->sel, d->cur), hi = ngi_maxi(d->sel, d->cur);
        int x0 = ngi_entry_x(w, a, lo) - d->scroll_x + 7, x1 = ngi_entry_x(w, a, hi) - d->scroll_x + 7;
        ng_fill_rect(a, x0, ty - 2, x1 - x0, th + 4, t->selection);
        ng_push_clip(a, x0, 0, x1 - x0, w->h);
        if (d->password) { int n = 0, i; char tmp[256]; for (i = 0; i < d->buf.len && n < 255; i = ngi_utf8_next(d->buf.s, d->buf.len, i)) tmp[n++] = '*'; ng_draw_text_n(a, 7 - d->scroll_x, ty, tmp, n, t->selection_fg, w->font); }
        else ng_draw_text_n(a, 7 - d->scroll_x, ty, d->buf.s, d->buf.len, t->selection_fg, w->font);
        ng_pop_clip(a);
        /* unselected text left / right of the selection */
        ng_push_clip(a, 0, 0, x0, w->h);
        if (!d->password) ng_draw_text_n(a, 7 - d->scroll_x, ty, d->buf.s, d->buf.len, ngi_fgc(w), w->font);
        ng_pop_clip(a);
        ng_push_clip(a, x1, 0, w->w, w->h);
        if (!d->password) ng_draw_text_n(a, 7 - d->scroll_x, ty, d->buf.s, d->buf.len, ngi_fgc(w), w->font);
        ng_pop_clip(a);
    } else if (d->buf.len == 0) {
        if (d->placeholder && !focus) ng_draw_text(a, 7, ty, d->placeholder, t->fg_disabled, w->font);
    } else if (d->password) {
        int n = 0, i; char tmp[256];
        for (i = 0; i < d->buf.len && n < 255; i = ngi_utf8_next(d->buf.s, d->buf.len, i)) tmp[n++] = '*';
        ng_draw_text_n(a, 7 - d->scroll_x, ty, tmp, n, ngi_fgc(w), w->font);
    } else {
        ng_draw_text_n(a, 7 - d->scroll_x, ty, d->buf.s, d->buf.len, ngi_fgc(w), w->font);
    }
    if (focus && !d->readonly) {
        double ph = fmod(ng_time(a) - d->caret_t, 1.0);
        if (ph < 0.55) ng_fill_rect(a, 7 + cx - d->scroll_x, ty - 1, 1, th + 2, t->fg);
        ngi_wake(a, 0.25);
    }
    ng_pop_clip(a);
}
static void ngi_entry_delete_sel(ng_widget *w) {
    ngi_entry_t *d = (ngi_entry_t *)w->data;
    int lo = ngi_mini(d->sel, d->cur), hi = ngi_maxi(d->sel, d->cur);
    if (lo != hi) { ngi_buf_erase(&d->buf, lo, hi - lo); d->cur = d->sel = lo; }
}
static void ngi_entry_insert(ng_widget *w, const char *s, int n) {
    ngi_entry_t *d = (ngi_entry_t *)w->data;
    if (d->readonly || n <= 0) return;
    ngi_entry_delete_sel(w);
    if (d->maxlen > 0 && d->buf.len + n > d->maxlen) n = d->maxlen - d->buf.len;
    if (n <= 0) return;
    ngi_buf_insert(&d->buf, d->cur, s, n);
    d->cur += n; d->sel = d->cur; d->caret_t = ng_time(w->app);
    ngi_fire_change(w);
}
static int ngi_entry_event(ng_widget *w, ng_app *a, const ng_event *ev) {
    ngi_entry_t *d = (ngi_entry_t *)w->data;
    int shift = (ev->mods & NG_MOD_SHIFT) != 0, ctrl = (ev->mods & NG_MOD_CTRL) != 0;
    int lo = ngi_mini(d->sel, d->cur), hi = ngi_maxi(d->sel, d->cur);
    switch (ev->type) {
    case NG_EV_MOUSE_DOWN:
        if (ev->button != NG_MOUSE_LEFT) return 0;
        d->cur = ngi_entry_index_at(w, a, ev->x - 7 + d->scroll_x);
        if (ev->clicks >= 3) { d->sel = 0; d->cur = d->buf.len; }
        else if (ev->clicks == 2) { d->sel = ngi_word_prev(&d->buf, d->cur + (d->cur < d->buf.len ? 1 : 0)); d->cur = ngi_word_next(&d->buf, d->cur); while (d->cur > d->sel && !ngi_is_word(d->buf.s[d->cur - 1])) d->cur--; }
        else if (!shift) d->sel = d->cur;
        d->dragging = 1; d->caret_t = ng_time(a);
        return 1;
    case NG_EV_MOUSE_MOVE:
        if (d->dragging) { d->cur = ngi_entry_index_at(w, a, ev->x - 7 + d->scroll_x); return 1; }
        a->cursor_req = NG_CURSOR_IBEAM;
        return 0;
    case NG_EV_MOUSE_UP:
        if (d->dragging) { d->dragging = 0; return 1; }
        return 0;
    case NG_EV_FOCUS_OUT:
        d->dragging = 0;
        if (d->commit_on_blur) ngi_fire(w);
        return 0;
    case NG_EV_FOCUS_IN:
        d->caret_t = ng_time(a);
        return 0;
    case NG_EV_CHAR:
        if (ev->ch >= 32 && ev->ch != 127) { char tmp[4]; int n = ngi_utf8_encode(ev->ch, tmp); ngi_entry_insert(w, tmp, n); return 1; }
        return 0;
    case NG_EV_KEY_DOWN:
        d->caret_t = ng_time(a);
        switch (ev->key) {
        case NG_KEY_LEFT:
            if (!shift && lo != hi) d->cur = lo; else d->cur = ctrl ? ngi_word_prev(&d->buf, d->cur) : ngi_utf8_prev(d->buf.s ? d->buf.s : "", d->cur);
            if (!shift) { d->sel = d->cur; } return 1;
        case NG_KEY_RIGHT:
            if (!shift && lo != hi) d->cur = hi; else d->cur = ctrl ? ngi_word_next(&d->buf, d->cur) : ngi_utf8_next(d->buf.s ? d->buf.s : "", d->buf.len, d->cur);
            if (!shift) { d->sel = d->cur; } return 1;
        case NG_KEY_HOME: d->cur = 0; if (!shift) d->sel = 0; return 1;
        case NG_KEY_END: d->cur = d->buf.len; if (!shift) { d->sel = d->cur; } return 1;
        case NG_KEY_BACKSPACE:
            if (d->readonly) return 1;
            if (lo != hi) ngi_entry_delete_sel(w);
            else if (d->cur > 0) { int p = ctrl ? ngi_word_prev(&d->buf, d->cur) : ngi_utf8_prev(d->buf.s, d->cur); ngi_buf_erase(&d->buf, p, d->cur - p); d->cur = d->sel = p; }
            ngi_fire_change(w); return 1;
        case NG_KEY_DELETE:
            if (d->readonly) return 1;
            if (lo != hi) ngi_entry_delete_sel(w);
            else if (d->cur < d->buf.len) { int n = ngi_utf8_next(d->buf.s, d->buf.len, d->cur); ngi_buf_erase(&d->buf, d->cur, n - d->cur); }
            ngi_fire_change(w); return 1;
        case NG_KEY_ENTER: ngi_fire(w); return 1;
        case 'A': if (ctrl) { d->sel = 0; d->cur = d->buf.len; return 1; } return 0;
        case 'C': if (ctrl) { if (!d->password) ngi_copy_range(a, &d->buf, lo, hi); return 1; } return 0;
        case 'X': if (ctrl) { if (!d->password) { ngi_copy_range(a, &d->buf, lo, hi); } if (!d->readonly) { ngi_entry_delete_sel(w); ngi_fire_change(w); } return 1; } return 0;
        case 'V': if (ctrl) {
                const char *c = ng_clipboard_get(a); int n = 0;
                while (c && c[n] && c[n] != '\n' && c[n] != '\r') n++;
                ngi_entry_insert(w, c, n); return 1; } return 0;
        default: return 0;
        }
    default: return 0;
    }
}
static void ngi_entry_destroy(ng_widget *w) {
    ngi_entry_t *d = (ngi_entry_t *)w->data;
    ngi_buf_free(&d->buf);
    if (d->placeholder) NG_FREE(d->placeholder);
}
static const ng_class ngc_entry = { "entry", NGC_FOCUSABLE, ngi_entry_draw, ngi_entry_event, ngi_entry_measure, NULL, ngi_entry_destroy };
NGAPI ng_widget *ng_entry(ng_widget *parent) {
    ng_widget *w = ngi_alloc(parent->app, parent, NG_W_ENTRY, &ngc_entry, sizeof(ngi_entry_t));
    ngi_buf_set(&((ngi_entry_t *)w->data)->buf, "");
    w->cursor = NG_CURSOR_IBEAM;
    return w;
}
static void ngi_entry_set_text(ng_widget *w, const char *s) {
    ngi_entry_t *d = (ngi_entry_t *)w->data;
    ngi_buf_set(&d->buf, s); d->cur = d->sel = d->buf.len; d->scroll_x = 0;
    ngi_dirty(w->app);
}
NGAPI void ng_entry_set_password(ng_widget *w, int on) { ((ngi_entry_t *)w->data)->password = on; ngi_dirty(w->app); }
NGAPI void ng_entry_set_placeholder(ng_widget *w, const char *t) { ngi_set_str(&((ngi_entry_t *)w->data)->placeholder, t); ngi_dirty(w->app); }
NGAPI void ng_entry_set_readonly(ng_widget *w, int on) { ((ngi_entry_t *)w->data)->readonly = on; }
NGAPI void ng_entry_set_maxlen(ng_widget *w, int n) { ((ngi_entry_t *)w->data)->maxlen = n; }
NGAPI void ng_entry_select_all(ng_widget *w) { ngi_entry_t *d = (ngi_entry_t *)w->data; d->sel = 0; d->cur = d->buf.len; ngi_dirty(w->app); }

/* ------------------------------------------------------------------------ */
/*  Text (multi-line editor)                                                 */
/* ------------------------------------------------------------------------ */

typedef struct {
    ngi_buf buf; int cur, sel, wantx, scroll_x, readonly, linenums, dragging;
    int *ls, nl, cl;        /* line start offsets */
    ngi_sb sb; double caret_t;
} ngi_text_t;

static void ngi_text_rebuild(ngi_text_t *d) {
    int i; d->nl = 0;
    NGI_GROW(d->ls, d->nl, d->cl, int); d->ls[d->nl++] = 0;
    for (i = 0; i < d->buf.len; i++) if (d->buf.s[i] == '\n') { NGI_GROW(d->ls, d->nl, d->cl, int); d->ls[d->nl++] = i + 1; }
}
static int ngi_text_line_of(ngi_text_t *d, int idx) {
    int lo = 0, hi = d->nl - 1;
    while (lo < hi) { int mid = (lo + hi + 1) / 2; if (d->ls[mid] <= idx) lo = mid; else hi = mid - 1; }
    return lo;
}
static int ngi_text_line_end(ngi_text_t *d, int line) { return line + 1 < d->nl ? d->ls[line + 1] - 1 : d->buf.len; }
static int ngi_text_gutter(ng_widget *w, ng_app *a) {
    ngi_text_t *d = (ngi_text_t *)w->data;
    char b[16]; int n;
    if (!d->linenums) return 0;
    n = snprintf(b, sizeof b, "%d", d->nl);
    return ngi_tw_n(a, "0000000000", ngi_maxi(n, 2), w->font) + 14;
}
static int ngi_text_x(ng_widget *w, ng_app *a, int line, int idx) {
    ngi_text_t *d = (ngi_text_t *)w->data;
    return ngi_tw_n(a, d->buf.s + d->ls[line], idx - d->ls[line], w->font);
}
static int ngi_text_index_at(ng_widget *w, ng_app *a, int px, int py) {
    ngi_text_t *d = (ngi_text_t *)w->data;
    int lh = a->fh[w->font] + 3, line = ngi_clampi((py + d->sb.pos) / lh, 0, d->nl - 1);
    int i = d->ls[line], end = ngi_text_line_end(d, line), prevx = 0;
    px += d->scroll_x;
    while (i < end) {
        int n = ngi_utf8_next(d->buf.s, end, i), x = ngi_text_x(w, a, line, n);
        if (px < (prevx + x) / 2) return i;
        prevx = x; i = n;
    }
    return end;
}
static void ngi_text_view(ng_widget *w, ng_app *a, int *vx, int *vy, int *vw, int *vh) {
    ngi_text_t *d = (ngi_text_t *)w->data;
    *vx = 1 + ngi_text_gutter(w, a); *vy = 1; *vw = w->w - 2 - *vx - (d->sb.range > d->sb.page ? a->theme.scrollbar_w : 0);
    *vh = w->h - 2;
}
static void ngi_text_scroll_to_cursor(ng_widget *w, ng_app *a) {
    ngi_text_t *d = (ngi_text_t *)w->data;
    int vx, vy, vw, vh, lh = a->fh[w->font] + 3, line = ngi_text_line_of(d, d->cur), y = line * lh, cx = ngi_text_x(w, a, line, d->cur);
    ngi_text_view(w, a, &vx, &vy, &vw, &vh);
    if (y < d->sb.pos) d->sb.pos = y;
    if (y + lh > d->sb.pos + vh) d->sb.pos = y + lh - vh;
    if (cx - d->scroll_x > vw - 12) d->scroll_x = cx - vw + 12;
    if (cx - d->scroll_x < 0) d->scroll_x = cx;
    if (d->scroll_x < 0) d->scroll_x = 0;
    ngi_sb_clamp(&d->sb);
}
static void ngi_text_modified(ng_widget *w) {
    ngi_text_t *d = (ngi_text_t *)w->data;
    ngi_text_rebuild(d);
    d->caret_t = ng_time(w->app);
    ngi_dirty(w->app);
    ngi_fire_change(w);
}
static void ngi_text_measure(ng_widget *w, ng_app *a, int *pw, int *ph) { (void)w; *pw = 240; *ph = (a->fh[NG_FONT_MONO] + 3) * 8 + 4; }
static void ngi_text_draw(ng_widget *w, ng_app *a) {
    ngi_text_t *d = (ngi_text_t *)w->data;
    ng_theme *t = &a->theme;
    int vx, vy, vw, vh, lh = a->fh[w->font] + 3, first, last, line, focus = (w->flags & NGF_FOCUS) != 0;
    int lo = ngi_mini(d->sel, d->cur), hi = ngi_maxi(d->sel, d->cur), gut = ngi_text_gutter(w, a);
    d->sb.range = d->nl * lh; d->sb.page = w->h - 2;
    ngi_sb_clamp(&d->sb);
    ngi_text_view(w, a, &vx, &vy, &vw, &vh);
    ng_fill_round_rect(a, 0, 0, w->w, w->h, t->radius, (w->flags & NGF_DISABLED) ? t->panel_alt : (w->has_bg ? w->bg : t->input_bg));
    ng_draw_round_rect(a, 0, 0, w->w, w->h, t->radius, focus ? t->accent : t->border);
    first = d->sb.pos / lh; last = ngi_mini(d->nl - 1, (d->sb.pos + vh) / lh);
    if (gut) {
        ng_fill_rect(a, 1, 1, gut, w->h - 2, t->panel_alt);
        ng_fill_rect(a, gut, 1, 1, w->h - 2, t->border_light);
    }
    for (line = first; line <= last; line++) {
        int y = vy + line * lh - d->sb.pos, ls = d->ls[line], le = ngi_text_line_end(d, line);
        if (gut) {
            char nb[16]; int n = snprintf(nb, sizeof nb, "%d", line + 1);
            ng_push_clip(a, 1, 1, gut - 2, w->h - 2);
            ng_draw_text_n(a, gut - 8 - ngi_tw_n(a, nb, n, w->font), y + 1, nb, n, line == ngi_text_line_of(d, d->cur) ? t->fg : t->fg_disabled, w->font);
            ng_pop_clip(a);
        }
        ng_push_clip(a, vx, vy, vw, vh);
        if (lo != hi && hi > ls && lo <= le && focus) {
            int s0 = ngi_maxi(lo, ls), s1 = ngi_mini(hi, le);
            int x0 = vx + 4 - d->scroll_x + ngi_text_x(w, a, line, s0), x1 = vx + 4 - d->scroll_x + ngi_text_x(w, a, line, s1);
            if (hi > le) x1 += 6;
            ng_fill_rect(a, x0, y, x1 - x0, lh, t->selection);
        }
        ng_draw_text_n(a, vx + 4 - d->scroll_x, y + 1, d->buf.s + ls, le - ls, ngi_fgc(w), w->font);
        if (lo != hi && focus && hi > ls && lo <= le) {
            int s0 = ngi_maxi(lo, ls), s1 = ngi_mini(hi, le);
            int x0 = vx + 4 - d->scroll_x + ngi_text_x(w, a, line, s0), x1 = vx + 4 - d->scroll_x + ngi_text_x(w, a, line, s1);
            ng_push_clip(a, x0, y, x1 - x0, lh);
            ng_draw_text_n(a, vx + 4 - d->scroll_x, y + 1, d->buf.s + ls, le - ls, t->selection_fg, w->font);
            ng_pop_clip(a);
        }
        if (focus && !d->readonly && d->cur >= ls && d->cur <= le && ngi_text_line_of(d, d->cur) == line) {
            if (fmod(ng_time(a) - d->caret_t, 1.0) < 0.55) ng_fill_rect(a, vx + 4 - d->scroll_x + ngi_text_x(w, a, line, d->cur), y, 1, lh, t->fg);
            ngi_wake(a, 0.25);
        }
        ng_pop_clip(a);
    }
    if (d->sb.range > d->sb.page)
        ngi_sb_draw(a, &d->sb, w->w - t->scrollbar_w - 1, 1, t->scrollbar_w, w->h - 2, 0);
}
static void ngi_text_insert(ng_widget *w, const char *s, int n) {
    ngi_text_t *d = (ngi_text_t *)w->data;
    int lo = ngi_mini(d->sel, d->cur), hi = ngi_maxi(d->sel, d->cur);
    if (d->readonly) return;
    if (lo != hi) { ngi_buf_erase(&d->buf, lo, hi - lo); d->cur = lo; }
    ngi_buf_insert(&d->buf, d->cur, s, n);
    d->cur += n; d->sel = d->cur;
    ngi_text_modified(w);
}
static void ngi_text_move_to(ng_widget *w, ng_app *a, int idx, int shift, int keepx) {
    ngi_text_t *d = (ngi_text_t *)w->data;
    d->cur = ngi_clampi(idx, 0, d->buf.len);
    if (!shift) d->sel = d->cur;
    if (!keepx) d->wantx = ngi_text_x(w, a, ngi_text_line_of(d, d->cur), d->cur);
    d->caret_t = ng_time(a);
    ngi_text_scroll_to_cursor(w, a);
}
static int ngi_text_vertical(ng_widget *w, ng_app *a, int delta, int shift) {
    ngi_text_t *d = (ngi_text_t *)w->data;
    int line = ngi_clampi(ngi_text_line_of(d, d->cur) + delta, 0, d->nl - 1);
    int i = d->ls[line], end = ngi_text_line_end(d, line), prevx = 0;
    while (i < end) {
        int n = ngi_utf8_next(d->buf.s, end, i), x = ngi_text_x(w, a, line, n);
        if (d->wantx < (prevx + x) / 2) break;
        prevx = x; i = n;
    }
    ngi_text_move_to(w, a, i, shift, 1);
    return 1;
}
static int ngi_text_event(ng_widget *w, ng_app *a, const ng_event *ev) {
    ngi_text_t *d = (ngi_text_t *)w->data;
    int shift = (ev->mods & NG_MOD_SHIFT) != 0, ctrl = (ev->mods & NG_MOD_CTRL) != 0;
    int lo = ngi_mini(d->sel, d->cur), hi = ngi_maxi(d->sel, d->cur), line, lh = a->fh[w->font] + 3;
    int sbx = w->w - a->theme.scrollbar_w - 1;
    switch (ev->type) {
    case NG_EV_MOUSE_DOWN: case NG_EV_MOUSE_MOVE: case NG_EV_MOUSE_UP: {
        int r;
        if (ev->type == NG_EV_MOUSE_MOVE) a->cursor_req = (ev->x < sbx || d->sb.range <= d->sb.page) ? NG_CURSOR_IBEAM : NG_CURSOR_ARROW;
        r = ngi_sb_event(&d->sb, ev, sbx, 1, a->theme.scrollbar_w, w->h - 2);
        if (r) return 1;
        if (ev->type == NG_EV_MOUSE_DOWN) {
            if (ev->button != NG_MOUSE_LEFT) return 0;
            ngi_text_move_to(w, a, ngi_text_index_at(w, a, ev->x - (1 + ngi_text_gutter(w, a)) - 4, ev->y - 1), shift, 0);
            if (ev->clicks == 2) { d->sel = ngi_word_prev(&d->buf, d->cur + (d->cur < d->buf.len ? 1 : 0)); d->cur = ngi_word_next(&d->buf, d->cur); while (d->cur > d->sel && !ngi_is_word(d->buf.s[d->cur - 1])) d->cur--; }
            else if (ev->clicks >= 3) { line = ngi_text_line_of(d, d->cur); d->sel = d->ls[line]; d->cur = ngi_text_line_end(d, line); }
            d->dragging = 1;
            return 1;
        }
        if (ev->type == NG_EV_MOUSE_MOVE && d->dragging) {
            ngi_text_move_to(w, a, ngi_text_index_at(w, a, ev->x - (1 + ngi_text_gutter(w, a)) - 4, ev->y - 1), 1, 0);
            return 1;
        }
        if (ev->type == NG_EV_MOUSE_UP && d->dragging) { d->dragging = 0; return 1; }
        return 0; }
    case NG_EV_WHEEL:
        d->sb.pos -= ev->dy * lh * 3; ngi_sb_clamp(&d->sb); return 1;
    case NG_EV_CHAR:
        if (ev->ch >= 32 && ev->ch != 127) { char tmp[4]; int n = ngi_utf8_encode(ev->ch, tmp); ngi_text_insert(w, tmp, n); ngi_text_scroll_to_cursor(w, a); return 1; }
        return 0;
    case NG_EV_KEY_DOWN:
        line = ngi_text_line_of(d, d->cur);
        switch (ev->key) {
        case NG_KEY_LEFT:
            if (!shift && lo != hi) ngi_text_move_to(w, a, lo, 0, 0);
            else ngi_text_move_to(w, a, ctrl ? ngi_word_prev(&d->buf, d->cur) : ngi_utf8_prev(d->buf.s, d->cur), shift, 0);
            return 1;
        case NG_KEY_RIGHT:
            if (!shift && lo != hi) ngi_text_move_to(w, a, hi, 0, 0);
            else ngi_text_move_to(w, a, ctrl ? ngi_word_next(&d->buf, d->cur) : ngi_utf8_next(d->buf.s, d->buf.len, d->cur), shift, 0);
            return 1;
        case NG_KEY_UP: return ngi_text_vertical(w, a, -1, shift);
        case NG_KEY_DOWN: return ngi_text_vertical(w, a, 1, shift);
        case NG_KEY_PAGEUP: return ngi_text_vertical(w, a, -ngi_maxi(1, (w->h - 4) / lh - 1), shift);
        case NG_KEY_PAGEDOWN: return ngi_text_vertical(w, a, ngi_maxi(1, (w->h - 4) / lh - 1), shift);
        case NG_KEY_HOME: ngi_text_move_to(w, a, ctrl ? 0 : d->ls[line], shift, 0); return 1;
        case NG_KEY_END: ngi_text_move_to(w, a, ctrl ? d->buf.len : ngi_text_line_end(d, line), shift, 0); return 1;
        case NG_KEY_ENTER: ngi_text_insert(w, "\n", 1); ngi_text_scroll_to_cursor(w, a); return 1;
        case NG_KEY_TAB: if (d->readonly) return 0; ngi_text_insert(w, "    ", 4); return 1;
        case NG_KEY_BACKSPACE:
            if (d->readonly) return 1;
            if (lo != hi) ngi_text_insert(w, "", 0);
            else if (d->cur > 0) { int p = ctrl ? ngi_word_prev(&d->buf, d->cur) : ngi_utf8_prev(d->buf.s, d->cur); ngi_buf_erase(&d->buf, p, d->cur - p); d->cur = d->sel = p; ngi_text_modified(w); }
            ngi_text_scroll_to_cursor(w, a); return 1;
        case NG_KEY_DELETE:
            if (d->readonly) return 1;
            if (lo != hi) ngi_text_insert(w, "", 0);
            else if (d->cur < d->buf.len) { int n = ngi_utf8_next(d->buf.s, d->buf.len, d->cur); ngi_buf_erase(&d->buf, d->cur, n - d->cur); ngi_text_modified(w); }
            return 1;
        case 'A': if (ctrl) { d->sel = 0; d->cur = d->buf.len; return 1; } return 0;
        case 'C': if (ctrl) { ngi_copy_range(a, &d->buf, lo, hi); return 1; } return 0;
        case 'X': if (ctrl) { ngi_copy_range(a, &d->buf, lo, hi); ngi_text_insert(w, "", 0); return 1; } return 0;
        case 'V': if (ctrl) { const char *c = ng_clipboard_get(a); if (c) ngi_text_insert(w, c, (int)strlen(c)); ngi_text_scroll_to_cursor(w, a); return 1; } return 0;
        default: return 0;
        }
    default: return 0;
    }
}
static void ngi_text_destroy(ng_widget *w) {
    ngi_text_t *d = (ngi_text_t *)w->data;
    ngi_buf_free(&d->buf); if (d->ls) NG_FREE(d->ls);
}
static const ng_class ngc_text = { "text", NGC_FOCUSABLE, ngi_text_draw, ngi_text_event, ngi_text_measure, NULL, ngi_text_destroy };
NGAPI ng_widget *ng_text(ng_widget *parent) {
    ng_widget *w = ngi_alloc(parent->app, parent, NG_W_TEXT, &ngc_text, sizeof(ngi_text_t));
    ngi_text_t *d = (ngi_text_t *)w->data;
    ngi_buf_set(&d->buf, ""); ngi_text_rebuild(d);
    w->font = NG_FONT_MONO; w->cursor = NG_CURSOR_IBEAM;
    return w;
}
static void ngi_text_set_text(ng_widget *w, const char *s) {
    ngi_text_t *d = (ngi_text_t *)w->data;
    ngi_buf_set(&d->buf, s); d->cur = d->sel = 0; d->sb.pos = 0; d->scroll_x = 0;
    ngi_text_rebuild(d); ngi_dirty(w->app);
}
NGAPI void ng_text_append(ng_widget *w, const char *s) {
    ngi_text_t *d = (ngi_text_t *)w->data;
    int sc = d->cur == d->buf.len;
    ngi_buf_insert(&d->buf, d->buf.len, s, (int)strlen(s));
    ngi_text_rebuild(d);
    if (sc) { d->cur = d->sel = d->buf.len; }
    ngi_dirty(w->app);
}
NGAPI void ng_text_clear(ng_widget *w) { ngi_text_set_text(w, ""); }
NGAPI void ng_text_set_readonly(ng_widget *w, int on) { ((ngi_text_t *)w->data)->readonly = on; }
NGAPI void ng_text_set_line_numbers(ng_widget *w, int on) { ((ngi_text_t *)w->data)->linenums = on; ngi_dirty(w->app); }
NGAPI int ng_text_line_count(const ng_widget *w) { return ((ngi_text_t *)w->data)->nl; }

/* ------------------------------------------------------------------------ */
/*  Spinbox                                                                  */
/* ------------------------------------------------------------------------ */

typedef struct { double from, to, step, value; ng_widget *entry; } ngi_spin_t;

static void ngi_fmt_num(char *buf, size_t n, double v, double step) {
    int dec = 0; double s = step;
    while (dec < 4 && fabs(s - floor(s + 1e-9)) > 1e-6) { s *= 10.0; dec++; }
    snprintf(buf, n, "%.*f", dec, v);
}
static void ngi_spin_sync_text(ng_widget *w) {
    ngi_spin_t *d = (ngi_spin_t *)w->data; char b[64];
    ngi_fmt_num(b, sizeof b, d->value, d->step);
    ngi_entry_set_text(d->entry, b);
}
static void ngi_spin_set(ng_widget *w, double v, int fire) {
    ngi_spin_t *d = (ngi_spin_t *)w->data;
    if (v < d->from) v = d->from;
    if (v > d->to) v = d->to;
    d->value = v;
    ngi_spin_sync_text(w);
    if (fire) ngi_fire_both(w);
}
static void ngi_spin_text_changed(ng_widget *e, void *ud) {
    ng_widget *w = (ng_widget *)ud; ngi_spin_t *d = (ngi_spin_t *)w->data;
    char *end; const char *s = ngi_buf_cstr(&((ngi_entry_t *)e->data)->buf);
    double v = strtod(s, &end);
    if (end != s && v >= d->from && v <= d->to) { d->value = v; ngi_fire_both(w); }
}
static void ngi_spin_commit(ng_widget *e, void *ud) {
    ng_widget *w = (ng_widget *)ud; ngi_spin_t *d = (ngi_spin_t *)w->data;
    char *end; const char *s = ngi_buf_cstr(&((ngi_entry_t *)e->data)->buf);
    double v = strtod(s, &end);
    ngi_spin_set(w, end != s ? v : d->value, 1);
}
static void ngi_spin_measure(ng_widget *w, ng_app *a, int *pw, int *ph) { (void)w; *pw = 90; *ph = ngi_row_h(a); }
static void ngi_spin_layout(ng_widget *w, ng_app *a) {
    ngi_spin_t *d = (ngi_spin_t *)w->data; (void)a;
    d->entry->x = 0; d->entry->y = 1; d->entry->w = w->w - 18; d->entry->h = w->h - 2;
}
static void ngi_spin_draw(ng_widget *w, ng_app *a) {
    ngi_spin_t *d = (ngi_spin_t *)w->data;
    ng_theme *t = &a->theme;
    int focus = a->focus == d->entry, ax = w->w - 18;
    ng_fill_round_rect(a, 0, 0, w->w, w->h, t->radius, t->input_bg);
    ng_fill_rect(a, ax, 1, 17, w->h - 2, (w->flags & NGF_HOVER) ? t->hover : t->panel_alt);
    ng_fill_rect(a, ax, 1, 1, w->h - 2, t->border_light);
    ng_fill_rect(a, ax, w->h / 2, 17, 1, t->border_light);
    ng_draw_arrow(a, ax + 9, w->h / 4 + 1, 3, NG_TOP, t->fg_dim);
    ng_draw_arrow(a, ax + 9, w->h * 3 / 4, 3, NG_BOTTOM, t->fg_dim);
    ng_draw_round_rect(a, 0, 0, w->w, w->h, t->radius, focus ? t->accent : t->border);
}
static int ngi_spin_event(ng_widget *w, ng_app *a, const ng_event *ev) {
    ngi_spin_t *d = (ngi_spin_t *)w->data;
    (void)a;
    if (ev->type == NG_EV_MOUSE_DOWN && ev->button == NG_MOUSE_LEFT && ev->x >= w->w - 18) {
        ngi_spin_set(w, d->value + (ev->y < w->h / 2 ? d->step : -d->step), 1); return 1;
    }
    if (ev->type == NG_EV_WHEEL) { ngi_spin_set(w, d->value + (ev->dy > 0 ? d->step : -d->step), 1); return 1; }
    if (ev->type == NG_EV_KEY_DOWN && ev->key == NG_KEY_UP) { ngi_spin_set(w, d->value + d->step, 1); return 1; }
    if (ev->type == NG_EV_KEY_DOWN && ev->key == NG_KEY_DOWN) { ngi_spin_set(w, d->value - d->step, 1); return 1; }
    return 0;
}
static const ng_class ngc_spin = { "spinbox", NGC_CONTAINER, ngi_spin_draw, ngi_spin_event, ngi_spin_measure, ngi_spin_layout, NULL };
NGAPI ng_widget *ng_spinbox(ng_widget *parent, double from, double to, double step) {
    ng_widget *w = ngi_alloc(parent->app, parent, NG_W_SPINBOX, &ngc_spin, sizeof(ngi_spin_t));
    ngi_spin_t *d = (ngi_spin_t *)w->data;
    d->from = from; d->to = to; d->step = step > 0 ? step : 1; d->value = from;
    d->entry = ng_entry(w);
    d->entry->flags |= NGF_FLAT;
    ((ngi_entry_t *)d->entry->data)->commit_on_blur = 1;
    ng_on_change(d->entry, ngi_spin_text_changed, w);
    ng_command(d->entry, ngi_spin_commit, w);
    ngi_spin_sync_text(w);
    return w;
}

/* ------------------------------------------------------------------------ */
/*  Scale (slider)                                                           */
/* ------------------------------------------------------------------------ */

typedef struct { double from, to, value, step; int vertical, dragging; } ngi_scale_t;

static void ngi_scale_measure(ng_widget *w, ng_app *a, int *pw, int *ph) {
    ngi_scale_t *d = (ngi_scale_t *)w->data; (void)a;
    if (d->vertical) { *pw = 24; *ph = 120; } else { *pw = 140; *ph = 24; }
}
static int ngi_scale_pos(ng_widget *w, ngi_scale_t *d) {
    int len = (d->vertical ? w->h : w->w) - 16;
    double f = d->to > d->from ? (d->value - d->from) / (d->to - d->from) : 0.0;
    return 8 + (int)(f * len + .5);
}
static void ngi_scale_draw(ng_widget *w, ng_app *a) {
    ngi_scale_t *d = (ngi_scale_t *)w->data;
    ng_theme *t = &a->theme;
    int p = ngi_scale_pos(w, d), hot = (w->flags & NGF_HOVER) || d->dragging, dis = (w->flags & NGF_DISABLED) != 0;
    ng_color acc = dis ? t->fg_disabled : t->accent;
    if (d->vertical) {
        int cx = w->w / 2;
        ng_fill_round_rect(a, cx - 2, 8, 4, w->h - 16, 2, t->border_light);
        ng_fill_round_rect(a, cx - 2, p, 4, w->h - 8 - p, 2, acc);
        ng_fill_circle(a, cx, p, hot ? 8 : 7, ng_color_alpha(t->shadow, 40));
        ng_fill_circle(a, cx, p, 7, ng_rgb(255, 255, 255));
        ng_draw_circle(a, cx, p, 7, (w->flags & NGF_FOCUS) ? acc : t->border);
        ng_fill_circle(a, cx, p, 3, acc);
    } else {
        int cy = w->h / 2;
        ng_fill_round_rect(a, 8, cy - 2, w->w - 16, 4, 2, t->border_light);
        ng_fill_round_rect(a, 8, cy - 2, p - 8, 4, 2, acc);
        ng_fill_circle(a, p, cy + 1, hot ? 8 : 7, ng_color_alpha(t->shadow, 40));
        ng_fill_circle(a, p, cy, 7, ng_rgb(255, 255, 255));
        ng_draw_circle(a, p, cy, 7, (w->flags & NGF_FOCUS) ? acc : t->border);
        ng_fill_circle(a, p, cy, 3, acc);
    }
}
static void ngi_scale_set_from_mouse(ng_widget *w, ngi_scale_t *d, int mx, int my) {
    int len = (d->vertical ? w->h : w->w) - 16, m = (d->vertical ? my : mx) - 8;
    double f = len > 0 ? (double)m / (double)len : 0.0, v;
    if (f < 0) { f = 0; } if (f > 1) f = 1;
    v = d->from + f * (d->to - d->from);
    if (d->step > 0) v = d->from + floor((v - d->from) / d->step + 0.5) * d->step;
    if (v < d->from) { v = d->from; } if (v > d->to) v = d->to;
    if (v != d->value) { d->value = v; ngi_fire_both(w); }
}
static void ngi_scale_nudge(ng_widget *w, ngi_scale_t *d, int dir) {
    double st = d->step > 0 ? d->step : (d->to - d->from) / 50.0, v = d->value + dir * st;
    if (v < d->from) { v = d->from; } if (v > d->to) v = d->to;
    if (v != d->value) { d->value = v; ngi_fire_both(w); }
}
static int ngi_scale_event(ng_widget *w, ng_app *a, const ng_event *ev) {
    ngi_scale_t *d = (ngi_scale_t *)w->data;
    (void)a;
    if (ev->type == NG_EV_MOUSE_DOWN && ev->button == NG_MOUSE_LEFT) { d->dragging = 1; ngi_scale_set_from_mouse(w, d, ev->x, ev->y); return 1; }
    if (ev->type == NG_EV_MOUSE_MOVE && d->dragging) { ngi_scale_set_from_mouse(w, d, ev->x, ev->y); return 1; }
    if (ev->type == NG_EV_MOUSE_UP && d->dragging) { d->dragging = 0; return 1; }
    if (ev->type == NG_EV_WHEEL) { ngi_scale_nudge(w, d, ev->dy > 0 ? 1 : -1); return 1; }
    if (ev->type == NG_EV_KEY_DOWN) {
        if (ev->key == NG_KEY_RIGHT || ev->key == NG_KEY_UP) { ngi_scale_nudge(w, d, 1); return 1; }
        if (ev->key == NG_KEY_LEFT || ev->key == NG_KEY_DOWN) { ngi_scale_nudge(w, d, -1); return 1; }
        if (ev->key == NG_KEY_HOME) { d->value = d->from; ngi_fire_both(w); return 1; }
        if (ev->key == NG_KEY_END) { d->value = d->to; ngi_fire_both(w); return 1; }
    }
    return 0;
}
static const ng_class ngc_scale = { "scale", NGC_FOCUSABLE, ngi_scale_draw, ngi_scale_event, ngi_scale_measure, NULL, NULL };
NGAPI ng_widget *ng_scale(ng_widget *parent, double from, double to) {
    ng_widget *w = ngi_alloc(parent->app, parent, NG_W_SCALE, &ngc_scale, sizeof(ngi_scale_t));
    ngi_scale_t *d = (ngi_scale_t *)w->data;
    d->from = from; d->to = to; d->value = from;
    w->pk.fill = NG_FILL_X;
    return w;
}
NGAPI void ng_scale_set_vertical(ng_widget *w, int v) { ((ngi_scale_t *)w->data)->vertical = v; w->pk.fill = v ? NG_FILL_Y : NG_FILL_X; ngi_dirty_layout(w->app); }
NGAPI void ng_scale_set_step(ng_widget *w, double s) { ((ngi_scale_t *)w->data)->step = s; }

/* ------------------------------------------------------------------------ */
/*  Knob                                                                     */
/* ------------------------------------------------------------------------ */

typedef struct { double from, to, value; int dragging, last_y, last_x; } ngi_knob_t;
static void ngi_knob_measure(ng_widget *w, ng_app *a, int *pw, int *ph) { (void)w; (void)a; *pw = 56; *ph = 56; }
static void ngi_knob_draw(ng_widget *w, ng_app *a) {
    ngi_knob_t *d = (ngi_knob_t *)w->data;
    ng_theme *t = &a->theme;
    int cx = w->w / 2, cy = w->h / 2, r = ngi_mini(w->w, w->h) / 2 - 4, i, steps = 40;
    double f = d->to > d->from ? (d->value - d->from) / (d->to - d->from) : 0.0;
    double a0 = 135.0, sweep = 270.0, ang;
    int px = 0, py = 0;
    for (i = 0; i <= steps; i++) {
        double th = (a0 + sweep * i / steps) * 3.14159265358979 / 180.0;
        int x = cx + (int)floor(cos(th) * (r + 0.5) + .5), y = cy + (int)floor(sin(th) * (r + .5) + .5);
        if (i > 0) ng_draw_line_w(a, px, py, x, y, 3, ((double)i / steps) <= f + 1e-9 ? ((w->flags & NGF_DISABLED) ? t->fg_disabled : t->accent) : t->border_light);
        px = x; py = y;
    }
    ng_fill_circle(a, cx, cy, r - 5, (w->flags & NGF_HOVER) ? t->hover : t->panel);
    ng_draw_circle(a, cx, cy, r - 5, d->dragging ? t->accent : t->border);
    ang = (a0 + sweep * f) * 3.14159265358979 / 180.0;
    ng_draw_line_w(a, cx + (int)(cos(ang) * (r - 14)), cy + (int)(sin(ang) * (r - 14)), cx + (int)(cos(ang) * (r - 7)), cy + (int)(sin(ang) * (r - 7)), 2, t->fg);
    if (w->flags & NGF_FOCUS) ng_draw_circle(a, cx, cy, r + 3, t->accent);
}
static void ngi_knob_set(ng_widget *w, ngi_knob_t *d, double v) {
    if (v < d->from) { v = d->from; } if (v > d->to) v = d->to;
    if (v != d->value) { d->value = v; ngi_fire_both(w); }
}
static int ngi_knob_event(ng_widget *w, ng_app *a, const ng_event *ev) {
    ngi_knob_t *d = (ngi_knob_t *)w->data;
    (void)a;
    if (ev->type == NG_EV_MOUSE_DOWN && ev->button == NG_MOUSE_LEFT) { d->dragging = 1; d->last_y = ev->y; d->last_x = ev->x; return 1; }
    if (ev->type == NG_EV_MOUSE_MOVE && d->dragging) {
        double range = d->to - d->from, delta = (double)((d->last_y - ev->y) + (ev->x - d->last_x)) * range / 150.0;
        d->last_y = ev->y; d->last_x = ev->x;
        ngi_knob_set(w, d, d->value + delta);
        return 1;
    }
    if (ev->type == NG_EV_MOUSE_UP && d->dragging) { d->dragging = 0; return 1; }
    if (ev->type == NG_EV_WHEEL) { ngi_knob_set(w, d, d->value + ev->dy * (d->to - d->from) / 40.0); return 1; }
    if (ev->type == NG_EV_KEY_DOWN) {
        if (ev->key == NG_KEY_UP || ev->key == NG_KEY_RIGHT) { ngi_knob_set(w, d, d->value + (d->to - d->from) / 40.0); return 1; }
        if (ev->key == NG_KEY_DOWN || ev->key == NG_KEY_LEFT) { ngi_knob_set(w, d, d->value - (d->to - d->from) / 40.0); return 1; }
    }
    return 0;
}
static const ng_class ngc_knob = { "knob", NGC_FOCUSABLE, ngi_knob_draw, ngi_knob_event, ngi_knob_measure, NULL, NULL };
NGAPI ng_widget *ng_knob(ng_widget *parent, double from, double to) {
    ng_widget *w = ngi_alloc(parent->app, parent, NG_W_KNOB, &ngc_knob, sizeof(ngi_knob_t));
    ngi_knob_t *d = (ngi_knob_t *)w->data;
    d->from = from; d->to = to; d->value = from;
    return w;
}

#include <stdint.h>

static void ngi_menu_autofree(ng_widget *menu);
static void ngi_menu_min_width(ng_widget *menu, int w);

/* ------------------------------------------------------------------------ */
/*  Shared view helpers                                                      */
/* ------------------------------------------------------------------------ */

static int ngi_item_h(ng_app *a, int font) { return a->fh[font] + 8; }

static void ngi_view_frame(ng_widget *w, ng_app *a) {
    ng_theme *t = &a->theme;
    ng_fill_round_rect(a, 0, 0, w->w, w->h, t->radius, (w->flags & NGF_DISABLED) ? t->panel_alt : (w->has_bg ? w->bg : t->input_bg));
}
static void ngi_view_border(ng_widget *w, ng_app *a) {
    ng_theme *t = &a->theme;
    ng_draw_round_rect(a, 0, 0, w->w, w->h, t->radius, (w->flags & NGF_FOCUS) ? t->accent : t->border);
}
static void ngi_sb_ensure_visible(ngi_sb *s, int y, int h) {
    if (y < s->pos) s->pos = y;
    if (y + h > s->pos + s->page) s->pos = y + h - s->page;
    ngi_sb_clamp(s);
}
static int ngi_view_sb_event(ng_widget *w, ng_app *a, ngi_sb *s, const ng_event *ev) {
    int sbw = a->theme.scrollbar_w;
    return ngi_sb_event(s, ev, w->w - sbw - 1, 1, sbw, w->h - 2);
}
static void ngi_view_sb_draw(ng_widget *w, ng_app *a, ngi_sb *s) {
    int sbw = a->theme.scrollbar_w;
    if (s->range > s->page) ngi_sb_draw(a, s, w->w - sbw - 1, 1, sbw, w->h - 2, 0);
}
static int ngi_stricmp(const char *a, const char *b) {
    while (*a && *b) {
        int ca = (unsigned char)*a, cb = (unsigned char)*b;
        if (ca >= 'A' && ca <= 'Z') ca += 32;
        if (cb >= 'A' && cb <= 'Z') cb += 32;
        if (ca != cb) return ca - cb;
        a++; b++;
    }
    return (unsigned char)*a - (unsigned char)*b;
}

/* ------------------------------------------------------------------------ */
/*  Listbox                                                                  */
/* ------------------------------------------------------------------------ */

typedef struct { char **it; unsigned char *sel; int n, cap, cur, anchor, multi; ngi_sb sb; } ngi_list_t;

static void ngi_list_reserve(ngi_list_t *d) {
    if (d->n >= d->cap) {
        int nc = d->cap ? d->cap * 2 : 16;
        d->it = (char **)NG_REALLOC(d->it, sizeof(char *) * (size_t)nc);
        d->sel = (unsigned char *)NG_REALLOC(d->sel, (size_t)nc);
        d->cap = nc;
    }
}
static void ngi_list_measure(ng_widget *w, ng_app *a, int *pw, int *ph) { (void)w; *pw = 160; *ph = ngi_item_h(a, w->font) * 6 + 2; }
static void ngi_list_draw(ng_widget *w, ng_app *a) {
    ngi_list_t *d = (ngi_list_t *)w->data;
    ng_theme *t = &a->theme;
    int rh = ngi_item_h(a, w->font), i, first, last, sbw = (d->sb.range > d->sb.page) ? t->scrollbar_w : 0;
    d->sb.range = d->n * rh; d->sb.page = w->h - 2; ngi_sb_clamp(&d->sb);
    ngi_view_frame(w, a);
    first = d->sb.pos / rh; last = ngi_mini(d->n - 1, (d->sb.pos + w->h) / rh);
    ng_push_clip(a, 1, 1, w->w - 2, w->h - 2);
    for (i = first; i <= last; i++) {
        int y = 1 + i * rh - d->sb.pos;
        int hover = (w->flags & NGF_HOVER) && a->my - 0 >= 0 && 0;
        ng_color tc = ngi_fgc(w);
        (void)hover;
        if (d->sel[i]) {
            ng_fill_rect(a, 1, y, w->w - 2 - sbw, rh, (w->flags & NGF_FOCUS) ? t->selection : ng_color_mix(t->selection, t->input_bg, .5f));
            tc = t->selection_fg;
        } else if (i % 2) ng_fill_rect(a, 1, y, w->w - 2 - sbw, rh, ng_color_alpha(t->panel_alt, 90));
        if ((w->flags & NGF_FOCUS) && i == d->cur && !d->sel[i]) ng_draw_rect(a, 1, y, w->w - 2 - sbw, rh, ng_color_alpha(t->accent, 160));
        ng_draw_text(a, 8, y + (rh - a->fh[w->font]) / 2, d->it[i], tc, w->font);
    }
    ng_pop_clip(a);
    ngi_view_sb_draw(w, a, &d->sb);
    ngi_view_border(w, a);
}
static void ngi_list_select(ng_widget *w, int idx, int mods) {
    ngi_list_t *d = (ngi_list_t *)w->data;
    int i;
    if (idx < 0 || idx >= d->n) return;
    if (d->multi && (mods & NG_MOD_CTRL)) d->sel[idx] = !d->sel[idx];
    else if (d->multi && (mods & NG_MOD_SHIFT)) {
        int lo = ngi_mini(d->anchor, idx), hi = ngi_maxi(d->anchor, idx);
        for (i = 0; i < d->n; i++) d->sel[i] = (i >= lo && i <= hi);
    } else { for (i = 0; i < d->n; i++) d->sel[i] = 0; d->sel[idx] = 1; }
    if (!(mods & NG_MOD_SHIFT) || !d->multi) d->anchor = idx;
    d->cur = idx;
    ngi_fire_change(w);
}
static int ngi_list_event(ng_widget *w, ng_app *a, const ng_event *ev) {
    ngi_list_t *d = (ngi_list_t *)w->data;
    int rh = ngi_item_h(a, w->font), r;
    if (ev->type == NG_EV_MOUSE_DOWN || ev->type == NG_EV_MOUSE_MOVE || ev->type == NG_EV_MOUSE_UP) {
        r = ngi_view_sb_event(w, a, &d->sb, ev);
        if (r) return 1;
    }
    switch (ev->type) {
    case NG_EV_MOUSE_DOWN:
        if (ev->button == NG_MOUSE_LEFT || ev->button == NG_MOUSE_RIGHT) {
            int idx = (ev->y - 1 + d->sb.pos) / rh;
            if (idx >= 0 && idx < d->n) { ngi_list_select(w, idx, ev->mods); if (ev->clicks == 2) ngi_fire(w); }
            return 1;
        }
        return 0;
    case NG_EV_WHEEL: d->sb.pos -= ev->dy * rh * 3; ngi_sb_clamp(&d->sb); return 1;
    case NG_EV_KEY_DOWN: {
        int c = d->cur < 0 ? 0 : d->cur, page = ngi_maxi(1, (w->h - 2) / rh - 1);
        switch (ev->key) {
            case NG_KEY_UP: c = d->cur < 0 ? 0 : c - 1; break;
            case NG_KEY_DOWN: c = d->cur < 0 ? 0 : c + 1; break;
            case NG_KEY_PAGEUP: c -= page; break;
            case NG_KEY_PAGEDOWN: c += page; break;
            case NG_KEY_HOME: c = 0; break;
            case NG_KEY_END: c = d->n - 1; break;
            case NG_KEY_ENTER: ngi_fire(w); return 1;
            case 'A': if ((ev->mods & NG_MOD_CTRL) && d->multi) { int i; for (i = 0; i < d->n; i++) d->sel[i] = 1; ngi_fire_change(w); return 1; } return 0;
            default: return 0;
        }
        c = ngi_clampi(c, 0, d->n - 1);
        ngi_list_select(w, c, ev->mods);
        ngi_sb_ensure_visible(&d->sb, c * rh, rh);
        return 1; }
    default: return 0;
    }
}
static void ngi_list_destroy(ng_widget *w) {
    ngi_list_t *d = (ngi_list_t *)w->data; int i;
    for (i = 0; i < d->n; i++) NG_FREE(d->it[i]);
    if (d->it) NG_FREE(d->it);
    if (d->sel) NG_FREE(d->sel);
}
static const ng_class ngc_list = { "listbox", NGC_FOCUSABLE, ngi_list_draw, ngi_list_event, ngi_list_measure, NULL, ngi_list_destroy };
NGAPI ng_widget *ng_listbox(ng_widget *parent) {
    ng_widget *w = ngi_alloc(parent->app, parent, NG_W_LISTBOX, &ngc_list, sizeof(ngi_list_t));
    ((ngi_list_t *)w->data)->cur = -1;
    return w;
}
NGAPI void ng_listbox_insert(ng_widget *w, int index, const char *item) {
    ngi_list_t *d = (ngi_list_t *)w->data;
    ngi_list_reserve(d);
    index = ngi_clampi(index, 0, d->n);
    memmove(d->it + index + 1, d->it + index, sizeof(char *) * (size_t)(d->n - index));
    memmove(d->sel + index + 1, d->sel + index, (size_t)(d->n - index));
    d->it[index] = ngi_strdup(item ? item : ""); d->sel[index] = 0; d->n++;
    ngi_dirty(w->app);
}
NGAPI int ng_listbox_add(ng_widget *w, const char *item) { ng_listbox_insert(w, ((ngi_list_t *)w->data)->n, item); return ((ngi_list_t *)w->data)->n - 1; }
NGAPI void ng_listbox_remove(ng_widget *w, int index) {
    ngi_list_t *d = (ngi_list_t *)w->data;
    if (index < 0 || index >= d->n) return;
    NG_FREE(d->it[index]);
    memmove(d->it + index, d->it + index + 1, sizeof(char *) * (size_t)(d->n - index - 1));
    memmove(d->sel + index, d->sel + index + 1, (size_t)(d->n - index - 1));
    d->n--; if (d->cur >= d->n) d->cur = d->n - 1;
    ngi_dirty(w->app);
}
NGAPI void ng_listbox_clear(ng_widget *w) {
    ngi_list_t *d = (ngi_list_t *)w->data; int i;
    for (i = 0; i < d->n; i++) NG_FREE(d->it[i]);
    d->n = 0; d->cur = -1; d->sb.pos = 0; ngi_dirty(w->app);
}
NGAPI int ng_listbox_count(const ng_widget *w) { return ((ngi_list_t *)w->data)->n; }
NGAPI const char *ng_listbox_get(const ng_widget *w, int i) { ngi_list_t *d = (ngi_list_t *)w->data; return (i >= 0 && i < d->n) ? d->it[i] : NULL; }
NGAPI int ng_listbox_selected(const ng_widget *w) { ngi_list_t *d = (ngi_list_t *)w->data; int i; for (i = 0; i < d->n; i++) if (d->sel[i]) return i; return -1; }
NGAPI int ng_listbox_is_selected(const ng_widget *w, int i) { ngi_list_t *d = (ngi_list_t *)w->data; return i >= 0 && i < d->n && d->sel[i]; }
NGAPI void ng_listbox_select(ng_widget *w, int index) {
    ngi_list_t *d = (ngi_list_t *)w->data; int i;
    for (i = 0; i < d->n; i++) d->sel[i] = 0;
    if (index >= 0 && index < d->n) { d->sel[index] = 1; d->cur = d->anchor = index; ngi_sb_ensure_visible(&d->sb, index * ngi_item_h(w->app, w->font), ngi_item_h(w->app, w->font)); }
    ngi_dirty(w->app);
}
NGAPI void ng_listbox_set_multi(ng_widget *w, int multi) { ((ngi_list_t *)w->data)->multi = multi; }

/* ------------------------------------------------------------------------ */
/*  Combobox                                                                 */
/* ------------------------------------------------------------------------ */

typedef struct { char **it; int n, cap, sel; } ngi_combo_t;

static void ngi_combo_measure(ng_widget *w, ng_app *a, int *pw, int *ph) {
    ngi_combo_t *d = (ngi_combo_t *)w->data; int i, mw = 80;
    for (i = 0; i < d->n; i++) mw = ngi_maxi(mw, ng_text_width(a, d->it[i], w->font));
    *pw = mw + 40; *ph = ngi_row_h(a);
}
static void ngi_combo_draw(ng_widget *w, ng_app *a) {
    ngi_combo_t *d = (ngi_combo_t *)w->data;
    ng_theme *t = &a->theme;
    int hover = (w->flags & NGF_HOVER) != 0, th = a->fh[w->font];
    ng_fill_round_rect(a, 0, 0, w->w, w->h, t->radius, (w->flags & NGF_DISABLED) ? t->panel_alt : (hover ? t->hover : t->panel));
    ng_draw_round_rect(a, 0, 0, w->w, w->h, t->radius, (w->flags & NGF_FOCUS) ? t->accent : t->border);
    ng_push_clip(a, 6, 0, w->w - 26, w->h);
    if (d->sel >= 0 && d->sel < d->n) ng_draw_text(a, 8, (w->h - th) / 2, d->it[d->sel], ngi_fgc(w), w->font);
    ng_pop_clip(a);
    ng_draw_arrow(a, w->w - 13, w->h / 2, 4, NG_BOTTOM, (w->flags & NGF_DISABLED) ? t->fg_disabled : t->fg_dim);
}
static void ngi_combo_pick(ng_widget *menu, void *ud) {
    ng_widget *w = (ng_widget *)ng_get_userdata(menu);
    ngi_combo_t *d;
    if (!w) return;
    d = (ngi_combo_t *)w->data;
    d->sel = (int)(intptr_t)ud;
    ngi_fire_both(w);
    ngi_dirty(w->app);
}
static void ngi_combo_open(ng_widget *w) {
    ngi_combo_t *d = (ngi_combo_t *)w->data;
    ng_widget *m; int i, ax, ay;
    if (!d->n) return;
    m = ng_menu(w->app);
    ngi_menu_autofree(m);
    ng_set_userdata(m, w);
    for (i = 0; i < d->n; i++) { ng_menu_add(m, d->it[i], ngi_combo_pick, (void *)(intptr_t)i); if (i == d->sel) ng_menu_set_icon(m, i, NG_ICON_CHECK); }
    ngi_menu_min_width(m, w->w);
    ngi_abs_pos(w, &ax, &ay);
    ngi_menu_popup_at(m, ax, ay + w->h + 1);
}
static int ngi_combo_event(ng_widget *w, ng_app *a, const ng_event *ev) {
    ngi_combo_t *d = (ngi_combo_t *)w->data; (void)a;
    if (ev->type == NG_EV_MOUSE_DOWN && ev->button == NG_MOUSE_LEFT) { ngi_combo_open(w); return 1; }
    if (ev->type == NG_EV_KEY_DOWN) {
        if (ev->key == NG_KEY_SPACE || ev->key == NG_KEY_ENTER) { ngi_combo_open(w); return 1; }
        if (ev->key == NG_KEY_UP && d->sel > 0) { d->sel--; ngi_fire_both(w); return 1; }
        if (ev->key == NG_KEY_DOWN && d->sel < d->n - 1) { d->sel++; ngi_fire_both(w); return 1; }
    }
    if (ev->type == NG_EV_WHEEL) {
        int s = d->sel - (ev->dy > 0 ? 1 : -1);
        if (s >= 0 && s < d->n) { d->sel = s; ngi_fire_both(w); }
        return 1;
    }
    return 0;
}
static void ngi_combo_destroy(ng_widget *w) {
    ngi_combo_t *d = (ngi_combo_t *)w->data; int i;
    for (i = 0; i < d->n; i++) NG_FREE(d->it[i]);
    if (d->it) NG_FREE(d->it);
}
static const ng_class ngc_combo = { "combobox", NGC_FOCUSABLE, ngi_combo_draw, ngi_combo_event, ngi_combo_measure, NULL, ngi_combo_destroy };
NGAPI ng_widget *ng_combobox(ng_widget *parent) {
    ng_widget *w = ngi_alloc(parent->app, parent, NG_W_COMBOBOX, &ngc_combo, sizeof(ngi_combo_t));
    ((ngi_combo_t *)w->data)->sel = -1;
    return w;
}
NGAPI int ng_combobox_add(ng_widget *w, const char *item) {
    ngi_combo_t *d = (ngi_combo_t *)w->data;
    NGI_GROW(d->it, d->n, d->cap, char *);
    d->it[d->n++] = ngi_strdup(item ? item : "");
    if (d->sel < 0) d->sel = 0;
    ngi_dirty_layout(w->app);
    return d->n - 1;
}
NGAPI void ng_combobox_clear(ng_widget *w) {
    ngi_combo_t *d = (ngi_combo_t *)w->data; int i;
    for (i = 0; i < d->n; i++) NG_FREE(d->it[i]);
    d->n = 0; d->sel = -1; ngi_dirty_layout(w->app);
}
NGAPI int ng_combobox_selected(const ng_widget *w) { return ((ngi_combo_t *)w->data)->sel; }
NGAPI void ng_combobox_select(ng_widget *w, int i) { ngi_combo_t *d = (ngi_combo_t *)w->data; if (i >= 0 && i < d->n) { d->sel = i; ngi_dirty(w->app); } }
NGAPI int ng_combobox_count(const ng_widget *w) { return ((ngi_combo_t *)w->data)->n; }
static const char *ngi_combo_text(const ng_widget *w) {
    ngi_combo_t *d = (ngi_combo_t *)w->data;
    return (d->sel >= 0 && d->sel < d->n) ? d->it[d->sel] : "";
}

/* ------------------------------------------------------------------------ */
/*  Table (multi-column list view with sortable, resizable columns)         */
/* ------------------------------------------------------------------------ */

#define NGI_TBL_COLS 16
typedef struct { char *c[NGI_TBL_COLS]; } ngi_trow;
typedef struct {
    char *title[NGI_TBL_COLS]; int width[NGI_TBL_COLS]; int ncols;
    ngi_trow *rows; int nrows, crows;
    int sel, sort_col, sort_asc, resizing, resize_x, resize_w;
    ngi_sb sb, hs;
} ngi_table_t;

static int ngi_tbl_head_h(ng_app *a) { return a->fh[NG_FONT_BOLD] + 10; }
static int ngi_tbl_total_w(ngi_table_t *d) { int i, s = 0; for (i = 0; i < d->ncols; i++) s += d->width[i]; return s; }
static void ngi_table_measure(ng_widget *w, ng_app *a, int *pw, int *ph) { (void)w; *pw = 320; *ph = ngi_tbl_head_h(a) + ngi_item_h(a, w->font) * 6 + 2; }
static void ngi_table_draw(ng_widget *w, ng_app *a) {
    ngi_table_t *d = (ngi_table_t *)w->data;
    ng_theme *t = &a->theme;
    int hh = ngi_tbl_head_h(a), rh = ngi_item_h(a, w->font), i, c, x, sbw, hsh;
    int vw, vh;
    d->sb.range = d->nrows * rh; d->hs.horiz = 1;
    d->hs.range = ngi_tbl_total_w(d);
    sbw = (d->sb.range > w->h - 2 - hh) ? t->scrollbar_w : 0;
    d->hs.page = w->w - 2 - sbw;
    hsh = d->hs.range > d->hs.page ? t->scrollbar_w : 0;
    d->sb.page = w->h - 2 - hh - hsh;
    sbw = (d->sb.range > d->sb.page) ? t->scrollbar_w : 0;
    d->hs.page = w->w - 2 - sbw;
    ngi_sb_clamp(&d->sb); ngi_sb_clamp(&d->hs);
    vw = w->w - 2 - sbw; vh = d->sb.page;
    ngi_view_frame(w, a);
    ng_push_clip(a, 1, 1, vw, w->h - 2);
    /* rows */
    ng_push_clip(a, 1, 1 + hh, vw, vh);
    for (i = ngi_maxi(0, d->sb.pos / rh); i < d->nrows; i++) {
        int y = 1 + hh + i * rh - d->sb.pos;
        ng_color tc = ngi_fgc(w);
        if (y > w->h) break;
        if (i == d->sel) { ng_fill_rect(a, 1, y, ngi_maxi(vw, d->hs.range), rh, (w->flags & NGF_FOCUS) ? t->selection : ng_color_mix(t->selection, t->input_bg, .5f)); tc = t->selection_fg; }
        else if (i % 2) ng_fill_rect(a, 1, y, ngi_maxi(vw, d->hs.range), rh, ng_color_alpha(t->panel_alt, 110));
        x = 1 - d->hs.pos;
        for (c = 0; c < d->ncols; c++) {
            ng_push_clip(a, x, y, d->width[c] - 4, rh);
            ng_draw_text(a, x + 8, y + (rh - a->fh[w->font]) / 2, d->rows[i].c[c] ? d->rows[i].c[c] : "", tc, w->font);
            ng_pop_clip(a);
            x += d->width[c];
        }
    }
    ng_pop_clip(a);
    /* header */
    ng_fill_rect(a, 1, 1, vw, hh, t->header);
    ng_fill_rect(a, 1, hh, vw, 1, t->border);
    x = 1 - d->hs.pos;
    for (c = 0; c < d->ncols; c++) {
        ng_push_clip(a, x, 1, d->width[c], hh);
        ng_draw_text(a, x + 8, 1 + (hh - a->fh[NG_FONT_BOLD]) / 2, d->title[c] ? d->title[c] : "", t->fg, NG_FONT_BOLD);
        if (d->sort_col == c) ng_draw_arrow(a, x + d->width[c] - 14, 1 + hh / 2, 3, d->sort_asc ? NG_TOP : NG_BOTTOM, t->fg_dim);
        ng_pop_clip(a);
        ng_fill_rect(a, x + d->width[c] - 1, 4, 1, hh - 7, t->border);
        x += d->width[c];
    }
    ng_pop_clip(a);
    ngi_view_sb_draw(w, a, &d->sb);
    if (hsh) ngi_sb_draw(a, &d->hs, 1, w->h - 1 - t->scrollbar_w, vw, t->scrollbar_w, 0);
    ngi_view_border(w, a);
}
static ngi_table_t *ngi_sort_ctx;
static int ngi_row_cmp(const void *pa, const void *pb) {
    const ngi_trow *ra = (const ngi_trow *)pa, *rb = (const ngi_trow *)pb;
    const char *sa = ra->c[ngi_sort_ctx->sort_col] ? ra->c[ngi_sort_ctx->sort_col] : "";
    const char *sb = rb->c[ngi_sort_ctx->sort_col] ? rb->c[ngi_sort_ctx->sort_col] : "";
    char *ea, *eb; double va = strtod(sa, &ea), vb = strtod(sb, &eb);
    int r;
    if (*sa && *sb && !*ea && !*eb) r = va < vb ? -1 : (va > vb ? 1 : 0);
    else r = ngi_stricmp(sa, sb);
    return ngi_sort_ctx->sort_asc ? r : -r;
}
NGAPI void ng_table_sort(ng_widget *w, int col, int asc) {
    ngi_table_t *d = (ngi_table_t *)w->data;
    ngi_trow *selrow = (d->sel >= 0 && d->sel < d->nrows) ? &d->rows[d->sel] : NULL;
    char *keep[NGI_TBL_COLS]; int i, newsel = -1;
    if (col < 0 || col >= d->ncols || d->nrows < 2) { d->sort_col = col; d->sort_asc = asc; return; }
    if (selrow) memcpy(keep, selrow->c, sizeof keep);
    d->sort_col = col; d->sort_asc = asc;
    ngi_sort_ctx = d;
    qsort(d->rows, (size_t)d->nrows, sizeof(ngi_trow), ngi_row_cmp);
    if (selrow) for (i = 0; i < d->nrows; i++) if (d->rows[i].c[0] == keep[0] && d->rows[i].c[1] == keep[1]) newsel = i;
    d->sel = newsel;
    ngi_dirty(w->app);
}
static int ngi_table_event(ng_widget *w, ng_app *a, const ng_event *ev) {
    ngi_table_t *d = (ngi_table_t *)w->data;
    int hh = ngi_tbl_head_h(a), rh = ngi_item_h(a, w->font), sbw = a->theme.scrollbar_w, r;
    int hsh = d->hs.range > d->hs.page ? sbw : 0;
    if (ev->type == NG_EV_MOUSE_MOVE && d->resizing >= 0 && (w->flags & NGF_PRESSED)) {
        d->width[d->resizing] = ngi_maxi(30, d->resize_w + ev->x - d->resize_x);
        return 1;
    }
    if (ev->type == NG_EV_MOUSE_DOWN || ev->type == NG_EV_MOUSE_MOVE || ev->type == NG_EV_MOUSE_UP) {
        r = ngi_view_sb_event(w, a, &d->sb, ev);
        if (!r && hsh) r = ngi_sb_event(&d->hs, ev, 1, w->h - 1 - sbw, w->w - 2, sbw);
        if (r) return 1;
    }
    switch (ev->type) {
    case NG_EV_MOUSE_MOVE: {
        int x = 1 - d->hs.pos, c;
        if (ev->y < 1 + hh) for (c = 0; c < d->ncols; c++) { x += d->width[c]; if (abs(ev->x - x) <= 3) { a->cursor_req = NG_CURSOR_HRESIZE; break; } }
        return 0; }
    case NG_EV_MOUSE_DOWN:
        if (ev->button != NG_MOUSE_LEFT) return 0;
        if (ev->y < 1 + hh) {
            int x = 1 - d->hs.pos, c;
            for (c = 0; c < d->ncols; c++) {
                x += d->width[c];
                if (abs(ev->x - x) <= 3) { d->resizing = c; d->resize_x = ev->x; d->resize_w = d->width[c]; w->flags |= NGF_PRESSED; return 1; }
                if (ev->x < x) { ng_table_sort(w, c, d->sort_col == c ? !d->sort_asc : 1); return 1; }
            }
            return 1;
        } else {
            int idx = (ev->y - 1 - hh + d->sb.pos) / rh;
            if (idx >= 0 && idx < d->nrows) { d->sel = idx; ngi_fire_change(w); if (ev->clicks == 2) ngi_fire(w); }
            return 1;
        }
    case NG_EV_MOUSE_UP:
        if (d->resizing >= 0) { d->resizing = -1; w->flags &= ~NGF_PRESSED; return 1; }
        return 0;
    case NG_EV_WHEEL:
        if (ev->mods & NG_MOD_SHIFT) { d->hs.pos -= ev->dy * 40; ngi_sb_clamp(&d->hs); }
        else { d->sb.pos -= ev->dy * rh * 3; ngi_sb_clamp(&d->sb); }
        return 1;
    case NG_EV_KEY_DOWN: {
        int c = d->sel;
        if (ev->key == NG_KEY_UP) c = c < 0 ? 0 : c - 1;
        else if (ev->key == NG_KEY_DOWN) c = c < 0 ? 0 : c + 1;
        else if (ev->key == NG_KEY_HOME) c = 0;
        else if (ev->key == NG_KEY_END) c = d->nrows - 1;
        else if (ev->key == NG_KEY_ENTER) { ngi_fire(w); return 1; }
        else return 0;
        c = ngi_clampi(c, 0, d->nrows - 1);
        if (c != d->sel) { d->sel = c; ngi_fire_change(w); }
        ngi_sb_ensure_visible(&d->sb, c * rh, rh);
        return 1; }
    default: return 0;
    }
}
static void ngi_table_destroy(ng_widget *w) {
    ngi_table_t *d = (ngi_table_t *)w->data; int i, c;
    for (c = 0; c < d->ncols; c++) if (d->title[c]) NG_FREE(d->title[c]);
    for (i = 0; i < d->nrows; i++) for (c = 0; c < NGI_TBL_COLS; c++) if (d->rows[i].c[c]) NG_FREE(d->rows[i].c[c]);
    if (d->rows) NG_FREE(d->rows);
}
static const ng_class ngc_table = { "table", NGC_FOCUSABLE, ngi_table_draw, ngi_table_event, ngi_table_measure, NULL, ngi_table_destroy };
NGAPI ng_widget *ng_table(ng_widget *parent) {
    ng_widget *w = ngi_alloc(parent->app, parent, NG_W_TABLE, &ngc_table, sizeof(ngi_table_t));
    ngi_table_t *d = (ngi_table_t *)w->data;
    d->sel = -1; d->sort_col = -1; d->sort_asc = 1; d->resizing = -1; d->hs.horiz = 1;
    return w;
}
NGAPI int ng_table_column(ng_widget *w, const char *title, int width) {
    ngi_table_t *d = (ngi_table_t *)w->data;
    if (d->ncols >= NGI_TBL_COLS) return -1;
    d->title[d->ncols] = ngi_strdup(title ? title : ""); d->width[d->ncols] = width > 0 ? width : 100;
    ngi_dirty(w->app);
    return d->ncols++;
}
NGAPI int ng_table_add_row(ng_widget *w, const char *const *cells) {
    ngi_table_t *d = (ngi_table_t *)w->data; int c;
    NGI_GROW(d->rows, d->nrows, d->crows, ngi_trow);
    memset(&d->rows[d->nrows], 0, sizeof(ngi_trow));
    for (c = 0; c < d->ncols; c++) d->rows[d->nrows].c[c] = ngi_strdup(cells && cells[c] ? cells[c] : "");
    ngi_dirty(w->app);
    return d->nrows++;
}
NGAPI void ng_table_set_cell(ng_widget *w, int row, int col, const char *text) {
    ngi_table_t *d = (ngi_table_t *)w->data;
    if (row < 0 || row >= d->nrows || col < 0 || col >= d->ncols) return;
    ngi_set_str(&d->rows[row].c[col], text ? text : ""); ngi_dirty(w->app);
}
NGAPI const char *ng_table_get_cell(const ng_widget *w, int row, int col) {
    ngi_table_t *d = (ngi_table_t *)w->data;
    if (row < 0 || row >= d->nrows || col < 0 || col >= d->ncols) return "";
    return d->rows[row].c[col] ? d->rows[row].c[col] : "";
}
NGAPI void ng_table_clear(ng_widget *w) {
    ngi_table_t *d = (ngi_table_t *)w->data; int i, c;
    for (i = 0; i < d->nrows; i++) for (c = 0; c < NGI_TBL_COLS; c++) if (d->rows[i].c[c]) { NG_FREE(d->rows[i].c[c]); d->rows[i].c[c] = NULL; }
    d->nrows = 0; d->sel = -1; d->sb.pos = 0; ngi_dirty(w->app);
}
NGAPI int ng_table_rows(const ng_widget *w) { return ((ngi_table_t *)w->data)->nrows; }
NGAPI int ng_table_selected(const ng_widget *w) { return ((ngi_table_t *)w->data)->sel; }
NGAPI void ng_table_select(ng_widget *w, int row) {
    ngi_table_t *d = (ngi_table_t *)w->data;
    d->sel = (row >= 0 && row < d->nrows) ? row : -1;
    if (d->sel >= 0) ngi_sb_ensure_visible(&d->sb, d->sel * ngi_item_h(w->app, w->font), ngi_item_h(w->app, w->font));
    ngi_dirty(w->app);
}

/* ------------------------------------------------------------------------ */
/*  Treeview                                                                 */
/* ------------------------------------------------------------------------ */

struct ng_tnode {
    char *text; int icon, expanded; void *user;
    ng_tnode *parent, *first, *last, *next, *prev;
};
typedef struct { ng_tnode root; ng_tnode *sel; ng_tnode **vis; int nvis, cvis, total; ngi_sb sb; } ngi_tree_t;

static void ngi_tree_collect(ngi_tree_t *d, ng_tnode *n, int depth_unused) {
    ng_tnode *c; (void)depth_unused;
    for (c = n->first; c; c = c->next) {
        NGI_GROW(d->vis, d->nvis, d->cvis, ng_tnode *);
        d->vis[d->nvis++] = c;
        if (c->expanded && c->first) ngi_tree_collect(d, c, 0);
    }
}
static void ngi_tree_refresh(ngi_tree_t *d) { d->nvis = 0; ngi_tree_collect(d, &d->root, 0); }
static int ngi_tnode_depth(ng_tnode *n) { int k = 0; while (n->parent && n->parent->parent) { k++; n = n->parent; } return k; }
static void ngi_tree_measure(ng_widget *w, ng_app *a, int *pw, int *ph) { (void)w; *pw = 200; *ph = ngi_item_h(a, w->font) * 8 + 2; }
static void ngi_tree_draw(ng_widget *w, ng_app *a) {
    ngi_tree_t *d = (ngi_tree_t *)w->data;
    ng_theme *t = &a->theme;
    int rh = ngi_item_h(a, w->font), i, sbw, isz = ngi_maxi(14, rh - 6);
    ngi_tree_refresh(d);
    d->sb.range = d->nvis * rh; d->sb.page = w->h - 2; ngi_sb_clamp(&d->sb);
    sbw = d->sb.range > d->sb.page ? t->scrollbar_w : 0;
    ngi_view_frame(w, a);
    ng_push_clip(a, 1, 1, w->w - 2, w->h - 2);
    for (i = ngi_maxi(0, d->sb.pos / rh); i < d->nvis; i++) {
        ng_tnode *n = d->vis[i];
        int y = 1 + i * rh - d->sb.pos, x = 6 + ngi_tnode_depth(n) * 18, sel = n == d->sel;
        ng_color tc = ngi_fgc(w);
        if (y > w->h) break;
        if (sel) { ng_fill_rect(a, 1, y, w->w - 2 - sbw, rh, (w->flags & NGF_FOCUS) ? t->selection : ng_color_mix(t->selection, t->input_bg, .5f)); tc = t->selection_fg; }
        if (n->first) ng_draw_arrow(a, x + 5, y + rh / 2, 3, n->expanded ? NG_BOTTOM : NG_RIGHT, sel ? t->selection_fg : t->fg_dim);
        ng_draw_icon(a, n->icon ? n->icon : (n->first ? NG_ICON_FOLDER : NG_ICON_FILE), x + 14, y + (rh - isz) / 2, isz,
                     sel ? t->selection_fg : (n->first ? t->warning : t->fg_dim));
        ng_draw_text(a, x + 14 + isz + 6, y + (rh - a->fh[w->font]) / 2, n->text, tc, w->font);
    }
    ng_pop_clip(a);
    ngi_view_sb_draw(w, a, &d->sb);
    ngi_view_border(w, a);
}
static void ngi_tree_select_node(ng_widget *w, ng_tnode *n) {
    ngi_tree_t *d = (ngi_tree_t *)w->data;
    if (d->sel == n) return;
    d->sel = n; ngi_fire_change(w); ngi_dirty(w->app);
}
static int ngi_tree_event(ng_widget *w, ng_app *a, const ng_event *ev) {
    ngi_tree_t *d = (ngi_tree_t *)w->data;
    int rh = ngi_item_h(a, w->font), idx;
    if (ev->type == NG_EV_MOUSE_DOWN || ev->type == NG_EV_MOUSE_MOVE || ev->type == NG_EV_MOUSE_UP)
        if (ngi_view_sb_event(w, a, &d->sb, ev)) return 1;
    switch (ev->type) {
    case NG_EV_MOUSE_DOWN:
        if (ev->button != NG_MOUSE_LEFT) return 0;
        idx = (ev->y - 1 + d->sb.pos) / rh;
        if (idx >= 0 && idx < d->nvis) {
            ng_tnode *n = d->vis[idx];
            int x = 6 + ngi_tnode_depth(n) * 18;
            if (n->first && ev->x >= x - 2 && ev->x < x + 13) n->expanded = !n->expanded;
            else if (ev->clicks == 2) { if (n->first) n->expanded = !n->expanded; ngi_tree_select_node(w, n); ngi_fire(w); }
            else ngi_tree_select_node(w, n);
        }
        return 1;
    case NG_EV_WHEEL: d->sb.pos -= ev->dy * rh * 3; ngi_sb_clamp(&d->sb); return 1;
    case NG_EV_KEY_DOWN: {
        int cur = -1, i;
        ngi_tree_refresh(d);
        for (i = 0; i < d->nvis; i++) if (d->vis[i] == d->sel) cur = i;
        switch (ev->key) {
            case NG_KEY_UP: cur = cur < 0 ? 0 : cur - 1; break;
            case NG_KEY_DOWN: cur = cur < 0 ? 0 : cur + 1; break;
            case NG_KEY_HOME: cur = 0; break;
            case NG_KEY_END: cur = d->nvis - 1; break;
            case NG_KEY_RIGHT:
                if (d->sel && d->sel->first) { if (!d->sel->expanded) d->sel->expanded = 1; else cur++; } break;
            case NG_KEY_LEFT:
                if (d->sel && d->sel->first && d->sel->expanded) d->sel->expanded = 0;
                else if (d->sel && d->sel->parent && d->sel->parent->parent) { for (i = 0; i < d->nvis; i++) if (d->vis[i] == d->sel->parent) cur = i; }
                break;
            case NG_KEY_ENTER: if (d->sel) { if (d->sel->first) d->sel->expanded = !d->sel->expanded; ngi_fire(w); } return 1;
            default: return 0;
        }
        ngi_tree_refresh(d);
        cur = ngi_clampi(cur, 0, d->nvis - 1);
        if (d->nvis) { ngi_tree_select_node(w, d->vis[cur]); ngi_sb_ensure_visible(&d->sb, cur * rh, rh); }
        return 1; }
    default: return 0;
    }
}
static void ngi_tnode_free(ng_tnode *n) {
    while (n->first) { ng_tnode *c = n->first; n->first = c->next; ngi_tnode_free(c); }
    if (n->text) NG_FREE(n->text);
    NG_FREE(n);
}
static void ngi_tree_destroy(ng_widget *w) {
    ngi_tree_t *d = (ngi_tree_t *)w->data;
    while (d->root.first) { ng_tnode *c = d->root.first; d->root.first = c->next; ngi_tnode_free(c); }
    if (d->vis) NG_FREE(d->vis);
}
static const ng_class ngc_tree = { "treeview", NGC_FOCUSABLE, ngi_tree_draw, ngi_tree_event, ngi_tree_measure, NULL, ngi_tree_destroy };
NGAPI ng_widget *ng_treeview(ng_widget *parent) { return ngi_alloc(parent->app, parent, NG_W_TREEVIEW, &ngc_tree, sizeof(ngi_tree_t)); }
NGAPI ng_tnode *ng_tree_add(ng_widget *tv, ng_tnode *parent, const char *text, int icon) {
    ngi_tree_t *d = (ngi_tree_t *)tv->data;
    ng_tnode *n = (ng_tnode *)NG_MALLOC(sizeof(ng_tnode));
    memset(n, 0, sizeof(*n));
    n->text = ngi_strdup(text ? text : ""); n->icon = icon;
    if (!parent) parent = &d->root;
    n->parent = parent; n->prev = parent->last;
    if (parent->last) parent->last->next = n; else parent->first = n;
    parent->last = n;
    d->total++;
    ngi_dirty(tv->app);
    return n;
}
static int ngi_tnode_count(ng_tnode *n) { int k = 1; ng_tnode *c; for (c = n->first; c; c = c->next) k += ngi_tnode_count(c); return k; }
static int ngi_tnode_contains(ng_tnode *n, ng_tnode *x) { for (; x; x = x->parent) if (x == n) return 1; return 0; }
NGAPI void ng_tree_remove(ng_widget *tv, ng_tnode *n) {
    ngi_tree_t *d = (ngi_tree_t *)tv->data;
    if (!n || !n->parent) return;
    if (ngi_tnode_contains(n, d->sel)) d->sel = NULL;
    d->total -= ngi_tnode_count(n);
    if (n->prev) n->prev->next = n->next; else n->parent->first = n->next;
    if (n->next) n->next->prev = n->prev; else n->parent->last = n->prev;
    ngi_tnode_free(n);
    ngi_dirty(tv->app);
}
NGAPI void ng_tree_clear(ng_widget *tv) {
    ngi_tree_t *d = (ngi_tree_t *)tv->data;
    while (d->root.first) { ng_tnode *c = d->root.first; d->root.first = c->next; ngi_tnode_free(c); }
    d->root.last = NULL; d->sel = NULL; d->total = 0; d->sb.pos = 0; ngi_dirty(tv->app);
}
NGAPI void ng_tree_set_expanded(ng_widget *tv, ng_tnode *n, int e) { n->expanded = e; ngi_dirty(tv->app); }
NGAPI void ng_tree_select(ng_widget *tv, ng_tnode *n) {
    ng_tnode *p;
    for (p = n ? n->parent : NULL; p; p = p->parent) p->expanded = 1;
    ((ngi_tree_t *)tv->data)->sel = n; ngi_dirty(tv->app);
}
NGAPI ng_tnode *ng_tree_selected(const ng_widget *tv) { return ((ngi_tree_t *)tv->data)->sel; }
NGAPI const char *ng_tree_node_text(const ng_tnode *n) { return n->text; }
NGAPI void ng_tree_node_set_text(ng_tnode *n, const char *t) { ngi_set_str(&n->text, t); }
NGAPI void ng_tree_node_set_userdata(ng_tnode *n, void *p) { n->user = p; }
NGAPI void *ng_tree_node_userdata(const ng_tnode *n) { return n->user; }
NGAPI ng_tnode *ng_tree_node_parent(const ng_tnode *n) { return (n->parent && n->parent->parent) ? n->parent : NULL; }
NGAPI int ng_tree_count(const ng_widget *tv) { return ((ngi_tree_t *)tv->data)->total; }

/* ------------------------------------------------------------------------ */
/*  Notebook (tabs)                                                          */
/* ------------------------------------------------------------------------ */

typedef struct { int sel, hot; } ngi_nb_t;

static int ngi_nb_head(ng_app *a) { return a->fh[NG_FONT_NORMAL] + 16; }
static int ngi_nb_count(ng_widget *w) { int n = 0; ng_widget *c; for (c = w->first; c; c = c->next) n++; return n; }
static ng_widget *ngi_nb_page(ng_widget *w, int i) { ng_widget *c = w->first; while (c && i-- > 0) c = c->next; return c; }
static int ngi_nb_tab_w(ng_app *a, ng_widget *page) { return ng_text_width(a, page->text, NG_FONT_NORMAL) + 30; }

static void ngi_nb_measure(ng_widget *w, ng_app *a, int *pw, int *ph) {
    ng_widget *c; int mw = 0, mh = 0, tw = 0;
    for (c = w->first; c; c = c->next) {
        int cw, ch; ngi_pref(c, &cw, &ch);
        if (cw > mw) { mw = cw; } if (ch > mh) mh = ch;
        tw += ngi_nb_tab_w(a, c);
    }
    *pw = ngi_maxi(mw + 2, tw); *ph = mh + ngi_nb_head(a) + 2;
}
static void ngi_nb_layout(ng_widget *w, ng_app *a) {
    ngi_nb_t *d = (ngi_nb_t *)w->data;
    ng_widget *c; int i = 0, hh = ngi_nb_head(a);
    for (c = w->first; c; c = c->next, i++) {
        c->x = 1; c->y = hh + 1; c->w = ngi_maxi(0, w->w - 2); c->h = ngi_maxi(0, w->h - hh - 2);
        if (i == d->sel) c->flags &= ~NGF_HIDDEN; else c->flags |= NGF_HIDDEN;
    }
}
static void ngi_nb_draw(ng_widget *w, ng_app *a) {
    ngi_nb_t *d = (ngi_nb_t *)w->data;
    ng_theme *t = &a->theme;
    int hh = ngi_nb_head(a), x = 0, i = 0, r = ngi_mini(t->radius + 1, 6);
    ng_widget *c;
    ng_fill_round_rect(a, 0, hh - 1, w->w, w->h - hh + 1, r, w->has_bg ? w->bg : t->panel);
    ng_draw_round_rect(a, 0, hh - 1, w->w, w->h - hh + 1, r, t->border);
    for (c = w->first; c; c = c->next, i++) {
        int tw = ngi_nb_tab_w(a, c), sel = i == d->sel, hot = i == d->hot && !sel;
        if (sel) {
            ng_fill_rect(a, x, 2, tw, hh - 1, w->has_bg ? w->bg : t->panel);
            ng_draw_line(a, x, 2, x, hh - 1, t->border); ng_draw_line(a, x + tw - 1, 2, x + tw - 1, hh - 1, t->border);
            ng_draw_line(a, x, 2, x + tw - 1, 2, t->border);
            ng_fill_rect(a, x + 1, 3, tw - 2, 2, t->accent);
            ng_fill_rect(a, x + 1, hh - 1, tw - 2, 1, w->has_bg ? w->bg : t->panel);
        } else {
            ng_fill_rect(a, x + 1, 5, tw - 2, hh - 6, hot ? t->hover : t->panel_alt);
            ng_draw_rect(a, x, 4, tw, hh - 4, t->border_light);
        }
        ng_draw_text(a, x + 15, (hh - a->fh[NG_FONT_NORMAL]) / 2 + 2, c->text, sel ? t->fg : t->fg_dim, sel ? NG_FONT_BOLD : NG_FONT_NORMAL);
        if (sel && (w->flags & NGF_FOCUS)) ng_draw_rect(a, x + 8, 8, tw - 16, hh - 12, ng_color_alpha(t->fg_dim, 120));
        x += tw;
    }
}
static void ngi_nb_select(ng_widget *w, int i) {
    ngi_nb_t *d = (ngi_nb_t *)w->data;
    int n = ngi_nb_count(w);
    if (i < 0 || i >= n || i == d->sel) return;
    d->sel = i; ngi_dirty_layout(w->app); ngi_fire_both(w);
}
static int ngi_nb_tab_at(ng_widget *w, ng_app *a, int mx, int my) {
    ng_widget *c; int x = 0, i = 0;
    if (my > ngi_nb_head(a)) return -1;
    for (c = w->first; c; c = c->next, i++) { int tw = ngi_nb_tab_w(a, c); if (mx >= x && mx < x + tw) return i; x += tw; }
    return -1;
}
static int ngi_nb_event(ng_widget *w, ng_app *a, const ng_event *ev) {
    ngi_nb_t *d = (ngi_nb_t *)w->data;
    if (ev->type == NG_EV_MOUSE_MOVE) { int h = ngi_nb_tab_at(w, a, ev->x, ev->y); if (h != d->hot) { d->hot = h; ngi_dirty(a); } return 0; }
    if (ev->type == NG_EV_MOUSE_DOWN && ev->button == NG_MOUSE_LEFT) { int i = ngi_nb_tab_at(w, a, ev->x, ev->y); if (i >= 0) { ngi_nb_select(w, i); return 1; } return 0; }
    if (ev->type == NG_EV_KEY_DOWN && (w->flags & NGF_FOCUS)) {
        if (ev->key == NG_KEY_LEFT) { ngi_nb_select(w, d->sel - 1); return 1; }
        if (ev->key == NG_KEY_RIGHT) { ngi_nb_select(w, d->sel + 1); return 1; }
    }
    return 0;
}
static const ng_class ngc_notebook = { "notebook", NGC_FOCUSABLE | NGC_CONTAINER, ngi_nb_draw, ngi_nb_event, ngi_nb_measure, ngi_nb_layout, NULL };
NGAPI ng_widget *ng_notebook(ng_widget *parent) {
    ng_widget *w = ngi_alloc(parent->app, parent, NG_W_NOTEBOOK, &ngc_notebook, sizeof(ngi_nb_t));
    ((ngi_nb_t *)w->data)->hot = -1;
    return w;
}
NGAPI ng_widget *ng_notebook_add(ng_widget *nb, const char *title) {
    ng_widget *page = ngi_alloc(nb->app, nb, NG_W_FRAME, &ngc_frame, 0);
    ngi_set_str(&page->text, title ? title : "");
    ng_set_padding(page, 12, 12, 12, 12);
    return page;
}
NGAPI void ng_notebook_select(ng_widget *nb, int i) { ngi_nb_select(nb, i); }
NGAPI int ng_notebook_selected(const ng_widget *nb) { return ((ngi_nb_t *)nb->data)->sel; }
NGAPI int ng_notebook_count(const ng_widget *nb) { return ngi_nb_count((ng_widget *)nb); }

/* ------------------------------------------------------------------------ */
/*  Paned (splitter)                                                         */
/* ------------------------------------------------------------------------ */

#define NGI_SASH 6
#define NGI_MAXPANES 16
typedef struct { int horiz; float frac[NGI_MAXPANES]; int set[NGI_MAXPANES]; int drag; } ngi_paned_t;

static int ngi_paned_n(ng_widget *w) { int n = 0; ng_widget *c; for (c = w->first; c; c = c->next) if (!(c->flags & NGF_HIDDEN)) n++; return n; }
static float ngi_paned_frac(ngi_paned_t *d, int n, int i) { return d->set[i] ? d->frac[i] : (float)(i + 1) / (float)n; }
static void ngi_paned_measure(ng_widget *w, ng_app *a, int *pw, int *ph) {
    ngi_paned_t *d = (ngi_paned_t *)w->data; ng_widget *c; int sa = 0, sb = 0, n = 0; (void)a;
    for (c = w->first; c; c = c->next) {
        int cw, ch; if (c->flags & NGF_HIDDEN) continue;
        ngi_pref(c, &cw, &ch); n++;
        if (d->horiz) { sa += cw; sb = ngi_maxi(sb, ch); } else { sa += ch; sb = ngi_maxi(sb, cw); }
    }
    sa += ngi_maxi(0, n - 1) * NGI_SASH;
    if (d->horiz) { *pw = sa; *ph = sb; } else { *pw = sb; *ph = sa; }
}
static void ngi_paned_layout(ng_widget *w, ng_app *a) {
    ngi_paned_t *d = (ngi_paned_t *)w->data; ng_widget *c;
    int n = ngi_paned_n(w), i = 0, len = (d->horiz ? w->w : w->h) - (n - 1) * NGI_SASH, pos = 0; (void)a;
    for (c = w->first; c; c = c->next) {
        int end, size;
        if (c->flags & NGF_HIDDEN) continue;
        end = (i == n - 1) ? len : (int)(ngi_paned_frac(d, n, i) * (float)len);
        size = ngi_maxi(0, end - pos);
        if (d->horiz) { c->x = pos + i * NGI_SASH; c->y = 0; c->w = size; c->h = w->h; }
        else { c->x = 0; c->y = pos + i * NGI_SASH; c->w = w->w; c->h = size; }
        pos = end; i++;
    }
}
static void ngi_paned_draw(ng_widget *w, ng_app *a) {
    ngi_paned_t *d = (ngi_paned_t *)w->data; ng_widget *c; int i = 0, n = ngi_paned_n(w);
    for (c = w->first; c; c = c->next) {
        int p;
        if (c->flags & NGF_HIDDEN) continue;
        if (++i >= n) break;
        p = d->horiz ? c->x + c->w : c->y + c->h;
        if (d->horiz) {
            ng_fill_rect(a, p, 0, NGI_SASH, w->h, (d->drag == i - 1) ? ng_color_alpha(a->theme.accent, 90) : a->theme.panel_alt);
            ng_fill_rect(a, p + NGI_SASH / 2, w->h / 2 - 8, 1, 16, a->theme.fg_disabled);
        } else {
            ng_fill_rect(a, 0, p, w->w, NGI_SASH, (d->drag == i - 1) ? ng_color_alpha(a->theme.accent, 90) : a->theme.panel_alt);
            ng_fill_rect(a, w->w / 2 - 8, p + NGI_SASH / 2, 16, 1, a->theme.fg_disabled);
        }
    }
}
static int ngi_paned_sash_at(ng_widget *w, int mx, int my) {
    ngi_paned_t *d = (ngi_paned_t *)w->data; ng_widget *c; int i = 0, n = ngi_paned_n(w);
    for (c = w->first; c; c = c->next) {
        int p, m;
        if (c->flags & NGF_HIDDEN) continue;
        if (++i >= n) break;
        p = d->horiz ? c->x + c->w : c->y + c->h; m = d->horiz ? mx : my;
        if (m >= p - 1 && m < p + NGI_SASH + 1) return i - 1;
    }
    return -1;
}
static int ngi_paned_event(ng_widget *w, ng_app *a, const ng_event *ev) {
    ngi_paned_t *d = (ngi_paned_t *)w->data;
    int n = ngi_paned_n(w), len = (d->horiz ? w->w : w->h) - (n - 1) * NGI_SASH;
    if (ev->type == NG_EV_MOUSE_MOVE) {
        if (d->drag >= 0) {
            float f = (float)((d->horiz ? ev->x : ev->y) - d->drag * NGI_SASH - NGI_SASH / 2) / (float)ngi_maxi(len, 1);
            float lo = d->drag > 0 ? ngi_paned_frac(d, n, d->drag - 1) + 40.f / (float)ngi_maxi(len, 1) : 40.f / (float)ngi_maxi(len, 1);
            float hi = d->drag + 1 < n - 1 ? ngi_paned_frac(d, n, d->drag + 1) - 40.f / (float)ngi_maxi(len, 1) : 1.f - 40.f / (float)ngi_maxi(len, 1);
            if (hi < lo) hi = lo;
            f = ngi_clampf(f, lo, hi);
            { int i; for (i = 0; i < n - 1; i++) if (!d->set[i]) { d->frac[i] = ngi_paned_frac(d, n, i); d->set[i] = 1; } }
            d->frac[d->drag] = f;
            ngi_dirty_layout(a);
            a->cursor_req = d->horiz ? NG_CURSOR_HRESIZE : NG_CURSOR_VRESIZE;
            return 1;
        }
        if (ngi_paned_sash_at(w, ev->x, ev->y) >= 0) a->cursor_req = d->horiz ? NG_CURSOR_HRESIZE : NG_CURSOR_VRESIZE;
        return 0;
    }
    if (ev->type == NG_EV_MOUSE_DOWN && ev->button == NG_MOUSE_LEFT) {
        int s = ngi_paned_sash_at(w, ev->x, ev->y);
        if (s >= 0) { d->drag = s; return 1; }
    }
    if (ev->type == NG_EV_MOUSE_UP && d->drag >= 0) { d->drag = -1; ngi_dirty(a); return 1; }
    return 0;
}
static const ng_class ngc_paned = { "paned", NGC_CONTAINER, ngi_paned_draw, ngi_paned_event, ngi_paned_measure, ngi_paned_layout, NULL };
NGAPI ng_widget *ng_paned(ng_widget *parent, int horizontal) {
    ng_widget *w = ngi_alloc(parent->app, parent, NG_W_PANED, &ngc_paned, sizeof(ngi_paned_t));
    ((ngi_paned_t *)w->data)->horiz = horizontal; ((ngi_paned_t *)w->data)->drag = -1;
    w->pk.fill = NG_FILL_BOTH; w->pk.expand = 1;
    return w;
}
NGAPI void ng_paned_set_sash(ng_widget *p, int index, float f) {
    ngi_paned_t *d = (ngi_paned_t *)p->data;
    if (index < 0 || index >= NGI_MAXPANES) return;
    d->frac[index] = ngi_clampf(f, 0.05f, 0.95f); d->set[index] = 1; ngi_dirty_layout(p->app);
}

/* ------------------------------------------------------------------------ */
/*  ScrollArea                                                               */
/* ------------------------------------------------------------------------ */

typedef struct { ng_widget *viewport, *content; ngi_sb vs, hs; } ngi_sa_t;
static const ng_class ngc_viewport = { "viewport", NGC_CONTAINER, NULL, NULL, NULL, ngi_noop_layout, NULL };

static void ngi_sa_measure(ng_widget *w, ng_app *a, int *pw, int *ph) {
    ngi_sa_t *d = (ngi_sa_t *)w->data; int cw, ch; (void)a;
    ngi_pref(d->content, &cw, &ch);
    *pw = ngi_mini(cw, 300) + a->theme.scrollbar_w; *ph = ngi_mini(ch, 200);
}
static void ngi_sa_layout(ng_widget *w, ng_app *a) {
    ngi_sa_t *d = (ngi_sa_t *)w->data;
    int cw, ch, sbw = a->theme.scrollbar_w, vw = w->w, vh = w->h, needv, needh;
    ngi_pref(d->content, &cw, &ch);
    needv = ch > vh; if (needv) vw -= sbw;
    needh = cw > vw; if (needh) vh -= sbw;
    if (!needv && ch > vh) { needv = 1; vw -= sbw; }
    d->hs.horiz = 1;
    d->viewport->x = 0; d->viewport->y = 0; d->viewport->w = ngi_maxi(vw, 0); d->viewport->h = ngi_maxi(vh, 0);
    d->content->w = ngi_maxi(cw, vw); d->content->h = ngi_maxi(ch, vh);
    d->vs.range = needv ? d->content->h : 0; d->vs.page = vh;
    d->hs.range = needh ? d->content->w : 0; d->hs.page = vw;
    ngi_sb_clamp(&d->vs); ngi_sb_clamp(&d->hs);
    d->content->x = -d->hs.pos; d->content->y = -d->vs.pos;
}
static void ngi_sa_draw(ng_widget *w, ng_app *a) {
    ngi_sa_t *d = (ngi_sa_t *)w->data; int sbw = a->theme.scrollbar_w;
    if (w->has_bg) ng_fill_rect(a, 0, 0, w->w, w->h, w->bg);
    if (d->vs.range > d->vs.page) ngi_sb_draw(a, &d->vs, w->w - sbw, 0, sbw, d->viewport->h, 0);
    if (d->hs.range > d->hs.page) ngi_sb_draw(a, &d->hs, 0, w->h - sbw, d->viewport->w, sbw, 0);
}
static int ngi_sa_event(ng_widget *w, ng_app *a, const ng_event *ev) {
    ngi_sa_t *d = (ngi_sa_t *)w->data; int sbw = a->theme.scrollbar_w, r = 0;
    if (ev->type == NG_EV_WHEEL) {
        if (ev->mods & NG_MOD_SHIFT) { d->hs.pos -= ev->dy * 40; ngi_sb_clamp(&d->hs); }
        else { d->vs.pos -= ev->dy * 48; ngi_sb_clamp(&d->vs); }
        ngi_dirty_layout(a); return 1;
    }
    if (d->vs.range > d->vs.page) r = ngi_sb_event(&d->vs, ev, w->w - sbw, 0, sbw, d->viewport->h);
    if (!r && d->hs.range > d->hs.page) r = ngi_sb_event(&d->hs, ev, 0, w->h - sbw, d->viewport->w, sbw);
    if (r) { ngi_dirty_layout(a); return 1; }
    return 0;
}
static const ng_class ngc_scrollarea = { "scrollarea", NGC_CONTAINER, ngi_sa_draw, ngi_sa_event, ngi_sa_measure, ngi_sa_layout, NULL };
NGAPI ng_widget *ng_scrollarea(ng_widget *parent) {
    ng_widget *w = ngi_alloc(parent->app, parent, NG_W_SCROLLAREA, &ngc_scrollarea, sizeof(ngi_sa_t));
    ngi_sa_t *d = (ngi_sa_t *)w->data;
    d->viewport = ngi_alloc(parent->app, w, NG_W_FRAME, &ngc_viewport, 0);
    d->content = ngi_alloc(parent->app, d->viewport, NG_W_FRAME, &ngc_frame, 0);
    d->vs.horiz = 0; d->hs.horiz = 1;
    w->pk.fill = NG_FILL_BOTH; w->pk.expand = 1;
    return w;
}
NGAPI ng_widget *ng_scrollarea_content(ng_widget *sa) { return ((ngi_sa_t *)sa->data)->content; }

/* ------------------------------------------------------------------------ */
/*  Toolbar                                                                  */
/* ------------------------------------------------------------------------ */

static void ngi_tb_measure(ng_widget *w, ng_app *a, int *pw, int *ph) {
    ng_widget *c; int sw = 8, mh = 0; (void)a;
    for (c = w->first; c; c = c->next) { int cw, ch; if (c->flags & NGF_HIDDEN) continue; ngi_pref(c, &cw, &ch); sw += cw + 2; mh = ngi_maxi(mh, ch); }
    *pw = sw; *ph = mh + 8;
}
static void ngi_tb_layout(ng_widget *w, ng_app *a) {
    ng_widget *c; int x = 6; (void)a;
    for (c = w->first; c; c = c->next) {
        int cw, ch; if (c->flags & NGF_HIDDEN) continue;
        ngi_pref(c, &cw, &ch);
        if (c->type == NG_W_SEPARATOR) ch = w->h - 12;
        c->x = x; c->y = (w->h - ch) / 2; c->w = cw; c->h = ch; x += cw + 2;
    }
}
static void ngi_tb_draw(ng_widget *w, ng_app *a) {
    ng_fill_rect(a, 0, 0, w->w, w->h, w->has_bg ? w->bg : a->theme.panel);
    ng_fill_rect(a, 0, w->h - 1, w->w, 1, a->theme.border_light);
}
static const ng_class ngc_toolbar = { "toolbar", NGC_CONTAINER, ngi_tb_draw, NULL, ngi_tb_measure, ngi_tb_layout, NULL };
NGAPI ng_widget *ng_toolbar(ng_widget *parent) {
    ng_widget *w = ngi_alloc(parent->app, parent, NG_W_TOOLBAR, &ngc_toolbar, 0);
    w->pk.fill = NG_FILL_X;
    return w;
}
NGAPI ng_widget *ng_toolbar_add(ng_widget *tb, int icon, const char *label, const char *tip, ng_cb cb, void *user) {
    ng_widget *b = ng_button(tb, label ? label : "");
    ng_set_flat(b, 1); ng_set_icon(b, icon); ng_tooltip(b, tip); ng_command(b, cb, user);
    return b;
}
NGAPI void ng_toolbar_separator(ng_widget *tb) { ng_widget *s = ng_separator(tb, 0); (void)s; }

/* ------------------------------------------------------------------------ */
/*  Statusbar                                                                */
/* ------------------------------------------------------------------------ */

typedef struct { char *sec[8]; } ngi_sbar_t;
static void ngi_sbar_measure(ng_widget *w, ng_app *a, int *pw, int *ph) { (void)w; *pw = 100; *ph = a->fh[NG_FONT_NORMAL] + 10; }
static void ngi_sbar_draw(ng_widget *w, ng_app *a) {
    ngi_sbar_t *d = (ngi_sbar_t *)w->data;
    ng_theme *t = &a->theme;
    int i, x = w->w - 8, ty = (w->h - a->fh[NG_FONT_NORMAL]) / 2;
    ng_fill_rect(a, 0, 0, w->w, w->h, t->panel_alt);
    ng_fill_rect(a, 0, 0, w->w, 1, t->border);
    for (i = 7; i >= 1; i--) {
        int tw;
        if (!d->sec[i] || !*d->sec[i]) continue;
        tw = ng_text_width(a, d->sec[i], NG_FONT_NORMAL);
        x -= tw + 8;
        ng_draw_text(a, x, ty, d->sec[i], t->fg_dim, NG_FONT_NORMAL);
        x -= 8; ng_fill_rect(a, x, 4, 1, w->h - 8, t->border);
    }
    ng_push_clip(a, 0, 0, x, w->h);
    if (d->sec[0]) ng_draw_text(a, 10, ty, d->sec[0], t->fg, NG_FONT_NORMAL);
    ng_pop_clip(a);
}
static void ngi_sbar_destroy(ng_widget *w) { ngi_sbar_t *d = (ngi_sbar_t *)w->data; int i; for (i = 0; i < 8; i++) if (d->sec[i]) NG_FREE(d->sec[i]); }
static const ng_class ngc_statusbar = { "statusbar", 0, ngi_sbar_draw, NULL, ngi_sbar_measure, NULL, ngi_sbar_destroy };
NGAPI ng_widget *ng_statusbar(ng_widget *parent) {
    ng_widget *w = ngi_alloc(parent->app, parent, NG_W_STATUSBAR, &ngc_statusbar, sizeof(ngi_sbar_t));
    w->pk.side = NG_BOTTOM; w->pk.fill = NG_FILL_X;
    return w;
}
NGAPI void ng_statusbar_set(ng_widget *sb, int section, const char *text) {
    if (section < 0 || section > 7) return;
    ngi_set_str(&((ngi_sbar_t *)sb->data)->sec[section], text); ngi_dirty(sb->app);
}

/* ------------------------------------------------------------------------ */
/*  Menus                                                                    */
/* ------------------------------------------------------------------------ */

#define MI_SEP 1
#define MI_CHECK 2
#define MI_DISABLED 4
typedef struct { char *label, *shortcut; ng_cb cb; void *ud; int *var; int flags, icon, checked; ng_widget *sub; } ngi_mitem;
typedef struct { ngi_mitem *it; int n, cap, hot, autofree, minw, scroll; ng_widget *opened_sub; } ngi_menu_t;

static int ngi_mi_h(ng_app *a, const ngi_mitem *it) { return (it->flags & MI_SEP) ? 9 : a->fh[NG_FONT_NORMAL] + 10; }
static void ngi_menu_size(ng_widget *m, ng_app *a, int *pw, int *ph) {
    ngi_menu_t *d = (ngi_menu_t *)m->data; int i, mw = 0, ms = 0, h = 8;
    for (i = 0; i < d->n; i++) {
        if (d->it[i].flags & MI_SEP) { h += 9; continue; }
        mw = ngi_maxi(mw, ng_text_width(a, d->it[i].label, NG_FONT_NORMAL));
        if (d->it[i].shortcut) ms = ngi_maxi(ms, ng_text_width(a, d->it[i].shortcut, NG_FONT_NORMAL));
        h += ngi_mi_h(a, &d->it[i]);
    }
    *pw = ngi_maxi(d->minw, 32 + mw + (ms ? ms + 28 : 0) + 28); *ph = h;
}
static void ngi_menu_measure(ng_widget *m, ng_app *a, int *pw, int *ph) { ngi_menu_size(m, a, pw, ph); }
static int ngi_menu_item_at(ng_widget *m, ng_app *a, int y) {
    ngi_menu_t *d = (ngi_menu_t *)m->data; int i, yy = 4 - d->scroll;
    for (i = 0; i < d->n; i++) { int h = ngi_mi_h(a, &d->it[i]); if (y >= yy && y < yy + h) return i; yy += h; }
    return -1;
}
static int ngi_menu_item_y(ng_widget *m, ng_app *a, int idx) {
    ngi_menu_t *d = (ngi_menu_t *)m->data; int i, yy = 4 - d->scroll;
    for (i = 0; i < idx; i++) yy += ngi_mi_h(a, &d->it[i]);
    return yy;
}
static void ngi_menu_draw(ng_widget *m, ng_app *a) {
    ngi_menu_t *d = (ngi_menu_t *)m->data;
    ng_theme *t = &a->theme;
    int i, y = 4 - d->scroll, th = a->fh[NG_FONT_NORMAL];
    ng_fill_rect(a, 0, 0, m->w, m->h, t->panel);
    ng_draw_rect(a, 0, 0, m->w, m->h, t->border);
    for (i = 0; i < d->n; i++) {
        ngi_mitem *it = &d->it[i];
        int h = ngi_mi_h(a, it), dis = (it->flags & MI_DISABLED) != 0;
        ng_color tc = dis ? t->fg_disabled : t->fg;
        if (it->flags & MI_SEP) { ng_fill_rect(a, 8, y + 4, m->w - 16, 1, t->border_light); y += h; continue; }
        if (i == d->hot && !dis) {
            ng_fill_round_rect(a, 3, y, m->w - 6, h, ngi_mini(t->radius, 3), t->selection);
            tc = t->selection_fg;
        }
        if (it->flags & MI_CHECK) {
            int on = it->var ? *it->var : it->checked;
            if (on) ng_draw_icon(a, NG_ICON_CHECK, 9, y + (h - 14) / 2, 14, tc);
        } else if (it->icon) ng_draw_icon(a, it->icon, 9, y + (h - 14) / 2, 14, tc);
        ng_draw_text(a, 32, y + (h - th) / 2, it->label, tc, NG_FONT_NORMAL);
        if (it->shortcut) ng_draw_text(a, m->w - 14 - ng_text_width(a, it->shortcut, NG_FONT_NORMAL), y + (h - th) / 2, it->shortcut, (i == d->hot && !dis) ? t->selection_fg : (dis ? t->fg_disabled : t->fg_dim), NG_FONT_NORMAL);
        if (it->sub) ng_draw_arrow(a, m->w - 14, y + h / 2, 3, NG_RIGHT, tc);
        y += h;
    }
}
static void ngi_menu_hide(ng_widget *m) {
    ngi_menu_t *d = (ngi_menu_t *)m->data; ng_app *a = m->app;
    if (d->opened_sub) { ng_widget *s = d->opened_sub; d->opened_sub = NULL; ngi_menu_hide(s); }
    if (m->parent == a->overlay) { ngi_detach(m); a->menu_count--; }
    d->hot = -1;
    if (d->autofree) ng_destroy_widget(m);
}
static ng_widget *ngi_top_menu(ng_app *a) {
    ng_widget *c;
    for (c = a->overlay->last; c; c = c->prev) if (c->type == NG_W_MENU) return c;
    return NULL;
}
static ng_widget *ngi_top_dialog(ng_app *a) {
    ng_widget *c;
    for (c = a->overlay->last; c; c = c->prev) if (c->type == NG_W_DIALOG && (c->flags & NGF_CHECKED)) return c;
    return NULL;
}
static void ngi_close_menus(ng_app *a) {
    ng_widget *m;
    while ((m = ngi_top_menu(a)) != NULL) ngi_menu_hide(m);
    a->menu_count = 0;
    ngi_dirty(a);
}
static void ngi_menu_popup_at(ng_widget *m, int x, int y) {
    ngi_menu_t *d = (ngi_menu_t *)m->data; ng_app *a = m->app; int pw, ph;
    ngi_menu_size(m, a, &pw, &ph);
    if (ph > a->win_h - 8) { m->h = a->win_h - 8; } else m->h = ph;
    m->w = pw;
    if (x + pw > a->win_w) x = a->win_w - pw - 2;
    if (y + m->h > a->win_h) y = ngi_maxi(2, a->win_h - m->h - 2);
    if (x < 0) x = 0;
    m->x = x; m->y = y;
    d->hot = -1; d->scroll = 0;
    m->flags &= ~NGF_HIDDEN;
    if (m->parent != a->overlay) { ngi_attach(a->overlay, m); a->menu_count++; }
    ngi_dirty(a);
}
static void ngi_menu_open_sub(ng_widget *m, int idx) {
    ngi_menu_t *d = (ngi_menu_t *)m->data; ng_app *a = m->app;
    ng_widget *sub = d->it[idx].sub;
    if (d->opened_sub == sub) return;
    if (d->opened_sub) { ng_widget *s = d->opened_sub; d->opened_sub = NULL; ngi_menu_hide(s); }
    if (sub) { d->opened_sub = sub; ngi_menu_popup_at(sub, m->x + m->w - 3, m->y + ngi_menu_item_y(m, a, idx) - 4); }
}
static void ngi_menu_activate(ng_widget *m, int idx) {
    ngi_menu_t *d = (ngi_menu_t *)m->data; ng_app *a = m->app;
    ngi_mitem it;
    if (idx < 0 || idx >= d->n) return;
    it = d->it[idx];
    if (it.flags & (MI_SEP | MI_DISABLED)) return;
    if (it.sub) { ngi_menu_open_sub(m, idx); return; }
    if (it.flags & MI_CHECK) { if (it.var) *it.var = !*it.var; else d->it[idx].checked = !d->it[idx].checked; }
    ngi_close_menus(a);
    if (it.cb) it.cb(m, it.ud);
}
static void ngi_menu_set_hot(ng_widget *m, int idx) {
    ngi_menu_t *d = (ngi_menu_t *)m->data;
    if (idx == d->hot) return;
    d->hot = idx;
    if (idx >= 0 && d->it[idx].sub) ngi_menu_open_sub(m, idx);
    else if (d->opened_sub) { ng_widget *s = d->opened_sub; d->opened_sub = NULL; ngi_menu_hide(s); }
    ngi_dirty(m->app);
}
static int ngi_menu_event(ng_widget *m, ng_app *a, const ng_event *ev) {
    ngi_menu_t *d = (ngi_menu_t *)m->data;
    int idx;
    switch (ev->type) {
    case NG_EV_MOUSE_MOVE:
        idx = ngi_menu_item_at(m, a, ev->y);
        if (idx >= 0 && (d->it[idx].flags & MI_SEP)) idx = -1;
        ngi_menu_set_hot(m, idx);
        return 1;
    case NG_EV_MOUSE_DOWN:
        idx = ngi_menu_item_at(m, a, ev->y);
        ngi_menu_activate(m, idx);
        return 1;
    case NG_EV_WHEEL: {
        int pw, ph; ngi_menu_size(m, a, &pw, &ph);
        if (ph > m->h) { d->scroll = ngi_clampi(d->scroll - ev->dy * 24, 0, ph - m->h); }
        return 1; }
    case NG_EV_KEY_DOWN: {
        int i, dir = 0;
        switch (ev->key) {
            case NG_KEY_ESCAPE:
                if (m->parent == a->overlay && d->opened_sub == NULL) { /* close this level only if it is a submenu */
                    int is_sub = 0; ng_widget *c;
                    for (c = a->overlay->first; c; c = c->next)
                        if (c->type == NG_W_MENU && ((ngi_menu_t *)c->data)->opened_sub == m) is_sub = 1;
                    if (is_sub) { ngi_menu_hide(m); return 1; }
                }
                ngi_close_menus(a); return 1;
            case NG_KEY_UP: dir = -1; break;
            case NG_KEY_DOWN: dir = 1; break;
            case NG_KEY_RIGHT: if (d->hot >= 0 && d->it[d->hot].sub) { ngi_menu_open_sub(m, d->hot); ngi_menu_set_hot(d->it[d->hot].sub, 0); } return 1;
            case NG_KEY_LEFT: {
                ng_widget *c;
                for (c = a->overlay->first; c; c = c->next)
                    if (c->type == NG_W_MENU && ((ngi_menu_t *)c->data)->opened_sub == m) { ((ngi_menu_t *)c->data)->opened_sub = NULL; ngi_menu_hide(m); return 1; }
                return 1; }
            case NG_KEY_ENTER: case NG_KEY_SPACE: ngi_menu_activate(m, d->hot); return 1;
            default: return 1;
        }
        i = d->hot;
        for (idx = 0; idx < d->n; idx++) {
            i += dir;
            if (i < 0) i = d->n - 1;
            if (i >= d->n) i = 0;
            if (!(d->it[i].flags & (MI_SEP | MI_DISABLED))) { ngi_menu_set_hot(m, i); break; }
        }
        return 1; }
    default: return 0;
    }
}
static void ngi_menu_destroy(ng_widget *m) {
    ngi_menu_t *d = (ngi_menu_t *)m->data; int i;
    for (i = 0; i < d->n; i++) { if (d->it[i].label) { NG_FREE(d->it[i].label); } if (d->it[i].shortcut) NG_FREE(d->it[i].shortcut); }
    if (d->it) NG_FREE(d->it);
}
static const ng_class ngc_menu = { "menu", 0, ngi_menu_draw, ngi_menu_event, ngi_menu_measure, ngi_noop_layout, ngi_menu_destroy };

NGAPI ng_widget *ng_menu(ng_app *a) {
    ng_widget *m = ngi_alloc(a, NULL, NG_W_MENU, &ngc_menu, sizeof(ngi_menu_t));
    ((ngi_menu_t *)m->data)->hot = -1;
    NGI_GROW(a->orphans, a->norph, a->corph, ng_widget *);
    a->orphans[a->norph++] = m;
    return m;
}
static void ngi_menu_autofree(ng_widget *m) { ((ngi_menu_t *)m->data)->autofree = 1; }
static void ngi_menu_min_width(ng_widget *m, int w) { ((ngi_menu_t *)m->data)->minw = w; }
static int ngi_menu_push(ng_widget *m, const char *label, ng_cb cb, void *ud, int flags) {
    ngi_menu_t *d = (ngi_menu_t *)m->data; ngi_mitem *it;
    NGI_GROW(d->it, d->n, d->cap, ngi_mitem);
    it = &d->it[d->n];
    memset(it, 0, sizeof(*it));
    it->label = ngi_strdup(label ? label : ""); it->cb = cb; it->ud = ud; it->flags = flags;
    return d->n++;
}
NGAPI int ng_menu_add(ng_widget *m, const char *label, ng_cb cb, void *ud) { return ngi_menu_push(m, label, cb, ud, 0); }
NGAPI int ng_menu_add_check(ng_widget *m, const char *label, int *var, ng_cb cb, void *ud) {
    int i = ngi_menu_push(m, label, cb, ud, MI_CHECK);
    ((ngi_menu_t *)m->data)->it[i].var = var;
    return i;
}
NGAPI int ng_menu_add_sub(ng_widget *m, const char *label, ng_widget *sub) {
    int i = ngi_menu_push(m, label, NULL, NULL, 0);
    ((ngi_menu_t *)m->data)->it[i].sub = sub;
    return i;
}
NGAPI void ng_menu_add_separator(ng_widget *m) { ngi_menu_push(m, "", NULL, NULL, MI_SEP); }
NGAPI void ng_menu_set_shortcut(ng_widget *m, int i, const char *s) { ngi_menu_t *d = (ngi_menu_t *)m->data; if (i >= 0 && i < d->n) ngi_set_str(&d->it[i].shortcut, s); }
NGAPI void ng_menu_set_enabled(ng_widget *m, int i, int en) { ngi_menu_t *d = (ngi_menu_t *)m->data; if (i >= 0 && i < d->n) { if (en) d->it[i].flags &= ~MI_DISABLED; else d->it[i].flags |= MI_DISABLED; } }
NGAPI void ng_menu_set_icon(ng_widget *m, int i, int icon) { ngi_menu_t *d = (ngi_menu_t *)m->data; if (i >= 0 && i < d->n) d->it[i].icon = icon; }
NGAPI void ng_menu_popup(ng_widget *m, int x, int y) { ngi_menu_popup_at(m, x, y); }

/* Menubar */
typedef struct { ng_widget **menu; char **label; int n, cap, open, hot; } ngi_mbar_t;
static int ngi_mbar_item_w(ng_app *a, const char *s) { return ng_text_width(a, s, NG_FONT_NORMAL) + 22; }
static void ngi_mbar_measure(ng_widget *w, ng_app *a, int *pw, int *ph) { (void)w; *pw = 100; *ph = a->fh[NG_FONT_NORMAL] + 12; }
static void ngi_mbar_draw(ng_widget *w, ng_app *a) {
    ngi_mbar_t *d = (ngi_mbar_t *)w->data;
    ng_theme *t = &a->theme;
    int i, x = 4;
    if (d->open >= 0 && d->menu[d->open]->parent != a->overlay) d->open = -1;
    ng_fill_rect(a, 0, 0, w->w, w->h, t->panel);
    ng_fill_rect(a, 0, w->h - 1, w->w, 1, t->border_light);
    for (i = 0; i < d->n; i++) {
        int iw = ngi_mbar_item_w(a, d->label[i]);
        if (i == d->open) ng_fill_round_rect(a, x, 3, iw, w->h - 6, ngi_mini(t->radius, 3), t->selection);
        else if (i == d->hot && (w->flags & NGF_HOVER)) ng_fill_round_rect(a, x, 3, iw, w->h - 6, ngi_mini(t->radius, 3), t->hover);
        ng_draw_text(a, x + 11, (w->h - a->fh[NG_FONT_NORMAL]) / 2, d->label[i], i == d->open ? t->selection_fg : t->fg, NG_FONT_NORMAL);
        x += iw;
    }
}
static int ngi_mbar_at(ng_widget *w, ng_app *a, int mx) {
    ngi_mbar_t *d = (ngi_mbar_t *)w->data; int i, x = 4;
    for (i = 0; i < d->n; i++) { int iw = ngi_mbar_item_w(a, d->label[i]); if (mx >= x && mx < x + iw) return i; x += iw; }
    return -1;
}
static void ngi_mbar_open(ng_widget *w, int i) {
    ngi_mbar_t *d = (ngi_mbar_t *)w->data; ng_app *a = w->app; int ax, ay, x = 4, k;
    ngi_close_menus(a);
    for (k = 0; k < i; k++) x += ngi_mbar_item_w(a, d->label[k]);
    ngi_abs_pos(w, &ax, &ay);
    d->open = i;
    ngi_menu_popup_at(d->menu[i], ax + x, ay + w->h);
}
static int ngi_mbar_event(ng_widget *w, ng_app *a, const ng_event *ev) {
    ngi_mbar_t *d = (ngi_mbar_t *)w->data;
    if (ev->type == NG_EV_MOUSE_MOVE) {
        int i = ngi_mbar_at(w, a, ev->x);
        d->hot = i;
        if (d->open >= 0 && a->menu_count > 0 && i >= 0 && i != d->open) ngi_mbar_open(w, i);
        ngi_dirty(a);
        return 0;
    }
    if (ev->type == NG_EV_MOUSE_DOWN && ev->button == NG_MOUSE_LEFT) {
        int i = ngi_mbar_at(w, a, ev->x);
        if (i >= 0) { ngi_mbar_open(w, i); return 1; }
    }
    return 0;
}
static void ngi_mbar_destroy(ng_widget *w) {
    ngi_mbar_t *d = (ngi_mbar_t *)w->data; int i;
    for (i = 0; i < d->n; i++) NG_FREE(d->label[i]);
    if (d->menu) NG_FREE(d->menu);
    if (d->label) NG_FREE(d->label);
}
static const ng_class ngc_menubar = { "menubar", 0, ngi_mbar_draw, ngi_mbar_event, ngi_mbar_measure, NULL, ngi_mbar_destroy };
NGAPI ng_widget *ng_menubar(ng_widget *parent) {
    ng_widget *w = ngi_alloc(parent->app, parent, NG_W_MENUBAR, &ngc_menubar, sizeof(ngi_mbar_t));
    ((ngi_mbar_t *)w->data)->open = -1; ((ngi_mbar_t *)w->data)->hot = -1;
    w->pk.fill = NG_FILL_X;
    return w;
}
NGAPI void ng_menubar_add(ng_widget *mb, const char *label, ng_widget *menu) {
    ngi_mbar_t *d = (ngi_mbar_t *)mb->data; int cap2 = d->cap;
    NGI_GROW(d->menu, d->n, d->cap, ng_widget *);
    d->label = (char **)NG_REALLOC(d->label, sizeof(char *) * (size_t)d->cap);
    (void)cap2;
    d->menu[d->n] = menu; d->label[d->n] = ngi_strdup(label ? label : "");
    d->n++;
    ngi_dirty(mb->app);
}

/* ------------------------------------------------------------------------ */
/*  Dialogs                                                                  */
/* ------------------------------------------------------------------------ */

typedef struct {
    ng_widget *content; int modal, autosize, sized, dragging, dx, dy, focused, close_hot;
    ng_cb esc_cb, enter_cb; void *key_ud; void *owned;
} ngi_dialog_t;

static int ngi_dlg_title_h(ng_app *a) { return a->fh[NG_FONT_BOLD] + 18; }
static void ngi_dialog_measure(ng_widget *w, ng_app *a, int *pw, int *ph) {
    ngi_dialog_t *d = (ngi_dialog_t *)w->data; int cw, ch;
    ngi_pref(d->content, &cw, &ch);
    *pw = cw + 2; *ph = ch + ngi_dlg_title_h(a) + 1;
}
static void ngi_dialog_layout(ng_widget *w, ng_app *a) {
    ngi_dialog_t *d = (ngi_dialog_t *)w->data;
    int th = ngi_dlg_title_h(a);
    if (d->autosize && !d->sized) {
        int pw, ph; ngi_dialog_measure(w, a, &pw, &ph);
        w->w = ngi_maxi(pw, 260); w->h = ph;
        w->x = (a->win_w - w->w) / 2; w->y = ngi_maxi(10, (a->win_h - w->h) / 3);
        d->sized = 1;
    }
    d->content->x = 1; d->content->y = th; d->content->w = ngi_maxi(0, w->w - 2); d->content->h = ngi_maxi(0, w->h - th - 1);
    if (d->modal && !d->focused) {
        ng_widget *arr[64]; int n = 0;
        d->focused = 1;
        ngi_collect_focus(d->content, arr, &n, 64);
        if (n) ngi_set_focus(a, arr[0]);
    }
}
static void ngi_dialog_draw(ng_widget *w, ng_app *a) {
    ngi_dialog_t *d = (ngi_dialog_t *)w->data;
    ng_theme *t = &a->theme;
    int th = ngi_dlg_title_h(a);
    ng_fill_round_rect(a, 0, 0, w->w, w->h, t->radius + 2, t->panel);
    ng_fill_round_rect(a, 0, 0, w->w, th, t->radius + 2, t->header);
    ng_fill_rect(a, 0, th - ngi_maxi(t->radius, 2), w->w, ngi_maxi(t->radius, 2), t->header);
    ng_fill_rect(a, 0, th - 1, w->w, 1, t->border_light);
    ng_draw_round_rect(a, 0, 0, w->w, w->h, t->radius + 2, t->border);
    ng_draw_text(a, 14, (th - a->fh[NG_FONT_BOLD]) / 2, w->text, t->fg, NG_FONT_BOLD);
    if (d->close_hot) ng_fill_round_rect(a, w->w - 32, 4, 26, th - 8, 4, t->danger);
    ng_draw_icon(a, NG_ICON_CLOSE, w->w - 26, (th - 12) / 2, 12, d->close_hot ? ng_rgb(255, 255, 255) : t->fg_dim);
}
static void ngi_dialog_request_close(ng_widget *w) {
    ngi_dialog_t *d = (ngi_dialog_t *)w->data;
    if (d->esc_cb) d->esc_cb(w, d->key_ud);
    else { ngi_fire(w); ng_dialog_close(w); }
}
static int ngi_dialog_event(ng_widget *w, ng_app *a, const ng_event *ev) {
    ngi_dialog_t *d = (ngi_dialog_t *)w->data;
    int th = ngi_dlg_title_h(a);
    switch (ev->type) {
    case NG_EV_MOUSE_MOVE:
        if (d->dragging) {
            w->x = ngi_clampi(a->mx - d->dx, -w->w + 80, a->win_w - 80);
            w->y = ngi_clampi(a->my - d->dy, 0, a->win_h - th);
            return 1;
        }
        { int hot = ev->y < th && ev->x >= w->w - 32; if (hot != d->close_hot) { d->close_hot = hot; ngi_dirty(a); } }
        return 0;
    case NG_EV_MOUSE_DOWN:
        if (ev->button == NG_MOUSE_LEFT && ev->y < th) {
            if (ev->x >= w->w - 32) { ngi_dialog_request_close(w); return 1; }
            d->dragging = 1; d->dx = a->mx - w->x; d->dy = a->my - w->y; return 1;
        }
        return 1;
    case NG_EV_MOUSE_UP:
        if (d->dragging) { d->dragging = 0; return 1; }
        return 0;
    case NG_EV_KEY_DOWN:
        if (ev->key == NG_KEY_ESCAPE) { ngi_dialog_request_close(w); return 1; }
        if (ev->key == NG_KEY_ENTER && d->enter_cb) { d->enter_cb(w, d->key_ud); return 1; }
        return 0;
    default: return 0;
    }
}
static void ngi_dialog_destroy(ng_widget *w) { ngi_dialog_t *d = (ngi_dialog_t *)w->data; if (d->owned) NG_FREE(d->owned); }
static const ng_class ngc_dialog = { "dialog", NGC_CONTAINER, ngi_dialog_draw, ngi_dialog_event, ngi_dialog_measure, ngi_dialog_layout, ngi_dialog_destroy };

NGAPI ng_widget *ng_dialog(ng_app *a, const char *title, int w, int h, int modal) {
    ng_widget *dlg = ngi_alloc(a, a->overlay, NG_W_DIALOG, &ngc_dialog, sizeof(ngi_dialog_t));
    ngi_dialog_t *d = (ngi_dialog_t *)dlg->data;
    ngi_set_str(&dlg->text, title ? title : "");
    d->modal = modal; d->autosize = (w <= 0 || h <= 0);
    dlg->mgr = NGI_MGR_PLACE;
    dlg->w = w > 0 ? w : 300; dlg->h = h > 0 ? h : 200;
    dlg->x = (a->win_w - dlg->w) / 2; dlg->y = (a->win_h - dlg->h) / 3;
    if (modal) { dlg->flags |= NGF_CHECKED; a->modal_count++; }
    d->content = ngi_alloc(a, dlg, NG_W_FRAME, &ngc_frame, 0);
    ng_set_padding(d->content, 16, 14, 16, 14);
    ngi_close_menus(a);
    return dlg;
}
NGAPI ng_widget *ng_dialog_content(ng_widget *dlg) { return ((ngi_dialog_t *)dlg->data)->content; }
NGAPI void ng_dialog_close(ng_widget *dlg) {
    ng_app *a = dlg->app;
    ngi_dialog_t *d = (ngi_dialog_t *)dlg->data;
    if (dlg->flags & NGF_DEAD) return;
    if (dlg->parent == a->overlay) { ngi_detach(dlg); if (d->modal) a->modal_count--; }
    ngi_set_focus(a, NULL);
    ng_destroy_widget(dlg);
    ngi_dirty(a);
}
static void ngi_dialog_set_keys(ng_widget *dlg, ng_cb esc, ng_cb enter, void *ud) {
    ngi_dialog_t *d = (ngi_dialog_t *)dlg->data; d->esc_cb = esc; d->enter_cb = enter; d->key_ud = ud;
}

/* message box ------------------------------------------------------------ */
typedef struct { ng_msg_cb cb; void *ud; ng_widget *dlg; int cancel_res, default_res; ng_prompt_cb pcb; ng_widget *entry; ng_widget *picker; ng_color_cb ccb; } ngi_msg_t;

static void ngi_msg_finish(ngi_msg_t *m, int res) {
    ng_app *a = m->dlg->app; ng_msg_cb cb = m->cb; void *ud = m->ud;
    ng_dialog_close(m->dlg);
    if (cb) cb(a, res, ud);
}
static void ngi_msg_button(ng_widget *b, void *ud) { ngi_msg_finish((ngi_msg_t *)ud, (int)(intptr_t)ng_get_userdata(b)); }
static void ngi_msg_esc(ng_widget *dlg, void *ud) { (void)dlg; ngi_msg_finish((ngi_msg_t *)ud, ((ngi_msg_t *)ud)->cancel_res); }
static void ngi_msg_enter(ng_widget *dlg, void *ud) { (void)dlg; ngi_msg_finish((ngi_msg_t *)ud, ((ngi_msg_t *)ud)->default_res); }
static void ngi_msg_icon_draw(ng_widget *w, ng_app *a, int width, int height, void *ud) {
    int icon = (int)(intptr_t)ud; ng_color c = a->theme.accent; (void)w;
    if (icon == NG_ICON_WARNING) c = a->theme.warning;
    if (icon == NG_ICON_ERROR) c = a->theme.danger;
    if (icon == NG_ICON_QUESTION) c = a->theme.accent;
    ng_draw_icon(a, icon, (width - 32) / 2, (height - 32) / 2, 32, c);
}
static ng_widget *ngi_msg_button_add(ng_widget *row, ngi_msg_t *m, const char *text, int res, int primary) {
    ng_widget *b = ng_button(row, text);
    ng_pack(b, NG_RIGHT, NG_FILL_NONE, 0); ng_pad(b, 4, 0); ng_ipad(b, 10, 0);
    ng_set_userdata(b, (void *)(intptr_t)res); ng_command(b, ngi_msg_button, m);
    if (primary) { ng_set_bg(b, b->app->theme.accent); }
    return b;
}
NGAPI void ng_messagebox(ng_app *a, const char *title, const char *message, int icon, int buttons, ng_msg_cb cb, void *user) {
    ng_widget *dlg = ng_dialog(a, title, 0, 0, 1), *c = ng_dialog_content(dlg), *top, *row, *lbl, *ic;
    ngi_msg_t *m = (ngi_msg_t *)NG_MALLOC(sizeof(ngi_msg_t));
    memset(m, 0, sizeof(*m));
    m->cb = cb; m->ud = user; m->dlg = dlg;
    ((ngi_dialog_t *)dlg->data)->owned = m;
    top = ng_frame(c); ng_pack(top, NG_TOP, NG_FILL_X, 1);
    if (icon) { ic = ng_custom(top, 44, 44); ng_pack(ic, NG_LEFT, NG_FILL_NONE, 0); ng_anchor(ic, NG_N); ng_custom_on_draw(ic, ngi_msg_icon_draw, (void *)(intptr_t)icon); }
    lbl = ng_label(top, message); ng_label_set_wrap(lbl, 320); ng_pack(lbl, NG_LEFT, NG_FILL_X, 1); ng_pad(lbl, 8, 4); ng_anchor(lbl, NG_W);
    row = ng_frame(c); ng_pack(row, NG_TOP, NG_FILL_X, 0); ng_pad(row, 0, 0);
    switch (buttons) {
        case NG_MB_OKCANCEL: ngi_msg_button_add(row, m, "Cancel", NG_RES_CANCEL, 0); ngi_msg_button_add(row, m, "OK", NG_RES_OK, 1); m->cancel_res = NG_RES_CANCEL; m->default_res = NG_RES_OK; break;
        case NG_MB_YESNO: ngi_msg_button_add(row, m, "No", NG_RES_NO, 0); ngi_msg_button_add(row, m, "Yes", NG_RES_YES, 1); m->cancel_res = NG_RES_NO; m->default_res = NG_RES_YES; break;
        case NG_MB_YESNOCANCEL: ngi_msg_button_add(row, m, "Cancel", NG_RES_CANCEL, 0); ngi_msg_button_add(row, m, "No", NG_RES_NO, 0); ngi_msg_button_add(row, m, "Yes", NG_RES_YES, 1); m->cancel_res = NG_RES_CANCEL; m->default_res = NG_RES_YES; break;
        default: ngi_msg_button_add(row, m, "OK", NG_RES_OK, 1); m->cancel_res = NG_RES_OK; m->default_res = NG_RES_OK; break;
    }
    ngi_dialog_set_keys(dlg, ngi_msg_esc, ngi_msg_enter, m);
    ngi_dirty_layout(a);
}

/* prompt ------------------------------------------------------------------ */
static void ngi_prompt_finish(ngi_msg_t *m, int ok) {
    ng_app *a = m->dlg->app; ng_prompt_cb cb = m->pcb; void *ud = m->ud;
    char *txt = ok ? ngi_strdup(ngi_buf_cstr(&((ngi_entry_t *)m->entry->data)->buf)) : NULL;
    ng_dialog_close(m->dlg);
    if (cb) cb(a, txt, ud);
    if (txt) NG_FREE(txt);
}
static void ngi_prompt_ok(ng_widget *w, void *ud) { (void)w; ngi_prompt_finish((ngi_msg_t *)ud, 1); }
static void ngi_prompt_cancel(ng_widget *w, void *ud) { (void)w; ngi_prompt_finish((ngi_msg_t *)ud, 0); }
NGAPI void ng_prompt(ng_app *a, const char *title, const char *message, const char *initial, ng_prompt_cb cb, void *user) {
    ng_widget *dlg = ng_dialog(a, title, 0, 0, 1), *c = ng_dialog_content(dlg), *lbl, *row, *b;
    ngi_msg_t *m = (ngi_msg_t *)NG_MALLOC(sizeof(ngi_msg_t));
    memset(m, 0, sizeof(*m));
    m->pcb = cb; m->ud = user; m->dlg = dlg;
    ((ngi_dialog_t *)dlg->data)->owned = m;
    lbl = ng_label(c, message); ng_label_set_wrap(lbl, 300); ng_pack(lbl, NG_TOP, NG_FILL_X, 0); ng_anchor(lbl, NG_W); ng_pad(lbl, 0, 4);
    m->entry = ng_entry(c); ng_pack(m->entry, NG_TOP, NG_FILL_X, 0); ng_pad(m->entry, 0, 6);
    ngi_entry_set_text(m->entry, initial ? initial : ""); ng_entry_select_all(m->entry);
    row = ng_frame(c); ng_pack(row, NG_TOP, NG_FILL_X, 0); ng_pad(row, 0, 6);
    b = ng_button(row, "Cancel"); ng_pack(b, NG_RIGHT, NG_FILL_NONE, 0); ng_pad(b, 4, 0); ng_ipad(b, 10, 0); ng_command(b, ngi_prompt_cancel, m);
    b = ng_button(row, "OK"); ng_pack(b, NG_RIGHT, NG_FILL_NONE, 0); ng_pad(b, 4, 0); ng_ipad(b, 14, 0); ng_set_bg(b, a->theme.accent); ng_command(b, ngi_prompt_ok, m);
    ng_command(m->entry, ngi_prompt_ok, m);
    ng_command(dlg, ngi_prompt_cancel, m);   /* closing with X / Esc cancels */
    ngi_dirty_layout(a);
}

/* colour dialog ----------------------------------------------------------- */
static void ngi_cdlg_finish(ngi_msg_t *m, int ok) {
    ng_app *a = m->dlg->app; ng_color_cb cb = m->ccb; void *ud = m->ud;
    ng_color c = ng_colorpicker_get(m->picker);
    ng_dialog_close(m->dlg);
    if (cb) cb(a, c, ok, ud);
}
static void ngi_cdlg_ok(ng_widget *w, void *ud) { (void)w; ngi_cdlg_finish((ngi_msg_t *)ud, 1); }
static void ngi_cdlg_cancel(ng_widget *w, void *ud) { (void)w; ngi_cdlg_finish((ngi_msg_t *)ud, 0); }
NGAPI void ng_color_dialog(ng_app *a, ng_color initial, ng_color_cb cb, void *user) {
    ng_widget *dlg = ng_dialog(a, "Choose a colour", 0, 0, 1), *c = ng_dialog_content(dlg), *row, *b;
    ngi_msg_t *m = (ngi_msg_t *)NG_MALLOC(sizeof(ngi_msg_t));
    memset(m, 0, sizeof(*m));
    m->ccb = cb; m->ud = user; m->dlg = dlg;
    ((ngi_dialog_t *)dlg->data)->owned = m;
    m->picker = ng_colorpicker(c); ng_colorpicker_set(m->picker, initial); ng_pack(m->picker, NG_TOP, NG_FILL_NONE, 0);
    row = ng_frame(c); ng_pack(row, NG_TOP, NG_FILL_X, 0); ng_pad(row, 0, 8);
    b = ng_button(row, "Cancel"); ng_pack(b, NG_RIGHT, NG_FILL_NONE, 0); ng_pad(b, 4, 0); ng_ipad(b, 10, 0); ng_command(b, ngi_cdlg_cancel, m);
    b = ng_button(row, "OK"); ng_pack(b, NG_RIGHT, NG_FILL_NONE, 0); ng_pad(b, 4, 0); ng_ipad(b, 14, 0); ng_set_bg(b, a->theme.accent); ng_command(b, ngi_cdlg_ok, m);
    ng_command(dlg, ngi_cdlg_cancel, m);
    ngi_dirty_layout(a);
}

/* ------------------------------------------------------------------------ */
/*  Custom widget                                                            */
/* ------------------------------------------------------------------------ */

typedef struct { ng_draw_cb cb; void *ud; } ngi_custom_t;
static void ngi_custom_draw(ng_widget *w, ng_app *a) {
    ngi_custom_t *d = (ngi_custom_t *)w->data;
    if (w->has_bg) ng_fill_rect(a, 0, 0, w->w, w->h, w->bg);
    if (d->cb) d->cb(w, a, w->w, w->h, d->ud);
}
static void ngi_custom_measure(ng_widget *w, ng_app *a, int *pw, int *ph) { (void)w; (void)a; *pw = 32; *ph = 32; }
static const ng_class ngc_custom = { "custom", NGC_FOCUSABLE, ngi_custom_draw, NULL, ngi_custom_measure, NULL, NULL };
NGAPI ng_widget *ng_custom(ng_widget *parent, int w, int h) {
    ng_widget *c = ngi_alloc(parent->app, parent, NG_W_CUSTOM, &ngc_custom, sizeof(ngi_custom_t));
    c->req_w = w; c->req_h = h;
    return c;
}
NGAPI void ng_custom_on_draw(ng_widget *w, ng_draw_cb cb, void *ud) { ngi_custom_t *d = (ngi_custom_t *)w->data; d->cb = cb; d->ud = ud; ngi_dirty(w->app); }

/* ------------------------------------------------------------------------ */
/*  Canvas (retained items)                                                  */
/* ------------------------------------------------------------------------ */

enum { NGI_CI_LINE = 1, NGI_CI_RECT, NGI_CI_OVAL, NGI_CI_POLY, NGI_CI_TEXT };
typedef struct { int id, type, x0, y0, x1, y1, width; ng_color fill, outline; int *pts, npts; char *text; } ngi_citem;
typedef struct { ngi_citem *it; int n, cap, next_id; ng_draw_cb cb; void *ud; ng_color bgc; int has_bgc; } ngi_canvas_t;

static void ngi_canvas_measure(ng_widget *w, ng_app *a, int *pw, int *ph) { (void)w; (void)a; *pw = 200; *ph = 150; }
static void ngi_canvas_draw(ng_widget *w, ng_app *a) {
    ngi_canvas_t *d = (ngi_canvas_t *)w->data;
    ng_theme *t = &a->theme; int i;
    ng_fill_rect(a, 0, 0, w->w, w->h, d->has_bgc ? d->bgc : t->input_bg);
    if (d->cb) d->cb(w, a, w->w, w->h, d->ud);
    for (i = 0; i < d->n; i++) {
        ngi_citem *c = &d->it[i];
        switch (c->type) {
        case NGI_CI_LINE: ng_draw_line_w(a, c->x0, c->y0, c->x1, c->y1, c->width, c->outline); break;
        case NGI_CI_RECT:
            if (c->fill.a) ng_fill_rect(a, ngi_mini(c->x0, c->x1), ngi_mini(c->y0, c->y1), abs(c->x1 - c->x0), abs(c->y1 - c->y0), c->fill);
            if (c->outline.a) ng_draw_rect(a, ngi_mini(c->x0, c->x1), ngi_mini(c->y0, c->y1), abs(c->x1 - c->x0) + 1, abs(c->y1 - c->y0) + 1, c->outline);
            break;
        case NGI_CI_OVAL: {
            int cx = (c->x0 + c->x1) / 2, cy = (c->y0 + c->y1) / 2, rx = abs(c->x1 - c->x0) / 2, ry = abs(c->y1 - c->y0) / 2;
            if (c->fill.a) ng_fill_ellipse(a, cx, cy, rx, ry, c->fill);
            if (c->outline.a) ng_draw_ellipse(a, cx, cy, rx, ry, c->outline);
        } break;
        case NGI_CI_POLY:
            if (c->fill.a) ng_fill_polygon(a, c->pts, c->npts, c->fill);
            if (c->outline.a) ng_draw_polygon(a, c->pts, c->npts, c->outline);
            break;
        case NGI_CI_TEXT: ng_draw_text(a, c->x0, c->y0, c->text, c->outline, w->font); break;
        default: break;
        }
    }
    ng_draw_rect(a, 0, 0, w->w, w->h, t->border);
}
static void ngi_canvas_destroy(ng_widget *w) {
    ngi_canvas_t *d = (ngi_canvas_t *)w->data; int i;
    for (i = 0; i < d->n; i++) { if (d->it[i].pts) { NG_FREE(d->it[i].pts); } if (d->it[i].text) NG_FREE(d->it[i].text); }
    if (d->it) NG_FREE(d->it);
}
static const ng_class ngc_canvas = { "canvas", NGC_FOCUSABLE, ngi_canvas_draw, NULL, ngi_canvas_measure, NULL, ngi_canvas_destroy };
NGAPI ng_widget *ng_canvas(ng_widget *parent, int w, int h) {
    ng_widget *c = ngi_alloc(parent->app, parent, NG_W_CANVAS, &ngc_canvas, sizeof(ngi_canvas_t));
    c->req_w = w; c->req_h = h; c->cursor = NG_CURSOR_CROSS;
    ((ngi_canvas_t *)c->data)->next_id = 1;
    return c;
}
static ngi_citem *ngi_canvas_new(ng_widget *w, int type) {
    ngi_canvas_t *d = (ngi_canvas_t *)w->data; ngi_citem *it;
    NGI_GROW(d->it, d->n, d->cap, ngi_citem);
    it = &d->it[d->n++];
    memset(it, 0, sizeof(*it));
    it->id = d->next_id++; it->type = type; it->width = 1;
    ngi_dirty(w->app);
    return it;
}
NGAPI int ng_canvas_line(ng_widget *w, int x0, int y0, int x1, int y1, ng_color col, int width) {
    ngi_citem *c = ngi_canvas_new(w, NGI_CI_LINE);
    c->x0 = x0; c->y0 = y0; c->x1 = x1; c->y1 = y1; c->outline = col; c->width = width < 1 ? 1 : width;
    return c->id;
}
NGAPI int ng_canvas_rect(ng_widget *w, int x0, int y0, int x1, int y1, ng_color fill, ng_color outline) {
    ngi_citem *c = ngi_canvas_new(w, NGI_CI_RECT);
    c->x0 = x0; c->y0 = y0; c->x1 = x1; c->y1 = y1; c->fill = fill; c->outline = outline;
    return c->id;
}
NGAPI int ng_canvas_oval(ng_widget *w, int x0, int y0, int x1, int y1, ng_color fill, ng_color outline) {
    ngi_citem *c = ngi_canvas_new(w, NGI_CI_OVAL);
    c->x0 = x0; c->y0 = y0; c->x1 = x1; c->y1 = y1; c->fill = fill; c->outline = outline;
    return c->id;
}
NGAPI int ng_canvas_polygon(ng_widget *w, const int *xy, int n, ng_color fill, ng_color outline) {
    ngi_citem *c = ngi_canvas_new(w, NGI_CI_POLY);
    int i, minx = xy[0], miny = xy[1], maxx = xy[0], maxy = xy[1];
    c->pts = (int *)NG_MALLOC(sizeof(int) * 2 * (size_t)n); memcpy(c->pts, xy, sizeof(int) * 2 * (size_t)n); c->npts = n;
    for (i = 0; i < n; i++) { minx = ngi_mini(minx, xy[i * 2]); maxx = ngi_maxi(maxx, xy[i * 2]); miny = ngi_mini(miny, xy[i * 2 + 1]); maxy = ngi_maxi(maxy, xy[i * 2 + 1]); }
    c->x0 = minx; c->y0 = miny; c->x1 = maxx; c->y1 = maxy; c->fill = fill; c->outline = outline;
    return c->id;
}
NGAPI int ng_canvas_text(ng_widget *w, int x, int y, const char *text, ng_color col) {
    ngi_citem *c = ngi_canvas_new(w, NGI_CI_TEXT);
    c->x0 = x; c->y0 = y; c->text = ngi_strdup(text); c->outline = col;
    c->x1 = x + ng_text_width(w->app, text, w->font); c->y1 = y + w->app->fh[w->font];
    return c->id;
}
static ngi_citem *ngi_canvas_find(ng_widget *w, int id) {
    ngi_canvas_t *d = (ngi_canvas_t *)w->data; int i;
    for (i = 0; i < d->n; i++) if (d->it[i].id == id) return &d->it[i];
    return NULL;
}
NGAPI void ng_canvas_move(ng_widget *w, int id, int dx, int dy) {
    ngi_citem *c = ngi_canvas_find(w, id); int i;
    if (!c) return;
    c->x0 += dx; c->x1 += dx; c->y0 += dy; c->y1 += dy;
    for (i = 0; i < c->npts; i++) { c->pts[i * 2] += dx; c->pts[i * 2 + 1] += dy; }
    ngi_dirty(w->app);
}
NGAPI void ng_canvas_delete(ng_widget *w, int id) {
    ngi_canvas_t *d = (ngi_canvas_t *)w->data; int i;
    for (i = 0; i < d->n; i++) if (d->it[i].id == id) {
        if (d->it[i].pts) NG_FREE(d->it[i].pts);
        if (d->it[i].text) NG_FREE(d->it[i].text);
        memmove(&d->it[i], &d->it[i + 1], sizeof(ngi_citem) * (size_t)(d->n - i - 1));
        d->n--; ngi_dirty(w->app); return;
    }
}
NGAPI void ng_canvas_clear(ng_widget *w) {
    ngi_canvas_t *d = (ngi_canvas_t *)w->data;
    while (d->n > 0) ng_canvas_delete(w, d->it[d->n - 1].id);
}
NGAPI void ng_canvas_set_color(ng_widget *w, int id, ng_color fill, ng_color outline) {
    ngi_citem *c = ngi_canvas_find(w, id);
    if (c) { c->fill = fill; c->outline = outline; ngi_dirty(w->app); }
}
NGAPI int ng_canvas_item_at(const ng_widget *w, int x, int y) {
    ngi_canvas_t *d = (ngi_canvas_t *)w->data; int i;
    for (i = d->n - 1; i >= 0; i--) {
        ngi_citem *c = &d->it[i];
        int minx = ngi_mini(c->x0, c->x1) - 2, maxx = ngi_maxi(c->x0, c->x1) + 2, miny = ngi_mini(c->y0, c->y1) - 2, maxy = ngi_maxi(c->y0, c->y1) + 2;
        if (x < minx || x > maxx || y < miny || y > maxy) continue;
        if (c->type == NGI_CI_OVAL) {
            double rx = (maxx - minx) / 2.0 - 2, ry = (maxy - miny) / 2.0 - 2, dx = x - (minx + maxx) / 2.0, dy = y - (miny + maxy) / 2.0;
            if (rx <= 0 || ry <= 0 || (dx * dx) / (rx * rx) + (dy * dy) / (ry * ry) > 1.2) continue;
        }
        return c->id;
    }
    return 0;
}
NGAPI void ng_canvas_on_draw(ng_widget *w, ng_draw_cb cb, void *ud) { ngi_canvas_t *d = (ngi_canvas_t *)w->data; d->cb = cb; d->ud = ud; ngi_dirty(w->app); }
NGAPI void ng_canvas_set_background(ng_widget *w, ng_color c) { ngi_canvas_t *d = (ngi_canvas_t *)w->data; d->bgc = c; d->has_bgc = 1; ngi_dirty(w->app); }

/* ------------------------------------------------------------------------ */
/*  GLView                                                                   */
/* ------------------------------------------------------------------------ */

typedef struct { ng_gl_cb cb; void *ud; int continuous; } ngi_glview_t;
static void ngi_glview_measure(ng_widget *w, ng_app *a, int *pw, int *ph) { (void)w; (void)a; *pw = 200; *ph = 150; }
static void ngi_glview_draw(ng_widget *w, ng_app *a) {
    ngi_glview_t *d = (ngi_glview_t *)w->data;
    if ((a->plat->caps & NG_CAP_GL) && a->plat->gl_begin && a->plat->gl_end) {
        a->plat->gl_begin(a->plat, a->ox, a->oy, w->w, w->h);
        if (d->cb) d->cb(w, w->w, w->h, d->ud);
        a->plat->gl_end(a->plat);
        if (d->continuous) a->animating = 1;
    } else {
        int x, y; const char *msg = "OpenGL view (not supported by this back end)";
        for (y = 0; y < w->h; y += 12) for (x = 0; x < w->w; x += 12)
            ng_fill_rect(a, x, y, ngi_mini(12, w->w - x), ngi_mini(12, w->h - y), ((x / 12 + y / 12) & 1) ? ng_hex(0x2A2F3A) : ng_hex(0x232731));
        ng_draw_text(a, (w->w - ng_text_width(a, msg, NG_FONT_NORMAL)) / 2, (w->h - a->fh[NG_FONT_NORMAL]) / 2, msg, ng_hex(0x9AA3B4), NG_FONT_NORMAL);
    }
    ng_draw_rect(a, 0, 0, w->w, w->h, a->theme.border);
}
static const ng_class ngc_glview = { "glview", NGC_FOCUSABLE, ngi_glview_draw, NULL, ngi_glview_measure, NULL, NULL };
NGAPI ng_widget *ng_glview(ng_widget *parent, int w, int h) {
    ng_widget *g = ngi_alloc(parent->app, parent, NG_W_GLVIEW, &ngc_glview, sizeof(ngi_glview_t));
    g->req_w = w; g->req_h = h;
    return g;
}
NGAPI void ng_glview_on_render(ng_widget *w, ng_gl_cb cb, void *ud) { ngi_glview_t *d = (ngi_glview_t *)w->data; d->cb = cb; d->ud = ud; ngi_dirty(w->app); }
NGAPI void ng_glview_set_continuous(ng_widget *w, int on) { ((ngi_glview_t *)w->data)->continuous = on; ngi_dirty(w->app); }

/* ------------------------------------------------------------------------ */
/*  Colour picker                                                            */
/* ------------------------------------------------------------------------ */

typedef struct { float h, s, v; int alpha, drag; } ngi_cp_t;
#define NGI_CP_SVW 176
#define NGI_CP_SVH 124
#define NGI_CP_HUEX 184
#define NGI_CP_HUEW 18
#define NGI_CP_ALPHAY 132

static ng_color ngi_cp_color(const ngi_cp_t *d) { ng_color c; ng_hsv_to_rgb(d->h, d->s, d->v, &c); c.a = (unsigned char)d->alpha; return c; }
static void ngi_cp_measure(ng_widget *w, ng_app *a, int *pw, int *ph) { (void)w; *pw = NGI_CP_HUEX + NGI_CP_HUEW + 2; *ph = NGI_CP_ALPHAY + 14 + 10 + a->fh[NG_FONT_NORMAL] + 6 + 28; }
static void ngi_cp_draw(ng_widget *w, ng_app *a) {
    ngi_cp_t *d = (ngi_cp_t *)w->data;
    ng_theme *t = &a->theme;
    int cx, cy, cols = NGI_CP_SVW / 4, rows = NGI_CP_SVH / 4, y;
    ng_color cur = ngi_cp_color(d), c;
    char buf[64];
    for (cy = 0; cy < rows; cy++) for (cx = 0; cx < cols; cx++) {
        ng_hsv_to_rgb(d->h, (float)cx / (float)(cols - 1), 1.f - (float)cy / (float)(rows - 1), &c);
        ng_fill_rect(a, cx * 4, cy * 4, 4, 4, c);
    }
    ng_draw_rect(a, -1, -1, NGI_CP_SVW + 2, NGI_CP_SVH + 2, t->border);
    { int px = (int)(d->s * (NGI_CP_SVW - 1)), py = (int)((1.f - d->v) * (NGI_CP_SVH - 1));
      ng_draw_circle(a, px, py, 5, ng_rgb(255, 255, 255)); ng_draw_circle(a, px, py, 6, ng_rgb(0, 0, 0)); }
    for (y = 0; y < NGI_CP_SVH; y++) { ng_hsv_to_rgb(360.f * (float)y / (float)NGI_CP_SVH, 1.f, 1.f, &c); ng_fill_rect(a, NGI_CP_HUEX, y, NGI_CP_HUEW, 1, c); }
    ng_draw_rect(a, NGI_CP_HUEX - 1, -1, NGI_CP_HUEW + 2, NGI_CP_SVH + 2, t->border);
    { int hy = (int)(d->h / 360.f * (NGI_CP_SVH - 1)); ng_draw_rect(a, NGI_CP_HUEX - 2, hy - 2, NGI_CP_HUEW + 4, 5, ng_rgb(255, 255, 255)); ng_draw_rect(a, NGI_CP_HUEX - 3, hy - 3, NGI_CP_HUEW + 6, 7, ng_rgb(0, 0, 0)); }
    /* alpha bar */
    for (cx = 0; cx < NGI_CP_SVW; cx += 4) {
        ng_color base = ng_hex(((cx / 4) & 1) ? 0xFFFFFF : 0xC8C8C8), top;
        ng_fill_rect(a, cx, NGI_CP_ALPHAY, 4, 7, base);
        ng_fill_rect(a, cx, NGI_CP_ALPHAY + 7, 4, 7, ng_hex(((cx / 4) & 1) ? 0xC8C8C8 : 0xFFFFFF));
        top = ng_color_mix(base, ng_rgb(cur.r, cur.g, cur.b), (float)cx / (float)NGI_CP_SVW);
        ng_fill_rect(a, cx, NGI_CP_ALPHAY, 4, 7, top);
        top = ng_color_mix(ng_hex(((cx / 4) & 1) ? 0xC8C8C8 : 0xFFFFFF), ng_rgb(cur.r, cur.g, cur.b), (float)cx / (float)NGI_CP_SVW);
        ng_fill_rect(a, cx, NGI_CP_ALPHAY + 7, 4, 7, top);
    }
    ng_draw_rect(a, -1, NGI_CP_ALPHAY - 1, NGI_CP_SVW + 2, 16, t->border);
    { int ax = d->alpha * (NGI_CP_SVW - 1) / 255; ng_draw_rect(a, ax - 2, NGI_CP_ALPHAY - 2, 5, 18, ng_rgb(255, 255, 255)); ng_draw_rect(a, ax - 3, NGI_CP_ALPHAY - 3, 7, 20, ng_rgb(0, 0, 0)); }
    /* preview + text */
    y = NGI_CP_ALPHAY + 14 + 10;
    for (cx = 0; cx < 28; cx += 7) { ng_fill_rect(a, cx, y, 7, 7, ng_hex(((cx / 7) & 1) ? 0xC8C8C8 : 0xFFFFFF)); ng_fill_rect(a, cx, y + 7, 7, 7, ng_hex(((cx / 7) & 1) ? 0xFFFFFF : 0xC8C8C8)); ng_fill_rect(a, cx, y + 14, 7, 7, ng_hex(((cx / 7) & 1) ? 0xC8C8C8 : 0xFFFFFF)); }
    ng_fill_rect(a, 0, y, 28, 21, cur);
    ng_draw_rect(a, -1, y - 1, 30, 23, t->border);
    snprintf(buf, sizeof buf, "#%02X%02X%02X  a=%d", cur.r, cur.g, cur.b, cur.a);
    ng_draw_text(a, 38, y + (21 - a->fh[NG_FONT_MONO]) / 2, buf, t->fg, NG_FONT_MONO);
}
static void ngi_cp_pick(ng_widget *w, ngi_cp_t *d, int mx, int my) {
    if (d->drag == 1) { d->s = ngi_clampf((float)mx / (float)(NGI_CP_SVW - 1), 0.f, 1.f); d->v = 1.f - ngi_clampf((float)my / (float)(NGI_CP_SVH - 1), 0.f, 1.f); }
    else if (d->drag == 2) d->h = ngi_clampf((float)my / (float)(NGI_CP_SVH - 1), 0.f, 1.f) * 359.f;
    else if (d->drag == 3) d->alpha = (int)(ngi_clampf((float)mx / (float)(NGI_CP_SVW - 1), 0.f, 1.f) * 255.f + .5f);
    ngi_fire_both(w);
}
static int ngi_cp_event(ng_widget *w, ng_app *a, const ng_event *ev) {
    ngi_cp_t *d = (ngi_cp_t *)w->data; (void)a;
    if (ev->type == NG_EV_MOUSE_DOWN && ev->button == NG_MOUSE_LEFT) {
        if (ngi_inside(ev->x, ev->y, 0, 0, NGI_CP_SVW, NGI_CP_SVH)) d->drag = 1;
        else if (ngi_inside(ev->x, ev->y, NGI_CP_HUEX, 0, NGI_CP_HUEW, NGI_CP_SVH)) d->drag = 2;
        else if (ngi_inside(ev->x, ev->y, 0, NGI_CP_ALPHAY, NGI_CP_SVW, 14)) d->drag = 3;
        else return 0;
        ngi_cp_pick(w, d, ev->x, ev->y);
        return 1;
    }
    if (ev->type == NG_EV_MOUSE_MOVE && d->drag) { ngi_cp_pick(w, d, ev->x, ev->y); return 1; }
    if (ev->type == NG_EV_MOUSE_UP && d->drag) { d->drag = 0; return 1; }
    return 0;
}
static const ng_class ngc_cp = { "colorpicker", 0, ngi_cp_draw, ngi_cp_event, ngi_cp_measure, NULL, NULL };
NGAPI ng_widget *ng_colorpicker(ng_widget *parent) {
    ng_widget *w = ngi_alloc(parent->app, parent, NG_W_COLORPICKER, &ngc_cp, sizeof(ngi_cp_t));
    ngi_cp_t *d = (ngi_cp_t *)w->data;
    d->h = 210.f; d->s = .7f; d->v = .95f; d->alpha = 255;
    return w;
}
NGAPI void ng_colorpicker_set(ng_widget *w, ng_color c) {
    ngi_cp_t *d = (ngi_cp_t *)w->data; float h, s, v;
    ng_rgb_to_hsv(c, &h, &s, &v);
    if (s > 0.001f && v > 0.001f) d->h = h;
    d->s = s; d->v = v; d->alpha = c.a; ngi_dirty(w->app);
}
NGAPI ng_color ng_colorpicker_get(const ng_widget *w) { return ngi_cp_color((ngi_cp_t *)w->data); }

/* ------------------------------------------------------------------------ */
/*  Calendar                                                                 */
/* ------------------------------------------------------------------------ */

typedef struct { int year, month, day, vy, vm; } ngi_cal_t;
static const char *ngi_month_names[12] = { "January", "February", "March", "April", "May", "June", "July", "August", "September", "October", "November", "December" };
static int ngi_dim(int y, int m) {
    static const int d[12] = { 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };
    if (m == 2 && ((y % 4 == 0 && y % 100 != 0) || y % 400 == 0)) return 29;
    return d[ngi_clampi(m, 1, 12) - 1];
}
static int ngi_dow(int y, int m, int d) {
    static const int t[12] = { 0, 3, 2, 5, 0, 3, 5, 1, 4, 6, 2, 4 };
    if (m < 3) y--;
    return (y + y / 4 - y / 100 + y / 400 + t[m - 1] + d) % 7;
}
#define NGI_CAL_CW 34
#define NGI_CAL_RH 26
#define NGI_CAL_HEAD 34
static void ngi_cal_measure(ng_widget *w, ng_app *a, int *pw, int *ph) { (void)w; (void)a; *pw = NGI_CAL_CW * 7 + 2; *ph = NGI_CAL_HEAD + 22 + NGI_CAL_RH * 6 + 4; }
static void ngi_cal_cell(ngi_cal_t *d, int idx, int *y, int *m, int *day) {
    int first = ngi_dow(d->vy, d->vm, 1), dd = idx - first + 1, py = d->vy, pm = d->vm;
    if (dd < 1) { pm--; if (pm < 1) { pm = 12; py--; } dd += ngi_dim(py, pm); }
    else if (dd > ngi_dim(d->vy, d->vm)) { dd -= ngi_dim(d->vy, d->vm); pm++; if (pm > 12) { pm = 1; py++; } }
    *y = py; *m = pm; *day = dd;
}
static void ngi_cal_draw(ng_widget *w, ng_app *a) {
    ngi_cal_t *d = (ngi_cal_t *)w->data;
    ng_theme *t = &a->theme;
    static const char *wd[7] = { "Su", "Mo", "Tu", "We", "Th", "Fr", "Sa" };
    char buf[64]; int i, tw; time_t now = time(NULL); struct tm *tm = localtime(&now);
    ng_fill_round_rect(a, 0, 0, w->w, w->h, t->radius, t->panel);
    ng_draw_round_rect(a, 0, 0, w->w, w->h, t->radius, t->border);
    snprintf(buf, sizeof buf, "%s %d", ngi_month_names[d->vm - 1], d->vy);
    tw = ng_text_width(a, buf, NG_FONT_BOLD);
    ng_draw_text(a, (w->w - tw) / 2, (NGI_CAL_HEAD - a->fh[NG_FONT_BOLD]) / 2, buf, t->fg, NG_FONT_BOLD);
    ng_draw_arrow(a, 18, NGI_CAL_HEAD / 2, 4, NG_LEFT, t->fg_dim);
    ng_draw_arrow(a, w->w - 18, NGI_CAL_HEAD / 2, 4, NG_RIGHT, t->fg_dim);
    for (i = 0; i < 7; i++) ng_draw_text(a, 1 + i * NGI_CAL_CW + (NGI_CAL_CW - ng_text_width(a, wd[i], NG_FONT_SMALL)) / 2, NGI_CAL_HEAD + 4, wd[i], t->fg_dim, NG_FONT_SMALL);
    ng_fill_rect(a, 6, NGI_CAL_HEAD + 19, w->w - 12, 1, t->border_light);
    for (i = 0; i < 42; i++) {
        int y, m, dd, cx = 1 + (i % 7) * NGI_CAL_CW, cy = NGI_CAL_HEAD + 22 + (i / 7) * NGI_CAL_RH;
        int cur = 0, sel, today; ng_color tc;
        ngi_cal_cell(d, i, &y, &m, &dd);
        cur = (m == d->vm);
        sel = (y == d->year && m == d->month && dd == d->day);
        today = tm && y == tm->tm_year + 1900 && m == tm->tm_mon + 1 && dd == tm->tm_mday;
        tc = cur ? t->fg : t->fg_disabled;
        if (sel) { ng_fill_round_rect(a, cx + 3, cy + 1, NGI_CAL_CW - 6, NGI_CAL_RH - 2, t->radius + 2, t->accent); tc = t->accent_fg; }
        else if (today) ng_draw_round_rect(a, cx + 3, cy + 1, NGI_CAL_CW - 6, NGI_CAL_RH - 2, t->radius + 2, t->accent);
        snprintf(buf, sizeof buf, "%d", dd);
        ng_draw_text(a, cx + (NGI_CAL_CW - ng_text_width(a, buf, NG_FONT_NORMAL)) / 2, cy + (NGI_CAL_RH - a->fh[NG_FONT_NORMAL]) / 2, buf, tc, NG_FONT_NORMAL);
    }
}
static void ngi_cal_shift_month(ngi_cal_t *d, int delta) {
    d->vm += delta;
    while (d->vm < 1) { d->vm += 12; d->vy--; }
    while (d->vm > 12) { d->vm -= 12; d->vy++; }
}
static void ngi_cal_select(ng_widget *w, int y, int m, int dd) {
    ngi_cal_t *d = (ngi_cal_t *)w->data;
    d->year = y; d->month = m; d->day = dd; d->vy = y; d->vm = m;
    ngi_fire_both(w);
}
static int ngi_cal_event(ng_widget *w, ng_app *a, const ng_event *ev) {
    ngi_cal_t *d = (ngi_cal_t *)w->data; (void)a;
    if (ev->type == NG_EV_MOUSE_DOWN && ev->button == NG_MOUSE_LEFT) {
        if (ev->y < NGI_CAL_HEAD) { if (ev->x < 36) ngi_cal_shift_month(d, -1); else if (ev->x > w->w - 36) ngi_cal_shift_month(d, 1); return 1; }
        if (ev->y >= NGI_CAL_HEAD + 22) {
            int col = (ev->x - 1) / NGI_CAL_CW, row = (ev->y - NGI_CAL_HEAD - 22) / NGI_CAL_RH, y, m, dd;
            if (col >= 0 && col < 7 && row >= 0 && row < 6) { ngi_cal_cell(d, row * 7 + col, &y, &m, &dd); ngi_cal_select(w, y, m, dd); }
        }
        return 1;
    }
    if (ev->type == NG_EV_WHEEL) { ngi_cal_shift_month(d, ev->dy > 0 ? -1 : 1); return 1; }
    if (ev->type == NG_EV_KEY_DOWN) {
        int step = 0;
        switch (ev->key) {
            case NG_KEY_LEFT: step = -1; break; case NG_KEY_RIGHT: step = 1; break;
            case NG_KEY_UP: step = -7; break; case NG_KEY_DOWN: step = 7; break;
            case NG_KEY_PAGEUP: ngi_cal_shift_month(d, -1); return 1;
            case NG_KEY_PAGEDOWN: ngi_cal_shift_month(d, 1); return 1;
            default: return 0;
        }
        { int y = d->year, m = d->month, dd = d->day + step;
          while (dd < 1) { m--; if (m < 1) { m = 12; y--; } dd += ngi_dim(y, m); }
          while (dd > ngi_dim(y, m)) { dd -= ngi_dim(y, m); m++; if (m > 12) { m = 1; y++; } }
          ngi_cal_select(w, y, m, dd); }
        return 1;
    }
    return 0;
}
static const ng_class ngc_cal = { "calendar", NGC_FOCUSABLE, ngi_cal_draw, ngi_cal_event, ngi_cal_measure, NULL, NULL };
NGAPI ng_widget *ng_calendar(ng_widget *parent) {
    ng_widget *w = ngi_alloc(parent->app, parent, NG_W_CALENDAR, &ngc_cal, sizeof(ngi_cal_t));
    ngi_cal_t *d = (ngi_cal_t *)w->data;
    time_t now = time(NULL); struct tm *tm = localtime(&now);
    d->year = d->vy = tm ? tm->tm_year + 1900 : 2025; d->month = d->vm = tm ? tm->tm_mon + 1 : 1; d->day = tm ? tm->tm_mday : 1;
    return w;
}
NGAPI void ng_calendar_set(ng_widget *w, int y, int m, int d) {
    ngi_cal_t *c = (ngi_cal_t *)w->data;
    c->year = c->vy = y; c->month = c->vm = ngi_clampi(m, 1, 12); c->day = ngi_clampi(d, 1, ngi_dim(y, c->month)); ngi_dirty(w->app);
}
NGAPI void ng_calendar_get(const ng_widget *w, int *y, int *m, int *d) {
    ngi_cal_t *c = (ngi_cal_t *)w->data;
    if (y) { *y = c->year; } if (m) { *m = c->month; } if (d) *d = c->day;
}

/* ------------------------------------------------------------------------ */
/*  Chart                                                                    */
/* ------------------------------------------------------------------------ */

#define NGI_CHART_PTS 256
#define NGI_CHART_SERIES 8
typedef struct { char *name; ng_color color; float v[NGI_CHART_PTS]; int count; } ngi_series;
typedef struct { ngi_series s[NGI_CHART_SERIES]; int n; float min, max; int bars; } ngi_chart_t;

static void ngi_chart_measure(ng_widget *w, ng_app *a, int *pw, int *ph) { (void)w; (void)a; *pw = 280; *ph = 160; }
static void ngi_chart_draw(ng_widget *w, ng_app *a) {
    ngi_chart_t *d = (ngi_chart_t *)w->data;
    ng_theme *t = &a->theme;
    int i, k, maxn = 0, px = 44, py = 10, pw = w->w - px - 10, ph = w->h - py - 20, lx;
    float lo = d->min, hi = d->max;
    char buf[32];
    ng_fill_round_rect(a, 0, 0, w->w, w->h, t->radius, t->panel);
    ng_draw_round_rect(a, 0, 0, w->w, w->h, t->radius, t->border);
    for (k = 0; k < d->n; k++) maxn = ngi_maxi(maxn, d->s[k].count);
    if (lo == hi) {
        lo = 1e30f; hi = -1e30f;
        for (k = 0; k < d->n; k++) for (i = 0; i < d->s[k].count; i++) { if (d->s[k].v[i] < lo) { lo = d->s[k].v[i]; } if (d->s[k].v[i] > hi) hi = d->s[k].v[i]; }
        if (lo > hi) { lo = 0.f; hi = 1.f; }
        if (hi - lo < 1e-6f) { hi = lo + 1.f; }
        { float pad = (hi - lo) * 0.1f; lo -= pad; hi += pad; }
    }
    if (pw < 10 || ph < 10) return;
    for (i = 0; i <= 4; i++) {
        int y = py + ph * i / 4; float v = hi - (hi - lo) * (float)i / 4.f;
        ng_fill_rect(a, px, y, pw, 1, t->border_light);
        snprintf(buf, sizeof buf, "%.4g", v);
        ng_draw_text(a, px - 6 - ng_text_width(a, buf, NG_FONT_SMALL), y - a->fh[NG_FONT_SMALL] / 2, buf, t->fg_dim, NG_FONT_SMALL);
    }
    ng_push_clip(a, px, py, pw + 1, ph + 1);
    for (k = 0; k < d->n; k++) {
        ngi_series *s = &d->s[k];
        int step = d->bars ? ngi_maxi(6, pw / ngi_maxi(maxn, 1)) : ngi_maxi(2, pw / ngi_maxi(NGI_CHART_PTS / 2, 1));
        int shown = ngi_mini(s->count, pw / step + 1), prevx = 0, prevy = 0, bw = ngi_maxi(2, step / ngi_maxi(d->n, 1) - 1);
        int *poly = NULL;
        if (!d->bars && shown > 1) poly = (int *)NG_MALLOC(sizeof(int) * (size_t)(shown + 2) * 2);
        for (i = 0; i < shown; i++) {
            float v = s->v[s->count - shown + i];
            int x = px + pw - (shown - 1 - i) * step - 1, y = py + ph - (int)((v - lo) / (hi - lo) * (float)ph);
            if (d->bars) { int bx = px + pw - (shown - i) * step + k * (bw + 1); ng_fill_rect(a, bx, y, bw, py + ph - y, s->color); }
            else {
                if (poly) { poly[i * 2] = x; poly[i * 2 + 1] = y; }
                if (i > 0) ng_draw_line_w(a, prevx, prevy, x, y, 2, s->color);
                prevx = x; prevy = y;
            }
        }
        if (poly) {
            poly[shown * 2] = px + pw - 1; poly[shown * 2 + 1] = py + ph; poly[shown * 2 + 2] = px + pw - (shown - 1) * step - 1; poly[shown * 2 + 3] = py + ph;
            ng_fill_polygon(a, poly, shown + 2, ng_color_alpha(s->color, 36));
            NG_FREE(poly);
        }
    }
    ng_pop_clip(a);
    ng_draw_rect(a, px, py, pw + 1, ph + 1, t->border);
    lx = px + 8;
    for (k = 0; k < d->n; k++) {
        ng_fill_rect(a, lx, py + 6, 10, 3, d->s[k].color);
        ng_draw_text(a, lx + 14, py + 3, d->s[k].name, t->fg_dim, NG_FONT_SMALL);
        lx += 24 + ng_text_width(a, d->s[k].name, NG_FONT_SMALL);
    }
}
static void ngi_chart_destroy(ng_widget *w) { ngi_chart_t *d = (ngi_chart_t *)w->data; int i; for (i = 0; i < d->n; i++) if (d->s[i].name) NG_FREE(d->s[i].name); }
static const ng_class ngc_chart = { "chart", 0, ngi_chart_draw, NULL, ngi_chart_measure, NULL, ngi_chart_destroy };
NGAPI ng_widget *ng_chart(ng_widget *parent) { return ngi_alloc(parent->app, parent, NG_W_CHART, &ngc_chart, sizeof(ngi_chart_t)); }
NGAPI int ng_chart_add_series(ng_widget *w, const char *name, ng_color color) {
    ngi_chart_t *d = (ngi_chart_t *)w->data;
    if (d->n >= NGI_CHART_SERIES) return -1;
    d->s[d->n].name = ngi_strdup(name ? name : ""); d->s[d->n].color = color; d->s[d->n].count = 0;
    ngi_dirty(w->app);
    return d->n++;
}
NGAPI void ng_chart_push(ng_widget *w, int series, float value) {
    ngi_chart_t *d = (ngi_chart_t *)w->data; ngi_series *s;
    if (series < 0 || series >= d->n) return;
    s = &d->s[series];
    if (s->count >= NGI_CHART_PTS) { memmove(s->v, s->v + 1, sizeof(float) * (NGI_CHART_PTS - 1)); s->count = NGI_CHART_PTS - 1; }
    s->v[s->count++] = value;
    ngi_dirty(w->app);
}
NGAPI void ng_chart_clear(ng_widget *w) { ngi_chart_t *d = (ngi_chart_t *)w->data; int i; for (i = 0; i < d->n; i++) d->s[i].count = 0; ngi_dirty(w->app); }
NGAPI void ng_chart_set_range(ng_widget *w, float mn, float mx) { ngi_chart_t *d = (ngi_chart_t *)w->data; d->min = mn; d->max = mx; ngi_dirty(w->app); }
NGAPI void ng_chart_set_bars(ng_widget *w, int bars) { ((ngi_chart_t *)w->data)->bars = bars; ngi_dirty(w->app); }

/* ------------------------------------------------------------------------ */
/*  Console                                                                  */
/* ------------------------------------------------------------------------ */

#define NGI_CON_MAX 1000
typedef struct { char *s; ng_color c; } ngi_conline;
typedef struct { ngi_conline *l; int n, cap; ngi_sb sb; int stick; } ngi_console_t;

static void ngi_console_measure(ng_widget *w, ng_app *a, int *pw, int *ph) { (void)w; *pw = 300; *ph = (a->fh[NG_FONT_MONO] + 3) * 8 + 8; }
static void ngi_console_draw(ng_widget *w, ng_app *a) {
    ngi_console_t *d = (ngi_console_t *)w->data;
    ng_theme *t = &a->theme;
    int lh = a->fh[NG_FONT_MONO] + 3, i, first, sbw;
    d->sb.range = d->n * lh + 8; d->sb.page = w->h - 2;
    if (d->stick) d->sb.pos = ngi_maxi(0, d->sb.range - d->sb.page);
    ngi_sb_clamp(&d->sb);
    sbw = d->sb.range > d->sb.page ? t->scrollbar_w : 0;
    ng_fill_round_rect(a, 0, 0, w->w, w->h, t->radius, ng_hex(0x14171D));
    ng_push_clip(a, 1, 1, w->w - 2 - sbw, w->h - 2);
    first = ngi_maxi(0, (d->sb.pos - 4) / lh);
    for (i = first; i < d->n; i++) {
        int y = 4 + i * lh - d->sb.pos;
        if (y > w->h) break;
        ng_draw_text(a, 8, y + 1, d->l[i].s, d->l[i].c, NG_FONT_MONO);
    }
    ng_pop_clip(a);
    if (sbw) ngi_sb_draw(a, &d->sb, w->w - sbw - 1, 1, sbw, w->h - 2, 0);
    ng_draw_round_rect(a, 0, 0, w->w, w->h, t->radius, t->border);
}
static int ngi_console_event(ng_widget *w, ng_app *a, const ng_event *ev) {
    ngi_console_t *d = (ngi_console_t *)w->data;
    int sbw = a->theme.scrollbar_w, r = 0;
    if (ev->type == NG_EV_WHEEL) { d->sb.pos -= ev->dy * 3 * (a->fh[NG_FONT_MONO] + 3); ngi_sb_clamp(&d->sb); d->stick = d->sb.pos >= ngi_sb_max(&d->sb); return 1; }
    if (ev->type == NG_EV_MOUSE_DOWN || ev->type == NG_EV_MOUSE_MOVE || ev->type == NG_EV_MOUSE_UP) {
        r = ngi_sb_event(&d->sb, ev, w->w - sbw - 1, 1, sbw, w->h - 2);
        if (r) d->stick = d->sb.pos >= ngi_sb_max(&d->sb);
    }
    return r != 0;
}
static void ngi_console_destroy(ng_widget *w) { ngi_console_t *d = (ngi_console_t *)w->data; int i; for (i = 0; i < d->n; i++) NG_FREE(d->l[i].s); if (d->l) NG_FREE(d->l); }
static const ng_class ngc_console = { "console", 0, ngi_console_draw, ngi_console_event, ngi_console_measure, NULL, ngi_console_destroy };
NGAPI ng_widget *ng_console(ng_widget *parent) {
    ng_widget *w = ngi_alloc(parent->app, parent, NG_W_CONSOLE, &ngc_console, sizeof(ngi_console_t));
    ((ngi_console_t *)w->data)->stick = 1; w->font = NG_FONT_MONO;
    return w;
}
static void ngi_console_add(ng_widget *w, ng_color c, const char *s, int len) {
    ngi_console_t *d = (ngi_console_t *)w->data;
    if (d->n >= NGI_CON_MAX) { NG_FREE(d->l[0].s); memmove(d->l, d->l + 1, sizeof(ngi_conline) * (size_t)(d->n - 1)); d->n--; }
    NGI_GROW(d->l, d->n, d->cap, ngi_conline);
    d->l[d->n].s = (char *)NG_MALLOC((size_t)len + 1); memcpy(d->l[d->n].s, s, (size_t)len); d->l[d->n].s[len] = 0;
    d->l[d->n].c = c; d->n++;
}
NGAPI void ng_console_print(ng_widget *w, ng_color c, const char *fmt, ...) {
    char buf[1024]; va_list ap; const char *p; int len;
    va_start(ap, fmt); vsnprintf(buf, sizeof buf, fmt, ap); va_end(ap);
    p = buf;
    for (;;) {
        len = 0; while (p[len] && p[len] != '\n') len++;
        ngi_console_add(w, c, p, len);
        if (!p[len]) break;
        p += len + 1;
        if (!*p) break;
    }
    ngi_dirty(w->app);
}
NGAPI void ng_console_clear(ng_widget *w) {
    ngi_console_t *d = (ngi_console_t *)w->data; int i;
    for (i = 0; i < d->n; i++) NG_FREE(d->l[i].s);
    d->n = 0; d->sb.pos = 0; d->stick = 1; ngi_dirty(w->app);
}

/* ------------------------------------------------------------------------ */
/*  Property editor                                                          */
/* ------------------------------------------------------------------------ */

enum { NGI_PT_CAT, NGI_PT_INT, NGI_PT_FLOAT, NGI_PT_BOOL, NGI_PT_STRING, NGI_PT_COLOR, NGI_PT_ENUM };
typedef struct { int type; char *name; void *ptr; size_t cap; float fmin, fmax; int imin, imax; char *items; int collapsed; } ngi_prop;
typedef struct {
    ngi_prop *p; int n, cap;
    int *vis, nvis, cvis;
    int sel, edit, drag_row, drag_x, drag_moved, enum_row, color_row;
    float drag_base;
    ng_widget *ed; ngi_sb sb;
} ngi_pe_t;

static void ngi_pe_refresh(ngi_pe_t *d) {
    int i, collapsed = 0;
    d->nvis = 0;
    for (i = 0; i < d->n; i++) {
        if (d->p[i].type == NGI_PT_CAT) { collapsed = d->p[i].collapsed; NGI_GROW(d->vis, d->nvis, d->cvis, int); d->vis[d->nvis++] = i; }
        else if (!collapsed) { NGI_GROW(d->vis, d->nvis, d->cvis, int); d->vis[d->nvis++] = i; }
    }
}
static int ngi_pe_rowh(ng_app *a) { return a->fh[NG_FONT_NORMAL] + 10; }
static int ngi_pe_split(ng_widget *w) { return w->w * 42 / 100; }
static void ngi_enum_item(const char *items, int idx, char *out, size_t n) {
    const char *p = items ? items : ""; int k = 0;
    out[0] = 0;
    while (k < idx) { while (*p && *p != '|') p++; if (!*p) return; p++; k++; }
    { size_t l = 0; while (p[l] && p[l] != '|' && l + 1 < n) { out[l] = p[l]; l++; } out[l] = 0; }
}
static int ngi_enum_count(const char *items) { int n = 1; if (!items || !*items) return 0; for (; *items; items++) if (*items == '|') n++; return n; }
static void ngi_pe_format(const ngi_prop *p, char *buf, size_t n) {
    switch (p->type) {
        case NGI_PT_INT: snprintf(buf, n, "%d", *(int *)p->ptr); break;
        case NGI_PT_FLOAT: snprintf(buf, n, "%.3f", (double)*(float *)p->ptr); break;
        case NGI_PT_BOOL: snprintf(buf, n, "%s", *(int *)p->ptr ? "true" : "false"); break;
        case NGI_PT_STRING: snprintf(buf, n, "%s", (char *)p->ptr); break;
        case NGI_PT_COLOR: { ng_color *c = (ng_color *)p->ptr; snprintf(buf, n, "#%02X%02X%02X", c->r, c->g, c->b); } break;
        case NGI_PT_ENUM: ngi_enum_item(p->items, *(int *)p->ptr, buf, n); break;
        default: buf[0] = 0; break;
    }
}
static void ngi_pe_apply_text(ngi_prop *p, const char *s) {
    if (p->type == NGI_PT_INT) { int v = (int)strtol(s, NULL, 10); if (p->imax > p->imin) v = ngi_clampi(v, p->imin, p->imax); *(int *)p->ptr = v; }
    else if (p->type == NGI_PT_FLOAT) { float v = (float)strtod(s, NULL); if (p->fmax > p->fmin) v = ngi_clampf(v, p->fmin, p->fmax); *(float *)p->ptr = v; }
    else if (p->type == NGI_PT_STRING) { strncpy((char *)p->ptr, s, p->cap - 1); ((char *)p->ptr)[p->cap - 1] = 0; }
}
static void ngi_pe_measure(ng_widget *w, ng_app *a, int *pw, int *ph) { (void)w; *pw = 260; *ph = ngi_pe_rowh(a) * 8 + 2; }
static void ngi_pe_layout(ng_widget *w, ng_app *a) {
    ngi_pe_t *d = (ngi_pe_t *)w->data;
    int rh = ngi_pe_rowh(a), k, sbw = d->sb.range > d->sb.page ? a->theme.scrollbar_w : 0;
    ngi_pe_refresh(d);
    if (d->edit >= 0) {
        for (k = 0; k < d->nvis; k++) if (d->vis[k] == d->edit) break;
        if (k < d->nvis) {
            d->ed->flags &= ~NGF_HIDDEN;
            d->ed->x = ngi_pe_split(w) + 1; d->ed->y = 1 + k * rh - d->sb.pos; d->ed->w = w->w - ngi_pe_split(w) - sbw - 2; d->ed->h = rh;
            return;
        }
    }
    d->ed->flags |= NGF_HIDDEN;
}
static void ngi_pe_draw(ng_widget *w, ng_app *a) {
    ngi_pe_t *d = (ngi_pe_t *)w->data;
    ng_theme *t = &a->theme;
    int rh = ngi_pe_rowh(a), k, split = ngi_pe_split(w), sbw, th = a->fh[NG_FONT_NORMAL];
    ngi_pe_refresh(d);
    d->sb.range = d->nvis * rh; d->sb.page = w->h - 2; ngi_sb_clamp(&d->sb);
    sbw = d->sb.range > d->sb.page ? t->scrollbar_w : 0;
    ng_fill_round_rect(a, 0, 0, w->w, w->h, t->radius, t->input_bg);
    ng_push_clip(a, 1, 1, w->w - 2, w->h - 2);
    for (k = 0; k < d->nvis; k++) {
        ngi_prop *p = &d->p[d->vis[k]];
        int y = 1 + k * rh - d->sb.pos, vw = w->w - 2 - sbw;
        char buf[128];
        if (y + rh < 0) continue;
        if (y > w->h) break;
        if (p->type == NGI_PT_CAT) {
            ng_fill_rect(a, 1, y, vw, rh, t->header);
            ng_draw_arrow(a, 12, y + rh / 2, 3, p->collapsed ? NG_RIGHT : NG_BOTTOM, t->fg_dim);
            ng_draw_text(a, 24, y + (rh - th) / 2, p->name, t->fg, NG_FONT_BOLD);
            continue;
        }
        if (d->vis[k] == d->sel) ng_fill_rect(a, 1, y, vw, rh, ng_color_alpha(t->selection, 60));
        else if (k % 2) ng_fill_rect(a, 1, y, vw, rh, ng_color_alpha(t->panel_alt, 70));
        ng_fill_rect(a, split, y, 1, rh, t->border_light);
        ng_draw_text(a, 16, y + (rh - th) / 2, p->name, t->fg_dim, NG_FONT_NORMAL);
        ngi_pe_format(p, buf, sizeof buf);
        if (p->type == NGI_PT_BOOL) {
            int on = *(int *)p->ptr;
            ng_fill_round_rect(a, split + 8, y + (rh - 14) / 2, 14, 14, 3, on ? t->accent : t->input_bg);
            ng_draw_round_rect(a, split + 8, y + (rh - 14) / 2, 14, 14, 3, on ? t->accent : t->border);
            if (on) ng_draw_icon(a, NG_ICON_CHECK, split + 9, y + (rh - 12) / 2, 12, t->accent_fg);
            ng_draw_text(a, split + 30, y + (rh - th) / 2, buf, t->fg, NG_FONT_NORMAL);
        } else if (p->type == NGI_PT_COLOR) {
            ng_color *c = (ng_color *)p->ptr;
            ng_fill_rect(a, split + 8, y + 4, 26, rh - 8, *c);
            ng_draw_rect(a, split + 8, y + 4, 26, rh - 8, t->border);
            ng_draw_text(a, split + 42, y + (rh - th) / 2, buf, t->fg, NG_FONT_MONO);
        } else if (p->type == NGI_PT_ENUM) {
            ng_draw_text(a, split + 8, y + (rh - th) / 2, buf, t->fg, NG_FONT_NORMAL);
            ng_draw_arrow(a, w->w - sbw - 14, y + rh / 2, 3, NG_BOTTOM, t->fg_dim);
        } else {
            if ((p->type == NGI_PT_FLOAT && p->fmax > p->fmin) || (p->type == NGI_PT_INT && p->imax > p->imin)) {
                float f = p->type == NGI_PT_FLOAT ? (*(float *)p->ptr - p->fmin) / (p->fmax - p->fmin) : (float)(*(int *)p->ptr - p->imin) / (float)(p->imax - p->imin);
                ng_fill_rect(a, split + 1, y + rh - 3, (int)((float)(vw - split - 1) * ngi_clampf(f, 0.f, 1.f)), 2, ng_color_alpha(t->accent, 150));
            }
            ng_draw_text(a, split + 8, y + (rh - th) / 2, buf, t->fg, p->type == NGI_PT_STRING ? NG_FONT_NORMAL : NG_FONT_MONO);
        }
        ng_fill_rect(a, 1, y + rh - 1, vw, 1, t->border_light);
    }
    ng_pop_clip(a);
    if (sbw) ngi_sb_draw(a, &d->sb, w->w - sbw - 1, 1, sbw, w->h - 2, 0);
    ng_draw_round_rect(a, 0, 0, w->w, w->h, t->radius, (w->flags & NGF_FOCUS) ? t->accent : t->border);
}
static void ngi_pe_begin_edit(ng_widget *w, int row) {
    ngi_pe_t *d = (ngi_pe_t *)w->data; char buf[128];
    ngi_pe_format(&d->p[row], buf, sizeof buf);
    d->edit = row;
    ngi_entry_set_text(d->ed, buf);
    ng_entry_select_all(d->ed);
    ngi_layout(w);
    ngi_set_focus(w->app, d->ed);
    ngi_dirty_layout(w->app);
}
static void ngi_pe_commit(ng_widget *ed, void *ud) {
    ng_widget *w = (ng_widget *)ud; ngi_pe_t *d = (ngi_pe_t *)w->data;
    int row = d->edit;
    if (row < 0 || row >= d->n) return;
    d->edit = -1;
    ngi_pe_apply_text(&d->p[row], ngi_buf_cstr(&((ngi_entry_t *)ed->data)->buf));
    d->ed->flags |= NGF_HIDDEN;
    if (w->app->focus == ed) ngi_set_focus(w->app, w);
    ngi_dirty_layout(w->app);
    ngi_fire_both(w);
}
static void ngi_pe_enum_pick(ng_widget *menu, void *ud) {
    ng_widget *w = (ng_widget *)ng_get_userdata(menu); ngi_pe_t *d = (ngi_pe_t *)w->data;
    if (d->enum_row >= 0 && d->enum_row < d->n) { *(int *)d->p[d->enum_row].ptr = (int)(intptr_t)ud; ngi_fire_both(w); }
    ngi_dirty(w->app);
}
static void ngi_pe_color_done(ng_app *a, ng_color c, int ok, void *ud) {
    ng_widget *w = (ng_widget *)ud; ngi_pe_t *d = (ngi_pe_t *)w->data; (void)a;
    if (ok && d->color_row >= 0 && d->color_row < d->n) { *(ng_color *)d->p[d->color_row].ptr = c; ngi_fire_both(w); }
}
static int ngi_pe_event(ng_widget *w, ng_app *a, const ng_event *ev) {
    ngi_pe_t *d = (ngi_pe_t *)w->data;
    int rh = ngi_pe_rowh(a), sbw = a->theme.scrollbar_w, split = ngi_pe_split(w);
    if (ev->type == NG_EV_MOUSE_DOWN || ev->type == NG_EV_MOUSE_MOVE || ev->type == NG_EV_MOUSE_UP) {
        if (d->sb.range > d->sb.page) { int r = ngi_sb_event(&d->sb, ev, w->w - sbw - 1, 1, sbw, w->h - 2); if (r) { ngi_dirty_layout(a); return 1; } }
    }
    switch (ev->type) {
    case NG_EV_WHEEL: d->sb.pos -= ev->dy * rh * 2; ngi_sb_clamp(&d->sb); ngi_dirty_layout(a); return 1;
    case NG_EV_KEY_DOWN:
        if (ev->key == NG_KEY_ESCAPE && d->edit >= 0) { d->edit = -1; d->ed->flags |= NGF_HIDDEN; ngi_set_focus(a, w); ngi_dirty_layout(a); return 1; }
        return 0;
    case NG_EV_MOUSE_DOWN: {
        int k, row; ngi_prop *p;
        if (ev->button != NG_MOUSE_LEFT) return 0;
        k = (ev->y - 1 + d->sb.pos) / rh;
        if (k < 0 || k >= d->nvis) return 1;
        row = d->vis[k]; p = &d->p[row];
        if (p->type == NGI_PT_CAT) { p->collapsed = !p->collapsed; ngi_dirty_layout(a); return 1; }
        d->sel = row;
        if (ev->x < split) return 1;
        switch (p->type) {
            case NGI_PT_BOOL: *(int *)p->ptr = !*(int *)p->ptr; ngi_fire_both(w); break;
            case NGI_PT_ENUM: {
                ng_widget *m = ng_menu(a); int i, n = ngi_enum_count(p->items), ax, ay; char buf[64];
                ngi_menu_autofree(m); ng_set_userdata(m, w); d->enum_row = row;
                for (i = 0; i < n; i++) { ngi_enum_item(p->items, i, buf, sizeof buf); ng_menu_add(m, buf, ngi_pe_enum_pick, (void *)(intptr_t)i); if (i == *(int *)p->ptr) ng_menu_set_icon(m, i, NG_ICON_CHECK); }
                ngi_menu_min_width(m, w->w - split - sbw - 2);
                ngi_abs_pos(w, &ax, &ay);
                ngi_menu_popup_at(m, ax + split + 1, ay + 1 + (k + 1) * rh - d->sb.pos);
            } break;
            case NGI_PT_COLOR: d->color_row = row; ng_color_dialog(a, *(ng_color *)p->ptr, ngi_pe_color_done, w); break;
            case NGI_PT_STRING: ngi_pe_begin_edit(w, row); break;
            default:
                d->drag_row = row; d->drag_x = ev->x; d->drag_moved = 0;
                d->drag_base = p->type == NGI_PT_FLOAT ? *(float *)p->ptr : (float)*(int *)p->ptr;
                return 1;
        }
        return 1; }
    case NG_EV_MOUSE_MOVE:
        if (d->drag_row >= 0) {
            ngi_prop *p = &d->p[d->drag_row]; int dx = ev->x - d->drag_x;
            if (abs(dx) > 3) d->drag_moved = 1;
            if (d->drag_moved) {
                if (p->type == NGI_PT_FLOAT) {
                    float step = p->fmax > p->fmin ? (p->fmax - p->fmin) / 200.f : 0.01f, v = d->drag_base + (float)dx * step;
                    if (p->fmax > p->fmin) v = ngi_clampf(v, p->fmin, p->fmax);
                    *(float *)p->ptr = v;
                } else {
                    float step = p->imax > p->imin ? (float)(p->imax - p->imin) / 200.f : 0.5f;
                    int v = (int)(d->drag_base + (float)dx * (step < 0.25f ? 0.25f : step) + (dx >= 0 ? .5f : -.5f));
                    if (p->imax > p->imin) v = ngi_clampi(v, p->imin, p->imax);
                    *(int *)p->ptr = v;
                }
                ngi_fire_both(w);
            }
            return 1;
        }
        return 0;
    case NG_EV_MOUSE_UP:
        if (d->drag_row >= 0) { int row = d->drag_row; d->drag_row = -1; if (!d->drag_moved) ngi_pe_begin_edit(w, row); return 1; }
        return 0;
    default: return 0;
    }
}
static void ngi_pe_destroy(ng_widget *w) {
    ngi_pe_t *d = (ngi_pe_t *)w->data; int i;
    for (i = 0; i < d->n; i++) { if (d->p[i].name) { NG_FREE(d->p[i].name); } if (d->p[i].items) NG_FREE(d->p[i].items); }
    if (d->p) NG_FREE(d->p);
    if (d->vis) NG_FREE(d->vis);
}
static const ng_class ngc_pe = { "propeditor", NGC_FOCUSABLE | NGC_CONTAINER, ngi_pe_draw, ngi_pe_event, ngi_pe_measure, ngi_pe_layout, ngi_pe_destroy };
NGAPI ng_widget *ng_propeditor(ng_widget *parent) {
    ng_widget *w = ngi_alloc(parent->app, parent, NG_W_PROPEDITOR, &ngc_pe, sizeof(ngi_pe_t));
    ngi_pe_t *d = (ngi_pe_t *)w->data;
    d->sel = -1; d->edit = -1; d->drag_row = -1; d->enum_row = -1; d->color_row = -1;
    d->ed = ng_entry(w); d->ed->flags |= NGF_HIDDEN;
    ((ngi_entry_t *)d->ed->data)->commit_on_blur = 1;
    ng_command(d->ed, ngi_pe_commit, w);
    return w;
}
static ngi_prop *ngi_pe_add(ng_widget *w, int type, const char *name, void *ptr) {
    ngi_pe_t *d = (ngi_pe_t *)w->data; ngi_prop *p;
    NGI_GROW(d->p, d->n, d->cap, ngi_prop);
    p = &d->p[d->n++];
    memset(p, 0, sizeof(*p));
    p->type = type; p->name = ngi_strdup(name); p->ptr = ptr;
    ngi_dirty_layout(w->app);
    return p;
}
NGAPI void ng_prop_category(ng_widget *w, const char *name) { ngi_pe_add(w, NGI_PT_CAT, name, NULL); }
NGAPI void ng_prop_int(ng_widget *w, const char *name, int *ptr, int mn, int mx) { ngi_prop *p = ngi_pe_add(w, NGI_PT_INT, name, ptr); p->imin = mn; p->imax = mx; }
NGAPI void ng_prop_float(ng_widget *w, const char *name, float *ptr, float mn, float mx) { ngi_prop *p = ngi_pe_add(w, NGI_PT_FLOAT, name, ptr); p->fmin = mn; p->fmax = mx; }
NGAPI void ng_prop_bool(ng_widget *w, const char *name, int *ptr) { ngi_pe_add(w, NGI_PT_BOOL, name, ptr); }
NGAPI void ng_prop_string(ng_widget *w, const char *name, char *buf, size_t cap) { ngi_prop *p = ngi_pe_add(w, NGI_PT_STRING, name, buf); p->cap = cap; }
NGAPI void ng_prop_color(ng_widget *w, const char *name, ng_color *ptr) { ngi_pe_add(w, NGI_PT_COLOR, name, ptr); }
NGAPI void ng_prop_enum(ng_widget *w, const char *name, int *ptr, const char *items) { ngi_prop *p = ngi_pe_add(w, NGI_PT_ENUM, name, ptr); p->items = ngi_strdup(items); }
NGAPI void ng_prop_clear(ng_widget *w) {
    ngi_pe_t *d = (ngi_pe_t *)w->data; int i;
    for (i = 0; i < d->n; i++) { if (d->p[i].name) { NG_FREE(d->p[i].name); } if (d->p[i].items) NG_FREE(d->p[i].items); }
    d->n = 0; d->sel = -1; d->edit = -1; d->sb.pos = 0; ngi_dirty_layout(w->app);
}

/* ######################################################################## */
/*  Built-in font (baked DejaVu glyphs) + software rasteriser               */
/*  The rasteriser is shared by the SOFT back end and the WIN32 back end.    */
/* ######################################################################## */

/* The generated font table lives in src/09a_fontdata.h and is pasted here
   by build.sh */
/* generated by tools/genfont.py - DejaVu fonts (Bitstream Vera licence), 4 bit alpha glyphs */
static const unsigned char ngi_fd[8208] = {
    0x5B,0x5B,0x5B,0x5B,0x4A,0x13,0x24,0x5B,0xE0,0xEE,0x0E,0xC0,0xC0,0x00,0x03,0xA0,0xB2,0x00,0x00,0x76,0x1C,0x00,0x06,0xCE,
    0xCD,0xEC,0x40,0x00,0xD0,0x75,0x00,0x00,0x2B,0x0A,0x20,0x02,0xCD,0xDC,0xEC,0x90,0x00,0x94,0x3A,0x00,0x00,0x0D,0x07,0x60,
    0x00,0x00,0x08,0x00,0x05,0xBD,0xB6,0x0E,0x28,0x02,0x0E,0x48,0x00,0x03,0xBE,0xB3,0x00,0x08,0x4E,0x12,0x08,0x1E,0x1A,0xCD,
    0xC6,0x00,0x08,0x00,0x00,0x04,0x00,0x0A,0xAA,0x00,0x1B,0x00,0x58,0x09,0x40,0x93,0x00,0x4A,0x0A,0x34,0x90,0x00,0x08,0xA7,
    0x0B,0x10,0x00,0x00,0x00,0x85,0x3A,0xA3,0x00,0x03,0xA0,0xB2,0x2B,0x00,0x0B,0x20,0xC1,0x1C,0x00,0x67,0x00,0x4B,0xB4,0x00,
    0x9D,0xD6,0x00,0x05,0xB0,0x02,0x00,0x04,0xD1,0x00,0x00,0x04,0xEB,0x00,0x02,0x1E,0x29,0xB0,0x4A,0x4C,0x00,0x9B,0xA5,0x1E,
    0x20,0x0C,0xE0,0x04,0xBB,0xB8,0x9B,0xEE,0xC0,0x0B,0x24,0xA0,0xA5,0x0E,0x20,0xF0,0x0F,0x10,0xC3,0x07,0x70,0x1C,0x00,0x42,
    0xC1,0x06,0x80,0x1E,0x00,0xC3,0x0B,0x50,0xB4,0x0E,0x13,0xC0,0x95,0x06,0x00,0x00,0x81,0x05,0x89,0x59,0x04,0xEA,0x05,0x79,
    0x49,0x00,0x81,0x00,0x00,0x09,0x10,0x00,0x00,0x0D,0x10,0x00,0x00,0x0D,0x10,0x00,0xBD,0xDF,0xDD,0xD1,0x00,0x0D,0x10,0x00,
    0x00,0x0D,0x10,0x00,0x00,0x0D,0x10,0x00,0x06,0x40,0xB5,0x1C,0x00,0x6D,0xD6,0x42,0xC5,0x00,0x58,0x00,0xA4,0x00,0xD0,0x04,
    0x90,0x09,0x50,0x0D,0x10,0x3A,0x00,0x86,0x00,0xC1,0x00,0x02,0xCD,0xC2,0x00,0xB6,0x06,0xB0,0x2E,0x00,0x0E,0x13,0xD0,0x00,
    0xD3,0x3D,0x00,0x0D,0x32,0xE0,0x00,0xE1,0x0C,0x60,0x6B,0x00,0x2C,0xDC,0x20,0x8D,0xF3,0x04,0x2D,0x30,0x00,0xD3,0x00,0x0D,
    0x30,0x00,0xD3,0x00,0x0D,0x30,0x00,0xD3,0x09,0xDF,0xED,0x1A,0xDD,0xB2,0x15,0x00,0x9A,0x00,0x00,0x5C,0x00,0x00,0xB7,0x00,
    0x09,0xA0,0x00,0x9A,0x00,0x09,0xA0,0x00,0x3F,0xED,0xDC,0x0B,0xDD,0xC3,0x00,0x20,0x06,0xC0,0x00,0x00,0x6C,0x00,0x0A,0xED,
    0x30,0x00,0x00,0x6B,0x00,0x00,0x00,0xF1,0x13,0x00,0x6D,0x01,0xCE,0xDB,0x30,0x00,0x07,0xF4,0x00,0x03,0xBD,0x40,0x00,0xC2,
    0xD4,0x00,0x87,0x0D,0x40,0x3B,0x00,0xD4,0x07,0xED,0xDF,0xE5,0x00,0x00,0xD4,0x00,0x00,0x0D,0x40,0x0C,0xED,0xD6,0x0C,0x30,
    0x00,0x0C,0x30,0x00,0x0C,0xDD,0xA2,0x02,0x00,0x8B,0x00,0x00,0x1F,0x12,0x00,0x7C,0x2C,0xED,0xB2,0x00,0x9E,0xE9,0x00,0x8A,
    0x10,0x20,0x0F,0x20,0x00,0x02,0xE8,0xCC,0x40,0x3F,0x70,0x3E,0x11,0xF1,0x00,0xC4,0x0B,0x60,0x2E,0x20,0x2B,0xDC,0x50,0x1D,
    0xDD,0xEF,0x00,0x00,0x7A,0x00,0x00,0xD4,0x00,0x04,0xD0,0x00,0x0A,0x70,0x00,0x1E,0x20,0x00,0x6B,0x00,0x00,0xC5,0x00,0x05,
    0xCC,0xC5,0x00,0xE3,0x03,0xE0,0x0E,0x40,0x4D,0x00,0x4E,0xDE,0x30,0x0B,0x40,0x4D,0x13,0xD0,0x00,0xD3,0x1F,0x30,0x3E,0x10,
    0x5D,0xDC,0x50,0x05,0xCD,0xB2,0x02,0xE2,0x06,0xA0,0x4C,0x00,0x1F,0x11,0xE3,0x07,0xF2,0x04,0xCC,0x8E,0x20,0x00,0x02,0xE0,
    0x02,0x01,0xA8,0x00,0xAE,0xE9,0x00,0x10,0xB6,0x32,0x00,0x32,0xB6,0x01,0x00,0xB6,0x03,0x20,0x00,0x00,0x00,0x64,0x0B,0x51,
    0xC0,0x00,0x00,0x00,0x10,0x00,0x05,0xAD,0x04,0x9D,0x94,0x0C,0xE5,0x00,0x00,0x38,0xDA,0x50,0x00,0x00,0x49,0xD9,0x00,0x00,
    0x00,0x50,0xBD,0xDD,0xDD,0xD1,0x00,0x00,0x00,0x00,0xBD,0xDD,0xDD,0xD1,0x10,0x00,0x00,0x00,0xBB,0x61,0x00,0x00,0x03,0x8D,
    0xA5,0x10,0x00,0x00,0x4C,0xE1,0x00,0x49,0xD9,0x40,0x7D,0xA5,0x10,0x00,0x51,0x00,0x00,0x00,0x1B,0xDD,0x62,0x30,0x3F,0x00,
    0x04,0xD0,0x03,0xD3,0x00,0xB4,0x00,0x0C,0x20,0x00,0x41,0x00,0x0E,0x30,0x00,0x06,0xBB,0xB7,0x00,0x00,0x1B,0x71,0x00,0x6B,
    0x10,0x09,0x50,0x00,0x00,0x49,0x01,0xB0,0x1A,0xB7,0xA0,0xB1,0x48,0x08,0x60,0x6C,0x09,0x34,0x80,0xB2,0x01,0xC0,0xA1,0x1B,
    0x08,0x60,0x6C,0x3A,0x00,0x95,0x1A,0xB7,0xC8,0x10,0x01,0xB7,0x10,0x04,0x40,0x00,0x00,0x6B,0xBB,0x71,0x00,0x00,0x1F,0x80,
    0x00,0x00,0x7B,0xE0,0x00,0x00,0xC4,0xB5,0x00,0x03,0xD0,0x5B,0x00,0x09,0x70,0x1E,0x20,0x0E,0xDD,0xDE,0x70,0x5B,0x00,0x03,
    0xD0,0xB6,0x00,0x00,0xD4,0xED,0xDD,0x90,0xE3,0x00,0xC5,0xE3,0x01,0xC4,0xED,0xDF,0xA0,0xE3,0x01,0xB7,0xE3,0x00,0x6B,0xE3,
    0x00,0xA9,0xED,0xDD,0xA1,0x00,0x8D,0xDD,0x80,0x0A,0xB1,0x01,0x71,0x2F,0x10,0x00,0x00,0x5C,0x00,0x00,0x00,0x5D,0x00,0x00,
    0x00,0x2F,0x10,0x00,0x00,0x0A,0xB1,0x01,0x71,0x00,0x8D,0xDD,0x80,0xED,0xDD,0xA3,0x0E,0x30,0x06,0xE3,0xE3,0x00,0x09,0x9E,
    0x30,0x00,0x6C,0xE3,0x00,0x06,0xCE,0x30,0x00,0x99,0xE3,0x00,0x6E,0x3E,0xDD,0xDA,0x30,0xEE,0xDD,0xD2,0xE3,0x00,0x00,0xE3,
    0x00,0x00,0xED,0xDD,0xD0,0xE3,0x00,0x00,0xE3,0x00,0x00,0xE3,0x00,0x00,0xEE,0xDD,0xD3,0xEE,0xDD,0x9E,0x30,0x00,0xE3,0x00,
    0x0E,0xDD,0xD5,0xE3,0x00,0x0E,0x30,0x00,0xE3,0x00,0x0E,0x30,0x00,0x00,0x8D,0xDD,0xA2,0x0A,0xB1,0x00,0x65,0x2F,0x10,0x00,
    0x00,0x5C,0x00,0x00,0x00,0x5D,0x00,0x3D,0xD9,0x2F,0x10,0x00,0x79,0x0A,0xB1,0x00,0x89,0x00,0x8D,0xDC,0xA2,0xE3,0x00,0x0D,
    0x3E,0x30,0x00,0xD3,0xE3,0x00,0x0D,0x3E,0xDD,0xDD,0xF3,0xE3,0x00,0x0D,0x3E,0x30,0x00,0xD3,0xE3,0x00,0x0D,0x3E,0x30,0x00,
    0xD3,0xE3,0xE3,0xE3,0xE3,0xE3,0xE3,0xE3,0xE3,0x00,0xE3,0x00,0xE3,0x00,0xE3,0x00,0xE3,0x00,0xE3,0x00,0xE3,0x00,0xE3,0x00,
    0xE2,0x03,0xE0,0x8D,0x60,0xE3,0x01,0xB9,0x0E,0x31,0xC8,0x00,0xE4,0xC8,0x00,0x0E,0xE8,0x00,0x00,0xEA,0xD1,0x00,0x0E,0x37,
    0xD1,0x00,0xE3,0x07,0xD1,0x0E,0x30,0x07,0xD1,0xE3,0x00,0x00,0xE3,0x00,0x00,0xE3,0x00,0x00,0xE3,0x00,0x00,0xE3,0x00,0x00,
    0xE3,0x00,0x00,0xE3,0x00,0x00,0xEE,0xDD,0xD1,0xED,0x00,0x06,0xF6,0xEC,0x40,0x0C,0xC6,0xE6,0xA0,0x2C,0xA6,0xE2,0xD1,0x86,
    0xA6,0xE2,0x86,0xD1,0xA6,0xE2,0x2E,0xA0,0xA6,0xE2,0x06,0x30,0xA6,0xE2,0x00,0x00,0xA6,0xEC,0x00,0x0E,0x2E,0xD5,0x00,0xE2,
    0xE6,0xD0,0x0E,0x2E,0x2B,0x60,0xE2,0xE2,0x3D,0x1E,0x2E,0x20,0xA7,0xE2,0xE2,0x02,0xEE,0x2E,0x20,0x09,0xF2,0x00,0x8D,0xDC,
    0x50,0x09,0xB1,0x03,0xE5,0x2E,0x10,0x00,0x6C,0x4C,0x00,0x00,0x3F,0x5C,0x00,0x00,0x3F,0x2F,0x10,0x00,0x6C,0x09,0xA1,0x03,
    0xE5,0x00,0x8D,0xDC,0x50,0xED,0xDD,0x50,0xE3,0x03,0xF1,0xE3,0x00,0xE3,0xE3,0x04,0xE1,0xED,0xDC,0x40,0xE3,0x00,0x00,0xE3,
    0x00,0x00,0xE3,0x00,0x00,0x00,0x8D,0xDC,0x50,0x09,0xB1,0x03,0xE5,0x2E,0x10,0x00,0x6C,0x4C,0x00,0x00,0x3F,0x5C,0x00,0x00,
    0x3F,0x2E,0x10,0x00,0x6B,0x09,0xA1,0x03,0xD3,0x00,0x8D,0xDF,0x30,0x00,0x00,0x09,0xB1,0xED,0xDD,0x60,0x0E,0x30,0x3F,0x20,
    0xE3,0x00,0xE3,0x0E,0x30,0x4D,0x00,0xED,0xEF,0x50,0x0E,0x30,0x5E,0x10,0xE3,0x00,0xA9,0x0E,0x30,0x02,0xE2,0x05,0xCD,0xDA,
    0x02,0xE2,0x00,0x30,0x3E,0x10,0x00,0x00,0xAE,0xA6,0x10,0x00,0x26,0xBD,0x10,0x00,0x00,0xD5,0x24,0x00,0x2E,0x32,0xBD,0xDD,
    0x60,0xDD,0xEF,0xDD,0xA0,0x03,0xE0,0x00,0x00,0x3E,0x00,0x00,0x03,0xE0,0x00,0x00,0x3E,0x00,0x00,0x03,0xE0,0x00,0x00,0x3E,
    0x00,0x00,0x03,0xE0,0x00,0x1F,0x10,0x00,0xF1,0x1F,0x10,0x00,0xF1,0x1F,0x10,0x00,0xF1,0x1F,0x10,0x00,0xF1,0x1F,0x10,0x00,
    0xF1,0x0E,0x20,0x01,0xF0,0x0A,0x80,0x08,0xB0,0x01,0xAD,0xDA,0x20,0xB6,0x00,0x00,0xD4,0x5C,0x00,0x04,0xD0,0x0E,0x20,0x0A,
    0x70,0x09,0x80,0x1E,0x20,0x03,0xE0,0x6B,0x00,0x00,0xC4,0xC5,0x00,0x00,0x7C,0xE0,0x00,0x00,0x1F,0x80,0x00,0x89,0x00,0x4F,
    0x30,0x0B,0x64,0xD0,0x08,0xC6,0x00,0xE2,0x1F,0x10,0xC4,0xA0,0x3D,0x00,0xB5,0x1D,0x0D,0x07,0x90,0x08,0x94,0x90,0xB3,0xB6,
    0x00,0x4C,0x85,0x07,0x6E,0x20,0x00,0xFD,0x20,0x3D,0xD0,0x00,0x0B,0xD0,0x00,0xE9,0x00,0x1D,0x30,0x07,0xA0,0x5D,0x03,0xD1,
    0x00,0xA8,0xC5,0x00,0x01,0xEA,0x00,0x00,0x5D,0xD0,0x00,0x1D,0x3A,0x80,0x0A,0x70,0x1D,0x35,0xC0,0x00,0x5C,0xA7,0x00,0x0B,
    0x61,0xD3,0x06,0xB0,0x05,0xC2,0xD2,0x00,0x0A,0xE6,0x00,0x00,0x3E,0x00,0x00,0x03,0xE0,0x00,0x00,0x3E,0x00,0x00,0x03,0xE0,
    0x00,0x5D,0xDD,0xDE,0xE0,0x00,0x00,0x1D,0x60,0x00,0x00,0xB8,0x00,0x00,0x08,0xB0,0x00,0x00,0x5D,0x10,0x00,0x03,0xE3,0x00,
    0x00,0x1D,0x50,0x00,0x00,0x7F,0xDD,0xDD,0xD1,0x1F,0xB2,0x1E,0x00,0x1E,0x00,0x1E,0x00,0x1E,0x00,0x1E,0x00,0x1E,0x00,0x1E,
    0x00,0x1E,0x00,0x1D,0xB2,0xC1,0x00,0x86,0x00,0x3A,0x00,0x0D,0x10,0x09,0x50,0x04,0x90,0x00,0xD0,0x00,0xA4,0x00,0x58,0xBE,
    0x50,0xA5,0x0A,0x50,0xA5,0x0A,0x50,0xA5,0x0A,0x50,0xA5,0x0A,0x5A,0xC4,0x00,0x6F,0x90,0x00,0x6C,0x2A,0x90,0x5B,0x10,0x09,
    0x80,0x1B,0xBB,0xBB,0x70,0xA5,0x00,0xA2,0x0A,0xCC,0xA1,0x01,0x00,0x78,0x06,0xBB,0xCB,0x3D,0x10,0x5B,0x4B,0x00,0xAB,0x0A,
    0xBA,0x8B,0xF0,0x00,0x00,0xF0,0x00,0x00,0xF8,0xBD,0x50,0xF7,0x02,0xE1,0xF1,0x00,0xB5,0xF1,0x00,0xB5,0xF7,0x02,0xE1,0xF7,
    0xCD,0x50,0x04,0xCC,0xC4,0x1E,0x30,0x01,0x5B,0x00,0x00,0x5B,0x00,0x00,0x1E,0x30,0x01,0x04,0xCD,0xC4,0x00,0x00,0x0F,0x00,
    0x00,0x0F,0x05,0xDB,0x7F,0x1E,0x20,0x7F,0x5A,0x00,0x1F,0x5A,0x00,0x1F,0x1D,0x10,0x5F,0x05,0xB9,0x8F,0x03,0xBC,0xC4,0x01,
    0xC1,0x02,0xD0,0x5E,0xBB,0xBD,0x25,0xB0,0x00,0x00,0x1E,0x40,0x03,0x00,0x3C,0xDD,0xA0,0x05,0xCC,0x10,0xB3,0x00,0x8E,0xC9,
    0x00,0xC3,0x00,0x0C,0x30,0x00,0xC3,0x00,0x0C,0x30,0x00,0xC3,0x00,0x05,0xDC,0x7F,0x1E,0x20,0x7F,0x5A,0x00,0x1F,0x5A,0x00,
    0x1F,0x1E,0x20,0x7F,0x05,0xDC,0x7E,0x01,0x00,0x6B,0x08,0xCC,0xB2,0xF0,0x00,0x0F,0x00,0x00,0xF7,0xCD,0x5F,0x60,0x3D,0xF0,
    0x00,0xEF,0x00,0x0E,0xF0,0x00,0xEF,0x00,0x0E,0xF3,0xFF,0xFF,0xFF,0x00,0xF0,0x03,0x00,0xF0,0x0F,0x00,0xF0,0x0F,0x00,0xF0,
    0x0F,0x01,0xE3,0xD7,0xF0,0x00,0x00,0xF0,0x00,0x00,0xF0,0x09,0x90,0xF1,0xB8,0x00,0xFC,0x60,0x00,0xF8,0xB0,0x00,0xF0,0x8B,
    0x10,0xF0,0x07,0xB1,0xFF,0xFF,0xFF,0xFF,0xF7,0xCD,0x48,0xCC,0x2F,0x60,0x5E,0x40,0x79,0xF0,0x02,0xE0,0x03,0xCF,0x00,0x2D,
    0x00,0x3C,0xF0,0x02,0xD0,0x03,0xCF,0x00,0x2D,0x00,0x3C,0xF7,0xAC,0x5F,0x50,0x2D,0xF0,0x00,0xEF,0x00,0x0E,0xF0,0x00,0xEF,
    0x00,0x0E,0x04,0xCC,0xB2,0x01,0xE2,0x06,0xC0,0x5B,0x00,0x0F,0x15,0xB0,0x00,0xF1,0x1E,0x20,0x6C,0x00,0x4C,0xDB,0x20,0xF8,
    0xAC,0x50,0xF5,0x01,0xD1,0xF1,0x00,0xA5,0xF1,0x00,0xB5,0xF7,0x02,0xE1,0xF7,0xCD,0x50,0xF0,0x00,0x00,0xF0,0x00,0x00,0x05,
    0xDB,0x7F,0x1E,0x20,0x7F,0x5A,0x00,0x1F,0x5A,0x00,0x1F,0x1E,0x20,0x7F,0x05,0xDC,0x7F,0x00,0x00,0x0F,0x00,0x00,0x0F,0xF7,
    0xA6,0xF5,0x00,0xF1,0x00,0xF0,0x00,0xF0,0x00,0xF0,0x00,0x0A,0xCC,0xA0,0x5A,0x00,0x10,0x2D,0x95,0x10,0x01,0x59,0xD1,0x21,
    0x00,0xE2,0x4C,0xCC,0x70,0x07,0x00,0x00,0xF0,0x00,0x8F,0xBB,0x10,0xF0,0x00,0x0F,0x00,0x00,0xF0,0x00,0x0E,0x10,0x00,0x7D,
    0xC1,0x1E,0x00,0x0F,0x1E,0x00,0x0F,0x1E,0x00,0x0F,0x1E,0x00,0x1F,0x0E,0x20,0x5F,0x05,0xCA,0x7F,0x78,0x00,0x1E,0x12,0xE0,
    0x06,0x90,0x0B,0x50,0xC4,0x00,0x5A,0x3D,0x00,0x01,0xE9,0x70,0x00,0x09,0xF2,0x00,0x69,0x03,0xF3,0x09,0x62,0xD0,0x7C,0x70,
    0xD2,0x0D,0x2B,0x4B,0x2D,0x00,0x96,0xC0,0xC6,0x90,0x05,0xD9,0x09,0xD5,0x00,0x2F,0x50,0x5F,0x10,0x2D,0x20,0x8A,0x05,0xC4,
    0xD1,0x00,0x9E,0x30,0x00,0xCE,0x40,0x09,0x93,0xD2,0x5C,0x00,0x6B,0x79,0x00,0x1E,0x11,0xE1,0x07,0x80,0x09,0x60,0xD2,0x00,
    0x3C,0x5B,0x00,0x00,0xBD,0x50,0x00,0x05,0xD0,0x00,0x00,0x97,0x00,0x02,0xDB,0x10,0x00,0x4C,0xCC,0xF4,0x00,0x07,0xB0,0x00,
    0x5D,0x10,0x03,0xD2,0x00,0x2D,0x30,0x00,0x8E,0xCC,0xC3,0x00,0x8C,0x70,0x0E,0x10,0x00,0xE1,0x00,0x2E,0x00,0x7E,0x70,0x00,
    0x2E,0x00,0x00,0xE1,0x00,0x0E,0x10,0x00,0xD2,0x00,0x05,0xB7,0x95,0x95,0x95,0x95,0x95,0x95,0x95,0x95,0x95,0x95,0x52,0x7C,
    0x80,0x00,0x1E,0x00,0x01,0xE0,0x00,0x0E,0x20,0x00,0x7E,0x70,0x0E,0x20,0x01,0xE0,0x00,0x1E,0x00,0x02,0xD0,0x07,0xB5,0x00,
    0x4C,0xD9,0x32,0x91,0x81,0x16,0xCC,0x50,0x7F,0x77,0xF7,0x7F,0x76,0xF6,0x4F,0x41,0x31,0x6D,0x67,0xF7,0xE5,0x9A,0xE5,0x9A,
    0xD4,0x89,0x00,0x06,0xB0,0xC6,0x00,0x00,0xA8,0x1F,0x20,0x0A,0xFF,0xFF,0xFF,0x70,0x14,0xF2,0xAA,0x21,0x00,0x6C,0x0C,0x60,
    0x04,0xFF,0xFF,0xFF,0xD0,0x12,0xD6,0x6E,0x22,0x00,0x2F,0x18,0xA0,0x00,0x00,0x09,0x40,0x00,0x5D,0xFF,0xD4,0x1F,0xCA,0x66,
    0x41,0xFD,0xC7,0x10,0x07,0xEF,0xFE,0x50,0x00,0xA8,0xFD,0x29,0x5A,0x7E,0xC1,0xBE,0xFF,0xC3,0x00,0x09,0x40,0x00,0x00,0x63,
    0x00,0x2C,0xDC,0x20,0x0D,0x40,0x08,0xC0,0xD8,0x08,0xA0,0x00,0x8C,0x0D,0x83,0xE1,0x00,0x01,0xBD,0xB1,0xC6,0x00,0x00,0x00,
    0x00,0x6C,0x1A,0xDB,0x10,0x00,0x1E,0x38,0xD0,0xD8,0x00,0x0A,0x80,0x8D,0x0C,0x90,0x04,0xD1,0x01,0xBE,0xC2,0x00,0x6D,0xFD,
    0x50,0x00,0x1F,0xE5,0x65,0x00,0x01,0xEE,0x20,0x00,0x00,0x5E,0xFD,0x10,0xA7,0x2F,0xD7,0xFC,0x4F,0x84,0xF9,0x07,0xFF,0xE2,
    0x1E,0xE5,0x4E,0xFC,0x00,0x3B,0xEE,0xBA,0xFA,0xE5,0xE5,0xD4,0x0B,0xD4,0xF7,0xAF,0x2E,0xD0,0xFC,0x0F,0xC0,0xCE,0x07,0xF4,
    0x1E,0x90,0x58,0xDB,0x00,0x7F,0x40,0x1F,0xA0,0x0D,0xE0,0x0C,0xF1,0x0C,0xF0,0x0E,0xD0,0x3F,0x80,0x9E,0x20,0x85,0x00,0x00,
    0x95,0x00,0x8A,0xB9,0xC4,0x07,0xFF,0x40,0x8A,0xA8,0xC4,0x00,0x85,0x00,0x00,0x0B,0x30,0x00,0x00,0x0F,0x40,0x00,0x00,0x1F,
    0x40,0x00,0xCF,0xFF,0xFF,0xF1,0x33,0x3F,0x63,0x30,0x00,0x0F,0x40,0x00,0x00,0x0F,0x40,0x00,0x07,0x80,0x0D,0xF1,0x1F,0xB0,
    0x4E,0x20,0x38,0x87,0x6F,0xFF,0xDF,0x1D,0xF1,0x00,0x5D,0x00,0xA8,0x00,0xE3,0x04,0xE0,0x09,0x90,0x0D,0x40,0x3E,0x00,0x8A,
    0x00,0xD5,0x00,0x02,0xBF,0xE8,0x00,0x0C,0xF7,0xAF,0x70,0x4F,0xB0,0x1F,0xE0,0x6F,0x90,0x0F,0xF1,0x6F,0x90,0x0F,0xF1,0x4F,
    0xB0,0x1F,0xE0,0x0D,0xF7,0xAF,0x80,0x02,0xBF,0xE9,0x00,0x8D,0xFF,0x10,0x88,0xEF,0x10,0x00,0xDF,0x10,0x00,0xDF,0x10,0x00,
    0xDF,0x10,0x00,0xDF,0x10,0x46,0xEF,0x75,0xBF,0xFF,0xFD,0x1A,0xDF,0xD8,0x02,0xD8,0x7E,0xF6,0x00,0x00,0x7F,0x90,0x00,0x0C,
    0xF4,0x00,0x1B,0xF7,0x00,0x2C,0xF5,0x00,0x1E,0xFB,0x77,0x52,0xFF,0xFF,0xFB,0x0B,0xEF,0xE9,0x10,0x96,0x6D,0xF7,0x00,0x11,
    0xAF,0x70,0x0D,0xFF,0xA1,0x00,0x35,0xCF,0x60,0x00,0x05,0xFB,0x4A,0x77,0xDF,0x83,0xCE,0xFD,0x80,0x00,0x0A,0xFF,0x00,0x00,
    0x5F,0xFF,0x00,0x02,0xE7,0xEF,0x00,0x0B,0xB0,0xEF,0x00,0x6F,0x42,0xEF,0x20,0x8F,0xFF,0xFF,0xF2,0x25,0x55,0xFF,0x51,0x00,
    0x00,0xEF,0x00,0x0C,0xFF,0xFF,0x50,0xCE,0x77,0x72,0x0C,0xC1,0x00,0x00,0xCF,0xFF,0xB1,0x07,0x65,0xBF,0xA0,0x00,0x04,0xFD,
    0x2B,0x76,0xCF,0x91,0xAE,0xFD,0x91,0x00,0x8D,0xFD,0x60,0x8F,0xB6,0x76,0x1F,0xD0,0x00,0x03,0xFD,0xEF,0xC3,0x4F,0xF6,0x6F,
    0xD2,0xFE,0x00,0xEF,0x0B,0xF6,0x7F,0xB0,0x1A,0xEE,0xA2,0x4F,0xFF,0xFF,0xC2,0x77,0x7B,0xF9,0x00,0x00,0xDF,0x20,0x00,0x5F,
    0xB0,0x00,0x0C,0xF4,0x00,0x03,0xFC,0x00,0x00,0xAF,0x50,0x00,0x2F,0xD0,0x00,0x05,0xCE,0xEB,0x21,0xFE,0x69,0xFB,0x1F,0xE2,
    0x6F,0xA0,0x5E,0xFF,0xC1,0x1C,0xE5,0x7F,0x94,0xFA,0x00,0xFE,0x2F,0xE5,0x8F,0xB0,0x5C,0xEE,0xA2,0x04,0xCE,0xD7,0x02,0xED,
    0x5B,0xF5,0x6F,0x90,0x4F,0xB4,0xFC,0x28,0xFD,0x09,0xFF,0xEF,0xE0,0x02,0x34,0xFB,0x08,0x66,0xDF,0x40,0xBE,0xFC,0x40,0xCF,
    0x3C,0xF3,0x00,0x00,0x00,0xCF,0x3C,0xF3,0x0C,0xF3,0x0C,0xF3,0x00,0x00,0x00,0x00,0x0C,0xF3,0x0C,0xF2,0x1F,0x80,0x28,0x00,
    0x00,0x00,0x00,0x30,0x00,0x02,0x8D,0xF1,0x27,0xCF,0xB6,0x10,0xCF,0x92,0x00,0x00,0x5B,0xFC,0x72,0x00,0x00,0x16,0xCF,0xC0,
    0x00,0x00,0x02,0x70,0xCF,0xFF,0xFF,0xF1,0x34,0x44,0x44,0x40,0xCF,0xFF,0xFF,0xF1,0x33,0x33,0x33,0x30,0x30,0x00,0x00,0x00,
    0xCE,0x93,0x00,0x00,0x15,0xAF,0xD8,0x30,0x00,0x01,0x7E,0xF1,0x01,0x6B,0xFC,0x70,0x9F,0xD8,0x20,0x00,0x73,0x00,0x00,0x00,
    0x2C,0xEE,0xA1,0x4B,0x7B,0xF8,0x00,0x06,0xF8,0x00,0x4E,0xE2,0x00,0xEE,0x20,0x01,0x54,0x00,0x02,0xDA,0x00,0x02,0xFC,0x00,
    0x00,0x18,0xDE,0xD9,0x20,0x00,0x2D,0x92,0x01,0x7E,0x30,0x0B,0x61,0xBE,0xAC,0x5C,0x02,0xE0,0x9B,0x1B,0xC0,0xD2,0x4B,0x0B,
    0x70,0x7C,0x0D,0x22,0xD0,0x9B,0x1B,0xC5,0xC0,0x0C,0x61,0xBE,0xAE,0xA2,0x00,0x2D,0x93,0x12,0x74,0x00,0x00,0x18,0xDE,0xD8,
    0x10,0x00,0x00,0x2F,0xFA,0x00,0x00,0x08,0xFF,0xF1,0x00,0x00,0xDE,0x8F,0x60,0x00,0x4F,0xA2,0xFC,0x00,0x0A,0xF6,0x2C,0xF2,
    0x01,0xEF,0xFF,0xFF,0x80,0x6F,0xA5,0x55,0xFD,0x0C,0xF4,0x00,0x0C,0xF4,0xFF,0xFE,0xD6,0x0F,0xF6,0x7E,0xF2,0xFF,0x23,0xDF,
    0x3F,0xFF,0xFF,0x90,0xFF,0x55,0xCF,0x4F,0xF1,0x07,0xF9,0xFF,0x66,0xDF,0x6F,0xFF,0xFD,0x90,0x00,0x7C,0xFE,0xB3,0x0A,0xFE,
    0x88,0xC6,0x3F,0xF2,0x00,0x00,0x6F,0xB0,0x00,0x00,0x6F,0xB0,0x00,0x00,0x3F,0xF2,0x00,0x01,0x09,0xFE,0x88,0xC6,0x00,0x7C,
    0xFE,0xB3,0xFF,0xFE,0xC7,0x00,0xFF,0x89,0xEF,0xB0,0xFF,0x10,0x2E,0xF4,0xFF,0x10,0x0A,0xF8,0xFF,0x10,0x0A,0xF8,0xFF,0x10,
    0x2E,0xF4,0xFF,0x89,0xEF,0xB0,0xFF,0xFE,0xC7,0x00,0xFF,0xFF,0xF9,0xFF,0x88,0x85,0xFF,0x10,0x00,0xFF,0xFF,0xF6,0xFF,0x98,
    0x83,0xFF,0x10,0x00,0xFF,0x88,0x85,0xFF,0xFF,0xFB,0xFF,0xFF,0xF9,0xFF,0x88,0x85,0xFF,0x10,0x00,0xFF,0xFF,0xF6,0xFF,0x98,
    0x83,0xFF,0x10,0x00,0xFF,0x10,0x00,0xFF,0x10,0x00,0x00,0x6C,0xEE,0xC8,0x00,0xAF,0xE9,0x8A,0xE0,0x3F,0xF2,0x00,0x01,0x06,
    0xFB,0x00,0x11,0x10,0x6F,0xB0,0x0F,0xFF,0x33,0xFF,0x20,0x4C,0xF3,0x09,0xFE,0x97,0xDF,0x30,0x07,0xCF,0xEC,0x81,0xFF,0x10,
    0x0D,0xF3,0xFF,0x10,0x0D,0xF3,0xFF,0x10,0x0D,0xF3,0xFF,0xFF,0xFF,0xF3,0xFF,0x98,0x8E,0xF3,0xFF,0x10,0x0D,0xF3,0xFF,0x10,
    0x0D,0xF3,0xFF,0x10,0x0D,0xF3,0xFF,0x1F,0xF1,0xFF,0x1F,0xF1,0xFF,0x1F,0xF1,0xFF,0x1F,0xF1,0x00,0xFF,0x10,0x0F,0xF1,0x00,
    0xFF,0x10,0x0F,0xF1,0x00,0xFF,0x10,0x0F,0xF1,0x00,0xFF,0x10,0x1F,0xF0,0x5C,0xFB,0x09,0xEA,0x20,0xFF,0x10,0x7F,0xD1,0xFF,
    0x17,0xFC,0x10,0xFF,0x8F,0xC1,0x00,0xFF,0xFD,0x10,0x00,0xFF,0xFF,0x50,0x00,0xFF,0x6F,0xF5,0x00,0xFF,0x14,0xFF,0x50,0xFF,
    0x10,0x4F,0xF5,0xFF,0x10,0x00,0xFF,0x10,0x00,0xFF,0x10,0x00,0xFF,0x10,0x00,0xFF,0x10,0x00,0xFF,0x10,0x00,0xFF,0x88,0x85,
    0xFF,0xFF,0xFB,0xFF,0xD0,0x00,0xDF,0xEF,0xFF,0x40,0x5F,0xFE,0xFF,0xDB,0x0C,0xDF,0xEF,0xF7,0xF5,0xF6,0xFE,0xFF,0x1E,0xFE,
    0x1F,0xEF,0xF0,0x9F,0x80,0xFE,0xFF,0x02,0x72,0x0F,0xEF,0xF0,0x00,0x00,0xFE,0xFF,0x90,0x0C,0xF3,0xFF,0xF2,0x0C,0xF3,0xFF,
    0xEA,0x0C,0xF3,0xFF,0x8F,0x3C,0xF3,0xFF,0x1E,0xBC,0xF3,0xFF,0x07,0xFE,0xF3,0xFF,0x00,0xDF,0xF3,0xFF,0x00,0x6F,0xF3,0x00,
    0x8D,0xFE,0xA2,0x00,0xAF,0xD8,0xAF,0xE2,0x3F,0xE1,0x00,0xAF,0x86,0xFB,0x00,0x06,0xFB,0x6F,0xB0,0x00,0x6F,0xB3,0xFE,0x10,
    0x0A,0xF8,0x0A,0xFD,0x8A,0xFE,0x20,0x08,0xDF,0xEA,0x20,0xFF,0xFF,0xD6,0x0F,0xF7,0x8E,0xF5,0xFF,0x10,0x8F,0x8F,0xF3,0x3C,
    0xF7,0xFF,0xFF,0xFB,0x1F,0xF5,0x43,0x00,0xFF,0x10,0x00,0x0F,0xF1,0x00,0x00,0x00,0x8D,0xFE,0xA2,0x00,0xAF,0xD8,0xAF,0xE2,
    0x3F,0xE1,0x00,0xAF,0x86,0xFB,0x00,0x06,0xFB,0x6F,0xB0,0x00,0x6F,0xB3,0xFE,0x10,0x0A,0xF8,0x0B,0xFC,0x8A,0xFD,0x10,0x08,
    0xDF,0xFD,0x20,0x00,0x00,0x0A,0xF5,0x00,0x00,0x00,0x07,0x70,0xFF,0xFE,0xC5,0x00,0xFF,0x79,0xFF,0x10,0xFF,0x10,0xDF,0x30,
    0xFF,0x23,0xFE,0x10,0xFF,0xFF,0xE3,0x00,0xFF,0x59,0xFC,0x00,0xFF,0x10,0xCF,0x60,0xFF,0x10,0x3F,0xE1,0x04,0xCE,0xEC,0x60,
    0x1E,0xE8,0x8A,0x80,0x2F,0xC1,0x00,0x00,0x0D,0xFF,0xC8,0x10,0x01,0x7B,0xEF,0xD0,0x01,0x00,0x1E,0xF1,0x2E,0xA8,0x9F,0xD0,
    0x19,0xDE,0xEB,0x30,0xEF,0xFF,0xFF,0xF7,0x78,0xAF,0xD8,0x83,0x00,0x4F,0xC0,0x00,0x00,0x4F,0xC0,0x00,0x00,0x4F,0xC0,0x00,
    0x00,0x4F,0xC0,0x00,0x00,0x4F,0xC0,0x00,0x00,0x4F,0xC0,0x00,0xFF,0x10,0x2F,0xEF,0xF1,0x02,0xFE,0xFF,0x10,0x2F,0xEF,0xF1,
    0x02,0xFE,0xFF,0x10,0x2F,0xED,0xF3,0x04,0xFC,0x8F,0xC8,0xDF,0x71,0x8D,0xFD,0x80,0xCF,0x50,0x00,0xCF,0x46,0xFA,0x00,0x2F,
    0xD0,0x1E,0xF1,0x08,0xF8,0x00,0xAF,0x60,0xDF,0x20,0x04,0xFB,0x4F,0xC0,0x00,0x0D,0xFB,0xF6,0x00,0x00,0x8F,0xFF,0x10,0x00,
    0x02,0xFF,0xA0,0x00,0x8F,0x60,0x1F,0xF3,0x04,0xFA,0x5F,0xA0,0x4F,0xF6,0x08,0xF7,0x1F,0xE0,0x8E,0xCA,0x0C,0xF3,0x0D,0xF2,
    0xBA,0x8D,0x0F,0xE0,0x09,0xF6,0xE7,0x5F,0x6F,0xB0,0x05,0xFD,0xF3,0x1F,0xDF,0x70,0x02,0xFF,0xE0,0x0D,0xFF,0x40,0x00,0xDF,
    0xB0,0x09,0xFF,0x10,0x5F,0xC0,0x05,0xFC,0x00,0xAF,0x72,0xEF,0x20,0x01,0xEF,0xCF,0x70,0x00,0x05,0xFF,0xC0,0x00,0x00,0x6F,
    0xFD,0x00,0x00,0x2E,0xEA,0xF8,0x00,0x0B,0xF6,0x1D,0xF4,0x07,0xFB,0x00,0x4F,0xD1,0xCF,0x70,0x08,0xFB,0x2F,0xF2,0x3F,0xE2,
    0x07,0xFB,0xCF,0x60,0x00,0xCF,0xFB,0x00,0x00,0x3F,0xF2,0x00,0x00,0x1F,0xF0,0x00,0x00,0x1F,0xF0,0x00,0x00,0x1F,0xF0,0x00,
    0x6F,0xFF,0xFF,0xF5,0x38,0x88,0xBF,0xE2,0x00,0x02,0xEF,0x50,0x00,0x0C,0xF7,0x00,0x00,0xAF,0xA0,0x00,0x07,0xFC,0x10,0x00,
    0x4F,0xFA,0x88,0x84,0x8F,0xFF,0xFF,0xF7,0x1F,0xFF,0x41,0xFC,0x31,0x1F,0xC0,0x01,0xFC,0x00,0x1F,0xC0,0x01,0xFC,0x00,0x1F,
    0xC0,0x01,0xFC,0x00,0x1F,0xFF,0x40,0x33,0x31,0xD5,0x00,0x8A,0x00,0x3E,0x00,0x0D,0x40,0x09,0x90,0x04,0xE0,0x00,0xE3,0x00,
    0xA8,0x00,0x5D,0x4F,0xFF,0x11,0x3C,0xF1,0x00,0xBF,0x10,0x0B,0xF1,0x00,0xBF,0x10,0x0B,0xF1,0x00,0xBF,0x10,0x0B,0xF1,0x4F,
    0xFF,0x11,0x33,0x30,0x00,0x8F,0xB0,0x00,0x7F,0x9E,0xA0,0x6D,0x30,0x2B,0x90,0xFF,0xFF,0xF8,0x2D,0x60,0x02,0xD3,0x0C,0xEF,
    0xD8,0x00,0x74,0x4A,0xF5,0x09,0xDE,0xFF,0x86,0xFA,0x27,0xF8,0x7F,0xA3,0xCF,0x81,0xBE,0xCA,0xF8,0x1F,0xD0,0x00,0x00,0x1F,
    0xD0,0x00,0x00,0x1F,0xD9,0xED,0x40,0x1F,0xF9,0x7F,0xE1,0x1F,0xE0,0x0A,0xF4,0x1F,0xE0,0x0A,0xF4,0x1F,0xF9,0x7F,0xE1,0x1F,
    0xD9,0xED,0x40,0x04,0xBE,0xE9,0x2E,0xE7,0x67,0x7F,0x90,0x00,0x7F,0x90,0x00,0x2E,0xF7,0x68,0x04,0xBE,0xE9,0x00,0x00,0x0F,
    0xE0,0x00,0x00,0xFE,0x06,0xDD,0x7F,0xE2,0xFE,0x7A,0xFE,0x6F,0x90,0x1F,0xE6,0xF8,0x01,0xFE,0x2F,0xD4,0x8F,0xE0,0x6D,0xE8,
    0xFE,0x04,0xCE,0xE9,0x12,0xFC,0x57,0xF9,0x7F,0xFF,0xFF,0xD7,0xF9,0x33,0x32,0x2F,0xE6,0x58,0x90,0x4C,0xEE,0xC6,0x05,0xDF,
    0xD0,0xCF,0x63,0xCF,0xFF,0xB4,0xDF,0x64,0x0C,0xF1,0x00,0xCF,0x10,0x0C,0xF1,0x00,0xCF,0x10,0x05,0xDD,0x7F,0xE2,0xFE,0x7A,
    0xFE,0x6F,0x80,0x1F,0xE6,0xF8,0x01,0xFE,0x2F,0xE6,0xAF,0xE0,0x5D,0xE8,0xFD,0x06,0x54,0x9F,0x90,0x9E,0xFD,0x81,0x1F,0xD0,
    0x00,0x01,0xFD,0x00,0x00,0x1F,0xD8,0xED,0x41,0xFF,0xA9,0xFC,0x1F,0xE0,0x0F,0xE1,0xFD,0x00,0xFF,0x1F,0xD0,0x0F,0xF1,0xFD,
    0x00,0xFF,0x1F,0xD1,0x87,0x1F,0xD1,0xFD,0x1F,0xD1,0xFD,0x1F,0xD1,0xFD,0x01,0xFD,0x01,0x87,0x01,0xFD,0x01,0xFD,0x01,0xFD,
    0x01,0xFD,0x01,0xFD,0x01,0xFD,0x17,0xFA,0x5F,0xC3,0x1F,0xD0,0x00,0x00,0x1F,0xD0,0x00,0x00,0x1F,0xD0,0x7F,0xB1,0x1F,0xD7,
    0xFA,0x00,0x1F,0xFF,0xA0,0x00,0x1F,0xEE,0xE3,0x00,0x1F,0xD4,0xFE,0x20,0x1F,0xD0,0x5F,0xD2,0x1F,0xD1,0xFD,0x1F,0xD1,0xFD,
    0x1F,0xD1,0xFD,0x1F,0xD1,0xFD,0x1F,0xD8,0xEC,0x3B,0xEB,0x11,0xFF,0x9A,0xFF,0x8B,0xF7,0x1F,0xE0,0x4F,0xC0,0x5F,0x91,0xFD,
    0x03,0xFB,0x05,0xF9,0x1F,0xD0,0x3F,0xB0,0x5F,0x91,0xFD,0x03,0xFB,0x05,0xF9,0x1F,0xD9,0xED,0x41,0xFF,0x87,0xFC,0x1F,0xE0,
    0x0F,0xE1,0xFD,0x00,0xFF,0x1F,0xD0,0x0F,0xF1,0xFD,0x00,0xFF,0x04,0xCE,0xD9,0x12,0xFE,0x69,0xFA,0x7F,0x80,0x0F,0xF7,0xF8,
    0x00,0xFF,0x2F,0xE6,0x9F,0xA0,0x4C,0xEE,0x91,0x1F,0xD9,0xED,0x40,0x1F,0xF7,0x5E,0xE1,0x1F,0xE0,0x0A,0xF4,0x1F,0xE0,0x0A,
    0xF4,0x1F,0xF9,0x7F,0xE1,0x1F,0xD9,0xED,0x40,0x1F,0xD0,0x00,0x00,0x1F,0xD0,0x00,0x00,0x06,0xDD,0x7F,0xE2,0xFE,0x7A,0xFE,
    0x6F,0x80,0x1F,0xE6,0xF8,0x01,0xFE,0x2F,0xE6,0xAF,0xE0,0x6D,0xE7,0xFE,0x00,0x00,0x0F,0xE0,0x00,0x00,0xFE,0x1F,0xD9,0xE6,
    0x1F,0xFA,0x63,0x1F,0xE0,0x00,0x1F,0xD0,0x00,0x1F,0xD0,0x00,0x1F,0xD0,0x00,0x1A,0xEF,0xD7,0x6F,0x84,0x66,0x4F,0xDA,0x72,
    0x03,0x8A,0xFD,0x47,0x55,0xEE,0x3C,0xEF,0xD5,0x07,0x80,0x00,0xEF,0x00,0xDF,0xFF,0xF4,0xEF,0x55,0x0E,0xF0,0x00,0xEF,0x00,
    0x0D,0xF7,0x40,0x5E,0xFD,0x2F,0xC0,0x0F,0xE2,0xFC,0x00,0xFE,0x2F,0xC0,0x0F,0xE2,0xFC,0x01,0xFE,0x0E,0xF5,0xAF,0xE0,0x6E,
    0xE8,0xFE,0xAF,0x40,0x2F,0xC4,0xFA,0x07,0xF6,0x0D,0xE1,0xCE,0x10,0x7F,0x8F,0x90,0x01,0xFF,0xF3,0x00,0x0A,0xFD,0x00,0x7F,
    0x60,0xDF,0x13,0xFA,0x3F,0x91,0xFF,0x47,0xF6,0x0E,0xD5,0xEC,0x8B,0xF2,0x0A,0xFA,0xA8,0xBE,0xD0,0x06,0xFF,0x74,0xFF,0x90,
    0x02,0xFF,0x31,0xFF,0x50,0x5F,0xA0,0x9F,0x70,0x9F,0x9F,0xB0,0x01,0xDF,0xD1,0x00,0x1E,0xFE,0x20,0x0B,0xF7,0xFC,0x07,0xF8,
    0x07,0xF8,0xAF,0x40,0x2F,0xB3,0xFA,0x07,0xF5,0x0B,0xF2,0xDE,0x00,0x4F,0xBF,0x80,0x00,0xCF,0xF2,0x00,0x06,0xFB,0x00,0x03,
    0x9F,0x50,0x00,0xEE,0x90,0x00,0x6F,0xFF,0xFD,0x25,0x5C,0xFA,0x00,0x7F,0xB0,0x06,0xFB,0x10,0x4F,0xE6,0x55,0x8F,0xFF,0xFD,
    0x00,0x6E,0xF7,0x00,0xEF,0x41,0x00,0xED,0x00,0x03,0xFC,0x00,0x9F,0xF5,0x00,0x27,0xFB,0x00,0x00,0xFD,0x00,0x00,0xED,0x00,
    0x00,0xDF,0x20,0x00,0x7F,0xF7,0x00,0x01,0x21,0x99,0x99,0x99,0x99,0x99,0x99,0x99,0x99,0x99,0x99,0x77,0x9F,0xD4,0x00,0x26,
    0xFB,0x00,0x01,0xFC,0x00,0x00,0xFE,0x10,0x00,0x7F,0xF7,0x00,0xDF,0x51,0x01,0xFC,0x00,0x01,0xFC,0x00,0x04,0xFB,0x00,0x9F,
    0xE4,0x00,0x22,0x10,0x00,0x4D,0xE9,0x32,0x91,0xB5,0x4A,0xFF,0x90,0x10,0x00,0x21,0x00,0x4D,0x4D,0x4D,0x3D,0x2C,0x13,0x14,
    0x4D,0x3B,0x2C,0x3B,0x2C,0x3A,0x2B,0x00,0x58,0x2B,0x00,0x09,0x46,0x70,0x4C,0xEC,0xEC,0x70,0x1C,0x0D,0x00,0x04,0x91,0xB0,
    0x0C,0xDD,0xDE,0xC0,0x0B,0x19,0x40,0x01,0xC0,0xC1,0x00,0x00,0x80,0x03,0xAD,0xB4,0xD2,0x80,0x2D,0x48,0x00,0x3B,0xEA,0x20,
    0x08,0x5C,0x30,0x82,0xDA,0xCD,0xC4,0x00,0x80,0x00,0x04,0x00,0x3B,0xA1,0x00,0x0A,0x14,0x70,0x00,0xA1,0x48,0x00,0x03,0xAA,
    0x16,0x91,0x01,0x69,0x30,0x04,0x83,0x5B,0xA1,0x00,0x0B,0x06,0x60,0x00,0x7B,0xB2,0x03,0xDC,0x80,0x00,0xA5,0x01,0x00,0x08,
    0x70,0x00,0x00,0x9E,0x30,0x00,0x6A,0x4D,0x16,0x6A,0x50,0x7A,0x84,0x79,0x00,0xBC,0x00,0x9B,0xA9,0xD3,0x2C,0x2C,0x2A,0x06,
    0x70,0xD1,0x5A,0x09,0x70,0xA5,0x0A,0x60,0x78,0x02,0xC0,0x0A,0x40,0x25,0xC1,0x06,0x80,0x1E,0x00,0xD3,0x0B,0x40,0xC4,0x0E,
    0x13,0xC0,0x95,0x06,0x00,0x00,0x90,0x09,0x5A,0x86,0x0A,0xF5,0x09,0x3A,0x76,0x00,0x80,0x00,0x00,0x16,0x00,0x00,0x02,0xC0,
    0x00,0x00,0x2C,0x00,0x07,0xDD,0xFD,0xD2,0x00,0x2C,0x00,0x00,0x02,0xC0,0x00,0x01,0x04,0xF1,0x7C,0x0A,0x40,0x1D,0xD9,0x39,
    0x6F,0x00,0x00,0x78,0x00,0x00,0xD2,0x00,0x06,0x90,0x00,0x0D,0x20,0x00,0x5A,0x00,0x00,0xC3,0x00,0x04,0xB0,0x00,0x0B,0x40,
    0x00,0x3C,0x00,0x00,0x03,0xCD,0xA0,0x0C,0x50,0xA7,0x2E,0x00,0x5B,0x4D,0x4E,0x3D,0x4D,0x03,0x3D,0x2E,0x00,0x5B,0x0C,0x50,
    0xA7,0x03,0xDD,0xA0,0x7D,0xF3,0x03,0x2D,0x30,0x00,0xD3,0x00,0x0D,0x30,0x00,0xD3,0x00,0x0D,0x30,0x00,0xD3,0x07,0xDF,0xEC,
    0x1A,0xED,0x90,0x15,0x00,0xB7,0x00,0x00,0x88,0x00,0x01,0xD3,0x00,0x0A,0x70,0x00,0x98,0x00,0x09,0x90,0x00,0x3F,0xDD,0xD9,
    0x0C,0xDD,0xA1,0x02,0x00,0xA7,0x00,0x00,0xA8,0x00,0xBE,0xB1,0x00,0x01,0xA5,0x00,0x00,0x5B,0x22,0x00,0xA9,0x3C,0xEE,0xA1,
    0x00,0x08,0xF0,0x00,0x03,0xAF,0x00,0x00,0xB2,0xF0,0x00,0x86,0x1F,0x00,0x3B,0x01,0xF0,0x06,0xDD,0xDF,0xD1,0x00,0x01,0xF0,
    0x00,0x00,0x1F,0x00,0x0D,0xED,0xD2,0x0D,0x10,0x00,0x0D,0x10,0x00,0x0D,0xDD,0x80,0x02,0x01,0xB7,0x00,0x00,0x6A,0x12,0x01,
    0xB8,0x2D,0xED,0x90,0x02,0xBE,0xD4,0x0B,0x80,0x11,0x1E,0x00,0x00,0x3C,0x9C,0xA2,0x4F,0x40,0x7A,0x2E,0x00,0x3D,0x0D,0x30,
    0x6B,0x03,0xCC,0xB2,0x3D,0xDD,0xEB,0x00,0x00,0xA6,0x00,0x01,0xE1,0x00,0x07,0xA0,0x00,0x0C,0x40,0x00,0x3D,0x00,0x00,0x97,
    0x00,0x01,0xE2,0x00,0x05,0xCC,0xB2,0x0F,0x20,0x7A,0x1E,0x20,0x88,0x05,0xED,0xC1,0x0C,0x30,0x89,0x4C,0x00,0x3D,0x2E,0x20,
    0x7B,0x06,0xDD,0xB2,0x06,0xDC,0x90,0x2E,0x10,0x97,0x4C,0x00,0x5B,0x2E,0x20,0xAD,0x05,0xCC,0x7C,0x00,0x00,0x5A,0x02,0x01,
    0xC5,0x09,0xEE,0x70,0x39,0x6F,0x00,0x00,0x39,0x6F,0x6F,0x03,0x90,0x00,0x00,0x10,0x4F,0x17,0xC0,0xA4,0x00,0x00,0x00,0x5B,
    0x20,0x39,0xD9,0x30,0x7E,0x50,0x00,0x01,0x7C,0xA5,0x00,0x00,0x04,0x9D,0x20,0x00,0x00,0x11,0x7D,0xDD,0xDD,0x20,0x00,0x00,
    0x00,0x7E,0xEE,0xEE,0x20,0x79,0x30,0x00,0x01,0x5B,0xC6,0x10,0x00,0x01,0x9F,0x20,0x17,0xCB,0x50,0x6D,0x72,0x00,0x01,0x00,
    0x00,0x00,0x6C,0xDB,0x14,0x10,0xA8,0x00,0x0B,0x60,0x09,0xA0,0x03,0xC0,0x00,0x59,0x00,0x02,0x30,0x00,0x6B,0x00,0x02,0x9B,
    0xB4,0x01,0xC4,0x01,0xB1,0x86,0x1A,0xBB,0x4C,0x19,0x50,0xB5,0xC0,0xB1,0x07,0x5B,0x28,0x50,0xA5,0x77,0x19,0xA9,0x41,0xC6,
    0x00,0x00,0x01,0x8C,0xB5,0x00,0x00,0x8F,0x20,0x00,0x0C,0xB6,0x00,0x02,0xE4,0xB0,0x00,0x69,0x0E,0x10,0x0B,0x50,0xB5,0x01,
    0xFD,0xDE,0xA0,0x5B,0x00,0x2E,0x0A,0x70,0x00,0xD4,0x2F,0xDD,0xC3,0x02,0xF0,0x06,0xB0,0x2F,0x00,0x7A,0x02,0xFD,0xED,0x20,
    0x2F,0x00,0x6C,0x02,0xF0,0x00,0xF1,0x2F,0x00,0x4E,0x02,0xFD,0xDC,0x40,0x01,0xAE,0xD8,0x09,0x90,0x03,0x1F,0x10,0x00,0x3E,
    0x00,0x00,0x3E,0x00,0x00,0x1F,0x10,0x00,0x0A,0x90,0x03,0x01,0xAE,0xD8,0x4F,0xDC,0x60,0x4C,0x02,0xC6,0x4C,0x00,0x5C,0x4C,
    0x00,0x3E,0x4C,0x00,0x3E,0x4C,0x00,0x5C,0x4C,0x02,0xC6,0x4F,0xDC,0x60,0xEE,0xDD,0xBE,0x20,0x00,0xE2,0x00,0x0E,0xDD,0xD9,
    0xE2,0x00,0x0E,0x20,0x00,0xE2,0x00,0x0E,0xED,0xDC,0xBE,0xDD,0xDB,0x50,0x00,0xB5,0x00,0x0B,0xED,0xD8,0xB5,0x00,0x0B,0x50,
    0x00,0xB5,0x00,0x0B,0x50,0x00,0x02,0xBD,0xD6,0x0C,0x60,0x14,0x4D,0x00,0x00,0x6B,0x00,0x00,0x6B,0x03,0xDD,0x4D,0x00,0x2E,
    0x0C,0x60,0x2E,0x02,0xBD,0xC7,0x4C,0x00,0x3D,0x4C,0x00,0x3D,0x4C,0x00,0x3D,0x4F,0xDD,0xED,0x4C,0x00,0x3D,0x4C,0x00,0x3D,
    0x4C,0x00,0x3D,0x4C,0x00,0x3D,0xCE,0xFD,0x70,0x4D,0x00,0x04,0xD0,0x00,0x4D,0x00,0x04,0xD0,0x00,0x4D,0x00,0x04,0xD0,0x0C,
    0xEF,0xD7,0x00,0xDD,0xF2,0x00,0x00,0xE2,0x00,0x00,0xE2,0x00,0x00,0xE2,0x00,0x00,0xE2,0x00,0x00,0xF2,0x42,0x03,0xE0,0x4C,
    0xDD,0x50,0x4C,0x00,0x4D,0x24,0xC0,0x4D,0x20,0x4C,0x3D,0x30,0x04,0xEE,0x90,0x00,0x4E,0x5E,0x30,0x04,0xC0,0x5D,0x10,0x4C,
    0x00,0xB8,0x04,0xC0,0x02,0xE4,0xD4,0x00,0x00,0xD4,0x00,0x00,0xD4,0x00,0x00,0xD4,0x00,0x00,0xD4,0x00,0x00,0xD4,0x00,0x00,
    0xD4,0x00,0x00,0xDE,0xDD,0xD2,0x8F,0x10,0x7F,0x28,0xC6,0x0B,0xD2,0x88,0xB2,0x9D,0x28,0x7A,0x94,0xD2,0x87,0x5E,0x0D,0x28,
    0x70,0x20,0xD2,0x87,0x00,0x0D,0x28,0x70,0x00,0xD2,0x4F,0x50,0x3D,0x4E,0xB0,0x3D,0x4C,0xB2,0x3D,0x4C,0x58,0x3D,0x4C,0x0D,
    0x3D,0x4C,0x08,0x8D,0x4C,0x02,0xED,0x4C,0x00,0xBD,0x04,0xCD,0xA1,0x0E,0x40,0x99,0x4D,0x00,0x4D,0x5C,0x00,0x3F,0x5C,0x00,
    0x3F,0x4D,0x00,0x4D,0x1E,0x40,0x99,0x04,0xCD,0xA1,0xED,0xDC,0x40,0xE2,0x05,0xE0,0xE2,0x01,0xF1,0xE2,0x06,0xE0,0xED,0xDB,
    0x30,0xE2,0x00,0x00,0xE2,0x00,0x00,0xE2,0x00,0x00,0x04,0xCD,0xA1,0x0E,0x40,0x99,0x4D,0x00,0x4D,0x5C,0x00,0x3F,0x5C,0x00,
    0x3E,0x4D,0x00,0x4D,0x0E,0x40,0x98,0x04,0xCE,0xC1,0x00,0x02,0xD4,0x00,0x00,0x10,0x4F,0xDD,0xA1,0x04,0xD0,0x0B,0x80,0x4D,
    0x00,0x7A,0x04,0xD0,0x1B,0x50,0x4F,0xDF,0x90,0x04,0xD0,0x2D,0x50,0x4D,0x00,0x5D,0x04,0xD0,0x00,0xC6,0x05,0xCD,0xC4,0x1E,
    0x20,0x12,0x3D,0x00,0x00,0x0B,0xD9,0x40,0x00,0x37,0xD7,0x00,0x00,0x3D,0x14,0x00,0x6B,0x1B,0xDD,0xB2,0xAD,0xEF,0xDD,0x50,
    0x04,0xD0,0x00,0x00,0x4D,0x00,0x00,0x04,0xD0,0x00,0x00,0x4D,0x00,0x00,0x04,0xD0,0x00,0x00,0x4D,0x00,0x00,0x04,0xD0,0x00,
    0x3D,0x00,0x4C,0x3D,0x00,0x4C,0x3D,0x00,0x4C,0x3D,0x00,0x4C,0x3D,0x00,0x4C,0x3D,0x00,0x4C,0x1E,0x20,0x79,0x05,0xDD,0xB2,
    0x88,0x00,0x0E,0x24,0xC0,0x03,0xD0,0x0E,0x20,0x79,0x00,0xA6,0x0B,0x40,0x06,0xA1,0xE0,0x00,0x1E,0x5A,0x00,0x00,0xCC,0x60,
    0x00,0x07,0xF2,0x00,0xE2,0x00,0x08,0x8C,0x40,0x00,0x96,0x95,0x6E,0x0B,0x47,0x79,0xC3,0xD1,0x59,0xB6,0x6E,0x03,0xBB,0x2A,
    0xC0,0x0E,0x80,0xDA,0x00,0xD5,0x0B,0x70,0x3D,0x10,0x2E,0x10,0x98,0x0B,0x60,0x01,0xD6,0xB0,0x00,0x06,0xF2,0x00,0x00,0xAD,
    0x60,0x00,0x5C,0x2D,0x10,0x1D,0x30,0x79,0x09,0x90,0x01,0xD3,0x8A,0x00,0x1E,0x21,0xD3,0x09,0x80,0x05,0xB2,0xD1,0x00,0x0B,
    0xD6,0x00,0x00,0x4D,0x00,0x00,0x04,0xD0,0x00,0x00,0x4D,0x00,0x00,0x04,0xD0,0x00,0x1D,0xDD,0xEF,0x20,0x00,0x07,0xA0,0x00,
    0x02,0xE1,0x00,0x00,0xB6,0x00,0x00,0x6B,0x00,0x00,0x2D,0x20,0x00,0x0B,0x60,0x00,0x02,0xFD,0xDD,0xD4,0x8D,0x98,0x70,0x87,
    0x08,0x70,0x87,0x08,0x70,0x87,0x08,0x70,0x87,0x07,0xC8,0x3C,0x00,0x00,0x0B,0x40,0x00,0x04,0xB0,0x00,0x00,0xC3,0x00,0x00,
    0x5A,0x00,0x00,0x0D,0x20,0x00,0x06,0x90,0x00,0x00,0xD2,0x00,0x00,0x78,0x2B,0xF2,0x00,0xD2,0x00,0xD2,0x00,0xD2,0x00,0xD2,
    0x00,0xD2,0x00,0xD2,0x00,0xD2,0x00,0xD2,0x1B,0xD2,0x00,0x9E,0x30,0x06,0xB3,0xD2,0x3B,0x10,0x3B,0x66,0x66,0x66,0x40,0x2C,
    0x10,0x3A,0x09,0xCC,0xA1,0x02,0x00,0x78,0x05,0xBB,0xCA,0x2D,0x10,0x5A,0x3C,0x00,0xAA,0x09,0xBA,0x9A,0xF0,0x00,0x0F,0x00,
    0x00,0xF8,0xCC,0x2F,0x60,0x6A,0xF1,0x02,0xEF,0x10,0x2E,0xF6,0x07,0xAF,0x8C,0xC2,0x19,0xCD,0x79,0x90,0x02,0xD2,0x00,0x0D,
    0x20,0x00,0x99,0x00,0x21,0x9D,0xD7,0x00,0x00,0x69,0x00,0x00,0x69,0x05,0xDC,0xA9,0x1E,0x20,0xB9,0x4B,0x00,0x79,0x4B,0x00,
    0x69,0x1D,0x10,0xA9,0x05,0xBA,0xB9,0x03,0xBC,0xB2,0x1D,0x20,0x4B,0x4E,0xBB,0xBC,0x4C,0x00,0x00,0x1E,0x40,0x04,0x03,0xCD,
    0xD7,0x01,0xBC,0x80,0x5A,0x00,0xBD,0xEB,0x80,0x5A,0x00,0x05,0xA0,0x00,0x5A,0x00,0x05,0xA0,0x00,0x5A,0x00,0x05,0xDC,0x99,
    0x1E,0x20,0xB9,0x4B,0x00,0x79,0x4B,0x00,0x79,0x1E,0x20,0xB9,0x05,0xDC,0x98,0x01,0x00,0x96,0x08,0xCC,0x90,0xE0,0x00,0x0E,
    0x00,0x00,0xE7,0xCC,0x2E,0x50,0x88,0xE1,0x05,0xAE,0x00,0x5A,0xE0,0x05,0xAE,0x00,0x5A,0x00,0x1E,0x00,0x00,0x03,0x00,0x07,
    0xCE,0x00,0x00,0x1E,0x00,0x00,0x1E,0x00,0x00,0x1E,0x00,0x00,0x1E,0x00,0x1B,0xCF,0xBA,0x00,0xC3,0x00,0x31,0x5B,0xE3,0x00,
    0xC3,0x00,0xC3,0x00,0xC3,0x00,0xC3,0x00,0xC3,0x00,0xD2,0xCD,0x90,0xB4,0x00,0x00,0xB4,0x00,0x00,0xB4,0x0A,0x80,0xB5,0xA8,
    0x00,0xBD,0xE1,0x00,0xB7,0x89,0x00,0xB4,0x0C,0x50,0xB4,0x02,0xE2,0x2B,0xD7,0x00,0x00,0x87,0x00,0x00,0x87,0x00,0x00,0x87,
    0x00,0x00,0x87,0x00,0x00,0x87,0x00,0x00,0x78,0x00,0x00,0x1C,0xC7,0x6C,0xC9,0xCA,0x06,0x83,0xD0,0xD0,0x67,0x2C,0x0C,0x16,
    0x72,0xC0,0xC1,0x67,0x2C,0x0C,0x16,0x72,0xC0,0xC1,0xE8,0xAC,0x2E,0x40,0x78,0xE1,0x05,0xAE,0x00,0x5A,0xE0,0x05,0xAE,0x00,
    0x5A,0x04,0xCC,0xA1,0x1E,0x30,0x89,0x3D,0x00,0x3C,0x3C,0x00,0x3C,0x1E,0x30,0x89,0x04,0xCD,0xB1,0xF9,0xAB,0x2F,0x40,0x6A,
    0xF1,0x02,0xDF,0x10,0x2D,0xF6,0x07,0xAF,0x8C,0xC2,0xF0,0x00,0x0F,0x00,0x00,0x05,0xDC,0x9A,0x1E,0x20,0xAA,0x3C,0x00,0x6A,
    0x3C,0x00,0x6A,0x1E,0x20,0xAA,0x05,0xDC,0x9A,0x00,0x00,0x5A,0x00,0x00,0x5A,0x1E,0x7B,0xC2,0x1F,0x60,0x00,0x1F,0x00,0x00,
    0x1E,0x00,0x00,0x1E,0x00,0x00,0x1E,0x00,0x00,0x4C,0xCC,0x2C,0x40,0x11,0x8C,0x73,0x00,0x26,0xD5,0x20,0x09,0x7A,0xDC,0xB1,
    0x00,0x52,0x00,0x00,0xA4,0x00,0x3B,0xEC,0xB6,0x00,0xA4,0x00,0x00,0xA4,0x00,0x00,0xA4,0x00,0x00,0x96,0x00,0x00,0x3C,0xC6,
    0xE0,0x05,0xAE,0x00,0x5A,0xE0,0x05,0xAE,0x00,0x5A,0xD2,0x09,0xA5,0xC9,0x9A,0x4B,0x00,0x2D,0x0E,0x10,0x78,0x09,0x60,0xC3,
    0x03,0xC2,0xD0,0x00,0xDA,0x70,0x00,0x8F,0x20,0xD1,0x00,0x07,0x8A,0x51,0x30,0xA4,0x68,0x5E,0x0D,0x13,0xB9,0x85,0xC0,0x0D,
    0xA3,0xC9,0x00,0xB8,0x0D,0x50,0x1D,0x20,0x79,0x04,0xC4,0xC1,0x00,0x8E,0x20,0x00,0xBD,0x50,0x07,0xA2,0xD2,0x3D,0x10,0x4C,
    0x4C,0x00,0x1E,0x10,0xC3,0x07,0x90,0x06,0x90,0xC3,0x00,0x1D,0x4C,0x00,0x00,0x9D,0x60,0x00,0x03,0xE1,0x00,0x00,0x79,0x00,
    0x00,0xDC,0x10,0x00,0x9C,0xCD,0x90,0x02,0xD2,0x00,0xC5,0x00,0x97,0x00,0x6A,0x00,0x0E,0xCC,0xC7,0x00,0xAC,0x50,0x2D,0x00,
    0x02,0xD0,0x00,0x5C,0x00,0xAE,0x40,0x00,0x5B,0x00,0x02,0xD0,0x00,0x2D,0x00,0x01,0xE0,0x00,0x07,0xB5,0x2C,0x2C,0x2C,0x2C,
    0x2C,0x2C,0x2C,0x2C,0x2C,0x2C,0x16,0x9C,0x50,0x00,0x4B,0x00,0x04,0xC0,0x00,0x2D,0x00,0x00,0xAE,0x50,0x2E,0x10,0x03,0xC0,
    0x00,0x4B,0x00,0x05,0xA0,0x09,0xB3,0x00,0x3B,0xC7,0x26,0x25,0x21,0x8D,0x80,0x78,0x78,0x78,0x77,0x67,0x22,0x22,0x78,0xC3,
    0xAC,0x3A,0xB3,0x90,0x00,0x08,0x45,0x70,0x00,0x0B,0x18,0x30,0x08,0xCE,0xCE,0xC7,0x00,0x39,0x0C,0x00,0x00,0x66,0x39,0x00,
    0x3C,0xEC,0xDD,0xC1,0x00,0xC0,0x92,0x00,0x01,0xB0,0xC0,0x00,0x00,0x26,0x00,0x06,0xBC,0xA1,0x1D,0x26,0x10,0x1D,0x46,0x00,
    0x05,0xCE,0x80,0x00,0x26,0xA6,0x12,0x26,0x87,0x1B,0xCD,0xB1,0x00,0x26,0x00,0x00,0x13,0x00,0x1B,0xB5,0x00,0x92,0x06,0x60,
    0xC0,0x38,0x00,0x57,0x1B,0x0B,0x10,0x00,0x9A,0x45,0x60,0x00,0x00,0x01,0xB1,0x9A,0x40,0x00,0x84,0x57,0x1C,0x00,0x2A,0x05,
    0x70,0xC0,0x09,0x20,0x1B,0xB6,0x01,0xBC,0xC1,0x00,0x07,0x80,0x10,0x00,0x06,0x90,0x00,0x00,0x06,0xE6,0x00,0x20,0x2D,0x2D,
    0x50,0xD0,0x59,0x02,0xD7,0xA0,0x2D,0x10,0x4F,0x50,0x05,0xCB,0xB6,0xD2,0xCC,0xB0,0x01,0xB0,0x76,0x0C,0x20,0xE0,0x2C,0x01,
    0xD0,0x0D,0x00,0x94,0x03,0x90,0x06,0x1B,0x00,0x85,0x03,0xA0,0x0E,0x00,0xE0,0x0E,0x02,0xC0,0x58,0x0B,0x21,0x50,0x00,0x80,
    0x06,0x79,0x76,0x06,0xF6,0x06,0x69,0x66,0x00,0x80,0x00,0x00,0x26,0x00,0x00,0x03,0x90,0x00,0x00,0x39,0x00,0x0C,0xDE,0xED,
    0xD4,0x00,0x39,0x00,0x00,0x03,0x90,0x00,0x00,0x39,0x00,0x00,0x07,0x20,0xD2,0x2A,0x00,0x7D,0xD2,0x50,0xE1,0x00,0x93,0x00,
    0xC0,0x02,0xA0,0x07,0x60,0x0B,0x20,0x1C,0x00,0x48,0x00,0x94,0x00,0xC0,0x00,0x04,0xDD,0x80,0x0D,0x30,0xC3,0x3C,0x00,0x68,
    0x4A,0x00,0x5A,0x5A,0x00,0x5A,0x3C,0x00,0x68,0x0D,0x30,0xC4,0x04,0xDD,0x80,0xAE,0xC0,0x04,0x3C,0x00,0x02,0xC0,0x00,0x2C,
    0x00,0x02,0xC0,0x00,0x2C,0x00,0x02,0xC0,0x0A,0xEF,0xD6,0x2B,0xDD,0x60,0x24,0x01,0xD2,0x00,0x00,0xB4,0x00,0x02,0xD1,0x00,
    0x1C,0x40,0x00,0xB6,0x00,0x0A,0x70,0x00,0x4F,0xDD,0xD5,0x0C,0xDD,0x80,0x01,0x00,0xC4,0x00,0x01,0xC4,0x00,0xDF,0x90,0x00,
    0x01,0xB3,0x00,0x00,0x78,0x12,0x01,0xC5,0x2C,0xED,0x80,0x00,0x0C,0xC0,0x00,0x6A,0xC0,0x01,0xB3,0xC0,0x0A,0x43,0xC0,0x49,
    0x03,0xC0,0x7D,0xDE,0xFA,0x00,0x03,0xC0,0x00,0x03,0xC0,0x0E,0xDD,0xD0,0x0E,0x00,0x00,0x0E,0x00,0x00,0x0E,0xDD,0x60,0x02,
    0x02,0xD4,0x00,0x00,0x87,0x11,0x01,0xD4,0x2D,0xDD,0x70,0x01,0xAE,0xD3,0x0A,0x70,0x11,0x1E,0x00,0x00,0x4C,0xAD,0x91,0x4F,
    0x40,0x98,0x2D,0x00,0x5A,0x0C,0x30,0x98,0x03,0xCD,0xA1,0x2D,0xDD,0xF7,0x00,0x00,0xD2,0x00,0x04,0xC0,0x00,0x09,0x70,0x00,
    0x0E,0x10,0x00,0x4B,0x00,0x00,0xA6,0x00,0x01,0xE1,0x00,0x06,0xDD,0xA1,0x1E,0x10,0xA7,0x1E,0x10,0xA5,0x06,0xEE,0xA0,0x1C,
    0x20,0xA6,0x4B,0x00,0x5A,0x3E,0x10,0x97,0x07,0xDD,0xA1,0x07,0xDD,0x70,0x3D,0x10,0xC3,0x5A,0x00,0x87,0x2D,0x11,0xC9,0x06,
    0xCB,0x99,0x00,0x00,0x97,0x02,0x03,0xE1,0x0B,0xED,0x40,0x10,0xC3,0x31,0x00,0x41,0xC3,0x01,0x00,0xC3,0x03,0x10,0x00,0x00,
    0x00,0x72,0x0D,0x22,0xA0,0x00,0x00,0x00,0x10,0x00,0x28,0xD4,0x05,0xBC,0x61,0x0D,0xC3,0x00,0x00,0x4A,0xD8,0x20,0x00,0x01,
    0x6C,0xB2,0x00,0x00,0x03,0x20,0xCD,0xDD,0xDD,0x40,0x00,0x00,0x00,0xDD,0xDD,0xDD,0x40,0x10,0x00,0x00,0x0C,0xA4,0x00,0x00,
    0x04,0xAD,0x82,0x00,0x00,0x18,0xF4,0x01,0x6B,0xC6,0x19,0xD8,0x30,0x00,0x40,0x00,0x00,0x00,0x2B,0xDC,0x22,0x20,0x88,0x00,
    0x09,0x70,0x06,0xB0,0x00,0xE1,0x00,0x1C,0x00,0x00,0x40,0x00,0x1E,0x00,0x00,0x18,0xCB,0x92,0x00,0x02,0xC5,0x00,0x3B,0x20,
    0x0A,0x20,0x00,0x01,0xA0,0x29,0x04,0xBA,0xA1,0x92,0x56,0x0C,0x11,0xE1,0x74,0x56,0x0B,0x00,0xB1,0x83,0x29,0x0C,0x11,0xE3,
    0xA0,0x0B,0x34,0xBA,0x99,0x10,0x02,0xB4,0x00,0x25,0x00,0x00,0x18,0xBB,0x92,0x00,0x00,0x5F,0x20,0x00,0x0A,0xB8,0x00,0x01,
    0xD2,0xD0,0x00,0x59,0x0C,0x30,0x0B,0x40,0x68,0x01,0xFD,0xDD,0xD0,0x69,0x00,0x0B,0x4B,0x40,0x00,0x69,0xFD,0xDC,0x40,0xF0,
    0x05,0xC0,0xF0,0x05,0xB0,0xFD,0xDE,0x30,0xF0,0x04,0xD0,0xF0,0x00,0xE2,0xF0,0x03,0xE0,0xFD,0xDD,0x50,0x01,0x9E,0xDB,0x20,
    0xB8,0x00,0x34,0x3D,0x00,0x00,0x06,0xA0,0x00,0x00,0x6A,0x00,0x00,0x03,0xD0,0x00,0x00,0x0B,0x80,0x03,0x50,0x1A,0xED,0xB2,
    0xFD,0xDC,0x70,0x0F,0x00,0x2C,0x70,0xF0,0x00,0x3E,0x0F,0x00,0x00,0xF1,0xF0,0x00,0x0F,0x1F,0x00,0x03,0xE0,0xF0,0x02,0xC7,
    0x0F,0xDD,0xC7,0x00,0xFD,0xDD,0x8F,0x00,0x00,0xF0,0x00,0x0F,0xDD,0xD6,0xF0,0x00,0x0F,0x00,0x00,0xF0,0x00,0x0F,0xDD,0xD9,
    0xFD,0xDD,0x2F,0x00,0x00,0xF0,0x00,0x0F,0xDD,0xB0,0xF0,0x00,0x0F,0x00,0x00,0xF0,0x00,0x0F,0x00,0x00,0x01,0x9E,0xDC,0x50,
    0xB8,0x00,0x27,0x3D,0x00,0x00,0x06,0xA0,0x00,0x00,0x6A,0x00,0x8D,0xD3,0xD0,0x00,0x1E,0x0B,0x80,0x02,0xE0,0x1A,0xED,0xC5,
    0xF0,0x00,0x78,0xF0,0x00,0x78,0xF0,0x00,0x78,0xFD,0xDD,0xE8,0xF0,0x00,0x78,0xF0,0x00,0x78,0xF0,0x00,0x78,0xF0,0x00,0x78,
    0xFF,0xFF,0xFF,0xFF,0x00,0xF0,0x0F,0x00,0xF0,0x0F,0x00,0xF0,0x0F,0x00,0xF0,0x1E,0x04,0xC7,0xD4,0xF0,0x04,0xD2,0xF0,0x4D,
    0x20,0xF3,0xD3,0x00,0xFE,0x30,0x00,0xFA,0x90,0x00,0xF1,0xB7,0x00,0xF0,0x1C,0x60,0xF0,0x02,0xD5,0xF0,0x00,0x0F,0x00,0x00,
    0xF0,0x00,0x0F,0x00,0x00,0xF0,0x00,0x0F,0x00,0x00,0xF0,0x00,0x0F,0xDD,0xD7,0xF9,0x00,0x1E,0xAE,0xC0,0x05,0xCA,0xE8,0x50,
    0xA7,0xAE,0x3A,0x1C,0x5A,0xE0,0xC6,0x75,0xAE,0x08,0xE2,0x5A,0xE0,0x26,0x05,0xAE,0x00,0x00,0x5A,0xF8,0x00,0x78,0xED,0x10,
    0x78,0xE7,0x80,0x78,0xE1,0xD1,0x78,0xE0,0x87,0x78,0xE0,0x1D,0x78,0xE0,0x08,0xD8,0xE0,0x01,0xF8,0x01,0xAD,0xD9,0x10,0x0B,
    0x70,0x09,0x90,0x3D,0x00,0x01,0xE1,0x6A,0x00,0x00,0xC4,0x6A,0x00,0x00,0xC4,0x3D,0x00,0x01,0xE1,0x0B,0x80,0x09,0x90,0x01,
    0xAE,0xE9,0x10,0xFD,0xDA,0x1F,0x00,0xA8,0xF0,0x06,0xAF,0x00,0xA7,0xFD,0xDA,0x1F,0x00,0x00,0xF0,0x00,0x0F,0x00,0x00,0x01,
    0xAD,0xD9,0x10,0x0B,0x70,0x09,0x90,0x3D,0x00,0x01,0xE1,0x6A,0x00,0x00,0xC4,0x6A,0x00,0x00,0xC4,0x3D,0x00,0x01,0xE1,0x0B,
    0x70,0x09,0x80,0x01,0xAD,0xE9,0x00,0x00,0x00,0x3D,0x30,0xFD,0xDB,0x10,0xF0,0x09,0x80,0xF0,0x06,0xA0,0xF0,0x0A,0x50,0xFD,
    0xEC,0x00,0xF0,0x1B,0x70,0xF0,0x02,0xE1,0xF0,0x00,0xA6,0x07,0xDD,0xC4,0x3D,0x10,0x12,0x4C,0x00,0x00,0x1C,0xD9,0x40,0x00,
    0x37,0xD6,0x00,0x00,0x5B,0x23,0x00,0x89,0x3B,0xDD,0xB1,0xDD,0xEE,0xDD,0x20,0x07,0x80,0x00,0x00,0x78,0x00,0x00,0x07,0x80,
    0x00,0x00,0x78,0x00,0x00,0x07,0x80,0x00,0x00,0x78,0x00,0x00,0x07,0x80,0x00,0x2D,0x00,0x08,0x72,0xD0,0x00,0x87,0x2D,0x00,
    0x08,0x72,0xD0,0x00,0x87,0x2D,0x00,0x08,0x71,0xE0,0x00,0x96,0x0C,0x50,0x1D,0x20,0x2B,0xDD,0x50,0xB4,0x00,0x07,0x96,0x90,
    0x00,0xC4,0x1E,0x00,0x2D,0x00,0xB5,0x07,0x80,0x05,0xA0,0xC3,0x00,0x1E,0x3D,0x00,0x00,0xAC,0x80,0x00,0x05,0xF2,0x00,0x87,
    0x00,0xB9,0x00,0x87,0x5A,0x00,0xCC,0x00,0xC3,0x2D,0x03,0x9B,0x10,0xE0,0x0D,0x26,0x68,0x43,0xB0,0x0A,0x59,0x34,0x87,0x80,
    0x06,0x9C,0x01,0xBA,0x50,0x03,0xDB,0x00,0xCE,0x10,0x00,0xE8,0x00,0x9D,0x00,0x2D,0x10,0x1D,0x20,0x79,0x09,0x70,0x00,0xC7,
    0xC0,0x00,0x04,0xF4,0x00,0x00,0x8E,0x60,0x00,0x3D,0x2D,0x10,0x0C,0x40,0x69,0x06,0xA0,0x00,0xC4,0xB5,0x00,0x4C,0x2D,0x10,
    0xC3,0x07,0x97,0x90,0x00,0xCD,0x10,0x00,0x78,0x00,0x00,0x78,0x00,0x00,0x78,0x00,0x00,0x78,0x00,0x6D,0xDD,0xDF,0x40,0x00,
    0x06,0xC0,0x00,0x02,0xD2,0x00,0x00,0xC5,0x00,0x00,0x99,0x00,0x00,0x5C,0x10,0x00,0x2D,0x30,0x00,0x08,0xFD,0xDD,0xD5,0x2E,
    0xB2,0xC0,0x2C,0x02,0xC0,0x2C,0x02,0xC0,0x2C,0x02,0xC0,0x2C,0x02,0xDB,0xC0,0x00,0x94,0x00,0x48,0x00,0x1C,0x00,0x0B,0x20,
    0x07,0x60,0x02,0xA0,0x00,0xC0,0x00,0x93,0xBF,0x10,0xD1,0x0D,0x10,0xD1,0x0D,0x10,0xD1,0x0D,0x10,0xD1,0x0D,0x1B,0xD1,0x00,
    0xBE,0x30,0x00,0x98,0x3C,0x20,0x78,0x00,0x3B,0x10,0x1B,0xBB,0xBB,0x10,0xB3,0x1A,0x0B,0xCC,0x60,0x01,0x01,0xC1,0x07,0xCB,
    0xE3,0x4B,0x00,0xB3,0x59,0x01,0xE3,0x1B,0xA9,0xB3,0x1C,0x00,0x00,0x1C,0x00,0x00,0x1D,0xAC,0xA1,0x1F,0x30,0x87,0x1D,0x00,
    0x3B,0x1D,0x00,0x3B,0x1F,0x30,0x87,0x1C,0x9C,0xA1,0x05,0xCC,0xA2,0xD1,0x01,0x69,0x00,0x06,0x80,0x00,0x2D,0x10,0x10,0x5C,
    0xCA,0x00,0x00,0x77,0x00,0x00,0x77,0x07,0xDB,0xA7,0x2D,0x11,0xD7,0x68,0x00,0x87,0x68,0x00,0x87,0x2C,0x00,0xC7,0x07,0xBA,
    0xA7,0x05,0xCC,0xA0,0x2B,0x00,0x86,0x6D,0xBB,0xC8,0x69,0x00,0x00,0x2E,0x20,0x12,0x05,0xCD,0xC4,0x07,0xD9,0x0D,0x10,0x9F,
    0xB5,0x0E,0x00,0x0E,0x00,0x0E,0x00,0x0E,0x00,0x0E,0x00,0x07,0xDB,0xA7,0x2C,0x11,0xC7,0x68,0x00,0x87,0x68,0x00,0x87,0x2C,
    0x11,0xC7,0x07,0xDB,0x96,0x01,0x00,0xB3,0x09,0xCC,0x70,0x1C,0x00,0x00,0x1C,0x00,0x00,0x1C,0x9D,0xB0,0x1F,0x30,0xA5,0x1D,
    0x00,0x67,0x1C,0x00,0x67,0x1C,0x00,0x67,0x1C,0x00,0x67,0x1D,0x03,0x1D,0x1D,0x1D,0x1D,0x1D,0x1D,0x01,0xD0,0x03,0x01,0xD0,
    0x1D,0x01,0xD0,0x1D,0x01,0xD0,0x1D,0x02,0xC2,0xD5,0x1C,0x00,0x00,0x1C,0x00,0x00,0x1C,0x02,0xC3,0x1C,0x2C,0x30,0x1E,0xD2,
    0x00,0x1D,0xB6,0x00,0x1C,0x1C,0x50,0x1C,0x01,0xC5,0x1D,0x1D,0x1D,0x1D,0x1D,0x1D,0x1D,0x1D,0x1C,0x9D,0xA4,0xCD,0x41,0xF3,
    0x0B,0xA0,0x3B,0x1D,0x00,0x86,0x00,0xD1,0xC0,0x08,0x50,0x0D,0x1C,0x00,0x85,0x00,0xD1,0xC0,0x08,0x50,0x0D,0x1D,0x8A,0xB0,
    0x1F,0x20,0x95,0x1D,0x00,0x67,0x1C,0x00,0x67,0x1C,0x00,0x67,0x1C,0x00,0x67,0x06,0xCC,0x70,0x2D,0x10,0xC4,0x68,0x00,0x78,
    0x68,0x00,0x78,0x2D,0x10,0xC4,0x06,0xDD,0x70,0x1D,0x9A,0xA1,0x1F,0x20,0x77,0x1D,0x00,0x3B,0x1D,0x00,0x3B,0x1F,0x40,0x87,
    0x1C,0x9C,0xA1,0x1C,0x00,0x00,0x1C,0x00,0x00,0x07,0xDB,0xA7,0x2D,0x11,0xD7,0x68,0x00,0x87,0x68,0x00,0x87,0x2D,0x11,0xC7,
    0x07,0xDB,0x97,0x00,0x00,0x77,0x00,0x00,0x77,0x1D,0x9B,0x11,0xF2,0x00,0x1D,0x00,0x01,0xC0,0x00,0x1C,0x00,0x01,0xC0,0x00,
    0x1B,0xCC,0x56,0x80,0x01,0x3D,0x83,0x00,0x16,0xC7,0x20,0x05,0xA5,0xCC,0xC3,0x16,0x00,0x1C,0x00,0x9E,0xB8,0x1C,0x00,0x1C,
    0x00,0x1C,0x00,0x0D,0x00,0x09,0xC8,0x2B,0x00,0x77,0x2B,0x00,0x77,0x2B,0x00,0x77,0x2B,0x00,0x77,0x1D,0x00,0xB7,0x07,0xBA,
    0xA7,0x86,0x00,0x87,0x3B,0x00,0xD2,0x0D,0x23,0xB0,0x08,0x68,0x60,0x03,0xCD,0x10,0x00,0xCB,0x00,0x76,0x08,0xB0,0x4A,0x3A,
    0x0B,0xC0,0x76,0x0D,0x1B,0x93,0xB2,0x0B,0x68,0x57,0xD0,0x08,0xD4,0x1D,0xA0,0x04,0xF1,0x0D,0x70,0x3C,0x01,0xD3,0x08,0x89,
    0x70,0x00,0xCC,0x00,0x01,0xDD,0x10,0x0B,0x57,0x90,0x6A,0x00,0xC4,0x87,0x00,0x86,0x2C,0x00,0xD1,0x0B,0x34,0xA0,0x05,0x9A,
    0x40,0x00,0xDD,0x00,0x00,0x98,0x00,0x00,0xC2,0x00,0x2D,0x80,0x00,0x5C,0xCC,0xC0,0x00,0xB5,0x00,0x88,0x00,0x5B,0x00,0x2D,
    0x10,0x08,0xDC,0xC9,0x00,0xBB,0x10,0x3B,0x00,0x04,0xA0,0x00,0x69,0x00,0x9E,0x30,0x00,0x68,0x00,0x04,0xA0,0x00,0x3A,0x00,
    0x02,0xC0,0x00,0x09,0xB1,0xB1,0xB1,0xB1,0xB1,0xB1,0xB1,0xB1,0xB1,0xB1,0xB1,0x61,0x8C,0x40,0x00,0x58,0x00,0x05,0x90,0x00,
    0x4B,0x00,0x00,0xCD,0x10,0x3B,0x00,0x05,0x90,0x00,0x59,0x00,0x06,0x80,0x08,0xB2,0x00,0x6C,0xC6,0x26,0x48,0x12,0x9D,0x90,
};
typedef struct { unsigned short off; unsigned char w, h; signed char xo, yo; unsigned char adv; } ngi_glyph;
typedef struct { int ascent, height; const ngi_glyph *g; } ngi_fontinfo;
static const ngi_glyph ngi_glyphs_normal[95] = {
    {0,0,0,0,0,3}, {0,2,8,1,-8,4}, {8,3,3,1,-8,5}, {13,9,8,0,-8,9}, {49,6,10,0,-8,7}, {79,10,8,0,-8,10},
    {119,8,8,0,-8,9}, {151,1,3,1,-8,3}, {153,3,10,1,-8,4}, {168,3,10,1,-8,4}, {183,5,5,0,-8,6}, {196,8,7,1,-7,9},
    {224,3,3,0,-2,4}, {229,4,1,0,-3,4}, {231,2,2,1,-2,4}, {233,4,9,0,-8,4}, {251,7,8,0,-8,7}, {279,5,8,1,-8,7},
    {299,6,8,0,-8,7}, {323,7,8,0,-8,7}, {351,7,8,0,-8,7}, {379,6,8,0,-8,7}, {403,7,8,0,-8,7}, {431,6,8,0,-8,7},
    {455,7,8,0,-8,7}, {483,7,8,0,-8,7}, {511,2,6,1,-6,4}, {517,3,8,0,-7,4}, {529,7,7,1,-7,9}, {554,8,3,1,-5,9},
    {566,8,7,1,-7,9}, {594,5,8,0,-8,6}, {614,11,10,0,-8,11}, {669,8,8,0,-8,8}, {701,6,8,1,-8,8}, {725,8,8,0,-8,8},
    {757,7,8,1,-8,8}, {785,6,8,1,-8,7}, {809,5,8,1,-8,6}, {829,8,8,0,-8,9}, {861,7,8,1,-8,8}, {889,2,8,1,-8,3},
    {897,4,10,-1,-8,3}, {917,7,8,1,-8,7}, {945,6,8,1,-8,6}, {969,8,8,1,-8,9}, {1001,7,8,1,-8,8}, {1029,8,8,0,-8,9},
    {1061,6,8,1,-8,7}, {1085,8,9,0,-8,9}, {1121,7,8,1,-8,8}, {1149,7,8,0,-8,7}, {1177,7,8,0,-8,7}, {1205,8,8,0,-8,8},
    {1237,8,8,0,-8,8}, {1269,11,8,0,-8,11}, {1313,7,8,0,-8,8}, {1341,7,8,0,-8,7}, {1369,8,8,0,-8,8}, {1401,4,10,0,-8,4},
    {1421,4,9,0,-8,4}, {1439,3,10,1,-8,4}, {1454,7,3,1,-8,9}, {1465,7,1,-1,2,6}, {1469,3,2,1,-9,6}, {1472,6,6,0,-6,7},
    {1490,6,8,1,-8,7}, {1514,6,6,0,-6,6}, {1532,6,8,0,-8,7}, {1556,7,6,0,-6,7}, {1577,5,8,0,-8,4}, {1597,6,8,0,-6,7},
    {1621,5,8,1,-8,7}, {1641,1,8,1,-8,3}, {1645,3,10,-1,-8,3}, {1660,6,8,1,-8,6}, {1684,1,8,1,-8,3}, {1688,9,6,1,-6,11},
    {1715,5,6,1,-6,7}, {1730,7,6,0,-6,7}, {1751,6,8,1,-6,7}, {1775,6,8,0,-6,7}, {1799,4,6,1,-6,5}, {1811,6,6,0,-6,6},
    {1829,5,8,0,-8,4}, {1849,6,6,0,-6,7}, {1867,7,6,0,-6,7}, {1888,9,6,0,-6,9}, {1915,6,6,0,-6,7}, {1933,7,8,0,-6,7},
    {1961,6,6,0,-6,6}, {1979,5,10,1,-8,7}, {2004,2,11,1,-8,4}, {2015,5,10,1,-8,7}, {2040,8,2,1,-5,9},
};
static const ngi_glyph ngi_glyphs_bold[95] = {
    {2048,0,0,0,0,3}, {2048,3,8,1,-8,5}, {2060,4,3,1,-8,6}, {2066,9,8,0,-8,9}, {2102,7,10,0,-8,8}, {2137,11,8,0,-8,11},
    {2181,9,8,0,-8,10}, {2217,2,3,1,-8,3}, {2220,3,10,1,-8,5}, {2235,4,10,1,-8,5}, {2255,6,5,0,-8,6}, {2270,8,7,1,-7,9},
    {2298,4,4,0,-2,4}, {2306,4,2,0,-4,5}, {2310,3,2,1,-2,4}, {2313,4,9,0,-8,4}, {2331,8,8,0,-8,8}, {2363,6,8,1,-8,8},
    {2387,7,8,0,-8,8}, {2415,7,8,0,-8,8}, {2443,8,8,0,-8,8}, {2475,7,8,0,-8,8}, {2503,7,8,0,-8,8}, {2531,7,8,0,-8,8},
    {2559,7,8,0,-8,8}, {2587,7,8,0,-8,8}, {2615,3,6,1,-6,4}, {2624,4,8,0,-6,4}, {2640,8,7,1,-7,9}, {2668,8,4,1,-5,9},
    {2684,8,7,1,-7,9}, {2712,6,8,0,-8,6}, {2736,11,9,0,-7,11}, {2786,9,8,0,-8,9}, {2822,7,8,1,-8,8}, {2850,8,8,0,-8,8},
    {2882,8,8,1,-8,9}, {2914,6,8,1,-8,8}, {2938,6,8,1,-8,8}, {2962,9,8,0,-8,9}, {2998,8,8,1,-8,9}, {3030,3,8,1,-8,4},
    {3042,5,10,-1,-8,4}, {3067,8,8,1,-8,9}, {3099,6,8,1,-8,7}, {3123,9,8,1,-8,11}, {3159,8,8,1,-8,9}, {3191,9,8,0,-8,9},
    {3227,7,8,1,-8,8}, {3255,9,10,0,-8,9}, {3300,8,8,1,-8,8}, {3332,8,8,0,-8,8}, {3364,8,8,0,-8,8}, {3396,7,8,1,-8,9},
    {3424,9,8,0,-8,9}, {3460,12,8,0,-8,12}, {3508,9,8,0,-8,8}, {3544,8,8,0,-8,8}, {3576,8,8,0,-8,8}, {3608,5,10,0,-8,5},
    {3633,4,9,0,-8,4}, {3651,5,10,0,-8,5}, {3676,7,3,1,-8,9}, {3687,6,1,0,2,6}, {3690,4,2,0,-9,6}, {3694,7,6,0,-6,7},
    {3715,8,8,0,-8,8}, {3747,6,6,0,-6,7}, {3765,7,8,0,-8,8}, {3793,7,6,0,-6,7}, {3814,5,8,0,-8,5}, {3834,7,8,0,-6,8},
    {3862,7,8,0,-8,8}, {3890,3,8,0,-8,4}, {3902,4,10,-1,-8,4}, {3922,8,8,0,-8,8}, {3954,3,8,0,-8,4}, {3966,11,6,0,-6,11},
    {3999,7,6,0,-6,8}, {4020,7,6,0,-6,8}, {4041,8,8,0,-6,8}, {4073,7,8,0,-6,8}, {4101,6,6,0,-6,5}, {4119,6,6,0,-6,7},
    {4137,5,8,0,-8,5}, {4157,7,6,0,-6,8}, {4178,7,6,0,-6,7}, {4199,10,6,0,-6,10}, {4229,7,6,0,-6,7}, {4250,7,8,0,-6,7},
    {4278,6,6,0,-6,6}, {4296,6,11,1,-8,8}, {4329,2,11,1,-8,4}, {4340,6,11,1,-8,8}, {4373,8,3,1,-5,9},
};
static const ngi_glyph ngi_glyphs_mono[95] = {
    {4385,0,0,0,0,7}, {4385,2,8,2,-8,7}, {4393,4,3,1,-8,7}, {4399,7,8,0,-8,7}, {4427,5,10,1,-8,7}, {4452,7,8,0,-8,7},
    {4480,7,8,0,-8,7}, {4508,2,3,2,-8,7}, {4511,3,10,2,-8,7}, {4526,3,10,2,-8,7}, {4541,5,5,1,-8,7}, {4554,7,6,0,-7,7},
    {4575,3,4,2,-3,7}, {4581,4,1,1,-3,7}, {4583,2,2,2,-2,7}, {4585,6,9,0,-8,7}, {4612,6,8,0,-8,7}, {4636,5,8,1,-8,7},
    {4656,6,8,0,-8,7}, {4680,6,8,0,-8,7}, {4704,7,8,0,-8,7}, {4732,6,8,0,-8,7}, {4756,6,8,0,-8,7}, {4780,6,8,0,-8,7},
    {4804,6,8,0,-8,7}, {4828,6,8,0,-8,7}, {4852,2,6,2,-6,7}, {4858,3,7,2,-6,7}, {4869,7,6,0,-6,7}, {4890,7,3,0,-5,7},
    {4901,7,6,0,-6,7}, {4922,5,8,1,-8,7}, {4942,7,9,0,-7,7}, {4974,7,8,0,-8,7}, {5002,7,8,0,-8,7}, {5030,6,8,0,-8,7},
    {5054,6,8,0,-8,7}, {5078,5,8,1,-8,7}, {5098,5,8,1,-8,7}, {5118,6,8,0,-8,7}, {5142,6,8,0,-8,7}, {5166,5,8,1,-8,7},
    {5186,6,8,0,-8,7}, {5210,7,8,0,-8,7}, {5238,6,8,1,-8,7}, {5262,7,8,0,-8,7}, {5290,6,8,0,-8,7}, {5314,6,8,0,-8,7},
    {5338,6,8,1,-8,7}, {5362,6,10,0,-8,7}, {5392,7,8,0,-8,7}, {5420,6,8,0,-8,7}, {5444,7,8,0,-8,7}, {5472,6,8,0,-8,7},
    {5496,7,8,0,-8,7}, {5524,7,8,0,-8,7}, {5552,7,8,0,-8,7}, {5580,7,8,0,-8,7}, {5608,7,8,0,-8,7}, {5636,3,10,2,-8,7},
    {5651,6,9,0,-8,7}, {5678,4,10,1,-8,7}, {5698,6,3,0,-8,7}, {5707,7,1,0,2,7}, {5711,3,2,1,-9,7}, {5714,6,6,0,-6,7},
    {5732,5,8,1,-8,7}, {5752,5,6,1,-6,7}, {5767,6,8,0,-8,7}, {5791,6,6,0,-6,7}, {5809,5,8,1,-8,7}, {5829,6,8,0,-6,7},
    {5853,5,8,1,-8,7}, {5873,6,8,0,-8,7}, {5897,4,10,1,-8,7}, {5917,6,8,1,-8,7}, {5941,6,8,0,-8,7}, {5965,7,6,0,-6,7},
    {5986,5,6,1,-6,7}, {6001,6,6,0,-6,7}, {6019,5,8,1,-6,7}, {6039,6,8,0,-6,7}, {6063,6,6,1,-6,7}, {6081,5,6,1,-6,7},
    {6096,6,8,0,-8,7}, {6120,5,6,1,-6,7}, {6135,6,6,0,-6,7}, {6153,7,6,0,-6,7}, {6174,6,6,0,-6,7}, {6192,7,8,0,-6,7},
    {6220,5,6,1,-6,7}, {6235,5,10,1,-8,7}, {6260,2,11,2,-8,7}, {6271,5,10,1,-8,7}, {6296,7,2,0,-5,7},
};
static const ngi_glyph ngi_glyphs_small[95] = {
    {6303,0,0,0,0,3}, {6303,2,8,1,-8,4}, {6311,3,3,1,-8,5}, {6316,8,8,0,-8,8}, {6348,6,10,0,-8,6}, {6378,9,8,0,-8,10},
    {6414,8,8,0,-8,8}, {6446,1,3,1,-8,3}, {6448,3,10,0,-8,4}, {6463,3,10,0,-8,4}, {6478,5,5,0,-8,5}, {6491,7,7,1,-7,8},
    {6516,3,3,0,-2,3}, {6521,4,1,0,-3,4}, {6523,2,2,1,-2,3}, {6525,4,9,0,-8,3}, {6543,6,8,0,-8,6}, {6567,5,8,1,-8,6},
    {6587,6,8,0,-8,6}, {6611,6,8,0,-8,6}, {6635,6,8,0,-8,6}, {6659,6,8,0,-8,6}, {6683,6,8,0,-8,6}, {6707,6,8,0,-8,6},
    {6731,6,8,0,-8,6}, {6755,6,8,0,-8,6}, {6779,2,6,1,-6,3}, {6785,3,8,0,-7,3}, {6797,7,7,1,-7,8}, {6822,7,3,1,-5,8},
    {6833,7,7,1,-7,8}, {6858,5,8,0,-8,5}, {6878,10,10,0,-8,10}, {6928,7,8,0,-8,7}, {6956,6,8,1,-8,7}, {6980,7,8,0,-8,7},
    {7008,7,8,1,-8,8}, {7036,5,8,1,-8,6}, {7056,5,8,1,-8,6}, {7076,7,8,0,-8,8}, {7104,6,8,1,-8,8}, {7128,1,8,1,-8,3},
    {7132,3,10,-1,-8,3}, {7147,6,8,1,-8,7}, {7171,5,8,1,-8,6}, {7191,7,8,1,-8,9}, {7219,6,8,1,-8,7}, {7243,8,8,0,-8,8},
    {7275,5,8,1,-8,6}, {7295,8,9,0,-8,8}, {7331,6,8,1,-8,7}, {7355,6,8,0,-8,6}, {7379,7,8,0,-8,6}, {7407,7,8,0,-8,7},
    {7435,7,8,0,-8,7}, {7463,10,8,0,-8,10}, {7503,7,8,0,-8,7}, {7531,6,8,0,-8,6}, {7555,7,8,0,-8,7}, {7583,3,10,0,-8,4},
    {7598,4,9,0,-8,3}, {7616,3,10,1,-8,4}, {7631,7,3,1,-8,8}, {7642,7,1,-1,2,5}, {7646,2,2,1,-9,5}, {7648,6,6,0,-6,6},
    {7666,6,8,0,-8,6}, {7690,5,6,0,-6,6}, {7705,6,8,0,-8,6}, {7729,6,6,0,-6,6}, {7747,4,8,0,-8,4}, {7763,6,8,0,-6,6},
    {7787,6,8,0,-8,6}, {7811,2,8,0,-8,3}, {7819,3,10,-1,-8,3}, {7834,6,8,0,-8,6}, {7858,2,8,0,-8,3}, {7866,9,6,0,-6,10},
    {7893,6,6,0,-6,6}, {7911,6,6,0,-6,6}, {7929,6,8,0,-6,6}, {7953,6,8,0,-6,6}, {7977,5,6,0,-6,4}, {7992,5,6,0,-6,5},
    {8007,4,8,0,-8,4}, {8023,6,6,0,-6,6}, {8041,6,6,0,-6,6}, {8059,8,6,0,-6,8}, {8083,6,6,0,-6,6}, {8101,6,8,0,-6,6},
    {8125,5,6,0,-6,5}, {8140,5,10,1,-8,6}, {8165,2,11,1,-8,3}, {8176,5,10,1,-8,6}, {8201,7,2,1,-5,8},
};
static const ngi_fontinfo ngi_fonts[4] = {
    { 11, 13, ngi_glyphs_normal },
    { 11, 13, ngi_glyphs_bold },
    { 11, 13, ngi_glyphs_mono },
    { 11, 13, ngi_glyphs_small },
};

static const ngi_glyph *ngi_font_glyph(int font, unsigned int cp) {
    int f = ngi_clampi(font, 0, 3);
    if (cp < 32 || cp > 126) cp = '?';
    return &ngi_fonts[f].g[cp - 32];
}
/* decode one utf-8 sequence, returns bytes consumed (invalid / non-ascii -> '?') */
static int ngi_utf8_decode(const char *s, int len, unsigned int *cp) {
    unsigned char c = (unsigned char)s[0];
    int n = 1;
    if (c < 0x80) { *cp = c; return 1; }
    if ((c & 0xE0) == 0xC0) n = 2; else if ((c & 0xF0) == 0xE0) n = 3; else if ((c & 0xF8) == 0xF0) n = 4;
    if (n > len) n = len;
    *cp = 0xFFFF;
    return n;
}
static int ngi_font_text_width(int font, const char *s, int len) {
    int i = 0, w = 0;
    while (i < len) { unsigned int cp; i += ngi_utf8_decode(s + i, len - i, &cp); w += ngi_font_glyph(font, cp)->adv; }
    return w;
}
static int ngi_font_height(int font) { return ngi_fonts[ngi_clampi(font, 0, 3)].height; }
static int ngi_font_ascent(int font) { return ngi_fonts[ngi_clampi(font, 0, 3)].ascent; }
static int ngi_glyph_alpha(const ngi_glyph *g, int idx) {
    unsigned char b = ngi_fd[g->off + idx / 2];
    return (idx & 1) ? (b & 15) : (b >> 4);
}

typedef struct { unsigned int *px; int w, h, cx0, cy0, cx1, cy1; } ngi_surf;
typedef struct { unsigned char *rgba; int w, h; } ngi_softtex;

static void ngis_set_clip(ngi_surf *s, int x, int y, int w, int h) {
    s->cx0 = ngi_maxi(x, 0); s->cy0 = ngi_maxi(y, 0);
    s->cx1 = ngi_mini(x + w, s->w); s->cy1 = ngi_mini(y + h, s->h);
}
static void ngis_clear_clip(ngi_surf *s) { s->cx0 = 0; s->cy0 = 0; s->cx1 = s->w; s->cy1 = s->h; }
static void ngis_blend(unsigned int *p, int r, int g, int b, int a) {
    if (a >= 255) { *p = 0xFF000000u | ((unsigned)r << 16) | ((unsigned)g << 8) | (unsigned)b; return; }
    if (a <= 0) return;
    {
        unsigned int d = *p;
        int dr = (int)((d >> 16) & 255), dg = (int)((d >> 8) & 255), db = (int)(d & 255);
        dr += ((r - dr) * a + 127) / 255; dg += ((g - dg) * a + 127) / 255; db += ((b - db) * a + 127) / 255;
        *p = 0xFF000000u | ((unsigned)dr << 16) | ((unsigned)dg << 8) | (unsigned)db;
    }
}
static void ngis_fill(ngi_surf *s, int x, int y, int w, int h, ng_color c) {
    int x0 = ngi_maxi(x, s->cx0), y0 = ngi_maxi(y, s->cy0), x1 = ngi_mini(x + w, s->cx1), y1 = ngi_mini(y + h, s->cy1), i, j;
    if (x1 <= x0 || y1 <= y0 || !c.a) return;
    for (j = y0; j < y1; j++) {
        unsigned int *row = s->px + (size_t)j * (size_t)s->w;
        if (c.a == 255) { unsigned int v = 0xFF000000u | ((unsigned)c.r << 16) | ((unsigned)c.g << 8) | c.b; for (i = x0; i < x1; i++) row[i] = v; }
        else for (i = x0; i < x1; i++) ngis_blend(&row[i], c.r, c.g, c.b, c.a);
    }
}
static void ngis_gradient(ngi_surf *s, int x, int y, int w, int h, ng_color a, ng_color b) {
    int j;
    for (j = 0; j < h; j++) ngis_fill(s, x, y + j, w, 1, ng_color_mix(a, b, h > 1 ? (float)j / (float)(h - 1) : 0.f));
}
static void ngis_line(ngi_surf *s, int x0, int y0, int x1, int y1, ng_color c) {
    int dx = abs(x1 - x0), dy = -abs(y1 - y0), sx = x0 < x1 ? 1 : -1, sy = y0 < y1 ? 1 : -1, err = dx + dy;
    for (;;) {
        if (x0 >= s->cx0 && x0 < s->cx1 && y0 >= s->cy0 && y0 < s->cy1)
            ngis_blend(&s->px[(size_t)y0 * (size_t)s->w + (size_t)x0], c.r, c.g, c.b, c.a);
        if (x0 == x1 && y0 == y1) break;
        { int e2 = 2 * err; if (e2 >= dy) { err += dy; x0 += sx; } if (e2 <= dx) { err += dx; y0 += sy; } }
    }
}
static void ngis_text(ngi_surf *s, int x, int y, const char *str, int len, ng_color c, int font) {
    int i = 0, asc = ngi_font_ascent(font);
    while (i < len) {
        unsigned int cp; const ngi_glyph *g;
        i += ngi_utf8_decode(str + i, len - i, &cp);
        g = ngi_font_glyph(font, cp);
        if (g->w) {
            int gx = x + g->xo, gy = y + asc + g->yo, px, py;
            for (py = 0; py < g->h; py++) {
                int sy = gy + py;
                if (sy < s->cy0 || sy >= s->cy1) continue;
                for (px = 0; px < g->w; px++) {
                    int sx = gx + px, al;
                    if (sx < s->cx0 || sx >= s->cx1) continue;
                    al = ngi_glyph_alpha(g, py * g->w + px);
                    if (al) ngis_blend(&s->px[(size_t)sy * (size_t)s->w + (size_t)sx], c.r, c.g, c.b, (al * 17 * c.a) / 255);
                }
            }
        }
        x += g->adv;
    }
}
static void ngis_tex(ngi_surf *s, const ngi_softtex *t, int x, int y, int w, int h, ng_color tint) {
    int i, j;
    if (!t || !t->rgba || w <= 0 || h <= 0) return;
    for (j = 0; j < h; j++) {
        int sy = y + j, ty = j * t->h / h;
        if (sy < s->cy0 || sy >= s->cy1) continue;
        for (i = 0; i < w; i++) {
            int sx = x + i, tx = i * t->w / w;
            const unsigned char *p;
            if (sx < s->cx0 || sx >= s->cx1) continue;
            p = t->rgba + ((size_t)ty * (size_t)t->w + (size_t)tx) * 4;
            ngis_blend(&s->px[(size_t)sy * (size_t)s->w + (size_t)sx], p[0] * tint.r / 255, p[1] * tint.g / 255, p[2] * tint.b / 255, p[3] * tint.a / 255);
        }
    }
}

/* time source */
static double ngi_now(void) {
#if (defined(__STDC_VERSION__) && __STDC_VERSION__ >= 201112L) || defined(_MSC_VER)
    struct timespec ts;
    timespec_get(&ts, TIME_UTC);
    return (double)ts.tv_sec + (double)ts.tv_nsec * 1e-9;
#else
    return (double)clock() / (double)CLOCKS_PER_SEC;
#endif
}

/* names used to recognise built-in platforms */
static const char ngi_name_soft[]  = "nanoGUI software renderer";
static const char ngi_name_gl1[]   = "nanoGUI OpenGL 1.1 (GLFW)";
static const char ngi_name_win32[] = "nanoGUI Win32 (GDI)";
static int ngi_is_builtin_platform(ng_platform *p) {
    return p->name == ngi_name_soft || p->name == ngi_name_gl1 || p->name == ngi_name_win32;
}
NGAPI void ng_platform_free(ng_platform *p) {
    if (!p) return;
    if (p->user) NG_FREE(p->user);
    NG_FREE(p);
}

/* ------------------------------------------------------------------------ */
/*  PNG / BMP writers (no zlib needed: stored deflate blocks)                */
/* ------------------------------------------------------------------------ */

static unsigned int ngi_crc_table[256];
static void ngi_crc_init(void) {
    unsigned int n, k, c;
    if (ngi_crc_table[1]) return;
    for (n = 0; n < 256; n++) { c = n; for (k = 0; k < 8; k++) c = (c & 1) ? 0xEDB88320u ^ (c >> 1) : c >> 1; ngi_crc_table[n] = c; }
}
static unsigned int ngi_crc_update(unsigned int crc, const unsigned char *buf, size_t len) {
    size_t i;
    for (i = 0; i < len; i++) crc = ngi_crc_table[(crc ^ buf[i]) & 255] ^ (crc >> 8);
    return crc;
}
static void ngi_put_be32(unsigned char *p, unsigned int v) { p[0] = (unsigned char)(v >> 24); p[1] = (unsigned char)(v >> 16); p[2] = (unsigned char)(v >> 8); p[3] = (unsigned char)v; }
static void ngi_png_chunk(FILE *f, const char *type, const unsigned char *data, unsigned int len) {
    unsigned char hdr[8]; unsigned int crc;
    ngi_put_be32(hdr, len); memcpy(hdr + 4, type, 4);
    fwrite(hdr, 1, 8, f);
    if (len) fwrite(data, 1, len, f);
    crc = ngi_crc_update(0xFFFFFFFFu, (const unsigned char *)type, 4);
    if (len) crc = ngi_crc_update(crc, data, len);
    ngi_put_be32(hdr, crc ^ 0xFFFFFFFFu);
    fwrite(hdr, 1, 4, f);
}
static int ngi_write_png(const char *path, const unsigned int *px, int w, int h) {
    FILE *f = fopen(path, "wb");
    unsigned char sig[8] = { 137, 80, 78, 71, 13, 10, 26, 10 }, ihdr[13], *raw, *z;
    size_t rowlen = (size_t)w * 3 + 1, rawlen = rowlen * (size_t)h, nblocks, zlen, pos = 0, rp = 0;
    unsigned int a = 1, b = 0;
    int x, y;
    if (!f) return 1;
    raw = (unsigned char *)NG_MALLOC(rawlen);
    for (y = 0; y < h; y++) {
        raw[(size_t)y * rowlen] = 0;
        for (x = 0; x < w; x++) {
            unsigned int p = px[(size_t)y * (size_t)w + (size_t)x]; size_t o = (size_t)y * rowlen + 1 + (size_t)x * 3;
            raw[o] = (unsigned char)(p >> 16); raw[o + 1] = (unsigned char)(p >> 8); raw[o + 2] = (unsigned char)p;
        }
    }
    for (rp = 0; rp < rawlen; rp++) { a = (a + raw[rp]) % 65521u; b = (b + a) % 65521u; }
    nblocks = (rawlen + 65534) / 65535; if (!nblocks) nblocks = 1;
    zlen = 2 + rawlen + nblocks * 5 + 4;
    z = (unsigned char *)NG_MALLOC(zlen);
    z[pos++] = 0x78; z[pos++] = 0x01;
    for (rp = 0; rp < rawlen || (rawlen == 0 && rp == 0);) {
        size_t n = rawlen - rp > 65535 ? 65535 : rawlen - rp;
        z[pos++] = (rp + n >= rawlen) ? 1 : 0;
        z[pos++] = (unsigned char)(n & 255); z[pos++] = (unsigned char)(n >> 8);
        z[pos++] = (unsigned char)(~n & 255); z[pos++] = (unsigned char)((~n >> 8) & 255);
        memcpy(z + pos, raw + rp, n); pos += n; rp += n;
        if (rawlen == 0) break;
    }
    ngi_put_be32(z + pos, (b << 16) | a); pos += 4;
    ngi_crc_init();
    ngi_put_be32(ihdr, (unsigned)w); ngi_put_be32(ihdr + 4, (unsigned)h);
    ihdr[8] = 8; ihdr[9] = 2; ihdr[10] = 0; ihdr[11] = 0; ihdr[12] = 0;
    fwrite(sig, 1, 8, f);
    ngi_png_chunk(f, "IHDR", ihdr, 13);
    ngi_png_chunk(f, "IDAT", z, (unsigned int)pos);
    ngi_png_chunk(f, "IEND", NULL, 0);
    NG_FREE(raw); NG_FREE(z);
    fclose(f);
    return 0;
}
static int ngi_write_bmp(const char *path, const unsigned int *px, int w, int h) {
    FILE *f = fopen(path, "wb");
    int x, y, pad = (4 - (w * 3) % 4) % 4;
    unsigned int size = 54u + (unsigned)((w * 3 + pad) * h);
    unsigned char hdr[54];
    if (!f) return 1;
    memset(hdr, 0, sizeof hdr);
    hdr[0] = 'B'; hdr[1] = 'M';
    hdr[2] = (unsigned char)size; hdr[3] = (unsigned char)(size >> 8); hdr[4] = (unsigned char)(size >> 16); hdr[5] = (unsigned char)(size >> 24);
    hdr[10] = 54; hdr[14] = 40;
    hdr[18] = (unsigned char)w; hdr[19] = (unsigned char)(w >> 8); hdr[20] = (unsigned char)(w >> 16);
    hdr[22] = (unsigned char)h; hdr[23] = (unsigned char)(h >> 8); hdr[24] = (unsigned char)(h >> 16);
    hdr[26] = 1; hdr[28] = 24;
    fwrite(hdr, 1, 54, f);
    for (y = h - 1; y >= 0; y--) {
        for (x = 0; x < w; x++) { unsigned int p = px[(size_t)y * (size_t)w + (size_t)x]; unsigned char c[3]; c[0] = (unsigned char)p; c[1] = (unsigned char)(p >> 8); c[2] = (unsigned char)(p >> 16); fwrite(c, 1, 3, f); }
        for (x = 0; x < pad; x++) fputc(0, f);
    }
    fclose(f);
    return 0;
}

/* ------------------------------------------------------------------------ */
/*  SOFT back end (headless)                                                 */
/* ------------------------------------------------------------------------ */

#ifndef NANOGUI_NO_SOFT
typedef struct {
    ngi_surf s; unsigned int *buf;
    ngi_softtex *tex; int ntex, ctex;
    char *clip;
} ngi_softp;

static int ngis_init(ng_platform *p, const char *title, int w, int h) {
    ngi_softp *sp = (ngi_softp *)p->user; (void)title;
    sp->buf = (unsigned int *)NG_MALLOC((size_t)w * (size_t)h * 4);
    if (!sp->buf) return 0;
    memset(sp->buf, 0, (size_t)w * (size_t)h * 4);
    sp->s.px = sp->buf; sp->s.w = w; sp->s.h = h; ngis_clear_clip(&sp->s);
    return 1;
}
static void ngis_shutdown(ng_platform *p) {
    ngi_softp *sp = (ngi_softp *)p->user; int i;
    for (i = 0; i < sp->ntex; i++) if (sp->tex[i].rgba) NG_FREE(sp->tex[i].rgba);
    if (sp->tex) NG_FREE(sp->tex);
    if (sp->buf) NG_FREE(sp->buf);
    if (sp->clip) NG_FREE(sp->clip);
    sp->tex = NULL; sp->buf = NULL; sp->clip = NULL; sp->ntex = sp->ctex = 0;
}
static void ngis_poll(ng_platform *p, ng_app *a, int wait_ms) { (void)p; (void)a; (void)wait_ms; }
static void ngis_get_size(ng_platform *p, int *w, int *h) { ngi_softp *sp = (ngi_softp *)p->user; *w = sp->s.w; *h = sp->s.h; }
static void ngis_set_title(ng_platform *p, const char *t) { (void)p; (void)t; }
static void ngis_begin(ng_platform *p, int w, int h, ng_color clear) {
    ngi_softp *sp = (ngi_softp *)p->user; (void)w; (void)h;
    ngis_clear_clip(&sp->s);
    clear.a = 255;
    ngis_fill(&sp->s, 0, 0, sp->s.w, sp->s.h, clear);
}
static void ngis_end(ng_platform *p) { (void)p; }
static void ngis_pset_clip(ng_platform *p, int x, int y, int w, int h) { ngis_set_clip(&((ngi_softp *)p->user)->s, x, y, w, h); }
static void ngis_pclear_clip(ng_platform *p) { ngis_clear_clip(&((ngi_softp *)p->user)->s); }
static void ngis_pfill(ng_platform *p, int x, int y, int w, int h, ng_color c) { ngis_fill(&((ngi_softp *)p->user)->s, x, y, w, h, c); }
static void ngis_pgrad(ng_platform *p, int x, int y, int w, int h, ng_color a, ng_color b) { ngis_gradient(&((ngi_softp *)p->user)->s, x, y, w, h, a, b); }
static void ngis_pline(ng_platform *p, int x0, int y0, int x1, int y1, ng_color c) { ngis_line(&((ngi_softp *)p->user)->s, x0, y0, x1, y1, c); }
static void ngis_ptext(ng_platform *p, int x, int y, const char *s, int len, ng_color c, int font) { ngis_text(&((ngi_softp *)p->user)->s, x, y, s, len, c, font); }
static void ngis_ptext_size(ng_platform *p, const char *s, int len, int font, int *w, int *h) { (void)p; *w = ngi_font_text_width(font, s, len); *h = ngi_font_height(font); }
static int ngis_ptex_create(ng_platform *p, const unsigned char *rgba, int w, int h) {
    ngi_softp *sp = (ngi_softp *)p->user; ngi_softtex *t; int i;
    for (i = 0; i < sp->ntex; i++) if (!sp->tex[i].rgba) break;
    if (i == sp->ntex) { NGI_GROW(sp->tex, sp->ntex, sp->ctex, ngi_softtex); sp->ntex++; }
    t = &sp->tex[i];
    t->w = w; t->h = h; t->rgba = (unsigned char *)NG_MALLOC((size_t)w * (size_t)h * 4);
    memcpy(t->rgba, rgba, (size_t)w * (size_t)h * 4);
    return i + 1;
}
static void ngis_ptex_destroy(ng_platform *p, int id) {
    ngi_softp *sp = (ngi_softp *)p->user;
    if (id < 1 || id > sp->ntex) return;
    NG_FREE(sp->tex[id - 1].rgba); sp->tex[id - 1].rgba = NULL;
}
static void ngis_ptex_draw(ng_platform *p, int id, int x, int y, int w, int h, ng_color tint) {
    ngi_softp *sp = (ngi_softp *)p->user;
    if (id < 1 || id > sp->ntex) return;
    ngis_tex(&sp->s, &sp->tex[id - 1], x, y, w, h, tint);
}
static double ngis_ptime(ng_platform *p) { (void)p; return ngi_now(); }
static void ngis_pclip_set(ng_platform *p, const char *t) { ngi_softp *sp = (ngi_softp *)p->user; ngi_set_str(&sp->clip, t); }
static const char *ngis_pclip_get(ng_platform *p) { ngi_softp *sp = (ngi_softp *)p->user; return sp->clip ? sp->clip : ""; }

NGAPI ng_platform *ng_platform_soft(void) {
    ng_platform *p = (ng_platform *)NG_MALLOC(sizeof(ng_platform));
    if (!p) return NULL;
    memset(p, 0, sizeof(*p));
    p->name = ngi_name_soft;
    p->user = NG_MALLOC(sizeof(ngi_softp)); memset(p->user, 0, sizeof(ngi_softp));
    p->caps = NG_CAP_TEXTURES | NG_CAP_CLIPBOARD;
    p->init = ngis_init; p->shutdown = ngis_shutdown; p->poll = ngis_poll; p->get_size = ngis_get_size; p->set_title = ngis_set_title;
    p->begin_frame = ngis_begin; p->end_frame = ngis_end; p->set_clip = ngis_pset_clip; p->clear_clip = ngis_pclear_clip;
    p->fill_rect = ngis_pfill; p->gradient_rect = ngis_pgrad; p->line = ngis_pline; p->text = ngis_ptext; p->text_size = ngis_ptext_size;
    p->texture_create = ngis_ptex_create; p->texture_destroy = ngis_ptex_destroy; p->texture_draw = ngis_ptex_draw;
    p->time = ngis_ptime; p->clipboard_set = ngis_pclip_set; p->clipboard_get = ngis_pclip_get;
    return p;
}
static ngi_softp *ngi_soft_of(ng_app *a) { return a->plat->name == ngi_name_soft ? (ngi_softp *)a->plat->user : NULL; }
NGAPI const unsigned int *ng_soft_pixels(ng_app *a, int *w, int *h) {
    ngi_softp *sp = ngi_soft_of(a);
    if (!sp) return NULL;
    if (w) { *w = sp->s.w; } if (h) *h = sp->s.h;
    return sp->s.px;
}
NGAPI int ng_soft_save_png(ng_app *a, const char *path) { ngi_softp *sp = ngi_soft_of(a); return sp ? ngi_write_png(path, sp->s.px, sp->s.w, sp->s.h) : 1; }
NGAPI int ng_soft_save_bmp(ng_app *a, const char *path) { ngi_softp *sp = ngi_soft_of(a); return sp ? ngi_write_bmp(path, sp->s.px, sp->s.w, sp->s.h) : 1; }
NGAPI void ng_soft_resize(ng_app *a, int w, int h) {
    ngi_softp *sp = ngi_soft_of(a); ng_event ev;
    if (!sp) return;
    NG_FREE(sp->buf);
    sp->buf = (unsigned int *)NG_MALLOC((size_t)w * (size_t)h * 4);
    sp->s.px = sp->buf; sp->s.w = w; sp->s.h = h; ngis_clear_clip(&sp->s);
    memset(&ev, 0, sizeof ev); ev.type = NG_EV_RESIZE; ev.w = w; ev.h = h;
    ng_push_event(a, &ev);
}
#else
NGAPI ng_platform *ng_platform_soft(void) { return NULL; }
NGAPI const unsigned int *ng_soft_pixels(ng_app *a, int *w, int *h) { (void)a; (void)w; (void)h; return NULL; }
NGAPI int ng_soft_save_png(ng_app *a, const char *path) { (void)a; (void)path; return 1; }
NGAPI int ng_soft_save_bmp(ng_app *a, const char *path) { (void)a; (void)path; return 1; }
NGAPI void ng_soft_resize(ng_app *a, int w, int h) { (void)a; (void)w; (void)h; }
#endif

/* ######################################################################## */
/*  OpenGL 1.1 back end (window + input through GLFW)                        */
/*  Only fixed function calls are used: glBegin/glEnd, glOrtho, textures.    */
/* ######################################################################## */

#ifdef NANOGUI_BACKEND_GL1

#ifdef __APPLE__
#define GL_SILENCE_DEPRECATION
#endif
#include <GLFW/glfw3.h>

#define NGG_ATLAS 256

typedef struct { GLuint id; int w, h, pw, ph; } ngg_tex;
typedef struct {
    GLFWwindow *win;
    ng_app *app;
    int winw, winh, fbw, fbh;
    GLuint font_tex;
    float uv[4][95][4];
    ngg_tex *tex; int ntex, ctex;
    int clip[4], clipping;
    GLFWcursor *cursors[6];
    double mx, my;
    int mods, closed;
    char *clip_text;
} ngi_gl1;

static ngi_gl1 *ngg_of(ng_platform *p) { return (ngi_gl1 *)p->user; }

static int ngg_next_pow2(int v) { int p = 1; while (p < v) p <<= 1; return p; }

static void ngg_build_font_atlas(ngi_gl1 *g) {
    unsigned char *atlas = (unsigned char *)NG_MALLOC(NGG_ATLAS * NGG_ATLAS);
    int f, c, x = 1, y = 1, rowh = 0;
    memset(atlas, 0, NGG_ATLAS * NGG_ATLAS);
    for (f = 0; f < 4; f++) for (c = 0; c < 95; c++) {
        const ngi_glyph *gl = &ngi_fonts[f].g[c];
        int gx, gy;
        if (!gl->w) { g->uv[f][c][0] = g->uv[f][c][1] = g->uv[f][c][2] = g->uv[f][c][3] = 0.f; continue; }
        if (x + gl->w + 1 > NGG_ATLAS) { x = 1; y += rowh + 1; rowh = 0; }
        if (y + gl->h + 1 > NGG_ATLAS) { NG_ASSERT(!"nanoGUI: font atlas overflow"); break; }
        for (gy = 0; gy < gl->h; gy++) for (gx = 0; gx < gl->w; gx++)
            atlas[(y + gy) * NGG_ATLAS + x + gx] = (unsigned char)(ngi_glyph_alpha(gl, gy * gl->w + gx) * 17);
        g->uv[f][c][0] = (float)x / NGG_ATLAS; g->uv[f][c][1] = (float)y / NGG_ATLAS;
        g->uv[f][c][2] = (float)(x + gl->w) / NGG_ATLAS; g->uv[f][c][3] = (float)(y + gl->h) / NGG_ATLAS;
        x += gl->w + 1; if (gl->h > rowh) rowh = gl->h;
    }
    glGenTextures(1, &g->font_tex);
    glBindTexture(GL_TEXTURE_2D, g->font_tex);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_ALPHA, NGG_ATLAS, NGG_ATLAS, 0, GL_ALPHA, GL_UNSIGNED_BYTE, atlas);
    NG_FREE(atlas);
}

/* ---- input translation ------------------------------------------------- */
static int ngg_map_key(int k) {
    if (k >= 32 && k <= 96) return k;
    switch (k) {
        case GLFW_KEY_ENTER: case GLFW_KEY_KP_ENTER: return NG_KEY_ENTER;
        case GLFW_KEY_ESCAPE: return NG_KEY_ESCAPE;
        case GLFW_KEY_TAB: return NG_KEY_TAB;
        case GLFW_KEY_BACKSPACE: return NG_KEY_BACKSPACE;
        case GLFW_KEY_DELETE: return NG_KEY_DELETE;
        case GLFW_KEY_INSERT: return NG_KEY_INSERT;
        case GLFW_KEY_LEFT: return NG_KEY_LEFT;
        case GLFW_KEY_RIGHT: return NG_KEY_RIGHT;
        case GLFW_KEY_UP: return NG_KEY_UP;
        case GLFW_KEY_DOWN: return NG_KEY_DOWN;
        case GLFW_KEY_HOME: return NG_KEY_HOME;
        case GLFW_KEY_END: return NG_KEY_END;
        case GLFW_KEY_PAGE_UP: return NG_KEY_PAGEUP;
        case GLFW_KEY_PAGE_DOWN: return NG_KEY_PAGEDOWN;
        default: break;
    }
    if (k >= GLFW_KEY_F1 && k <= GLFW_KEY_F12) return NG_KEY_F1 + (k - GLFW_KEY_F1);
    return 0;
}
static void ngg_push(ngi_gl1 *g, ng_event *ev) { if (g->app) ng_push_event(g->app, ev); }

static void ngg_cb_cursor(GLFWwindow *w, double x, double y) {
    ngi_gl1 *g = (ngi_gl1 *)glfwGetWindowUserPointer(w); ng_event ev;
    memset(&ev, 0, sizeof ev); g->mx = x; g->my = y;
    ev.type = NG_EV_MOUSE_MOVE; ev.x = (int)x; ev.y = (int)y; ev.mods = g->mods;
    ngg_push(g, &ev);
}
static void ngg_cb_button(GLFWwindow *w, int button, int action, int mods) {
    ngi_gl1 *g = (ngi_gl1 *)glfwGetWindowUserPointer(w); ng_event ev;
    memset(&ev, 0, sizeof ev);
    ev.type = action == GLFW_PRESS ? NG_EV_MOUSE_DOWN : NG_EV_MOUSE_UP;
    ev.x = (int)g->mx; ev.y = (int)g->my; ev.mods = mods & 7;
    ev.button = button == GLFW_MOUSE_BUTTON_RIGHT ? NG_MOUSE_RIGHT : (button == GLFW_MOUSE_BUTTON_MIDDLE ? NG_MOUSE_MIDDLE : NG_MOUSE_LEFT);
    ngg_push(g, &ev);
}
static void ngg_cb_scroll(GLFWwindow *w, double xo, double yo) {
    ngi_gl1 *g = (ngi_gl1 *)glfwGetWindowUserPointer(w); ng_event ev;
    memset(&ev, 0, sizeof ev); (void)xo;
    ev.type = NG_EV_WHEEL; ev.x = (int)g->mx; ev.y = (int)g->my; ev.mods = g->mods;
    ev.dy = yo > 0 ? (int)ceil(yo) : (int)floor(yo);
    if (ev.dy) ngg_push(g, &ev);
}
static void ngg_cb_key(GLFWwindow *w, int key, int sc, int action, int mods) {
    ngi_gl1 *g = (ngi_gl1 *)glfwGetWindowUserPointer(w); ng_event ev; int k = ngg_map_key(key);
    (void)sc;
    g->mods = mods & 7;
    if (!k) return;
    memset(&ev, 0, sizeof ev);
    ev.type = action == GLFW_RELEASE ? NG_EV_KEY_UP : NG_EV_KEY_DOWN; ev.key = k; ev.mods = mods & 7;
    ngg_push(g, &ev);
}
static void ngg_cb_char(GLFWwindow *w, unsigned int cp) {
    ngi_gl1 *g = (ngi_gl1 *)glfwGetWindowUserPointer(w); ng_event ev;
    memset(&ev, 0, sizeof ev); ev.type = NG_EV_CHAR; ev.ch = cp; ev.mods = g->mods;
    ngg_push(g, &ev);
}
static void ngg_cb_size(GLFWwindow *w, int ww, int hh) {
    ngi_gl1 *g = (ngi_gl1 *)glfwGetWindowUserPointer(w); ng_event ev;
    memset(&ev, 0, sizeof ev); ev.type = NG_EV_RESIZE; ev.w = ww; ev.h = hh;
    g->winw = ww; g->winh = hh;
    ngg_push(g, &ev);
    if (g->app) ng_render(g->app);
}
static void ngg_cb_refresh(GLFWwindow *w) {
    ngi_gl1 *g = (ngi_gl1 *)glfwGetWindowUserPointer(w);
    if (g->app) ng_invalidate(g->app);
}

/* ---- platform vtable ---------------------------------------------------- */
static int ngg_init(ng_platform *p, const char *title, int w, int h) {
    ngi_gl1 *g = ngg_of(p);
    if (!glfwInit()) return 0;
    glfwWindowHint(GLFW_DEPTH_BITS, 24);
    glfwWindowHint(GLFW_SAMPLES, 0);
    g->win = glfwCreateWindow(w, h, title, NULL, NULL);
    if (!g->win) { glfwTerminate(); return 0; }
    glfwMakeContextCurrent(g->win);
    glfwSwapInterval(1);
    glfwSetWindowUserPointer(g->win, g);
    glfwSetCursorPosCallback(g->win, ngg_cb_cursor);
    glfwSetMouseButtonCallback(g->win, ngg_cb_button);
    glfwSetScrollCallback(g->win, ngg_cb_scroll);
    glfwSetKeyCallback(g->win, ngg_cb_key);
    glfwSetCharCallback(g->win, ngg_cb_char);
    glfwSetWindowSizeCallback(g->win, ngg_cb_size);
    glfwSetWindowRefreshCallback(g->win, ngg_cb_refresh);
    glfwGetWindowSize(g->win, &g->winw, &g->winh);
    glfwGetFramebufferSize(g->win, &g->fbw, &g->fbh);
    ngg_build_font_atlas(g);
    return 1;
}
static void ngg_shutdown(ng_platform *p) {
    ngi_gl1 *g = ngg_of(p); int i;
    for (i = 0; i < g->ntex; i++) if (g->tex[i].id) glDeleteTextures(1, &g->tex[i].id);
    if (g->tex) NG_FREE(g->tex);
    if (g->font_tex) glDeleteTextures(1, &g->font_tex);
    for (i = 0; i < 6; i++) if (g->cursors[i]) glfwDestroyCursor(g->cursors[i]);
    if (g->clip_text) NG_FREE(g->clip_text);
    g->tex = NULL; g->clip_text = NULL;
    if (g->win) glfwDestroyWindow(g->win);
    glfwTerminate();
    g->win = NULL;
}
static void ngg_poll(ng_platform *p, ng_app *app, int wait_ms) {
    ngi_gl1 *g = ngg_of(p);
    g->app = app;
    if (wait_ms > 0) glfwWaitEventsTimeout((double)wait_ms / 1000.0); else glfwPollEvents();
    if (glfwWindowShouldClose(g->win) && !g->closed) {
        ng_event ev; memset(&ev, 0, sizeof ev); ev.type = NG_EV_CLOSE; g->closed = 1; ng_push_event(app, &ev);
    }
}
static void ngg_get_size(ng_platform *p, int *w, int *h) { ngi_gl1 *g = ngg_of(p); *w = g->winw; *h = g->winh; }
static void ngg_set_title(ng_platform *p, const char *t) { glfwSetWindowTitle(ngg_of(p)->win, t); }

static void ngg_color(ng_color c) { glColor4ub(c.r, c.g, c.b, c.a); }
static void ngg_begin(ng_platform *p, int w, int h, ng_color clear) {
    ngi_gl1 *g = ngg_of(p);
    glfwGetFramebufferSize(g->win, &g->fbw, &g->fbh);
    glViewport(0, 0, g->fbw, g->fbh);
    glDisable(GL_DEPTH_TEST); glDisable(GL_CULL_FACE); glDisable(GL_LIGHTING); glDisable(GL_TEXTURE_2D);
    glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glMatrixMode(GL_PROJECTION); glLoadIdentity(); glOrtho(0, w, h, 0, -1, 1);
    glMatrixMode(GL_MODELVIEW); glLoadIdentity();
    glDisable(GL_SCISSOR_TEST); g->clipping = 0;
    glClearColor(clear.r / 255.f, clear.g / 255.f, clear.b / 255.f, 1.f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
}
static void ngg_end(ng_platform *p) { glDisable(GL_SCISSOR_TEST); glfwSwapBuffers(ngg_of(p)->win); }
static void ngg_scissor(ngi_gl1 *g, int x, int y, int w, int h) {
    float sx = g->winw > 0 ? (float)g->fbw / (float)g->winw : 1.f, sy = g->winh > 0 ? (float)g->fbh / (float)g->winh : 1.f;
    glEnable(GL_SCISSOR_TEST);
    glScissor((int)(x * sx), (int)((float)g->fbh - (float)(y + h) * sy), (int)(w * sx + .5f), (int)(h * sy + .5f));
}
static void ngg_set_clip(ng_platform *p, int x, int y, int w, int h) {
    ngi_gl1 *g = ngg_of(p);
    g->clip[0] = x; g->clip[1] = y; g->clip[2] = w; g->clip[3] = h; g->clipping = 1;
    ngg_scissor(g, x, y, w, h);
}
static void ngg_clear_clip(ng_platform *p) { ngi_gl1 *g = ngg_of(p); g->clipping = 0; glDisable(GL_SCISSOR_TEST); }
static void ngg_fill_rect(ng_platform *p, int x, int y, int w, int h, ng_color c) {
    (void)p;
    ngg_color(c);
    glBegin(GL_QUADS);
    glVertex2i(x, y); glVertex2i(x + w, y); glVertex2i(x + w, y + h); glVertex2i(x, y + h);
    glEnd();
}
static void ngg_gradient(ng_platform *p, int x, int y, int w, int h, ng_color a, ng_color b) {
    (void)p;
    glBegin(GL_QUADS);
    ngg_color(a); glVertex2i(x, y); glVertex2i(x + w, y);
    ngg_color(b); glVertex2i(x + w, y + h); glVertex2i(x, y + h);
    glEnd();
}
static void ngg_line(ng_platform *p, int x0, int y0, int x1, int y1, ng_color c) {
    (void)p;
    ngg_color(c);
    glBegin(GL_LINES);
    glVertex2f((float)x0 + .5f, (float)y0 + .5f); glVertex2f((float)x1 + .5f, (float)y1 + .5f);
    glEnd();
    glBegin(GL_POINTS); glVertex2f((float)x1 + .5f, (float)y1 + .5f); glEnd();
}
static void ngg_text(ng_platform *p, int x, int y, const char *s, int len, ng_color c, int font) {
    ngi_gl1 *g = ngg_of(p); int i = 0, asc = ngi_font_ascent(font), f = ngi_clampi(font, 0, 3);
    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, g->font_tex);
    ngg_color(c);
    glBegin(GL_QUADS);
    while (i < len) {
        unsigned int cp; const ngi_glyph *gl; int idx;
        i += ngi_utf8_decode(s + i, len - i, &cp);
        gl = ngi_font_glyph(font, cp);
        idx = (int)(gl - ngi_fonts[f].g);
        if (gl->w) {
            float *uv = g->uv[f][idx]; int gx = x + gl->xo, gy = y + asc + gl->yo;
            glTexCoord2f(uv[0], uv[1]); glVertex2i(gx, gy);
            glTexCoord2f(uv[2], uv[1]); glVertex2i(gx + gl->w, gy);
            glTexCoord2f(uv[2], uv[3]); glVertex2i(gx + gl->w, gy + gl->h);
            glTexCoord2f(uv[0], uv[3]); glVertex2i(gx, gy + gl->h);
        }
        x += gl->adv;
    }
    glEnd();
    glDisable(GL_TEXTURE_2D);
}
static void ngg_text_size(ng_platform *p, const char *s, int len, int font, int *w, int *h) { (void)p; *w = ngi_font_text_width(font, s, len); *h = ngi_font_height(font); }

static int ngg_tex_create(ng_platform *p, const unsigned char *rgba, int w, int h) {
    ngi_gl1 *g = ngg_of(p); ngg_tex *t; int i;
    for (i = 0; i < g->ntex; i++) if (!g->tex[i].id) break;
    if (i == g->ntex) { NGI_GROW(g->tex, g->ntex, g->ctex, ngg_tex); g->ntex++; }
    t = &g->tex[i];
    t->w = w; t->h = h; t->pw = ngg_next_pow2(w); t->ph = ngg_next_pow2(h);   /* GL 1.1: power of two only */
    glGenTextures(1, &t->id);
    glBindTexture(GL_TEXTURE_2D, t->id);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, t->pw, t->ph, 0, GL_RGBA, GL_UNSIGNED_BYTE, NULL);
    glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, w, h, GL_RGBA, GL_UNSIGNED_BYTE, rgba);
    return i + 1;
}
static void ngg_tex_destroy(ng_platform *p, int id) {
    ngi_gl1 *g = ngg_of(p);
    if (id < 1 || id > g->ntex || !g->tex[id - 1].id) return;
    glDeleteTextures(1, &g->tex[id - 1].id); g->tex[id - 1].id = 0;
}
static void ngg_tex_draw(ng_platform *p, int id, int x, int y, int w, int h, ng_color tint) {
    ngi_gl1 *g = ngg_of(p); ngg_tex *t; float u, v;
    if (id < 1 || id > g->ntex || !g->tex[id - 1].id) return;
    t = &g->tex[id - 1]; u = (float)t->w / (float)t->pw; v = (float)t->h / (float)t->ph;
    glEnable(GL_TEXTURE_2D); glBindTexture(GL_TEXTURE_2D, t->id);
    ngg_color(tint);
    glBegin(GL_QUADS);
    glTexCoord2f(0, 0); glVertex2i(x, y); glTexCoord2f(u, 0); glVertex2i(x + w, y);
    glTexCoord2f(u, v); glVertex2i(x + w, y + h); glTexCoord2f(0, v); glVertex2i(x, y + h);
    glEnd();
    glDisable(GL_TEXTURE_2D);
}

/* GLView: give the user a clean fixed-function state inside the rectangle */
static void ngg_gl_begin(ng_platform *p, int x, int y, int w, int h) {
    ngi_gl1 *g = ngg_of(p);
    float sx = g->winw > 0 ? (float)g->fbw / (float)g->winw : 1.f, sy = g->winh > 0 ? (float)g->fbh / (float)g->winh : 1.f;
    int cx0 = x, cy0 = y, cx1 = x + w, cy1 = y + h;
    glPushAttrib(GL_ALL_ATTRIB_BITS);
    glPushClientAttrib(GL_CLIENT_ALL_ATTRIB_BITS);
    glMatrixMode(GL_PROJECTION); glPushMatrix(); glLoadIdentity();
    glMatrixMode(GL_MODELVIEW); glPushMatrix(); glLoadIdentity();
    if (g->clipping) {
        cx0 = ngi_maxi(cx0, g->clip[0]); cy0 = ngi_maxi(cy0, g->clip[1]);
        cx1 = ngi_mini(cx1, g->clip[0] + g->clip[2]); cy1 = ngi_mini(cy1, g->clip[1] + g->clip[3]);
    }
    glViewport((int)(x * sx), (int)((float)g->fbh - (float)(y + h) * sy), (int)(w * sx), (int)(h * sy));
    ngg_scissor(g, cx0, cy0, ngi_maxi(0, cx1 - cx0), ngi_maxi(0, cy1 - cy0));
    glClear(GL_DEPTH_BUFFER_BIT);
    glDisable(GL_BLEND); glDisable(GL_TEXTURE_2D); glDisable(GL_CULL_FACE);
    glEnable(GL_DEPTH_TEST); glDepthFunc(GL_LEQUAL);
}
static void ngg_gl_end(ng_platform *p) {
    (void)p;
    glMatrixMode(GL_MODELVIEW); glPopMatrix();
    glMatrixMode(GL_PROJECTION); glPopMatrix();
    glPopClientAttrib();
    glPopAttrib();
}

static double ngg_time(ng_platform *p) { (void)p; return glfwGetTime(); }
static void ngg_set_cursor(ng_platform *p, int cur) {
    ngi_gl1 *g = ngg_of(p);
    static const int shapes[6] = { GLFW_ARROW_CURSOR, GLFW_IBEAM_CURSOR,
#ifdef GLFW_POINTING_HAND_CURSOR
        GLFW_POINTING_HAND_CURSOR,
#else
        GLFW_HAND_CURSOR,
#endif
        GLFW_HRESIZE_CURSOR, GLFW_VRESIZE_CURSOR, GLFW_CROSSHAIR_CURSOR };
    cur = ngi_clampi(cur, 0, 5);
    if (!g->cursors[cur]) g->cursors[cur] = glfwCreateStandardCursor(shapes[cur]);
    glfwSetCursor(g->win, g->cursors[cur]);
}
static const char *ngg_clip_get(ng_platform *p) { const char *s = glfwGetClipboardString(ngg_of(p)->win); return s ? s : ""; }
static void ngg_clip_set(ng_platform *p, const char *t) { glfwSetClipboardString(ngg_of(p)->win, t); }

NGAPI ng_platform *ng_platform_gl1(void) {
    ng_platform *p = (ng_platform *)NG_MALLOC(sizeof(ng_platform));
    if (!p) return NULL;
    memset(p, 0, sizeof(*p));
    p->name = ngi_name_gl1;
    p->user = NG_MALLOC(sizeof(ngi_gl1)); memset(p->user, 0, sizeof(ngi_gl1));
    p->caps = NG_CAP_GL | NG_CAP_TEXTURES | NG_CAP_CLIPBOARD | NG_CAP_CURSORS;
    p->init = ngg_init; p->shutdown = ngg_shutdown; p->poll = ngg_poll; p->get_size = ngg_get_size; p->set_title = ngg_set_title;
    p->begin_frame = ngg_begin; p->end_frame = ngg_end; p->set_clip = ngg_set_clip; p->clear_clip = ngg_clear_clip;
    p->fill_rect = ngg_fill_rect; p->gradient_rect = ngg_gradient; p->line = ngg_line; p->text = ngg_text; p->text_size = ngg_text_size;
    p->texture_create = ngg_tex_create; p->texture_destroy = ngg_tex_destroy; p->texture_draw = ngg_tex_draw;
    p->gl_begin = ngg_gl_begin; p->gl_end = ngg_gl_end;
    p->time = ngg_time; p->set_cursor = ngg_set_cursor; p->clipboard_get = ngg_clip_get; p->clipboard_set = ngg_clip_set;
    return p;
}
#else
NGAPI ng_platform *ng_platform_gl1(void) { return NULL; }
#endif /* NANOGUI_BACKEND_GL1 */

/* ######################################################################## */
/*  Win32 back end                                                           */
/*  - window, message pump, input, clipboard, cursors : plain Win32 API      */
/*  - shapes are rasterised into a DIB section (shared software rasteriser)  */
/*  - text uses GDI with real system fonts (Segoe UI / Consolas, ClearType)  */
/*  - ng_glview() hosts an OpenGL context on a child window (WGL)            */
/*  Define NANOGUI_WIN32_NO_GL to drop the opengl32 dependency.              */
/* ######################################################################## */

#ifdef NANOGUI_BACKEND_WIN32

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#ifndef NANOGUI_WIN32_NO_GL
#include <GL/gl.h>
#endif
#ifndef IDC_HAND
#define IDC_HAND MAKEINTRESOURCE(32649)
#endif
#ifndef CLEARTYPE_QUALITY
#define CLEARTYPE_QUALITY 5
#endif
#ifndef WM_MOUSEWHEEL
#define WM_MOUSEWHEEL 0x020A
#endif

typedef struct {
    HWND hwnd; HDC memdc; HBITMAP dib, old_bmp;
    ngi_surf s;
    HFONT fonts[NG_FONT_COUNT]; int fh[NG_FONT_COUNT];
    ng_app *app;
    HCURSOR cursors[6]; int cursor;
    int gdi_dirty, closed, mods;
    unsigned int high_surrogate;
    ngi_softtex *tex; int ntex, ctex;
    char *clip;
    LARGE_INTEGER freq, t0;
    /* GL view */
    HWND glwnd; HDC gldc; HGLRC glrc; int gl_used, gl_x, gl_y;
} ngi_w32;

static ngi_w32 *ngi_w32_cur;                 /* one window per process */
static const char ngi_w32_class[] = "nanoGUI_window";
static const char ngi_w32_glclass[] = "nanoGUI_glview";

static ngi_w32 *ngw_of(ng_platform *p) { return (ngi_w32 *)p->user; }

static void ngw_flush(ngi_w32 *w) { if (w->gdi_dirty) { GdiFlush(); w->gdi_dirty = 0; } }

static int ngw_utf8_to_wide(const char *s, int len, WCHAR *out, int cap) {
    int n = MultiByteToWideChar(CP_UTF8, 0, s, len, out, cap - 1);
    if (n < 0) n = 0;
    out[n] = 0;
    return n;
}

static void ngw_make_dib(ngi_w32 *w, int cw, int ch) {
    BITMAPINFO bi; void *bits = NULL;
    if (cw < 1) cw = 1;
    if (ch < 1) ch = 1;
    if (w->dib) { SelectObject(w->memdc, w->old_bmp); DeleteObject(w->dib); }
    memset(&bi, 0, sizeof bi);
    bi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bi.bmiHeader.biWidth = cw; bi.bmiHeader.biHeight = -ch;     /* top-down */
    bi.bmiHeader.biPlanes = 1; bi.bmiHeader.biBitCount = 32; bi.bmiHeader.biCompression = BI_RGB;
    w->dib = CreateDIBSection(w->memdc, &bi, DIB_RGB_COLORS, &bits, NULL, 0);
    w->old_bmp = (HBITMAP)SelectObject(w->memdc, w->dib);
    w->s.px = (unsigned int *)bits; w->s.w = cw; w->s.h = ch;
    ngis_clear_clip(&w->s);
}

static void ngw_create_fonts(ngi_w32 *w) {
    HDC dc = GetDC(NULL);
    int dpi = GetDeviceCaps(dc, LOGPIXELSY), i;
    static const char *faces[NG_FONT_COUNT] = { "Segoe UI", "Segoe UI", "Consolas", "Segoe UI" };
    static const int pts[NG_FONT_COUNT] = { 9, 9, 9, 8 };
    ReleaseDC(NULL, dc);
    for (i = 0; i < NG_FONT_COUNT; i++) {
        TEXTMETRICA tm; HFONT old; HDC mdc = w->memdc;
        w->fonts[i] = CreateFontA(-MulDiv(pts[i], dpi, 72), 0, 0, 0, i == NG_FONT_BOLD ? FW_SEMIBOLD : FW_NORMAL, 0, 0, 0,
                                  DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE, faces[i]);
        old = (HFONT)SelectObject(mdc, w->fonts[i]);
        GetTextMetricsA(mdc, &tm);
        w->fh[i] = tm.tmHeight;
        SelectObject(mdc, old);
    }
}

static int ngw_map_vk(WPARAM vk) {
    if (vk >= 'A' && vk <= 'Z') return (int)vk;
    if (vk >= '0' && vk <= '9') return (int)vk;
    if (vk >= VK_F1 && vk <= VK_F12) return NG_KEY_F1 + (int)(vk - VK_F1);
    switch (vk) {
        case VK_RETURN: return NG_KEY_ENTER; case VK_ESCAPE: return NG_KEY_ESCAPE; case VK_TAB: return NG_KEY_TAB;
        case VK_BACK: return NG_KEY_BACKSPACE; case VK_DELETE: return NG_KEY_DELETE; case VK_INSERT: return NG_KEY_INSERT;
        case VK_LEFT: return NG_KEY_LEFT; case VK_RIGHT: return NG_KEY_RIGHT; case VK_UP: return NG_KEY_UP; case VK_DOWN: return NG_KEY_DOWN;
        case VK_HOME: return NG_KEY_HOME; case VK_END: return NG_KEY_END; case VK_PRIOR: return NG_KEY_PAGEUP; case VK_NEXT: return NG_KEY_PAGEDOWN;
        case VK_SPACE: return NG_KEY_SPACE;
        default: return 0;
    }
}
static int ngw_mods(void) {
    return ((GetKeyState(VK_SHIFT) & 0x8000) ? NG_MOD_SHIFT : 0) | ((GetKeyState(VK_CONTROL) & 0x8000) ? NG_MOD_CTRL : 0) | ((GetKeyState(VK_MENU) & 0x8000) ? NG_MOD_ALT : 0);
}
static void ngw_push(ngi_w32 *w, ng_event *ev) { if (w->app) ng_push_event(w->app, ev); }

static LRESULT CALLBACK ngw_wndproc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    ngi_w32 *w = ngi_w32_cur; ng_event ev;
    if (!w || hwnd != w->hwnd) return DefWindowProcA(hwnd, msg, wp, lp);
    memset(&ev, 0, sizeof ev);
    switch (msg) {
    case WM_ERASEBKGND: return 1;
    case WM_PAINT: {
        PAINTSTRUCT ps; HDC dc = BeginPaint(hwnd, &ps);
        ngw_flush(w);
        BitBlt(dc, 0, 0, w->s.w, w->s.h, w->memdc, 0, 0, SRCCOPY);
        EndPaint(hwnd, &ps);
        return 0; }
    case WM_SIZE:
        if (wp != SIZE_MINIMIZED && LOWORD(lp) > 0 && HIWORD(lp) > 0) {
            ngw_make_dib(w, LOWORD(lp), HIWORD(lp));
            ev.type = NG_EV_RESIZE; ev.w = LOWORD(lp); ev.h = HIWORD(lp);
            ngw_push(w, &ev);
            if (w->app) ng_render(w->app);
        }
        return 0;
    case WM_MOUSEMOVE:
        ev.type = NG_EV_MOUSE_MOVE; ev.x = (short)LOWORD(lp); ev.y = (short)HIWORD(lp); ev.mods = ngw_mods();
        ngw_push(w, &ev); return 0;
    case WM_LBUTTONDOWN: case WM_RBUTTONDOWN: case WM_MBUTTONDOWN:
    case WM_LBUTTONUP: case WM_RBUTTONUP: case WM_MBUTTONUP: {
        int down = (msg == WM_LBUTTONDOWN || msg == WM_RBUTTONDOWN || msg == WM_MBUTTONDOWN);
        ev.type = down ? NG_EV_MOUSE_DOWN : NG_EV_MOUSE_UP;
        ev.button = (msg == WM_RBUTTONDOWN || msg == WM_RBUTTONUP) ? NG_MOUSE_RIGHT : ((msg == WM_MBUTTONDOWN || msg == WM_MBUTTONUP) ? NG_MOUSE_MIDDLE : NG_MOUSE_LEFT);
        ev.x = (short)LOWORD(lp); ev.y = (short)HIWORD(lp); ev.mods = ngw_mods();
        if (down) { SetCapture(hwnd); SetFocus(hwnd); }
        else if (!(wp & (MK_LBUTTON | MK_RBUTTON | MK_MBUTTON))) ReleaseCapture();
        ngw_push(w, &ev); return 0; }
    case WM_MOUSEWHEEL:
        ev.type = NG_EV_WHEEL; ev.dy = GET_WHEEL_DELTA_WPARAM(wp) / WHEEL_DELTA; ev.mods = ngw_mods();
        if (ev.dy) ngw_push(w, &ev);
        return 0;
    case WM_KEYDOWN: case WM_SYSKEYDOWN: case WM_KEYUP: case WM_SYSKEYUP: {
        int k = ngw_map_vk(wp);
        if (k) { ev.type = (msg == WM_KEYDOWN || msg == WM_SYSKEYDOWN) ? NG_EV_KEY_DOWN : NG_EV_KEY_UP; ev.key = k; ev.mods = ngw_mods(); ngw_push(w, &ev); }
        if (msg == WM_SYSKEYDOWN || msg == WM_SYSKEYUP) { if (wp == VK_F10 || (wp == VK_MENU)) return 0; }
        return (msg == WM_SYSKEYDOWN || msg == WM_SYSKEYUP) ? DefWindowProcA(hwnd, msg, wp, lp) : 0; }
    case WM_CHAR: {
        unsigned int cp = (unsigned int)wp;
        if (cp >= 0xD800 && cp < 0xDC00) { w->high_surrogate = cp; return 0; }
        if (cp >= 0xDC00 && cp < 0xE000) { cp = 0x10000 + ((w->high_surrogate - 0xD800) << 10) + (cp - 0xDC00); w->high_surrogate = 0; }
        ev.type = NG_EV_CHAR; ev.ch = cp; ev.mods = ngw_mods();
        ngw_push(w, &ev); return 0; }
    case WM_SETCURSOR:
        if (LOWORD(lp) == HTCLIENT) { SetCursor(w->cursors[w->cursor]); return TRUE; }
        break;
    case WM_CLOSE:
        if (!w->closed) { w->closed = 1; ev.type = NG_EV_CLOSE; ngw_push(w, &ev); }
        return 0;
    default: break;
    }
    return DefWindowProcA(hwnd, msg, wp, lp);
}

#ifndef NANOGUI_WIN32_NO_GL
static LRESULT CALLBACK ngw_glproc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    ngi_w32 *w = ngi_w32_cur;
    switch (msg) {
    case WM_MOUSEMOVE: case WM_LBUTTONDOWN: case WM_LBUTTONUP: case WM_RBUTTONDOWN: case WM_RBUTTONUP: case WM_MBUTTONDOWN: case WM_MBUTTONUP:
        if (w) {   /* forward to the parent, translating to its client space */
            LPARAM l = MAKELPARAM((short)LOWORD(lp) + w->gl_x, (short)HIWORD(lp) + w->gl_y);
            return SendMessageA(w->hwnd, msg, wp, l);
        }
        break;
    case WM_MOUSEWHEEL: case WM_KEYDOWN: case WM_KEYUP: case WM_CHAR:
        if (w) return SendMessageA(w->hwnd, msg, wp, lp);
        break;
    case WM_ERASEBKGND: return 1;
    default: break;
    }
    return DefWindowProcA(hwnd, msg, wp, lp);
}
static int ngw_gl_create(ngi_w32 *w) {
    WNDCLASSA wc; PIXELFORMATDESCRIPTOR pfd; int fmt;
    memset(&wc, 0, sizeof wc);
    wc.style = CS_OWNDC; wc.lpfnWndProc = ngw_glproc; wc.hInstance = GetModuleHandleA(NULL);
    wc.hCursor = LoadCursorA(NULL, IDC_ARROW); wc.lpszClassName = ngi_w32_glclass;
    RegisterClassA(&wc);
    w->glwnd = CreateWindowExA(0, ngi_w32_glclass, "", WS_CHILD | WS_CLIPSIBLINGS, 0, 0, 16, 16, w->hwnd, NULL, wc.hInstance, NULL);
    if (!w->glwnd) return 0;
    w->gldc = GetDC(w->glwnd);
    memset(&pfd, 0, sizeof pfd);
    pfd.nSize = sizeof pfd; pfd.nVersion = 1;
    pfd.dwFlags = PFD_DRAW_TO_WINDOW | PFD_SUPPORT_OPENGL | PFD_DOUBLEBUFFER;
    pfd.iPixelType = PFD_TYPE_RGBA; pfd.cColorBits = 32; pfd.cDepthBits = 24; pfd.iLayerType = PFD_MAIN_PLANE;
    fmt = ChoosePixelFormat(w->gldc, &pfd);
    if (!fmt || !SetPixelFormat(w->gldc, fmt, &pfd)) return 0;
    w->glrc = wglCreateContext(w->gldc);
    return w->glrc != NULL;
}
static void ngw_gl_begin(ng_platform *p, int x, int y, int cw, int ch) {
    ngi_w32 *w = ngw_of(p);
    if (!w->glwnd && !ngw_gl_create(w)) return;
    w->gl_x = x; w->gl_y = y; w->gl_used = 1;
    SetWindowPos(w->glwnd, HWND_TOP, x, y, cw, ch, SWP_NOACTIVATE | SWP_SHOWWINDOW);
    wglMakeCurrent(w->gldc, w->glrc);
    glViewport(0, 0, cw, ch);
    glMatrixMode(GL_PROJECTION); glLoadIdentity();
    glMatrixMode(GL_MODELVIEW); glLoadIdentity();
    glDisable(GL_SCISSOR_TEST); glDisable(GL_BLEND); glDisable(GL_TEXTURE_2D); glEnable(GL_DEPTH_TEST); glDepthFunc(GL_LEQUAL);
    glClear(GL_DEPTH_BUFFER_BIT);
}
static void ngw_gl_end(ng_platform *p) {
    ngi_w32 *w = ngw_of(p);
    if (!w->glwnd) return;
    SwapBuffers(w->gldc);
    wglMakeCurrent(NULL, NULL);
}
#endif

/* ---- platform vtable ---------------------------------------------------- */
static int ngw_init(ng_platform *p, const char *title, int cw, int ch) {
    ngi_w32 *w = ngw_of(p);
    WNDCLASSA wc; RECT r; HDC dc; WCHAR wt[256];
    HINSTANCE inst = GetModuleHandleA(NULL);
    SetProcessDPIAware();
    memset(&wc, 0, sizeof wc);
    wc.style = CS_HREDRAW | CS_VREDRAW; wc.lpfnWndProc = ngw_wndproc; wc.hInstance = inst;
    wc.hCursor = LoadCursorA(NULL, IDC_ARROW); wc.lpszClassName = ngi_w32_class;
    RegisterClassA(&wc);
    r.left = 0; r.top = 0; r.right = cw; r.bottom = ch;
    AdjustWindowRect(&r, WS_OVERLAPPEDWINDOW, FALSE);
    ngi_w32_cur = w;
    w->hwnd = CreateWindowExA(0, ngi_w32_class, "", WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT, r.right - r.left, r.bottom - r.top, NULL, NULL, inst, NULL);
    if (!w->hwnd) return 0;
    ngw_utf8_to_wide(title, -1, wt, 256); SetWindowTextW(w->hwnd, wt);
    dc = GetDC(w->hwnd); w->memdc = CreateCompatibleDC(dc); ReleaseDC(w->hwnd, dc);
    GetClientRect(w->hwnd, &r);
    ngw_make_dib(w, r.right - r.left, r.bottom - r.top);
    SetBkMode(w->memdc, TRANSPARENT);
    ngw_create_fonts(w);
    w->cursors[0] = LoadCursorA(NULL, IDC_ARROW); w->cursors[1] = LoadCursorA(NULL, IDC_IBEAM); w->cursors[2] = LoadCursorA(NULL, IDC_HAND);
    w->cursors[3] = LoadCursorA(NULL, IDC_SIZEWE); w->cursors[4] = LoadCursorA(NULL, IDC_SIZENS); w->cursors[5] = LoadCursorA(NULL, IDC_CROSS);
    QueryPerformanceFrequency(&w->freq); QueryPerformanceCounter(&w->t0);
    ShowWindow(w->hwnd, SW_SHOWNORMAL);
    UpdateWindow(w->hwnd);
    return 1;
}
static void ngw_shutdown(ng_platform *p) {
    ngi_w32 *w = ngw_of(p); int i;
#ifndef NANOGUI_WIN32_NO_GL
    if (w->glrc) { wglMakeCurrent(NULL, NULL); wglDeleteContext(w->glrc); }
    if (w->glwnd) { ReleaseDC(w->glwnd, w->gldc); DestroyWindow(w->glwnd); }
#endif
    for (i = 0; i < NG_FONT_COUNT; i++) if (w->fonts[i]) DeleteObject(w->fonts[i]);
    for (i = 0; i < w->ntex; i++) if (w->tex[i].rgba) NG_FREE(w->tex[i].rgba);
    if (w->tex) NG_FREE(w->tex);
    if (w->clip) NG_FREE(w->clip);
    if (w->dib) { SelectObject(w->memdc, w->old_bmp); DeleteObject(w->dib); }
    if (w->memdc) DeleteDC(w->memdc);
    if (w->hwnd) DestroyWindow(w->hwnd);
    memset(w->fonts, 0, sizeof w->fonts);
    w->tex = NULL; w->clip = NULL; w->dib = NULL; w->memdc = NULL; w->hwnd = NULL; w->glrc = NULL; w->glwnd = NULL;
    ngi_w32_cur = NULL;
}
static void ngw_poll(ng_platform *p, ng_app *app, int wait_ms) {
    ngi_w32 *w = ngw_of(p); MSG msg;
    w->app = app;
    if (wait_ms > 0) MsgWaitForMultipleObjects(0, NULL, FALSE, (DWORD)wait_ms, QS_ALLINPUT);
    while (PeekMessageA(&msg, NULL, 0, 0, PM_REMOVE)) {
        if (msg.message == WM_QUIT) { ng_event ev; memset(&ev, 0, sizeof ev); ev.type = NG_EV_CLOSE; ng_push_event(app, &ev); }
        TranslateMessage(&msg); DispatchMessageA(&msg);
    }
}
static void ngw_get_size(ng_platform *p, int *cw, int *ch) { ngi_w32 *w = ngw_of(p); *cw = w->s.w; *ch = w->s.h; }
static void ngw_set_title(ng_platform *p, const char *t) { WCHAR wt[256]; ngw_utf8_to_wide(t, -1, wt, 256); SetWindowTextW(ngw_of(p)->hwnd, wt); }
static void ngw_begin(ng_platform *p, int cw, int ch, ng_color clear) {
    ngi_w32 *w = ngw_of(p); (void)cw; (void)ch;
    ngw_flush(w);
    ngis_clear_clip(&w->s);
    clear.a = 255;
    ngis_fill(&w->s, 0, 0, w->s.w, w->s.h, clear);
}
static void ngw_end(ng_platform *p) {
    ngi_w32 *w = ngw_of(p); HDC dc;
    ngw_flush(w);
    dc = GetDC(w->hwnd);
    BitBlt(dc, 0, 0, w->s.w, w->s.h, w->memdc, 0, 0, SRCCOPY);
    ReleaseDC(w->hwnd, dc);
#ifndef NANOGUI_WIN32_NO_GL
    if (!w->gl_used && w->glwnd) ShowWindow(w->glwnd, SW_HIDE);
    w->gl_used = 0;
#endif
}
static void ngw_set_clip(ng_platform *p, int x, int y, int cw, int ch) { ngi_w32 *w = ngw_of(p); ngw_flush(w); ngis_set_clip(&w->s, x, y, cw, ch); }
static void ngw_clear_clip(ng_platform *p) { ngi_w32 *w = ngw_of(p); ngw_flush(w); ngis_clear_clip(&w->s); }
static void ngw_fill_rect(ng_platform *p, int x, int y, int cw, int ch, ng_color c) { ngi_w32 *w = ngw_of(p); ngw_flush(w); ngis_fill(&w->s, x, y, cw, ch, c); }
static void ngw_gradient(ng_platform *p, int x, int y, int cw, int ch, ng_color a, ng_color b) { ngi_w32 *w = ngw_of(p); ngw_flush(w); ngis_gradient(&w->s, x, y, cw, ch, a, b); }
static void ngw_line(ng_platform *p, int x0, int y0, int x1, int y1, ng_color c) { ngi_w32 *w = ngw_of(p); ngw_flush(w); ngis_line(&w->s, x0, y0, x1, y1, c); }
static void ngw_text(ng_platform *p, int x, int y, const char *s, int len, ng_color c, int font) {
    ngi_w32 *w = ngw_of(p); WCHAR buf[512]; int n; HFONT old;
    if (len > 500) len = 500;
    n = ngw_utf8_to_wide(s, len, buf, 512);
    if (n <= 0) return;
    font = ngi_clampi(font, 0, NG_FONT_COUNT - 1);
    ngw_flush(w);
    SelectClipRgn(w->memdc, NULL);
    IntersectClipRect(w->memdc, w->s.cx0, w->s.cy0, w->s.cx1, w->s.cy1);
    old = (HFONT)SelectObject(w->memdc, w->fonts[font]);
    SetTextColor(w->memdc, RGB(c.r, c.g, c.b));
    TextOutW(w->memdc, x, y, buf, n);
    SelectObject(w->memdc, old);
    w->gdi_dirty = 1;
}
static void ngw_text_size(ng_platform *p, const char *s, int len, int font, int *tw, int *th) {
    ngi_w32 *w = ngw_of(p); WCHAR buf[512]; int n; SIZE sz; HFONT old;
    font = ngi_clampi(font, 0, NG_FONT_COUNT - 1);
    *th = w->fh[font]; *tw = 0;
    if (len > 500) len = 500;
    n = ngw_utf8_to_wide(s, len, buf, 512);
    if (n <= 0) return;
    old = (HFONT)SelectObject(w->memdc, w->fonts[font]);
    GetTextExtentPoint32W(w->memdc, buf, n, &sz);
    SelectObject(w->memdc, old);
    *tw = sz.cx;
}
static int ngw_tex_create(ng_platform *p, const unsigned char *rgba, int tw, int th) {
    ngi_w32 *w = ngw_of(p); ngi_softtex *t; int i;
    for (i = 0; i < w->ntex; i++) if (!w->tex[i].rgba) break;
    if (i == w->ntex) { NGI_GROW(w->tex, w->ntex, w->ctex, ngi_softtex); w->ntex++; }
    t = &w->tex[i]; t->w = tw; t->h = th;
    t->rgba = (unsigned char *)NG_MALLOC((size_t)tw * (size_t)th * 4); memcpy(t->rgba, rgba, (size_t)tw * (size_t)th * 4);
    return i + 1;
}
static void ngw_tex_destroy(ng_platform *p, int id) {
    ngi_w32 *w = ngw_of(p);
    if (id < 1 || id > w->ntex) return;
    NG_FREE(w->tex[id - 1].rgba); w->tex[id - 1].rgba = NULL;
}
static void ngw_tex_draw(ng_platform *p, int id, int x, int y, int tw, int th, ng_color tint) {
    ngi_w32 *w = ngw_of(p);
    if (id < 1 || id > w->ntex) return;
    ngw_flush(w);
    ngis_tex(&w->s, &w->tex[id - 1], x, y, tw, th, tint);
}
static double ngw_time(ng_platform *p) {
    ngi_w32 *w = ngw_of(p); LARGE_INTEGER t;
    QueryPerformanceCounter(&t);
    return (double)(t.QuadPart - w->t0.QuadPart) / (double)w->freq.QuadPart;
}
static void ngw_set_cursor(ng_platform *p, int c) { ngi_w32 *w = ngw_of(p); w->cursor = ngi_clampi(c, 0, 5); SetCursor(w->cursors[w->cursor]); }
static const char *ngw_clip_get(ng_platform *p) {
    ngi_w32 *w = ngw_of(p);
    if (w->clip) { NG_FREE(w->clip); w->clip = NULL; }
    if (OpenClipboard(w->hwnd)) {
        HANDLE h = GetClipboardData(CF_UNICODETEXT);
        if (h) {
            const WCHAR *ws = (const WCHAR *)GlobalLock(h);
            if (ws) {
                int n = WideCharToMultiByte(CP_UTF8, 0, ws, -1, NULL, 0, NULL, NULL);
                w->clip = (char *)NG_MALLOC((size_t)n + 1);
                WideCharToMultiByte(CP_UTF8, 0, ws, -1, w->clip, n, NULL, NULL);
                w->clip[n] = 0;
                GlobalUnlock(h);
            }
        }
        CloseClipboard();
    }
    return w->clip ? w->clip : "";
}
static void ngw_clip_set(ng_platform *p, const char *t) {
    ngi_w32 *w = ngw_of(p);
    int n = MultiByteToWideChar(CP_UTF8, 0, t, -1, NULL, 0);
    if (n <= 0) return;
    if (OpenClipboard(w->hwnd)) {
        HGLOBAL h = GlobalAlloc(GMEM_MOVEABLE, (SIZE_T)n * sizeof(WCHAR));
        if (h) {
            WCHAR *ws = (WCHAR *)GlobalLock(h);
            MultiByteToWideChar(CP_UTF8, 0, t, -1, ws, n);
            GlobalUnlock(h);
            EmptyClipboard();
            SetClipboardData(CF_UNICODETEXT, h);
        }
        CloseClipboard();
    }
}

NGAPI ng_platform *ng_platform_win32(void) {
    ng_platform *p = (ng_platform *)NG_MALLOC(sizeof(ng_platform));
    if (!p) return NULL;
    memset(p, 0, sizeof(*p));
    p->name = ngi_name_win32;
    p->user = NG_MALLOC(sizeof(ngi_w32)); memset(p->user, 0, sizeof(ngi_w32));
    p->caps = NG_CAP_TEXTURES | NG_CAP_CLIPBOARD | NG_CAP_CURSORS;
#ifndef NANOGUI_WIN32_NO_GL
    p->caps |= NG_CAP_GL; p->gl_begin = ngw_gl_begin; p->gl_end = ngw_gl_end;
#endif
    p->init = ngw_init; p->shutdown = ngw_shutdown; p->poll = ngw_poll; p->get_size = ngw_get_size; p->set_title = ngw_set_title;
    p->begin_frame = ngw_begin; p->end_frame = ngw_end; p->set_clip = ngw_set_clip; p->clear_clip = ngw_clear_clip;
    p->fill_rect = ngw_fill_rect; p->gradient_rect = ngw_gradient; p->line = ngw_line; p->text = ngw_text; p->text_size = ngw_text_size;
    p->texture_create = ngw_tex_create; p->texture_destroy = ngw_tex_destroy; p->texture_draw = ngw_tex_draw;
    p->time = ngw_time; p->set_cursor = ngw_set_cursor; p->clipboard_get = ngw_clip_get; p->clipboard_set = ngw_clip_set;
    return p;
}
#else
NGAPI ng_platform *ng_platform_win32(void) { return NULL; }
#endif /* NANOGUI_BACKEND_WIN32 */

/* ------------------------------------------------------------------------ */
/*  Generic setters / getters (dispatch on widget type)                      */
/* ------------------------------------------------------------------------ */

NGAPI void ng_set_text(ng_widget *w, const char *text) {
    switch (w->type) {
        case NG_W_ENTRY: ngi_entry_set_text(w, text ? text : ""); break;
        case NG_W_TEXT: ngi_text_set_text(w, text ? text : ""); break;
        case NG_W_SPINBOX: { ngi_spin_t *d = (ngi_spin_t *)w->data; if (text) ngi_spin_set(w, strtod(text, NULL), 0); (void)d; } break;
        case NG_W_COMBOBOX: {
            ngi_combo_t *d = (ngi_combo_t *)w->data; int i;
            for (i = 0; i < d->n; i++) if (text && strcmp(d->it[i], text) == 0) d->sel = i;
            ngi_dirty(w->app);
        } break;
        default:
            ngi_set_str(&w->text, text ? text : "");
            ngi_dirty_layout(w->app);
            break;
    }
}
NGAPI const char *ng_get_text(const ng_widget *w) {
    switch (w->type) {
        case NG_W_ENTRY: return ngi_buf_cstr(&((ngi_entry_t *)w->data)->buf);
        case NG_W_TEXT: return ngi_buf_cstr(&((ngi_text_t *)w->data)->buf);
        case NG_W_SPINBOX: return ngi_buf_cstr(&((ngi_entry_t *)((ngi_spin_t *)w->data)->entry->data)->buf);
        case NG_W_COMBOBOX: return ngi_combo_text(w);
        default: return w->text ? w->text : "";
    }
}
NGAPI void ng_set_value(ng_widget *w, double v) {
    switch (w->type) {
        case NG_W_SCALE: { ngi_scale_t *d = (ngi_scale_t *)w->data; d->value = v < d->from ? d->from : (v > d->to ? d->to : v); } break;
        case NG_W_KNOB: { ngi_knob_t *d = (ngi_knob_t *)w->data; d->value = v < d->from ? d->from : (v > d->to ? d->to : v); } break;
        case NG_W_SPINBOX: ngi_spin_set(w, v, 0); break;
        case NG_W_PROGRESSBAR: ((ngi_progress_t *)w->data)->value = (float)v; break;
        case NG_W_CHECKBUTTON: case NG_W_SWITCH: {
            ngi_toggle_t *d = (ngi_toggle_t *)w->data;
            if (v != 0) w->flags |= NGF_CHECKED; else w->flags &= ~NGF_CHECKED;
            if (d->var) *d->var = v != 0;
        } break;
        case NG_W_RADIOBUTTON: { ngi_toggle_t *d = (ngi_toggle_t *)w->data; if (v != 0 && d->var) *d->var = d->value; } break;
        case NG_W_LED: if (v != 0) w->flags |= NGF_CHECKED; else w->flags &= ~NGF_CHECKED; break;
        case NG_W_SCROLLBAR: { ngi_scrollbar_t *d = (ngi_scrollbar_t *)w->data; d->s.pos = (int)v; ngi_sb_clamp(&d->s); } break;
        case NG_W_COMBOBOX: ng_combobox_select(w, (int)v); break;
        case NG_W_NOTEBOOK: ng_notebook_select(w, (int)v); break;
        case NG_W_LISTBOX: ng_listbox_select(w, (int)v); break;
        case NG_W_TABLE: ng_table_select(w, (int)v); break;
        case NG_W_EXPANDER: ng_expander_set_open(w, v != 0); break;
        default: break;
    }
    ngi_dirty(w->app);
}
NGAPI double ng_get_value(const ng_widget *w) {
    switch (w->type) {
        case NG_W_SCALE: return ((ngi_scale_t *)w->data)->value;
        case NG_W_KNOB: return ((ngi_knob_t *)w->data)->value;
        case NG_W_SPINBOX: return ((ngi_spin_t *)w->data)->value;
        case NG_W_PROGRESSBAR: return ((ngi_progress_t *)w->data)->value;
        case NG_W_CHECKBUTTON: case NG_W_SWITCH: {
            ngi_toggle_t *d = (ngi_toggle_t *)w->data;
            return d->var ? (*d->var != 0) : ((w->flags & NGF_CHECKED) != 0);
        }
        case NG_W_RADIOBUTTON: { ngi_toggle_t *d = (ngi_toggle_t *)w->data; return d->var && *d->var == d->value; }
        case NG_W_LED: return (w->flags & NGF_CHECKED) != 0;
        case NG_W_SCROLLBAR: return ((ngi_scrollbar_t *)w->data)->s.pos;
        case NG_W_COMBOBOX: return ((ngi_combo_t *)w->data)->sel;
        case NG_W_NOTEBOOK: return ((ngi_nb_t *)w->data)->sel;
        case NG_W_LISTBOX: return ng_listbox_selected(w);
        case NG_W_TABLE: return ng_table_selected(w);
        case NG_W_EXPANDER: return ((ngi_expander_t *)w->data)->open;
        default: return 0;
    }
}

/* ------------------------------------------------------------------------ */
/*  Default platform selection                                               */
/* ------------------------------------------------------------------------ */

NGAPI ng_platform *ng_platform_default(void) {
#if defined(NANOGUI_BACKEND_SOFT)
    return ng_platform_soft();
#elif defined(NANOGUI_BACKEND_WIN32)
    return ng_platform_win32();
#elif defined(NANOGUI_BACKEND_GL1)
    return ng_platform_gl1();
#else
    return NULL;   /* NANOGUI_BACKEND_CUSTOM: pass your own ng_platform to ng_create() */
#endif
}

#endif /* NANOGUI_IMPLEMENTATION */

/*
------------------------------------------------------------------------------
This software is available under 2 licenses -- choose whichever you prefer.
------------------------------------------------------------------------------
ALTERNATIVE A - MIT License
Copyright (c) 2025 nanoGUI contributors

Permission is hereby granted, free of charge, to any person obtaining a copy of
this software and associated documentation files (the "Software"), to deal in
the Software without restriction, including without limitation the rights to
use, copy, modify, merge, publish, distribute, sublicense, and/or sell copies
of the Software, and to permit persons to whom the Software is furnished to do
so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.
------------------------------------------------------------------------------
ALTERNATIVE B - Public Domain (www.unlicense.org)
This is free and unencumbered software released into the public domain.
Anyone is free to copy, modify, publish, use, compile, sell, or distribute this
software, either in source code form or as a compiled binary, for any purpose,
commercial or non-commercial, and by any means.
------------------------------------------------------------------------------
The built-in fonts are derived from DejaVu Sans / Bold / Mono (Bitstream Vera
licence, free for any use including embedding and redistribution).
------------------------------------------------------------------------------
*/
