#pragma once

#include "component/botlib/core.hpp"

#include <cstdint>
#include <cstddef>
#include <cstdio>
#include <cstring>

namespace jb
{
    enum Contents : int
    {
        contentsSolid = 0x1,
        contentsFoliage = 0x2,
        contentsGlass = 0x10,
        contentsMissileClip = 0x80,
        contentsAiNoSight = 0x1000,
        contentsPlayerClip = 0x10000,
        turretUsableBit = 0x200000,
        contentsMantle = 0x1000000,
    };

    enum ContentMask : int
    {
        maskWorldOnly = 0x806831,
        maskSight = maskWorldOnly | contentsFoliage | contentsAiNoSight,
        maskSightThroughGlass = maskSight & ~contentsGlass,
        maskPlayerSolidNoBodies = 0x810011,
    };

    enum SurfaceFlag : int
    {
        surfaceSky = 0x4,
        surfLadder = 0x8,
        surfMantle = 0x2000000,
    };

    constexpr int maxBulletPenetrations = 10;

    constexpr float bulletSurfaceDepth = 1.0f;

    constexpr float bulletAdvanceThroughSurface = 0.135f;

    constexpr float bulletAdvancePastExit = 0.01f;

    struct IgnoreEntParams
    {
        int baseEntity;
        int parentEntity;
        bool ignoreSelf;
        bool ignoreParent;
        bool ignoreSiblings;
        bool ignoreChildren;
    };
    static_assert(sizeof(IgnoreEntParams) == 12);

    enum TraceHitType : int
    {
        traceHitTypeNone = 0,
        traceHitTypeEntity = 1,
    };

    struct trace_t
    {
        float fraction;
        float normal[3];
        int surfaceFlags;
        int contents;
        const char* material;
        int hitType;
        unsigned short hitId;
        unsigned short modelIndex;
        unsigned short partName;
        unsigned short partGroup;
        bool allsolid;
        bool startsolid;
        bool walkable;
    };
    static_assert(offsetof(trace_t, surfaceFlags) == 0x10);
    static_assert(offsetof(trace_t, contents) == 0x14);
    static_assert(offsetof(trace_t, material) == 0x18);
    static_assert(offsetof(trace_t, hitType) == 0x1C);
    static_assert(offsetof(trace_t, hitId) == 0x20);
    static_assert(offsetof(trace_t, allsolid) == 0x28);
    static_assert(offsetof(trace_t, startsolid) == 0x29);
    static_assert(offsetof(trace_t, walkable) == 0x2A);
    static_assert(sizeof(trace_t) == 0x2C);

    struct cplane_s
    {
        float normal[3];
        float dist;
        unsigned char type;
        unsigned char pad[3];
    };
    static_assert(sizeof(cplane_s) == 20);

    struct cbrushside_t
    {
        cplane_s* plane;
        unsigned int materialNum;
        short firstAdjacentSideOffset;
        unsigned char edgeCount;
        char pad;
    };
    static_assert(offsetof(cbrushside_t, materialNum) == 4);
    static_assert(sizeof(cbrushside_t) == 12);

    struct cbrush_t
    {
        float mins[3];
        int contents;
        float maxs[3];
        int numsides;
        cbrushside_t* sides;
        short axialMaterialNum[2][3];
        char pad[32];
    };
    static_assert(offsetof(cbrush_t, contents) == 0xC);
    static_assert(offsetof(cbrush_t, maxs) == 0x10);
    static_assert(offsetof(cbrush_t, numsides) == 0x1C);
    static_assert(offsetof(cbrush_t, sides) == 0x20);
    static_assert(offsetof(cbrush_t, axialMaterialNum) == 0x24);
    static_assert(sizeof(cbrush_t) == 80);

    struct ClipMaterial
    {
        char name[64];
        int surfaceFlags;
        int contents;
    };
    static_assert(offsetof(ClipMaterial, surfaceFlags) == 64);
    static_assert(sizeof(ClipMaterial) == 72);

    struct cLeafBrushNode_s
    {
        unsigned char axis;
        char pad0;
        short leafBrushCount;
        int contents;
        union
        {
            const unsigned short* brushes;
            float dist;
        };
        float range;
        unsigned short childOffset[2];
    };
    static_assert(offsetof(cLeafBrushNode_s, leafBrushCount) == 2);
    static_assert(offsetof(cLeafBrushNode_s, brushes) == 8);
    static_assert(offsetof(cLeafBrushNode_s, childOffset) == 16);
    static_assert(sizeof(cLeafBrushNode_s) == 20);

