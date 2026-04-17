/* ICS 2311 - Computer Graphics Group 1 - Question 2: 2D Bezier-Spline Curve in OpenGL */
#include <GL/glut.h>
#include <math.h>
#include <stdio.h>

/*  Control points for the cubic Bezier curve (P0..P3) P0 and P3 are interpolated endpoints. P1 and P2 are pull handles (not on the curve). */
float ctrlPoints[4][2] = {
    {-0.8f, -0.5f},   /* P0 - Start */
    {-0.3f,  0.8f},   /* P1 - Handle 1 */
    { 0.3f, -0.8f},   /* P2 - Handle 2 */
    { 0.8f,  0.5f}    /* P3 - End */
};

#define NUM_STEPS 200    /* Line segments approximating the curve */
#define GRID_STEP 0.2f   /* Grid spacing in world coordinates */
#define WORLD_MIN -1.0f
#define WORLD_MAX  1.0f

/* drawString - renders a C string at world (x, y) using a GLUT bitmap font. */
void drawString(float x, float y, const char *str, void *font) {
    glRasterPos2f(x, y);
    while (*str)
        glutBitmapCharacter(font, *str++);
}

/* drawGrid - grid lines, X/Y axes with arrowheads, tick marks, and numeric labels on both axes. */
void drawGrid() {
    float v;
    char label[16];

    /* Dotted minor grid lines */
    glColor3f(0.22f, 0.22f, 0.28f);
    glLineWidth(1.0f);
    glEnable(GL_LINE_STIPPLE);
    glLineStipple(1, 0x4444);
    glBegin(GL_LINES);
    for (v = WORLD_MIN; v <= WORLD_MAX + 0.001f; v += GRID_STEP) {
        glVertex2f(v, WORLD_MIN); glVertex2f(v, WORLD_MAX); /* vertical */
        glVertex2f(WORLD_MIN, v); glVertex2f(WORLD_MAX, v); /* horizontal */
    }
    glEnd();
    glDisable(GL_LINE_STIPPLE);

    /* Solid axes */
    glColor3f(0.65f, 0.65f, 0.65f);
    glLineWidth(1.8f);
    glBegin(GL_LINES);
        glVertex2f(WORLD_MIN, 0); glVertex2f(WORLD_MAX, 0); /* X */
        glVertex2f(0, WORLD_MIN); glVertex2f(0, WORLD_MAX); /* Y */
    glEnd();

    /* Arrowheads */
    glBegin(GL_TRIANGLES);
        glVertex2f(WORLD_MAX,          0);
        glVertex2f(WORLD_MAX - 0.05f,  0.025f);
        glVertex2f(WORLD_MAX - 0.05f, -0.025f);

        glVertex2f(0,        WORLD_MAX);
        glVertex2f(-0.025f,  WORLD_MAX - 0.05f);
        glVertex2f( 0.025f,  WORLD_MAX - 0.05f);
    glEnd();

    /* Axis name labels */
    glColor3f(0.95f, 0.95f, 0.95f);
    drawString(WORLD_MAX - 0.09f, -0.10f, "X", GLUT_BITMAP_HELVETICA_12);
    drawString(0.03f, WORLD_MAX - 0.08f,  "Y", GLUT_BITMAP_HELVETICA_12);

    /* Tick marks and numeric labels */
    glColor3f(0.50f, 0.50f, 0.55f);
    glLineWidth(1.0f);
    for (v = WORLD_MIN; v <= WORLD_MAX + 0.001f; v += GRID_STEP) {
        if (fabsf(v) < 0.001f) continue;

        /* X-axis ticks */
        glBegin(GL_LINES);
            glVertex2f(v,  0.018f); glVertex2f(v, -0.018f);
        glEnd();
        /* Y-axis ticks */
        glBegin(GL_LINES);
            glVertex2f( 0.018f, v); glVertex2f(-0.018f, v);
        glEnd();

        /* Labels at every other tick (0.4 apart) to avoid crowding */
        if (fabsf(fmodf(fabsf(v) + 0.001f, GRID_STEP * 2.0f)) < 0.015f) {
            snprintf(label, sizeof(label), "%.1f", v);
            drawString(v - 0.045f, -0.09f, label, GLUT_BITMAP_HELVETICA_10); /* X */
            drawString(0.025f, v - 0.02f,  label, GLUT_BITMAP_HELVETICA_10); /* Y */
        }
    }
    /* Origin */
    drawString(0.02f, -0.09f, "0", GLUT_BITMAP_HELVETICA_10);
}

