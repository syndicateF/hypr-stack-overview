#pragma once

#include "globals.hpp"
#include <hyprland/src/helpers/time/Time.hpp>

namespace Render {
    class CRenderContext;
}

namespace OverviewWindow {

struct SRenderParams {
    PHLMONITOR            monitor;
    PHLWINDOW             window;
    CBox                  windowBox;
    float                 renderScale          = 1.F;
    Time::steady_tp       now                  = {};
    const CBox*           workspaceBox         = nullptr;
    bool                  selected             = false;
    bool                  dragged              = false;
    float                 opacity              = 1.F;
};

void renderOverviewWindow(Render::CRenderContext& ctx, const SRenderParams& params);

}
