#include <GL/gl.h>
#include <GL/glut.h>
#include <math.h>
#include <stdlib.h>
#include <stdio.h>
#include <iostream>
using namespace std;

const float PI = 3.14159265358979323846f;

// ════════════════════════════════════════════════════════
// MERGED SCENE FILE
// Scene 1 (Farhad) : Press '1' to switch
// Scene 2 (SAKIB)  : Press '2' to switch
// Scene 3 (Sabbir) : Press '3' to switch
// TAB key also cycles through scenes
// ════════════════════════════════════════════════════════

int currentScene = 1;   // Active scene (1, 2, or 3)


// ============================
// SCENE 1 (FARHAD)
// ============================
bool isNight_S = false;
bool Rain_Sday_S = false;

float cloudSS = 0;
float cloudSS2 = 0;
float bus1X = -350;
float bus2X = -1400;
float busSpeed = 2;
float wheelAngle = 0;

// Separate control variables for each vehicle
bool bus1Moving = true;     // College bus movement
bool bus2Moving = true;     // School bus movement
bool pajeroMoving = true;   // Pajero movement

// Boarding state: whether students boarded after the bus stops
bool collegeBoarded = false;  // Have college students boarded bus 1?
bool schoolBoarded  = false;  // Have school students boarded bus 2?

float Plane_SX = 1200.0f;

// Tree transformation variables
float treeScale = 1.0f;       // For scaling the tree
float treeRotAngle = 0.0f;    // For rotating the tree (wind effect)
float treeTransY = 0.0f;      // For moving the tree up and down

// 3D Building rotation
float building3DRot = 0.0f;

// Pajero car variables
float pajeroX = -300.0f;       // Pajero car X position
float pajeroSpeed = 1.5f;      // Pajero speed

// Horn variables
bool hornActive = false;       // Whether the horn is active
int hornFrames = 0;            // How many frames the horn plays (animation duration)

// Nuha car (white, runs only at night)
float nuhaX = -700.0f;
float nuhaSpeed = 1.8f;

// Volvo XC40 car (red, runs during day and night)
float volvoX = -1100.0f;
float volvoSpeed = 2.2f;

// ✅ Bangladesh Flag wave animation
float flagWave = 0.0f;          // Phase angle for flag waving

// ════════════════════════════════════════════════════════
// ✅ 1. DDA LINE ALGORITHM
// DDA (Digital Differential Analyzer) for drawing straight lines
// Draws a pixel-by-pixel line between two points
// ════════════════════════════════════════════════════════
void DDA_Line(int x1, int y1, int x2, int y2, float r, float g, float b)
{
    glColor3f(r, g, b);
    glPointSize(2.0f);

    int dx = x2 - x1;                                  // X-direction difference
    int dy = y2 - y1;                                  // Y-direction difference
    int steps = abs(dx) > abs(dy) ? abs(dx) : abs(dy); // Use the larger axis as the step count
    if (steps == 0)
    {
        glBegin(GL_POINTS);
        glVertex2i(x1, y1);
        glEnd();
        return;
    }

    float xInc = (float)dx / steps;                    // X increment per step
    float yInc = (float)dy / steps;                    // Y increment per step

    float x = x1, y = y1;
    glBegin(GL_POINTS);
    for (int i = 0; i <= steps; i++)
    {
        glVertex2f(round(x), round(y));   // Plot each pixel
        x += xInc;                         // X increment
        y += yInc;                         // Y increment
    }
    glEnd();
}

// ════════════════════════════════════════════════════════
// ✅ 2. MID-POINT LINE ALGORITHM
// Draws a line using Bresenham-style integer arithmetic
// The decision parameter chooses the next pixel
// ════════════════════════════════════════════════════════
void MidPoint_Line(int x1, int y1, int x2, int y2, float r, float g, float b)
{
    glColor3f(r, g, b);
    glPointSize(2.0f);

    int dx = abs(x2 - x1);                // Absolute X difference
    int dy = abs(y2 - y1);                // Absolute Y difference
    int sx = (x1 < x2) ? 1 : -1;          // X direction (left/right)
    int sy = (y1 < y2) ? 1 : -1;          // Y direction (up/down)
    int err = dx - dy;                    // Initial decision parameter

    glBegin(GL_POINTS);
    while (true)
    {
        glVertex2i(x1, y1);               // Current pixel plot
        if (x1 == x2 && y1 == y2) break;  // Stop after reaching the end point
        int e2 = 2 * err;
        if (e2 > -dy)
        {
            err -= dy;    // Step in the X direction
            x1 += sx;
        }
        if (e2 <  dx)
        {
            err += dx;    // Step in the Y direction
            y1 += sy;
        }
    }
    glEnd();
}

// ════════════════════════════════════════════════════════
// ✅ 3. MID-POINT CIRCLE ALGORITHM
// Draws a circle using 8-way symmetry
// Calculate one octant and mirror it in eight directions
// ════════════════════════════════════════════════════════
void MidPoint_Circle(int cx, int cy, int radius, float r, float g, float b)
{
    glColor3f(r, g, b);
    glPointSize(2.0f);

    int x = 0, y = radius;
    int p = 1 - radius;                   // Initial decision parameter

    glBegin(GL_POINTS);
    while (x <= y)
    {
        // Plot eight symmetric points together (8-way symmetry)
        glVertex2i(cx+x, cy+y);
        glVertex2i(cx-x, cy+y);
        glVertex2i(cx+x, cy-y);
        glVertex2i(cx-x, cy-y);
        glVertex2i(cx+y, cy+x);
        glVertex2i(cx-y, cy+x);
        glVertex2i(cx+y, cy-x);
        glVertex2i(cx-y, cy-x);

        x++;
        if (p < 0)
            p += 2*x + 1;                 // Move east (decision < 0)
        else
        {
            y--;
            p += 2*(x-y) + 1;             // Move south-east (decision >= 0)
        }
    }
    glEnd();
}

// ════════════════════════════════════════════════════════
// ✅ 4. COHEN-SUTHERLAND LINE CLIPPING
// Clips the part outside the viewport and shows only the inside part
// Uses region codes to identify the point region
// ════════════════════════════════════════════════════════
// Clipping window boundary over the school area
const int CLIP_LEFT   = 400;
const int CLIP_RIGHT  = 700;
const int CLIP_BOTTOM = 145;
const int CLIP_TOP    = 360;

// Region codes (4-bit binary)
const int INSIDE = 0;     // 0000
const int LEFT_C = 1;     // 0001
const int RIGHT_C = 2;    // 0010
const int BOTTOM_C = 4;   // 0100
const int TOP_C = 8;      // 1000

// Calculate the region code for a point
int computeCode(float x, float y)
{
    int code = INSIDE;
    if      (x < CLIP_LEFT)   code |= LEFT_C;     // Point is left of the window
    else if (x > CLIP_RIGHT)  code |= RIGHT_C;    // Point is right of the window
    if      (y < CLIP_BOTTOM) code |= BOTTOM_C;   // Point is below the window
    else if (y > CLIP_TOP)    code |= TOP_C;      // Point is above the window
    return code;
}

void CohenSutherland_Clip(float x1, float y1, float x2, float y2,
                          float r, float g, float b)
{
    int code1 = computeCode(x1, y1);      // First endpoint code
    int code2 = computeCode(x2, y2);      // Second endpoint code
    bool accept = false;

    while (true)
    {
        if (!(code1 | code2))             // Both endpoints are inside, so accept
        {
            accept = true;
            break;
        }
        else if (code1 & code2)           // Both endpoints share the same outside region, so reject
        {
            break;
        }
        else
        {
            // Partially outside, so calculate the intersection
            float x, y;
            int codeOut = code1 ? code1 : code2;

            // Find which boundary is intersected
            if      (codeOut & TOP_C)
            {
                x = x1 + (x2-x1)*(CLIP_TOP-y1)/(y2-y1);
                y = CLIP_TOP;
            }
            else if (codeOut & BOTTOM_C)
            {
                x = x1 + (x2-x1)*(CLIP_BOTTOM-y1)/(y2-y1);
                y = CLIP_BOTTOM;
            }
            else if (codeOut & RIGHT_C)
            {
                y = y1 + (y2-y1)*(CLIP_RIGHT-x1)/(x2-x1);
                x = CLIP_RIGHT;
            }
            else
            {
                y = y1 + (y2-y1)*(CLIP_LEFT-x1)/(x2-x1);
                x = CLIP_LEFT;
            }

            // Replace the outside point with the intersection point
            if (codeOut == code1)
            {
                x1=x;
                y1=y;
                code1=computeCode(x1,y1);
            }
            else
            {
                x2=x;
                y2=y;
                code2=computeCode(x2,y2);
            }
        }
    }

    // Draw the clipping window border in cyan
    glColor3f(0.0f, 1.0f, 1.0f);
    glLineWidth(2.0f);
    glBegin(GL_LINE_LOOP);
    glVertex2i(CLIP_LEFT,  CLIP_BOTTOM);
    glVertex2i(CLIP_RIGHT, CLIP_BOTTOM);
    glVertex2i(CLIP_RIGHT, CLIP_TOP);
    glVertex2i(CLIP_LEFT,  CLIP_TOP);
    glEnd();

    if (accept)
    {
        // Draw the clipped accepted line
        glColor3f(r, g, b);
        glLineWidth(3.0f);
        glBegin(GL_LINES);
        glVertex2f(x1, y1);
        glVertex2f(x2, y2);
        glEnd();
        glLineWidth(1.0f);
    }
}

// ════════════════════════════════════════════════════════
// 5. 3D OBJECT - School building is rendered as a 3D object
// Pseudo-3D projection: front face + offset back face + connecting edges
// A rotating 3D box is placed on the school roof
// ════════════════════════════════════════════════════════
void draw3D_SchoolBox()
{
    glPushMatrix();

    // Position on the school roof
    glTranslatef(550, 380, 0);
    glRotatef(building3DRot, 0, 0, 1);   // Small rotation for animation

    float s = 25;        // half-size of front face
    float o = 15;        // depth offset (3D illusion)

    // Back face for showing depth
    if (isNight_S) glColor3ub(80, 30, 8);
    else           glColor3ub(180, 90, 20);
    glBegin(GL_QUADS);
    glVertex2f(-s+o,  s+o);
    glVertex2f( s+o,  s+o);
    glVertex2f( s+o, -s+o);
    glVertex2f(-s+o, -s+o);
    glEnd();

    // Top face drawn as a parallelogram
    if (isNight_S) glColor3ub(120, 60, 15);
    else           glColor3ub(220, 110, 30);
    glBegin(GL_QUADS);
    glVertex2f(-s,    s);
    glVertex2f( s,    s);
    glVertex2f( s+o,  s+o);
    glVertex2f(-s+o,  s+o);
    glEnd();

    // ✅ Right side face
    if (isNight_S) glColor3ub(100, 45, 12);
    else           glColor3ub(200, 100, 25);
    glBegin(GL_QUADS);
    glVertex2f( s,    s);
    glVertex2f( s,   -s);
    glVertex2f( s+o, -s+o);
    glVertex2f( s+o,  s+o);
    glEnd();

    // Front face, the brightest side
    if (isNight_S) glColor3ub(150, 75, 18);
    else           glColor3ub(246, 130, 31);
    glBegin(GL_QUADS);
    glVertex2f(-s,  s);
    glVertex2f( s,  s);
    glVertex2f( s, -s);
    glVertex2f(-s, -s);
    glEnd();

    // Edge lines highlight the 3D shape
    glColor3ub(0, 0, 0);
    glLineWidth(1.5f);
    glBegin(GL_LINE_LOOP);
    glVertex2f(-s,  s);
    glVertex2f( s,  s);
    glVertex2f( s, -s);
    glVertex2f(-s, -s);
    glEnd();
    glBegin(GL_LINES);
    glVertex2f(-s,  s);
    glVertex2f(-s+o,  s+o);
    glVertex2f( s,  s);
    glVertex2f( s+o,  s+o);
    glVertex2f( s, -s);
    glVertex2f( s+o, -s+o);
    glVertex2f(-s, -s);
    glVertex2f(-s+o, -s+o);
    glEnd();
    glLineWidth(1.0f);

    // Label
    glColor3ub(255, 255, 255);
    glRasterPos2f(-15, -3);
    const char* lbl = "3D";
    while (*lbl)
    {
        glutBitmapCharacter(GLUT_BITMAP_HELVETICA_18, *lbl++);
    }

    glPopMatrix();
}

// ════════════════════════════════════════════════════════
// 6. SHADING - Smooth and flat shading on the college
// GL_SMOOTH = vertex colors are interpolated as a gradient
// GL_FLAT = only the last vertex color is applied to the whole polygon
// ════════════════════════════════════════════════════════
void drawShadedFlag()
{
    glPushMatrix();
    glTranslatef(950, 350, 0);          // Position above the college

    // Flag pole drawn with a DDA line
    DDA_Line(0, 0, 0, 80, 0.4f, 0.2f, 0.0f);

    // ✅ GL_SMOOTH SHADING — gradient color (3 vertex 3 different color)
    glShadeModel(GL_SMOOTH);
    glBegin(GL_TRIANGLES);
    glColor3f(1.0f, 0.0f, 0.0f);
    glVertex2f(2,  78);   // Top: Red
    glColor3f(0.0f, 1.0f, 0.0f);
    glVertex2f(50, 60);   // Right: Green
    glColor3f(0.0f, 0.0f, 1.0f);
    glVertex2f(2,  42);   // Bottom: Blue
    glEnd();

    // GL_FLAT SHADING - single color from the last vertex
    glShadeModel(GL_FLAT);
    glColor3f(1.0f, 1.0f, 0.0f);                        // Yellow
    glBegin(GL_QUADS);
    glVertex2f(2,  38);
    glVertex2f(45, 30);
    glVertex2f(45, 22);
    glVertex2f(2,  28);
    glEnd();

    glShadeModel(GL_SMOOTH);  // Restore the default setting
    glPopMatrix();
}

// ════════════════════════════════════════════════════════
// General helper functions
// ════════════════════════════════════════════════════════
void DrawCircle(float cx, float cy, float r, int num_segments)
{
    glBegin(GL_TRIANGLE_FAN);
    for (int i = 0; i < num_segments; i++)
    {
        float theta = 2.0f * 3.1415926f * float(i) / float(num_segments);
        float x = r * cosf(theta);
        float y = r * sinf(theta);
        glVertex2f(x + cx, y + cy);
    }
    glEnd();
}

void drawWheel(int cx, int cy)
{
    glPushMatrix();
    glTranslatef(cx, cy, 0);
    glRotatef(wheelAngle, 0, 0, 1);
    glColor3ub(0, 0, 0);
    glBegin(GL_TRIANGLE_FAN);
    glVertex2i(0, 0);
    for (int j = 0; j <= 360; j += 10)
    {
        float angle = j * 3.14159 / 180;
        glVertex2i(cos(angle) * 20, sin(angle) * 20);
    }
    glEnd();
    glColor3ub(255, 255, 255);
    glBegin(GL_TRIANGLE_FAN);
    glVertex2i(0, 0);
    for (int j = 0; j <= 360; j += 10)
    {
        float angle = j * 3.14159 / 180;
        glVertex2i(cos(angle) * 8, sin(angle) * 8);
    }
    glEnd();
    glPopMatrix();
}

struct cloudS
{
    void drawDaycloudS()
    {
        if (isNight_S) glColor3ub(105, 105, 105);
        else           glColor3ub(255, 255, 255);
        DrawCircle(246, 486, 23, 100);
        DrawCircle(290, 509, 40, 100);
        DrawCircle(350, 494, 36, 100);
        glBegin(GL_QUADS);
        glVertex2i(246, 480);
        glVertex2i(246, 463);
        glVertex2i(350, 459);
        glVertex2i(350, 480);
        glEnd();
    }

    void DaycloudS()
    {
        glPushMatrix();
        glTranslatef(cloudSS, cloudSS2, 0);
        glPushMatrix();
        glTranslated(350, -25, 0);
        drawDaycloudS();
        glPopMatrix();
        glPushMatrix();
        glTranslated(-150, 0, 0);
        drawDaycloudS();
        glPopMatrix();
        glPushMatrix();
        glTranslated(200, 50, 0);
        drawDaycloudS();
        glPopMatrix();
        glPushMatrix();
        glTranslated(600, 0, 0);
        drawDaycloudS();
        glPopMatrix();
        glPopMatrix();
    }

    void movecloudS()
    {
        cloudSS += 0.8;
        if (cloudSS > 1200) cloudSS2 = -1200;
    }
};

cloudS cloudSObj;

void DaySky_S()
{
    if (isNight_S) glColor3ub(25, 25, 112);
    else           glColor3ub(135, 206, 235);
    glBegin(GL_QUADS);
    glVertex2i(0, 600);
    glVertex2i(0, 300);
    glVertex2i(1200, 300);
    glVertex2i(1200, 600);
    glEnd();
}

void Sun_S()
{
    if (isNight_S) glColor3ub(200, 200, 200);
    else           glColor3ub(255, 255, 0);
    if (!Rain_Sday_S)
    {
        glBegin(GL_TRIANGLE_FAN);
        int cx = 1000, cy = 500;
        float r = 60.0;
        for (int angle = 0; angle <= 360; angle += 10)
        {
            float theta = angle * (PI / 180.0f);
            glVertex2d(cx + r * cos(theta), cy + r * sin(theta));
        }
        glEnd();
    }
}

void DayBuilding1_S()
{
    if (isNight_S) glColor3ub(50, 50, 50);
    else           glColor3ub(255, 230, 0);
    glBegin(GL_QUADS);
    glVertex2i(10,220);
    glVertex2i(30,220);
    glVertex2i(30,460);
    glVertex2i(10,440);
    glEnd();
    if (isNight_S) glColor3ub(50, 50, 50);
    else           glColor3ub(255, 255, 0);
    glBegin(GL_QUADS);
    glVertex2i(30,220);
    glVertex2i(90,220);
    glVertex2i(90,460);
    glVertex2i(30,460);
    glEnd();
    int xStart=38, yStart=420, wW=10, wH=10, wS=15;
    for (int i = 0; i < 21; ++i)
    {
        int xPos = xStart + (i%3)*wS;
        int yPos = yStart - (i/3)*wS;
        if (isNight_S) glColor3ub(255,140,0);
        else           glColor3ub(100,70,255);
        glBegin(GL_QUADS);
        glVertex2i(xPos,yPos);
        glVertex2i(xPos+wW,yPos);
        glVertex2i(xPos+wW,yPos+wH);
        glVertex2i(xPos,yPos+wH);
        glEnd();
    }
}

void DayBuilding2_S()
{
    if (isNight_S) glColor3ub(80,50,50);
    else glColor3ub(200,99,71);
    glBegin(GL_QUADS);
    glVertex2i(100,220);
    glVertex2i(116,220);
    glVertex2i(116,460);
    glVertex2i(100,460);
    glEnd();
    if (isNight_S) glColor3ub(30,30,60);
    else glColor3ub(255,99,71);
    glBegin(GL_QUADS);
    glVertex2i(116,220);
    glVertex2i(189,220);
    glVertex2i(189,460);
    glVertex2i(116,460);
    glEnd();
    if (isNight_S) glColor3ub(255,233,100);
    else glColor3ub(100,70,255);
    for (int i=0; i<3; ++i)
    {
        int x1=126+(i*20);
        glBegin(GL_QUADS);
        glVertex2i(x1,440);
        glVertex2i(x1+13,440);
        glVertex2i(x1+13,425);
        glVertex2i(x1,425);
        glEnd();
    }
    for (int i=0; i<3; ++i)
    {
        int x1=126+(i*20);
        glBegin(GL_QUADS);
        glVertex2i(x1,415);
        glVertex2i(x1+13,415);
        glVertex2i(x1+13,400);
        glVertex2i(x1,400);
        glEnd();
    }
    for (int i=0; i<3; ++i)
    {
        int x1=126+(i*20);
        glBegin(GL_QUADS);
        glVertex2i(x1,390);
        glVertex2i(x1+13,390);
        glVertex2i(x1+13,375);
        glVertex2i(x1,375);
        glEnd();
    }
}

void DayBuilding3_S()
{
    if (isNight_S) glColor3ub(120,120,50);
    else glColor3ub(200,200,0);
    glBegin(GL_QUADS);
    glVertex2i(200,220);
    glVertex2i(216,220);
    glVertex2i(216,460);
    glVertex2i(200,460);
    glEnd();
    if (isNight_S) glColor3ub(150,150,50);
    else glColor3ub(250,250,0);
    glBegin(GL_QUADS);
    glVertex2i(216,220);
    glVertex2i(289,220);
    glVertex2i(289,460);
    glVertex2i(216,460);
    glEnd();
    if (isNight_S) glColor3ub(255,233,100);
    else glColor3ub(100,70,255);
    for (int i=0; i<3; ++i)
    {
        int x1=227+(i*20);
        glBegin(GL_QUADS);
        glVertex2i(x1,440);
        glVertex2i(x1+13,440);
        glVertex2i(x1+13,425);
        glVertex2i(x1,425);
        glEnd();
    }
    for (int i=0; i<3; ++i)
    {
        int x1=227+(i*20);
        glBegin(GL_QUADS);
        glVertex2i(x1,415);
        glVertex2i(x1+13,415);
        glVertex2i(x1+13,400);
        glVertex2i(x1,400);
        glEnd();
    }
    for (int i=0; i<3; ++i)
    {
        int x1=227+(i*20);
        glBegin(GL_QUADS);
        glVertex2i(x1,390);
        glVertex2i(x1+13,390);
        glVertex2i(x1+13,375);
        glVertex2i(x1,375);
        glEnd();
    }
}

void DayBuilding4_S()
{
    if (isNight_S) glColor3ub(100,45,0);
    else glColor3ub(195,90,0);
    glBegin(GL_QUADS);
    glVertex2i(300,220);
    glVertex2i(320,220);
    glVertex2i(320,460);
    glVertex2i(300,440);
    glEnd();
    if (isNight_S) glColor3ub(120,70,10);
    else glColor3ub(255,140,0);
    glBegin(GL_QUADS);
    glVertex2i(320,220);
    glVertex2i(375,220);
    glVertex2i(375,460);
    glVertex2i(320,460);
    glEnd();
    int xS=328, yS=420, W=10, H=10, Sp=15;
    for (int i=0; i<21; ++i)
    {
        int xPos=xS+(i%3)*Sp, yPos=yS-(i/3)*Sp;
        if (isNight_S) glColor3ub(255,233,100);
        else glColor3ub(100,70,255);
        glBegin(GL_QUADS);
        glVertex2i(xPos,yPos);
        glVertex2i(xPos+W,yPos);
        glVertex2i(xPos+W,yPos+H);
        glVertex2i(xPos,yPos+H);
        glEnd();
    }
}

void StationaryShop()
{
    if (isNight_S) glColor3ub(30,30,30);
    else glColor3ub(0,0,0);
    glBegin(GL_QUADS);
    glVertex2i(5,140);
    glVertex2i(375,140);
    glVertex2i(375,145);
    glVertex2i(5,145);
    glEnd();
    if (isNight_S) glColor3ub(80,50,20);
    else glColor3ub(251,176,59);
    glBegin(GL_QUADS);
    glVertex2i(10,145);
    glVertex2i(370,145);
    glVertex2i(370,350);
    glVertex2i(10,350);
    glEnd();
    if (isNight_S) glColor3ub(100,60,30);
    else glColor3ub(190,143,69);
    glBegin(GL_QUADS);
    glVertex2i(4,220);
    glVertex2i(380,220);
    glVertex2i(380,260);
    glVertex2i(4,260);
    glEnd();
    glBegin(GL_TRIANGLES);
    glVertex2i(4,220);
    glVertex2i(10,215);
    glVertex2i(10,220);
    glEnd();
    glColor3ub(190,143,69);
    glBegin(GL_TRIANGLES);
    glVertex2i(370,212);
    glVertex2i(380,220);
    glVertex2i(370,220);
    glEnd();
    if (isNight_S) glColor3ub(30,30,30);
    else glColor3ub(0,0,0);
    glBegin(GL_QUADS);
    glVertex2i(20,155);
    glVertex2i(80,155);
    glVertex2i(80,200);
    glVertex2i(20,200);
    glEnd();
    if (isNight_S) glColor3ub(255,220,120);
    else glColor3ub(221,241,250);
    glBegin(GL_QUADS);
    glVertex2i(25,160);
    glVertex2i(75,160);
    glVertex2i(75,195);
    glVertex2i(25,195);
    glEnd();
    if (isNight_S) glColor3ub(30,30,30);
    else glColor3ub(0,0,0);
    glBegin(GL_QUADS);
    glVertex2i(280,155);
    glVertex2i(340,155);
    glVertex2i(340,200);
    glVertex2i(280,200);
    glEnd();
    if (isNight_S) glColor3ub(255,220,120);
    else glColor3ub(221,241,250);
    glBegin(GL_QUADS);
    glVertex2i(285,160);
    glVertex2i(335,160);
    glVertex2i(335,195);
    glVertex2i(285,195);
    glEnd();
    if (isNight_S) glColor3ub(100,60,30);
    else glColor3ub(166,124,82);
    glBegin(GL_QUADS);
    glVertex2i(90,145);
    glVertex2i(100,145);
    glVertex2i(100,220);
    glVertex2i(90,220);
    glEnd();
    glBegin(GL_QUADS);
    glVertex2i(270,145);
    glVertex2i(260,145);
    glVertex2i(260,220);
    glVertex2i(270,220);
    glEnd();
    if (isNight_S) glColor3ub(40,55,75);
    else glColor3ub(221,241,250);
    glBegin(GL_QUADS);
    glVertex2i(100,145);
    glVertex2i(260,145);
    glVertex2i(260,220);
    glVertex2i(100,220);
    glEnd();
    glColor3ub(105,105,105);
    glBegin(GL_QUADS);
    glVertex2i(175,145);
    glVertex2i(185,145);
    glVertex2i(185,220);
    glVertex2i(175,220);
    glEnd();
    if (isNight_S) glColor3ub(100,60,30);
    else glColor3ub(190,143,69);
    glBegin(GL_QUADS);
    glVertex2i(4,340);
    glVertex2i(380,340);
    glVertex2i(380,370);
    glVertex2i(4,370);
    glEnd();
    glColor3ub(190,143,69);
    glBegin(GL_TRIANGLES);
    glVertex2i(4,340);
    glVertex2i(10,335);
    glVertex2i(10,340);
    glEnd();
    glBegin(GL_TRIANGLES);
    glVertex2i(370,332);
    glVertex2i(380,340);
    glVertex2i(370,340);
    glEnd();
    if (isNight_S) glColor3ub(30,30,30);
    else glColor3ub(0,0,0);
    glBegin(GL_QUADS);
    glVertex2i(20,280);
    glVertex2i(80,280);
    glVertex2i(80,325);
    glVertex2i(20,325);
    glEnd();
    if (isNight_S) glColor3ub(255,220,120);
    else glColor3ub(221,241,250);
    glBegin(GL_QUADS);
    glVertex2i(25,285);
    glVertex2i(75,285);
    glVertex2i(75,320);
    glVertex2i(25,320);
    glEnd();
    if (isNight_S) glColor3ub(30,30,30);
    else glColor3ub(0,0,0);
    glBegin(GL_QUADS);
    glVertex2i(150,280);
    glVertex2i(210,280);
    glVertex2i(210,325);
    glVertex2i(150,325);
    glEnd();
    if (isNight_S) glColor3ub(255,220,120);
    else glColor3ub(221,241,250);
    glBegin(GL_QUADS);
    glVertex2i(155,285);
    glVertex2i(205,285);
    glVertex2i(205,320);
    glVertex2i(155,320);
    glEnd();
    if (isNight_S) glColor3ub(30,30,30);
    else glColor3ub(0,0,0);
    glBegin(GL_QUADS);
    glVertex2i(280,280);
    glVertex2i(340,280);
    glVertex2i(340,325);
    glVertex2i(280,325);
    glEnd();
    if (isNight_S) glColor3ub(255,220,120);
    else glColor3ub(221,241,250);
    glBegin(GL_QUADS);
    glVertex2i(285,285);
    glVertex2i(335,285);
    glVertex2i(335,320);
    glVertex2i(285,320);
    glEnd();

    glColor3ub(194,39,45);
    glBegin(GL_QUADS);
    glVertex2i(110,215);
    glVertex2i(120,215);
    glVertex2i(120,260);
    glVertex2i(110,260);
    glEnd();
    glColor3ub(117,12,16);
    glBegin(GL_TRIANGLES);
    glVertex2i(110,215);
    glVertex2i(120,215);
    glVertex2i(115,210);
    glEnd();
    glColor3ub(230,230,230);
    glBegin(GL_QUADS);
    glVertex2i(120,215);
    glVertex2i(130,215);
    glVertex2i(130,260);
    glVertex2i(120,260);
    glEnd();
    glColor3ub(204,204,204);
    glBegin(GL_TRIANGLES);
    glVertex2i(120,215);
    glVertex2i(130,215);
    glVertex2i(125,210);
    glEnd();
    glColor3ub(194,39,45);
    glBegin(GL_QUADS);
    glVertex2i(130,215);
    glVertex2i(140,215);
    glVertex2i(140,260);
    glVertex2i(130,260);
    glEnd();
    glColor3ub(117,12,16);
    glBegin(GL_TRIANGLES);
    glVertex2i(130,215);
    glVertex2i(140,215);
    glVertex2i(135,210);
    glEnd();
    glColor3ub(230,230,230);
    glBegin(GL_QUADS);
    glVertex2i(140,215);
    glVertex2i(150,215);
    glVertex2i(150,260);
    glVertex2i(140,260);
    glEnd();
    glColor3ub(204,204,204);
    glBegin(GL_TRIANGLES);
    glVertex2i(140,215);
    glVertex2i(150,215);
    glVertex2i(145,210);
    glEnd();
    glColor3ub(194,39,45);
    glBegin(GL_QUADS);
    glVertex2i(150,215);
    glVertex2i(160,215);
    glVertex2i(160,260);
    glVertex2i(150,260);
    glEnd();
    glColor3ub(117,12,16);
    glBegin(GL_TRIANGLES);
    glVertex2i(150,215);
    glVertex2i(160,215);
    glVertex2i(155,210);
    glEnd();
    glColor3ub(194,39,45);
    glBegin(GL_QUADS);
    glVertex2i(195,215);
    glVertex2i(205,215);
    glVertex2i(205,260);
    glVertex2i(195,260);
    glEnd();
    glColor3ub(117,12,16);
    glBegin(GL_TRIANGLES);
    glVertex2i(195,215);
    glVertex2i(205,215);
    glVertex2i(200,210);
    glEnd();
    glColor3ub(230,230,230);
    glBegin(GL_QUADS);
    glVertex2i(205,215);
    glVertex2i(215,215);
    glVertex2i(215,260);
    glVertex2i(205,260);
    glEnd();
    glColor3ub(204,204,204);
    glBegin(GL_TRIANGLES);
    glVertex2i(205,215);
    glVertex2i(215,215);
    glVertex2i(210,210);
    glEnd();
    glColor3ub(194,39,45);
    glBegin(GL_QUADS);
    glVertex2i(215,215);
    glVertex2i(225,215);
    glVertex2i(225,260);
    glVertex2i(215,260);
    glEnd();
    glColor3ub(117,12,16);
    glBegin(GL_TRIANGLES);
    glVertex2i(215,215);
    glVertex2i(225,215);
    glVertex2i(220,210);
    glEnd();
    glColor3ub(230,230,230);
    glBegin(GL_QUADS);
    glVertex2i(225,215);
    glVertex2i(235,215);
    glVertex2i(235,260);
    glVertex2i(225,260);
    glEnd();
    glColor3ub(204,204,204);
    glBegin(GL_TRIANGLES);
    glVertex2i(225,215);
    glVertex2i(235,215);
    glVertex2i(230,210);
    glEnd();
    glColor3ub(194,39,45);
    glBegin(GL_QUADS);
    glVertex2i(235,215);
    glVertex2i(245,215);
    glVertex2i(245,260);
    glVertex2i(235,260);
    glEnd();
    glColor3ub(117,12,16);
    glBegin(GL_TRIANGLES);
    glVertex2i(235,215);
    glVertex2i(245,215);
    glVertex2i(240,210);
    glEnd();
}

void Shade()
{
    if (isNight_S) glColor3ub(50,60,65);
    else glColor3ub(195,203,200);
    glBegin(GL_POLYGON);
    glVertex2i(400,150);
    glVertex2i(470,150);
    glVertex2i(470,500);
    glVertex2i(460,500);
    glVertex2i(400,550);
    glEnd();
    if (isNight_S) glColor3ub(50,60,65);
    else glColor3ub(195,203,200);
    glBegin(GL_POLYGON);
    glVertex2i(480,150);
    glVertex2i(530,150);
    glVertex2i(530,450);
    glVertex2i(550,450);
    glVertex2i(480,500);
    glEnd();
    if (isNight_S) glColor3ub(50,60,65);
    else glColor3ub(195,203,200);
    glBegin(GL_QUADS);
    glVertex2i(540,300);
    glVertex2i(560,300);
    glVertex2i(560,500);
    glVertex2i(540,500);
    glEnd();
    if (isNight_S) glColor3ub(50,60,65);
    else glColor3ub(195,203,200);
    glBegin(GL_POLYGON);
    glVertex2i(560,150);
    glVertex2i(620,150);
    glVertex2i(620,460);
    glVertex2i(600,480);
    glVertex2i(600,500);
    glVertex2i(560,500);
    glEnd();
    if (isNight_S) glColor3ub(40,50,55);
    else glColor3ub(151,163,151);
    glBegin(GL_QUADS);
    glVertex2i(640,145);
    glVertex2i(660,145);
    glVertex2i(660,460);
    glVertex2i(640,460);
    glEnd();
    if (isNight_S) glColor3ub(50,60,65);
    else glColor3ub(195,203,200);
    glBegin(GL_POLYGON);
    glVertex2i(660,150);
    glVertex2i(760,150);
    glVertex2i(760,460);
    glVertex2i(750,500);
    glVertex2i(700,500);
    glVertex2i(700,460);
    glVertex2i(660,460);
    glEnd();
}

void School()
{
    if (isNight_S) glColor3ub(120,65,15);
    else glColor3ub(246,130,31);
    glBegin(GL_QUADS);
    glVertex2i(400,145);
    glVertex2i(700,145);
    glVertex2i(700,300);
    glVertex2i(400,300);
    glEnd();
    if (isNight_S) glColor3ub(50,50,120);
    else glColor3ub(120,120,255);
    glBegin(GL_QUADS);
    glVertex2i(390,290);
    glVertex2i(710,290);
    glVertex2i(700,350);
    glVertex2i(400,350);
    glEnd();
    if (isNight_S) glColor3ub(0,50,30);
    else glColor3ub(4,77,53);
    glBegin(GL_POLYGON);
    glVertex2i(490,305);
    glVertex2i(610,305);
    glVertex2i(610,315);
    glVertex2i(550,360);
    glVertex2i(490,315);
    glEnd();
    if (isNight_S) glColor3ub(100,75,15);
    else glColor3ub(252,176,31);
    glBegin(GL_POLYGON);
    glVertex2i(500,145);
    glVertex2i(600,145);
    glVertex2i(600,310);
    glVertex2i(550,330);
    glVertex2i(500,310);
    glEnd();
    if (isNight_S) glColor3ub(60,30,35);
    else glColor3ub(96,45,48);
    glBegin(GL_QUADS);
    glVertex2i(520,145);
    glVertex2i(580,145);
    glVertex2i(580,220);
    glVertex2i(520,220);
    glEnd();
    if (isNight_S) glColor3ub(80,35,30);
    else glColor3ub(119,49,41);
    glBegin(GL_QUADS);
    glVertex2i(525,145);
    glVertex2i(548,145);
    glVertex2i(548,215);
    glVertex2i(525,215);
    glEnd();
    glBegin(GL_QUADS);
    glVertex2i(552,145);
    glVertex2i(575,145);
    glVertex2i(575,215);
    glVertex2i(552,215);
    glEnd();
    if (isNight_S) glColor3ub(80,80,80);
    else glColor3ub(255,255,255);
    glBegin(GL_QUADS);
    glVertex2i(520,250);
    glVertex2i(580,250);
    glVertex2i(580,300);
    glVertex2i(520,300);
    glEnd();
    if (isNight_S) glColor3ub(70,100,120);
    else glColor3ub(127,186,204);
    glBegin(GL_QUADS);
    glVertex2i(523,255);
    glVertex2i(547,255);
    glVertex2i(547,275);
    glVertex2i(523,275);
    glEnd();
    glBegin(GL_QUADS);
    glVertex2i(553,255);
    glVertex2i(577,255);
    glVertex2i(577,275);
    glVertex2i(553,275);
    glEnd();
    glBegin(GL_QUADS);
    glVertex2i(523,280);
    glVertex2i(547,280);
    glVertex2i(547,295);
    glVertex2i(523,295);
    glEnd();
    glBegin(GL_QUADS);
    glVertex2i(553,280);
    glVertex2i(577,280);
    glVertex2i(577,295);
    glVertex2i(553,295);
    glEnd();
    if (isNight_S) glColor3ub(80,80,80);
    else glColor3ub(255,255,255);
    glBegin(GL_QUADS);
    glVertex2i(408,155);
    glVertex2i(442,155);
    glVertex2i(442,205);
    glVertex2i(408,205);
    glEnd();
    glBegin(GL_QUADS);
    glVertex2i(458,155);
    glVertex2i(492,155);
    glVertex2i(492,205);
    glVertex2i(458,205);
    glEnd();
    glBegin(GL_QUADS);
    glVertex2i(408,220);
    glVertex2i(442,220);
    glVertex2i(442,270);
    glVertex2i(408,270);
    glEnd();
    glBegin(GL_QUADS);
    glVertex2i(458,220);
    glVertex2i(492,220);
    glVertex2i(492,270);
    glVertex2i(458,270);
    glEnd();
    glBegin(GL_QUADS);
    glVertex2i(608,155);
    glVertex2i(642,155);
    glVertex2i(642,205);
    glVertex2i(608,205);
    glEnd();
    glBegin(GL_QUADS);
    glVertex2i(658,155);
    glVertex2i(692,155);
    glVertex2i(692,205);
    glVertex2i(658,205);
    glEnd();
    glBegin(GL_QUADS);
    glVertex2i(608,220);
    glVertex2i(642,220);
    glVertex2i(642,270);
    glVertex2i(608,270);
    glEnd();
    glBegin(GL_QUADS);
    glVertex2i(658,220);
    glVertex2i(692,220);
    glVertex2i(692,270);
    glVertex2i(658,270);
    glEnd();
    if (isNight_S) glColor3ub(70,100,120);
    else glColor3ub(127,186,204);
    glBegin(GL_QUADS);
    glVertex2i(413,160);
    glVertex2i(437,160);
    glVertex2i(437,175);
    glVertex2i(413,175);
    glEnd();
    glBegin(GL_QUADS);
    glVertex2i(413,185);
    glVertex2i(437,185);
    glVertex2i(437,200);
    glVertex2i(413,200);
    glEnd();
    glBegin(GL_QUADS);
    glVertex2i(463,160);
    glVertex2i(487,160);
    glVertex2i(487,175);
    glVertex2i(463,175);
    glEnd();
    glBegin(GL_QUADS);
    glVertex2i(463,185);
    glVertex2i(487,185);
    glVertex2i(487,200);
    glVertex2i(463,200);
    glEnd();
    glBegin(GL_QUADS);
    glVertex2i(413,225);
    glVertex2i(437,225);
    glVertex2i(437,240);
    glVertex2i(413,240);
    glEnd();
    glBegin(GL_QUADS);
    glVertex2i(413,250);
    glVertex2i(437,250);
    glVertex2i(437,265);
    glVertex2i(413,265);
    glEnd();
    glBegin(GL_QUADS);
    glVertex2i(463,225);
    glVertex2i(487,225);
    glVertex2i(487,240);
    glVertex2i(463,240);
    glEnd();
    glBegin(GL_QUADS);
    glVertex2i(463,250);
    glVertex2i(487,250);
    glVertex2i(487,265);
    glVertex2i(463,265);
    glEnd();
    glBegin(GL_QUADS);
    glVertex2i(613,160);
    glVertex2i(637,160);
    glVertex2i(637,175);
    glVertex2i(613,175);
    glEnd();
    glBegin(GL_QUADS);
    glVertex2i(613,185);
    glVertex2i(637,185);
    glVertex2i(637,200);
    glVertex2i(613,200);
    glEnd();
    glBegin(GL_QUADS);
    glVertex2i(663,160);
    glVertex2i(687,160);
    glVertex2i(687,175);
    glVertex2i(663,175);
    glEnd();
    glBegin(GL_QUADS);
    glVertex2i(663,185);
    glVertex2i(687,185);
    glVertex2i(687,200);
    glVertex2i(663,200);
    glEnd();
    glBegin(GL_QUADS);
    glVertex2i(613,225);
    glVertex2i(637,225);
    glVertex2i(637,240);
    glVertex2i(613,240);
    glEnd();
    glBegin(GL_QUADS);
    glVertex2i(613,250);
    glVertex2i(637,250);
    glVertex2i(637,265);
    glVertex2i(613,265);
    glEnd();
    glBegin(GL_QUADS);
    glVertex2i(663,225);
    glVertex2i(687,225);
    glVertex2i(687,240);
    glVertex2i(663,240);
    glEnd();
    glBegin(GL_QUADS);
    glVertex2i(663,250);
    glVertex2i(687,250);
    glVertex2i(687,265);
    glVertex2i(663,265);
    glEnd();
}

