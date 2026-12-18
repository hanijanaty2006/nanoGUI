/* calculator.c - grid geometry manager demo (tkinter's Button.grid())
 *   gcc calculator.c -o calc -DNANOGUI_BACKEND_GL1 -lglfw -lGL -lm
 */
#define NANOGUI_IMPLEMENTATION
#include "../nanoGUI.h"

typedef struct { ng_widget *display; double acc, cur; char op; int fresh; } calc_t;
static calc_t C;

static void show(double v) { char b[64]; snprintf(b, sizeof b, "%.10g", v); ng_set_text(C.display, b); }
static void apply(void) {
    switch (C.op) {
        case '+': C.acc += C.cur; break; case '-': C.acc -= C.cur; break;
        case '*': C.acc *= C.cur; break; case '/': C.acc = C.cur != 0 ? C.acc / C.cur : 0; break;
        default: C.acc = C.cur; break;
    }
}
static void key(ng_widget *w, void *ud) {
    char k = *(const char *)ud; (void)w;
    if ((k >= '0' && k <= '9') || k == '.') {
        char b[64]; const char *t = ng_get_text(C.display);
        if (C.fresh) { b[0] = 0; C.fresh = 0; } else snprintf(b, sizeof b, "%s", strcmp(t, "0") ? t : "");
        if (k == '.' && strchr(b, '.')) return;
        if (strlen(b) < 14) { size_t n = strlen(b); b[n] = k; b[n + 1] = 0; }
        ng_set_text(C.display, b[0] ? b : "0"); C.cur = atof(b);
    } else if (k == 'C') { C.acc = C.cur = 0; C.op = 0; C.fresh = 1; ng_set_text(C.display, "0"); }
    else if (k == '=') { apply(); show(C.acc); C.cur = C.acc; C.op = 0; C.fresh = 1; }
    else { apply(); show(C.acc); C.op = k; C.fresh = 1; }
}

int main(void) {
    static const char *keys[5][4] = { { "C", "(", ")", "/" }, { "7", "8", "9", "*" }, { "4", "5", "6", "-" }, { "1", "2", "3", "+" }, { "0", ".", "=", "=" } };
    ng_app *app = ng_create(NULL, "Calculator", 280, 380);
    ng_widget *root, *grid; int r, c;
    if (!app) return 1;
    root = ng_root(app);
    C.display = ng_label(root, "0"); ng_set_font(C.display, NG_FONT_MONO); ng_set_align(C.display, NG_ALIGN_RIGHT);
    ng_set_bg(C.display, ng_get_theme(app)->panel); ng_pack(C.display, NG_TOP, NG_FILL_X, 0); ng_pad(C.display, 10, 10); ng_ipad(C.display, 8, 16);
    grid = ng_frame(root); ng_pack(grid, NG_TOP, NG_FILL_BOTH, 1); ng_pad(grid, 6, 6);
    for (r = 0; r < 5; r++) {
        ng_grid_weight(grid, 0, r, 1);
        for (c = 0; c < 4; c++) {
            ng_widget *b;
            if (r == 4 && c == 3) continue;
            if (r == 0 && (c == 1 || c == 2)) continue;
            b = ng_button(grid, keys[r][c]);
            ng_grid(b, r, c, 1, (r == 4 && c == 2) ? 2 : 1, NG_STICKY_ALL); ng_pad(b, 3, 3);
            if (c == 3 || (r == 4 && c == 2)) ng_set_bg(b, ng_get_theme(app)->accent);
            ng_command(b, key, (void *)keys[r][c]);
        }
    }
    for (c = 0; c < 4; c++) ng_grid_weight(grid, 1, c, 1);
    C.fresh = 1;
    ng_mainloop(app);
    ng_destroy(app);
    return 0;
}