/* bezierPoint2D - evaluates cubic Bernstein polynomial B(t) = (1-t)^3*P0 + 3(1-t)^2t*P1 + 3(1-t)t^2*P2 + t^3*P3 */
void bezierPoint2D(float t, float *x, float *y) {
    float u = 1.0f - t;
    float b0 = u*u*u;
    float b1 = 3.0f*u*u*t;
    float b2 = 3.0f*u*t*t;
    float b3 = t*t*t;

    *x = b0*ctrlPoints[0][0] + b1*ctrlPoints[1][0]
       + b2*ctrlPoints[2][0] + b3*ctrlPoints[3][0];
    *y = b0*ctrlPoints[0][1] + b1*ctrlPoints[1][1]
       + b2*ctrlPoints[2][1] + b3*ctrlPoints[3][1];
}

/* drawBezierCurve2D - samples 200 points on the curve and connects them with GL_LINE_STRIP. */
void drawBezierCurve2D() {
    float x, y;
    glColor3f(0.0f, 0.6f, 1.0f);
    glLineWidth(2.5f);
    glBegin(GL_LINE_STRIP);
    for (int i = 0; i <= NUM_STEPS; i++) {
        bezierPoint2D((float)i / NUM_STEPS, &x, &y);
        glVertex2f(x, y);
    }
    glEnd();
}

/* drawControlPolygon2D - dashed cage, coloured dots, and P0..P3 labels for each control point. */
void drawControlPolygon2D() {
    /* Dashed lines */
    glColor3f(0.60f, 0.60f, 0.60f);
    glLineWidth(1.0f);
    glEnable(GL_LINE_STIPPLE);
    glLineStipple(1, 0xAAAA);
    glBegin(GL_LINE_STRIP);
    for (int i = 0; i < 4; i++)
        glVertex2f(ctrlPoints[i][0], ctrlPoints[i][1]);
    glEnd();
    glDisable(GL_LINE_STIPPLE);

    /* Dots */
    glPointSize(9.0f);
    glBegin(GL_POINTS);
        glColor3f(1.0f, 0.3f, 0.3f);
        glVertex2f(ctrlPoints[0][0], ctrlPoints[0][1]);
        glVertex2f(ctrlPoints[3][0], ctrlPoints[3][1]);
        glColor3f(0.2f, 0.9f, 0.2f);
        glVertex2f(ctrlPoints[1][0], ctrlPoints[1][1]);
        glVertex2f(ctrlPoints[2][0], ctrlPoints[2][1]);
    glEnd();

    /* Labels */
    const char *lbl[] = {"P0", "P1", "P2", "P3"};
    for (int i = 0; i < 4; i++) {
        glColor3f(i==0||i==3 ? 1.0f : 0.4f,
                  i==0||i==3 ? 0.5f : 1.0f,
                  i==0||i==3 ? 0.5f : 0.4f);
        drawString(ctrlPoints[i][0] + 0.03f,
                   ctrlPoints[i][1] + 0.03f,
                   lbl[i],
                   GLUT_BITMAP_HELVETICA_12);
    }
}

void display() {
    glClear(GL_COLOR_BUFFER_BIT);
    drawGrid();
    drawControlPolygon2D();
    drawBezierCurve2D();
    glFlush();
}

void reshape(int w, int h) {
    glViewport(0, 0, w, h);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluOrtho2D(WORLD_MIN, WORLD_MAX, WORLD_MIN, WORLD_MAX);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
}

int main(int argc, char **argv) {
    printf("ICS 2311 - Group 1: 2D Bezier Curve\n");
    for (int i = 0; i < 4; i++)
        printf("  P%d = (%.2f, %.2f)\n", i, ctrlPoints[i][0], ctrlPoints[i][1]);

    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_SINGLE | GLUT_RGB);
    glutInitWindowSize(650, 650);
    glutInitWindowPosition(100, 100);
    glutCreateWindow("ICS 2311 Group 1 - 2D Bezier Curve");
    glClearColor(0.08f, 0.08f, 0.10f, 1.0f);
    glutDisplayFunc(display);
    glutReshapeFunc(reshape);
    glutMainLoop();
    return 0;
}