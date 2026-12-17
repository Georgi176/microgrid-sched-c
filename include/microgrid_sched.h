#ifndef MICROGRID_SCHED_H
#define MICROGRID_SCHED_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define MG_MAX_LOADS 32U

typedef enum {
    MG_TIER_0_LIFE_SUPPORT   = 0,
    MG_TIER_1_INFRASTRUCTURE = 1,
    MG_TIER_2_COMMS          = 2,
    MG_TIER_3_DEFERRABLE     = 3
} MgTier;

typedef struct {
    uint16_t id;
    char name[24];
    MgTier tier;
    uint32_t power_watts;
    uint32_t deadline_ticks; /* Lower = more urgent within same tier (EDF) */
    bool requested;
    bool powered;
} MgLoad;

typedef struct {
    uint32_t battery_cap_wh;
    uint32_t battery_wh;
    uint32_t max_discharge_watts;
    uint32_t max_charge_watts;
    uint8_t  life_reserve_pct; /* Battery % reserved strictly for TIER_0 */

    MgLoad loads[MG_MAX_LOADS];
    size_t load_count;

    uint64_t ticks;
    uint64_t life_support_blackouts;
    uint64_t shed_events;
} Microgrid;

typedef struct {
    uint32_t solar_watts;
    uint32_t total_allocated_watts;
    int32_t  battery_delta_watts; /* >0 charging, <0 discharging */
    uint32_t active_loads;
    uint32_t shed_loads;
} MgTickReport;

void mg_init(
    Microgrid *mg,
    uint32_t battery_cap_wh,
    uint32_t initial_battery_wh,
    uint32_t max_discharge_watts,
    uint32_t max_charge_watts,
    uint8_t  life_reserve_pct
);

bool mg_add_load(
    Microgrid *mg,
    uint16_t id,
    const char *name,
    MgTier tier,
    uint32_t power_watts,
    uint32_t deadline_ticks
);

/* Execute a 1-hour (or scaled) deterministic energy-packet scheduling tick */
MgTickReport mg_schedule_tick(Microgrid *mg, uint32_t solar_watts);

uint8_t mg_battery_pct(const Microgrid *mg);
const char *mg_tier_name(MgTier tier);

#endif /* MICROGRID_SCHED_H */
