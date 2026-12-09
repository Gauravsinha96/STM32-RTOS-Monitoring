from pathlib import Path
import hashlib
import re

ROOT = Path(__file__).resolve().parent.parent

SOURCE = ROOT.parent / "Core" / "Src" / "main.c"

OUTPUT = ROOT / "build" / "production_recovery.inc"

FUNCTIONS = [
    ("void", "Sensor_EnterFaultState"),
    ("HAL_StatusTypeDef", "ADC_DMA_Reinitialize"),
    ("uint8_t", "ADC_DMA_Recover"),
]


def extract_function(source, return_type, name):
    pattern = (
        rf"^static\s+{re.escape(return_type)}"
        rf"\s+{re.escape(name)}"
        rf"\s*\(\s*void\s*\)\s*\{{"
        rf".*?^\}}"
    )

    matches = list(
        re.finditer(
            pattern,
            source,
            re.MULTILINE | re.DOTALL
        )
    )

    if len(matches) != 1:
        raise RuntimeError(
            f"{name}: expected one definition, "
            f"found {len(matches)}"
        )

    return matches[0].group(0)


def main():
    print("===== PRODUCTION SOURCE EXTRACTION =====")

    source_bytes = SOURCE.read_bytes()
    source = source_bytes.decode("utf-8-sig")

    source_hash = hashlib.sha256(
        source_bytes
    ).hexdigest()

    extracted = []

    for return_type, name in FUNCTIONS:
        function = extract_function(
            source, return_type, name
        )

        extracted.append(function)

        print(
            f"[PASS] {name}: "
            f"{len(function.splitlines())} lines"
        )

    content = (
        "/* Automatically extracted production code. */\n"
        f"/* Source SHA256: {source_hash} */\n\n"
        + "\n\n".join(extracted)
        + "\n"
    )

    OUTPUT.parent.mkdir(
        parents=True, exist_ok=True
    )

    OUTPUT.write_bytes(
        content.encode("utf-8")
    )

    if OUTPUT.read_bytes() != content.encode("utf-8"):
        raise RuntimeError(
            "Output verification failed"
        )

    if SOURCE.read_bytes() != source_bytes:
        raise RuntimeError(
            "Production source changed"
        )

    print(f"Source SHA256: {source_hash}")
    print(f"Output: {OUTPUT}")
    print("[PASS] Output verification")
    print("[PASS] Production source unchanged")
    print("===== EXTRACTION COMPLETE =====")


if __name__ == "__main__":
    main()
