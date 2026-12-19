/* save.c: the save file. Plain text, one "name value" per line, so it is easy to read and edit by hand. */
#include <stdio.h>
#include <string.h>
#include "ug.h"

Save sv;
static struct { const char *name; int *v; } fields[] = {
    {"cigs", &sv.cigs}, {"upgrades", &sv.upgrades}, {"lupe", &sv.lupe}, {"lost_found", &sv.lost_found},
    {"lost_returned", &sv.lost_returned}, {"momo_dead", &sv.momo_dead}, {"ribbon_given", &sv.ribbon_given},
    {"intro_seen", &sv.intro_seen}, {"smoke_egg", &sv.smoke_egg}, {"runs", &sv.runs}, {"best_floor", &sv.best_floor},
    {"kills", &sv.kills}, {"best_kills", &sv.best_kills},
    {"greg", &sv.greg}, {"foreman_dead", &sv.foreman_dead}, {"greg_thanks", &sv.greg_thanks},
    {"merc", &sv.merc}, {"chief_dead", &sv.chief_dead}, {"merc_thanks", &sv.merc_thanks}, {"night_on", &sv.night_on},
    {"sammy", &sv.sammy}, {"ataman_dead", &sv.ataman_dead}, {"sammy_thanks", &sv.sammy_thanks},
    {"anna", &sv.anna}, {"chair_dead", &sv.chair_dead}, {"anna_thanks", &sv.anna_thanks}, {"ending_seen", &sv.ending_seen},
    {"card_given", &sv.card_given}, {"lamp_col", &sv.lamp_col}, {"night_shift", &sv.night_shift}, {"ns_clear", &sv.ns_clear},
    {"best_time0", &sv.best_time[0]}, {"best_time1", &sv.best_time[1]}, {"best_time2", &sv.best_time[2]}, {"best_time3", &sv.best_time[3]}, {"best_time4", &sv.best_time[4]}, {"scenes", &sv.scenes}, {0, 0} };

void save_load(void) {
    memset(&sv, 0, sizeof sv);
    FILE *f = fopen(plat_save_path(), "r"); if (!f) return;
    char name[32]; int v;
    while (fscanf(f, "%31s %d", name, &v) == 2)
        for (int i = 0; fields[i].name; i++) if (!strcmp(fields[i].name, name)) *fields[i].v = v;
    fclose(f);
}
void save_write(void) {
    if (ug_replay >= 0) return;                                             /* replaying a scene for the launcher: hands off the save */
    FILE *f = fopen(plat_save_path(), "w"); if (!f) return;
    for (int i = 0; fields[i].name; i++) fprintf(f, "%s %d\n", fields[i].name, *fields[i].v);
    fclose(f);
}
