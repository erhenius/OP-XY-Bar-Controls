#include <opxy/extension.hpp>
#include <opxy/bar_controls_input.hpp>

namespace opxy { namespace extensions { namespace bar_controls {
extern constexpr Hooks hooks = Hooks().with_queued_control(::bar_controls::queued_control);
}}}
