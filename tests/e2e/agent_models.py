from __future__ import annotations

import argparse
import base64
import json
import os
import re
import socket
import sys
import time
import urllib.error
import urllib.request
from dataclasses import dataclass, replace
from datetime import date
from pathlib import Path
from typing import Any

DEFAULT_TIMEOUT = 30.0
RETRY_SLEEP = 1.0
THROTTLE_SLEEP = 20.0
THROTTLE_WAITS = 4
CHARS_PER_TOKEN = 4
QUOTA_STATUSES = (402, 429)
SYSTEMONE_MAX_OPTIONS = 64


class ModelError(Exception):
    pass


class MissingKey(ModelError):
    pass


class NoModelAvailable(ModelError):
    def __init__(self, reasons: dict[str, str]):
        self.reasons = dict(reasons)
        detail = ", ".join(f"{model}: {reason}" for model, reason in self.reasons.items())
        super().__init__(f"no model available ({detail})")


class BudgetExceeded(ModelError):
    def __init__(self, message: str, *, spent_usd: float, calls: int):
        self.spent_usd = spent_usd
        self.calls = calls
        super().__init__(message)


class _Retire(Exception):
    pass


class _Quota(_Retire):
    pass


class _Rejected(_Retire):
    pass


class _TryNext(Exception):
    pass


@dataclass(frozen=True)
class ModelSpec:
    id: str
    provider: str
    surface: str
    context: int | None
    vision: bool
    free: bool
    usd_per_mtok_in: float = 0.0
    usd_per_mtok_out: float = 0.0
    free_until: str | None = None
    note: str = ""


REGISTRY: dict[str, ModelSpec] = {
    spec.id: spec
    for spec in (
        ModelSpec(
            "clef-flash", "xplabs", "systemone", 65_536, False, True,
            note="1e12 tok/day, free without a card",
        ),
        ModelSpec(
            "clef", "xplabs", "systemone", 65_536, True, True,
            note="16,384 context with images; multimodal per description, text per catalog row",
        ),
        ModelSpec(
            "jev-latest:free", "xplabs", "systemone", 32_000, False, True,
            note="context shared by state and questions; free-only spelling, needs a card and a settled $1",
        ),
        ModelSpec(
            "gpt-6-luna-decisions:free", "xplabs", "decisions", 922_000, True, True,
            usd_per_mtok_in=0.10,
            note="free-only spelling: refused, never billed, once the allowance is spent",
        ),
        ModelSpec(
            "deepseek-v4.1-flash-1017", "xplabs", "chat", 1_048_576, True, True,
            note="3.75M in / 750k out per day",
        ),
        ModelSpec(
            "jev-1.13-free", "opencode", "systemone", 32_000, False, True,
            note="OpenCode publishes no context; the Jev family shares 32,000",
        ),
        ModelSpec(
            "deepseek-v4.1-flash-free", "opencode", "chat", None, False, True,
            note="context not published",
        ),
        ModelSpec(
            "glm-5.3-flash-free", "opencode", "chat", None, False, True,
            note="context not published",
        ),
        ModelSpec(
            "nvidia/nemotron-3-ultra-550b-a55b:free", "openrouter", "chat", 1_000_000, False, True,
            note="verified 2026-10-21: one JSON action in 5.9 s",
        ),
        ModelSpec(
            "poolside/laguna-xs-2.1:free", "openrouter", "chat", 262_144, False, True,
            note="verified 2026-10-21: one JSON action in 0.3 s",
        ),
        ModelSpec(
            "nvidia/nemotron-3-nano-omni-30b-a3b-reasoning:free", "openrouter", "chat", 256_000,
            True, True,
            note="multimodal (image in); upstream capacity is shared, so it can 502",
        ),
        ModelSpec(
            "liquid/lfm-2.5-2.6b:free", "openrouter", "chat", 65_536, False, True,
            note="verified 2026-10-21: one JSON action in 16.6 s, a slow last resort",
        ),
        ModelSpec(
            "dots-studio/dots-3-note-preview:free", "openrouter", "chat", 512_000, True, True,
            note="verified 2026-10-21 with an image; text alone spends its budget on reasoning",
        ),
        ModelSpec(
            "openrouter/free", "openrouter", "chat", 200_000, True, True,
            note="OpenRouter's own router over the free tier; picks a model per request",
        ),
    )
}

SURFACES: dict[tuple[str, str], tuple[str, str]] = {
    ("xplabs", "chat"): ("https://api.experientiallabs.ai/v1/chat/completions", "XPL_SK_AGENT"),
    ("xplabs", "systemone"): ("https://api.experientiallabs.ai/v1/systemone", "XPL_SK_AGENT"),
    ("xplabs", "decisions"): ("https://api.experientiallabs.ai/v1/decisions", "XPL_SK_AGENT"),
    ("opencode", "chat"): ("https://opencode.ai/inference/openai/v1/chat/completions", "OC_SK_AGENT"),
    ("opencode", "systemone"): ("https://opencode.ai/inference/systemone/v1/systemone", "OC_SK_AGENT"),
    ("openrouter", "chat"): ("https://openrouter.ai/api/v1/chat/completions", "OPENROUTER_API_KEY"),
}

EXTRA_HEADERS: dict[str, dict[str, str]] = {
    "openrouter": {
        "HTTP-Referer": "https://github.com/Kenja-mc/Cataclysm-BN",
        "X-Title": "Cataclysm-BN agentic playtest",
    },
}

ENV_FILE_VAR = "OPENROUTER_ENV_FILE"

POOLS: dict[str, list[str]] = {
    "vision": [
        "gpt-6-luna-decisions:free",
        "deepseek-v4.1-flash-1017",
        "clef",
        "clef-flash",
        "jev-latest:free",
        "jev-1.13-free",
        "deepseek-v4.1-flash-free",
        "glm-5.3-flash-free",
    ],
    "text": [
        "clef-flash",
        "jev-latest:free",
        "jev-1.13-free",
        "deepseek-v4.1-flash-free",
        "glm-5.3-flash-free",
    ],
    "openrouter-text": [
        "nvidia/nemotron-3-ultra-550b-a55b:free",
        "poolside/laguna-xs-2.1:free",
        "openrouter/free",
        "nvidia/nemotron-3-nano-omni-30b-a3b-reasoning:free",
        "liquid/lfm-2.5-2.6b:free",
    ],
    "openrouter-vision": [
        "dots-studio/dots-3-note-preview:free",
        "openrouter/free",
        "nvidia/nemotron-3-nano-omni-30b-a3b-reasoning:free",
    ],
}


