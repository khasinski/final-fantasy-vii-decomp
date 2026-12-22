//! PSYQ=3.3 CC1=2.7.2 COMM=true
typedef struct {
    short x, y, z;
} TrailPoint;

typedef struct {
    int x, y, z;
    int pad[32];
    TrailPoint* points[5];
} SubTrail;

// Rotate the last point to the front, converting 12-bit fixed-point coordinates.
void SubPushTrail(SubTrail* trail) {
    TrailPoint* last;
    int x, y, z;

    x = trail->x;
    last = trail->points[4];
    y = trail->y;
    last->x = x >> 12;
    z = trail->z;
    last->y = y >> 12;
    last->z = z >> 12;

    trail->points[4] = trail->points[3];
    trail->points[3] = trail->points[2];
    trail->points[2] = trail->points[1];
    trail->points[1] = trail->points[0];
    trail->points[0] = last;
}
