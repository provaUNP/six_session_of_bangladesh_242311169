#ifdef __APPLE__
#include <GLUT/glut.h>
#else
#include <GL/freeglut.h>
#endif
#include <cmath>
#include <cstdlib>

const int W = 900, H = 480, HZ = 250;

struct V { float r, g, b; };
V HX(int h) { return { ((h >> 16) & 255) / 255.f, ((h >> 8) & 255) / 255.f, (h & 255) / 255.f }; }

struct Season { V skyT, skyB, gr, fd, tr, wa, sun; int w; };

Season S[6];
const char* NAMES[6] = { "Grishmo", "Borsha", "Shorot", "Hemonto", "Sheet", "Boshonto" };

int cur = 0, from = 0;
float mixv = 1, T = 0, autoTimer = 0;
bool autoOn = true;
int lastMs = 0;

struct Pt { float x, y, s; };
Pt P[120];

void initSeasons() {
    S[0] = { HX(0xf6d27a), HX(0xfff3c4), HX(0xa9a84a), HX(0x9b7a45), HX(0x6e8a2f), HX(0x8fb5a8), HX(0xfff6c0), 0 };
    S[1] = { HX(0x4b5a68), HX(0x8d9ba5), HX(0x3f7a3f), HX(0x6f8a6a), HX(0x2c5f33), HX(0x5d7f8c), HX(0xaab4ba), 1 };
    S[2] = { HX(0x7ab8e6), HX(0xe4f3fb), HX(0x7fb350), HX(0x6aa545), HX(0x4f9a45), HX(0x7fc0dc), HX(0xffffff), 2 };
    S[3] = { HX(0xe9c88d), HX(0xf7e9cf), HX(0xd1ab3d), HX(0xc9a53c), HX(0xa98a2b), HX(0xa9b9a4), HX(0xffe3a0), 3 };
    S[4] = { HX(0xb9c4cc), HX(0xe6ebee), HX(0x8a9a6c), HX(0x8fa04f), HX(0x6a5f47), HX(0x9fb0b6), HX(0xf1f1f1), 4 };
    S[5] = { HX(0xf3b8a4), HX(0xfde8d6), HX(0x6fb04a), HX(0x76ae4c), HX(0xd6452f), HX(0x8cc3cf), HX(0xfff0c8), 5 };
}

V M(V Season::*p) {
    V a = S[from].*p, b = S[cur].*p;
    return { a.r + (b.r - a.r) * mixv, a.g + (b.g - a.g) * mixv, a.b + (b.b - a.b) * mixv };
}

int K() { return mixv < 0.5f ? from : cur; }
float F(int n) { return cur == n ? mixv : (from == n ? 1 - mixv : 0); }
void col(V c, float a = 1) { glColor4f(c.r, c.g, c.b, a); }

void rect(float x, float y, float w, float h) {
    glBegin(GL_QUADS);
    glVertex2f(x, y); glVertex2f(x + w, y); glVertex2f(x + w, y + h); glVertex2f(x, y + h);
    glEnd();
}

void tri(float x1, float y1, float x2, float y2, float x3, float y3) {
    glBegin(GL_TRIANGLES);
    glVertex2f(x1, y1); glVertex2f(x2, y2); glVertex2f(x3, y3);
    glEnd();
}

void ell(float x, float y, float rx, float ry, float rot = 0) {
    float c = cosf(rot), s = sinf(rot);
    glBegin(GL_TRIANGLE_FAN);
    glVertex2f(x, y);
    for (int i = 0; i <= 24; i++) {
        float a = i * 6.2831853f / 24;
        float px = cosf(a) * rx, py = sinf(a) * ry;
        glVertex2f(x + px * c - py * s, y + px * s + py * c);
    }
    glEnd();
}

void ln(float x1, float y1, float x2, float y2, float w) {
    glLineWidth(w);
    glBegin(GL_LINES);
    glVertex2f(x1, y1); glVertex2f(x2, y2);
    glEnd();
}

