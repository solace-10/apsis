#include <catch2/catch_test_macros.hpp>

#include <ui/ui_bridge.hpp>

using namespace WingsOfSteel;

TEST_CASE("UIBridge::Invoke runs the handler with the parsed payload", "[ui_bridge]")
{
    int calls = 0;
    nlohmann::json received;
    UIBridge::On("test.invoke", [&](const nlohmann::json& payload) {
        calls++;
        received = payload;
    });

    UIBridge::Invoke("test.invoke", R"({"groupId":"gps","enabled":true})");
    REQUIRE(calls == 1);
    CHECK(received["groupId"] == "gps");
    CHECK(received["enabled"] == true);

    // Malformed JSON and unknown names are ignored rather than thrown.
    UIBridge::Invoke("test.invoke", "{not json");
    UIBridge::Invoke("test.unknown", "{}");
    CHECK(calls == 1);

    // On() replaces the previous handler.
    UIBridge::On("test.invoke", [&](const nlohmann::json&) { calls += 10; });
    UIBridge::Invoke("test.invoke", "null");
    CHECK(calls == 11);
}
