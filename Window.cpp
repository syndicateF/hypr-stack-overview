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
#include <hyprland/src/desktop/state/FocusState.hpp>
#include <hyprland/src/desktop/view/Group.hpp>
#include <hyprland/src/desktop/view/Popup.hpp>
#include <hyprland/src/desktop/view/WLSurface.hpp>
#include <hyprland/src/plugins/PluginSystem.hpp>
#include <hyprland/src/render/pass/Pass.hpp>
#include <hyprland/src/render/pass/RectPassElement.hpp>
#include <hyprland/src/render/pass/BorderPassElement.hpp>
#include <hyprland/src/managers/fullscreen/FullscreenController.hpp>
#include <hyprland/src/desktop/view/window/Window.hpp>
#include <hyprland/src/desktop/view/window/WindowPresentation.hpp>
#include <hyprland/src/workspace/HLWorkspace.hpp>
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

static void blockOverviewWindowBlurOptimization(Render::CRenderContext& ctx, const PHLWINDOW& window, size_t firstElement) {
    if (!window)
        return;

    auto& pass = Render::IHyprRenderer::currentPass(ctx);
    auto& passElements = pass.m_passElements;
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

void renderOverviewWindow(Render::CRenderContext& ctx, const SRenderParams& params) {
    if (!params.window || !params.monitor)
        return;

    const Vector2D previousWindowPos       = params.window->m_realPosition->value();
    const Vector2D previousWindowSize      = params.window->m_realSize->value();
    const bool     previousAnimatingIn     = params.window->presentation().animatingIn();
    const bool     previousSizeAnimating   = params.window->sizeAnimation()->isBeingAnimated();
    const bool     previousPinned          = bool(params.window->m_state & Desktop::View::WINDOW_STATE_PINNED);
    const auto     WORKSPACE               = params.window->m_workspace;
    const bool     OVERRIDEWORKSPACEOFFSET = WORKSPACE && !previousPinned;
    const Vector2D previousWorkspaceOffset = OVERRIDEWORKSPACEOFFSET ? WORKSPACE->m_renderOffset->value() : Vector2D{};

    params.window->positionAnimation()->value() = params.monitor->m_position + params.windowBox.pos() / params.monitor->m_scale - params.window->presentation().floatingOffset();
    params.window->sizeAnimation()->value()     = params.windowBox.size() / params.monitor->m_scale;
    params.window->m_state                      = params.window->m_state | Desktop::View::WINDOW_STATE_PINNED;
    params.window->presentation().m_animatingIn = true;
    COverviewAnimatedVariableAccess::setBeingAnimated(params.window->sizeAnimation().get(), true);
    if (OVERRIDEWORKSPACEOFFSET)
        WORKSPACE->m_renderOffset->value() = {};

    auto restoreWindowGeometry = Hyprutils::Utils::CScopeGuard([&] {
        params.window->positionAnimation()->value() = previousWindowPos;
        params.window->sizeAnimation()->value()     = previousWindowSize;
        params.window->presentation().m_animatingIn = previousAnimatingIn;
        COverviewAnimatedVariableAccess::setBeingAnimated(params.window->sizeAnimation().get(), previousSizeAnimating);
        if (previousPinned)
            params.window->m_state = params.window->m_state | Desktop::View::WINDOW_STATE_PINNED;
        else
            params.window->m_state = params.window->m_state & ~Desktop::View::WINDOW_STATE_PINNED;
        if (OVERRIDEWORKSPACEOFFSET && WORKSPACE)
            WORKSPACE->m_renderOffset->value() = previousWorkspaceOffset;
    });

    auto& pass = Render::IHyprRenderer::currentPass(ctx);
    const size_t firstWindowPassElement = pass.m_passElements.size();
    Render::SWindowRenderPresentation presentation;
    presentation.alpha = params.window->presentation().alphaTotal();
    g_pHyprRenderer->renderWindow(ctx, params.window, params.monitor, presentation, params.now, false, Render::RENDER_PASS_ALL, false, false);

    if (!params.window->backend().traits().suggestsNoBorder && Fullscreen::controller()->getFullscreenModes(params.window).internal != Fullscreen::FSMODE_FULLSCREEN) {
        const int BORDERSIZE = params.window->presentation().borderSize();
        if (BORDERSIZE > 0) {
            CBorderPassElement::SBorderData borderData;
            borderData.box = params.windowBox;
            
            if (params.selected) {
                borderData.grad1 = StackOverview::Config::getValue<::Config::CGradientValueData>("general:col.active_border");
            } else {
                borderData.grad1 = StackOverview::Config::getValue<::Config::CGradientValueData>("general:col.inactive_border");
            }
            
            borderData.a = params.window->presentation().alphaTotal();
            borderData.round = params.window->presentation().rounding() * params.monitor->m_scale;
            borderData.borderSize = BORDERSIZE;
            borderData.roundingPower = params.window->presentation().roundingPower();
            borderData.window = params.window;
            
            pass.add(makeUnique<CBorderPassElement>(borderData));
        }
    }
    blockOverviewWindowBlurOptimization(ctx, params.window, firstWindowPassElement);

    OverviewRender::flushPass(ctx, params.monitor);
}

} 