void College()
{
    if (isNight_S) glColor3ub(80,10,15);
    else glColor3ub(160,12,16);
    glBegin(GL_QUADS);
    glVertex2i(730,170);
    glVertex2i(1180,170);
    glVertex2i(1180,320);
    glVertex2i(730,320);
    glEnd();
    if (isNight_S) glColor3ub(50,30,30);
    else glColor3ub(95,55,55);
    glBegin(GL_QUADS);
    glVertex2i(720,310);
    glVertex2i(1190,310);
    glVertex2i(1190,320);
    glVertex2i(720,320);
    glEnd();
    if (isNight_S) glColor3ub(2,15,50);
    else glColor3ub(5,30,92);
    glBegin(GL_QUADS);
    glVertex2i(720,320);
    glVertex2i(1190,320);
    glVertex2i(1110,340);
    glVertex2i(800,340);
    glEnd();
    if (isNight_S) glColor3ub(80,10,15);
    else glColor3ub(160,12,16);
    glBegin(GL_QUADS);
    glVertex2i(810,340);
    glVertex2i(1100,340);
    glVertex2i(1100,400);
    glVertex2i(810,400);
    glEnd();
    if (isNight_S) glColor3ub(50,30,30);
    else glColor3ub(95,55,55);
    glBegin(GL_QUADS);
    glVertex2i(800,390);
    glVertex2i(1110,390);
    glVertex2i(1110,400);
    glVertex2i(800,400);
    glEnd();
    if (isNight_S) glColor3ub(2,15,50);
    else glColor3ub(5,30,92);
    glBegin(GL_QUADS);
    glVertex2i(800,400);
    glVertex2i(1110,400);
    glVertex2i(1050,420);
    glVertex2i(860,420);
    glEnd();
    if (isNight_S) glColor3ub(180,130,40);
    else glColor3ub(251,176,59);
    glBegin(GL_POLYGON);
    glVertex2i(860,170);
    glVertex2i(1040,170);
    glVertex2i(1040,320);
    glVertex2i(950,350);
    glVertex2i(860,320);
    glEnd();
    if (isNight_S) glColor3ub(50,30,30);
    else glColor3ub(95,55,55);
    glBegin(GL_QUADS);
    glVertex2i(740,180);
    glVertex2i(780,180);
    glVertex2i(780,230);
    glVertex2i(740,230);
    glEnd();
    glBegin(GL_QUADS);
    glVertex2i(810,180);
    glVertex2i(850,180);
    glVertex2i(850,230);
    glVertex2i(810,230);
    glEnd();
    glBegin(GL_QUADS);
    glVertex2i(740,240);
    glVertex2i(780,240);
    glVertex2i(780,290);
    glVertex2i(740,290);
    glEnd();
    glBegin(GL_QUADS);
    glVertex2i(810,240);
    glVertex2i(850,240);
    glVertex2i(850,290);
    glVertex2i(810,290);
    glEnd();
    glBegin(GL_QUADS);
    glVertex2i(1050,180);
    glVertex2i(1090,180);
    glVertex2i(1090,230);
    glVertex2i(1050,230);
    glEnd();
    glBegin(GL_QUADS);
    glVertex2i(1120,180);
    glVertex2i(1160,180);
    glVertex2i(1160,230);
    glVertex2i(1120,230);
    glEnd();
    glBegin(GL_QUADS);
    glVertex2i(1050,240);
    glVertex2i(1090,240);
    glVertex2i(1090,290);
    glVertex2i(1050,290);
    glEnd();
    glBegin(GL_QUADS);
    glVertex2i(1120,240);
    glVertex2i(1160,240);
    glVertex2i(1160,290);
    glVertex2i(1120,290);
    glEnd();
    if (isNight_S) glColor3ub(200,170,50);
    else glColor3ub(127,186,204);
    glBegin(GL_QUADS);
    glVertex2i(745,185);
    glVertex2i(775,185);
    glVertex2i(775,200);
    glVertex2i(745,200);
    glEnd();
    glBegin(GL_QUADS);
    glVertex2i(745,210);
    glVertex2i(775,210);
    glVertex2i(775,225);
    glVertex2i(745,225);
    glEnd();
    glBegin(GL_QUADS);
    glVertex2i(815,185);
    glVertex2i(845,185);
    glVertex2i(845,200);
    glVertex2i(815,200);
    glEnd();
    glBegin(GL_QUADS);
    glVertex2i(815,210);
    glVertex2i(845,210);
    glVertex2i(845,225);
    glVertex2i(815,225);
    glEnd();
    glBegin(GL_QUADS);
    glVertex2i(745,245);
    glVertex2i(775,245);
    glVertex2i(775,260);
    glVertex2i(745,260);
    glEnd();
    glBegin(GL_QUADS);
    glVertex2i(745,270);
    glVertex2i(775,270);
    glVertex2i(775,285);
    glVertex2i(745,285);
    glEnd();
    glBegin(GL_QUADS);
    glVertex2i(815,245);
    glVertex2i(845,245);
    glVertex2i(845,260);
    glVertex2i(815,260);
    glEnd();
    glBegin(GL_QUADS);
    glVertex2i(815,270);
    glVertex2i(845,270);
    glVertex2i(845,285);
    glVertex2i(815,285);
    glEnd();
    glBegin(GL_QUADS);
    glVertex2i(1055,185);
    glVertex2i(1085,185);
    glVertex2i(1085,200);
    glVertex2i(1055,200);
    glEnd();
    glBegin(GL_QUADS);
    glVertex2i(1055,210);
    glVertex2i(1085,210);
    glVertex2i(1085,225);
    glVertex2i(1055,225);
    glEnd();
    glBegin(GL_QUADS);
    glVertex2i(1125,185);
    glVertex2i(1155,185);
    glVertex2i(1155,200);
    glVertex2i(1125,200);
    glEnd();
    glBegin(GL_QUADS);
    glVertex2i(1125,210);
    glVertex2i(1155,210);
    glVertex2i(1155,225);
    glVertex2i(1125,225);
    glEnd();
    glBegin(GL_QUADS);
    glVertex2i(1055,245);
    glVertex2i(1085,245);
    glVertex2i(1085,260);
    glVertex2i(1055,260);
    glEnd();
    glBegin(GL_QUADS);
    glVertex2i(1055,270);
    glVertex2i(1085,270);
    glVertex2i(1085,285);
    glVertex2i(1055,285);
    glEnd();
    glBegin(GL_QUADS);
    glVertex2i(1125,245);
    glVertex2i(1155,245);
    glVertex2i(1155,260);
    glVertex2i(1125,260);
    glEnd();
    glBegin(GL_QUADS);
    glVertex2i(1125,270);
    glVertex2i(1155,270);
    glVertex2i(1155,285);
    glVertex2i(1125,285);
    glEnd();
    if (isNight_S) glColor3ub(50,20,22);
    else glColor3ub(96,45,48);
    glBegin(GL_QUADS);
    glVertex2i(920,170);
    glVertex2i(980,170);
    glVertex2i(980,245);
    glVertex2i(920,245);
    glEnd();
    if (isNight_S) glColor3ub(90,40,35);
    else glColor3ub(119,49,41);
    glBegin(GL_QUADS);
    glVertex2i(925,170);
    glVertex2i(948,170);
    glVertex2i(948,240);
    glVertex2i(925,240);
    glEnd();
    glBegin(GL_QUADS);
    glVertex2i(952,170);
    glVertex2i(975,170);
    glVertex2i(975,240);
    glVertex2i(952,240);
    glEnd();
    if (isNight_S) glColor3ub(40,40,40);
    else glColor3ub(169,169,169);
    glBegin(GL_QUADS);
    glVertex2i(900,160);
    glVertex2i(1000,160);
    glVertex2i(980,170);
    glVertex2i(920,170);
    glEnd();
    glBegin(GL_QUADS);
    glVertex2i(880,150);
    glVertex2i(1020,150);
    glVertex2i(995,160);
    glVertex2i(905,160);
    glEnd();
    glBegin(GL_QUADS);
    glVertex2i(860,140);
    glVertex2i(1040,140);
    glVertex2i(1015,150);
    glVertex2i(885,150);
    glEnd();
    glBegin(GL_QUADS);
    glVertex2i(840,130);
    glVertex2i(1060,130);
    glVertex2i(1035,140);
    glVertex2i(865,140);
    glEnd();
    glBegin(GL_QUADS);
    glVertex2i(820,120);
    glVertex2i(1080,120);
    glVertex2i(1055,130);
    glVertex2i(845,130);
    glEnd();
}

// ════════════════════════════════════════════════════════
// Function for drawing a simple tree
// Draws the tree relative to (0,0), then positions it with translation
// ════════════════════════════════════════════════════════
void drawSingleTree(bool three)
{
    // Draw the tree trunk border with DDA lines
    DDA_Line(0, 0, 0, 30, 0.0f, 0.0f, 0.0f);     // Left border
    DDA_Line(10, 0, 10, 30, 0.0f, 0.0f, 0.0f);   // Right border

    // Tree trunk
    if (isNight_S) glColor3ub(50,18,6);
    else glColor3ub(132,36,12);
    glBegin(GL_QUADS);
    glVertex2i(0, 0);
    glVertex2i(10, 0);
    glVertex2i(10,30);
    glVertex2i(0, 30);
    glEnd();

    // Draw the lower tree triangle outline with Mid-Point lines
    MidPoint_Line(-20, 15, 30, 20, 0.0f, 0.3f, 0.0f);
    MidPoint_Line(30,  20,  0, 65, 0.0f, 0.3f, 0.0f);
    MidPoint_Line( 0,  65,-20, 15, 0.0f, 0.3f, 0.0f);

    // Lower leaves (light green triangle)
    if (isNight_S) glColor3ub(28,68,22);
    else glColor3ub(78,148,45);
    glBegin(GL_TRIANGLES);
    glVertex2i(-20,15);
    glVertex2i(30,20);
    glVertex2i(0,65);
    glEnd();

    // Middle leaves (dark green triangle)
    if (isNight_S) glColor3ub(14,59,17);
    else glColor3ub(39,118,37);
    glBegin(GL_TRIANGLES);
    glVertex2i(-20,40);
    glVertex2i(30,40);
    glVertex2i(0,90);
    glEnd();

    // Draw a small fruit/decoration on the tree with Mid-Point Circle
    MidPoint_Circle(0, 95, 8, 1.0f, 0.0f, 0.0f);   // Red fruit

    if (three)
    {
        if (isNight_S) glColor3ub(39,74,23);
        else glColor3ub(78,148,45);
        glBegin(GL_TRIANGLES);
        glVertex2i(-20,70);
        glVertex2i(20,70);
        glVertex2i(0,100);
        glEnd();
    }
}

// ════════════════════════════════════════════════════════
// 2D transformations are applied to each tree
// Translation -> Move each tree to a separate position
// Rotation -> Wind sway effect (treeRotAngle)
// Scaling -> Scale up or down (treeScale)
// ════════════════════════════════════════════════════════
void Tree_S()
{
    // Base position of each tree
    int positions[4] = { 20, 390, 710, 1180 };
    bool threeLayer[4] = { false, true, true, true };

    for (int i = 0; i < 4; i++)
    {
        glPushMatrix();   // current matrix save

        // TRANSLATION - Move the tree to a fixed location
        glTranslatef(positions[i] + 5, 120 + treeTransY, 0);

        // ROTATION - Wind sway effect
        // Keep the rotation pivot at the trunk base
        glRotatef(treeRotAngle, 0, 0, 1);

        // SCALING - Scale up or down
        glScalef(treeScale, treeScale, 1.0f);

        // Draw the original tree relative to the origin
        drawSingleTree(threeLayer[i]);

        glPopMatrix();    // matrix restore
    }
}

// ════════════════════════════════════════════════════════
// MOUNTAINS - Large mountains behind the buildings
// Distant mountains in light color and nearby mountains in dark color
// With snow caps: white snow at the top
// ════════════════════════════════════════════════════════
void Mountains()
{
    // ─────────────────────────────────────────────
    // Layer 1: large distant mountain (background - light color)
    // Very large height so it reaches the sky
    // ─────────────────────────────────────────────
    if (isNight_S) glColor3ub(45, 50, 75);
    else           glColor3ub(120, 130, 160);

    // Distant mountain (left side -)
    glBegin(GL_TRIANGLES);
    glVertex2i(-100, 280);
    glVertex2i(320, 280);
    glVertex2i(110, 580);
    glEnd();

    // Distant mountain 2 (middle - highest peak)
    glBegin(GL_TRIANGLES);
    glVertex2i(180, 280);
    glVertex2i(580, 280);
    glVertex2i(380, 590);
    glEnd();

    // Distant mountain (right-middle -)
    glBegin(GL_TRIANGLES);
    glVertex2i(500, 280);
    glVertex2i(950, 280);
    glVertex2i(720, 595);
    glEnd();

    // Distant mountain (right side -)
    glBegin(GL_TRIANGLES);
    glVertex2i(850, 280);
    glVertex2i(1300, 280);
    glVertex2i(1080, 580);
    glEnd();

    // ─────────────────────────────────────────────
    // Layer 2: large nearby mountain (foreground - dark color)
    // ─────────────────────────────────────────────
    if (isNight_S) glColor3ub(30, 35, 55);
    else           glColor3ub(85, 100, 130);

    // Nearby mountain (behind the stationary shop -)
    glBegin(GL_TRIANGLES);
    glVertex2i(-120, 280);
    glVertex2i(240, 280);
    glVertex2i(60, 530);
    glEnd();

    // Nearby mountain 2 (behind the buildings -)
    glBegin(GL_TRIANGLES);
    glVertex2i(80, 280);
    glVertex2i(440, 280);
    glVertex2i(260, 540);
    glEnd();

    // Nearby mountain (left side of the school)
    glBegin(GL_TRIANGLES);
    glVertex2i(330, 280);
    glVertex2i(620, 280);
    glVertex2i(475, 510);
    glEnd();

    // Nearby mountain (between the school and college -)
    glBegin(GL_TRIANGLES);
    glVertex2i(580, 280);
    glVertex2i(900, 280);
    glVertex2i(740, 555);
    glEnd();

    // Nearby mountain 5 (behind the college - largest)
    glBegin(GL_TRIANGLES);
    glVertex2i(800, 280);
    glVertex2i(1180, 280);
    glVertex2i(990, 570);
    glEnd();

    // Nearby mountain (far right)
    glBegin(GL_TRIANGLES);
    glVertex2i(1050, 280);
    glVertex2i(1320, 280);
    glVertex2i(1185, 520);
    glEnd();

    // ─────────────────────────────────────────────
    // Snow Cap - white snow on the mountain peaks (large size)
    // Slightly bluish in moonlight at night, white during the day
    // ─────────────────────────────────────────────
    if (isNight_S) glColor3ub(180, 190, 220);
    else           glColor3ub(255, 255, 255);

    // Nearby mountain snow cap
    glBegin(GL_TRIANGLES);
    glVertex2i(25, 490);
    glVertex2i(95, 490);
    glVertex2i(60, 530);
    glEnd();

    // Nearby mountain 2 snow cap
    glBegin(GL_TRIANGLES);
    glVertex2i(220, 495);
    glVertex2i(300, 495);
    glVertex2i(260, 540);
    glEnd();

    // Nearby mountain snow cap
    glBegin(GL_TRIANGLES);
    glVertex2i(440, 470);
    glVertex2i(510, 470);
    glVertex2i(475, 510);
    glEnd();

    // Nearby mountain snow cap (large peak)
    glBegin(GL_TRIANGLES);
    glVertex2i(700, 510);
    glVertex2i(780, 510);
    glVertex2i(740, 555);
    glEnd();

    // Nearby mountain 5 snow cap (largest peak)
    glBegin(GL_TRIANGLES);
    glVertex2i(945, 525);
    glVertex2i(1035, 525);
    glVertex2i(990, 570);
    glEnd();

    // Nearby mountain snow cap
    glBegin(GL_TRIANGLES);
    glVertex2i(1145, 480);
    glVertex2i(1225, 480);
    glVertex2i(1185, 520);
    glEnd();

    // ─────────────────────────────────────────────
    // Distant mountain snow cap (for the huge peaks)
    // ─────────────────────────────────────────────
    if (isNight_S) glColor3ub(200, 210, 240);
    else           glColor3ub(245, 250, 255);

    glBegin(GL_TRIANGLES);
    glVertex2i(75, 540);
    glVertex2i(145, 540);
    glVertex2i(110, 580);
    glEnd();
    glBegin(GL_TRIANGLES);
    glVertex2i(345, 545);
    glVertex2i(415, 545);
    glVertex2i(380, 590);
    glEnd();
    glBegin(GL_TRIANGLES);
    glVertex2i(685, 550);
    glVertex2i(755, 550);
    glVertex2i(720, 595);
    glEnd();
    glBegin(GL_TRIANGLES);
    glVertex2i(1045, 540);
    glVertex2i(1115, 540);
    glVertex2i(1080, 580);
    glEnd();
}

void BG()
{
    if (isNight_S) glColor3ub(40,60,20);
    else glColor3ub(168,189,61);
    glBegin(GL_QUADS);
    glVertex2i(0,115);
    glVertex2i(1200,115);
    glVertex2i(1200,300);
    glVertex2i(0,300);
    glEnd();
}

void Road_S()
{
    if (isNight_S) glColor3ub(50,50,50);
    else glColor3ub(169,169,169);
    glBegin(GL_QUADS);
    glVertex2i(0,0);
    glVertex2i(0,115);
    glVertex2i(1200,115);
    glVertex2i(1200,0);
    glEnd();
    if (isNight_S) glColor3ub(180,180,180);
    else glColor3ub(255,255,255);
    for (int i=0; i<25; i++)
    {
        int dashX=(1200/25)*i;
        glBegin(GL_QUADS);
        glVertex2i(dashX,60);
        glVertex2i(dashX+20,60);
        glVertex2i(dashX+20,65);
        glVertex2i(dashX,65);
        glEnd();
    }
}

void update(int value)
{
    (void)value;
    // ════════════════════════════════════════════════════════
    // Vehicle movement logic based on day/night mode
    // Day: two buses and Volvo XC40 move; Pajero and Nuha stop
    // Night: Pajero, Nuha, and Volvo XC40 move; buses stop
    // ════════════════════════════════════════════════════════

    if (!isNight_S)   // ─── day logic ───
    {
        // Bus 1 (College Bus) - runs during the day
        if (bus1Moving)
        {
            bus1X += busSpeed;
            wheelAngle -= 10;
        }
        if (bus1X > 1800)
        {
            bus1X = -350;
            collegeBoarded = false;
        }

        // Bus 2 (School Bus) - runs during the day
        if (bus2Moving)
        {
            bus2X += busSpeed;
        }
        if (bus2X > 1800)
        {
            bus2X = -1400;
            schoolBoarded = false;
        }

        // Volvo XC40 - also runs during the day
        volvoX += volvoSpeed;
        if (volvoX > 1400) volvoX = -300;

        // Bus stop logic: students board during the day
        if (!bus1Moving && bus1X >= 400 && bus1X <= 900)
            collegeBoarded = true;
        if (!bus2Moving && bus2X >= -100 && bus2X <= 400)
            schoolBoarded = true;
    }
    else   // ─── night logic ───
    {
        // Buses do not move at night; they stay parked
        // Do not rotate the wheel either
        wheelAngle = 0;

        // Pajero - runs only at night
        if (pajeroMoving)
        {
            pajeroX += pajeroSpeed;
            if (pajeroX > 1400) pajeroX = -300;
        }

        // Nuha Car - runs only at night
        nuhaX += nuhaSpeed;
        if (nuhaX > 1400) nuhaX = -300;

        // Volvo XC40 - also runs at night
        volvoX += volvoSpeed;
        if (volvoX > 1400) volvoX = -300;
    }

    // 3D building rotation animation
    building3DRot += 0.5f;
    if (building3DRot > 360.0f) building3DRot -= 360.0f;

    // ✅ Bangladesh Flag wave animation
    flagWave += 0.15f;
    if (flagWave > 6.28f) flagWave -= 6.28f;   // Reset after 2 pi

    // ✅ Horn animation duration handle
    if (hornActive)
    {
        hornFrames--;
        if (hornFrames <= 0) hornActive = false;
    }

    glutPostRedisplay();
    glutTimerFunc(16, update, 0);
}

// ════════════════════════════════════════════════════════
// ✅ BUS 1 — COLLEGE BUS
// When stopped, college students board and appear in the windows
// ════════════════════════════════════════════════════════
void Bus1()
{
    glPushMatrix();
    glTranslatef(bus1X, 0, 0);

    // Bus body
    if (isNight_S) glColor3ub(100,30,30);
    else glColor3ub(255,82,75);
    glBegin(GL_QUADS);
    glVertex2i(10,30);
    glVertex2i(300,30);
    glVertex2i(300,110);
    glVertex2i(10,110);
    glEnd();

    // Top dark band
    glColor3ub(0,0,0);
    glBegin(GL_QUADS);
    glVertex2i(10,70);
    glVertex2i(300,70);
    glVertex2i(300,110);
    glVertex2i(10,110);
    glEnd();

    // Window colors depend on whether students have boarded
    if (isNight_S) glColor3ub(60,90,105);
    else glColor3ub(228,255,255);
    glBegin(GL_QUADS);
    glVertex2i(15,75);
    glVertex2i(50,75);
    glVertex2i(50,105);
    glVertex2i(15,105);
    glEnd();
    glBegin(GL_QUADS);
    glVertex2i(55,75);
    glVertex2i(90,75);
    glVertex2i(90,105);
    glVertex2i(55,105);
    glEnd();
    glBegin(GL_QUADS);
    glVertex2i(95,75);
    glVertex2i(130,75);
    glVertex2i(130,105);
    glVertex2i(95,105);
    glEnd();
    glBegin(GL_QUADS);
    glVertex2i(135,75);
    glVertex2i(170,75);
    glVertex2i(170,105);
    glVertex2i(135,105);
    glEnd();
    glBegin(GL_QUADS);
    glVertex2i(175,30);
    glVertex2i(210,30);
    glVertex2i(210,95);
    glVertex2i(175,95);
    glEnd();
    glBegin(GL_QUADS);
    glVertex2i(215,75);
    glVertex2i(250,75);
    glVertex2i(250,105);
    glVertex2i(215,105);
    glEnd();
    glBegin(GL_QUADS);
    glVertex2i(255,75);
    glVertex2i(290,75);
    glVertex2i(290,105);
    glVertex2i(255,105);
    glEnd();

    // ─────────────────────────────────────────────
    // If college students have boarded, show them in the windows
    // ─────────────────────────────────────────────
    if (collegeBoarded)
    {
        // One student head and shirt in each window
        int windowCenters[6] = {32, 72, 112, 152, 232, 272};

        for (int i = 0; i < 6; i++)
        {
            int wx = windowCenters[i];

            // Student head (skin color)
            if (isNight_S) glColor3ub(180, 140, 100);
            else           glColor3ub(240, 200, 160);
            DrawCircle(wx, 92, 5, 20);

            // Hair
            glColor3ub(30, 20, 10);
            glBegin(GL_TRIANGLES);
            glVertex2i(wx-5, 94);
            glVertex2i(wx+5, 94);
            glVertex2i(wx, 99);
            glEnd();
            glBegin(GL_QUADS);
            glVertex2i(wx-5, 92);
            glVertex2i(wx+5, 92);
            glVertex2i(wx+5, 96);
            glVertex2i(wx-5, 96);
            glEnd();

            // College shirt - white
            glColor3ub(255, 255, 255);
            glBegin(GL_QUADS);
            glVertex2i(wx-6, 78);
            glVertex2i(wx+6, 78);
            glVertex2i(wx+6, 87);
            glVertex2i(wx-6, 87);
            glEnd();

            // College tie - black
            glColor3ub(20, 20, 20);
            glBegin(GL_QUADS);
            glVertex2i(wx-1, 78);
            glVertex2i(wx+1, 78);
            glVertex2i(wx+1, 85);
            glVertex2i(wx-1, 85);
            glEnd();
        }
    }

    // Side accent
    if (isNight_S) glColor3ub(100,30,30);
    else glColor3ub(255,82,75);
    glBegin(GL_QUADS);
    glVertex2i(300,90);
    glVertex2i(315,90);
    glVertex2i(315,95);
    glVertex2i(300,95);
    glEnd();
    glColor3ub(0,0,0);
    glBegin(GL_QUADS);
    glVertex2i(308,80);
    glVertex2i(315,80);
    glVertex2i(315,90);
    glVertex2i(308,90);
    glEnd();

    // ─────────────────────────────────────────────
    // "COLLEGE BUS" text on the rear side body of the bus
    // Moved left, away from the door
    // ─────────────────────────────────────────────
    glColor3ub(255, 255, 255);
    glRasterPos2f(20, 50);
    const char* text1 = "COLLEGE BUS";
    while (*text1)
    {
        glutBitmapCharacter(GLUT_BITMAP_HELVETICA_18, *text1++);
    }

    drawWheel(50,20);
    drawWheel(250,20);
    glPopMatrix();
}

// ════════════════════════════════════════════════════════
// ✅ BUS 2 — SCHOOL BUS
// When stopped, school students board and appear in the windows
// ════════════════════════════════════════════════════════
void Bus2()
{
    glPushMatrix();
    glTranslatef(bus2X, 0, 0);

    // Bus body
    if (isNight_S) glColor3ub(25,35,112);
    else glColor3ub(44,55,145);
    glBegin(GL_QUADS);
    glVertex2i(500,30);
    glVertex2i(800,30);
    glVertex2i(800,110);
    glVertex2i(500,110);
    glEnd();

    // Top dark band
    glColor3ub(0,0,0);
    glBegin(GL_QUADS);
    glVertex2i(505,70);
    glVertex2i(795,70);
    glVertex2i(795,105);
    glVertex2i(505,105);
    glEnd();

    // Windows
    if (isNight_S) glColor3ub(60,90,105);
    else glColor3ub(228,255,255);
    glBegin(GL_QUADS);
    glVertex2i(510,75);
    glVertex2i(545,75);
    glVertex2i(545,100);
    glVertex2i(510,100);
    glEnd();
    glBegin(GL_QUADS);
    glVertex2i(550,75);
    glVertex2i(585,75);
    glVertex2i(585,100);
    glVertex2i(550,100);
    glEnd();
    glBegin(GL_QUADS);
    glVertex2i(590,75);
    glVertex2i(625,75);
    glVertex2i(625,100);
    glVertex2i(590,100);
    glEnd();
    glBegin(GL_QUADS);
    glVertex2i(630,75);
    glVertex2i(665,75);
    glVertex2i(665,100);
    glVertex2i(630,100);
    glEnd();
    glBegin(GL_QUADS);
    glVertex2i(670,30);
    glVertex2i(705,30);
    glVertex2i(705,95);
    glVertex2i(670,95);
    glEnd();
    glBegin(GL_QUADS);
    glVertex2i(710,75);
    glVertex2i(745,75);
    glVertex2i(745,100);
    glVertex2i(710,100);
    glEnd();
    glBegin(GL_QUADS);
    glVertex2i(750,75);
    glVertex2i(785,75);
    glVertex2i(785,100);
    glVertex2i(750,100);
    glEnd();

    // ─────────────────────────────────────────────
    // If school students have boarded, show them in the windows
    // ─────────────────────────────────────────────
    if (schoolBoarded)
    {
        // Center of each window (Bus 2 windows 510-785 middle)
        int windowCenters[6] = {527, 567, 607, 647, 727, 767};

        for (int i = 0; i < 6; i++)
        {
            int wx = windowCenters[i];

            // Student head (skin color)
            if (isNight_S) glColor3ub(180, 140, 100);
            else           glColor3ub(240, 200, 160);
            DrawCircle(wx, 90, 5, 20);

            // Hair
            glColor3ub(30, 20, 10);
            glBegin(GL_TRIANGLES);
            glVertex2i(wx-5, 92);
            glVertex2i(wx+5, 92);
            glVertex2i(wx, 97);
            glEnd();
            glBegin(GL_QUADS);
            glVertex2i(wx-5, 90);
            glVertex2i(wx+5, 90);
            glVertex2i(wx+5, 94);
            glVertex2i(wx-5, 94);
            glEnd();

            // School shirt - white
            glColor3ub(255, 255, 255);
            glBegin(GL_QUADS);
            glVertex2i(wx-6, 76);
            glVertex2i(wx+6, 76);
            glVertex2i(wx+6, 85);
            glVertex2i(wx-6, 85);
            glEnd();

            // School ribbon/tie - red
            glColor3ub(200, 30, 30);
            glBegin(GL_QUADS);
            glVertex2i(wx-1, 76);
            glVertex2i(wx+1, 76);
            glVertex2i(wx+1, 83);
            glVertex2i(wx-1, 83);
            glEnd();
        }
    }

    // Side accent
    if (isNight_S) glColor3ub(25,35,112);
    else glColor3ub(44,55,145);
    glBegin(GL_QUADS);
    glVertex2i(800,90);
    glVertex2i(815,90);
    glVertex2i(815,95);
    glVertex2i(800,95);
    glEnd();
    glColor3ub(0,0,0);
    glBegin(GL_QUADS);
    glVertex2i(808,80);
    glVertex2i(815,80);
    glVertex2i(815,90);
    glVertex2i(808,90);
    glEnd();

    // ─────────────────────────────────────────────
    // "SCHOOL BUS" text on the rear side body of the bus
    // Moved left, away from the door
    // ─────────────────────────────────────────────
    glColor3ub(255, 255, 0);  // Yellow, typical school bus color
    glRasterPos2f(515, 50);
    const char* text2 = "SCHOOL BUS";
    while (*text2)
    {
        glutBitmapCharacter(GLUT_BITMAP_HELVETICA_18, *text2++);
    }

    drawWheel(540,20);
    drawWheel(740,20);
    glPopMatrix();
}

// ════════════════════════════════════════════════════════
// PAJERO CAR - a Pajero SUV
// A person in the driver seat is holding the steering wheel
// Hands are inside, holding the steering wheel
// ════════════════════════════════════════════════════════
void PajeroCar()
{
    glPushMatrix();
    glTranslatef(pajeroX, 0, 0);

    // ─────────────────────────────────────────────
    // Pajero main body (lower part)
    // ─────────────────────────────────────────────
    if (isNight_S) glColor3ub(20, 40, 60);
    else           glColor3ub(40, 80, 120);  // Pajero deep blue color
    glBegin(GL_QUADS);
    glVertex2i(20, 35);
    glVertex2i(220, 35);
    glVertex2i(220, 75);
    glVertex2i(20, 75);
    glEnd();

    // ─────────────────────────────────────────────
    // Pajero upper cabin (SUV shape)
    // ─────────────────────────────────────────────
    if (isNight_S) glColor3ub(25, 50, 70);
    else           glColor3ub(50, 95, 140);
    glBegin(GL_POLYGON);
    glVertex2i(35, 75);    // bottom-left
    glVertex2i(50, 115);   // top-left (slope)
    glVertex2i(195, 115);  // top-right
    glVertex2i(210, 75);   // bottom-right
    glEnd();

    // ─────────────────────────────────────────────
    // Front Windshield (front glass - slope)
    // Driver sits on this side; the car moves right
    // ─────────────────────────────────────────────
    if (isNight_S) glColor3ub(60, 90, 120);
    else           glColor3ub(180, 220, 240);
    glBegin(GL_POLYGON);
    glVertex2i(155, 80);
    glVertex2i(165, 110);
    glVertex2i(192, 110);
    glVertex2i(205, 80);
    glEnd();

    // ─────────────────────────────────────────────
    // Side Window (rear passenger window)
    // ─────────────────────────────────────────────
    if (isNight_S) glColor3ub(40, 70, 100);
    else           glColor3ub(170, 210, 235);
    glBegin(GL_QUADS);
    glVertex2i(60, 80);
    glVertex2i(150, 80);
    glVertex2i(150, 110);
    glVertex2i(60, 110);
    glEnd();

    // ─────────────────────────────────────────────
    // DRIVER - visible inside the front windshield
    // driver seat steering
    // ─────────────────────────────────────────────

    // Driver head (windshield)
    if (isNight_S) glColor3ub(180, 140, 100);
    else           glColor3ub(240, 200, 160);
    DrawCircle(180, 100, 7, 30);

    // Hair (hair)
    glColor3ub(40, 25, 10);
    glBegin(GL_TRIANGLES);
    glVertex2i(173, 102);
    glVertex2i(187, 102);
    glVertex2i(180, 108);
    glEnd();
    glBegin(GL_QUADS);
    glVertex2i(173, 100);
    glVertex2i(187, 100);
    glVertex2i(187, 104);
    glVertex2i(173, 104);
    glEnd();

    // ─────────────────────────────────────────────
    // Driver torso (torso - shirt)
    // visible in the lower windshield area
    // ─────────────────────────────────────────────
    if (isNight_S) glColor3ub(120, 30, 30);
    else           glColor3ub(220, 50, 50);  // red shirt
    glBegin(GL_QUADS);
    glVertex2i(170, 80);
    glVertex2i(192, 80);
    glVertex2i(192, 92);
    glVertex2i(170, 92);
    glEnd();

    // ─────────────────────────────────────────────
    // Driver hands holding the steering wheel inside
    // Hands extend down and forward toward the steering wheel
    // ─────────────────────────────────────────────

    // Left hand (holding the left side of the steering wheel)
    if (isNight_S) glColor3ub(120, 30, 30);
    else           glColor3ub(220, 50, 50);
    glBegin(GL_QUADS);
    glVertex2i(170, 82);
    glVertex2i(165, 82);
    glVertex2i(162, 88);
    glVertex2i(167, 88);
    glEnd();

    // Palm
    if (isNight_S) glColor3ub(180, 140, 100);
    else           glColor3ub(240, 200, 160);
    DrawCircle(162, 85, 2.5, 15);

    // Right hand (holding the right side of the steering wheel)
    if (isNight_S) glColor3ub(120, 30, 30);
    else           glColor3ub(220, 50, 50);
    glBegin(GL_QUADS);
    glVertex2i(190, 82);
    glVertex2i(195, 82);
    glVertex2i(198, 88);
    glVertex2i(193, 88);
    glEnd();

    // Palm
    if (isNight_S) glColor3ub(180, 140, 100);
    else           glColor3ub(240, 200, 160);
    DrawCircle(198, 85, 2.5, 15);

    // ─────────────────────────────────────────────
    // Steering Wheel - in front of the driver
    // ─────────────────────────────────────────────
    glColor3ub(20, 20, 20);
    DrawCircle(180, 82, 6, 25);
    if (isNight_S) glColor3ub(50, 50, 50);
    else           glColor3ub(80, 80, 80);
    DrawCircle(180, 82, 4, 20);
    // Steering spokes
    glColor3ub(20, 20, 20);
    glLineWidth(1.5f);
    glBegin(GL_LINES);
    glVertex2i(174, 82);
    glVertex2i(186, 82);
    glVertex2i(180, 76);
    glVertex2i(180, 88);
    glEnd();
    glLineWidth(1.0f);

    // ─────────────────────────────────────────────
    // Pajero front bumper and headlight
    // ─────────────────────────────────────────────
    glColor3ub(0, 0, 0);
    glBegin(GL_QUADS);
    glVertex2i(220, 40);
    glVertex2i(230, 40);
    glVertex2i(230, 60);
    glVertex2i(220, 60);
    glEnd();

    // Headlight
    if (isNight_S) glColor3ub(255, 255, 150);
    else           glColor3ub(255, 220, 100);
    glBegin(GL_QUADS);
    glVertex2i(222, 55);
    glVertex2i(229, 55);
    glVertex2i(229, 65);
    glVertex2i(222, 65);
    glEnd();

    // ─────────────────────────────────────────────
    // Tail light (rear red light)
    // ─────────────────────────────────────────────
    glColor3ub(200, 30, 30);
    glBegin(GL_QUADS);
    glVertex2i(20, 55);
    glVertex2i(28, 55);
    glVertex2i(28, 70);
    glVertex2i(20, 70);
    glEnd();

    // ─────────────────────────────────────────────
    // Door line (car door line)
    // ─────────────────────────────────────────────
    glColor3ub(0, 0, 0);
    glLineWidth(1.5f);
    glBegin(GL_LINES);
    glVertex2i(105, 35);
    glVertex2i(105, 78);   // door 1
    glVertex2i(155, 35);
    glVertex2i(155, 78);   // door 2
    glEnd();
    glLineWidth(1.0f);

    // ─────────────────────────────────────────────
    // Pajero Wheels (two large SUV wheels)
    // ─────────────────────────────────────────────
    drawWheel(60, 30);
    drawWheel(180, 30);

    // ─────────────────────────────────────────────
    // PAJERO logo (text on the rear side of the car)
    // Moved left, away from the door
    // ─────────────────────────────────────────────
    glColor3ub(255, 255, 255);
    glRasterPos2f(35, 50);
    const char* logo = "PAJERO";
    while (*logo)
    {
        glutBitmapCharacter(GLUT_BITMAP_HELVETICA_12, *logo++);
    }

    // ─────────────────────────────────────────────
    // HORN ANIMATION - Horn plays when H is pressed
    // Sound waves come from the front of the car as arcs
    // "BEEP! BEEP!" also show the text
    // ─────────────────────────────────────────────
    if (hornActive)
    {
        // Sound wave arcs (from the front of the car)
        // three curves in yellow and orange
        glColor3ub(255, 200, 0);
        glLineWidth(3.0f);

        // First arc (small and near)
        glBegin(GL_LINE_STRIP);
        for (int i = -30; i <= 30; i += 5)
        {
            float angle = i * PI / 180.0f;
            glVertex2f(240 + 12 * cosf(angle), 50 + 12 * sinf(angle));
        }
        glEnd();

        // Second arc (medium)
        glColor3ub(255, 150, 0);
        glBegin(GL_LINE_STRIP);
        for (int i = -35; i <= 35; i += 5)
        {
            float angle = i * PI / 180.0f;
            glVertex2f(245 + 22 * cosf(angle), 50 + 22 * sinf(angle));
        }
        glEnd();

        // Third arc (large and far)
        glColor3ub(255, 80, 0);
        glBegin(GL_LINE_STRIP);
        for (int i = -40; i <= 40; i += 5)
        {
            float angle = i * PI / 180.0f;
            glVertex2f(250 + 32 * cosf(angle), 50 + 32 * sinf(angle));
        }
        glEnd();
        glLineWidth(1.0f);

        // "BEEP! BEEP!" text
        glColor3ub(255, 0, 0);
        glRasterPos2f(255, 95);
        const char* hornText = "BEEP! BEEP!";
        while (*hornText)
        {
            glutBitmapCharacter(GLUT_BITMAP_HELVETICA_18, *hornText++);
        }
    }

    glPopMatrix();
}

