/* Monty: how he walks, climbs, jumps, falls and dies. */
#include "rules/inside.h"

static uint8_t stopped;         /* the rest of this pass has nothing for Monty */
static uint8_t wall_y;

#define SOLID(tile)  ((uint8_t)((tile) - 0x64) < 0x50)
#define LADDER(tile) ((uint8_t)((tile) - 0xB4) < 0x1E)

#define JUMP_PATH   0x9023      /* 24 signed steps */
#define SPRING_PATH 0x8FF8      /* 123 signed steps, five bounces */

/* What the ground at y does to Monty, as an M_ value. M_WALK for nothing. */
static uint8_t ground(uint8_t x, uint8_t y)
{
    uint8_t n, t;

    x += 4;
    for (n = 0; n != 2; ++n) {
        t = spot(x, y);
        x += 6;
        if (!t)
            continue;
        if (t < 0x06) return M_ICE;
        if (t < 0x10) return M_SPRING;
        if (t < 0x16) return M_TAR;
        if (t < 0x18) return M_GLUE;
        if (t < 0x1C) return M_ROPE;
        if (t < 0x1F) return M_HOT;
        if (t >= 0xDC) return M_BURNT;
        if (t == 0x70) return M_CRUMBLE;
    }
    return M_WALK;
}

static uint8_t feet(void)
{
    return ground(monty.x, monty.y + 16);
}

/* Something is under Monty. If not, he falls. */
static uint8_t supported(void)
{
    uint8_t x = monty.x + 4, y = monty.y + 16;

    if (spot(x, y) || spot(x + 6, y))
        return 1;
    st.mode = M_FALL;
    return 0;
}

static uint8_t ladder(uint8_t y)
{
    uint8_t x = monty.x + 4, t;

    t = spot(x, y);
    if (LADDER(t))
        return 1;
    t = spot(x + 6, y);
    return LADDER(t) ? 1 : 0;
}

/* Bit 2: a ladder at the head. Bit 0: at the feet. Bit 1: under the feet. */
static uint8_t ladders(void)
{
    uint8_t c = 0;

    if (ladder(monty.y)) c = 4;
    if (ladder(monty.y + 15)) c |= 1;
    if (ladder(monty.y + 17)) c |= 2;
    return c;
}

/* Something solid is at the head. A rope there is caught, and ends the pass. */
static uint8_t head(void)
{
    uint8_t x = monty.x + 4, y = monty.y, t;

    if (ground(monty.x, y) == M_ROPE) {
        st.mode = st.timer = M_ROPE;
        monty.y += 2;
        stopped = 1;
        return 0;
    }
    t = spot(x, y);
    if (SOLID(t))
        return 1;
    t = spot(x + 6, y);
    return SOLID(t);
}

/* A wall at x beside a body that starts at y. Some walls do something. */
uint8_t wall(uint8_t x, uint8_t y)
{
    uint8_t n = y & 7 ? 3 : 2, t;

    wall_y = y;
    for (; n; --n) {
        t = spot(x, wall_y) - 0x64;
        if (t < 0x50) {
            if (t < 0x05) st.mode = M_BOUNCE;
            else if (t < 0x0B) st.mode = M_SPIKED;
            else if (t == 0x0B) st.mode = M_ZAPPED;
            else if (t == 0x0C) st.mode = M_CRUMBLE;
            return 1;
        }
        if (spot_code == C_CRUMBLE)
            return 1;
        wall_y += 8;
    }
    return 0;
}

static void to_row(void)
{
    if (monty.y >= 8)
        monty.y &= 0xF8;
}

static void ground_acts(void)
{
    uint8_t e = feet();

    if (e != M_WALK && e != M_SPRING)
        st.mode = e;
}

static void stand(void)
{
    if (!st.mode && !st.climb)
        to_row();
}

static void slide(uint8_t right)
{
    monty.x += right ? 2 : -2;
    if (wall(monty.x + (right ? 12 : 4), monty.y))
        monty.x = st.was_x;
    else
        supported();
}

static void go(uint8_t right)
{
    ground_acts();
    stand();
    slide(right);
}

static void up(void)
{
    uint8_t c;

    monty.y -= 2;
    c = head();
    if (stopped)
        return;
    monty.y = st.was_y;
    if (c)
        return;
    c = ladders();
    if (!(c & 5))
        return;
    st.climb = c;
    monty.y -= 2;
    st.mode = M_WALK;
}

static void down(void)
{
    uint8_t c = ladders();

    if (!(c & 2)) {
        supported();
        return;
    }
    st.climb = c;
    monty.y += 2;
    st.mode = M_WALK;
}

