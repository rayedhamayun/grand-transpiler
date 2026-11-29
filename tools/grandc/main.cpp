// grandc: translates a source file between registered languages.
//
//   grandc input.java --to typescript -o output.ts
//   grandc input.java --emit-ir -o output.mlir
//   grandc input.mlir --to csharp
//   grandc input.ts --to java --show-plan
//   grandc input.ts --to java --llm-pass     (then improve idioms with Claude)
//   grandc --features
//   grandc --batch jobs.tsv   (many translations in one process, for tests)

#include "grand/Core/Transpiler.h"
#include "grand/Features/Lowering.h"
#include "grand/Post/IdiomPass.h"

#include <algorithm>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>

using namespace grand;

static void usage() {
  std::cerr << "usage: grandc <input> (--to <language> | --emit-ir) [-o <output>] "
               "[--class <name>] [--show-plan]\n"
               "              [--llm-pass [--llm-model <id>] [--llm-effort <level>]]\n";
  std::cerr << "       grandc --features\n";
  std::cerr << "       grandc --batch <jobs file>\n";
  std::cerr << "languages:";
  for (const LanguagePlugin *language : allLanguages())
    std::cerr << " " << language->name();
  std::cerr << "\n";
}

// Which features each language supports, and the lowerings that remove them.
static void printFeatures() {
  size_t width = std::string("feature").size();
  for (const FeatureInfo &info : allFeatures())
    width = std::max(width, std::string(info.name).size());
  auto pad = [](const std::string &text, size_t size) {
    return text + std::string(size > text.size() ? size - text.size() : 0, ' ');
  };
  std::cout << pad("feature", width);
  for (const LanguagePlugin *language : allLanguages())
    std::cout << "  " << language->name();
  std::cout << "  removed by\n";
  for (const FeatureInfo &info : allFeatures()) {
    std::cout << pad(info.name, width);
    for (const LanguagePlugin *language : allLanguages())
      std::cout << "  "
                << pad(language->profile().features.contains(info.id) ? "yes" : "-",
                       language->name().size());
    std::string removers;
    for (const Lowering &lowering : allLowerings())
      if (lowering.removes.contains(info.id))
        removers += (removers.empty() ? "" : ", ") + lowering.name;
    std::cout << "  " << (removers.empty() ? "-" : removers) << "\n";
  }
}

static void printPlan(const PlanTrace &trace, const std::string &target) {
  std::cerr << "features used: " << featureNames(trace.detected) << "\n";
  std::cerr << "not supported by " << target << ": " << featureNames(trace.unsupported) << "\n";
  unsigned step = 0;
  for (const PlanStep &applied : trace.steps)
    std::cerr << ++step << ". " << applied.lowering << ": " << featureNames(applied.before)
              << " -> " << featureNames(applied.after) << "\n";
}

static std::string extensionOf(const std::string &path) {
  size_t dot = path.find_last_of('.');
  return dot == std::string::npos ? "" : path.substr(dot + 1);
}

static std::string stemOf(const std::string &path) {
  size_t slash = path.find_last_of("/\\");
  std::string name = slash == std::string::npos ? path : path.substr(slash + 1);
  return name.substr(0, name.find_last_of('.'));
}

// Runs one translation per line of `jobsPath`, each `input<TAB>language<TAB>
// output<TAB>class`, and prints `ok<TAB>output` or `error<TAB>output<TAB>
// messages` for each. Starting grandc once for many translations is what makes
// the end-to-end tests fast.
static int runBatch(const std::string &jobsPath) {
  std::ifstream jobs(jobsPath);
  if (!jobs) {
    std::cerr << "grandc: cannot read " << jobsPath << "\n";
    return 1;
  }
  std::string line;
  while (std::getline(jobs, line)) {
    if (!line.empty() && line.back() == '\r')
      line.pop_back();
    if (line.empty())
      continue;
    std::vector<std::string> fields;
    size_t start = 0;
    for (size_t tab; (tab = line.find('\t', start)) != std::string::npos; start = tab + 1)
      fields.push_back(line.substr(start, tab - start));
    fields.push_back(line.substr(start));
    if (fields.size() != 4) {
      std::cout << "error\t" << line << "\tmalformed job\n";
      continue;
    }
    const std::string &input = fields[0], &output = fields[2];
    const LanguagePlugin *from = findLanguageByExtension(extensionOf(input));
    const LanguagePlugin *to = findLanguage(fields[1]);
    std::ifstream file(input, std::ios::binary);
    std::stringstream buffer;
    buffer << file.rdbuf();
    std::string messages;
    std::string result;
    Diagnostics diagnostics;
    if (!file || !from || !to) {
      messages = "cannot read the input or unknown language";
    } else {
      TranspileRequest request;
      request.source = buffer.str();
      request.fileName = input;
      request.from = from;
      request.to = to;
      request.options.className = fields[3];
      result = transpile(request, diagnostics);
      for (const Diagnostic &diagnostic : diagnostics.all())
        if (diagnostic.severity == Diagnostic::Severity::Error)
          messages += (messages.empty() ? "" : " | ") + diagnostic.format(input);
    }
    if (messages.empty()) {
      std::ofstream(output, std::ios::binary) << result;
      std::cout << "ok\t" << output << "\n";
    } else {
      std::cout << "error\t" << output << "\t" << messages << "\n";
    }
  }
  return 0;
}

