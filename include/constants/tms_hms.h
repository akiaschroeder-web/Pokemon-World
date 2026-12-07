#ifndef GUARD_CONSTANTS_TMS_HMS_H
#define GUARD_CONSTANTS_TMS_HMS_H

#define FOREACH_TM(F) \
    F(FOCUS_PUNCH) \
    F(DRAGON_CLAW) \
    F(WATER_PULSE) \
    F(CALM_MIND) \
    F(ROAR) \
    F(TOXIC) \
    F(HAIL) \
    F(BULK_UP) \
    F(BULLET_SEED) \
    F(HIDDEN_POWER) \
    F(SUNNY_DAY) \
    F(TAUNT) \
    F(ICE_BEAM) \
    F(BLIZZARD) \
    F(HYPER_BEAM) \
    F(LIGHT_SCREEN) \
    F(PROTECT) \
    F(RAIN_DANCE) \
    F(GIGA_DRAIN) \
    F(SAFEGUARD) \
    F(FRUSTRATION) \
    F(SOLAR_BEAM) \
    F(IRON_TAIL) \
    F(THUNDERBOLT) \
    F(THUNDER) \
    F(EARTHQUAKE) \
    F(RETURN) \
    F(DIG) \
    F(PSYCHIC) \
    F(SHADOW_BALL) \
    F(BRICK_BREAK) \
    F(DOUBLE_TEAM) \
    F(REFLECT) \
    F(SHOCK_WAVE) \
    F(FLAMETHROWER) \
    F(SLUDGE_BOMB) \
    F(SANDSTORM) \
    F(FIRE_BLAST) \
    F(ROCK_TOMB) \
    F(AERIAL_ACE) \
    F(TORMENT) \
    F(FACADE) \
    F(SECRET_POWER) \
    F(REST) \
    F(ATTRACT) \
    F(THIEF) \
    F(STEEL_WING) \
    F(SKILL_SWAP) \
    F(SNATCH) \
    F(OVERHEAT) \
    /* Proyecto Sinnoh: MT 51-92 de Platino */ \
    F(ROOST) \
    F(FOCUS_BLAST) \
    F(ENERGY_BALL) \
    F(FALSE_SWIPE) \
    F(BRINE) \
    F(FLING) \
    F(CHARGE_BEAM) \
    F(ENDURE) \
    F(DRAGON_PULSE) \
    F(DRAIN_PUNCH) \
    F(WILL_O_WISP) \
    F(SILVER_WIND) \
    F(EMBARGO) \
    F(EXPLOSION) \
    F(SHADOW_CLAW) \
    F(PAYBACK) \
    F(RECYCLE) \
    F(GIGA_IMPACT) \
    F(ROCK_POLISH) \
    F(FLASH) \
    F(STONE_EDGE) \
    F(AVALANCHE) \
    F(THUNDER_WAVE) \
    F(GYRO_BALL) \
    F(SWORDS_DANCE) \
    F(STEALTH_ROCK) \
    F(PSYCH_UP) \
    F(CAPTIVATE) \
    F(DARK_PULSE) \
    F(ROCK_SLIDE) \
    F(X_SCISSOR) \
    F(SLEEP_TALK) \
    F(NATURAL_GIFT) \
    F(POISON_JAB) \
    F(DREAM_EATER) \
    F(GRASS_KNOT) \
    F(SWAGGER) \
    F(PLUCK) \
    F(U_TURN) \
    F(SUBSTITUTE) \
    F(FLASH_CANNON) \
    F(TRICK_ROOM) \
    /* Pokémon World: TM93-117, Black's TMs for moves the list above has no TM for (in Black's order) */ \
    F(HONE_CLAWS) \
    F(PSYSHOCK) \
    F(VENOSHOCK) \
    F(TELEKINESIS) \
    F(SMACK_DOWN) \
    F(SLUDGE_WAVE) \
    F(FLAME_CHARGE) \
    F(LOW_SWEEP) \
    F(ROUND) \
    F(ECHOED_VOICE) \
    F(ALLY_SWITCH) \
    F(SCALD) \
    F(SKY_DROP) \
    F(INCINERATE) \
    F(QUASH) \
    F(ACROBATICS) \
    F(RETALIATE) \
    F(VOLT_SWITCH) \
    F(STRUGGLE_BUG) \
    F(BULLDOZE) \
    F(FROST_BREATH) \
    F(DRAGON_TAIL) \
    F(WORK_UP) \
    F(WILD_CHARGE) \
    F(SNARL) \
    /* Pokémon World: TM118-128, Galar's TMs and HMs for moves the list above has no TM for (in the hack's order; tools/pokemon_world/swsh_items.py) */ \
    F(PLAY_ROUGH) \
    F(LEECH_LIFE) \
    F(LIQUIDATION) \
    F(INFESTATION) \
    F(POWER_UP_PUNCH) \
    F(DAZZLING_GLEAM) \
    F(BRUTAL_SWING) \
    F(SMART_STRIKE) \
    F(AURORA_VEIL) \
    F(NATURE_POWER) \
    F(ROCK_CLIMB)

#define FOREACH_HM(F) \
    F(CUT) \
    F(FLY) \
    F(SURF) \
    F(STRENGTH) \
    F(DEFOG) /* Proyecto Sinnoh: MO05 Despejar (Destello es la MT70) */ \
    F(ROCK_SMASH) \
    F(WATERFALL) \
    F(DIVE) \
    F(WHIRLPOOL) /* Pokémon World: Johto's HM (Heart & Soul), ITEM_HM09 */

#define FOREACH_TMHM(F) \
    FOREACH_TM(F) \
    FOREACH_HM(F)

#endif
