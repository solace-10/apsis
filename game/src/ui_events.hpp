#pragma once

#include <core/smart_ptr.hpp>

namespace WingsOfSteel
{

DECLARE_SMART_PTR(Entity);
class GroupFilters;

// Apsis's messages to and from the web UI, over Pandora's UIBridge.
// Event names must match webapp/src/lib/stores/game.ts.
namespace UIEvents
{

    // Registers the handlers for calls from the UI.
    void Initialize();

    void NotifySpaceObjectSelected(EntitySharedPtr pEntity);
    void NotifySpaceObjectDeselected();
    void NotifySpaceObjectUpdated(EntitySharedPtr pEntity);
    void NotifyGroupFiltersChanged(GroupFilters* pGroupFilters);

} // namespace UIEvents

} // namespace WingsOfSteel
