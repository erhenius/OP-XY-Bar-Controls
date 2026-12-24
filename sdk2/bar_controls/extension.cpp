#include <opxy/extension/Extension.hpp>
#include <opxy/experimental/bar_navigation/Service.hpp>

namespace opxy::extensions::bar_controls {
extern constexpr Hooks hooks = Hooks().with_queued_control(::bar_controls::v2::release);
}
