#!/usr/bin/env python3
"""Static guardrails for the remote-only Mix Aura licensing client."""
from pathlib import Path
import re
import sys

ROOT = Path(__file__).resolve().parents[1]
source = ROOT / "Source"
checks = []

def check(label: str, ok: bool) -> None:
    checks.append((label, bool(ok)))
    print(f"[{'PASS' if ok else 'FAIL'}] {label}")

all_source = "\n".join(p.read_text(encoding="utf-8", errors="ignore") for p in source.rglob("*") if p.is_file() and p.suffix.lower() in {".h", ".hpp", ".cpp", ".c"})
cmake = (ROOT / "CMakeLists.txt").read_text(encoding="utf-8")
client_h = (source / "Licensing/RemoteLicenseClient.h").read_text(encoding="utf-8")
client_cpp = (source / "Licensing/RemoteLicenseClient.cpp").read_text(encoding="utf-8")
activation = (source / "GUI/ActivationPanel.cpp").read_text(encoding="utf-8")
processor_h = (source / "PluginProcessor.h").read_text(encoding="utf-8")
processor_cpp = (source / "PluginProcessor.cpp").read_text(encoding="utf-8")

check("No Faaze SDK include, type, or module is referenced by plugin source", "faaze_juce" not in all_source.lower() and "faaze::" not in all_source.lower())
check("No Faaze public-key fields or store/product credentials remain in plugin source", "publicKey" not in all_source and "storeSlug" not in all_source and "productCode" not in all_source)
email_literals = re.findall(r"(?i)[A-Z0-9._%+-]+@[A-Z0-9.-]+\.[A-Z]{2,}", all_source)
check("No fixed email address is embedded in plugin source", not email_literals)
check("CMake no longer fetches or links a Faaze module", "faaze" not in cmake.lower())
check("Only the existing public HTTPS intermediary endpoints are configured", "https://dj9qhhmm8u.zite.so/api/licenseActivate" in client_cpp and "https://dj9qhhmm8u.zite.so/api/licenseValidate" in client_cpp)
check("Redirects are disabled and HTTPS host is restricted", "withNumRedirectsToFollow (0)" in client_cpp and 'startsWith ("https://dj9qhhmm8u.zite.so/api/")' in client_cpp)
check("Activation sends email, entered key, and per-device identifier to the server", 'setProperty ("email", email)' in client_cpp and 'setProperty ("key", key)' in client_cpp and 'setProperty ("deviceId", deviceId)' in client_cpp)
check("HTTP request is performed through JUCE URL on a dedicated worker thread", "URL::InputStreamOptions" in client_cpp and "createInputStream (options)" in client_cpp and "juce::Thread" in client_h)
check("Activation screen accepts buyer email and individual license key", "emailField" in activation and "keyField" in activation and "license.activate (email, key)" in activation)
check("Windows license key persistence uses DPAPI", "CryptProtectData" in client_cpp and "CryptUnprotectData" in client_cpp and "Crypt32" in cmake)
check("Audio callback consumes only the atomic authorization snapshot", "licenseActive.load (std::memory_order_acquire)" in processor_cpp and "std::atomic<bool> licenseActive" in processor_h and "createInputStream" not in processor_cpp)
check("No network or disk calls are reachable by the audio callback source", "createInputStream" not in processor_cpp and "loadCredentialsSecurely" not in processor_cpp and "saveCredentialsSecurely" not in processor_cpp)

# Detect common credential assignments in the plugin source. The endpoint URL is public configuration, not a secret.
secret_patterns = [
    re.compile(r"(?i)(?:faaze|api|app)[_-]?(?:key|token|secret)\s*[:=]\s*[\"'][^\"']{8,}[\"']"),
    re.compile(r"(?i)(?:signing[_-]?seed|private[_-]?key|client[_-]?secret)\s*[:=]\s*[\"'][^\"']{8,}[\"']"),
    re.compile(r"-----BEGIN (?:RSA |EC |OPENSSH )?PRIVATE KEY-----"),
]
secret_hits = [pat.pattern for pat in secret_patterns if pat.search(all_source)]
check("No obvious hard-coded API credentials, signing seeds, or private-key material found in plugin source", not secret_hits)

failures = sum(1 for _, ok in checks if not ok)
print(f"\nRemote licensing static checks: {len(checks) - failures}/{len(checks)} passed")
sys.exit(1 if failures else 0)
