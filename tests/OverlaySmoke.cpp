// No game or network needed. Load the Release DLL against a fake SDK host
// and exercise actual ImGui frames, input, and panel scan budgets.
#define NOMINMAX
#include "../POEFixer/plugin_sdk/PluginSDK.h"
#include "../POEFixer/imgui/imgui.h"
#include "../POEFixer/imgui/imgui_internal.h"
#include <chrono>
#include <cstdio>
#include <thread>

#define CHECK(expr) do { if (!(expr)) { std::fprintf(stderr, "Line %d: %s\n", __LINE__, #expr); return 1; } } while (0)
using namespace std::chrono;
static bool placing, completed;
static int worldCalls, scans, visited;
static uint64_t area = 1;

int main(int argc, char** argv) {
    CHECK(argc == 2);
    HMODULE dll = LoadLibraryA(argv[1]);
    CHECK(dll);
    const auto getInfo = reinterpret_cast<PluginGetInfoFunc>(GetProcAddress(dll, "PluginSDK_GetInfo"));
    const auto create = reinterpret_cast<PluginSDK::Plugin*(*)()>(GetProcAddress(dll, "CreatePlugin"));
    const auto destroy = reinterpret_cast<void(*)(PluginSDK::Plugin*)>(GetProcAddress(dll, "DestroyPlugin"));
    const auto attach = reinterpret_cast<decltype(&PluginSDK_AttachHost)>(GetProcAddress(dll, "PluginSDK_AttachHost"));
    const auto bind = reinterpret_cast<decltype(&PluginSDK_BindImGui)>(GetProcAddress(dll, "PluginSDK_BindImGui"));
    CHECK(create && destroy && attach && bind && getInfo);
    CHECK(getInfo()->sdk_version == PLUGIN_SDK_VERSION && getInfo()->imgui_version_num == IMGUI_VERSION_NUM);
    std::printf("%s v%s (SDK %d)\n", getInfo()->id, getInfo()->version, getInfo()->sdk_version);

    HostAbi host{};
    host.size_bytes = sizeof(host);
    host.version = PLUGIN_SDK_VERSION;
    host.imgui_context = ImGui::CreateContext();
    auto& io = ImGui::GetIO();
    io.DisplaySize = {1600, 900};
    io.IniFilename = nullptr;
    io.LogFilename = nullptr;
    ImGui::GetStyle().WindowMenuButtonPosition = ImGuiDir_None;
    unsigned char* pixels;
    int w, h;
    io.Fonts->GetTexDataAsRGBA32(&pixels, &w, &h);
    host.game.is_in_game = [] { return 1; };
    host.game.get_screen_size = [](float* w, float* h) { *w = 1600; *h = 900; };
    host.game.get_snapshot = [](SnapshotAbi* snap) {
        snap->game_state = PSDK_GAME_STATE_IN_GAME;
        snap->area_change_counter = area;
        snap->player.is_valid = 1;
        snap->player.grid_x = snap->player.grid_y = 500;
    };
    host.memory.read_wstring = [](uintptr_t addr, wchar_t* out, size_t size) {
        const auto text = reinterpret_cast<const wchar_t*>(addr);
        if (out) wcscpy_s(out, size, text);
        return wcslen(text) + 1;
    };
    host.entities.enumerate = [](PsdkEntityVisitorFn cb, void* ud) {
        ++scans;
        ComponentAddressesAbi comps{};
        EntityInfoAbi e{};
        e.is_valid = 1;
        e.entity_type = PSDK_ENTITY_TYPE_RENDERABLE;
        e.grid_x = e.grid_y = 500;
        e.id = 2;
        e.path_addr = reinterpret_cast<uintptr_t>(L"Metadata/Expedition/ExpeditionDetonator");
        cb(&e, &comps, ud);
        e.id = 3;
        e.grid_x = 575;
        e.path_addr = reinterpret_cast<uintptr_t>(L"Metadata/Expedition2/Expedition2Encounter");
        cb(&e, &comps, ud);
        if (placing) {
            e.id = 4;
            e.path_addr = reinterpret_cast<uintptr_t>(L"Metadata/Expedition/ExpeditionPlacementIndicator");
            cb(&e, &comps, ud);
        }
        e.entity_type = PSDK_ENTITY_TYPE_ITEM;
        e.path_addr = reinterpret_cast<uintptr_t>(L"Metadata/Items/WorldItem");
        for (int i = 0; i < 5000; ++i) {
            e.id = 100+i;
            cb(&e, &comps, ud);
        }
    };
    host.runeshape.enumerate_runeshapes = [](PsdkRuneshapeVisitorFn cb, void* ud) {
        RuneshapeAbi rs{};
        rs.entity_id = 3;
        rs.reward_count = 1;
        rs.completed = completed;
        cb(&rs, ud);
    };
    host.runeshape.enumerate_rewards = [](uint64_t, PsdkRuneshapeRewardVisitorFn cb, void* ud) {
        RuneshapeRewardAbi r{};
        strcpy_s(r.name, "Divine Orb");
        r.count = r.priced = 1;
        r.total_chaos = 100;
        cb(&r, ud);
    };
    host.prices.get_rates = [](float* d, float* e) { *d = 100; *e = 1; };
    host.terrain.get_world_to_grid_convertor = [] { return 1.f; };
    host.render.world_to_screen = [](float x, float y, float, float* sx, float* sy) {
        ++worldCalls;
        *sx = x; *sy = y;
        return 1;
    };
    host.ui.get_ui_root = []() -> uintptr_t { return 2; };
    host.ui.read = [](uintptr_t, UiElementAbi* e) {
        e->valid = 1;
        e->parent_addr = 1;
        return 1;
    };
    host.ui.is_visible = [](uintptr_t) { return 1; };
    host.ui.get_string_id = [](uintptr_t, char*, size_t) -> size_t { ++visited; return 0; };
    host.ui.enumerate_children = [](uintptr_t node, PsdkUiChildVisitorFn cb, void* ud) {
        if (node <= 10000) { cb(node*2, 0, ud); cb(node*2+1, 1, ud); }
    };

    auto* plugin = create();
    attach(plugin, &host, "");
    int maxVisited = 0, totalVisited = 0;
    double maxMs = 0;
    auto frame = [&] {
        worldCalls = visited = 0;
        ImGui::NewFrame();
        bind(plugin, host.imgui_context);
        const auto start = steady_clock::now();
        plugin->DrawUI();
        maxMs = (std::max)(maxMs, duration<double, std::milli>(steady_clock::now()-start).count());
        ImGui::Render();
        totalVisited += visited;
        maxVisited = (std::max)(maxVisited, visited);
    };
    for (int i = 0; i < 120; ++i) frame();
    CHECK(scans < 10 && totalVisited > 128 && maxVisited <= 128 && worldCalls == 0);
    auto* window = ImGui::FindWindowByName("Expedition Planner###ExpPlannerWin");
    CHECK(window && window->Active && !window->Collapsed);
    CHECK(ImGui::GetStyle().WindowMenuButtonPosition == ImGuiDir_None);
    auto clickCollapse = [&] {
        const float y = window->Pos.y + window->TitleBarHeight / 2;
        const float x = window->Pos.x + window->Size.x - ImGui::GetStyle().FramePadding.x
                        - ImGui::GetStyle().ItemInnerSpacing.x - 1.5f * ImGui::GetFontSize();
        io.AddMousePosEvent(x, y);
        frame();
        io.AddMouseButtonEvent(0, true); frame();
        io.AddMouseButtonEvent(0, false); frame(); frame();
    };
    clickCollapse();
    CHECK(window->Collapsed);
    clickCollapse();
    CHECK(!window->Collapsed && window->Active);
    placing = true;
    std::this_thread::sleep_for(milliseconds(100));
    frame();
    for (int n = 0; !worldCalls && n < 20; ++n) {
        std::this_thread::sleep_for(milliseconds(2));
        frame();
    }
    CHECK(worldCalls > 0);
    completed = true;
    std::this_thread::sleep_for(milliseconds(100));
    frame();
    CHECK(!window->Active && worldCalls == 0);
    ++area;
    completed = placing = false;
    frame();
    CHECK(window->Active && worldCalls == 0);
    std::printf("Overlay smoke passed. Peak DrawUI %.3f ms, scan cap %d nodes, %d entity snapshots.\n",
                maxMs, maxVisited, scans);
    plugin->OnDisable();
    destroy(plugin);
    ImGui::DestroyContext();
    FreeLibrary(dll);
}
