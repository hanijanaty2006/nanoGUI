/* demo_widgets.c - showcase of (nearly) every nanoGUI widget
 *
 *   Windows : gcc demo_widgets.c -o demo.exe -DNANOGUI_BACKEND_WIN32 -lgdi32 -lopengl32 -luser32 -mwindows
 *   Linux   : gcc demo_widgets.c -o demo -DNANOGUI_BACKEND_GL1 -lglfw -lGL -lm
 *   Headless: gcc demo_widgets.c -o shots -DNANOGUI_BACKEND_SOFT -DDEMO_SCREENSHOTS -lm && ./shots
 */
#define NANOGUI_IMPLEMENTATION
#include "../nanoGUI.h"
#include <stdio.h>
#include <math.h>

#if defined(NANOGUI_BACKEND_GL1) || (defined(NANOGUI_BACKEND_WIN32) && !defined(NANOGUI_WIN32_NO_GL))
#define DEMO_HAS_GL 1
#endif

typedef struct {
    ng_app *app;
    ng_widget *nb, *status, *console, *chart, *canvas, *progress, *tree, *prop, *glview, *led, *text, *cal_label;
    ng_widget *menu_file;
    int dark, check_a, check_b, radio, sw;
    /* bound to the property editor */
    int p_count; float p_speed; int p_visible; char p_name[48]; ng_color p_color; int p_mode; float p_scale;
    int drag_item, drag_x, drag_y;
    float rot; int tick;
} demo;

static demo D;

/* ------------------------------------------------------------------ callbacks */
static void log_msg(ng_color c, const char *what) { ng_console_print(D.console, c, "[%02d] %s", D.tick++, what); }

static void on_menu(ng_widget *w, void *ud) {
    char buf[96]; (void)w;
    snprintf(buf, sizeof buf, "Menu: %s", (const char *)ud);
    ng_statusbar_set(D.status, 0, buf);
    log_msg(ng_hex(0x7FD1AE), buf);
    ng_toast(D.app, buf, 1500);
}
static void on_quit(ng_app *a, void *ud) { (void)ud; ng_quit(a); }
static void on_quit_menu(ng_widget *w, void *ud) { (void)ud; ng_quit(ng_app_of(w)); }
static void on_theme(ng_widget *w, void *ud) {
    ng_app *a = ng_app_of(w); int k = (int)(size_t)ud; ng_theme t;
    t = k == 0 ? ng_theme_light() : (k == 1 ? ng_theme_dark() : ng_theme_classic());
    ng_set_theme(a, &t);
    D.dark = k == 1;
    ng_statusbar_set(D.status, 2, k == 0 ? "Light" : (k == 1 ? "Dark" : "Classic"));
}
static void on_tool(ng_widget *w, void *ud) { on_menu(w, ud); }

static void on_button(ng_widget *w, void *ud) {
    char buf[96]; snprintf(buf, sizeof buf, "Button \"%s\" clicked", ng_get_text(w));
    log_msg(ng_hex(0xF2B94B), buf); (void)ud;
}
static void on_scale(ng_widget *w, void *ud) {
    ng_widget *p = (ng_widget *)ud; ng_set_value(p, ng_get_value(w) / 100.0);
}
static void on_tree_select(ng_widget *w, void *ud) {
    ng_tnode *n = ng_tree_selected(w); (void)ud;
    if (n) { char b[96]; snprintf(b, sizeof b, "Selected: %s", ng_tree_node_text(n)); ng_statusbar_set(D.status, 0, b); }
}
static void on_cal(ng_widget *w, void *ud) {
    int y, m, d; char b[64]; (void)ud;
    ng_calendar_get(w, &y, &m, &d);
    snprintf(b, sizeof b, "Date: %04d-%02d-%02d", y, m, d);
    ng_set_text(D.cal_label, b);
}
static void on_msgbox_done(ng_app *a, int res, void *ud) {
    char b[64]; (void)ud;
    snprintf(b, sizeof b, "Dialog result: %s", res == NG_RES_YES ? "Yes" : (res == NG_RES_NO ? "No" : (res == NG_RES_OK ? "OK" : "Cancel")));
    ng_toast(a, b, 1800); log_msg(ng_hex(0xC59BFF), b);
}
static void on_show_info(ng_widget *w, void *ud) { (void)ud; ng_messagebox(ng_app_of(w), "About nanoGUI", "nanoGUI is a single header GUI library written in C.\nIt has a tkinter-like API and a platform abstraction layer.", NG_ICON_INFO, NG_MB_OK, on_msgbox_done, NULL); }
static void on_show_yesno(ng_widget *w, void *ud) { (void)ud; ng_messagebox(ng_app_of(w), "Delete file?", "Do you really want to delete 'nanoGUI.h'? This cannot be undone.", NG_ICON_WARNING, NG_MB_YESNOCANCEL, on_msgbox_done, NULL); }
static void on_prompt_done(ng_app *a, const char *text, void *ud) {
    char b[128]; (void)ud;
    snprintf(b, sizeof b, text ? "Hello, %s!" : "Prompt cancelled", text);
    ng_toast(a, b, 1800);
}
static void on_show_prompt(ng_widget *w, void *ud) { (void)ud; ng_prompt(ng_app_of(w), "Your name", "What should we call you?", "nano", on_prompt_done, NULL); }
static void on_color_done(ng_app *a, ng_color c, int ok, void *ud) {
    char b[64]; (void)ud;
    if (ok) { snprintf(b, sizeof b, "Picked #%02X%02X%02X", c.r, c.g, c.b); ng_toast(a, b, 1500); D.p_color = c; }
}
static void on_show_color(ng_widget *w, void *ud) { (void)ud; ng_color_dialog(ng_app_of(w), D.p_color, on_color_done, NULL); }
static void on_toast(ng_widget *w, void *ud) { (void)ud; ng_toast(ng_app_of(w), "This is a toast notification", 2000); }
static void on_prop_change(ng_widget *w, void *ud) {
    char b[96]; (void)w; (void)ud;
    snprintf(b, sizeof b, "count=%d speed=%.2f visible=%d name=%s", D.p_count, (double)D.p_speed, D.p_visible, D.p_name);
    ng_statusbar_set(D.status, 0, b);
}
static void chart_tick(ng_app *a, void *ud) {
    float t = (float)ng_time(a);
    (void)ud;
    ng_chart_push(D.chart, 0, (float)sin(t * 1.7) * 40.f + 50.f + (float)sin(t * 7.3) * 6.f);
    ng_chart_push(D.chart, 1, (float)cos(t * 1.1) * 30.f + 45.f);
    ng_chart_push(D.chart, 2, 20.f + 15.f * (float)sin(t * 0.6));
    ng_set_value(D.led, ((int)t) % 2);
}

