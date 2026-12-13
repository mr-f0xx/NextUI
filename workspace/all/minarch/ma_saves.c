#include "i18n.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <unistd.h>

#include "ma_internal.h"
#include "ra_integration.h"
#include "notification.h"

#ifdef HAS_SRM
#include "streams/rzip_stream.h"
#include "streams/file_stream.h"
#endif

#include "ma_saves.h"
#include "ma_menu.h"

///////////////////////////////////////

static void formatSavePath(char* work_name, char* filename, const char* suffix) {
	char* tmp = strrchr(work_name, '.');
	if (tmp != NULL && strlen(tmp) > 2 && strlen(tmp) <= 5) {
		tmp[0] = '\0';
	}
	sprintf(filename, "%s/%s%s", core.saves_dir, work_name, suffix);
}

static void SRAM_getPath(char* filename) {
	char work_name[MAX_PATH];

	if (CFG_getSaveFormat() == SAVE_FORMAT_SRM
	 || CFG_getSaveFormat() == SAVE_FORMAT_SRM_UNCOMPRESSED) {
		strcpy(work_name, game.alt_name);
		formatSavePath(work_name, filename, ".srm");
	}
	else if (CFG_getSaveFormat() == SAVE_FORMAT_GEN) {
		strcpy(work_name, game.alt_name);
		formatSavePath(work_name, filename, ".sav");
	}
	else {
		sprintf(filename, "%s/%s.sav", core.saves_dir, game.alt_name);
	}

	LOG_info("SRAM_getPath %s\n", filename);
}

void SRAM_read(void) {
	size_t sram_size = core.get_memory_size(RETRO_MEMORY_SAVE_RAM);
	if (!sram_size) return;

	char filename[MAX_PATH];
	SRAM_getPath(filename);
	printf("sav path (read): %s\n", filename);

	void* sram = core.get_memory_data(RETRO_MEMORY_SAVE_RAM);

#ifdef HAS_SRM
	rzipstream_t* sram_file = rzipstream_open(filename, RETRO_VFS_FILE_ACCESS_READ);
	if(!sram_file) return;

	if (!sram || rzipstream_read(sram_file, sram, sram_size) < 0)
		LOG_error("rzipstream: Error reading SRAM data\n");

	rzipstream_close(sram_file);
#else
	FILE *sram_file = fopen(filename, "r");
	if (!sram_file) return;
	if (!sram || !fread(sram, 1, sram_size, sram_file)) {
		LOG_error("Error reading SRAM data\n");
	}
	fclose(sram_file);
#endif
}

void SRAM_write(void) {
	size_t sram_size = core.get_memory_size(RETRO_MEMORY_SAVE_RAM);
	if (!sram_size) return;

	char filename[MAX_PATH];
	SRAM_getPath(filename);
	printf("sav path (write): %s\n", filename);

	void *sram = core.get_memory_data(RETRO_MEMORY_SAVE_RAM);

#ifdef HAS_SRM
	if (CFG_getSaveFormat() == SAVE_FORMAT_SRM) {
		if(!rzipstream_write_file(filename, sram, sram_size))
			LOG_error("rzipstream: Error writing SRAM data to file\n");
	}
	else {
		if(!filestream_write_file(filename, sram, sram_size))
			LOG_error("filestream: Error writing SRAM data to file\n");
	}
#else
	FILE *sram_file = fopen(filename, "w");
	if (!sram_file) {
		LOG_error("Error opening SRAM file: %s\n", strerror(errno));
		return;
	}
	if (!sram || sram_size != fwrite(sram, 1, sram_size, sram_file)) {
		LOG_error("Error writing SRAM data to file\n");
	}
	fclose(sram_file);
#endif
	sync();
}

///////////////////////////////////////

static void RTC_getPath(char* filename) {
	sprintf(filename, "%s/%s.rtc", core.saves_dir, game.alt_name);
}
void RTC_read(void) {
	size_t rtc_size = core.get_memory_size(RETRO_MEMORY_RTC);
	if (!rtc_size) return;

	char filename[MAX_PATH];
	RTC_getPath(filename);
	printf("rtc path (read): %s\n", filename);

	FILE *rtc_file = fopen(filename, "r");
	if (!rtc_file) return;

	void* rtc = core.get_memory_data(RETRO_MEMORY_RTC);

	if (!rtc || !fread(rtc, 1, rtc_size, rtc_file)) {
		LOG_error("Error reading RTC data\n");
	}

	fclose(rtc_file);
}
void RTC_write(void) {
	size_t rtc_size = core.get_memory_size(RETRO_MEMORY_RTC);
	if (!rtc_size) return;

	char filename[MAX_PATH];
	RTC_getPath(filename);
	printf("rtc path (write) size(%u): %s\n", rtc_size, filename);

	FILE *rtc_file = fopen(filename, "w");
	if (!rtc_file) {
		LOG_error("Error opening RTC file: %s\n", strerror(errno));
		return;
	}

	void *rtc = core.get_memory_data(RETRO_MEMORY_RTC);

	if (!rtc || rtc_size != fwrite(rtc, 1, rtc_size, rtc_file)) {
		LOG_error("Error writing RTC data to file\n");
	}

	fclose(rtc_file);

	sync();
}

