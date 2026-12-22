#include "ui_events.hpp"

#include <string>

#include <core/log.hpp>
#include <scene/entity.hpp>
#include <ui/ui_bridge.hpp>

#include "components/metadata_component.hpp"
#include "components/orbital_elements_component.hpp"
#include "components/orbital_state_component.hpp"
#include "components/propagation_pending_component.hpp"
#include "game.hpp"
#include "sector/group_filters.hpp"
#include "sector/sector.hpp"
#include "systems/space_object_render_system.hpp"

namespace WingsOfSteel::UIEvents
{

namespace
{

    nlohmann::json SpaceObjectToJson(Entity* pEntity)
    {
        const MetadataComponent& metadata = pEntity->GetComponent<MetadataComponent>();
        const OrbitalElementsComponent& orbitalElements = pEntity->GetComponent<OrbitalElementsComponent>();
        const OrbitalStateComponent& orbitalState = pEntity->GetComponent<OrbitalStateComponent>();

        return {
            { "objectName", metadata.GetObjectName() },
            { "objectId", metadata.GetObjectId() },
            { "noradCatalogueId", metadata.GetNoradCatalogueId() },
            { "objectType", metadata.GetObjectType() },
            { "eccentricity", orbitalElements.GetEccentricity() },
            { "inclination", orbitalElements.GetInclination() },
            { "rightAscensionOfAscendingNode", orbitalElements.GetRightAscensionOfAscendingNode() },
            { "argumentOfPericenter", orbitalElements.GetArgumentOfPericenter() },
            { "meanAnomaly", orbitalElements.GetMeanAnomaly() },
            { "altitude", static_cast<float>(orbitalState.m_Altitude) },
            { "velocity", static_cast<float>(orbitalState.m_Velocity) },
            { "latitude", static_cast<float>(orbitalState.m_Latitude) },
            { "longitude", static_cast<float>(orbitalState.m_Longitude) }
        };
    }

    void SetGroupFilterEnabled(const nlohmann::json& payload)
    {
        // Type-check first: a json type error throws, and web builds abort on exceptions.
        if (!payload.is_object() || !payload.value("groupId", nlohmann::json()).is_string() || !payload.value("enabled", nlohmann::json()).is_boolean())
        {
            Log::Warning() << "setGroupFilterEnabled: expected { groupId: string, enabled: boolean }.";
            return;
        }

        const std::string groupId = payload["groupId"];
        const bool enabled = payload["enabled"];

        Sector* pSector = Game::Get()->GetSector();
        if (!pSector)
        {
            return;
        }

        GroupFilters* pGroupFilters = pSector->GetGroupFilters();
        if (!pGroupFilters)
        {
            return;
        }

        GroupFilter* pFilter = pGroupFilters->GetGroupFilter(groupId);
        if (!pFilter)
        {
            Log::Warning() << "SetGroupFilterEnabled: unknown group '" << groupId << "'.";
            return;
        }

        pFilter->SetEnabled(enabled);
        NotifyGroupFiltersChanged(pGroupFilters);

        SpaceObjectRenderSystem* pSpaceObjectRenderSystem = pSector->GetSystem<SpaceObjectRenderSystem>();
        if (pSpaceObjectRenderSystem)
        {
            pSpaceObjectRenderSystem->NotifyGroupFiltersChanged();
        }
    }

} // namespace

void Initialize()
{
    UIBridge::On("setGroupFilterEnabled", &SetGroupFilterEnabled);
}

void NotifySpaceObjectSelected(EntitySharedPtr pEntity)
{
    if (!pEntity)
    {
        NotifySpaceObjectDeselected();
        return;
    }

    UIBridge::Emit("spaceObjectSelected", SpaceObjectToJson(pEntity.get()));
}

void NotifySpaceObjectDeselected()
{
    UIBridge::Emit("spaceObjectDeselected");
}

void NotifySpaceObjectUpdated(EntitySharedPtr pEntity)
{
    if (!pEntity || pEntity->HasComponent<PropagationPendingComponent>())
    {
        return;
    }

    UIBridge::Emit("spaceObjectUpdated", SpaceObjectToJson(pEntity.get()));
}

void NotifyGroupFiltersChanged(GroupFilters* pGroupFilters)
{
    if (!pGroupFilters)
    {
        return;
    }

    nlohmann::json groups = nlohmann::json::array();
    for (const std::string& name : pGroupFilters->GetGroupFilterNames())
    {
        GroupFilter* pFilter = pGroupFilters->GetGroupFilter(name);
        if (!pFilter)
        {
            continue;
        }

        groups.push_back({ { "id", pFilter->GetName() },
            { "name", pFilter->GetDisplayName() },
            { "color", pFilter->GetHexColor() },
            { "visible", pFilter->IsEnabled() },
            { "count", pFilter->GetCount() } });
    }

    UIBridge::Emit("groupFiltersChanged", groups);
}

} // namespace WingsOfSteel::UIEvents
