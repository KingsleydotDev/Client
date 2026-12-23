#pragma once

namespace jb::bots
{
    struct NamePick
    {
        const char* name;
        int weight;
    };

    struct AttachmentPick
    {
        const char* first;
        const char* second;
        int weight;
    };

    struct WeaponPick
    {
        const char* name;
        int weight;
        bool needsTwoPrimaries;
        AttachmentPick attachments[4];
    };

    struct KillstreakSet
    {
        const char* streaks[3];
    };

    struct LoadoutPool
    {
        const WeaponPick* primaries;
        int primaryCount;
        const WeaponPick* secondaries;
        int secondaryCount;
        const NamePick* lethals;
        int lethalCount;
        const NamePick* equipment;
        int equipmentCount;
        const NamePick* perk1;
        int perk1Count;
        const NamePick* perk2;
        int perk2Count;
        const NamePick* perk3;
        int perk3Count;
        const NamePick* tacticals;
        int tacticalCount;
        const KillstreakSet* killstreakSets;
        int killstreakSetCount;
    };

    struct StreakCost
    {
        const char* name;
        int kills;
    };

    extern const LoadoutPool rusherPool;
    extern const LoadoutPool slayerPool;
    extern const LoadoutPool anchorPool;
    extern const LoadoutPool flankerPool;
    extern const LoadoutPool sniperPool;
    extern const LoadoutPool supportPool;
    extern const LoadoutPool sniperLobbyPool;
    extern const LoadoutPool tuberPool;
    extern const LoadoutPool kniferPool;
    extern const LoadoutPool shotgunnerPool;
    extern const LoadoutPool camperPool;
    extern const LoadoutPool noobPool;
    extern const LoadoutPool tryhardPool;

    extern const NamePick deathstreakPicks[];
    extern const int deathstreakPickCount;

    extern const char* const emptyPerk;
    extern const char* const twoPrimariesPerk;

    extern const StreakCost streakCosts[];
    extern const int streakCostCount;
}
