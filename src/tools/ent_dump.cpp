// ent_dump: parse a .ENT file with the token-based textcfg parser and print key=value.
// E2E check against real extracted game data.
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include "../game/textcfg.h"

/* Key table extracted from the decompiled ENT parser (FUN_004212c0).
 * Arity = number of value tokens consumed per key occurrence.
 * Flag keys (arity 0) set a boolean; vector keys take 2-4 tokens. */
static const textcfg_key_t ent_keys[] = {
    {"ModName", 1}, {"SlopeModifier", 4}, {"Class", 1},
    {"StayVisibleWhenSeen", 0}, {"NoTeamMarker", 0}, {"RadarSight", 0},
    {"Force", 1}, {"Branch", 1}, {"MaxUnits", 1}, {"DefaultTeam", 1},
    {"Name", 1}, {"Description", 1}, {"BranchSortOrderValue", 1},
    {"MultiplayerScorePerEntity", 1}, {"Button", 1}, {"MinimapImportance", 1},
    {"MoverType", 1}, {"UseAimer", 0}, {"AimerControl", 0},
    {"AimerInXControl", 0}, {"AimerInYControl", 0},
    {"AimerXDegLimits", 2}, {"AimerYDegLimits", 2}, {"StaticFireDir", 3},
    {"Model", 1}, {"WreckModel", 1}, {"DeathChunkModel", 1},
    {"DeathChunkSpeedScale", 1}, {"DeathChunkTimeToLive", 1},
    {"ChildOffset", 3}, {"BarrelOffset", 3}, {"FireOffset", 3},
    {"FireOffsetCount", 1}, {"TurnOffset", 1},
    {"Radius", 1}, {"Height", 1}, {"PivotHeight", 1},
    {"Acceleration", 1}, {"Friction", 1}, {"MaxSpeed", 1},
    {"TurnSpeed", 1}, {"HeadTurnSpeed", 1}, {"SlopeBorder", 1},
    {"ViewRange", 1}, {"ProjectileProtection", 1}, {"EnergyProtection", 1},
    {"Power", 1}, {"FlyingHeight", 1}, {"Stealth", 1}, {"Perception", 1},
    {"AmbientSound", 1}, {"AmbientSoundBaseFrequency", 1},
    {"TurretSoundBaseFrequency", 1}, {"SoundBank", 1},
    {"Healer", 0}, {"APCLoadable", 0}, {"APCButton", 1},
    {"FleshFlag", 0}, {"NoDefaultDeathEffect", 0},
    {"EasterEggAnimalType", 1}, {"Deployable", 0}, {"Tutorial", 0},
    {NULL, 0}
};

static int print_kv(const char *key, const char *val, void *user) {
    (void)user;
    std::printf("%s = %s\n", key, val);
    return 1;
}

int main(int argc, char **argv) {
    if (argc < 2) {
        std::fprintf(stderr, "usage: ent_dump <file.ent>\n");
        return 1;
    }
    FILE *f = std::fopen(argv[1], "rb");
    if (!f) { std::perror(argv[1]); return 1; }
    std::fseek(f, 0, SEEK_END);
    long size = std::ftell(f);
    std::fseek(f, 0, SEEK_SET);
    char *buf = (char *)std::malloc(size + 1);
    if (std::fread(buf, 1, size, f) != (size_t)size) { std::fclose(f); return 1; }
    buf[size] = '\0';
    std::fclose(f);

    int n = textcfg_parse(buf, size, ent_keys, print_kv, nullptr);
    std::printf("--- %d values ---\n", n);
    std::free(buf);
    return 0;
}