// ════════════════════════════════════════════════════════
// Function for drawing one student (with school/college dress)
// dressType = 0 -> School dress (white shirt + blue pants)
// dressType = 1 -> College dress (white shirt + black pants + tie)
// ════════════════════════════════════════════════════════
void drawStudent(int x, int y, int dressType)
{
    (void)x;
    (void)y;
    glPushMatrix();
    glTranslatef(x, y, 0);

    // ─────────────────────────────────────────────
    // Head (head - skin color)
    // ─────────────────────────────────────────────
    if (isNight_S) glColor3ub(180, 140, 100);
    else           glColor3ub(240, 200, 160);
    DrawCircle(0, 55, 7, 30);

    // ─────────────────────────────────────────────
    // Hair (hair - black)
    // ─────────────────────────────────────────────
    glColor3ub(30, 20, 10);
    glBegin(GL_TRIANGLES);
    glVertex2i(-7, 57);
    glVertex2i(7, 57);
    glVertex2i(0, 64);
    glEnd();
    glBegin(GL_QUADS);
    glVertex2i(-7, 55);
    glVertex2i(7, 55);
    glVertex2i(7, 60);
    glVertex2i(-7, 60);
    glEnd();

    // ─────────────────────────────────────────────
    // shirt (shirt - white - same for both dress types)
    // ─────────────────────────────────────────────
    glColor3ub(255, 255, 255);
    glBegin(GL_QUADS);
    glVertex2i(-9, 30);
    glVertex2i(9, 30);
    glVertex2i(9, 48);
    glVertex2i(-9, 48);
    glEnd();

    // Shirt collar (collar)
    glColor3ub(220, 220, 220);
    glBegin(GL_TRIANGLES);
    glVertex2i(-4, 48);
    glVertex2i(0, 44);
    glVertex2i(-2, 48);
    glEnd();
    glBegin(GL_TRIANGLES);
    glVertex2i(4, 48);
    glVertex2i(0, 44);
    glVertex2i(2, 48);
    glEnd();

    // ─────────────────────────────────────────────
    // Tie or ribbon based on dress type
    // ─────────────────────────────────────────────
    if (dressType == 1)  // College - black tie
    {
        glColor3ub(20, 20, 20);
        glBegin(GL_TRIANGLES);
        glVertex2i(-2, 45);
        glVertex2i(2, 45);
        glVertex2i(0, 42);
        glEnd();
        glBegin(GL_QUADS);
        glVertex2i(-2, 42);
        glVertex2i(2, 42);
        glVertex2i(2, 32);
        glVertex2i(-2, 32);
        glEnd();
    }
    else  // School - red ribbon/tie
    {
        glColor3ub(200, 30, 30);
        glBegin(GL_TRIANGLES);
        glVertex2i(-2, 45);
        glVertex2i(2, 45);
        glVertex2i(0, 42);
        glEnd();
        glBegin(GL_QUADS);
        glVertex2i(-2, 42);
        glVertex2i(2, 42);
        glVertex2i(2, 35);
        glVertex2i(-2, 35);
        glEnd();
    }

    // ─────────────────────────────────────────────
    // Arms on both sides
    // ─────────────────────────────────────────────
    glColor3ub(255, 255, 255);  // White shirt sleeves
    // Left hand
    glBegin(GL_QUADS);
    glVertex2i(-13, 30);
    glVertex2i(-9, 30);
    glVertex2i(-9, 48);
    glVertex2i(-13, 48);
    glEnd();
    // Right hand
    glBegin(GL_QUADS);
    glVertex2i(9, 30);
    glVertex2i(13, 30);
    glVertex2i(13, 48);
    glVertex2i(9, 48);
    glEnd();

    // Palm (palm)
    if (isNight_S) glColor3ub(180, 140, 100);
    else           glColor3ub(240, 200, 160);
    DrawCircle(-11, 28, 2.5, 15);
    DrawCircle(11, 28, 2.5, 15);

    // ─────────────────────────────────────────────
    // Pants: different color based on dress type
    // School = blue, College = black
    // ─────────────────────────────────────────────
    if (dressType == 0)
    {
        if (isNight_S) glColor3ub(20, 30, 70);
        else           glColor3ub(40, 60, 130);  // School - blue pants
    }
    else
    {
        if (isNight_S) glColor3ub(15, 15, 15);
        else           glColor3ub(35, 35, 35);   // College - black pants
    }

    // Left leg
    glBegin(GL_QUADS);
    glVertex2i(-8, 10);
    glVertex2i(-2, 10);
    glVertex2i(-2, 30);
    glVertex2i(-8, 30);
    glEnd();
    // Right leg
    glBegin(GL_QUADS);
    glVertex2i(2, 10);
    glVertex2i(8, 10);
    glVertex2i(8, 30);
    glVertex2i(2, 30);
    glEnd();

    // ─────────────────────────────────────────────
    // Shoes (shoes - black)
    // ─────────────────────────────────────────────
    glColor3ub(0, 0, 0);
    glBegin(GL_QUADS);
    glVertex2i(-9, 5);
    glVertex2i(-1, 5);
    glVertex2i(-1, 11);
    glVertex2i(-9, 11);
    glEnd();
    glBegin(GL_QUADS);
    glVertex2i(1, 5);
    glVertex2i(9, 5);
    glVertex2i(9, 11);
    glVertex2i(1, 11);
    glEnd();

    glPopMatrix();
}

// ════════════════════════════════════════════════════════
// Five students in front of the school (school dress)
// ════════════════════════════════════════════════════════
void SchoolStudents()
{
    // Place in front of the school building between x=400 and x=700
    drawStudent(420, 115, 0);   // Student 1
    drawStudent(450, 115, 0);   // Student 2
    drawStudent(480, 115, 0);   // Student 3
    drawStudent(620, 115, 0);   // Student 4
    drawStudent(660, 115, 0);   // Student 5
}

// ════════════════════════════════════════════════════════
// Five students in front of the college (college dress)
// ════════════════════════════════════════════════════════
void CollegeStudents()
{
    // Place in front of the college building between x=730 and x=1180
    drawStudent(760, 115, 1);   // Student 1
    drawStudent(795, 115, 1);   // Student 2
    drawStudent(870, 115, 1);   // Student 3 (near the entrance)
    drawStudent(1080, 115, 1);  // Student 4
    drawStudent(1130, 115, 1);  // Student 5
}

// ════════════════════════════════════════════════════════
// NUHA CAR - white sedan car
// Runs only at night
// The car body shows "NUHA"
// ════════════════════════════════════════════════════════
void NuhaCar()
{
    glPushMatrix();
    glTranslatef(nuhaX, 0, 0);

    // ─────────────────────────────────────────────
    // Nuha main body (lower part, white)
    // ─────────────────────────────────────────────
    glColor3ub(245, 245, 245);   // white
    glBegin(GL_QUADS);
    glVertex2i(15, 35);
    glVertex2i(195, 35);
    glVertex2i(195, 70);
    glVertex2i(15, 70);
    glEnd();

    // ─────────────────────────────────────────────
    // upper cabin (smooth sedan cabin shape)
    // ─────────────────────────────────────────────
    glColor3ub(230, 230, 230);
    glBegin(GL_POLYGON);
    glVertex2i(40, 70);
    glVertex2i(60, 100);
    glVertex2i(160, 100);
    glVertex2i(180, 70);
    glEnd();

    // ─────────────────────────────────────────────
    // Front Windshield (sloped front glass)
    // ─────────────────────────────────────────────
    glColor3ub(170, 200, 230);
    glBegin(GL_POLYGON);
    glVertex2i(120, 75);
    glVertex2i(135, 98);
    glVertex2i(158, 98);
    glVertex2i(175, 75);
    glEnd();

    // ─────────────────────────────────────────────
    // Side Window (rear window)
    // ─────────────────────────────────────────────
    glColor3ub(150, 180, 215);
    glBegin(GL_QUADS);
    glVertex2i(65, 75);
    glVertex2i(115, 75);
    glVertex2i(115, 98);
    glVertex2i(65, 98);
    glEnd();

    // ─────────────────────────────────────────────
    // Driver - visible inside the windshield
    // ─────────────────────────────────────────────
    if (isNight_S) glColor3ub(180, 140, 100);
    else           glColor3ub(240, 200, 160);
    DrawCircle(150, 90, 5, 25);   // Head

    // Hair
    glColor3ub(40, 25, 10);
    glBegin(GL_TRIANGLES);
    glVertex2i(145, 92);
    glVertex2i(155, 92);
    glVertex2i(150, 96);
    glEnd();

    // Body with blue shirt
    glColor3ub(50, 80, 150);
    glBegin(GL_QUADS);
    glVertex2i(143, 78);
    glVertex2i(157, 78);
    glVertex2i(157, 86);
    glVertex2i(143, 86);
    glEnd();

    // ─────────────────────────────────────────────
    // Headlight (front light)
    // ─────────────────────────────────────────────
    glColor3ub(0, 0, 0);
    glBegin(GL_QUADS);
    glVertex2i(195, 40);
    glVertex2i(205, 40);
    glVertex2i(205, 60);
    glVertex2i(195, 60);
    glEnd();
    if (isNight_S) glColor3ub(255, 255, 200);
    else           glColor3ub(255, 230, 100);
    glBegin(GL_QUADS);
    glVertex2i(197, 55);
    glVertex2i(204, 55);
    glVertex2i(204, 62);
    glVertex2i(197, 62);
    glEnd();

    // ─────────────────────────────────────────────
    // Tail light (rear red light)
    // ─────────────────────────────────────────────
    glColor3ub(220, 30, 30);
    glBegin(GL_QUADS);
    glVertex2i(15, 55);
    glVertex2i(22, 55);
    glVertex2i(22, 65);
    glVertex2i(15, 65);
    glEnd();

    // Door line
    glColor3ub(150, 150, 150);
    glLineWidth(1.2f);
    glBegin(GL_LINES);
    glVertex2i(95, 35);
    glVertex2i(95, 73);
    glEnd();
    glLineWidth(1.0f);

    // ─────────────────────────────────────────────
    // "NUHA" text - on the car side body
    // ─────────────────────────────────────────────
    glColor3ub(20, 20, 20);    // Black on white
    glRasterPos2f(30, 50);
    const char* nuhaText = "NUHA";
    while (*nuhaText)
    {
        glutBitmapCharacter(GLUT_BITMAP_HELVETICA_18, *nuhaText++);
    }

    // Wheels
    drawWheel(50, 30);
    drawWheel(160, 30);

    glPopMatrix();
}

// ════════════════════════════════════════════════════════
// VOLVO XC40 CAR - red SUV
// Runs during both day and night
// The car body shows "VOLVO XC40"
// ════════════════════════════════════════════════════════
void VolvoXC40()
{
    glPushMatrix();
    glTranslatef(volvoX, 0, 0);

    // ─────────────────────────────────────────────
    // Volvo XC40 main body (lower part, red)
    // ─────────────────────────────────────────────
    if (isNight_S) glColor3ub(120, 20, 20);
    else           glColor3ub(200, 30, 30);   // red
    glBegin(GL_QUADS);
    glVertex2i(15, 35);
    glVertex2i(210, 35);
    glVertex2i(210, 75);
    glVertex2i(15, 75);
    glEnd();

    // ─────────────────────────────────────────────
    // upper cabin (XC40 boxy SUV cabin shape)
    // ─────────────────────────────────────────────
    if (isNight_S) glColor3ub(140, 25, 25);
    else           glColor3ub(225, 40, 40);
    glBegin(GL_POLYGON);
    glVertex2i(35, 75);
    glVertex2i(45, 110);
    glVertex2i(190, 110);
    glVertex2i(200, 75);
    glEnd();

    // ─────────────────────────────────────────────
    // Front Windshield
    // ─────────────────────────────────────────────
    if (isNight_S) glColor3ub(60, 90, 120);
    else           glColor3ub(180, 220, 240);
    glBegin(GL_POLYGON);
    glVertex2i(140, 78);
    glVertex2i(155, 107);
    glVertex2i(187, 107);
    glVertex2i(197, 78);
    glEnd();

    // ─────────────────────────────────────────────
    // Side Window
    // ─────────────────────────────────────────────
    if (isNight_S) glColor3ub(40, 70, 100);
    else           glColor3ub(170, 210, 235);
    glBegin(GL_QUADS);
    glVertex2i(50, 78);
    glVertex2i(135, 78);
    glVertex2i(135, 107);
    glVertex2i(50, 107);
    glEnd();

    // ─────────────────────────────────────────────
    // Driver - windshield
    // ─────────────────────────────────────────────
    if (isNight_S) glColor3ub(180, 140, 100);
    else           glColor3ub(240, 200, 160);
    DrawCircle(170, 98, 6, 25);   // Head

    // Hair
    glColor3ub(40, 25, 10);
    glBegin(GL_TRIANGLES);
    glVertex2i(164, 100);
    glVertex2i(176, 100);
    glVertex2i(170, 105);
    glEnd();

    // Body with blue shirt
    glColor3ub(30, 60, 130);
    glBegin(GL_QUADS);
    glVertex2i(163, 80);
    glVertex2i(178, 80);
    glVertex2i(178, 90);
    glVertex2i(163, 90);
    glEnd();

    // Steering wheel
    glColor3ub(20, 20, 20);
    DrawCircle(170, 82, 5, 20);
    if (isNight_S) glColor3ub(50, 50, 50);
    else           glColor3ub(80, 80, 80);
    DrawCircle(170, 82, 3, 15);

    // ─────────────────────────────────────────────
    // Headlight
    // ─────────────────────────────────────────────
    glColor3ub(0, 0, 0);
    glBegin(GL_QUADS);
    glVertex2i(210, 42);
    glVertex2i(220, 42);
    glVertex2i(220, 65);
    glVertex2i(210, 65);
    glEnd();
    if (isNight_S) glColor3ub(255, 255, 220);
    else           glColor3ub(255, 230, 100);
    glBegin(GL_QUADS);
    glVertex2i(212, 55);
    glVertex2i(219, 55);
    glVertex2i(219, 65);
    glVertex2i(212, 65);
    glEnd();

    // ─────────────────────────────────────────────
    // Tail light
    // ─────────────────────────────────────────────
    glColor3ub(180, 20, 20);
    glBegin(GL_QUADS);
    glVertex2i(15, 55);
    glVertex2i(22, 55);
    glVertex2i(22, 70);
    glVertex2i(15, 70);
    glEnd();

    // Door line
    glColor3ub(0, 0, 0);
    glLineWidth(1.5f);
    glBegin(GL_LINES);
    glVertex2i(100, 35);
    glVertex2i(100, 78);
    glVertex2i(145, 35);
    glVertex2i(145, 78);
    glEnd();
    glLineWidth(1.0f);

    // ─────────────────────────────────────────────
    // "VOLVO XC40" text - on the car side body
    // ─────────────────────────────────────────────
    glColor3ub(255, 255, 255);   // White on red
    glRasterPos2f(25, 50);
    const char* volvoText = "VOLVO XC40";
    while (*volvoText)
    {
        glutBitmapCharacter(GLUT_BITMAP_HELVETICA_18, *volvoText++);
    }

    // Wheels
    drawWheel(55, 30);
    drawWheel(170, 30);

    glPopMatrix();
}

// ════════════════════════════════════════════════════════
// STREETLIGHT - Function for drawing one streetlight
// The light turns on at night with a yellow glow
// During the day only the pole is visible
// ════════════════════════════════════════════════════════
void drawStreetlight(int x, int y)
{
    (void)x;
    (void)y;
    glPushMatrix();
    glTranslatef(x, y, 0);

    // ─────────────────────────────────────────────
    // Pole (long black pole)
    // ─────────────────────────────────────────────
    glColor3ub(40, 40, 40);
    glBegin(GL_QUADS);
    glVertex2i(-2, 0);
    glVertex2i(2, 0);
    glVertex2i(2, 60);
    glVertex2i(-2, 60);
    glEnd();

    // ─────────────────────────────────────────────
    // horizontal arm at the top
    // ─────────────────────────────────────────────
    glBegin(GL_QUADS);
    glVertex2i(-2, 58);
    glVertex2i(15, 58);
    glVertex2i(15, 62);
    glVertex2i(-2, 62);
    glEnd();

    // ─────────────────────────────────────────────
    // lamp holder/cover
    // ─────────────────────────────────────────────
    glColor3ub(60, 60, 60);
    glBegin(GL_QUADS);
    glVertex2i(11, 53);
    glVertex2i(19, 53);
    glVertex2i(19, 58);
    glVertex2i(11, 58);
    glEnd();

    // ─────────────────────────────────────────────
    // Lamp light turns on at night
    // ─────────────────────────────────────────────
    if (isNight_S)
    {
        // Glow effect (large outer halo)
        glColor4ub(255, 230, 100, 80);
        DrawCircle(15, 50, 18, 25);

        // Inner glow (small bright halo)
        glColor3ub(255, 240, 150);
        DrawCircle(15, 50, 10, 20);

        // brightest center
        glColor3ub(255, 255, 220);
        DrawCircle(15, 50, 5, 15);

        // Light beam (downward light cone as a triangle)
        glColor4ub(255, 240, 150, 60);
        glBegin(GL_TRIANGLES);
        glVertex2i(15, 50);
        glVertex2i(-15, 0);
        glVertex2i(45, 0);
        glEnd();
    }
    else
    {
        // Daytime: only the off bulb
        glColor3ub(180, 180, 180);
        DrawCircle(15, 50, 5, 15);
    }

    // ─────────────────────────────────────────────
    // Pole base (bottom base)
    // ─────────────────────────────────────────────
    glColor3ub(30, 30, 30);
    glBegin(GL_QUADS);
    glVertex2i(-5, 0);
    glVertex2i(5, 0);
    glVertex2i(5, 4);
    glVertex2i(-5, 4);
    glEnd();

    glPopMatrix();
}

// ════════════════════════════════════════════════════════
// STREETLIGHTS - 20 streetlights total on both sides of the road
// 10 in the upper row and 10 in the lower row (alternative position)
// All are on at night and off during the day
// ════════════════════════════════════════════════════════
void Streetlights()
{
    // Upper row near the footpath (y = 115)
    // 10 streetlights with equal spacing
    int spacing = 1200 / 10;   // One every 120 units
    for (int i = 0; i < 10; i++)
    {
        int x = 30 + i * spacing;
        drawStreetlight(x, 115);
    }

    // Lower row below the road (y = 5)
    // Placed between the upper-row lights (alternative position)
    for (int i = 0; i < 10; i++)
    {
        int x = 90 + i * spacing;
        // Draw inverted to place on the lower side
        glPushMatrix();
        glTranslatef(x, 5, 0);

        // Pole
        glColor3ub(40, 40, 40);
        glBegin(GL_QUADS);
        glVertex2i(-2, 0);
        glVertex2i(2, 0);
        glVertex2i(2, 55);
        glVertex2i(-2, 55);
        glEnd();

        // Horizontal arm (goes left toward the road)
        glBegin(GL_QUADS);
        glVertex2i(-15, 53);
        glVertex2i(2, 53);
        glVertex2i(2, 57);
        glVertex2i(-15, 57);
        glEnd();

        // Lamp holder
        glColor3ub(60, 60, 60);
        glBegin(GL_QUADS);
        glVertex2i(-19, 48);
        glVertex2i(-11, 48);
        glVertex2i(-11, 53);
        glVertex2i(-19, 53);
        glEnd();

        // Light turns on at night
        if (isNight_S)
        {
            glColor4ub(255, 230, 100, 80);
            DrawCircle(-15, 45, 18, 25);
            glColor3ub(255, 240, 150);
            DrawCircle(-15, 45, 10, 20);
            glColor3ub(255, 255, 220);
            DrawCircle(-15, 45, 5, 15);
        }
        else
        {
            glColor3ub(180, 180, 180);
            DrawCircle(-15, 45, 5, 15);
        }

        // Base
        glColor3ub(30, 30, 30);
        glBegin(GL_QUADS);
        glVertex2i(-5, 0);
        glVertex2i(5, 0);
        glVertex2i(5, 4);
        glVertex2i(-5, 4);
        glEnd();

        glPopMatrix();
    }
}

// ════════════════════════════════════════════════════════
// Bangladesh flag above the college
// Green background with a red circular disc
// 3D effect: flag waving animated with a sine wave
// ════════════════════════════════════════════════════════
void drawBangladeshFlag()
{
    glPushMatrix();
    glTranslatef(950, 350, 0);   // Position above the college

    // ─────────────────────────────────────────────
    // Flag pole drawn with a DDA line
    // ─────────────────────────────────────────────
    DDA_Line(0, 0, 0, 90, 0.3f, 0.2f, 0.0f);
    DDA_Line(1, 0, 1, 90, 0.4f, 0.25f, 0.0f);
    DDA_Line(2, 0, 2, 90, 0.3f, 0.2f, 0.0f);

    // Gold ball on top of the pole
    glColor3ub(220, 180, 40);
    DrawCircle(1, 92, 3, 15);

    // ─────────────────────────────────────────────
    // Flag waving according to the flagWave variable
    // The flag is drawn as small vertical strips
    // Each strip gets a separate y-offset from the sine function
    // ─────────────────────────────────────────────

    int flagWidth = 65;          // Total flag width
    int flagHeight = 40;         // Total flag height
    int flagBottom = 50;         // Bottom y position of the flag
    int strips = 20;             // Number of strips
    float stripWidth = (float)flagWidth / strips;

    // Draw the green background strip by strip
    if (isNight_S) glColor3ub(0, 90, 50);
    else           glColor3ub(0, 106, 78);   // Bangladesh flag green

    glBegin(GL_QUAD_STRIP);
    for (int i = 0; i <= strips; i++)
    {
        float fx = 3 + i * stripWidth;

        // Wave offset (sine wave) - for the 3D illusion
        float waveOffset = sinf(flagWave + i * 0.4f) * 5.0f;

        glVertex2f(fx, flagBottom + waveOffset);                      // bottom vertex
        glVertex2f(fx, flagBottom + flagHeight + waveOffset);         // top vertex
    }
    glEnd();

    // ─────────────────────────────────────────────
    // red disc (in the flag center, slightly left of center)
    // The disc in the Bangladesh flag is slightly left of center
    // ─────────────────────────────────────────────
    if (isNight_S) glColor3ub(180, 30, 30);
    else           glColor3ub(244, 42, 65);    // Bangladesh flag red

    // Circle position (shifted toward the left side of the flag)
    float circleCenterX = 3 + flagWidth * 0.45f;
    float circleCenterY = flagBottom + flagHeight / 2.0f;

    // Add wave offset to the circle position
    // 3D effect - the disc waves with the flag
    int circleStripIdx = (int)(circleCenterX - 3) / (int)stripWidth;
    float circleWaveOffset = sinf(flagWave + circleStripIdx * 0.4f) * 5.0f;

    DrawCircle(circleCenterX, circleCenterY + circleWaveOffset, 11, 30);

    // ─────────────────────────────────────────────
    // Flag shading for the 3D effect
    // Highlights on upper strips, shadows below
    // ─────────────────────────────────────────────
    glShadeModel(GL_SMOOTH);

    // Highlight overlay (light at the top)
    glBegin(GL_QUAD_STRIP);
    for (int i = 0; i <= strips; i++)
    {
        float fx = 3 + i * stripWidth;
        float waveOffset = sinf(flagWave + i * 0.4f) * 5.0f;

        // Highlight transparent
        glColor4ub(255, 255, 255, 30);
        glVertex2f(fx, flagBottom + flagHeight + waveOffset);
        glColor4ub(255, 255, 255, 0);
        glVertex2f(fx, flagBottom + flagHeight - 8 + waveOffset);
    }
    glEnd();

    glPopMatrix();
}

void Plane_S()
{
    glPushMatrix();
    glTranslatef(Plane_SX, 0, 0);
    if (isNight_S) glColor3ub(20,50,80);
    else glColor3ub(0,102,2);
    glBegin(GL_QUADS);
    glVertex2i(325,500);
    glVertex2i(500,500);
    glVertex2i(465,520);
    glVertex2i(360,520);
    glEnd();
    if (isNight_S) glColor3ub(150,20,20);
    else glColor3ub(249,4,0);
    glBegin(GL_TRIANGLES);
    glVertex2i(465,520);
    glVertex2i(500,500);
    glVertex2i(530,530);
    glEnd();
    glBegin(GL_QUADS);
    glVertex2i(400,480);
    glVertex2i(420,475);
    glVertex2i(420,500);
    glVertex2i(390,500);
    glEnd();
    glBegin(GL_QUADS);
    glVertex2i(390,520);
    glVertex2i(420,520);
    glVertex2i(420,545);
    glVertex2i(400,540);
    glEnd();
    if (isNight_S) glColor3ub(180,200,255);
    else glColor3ub(0,0,254);
    glBegin(GL_QUADS);
    glVertex2i(360,507);
    glVertex2i(377,507);
    glVertex2i(377,512);
    glVertex2i(360,512);
    glEnd();
    glBegin(GL_QUADS);
    glVertex2i(395,507);
    glVertex2i(412,507);
    glVertex2i(412,512);
    glVertex2i(395,512);
    glEnd();
    glBegin(GL_QUADS);
    glVertex2i(430,507);
    glVertex2i(447,507);
    glVertex2i(447,512);
    glVertex2i(430,512);
    glEnd();
    glPopMatrix();
}

void updatePlane_S(int value)
{
    (void)value;
    Plane_SX -= 5.0f;
    if (Plane_SX < -1200) Plane_SX = 1200.0f;
    glutPostRedisplay();
    glutTimerFunc(20, updatePlane_S, 0);
}

void Rain_S(int value)
{
    (void)value;
    if (Rain_Sday_S)
    {
        glColor3ub(197,226,247);
        glBegin(GL_LINES);
        for (int i=0; i<1000; i++)
        {
            int x=rand()%1200, y=rand()%600;
            glVertex2d(x,y);
            glVertex2d(x,y-10);
        }
        glEnd();
    }
}

void drawText_S(const char* text, float x, float y)
{
    (void)x;
    (void)y;
    glColor3ub(0,0,0);
    glRasterPos2f(x,y);
    while (*text)
    {
        glutBitmapCharacter(GLUT_BITMAP_HELVETICA_12,*text);
        text++;
    }
}
void drawText_S1(const char* text, float x, float y)
{
    (void)x;
    (void)y;
    glColor3ub(0,0,0);
    glRasterPos2f(x,y);
    while (*text)
    {
        glutBitmapCharacter(GLUT_BITMAP_HELVETICA_18,*text);
        text++;
    }
}

void timer(int)
{
    cloudSObj.movecloudS();
    glutPostRedisplay();
    glutTimerFunc(16, timer, 0);
}

// ════════════════════════════════════════════════════════
// DISPLAY FUNCTION - All new features are called here
// ════════════════════════════════════════════════════════
void drawScenery1()
{
    glClear(GL_COLOR_BUFFER_BIT);

    // Background scenery
    DaySky_S();

    // Mountains - Drawn after the sky but before the buildings
    // So the mountains stay in the background behind the buildings
    Mountains();

    BG();
    Sun_S();
    DayBuilding1_S();
    DayBuilding2_S();
    DayBuilding3_S();
    DayBuilding4_S();
    StationaryShop();
    Shade();
    School();
    College();

    // 2D transformations are applied to the trees
    Tree_S();

    Road_S();

    // Texts
    drawText_S("Stationary Shop", 140, 350);
    drawText_S1("School", 520, 230);
    drawText_S1("College", 915, 280);

    // ════════════════════════════════════════════════════════
    // STUDENTS - Visible only during the day; hidden at night
    // ════════════════════════════════════════════════════════
    if (!isNight_S)
    {
        // Show school students if they have not boarded the bus yet
        if (!schoolBoarded)
            SchoolStudents();

        // Show college students if they have not boarded the bus yet
        if (!collegeBoarded)
            CollegeStudents();
    }

    // ════════════════════════════════════════════════════════
    // STREETLIGHTS - 20 on both sides (10 + 10)
    // night, day off
    // ════════════════════════════════════════════════════════
    Streetlights();

    // ════════════════════════════════════════════════════════
    // VEHICLES - Different vehicles based on day/night mode
    // Day: two buses + Volvo XC40
    // Night: Pajero + Nuha + Volvo XC40
    // ════════════════════════════════════════════════════════
    if (!isNight_S)
    {
        // ─── day ─── 2 Bus + Volvo XC40
        Bus1();        // College Bus
        Bus2();        // School Bus
        VolvoXC40();   // Volvo XC40 (also runs during the day)
    }
    else
    {
        // ─── night ─── Pajero + Nuha + Volvo XC40 (buses stopped)
        PajeroCar();
        NuhaCar();
        VolvoXC40();   // Volvo XC40 (also runs at night)
    }

    Plane_S();
    cloudSObj.DaycloudS();
    Rain_S(0);

    // ════════════════════════════════════════════════════════
    // DDA Line - white center marker line on the road
    // ════════════════════════════════════════════════════════
    DDA_Line(0, 58, 1200, 58, 1.0f, 1.0f, 1.0f);

    // ════════════════════════════════════════════════════════
    // Mid-Point Line - upper road boundary line (yellow)
    // ════════════════════════════════════════════════════════
    MidPoint_Line(0, 115, 1200, 115, 1.0f, 1.0f, 0.0f);

    // ════════════════════════════════════════════════════════
    // Mid-Point Circle - a ring around the sun
    // ════════════════════════════════════════════════════════
    MidPoint_Circle(1000, 500, 70, 1.0f, 0.6f, 0.0f);
    MidPoint_Circle(1000, 500, 75, 1.0f, 0.4f, 0.0f);

    // ════════════════════════════════════════════════════════
    // Cohen-Sutherland Clipping - line clipping over the school area
    // The line enters the clipping window from outside
    // ════════════════════════════════════════════════════════
    CohenSutherland_Clip(200, 100, 900, 400, 1.0f, 0.0f, 1.0f);

    // ════════════════════════════════════════════════════════
    // 3D Object - rotating 3D box on the school roof (not a cube)
    // ════════════════════════════════════════════════════════
    draw3D_SchoolBox();

    // ════════════════════════════════════════════════════════
    // BANGLADESH FLAG - animated waving flag above the college
    // Always flies with a 3D wave effect
    // ════════════════════════════════════════════════════════
    drawBangladeshFlag();

    glFlush();
    glutSwapBuffers();
}

// ════════════════════════════════════════════════════════
// ✅ KEYBOARD CONTROLS
// N/D = night/day | R/T = rain on/off
//
// Bus 1 (College Bus): S = stop, G = go
// Bus 2 (School Bus):  F = stop, B = go
// Pajero Car: P = stop, L = go, H = HORN (play)
//
// Tree Transformation: W/X = up/down | Q/Z = rotate | +/- = scale
// ════════════════════════════════════════════════════════
void keyboard_S1(unsigned char key, int x, int y)
{
    (void)x;
    (void)y;
    switch (key)
    {
    // Day / Night
    case 'n':
    case 'N':
        isNight_S = true;
        glutPostRedisplay();
        break;
    case 'd':
    case 'D':
        isNight_S = false;
        glutPostRedisplay();
        break;

    // Rain on / off
    case 'r':
    case 'R':
        Rain_Sday_S = true;
        glutPostRedisplay();
        break;
    case 't':
    case 'T':
        Rain_Sday_S = false;
        glutPostRedisplay();
        break;

    // ✅ Bus 1 — College Bus controls
    case 's':
    case 'S':
        bus1Moving = false;
        break;   // Stop College Bus
    case 'g':
    case 'G':
        bus1Moving = true;
        break;   // Go College Bus

    // ✅ Bus 2 — School Bus controls
    case 'f':
    case 'F':
        bus2Moving = false;
        break;   // Stop School Bus
    case 'b':
    case 'B':
        bus2Moving = true;
        break;   // Go School Bus

    // ✅ Pajero controls
    case 'p':
    case 'P':
        pajeroMoving = false;
        break; // Stop Pajero
    case 'l':
    case 'L':
        pajeroMoving = true;
        break; // Go (Let go) Pajero

    // Pajero HORN - Horn plays when H is pressed
    case 'h':
    case 'H':
        hornActive = true;
        hornFrames = 30;            // Show visual horn for about 0.5 seconds
        printf("\a");               // System bell beep (heard in the terminal)
        fflush(stdout);
        glutPostRedisplay();
        break;

    // ✅ Tree Transformation controls
    case 'w':
    case 'W':
        treeTransY += 5.0f;
        glutPostRedisplay();
        break;
    case 'x':
    case 'X':
        treeTransY -= 5.0f;
        glutPostRedisplay();
        break;
    case 'q':
    case 'Q':
        treeRotAngle += 5.0f;
        glutPostRedisplay();
        break;
    case 'z':
    case 'Z':
        treeRotAngle -= 5.0f;
        glutPostRedisplay();
        break;
    case '+':
    case '=':
        treeScale += 0.1f;
        glutPostRedisplay();
        break;
    case '-':
    case '_':
        treeScale -= 0.1f;
        if (treeScale < 0.2f) treeScale = 0.2f;
        glutPostRedisplay();
        break;
    }
}

void specialKeyboard_S1(int key, int x, int y)
{
    (void)x;
    (void)y;
    switch (key)
    {
    case GLUT_KEY_UP:
        busSpeed += 1.0f;
        if (busSpeed > 20.0f) busSpeed = 20.0f;
        break;
    case GLUT_KEY_DOWN:
        busSpeed -= 1.0f;
        if (busSpeed < 0.0f) busSpeed = 0.0f;
        break;
    }
    glutPostRedisplay();
}