def usable(spec: ModelSpec, *, today: date | None = None) -> bool:
    if not spec.free:
        return False
    if spec.free_until is None:
        return True
    return (today or date.today()) <= date.fromisoformat(spec.free_until)


def pool(name: str) -> list[str]:
    if name not in POOLS:
        raise ValueError(f"unknown pool {name!r}; expected one of {sorted(POOLS)}")
    return [model for model in POOLS[name] if usable(REGISTRY[model])]


_ENV_LINE = re.compile(r"^(?:export\s+)?([A-Za-z_][A-Za-z0-9_]*)\s*=\s*(.*)$")
_LOADED_ENV_FILES: set[str] = set()
_env_file_error = ""


def _env_pair(line: str) -> tuple[str, str] | None:
    text = line.strip()
    if not text or text.startswith("#"):
        return None
    match = _ENV_LINE.match(text)
    if match is None:
        return None
    value = match.group(2).strip()
    if len(value) >= 2 and value[0] == value[-1] and value[0] in "'\"":
        value = value[1:-1]
    else:
        value = value.split(" #", 1)[0].rstrip()
    return match.group(1), value


def load_env_file(path: str | None = None) -> list[str]:
    global _env_file_error
    path = path or os.environ.get(ENV_FILE_VAR) or ""
    if not path or path in _LOADED_ENV_FILES:
        return []
    _LOADED_ENV_FILES.add(path)
    try:
        lines = Path(path).expanduser().read_text(encoding="utf-8").splitlines()
    except OSError as error:
        _env_file_error = f"{ENV_FILE_VAR}={path} could not be read ({error.strerror or error})"
        return []
    _env_file_error = ""
    added: list[str] = []
    for line in lines:
        pair = _env_pair(line)
        if pair is None:
            continue
        name, value = pair
        if not value or os.environ.get(name):
            continue
        os.environ[name] = value
        added.append(name)
    return added


def env_key(name: str) -> str:
    key = os.environ.get(name, "")
    if not key:
        load_env_file()
        key = os.environ.get(name, "")
    return key


