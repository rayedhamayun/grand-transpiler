// The LLM pass with a fake client, and the Claude API request and response
// handling, none of which needs the network.

#include "grand/Core/Transpiler.h"
#include "grand/Post/IdiomPass.h"

#include <gtest/gtest.h>

#include <string>

using namespace grand;

namespace {

class FakeClient : public LlmClient {
public:
  std::string reply;
  std::string failure;
  LlmRequest last;
  unsigned calls = 0;

  llvm::Expected<std::string> complete(const LlmRequest &request) override {
    ++calls;
    last = request;
    if (!failure.empty())
      return llvm::createStringError(failure);
    return reply;
  }
};

std::string replyWith(const std::string &code, const std::vector<std::string> &changes) {
  llvm::json::Array list;
  for (const std::string &change : changes)
    list.push_back(change);
  std::string out;
  llvm::raw_string_ostream os(out);
  os << llvm::json::Value(llvm::json::Object{{"code", code}, {"changes", std::move(list)}});
  return out;
}

bool hasMessage(const Diagnostics &diagnostics, const std::string &text) {
  for (const Diagnostic &diagnostic : diagnostics.all())
    if (diagnostic.message.find(text) != std::string::npos)
      return true;
  return false;
}

const char *kSource = R"(
  function twice(n: number): number { return n * 2; }
  export function run(): void {
    let v: any = 1;
    v = "one";
    console.log(v);
    console.log(twice(3));
  })";

struct Translation {
  std::string java;
  std::set<std::string> sourceNames;
  EmitOptions options;
};

Translation translateToJava() {
  Translation out;
  TranspileRequest request;
  request.source = kSource;
  request.fileName = "input.ts";
  request.from = findLanguage("typescript");
  request.to = findLanguage("java");
  request.options.className = "Prog";
  Diagnostics diagnostics;
  out.java = transpile(request, diagnostics);
  out.options = request.options;
  out.sourceNames = publicNames(kSource, *request.from, "Prog");
  return out;
}

const char *kIdiomaticJava = R"(public class Prog {
    public static int twice(int n) {
        return n * 2;
    }

    public static void run() {
        Object v = 1;
        v = "one";
        System.out.println(v);
        System.out.println(twice(3));
    }
}
)";

TEST(IdiomPass, GeneratedHelpersAreNotRequiredNames) {
  Translation t = translateToJava();
  ASSERT_NE(t.java.find("class IntOrString"), std::string::npos) << t.java;
  std::set<std::string> required =
      requiredNames(t.java, *findLanguage("java"), t.options, &t.sourceNames);
  EXPECT_TRUE(required.count("Prog"));
  EXPECT_TRUE(required.count("run"));
  EXPECT_TRUE(required.count("twice"));
  EXPECT_FALSE(required.count("IntOrString"));
  EXPECT_FALSE(required.count("ofInt"));
}

TEST(IdiomPass, AcceptsARewriteThatParsesAndKeepsNames) {
  Translation t = translateToJava();
  FakeClient client;
  client.reply = replyWith(kIdiomaticJava, {"Replaced the IntOrString helper with Object."});
  Diagnostics diagnostics;
  std::string result = improveIdioms(t.java, *findLanguage("java"), t.options, client,
                                     IdiomPassOptions(), diagnostics, &t.sourceNames);
  EXPECT_EQ(result, kIdiomaticJava);
  EXPECT_EQ(client.calls, 1u);
  EXPECT_TRUE(hasMessage(diagnostics, "llm pass: Replaced the IntOrString helper with Object."));

  // The request names the language, the names to keep and the program.
  EXPECT_EQ(client.last.model, "claude-opus-5-5");
  EXPECT_NE(client.last.user.find("Language: Java"), std::string::npos);
  EXPECT_NE(client.last.user.find("Names to keep: Prog, run, twice"), std::string::npos)
      << client.last.user;
  EXPECT_NE(client.last.user.find("class IntOrString"), std::string::npos);
}

TEST(IdiomPass, RejectsARewriteWithASyntaxError) {
  Translation t = translateToJava();
  FakeClient client;
  client.reply = replyWith("public class Prog { void run( {", {"Broke it."});
  Diagnostics diagnostics;
  std::string result = improveIdioms(t.java, *findLanguage("java"), t.options, client,
                                     IdiomPassOptions(), diagnostics, &t.sourceNames);
  EXPECT_EQ(result, t.java);
  EXPECT_TRUE(hasMessage(diagnostics, "rejected the rewrite because it has a syntax error"));
  EXPECT_FALSE(hasMessage(diagnostics, "Broke it."));
}

TEST(IdiomPass, RejectsARewriteThatDropsACalledName) {
  Translation t = translateToJava();
  std::string renamed = kIdiomaticJava;
  renamed.replace(renamed.find("void run()"), 10, "void main()");
  FakeClient client;
  client.reply = replyWith(renamed, {"Renamed run."});
  Diagnostics diagnostics;
  std::string result = improveIdioms(t.java, *findLanguage("java"), t.options, client,
                                     IdiomPassOptions(), diagnostics, &t.sourceNames);
  EXPECT_EQ(result, t.java);
  EXPECT_TRUE(hasMessage(diagnostics, "it no longer has run"));
}

