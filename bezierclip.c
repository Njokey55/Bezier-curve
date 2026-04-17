// bezier_clip.c

#include <GL/glut.h>
#include <stdio.h>
#include <math.h>

#define MAX_DEPTH 12
#define MAX_SEGMENTS 1024

typedef struct {
    float x, y;
} Point;

/* Bézier + De Casteljau */

void de_casteljau(Point p[4], float t, Point out[4]) {
    Point level1[3], level2[2], level3[1];

    for (int i = 0; i < 3; i++) {
        level1[i].x = (1 - t) * p[i].x + t * p[i + 1].x;
        level1[i].y = (1 - t) * p[i].y + t * p[i + 1].y;
    }

    for (int i = 0; i < 2; i++) {
        level2[i].x = (1 - t) * level1[i].x + t * level1[i + 1].x;
        level2[i].y = (1 - t) * level1[i].y + t * level1[i + 1].y;
    }

    level3[0].x = (1 - t) * level2[0].x + t * level2[1].x;
    level3[0].y = (1 - t) * level2[0].y + t * level2[1].y;

    out[0] = p[0];
    out[1] = level1[0];
    out[2] = level2[0];
    out[3] = level3[0];
}

void subdivide(Point p[4], Point left[4], Point right[4]) {
    Point lv1[3], lv2[2], lv3[1];

    de_casteljau(p, 0.5f, (Point[4]){0}); // not used directly

    // Level 1
    for (int i = 0; i < 3; i++) {
        lv1[i].x = (p[i].x + p[i + 1].x) * 0.5f;
        lv1[i].y = (p[i].y + p[i + 1].y) * 0.5f;
    }

    // Level 2
    for (int i = 0; i < 2; i++) {
        lv2[i].x = (lv1[i].x + lv1[i + 1].x) * 0.5f;
        lv2[i].y = (lv1[i].y + lv1[i + 1].y) * 0.5f;
    }

    // Level 3
    lv3[0].x = (lv2[0].x + lv2[1].x) * 0.5f;
    lv3[0].y = (lv2[0].y + lv2[1].y) * 0.5f;

    // Left curve
    left[0] = p[0];
    left[1] = lv1[0];
    left[2] = lv2[0];
    left[3] = lv3[0];

    // Right curve
    right[0] = lv3[0];
    right[1] = lv2[1];
    right[2] = lv1[2];
    right[3] = p[3];
}

/* Bounding box helpers */

void bbox(Point p[4], float *xmin, float *xmax, float *ymin, float *ymax) {
    *xmin = *xmax = p[0].x;
    *ymin = *ymax = p[0].y;

    for (int i = 1; i < 4; i++) {
        if (p[i].x < *xmin) *xmin = p[i].x;
        if (p[i].x > *xmax) *xmax = p[i].x;
        if (p[i].y < *ymin) *ymin = p[i].y;
        if (p[i].y > *ymax) *ymax = p[i].y;
    }
}

int outside(Point p[4], float xmin, float xmax, float ymin, float ymax) {
    float bx0, bx1, by0, by1;
    bbox(p, &bx0, &bx1, &by0, &by1);

    return (bx1 < xmin || bx0 > xmax || by1 < ymin || by0 > ymax);
}

int inside(Point p[4], float xmin, float xmax, float ymin, float ymax) {
    for (int i = 0; i < 4; i++) {
        if (p[i].x < xmin || p[i].x > xmax ||
            p[i].y < ymin || p[i].y > ymax)
            return 0;
    }
    return 1;
}

/* Clipping (recursive) */

Point segments[MAX_SEGMENTS][4];
int segmentCount = 0;

