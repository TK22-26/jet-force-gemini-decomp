#ifndef _OVERLAYS_PROJECTILE_H
#define _OVERLAYS_PROJECTILE_H

// Convert a velocity or impact normal to projectile angles. Pass stable components
// because the horizontal coordinates are read again when calculating pitch.
#define PROJECTILE_ANGLES(yaw, pitch, x, y, z, yawOffset)                    \
    do {                                                                    \
        (yaw) = Arctanf((x), (z)) + (yawOffset);                            \
        (pitch) = Arctanf((y), rl_sqrtf(((x) * (x)) + ((z) * (z))));         \
    } while (0)

#endif