/* canvas dragging through the raw event hook */
static int canvas_event(ng_widget *w, const ng_event *ev, void *ud) {
    (void)ud;
    if (ev->type == NG_EV_MOUSE_DOWN && ev->button == NG_MOUSE_LEFT) {
        D.drag_item = ng_canvas_item_at(w, ev->x, ev->y); D.drag_x = ev->x; D.drag_y = ev->y;
        return D.drag_item != 0;
    }
    if (ev->type == NG_EV_MOUSE_MOVE && D.drag_item) {
        ng_canvas_move(w, D.drag_item, ev->x - D.drag_x, ev->y - D.drag_y); D.drag_x = ev->x; D.drag_y = ev->y; return 1;
    }
    if (ev->type == NG_EV_MOUSE_UP) { D.drag_item = 0; return 0; }
    return 0;
}
static void canvas_grid(ng_widget *w, ng_app *a, int width, int height, void *ud) {
    int x, y; (void)w; (void)ud;
    for (x = 0; x < width; x += 20) ng_draw_line(a, x, 0, x, height, ng_rgba(120, 130, 160, 40));
    for (y = 0; y < height; y += 20) ng_draw_line(a, 0, y, width, y, ng_rgba(120, 130, 160, 40));
}
static void custom_draw(ng_widget *w, ng_app *a, int width, int height, void *ud) {
    int i; (void)w; (void)ud;
    ng_draw_gradient(a, 0, 0, width, height, ng_hex(0x1B2A49), ng_hex(0x3B1F5C));
    for (i = 0; i < 12; i++) {
        double t = (double)ng_time(a) * 0.7 + i * 0.52;
        int cx = width / 2 + (int)(cos(t) * (width / 2 - 20)), cy = height / 2 + (int)(sin(t * 1.3) * (height / 2 - 16));
        ng_fill_circle(a, cx, cy, 8, ng_rgba(90 + i * 14, 170, 255 - i * 12, 150));
        ng_draw_circle(a, cx, cy, 8, ng_rgba(255, 255, 255, 120));
    }
    ng_draw_text(a, 10, 8, "ng_custom(): draw anything", ng_rgb(255, 255, 255), NG_FONT_BOLD);
    ng_invalidate(a);
}

#ifdef DEMO_HAS_GL
static void gl_cube(ng_widget *w, int width, int height, void *ud) {
    static const float v[8][3] = { {-1,-1,-1},{1,-1,-1},{1,1,-1},{-1,1,-1},{-1,-1,1},{1,-1,1},{1,1,1},{-1,1,1} };
    static const int f[6][4] = { {0,1,2,3},{4,5,6,7},{0,1,5,4},{2,3,7,6},{1,2,6,5},{0,3,7,4} };
    static const float c[6][3] = { {.9f,.3f,.3f},{.3f,.9f,.4f},{.3f,.5f,.95f},{.95f,.8f,.2f},{.8f,.4f,.9f},{.3f,.85f,.85f} };
    int i, j; float aspect = height ? (float)width / (float)height : 1.f; (void)w; (void)ud;
    D.rot += 1.3f;
    glClearColor(.08f, .1f, .15f, 1.f); glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glMatrixMode(GL_PROJECTION); glLoadIdentity(); glFrustum(-aspect * .5, aspect * .5, -.5, .5, 1.0, 20.0);
    glMatrixMode(GL_MODELVIEW); glLoadIdentity(); glTranslatef(0, 0, -5.f);
    glRotatef(D.rot, 1, 1, 0); glRotatef(D.rot * .6f, 0, 0, 1);
    glBegin(GL_QUADS);
    for (i = 0; i < 6; i++) { glColor3fv(c[i]); for (j = 0; j < 4; j++) glVertex3fv(v[f[i][j]]); }
    glEnd();
    glColor3f(1, 1, 1);
    for (i = 0; i < 6; i++) { glBegin(GL_LINE_LOOP); for (j = 0; j < 4; j++) glVertex3fv(v[f[i][j]]); glEnd(); }
}
#endif

/* ------------------------------------------------------------------ pages */
static ng_widget *row_label(ng_widget *grid, int row, const char *text) {
    ng_widget *l = ng_label(grid, text);
    ng_grid(l, row, 0, 1, 1, NG_STICKY_W); ng_pad(l, 6, 5);
    return l;
}