///////////////////////////////////////

int state_slot = 0;

void State_getPath(char* filename) {
	char work_name[MAX_PATH];

	// This is only here for compatibility with older versions of minarch,
	// should probably be removed at some point in the future.
	if (CFG_getStateFormat() == STATE_FORMAT_SRM_EXTRADOT
	 || CFG_getStateFormat() == STATE_FORMAT_SRM_UNCOMRESSED_EXTRADOT) {
		strcpy(work_name, game.alt_name);
		char* tmp = strrchr(work_name, '.');
		if (tmp != NULL && strlen(tmp) > 2 && strlen(tmp) <= 5) {
			tmp[0] = '\0';
		}

		if(state_slot == AUTO_RESUME_SLOT)
			sprintf(filename, "%s/%s.state.auto", core.states_dir, work_name);
		else
			sprintf(filename, "%s/%s.state.%i", core.states_dir, work_name, state_slot);
	}
	else if (CFG_getStateFormat() == STATE_FORMAT_SRM
	 	  || CFG_getStateFormat() == STATE_FORMAT_SRM_UNCOMRESSED) {
		strcpy(work_name, game.alt_name);
		char* tmp = strrchr(work_name, '.');
		if (tmp != NULL && strlen(tmp) > 2 && strlen(tmp) <= 5) {
			tmp[0] = '\0';
		}

		if(state_slot == AUTO_RESUME_SLOT)
			sprintf(filename, "%s/%s.state.auto", core.states_dir, work_name);
		else if(state_slot == 0)
			sprintf(filename, "%s/%s.state", core.states_dir, work_name);
		else
			sprintf(filename, "%s/%s.state%i", core.states_dir, work_name, state_slot);
	}
	else {
		sprintf(filename, "%s/%s.st%i", core.states_dir, game.alt_name, state_slot);
	}
}

#define RASTATE_HEADER_SIZE 16
int State_read(void) { // from picoarch
	// Block load states in RetroAchievements hardcore mode
	if (RA_isHardcoreModeActive()) {
		LOG_info("State load blocked - hardcore mode active\n");
		Notification_push(NOTIFICATION_ACHIEVEMENT, TR("Load states disabled in Hardcore mode", "Chargement des états désactivé en mode Hardcore"), NULL);
		return 0;
	}

	int success = 0;
	size_t state_size = core.serialize_size();
	if (!state_size) return 0;

	int was_ff = fast_forward;
	fast_forward = 0;
#ifdef HAS_SRM
	rzipstream_t *state_rzfile = NULL;
#else
	FILE *state_file = NULL;
#endif
	void *state = calloc(1, state_size);
	if (!state) {
		LOG_error("Couldn't allocate memory for state\n");
		goto error;
	}

	char filename[MAX_PATH];
	State_getPath(filename);

	uint8_t rastate_header[RASTATE_HEADER_SIZE] = {0};

#ifdef HAS_SRM
	state_rzfile = rzipstream_open(filename, RETRO_VFS_FILE_ACCESS_READ);
	if(!state_rzfile) {
	  if (state_slot!=8) { // st8 is a default state in MiniUI and may not exist, that's okay
		LOG_error("Error opening state file: %s (%s)\n", filename, strerror(errno));
	  }
	  goto error;
	}
	if (rzipstream_read(state_rzfile, rastate_header, RASTATE_HEADER_SIZE) < RASTATE_HEADER_SIZE) {
	  LOG_error("Error reading rastate header from file: %s (%s)\n", filename, strerror(errno));
	  goto error;
	}

	if (memcmp(rastate_header, "RASTATE", 7) != 0) {
	  // This file only contains raw core state data
	  rzipstream_rewind(state_rzfile);
	}
	// No need to parse the header any further
	// (we only need MEM section which will always be the first one)

	// some cores report the wrong serialize size initially for some games, eg. mgba: Wario Land 4
	// so we allow a size mismatch as long as the actual size fits in the buffer we've allocated
    int64_t bytes_read = rzipstream_read(state_rzfile, state, state_size);
    if (bytes_read <= 0 || (state_slot == AUTO_RESUME_SLOT && (uint64_t)bytes_read != state_size)) {
        LOG_error("Incomplete or unreadable state: %s\n", filename);
        goto error;
    }

	if (!core.unserialize(state, state_size)) {
	  LOG_error("Error restoring save state: %s\n", filename);
	  goto error;
	}
	success = 1;

error:
	if (state) free(state);
	if (state_rzfile) rzipstream_close(state_rzfile);
#else
	state_file = fopen(filename, "rb");
	if (!state_file) {
		if (state_slot!=8) { // st8 is a default state in MiniUI and may not exist, that's okay
			LOG_error("Error opening state file: %s (%s)\n", filename, strerror(errno));
		}
		goto error;
	}

	if (fread(rastate_header, 1, RASTATE_HEADER_SIZE, state_file) < RASTATE_HEADER_SIZE) {
		LOG_error("Error reading rastate header from file: %s (%s)\n", filename, strerror(errno));
		goto error;
	}

	if (memcmp(rastate_header, "RASTATE", 7) != 0) {
	  // This file only contains raw core state data; rewind
	  fseek(state_file, 0, SEEK_SET);
	}

	// some cores report the wrong serialize size initially for some games, eg. mgba: Wario Land 4
	// so we allow a size mismatch as long as the actual size fits in the buffer we've allocated
    size_t bytes_read = fread(state, 1, state_size, state_file);
    if (ferror(state_file) || bytes_read == 0 || (state_slot == AUTO_RESUME_SLOT && bytes_read != state_size)) {
        LOG_error("Incomplete or unreadable state: %s\n", filename);
        goto error;
    }

	if (!core.unserialize(state, state_size)) {
		LOG_error("Error restoring save state: %s\n", filename);
		goto error;
	}
	success = 1;

error:
	if (state) free(state);
	if (state_file) fclose(state_file);
#endif
	fast_forward = was_ff;
	return success;
}