void mouse_S1(int button, int state, int x, int y)
{
    (void)x;
    (void)y;
    if (state == GLUT_DOWN)
    {
        if (button == GLUT_LEFT_BUTTON)  isNight_S=true;
        if (button == GLUT_RIGHT_BUTTON) isNight_S=false;
        glutPostRedisplay();
    }
}

// ════════════════════════════════════════════════════════
// Keyboard command help: print command list in the console
// This prints when the program starts
// ════════════════════════════════════════════════════════
void printKeyboardCommands()
{
    printf("\n");
    printf("================================================================\n");
    printf("           SCENERY KEYBOARD COMMANDS / SHORTCUTS\n");
    printf("================================================================\n");
    printf("\n");
    printf(" >>> DAY / NIGHT MODE\n");
    printf("    D / d     -->  Day Mode (din mode)\n");
    printf("    N / n     -->  Night Mode (rat mode)\n");
    printf("\n");
    printf(" >>> WEATHER\n");
    printf("    R / r     -->  Rain ON  (bristi shuru)\n");
    printf("    T / t     -->  Rain OFF (bristi bondho)\n");
    printf("\n");
    printf(" >>> COLLEGE BUS (Bus 1 - dine cholbe)\n");
    printf("    S / s     -->  STOP College Bus\n");
    printf("    G / g     -->  GO   College Bus\n");
    printf("\n");
    printf(" >>> SCHOOL BUS (Bus 2 - dine cholbe)\n");
    printf("    F / f     -->  STOP School Bus\n");
    printf("    B / b     -->  GO   School Bus\n");
    printf("\n");
    printf(" >>> PAJERO CAR (rate cholbe)\n");
    printf("    P / p     -->  STOP Pajero\n");
    printf("    L / l     -->  GO   Pajero (Let go)\n");
    printf("    H / h     -->  HORN (BEEP! BEEP!) bajao\n");
    printf("\n");
    printf(" >>> TREE TRANSFORMATION\n");
    printf("    W / w     -->  Tree upore sorao  (Translation +Y)\n");
    printf("    X / x     -->  Tree niche sorao  (Translation -Y)\n");
    printf("    Q / q     -->  Tree ghurao        (Rotation +)\n");
    printf("    Z / z     -->  Tree ulto ghurao   (Rotation -)\n");
    printf("    + / =     -->  Tree boro koro     (Scale up)\n");
    printf("    - / _     -->  Tree choto koro    (Scale down)\n");
    printf("\n");
    printf(" >>> BUS SPEED CONTROL (arrow keys)\n");
    printf("    UP arrow    -->  Bus speed barao\n");
    printf("    DOWN arrow  -->  Bus speed komao\n");
    printf("\n");
    printf(" >>> MOUSE\n");
    printf("    Left Click  -->  Night Mode\n");
    printf("    Right Click -->  Day Mode\n");
    printf("\n");
    printf("================================================================\n");
    printf(" SCENERY INFO:\n");
    printf("   * Dine cholbe : College Bus + School Bus + Volvo XC40\n");
    printf("   * Rate cholbe : Pajero + Nuha + Volvo XC40 (Bus bondho)\n");
    printf("   * Rate rastar 20 ta streetlight jole\n");
    printf("   * Rate students thake na (school/college er samne)\n");
    printf("   * Bangladesh er pataka College er upore shobshomoy ure\n");
    printf("================================================================\n\n");
}

// ════════════════════════════════════════════════════════
// KEYBOARD HELP — Scene 2 (SAKIB)
// ════════════════════════════════════════════════════════
void printKeyboardCommands_S2()
{
    printf("\n");
    printf("================================================================\n");
    printf("        SCENE 2 (SAKIB) - KEYBOARD COMMANDS / SHORTCUTS\n");
    printf("================================================================\n");
    printf(" >>> DAY / NIGHT MODE\n");
    printf("    D / d        -->  Day Mode\n");
    printf("    N / n        -->  Night Mode\n");
    printf("\n");
    printf(" >>> PAUSE / RESUME (toggle for all moving objects)\n");
    printf("    SPACE        -->  Pause / resume cargo, car, bus,\n");
    printf("                       train, clouds, sun and moon\n");
    printf("\n");
    printf(" >>> SPEED CONTROL (arrow keys)\n");
    printf("    UP / DOWN    -->  Train speed +/-\n");
    printf("    RIGHT / LEFT -->  Sun speed +/-  (day)\n");
    printf("                       Moon speed +/- (night)\n");
    printf("    PAGE UP/DOWN -->  Cargo Truck speed +/-\n");
    printf("\n");
    printf(" >>> MOUSE\n");
    printf("    Left Click   -->  Pause/resume train\n");
    printf("================================================================\n\n");
}

// ════════════════════════════════════════════════════════
// KEYBOARD HELP — Scene 3 (Sabbir)
// ════════════════════════════════════════════════════════
void printKeyboardCommands_S3()
{
    printf("\n");
    printf("================================================================\n");
    printf("        SCENE 3 (SABBIR) - KEYBOARD COMMANDS / SHORTCUTS\n");
    printf("================================================================\n");
    printf(" >>> DAY / NIGHT MODE\n");
    printf("    D / d        -->  Day Mode\n");
    printf("    N / n        -->  Night Mode\n");
    printf("\n");
    printf(" >>> SPEED CONTROL (arrow keys)\n");
    printf("    DAY:\n");
    printf("      UP / DOWN    -->  Car  speed +/-\n");
    printf("      RIGHT/ LEFT  -->  Ambulance speed +/-\n");
    printf("    NIGHT:\n");
    printf("      UP / DOWN    -->  Plane speed +/-\n");
    printf("\n");
    printf(" >>> MOUSE\n");
    printf("    Left  Click  -->  Pause/resume car\n");
    printf("    Right Click  -->  Pause/resume night train\n");
    printf("================================================================\n\n");
}

// ════════════════════════════════════════════════════════
// PRINT THE ACTIVE SCENE'S KEYBOARD HELP
// ════════════════════════════════════════════════════════
void printCurrentSceneCommands()
{
    if      (currentScene == 1) printKeyboardCommands();
    else if (currentScene == 2) printKeyboardCommands_S2();
    else                        printKeyboardCommands_S3();
}

void myInit()
{
    glClearColor(1,1,1,0);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluOrtho2D(0.0, 1200.0, 0.0, 600.0);

    // Enable blending for streetlight glow and flag shading
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
}



// ============================
// SCENE 2 (SAKIB)
// ============================

bool scenarioSAKIB = true;


/// **************************************************************************************************************************************************
/// ******************************************************** >>> SAKIB SADMAN <<< ************************************************************************
/// **************************************************************************************************************************************************
bool isDay = true;

/// #############  Circle  #############
void circle(float centerX, float centerY, float radius)
{
    glBegin(GL_POLYGON);
    for(int i = 0; i < 360; i++)
    {
        float pi = 3.1416;
        float A  = (i*2*pi)/180 ;
        float r  = radius;
        float x = r * cos(A);
        float y = r * sin(A);
        glVertex2f(x + centerX, y + centerY );
    }
    glEnd();
}

void halfCircle(float centerX, float centerY, float radius)
{
    glBegin(GL_POLYGON);
    for(int i = 0; i <= 180; i++)
    {
        float pi = 3.1416;
        float A  = (i*pi)/180 ;
        float r  = radius;
        float x = r * cos(A);
        float y = r * sin(A);
        glVertex2f(x + centerX, y + centerY );
    }
    glEnd();
}

/// #############  Sun  #############
float moveSun = 0.0f;
float sunSpeed =0.3f;
float savedSunSpeed = 0.0f;
bool sunPaused = false;

void sun()
{
    if(isDay)
    {
        glPushMatrix();
        glTranslatef(moveSun, 0, 0);
        glColor3f(1,1,0);
        circle(50,650,35);
        glPopMatrix();
    }
}

void updateSun(int value)
{
    (void)value;
    if(!sunPaused)
    {
        moveSun += sunSpeed;
        if (moveSun > 1050)
        {
            moveSun = -200;
        }

        glutPostRedisplay();
    }

    glutTimerFunc(16, updateSun, 0);
}

/// ############# Moon #############
float moveMoon = 0;
float moonSpeed =0.3f;
float savedMoonSpeed = 0.0f;
bool moonPaused = false;

void moon()
{
    if(!isDay)
    {
        glPushMatrix();
        glTranslatef(moveMoon, 0, 0);

        glColor3f(1,1,1);
        circle(850,650,40);

        glColor3f(0.10f, 0.13f, 0.22f);
        circle(860,660,40);
        glPopMatrix();
    }
}

void updateMoon(int value)
{
    (void)value;
    if(!moonPaused)
    {
        moveMoon -= moonSpeed;
        if (moveMoon < -940)
        {
            moveMoon = 200;
        }

        glutPostRedisplay();
    }
    glutTimerFunc(16, updateMoon, 0);
}

/// #############  SKY  #############
void sky()
{
    glBegin(GL_QUADS);

    if(isDay)
        glColor3f(0.37f, 0.82f, 0.94f);
    else
        glColor3f(0.10f, 0.13f, 0.22f);

    glVertex2f(0,   200);
    glVertex2f(1000,200);
    glVertex2f(1000,700);
    glVertex2f(0,   700);
    glEnd();
}

/// #############  Cloud  #############

float V_moveCloud1 = 0.0f;
float V_cloudSpeed1 =1.0f;
float V_savedCloudSpeed1 = 0.0f;
bool V_cloudPaused1 = false;

float V_moveCloud2 = 0.0f;
float V_cloudSpeed2 =1.0f;
float V_savedCloudSpeed2 = 0.0f;
bool V_cloudPaused2 = false;

float V_moveCloud3 = 0.0f;
float V_cloudSpeed3 =1.0f;
float V_savedCloudSpeed3 = 0.0f;
bool V_cloudPaused3 = false;

float V_moveCloud4 = 0.0f;
float V_cloudSpeed4 =1.0f;
float V_savedCloudSpeed4 = 0.0f;
bool V_cloudPaused4 = false;

void V_cloud1()
{
    glPushMatrix();
    glTranslatef(V_moveCloud1, 0, 0);

    if (isDay)
        glColor3f(1.0f, 1.0f, 1.0f);
    else
        glColor3f(0.75f, 0.75f, 0.75f);

    int x = 200, y = 650, r = 20;
    circle(x,    y, r);
    circle(x-25, y+5, r);
    circle(x+25, y+5, r);
    circle(x-10, y+20, r-3);
    circle(x+10, y+20, r-3);

    glPopMatrix();
}

void V_cloud2()
{
    glPushMatrix();
    glTranslatef(V_moveCloud2, 0, 0);

    if (isDay)
        glColor3f(1.0f, 1.0f, 1.0f);
    else
        glColor3f(0.75f, 0.75f, 0.75f);

    circle(337,640,18);
    circle(365,640,20);
    circle(390,640,18);
    circle(350,632,20);
    circle(375,632,20);
    circle(355,648,20);
    circle(375,648,20);

    glPopMatrix();
}

void V_cloud3()
{
    glPushMatrix();
    glTranslatef(V_moveCloud3, 0, 0);

    if (isDay)
        glColor3f(1.0f, 1.0f, 1.0f);
    else
        glColor3f(0.75f, 0.75f, 0.75f);

    int x = 700, y = 650, r = 20;
    circle(x, y-15, r);
    circle(x+25, y-10, r);
    circle(x-25, y-10, r);
    circle(x-50, y, r);
    circle(x+50, y, r);
    circle(x+30, y+15, r+5);
    circle(x, y+25, r+5);
    circle(x-30, y+15, r+5);

    glBegin(GL_QUADS);
    glVertex2f(650,630);
    glVertex2f(750,630);
    glVertex2f(750,670);
    glVertex2f(650,670);
    glEnd();

    glPopMatrix();
}

void V_cloud4()
{
    glPushMatrix();
    glTranslatef(V_moveCloud4, 0, 0);

    if (isDay)
        glColor3f(1.0f, 1.0f, 1.0f);
    else
        glColor3f(0.75f, 0.75f, 0.75f);
    circle(830,640,20);
    circle(860,638,22);
    circle(890,640,20);
    circle(845,652,20);
    circle(870,655,28);

    glPopMatrix();
}

void V_updateCloud1(int value)
{
    (void)value;
    if(isDay)
    {
        if(!V_cloudPaused1)
        {
            V_moveCloud1 -= V_cloudSpeed1+1;
            if (V_moveCloud1 < -250)
            {
                V_moveCloud1 = 860;
            }

            glutPostRedisplay();
        }
    }
    else
    {
        if(!V_cloudPaused1)
        {
            V_moveCloud1 += V_cloudSpeed1+1;
            if (V_moveCloud1 >1000)
            {
                V_moveCloud1 = -250;
            }

            glutPostRedisplay();
        }
    }
    glutTimerFunc(16, V_updateCloud1, 0);
}

void V_updateCloud2(int value)
{
    (void)value;
    if(!V_cloudPaused2)
    {
        V_moveCloud2 -= V_cloudSpeed2+.3;
        if (V_moveCloud2 < -450)
        {
            V_moveCloud2 = 740;
        }

        glutPostRedisplay();
    }
    glutTimerFunc(9, V_updateCloud2, 0);
}

void V_updateCloud3(int value)
{
    (void)value;
    if(!V_cloudPaused3)
    {
        V_moveCloud3 -= V_cloudSpeed3;
        if (V_moveCloud3 < -800)
        {
            V_moveCloud3 = 420;
        }

        glutPostRedisplay();
    }

    glutTimerFunc(16, V_updateCloud3, 0);
}

void V_updateCloud4(int value)
{
    (void)value;
    if(isDay)
    {
        if(!V_cloudPaused4)
        {
            V_moveCloud4 -= V_cloudSpeed4+1;
            if (V_moveCloud4 < -900)
            {
                V_moveCloud4 = 250;
            }

            glutPostRedisplay();
        }
    }
    else
    {
        if(!V_cloudPaused4)
        {
            V_moveCloud4 += V_cloudSpeed4+2;
            if (V_moveCloud4 >250)
            {
                V_moveCloud4 = -940;
            }

            glutPostRedisplay();
        }
    }
    glutTimerFunc(16, V_updateCloud4, 0);
}

/// ##############################################################  Garden  ###############################################################
void garden()
{
    //Base
    if (isDay)
        glColor3f(0.0f, 0.5f, 0.0f);
    else
        glColor3f(0.1f, 0.3f, 0.1f);

    glBegin(GL_QUADS);
    glVertex2f(0,180);
    glVertex2f(1000,180);
    glVertex2f(1000,200);
    glVertex2f(0,200);
    glEnd();
    /// Triangle Tree
    int shift = 70;

    for(int i = 0; i< 67; i++)
    {
        glBegin(GL_QUADS);
        glColor3f(0.702,0.333,0.224);
        glVertex2f(15 + shift * i,205);
        glVertex2f(25 + shift * i,205);
        glVertex2f(25 + shift * i,220);
        glVertex2f(15 + shift * i,220);
        glEnd();

        glBegin(GL_TRIANGLES);
        glColor3f(0,0.32,0.004);

        glVertex2f(0  + shift * i,220);
        glVertex2f(40 + shift * i,220);
        glVertex2f(20 + shift * i,230);

        glVertex2f(10  + shift * i,225);
        glVertex2f(30 + shift * i,225);
        glVertex2f(20 + shift * i,235);

        glVertex2f(10  + shift * i,230);
        glVertex2f(30 + shift * i,230);
        glVertex2f(20 + shift * i,240);

        glEnd();

        /// Cloud shape tree
        if (isDay)
            glColor3f(0.0f, 0.5f, 0.0f);
        else
            glColor3f(0.1f, 0.3f, 0.1f);

        for(int i = 0; i<1000; i+=50)
        {
            halfCircle(i+20,190,25);
        }
    }
}

/// ##############################################################  Train  ###############################################################
float moveTrain = 0.0f;
float trainSpeed =1.0f;
float savedTrainSpeed = 0.0f;
bool trainPaused = false;

void train()
{
    glPushMatrix();
    glTranslatef(moveTrain, 0.0f, 0.0f);

    // Main body
    if (isDay)
        glColor3f(0.70f, 0.20f, 0.20f);
    else
        glColor3f(0.50f, 0.18f, 0.18f);

    glBegin(GL_POLYGON);
    glVertex2f(300.0f, 290.0f);
    glVertex2f(720.0f, 290.0f);
    glVertex2f(720.0f, 335.0f);
    glVertex2f(680.0f, 355.0f);
    glVertex2f(320.0f, 355.0f);
    glVertex2f(300.0f, 345.0f);
    glEnd();

    //Top stripe above windows
    if (isDay)
        glColor3f(0.20f, 0.70f, 0.18f);
    else
        glColor3f(0.15f, 0.35f, 0.15f);
    glBegin(GL_QUADS);
    glVertex2f(310.0f, 340.0f);
    glVertex2f(690.0f, 340.0f);
    glVertex2f(690.0f, 345.0f);
    glVertex2f(310.0f, 345.0f);
    glEnd();

    // Outline for top stripe
    glColor3f(0.05f, 0.05f, 0.05f);
    glLineWidth(2.0f);
    glBegin(GL_LINE_LOOP);
    glVertex2f(310.0f, 340.0f);
    glVertex2f(690.0f, 340.0f);
    glVertex2f(690.0f, 345.0f);
    glVertex2f(310.0f, 345.0f);
    glEnd();

    // === Bottom stripe below windows ===
    if (isDay)
    {
        glColor3f(0.95f, 0.12f, 0.18f);
    }
    else
    {
        glColor3f(0.55f, 0.15f, 0.15f);
        glBegin(GL_QUADS);
        glVertex2f(310.0f, 293.5f);
        glVertex2f(700.0f, 293.5f);
        glVertex2f(700.0f, 298.5f);
        glVertex2f(310.0f, 298.5f);
        glEnd();
    }

    // Outline for bottom stripe
    glColor3f(0.05f, 0.05f, 0.05f);
    glLineWidth(2.0f);
    glBegin(GL_LINE_LOOP);
    glVertex2f(310.0f, 293.5f);
    glVertex2f(700.0f, 293.5f);
    glVertex2f(700.0f, 298.5f);
    glVertex2f(310.0f, 298.5f);
    glEnd();

    // === Window row ===
    float wx = 340.0f;
    for (int i = 0; i < 6; ++i)
    {
        // window fill
        if (isDay)
            glColor3f(0.92f, 0.98f, 1.0f);
        else
            glColor3f(0.95f, 0.94f, 0.65f);

        glBegin(GL_QUADS);
        glVertex2f(wx, 305.0f);
        glVertex2f(wx + 52.0f, 305.0f);
        glVertex2f(wx + 52.0f, 333.0f);
        glVertex2f(wx, 333.0f);
        glEnd();

        // window frame
        glColor3f(0.06f, 0.06f, 0.06f);
        glLineWidth(4.0f);
        glBegin(GL_LINE_LOOP);
        glVertex2f(wx, 305.0f);
        glVertex2f(wx + 52.0f, 305.0f);
        glVertex2f(wx + 52.0f, 333.0f);
        glVertex2f(wx, 333.0f);
        glEnd();

        wx += 60.0f;
    }

    //   cabin
    if (isDay)
        glColor3f(0.38f, 0.84f, 1.0f);
    else
        glColor3f(0.18f, 0.64f, 0.80f);
    glBegin(GL_POLYGON);
    glVertex2f(300.0f, 305.0f);
    glVertex2f(318.0f, 315.0f);
    glVertex2f(318.0f, 332.0f);
    glVertex2f(300.0f, 340.0f);
    glEnd();

    // Front glass
    if (isDay)
        glColor3f(0.02f, 0.12f, 0.20f);
    else
        glColor3f(0.98f, 0.92f, 0.30f);
    glBegin(GL_POLYGON);
    glVertex2f(305.0f, 310.0f);
    glVertex2f(316.0f, 315.0f);
    glVertex2f(316.0f, 328.0f);
    glVertex2f(305.0f, 329.0f);
    glEnd();

    // Front headlight
    glColor3f(1.0f, 1.0f, 0.0f);
    glBegin(GL_QUADS);
    glVertex2f(298.0f, 300.0f);
    glVertex2f(305.0f, 300.0f);
    glVertex2f(305.0f, 305.0f);
    glVertex2f(298.0f, 305.0f);
    glEnd();

    //Back light (yellow square at rear)
    glColor3f(1.0f, 1.0f, 0.0f);
    glBegin(GL_QUADS);
    glVertex2f(715.0f, 300.0f);
    glVertex2f(720.0f, 300.0f);
    glVertex2f(720.0f, 308.0f);
    glVertex2f(715.0f, 308.0f);
    glEnd();

    // Back bumper trim
    glColor3f(0.1f, 0.1f, 0.1f);
    glBegin(GL_QUADS);
    glVertex2f(710.0f, 290.0f);
    glVertex2f(720.0f, 290.0f);
    glVertex2f(720.0f, 296.0f);
    glVertex2f(710.0f, 296.0f);
    glEnd();

    //Small underbody shadow
    glColor3f(0.08f, 0.08f, 0.08f);
    glBegin(GL_QUADS);
    glVertex2f(310.0f, 284.5f);
    glVertex2f(700.0f, 284.5f);
    glVertex2f(700.0f, 292.0f);
    glVertex2f(310.0f, 292.0f);
    glEnd();

    glPopMatrix();
}

void updateTrain(int value)
{
    (void)value;
    if (!trainPaused)
    {
        moveTrain -= trainSpeed;
        if (moveTrain < -800.0f)
        {
            moveTrain = 750.0f;
        }

        glutPostRedisplay();
    }
    glutTimerFunc(16, updateTrain, 0);
}


/// ##############################################################  Flyover  ###############################################################
void flyOver()
{
    ///Pillar
    if (isDay)
        glColor3f(0.55f, 0.55f, 0.55f);
    else
        glColor3f(0.30f, 0.30f, 0.30f);

    glBegin(GL_QUADS);
    for(int x = 50; x<1000; x+=100)
    {
        glVertex2f(x,   205);
        glVertex2f(x+15,205);
        glVertex2f(x+15,275);
        glVertex2f(x,   275);
    }
    glEnd();

    /// Pillar upper box
    if (isDay)
        glColor3f(0.55f, 0.55f, 0.55f);
    else
        glColor3f(0.30f, 0.30f, 0.30f);

    glBegin(GL_TRIANGLES);
    for(int x = 40; x<1000; x+=100)
    {
        glVertex2f(x,     275);
        glVertex2f(x+35,  275);
        glVertex2f(x+15,255);
    }
    glEnd();

    if(isDay)
        glColor3f(0.80f, 0.80f, 0.80f);
    else
        glColor3f(.4,.4,.4);

    glLineWidth(5);
    glBegin(GL_LINES);
    glVertex2f(0,   275);
    glVertex2f(1000,275);
    glEnd();

    ///Bridge body
    if (isDay)
        glColor3f(0.55f, 0.55f, 0.55f);
    else
        glColor3f(0.30f, 0.30f, 0.30f);

    glBegin(GL_QUADS);
    glVertex2f(0,   277);
    glVertex2f(1000,277);
    glVertex2f(1000,288);
    glVertex2f(0,   288);
    glEnd();
}

/// ##############################################################  Road  ###############################################################
void road()
{
    if (isDay)
        glColor3f(.37f, .37f, .37f);
    else
        glColor3f(0.15f, 0.15f, 0.15f);

    //Base Gray Color
    glBegin(GL_QUADS);
    glVertex2f(0,   0);
    glVertex2f(1000,0);
    glVertex2f(1000,40);
    glVertex2f(0,   40);
    glEnd();

    //Base white line
    if (isDay)
        glColor3f(1.0f, 1.0f, 1.0f);
    else
        glColor3f(0.6f, 0.6f, 0.6f);

    glLineWidth(10);
    glBegin(GL_LINES);
    glVertex2f(0,   40);
    glVertex2f(1000,40);
    glEnd();

    //Main Road
    glBegin(GL_QUADS);

    if(isDay)
        glColor3f(0.15f, 0.15f, 0.15f);
    else
        glColor3f(0,0,0);

    glVertex2f(0,   160);
    glVertex2f(1000,160);
    glVertex2f(1000,40);
    glVertex2f(0,   40);
    glEnd();

    //Upper white line of the road
    if (isDay)
        glColor3f(1.0f, 1.0f, 1.0f);
    else
        glColor3f(0.6f, 0.6f, 0.6f);

    glLineWidth(3);
    glBegin(GL_LINES);
    glVertex2f(0,   160);
    glVertex2f(1000,160);
    glEnd();

    //Upper gray color
    if (isDay)
        glColor3f(0.51f, 0.51f, 0.51f);
    else
        glColor3f(0.25f, 0.25f, 0.25f);

    glBegin(GL_QUADS);
    glVertex2f(0,   160);
    glVertex2f(1000,160);
    glVertex2f(1000,173);
    glVertex2f(0,   173);
    glEnd();

    //Road dash line
    if (isDay)
        glColor3f(1.0f, 1.0f, 1.0f);
    else
        glColor3f(0.6f, 0.6f, 0.6f);

    glLineWidth(3);
    glBegin(GL_LINES);
    for(int x = 0; x<1000; x+=60)
    {
        glVertex2f(x,   102);
        glVertex2f(x+30,102);
    }
    glEnd();
}

/// ##############################################################  Bus  ###################################################################
float V_moveBus = 0.0f;
float V_busSpeed =1.0f;
float V_savedBusSpeed = 0.0f;
float V_busTireAngle = 0.0f;
bool V_busPaused = false;

void bus()
{
    glPushMatrix();
    glTranslatef(V_moveBus, 0, 0);

    // --- BODY & LIGHTS (No Changes here) ---
    glBegin(GL_QUADS);
    if (isDay) glColor3f(1.00f, 0.60f, 0.29f);
    else       glColor3f(0.70f, 0.35f, 0.20f);

    glVertex2f(400, 130); glVertex2f(550, 130);
    glVertex2f(550, 190); glVertex2f(400, 190);

    glVertex2f(550, 130); glVertex2f(570, 130);
    glVertex2f(570, 160); glVertex2f(550, 190);
    glEnd();

    // FRONT Light
    if(isDay) glColor3f(1,1,1); else glColor3f(1,1,0);
    glBegin(GL_QUADS);
    glVertex2f(565, 135); glVertex2f(570, 135);
    glVertex2f(570, 142); glVertex2f(565, 142);
    if(!isDay) {
        glColor3f(1,1,.6);
        glVertex2f(570, 135); glVertex2f(640, 125);
        glVertex2f(640, 152); glVertex2f(570, 142);
    }
    // REAR LIGHT
    if(isDay) glColor3f(1,1,1); else glColor3f(1,0,0);
    glVertex2f(400, 135); glVertex2f(405, 135);
    glVertex2f(405, 142); glVertex2f(400, 142);
    glEnd();

    // WINDOWS
    if (isDay) glColor3f(0.92f, 1.0f, 0.996f); else glColor3f(1,1,.6);
    glBegin(GL_QUADS);
    glVertex2f(410, 160); glVertex2f(530, 160);
    glVertex2f(530, 180); glVertex2f(410, 180);
    glEnd();

    glColor3f(1.00f, 0.60f, 0.29f);
    glLineWidth(4);
    glBegin(GL_LINES);
    for(int x = 432; x<530; x+=25) {
        glVertex2f(x,160); glVertex2f(x,180);
    }
    glEnd();

    if (isDay) glColor3f(0.92f, 1.0f, 0.996f); else glColor3f(1,1,.6);
    glBegin(GL_QUADS);
    glVertex2f(533, 180); glVertex2f(550, 180);
    glVertex2f(565, 150); glVertex2f(533, 160);
    glEnd();

    // ==========================================
    // FIX: WHEELS (Logic corrected)
    // ==========================================

    // --- REAR TIRE ---
    glColor3f(0,0,0);
    halfCircle(425,130,12); // Fender

    glPushMatrix();
    glTranslatef(425, 130, 0);
    glRotatef(V_busTireAngle, 0.0, 0.0, 1.0);
    glTranslatef(-425, -130, 0);

    // 1. Tire Body
    if (isDay) glColor3f(0.8f, 0.8f, 0.8f);
    else       glColor3f(0.5f, 0.5f, 0.5f);
    circle(425,130,11); // <--- MOVED OUTSIDE ELSE

    // 2. Rim / Hubcap
    if (isDay) glColor3f(1.0f, 1.0f, 1.0f);
    else       glColor3f(0.7f, 0.7f, 0.7f);
    circle(425,130,5);  // <--- MOVED OUTSIDE ELSE

    // 3. Spokes
    glLineWidth(1);
    glBegin(GL_LINES);
    glVertex2f(414,130); glVertex2f(436,130);
    glEnd();
    glPopMatrix();

    // --- FRONT TIRE ---
    glColor3f(0,0,0);
    halfCircle(540,130,12); // Fender

    glPushMatrix();
    glTranslatef(540, 130, 0);
    glRotatef(V_busTireAngle, 0.0, 0.0, 1.0);
    glTranslatef(-540, -130, 0);

    // 1. Tire Body
    if (isDay) glColor3f(0.8f, 0.8f, 0.8f);
    else       glColor3f(0.5f, 0.5f, 0.5f);
    circle(540,130,11); // <--- MOVED OUTSIDE ELSE

    // 2. Rim / Hubcap
    if (isDay) glColor3f(1.0f, 1.0f, 1.0f);
    else       glColor3f(0.7f, 0.7f, 0.7f);
    circle(540,130,5);  // <--- MOVED OUTSIDE ELSE

    // 3. Spokes
    glLineWidth(1);
    glBegin(GL_LINES);
    glVertex2f(529,130); glVertex2f(551,130);
    glEnd();
    glPopMatrix();

    glPopMatrix();
}

void V_updateBus(int value)
{
    (void)value;
    if(!V_busPaused)
    {
        V_moveBus += V_busSpeed+1;
        if (V_moveBus > 700)
        {
            V_moveBus = -550;
        }
        V_busTireAngle -= 1.0f;
        glutPostRedisplay();
    }
    glutTimerFunc(2, V_updateBus, 0);


}
/// ######################################################## Cargo Track ########################################################
float V_moveCargo = 0.0f;
float V_cargoSpeed =3.0f;
float V_savedCargoSpeed = 0.0f;
float V_cargoTireAngle = 0.0f;
bool V_cargoPaused = false;

void cargoTruck()
{
    glPushMatrix();
    glTranslatef(V_moveCargo, 0, 0);

    /// Head and Body joint
    if (isDay)
        glColor3f(0.5f, 0.5f, 0.5f);
    else
        glColor3f(0.3f, 0.3f, 0.3f);

    glBegin(GL_QUADS);
    glVertex2f(760, 73);
    glVertex2f(730, 73);
    glVertex2f(730, 110);
    glVertex2f(760, 83);
    glEnd();

    ///  ********> Body <********
    if (isDay)
        glColor3f(0.51f, 0.86f, 0.92f);
    else
        glColor3f(0.22f, 0.46f, 0.55f);

    glBegin(GL_QUADS);
    glVertex2f(900, 83);
    glVertex2f(750, 83);
    glVertex2f(750, 150);
    glVertex2f(900, 150);
    glEnd();


    /// Head
    if (isDay)
        glColor3f(0.30f, 0.82f, 0.87f);
    else
        glColor3f(0.15f, 0.42f, 0.48f);

    /// upper quad
    glBegin(GL_QUADS);
    glVertex2f(745, 138);
    glVertex2f(715, 138);
    glVertex2f(690, 113);
    glVertex2f(745, 113);

    if (isDay)
        glColor3f(0.69f, 0.92f, 0.95f);
    else
        glColor3f(0.32f, 0.55f, 0.65f);

    glVertex2f(690, 113);
    glVertex2f(693, 111);
    glVertex2f(713, 132);
    glVertex2f(711, 135);

    if (isDay)
        glColor3f(0.30f, 0.82f, 0.87f);
    else
        glColor3f(0.15f, 0.42f, 0.48f);

    /// down quad
    glVertex2f(745, 75);
    glVertex2f(690, 70);
    glVertex2f(690, 113);
    glVertex2f(745, 113);

    glEnd();

    if (isDay)
        glColor3f(0.07f, 0.64f, 0.70f);
    else
        glColor3f(0.04f, 0.38f, 0.50f);

    glLineWidth(2);
    glBegin(GL_LINES);

    glVertex2f(740, 133);
    glVertex2f(717, 133);

    glVertex2f(740, 134);
    glVertex2f(740, 87);

    glVertex2f(740, 87);
    glVertex2f(720, 87);

    glVertex2f(720, 87);
    glVertex2f(710, 80);

    glVertex2f(710, 80);
    glVertex2f(693, 83);

    glVertex2f(717, 133);
    glVertex2f(693, 110);

    glVertex2f(693, 110);
    glVertex2f(693, 83);

    glEnd();

    /// window glass
    glColor3f(0,0,0);
    glBegin(GL_POLYGON);
    glVertex2f(718, 130);
    glVertex2f(737, 130);
    glVertex2f(737, 105);
    glVertex2f(697, 100);
    glVertex2f(697, 110);
    glEnd();

    /// inner glass
    if (isDay)
        glColor3f(0.92f, 1.0f, 0.996f);
    else
        glColor3f(0.60f, 0.75f, 0.78f);

    glBegin(GL_POLYGON);
    glVertex2f(720, 128);
    glVertex2f(735, 128);
    glVertex2f(735, 107);
    glVertex2f(699, 102);
    glVertex2f(701, 110);
    glEnd();

    ///******> door holder
    if (isDay)
        glColor3f(0.1f, 0.1f, 0.4f);
    else
        glColor3f(0.05f, 0.05f, 0.25f);

    glBegin(GL_QUADS);
    glVertex2f(735, 102);
    glVertex2f(735, 98);
    glVertex2f(727, 98);
    glVertex2f(727, 102);
    glEnd();

    /// *********>  REAR Light  <***********
    if(isDay)
        glColor3f(1,1,1);
    else
        glColor3f(1,0,0);

    glBegin(GL_QUADS);
    glVertex2f(895, 78);
    glVertex2f(900, 78);
    glVertex2f(900, 90);
    glVertex2f(895, 90);
    glEnd();


    /// *********>  FRONT Light  <***********
    if (isDay)
        glColor3f(1.0f, 1.0f, 0.0f);
    else
        glColor3f(0.8f, 0.8f, 0.2f);

    glBegin(GL_QUADS);
    glVertex2f(689, 82);
    glVertex2f(695, 85);
    glVertex2f(695, 89);
    glVertex2f(689, 89);

    if (isDay)
        glColor3f(1.0f, 0.68f, 0.016f);
    else
        glColor3f(0.8f, 0.5f, 0.01f);

    glVertex2f(689, 94);
    glVertex2f(695, 95);
    glVertex2f(695, 89);
    glVertex2f(689, 89);

    glEnd();

    if(!isDay)
    {
        glBegin(GL_QUADS);
        glColor3f(1.0f, 0.68f, 0.016f);
        glVertex2f(689, 94);
        glVertex2f(600, 97);
        glVertex2f(600, 50);
        glVertex2f(689, 84);

        glEnd();
    }

    /// Under The Body Black bar
    if (isDay)
        glColor3f(0.5f, 0.5f, 0.5f);
    else
        glColor3f(0.3f, 0.3f, 0.3f);

    glBegin(GL_QUADS);
    glVertex2f(900, 73);
    glVertex2f(730, 73);
    glVertex2f(725, 83);
    glVertex2f(900, 83);

    glEnd();

    /// Front Black Bumper
    if (isDay)
        glColor3f(0.5f, 0.5f, 0.5f);
    else
        glColor3f(0.3f, 0.3f, 0.3f);

    glBegin(GL_POLYGON);
    glVertex2f(690, 70);
    glVertex2f(730, 70);
    glVertex2f(730, 75);
    glVertex2f(695, 75);
    glVertex2f(695, 85);
    glVertex2f(685, 80);

    glEnd();

    /// ********> body design <********
    if (isDay)
        glColor3f(0.31f, 0.81f, 0.88f);
    else
        glColor3f(0.15f, 0.45f, 0.55f);

    glBegin(GL_QUADS);

    for(int x = 895; x>760; x-=12)
    {
        glVertex2f(x, 88);
        glVertex2f(x-7, 88);
        glVertex2f(x-7, 145);
        glVertex2f(x, 145);
    }
    glEnd();

    /// Body sky blue 3 quads
    if (isDay)
        glColor3f(0.0f, 0.0f, 0.0f);
    else
        glColor3f(0.4f, 0.6f, 0.7f);

    glBegin(GL_QUADS);
    glVertex2f(755, 145);
    glVertex2f(775, 145);
    glVertex2f(810, 88);
    glVertex2f(790, 88);

    glVertex2f(785, 145);
    glVertex2f(825, 145);
    glVertex2f(860, 88);
    glVertex2f(820, 88);

    glVertex2f(835, 145);
    glVertex2f(860, 145);
    glVertex2f(895, 88);
    glVertex2f(870, 88);

    glEnd();

    /// blue design shadow
    /// side shadow
    if (isDay)
        glColor3f(0.05f, 0.64f, 0.69f);
    else
        glColor3f(0.02f, 0.3f, 0.35f);

    glLineWidth(2);
    glBegin(GL_LINES);
    for(int x = 889; x>750; x-=12)
    {
        glVertex2f(x, 88);
        glVertex2f(x, 145);
    }
    glEnd();

    /// body up-down shadow
    if (isDay)
        glColor3f(0.05f, 0.64f, 0.69f);
    else
        glColor3f(0.02f, 0.28f, 0.32f);

    glLineWidth(1);
    glBegin(GL_LINES);
    for(int x = 895; x>760; x-=12)
    {
        glVertex2f(x, 88);
        glVertex2f(x-7, 88);

        glVertex2f(x, 145);
        glVertex2f(x-7, 145);
    }
    glEnd();

    /// REAR TIRE
    if (isDay)
        glColor3f(0.26f, 0.26f, 0.26f);
    else
        glColor3f(0.15f, 0.15f, 0.15f);

    halfCircle(865,69,14);

    if (isDay)
        glColor3f(1, 1, 1);
    else
        glColor3f(0.8f, 0.8f, 0.8f);

    halfCircle(865,69,12);

    glPushMatrix();
    glTranslatef(865, 69, 0);
    glRotatef(V_cargoTireAngle, 0.0, 0.0, 1.0);  // Rotate only the tire
    glTranslatef(-865, -69, 0);

    if (isDay)
        glColor3f(0.7f, 0.7f, 0.6f);
    else
        glColor3f(0.4f, 0.4f, 0.35f);

    circle(865,69,12);

    if (isDay)
        glColor3f(0.70f, 0.73f, 0.73f);
    else
        glColor3f(0.45f, 0.48f, 0.48f);

    circle(865,69,8);

    if (isDay)
        glColor3f(0.57f, 0.60f, 0.61f);
    else
        glColor3f(0.3f, 0.32f, 0.33f);

    circle(865,69,7);

    if (isDay)
        glColor3f(0.89f, 0.89f, 0.89f);
    else
        glColor3f(0.5f, 0.5f, 0.5f);

    circle(865,69,5);

    if (isDay)
        glColor3f(0.60f, 0.60f, 0.60f);
    else
        glColor3f(0.35f, 0.35f, 0.35f);

    circle(865,69,4);

    glPopMatrix();

    /// FRONT TIRE

    if (isDay)
        glColor3f(0.26f, 0.26f, 0.26f);
    else
        glColor3f(0.15f, 0.15f, 0.15f);

    halfCircle(725,69,14);

    if (isDay)
        glColor3f(1.0f, 1.0f, 1.0f);
    else
        glColor3f(0.8f, 0.8f, 0.8f);

    halfCircle(725,69,12);

    glPushMatrix();
    glTranslatef(725, 69, 0);
    glRotatef(V_cargoTireAngle, 0.0, 0.0, 1.0);
    glTranslatef(-725, -69, 0);

    // Front Tire
    if (isDay)
        glColor3f(0.7f, 0.7f, 0.6f);
    else
        glColor3f(0.45f, 0.45f, 0.4f);

    circle(725,69,12);

    if (isDay)
        glColor3f(0.70f, 0.73f, 0.73f);
    else
        glColor3f(0.45f, 0.48f, 0.48f);

    circle(725,69,8);

    if (isDay)
        glColor3f(0.57f, 0.60f, 0.61f);
    else
        glColor3f(0.35f, 0.38f, 0.39f);

    circle(725,69,7);

    if (isDay)
        glColor3f(0.89f, 0.89f, 0.89f);
    else
        glColor3f(0.45f, 0.45f, 0.45f);

    circle(725,69,5);

    if (isDay)
        glColor3f(0.60f, 0.60f, 0.60f);
    else
        glColor3f(0.35f, 0.35f, 0.35f);

    circle(725,69,4);

    if (isDay)
        glColor3f(1,1,1);
    else
        glColor3f(.5,.5,.5);

    glBegin(GL_TRIANGLES);
    glVertex2f(722,70);
    glVertex2f(728,70);
    glVertex2f(725,66);
    glEnd();

    glPopMatrix();
    glPopMatrix();
}

