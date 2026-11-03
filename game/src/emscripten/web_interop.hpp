#pragma once

#if defined(TARGET_PLATFORM_WEB)

#include <string>

#include <core/smart_ptr.hpp>

namespace WingsOfSteel
{

DECLARE_SMART_PTR(Entity);
class GroupFilters;

class WebInterop
{
public:
    WebInterop();
    ~WebInterop();

    static WebInterop* GetInstance();

    void NotifySpaceObjectSelected(EntitySharedPtr pEntity);
    void NotifySpaceObjectDeselected();
    void NotifySpaceObjectUpdated(EntitySharedPtr pEntity);
    void NotifyGroupFiltersChanged(GroupFilters* pGroupFilters);

    static void SetGroupFilterEnabled(const std::string& groupId, bool enabled);

    // Shows `message` to the user instead of the app. The first report wins.
    static void NotifyFatalError(const std::string& message);

    // Log::Error aborts, so report every one to the page first. This is also how device loss,
    // which Pandora treats as fatal, reaches the user. Register before Pandora's Initialize()
    // so that failing to acquire the GPU is covered.
    static void RegisterFatalErrorLogTarget();

private:
    static WebInterop* s_pInstance;
};

} // namespace WingsOfSteel

#endif // TARGET_PLATFORM_WEB