static void build_basic(ng_widget *page) {
    ng_widget *left = ng_frame(page), *right = ng_frame(page), *g, *w, *lf, *row;
    static const char *items[] = { "Excellent", "Good", "Average", "Poor" };
    int i;
    ng_pack(left, NG_LEFT, NG_FILL_Y, 0); ng_pad(left, 0, 0);
    ng_pack(right, NG_LEFT, NG_FILL_BOTH, 1); ng_pad(right, 14, 0);

    lf = ng_labelframe(left, "Form"); ng_pack(lf, NG_TOP, NG_FILL_X, 0);
    g = ng_frame(lf); ng_pack(g, NG_TOP, NG_FILL_X, 0);
    ng_grid_weight(g, 1, 1, 1);
    row_label(g, 0, "Name");
    w = ng_entry(g); ng_grid(w, 0, 1, 1, 1, NG_STICKY_EW); ng_pad(w, 6, 4); ng_entry_set_placeholder(w, "Type something..."); ng_set_text(w, "nanoGUI");
    row_label(g, 1, "Password");
    w = ng_entry(g); ng_grid(w, 1, 1, 1, 1, NG_STICKY_EW); ng_pad(w, 6, 4); ng_entry_set_password(w, 1); ng_set_text(w, "secret123");
    row_label(g, 2, "Quantity");
    w = ng_spinbox(g, 0, 100, 1); ng_grid(w, 2, 1, 1, 1, NG_STICKY_W); ng_pad(w, 6, 4); ng_set_value(w, 42);
    row_label(g, 3, "Quality");
    w = ng_combobox(g); ng_grid(w, 3, 1, 1, 1, NG_STICKY_EW); ng_pad(w, 6, 4);
    for (i = 0; i < 4; i++) ng_combobox_add(w, items[i]);
    row_label(g, 4, "Volume");
    D.progress = ng_progressbar(g); ng_set_value(D.progress, 0.4);
    w = ng_scale(g, 0, 100); ng_grid(w, 4, 1, 1, 1, NG_STICKY_EW); ng_pad(w, 6, 4); ng_set_value(w, 40); ng_command(w, on_scale, D.progress);
    row_label(g, 5, "Progress");
    ng_grid(D.progress, 5, 1, 1, 1, NG_STICKY_EW); ng_pad(D.progress, 6, 6);
    row_label(g, 6, "Busy");
    w = ng_progressbar(g); ng_grid(w, 6, 1, 1, 1, NG_STICKY_EW); ng_pad(w, 6, 6); ng_progressbar_set_indeterminate(w, 1);

    lf = ng_labelframe(left, "Toggles"); ng_pack(lf, NG_TOP, NG_FILL_X, 0); ng_pad(lf, 0, 8);
    w = ng_checkbutton(lf, "Enable logging"); ng_check_bind(w, &D.check_a); ng_pack(w, NG_TOP, NG_FILL_X, 0); ng_anchor(w, NG_W);
    w = ng_checkbutton(lf, "Show hidden files"); ng_check_bind(w, &D.check_b); ng_pack(w, NG_TOP, NG_FILL_X, 0); ng_anchor(w, NG_W);
    w = ng_radiobutton(lf, "Small", &D.radio, 0); ng_pack(w, NG_TOP, NG_FILL_X, 0); ng_anchor(w, NG_W); ng_pad(w, 0, 1);
    w = ng_radiobutton(lf, "Medium", &D.radio, 1); ng_pack(w, NG_TOP, NG_FILL_X, 0); ng_anchor(w, NG_W); ng_pad(w, 0, 1);
    w = ng_radiobutton(lf, "Large", &D.radio, 2); ng_pack(w, NG_TOP, NG_FILL_X, 0); ng_anchor(w, NG_W); ng_pad(w, 0, 1);
    w = ng_switch(lf, "Dark mode preview"); ng_pack(w, NG_TOP, NG_FILL_X, 0); ng_anchor(w, NG_W); ng_pad(w, 0, 4); ng_set_value(w, 1);

    /* right column */
    lf = ng_labelframe(right, "Buttons"); ng_pack(lf, NG_TOP, NG_FILL_X, 0);
    row = ng_frame(lf); ng_pack(row, NG_TOP, NG_FILL_X, 0);
    w = ng_button(row, "Primary"); ng_set_bg(w, ng_get_theme(ng_app_of(w))->accent); ng_pack(w, NG_LEFT, NG_FILL_NONE, 0); ng_pad(w, 3, 3); ng_command(w, on_button, NULL);
    w = ng_button(row, "Default"); ng_pack(w, NG_LEFT, NG_FILL_NONE, 0); ng_pad(w, 3, 3); ng_command(w, on_button, NULL);
    w = ng_button(row, "Flat"); ng_set_flat(w, 1); ng_pack(w, NG_LEFT, NG_FILL_NONE, 0); ng_pad(w, 3, 3); ng_command(w, on_button, NULL);
    w = ng_button(row, "Disabled"); ng_enable(w, 0); ng_pack(w, NG_LEFT, NG_FILL_NONE, 0); ng_pad(w, 3, 3);
    row = ng_frame(lf); ng_pack(row, NG_TOP, NG_FILL_X, 0);
    w = ng_button(row, "Save"); ng_set_icon(w, NG_ICON_SAVE); ng_pack(w, NG_LEFT, NG_FILL_NONE, 0); ng_pad(w, 3, 3); ng_command(w, on_button, NULL);
    w = ng_button(row, "Search"); ng_set_icon(w, NG_ICON_SEARCH); ng_pack(w, NG_LEFT, NG_FILL_NONE, 0); ng_pad(w, 3, 3); ng_command(w, on_button, NULL);
    w = ng_button(row, "Delete"); ng_set_icon(w, NG_ICON_TRASH); ng_set_bg(w, ng_get_theme(ng_app_of(w))->danger); ng_pack(w, NG_LEFT, NG_FILL_NONE, 0); ng_pad(w, 3, 3); ng_command(w, on_button, NULL);
    w = ng_link(row, "Documentation"); ng_pack(w, NG_LEFT, NG_FILL_NONE, 0); ng_pad(w, 10, 3); ng_command(w, on_button, NULL);

    lf = ng_labelframe(right, "Dials & indicators"); ng_pack(lf, NG_TOP, NG_FILL_X, 0); ng_pad(lf, 0, 8);
    row = ng_frame(lf); ng_pack(row, NG_TOP, NG_FILL_X, 0);
    for (i = 0; i < 3; i++) {
        ng_widget *k = ng_knob(row, 0, 100);
        ng_set_value(k, 20 + i * 30); ng_pack(k, NG_LEFT, NG_FILL_NONE, 0); ng_pad(k, 8, 2);
    }
    D.led = ng_led(row, ng_hex(0x2ECC71)); ng_pack(D.led, NG_LEFT, NG_FILL_NONE, 0); ng_pad(D.led, 8, 2);
    w = ng_led(row, ng_hex(0xE74C3C)); ng_set_value(w, 1); ng_pack(w, NG_LEFT, NG_FILL_NONE, 0);
    w = ng_led(row, ng_hex(0xF1C40F)); ng_set_value(w, 1); ng_pack(w, NG_LEFT, NG_FILL_NONE, 0);
    w = ng_scale(row, 0, 10); ng_scale_set_vertical(w, 1); ng_set_value(w, 6); ng_pack(w, NG_LEFT, NG_FILL_Y, 0); ng_pad(w, 14, 0); ng_set_size(w, 0, 70);

    w = ng_expander(right, "Advanced options"); ng_pack(w, NG_TOP, NG_FILL_X, 0); ng_pad(w, 0, 4);
    lf = ng_expander_content(w);
    g = ng_label(lf, "Expanders hide and show any widgets.\nThey are great for settings pages."); ng_pack(g, NG_TOP, NG_FILL_X, 0); ng_anchor(g, NG_W);
    { ng_widget *cb = ng_checkbutton(lf, "Use experimental renderer"); ng_pack(cb, NG_TOP, NG_FILL_X, 0); ng_anchor(cb, NG_W); }
    w = ng_label(right, "Tip: press Tab to move focus, Space/Enter to activate."); ng_set_fg(w, ng_get_theme(ng_app_of(w))->fg_dim); ng_pack(w, NG_BOTTOM, NG_FILL_X, 0); ng_anchor(w, NG_W);
}