static void jump(uint8_t k)
{
    uint8_t c;

    monty.y -= 2;
    c = head();
    if (stopped)
        return;
    monty.y += 2;
    if (c)
        return;
    st.jump = k;
    st.climb = 0;
    st.mode = feet() == M_SPRING ? M_SPRING : M_JUMP;
}

static void rest(void)
{
    uint8_t c = ladders();

    if (c & 3)
        st.climb = c;
    ground_acts();
    if (!st.climb)
        to_row();
    supported();
}

static void walk(uint8_t k)
{
    if (!k || (k & 3) == 3) {
        rest();
        return;
    }
    if (k & K_RIGHT) go(1);
    if (k & K_LEFT) go(0);
    st.climb = 0;
    if (k & K_DOWN) down();
    if (k & K_UP) {
        up();
        if (stopped)
            return;
    }
    if (k & K_JUMP) jump(k);
}

static void jump_pass(void)
{
    int8_t by;

    if (st.jump & K_RIGHT) go(1);
    if (st.jump & K_LEFT) go(0);
    if (st.mode == M_FALL)
        st.mode = M_JUMP;
    by = (int8_t)*ORIG(JUMP_PATH + st.timer);
    sound(S_NOTE, (uint8_t)by);
    monty.y += by;
    if (by >= 0) {
        supported();
        if (st.mode != M_FALL) {
            st.mode = M_WALK;
            if (monty.y >= 8)
                monty.y = (monty.y + 5) & 0xF8;
            return;
        }
    } else {
        if (head())
            st.timer = 23 - st.timer;
        if (stopped)
            return;
    }
    st.mode = M_JUMP;
    if (++st.timer == 24)
        st.mode = M_FALL;
}

static void spring_pass(void)
{
    const uint8_t *p = ORIG(SPRING_PATH + st.timer);
    int8_t by = (int8_t)p[0];

    monty.y += by;
    if (by >= 0) {
        supported();
        if (st.mode != M_FALL) {
            sound(S_SPRING, 0);
            if (!(p[1] & 0x80)) {
                st.mode = M_WALK;
                to_row();
                return;
            }
        }
    } else {
        if (head()) {
            st.mode = M_FALL;
            return;
        }
        if (stopped)
            return;
    }
    st.mode = M_SPRING;
    if (++st.timer == 123)
        st.mode = M_WALK;
}

/* The wall that kills by a shock goes away, up and down from where it was met. */
static void shock(void)
{
    uint8_t x = monty.x + 2, y;

    st.mode = M_WALK;
    wall(x, monty.y);
    if (st.mode != M_ZAPPED) {
        x = monty.x + 14;
        wall(x, monty.y);
    }
    spot(x, wall_y);
    if (spot_at < CELLS)
        cells[spot_at] = 0;
    for (y = wall_y - 8; spot(x, y) == 0x6F; y -= 8)
        cells[spot_at] = 0;
    for (y = wall_y + 8; spot(x, y) == 0x6F; y += 8)
        cells[spot_at] = 0;
}

static void crumble(void)
{
    uint8_t n = monty.x & 7 ? 3 : 2, x = monty.x, y, r;

    if (st.crumbling) {
        st.mode = M_WALK;
        st.timer = 0;
        walk(st.stick);
        return;
    }
    st.crumbling = 20;
    for (; n; --n) {
        y = monty.y;
        for (r = 3; r; --r) {
            if (spot(x, y) == 0x70)
                cells[spot_at] = C_CRUMBLE;
            y += 8;
        }
        x += 8;
    }
    st.mode = M_WALK;
}

static void ice(void)
{
    uint8_t k;

    if (!st.timer) {
        if (chance() < 0xF5 || !st.stick) {
            st.mode = M_WALK;
            walk(st.stick);
            return;
        }
        st.jump = st.stick;
    }
    ++st.timer;
    /* Fault: with both, what is left of the last spot decides about the left. */
    k = st.jump;
    if (k & K_RIGHT) {
        slide(1);
        k = spot_code;
    }
    if (k & K_LEFT) slide(0);
    if (st.mode == M_FALL) {
        st.timer = 0;
        return;
    }
    sound(S_SLIDE, st.timer);
    if (st.timer == 24)
        st.mode = M_WALK;
}

static void rope(void)
{
    if (!st.timer) {
        st.timer = 1;
        monty.y += 0x16;
    }
    monty.y = ((monty.y - 2) & 0xF8) | 6;
    if (ground(monty.x, monty.y) == M_ROPE) {
        if (st.stick & K_LEFT) monty.x -= 2;
        if (st.stick & K_RIGHT) monty.x += 2;
        if (!(st.stick & K_JUMP))
            return;
    }
    st.mode = M_FALL;
    st.timer = 0;
}