void clip(Point p[4], float xmin, float xmax, float ymin, float ymax, int depth) {

    if (segmentCount >= MAX_SEGMENTS) return;

    if (outside(p, xmin, xmax, ymin, ymax))
        return;

    if (inside(p, xmin, xmax, ymin, ymax)) {
        for (int i = 0; i < 4; i++)
            segments[segmentCount][i] = p[i];
        segmentCount++;
        return;
    }

    if (depth >= MAX_DEPTH) {
        segments[segmentCount][0] = p[0];
        segments[segmentCount][1] = p[1];
        segments[segmentCount][2] = p[2];
        segments[segmentCount][3] = p[3];
        segmentCount++;
        return;
    }

    Point left[4], right[4];
    subdivide(p, left, right);

    clip(left, xmin, xmax, ymin, ymax, depth + 1);
    clip(right, xmin, xmax, ymin, ymax, depth + 1);
}

/* Sampling for drawing */

void sample(Point p[4], float t, float *x, float *y) {
    Point level1[3], level2[2], level3[1];

    for (int i = 0; i < 3; i++) {
        level1[i].x = (1 - t) * p[i].x + t * p[i + 1].x;
        level1[i].y = (1 - t) * p[i].y + t * p[i + 1].y;
    }

    for (int i = 0; i < 2; i++) {
        level2[i].x = (1 - t) * level1[i].x + t * level1[i + 1].x;
        level2[i].y = (1 - t) * level1[i].y + t * level1[i + 1].y;
    }

    level3[0].x = (1 - t) * level2[0].x + t * level2[1].x;
    level3[0].y = (1 - t) * level2[0].y + t * level2[1].y;

    *x = level3[0].x;
    *y = level3[0].y;
}

void drawCurve(Point p[4], float r, float g, float b, float width) {
    glColor3f(r, g, b);
    glLineWidth(width);

    glBegin(GL_LINE_STRIP);
    for (int i = 0; i <= 100; i++) {
        float t = (float)i / 100.0f;
        float x, y;
        sample(p, t, &x, &y);
        glVertex2f(x, y);
    }
    glEnd();
}

/* Scene */

Point control[4] = {
    {-1.5f, 0.5f},
    {0.5f, 3.5f},
    {3.5f, -1.5f},
    {5.0f, 2.0f}
};

float rectMinX = 0.0f, rectMaxX = 3.0f;
float rectMinY = 0.0f, rectMaxY = 2.5f;

void display() {
    glClear(GL_COLOR_BUFFER_BIT);

    segmentCount = 0;
    clip(control, rectMinX, rectMaxX, rectMinY, rectMaxY, 0);

    /* Original curve (faded) */
    drawCurve(control, 0.3f, 0.7f, 1.0f, 1.5f);

    /* Clipped segments */
    for (int i = 0; i < segmentCount; i++) {
        drawCurve(segments[i], 0.6f, 1.0f, 0.6f, 3.0f);
    }

    /* Control polygon */
    glColor3f(1.0f, 0.4f, 0.2f);
    glLineWidth(1.5f);
    glBegin(GL_LINE_STRIP);
    for (int i = 0; i < 4; i++)
        glVertex2f(control[i].x, control[i].y);
    glEnd();

    glPointSize(6);
    glBegin(GL_POINTS);
    for (int i = 0; i < 4; i++)
        glVertex2f(control[i].x, control[i].y);
    glEnd();

    /* Clipping rectangle */
    glColor3f(0.9f, 0.8f, 0.3f);
    glLineWidth(2);
    glBegin(GL_LINE_LOOP);
        glVertex2f(rectMinX, rectMinY);
        glVertex2f(rectMaxX, rectMinY);
        glVertex2f(rectMaxX, rectMaxY);
        glVertex2f(rectMinX, rectMaxY);
    glEnd();

    glutSwapBuffers();
}

/* Setup */

void init() {
    glClearColor(0.05f, 0.05f, 0.1f, 1.0f);

    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluOrtho2D(-2, 5.5, -2, 4);
}

int main(int argc, char** argv) {
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB);
    glutInitWindowSize(900, 500);
    glutCreateWindow("Bezier Clipping (De Casteljau)");

    init();

    glutDisplayFunc(display);

    glutMainLoop();
    return 0;
}