static void build_lists(ng_widget *page) {
    ng_widget *left = ng_frame(page), *right = ng_frame(page), *w, *lb;
    static const char *names[] = { "Label", "Button", "Entry", "Text", "Listbox", "Combobox", "Treeview", "Canvas", "Notebook", "Calendar", "Property editor", "OpenGL view" };
    static const char *cats[] = { "Basic", "Basic", "Input", "Input", "Lists", "Lists", "Lists", "Graphics", "Container", "Rich", "Rich", "Graphics" };
    static const char *lines[] = { "64", "89", "132", "208", "94", "77", "151", "96", "120", "130", "310", "30" };
    char buf[64];
    int i;
    ng_pack(left, NG_LEFT, NG_FILL_BOTH, 1);
    ng_pack(right, NG_LEFT, NG_FILL_Y, 0); ng_pad(right, 14, 0);

    lb = ng_label(left, "Listbox (multi-select, Ctrl / Shift)"); ng_set_font(lb, NG_FONT_BOLD); ng_pack(lb, NG_TOP, NG_FILL_X, 0); ng_anchor(lb, NG_W); ng_pad(lb, 0, 2);
    w = ng_listbox(left); ng_listbox_set_multi(w, 1); ng_pack(w, NG_TOP, NG_FILL_X, 0); ng_set_size(w, 0, 130);
    for (i = 0; i < 12; i++) { snprintf(buf, sizeof buf, "%s widget", names[i]); ng_listbox_add(w, buf); }
    ng_listbox_select(w, 2);
    lb = ng_label(left, "Table (click headers to sort, drag borders to resize)"); ng_set_font(lb, NG_FONT_BOLD); ng_pack(lb, NG_TOP, NG_FILL_X, 0); ng_anchor(lb, NG_W); ng_pad(lb, 0, 6);
    w = ng_table(left); ng_pack(w, NG_TOP, NG_FILL_BOTH, 1);
    ng_table_column(w, "Widget", 170); ng_table_column(w, "Category", 110); ng_table_column(w, "Lines", 70); ng_table_column(w, "Status", 90);
    for (i = 0; i < 12; i++) { const char *cells[4]; cells[0] = names[i]; cells[1] = cats[i]; cells[2] = lines[i]; cells[3] = (i % 5 == 4) ? "Beta" : "Stable"; ng_table_add_row(w, cells); }
    ng_table_sort(w, 2, 0); ng_table_select(w, 1);

    lb = ng_label(right, "Calendar"); ng_set_font(lb, NG_FONT_BOLD); ng_pack(lb, NG_TOP, NG_FILL_X, 0); ng_anchor(lb, NG_W); ng_pad(lb, 0, 2);
    w = ng_calendar(right); ng_pack(w, NG_TOP, NG_FILL_NONE, 0); ng_calendar_set(w, 2025, 6, 14); ng_command(w, on_cal, NULL);
    D.cal_label = ng_label(right, "Date: 2025-06-14"); ng_pack(D.cal_label, NG_TOP, NG_FILL_X, 0); ng_pad(D.cal_label, 0, 6); ng_anchor(D.cal_label, NG_W);
    lb = ng_label(right, "Colour picker"); ng_set_font(lb, NG_FONT_BOLD); ng_pack(lb, NG_TOP, NG_FILL_X, 0); ng_anchor(lb, NG_W); ng_pad(lb, 0, 2);
    w = ng_colorpicker(right); ng_pack(w, NG_TOP, NG_FILL_NONE, 0); ng_colorpicker_set(w, ng_hex(0xE8743B));
}

