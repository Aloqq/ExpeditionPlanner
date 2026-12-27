// Build in an x64 MSVC developer shell from the solution folder:
// cl /std:c++20 /utf-8 /EHsc /O2 /MD tests\ExpeditionRouterTests.cpp /Fe:x64\RouterTests.exe /Fo:x64\RouterTests.obj
#define NOMINMAX
#include "../Plugins/ExpeditionPlanner/src/ExpeditionRouter.h"
#include <iostream>
#include <stdexcept>

using namespace ExpRouter;
using namespace std::chrono;
#define CHECK(expr) do { if (!(expr)) throw std::runtime_error("Failed at line " + std::to_string(__LINE__) + ": " #expr); } while (0)

static std::vector<RuneshapeAbi> stations;
static std::unordered_map<uint64_t, std::vector<RuneshapeRewardAbi>> recipes;
static std::vector<AreaModInfo> areaMods;
static PluginSDK::Entity Entity(uint32_t id, const wchar_t* path, float x, float y,
                                PluginSDK::EntityType type = PluginSDK::EntityType::Renderable) {
    PluginSDK::Entity e;
    e.IsValid = true;
    e.EntityType = type;
    e.Path = path;
    e.Id = id;
    e.GridPositionX = x;
    e.GridPositionY = y;
    return e;
}

struct Fixture {
    PluginSDK::Context ctx;
    HostAbi host{};
    GameServiceAbi game{};
    RuneshapeServiceAbi runes{};
    PricesServiceAbi prices{};
    NinjaPricerClient ninja;
    ExpeditionAnalyzer analyzer;
    PlannerSettings settings;
    PluginSDK::Snapshot snap;

    Fixture() {
        stations.clear();
        recipes.clear();
        areaMods.clear();
        host.size_bytes = sizeof(host);
        host.enumerate_area_mods_ex = [](PsdkAreaModExVisitorFn cb, void* data) {
            for (const auto& m : areaMods) {
                AreaModAbi abi{};
                abi.stat_id = m.statId.c_str();
                abi.value = m.value;
                abi.text = m.text.c_str();
                if (!cb(&abi, data)) break;
            }
        };
        runes.enumerate_runeshapes = [](PsdkRuneshapeVisitorFn cb, void* data) {
            for (const auto& rs : stations) cb(&rs, data);
        };
        runes.enumerate_rewards = [](uint64_t id, PsdkRuneshapeRewardVisitorFn cb, void* data) {
            for (const auto& rw : recipes[id]) cb(&rw, data);
        };
        prices.get_rates = [](float* divine, float* exalt) { *divine = 100; *exalt = 1; };
        ctx.Game.Init(&game, &host);
        ctx.Prices.Init(&prices, &host);
        ctx.Runeshape.Init(&runes, &host);
        snap.AreaChangeCounter = 1;
        snap.CurrentAreaName = "Map";
        snap.Player = Entity(1, L"Player", 500, 500);
        snap.Entities.push_back(Entity(2, L"Metadata/MiscellaneousObjects/Expedition/ExpeditionDetonator", 500, 500));
    }

    void Station(uint32_t id, float x, float y, int holes, int slot = -1) {
        RuneshapeAbi rs{};
        rs.entity_id = id;
        rs.hole_count = holes;
        if (slot != -1) {
            rs.propagating_slot_count = 1;
            rs.propagating_slots[0] = slot;
        }
        stations.push_back(rs);
        snap.Entities.push_back(Entity(id, L"Metadata/Expedition2/Expedition2Encounter", x, y,
                                       PluginSDK::EntityType::ExpeditionMarker));
    }
    void Reward(uint32_t id, const char* name, float chaos, const char* propagation = "", int weight = 0) {
        RuneshapeRewardAbi rw{};
        strcpy_s(rw.name, name);
        strcpy_s(rw.propagating_runes, propagation);
        rw.propagating_count = *propagation ? 1 : 0;
        rw.combo_weight = weight;
        rw.count = 1;
        rw.priced = chaos > 0;
        rw.total_chaos = chaos;
        recipes[id].push_back(rw);
        for (auto& rs : stations) if (rs.entity_id == id) ++rs.reward_count;
    }
    void Update(WalkGridView grid = {}) {
        analyzer.Update(snap, &ctx, ninja, settings, grid, false);
        analyzer.PollRoute();
    }
    const PlanResult& Wait() {
        const auto limit = steady_clock::now() + seconds(5);
        while (analyzer.Searching()) {
            CHECK(steady_clock::now() < limit);
            std::this_thread::yield();
            analyzer.PollRoute();
        }
        const auto& p = analyzer.LastPlan();
        CHECK(p.route.size() + p.placedBombs.size() <= static_cast<size_t>(p.effective.maxCharges));
        for (const auto& node : p.route) CHECK(node.stepDist <= p.effective.maxStep + 0.001f);
        return p;
    }
    const PlanResult& Run() { Update(); return Wait(); }
};