void qp(float u, float x0, float y0, float cx, float cy, float x1, float y1, float& ox, float& oy) {
    float a = 1 - u;
    ox = a * a * x0 + 2 * a * u * cx + u * u * x1;
    oy = a * a * y0 + 2 * a * u * cy + u * u * y1;
}

void qc(float x0, float y0, float cx, float cy, float x1, float y1, float w) {
    glLineWidth(w);
    glBegin(GL_LINE_STRIP);
    for (int i = 0; i <= 14; i++) {
        float px, py;
        qp(i / 14.f, x0, y0, cx, cy, x1, y1, px, py);
        glVertex2f(px, py);
    }
    glEnd();
}

void bz(float x0, float y0, float c1x, float c1y, float c2x, float c2y, float x1, float y1, float* xs, float* ys, int n) {
    for (int i = 0; i <= n; i++) {
        float u = i / (float)n, a = 1 - u;
        xs[i] = a * a * a * x0 + 3 * a * a * u * c1x + 3 * a * u * u * c2x + u * u * u * x1;
        ys[i] = a * a * a * y0 + 3 * a * a * u * c1y + 3 * a * u * u * c2y + u * u * u * y1;
    }
}

void river() {
    float tx[41], ty[41], bx[41], by[41];
    bz(0, 300, 250, 285, 500, 330, W, 300, tx, ty, 40);
    bz(0, 360, 250, 335, 500, 385, W, 355, bx, by, 40);
    col(M(&Season::wa));
    glBegin(GL_TRIANGLE_STRIP);
    for (int i = 0; i <= 40; i++) { glVertex2f(tx[i], ty[i]); glVertex2f(bx[i], by[i]); }
    glEnd();
    glColor4f(1, 1, 1, 0.35f);
    for (int i = 0; i < 5; i++) {
        float x = 80 + i * 170, y = 336 + sinf((float)i) * 10;
        ln(x, y + sinf(T / 500 + i) * 2, x + 50, y + sinf(T / 500 + i + 1) * 2, 2);
    }
}

void boat(float x, float y) {
    glColor3f(0.23f, 0.17f, 0.10f);
    glBegin(GL_TRIANGLE_FAN);
    glVertex2f(x, y - 11);
    float px, py;
    for (int i = 0; i <= 14; i++) {
        qp(i / 14.f, x - 50, y - 8, x, y + 18, x + 50, y - 8, px, py);
        glVertex2f(px, py);
    }
    glVertex2f(x + 40, y - 14); glVertex2f(x - 40, y - 14);
    glEnd();
    glColor3f(0.91f, 0.89f, 0.81f);
    tri(x, y - 14, x, y - 62, x + 30, y - 14);
}

void hut(float x, float y) {
    glColor3f(0.54f, 0.42f, 0.27f); rect(x, y - 34, 70, 34);
    glColor3f(0.79f, 0.66f, 0.36f); tri(x - 10, y - 34, x + 35, y - 70, x + 80, y - 34);
    glColor3f(0.23f, 0.17f, 0.10f); rect(x + 28, y - 22, 14, 22);
}

void tree(float x, float y, float s, int k) {
    glColor3f(0.35f, 0.27f, 0.19f); rect(x - 4 * s, y - 50 * s, 8 * s, 50 * s);
    col(M(&Season::tr));
    float o[4][2] = { {0, -70}, {-22, -52}, {22, -52}, {0, -48} };
    for (int i = 0; i < 4; i++) ell(x + o[i][0] * s, y + o[i][1] * s, 24 * s, 24 * s);
    if (k == 0 || k == 1) {
        if (k == 0) glColor3f(0.96f, 0.60f, 0.14f); else glColor3f(0.95f, 0.82f, 0.24f);
        float f[5][2] = { {-14, -58}, {10, -74}, {20, -48}, {-26, -46}, {2, -52} };
        for (int i = 0; i < 5; i++) ell(x + f[i][0] * s, y + f[i][1] * s, 3.5f * s, 3.5f * s);
    }
}

