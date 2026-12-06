"""
llm_transpile.py - translate a program with Claude instead of grand-transpiler.

Used by test.py and experiment.py when the transpiler backend is "llm"
(--backend llm, or "transpiler_backend": "llm" in config.json). Each source
file is sent to the Claude API in one request, and the reply is written where
grandc would have written its output. The result is then built, run and
compared exactly like grandc's output.

The model gets the same contract grandc works to: the class or module name
the driver expects, the name of the function it calls, and the driver files
of both languages, so it knows how arguments are passed and results printed.

Settings, in the "llm" section of config.json (all optional):
    "model":      model id                     (default claude-opus-5-5)
    "effort":     low | medium | high | xhigh | max   (default high)
    "max_tokens": output token limit           (default 32000)
    "fallbacks":  "default" to let the API retry a refused request on another
                  model, or null to turn that off. The model that actually
                  answered is printed and recorded.

Credentials come from the environment: `ant auth login`, or ANTHROPIC_API_KEY
or ANTHROPIC_AUTH_TOKEN.

Requires: pip install anthropic
"""

import json
from dataclasses import dataclass, field
from pathlib import Path

DEFAULTS = {
    "model": "claude-opus-5-5",
    "effort": "high",
    "max_tokens": 32000,
    "fallbacks": "default",
}

FALLBACK_BETA = "server-side-fallback-2026-07-01"

LANGUAGE_NAMES = {"java": "Java", "cs": "C#", "typescript": "TypeScript"}

SYSTEM_PROMPT = """\
You translate programs between programming languages. The translation is \
compiled and run by a test harness that calls one function with integer \
arguments and compares what it prints with what the original program prints \
for the same arguments. Output must match exactly, character for character.

Rules:
- Translate the whole program, keeping its behaviour, including integer \
overflow, integer division and how values are printed by the driver.
- Keep the name of every function the source declares.
- Use only the target language's standard library. Do not read input or \
print anything yourself unless the source does: the driver does that.
- Reply with the complete source file of the translation and nothing else \
in the "code" field: no Markdown fences, no explanation inside the code \
beyond ordinary comments."""

OUTPUT_SCHEMA = {
    "type": "object",
    "properties": {
        "code": {
            "type": "string",
            "description": "The complete translated source file.",
        },
    },
    "required": ["code"],
    "additionalProperties": False,
}


@dataclass
class Usage:
    """Totals over every request of a run, for the summary and the sheet."""
    requests: int = 0
    input_tokens: int = 0
    output_tokens: int = 0
    models: set = field(default_factory=set)

    def describe(self):
        served = ", ".join(sorted(self.models)) or "none"
        return (
            f"{self.requests} requests, {self.input_tokens} input / "
            f"{self.output_tokens} output tokens, served by {served}"
        )


USAGE = Usage()

_client = None


def settings(config):
    merged = dict(DEFAULTS)
    merged.update(config.get("llm", {}) or {})
    return merged


def describe(config):
    """Short label for the spreadsheets, e.g. 'llm claude-opus-5-5 (high)'."""
    s = settings(config)
    return f"llm {s['model']} ({s['effort']})"


def _get_client():
    global _client

    if _client is None:
        try:
            import anthropic
        except ImportError as e:
            raise RuntimeError(
                "The anthropic package is not installed. "
                "Run: pip install anthropic"
            ) from e

        _client = anthropic.Anthropic()

    return _client


def preflight(config):
    """
    Check the package, credentials and model id with one free request.
    Returns a list of problems (empty if all is well).
    """
    try:
        import anthropic
    except ImportError:
        return ["llm: the anthropic package is not installed "
                "(pip install anthropic)"]

    model = settings(config)["model"]

    try:
        _get_client().models.retrieve(model)
    except anthropic.AuthenticationError:
        return ["llm: no valid Claude credentials. Run `ant auth login`, "
                "or set ANTHROPIC_API_KEY"]
    except anthropic.NotFoundError:
        return [f"llm: unknown model '{model}'"]
    except anthropic.APIConnectionError as e:
        return [f"llm: cannot reach the Claude API: {e}"]
    except anthropic.APIStatusError as e:
        return [f"llm: Claude API error {e.status_code}: {e.message}"]
    except Exception as e:  # e.g. no credentials found at all
        return [f"llm: {e}. Sign in with `ant auth login`, or set "
                f"ANTHROPIC_API_KEY"]

    return []


def _driver_files(config, language, class_name, function):
    """The driver files the harness puts next to code in this language."""
    base_dir = Path(config["_base_dir"])
    workspace = (
        config["language_commands"].get(language, {}).get("workspace", {})
    )

    files = []
    for name, template in workspace.items():
        path = Path(template)
        if not path.is_absolute():
            path = base_dir / path

        text = path.read_text(encoding="utf-8")
        text = text.replace("{{class_name}}", class_name)
        text = text.replace("{{function}}", function)
        text = text.replace("{{module}}", class_name)
        files.append((name, text))

    return files


