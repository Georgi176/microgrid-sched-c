#include "microgrid_sched.h"

#include <stdio.h>

int main(void) {
    Microgrid mg;
    /* 4000 Wh battery at 900 Wh (22.5%), 25% hard reserve for life support */
    mg_init(&mg, 4000U, 900U, 1500U, 1000U, 25U);

    (void)mg_add_load(&mg, 1U, "Vaccine_Fridge",  MG_TIER_0_LIFE_SUPPORT,   200U, 1U);
    (void)mg_add_load(&mg, 2U, "Oxygen_Gen",      MG_TIER_0_LIFE_SUPPORT,   350U, 1U);
    (void)mg_add_load(&mg, 3U, "Water_Pump",      MG_TIER_1_INFRASTRUCTURE, 500U, 2U);
    (void)mg_add_load(&mg, 4U, "Clinic_Radio",    MG_TIER_2_COMMS,          100U, 3U);
    (void)mg_add_load(&mg, 5U, "Tool_Charger",    MG_TIER_3_DEFERRABLE,     600U, 8U);

    printf("microgrid-sched-c: OS-Inspired Priority Solar Microgrid Scheduler (DAPEPS)\n");
    printf("==========================================================================\n");
    printf("Nightfall Storm Scenario: Solar=150W | Battery=%uWh (%u%%) | Reserve=25%%\n\n",
           mg.battery_wh, mg_battery_pct(&mg));

    const MgTickReport rep = mg_schedule_tick(&mg, 150U);
    for (size_t i = 0; i < mg.load_count; ++i) {
        const MgLoad *ld = &mg.loads[i];
        printf("  [%-21s] %-15s (%4u W) -> %s\n",
               mg_tier_name(ld->tier), ld->name, ld->power_watts,
               ld->powered ? "POWERED" : "SHED");
    }

    printf("\nTick Summary: Allocated=%uW | BatteryDelta=%dW | Remaining=%uWh (%u%%) | LifeBlackouts=%llu\n",
           rep.total_allocated_watts, rep.battery_delta_watts,
           mg.battery_wh, mg_battery_pct(&mg),
           (unsigned long long)mg.life_support_blackouts);
    return 0;
}
