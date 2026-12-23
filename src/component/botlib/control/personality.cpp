#include "component/botlib/control/personality.hpp"
#include "component/botlib/control/loadouttable.hpp"
#include "component/botlib/control/state.hpp"

namespace jb::bots
{
    struct PersonalityRoll
    {
        static constexpr float wobbleRateMin    = 0.6f;
        static constexpr float wobbleRateMax    = 1.5f;
        static constexpr float turnShareMin     = 0.12f;
        static constexpr float turnShareMax     = 0.28f;
        static constexpr float turnRateScaleMin = 0.8f;
        static constexpr float turnRateScaleMax = 1.2f;
    };

    struct TraitBand
    {
        int min;
        int max;
    };

    struct ArchetypeDef
    {
        const char* name;
        int weight;
        TraitBand aggression;
        TraitBand caution;
        TraitBand objectiveDrive;
        TraitBand teamplay;
        TraitBand tricks;
        TraitBand grenadeHabit;
        TraitBand focus;
        TraitBand sightDiscipline;
        TraitBand sprintPercent;
        float hipScaleMin;
        float hipScaleMax;
        int quickscopePercent;
        float closeRange;
        float farRange;
        const LoadoutPool* pool;
    };


    static const ArchetypeDef archetypeTable[ArchetypeCount] = {
        { "rusher", 22,
          { 70, 95 }, { 5, 30 }, { 30, 60 }, { 20, 50 }, { 40, 90 }, { 30, 70 }, { 30, 60 }, { 20, 50 },
          { 55, 72 }, 1.1f, 1.5f, 0, 250.0f, 800.0f, &rusherPool },
        { "slayer", 28,
          { 45, 75 }, { 25, 55 }, { 30, 60 }, { 30, 60 }, { 20, 60 }, { 30, 70 }, { 45, 75 }, { 40, 70 },
          { 35, 55 }, 0.7f, 1.2f, 0, 400.0f, 1200.0f, &slayerPool },
        { "anchor", 14,
          { 15, 40 }, { 65, 95 }, { 50, 85 }, { 40, 70 }, { 5, 30 }, { 40, 80 }, { 60, 90 }, { 55, 85 },
          { 20, 38 }, 0.6f, 1.0f, 0, 500.0f, 1600.0f, &anchorPool },
        { "flanker", 12,
          { 55, 85 }, { 35, 65 }, { 20, 50 }, { 10, 40 }, { 30, 70 }, { 20, 50 }, { 40, 70 }, { 40, 70 },
          { 45, 62 }, 0.9f, 1.4f, 0, 300.0f, 1000.0f, &flankerPool },
        { "sniper", 16,
          { 20, 50 }, { 55, 90 }, { 15, 45 }, { 15, 45 }, { 20, 60 }, { 20, 50 }, { 60, 90 }, { 60, 90 },
          { 40, 58 }, 0.8f, 1.2f, 100, 500.0f, 2000.0f, &sniperPool },
        { "support", 8,
          { 25, 55 }, { 40, 70 }, { 55, 90 }, { 70, 100 }, { 10, 40 }, { 50, 90 }, { 40, 70 }, { 40, 70 },
          { 22, 42 }, 0.6f, 1.0f, 0, 500.0f, 1600.0f, &supportPool },
        { "tuber", 6,
          { 40, 70 }, { 30, 60 }, { 20, 50 }, { 20, 50 }, { 10, 40 }, { 70, 100 }, { 40, 70 }, { 30, 60 },
          { 35, 55 }, 0.8f, 1.1f, 0, 350.0f, 1400.0f, &tuberPool },
        { "knifer", 6,
          { 85, 100 }, { 0, 15 }, { 20, 50 }, { 10, 40 }, { 50, 90 }, { 30, 70 }, { 50, 80 }, { 20, 50 },
          { 85, 95 }, 1.5f, 1.5f, 0, 0.0f, 60.0f, &kniferPool },
        { "shotgunner", 6,
          { 70, 95 }, { 5, 30 }, { 30, 60 }, { 20, 50 }, { 40, 80 }, { 30, 70 }, { 30, 60 }, { 20, 50 },
          { 55, 72 }, 1.2f, 1.5f, 0, 80.0f, 350.0f, &shotgunnerPool },
        { "camper", 6,
          { 5, 25 }, { 80, 100 }, { 30, 60 }, { 30, 60 }, { 0, 20 }, { 40, 70 }, { 70, 95 }, { 70, 95 },
          { 10, 25 }, 0.6f, 0.9f, 0, 500.0f, 1800.0f, &camperPool },
        { "noob", 8,
          { 40, 80 }, { 10, 50 }, { 10, 60 }, { 10, 50 }, { 0, 10 }, { 10, 50 }, { 10, 40 }, { 5, 30 },
          { 40, 70 }, 1.0f, 1.6f, 0, 150.0f, 900.0f, &noobPool },
        { "tryhard", 6,
          { 75, 100 }, { 15, 40 }, { 30, 70 }, { 20, 50 }, { 85, 100 }, { 50, 90 }, { 60, 90 }, { 60, 90 },
          { 45, 65 }, 0.9f, 1.3f, 0, 250.0f, 900.0f, &tryhardPool },
    };


