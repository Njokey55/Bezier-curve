/* ICS 2311 - Computer Graphics Group 1 - Question 2: 3D Bezier-Spline Curve in OpenGL */
#include <GL/glut.h>
#include <math.h>
#include <stdio.h>

/*3D Control points (P0..P3) P0 and P3 are endpoints; P1 and P2 are handles. */
float ctrlPoints3D[4][3] = {
    {-1.5f, -1.0f,  1.0f},   /* P0 */
    {-0.5f,  1.5f,  0.0f},   /* P1 */
    { 0.5f, -1.5f,  0.0f},   /* P2 */
    { 1.5f,  1.0f, -1.0f}    /* P3 */
};

#define NUM_STEPS 300   /* Curve resolution */

/* Mouse rotation state */
static float rotX = 20.0f, rotY = -30.0f;
static int lastX, lastY, mouseDown = 0;

/* drawString3D - renders a string at 3D world position (x, y, z) using a bitmap font. */
void drawString3D(float x, float y, float z, const char *str, void *font) {
    glRasterPos3f(x, y, z);
    while (*str)
        glutBitmapCharacter(font, *str++);
}

/*  drawAxesAndGrid - draws:
   - A flat grid on the XZ plane (y = -2.0)
   - Positive X, Y, Z axes with arrowheads
   - Axis name labels and tick labels  */
void drawAxesAndGrid() {
    float v;
    char label[16];
    float gridY  = -2.0f;   /* Grid sits at y = -2 (below the curve) */
    float gridMin = -2.0f;
    float gridMax =  2.0f;
    float gridStep = 0.5f;

    /* XZ grid floor */
    glColor3f(0.22f, 0.22f, 0.28f);
    glLineWidth(1.0f);
    glEnable(GL_LINE_STIPPLE);
    glLineStipple(1, 0x4444);
    glBegin(GL_LINES);
    for (v = gridMin; v <= gridMax + 0.001f; v += gridStep) {
        /* Lines parallel to Z (vary x, fix z=v) */
        glVertex3f(gridMin, gridY, v); glVertex3f(gridMax, gridY, v);
        /* Lines parallel to X (vary z, fix x=v) */
        glVertex3f(v, gridY, gridMin); glVertex3f(v, gridY, gridMax);
    }
    glEnd();
    glDisable(GL_LINE_STIPPLE);

    /* Solid X, Y, Z axes */
    glLineWidth(2.0f);
    glBegin(GL_LINES);
        glColor3f(1.0f, 0.3f, 0.3f);  /* X = red */
        glVertex3f(0, 0, 0); glVertex3f(2.2f, 0, 0);

        glColor3f(0.3f, 1.0f, 0.3f);  /* Y = green */
        glVertex3f(0, 0, 0); glVertex3f(0, 2.2f, 0);

        glColor3f(0.3f, 0.5f, 1.0f);  /* Z = blue */
        glVertex3f(0, 0, 0); glVertex3f(0, 0, 2.2f);
    glEnd();

    /* Axis name labels */
    glColor3f(1.0f, 0.5f, 0.5f);
    drawString3D(2.3f,  0.0f,  0.0f, "X", GLUT_BITMAP_HELVETICA_12);
    glColor3f(0.5f, 1.0f, 0.5f);
    drawString3D(0.0f,  2.3f,  0.0f, "Y", GLUT_BITMAP_HELVETICA_12);
    glColor3f(0.5f, 0.7f, 1.0f);
    drawString3D(0.0f,  0.0f,  2.3f, "Z", GLUT_BITMAP_HELVETICA_12);

    /* Tick marks and labels on each axis */
    glLineWidth(1.0f);
    for (v = -2.0f; v <= 2.0f + 0.001f; v += 1.0f) {
        if (fabsf(v) < 0.001f) continue;
        snprintf(label, sizeof(label), "%.0f", v);

        /* X-axis tick */
        glColor3f(1.0f, 0.5f, 0.5f);
        glBegin(GL_LINES);
            glVertex3f(v,  0.07f, 0); glVertex3f(v, -0.07f, 0);
        glEnd();
        if (v > 0) drawString3D(v - 0.05f, -0.20f, 0, label, GLUT_BITMAP_HELVETICA_10);

        /* Y-axis tick */
        glColor3f(0.5f, 1.0f, 0.5f);
        glBegin(GL_LINES);
            glVertex3f( 0.07f, v, 0); glVertex3f(-0.07f, v, 0);
        glEnd();
        if (v > 0) drawString3D(0.12f, v - 0.05f, 0, label, GLUT_BITMAP_HELVETICA_10);

        /* Z-axis tick */
        glColor3f(0.5f, 0.7f, 1.0f);
        glBegin(GL_LINES);
            glVertex3f(0,  0.07f, v); glVertex3f(0, -0.07f, v);
        glEnd();
        if (v > 0) drawString3D(0.12f, -0.20f, v, label, GLUT_BITMAP_HELVETICA_10);
    }
}