void V_updateCargo(int value)
{
    (void)value;
    if(!V_cargoPaused)
    {
        V_moveCargo -= V_cargoSpeed;
        if (V_moveCargo < -940)
        {
            V_moveCargo = 450;
        }
        V_cargoTireAngle += 1.0f;
        glutPostRedisplay();
    }
    glutTimerFunc(2, V_updateCargo, 0);


}

/// ##############################################################  Road Side Wall  ###############################################################
void roadSideWall()
{
    if (isDay)
        glColor3f(0.839f, 0.443f, 0.235f);
    else
        glColor3f(0.42f, 0.22f, 0.13f);

    glBegin(GL_QUADS);
    glVertex2f(0,   170);
    glVertex2f(1000,170);
    glVertex2f(1000,190);
    glVertex2f(0,   190);
    glEnd();

    //Breaks Line
    if (isDay)
        glColor3f(1.0f, 1.0f, 1.0f);
    else
        glColor3f(0.5f, 0.5f, 0.5f);

    glLineWidth(1);
    glBegin(GL_LINES);

    glVertex2f(0,   170);
    glVertex2f(1000,170);

    glVertex2f(0,   175);
    glVertex2f(1000,175);

    glVertex2f(0,   180);
    glVertex2f(1000,180);

    glVertex2f(0,   185);
    glVertex2f(1000,185);

    glVertex2f(0,   190);
    glVertex2f(1000,190);

    for(int x = 10; x<1000; x+=20)
    {
        glVertex2f(x,170);
        glVertex2f(x,175);

        glVertex2f(x+10,175);
        glVertex2f(x+10,180);

        glVertex2f(x,180);
        glVertex2f(x,185);

        glVertex2f(x+10,185);
        glVertex2f(x+10,190);
    }

    glEnd();

    //Upper 2 lines
    if (isDay)
        glColor3f(1.0f, 1.0f, 1.0f);
    else
        glColor3f(0.5f, 0.5f, 0.5f);

    glLineWidth(2);
    glBegin(GL_LINES);

    glVertex2f(0,   200);
    glVertex2f(1000,200);

    glVertex2f(0,   205);
    glVertex2f(1000,205);

    for(int i = 0; i< 1000; i+=45)
    {
        glLineWidth(1);
        glVertex2f(i, 190);
        glVertex2f(i, 205);

        glVertex2f(i+5, 190);
        glVertex2f(i+5, 205);
    }
    glEnd();

}
/// DDA FUNCTION ////////////////////////////////////////
void drawLineDDA(float x1, float y1, float x2, float y2) {
    float dx = x2 - x1;
    float dy = y2 - y1;
    float steps = fmax(fabs(dx), fabs(dy));

    float x_inc = dx / steps;
    float y_inc = dy / steps;

    float x = x1;
    float y = y1;

    glBegin(GL_POINTS);
    for (int i = 0; i <= steps; i++) {
        glVertex2i(round(x), round(y));
        x += x_inc;
        y += y_inc;
    }
    glEnd();
}

// Helper to draw a rectangle using 4 DDA lines
void drawRectDDA(float x1, float y1, float x2, float y2) {
    drawLineDDA(x1, y1, x2, y1); // Bottom
    drawLineDDA(x2, y1, x2, y2); // Right
    drawLineDDA(x2, y2, x1, y2); // Top
    drawLineDDA(x1, y2, x1, y1); // Left
}

// Fills a rectangle by drawing many horizontal DDA lines
void fillDDA(float x1, float y1, float x2, float y2) {
    for (float i = y1; i <= y2; i++) {
        drawLineDDA(x1, i, x2, i);
    }
}


/// ####################################################################### Building ###########################################################
void building()
{
    /// 1st Building
    if (isDay) glColor3f(0.92f, 0.92f, 0.92f);
    else glColor3f(0.55f, 0.55f, 0.55f);
    fillDDA(10, 200, 100, 525);

    // --- Top Cap ---
    if (isDay) glColor3f(1.0f, 1.0f, 1.0f);
    else glColor3f(0.6f, 0.6f, 0.6f);
    fillDDA(6, 525, 104, 535);

    // --- Windows ---
    for (int x = 18; x < 80; x += 27) {
        for (int y = 500; y > 200; y -= 60) {

            // Window Background (Border)
            if (isDay) glColor3f(1.0f, 1.0f, 1.0f);
            else glColor3f(0.15f, 0.07f, 0.03f);
            fillDDA(x - 2, y - 20, x + 22, y + 7);

            // Window Glass (Inner)
            if (isDay) glColor3f(0.52f, 0.78f, 0.96f);
            else glColor3f(1.0f, 1.0f, 0.5f);
            fillDDA(x, y - 20, x + 20, y + 5);
        }
    }

    // --- Horizontal White Decorative Strips ---
    if (isDay) glColor3f(1.0f, 1.0f, 1.0f);
    else glColor3f(0.6f, 0.6f, 0.6f);
    for (int y = 480; y > 200; y -= 60) {
        fillDDA(5, y - 15, 105, y);
    }

    glFlush();
    /// $$$$$$$$$$$$$$$$$$ 2nd Building $$$$$$$$$$$$$$
    glBegin(GL_QUADS);

    //body Left half
    if(isDay)
        glColor3f(0.90f, 0.80f, 0.69f);
    else
        glColor3f(0.45f, 0.40f, 0.35f);

    glVertex2f(90,  200);
    glVertex2f(135, 200);
    glVertex2f(135, 400);
    glVertex2f(90,  400);

    //right half
    if(isDay)
        glColor3f(0.83f, 0.73f, 0.63f);
    else
        glColor3f(0.50f, 0.45f, 0.40f);

    glVertex2f(135,  200);
    glVertex2f(180, 200);
    glVertex2f(180, 400);
    glVertex2f(135,  400);

    // Top
    if(isDay)
        glColor3f(0.45f, 0.24f, 0.13f);
    else
        glColor3f(0.25f, 0.15f, 0.10f);

    glVertex2f(90,  400);
    glVertex2f(180, 400);
    glVertex2f(165, 425);
    glVertex2f(105, 425);
    glEnd();

    // Left triangles
    if(isDay)
        glColor3f(0.90f, 0.80f, 0.69f);
    else
        glColor3f(0.45f, 0.40f, 0.35f);
    glBegin(GL_TRIANGLES);
    glVertex2f(135, 400);
    glVertex2f(115, 400);
    glVertex2f(135, 425);
    glEnd();

    // Right triangles
    if(isDay)
        glColor3f(0.83f, 0.73f, 0.63f);
    else
        glColor3f(0.50f, 0.45f, 0.40f);

    glBegin(GL_TRIANGLES);
    glVertex2f(135, 400);
    glVertex2f(155, 400);
    glVertex2f(135, 425);
    glEnd();

    // All border
    if(isDay)
        glColor3f(0.28f, 0.13f, 0.06f);
    else
        glColor3f(0.15f, 0.07f, 0.03f);

    glLineWidth(5);
    glBegin(GL_LINES);
    glVertex2f(88, 400);
    glVertex2f(115, 400);

    glVertex2f(115, 398);
    glVertex2f(135, 427);

    glVertex2f(135, 427);
    glVertex2f(155, 400);

    glVertex2f(153, 400);
    glVertex2f(182, 400);

    //body Lines
    glVertex2f(90, 340);
    glVertex2f(180,340);

    glVertex2f(90, 280);
    glVertex2f(180,280);

    glVertex2f(90, 220);
    glVertex2f(180,220);

    glEnd();

    //window
    //Outer quad
    glBegin(GL_QUADS);
    if(isDay)
        glColor3f(0.28f, 0.13f, 0.06f);
    else
        glColor3f(0.15f, 0.07f, 0.03f);

    for(int x = 100; x<180; x+=45)
    {
        for(int y = 385; y>200; y-=60)
        {
            glVertex2f(x,    y);
            glVertex2f(x+25, y);
            glVertex2f(x+25, y-30);
            glVertex2f(x,    y-30);
        }
    }

    if(isDay)
        glColor3f(0.67f, 0.77f, 0.89f);
    else
        glColor3f(1.0f, 1.0f, 0.5f);

    //inner quad
    for(int x = 102; x<180; x+=45)
    {
        for(int y = 382; y>200; y-=60)
        {
            glVertex2f(x,    y);
            glVertex2f(x+21, y);
            glVertex2f(x+21, y-25);
            glVertex2f(x,    y-25);
        }
    }
    glEnd();

    // On window border
    if(isDay)
        glColor3f(0.28f, 0.13f, 0.06f);
    else
        glColor3f(0.15f, 0.07f, 0.03f);
    glLineWidth(1);
    glBegin(GL_LINES);
    for(int x =100; x<180; x+=45)
        for(int y = 372; y>200; y-=60)
        {
            {
                glVertex2f(x,y);
                glVertex2f(x+25,y);

                glVertex2f(x+12.5,y+10);
                glVertex2f(x+12.5,y);
            }
        }

    glEnd();

    /// 3rd Building
    // Left side
    if (isDay)
        glColor3f(0.84f, 0.30f, 0.37f);
    else
        glColor3f(0.50f, 0.15f, 0.20f);

    glBegin(GL_QUADS);
    glVertex2f(190, 200);
    glVertex2f(235, 200);
    glVertex2f(235, 480);
    glVertex2f(190, 480);

    // Right side
    if (isDay)
        glColor3f(0.90f, 0.45f, 0.50f);
    else
        glColor3f(0.60f, 0.25f, 0.30f);

    glVertex2f(235, 200);
    glVertex2f(280, 200);
    glVertex2f(280, 480);
    glVertex2f(235, 480);

    //Top bar
    if (isDay)
        glColor3f(0.50f, 0.15f, 0.20f);
    else
        glColor3f(0.30f, 0.10f, 0.15f);

    glVertex2f(185, 490);
    glVertex2f(285, 490);
    glVertex2f(285, 475);
    glVertex2f(185, 475);

    if (isDay)
        glColor3f(0.50f, 0.15f, 0.20f);
    else
        glColor3f(0.30f, 0.10f, 0.15f);
    ;
    for(int y = 410; y>200; y-=70)
    {
        glVertex2f(185, y);
        glVertex2f(285, y);
        glVertex2f(285, y-10);
        glVertex2f(185, y-10);
    }

    glEnd();

    ///     window
    //   white border
    glBegin(GL_QUADS);
    if(isDay)
        glColor3f(1,1,1);
    else
        glColor3f(0.15f, 0.07f, 0.03f);

    for(int x = 198; x < 280; x += 47)
    {
        for(int y=454; y>220; y-=70)
        {
            glVertex2f(x,    y);
            glVertex2f(x+26, y);
            glVertex2f(x+26, y-34);
            glVertex2f(x,    y-34);
        }
    }
    glEnd();

    // blue
    if (isDay)
        glColor3f(0.36f, 0.54f, 0.66f);
    else
        glColor3f(1.0f, 1.0f, 0.5f);

    for(int x = 202; x < 280; x += 47)
    {
        for(int y=450; y>220; y-=70)
        {
            glBegin(GL_QUADS);
            glVertex2f(x,    y);
            glVertex2f(x+18, y);
            glVertex2f(x+18, y-27);
            glVertex2f(x,    y-27);
            glEnd();
        }
    }
    if(isDay)
        glColor3f(1,1,1);
    else
        glColor3f(0.15f, 0.07f, 0.03f);

    glLineWidth(2);
    glBegin(GL_LINES);
    for(int x = 198; x < 280; x += 47)
        for(int y=454; y>220; y-=70)
        {
            glVertex2f(x+13, y);
            glVertex2f(x+13, y-32);

            glVertex2f(x, y-13);
            glVertex2f(x+26, y-13);

            glVertex2f(x,    y-22);
            glVertex2f(x+26, y-22);

        }

    glEnd();

    ///              ***> 4th Building <***
    if (isDay)
        glColor3f(0.36f, 0.54f, 0.66f);
    else
        glColor3f(0.20f, 0.35f, 0.45f);

    glBegin(GL_QUADS);
    glVertex2f(300, 200);
    glVertex2f(400, 200);
    glVertex2f(400, 550);
    glVertex2f(300, 510);

    //Top White
    if (isDay)
        glColor3f(1,1,1);
    else
        glColor3f(0.75f, 0.75f, 0.75f);

    glVertex2f(299, 495);
    glVertex2f(401, 540);
    glVertex2f(401, 555);
    glVertex2f(299, 510);

    // Body white quard
    glVertex2f(300, 470);
    glVertex2f(400, 470);
    glVertex2f(400, 455);
    glVertex2f(300, 455);
    glEnd();

    if (isDay)
        glColor3f(1,1,1);
    else
        glColor3f(0.75f, 0.75f, 0.75f);

    glLineWidth(2);
    glBegin(GL_LINES);
    glVertex2f(320, 200);
    glVertex2f(320, 510);

    glVertex2f(340, 200);
    glVertex2f(340, 520);

    glVertex2f(360, 200);
    glVertex2f(360, 530);

    glVertex2f(380, 200);
    glVertex2f(380, 535);

    if (isDay)
        glColor3f(0.30f, 0.42f, 0.51f);
    else
        glColor3f(0.18f, 0.28f, 0.36f);


    for(int y = 455; y> 200; y-=30)
    {
        glVertex2f(300, y);
        glVertex2f(400, y);
    }
    glVertex2f(312, 500);
    glVertex2f(400, 500);


    glEnd();

    /// 6th Building
    glBegin(GL_QUADS);
    if(isDay)
        glColor3f(0.94f, 0.69f, 0.35f);
    else
        glColor3f(0.65f, 0.45f, 0.20f);

    //Body
    glVertex2f(550, 200);
    glVertex2f(640, 200);
    glVertex2f(640, 400);
    glVertex2f(550, 400);

    //top red
    if(isDay)
        glColor3f(1.0f, 0.0f, 0.0f);
    else
        glColor3f(0.6f, 0.0f, 0.0f);

    glVertex2f(550, 415);
    glVertex2f(640, 415);
    glVertex2f(640, 400);
    glVertex2f(550, 400);
    glEnd();

    if(isDay)
        glColor3f(0.94f, 0.69f, 0.35f);
    else
        glColor3f(0.65f, 0.45f, 0.20f);

    for(int x = 555; x<640; x+=13)
        circle(x,400,7);

    //body red lines
    if(isDay)
        glColor3f(1.0f, 0.0f, 0.0f);
    else
        glColor3f(0.6f, 0.0f, 0.0f);

    glLineWidth(4);
    glBegin(GL_LINES);

    glVertex2f(550, 290);
    glVertex2f(640, 290);

    glVertex2f(550, 350);
    glVertex2f(640, 350);

    glVertex2f(550, 230);
    glVertex2f(640, 230);
    glEnd();

    // Window white color
    if(isDay)
        glColor3f(1,1,1);
    else
        glColor3f(0.15f, 0.07f, 0.03f);

    glBegin(GL_QUADS);
    for(int x = 561; x<640; x+=40 )
    {
        for(int y = 395; y>200; y-=60)
        {

            glVertex2f(x,  y);
            glVertex2f(x+25, y);
            glVertex2f(x+25, y-30);
            glVertex2f(x,  y-30);
        }
    }
    // window blue glass
    if(isDay)
        glColor3f(0.44f, 0.63f, 0.78f);
    else
        glColor3f(1.0f, 1.0f, 0.5f);

    for(int x = 561; x<640; x+=40 )
    {
        for(int y = 395; y>200; y-=60)
        {
            glVertex2f(x+3,  y-3);
            glVertex2f(x+22, y-3);
            glVertex2f(x+22, y-27);
            glVertex2f(x+3,  y-27);
        }
    }
    glEnd();

    /// Window white line
    if(isDay)
        glColor3f(1,1,1);
    else
        glColor3f(0.15f, 0.07f, 0.03f);

    glLineWidth(2);
    glBegin(GL_LINES);
    for(int x = 561; x<640; x+=40)
    {
        for(int y = 385; y>200; y-=60)
        {
            glVertex2f(x,  y);
            glVertex2f(x+22, y);

            glVertex2f(x+12, y);
            glVertex2f(x+12, y-20);
        }
    }
    glEnd();

    /// 5th Building
    if (isDay)
        glColor3f(0.96f, 0.96f, 0.96f);
    else
        glColor3f(0.70f, 0.70f, 0.70f);

    glBegin(GL_QUADS);
    //Main Body
    glVertex2f(420, 200);
    glVertex2f(550, 200);
    glVertex2f(550, 440);
    glVertex2f(420, 440);

    //Upper box
    glVertex2f(440, 440);
    glVertex2f(530, 440);
    glVertex2f(530, 480);
    glVertex2f(440, 480);

    glVertex2f(450, 495);
    glVertex2f(520, 495);
    glVertex2f(520, 505);
    glVertex2f(450, 505);

    glVertex2f(460, 505);
    glVertex2f(510, 505);
    glVertex2f(510, 515);
    glVertex2f(460, 515);

    //Top Bar
    glVertex2f(470, 515);
    glVertex2f(500, 515);
    glVertex2f(500, 525);
    glVertex2f(470, 525);

    glEnd();

    //Body white bar
    if (isDay)
        glColor3f(1, 1, 1);
    else
        glColor3f(0.75f, 0.75f, 0.75f);

    glBegin(GL_QUADS);
    glVertex2f(415, 420);
    glVertex2f(555, 420);
    glVertex2f(555, 440);
    glVertex2f(415, 440);
    glEnd();

    // border shadow
    if (isDay)
        glColor3f(0.90f, 0.90f, 0.90f);
    else
        glColor3f(0.60f, 0.60f, 0.60f);

    glLineWidth(3);
    glBegin(GL_LINES);
    glVertex2f(417, 420);
    glVertex2f(553, 420);
    glEnd();

    //top white
    if (isDay)
        glColor3f(1, 1, 1);
    else
        glColor3f(0.75f, 0.75f, 0.75f);

    glBegin(GL_QUADS);
    glVertex2f(435, 495);
    glVertex2f(535, 495);
    glVertex2f(535, 480);
    glVertex2f(435, 480);
    glEnd();

    // border shadow
    if (isDay)
        glColor3f(0.90f, 0.90f, 0.90f);
    else
        glColor3f(0.60f, 0.60f, 0.60f);

    glLineWidth(3);
    glBegin(GL_LINES);
    glVertex2f(437, 479);
    glVertex2f(533, 479);
    glEnd();

    //blue glass
    if (isDay)
        glColor3f(0.38f, 0.54f, 0.66f);
    else
        glColor3f(0.20f, 0.35f, 0.45f);

    //body
    glBegin(GL_QUADS);
    for(int x = 435; x<550; x+=40)
    {
        glVertex2f(x, 200);
        glVertex2f(x+20, 200);
        glVertex2f(x+20, 400);
        glVertex2f(x, 400);
    }

    //top
    for(int x = 450; x<520; x+=20)
    {
        glVertex2f(x,    470);
        glVertex2f(x+11, 470);
        glVertex2f(x+11, 440);
        glVertex2f(x,    440);
    }
    glEnd();

    glColor3f(0.38f, 0.54f, 0.66f);
    glLineWidth(3);
    glBegin(GL_LINES);

    glVertex2f(455, 499);
    glVertex2f(515, 499);

    glVertex2f(465, 509);
    glVertex2f(505, 509);

    glVertex2f(475, 519);
    glVertex2f(495, 519);

    glEnd();

    //Flag
    if(isDay)
        glColor3f(0.00f, 0.42f, 0.31f);
    else
        glColor3f(0.00f, 0.25f, 0.18f);

    glBegin(GL_QUADS);
    glVertex2f(485, 555);
    glVertex2f(510, 555);
    glVertex2f(510, 540);
    glVertex2f(485, 540);
    glEnd();

    if(isDay)
        glColor3f(0.96f, 0.16f, 0.25f);
    else
        glColor3f(0.6f, 0.1f, 0.15f);

    circle(497.5, 547.5, 4);

    // Bamboo
    if(isDay)
        glColor3f(0.83f, 0.65f, 0.42f);
    else
        glColor3f(0.55f, 0.45f, 0.30f);

    glLineWidth(3);
    glBegin(GL_LINES);
    glVertex2f(485, 525);
    glVertex2f(485, 555);
    glEnd();



    /// 7th Building
    if (isDay)
        glColor3f(0.84f, 0.74f, 0.62f);
    else
        glColor3f(0.50f, 0.40f, 0.30f);

    //body
    glBegin(GL_QUADS);
    glVertex2f(640, 200);
    glVertex2f(720, 200);
    glVertex2f(720, 380);
    glVertex2f(640, 380);

    //window
    if(isDay)
        glColor3f(1, 1, 1);
    else
        glColor3f(0.15f, 0.07f, 0.03f);

    for(int y = 370; y>200; y-=30)
    {
        glVertex2f(647, y);
        glVertex2f(713, y);
        glVertex2f(713, y-21);
        glVertex2f(647, y-21);
    }

    if (isDay)
        glColor3f(0.52f, 0.78f, 0.96f);
    else
        glColor3f(0.94f, 0.69f, 0.35f);

    for(int y = 370; y>200; y-=30)
    {
        glVertex2f(650, y);
        glVertex2f(710, y);
        glVertex2f(710, y-15);
        glVertex2f(650, y-15);
    }
    glEnd();

    if(isDay)
        glColor3f(1, 1, 1);
    else
        glColor3f(0.15f, 0.07f, 0.03f);

    // window lines
    glLineWidth(1);
    glBegin(GL_LINES);
    for(int x = 670; x<710; x+=20)
        for(int y = 370; y>200; y-=30)
        {
            glVertex2f(x, y);
            glVertex2f(x, y-15);
        }
    glEnd();

    /// 8th Building
    if (isDay)
        glColor3f(0.39f, 0.30f, 0.32f);
    else
        glColor3f(0.19f, 0.15f, 0.16f);

    glBegin(GL_QUADS);
    glVertex2f(730, 200);
    glVertex2f(970, 200);
    glVertex2f(970, 430);
    glVertex2f(730, 430);
    glEnd();

    // top bar
    glColor3f(0.28f, 0.13f, 0.06f);
    glBegin(GL_QUADS);
    glVertex2f(725, 440);
    glVertex2f(975, 440);
    glVertex2f(975, 430);
    glVertex2f(725, 430);
    glEnd();

    //Window
    if(isDay)
        glColor3f(1,1,1);
    else
        glColor3f(0.15f, 0.07f, 0.03f);
    //4 corner window
    glBegin(GL_QUADS);
    for(int x=759; x<950; x+=150)
        for(int y = 400; y>250; y-=120)
        {
            glVertex2f(x, y);
            glVertex2f(x+32, y);
            glVertex2f(x+32, y-40);
            glVertex2f(x, y-40);
        }
    // middle 2 window
    for(int x=743; x<950; x+=182)
    {
        glVertex2f(x,    340);
        glVertex2f(x+32, 340);
        glVertex2f(x+32, 300);
        glVertex2f(x,    300);
    }
    glEnd();

    //Window
    if(isDay)
        glColor3f(1,1,1);
    else
        glColor3f(0.15f, 0.07f, 0.03f);
    //window white circle
    //4 corner
    for(int x = 759; x<940; x+=150)
        for(int y = 360; y>200; y-=120)
            for(int xx = x; xx<x+34; xx+=8)
                circle(xx,y,4);
    for(int x = 743; x<950; x+=182)
        for(int xx = x; xx<x+34; xx+=8)
            circle(xx,300,4);

    if(isDay)
        glColor3f(0.44f, 0.65f, 0.80f);
    else
        glColor3f(1.0f, 1.0f, 0.5f);
    glBegin(GL_QUADS);
    // blue glass
    for(int x=763; x<950; x+=150)
        for(int y = 397; y>250; y-=120)
        {
            glVertex2f(x,    y);
            glVertex2f(x+24, y);
            glVertex2f(x+24, y-34);
            glVertex2f(x,    y-34);
        }

    for(int x=747; x<950; x+=182)
    {
        glVertex2f(x,    337);
        glVertex2f(x+24, 337);
        glVertex2f(x+24, 303);
        glVertex2f(x,    303);
    }

    glEnd();

    // Lines of windows
    if(isDay)
        glColor3f(1,1,1);
    else
        glColor3f(0.15f, 0.07f, 0.03f);
    glLineWidth(3);
    glBegin(GL_LINES);
    for(int x = 775; x<940; x+=150)
        for(int y = 400; y>200; y-=120)
        {
            glVertex2f(x, y);
            glVertex2f(x, y-40);
        }

    // Middle window lines
    if(isDay)
        glColor3f(1,1,1);
    else
        glColor3f(0.15f, 0.07f, 0.03f);
    glLineWidth(3);
    glBegin(GL_LINES);
    for(int x = 759; x<950; x+=182)
    {
        glVertex2f(x, 340);
        glVertex2f(x, 300);
    }

    glEnd();

    /// ***> 9th Building <***
    if (isDay)
        glColor3f(0.51f, 0.73f, 0.75f);
    else
        glColor3f(0.29f, 0.42f, 0.43f);

    glBegin(GL_QUADS);
    glVertex2f(800, 200);
    glVertex2f(850, 200);
    glVertex2f(850, 480);
    glVertex2f(800, 480);

    if (isDay)
        glColor3f(0.47f, 0.67f, 0.69f);
    else
        glColor3f(0.23f, 0.34f, 0.35f);

    glVertex2f(850, 200);
    glVertex2f(900, 200);
    glVertex2f(900, 480);
    glVertex2f(850, 480);

    // Top bar
    if (isDay)
        glColor3f(0.29f, 0.42f, 0.43f);
    else
        glColor3f(0.14f, 0.21f, 0.22f);

    glVertex2f(795, 490);
    glVertex2f(905, 490);
    glVertex2f(905, 475);
    glVertex2f(795, 475);

    if (isDay)
        glColor3f(0.29f, 0.42f, 0.43f);
    else
        glColor3f(0.14f, 0.21f, 0.22f);

    for (int y = 410; y > 200; y -= 70)
    {
        glVertex2f(800, y);
        glVertex2f(900, y);
        glVertex2f(900, y - 10);
        glVertex2f(800, y - 10);
    }

    glEnd();

// Window
    glBegin(GL_QUADS);
    if(isDay)
        glColor3f(1, 1, 1);
    else
        glColor3f(0.15f, 0.07f, 0.03f);

    for (int x = 810; x < 900; x += 54)
    {
        for (int y = 450; y > 220; y -= 70)
        {
            glVertex2f(x, y);
            glVertex2f(x + 26, y);
            glVertex2f(x + 26, y - 30);
            glVertex2f(x, y - 30);
        }
    }
    glEnd();

    halfCircle(823, 450, 13);
    halfCircle(877, 450, 13);
    halfCircle(823, 380, 13);
    halfCircle(877, 380, 13);
    halfCircle(823, 310, 13);
    halfCircle(877, 310, 13);
    halfCircle(823, 240, 13);
    halfCircle(877, 240, 13);

// Red
    glColor3f(1, 0, 0);
    for (int x = 814; x < 900; x += 54)
    {
        for (int y = 450; y > 220; y -= 70)
        {
            glBegin(GL_QUADS);
            glVertex2f(x, y);
            glVertex2f(x + 18, y);
            glVertex2f(x + 18, y - 27);
            glVertex2f(x, y - 27);
            glEnd();
        }
    }

    halfCircle(823, 450, 9);
    halfCircle(877, 450, 9);
    halfCircle(823, 380, 9);
    halfCircle(877, 380, 9);
    halfCircle(823, 310, 9);
    halfCircle(877, 310, 9);
    halfCircle(823, 240, 9);
    halfCircle(877, 240, 9);

    if(isDay)
        glColor3f(1,1,1);
    else
        glColor3f(0.15f, 0.07f, 0.03f);

    glLineWidth(2);
    glBegin(GL_LINES);
    for(int x = 823; x<900; x+=54)
        for(int y = 460; y>200; y-=70)
        {
            glVertex2f(x, y);
            glVertex2f(x, y-40);

            glVertex2f(x-13, y-12);
            glVertex2f(x+13, y-12);

            glVertex2f(x-13, y-25);
            glVertex2f(x+13, y-25);

        }
    glEnd();
}

float moveCar = 0.0f;
float carSpeed =1.0f;
float savedCarSpeed = 0.0f;
float carTireAngle = 0.0f;
bool carPaused = false;

void car()
{
    glPushMatrix();
    glTranslatef(moveCar, 0, 0);

    glBegin(GL_POLYGON);
    if (isDay)
        glColor3f(1.0f, 0.0f, 0.0f);
    else
        glColor3f(0.5f, 0.0f, 0.0f);

    glVertex2i(100,125);
    glVertex2i(100,140);
    glVertex2i(105,150);
    glVertex2i(193,150);
    glVertex2i(205,145);
    glVertex2i(205,125);
    glEnd();

    /// ***> Light <***
    glBegin(GL_QUADS);
    if (isDay)
        glColor3f(1,1,1);
    else
        glColor3f(1,1,.7);
    /// Front light
    glVertex2i(200,128);
    glVertex2i(205,128);
    glVertex2i(205,135);
    glVertex2i(200,135);

    /// Rear light
    if (isDay)
        glColor3f(1,1,1);
    else
        glColor3f(1,0,0);

    glVertex2i(100,128);
    glVertex2i(105,128);
    glVertex2i(105,135);
    glVertex2i(100,135);

    /// Yellow light for night
    if(!isDay)
    {
        glColor3f(1,1,.7);
        glVertex2i(205,128);
        glVertex2i(260,115);
        glVertex2i(260,140);
        glVertex2i(205,135);

    }

    glEnd();

    glBegin(GL_POLYGON);
    if (isDay)
        glColor3f(1.0f, 0.0f, 0.0f);
    else
        glColor3f(0.5f, 0.0f, 0.0f);

    glVertex2i(110,145);
    glVertex2i(121,168);
    glVertex2i(170,168);
    glVertex2i(190,145);

    glEnd();


    glBegin(GL_QUADS);//////////glass///////
    if (isDay)
        glColor3f(0.27f, 0.28f, 0.29f);
    else
        glColor3f(0.15f, 0.07f, 0.03f);
    glVertex2i(123,150);
    glVertex2i(123,162);
    glVertex2i(145,162);
    glVertex2i(145,150);
    glEnd();


    glBegin(GL_QUADS);/////////////////
    if (isDay)
        glColor3f(0.27f, 0.28f, 0.29f);
    else
        glColor3f(1.0f, 1.0f, 0.5f);
    glVertex2i(125,152);
    glVertex2i(125,160);
    glVertex2i(143,160);
    glVertex2i(143,152);
    glEnd();


    glBegin(GL_QUADS);//////////glass///////
    if (isDay)
        glColor3f(0.27f, 0.28f, 0.29f);
    else
        glColor3f(0.15f, 0.07f, 0.03f);

    glVertex2i(152,151);
    glVertex2i(152,162);
    glVertex2i(168,162);
    glVertex2i(177,151);
    glEnd();


    glBegin(GL_QUADS);/////////////////
    if (isDay)
        glColor3f(0.27f, 0.28f, 0.29f);
    else
        glColor3f(1.0f, 1.0f, 0.5f);

    glVertex2i(154,149);
    glVertex2i(154,160);
    glVertex2i(166,160);
    glVertex2i(175,149);
    glEnd();




    //first car chakka/////////////////////////
    if (isDay)
        glColor3f(0.34f, 0.34f, 0.34f);
    else
        glColor3f(0.15f, 0.15f, 0.15f);

    halfCircle(125,125,10);


    if (isDay)
        glColor3f(0.0f, 0.0f, 0.0f);
    else
        glColor3f(0.0f, 0.0f, 0.0f);

    circle(125,125,9);

    if (isDay)
        glColor3f(1.0f, 1.0f, 1.0f);
    else
        glColor3f(0.5f, 0.5f, 0.5f);

    circle(125,125,3);

    if (isDay)
        glColor3f(0.34f, 0.34f, 0.34f);
    else
        glColor3f(0.15f, 0.15f, 0.15f);

    circle(175,125,10);


    if (isDay)
        glColor3f(0.0f, 0.0f, 0.0f);
    else
        glColor3f(0.0f, 0.0f, 0.0f);

    circle(175,125,9);

    if (isDay)
        glColor3f(1.0f, 1.0f, 1.0f);
    else
        glColor3f(0.5f, 0.5f, 0.5f);

    circle(175,125,3);

    glPopMatrix();
}
void updateCar(int value)
{
    (void)value;
    if(!carPaused)
    {

        moveCar += carSpeed+1;
        if (moveCar > 900)
        {
            moveCar = -350;
        }

        glutPostRedisplay();
    }

    glutTimerFunc(10, updateCar, 0);
}

void specialKeys_S2(int key, int x, int y)
{
    (void)x;
    (void)y;
    //Day Mode Metro speed control
    if(isDay)
    {
        switch (key)
        {
        case GLUT_KEY_UP:
            trainSpeed += 0.2f;
            break;
        case GLUT_KEY_DOWN:
            trainSpeed -= 0.2f;
            if (trainSpeed < 0) trainSpeed = 0;
            break;
        }
    }
    //Night Mode Metro speed control
    if(!isDay)
    {
        switch (key)
        {
        case GLUT_KEY_UP:
            trainSpeed += 0.2f;
            break;
        case GLUT_KEY_DOWN:
            trainSpeed -= 0.2f;
            if (trainSpeed < 0) trainSpeed = 0;
            break;
        }
    }
//Sun Speed
    if(isDay)
    {
        switch (key)
        {
        case GLUT_KEY_RIGHT:
            sunSpeed += 0.2f;
            break;
        case GLUT_KEY_LEFT:
            sunSpeed -= 0.2f;
            if (sunSpeed < 0) sunSpeed = 0;
            break;
        }
    }
//Moon Speed
    if(!isDay)
    {
        switch (key)
        {
        case GLUT_KEY_RIGHT:
            moonSpeed += 0.2f;
            break;
        case GLUT_KEY_LEFT:
            moonSpeed -= 0.2f;
            if (moonSpeed < 0) moonSpeed = 0;
            break;
        }
    }
    //Cargoo Truck Speed
     if(!isDay)
    {
        switch (key)
        {
        case GLUT_KEY_PAGE_UP:
            V_cargoSpeed += 0.2f;
            break;
        case GLUT_KEY_PAGE_DOWN:
            V_cargoSpeed -= 0.2f;
            if (V_cargoSpeed < 0) V_cargoSpeed = 0;
            break;
        }
    }
     if(isDay)
    {
        switch (key)
        {
        case GLUT_KEY_PAGE_UP:
            V_cargoSpeed += 0.2f;
            break;
        case GLUT_KEY_PAGE_DOWN:
            V_cargoSpeed -= 0.2f;
            if (V_cargoSpeed < 0) V_cargoSpeed = 0;
            break;
        }
    }

}