static void build_editor(ng_widget *page) {
    static const char *sample =
        "#define NANOGUI_IMPLEMENTATION\n#include \"nanoGUI.h\"\n\n"
        "static void clicked(ng_widget *w, void *ud) {\n    ng_set_text((ng_widget *)ud, \"Clicked!\");\n}\n\n"
        "int main(void) {\n    ng_app *app = ng_create(NULL, \"Hello\", 360, 200);\n    ng_widget *lbl = ng_label(ng_root(app), \"Hello, world\");\n"
        "    ng_widget *btn = ng_button(ng_root(app), \"Press me\");\n    ng_command(btn, clicked, lbl);\n    ng_mainloop(app);\n    ng_destroy(app);\n    return 0;\n}\n";
    ng_widget *l = ng_label(page, "Console (ng_console)"), *c;
    ng_set_font(l, NG_FONT_BOLD); ng_pack(l, NG_BOTTOM, NG_FILL_X, 0); ng_anchor(l, NG_W); ng_pad(l, 0, 3);
    D.console = ng_console(page); ng_pack(D.console, NG_BOTTOM, NG_FILL_X, 0); ng_set_size(D.console, 0, 130);
    ng_console_print(D.console, ng_hex(0x8FA3C7), "nanoGUI %s console ready.", NANOGUI_VERSION_STRING);
    ng_console_print(D.console, ng_hex(0x7FD1AE), "backend: %s", ng_get_platform(ng_app_of(page))->name);
    ng_console_print(D.console, ng_hex(0xF2B94B), "warning: this is a coloured log line");
    ng_console_print(D.console, ng_hex(0xF2606E), "error: and this one is red");
    l = ng_label(page, "Text editor (ng_text) - line numbers, selection, clipboard, undo-less but fast"); ng_set_font(l, NG_FONT_BOLD);
    ng_pack(l, NG_TOP, NG_FILL_X, 0); ng_anchor(l, NG_W); ng_pad(l, 0, 3);
    c = ng_text(page); D.text = c; ng_text_set_line_numbers(c, 1); ng_set_text(c, sample); ng_pack(c, NG_TOP, NG_FILL_BOTH, 1);
}

static void build_inspector(ng_widget *page) {
    ng_widget *pn = ng_paned(page, 1), *left = ng_frame(pn), *right = ng_frame(pn), *l, *pe, *cv, *m;
    static const int tri[] = { 330, 60, 390, 160, 270, 160 };
    ng_paned_set_sash(pn, 0, 0.45f);
    l = ng_label(left, "Property editor"); ng_set_font(l, NG_FONT_BOLD); ng_pack(l, NG_TOP, NG_FILL_X, 0); ng_anchor(l, NG_W); ng_pad(l, 0, 3);
    pe = ng_propeditor(left); D.prop = pe; ng_pack(pe, NG_TOP, NG_FILL_BOTH, 1);
    strcpy(D.p_name, "Player One"); D.p_count = 12; D.p_speed = 2.5f; D.p_visible = 1; D.p_color = ng_hex(0x3B82F6); D.p_mode = 1; D.p_scale = 1.f;
    ng_prop_category(pe, "General");
    ng_prop_string(pe, "Name", D.p_name, sizeof D.p_name);
    ng_prop_bool(pe, "Visible", &D.p_visible);
    ng_prop_enum(pe, "Mode", &D.p_mode, "Idle|Walking|Running|Flying");
    ng_prop_category(pe, "Transform");
    ng_prop_int(pe, "Count", &D.p_count, 0, 100);
    ng_prop_float(pe, "Speed", &D.p_speed, 0.f, 10.f);
    ng_prop_float(pe, "Scale", &D.p_scale, 0.1f, 4.f);
    ng_prop_category(pe, "Appearance");
    ng_prop_color(pe, "Tint", &D.p_color);
    ng_on_change(pe, on_prop_change, NULL);

    l = ng_label(right, "Canvas - drag the shapes, right click for a context menu"); ng_set_font(l, NG_FONT_BOLD); ng_pack(l, NG_TOP, NG_FILL_X, 0); ng_anchor(l, NG_W); ng_pad(l, 0, 3);
    cv = ng_canvas(right, 0, 0); D.canvas = cv; ng_pack(cv, NG_TOP, NG_FILL_BOTH, 1);
    ng_canvas_on_draw(cv, canvas_grid, NULL);
    ng_canvas_rect(cv, 40, 50, 150, 120, ng_hex(0x3B82F6), ng_hex(0x1E4DB7));
    ng_canvas_oval(cv, 170, 40, 270, 130, ng_hex(0xF59E0B), ng_hex(0xB36B00));
    ng_canvas_polygon(cv, tri, 3, ng_hex(0x10B981), ng_hex(0x0A7A57));
    ng_canvas_line(cv, 40, 200, 320, 240, ng_hex(0xEF4444), 3);
    ng_canvas_line(cv, 40, 240, 320, 200, ng_hex(0x8B5CF6), 2);
    ng_canvas_text(cv, 44, 128, "Rect", ng_rgb(60, 60, 70)); ng_canvas_text(cv, 200, 136, "Oval", ng_rgb(60, 60, 70)); ng_canvas_text(cv, 300, 168, "Polygon", ng_rgb(60, 60, 70));
    ng_on_event(cv, canvas_event, NULL);
    m = ng_menu(ng_app_of(page));
    ng_menu_add(m, "Add rectangle", on_menu, (void *)"Add rectangle"); ng_menu_add(m, "Add circle", on_menu, (void *)"Add circle");
    ng_menu_add_separator(m); ng_menu_add(m, "Clear canvas", on_menu, (void *)"Clear canvas");
    ng_context_menu(cv, m);
}