static void RewardsAndOverrides() {
    Fixture f;
    f.Station(10, 590, 500, 2);
    stations.back().best_rune_count = 2;
    stations.back().best_runes[0] = 4;
    stations.back().best_runes[1] = 7;
    f.Reward(10, "Top reward", 25);
    f.Reward(10, "Low price", 2, "Opulence", 99);
    f.Station(11, 410, 500, 8, 0);
    f.Reward(11, "Many slots", 1, "Cold", 250);
    const auto& p = f.Run();
    CHECK(p.route.size() == 1 && p.route[0].hitsValuableRuneshape);
    CHECK(p.runeshapes[0].bestName == "Top reward" && p.runeshapes[0].inRoute);
    CHECK((p.runeshapes[0].runeIds == std::vector<int>{4,7}));
    CHECK(p.totalRouteDiv == 0.25f && p.totalRouteScore > 0 && p.route[0].coveredCount == 1);
    f.analyzer.ManualOverrides[10] = -1;
    f.analyzer.InvalidateRoute();
    CHECK(f.Run().route.empty());
    f.analyzer.ManualOverrides[11] = 1;
    f.analyzer.InvalidateRoute();
    CHECK(f.Run().route.front().gridX < 500);
    f.settings.ActivePreset = RoutePreset::RuneshapeOnly;
    f.analyzer.ManualOverrides[11] = -1;
    f.analyzer.InvalidateRoute();
    CHECK(f.Run().route.empty());
}

static void Stacking() {
    Fixture f;
    f.settings.ActivePreset = RoutePreset::RuneStacking;
    f.snap.CurrentAreaName = "ExpeditionLogBook_Atoll";
    f.Station(10, 580, 500, 3, 0);
    stations.back().best_rune_count = 2;
    stations.back().best_runes[0] = 9;
    stations.back().best_runes[1] = 1;
    stations.back().anchor_rune_idx = 1;
    strcpy_s(stations.back().anchor_name, "Cold");
    f.Reward(10, "Expensive", 500, "Power", 90);
    f.Reward(10, "Propagation", 0, "Cold, Opulence");
    f.Station(11, 500, 580, 9, 0);
    f.Reward(11, "Duplicate slot", 900, "Time", 200);
    f.Station(12, 585, 595, 4, 1);
    f.Reward(12, "New slot", 1, "Power", 1);
    f.snap.Entities.push_back(Entity(13, L"Metadata/Chests/Expedition/Karui", 450, 500, PluginSDK::EntityType::Chest));
    const auto& p = f.Run();
    CHECK(p.stacking && p.targets.empty() && p.runeshapes[0].bestName == "Propagation");
    CHECK(p.route.size() == 3 && p.runeshapes[0].opulence);
    CHECK(p.totalKarui == 1 && p.coveredKarui == 0);
    CHECK(p.runeshapes[0].runeIds == std::vector<int>{1}); // Different recipe from the host.
    CHECK(Dist2D(p.route[0].gridX, p.route[0].gridY, 580, 500) <= p.effective.blastR);
    CHECK(Dist2D(p.route[1].gridX, p.route[1].gridY, 585, 595) <= p.effective.blastR);
    f.analyzer.ManualOverrides[10] = -1;
    f.analyzer.InvalidateRoute();
    CHECK(f.Run().route.size() == 2 && !f.analyzer.LastPlan().runeshapes.back().inRoute);
}

static void SameCountAndPlacementBudget() {
    Fixture f;
    f.settings.AutoCalcParams = false;
    f.settings.NormalProfile.MaxCharges = 1;
    f.settings.ActivePreset = RoutePreset::RuneStacking;
    f.Station(10, 585, 500, 7, 2);
    f.Station(11, 415, 500, 3, 0);
    f.Reward(10, "Big reward", 100, "Cold", 5);
    f.Reward(11, "Small reward", 2, "Time", 40);
    CHECK(f.Run().route.front().gridX < 500);
    stations[0].combo_weight = 90;
    recipes[10][0].combo_weight = 90;
    CHECK(f.Run().route.front().gridX > 500);
    f.snap.Entities.push_back(Entity(17, L"ExpeditionExplosive", 580, 500));
    CHECK(f.Run().route.empty() && f.analyzer.LastPlan().runeshapes.front().inRoute);
    f.snap.Entities.pop_back();
    f.settings.ActivePreset = RoutePreset::Auto;
    f.analyzer.InvalidateRoute();
    f.Update();
    f.settings.ActivePreset = RoutePreset::RuneStacking;
    f.analyzer.ManualOverrides[11] = 1;
    f.analyzer.InvalidateRoute();
    f.Update();
    CHECK(f.Wait().route.front().gridX < 500 && f.analyzer.LastPlan().stacking);
}

