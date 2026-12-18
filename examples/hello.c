/* hello.c - the smallest nanoGUI program
 *   Windows: gcc hello.c -o hello.exe -DNANOGUI_BACKEND_WIN32 -lgdi32 -lopengl32 -luser32 -mwindows
 *   Linux  : gcc hello.c -o hello -DNANOGUI_BACKEND_GL1 -lglfw -lGL -lm
 */
#define NANOGUI_IMPLEMENTATION
#include "../nanoGUI.h"

static int clicks = 0;

static void clicked(ng_widget *button, void *user) {
    char text[64];
    (void)button;
    clicks++;
    snprintf(text, sizeof text, "Clicked %d time%s", clicks, clicks == 1 ? "" : "s");
    ng_set_text((ng_widget *)user, text);
}

int main(void) {
    ng_app *app = ng_create(NULL, "Hello nanoGUI", 360, 200);
    ng_widget *root, *label, *button;
    if (!app) return 1;
    root = ng_root(app);

    label = ng_label(root, "Hello, world!");
    ng_set_font(label, NG_FONT_BOLD);
    ng_pack(label, NG_TOP, NG_FILL_X, 1);          /* like label.pack(fill=X, expand=True) */

    button = ng_button(root, "Press me");
    ng_pack(button, NG_TOP, NG_FILL_NONE, 0);
    ng_pad(button, 0, 24);
    ng_ipad(button, 20, 4);
    ng_command(button, clicked, label);

    ng_mainloop(app);
    ng_destroy(app);
    return 0;
}
