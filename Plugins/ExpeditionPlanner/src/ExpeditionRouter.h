#pragma once
// Expedition entity tracker, Runeshape tier evaluator, map-mod scaler,
// and explosive chain router with cluster-packing & forward circle shifting.

#include "../../../POEFixer/plugin_sdk/PluginSDK.h"
#include "NinjaPricerClient.h"
#include "PlannerSettings.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <sstream>
#include <string>
#include <unordered_map>
#include <vector>

namespace ExpRouter {

enum class Tier : int {
    S = 0,
    A = 1,
    B = 2,
    Trash = 3
};

enum class TargetKind : int {
    Runeshape = 0,
    KaruiChest,
    RareCurrencyChest,
    WaystoneChest,
    Strongbox,
    CurrencyChest,
    Relic,
    OtherTarget,
    OtherChest
};

inline const char* TargetKindName(TargetKind k) {
    switch (k) {
        case TargetKind::Runeshape:         return "Runeshape";
        case TargetKind::KaruiChest:        return "KaruiChest";
        case TargetKind::RareCurrencyChest: return "RareCurrency";
        case TargetKind::WaystoneChest:     return "Waystone";
        case TargetKind::Strongbox:         return "Strongbox";
        case TargetKind::CurrencyChest:     return "Currency";
        case TargetKind::Relic:             return "Relic";
        case TargetKind::OtherTarget:       return "Other";
        default:                            return "OtherChest";
    }
}

struct PricedReward {
    std::string name;
    int         count       = 0;
    float       unitDiv     = 0.0f;
    float       totalDiv    = 0.0f;
    float       totalChaos  = 0.0f;
    bool        priced      = false;
    bool        fromNinja   = false;
    std::string propagatingRunes;
    int         propagatingCount = 0;
};

struct RuneshapeInfo {
    uint64_t    entityId      = 0;
    uint32_t    color         = 0;
    std::string anchorName;
    int         holeCount     = 0;
    bool        isUnique      = false;
    bool        completed     = false;

    bool        hasCoords     = false;
    float       gridX         = 0.0f;
    float       gridY         = 0.0f;
    float       terrainZ      = 0.0f;
    float       distFromStart = 0.0f;

    std::vector<PricedReward> rewards;
    int         bestIdx       = -1;
    float       bestDiv       = 0.0f;
    float       bestChaos     = 0.0f;
    std::string bestName;
    int         bestCount     = 0;
    Tier        tier          = Tier::Trash;
    bool        isValuable    = false;
    bool        inRoute       = false;
};

struct TargetPoint {
    uint32_t    entityId   = 0;
    TargetKind  kind       = TargetKind::OtherChest;
    float       gridX      = 0.0f;
    float       gridY      = 0.0f;
    float       terrainZ   = 0.0f;
    float       weight     = 0.0f;
    int         rarity     = 0;
    bool        opened     = false;
    bool        inRoute    = false;
    std::string pathNarrow;
    std::string animPath;
};

struct DiagEntity {
    uint32_t    id       = 0;
    int         type     = 0;
    int         subtype  = 0;
    int         rarity   = 0;
    bool        opened   = false;
    bool        sleeping = false;
    float       gridX    = 0.0f;
    float       gridY    = 0.0f;
    std::string path;
    std::string animPath;
    std::string tgtPath;
    std::string baseName;
};

struct AreaModInfo {
    std::string statId;
    int         value = 0;
    std::string text;
};

struct EffectiveParams {
    bool  isGrand    = false;
    int   maxCharges = 15;
    float maxStep    = 115.0f;
    float blastR     = 55.0f;
    int   bonusCharges = 0;
    float pctCharges   = 0.0f;
    float pctStep      = 0.0f;
    float pctRadius    = 0.0f;
};

struct PlacedBomb {
    uint32_t entityId = 0;
    float    gridX    = 0.0f;
    float    gridY    = 0.0f;
    float    terrainZ = 0.0f;
};

struct RouteNode {
    int         index        = 0;
    float       gridX        = 0.0f;
    float       gridY        = 0.0f;
    float       terrainZ     = 0.0f;
    float       stepDist     = 0.0f;
    float       stepScore    = 0.0f;
    int         coveredCount = 0;
    bool        hitsValuableRuneshape = false;
    std::string note;
};

struct PlanResult {
    std::string areaName;
    uint64_t    areaCounter   = 0;
    bool        hasExpedition = false;
    bool        hasDetonator  = false;
    float       startX        = 0.0f;
    float       startY        = 0.0f;
    float       startZ        = 0.0f;

    EffectiveParams effective;

    bool  targetingRuneshape = false;
    bool  hasBoss            = false;
    float maxRuneshapeDiv    = 0.0f;
    float sumValuableRsDiv   = 0.0f;
    float totalRouteDiv      = 0.0f;
    float totalRouteScore    = 0.0f;

    int   coveredKarui       = 0;
    int   coveredRareCurr    = 0;
    int   coveredWaystones   = 0;
    int   coveredStrongbox   = 0;
    int   coveredCurrChests  = 0;
    int   coveredRelics      = 0;
    int   coveredOther       = 0;

    int   totalKarui         = 0;
    int   totalRareCurr      = 0;
    int   totalWaystones     = 0;
    int   totalStrongbox     = 0;
    int   totalCurrChests    = 0;
    int   totalRelics        = 0;
    int   totalOther         = 0;

