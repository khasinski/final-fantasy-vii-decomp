// The left and the right side of the view, to leave out what is not in the picture.
// Included by jet/jet_collide.c and highway/highway_collide.c, see ride.h. JET calls only RideVectorInsidePlanes,
// HIGHWAY also RideSVectorInsidePlanes and RideSphereInsidePlanes; nothing calls the functions for a single plane.
// The normals stand before the coordinates in the products: with -fforce-mem (JET) GCC keeps this order, without it
// (HIGHWAY) it turns them round.

VECTOR g_RideLeftPlaneNormal;
VECTOR g_RideRightPlaneNormal;
s32 g_RideLeftPlaneInsideRef;
s32 g_RideRightPlaneInsideRef;
s32 g_RideLeftPlaneDistance;
s32 g_RideRightPlaneDistance;
s32 g_RideLeftNormalLength;
s32 g_RideRightNormalLength;

// The four view frustum corner rays at the projection distance, screen order.
const VECTOR g_RideFrustumBottomLeft = {-160, 120, RIDE_PROJECTION, 0};
const VECTOR g_RideFrustumBottomRight = {160, 120, RIDE_PROJECTION, 0};
const VECTOR g_RideFrustumTopLeft = {-160, -120, RIDE_PROJECTION, 0};
const VECTOR g_RideFrustumTopRight = {160, -120, RIDE_PROJECTION, 0};

// Build the left and right frustum planes from the four corner rays.
void RideFrustumInit(void) {
    VECTOR tl;
    VECTOR bl;
    VECTOR tr;
    VECTOR br;
    VECTOR blCorner;
    VECTOR brCorner;
    VECTOR tlCorner;
    VECTOR trCorner;

    blCorner = g_RideFrustumBottomLeft;
    brCorner = g_RideFrustumBottomRight;
    tlCorner = g_RideFrustumTopLeft;
    trCorner = g_RideFrustumTopRight;
    tl.vx = tlCorner.vx >> 2;
    tl.vy = tlCorner.vy >> 2;
    tl.vz = tlCorner.vz >> 2;
    bl.vx = blCorner.vx >> 2;
    bl.vy = blCorner.vy >> 2;
    bl.vz = blCorner.vz >> 2;
    tr.vx = trCorner.vx >> 2;
    tr.vy = trCorner.vy >> 2;
    tr.vz = trCorner.vz >> 2;
    br.vx = brCorner.vx >> 2;
    br.vy = brCorner.vy >> 2;
    br.vz = brCorner.vz >> 2;
    OuterProduct0(&tl, &bl, &g_RideLeftPlaneNormal);
    OuterProduct0(&tr, &br, &g_RideRightPlaneNormal);
    g_RideLeftPlaneDistance =
        -(g_RideLeftPlaneNormal.vx * (tlCorner.vx >> 2)) - g_RideLeftPlaneNormal.vy * (tlCorner.vy >> 2) -
        g_RideLeftPlaneNormal.vz * (tlCorner.vz >> 2);
    g_RideRightPlaneDistance =
        -(g_RideRightPlaneNormal.vx * (trCorner.vx >> 2)) - g_RideRightPlaneNormal.vy * (trCorner.vy >> 2) -
        g_RideRightPlaneNormal.vz * (trCorner.vz >> 2);
    g_RideLeftPlaneInsideRef =
        g_RideLeftPlaneNormal.vx * (trCorner.vx >> 2) + g_RideLeftPlaneNormal.vy * (trCorner.vy >> 2) +
        g_RideLeftPlaneNormal.vz * (trCorner.vz >> 2) + g_RideLeftPlaneDistance;
    g_RideRightPlaneInsideRef =
        g_RideRightPlaneNormal.vx * (tlCorner.vx >> 2) + g_RideRightPlaneNormal.vy * (tlCorner.vy >> 2) +
        g_RideRightPlaneNormal.vz * (tlCorner.vz >> 2) + g_RideRightPlaneDistance;
    g_RideLeftNormalLength = SquareRoot0(
        g_RideLeftPlaneNormal.vx * g_RideLeftPlaneNormal.vx +
        g_RideLeftPlaneNormal.vy * g_RideLeftPlaneNormal.vy +
        g_RideLeftPlaneNormal.vz * g_RideLeftPlaneNormal.vz);
    g_RideRightNormalLength = SquareRoot0(
        g_RideRightPlaneNormal.vx * g_RideRightPlaneNormal.vx +
        g_RideRightPlaneNormal.vy * g_RideRightPlaneNormal.vy +
        g_RideRightPlaneNormal.vz * g_RideRightPlaneNormal.vz);
}

s32 RideVectorInsidePlanes(VECTOR* point) {
    s32 x;
    s32 y;
    s32 z;
    s32 sideLeft;
    s32 sideRight;
    s32 rightOk;
    s32 leftOk;

    x = point->vx >> 2;
    y = point->vy >> 2;
    z = point->vz >> 2;
    sideLeft = g_RideLeftPlaneNormal.vx * x + g_RideLeftPlaneNormal.vy * y + g_RideLeftPlaneNormal.vz * z +
             g_RideLeftPlaneDistance;
    sideRight = g_RideRightPlaneNormal.vx * x + g_RideRightPlaneNormal.vy * y + g_RideRightPlaneNormal.vz * z +
              g_RideRightPlaneDistance;
    leftOk = 0;
    rightOk = 0;
    if (sideLeft > 0 && g_RideLeftPlaneInsideRef > 0) {
        leftOk = 1;
    }
    if (sideLeft < 0 && g_RideLeftPlaneInsideRef < 0) {
        leftOk = 1;
    }
    if (sideRight > 0 && g_RideRightPlaneInsideRef > 0) {
        rightOk = 1;
    }
    if (sideRight < 0 && g_RideRightPlaneInsideRef < 0) {
        rightOk = 1;
    }
    return leftOk & rightOk;
}