    const char* ArchetypeName(int archetype)
    {
        if (archetype < 0 || archetype >= ArchetypeCount)
        {
            return "?";
        }
        return archetypeTable[archetype].name;
    }


    static int RollBand(const TraitBand& band)
    {
        return IrandMs(band.min, band.max);
    }


    static const NamePick& DrawName(const NamePick* picks, int count)
    {
        int total = 0;
        for (int i = 0; i < count; ++i)
        {
            total += picks[i].weight;
        }
        int roll = static_cast<int>(NextRand() % static_cast<unsigned int>(total > 0 ? total : 1));
        for (int i = 0; i < count; ++i)
        {
            roll -= picks[i].weight;
            if (roll < 0)
            {
                return picks[i];
            }
        }
        return picks[count - 1];
    }


    static const WeaponPick& DrawWeapon(const WeaponPick* picks, int count)
    {
        int total = 0;
        for (int i = 0; i < count; ++i)
        {
            total += picks[i].weight;
        }
        int roll = static_cast<int>(NextRand() % static_cast<unsigned int>(total > 0 ? total : 1));
        for (int i = 0; i < count; ++i)
        {
            roll -= picks[i].weight;
            if (roll < 0)
            {
                return picks[i];
            }
        }
        return picks[count - 1];
    }


    static void DrawAttachments(const WeaponPick& weapon, const char** first, const char** second)
    {
        *first = "none";
        *second = "none";
        int count = 0;
        int total = 0;
        while (count < 4 && weapon.attachments[count].first)
        {
            total += weapon.attachments[count].weight;
            ++count;
        }
        if (count == 0)
        {
            return;
        }
        int roll = static_cast<int>(NextRand() % static_cast<unsigned int>(total > 0 ? total : 1));
        const AttachmentPick* pick = &weapon.attachments[count - 1];
        for (int i = 0; i < count; ++i)
        {
            roll -= weapon.attachments[i].weight;
            if (roll < 0)
            {
                pick = &weapon.attachments[i];
                break;
            }
        }
        *first = pick->first;
        *second = pick->second;
    }


    static void RollLoadout(const LoadoutPool& pool, Loadout* out)
    {
        const WeaponPick& primary = DrawWeapon(pool.primaries, pool.primaryCount);
        out->primary = primary.name;
        DrawAttachments(primary, &out->primaryAttachment, &out->primaryAttachment2);

        const WeaponPick& secondary = DrawWeapon(pool.secondaries, pool.secondaryCount);
        out->secondary = secondary.name;
        DrawAttachments(secondary, &out->secondaryAttachment, &out->secondaryAttachment2);

        out->lethal = DrawName(pool.lethals, pool.lethalCount).name;
        out->equipment = DrawName(pool.equipment, pool.equipmentCount).name;
        out->perk1 = DrawName(pool.perk1, pool.perk1Count).name;
        out->perk2 = DrawName(pool.perk2, pool.perk2Count).name;
        if (secondary.needsTwoPrimaries)
        {
            out->perk2 = twoPrimariesPerk;
        }
        out->perk3 = DrawName(pool.perk3, pool.perk3Count).name;
        out->deathstreak = DrawName(deathstreakPicks, deathstreakPickCount).name;
        out->tactical = DrawName(pool.tacticals, pool.tacticalCount).name;

        const KillstreakSet& streaks = pool.killstreakSets[NextRand() % static_cast<unsigned int>(pool.killstreakSetCount)];
        out->killstreaks[0] = streaks.streaks[0];
        out->killstreaks[1] = streaks.streaks[1];
        out->killstreaks[2] = streaks.streaks[2];
    }


    static int SettingStamp()
    {
        return tuning.botClass + tuning.sniperLobby * 1000;
    }


    bool PersonalitySettingChanged(int clientNum)
    {
        return bots[clientNum].personalitySettingSeen != SettingStamp();
    }


