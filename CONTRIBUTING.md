# Mitwirken

Vielen Dank für Ihr Interesse am raspdif-Projekt! Diese Richtlinien sollen helfen, einen reibungslosen und effektiven Entwicklungsprozess zu gewährleisten.

## Entwicklungsumgebung

1. Klonen Sie das Repository:
   ```bash
   git clone https://github.com/username/raspdif.git
   cd raspdif
   ```

2. Stellen Sie sicher, dass alle Abhängigkeiten installiert sind:
   ```bash
   sudo apt-get update
   sudo apt-get install gcc make gcc-arm-linux-gnueabihf
   ```

## Entwicklungsprozess

1. Erstellen Sie einen Feature-Branch von `develop`:
   ```bash
   git checkout -b feature/ihre-feature-beschreibung
   ```

2. Implementieren Sie Ihre Änderungen
3. Führen Sie die Tests aus
4. Erstellen Sie einen Pull Request

## Tests

### Unit Tests ausführen

Die Tests müssen als Root auf einem Raspberry Pi 4 ausgeführt werden:

```bash
sudo make test
```

### Test-Kategorien

1. SPDIF-Encoding-Tests (`source/tests/spdif_test.c`)
   - Überprüfung der Bitmanipulation
   - Validierung der Kanalstatusbit-Verarbeitung
   - Tests der Frame-Synchronisation

2. PCM-Konfigurationstests (`source/tests/pcm_test.c`)
   - Initialisierungstests
   - Sample-Rate-Konfiguration
   - FIFO-Management
   - Interrupt-Handling

3. DMA-Tests (`source/tests/dma_test.c`)
   - Cache-Kohärenz
   - Kanalausrichtung
   - Burst-Transfer-Modi
   - Interrupt-Verarbeitung
   - 2D-Transfer-Unterstützung

4. Performance-Tests (`source/tests/performance_test.c`)
   - DMA-Durchsatz (>100 Mbit/s)
   - SPDIF-Encoding-Latenz (<1µs/Frame)
   - PCM-Rate-Umschaltung (<10µs)

### Neue Tests hinzufügen

1. Erstellen Sie eine neue Testdatei in `source/tests/`
2. Verwenden Sie das Unity-Test-Framework
3. Fügen Sie die Tests zur `Makefile` hinzu
4. Dokumentieren Sie die Tests

## Kontinuierliche Integration (CI)

Die CI-Pipeline wird automatisch bei Pull Requests und Commits auf `main` und `develop` ausgeführt.

### CI-Schritte

1. Build-Überprüfung
   - Clean Build
   - Cross-Compilation für ARM

2. Test-Ausführung
   - Unit Tests (auf Pi 4)
   - Performance-Tests

3. Code-Qualität
   - Static Analysis (cppcheck)

### CI-Status überprüfen

1. Prüfen Sie den CI-Status in Ihrem Pull Request
2. Beheben Sie fehlgeschlagene Tests oder Lint-Fehler
3. Warten Sie auf erfolgreiche CI-Durchläufe vor dem Merge

## Codierungsrichtlinien

1. Formatierung
   - Einrückung: 4 Spaces
   - Klammern auf neuer Zeile
   - Maximal 80 Zeichen pro Zeile

2. Dokumentation
   - Funktionsheader mit Beschreibung
   - Wichtige Algorithmen kommentieren
   - Komplexe Berechnungen erklären

3. Fehlerbehandlung
   - Rückgabewerte prüfen
   - Ressourcen sauber freigeben
   - Fehler loggen

## Pull Requests

1. PR-Beschreibung
   - Klare Beschreibung der Änderungen
   - Referenz auf Issues
   - Testabdeckung erwähnen

2. Review-Prozess
   - Code Review durch Maintainer
   - CI-Tests bestanden
   - Dokumentation aktualisiert

## Support

Bei Fragen oder Problemen:
1. Issues prüfen
2. Neue Issue erstellen
3. Diskussionen im PR