void keyboard_S2(unsigned char key, int x, int y)
{
    (void)x;
    (void)y;
    if (key == 'd' || key == 'D')
    {
        isDay = true;
        glutPostRedisplay();
    }

    if(key == 'n' || key == 'N')
    {
        isDay = false;
        glutPostRedisplay();
    }

    if (key == ' ')
    {
        /// Cargo Stop and Start
       V_cargoPaused = !V_cargoPaused;

       if(V_cargoPaused)
       {
           V_savedCargoSpeed = V_cargoSpeed;
           V_cargoSpeed = 0;
       }
       else
       {
           V_cargoSpeed = V_savedCargoSpeed;
       }

        /// Car Stop and Start
        carPaused = !carPaused;

        if(carPaused)
        {
            savedCarSpeed = carSpeed;
            carSpeed = 0;
        }
        else
        {
            carSpeed = savedCarSpeed;
        }

        /// Bus Stop and Start
        V_busPaused = !V_busPaused;

        if(V_busPaused)
        {
            V_savedBusSpeed = V_busSpeed;
            V_busSpeed = 0;
        }
        else
        {
            V_busSpeed = V_savedBusSpeed;
        }

        /// Train Stop and Start
        trainPaused = !trainPaused;

        if (trainPaused)
        {
            savedTrainSpeed = trainSpeed;
            trainSpeed = 0;
        }
        else
        {
            trainSpeed = savedTrainSpeed;
        }

        /// Cloud Stop and Start
        // Cloud 1
        V_cloudPaused1 = !V_cloudPaused1;

        if (V_cloudPaused1)
        {
            V_savedCloudSpeed1 = V_cloudSpeed1;
            V_cloudSpeed1 = 0;
        }
        else
        {
            V_cloudSpeed1 = V_savedCloudSpeed1;
        }

        // Cloud 2
        V_cloudPaused2 = !V_cloudPaused2;

        if (V_cloudPaused2)
        {
            V_savedCloudSpeed2 = V_cloudSpeed2;
            V_cloudSpeed2 = 0;
        }
        else
        {
            V_cloudSpeed2 = V_savedCloudSpeed2;
        }

        // Cloud 3
        V_cloudPaused3 = !V_cloudPaused3;

        if (V_cloudPaused3)
        {
            V_savedCloudSpeed3 = V_cloudSpeed3;
            V_cloudSpeed3 = 0;
        }
        else
        {
            V_cloudSpeed3 = V_savedCloudSpeed3;
        }

        // Cloud 4
        V_cloudPaused4 = !V_cloudPaused4;

        if (V_cloudPaused4)
        {
            V_savedCloudSpeed4 = V_cloudSpeed4;
            V_cloudSpeed4 = 0;
        }
        else
        {
            V_cloudSpeed4 = V_savedCloudSpeed4;
        }

        /// Sun Stop and Start
        sunPaused = !sunPaused;

        if (sunPaused)
        {
            savedSunSpeed = sunSpeed;
            sunSpeed = 0;
        }
        else
        {
            sunSpeed = savedSunSpeed;
        }

        /// Moon Stop and Start
        moonPaused = !moonPaused;

        if (moonPaused)
        {
            savedMoonSpeed = moonSpeed;
            moonSpeed = 0;
        }
        else
        {
            moonSpeed = savedMoonSpeed;
        }
    }


    if(key == 27)
        exit(0);
}

void mouse_S2(int button, int state, int x, int y)
{
    (void)x;
    (void)y;
    //Train
    if(isDay)
    {
        if (button == GLUT_LEFT_BUTTON && state == GLUT_DOWN)   // Pause/resume
        {
            trainPaused = !trainPaused;
            if (trainPaused)
            {
                savedTrainSpeed = trainSpeed;
                trainSpeed = 0;
            }
            else
            {
                trainSpeed = savedTrainSpeed;
            }
        }
    }
    if(!isDay)
    {
        if (button == GLUT_LEFT_BUTTON && state == GLUT_DOWN)   // Pause/resume
        {
            trainPaused = !trainPaused;
            if (trainPaused)
            {
                savedTrainSpeed = trainSpeed;
                trainSpeed = 0;
            }
            else
            {
                trainSpeed = savedTrainSpeed;
            }
        }
    }
    //Sun
    if(isDay)
    {
        if (button == GLUT_RIGHT_BUTTON && state == GLUT_DOWN)
        {
            sunPaused = !sunPaused;
            if (sunPaused)
            {
                savedSunSpeed = sunSpeed;
                sunSpeed = 0;
            }
            else
            {
                sunSpeed = savedSunSpeed;
            }
        }
    }
    if(!isDay)
    {
        if (button == GLUT_RIGHT_BUTTON && state == GLUT_DOWN)   // Pause/resume
        {
            moonPaused = !moonPaused;
            if (moonPaused)
            {
                savedMoonSpeed = moonSpeed;
                moonSpeed = 0;
            }
            else
            {
                moonSpeed = savedMoonSpeed;
            }
        }
    }
    ///Cargoo Truck
    if(!isDay)
    {
        if (button == GLUT_MIDDLE_BUTTON && state == GLUT_DOWN)   // Pause/resume
        {
            V_cargoPaused = !V_cargoPaused;

            if (V_cargoPaused)
            {
                V_savedCargoSpeed = V_cargoSpeed;
                V_cargoSpeed = 0;
            }
            else
            {
                V_cargoSpeed = V_savedCargoSpeed;
            }
        }
    }
    if(isDay)
    {
        if (button == GLUT_MIDDLE_BUTTON && state == GLUT_DOWN)   // Pause/resume
        {
            V_cargoPaused = !V_cargoPaused;

            if (V_cargoPaused)
            {
                V_savedCargoSpeed = V_cargoSpeed;
                V_cargoSpeed = 0;
            }
            else
            {
                V_cargoSpeed = V_savedCargoSpeed;
            }
        }
    }
}

void SAKIB()
{
    glDisable(GL_LIGHTING);
    sky();

    // ==========================================
    // SUN/MOON LIGHTING SETUP (GL_LIGHT0)
    // ==========================================

    if(isDay)
    {
        // DAY MODE: SUN
        float sunX_SAKIB = 50.0f + moveSun;
        float sunY_SAKIB = 650.0f;
        GLfloat lightPos[] = { sunX_SAKIB, sunY_SAKIB, 200.0f, 1.0f };
        glLightfv(GL_LIGHT0, GL_POSITION, lightPos);

        GLfloat sunColor[] = { 1.0f, 0.95f, 0.8f, 1.0f }; // Warm sunlight
        glLightfv(GL_LIGHT0, GL_DIFFUSE, sunColor);
        glLightfv(GL_LIGHT0, GL_SPECULAR, sunColor);
        GLfloat ambientColor[] = { 0.3f, 0.3f, 0.3f, 1.0f };
        glLightfv(GL_LIGHT0, GL_AMBIENT, ambientColor);
        glEnable(GL_LIGHT0);
    }
    else
    {
        // NIGHT MODE: MOON
        float moonX_SAKIB = 850.0f + moveMoon;
        float moonY_SAKIB = 650.0f;
        GLfloat lightPos[] = { moonX_SAKIB, moonY_SAKIB, 200.0f, 1.0f };
        glLightfv(GL_LIGHT0, GL_POSITION, lightPos);

        GLfloat moonLightColor[] = { 0.4f, 0.4f, 0.5f, 1.0f }; // Dimmer light for night
        glLightfv(GL_LIGHT0, GL_DIFFUSE, moonLightColor);
        glLightfv(GL_LIGHT0, GL_SPECULAR, moonLightColor);
        GLfloat ambientColor[] = { 0.25f, 0.25f, 0.3f, 1.0f }; // Increased ambient for brighter night
        glLightfv(GL_LIGHT0, GL_AMBIENT, ambientColor);
        glEnable(GL_LIGHT0);
    }

    // Draw sun/moon (disabling lighting temporarily for visual)
    glDisable(GL_LIGHTING);
    moon();
    sun();
    glEnable(GL_LIGHTING);
    V_cloud1();
    V_cloud2();
    V_cloud3();
    V_cloud4();
    building();
    train();
    flyOver();
    garden();
    road();
    roadSideWall();
    bus();
    car();
    cargoTruck();
}

/// =======================================================$$$$$$$$$$$$$$$$$$$$$$$$===================================================================








void selectKeyboard(unsigned char key, int x, int y)
{
    (void)x;
    (void)y;

    if (scenarioSAKIB)
    {
        keyboard_S2(key, x, y);
    }
}



void selectSpecialKeys(int key, int x, int y)
{
    (void)x;
    (void)y;
    // --- Scene 1: SAKIB ---
    if (scenarioSAKIB)
    {
        specialKeys_S2(key, x, y);
    }

}

void selectMouse(int button, int state, int x, int y)
{
    (void)x;
    (void)y;
    if (scenarioSAKIB)
    {
        mouse_S2(button, state, x, y);
    }

}

/// ##############################################################  Display  ###############################################################
void display_S2()
{
    if(scenarioSAKIB) SAKIB();

    glutSwapBuffers();
}



// ============================
// SCENE 3 (SABBIR)
// ============================

bool scenarioSabbir = true;



/// **************************************************************************************************************************************************
/// ******************************************************** >>> Sabbir<<< ****************************************************************************
/// **************************************************************************************************************************************************

bool isDayM=true;

void circleM(int centerX, int centerY, int radius)
{
    glBegin(GL_POLYGON);
    for(int i = 0; i < 360; i++)
    {
        float pi = 3.1416;
        float A  = (i*2*pi)/180 ;
        float r  = radius;
        float x = r * cos(A);
        float y = r * sin(A);
        glVertex2f(x + centerX, y + centerY );
    }
    glEnd();
}

//half circle

void halfCircleM(int centerX, int centerY, int radius)
{
    glBegin(GL_POLYGON);
    for(int i = 0; i <= 180; i++)
    {
        float pi = 3.1416;
        float A  = (i*pi)/180 ;
        float r  = radius;
        float x = r * cos(A);
        float y = r * sin(A);
        glVertex2f(x + centerX, y + centerY );
    }
    glEnd();
}

///cloud

int moveCloud1M = 0;
void cloud1M()
{
    glPushMatrix();
    glTranslatef(moveCloud1M, 0, 0);

    glColor3f(1.0f, 1.0f, 1.0f);

//cloud-1
    circleM(50,650,15);
    circleM(70,660,15);
    circleM(90,650,15);
    circleM(110,645,15);
    circleM(70,640,15);
    circleM(90,640,15);

    glPopMatrix();

}

void updateCloud1M(int value)
{
    (void)value;
    moveCloud1M += 1;
    if (moveCloud1M > 1000)
    {
        moveCloud1M = -400;
    }

    glutPostRedisplay();
    glutTimerFunc(16, updateCloud1M, 0);
}


//cloud-2

int moveCloud2M = 0;
void cloud2M()
{
    glPushMatrix();
    glTranslatef(moveCloud2M, 0, 0);

    glColor3f(1.0f, 1.0f, 1.0f);
    circleM(500,650,20);
    circleM(510,670,20);
    circleM(530,640,20);
    circleM(560,645,20);
    circleM(545,670,20);

    glPopMatrix();
}

void updateCloud2M(int value)
{
    (void)value;
    moveCloud2M -= 1;
    if (moveCloud2M < -1000)
    {
        moveCloud2M = 500;
    }

    glutPostRedisplay();
    glutTimerFunc(18, updateCloud2M, 0);
}
//cloud-3

int moveCloud3M = 0;
void cloud3M()
{
    glPushMatrix();
    glTranslatef(moveCloud3M, 0, 0);

    glColor3f(1.0f, 1.0f, 1.0f);
    circleM(700,650,20);
    circleM(710,670,20);
    circleM(730,650,15);
    circleM(755,645,15);
    circleM(745,670,20);
    circleM(770,670,15);

    glPopMatrix();

}

void updateCloud3M(int value)
{
    (void)value;
    moveCloud3M += 1;
    if (moveCloud3M > 1000)
    {
        moveCloud3M = -800;
    }

    glutPostRedisplay();
    glutTimerFunc(16, updateCloud3M, 0);
}


///car1

float moveCar1M = 0;
float car1MSpeed = 1.0f;
float savedcar1MSpeed = 0.0f;
float car1MTireAngle = 0.0f;
bool car1MPaused = false;

void car1M()
{
    glPushMatrix();
    glTranslatef(moveCar1M, 0, 0);


    // car body
    glBegin(GL_QUADS);
    glColor3f(0.8f, 0.1f, 0.1f); // Red
    glVertex2f(150, 440);
    glVertex2f(225, 440);
    glVertex2f(215, 450);
    glVertex2f(160, 450);
    glEnd();


    // Draw the  roof
    glBegin(GL_QUADS);
    glColor3f(0.6f, 0.0f, 0.0f); // Darker red
    glVertex2f(165, 450);
    glVertex2f(210, 450);
    glVertex2f(205, 460);
    glVertex2f(170, 460);
    glEnd();

    // Draw the window
    glBegin(GL_QUADS);
    glColor3f(0.5f, 0.8f, 1.0f);
    glVertex2f(170, 450);
    glVertex2f(205, 450);
    glVertex2f(200, 457);
    glVertex2f(175, 457);
    glEnd();

    // front wheel
    glPushMatrix();
    glTranslatef(165, 440, 0);
    glRotatef(car1MTireAngle, 0.0, 0.0, 1.0);
    glTranslatef(-165, -440, 0);


    glColor3f(0.0f, 0.0f, 0.0f); //black
    circleM(165, 440, 6);

    glColor3f(0.3f, 0.3f, 0.3f); // Gray
    circleM(165, 440, 4);


    glLineWidth(1);
    glBegin(GL_LINES);
    glColor3f(0,0,0); // black line
    glVertex2f(160, 440);
    glVertex2f(170, 440);
    glEnd();

    glPopMatrix();

    //  rear wheel

    glPushMatrix();
    glTranslatef(210, 440, 0);
    glRotatef(car1MTireAngle, 0.0, 0.0, 1.0);
    glTranslatef(-210, -440, 0);

    glColor3f(0.0f, 0.0f, 0.0f);
    circleM(210, 440, 6);


    glColor3f(0.3f, 0.3f, 0.3f);
    circleM(210, 440, 4);

    glLineWidth(1);
    glBegin(GL_LINES);
    glColor3f(0,0,0); // black line
    glVertex2f(205, 440);
    glVertex2f(215, 440);
    glEnd();

    glPopMatrix();


    glPopMatrix();
}

void updateCar1M(int value)
{
    (void)value;
    moveCar1M += car1MSpeed;
    if (moveCar1M > 1000)
    {
        moveCar1M = -300;

    }

    car1MTireAngle +=1;


    glutPostRedisplay();
    glutTimerFunc(16, updateCar1M, 0);
}

///car5

float moveMcar5 = 0.0f;
float Mcar5Speed =1.0f;
float savedMcar5Speed = 0.0f;
bool Mcar5Paused = false;

void Mcar5()
{
    glPushMatrix();
    glTranslatef(moveMcar5, 0, 0);

    glBegin(GL_POLYGON); //1st car//////////////////
    //glColor3f(1.f, 1.f, 1.f);

    glColor3f(1.0f, 0.0f, 0.0f);

    glVertex2i(100, 400);
    glVertex2i(100, 415);
    glVertex2i(105, 425);
    glVertex2i(193, 425);
    glVertex2i(205, 420);
    glVertex2i(205, 400);

    glBegin(GL_POLYGON); //1st car

    glColor3f(1.0f, 0.0f, 0.0f);

    glVertex2i(110, 420);
    glVertex2i(121, 443);
    glVertex2i(170, 443);
    glVertex2i(190, 420);

    glEnd();

//headlight

    glBegin(GL_QUADS);
    glColor3f(1,1,1);
    glVertex2i(205, 415);
    glVertex2i(205, 410);
    glVertex2i(200, 410);
    glVertex2i(200, 415);
    glEnd();

//back light

    glBegin(GL_QUADS);
    glColor3f(1,1,1);
    glVertex2i(100, 415);
    glVertex2i(100, 410);
    glVertex2i(105, 410);
    glVertex2i(105, 415);
    glEnd();



    glBegin(GL_QUADS); // Glass
    glColor3f(0.27f, 0.28f, 0.29f);

    glVertex2i(123, 425);
    glVertex2i(123, 437);
    glVertex2i(145, 437);
    glVertex2i(145, 425);
    glEnd();

    glBegin(GL_QUADS);
    glColor3f(0.27f, 0.28f, 0.29f);

    glVertex2i(125, 427);
    glVertex2i(125, 435);
    glVertex2i(143, 435);
    glVertex2i(143, 427);
    glEnd();

    glBegin(GL_QUADS); // Glass
    glColor3f(0.27f, 0.28f, 0.29f);

    glVertex2i(152, 426);
    glVertex2i(152, 437);
    glVertex2i(168, 437);
    glVertex2i(177, 426);
    glEnd();

    glBegin(GL_QUADS);
    glColor3f(0.27f, 0.28f, 0.29f);

    glVertex2i(154, 424);
    glVertex2i(154, 435);
    glVertex2i(166, 435);
    glVertex2i(175, 424);
    glEnd();

// Wheels
    glColor3f(0.34f, 0.34f, 0.34f);

    halfCircleM(125, 400, 10);

    glColor3f(0.0f, 0.0f, 0.0f);
    circleM(125, 400, 9);

    glColor3f(1.0f, 1.0f, 1.0f);
    circleM(125, 400, 3);

    glColor3f(0.34f, 0.34f, 0.34f);
    circleM(175, 400, 10);

    glColor3f(0.0f, 0.0f, 0.0f);
    circleM(175, 400, 9);

    glColor3f(1.0f, 1.0f, 1.0f);
    circleM(175, 400, 3);

    glPopMatrix();
}

void updateMcar5(int value)
{
    (void)value;
    moveMcar5 += Mcar5Speed;
    if (moveMcar5 > 1000)
    {
        moveMcar5 = -800;
    }

    glutPostRedisplay();
    glutTimerFunc(15, updateMcar5, 0);
}

///car5

float moveMcar5_night = 0.0f;
float Mcar5_nightSpeed =1.0f;
float savedMcar5_nightSpeed = 0.0f;
bool Mcar5_nightPaused = false;

void Mcar5_night()
{
    glPushMatrix();
    glTranslatef(moveMcar5_night, 0, 0);

    glBegin(GL_POLYGON); //1st car//////////////////


    glColor3f(0.5f, 0.0f, 0.0f);

    glVertex2i(100, 400);
    glVertex2i(100, 415);
    glVertex2i(105, 425);
    glVertex2i(193, 425);
    glVertex2i(205, 420);
    glVertex2i(205, 400);

    glBegin(GL_POLYGON); //1st car

    glColor3f(0.5f, 0.0f, 0.0f);


    glVertex2i(110, 420);
    glVertex2i(121, 443);
    glVertex2i(170, 443);
    glVertex2i(190, 420);

    glEnd();

//light
    glBegin(GL_QUADS);
    glColor3f(1,1,0.5);
    glVertex2i(205, 415);
    glVertex2i(260, 430);
    glVertex2i(260, 390);
    glVertex2i(205, 412);
    glEnd();

//back light

    glBegin(GL_QUADS);
    glColor3f(1,0,0);
    glVertex2i(100, 415);
    glVertex2i(100, 410);
    glVertex2i(105, 410);
    glVertex2i(105, 415);
    glEnd();

    glBegin(GL_QUADS);
    glColor3f(1,1,0.5);
    glVertex2i(205, 415);
    glVertex2i(205, 410);
    glVertex2i(200, 410);
    glVertex2i(200, 415);
    glEnd();


    glBegin(GL_QUADS); // Glass
    glColor3f(0.15f, 0.07f, 0.03f);

    glVertex2i(123, 425);
    glVertex2i(123, 437);
    glVertex2i(145, 437);
    glVertex2i(145, 425);
    glEnd();

    glBegin(GL_QUADS);
    glColor3f(1.0f, 1.0f, 0.5f);


    glVertex2i(125, 427);
    glVertex2i(125, 435);
    glVertex2i(143, 435);
    glVertex2i(143, 427);
    glEnd();

    glBegin(GL_QUADS); // Glass
    glColor3f(0.15f, 0.07f, 0.03f);

    glVertex2i(152, 426);
    glVertex2i(152, 437);
    glVertex2i(168, 437);
    glVertex2i(177, 426);
    glEnd();

    glBegin(GL_QUADS);
    glColor3f(1.0f, 1.0f, 0.5f);


    glVertex2i(154, 424);
    glVertex2i(154, 435);
    glVertex2i(166, 435);
    glVertex2i(175, 424);
    glEnd();

// Wheels
    glColor3f(0.34f, 0.34f, 0.34f);

    halfCircleM(125, 400, 10);

    glColor3f(0.0f, 0.0f, 0.0f);
    circleM(125, 400, 9);

    glColor3f(1.0f, 1.0f, 1.0f);
    circleM(125, 400, 3);

    glColor3f(0.34f, 0.34f, 0.34f);
    circleM(175, 400, 10);

    glColor3f(0.0f, 0.0f, 0.0f);
    circleM(175, 400, 9);

    glColor3f(1.0f, 1.0f, 1.0f);
    circleM(175, 400, 3);

    glPopMatrix();
}

void updateMcar5_night(int value)
{
    (void)value;
    moveMcar5_night += Mcar5_nightSpeed;
    if (moveMcar5_night > 1000)
    {
        moveMcar5_night = -800;
    }

    glutPostRedisplay();
    glutTimerFunc(15, updateMcar5_night, 0);
}

///truck

float moveTruckM = 0.0f;
float truckMSpeed = 1.0f;
float savedTruckMSpeed = 0.0f;
float truckMTireAngle = 0.0f;
bool truckMPaused = false;

void truckM()
{
    glPushMatrix();
    glTranslatef(moveTruckM, 0, 0);

    // Main body - Converted to SUV shape
    glBegin(GL_QUADS);
    glColor3f(0.2f, 0.5f, 0.8f);  // Blue SUV body

    glVertex2f(450,530);
    glVertex2f(360,530);
    glVertex2f(360,500);
    glVertex2f(450,500);
    glEnd();

    // Windows and glass areas
    glBegin(GL_QUADS);
    glColor3f(0.7f, 0.8f, 0.9f);  // Light blue window tint

    // Front window
    glVertex2f(365,525);
    glVertex2f(385,525);
    glVertex2f(385,515);
    glVertex2f(365,515);

    // Side windows
    glVertex2f(395,525);
    glVertex2f(445,525);
    glVertex2f(445,515);
    glVertex2f(395,515);
    glEnd();

    // Roof rack
    glBegin(GL_QUADS);
    glColor3f(0.3f, 0.3f, 0.3f); // Dark gray roof rack
    glVertex2f(365,535);
    glVertex2f(445,535);
    glVertex2f(445,530);
    glVertex2f(365,530);
    glEnd();

    // Door handles
    glBegin(GL_QUADS);
    glColor3f(0.4f, 0.4f, 0.4f);
    glVertex2f(390,510);
    glVertex2f(400,510);
    glVertex2f(400,508);
    glVertex2f(390,508);
    glEnd();

    // Front grille and bumper
    glBegin(GL_QUADS);
    glColor3f(0.15f, 0.15f, 0.15f); // Black grille
    glVertex2f(340,505);
    glVertex2f(360,505);
    glVertex2f(360,495);
    glVertex2f(340,495);
    glEnd();

    // Headlights
    glBegin(GL_QUADS);
    glColor3f(0.9f, 0.9f, 0.7f); // Headlight color
    glVertex2f(340,510);
    glVertex2f(345,510);
    glVertex2f(345,505);
    glVertex2f(340,505);
    glEnd();

    // SUV running boards/side step
    glBegin(GL_QUADS);
    glColor3f(0.25f, 0.25f, 0.25f);
    glVertex2f(360,495);
    glVertex2f(450,495);
    glVertex2f(450,492);
    glVertex2f(360,492);
    glEnd();

    // Rear bumper
    glBegin(GL_QUADS);
    glColor3f(0.25f, 0.25f, 0.25f);
    glVertex2f(450,500);
    glVertex2f(455,500);
    glVertex2f(455,492);
    glVertex2f(450,492);
    glEnd();

    // Front wheel (SUV style - larger)
    glPushMatrix();
    glTranslatef(353, 493, 0);
    glRotatef(truckMTireAngle, 0.0, 0.0, 1.0);
    glTranslatef(-353, -493, 0);

    glColor3f(0.1f, 0.1f, 0.1f); // Tire
    circleM(353, 493, 10);  // Larger radius for SUV
    glColor3f(0.8f, 0.8f, 0.8f); // Alloy wheel
    circleM(353, 493, 7);
    glColor3f(0.3f, 0.3f, 0.3f); // Wheel center
    circleM(353, 493, 3);

    // Wheel spokes
    glLineWidth(2.0);
    glBegin(GL_LINES);
    glColor3f(0.5f, 0.5f, 0.5f);
    for(int i = 0; i < 360; i += 30)
    {
        float angle = i * 3.14159f / 180.0f;
        glVertex2f(353, 493);
        glVertex2f(353 + cos(angle)*6, 493 + sin(angle)*6);
    }
    glEnd();

    glPopMatrix();

    // Rear wheel (SUV style - larger)
    glPushMatrix();
    glTranslatef(433, 493, 0);
    glRotatef(truckMTireAngle, 0.0, 0.0, 1.0);
    glTranslatef(-433, -493, 0);

    glColor3f(0.1f, 0.1f, 0.1f); // Tire
    circleM(433, 493, 10);  // Larger radius for SUV
    glColor3f(0.8f, 0.8f, 0.8f); // Alloy wheel
    circleM(433, 493, 7);
    glColor3f(0.3f, 0.3f, 0.3f); // Wheel center
    circleM(433, 493, 3);

    // Wheel spokes
    glLineWidth(2.0);
    glBegin(GL_LINES);
    glColor3f(0.5f, 0.5f, 0.5f);
    for(int i = 0; i < 360; i += 30)
    {
        float angle = i * 3.14159f / 180.0f;
        glVertex2f(433, 493);
        glVertex2f(433 + cos(angle)*6, 493 + sin(angle)*6);
    }
    glEnd();

    glPopMatrix();

    // SUV roof antenna
    glBegin(GL_LINES);
    glColor3f(0.3f, 0.3f, 0.3f);
    glVertex2f(405, 535);
    glVertex2f(405, 540);
    glEnd();

    glPopMatrix();
}

void updateTruckM(int value)
{
    (void)value;
    moveTruckM -= 1;
    if (moveTruckM < -500)
    {
        moveTruckM = 800;
    }

    truckMTireAngle += 1;

    glutPostRedisplay();
    glutTimerFunc(8, updateTruckM, 0);
}

///Ambulance

float moveAmbulanceM = 0.0f;
float ambulanceMSpeed = 1.0f;
float savedAmbulanceMSpeed = 0.0f;
float ambulanceMTireAngle = 0.0f;
bool ambulanceMPaused = false;
void ambulanceM()
{
    glPushMatrix();
    glTranslatef(moveAmbulanceM, 0, 0);

    // Draw the ambulance body
    glBegin(GL_POLYGON);
    glColor3f(1.0f, 1.0f, 1.0f); // White body

    glVertex2f(200, 440);
    glVertex2f(280, 440);
    glVertex2f(290, 420);
    glVertex2f(300, 410);
    glVertex2f(300, 390);
    glVertex2f(190, 390);
    glEnd();

    glColor3f(1.0f, 0.0f, 0.0f);
    circleM(271, 447, 4);

    // Upper light
    glBegin(GL_QUADS);
    glColor3f(1.0f, 0.0f, 0.0f);
    glVertex2f(267.5, 448);
    glVertex2f(275, 448);
    glVertex2f(275, 440);
    glVertex2f(267.5, 440);
    glEnd();

    // Black parts (black body)
    glBegin(GL_QUADS);
    glColor3f(0.0f, 0.0f, 0.0f);
    glVertex2f(185, 400);
    glVertex2f(200, 400);
    glVertex2f(200, 390);
    glVertex2f(185, 390);
    glEnd();

    glBegin(GL_QUADS);
    glColor3f(0.0f, 0.0f, 0.0f);
    glVertex2f(293, 400);
    glVertex2f(305, 400);
    glVertex2f(305, 390);
    glVertex2f(293, 390);
    glEnd();

    // Red line
    glLineWidth(2);
    glBegin(GL_LINES);
    glColor3f(1.0f, 0.0f, 0.0f);
    glVertex2f(300, 410);
    glVertex2f(190, 410);
    glEnd();

    // Red light
    glBegin(GL_QUADS);
    glColor3f(1.0f, 0.0f, 0.0f);
    glVertex2f(190, 420);
    glVertex2f(195, 420);
    glVertex2f(195, 410);
    glVertex2f(190, 410);
    glEnd();

    // Yellow light
    glBegin(GL_QUADS);
    glColor3f(1.0f, 1.0f, 0.0f);
    glVertex2f(285, 408);
    glVertex2f(300, 408);
    glVertex2f(300, 405);
    glVertex2f(285, 405);
    glEnd();

    // Windows
    glBegin(GL_QUADS);
    glColor3f(0.68f, 0.85f, 0.90f);
    glVertex2f(260, 435);
    glVertex2f(275, 435);
    glVertex2f(283, 420);
    glVertex2f(260, 420);
    glEnd();

    glBegin(GL_QUADS);
    glColor3f(0.68f, 0.85f, 0.90f);
    glVertex2f(255, 435);
    glVertex2f(230, 435);
    glVertex2f(230, 420);
    glVertex2f(255, 420);
    glEnd();

    // Red cross
    glLineWidth(4);
    glBegin(GL_LINES);
    glColor3f(1.0f, 0.0f, 0.0f);
    glVertex2f(205, 425);
    glVertex2f(225, 425);
    glEnd();

    glLineWidth(4);
    glBegin(GL_LINES);
    glColor3f(1.0f, 0.0f, 0.0f);
    glVertex2f(215, 435);
    glVertex2f(215, 415);
    glEnd();

    // Wheels

    glPushMatrix();
    glTranslatef(220, 390, 0);
    glRotatef(ambulanceMTireAngle, 0.0, 0.0, 1.0);
    glTranslatef(-220, -390, 0);

    glColor3f(0.0f, 0.0f, 0.0f);
    circleM(220, 390, 10);
    glColor3f(0.3f, 0.3f, 0.3f);
    circleM(220, 390, 6);

    glLineWidth(1);
    glBegin(GL_LINES);
    glColor3f(0,0,0); // black line
    glVertex2f(215, 390);
    glVertex2f(230, 390);
    glEnd();
    glPopMatrix();


    glPushMatrix();
    glTranslatef(270, 390, 0);
    glRotatef(ambulanceMTireAngle, 0.0, 0.0, 1.0);
    glTranslatef(-270, -390, 0);

    glColor3f(0.0f, 0.0f, 0.0f);
    circleM(270, 390, 10);
    glColor3f(0.3f, 0.3f, 0.3f);
    circleM(270, 390, 6);

    glLineWidth(1);
    glBegin(GL_LINES);
    glColor3f(0,0,0); // black line
    glVertex2f(265, 390);
    glVertex2f(275, 390);
    glEnd();
    glPopMatrix();


    glPopMatrix();

    glPopMatrix();
}

void updateAmbulanceM(int value)
{
    (void)value;
    moveAmbulanceM += ambulanceMSpeed;
    if (moveAmbulanceM > 1000)
    {
        moveAmbulanceM = -350;
    }

    ambulanceMTireAngle -= 2;
    glutPostRedisplay();
    glutTimerFunc(10, updateAmbulanceM, 0);
}

///bus

float moveBusM = 0.0f;
float busMSpeed = 1.0f;
float savedBusMSpeed = 0.0f;
float busMTireAngle = 0.0f;
bool busMPaused = false;



void busM()
{
    glPushMatrix();
    glTranslatef(moveBusM, 0, 0);

    glBegin(GL_POLYGON);
    glColor3f(1.00f, 0.00f, 0.00f);  //bus body
    glVertex2f(785,520);
    glVertex2f(920,520);
    glVertex2f(920,480);
    glVertex2f(780,480);
    glVertex2f(780,500);
    glVertex2f(785,520);
    glEnd();

    glBegin(GL_QUADS);
    glColor3f(1.00f, 1.00f, 0.00f);
    glVertex2f(780,485);
    glVertex2f(787,485);
    glVertex2f(787,480);
    glVertex2f(780,480);
    glEnd();

    glBegin(GL_QUADS);
    glColor3f(1.00f, 1.00f, 1.00f);  //bus light
    glVertex2f(780,497);
    glVertex2f(785,497);
    glVertex2f(785,492);
    glVertex2f(780,489);
    glEnd();


    glBegin(GL_QUADS);
    glColor3f(1.00f, 1.00f, 0.00f);
    glVertex2f(913,485);
    glVertex2f(920,485);
    glVertex2f(920,480);
    glVertex2f(913,480);
    glEnd();

    glBegin(GL_QUADS);
    glColor3f(0.68f, 0.85f, 0.90f);  //door
    glVertex2f(800,515);
    glVertex2f(815,515);
    glVertex2f(815,490);
    glVertex2f(800,490);
    glEnd();

    glBegin(GL_QUADS);
    glColor3f(0.68f, 0.85f, 0.90f); //front window
    glVertex2f(783,515);
    glVertex2f(795,515);
    glVertex2f(795,500);
    glVertex2f(780,500);
    glEnd();

    glBegin(GL_QUADS);
    glColor3f(0.68f, 0.85f, 0.90f);  //rear window
    glVertex2f(820,515);
    glVertex2f(915,515);
    glVertex2f(915,500);
    glVertex2f(820,500);
    glEnd();

    glLineWidth(0.5);
    glBegin(GL_LINES);
    glColor3f(0.0f, 0.0f, 0.0f);
    glVertex2f(820,515);
    glVertex2f(915,515);
    glEnd();

    glLineWidth(0.5);
    glBegin(GL_LINES);
    glColor3f(0.0f, 0.0f, 0.0f);
    glVertex2f(820,500);
    glVertex2f(915,500);
    glEnd();

    for(int i=820; i<=915; i+=16)
    {
        glLineWidth(0.5);
        glBegin(GL_LINES);
        glColor3f(0.0f, 0.0f, 0.0f);
        glVertex2f(i,515);
        glVertex2f(i,500);
        glEnd();

    }

    //wheels

    glPushMatrix();
    glTranslatef(800,480, 0);
    glRotatef(car1MTireAngle, 0.0, 0.0, 1.0);
    glTranslatef(-800, -480, 0);

    glColor3f(0.00f, 0.00f, 0.00f);
    circleM(800,480,7);
    glColor3f(0.30f, 0.30f, 0.30f);
    circleM(800,480,5);
    glPopMatrix();

    glPushMatrix();
    glTranslatef(900,480, 0);
    glRotatef(car1MTireAngle, 0.0, 0.0, 1.0);
    glTranslatef(-900, -480, 0);

    glColor3f(0.00f, 0.00f, 0.00f);
    circleM(900,480,7);
    glColor3f(0.30f, 0.30f, 0.30f);
    circleM(900,480,5);
    glPopMatrix();

    glPopMatrix();


}

void updateBusM(int value)
{
    (void)value;
    moveBusM -= 1;
    if (moveBusM <-1000)
    {
        moveBusM= 350;
    }

    busMTireAngle +=1;
    glutPostRedisplay();
    glutTimerFunc(10, updateBusM, 0);
}



///boats

//boat 1
int moveBoat1M = 0;
void boat1M()
{
    glPushMatrix();
    glTranslatef(moveBoat1M, 0, 0);

    glBegin(GL_QUADS);
    glColor3f(0.00f, 0.00f, 0.00f); // hash
    glVertex2f(900,50);
    glVertex2f(970,50);
    glVertex2f(960,40);
    glVertex2f(910,40);
    glEnd();

    glBegin(GL_TRIANGLES);
    glColor3f(0.00f, 0.10f, 0.60f); // hash
    glVertex2f(910,50);
    glVertex2f(920,60);
    glVertex2f(930,50);
    glEnd();

    glBegin(GL_QUADS);
    glColor3f(0.90f, 0.10f, 0.60f); // hash
    glVertex2f(918,60);
    glVertex2f(950,60);
    glVertex2f(958,50);
    glVertex2f(930,50);
    glEnd();

    glPopMatrix();

}

void updateBoat1M(int value)
{
    (void)value;
    moveBoat1M -= 1;
    if (moveBoat1M < -1000)
    {
        moveBoat1M = 100;
    }

    glutPostRedisplay();
    glutTimerFunc(16, updateBoat1M, 0);
}

//boat 2