TEST(IdiomPass, KeepsTheTranslationWhenTheCallFails) {
  Translation t = translateToJava();
  FakeClient client;
  client.failure = "no Claude API credentials";
  Diagnostics diagnostics;
  std::string result = improveIdioms(t.java, *findLanguage("java"), t.options, client,
                                     IdiomPassOptions(), diagnostics, &t.sourceNames);
  EXPECT_EQ(result, t.java);
  EXPECT_FALSE(diagnostics.hasErrors());
  EXPECT_TRUE(hasMessage(diagnostics, "no Claude API credentials; kept the translation"));

  client.failure.clear();
  client.reply = "not json";
  Diagnostics again;
  EXPECT_EQ(improveIdioms(t.java, *findLanguage("java"), t.options, client, IdiomPassOptions(),
                          again, &t.sourceNames),
            t.java);
  EXPECT_TRUE(hasMessage(again, "the reply is not a rewrite"));
}

TEST(IdiomPass, RunsOneCycleByDefault) {
  Translation t = translateToJava();
  FakeClient client;
  client.reply = replyWith(kIdiomaticJava, {});
  Diagnostics diagnostics;
  improveIdioms(t.java, *findLanguage("java"), t.options, client, IdiomPassOptions(),
                diagnostics, &t.sourceNames);
  EXPECT_EQ(client.calls, 1u);

  IdiomPassOptions two;
  two.cycles = 2;
  FakeClient twice;
  twice.reply = replyWith(kIdiomaticJava, {});
  Diagnostics more;
  improveIdioms(t.java, *findLanguage("java"), t.options, twice, two, more, &t.sourceNames);
  // The second cycle sees the first rewrite, which the model leaves as it is.
  EXPECT_EQ(twice.calls, 2u);
  EXPECT_NE(twice.last.user.find("Object v = 1;"), std::string::npos);
  EXPECT_TRUE(hasMessage(more, "llm pass 2: the model made no changes"));
}

TEST(ClaudeRequest, UsesStructuredOutputsEffortAndFallbacks) {
  LlmRequest request;
  request.system = "system text";
  request.user = "user text";
  request.schema = llvm::json::Object{{"type", "object"}};
  llvm::json::Value body = buildMessagesRequest(request);
  const llvm::json::Object &object = *body.getAsObject();
  EXPECT_EQ(object.getString("model"), "claude-opus-5-5");
  EXPECT_EQ(object.getInteger("max_tokens"), 16000);
  EXPECT_EQ(object.getString("system"), "system text");
  EXPECT_EQ(object.getString("fallbacks"), "default");
  // Thinking is left out: Claude Opus 5.5 always thinks adaptively.
  EXPECT_EQ(object.get("thinking"), nullptr);
  const llvm::json::Object *config = object.getObject("output_config");
  ASSERT_NE(config, nullptr);
  EXPECT_EQ(config->getString("effort"), "high");
  EXPECT_EQ(config->getObject("format")->getString("type"), "json_schema");
  const llvm::json::Array &messages = *object.getArray("messages");
  EXPECT_EQ(messages[0].getAsObject()->getString("content"), "user text");

  request.model = "claude-haiku-5-5";
  EXPECT_EQ(buildMessagesRequest(request).getAsObject()->get("fallbacks"), nullptr);
}

TEST(ClaudeResponse, ReadsTextAndReportsFailures) {
  auto text = readMessagesResponse(
      200, R"({"stop_reason":"end_turn","content":[{"type":"thinking","thinking":""},
               {"type":"text","text":"{\"code\":"},{"type":"text","text":"\"x\"}"}]})");
  ASSERT_TRUE(static_cast<bool>(text));
  EXPECT_EQ(*text, R"({"code":"x"})");

  auto refusal = readMessagesResponse(
      200, R"({"stop_reason":"refusal","stop_details":{"category":"cyber"},"content":[]})");
  ASSERT_FALSE(static_cast<bool>(refusal));
  EXPECT_EQ(llvm::toString(refusal.takeError()), "the model declined the request (cyber)");

  auto truncated = readMessagesResponse(200, R"({"stop_reason":"max_tokens","content":[]})");
  ASSERT_FALSE(static_cast<bool>(truncated));
  EXPECT_NE(llvm::toString(truncated.takeError()).find("max_tokens"), std::string::npos);

  auto error = readMessagesResponse(
      401, R"({"type":"error","error":{"type":"authentication_error","message":"bad key"}})");
  ASSERT_FALSE(static_cast<bool>(error));
  EXPECT_EQ(llvm::toString(error.takeError()),
            "the Claude API returned status 401 (authentication_error): bad key");
}

} // namespace
