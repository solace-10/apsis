#pragma once

#if defined(TARGET_PLATFORM_NATIVE)

#include <array>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

#include <curl/curl.h>

#include "sector/private/database_impl.hpp"

namespace WingsOfSteel::Private
{

// Downloads through the curl multi interface, which never blocks: Update() moves every transfer
// along as far as it can without waiting and fires the callbacks of the ones that finished, so they
// run on the main thread like the web build's do.
class DatabaseNative : public DatabaseImpl
{
public:
    DatabaseNative(Database& parent);
    ~DatabaseNative() override;

    void GetAllObjects() override;
    void Update() override;

private:
    struct Transfer
    {
        uint32_t requestIndex{ 0 };
        std::string url;
        std::string body;
        CURL* pHandle{ nullptr };
        std::array<char, CURL_ERROR_SIZE> errorBuffer{};
    };

    void OnTransferDone(Transfer& transfer, CURLcode result);

    CURLM* m_pMulti{ nullptr };
    std::vector<std::unique_ptr<Transfer>> m_Transfers;
};

} // namespace WingsOfSteel::Private

#endif // TARGET_PLATFORM_NATIVE