    std::vector<RuneshapeInfo> runeshapes;
    std::vector<TargetPoint>   targets;
    std::vector<RouteNode>     route;
    std::vector<PlacedBomb>    placedBombs;
    bool                       hasIndicator = false;
    PlacedBomb                 indicator{};
    bool                       indicatorFail = false;
    std::vector<DiagEntity>    diagEntities;
    std::vector<AreaModInfo>   areaMods;
};

inline std::string ToAsciiLower(std::string_view src) {
    std::string s;
    s.reserve(src.size());
    for (unsigned char c : src) {
        s.push_back(static_cast<char>(std::tolower(c)));
    }
    return s;
}

inline std::string WideToAsciiLower(const std::wstring& w) {
    std::string s;
    s.reserve(w.size());
    for (wchar_t c : w) {
        if (c < 0x80) s.push_back(static_cast<char>(std::tolower(static_cast<unsigned char>(c))));
        else s.push_back('?');
    }
    return s;
}

inline float Dist2D(float x1, float y1, float x2, float y2) {
    const float dx = x2 - x1;
    const float dy = y2 - y1;
    return std::sqrt(dx * dx + dy * dy);
}

inline Tier ClassifyTier(float divVal, const PlannerSettings& s) {
    if (divVal >= s.TierSDiv) return Tier::S;
    if (divVal >= s.TierADiv) return Tier::A;
    if (divVal >= s.TierBDiv) return Tier::B;
    return Tier::Trash;
}

inline const char* TierName(Tier t) {
    switch (t) {
        case Tier::S:     return "S";
        case Tier::A:     return "A";
        case Tier::B:     return "B";
        default:          return "Trash";
    }
}

inline std::string FormatDebugLog(const PlanResult& plan, const PlannerSettings& s) {
    std::ostringstream out;
    out << "=== ExpeditionPlanner Route Log ===\n";
    out << "Area: " << plan.areaName << " (counter=" << plan.areaCounter << ")\n";
    out << "Profile: " << (plan.effective.isGrand ? "Grand" : "Normal")
        << " | EffectiveCharges=" << plan.effective.maxCharges
        << " EffectiveStep=" << plan.effective.maxStep
        << " EffectiveBlastR=" << plan.effective.blastR
        << " (mods: +charges=" << plan.effective.bonusCharges
        << " +" << plan.effective.pctCharges << "%"
        << " step+" << plan.effective.pctStep << "%"
        << " rad+" << plan.effective.pctRadius << "%)\n";
    out << "MinTargetDiv=" << s.MinTargetRuneshapeDiv << "\n";
    out << "Weights: Karui=" << s.WeightKaruiChest
        << " RareCurr=" << s.WeightRareCurrency
        << " Strongbox=" << s.WeightStrongbox
        << " Curr=" << s.WeightCurrencyChest
        << " Relic=" << s.WeightRelic
        << " Other=" << s.WeightOther
        << " OtherChest=" << s.WeightOtherChest << "\n";
    out << "Detonator: " << (plan.hasDetonator ? "FOUND" : "NOT FOUND")
        << " start=(" << plan.startX << ", " << plan.startY << ")\n";
    out << "Mode: " << (plan.targetingRuneshape ? "Runeshape+Loot" : "LootOnly")
        << " | RouteDiv=" << plan.totalRouteDiv
        << " Score=" << plan.totalRouteScore << "\n";

    out << "\n-- Area Mods (" << plan.areaMods.size() << ") --\n";
    for (const auto& m : plan.areaMods) {
        out << "  statId=" << m.statId << " val=" << m.value << " | " << m.text << "\n";
    }

    out << "\n-- Runeshapes (" << plan.runeshapes.size() << ") --\n";
    for (const auto& rs : plan.runeshapes) {
        out << "  id=" << rs.entityId
            << " tier=" << TierName(rs.tier)
            << " valuable=" << (rs.isValuable ? 1 : 0)
            << " inRoute=" << (rs.inRoute ? 1 : 0)
            << " completed=" << (rs.completed ? 1 : 0)
            << " pos=(" << rs.gridX << ", " << rs.gridY << ")"
            << " dist=" << rs.distFromStart
            << " best=" << rs.bestCount << "x " << rs.bestName
            << " (" << rs.bestDiv << " div / " << rs.bestChaos << " c)\n";
    }

    out << "\n-- Targets (" << plan.targets.size() << ") --\n";
    for (const auto& tp : plan.targets) {
        out << "  id=" << tp.entityId
            << " kind=" << TargetKindName(tp.kind)
            << " w=" << tp.weight
            << " rar=" << tp.rarity
            << " inRoute=" << (tp.inRoute ? 1 : 0)
            << " pos=(" << tp.gridX << ", " << tp.gridY << ")"
            << " path=" << tp.pathNarrow
            << " anim=" << tp.animPath << "\n";
    }

    out << "\n-- Planned Route (" << plan.route.size() << " charges) --\n";
    for (const auto& nd : plan.route) {
        out << "  #" << nd.index
            << " pos=(" << nd.gridX << ", " << nd.gridY << ")"
            << " stepDist=" << nd.stepDist
            << " covered=" << nd.coveredCount
            << " score=" << nd.stepScore
            << " hitRS=" << (nd.hitsValuableRuneshape ? 1 : 0)
            << " [" << nd.note << "]\n";
    }

    out << "\n-- Placed Bombs (" << plan.placedBombs.size() << ") --\n";
    for (size_t i = 0; i < plan.placedBombs.size(); ++i) {
        const auto& pb = plan.placedBombs[i];
        const float dStart = Dist2D(plan.startX, plan.startY, pb.gridX, pb.gridY);
        const float dPrev = (i == 0) ? dStart : Dist2D(plan.placedBombs[i - 1].gridX, plan.placedBombs[i - 1].gridY, pb.gridX, pb.gridY);
        out << "  #" << (i + 1) << " id=" << pb.entityId
            << " pos=(" << pb.gridX << ", " << pb.gridY << ")"
            << " distStart=" << dStart << " distPrev=" << dPrev << "\n";
    }
    if (plan.hasIndicator) {
        const float dStart = Dist2D(plan.startX, plan.startY, plan.indicator.gridX, plan.indicator.gridY);
        out << "  [Indicator] pos=(" << plan.indicator.gridX << ", " << plan.indicator.gridY
            << ") distStart=" << dStart << " fail=" << (plan.indicatorFail ? 1 : 0) << "\n";
    }

    out << "\n-- Raw Expedition-Related Entities (" << plan.diagEntities.size() << ") --\n";
    for (const auto& de : plan.diagEntities) {
        out << "  id=" << de.id
            << " type=" << de.type
            << " sub=" << de.subtype
            << " rar=" << de.rarity
            << " open=" << (de.opened ? 1 : 0)
            << " slp=" << (de.sleeping ? 1 : 0)
            << " pos=(" << de.gridX << ", " << de.gridY << ")"
            << " path=" << de.path;
        if (!de.animPath.empty()) out << " anim=" << de.animPath;
        if (!de.tgtPath.empty())  out << " tgt=" << de.tgtPath;
        if (!de.baseName.empty()) out << " base=" << de.baseName;
        out << "\n";
    }
    return out.str();
}

struct WalkGridView {
    const uint8_t* data = nullptr;
    int            w = 0;
    int            h = 0;
    size_t         sizeBytes = 0;

    bool Valid() const { return data != nullptr && w > 0 && h > 0 && sizeBytes > 0; }

    bool IsWalkable(int gx, int gy) const {
        if (!Valid()) return true; // no grid => don't block
        if (gx < 0 || gy < 0 || gx >= w || gy >= h) return false;
        const size_t rowStride = static_cast<size_t>(w / 2);
        const size_t idx = static_cast<size_t>(gy) * rowStride + static_cast<size_t>(gx / 2);
        if (idx >= sizeBytes) return false;
        const uint8_t nib = (gx & 1) ? (data[idx] >> 4) : (data[idx] & 0x0F);
        return nib != 0;
    }

    bool IsWalkableF(float gx, float gy) const {
        return IsWalkable(static_cast<int>(std::lround(gx)), static_cast<int>(std::lround(gy)));
    }

    bool IsSafePlacement(int gx, int gy) const {
        if (!Valid()) return true;
        for (int dy = -3; dy <= 3; ++dy) {
            for (int dx = -3; dx <= 3; ++dx) {
                if (dx * dx + dy * dy > 10) continue;
                if (!IsWalkable(gx + dx, gy + dy)) return false;
            }
        }
        return true;
    }

    // Snap a coordinate to the nearest safe walkable cell (with 2-cell clearance) within maxRadius cells.
    bool SnapWalkable(float& gx, float& gy, int maxRadius = 14) const {
        if (!Valid()) return true;
        const int cx = static_cast<int>(std::lround(gx));
        const int cy = static_cast<int>(std::lround(gy));
        if (IsSafePlacement(cx, cy)) return true;

        for (int r = 1; r <= maxRadius; ++r) {
            for (int dy = -r; dy <= r; ++dy) {
                for (int dx = -r; dx <= r; ++dx) {
                    if (std::abs(dx) != r && std::abs(dy) != r) continue;
                    if (IsSafePlacement(cx + dx, cy + dy)) {
                        gx = static_cast<float>(cx + dx);
                        gy = static_cast<float>(cy + dy);
                        return true;
                    }
                }
            }
        }
        return false;
    }

    // Line-of-sight check across the walkable grid: allows fuse wire to cross small props/tables,
    // rejects only wide solid walls/cliffs (>= ~16 grid units thick).
    bool HasClearPath(float x1, float y1, float x2, float y2) const {
        if (!Valid()) return true;
        const float dist = std::hypot(x2 - x1, y2 - y1);
        if (dist < 2.0f) return true;
        const int steps = static_cast<int>(std::ceil(dist / 2.0f));
        int blockedRun = 0;
        for (int i = 1; i < steps; ++i) {
            const float t = static_cast<float>(i) / static_cast<float>(steps);
            const float px = x1 + (x2 - x1) * t;
            const float py = y1 + (y2 - y1) * t;
            if (!IsWalkableF(px, py)) {
                ++blockedRun;
                if (blockedRun >= 8) return false; // >= ~16 grid units of solid wall/cliff
            } else {
                blockedRun = 0;
            }
        }
        return true;
    }
};

class ExpeditionAnalyzer {
public:
    // Manual per-Runeshape overrides: +1 = force target, -1 = force ignore, 0 = auto
    std::unordered_map<uint64_t, int> ManualOverrides;

    void ResetArea(uint64_t areaCounter) {
        m_areaCounter = areaCounter;
        m_detonatorFound = false;
        m_bossFound      = false;
        m_detX = m_detY = m_detZ = 0.0f;
        m_detonators.clear();
        m_cachedTargets.clear();
        m_cachedCoords.clear();
        m_diagEntities.clear();
        m_animatedCache.clear();
        m_baseNameCache.clear();
        m_placedBombs.clear();
        ManualOverrides.clear();
        m_lastPlan = {};
        m_dirty = true;
    }

    uint64_t CurrentAreaCounter() const { return m_areaCounter; }
    void InvalidateRoute() { m_dirty = true; }
    uint64_t PlanVersion() const { return m_planVersion; }

