# raspdif - Raspberry Pi S/PDIF
S/PDIF-Audioausgabe auf dem Raspberry Pi ohne HAT.

raspdif stellt ein natives ALSA-Gerät für die S/PDIF-Audioausgabe bereit. Samples werden kodiert und als S/PDIF-Daten auf GPIO21 (Pin 40 auf J8) übertragen. Für ältere Boards oder andere Pin-Konfigurationen siehe [Alternativer GPIO](#alternativer-gpio).

**Inhaltsverzeichnis**
- [Kompilieren](#kompilieren)
- [ALSA-Konfiguration](#alsa-konfiguration)
- [Signalpegel](#signalpegel)
- [Alternativer GPIO](#alternativer-gpio)
- [Optischer TOSLINK-Ausgang](#optischer-toslink-ausgang)

## Kompilieren
### Voraussetzungen
* clang
* libasound2-dev - Erforderlich für das Kompilieren des ALSA-Plugins.
* Raspberry Pi OS

Installieren der notwendigen Pakete
```
sudo apt-get install build-essential clang git libasound2-dev
```

Führen Sie einfach `make` aus. Derzeit ist keine Konfiguration erforderlich.
```
make
```
Installieren an den Standardspeicherort (`/usr/local/bin` und ALSA-Plugin-Verzeichnis)
```
sudo make install
```

## ALSA-Konfiguration
ALSA kann so konfiguriert werden, dass raspdif nahtlos verwendet wird. Jede Anwendung, die ALSA unterstützt, gibt dann über raspdif aus. Dies ermöglicht auch den Zugriff auf andere ALSA-Plugins wie `softvol`.

Die [Beispielkonfiguration](asound.conf) kann entweder in `/etc/asound.conf` für eine systemweite Konfiguration oder in `~/.asoundrc` für eine Benutzerkonfiguration verwendet werden.
```
# /etc/asound.conf
# Diese Datei konfiguriert das native raspdif ALSA-Plugin.

# 1. Definieren Sie das Low-Level-Hardwaregerät mit unserem nativen Plugin.
#    Hier können wir Optionen an das Plugin übergeben.
pcm.raspdif_hw {
    type raspdif
    # Optional: Entkommentieren Sie die folgende Zeile, um den alternativen GPIO-Pin (GPIO31) zu verwenden
    # gpio "alt"
}

# 2. Erstellen Sie eine Plug-Schicht über dem Hardwaregerät.
#    Dies ermöglicht eine automatische Konvertierung von Abtastrate und Format,
#    wodurch das Gerät mit einer größeren Auswahl an Anwendungen kompatibel wird.
pcm.raspdif {
  type plug
  slave.pcm "raspdif_hw"
  hint {
    description "S/PDIF output via raspdif plugin"
  }
}

# 3. Setzen Sie raspdif als Standard-Ausgabegerät für alle Anwendungen.
pcm.!default {
    type plug
    slave.pcm "raspdif"
}
```

Ein raspdif-Gerät sollte jetzt mit `aplay -L` sichtbar sein.
```
$ aplay -L
null
    Discard all samples (playback) or generate zero samples (capture)
default
    S/PDIF output via raspdif plugin
raspdif
    S/PDIF output via raspdif plugin
```

## Das `raspdif`-Tool
Das `raspdif`-Tool ist ein Kommandozeilenprogramm, das hauptsächlich zum Debuggen und für fortgeschrittene Anwendungsfälle gedacht ist. Es liest rohe PCM-Daten von stdin oder aus einer Datei und gibt sie auf dem S/PDIF-Ausgang aus.

### Kommandozeilenargumente
```
Usage: raspdif [OPTION...]

  -i, --input=INPUT_FILE     Read data from file instead of stdin.
  -r, --rate=RATE            Set audio sample rate. Default: 44.1 kHz
  -f, --format=FORMAT        Set audio sample format to s16le or s24le. Default: s16le
  -k, --no-keep-alive        Don't send silent noise during underrun.
  -d, --disable-pcm-on-idle  Disable PCM during underrun.
  -v, --verbose              Enable debug messages.
      --alt-gpio             Use alternate GPIO pin (GPIO31).
      --buffer-size=SIZE     Set the buffer size in frames.
      --buffer-count=COUNT   Set the number of buffers.
  -?, --help                 Give this help list
      --usage                Give a short usage message
  -V, --version              Print program version
```

## Signalpegel
Die S/PDIF-Spezifikation fordert 0,5 V Vpp, wenn 75 Ohm am Ausgang angeschlossen sind. Um diese Pegel von der nominalen 3,3-V-Signalisierung des Raspberry Pi zu erreichen, kann ein einfacher resistiver Teiler mit einem 390-Ohm-Widerstand in Reihe mit dem Ausgang aufgebaut werden.

![Resistiver Teiler](raspdif_divider.png)

Mein DAC und Receiver hatten jedoch kein Problem damit, das volle 3,3-V-Signal zu empfangen. Benutzung auf eigene Gefahr.

## Alternativer GPIO
raspdif kann so konfiguriert werden, dass es auf GPIO31 anstelle des standardmäßigen GPIO21 ausgibt. Bei Rev 2-Boards befindet sich GPIO31 auf dem P5-Header.

Um dies zu tun, fügen Sie die Option `gpio "alt"` zur `raspdif_hw`-Definition in Ihrer `asound.conf` hinzu.

## Optischer TOSLINK-Ausgang
Danke an @tlalexander.
> Ich habe herausgefunden, dass wenn man eine rote LED und einen Widerstand (ich habe ungefähr 600 Ohm verwendet) an den Ausgangspin und die Masse anschließt, dies für die optische Audioausgabe funktioniert.