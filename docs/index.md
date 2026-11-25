# Health

Hit points, damage, healing, invulnerability and death with a respawn wait. Part of the combat set (`tags`, `stats`, `effects`, `health`). Values are fixed-point integers (1000 = 1.0), the same scale as `stats`, so max health can come from a stat.

- Version 0.1.0, engine 0.9, no required modules
- State: `health::Health`
- Simulation: `sim/Health.h`
- Not in 0.1.0: hit queries (sphere, capsule, ray: use the physics queries in id order) and the health bar `.ui`

## Adding

```
tools\module.ps1 add -Project <your project> health
```

```cpp
MEALKIT_FIELD(health::Health, health, {}, "Health");

health::init(pawn.health, stats::value(pawn.stats, kMaxHealth));
switch (health::damage(pawn.health, amount, attackerId, kBullet, tick)) {
case health::DamageResult::Killed:
    health::startRespawn(pawn.health, tick, respawnTicks); // then remove the Pawn
    break;
default: break;
}
if (health::respawnReady(pawn.health, tick)) health::revive(pawn.health, tick, 0, spawnProtectTicks);
```

## Rules

- Damage is ignored while dead, invulnerable, or `amount <= 0`. `Killed` is returned once, on the hit that brings health to 0.
- Healing never revives and never passes max. `setMax(h, max, keepFraction)` follows a changed max stat.
- Everything counts in ticks, so it behaves the same at any frame rate.

## Reference

| Function | What it does |
|---|---|
| `init`, `revive` | Full health / back to life with spawn protection |
| `damage`, `heal`, `kill` | Changing health |
| `setMax`, `makeInvulnerable` | Max health, protection |
| `startRespawn`, `respawnReady`, `respawnRemaining` | Respawn wait |
| `alive`, `invulnerable`, `fraction` | Queries (`fraction` is for the view) |
