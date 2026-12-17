#include "microgrid_sched.h"

#include <string.h>

void mg_init(
    Microgrid *mg,
    uint32_t battery_cap_wh,
    uint32_t initial_battery_wh,
    uint32_t max_discharge_watts,
    uint32_t max_charge_watts,
    uint8_t  life_reserve_pct
) {
    memset(mg, 0, sizeof(*mg));
    mg->battery_cap_wh = battery_cap_wh > 0U ? battery_cap_wh : 1000U;
    mg->battery_wh = initial_battery_wh <= mg->battery_cap_wh
        ? initial_battery_wh
        : mg->battery_cap_wh;
    mg->max_discharge_watts = max_discharge_watts;
    mg->max_charge_watts = max_charge_watts;
    mg->life_reserve_pct = life_reserve_pct <= 90U ? life_reserve_pct : 25U;
}

bool mg_add_load(
    Microgrid *mg,
    uint16_t id,
    const char *name,
    MgTier tier,
    uint32_t power_watts,
    uint32_t deadline_ticks
) {
    if (mg == NULL || name == NULL || mg->load_count >= MG_MAX_LOADS) {
        return false;
    }
    MgLoad *ld = &mg->loads[mg->load_count++];
    memset(ld, 0, sizeof(*ld));
    ld->id = id;
    size_t nlen = strlen(name);
    if (nlen >= sizeof(ld->name)) {
        nlen = sizeof(ld->name) - 1U;
    }
    memcpy(ld->name, name, nlen);
    ld->name[nlen] = '\0';
    ld->tier = tier;
    ld->power_watts = power_watts;
    ld->deadline_ticks = deadline_ticks;
    ld->requested = true;
    ld->powered = false;
    return true;
}

uint8_t mg_battery_pct(const Microgrid *mg) {
    if (mg->battery_cap_wh == 0U) {
        return 0U;
    }
    return (uint8_t)((mg->battery_wh * 100U) / mg->battery_cap_wh);
}

static bool load_higher_priority(const MgLoad *a, const MgLoad *b) {
    if (a->tier != b->tier) {
        return a->tier < b->tier;
    }
    if (a->deadline_ticks != b->deadline_ticks) {
        return a->deadline_ticks < b->deadline_ticks;
    }
    return a->id < b->id;
}

MgTickReport mg_schedule_tick(Microgrid *mg, uint32_t solar_watts) {
    MgTickReport rep;
    memset(&rep, 0, sizeof(rep));
    rep.solar_watts = solar_watts;
    mg->ticks += 1U;

    /* Build priority-sorted index list (Tier first, then EDF deadline) */
    size_t order[MG_MAX_LOADS];
    for (size_t i = 0; i < mg->load_count; ++i) {
        order[i] = i;
        mg->loads[i].powered = false;
    }
    for (size_t i = 1; i < mg->load_count; ++i) {
        const size_t key = order[i];
        size_t j = i;
        while (j > 0U && load_higher_priority(&mg->loads[key], &mg->loads[order[j - 1U]])) {
            order[j] = order[j - 1U];
            --j;
        }
        order[j] = key;
    }

    const uint32_t reserve_wh = (mg->battery_cap_wh * (uint32_t)mg->life_reserve_pct) / 100U;
    const uint32_t total_batt_avail = mg->battery_wh < mg->max_discharge_watts
        ? mg->battery_wh
        : mg->max_discharge_watts;

    uint32_t non_critical_batt_avail = 0U;
    if (mg->battery_wh > reserve_wh) {
        const uint32_t above_res = mg->battery_wh - reserve_wh;
        non_critical_batt_avail = above_res < mg->max_discharge_watts
            ? above_res
            : mg->max_discharge_watts;
    }

    uint32_t allocated = 0U;

    for (size_t k = 0; k < mg->load_count; ++k) {
        MgLoad *ld = &mg->loads[order[k]];
        if (!ld->requested) {
            continue;
        }

        const uint32_t budget = (ld->tier == MG_TIER_0_LIFE_SUPPORT)
            ? (solar_watts + total_batt_avail)
            : (solar_watts + non_critical_batt_avail);

        if (allocated + ld->power_watts <= budget) {
            ld->powered = true;
            allocated += ld->power_watts;
            rep.active_loads += 1U;
        } else {
            ld->powered = false;
            rep.shed_loads += 1U;
            mg->shed_events += 1U;
            if (ld->tier == MG_TIER_0_LIFE_SUPPORT) {
                mg->life_support_blackouts += 1U;
            }
        }
    }

    /* Update battery state of charge (1-hour tick equivalent) */
    if (solar_watts >= allocated) {
        uint32_t surplus = solar_watts - allocated;
        if (surplus > mg->max_charge_watts) {
            surplus = mg->max_charge_watts;
        }
        const uint32_t room = mg->battery_cap_wh - mg->battery_wh;
        const uint32_t charged = surplus < room ? surplus : room;
        mg->battery_wh += charged;
        rep.battery_delta_watts = (int32_t)charged;
    } else {
        const uint32_t deficit = allocated - solar_watts;
        const uint32_t drawn = deficit < mg->battery_wh ? deficit : mg->battery_wh;
        mg->battery_wh -= drawn;
        rep.battery_delta_watts = -(int32_t)drawn;
    }

    rep.total_allocated_watts = allocated;
    return rep;
}

const char *mg_tier_name(MgTier tier) {
    switch (tier) {
        case MG_TIER_0_LIFE_SUPPORT:   return "TIER_0_LIFE_SUPPORT";
        case MG_TIER_1_INFRASTRUCTURE: return "TIER_1_INFRASTRUCTURE";
        case MG_TIER_2_COMMS:          return "TIER_2_COMMS";
        case MG_TIER_3_DEFERRABLE:     return "TIER_3_DEFERRABLE";
        default:                       return "UNKNOWN";
    }
}
