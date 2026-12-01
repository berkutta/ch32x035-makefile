#include <math.h>

#include "graphic.h"
#include "oled.h"
#include "wirecube.h"

#define WIRECUBE_LINE_COUNT        12
#define WIRECUBE_HALF_SIZE         50
#define WIRECUBE_Z_OFFSET          500
#define WIRECUBE_PROJECTION_SCALE  256
#define WIRECUBE_NEAR_CLIP         (-5)
#define WIRECUBE_ANGLE_STEP_DEG    5
#define WIRECUBE_ANGLE_MODULO      360

typedef struct Point3d
{
    int x;
    int y;
    int z;
} Point3d_t;

typedef struct Point2d
{
    int x;
    int y;
} Point2d_t;

typedef struct Line3d
{
    Point3d_t p0;
    Point3d_t p1;
} Line3d_t;

typedef struct Line2d
{
    Point2d_t p0;
    Point2d_t p1;
} Line2d_t;

/* Rotation matrix columns from wirecube_SetVars() in the original code. */
static float matrix_xx;
static float matrix_xy;
static float matrix_xz;
static float matrix_yx;
static float matrix_yy;
static float matrix_yz;
static float matrix_zx;
static float matrix_zy;
static float matrix_zz;

static float degrees_to_radians;
static int x_angle;
static int y_angle;
static int x_offset;
static int y_offset;
static int z_offset;
static int lines_to_render;

static Line3d_t lines[WIRECUBE_LINE_COUNT];
static Line2d_t render[WIRECUBE_LINE_COUNT];

static void set_line(int index,
                     int x0,
                     int y0,
                     int z0,
                     int x1,
                     int y1,
                     int z1)
{
    lines[index].p0.x = x0;
    lines[index].p0.y = y0;
    lines[index].p0.z = z0;
    lines[index].p1.x = x1;
    lines[index].p1.y = y1;
    lines[index].p1.z = z1;
}

void wirecube_init(void)
{
    degrees_to_radians = 180.0f / 3.14159259f;

    /*
     * The original code projected around (63, 63) and then shifted lines up
     * by 30 pixels when drawing, putting the cube center at (63, 33).  Apply
     * the same centers directly during projection.
     */
    x_offset = ((int)OLED_WIDTH / 2) - 1;
    y_offset = ((int)OLED_HEIGHT / 2) + 1;
    z_offset = WIRECUBE_Z_OFFSET;

    x_angle = 0;
    y_angle = 0;

    /* Front face. */
    set_line(0, -WIRECUBE_HALF_SIZE, -WIRECUBE_HALF_SIZE, WIRECUBE_HALF_SIZE,
             WIRECUBE_HALF_SIZE, -WIRECUBE_HALF_SIZE, WIRECUBE_HALF_SIZE);
    set_line(1, WIRECUBE_HALF_SIZE, -WIRECUBE_HALF_SIZE, WIRECUBE_HALF_SIZE,
             WIRECUBE_HALF_SIZE, WIRECUBE_HALF_SIZE, WIRECUBE_HALF_SIZE);
    set_line(2, WIRECUBE_HALF_SIZE, WIRECUBE_HALF_SIZE, WIRECUBE_HALF_SIZE,
             -WIRECUBE_HALF_SIZE, WIRECUBE_HALF_SIZE, WIRECUBE_HALF_SIZE);
    set_line(3, -WIRECUBE_HALF_SIZE, WIRECUBE_HALF_SIZE, WIRECUBE_HALF_SIZE,
             -WIRECUBE_HALF_SIZE, -WIRECUBE_HALF_SIZE, WIRECUBE_HALF_SIZE);

    /* Back face. */
    set_line(4, -WIRECUBE_HALF_SIZE, -WIRECUBE_HALF_SIZE, -WIRECUBE_HALF_SIZE,
             WIRECUBE_HALF_SIZE, -WIRECUBE_HALF_SIZE, -WIRECUBE_HALF_SIZE);
    set_line(5, WIRECUBE_HALF_SIZE, -WIRECUBE_HALF_SIZE, -WIRECUBE_HALF_SIZE,
             WIRECUBE_HALF_SIZE, WIRECUBE_HALF_SIZE, -WIRECUBE_HALF_SIZE);
    set_line(6, WIRECUBE_HALF_SIZE, WIRECUBE_HALF_SIZE, -WIRECUBE_HALF_SIZE,
             -WIRECUBE_HALF_SIZE, WIRECUBE_HALF_SIZE, -WIRECUBE_HALF_SIZE);
    set_line(7, -WIRECUBE_HALF_SIZE, WIRECUBE_HALF_SIZE, -WIRECUBE_HALF_SIZE,
             -WIRECUBE_HALF_SIZE, -WIRECUBE_HALF_SIZE, -WIRECUBE_HALF_SIZE);

    /* Edge lines. */
    set_line(8, -WIRECUBE_HALF_SIZE, -WIRECUBE_HALF_SIZE, WIRECUBE_HALF_SIZE,
             -WIRECUBE_HALF_SIZE, -WIRECUBE_HALF_SIZE, -WIRECUBE_HALF_SIZE);
    set_line(9, WIRECUBE_HALF_SIZE, -WIRECUBE_HALF_SIZE, WIRECUBE_HALF_SIZE,
             WIRECUBE_HALF_SIZE, -WIRECUBE_HALF_SIZE, -WIRECUBE_HALF_SIZE);
    set_line(10, -WIRECUBE_HALF_SIZE, WIRECUBE_HALF_SIZE, WIRECUBE_HALF_SIZE,
             -WIRECUBE_HALF_SIZE, WIRECUBE_HALF_SIZE, -WIRECUBE_HALF_SIZE);
    set_line(11, WIRECUBE_HALF_SIZE, WIRECUBE_HALF_SIZE, WIRECUBE_HALF_SIZE,
             WIRECUBE_HALF_SIZE, WIRECUBE_HALF_SIZE, -WIRECUBE_HALF_SIZE);

    lines_to_render = WIRECUBE_LINE_COUNT;
}