    void RollPersonality(int clientNum)
    {
        BotState& bot = bots[clientNum];
        bot.personalitySettingSeen = SettingStamp();

        const bool sniperLobby = tuning.sniperLobby != 0;
        int archetype = ArchetypeSniper;
        if (!sniperLobby)
        {
            const int forced = tuning.botClass;
            if (forced >= 1 && forced <= ArchetypeCount)
            {
                archetype = forced - 1;
            }
            else
            {
                int totalWeight = 0;
                for (const ArchetypeDef& def : archetypeTable)
                {
                    totalWeight += def.weight;
                }
                int roll = static_cast<int>(NextRand() % static_cast<unsigned int>(totalWeight));
                archetype = ArchetypeCount - 1;
                for (int k = 0; k < ArchetypeCount; ++k)
                {
                    roll -= archetypeTable[k].weight;
                    if (roll < 0)
                    {
                        archetype = k;
                        break;
                    }
                }
            }
        }

        const ArchetypeDef& def = archetypeTable[archetype];
        Personality& p = bot.personality;
        p.archetype = archetype;
        p.aggression = RollBand(def.aggression);
        p.caution = RollBand(def.caution);
        p.objectiveDrive = RollBand(def.objectiveDrive);
        p.teamplay = RollBand(def.teamplay);
        p.tricks = RollBand(def.tricks);
        p.grenadeHabit = RollBand(def.grenadeHabit);
        p.focus = RollBand(def.focus);
        p.sightDiscipline = RollBand(def.sightDiscipline);
        p.sprintPercent = RollBand(def.sprintPercent);
        p.hipScale = Flrand(def.hipScaleMin, def.hipScaleMax);
        p.closeRange = def.closeRange;
        p.farRange = def.farRange;
        p.wobblePhase = Flrand(0.0f, 6.2831853f);
        p.wobbleYawRate = Flrand(PersonalityRoll::wobbleRateMin, PersonalityRoll::wobbleRateMax);
        p.wobblePitchRate = Flrand(PersonalityRoll::wobbleRateMin, PersonalityRoll::wobbleRateMax);
        p.turnShare = Flrand(PersonalityRoll::turnShareMin, PersonalityRoll::turnShareMax);
        p.turnRateScale = Flrand(PersonalityRoll::turnRateScaleMin, PersonalityRoll::turnRateScaleMax);
        p.isTuber = archetype == ArchetypeTuber;
        p.isMeleeOnly = archetype == ArchetypeKnifer;
        p.isNoob = archetype == ArchetypeNoob;
        p.holdsSecondary = archetype == ArchetypeKnifer || archetype == ArchetypeShotgunner;

        p.isQuickscoper = RollPercent(def.quickscopePercent);

        if (p.isQuickscoper)
        {
            p.aggression = IrandMs(55, 90);
            p.caution = IrandMs(15, 45);
            p.tricks = IrandMs(60, 100);
            p.sprintPercent = IrandMs(45, 62);
        }

        if (sniperLobby)
        {
            p.isQuickscoper = true;
            p.aggression = IrandMs(60, 95);
            p.caution = IrandMs(10, 40);
            p.tricks = IrandMs(70, 100);
            p.sprintPercent = IrandMs(45, 62);
            RollLoadout(sniperLobbyPool, &bot.loadout);
        }
        else
        {
            RollLoadout(*def.pool, &bot.loadout);
        }

        p.grenadesPerLife = 1 + p.grenadeHabit / 35;
        if (sniperLobby)
        {
            p.isTuber = false;
            p.isMeleeOnly = false;
            p.holdsSecondary = false;
            p.isNoob = false;
        }
        bot.basePersonality = p;
        bot.hasBasePersonality = true;

        BotLog("personality client %d %s%s agg %d cau %d obj %d team %d tricks %d nade %d focus %d sight %d sprint %d hip %.2f loadout %s/%s/%s %s/%s/%s %s %s %s %s %s %s %s streaks %s %s %s",
            clientNum, def.name, p.isQuickscoper ? " quickscoper" : "",
            p.aggression, p.caution, p.objectiveDrive, p.teamplay, p.tricks, p.grenadeHabit, p.focus,
            p.sightDiscipline, p.sprintPercent, p.hipScale,
            bot.loadout.primary, bot.loadout.primaryAttachment, bot.loadout.primaryAttachment2,
            bot.loadout.secondary, bot.loadout.secondaryAttachment, bot.loadout.secondaryAttachment2,
            bot.loadout.lethal, bot.loadout.equipment, bot.loadout.perk1, bot.loadout.perk2, bot.loadout.perk3,
            bot.loadout.deathstreak, bot.loadout.tactical,
            bot.loadout.killstreaks[0], bot.loadout.killstreaks[1], bot.loadout.killstreaks[2]);
    }


    void RerollLoadout(int clientNum)
    {
        BotState& bot = bots[clientNum];
        const char* keptStreaks[3] = { bot.loadout.killstreaks[0], bot.loadout.killstreaks[1], bot.loadout.killstreaks[2] };
        if (tuning.sniperLobby != 0)
        {
            RollLoadout(sniperLobbyPool, &bot.loadout);
        }
        else
        {
            RollLoadout(*archetypeTable[bot.personality.archetype].pool, &bot.loadout);
        }
        for (int i = 0; i < 3; ++i)
        {
            bot.loadout.killstreaks[i] = keptStreaks[i];
        }
        BotLog("class client %d changes to %s/%s/%s %s/%s/%s %s %s %s %s %s", clientNum, bot.loadout.primary,
            bot.loadout.primaryAttachment, bot.loadout.primaryAttachment2, bot.loadout.secondary,
            bot.loadout.secondaryAttachment, bot.loadout.secondaryAttachment2, bot.loadout.lethal,
            bot.loadout.equipment, bot.loadout.perk1, bot.loadout.perk2, bot.loadout.perk3);
    }
}