int State_write(void) {
	if (RA_isHardcoreModeActive()) {
		LOG_info("State save blocked - hardcore mode active\n");
		Notification_push(NOTIFICATION_ACHIEVEMENT, TR("Save states disabled in Hardcore mode", "Sauvegarde des états désactivée en mode Hardcore"), NULL);
		return 0;
	}

	size_t state_size = core.serialize_size();
	if (!state_size) return 0;
	int was_ff = fast_forward;
	fast_forward = 0;
	int success = 0;
	void *state = calloc(1, state_size);
	char filename[MAX_PATH], temporary[MAX_PATH + 32];
	temporary[0] = '\0';
	if (!state || !core.serialize(state, state_size)) goto done;
	State_getPath(filename);
	if (snprintf(temporary, sizeof(temporary), "%s.tmp", filename) >= (int)sizeof(temporary)) {
		temporary[0] = '\0';
		goto done;
	}
#ifdef HAS_SRM
	if (CFG_getStateFormat() == STATE_FORMAT_SRM || CFG_getStateFormat() == STATE_FORMAT_SRM_EXTRADOT)
		success = rzipstream_write_file(temporary, state, state_size);
	else
		success = filestream_write_file(temporary, state, state_size);
#else
	FILE *file = fopen(temporary, "wb");
	if (file) {
		success = fwrite(state, 1, state_size, file) == state_size;
		if (fclose(file) != 0) success = 0;
	}
#endif
	/* Only replace an existing state after the new file was written successfully. */
	if (success && rename(temporary, filename) != 0) success = 0;
	if (!success) unlink(temporary);
	done:
	free(state);
	if (success) sync();
	fast_forward = was_ff;
	return success;
}

int State_autosave(void) {
	int last_state_slot = state_slot;
	state_slot = AUTO_RESUME_SLOT;
	int success = State_write();
	state_slot = last_state_slot;
	return success;
}

/* Slots 0-7 are manual; slot 9 is the automatic state. Slot 8 is a
 * bundled default state and must not be treated as a user save. */
int State_findLatest(void) {
	int original = state_slot;
	int newest = -1;
	time_t latest = 0;
	long latest_ns = 0;
	for (int slot = 0; slot <= AUTO_RESUME_SLOT; ++slot) {
		if (slot == 8) continue;
		state_slot = slot;
		char filename[MAX_PATH];
		struct stat st;
		State_getPath(filename);
		if (stat(filename, &st) != 0 || !S_ISREG(st.st_mode) || st.st_size <= 0) continue;
#if defined(__APPLE__)
		long ns = st.st_mtimespec.tv_nsec;
#else
		long ns = st.st_mtim.tv_nsec;
#endif
		if (newest < 0 || st.st_mtime > latest || (st.st_mtime == latest && ns > latest_ns)) {
			newest = slot;
			latest = st.st_mtime;
			latest_ns = ns;
		}
	}
	state_slot = original;
	return newest;
}

void State_resume(void) {
	if (!exists(RESUME_SLOT_PATH)) return;

	int last_state_slot = state_slot;
	state_slot = getInt(RESUME_SLOT_PATH);
	unlink(RESUME_SLOT_PATH);
    int automatic_load = state_slot == AUTO_RESUME_SLOT;
	if (state_slot == 8 && CFG_getAutoState() && !RA_isHardcoreModeActive()) {
		int latest = State_findLatest();
		if (latest >= 0) { state_slot = latest; automatic_load = 1; }
	}
    if (RA_isHardcoreModeActive()) {
        state_slot = last_state_slot;
        return;
    }
	Menu_restoreDiscForSlot(state_slot);
	int loaded = State_read();
	state_slot = last_state_slot;
	if (loaded) Rewind_on_state_change();
    else if (automatic_load) {
        // A failed unserialize can leave a core partially modified. Start it
        // cleanly and keep the previous automatic state for troubleshooting.
        LOG_warn("Automatic state load failed; starting the game fresh\n");
        if (core.reset) core.reset();
        skip_auto_state_on_quit = 1;
        Notification_push(NOTIFICATION_ACHIEVEMENT, TR("Auto-load failed; starting fresh", "Chargement auto impossible ; démarrage normal"), NULL);
    }
}