static void Lifecycle() {
    Fixture f;
    f.snap.Entities.erase(f.snap.Entities.begin()); // No detonator seen yet.
    f.Station(5, 565, 500, 3);
    f.Reward(5, "Reward", 100);
    {
        const auto& p = f.Run();
        CHECK(p.hasExpedition && !p.hasDetonator && !p.canPlan && p.route.empty());
    }
    auto det = Entity(2, L"Metadata/MiscellaneousObjects/Expedition/ExpeditionDetonator", 500, 500);
    det.IsSleeping = true;
    f.snap.Entities.insert(f.snap.Entities.begin(), det);
    auto sleepingInd = Entity(55, L"ExpeditionPlacementIndicator", 565, 500);
    sleepingInd.IsSleeping = true;
    f.snap.Entities.push_back(sleepingInd);
    {
        const auto& p = f.Run();
        CHECK(p.canPlan && !p.route.empty() && !p.hasIndicator);
    }
    f.snap.Entities.pop_back(); // Remove sleeping indicator.
    f.snap.Player.GridPositionX = 1; // Far from detonator (~499 units away).
    f.snap.Entities.push_back(Entity(50, L"ExpeditionPlacementIndicator", 565, 500));
    {
        const auto& p = f.Run();
        CHECK(p.canPlan && !p.route.empty() && p.hasIndicator);
    }
    // Detonator leaves snapshot while player is far away: cache preserves route.
    f.snap.Entities.erase(f.snap.Entities.begin());
    {
        const auto& p = f.Run();
        CHECK(p.hasDetonator && p.canPlan && !p.route.empty());
    }
    // Restore detonator near player and verify bomb placement, far persistence, and undo.
    f.snap.Player.GridPositionX = 500;
    det.IsSleeping = false;
    f.snap.Entities.insert(f.snap.Entities.begin(), det);
    f.snap.Entities.push_back(Entity(51, L"ExpeditionExplosive", 565, 500));
    CHECK(f.Run().route.empty() && f.analyzer.LastPlan().placedBombs.size() == 1);
    CHECK(f.analyzer.LastPlan().totalRouteDiv == 1 && f.analyzer.LastPlan().runeshapes[0].inRoute);
    f.snap.Entities.back() = Entity(52, L"ExpeditionExplosive", 440, 500);
    CHECK(!f.Run().route.empty() && f.analyzer.LastPlan().route.front().index == 2);
    // Detonator leaves snapshot while player is far away with an active bomb.
    f.snap.Player.GridPositionX = 1;
    f.snap.Entities.erase(f.snap.Entities.begin());
    {
        const auto& p = f.Run();
        CHECK(p.hasDetonator && p.canPlan && p.placedBombs.size() == 1 && !p.route.empty());
    }
    // Back next to where the missing detonator was: prune it.
    f.snap.Player.GridPositionX = 500;
    f.snap.Entities.pop_back(); // Undo bomb 52.
    f.snap.Entities.pop_back(); // Remove indicator 50.
    CHECK(f.Run().route.empty() && !f.analyzer.LastPlan().hasDetonator && !f.analyzer.LastPlan().canPlan);
    f.snap.Entities.insert(f.snap.Entities.begin(), det);
    CHECK(!f.Run().route.empty());
    f.snap.Entities.push_back(Entity(52, L"ExpeditionExplosive", 440, 500));
    CHECK(!f.Run().route.empty() && f.analyzer.LastPlan().route.front().index == 2);
    f.snap.Entities.pop_back();
    CHECK(f.Run().route.front().index == 1);
    stations[0].completed = 1; // count did not change
    CHECK(!f.Run().hasExpedition && f.analyzer.LastPlan().route.empty());
    stations.clear();
    CHECK(!f.Run().hasExpedition);
    ++f.snap.AreaChangeCounter;
    CHECK(f.Run().hasExpedition);
}