    const PlanResult& Update(const PluginSDK::Snapshot& snap,
                             const PluginSDK::Context* ctx,
                             const NinjaPricerClient& ninja,
                             const PlannerSettings& settings,
                             const WalkGridView& walkGrid,
                             bool forceRecompute) {
        if (snap.AreaChangeCounter != m_areaCounter) {
            ResetArea(snap.AreaChangeCounter);
        }

        // Track placed bombs seen this frame; remove bombs that were near the player (<= 220 grid)
        // and disappeared (Undo), while keeping far-away bombs that simply left the awake bubble.
        std::unordered_map<uint32_t, PlacedBomb> frameBombs;
        m_hasIndicator = false;
        bool entityChanged = false;
        for (const auto& e : snap.Entities) {
            if (!e.IsValid) continue;

            m_cachedCoords[e.Id] = { e.GridPositionX, e.GridPositionY, e.TerrainHeight };

            const std::string pathLower = WideToAsciiLower(e.Path);
            const bool isExpPath =
                (pathLower.find("expedition") != std::string::npos) ||
                (pathLower.find("runeshape") != std::string::npos) ||
                (pathLower.find("kalguur") != std::string::npos) ||
                (pathLower.find("explosive") != std::string::npos) ||
                (pathLower.find("detonator") != std::string::npos);

            const bool isInterestingType =
                isExpPath ||
                e.EntityType == PluginSDK::EntityType::ExpeditionMarker ||
                e.EntityType == PluginSDK::EntityType::ExpeditionRemnant ||
                e.EntitySubtype == PluginSDK::EntitySubtype::ExpeditionChest;

            if (!isInterestingType) continue;

            // Read Animated.Path once per entity id (expensive only on first encounter)
            std::string animLower;
            if (auto ait = m_animatedCache.find(e.Id); ait != m_animatedCache.end()) {
                animLower = ait->second;
            } else {
                if (e.Components.HasAnimated()) {
                    const auto an = ctx->Components.ReadAnimated(e.Components.Animated);
                    if (an.Valid && !an.Path.empty()) {
                        animLower = ToAsciiLower(an.Path);
                    }
                }
                m_animatedCache[e.Id] = animLower;
            }

            std::string baseName;
            if (auto bit = m_baseNameCache.find(e.Id); bit != m_baseNameCache.end()) {
                baseName = bit->second;
            } else {
                if (e.Components.HasBase()) {
                    const auto b = ctx->Components.ReadBase(e.Components.Base);
                    if (b.Valid && !b.BaseTypeName.empty()) {
                        baseName = b.BaseTypeName;
                    }
                }
                m_baseNameCache[e.Id] = baseName;
            }

            if (isExpPath && e.EntityType == PluginSDK::EntityType::Monster &&
                (e.Rarity >= 3 || pathLower.find("boss") != std::string::npos)) {
                m_bossFound = true;
            }

            // Record diagnostics for expedition-related entities (or non-ordinary chests)
            if (isExpPath ||
                e.EntityType == PluginSDK::EntityType::ExpeditionMarker ||
                e.EntityType == PluginSDK::EntityType::ExpeditionRemnant ||
                e.EntitySubtype == PluginSDK::EntitySubtype::ExpeditionChest ||
                e.EntityType == PluginSDK::EntityType::Chest) {
                DiagEntity de;
                de.id       = e.Id;
                de.type     = static_cast<int>(e.EntityType);
                de.subtype  = static_cast<int>(e.EntitySubtype);
                de.rarity   = e.Rarity;
                de.opened   = e.IsChestOpened;
                de.sleeping = e.IsSleeping;
                de.gridX    = e.GridPositionX;
                de.gridY    = e.GridPositionY;
                de.path     = pathLower;
                de.animPath = animLower;
                de.tgtPath  = ToAsciiLower(e.TgtPath);
                de.baseName = baseName;
                m_diagEntities[e.Id] = std::move(de);
            }

            // 1. Detonator detection (track all detonators on the map, pick nearest to player)
            if (e.EntityType != PluginSDK::EntityType::Monster &&
                e.EntityType != PluginSDK::EntityType::Player &&
                pathLower.find("detonator") != std::string::npos) {
                auto dit = m_detonators.find(e.Id);
                if (dit == m_detonators.end() ||
                    std::fabs(dit->second.gridX - e.GridPositionX) > 0.5f ||
                    std::fabs(dit->second.gridY - e.GridPositionY) > 0.5f) {
                    m_detonators[e.Id] = { e.Id, e.GridPositionX, e.GridPositionY, e.TerrainHeight };
                    entityChanged = true;
                }
                continue;
            }

            // 1.5 Track placement indicator & placed explosives
            if (e.EntityType != PluginSDK::EntityType::Monster &&
                e.EntityType != PluginSDK::EntityType::Player &&
                pathLower.find("expeditionplacementindicator") != std::string::npos) {
                m_hasIndicator  = true;
                m_indicator     = { e.Id, e.GridPositionX, e.GridPositionY, e.TerrainHeight };
                // Animated.Path contains marker_fail.ao when the game blocks placement at cursor
                m_indicatorFail = (animLower.find("fail") != std::string::npos);
                continue;
            }
            if (e.EntityType != PluginSDK::EntityType::Monster &&
                e.EntityType != PluginSDK::EntityType::Player &&
                pathLower.find("expeditionexplosive") != std::string::npos &&
                pathLower.find("fuse") == std::string::npos &&
                pathLower.find("indicator") == std::string::npos) {
                PlacedBomb pb{ e.Id, e.GridPositionX, e.GridPositionY, e.TerrainHeight };
                frameBombs[e.Id] = pb;
                m_placedBombs[e.Id] = pb;
                continue;
            }

            // 2. Classify chests, strongboxes, waystones, relics, and special markers
            TargetKind kind;
            bool isTarget = false;
            const std::string combined = pathLower + " " + animLower + " " + ToAsciiLower(e.TgtPath);

            if (e.EntityType == PluginSDK::EntityType::ExpeditionRemnant ||
                pathLower.find("expeditionrelic") != std::string::npos) {
                isTarget = true;
                kind = TargetKind::Relic;
            } else if (e.EntityType == PluginSDK::EntityType::Chest ||
                       e.EntitySubtype == PluginSDK::EntitySubtype::ExpeditionChest) {
                if (isExpPath || e.EntitySubtype == PluginSDK::EntitySubtype::ExpeditionChest) {
                    isTarget = true;
                    if (combined.find("karui") != std::string::npos ||
                        combined.find("sealed") != std::string::npos ||
                        combined.find("kalguur") != std::string::npos) {
                        kind = TargetKind::KaruiChest;
                    } else if (combined.find("waystone") != std::string::npos ||
                               combined.find("chestmaps") != std::string::npos ||
                               combined.find("_maps") != std::string::npos ||
                               combined.find("/maps") != std::string::npos ||
                               combined.find("mapchest") != std::string::npos) {
                        kind = TargetKind::WaystoneChest;
                    } else if (combined.find("strongbox") != std::string::npos ||
                               combined.find("unique") != std::string::npos) {
                        kind = TargetKind::Strongbox;
                    } else if (combined.find("rarecurrency") != std::string::npos ||
                               combined.find("rare_currency") != std::string::npos ||
                               (combined.find("currency") != std::string::npos && e.Rarity >= 2)) {
                        kind = TargetKind::RareCurrencyChest;
                    } else if (combined.find("currency") != std::string::npos) {
                        kind = TargetKind::CurrencyChest;
                    } else {
                        kind = TargetKind::OtherChest;
                    }
                }
            } else if (e.EntityType == PluginSDK::EntityType::ExpeditionMarker) {
                // Only capture markers that actually represent chests/logbooks/flags (skip plain monster markers)
                if (combined.find("karui") != std::string::npos ||
                    combined.find("sealed") != std::string::npos) {
                    isTarget = true;
                    kind = TargetKind::KaruiChest;
                } else if (combined.find("rarecurrency") != std::string::npos ||
                           combined.find("rare_currency") != std::string::npos) {
                    isTarget = true;
                    kind = TargetKind::RareCurrencyChest;
                } else if (combined.find("currency") != std::string::npos) {
                    isTarget = true;
                    kind = TargetKind::CurrencyChest;
                } else if (combined.find("waystone") != std::string::npos ||
                           combined.find("chestmaps") != std::string::npos ||
                           combined.find("_maps") != std::string::npos ||
                           combined.find("/maps") != std::string::npos ||
                           combined.find("mapchest") != std::string::npos) {
                    isTarget = true;
                    kind = TargetKind::WaystoneChest;
                } else if (combined.find("strongbox") != std::string::npos ||
                           combined.find("unique") != std::string::npos) {
                    isTarget = true;
                    kind = TargetKind::Strongbox;
                } else if (combined.find("logbook") != std::string::npos ||
                           combined.find("flag") != std::string::npos ||
                           combined.find("boss") != std::string::npos) {
                    isTarget = true;
                    kind = TargetKind::OtherTarget;
                }
            }

            if (isTarget) {
                auto it = m_cachedTargets.find(e.Id);
                if (it == m_cachedTargets.end()) {
                    TargetPoint tp;
                    tp.entityId   = e.Id;
                    tp.kind       = kind;
                    tp.gridX      = e.GridPositionX;
                    tp.gridY      = e.GridPositionY;
                    tp.terrainZ   = e.TerrainHeight;
                    tp.rarity     = e.Rarity;
                    tp.opened     = e.IsChestOpened;
                    tp.pathNarrow = pathLower;
                    tp.animPath   = animLower;
                    m_cachedTargets[e.Id] = std::move(tp);
                    entityChanged = true;
                } else {
                    if (it->second.opened != e.IsChestOpened) {
                        it->second.opened = e.IsChestOpened;
                        entityChanged = true;
                    }
                    it->second.gridX    = e.GridPositionX;
                    it->second.gridY    = e.GridPositionY;
                    it->second.terrainZ = e.TerrainHeight;
                }
            }
        }

        // Prune undone bombs: if a previously seen bomb is within 220 grid units of the player
        // (inside the awake bubble) and is no longer in frameBombs, it was undone or removed.
        if (snap.Player.IsValid) {
            for (auto it = m_placedBombs.begin(); it != m_placedBombs.end(); ) {
                if (frameBombs.find(it->first) == frameBombs.end() &&
                    Dist2D(snap.Player.GridPositionX, snap.Player.GridPositionY,
                           it->second.gridX, it->second.gridY) <= 220.0f) {
                    it = m_placedBombs.erase(it);
                } else {
                    ++it;
                }
            }
        }

        // Deduplicate live placed bombs
        std::vector<PlacedBomb> liveBombs;
        {
            std::vector<PlacedBomb> rawBombs;
            rawBombs.reserve(m_placedBombs.size());
            for (const auto& [id, pb] : m_placedBombs) rawBombs.push_back(pb);
            std::sort(rawBombs.begin(), rawBombs.end(),
                      [](const PlacedBomb& a, const PlacedBomb& b) { return a.entityId < b.entityId; });
            for (const auto& pb : rawBombs) {
                bool dup = false;
                for (const auto& ex : liveBombs) {
                    if (Dist2D(pb.gridX, pb.gridY, ex.gridX, ex.gridY) < 6.0f) {
                        dup = true;
                        break;
                    }
                }
                if (!dup) liveBombs.push_back(pb);
            }
        }

        // Select the detonator closest to the player (handles maps with 2 separate expeditions)
        uint32_t activeDetId = 0;
        if (!m_detonators.empty()) {
            m_detonatorFound = true;
            if (snap.Player.IsValid) {
                float bestD = 1e9f;
                for (const auto& [did, det] : m_detonators) {
                    const float d = Dist2D(snap.Player.GridPositionX, snap.Player.GridPositionY, det.gridX, det.gridY);
                    if (d < bestD) {
                        bestD = d;
                        activeDetId = did;
                        m_detX = det.gridX;
                        m_detY = det.gridY;
                        m_detZ = det.terrainZ;
                    }
                }
            } else {
                const auto& det = m_detonators.begin()->second;
                activeDetId = det.entityId;
                m_detX = det.gridX;
                m_detY = det.gridY;
                m_detZ = det.terrainZ;
            }
        }
        const bool detonatorSwitched = (activeDetId != m_lastActiveDetId);
        if (detonatorSwitched) m_lastActiveDetId = activeDetId;

        const std::vector<PluginSDK::Runeshape> rawRuneshapes = ctx->Runeshape.Runeshapes();
        const int ninjaItems = ninja.GetStatus().itemCount;
        const bool bombsChanged = (liveBombs.size() != m_lastBombCount);
        if (entityChanged || detonatorSwitched || forceRecompute || m_dirty || bombsChanged ||
            rawRuneshapes.size() != m_lastRuneshapeCount ||
            ninjaItems != m_lastNinjaItemCount ||
            (walkGrid.Valid() && !m_hadWalkGrid)) {
            m_hadWalkGrid = walkGrid.Valid();
            m_lastRuneshapeCount = rawRuneshapes.size();
            m_lastNinjaItemCount = ninjaItems;
            m_lastBombCount      = liveBombs.size();
            m_lastPlan.placedBombs = liveBombs;
            RebuildPlan(snap, ctx, rawRuneshapes, liveBombs, ninja, settings, walkGrid);
            m_dirty = false;
            ++m_planVersion;
        }
        m_lastPlan.placedBombs   = std::move(liveBombs);
        m_lastPlan.hasIndicator  = m_hasIndicator;
        m_lastPlan.indicator     = m_indicator;
        m_lastPlan.indicatorFail = m_indicatorFail;
        return m_lastPlan;
    }