int moveBoat2M = 0;
void boat2M()
{
    glPushMatrix();
    glTranslatef(moveBoat2M, 0, 0);

    glBegin(GL_QUADS);
    glColor3f(0.235f, 0.235f, 0.235f); // lower body
    glVertex2f(200,90);
    glVertex2f(320,90);
    glVertex2f(310,70);
    glVertex2f(210,70);
    glEnd();

    glBegin(GL_QUADS);
    glColor3f(0.235f, 0.235f, 0.235f); // lower body
    glVertex2f(270,90);
    glVertex2f(280,105);
    glVertex2f(328,105);
    glVertex2f(320,90);
    glEnd();


    glBegin(GL_POLYGON);
    glColor3f(0.95f, 0.82f, 0.74f); // upper body
    glVertex2f(280,105);
    glVertex2f(270,90);
    glVertex2f(210,90);
    glVertex2f(220,120);
    glVertex2f(300,120);
    glVertex2f(310,105);

    glEnd();

    glBegin(GL_QUADS);
    glColor3f(0.68f, 0.85f, 0.90f); // window
    glVertex2f(230,100);
    glVertex2f(230,110);
    glVertex2f(240,110);
    glVertex2f(240,100);
    glEnd();

    glBegin(GL_QUADS);
    glColor3f(0.68f, 0.85f, 0.90f); // window
    glVertex2f(240,110);
    glVertex2f(240,100);
    glVertex2f(250,100);
    glVertex2f(250,110);
    glEnd();

    glBegin(GL_QUADS);
    glColor3f(0.68f, 0.85f, 0.90f); // window
    glVertex2f(250,100);
    glVertex2f(250,110);
    glVertex2f(260,110);
    glVertex2f(260,100);
    glEnd();

    glBegin(GL_QUADS);
    glColor3f(0.68f, 0.85f, 0.90f); // window
    glVertex2f(260,110);
    glVertex2f(260,100);
    glVertex2f(270,100);
    glVertex2f(270,110);
    glEnd();


    glLineWidth(0.5);
    glBegin(GL_LINES);

    glColor3f(0.0f, 0.0f, 0.0f);
    glVertex2f(230,110);
    glVertex2f(270,110);
    glEnd();

    glLineWidth(0.5);
    glBegin(GL_LINES);
    glColor3f(0.0f, 0.0f, 0.0f);
    glVertex2f(230,100);
    glVertex2f(270,100);
    glEnd();

    glLineWidth(0.5);
    glBegin(GL_LINES);
    glColor3f(0.0f, 0.0f, 0.0f);
    glVertex2f(230,100);
    glVertex2f(230,110);
    glEnd();

    glLineWidth(0.5);
    glBegin(GL_LINES);
    glColor3f(0.0f, 0.0f, 0.0f);
    glVertex2f(270,100);
    glVertex2f(270,110);
    glEnd();
    glLineWidth(0.5);
    glBegin(GL_LINES);
    glColor3f(0.0f, 0.0f, 0.0f);
    glVertex2f(240,100);
    glVertex2f(240,110);
    glEnd();
    glLineWidth(0.5);
    glBegin(GL_LINES);
    glColor3f(0.0f, 0.0f, 0.0f);
    glVertex2f(250,100);
    glVertex2f(250,110);
    glEnd();
    glLineWidth(0.5);
    glBegin(GL_LINES);
    glColor3f(0.0f, 0.0f, 0.0f);
    glVertex2f(260,100);
    glVertex2f(260,110);
    glEnd();


    glBegin(GL_QUADS);
    glColor3f(0.79f, 0.66f, 0.65f);
    glVertex2f(225,120);
    glVertex2f(230,140);
    glVertex2f(290,140);
    glVertex2f(295,120);
    glEnd();

    glBegin(GL_QUADS);
    glColor3f(0.68f, 0.85f, 0.90f);
    glVertex2f(235,140);
    glVertex2f(235,160);
    glVertex2f(250,160);
    glVertex2f(260,140);

    glEnd();

    glPopMatrix();
}

void updateBoat2M(int value)
{
    (void)value;
    moveBoat2M += 1;
    if (moveBoat2M > 1000)
    {
        moveBoat2M = -450;
    }

    glutPostRedisplay();
    glutTimerFunc(10, updateBoat2M, 0);
}
///boat3
int moveBoat3M = 0;
void boat3M()
{
    glPushMatrix();
    glTranslatef(moveBoat3M, 0, 0);
    // Boat Body (Brown)
    glColor3f(0.4f, 0.2f, 0.1f);
    glBegin(GL_POLYGON);
    glVertex2f(450, 300);
    glVertex2f(550, 300);
    glVertex2f(540, 290);
    glVertex2f(460, 290);
    glEnd();

    // Mast (Gray)
    glColor3f(0.3f, 0.3f, 0.3f);
    glLineWidth(2);
    glBegin(GL_LINES);
    glVertex2f(500, 300);
    glVertex2f(500, 350);
    glEnd();

    // Sail (White)
    glColor3f(0.03f, 0.89f, 0.69f);
    glBegin(GL_TRIANGLES);
    glVertex2f(500, 350);
    glVertex2f(520, 300);
    glVertex2f(500, 300);
    glEnd();

    glPopMatrix();
}
void updateBoat3M(int value)
{
    (void)value;
    moveBoat3M += 1;
    if (moveBoat3M > 1000)
    {
        moveBoat3M = -550;
    }

    glutPostRedisplay();
    glutTimerFunc(19, updateBoat3M, 0);

}


///Train///
int moveTrainM = 0;
void trainM()
{

    glPushMatrix();
    glTranslatef(moveTrainM, 0, 0);

    glLineWidth(5);
    glBegin(GL_LINES);

    glColor3f(0.0f, 0.0f, 0.0f);
    glVertex2f(100,239);
    glVertex2f(620,239);

    glEnd();

    for(int i=130; i<=550; i+=94)
    {
        //  rear wheel
        glColor3f(0.0f, 0.0f, 0.0f);
        circleM(i, 232, 8);
        circleM(i+30, 232, 8);

        glColor3f(0.3f, 0.3f, 0.3f);
        circleM(i, 232, 6);
        circleM(i+30, 232, 6);

    }

    glColor3f(0.0f, 0.0f, 0.0f);
    circleM(585, 232, 8);
    circleM(610, 232, 8);

    glColor3f(0.3f, 0.3f, 0.3f);
    circleM(585, 232, 6);
    circleM(610, 232, 6);



    for (int i = 100; i <= 500; i += 94)
    {

        // Train body
        glBegin(GL_QUADS);
        glColor3f(0.0f, 0.4f, 0.0f);
        glVertex2f(i, 270);
        glVertex2f(i + 90, 270);
        glVertex2f(i + 90, 231);
        glVertex2f(i, 231);
        glEnd();

        glLineWidth(5.0f); // Set line width
        glBegin(GL_LINES);
        glColor3f(1.0f, 1.0f, 1.0f); // White line
        glVertex2f(i, 247);
        glVertex2f(i+90, 247);
        glEnd();

        glLineWidth(2.0f); // Set line width
        glBegin(GL_LINES);
        glColor3f(1.0f, 1.0f, 0.0f); // White line
        glVertex2f(i, 270);
        glVertex2f(i+90, 270);
        glEnd();

        // Door 1 (left door)
        glBegin(GL_QUADS);
        glColor3f(0.0f, 0.0f, 0.0f);
        glVertex2f(i + 5, 265);
        glVertex2f(i + 15, 265);
        glVertex2f(i + 15, 235);
        glVertex2f(i + 5, 235);
        glEnd();

        // Door 2 (right door)
        glBegin(GL_QUADS);
        glColor3f(0.0f, 0.0f, 0.0f);
        glVertex2f(i + 75, 265);
        glVertex2f(i + 85, 265);
        glVertex2f(i + 85, 235);
        glVertex2f(i + 75, 235);
        glEnd();

        // Windows
        for (int j = 23; j <= 59; j += 12)
        {
            glBegin(GL_QUADS);
            glColor3f(0.0f, 0.0f, 0.0f);
            glVertex2f(i + j, 260);
            glVertex2f(i + j + 8, 260);   //(8 units wide)
            glVertex2f(i + j + 8, 252);
            glVertex2f(i + j, 252);
            glEnd();
        }
    }

//front
    glBegin(GL_POLYGON);
    glColor3f(0.0f, 0.4f, 0.0f);
    glVertex2f(570,270);
    glVertex2f(620,270);
    glVertex2f(630,265);
    glVertex2f(630,231);
    glVertex2f(570,231);

    glEnd();
//red line
    glBegin(GL_QUADS);
    glColor3f(1.0f, 0.00f, 0.0f);
    glVertex2f(570,270);
    glVertex2f(620,270);
    glVertex2f(630,265);
    glVertex2f(570,265);

    glEnd();
//front window
    glBegin(GL_QUADS);
    glColor3f(0.0f, 0.0f, 0.0f);
    glVertex2f(630,265);
    glVertex2f(595,265);
    glVertex2f(610,250);
    glVertex2f(630,250);
    glEnd();

//front door
    glBegin(GL_QUADS);
    glColor3f(0.0f, 0.0f, 0.0f);
    glVertex2f(585,265);
    glVertex2f(585,238);
    glVertex2f(600,238);
    glVertex2f(600,250);
    glEnd();

    glPopMatrix();

}

void updateTrainM(int value)
{
    (void)value;
    moveTrainM += 1;
    if (moveTrainM > 1000)
    {
        moveTrainM = -700;
    }

    glutPostRedisplay();
    glutTimerFunc(5, updateTrainM, 0);
}


//sun
int moveSunM = 0;

void sunM()
{
    glPushMatrix();
    glTranslatef(moveSunM, 0, 0);

    glColor3f(1.0, 1.0, 0.0);
    circleM(200,650,30);
    glPopMatrix();
}

void updateSunM(int value)
{
    (void)value;
    moveSunM += 1;
    if (moveSunM > 1000)
    {
        moveSunM = -300;
    }

    glutPostRedisplay();
    glutTimerFunc(80, updateSunM, 0);
}

///road light

void roadLightM()
{

    glColor3f(1.0f, 1.0f, 1.0f);

    for (int i = 0; i < 1000; i += 200)
    {
        // First vertical line
        glLineWidth(6);
        glBegin(GL_LINES);

        glVertex2f(150 + i, 445);
        glVertex2f(150 + i, 620);
        glEnd();

        // Left diagonal line
        glLineWidth(3);
        glBegin(GL_LINES);
        glVertex2f(90 + i, 600);
        glVertex2f(150 + i, 610);
        glEnd();

        // Right diagonal line
        glLineWidth(3);
        glBegin(GL_LINES);
        glVertex2f(210 + i, 620);
        glVertex2f(150 + i, 608);
        glEnd();
    }
//light

    glColor3f(1.0f,1.0f,1.0f);
    circleM(95,598,5);
    //glEnd();

    glColor3f(1.0f,1.0f,1.0f);
    circleM(208,615,5);
    //glEnd();

    glColor3f(1.0f,1.0f,1.0f);
    circleM(295,598,5);
    //glEnd();

    glColor3f(1.0f,1.0f,1.0f);
    circleM(408,615,5);
    //glEnd();

    glColor3f(1.0f,1.0f,1.0f);
    circleM(495,598,5);
    //glEnd();

    glColor3f(1.0f,1.0f,1.0f);
    circleM(608,615,5);
    //glEnd();

    glColor3f(1.0f,1.0f,1.0f);
    circleM(695,598,5);
    //glEnd();

    glColor3f(1.0f,1.0f,1.0f);
    circleM(808,615,5);
    //glEnd();

    glColor3f(1.0f,1.0f,1.0f);
    circleM(895,598,5);
    //glEnd();

    glColor3f(1.0f,1.0f,1.0f);
    circleM(1008,615,5);
    //glEnd();


}

void lineM()
{
    glLineWidth(3);
    glBegin(GL_LINES);
    glColor3f(1.0f,1.0f,1.0f);
    glVertex2f(0,350);
    glVertex2f(1000,350);
    glEnd();


}

void riverM()
{
    glBegin(GL_QUADS);
    glColor3f(0.27f, 0.51f, 0.71f);
    glVertex2f(0,349);
    glVertex2f(1000,349);
    glVertex2f(1000,0);
    glVertex2f(0,0);

    glEnd();

}

void line2M()
{
    glLineWidth(10);
    glBegin(GL_LINES);

    glColor3f(1.0f, 1.0f, 1.0f);
    glVertex2f(0,200);
    glVertex2f(1000,200);
    glEnd();
}

void bridgeM()
{

    glBegin(GL_QUADS);
    glColor3f(0.50f, 0.50f, 0.50f); // hash
    glVertex2f(0,280);
    glVertex2f(0,200);             //under
    glVertex2f(1000,200);
    glVertex2f(1000,280);

    glEnd();

///railline path

    glLineWidth(2);
    glBegin(GL_LINES);

    glColor3f(1.0f, 1.0f, 1.0f);
    glVertex2f(0,260);
    glVertex2f(1000,260);
    glEnd();

    glLineWidth(2);
    glBegin(GL_LINES);

    glColor3f(1.0f, 1.0f, 1.0f);
    glVertex2f(0,255);
    glVertex2f(1000,255);
    glEnd();

    glLineWidth(2);
    glBegin(GL_LINES);

    glColor3f(1.0f, 1.0f, 1.0f);
    glVertex2f(0,230);
    glVertex2f(1000,230);

    glEnd();

    glLineWidth(2);
    glBegin(GL_LINES);

    glColor3f(1.0f, 1.0f, 1.0f);
    glVertex2f(0,225);
    glVertex2f(1000,225);

    glEnd();

//upper road

    glBegin(GL_QUADS);
    glColor3f(0.50f, 0.50f, 0.50f); // hash
    glVertex2f(0,350);
    glVertex2f(1000,350);
    glVertex2f(1000,500);
    glVertex2f(0,500);

    glEnd();


//lines of road

    glLineWidth(2);
    glBegin(GL_LINES);

    glColor3f(1.0f, 1.0f, 1.0f);
    glVertex2f(0,497);
    glVertex2f(1000,497);
    glEnd();

//upper road middle lines

    glLineWidth(2);
    glColor3f(1.0f, 1.0f, 1.0f);
    for (int i = 0; i < 1000; i += 120)
    {
        glBegin(GL_LINES);
        glVertex2f(i,473);
        glVertex2f(i + 90,473);
        glEnd();
    }

    glColor3f(1.0f, 1.0f, 1.0f);
    for (int i = 0; i < 1000; i += 160)
    {
        glBegin(GL_QUADS);
        glVertex2f(5 + i, 405);
        glVertex2f(150 + i, 405);
        glVertex2f(145 + i, 400);
        glVertex2f(0 + i, 400);
        glEnd();
    }

    glLineWidth(3);
    glBegin(GL_LINES);

    glColor3f(1.0f, 1.0f, 1.0f);
    glVertex2f(0,450);
    glVertex2f(1000,450);
    glEnd();

    glLineWidth(4);
    glBegin(GL_LINES);

    glColor3f(1.0f, 1.0f, 1.0f);
    glVertex2f(0,445);
    glVertex2f(1000,445);
    glEnd();


    for (int i = 50; i <= 850; i += 400)
    {
        glBegin(GL_QUADS);
        glColor3f(0.00f, 0.50f, 0.50f); // Teal
        glVertex2f(i,195);
        glVertex2f(i + 150,195);
        glVertex2f(i + 105,170);
        glVertex2f(i + 45,170);
        glEnd();

        glBegin(GL_QUADS);
        glColor3f(0.75f, 0.75f, 0.75f); // Black
        glVertex2f(i + 45,170);
        glVertex2f(i + 105,170);
        glVertex2f(i + 95,100);
        glVertex2f(i + 55,100);
        glEnd();

        glBegin(GL_QUADS);
        glColor3f(0.36f, 0.40f, 0.39f); // White
        glVertex2f(i + 30,100);
        glVertex2f(i + 120,100);
        glVertex2f(i + 110,90);
        glVertex2f(i + 40,90);
        glEnd();
    }


}

///raillng

void raillingM()
{
    glLineWidth(4);
    glBegin(GL_LINES);

    glColor3f(1.0f, 1.0f, 1.0f);
    glVertex2f(0,390);
    glVertex2f(1000,390);
    glEnd();

    for(int i= 20; i<=1000; i+=50)
    {
        glLineWidth(4);
        glBegin(GL_LINES);

        glColor3f(1.0f, 1.0f, 1.0f);
        glVertex2f(i,390);
        glVertex2f(i,350);
        glEnd();

        glLineWidth(2);
        glBegin(GL_LINES);
        glColor3f(1.0f, 1.0f, 1.0f);
        glVertex2f(i,390);
        glVertex2f(i+20,350);
        glEnd();
        glLineWidth(2);
        glBegin(GL_LINES);
        glColor3f(1.0f, 1.0f, 1.0f);
        glVertex2f(i+20,350);
        glVertex2f(i+40,390);
        glEnd();

        glLineWidth(2);
        glBegin(GL_LINES);
        glColor3f(1.0f, 1.0f, 1.0f);
        glVertex2f(i+10,390);
        glVertex2f(i+20,370);
        glEnd();

        glLineWidth(2);
        glBegin(GL_LINES);
        glColor3f(1.0f, 1.0f, 1.0f);
        glVertex2f(i+20,370);
        glVertex2f(i+30,390);
        glEnd();

        glLineWidth(4);
        glBegin(GL_LINES);

        glColor3f(1.0f, 1.0f, 1.0f);
        glVertex2f(i+40,390);
        glVertex2f(i+40,350);
        glEnd();

    }
}
//crosses

//big crosses
void bigCrossM()
{

    glLineWidth(20);

    float topY = 342;
    float botY = 208;

    glBegin(GL_LINES);
    glColor3f(1.0f, 1.0f, 1.0f);

    glVertex2f(0, topY);
    glVertex2f(220, botY);
    glVertex2f(220, botY);
    glVertex2f(440, topY);

    glVertex2f(440, topY);
    glVertex2f(660, botY);
    glVertex2f(660, botY);
    glVertex2f(880, topY);

    glVertex2f(880, topY);
    glVertex2f(1050, botY);
    glEnd();

    circleM(220, botY, 10);
    circleM(660, botY, 10);
    circleM(1050, botY, 10);

    circleM(0, topY, 10);
    circleM(440, topY, 10);
    circleM(880, topY, 10);

}
//small crosses

void smallCrossM()
{
    glColor3f(1.0f, 1.0f, 1.0f);
    for (int i = 0; i < 1000; i += 430)
    {
        glBegin(GL_QUADS);

        // First quad
        glVertex2f(100 + i, 350);
        glVertex2f(130 + i, 350);
        glVertex2f(230 + i, 280);
        glVertex2f(210 + i, 280);

        glEnd();

        glBegin(GL_QUADS);

        // Second quad
        glVertex2f(228 + i, 280);
        glVertex2f(250 + i, 280);
        glVertex2f(370 + i, 350);
        glVertex2f(340 + i, 350);

        glEnd();
    }
}



void skyM()
{

    glBegin(GL_QUADS);
    glColor3f(0.529f, 0.81f, 0.98f); // sky
    glVertex2f(0,500);
    glVertex2f(1000,500);
    glVertex2f(1000,700);
    glVertex2f(0,700);

    glEnd();

}





//////////////////////////////////////////////////////////////////////////night//////////////////////////////////////////


int moveCloud1M_night = 0;
void cloud1M_night()
{
    glPushMatrix();
    glTranslatef(moveCloud1M_night, 0, 0);

    glColor3f(0.80f, 0.80f, 0.80f);

//cloud-1
    circleM(50,650,15);
    circleM(70,660,15);
    circleM(90,650,15);
    circleM(110,645,15);
    circleM(70,640,15);
    circleM(90,640,15);

    glPopMatrix();

}

void updateCloud1M_night(int value)
{
    (void)value;
    moveCloud1M_night -= 1;
    if (moveCloud1M_night <- 1000)
    {
        moveCloud1M_night = 950;
    }

    glutPostRedisplay();
    glutTimerFunc(25, updateCloud1M_night, 0);
}


//cloud-2

int moveCloud2M_night = 0;
void cloud2M_night()
{
    glPushMatrix();
    glTranslatef(moveCloud2M_night, 0, 0);

    glColor3f(0.80f, 0.80f, 0.80f);
    circleM(500,650,20);
    circleM(510,670,20);
    circleM(530,640,20);
    circleM(560,645,20);
    circleM(545,670,20);

    glPopMatrix();
}

void updateCloud2M_night(int value)
{
    (void)value;
    moveCloud2M_night += 1;
    if (moveCloud2M_night >1000)
    {
        moveCloud2M_night = -600;
    }

    glutPostRedisplay();
    glutTimerFunc(20, updateCloud2M_night, 0);
}



///plane

float movePlaneM = 0;
float planeMSpeed = 1.0f;
float savedPlaneMSpeed = 0.0f;
float planeMTireAngle = 0.0f;
bool planeMPaused = false;

void planeM()
{
    glPushMatrix();
    glTranslatef(movePlaneM, 0, 0);

    glColor3f(0,1,1);;
    circleM(459,635,10);
    glColor3f(0.698f, 0.75f, 0.709f);
    circleM(448,640,10);
    circleM(453,635,10);


    glBegin(GL_POLYGON);
    glColor3f(0.698f, 0.75f, 0.709f); // body
    glVertex2f(300, 650);
    glVertex2f(450, 650);
    glVertex2f(455, 635);
    glVertex2f(450, 625);
    glVertex2f(330, 625);
    glVertex2f(300, 640);
    glEnd();


    glBegin(GL_QUADS);
    glColor3f(0,1,1);
    glVertex2f(330, 633);
    glVertex2f(462, 633);
    glVertex2f(462, 625);
    glVertex2f(330, 625);
    glEnd();

    //upper tail light
    glColor3f(1,0,0);
    circleM(403,665,4);
    circleM(407,655,4);


    glBegin(GL_QUADS);
    glColor3f(0.698f, 0.75f, 0.709f); // upper tail
    glVertex2f(390, 675);
    glVertex2f(400, 670);
    glVertex2f(410, 650);
    glVertex2f(385, 650);
    glEnd();

    glBegin(GL_QUADS);
    glColor3f(0,1,1); // upper border
    glVertex2f(390, 675);
    glVertex2f(396, 670);
    glVertex2f(395, 650);
    glVertex2f(385, 650);
    glEnd();

    glLineWidth(1);
    glBegin(GL_LINES);
    glColor3f(0.0f, 0.0f, 0.0f);
    glVertex2f(396,671);
    glVertex2f(395,650);
    glEnd();


    glBegin(GL_QUADS);
    glColor3f(0.698f, 0.75f, 0.709f); //lower tail
    glVertex2f(415, 628);
    glVertex2f(390, 628);
    glVertex2f(370, 590);
    glVertex2f(390, 595);
    glEnd();


    glColor3f(1,0,0);
    circleM(416,615,5);

    glBegin(GL_QUADS);
    glColor3f(0.698f, 0.75f, 0.709f); //lower tail light
    glVertex2f(410, 620);
    glVertex2f(403, 610);
    glVertex2f(415, 610);
    glVertex2f(415, 620);
    glEnd();


    glColor3f(1,0,0);
    circleM(406,603.5f,4);
    glBegin(GL_QUADS);
    glColor3f(0.698f, 0.75f, 0.709f); //lower tail light
    glVertex2f(397,607);
    glVertex2f(387,600);
    glVertex2f(405,600);
    glVertex2f(405, 607);
    glEnd();



    glBegin(GL_QUADS);
    glColor3f(0,1,1); //lower border
    glVertex2f(390, 628);
    glVertex2f(403, 628);
    glVertex2f(382, 595);
    glVertex2f(370, 590);
    glEnd();


    glLineWidth(1);
    glBegin(GL_LINES);
    glColor3f(0.0f, 0.0f, 0.0f);
    glVertex2f(403, 628);
    glVertex2f(382, 594);
    glEnd();

    glBegin(GL_QUADS);
    glColor3f(0.698f, 0.75f, 0.709f); // upper back
    glVertex2f(310, 648);
    glVertex2f(325, 648);
    glVertex2f(315, 675);
    glVertex2f(305, 670);
    glEnd();

    glBegin(GL_QUADS);
    glColor3f(0,1,1); // upper back border
    glVertex2f(310, 648);
    glVertex2f(318, 648);
    glVertex2f(310, 672);
    glVertex2f(305, 670);
    glEnd();

    glLineWidth(1);
    glBegin(GL_LINES);
    glColor3f(0.0f, 0.0f, 0.0f);
    glVertex2f(318, 648);
    glVertex2f(310, 672);
    glEnd();

    glBegin(GL_QUADS);
    glColor3f(0.698f, 0.75f, 0.709f); // lower back
    glVertex2f(315, 635);
    glVertex2f(330, 630);
    glVertex2f(315, 610);
    glVertex2f(307, 616);
    glEnd();

    glBegin(GL_QUADS);
    glColor3f(0,1,1); // lower back border
    glVertex2f(315, 635);
    glVertex2f(320, 630);
    glVertex2f(312, 613);
    glVertex2f(307, 616);
    glEnd();

    glBegin(GL_QUADS);
    glColor3f(0,1,1);
    glVertex2f(330, 625);
    glVertex2f(330,633);
    glVertex2f(300,645);
    glVertex2f(300,640);
    glEnd();

    glLineWidth(1);
    glBegin(GL_LINES);
    glColor3f(0.0f, 0.0f, 0.0f);
    glVertex2f(330,633);
    glVertex2f(300,645);
    glEnd();

    glLineWidth(1);
    glBegin(GL_LINES);
    glColor3f(0.0f, 0.0f, 0.0f);
    glVertex2f(320, 630);
    glVertex2f(312, 613);
    glEnd();

    glLineWidth(1);
    glBegin(GL_LINES);
    glColor3f(0.0f, 0.0f, 0.0f);
    glVertex2f(330,632);
    glVertex2f(462,632);
    glEnd();

    for(int i=330; i<=380; i+=10)
    {
        glBegin(GL_QUADS);
        glColor3f(1.0f, 1.0f, 0.50f); // window
        glVertex2f(i, 643);
        glVertex2f(i+8, 643);
        glVertex2f(i+8, 635);
        glVertex2f(i, 635);
        glEnd();

    }
    for(int i=330; i<=380; i+=10)
    {
        // window border
        glLineWidth(1);
        glBegin(GL_LINES);
        glColor3f(0.0f, 0.0f, 0.0f);
        glVertex2f(i,643);
        glVertex2f(i+8,643);
        glEnd();

        glLineWidth(1);
        glBegin(GL_LINES);
        glColor3f(0.0f, 0.0f, 0.0f);
        glVertex2f(i+8, 643);
        glVertex2f(i+8, 635);
        glEnd();

        glLineWidth(1);
        glBegin(GL_LINES);
        glColor3f(0.0f, 0.0f, 0.0f);
        glVertex2f(i+8, 635);
        glVertex2f(i, 635);
        glEnd();

        glLineWidth(1);
        glBegin(GL_LINES);
        glColor3f(0.0f, 0.0f, 0.0f);
        glVertex2f(i,643);
        glVertex2f(i, 635);
        glEnd();

    }

    glBegin(GL_QUADS);
    glColor3f(0.0f, 0.0f, 0.0f);  //door
    glVertex2f(390, 645);
    glVertex2f(400, 645);
    glVertex2f(400, 630);
    glVertex2f(390, 630);
    glEnd();

    for(int i=404; i<=430; i+=10)
    {
        glBegin(GL_QUADS);
        glColor3f(1.0f, 1.0f, 0.50f); // window
        glVertex2f(i, 643);
        glVertex2f(i+8, 643);
        glVertex2f(i+8, 635);
        glVertex2f(i, 635);
        glEnd();
    }

    for(int i=404; i<=430; i+=10)
    {
        glLineWidth(1);
        glBegin(GL_LINES);
        glColor3f(0.0f, 0.0f, 0.0f);  //window border
        glVertex2f(i,643);
        glVertex2f(i+8,643);
        glEnd();

        glLineWidth(1);
        glBegin(GL_LINES);
        glColor3f(0.0f, 0.0f, 0.0f);  //window border
        glVertex2f(i+8,643);
        glVertex2f(i+8,635);
        glEnd();


        glLineWidth(1);
        glBegin(GL_LINES);
        glColor3f(0.0f, 0.0f, 0.0f);  //window border
        glVertex2f(i+8,635);
        glVertex2f(i,635);
        glEnd();

        glLineWidth(1);
        glBegin(GL_LINES);
        glColor3f(0.0f, 0.0f, 0.0f);  //window border
        glVertex2f(i,635);
        glVertex2f(i,643);
        glEnd();
    }


    glBegin(GL_QUADS);
    glColor3f(0.0f, 0.0f, 0.0f);
    glVertex2f(456, 643);
    glVertex2f(435, 643);
    glVertex2f(435, 635);
    glVertex2f(461, 635);
    glEnd();

    /*glColor3f(0.0f, 0.0f, 0.0f);
       circleM(457,639,4.5f);*/


    glBegin(GL_QUADS);
    glColor3f(0.0f, 0.0f, 0.0f);
    glVertex2f(457, 643);
    glVertex2f(435, 643);
    glVertex2f(435, 635);
    glVertex2f(464, 635);
    glEnd();

    glBegin(GL_QUADS);
    glColor3f(1.0f, 1.0f, 0.50f);
    glVertex2f(456, 642);
    glVertex2f(436, 642);
    glVertex2f(436, 636);
    glVertex2f(463, 636);
    glEnd();


    glPopMatrix();
}

void updatePlaneM(int value)
{
    (void)value;
    movePlaneM += planeMSpeed;
    if (movePlaneM > 1000)
    {
        movePlaneM = -500;
    }

    glutPostRedisplay();
    glutTimerFunc(16,updatePlaneM, 0);
}


///car3

float M_moveCar3_night = 0;
float M_car3_nightSpeed = 1.0f;
float M_savedCar3_nightSpeed = 0.0f;
float M_car3_nightTireAngle = 0.0f;
bool  M_car3_nightPaused = false;

void M_car3_night()
{
    glPushMatrix();
    glTranslatef(M_moveCar3_night, 0, 0);

    glBegin(GL_POLYGON);
    glColor3f(0.451f, 0.576f, 0.702f);  //car body
    glVertex2f(735, 507);
    glVertex2f(750,520);
    glVertex2f(800, 520);
    glVertex2f(805, 500);
    glVertex2f(805, 480);
    glVertex2f(700, 480);
    glVertex2f(710, 505);
    glVertex2f(770, 500);
    glEnd();

    glBegin(GL_QUADS);
    glColor3f(1,1,0.0f);  //car light
    glVertex2f(710,500);
    glVertex2f(715,500);
    glVertex2f(715,495);
    glVertex2f(705,492);
    glEnd();

    glBegin(GL_QUADS);
    glColor3f(1,1,0.60f);
    glVertex2f(710,500);
    glVertex2f(650,520);
    glVertex2f(650,480);
    glVertex2f(710,495);
    glEnd();


    glBegin(GL_QUADS);    //window
    glColor3f(1,1,0.6);
    glVertex2f(750,515);
    glVertex2f(765,515);
    glVertex2f(765,503);
    glVertex2f(742,503);
    glEnd();

    glBegin(GL_QUADS);
    glColor3f(1,1,0.6);
    glVertex2f(770,515);
    glVertex2f(795,515);
    glVertex2f(797,503);
    glVertex2f(770,503);
    glEnd();

    glBegin(GL_QUADS);
    glColor3f(0.5,0.5,0.5);

    glVertex2f(805,500);
    glVertex2f(810,500);
    glVertex2f(810,490);
    glVertex2f(805,490);
    glEnd();

    //wheel
    glPushMatrix();
    glTranslatef(720,480, 0);
    glRotatef(car1MTireAngle, 0.0, 0.0, 1.0);
    glTranslatef(-720,-480, 0);

    glColor3f(0,0,0);
    circleM(720,480,7);
    glColor3f(0.3,0.3,0.3);
    circleM(720,480,5);

    glPopMatrix();

    glPushMatrix();
    glTranslatef(790,480, 0);
    glRotatef(car1MTireAngle, 0.0, 0.0, 1.0);
    glTranslatef(-790,-480, 0);

    glColor3f(0,0,0);
    circleM(790,480,7);
    glColor3f(0.3,0.3,0.3);
    circleM(790,480,5);

    glPopMatrix();

    glPopMatrix();

}

void M_updateCar3_night(int value)
{
    (void)value;
    M_moveCar3_night -= 1;
    if (M_moveCar3_night <- 1000)
    {
        M_moveCar3_night = 400;
    }

    M_car3_nightTireAngle +=1;
    glutPostRedisplay();
    glutTimerFunc(20,M_updateCar3_night, 0);
}



///car4_night

float M_moveCar4_night = 0;
float M_car4_nightSpeed = 1.0f;
float M_savedCar4_nightSpeed = 0.0f;
float M_car4_nightTireAngle = 0.0f;
bool  M_car4_nightPaused = false;

void M_car4_night()
{

    glPushMatrix();
    glTranslatef(M_moveCar4_night, 0, 0);

    glBegin(GL_QUADS);
    glColor3f(0.431, 0.149, 0.055); // BODY
    glVertex2f(500,440);
    glVertex2f(590,440);
    glVertex2f(590,400);
    glVertex2f(500,400);
    //glVertex2f();
    glEnd();

    glColor3f(1,1,0);   //light
    circleM(667,423,7);

    glBegin(GL_QUADS);
    glColor3f(1,1,0.87); // light
    glVertex2f(672,425);
    glVertex2f(740,440);
    glVertex2f(740,410);
    glVertex2f(672,420);
    glEnd();

    glBegin(GL_POLYGON);
    glColor3f(0.584, 0.271, 0.208);
    glVertex2f(590,400); //front body
    glVertex2f(590,470);
    glVertex2f(630,470);
    glVertex2f(630,467);
    glVertex2f(625,467);
    glVertex2f(640,440);
    glVertex2f(670,440);
    glVertex2f(670,400);
    glEnd();

    glBegin(GL_QUADS);
    glColor3f(1,1,0.5);
    glVertex2f(600,460);  //window
    glVertex2f(620,460);
    glVertex2f(630,440);
    glVertex2f(600,440);
    glEnd();

    glLineWidth(7);
    glBegin(GL_LINES);
    glColor3f(0.0f, 0.0f, 0.0f); //black
    glVertex2f(493, 405);
    glVertex2f(510, 405);
    glEnd();

    glLineWidth(10);
    glBegin(GL_LINES);
    glColor3f(1.0f, 1.0f, 0.10f);
    glVertex2f(500, 425);          //back light
    glVertex2f(505, 425);
    glEnd();

    //wheel
    glPushMatrix();
    glTranslatef(525,400, 0);
    glRotatef(M_car4_nightTireAngle, 0.0, 0.0, 1.0);
    glTranslatef(-525,-400, 0);

    glColor3f(0.0f, 0.0f, 0.0f);
    circleM(525,400,9);
    glColor3f(0.30f, 0.30f, 0.30f);
    circleM(525,400,5);
    glPopMatrix();

    glPushMatrix();
    glTranslatef(600,400, 0);
    glRotatef(M_car4_nightTireAngle, 0.0, 0.0, 1.0);
    glTranslatef(-600,-400, 0);

    glColor3f(0.0f, 0.0f, 0.0f);
    circleM(600,400,9);
    glColor3f(0.30f, 0.30f, 0.30f);
    circleM(600,400,5);
    glPopMatrix();


    glPopMatrix();

}

void M_updateCar4_night(int value)
{
    (void)value;
    M_moveCar4_night += 1;
    if (M_moveCar4_night > 1000)
    {
        M_moveCar4_night = -750;
    }

    M_car4_nightTireAngle +=1;

    glutPostRedisplay();
    glutTimerFunc(6, M_updateCar4_night, 0);
}


//car1night

float moveCar1_nightM = 0;
float car1_nightMSpeed = 1.0f;
float savedcar1_nightMSpeed = 0.0f;
float car1_nightMTireAngle = 0.0f;
bool car1_nightMPaused = false;

void car1_nightM()
{
    glPushMatrix();
    glTranslatef(moveCar1_nightM, 0, 0);



    // car body
    glBegin(GL_QUADS);
    glColor3f(0.8f, 0.1f, 0.1f); // Red
    glVertex2f(150, 435);
    glVertex2f(225, 435);
    glVertex2f(215, 445);
    glVertex2f(160, 445);
    glEnd();


    glBegin(GL_QUADS);
    glColor3f(1.0f, 1.0f, 0.87f); // yellow light
    glVertex2f(220, 443);
    glVertex2f(270, 455);
    glVertex2f(270, 430);
    glVertex2f(220, 440);
    glEnd();

    // Draw the minimized roof
    glBegin(GL_QUADS);
    glColor3f(0.6f, 0.0f, 0.0f); // Darker red
    glVertex2f(165, 445);
    glVertex2f(210, 445);
    glVertex2f(205, 455);
    glVertex2f(170, 455);
    glEnd();

    // Draw the window
    glBegin(GL_QUADS);
    glColor3f(0.5f, 0.8f, 1.0f);
    glVertex2f(170, 445);
    glVertex2f(205, 445);
    glVertex2f(200, 452);
    glVertex2f(175, 452);
    glEnd();


    // front wheel
    glPushMatrix();
    glTranslatef(165, 435, 0);
    glRotatef(car1MTireAngle, 0.0, 0.0, 1.0);
    glTranslatef(-165, -435, 0);


    glColor3f(0.0f, 0.0f, 0.0f); //black
    circleM(165, 435, 6);

    glColor3f(0.3f, 0.3f, 0.3f); // Gray
    circleM(165, 435, 4);


    glLineWidth(1);
    glBegin(GL_LINES);
    glColor3f(0,0,0); // black line
    glVertex2f(160, 435);
    glVertex2f(170, 435);
    glEnd();

    glPopMatrix();

    //  rear wheel

    glPushMatrix();
    glTranslatef(210, 435, 0);
    glRotatef(car1MTireAngle, 0.0, 0.0, 1.0);
    glTranslatef(-210, -435, 0);

    glColor3f(0.0f, 0.0f, 0.0f);
    circleM(210, 435, 6);


    glColor3f(0.3f, 0.3f, 0.3f);
    circleM(210, 435, 4);

    glLineWidth(1);
    glBegin(GL_LINES);
    glColor3f(0,0,0); // black line
    glVertex2f(205, 435);
    glVertex2f(215, 435);
    glEnd();

    glPopMatrix();


    glPopMatrix();
}

void updateCar1_nightM(int value)
{
    (void)value;
    moveCar1_nightM += 1;
    if (moveCar1_nightM > 1000)
    {
        moveCar1_nightM = -300;
    }

    car1_nightMTireAngle +=1;

    glutPostRedisplay();
    glutTimerFunc(16, updateCar1_nightM, 0);
}


///raillng night