void farmer(float x, float y, int pose, V hat, float sc) {
    glPushMatrix();
    glTranslatef(x, y, 0);
    glScalef(sc, sc, 1);
    float sw = sinf(T / 300);
    glColor3f(0.42f, 0.26f, 0.15f);
    ln(-4, 0, -3, -20, 5); ln(4, 0, 3, -20, 5);
    glColor3f(0.91f, 0.89f, 0.82f);
    float hx = 0, hy = -52;
    if (pose == 1) {
        ln(0, -20, 16, -34, 8);
        hx = 22; hy = -38;
        glColor3f(0.42f, 0.26f, 0.15f);
        ln(14, -34, 28 + sw * 3, -12, 4);
    } else {
        ln(0, -20, 0, -44, 8);
        glColor3f(0.42f, 0.26f, 0.15f);
        if (pose == 2) {
            ln(0, -40, 14, -28 + sw * 6, 4);
            glColor3f(0.8f, 0.8f, 0.8f);
            qc(14, -28 + sw * 6, 26, -30 + sw * 6, 22, -38 + sw * 6, 2);
        } else if (pose == 3) {
            ln(0, -40, 10, -48, 4);
            glColor3f(0.85f, 0.73f, 0.23f);
            ln(-12, -54, 16, -60, 7);
        } else {
            ln(0, -40, 8, -30 + sw * 3, 4);
        }
    }
    glColor3f(0.42f, 0.26f, 0.15f); ell(hx, hy, 6, 6);
    col(hat); tri(hx - 12, hy - 2, hx, hy - 16, hx + 12, hy - 2);
    glPopMatrix();
}

void ox(float x, float y) {
    float s = sinf(T / 200) * 3;
    glColor3f(0.48f, 0.35f, 0.23f);
    ell(x, y - 26, 26, 13);
    ell(x + 30, y - 30, 9, 9);
    ln(x - 16, y - 18, x - 16 + s, y, 4); ln(x - 6, y - 16, x - 6 - s, y, 4);
    ln(x + 12, y - 16, x + 12 + s, y, 4); ln(x + 22, y - 18, x + 22 - s, y, 4);
    glColor3f(0.29f, 0.23f, 0.16f);
    ln(x - 24, y - 24, x - 64, y - 14, 2);
}

void palm(float x, float y, float h, int k) {
    glColor3f(0.42f, 0.35f, 0.25f);
    qc(x, y, x + 10, y - h / 2, x + 4, y - h, 7);
    glColor4f(0, 0, 0, 0.28f);
    int n = (int)(h / 8);
    for (int i = 1; i < n; i++) {
        float px, py;
        qp(i / (float)n, x, y, x + 10, y - h / 2, x + 4, y - h, px, py);
        ln(px - 3, py, px + 3, py - 3, 1);
    }
    float tx = x + 4, ty = y - h;
    glColor3f(0.25f, 0.48f, 0.23f);
    for (int i = 0; i < 8; i++) {
        float a = -3.14159265f + i * 3.14159265f / 7;
        qc(tx, ty, tx + cosf(a) * 22, ty + sinf(a) * 26 - 6,
           tx + cosf(a) * 38, ty + 16 + sinf(a) * 6 + sinf(T / 900 + i) * 1.5f, 3);
    }
    if (k == 4) {
        glColor3f(0.63f, 0.32f, 0.18f); ell(tx + 7, ty + 12, 6, 8);
        float px, py;
        qp(0.55f, x, y, x + 10, y - h / 2, x + 4, y - h, px, py);
        farmer(px + 8, py + 22, 0, HX(0xd9c27a), 0.7f);
    }
}

