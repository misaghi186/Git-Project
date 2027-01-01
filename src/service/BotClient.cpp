#include "BotClient.h"
#include <curl/curl.h>
#include "json.hpp"
#include <stdexcept>

using json = nlohmann::json;

static size_t WriteCallback(void* contents, size_t size, size_t nmemb, void* userp) {
    ((std::string*)userp)->append((char*)contents, size * nmemb);
    return size * nmemb;
}

BotClient::BotClient(const std::string& token, const std::string& baseUrl)
    :token(token),baseUrl(baseUrl),lastUpdateId(0){}


std::string BotClient::getUpdates(int timeout){
    CURL* curl = curl_easy_init();
    std::string response;
    std::string url = baseUrl + token + "/getUpdates?timeout=" + std::to_string(timeout)
        + "&offset=" + std::to_string(lastUpdateId +1);
    curl_easy_setopt(curl, CURLOPT_URL, url.c_str());
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, WriteCallback);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, &response);
    curl_easy_setopt(curl, CURLOPT_TIMEOUT, timeout + 10L);
    CURLcode res = curl_easy_perform(curl);
    curl_easy_cleanup(curl);
    if (res != CURLE_OK) throw std::runtime_error("Network error: " + std::string(curl_easy_strerror(res)));
    return response;
}

void BotClient::sendMessage(long chatId,const std::string& text){
    CURL* curl = curl_easy_init();
    std::string url = baseUrl + token + "/sendMessage";
    json payload = {{"chat_id",chatId},{"text",text}};
    std::string payloadStr = payload.dump();
    struct curl_slist* headers = nullptr;
    headers = curl_slist_append(headers, "Content-Type: application/json");
    curl_easy_setopt(curl, CURLOPT_URL, url.c_str());
    curl_easy_setopt(curl, CURLOPT_HTTPHEADER, headers);
    curl_easy_setopt(curl, CURLOPT_POSTFIELDS, payloadStr.c_str());
    curl_easy_perform(curl);
    curl_slist_free_all(headers);
    curl_easy_cleanup(curl);
}

void BotClient::setLastUpdateId(long id) {lastUpdateId = id;}