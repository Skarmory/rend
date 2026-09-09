#include "rend/core/window_base.h"

#include <cstdio>

using namespace rend;

void WindowBase::set_title(const char* title)
{
    snprintf(_title, C_TITLE_LENGTH_MAX, "%s", title);
}

uint32_t WindowBase::width(void) const
{
    return _width;
}

uint32_t WindowBase::height(void) const
{
    return _height;
}

const char* WindowBase::title(void) const
{
    return _title;
}