static void build_graphics(ng_widget *page) {
    ng_widget *l, *row, *w;
    l = ng_label(page, "Live chart (ng_chart) - fed by a repeating timer"); ng_set_font(l, NG_FONT_BOLD); ng_pack(l, NG_TOP, NG_FILL_X, 0); ng_anchor(l, NG_W); ng_pad(l, 0, 3);
    D.chart = ng_chart(page); ng_pack(D.chart, NG_TOP, NG_FILL_BOTH, 1); ng_set_size(D.chart, 0, 190);
    ng_chart_add_series(D.chart, "CPU", ng_hex(0x3B82F6)); ng_chart_add_series(D.chart, "Memory", ng_hex(0x10B981)); ng_chart_add_series(D.chart, "Disk", ng_hex(0xF59E0B));
    ng_chart_set_range(D.chart, 0, 100);
    { int i; for (i = 0; i < 90; i++) { float t = (float)i * 0.1f; ng_chart_push(D.chart, 0, (float)sin(t * 1.7) * 40.f + 50.f); ng_chart_push(D.chart, 1, (float)cos(t * 1.1) * 30.f + 45.f); ng_chart_push(D.chart, 2, 20.f + 15.f * (float)sin(t * .6)); } }
    row = ng_frame(page); ng_pack(row, NG_TOP, NG_FILL_BOTH, 1); ng_pad(row, 0, 8); ng_set_size(row, 0, 190);
    D.glview = ng_glview(row, 0, 0);
#ifdef DEMO_HAS_GL
    ng_glview_on_render(D.glview, gl_cube, NULL); ng_glview_set_continuous(D.glview, 1);
#endif
    ng_pack(D.glview, NG_LEFT, NG_FILL_BOTH, 1);
    w = ng_custom(row, 0, 0); ng_pack(w, NG_LEFT, NG_FILL_BOTH, 1); ng_pad(w, 8, 0); ng_custom_on_draw(w, custom_draw, NULL);
}

static void build_dialogs(ng_widget *page) {
    ng_widget *g = ng_labelframe(page, "Dialogs & notifications"), *b, *l;
    ng_pack(g, NG_TOP, NG_FILL_X, 0);
    b = ng_button(g, "Message box"); ng_set_icon(b, NG_ICON_INFO); ng_pack(b, NG_TOP, NG_FILL_X, 0); ng_pad(b, 0, 3); ng_command(b, on_show_info, NULL);
    b = ng_button(g, "Yes / No / Cancel"); ng_set_icon(b, NG_ICON_WARNING); ng_pack(b, NG_TOP, NG_FILL_X, 0); ng_pad(b, 0, 3); ng_command(b, on_show_yesno, NULL);
    b = ng_button(g, "Prompt for text"); ng_set_icon(b, NG_ICON_QUESTION); ng_pack(b, NG_TOP, NG_FILL_X, 0); ng_pad(b, 0, 3); ng_command(b, on_show_prompt, NULL);
    b = ng_button(g, "Colour dialog"); ng_set_icon(b, NG_ICON_SETTINGS); ng_pack(b, NG_TOP, NG_FILL_X, 0); ng_pad(b, 0, 3); ng_command(b, on_show_color, NULL);
    b = ng_button(g, "Toast"); ng_set_icon(b, NG_ICON_STAR); ng_pack(b, NG_TOP, NG_FILL_X, 0); ng_pad(b, 0, 3); ng_command(b, on_toast, NULL);
    ng_tooltip(b, "Shows a transient notification");
    l = ng_label(page, "Built-in vector icons"); ng_set_font(l, NG_FONT_BOLD); ng_pack(l, NG_TOP, NG_FILL_X, 0); ng_anchor(l, NG_W); ng_pad(l, 0, 8);
    { ng_widget *row = ng_frame(page); int i; ng_pack(row, NG_TOP, NG_FILL_X, 0);
      for (i = 1; i < NG_ICON_COUNT; i++) { ng_widget *ib = ng_button(row, ""); ng_set_flat(ib, 1); ng_set_icon(ib, i); ng_pack(ib, NG_LEFT, NG_FILL_NONE, 0); } }
}

