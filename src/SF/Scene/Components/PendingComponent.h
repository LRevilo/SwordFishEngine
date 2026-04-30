#pragma once
#include <functional>

struct PendingComponent
{
    std::move_only_function<bool()> AddComponentCondition;
    std::move_only_function<void()> AddComponentFunction;
};