void field(int k) {
    col(M(&Season::fd)); rect(0, 372, W, 108);
    for (int r = 0; r < 6; r++) {
        float y = 384 + r * 17;
        for (int xi = (r % 2) * 8; xi < W; xi += 16) {
            float x = (float)xi, sw = sinf(T / 600 + x / 40 + r) * 2;
            if (k == 0) {
                glColor4f(0.35f, 0.24f, 0.12f, 0.35f); rect(x, y, 10, 2);
            } else if (k == 1) {
                glColor3f(0.25f, 0.56f, 0.25f); rect(x, y - 6, 2, 7);
            } else if (k == 2) {
                glColor3f(0.31f, 0.60f, 0.23f); ln(x, y + 4, x + sw, y - 14, 2);
            } else if (k == 3) {
                glColor3f(0.88f, 0.71f, 0.18f); qc(x, y + 4, x + sw, y - 12, x + sw + 5, y - 12, 2);
            } else if (k == 4) {
                if (xi % 32) glColor3f(0.95f, 0.82f, 0.20f); else glColor3f(0.42f, 0.56f, 0.23f);
                rect(x + sw / 2, y - 9, 4, 4); rect(x, y - 5, 1, 7);
            } else {
                glColor3f(0.48f, 0.76f, 0.29f); ln(x, y + 4, x + sw, y - 9, 2);
                if (xi % 64 == 0) { glColor3f(0.84f, 0.27f, 0.18f); rect(x + sw, y - 11, 3, 3); }
            }
        }
    }
    if (k == 1) { glColor4f(0.59f, 0.75f, 0.82f, 0.35f); rect(0, 372, W, 108); }
    if (k == 3) {
        glColor3f(0.85f, 0.73f, 0.23f);
        for (int i = 0; i < 5; i++) { float x = 130.f + i * 150; tri(x - 12, 452, x, 424, x + 12, 452); }
    }
}

void farmers(int k) {
    float px = 60 + fmodf(T / 35, 760);
    V straw = HX(0xd9c27a), tok = HX(0xc9a85b);
    if (k == 0) { ox(px + 70, 448); farmer(px, 452, 0, straw, 1); }
    if (k == 1) { farmer(200, 440, 1, tok, 1); farmer(500, 458, 1, tok, 1); farmer(720, 444, 1, tok, 1); }
    if (k == 2) { farmer(220, 442, 0, straw, 1); farmer(560, 456, 1, straw, 1); }
    if (k == 3) { farmer(260, 444, 2, straw, 1); farmer(600, 458, 2, straw, 1); }
    if (k == 4) { farmer(300, 450, 1, straw, 1); }
    if (k == 5) { farmer(860 - fmodf(T / 45, 820), 452, 3, straw, 1); }
}

void weather() {
    int w = S[cur].w;
    if (w == 1) {
        glColor4f(0.86f, 0.90f, 0.94f, 0.6f * mixv);
        for (int i = 0; i < 120; i++) ln(P[i].x, P[i].y, P[i].x - 4, P[i].y + 14, 1.2f);
    }
    if (w == 2) {
        glColor4f(1, 1, 1, 0.9f * mixv);
        for (int i = 0; i < 50; i++) ell(P[i].x, P[i].y, 1.6f * P[i].s, 1.6f * P[i].s);
    }
    if (w == 5) {
        glColor4f(0.86f, 0.24f, 0.16f, 0.9f * mixv);
        for (int i = 0; i < 50; i++) ell(P[i].x, P[i].y, 4 * P[i].s, 2 * P[i].s, P[i].y / 30);
    }
    if (w == 0) {
        glColor4f(1, 0.94f, 0.67f, 0.5f * mixv);
        for (int i = 0; i < 12; i++) {
            float a = i / 12.f * 6.28f + T / 3000;
            ln(740 + cosf(a) * 44, 80 + sinf(a) * 44, 740 + cosf(a) * 62, 80 + sinf(a) * 62, 3);
        }
    }
}

