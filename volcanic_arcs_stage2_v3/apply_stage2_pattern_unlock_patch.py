#!/usr/bin/env python3
"""Stage 2 v3: gate normal magic patterns by progression unlocks, preserving Parry."""
from pathlib import Path
import re
import shutil
import sys

ROOT = Path.cwd()
if not (ROOT / "Aura.uproject").is_file():
    print("ERROR: Uruchom skrypt z katalogu głównego projektu (Aura.uproject).")
    sys.exit(1)

FILES = {
    "progression_h": ROOT / "Plugins/ARDungeonPrototype/Source/ARDungeonPrototype/Public/ARDungeonSpellProgressionComponent.h",
    "progression_cpp": ROOT / "Plugins/ARDungeonPrototype/Source/ARDungeonPrototype/Private/ARDungeonSpellProgressionComponent.cpp",
    "magic_h": ROOT / "Source/Aura/Public/Magic/UAuraMagicComponent.h",
    "magic_cpp": ROOT / "Source/Aura/Private/Magic/UAuraMagicComponent.cpp",
    "controller_cpp": ROOT / "Source/Aura/Private/Player/AuraPlayerController.cpp",
}
for key, path in FILES.items():
    if not path.is_file():
        print(f"ERROR: Brak wymaganego pliku ({key}): {path}")
        sys.exit(1)


def read_source(path: Path) -> str:
    # newline="" preserves CRLF/LF exactly; Python's universal-newline conversion is avoided.
    with path.open("r", encoding="utf-8-sig", newline="") as handle:
        return handle.read()


def write_source(path: Path, content: str) -> None:
    with path.open("w", encoding="utf-8", newline="") as handle:
        handle.write(content)


def replace_once(text: str, old: str, new: str, label: str) -> str:
    count = text.count(old)
    if count != 1:
        raise RuntimeError(f"Oczekiwano dokładnie jednego wystąpienia fragmentu '{label}', znaleziono: {count}.")
    return text.replace(old, new, 1)

def replace_once_regex(text: str, pattern: str, replacement: str, label: str) -> str:
    matches = list(re.finditer(pattern, text, re.MULTILINE))
    if len(matches) != 1:
        raise RuntimeError(f"Oczekiwano dokładnie jednego wystąpienia fragmentu '{label}', znaleziono: {len(matches)}.")
    return text[:matches[0].start()] + replacement(matches[0]) + text[matches[0].end():]


def find_function_bounds(text: str, signature: str, label: str):
    start = text.find(signature)
    if start < 0:
        raise RuntimeError(f"Nie znaleziono funkcji: {label}.")
    brace = text.find("{", start)
    if brace < 0:
        raise RuntimeError(f"Nie znaleziono początku ciała funkcji: {label}.")
    depth = 0
    in_string = in_char = escaped = line_comment = block_comment = False
    i = brace
    while i < len(text):
        ch = text[i]
        nxt = text[i + 1] if i + 1 < len(text) else ""
        if line_comment:
            if ch == "\n": line_comment = False
            i += 1; continue
        if block_comment:
            if ch == "*" and nxt == "/": block_comment = False; i += 2; continue
            i += 1; continue
        if in_string or in_char:
            if escaped: escaped = False
            elif ch == "\\": escaped = True
            elif in_string and ch == '"': in_string = False
            elif in_char and ch == "'": in_char = False
            i += 1; continue
        if ch == "/" and nxt == "/": line_comment = True; i += 2; continue
        if ch == "/" and nxt == "*": block_comment = True; i += 2; continue
        if ch == '"': in_string = True
        elif ch == "'": in_char = True
        elif ch == "{": depth += 1
        elif ch == "}":
            depth -= 1
            if depth == 0: return start, brace, i + 1
        i += 1
    raise RuntimeError(f"Nie udało się dopasować nawiasów funkcji: {label}.")


