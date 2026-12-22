#if defined(TARGET_PLATFORM_NATIVE)

#include <algorithm>
#include <sstream>

#include <core/log.hpp>

#include "sector/database.hpp"
#include "sector/private/native/database_native.hpp"

namespace WingsOfSteel::Private
{

namespace
{

    size_t WriteCallback(char* pData, size_t size, size_t count, void* pUserData)
    {
        static_cast<std::string*>(pUserData)->append(pData, size * count);
        return size * count;
    }

} // namespace

DatabaseNative::DatabaseNative(Database& parent)
    : DatabaseImpl(parent)
{
    // Reference counted by curl, so this pairs safely with the cleanup in the destructor.
    curl_global_init(CURL_GLOBAL_DEFAULT);
    m_pMulti = curl_multi_init();
}

DatabaseNative::~DatabaseNative()
{
    // The Sector can go away mid-download.
    for (const std::unique_ptr<Transfer>& pTransfer : m_Transfers)
    {
        curl_multi_remove_handle(m_pMulti, pTransfer->pHandle);
        curl_easy_cleanup(pTransfer->pHandle);
    }
    m_Transfers.clear();

    curl_multi_cleanup(m_pMulti);
    curl_global_cleanup();
}

void DatabaseNative::GetAllObjects()
{
    const uint32_t requestIndex = m_Parent.m_RequestIndex++;
    Log::Info() << "Database request " << requestIndex << ": Getting all objects at " << m_Parent.m_GetAllObjectsEndpoint;

    std::unique_ptr<Transfer> pTransfer = std::make_unique<Transfer>();
    pTransfer->requestIndex = requestIndex;
    pTransfer->url = m_Parent.m_GetAllObjectsEndpoint;
    pTransfer->pHandle = curl_easy_init();

    CURL* pHandle = pTransfer->pHandle;
    curl_easy_setopt(pHandle, CURLOPT_URL, pTransfer->url.c_str());
    curl_easy_setopt(pHandle, CURLOPT_WRITEFUNCTION, WriteCallback);
    curl_easy_setopt(pHandle, CURLOPT_WRITEDATA, &pTransfer->body);
    curl_easy_setopt(pHandle, CURLOPT_ERRORBUFFER, pTransfer->errorBuffer.data());
    curl_easy_setopt(pHandle, CURLOPT_PRIVATE, pTransfer.get());
    curl_easy_setopt(pHandle, CURLOPT_FOLLOWLOCATION, 1L);
    curl_easy_setopt(pHandle, CURLOPT_ACCEPT_ENCODING, ""); // Every encoding this curl can decode.
    curl_easy_setopt(pHandle, CURLOPT_NOSIGNAL, 1L);
    curl_easy_setopt(pHandle, CURLOPT_CONNECTTIMEOUT, 15L);
    curl_easy_setopt(pHandle, CURLOPT_TIMEOUT, 120L);

    curl_multi_add_handle(m_pMulti, pHandle);
    m_Transfers.push_back(std::move(pTransfer));
}

void DatabaseNative::Update()
{
    if (m_Transfers.empty())
    {
        return;
    }

    int running = 0;
    curl_multi_perform(m_pMulti, &running);

    int queued = 0;
    while (CURLMsg* pMessage = curl_multi_info_read(m_pMulti, &queued))
    {
        if (pMessage->msg != CURLMSG_DONE)
        {
            continue;
        }

        CURL* pHandle = pMessage->easy_handle;
        const CURLcode result = pMessage->data.result;
        curl_multi_remove_handle(m_pMulti, pHandle);

        auto it = std::find_if(m_Transfers.begin(), m_Transfers.end(),
            [pHandle](const std::unique_ptr<Transfer>& pTransfer) { return pTransfer->pHandle == pHandle; });
        if (it != m_Transfers.end())
        {
            std::unique_ptr<Transfer> pTransfer = std::move(*it);
            m_Transfers.erase(it);
            OnTransferDone(*pTransfer, result);
        }
        curl_easy_cleanup(pHandle);
    }
}

void DatabaseNative::OnTransferDone(Transfer& transfer, CURLcode result)
{
    // Taken out of the map before the callback runs, so the entry is gone once handled.
    auto node = m_Parent.m_Requests.extract(transfer.requestIndex);
    if (node.empty())
    {
        return;
    }
    const Database::DatabaseCallbacks& callbacks = node.mapped();

    long httpCode = 0;
    curl_easy_getinfo(transfer.pHandle, CURLINFO_RESPONSE_CODE, &httpCode);

    if (result != CURLE_OK || httpCode < 200 || httpCode >= 300)
    {
        std::stringstream errorMessage;
        if (result != CURLE_OK)
        {
            errorMessage << (transfer.errorBuffer[0] != '\0' ? transfer.errorBuffer.data() : curl_easy_strerror(result)) << " for " << transfer.url;
        }
        else
        {
            errorMessage << "HTTP " << httpCode << " for " << transfer.url;
        }

        // Not Log::Error(), which aborts: losing the network must not take the application down.
        Log::Warning() << "Database request " << transfer.requestIndex << ": " << errorMessage.str();
        callbacks.onDatabaseErrorCallback(errorMessage.str());
        return;
    }

    Log::Info() << "Database request " << transfer.requestIndex << ": downloaded " << transfer.body.size() << " bytes.";

    Json::Data data = Json::Data::parse(transfer.body, nullptr, false);
    if (data.is_discarded())
    {
        callbacks.onDatabaseErrorCallback("Failed to parse JSON");
    }
    else
    {
        callbacks.onAllObjectsReceivedCallback(data);
    }
}

} // namespace WingsOfSteel::Private

#endif // TARGET_PLATFORM_NATIVE
