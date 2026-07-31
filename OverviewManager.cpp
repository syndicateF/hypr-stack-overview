#include "IOverview.hpp"

#include <algorithm>

#include <hyprland/src/desktop/state/FocusState.hpp>
#include <hyprland/src/managers/input/InputManager.hpp>
#include <hyprland/src/output/Monitor.hpp>

static std::vector<SP<IOverview>> g_stackOverviews;

const std::vector<SP<IOverview>>& stackOverviews() {
    return g_stackOverviews;
}

SP<IOverview> stackOverviewForMonitor(PHLMONITOR monitor) {
    if (!monitor)
        return {};

    const auto IT = std::ranges::find_if(g_stackOverviews, [&monitor](const auto& overview) {
        return overview && overview->pMonitor.lock() == monitor;
    });
    return IT == g_stackOverviews.end() ? SP<IOverview>{} : *IT;
}

SP<IOverview> stackOverviewAt(const Vector2D& point) {
    const auto IT = std::ranges::find_if(g_stackOverviews, [&point](const auto& overview) {
        const auto monitor = overview ? overview->pMonitor.lock() : PHLMONITOR{};
        return monitor && monitor->logicalBox().containsPoint(point);
    });
    return IT == g_stackOverviews.end() ? SP<IOverview>{} : *IT;
}

SP<IOverview> activeStackOverview() {
    if (g_pInputManager) {
        if (const auto overview = stackOverviewAt(g_pInputManager->getMouseCoordsInternal()))
            return overview;
    }

    if (const auto monitor = Desktop::focusState()->monitor()) {
        if (const auto overview = stackOverviewForMonitor(monitor))
            return overview;
    }

    if (g_pStackOverview && std::ranges::find(g_stackOverviews, g_pStackOverview) != g_stackOverviews.end())
        return g_pStackOverview;

    return g_stackOverviews.empty() ? SP<IOverview>{} : g_stackOverviews.front();
}

void closeAll() {
    const auto overviews = g_stackOverviews;
    for (const auto& overview : overviews) {
        if (overview)
            overview->close();
    }
}

void registerStackOverview(const SP<IOverview>& overview) {
    if (!overview || std::ranges::find(g_stackOverviews, overview) != g_stackOverviews.end())
        return;

    g_stackOverviews.emplace_back(overview);
    g_pStackOverview = overview;
}

void unregisterStackOverview(IOverview* overview) {
    if (!overview)
        return;

    std::erase_if(g_stackOverviews, [overview](const auto& candidate) { return candidate.get() == overview; });
    g_pStackOverview = activeStackOverview();
}

void clearStackOverviews() {
    auto overviews = std::move(g_stackOverviews);
    g_stackOverviews.clear();
    g_pStackOverview.reset();
    overviews.clear();
}
