#pragma once

#include "Config.hpp"
#include "globals.hpp"

#include <string>

namespace Render {
    class CRenderContext;
}

class CDropIndicator {
  public:
    struct SDropAnchor {
        PHLWINDOW   window;
        CBox        box;
        CBox        logicalBox;
        std::string direction;
    };

    struct SRenderParams {
        PHLMONITOR   monitor;
        PHLWORKSPACE workspace;
        CBox         workspaceUsableBox;
        SDropAnchor  anchor;
        float        renderScale           = 1.F;
        bool         workspaceFullyVisible = false;
        bool         floating              = false;
    };

    static void renderDropIndicator(Render::CRenderContext& ctx, const SRenderParams& params);
};
