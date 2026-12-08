import codecs
import os
import re
import unicodedata

LIST_PATH = os.path.join(os.path.dirname(os.path.abspath(__file__)), "blocked_words.txt")
LEET = str.maketrans({"0": "o", "1": "i", "3": "e", "4": "a", "5": "s", "7": "t", "@": "a", "$": "s", "!": "i"})


def load_blocked(path=LIST_PATH):
    stems, words, allowed, subjects = [], set(), set(), []
    with open(path, encoding="utf-8") as handle:
        for line in handle:
            line = line.strip()
            if not line or ":" not in line:
                continue
            kind, encoded = line.split(":", 1)
            value = codecs.decode(encoded, "rot13").lower()
            if kind == "stem":
                stems.append(value)
            elif kind == "word":
                words.add(value)
            elif kind == "allow":
                allowed.add(value)
            elif kind == "subject":
                subjects.append(value)
    return stems, words, allowed, subjects


STEMS, WORDS, ALLOWED, SUBJECTS = load_blocked()


def normalize(text):
    text = unicodedata.normalize("NFKD", text or "")
    text = "".join(ch for ch in text if not unicodedata.combining(ch))
    return text.lower()


def tokens(text):
    return re.findall(r"[a-z0-9@$!*]+", normalize(text))


def token_matches(token):
    if token in ALLOWED:
        return False
    candidates = {token, token.translate(LEET)}
    for candidate in candidates:
        if "*" in candidate:
            pattern = re.compile("^" + re.escape(candidate).replace(r"\*", "[a-z]+") + "$")
            if any(pattern.match(word) for word in WORDS):
                return True
            if any(pattern.match(stem) or pattern.match(stem + "ing") or pattern.match(stem + "s") for stem in STEMS):
                return True
            continue
        if candidate in WORDS:
            return True
        if any(candidate.startswith(stem) for stem in STEMS):
            return True
    return False


def offensive_title(text):
    return any(token_matches(token) for token in tokens(text))


def adult_subject(subjects):
    for subject in subjects or []:
        lowered = normalize(subject)
        if any(blocked in lowered for blocked in SUBJECTS):
            return True
    return False


def block_reason(title, subjects=()):
    if offensive_title(title):
        return "title"
    if adult_subject(subjects):
        return "subject"
    return None


def masked(text):
    def mask(match):
        word = match.group(0)
        return word[0] + "*" * (len(word) - 1) if token_matches(normalize(word)) else word
    return re.sub(r"[A-Za-z0-9@$!*À-ɏ]+", mask, text or "")
