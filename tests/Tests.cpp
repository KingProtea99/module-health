// Health module tests: damage, invulnerability, healing limits, death and respawn, hashing.
#include "health/sim/Health.h"

#include "mealkit/core/Hash.h"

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

    std::printf(g_failed ? "health tests: %d failed\n" : "health tests: all passed\n", g_failed);
    return g_failed ? 1 : 0;
}