    const PlanResult& LastPlan() const { return m_lastPlan; }

private:
    struct CachedCoord {
        float x = 0.0f, y = 0.0f, z = 0.0f;
    };

    uint64_t m_areaCounter = 0;
    bool     m_detonatorFound = false;
    bool     m_bossFound      = false;
    float    m_detX = 0.0f, m_detY = 0.0f, m_detZ = 0.0f;
    std::unordered_map<uint32_t, PlacedBomb> m_detonators;
    uint32_t m_lastActiveDetId = 0;

    std::unordered_map<uint32_t, TargetPoint> m_cachedTargets;
    std::unordered_map<uint32_t, CachedCoord> m_cachedCoords;
    std::unordered_map<uint32_t, DiagEntity>  m_diagEntities;
    std::unordered_map<uint32_t, std::string> m_animatedCache;
    std::unordered_map<uint32_t, std::string> m_baseNameCache;
    std::unordered_map<uint32_t, PlacedBomb>  m_placedBombs;
    bool                                      m_hasIndicator  = false;
    PlacedBomb                                m_indicator{};
    bool                                      m_indicatorFail = false;

    size_t     m_lastRuneshapeCount = 0;
    size_t     m_lastBombCount      = 0;
    int        m_lastNinjaItemCount = -1;
    bool       m_hadWalkGrid = false;
    bool       m_dirty = true;
    uint64_t   m_planVersion = 0;
    PlanResult m_lastPlan;

    static float WeightForKind(TargetKind k, const PlannerSettings& s) {
        switch (k) {
            case TargetKind::KaruiChest:        return s.WeightKaruiChest;
            case TargetKind::RareCurrencyChest: return s.WeightRareCurrency;
            case TargetKind::WaystoneChest:     return s.WeightWaystoneChest;
            case TargetKind::Strongbox:         return s.WeightStrongbox;
            case TargetKind::CurrencyChest:     return s.WeightCurrencyChest;
            case TargetKind::Relic:             return s.WeightRelic;
            case TargetKind::OtherTarget:       return s.WeightOther;
            case TargetKind::OtherChest:        return s.WeightOtherChest;
            default:                            return 0.0f;
        }
    }

    static EffectiveParams ComputeEffectiveParams(const PluginSDK::Context* ctx,
                                                  bool isGrand,
                                                  const PlannerSettings& s,
                                                  std::vector<AreaModInfo>& outMods) {
        EffectiveParams ep;
        ep.isGrand = isGrand;
        if (s.AutoCalcParams) {
            ep.maxCharges = isGrand ? 15 : 5;
            ep.maxStep    = 107.5f;
            ep.blastR     = 35.0f;
        } else {
            const ExpeditionModeProfile& prof = isGrand ? s.GrandProfile : s.NormalProfile;
            ep.maxCharges = std::clamp(prof.MaxCharges, 1, 25);
            ep.maxStep    = (std::max)(20.0f, prof.MaxStepDist);
            ep.blastR     = (std::max)(10.0f, prof.ExplosiveRadius);
        }

        outMods.clear();
        if (ctx) {
            for (const auto& m : ctx->Game.GetAreaMods()) {
                AreaModInfo am;
                am.statId = m.statId;
                am.value  = m.value;
                am.text   = m.text;
                outMods.push_back(am);

                if (!s.AutoApplyMapMods) continue;
                const std::string id = ToAsciiLower(m.statId);
                if (id.find("expedition") == std::string::npos &&
                    id.find("explosive") == std::string::npos) {
                    continue;
                }
                if (id.find("radius") != std::string::npos) {
                    ep.pctRadius += static_cast<float>(m.value);
                } else if (id.find("placement") != std::string::npos ||
                           id.find("range") != std::string::npos ||
                           id.find("distance") != std::string::npos) {
                    ep.pctStep += static_cast<float>(m.value);
                } else if (id.find("explosive") != std::string::npos &&
                           (id.find("count") != std::string::npos ||
                            id.find("number") != std::string::npos ||
                            id.find("extra") != std::string::npos ||
                            id.find("+") != std::string::npos)) {
                    if (id.find("+%") != std::string::npos || id.find("pct") != std::string::npos) {
                        ep.pctCharges += static_cast<float>(m.value);
                    } else {
                        ep.bonusCharges += m.value;
                    }
                }
            }
        }

        if (s.AutoApplyMapMods) {
            ep.blastR *= (std::max)(0.25f, 1.0f + ep.pctRadius / 100.0f);
            ep.maxStep *= (std::max)(0.25f, 1.0f + ep.pctStep / 100.0f);
            const float scaled = static_cast<float>(ep.maxCharges) * (1.0f + ep.pctCharges / 100.0f);
            ep.maxCharges = std::clamp(static_cast<int>(std::round(scaled)) + ep.bonusCharges, 1, 30);
        }
        return ep;
    }