def _contract(target_language, output_name, class_name, function):
    if target_language == "typescript":
        return (
            f"Write the TypeScript module {output_name}. The driver imports "
            f"`{function}` from it with "
            f'`import {{ {function} }} from "./{Path(output_name).stem}.ts"`, '
            f"so export `{function}` as a top-level function. The file is run "
            f"with Node's type stripping, so use only erasable TypeScript "
            f"syntax (no enums, namespaces or parameter properties)."
        )

    language = LANGUAGE_NAMES[target_language]
    return (
        f"Write the {language} file {output_name}. It must declare a public "
        f"class named `{class_name}` with a public static method "
        f"`{function}`, which the driver finds by name and calls with int "
        f"arguments. Do not declare a main method or an entry point: the "
        f"driver has one."
    )


def _prompt(config, source_language, target_language, source_text,
            source_name, output_name, class_name, function,
            source_class_name):
    src = LANGUAGE_NAMES.get(source_language, source_language)
    tgt = LANGUAGE_NAMES.get(target_language, target_language)

    parts = [
        f"Translate this {src} program to {tgt}.",
        "",
        _contract(target_language, output_name, class_name, function),
        "",
        f"<source file=\"{source_name}\" language=\"{src}\">",
        source_text,
        "</source>",
        "",
        f"The source is run with this {src} driver; its output is the "
        f"expected output:",
    ]

    for name, text in _driver_files(
        config, source_language, source_class_name, function
    ):
        parts += [f"<driver file=\"{name}\">", text, "</driver>"]

    parts += ["", f"Your translation is run with this {tgt} driver:"]

    for name, text in _driver_files(
        config, target_language, class_name, function
    ):
        parts += [f"<driver file=\"{name}\">", text, "</driver>"]

    return "\n".join(parts)


def _strip_fences(code):
    """Remove a Markdown fence if the model added one anyway."""
    lines = code.strip().splitlines()
    if len(lines) >= 2 and lines[0].startswith("```") and lines[-1] == "```":
        lines = lines[1:-1]
    return "\n".join(lines) + "\n"


def transpile(config, source_language, target_language, source_file,
              output_file, class_name, function, source_class_name=None):
    """
    Translate source_file into output_file with Claude.
    Raises RuntimeError with a readable message on failure.
    Returns a one-line description of the request (model, tokens).
    """
    import anthropic

    s = settings(config)
    source_file = Path(source_file)
    output_file = Path(output_file)

    prompt = _prompt(
        config, source_language, target_language,
        source_file.read_text(encoding="utf-8"),
        source_file.name, output_file.name, class_name, function,
        source_class_name or source_file.stem,
    )

    request = dict(
        model=s["model"],
        max_tokens=s["max_tokens"],
        system=SYSTEM_PROMPT,
        output_config={
            "effort": s["effort"],
            "format": {"type": "json_schema", "schema": OUTPUT_SCHEMA},
        },
        messages=[{"role": "user", "content": prompt}],
    )

    client = _get_client()

    try:
        if s.get("fallbacks"):
            stream = client.beta.messages.stream(
                betas=[FALLBACK_BETA], fallbacks=s["fallbacks"], **request
            )
        else:
            stream = client.messages.stream(**request)

        with stream as events:
            response = events.get_final_message()

    except anthropic.APIStatusError as e:
        raise RuntimeError(
            f"Claude API error {e.status_code}: {e.message}"
        ) from e
    except anthropic.APIConnectionError as e:
        raise RuntimeError(f"cannot reach the Claude API: {e}") from e

    USAGE.requests += 1
    USAGE.input_tokens += response.usage.input_tokens
    USAGE.output_tokens += response.usage.output_tokens
    USAGE.models.add(response.model)

    if response.stop_reason == "refusal":
        category = getattr(response.stop_details, "category", None)
        raise RuntimeError(f"the model declined (category: {category})")

    if response.stop_reason == "max_tokens":
        raise RuntimeError(
            f"the reply was cut off at max_tokens={s['max_tokens']}; "
            f"raise llm.max_tokens in config.json"
        )

    text = next((b.text for b in response.content if b.type == "text"), None)
    if text is None:
        raise RuntimeError("the reply had no text")

    try:
        code = json.loads(text)["code"]
    except (ValueError, KeyError) as e:
        raise RuntimeError(f"the reply was not the expected JSON: {e}") from e

    output_file.write_text(_strip_fences(code), encoding="utf-8")

    return (
        f"{response.model}, {response.usage.input_tokens} in / "
        f"{response.usage.output_tokens} out tokens"
    )