void display() {
    glClear(GL_COLOR_BUFFER_BIT);
    int k = K();

    V t0 = M(&Season::skyT), t1 = M(&Season::skyB);
    glBegin(GL_QUADS);
    col(t0); glVertex2f(0, 0); glVertex2f(W, 0);
    col(t1); glVertex2f(W, HZ); glVertex2f(0, HZ);
    glEnd();

    col(M(&Season::sun)); ell(740, 80, 34, 34);

    float dark = F(1);
    if (dark > 0) {
        glColor4f(0.16f, 0.19f, 0.23f, 0.55f * dark);
        for (int i = 0; i < 6; i++) ell(80 + i * 150 + sinf(T / 900 + i) * 20, 60.f + (i % 2) * 30, 110, 38);
    } else {
        glColor4f(1, 1, 1, 0.75f);
        for (int i = 0; i < 3; i++) {
            float x = fmodf(T / 60 + i * 320, 1100) - 100;
            ell(x, 50.f + i * 30, 70, 20);
            ell(x + 40, 56.f + i * 30, 50, 16);
        }
    }

    col(M(&Season::gr)); rect(0, HZ, W, H - HZ);
    river();
    boat(430 + sinf(T / 1800) * 20, 348);
    hut(60, 296); hut(520, 290);
    tree(200, 292, 0.9f, k); tree(420, 288, 0.8f, k); tree(650, 294, 1, k); tree(20, 300, 1, k);
    palm(740, 302, 110, k); palm(805, 300, 95, k);

    if (k == 2) {
        glColor3f(1, 1, 1);
        for (int i = 0; i < 10; i++) {
            float x = 15.f + i * 92;
            qc(x, 366, x + sinf(T / 700 + i) * 6, 340, x + 8, 332, 3);
        }
    }

    field(k);
    farmers(k);
    weather();

    glColor4f(1, 1, 1, 0.30f * F(4)); rect(0, HZ - 30, W, 150);
    glColor4f(1, 1, 1, 0.22f * F(3)); rect(0, HZ - 20, W, 120);

    glutSwapBuffers();
}

void setSeason(int i) {
    from = cur;
    cur = (i + 6) % 6;
    mixv = 0;
    glutSetWindowTitle(NAMES[cur]);
}

void tick(int) {
    int now = glutGet(GLUT_ELAPSED_TIME);
    float dt = (float)(now - lastMs);
    lastMs = now;
    T = (float)now;
    if (mixv < 1) { mixv += dt / 1500; if (mixv > 1) mixv = 1; }
    int w = S[cur].w;
    for (int i = 0; i < 120; i++) {
        float sp = (w == 1) ? 9.f : (w == 5 ? 0.9f : 0.5f);
        P[i].y += sp * P[i].s * (dt / 16);
        P[i].x += (w == 5 || w == 2) ? sinf(T / 600 + P[i].y) * 0.6f : -0.5f;
        if (P[i].y > H) { P[i].y = -5; P[i].x = (float)(rand() % W); }
        if (P[i].x < 0) P[i].x = W;
    }
    if (autoOn) {
        autoTimer += dt;
        if (autoTimer > 7000) { autoTimer = 0; setSeason(cur + 1); }
    }
    glutPostRedisplay();
    glutTimerFunc(16, tick, 0);
}

void keyboard(unsigned char key, int, int) {
    if (key == 27) exit(0);
    if (key == ' ') autoOn = !autoOn;
    if (key >= '1' && key <= '6') { autoOn = false; setSeason(key - '1'); }
}

void special(int key, int, int) {
    if (key == GLUT_KEY_RIGHT) { autoOn = false; setSeason(cur + 1); }
    if (key == GLUT_KEY_LEFT) { autoOn = false; setSeason(cur - 1); }
}

void reshape(int w, int h) {
    glViewport(0, 0, w, h);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluOrtho2D(0, W, H, 0);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
}

int main(int argc, char** argv) {
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB);
    glutInitWindowSize(W, H);
    glutCreateWindow(NAMES[0]);
    initSeasons();
    for (int i = 0; i < 120; i++) P[i] = { (float)(rand() % W), (float)(rand() % H), (rand() % 100) / 100.f + 0.5f };
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glEnable(GL_LINE_SMOOTH);
    glutDisplayFunc(display);
    glutReshapeFunc(reshape);
    glutKeyboardFunc(keyboard);
    glutSpecialFunc(special);
    lastMs = glutGet(GLUT_ELAPSED_TIME);
    glutTimerFunc(16, tick, 0);
    glutMainLoop();
    return 0;
}
