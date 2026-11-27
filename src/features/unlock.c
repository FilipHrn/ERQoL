#include <stdint.h>
#include <stdbool.h>

#include "unlock.h"
#include "core/log.h"
#include "game/param.h"
#include "game/event_flag.h"
#include "game/grace.h"
#include "game/boss.h"
#include "game/world_map.h"
#include "game/mod_flag.h"

typedef bool (*SkipFn)(uint32_t id);
typedef uint32_t(*FlagFn)(const void* row);

static uint32_t grace_flag(const void* row) {
	const BonfireWarpData* grace = row;
	return grace->event_flag_id;
}

static uint32_t map_flag(const void* row) {
	const WorldMapPieceData* map = row;
	return map->open_event_flag_id;
}

static bool skip_grace(uint32_t id) {
	if (id == GRACE_PLACEHOLDER || grace_is_boss(id)) return true;

	bool maliketh_defeated = boss_is_defeated(BOSS_MALIKETH);
	
	return maliketh_defeated ? grace_is_royal_capital(id) : grace_is_ashen_capital(id);
}

static bool skip_grace_non_ashen(uint32_t id) {
	if (grace_is_ashen_capital(id))
		return false;

	return true;
}

static int set_flags_from_param(int index, FlagFn get_flag, SkipFn skip) {
	ParamTable* table = param_get_table(index);
	if (table == NULL) { log_msg("param %d not ready", index); return 0; }

	int count = 0;

	for (uint16_t i = 0; i < table->row_count; i++) {
		uint32_t flag_id = get_flag(param_row_data(table, i));

		if (skip != NULL && skip(flag_id))
			continue;

		event_flag_set(flag_id);
		count++;
	}

	return count;
}

static void unlock_initial(void) {
	int graces = set_flags_from_param(PARAM_BONFIRE, grace_flag, skip_grace);
	int maps = set_flags_from_param(PARAM_MAPPIECE, map_flag, NULL);

	// Unlocks change map layer keybinds. Change log number if any further get added
	event_flag_set(WORLD_MAP_UNDERGROUND);
	event_flag_set(WORLD_MAP_DLC);

	log_msg("Graces set: %d, map pieces set: %d, map layers set: 2", graces, maps);

	if (graces > 0 && maps > 0)
		event_flag_set(MOD_FLAG_INITIAL_UNLOCK);
}

static void unlock_ashen_capital(void) {
	if (!boss_is_defeated(BOSS_MALIKETH)) return;

	int graces = set_flags_from_param(PARAM_BONFIRE, grace_flag, skip_grace_non_ashen);

	log_msg("Ashen capital graces set: %d", graces);
}

void unlock_all(void) {
	if (!event_flag_get(MOD_FLAG_INITIAL_UNLOCK)) {
		unlock_initial();
		return;
	}

	unlock_ashen_capital();
}