static void build_demo(ng_app *app) {
    ng_widget *root = ng_root(app), *mb, *m, *sub, *tb, *pn, *left, *lf, *nb, *page;
    ng_widget *tree_w; ng_tnode *src, *inc, *ex, *n;
    memset(&D, 0, sizeof D); D.app = app; D.check_a = 1; D.radio = 1;

    /* menus */
    mb = ng_menubar(root);
    m = ng_menu(app); D.menu_file = m;
    ng_menu_add(m, "New", on_menu, (void *)"File > New"); ng_menu_set_shortcut(m, 0, "Ctrl+N"); ng_menu_set_icon(m, 0, NG_ICON_NEW);
    ng_menu_add(m, "Open...", on_menu, (void *)"File > Open"); ng_menu_set_shortcut(m, 1, "Ctrl+O"); ng_menu_set_icon(m, 1, NG_ICON_OPEN);
    ng_menu_add(m, "Save", on_menu, (void *)"File > Save"); ng_menu_set_shortcut(m, 2, "Ctrl+S"); ng_menu_set_icon(m, 2, NG_ICON_SAVE);
    sub = ng_menu(app); ng_menu_add(sub, "PNG image", on_menu, (void *)"Export PNG"); ng_menu_add(sub, "BMP image", on_menu, (void *)"Export BMP"); ng_menu_add(sub, "C header", on_menu, (void *)"Export header");
    ng_menu_add_sub(m, "Export as", sub);
    ng_menu_add_separator(m);
    ng_menu_add(m, "Quit", on_quit_menu, NULL); ng_menu_set_shortcut(m, 5, "Ctrl+Q");
    ng_menubar_add(mb, "File", m);
    m = ng_menu(app);
    ng_menu_add(m, "Undo", on_menu, (void *)"Edit > Undo"); ng_menu_set_icon(m, 0, NG_ICON_UNDO); ng_menu_set_shortcut(m, 0, "Ctrl+Z");
    ng_menu_add(m, "Redo", on_menu, (void *)"Edit > Redo"); ng_menu_set_icon(m, 1, NG_ICON_REDO); ng_menu_set_shortcut(m, 1, "Ctrl+Y"); ng_menu_set_enabled(m, 1, 0);
    ng_menu_add_separator(m);
    ng_menu_add(m, "Cut", on_menu, (void *)"Edit > Cut"); ng_menu_set_icon(m, 3, NG_ICON_CUT);
    ng_menu_add(m, "Copy", on_menu, (void *)"Edit > Copy"); ng_menu_set_icon(m, 4, NG_ICON_COPY);
    ng_menu_add(m, "Paste", on_menu, (void *)"Edit > Paste"); ng_menu_set_icon(m, 5, NG_ICON_PASTE);
    ng_menubar_add(mb, "Edit", m);
    m = ng_menu(app);
    ng_menu_add(m, "Light theme", on_theme, (void *)0); ng_menu_add(m, "Dark theme", on_theme, (void *)1); ng_menu_add(m, "Classic theme", on_theme, (void *)2);
    ng_menu_add_separator(m);
    ng_menu_add_check(m, "Show status bar", &D.sw, on_menu, (void *)"View > Status bar");
    ng_menubar_add(mb, "View", m);
    m = ng_menu(app); ng_menu_add(m, "About nanoGUI...", on_show_info, NULL); ng_menu_set_icon(m, 0, NG_ICON_INFO);
    ng_menubar_add(mb, "Help", m);

    /* toolbar */
    tb = ng_toolbar(root);
    ng_toolbar_add(tb, NG_ICON_NEW, NULL, "New", on_tool, (void *)"Tool: New"); ng_toolbar_add(tb, NG_ICON_OPEN, NULL, "Open", on_tool, (void *)"Tool: Open");
    ng_toolbar_add(tb, NG_ICON_SAVE, NULL, "Save", on_tool, (void *)"Tool: Save"); ng_toolbar_separator(tb);
    ng_toolbar_add(tb, NG_ICON_CUT, NULL, "Cut", on_tool, (void *)"Tool: Cut"); ng_toolbar_add(tb, NG_ICON_COPY, NULL, "Copy", on_tool, (void *)"Tool: Copy");
    ng_toolbar_add(tb, NG_ICON_PASTE, NULL, "Paste", on_tool, (void *)"Tool: Paste"); ng_toolbar_separator(tb);
    ng_toolbar_add(tb, NG_ICON_UNDO, NULL, "Undo", on_tool, (void *)"Tool: Undo"); ng_toolbar_add(tb, NG_ICON_REDO, NULL, "Redo", on_tool, (void *)"Tool: Redo");
    ng_toolbar_separator(tb);
    ng_toolbar_add(tb, NG_ICON_PLAY, "Run", "Run the program", on_tool, (void *)"Tool: Run"); ng_toolbar_add(tb, NG_ICON_STOP, NULL, "Stop", on_tool, (void *)"Tool: Stop");
    ng_toolbar_separator(tb);
    ng_toolbar_add(tb, NG_ICON_SETTINGS, NULL, "Settings", on_tool, (void *)"Tool: Settings"); ng_toolbar_add(tb, NG_ICON_SEARCH, NULL, "Search", on_tool, (void *)"Tool: Search");

    /* status bar must be packed before the expanding centre */
    D.status = ng_statusbar(root);
    ng_statusbar_set(D.status, 0, "Ready"); ng_statusbar_set(D.status, 1, "UTF-8"); ng_statusbar_set(D.status, 2, "Light"); ng_statusbar_set(D.status, 3, "36 widgets");

    pn = ng_paned(root, 1); ng_paned_set_sash(pn, 0, 0.22f);
    left = ng_frame(pn);
    lf = ng_labelframe(left, "Project"); ng_pack(lf, NG_TOP, NG_FILL_BOTH, 1); ng_pad(lf, 6, 6);
    tree_w = ng_treeview(lf); D.tree = tree_w; ng_pack(tree_w, NG_TOP, NG_FILL_BOTH, 1);
    n = ng_tree_add(tree_w, NULL, "nanoGUI", NG_ICON_HOME); ng_tree_set_expanded(tree_w, n, 1);
    src = ng_tree_add(tree_w, n, "src", 0); ng_tree_set_expanded(tree_w, src, 1);
    ng_tree_add(tree_w, src, "core.h", NG_ICON_CODE); ng_tree_add(tree_w, src, "layout.h", NG_ICON_CODE); ng_tree_add(tree_w, src, "widgets.h", NG_ICON_CODE);
    inc = ng_tree_add(tree_w, n, "backends", 0); ng_tree_set_expanded(tree_w, inc, 1);
    ng_tree_add(tree_w, inc, "gl1.h", NG_ICON_CODE); ng_tree_add(tree_w, inc, "win32.h", NG_ICON_CODE); ng_tree_add(tree_w, inc, "soft.h", NG_ICON_CODE);
    ex = ng_tree_add(tree_w, n, "examples", 0); ng_tree_add(tree_w, ex, "hello.c", NG_ICON_CODE); ng_tree_add(tree_w, ex, "calculator.c", NG_ICON_CODE); ng_tree_add(tree_w, ex, "notepad.c", NG_ICON_CODE);
    ng_tree_add(tree_w, n, "README.md", NG_ICON_FILE); ng_tree_add(tree_w, n, "LICENSE", NG_ICON_FILE);
    ng_tree_select(tree_w, src); ng_on_change(tree_w, on_tree_select, NULL);

    nb = ng_notebook(pn); D.nb = nb;
    page = ng_notebook_add(nb, "Basic");     build_basic(page);
    page = ng_notebook_add(nb, "Lists");     build_lists(page);
    page = ng_notebook_add(nb, "Editor");    build_editor(page);
    page = ng_notebook_add(nb, "Inspector"); build_inspector(page);
    page = ng_notebook_add(nb, "Graphics");  build_graphics(page);
    page = ng_notebook_add(nb, "Dialogs");   build_dialogs(page);

    ng_accelerator(app, 'Q', NG_MOD_CTRL, on_quit, NULL);
    ng_every(app, 100, chart_tick, NULL);
    ng_tooltip(tree_w, "Project tree (ng_treeview)");
}

