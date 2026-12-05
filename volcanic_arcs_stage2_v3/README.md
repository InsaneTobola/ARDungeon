# ARDungeon – Stage 2 v3: Pattern Unlock Integration

## Zakres
- Udostępnia listę `PatternId` należących do odblokowanych definicji umiejętności.
- Zwykłe rozpoznawanie gestów ogranicza do patternów odblokowanych umiejętności.
- Patterny Parry zachowują niezależną ścieżkę bez sprawdzania run i progresji.
- Deklaracja `bWasParryCounter` jest przenoszona lub dodawana wyłącznie w `ConfirmMagicDrawingMode()`; inne funkcje kontrolera nie wpływają na walidację.
- Obsługuje pliki źródłowe z zakończeniami linii CRLF i LF.
- Nie zmienia pobierania many, targetowania ani zadawania obrażeń.

## Wymagania
Stage 1 musi być zastosowany i skompilowany. W lokalnym `ARDungeonSpellProgressionComponent.h` zbiór `UnlockedSpellIds` powinien być `TArray<FName>` po poprawce Stage 1 kompilacji.

## Instalacja
1. Rozpakuj folder `volcanic_arcs_stage2_v3` do katalogu głównego projektu (obok `Aura.uproject`).
2. Uruchom PowerShell w katalogu głównym projektu.
3. Wykonaj:
   `python .\volcanic_arcs_stage2_v3\apply_stage2_pattern_unlock_patch.py`
4. Zbuduj `Development Editor | Win64` w Visual Studio.

Skrypt sprawdza wymagane pliki i fragmenty przed zapisaniem zmian. Tworzy kopie zapasowe `.stage2.bak`. Jeśli istnieją już takie kopie dla plików, które wymagają zmiany, zatrzyma się bez nadpisywania ich.

Jeżeli skrypt zgłosi problem, nie usuwaj ręcznie kopii zapasowych ani nie próbuj łączyć wersji Stage 2. Prześlij pełny komunikat.