void raillingM_night()
{
    glLineWidth(4);
    glBegin(GL_LINES);

    glColor3f(0.80f, 0.80f, 0.80f);
    glVertex2f(0,390);
    glVertex2f(1000,390);
    glEnd();

    for(int i= 20; i<=1000; i+=50)
    {
        glLineWidth(4);
        glBegin(GL_LINES);

        glColor3f(0.80f, 0.80f, 0.80f);
        glVertex2f(i,390);
        glVertex2f(i,350);
        glEnd();

        glLineWidth(2);
        glBegin(GL_LINES);
        glColor3f(0.80f, 0.80f, 0.80f);
        glVertex2f(i,390);
        glVertex2f(i+20,350);
        glEnd();
        glLineWidth(2);
        glBegin(GL_LINES);
        glColor3f(0.80f, 0.80f, 0.80f);
        glVertex2f(i+20,350);
        glVertex2f(i+40,390);
        glEnd();

        glLineWidth(2);
        glBegin(GL_LINES);
        glColor3f(0.80f, 0.80f, 0.80f);
        glVertex2f(i+10,390);
        glVertex2f(i+20,370);
        glEnd();

        glLineWidth(2);
        glBegin(GL_LINES);
        glColor3f(0.80f, 0.80f, 0.80f);
        glVertex2f(i+20,370);
        glVertex2f(i+30,390);
        glEnd();

        glLineWidth(4);
        glBegin(GL_LINES);

        glColor3f(0.80f, 0.80f, 0.80f);
        glVertex2f(i+40,390);
        glVertex2f(i+40,350);
        glEnd();

    }
}

///boats

//boat 1
int moveBoat1_nightM = 0;
void boat1_nightM()
{
    glPushMatrix();
    glTranslatef(moveBoat1_nightM, 0, 0);

    glBegin(GL_QUADS);
    glColor3f(0.00f, 0.00f, 0.00f);
    glVertex2f(900,50);
    glVertex2f(990,50);
    glVertex2f(980,40);
    glVertex2f(910,40);
    glEnd();

    glBegin(GL_TRIANGLES);
    glColor3f(1.00f, 1.0f, 0.05f);
    glVertex2f(910,50);
    glVertex2f(920,60);
    glVertex2f(930,50);
    glEnd();

    glBegin(GL_QUADS);
    glColor3f(1.0f, 0.20f, 0.60f);
    glVertex2f(918,60);
    glVertex2f(950,60);
    glVertex2f(958,50);
    glVertex2f(930,50);
    glEnd();

    glPopMatrix();

}

void updateBoat1_nightM(int value)
{
    (void)value;
    moveBoat1_nightM -= 1;
    if (moveBoat1_nightM < -1000)
    {
        moveBoat1_nightM = 100;
    }

    glutPostRedisplay();
    glutTimerFunc(16, updateBoat1_nightM, 0);
}

//boat 2

int moveBoat2_nightM = 0;
void boat2_nightM()
{
    glPushMatrix();
    glTranslatef(moveBoat2_nightM, 0, 0);

    glBegin(GL_QUADS);
    glColor3f(0.235f, 0.235f, 0.235f); // lower body
    glVertex2f(200,90);
    glVertex2f(390,90);
    glVertex2f(380,70);
    glVertex2f(210,70);
    glEnd();

    glBegin(GL_QUADS);
    glColor3f(0.235f, 0.235f, 0.235f); // lower body
    glVertex2f(270,90);
    glVertex2f(280,105);
    glVertex2f(328,105);
    glVertex2f(320,90);
    glEnd();


    glBegin(GL_POLYGON);
    glColor3f(0.75f, 0.65f, 0.58f);  //upper body
    glVertex2f(280,105);
    glVertex2f(270,90);
    glVertex2f(210,90);
    glVertex2f(220,120);
    glVertex2f(300,120);
    glVertex2f(310,105);

    glEnd();

    glBegin(GL_QUADS);
    glColor3f(1,1,0.5); // window
    glVertex2f(230,100);
    glVertex2f(230,110);
    glVertex2f(240,110);
    glVertex2f(240,100);
    glEnd();

    glBegin(GL_QUADS);
    glColor3f(1,1,0.5); // window
    glVertex2f(240,110);
    glVertex2f(240,100);
    glVertex2f(250,100);
    glVertex2f(250,110);
    glEnd();

    glBegin(GL_QUADS);
    glColor3f(1,1,0.5); // window
    glVertex2f(250,100);
    glVertex2f(250,110);
    glVertex2f(260,110);
    glVertex2f(260,100);
    glEnd();

    glBegin(GL_QUADS);
    glColor3f(1,1,0.5); // window
    glVertex2f(260,110);
    glVertex2f(260,100);
    glVertex2f(270,100);
    glVertex2f(270,110);
    glEnd();


    glLineWidth(0.5);
    glBegin(GL_LINES);
    glColor3f(0.0f, 0.0f, 0.0f);
    glVertex2f(230,110);
    glVertex2f(270,110);
    glEnd();
    glLineWidth(0.5);
    glBegin(GL_LINES);

    glColor3f(0.0f, 0.0f, 0.0f);
    glVertex2f(230,100);
    glVertex2f(270,100);
    glEnd();
    glLineWidth(0.5);
    glBegin(GL_LINES);

    glColor3f(0.0f, 0.0f, 0.0f);
    glVertex2f(230,100);
    glVertex2f(230,110);
    glEnd();
    glLineWidth(0.5);
    glBegin(GL_LINES);
    glColor3f(0.0f, 0.0f, 0.0f);
    glVertex2f(270,100);
    glVertex2f(270,110);
    glEnd();
    glLineWidth(0.5);
    glBegin(GL_LINES);
    glColor3f(0.0f, 0.0f, 0.0f);
    glVertex2f(240,100);
    glVertex2f(240,110);
    glEnd();
    glLineWidth(0.5);
    glBegin(GL_LINES);
    glColor3f(0.0f, 0.0f, 0.0f);
    glVertex2f(250,100);
    glVertex2f(250,110);
    glEnd();
    glLineWidth(0.5);
    glBegin(GL_LINES);
    glColor3f(0.0f, 0.0f, 0.0f);
    glVertex2f(260,100);
    glVertex2f(260,110);
    glEnd();


    glBegin(GL_QUADS);
    glColor3f(0.63f, 0.53f, 0.52f);
    glVertex2f(225,120);
    glVertex2f(230,140);
    glVertex2f(290,140);
    glVertex2f(295,120);
    glEnd();

    glBegin(GL_QUADS);
    glColor3f(0.54f, 0.68f, 0.72f);
    glVertex2f(235,140);
    glVertex2f(235,160);
    glVertex2f(250,160);
    glVertex2f(260,140);

    glEnd();

    for(int i=215; i<=310; i+=10)
    {
        glColor3f(1.0f, 1.0f, 0.0f);
        circleM(i,80,3);
    }


    glBegin(GL_QUADS);
    glColor3f(1.0f, 0.4f, 0.4f);
    glVertex2f(323,90);
    glVertex2f(390,100);
    glVertex2f(390,76);
    glVertex2f(323,85);
    glEnd();

    glLineWidth(0.5);
    glBegin(GL_LINES);
    glColor3f(1.0f, 0.0f, 0.0f);
    glVertex2f(325,90);
    glVertex2f(380,100);
    glEnd();

    glLineWidth(0.5);
    glBegin(GL_LINES);
    glColor3f(1.0f, 0.0f, 0.0f);
    glVertex2f(323,85);
    glVertex2f(390,76);
    glEnd();

    glPopMatrix();
}

void updateBoat2_nightM(int value)
{
    (void)value;
    moveBoat2_nightM += 1;
    if (moveBoat2_nightM > 1000)
    {
        moveBoat2_nightM = -450;
    }

    glutPostRedisplay();
    glutTimerFunc(16, updateBoat2_nightM, 0);
}

//moon
int moveMoonM = 0;

void moonM()
{
    glPushMatrix();
    glTranslatef(moveMoonM, 0, 0);
    glDisable(GL_LIGHTING);

    // The main moon body
    glColor3f(1.0f, 1.0f, 1.0f);
    circleM(800, 650, 30);

    // The "cutout" circle (matching sky_nightM color)
    glColor3f(0.21f, 0.27f, 0.31f);
    circleM(785, 660, 30);

    glEnable(GL_LIGHTING);
    glPopMatrix();
}


void updateMoonM(int value)
{
    (void)value;
    moveMoonM -= 1;
    if (moveMoonM <- 1000)
    {
        moveMoonM = 300;
    }

    glutPostRedisplay();
    glutTimerFunc(80, updateMoonM, 0);
}

void M_star()
{
    glPointSize(2); // Set point size
    glBegin(GL_POINTS);
    glColor3f(1.0, 1.0, 1.0);
    glVertex2f(100,650);
    glVertex2f(300,650);
    glVertex2f(500,640);
    glVertex2f(700,670);
    glVertex2f(400,600);
    glVertex2f(900,650);
    glVertex2f(200,550);


    glEnd();

}

///road light night

void roadLight_nightM()
{

    glColor3f(0.8f, 0.8f, 0.8f);

    for (int i = 0; i < 1000; i += 200)
    {
        // First vertical line
        glLineWidth(6);
        glBegin(GL_LINES);

        glVertex2f(150 + i, 445);
        glVertex2f(150 + i, 620);
        glEnd();

        // Left diagonal line
        glLineWidth(3);
        glBegin(GL_LINES);
        glVertex2f(90 + i, 600);
        glVertex2f(150 + i, 610);
        glEnd();

        // Right diagonal line
        glLineWidth(3);
        glBegin(GL_LINES);
        glVertex2f(210 + i, 620);
        glVertex2f(150 + i, 608);
        glEnd();
    }
}

///light

void light_nightM()
{

    glColor3f(1.0f,1.0f,0.0f);
    circleM(95,598,5);
    //glEnd();

    glColor3f(1.0f,1.0f,0.0f);
    circleM(208,615,5);
    //glEnd();

    glColor3f(1.0f,1.0f,0.0f);
    circleM(295,598,5);
    //glEnd();

    glColor3f(1.0f,1.0f,0.0f);
    circleM(408,615,5);
    //glEnd();

    glColor3f(1.0f,1.0f,0.0f);
    circleM(495,598,5);
    //glEnd();

    glColor3f(1.0f,1.0f,0.0f);
    circleM(608,615,5);
    //glEnd();

    glColor3f(1.0f,1.0f,0.0f);
    circleM(695,598,5);
    //glEnd();

    glColor3f(1.0f,1.0f,0.0f);
    circleM(808,615,5);
    //glEnd();

    glColor3f(1.0f,1.0f,0.0f);
    circleM(895,598,5);
    //glEnd();

    glColor3f(1.0f,1.0f,0.0f);
    circleM(1008,615,5);
    //glEnd();


}



void line_nightM()
{
    glLineWidth(3);
    glBegin(GL_LINES);

    glColor3f(0.8f, 0.8f, 0.8f);
    glVertex2f(0,350);
    glVertex2f(1000,350);
    glEnd();


}


///train_night


float moveTrainM_night = 0;
float trainM_nightSpeed = 1.0f;
float savedTrainM_nightSpeed = 0.0f;
float trainM_nightTireAngle = 0.0f;
bool trainM_nightPaused = false;

void trainM_night()
{

    glPushMatrix();
    glTranslatef(moveTrainM_night, 0, 0);

    glLineWidth(5);
    glBegin(GL_LINES);

    glColor3f(0.0f, 0.0f, 0.0f);
    glVertex2f(90,239);
    glVertex2f(560,239);

    glEnd();

    for(int i=130; i<=550; i+=94)
    {
        //  rear wheel
        glColor3f(0.0f, 0.0f, 0.0f);
        circleM(i, 232, 8);
        circleM(i+30, 232, 8);

        glColor3f(0.3f, 0.3f, 0.3f);
        circleM(i, 232, 6);
        circleM(i+30, 232, 6);

    }

//front wheel

    glColor3f(0.0f, 0.0f, 0.0f);
    circleM(50, 232, 8);
    glColor3f(0.3f, 0.3f, 0.3f);
    circleM(50, 232, 6);

    glColor3f(0.0f, 0.0f, 0.0f);
    circleM(80, 232, 8);
    glColor3f(0.3f, 0.3f, 0.3f);
    circleM(80, 232, 6);




    for (int i = 100; i <= 500; i += 94)
    {

        // Train body
        glBegin(GL_QUADS);
        glColor3f(0.0f, 0.2f, 0.0f);
        glVertex2f(i, 270);
        glVertex2f(i + 90, 270);
        glVertex2f(i + 90, 231);
        glVertex2f(i, 231);
        glEnd();

        glLineWidth(5.0f); // Set line width
        glBegin(GL_LINES);
        glColor3f(1.0f, 1.0f, 1.0f); // White line
        glVertex2f(i, 247);
        glVertex2f(i+90, 247);
        glEnd();

        glLineWidth(2.0f); // Set line width
        glBegin(GL_LINES);
        glColor3f(1.0f, 1.0f, 0.0f); // White line
        glVertex2f(i, 270);
        glVertex2f(i+90, 270);
        glEnd();

        // Door 1 (left door)
        glBegin(GL_QUADS);
        glColor3f(1,1,0.5f);
        glVertex2f(i + 5, 265);
        glVertex2f(i + 15, 265);
        glVertex2f(i + 15, 235);
        glVertex2f(i + 5, 235);
        glEnd();

        // Door 2 (right door)
        glBegin(GL_QUADS);
        glColor3f(1,1,0.5f);
        glVertex2f(i + 75, 265);
        glVertex2f(i + 85, 265);
        glVertex2f(i + 85, 235);
        glVertex2f(i + 75, 235);
        glEnd();

        // Windows
        for (int j = 23; j <= 59; j += 12)
        {
            glBegin(GL_QUADS);
            glColor3f(1,1,0.5f);
            glVertex2f(i + j, 260);
            glVertex2f(i + j + 8, 260);   //(8 units wide)
            glVertex2f(i + j + 8, 252);
            glVertex2f(i + j, 252);
            glEnd();
        }
    }

//front
    glBegin(GL_POLYGON);
    glColor3f(0.0f, 0.2f, 0.0f);
    glVertex2f(95,270);
    glVertex2f(45,270);
    glVertex2f(35,265);
    glVertex2f(35,231);
    glVertex2f(95,231);

    glEnd();
//red line
    glBegin(GL_QUADS);
    glColor3f(0.80f, 0.00f, 0.0f);
    glVertex2f(95,270);
    glVertex2f(45,270);
    glVertex2f(35,265);
    glVertex2f(95,265);

    glEnd();
//front window
    glBegin(GL_QUADS);
    glColor3f(1,1,0.5f);
    glVertex2f(35,265);
    glVertex2f(70,265);
    glVertex2f(55,250);
    glVertex2f(35,250);
    glEnd();

//front door
    glBegin(GL_QUADS);
    glColor3f(1,1,0.5f);
    glVertex2f(75,265);
    glVertex2f(75,238);
    glVertex2f(60,238);
    glVertex2f(60,250);
    glEnd();

    glPopMatrix();

}

void updateTrainM_night(int value)
{
    (void)value;
    if(!trainM_nightPaused)
    {
        moveTrainM_night -= trainM_nightSpeed;
        if (moveTrainM_night <- 1000)
        {
            moveTrainM_night = 950;
        }

        glutPostRedisplay();
    }
    glutTimerFunc(5, updateTrainM_night, 0);
}



void river_nightM()
{
    glBegin(GL_QUADS);
    //glColor3f(0.118f, 0.16f, 0.24f);
    glColor3f(0.039f, 0.059f, 0.137f);
    glVertex2f(0,349);
    glVertex2f(1000,349);
    glVertex2f(1000,0);
    glVertex2f(0,0);

    glEnd();

}

void line2_nightM()
{
    glLineWidth(10);
    glBegin(GL_LINES);

    glColor3f(0.80f, 0.80f, 0.80f);
    glVertex2f(0,200);
    glVertex2f(1000,200);
    glEnd();
}

void bridge_nightM()
{

    glBegin(GL_QUADS);
    glColor3f(0.10f, 0.10f, 0.10f); // hash
    glVertex2f(0,280);
    glVertex2f(0,200);             //under
    glVertex2f(1000,200);
    glVertex2f(1000,280);

    glEnd();

//railline path
    glLineWidth(2);
    glBegin(GL_LINES);

    glColor3f(0.80f, 0.80f, 0.80f);
    glVertex2f(0,260);
    glVertex2f(1000,260);
    glEnd();

    glLineWidth(2);
    glBegin(GL_LINES);

    glColor3f(0.80f, 0.80f, 0.80f);
    glVertex2f(0,255);
    glVertex2f(1000,255);
    glEnd();

    glLineWidth(2);
    glBegin(GL_LINES);

    glColor3f(0.80f, 0.80f, 0.80f);
    glVertex2f(0,230);
    glVertex2f(1000,230);

    glEnd();

    glLineWidth(2);
    glBegin(GL_LINES);

    glColor3f(0.80f, 0.80f, 0.80f);
    glVertex2f(0,225);
    glVertex2f(1000,225);

    glEnd();

//upper road

    glBegin(GL_QUADS);
    glColor3f(0.10f, 0.10f, 0.10f); // hash
    glVertex2f(0,350);
    glVertex2f(1000,350);
    glVertex2f(1000,500);
    glVertex2f(0,500);

    glEnd();


//lines of road

    glLineWidth(2);
    glBegin(GL_LINES);

    glColor3f(0.80f, 0.80f, 0.80f);
    glVertex2f(0,497);
    glVertex2f(1000,497);
    glEnd();

//upper road middle lines

    glLineWidth(2);
    glColor3f(0.8f, 0.8f, 0.8f);
    for (int i = 0; i < 1000; i += 120)
    {
        glBegin(GL_LINES);
        glVertex2f(i,473);
        glVertex2f(i + 90,473);
        glEnd();
    }

    glColor3f(0.8f, 0.8f, 0.8f);
    for (int i = 0; i < 1000; i += 160)
    {
        glBegin(GL_QUADS);
        glVertex2f(5 + i, 405);
        glVertex2f(150 + i, 405);
        glVertex2f(145 + i, 400);
        glVertex2f(0 + i, 400);
        glEnd();
    }

    glLineWidth(3);
    glBegin(GL_LINES);

    glColor3f(0.80f, 0.80f, 0.80f);
    glVertex2f(0,450);
    glVertex2f(1000,450);
    glEnd();

    glLineWidth(4);
    glBegin(GL_LINES);

    glColor3f(0.80f, 0.80f, 0.80f);
    glVertex2f(0,445);
    glVertex2f(1000,445);
    glEnd();


//pillers of bridge

    for (int i = 50; i <= 850; i += 400)
    {
        glBegin(GL_QUADS);
        glColor3f(0.00f, 0.20f, 0.20f); // Teal
        glVertex2f(i,195);
        glVertex2f(i + 150,195);
        glVertex2f(i + 105,170);
        glVertex2f(i + 45,170);
        glEnd();

        glBegin(GL_QUADS);
        glColor3f(0.75f, 0.75f, 0.75f); // Black
        glVertex2f(i + 45,170);
        glVertex2f(i + 105,170);
        glVertex2f(i + 95,100);
        glVertex2f(i + 55,100);
        glEnd();

        glBegin(GL_QUADS);
        glColor3f(0.36f, 0.40f, 0.39f); // White
        glVertex2f(i + 30,100);
        glVertex2f(i + 120,100);
        glVertex2f(i + 110,90);
        glVertex2f(i + 40,90);
        glEnd();
    }


}

//crosses

//big crosses
void M_bigCross_night()
{

    glLineWidth(20);

    float topY = 342;
    float botY = 208;

    glBegin(GL_LINES);
    glColor3f(0.8f, 0.8f, 0.8f);

    glVertex2f(0, topY);
    glVertex2f(220, botY);
    glVertex2f(220, botY);
    glVertex2f(440, topY);

    glVertex2f(440, topY);
    glVertex2f(660, botY);
    glVertex2f(660, botY);
    glVertex2f(880, topY);

    glVertex2f(880, topY);
    glVertex2f(1050, botY);
    glEnd();

    glColor3f(0.8f, 0.8f, 0.8f);

    circleM(220, botY, 10);
    circleM(660, botY, 10);
    circleM(1050, botY, 10);

    circleM(0, topY, 10);
    circleM(440, topY, 10);
    circleM(880, topY, 10);

}

void M_smallCross_night()
{
    glColor3f(0.7f, 0.7f, 0.7f);

    for (int i = 0; i < 1000; i += 430)
    {
        glBegin(GL_QUADS);

        glVertex2f(100 + i, 350);
        glVertex2f(130 + i, 350);
        glVertex2f(230 + i, 280);
        glVertex2f(210 + i, 280);

        glEnd();

        glBegin(GL_QUADS);

        glVertex2f(228 + i, 280);
        glVertex2f(250 + i, 280);
        glVertex2f(370 + i, 350);
        glVertex2f(340 + i, 350);

        glEnd();
    }
}

void sky_nightM()
{

    glDisable(GL_LIGHTING);
    glBegin(GL_QUADS);
    glColor3f(0.21f, 0.27f, 0.3098f);
    glVertex2f(0,500);
    glVertex2f(1000,500);
    glVertex2f(1000,700);
    glVertex2f(0,700);

    glEnd();

}



/////////   function calling for day/////////

void dayM()
{
    // REMOVED: glClear(GL_COLOR_BUFFER_BIT);
    // Let the main display() function handle the clear.

    riverM();
    boat3M();
    bridgeM();
    lineM();
    line2M();
    trainM();
    bigCrossM();
    smallCrossM();
    boat1M();
    boat2M();
    skyM();

    // ... (Your Lighting Setup Code stays here) ...

    glDisable(GL_LIGHTING);
    sunM();
    glEnable(GL_LIGHTING);

    truckM();
    busM();
    cloud1M();
    cloud2M();
    cloud3M();
    roadLightM();
    car1M();
    Mcar5();
    ambulanceM();
    raillingM();
}

/////////   function calling for night /////////

void nightM()
{
    glClear(GL_COLOR_BUFFER_BIT);

    glDisable(GL_LIGHTING);

    river_nightM();
    bridge_nightM();
    line_nightM();
    line2_nightM();
    boat1_nightM();
    boat2_nightM();
    sky_nightM();

    // ==========================================
    // MOON LIGHTING SETUP (GL_LIGHT0)
    // ==========================================
    float moonX_M = 800.0f + moveMoonM;
    float moonY_M = 650.0f;
    GLfloat lightPos[] = { moonX_M, moonY_M, 200.0f, 1.0f };
    glLightfv(GL_LIGHT0, GL_POSITION, lightPos);

    GLfloat moonLightColor[] = { 0.4f, 0.4f, 0.5f, 1.0f }; // Dimmer light for night
    glLightfv(GL_LIGHT0, GL_DIFFUSE, moonLightColor);
    glLightfv(GL_LIGHT0, GL_SPECULAR, moonLightColor);
    GLfloat ambientColor[] = { 0.25f, 0.25f, 0.3f, 1.0f }; // Increased ambient for brighter night
    glLightfv(GL_LIGHT0, GL_AMBIENT, ambientColor);
    glEnable(GL_LIGHT0);

    // ==========================================
    // LAMPPOST LIGHTING SETUP (GL_LIGHT1)
    // ==========================================
    glEnable(GL_LIGHT1);
    // Position: Central position for lampposts (they are spread across the scene)
    GLfloat lampPos[] = { 500.0f, 600.0f, 150.0f, 1.0f };
    glLightfv(GL_LIGHT1, GL_POSITION, lampPos);

    GLfloat yellowLight[] = { 0.8f, 0.8f, 0.5f, 1.0f }; // Yellow lamppost light
    GLfloat lampAmbient[] = { 0.15f, 0.15f, 0.1f, 1.0f };
    glLightfv(GL_LIGHT1, GL_DIFFUSE, yellowLight);
    glLightfv(GL_LIGHT1, GL_SPECULAR, yellowLight);
    glLightfv(GL_LIGHT1, GL_AMBIENT, lampAmbient);

    // Attenuation for lampposts
    glLightf(GL_LIGHT1, GL_CONSTANT_ATTENUATION, 1.0f);
    glLightf(GL_LIGHT1, GL_LINEAR_ATTENUATION, 0.003f);
    glLightf(GL_LIGHT1, GL_QUADRATIC_ATTENUATION, 0.0003f);

    glEnable(GL_LIGHTING);

    // Draw moon and stars (disabling lighting temporarily for visual)
    glDisable(GL_LIGHTING);
    moonM();
    M_star();
    glEnable(GL_LIGHTING);

    cloud1M_night();
    cloud2M_night();
    planeM();
    M_car3_night();
    roadLight_nightM();
    car1_nightM();
    Mcar5_night();

    // Draw lamppost lights (disabling lighting temporarily for visual)
    glDisable(GL_LIGHTING);
    light_nightM();
    glEnable(GL_LIGHTING);
    trainM_night();
    M_bigCross_night();
    M_smallCross_night();
    M_star();
    M_car4_night();
    raillingM_night();

}

void keyboardM(unsigned char key, int x, int y)
{
    (void)x;
    (void)y;
    if (key == 'd' || key == 'D')
    {
        isDayM = true;
        glutPostRedisplay();
    }

    if(key == 'n' || key == 'N')
    {
        isDayM = false;
        glutPostRedisplay();
    }

    if(key == 27)
        exit(0);

}

void specialKeysM(int key, int x, int y)
{
    (void)x;
    (void)y;
    if (isDayM)  // Check if it's day
    {
        switch (key)
        {
        case GLUT_KEY_UP:
            car1MSpeed += 0.5f;
            break;

        case GLUT_KEY_DOWN:
            car1MSpeed -= 0.5f;
            if (car1MSpeed < 0) car1MSpeed = 0;
            break;

        case GLUT_KEY_RIGHT:
            ambulanceMSpeed += 0.5f;
            break;

        case GLUT_KEY_LEFT:
            ambulanceMSpeed -= 0.5f;
            break;
        }
    }
    else  // If it's night
    {
        switch (key)
        {
        case GLUT_KEY_UP:
            planeMSpeed += 0.6f;
            break;

        case GLUT_KEY_DOWN:
            planeMSpeed -= 0.6f;
            if (planeMSpeed < 0) planeMSpeed = 0;
            break;
        }
    }
}


void M_mouse(int button, int state, int x, int y)
{
    (void)x;
    (void)y;
    if (button == GLUT_LEFT_BUTTON && state == GLUT_DOWN)   // Pause/resume
    {
        car1MPaused = !car1MPaused;
        if (car1MPaused)
        {
            savedcar1MSpeed = car1MSpeed;
            car1MSpeed = 0;
        }
        else
        {
            car1MSpeed =  savedcar1MSpeed;

        }

    }


    if (button == GLUT_RIGHT_BUTTON && state == GLUT_DOWN)   // Pause/resume
    {
        trainM_nightPaused = !trainM_nightPaused;
        if (trainM_nightPaused)
        {
            savedTrainM_nightSpeed = trainM_nightSpeed;
            trainM_nightSpeed = 0;
        }
        else
        {
            trainM_nightSpeed =  savedTrainM_nightSpeed;

        }

    }
}

void displaySabbir() {
    glClear(GL_COLOR_BUFFER_BIT);

    // Background Sky
    if(isDayM) glClearColor(0.53f, 0.81f, 0.92f, 1.0f); // Sky Blue
    else glClearColor(0.05f, 0.05f, 0.2f, 1.0f);       // Midnight Blue

    // Draw Static Elements
    riverM();
    bridgeM();
    lineM();
    line2M();

    // Draw Environment
    if(isDayM) {
        sunM();
        cloud1M();
        cloud2M();
        cloud3M();
    } else {
        roadLightM();
    }

    // Draw Moving Elements
    boat1M();
    boat2M();
    boat3M();
    trainM();

    // Cars (choose day or night versions)
    if(isDayM) Mcar5();
    else Mcar5_night();

    car1M();
    truckM();
    ambulanceM();
    busM();

    glutSwapBuffers();
}
void Sabbir()
{

    if(isDayM) {
        dayM();
    } else {
        nightM();
    }
}

void init_S3() {
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluOrtho2D(0, 1000, 0, 700); // Matching your coordinate system
}





/// =========================================================$$$$$$$$$$$$$$$$$$$$$$$$===================================================================









/// ##############################################################  Display  ###############################################################
void display_S3()
{
 if(scenarioSabbir) Sabbir();

    glutSwapBuffers();
}


// ════════════════════════════════════════════════════════
// UNIFIED DISPLAY
// Each scene was authored for a different coordinate range,
// so we set the projection per-scene before drawing:
//   Scene 1 (Farhad) : 1200 x 600
//   Scene 2 (SAKIB)  : 1200 x 700
//   Scene 3 (Sabbir) : 1000 x 700
// We also clear the framebuffer here so individual scene
// functions don't have to (and so day-mode in scene 3 works).
// ════════════════════════════════════════════════════════
void setSceneProjection(int scene)
{
    // Make the GL viewport cover the whole window so the scene
    // stretches/contracts to fit the (possibly resized) window.
    glViewport(0, 0, glutGet(GLUT_WINDOW_WIDTH), glutGet(GLUT_WINDOW_HEIGHT));

    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    if (scene == 1)      gluOrtho2D(0.0, 1200.0, 0.0,  600.0);  // Farhad
    else if (scene == 2) gluOrtho2D(0.0, 1000.0, 0.0,  700.0);  // SAKIB  (authored 1000x700)
    else                 gluOrtho2D(0.0, 1000.0, 0.0,  700.0);  // Sabbir
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
}

// Reshape callback — fires when the user (or our setSceneWindowSize)
// changes the window size. Just keeps the viewport in sync.
void reshape_unified(int w, int h)
{
    glViewport(0, 0, w, h);
    setSceneProjection(currentScene);
}

// ════════════════════════════════════════════════════════
// Resize the window so it matches the scene's coordinate range.
// glutInitWindowSize() only works *before* glutCreateWindow(), so
// after the window exists we have to use glutReshapeWindow().
//   Scene 1 -> 1200 x 600
//   Scene 2 -> 1000 x 700
//   Scene 3 -> 1000 x 700
// ════════════════════════════════════════════════════════
void setSceneWindowSize(int scene)
{
    if (scene == 1)      glutReshapeWindow(1200, 600);
    else if (scene == 2) glutReshapeWindow(1000, 700);
    else                 glutReshapeWindow(1000, 700);
}

void display_unified()
{
    // Per-scene background colour (so the clear paints the right sky)
    if (currentScene == 1)
    {
        glClearColor(1.0f, 1.0f, 1.0f, 0.0f);                 // scene 1 default
    }
    else if (currentScene == 2)
    {
        if (isDay) glClearColor(0.53f, 0.81f, 0.92f, 1.0f);   // day  sky-blue
        else       glClearColor(0.05f, 0.05f, 0.20f, 1.0f);   // night midnight-blue
    }
    else // scene 3
    {
        if (isDayM) glClearColor(0.53f, 0.81f, 0.92f, 1.0f);
        else        glClearColor(0.05f, 0.05f, 0.20f, 1.0f);
    }

    glClear(GL_COLOR_BUFFER_BIT);
    setSceneProjection(currentScene);

    if      (currentScene == 1) drawScenery1();
    else if (currentScene == 2) display_S2();
    else if (currentScene == 3) display_S3();
}

// ════════════════════════════════════════════════════════
// UNIFIED KEYBOARD
// ════════════════════════════════════════════════════════
void keyboard_unified(unsigned char key, int x, int y)
{
    (void)x;
    (void)y;
    // Scene switching — resize the window to match the scene's
    // coordinate range, print that scene's commands, and redraw.
    if (key == '1') { currentScene = 1; setSceneWindowSize(1); printCurrentSceneCommands(); glutPostRedisplay(); return; }
    if (key == '2') { currentScene = 2; setSceneWindowSize(2); printCurrentSceneCommands(); glutPostRedisplay(); return; }
    if (key == '3') { currentScene = 3; setSceneWindowSize(3); printCurrentSceneCommands(); glutPostRedisplay(); return; }
    if (key == '\t') {  // TAB cycles through scenes
        currentScene = (currentScene % 3) + 1;
        setSceneWindowSize(currentScene);
        printCurrentSceneCommands();
        glutPostRedisplay();
        return;
    }
    if (key == 27) exit(0);   // ESC exits

    if      (currentScene == 1) keyboard_S1(key, x, y);
    else if (currentScene == 2) selectKeyboard(key, x, y);
    else if (currentScene == 3) keyboardM(key, x, y);
}

// ════════════════════════════════════════════════════════
// UNIFIED SPECIAL KEYS
// ════════════════════════════════════════════════════════
void specialKeys_unified(int key, int x, int y)
{
    (void)x;
    (void)y;
    if      (currentScene == 1) specialKeyboard_S1(key, x, y);
    else if (currentScene == 2) selectSpecialKeys(key, x, y);
    else if (currentScene == 3) specialKeysM(key, x, y);
}

// ════════════════════════════════════════════════════════
// UNIFIED MOUSE
// ════════════════════════════════════════════════════════
void mouse_unified(int button, int state, int x, int y)
{
    (void)x;
    (void)y;
    if      (currentScene == 1) mouse_S1(button, state, x, y);
    else if (currentScene == 2) selectMouse(button, state, x, y);
    else if (currentScene == 3) M_mouse(button, state, x, y);
}

// ════════════════════════════════════════════════════════
// MAIN
// ════════════════════════════════════════════════════════
int main(int argc, char **argv)
{
    // Print keyboard commands for EVERY scenario at startup
    printKeyboardCommands();      // Scene 1 (Farhad)
    printKeyboardCommands_S2();   // Scene 2 (SAKIB)
    printKeyboardCommands_S3();   // Scene 3 (Sabbir)

    // Scene-switching menu
    cout << "\n=== SCENE SWITCHING ===" << endl;
    cout << "Press 1 : Scene 1 - Farhad (School & College)" << endl;
    cout << "Press 2 : Scene 2 - SAKIB  (Main City)"        << endl;
    cout << "Press 3 : Scene 3 - Sabbir (Bridge & River)"   << endl;
    cout << "Press TAB: Cycle through scenes"                << endl;
    cout << "Press ESC: Exit"                                << endl;

    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB | GLUT_MULTISAMPLE);
    // Initial window size matches the starting scene's coordinate range.
    // Switching scenes later calls glutReshapeWindow() to resize on the fly.
    if      (currentScene == 1) glutInitWindowSize(1200, 600);
    else if (currentScene == 2) glutInitWindowSize(1000, 700);
    else                        glutInitWindowSize(1000, 700);
    glutInitWindowPosition(100, 50);
    glutCreateWindow("Going Through Places - A Journey By Car");

    // Graphics & Smoothing
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glEnable(GL_LINE_SMOOTH);
    glEnable(GL_POLYGON_SMOOTH);
    glHint(GL_LINE_SMOOTH_HINT, GL_NICEST);
    glShadeModel(GL_SMOOTH);

    // Lighting
    glEnable(GL_LIGHTING);
    glEnable(GL_LIGHT0);
    glEnable(GL_LIGHT1);
    glEnable(GL_LIGHT2);
    glEnable(GL_LIGHT3);
    glEnable(GL_COLOR_MATERIAL);

    GLfloat sunColor[]    = { 1.0f, 0.95f, 0.8f, 1.0f };
    GLfloat ambientColor[]= { 0.3f,  0.3f, 0.3f, 1.0f };
    glLightfv(GL_LIGHT0, GL_DIFFUSE,  sunColor);
    glLightfv(GL_LIGHT0, GL_SPECULAR, sunColor);
    glLightfv(GL_LIGHT0, GL_AMBIENT,  ambientColor);

    // Projection is now set per-scene inside display_unified() via
    // setSceneProjection(), so each scene renders in the coordinate
    // system it was authored for. Initialise to scene 1's range.
    glClearColor(1, 1, 1, 0);
    setSceneProjection(currentScene);

    // Scene 1 init (sets blending / clear color etc.)
    myInit();

    // Callbacks
    glutDisplayFunc(display_unified);
    glutReshapeFunc(reshape_unified);
    glutKeyboardFunc(keyboard_unified);
    glutSpecialFunc(specialKeys_unified);
    glutMouseFunc(mouse_unified);

    // ─── Scene 1 Timers ───
    glutTimerFunc(16,  timer, 0);
    glutTimerFunc(16,  update, 0);
    glutTimerFunc(20,  updatePlane_S, 0);

    // ─── Scene 2 Timers ───
    glutTimerFunc(16, V_updateCloud1, 0);
    glutTimerFunc(16, V_updateCloud2, 0);
    glutTimerFunc(16, V_updateCloud3, 0);
    glutTimerFunc(16, V_updateCloud4, 0);
    glutTimerFunc(2,  updateSun, 0);
    glutTimerFunc(16, updateMoon, 0);
    glutTimerFunc(16, updateTrain, 0);
    glutTimerFunc(2,  V_updateBus, 0);
    glutTimerFunc(2,  updateCar, 0);
    glutTimerFunc(16, V_updateCargo, 0);

    // ─── Scene 3 Timers ───
    glutTimerFunc(16, updateBoat1M, 0);
    glutTimerFunc(10, updateBoat2M, 0);
    glutTimerFunc(16, updateCar1M, 0);
    glutTimerFunc(16, updateSunM, 0);
    glutTimerFunc(8,  updateTruckM, 0);
    glutTimerFunc(10, updateTrainM, 0);
    glutTimerFunc(10, updateAmbulanceM, 0);
    glutTimerFunc(16, updateCloud1M, 0);
    glutTimerFunc(16, updateCloud2M, 0);
    glutTimerFunc(16, updateCloud3M, 0);
    glutTimerFunc(19, updateBoat3M, 0);
    glutTimerFunc(16, updatePlaneM, 0);
    glutTimerFunc(10, updateBusM, 0);
    glutTimerFunc(10, updateMcar5, 0);
    glutTimerFunc(10, updateMcar5_night, 0);
    glutTimerFunc(16, updateBoat1_nightM, 0);
    glutTimerFunc(10, updateBoat2_nightM, 0);
    glutTimerFunc(16, updateCar1_nightM, 0);
    glutTimerFunc(16, updateMoonM, 0);
    glutTimerFunc(5,  updateTrainM_night, 0);
    glutTimerFunc(20, M_updateCar3_night, 0);
    glutTimerFunc(16, M_updateCar4_night, 0);
    glutTimerFunc(16, updateCloud1M_night, 0);
    glutTimerFunc(18, updateCloud2M_night, 0);

    glutMainLoop();
    return 0;
}
