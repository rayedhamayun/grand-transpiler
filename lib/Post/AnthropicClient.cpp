// The Claude Messages API over HTTPS with libcurl. There is no official C++
// SDK, so the request is built and the response read here.
//
// Requests use structured outputs (output_config.format) so the reply is JSON
// matching the caller's schema, and adaptive thinking, which Claude Opus 5.5
// uses when `thinking` is left out. On models that support it, the server-side
// refusal fallback is on: if the model declines, the API retries the request on
// a fallback model within the same call.

#include "grand/Post/LlmClient.h"

#include <curl/curl.h>

#include <chrono>
#include <cstdlib>
#include <mutex>
#include <set>
#include <thread>

using namespace grand;

namespace {

constexpr const char *kApiVersion = "2026-10-21";
constexpr const char *kFallbackBeta = "server-side-fallback-2026-07-01";
constexpr const char *kOAuthBeta = "oauth-2025-04-20";
// Retries after a rate limit, overload, server error or dropped connection.
constexpr unsigned kMaxRetries = 2;

bool supportsDefaultFallbacks(const std::string &model) {
  static const std::set<std::string> models = {"claude-fable-5-2", "claude-fable-5-1",
                                               "claude-opus-5-5", "claude-opus-5",
                                               "claude-sonnet-5-5"};
  return models.count(model) != 0;
}

std::string environment(const char *name) {
  const char *value = std::getenv(name);
  return value ? value : "";
}

size_t appendBody(char *data, size_t size, size_t count, void *out) {
  static_cast<std::string *>(out)->append(data, size * count);
  return size * count;
}

// Records the retry-after header, in seconds.
size_t readHeader(char *data, size_t size, size_t count, void *out) {
  std::string line(data, size * count);
  const std::string name = "retry-after:";
  if (line.size() > name.size()) {
    std::string start = line.substr(0, name.size());
    for (char &c : start)
      c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    if (start == name)
      *static_cast<long *>(out) = std::strtol(line.c_str() + name.size(), nullptr, 10);
  }
  return size * count;
}

bool shouldRetry(long status) {
  return status == 408 || status == 409 || status == 429 || status >= 500;
}

class AnthropicClient : public LlmClient {
public:
  AnthropicClient() {
    static std::once_flag initialised;
    std::call_once(initialised, [] { curl_global_init(CURL_GLOBAL_DEFAULT); });
  }

  llvm::Expected<std::string> complete(const LlmRequest &request) override {
    std::string apiKey = environment("ANTHROPIC_API_KEY");
    std::string token = environment("ANTHROPIC_AUTH_TOKEN");
    if (apiKey.empty() && token.empty())
      return llvm::createStringError(
          "no Claude API credentials: set ANTHROPIC_API_KEY, or ANTHROPIC_AUTH_TOKEN");
    std::string base = environment("ANTHROPIC_BASE_URL");
    if (base.empty())
      base = "https://api.anthropic.com";
    while (!base.empty() && base.back() == '/')
      base.pop_back();

    std::string body;
    llvm::raw_string_ostream os(body);
    os << buildMessagesRequest(request);

    std::vector<std::string> betas;
    if (supportsDefaultFallbacks(request.model))
      betas.push_back(kFallbackBeta);
    std::vector<std::string> headers = {"content-type: application/json",
                                        std::string("anthropic-version: ") + kApiVersion};
    if (!apiKey.empty()) {
      headers.push_back("x-api-key: " + apiKey);
    } else {
      headers.push_back("authorization: Bearer " + token);
      betas.push_back(kOAuthBeta);
    }
    if (!betas.empty()) {
      std::string joined;
      for (const std::string &beta : betas)
        joined += (joined.empty() ? "" : ",") + beta;
      headers.push_back("anthropic-beta: " + joined);
    }

    for (unsigned attempt = 0;; ++attempt) {
      std::string response;
      long status = 0, retryAfter = -1;
      std::string failure = post(base + "/v1/messages", headers, body, response, status,
                                 retryAfter);
      bool retryable = !failure.empty() || shouldRetry(status);
      if (!retryable || attempt == kMaxRetries) {
        if (!failure.empty())
          return llvm::createStringError("cannot reach the Claude API: " + failure);
        return readMessagesResponse(status, response);
      }
      long wait = retryAfter >= 0 ? retryAfter : 1L << attempt;
      std::this_thread::sleep_for(std::chrono::seconds(std::min(wait, 60L)));
    }
  }

private:
  // Returns a description of a transport failure, or empty.
  static std::string post(const std::string &url, const std::vector<std::string> &headers,
                          const std::string &body, std::string &response, long &status,
                          long &retryAfter) {
    CURL *curl = curl_easy_init();
    if (!curl)
      return "libcurl failed to start";
    curl_slist *list = nullptr;
    for (const std::string &header : headers)
      list = curl_slist_append(list, header.c_str());
    curl_easy_setopt(curl, CURLOPT_URL, url.c_str());
    curl_easy_setopt(curl, CURLOPT_HTTPHEADER, list);
    curl_easy_setopt(curl, CURLOPT_POSTFIELDS, body.c_str());
    curl_easy_setopt(curl, CURLOPT_POSTFIELDSIZE, static_cast<long>(body.size()));
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, appendBody);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, &response);
    curl_easy_setopt(curl, CURLOPT_HEADERFUNCTION, readHeader);
    curl_easy_setopt(curl, CURLOPT_HEADERDATA, &retryAfter);
    curl_easy_setopt(curl, CURLOPT_CONNECTTIMEOUT, 30L);
#ifdef _WIN32
    // Trust the certificates Windows trusts, so HTTPS works without the CA
    // bundle of the MSYS2 installation libcurl came from.
    curl_easy_setopt(curl, CURLOPT_SSL_OPTIONS, static_cast<long>(CURLSSLOPT_NATIVE_CA));
#endif
    // A rewrite with thinking can take minutes.
    curl_easy_setopt(curl, CURLOPT_TIMEOUT, 600L);
    CURLcode code = curl_easy_perform(curl);
    curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &status);
    curl_slist_free_all(list);
    curl_easy_cleanup(curl);
    return code == CURLE_OK ? "" : curl_easy_strerror(code);
  }
};

} // namespace

