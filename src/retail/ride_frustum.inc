// The left and the right side of the view, to leave out what is not in the picture. JET and HIGHWAY have it from one
// source: jet/jet_collide.c and highway/highway_collide.c. The module sets RIDE_PROJECTION, the distance of the screen.
// The normals stand before the coordinates in the products: with -fforce-mem (JET) GCC keeps this order, without it
// (HIGHWAY) it turns them round.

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

// JET uses only this one of the queries, HIGHWAY also RideSVectorInsidePlanes and RideSphereInsidePlanes.
s32 RideVectorInsidePlanes(VECTOR* point) {
    s32 x;
    s32 y;
    s32 z;
    s32 hsLeft;
    s32 hsRight;
    s32 rightOk;
    s32 leftOk;

    x = point->vx >> 2;
    y = point->vy >> 2;
    z = point->vz >> 2;
    hsLeft = g_RideLeftPlaneNormal.vx * x + g_RideLeftPlaneNormal.vy * y + g_RideLeftPlaneNormal.vz * z +
             g_RideLeftPlaneDistance;
    hsRight = g_RideRightPlaneNormal.vx * x + g_RideRightPlaneNormal.vy * y + g_RideRightPlaneNormal.vz * z +
              g_RideRightPlaneDistance;
    leftOk = 0;
    rightOk = 0;
    if (hsLeft > 0 && g_RideLeftPlaneInsideRef > 0) {
        leftOk = 1;
    }
    if (hsLeft < 0 && g_RideLeftPlaneInsideRef < 0) {
        leftOk = 1;
    }
    if (hsRight > 0 && g_RideRightPlaneInsideRef > 0) {
        rightOk = 1;
    }
    if (hsRight < 0 && g_RideRightPlaneInsideRef < 0) {
        rightOk = 1;
    }
    return leftOk & rightOk;
}

s32 RideSVectorInsidePlanes(SVECTOR* point) {
    s32 x;
    s32 y;
    s32 z;
    s32 hsLeft;
    s32 hsRight;
    s32 rightOk;
    s32 leftOk;

    x = point->vx >> 2;
    y = point->vy >> 2;
    z = point->vz >> 2;
    hsLeft = g_RideLeftPlaneNormal.vx * x + g_RideLeftPlaneNormal.vy * y + g_RideLeftPlaneNormal.vz * z +
             g_RideLeftPlaneDistance;
    hsRight = g_RideRightPlaneNormal.vx * x + g_RideRightPlaneNormal.vy * y + g_RideRightPlaneNormal.vz * z +
              g_RideRightPlaneDistance;
    leftOk = 0;
    rightOk = 0;
    if (hsLeft > 0 && g_RideLeftPlaneInsideRef > 0) {
        leftOk = 1;
    }
    if (hsLeft < 0 && g_RideLeftPlaneInsideRef < 0) {
        leftOk = 1;
    }
    if (hsRight > 0 && g_RideRightPlaneInsideRef > 0) {
        rightOk = 1;
    }
    if (hsRight < 0 && g_RideRightPlaneInsideRef < 0) {
        rightOk = 1;
    }
    return leftOk & rightOk;
}

s32 RideLeftPlaneHalfSpace(s32 x, s32 y, s32 z) {
    return g_RideLeftPlaneNormal.vx * (x >> 2) + g_RideLeftPlaneNormal.vy * (y >> 2) +
           g_RideLeftPlaneNormal.vz * (z >> 2) + g_RideLeftPlaneDistance;
}

s32 RideRightPlaneHalfSpace(s32 x, s32 y, s32 z) {
    return g_RideRightPlaneNormal.vx * (x >> 2) + g_RideRightPlaneNormal.vy * (y >> 2) +
           g_RideRightPlaneNormal.vz * (z >> 2) + g_RideRightPlaneDistance;
}

s32 RideSphereInsidePlanes(VECTOR* center, s16 radius) {
    s32 leftOk;
    s32 hsLeft;
    s32 rightOk;
    s32 hsRight;
    s32 planeDistance;
    s32 len;

    leftOk = 0;
    rightOk = 0;
    hsLeft = g_RideLeftPlaneNormal.vx * (center->vx >> 2) + g_RideLeftPlaneNormal.vy * (center->vy >> 2) +
             g_RideLeftPlaneNormal.vz * (center->vz >> 2) + g_RideLeftPlaneDistance;
    if (g_RideLeftPlaneInsideRef > 0 && hsLeft >= 0) {
        leftOk = 1;
    }
    if (g_RideLeftPlaneInsideRef < 0 && hsLeft <= 0) {
        leftOk = 1;
    }
    if (!leftOk) {
        len = g_RideLeftNormalLength;
        planeDistance = ((hsLeft < 0) ? -hsLeft : hsLeft) / len;
        if (planeDistance < radius) {
            leftOk = 1;
        }
    }
    hsRight = g_RideRightPlaneNormal.vx * (center->vx >> 2) + g_RideRightPlaneNormal.vy * (center->vy >> 2) +
              g_RideRightPlaneNormal.vz * (center->vz >> 2) + g_RideRightPlaneDistance;
    if (g_RideRightPlaneInsideRef > 0 && hsRight >= 0) {
        rightOk = 1;
    }
    if (g_RideRightPlaneInsideRef < 0 && hsRight <= 0) {
        rightOk = 1;
    }
    if (!rightOk) {
        len = g_RideRightNormalLength;
        planeDistance = ((hsRight < 0) ? -hsRight : hsRight) / len;
        if (planeDistance < radius) {
            rightOk = 1;
        }
    }
    return leftOk & rightOk;
}

s32 RideSphereInsideLeftPlane(s32 x, s32 y, s32 z, s16 radius) {
    s32 hs;
    s32 ok;
    s32 len;

    ok = 0;
    hs = g_RideLeftPlaneNormal.vx * (x >> 2) + g_RideLeftPlaneNormal.vy * (y >> 2) +
         g_RideLeftPlaneNormal.vz * (z >> 2) + g_RideLeftPlaneDistance;
    if (g_RideLeftPlaneInsideRef > 0 && hs >= 0) {
        ok = 1;
    }
    if (g_RideLeftPlaneInsideRef < 0 && hs <= 0) {
        ok = 1;
    }
    if (ok == 0) {
        len = g_RideLeftNormalLength;
        if (hs < 0) {
            hs = -hs;
        }
        if (hs / len < radius) {
            ok = 1;
        }
    }
    return ok;
}

s32 RideSphereInsideRightPlane(s32 x, s32 y, s32 z, s16 radius) {
    s32 hs;
    s32 ok;
    s32 len;

    ok = 0;
    hs = g_RideRightPlaneNormal.vx * (x >> 2) + g_RideRightPlaneNormal.vy * (y >> 2) +
         g_RideRightPlaneNormal.vz * (z >> 2) + g_RideRightPlaneDistance;
    if (g_RideRightPlaneInsideRef > 0 && hs >= 0) {
        ok = 1;
    }
    if (g_RideRightPlaneInsideRef < 0 && hs <= 0) {
        ok = 1;
    }
    if (ok == 0) {
        len = g_RideRightNormalLength;
        if (hs < 0) {
            hs = -hs;
        }
        if (hs / len < radius) {
            ok = 1;
        }
    }
    return ok;
}