def ensure_parry_context_before_recognition(controller: str) -> str:
    signature = "void AAuraPlayerController::ConfirmMagicDrawingMode()"
    start, body_open, end = find_function_bounds(controller, signature, "ConfirmMagicDrawingMode")
    body = controller[body_open + 1:end - 1]

    function_newline = "\r\n" if "\r\n" in body else "\n"
    declaration_re = re.compile(
        r"(?m)^[ \t]*(?://[^\r\n]*\r?\n[ \t]*)?"
        r"const bool bWasParryCounter\s*=\s*\r?\n"
        r"[ \t]*bDrawingForParryCounter\s*\|\|\s*\r?\n"
        r"[ \t]*\(Defense\s*&&\s*Defense->IsAwaitingParryCounter\(\)\);[ \t]*(?:\r?\n)?"
    )
    declarations = list(declaration_re.finditer(body))

    # Idempotent path: an earlier Stage 2 run may already have moved the context
    # before the progression/recognition block, where the old comment anchor no longer exists.
    if "SpellProgression->GetUnlockedPatternIds()" in body:
        if len(declarations) == 1 and declarations[0].start() < body.find("SpellProgression->GetUnlockedPatternIds()"):
            return controller
        raise RuntimeError("ConfirmMagicDrawingMode() zawiera niekompletną integrację Stage 2; nie wprowadzono zmian.")

    if len(declarations) > 1:
        raise RuntimeError(
            "W ConfirmMagicDrawingMode() znaleziono więcej niż jedną deklarację bWasParryCounter. "
            "Nie wprowadzono zmian; sprawdź tę funkcję ręcznie."
        )

    recognize_anchor = re.search(r"(?m)^[ \t]*// Recognize the pattern\.[ \t]*\r?\n", body)
    if not recognize_anchor:
        recognize_anchor = re.search(
            r"(?m)^[ \t]*const FMagicRecognitionResult Recognition\s*=\s*\r?\n",
            body,
        )
    if not recognize_anchor:
        raise RuntimeError("Nie znaleziono miejsca rozpoznawania gestu w ConfirmMagicDrawingMode().")

    # Keep the existing declaration if already placed before recognition; otherwise move it.
    if declarations:
        decl = declarations[0]
        declaration_text = decl.group(0)
        body_without_decl = body[:decl.start()] + body[decl.end():]
        # Re-find insertion location after removal.
        anchor = re.search(r"(?m)^[ \t]*// Recognize the pattern\.[ \t]*\r?\n", body_without_decl)
        if not anchor:
            anchor = re.search(r"(?m)^[ \t]*const FMagicRecognitionResult Recognition\s*=\s*\r?\n", body_without_decl)
        if not anchor:
            raise RuntimeError("Po przeniesieniu kontekstu Parry nie znaleziono miejsca rozpoznawania gestu.")
        if decl.start() < recognize_anchor.start():
            # Declaration was already before recognition; preserve its current placement.
            return controller
        # Strip old contextual comment from the moved block; use a precise new comment.
        indent_match = re.search(r"(?m)^([ \t]*)const bool bWasParryCounter", declaration_text)
        indent = indent_match.group(1) if indent_match else "    "
        moved = (
            f"{indent}// Determine the Parry context before selecting the recognition path.{function_newline}"
            f"{indent}const bool bWasParryCounter ={function_newline}"
            f"{indent}\tbDrawingForParryCounter ||{function_newline}"
            f"{indent}\t(Defense && Defense->IsAwaitingParryCounter());{function_newline}{function_newline}"
        )
        body = body_without_decl[:anchor.start()] + moved + body_without_decl[anchor.start():]
    else:
        indent_match = re.search(r"(?m)^([ \t]*)// Recognize the pattern\.", body)
        indent = indent_match.group(1) if indent_match else "    "
        inserted = (
            f"{indent}// Determine the Parry context before selecting the recognition path.{function_newline}"
            f"{indent}const bool bWasParryCounter ={function_newline}"
            f"{indent}\tbDrawingForParryCounter ||{function_newline}"
            f"{indent}\t(Defense && Defense->IsAwaitingParryCounter());{function_newline}{function_newline}"
        )
        body = body[:recognize_anchor.start()] + inserted + body[recognize_anchor.start():]

    return controller[:body_open + 1] + body + controller[end - 1:]


