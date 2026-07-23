#pragma once

#include <curl/curl.h>
#include <spdlog/spdlog.h>

#include <memory>
#include <string>
#include <vector>

// Shared cURL helpers used by the remote LLM clients (OpenAI-compatible and
// Gemini). Centralizes handle lifetime management, response buffering, JSON
// string escaping, and the request/perform boilerplate.
namespace curl_http {

// Escapes a string for safe embedding inside a JSON string literal.
std::string escape_json(const std::string& input);

// RAII wrapper around a cURL easy handle and its header list.
struct CurlRequest {
    CURL* handle{nullptr};
    curl_slist* headers{nullptr};

    CurlRequest() = default;
    CurlRequest(const CurlRequest&) = delete;
    CurlRequest& operator=(const CurlRequest&) = delete;

    CurlRequest(CurlRequest&& other) noexcept
        : handle(other.handle),
          headers(other.headers)
    {
        other.handle = nullptr;
        other.headers = nullptr;
    }

    CurlRequest& operator=(CurlRequest&& other) noexcept
    {
        if (this != &other) {
            cleanup();
            handle = other.handle;
            headers = other.headers;
            other.handle = nullptr;
            other.headers = nullptr;
        }
        return *this;
    }

    ~CurlRequest() { cleanup(); }

private:
    void cleanup();
};

// Creates an initialized request handle, staging the CA bundle on Windows.
// Throws std::runtime_error on failure.
CurlRequest create_curl_request(const std::shared_ptr<spdlog::logger>& logger);

// Configures a JSON POST request. "Content-Type: application/json" is always
// added; extra_headers (e.g. an Authorization header) are appended verbatim.
void configure_json_post(CurlRequest& request,
                         const std::string& api_url,
                         const std::string& payload,
                         long timeout_seconds,
                         const std::vector<std::string>& extra_headers,
                         std::string& response_buffer);

// Performs the request and returns the HTTP status code. Throws
// std::runtime_error on a transport-level failure.
long perform_request(CurlRequest& request, const std::shared_ptr<spdlog::logger>& logger);

} // namespace curl_http
