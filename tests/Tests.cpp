// Health module tests: damage, invulnerability, healing limits, death and respawn, hashing.
#include "health/sim/Health.h"
#include "health/sim/Hit.h"
#include "health/view/HealthView.h"

#include "mealkit/core/Hash.h"
#include "mealkit/core/SystemRegistry.h"

#include <cstdio>

static int g_failed = 0;
#define CHECK(x)                                                                                                       \
    do {                                                                                                               \
        if (!(x)) {                                                                                                    \
            std::printf("%s(%d): FAIL %s\n", __FILE__, __LINE__, #x);                                                  \
            ++g_failed;                                                                                                \
        }                                                                                                              \
    } while (0)

using namespace health;

int main() {
    Health h;
    init(h, 100000);
    CHECK(h.current == 100000 && alive(h) && fraction(h) == 1.0f);

    CHECK(damage(h, 30000, 7, 2, 10) == DamageResult::Hit);
    CHECK(h.current == 70000 && h.lastAttacker == 7 && h.lastKind == 2);
    CHECK(damage(h, 0, 7, 0, 10) == DamageResult::Ignored);
    CHECK(damage(h, -5, 7, 0, 10) == DamageResult::Ignored);

    // Invulnerability is counted in ticks
    makeInvulnerable(h, 10, 20);
    CHECK(invulnerable(h, 29) && damage(h, 1000, 7, 0, 29) == DamageResult::Ignored && h.current == 70000);
    CHECK(!invulnerable(h, 30) && damage(h, 1000, 7, 0, 30) == DamageResult::Hit && h.current == 69000);

    // Healing stops at max and returns what was healed
    CHECK(heal(h, 500000) == 31000 && h.current == 100000);
    CHECK(heal(h, 1000) == 0 && heal(h, -1) == 0);

    // Killed once; dead pawns ignore damage and healing
    CHECK(damage(h, 100000, 9, 1, 40) == DamageResult::Killed);
    CHECK(h.dead && h.current == 0 && h.lastAttacker == 9);
    CHECK(damage(h, 1, 9, 1, 40) == DamageResult::Ignored && heal(h, 1000) == 0 && !kill(h));

    // Respawn wait, then revive with spawn protection
    startRespawn(h, 40, 90);
    CHECK(!respawnReady(h, 129) && respawnRemaining(h, 100) == 30 && respawnReady(h, 130));
    revive(h, 130, 0, 60);
    CHECK(alive(h) && h.current == h.max && invulnerable(h, 189) && !invulnerable(h, 190));
    CHECK(!respawnReady(h, 500)); // alive

    // Max health changes (stat modifiers)
    init(h, 100000);
    damage(h, 50000, 0, 0, 0);
    setMax(h, 200000, true);
    CHECK(h.max == 200000 && h.current == 100000);
    setMax(h, 50000);
    CHECK(h.current == 50000);
    setMax(h, 10, true);
    CHECK(h.current >= 1 && h.current <= 10);

    // Kill by the game
    init(h, 1000);
    CHECK(kill(h, 0, 5) && h.dead && h.lastKind == 5);

    // Same history → same hash
    Health a, b;
    init(a, 5000);
    init(b, 5000);
    damage(a, 1000, 1, 0, 3);
    damage(b, 1000, 1, 0, 3);
    mealkit::Hasher ha, hb, hc;
    mealkit::reflect::hashStruct(mealkit::reflect::typeOf<Health>(), &a, ha);
    mealkit::reflect::hashStruct(mealkit::reflect::typeOf<Health>(), &b, hb);
    CHECK(ha.value == hb.value);
    damage(b, 1, 1, 0, 4);
    mealkit::reflect::hashStruct(mealkit::reflect::typeOf<Health>(), &b, hc);
    CHECK(ha.value != hc.value);

    // Hit queries: spheres, capsules and rays against targets given in id order
    using mealkit::Vec3;
    const Target targets[] = {
        {1, sphere(Vec3{0, 0, 0}, 0.5f)},
        {2, capsule(Vec3{4, 0, 0}, Vec3{4, 2, 0}, 0.5f)},
        {3, sphere(Vec3{8, 0, 0}, 0.5f)},
    };
    HitList list;
    collect(sphere(Vec3{1, 0, 0}, 0.6f), targets, 3, 0, list); // touches 1 only (distance 1 <= 0.5 + 0.6)
    CHECK(list.count == 1 && list.hit[0].id == 1);
    collect(sphere(Vec3{1, 0, 0}, 0.4f), targets, 3, 0, list); // 1 > 0.9: miss
    CHECK(list.count == 0);
    collect(sphere(Vec3{0, 0, 0}, 0.5f), targets, 3, 1, list); // skip the attacker
    CHECK(list.count == 0);
    collect(sphere(Vec3{6, 1, 0}, 2.0f), targets, 3, 0, list); // reaches capsule 2 and sphere 3, in list order
    CHECK(list.count == 2 && list.hit[0].id == 2 && list.hit[1].id == 3);
    collect(capsule(Vec3{4.7f, -3, 0}, Vec3{4.7f, 5, 0}, 0.3f), targets, 3, 0, list); // capsule vs capsule side by side
    CHECK(list.count == 1 && list.hit[0].id == 2);

    // Ray (hitscan): nearest first, a miss, and a ray stopping short
    HitEntry e;
    CHECK(first(ray(Vec3{-5, 0, 0}, Vec3{1, 0, 0}, 20.0f), targets, 3, 0, e) && e.id == 1);
    CHECK(first(ray(Vec3{20, 0, 0}, Vec3{-1, 0, 0}, 30.0f), targets, 3, 0, e) && e.id == 3);
    CHECK(!first(ray(Vec3{-5, 3, 0}, Vec3{1, 0, 0}, 20.0f), targets, 3, 0, e));
    CHECK(!first(ray(Vec3{-5, 0, 0}, Vec3{1, 0, 0}, 3.0f), targets, 3, 0, e)); // ends at x = -2
    CHECK(first(ray(Vec3{-5, 0, 0}, Vec3{1, 0, 0}, 20.0f), targets, 3, 1, e) && e.id == 2 && e.along > 0.4f && e.along < 0.6f);
    CHECK(overlap(sphere(Vec3{0, 0, 0}, 1.0f), sphere(Vec3{2, 0, 0}, 1.0f))); // touching counts
    CHECK(!overlap(sphere(Vec3{0, 0, 0}, 1.0f), sphere(Vec3{2.01f, 0, 0}, 1.0f)));
    // degenerate shapes (point vs point, point vs segment)
    CHECK(overlap(sphere(Vec3{0, 0, 0}, 0.1f), sphere(Vec3{0, 0, 0}, 0.1f)));
    CHECK(overlap(sphere(Vec3{4, 1, 0.3f}, 0.0f), capsule(Vec3{4, 0, 0}, Vec3{4, 2, 0}, 0.5f)));

    // View helpers
    Health v;
    init(v, 100000);
    CHECK(ratio(v) == 1.0f && !low(v));
    damage(v, 80000, 0, 0, 0);
    CHECK(low(v) && points(v.current) == 20 && points(1) == 1 && points(0) == 0);

    // Registered system: attach from tuning, act, events, respawn through step
    {
        namespace sys = mealkit::systems;
        const sys::Info* info = sys::find("health");
        CHECK(info && info->state && info->tuning && info->events.size() == 4 && info->actions.size() == 5);
        health::Tuning tuning;
        std::vector<sys::Event> events;
        sys::Context c;
        c.tick = 100;
        c.tuning = &tuning;
        c.events = &events;
        Health one;
        info->init(c, &one, 0);
        CHECK(one.max == 100000 && one.current == 100000);
        CHECK(info->act(c, &one, 0, 0, 30.0f) && one.current == 70000);   // damage
        CHECK(info->outputs.size() == 1 && info->output && info->output(&one, 0) == 0.7f); // healthRatio
        CHECK(info->act(c, &one, 0, 0, 500.0f) && one.dead);              // damage that kills
        CHECK(info->output(&one, 0) == 0.0f);
        CHECK(events.size() == 3 && events[0].event == 0 && events[2].event == 1);
        const mealkit::u8 live[1] = {1};
        events.clear();
        info->step(c, &one, live, 1);
        CHECK(one.dead && events.empty()); // no respawn asked for
        CHECK(info->act(c, &one, 0, 4, 0.0f)); // respawn after the tuned wait
        c.tick += tuning.respawnDelay.value - 1;
        info->step(c, &one, live, 1);
        CHECK(one.dead);
        ++c.tick;
        info->step(c, &one, live, 1);
        CHECK(!one.dead && one.current == one.max && events.size() == 1 && events[0].event == 3);
    }

    std::printf(g_failed ? "health tests: %d failed\n" : "health tests: all passed\n", g_failed);
    return g_failed ? 1 : 0;
}