    struct cmodel_t
    {
        char pad0[64];
        int leafBrushNode;
        char pad1[4];
    };
    static_assert(sizeof(cmodel_t) == 72);

    struct MapEnts
    {
        const char* name;
        const char* entityString;
        int numEntityChars;
    };

    struct clipMap_t
    {
        const char* name;
        int isInUse;
        int planeCount;
        cplane_s* planes;
        unsigned int numStaticModels;
        void* staticModelList;
        unsigned int numMaterials;
        ClipMaterial* materials;
        unsigned int numBrushSides;
        cbrushside_t* brushsides;
        char pad0[0x18];
        unsigned int leafbrushNodesCount;
        cLeafBrushNode_s* leafbrushNodes;
        char pad1[0x4C];
        unsigned int numSubModels;
        cmodel_t* cmodels;
        unsigned short numBrushes;
        unsigned short pad2;
        cbrush_t* brushes;
        char pad3[0x10];
        MapEnts* mapEnts;
        char pad4[0x8C];
    };
    static_assert(offsetof(clipMap_t, planes) == 0xC);
    static_assert(offsetof(clipMap_t, numStaticModels) == 0x10);
    static_assert(offsetof(clipMap_t, numMaterials) == 0x18);
    static_assert(offsetof(clipMap_t, materials) == 0x1C);
    static_assert(offsetof(clipMap_t, brushsides) == 0x24);
    static_assert(offsetof(clipMap_t, leafbrushNodes) == 0x44);
    static_assert(offsetof(clipMap_t, numSubModels) == 0x94);
    static_assert(offsetof(clipMap_t, cmodels) == 0x98);
    static_assert(offsetof(clipMap_t, numBrushes) == 0x9C);
    static_assert(offsetof(clipMap_t, brushes) == 0xA0);
    static_assert(offsetof(clipMap_t, mapEnts) == 0xB4);
    static_assert(sizeof(clipMap_t) == 0x144);

    inline clipMap_t& Get_cm() { return *reinterpret_cast<clipMap_t*>(Resolve(0x1080DB68)); }

    inline constexpr Ref<dvar_t*> perk_bulletPenetrationMultiplier{ 0x118ECBCC };

    inline constexpr Ref<dvar_t*> bullet_penetration_enabled{ 0x10752C5C };

    inline const char* CM_EntityString()
    {
        const MapEnts* const ents = Get_cm().mapEnts;
        return ents ? ents->entityString : nullptr;
    }

    inline void SV_Trace(trace_t* results, const float* start, const float* end,
                         const Bounds* bounds, const IgnoreEntParams* ignoreParams, int contentmask,
                         int locational, unsigned char* priorityMap, int staticModels)
    {
        float half[3] = { bounds->halfSize[0], bounds->halfSize[1], bounds->halfSize[2] };
        const float radius = half[0] < half[1] ? half[0] : half[1];
        if (half[2] < radius)
        {
            half[2] = 2.0f * radius - half[2];
        }
        float mins[3];
        float maxs[3];
        for (int axis = 0; axis < 3; ++axis)
        {
            mins[axis] = bounds->midPoint[axis] - half[axis];
            maxs[axis] = bounds->midPoint[axis] + half[axis];
        }
        const float* const minsPointer = mins;
        const float* const maxsPointer = maxs;
        const std::uintptr_t target = Resolve(0x10429110);
        __asm
        {
            push staticModels
            push priorityMap
            push locational
            push contentmask
            push ignoreParams
            push end
            push minsPointer
            push start
            mov ecx, results
            mov eax, maxsPointer
            call target
            add esp, 32
        }
    }

    inline int G_LocationalTracePassed(const float* start, const float* end,
                                       int passEntNum, int passEntNum2,
                                       int contentmask, unsigned char*)
    {
        const std::uintptr_t target = Resolve(0x101AA870);
        int passed = 0;
        __asm
        {
            push esi
            push edi
            push contentmask
            push passEntNum2
            push passEntNum
            mov edi, start
            mov esi, end
            call target
            add esp, 12
            mov passed, eax
            pop edi
            pop esi
        }
        return passed;
    }

    inline int SV_EntityContactBounds(const float* bounds, const gentity_s* entity)
    {
        const float mins[3] = { bounds[0] - bounds[3], bounds[1] - bounds[4], bounds[2] - bounds[5] };
        const float maxs[3] = { bounds[0] + bounds[3], bounds[1] + bounds[4], bounds[2] + bounds[5] };
        using SV_EntityContact_t = int (__cdecl*)(const float* mins, const float* maxs, const gentity_s* entity);
        return reinterpret_cast<SV_EntityContact_t>(Resolve(0x102F49A0))(mins, maxs, entity);
    }
}