/*
 * Sets the global rotation matrix for the current angles.  Any points sent
 * through process_line() are transformed with these figures.
 */
static void set_rotation_vars(void)
{
    float x_angle_radians = (float)x_angle / degrees_to_radians;
    float y_angle_radians = (float)y_angle / degrees_to_radians;
    float sin_x = sinf(x_angle_radians);
    float sin_y = sinf(y_angle_radians);
    float cos_x = cosf(x_angle_radians);
    float cos_y = cosf(y_angle_radians);

    matrix_xx = cos_y;
    matrix_xy = 0.0f;
    matrix_xz = -sin_y;

    matrix_yx = sin_y * sin_x;
    matrix_yy = cos_x;
    matrix_yz = cos_y * sin_x;

    matrix_zx = sin_y * cos_x;
    matrix_zy = -sin_x;
    matrix_zz = cos_y * cos_x;
}

/* Projects one 3d line segment to 2d screen coordinates. */
static void process_line(Line2d_t *result, const Line3d_t *line)
{
    const int x1 = line->p0.x;
    const int y1 = line->p0.y;
    const int z1 = line->p0.z;
    const int x2 = line->p1.x;
    const int y2 = line->p1.y;
    const int z2 = line->p1.z;

    const int xv1 = (int)(((float)x1 * matrix_xx) +
                          ((float)y1 * matrix_xy) +
                          ((float)z1 * matrix_xz));
    const int yv1 = (int)(((float)x1 * matrix_yx) +
                          ((float)y1 * matrix_yy) +
                          ((float)z1 * matrix_yz));
    const int zv1 = (int)(((float)x1 * matrix_zx) +
                          ((float)y1 * matrix_zy) +
                          ((float)z1 * matrix_zz));
    /* Floating point, as in the original: integer division here would
     * truncate the projection to the screen center. */
    const float zvt1 = (float)zv1 - (float)z_offset;

    const int xv2 = (int)(((float)x2 * matrix_xx) +
                          ((float)y2 * matrix_xy) +
                          ((float)z2 * matrix_xz));
    const int yv2 = (int)(((float)x2 * matrix_yx) +
                          ((float)y2 * matrix_yy) +
                          ((float)z2 * matrix_yz));
    const int zv2 = (int)(((float)x2 * matrix_zx) +
                          ((float)y2 * matrix_zy) +
                          ((float)z2 * matrix_zz));
    const float zvt2 = (float)zv2 - (float)z_offset;

    int rx1;
    int ry1;
    int rx2;
    int ry2;

    if ((zvt1 >= WIRECUBE_NEAR_CLIP) || (zvt2 >= WIRECUBE_NEAR_CLIP))
    {
        /* A point is behind the viewer or too close; skip the whole line. */
        return;
    }

    rx1 = (WIRECUBE_PROJECTION_SCALE * (xv1 / zvt1)) + x_offset;
    ry1 = (WIRECUBE_PROJECTION_SCALE * (yv1 / zvt1)) + y_offset;
    rx2 = (WIRECUBE_PROJECTION_SCALE * (xv2 / zvt2)) + x_offset;
    ry2 = (WIRECUBE_PROJECTION_SCALE * (yv2 / zvt2)) + y_offset;

    result->p0.x = rx1;
    result->p0.y = ry1;
    result->p1.x = rx2;
    result->p1.y = ry2;
}

void wirecube_render(void)
{
    int index;

    x_angle += WIRECUBE_ANGLE_STEP_DEG;
    y_angle += WIRECUBE_ANGLE_STEP_DEG;

    x_angle %= WIRECUBE_ANGLE_MODULO;
    y_angle %= WIRECUBE_ANGLE_MODULO; /* Prevents overflow. */

    set_rotation_vars();

    for (index = 0; index < lines_to_render; index++)
    {
        process_line(&render[index], &lines[index]);
    }

    for (index = 0; index < lines_to_render; index++)
    {
        graphic_line(render[index].p0.x,
                     render[index].p0.y,
                     render[index].p1.x,
                     render[index].p1.y);
    }
}
