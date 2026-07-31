#include "Window.hpp"
#include <algorithm>
#include <cmath>
#include <dlfcn.h>
#include <functional>
#define private public
#define protected public
#include <hyprland/src/render/Renderer.hpp>
#include <hyprland/src/Compositor.hpp>
#include <hyprland/src/config/ConfigValue.hpp>
#include <hyprland/src/managers/SeatManager.hpp>
#include <hyprland/src/managers/KeybindManager.hpp>
#include <hyprland/src/desktop/state/FocusState.hpp>
#include <hyprland/src/desktop/view/Group.hpp>
#include <hyprland/src/desktop/view/Popup.hpp>
#include <hyprland/src/desktop/view/WLSurface.hpp>
#include <hyprland/src/managers/EventManager.hpp>
#include <hyprland/src/plugins/PluginSystem.hpp>
#include <hyprland/src/render/pass/Pass.hpp>
#include <hyprland/src/render/pass/RectPassElement.hpp>
#include <hyprland/src/render/pass/BorderPassElement.hpp>
#include <hyprland/src/managers/fullscreen/FullscreenController.hpp>
#undef protected
#undef private
#include <hyprutils/utils/ScopeGuard.hpp>
#include "Config.hpp"
#include "IOverview.hpp"
#include "OverviewRender.hpp"
#include "OverviewGesture.hpp"

namespace OverviewWindow {

struct COverviewAnimatedVariableAccess : Hyprutils::Animation::CBaseAnimatedVariable {
    static void setBeingAnimated(Hyprutils::Animation::CBaseAnimatedVariable* variable, bool animated) {
        if (!variable)
            return;

        rc<COverviewAnimatedVariableAccess*>(variable)->m_bIsBeingAnimated = animated;
    }
};

static void blockOverviewWindowBlurOptimization(const PHLWINDOW& window, size_t firstElement) {
    if (!window)
        return;

    auto& passElements = g_pHyprRenderer->m_renderPass.m_passElements;
    for (size_t i = firstElement; i < passElements.size(); ++i) {
        const auto& passElement = passElements[i];
        if (!passElement.element)
            continue;

        auto* surfacePassElement = dc<CSurfacePassElement*>(passElement.element.get());
        if (!surfacePassElement || surfacePassElement->m_data.pWindow != window)
            continue;

        surfacePassElement->m_data.blockBlurOptimization = true;
    }
}

void renderOverviewWindow(const SRenderParams& params) {
    if (!params.window || !params.monitor)
        return;

    const Vector2D previousWindowPos       = params.window->m_realPosition->value();
    const Vector2D previousWindowSize      = params.window->m_realSize->value();
    const bool     previousAnimatingIn     = params.window->m_animatingIn;
    const bool     previousSizeAnimating   = params.window->sizeAnimation()->isBeingAnimated();
    const bool     previousPinned          = params.window->m_pinned;
    const auto     WORKSPACE               = params.window->m_workspace;
    const bool     OVERRIDEWORKSPACEOFFSET = WORKSPACE && !params.window->m_pinned;
    const Vector2D previousWorkspaceOffset = OVERRIDEWORKSPACEOFFSET ? WORKSPACE->m_renderOffset->value() : Vector2D{};

    params.window->positionAnimation()->value() = params.monitor->m_position + params.windowBox.pos() / params.monitor->m_scale - params.window->m_floatingOffset;
    params.window->sizeAnimation()->value()     = params.windowBox.size() / params.monitor->m_scale;
    params.window->m_pinned                     = true;
    params.window->m_animatingIn                 = true;
    COverviewAnimatedVariableAccess::setBeingAnimated(params.window->sizeAnimation().get(), true);
    if (OVERRIDEWORKSPACEOFFSET)
        WORKSPACE->m_renderOffset->value() = {};

    auto restoreWindowGeometry = Hyprutils::Utils::CScopeGuard([&] {
        params.window->positionAnimation()->value() = previousWindowPos;
        params.window->sizeAnimation()->value()     = previousWindowSize;
        params.window->m_animatingIn                 = previousAnimatingIn;
        COverviewAnimatedVariableAccess::setBeingAnimated(params.window->sizeAnimation().get(), previousSizeAnimating);
        params.window->m_pinned                     = previousPinned;
        if (OVERRIDEWORKSPACEOFFSET && WORKSPACE)
            WORKSPACE->m_renderOffset->value() = previousWorkspaceOffset;
    });

    const size_t firstWindowPassElement = g_pHyprRenderer->m_renderPass.m_passElements.size();
    g_pHyprRenderer->renderWindow(params.window, params.monitor, params.now, false, Render::RENDER_PASS_ALL, false, false);

    // Inject custom scaled border element
    if (!params.window->m_X11DoesntWantBorders && Fullscreen::controller()->getFullscreenModes(params.window).internal != Fullscreen::FSMODE_FULLSCREEN) {
        const int BORDERSIZE = params.window->getRealBorderSize();
        if (BORDERSIZE > 0) {
            CBorderPassElement::SBorderData borderData;
            borderData.box = params.windowBox;
            
            if (params.selected) {
                borderData.grad1 = StackOverview::Config::getValue<::Config::CGradientValueData>("general:col.active_border");
            } else {
                borderData.grad1 = StackOverview::Config::getValue<::Config::CGradientValueData>("general:col.inactive_border");
            }
            
            borderData.a = params.window->alphaTotal();
            borderData.round = params.window->rounding() * params.monitor->m_scale;
            borderData.borderSize = BORDERSIZE;
            borderData.roundingPower = params.window->roundingPower();
            borderData.window = params.window;
            
            g_pHyprRenderer->m_renderPass.add(makeUnique<CBorderPassElement>(borderData));
        }
    }
    blockOverviewWindowBlurOptimization(params.window, firstWindowPassElement);

    OverviewRender::flushPass(params.monitor);
}

} // namespace OverviewWindow
