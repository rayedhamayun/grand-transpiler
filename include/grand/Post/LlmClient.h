#ifndef GRAND_POST_LLMCLIENT_H
#define GRAND_POST_LLMCLIENT_H

// A minimal client for asking a language model for one structured reply. The
// idiom pass only depends on LlmClient, so tests can substitute a fake.

#include "llvm/Support/Error.h"
#include "llvm/Support/JSON.h"

#include <memory>
#include <string>

namespace grand {

struct LlmRequest {
  std::string system;
  std::string user;
  // JSON schema the reply must match.
  llvm::json::Value schema = llvm::json::Object();
  std::string model = "claude-opus-5-5";
  // low, medium, high, xhigh or max.
  std::string effort = "high";
  unsigned maxTokens = 16000;
};

class LlmClient {
public:
  virtual ~LlmClient() = default;
  // The reply's JSON text, which matches `request.schema`, or an error.
  virtual llvm::Expected<std::string> complete(const LlmRequest &request) = 0;
};

// Calls the Claude Messages API over HTTPS. Credentials come from
// ANTHROPIC_API_KEY, else ANTHROPIC_AUTH_TOKEN (an OAuth token); the endpoint
// from ANTHROPIC_BASE_URL, else https://api.anthropic.com.
std::unique_ptr<LlmClient> createAnthropicClient();

// The request body and the reading of a response, exposed for tests.
llvm::json::Value buildMessagesRequest(const LlmRequest &request);
llvm::Expected<std::string> readMessagesResponse(long status, const std::string &body);

} // namespace grand

#endif // GRAND_POST_LLMCLIENT_H