try:
    updated = {key: read_source(path) for key, path in FILES.items()}

    # 1. Progression API: enumerate PatternIds for unlocked spell definitions.
    progression_h = updated["progression_h"]
    new_decl = "    TArray<FName> GetUnlockedPatternIds() const;"
    if "GetUnlockedPatternIds() const" not in progression_h:
        declaration = "    bool IsSpellUnlockedByPatternId(FName PatternId) const;"
        progression_h_newline = "\r\n" if "\r\n" in progression_h else "\n"
        progression_h = replace_once(
            progression_h,
            declaration,
            declaration + progression_h_newline + progression_h_newline +
            "    /** Returns only pattern IDs belonging to currently unlocked spells. */" + progression_h_newline +
            "    UFUNCTION(BlueprintPure, Category=\"ARDungeon|Progression\")" + progression_h_newline + new_decl,
            "IsSpellUnlockedByPatternId declaration",
        )
    updated["progression_h"] = progression_h

    progression_cpp = updated["progression_cpp"]
    if "UARDungeonSpellProgressionComponent::GetUnlockedPatternIds() const" not in progression_cpp:
        signature = "bool UARDungeonSpellProgressionComponent::IsSpellUnlockedByPatternId(const FName PatternId) const"
        _, _, fn_end = find_function_bounds(progression_cpp, signature, "IsSpellUnlockedByPatternId")
        progression_newline = "\r\n" if "\r\n" in progression_cpp else "\n"
        lines = [
            "", "", "TArray<FName> UARDungeonSpellProgressionComponent::GetUnlockedPatternIds() const", "{",
            "    TArray<FName> Result;",
            "    for (const TObjectPtr<UARDungeonSpellDefinition>& Spell : SpellDefinitions)", "    {",
            "        if (IsValid(Spell) && !Spell->PatternId.IsNone() && IsSpellUnlocked(Spell->SpellId))", "        {",
            "            Result.AddUnique(Spell->PatternId);", "        }", "    }", "    return Result;", "}"
        ]
        addition = progression_newline.join(lines) + progression_newline
        progression_cpp = progression_cpp[:fn_end] + addition + progression_cpp[fn_end:]
    updated["progression_cpp"] = progression_cpp

    # 2. Add an optional whitelist to gesture recognition. nullptr preserves legacy unrestricted callers.
    magic_h = updated["magic_h"]
    old_decl = "FMagicRecognitionResult RecognizeCurrentGesture() const;"
    new_decl = "FMagicRecognitionResult RecognizeCurrentGesture(const TArray<FName>* AllowedPatternIds = nullptr) const;"
    if new_decl not in magic_h:
        magic_h = replace_once(magic_h, old_decl, new_decl, "RecognizeCurrentGesture declaration")
    updated["magic_h"] = magic_h

    magic_cpp = updated["magic_cpp"]
    old_sig = "FMagicRecognitionResult UAuraMagicComponent::RecognizeCurrentGesture() const"
    new_sig = "FMagicRecognitionResult UAuraMagicComponent::RecognizeCurrentGesture(const TArray<FName>* AllowedPatternIds) const"
    if new_sig not in magic_cpp:
        magic_cpp = replace_once(magic_cpp, old_sig, new_sig, "RecognizeCurrentGesture definition")
    if "AllowedPatternIds->Contains(Pattern->PatternId)" not in magic_cpp:
        validity_block = re.compile(
            r"(?P<indent>^[ \t]*)if \(!IsValid\(Pattern\)\)\r?\n"
            r"(?P=indent)\{\r?\n"
            r"(?P=indent)[ \t]*continue;\r?\n"
            r"(?P=indent)\}\r?\n",
            re.MULTILINE,
        )
        match = validity_block.search(magic_cpp)
        if not match:
            raise RuntimeError("Nie znaleziono bloku IsValid(Pattern) w recognizerze.")
        indent = match.group("indent")
        newline = "\r\n" if "\r\n" in magic_cpp else "\n"
        filter_block = (
            f"{indent}if (AllowedPatternIds && !AllowedPatternIds->Contains(Pattern->PatternId)){newline}"
            f"{indent}{{{newline}"
            f"{indent}\tcontinue;{newline}"
            f"{indent}}}{newline}"
        )
        magic_cpp = magic_cpp[:match.end()] + filter_block + magic_cpp[match.end():]
    updated["magic_cpp"] = magic_cpp

    # 3. Controller: normal spells use unlocked patterns; successful Parry remains independent.
    controller = updated["controller_cpp"]
    include_anchor = '#include "Magic/MagicPatternDefinition.h"'
    controller_newline = "\r\n" if "\r\n" in controller else "\n"
    required_includes = controller_newline + '#include "Player/AuraPlayerState.h"' + controller_newline + '#include "ARDungeonSpellProgressionComponent.h"'
    if '#include "ARDungeonSpellProgressionComponent.h"' not in controller:
        controller = replace_once(controller, include_anchor, include_anchor + required_includes, "MagicPatternDefinition include")

    controller = ensure_parry_context_before_recognition(controller)

    newline = "\r\n" if "\r\n" in controller else "\n"
    old_recognition_re = re.compile(
        r"(?m)^(?P<indent>[ \t]*)// Recognize the pattern\.[ \t]*\r?\n"
        r"(?P=indent)const FMagicRecognitionResult Recognition\s*=\s*\r?\n"
        r"(?P=indent)[ \t]*MagicComponent->RecognizeCurrentGesture\(\);[ \t]*\r?\n"
    )
    if "SpellProgression->GetUnlockedPatternIds()" not in controller:
        matches = list(old_recognition_re.finditer(controller))
        if len(matches) != 1:
            raise RuntimeError(f"Oczekiwano jednego standardowego bloku rozpoznawania gestu, znaleziono: {len(matches)}.")
        indent = matches[0].group("indent")
        lines = [
            "// Parry patterns are independent from the regular spell unlock system.",
            "UARDungeonSpellProgressionComponent* SpellProgression = nullptr;",
            "TArray<FName> AllowedPatternIds;", "",
            "if (!bWasParryCounter)", "{",
            "    AAuraPlayerState* AuraPlayerState = Cast<AAuraPlayerState>(PlayerState);",
            "    SpellProgression = AuraPlayerState",
            "        ? AuraPlayerState->FindComponentByClass<UARDungeonSpellProgressionComponent>()",
            "        : nullptr;", "",
            "    if (!SpellProgression)", "    {",
            '        UE_LOG(LogTemp, Error, TEXT("[Magic Drawing] Spell progression component not found. Ordinary spell recognition blocked."));',
            "        if (IsValid(MagicDrawingWidget))", "        {", "            MagicDrawingWidget->ResetMagicDrawing();", "        }",
            "        return;", "    }", "",
            "    AllowedPatternIds = SpellProgression->GetUnlockedPatternIds();",
            "    if (AllowedPatternIds.Num() == 0)", "    {",
            '        UE_LOG(LogTemp, Warning, TEXT("[Magic Drawing] No unlocked spell patterns are available."));',
            "        if (IsValid(MagicDrawingWidget))", "        {", "            MagicDrawingWidget->ResetMagicDrawing();", "        }",
            "        return;", "    }", "}", "",
            "// Regular spell recognition is filtered; Parry keeps its unrestricted path.",
            "const FMagicRecognitionResult Recognition = bWasParryCounter",
            "    ? MagicComponent->RecognizeCurrentGesture()",
            "    : MagicComponent->RecognizeCurrentGesture(&AllowedPatternIds);"
        ]
        block = (newline.join(indent + line if line else "" for line in lines) + newline)
        controller = controller[:matches[0].start()] + block + controller[matches[0].end():]

    validation_re = re.compile(r"(?m)^(?P<indent>[ \t]*)// Verify that the recognized pattern belongs to the selected element\.[ \t]*\r?\n")
    if "has no unlocked spell definition" not in controller:
        validation_matches = list(validation_re.finditer(controller))
        if len(validation_matches) != 1:
            raise RuntimeError(f"Oczekiwano jednego miejsca walidacji elementu po rozpoznaniu gestu, znaleziono: {len(validation_matches)}.")
        indent = validation_matches[0].group("indent")
        lines = [
            "if (!bWasParryCounter)", "{",
            "    UARDungeonSpellDefinition* SpellDefinition =",
            "        SpellProgression->FindSpellDefinitionByPatternId(Recognition.PatternId);",
            "    if (!SpellDefinition || !SpellProgression->IsSpellUnlocked(SpellDefinition->SpellId))", "    {",
            "        UE_LOG(LogTemp, Warning, TEXT(\"[Magic Drawing] Pattern '%s' has no unlocked spell definition.\"), *Recognition.PatternId.ToString());",
            "        if (IsValid(MagicDrawingWidget))", "        {", "            MagicDrawingWidget->ResetMagicDrawing();", "        }",
            "        return;", "    }", "}", ""
        ]
        block = newline.join(indent + line if line else "" for line in lines) + newline
        controller = controller[:validation_matches[0].start()] + block + controller[validation_matches[0].start():]

    # Validate exactly one declaration within ConfirmMagicDrawingMode, not across the whole controller.
    fn_start, fn_open, fn_end = find_function_bounds(controller, "void AAuraPlayerController::ConfirmMagicDrawingMode()", "ConfirmMagicDrawingMode")
    confirm_body = controller[fn_open + 1:fn_end - 1]
    if confirm_body.count("const bool bWasParryCounter =") != 1:
        raise RuntimeError(
            "Kontrola końcowa nie powiodła się: w ConfirmMagicDrawingMode() oczekiwano jednej deklaracji bWasParryCounter, "
            f"znaleziono: {confirm_body.count('const bool bWasParryCounter =')} ."
        )
    if "SpellProgression->GetUnlockedPatternIds()" not in confirm_body:
        raise RuntimeError("Kontrola końcowa nie powiodła się: brak pobierania odblokowanych patternów w ConfirmMagicDrawingMode().")
    if "AllowedPatternIds->Contains(Pattern->PatternId)" not in updated["magic_cpp"]:
        raise RuntimeError("Kontrola końcowa nie powiodła się: filtr patternów nie został dodany.")

    updated["controller_cpp"] = controller

    # Verify all expected output before modifying any project file.
    changed = [(key, path) for key, path in FILES.items() if read_source(path) != updated[key]]
    if not changed:
        print("Stage 2 v3: patch wygląda na już zastosowany. Nie wprowadzono zmian.")
        sys.exit(0)
    existing_backups = [path.with_suffix(path.suffix + ".stage2.bak") for _, path in changed if path.with_suffix(path.suffix + ".stage2.bak").exists()]
    if existing_backups:
        print("ERROR: Znaleziono istniejące kopie .stage2.bak; nie nadpisano żadnego pliku:")
        for path in existing_backups: print(f"  {path.relative_to(ROOT)}")
        print("Zrób kopię aktualnych plików lub zmień nazwy starych kopii przed ponowną próbą.")
        sys.exit(1)

    # Back up all affected files first, then replace atomically.
    for key, path in changed:
        shutil.copy2(path, path.with_suffix(path.suffix + ".stage2.bak"))
    temp_paths = []
    try:
        for key, path in changed:
            temp = path.with_suffix(path.suffix + ".stage2.tmp")
            write_source(temp, updated[key])
            temp_paths.append((temp, path))
        for temp, path in temp_paths:
            temp.replace(path)
    except Exception:
        for temp, path in temp_paths:
            if temp.exists(): temp.unlink()
        for key, path in changed:
            backup = path.with_suffix(path.suffix + ".stage2.bak")
            if backup.exists(): shutil.copy2(backup, path)
        raise

    print("Stage 2 v3: powiązanie rozpoznawania patternów z progresją zastosowane.")
    for key, path in changed:
        print(f"UPDATED: {path.relative_to(ROOT)}")
        print(f"BACKUP:  {path.with_suffix(path.suffix + '.stage2.bak').relative_to(ROOT)}")
    print("Zwykłe zaklęcia rozpoznają wyłącznie patterny odblokowanych umiejętności.")
    print("Patterny Parry zachowują niezależną ścieżkę rozpoznawania.")
    print("Mana, targetowanie i obrażenia nie są zmieniane w Stage 2.")

except Exception as exc:
    print(f"ERROR: {exc}")
    sys.exit(1)
