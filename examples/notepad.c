/* notepad.c - a tiny text editor: menubar, toolbar, text widget, statusbar, dialogs, accelerators
 *   gcc notepad.c -o notepad -DNANOGUI_BACKEND_GL1 -lglfw -lGL -lm
 */
#define NANOGUI_IMPLEMENTATION
#include "../nanoGUI.h"
#include <stdio.h>
#include <stdlib.h>

static struct { ng_app *app; ng_widget *text, *status; char path[260]; int dirty; } N;

static void update_status(void) {
    char b[128];
    snprintf(b, sizeof b, "%s%s", N.path[0] ? N.path : "Untitled", N.dirty ? " *" : "");
    ng_statusbar_set(N.status, 0, b);
    snprintf(b, sizeof b, "%d lines", ng_text_line_count(N.text));
    ng_statusbar_set(N.status, 1, b);
    snprintf(b, sizeof b, "%s - Notepad", N.path[0] ? N.path : "Untitled");
    ng_set_title(N.app, b);
}
static void changed(ng_widget *w, void *ud) { (void)w; (void)ud; N.dirty = 1; update_status(); }
static void new_file(ng_widget *w, void *ud) { (void)w; (void)ud; ng_set_text(N.text, ""); N.path[0] = 0; N.dirty = 0; update_status(); }
static void do_open(ng_app *a, const char *path, void *ud) {
    FILE *f; long n; char *buf; (void)ud;
    if (!path) return;
    f = fopen(path, "rb");
    if (!f) { ng_messagebox(a, "Open", "Could not open that file.", NG_ICON_ERROR, NG_MB_OK, NULL, NULL); return; }
    fseek(f, 0, SEEK_END); n = ftell(f); fseek(f, 0, SEEK_SET);
    buf = (char *)malloc((size_t)n + 1); n = (long)fread(buf, 1, (size_t)n, f); buf[n] = 0; fclose(f);
    ng_set_text(N.text, buf); free(buf);
    snprintf(N.path, sizeof N.path, "%s", path); N.dirty = 0; update_status();
}
static void do_save(ng_app *a, const char *path, void *ud) {
    FILE *f; (void)ud;
    if (!path) return;
    f = fopen(path, "wb");
    if (!f) { ng_messagebox(a, "Save", "Could not write that file.", NG_ICON_ERROR, NG_MB_OK, NULL, NULL); return; }
    fputs(ng_get_text(N.text), f); fclose(f);
    snprintf(N.path, sizeof N.path, "%s", path); N.dirty = 0; update_status();
    ng_toast(a, "Saved", 1200);
}
static void open_file(ng_widget *w, void *ud) { (void)w; (void)ud; ng_prompt(N.app, "Open file", "Path of the file to open:", N.path, do_open, NULL); }
static void save_file(ng_widget *w, void *ud) {
    (void)w; (void)ud;
    if (N.path[0]) do_save(N.app, N.path, NULL); else ng_prompt(N.app, "Save file", "Save as:", "untitled.txt", do_save, NULL);
}
static void quit_cb(ng_widget *w, void *ud) { (void)ud; ng_quit(ng_app_of(w)); }
static void accel_save(ng_app *a, void *ud) { (void)a; save_file(NULL, ud); }
static void accel_open(ng_app *a, void *ud) { (void)a; open_file(NULL, ud); }
static void accel_new(ng_app *a, void *ud) { (void)a; new_file(NULL, ud); }
static int numbers = 1;
static void toggle_numbers(ng_widget *w, void *ud) { (void)w; (void)ud; ng_text_set_line_numbers(N.text, numbers); }

int main(void) {
    ng_app *app = ng_create(NULL, "Notepad", 760, 520);
    ng_widget *root, *mb, *m, *tb;
    if (!app) return 1;
    N.app = app; root = ng_root(app);
    mb = ng_menubar(root);
    m = ng_menu(app);
    ng_menu_add(m, "New", new_file, NULL); ng_menu_set_shortcut(m, 0, "Ctrl+N"); ng_menu_set_icon(m, 0, NG_ICON_NEW);
    ng_menu_add(m, "Open...", open_file, NULL); ng_menu_set_shortcut(m, 1, "Ctrl+O"); ng_menu_set_icon(m, 1, NG_ICON_OPEN);
    ng_menu_add(m, "Save", save_file, NULL); ng_menu_set_shortcut(m, 2, "Ctrl+S"); ng_menu_set_icon(m, 2, NG_ICON_SAVE);
    ng_menu_add_separator(m); ng_menu_add(m, "Exit", quit_cb, NULL);
    ng_menubar_add(mb, "File", m);
    m = ng_menu(app); ng_menu_add_check(m, "Line numbers", &numbers, toggle_numbers, NULL); ng_menubar_add(mb, "View", m);
    tb = ng_toolbar(root);
    ng_toolbar_add(tb, NG_ICON_NEW, NULL, "New (Ctrl+N)", new_file, NULL);
    ng_toolbar_add(tb, NG_ICON_OPEN, NULL, "Open (Ctrl+O)", open_file, NULL);
    ng_toolbar_add(tb, NG_ICON_SAVE, NULL, "Save (Ctrl+S)", save_file, NULL);
    N.status = ng_statusbar(root);
    N.text = ng_text(root); ng_pack(N.text, NG_TOP, NG_FILL_BOTH, 1); ng_pad(N.text, 6, 6);
    ng_text_set_line_numbers(N.text, 1);
    ng_on_change(N.text, changed, NULL);
    ng_accelerator(app, 'S', NG_MOD_CTRL, accel_save, NULL);
    ng_accelerator(app, 'O', NG_MOD_CTRL, accel_open, NULL);
    ng_accelerator(app, 'N', NG_MOD_CTRL, accel_new, NULL);
    ng_focus(N.text);
    update_status();
    ng_mainloop(app);
    ng_destroy(app);
    return 0;
}