int main(int argc, char **argv) {
  if (argc == 3 && std::string(argv[1]) == "--batch")
    return runBatch(argv[2]);
  std::string input, output, targetName, className;
  bool emitIR = false, showPlan = false, llmPass = false;
  IdiomPassOptions llmOptions;
  for (int i = 1; i < argc; ++i) {
    std::string arg = argv[i];
    auto next = [&]() -> std::string {
      if (i + 1 >= argc) {
        usage();
        std::exit(2);
      }
      return argv[++i];
    };
    if (arg == "--to")
      targetName = next();
    else if (arg == "-o")
      output = next();
    else if (arg == "--class")
      className = next();
    else if (arg == "--emit-ir")
      emitIR = true;
    else if (arg == "--show-plan")
      showPlan = true;
    else if (arg == "--llm-pass")
      llmPass = true;
    else if (arg == "--llm-model")
      llmOptions.model = next();
    else if (arg == "--llm-effort")
      llmOptions.effort = next();
    else if (arg == "--features") {
      printFeatures();
      return 0;
    }
    else if (input.empty())
      input = arg;
    else {
      usage();
      return 2;
    }
  }
  if (input.empty() || (targetName.empty() == !emitIR)) {
    usage();
    return 2;
  }

  std::ifstream file(input, std::ios::binary);
  if (!file) {
    std::cerr << "grandc: cannot read " << input << "\n";
    return 1;
  }
  std::stringstream buffer;
  buffer << file.rdbuf();

  std::string extension = extensionOf(input);
  const LanguagePlugin *from = findLanguageByExtension(extension);
  const LanguagePlugin *to = targetName.empty() ? nullptr : findLanguage(targetName);
  if (!emitIR && !to) {
    std::cerr << "grandc: unknown language '" << targetName << "'\n";
    usage();
    return 2;
  }
  if (!from && extension != "mlir") {
    std::cerr << "grandc: unknown input language for " << input << "\n";
    return 2;
  }

  EmitOptions options;
  options.className = className;
  // Java requires the class to match its file name.
  if (options.className.empty() && !output.empty() && extensionOf(output) == "java")
    options.className = stemOf(output);

  Diagnostics diagnostics;
  std::string result;
  PlanTrace trace;
  if (emitIR) {
    if (!from) {
      std::cerr << "grandc: input is already IR\n";
      return 2;
    }
    result = importToIR(buffer.str(), input, *from, diagnostics);
  } else if (!from) {
    result = emitFromIR(buffer.str(), *to, options, diagnostics, &trace);
  } else {
    TranspileRequest request;
    request.source = buffer.str();
    request.fileName = input;
    request.from = from;
    request.to = to;
    request.options = options;
    request.planTrace = &trace;
    result = transpile(request, diagnostics);
  }
  if (showPlan && to)
    printPlan(trace, to->name());

  // One cycle of the LLM pass after a successful translation. The names the
  // source program declares tell it which ones drivers may call.
  if (llmPass && to && !diagnostics.hasErrors()) {
    std::set<std::string> sourceNames;
    if (from)
      sourceNames = publicNames(buffer.str(), *from, options.className);
    auto client = createAnthropicClient();
    result = improveIdioms(result, *to, options, *client, llmOptions, diagnostics,
                           from ? &sourceNames : nullptr);
  }

  for (const Diagnostic &diagnostic : diagnostics.all())
    std::cerr << diagnostic.format(input) << "\n";
  if (diagnostics.hasErrors())
    return 1;

  if (output.empty()) {
    std::cout << result;
    return 0;
  }
  std::ofstream outFile(output, std::ios::binary);
  outFile << result;
  if (!outFile) {
    std::cerr << "grandc: cannot write " << output << "\n";
    return 1;
  }
  return 0;
}