#ifndef DEMO_SCREENSHOTS
int main(void) {
    ng_app *app = ng_create(NULL, "nanoGUI - widget gallery", 1040, 720);
    if (!app) { fprintf(stderr, "could not create window (is the back end available?)\n"); return 1; }
    build_demo(app);
    ng_mainloop(app);
    ng_destroy(app);
    return 0;
}
#else
/* ---------------------------------------------------------------- screenshot driver */
static void frames(ng_app *a, int n) { int i; for (i = 0; i < n; i++) { ng_step(a, 0); ng_invalidate(a); } }
static void mouse(ng_app *a, int type, int x, int y) { ng_event e; memset(&e, 0, sizeof e); e.type = type; e.x = x; e.y = y; e.clicks = 1; ng_push_event(a, &e); }
static void click(ng_app *a, int x, int y) { mouse(a, NG_EV_MOUSE_MOVE, x, y); mouse(a, NG_EV_MOUSE_DOWN, x, y); mouse(a, NG_EV_MOUSE_UP, x, y); }
static void shot(ng_app *a, const char *name) { frames(a, 3); if (ng_soft_save_png(a, name)) fprintf(stderr, "failed to write %s\n", name); else printf("saved %s\n", name); }

int main(int argc, char **argv) {
    const char *dir = argc > 1 ? argv[1] : ".";
    char path[512]; int i;
    ng_app *app = ng_create(NULL, "nanoGUI", 1040, 720);
    if (!app) return 1;
    build_demo(app);
    frames(app, 4);
    /* chart warm-up so the chart has data */
    (void)i;
    ng_notebook_select(D.nb, 0); snprintf(path, sizeof path, "%s/shot_basic.png", dir); shot(app, path);
    ng_notebook_select(D.nb, 1); snprintf(path, sizeof path, "%s/shot_lists.png", dir); shot(app, path);
    ng_notebook_select(D.nb, 2); snprintf(path, sizeof path, "%s/shot_editor.png", dir); shot(app, path);
    ng_notebook_select(D.nb, 3); snprintf(path, sizeof path, "%s/shot_inspector.png", dir); shot(app, path);
    ng_notebook_select(D.nb, 4); snprintf(path, sizeof path, "%s/shot_graphics.png", dir); shot(app, path);
    ng_notebook_select(D.nb, 5); frames(app, 2);
    ng_notebook_select(D.nb, 0); frames(app, 2);
    click(app, 20, 12);                                 /* open the File menu with a real click */
    mouse(app, NG_EV_MOUSE_MOVE, 40, 100);
    snprintf(path, sizeof path, "%s/shot_menu.png", dir); shot(app, path);
    click(app, 700, 600);                               /* click outside: closes the menu */
    ng_messagebox(app, "Delete file?", "Do you really want to delete 'nanoGUI.h'? This cannot be undone.", NG_ICON_WARNING, NG_MB_YESNOCANCEL, on_msgbox_done, NULL);
    snprintf(path, sizeof path, "%s/shot_dialog.png", dir); shot(app, path);
    { ng_event e; memset(&e, 0, sizeof e); e.type = NG_EV_KEY_DOWN; e.key = NG_KEY_ESCAPE; ng_push_event(app, &e); }
    ng_color_dialog(app, ng_hex(0xE8743B), on_color_done, NULL);
    snprintf(path, sizeof path, "%s/shot_color.png", dir); shot(app, path);
    { ng_event e; memset(&e, 0, sizeof e); e.type = NG_EV_KEY_DOWN; e.key = NG_KEY_ESCAPE; ng_push_event(app, &e); }
    on_theme(ng_root(app), (void *)1);
    ng_notebook_select(D.nb, 0);
    snprintf(path, sizeof path, "%s/shot_dark.png", dir); shot(app, path);
    ng_notebook_select(D.nb, 3);
    snprintf(path, sizeof path, "%s/shot_dark_inspector.png", dir); shot(app, path);
    on_theme(ng_root(app), (void *)2);
    ng_notebook_select(D.nb, 0);
    snprintf(path, sizeof path, "%s/shot_classic.png", dir); shot(app, path);
    ng_destroy(app);
    return 0;
}
#endif