def estimate_tokens(text: str) -> int:
    return -(-len(text) // CHARS_PER_TOKEN) if text else 0


def compact_state(
    text: str, *, context: int, reserve_tokens: int = 0
) -> tuple[str, bool]:
    budget = max(64, context - reserve_tokens)
    if estimate_tokens(text) <= budget:
        return text, False
    keep_chars = budget * CHARS_PER_TOKEN
    lines = text.splitlines() or [text]
    kept: list[str] = []
    used = 0
    for line in reversed(lines):
        add = len(line) + 1
        if kept and used + add > keep_chars:
            break
        kept.append(line)
        used += add
        if used >= keep_chars:
            break
    kept.reverse()
    if len(kept) == 1 and used > keep_chars:
        kept = [kept[0][-keep_chars:]]
    dropped = len(lines) - len(kept)
    summary = ""
    if dropped >= 1 and len(lines[0]) <= 200 and lines[0] != kept[0]:
        summary = lines[0] + "\n"
        dropped -= 1
    marker = f"[compacted: {dropped} of {len(lines)} earlier lines omitted]"
    return f"{summary}{marker}\n" + "\n".join(kept), True


@dataclass(frozen=True)
class Question:
    qid: str
    instructions: str
    kind: str = "choice"
    choices: dict[str, str] | None = None
    levels: tuple[str, ...] = ()

    def __post_init__(self) -> None:
        if self.kind not in ("choice", "noul", "score"):
            raise ValueError(f"unknown question kind {self.kind!r}")
        if self.kind == "choice" and not self.choices:
            raise ValueError("a choice question needs a criteria/choices map")
        if self.kind == "choice" and not 2 <= len(self.choices or {}) <= 255:
            raise ValueError("a choice question needs 2 to 255 options")
        if self.kind == "score" and not 2 <= len(self.levels) <= 10:
            raise ValueError("a score question needs 2 to 10 levels")


@dataclass(frozen=True)
class Answer:
    kind: str
    value: str | float
    confidence: float
    tokens_in: int
    tokens_out: int
    measured: bool


@dataclass(frozen=True)
class Decision:
    action_id: str
    confidence: float
    model: str
    tokens_in: int
    tokens_out: int
    usd: float
    measured: bool
    exhausted: tuple[str, ...]


def _clamp(value: float) -> float:
    return 0.0 if value < 0.0 else 1.0 if value > 1.0 else value


def _first_number(source: dict[str, Any], keys: tuple[str, ...]) -> float | None:
    for key in keys:
        value = source.get(key)
        if isinstance(value, (int, float)) and not isinstance(value, bool):
            return float(value)
    return None


def _argmax(mapping: dict[str, float], allowed: set[str] | None) -> tuple[str, float] | None:
    best: tuple[str, float] | None = None
    for option, probability in mapping.items():
        if allowed is not None and option not in allowed:
            continue
        if best is None or probability > best[1]:
            best = (option, float(probability))
    return best


def _json_objects(text: str) -> list[str]:
    found: list[str] = []
    depth = 0
    start = 0
    for index, char in enumerate(text):
        if char == "{":
            if depth == 0:
                start = index
            depth += 1
        elif char == "}" and depth:
            depth -= 1
            if depth == 0:
                found.append(text[start : index + 1])
    found.sort(key=len, reverse=True)
    return found


CHAT_ACTION_KEYS = ("action", "action_id", "choice", "answer", "id")


def _parse_chat_choice(
    text: str, choices: dict[str, str]
) -> tuple[str, float] | None:
    for candidate in _json_objects(text):
        try:
            payload = json.loads(candidate)
        except ValueError:
            continue
        if not isinstance(payload, dict):
            continue
        for key in CHAT_ACTION_KEYS:
            value = payload.get(key)
            if isinstance(value, str) and value in choices:
                confidence = _first_number(payload, ("confidence", "probability", "prob"))
                return value, _clamp(confidence if confidence is not None else 0.5)
        probabilities = payload.get("probabilities")
        if isinstance(probabilities, dict):
            numbers = {
                option: value
                for option, value in probabilities.items()
                if option in choices and isinstance(value, (int, float))
            }
            best = _argmax(numbers, set(choices))
            if best is not None:
                return best[0], _clamp(best[1])
    named = [option for option in choices if re.search(rf"\b{re.escape(option)}\b", text)]
    if len(named) == 1 and text.strip():
        return named[0], 0.5
    return None


def _parse_systemone_answer(
    answer: dict[str, Any], choices: dict[str, str] | None
) -> tuple[str, str | float, float]:
    kind = answer.get("type")
    if kind == "choice":
        probabilities = {
            option: float(value)
            for option, value in (answer.get("probabilities") or {}).items()
            if isinstance(value, (int, float))
        }
        chosen = answer.get("choice")
        confidence = _first_number(answer, ("confidence",))
        if not isinstance(chosen, str) or (choices is not None and chosen not in choices):
            best = _argmax(probabilities, set(choices) if choices else None)
            if best is None:
                raise _TryNext("choice answer names no known option")
            chosen, confidence = best[0], confidence if confidence is not None else best[1]
        if confidence is None:
            confidence = probabilities.get(chosen, 0.5)
        return "choice", chosen, _clamp(confidence)
    if kind == "noul":
        value = answer.get("noul")
        if not isinstance(value, (int, float)):
            raise _TryNext("noul answer carries no probability")
        return "noul", float(value), _clamp(abs(2.0 * float(value) - 1.0))
    if kind == "score":
        value = answer.get("score")
        if not isinstance(value, (int, float)):
            raise _TryNext("score answer carries no score")
        confidence = _first_number(answer, ("confidence",))
        return "score", float(value), _clamp(confidence if confidence is not None else 0.5)
    raise _TryNext(f"unsupported answer type {kind!r}")


def _parse_decisions_answer(
    answers: list[Any], name: str, choices: set[str] | None
) -> tuple[str, str | float, float]:
    if not isinstance(answers, list) or not answers:
        raise _TryNext("decision response carries no answers")
    answer: Any = None
    for entry in answers:
        if isinstance(entry, dict) and entry.get("name") == name:
            answer = entry
            break
    if answer is None:
        answer = answers[0]
    if not isinstance(answer, dict):
        raise _TryNext("decision answer is not an object")
    kind = answer.get("type")
    if kind == "refusal":
        raise _TryNext(f"model refused the question {answer.get('name')!r}")
    if kind == "predicate":
        probability = answer.get("probability")
        if not isinstance(probability, (int, float)):
            raise _TryNext("predicate answer carries no probability")
        return "noul", float(probability), _clamp(abs(2.0 * float(probability) - 1.0))
    if kind == "score":
        score = answer.get("score")
        if not isinstance(score, (int, float)):
            raise _TryNext("score answer carries no score")
        confidence = _first_number(answer, ("confidence",))
        return "score", float(score), _clamp(confidence if confidence is not None else 0.5)
    if kind == "choice":
        probabilities = {
            str(entry.get("value")): float(entry["probability"])
            for entry in (answer.get("probabilities") or [])
            if isinstance(entry, dict)
            and isinstance(entry.get("probability"), (int, float))
        }
        chosen = answer.get("choice")
        confidence = _first_number(answer, ("confidence",))
        if isinstance(chosen, bool):
            raise _TryNext("choice answer is a boolean, not one of our option ids")
        if not isinstance(chosen, str) or (choices is not None and chosen not in choices):
            best = _argmax(probabilities, choices)
            if best is None:
                raise _TryNext("choice answer names no known option")
            chosen, confidence = best[0], confidence if confidence is not None else best[1]
        if confidence is None:
            confidence = probabilities.get(chosen, 0.5)
        return "choice", chosen, _clamp(confidence)
    raise _TryNext(f"unsupported answer type {kind!r}")


def _error_fields(body: str) -> tuple[str, str]:
    try:
        payload = json.loads(body)
    except ValueError:
        return "", body.strip()[:400]
    error = payload.get("error") if isinstance(payload, dict) else None
    if isinstance(error, dict):
        return str(error.get("code") or error.get("type") or ""), str(error.get("message") or "")
    if isinstance(error, str):
        return "", error
    return "", body.strip()[:400]


def _is_quota(status: int, code: str, message: str) -> bool:
    if status in QUOTA_STATUSES:
        return True
    haystack = f"{code} {message}".lower()
    return "quota" in haystack or "free limit" in haystack


def _is_throttle(status: int, message: str) -> bool:
    return status == 429 and "per minute" in message.lower()


def _data_url(image: bytes) -> str:
    if image.startswith(b"\x89PNG"):
        mime = "image/png"
    elif image.startswith(b"\xff\xd8\xff"):
        mime = "image/jpeg"
    else:
        mime = "image/png"

    return f"data:{mime};base64,{base64.b64encode(image).decode('ascii')}"


def _post(client: "Client", body: dict[str, Any], *, timeout: float, attempts: int = 2) -> dict[str, Any]:
    key = env_key(client.key_env)
    if not key:
        hint = f" ({_env_file_error})" if _env_file_error else ""
        raise MissingKey(
            f"{client.key_env} is not set in the environment{hint}; export it, put it in the "
            f"file named by {ENV_FILE_VAR}, or pass dry_run=True"
        )
    headers = {
        "Authorization": f"Bearer {key}",
        "Content-Type": "application/json",
        "Accept": "application/json",
    }
    headers.update(EXTRA_HEADERS.get(client.provider, {}))
    request = urllib.request.Request(
        client.endpoint,
        data=json.dumps(body).encode("utf-8"),
        method="POST",
        headers=headers,
    )
    last = "no attempt made"
    attempt, waits = -1, 0
    while (attempt := attempt + 1) < attempts:
        raw: str | None = None
        try:
            with urllib.request.urlopen(request, timeout=timeout) as response:
                raw = response.read().decode("utf-8", "replace")
        except urllib.error.HTTPError as error:
            payload = error.read().decode("utf-8", "replace")
            code, message = _error_fields(payload)
            if _is_throttle(error.code, message) and waits < THROTTLE_WAITS:
                waits += 1
                attempt -= 1
                time.sleep(THROTTLE_SLEEP)
                continue
            if _is_quota(error.code, code, message):
                raise _Quota(f"HTTP {error.code} {code or 'error'}: {message}") from error
            if not 500 <= error.code < 600:
                raise _Rejected(f"HTTP {error.code} {code or 'error'}: {message}") from error
            last = f"HTTP {error.code} {message}"
            if attempt + 1 >= attempts:
                raise _TryNext(f"{last} after {attempt + 1} attempts") from error
        except (urllib.error.URLError, socket.timeout, TimeoutError) as error:
            last = f"{type(error).__name__}: {error}"
            if attempt + 1 >= attempts:
                raise _TryNext(f"no reply after {attempt + 1} attempts ({last})") from error
        if raw is not None:
            try:
                payload = json.loads(raw)
            except ValueError as error:
                raise _TryNext(f"reply is not JSON: {raw[:200]!r}") from error
            error = payload.get("error") if isinstance(payload, dict) else None
            if isinstance(error, dict) and error.get("message"):
                code = str(error.get("code") or "")
                message = str(error.get("message"))
                status = int(code) if code.isdigit() else 0
                if _is_quota(status, code, message):
                    raise _Quota(f"HTTP {status or 'error'} {code}: {message}")
                raise _TryNext(f"error in the reply (HTTP {code or 'unknown'}): {message}")
            return payload
        time.sleep(RETRY_SLEEP)
    raise _TryNext(f"no reply after {attempts} attempts ({last})")


def _usage(body: dict[str, Any], reply: dict[str, Any], reply_text: str) -> tuple[int, int, bool]:
    usage = reply.get("usage") if isinstance(reply.get("usage"), dict) else {}
    tokens_in = usage.get("prompt_tokens", usage.get("input_tokens"))
    tokens_out = usage.get("completion_tokens", usage.get("output_tokens"))
    if tokens_in is None and tokens_out is None:
        size = estimate_tokens(json.dumps(body))
        return size, estimate_tokens(reply_text), False
    return int(tokens_in or 0), int(tokens_out or 0), True


def cost_usd(spec: ModelSpec, tokens_in: int, tokens_out: int) -> float:
    if spec.free:
        return 0.0
    return (tokens_in * spec.usd_per_mtok_in + tokens_out * spec.usd_per_mtok_out) / 1_000_000


@dataclass(frozen=True)
class Client:
    provider: str
    surface: str
    endpoint: str
    key_env: str

    def ask(
        self,
        spec: ModelSpec,
        question: Question,
        state_text: str,
        state_image: bytes | None = None,
        *,
        timeout: float = DEFAULT_TIMEOUT,
        allow_estimate: bool = True,
    ) -> Answer:
        if self.surface == "chat":
            return self._ask_chat(spec, question, state_text, state_image, timeout, allow_estimate)
        if self.surface == "systemone":
            return self._ask_systemone(spec, question, state_text, state_image, timeout, allow_estimate)
        if self.surface == "decisions":
            return self._ask_decisions(spec, question, state_text, state_image, timeout, allow_estimate)
        raise ValueError(f"unknown surface {self.surface!r}")

    def _sees(self, spec: ModelSpec, state_image: bytes | None) -> bool:
        return bool(state_image) and spec.vision

    def _no_image_note(self, spec: ModelSpec, state_text: str, state_image: bytes | None) -> str:
        if state_image and not spec.vision:
            return f"[state image omitted: {spec.id} is text-only]\n{state_text}"
        return state_text

    def _ask_chat(
        self, spec, question, state_text, state_image, timeout, allow_estimate
    ) -> Answer:
        text = self._no_image_note(spec, state_text, state_image)
        prompt = _render_choice(question)
        user: Any = f"{text}\n\n{prompt}"
        if self._sees(spec, state_image):
            user = [
                {"type": "text", "text": f"{text}\n\n{prompt}"},
                {"type": "image_url", "image_url": {"url": _data_url(state_image or b"")}},
            ]
        body = {
            "model": spec.id,
            "messages": [
                {
                    "role": "system",
                    "content": (
                        "You are an expert player of Cataclysm: Bright Nights. Decide the single "
                        "best action for the current turn. Reply with one JSON object and nothing "
                        'else: {"action": "<id>", "confidence": <0..1>} - <id> must be one of the '
                        "listed ids."
                    ),
                },
                {"role": "user", "content": user},
            ],
        }
        if question.kind != "choice" or not question.choices:
            raise ValueError("the chat surface answers choice questions only")
        reply = _post(self, body, timeout=timeout)
        choices = reply.get("choices")
        message = choices[0].get("message") if isinstance(choices, list) and choices else None
        content = message.get("content") if isinstance(message, dict) else None
        if not isinstance(content, str) or not content.strip():
            raise _TryNext("chat reply carries no text content")
        parsed = _parse_chat_choice(content, question.choices)
        if parsed is None:
            raise _TryNext("chat reply names no action id")
        tokens_in, tokens_out, measured = _usage(body, reply, content)
        if not measured and not allow_estimate:
            raise _TryNext("chat reply carries no usage and estimates are not allowed")
        return Answer("choice", parsed[0], parsed[1], tokens_in, tokens_out, measured)

    def _ask_systemone(
        self, spec, question, state_text, state_image, timeout, allow_estimate
    ) -> Answer:
        if question.choices and len(question.choices) > SYSTEMONE_MAX_OPTIONS:
            raise _TryNext(
                f"systemone takes at most {SYSTEMONE_MAX_OPTIONS} options, got {len(question.choices)}"
            )
        state: Any = self._no_image_note(spec, state_text, state_image)
        body = {
            "model": spec.id,
            "state": state,
            "questions": {question.qid: _systemone_question(question)},
        }
        if self._sees(spec, state_image):
            body["state"] = [
                {"type": "input_text", "text": state},
                {"type": "input_image", "image_url": _data_url(state_image or b"")},
            ]
        try:
            reply = _post(self, body, timeout=timeout)
        except _Rejected:
            if not self._sees(spec, state_image):
                raise
            body["state"] = state
            reply = _post(self, body, timeout=timeout)
        answers = reply.get("answers")
        answer = answers.get(question.qid) if isinstance(answers, dict) else None
        if not isinstance(answer, dict):
            raise _TryNext(f"systemone reply carries no answer for {question.qid!r}")
        kind, value, confidence = _parse_systemone_answer(answer, question.choices)
        tokens_in, tokens_out, measured = _usage(body, reply, "")
        if not measured and not allow_estimate:
            raise _TryNext("systemone reply carries no usage and estimates are not allowed")
        return Answer(kind, value, confidence, tokens_in, tokens_out, measured)

    def _ask_decisions(
        self, spec, question, state_text, state_image, timeout, allow_estimate
    ) -> Answer:
        text = self._no_image_note(spec, state_text, state_image)
        source: Any = text
        if self._sees(spec, state_image):
            source = [
                {
                    "role": "user",
                    "content": [
                        {"type": "input_text", "text": text},
                        {"type": "input_image", "image_url": _data_url(state_image or b"")},
                    ],
                }
            ]
        body = {
            "model": spec.id,
            "input": source,
            "questions": [_decisions_question(question)],
        }
        reply = _post(self, body, timeout=timeout)
        choices = set(question.choices) if question.choices else None
        kind, value, confidence = _parse_decisions_answer(
            reply.get("answers"), question.qid, choices
        )
        tokens_in, tokens_out, measured = _usage(body, reply, "")
        if not measured and not allow_estimate:
            raise _TryNext("decision response carries no usage and estimates are not allowed")
        return Answer(kind, value, confidence, tokens_in, tokens_out, measured)


def _render_choice(question: Question) -> str:
    lines = [question.instructions, "Choose exactly one of these action ids:"]
    for option, description in (question.choices or {}).items():
        lines.append(f"- {option}: {description}" if description else f"- {option}")
    return "\n".join(lines)


def _systemone_question(question: Question) -> dict[str, Any]:
    payload: dict[str, Any] = {"type": question.kind, "instructions": question.instructions}
    if question.kind == "choice":
        payload["criteria"] = dict(question.choices or {})
    elif question.kind == "score":
        payload["criteria"] = list(question.levels)
    return payload


def _decisions_question(question: Question) -> dict[str, Any]:
    payload: dict[str, Any] = {"name": question.qid, "instructions": question.instructions}
    if question.kind == "choice":
        payload["type"] = "choice"
        payload["choices"] = [
            {"value": option, "description": description}
            for option, description in (question.choices or {}).items()
        ]
    elif question.kind == "score":
        payload["type"] = "score"
        payload["levels"] = [{"label": level} for level in question.levels]
    else:
        payload["type"] = "predicate"
    return payload


def client_for(model_id: str) -> Client:
    spec = REGISTRY.get(model_id)
    if spec is None:
        raise ValueError(f"unknown model {model_id!r}")
    endpoint, key_env = SURFACES[(spec.provider, spec.surface)]
    return Client(spec.provider, spec.surface, endpoint, key_env)


def required_keys(models: list[str]) -> list[str]:
    needed: list[str] = []
    for model_id in models:
        env = client_for(model_id).key_env
        if env not in needed:
            needed.append(env)
    return needed


def missing_keys(models: list[str]) -> list[str]:
    return [env for env in required_keys(models) if not env_key(env)]


def pools_with_keys() -> dict[str, list[str]]:
    return {name: [env for env in required_keys(pool(name)) if not env_key(env)] for name in POOLS}


class Gateway:
    def __init__(
        self,
        *,
        models: list[str],
        budget_usd: float | None = None,
        max_calls: int | None = None,
        dry_run: bool = False,
        timeout: float = DEFAULT_TIMEOUT,
    ):
        if not models:
            raise ValueError("models must not be empty (use pool('vision') or pool('text'))")
        self.models = list(models)
        self.budget_usd = budget_usd
        self.max_calls = max_calls
        self.dry_run = dry_run
        self.timeout = timeout
        self.spent_usd = 0.0
        self.calls = 0
        self.compactions = 0
        self._retired: dict[str, str] = {}

    @property
    def exhausted(self) -> tuple[str, ...]:
        return tuple(self._retired)

    def _retire(self, model_id: str, reason: str) -> None:
        self._retired[model_id] = reason

    def _check_caps(self, spec: ModelSpec, state: str, question: Question) -> None:
        if self.max_calls is not None and self.calls >= self.max_calls:
            raise BudgetExceeded(
                f"max_calls={self.max_calls} reached after {self.calls} calls",
                spent_usd=self.spent_usd,
                calls=self.calls,
            )
        if self.budget_usd is None:
            return
        rough_in = estimate_tokens(f"{state}{question.instructions}{''.join(question.choices or {})}")
        estimate = cost_usd(spec, rough_in, 0)
        if self.spent_usd + estimate > self.budget_usd:
            raise BudgetExceeded(
                f"budget_usd={self.budget_usd} would be crossed: spent {self.spent_usd:.6f} usd",
                spent_usd=self.spent_usd,
                calls=self.calls,
            )

    def decide(
        self,
        *,
        state_text: str,
        state_image: bytes | None,
        question: str,
        choices: dict[str, str],
        allow_estimate: bool = True,
    ) -> Decision:
        if not choices:
            raise ValueError("choices must not be empty")
        typed = Question("action", question, "choice", dict(choices))
        failed: dict[str, str] = {}
        key_envs: list[str] = []
        for model_id in self.models:
            if model_id in self._retired:
                continue
            spec = REGISTRY.get(model_id)
            if spec is None:
                self._retire(model_id, "unknown model slug")
                continue
            if not usable(spec):
                self._retire(model_id, f"not free after {spec.free_until}")
                continue
            state = state_text
            if spec.context is not None:
                state, shrunk = compact_state(
                    state_text,
                    context=spec.context,
                    reserve_tokens=estimate_tokens(question) + 256,
                )
                if shrunk:
                    self.compactions += 1
            self._check_caps(spec, state, typed)
            self.calls += 1
            if self.dry_run:
                action = min(choices)
                return Decision(
                    action_id=action,
                    confidence=1.0,
                    model=model_id,
                    tokens_in=0,
                    tokens_out=0,
                    usd=0.0,
                    measured=True,
                    exhausted=self.exhausted,
                )
            try:
                answer = client_for(model_id).ask(
                    spec, typed, state, state_image, timeout=self.timeout,
                    allow_estimate=allow_estimate,
                )
            except _Quota as error:
                self._retire(model_id, f"exhausted: {error}")
                continue
            except _Rejected as error:
                self._retire(model_id, f"refused: {error}")
                continue
            except MissingKey as error:
                failed[model_id] = f"no key: {error}"
                env = client_for(model_id).key_env
                if env not in key_envs:
                    key_envs.append(env)
                continue
            except _TryNext as error:
                failed[model_id] = f"failed: {error}"
                continue
            if answer.kind != "choice" or not isinstance(answer.value, str):
                failed[model_id] = f"answered {answer.kind}, not a choice"
                continue
            if answer.value not in choices:
                failed[model_id] = f"chose unknown option {answer.value!r}"
                continue
            usd = cost_usd(spec, answer.tokens_in, answer.tokens_out)
            self.spent_usd += usd
            return Decision(
                action_id=answer.value,
                confidence=answer.confidence,
                model=model_id,
                tokens_in=answer.tokens_in,
                tokens_out=answer.tokens_out,
                usd=usd,
                measured=answer.measured,
                exhausted=self.exhausted,
            )
        if key_envs and not self._retired and all(
            reason.startswith("no key:") for reason in failed.values()
        ):
            raise MissingKey(
                f"no model in the pool has a key ({', '.join(key_envs)} unset): "
                "set one of them, or put it in the file named by " + ENV_FILE_VAR
            )
        raise NoModelAvailable({**self._retired, **failed})

    def report(self) -> dict[str, Any]:
        return {
            "calls": self.calls,
            "spent_usd": self.spent_usd,
            "compactions": self.compactions,
            "exhausted": {model: reason for model, reason in self._retired.items()},
        }


def _self_test() -> int:
    failures: list[str] = []

    def check(name: str, ok: bool, detail: str = "") -> None:
        print(f"{'ok  ' if ok else 'FAIL'} {name}" + (f" ({detail})" if detail and not ok else ""))
        if not ok:
            failures.append(name)

    def decide(gateway: Gateway, state: str = "Turn 1: you are in a house, unharmed.") -> Decision:
        return gateway.decide(
            state_text=state,
            state_image=None,
            question="What should the survivor do this turn?",
            choices={"wait": "stand still", "smash": "break the window", "run": "leave the house"},
        )

    catalog = {
        "clef-flash", "clef", "jev-latest:free", "gpt-6-luna-decisions:free",
        "deepseek-v4.1-flash-1017", "jev-1.13-free", "deepseek-v4.1-flash-free",
        "glm-5.3-flash-free",
        "nvidia/nemotron-3-ultra-550b-a55b:free", "poolside/laguna-xs-2.1:free",
        "nvidia/nemotron-3-nano-omni-30b-a3b-reasoning:free", "liquid/lfm-2.5-2.6b:free",
        "dots-studio/dots-3-note-preview:free", "openrouter/free",
    }
    check("registry holds the catalog models", set(REGISTRY) == catalog)
    check("every model has a reachable surface",
          all((s.provider, s.surface) in SURFACES for s in REGISTRY.values()))
    check("every pool id is in the registry",
          all(model in REGISTRY for models in POOLS.values() for model in models))
    check("OpenRouter models are chat models on the OpenRouter surface",
          all(client_for(model).provider == "openrouter"
              and client_for(model).surface == "chat"
              and client_for(model).endpoint == "https://openrouter.ai/api/v1/chat/completions"
              for model in POOLS["openrouter-text"] + POOLS["openrouter-vision"]))

    vision = ["gpt-6-luna-decisions:free", "deepseek-v4.1-flash-1017", "clef", "clef-flash",
              "jev-latest:free", "jev-1.13-free", "deepseek-v4.1-flash-free", "glm-5.3-flash-free"]
    check("vision pool ordering", pool("vision") == vision, f"{pool('vision')}")
    check("text pool ordering",
          pool("text") == ["clef-flash", "jev-latest:free", "jev-1.13-free",
                           "deepseek-v4.1-flash-free", "glm-5.3-flash-free"],
          f"{pool('text')}")
    check("OpenRouter text pool ordering",
          pool("openrouter-text") == [
              "nvidia/nemotron-3-ultra-550b-a55b:free", "poolside/laguna-xs-2.1:free",
              "openrouter/free", "nvidia/nemotron-3-nano-omni-30b-a3b-reasoning:free",
              "liquid/lfm-2.5-2.6b:free"],
          f"{pool('openrouter-text')}")
    check("OpenRouter vision pool ordering",
          pool("openrouter-vision") == [
              "dots-studio/dots-3-note-preview:free", "openrouter/free",
              "nvidia/nemotron-3-nano-omni-30b-a3b-reasoning:free"],
          f"{pool('openrouter-vision')}")
    check("every OpenRouter pool model is free today",
          all(REGISTRY[model].free and usable(REGISTRY[model])
              for name in ("openrouter-text", "openrouter-vision") for model in POOLS[name]))
    check("pool() copies, callers cannot corrupt it", pool("text") is not POOLS["text"])
    try:
        pool("nope")
        check("unknown pool name raises", False)
    except ValueError:
        check("unknown pool name raises", True)
    luna = REGISTRY["gpt-6-luna-decisions:free"]
    promo = replace(luna, free_until="2026-11-14")
    check("a promo window past its date is not usable",
          usable(promo, today=date(2026, 10, 17)) and not usable(promo, today=date(2026, 11, 15)))

    first = decide(Gateway(models=pool("vision"), dry_run=True), "Turn 1: dry.")
    check("dry run picks deterministically from the choices", first.action_id == "run")
    check("dry run dials the first model of the pool", first.model == vision[0], first.model)
    check("dry run costs nothing and measures it", first.usd == 0.0 and first.measured)
    check("dry run, nothing retired yet", first.exhausted == ())

    fallback = Gateway(models=["ghost-model", "clef-flash"], dry_run=True)
    decided = decide(fallback)
    check("an unknown model is retired, the next one answers",
          decided.model == "clef-flash" and decided.exhausted == ("ghost-model",),
          f"{decided.model} {decided.exhausted}")
    check("exhaustion is per run, a new gateway starts fresh",
          Gateway(models=["ghost-model", "clef-flash"], dry_run=True).exhausted == ())
    try:
        decide(Gateway(models=["ghost-model"], dry_run=True))
        check("a spent pool raises NoModelAvailable", False)
    except NoModelAvailable as error:
        check("a spent pool raises NoModelAvailable", "ghost-model" in error.reasons)

    big = "\n".join(f"Turn {turn}: the survivor is in the house, hp 80, {turn} turns elapsed."
                    for turn in range(1, 4_000))
    compact_gateway = Gateway(models=["jev-1.13-free"], dry_run=True)
    decide(compact_gateway, big)
    check("a small-context fallback compacts the state", compact_gateway.compactions == 1)
    check("compaction leaves a large state alone via a big-context model",
          Gateway(models=["deepseek-v4.1-flash-1017"], dry_run=True).decide(
              state_text=big, state_image=None, question="q", choices={"a": "", "b": ""}
          ).model == "deepseek-v4.1-flash-1017")
    shrunk, changed = compact_state(big, context=32_000, reserve_tokens=256)
    check("compaction reports the change", changed)
    check("compaction keeps the tail",
          shrunk.endswith("Turn 3999: the survivor is in the house, hp 80, 3999 turns elapsed."))
    check("compaction marks the summary and the drop",
          "[compacted:" in shrunk and shrunk.startswith("Turn 1:"))
    check("compaction fits the context", len(shrunk) <= (32_000 - 256) * CHARS_PER_TOKEN + 400,
          str(len(shrunk)))
    check("a state that fits is returned untouched",
          compact_state("short state", context=32_000) == ("short state", False))

    capped = Gateway(models=["clef-flash"], dry_run=True, max_calls=1)
    decide(capped)
    try:
        decide(capped)
        check("max_calls raises BudgetExceeded", False)
    except BudgetExceeded as error:
        check("max_calls raises BudgetExceeded", error.calls == 1)
    over = Gateway(models=["clef-flash"], dry_run=True, budget_usd=1.0)
    over.spent_usd = 5.0
    try:
        decide(over)
        check("budget_usd raises BudgetExceeded", False)
    except BudgetExceeded:
        check("budget_usd raises BudgetExceeded", True)

    check("a per-minute limit is waited out, a daily one is not",
          _is_throttle(429, "Free allowance of 10 requests per minute")
          and not _is_throttle(429, "free_limit_reached: resets at 00:00 UTC"))
    check("a free model costs 0", cost_usd(luna, 10_000, 10_000) == 0.0)
    paid = replace(luna, free=False)
    check("a paid model is priced on input tokens only",
          abs(cost_usd(paid, 1_000_000, 1_000) - 0.10) < 1e-9)
    both = replace(luna, free=False, usd_per_mtok_in=1.0, usd_per_mtok_out=2.0)
    check("both token legs are priced", abs(cost_usd(both, 1_000_000, 500_000) - 2.0) < 1e-9)
    check("usage in the reply is measured",
          _usage({}, {"usage": {"input_tokens": 10, "output_tokens": 2}}, "") == (10, 2, True))
    check("chat-style usage keys are measured",
          _usage({}, {"usage": {"prompt_tokens": 7, "completion_tokens": 3, "total_tokens": 10}}, "")
          == (7, 3, True))
    estimated = _usage({"model": "m", "state": "x" * 400}, {}, "")
    check("absent usage is estimated from the request", estimated[0] > 0 and estimated[2] is False)
    check("an empty reply estimates no output tokens", _usage({}, {}, "")[1] == 0)

    parsed = _parse_chat_choice(
        'Sure, here you go:\n```json\n{"action": "smash", "confidence": 1.4}\n```',
        {"wait": "", "smash": "", "run": ""},
    )
    check("chat JSON survives surrounding prose and clamps confidence",
          parsed == ("smash", 1.0), f"{parsed}")
    check("chat prose naming one option is accepted",
          _parse_chat_choice("I would run.", {"wait": "", "run": ""}) == ("run", 0.5))
    check("chat reply with no usable id is rejected",
          _parse_chat_choice("I don't know.", {"wait": "", "run": ""}) is None)
    check("systemone noul becomes a probability",
          _parse_systemone_answer({"type": "noul", "noul": 0.75}, None) == ("noul", 0.75, 0.5))
    check("systemone score carries its confidence",
          _parse_systemone_answer({"type": "score", "score": 1.43, "confidence": 0.35}, None)
          == ("score", 1.43, 0.35))
    check("systemone choice carries probabilities",
          _parse_systemone_answer(
              {"type": "choice", "choice": "returns", "confidence": 1.0,
               "probabilities": {"returns": 1.0, "billing": 0.0}},
              {"returns": "", "billing": ""},
          ) == ("choice", "returns", 1.0))
    check("systemone hallucinated option falls back to the best known one",
          _parse_systemone_answer(
              {"type": "choice", "choice": "other", "probabilities": {"run": 0.7, "wait": 0.3}},
              {"run": "", "wait": ""},
          ) == ("choice", "run", 0.7))
    check("decisions choice reads value and confidence",
          _parse_decisions_answer(
              [{"type": "choice", "name": "action", "choice": "wait", "confidence": 0.61,
                "probabilities": [{"value": "wait", "probability": 0.61},
                                  {"value": "run", "probability": 0.39}]}],
              "action", {"wait", "run"},
          ) == ("choice", "wait", 0.61))
    predicate = _parse_decisions_answer([{"type": "predicate", "name": "a", "probability": 0.95}], "a", None)
    check("decisions predicate becomes a probability",
          predicate[0] == "noul" and predicate[1] == 0.95 and abs(predicate[2] - 0.9) < 1e-9, f"{predicate}")
    check("decisions score becomes a score",
          _parse_decisions_answer([{"type": "score", "name": "a", "score": 1.24, "confidence": 0.64}], "a", None)
          == ("score", 1.24, 0.64))
    try:
        _parse_decisions_answer([{"type": "refusal", "name": "a"}], "a", None)
        check("decisions refusal is not an answer", False)
    except _TryNext:
        check("decisions refusal is not an answer", True)

    try:
        Question("action", "q", "choice", {"only": ""})
        check("a one-option menu is rejected", False)
    except ValueError:
        check("a one-option menu is rejected", True)
    wide = Question("action", "q", "choice", {f"opt{index}": f"option {index}" for index in range(70)})
    try:
        client_for("jev-1.13-free").ask(REGISTRY["jev-1.13-free"], wide, "state", None)
        check("systemone skips a menu wider than 64 options", False)
    except _TryNext as error:
        check("systemone skips a menu wider than 64 options", "64" in str(error))

    saved = {name: os.environ.pop(name)
             for name in ("XPL_SK_AGENT", "OC_SK_AGENT", "OPENROUTER_API_KEY", ENV_FILE_VAR)
             if name in os.environ}
    try:
        check("dry run needs no key", decide(Gateway(models=pool("vision"), dry_run=True)).model == vision[0])
        for model, env in (("clef-flash", "XPL_SK_AGENT"), ("jev-1.13-free", "OC_SK_AGENT"),
                           ("nvidia/nemotron-3-ultra-550b-a55b:free", "OPENROUTER_API_KEY")):
            try:
                decide(Gateway(models=[model]))
                check(f"a missing key names {env}", False)
            except MissingKey as error:
                check(f"a missing key names {env}", env in str(error))
        try:
            decide(Gateway(models=["clef-flash", "nvidia/nemotron-3-ultra-550b-a55b:free"]))
            check("a pool with no key at all raises MissingKey", False)
        except MissingKey as error:
            check("a pool with no key at all names every variable",
                  "XPL_SK_AGENT" in str(error) and "OPENROUTER_API_KEY" in str(error))

        import tempfile

        with tempfile.TemporaryDirectory() as tmp:
            path = Path(tmp) / "env"
            path.write_text("# a local key file\nexport OPENROUTER_API_KEY=fake-file-key\n"
                            "XPL_SK_AGENT=from-file\n")
            os.environ[ENV_FILE_VAR] = str(path)
            os.environ.pop("OPENROUTER_API_KEY", None)
            os.environ["XPL_SK_AGENT"] = "already-set"
            added = load_env_file()
            check("OPENROUTER_ENV_FILE supplies the key it names",
                  env_key("OPENROUTER_API_KEY") == "fake-file-key")
            check("the env file never overrides an exported variable",
                  os.environ["XPL_SK_AGENT"] == "already-set" and "XPL_SK_AGENT" not in added)
            check("loading reports names, never values", added == ["OPENROUTER_API_KEY"], f"{added}")
            check("a second load of the same file is a no-op", load_env_file() == [])
            os.environ.pop("OPENROUTER_API_KEY")
            os.environ[ENV_FILE_VAR] = str(Path(tmp) / "absent")
            try:
                decide(Gateway(models=["poolside/laguna-xs-2.1:free"]))
                check("an unreadable env file still names the missing key", False)
            except MissingKey as error:
                check("an unreadable env file still names the missing key",
                      "OPENROUTER_API_KEY" in str(error))
    finally:
        os.environ.pop("OPENROUTER_API_KEY", None)
        os.environ.update(saved)

    print()
    if failures:
        print(f"{len(failures)} check(s) failed: {', '.join(failures)}")
        return 1
    print("all checks passed (no network, no key)")
    return 0


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description="Model layer for the agentic playtest.")
    parser.add_argument("--self-test", action="store_true", help="run the offline dry-run checks")
    parser.add_argument("--pool", choices=sorted(POOLS), help="print an ordered pool")
    parser.add_argument("--demo", action="store_true", help="print one dry-run decision as JSON")
    parser.add_argument(
        "--check-keys", action="store_true",
        help="report the secrets a live run needs; exit 2 when one is missing",
    )
    args = parser.parse_args(argv)
    load_env_file()
    try:
        if args.self_test:
            return _self_test()
        if args.pool:
            print(json.dumps(pool(args.pool), indent=2))
            return 0
        if args.check_keys:
            needed = sorted({env for models in POOLS.values() for env in required_keys(models)})
            print(f"a live run needs one key per provider: {', '.join(needed)}")
            states = pools_with_keys()
            for name in sorted(states):
                absent = states[name]
                print(f"  {name}: {'ready' if not absent else 'missing ' + ', '.join(absent)}")
            if all(states[name] for name in states):
                print(
                    "agent_models: no pool has every key it needs: a live playtest cannot run. "
                    f"Add one of {', '.join(needed)} as a repository secret, put it in the file "
                    f"{ENV_FILE_VAR} names, or run with --dry-run.",
                    file=sys.stderr,
                )
                return 2
            print("at least one pool is ready")
            return 0
        if args.demo:
            decision = Gateway(models=pool("text"), dry_run=True).decide(
                state_text="Turn 1: a zombie is at the door, you hold a crowbar.",
                state_image=None,
                question="What should the survivor do this turn?",
                choices={"wait": "stand still", "fight": "attack the zombie", "run": "leave"},
            )
            print(json.dumps(decision.__dict__, indent=2))
            return 0
    except MissingKey as error:
        print(f"agent_models: {error}", file=sys.stderr)
        return 2
    except ModelError as error:
        print(f"agent_models: {type(error).__name__}: {error}", file=sys.stderr)
        return 3
    parser.print_help()
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
