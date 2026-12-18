#include "OverviewRender.hpp"
#include <chrono>
#include <cmath>
#include <sstream>
#include <hyprland/src/render/Renderer.hpp>
#include <hyprland/src/render/pass/RectPassElement.hpp>

namespace OverviewRender {

void flushPass(Render::CRenderContext& ctx, PHLMONITOR monitor) {
    auto& pass = Render::IHyprRenderer::currentPass(ctx);
    if (!monitor || pass.empty())
        return;

    pass.render(ctx, CRegion{CBox{{}, monitor->m_transformedSize}});
    pass.clear();
}

}