llvm::json::Value grand::buildMessagesRequest(const LlmRequest &request) {
  llvm::json::Object format{{"type", "json_schema"}, {"schema", request.schema}};
  llvm::json::Object body{
      {"model", request.model},
      {"max_tokens", static_cast<int64_t>(request.maxTokens)},
      {"system", request.system},
      {"messages", llvm::json::Array{llvm::json::Object{{"role", "user"},
                                                        {"content", request.user}}}},
      {"output_config",
       llvm::json::Object{{"effort", request.effort}, {"format", std::move(format)}}},
  };
  // Route a refusal to the fallback model the API picks for its category.
  if (supportsDefaultFallbacks(request.model))
    body["fallbacks"] = "default";
  return body;
}

llvm::Expected<std::string> grand::readMessagesResponse(long status, const std::string &body) {
  llvm::Expected<llvm::json::Value> parsed = llvm::json::parse(body);
  if (!parsed) {
    llvm::consumeError(parsed.takeError());
    return llvm::createStringError("the Claude API returned status " + std::to_string(status) +
                                   " and a body that is not JSON");
  }
  const llvm::json::Object *object = parsed->getAsObject();
  if (!object)
    return llvm::createStringError("the Claude API returned an unexpected response");

  if (status != 200) {
    std::string message = "status " + std::to_string(status);
    if (const llvm::json::Object *error = object->getObject("error")) {
      if (auto type = error->getString("type"))
        message += " (" + type->str() + ")";
      if (auto text = error->getString("message"))
        message += ": " + text->str();
    }
    return llvm::createStringError("the Claude API returned " + message);
  }

  std::string stopReason = object->getString("stop_reason").value_or("").str();
  if (stopReason == "refusal") {
    std::string category;
    if (const llvm::json::Object *details = object->getObject("stop_details"))
      if (auto value = details->getString("category"))
        category = " (" + value->str() + ")";
    return llvm::createStringError("the model declined the request" + category);
  }
  if (stopReason == "max_tokens")
    return llvm::createStringError("the reply was cut off at max_tokens");

  std::string text;
  if (const llvm::json::Array *content = object->getArray("content"))
    for (const llvm::json::Value &block : *content)
      if (const llvm::json::Object *blockObject = block.getAsObject())
        if (blockObject->getString("type") == "text")
          text += blockObject->getString("text").value_or("").str();
  if (text.empty())
    return llvm::createStringError("the reply has no text (stop reason '" + stopReason + "')");
  return text;
}

std::unique_ptr<LlmClient> grand::createAnthropicClient() {
  return std::make_unique<AnthropicClient>();
}