s32 RideSVectorInsidePlanes(SVECTOR* point) {
    s32 x;
    s32 y;
    s32 z;
    s32 sideLeft;
    s32 sideRight;
    s32 rightOk;
    s32 leftOk;

    x = point->vx >> 2;
    y = point->vy >> 2;
    z = point->vz >> 2;
    sideLeft = g_RideLeftPlaneNormal.vx * x + g_RideLeftPlaneNormal.vy * y + g_RideLeftPlaneNormal.vz * z +
             g_RideLeftPlaneDistance;
    sideRight = g_RideRightPlaneNormal.vx * x + g_RideRightPlaneNormal.vy * y + g_RideRightPlaneNormal.vz * z +
              g_RideRightPlaneDistance;
    leftOk = 0;
    rightOk = 0;
    if (sideLeft > 0 && g_RideLeftPlaneInsideRef > 0) {
        leftOk = 1;
    }
    if (sideLeft < 0 && g_RideLeftPlaneInsideRef < 0) {
        leftOk = 1;
    }
    if (sideRight > 0 && g_RideRightPlaneInsideRef > 0) {
        rightOk = 1;
    }
    if (sideRight < 0 && g_RideRightPlaneInsideRef < 0) {
        rightOk = 1;
    }
    return leftOk & rightOk;
}

// Which side of the plane a point is on: the sign is compared with that of the InsideRef.
s32 RideLeftPlaneSide(s32 x, s32 y, s32 z) {
    return g_RideLeftPlaneNormal.vx * (x >> 2) + g_RideLeftPlaneNormal.vy * (y >> 2) +
           g_RideLeftPlaneNormal.vz * (z >> 2) + g_RideLeftPlaneDistance;
}

s32 RideRightPlaneSide(s32 x, s32 y, s32 z) {
    return g_RideRightPlaneNormal.vx * (x >> 2) + g_RideRightPlaneNormal.vy * (y >> 2) +
           g_RideRightPlaneNormal.vz * (z >> 2) + g_RideRightPlaneDistance;
}

s32 RideSphereInsidePlanes(VECTOR* center, s16 radius) {
    s32 leftOk;
    s32 sideLeft;
    s32 rightOk;
    s32 sideRight;
    s32 planeDistance;
    s32 len;

    leftOk = 0;
    rightOk = 0;
    sideLeft = g_RideLeftPlaneNormal.vx * (center->vx >> 2) + g_RideLeftPlaneNormal.vy * (center->vy >> 2) +
             g_RideLeftPlaneNormal.vz * (center->vz >> 2) + g_RideLeftPlaneDistance;
    if (g_RideLeftPlaneInsideRef > 0 && sideLeft >= 0) {
        leftOk = 1;
    }
    if (g_RideLeftPlaneInsideRef < 0 && sideLeft <= 0) {
        leftOk = 1;
    }
    if (!leftOk) {
        len = g_RideLeftNormalLength;
        planeDistance = ((sideLeft < 0) ? -sideLeft : sideLeft) / len;
        if (planeDistance < radius) {
            leftOk = 1;
        }
    }
    sideRight = g_RideRightPlaneNormal.vx * (center->vx >> 2) + g_RideRightPlaneNormal.vy * (center->vy >> 2) +
              g_RideRightPlaneNormal.vz * (center->vz >> 2) + g_RideRightPlaneDistance;
    if (g_RideRightPlaneInsideRef > 0 && sideRight >= 0) {
        rightOk = 1;
    }
    if (g_RideRightPlaneInsideRef < 0 && sideRight <= 0) {
        rightOk = 1;
    }
    if (!rightOk) {
        len = g_RideRightNormalLength;
        planeDistance = ((sideRight < 0) ? -sideRight : sideRight) / len;
        if (planeDistance < radius) {
            rightOk = 1;
        }
    }
    return leftOk & rightOk;
}

s32 RideSphereInsideLeftPlane(s32 x, s32 y, s32 z, s16 radius) {
    s32 side;
    s32 ok;
    s32 len;

    ok = 0;
    side = g_RideLeftPlaneNormal.vx * (x >> 2) + g_RideLeftPlaneNormal.vy * (y >> 2) +
         g_RideLeftPlaneNormal.vz * (z >> 2) + g_RideLeftPlaneDistance;
    if (g_RideLeftPlaneInsideRef > 0 && side >= 0) {
        ok = 1;
    }
    if (g_RideLeftPlaneInsideRef < 0 && side <= 0) {
        ok = 1;
    }
    if (ok == 0) {
        len = g_RideLeftNormalLength;
        if (side < 0) {
            side = -side;
        }
        if (side / len < radius) {
            ok = 1;
        }
    }
    return ok;
}

s32 RideSphereInsideRightPlane(s32 x, s32 y, s32 z, s16 radius) {
    s32 side;
    s32 ok;
    s32 len;

    ok = 0;
    side = g_RideRightPlaneNormal.vx * (x >> 2) + g_RideRightPlaneNormal.vy * (y >> 2) +
         g_RideRightPlaneNormal.vz * (z >> 2) + g_RideRightPlaneDistance;
    if (g_RideRightPlaneInsideRef > 0 && side >= 0) {
        ok = 1;
    }
    if (g_RideRightPlaneInsideRef < 0 && side <= 0) {
        ok = 1;
    }
    if (ok == 0) {
        len = g_RideRightNormalLength;
        if (side < 0) {
            side = -side;
        }
        if (side / len < radius) {
            ok = 1;
        }
    }
    return ok;
}