static void FinishedLogbookAndSecondEncounter() {
    Fixture f;
    f.snap.CurrentAreaName = "ExpeditionLogBook_Atoll";
    for (int i = 0; i < 7; ++i) {
        f.Station(10+i, 560.f + i*30, 500, 5);
        stations.back().completed = 1;
    }
    for (int i = 0; i < 3; ++i) f.snap.Entities.push_back(Entity(100+i, L"ExpeditionExplosive", 500, 550.f + i*75));
    f.snap.Entities.push_back(Entity(20, L"Metadata/Chests/Expedition/Currency", 470, 450, PluginSDK::EntityType::Chest));
    CHECK(!f.Run().hasExpedition && f.analyzer.LastPlan().route.empty() && f.analyzer.LastPlan().placedBombs.empty());
    f.snap.Entities.push_back(Entity(3, L"ExpeditionDetonator", 1600, 500));
    f.Station(50, 1650, 500, 3);
    f.Reward(50, "Second", 50);
    f.snap.Player.GridPositionX = 1600;
    CHECK(f.Run().route.size() == 1 && f.analyzer.LastPlan().placedBombs.empty());
    f.snap.Player.GridPositionX = 500;
    CHECK(!f.Run().hasExpedition);
}

static void DetonationKeepsUnclaimedRecipes() {
    Fixture f;
    f.Station(5, 565, 500, 3);
    f.Reward(5, "Claim later", 100);
    f.snap.Entities.push_back(Entity(6, L"ExpeditionExplosive", 565, 500));
    f.snap.Entities.push_back(Entity(7, L"Metadata/Monsters/LeagueExpeditionNew/Monster", 565, 500, PluginSDK::EntityType::Monster));
    CHECK(f.Run().canPlan);
    CHECK(f.Run().canPlan); // A stationary live charge has not been consumed.
    f.snap.Entities.erase(f.snap.Entities.begin() + 2);
    const auto& p = f.Run();
    CHECK(!p.hasExpedition && !p.canPlan && p.route.empty());
    CHECK(p.runeshapes.size() == 1 && p.runeshapes[0].bestName == "Claim later");
}

static void NoStationsAndCancellation() {
    Fixture f;
    f.snap.Entities.push_back(Entity(3, L"Metadata/Chests/Expedition/Currency", 550, 500, PluginSDK::EntityType::Chest));
    f.snap.Entities.push_back(Entity(315, L"Metadata/Chests/Expedition/Chest", 551, 500, PluginSDK::EntityType::Chest));
    CHECK(!f.Run().route.empty());
    CHECK(f.analyzer.LastPlan().totalOtherChests == 1 && f.analyzer.LastPlan().totalCurrChests == 1);
    f.snap.Entities.push_back(Entity(4, L"ExpeditionExplosive", 550, 500));
    f.Run();
    f.snap.Entities.back() = Entity(5, L"Metadata/Monsters/LeagueExpeditionNew/Monster", 550, 500, PluginSDK::EntityType::Monster);
    CHECK(!f.Run().hasExpedition);
    ++f.snap.AreaChangeCounter;
    for (int i = 0; i < 65; ++i)
        f.snap.Entities.push_back(Entity(10+i, L"Metadata/Chests/Expedition/Currency", 350.f + i%8*40, 350.f+i/8*40, PluginSDK::EntityType::Chest));
    std::vector<uint8_t> grid(1024*1024/2, 0xff);
    f.Update({grid.data(), 1024, 1024, grid.size()});
    grid.clear();
    grid.shrink_to_fit();
    ++f.snap.AreaChangeCounter;
    f.snap.Entities.clear();
    CHECK(!f.Run().hasExpedition && f.analyzer.LastPlan().route.empty());
}