    void RebuildPlan(const PluginSDK::Snapshot& snap,
                     const PluginSDK::Context* ctx,
                     const std::vector<PluginSDK::Runeshape>& rawRuneshapes,
                     const std::vector<PlacedBomb>& liveBombs,
                     const NinjaPricerClient& ninja,
                     const PlannerSettings& s,
                     const WalkGridView& walkGrid) {
        PlanResult res;
        res.areaName      = snap.CurrentAreaName;
        res.areaCounter   = snap.AreaChangeCounter;
        res.hasDetonator  = m_detonatorFound;
        res.hasBoss       = m_bossFound;
        res.placedBombs   = liveBombs;
        res.hasExpedition = m_detonatorFound || !rawRuneshapes.empty() || !m_cachedTargets.empty();
        if (!res.hasExpedition) {
            m_lastPlan = std::move(res);
            return;
        }

        const std::string areaLower = ToAsciiLower(snap.CurrentAreaName);
        const bool isGrand = (areaLower.find("logbook") != std::string::npos) ||
                             (areaLower.find("grand") != std::string::npos);
        res.effective = ComputeEffectiveParams(ctx, isGrand, s, res.areaMods);

        for (const auto& [id, de] : m_diagEntities) {
            res.diagEntities.push_back(de);
        }

        if (m_detonatorFound) {
            res.startX = m_detX;
            res.startY = m_detY;
            res.startZ = m_detZ;
        } else if (snap.Player.IsValid) {
            res.startX = snap.Player.GridPositionX;
            res.startY = snap.Player.GridPositionY;
            res.startZ = snap.Player.TerrainHeight;
        }

        // 1. Evaluate Runeshapes
        const float chaosPerDiv = ninja.ChaosPerDiv(ctx);
        for (const auto& rs : rawRuneshapes) {
            RuneshapeInfo info;
            info.entityId   = rs.entityId;
            info.color      = rs.color;
            info.anchorName = rs.anchorName;
            info.holeCount  = rs.holeCount;
            info.isUnique   = rs.isUnique;
            info.completed  = rs.completed;

            auto cit = m_cachedCoords.find(static_cast<uint32_t>(rs.entityId));
            if (cit != m_cachedCoords.end()) {
                info.hasCoords = true;
                info.gridX     = cit->second.x;
                info.gridY     = cit->second.y;
                info.terrainZ  = cit->second.z;
            } else if (auto ent = ctx->Entities.FindById(static_cast<uint32_t>(rs.entityId))) {
                info.hasCoords = true;
                info.gridX     = ent->GridPositionX;
                info.gridY     = ent->GridPositionY;
                info.terrainZ  = ent->TerrainHeight;
            }
            if (info.hasCoords) {
                info.distFromStart = Dist2D(res.startX, res.startY, info.gridX, info.gridY);
            }

            const auto rawRewards = ctx->Runeshape.Rewards(rs.entityId);
            for (int idx = 0; idx < static_cast<int>(rawRewards.size()); ++idx) {
                const auto& rw = rawRewards[idx];
                PricedReward pr;
                pr.name             = rw.name;
                pr.count            = rw.count;
                pr.propagatingRunes = rw.propagatingRunes;
                pr.propagatingCount = rw.propagatingCount;

                const auto lk = ninja.Lookup(rw.name, ctx);
                if (lk.found) {
                    pr.priced     = true;
                    pr.fromNinja  = lk.fromNinja;
                    pr.unitDiv    = lk.unitDiv;
                    pr.totalDiv   = lk.unitDiv * static_cast<float>(rw.count);
                    pr.totalChaos = (lk.unitChaos > 0.0f)
                        ? (lk.unitChaos * static_cast<float>(rw.count))
                        : (pr.totalDiv * chaosPerDiv);
                } else if (rw.priced && rw.totalChaos > 0.0f) {
                    pr.priced     = true;
                    pr.totalChaos = rw.totalChaos;
                    pr.totalDiv   = (chaosPerDiv > 0.0f) ? (rw.totalChaos / chaosPerDiv) : 0.0f;
                    pr.unitDiv    = (rw.count > 0) ? (pr.totalDiv / static_cast<float>(rw.count)) : 0.0f;
                }

                if (pr.priced && pr.totalDiv > info.bestDiv) {
                    info.bestDiv   = pr.totalDiv;
                    info.bestChaos = pr.totalChaos;
                    info.bestName  = pr.name;
                    info.bestCount = pr.count;
                    info.bestIdx   = idx;
                }
                info.rewards.push_back(std::move(pr));
            }

            std::sort(info.rewards.begin(), info.rewards.end(), [](const PricedReward& a, const PricedReward& b) {
                return a.totalDiv > b.totalDiv;
            });
            if (!info.rewards.empty() && info.rewards.front().priced) {
                info.bestIdx = 0;
            }

            info.tier = ClassifyTier(info.bestDiv, s);
            if (!info.completed) {
                res.maxRuneshapeDiv = (std::max)(res.maxRuneshapeDiv, info.bestDiv);
            }

            int ov = 0;
            if (auto oit = ManualOverrides.find(info.entityId); oit != ManualOverrides.end()) {
                ov = oit->second;
            }
            if (info.completed) {
                info.isValuable = false;
            } else if (ov > 0) {
                info.isValuable = true;
            } else if (ov < 0) {
                info.isValuable = false;
            } else {
                info.isValuable = (info.bestDiv >= s.MinTargetRuneshapeDiv);
            }
            if (info.isValuable) {
                res.sumValuableRsDiv += info.bestDiv;
            }

            res.runeshapes.push_back(std::move(info));
        }

        std::sort(res.runeshapes.begin(), res.runeshapes.end(), [](const RuneshapeInfo& a, const RuneshapeInfo& b) {
            if (a.completed != b.completed) return !a.completed;
            if (a.bestDiv != b.bestDiv) return a.bestDiv > b.bestDiv;
            return a.distFromStart < b.distFromStart;
        });

        // 2. Collect targets
        for (const auto& [id, tp] : m_cachedTargets) {
            if (tp.opened) continue;
            TargetPoint copy = tp;
            copy.weight = WeightForKind(copy.kind, s);
            switch (copy.kind) {
                case TargetKind::KaruiChest:        ++res.totalKarui; break;
                case TargetKind::RareCurrencyChest: ++res.totalRareCurr; break;
                case TargetKind::WaystoneChest:     ++res.totalWaystones; break;
                case TargetKind::Strongbox:         ++res.totalStrongbox; break;
                case TargetKind::CurrencyChest:     ++res.totalCurrChests; break;
                case TargetKind::Relic:             ++res.totalRelics; break;
                case TargetKind::OtherTarget:       ++res.totalOther; break;
                default: break;
            }
            res.targets.push_back(std::move(copy));
        }

        // 3. Build & optimize chain
        BuildRouteInternal(res, s, walkGrid);

        m_lastPlan = std::move(res);
    }

    struct WeightedObj {
        float x = 0.0f, y = 0.0f, z = 0.0f;
        float weight = 0.0f;
        int   runeshapeIdx = -1;
        int   targetIdx    = -1;
    };

    struct Candidate {
        float x = 0.0f, y = 0.0f, z = 0.0f;
    };