/*  bezierPoint3D - evaluates the cubic Bernstein polynomial at parameter t for 3D control points. */
void bezierPoint3D(float t, float *x, float *y, float *z) {
    float u = 1.0f - t;
    float b0 = u*u*u;
    float b1 = 3.0f*u*u*t;
    float b2 = 3.0f*u*t*t;
    float b3 = t*t*t;

    *x = b0*ctrlPoints3D[0][0] + b1*ctrlPoints3D[1][0]
       + b2*ctrlPoints3D[2][0] + b3*ctrlPoints3D[3][0];
    *y = b0*ctrlPoints3D[0][1] + b1*ctrlPoints3D[1][1]
       + b2*ctrlPoints3D[2][1] + b3*ctrlPoints3D[3][1];
    *z = b0*ctrlPoints3D[0][2] + b1*ctrlPoints3D[1][2]
       + b2*ctrlPoints3D[2][2] + b3*ctrlPoints3D[3][2];
}

/*  drawControlCage3D - dashed cage, spheres at each control point, and P0..P3 labels. */
void drawControlCage3D() {
    glColor3f(1.0f, 1.0f, 1.0f);
    glLineWidth(1.0f);
    glEnable(GL_LINE_STIPPLE);
    glLineStipple(1, 0xAAAA);
    glBegin(GL_LINE_STRIP);
    for (int i = 0; i < 4; i++)
        glVertex3f(ctrlPoints3D[i][0], ctrlPoints3D[i][1], ctrlPoints3D[i][2]);
    glEnd();
    glDisable(GL_LINE_STIPPLE);

    const char *lbl[] = {"P0", "P1", "P2", "P3"};
    for (int i = 0; i < 4; i++) {
        glPushMatrix();
            glTranslatef(ctrlPoints3D[i][0], ctrlPoints3D[i][1], ctrlPoints3D[i][2]);
            if (i == 0 || i == 3) {
                glColor3f(1.0f, 0.3f, 0.3f);  /* Red: endpoints */
            } else {
                glColor3f(0.2f, 0.9f, 0.2f);  /* Green: handles */
            }
            glutSolidSphere(0.07, 12, 12);
        glPopMatrix();

        /* Label next to each sphere */
        glColor3f(i==0||i==3 ? 1.0f : 0.4f,
                  i==0||i==3 ? 0.5f : 1.0f,
                  i==0||i==3 ? 0.5f : 0.4f);
        drawString3D(ctrlPoints3D[i][0] + 0.10f,
                     ctrlPoints3D[i][1] + 0.10f,
                     ctrlPoints3D[i][2],
                     lbl[i],
                     GLUT_BITMAP_HELVETICA_12);
    }
}

/* drawBezierCurve3D - samples the curve at NUM_STEPS intervals and draws it as a GL_LINE_STRIP. */
void drawBezierCurve3D() {
    float x, y, z;
    glColor3f(0.0f, 0.8f, 1.0f);  /* Cyan-blue */
    glLineWidth(3.0f);
    glBegin(GL_LINE_STRIP);
    for (int i = 0; i <= NUM_STEPS; i++) {
        bezierPoint3D((float)i / NUM_STEPS, &x, &y, &z);
        glVertex3f(x, y, z);
    }
    glEnd();
}

void display() {
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glLoadIdentity();

    gluLookAt(0, 0, 7,   /* Eye */
              0, 0, 0,   /* Target */
              0, 1, 0);  /* Up */

    /* Apply mouse rotation */
    glRotatef(rotX, 1, 0, 0);
    glRotatef(rotY, 0, 1, 0);

    drawAxesAndGrid();   /* Grid floor + labelled axes */
    drawControlCage3D(); /* Control cage + labels */
    drawBezierCurve3D(); /* The curve */

    glutSwapBuffers();
}

void reshape(int w, int h) {
    if (h == 0) h = 1;
    glViewport(0, 0, w, h);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluPerspective(45.0, (double)w / h, 0.1, 100.0);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
}

void mouseButton(int btn, int state, int x, int y) {
    if (btn == GLUT_LEFT_BUTTON) {
        mouseDown = (state == GLUT_DOWN);
        lastX = x; lastY = y;
    }
}

void mouseMotion(int x, int y) {
    if (mouseDown) {
        rotY += (x - lastX) * 0.5f;
        rotX += (y - lastY) * 0.5f;
        lastX = x; lastY = y;
        glutPostRedisplay();
    }
}

int main(int argc, char **argv) {
    printf("ICS 2311 - Group 1: 3D Bezier Curve\n");
    for (int i = 0; i < 4; i++)
        printf("  P%d = (%.2f, %.2f, %.2f)\n", i,
               ctrlPoints3D[i][0], ctrlPoints3D[i][1], ctrlPoints3D[i][2]);
    printf("Drag with left mouse button to rotate.\n");

    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB | GLUT_DEPTH);
    glutInitWindowSize(700, 700);
    glutInitWindowPosition(100, 100);
    glutCreateWindow("ICS 2311 Group 1 - 3D Bezier Curve");

    glClearColor(0.08f, 0.08f, 0.12f, 1.0f);
    glEnable(GL_DEPTH_TEST);

    glutDisplayFunc(display);
    glutReshapeFunc(reshape);
    glutMouseFunc(mouseButton);
    glutMotionFunc(mouseMotion);
    glutMainLoop();
    return 0;
}