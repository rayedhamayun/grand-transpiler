#ifndef GRAND_POST_IDIOMPASS_H
#define GRAND_POST_IDIOMPASS_H

// The LLM pass after translation: asks a language model to rewrite the
// printed program as a developer of the target language would write it.
//
// A rewrite is kept only if it passes deterministic checks: it must parse with
// the target's grammar, and still contain every name that code outside the
// file may call (functions, globals, classes and their public members).
// Otherwise the translation is left as it was, with a warning saying why.

#include "grand/Core/Diagnostics.h"
#include "grand/Core/LanguagePlugin.h"
#include "grand/Post/LlmClient.h"

#include <set>
#include <string>

namespace grand {

struct IdiomPassOptions {
  // Rewrites to attempt, each starting from the last one kept.
  unsigned cycles = 1;
  std::string model = "claude-opus-5-5";
  std::string effort = "high";
};

// Returns the improved program, or `code` unchanged. Notes on what changed,
// and why a rewrite was rejected, are added to `diagnostics` as warnings.
// `sourceNames`, the public names of the program before translation, keeps
// helpers the translator generated, such as a tagged class, out of the names
// a rewrite must keep.
std::string improveIdioms(const std::string &code, const LanguagePlugin &language,
                          const EmitOptions &emitOptions, LlmClient &client,
                          const IdiomPassOptions &options, Diagnostics &diagnostics,
                          const std::set<std::string> *sourceNames = nullptr);

// The functions, globals, classes and public members of a program, found by
// importing it. Empty if it cannot be imported.
std::set<std::string> publicNames(const std::string &code, const LanguagePlugin &language,
                                  const std::string &programClass);

// The names a rewrite of `translation` must keep: its public names that the
// source program also has (all of them without `sourceNames`), and the
// program class and entry point that drivers call.
std::set<std::string> requiredNames(const std::string &translation,
                                    const LanguagePlugin &language,
                                    const EmitOptions &emitOptions,
                                    const std::set<std::string> *sourceNames = nullptr);

} // namespace grand

#endif // GRAND_POST_IDIOMPASS_H