    static void BuildRouteInternal(PlanResult& res, const PlannerSettings& s, const WalkGridView& walkGrid) {
        const int maxCharges = res.effective.maxCharges;
        const float maxStep  = res.effective.maxStep;
        const float blastR   = res.effective.blastR;
        const float maxTotalReach = static_cast<float>(maxCharges) * maxStep + blastR;

        std::vector<WeightedObj> objs;
        std::vector<int> valuableRsIndices;

        bool anyValuableRs = false;
        for (const auto& rs : res.runeshapes) {
            if (!rs.hasCoords || rs.completed) continue;
            if (Dist2D(res.startX, res.startY, rs.gridX, rs.gridY) > maxTotalReach) continue;
            if (rs.isValuable) {
                anyValuableRs = true;
                break;
            }
        }
        int fallbackRsPicked = 0;
        for (int i = 0; i < static_cast<int>(res.runeshapes.size()); ++i) {
            const auto& rs = res.runeshapes[i];
            if (!rs.hasCoords || rs.completed) continue;
            // Ignore Runeshapes belonging to another far-away expedition encounter on the same map
            if (Dist2D(res.startX, res.startY, rs.gridX, rs.gridY) > maxTotalReach) continue;

            if (rs.isValuable || (s.ActivePreset == RoutePreset::RuneshapeOnly && !anyValuableRs && fallbackRsPicked < 2)) {
                if (!rs.isValuable) ++fallbackRsPicked;
                WeightedObj wo;
                wo.x = rs.gridX;
                wo.y = rs.gridY;
                wo.z = rs.terrainZ;
                wo.weight = (std::max)(200.0f, rs.bestDiv * s.RuneshapeDivWeight);
                wo.runeshapeIdx = i;
                objs.push_back(wo);
                valuableRsIndices.push_back(static_cast<int>(objs.size()) - 1);
            } else if (!res.effective.isGrand && s.ActivePreset != RoutePreset::RuneshapeOnly) {
                // On normal maps (5 charges, ~3 Runeshapes), give secondary Runeshapes a bonus
                // so remaining charges try to capture more runes alongside chests.
                WeightedObj wo;
                wo.x = rs.gridX;
                wo.y = rs.gridY;
                wo.z = rs.terrainZ;
                wo.weight = 65.0f + rs.bestDiv * 200.0f;
                wo.runeshapeIdx = i;
                objs.push_back(wo);
            }
        }

        const bool mapIsWorth = (res.maxRuneshapeDiv >= s.MinMapWorthDiv) || (res.totalKarui > 0);
        // Only force Phase 1 Runeshape detour if user picked RuneshapeOnly OR the map/Runeshape is genuinely profitable
        const bool useMandatoryPhase1 = (s.ActivePreset == RoutePreset::RuneshapeOnly) ||
                                        (mapIsWorth && !valuableRsIndices.empty());

        res.targetingRuneshape = useMandatoryPhase1;

        if (s.ActivePreset != RoutePreset::RuneshapeOnly) {
            for (int i = 0; i < static_cast<int>(res.targets.size()); ++i) {
                const auto& t = res.targets[i];
                if (t.weight <= 0.0f) continue;
                if (Dist2D(res.startX, res.startY, t.gridX, t.gridY) > maxTotalReach) continue;
                if (s.ActivePreset == RoutePreset::RuneshapeCurrencyWaystone) {
                    if (t.kind != TargetKind::KaruiChest &&
                        t.kind != TargetKind::RareCurrencyChest &&
                        t.kind != TargetKind::CurrencyChest &&
                        t.kind != TargetKind::WaystoneChest) {
                        continue;
                    }
                }
                WeightedObj wo;
                wo.x = t.gridX;
                wo.y = t.gridY;
                wo.z = t.terrainZ;
                wo.weight = t.weight;
                wo.targetIdx = i;
                objs.push_back(wo);
            }
        }

        if (objs.empty()) return;

        // Build rich candidate circle centers:
        // 1) Each object's center
        // 2) Pair midpoints within 2*blastR
        // 3) Triple centroids within 2*blastR
        // 4) 8-way offset ring around high-value objects (0.65 * blastR) to catch off-center clusters
        std::vector<Candidate> candidates;
        const size_t nObj = objs.size();
        candidates.reserve(nObj * 6);

        for (const auto& o : objs) {
            candidates.push_back({ o.x, o.y, o.z });
        }
        for (size_t i = 0; i < nObj; ++i) {
            for (size_t j = i + 1; j < nObj; ++j) {
                const float dij = Dist2D(objs[i].x, objs[i].y, objs[j].x, objs[j].y);
                if (dij > 1.0f && dij <= blastR * 1.96f) {
                    const float mx = 0.5f * (objs[i].x + objs[j].x);
                    const float my = 0.5f * (objs[i].y + objs[j].y);
                    const float mz = 0.5f * (objs[i].z + objs[j].z);
                    candidates.push_back({ mx, my, mz });

                    // Edge-intersection points of the two blast circles (covers both objects at maximum reach)
                    const float halfD = 0.5f * dij;
                    const float maxR  = blastR * 0.96f;
                    if (maxR > halfD + 1.0f) {
                        const float h = std::sqrt(maxR * maxR - halfD * halfD);
                        const float nx = -(objs[j].y - objs[i].y) / dij;
                        const float ny =  (objs[j].x - objs[i].x) / dij;
                        candidates.push_back({ mx + nx * h, my + ny * h, mz });
                        candidates.push_back({ mx - nx * h, my - ny * h, mz });
                    }

                    for (size_t k = j + 1; k < nObj; ++k) {
                        if (Dist2D(objs[i].x, objs[i].y, objs[k].x, objs[k].y) <= blastR * 2.0f &&
                            Dist2D(objs[j].x, objs[j].y, objs[k].x, objs[k].y) <= blastR * 2.0f) {
                            candidates.push_back({
                                (objs[i].x + objs[j].x + objs[k].x) / 3.0f,
                                (objs[i].y + objs[j].y + objs[k].y) / 3.0f,
                                (objs[i].z + objs[j].z + objs[k].z) / 3.0f
                            });
                        }
                    }
                }
            }
        }
        // Edge-clipping ring (0.88 * blastR) + mid ring (0.55 * blastR) around every weighted object
        for (const auto& o : objs) {
            if (o.weight < 30.0f) continue;
            for (const float scale : { 0.55f, 0.88f }) {
                const float off = blastR * scale;
                for (int d = 0; d < 8; ++d) {
                    const float ang = (6.2831853f * static_cast<float>(d)) / 8.0f;
                    candidates.push_back({ o.x + std::cos(ang) * off, o.y + std::sin(ang) * off, o.z });
                }
            }
        }

        // Deduplicate candidates, snap to safe walkable cells (3-cell clearance),
        // and avoid placing directly on top of Detonator / Runeshape pillars.
        std::vector<Candidate> uniqueCands;
        uniqueCands.reserve(candidates.size());
        for (auto c : candidates) {
            if (!walkGrid.SnapWalkable(c.x, c.y, 12)) continue;
            if (res.hasDetonator && Dist2D(c.x, c.y, res.startX, res.startY) < 6.0f) continue;
            bool tooCloseToPillar = false;
            for (const auto& rs : res.runeshapes) {
                if (rs.hasCoords && Dist2D(c.x, c.y, rs.gridX, rs.gridY) < 5.0f) {
                    // Nudge 7 units away toward start so it still covers rs within blastR
                    const float d = Dist2D(res.startX, res.startY, rs.gridX, rs.gridY);
                    if (d > 1.0f) {
                        c.x = rs.gridX + (res.startX - rs.gridX) * (7.0f / d);
                        c.y = rs.gridY + (res.startY - rs.gridY) * (7.0f / d);
                        if (!walkGrid.SnapWalkable(c.x, c.y, 8)) tooCloseToPillar = true;
                    } else {
                        tooCloseToPillar = true;
                    }
                    break;
                }
            }
            if (tooCloseToPillar) continue;
            bool dup = false;
            for (const auto& u : uniqueCands) {
                if (Dist2D(c.x, c.y, u.x, u.y) < 4.0f) {
                    dup = true;
                    break;
                }
            }
            if (!dup) uniqueCands.push_back(c);
        }
        candidates = std::move(uniqueCands);

        std::vector<bool> covered(nObj, false);
        struct RawStep {
            float x = 0.0f, y = 0.0f, z = 0.0f;
            std::string note;
        };
        std::vector<RawStep> rawSteps;

        // Dynamic re-routing: start remaining chain from the last manually placed bomb,
        // and mark everything already within blastR of any placed bomb as already covered!
        const int alreadyPlaced = static_cast<int>(res.placedBombs.size());
        const int remainingCharges = (std::max)(0, maxCharges - alreadyPlaced);

        float curX = res.startX;
        float curY = res.startY;
        float curZ = res.startZ;
        if (!res.placedBombs.empty()) {
            const auto& lastBomb = res.placedBombs.back();
            curX = lastBomb.gridX;
            curY = lastBomb.gridY;
            curZ = lastBomb.terrainZ;
            for (const auto& pb : res.placedBombs) {
                for (size_t k = 0; k < nObj; ++k) {
                    if (!covered[k] && Dist2D(pb.gridX, pb.gridY, objs[k].x, objs[k].y) <= blastR) {
                        covered[k] = true;
                        if (objs[k].runeshapeIdx >= 0) res.runeshapes[objs[k].runeshapeIdx].inRoute = true;
                        else if (objs[k].targetIdx >= 0) res.targets[objs[k].targetIdx].inRoute = true;
                    }
                }
            }
        } else {
            walkGrid.SnapWalkable(curX, curY, 10);
        }

        const float chainStartX = curX;
        const float chainStartY = curY;

        if (remainingCharges <= 0) return;

        // Try direct step or angled detour steps around obstacles toward (gx, gy)
        auto findNavigableStepToward = [&](float sx, float sy, float sz,
                                           float gx, float gy, float gz,
                                           float maxLen,
                                           float& outX, float& outY, float& outZ) -> bool {
            const float dGoal = Dist2D(sx, sy, gx, gy);
            if (dGoal < 1.0f) return false;
            const float baseAng = std::atan2(gy - sy, gx - sx);
            static constexpr float kAngOffsets[] = { 0.0f, 0.45f, -0.45f, 0.90f, -0.90f, 1.35f, -1.35f };
            static constexpr float kLenScales[]  = { 0.995f, 0.78f };

            for (float scale : kLenScales) {
                const float stepLen = (std::min)(dGoal, maxLen * scale);
                for (float da : kAngOffsets) {
                    const float ang = baseAng + da;
                    float nx = sx + std::cos(ang) * stepLen;
                    float ny = sy + std::sin(ang) * stepLen;
                    if (!walkGrid.SnapWalkable(nx, ny, 8)) continue;
                    if (Dist2D(sx, sy, nx, ny) > maxLen) continue;
                    if (!walkGrid.HasClearPath(sx, sy, nx, ny)) continue;
                    outX = nx;
                    outY = ny;
                    outZ = sz + (gz - sz) * (stepLen / dGoal);
                    return true;
                }
            }
            return false;
        };

        auto minStepsToCover = [&](float px, float py, float gx, float gy) -> int {
            const float d = Dist2D(px, py, gx, gy);
            if (d <= blastR * 0.90f) return 0;
            const float reachDist = (std::max)(0.0f, d - blastR * 0.88f);
            return static_cast<int>(std::ceil(reachDist / maxStep));
        };

        struct BeamState {
            float x = 0.0f, y = 0.0f, z = 0.0f;
            float score = 0.0f;
            float heuristic = 0.0f;
            std::vector<bool> covered;
            std::vector<Candidate> steps;
        };

        // Phase 1: Reachable-constrained Beam Search to every valuable Runeshape (only when map is profitable or RuneshapeOnly)
        if (useMandatoryPhase1) {
        for (int rsObjIdx : valuableRsIndices) {
            if (covered[rsObjIdx]) continue;
            const int remBudget = remainingCharges - static_cast<int>(rawSteps.size());
            if (remBudget <= 0) break;

            const auto& goal = objs[rsObjIdx];
            if (minStepsToCover(curX, curY, goal.x, goal.y) > remBudget) continue;

            constexpr size_t kGoalBeam = 32;
            std::vector<BeamState> beam(1);
            beam[0].x = curX;
            beam[0].y = curY;
            beam[0].z = curZ;
            beam[0].covered = covered;

            std::vector<BeamState> finished;

            for (int depth = 0; depth < remBudget; ++depth) {
                const int leftAfterThis = remBudget - depth - 1;
                std::vector<BeamState> nextBeam;
                nextBeam.reserve(beam.size() * 16);

                for (const auto& st : beam) {
                    if (st.covered[rsObjIdx]) {
                        finished.push_back(st);
                        continue;
                    }
                    const float dGoal = Dist2D(st.x, st.y, goal.x, goal.y);

                    for (const auto& c : candidates) {
                        const float dStep = Dist2D(st.x, st.y, c.x, c.y);
                        if (dStep < 4.0f || dStep > maxStep) continue;
                        if (minStepsToCover(c.x, c.y, goal.x, goal.y) > leftAfterThis) continue;
                        if (!walkGrid.HasClearPath(st.x, st.y, c.x, c.y)) continue;

                        BeamState nxt = st;
                        nxt.x = c.x;
                        nxt.y = c.y;
                        nxt.z = c.z;
                        float gain = 0.0f;
                        for (size_t k = 0; k < nObj; ++k) {
                            if (!nxt.covered[k] && Dist2D(c.x, c.y, objs[k].x, objs[k].y) <= blastR) {
                                nxt.covered[k] = true;
                                gain += objs[k].weight;
                            }
                        }
                        if (gain <= 0.0f && !nxt.covered[rsObjIdx]) continue;

                        nxt.score += gain;
                        nxt.steps.push_back(c);
                        nxt.heuristic = nxt.score - 0.10f * Dist2D(c.x, c.y, goal.x, goal.y);
                        if (nxt.covered[rsObjIdx]) finished.push_back(std::move(nxt));
                        else nextBeam.push_back(std::move(nxt));
                    }

                    float nx = 0.0f, ny = 0.0f, nz = 0.0f;
                    if (findNavigableStepToward(st.x, st.y, st.z, goal.x, goal.y, goal.z, maxStep, nx, ny, nz)) {
                        if (minStepsToCover(nx, ny, goal.x, goal.y) <= leftAfterThis) {
                            BeamState nxt = st;
                            nxt.x = nx;
                            nxt.y = ny;
                            nxt.z = nz;
                            float gain = 0.0f;
                            for (size_t k = 0; k < nObj; ++k) {
                                if (!nxt.covered[k] && Dist2D(nx, ny, objs[k].x, objs[k].y) <= blastR) {
                                    nxt.covered[k] = true;
                                    gain += objs[k].weight;
                                }
                            }
                            nxt.score += gain;
                            nxt.steps.push_back({ nx, ny, nz });
                            nxt.heuristic = nxt.score - 0.10f * Dist2D(nx, ny, goal.x, goal.y);
                            if (nxt.covered[rsObjIdx]) finished.push_back(std::move(nxt));
                            else nextBeam.push_back(std::move(nxt));
                        }
                    }
                }

                if (nextBeam.empty()) break;
                std::sort(nextBeam.begin(), nextBeam.end(), [](const BeamState& a, const BeamState& b) {
                    return a.heuristic > b.heuristic;
                });
                if (nextBeam.size() > kGoalBeam) nextBeam.resize(kGoalBeam);
                beam = std::move(nextBeam);
            }

            if (!finished.empty()) {
                const BeamState* best = &finished[0];
                for (const auto& st : finished) {
                    if (st.score > best->score + 1.0f ||
                        (std::fabs(st.score - best->score) <= 1.0f && st.steps.size() < best->steps.size())) {
                        best = &st;
                    }
                }
                covered = best->covered;
                for (size_t si = 0; si < best->steps.size(); ++si) {
                    const bool isLast = (si + 1 == best->steps.size());
                    rawSteps.push_back({ best->steps[si].x, best->steps[si].y, best->steps[si].z,
                                         isLast ? "Runeshape" : "Step+Loot" });
                    curX = best->steps[si].x;
                    curY = best->steps[si].y;
                    curZ = best->steps[si].z;
                }
            }
        }
        }

        // Phase 2: Beam Search for remaining charges (maximize total weight)
        const int remCharges = remainingCharges - static_cast<int>(rawSteps.size());
        if (remCharges > 0) {
            constexpr size_t kBeamWidth = 48;
            std::vector<BeamState> beam(1);
            beam[0].x = curX;
            beam[0].y = curY;
            beam[0].z = curZ;
            beam[0].covered = covered;

            for (int step = 0; step < remCharges; ++step) {
                std::vector<BeamState> nextBeam;
                nextBeam.reserve(beam.size() * 14);

                for (const auto& st : beam) {
                    bool anyLocal = false;
                    for (const auto& c : candidates) {
                        const float d = Dist2D(st.x, st.y, c.x, c.y);
                        if (d < 4.0f || d > maxStep) continue;
                        if (!walkGrid.HasClearPath(st.x, st.y, c.x, c.y)) continue;

                        float gain = 0.0f;
                        for (size_t k = 0; k < nObj; ++k) {
                            if (!st.covered[k] && Dist2D(c.x, c.y, objs[k].x, objs[k].y) <= blastR) {
                                gain += objs[k].weight;
                            }
                        }
                        if (gain <= 0.0f) continue;

                        anyLocal = true;
                        BeamState nxt = st;
                        nxt.x = c.x;
                        nxt.y = c.y;
                        nxt.z = c.z;
                        nxt.score += gain;
                        for (size_t k = 0; k < nObj; ++k) {
                            if (!nxt.covered[k] && Dist2D(c.x, c.y, objs[k].x, objs[k].y) <= blastR) {
                                nxt.covered[k] = true;
                            }
                        }
                        nxt.steps.push_back(c);

                        float bestRem = 0.0f;
                        for (size_t k = 0; k < nObj; ++k) {
                            if (!nxt.covered[k]) {
                                const float dk = Dist2D(nxt.x, nxt.y, objs[k].x, objs[k].y);
                                bestRem = (std::max)(bestRem, objs[k].weight / (1.0f + dk * 0.02f));
                            }
                        }
                        nxt.heuristic = nxt.score - 0.12f * d + 0.15f * bestRem;
                        nextBeam.push_back(std::move(nxt));
                    }

                    int bestGoal = -1;
                    float bestGoalScore = -1.0f;
                    for (size_t k = 0; k < nObj; ++k) {
                        if (st.covered[k]) continue;
                        const float dk = Dist2D(st.x, st.y, objs[k].x, objs[k].y);
                        if (dk <= maxStep) continue;
                        if (minStepsToCover(st.x, st.y, objs[k].x, objs[k].y) > (remCharges - step)) continue;
                        const float val = objs[k].weight / (1.0f + dk * 0.005f);
                        if (val > bestGoalScore) {
                            bestGoalScore = val;
                            bestGoal = static_cast<int>(k);
                        }
                    }
                    if (bestGoal >= 0 && (!anyLocal || step + 1 < remCharges)) {
                        const auto& g = objs[bestGoal];
                        float nx = 0.0f, ny = 0.0f, nz = 0.0f;
                        if (findNavigableStepToward(st.x, st.y, st.z, g.x, g.y, g.z, maxStep, nx, ny, nz)) {
                            BeamState nxt = st;
                            nxt.x = nx;
                            nxt.y = ny;
                            nxt.z = nz;
                            float gain = 0.0f;
                            for (size_t k = 0; k < nObj; ++k) {
                                if (!nxt.covered[k] && Dist2D(nxt.x, nxt.y, objs[k].x, objs[k].y) <= blastR) {
                                    nxt.covered[k] = true;
                                    gain += objs[k].weight;
                                }
                            }
                            nxt.score += gain;
                            nxt.heuristic = nxt.score + 0.25f * bestGoalScore;
                            nxt.steps.push_back({ nxt.x, nxt.y, nxt.z });
                            nextBeam.push_back(std::move(nxt));
                        }
                    }
                }

                if (nextBeam.empty()) break;
                std::sort(nextBeam.begin(), nextBeam.end(), [](const BeamState& a, const BeamState& b) {
                    return a.heuristic > b.heuristic;
                });
                if (nextBeam.size() > kBeamWidth) nextBeam.resize(kBeamWidth);
                beam = std::move(nextBeam);
            }

            if (!beam.empty()) {
                const BeamState* best = &beam[0];
                for (const auto& st : beam) {
                    if (st.score > best->score + 0.01f ||
                        (std::fabs(st.score - best->score) <= 0.01f && st.steps.size() < best->steps.size())) {
                        best = &st;
                    }
                }
                for (const auto& stp : best->steps) {
                    rawSteps.push_back({ stp.x, stp.y, stp.z, "Loot" });
                }
            }
        }

        if (rawSteps.empty()) return;

        // Phase 3: Forward-shift optimization!
        // Instead of placing a circle dead-center on a target, shift each circle as far toward
        // the next step as possible while still keeping all its assigned targets inside blastR
        // and keeping distance to the previous step <= maxStep.
        std::vector<std::vector<size_t>> assigned(rawSteps.size());
        {
            std::vector<bool> tmpCov(nObj, false);
            for (size_t i = 0; i < rawSteps.size(); ++i) {
                for (size_t k = 0; k < nObj; ++k) {
                    if (!tmpCov[k] && Dist2D(rawSteps[i].x, rawSteps[i].y, objs[k].x, objs[k].y) <= blastR) {
                        tmpCov[k] = true;
                        assigned[i].push_back(k);
                    }
                }
            }
        }

        for (int pass = 0; pass < 2; ++pass) {
            for (size_t i = 0; i + 1 < rawSteps.size(); ++i) {
                const float prevX = (i == 0) ? chainStartX : rawSteps[i - 1].x;
                const float prevY = (i == 0) ? chainStartY : rawSteps[i - 1].y;
                const float nextX = rawSteps[i + 1].x;
                const float nextY = rawSteps[i + 1].y;
                const float origX = rawSteps[i].x;
                const float origY = rawSteps[i].y;

                // Keep at least a small separation; if this step covers nothing (pure bridge),
                // keep it centered between prev and next instead of bunching up against next.
                if (assigned[i].empty()) {
                    float mx = 0.5f * (prevX + nextX);
                    float my = 0.5f * (prevY + nextY);
                    if (walkGrid.SnapWalkable(mx, my, 8) &&
                        Dist2D(prevX, prevY, mx, my) <= maxStep * 0.97f &&
                        Dist2D(mx, my, nextX, nextY) <= maxStep * 0.97f &&
                        walkGrid.HasClearPath(prevX, prevY, mx, my) &&
                        walkGrid.HasClearPath(mx, my, nextX, nextY)) {
                        rawSteps[i].x = mx;
                        rawSteps[i].y = my;
                    }
                    continue;
                }
                const float minSep = 26.0f;
                float lo = 0.0f, hi = 0.85f;
                for (int it = 0; it < 12; ++it) {
                    const float mid = 0.5f * (lo + hi);
                    const float tx = origX + (nextX - origX) * mid;
                    const float ty = origY + (nextY - origY) * mid;

                    bool ok = (Dist2D(prevX, prevY, tx, ty) <= maxStep * 0.97f) &&
                              (Dist2D(tx, ty, nextX, nextY) >= minSep) &&
                              walkGrid.IsWalkableF(tx, ty) &&
                              walkGrid.HasClearPath(prevX, prevY, tx, ty) &&
                              walkGrid.HasClearPath(tx, ty, nextX, nextY);
                    if (ok) {
                        for (size_t k : assigned[i]) {
                            if (Dist2D(tx, ty, objs[k].x, objs[k].y) > blastR * 0.95f) {
                                ok = false;
                                break;
                            }
                        }
                    }
                    if (ok) lo = mid;
                    else hi = mid;
                }
                rawSteps[i].x = origX + (nextX - origX) * lo;
                rawSteps[i].y = origY + (nextY - origY) * lo;
            }
        }

        // Remove redundant empty steps if prev -> next is already directly reachable
        for (size_t i = 0; i < rawSteps.size(); ) {
            const float prevX = (i == 0) ? chainStartX : rawSteps[i - 1].x;
            const float prevY = (i == 0) ? chainStartY : rawSteps[i - 1].y;
            bool emptyCover = true;
            for (size_t k = 0; k < nObj; ++k) {
                if (Dist2D(rawSteps[i].x, rawSteps[i].y, objs[k].x, objs[k].y) <= blastR) {
                    // Check if any previous step already covered it or if this step is truly needed
                    bool already = false;
                    for (size_t p = 0; p < i; ++p) {
                        if (Dist2D(rawSteps[p].x, rawSteps[p].y, objs[k].x, objs[k].y) <= blastR) {
                            already = true;
                            break;
                        }
                    }
                    if (!already) {
                        emptyCover = false;
                        break;
                    }
                }
            }
            if (emptyCover && i + 1 < rawSteps.size() &&
                Dist2D(prevX, prevY, rawSteps[i + 1].x, rawSteps[i + 1].y) <= maxStep * 0.97f &&
                walkGrid.HasClearPath(prevX, prevY, rawSteps[i + 1].x, rawSteps[i + 1].y)) {
                rawSteps.erase(rawSteps.begin() + static_cast<ptrdiff_t>(i));
                continue;
            }
            ++i;
        }

        // Materialize final RouteNodes & coverage stats (numbered after alreadyPlaced)
        std::vector<bool> finalCov = covered;
        float prevX = chainStartX;
        float prevY = chainStartY;
        for (size_t i = 0; i < rawSteps.size(); ++i) {
            RouteNode node;
            node.index    = alreadyPlaced + static_cast<int>(i) + 1;
            node.gridX    = rawSteps[i].x;
            node.gridY    = rawSteps[i].y;
            node.terrainZ = rawSteps[i].z;
            node.stepDist = Dist2D(prevX, prevY, node.gridX, node.gridY);
            node.note     = rawSteps[i].note;

            for (size_t k = 0; k < nObj; ++k) {
                if (finalCov[k]) continue;
                if (Dist2D(node.gridX, node.gridY, objs[k].x, objs[k].y) <= blastR) {
                    finalCov[k] = true;
                    node.stepScore += objs[k].weight;
                    ++node.coveredCount;
                    if (objs[k].runeshapeIdx >= 0) {
                        auto& rs = res.runeshapes[objs[k].runeshapeIdx];
                        rs.inRoute = true;
                        res.totalRouteDiv += rs.bestDiv;
                        node.hitsValuableRuneshape = true;
                    } else if (objs[k].targetIdx >= 0) {
                        auto& tp = res.targets[objs[k].targetIdx];
                        tp.inRoute = true;
                        switch (tp.kind) {
                            case TargetKind::KaruiChest:        ++res.coveredKarui; break;
                            case TargetKind::RareCurrencyChest: ++res.coveredRareCurr; break;
                            case TargetKind::WaystoneChest:     ++res.coveredWaystones; break;
                            case TargetKind::Strongbox:         ++res.coveredStrongbox; break;
                            case TargetKind::CurrencyChest:     ++res.coveredCurrChests; break;
                            case TargetKind::Relic:             ++res.coveredRelics; break;
                            case TargetKind::OtherTarget:       ++res.coveredOther; break;
                            default: break;
                        }
                    }
                }
            }
            res.totalRouteScore += node.stepScore;
            res.route.push_back(std::move(node));
            prevX = node.gridX;
            prevY = node.gridY;
        }
    }
};

}  // namespace ExpRouter