static void FarAwayPersistenceAndDelayedDetonation() {
    Fixture f;
    f.snap.CurrentAreaName = "ExpeditionLogBook_Atoll";
    f.Station(10, 760, 500, 3);
    f.Reward(10, "Far prize", 100);
    f.snap.Entities.push_back(Entity(60, L"ExpeditionExplosive", 560, 500));
    f.snap.Entities.push_back(Entity(61, L"ExpeditionExplosive", 630, 500));
    f.snap.Entities.push_back(Entity(62, L"ExpeditionExplosive", 700, 500));
    CHECK(f.Run().placedBombs.size() == 3);

    // Player walks ~1.5 screens (120 units) away from detonator & bomb 60; they leave snapshot.
    f.snap.Player.GridPositionX = 760;
    f.snap.Entities.erase(f.snap.Entities.begin()); // Detonator at 500 leaves bubble (dist 260)
    f.snap.Entities.erase(std::remove_if(f.snap.Entities.begin(), f.snap.Entities.end(),
        [](const auto& e) { return e.Id == 60 || e.Id == 61; }), f.snap.Entities.end()); // dist 200 & 130
    {
        const auto& p = f.Run();
        CHECK(p.hasDetonator && p.canPlan && p.placedBombs.size() == 3);
    }

    // Delayed detonation: bomb 62 vanishes in frame N while player is nearby,
    // monster spawns in frame N+1 -> must still mark expedition finished.
    f.snap.Player.GridPositionX = 700;
    f.snap.Entities.erase(std::remove_if(f.snap.Entities.begin(), f.snap.Entities.end(),
        [](const auto& e) { return e.Id == 62; }), f.snap.Entities.end());
    CHECK(f.Run().canPlan); // Bomb vanished without monster yet (could be Undo).
    f.snap.Entities.push_back(Entity(70, L"Metadata/Monsters/LeagueExpeditionNew/Monster", 705, 500,
                                     PluginSDK::EntityType::Monster));
    {
        const auto& p = f.Run();
        CHECK(!p.hasExpedition && !p.canPlan && p.route.empty());
    }
}

static void RemnantRarityAndNonPropagatingRunes() {
    Fixture f;
    f.settings.ActivePreset = RoutePreset::RuneStacking;
    f.snap.CurrentAreaName = "ExpeditionLogBook_Atoll";

    // Station 10: strong non-propagating runes (comboWeight=180, no propagation slot).
    f.Station(10, 580, 500, 4);
    f.Reward(10, "Weak prop", 1, "Cold", 5);
    f.Reward(10, "Strong local", 1, "", 180);

    // Station 11: weak propagating rune (comboWeight=5).
    f.Station(11, 420, 500, 4, 0);
    f.Reward(11, "Weak prop 2", 1, "Time", 5);

    // Expedition Remnant (Relic) nearby.
    f.snap.Entities.push_back(Entity(20, L"Metadata/Terrain/Leagues/Expedition/ExpeditionRelic",
                                     500, 560, PluginSDK::EntityType::ExpeditionRemnant));
    {
        const auto& p = f.Run();
        // Strong non-propagating recipe wins over weak propagating recipe, and station 10 goes first.
        CHECK(p.runeshapes[0].entityId == 10 && p.runeshapes[0].bestName == "Strong local");
        CHECK(Dist2D(p.route[0].gridX, p.route[0].gridY, 580, 500) <= p.effective.blastR);
        // Without RemnantRarityNode, Relic is excluded in RuneStacking.
        CHECK(p.coveredRelics == 0);
    }

    // Enable Atlas +50% Rarity per Remnant node: Relic is now included even in RuneStacking.
    f.settings.RemnantRarityNode = true;
    f.analyzer.InvalidateRoute();
    {
        const auto& p = f.Run();
        CHECK(p.remnantRarityActive && p.coveredRelics == 1);
    }
}

static void AutoAreaModsScaling() {
    Fixture f;
    areaMods.push_back({ "expedition_explosive_area_of_effect_+%", 44, "44% increased Explosive Area of Effect" });
    areaMods.push_back({ "expedition_explosive_placement_range_+%", 20, "20% increased Explosive Placement Range" });
    areaMods.push_back({ "expedition_remnant_item_rarity_+%", 50, "50% increased Rarity of Items per Remnant" });
    f.snap.Entities.push_back(Entity(20, L"Metadata/Terrain/Leagues/Expedition/ExpeditionRelic",
                                     550, 500, PluginSDK::EntityType::ExpeditionRemnant));
    const auto& p = f.Run();
    // sqrt(1.44) = 1.2 -> 35 * 1.2 = 42.0
    CHECK(std::fabs(p.effective.blastR - 42.0f) < 0.1f);
    // 107.5 * 1.2 = 129.0
    CHECK(std::fabs(p.effective.maxStep - 129.0f) < 0.1f);
    CHECK(p.effective.hasRemnantRarityMod && p.remnantRarityActive);
}

int main() {
    try {
        RewardsAndOverrides();
        Stacking();
        SameCountAndPlacementBudget();
        Lifecycle();
        FinishedLogbookAndSecondEncounter();
        DetonationKeepsUnclaimedRecipes();
        NoStationsAndCancellation();
        FarAwayPersistenceAndDelayedDetonation();
        RemnantRarityAndNonPropagatingRunes();
        AutoAreaModsScaling();
        std::cout << "All router tests passed.\n";
    } catch (const std::exception& e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
