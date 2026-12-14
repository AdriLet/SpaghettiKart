#include <libultraship.h>
#include <macros.h>
#include <defines.h>
#include <common_structs.h>
#include "main.h"
#include "rumble.h"

#define RUMBLE_PORTS 4

// Effect bits that have no name in defines.h yet.
#define RUMBLE_MIDAIR_EFFECT 0x8 // kart is in the air

// Landing after at least ~1 s in the air (same threshold as the landing sound).
#define RUMBLE_LANDING_MIN_AIR_FRAMES 27
#define RUMBLE_LANDING_MAX_AIR_FRAMES 50

static u8 sRumbleMotorOn[RUMBLE_PORTS];
static u8 sRumbleLevel[RUMBLE_PORTS];
static u8 sRumblePhase[RUMBLE_PORTS];
static s16 sRumbleTimer[RUMBLE_PORTS];
static u8 sRumbleWasEnabled = false;

static s32 rumble_enabled(void) {
    return CVarGetInteger(RUMBLE_CVAR, 1) != 0;
}

static void rumble_motor(s32 port, s32 on) {
    OSPfs pfs;

    pfs.channel = port;
    if (on) {
        osMotorStart(&pfs);
    } else {
        osMotorStop(&pfs);
    }
    sRumbleMotorOn[port] = on;
}

// Called once per game frame, after the controllers are read.
// The motor is only driven when its state changes.
void rumble_update(void) {
    s32 port;
    s32 want;

    if (!rumble_enabled()) {
        if (sRumbleWasEnabled) {
            for (port = 0; port < RUMBLE_PORTS; port++) {
                sRumbleTimer[port] = 0;
                if (sRumbleMotorOn[port]) {
                    rumble_motor(port, false);
                }
            }
            sRumbleWasEnabled = false;
        }
        return;
    }
    sRumbleWasEnabled = true;

    for (port = 0; port < RUMBLE_PORTS; port++) {
        want = false;
        if (sRumbleTimer[port] > 0) {
            sRumbleTimer[port]--;
            sRumblePhase[port]++;
            switch (sRumbleLevel[port]) {
                case RUMBLE_STRONG:
                    want = true;
                    break;
                case RUMBLE_MEDIUM:
                    want = (sRumblePhase[port] % 3) != 0;
                    break;
                default:
                    want = (sRumblePhase[port] & 1);
                    break;
            }
        }
        if (want != sRumbleMotorOn[port]) {
            rumble_motor(port, want);
        }
    }
}

// Starts a rumble on the controller of a human player, during real gameplay only.
void rumble_start(Player* player, s32 frames, s32 level) {
    s32 port = player - gPlayers;

    if (!rumble_enabled() || (port < 0) || (port >= RUMBLE_PORTS) || (gDemoMode != DEMO_MODE_INACTIVE)) {
        return;
    }
    if (!(player->type & PLAYER_HUMAN) || (player->type & (PLAYER_CPU | PLAYER_INVISIBLE_OR_BOMB))) {
        return;
    }
    if ((sRumbleTimer[port] > 0) && (sRumbleLevel[port] > level)) {
        // A stronger rumble is running: only extend it.
        if (sRumbleTimer[port] < frames) {
            sRumbleTimer[port] = frames;
        }
        return;
    }
    sRumbleLevel[port] = level;
    if (sRumbleTimer[port] < frames) {
        sRumbleTimer[port] = frames;
    }
}

// Race events (items, crashes, boosts), read just before apply_triggers() handles them.
void rumble_triggers(Player* player) {
    u32 triggers = player->triggers;

    if (triggers & (HIGH_TUMBLE_TRIGGER | HIT_BY_STAR_TRIGGER | VERTICAL_TUMBLE_TRIGGER | HIT_PADDLE_BOAT_TRIGGER)) {
        rumble_start(player, 30, RUMBLE_STRONG); // red/blue shell, star, bomb, fake item, car, train
    } else if (triggers & (THWOMP_SQUISH_TRIGGER | LIGHTNING_STRIKE_TRIGGER)) {
        rumble_start(player, 25, RUMBLE_STRONG); // Thwomp, lightning
    } else if (triggers & LOW_TUMBLE_TRIGGER) {
        rumble_start(player, 20, RUMBLE_STRONG); // green shell
    } else if (triggers & (HIT_BANANA_TRIGGER | SPINOUT_TRIGGER | DRIVING_SPINOUT_TRIGGER)) {
        rumble_start(player, 18, RUMBLE_MEDIUM); // banana, spin out
    }
    if (triggers & START_BOOST_TRIGGER) {
        rumble_start(player, 12, RUMBLE_STRONG); // rocket start
    }
    if (triggers & SHROOM_TRIGGER) {
        rumble_start(player, 15, RUMBLE_MEDIUM); // mushroom
    }
    if (triggers & (BOOST_RAMP_ASPHALT_TRIGGER | BOOST_RAMP_WOOD_TRIGGER)) {
        rumble_start(player, 10, RUMBLE_MEDIUM); // boost pad, boost ramp
    }
    if (triggers & STAR_TRIGGER) {
        rumble_start(player, 8, RUMBLE_WEAK); // star picked up
    }
}

// Mini-turbo released after a drift.
void rumble_mini_turbo(Player* player) {
    rumble_start(player, 8, RUMBLE_MEDIUM);
}

// Landing after a long jump, stronger the longer the kart was in the air.
void rumble_landing(Player* player, s32 effectsBefore, s32 airFrames) {
    if ((effectsBefore & RUMBLE_MIDAIR_EFFECT) && !(player->effects & RUMBLE_MIDAIR_EFFECT) &&
        (airFrames >= RUMBLE_LANDING_MIN_AIR_FRAMES)) {
        if (airFrames > RUMBLE_LANDING_MAX_AIR_FRAMES) {
            airFrames = RUMBLE_LANDING_MAX_AIR_FRAMES;
        }
        rumble_start(player, 4 + (airFrames / 8), RUMBLE_STRONG);
    }
}

// Two karts touching each other.
void rumble_kart_contact(Player* playerOne, Player* playerTwo) {
    rumble_start(playerOne, 5, RUMBLE_WEAK);
    rumble_start(playerTwo, 5, RUMBLE_WEAK);
}