/* Up into the air, then down out of it at the end of the world. */
static void drop(void)
{
    if (monty.y < 0x70) {
        monty.y += 2;
        return;
    }
    if (++st.waiting != 24)
        return;
    st.room = 0x1B;
    st.dead = 1;
    monty.x = st.from_x = 0xC0;
    monty.y = st.from_y = 0x6A;
    st.waiting = st.mode = st.from_mode = st.from_timer = st.timer = monty.picture = 0;
    room_enter();
}

static void drunk(void)
{
    uint8_t t = ++st.timer >> 1;

    if (t < 0x2E) {
        if (t == 0x0A)
            monty.step &= 0x7F;
    } else if (t < 0x36) {
        monty.x += 2;
        monty.step |= 0x80;
    } else if (t < 0x3E) {
        monty.x -= 2;
        monty.step &= 0x7F;
    } else if (t == 0x6C) {
        tune(0);
        st.mode = st.timer = 0;
    }
}

static void ending(void)
{
    thing_t *t = &st.things[1];

    t[0].x = monty.x + 16;
    t[0].y = monty.y;
    t[1].x = t[0].x;
    t[1].y = monty.y - 16;
    t[0].picture = 0xD6;
    t[1].picture = 0xD5;
    t[0].colour = t[1].colour = 0x47;
    t[0].step &= 0x7F;
    t[1].step = t[0].step;
    if (!++st.timer)
        st.won = 1;
}

static void dies_at(uint8_t n)
{
    if (++st.timer == n)
        st.dead = 1;
}

static void act(void)
{
    uint8_t k = controls();

    if (st.mixed) {
        --st.mixed;
        k ^= st.mix;
    }
    st.stick = k;
    switch (st.mode) {
    case M_WALK:
        st.timer = 0;
        walk(k);
        break;
    case M_BOUNCE:
        st.jump = k ^ 3;
        st.mode = M_JUMP;
        /* and goes on as a jump */
    case M_JUMP:
        jump_pass();
        break;
    case M_SPRING:
        spring_pass();
        break;
    case M_SPIKED:
        dies_at(23);
        break;
    case M_ZAPPED:
        if (++st.timer == 1)
            shock();
        if (st.timer == 41)
            st.dead = 1;
        break;
    case M_CRUMBLE:
        crumble();
        break;
    case M_BURNT:
        dies_at(14);
        break;
    case M_FALL:
        monty.y += 3;
        if (supported()) {
            st.mode = M_WALK;
            if (monty.y >= 8)
                monty.y = (monty.y + 5) & 0xF8;
        }
        break;
    case M_ICE:
        ice();
        break;
    case M_TAR:
        st.tar ^= 1;
        if (st.tar) {
            if (feet() != M_TAR)
                st.mode = M_WALK;
            walk(k);
        }
        break;
    case M_GLUE:
        if (!st.timer && chance() < 0xF5) {
            st.mode = M_WALK;
            walk(k);
        } else if (++st.timer & 0x20)
            st.mode = M_WALK;
        break;
    case M_ROPE:
        rope();
        break;
    case M_HOT:
        if (chance() >= 0xE6) {
            st.mode = M_JUMP;
            st.jump = k;
            break;
        }
        if (feet() != M_HOT)
            st.mode = M_WALK;
        walk(k);
        break;
    case M_HIT:
        if (++st.timer >= 24)
            st.dead = 1;
        break;
    case M_RIDE:
        if (++st.timer & 1)
            --monty.y;
        monty.x += 2;
        break;
    case M_DROP:
        drop();
        break;
    case M_DRUNK:
        drunk();
        break;
    case M_ARREST:
        walk(K_LEFT);
        break;
    case M_ENDING:
        ending();
        break;
    }
}

/* --- the picture of Monty --------------------------------------------------- */

/* A new step of the walk on every second call. */
static uint8_t step_next(void)
{
    st.toggle ^= 1;
    if (st.toggle) {
        st.step_count = (st.step_count + 1) & 3;
        st.step = st.step_count == 3 ? 1 : st.step_count;
    }
    return st.step;
}

static uint8_t spin_next(void)
{
    st.spin = st.spin ? st.spin - 1 : 11;
    return st.spin >> 1;
}

