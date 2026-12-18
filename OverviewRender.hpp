#pragma once

#include "globals.hpp"

namespace Render {
    class CRenderContext;
}

namespace OverviewRender {

void flushPass(Render::CRenderContext& ctx, PHLMONITOR monitor);

}
