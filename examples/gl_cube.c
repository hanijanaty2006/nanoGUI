/* gl_cube.c - raw OpenGL 1.1 inside a widget (ng_glview) next to ordinary controls
 *   Windows: gcc gl_cube.c -o cube.exe -DNANOGUI_BACKEND_WIN32 -lgdi32 -lopengl32 -luser32 -mwindows
 *   Linux  : gcc gl_cube.c -o cube -DNANOGUI_BACKEND_GL1 -lglfw -lGL -lm
 */
#define NANOGUI_IMPLEMENTATION
#if !defined(NANOGUI_BACKEND_WIN32) && !defined(NANOGUI_BACKEND_GL1)
#define NANOGUI_BACKEND_GL1
#endif
#include "../nanoGUI.h"

static struct { float angle, speed; int wire; ng_widget *spin_scale, *colors; } S = { 0.f, 1.5f, 0, NULL, NULL };

static void render(ng_widget *w, int width, int height, void *ud) {
    static const float v[8][3] = { {-1,-1,-1},{1,-1,-1},{1,1,-1},{-1,1,-1},{-1,-1,1},{1,-1,1},{1,1,1},{-1,1,1} };
    static const int f[6][4] = { {0,1,2,3},{4,5,6,7},{0,1,5,4},{2,3,7,6},{1,2,6,5},{0,3,7,4} };
    ng_color c = ng_colorpicker_get(S.colors);
    float aspect = height ? (float)width / (float)height : 1.f; int i, j;
    (void)w; (void)ud;
    S.angle += S.speed;
    glClearColor(.07f, .09f, .13f, 1.f); glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glMatrixMode(GL_PROJECTION); glLoadIdentity(); glFrustum(-aspect * .5, aspect * .5, -.5, .5, 1.0, 20.0);
    glMatrixMode(GL_MODELVIEW); glLoadIdentity(); glTranslatef(0, 0, -5); glRotatef(S.angle, 1, 1, 0); glRotatef(S.angle * .5f, 0, 0, 1);
    for (i = 0; i < 6; i++) {
        float shade = .55f + .08f * (float)i;
        glColor3f(c.r / 255.f * shade, c.g / 255.f * shade, c.b / 255.f * shade);
        glBegin(S.wire ? GL_LINE_LOOP : GL_QUADS);
        for (j = 0; j < 4; j++) glVertex3fv(v[f[i][j]]);
        glEnd();
    }
}
static void on_speed(ng_widget *w, void *ud) { (void)ud; S.speed = (float)ng_get_value(w); }
static void on_wire(ng_widget *w, void *ud) { (void)ud; S.wire = (int)ng_get_value(w); }

int main(void) {
    ng_app *app = ng_create(NULL, "OpenGL view", 760, 460);
    ng_widget *root, *side, *gl, *l, *w;
    if (!app) return 1;
    root = ng_root(app);
    side = ng_frame(root); ng_pack(side, NG_RIGHT, NG_FILL_Y, 0); ng_pad(side, 10, 10);
    gl = ng_glview(root, 0, 0); ng_pack(gl, NG_LEFT, NG_FILL_BOTH, 1); ng_pad(gl, 10, 10);
    ng_glview_on_render(gl, render, NULL); ng_glview_set_continuous(gl, 1);
    l = ng_label(side, "Rotation speed"); ng_set_font(l, NG_FONT_BOLD); ng_pack(l, NG_TOP, NG_FILL_X, 0); ng_anchor(l, NG_W);
    w = ng_scale(side, 0, 6); ng_set_value(w, S.speed); ng_pack(w, NG_TOP, NG_FILL_X, 0); ng_command(w, on_speed, NULL);
    w = ng_checkbutton(side, "Wireframe"); ng_pack(w, NG_TOP, NG_FILL_X, 0); ng_anchor(w, NG_W); ng_pad(w, 0, 6); ng_command(w, on_wire, NULL);
    l = ng_label(side, "Colour"); ng_set_font(l, NG_FONT_BOLD); ng_pack(l, NG_TOP, NG_FILL_X, 0); ng_anchor(l, NG_W);
    S.colors = ng_colorpicker(side); ng_colorpicker_set(S.colors, ng_hex(0x3B82F6)); ng_pack(S.colors, NG_TOP, NG_FILL_NONE, 0);
    ng_mainloop(app);
    ng_destroy(app);
    return 0;
}
