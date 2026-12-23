#pragma once

namespace jb::bots
{
    enum Gametype
    {
        GametypeUnknown = 0,
        GametypeDm,
        GametypeWar,
        GametypeDom,
        GametypeSd,
        GametypeSab,
        GametypeCtf,
        GametypeKoth,
        GametypeDd,
        GametypeOneflag,
        GametypeArena,
        GametypeGtnw,
        GametypeVip,
        GametypeVs,
        GametypeCount,
    };

    enum ObjectiveRole
    {
        RoleNone = 0,
        RoleCapture,
        RoleDefend,
        RolePlant,
        RoleDefuse,
        RolePickup,
        RoleEscort,
        RoleKill,
        RoleCrate,
        RoleCount,
    };

    struct ObjectivePoint
    {
        int slot;
        int role;
        char label;
        bool isFlag;
        bool isOwn;
        float origin[3];
        int carrier;
        int node;
        int trigger;
    };

    void RefreshObjectives();
    void ForgetObjectives();

    Gametype CurrentGametype();
    const char* GametypeName();
    const char* RoleName(int role);

    bool IsObjectiveMode();
    bool IsTeamBased();
    bool IsBombMode();

    int ObjectiveCount(int team);
    const ObjectivePoint& ObjectiveAt(int team, int index);
    const ObjectivePoint* FindObjective(int team, int slot);
    const ObjectivePoint* CarriedObjective(int team, int clientNum);
    bool TryGetCompassCarrier(int team, int clientNum, float* outFeet);
    bool HasSingleBomb(int team);
    bool TryGetHomeBase(int team, float* out);

    bool IsInsideUseTrigger(int trigger, const float* feet);
    bool TryGetUseTriggerCentre(int trigger, float* out);
    int UseTriggerNode(int trigger);
}
