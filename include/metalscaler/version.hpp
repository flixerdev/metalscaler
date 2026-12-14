#pragma once

#include <string_view>

namespace metalscaler {

[[nodiscard]] auto version() noexcept -> std::string_view;

} // namespace metalscaler
