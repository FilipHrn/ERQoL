#include <stdint.h>
#include <stdbool.h>

#include "unlock.h"
#include "core/log.h"
#include "game/param.h"
#include "game/event_flag.h"
#include "game/grace.h"
#include "game/boss.h"
#include "game/world_map.h"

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

static int set_flags_from_param(int index, FlagFn get_flag, SkipFn skip) {
	ParamTable* table = param_get_table(index);
	if (table == NULL) { log_msg("param %d not ready", index); return 0; }

	int count = 0;

	for (uint16_t i = 0; i < table->row_count; i++) {
		uint32_t flag_id = get_flag(param_row_data(table, i));

		if (skip != NULL && skip(flag_id)) {
		#ifdef _DEBUG
			log_msg("skip flag %u", flag_id);
		#endif
			continue;
		}

		event_flag_set(flag_id);
		count++;
	}

	return count;
}

void unlock_all(void) {
	int graces = set_flags_from_param(PARAM_BONFIRE, grace_flag, skip_grace);
	int maps = set_flags_from_param(PARAM_MAPPIECE, map_flag, NULL);

	// Unlocks change map layer keybinds. Change log number if any further get added
	event_flag_set(WORLD_MAP_UNDERGROUND);
	event_flag_set(WORLD_MAP_DLC);

	log_msg("Graces set: %d, map pieces set: %d, map layers set: 2", graces, maps);
}