static void look(void)
{
    uint8_t set = 0, t = st.timer;

    if (st.mode == M_DRUNK) {
        monty.picture = *ORIG(0x9364 + (t >> 1));
        return;
    }
    if (st.was_x < monty.x)
        monty.step &= 0x7F;
    else if (st.was_x > monty.x)
        monty.step |= 0x80;
    switch (st.mode) {
    case M_JUMP:
        monty.picture = *ORIG(0x921D + t);
        return;
    case M_SPIKED:
        t = (t >> 2) & 7;
        monty.picture = t < 3 ? 0x4C + t : 0xDF;
        return;
    case M_SPRING:
        monty.picture = 0x0D + spin_next();
        return;
    case M_ICE:
        if (!t)
            goto walks;
        monty.picture = 0xCA + spin_next();
        return;
    case M_GLUE:
        if (!t)
            goto walks;
        monty.picture = 0xB3 + ((t >> 1) & 1);
        return;
    case M_BURNT:
        sound(S_BURN, t);
        t = (t >> 1) & 7;
        monty.picture = t < 4 ? 0xAF + t : 0xDF;
        return;
    case M_HIT:
        monty.picture = t < 8 ? 0x09 + (t >> 1) : 0x0C;
        return;
    case M_ZAPPED:
        monty.picture = 0xAE;
        return;
    case M_RIDE:
        return;
    case M_DROP:
        monty.picture = st.waiting ? 0x87 : 0x83 + step_next();
        return;
    case M_ENDING:
        monty.picture = 0xD2 + step_next();
        return;
    case M_ROPE:
        set = 0x13;
        break;
    case M_TAR:
        set = 0x06;
        break;
    }
    if ((st.climb & 3) == 3)
        set = 0x03;
walks:
    t = st.step;
    if (monty.x != st.was_x || monty.y != st.was_y) {
        if (st.mode != M_FALL && set != 0x03 && st.toggle && (t & 1))
            sound(S_CLICK, 0);
        t = step_next();
    }
    monty.picture = set + t;
}

/* A moving tile at a corner of Monty burns him. Fault: a cell that crumbles, at a
 * corner that is looked at before, saves him. */
static void burns(void)
{
    uint8_t n, x, y;

    if (st.mode == M_BURNT)
        return;
    for (n = 0; n != 4; ++n) {
        x = monty.x + (n & 2 ? 15 : 0);
        y = monty.y + (n == 1 || n == 2 ? 15 : 0);
        spot(x, y);
        if (spot_code < C_MOVING)
            continue;
        if (spot_code < C_CRUMBLE) {
            st.mode = M_BURNT;
            st.timer = 0;
        }
        return;
    }
}

/* What Monty stood on falls to pieces. */
static void crumbles(void)
{
    uint8_t n;
    uint16_t i;

    if (!st.crumbling)
        return;
    for (n = 8; n; --n) {
        chance();
        chance();
    }
    if (--st.crumbling)
        return;
    for (i = CELLS - 1; i; --i)
        if (cells[i] == C_CRUMBLE)
            cells[i] = 0;
}

/* Out of this room at an edge, or back to where he was. */
static void edges(void)
{
    uint8_t x = monty.x, y = monty.y, r;
    uint16_t at = st.at;

    if (x < 4) {
        --at;
        x = 0xEA;
    } else if (x >= 0xEC) {
        ++at;
        x = 0x06;
    } else if (y < 4 || y >= 0xF0) {
        at -= 16;
        y = 0x78;
    } else if (y >= 0x7E) {
        at += 16;
        y = 0x06;
    } else
        return;
    r = *ORIG(at);
    if (r == NO_ROOM) {
        monty.x = st.was_x;
        monty.y = st.was_y;
        return;
    }
    st.at = at;
    st.room = r;
    monty.x = st.from_x = x;
    monty.y = st.from_y = y;
    st.from_mode = st.mode;
    st.from_timer = st.timer;
    room_enter();
}

void player_pass(void)
{
    uint8_t room = st.room, p;
    int8_t by;

    stopped = 0;
    st.was_x = monty.x;
    st.was_y = monty.y;
    act();
    p = monty.picture;
    by = monty.step;
    look();
    if (st.room != room) {
        monty.picture = p;
        monty.step = by;
    }
    burns();
    crumbles();
    edges();
}

/* Something touched Monty that kills. */
void player_hit(void)
{
    switch (st.mode) {
    case M_BURNT:
    case M_HIT:
        return;
    case M_FALL:
    case M_JUMP:
    case M_SPRING:
    case M_ROPE:
        st.mode = M_BURNT;
        break;
    default:
        st.mode = M_HIT;
    }
    sound(S_HIT, 0);
    st.timer = 0;
}
