# Anleitung zu RookStudio

Diese Anleitung beschreibt jede Seite, jede Einstellung und jede Datei von RookStudio: Engines, die Turniere spielen,
und das Studium von Partien (Datenbanken, Notation, der Eröffnungsbaum, Repertoires, Lichess und ein lokaler
Assistent). Das [README](../README.md) sagt, was das Programm ist, wo man es herunterlädt und wie man es baut. Im
Programm öffnet F1 diese Anleitung neben der Seite, beim Abschnitt zu dem, was unter der Maus liegt, in der Sprache der
Oberfläche (siehe [Hilfe im Programm](#hilfe-im-programm)).

## Schnellstart
<!-- en: quick-start 92353f2c -->

### Ihre Partien studieren
<!-- en: studying-your-games 9a78e41c -->

1. **Eine Datenbank.** In der Leiste *Datenbanken*, dann *Neue Datenbank*, direkt benannt, und *Datei importieren…*:
   eine PGN-Datei oder eine Datei `.zst`, `.gz` oder `.zip`, die eine enthält (eine auf die Seite gezogene Datei tut
   dasselbe). Die Partien kommen im Hintergrund, danach wird der Eröffnungsbaum der Datenbank erstellt.
2. **Eine Partie.** Ein Klick auf eine Partie der Liste zeigt sie daneben; Enter oder ein Doppelklick öffnet sie auf dem
   *Brett*. Strg+O öffnet dort eine PGN-Datei, Strg+V fügt eine Partie oder eine FEN ein.
3. **Eine Engine.** Die Analyse braucht eine Engine: Bei leerer Bibliothek bietet der Tab *Analyse* an, Gaia mit einem
   Klick herunterzuladen (siehe [Beliebte Engines](#beliebte-engines)). A startet und beendet die Analyse der Stellung,
   G analysiert die ganze Partie (Alt+A und Alt+G auf dem Brett fürs Studium).
4. **Ihre Notizen.** Enter schreibt einen Kommentar nach dem Zug, `!` und `?` setzen Symbole, ein anderer Zug als der
   der Partie beginnt eine Variante, die rechte Maustaste zeichnet Pfeile und Felder; Strg+S speichert die Partie in
   ihre Datenbank.

### Ihr erstes Turnier
<!-- en: your-first-tournament 75e9a891 -->

1. **Engines.** In der Leiste links *Engines*, dann *Hinzufügen…*, und wählen Sie das Programm einer Engine (eine
   ausführbare UCI- oder WinBoard-Datei): Es wird einmal gestartet, um seinen Namen und seine Optionen zu lesen.
   *Importieren…* > *Eine Engine-Liste…* übernimmt die Engines eines anderen Programms (cutechess, Banksia, Arena,
   ChessGUI), *Importieren…* > *Alle Engines eines Ordners…* alle Programme eines Ordners. *Prüfen* sagt Ihnen, ob eine
   Engine funktioniert.
2. **Neues Turnier.** *Turniere* > *Neues Turnier*. Wählen Sie ein *Format* aus seiner Liste (*Rundenturnier*,
   *Gauntlet*…) und eine *Bedenkzeit* (*10+0.1* für einen ersten Versuch), und lassen Sie die anderen Zeilen, wie sie
   sind.
3. **Teilnehmer.** Doppelklicken Sie Engines in der *Bibliothek* neben den Teilnehmern, oder wählen Sie mehrere aus und
   drücken Sie Enter.
4. **Start.** Das Turnier öffnet sich in seinem Arbeitsbereich: *Übersicht* für die Tabelle und die verbleibende
   Zeit, *Live* für die laufenden Partien.

Die Zusammenfassung rechts in der Einrichtung sagt, wie viele Partien gespielt werden und wie lange sie dauern, und was
schiefgehen würde (ein Programm, das nicht gefunden wird, zu viele Threads, ein fehlendes Buch), jeweils mit einem
Knopf, der es behebt.

### Eine neue Version einer Engine testen
<!-- en: testing-a-new-version-of-an-engine 300dc828 -->

1. Fügen Sie beide Versionen zur Bibliothek hinzu.
2. *Neues Turnier*, *Format*: *SPRT Verbesserung [0, 3]* (bringt die neue Version etwas?) oder
   *SPRT keine Verschlechterung [-5, 0]* (ist sie nicht schwächer?).
3. Wählen Sie die neue Version als **A** und die alte als **B**, eine kurze Bedenkzeit (*10+0.1*) und unter
   *Eröffnungen* ein Buch mit ausgeglichenen Stellungen (EPD), dann **Start**.

Das Match endet von selbst, sobald der SPRT entscheidet: H1 angenommen (A ist stärker, gemessen an den Grenzen) oder H0
angenommen (es ist nicht stärker). Die *Übersicht* zeigt die Elo, die LLR und ihre Grenzen, während die Partien
eintreffen. Die Einrichtung bleibt erhalten: Wählen Sie beim nächsten Mal die nächste Version als A und **Start**, oder
klicken Sie beim beendeten Match auf *Neu starten mit…*.

### Wie es weitergeht
<!-- en: where-to-go-next d21be582 -->

- [Neues Turnier](#neues-turnier): jede Einstellung, und [Tipps](#tipps-für-die-einstellungen), wie Sie sie wählen;
- [Ein Turnier durchführen](#ein-turnier-durchführen): was die Tabs zeigen, Pausieren, ein Turnier ändern, während es
  läuft;
- [Elo-Listen](#elo-listen): eine Rangliste über alle gespielten Partien;
- [Datenbanken](#datenbanken), [das Brett fürs Studium](#das-brett-fürs-studium), [die Seite
  Eröffnungen](#die-seite-eröffnungen), [die Seite Lichess](#die-seite-lichess) und [der Assistent](#der-assistent) für
  Ihre eigenen Partien;
- [Ansichten](#ansichten): die Seiten der Leiste, wie Sie sie haben wollen;
- [Übertragung](#übertragung): die Partien live auf einer Webseite, in TLCV oder auf lichess;
- [Fehlerbehebung](#fehlerbehebung), wenn etwas schiefgeht, und das [Glossar](#glossar) für die Begriffe der Tester.

## Das Fenster
<!-- en: the-window 3a5230d4 -->

### Die Seiten
<!-- en: the-pages ea448d7c -->

Eine Navigationsleiste links führt zu den Seiten der gezeigten [Ansicht](#ansichten), in ihrer Reihenfolge:

| Seite | Inhalt |
|---|---|
| Startseite | Die Partie zum Weitermachen, was sich starten lässt, die letzten Partien, Ihre Datenbanken, Lichess und was läuft: Karten der Seiten der Ansicht (siehe [Die Startseite](#die-startseite)) |
| Turniere | Was läuft und was zu erledigen ist, die Warteschlange, die zuletzt beendeten Turniere, alle Turniere des Profils, *Neues Turnier* |
| Brett | Eine Partie oder eine Stellung von irgendwoher, analysiert von einer Engine der Bibliothek; in einer Ansicht fürs Studium die direkt bearbeitete Notation (siehe [Das Brett fürs Studium](#das-brett-fürs-studium)) |
| Datenbanken | Ihre Partiedatenbanken: Import, die Partieliste, die Suchen, die Themen der Partien, die Texte einer Datenbank, die Kreuztabellen ihrer Turniere, die Dossiers der Spieler und die FIDE-Liste |
| Eröffnungen | Ihre Repertoires, ihre Abdeckung und ihre Lücken |
| Training | Die Wiederholung des Tages, die Aufgaben von Lichess, Ihre Fehler als Übungen, Züge erraten, Endspiele gegen die Tablebases, Matts, Brettvisualisierung (siehe [Die Seite Training](#die-seite-training)) |
| Spielen | Eine Partie gegen eine Engine der Bibliothek oder einen menschenähnlichen Gegner in der Stärke, die Sie wählen, mit ihren Eröffnungen, einer Bedenkzeit, den Regeln des Schachs oder einer Variante; ein eigenes Turnier unter Engines; und Ihre Partien auf Lichess, alle auf der Seite Brett gespielt (siehe [Die Seite Spielen](#die-seite-spielen)) |
| Lichess | Ihr Lichess-Konto, die Partien eines Spielers, die offiziellen Übertragungen, was die Analyse Lichess fragen darf |
| Engines | Die Engine-Bibliothek: Optionen, Prüfungen, Gruppen, Referenz-Elo, Import der Listen anderer Programme, die beliebten Engines |
| Bücher | Die Bibliothek der Eröffnungsbücher, und die Eröffnungen jedes Buchs mit dem, was an ihnen nicht stimmt |
| Suiten | Testsuiten (STS, WAC, ERET…): Engines gegen die Stellungen einer EPD-Datei |
| Elo-Listen | Eine Rangliste über alle Partien aller Turniere |
| Protokoll | Die eigene Ausgabe von fastchess und die Meldungen des Programms, und *Problem melden…* |
| Einstellungen | Sprache, Design, Größe der Oberfläche, Benachrichtigungen, das Aussehen der Bretter, die Ansichten, der Assistent, der Profil- und der Turnierordner, die entfernten Maschinen, das lichess-Token, die Version, die Art, wie das Fenster gezeichnet wird: zuerst die Abschnitte der Seiten der Ansicht, die anderen unter *Weitere Einstellungen* |

Ein Klick auf das Logo oben in der Leiste klappt sie weg, für mehr Platz: Ein schmaler Streifen mit einem kleinen Logo
bleibt, und die Seite nimmt die frei gewordene Breite ein. Ein Klick auf den Streifen klappt sie wieder auf.
<kbd>Strg</kbd>+<kbd>B</kbd> tut beides, und Strg+K bietet *Navigationsleiste zuklappen* oder *Navigationsleiste
aufklappen*. Zugeklappt erreichen Sie die Seiten weiter über ihre Tasten und Strg+K, und ein Punkt unter dem kleinen
Logo zeigt an, wenn etwas läuft, das die Knöpfe der Leiste zeigen (die Analyse des Bretts, die Partien der Turniere):
Sein Tooltip sagt, was. Die Leiste bleibt beim nächsten Start so, wie Sie sie verlassen haben, in jeder Ansicht; das
Großbild hat keine Leiste.

### Ansichten
<!-- en: views 9c72e404 -->

Eine Ansicht ist eine eigene Zusammenstellung von Seiten: bis zu drei, jede mit Name, Symbol und Farbe, umgeschaltet
oben in der Leiste. Jede Ansicht hat dort eine Marke, gefüllt für die gezeigte Ansicht, und der Name der gezeigten
Ansicht steht darunter; ein Klick auf eine Marke oder Strg+1 bis Strg+3 zeigt diese Ansicht, bei der Seite, auf der sie
war. Mit einer einzigen Ansicht verschwindet der Umschalter.

Der erste Start bietet drei an: *Tests* (Turniere, Engines, Bücher, Brett, Suiten, Elo-Listen, Protokoll), *Studium*
(Startseite, Brett, Datenbanken, Eröffnungen, Training, Spielen, Lichess, Engines) und *Alles* (alle Seiten). Die Seite
Einstellungen ist in jeder Ansicht. Eine Seite, die mit einer neuen Version kommt, wird nicht von selbst zu einer Ihrer
Ansichten hinzugefügt: Die Startseite bietet sie einmal an (siehe [Die Seite Training](#die-seite-training) und [Die
Seite Spielen](#die-seite-spielen)).

*Ansichten bearbeiten* öffnet anstelle der Seite die Bearbeitung der Ansichten: über *Einstellungen* > *Ansichten*, ⋯
unter dem Umschalter, einen Rechtsklick auf eine Marke (die Bearbeitung öffnet sich bei ihrer Ansicht) oder *Ansichten
bearbeiten…* in Strg+K. Sie enthält:

- die Ansichten, in der Reihenfolge von Strg+1 bis Strg+3 (*Nach oben*, *Nach unten*), *Neue Ansicht* (höchstens drei)
  und *Diese Ansicht löschen*;
- die gewählte Ansicht: ihren Namen (kurz: Er steht unter dem Umschalter), ihr Symbol (eines von zwölf), ihre Farbe
  (eine von sechs);
- ihr Brett: *Fürs Studium* (die direkt bearbeitete Notation, die Pfeile und Felder, die Tabs Baum, Referenzen und
  Fragen: siehe [Das Brett fürs Studium](#das-brett-fürs-studium)) oder *Für die Engine-Analyse* (das Brett der
  Engine-Tester, wie es war);
- ihre Seiten, angehakt, in der Reihenfolge der Leiste (↑ und ↓ neben jeder verschieben sie; die Seite Einstellungen
  bleibt am Ende); eine Seite kann in mehreren Ansichten sein, und *auch: …* nennt die anderen;
- die Leiste, wie sie aussehen wird.

Alles erscheint sofort in der Leiste. Strg+Z macht jede Änderung rückgängig, solange die Bearbeitung offen ist, Enter
übernimmt die Änderungen, Esc lässt die Ansichten, wie sie waren. *Vorgeschlagene Ansichten wiederherstellen* holt die
drei des ersten Starts zurück.

Strg+K listet jede Seite mit der Ansicht auf, in der sie sich öffnet: Wählen Sie eine Seite einer anderen Ansicht, wird
zu dieser umgeschaltet. Eine Seite, die in keiner Ansicht ist (ein Hinweis kann dorthin führen), öffnet sich in der
gezeigten Ansicht, mit *Zu … hinzufügen*.

### Der erste Start
<!-- en: the-first-start 18171dec -->

Beim ersten Start fragt RookStudio:

- nach der Sprache der Oberfläche;
- was Sie tun möchten: die angebotenen Ansichten, jede angehakt oder nicht (*Tests*, *Studium*, *Alles*), und welche
  zuerst erscheint;
- wenn ein fastchess-gui-Profil auf dem Computer ist, ob es kopiert werden soll: seine Engines, Bücher, Turniere und
  Einstellungen. fastchess-gui bleibt, wie es ist, und kann daneben weiterlaufen; *Ohne Kopie starten* lässt es
  unberührt.

Alles lässt sich später unter *Einstellungen* > *Ansichten* ändern.

### Hilfe im Programm
<!-- en: help-in-the-program c08dbff5 -->

- **Tooltips.** Lassen Sie die Maus auf einem Bedienelement ruhen, um zu sehen, was es tut. Der Tooltip eines Elements,
  das diese Anleitung weiter erklärt, endet mit *F1: mehr in der Anleitung*.
- **F1** öffnet diese Anleitung in einem Bereich rechts der Seite, beim Abschnitt zu dem, was unter der Maus liegt
  (eine Zeile der Einrichtung, eine Karte der Seite Turniere, ein Tab, eine Spalte der Tabelle); liegt nichts unter der
  Maus, beim Abschnitt des zuletzt angeklickten Bereichs, sonst der Seite. Das runde **?** neben dem Titel einer Seite
  öffnet den Abschnitt der Seite. F1 noch einmal oder Esc im Bereich schließt ihn.
- **Der Anleitungsbereich** zeigt einen Abschnitt mit seinen Unterabschnitten, und die Seite daneben bleibt bedienbar:
  Sie können die Erklärung lesen, während Sie die Einstellung ändern. Sein Kopf hat *Zurück* und *Vorwärts* (auch
  Alt+Links und Alt+Rechts oder die Seitentasten der Maus), *Inhalt* (alle Abschnitte), das Suchfeld (Strg+F im Bereich)
  und *Im Browser öffnen* (diese Anleitung auf GitHub, für die laufende Version). Die Suche findet jedes eingetippte
  Wort, in beliebiger Reihenfolge, unabhängig von Groß-/Kleinschreibung und Akzenten; Titel kommen zuerst, und die
  Treffer werden hervorgehoben. Links zu anderen Abschnitten öffnen sich im Bereich, Links zu Webseiten im Browser, und
  ein Codeblock hat *Kopieren*. Ziehen Sie am linken Rand des Bereichs, um ihn zu verbreitern; seine Breite bleibt
  erhalten.
- **Sprachen.** Die Anleitung ist in das Programm eingebaut, in jeder Sprache der Oberfläche, und passt zur laufenden
  Version; nichts wird aus dem Netz geholt. Ein Abschnitt, dessen Übersetzung fehlt oder älter ist als der englische
  Text, wird auf Englisch gezeigt, mit einer Zeile, die darauf hinweist. Die Release-Archive enthalten sie auch
  (`guide.md`, und `guide.<language>.md` für jede Übersetzung).
- **Strg+K**, die Befehlspalette, findet die Abschnitte der Anleitung nach ihren Titeln (*Anleitung: …*), und
  *Anleitung nach „…“ durchsuchen* durchsucht sie nach dem Eingetippten.
- **Meldungen.** Ein Problem, das das Programm meldet, nennt die Engine, die Datei oder die Ressource, mit der
  Behebung gleich daneben; ein **?** daneben öffnet seinen Eintrag in der [Fehlerbehebung](#fehlerbehebung).
- **Erste Schritte.** Bis ein erstes Turnier gestartet wurde, zeigt die Seite Turniere die Schritte des
  [Schnellstarts](#schnellstart), jeden mit seinem Knopf und abgehakt, sobald er erledigt ist; *Ausblenden* räumt sie
  weg.
- [Melden Sie ein Problem](#ein-problem-melden), wenn das Programm nicht tut, was es soll.

### Die Befehlspalette
<!-- en: the-command-palette 14590459 -->

**Strg+K** öffnet die Befehlspalette: die Seiten und Tabs, die Engines der Bibliothek (sie öffnet die Karte), die
Bücher, die Turniere der Seite Turniere, die Abschnitte der Anleitung und die gerade möglichen Aktionen (*Pause*,
*Fortsetzen*, *Alles pausieren*, *Stopp*, *Start*, *Zur Warteschlange hinzufügen*, *… neu starten mit…*, die Einträge
von *Importieren…*, *Die noch nicht geprüften prüfen*, *Für eine Rangliste exportieren…*, *Kopieren* der Tabelle,
*Version kopieren*, *Problem melden…*, die Brettfarben und Figurensätze, die Zugtöne ein oder aus…).
Groß-/Kleinschreibung spielt keine Rolle, und die eingetippten Buchstaben müssen nicht nebeneinander stehen („rl“
findet *Rangliste*); Namen, die mit ihnen beginnen oder mit einem Wort, das mit ihnen beginnt, kommen zuerst. Hoch und
Runter wählen, Enter führt aus, Esc schließt; Strg+K wird ignoriert, solange in ein Textfeld getippt wird.

### Sprache, Design und Größe
<!-- en: language-theme-and-size 954fe416 -->

Die Oberfläche gibt es auf Englisch, Französisch, Deutsch, Spanisch, Italienisch, brasilianischem Portugiesisch,
Russisch und vereinfachtem Chinesisch. Beim Start folgt sie der ersten bevorzugten Sprache des Systems (Englisch, wenn
es für diese keine Übersetzung gibt); in den **Einstellungen** lässt sie sich fest einstellen. Chinesisch verwendet eine
Schrift des Systems: Microsoft YaHei unter Windows, Noto Sans CJK oder WenQuanYi unter Linux. Das Design ist hell, außer
Sie wählen in den **Einstellungen** dunkel oder die Vorgabe des Systems.

Die spanische, italienische, portugiesische, russische und chinesische Übersetzung sind neu: Korrekturen von Spielern
dieser Sprachen sind willkommen. Die der Oberfläche sind einfache `.po`-Dateien in `gui/i18n`, die Poedit und
ähnliche Programme öffnen; die dieser Anleitung sind `docs/guide.<language>.md`.

Die Seiten nutzen das ganze Fenster, wie groß es auch ist: Die Bretter des Tabs Live wachsen mit, das Formular für ein
neues Turnier teilt sich in einem breiten Fenster in zwei Spalten, und die Liste der Seiten Engines, Bücher und
Elo-Listen lässt sich verbreitern, indem Sie ihren rechten Rand ziehen. Alles (Text, Knöpfe, Bretter) lässt sich
außerdem vergrößern oder verkleinern, von 80 bis 250 %: **Einstellungen** > Größe der Oberfläche, oder Strg + Mausrad,
Strg + und Strg -, und Strg 0 für die Rückkehr zu 100 %. F11 schaltet das Fenster auf Vollbild und zurück.

Ein Zähler auf dem Tab *Live* und auf dem Knopf *Turniere* gibt die Zahl der laufenden Partien an. Ein Zahlenfeld nimmt
Rechenausdrücke an: `40*60`, `15+10`, mit `+ - * /` und Klammern, ausgerechnet bei Enter oder wenn Sie das Feld
verlassen; Esc gibt dem Feld seinen Wert zurück.

### Bretter und ihre Knöpfe
<!-- en: boards-and-their-buttons 1ed997f4 -->

Unter jedem Brett, das eine Partie zeigt (das Nachspielen im Tab *Partien*, die Partie im Fokus in *Live*, ein
abgetrenntes Brett, die Seite Brett), führt eine Reihe kleiner Knöpfe zur Ausgangsstellung, zum vorherigen Zug, zum
nächsten und zum letzten Zug und dreht das Brett um; ihre Tooltips nennen die Tasten, die dasselbe tun: ← → Pos1 Ende,
und F zum Drehen. Wer die Tasten vorzieht, blendet die Knöpfe aus: mit **Einstellungen** > *Darstellung* >
*Navigationsknöpfe unter den Brettern*, mit einem Rechtsklick auf sie oder mit der Befehlspalette (*Navigationsknöpfe
unter den Brettern ausblenden*, und *Navigationsknöpfe unter den Brettern anzeigen*, um sie zurückzuholen). Das
Mausrad über einer Zugliste scrollt die Liste, nie die Züge. **A** auf einem beliebigen Brett öffnet seine Stellung auf
der Seite [Brett](#brett) und analysiert sie.

### Version und neue Versionen
<!-- en: version-and-new-versions 33e764fb -->

Die Version steht im Fenstertitel und in den **Einstellungen**, deren *Kopieren* sie zusammen mit dem System in die
Zwischenablage legt, für einen Fehlerbericht.

RookStudio kann sich selbst aktualisieren. Der erste Start fragt, was mit neuen Versionen geschehen soll, und in den
**Einstellungen** lässt es sich ändern:

- *Nie nach neuen Versionen suchen*, die Wahl am Anfang: GitHub wird nichts gefragt;
- *Mir sagen, wenn eine neue Version erscheint*: Beim Start, höchstens einmal am Tag, wird GitHub nach der neuesten
  Version gefragt. Ist sie neuer, sagt es die Startseite, mit *Aktualisieren* und der Größe, *Neuerungen* (ihre
  Hinweise) und *Ausblenden* (bis zur nächsten Version);
- *Neue Versionen herunterladen und beim Beenden installieren*: kein Klick nötig.

*Nach einer neuen Version suchen*, in den **Einstellungen** und in Ctrl+K, fragt sofort, unabhängig von der Wahl. Die
Anfrage an GitHub enthält nichts über Sie.

*Aktualisieren* lädt die Version im Hintergrund herunter und zeigt den Fortschritt; Sie können die Seite wechseln und
weiterarbeiten. Nach einer Unterbrechung macht *Fortsetzen* dort weiter, wo der Download stehen geblieben ist. Die Datei
wird vor dem Entpacken geprüft: Es muss die sein, mit der die Version von RookStudio signiert wurde, sonst wird nichts
installiert. Dann installiert *Jetzt neu starten* sie, oder Sie beenden RookStudio einfach.

Nichts wird je unterbrochen: Ein laufendes Turnier, die Partie des Lichess-Bots oder ein anderes Fenster von RookStudio
verschiebt die Installation, und der Hinweis sagt, worauf sie wartet. Während Ihrer Live-Partien online wird nichts
angezeigt und nichts heruntergeladen; ein Punkt an *Einstellungen* sagt, dass eine Version erschienen ist.

Nur die Dateien des Programms werden ersetzt. Ihr Profil, Ihre Datenbanken und alles, was Sie in den Ordner von
RookStudio gelegt haben (`data` des portablen Modus, Engines, Bücher), bleiben unberührt. Die vorherige Version wird bis
zum nächsten Update aufbewahrt: *Zurück zu…*, in den **Einstellungen**, startet mit ihr neu. Eine unterbrochene
Installation (Strom, Absturz) wird beim nächsten Start beendet.

Wo RookStudio sich nicht ersetzen kann, sagt es warum und bietet die *Download-Seite* an: ein vom System geschützter
Ordner (`C:\Program Files`), oder unter macOS ein Programm, das noch dort liegt, wohin es heruntergeladen wurde, und
zuerst nach *Programme* gehört. Ein aus den Quellen gebautes oder von einer Paketverwaltung installiertes RookStudio
wird so aktualisiert, wie es installiert wurde.

### Ein Problem melden
<!-- en: reporting-a-problem 9ce2c705 -->

*Problem melden…* (in den **Einstellungen**, auf der Seite **Protokoll**, in der Befehlspalette) zeigt, was mitginge,
bevor irgendetwas geht: die Version, das System (Betriebssystem, Prozessor, Speicher, Grafikkarte und Treiber) und die
letzten Zeilen des Protokolls, jeweils zum Anhaken, und ein Bild des Fensters, wie es war, als Sie die Meldung öffneten.
Das Bild bleibt außen vor, solange Sie nicht *Ja* sagen: Ziehen Sie für einen Pfeil, einen Kreis, einen zu verdeckenden
oder den zu behaltenden Teil, klicken Sie für ein Wort; was verdeckt ist, ist nicht mehr im Bild, also nicht nur unter
einem Rechteck, das sich abheben ließe, und Strg+Z nimmt die letzte Markierung zurück.

*Den Bericht auf GitHub öffnen* öffnet im Browser ein neues Issue aus dem Formular für Fehlerberichte, schon ausgefüllt.
GitHub nimmt kein Bild von einem Programm an: Es ist in der Zwischenablage, und Sie fügen es in den Text ein (Strg+V).
Lesen Sie den Bericht vor dem Absenden, entfernen Sie, was Sie nicht zeigen wollen (Pfade, Engine-Namen), und schreiben
Sie, was Sie getan haben, was Sie erwartet haben und was passiert ist. Das Programm selbst sendet nichts. Die Meldung
eines Fehlschlags beim Start öffnet dasselbe Formular, ohne Bild. Ideen gehören an denselben Ort: *New issue*, *Idea*.

### Größe und Lage des Fensters
<!-- en: window-size-and-place 892d41c4 -->

Das Fenster öffnet sich so, wie Sie es verlassen haben: seine Größe, seine Lage auf den Bildschirmen, maximiert oder
nicht. Ist der Bildschirm, auf dem es war, nicht mehr da (ein abgesteckter Monitor), öffnet es sich in der Mitte des
Hauptbildschirms; passt seine Größe nicht mehr auf den Bildschirm (eine geringere Auflösung), in der Standardgröße. Die
herausgezogenen Bereiche, etwa ein abgetrenntes Brett, kommen ebenfalls dorthin zurück, wo sie waren (`layout.ini`), und
ins Fenster, wenn ihr Bildschirm fehlt. Wayland lässt ein Programm die Lage seines Fensters nicht wählen: Dort kehren
nur die Größe und der maximierte Zustand zurück.

### Wie das Fenster gezeichnet wird
<!-- en: drawing-the-window caff7bef -->

Das Fenster wird mit OpenGL 3.2 gezeichnet. Wo es das nicht gibt (eine virtuelle Maschine ohne 3D-Beschleunigung, ein
Remotedesktop, ein alter Server), zeichnet das Programm es stattdessen mit dem eigenen Renderer von SDL: Direct3D 11
unter Windows, OpenGL 2.1 oder allein mit dem Prozessor. Das Protokoll nennt den gewählten Weg und warum OpenGL nicht
verwendet wurde; **Einstellungen** > Grafikausgabe zeigt es auch, mit dem Namen der Grafikkarte, wenn OpenGL zeichnet.
*Software-Rendering* dort (oder `--software` in der Befehlszeile, für einen Start) lässt ab dem nächsten Start den
Prozessor das Fenster zeichnen, für einen Grafiktreiber, der versagt oder abstürzt. Das kostet mehr Prozessorzeit,
zeichnet nur neu, was sich ändert (und was sich bewegt, etwa Uhren, 15-mal pro Sekunde statt 30, solange Maus und Tasten
ruhen), zeichnet eckige Ecken, und die Bereiche des Arbeitsbereichs schweben im Hauptfenster statt auf einem anderen
Bildschirm. Unter Wayland (und unter macOS) wird das Bild des Prozessors trotzdem über den Grafiktreiber gezeigt; gibt
es keinen, starten Sie das Programm mit `SDL_VIDEODRIVER=x11`. Funktioniert keine Art des Zeichnens, sagt eine Meldung
das, bevor das Programm endet.

### Darstellung
<!-- en: appearance 0cb39a56 -->

**Einstellungen** > *Darstellung* legt fest, wie jedes Brett des Programms aussieht (das Live-Mosaik und die
verfolgte Partie, die abgetrennten Bretter, das Großbild, eine in *Partien* nachgespielte Partie, der Tab
*Eröffnungen*, die Eröffnungen eines Buchs), mit einem kleinen Brett neben der Auswahl, das sie zeigt:

![Einstellungen > Darstellung: das braune Brett und die Figuren Celtic](screenshots/appearance.png)

- **Brett**: die Farben der Felder, jeweils für das helle und für das dunkle Design (gezeichnet wird das Brett des
  verwendeten Designs). Eine Vorgabe (*Blaugrau*, die Farben der früheren Versionen; *Braun*; *Blau*; *Grün*; *Grau*)
  oder *Eigene*: Ein Klick auf *Helle Felder*, *Dunkle Felder* oder *Letzter Zug* öffnet eine Farbauswahl, und wer
  eine Farbe ändert, macht das Brett zu einem eigenen, ausgehend von den Farben, die es hatte. *Letzter Zug* liegt über
  den beiden Feldern des letzten Zugs, und seine Transparenz lässt die Farbe des Felds durchscheinen.
- **Figuren**: ein in das Programm eingebauter Satz (*Cburnett*, der Standard; *Chessnut*; *Celtic*; *Fantasy*;
  *Merida*; ihre Autoren und Lizenzen im Tooltip und in `ATTRIBUTION.md`) oder *Ihr eigener Ordner…*: ein Ordner mit 12
  SVG-Bildern namens `wK.svg`, `wQ.svg`, `wR.svg`, `wB.svg`, `wN.svg`, `wP.svg` und `bK.svg` … `bP.svg` (weißer und
  schwarzer König, Dame, Turm, Läufer, Springer, Bauer). Die Bilder werden wie die eingebauten mit nanosvg gezeichnet:
  einfache Formen, Füllungen, Linien und Verläufe; kein Text, keine Filter, keine eingebetteten Bilder. Fehlt eine
  Datei, ist sie größer als 1 MB oder kein Bild, das sich zeichnen lässt, sagt die Seite, welche und warum; bis dahin
  werden die Standardfiguren gezeichnet, und *Neu einlesen* liest den Ordner, sobald die Dateien in Ordnung sind. Die
  Webseite der Übertragung behält die Standardfiguren.
- **Zugtöne** (standardmäßig aus): *Ein Ton für jeden Zug* spielt ein kurzes Klopfen für jeden Zug der verfolgten
  Partie, in *Live* und auf dem Großbild, und ein schwereres für ein Schlagen; nicht für jede Partie des Mosaiks.
  *Lautstärke*, und *Zug anhören* / *Schlagen anhören*, um sie zu hören. Die Töne erzeugt das Programm selbst (keine
  Tondatei); das Audiogerät wird nur geöffnet, solange sie eingeschaltet sind, und gibt es keines, sagt das Protokoll,
  warum, und das Programm bleibt stumm. In einer Ansicht fürs Studium tritt eine Tabelle der Töne und Orte an ihre
  Stelle (siehe [Töne in Ihren Partien](#töne-in-ihren-partien)).

- **Figurinen in der Notation** (standardmäßig an): Die Züge der Seite Brett, in ihren Zügen und in den Linien ihrer
  Analyse, werden mit den Figuren des oben gewählten Satzes geschrieben (aus Nf3 werden ein Springer und f3); aus, mit Buchstaben.
- **Logos** (standardmäßig aus): *Die Logos der Engines in Live und auf dem Großbild* zeichnet das Logo jeder Engine,
  auf ihrer Karte gewählt (siehe unten), neben ihren Namen in *Live*, auf ihren Karten und auf dem Großbild; aus, nur
  die Namen. Die Webseite der Übertragung zeigt sie in jedem Fall.

Die Befehlspalette bietet diese Wahl auch (*Brettfarben: Braun*, *Figuren: Celtic*, *Zugtöne einschalten*, *Logos der
Engines anzeigen*…). Sie wird in `settings.json` im Profil gespeichert; der Figurenordner wird im portablen Modus
relativ zum Programmordner gespeichert.

**Engine-Logos**: Die Karte einer Engine auf der Seite **Engines** hat *Logo* > *Wählen…*, ein PNG-, JPEG- oder SVG-Bild
von höchstens 2 MB (höchstens 4096 Pixel in jeder Richtung), gezeigt neben dem Namen der Engine in *Live* und auf dem
Großbild, wenn *Logos* eingeschaltet ist (oben), und auf der Webseite der Übertragung. Das Bild wird in den Ordner
`logos` des Profils kopiert, so dass das Original verschoben oder gelöscht und das Profil als Ganzes verschoben werden
kann; *Entfernen* nimmt es weg (und seine Kopie, sofern keine andere Engine sie hat). Das Logo lässt sich ändern,
während die Engine spielt. Solange die Logos aus sind, sagt die Karte es, mit *Logos anzeigen*.

### Anzeige und Eingabe des Bretts
<!-- en: the-boards-display-and-input a1fb9c8e -->

In einer Ansicht fürs Studium hat die *Darstellung* eigene Einstellungen des Bereichs Schach für seine Bretter (das
Brett fürs Studium, die dort gespielten Partien, die Vorführung einer Liste); die Bretter des Bereichs Engines behalten
ihre Koordinaten in den Feldern und ihre Eingabe:

- **Koordinaten**: *Keine*, *In den Feldern* (wie bisher) oder *Um das Brett*, die Buchstaben darunter und die Ziffern
  links davon, das Brett dafür etwas kleiner.
- **Bewertungsbalken**: *Neben dem Brett* (der Standard) oder *Ausgeblendet*. Der Balken links vom Brett zeigt die
  Bewertung der Analyse, sonst die des letzten Zuges, der eine hat; ausgeblendet geht sein Platz an das Brett, und der
  Tab Analyse, die Grafik und die Pfeile bleiben, wie sie sind. Ein Rechtsklick auf den Balken bietet *Bewertungsbalken
  ausblenden*, und Strg+K hat *Bewertungsbalken ausblenden* und *Bewertungsbalken anzeigen*; gleich nach dem Ausblenden
  sagt eine Zeile unter dem Brett bis zum nächsten Zug, wie er zurückkommt. Das Brett des Bereichs Engines behält seinen
  Balken.
- **Züge**: Eine Figur gleitet auf ihr Feld, *Nicht animiert*, *Schnell*, *Normal* (der Standard) oder *Langsam*: die
  gespielten Züge, die mit den Pfeiltasten durchgegangenen, die des Gegners. Eine mit der Maus abgesetzte Figur gleitet
  nicht noch einmal.
- **Eingabe**: *Ein Klick genügt* spielt eine Figur, die einen einzigen legalen Zug hat, mit einem Klick auf sie, und
  zieht eine Figur auf ein Feld, das eine einzige Figur erreichen kann, mit einem Klick auf das Feld. *Immer in eine
  Dame umwandeln* macht einen Bauern, der die letzte Reihe erreicht, zur Dame; wird beim Absetzen Alt gehalten, werden
  die anderen Figuren angeboten. Beide sind anfangs aus.
- **Brett**: drei Bretter mit Maserung neben den flachen Farben, *Helles Holz*, *Nussbaum* und *Marmor*; die Maserung
  zeichnet das Programm selbst, es kommt also kein Bild dazu.
- **Notation**: die Züge in *Die Schrift der Oberfläche*, *Mit Serifen* (eine Serifenschrift des Systems: DejaVu Serif,
  Noto Serif oder Liberation Serif unter Linux, Georgia oder Times unter Windows und macOS; ohne eine solche wird die
  Schrift der Oberfläche verwendet, und die Seite sagt es) oder *Feste Breite*; mit 90, 100, 115 oder 130 % der Größe
  der Oberfläche; und ihre Figuren als *Figurinen* des Satzes, *Die Buchstaben der Oberfläche* oder die Buchstaben
  einer anderen Sprache (Englisch K Q R B N, Deutsch K D T L S, Französisch R D T F C…), um ein in ihr geschriebenes
  Buch zu lesen. Das PGN behält die englischen Buchstaben. *Diagramme*: die kleinen Bretter in der Notation, nach *Die
  markierten*, nach diesen und den Schlüsselmomenten der Auswertung oder *Keine* (siehe [Die Werkzeuge des
  Kommentators](#die-werkzeuge-des-kommentators)).
- **Rechtschreibung**: die Wörterbücher der Sprachen der Kommentare, jedes mit seiner Größe und Lizenz, hier
  heruntergeladen oder entfernt (siehe [Die Werkzeuge des Kommentators](#die-werkzeuge-des-kommentators)).

Jede Wahl ist sofort auf dem kleinen Brett daneben und auf der Seite Brett zu sehen.

### Töne in Ihren Partien
<!-- en: sounds-in-your-games 56ad76a2 -->

In einer Ansicht fürs Studium ersetzt *Darstellung* > *Töne* die Zeile der Zugtöne durch eine Tabelle. *Töne in Ihren
Partien* schaltet sie ein (anfangs aus), mit ihrer *Lautstärke*; dann wird jeder Ton dort angehakt, wo er zu hören ist:

- die Töne: *Ein Zug* (ein Klopfen), *Ein Schlagzug* (schwerer), *Ein Schachgebot* (schärfer), *Knappe Zeit auf der
  Uhr* (zwei Ticks, einmal pro Partie, unter einem Zehntel Ihrer Zeit oder zehn Sekunden; nicht bei fester Zeit pro
  Zug und nicht ohne Uhr) und *Das Ende der Partie* (zwei sanfte, fallende Töne); *Anhören* spielt jeden ab;
- die Orte: *Live, Großbild* (die verfolgte Partie, wie bisher, und die Partie einer Übertragung, die auf dem Brett
  verfolgt wird), *Brett fürs Studium* (die gespielten und die vorwärts durchgegangenen Züge; anfangs aus), *Gegen eine
  Engine*, *Auf Lichess* und *Training*.

Ein Zug spielt den stärksten seiner angehakten Töne: das Ende, ein Schachgebot, ein Schlagzug, ein Zug. *Ein Ton, wenn
die Analyse umschlägt* spielt zwei steigende Töne, wenn sich die Analyse des Bretts fürs Studium um einen Bauern oder
mehr bewegt oder ein Matt findet, damit Sie rechtzeitig aufschauen; nie während einer Partie. Die Töne erzeugt das
Programm selbst; ohne Audiogerät sagt das Protokoll, warum, und das Programm bleibt stumm. Das Mikrofon, dem eine
Lektion zuhört, wird ebenfalls dort gewählt, in der Zeile *Mikrofon* unter der Tabelle: siehe [Eine auf dem Brett
aufgenommene Lektion](#eine-auf-dem-brett-aufgenommene-lektion). Die letzte Zeile der Tabelle sagt stattdessen die Züge
laut an: siehe [Die Züge laut angesagt](#die-züge-laut-angesagt).

### Die Züge laut angesagt
<!-- en: the-moves-said-aloud bad77f5d -->

Die Stimme sagt die Züge an, sodass sich eine Partie verfolgen lässt, ohne auf den Bildschirm zu schauen: auf einem
elektronischen Brett, in einer Blindpartie, vom anderen Ende des Raums. In *Darstellung* > *Töne* wird die Zeile *Die
Züge laut angesagt* unter der Tabelle der Töne dort angehakt, wo die Stimme spricht (anfangs überall nicht angehakt):
*Live, Großbild*, *Brett fürs Studium*, *Gegen eine Engine*, *Auf Lichess* und *Training*. *Töne in Ihren Partien* muss
eingeschaltet sein; die Stimme folgt ihrer *Lautstärke*, und ein angesagter Zug ersetzt seinen Ton. *Anhören* sagt einen
Zug so an, wie Sie ihn hören werden. <kbd>Strg</kbd>+<kbd>K</kbd> *Die Züge laut ansagen* setzt oder entfernt den Haken
der Zeile für den Ort, an dem Sie gerade sind (auf dem Brett während einer Partie gegen eine Engine: *Gegen eine
Engine*), und schaltet die Töne ein, wenn sie aus waren.

Ein Zug wird angesagt, wie Spieler ihn sagen, in der Sprache der Oberfläche: eine Figur, ihr Schlagen, ihr Feld
(„Springer schlägt e5, Schach“), die Linie oder Reihe der Figur, wenn zwei von ihnen dorthin ziehen könnten („Turm eins
a3“); ein Bauer nur mit seinem Feld („e4“), mit seiner Linie, wenn er schlägt („d schlägt e5“); „Kurze Rochade“, „Lange Rochade“; eine Umwandlung, ihr Feld,
dann die Figur („e8, Dame“); en passant („d schlägt e6, en passant“); dann „Schach“ oder „Schachmatt“. Die Buchstaben
der Felder werden mit ihrem Namen gesprochen: „eh fünf“ auf Deutsch, „ee five“ auf Englisch. Nie eine Bewertung, eine
Drohung oder ein Rat: nur, was das Brett zeigt.

Die Karte neben der Tabelle, *Die Stimme für die Züge*:

- *Die Stimme*: *Mann* (Standard) oder *Frau*; <kbd>Strg</kbd>+<kbd>K</kbd> *Die Stimme: Mann*, *Die Stimme: Frau*.
- *Was angesagt wird*: *Der Zug des Gegners* (Standard: Ihren eigenen haben Sie gerade gespielt) oder *Die Züge beider
  Seiten*, Ihr Zug angesagt, während Sie ihn spielen, für Blindpartien.
- *Das Ende* (angehakt): das Ergebnis und sein Grund, wenn eine Partie endet: „Schwarz gibt auf. Weiß gewinnt.“, „Remis
  durch Stellungswiederholung.“
- *Die Uhr* (angehakt): Ihre Uhr, in einer Partie gegen eine Engine oder auf Lichess: „Sie haben noch eine Minute“, wenn
  sie unter eine Minute fällt (in einer Partie, die mit mehr begann), dann „Zehn Sekunden“; jede Ansage einmal, und
  wieder, nachdem ein Inkrement die Uhr über das Doppelte zurückgebracht hat. Sie ersetzen die zwei Ticks von *Knappe
  Zeit auf der Uhr*.
- *Was Sie hören werden*: der Zug, den *Anhören* ansagt, mit den gewählten Worten und der gewählten Stimme.
- Die Sprache: die der Oberfläche. Hat noch niemand, der eine Sprache spricht, ihre Stimme angehört, steht das neben der
  Stimme, *noch nicht nach Gehör geprüft*, bis es jemand getan hat.

Wo die Stimme spricht, jeder Ort nur, wenn sein Kästchen angehakt ist:

- *Gegen eine Engine* (die Partien der Seite Spielen, auch die eines Turniers): der Zug der Engine, sobald er gespielt
  ist, bevor Sie ihn für die Engine auf einem elektronischen Brett ausführen, dessen Karte dann zeigt, was angesagt
  wurde, mit *Noch einmal ansagen*. Mit *Die Züge beider Seiten* auch Ihrer. Das Ende und Ihre Uhr.
- *Auf Lichess*: die Züge Ihres Gegners (mit beiden Seiten auch Ihre), Ihre Uhr und das Ende; sonst nichts, niemals (das
  Fairplay ändert sich nicht).
- *Live, Großbild*: jeder Zug der verfolgten Partie, sobald er kommt, in *Live*, auf dem Großbild und in der Partie
  einer Übertragung, die auf dem Brett verfolgt wird.
- *Brett fürs Studium*: die gespielten Züge und die einzeln vorwärts durchgegangenen. Auf dem Brett sagt eine Folge von
  Zügen (eine gehaltene Pfeiltaste, das Mausrad: ein Zug weniger als eine Drittelsekunde nach dem vorigen) nichts an und
  bricht den gerade gesprochenen Satz ab.
- *Training*: die Züge des Gegners in Aufgaben und Übungen, die der Engine in einer Blindpartie der
  [Brettvisualisierung](#brettvisualisierung); mit beiden Seiten auch Ihre.

Ein Satz wird ganz gehört: Ein neuer wartet, während ein anderer gesprochen wird, auf dessen Ende, nur der neueste,
sodass die Stimme nie mehr als einen Zug hinter dem Brett ist. <kbd>Alt</kbd>+<kbd>S</kbd> auf dem Brett
(<kbd>Strg</kbd>+<kbd>K</kbd> *Den letzten Zug noch einmal ansagen*) sagt den letzten Zug des Bretts sofort noch einmal
an. Wenn die Züge angesagt werden, sagt die Karte der Partie es („Die Züge der Engine laut angesagt, eine
Männerstimme“), mit einem Link zu *Einstellungen* › *Töne*, und der Streifen des Spielers über dem Brett zeigt die
gesprochenen Worte neben dem Zug.

Eine Partie einer der Varianten von Lichess (Crazyhouse, Three-Check…) wird nicht angesagt: Die Züge behalten ihre Töne,
denn eine eingesetzte Figur hat keine Worte. Die Stimmen kommen mit RookStudio: eine Männer- und eine Frauenstimme in
jeder der acht Sprachen der Oberfläche, einmal vom Projekt mit Qwen3-TTS erzeugt, insgesamt einige Megabyte. Nichts wird
heruntergeladen, nichts verlässt den Computer, nichts läuft auf der Grafikkarte. Eine Stimme wird beim ersten Sprechen
im Hintergrund dekodiert; die anderen bleiben, wie sie geliefert wurden. Ohne Audiogerät, ohne Stimme für die Sprache
der Oberfläche oder in einem Build ohne Videodecoder sagt die Karte, warum, und die Züge behalten ihre Töne.

### Das 3D-Brett
<!-- en: the-3d-board cc0dd596 -->

**Einstellungen** > *Darstellung* > *3D-Brett* > *Das Brett der Seite Brett in 3D* zeichnet das Brett der Seite
[Brett](#brett) dreidimensional, wie das Foto eines echten Bretts (standardmäßig aus; alle anderen Bretter bleiben
flach). Die Grafikkarte berechnet es durch Pfadverfolgung (Path Tracing): Das Bild wird einige Sekunden lang feiner,
solange sich nichts bewegt, mit einigen Millisekunden der Karte pro Bild, dann ruht die Karte; während sich das Brett
dreht, steht ein gröberes Bild an seiner Stelle. Das kleine Brett der *Darstellung* wird dann ebenfalls in 3D
gezeichnet, sodass sich die Einstellungen daneben zeigen, während sie sich ändern:

- die Beleuchtung, wie Fotografen ein Stillleben ausleuchten: *Studio*, *Low Key*, *High Key*, *Ausstellungsraum*,
  *Fensterlicht*, *Goldene Stunde* oder *Turniersaal*;
- *Belichtung*: heller oder dunkler, als die Beleuchtung es macht, in Blendenstufen, jede verdoppelt oder halbiert
  das Licht;
- *Qualität*: die Samples, aus denen das Bild besteht, bevor es ruht, standardmäßig 512; weniger schonen die Grafik
  eines Prozessors während Turnieren;
- *Lack*, von gewachstem, mattem Holz bis zu einer Schicht, in der sich die Lichter zeigen, und *Glanz*, von
  seidenmatt bis zum Spiegel;
- *Standard* stellt Belichtung, Qualität, Lack und Glanz wieder her, wie sie anfangs waren; die Beleuchtung bleibt.

Was das flache Brett zeigt, ist darauf: der Bewertungsbalken, der letzte Zug, die aufgenommene Figur und wohin sie
ziehen kann, ein König im Schach, die Pfeile der Analyse, die schwach durch die Figuren hindurch zu sehen sind, die
Antwort, die die Engine des Zuges erwartete, gestrichelt, das Urteil über den Zug als Plakette über seinem Feld und der
Rahmen einer Variante, die statt der Partie gezeigt wird. Ein Linksklick wählt ein Feld wie auf dem flachen Brett, auf
einer Figur oder auf dem Brett dahinter, und eine Figur lässt sich ziehen, ihr Abbild folgt dem Zeiger (siehe
[Brett](#brett)). Halten Sie die rechte Maustaste gedrückt und bewegen die Maus, kreist die Kamera um das Brett (ein
Rechtsklick ohne Bewegung legt die aufgenommene Figur weiterhin ab), das Mausrad geht näher heran, und ein Klick mit dem
Mausrad holt die Ansicht zurück; das Brett zu drehen (F) lässt die Kamera eine halbe Runde machen.

Das 3D-Brett braucht OpenGL 3.3. Wo das Fenster ohne es gezeichnet wird (der Software-Renderer aus
[Wie das Fenster gezeichnet wird](#wie-das-fenster-gezeichnet-wird), manche virtuellen Maschinen und Remotedesktops),
bleiben die Bretter flach, und die *Darstellung* sagt, warum. Die Figuren sind clarkerubbers Staunton-Pieces, unter
der MIT-Lizenz; die *Darstellung* verlinkt sie.

## Tastenkürzel
<!-- en: keyboard-shortcuts 5d80bbb4 -->

Dies sind die ursprünglichen Tasten; in einer Ansicht fürs Studium ändert *Einstellungen* > *Tasten* sie (siehe [Ihre
Tasten und die Einstellungen zurück auf Standard](#ihre-tasten-und-die-einstellungen-zurück-auf-standard)).

| Tasten | Wo | Was sie tun |
|---|---|---|
| <kbd>Strg</kbd>+<kbd>K</kbd> | Überall | Die Befehlspalette |
| <kbd>Strg</kbd>+<kbd>1</kbd>, <kbd>Strg</kbd>+<kbd>2</kbd>, <kbd>Strg</kbd>+<kbd>3</kbd> | Überall | Die erste, die zweite, die dritte Ansicht zeigen |
| <kbd>Strg</kbd>+<kbd>B</kbd> | Überall | Die Navigationsleiste zuklappen; noch einmal: aufklappen |
| <kbd>F1</kbd> | Überall | Diese Anleitung, beim Abschnitt zu dem, was unter der Maus liegt; noch einmal: schließt sie |
| <kbd>F11</kbd> | Überall | Vollbild und zurück (das eigene Fenster eines abgetrennten Bretts, wenn es die Tastatur hat) |
| <kbd>Strg</kbd>+Mausrad, <kbd>Strg</kbd>+<kbd>+</kbd>, <kbd>Strg</kbd>+<kbd>-</kbd> | Überall | Größe der Oberfläche; <kbd>Strg</kbd>+<kbd>0</kbd>: zurück auf 100 % |
| <kbd>Enter</kbd>, <kbd>Esc</kbd> | Ein Zahlenfeld | Den Wert ausrechnen; dem Feld seinen Wert zurückgeben |
| <kbd>Alt</kbd>+<kbd>←</kbd>, <kbd>Alt</kbd>+<kbd>→</kbd> | Der Anleitungsbereich | Zurück, vorwärts |
| <kbd>Strg</kbd>+<kbd>F</kbd> | Der Anleitungsbereich | Die Anleitung durchsuchen |
| <kbd>Esc</kbd> | Der Anleitungsbereich | Ihn schließen |
| <kbd>↑</kbd> <kbd>↓</kbd>, <kbd>Bild↑</kbd> <kbd>Bild↓</kbd> | Die Befehlspalette | Wählen |
| <kbd>Enter</kbd>, <kbd>Esc</kbd> | Die Befehlspalette | Ausführen, schließen |
| <kbd>←</kbd> <kbd>→</kbd> <kbd>Pos1</kbd> <kbd>Ende</kbd> | Ein Brett, das eine Partie zeigt | Vorheriger Zug, nächster Zug, Anfang, letzter Zug |
| <kbd>F</kbd> | Ein Brett | Es umdrehen |
| <kbd>A</kbd> | Ein Brett | Die Stellung auf der Seite Brett öffnen und analysieren; auf der Seite Brett: die Analyse starten oder beenden |
| <kbd>Ende</kbd> | Die Partie im Fokus in *Live* | Zurück zum aktuellen Zug |
| <kbd>Strg</kbd>+<kbd>V</kbd> | Die Seite Brett | Eine FEN, eine EPD-Zeile, ein PGN oder eine Zugliste einfügen |
| <kbd>G</kbd> | Die Seite Brett | Die Partie analysieren, Durchgang um Durchgang; noch einmal: anhalten |
| <kbd>X</kbd> | Die Seite Brett | Die Drohung zeigen oder ausblenden |
| <kbd>Alt</kbd>+<kbd>P</kbd> | Das Brett fürs Studium | Die erste Engine auf der gezeigten Stellung festhalten; noch einmal: Sie folgt dem Brett (in einer Arena auf Lichess: die Pause der Arena) |
| <kbd>Alt</kbd>+<kbd>E</kbd> | Das Brett fürs Studium | Alle legalen Züge von der ersten Engine bewertet; noch einmal: die Tabelle geschlossen |
| <kbd>Alt</kbd>+<kbd>S</kbd> | Das Brett fürs Studium | Den letzten Zug noch einmal ansagen (siehe [Die Züge laut angesagt](#die-züge-laut-angesagt)) |
| <kbd>N</kbd>, <kbd>Umschalt</kbd>+<kbd>N</kbd> | Die Seite Brett | Der nächste, der vorherige von der Analyse markierte Zug |
| <kbd>↓</kbd>, <kbd>↑</kbd> | Das Brett fürs Studium | In die Variante des nächsten Zugs (noch einmal: in die nächste), wieder aus ihr heraus |
| <kbd>Strg</kbd>+<kbd>G</kbd> | Das Brett fürs Studium | Zu einem Zug nach seiner Nummer gehen |
| <kbd>Strg</kbd>+<kbd>F</kbd> | Das Brett fürs Studium | Einen Zug oder ein Wort der Kommentare suchen; <kbd>Enter</kbd>, <kbd>Umschalt</kbd>+<kbd>Enter</kbd>: der nächste, der vorige |
| <kbd>=</kbd> <kbd>+</kbd> <kbd>-</kbd> <kbd>~</kbd> | Das Brett fürs Studium | Das Symbol der Stellung nach dem Zug: `=`, `+=`, `+/-`, `+-` und die von Schwarz, `~` unklar |
| <kbd>Strg</kbd>+<kbd>L</kbd> | Ein Kommentar, der gerade geschrieben wird | Ein Link: eine zu zitierende Partie, eine Webseite oder ein Bild; <kbd>←</kbd> <kbd>→</kbd> von einem zum anderen |
| <kbd>Alt</kbd>+<kbd>L</kbd> | Ein Kommentar, der gerade geschrieben wird | Die nächste Sprache des Kommentars; auf der letzten: Englisch, sonst die Liste der Sprachen |
| <kbd>↑</kbd> <kbd>↓</kbd>, <kbd>Enter</kbd>, <kbd>Esc</kbd> | Die Liste der Sprachen eines Kommentars | Eine Sprache wählen; sie hinzufügen (oder den getippten Code); zurück zum Kommentar |
| <kbd>Esc</kbd> | Die Seite Brett | Die Partie zurückholen, nachdem eine Linie gezeigt wurde; die aufgenommene Figur wieder ablegen; eine aus einem Mosaik verfolgte Partie: zurück zum Mosaik |
| <kbd>Strg</kbd>+<kbd>O</kbd>, <kbd>Strg</kbd>+<kbd>N</kbd> | Eine Ansicht fürs Studium | Eine PGN-Datei auf der Seite Brett öffnen; dort eine neue Partie (auf der Seite Datenbanken, eine Datenbank gewählt: ein neuer Text von ihr) |
| <kbd>Strg</kbd>+<kbd>Tab</kbd>, <kbd>Strg</kbd>+<kbd>Umschalt</kbd>+<kbd>Tab</kbd> | Eine Ansicht fürs Studium | Die letzten Partien; Loslassen von Strg öffnet die gewählte |
| <kbd>Enter</kbd> | Die Startseite | Die Partie auf dem Brett fortsetzen; wenn ein eigenes Turnier wartet: seine Karte auf der Seite Spielen |
| Ein Buchstabe eines Zugs | Das Brett fürs Studium | Den Zug tippen: Die legalen Züge, die so beginnen, werden angeboten, in den Buchstaben der Sprache der Oberfläche oder in englischen; <kbd>↑</kbd> <kbd>↓</kbd> wählen, Enter spielt ihn |
| <kbd>@</kbd>, der Buchstabe einer Figur, dann <kbd>@</kbd> | Eine Crazyhouse-Partie auf dem Brett | Ein Einsetzen tippen: `@d6` ein Bauer, `N@d4` ein Springer, auch in den Buchstaben der Oberfläche (S@d4) |
| Eine Ziffer | Das Brett fürs Studium | Das Zugfeld, für eine Uhrzeit nach dem Zug (`1:12`, `+3:40`) oder das Ergebnis (`1-0`, `0-1`, `1/2`) |
| <kbd>Tab</kbd> | Das Zugfeld, *Hier kein legaler Zug* | Den Zug wie geschrieben behalten, am Ende einer Linie: Er wartet in Orange, um repariert zu werden |
| <kbd>Enter</kbd>, <kbd>1</kbd> … <kbd>4</kbd>, <kbd>Esc</kbd>, <kbd>Strg</kbd>+<kbd>Z</kbd> | Der Reparaturbereich der wartenden Züge | Den gewählten Zug übernehmen; einen wählen; sie warten lassen; die Reparatur zurücknehmen |
| <kbd>Enter</kbd>, <kbd>Umschalt</kbd>+<kbd>Enter</kbd> | Das Brett fürs Studium | Ein Kommentar nach dem Zug, davor |
| <kbd>!</kbd> <kbd>?</kbd> | Das Brett fürs Studium | Das Symbol des Zugs; zwei Zeichen hintereinander: `!!`, `??`, `!?`, `?!` |
| <kbd>Entf</kbd> | Das Brett fürs Studium | Die Züge ab dem gezeigten löschen |
| <kbd>Alt</kbd>+<kbd>↑</kbd> | Das Brett fürs Studium | Die Variante nach oben verschieben, zuletzt zur Hauptvariante |
| <kbd>Alt</kbd>+<kbd>V</kbd>, <kbd>Alt</kbd>+<kbd>Umschalt</kbd>+<kbd>V</kbd> | Das Brett fürs Studium | Die Variante, in der Sie sind, zu- oder aufklappen; jede Variante außer der Linie, auf der Sie sind, zuklappen |
| <kbd>Strg</kbd>+<kbd>D</kbd> | Das Brett fürs Studium | Ein Diagramm nach dem gezeigten Zug markieren; noch einmal: es entfernen |
| <kbd>Alt</kbd>+<kbd>0</kbd> | Das Brett fürs Studium | Ein Nullzug: Die Seite am Zug setzt aus |
| <kbd>Strg</kbd>+<kbd>Z</kbd>, <kbd>Strg</kbd>+<kbd>Y</kbd> | Das Brett fürs Studium | Rückgängig, wiederherstellen |
| <kbd>Strg</kbd>+<kbd>S</kbd>, <kbd>Strg</kbd>+<kbd>Umschalt</kbd>+<kbd>S</kbd> | Das Brett fürs Studium | Die Partie speichern; eine Kopie anderswo speichern |
| <kbd>Strg</kbd>+<kbd>←</kbd>, <kbd>Strg</kbd>+<kbd>→</kbd> | Das Brett fürs Studium | Die vorige, die nächste Partie der Liste, aus der sie kam |
| <kbd>Strg</kbd>+<kbd>Enter</kbd>, <kbd>Strg</kbd>+<kbd>←</kbd>, <kbd>Strg</kbd>+<kbd>→</kbd> | Die Partie einer Veranstaltung auf dem Brett fürs Studium | Sie speichern und die nächste zum Eintippen öffnen; die Partie davor, danach, in der Reihenfolge von Runde und Brett |
| <kbd>Strg</kbd>+<kbd>Umschalt</kbd>+<kbd>C</kbd> | Das Brett fürs Studium | Das Diagramm der Stellung als Bild in die Zwischenablage |
| <kbd>Alt</kbd>+<kbd>H</kbd> | Das Brett fürs Studium | Die Kopfdaten der Partie aufklappen (während einer Übung oder einer Partie gegen eine Engine: der nächste Hinweis) |
| <kbd>Alt</kbd>+<kbd>1</kbd> … <kbd>Alt</kbd>+<kbd>6</kbd> | Das Brett fürs Studium | Die Tabs Notation, Analyse, Baum, Referenzen, Fragen und Endspiele |
| <kbd>Alt</kbd>+<kbd>C</kbd> | Das Brett fürs Studium | Der Assistent kommentiert den Zug |
| <kbd>Alt</kbd>+<kbd>C</kbd> | Während eine Lektion aufgenommen wird | Ein neues Kapitel; <kbd>Enter</kbd> behält seinen Titel, <kbd>Esc</kbd> seinen Standardnamen |
| <kbd>Alt</kbd>+<kbd>O</kbd>, dann <kbd>1</kbd> … <kbd>8</kbd> | Das Brett fürs Studium | Die Leiste der Einblendungen; jede Einblendung an oder aus |
| <kbd>Alt</kbd>+<kbd>L</kbd> | Das Brett fürs Studium | Partien wie diese, anstelle der Tabs; noch einmal oder Esc: die Tabs |
| <kbd>Leertaste</kbd> | Das Brett fürs Studium | Die Partie automatisch nachspielen; noch einmal: anhalten (ein Video oder eine Lektion neben der Partie: abspielen oder pausieren) |
| <kbd>Leertaste</kbd>, <kbd>Umschalt</kbd>+<kbd>←</kbd>, <kbd>Umschalt</kbd>+<kbd>→</kbd> | Ein Video oder eine Lektion neben der Partie | Abspielen oder pausieren; zehn Sekunden zurück, vor |
| <kbd>→</kbd> | Ein mit den Zügen synchronisiertes Video | Zum nächsten Zug gehen und ihn bei der Zeit des Videos markieren |
| <kbd>Enter</kbd>, <kbd>Esc</kbd> | Die Karte eines anzuhängenden Videos | Es anhängen; abbrechen oder das Kopieren abbrechen |
| <kbd>Strg</kbd>+<kbd>R</kbd> | Das Brett fürs Studium | Eine Lektion aufnehmen oder die der Partie fortsetzen; noch einmal: beenden |
| <kbd>Alt</kbd>+<kbd>←</kbd>, <kbd>Alt</kbd>+<kbd>→</kbd> | Eine abgespielte Lektion | Das vorige Kapitel, das nächste |
| <kbd>Enter</kbd>, <kbd>Esc</kbd> | Die Karte einer Lektion | Die Toneinstellungen öffnen, die unterbrochene Aufnahme behalten, die Lektion entfernen; schließen, später, abbrechen |
| <kbd>Esc</kbd> | Ein vergrößertes Bild eines Kommentars | Zurück zu den Zügen |
| <kbd>↑</kbd> <kbd>↓</kbd>, <kbd>Enter</kbd>, <kbd>Esc</kbd> | Das Blatt *Eine Partie zusammenführen…* | Eine Partie wählen; zusammenführen; zurück zu den Zügen (während Partien zusammengeführt werden: abbrechen) |
| <kbd>←</kbd> <kbd>→</kbd>, <kbd>F3</kbd>, <kbd>Umschalt</kbd>+<kbd>F3</kbd>, <kbd>Esc</kbd> | Zwei verglichene Partien | Durch die gewählte Spalte; der nächste Unterschied, der vorige; A zurück, dann das Ende des Vergleichs |
| <kbd>Enter</kbd>, <kbd>Esc</kbd> | Das Blatt *Mit früheren Partien annotieren…* | Alles schreiben; zurück zu den Zügen (während die Partien gelesen werden: abbrechen) |
| <kbd>Leertaste</kbd>, <kbd>→</kbd>, <kbd>Esc</kbd> | Die Vorführung einer Liste | Pause, die nächste Partie, Ende der Vorführung |
| <kbd>Alt</kbd>+<kbd>Enter</kbd> | Die Befehlspalette | Eine eigene Taste für den gewählten Befehl |
| <kbd>Alt</kbd>+<kbd>Q</kbd> | Das Brett fürs Studium | Warum nicht? Der probierte Zug gegen den der Partie oder der Zug der Partie gegen den besten der Auswertung |
| <kbd>Leertaste</kbd>, <kbd>Enter</kbd>, <kbd>Alt</kbd>+<kbd>Q</kbd>, <kbd>Esc</kbd> | Der geführte Rundgang | „Ich weiß es nicht“, der nächste Moment, warum nicht ein anderer Zug, anhalten |
| <kbd>Alt</kbd>+<kbd>F</kbd>, <kbd>Alt</kbd>+<kbd>A</kbd>, <kbd>Alt</kbd>+<kbd>X</kbd>, <kbd>Alt</kbd>+<kbd>G</kbd>, <kbd>Alt</kbd>+<kbd>N</kbd>, <kbd>Alt</kbd>+<kbd>Umschalt</kbd>+<kbd>N</kbd> | Das Brett fürs Studium | Was F, A, X, G, N und Umschalt+N auf dem Brett für die Engine-Analyse tun (auf diesem Brett tippen die Buchstaben Züge) |
| <kbd>↑</kbd> <kbd>↓</kbd>, <kbd>Enter</kbd>, <kbd>*</kbd> | Der Tab Baum | Einen Zug wählen, ihn spielen, ihn im aktiven Repertoire markieren |
| <kbd>Alt</kbd>+<kbd>R</kbd> | Das Brett fürs Studium | Die Partie in ein Repertoire übernehmen, in einem Bereich über den Tabs |
| <kbd>-</kbd> <kbd>+</kbd>, <kbd>Enter</kbd>, <kbd>Strg</kbd>+<kbd>Z</kbd>, <kbd>Esc</kbd> | Der Bereich *Ins Repertoire* | Ein Zug weniger oder mehr; hinzufügen; zurücknehmen; den Bereich schließen |
| <kbd>Enter</kbd>, <kbd>Esc</kbd>, Pfeiltasten | Das Formular *Neues Repertoire…* | Erstellen oder das gewählte Startrepertoire übernehmen; zurück zur Seite; ein Startrepertoire wählen |
| <kbd>Strg</kbd>+<kbd>Bild↓</kbd>, <kbd>Strg</kbd>+<kbd>Bild↑</kbd> | Ein Repertoire auf der Seite Eröffnungen | Der nächste Tab, der vorige |
| <kbd>↑</kbd> <kbd>↓</kbd>, <kbd>←</kbd> <kbd>→</kbd>, <kbd>Enter</kbd>, <kbd>I</kbd> | Der Baum eines Repertoires | Eine Zeile wählen, ihren Zweig zu- oder aufklappen, sie auf der Seite Brett zeigen, Ihren Zug als wichtig markieren |
| <kbd>Strg</kbd>+<kbd>Z</kbd> | Die Seite Eröffnungen | Die letzte Markierung eines wichtigen Zugs zurücknehmen, sonst das gerade erstellte Repertoire |
| <kbd>Tab</kbd>, dann <kbd>↑</kbd> <kbd>↓</kbd>, <kbd>←</kbd> <kbd>→</kbd>, <kbd>Enter</kbd>, <kbd>Esc</kbd> | *Von hier trainieren* | Die Tasten an den Bereich: die Art, wie oft, starten; die Tasten zurück an den Baum |
| <kbd>Enter</kbd> | Der Tab *Training* eines Repertoires | Das Training des gezeigten Repertoires starten |
| <kbd>↑</kbd> <kbd>↓</kbd>, <kbd>→</kbd> <kbd>←</kbd>, <kbd>Enter</kbd> | Der Eröffnungskatalog | Eine Familie oder eine Variante wählen; die Familie öffnen, zurück zu den Familien; die Variante auf der Seite Brett zeigen |
| <kbd>Strg</kbd>+<kbd>F</kbd>, <kbd>Strg</kbd>+<kbd>Z</kbd> | Der Eröffnungskatalog | Einen Namen oder Züge suchen; die zum Repertoire hinzugefügten Züge wieder herausnehmen |
| <kbd>Alt</kbd>+<kbd>H</kbd>, <kbd>Leertaste</kbd>, <kbd>Esc</kbd> | Eine Trainingssitzung | Der nächste Hinweis, „Ich weiß es nicht“, anhalten |
| <kbd>Enter</kbd>, <kbd>Strg</kbd>+<kbd>Z</kbd> | Eine Trainingssitzung | Die nächste Stellung oder noch einmal nach einer falschen Antwort; einen zum Repertoire hinzugefügten Zug zurücknehmen |
| <kbd>Enter</kbd> | Die Seite Training | Alles wiederholen; oder die Aufgaben starten, sobald eine ihrer Auswahlen angeklickt wurde |
| <kbd>Enter</kbd> | Die Kurse der Seite Training | Den letzten laufenden Kurs fortsetzen |
| <kbd>Alt</kbd>+<kbd>H</kbd>, <kbd>Esc</kbd> | Die Frage eines Kurses | Der nächste Hinweis (zuerst der des Autors), anhalten |
| <kbd>←</kbd> <kbd>→</kbd>, <kbd>Ende</kbd> | Die Frage eines Kurses | Durch die vor ihr gelesenen Züge; zurück zur Frage |
| <kbd>Enter</kbd>, <kbd>←</kbd> <kbd>→</kbd> | Die Antwort eines Kurses | Die nächste Frage; durch die gezeigte Variante des Kommentators oder die Partie |
| <kbd>Enter</kbd>, <kbd>Esc</kbd>, <kbd>Entf</kbd> | Eine Frage, die in der Notation geschrieben wird | Sie behalten; den Zug lassen, wie er war; die Frage entfernen (solange kein Feld bearbeitet wird) |
| <kbd>Alt</kbd>+<kbd>H</kbd>, <kbd>Leertaste</kbd>, <kbd>Esc</kbd> | Eine Serie von Aufgaben | Der nächste Hinweis, „Ich weiß es nicht“, anhalten |
| <kbd>Enter</kbd>, <kbd>→</kbd> | Eine Serie von Aufgaben | Die nächste Aufgabe oder noch einmal nach einer falschen Antwort; die Lösung Zug für Zug |
| <kbd>Enter</kbd>, <kbd>Rücktaste</kbd>, <kbd>Strg</kbd>+<kbd>Enter</kbd> | Berechnung, die Kandidaten | Den getippten Zug hinzufügen; den letzten entfernen; die Kandidaten stehen fest |
| <kbd>Tab</kbd>, <kbd>Umschalt</kbd>+<kbd>Tab</kbd>, <kbd>↑</kbd> <kbd>↓</kbd> | Berechnung, die Varianten | Die nächste Variante, die vorige; das Urteil am Ende der Variante |
| <kbd>Umschalt</kbd> gehalten, <kbd>Strg</kbd>+<kbd>Enter</kbd> | Berechnung, die Varianten | Die Stellung am Ende der Variante im Fokus (kurz getippt: 2 Sekunden); prüfen |
| <kbd>Alt</kbd>+<kbd>H</kbd>, <kbd>Esc</kbd> | Berechnung | Der Moment, dann die Idee; anhalten (während die Engine prüft: zurück zu den Varianten) |
| <kbd>Enter</kbd>, <kbd>←</kbd> <kbd>→</kbd>, <kbd>Pos1</kbd> | Berechnung, das Urteil | Eine andere Übung; durch die gezeigte Variante; zurück zur Übung |
| <kbd>Enter</kbd> | Der Teil Sammlungen | Die gewählte Sammlung öffnen |
| <kbd>Enter</kbd>, <kbd>Esc</kbd> | Die Seite einer Sammlung | Ihre Übungen lösen (nur die verfehlten, wenn gewählt); zurück zu den Sammlungen |
| <kbd>Enter</kbd>, <kbd>Esc</kbd> | Der Bereich *Übungen entnehmen…* | Die Suche im Hintergrund starten; den Bereich schließen |
| <kbd>Alt</kbd>+<kbd>H</kbd>, <kbd>Leertaste</kbd>, <kbd>Esc</kbd> | Eine Übung aus Ihren Fehlern | Der nächste Hinweis, „Ich weiß es nicht“, anhalten |
| <kbd>Enter</kbd> | Eine Übung aus Ihren Fehlern | Die nächste Übung oder noch einmal nach einer falschen Antwort |
| <kbd>Enter</kbd>, <kbd>Esc</kbd> | Züge erraten | Die Partie geht nach einer Bewertung sofort weiter; anhalten |
| <kbd>Alt</kbd>+<kbd>H</kbd>, <kbd>P</kbd> | Züge erraten | Der nächste Hinweis; eine Pause zum Analysieren, noch einmal (oder Esc): zurück zur Frage |
| <kbd>Enter</kbd>, <kbd>Leertaste</kbd> | Züge erraten, ein Tipp mit 0 oder 1 Punkt | Ein zweiter Versuch; den Zug der Partie zeigen |
| <kbd>Umschalt</kbd>+<kbd>Alt</kbd>+<kbd>G</kbd> | Das Brett, das eine Live-Partie verfolgt | Den nächsten Zug der Partie erraten, ein oder aus |
| <kbd>↑</kbd> <kbd>↓</kbd>, <kbd>Enter</kbd> | Die Endspiele der Seite Training | Ein Endspiel wählen, sobald eines angeklickt wurde; es spielen |
| <kbd>Strg</kbd>+<kbd>Z</kbd>, <kbd>Alt</kbd>+<kbd>H</kbd>, <kbd>Esc</kbd> | Ein Endspiel gegen die Tablebases | Einen Zug zurücknehmen, der nächste Hinweis (auf der letzten Stufe der richtige Zug), anhalten |
| <kbd>Enter</kbd> | Ein Endspiel gegen die Tablebases | Nach einem Fehler: ihn zurücknehmen; am Ende: noch einmal oder das nächste |
| <kbd>Enter</kbd>, <kbd>Esc</kbd> | Brettvisualisierung | Starten, weitermachen; anhalten |
| <kbd>Enter</kbd> | Die Seite Spielen | Eine Partie gegen die gewählte Engine spielen; Maia-3 oder Fairy-Stockfish herunterladen, wenn die Seite sie anbietet |
| <kbd>←</kbd> <kbd>→</kbd> | Die Seite Spielen, wie ein Mensch | Die Wertung von Maia-3, in Schritten von 50 |
| <kbd>←</kbd> <kbd>→</kbd>, <kbd>Enter</kbd>, <kbd>Esc</kbd> | Der Verlauf Ihrer Wertung gegen Engines | Eine gewertete Partie im Diagramm wählen; sie auf dem Brett öffnen; zurück zur Seite Spielen |
| <kbd>Strg</kbd>+<kbd>Z</kbd>, <kbd>Alt</kbd>+<kbd>H</kbd> | Eine Partie gegen eine Engine | Ihren letzten Zug zurücknehmen; der nächste Hinweis |
| <kbd>P</kbd> | Eine Partie gegen eine Engine | Sie pausieren, beide Uhren angehalten; noch einmal: sie fortsetzen (auch eine pausiert aufbewahrte Partie) |
| <kbd>Alt</kbd>+<kbd>M</kbd> | Eine Partie gegen eine Engine | Die Engine sofort ziehen lassen, während sie sucht |
| <kbd>Enter</kbd> | Eine Partie gegen eine Engine | *Aufgeben…* bestätigen; eine beim Schließen von RookStudio aufbewahrte Partie fortsetzen; nach ihrem Ende sie auswerten (mit einem Ziel: die Stellung noch einmal spielen; eine Turnierpartie: die nächste Partie) |
| <kbd>↓</kbd> <kbd>↑</kbd>, <kbd>Enter</kbd> | Das Ende einer Partie mit überlassenen Taktiken | Eine überlassene Taktik wählen; ihre Stellung auf dem Brett öffnen |
| <kbd>Esc</kbd>, <kbd>Enter</kbd> | Ein von der Warnung zurückgehaltener Zug | Noch einmal überlegen; trotzdem spielen |
| <kbd>Esc</kbd> | Eine mit einem Ziel gespielte Stellung | Das Ziel aufgeben |
| <kbd>Enter</kbd> | Die Seite Spielen, ein eigenes Turnier | Das vorgeschlagene Turnier beginnen; Ihre nächste Partie spielen (zurück zu ihr oder sie fortsetzen) |
| <kbd>Enter</kbd>, <kbd>Esc</kbd> | Ein eigenes Turnier aufgeben | Aufgeben; weiterspielen |
| <kbd>Enter</kbd>, <kbd>Esc</kbd> | Die Seite Spielen, auf Lichess | Die empfangene Herausforderung annehmen, sonst eine Partie suchen; das Partiegesuch oder die Herausforderung zurückziehen |
| <kbd>Enter</kbd>, <kbd>Esc</kbd> | Eine Partie auf Lichess | Den wartenden Fernschachzug senden, *Aufgeben…* bestätigen; den wartenden oder vorausgezogenen Zug zurücknehmen |
| <kbd>Enter</kbd> | Die Seite Spielen, die Turniere von Lichess | Der gezeigten Arena oder dem gezeigten Turnier nach Schweizer System beitreten (beim ersten Mal: auf Lichess erlauben) |
| <kbd>Alt</kbd>+<kbd>P</kbd> | Überall, in einer Arena auf Lichess | In der Arena pausieren, die Hilfsmittel zurück; noch einmal: zurück in die Arena |
| Ein Buchstabe, dann eine Ziffer | Die Koordinaten, *Wo steht…?* | Ein Feld benennen |
| <kbd>Umschalt</kbd> gehalten, <kbd>F2</kbd> | Blind | Die Figuren 2 Sekunden lang gezeigt, dreimal pro Partie; *Wo steht…?* |
| <kbd>N</kbd>, <kbd>n</kbd>, <kbd>-</kbd> | Eine Variante im Kopf nachspielen | Die Figur, wie FEN sie schreibt (ein weißer Springer, ein schwarzer), oder keine |
| <kbd>↑</kbd> <kbd>↓</kbd>, <kbd>Enter</kbd> | Eine Partieliste | Durch die Liste gehen, die Partie öffnen |
| <kbd>Alt</kbd>+<kbd>1</kbd> … <kbd>Alt</kbd>+<kbd>7</kbd> | Die Liste einer Datenbank | Die Tabs Partien, Turniere, Spieler, Kommentatoren, Quellen, Mannschaften und Themen |
| <kbd>Strg</kbd>+<kbd>T</kbd> | Eine Partieliste | Die gewählten Partien, sonst die unter dem Cursor, in ein Thema von Ihnen einordnen |
| <kbd>Strg</kbd>+<kbd>T</kbd> | Das Brett fürs Studium | Die gezeigte Partie, eine Partie Ihrer Datenbanken, in ein Thema von Ihnen einordnen |
| <kbd>↑</kbd> <kbd>↓</kbd>, <kbd>Enter</kbd>, <kbd>Esc</kbd> | Das Feld von <kbd>Strg</kbd>+<kbd>T</kbd> | Ein Thema wählen; die Partien darin einordnen (in einem neuen Thema, wenn der getippte Name neu ist); verlassen |
| <kbd>↑</kbd> <kbd>↓</kbd>, <kbd>Enter</kbd>, <kbd>Strg</kbd>+<kbd>F</kbd> | Der Tab Themen | Ein Thema wählen; seine Partien in der Liste öffnen; mit ihm suchen |
| <kbd>N</kbd>, <kbd>F2</kbd>, <kbd>Entf</kbd>, <kbd>Strg</kbd>+<kbd>Z</kbd> | Der Tab Themen, Ihre Themen | Ein neues Thema; das gewählte umbenennen; es entfernen (vorher gezeigt: <kbd>Enter</kbd> entfernt, <kbd>Esc</kbd> behält); es zurückholen |
| <kbd>↑</kbd> <kbd>↓</kbd>, <kbd>Enter</kbd>, <kbd>E</kbd>, <kbd>Alt</kbd>+<kbd>↑</kbd> <kbd>Alt</kbd>+<kbd>↓</kbd>, <kbd>Esc</kbd> | Die Texte einer Datenbank, auf ihrer Karte | Einen Text wählen; ihn lesen; ihn bearbeiten; ihn in der Liste verschieben; keinen wählen |
| <kbd>Strg</kbd>+<kbd>Z</kbd> | Die Karte einer Datenbank | Den eben gelöschten Text zurückholen |
| <kbd>Strg</kbd>+<kbd>F</kbd>, <kbd>Enter</kbd>, <kbd>Umschalt</kbd>+<kbd>Enter</kbd>, <kbd>E</kbd>, <kbd>Esc</kbd> | Ein gelesener Text | Wörter darin suchen; der nächste Treffer, der vorige; ihn bearbeiten; die Suche schließen, dann den Text |
| <kbd>Strg</kbd>+<kbd>D</kbd>, <kbd>Strg</kbd>+<kbd>L</kbd> | Ein Text beim Schreiben | Die Stellung des Bretts als Diagramm; ein Link zur in der Liste gewählten Partie, sonst zu der des Bretts |
| <kbd>Strg</kbd>+<kbd>S</kbd>, <kbd>Strg</kbd>+<kbd>Z</kbd>, <kbd>Esc</kbd> | Ein Text beim Schreiben | Ihn speichern; rückgängig machen; verlassen (mit Änderungen: erst nachgefragt, <kbd>Enter</kbd> speichert und verlässt, <kbd>Esc</kbd> schreibt weiter) |
| <kbd>Strg</kbd>+<kbd>F</kbd> | Die Seite Datenbanken | Der Suchbereich |
| <kbd>Esc</kbd> | Die Seite Datenbanken | Den Suchbereich schließen, dann die Liste |
| <kbd>Enter</kbd>, <kbd>Esc</kbd>, <kbd>Tab</kbd> | Das Blatt der Partien einer Veranstaltung | Die Partien erstellen (<kbd>Strg</kbd>+<kbd>Z</kbd> nimmt sie zurück, solange keine Züge hat); das Blatt verlassen; den Namen eines Spielers ergänzen |
| <kbd>Strg</kbd>+<kbd>Bild↓</kbd>, <kbd>Strg</kbd>+<kbd>Bild↑</kbd> | Das Dossier eines Spielers | Der nächste Tab, der vorige |
| <kbd>Alt</kbd>+<kbd>1</kbd> … <kbd>Alt</kbd>+<kbd>6</kbd> | Das Dossier eines Spielers | Seine Tabs: Übersicht, Eröffnungen, Wertung und Strukturen, Spielstil, Zugqualität, Lichess |
| <kbd>Esc</kbd> | Eine von einem Dossier gezeigte Partieliste | Zurück zum Dossier |
| <kbd>↑</kbd> <kbd>↓</kbd>, <kbd>D</kbd>, <kbd>Enter</kbd> | Zugqualität (eine Kreuztabelle, ein Bericht, ein Dossier) | Die Zeile eines Spielers wählen; sein Dossier; die angebotene Analyse starten |
| <kbd>↑</kbd> <kbd>↓</kbd>, <kbd>Enter</kbd>, <kbd>Strg</kbd>+<kbd>Z</kbd> | Das Dossier eines Spielers | Unter Namensvettern wählen, die Wahl behalten; sie rückgängig machen |
| <kbd>Esc</kbd> | Das Dossier eines Spielers | Zurück zur Seite, von der aus es geöffnet wurde |
| <kbd>↑</kbd> <kbd>↓</kbd>, <kbd>Enter</kbd> | Die Turniere einer Datenbank | Ein Turnier wählen, seine Kreuztabelle öffnen |
| <kbd>M</kbd> | Die Turniere einer Datenbank | Die Spielorte, auf einer Karte anstelle der Liste; noch einmal: die Liste |
| <kbd>Esc</kbd>, <kbd>Strg</kbd>+<kbd>Z</kbd> | Die Kreuztabelle eines Turniers | Zurück zu den Turnieren; seine letzte Änderung an der Datenbank rückgängig machen |
| <kbd>Alt</kbd>+<kbd>1</kbd>, <kbd>Alt</kbd>+<kbd>2</kbd> | Die Kreuztabelle eines Turniers | Die Tabs Kreuztabelle und Zugqualität |
| <kbd>Alt</kbd>+<kbd>1</kbd> … <kbd>Alt</kbd>+<kbd>5</kbd> | Die Kreuztabelle eines Mannschaftsturniers | Die Tabs Mannschaften, Matches, Bretter, Spieler und Zugqualität |
| <kbd>↑</kbd> <kbd>↓</kbd>, <kbd>Bild↑</kbd> <kbd>Bild↓</kbd>, <kbd>Enter</kbd> | Mannschaften und Matches eines Mannschaftsturniers | Eine Mannschaft oder eine Partie wählen; die Partie öffnen |
| <kbd>Alt</kbd>+<kbd>1</kbd> … <kbd>Alt</kbd>+<kbd>3</kbd> | Die Kreuztabelle eines K.-o.-Turniers | Die Tabs Turnierbaum, Spieler und Zugqualität |
| <kbd>↑</kbd> <kbd>↓</kbd>, <kbd>←</kbd> <kbd>→</kbd>, <kbd>Enter</kbd> | Der Turnierbaum eines K.-o.-Turniers | Ein Match der Runde; das Match, aus dem seine Spieler kommen oder in das sie gehen; seine erste Partie auf der Seite Brett |
| <kbd>Enter</kbd> | Eine FIDE-Karte | Lichess nach der Wertung des Spielers Monat für Monat fragen |
| <kbd>↑</kbd> <kbd>↓</kbd>, <kbd>Bild↑</kbd> <kbd>Bild↓</kbd>, <kbd>Pos1</kbd> <kbd>Ende</kbd> | Die durchblätterte FIDE-Liste | Durch die Spieler gehen |
| <kbd>Enter</kbd>, <kbd>D</kbd>, <kbd>Strg</kbd>+<kbd>F</kbd>, <kbd>Esc</kbd> | Die durchblätterte FIDE-Liste | Die FIDE-Karte des Spielers; sein Dossier; einen Namen suchen; den Namen leeren, dann zurück |
| <kbd>Enter</kbd>, <kbd>Esc</kbd> | ECO und Eröffnung ergänzen, die Vorschau | In die Kopfdaten schreiben; verlassen, ohne zu schreiben |
| <kbd>Strg</kbd>+<kbd>Bild↓</kbd>, <kbd>Strg</kbd>+<kbd>Bild↑</kbd> | Ein Eröffnungsbericht | Der nächste Abschnitt, der vorige |
| <kbd>↑</kbd> <kbd>↓</kbd>, <kbd>Enter</kbd> | Die Züge eines Eröffnungsberichts | Einen Zug wählen, ihn auf der Seite Brett spielen |
| <kbd>Esc</kbd>, <kbd>Strg</kbd>+<kbd>Z</kbd> | Ein Eröffnungsbericht | Zurück zur Stellung; die zum Repertoire hinzugefügten Züge wieder herausnehmen |
| <kbd>←</kbd> <kbd>→</kbd>, <kbd>Enter</kbd>, <kbd>Esc</kbd> | Das Formular *Neuerungen* | Die Zeit; die Suche starten; zurück |
| <kbd>Leertaste</kbd>, <kbd>↑</kbd> <kbd>↓</kbd> | Eine Suche nach Neuerungen | Sie pausieren oder fortsetzen; einen Kandidaten wählen |
| <kbd>Enter</kbd>, <kbd>R</kbd>, <kbd>D</kbd>, <kbd>Strg</kbd>+<kbd>Z</kbd> | Eine Suche nach Neuerungen | Der Kandidat auf der Seite Brett, ins Repertoire, tiefer gesucht; ihn wieder aus dem Repertoire nehmen |
| <kbd>Enter</kbd>, <kbd>Esc</kbd> | Der Bereich Exportieren | Die Datei speichern (ein PDF: es zum Drucken öffnen); zurück zur Seite |
| <kbd>Strg</kbd>+<kbd>P</kbd> | Der Bereich Exportieren, ein PDF | Es im Anzeigeprogramm des Systems öffnen, zum Drucken |
| <kbd>Strg</kbd>+<kbd>Bild↓</kbd>, <kbd>Strg</kbd>+<kbd>Bild↑</kbd> | Der Bereich Exportieren | Das nächste Format, das vorige |
| <kbd>←</kbd> <kbd>→</kbd> <kbd>Pos1</kbd> <kbd>Ende</kbd>, <kbd>F</kbd> | Eine von RookStudio erstellte HTML-Seite | Durch die Züge; das Brett drehen |
| <kbd>←</kbd> <kbd>→</kbd> | Das Großbild | Die vorherige oder nächste Partie |
| <kbd>+</kbd> <kbd>-</kbd> | Das Großbild | Größerer oder kleinerer Text |
| <kbd>Esc</kbd> | Das Großbild | Es verlassen |
| <kbd>Tab</kbd>, Pfeiltasten, <kbd>Enter</kbd>, <kbd>Leertaste</kbd> | Neues Turnier | Zwischen den Zeilen, Listen und Knöpfen wechseln; eine Zeile oder eine Liste öffnen |
| <kbd>Strg</kbd>+<kbd>↑</kbd>, <kbd>Strg</kbd>+<kbd>↓</kbd> | Die Teilnehmer | Die ausgewählten Teilnehmer ganz nach oben, ganz nach unten schicken |
| <kbd>Alt</kbd>+<kbd>↑</kbd>, <kbd>Alt</kbd>+<kbd>↓</kbd> | Die Teilnehmer | Sie um einen Platz verschieben |
| <kbd>Entf</kbd> | Die Teilnehmer | Die gewählten entfernen |
| <kbd>Menü</kbd>, <kbd>Umschalt</kbd>+<kbd>F10</kbd> | Die Teilnehmer | Das Menü des Teilnehmers öffnen (seine eigenen Einstellungen) |
| <kbd>Strg</kbd>+<kbd>F</kbd> | Die Bibliothek der Einrichtung | Zu ihrem Filter springen |
| <kbd>Enter</kbd> | Die Bibliothek der Einrichtung | Die ausgewählten Engines hinzufügen, oder die erste angezeigte |
| <kbd>Strg</kbd>+<kbd>A</kbd> | Die Bibliothek der Einrichtung | Alle angezeigten Engines auswählen |
| <kbd>Strg</kbd>+Klick, <kbd>Umschalt</kbd>+Klick | Listen | Mehrere auswählen |
| <kbd>Entf</kbd> | Die Seite Engines | Die ausgewählte Engine entfernen (nach einer Bestätigung) |
| <kbd>↑</kbd> <kbd>↓</kbd>, <kbd>Enter</kbd>, <kbd>←</kbd> <kbd>→</kbd>, <kbd>Rücktaste</kbd> | Der Editor eines Buchs | Einen Zug wählen, in ihn hineingehen; entlang der Variante; zurück |
| <kbd>M</kbd>, <kbd>N</kbd>, <kbd>Entf</kbd>, eine Zahl, dann <kbd>Enter</kbd>, <kbd>+</kbd> | Der Editor eines Buchs | Der gewählte Zug als Hauptzug, nie gespielt, mit seinem Zweig entfernt; sein Gewicht; ein Zug zum Hinzufügen |
| <kbd>Strg</kbd>+<kbd>S</kbd>, <kbd>Strg</kbd>+<kbd>Z</kbd>, <kbd>Esc</kbd> | Der Editor eines Buchs | Das Buch speichern; die letzte Änderung rückgängig machen; zurück zu seinen Details |
| <kbd>Enter</kbd> | Die Karte einer Engine, ihr Lichess-Bot bereit | Den Bot online schalten |
| <kbd>Enter</kbd> | Die Karte einer Engine, *Auf lichess.org, für die Analyse* offen | Sie Lichess anbieten (beim ersten Mal: auf Lichess erlauben); den gestoppten Dienst *Fortsetzen* |
| <kbd>Enter</kbd>, <kbd>Esc</kbd> | Ein Konto zum Lichess-Bot machen, sein Name eingetippt | Zum Bot machen; abbrechen |
| <kbd>Enter</kbd>, <kbd>↑</kbd> <kbd>↓</kbd> | Die Konsole einer Engine | Die Zeile senden; die früheren Zeilen zurückholen |
| <kbd>Strg</kbd>+<kbd>C</kbd> | Der Headless-Modus | Nach den laufenden Partien anhalten |

### Ihre Tasten und die Einstellungen zurück auf Standard
<!-- en: your-keys-and-settings-back-to-their-defaults 9478624c -->

In einer Ansicht fürs Studium listet **Einstellungen** > *Tasten* die Befehle auf, deren Taste sich ändern lässt, nach
dem Ort, an dem sie wirken (*Überall*, *Brett*, *Die Partieliste*, *Während eine Lektion aufgenommen wird*), mit einer
Suche nach Name oder Taste. Die Tasten von *Während eine Lektion aufgenommen wird* treten an die Stelle derer des
Bretts, solange eine Lektion aufgenommen wird: Alt+C beginnt dort ein neues Kapitel und kommentiert sonst auf dem Brett
den Zug. *Ändern*,
dann eine Taste, gibt sie dem Befehl; Esc lässt sie, wie sie war. Eine Taste des Systems (Kopieren, Einfügen,
Ausschneiden, Alles auswählen, Rückgängig, Wiederherstellen, Esc, Enter, Tab, die Pfeiltasten) wird abgelehnt, ebenso
ein Buchstabe oder eine Ziffer allein für das Brett, wo er einen getippten Zug beginnt: Halten Sie Alt oder Strg dazu
gedrückt, oder nehmen Sie eine Funktionstaste. Gehört die Taste schon einem anderen Befehl, am selben Ort oder überall,
sagt die Seite, wem, bevor sich etwas ändert: *Dort wegnehmen* oder *Abbrechen*. *Ursprünglich* gibt einem Befehl seine
ursprüngliche Taste zurück, *Keine Taste* nimmt sie weg. Die Tabelle oben ist die der ursprünglichen Tasten.

Auch jeder Befehl von Strg+K kann eine Taste bekommen: *Eine Taste für einen Befehl von Strg+K…* findet ihn über einige
Buchstaben, oder Alt+Enter in Strg+K auf dem gewählten Befehl; Strg+K zeigt dann seine Taste. Auf einer Seite, auf der
ihr Befehl nicht wirken kann, sagt eine solche Taste das unten im Fenster. *Liste kopieren* legt alle Tasten in die
Zwischenablage, *Liste als Seite speichern…* schreibt eine Seite zum Drucken. Die Tasten werden in `keys.json` im
Profil gespeichert.

*Alle Einstellungen auf Standard zurücksetzen…* oben in den **Einstellungen**, *Darstellung auf Standard zurücksetzen…*
und *Alle Tasten auf die ursprünglichen zurücksetzen…* listen zuerst auf, was sich ändert, von was zu was; nichts
ändert sich vor *Zurücksetzen*. Engines, Datenbanken, Ansichten und Turniere werden nie angetastet. *Meine zurückholen*
(oder Strg+Z auf der Seite Einstellungen) stellt Ihre Einstellungen einmal wieder her.

## Die Startseite
<!-- en: the-home-page 2d6b4ff4 -->

Die **Startseite** einer Ansicht macht aus den Seiten der Ansicht Karten, das Laufende zuerst:

- **Die Arena**, in der Sie von RookStudio aus sind, ganz oben: ihr Name, Ihr Platz und Ihre Punkte, die verbleibende
  Zeit, *Zurück zur Arena* und *Pause* (Alt+P); ein Turnier nach Schweizer System, dem Sie beigetreten sind, mit seiner
  Runde (siehe [Arenen und Turniere nach Schweizer System](#arenen-und-turniere-nach-schweizer-system)).
- **Dort weitermachen, wo Sie waren**, wenn die Ansicht das Brett enthält: die Partie auf dem Brett bei ihrem Zug, auf
  einem kleinen Brett, woher sie stammt (ihre Datenbank und Nummer, ihr Platz in einem Filter oder ihre Datei), ihre
  Kommentare und ob sie noch nicht gespeicherte Änderungen hat. *Fortsetzen* (Enter) kehrt zu ihr zurück (solange ein
  eigenes Turnier wartet, führt Enter stattdessen zum Turnier); Strg+Tab listet die letzten Partien auf.
- Was sich starten lässt, jeweils mit seiner Taste: *PGN öffnen…* (Strg+O), *Partie oder FEN einfügen* (Strg+V), *Neue
  Partie* (Strg+N), *In eine Datenbank importieren…*, *Gegen eine Engine spielen* (die Seite Spielen), *Neues Turnier*:
  die der Seiten der Ansicht.
- Die laufenden Turniere, wie auf der Seite Turniere, wenn die Ansicht die Seite Turniere enthält.
- **Zuletzt geöffnet**: die auf dem Brett geöffneten Partien; ein Klick öffnet eine wieder, mit ihren Änderungen.
- **Meine Datenbanken**: jede mit ihren Partien und dem Stand ihres Eröffnungsbaums, der laufende Import,
  *+ Importieren…* und die ohne Kopie gelesenen Turniere (siehe [Datenbanken](#datenbanken)).
- **Gegen Engines**: Ihre Wertung gegen Engines, ab 5 gewerteten Partien, neben den Lichess-Wertungen, wenn die Karte
  Lichess sie zeigt, sonst allein; ein Klick öffnet ihren Verlauf (siehe [Ihre Wertung gegen
  Engines](#ihre-wertung-gegen-engines)).
- **Lichess**: das Konto, die Partien eines Spielers mit *Abgleichen*, die neuen Partien gezählt, wenn Sie es gewählt
  haben, die laufenden Übertragungen (siehe [Die Seite Lichess](#die-seite-lichess)).
- **Laufend**: eine von RookStudio aus gespielte Partie auf Lichess (*Zurück zur Partie*) und die empfangenen
  Herausforderungen (siehe [Auf Lichess](#auf-lichess)), die wartenden eigenen Turniere, jeweils mit ihrem Stand, Enter
  führt zum ersten (siehe [Ein eigenes Turnier](#ein-eigenes-turnier)), Ihr Lichess-Bot online und seine Partie (siehe
  [Ein Lichess-Bot](#ein-lichess-bot)), Ihre Engines, die das Analysebrett von lichess.org bedienen (siehe [Ihre Engine
  auf lichess.org](#ihre-engine-auf-lichessorg)), die Analyse der Partie, die der Stellung, ein Import, der Assistent
  (sein Download, sein geladenes Modell, *Entladen*), eine laufende Serie von Aufgaben, eine Sitzung mit Übungen, ein
  Kurs, eine Berechnungsübung, eine geratene Partie, ein Endspiel oder eine Visualisierungsübung, die Suche nach Übungen
  in einer Datenbank, und was die Wiederholung des Tages fällig hat, in einer Zahl; ein Klick wiederholt alles (siehe
  [Die Wiederholung des Tages](#die-wiederholung-des-tages)); darunter, einmal, eine heute erreichte Stufe eines Erfolgs
  (siehe [Erfolge](#erfolge)).

Der Suchknopf oben oder Strg+K findet einen Befehl, eine Partie, eine Datenbank.

## Die Seite Turniere
<!-- en: the-tournaments-page 24bc6c3a -->

Die Seite **Turniere** ist ein Kontrollraum: Was läuft und was Sie braucht, kommt zuerst, danach der Rest.

- **Erste Schritte**, bis ein erstes Turnier gestartet wurde: die Schritte des [Schnellstarts](#schnellstart)
  (Engines hinzufügen, ein Turnier einrichten, es starten), jeder mit seinem Knopf und abgehakt, sobald er erledigt
  ist, und *Schnellstart lesen*, das ihn im Anleitungsbereich öffnet. *Ausblenden* räumt die Karte weg.
- **Alles pausieren**, neben *Ordner öffnen…* und *Neues Turnier*, pausiert die laufenden Turniere (kein neues
  Partiepaar beginnt, die laufenden Partien werden zu Ende gespielt) und hält die Warteschlange an: Kein Turnier der
  Warteschlange startet bis **Alles fortsetzen**, das sie fortsetzt und die Warteschlange weiterlaufen lässt, sofort,
  falls inzwischen ein Turnier zu Ende gegangen ist.
- **Kerne**: die Hardware-Threads der Maschine, und die davon, die die laufenden Partien belegen, der Rest frei. Eine
  Partie belegt die `Threads` derjenigen ihrer beiden Engines, die die meisten hat, da die beiden Engines abwechselnd
  denken; der Balken zeigt den Namen jedes Turniers und seine Zahl (auch die Engines der Seite Brett, die Partie des
  Lichess-Bots und die Anfragen Ihrer Engines auf lichess.org), der Mauszeiger die Einzelheiten.
- **Zu erledigen**, wenn etwas zu erledigen ist, jeweils mit der Behebung gleich daneben: eine Engine, die nicht
  startet (siehe [Wenn eine Engine nicht starten kann](#wenn-eine-engine-nicht-starten-kann): *Erneut versuchen*,
  *Zurückziehen…*, *Ersetzen…*, *Engine-Log*); das Turnier, das ein Fehler oder eine Engine angehalten hat, mit dem,
  was es angehalten hat, *Engine öffnen*, *Protokoll öffnen*, *Fortsetzen*, *Öffnen* und *Ausblenden*; ein Laufwerk,
  das für eine Nacht voller Partien zu voll ist (unter 1 GB frei, oder unter 2 % bei einem Laufwerk unter 500 GB), das
  des Turnierordners oder eines laufenden Turniers, jede Minute geprüft, mit *Ordner öffnen* und *Turnierordner
  ändern…* (wohin neue Turniere kommen, wie in den **Einstellungen**).
- **Läuft**: eine Karte für jedes laufende Turnier: sein Name, Format, Bedenkzeit und Zustand, ein Fortschrittsbalken
  mit den gespielten von den geplanten Partien und den laufenden Partien, wann es endet, und wer führt: der Erste der
  Tabelle mit seiner Wertung gegen das Feld und seinen Punkten (bei einem K.-o.-Turnier: die verbliebenen Spieler; bei
  einem Mannschaftskampf: der Stand der Mannschaften und seine Elo), die vorne liegende Engine eines Matches mit ihrer
  Elo und dem Stand, oder die LLR eines SPRT mit ihren Grenzen, dann die Elo und der Stand. *Öffnen* führt zu seinem
  Arbeitsbereich, *Pause* pausiert es. Ein Turnier, das fortgesetzt werden kann, erscheint stattdessen unter
  *Unterbrochen*, mit *Fortsetzen*. Siehe [Mehrere Turniere gleichzeitig](#mehrere-turniere-gleichzeitig) für die
  Gewichte und die Kerne jedes Turniers.
- **Ihr Lichess-Bot**, solange er online ist: seine Engine, seine laufende Partie mit *Aufs Brett*, *Seine Karte* und
  *Offline schalten*; er lehnt Herausforderungen mit *später* ab, solange die Turniere die Kerne brauchen (siehe [Ein
  Lichess-Bot](#ein-lichess-bot)).
- **Ihre Engines auf lichess.org**, solange sie die Anfragen bedienen: jede mit ihrem Zustand, *Die Karte der Engine*
  und *Dienst beenden*; sie nehmen nur die Threads, die die Turniere frei lassen (siehe [Ihre Engine auf
  lichess.org](#ihre-engine-auf-lichessorg)).
- **Warteschlange**: die wartenden Turniere, jedes mit seiner Dauer und wann es startet, und wann alles endet (siehe
  [Warteschlange und Neustart](#warteschlange-und-neustart)).
- **Zuletzt beendet**: die letzten fünf beendeten Turniere mit ihrem Ergebnis: der Stand eines Matches, die
  Entscheidung des SPRT, der Sieger eines K.-o.-Turniers (seines Finales), der Stand eines Mannschaftskampfs, oder der
  Erste der Tabelle mit seinen Punkten aus seinen Partien. *Neu starten mit…* für ein Match, *Klonen* (siehe
  [Warteschlange und Neustart](#warteschlange-und-neustart)) und *Öffnen*.
- **Zustand**: die Abstürze oder Hänger, Zeitverluste und illegalen Züge der letzten 24 Stunden, der freie und der
  eingebaute Speicher und die laufenden Engine-Prozesse; dann die Engines, die diese Partien verloren haben, die drei
  mit den meisten, mit *Engine öffnen* und *Ordner öffnen* (der Ordner `logs` des Turniers bewahrt das Engine-Log jeder
  Partie auf, die schlecht endete). Ein Zeitverlust vor dem 20. Zug wird gesondert ausgewiesen: Er liegt häufiger an
  einer falsch eingerichteten Engine (zu viele Threads, ein Hash, der zu groß ist, um rechtzeitig reserviert zu werden,
  ein Netz, das bei jeder Partie geladen wird, ein langsamer Start) als an ihrem Zeitmanagement.
- **Alle Turniere**: jedes Turnier des Profils, das neueste zuerst, mit *Öffnen*, *Klonen*, *Ordner* und *Löschen…*; ein
  Klick auf den Titel klappt die Liste zu. Das Ergebnis eines beendeten Turniers erscheint unter dem Mauszeiger, über
  seinem Zustand. *Löschen…* sagt, was verschwindet (die Partien, die Ergebnisse und die Einstellungen: der Ordner des
  Turniers), und verschiebt ihn in den Papierkorb des Systems, aus dem er sich wiederherstellen lässt; nimmt der
  Papierkorb ihn nicht an (ein Wechsel- oder Netzlaufwerk unter Windows), bietet es an, ihn endgültig zu löschen. Ein
  laufendes Turnier, hier oder in einem anderen Programm, wird nicht gelöscht.

Die Befehlspalette hat diese Aktionen auch: *Alles pausieren*, *Alles fortsetzen*, *… neu starten mit…* für die
zuletzt beendeten Matches, *… klonen* für das angezeigte Turnier und die zuletzt beendeten, *Turnierordner öffnen*
und *Turnierordner ändern…*.

## Engines
<!-- en: engines 4f15155a -->

Die Seite **Engines** ist die Engine-Bibliothek: die Liste links, die Karte der gewählten Engine rechts.

### Engines hinzufügen und prüfen
<!-- en: adding-and-checking-engines ab788a8b -->

**Hinzufügen…** nimmt eine ausführbare UCI-Datei auf. Die Engine wird einmal gestartet, um ihren Namen, ihren Autor und
ihre Optionen zu lesen. Die Optionen werden in einer Tabelle bearbeitet: Geänderte Werte sind hervorgehoben, und nur
Werte, die vom Standard der Engine abweichen, werden einmal pro Engine-Prozess mit `setoption` gesendet. `Threads` und
`Hash` stehen oben.

- **Duplizieren** legt einen zweiten Eintrag für dasselbe Programm an, mit anderen Optionen (ein anderer `Hash`, eine
  Spielstärke, eine andere Netzdatei…). Einträge werden beim ersten Hinzufügen nach dem UCI-`id name` benannt und
  lassen sich umbenennen.
- **Prüfen** startet die Engine, misst, wie schnell sie auf `uci` und `isready` antwortet, und lässt sie einen Zug
  spielen; dann führt es die UCI-Konformitätsschritte von fastchess aus (`id name` und `id author`, Stellungen aus
  einer FEN und mit Zügen, `go` mit jeder Uhr, Info-Zeilen mit einer ganzzahligen Bewertung…), bis zum ersten, der
  scheitert. Das Ergebnis (✓ oder der Fehler) bleibt mit seinem Datum neben der Engine stehen, und
  *UCI-Konformitätsbericht* listet die Schritte auf, mit dem, was die Engine nach einem gescheiterten geschrieben hat.
  Eine Engine, mit der in xboard gesprochen wird, erhält nur den ersten Teil.
- Bei UCI fordert der letzte Schritt nach 150 vollen Zügen einen legalen Zug an. Ein `!` weist auf Versionen,
  Hash (256 MB), Standardwerte oder Grenzen hin. Lokal werden auch zusätzliche DLLs für Windows und Prozesse
  gemeldet, die zwei Sekunden nach `quit` noch laufen. Hinweise lassen die Prüfung nicht scheitern.
- **Konsole…** spricht mit der Engine, außerhalb jedes Turniers: Sie wird mit dem Programm, den Argumenten und dem
  Arbeitsverzeichnis der Bibliothek gestartet, und eine UCI-Engine erhält `uci` und dann die Optionswerte der
  Bibliothek. Eingetippte Zeilen werden so gesendet, wie sie sind (Enter; Hoch und Runter holen die früheren zurück),
  und das Log zeigt jede Zeile mit ihrer Uhrzeit, die gesendeten mit `>` markiert und die Fehlerausgabe mit `!`. Knöpfe
  senden die üblichen Befehle (`isready`, `position startpos`, `go depth 10`, `go infinite`, `stop`…; die von WinBoard
  bei einer WinBoard-Engine, mit der in ihrem eigenen Protokoll gesprochen wird, sofern nicht *Über den Adapter*
  angehakt ist) und die Stellung der Seite Brett. *Kopieren* und *Speichern…* bewahren das Log auf. Die Konsole
  erscheint anstelle der Einstellungen der Engine (*Einstellungen* führt zu ihnen zurück, die Konsole bleibt offen);
  *Schließen* beendet die Engine. Während ein Turnier läuft, nimmt das, was die Engine sucht, seinen Partien Kerne weg:
  Die Konsole weist darauf hin. Ihre Engine ist keiner der Prozesse des Turniers: Das Ende eines Turniers beendet sie
  nicht.
- **Schnelltest** spielt ein kurzes Match gegen die Engine selbst oder eine andere: 10 Partien aus 5
  Stellungen (eine mit einem En-passant-Schlag), über denselben Code wie ein Turnier, in seinem Arbeitsbereich
  gezeigt, während er läuft. Das Ergebnis bleibt neben der Engine stehen: ihre Punkte, ihre Zeitverluste,
  Abstürze und illegalen Züge, und die verbrauchte Zeit. Ihre Matt-PVs werden geprüft (siehe *Matt-PVs prüfen*
  in [PGN und Sonstiges](#pgn-und-sonstiges)). Nur der letzte Schnelltest wird aufbewahrt, in `tests/` im
  Profil (mit den Engine-Logs seiner Partien, die schlecht endeten).
- Wähle 10+0.1 (Zeitverbrauch in Prozent) oder wiederholt 40 Züge in 20 Sekunden (Gesamtzeit in Sekunden).
  Beim Spiel gegen sich selbst zählen Fehler und Zeit beider Kopien, die Punkte gehören der ersten. **Bericht
  kopieren** kopiert beide Ergebnisse mit Datum und Prüfdetails. Prüfe die Engine-Ausgabe vor der Weitergabe
  auf private Pfade.

### Eine große Bibliothek
<!-- en: a-large-library d118bc02 -->

- **Gruppen**: freie, durch Kommas getrennte Bezeichnungen (`pool A`, `list 40/15`…). Die Liste lässt sich nach Gruppe
  filtern oder durchsuchen, und eine Gruppe lässt sich mit einem Klick zu einem Turnier hinzufügen. *Notizen*: alles,
  was man sich über die Engine merken will. *Logo*: ein Bild, gezeigt neben ihrem Namen in *Live* und auf dem Großbild,
  wenn die Logos eingeschaltet sind, und auf der Webseite der Übertragung (siehe [Darstellung](#darstellung)).
- **Suche und Filter**: Jede Engine-Suche (die Bibliothek und die Engine-Listen der anderen Seiten) findet einen Namen,
  den Namen, den die Engine meldet, ihren Autor, ihren Programmpfad oder ihre Notizen; der Zustandsfilter zeigt die
  Engines, die funktionieren, fehlgeschlagen sind oder sich geändert haben, nie geprüft wurden, ihr Programm verloren
  haben, WinBoard sprechen oder inaktiv sind. Strg- oder Umschalt-Klick wählt mehrere Engines aus: *Prüfen* (eine nach
  der anderen, nie während ein Turnier läuft), *Zu einer Gruppe hinzufügen…*, *Entfernen…*. *Mehr…* prüft die nie
  geprüften (*Die noch nicht geprüften prüfen*) und entfernt die fehlenden Programme. Eine Zeichenketten-Option, die
  eine Datei oder einen Ordner enthält (`EvalFile`, `SyzygyPath`…), hat einen Knopf *…*.
- **Inaktiv** (auf der Karte, oder per Rechtsklick für alle ausgewählten Engines): Die Engine bleibt ausgegraut in der
  Bibliothek, fehlt aber in den Engine-Auswahllisten (Einrichtung, Suiten, Schnelltest, Neustart, Hinzufügen einer
  Engine zu einem laufenden Turnier) und bei *Die noch nicht geprüften prüfen*. Ein Turnier oder eine Einrichtung, die
  sie schon enthält, behält sie.
- **Nutzt eine GPU** (auf der Karte): eine Netzwerk-Engine, die auf einer Grafikkarte spielt, etwa Lc0. Es spielen nie
  mehr solche Engines gleichzeitig, als die **Einstellungen** unter *GPUs* angeben, in einem Turnier und über Turniere
  hinweg (siehe [Mehrere Turniere gleichzeitig](#mehrere-turniere-gleichzeitig)); ab dem nächsten Turnier, an dem sie
  teilnimmt.
- **Referenz-Elo**: die Wertung der Engine auf einer Liste, der Sie vertrauen. Ein Turnier oder die Rangliste lässt sich
  daran verankern, und die Partien eines Turniers tragen sie in ihren Tags `WhiteElo` und `BlackElo` (kopiert, wenn die
  Engine dem Turnier beitritt). *Importieren…* > *Eine Rangliste, für die Referenz-Elo…* setzt sie für viele Engines auf
  einmal (siehe [Engines und Wertungen importieren](#engines-und-wertungen-importieren)).

### Beliebte Engines
<!-- en: popular-engines 31f079db -->

*Beliebte Engines…*, neben *Hinzufügen…*, listet die stärksten Engines auf, deren Autoren auf GitHub Builds für Linux,
Windows und macOS veröffentlichen (Gaia, Stockfish, Triumviratus, Reckless, PlentyChess, pawnocchio, Coda, Cinder,
Stormphrax, Viridithas), und Fairy-Stockfish, das die Varianten von Lichess spielt (für Linux und Windows; siehe
[Schachvarianten](#schachvarianten)), jede in ihrer neuesten Version, mit der Datei, die dieser Prozessor ausführt (dem
schnellsten ihrer Builds, den der Prozessor unterstützt: AVX2, BMI2, AVX-512, ein Build für seine Zen-Generation…),
ihrer Größe und ihrer Lizenz. *Hinzufügen* lädt sie aus dem Release ihres Autors herunter, prüft sie gegen die
SHA-256-Prüfsumme, die GitHub veröffentlicht (oder die des Katalogs, wenn GitHub keine angibt), packt sie aus ihrem
Archiv aus, startet sie einmal (`uci`) und fügt sie zur Bibliothek hinzu, jede Version in einem eigenen Ordner im
Ordner `engines` des Profils; eine Datei, die nicht startet, wird durch den nächsten Build ersetzt. *Abbrechen* stoppt
einen Download, und der nächste Versuch macht dort weiter, wo er aufgehört hat. Die Liste stammt aus einem Katalog im
Repository von RookStudio, einmal am Tag neu gelesen, sonst aus der eigenen Kopie des Programms. Was den Computer
verlässt: der Katalog, eine Anfrage an api.github.com pro Engine (einen Tag lang gespeichert) und die gewählte Datei;
nur solange die Seite offen ist oder eine Engine hinzugefügt wird.

Unter den Engines die Karte von Maia-3, dem menschenähnlichen Gegner (siehe [Ein menschenähnlicher
Gegner](#ein-menschenähnlicher-gegner)): ihre zwei Modelle, das 5M (21 MB, das standardmäßig angebotene) und das 23M (92
MB, etwas näher an den Spielern, langsamer), jedes mit dem, was es bringt, und *Herunterladen* oder *Heruntergeladen ·
verwendet* für das größte in Ihrem Profil, *Heruntergeladen* für ein kleineres; ihre Autoren (CSSLab, University of
Toronto) und ihre Lizenz (AGPL-3.0). Hat eine frühere Version die Netze von Maia 1 heruntergeladen, sagt eine Karte
darunter, dass sie nicht mehr verwendet werden; *Entfernen…* zeigt ihre Dateien und ihre Größe, und *In den Papierkorb
verschieben* verschiebt sie dorthin.

Eine so hinzugefügte Engine folgt ihren neuen Versionen: Nach ihnen wird einmal am Tag gesucht, wenn sich die Seite
Engines öffnet (oder nur, wenn sich *Beliebte Engines…* öffnet, in den *Einstellungen*), und sie werden über der
Liste mit *Aktualisieren* angezeigt. Die neue Version kommt in einen eigenen Ordner, und die Engine übernimmt sie,
sobald sie auf `uci` geantwortet hat; *… auch behalten* behält die vorherige Version als eigene Engine, für ein Match
zwischen ihnen. Ein nicht beendetes Turnier behält die Dateien, mit denen es begonnen hat; die vorherige Version wird
gelöscht, sobald die Turniere, die sie spielen, beendet sind (siehe [Die Versionen einer
Engine](#die-versionen-einer-engine)).

Wo zuerst eine Engine gebraucht wird (die Analyse der Seite Brett, ihre Fragen und ihre Auswertung) und die Bibliothek
keine hat, bietet eine Karte Gaia an, mit einem Klick (oder Enter) heruntergeladen und zur Engine der Analyse und des
Assistenten gemacht; die anderen beliebten Engines und eine Engine von der Festplatte sind dort ebenfalls einen Klick
entfernt.

### Die Versionen einer Engine
<!-- en: an-engines-versions 8c733556 -->

Jede Version einer aus *Beliebte Engines…* übernommenen Engine bleibt in einem eigenen Ordner im Ordner `engines` des
Profils. Sobald ein Update eine Version in der Bibliothek ersetzt hat, wird ihr Ordner gelöscht, wenn kein nicht
beendetes Turnier (laufend, pausiert oder gestoppt) sie spielt: sofort, wenn keines es tut, sonst am Ende des letzten,
da RookStudio am Ende jedes Turniers erneut nachsieht. Ein Hinweis in der Fensterecke sagt es: *Gaia 4.4.3 gelöscht:
„Night Gaia“ ist beendet · 118 MB freigegeben*, mit *Die Karte der Engine*.

Hat die Engine mehr als die Version ihrer Bibliothek auf der Festplatte, listet ihre Karte sie unter *Versionen auf der
Festplatte* auf, jede mit ihrem Zustand:

- die der Bibliothek: die, die die Analyse, neue Turniere, der Bot und der Dienst für Lichess nehmen;
- eine, die ein nicht beendetes Turnier spielt, mit diesem Turnier und seinem Stand (*spielt, Partie 212 von 400*), an
  seinem Ende gelöscht, wenn ein Update sie ersetzt hat; *… auch behalten* behält sie für immer, als eigene Engine;
- eine absichtlich behaltene (*… auch behalten*, hier oder beim Update), nie gelöscht; *Nicht mehr behalten* (ein
  zweiter Klick) nimmt ihre Engine aus der Bibliothek, und ihr Ordner verschwindet, sobald kein nicht beendetes Turnier
  sie mehr spielt;
- eine von früher, seither nie durch ein Update ersetzt: behalten bis *Löschen* (ein zweiter Klick);
- eine gelöschte, die ein nicht beendetes Turnier wieder verlangt (fortgesetzt aus einem Ordner, in dem RookStudio
  nicht nachgesehen hat): *Erneut herunterladen* holt sie aus ihrem Release auf GitHub, mit der Prüfsumme verglichen,
  die sie hatte, an dieselbe Stelle.

### Engines starten
<!-- en: starting-engines 09d107ba -->

- **Das Lesen der Optionen** blockiert nie einen Start. *Fortsetzen* startet sofort: Ein Turnier spielt die in seinen
  Ordner kopierten Engines. *Start*, die Warteschlange und der Schnelltest warten nur auf das Lesen einer Engine, die
  sie spielen, und dieses wird vorgezogen; jedes andere Lesen oder Prüfen wird unterbrochen und später wiederholt. Ein
  Start, der wartet, zeigt es auf seinem Knopf (*Warten auf …*, mit *Abbrechen*), und ein weiterer Start wird so lange
  abgelehnt. Ein Start wartet auch auf eine laufende Testsuite, und eine Testsuite startet nicht, während der
  Schnelltest läuft oder ein Start wartet. Lesen, Prüfen und Testsuiten laufen neben den Turnieren, die in eigenen
  Prozessen spielen. Eine Engine in der Warteschlange lässt sich über ihr Menü als nächste lesen.
- *Die Engine für jede Partie neu starten* startet für jede Partie einen neuen Prozess, statt ihn wiederzuverwenden.
  Andernfalls hält ein Turnier einen wartenden Prozess pro Engine bereit, die noch Partien zu spielen hat, bis zu 32
  (plus zwei pro laufender Partie), und schließt eine Engine nach ihrer letzten Partie: in einem K.-o.-Turnier, sobald
  ihr Match verloren ist, im Schweizer System, sobald sie in der letzten Runde keine Partie mehr hat.
- *Start-Timeout (s)* (standardmäßig 60) ist die Zeit, die eine Engine bekommt, um beim Start mit `uciok` und zu
  Beginn jeder Partie auf `isready` zu antworten; wer langsam startet (ein großes Netz zu laden), braucht mehr. Eine
  Engine, die nicht startet, wird noch dreimal im Abstand von 10 s mit demselben Timeout versucht; eine Pause hält die
  Versuche an, ohne sie zu verbrauchen. Danach werden ihre Partien zurückgestellt, und die anderen gehen weiter (siehe
  [Wenn eine Engine nicht starten kann](#wenn-eine-engine-nicht-starten-kann)). Ein danach angelegtes Turnier kopiert den
  Timeout in seine Teilnehmer.

### Neu gebaute Programme
<!-- en: rebuilt-programs 549daa6e -->

- **Verschobene oder neu gebaute Programme**: Die Bibliothek merkt sich jedes Programm (Größe, Datum, CRC32). Ein
  Programm, das nicht mehr da ist, wird mit **!** und *Suchen…* markiert, und ein Turnier startet nicht mit ihm. Bei
  einem Programm, das sich geändert hat (ein neuer Build oder eine andere Datei unter demselben Pfad), werden die
  Optionen automatisch neu gelesen.
- **Was ein neuer Build geändert hat**: Weicht das neue Lesen vom vorigen ab, wird die Engine mit **Δ** markiert, und
  ihre Karte listet die Unterschiede auf, bis *Schließen*: ihr neuer `id name` (mit *In „…“ umbenennen*, wenn die Engine
  nach dem alten benannt war) und Autor, jede Option, deren Standard, Grenzen oder Auswahlwerte sich geändert haben
  (vorher und jetzt), die neuen und die weggefallenen Optionen, und Ihr Wert für jede (der Wert einer weggefallenen
  Option entfällt; einer, den der neue Build nicht mehr annimmt, steht in Orange). Für eine Option, deren Standard sich
  geändert hat oder deren Wert nicht mehr passt, wählen Sie *Meinen Wert behalten* (oder *Alten Standard behalten*, wo
  Sie keinen hatten: Die Engine spielt wie bisher) oder *Neuen Standard nehmen*; *Meine Werte behalten* und *Neue
  Standards nehmen* wählen für alle. Der Hinweis verschwindet, sobald jede Wahl getroffen ist, es sei denn, er hat noch
  mehr mitzuteilen. Mehrere Builds, bevor er geschlossen wird, ergeben einen einzigen Hinweis, verglichen mit dem Lesen
  vor dem ersten. *Fehlgeschlagen oder geändert* im Zustandsfilter zeigt diese Engines ebenfalls, und die Befehlspalette
  hat für jede *Was sich geändert hat*, *Meine Werte behalten*, *Neue Standards nehmen* und *Hinweis zu den Änderungen
  schließen*.
- **Die Programme der Turniere**: Jedes Turnier hält die Programme fest, mit denen es gestartet wurde. Die
  Zusammenfassung der Einrichtung warnt vor einer Engine, deren Programm sich seit ihrem letzten Turnier geändert hat
  (dem neuesten Turnier des Turnierordners, das dieses Programm gespielt hat), mit *Was sich geändert hat*, wenn ihre
  Karte einen Hinweis hat. Wird ein Turnier fortgesetzt, dessen Programm seither neu gebaut wurde oder fehlt, sagt sein
  Kopf das, mit *Weiter* (der Hinweis schließt sich) und *Pause*; das Turnier hält nicht von selbst an.

### Engines und Wertungen importieren
<!-- en: importing-engines-and-ratings 63154f3f -->

**Importieren…** > *Eine Engine-Liste…* liest die Engine-Liste eines anderen Programms: ChessGUI (`ChsGUI_Eng.TXT`,
mit den Optionen aus der daneben liegenden `ChsGUI_Cfg.ini`), cutechess und Banksia (`engines.json`), Arena
(`ArenaENG.cfg`, im Ordner von Arena: Programm, Argumente und Protokoll jeder Engine und, bei UCI-Engines, die in Arena
gesetzten Optionswerte) und andere Listen im INI-Stil. Eine Liste, die keine Engine liefert, sagt das, mit den
gelesenen Formaten und *Alle Engines eines Ordners…* als Alternative.

*Alle Engines eines Ordners…* übernimmt jedes in einem Ordner gefundene Programm und merkt sich den Ordner:
*Aktualisieren: die neuen Engines des Ordners* bietet dann nur die seither hinzugekommenen Engines an. Die gefundenen
Engines werden zuerst aufgelistet, damit Sie bei denen, die Sie weglassen wollen, das Häkchen entfernen; Engines, die
schon in der Bibliothek sind (gleiches Programm und gleiche Argumente), werden übersprungen; die Optionen der anderen
werden gelesen; WinBoard-Engines werden ebenfalls importiert.

*Importieren…* > *Eine Rangliste, für die Referenz-Elo…* liest eine Rangliste, eingefügt oder geöffnet: die Textversion
einer Rangliste oder ihre Webseite (gespeichert oder kopiert), die Ausgabe von Ordo (Text oder CSV) oder eine CSV-Datei
mit Zeilen `name,elo`. Ein Name der Liste ist eine Engine der Bibliothek mit demselben Namen, oder die einzige, deren
Name von Groß-/Kleinschreibung und Leerzeichen abgesehen derselbe ist (wie bei den Spielern importierter PGN-Dateien,
siehe [Elo-Listen](#elo-listen)). Die Vorschau zeigt die alte und die neue Referenz-Elo jeder Engine, zum Setzen
angehakt, und die Namen der Liste, die keine Engine der Bibliothek sind. Die Namen einer Liste enthalten oft ihren Build
(`64-bit 4CPU`): Benennen Sie die Engines bei Bedarf passend um.

### WinBoard-Engines
<!-- en: winboard-engines ff0920db -->

**WinBoard-Engines** (xboard-Protokoll, CECP) werden wie die anderen gespielt. Das *Protokoll* einer Engine wird beim
Hinzufügen ermittelt (*Automatisch*) oder gewählt: UCI oder WinBoard. fastchess spricht nur UCI: Eine WinBoard-Engine
wird über eine in RookStudio eingebaute Übersetzung gestartet (`rookstudio --wb2uci ENGINE [ARGS]`, das
fastchess anstelle der Engine startet), und ihre Optionen, `memory`, `cores` und der Syzygy-Pfad werden zu
UCI-Optionen. Sie steuert die Engine so, wie WinBoard es tut: Features von Protokoll 2, oder Protokoll 1 für Engines,
die keine senden; Stellungen mit `setboard` oder im Edit-Modus; Züge in Koordinaten oder SAN; `level`,
`time`/`otim`, `st`, `sd`, `nps`; Denkausgabe, Aufgabe. Engines, die in der Liste mit ↔ markiert sind, sind
WinBoard-Engines.

- Eine Engine mit Protokoll 1 ohne `setboard` und ohne Edit-Modus (TSCP zum Beispiel) kann nur aus der Ausgangsstellung
  beginnen: Geben Sie ihr die Eröffnungen als Züge (ein PGN-Buch), nicht als Stellungen (EPD).
- Chess960 für eine Engine mit der Variante `fischerandom`: `variant fischerandom`, Stellungen in X-FEN, Rochade als
  `O-O`/`O-O-O`, so wie WinBoard sie sendet.
- *Scores from White's side* unter den Optionen der Engine: für die alten Engines, die ihre Bewertungen aus der Sicht
  von Weiß angeben statt aus der Sicht der Seite am Zug, wie es das Protokoll verlangt; ihre Bewertungen als Schwarz
  werden umgekehrt.
- Eine Engine, die verlangt, für jede Partie neu gestartet zu werden (`feature reuse=0`), bekommt beim Hinzufügen
  *Die Engine für jede Partie neu starten* angehakt.
- `FCG_WB2UCI_LOG=FILE` in der Umgebung schreibt jede mit WinBoard-Engines ausgetauschte Zeile in `FILE`.

### Ein Lichess-Bot
<!-- en: a-lichess-bot 5ae494c4 -->

Die Karte einer Engine hat eine Zeile **Auf Lichess, als Bot**: *Zum Lichess-Bot machen…* richtet die Engine so ein,
dass sie auf Lichess unter einem Bot-Konto spielt, über die Bot-API von Lichess (wo Engines erlaubt sind), und die
Herausforderungen annimmt, die Sie wählen, solange RookStudio offen ist. Die Zeile wird zu einem Teil der Karte, der
durch die folgenden Schritte führt.

- **Das Konto des Bots** ist ein zweites Lichess-Konto, getrennt von Ihrem: neu, mit einem eigenen Namen und ohne
  gespielte Partie. RookStudio erstellt keine Konten: *Das Konto auf lichess.org erstellen* öffnet die Seite von
  Lichess. *Das Konto des Bots verknüpfen…* öffnet die Seite von Lichess, die um eine Berechtigung bittet, *als Bot
  spielen* (`bot:play`): Melden Sie sich dort mit dem Konto des Bots an, nicht mit Ihrem (ein privates Fenster des
  Browsers vermeidet, dass Sie abgemeldet werden). Oder fügen Sie ein auf lichess.org erstelltes Token des Bot-Kontos
  ein (*Ein Token auf lichess.org erstellen* öffnet die Seite mit dieser Berechtigung angehakt) und *Prüfen*. Ihr
  eigenes Konto bleibt getrennt verknüpft, für den Rest von RookStudio; der Bot hat sein eigenes Token, in
  `lichess-bot.json` im Profil aufbewahrt, nur für Sie lesbar.
- **Die Prüfungen**, bevor irgendetwas erbeten wird, das das Konto verändert: sein Name und wann es erstellt wurde, die
  Partien, die es gespielt hat (keine), ob es schon ein Bot ist (dann dient es so, wie es ist) und dass es nicht Ihr
  eigenes verknüpftes Konto ist. Ihr eigenes Konto wird nie behalten (das Token, das RookStudio dafür bekommen hat, wird
  sofort widerrufen); ein geschlossenes Konto oder ein Token ohne die Berechtigung ebenso wenig. Ein Konto, das gespielt
  hat, wird abgelehnt, wie Lichess es täte: Erstellen Sie ein neues, spielen Sie nichts darauf, dann verknüpfen Sie es
  (*Ein anderes Konto verknüpfen…*, *Dieses trennen*).
- **Zum Bot machen…** lässt sich nicht rückgängig machen: Das Konto spielt nie wieder als Mensch, Lichess markiert es
  als BOT, und es spielt nur Herausforderungen (keine Lobby, keine Turniere außer den für Bots offenen Arenen). Der
  Schritt sagt das und fragt nach dem Namen des Kontos: *Zum Bot machen* wird aktiv, sobald der eingetippte Name seiner
  ist (Esc bricht ab). Was den Computer verlässt: diese Anfrage, mit dem Token des Bots. Eine Ablehnung wird mit den
  Worten von Lichess genannt; ohne Antwort hat sich nichts geändert: Versuchen Sie es erneut.
- **Die Herausforderungen, die er annimmt**, auf der Karte: die Bedenkzeiten (Bullet, Blitz, Schnellschach, klassisch,
  Fernschach; nie UltraBullet, das Lichess Bots nicht spielen lässt), gewertete Partien oder nur ungewertete, Menschen
  und Bots, ein Wertungsbereich für den Herausforderer (0: keine Grenze), Chess960, wenn die Engine es kennt
  (`UCI_Chess960`), eine Partie nach der anderen. Anfangs: nur ungewertet, Blitz und Schnellschach, da Lichess Bots
  bittet, ungewertet zu spielen, solange sie getestet werden; erweitern Sie sie danach. Eine gewertete Herausforderung
  von Ihrem eigenen Konto wird abgelehnt (Lichess verbietet gewertete Partien zwischen den Konten einer Person); eine
  ungewertete wird gespielt. Die anderen Herausforderungen werden höflich abgelehnt, mit dem Grund, den Lichess dem
  Herausforderer zeigt: *zu schnell*, *zu langsam*, *nicht diese Bedenkzeit*, *nur ungewertet*, *nur Standardschach*,
  *nicht diese Variante*, *keine Bots*, *nur Bots* oder *später*, solange er spielt, offline geht oder ein Turnier die
  Kerne braucht.
- **Sein Spiel**: die Engine mit ihren Optionen der Bibliothek (ihre `Threads` und ihr `Hash` zählen zum Kernbudget der
  Maschine, solange sie spielt), ein Polyglot-Buch Ihrer Bibliothek, gespielt, solange es einen Zug hat, die Tablebases
  der Turniere (`SyzygyPath`, für eine Engine, die die Option und keinen eigenen Pfad hat) und kein Nachdenken in der
  Zeit des Gegners. Seine Uhr kommt bei jedem Zug von Lichess, abzüglich einer Reserve für das Netz (ein Zehntel seiner
  verbleibenden Zeit, von 0,2 bis 1 Sekunde); bevor beide Seiten gezogen haben, spielt er innerhalb der Zeit, die
  Lichess für den ersten Zug gibt; im Fernschach denkt er 15 Sekunden pro Zug. Er nimmt ein angebotenes Remis an, wenn
  die Engine klar schlechter steht oder spät in der Partie nicht besser, lehnt eine Zugrücknahme ab und beansprucht den
  Sieg, wenn sein Gegner lange genug weg ist. Seine Worte, im Chat der Spieler zu Beginn und am Ende gesagt, wählen Sie
  (leer: nichts gesagt). Eine Engine, die nicht startet oder stehen bleibt, gibt die Partie auf (bricht sie ab, bevor
  beide Seiten gezogen haben), und die Karte sagt, warum.
- **Online schalten** (Enter) öffnet den eigenen Ereignisstrom des Bots (Lichess hält einen pro Token): Die
  Herausforderungen kommen und werden sofort nach seinen Regeln beantwortet. Online zeigt die Karte den Tag des Bots
  (gewonnene, remis gespielte und verlorene Partien, abgelehnte Herausforderungen), seine Partie auf einem kleinen Brett
  mit der Bewertung der Engine, *Aufs Brett*, seine letzten Partien und die abgelehnten Herausforderungen, *Seine Seite
  auf lichess.org* und **Offline schalten**: keine neue Herausforderung, die laufende Partie geht bis zu ihrem Ende
  weiter, dann schließt sich der Strom. Eine Fernpartie wartet auf Lichess, solange der Bot offline ist; sie kommt
  zurück, wenn der Bot wieder online ist. Der Bot spielt nur, solange RookStudio offen ist: Das Schließen von RookStudio
  während einer seiner Live-Partien fragt zuerst nach (*Bleiben* · Esc, *Offline schalten*, *Trotzdem schließen*), da
  die Partie auf Zeit verloren ginge.
- **Seine Partie auf dem Brett**: Zug für Zug verfolgt, die Seite des Bots unten, die Wertungen und Uhren der Spieler in
  ihren Streifen, und über der Spalte seine Karte: was die Partie ist, wer am Zug ist, die Suche der Engine (ihre
  Bewertung, Tiefe und erwartete Linie: ihre eigene, da sie die Partie spielt), *Auf lichess.org öffnen*, *Für ihn
  aufgeben…* (ein zweiter Klick) und *Offline schalten*. Die Züge auf dem Brett gehören allein dem Bot. Am Ende kommt
  die Partie in die Datenbank *Lichess · sein Name*, die angelegt wird, wenn sie fehlt.
- **Wo er erscheint**: Online erscheint der Bot dort, wo das Laufende erscheint: auf der Startseite unter *Laufend* und
  auf der Seite Turniere, mit seiner Partie, *Aufs Brett*, *Seine Karte* und *Offline schalten*.
- **Das Turnier zuerst**: Eine Herausforderung wird mit *später* abgelehnt, solange ein auf diesem Computer spielendes
  Turnier die Kerne braucht, die die Engine des Bots nähme. Eine Partie des Bots, die schon läuft, wenn ein Turnier
  beginnt, geht bis zu ihrem Ende weiter, die Threads ihrer Engine zum Kernbudget gezählt wie die der Engines der Seite
  Brett; währenddessen wird keine neue Herausforderung angenommen.
- **Fairplay**: Die Partien des Bots sind nicht Ihre, und sie sperren Ihre Hilfsmittel nicht. Während Ihrer eigenen
  Live-Partie auf Lichess wird die Suche des Bots weder auf seiner Karte noch auf dem Brett gezeigt (die Karte sagt,
  warum); seine Partien gehen weiter.
- **Den Bot trennen…** (ein zweiter Klick) widerruft sein Token bei Lichess und löscht es hier; das Konto bleibt ein
  Bot.
- Was den Computer verlässt: die Züge der Engine, seine Worte im Chat, seine Antworten auf die Herausforderungen, mit
  dem Token des Bots; nichts von Ihrem Konto. Sein Profil (Name, Beschreibung) wird auf lichess.org eingestellt. Seine
  Wahl und seine letzten Partien werden in `bot/bot.json` im Profil aufbewahrt.

Die Befehlspalette hat *Den Lichess-Bot online schalten*, *Den Lichess-Bot offline schalten*, *Die Partie des
Lichess-Bots auf dem Brett* und *Die Karte des Lichess-Bots*, und auf der Seite Engines *… zum Lichess-Bot machen…*.

### Ihre Engine auf lichess.org
<!-- en: your-engine-on-lichessorg 6bee0124 -->

Die Karte einer Engine hat eine Zeile **Auf lichess.org, für die Analyse**: *Lichess anbieten…* bietet die Engine dem
Analysebrett von lichess.org an, über die API für externe Engines von Lichess. Sie rechnet hier, auf Ihrem Computer, und
ihre Varianten erscheinen dort, nur für Ihr Konto, im Engine-Menü des Analysebretts, solange RookStudio offen ist. Die
API von Lichess dafür ist noch im Alpha-Stadium.

- **Als was sie angeboten wird**: ihr Name bei Lichess (3 bis 200 Zeichen; *Gaia 4.4.4 (RookStudio)* als Vorgabe), die
  Maschine (dieser Computer oder eine entfernte Maschine aus Einstellungen > Maschinen, auf der die Engine ihren Pfad
  hat, per SSH, mit eigenen Threads), die Threads höchstens (Lichess verlangt für jede Anfrage 1 bis so viele) und der
  Speicher höchstens. Lichess lässt eine solche Engine für jede Partie im Chess960-Modus (`UCI_Chess960`) laufen: Eine
  Engine ohne ihn kann nicht angeboten werden, und ihre Zeile sagt es statt *Lichess anbieten…*.
- **Beim ersten Mal** fragt Lichess nach zwei weiteren Berechtigungen, `engine:read` und `engine:write` (um eine Engine
  für Ihr Konto zu registrieren, sie zu lesen, sie zurückzuziehen): *Auf Lichess erlauben…* (Enter) öffnet die Seite von
  Lichess; Ihr Konto bleibt verknüpft, und das Token, das sie ersetzt, wird widerrufen. Ohne verknüpftes Konto sagt es
  die Karte, mit *Konto verknüpfen…*.
- **Dann, ohne weitere Fragen**, registriert RookStudio die Engine bei Ihrem Konto (eine Anfrage, mit Ihrem Token) und
  ein hier gezogenes Geheimnis, das Lichess nie wieder zeigt; RookStudio bewahrt es in der Datei `lichess-engines.json`
  des Profils auf, nur für Sie lesbar, und zeigt oder protokolliert es nie. Danach wartet es bei engine.lichess.ovh nur
  mit diesem Geheimnis auf Arbeit, ohne Ihr Token: ein langes Warten, erneuert, solange der Dienst läuft. Fragt Ihr
  Analysebrett, kommt eine Anfrage mit der Stellung (eine Ausgangsstellung und Züge), den Threads, dem Speicher, 1 bis 5
  Varianten und einer Zeit, einer Tiefe oder Knoten: Die Engine wird eingestellt (der Chess960-Modus, `UCI_AnalyseMode`,
  wenn sie ihn hat, ihre Optionen aus der Bibliothek), und ihre Varianten (Tiefe, MultiPV, Bewertung, Knoten, Zeit, PV)
  gehen an Lichess, sobald sie sie findet, dann ihr bester Zug. Wenn Sie weiterziehen, schließt Lichess die Anfrage, und
  die Engine hält an.
- **In Betrieb** zeigt die Karte die Anfrage, die gerade beantwortet wird (ihre Varianten, Threads, Speicher, Tiefe und
  Geschwindigkeit), die Anfragen und Analyseminuten von heute, die angefragte Stellung mit dem besten Zug der Engine,
  *Analysebrett von Lichess öffnen* und **Dienst beenden**. Die Seite Lichess listet die angebotenen Engines auf (*Ihre
  Engines auf lichess.org*); die Startseite (unter *Laufend*) und die Seite Turniere zeigen die, die in Betrieb sind,
  und der Balken der Kerne ihre Threads.
- **Das Turnier zuerst**: Der Dienst nimmt nur die Threads, die die auf seiner Maschine laufenden Turniere frei lassen
  (die Kerne aus den Einstellungen), auch die Partie des Lichess-Bots geht vor (siehe [Ein
  Lichess-Bot](#ein-lichess-bot)); bleibt keiner übrig, pausiert er und sagt es, die Anfragen von Lichess warten. Eine
  laufende Anfrage wird abgebrochen, wenn ein Turnier ihre Threads braucht.
- **Fairplay**: Während Ihrer eigenen Live-Partie auf Lichess pausiert der Dienst bis zum Ende der Partie (die Anfragen
  bleiben unbeantwortet) und macht dann von selbst weiter. Die Stellungen Ihrer Fernpartien werden nie analysiert: Eine
  Anfrage zu einer von ihnen, zu einer Variante durch sie hindurch oder zu einem Zug davor (verglichen nach den Steinen
  und der Seite am Zug, wie es die Sperre aus [Fairplay](#fairplay) tut) erhält eine leere Antwort. Lichess selbst
  bietet eine externe Engine nur auf seinen Analyseseiten an, nie während einer Partie.
- **Dienst beenden**: RookStudio wartet nicht mehr auf Arbeit; die Engine bleibt bei Lichess registriert, ohne zu
  antworten; *Fortsetzen* (Enter) bedient sie wieder. *Ändern…* registriert sie neu, mit einem anderen Namen, einer
  anderen Maschine oder anderen Grenzen. **Von Lichess zurückziehen** löscht die Registrierung (eine Anfrage), und ihr
  Geheimnis wird nicht mehr verwendet; *Lichess anbieten…* erstellt sie neu. Ist RookStudio geschlossen, bleibt die
  Engine in der Liste von Lichess, ohne zu antworten; beim nächsten Start macht der Dienst weiter, wenn er beim
  Schließen in Betrieb war.
- **Wenn etwas schiefgeht**: Lehnt Lichess das Geheimnis ab (401: Die Registrierung wurde auf lichess.org
  zurückgezogen, oder das Geheimnis hat sich geändert), stoppt der Dienst, mit *Neu registrieren (ein neues
  Geheimnis)*; eine Antwort von Lichess, die RookStudio nicht liest (die API ist im Alpha-Stadium), stoppt ihn, statt
  falsch zu antworten, und sagt es, mit *Nachsehen, ob eine Version von RookStudio ihr folgt*; offline wartet der
  Dienst auf das Netz und macht von selbst weiter (nach zu vielen Anfragen nach der Minute von Lichess).
- Was den Computer verlässt: bei der Registrierung der Name, die Grenzen und das Geheimnis, mit Ihrem Token; danach die
  Varianten der Engine für die Stellungen, die Lichess schickt. Diese Stellungen kommen aus Ihrem eigenen Browser, über
  Lichess, das die Varianten sieht. Sonst nichts von Ihrem Computer.

Die Befehlspalette hat *… lichess.org anbieten…* auf der Seite Engines, *Den Dienst von … auf lichess.org beenden* und
*Den Dienst von … auf lichess.org fortsetzen*.

## Bücher
<!-- en: books 7b74b24e -->

**Hinzufügen…** nimmt ein Eröffnungsbuch (EPD, PGN oder Polyglot `.bin`) unter einem Namen auf, mit einer Beschreibung;
bei einem PGN-Buch die Zahl der übernommenen Halbzüge und *Varianten als eigene Linien* (siehe
[Eröffnungen](#eröffnungen)), bei einem Polyglot-Buch die Tiefe, bis zu der seinen Linien gefolgt wird. Der Abschnitt
*Eröffnungen* der Einrichtung bietet dann die Bücher der Bibliothek nach Namen an, mit ihrer Zahl an Eröffnungen (jede
andere Datei lässt sich weiterhin wählen). *Entfernen* nimmt ein Buch aus der Bibliothek und lässt die Datei unberührt.
Ein Polyglot-Buch der Bibliothek lässt sich von Hand bearbeiten und kann aus seinen Partien lernen (siehe [Ein Buch
bearbeiten und ein lernendes Buch](#ein-buch-bearbeiten-und-ein-lernendes-buch)).

### Ein Buch prüfen
<!-- en: checking-a-book 8d3b230e -->

Das gewählte Buch wird im Hintergrund gelesen, mit den eigenen Lesern von fastchess (seine Eröffnungen sind also
genau die, die ein Turnier spielt), und geprüft:

- **illegale Stellungen**: nicht genau ein König jeder Farbe, Bauern auf der ersten oder letzten Reihe, die Seite,
  die nicht am Zug ist, im Schach;
- **Duplikate**: dieselbe Stellung wie eine frühere Eröffnung, auch per Zugumstellung;
- **vertauschte Farben**: eine frühere Eröffnung mit getauschten Farben (ein Buch, das zweimal mit vertauschten Farben
  gespielt werden soll, braucht nicht beide);
- **bereits beendete Partien**: kein legaler Zug, oder nicht genug Material zum Mattsetzen.

fastchess lässt die Eröffnungen, deren Stellung sich nicht spielen lässt, aus einem Turnier weg (eine FEN- oder
EPD-Zeile ohne König oder sonst fehlerhaft, ein König, der geschlagen werden könnte, eine PGN-Partie mit ungültigem
FEN-Tag), mit einer Warnung pro Buch; sie werden hier als illegale Stellungen gezählt. Eine PGN-Partie, deren Züge sich
ab einer Stelle nicht mehr lesen lassen (ein fehlerhafter oder mehrdeutiger Zug), behält die Züge davor. Die Zeilen
eines PGN-Buchs, die mit `%` beginnen (Escape-Zeilen, die der PGN-Standard zu Kommentaren macht; die AVT-Bücher haben
welche), werden ignoriert, auch von den Turnieren, und die Seite Bücher zählt sie (*Zeilen, die mit % beginnen,
ignoriert*). Ein PGN-Buch, das ohne seine Varianten gelesen wird, zählt die, die ein Turnier nicht spielen würde
(*nicht gespielte Varianten*, und in wie vielen Partien); mit *Varianten als eigene Linien* gehören sie zu seinen
Eröffnungen und werden wie die anderen geprüft.

Seine Eröffnungen werden darunter aufgelistet, alle oder nur die mit einem Problem, durchsuchbar nach einem Teil einer
FEN oder nach Zügen (ein PGN-Buch zeigt seine Züge in SAN); ein Klick zeigt die Stellung auf einem Brett. *Für das
nächste Turnier verwenden* übernimmt es in die Einrichtung (mit seinen Varianten als eigenen Linien, falls angehakt,
und mit Chess960 bei einem Chess960-Buch). *Bereinigte Kopie
speichern…* schreibt ein EPD-Buch ohne die illegalen Stellungen, die Duplikate und die beendeten Partien (und, falls
angehakt, ohne die Stellungen mit vertauschten Farben) und fügt es zur Bibliothek hinzu. *Als Testsuite ausführen…*
öffnet ein EPD-Buch in **Suiten**.

### Bücher erstellen
<!-- en: creating-books b9c072ab -->

**Erstellen…** schreibt Bücher für die Bibliothek (auch in der Befehlspalette):

- *Chess324-Buch erzeugen*: Chess324 von Larry Kaufman. Die Könige und die Türme bleiben auf ihren üblichen Feldern,
  die Rochade ist also die übliche; Dame, Läufer und Springer jeder Seite werden auf die anderen Felder ihrer
  Grundreihe gemischt (die Linien b, c, d, f und g), die Läufer auf Feldern verschiedener Farbe. Das ergibt 18
  Aufstellungen pro Seite, die von Weiß und die von Schwarz unabhängig gewählt: *Alle 324 Stellungen…* oder *Nur die
  18 symmetrischen…*, bei denen die Figuren von Schwarz auf denselben Linien stehen wie die von Weiß. Es sind
  gewöhnliche Stellungen, in eine EPD-Datei geschrieben (angeboten neben den Büchern der Bibliothek oder in `books/` im
  Profil) und von jeder Engine spielbar, ohne Chess960.
- *Polyglot-Buch erstellen…*: ein Polyglot-Buch (`.bin`) aus den Partien einer PGN-Datei, so wie `make-book` von
  Polyglot es macht, mit der Umwandlung, die die PGN-Bücher der Teilnehmer zu Polyglot-Büchern macht. Sein Formular,
  das anstelle der Angaben zum Buch erscheint, erfasst die PGN-Datei (das in der Liste gewählte PGN-Buch, falls
  vorhanden), die
  **Tiefe** (die Halbzüge jeder Partie, die ins Buch eingehen), die **Mindestzahl an Partien**, die ein Zug in seiner
  Stellung braucht, um zu bleiben (`-min-game` von Polyglot; die anderen werden als zu selten gespielt weggelassen),
  die **Gewichte**, *Nach Punkten* (die Punkte der Seite, die den Zug gespielt hat: ein Sieg 2, ein Remis 1, eine
  Niederlage 0, wie Polyglot zählt; Partien ohne Ergebnis werden weggelassen, ebenso ein Zug, dessen Partien alle
  verloren wurden) oder *Nach Anzahl* (die Zahl der Partien, die ihn spielen), und, falls angehakt, eine **Wertung**:
  Nur die Züge eines Spielers mit mindestens dieser Wertung zählen, nach dem Tag `WhiteElo` oder `BlackElo` der Partie
  (ein Spieler ohne diesen Tag wird weggelassen). *Erzeugen…* fragt, wohin das Buch geschrieben werden soll
  (standardmäßig neben die PGN-Datei), und liest dann die Partien im Hintergrund, mit seinem Fortschritt und
  *Abbrechen*, neben dem Formular und am Ende der Liste; das Buch, nach Schlüssel sortiert, wie das Format es
  verlangt, wird dann zur Bibliothek hinzugefügt, seine Optionen in seiner Beschreibung. Die Konsole sagt, wie viele
  Partien eingegangen sind, wie viele die Optionen weggelassen haben und wie viele nicht gelesen werden konnten.

### Bücher aus den benannten Eröffnungen
<!-- en: books-from-the-named-openings df5656f9 -->

*Aus den benannten Eröffnungen von Lichess…* in **Erstellen…** erstellt ein Buch mit Startstellungen aus der Tabelle der
benannten Eröffnungen von Lichess, die schon im Programm enthalten ist (chess-openings, CC0): Nichts wird
heruntergeladen. Sein Formular, das anstelle der Angaben zum Buch erscheint, erfasst die **Familien** (A
Flankeneröffnungen, B halboffene Spiele, C offene Spiele, D geschlossene Spiele, E indische Verteidigungen), die
**Längen** der übernommenen Varianten in Halbzügen (anfangs 8 bis 16), *Eine Stellung pro benannter Variante* (mehrere
Varianten teilen sich einen Namen) und die **Anzahl** der Stellungen, gleichmäßig über die ECO-Codes verteilt, wenn mehr
in Frage kommen. Es sagt, wie viele Stellungen und Eröffnungen es enthalten würde; *Buch erstellen…* fragt, wohin die
EPD-Datei geschrieben werden soll, jede Stellung mit ihrer Zugnummer (`hmvc`, `fmvn`) und ihrer Eröffnung als `c0`, und
fügt sie zur Bibliothek hinzu.

### Bücher aus den bewerteten Stellungen
<!-- en: books-from-the-evaluated-positions 82dd002c -->

*Aus den bewerteten Stellungen von Lichess…* in **Erstellen…** erstellt ein Buch aus den Stellungen, die die Spieler von
Lichess analysiert hatten: denen der Varianten der benannten Eröffnungen und denen, die einen Zug davon abweichen, jede
mit ihrer Bewertung und deren Tiefe. Diese stammen aus der Bewertungsdatenbank von Lichess (CC0, 22,5 GB und 418
Millionen Stellungen): Die Größe wird bei database.lichess.org abgefragt und genannt, bevor irgendetwas heruntergeladen
wird; *Herunterladen und lesen* liest sie, während sie ankommt, und behält nur die gefundenen Stellungen (ein paar
Megabyte, im Profil), nicht die Datei. *Eine schon heruntergeladene Datei lesen…* liest stattdessen eine
`lichess_db_eval.jsonl.zst` von der Festplatte. Außer der Anfrage nach der Datei verlässt nichts den Computer. Das Lesen
zeigt, wie viel gelesen und behalten ist; *Abbrechen*, eine Netzunterbrechung oder das geschlossene Programm behält, was
gelesen wurde, und *Fortsetzen* macht dort weiter (eine seither auf dem Server geänderte Datei wird von vorn gelesen).

Einmal gelesen, erfasst das Formular die behaltene **Bewertung**, für Weiß (anfangs +0.30 bis +0.80), die **Tiefe**
mindestens (30), die **Halbzüge** ab dem Anfang (8 bis 16), *Eine Stellung pro benannter Variante* (zuerst die auf der
Linie der Variante, dann die mit der tiefsten Bewertung, dann die der Mitte des Fensters nächste) und die **Anzahl** der
Stellungen, gleichmäßig über die ECO-Codes verteilt, wenn mehr in Frage kommen. Es sagt, wie viele Stellungen und
Eröffnungen es enthalten würde, und ihre mittlere Bewertung; *Buch erstellen…* schreibt die EPD-Datei, jede Stellung mit
ihrer Zugnummer, ihrer Bewertung für die Seite am Zug und deren Tiefe (`ce`, `acd`) und ihrer Eröffnung (`c0`), und fügt
sie zur Bibliothek hinzu. *Neu einlesen* liest die Datenbank erneut, für ihre neueren Bewertungen.

### Ein Buch bearbeiten und ein lernendes Buch
<!-- en: editing-a-book-and-a-book-that-learns 85b7e316 -->

Ein Polyglot-Buch der Bibliothek lässt sich von Hand ändern. *Bearbeiten…*, in seinen Details, öffnet **Bücher › NAME ›
Bearbeiten** an deren Stelle (auch Strg+K *Das Buch bearbeiten…*, für das in der Bibliothek gewählte Buch oder für das
Buch, das der Tab Baum der Seite Brett zeigt, bei dessen Stellung; die rechte Maustaste auf dem Namen eines Buchs unter
den Quellen des Tabs Baum bietet ebenfalls *Dieses Buch bearbeiten…*).

Links zeigt ein Brett die Stellung und darunter die Variante, die dorthin führt: ← und → bewegen sich auf ihr entlang,
die Rücktaste geht zurück, ein Klick auf einen Zug geht dorthin. Ein auf dem Brett gespielter Zug geht zur Stellung
danach und wird dem Buch hinzugefügt, wenn das Buch ihn nicht hat.

*Die Züge des Buchs hier* listet die Züge der Stellung auf, auch die ohne Gewicht:

- **Gewicht**: wie oft eine Engine den Zug gegenüber den anderen spielt (andere Programme nennen es Priorität oder Wert
  des Zugs), 0 bis 65.535. Ein Klick darauf, oder Ziffern, getippt, während sein Zug gewählt ist, dann Enter, geben ihm
  ein neues Gewicht.
- **Anteil**: der Anteil seines Gewichts an dem der Stellung, also wie oft eine Engine ihn auswählt.
- **Partien**: die Partien Ihrer Datenbanken mit einem Eröffnungsbaum, die ihn spielen, so wie der Tab Baum sie zählt.
- **Hauptzug** (M) gibt dem Zug das doppelte Gewicht des nächsten, sodass eine Engine ihn am meisten spielt. **Nie**
  (N) setzt es auf 0: Eine Engine spielt ihn nicht mehr, und er bleibt zur Referenz im Buch.
- **+ ein Zug**, unter der Liste (die Taste + springt dorthin), fügt einen in SAN getippten Zug hinzu, mit dem kleinsten
  Gewicht der anderen Züge der Stellung.

↑ und ↓ wählen einen Zug, Enter geht hinein, Entf entfernt seinen Zweig, Esc geht zurück zu den Details des Buchs.

Unter der Liste:

- *+ Die Variante vom Brett* fügt jeden Zug der Partie auf dem Brett hinzu, der dem Buch fehlt, für beide Seiten, jeden
  mit dem kleinsten Gewicht der anderen Züge seiner Stellung (1, wenn sie keine hat).
- *Diesen Zweig entfernen* entfernt den gewählten Zug und jede Stellung, die nur über ihn erreicht wird. Eine Stellung,
  die eine andere Variante des Buchs erreicht, bleibt.
- *Ausdünnen…* öffnet ein Formular: Die Züge mit einem Gewicht unter einer Zahl, oder in weniger Partien Ihrer
  Datenbanken gespielt als eine Zahl, gehen mit jeder Stellung, die nur über sie erreicht wird. Die auf Nie gesetzten
  Züge bleiben, denn sie werden absichtlich behalten. *Zählen, was es entfernt* sagt, wie viele Einträge und Stellungen
  wegfallen würden, bevor *Ausdünnen* es tut.
- *Zusammenführen…* öffnet ein Formular: die Partien einer PGN-Datei oder einer Ihrer Datenbanken, bis zu einer Tiefe,
  die von genug Partien gespielten Züge, nach Anzahl oder nach Punkten gewichtet, wie *Polyglot-Buch erstellen…* sie
  gewichtet; oder ein anderes Polyglot-Buch der Bibliothek. Ein Zug, der in beiden Büchern vorkommt, wiegt die Summe
  seiner beiden Gewichte (höchstens 65.535); die anderen kommen mit ihrem eigenen. *Zählen, was es hinzufügt* sagt, wie
  viele Züge es hinzufügt und neu gewichtet, bevor *Zusammenführen* es tut.

Nichts wird sofort gespeichert. Jede Änderung wartet in der Liste der zu speichernden Änderungen, unter den Knöpfen;
Strg+Z (*Die letzte rückgängig machen*) nimmt die letzte zurück, ein Ausdünnen oder ein Zusammenführen als Ganzes.
Strg+S (*Das Buch speichern*) speichert das Buch mit ihnen; das Buch, wie es war, wird daneben aufbewahrt, als
`NAME.bin.1`, und *Zurück zur vorigen Version* setzt es wieder an seine Stelle (das ersetzte wird dann seinerseits als
`NAME.bin.1` aufbewahrt). Die nicht gespeicherten Änderungen warten, solange RookStudio läuft: Das Verlassen des Editors
behält sie, und die Bibliothek markiert das Buch mit einem Stift. Ein Buch, das ein laufendes Turnier benutzt, als
eigenes Buch eines Teilnehmers oder als seine Eröffnungen, oder das die Partie gegen die Engine auf der Seite Spielen
benutzt, wird nicht gespeichert, solange sie spielen: Strg+S sagt es, und das Buch wird gespeichert, sobald sie enden.

**Ein lernendes Buch.** Angehakt (*Es lernt aus seinen Partien*, in den Details des Buchs und neben dem Editor), lernt
ein Polyglot-Buch aus den Partien, die es als eigenes Buch eines Turnierteilnehmers oder als Eröffnungen der Engine auf
der Seite Spielen spielt; andere Programme nennen es ein Lernbuch. Nach jeder Partie verliert jeder Zug, den es gespielt
hat, 10 % seines Gewichts bei einer Niederlage und 2 % bei einem Remis und gewinnt 5 % bei einem Sieg; ein Zug fällt nie
unter 1, und ein auf Nie gesetzter Zug bleibt bei 0. Ein kleines Gewicht behält seinen Bruchteil, damit auch es lernt.
Was es gelernt hat, wird getrennt vom Buch aufbewahrt, im Profil (`book-learning/`), und anstelle der eigenen Gewichte
des Buchs gespielt, wo immer RookStudio es spielt: Die Buchdatei selbst wird durch das Lernen nie neu geschrieben. Der
Editor zeigt das gelernte Gewicht in der Spalte *Gewicht*, das eigene des Buchs in ihrem Tooltip, und listet Zug für Zug
auf, was es gelernt hat („4.Nf3: 165 → 150, 3 Niederlagen“), die größten Änderungen zuerst. Ein von Hand geändertes
Gewicht ersetzt, was bei diesem Zug gelernt wurde. *Vergessen, was es gelernt hat* gibt dem Buch seine eigenen Gewichte
zurück; Strg+Z macht es rückgängig, solange die Seite offen ist.

Ein Turnier lernt mit den Büchern, die bei seiner Erstellung angehakt waren. Ein nicht angehaktes Buch, das Buch eines
Schnelltests und die Eröffnungen eines Turniers bleiben, wie sie sind; ein auf einem anderen Computer gespieltes Turnier
lehrt das Buch nichts. Nichts verlässt den Computer.

CTG-Bücher bleiben schreibgeschützt: *Für Engines: ein Polyglot-Buch erstellen…*, in ihren Details, liefert eine
Polyglot-Kopie, die sich bearbeiten lässt.

### CTG-Bücher
<!-- en: ctg-books 38d39a96 -->

**Hinzufügen…** nimmt auch ein Buch im Format CTG auf: eine `.ctg` mit
ihrer `.ctb` und ihrer `.cto` daneben, eine beliebige der drei gewählt. Es wird nur gelesen, nie geschrieben. Seine
Seite sagt, wie viele Stellungen und Züge es enthält und wie viele Züge sein Autor grün (zu spielen) und rot (zu
vermeiden) markiert hat. Für jede Stellung hat das Buch seine Züge, jeden mit seinem Symbol (!, ?, !?, einziger Zug…),
seiner Farbe, der Bewertung der Stellung, zu der er führt, und den Partien dahinter: wie viele, wie sie ausgingen, die
Wertungen der Spieler.

*Im Baum öffnen* zeigt es im Tab *Baum* der Seite Brett, unter den Quellen: die Züge der gezeigten Stellung mit ihren
Partien, der Punktzahl, der mittleren Wertung der Spieler, die sie gespielt haben, und der Performance, und eine Spalte
*Buch* mit ihrer Farbe und ihrem Symbol. Grüne Züge kommen zuerst; rote bleiben in der Liste, ausgegraut. Die Jahre und
die Referenzpartien stammen aus den Datenbanken, nicht aus dem Buch.

fastchess liest keine CTG-Bücher. *Für Engines: ein Polyglot-Buch erstellen…* schreibt eine Polyglot-Kopie (`.bin`) und
fügt sie zur Bibliothek hinzu, für die *Eröffnungen* der Einrichtung und die eigenen Bücher der Teilnehmer: Seine roten
Züge werden ausgelassen, und jeder Zug wird mit den Punkten gewichtet, die seine Partien geholt haben (zwei für einen
Sieg, einer für ein Remis), doppelt so viel für einen grünen Zug; ein Zug, der nichts gepunktet hat, wird ausgelassen.
*Buch prüfen* folgt seinen Varianten ab der Ausgangsstellung und sagt, wie viele der Stellungen des Buchs es erreicht
hat und ob sich ein Zug nicht lesen ließ. Nichts verlässt den Computer.

## Brett
<!-- en: board 0bbd00c9 -->

Die Seite Brett zeigt eine Partie oder eine Stellung, von irgendwoher: **A** auf einem beliebigen Brett des Programms
(eine Partie des Mosaiks im Tab *Live* oder die verfolgte, das Brett des Tabs *Partien*, des Tabs *Eröffnungen*, einer
Eröffnung eines Buchs) öffnet seine Stellung hier und analysiert sie; auf der Seite Brett startet und beendet A die
Analyse. *Zurück zum Turnier* (oder *Zurück*) kehrt zu der Seite zurück, von der aus sie geöffnet wurde. Das Brett der
Seite kann in 3D gezeichnet werden: siehe [Das 3D-Brett](#das-3d-brett).

Das Brett steht links, mit den Spielern darüber und darunter; rechts, von oben nach unten, die Analyse, die Züge (mit
der Tabelle der Züge, der Auswertung der Partie und den Partien der Datei in Tabs) und die Partiegrafik. Der
Untertitel der Seite sagt, was für eine Partie es ist: ihre Veranstaltung und Runde, ihr Ergebnis, ihre Bedenkzeit,
ihr ECO-Code und ihre Eröffnung, und wie sie endete.

Ein Zug wird mit der Maus auf dem Brett gespielt: ein Klick auf die Figur, dann einer auf ihr Feld, oder die Figur
dorthin gezogen. Während sie gezogen wird, folgt sie dem Zeiger, und das Feld, auf dem sie landen würde, ist getönt;
woanders losgelassen, kehrt sie zurück, weiterhin aufgenommen, um mit einem Klick gezogen zu werden. Auf dem 3D-Brett
folgt ein durchscheinendes Abbild der Figur dem Zeiger, über dem Brett schwebend und hinter den Figuren vor ihm vorbei,
während das Bild bleibt, wie es ist; die Figur selbst bewegt sich, wenn sie losgelassen wird.

### Eine Stellung öffnen, einfügen und aufbauen
<!-- en: opening-pasting-and-setting-up-a-position 75b3ca00 -->

- **PGN öffnen…** liest eine beliebige PGN-Datei (eine Datei lässt sich auch auf das Fenster ziehen), im Hintergrund mit
  einem Fortschrittsbalken: Eine Datei mit Millionen Partien braucht ein paar Sekunden, und ihre Partien werden in einem
  Tab neben den Zügen aufgelistet, gefiltert nach dem Eingetippten (jedes Wort, gefunden in den Spielern, der
  Veranstaltung, dem Ort, dem Datum, der Runde, der Eröffnung, dem ECO-Code oder dem Ergebnis). Ein Klick zeigt eine
  Partie. Die Bewertungen ihrer Züge zeichnen die Grafik: Gelesen werden die Kommentare von cutechess und fastchess
  (`{+0.35/18 1.2s}`) und das `[%eval 0.35]` von lichess und ChessBase (aus der Sicht von Weiß, `#-3` für ein Matt),
  ebenso die Uhren von `[%clk 0:01:23]`. Die Varianten bleiben erhalten (siehe [Varianten](#varianten)). Eine Partie,
  deren FEN-Tag sich nicht spielen lässt, wird abgelehnt, und die Züge einer Partie enden beim ersten, der sich nicht
  lesen lässt.
- **Einfügen** (Strg+V auf der Seite) liest die Zwischenablage: eine FEN oder die vier Felder einer EPD-Zeile; ein PGN
  mit einer oder mehreren Partien (aufgelistet wie die einer Datei); eine Zugliste ab der Ausgangsstellung, in SAN mit
  oder ohne Zugnummern (`1. e4 e5 2. Nf3`) oder in UCI (`e2e4 e7e5`). Eine Stellung, die sich nicht spielen lässt,
  wird mit dem Grund abgelehnt (ein fehlender König, ein Bauer auf der ersten Reihe, die Seite, die nicht am Zug ist,
  im Schach). Rochaderechte, deren König oder Turm nicht auf seinem üblichen Feld steht, oder die als Linien
  geschrieben sind (`HAha`), machen sie zu einer Chess960-Stellung. Auch eine Datei `.fen` oder `.epd` lässt sich auf
  das Fenster ziehen.
- **Stellung bearbeiten** baut eine Stellung auf dem Brett auf: Ein Klick setzt die gewählte Figur (ein zweiter Klick
  entfernt sie), ein Rechtsklick entfernt sie; dazu die Seite am Zug, die Zugnummer, die Rochaderechte (nur angeboten,
  wenn König und Turm stehen, wo sie stehen müssen), das En-passant-Feld (nur hinter einem Bauern, der gerade zwei
  Felder gezogen ist) und Chess960. Die FEN darunter folgt dem Brett, und eine dort eingetippte FEN stellt es ein.
  *Fertig* wird angeboten, sobald sich die Stellung spielen lässt, und bringt sie auf das Brett.
- **Eine Partie einer Variante** (ihr Tag `Variant` eine der sieben von Lichess) oder eine FEN, die nur eine Variante
  schreibt, öffnet sich nach ihren Regeln in einer Ansicht fürs Studium: siehe [Schachvarianten](#schachvarianten).
- *PGN kopieren* (rechts von den Tabs der Züge) kopiert die gezeigte Partie mit ihren Tags, ihren Zügen (die
  Bewertungen der Engines als Kommentare, wenn sie welche hat) und ihren Varianten. Strg+S oder *Partie als PGN
  speichern…* in der Befehlspalette schreibt dasselbe in eine Datei. Die Kommentare, Symbole ($1 oder !?), Pfeile und
  farbigen Felder, Uhren und Bewertungen einer geöffneten PGN-Datei bleiben erhalten und werden so zurückgeschrieben,
  wie sie gelesen wurden.
- **Das Brett**: Die Knöpfe darunter und ← → Pos1 Ende gehen durch die Züge, und F (oder der letzte Knopf) dreht es
  um; ein Klick auf eine Figur und auf ein Feld spielt einen Zug (ein Bauer, der umwandelt, fragt nach seiner Figur).
  *FEN kopieren* kopiert die Stellung.

### Die Spieler
<!-- en: the-players 1f4f551f -->

Über und unter dem Brett, wenn die Partie Spieler hat: der Name jedes Spielers, die Bewertung seines letzten Zugs
durch seine Engine (die Bewertung aus der Sicht von Weiß und die Tiefe, als Chip), der Zug, den er gespielt hat, und
die Zeit, die er dafür gebraucht hat, oder *am Zug*, und rechts seine Uhr nach seinem letzten Zug, umrahmt, solange er
am Zug ist. Die Uhren sind die der `[%clk]` der Züge, wenn die Partie sie hat; sonst werden sie aus ihrem Tag
`TimeControl` (`300+2`, `10+0.1`: Sekunden und Inkrement) und der Zeit jedes Zugs rekonstruiert, wobei Buchzüge keine
Zeit verbrauchen.

### Die Analyse
<!-- en: the-analysis 84f8b79a -->

Eine Engine der Bibliothek durchsucht die gezeigte Stellung und folgt dem Brett (die Partie einer Variante durch eine
Engine, die die Variante kennt: siehe [Schachvarianten](#schachvarianten)). Die Karte zeigt ihre Engine, dann einen
Knopf mit ihren *Threads*, ihrem *Hash* (0: der eigene der Engine) und ihren *Linien* (MultiPV), den ein Klick öffnet:
die Einstellungen der Analyse selbst, die für das nächste Mal erhalten bleiben und weder die Engine der Bibliothek
noch irgendein Turnier ändern (die übrigen Optionswerte der Bibliothek werden so gesendet, wie eine Partie sie
sendet). Rechts die Threads, die die Seite Brett von denen der Maschine belegt, in der Warnfarbe, während ein Turnier
läuft (ihr Tooltip sagt, wie viele Threads die Partien des Turniers belegen: Die Analyse konkurriert mit ihnen). Im
Bereich Engines beginnt die Karte mit *Analysieren* (A); im Bereich Schach steht dieser Knopf bei den Werkzeugen der
Seite.

Die Suche erscheint als Kacheln (Tiefe und seldepth, Knoten, Geschwindigkeit, Zeit, Tablebase-Treffer, wie voll der
Hash ist), dazu die Gewinn-, Remis- und Verlustchancen, wenn die Engine sie angibt (`UCI_ShowWDL`), und jede Linie:
ihre Bewertung (aus der Sicht von Weiß, die beste hervorgehoben), ihre Tiefe und ihre Züge auf zwei Zeilen, mit
Figurinen (siehe [Darstellung](#darstellung)). Steht die Maus über einem Zug einer Linie, zeigt das Brett die
Stellung danach, umrahmt; ein Klick spielt die Linie bis zu diesem Zug. Der erste Zug jeder Linie wird als Pfeil
gezeichnet, der beste dunkler (**Einstellungen** > *Darstellung* > *Die Pfeile der Analyse auf der Seite Brett*
blendet sie aus; die Linien zeigen die Züge weiterhin).

**Drohung** (X) lässt einen weiteren Prozess der Engine die Stellung mit übergebenem Zugrecht durchsuchen: den besten
Zug des Gegners, dürfte er noch einmal ziehen, als roter Pfeil gezeichnet und unter die Linien geschrieben (keiner,
solange die Seite am Zug im Schach steht).

Die Analyse wartet, während eine andere Seite gezeigt wird, und geht weiter, wenn die Seite Brett wiederkommt; *Analyse
beenden* (oder A) beendet sie, und ein Punkt auf dem Knopf *Brett* der Leiste zeigt an, dass sie läuft. Die Engine der
Analyse ist keiner der Prozesse des Turniers: Das Ende eines Turniers beendet sie nicht. Nach dem Beenden bleibt die
Engine für die nächste Suche gestartet, mit ihrer Hashtabelle (und dem GPU-Speicher einer Netz-Engine): Der
Ein/Aus-Knopf neben der Engine, *Engine entladen* (auch in der Befehlspalette), beendet sie und die der Drohung.

### Eine ganze Partie analysieren
<!-- en: analysing-a-whole-game 1d1efe43 -->

**Partie analysieren** (G, in der Kopfzeile der Grafik; im Bereich Schach auch bei den Werkzeugen der Seite) lässt die
Analyse-Engine (ihre Threads und ihr Hash, eine Linie) jede Stellung der Partie im Hintergrund durchsuchen, zuerst je
20 ms, dann bei jedem Durchgang erneut viermal so lange (80 ms, 0,3 s, 1,3 s, 5 s…), bis zu der Zeit, die mit dem
Pfeil neben dem Knopf oder in der Befehlspalette gewählt wird (0,3 s, 1,3 s, 5 s, 20 s pro Stellung oder *bis zum
Stoppen*): Die Grafik ist nach ein, zwei Sekunden da und wird mit jedem Durchgang schärfer. Die Stellungen werden von
der letzten zur ersten durchlaufen, sodass der Hash der Engine festhält, was nach einer Stellung kommt (gemessen: bei
gleicher Zeit etwa 16 % näher an langen Suchen als von der ersten zur letzten), die Stellung auf dem Brett zuerst. Die
Kopfzeile der Grafik nennt den Durchgang, die Zeit pro Stellung und den Fortschritt, und ein schmales Band unter ihrem
Zeitstreifen, was jede Stellung bekommen hat; *Stopp* (oder G) hält sie an.

Jeder Zug wird nach den Gewinnchancen beurteilt, die die ziehende Seite mit ihm verloren hat, aus den Bewertungen der
Analyse davor und danach (das Maß von lichess: 50 % bei 0.00, etwa 59 % bei +1.00): 10 verlorene Punkte sind eine
Ungenauigkeit (`?!`), 20 ein Fehler (`?`), 30 ein grober Fehler (`??`), markiert hinter dem Zug, auf der Grafik und
auf dem Brett; der Zug, den die Engine gespielt hätte, wird nie markiert. Ein Zug wird nach dem letzten vollständigen
Durchgang beurteilt; eine Markierung, die der letzte Durchgang geändert hat, ist hohl, bis der nächste sie bestätigt.
N und Umschalt+N (oder die Knöpfe neben der Navigation) gehen zum nächsten und zum vorherigen markierten Zug.

Jeder vollständige Durchgang wird mit der Partie aufbewahrt (in `analyses/` im Profil): Dieselbe Partie, von irgendwo
erneut geöffnet, zeigt die Analyse sofort, und G macht bei den erledigten Durchgängen weiter. Die Analyse läuft in
einem eigenen Thread mit einem eigenen Engine-Prozess, ihre Threads zählen zum Kern-Budget; die Analyse des Bretts (A)
pausiert sie, und wenn A eine Stellung der Partie länger durchsucht, als der Durchgang es tat, tritt ihr Wert an die
Stelle des Werts dieser Stellung.

**Mehrere Analysen**: *+ Engine* in der Legende der Grafik lässt eine weitere Engine der Bibliothek die Partie ebenfalls
analysieren, bei jedem Durchgang gleich lang. Jede Analyse hat ihre Farbe auf der Grafik und auf dem Brett (ihr bester
Zug als Pfeil, solange die Analyse des Bretts aus ist), ihre Zeile in *Dieser Zug* und ihre Genauigkeiten in der
Auswertung. Die Analysen gehen gemeinsam Durchgang für Durchgang vor, alle gleichzeitig, wenn die Kerne es erlauben,
sonst eine nach der anderen. Eine Analyse beurteilt die Züge (die erste; ein Rechtsklick auf eine andere in der Legende
macht sie zum Richter oder entfernt sie); eine Markierung ist hohl, wenn die Analysen den Zug nicht alle gleich
beurteilen. Gewinnchancen vergleichen Engines besser als Centipawns, die sich von einer Engine zur anderen
unterscheiden: Diese nehmen das WDL jeder Engine, wenn sie eines angibt.

### Die Partiegrafik
<!-- en: the-game-graph 14e02bad -->

Unter den Zügen die Grafik der Partie, dieselbe wie in *Live* und *Partien*:

- **Bewertung**: die beurteilende Analyse als weiße und schwarze Fläche (der Vorteil von Weiß über der Linie, der von
  Schwarz darunter), jede Engine, die gespielt hat, als Kurve in ihrer Farbe bei ihren eigenen Zügen, die anderen
  Analysen als gestrichelte Kurven; die markierten Züge auf der Kurve; Werte jenseits von ±6 am Rand entlang in der
  Warnfarbe gezeichnet. Ohne Analyse ist die Fläche der Mittelwert der Bewertungen der beiden Engines.
- Die Buchzüge schraffiert, die Phasen unter der Achse (die Eröffnung; das Mittelspiel ab der ersten Stellung mit
  höchstens 10 Figuren außer Königen und Bauern oder weniger als 4 auf einer Grundreihe; das Endspiel ab höchstens 6,
  wie lichess eine Partie einteilt), die Zone, die die Tablebases kennen, eingefärbt, die Zugnummern am unteren Rand.
- Unter der Achse die Zeit jedes Zugs: die von Weiß nach oben, die von Schwarz nach unten.

Die Tabs der Grafik: *Gewinnchancen* (aus dem WDL, wenn die Engines es angeben, sonst nach der Formel von lichess),
*S/R/N* (die Anteile, die die Engines gemeldet haben, die Siege von Weiß unten), *Zeit* (mit der Entscheidungszeit),
*Tiefe* (mit der seldepth), *Knoten*, *Geschwindigkeit*, *TB-Treffer*, *Übereinstimmung* (wie weit die Bewertungen der
beiden Spieler auseinanderliegen, jeder Zug gegen den vorherigen, und die der Analysen in jeder Stellung) und
*PV-Übereinstimmung* (wie viele Halbzüge der PV einer Engine wiederholen, was die der anderen vorhergesagt hat); die,
für die die Partie keine Werte hat, werden weggelassen, und die, die keinen Platz haben, kommen in das Menü `⋯`. Steht
die Maus darüber, nennt die Grafik den Zug und was jede Engine sagte; ein Klick oder ein Ziehen geht zu dem Zug. Ein
Klick auf eine Kurve in der Legende blendet sie aus oder ein; der Pfeil rechts klappt die Grafik ein.

### Dieser Zug
<!-- en: this-move 41d426ac -->

Unter den Zügen, zum gezeigten Zug: was die Engine, die ihn gespielt hat, sagte (ihre Bewertung, Tiefe und seldepth,
Zeit, Knoten, Geschwindigkeit, Tablebase-Treffer, so wie das PGN sie hat), die Linie, die sie danach erwartete, der
Befund jeder Analyse (der Anteil der verlorenen Gewinnchancen, das Urteil, der beste Zug und seine Bewertung), und mit
den Tablebases das Ergebnis nach dem Zug und ob der Zug das vorherige gehalten hat. *Zeigen* legt eine Linie auf das
Brett, ohne die Partie zu berühren: die Stellung danach, das Brett umrahmt, darüber geschrieben, was es ist. ← → Pos1
Ende und die Knöpfe unter dem Brett gehen dann durch die Linie; Esc, ein Klick auf das Brett oder auf einen Zug der
Partie holt die Partie zurück. Auf dem Brett ist das Urteil über den
Zug ein Abzeichen auf seinem Feld, und die Antwort, die seine Engine erwartete, ein gestrichelter Pfeil.

### Varianten
<!-- en: variations 9c7bf428 -->

Ein Zug, der auf dem Brett gespielt wird, wo die Partie anders weiterging, beginnt eine Variante: Die Partie bleibt,
wie sie war, mit ihren Analysen und ihrer Grafik. Die Züge zeigen die Varianten in Klammern nach dem Zug, den sie
ersetzen, verschachtelt und nummeriert; ein Klick auf einen Zug geht dorthin, und *Zurück zur Partie* kehrt zu der
Stellung zurück, an der die Variante abzweigt. Ein Rechtsklick auf einen Zug einer Variante stuft sie hoch (sie wird
zur Linie, von der sie abzweigt, deren Züge danach zur Variante werden), löscht sie samt den von ihr abzweigenden
oder kopiert sie. *PGN kopieren* schreibt die Varianten, und die einer geöffneten PGN-Datei werden gelesen, beliebig
tief verschachtelt, mit ihren Kommentaren und Symbolen (ein Zug, der sich nicht spielen lässt, beendet nur seine
Variante). Die Grafik, die Analysen und die Urteile gehören zur Partie; auf einer Variante markiert die Grafik,
wo sie die Partie verlässt. Auf dem Brett fürs Studium beginnt jede Variante auf einer eigenen Zeile, in der Farbe
ihrer Tiefe, und lässt sich zuklappen (siehe [Die Werkzeuge des Kommentators](#die-werkzeuge-des-kommentators)).
Andere Partien können zu Varianten dieser werden oder neben ihr gelesen werden: siehe [Partien zusammenführen und
vergleichen](#partien-zusammenführen-und-vergleichen).

### Die Züge, die Tabelle und die Auswertung
<!-- en: the-moves-the-table-and-the-review 7880f8d8 -->

**Züge** schreibt die Partie als fließenden Text: Figurinen (siehe [Darstellung](#darstellung)), die Buchzüge grau
und das Ende des Buchs markiert, die Urteile farbig, der aktuelle Zug umrahmt; steht die Maus über einem Zug, nennt
er, was seine Engine sagte, und sein Urteil. **Tabelle** listet jeden Zug mit der Bewertung seiner Engine (aus der
Sicht von Weiß), Tiefe und Zeit, einem Balken für die Zeit, die markierten Züge farbig.

**Auswertung**, sobald die Partie analysiert ist: für jede Seite ihre Genauigkeit (die von lichess: die jedes Zugs aus
den Gewinnchancen, die er verloren hat, wobei die Züge der scharfen Momente mehr zählen), ihre Ungenauigkeiten, Fehler
und groben Fehler, ihr durchschnittlicher Verlust in Centipawns, der Anteil ihrer Züge, die auch die Analyse spielen
würde, die durchschnittliche Tiefe und Zeit ihrer Engine; ihre Genauigkeit in der Eröffnung, im Mittelspiel und im
Endspiel; mit mehreren Analysen die Genauigkeiten, die jede angibt. Dann die Schlüsselmomente, jeder einen Klick
entfernt: der Wendepunkt (der Zug, der am meisten verloren hat, mit dem besten Zug), die anderen Fehler und groben
Fehler, die Stellen, an denen die beiden Engines zwei Züge in Folge um 1,5 Bauern oder mehr uneinig waren, der Beginn
des Endspiels und der der Tablebases. *Wer es zuerst sah* sagt für den Wendepunkt, bei welchem Zug jede Engine, die
gespielt hat, und jede Analyse der Seite, die gewinnt, zum ersten Mal einen Bauern oder mehr gab.
*PGN mit der Analyse kopieren* schreibt die Partie mit der Bewertung jeder Stellung (`[%eval]`), den Urteilen als NAGs
und, nach einem markierten Zug, der Linie, die die Analyse vorzog; *Als BBCode kopieren* liefert die Auswertung für ein
Forum.

### Tablebases auf der Seite Brett
<!-- en: tablebases-on-the-board-page 721b71dd -->

Mit den Syzygy-Ordnern der Einrichtung (*Abschätzung* > Tablebases) fragt die Seite Brett jede Stellung der Partie ab:
Die Grafik färbt die Zone ein, die die Tabellen kennen, *Dieser Zug* nennt das Ergebnis nach dem Zug und ob der Zug das
vorherige gehalten oder verdorben hat, und die Auswertung markiert, wo die Tabellen übernehmen. Jede Stellung wird
abgefragt, als wäre gerade ein Schlagzug oder ein Bauernzug gespielt worden, was genau ist, außer wo die 50-Züge-Regel
nahe ist. Die Tabellen sind die des Programmprozesses: Diese werden nicht abgefragt, während ein Turnier darin spielt.

### Eine Partie aus einer Stellung spielen
<!-- en: playing-a-game-from-a-position 8e660482 -->

**Eine Partie spielen…** spielt eine Partie aus der Stellung auf dem Brett zwischen zwei Engines der Bibliothek oder
zwischen Ihnen und einer davon (siehe *Mensch* weiter unten) (*Weiß* und *Schwarz*, `<->` tauscht sie samt ihren Uhren),
mit einer Uhr für jede (Minuten und ein Inkrement in Sekunden; *Für beide gleich* oder je eine eigene für Zeitvorgabe)
und, falls angehakt, eine zweite Partie mit vertauschten Farben. Die Engines werden mit den Optionswerten der Bibliothek
gestartet, eine WinBoard-Engine über den Adapter. Das Brett folgt der Partie, während sie gespielt wird (geht man in ihr
zurück, folgt es ihr nicht mehr, bis ihr Ende wieder erreicht ist oder *Zurück zum aktuellen Zug* angeklickt wird), mit
den Uhren, der Suche der Seite am Zug und *Stopp*, das die Partie ohne Ergebnis beendet. Eine Partie endet durch Matt,
Patt, ungenügendes Material, die 50-Züge-Regel, eine dreifache Wiederholung, einen illegalen Zug, eine Engine, die
stehen bleibt, oder durch Zeitverlust (mit 0,1 s Spielraum auf der Uhr, damit der Zug ankommt). Jede Partie wird an
ihrem Ende an eine PGN-Datei in `games/` im Profil angehängt (benannt nach dem Datum und den Engines, mit einem Tag
`Termination`), die *Partien öffnen* auf dem Brett auflistet.

Die Partien werden vom eigenen Engine-Client von RookStudio gespielt, unabhängig von jedem Turnier: Diese laufen,
während eines spielt, ohne es zu berühren. Deren Threads (die der größeren der beiden Engines, da sie abwechselnd
ziehen) zählen zum Kern-Budget; füllen die Partien der laufenden Turniere und die Analyse die Maschine schon aus, sagt
die Karte das und bietet *Trotzdem spielen* statt *Spielen* an. Die Analyse endet, wenn eine Partie beginnt, da sie mit
deren Engines konkurrieren würde.

Für mehr als zwei Partien macht **Ein Turnier aus dieser Stellung…** in derselben Karte die Stellung zu den
Eröffnungen des nächsten Turniers: Die Züge, die zu ihr führen, werden in ein PGN-Buch in `books/` im Profil
geschrieben, und die Seite Neues Turnier öffnet sich mit ihm unter *Eröffnungen*, in der Reihenfolge, und den beiden
Engines der Karte als A und B eines Matches. Jede Eröffnung wird zweimal gespielt, mit vertauschten Farben, so oft, wie
die Zahl der Partien des Turniers sagt. Wenn in der Partie und ihren Varianten Züge aus der Stellung gespielt werden
(die Kandidatenzüge einer Studie, auf dem Brett gespielt oder aus einer PGN gelesen), gibt **Ein Turnier aus ihren N
Zügen…** jedem eine eigene Eröffnung: Jeder Kandidat wird so oft gespielt wie die anderen, und der Reiter *Eröffnungen*
des Turniers gibt die Ergebnisse jedes einzelnen. Die Befehlspalette bietet beides an.

**Mensch**, als Erstes in den Listen *Weiß* und *Schwarz*, sind Sie: Sie spielen diese Seite selbst; Ihre Züge machen
Sie mit der Maus auf dem Brett, auf dem flachen wie auf dem 3D-Brett (ein Bauer, der die letzte Reihe erreicht, fragt
nach seiner Figur). Das Brett dreht sich bei jeder Partie so, dass Ihre Seite unten ist (*Drehen* dreht es weiterhin),
nimmt Ihre Figuren nur an, wenn Sie am Zug sind (die Karte zeigt *Sie sind am Zug*), und ein Klick, während Sie sich
einen früheren Zug ansehen, bringt es zur Partie zurück. Ihre Uhr läuft wie die einer Engine, Zeitverlust inbegriffen:
Geben Sie sich mehr Zeit als der Engine, indem Sie *Für beide gleich* abwählen. Während Sie spielen, wird
zurückgehalten, was die Engine denkt (ihre Bewertung, Tiefe und Variante, also auch der Bewertungsbalken und die Kurve
des Graphen); die beendete Partie hat es, bereit für *Partie analysieren*. *Partie aufgeben* beendet sie jederzeit,
gewonnen von der Engine; mit einer zweiten Partie folgt diese, mit vertauschter Farbe. Ihre Partien werden unter Ihrem
Anmeldenamen gespeichert, und nur die Engine zählt im Kernbudget. Zurücknehmen geht nicht, und die Engine spielt mit
voller Stärke, außer ihre Karte stellt eine geringere ein (`UCI_LimitStrength` und `UCI_Elo` oder `Skill Level`, wo sie
diese hat).

In einer Ansicht fürs Studium führt die Karte auch zur Seite Spielen: eine Partie von Ihnen gegen eine Engine in der
Stärke, die Sie wählen, mit ihren Eröffnungen, einer Vorgabe, Zugrücknahmen und Hinweisen, ihre Hilfsmittel bis zum Ende
ausgeblendet (siehe [Die Seite Spielen](#die-seite-spielen)).

### Das Brett fürs Studium
<!-- en: the-study-board 165eb3bd -->

In einer Ansicht, deren Brett *Fürs Studium* ist (siehe [Ansichten](#ansichten)), ist die Seite Brett der Ort, an dem
Partien gelesen und geschrieben werden. Das Brett steht links; rechts der Streifen der Partie, dann sechs Tabs, Alt+1
bis Alt+6:

- **Notation**: die Titelzeile der Partie und ihre Kopfdaten (siehe [Kopfdaten](#kopfdaten)), dann die Züge, ihre
  Kommentare, Symbole und Varianten, direkt bearbeitet (siehe [Notation](#notation)); die Tabelle der Züge und die
  Auswertung sind in eigenen Tabs (siehe [Die Auswertung einer Partie](#die-auswertung-einer-partie));
- **Analyse**: bis zu vier Engines nebeneinander (siehe [Mehrere Engines nebeneinander](#mehrere-engines-nebeneinander))
  und, wenn Sie sie gewählt haben, die Cloud und die Endspieldatenbanken von Lichess (siehe [Online für die
  Analyse](#online-für-die-analyse)), mit der Partiegrafik;
- **Baum**: die von der Stellung aus gespielten Züge in Ihren Datenbanken, Ihren Büchern und auf Lichess (siehe [Der Tab
  Baum](#der-tab-baum));
- **Referenzen**: die stärksten Partien der Stellung (siehe [Referenzpartien](#referenzpartien));
- **Fragen**: der Assistent (siehe [Fragen](#fragen));
- **Endspiele**: was die Endspieldatenbanken zur Stellung sagen, sobald sieben Steine oder weniger übrig sind (siehe
  [Der Tab Endspiele](#der-tab-endspiele)).

Der Streifen über den Tabs sagt, woher die Partie stammt und was aus ihr geworden ist: *Speichern* (Strg+S) mit ihrem
Zustand (*Geändert: 2 Änderungen*, dann *Gespeichert in „Mega“*), der Platz der Partie in der Liste, aus
der sie kam, mit der vorigen und der nächsten Partie (Strg+← und Strg+→), und *Zuletzt* (siehe
[Letzte Partien und die Liste](#letzte-partien-und-die-liste)). Bei leerer Bibliothek bieten die Tabs Analyse, Fragen
und Auswertung an, Gaia mit einem Klick herunterzuladen. *Exportieren…* unter dem Brett macht aus der Partie eine Seite
zum Nachspielen, ein Diagramm, ein animiertes GIF oder ein PDF; <kbd>Strg</kbd>+<kbd>Umschalt</kbd>+<kbd>C</kbd> kopiert
das Diagramm der Stellung (siehe [Exportieren und drucken](#exportieren-und-drucken)).

Ein Zug lässt sich ebenso tippen wie spielen: Sein erster Buchstabe öffnet ein Feld über den Tabs, das die legalen Züge
anbietet, die so beginnen, in den Figurenbuchstaben der Sprache der Oberfläche: K Q R B N auf Englisch und Chinesisch, R
D T F C auf Französisch, K D T L S auf Deutsch, R D T A C auf Spanisch und Italienisch, R D T B C auf brasilianischem
Portugiesisch, Кр Ф Л С К auf Russisch. Englische Buchstaben werden immer auch gelesen: `Ng` bietet dieselben Züge an
wie das deutsche `Sg`. Ein Buchstabe mit zwei Bedeutungen bietet beide an: Auf Französisch, Spanisch, Italienisch und
Portugiesisch gibt R zuerst die Züge des Königs, dann die des Turms, markiert mit *Turm (englisch)*; auf Russisch gibt К
die Züge des Springers und die des Königs, Кр nur die des Königs. Die Felder, auf die die angebotenen Züge führen, sind
auf dem Brett mit Punkten markiert, der Pfeil des ersten ist gezeichnet: ↑ und ↓ wählen einen anderen, Enter spielt den
gewählten, ein Klick spielt einen beliebigen davon, und `0-0` ist ebenfalls die Rochade. Dasselbe Feld nimmt die Züge
der Übungen der Seite Training (die Aufgaben, Ihre Fehler, Züge erraten, die Endspiele) und der Partien der Seite
Spielen an. Die Oberfläche schreibt die Züge mit denselben Buchstaben (die Notation, wenn *Figurinen in der Notation*
aus ist, die Varianten der Engines, die Auswertung); das PGN behält das englische SAN, wie es jedes Programm liest, und
die Kommentare des Assistenten behalten die Buchstaben ihrer eigenen Sprache. Die Buchstaben des Bretts für die
Engine-Analyse liegen dann unter Alt: Alt+F dreht das Brett um, Alt+A startet oder beendet die Analyse, Alt+X zeigt die
Drohung, Alt+G analysiert die Partie, Alt+N und Alt+Umschalt+N gehen zum nächsten und zum vorigen Zug, den die Analyse
markiert hat.

### Mehrere Engines nebeneinander
<!-- en: several-engines-side-by-side 43f5e1fe -->

Im Tab Analyse des Bretts fürs Studium analysieren bis zu vier Engines der Bibliothek die Stellung gemeinsam, jede in
einer Karte: ihre Farbe und ihr Name, ihre Bewertung (aus der Sicht von Weiß), ihre Tiefe und seldepth, ihre
Geschwindigkeit und ihre Threads, ihre beste Linie und ihre anderen Linien, zu einer zusammengeklappt (ein Klick klappt
sie auf). Steht die Maus über einem Zug einer Linie, zeigt das Brett die Stellung danach; ein Klick spielt die Linie bis
zu diesem Zug. **+ Engine** listet die Engines der Bibliothek auf, die der Analyse angehakt (↑ ↓ wählen eine, Enter fügt
sie hinzu), und *Eine Engine herunterladen…*, die beliebten Engines der Seite Engines; eine hinzugefügte Engine sucht
sofort. Alt+A oder *Analysieren* startet und beendet sie alle, und die Engines bleiben für das nächste Mal erhalten.

Auf dem Brett ist der beste Zug jeder Engine ein Pfeil in ihrer Farbe: dunkelblau, hellorange, blaugrün und grau, von
der ersten Engine bis zur vierten, auch in der Helligkeit verschieden. Engines, die denselben Zug spielen, teilen sich
einen Pfeil, in der Farbe der ersten von ihnen, mit ihrer Anzahl neben seinem Anfang. Die Zeile oben im Tab sagt
dasselbe in Worten: welche Engines sich einig sind, bei welchem Zug, und wie weit ihre Bewertungen auseinanderliegen
(*7…Be7 bei Stockfish und Gaia · 7…Qb6 bei Leela · ihre Bewertungen höchstens 0.11 auseinander*), oder das Matt, das
eine Engine sieht; keine Farbe muss unterschieden werden. Mit einer einzigen Engine sind die Pfeile die ihrer Linien,
wie auf dem Brett für die Engine-Analyse.

**Threads**: Die Analyse hat eine einzige Zahl von Threads, über den Chip oben eingestellt (*24 / 32 Threads*),
gleichmäßig auf ihre Engines verteilt. Das Menü einer Engine (`…`) stellt ihre Linien, ihren Hash und, von Hand, ihre
Threads ein, die der Anteil der anderen dann außen vor lässt. Eine Engine, die auf einer Grafikkarte sucht (*Nutzt eine
GPU* in der Bibliothek angehakt, oder eine Engine wie Lc0, deren Option *Backend* ein GPU-Backend nennt), behält ihre
eigenen Threads, und der Anteil zählt sie nicht. Ein auf diesem Computer laufendes Turnier behält seine Kerne: Die
Analyse nimmt höchstens, was seine Partien übrig lassen, und der Chip sagt, wie viele sie belegen. Diese Einstellungen
gehören der Analyse allein: Weder die Engine der Bibliothek noch ein Turnier sieht sie.

**Die erste Engine** ist die der Analyse: Die Auswertung der Partie (Alt+G), die Drohung (Alt+X oder das Menü der ersten
Engine), die Fragen und die Kommentare des Assistenten nutzen sie. Eine Engine, die an ihrem Namen auf eine andere
gezogen wird, nimmt deren Platz ein, ganz nach oben gezogen wird sie die erste; *Zur ersten machen* in ihrem Menü tut
dasselbe. Hat die Partie eine Analyse der neuen ersten Engine, beurteilt diese Analyse die Züge und zeichnet die Kurve
der Partiegrafik. Die Bewertungen jeder Engine für die Stellungen der Partie, die sie durchsucht hat, erscheinen auf der
Grafik als dünne Linie in ihrer Farbe (*Live-Analyse*), die der ersten Engine als Kurve, solange die Partie keine
Analyse hat.

Während eine Ihrer Partien auf Lichess gespielt wird, hält jede Engine sofort an, und das Brett fürs Studium zeigt
keinen ihrer Pfeile (siehe [Fairplay](#fairplay)). *Engines der Analyse entladen*, im Menü einer Engine oder in der
Befehlspalette, beendet ihre Prozesse. Jede Geste des Tabs steht in der Befehlspalette (Strg+K): eine Engine
hinzugefügt, zur ersten gemacht oder entfernt, ihre Einstellungen, die Threads der Analyse.

### Eine auf einer Stellung festgehaltene Engine, der nächste Zug, alle Züge
<!-- en: an-engine-kept-on-a-position-the-next-move-every-move fa85c1b2 -->

Die Karte jeder Engine im Tab Analyse des Bretts fürs Studium hat drei weitere Gesten. **Hier festhalten** (Alt+P für
die erste Engine) lässt die Engine auf der gezeigten Stellung, während Sie die Partie durchgehen: Die Karte der Engine
sagt, wo sie ist (*Festgehalten: nach 7…Sfd7, Weiß am Zug · das Brett ist anderswo*), ihre Linien bleiben die dieser
Stellung, und **Zurückkehren** bringt das Brett dorthin, wo sie wieder dem Brett folgt; die anderen Engines folgen dem
Brett. Während Sie in einer Arena auf Lichess sitzen, bleibt Alt+P die Pause der Arena.

**Ohne diesen Zug**, unter der besten Linie, nimmt diesen Zug aus der Suche der Engine heraus (das UCI-*searchmoves*):
Die Karte der Engine zeigt den nächsten Zug und seine Linie und wie weit er hinter dem besten liegt. Mehrere Züge lassen
sich nacheinander ausschließen; jeder kommt über seinen Chip zurück (*ohne 8.h4 ×*). Eine Suche mit ausgeschlossenen
Zügen ist nicht der Wert der Stellung: Die Bewertungsleiste, die Urteile der Engines, die Grafik und die gespeicherten
Analysen lassen sie beiseite.

**Alle Züge** (Alt+E) durchsucht alle legalen Züge auf einmal, eine Viertelsekunde pro Zug (3 bis 20 Sekunden), und
kehrt dann zu den Linien der Analyse zurück. Es bleibt eine Tabelle der Züge, der beste zuerst, jeder mit seiner
Bewertung (aus Sicht von Weiß) und dem, was er bewirkt: ein Schlagzug, ein Schach, die Rochade, eine Drohung, die er
aufstellt (*droht 9.Lxh7+*), eine Figur, die er einstellt (*stellt den Springer ein (8…Lxg5)*), oder die Antwort, die
ihn widerlegt. Ein Klick spielt einen Zug. Alt+E schließt die Tabelle wieder.

**Linien kopieren** legt die Linien der Engine in die Zwischenablage, mit Engine, Tiefe und FEN, in den
Figurenbuchstaben der Oberfläche; *Linien auf Englisch kopieren*, im Menü der Engine, für ein Forum, das überall gelesen
wird. Jede Geste steht auch in Strg+K.

### Wie scharf eine Stellung ist
<!-- en: how-sharp-a-position-is 306d629e -->

Neben den Linien jeder Engine sagt ein Wort, wie schwer die Stellung für die Seite am Zug zu spielen ist: **ruhig** (vier
Züge oder mehr halten, die Bewertung ist stabil), **technisch** (zwei oder drei halten), **scharf** (nur einer hält, oder
die Bewertung bewegt sich von einer Tiefe zur nächsten um 0,75 oder mehr), **sehr scharf** (beides). Ein Zug hält, wenn
er innerhalb von 0,50 vom besten bleibt, eine Gewinnbewertung behält oder das Urteil der Tablebases bewahrt. Die Worte
danach sagen, wie viele Züge gezählt wurden und welche: die gezeigten Linien (mindestens drei sind nötig, um sie zu
zählen) oder alle legalen Züge, sobald *Alle Züge* sie bewertet hat.

### Praktische Züge
<!-- en: practical-moves f40649fa -->

Unter den Engines sucht *Gegen einen Menschen mit 1500, Schnellschach* (Niveau und Bedenkzeit bleiben von einem Mal zum
nächsten erhalten) den praktischen Zug: Unter den Zügen, die die erste Engine innerhalb von 0,3 Bauern von ihrem besten
sieht (oder, sobald die Tablebases die Stellung kennen, denen, die ihr Urteil halten), derjenige, der gegen einen
Spieler dieses Niveaus am besten abschneidet, in den Partien dieses Niveaus. Mit einem verknüpften Lichess-Konto sind es
die Partien des Explorers von Lichess in der Wertungsgruppe und der Bedenkzeit des Niveaus (*Lichess 1400–1600,
Schnellschach*); ohne Konto die Partien Ihrer Datenbanken, deren Spieler im Schnitt eine Wertung im Band des Niveaus
haben, gleich welcher Bedenkzeit. Das Ergebnis eines Zugs zählt ab 200 Partien auf dem Niveau; außerhalb bekannter
Partien ist der praktische Zug derjenige, der dem Gegner laut Engine die wenigsten guten Antworten lässt: Eine eigene
Engine sucht auf einem Thread die Antworten jedes Kandidaten, und die Tabelle sagt, wie viele halten (*2 von 31*). Nie
ein verlierender Zug.

Die Tabelle gibt jeden Kandidaten, seine Bewertung durch die Engine (die von Weiß), sein Ergebnis gegen dieses Niveau
und seine Partien dort; der beste Zug der Engine ist mit *bester* markiert, der praktische Zug mit *praktisch*; sobald
Maia-3 in Ihrem Profil ist, gibt eine Spalte *Gespielt bei 1500* den Anteil der Spieler mit der Wertung der Seite
Spielen an, die jeden Kandidaten spielen würden (*46 %*: 46 % der Spieler mit 1500 würden ihn spielen; siehe [Ein
menschenähnlicher Gegner](#ein-menschenähnlicher-gegner)), Chess960 ausgenommen. Auf dem Brett ist der
praktische Zug der blaue Pfeil, der beste der Engine der graue. Ein Satz fasst es zusammen, an die Zahlen
gebunden: *Der praktische Zug: 4.Sg5 — 0.13 vom besten der Engine entfernt, und 58 % erwartet auf diesem Niveau.* Wenn
die Partien es zeigen, geht er mit der meistgespielten Antwort des Niveaus entlang der Variante weiter und mit dem, was
sie bestraft, der Antwort der Engine darauf: *Nach 4…d5 5.exd5: Die meistgespielte Antwort bei 1500 ist 5…Sxd5? (46 %
für Schwarz), die von 6.Sxf7 bestraft wird.* Die praktischen Züge brauchen die laufende Analyse (Alt+A). Was den
Computer verlässt: mit einem verknüpften Konto die Stellung und das Niveau, an den Explorer von Lichess; ohne Konto
nichts. Gesperrt mit dem Tab Analyse, solange eine Ihrer Partien auf Lichess gespielt wird.

### Das Layout der Seite Brett
<!-- en: the-board-pages-layout d2c56acd -->

*Layout*, neben *Zuletzt* über den Tabs (und in Strg+K, *Layout: …*), ordnet das Brett fürs Studium an:

- *Jeweils ein Tab*: Die Notation ist der erste der sechs Tabs, wie bisher;
- *Notation über der Analyse*: die Notation über den fünf anderen Tabs, beide im Blick;
- *Nebeneinander*: die Notation und die anderen Tabs nebeneinander, rechts vom Brett;
- *Das Brett in der Mitte*: die Notation links vom Brett, die anderen Tabs rechts davon.

Die Griffe zwischen dem Brett und den Bereichen und zwischen der Notation und den anderen Tabs lassen sich ziehen: Das
Brett wächst oder schrumpft, die Notation nimmt mehr oder weniger Platz ein. Das Layout und seine Anteile werden in der
Ansicht gespeichert, so dass jede Ansicht ihr eigenes behält; eine Ansicht mit der Seite Analyse beginnt mit der
Notation über der Analyse, die anderen mit Tabs. Ein Fenster, das für zwei Bereiche neben dem Brett zu schmal ist,
kehrt zu jeweils einem Tab zurück und sagt es, bis es breiter ist. Kein Bereich schwebt je für sich.

### Elektronische Bretter
<!-- en: electronic-boards f3eec68c -->

Ein DGT-Brett (auch E-Board genannt) folgt dem Brett fürs Studium: Die mit seinen Figuren gemachten Züge kommen in die
Partie wie die der Maus, ein auf dem Brett zurückgenommener Zug geht auch in der Partie zurück, und ein danach
gespielter anderer Zug ergibt eine Variante.

- **Anschließen.** Ein DGT-Brett an USB wird in der Ecke des Fensters angeboten, sobald es angeschlossen ist:
  *Verwenden* (Enter). Kein anderer serieller Port wird je ohne Ihren Klick geöffnet: *Testen* in *Einstellungen ›
  Elektronisches Brett* fragt einen Port, ob an ihm ein DGT-Brett hängt. Ein Bluetooth-DGT-Brett wird zuerst in den
  Einstellungen des Systems gekoppelt; danach erscheint es als ein weiterer Port (Linux: */dev/rfcomm…*; Windows: sein
  COM-Port; macOS: */dev/cu.DGT…*).
- **Unter Linux** gehört der Port des Bretts einer Gruppe (*uucp* unter Arch und Fedora, *dialout* unter Debian und
  Ubuntu). Verweigert das System ihn, nennt die Seite Brett die Gruppe: Fügen Sie sich ihr hinzu
  (`sudo usermod -aG uucp $USER`), melden Sie sich dann ab und wieder an. RookStudio führt sudo nie selbst aus.
- **Die Plakette** in der Titelzeile der Seite Brett zeigt den Zustand des DGT-Bretts auf einen Blick: *Verbindung wird
  hergestellt…*, *DGT · 99 %* (sein Akku) oder wie viele Felder abweichen. Ein Klick öffnet seine Details in der Spalte:
  seine Nummer, Firmware, Port, Akku, wie herum es liegt, *Brett umdrehen* und *Trennen*.
- **Wenn die beiden Bretter abweichen**, zeigt der Bildschirm die zu berichtigenden Felder: die zu setzende Figur blass
  in einem gestrichelten grünen Ring, ein roter Ring um eine wegzunehmende Figur, ein orangefarbener um eine andere
  Figur. Kein Zug wird vom Brett übernommen, bevor seine Figuren so stehen wie die auf dem Bildschirm; sobald sie es
  tun, sagen es ein kurzer Ton und eine grüne Zeile. Nach einem Klick an eine andere Stelle der Partie, einem Zug, zu
  dem man zurückgeht, oder einer neuen Partie wird zuerst das Brett neu aufgestellt. *Stellung des Bretts übernehmen…*
  öffnet stattdessen den Stellungseditor mit seinen Figuren; *Ausblenden* (Esc) legt das Banner in der Plakette ab.
- **Ein Zug wird übernommen**, sobald die Figuren 0,3 s lang stillgestanden haben (*Einstellungen › Elektronisches
  Brett*: sofort oder nach 1 s): Eine über das Brett geschobene oder über einem Feld gehaltene Figur macht keinen Zug.
  Die Rochade geht mit dem König zuerst oder dem Turm zuerst, ein Schlagzug mit der geschlagenen Figur vorher oder
  nachher weggenommen, und die auf der letzten Reihe abgesetzte Figur bestimmt die Umwandlung. Ein Zug, den die Regeln
  verbieten, wird genannt, und nichts kommt in die Partie.
- **Eine Stellung aufbauen.** Solange ein DGT-Brett verbunden ist, folgt der Stellungseditor (*Stellung bearbeiten*)
  seinen Figuren: Stellen Sie sie auf das Brett, und der Bildschirm zeigt sie sofort. Das Brett weiß nicht, wer am Zug
  ist: N ändert es. Ein Klick auf das Brett des Editors gibt ihn an die Maus zurück (*Quelle*: *Die Maus*, *Das
  elektronische Brett*). Enter ist *Fertig*, Esc *Abbrechen*. *Stellung des Bretts übernehmen…* im Banner der
  Unterschiede öffnet ihn ebenfalls.
- **Während einer Partie ausgesteckt**, lässt das Brett die Partie auf dem Bildschirm weitergehen; es wird von selbst
  wieder verbunden, wenn es zurück ist, und seine Stellung wird mit der der Partie verglichen. Das zuletzt verwendete
  Brett wird jedes Mal wieder verbunden, wenn es da ist (außer *Dieses Brett wieder verbinden* ist nicht angehakt). Bei
  20 % und 10 % Akkustand wird gewarnt.

- **Gegen eine Engine oder auf Lichess spielen.** Ihre auf dem Brett gemachten Züge werden gespielt, wie ein Klick sie
  spielt: an die Engine, wenn Sie am Zug sind, an Lichess sofort (eine Fernpartie wartet weiterhin auf Enter). Der Zug
  des Gegners wird groß über den Tabs gezeigt, als gestrichelter Pfeil auf dem Brett und in der Plakette (*DGT · Zug des
  Gegners*), bis Sie ihn für ihn auf dem Brett ausführen; ein anderer für ihn gemachter Zug wird genannt, und nichts
  wird gesendet, solange die beiden Bretter abweichen. Gegen eine Engine startet Ihre Uhr erst, wenn deren Zug auf dem
  Brett steht. Ein auf dem Brett zurückgenommener Zug nimmt in der Partie nichts zurück: *Zurücknehmen* (Strg+Z) tut es,
  gegen eine Engine. Die Fairplay-Sperre auf Lichess ändert sich nicht: Das Brett zeigt die Stellung der Partie, sonst
  nichts.
- **Eine DGT-Uhr** (DGT 3000), am Brett angeschlossen, zeigt die Uhren der Partie gegen eine Engine oder auf Lichess und
  den Zug des Gegners mit einem Piepton, bis Sie ihn auf dem Brett ausführen. Stellen Sie sie zuerst auf ihre Option 25
  (einschalten, 25 mit + und − wählen, mit der mittleren Taste bestätigen): Außerhalb davon verweigert sie die Zeiten,
  und die Seite Brett sagt es. Die Zeit von Weiß steht links auf ihr (*Einstellungen › Elektronisches Brett* oder Strg+K
  *DGT-Uhr: Seiten von Weiß und Schwarz tauschen*). In einer auf dem Brett eingegebenen Partie, während die Uhr von
  selbst zählt (jede Option außer 25), schreibt jeder Druck auf ihren Hebel die Restzeit der Seite, die gedrückt hat, in
  den gerade gemachten Zug ([%clk]). Die Details des Bretts zeigen die Zeiten der Uhr.

### Notation
<!-- en: notation 18ec258b -->

Die Notation wird direkt bearbeitet, ohne Dialog:

- **Kommentare**: Enter schreibt einen Kommentar nach dem gezeigten Zug, Umschalt+Enter einen davor; Enter übernimmt
  ihn, Esc verwirft ihn. Ein Klick auf einen Kommentar geht zu seinem Zug, ein Doppelklick korrigiert ihn. Ein
  Kommentar lässt sich in mehreren Sprachen schreiben (siehe [Ein Kommentar in mehreren
  Sprachen](#ein-kommentar-in-mehreren-sprachen)).
- **Symbole**: Ein getipptes `!` oder `?` setzt das Symbol des Zugs, und ein zweites Zeichen direkt danach bildet das
  Paar (`!!`, `??`, `!?`, `?!`); `=`, `~` und Paare wie `+=`, `=+`, `+/-`, `-/+`, `+-`, `-+` setzen das der Stellung
  (ausgeglichen, unklar, Vorteil von Weiß oder Schwarz, leicht, klar oder entscheidend). Die Leiste über den Zügen hat
  jedes Standardsymbol, in drei Gruppen: der Zug (auch einziger Zug und Neuerung), die Stellung (auch mit Kompensation)
  und das Spiel, unter *Mehr…* eingeklappt: mit Initiative, mit Angriff, mit Gegenspiel, Raumvorteil,
  Entwicklungsvorsprung, Zugzwang, Zeitnot, mit der Idee, gerichtet gegen, besser ist, schlechter ist. Das Symbol einer
  Seite geht an die Seite, die gerade gezogen hat (Zugzwang: an die Seite am Zug), mit Umschalt+Klick an die andere;
  der Tooltip jedes Symbols nennt seinen Namen und seine Standardnummer, und Strg+K findet es über seinen Namen
  (*Symbol: Mit Initiative*). *Besser ist*, *Mit der Idee* und ihresgleichen erscheinen vor ihrem Zug, wie Bücher sie
  drucken, und werden im PGN nach ihm geschrieben. Ein erneut gesetztes Symbol wird entfernt; steht die Maus über einem
  Zug, nennt er seine Symbole.
- **Links**: Strg+L beim Schreiben eines Kommentars öffnet darunter eine Karte: eine zu zitierende Partie (die in der
  Liste einer Datenbank gewählte oder eine zuletzt geöffnete), eine Webseite mit ihrem Text und ihrer Adresse oder ein
  Bild (siehe [Ein Bild in einem Kommentar](#ein-bild-in-einem-kommentar)), wobei ← → von einem zum nächsten gehen. In
  der Notation ist eine zitierte Partie eine Plakette mit ihren Spielern, ihrer Veranstaltung und ihrem
  Jahr: Steht die Maus darüber, nennt sie Datum, Runde und Datenbank, und ein Klick öffnet sie auf dem Brett bei ihrem
  Zug, Strg+Tab führt zurück; eine Partie, die ihre Datenbank nicht mehr unter ihrer Nummer hat, wird über ihre
  Spieler, ihr Datum und ihre Runde in Ihren Datenbanken gesucht. Eine Webseite ist eine Plakette mit ihrer Website;
  steht die Maus darüber, ist ihre Adresse zu lesen, bevor ein Klick sie in Ihrem Browser öffnet. Im PGN ist eine
  Webseite ihr Text, gefolgt von der Adresse in spitzen Klammern, und eine zitierte Partie ihr Text mit einem Befehl
  `[%rs game …]`, in jedem Programm lesbar.
- **Varianten**: Ein anderer Zug als der der Partie, auf dem Brett gespielt oder getippt, beginnt eine Variante. Wird
  beim Ziehen Umschalt gehalten, ersetzt er die Folgezüge, und Strg fragt nach: eine Variante, eine neue
  Hauptvariante oder die Folgezüge ersetzt (Esc spielt nichts). *Fragen, was mit einem abweichenden Zug geschehen
  soll* (*Einstellungen* > *Darstellung*) fragt jedes Mal.
- **Entf** löscht die Züge ab dem gezeigten; **Alt+↑** verschiebt die Variante nach oben, zuletzt zur Hauptvariante.
- **Ein Partieformular**: Ein getippter Zug, der sich nicht spielen lässt, wird mit Tab wie geschrieben behalten und
  wartet mit den folgenden in Orange, bis er repariert ist (siehe [Ein getipptes Partieformular und die Partien einer
  Veranstaltung](#ein-getipptes-partieformular-und-die-partien-einer-veranstaltung)).
- **Lange kommentierte Partien**: die Varianten in einer Farbe für jede Tiefe und zugeklappt, Diagramme (Strg+D),
  Nullzüge (Alt+0), die Partie ab einem späteren Zug begonnen und die Rechtschreibung der Kommentare (siehe [Die
  Werkzeuge des Kommentators](#die-werkzeuge-des-kommentators)).
- **Durch eine lange Partie**: ↓ geht in die Variante, die den nächsten Zug ersetzt, ↓ noch einmal in die nächste
  daneben, und ↑ zurück zur Linie, von der sie abzweigt (die gewählte Zeile des Tabs Baum behält ↑ ↓). **Strg+G** geht
  zu einem Zug nach seiner Nummer: `34` der von Weiß, `34…` oder `34b` der von Schwarz, in der gezeigten Linie.
  **Strg+F** findet einen Zug so, wie die Notation ihn schreibt (`Qc2`, in den Buchstaben Ihrer Sprache oder in
  englischen), oder ein Wort der Kommentare, auch in den Varianten: Enter der nächste, Umschalt+Enter der vorige, Esc
  schließt die Suche. *Das Mausrad über dem Brett geht durch die Züge* (*Einstellungen* > *Darstellung*) lässt das
  Mausrad das tun.
- **Strg+Z** macht jede Änderung rückgängig (einen Zug, einen Kommentar, ein Symbol, eine Markierung, ein Feld der
  Kopfdaten) und **Strg+Y** stellt sie wieder her; eine Zeile unter der Notation sagt, was getan wurde und wie es sich
  rückgängig machen lässt.

*Figurinen in der Notation* (*Einstellungen* > *Darstellung*) zeigt die Figuren als Figurinen. Die Kommentare des
Assistenten erscheinen getrennt von Ihren, in Blaugrau und kursiv, nach einer Sprechblase, oder in einem Kasten unter
seinem Namen nach einem Kommentar, der schon da war (siehe [Kommentare des Assistenten](#kommentare-des-assistenten)).
Wenn Ihre Theoriestudien die gezeigte Stellung kommentieren, führt *Theorie · 3* über den Zügen zu ihren Notizen im Tab
Baum (siehe [Theoriestudien](#theoriestudien)).

**Die Partie eines Turniers**, in einem der beiden Stile ihres PGN (`{+0.35/18 1.234s, n=…}` von fastchess oder
`[%eval]`, `[%clk]` und `[%emt]` im ChessBase-Stil), ob aus ihrer Datei geöffnet, aus einer Datenbank, die sie
importiert hat, oder aus einem als Datenbank gelesenen Turnier, zeigt die Kommentare ihrer Engines verdichtet: neben
jedem Zug, klein und grau, die Bewertung, die seine Engine angab (für Weiß, wie der Balken und die Kurve), und ihre
Tiefe, *+1.44/22*, das Ende des Buchs markiert. Steht die Maus über einem Zug, nennt er den Rest: seine Engine und
Seite, die Bewertung auch aus ihrer Sicht, die Tiefe und die selektive Tiefe, die Zeit und wann sie sich für den Zug
entschied, die Knoten und die Geschwindigkeit, die Tablebase-Treffer, ihre Chancen auf Sieg, Remis und Niederlage und
die Linie, die sie danach erwartete, in Zügen geschrieben. Die rechte Maustaste auf dem Zug zeigt diese Linie auf dem
Brett, macht sie zu einer Variante ab der Stelle, an der die Partie sie verließ (Strg+Z nimmt sie zurück), oder kopiert
den Kommentar der Engine unverändert. Die Zeile unter den Zügen wählt, was neben ihnen erscheint: die Bewertung und die
Tiefe, auch die Zeit, oder nichts (ebenso in Strg+K). Das PGN ändert sich nicht: Strg+S und *PGN kopieren* schreiben den
Kommentar jeder Engine so zurück, wie er gelesen wurde, jedes Feld erhalten, solange die Daten des Zugs dieselben sind.

### Ein Kommentar in mehreren Sprachen
<!-- en: a-comment-in-several-languages d057e37d -->

Ein Kommentar lässt sich in mehreren Sprachen schreiben, für Leser jeder dieser Sprachen (andere Programme nennen das
mehrsprachige Kommentare). Nichts wird übersetzt: Jeder Text ist der, den jemand geschrieben hat.

- **Lesen.** Die Notation zeigt den Kommentar in der Sprache der Oberfläche, sonst auf Englisch, sonst in der ersten
  Sprache, in der er geschrieben wurde; ein ohne Sprache geschriebener Text erscheint für jeden Leser, davor. Kleine
  Plaketten nach dem Kommentar (*EN FR DE*) nennen seine Sprachen, die gezeigte umrahmt: Ein Klick auf eine andere
  zeigt sie, für diesen Kommentar, bis RookStudio geschlossen wird. Steht die Maus über einer Plakette, nennt sie ihre
  Sprache.
- **Schreiben.** Enter auf dem Zug öffnet den Kommentar wie bisher, mit *+ eine Sprache* über seinem Feld: Der
  Kommentar hat dann dort einen Tab pro Sprache, der Tab, in dem geschrieben wird, umrahmt, und ein Klick auf einen
  anderen geht zu ihm. **Alt+L** geht zum nächsten Tab; auf dem letzten fügt es Englisch hinzu, wenn der Kommentar keines
  hat, sonst öffnet es die Liste der Sprachen: die acht des Programms mit ihren eigenen Namen und jede andere über ihren
  Code (`nl`, `pl`, `pt-br`), ↑ ↓ und Enter, Esc zurück zum Kommentar. Kommt eine zweite Sprache zu einem ohne Tab
  geschriebenen Kommentar hinzu, erhält dieser Text die Sprache der Oberfläche. Strg+K *In einer anderen Sprache
  kommentieren…* öffnet den Kommentar des gezeigten Zugs mit der Liste. Ein geleerter Tab entfernt seine Sprache, wenn
  Enter den Kommentar übernimmt; ist die einzige verbleibende Sprache die der Oberfläche, ist der Kommentar wieder ein
  einfacher. Außerhalb des Kommentars bleibt Alt+L *Partien wie diese*.
- **Im PGN** ist jede Sprache ein eigener Kommentar, eröffnet von ihrer Markierung:
  `18. Rxf2! {[%lang en] The only move…} {[%lang fr] Le seul coup…} 18... Qxf2`. Ein anderes Programm zeigt sie
  nacheinander; RookStudio liest sie so zurück, wie sie waren, und das Schreiben des Gelesenen ändert nichts. Ein in
  einer Sprache ohne Tab geschriebener Kommentar bleibt ein einfacher Kommentar.
- **Die Kommentare des Assistenten** sind mit der Sprache markiert, in der sie geschrieben sind (Französisch oder
  Englisch). Korrigiert wird der Kommentar des Assistenten zu Ihrem, in derselben Sprache. *Partie annotieren* fügt
  seine Sätze einem einfachen Kommentar als einfachen Text hinzu und einem Kommentar in mehreren Sprachen in der Sprache
  der Oberfläche.
- **Ein einfacher Text neben der Sprache der Oberfläche.** Ein Kommentar von anderswo kann einen Text ohne Markierung
  neben einem Text in der Sprache der Oberfläche enthalten: Sein Tab heißt *Keine Markierung*, und jeder Leser sieht
  ihn. Wird eine andere Sprache hinzugefügt, kommt er zum Text in der Sprache der Oberfläche, vor diesen.
- **Importe.** Eine importierte CBH- oder 2CBH-Datenbank behält die Sprachen ihrer Texte, jede in ihrer eigenen; ein
  Text in einer beliebigen Sprache bleibt einfach.
- Die **Suche** in einer Datenbank und **Strg+F** in der Partie suchen in jeder Sprache. Die Theorienotizen des Tabs
  Baum und die Trainingskarten des Repertoires zeigen die der Oberfläche.
- **Exporte.** Die HTML-Seite einer Partie zeigt die Sprache des Browsers des Lesers, die anderen einen Klick entfernt
  auf ihren Plaketten. Das PDF druckt die Kommentare in der Sprache der Oberfläche oder in allen, jede nach ihrem Code:
  *Sprache der Kommentare* im Bereich Exportieren, gezeigt, wenn die Partie Kommentare in mehreren Sprachen hat.
  PGN-Dateien, *PGN kopieren* und Strg+S behalten jede Sprache. Eine Lichess-Studie erhält jede Sprache, einen
  Kommentar für jede; Lichess zeigt ihre Texte ohne die Markierungen.

### Eine Partie bereinigen
<!-- en: cleaning-a-game b53bc027 -->

*Die Partie bereinigen…* (Strg+K) zeigt anstelle der Züge ein Blatt: die ganze Partie oder das, was nach dem gezeigten
Zug kommt, und ein Kästchen für jeden Teil, mit der Anzahl, die die Partie davon hat: Ihre Kommentare, die des
Assistenten, die Varianten, die Symbole, die Pfeile und Felder, die Bewertungen, die Restzeiten der Uhr, die
Trainingsfragen, die kritischen Stellungen und eine Zeile, die die Varianten auf eine Länge kürzt (siehe [Die Werkzeuge
des Kommentators](#die-werkzeuge-des-kommentators)). Was entfernt wird, steht da, bevor Enter es herausnimmt; Strg+Z
holt es zurück. Die Kästchen behalten Ihre letzte Wahl.

Die Partien einer Datenbank werden genauso bereinigt: **N** in der Leiste der gewählten Partien (oder Strg+K, *Die
gewählten Partien bereinigen…*) zeigt das Blatt anstelle der Liste, für die gewählten Partien, die des Filters oder die
der ganzen Datenbank. Was sie enthalten, wird im Hintergrund gezählt, und das Bereinigen läuft ebenfalls im
Hintergrund, mit Fortschritt und *Abbrechen*; Strg+Z macht es rückgängig, und bei mehr als 1.000 Partien wird vorher
eine Version der Datenbank gespeichert (siehe [Sicherungen und Versionen](#sicherungen-und-versionen)). Der PGN-Export
hat dieselben Teile unter *Was sie behält*, die Datenbank bleibt unverändert.

### Die Werkzeuge des Kommentators
<!-- en: the-annotators-tools 1f6ff6a1 -->

Lange kommentierte Partien haben auf dem Brett fürs Studium ihre eigenen Werkzeuge. Jede Änderung, die sie vornehmen,
macht Strg+Z rückgängig; das Zuklappen ändert nichts an der Partie.

- **Zugeklappte Varianten.** Jede Tiefe einer Variante hat ihre Farbe und ihre Einrückung: blau, grün, violett, dann
  wieder blau; jede beginnt auf einer eigenen Zeile, und die Linie, die sie verlässt, geht darunter weiter. Ein Klick
  auf **▾** klappt eine Variante zu, auf **▸** klappt sie auf. Zugeklappt zeigt sie ihren ersten Zug und was sie
  verbirgt: *18.Kg1? … (13 Züge, 2 Varianten darin)*. **Alt+V** klappt die Variante, in der Sie sind, zu oder auf (auf
  den Zügen der Partie die erste nach dem gezeigten Zug); **Alt+Umschalt+V** klappt jede Variante außer der Linie zu,
  auf der Sie sind. *Alle zuklappen*, *Alle außer dieser Linie* und *Alle aufklappen* stehen über der Notation, neben
  *Varianten*, und in Strg+K (*Alle Varianten zuklappen*, *Alle außer dieser Linie zuklappen*, *Alle Varianten
  aufklappen*). Wer in eine zugeklappte Variante geht (ein Klick, die Pfeiltasten, Strg+G, Strg+F), klappt sie auf. Das
  Zuklappen bleibt bei der Partie, solange RookStudio offen ist (Strg+Tab, die letzten Partien), und wird nie ins PGN
  geschrieben. Andere Programme nennen das Ein- und Ausklappen der Varianten.
- **Lange Analysen gekürzt.** *Die Partie bereinigen…* hat eine Zeile mehr: *Varianten gekürzt auf [6] Halbzüge*. Eine
  längere Variante wird danach gekürzt, und die Varianten, die sie nach dem Schnitt verlassen, fallen mit weg; die
  Kommentare und Symbole der behaltenen Züge bleiben. Das Blatt zählt es zuerst (*1 Linie gekürzt, 2 Züge entfernt
  (18.Kg1… endet bei 20…Sfxd3+)*), auf der ganzen Partie oder nach dem gezeigten Zug, und auf den Partien einer
  Datenbank im Hintergrund wie die anderen Teile.
- **Ein Diagramm.** **Strg+D** oder **⊞** am Ende der ersten Reihe der Symbole markiert ein Diagramm nach dem gezeigten
  Zug und entfernt es wieder. Es wird im PGN als `$220` geschrieben, was das PDF als Diagramm zeichnet. Die Notation
  zeichnet nach dem Zug ein kleines Brett, von der Seite aus, von der das Brett gezeigt wird, mit dem Zug und seinen
  Pfeilen; ein Klick darauf springt zum Zug. *Einstellungen* > *Darstellung* > *Notation* > *Diagramme* wählt, welche:
  die markierten, die markierten und die Schlüsselmomente der Auswertung (ihre Fehler und groben Fehler) oder keine.
  Nur die sichtbaren Diagramme werden gezeichnet.
- **Ein Nullzug.** **Alt+0** (oder Strg+K *Einen Nullzug spielen* oder `--` im Zugfeld getippt) lässt die Seite am Zug
  aussetzen, sodass die andere Seite zweimal zieht und ihre Drohung zeigt. Er erscheint als **—** in der Notation und
  wird im PGN als `--` geschrieben, wie andere Programme ihn lesen (`Z0` wird ebenfalls gelesen). Im Schach wird er
  abgelehnt: Die Seite am Zug muss zuerst das Schach abwehren.
- **Die Partie beginnt hier.** Die rechte Maustaste auf einem Zug der Partie: *Die Partie beginnt hier* entfernt die
  Züge davor und den Zug selbst; die Stellung danach wird zum Anfang der Partie (die Tags SetUp und FEN), der Kommentar
  des Zugs wird zum ersten der Partie und seine Pfeile zu denen der Anfangsstellung. Die Varianten, die die Partie
  davor verlassen haben, fallen weg, die späteren Züge behalten ihre Anmerkungen. Nur auf den Zügen der Partie, nicht
  innerhalb einer Variante.
- **Die Züge einer Variante in die Partie.** Die rechte Maustaste auf einer Variante: *Die Züge der Variante in die
  Partie einfügen* (*Die Züge der Variante in die Linie einfügen, die sie verlässt* bei einer Variante innerhalb einer
  anderen) setzt ihre Züge vor die der Linie, die sie verlässt, und diese werden danach nachgespielt. Ein Zug, der nicht
  mehr passt, wartet mit den folgenden in Orange, und der Reparaturbereich bietet an, was wahrscheinlich gemeint war
  (siehe [Ein getipptes Partieformular und die Partien einer
  Veranstaltung](#ein-getipptes-partieformular-und-die-partien-einer-veranstaltung)); eine Zeile unter der Notation
  sagt, wie viele Züge hineinkamen und wie viele warten. Die eigenen Varianten der Variante folgen ihren Zügen.
  *Variante hochstufen* gibt es weiterhin, wenn die ersetzten Züge als Variante bleiben sollen.
- **Rechtschreibung.** Beim Schreiben eines Kommentars werden die Wörter, die das Wörterbuch seiner Sprache nicht kennt,
  mit einer roten Wellenlinie unterstrichen: in der Sprache des Tabs, in dem Sie schreiben (siehe [Ein Kommentar in
  mehreren Sprachen](#ein-kommentar-in-mehreren-sprachen)), in der der Oberfläche bei einem einfachen Kommentar. Züge
  und ihre Nummern, Felder, Zahlen, Symbole, Webadressen, Befehle `[%…]`, Wörter in Großbuchstaben und die Namen der
  Spieler werden nie unterstrichen. Die rechte Maustaste auf einem unterstrichenen Wort bietet die ähnlichsten Wörter an
  (ein Klick setzt eines an seine Stelle), *Zum Wörterbuch hinzufügen* (in Ihrem Profil gespeichert, für diese
  Sprache) und *Hier ignorieren* (bis RookStudio geschlossen wird). Jede Sprache hat ein freies Wörterbuch von etwa
  1 MB (Russisch und Portugiesisch mehr), nur auf Ihren Wunsch heruntergeladen: Wenn Sie zum ersten Mal in einer Sprache
  ohne Wörterbuch schreiben, bietet eine Zeile unter dem Feld es an, und ein Klick zeigt seine Lizenz und Größe vor
  *Herunterladen*. Englisch, Französisch, Deutsch, Spanisch, Italienisch, Portugiesisch (Brasilien) und Russisch haben
  eines; Chinesisch, das nicht in Wörtern zwischen Leerzeichen geschrieben wird, hat keines. *Einstellungen* >
  *Darstellung* > *Rechtschreibung* listet die Wörterbücher auf, mit einem Knopf zum Herunterladen oder Entfernen für
  jedes.

### Partien zusammenführen und vergleichen
<!-- en: merging-and-comparing-games cb42492c -->

Andere Partien derselben Eröffnung oder zwei kommentierte Kopien einer Partie lassen sich in die Partie auf dem Brett
fürs Studium übernehmen oder neben ihr lesen.

**Zusammenführen.** Strg+K *Eine Partie zusammenführen…* zeigt anstelle der Züge ein Blatt, *Partien mit dieser
zusammenführen*: die letzten Partien (die von Strg+Tab) und die Zwischenablage, wenn sie ein PGN einer oder mehrerer
Partien enthält, zur Wahl mit ↑ ↓. In der Liste der Datenbanken wählen Sie Partien und nutzen Strg+K *Mit der Partie
auf dem Brett zusammenführen*; hat das Brett keine Partie, öffnet sich die erste gewählte dort, und die anderen werden
mit ihr zusammengeführt. Was hinzukommt, erscheint in Blau in einer Vorschau der Notation, eine Zusammenfassung
darunter: *3 Partien: 2 neue Varianten und 1 Untervariante, 129 Züge hinzugefügt*, und was aus jeder Partie wurde.
**Enter** führt zusammen, **Esc** geht zurück. Strg+Z nimmt alles auf einmal zurück, und die Partie wird wie immer erst
mit Strg+S in ihre Datenbank geschrieben.

- **Jede Partie wird zu einer Variante, wo sie die Linie verlässt**, ganz, ihre Spieler, ihr Jahr und ihr Ergebnis in
  einem Kommentar an ihrem Ende: *(6.Le2 cxd4 7.cxd4 Sh6 … 15.Sa4 Da5 Sorel – Vidal, 2019, ½-½)*. Die eigenen
  Kommentare, Symbole und Pfeile der Partie auf diesen Zügen bleiben erhalten, ebenso ihre Varianten, die von ihnen
  abzweigen, als Untervarianten. Haken Sie *jede Variante 10 Halbzüge nach der Abweichung gekürzt* an, um nur die ersten zehn
  Halbzüge zu behalten, nachdem sie die Linie verlässt, *…* vor ihren Spielern; das Kästchen sagt, wie viele Züge das
  hinzufügt.
- **Eine Partie, die einer Variante folgt und sie verlässt**, wird zu einer Untervariante dieser Variante: Die schon im
  Baum stehenden Partien zählen, die vorher zusammengeführten eingeschlossen, und eine Partie kommt dorthin, wo sie die
  tiefste Linie verlässt, der sie gefolgt ist.
- **Eine Partie, die die Linie nie verlässt**, fügt nichts hinzu, und die Zusammenfassung sagt es. Eine, die einer
  Linie bis zu ihrem Ende folgt und weitergeht, wird nach dem letzten Zug dieser Linie hinzugefügt.
- **Partien werden über ihre Züge verfolgt, nicht über ihre Stellungen.** Eine Partie, die eine Stellung der Linie über
  eine andere Zugfolge erreicht (eine Zugumstellung), wird dort zusammengeführt, wo ihre Züge die Linie verlassen.
- **Eine Partie, die in einer anderen Stellung beginnt**, wird nicht zusammengeführt, und die Zusammenfassung sagt es.

**Zwei Kopien einer Partie.** Eine Partie mit denselben Zügen (oder den ersten Zügen der anderen) oder mit denselben
Spielern und demselben Datum, deren Züge sich nur gegen Ende unterscheiden, ist eine Kopie: Die Anmerkungen beider
bleiben auf den gemeinsamen Zügen erhalten. Symbole, Pfeile und Felder werden vereinigt, ohne dasselbe doppelt. Ein
Kommentar, den nur eine Kopie hat, bleibt, wie er ist; zwei verschiedene Kommentare zu einem Zug stehen nacheinander,
der zweite nach dem Namen seines Kommentators (*Plant b4. Moreau: Bereitet b4 vor.*); ein gleicher Kommentar wird
einmal behalten. Ein Kommentar in mehreren Sprachen folgt derselben Regel in jeder Sprache (siehe [Ein Kommentar in
mehreren Sprachen](#ein-kommentar-in-mehreren-sprachen)). Der Kommentator ist der Eintrag Annotator in den Kopfdaten
der Kopie, sonst ihre Datenbank und Nummer, sonst *Kopie 2*. Die Varianten der Kopie werden dort zusammengeführt, wo
sie abzweigen, und ein anderes Ende wird zu einer Variante. Die Kopfdaten der Partie bleiben ihre eigenen.

Mehr als 50 Partien werden im Hintergrund gelesen und zusammengeführt, mit ihrem Fortschritt; Esc bricht ab. Andere
Programme nennen das Partien zusammenführen oder vereinigen.

**Vergleichen.** Strg+K *Vergleichen mit…* bietet die letzten Partien an, die in der Liste der Datenbanken gewählte
Partie und die Partie der Zwischenablage; in der Liste der Datenbanken nimmt Strg+K *Mit der Partie auf dem Brett
vergleichen* die gewählte. Der Tab Züge zeigt dann die beiden Partien nebeneinander, Zug für Zug ausgerichtet: die
Zugnummern, A (die Partie auf dem Brett) und B. Die Züge, bei denen sich die Stellungen unterscheiden, sind orange. Ein
Banner sagt, wo sie sich trennen: *Sie trennen sich bei 11.Lh3 (A) / 11.h5 (B) und treffen sich nicht wieder. B spielt
Lh3 1 Zug später.* Erreicht B eine spätere Stellung von A über eine andere Zugfolge, sagt es, wo sie sich wieder
treffen. Steht die Maus über einem Zug, zeigt er seinen Kommentar und seine Symbole.

Das Brett zeigt weiter A, immer nur eine Partie. Ein Klick auf einen Zug von B zeigt die Stellung von B, *B* in der
Zeile über dem Brett, A unverändert; ein Klick auf das Brett oder Esc gibt A zurück. ← → gehen durch die gewählte
Spalte; **F3** geht zum nächsten Unterschied (wo sie sich trennen, wo eine allein weitergeht, ein Zug, bei dem eine
Anmerkungen hat, die der anderen fehlen), **Umschalt+F3** zum vorigen. Die Analyse bleibt auf der Stellung von A: *A
und B tauschen* macht B zur Partie auf dem Brett, und A kommt zu den letzten Partien. *B hier als Variante übernehmen*
fügt die Züge von B ab der Stelle, an der es A verlässt, als Variante von A hinzu, wie es ein Zusammenführen täte. Bei
zwei Kopien sagt das Banner, was jede mehr hat als die andere (*Dieselben Züge: B hat 4 Kommentare, 2 Varianten und
3 Symbole mehr als A*), ein blauer Punkt markiert diese Züge, und *Zusammenführen* fügt die Anmerkungen von B zu denen
von A hinzu. *Schließen* oder Esc beendet den Vergleich. Andere Programme nennen das Partien vergleichen.

Weder Zusammenführen noch Vergleichen ist während Ihrer eigenen Partie auf Lichess möglich: Beides wartet auf ihr Ende.

### Ein getipptes Partieformular und die Partien einer Veranstaltung
<!-- en: a-score-sheet-typed-and-an-events-games 6343c533 -->

Eine von einem Partieformular auf Papier abgeschriebene Partie wird Zug für Zug im Zugfeld eingetippt (ein Buchstabe
oder eine Ziffer öffnet es, Enter spielt den Zug). Ein Formular hat seine Schreibfehler, und ein Zug, der sich nicht
spielen lässt, hält das Eintippen nicht mehr auf:

- **Ein Zug, wie geschrieben behalten.** Wenn das Zugfeld *Hier kein legaler Zug* sagt, behält **Tab** den Zug so, wie
  er geschrieben ist, am Ende einer Linie, und das Formular geht weiter. Er wartet in Orange nach dem letzten Zug der
  Linie, umrahmt, mit jedem danach getippten Zug: Sobald ein Zug wartet, warten auch die folgenden, bis er repariert
  ist. Eine Zeile unter der Notation sagt, wie viele warten. Nichts geht verloren: Sie werden mit der Partie gespeichert
  (Strg+S, und in ihrem PGN als ein einziger Befehl `[%rs pending "…"]` nach dem letzten Zug der Linie, so
  zurückgelesen, wie sie waren), unter den letzten Partien (Strg+Tab) und in jedem Rückgängig-Schritt behalten.
- **Der Reparaturbereich**, unter dem Zugfeld, sagt, warum der erste wartende Zug nicht spielbar ist (*14.Sd3 ist
  nicht spielbar: Keine Figur (Springer) zieht nach d3*, eine gefesselte Figur, ein abzuwehrendes Schach, zwei Figuren,
  die dorthin ziehen, ein Schlagzeichen ohne etwas zu schlagen…), und bietet die wahrscheinlich gemeinten Züge an: ein
  falsch gelesener Buchstabe (*der Buchstabe L als S gelesen*), ein falsch gelesenes Feld (*das Feld d2 als d3
  gelesen*), das geschriebene oder vergessene Schlagzeichen, eine andere Figur derselben Art, der Zug mit dem nächsten
  derselben Seite vertauscht oder ein davor vergessenes Zugpaar. Jeder sagt, wie weit sich die wartenden Züge dann
  spielen lassen: *alle 46, bis 37.c7* oder *11 Züge, endet bei 20.Dh5*, mit einem Balken. Sie sind nach dieser Zahl
  geordnet; bei gleicher Zahl kommt zuerst die Linie, die direkt nach der Reparatur weniger kostet (das Material zwei
  Halbzüge danach: Ein Zug, der die Dame umsonst hergibt, kommt später), dann ein Buchstabe oder ein Feld vor dem
  Schlagzeichen, einer anderen Figur oder einem Tausch, und ein Paar zuletzt. Ein Paar wird nur angeboten, wenn es das
  Formular mindestens so weit spielen lässt wie das beste der anderen, für höchstens die drei Züge der anderen Seite,
  die es am weitesten spielen lassen. Der gewählte Zug erscheint als Pfeil auf dem Brett, und die Maus über einem
  Kandidaten zeigt seine Züge.
- **Seine Tasten**: **Enter** übernimmt den gewählten Zug (ein leeres Zugfeld übernimmt ihn ebenfalls), **1** bis **4**
  wählen, *Von Hand korrigieren* setzt den ersten wartenden Zug ins Zugfeld, um ihn so zu schreiben, wie er lauten
  soll, **Esc** lässt die wartenden Züge für später warten (*Reparieren* oder Strg+K *Die wartenden Züge reparieren*
  bringt den Bereich zurück), **Strg+Z** nimmt eine Reparatur zurück. Nach einer Reparatur werden die wartenden Züge
  nachgespielt: Die spielbaren werden zu Zügen, und wenn sich ein weiterer nicht spielen lässt, erscheint der Bereich
  wieder für ihn.
- **Ein vergessenes Paar.** Wenn nur ein Zug der anderen Seite den wartenden Zug spielbar macht, sagt der Bereich es:
  *21…Dh4 ist der einzige Zug, nach dem sich Dxh4 so weit spielen lässt*. Werden die vergessenen Züge vorher auf dem
  Brett gespielt, spielen sich die wartenden Züge sofort. Die Züge der Seite am Zug, die davor passen, ordnet Ihre
  Analyse-Engine (eine kurze Suche von einigen Sekunden im Hintergrund, nie während einer Ihrer online gespielten
  Partien), sonst die Partien der Bäume Ihrer Datenbanken, sonst das Alphabet; der erste wird angeboten, und *Ein
  anderer Zug davor…* nimmt den, den Ihr Formular hat.
- **Strg+V** eines ganzen Formulars, das bei einem Zug anhält, spielt die Züge bis dorthin; der Rest wartet in Orange
  und wird ebenso repariert. Das Öffnen einer PGN-Datei liest sie wie bisher: Eine Linie endet bei ihrem ersten
  illegalen Zug.
- **Ein Paar eingefügt oder entfernt.** Die rechte Maustaste auf einem Zug der Notation bietet *Zwei Züge davor
  einfügen…* (das Zugfeld nimmt die zwei Züge, je einen pro Seite: `Rf1 Qh4`) und *Diesen Zug und seine Antwort
  entfernen* an. In beiden Fällen wird der Rest der Linie nachgespielt, seine Kommentare und Zeiten behalten; ein Zug,
  der nicht mehr passt, wartet in Orange, mit demselben Bereich, und eine Variante eines Zugs, der sich nicht mehr
  spielen lässt, fällt weg. *Diesen Zug neu eintippen…* (oder ein Doppelklick auf einen Zug) öffnet darauf das Zugfeld:
  Ein anderer Zug tritt an seine Stelle, und der Rest wird nachgespielt. Strg+Z macht jeden dieser Schritte rückgängig.

**Uhrzeiten.** Eine nach dem Zug im selben Feld getippte Zeit wird mit ihm geschrieben: `Bd3 1:12` ist die Restzeit
nach dem Zug (`[%clk]` im PGN), `Bd3 +3:40` die Zeit, die er gebraucht hat (`[%emt]`). `1:12` wird als Stunden und
Minuten gelesen, wenn das TimeControl der Partie eine Stunde oder mehr angibt oder keines hat, und als Minuten und
Sekunden unter einer Stunde; `1:12:30` ist immer Stunden, Minuten und Sekunden, und die verbrauchte Zeit ist `+m:ss`
oder `+h:mm:ss`. Eine Zeit allein (`1:12`) kommt zum gezeigten Zug. Eine Zeit, die keine ist (`1:72`), wird im Feld
gemeldet, und nichts wird gespielt. Hat die Partie Zeiten, getippt oder gelesen, erscheinen sie klein und grau nach
jedem Zug (nicht neben der Bewertung einer Turnier-Engine, die ihre eigene Zeit nennt) und in den Spielerleisten wie
bei online gespielten Partien. `1-0`, `0-1` oder `1/2` im Zugfeld getippt und Enter ist das Ergebnis der Partie.

**Die Partien einer Veranstaltung.** Strg+K *Die Partien einer Veranstaltung vorbereiten…* zeigt anstelle der Liste
der gewählten Datenbank ein Blatt: die Veranstaltung, ihr Ort, das Datum der ersten Runde und der Abstand der Runden
(alle an einem Tag, jeden Tag, jede Woche), die Bedenkzeit, wie Spieler sie schreiben (`90 min + 30 s`, `90+30`) oder
wie das PGN (`5400+30`), und die Spieler, einer pro Zeile mit ihrer Elo (`Martin, Paul 1920`; Tab ergänzt einen Namen
aus denen der Datenbank). Die Paarungen sind ein Rundenturnier, nach den Berger-Tabellen der FIDE (bei ungerader
Spielerzahl ist in jeder Runde einer spielfrei; alle Partien werden auf einmal erstellt), oder Runde für Runde, wie im
Schweizer System: Runde 1 nach Elo vorgeschlagen (die obere Hälfte gegen die untere) oder so, wie die Spieler
aufgelistet sind (der erste gegen den zweiten…), wobei ein Klick auf zwei Spieler sie tauscht und ⇄ die Farben eines
Bretts; Strg+K *Eine Runde zu … hinzufügen* fügt die nächste Runde hinzu, nach Punkten vorgeschlagen und ebenso
änderbar. Die Vorschau zeigt die Bretter einer Runde und wie viele Partien erstellt werden. **Enter** erstellt sie,
leer, jede mit ihren Kopfdaten: Event, Site, Date ihrer Runde, Round, Board, White, Black, ihre Elo, TimeControl und
Result `*`, auf einmal in die Datenbank geschrieben; **Strg+Z** nimmt sie zurück, solange keine Züge hat; **Esc**
verlässt das Blatt.

Strg+K *Die nächste Partie von … eintippen* öffnet die erste Partie ohne Züge auf dem Brett. Ein Streifen über der
Notation sagt, wo sie steht: *Vereinsmeisterschaft 2024 · Runde 3, Brett 2 · Garcia – Martin · 9 von 28 eingetippt*.
**Strg+Enter** (*Speichern und weiter*) speichert die Partie in der Datenbank und öffnet die nächste ohne Züge, in der
Reihenfolge von Runde und Brett; **Strg+←** und **Strg+→** gehen zur Partie davor und danach. *Runden* klappt das
Raster der Runden und Bretter unter dem Streifen auf: grau eine eingetippte Partie, hervorgehoben die auf dem Brett,
normal eine einzutippende; ein Klick öffnet sie.

### Pfeile und Felder
<!-- en: arrows-and-squares a46e6347 -->

Die rechte Maustaste zeichnet auf dem Brett fürs Studium: Ein Klick färbt ein Feld, ein Ziehen von einem Feld zu einem
anderen zeichnet einen Pfeil, und dasselbe noch einmal entfernt ihn. Standardmäßig grün, rot mit Umschalt, blau mit
Alt, gelb mit beiden. Ein Linksklick auf ein leeres Feld löscht die Markierungen des Zugs. Die Markierungen gehören zum
gezeigten Zug und werden mit der Partie gespeichert (als `[%cal]` und `[%csl]` im PGN). Auf dem 3D-Brett zeichnet die
rechte Maustaste auf dem Brett und dreht daneben die Kamera; die mittlere Maustaste dreht sie ebenfalls.

### Einblendungen: was angreift und deckt
<!-- en: overlays-what-attacks-and-defends e519e88e -->

Alt+O öffnet über dem Brett fürs Studium eine Leiste mit Einblendungen; jede ist ein Knopf und, solange die Leiste offen
ist, eine Ziffer von 1 bis 8, und mehrere können zugleich an sein:

1. *Angegriffen*: die Figuren, die ein Gegner angreift, orange, wenn sie gedeckt sind, rot, wenn sie hängen (ungedeckt
   oder von einer geringerwertigen Figur angegriffen);
2. *Ungedeckt*: die Figuren, die nichts von ihrer eigenen Seite deckt, angegriffen oder nicht, eine graue Scheibe in
   ihrer Ecke;
3. *Kontrolle*: jedes Feld in der Farbe der Seite, die es beherrscht, blau für Weiß und orange für Schwarz, umso
   kräftiger, je stärker sie es beherrscht;
4. *Mobilität*: wie viele Züge jede Figur hat, in ihrer Ecke;
5. *Schwache Felder*: die Löcher vor jedem Lager, Felder, die keiner seiner Bauern mehr decken kann;
6. *Bauern*: die isolierten Bauern, die Doppelbauern und die Freibauern;
7. *Weg*: die Felder, auf denen die Figur unter der Maus in der Partie stand, von ihrem Ausgangsfeld an;
8. *Aufgenommene Figur*: eine aufgenommene Figur, jedes Feld, auf das sie ziehen kann, von der laufenden Analyse
   eingefärbt, grün gut, gelb spielbar, rot schlecht (die Züge ihrer Linien; ohne Analyse nichts).

Die eingeschalteten Einblendungen werden in der Ansicht gespeichert. Während einer online gespielten Partie ist die
Leiste ausgegraut, und nichts wird gezeichnet (Fairplay); während einer Partie gegen eine Engine oder einer Übung ist das
Urteil der aufgenommenen Figur aus. Jede steht auch in Strg+K.

### Ein freies Brett, Chess960, Spiegel und Farben
<!-- en: a-free-board-chess960-mirror-and-colours 4b6ba736 -->

Der Stellungseditor (*Stellung bearbeiten*) hat in einer Ansicht fürs Studium:

- *Transformieren*: *Links-rechts spiegeln* (aus der a-Linie wird die h-Linie), *Oben nach unten, Farben getauscht*
  (dieselbe Stellung von der anderen Seite gesehen, die Seite am Zug mit ihr) und *Farben getauscht* (jeder Stein
  wechselt an seinem Platz die Farbe). Rochade und en passant folgen oder entfallen, wenn sie nicht mehr passen, und der
  Editor sagt es;
- *Chess960*: eine Ausgangsstellung nach ihrer Nummer, 0 bis 959 (518 ist die übliche Stellung), mit *Aufstellen*,
  oder *Zufällig*; die Rochade ist dann wie in Chess960;
- *Freies Brett*: *Fertig* übernimmt dann die Aufstellung, wie sie ist, auch eine, die nicht vorkommen kann (*Als
  Diagramm behalten*), auf die Seite Brett.

Auf einem freien Brett (Strg+K *Freies Brett* öffnet eines mit der gezeigten Stellung) werden die Steine von Hand
gezogen, ohne abwechselnde Züge und ohne Regeln: Ein Klick nimmt einen auf, ein weiterer setzt ihn ab und nimmt, was
dort steht; ein vom Brett gezogener oder mit der rechten Maustaste angeklickter Stein verschwindet. Nichts wird in die
Notation geschrieben, die die Partie behält. *Diagramm kopieren* (Strg+Umschalt+C) legt die Aufstellung als Bild in die
Zwischenablage; *Stellung bearbeiten* bringt sie zurück in den Editor; *Von dieser Stellung aus spielen* startet eine
Partie von ihr aus, sobald sie vorkommen kann (sonst sagt die Prüfung des Editors, warum nicht); *Zurück zur Partie*
verlässt das freie Brett. *Links-rechts spiegeln*, *Oben nach unten*, *Farben getauscht* und *Zufällige
Chess960-Ausgangsstellung* stehen auch in Strg+K.

### Eine Partie automatisch nachspielen
<!-- en: replaying-a-game-by-itself 6418a088 -->

Auf dem Brett fürs Studium spielt die Leertaste oder der Abspielknopf neben den Navigationsknöpfen die Partie ab dem
gezeigten Zug nach, ein Zug alle 1, 2, 4 oder 8 Sekunden (neben dem Knopf gewählt und gespeichert); ein kommentierter
Zug bleibt doppelt so lange stehen. Esc, eine Zugtaste oder ein Klick auf das Brett beendet das Nachspielen, und am Ende
der Linie hält es an. Solange ein Video oder eine Lektion neben der Partie ist, spielt die Leertaste stattdessen dieses
ab oder pausiert es (siehe [Ein Video neben der Partie](#ein-video-neben-der-partie)).

Die Partien der Liste einer Datenbank werden als Vorführung nacheinander nachgespielt: In der Liste nimmt Strg+K *Diese
Partien als Vorführung nachspielen* die gewählten Partien, sonst die Liste, wie sie gefiltert ist. Das Brett füllt die
Seite, mit den Spielern darüber und darunter, dem Zug und dem Platz der Partie in der Liste; nichts muss angeklickt
werden. Die Leertaste pausiert, die Pfeiltaste nach rechts geht zur nächsten Partie, Esc beendet die Vorführung; nach
der letzten Partie beginnt sie von vorn, es sei denn, Strg+K *Die Vorführung: nach der letzten Partie anhalten* wurde
gewählt. Keines von beiden startet während einer online oder gegen eine Engine gespielten Partie.

### Ein Video neben der Partie
<!-- en: a-video-beside-the-game 170d4ac4 -->

Ein anderswo erstelltes Video (eine im Verein gefilmte Lektion, ein Stream, ein mit einem anderen Programm
aufgenommener Kommentar) lässt sich an die Partie auf dem Brett fürs Studium anhängen und neben ihr abspielen, im Takt
ihrer Züge.

**Anhängen.** Strg+K *Ein Video anhängen…* oder *Ein Video anhängen…* im Menü eines Zugs (Rechtsklick in der Notation)
öffnet den Dateidialog des Systems. RookStudio spielt MP4-, MOV-, MKV-, WebM- und Ogg-Dateien, deren Bild in H.264,
HEVC, VP8, VP9 oder AV1 und deren Ton in AAC, MP3, Opus, Vorbis oder FLAC vorliegt; eine andere Datei wird abgelehnt,
mit der Angabe, worin sie vorliegt. Eine Karte auf der Seite zeigt dann ihren Namen, ihre Größe und ihre Länge und
zwei Möglichkeiten:

- *Neben die Datenbank kopieren* (der Standard): Der Medienordner der Partie behält eine eigene Kopie, die mit der
  Datenbank verschoben wird. Eine große Datei wird im Hintergrund kopiert, mit ihrem Fortschritt; Esc bricht das
  Kopieren ab.
- *Lassen, wo es ist*: Nichts wird kopiert, und die Partie verweist auf die Datei dort, wo sie liegt. Wird die Datei
  verschoben oder gelöscht, sagt es der Videobereich und bietet *Suchen…* an.

Enter hängt es an, Esc bricht ab. Die Partie hat dann einen Kopfdateneintrag `[Media "…"]`, den andere Programme
ignorieren; Strg+S speichert ihn mit der Partie, wie jede Änderung.

**Wo es liegt.** Neben der Datenbank, in einem eigenen Ordner: *Club 2024.fcgdb.media/k3v9x2qd/* (die Buchstaben sind
die der Partie, einmal gewählt). Eine Partie einer PGN-Datei behält ihre Medien neben der Datei (*games.pgn.media/…*).
Eine noch nirgends gespeicherte Partie behält sie in Ihrem Profil, bis sie in einer Datenbank gespeichert wird, wohin
die Medien mitgehen; eine PGN-Datei, in der sie gespeichert wird, bekommt eine Kopie daneben. Der Ordner enthält das
Video (wenn kopiert) und `media.json`, das sagt, wo das Video liegt und wann jeder Zug erreicht wird.

**Ansehen.** Das Video sitzt über den Tabs der Spalte, in der Breite der Spalte, nicht höher als etwa 40 % des
Fensters, und niedriger, wenn die Züge den Platz brauchen: Darunter behält die Notation etwa acht Zeilen Züge, auf
einem größeren Fenster ein Viertel des Fensters. Wäre das Video kleiner als 120 Pixel, machen die Symbolleisten des Tabs
Züge und sein Absatz mit den Tasten den Zügen Platz: *Symbole ▸* bringt die Leisten zurück, und die Tasten stehen im
Tooltip von *(?)* daneben und unter F1. In einem Fenster, das selbst dafür zu klein ist, klappt sich das Video von
selbst auf seinen Titel zu, während sein Ton und das Mitgehen des Bretts weiterlaufen; sein Pfeil zeigt es trotzdem mit
120 Pixeln. Der Pfeil links davon klappt es zu (sein Ton läuft weiter), und × schließt es (Strg+K *Das Video zeigen*
öffnet es wieder). Das Brett bleibt, wo es ist: immer nur eine Partie. Unter dem Brett:

- *−10 s*, *▶ 06:40 / 18:05* (abspielen oder pausieren), *+10 s* und *1× · 1.5×*: Bei 1.5× behält die Stimme ihre
  Tonhöhe;
- die Zeitleiste: Ein Klick oder ein Ziehen springt dorthin; ein Strich markiert jeden damit synchronisierten Zug.

<kbd>Leertaste</kbd> spielt ab und pausiert, solange das Video da ist (sonst spielt sie die Partie automatisch nach),
<kbd>Umschalt</kbd>+<kbd>←</kbd> und <kbd>Umschalt</kbd>+<kbd>→</kbd> gehen zehn Sekunden zurück und vor; diese Tasten
lassen sich ändern (siehe [Ihre Tasten und die Einstellungen zurück auf
Standard](#ihre-tasten-und-die-einstellungen-zurück-auf-standard)). Das Video pausiert, wenn das Brett verlassen wird.

**Mit den Zügen synchronisieren.** Schalten Sie *Mit den Zügen synchronisieren* über dem Video ein und spielen Sie es
ab: Wenn im Video ein Zug erreicht ist, klicken Sie ihn in der Notation an oder drücken Sie <kbd>→</kbd>, um zum
nächsten Zug zu gehen. Der Zug wird bei der Zeit des Videos markiert: *▶ 6:40* klein und blau davor. Ein Rechtsklick
auf die Zeitmarke oder auf den Zug bietet *Seine Zeit entfernen* an. Schalten Sie *Mit den Zügen synchronisieren* zum
Ansehen aus.

**Abspielen.** Ist die Synchronisation aus und läuft das Video, geht das Brett zum letzten markierten Zug, dessen Zeit
vergangen ist, und die Notation zeigt ihn. Ein Klick auf einen markierten Zug oder auf sein *▶ 6:40* springt zu seinem
Moment im Video; ein Zug ohne Zeitmarke tut nichts am Video. Eine Zeitmarke bleibt auf ihrem Zug, was auch immer
anderswo in der Partie hinzugefügt, gelöscht oder kommentiert wird; sie geht nur verloren, wenn ein Zug geändert wird,
der zu ihr führt.

**Kopien und Löschungen.** Eine als Kopie in einer anderen Datenbank gespeicherte Partie (Strg+Umschalt+S) oder eine von
der Seite Datenbanken dorthin kopierte nimmt eine Kopie ihres Medienordners mit: Die beiden Partien teilen nichts. Eine
Kopie in derselben Datenbank bekommt einen eigenen Ordner. Das Löschen einer Partie lässt ihren Medienordner neben der
Datenbank, auch nachdem die Datenbank komprimiert wurde: Löschen Sie den Ordner selbst, wenn Sie ihn nicht mehr
brauchen.

**Die Seite der Partie.** *Exportieren…*, *HTML-Seite*: Eine Partie mit einem Video wird als Ordner gespeichert,
`index.html` und das Video daneben (hineinkopiert, auch wenn es verknüpft war). Im Browser folgt das Brett dem Video
wie in RookStudio, und ein Klick auf einen markierten Zug springt zu seinem Moment; die Leertaste spielt ab und
pausiert. Eine Partie ohne Video bleibt eine einzige Datei. Das PDF druckt die Partie ohne das Video.

Während Ihrer eigenen Partie auf Lichess bleibt der Videobereich geschlossen. Andere Programme nennen das Medien an eine
Partie anhängen oder Videosynchronisation.

### Eine auf dem Brett aufgenommene Lektion
<!-- en: a-lesson-recorded-on-the-board f8c28c33 -->

Ein Trainer erklärt eine Partie laut. Auf dem Brett fürs Studium nimmt RookStudio die Stimme und das Brett zusammen auf:
die gespielten Züge, die gezeichneten Pfeile und Felder und das Vor- und Zurückgehen durch die Partie, jeweils in seinem
Moment. Beim Abspielen folgt das Brett der Stimme, und ein Klick auf einen Zug springt zu dem Moment, in dem er gezeigt
wurde. Nichts verlässt den Computer.

**Das Mikrofon.** *Einstellungen* > *Darstellung* > *Mikrofon*, unter den Tönen: der Standard des Systems oder ein
Mikrofon nach seinem Namen (↻ sucht ein gerade angeschlossenes). *Das Mikrofon testen* zeigt seinen Pegel, während Sie
sprechen; nichts wird aufgenommen, und der Test endet, wenn Sie die Seite verlassen. Unter macOS fragt das System
einmal, ob RookStudio das Mikrofon verwenden darf; unter Windows wird ein für Desktop-Apps gesperrtes Mikrofon in
Windows unter *Einstellungen › Datenschutz und Sicherheit › Mikrofon* erlaubt. Lässt sich das Mikrofon nicht finden
oder öffnen, zeigt Strg+R eine Karte, die sagt, welches und wo es gewählt wird, und *Die Einstellung Mikrofon öffnen*
führt dorthin.

**Aufnehmen.** <kbd>Strg</kbd>+<kbd>R</kbd> auf dem Brett startet. Unter dem Brett die Aufnahmeleiste: ein roter Punkt,
solange das Mikrofon zuhört, *Aufnahme 04:12*, das Kapitel (*Kapitel 2 · Der Plan von Schwarz*), der Name des Mikrofons
und sein Pegel. Bei einer Partie, die schon ein Video oder eine Lektion hat, listet der Bereich über den Tabs der Spalte
währenddessen die bisherigen Kapitel der Lektion auf; das Video wartet auf das Ende der Aufnahme. Dann erklären Sie und
benutzen das Brett wie gewohnt:

- die Züge, die Sie spielen, kommen in die Partie, wo Sie sie spielen, als Varianten, wenn sie sie verlassen;
- die Pfeile und Felder, die Sie zeichnen (rechte Maustaste: Umschalt rot, Alt blau, beide gelb), werden aufgenommen,
  während Sie sie zeichnen;
- das Vor- und Zurückgehen (die Pfeiltasten, ein Klick auf einen Zug) wird ebenfalls aufgenommen: Das Abspielen folgt
  ihm.

*Pause* hält die Stimme und ihre Uhr an; *Fortsetzen* macht weiter. *Neues Kapitel* (<kbd>Alt</kbd>+<kbd>C</kbd>
während der Aufnahme) beginnt in diesem Moment ein Kapitel: Sein Titel wird direkt eingetippt, und Enter übernimmt ihn;
Esc behält seinen Standardnamen, *Kapitel 3*, den die Leiste dann allein zeigt (*Kapitel 3*, und *Kapitel 2 · Der Plan
von Schwarz*, sobald benannt). Sie können währenddessen Kommentare schreiben; sie werden behalten, nicht aufgenommen.
Das Rückgängigmachen und Löschen von Zügen wird während der Aufnahme abgelehnt, da es umschreiben würde, was die
Lektion schon gesagt hat. Noch einmal <kbd>Strg</kbd>+<kbd>R</kbd> (oder *Stopp*) beendet die Aufnahme; der Bereich
spielt sie dann ab oder zeigt wieder das Video, wenn er vorher eines zeigte, die Lektion einen Klick entfernt auf
*Lektion · Video*. Danach nimmt <kbd>Strg</kbd>+<kbd>Z</kbd> alle von der Aufnahme hinzugefügten Züge in einem Schritt
zurück; die Stimme und was sie auf dem Brett zeigte, bleiben, und die Momente, die einen nicht mehr in der Partie
stehenden Zug zeigen, werden beim Abspielen übersprungen, was einmal gesagt wird.

Eine Partie hat eine Lektion. <kbd>Strg</kbd>+<kbd>R</kbd> auf einer Partie, die schon eine hat, setzt sie an ihrem
Ende fort, in einem neuen Kapitel, und die Leiste sagt es.

**Wo sie liegt.** Im Medienordner der Partie, neben ihrer Datenbank (siehe [Ein Video neben der
Partie](#ein-video-neben-der-partie)): die Stimme (Ogg Opus, etwa 11 MB pro Stunde) und was sie auf dem Brett zeigte,
Moment für Moment, mit ihren Kapiteln in `media.json`. Die Partie nennt ihren Ordner in ihrem Kopfdateneintrag
`[Media "…"]`; speichern Sie die Partie (Strg+S) wie bei jeder Änderung. Die Stimme und die Änderungen des Bretts werden
geschrieben, wie sie kommen: Hält RookStudio oder der Computer während einer Aufnahme an, gehen höchstens einige
Sekunden verloren, und wenn die Partie das nächste Mal auf dem Brett ist, bietet eine Karte *Eine Aufnahme wurde bei
12:40 unterbrochen* an: *Behalten* (ihre Züge kehren in die Partie zurück) oder *Entfernen*, wobei die zu löschenden
Dateien zuerst genannt werden.

**Abspielen.** Der Bereich spielt die Lektion mit den Steuerelementen des Videos ab: *−10 s*, *▶ 06:40 / 18:05*,
*+10 s*, *1× · 1.5×* und die Zeitleiste, ein Strich bei jedem Kapitel. Statt eines Bildes die Kapitel: *1 ·
Französisch, Vorstoßvariante (0:00)*, *Kapitel 2 (4:00)* für eines, das seinen Standardnamen behalten hat…, das
aktuelle in Blau, jedes einen Klick entfernt. Das Brett folgt der Stimme: seine Stellungen, Pfeile und Felder, wie sie
waren. Ein Klick auf einen Zug springt zum ersten Moment, in dem die Lektion ihn zeigte (sein Tooltip sagt, wann); ein
Zug, den sie nie zeigte, tut nichts. *▶ 6:40* vor einem Zug markiert sparsam den ersten Zug jedes Kapitels und die
Züge, bei denen die Lektion beim ersten Zeigen zehn Sekunden oder länger verweilt, wo die Stimme über sie spricht.
<kbd>Leertaste</kbd> spielt ab und pausiert, <kbd>Umschalt</kbd>+<kbd>←</kbd> und <kbd>Umschalt</kbd>+<kbd>→</kbd> gehen
zehn Sekunden zurück und vor, <kbd>Alt</kbd>+<kbd>←</kbd> und <kbd>Alt</kbd>+<kbd>→</kbd> gehen zum vorigen und zum
nächsten Kapitel (auch in Strg+K). Ihre eigenen Gesten auf dem Brett pausieren die Lektion und wirken wie gewohnt; ▶
macht dort weiter, wo sie war. Eine Partie mit einem Video und einer Lektion spielt eines nach dem anderen: *Lektion ·
Video* im Titel des Bereichs, ein Klick auf das andere wählt es.

**Entfernen.** Strg+K *Die Lektion entfernen…* oder dieselbe Zeile im Menü eines Zugs: Eine Karte zeigt ihre Länge,
ihre Kapitel, wie viele Brettänderungen sie enthält, und die zu löschenden Dateien; Enter entfernt sie. Die von ihr
hinzugefügten Züge bleiben in der Partie, und ein angehängtes Video bleibt.

**Die Seite der Partie.** *Exportieren…*, *HTML-Seite*: Eine Partie mit einer Lektion wird als Ordner gespeichert,
`index.html`, die Stimme und die Bilder daneben. Im Browser wird die Lektion wie in RookStudio abgespielt: Das Brett
folgt der Stimme (Züge, Pfeile, Felder), die Kapitel werden aufgelistet, ein Klick auf einen Zug springt zu seinem
Moment, Leertaste und Umschalt+Pfeiltasten funktionieren. Das PDF druckt die Partie und ihre Bilder, nicht die Lektion.

Während Ihrer eigenen Partie auf Lichess gibt es keine Aufnahme und keinen Abspielbereich. Andere Programme nennen das
eine Bildschirmaufnahme, ein Voice-over oder einen Audiokommentar.

### Ein Bild in einem Kommentar
<!-- en: a-picture-in-a-comment a019012d -->

Ein Foto des Turniersaals, ein Scan eines Partieformulars, eine Zeichnung: Ein Kommentar kann darunter ein Bild zeigen.

Beim Schreiben eines Kommentars öffnet <kbd>Strg</kbd>+<kbd>L</kbd> die Karte der Links: Wählen Sie *Ein Bild…*, tippen
Sie seine Bildunterschrift ein, wenn Sie möchten (keine geht auch), dann *Das Bild wählen…*: Der Dateidialog des
Systems nimmt eine JPEG- oder PNG-Datei. RookStudio kopiert sie in den Medienordner der Partie (*pictures/*), und der
Kommentar behält einen Befehl, der sie nennt, `[%rs picture "pictures/round3.jpg" "caption"]`, den andere Programme
weglassen. Enter übernimmt den Kommentar.

Das Bild erscheint unter dem Kommentar in der Notation, etwa 96 Pixel hoch, seine Bildunterschrift darunter. Ein Klick
vergrößert es über der Notation; ein Klick oder Esc bringt die Züge zurück. Ein Rechtsklick bietet *Das Bild aus dem
Kommentar nehmen* an (seine Datei bleibt im Ordner). Ein Bild, dessen Datei fehlt, zeigt seinen Namen und *Suchen…*,
was die von Ihnen gewählte Datei dorthin legt, wo der Kommentar sie erwartet.

Die Seite der Partie (*Exportieren…*, *HTML-Seite*) wird zu einem Ordner mit ihren Bildern, ein Klick vergrößert sie
auf der Seite; das PDF druckt sie unter ihren Kommentaren.

### Kopfdaten
<!-- en: headers 4e8fbaae -->

Die Titelzeile oben in der Notation nennt die Spieler, ihre Elo, die Veranstaltung, die Runde, das Datum und das
Ergebnis; ein Klick darauf oder Alt+H klappt die Kopfdaten an Ort und Stelle auf. Tab geht zum nächsten Feld und
ergänzt einen Namen aus denen der Datenbank; ein Datum, das keines ist, wird gemeldet (`YYYY.MM.DD`, mit `??` für
Unbekanntes); das Ergebnis wird mit einem Klick gewählt; der ECO-Code wird aus den Zügen vorgeschlagen (die
Eröffnungsnamen von Lichess) und beim Speichern von selbst eingetragen, wenn er fehlt. Die übrigen Kopfdaten erscheinen,
wie die Partie sie hat, und ein weiteres Feld wird über seinen Namen hinzugefügt. Jedes geänderte Feld ist eine
Änderung (Strg+Z); Enter klappt die Kopfdaten zu, Esc gibt dem Feld seinen Wert zurück.

### Eine Partie speichern
<!-- en: saving-a-game d955858a -->

Strg+S speichert die Partie dort, wo sie hingehört: Eine aus einer Datenbank geöffnete Partie geht unter ihrer Nummer
dorthin zurück; eine Partie einer PGN-Datei geht an ihrer Stelle in die Datei zurück (die Datei wird sofort neu
geschrieben, ihre anderen Partien unverändert). Jede andere Partie öffnet unter *Speichern* ein Menü, in dem Enter die
erste Zeile nimmt: eine Ihrer Datenbanken (die vom letzten Mal zuerst), eine neue PGN-Datei oder das Ende einer
PGN-Datei. Strg+Umschalt+S speichert eine Kopie jeder Partie anderswo. Eine Partie ohne Spieler öffnet zuerst ihre
Kopfdaten. Die Medien einer Partie (ihr Video, ihre Lektion, die Bilder ihrer Kommentare) gehen mit ihr, und eine
Kopie nimmt eine Kopie davon mit: siehe [Ein Video neben der Partie](#ein-video-neben-der-partie).

Eine Datenbank, in die ein anderes Programm schreibt, ist währenddessen schreibgeschützt: Die Partie bleibt hier
geändert, bis sie gespeichert werden kann.

### Stellungen und Partien zu Lichess
<!-- en: positions-and-games-to-lichess 1fc6bb1d -->

**lichess.org…** unter dem Brett schickt die Stellung oder die Partie an Lichess; jede Aktion sagt, was sie sendet. *Die
Stellung auf lichess.org öffnen* öffnet das Analysebrett von Lichess mit ihr im Browser: Die Stellung steht in der
Adresse, sonst nichts. *Die Partie teilen* importiert sie ohne Konto auf Lichess und kopiert ihre Adresse: Wer die
Adresse hat, sieht die Partie, auch die Namen ihrer Spieler. *Die Stellung ausspielen lassen*, mit einer Bedenkzeit (3+2
bis 30+20 oder Tage pro Zug), erstellt eine offene Herausforderung aus der Stellung: ein Link für jede Seite, an ihren
Spieler zu senden; eine solche Partie ist nicht gewertet. *Lesezeichen für die Partie auf Lichess setzen*, für eine
Partie, die von dort stammt, legt sie in Ihre Lesezeichen: Es sendet die ID der Partie mit Ihrem Token und bittet
Lichess einmal um die Berechtigung, Ihre Einstellungen zu ändern. *An eine Lichess-Studie…* sendet die Partie in eine
Ihrer Studien oder in eine neue (siehe [Ihre Lichess-Studien](#ihre-lichess-studien)).

Während Sie eine Partie auf Lichess spielen, berührt keine dieser Aktionen ihre Variante: Eine Stellung auf dem Weg zu
ihrer Stellung oder die Partie, die durch sie geht, verlässt den Computer nicht (siehe [Fairplay](#fairplay)). Der Rest
bleibt möglich.

### Letzte Partien und die Liste
<!-- en: recent-games-and-the-list ba602f73 -->

Strg+Tab zeigt die letzten Partien, die auf dem Brett zuerst (höchstens zwölf): Strg+Tab noch einmal geht in der Liste
nach unten, Strg+Umschalt+Tab nach oben, und Loslassen von Strg öffnet die gewählte Partie, mit ihrer Liste, ihrer
Datei, ihren Änderungen und ihrem Rückgängig-Verlauf. Eine Partie mit nicht gespeicherten Änderungen bleibt, wie sie
ist, bis Sie zu ihr zurückkommen. *Zuletzt* im Streifen listet sie ebenfalls auf: Ein Klick öffnet eine, und die rechte
Maustaste auf einer geänderten verwirft ihre Änderungen (Strg+Y stellt sie wieder her).

Eine aus der Liste einer Datenbank geöffnete Partie behält ihren Platz darin: Strg+← und Strg+→ öffnen die vorige und
die nächste Partie der Liste oder ihres Filters, beim selben Zug, wenn die Partie durch die gezeigte Stellung geht.

### Der Tab Baum
<!-- en: the-tree-tab 33be3133 -->

Der Tab Baum zeigt die von der gezeigten Stellung aus gespielten Züge: ihre Partien, die Anteile der Siege von Weiß,
der Remis und der Siege von Schwarz, die Punktzahl, die durchschnittliche Elo, die Performance der Seite am Zug (nach
der Tabelle der FIDE) und das letzte Jahr, in dem der Zug gespielt wurde. Seine Quellen sind Chips über den Zügen:

- **Meine Datenbanken**: Ihre Datenbanken zusammengerechnet, Zug für Zug (die rechte Maustaste wählt, welche; der Anteil
  jeder erscheint unter dem Mauszeiger über den Partien);
- jede Datenbank, deren Eröffnungsbaum erstellt ist, und jedes Polyglot-Buch der Bibliothek;
- **Meister (Lichess)**, **Lichess** (die rechte Maustaste wählt seine Bedenkzeiten und Wertungen) und der Spieler,
  dessen Partien Sie importiert haben: der Eröffnungsexplorer von Lichess, der ein verknüpftes Konto braucht (siehe [Ihr
  Konto verknüpfen](#ihr-konto-verknüpfen)).

Der Zug unter der Maus oder der mit ↑ ↓ gewählte erscheint als blauer Pfeil auf dem Brett; ein Klick oder Enter spielt
ihn, und `*` oder sein Stern markiert ihn im aktiven Repertoire (siehe [Die Seite Eröffnungen](#die-seite-eröffnungen)).
Verlässt die Variante der Partie die Datenbank, sagt der Tab, bei welchem Zug, und ob dieser Zug eine **Neuerung** ist,
wie eine Stellungssuche bestätigt (*Letzte bekannte Stellung zeigen*). Der Baum einer Datenbank wird nach jedem Import
erstellt, und erneut im Hintergrund, nachdem eine Partie in sie gespeichert wurde, mit seinem Fortschritt und
*Abbrechen*. Die Notizen Ihrer Theoriestudien kommen mit den Zügen, egal aus welcher Quelle: eine Spalte *Theorie* und
*Was Ihre Studien sagen* unter den Zügen (siehe [Theoriestudien](#theoriestudien)). *Bericht zu dieser Stellung*, rechts
neben den Partien, öffnet ihren Eröffnungsbericht (siehe [Der Eröffnungsbericht](#der-eröffnungsbericht)); die Glocke
daneben verfolgt die Stellung (siehe [In Ihren Varianten und verfolgte
Stellungen](#in-ihren-varianten-und-verfolgte-stellungen)). Die Eröffnung der Stellung, mit den Namen von Lichess,
erscheint über den Zügen, egal aus welcher Quelle, und unter dem Brett; ein Klick zeigt sie im Katalog (siehe [Der
Eröffnungskatalog](#der-eröffnungskatalog)).

### Referenzpartien
<!-- en: reference-games 28f65a51 -->

Der Tab Referenzen sucht im Hintergrund die stärksten Partien der Stellung in Ihren Datenbanken: die stärksten zuerst
(nach der mittleren Wertung der Spieler), dann die neuesten; ein Klick öffnet eine. Früh in der Eröffnung erreichen zu
viele Partien die Stellung, um nach den stärksten zu suchen: Der Tab Baum sagt mehr. *Alle Partien der Stellung in „…“*
listet sie in der Datenbank auf. Um sie in die Partie zu schreiben, siehe [Eine mit früheren Partien annotierte
Partie](#eine-mit-früheren-partien-annotierte-partie).

### Der Tab Endspiele
<!-- en: the-endgames-tab 330bcfca -->

Der sechste Tab des Bretts fürs Studium, Alt+6, sagt, was die Endspieldatenbanken zur gezeigten Stellung sagen, sobald
sieben Steine oder weniger übrig sind, oder acht mit je einem Bauern jeder Seite auf einer Linie (die op1-Tablebases von
Lichess); darüber hinaus ist er abgeblendet und sagt es, wenn er gewählt wird. Oben das Urteil (*Weiß gewinnt*,
*Remis*, *Gewonnen für Weiß, aber remis durch die 50-Züge-Regel*), woher es stammt und wie weit das Ende entfernt ist:
die Züge bis zum Matt bis sechs Steine (DTM, wie andere Programme es nennen), bei sieben die Züge bis zu einem Schlag-
oder Bauernzug (DTZ), bei acht die Züge bis zum nächsten Schlagen, zur nächsten Umwandlung oder zum Matt (DTC). Dann
die Züge, gruppiert nach dem Ergebnis, das sie der Seite lassen, die sie spielt, die besten zuerst: *Den Gewinn
halten*, *Das Remis halten*, *Den Gewinn verschenken: Remis*, *Verlieren*… Ein Zug, der das Ergebnis verdirbt, wird
mit Begründung genannt: die Antwort, die ihn widerlegt, und was die Tablebases dann sagen (*→ 52…Kxh7 · Schwarz
gewinnt: Matt in 19 Zügen*). Ein Zug unter der Maus zeigt seine Hauptvariante auf dem Brett; ein Klick spielt ihn, als
Variante, wenn die Partie anders weiterging, wie auf dem Brett. Geht die Partie von der Stellung aus weiter, sagt der
Assistent, was ihr Zug bewirkt hat, von den Tablebases unterrichtet (auf Englisch oder Französisch: *52.Rxh7 loses:
after 52…Kxh7, the tables give Black mate in 19 moves. 52.g5 kept the theoretical draw (7-piece tables).*), nur aus
ihren Urteilen geschrieben: Er sagt es nur, wenn sie es sagen.

Ihre Tablebases auf der Festplatte antworten zuerst (Syzygy, die, die die Abschätzung der Turniere und die Endspiele der
Seite Training verwenden: ihr Urteil und die Züge bis zu einem Schlag- oder Bauernzug, keine Entfernung zum Matt); die
von Lichess beantworten die Stellungen, die ihnen fehlen, sobald erlaubt. Beim ersten Mal fragt der Tab: für diese
Stellung, immer oder nicht jetzt (*Immer* lässt sich auf der Seite Lichess unter *Online für die Analyse* ändern). Nur
die FEN der Stellung geht an tablebase.lichess.ovh, ohne Konto, eine Anfrage nach der anderen: die Stellung, die Sie
ansehen, und die Hauptvarianten ihrer Züge, zuerst die, die das Ergebnis verderben, die anderen, wenn sie unter der Maus
sind. Jede Antwort wird in Ihrem Profil gespeichert und nie erneut abgefragt. Der Tab Analyse behält das Urteil und
seine Entfernung, mit einem Link zu diesem Tab. Der Tab ist gesperrt, solange eine Ihrer Partien auf Lichess gespielt
wird, wie der Tab Analyse, und während einer Partie gegen eine Engine bis zu ihrem Ende ausgeblendet.

### Mehr vom Explorer
<!-- en: the-explorer-more 1471aca0 -->

Mit den Quellen von Lichess im Tab Baum erscheinen **die Partien, die der Explorer nennt**, unter den Zügen: die
Meisterpartien, die die Stellung erreichen (*Meisterpartien*), oder die starken auf Lichess gespielten; ein Klick fragt
Lichess nach der Partie und öffnet sie auf dem Brett, bei der Stellung, die der Baum zeigte.

Mit der Quelle *Lichess* (alle ihre Spieler) fragt *Jeder Zug Monat für Monat* Lichess für jeden aufgelisteten Zug, wie
viele Partien ihn Monat für Monat gespielt haben: eine Linie seiner letzten zwei Jahre in der Spalte *Pro Monat*, grün,
wenn er zuletzt häufiger gespielt wird, rot, wenn seltener; unter der Maus seine Partien der letzten sechs Monate
gegenüber den sechs davor. Die Zusammenfassung sagt dasselbe über die Stellung. Das kostet eine Anfrage pro Zug, deshalb
bleibt es aus, bis es verlangt wird; der Explorer der Meister hat keine Monate.

### Der Eröffnungsbericht
<!-- en: the-opening-report afcea637 -->

Der **Eröffnungsbericht** einer Stellung stellt zusammen, was Ihre Datenbanken über sie wissen. Er öffnet sich über
*Bericht zu dieser Stellung* im Tab Baum, über eine Variante der Seite Eröffnungen (die rechte Maustaste auf einer
Lücke: *Eröffnungsbericht*), über den Katalog (*Der Eröffnungsbericht*) und über Strg+K, *Eröffnungsbericht*; er
erscheint anstelle der Seite Brett, und Esc geht zurück zur Stellung. Er wird bei jedem Öffnen neu erstellt, im
Hintergrund mit niedriger Priorität, Abschnitt für Abschnitt mit seinem Fortschritt und *Abbrechen*: ein Bruchteil einer
Sekunde für die meisten Stellungen, etwa eine Sekunde für eine mit Millionen von Partien.

Oben: die Stellung, ihre Eröffnung (die benannten Eröffnungen von Lichess) und die Züge, die dorthin führen; dann ihre
Quellen, die des Tabs Baum: Ihre Datenbanken, deren Eröffnungsbaum erstellt ist (die, die *Meine Datenbanken*
zusammenzählt), mit ihren Partien; **Meister (Lichess)** und **Lichess** mit den Bedenkzeiten und Wertungen des Tabs
Baum, angehakt, wenn der Tab Baum sie zeigt, oder per Klick (sie fragen den Explorer von Lichess nach der Stellung, wie
der Tab Baum, und brauchen ein verknüpftes Konto); und woher die Bewertungen stammen. *Ins Repertoire* fügt die erste
Hauptvariante dem aktiven Repertoire hinzu (Strg+Z nimmt sie wieder heraus); *Drucken…* macht aus dem Bericht ein PDF,
seine Zusammenfassung als die des Assistenten markiert, und *HTML-Seite* eine eigene Seite, deren Hauptvarianten sich
auf einem Brett nachspielen lassen (siehe [Exportieren und drucken](#exportieren-und-drucken)). Sechs Abschnitte folgen
(Strg+Bild↓ und Strg+Bild↑ gehen von einem zum nächsten):

- **Linien**: die von der Stellung aus gespielten Züge mit den Zahlen des Tabs Baum (Partien, Gewinne von Weiß, Remis
  und Gewinne von Schwarz, Punktzahl, Elo-Schnitt, Performance, letztes Jahr) und einer Bewertung: der von Lichess,
  offline aufbewahrt (siehe [Die Bewertungen von Lichess, offline](#die-bewertungen-von-lichess-offline)), sonst der
  der Engine der Analyse (eine Million Knoten auf einem Thread, für die ersten fünf Züge ohne eine); Quelle und Tiefe
  unter dem Mauszeiger. Ein Klick, oder ↑ ↓ und Enter, spielt den Zug auf der Seite Brett. Dann die
  **Hauptvarianten**: die meistgespielten Fortsetzungen, solange sie ein Fünftel der Partien ihres ersten Zugs
  behalten, mit den Partien, die ihr Ende erreichen, und dem Ergebnis von Weiß; ein Klick zeigt eine auf der Seite
  Brett;
- **Pläne und Strukturen**: die Bauernstrukturen beim 20. Zug (zehn Züge weiter bei einer späteren Stellung) in den
  Partien der Stellung, wie die Fakten des Assistenten sie benennen, *schon auf dem Brett*, wenn die Stellung bereits
  eine hat; und was die Spieler in den nächsten fünfzehn Zügen tun: die Bauernvorstöße (einer, oder zwei
  hintereinander: *b4 dann b5*) und die Routen der Figuren (so wie die Suche Manöver einer Figur folgt), die in einem
  Zehntel der Partien oder mehr gespielt werden, drei für jede Seite, mit ihrem Anteil und dem Ergebnis von Weiß. Ein
  Plan, den die Fakten des Assistenten kennen, wird benannt (*Der Minoritätsangriff: b4 dann b5*). Das sind
  Häufigkeiten, keine Ratschläge; sie brauchen 50 Partien, und eine Stellung mit mehr als 20.000 Partien wird in einer
  gleichmäßig verteilten Stichprobe davon gezählt. Ein Klick zeigt diese Partien in der Liste;
- **Schlüsselpartien**: die stärkste (die höchste durchschnittliche Wertung der Spieler), die jüngste mit 2500 und mehr
  im Schnitt und die erste Partie einer seither wiederholten Neuerung, jede mit Begründung und dem Plan, den sie spielt;
  *Öffnen* zeigt sie auf der Seite Brett bei der Stellung (*Zurück zum Bericht* kehrt zurück);
- **Neuerungen**: entlang der Hauptvarianten die Züge, die in den letzten fünf Jahren Ihrer Datenbanken zum ersten Mal
  gespielt und seither wiederholt wurden, mit ihrem ersten Jahr, wie oft sie wiederholt wurden, und ihrem Ergebnis; und
  Ihre eigene Partie, die dort Ihre Datenbanken verlassen hat (Ihre Namen sind die aus *Einstellungen › Ihre Namen*).
  Das erste Jahr eines Zugs stammt aus den Bäumen, die jede Partie enthalten, die seine Stellung in ihren ersten 60
  Halbzügen erreicht; Ihre Partie wird durch eine Suche der Stellung bestätigt, so wie der Tab Baum eine Neuerung
  bestätigt;
- **Charakter**: welche Art von Partien die Stellung ergibt, in Zahlen aus ihren Partien (siehe [Der Charakter einer
  Eröffnung](#der-charakter-einer-eröffnung));
- **Zusammenfassung**: die Zusammenfassung des Berichts durch den Assistenten, von seinem Modell nur aus den Zahlen
  und Fakten des Berichts geschrieben (siehe [Die Zusammenfassung des Berichts](#die-zusammenfassung-des-berichts)).

Eine Stellung, die weniger als 50 Partien erreichen, gibt ihre Züge und Partien an, ohne Pläne und Strukturen (*Die
Lichess-Spieler als Quelle hinzufügen*). Ohne eine Datenbank, deren Baum ihre Partien abdeckt, entsteht der Bericht aus
den Meistern von Lichess, mit *Den Baum von „…“ neu erstellen* und *Eine Datenbank importieren*. Offline antworten Ihre
Datenbanken und die offline aufbewahrten Bewertungen, und die Lichess-Quellen zeigen die letzten Zahlen, die der Bericht
für die Stellung aufbewahrt hat, mit Datum. Ohne Engine und ohne offline aufbewahrte Bewertungen von Lichess bleiben die
Bewertungen leer, und die Zusammenfassung sagt nichts über sie (*Gaia herunterladen…*). Solange eine Ihrer Partien live
auf Lichess gespielt wird, ist der Bericht gesperrt und kommt an ihrem Ende von selbst zurück; bei der Stellung einer
Fernpartie bleiben die Varianten und Zahlen Ihrer Datenbanken (Lichess erlaubt ein Buch und eine Datenbank), die
Bewertungen, der Explorer von Lichess und die Zusammenfassung warten. Nichts verlässt den Computer außer dem, was der
Tab Baum sendet: die angehakten Lichess-Quellen.

### Der Charakter einer Eröffnung
<!-- en: an-openings-character cb3e97a6 -->

Der Tab **Charakter** des Eröffnungsberichts sagt, zu welcher Art von Partien die Stellung führt, als Zahlen aus ihren
Partien, nie als Ratschlag. Er zählt die Partien, in denen auch die Pläne und Strukturen gezählt werden (alle oder eine
gleichmäßig verteilte Stichprobe von 20.000), ab 50 Partien. Die Züge werden ab dem Anfang jeder Partie gezählt; bei
einer Stellung nach dem 15. Zug werden die Zahlen zehn Züge danach abgelesen, und noch einmal zehn Züge später, und die
Titel sagen, bei welchen Zügen.

- **Entschiedene Partien**: die von einer der beiden Seiten gewonnenen Partien, von denen mit einem Ergebnis, mit den
  Siegen von Weiß, den Remis und den Siegen von Schwarz;
- **Damen vom Brett bis Zug 20**: die Partien, in denen beide Damen bis Zug 20 vom Brett sind, egal wie sie es verlassen
  haben;
- **Länge**: die mittlere Länge der Partien in Zügen (der letzte Zug von Weiß allein zählt als einer) und die Länge, die
  die Hälfte von ihnen nicht überschreitet;
- **Erreichen Zug 20 · Zug 30**: die Partien, die bei diesen Zügen noch laufen;
- **Bauernhebel**: in den fünfzehn Zügen nach der Stellung die Bauernzüge, die einen Bauern schlagen oder einen
  angreifen (ein Hebel: *…c5* gegen d4, *cxd4*), jeder mit dem Anteil der Partien, die ihn spielen, als Balken; die acht
  meistgespielten, in mindestens einem Hundertstel der Partien;
- **Abtausche in den ersten 20 Zügen**: eine Figur, die von einer gleichartigen geschlagen wird (ein Läufer von einem
  Läufer…), in jeder Partie gezählt und durch die Partien geteilt;
- **Offene Linien bei Zug 20**: die Linien ohne Bauern beider Seiten, mit ihrem Anteil an den Partien, die so weit
  kommen;
- **Die Zugfolgen, die sie erreichen**: die Züge aus der üblichen Anfangsstellung, über die die Partien die Stellung
  erreichen, einschließlich eines anderen ersten Zugs, mit ihren Partien und ihrem Anteil; die Partien anderer
  Zugfolgen, oder aus einer aufgebauten Stellung, werden darunter gezählt;
- **Wo die Figuren bei Zug 20 stehen**: für die weißen Springer, die weißen Läufer, die schwarzen Springer oder die
  schwarzen Läufer ein Brett, dessen Felder dunkler sind, wo eine solche Figur in mehr Partien steht, der Anteil eines
  Felds unter dem Mauszeiger und die sechs Felder, auf denen sie am häufigsten steht;
- **Wann jede Figur zum ersten Mal zieht**: der durchschnittliche Zug, bei dem jede Figur zum ersten Mal zieht, nach
  ihrem Ausgangsfeld, in den Partien, in denen sie zieht (die Rochade bewegt den König und seinen Turm);
- **Was bei Zug 30 übrig ist**: die Springer, Läufer, Türme und Damen jeder Seite im Durchschnitt, in den Partien, die
  so weit kommen.

Ein Klick auf einen Bauernhebel oder eine Zugfolge zeigt diese Partien in der Liste ihrer Datenbank, wie bei einem Plan.
Die Zahlen werden mit dem Bericht gedruckt, und in seiner HTML-Seite, nach den Plänen und Strukturen.

### Die Zusammenfassung des Berichts
<!-- en: the-reports-summary a859f9a6 -->

Die Zusammenfassung wird in Abschnitten geschrieben: die Bauernstruktur, die Pläne jeder Seite, die gespielten Züge,
die Hauptvariante, die Bewertungen. Das Modell des Assistenten schreibt jeden nur aus den Zahlen dieses Abschnitts,
gehalten von einer Grammatik, die es nur die Züge der Stellung, die Varianten des Berichts, ihre Felder und Zahlen
nennen lässt; dann liest der Prüfer jeden Satz: Eine Zahl muss eine sein, die der Bericht für das Genannte angibt, ein
Zug einer der Stellung oder ihrer Varianten, ein Plan oder eine Struktur eine, die der Bericht hat, und von der
genannten Seite, und er gibt keinen Rat. Ein abgelehnter Abschnitt wird einmal neu geschrieben; zweimal abgelehnt,
bleibt der Abschnitt der Vorlagen stehen, und der Mauszeiger darauf sagt, warum. *Worauf sie beruht* listet die
verwendeten Zahlen, Fakten und Bewertungen auf; eine Karte sagt, was der Prüfer abgelehnt hat. *Die Fassung der
Vorlagen* zeigt die Zusammenfassung der Vorlagen, *Neu schreiben* lässt das Modell sie anders schreiben, *Kopieren*
kopiert sie. Ohne das Modell (nicht heruntergeladen, eine andere GGUF-Datei oder solange ein Turnier auf diesem
Computer den Prozessor belegt) schreiben die Vorlagen sie aus denselben Zahlen, auf Englisch oder Französisch. Auf dem
Prozessor braucht eine Zusammenfassung ein paar Sekunden pro Abschnitt.

### Die Auswertung einer Partie
<!-- en: the-review-of-a-game 7c5c4437 -->

Auf dem Brett fürs Studium zeigt die Partie eines Turniers oben im Tab *Auswertung*, was ihre beiden Engines dachten,
sobald sie geöffnet ist und ohne jede Analyse: die Chancen von Weiß im Verlauf der Partie laut jeder Engine bei ihren
eigenen Zügen (aus dem Anteil an Siegen, Remis und Niederlagen, den sie angab, für Schwarz umgedreht, sonst aus ihrer
Bewertung, umgerechnet wie bei der Auswertung), das Buch schraffiert, die Abschnitte, in denen die beiden Engines
verschiedene Partien sahen, eingefärbt; darunter die Zeit jedes Zugs, die von Weiß über der Linie, die von Schwarz
darunter; die Zeit, die mittlere Tiefe und die Geschwindigkeit jeder Engine. Dann ihre Momente, jeder einen Klick
entfernt: wie jede Engine die Partie nach dem Buch sah, wo sie uneins waren, wo die Tablebases in eine Suche einflossen,
wo ein Matt gesehen wurde und wie die Partie endete. Sobald die Partie analysiert ist, wird die Kurve der Auswertung
dicker über ihre gezeichnet.

Auf dem Brett fürs Studium liest der Tab *Auswertung* neben der Notation die Analyse der Partie (Alt+G), wie es ein
Trainer täte:

- oben die Chancen von Weiß im Verlauf der Partie, mit den Schlüsselmomenten als Punkten (dunkel für einen guten Zug,
  orange für einen Fehler); ein Klick springt zum Zug;
- die Theorie der Partie in einer Ihrer Datenbanken (der des Tabs Baum, sonst der ersten): Deren Buchzüge werden nicht
  beurteilt, und ihre Neuerung wird genannt; das Buch endet vor dem ersten Fehler, den die Engine sieht. Die Züge, die
  das Eröffnungsbuch eines Turniers gespielt hat (`{book}` im PGN), werden ebenfalls nicht beurteilt;
- **Schlüsselmomente**: die Züge der Punkte, jeder mit seinem Urteil (ein Fehler mit den Chancen, die er verloren hat,
  und dem besseren Zug, ein einziger Zug mit dem nächstbesten der Engine: *Einziger Zug. Gaia: +0.62, der nächstbeste
  +0.31.*), und wo das Endspiel beginnt;
- **Die Schlüsselmomente in Worten**, **Die Geschichte der Partie** und **Woran zu arbeiten ist**, für jede Seite, mit
  den Zügen, die es zeigen; ein Klick springt zum Zug.

Dieselbe Partie bekommt immer dieselbe Auswertung: dieselben Bewertungen, Symbole, Schlüsselmomente und Kommentare, egal
was der Computer gerade tut. Die Analyse der Partie auf dem Brett fürs Studium zählt Knoten statt Zeit: Jede Stellung
wird beim ersten Durchgang mit 20.000 Knoten durchsucht, bei jedem weiteren Durchgang mit viermal so vielen, bis zu der
Wahl neben dem Knopf (320.000, 1.280.000, 5.120.000 oder 20.480.000 Knoten pro Stellung oder *bis zum Stoppen*), mit
einem einzigen Thread und leerem Hash, sodass das Ergebnis einer Stellung nur von der Engine und der Stellung abhängt.
Mehrere Stellungen werden gleichzeitig durchsucht, jede von einem eigenen Engine-Prozess: so viele, wie die Analyse
Threads hat, oder die Hälfte der Prozessorkerne, höchstens vier, wenn das mehr ist; weniger, während auf diesem Computer
ein Turnier spielt, das seine Kerne behält. Wo der gespielte Zug die Wahl der Engine war und die Stellung nicht
einseitig ist, liefert eine zweite Suche der Stellung mit zwei Linien den nächstbesten Zug: Ein einziger Zug wird mit
ihm genannt.

Die Stellungen des Endspiels mit sieben Steinen oder weniger können die Lichess-Tablebases exakt beurteilen, einmal für
diese Partie oder immer abgefragt. *Schlüsselmomente kommentieren* schreibt im Hintergrund zu jedem einen Kommentar des
Assistenten, neben den Kommentar, den ein Zug vielleicht schon hat (die Analyse von Lichess, Ihren, den eines
Kommentators), der nie ersetzt wird; *Partie annotieren* trägt die Bewertungen, die Symbole und die besseren Varianten
in die Notation ein. Strg+Z nimmt beides zurück.

**Die Geschichte der Partie** schreibt das Modell des Assistenten, wenn es da ist, im Hintergrund, aus den Fakten der
Auswertung: ihren Urteilen und Bewertungen, den Schlüsselmomenten, der Eröffnung, dem Endspiel und wie die Partie
endete, mit dem, was die Lichess-Tablebases sagten. Jeder Abschnitt wird vom Prüfer der Kommentare an diese Fakten
gebunden: Jeder Zug, jede Bewertung und jeder Name, die er zitiert, muss aus der Auswertung stammen. Ein abgelehnter
Abschnitt wird neu geschrieben; zweimal abgelehnt, weicht er dem der Vorlage. Eine Karte in der Farbe des Assistenten
sagt, dass das Modell die Geschichte geschrieben hat und dass sie geprüft wurde, und was der Prüfer abgelehnt hat. *Die
Fassung der Vorlagen* zeigt an ihrer Stelle die Geschichte der Vorlagen, *Neu schreiben* lässt das Modell sie anders
erzählen (auch in Strg+K), *Kopieren* kopiert die gezeigte Geschichte. Ohne das Modell (nicht heruntergeladen, oder eine
andere GGUF-Datei, die die Kommentare von RookStudio nicht gelernt hat) oder während ein Turnier auf diesem Computer den
Prozessor belegt, ist die Geschichte die der Vorlagen, wie sie selbst sagt. Nichts verlässt den Computer.

### Wie schwer die Partie zu spielen war
<!-- en: how-hard-the-game-was-to-play b5a22f0d -->

Sobald eine Partie im Bereich Schach analysiert ist (Alt+G), durchsucht ein kurzer Durchgang im Hintergrund jede
Stellung außerhalb der Theorie erneut: fünf Linien, 200.000 Knoten, ein Thread, mit leerem Hash, damit das Ergebnis von
einer Maschine zur nächsten dasselbe ist. Er wartet, solange die Analyse des Bretts läuft, wird mit der Partie im Profil
gespeichert und neu gemacht, wenn sich die Partie ändert.

Unter der Kurve der Auswertung zeigt ein Streifen für jede Seite, wie schwer jede ihrer Stellungen war (Theorie
schraffiert, dann ruhig, technisch, scharf und sehr scharf); der Tooltip einer Zelle sagt, wie viele Züge dort hielten,
ein Klick springt dorthin. Der Tab Auswertung fügt für jede Seite ihre scharfen Stellungen hinzu, ihre Genauigkeit darin,
die Züge, die dort hielten, ihre längste schwierige Phase und ob ihre Partie *leicht zu spielen* war (weniger als ein
Drittel ihrer Stellungen scharf) oder *anspruchsvoll*, dann einen Satz dazu, wer die schwerere Partie hatte. Jeder
Schlüsselmoment sagt, wie viele Züge dort hielten und ob einer davon gespielt wurde. Das Dossier eines Spielers fügt
seine Genauigkeit in seinen scharfen Stellungen hinzu, aus denjenigen seiner Partien, deren Schwierigkeit bekannt ist.

### Was die Annotation schreibt
<!-- en: what-the-annotation-writes f27f84d4 -->

*Partie annotieren* schreibt die Auswertung in die Notation, jedes Wort an die Zahlen der Analyse gebunden:

- die Bewertung nach jedem Zug und die Symbole ?!, ? und ??, □ für einen einzigen Zug, N für eine Neuerung;
- nach einem Fehler die Variante, die hätte gespielt werden sollen, mit ihrer Bewertung am Ende;
- **!** für einen schwer zu findenden besten Zug (der erste Durchgang der Auswertung zog einen anderen vor, und er liegt
  10 Punkte Gewinnerwartung vor dem nächsten), **!!** für ein korrektes Opfer oder den einzigen Gewinnzug, **!?** für
  einen riskanten Versuch, der aufgeht (ein Opfer oder ein Schach, nicht der beste, weniger als eine Ungenauigkeit
  dahinter, und die gespielte Antwort verliert);
- nach einem guten Zug ein anderer, der gleich viel wert ist (*oder 9…Kh8 …*);
- an den Schlüsselmomenten der zu Recht vermiedene verlockende Zug – ein Schlagzug, ein Schach oder die Wahl des ersten
  Durchgangs –, der mindestens so viel kostet wie ein Fehler, mit der Antwort, die ihn widerlegt (*Nicht 8.Lxh7+? Kxh7
  9.Sg5+ Lxg5*): Die Analyse-Engine prüft höchstens drei davon pro Zug;
- die neue Drohung eines Zugs, auf Matt oder auf eine Figur (*mit der Drohung 13.Dh7#*);
- ein Wort am Anfang der Partie für eine Seite, die mit 90 % oder mehr ohne Fehler gespielt hat.

Was sie schreibt, wird unter ihrem Knopf (▾) gewählt und für das nächste Mal gespeichert: der Verlust, ab dem eine
bessere Variante beginnt (die Ungenauigkeit, der Fehler oder der grobe Fehler), und ihre Länge, die Bewertungen, die
Alternativen, die Zeichen, die verlockenden Züge, die Drohungen, das Lob und acht Arten von Hervorhebungen, mit einem
Wort dort genannt, wo jede zuerst auftritt (hängende Figuren, nicht genommenes Material, gefangene und gefesselte
Figuren, scharfe Stellungen, Mattdrohungen, Freibauern, Doppelangriffe, starke Figuren), bis zu einem Zug. Eine Zeile
unter dem Knopf fasst sie zusammen; *Die ursprünglichen Einstellungen* stellt sie wieder her. Die Annotation läuft im
Hintergrund; was ein Kommentator geschrieben hat, bleibt (ein von ihm bewerteter Zug behält sein Symbol), und Strg+Z
nimmt die ganze Annotation zurück.

### Eine mit früheren Partien annotierte Partie
<!-- en: a-game-annotated-with-earlier-games 6a909a6f -->

Strg+K *Mit früheren Partien annotieren…* auf dem Brett fürs Studium schreibt in die Partie, was die früheren Partien
ihrer Linie gespielt haben. Ein Blatt tritt an die Stelle der Züge: Was geschrieben wird, erscheint in Blau in einer
Vorschau der Notation, die Einstellungen daneben (darunter, wenn die Spalte schmal ist), und eine Zeile sagt, was
gelesen wird (*Gelesen in Meine Datenbanken: 3 Datenbanken, 2.400.000 Partien*). Die Datenbanken werden im Hintergrund
gelesen, mit den bisher gelesenen Stellungen; Esc bricht ab. **Enter** schreibt alles, **Esc** geht zurück. Strg+Z
nimmt alles auf einmal zurück, und *Die Partie bereinigen…* entfernt die Varianten und Kommentare später.

- **Die Abweichungen als kurze Varianten** (vorgeschlagen). Die Linie der Partie wird von ihrem ersten Zug bis zu ihrer
  Neuerung durchgegangen. Bei jedem Zug, bei dem frühere Partien öfter einen anderen Zug spielten als den der Partie
  (ein Gleichstand lässt die Partie auf dem Hauptweg: Nichts wird geschrieben), bekommt die stärkste Partie mit einem
  anderen Zug (die mittlere Wertung der Spieler, dann die neueste, wie der Tab Referenzen sagt), wenn sie höher
  gewertet ist als die Spieler der Partie (jede Partie, wenn die Partie keine Wertungen hat), ihre nächsten Züge als
  Variante geschrieben, standardmäßig sechs Halbzüge, am Ende ihre Spieler, ihr Jahr und ihr Ergebnis: *(6.Le2 cxd4
  7.cxd4 Sh6 8.b3 Sf5 Sorel – Vidal, 2019, ½-½)*. Die Züge werden in jeder Quelle gezählt, auch bei den Meistern von
  Lichess. Höchstens eine pro Zug. Bei der Neuerung die neueste Partie, die die Stellung erreicht hatte, unabhängig von
  ihrer Stärke, *die letzte hier bekannte Partie*. Hat die Partie dort schon eine Variante mit demselben Zug, bleibt
  diese, wie sie ist.
- **Die Partien, die der Linie folgten, als Kommentare.** Kürzer zu lesen: Wo die stärkste Partie, die der Linie bis
  dahin gefolgt war, ihr nicht mehr folgt, steht ihr Name nach dem letzten gemeinsamen Zug, *bis hierher: Kovacs –
  Ibarra, 2022, 1-0*; dann die nächststärkere, die noch folgt, bis zur Neuerung.

In beiden Fällen bekommt die Neuerung **N**: der erste Zug, den keine frühere Partie gespielt hatte, es sei denn, eine
frühere Partie erreichte die Stellung danach über andere Züge, wie es die Theorie der Auswertung sagt; ein Zug, der
schon ein N hat, behält eines. Ein Kommentar vor dem ersten Zug sagt, wie weit die Theorie ging: *Frühere Partien
(Meine Datenbanken): 1.860 Partien bis 10…Kb8; die Partie verlässt die Theorie bei 11.Lh3.* Ein Theoriezug ist einer,
den mindestens fünf frühere Partien gespielt haben (eine Einstellung, 1 bis 100). Die Kommentare werden einfach
geschrieben oder in der Sprache der Oberfläche, wo der Kommentar schon markierte Sprachen hat (siehe [Ein Kommentar in
mehreren Sprachen](#ein-kommentar-in-mehreren-sprachen)). Ein Klick auf die Spieler einer Referenz öffnet ihre Partie,
wenn sie aus einer Ihrer Datenbanken stammt.

**Früher** heißt vor dem Datum der Partie gespielt, verglichen anhand dessen, was beide Daten angeben: Eine Partie
desselben Jahres ohne Monat wird nicht gezählt; eine Partie ohne Datum zählt als früher, und eine zu annotierende
Partie ohne Datum nimmt jede Partie. Die Partie selbst und ihre Kopien zählen nie: ihr eigener Datensatz, eine Partie
ihres Jahres, die als einzige ihre Neuerung gespielt hat, und bei einer Partie ohne Datum eine Partie derselben Spieler
und Länge. Früh in der Eröffnung haben Stellungen, die mehr als ein Zehntel der Partien erreichen (oder mehr als
50.000), keine Referenz: Die stärkste Partie dort spielte eine andere Eröffnung, und der Tab Baum sagt mehr.

**Gelesen in.** *Meine Datenbanken* (jede Ihrer Datenbanken auf der Seite Datenbanken), *Eine gewählte Datenbank…*
(eine weitere oder allein: die eines Turniers, eine geöffnete Datei, eine Ihrer) und *Lichess · Masters*, sobald Ihr
Lichess-Konto verknüpft ist, standardmäßig nicht angehakt. Die Meister werden mit einer Anfrage für jede Stellung der
Linie und einer weiteren für jede geschriebene Referenz abgefragt, eine nach der anderen, und das Blatt zählt sie
(*Lichess Masters: 23 Anfragen*). Nur das FEN der Stellung geht an Lichess, mit Ihrem Token, und nichts aus Ihren
Datenbanken; die Meisterpartien der Jahre vor der Partie werden gezählt. Antwortet Lichess nicht mehr, sagt das Blatt,
wo und warum, und Ihre Datenbanken machen allein weiter. Der Befehl wird abgelehnt, solange eine Ihrer Partien auf
Lichess gespielt wird. Ohne Datenbank sagt das Blatt es und bietet an, eine zu wählen. Die Einstellungen werden für das
nächste Mal gespeichert; *Die ursprünglichen Einstellungen* stellt sie wieder her.

**Viele Partien.** In der Liste der Datenbanken tut Strg+K *Mit früheren Partien annotieren…* dasselbe für die
gewählten Partien, den Filter oder die ganze Datenbank, mit denselben Einstellungen, im Hintergrund mit Fortschritt und
*Abbrechen*. Bei mehr als 1.000 Partien wird vorher eine Version der Datenbank gespeichert; Strg+Z macht es in einem
Schritt rückgängig. Lichess wird dort nicht angeboten: Eine Anfrage für jede Stellung jeder Partie wäre zu viel. Ist
die annotierte Datenbank eine der gelesenen, zählt jede Partie die anderen nach ihrem Datum, nie sich selbst.

Andere Programme nennen diese Partien Referenzpartien und den ersten Zug, den keine frühere Partie spielte, eine
Neuerung (TN).

### Jeder Zug erklärt
<!-- en: every-move-explained 5f600fec -->

*Jeden Zug erklären* im Tab *Auswertung* (oder Strg+K) gibt jedem Zug der Partie eine Zeile, im Tab *Erklärungen*
neben den Zügen; ohne Auswertung wird die Partie zuerst analysiert (Alt+G), und ihre Züge werden erklärt, sobald die
Auswertung fertig ist. Die Zeilen kommen im Hintergrund, jede, sobald sie geschrieben ist, mit der Zahl der fertigen
und *Abbrechen*; die geschriebenen bleiben, und *Den Rest erklären* vervollständigt sie später.

- **Theorie** wird zusammengefasst: eine Zeile für jeden Eröffnungsnamen, den ihre Züge erreichen, höchstens drei, mit
  den Partien Ihrer Datenbanken, die ihre letzte Stellung erreicht haben (*Theorie, 61.204 Partien Ihrer Datenbanken*).
- **Ein Zug, der für mehr zu einfach ist**, wird mit einem Wort gesagt (auf Englisch oder Französisch, in der Sprache
  des Assistenten): *Forced recapture.*, *The only legal move.*
- **Die anderen** bekommen einen Satz des Modells des Assistenten, aus den Fakten der Stellung geschrieben, wobei seine
  Grammatik es nur legale Züge nennen lässt, und jeder Satz wird vom Prüfer gelesen; ein Satz, den der Prüfer ablehnt,
  wird durch den der Vorlage ersetzt, und *Vorlage: Der Prüfer hat den Satz des Modells abgelehnt* unter der Maus sagt,
  warum. Ohne das Modell schreiben die Vorlagen sie; wenn sie nichts zu sagen haben, sprechen die eigenen Worte der
  Auswertung (*The engine preferred 14…Bf5.*).

Jede Zeile sagt, woher sie stammt: Theorie, das Modell, eine Vorlage, ein Wort, die Auswertung. *Alle Züge*, *Die
wichtigen Züge* (die markierten Züge, die einzigen Züge, die Wendepunkte, die Neuerung) und *Die Schlüsselmomente*
wählen, welche erscheinen; ein Klick geht zum Zug. Die Zusammenfassung zählt sie und gibt die Zeit an, die ein Zug
braucht, die gesammelten Fakten und den geprüften Satz des Modells: etwa eine Viertelsekunde für den Satz auf einer GPU,
rund 3 Sekunden pro Zug auf einem Prozessor, der mit anderer Arbeit geteilt wird (32 erklärte Züge in anderthalb
Minuten). Diese werden mit der Auswertung gespeichert, neben den Zügen, nie in der Partie: *In die Partie schreiben*
macht sie zu Kommentaren des Assistenten, im PGN als seine eigenen markiert, neben dem Kommentar, den ein Zug schon hat
und der nie ersetzt wird; Strg+Z nimmt sie alle zurück. Nichts verlässt den Computer. Gesperrt, solange eine Ihrer
Partien auf Lichess gespielt wird, während einer Partie gegen eine Engine bis zu ihrem Ende ausgeblendet.

### Der geführte Rundgang und „Warum nicht?“
<!-- en: the-guided-visit-and-why-not f67b11ea -->

*Geführter Rundgang* im Tab *Auswertung* (oder Strg+K) führt Sie nacheinander durch die Schlüsselmomente der Auswertung
(ihre markierten Züge, wenn sie keine hat): Das Brett zeigt die Stellung vor dem Zug der Partie und fragt *Bevor Sie
sehen, warum: Was hätten Sie gespielt?* Spielen Sie den Zug auf dem Brett oder tippen Sie ihn ein; vor Ihrer Antwort
wird nichts gezeigt, weder die Bewertung noch ein Pfeil noch die Notation der Partie, und die Leertaste sagt *Ich weiß
es nicht*. Dann wird Ihre Antwort so beurteilt, wie *Züge erraten* einen Tipp beurteilt (siehe [Züge
erraten](#züge-erraten)): der Zug der Engine 3 Punkte, ein gleich guter Zug 2, ein spielbarer 1, sonst 0, von der Engine
der Analyse, eine Sekunde für jeden; das Brett zeigt Ihren Zug in Blau, den der Engine in Grün und den der Partie in
Orange, mit einer an die Fakten der Auswertung gebundenen Erklärung und dem, worauf sie beruht (die Engine der
Auswertung und ihre Variante, die Fakten der Stellungen). Enter geht zum nächsten Moment, *Variante ansehen* spielt die
Variante der Engine auf dem Brett, Esc hält an. Eine falsche Antwort, kein Punkt oder *Ich weiß es nicht*, wird zu einer
Karte der heutigen Wiederholung, wie Ihre Fehler (siehe [Ihre Fehler als Übungen](#ihre-fehler-als-übungen)): die
Stellung, mit dem Zug der Engine zu finden.

**Warum nicht?** (Alt+Q) stellt die Frage *Vergleichen* des Assistenten (siehe [Fragen](#fragen)) mit einer Taste, wo
immer ein Zug zu sehen ist: nach einem auf dem Brett probierten Zug (wie immer eine Variante) stellt sie den Zug dem der
Partie gegenüber; beim Zug der Partie selbst den besten der Auswertung ihm gegenüber; die rechte Maustaste auf einer
Variante einer Engine im Tab Analyse oder auf einem Zug des Tabs Baum bietet *Warum nicht …?* an; im geführten Rundgang
stellt *Warum nicht ein anderer Zug?* Ihre Antwort oder den Zug der Partie dem der Engine gegenüber. Die Antwort kommt
im Tab Fragen (im Rundgang darunter): die Engine nach jedem der beiden Züge (ein Thread, 300.000 Knoten pro Stellung),
die Fakten beider Stellungen, die Partien und das Ergebnis Ihrer Datenbanken, die Fortsetzung; *Zur Notation hinzufügen*
schreibt sie hinein, wie bei jeder Frage. Kein freies Gespräch: Der Assistent beantwortet, was die Engine, Ihre
Datenbanken und die Fakten belegen. Beides ist gesperrt, solange eine Ihrer Partien auf Lichess gespielt wird, und
während einer Partie gegen eine Engine bis zu ihrem Ende ausgeblendet.

### Exportieren und drucken
<!-- en: exporting-and-printing c7485950 -->

*Exportieren…* unter dem Brett fürs Studium, neben *FEN kopieren* und *lichess.org…*, öffnet anstelle der Seite den
Bereich Exportieren; Esc geht zurück zur Seite. Seine Formate sind Chips oben, das zuletzt gewählte schon gewählt
(<kbd>Strg</kbd>+<kbd>Bild↓</kbd> und <kbd>Strg</kbd>+<kbd>Bild↑</kbd> gehen sie durch); links zeigt er die Datei, wie
sie sein wird, rechts, was hineinkommt, und jedes Format behält seine Einstellungen für das nächste Mal. Enter
speichert: Der Dialog des Systems öffnet sich im zuletzt gewählten Ordner. Alles wird von RookStudio erstellt, auf Ihrer
Festplatte: Nichts wird irgendwohin gesendet (eine Partie auf lichess.org zu teilen, ist Sache von *lichess.org…*, siehe
[Stellungen und Partien zu Lichess](#stellungen-und-partien-zu-lichess)).

- **HTML-Seite**: eine Datei mit allem darin, die sich ohne Internet öffnet, auch auf einem Handy, und so verschickt
  werden kann, wie sie ist. Das Brett in den Farben und Figuren der App, die Züge, ihre Kommentare und Varianten; ein
  Klick auf einen Zug zeigt ihn, auch in einer Variante, mit den bei diesem Zug gezeichneten Pfeilen und Feldern;
  <kbd>←</kbd> <kbd>→</kbd> <kbd>Pos1</kbd> <kbd>Ende</kbd> gehen durch die Züge, und <kbd>F</kbd> dreht das Brett. Was
  sie enthält, wird angehakt: die Kommentare, die Varianten, die Pfeile und Felder, die Kommentare des Assistenten (als
  seine eigenen markiert), die Bewertungen und ihre Kurve, die Uhren. Die Dateigröße wird vor dem Speichern geschätzt.
  Von der Seite Datenbanken aus, oder von der Seite Brett, wenn ihre Partie aus der Liste einer Datenbank geöffnet
  wurde, enthält die Seite diese Partie oder die Partien des Filters, oben in einer Liste gewählt (<kbd>Bild↑</kbd>,
  <kbd>Bild↓</kbd>); bei mehr als 200 Partien wäre sie zu schwer zum Öffnen, und der Bereich fragt: eine Seite pro
  Partie in einem Ordner, mit ihrer Liste (`index.html`), oder die ersten 200. Eine Partie mit einem Video, einer
  Lektion oder Bildern in ihren Kommentaren wird als Ordner gespeichert: die Seite, `index.html`, die die Partie im Takt
  ihres Videos oder ihrer Lektion nachspielt, und ihre Medien daneben (siehe [Ein Video neben der
  Partie](#ein-video-neben-der-partie), [Eine auf dem Brett aufgenommene
  Lektion](#eine-auf-dem-brett-aufgenommene-lektion)). Eine Partie mit Kommentaren in mehreren Sprachen zeigt die
  Sprache des Browsers des Lesers.
- **Diagramm, PNG oder SVG**: die gezeigte Stellung, mit den bei diesem Zug gezeichneten Pfeilen und Feldern (die
  rechte Maustaste), den Koordinaten, einem Punkt am Rand der Seite am Zug, Schwarz unten, wenn Schwarz am Zug ist
  (falls angehakt), dem letzten Zug (falls angehakt) und einer Bildunterschrift unter dem Brett, die mit *Weiß am Zug*
  beginnt und sich nach Belieben schreiben lässt (*Weiß am Zug gewinnt*). In den Farben der App oder schwarz-weiß zum
  Drucken. Das PNG ist 480 Pixel breit, oder doppelt so breit für einen hochauflösenden Bildschirm; das SVG hat keine
  Größe und wird in jeder scharf gezeichnet. *Bild kopieren* oder <kbd>Strg</kbd>+<kbd>Umschalt</kbd>+<kbd>C</kbd>
  überall auf der Seite Brett (und *Diagramm kopieren* in der Befehlspalette) legt das PNG in die Zwischenablage, für
  eine Nachricht oder ein Dokument.
- **GIF oder Video**. Das GIF, kurz, für eine Nachricht oder ein Forum: die Partie in den Farben der App, von einem Zug
  zu einem anderen (*Nur von … bis …* für einen Ausschnitt), ein Bild pro Zug in der gewählten Geschwindigkeit, das
  letzte länger gehalten; die Namen der Spieler und das Ergebnis in einem Banner, der Zug unter dem Brett, der letzte
  Zug markiert und die Pfeile der Partie, wie angehakt. Es wird im Hintergrund erstellt, mit seinem Fortschritt und
  *Abbrechen*, und sein Gewicht vorher geschätzt: Über 2 MB sagt der Bereich, dass es für eine Nachricht oder ein Forum
  groß ist, und bietet einen Ausschnitt oder eine kleinere Größe an. Das Video, ein MP4: siehe [Eine Partie als
  Video](#eine-partie-als-video).
- **Übungsblatt**: Stellungen zum Lösen, auf Papier (siehe [Übungsblätter und
  Partieformulare](#übungsblätter-und-partieformulare)).
- **Text und Word**: die Partie für ein eigenes Dokument (siehe [Seitenlayout, Word und
  QR-Codes](#seitenlayout-word-und-qr-codes)).
- **Drucken · PDF**: ein von RookStudio erstelltes PDF, gleich auf jedem System, seine Vorschau die genaue Seite. *Zum
  Drucken öffnen* (Enter, <kbd>Strg</kbd>+<kbd>P</kbd>) übergibt es dem Anzeigeprogramm des Systems, das druckt; *PDF
  speichern…* bewahrt es dort auf, wo Sie wollen. Das Papier ist A4 oder Letter, wie es Sprache und Land des Systems
  vorsehen, oder wie gewählt. Eine Partie wird in einer oder zwei Spalten gedruckt, ihre Kopfdaten oben auf der Seite,
  mit Diagrammen bei ihren Schlüsselmomenten (den Fehlern der Auswertung, sonst den mit !!, ??, ? und ! markierten
  Zügen), bei jedem Kommentar mit Pfeilen oder Feldern (oder `[#]` oder einem mit Strg+D markierten Diagramm), alle 10
  Züge oder keinen; die Kommentare des Assistenten und die Bewertungen neben den Zügen, wenn angehakt; die Bilder der
  Kommentare darunter; ein in mehreren Sprachen geschriebener Kommentar in der Sprache der Oberfläche oder in allen
  (*Sprache der Kommentare*). Der Text lässt sich markieren und kopieren: Die Schriften sind eingebettet, Inter oder
  Source Serif und die chinesische Schrift des Systems, wenn die Seite chinesische Zeichen hat. Hat das System kein
  Anzeigeprogramm für PDF-Dateien, wird das PDF gespeichert, und sein Ordner öffnet sich.
- **PGN**, von der Seite Datenbanken aus: die gewählte Partie oder die Partien des Filters. *Die Namen in die Partien
  schreiben* (zu Beginn aus, die Partien wie gelesen) schreibt Weiß und Schwarz so, wie die Namenstabelle der
  Datenbank sie hat (siehe [Spielernamen](#spielernamen)), mit den FIDE-IDs und Titeln der Spieler, wenn sie sie kennt;
  die Datenbank selbst ändert sich nicht. *Was sie behält* lässt die Kommentare, die Varianten, die Symbole, die Pfeile
  und Felder, die Bewertungen und Restzeiten oder die Trainingsfragen weg (siehe [Eine Partie
  bereinigen](#eine-partie-bereinigen)). Die Partien des Filters einer Datenbank mit einer Einleitung beginnen mit
  ihr, dem Kommentar einer Partie ohne Züge, solange *Zuerst die Einleitung der Datenbank, als Partie ohne Züge*
  angehakt ist (siehe [Die Texte einer Datenbank](#die-texte-einer-datenbank)).

Was ein Export zeigt, nennt die Spieler so, wie die Namenstabelle es tut, so wie die Partieliste sie zeigt. Die
HTML-Seiten und die PDFs enden mit dem Hinweis zu den gezeichneten Figuren (*Cburnett*, BSD-3-Clause-Lizenz; *Chessnut*,
Apache 2.0; *Celtic* und *Fantasy*, MIT; *Merida*, GPL 2 oder später); das PNG eines Diagramms trägt ihn in seinem Text,
sein SVG in einem Kommentar.

*Drucken…* gibt es auch dort, wo es etwas auf Papier zu lesen gibt: ein Repertoire auf der Seite Eröffnungen (jede
Variante unter der, die sie verlässt, ein Diagramm an jeder Verzweigung, Ihre Notizen und, wenn gemessen, seine
Abdeckung und seine Lücken als Anhang; ein leeres Repertoire hat nichts zu drucken, seine Züge zuerst im Tab Baum mit
Sternen markieren), das Dossier eines Spielers, ein Eröffnungsbericht und die Kreuztabelle eines Turniers (im
Querformat, alle Spieler aufgeführt; bei einem Mannschaftsturnier Tabelle, Matches, Bretter und Spieler, bei einem
K.-o.-Turnier seine Runden Match für Match). Das Dossier, der Bericht und die Kreuztabelle haben auch *HTML-Seite*:
derselbe Inhalt als eigene Seite, ihre Varianten auf einem Brett neben dem Text nachspielbar. Die Texte einer Datenbank
werden von ihrer Karte oder von einem gelesenen Text aus zu einem PDF oder einer Seite (*Exportieren…*, *Drucken…*):
zuerst die Texte, dann die Partien, auf die sie verweisen, auf jeden Link folgt die Nummer seiner Partie im Dokument
(siehe [Die Texte einer Datenbank](#die-texte-einer-datenbank)). Das Brett des Bereichs Engines behält seine eigenen
Exporte (*PGN kopieren*, *Partie als PGN speichern…*).

### Übungsblätter und Partieformulare
<!-- en: worksheets-and-score-sheets be47e50b -->

Ein **Übungsblatt** druckt vier, sechs, neun oder zwölf Stellungen je Seite, mit einem Titel, einer Zeile für Name und
Datum und zwei Zeilen für die Antwort. *Übungsblatt…* gibt es bei einer Sammlung von Übungen und bei *Meine Fehler*
(siehe [Übungssammlungen](#übungssammlungen) und [Ihre Fehler als Übungen](#ihre-fehler-als-übungen)), und *Übungsblatt*
unter den Formaten des Bereichs Exportieren nimmt die markierten Diagramme einer Partie oder die Partien des Filters.
*Wählen…* behält jede Stellung oder lässt sie weg (ein Klick oder die Leertaste). Sie kommen unverändert, die
leichtesten zuerst oder gemischt: *Neu mischen* gibt ein anderes Blatt mit denselben Stellungen, für eine zweite Gruppe.

Die Lösungen stehen auf einer eigenen Seite am Ende, zum Behalten oder zum späteren Austeilen; oder als QR-Code neben
jeder Stellung, der die Lösung selbst enthält (ein Handy zeigt sie ohne Internet); oder sie werden nicht angegeben.
Stellungen ohne Lösung werden gezählt, mit *Weglassen*.

*Diagramm, PNG oder SVG* speichert auch mehrere Diagramme auf einmal: die markierten Diagramme einer Partie, eines alle
paar Züge oder die Partien des Filters in der gefundenen Stellung. Ein neuer Ordner nimmt die Bilder auf, der Reihe nach
nummeriert, und nichts wird überschrieben; oder *Ein PDF davon, sechs je Seite…*.

**Partieformulare**: *Partieformulare…* über der Kreuztabelle eines Turniers druckt sie mit den Namen einer Runde oder
mit den gespielten Zügen; Strg+K *Leere Partieformulare…* druckt leere. Zwei auf einer A4-Seite, zum Schneiden, oder
eines; 40, 60 oder mehr Züge je Blatt, auf Wunsch eine Spalte für die Zeit. Eine Partie, die länger ist als ihr Blatt,
geht auf einem zweiten weiter.

### Seitenlayout, Word und QR-Codes
<!-- en: page-layout-word-and-qr-codes f01a17f4 -->

*Seitenlayout*, unter den Einstellungen eines PDFs, bietet *Normal*, *Kompakt* und *Großdruck*. *Ändern…* stellt das
Papier ein, die Schrift (Inter oder Source Serif, eine Schrift mit Serifen), die Textgröße, die Ränder, 10 mm mehr am
Innenrand zum Binden, eine eigene Kopfzeile auf jeder Seite und die Seitenzahlen; *Dieses Layout unter einem Namen
behalten…* fügt Ihres den anderen hinzu (ein Rechtsklick entfernt es). Jede Art von Dokument, eine Partie, ein
Repertoire, ein Übungsblatt, behält das eigene.

Ein Repertoire wird in Varianten oder **als Tabelle** gedruckt: eine Zeile je Variante, eine Spalte je Zug, ein weiter
oben schon genannter Zug wird nicht wiederholt; eine Tabelle je Zweig oder eine einzige, auf Wunsch mit Ihren Notizen in
der letzten Spalte.

**Text und Word** gibt eine Partie an ein eigenes Dokument:

- *Word-Dokument speichern…* schreibt eine `.docx`, die auch LibreOffice, Pages und Google Docs öffnen: die Kopfdaten,
  die Züge, die Kommentare und Diagramme bei den Schlüsselmomenten. Ihre Formatvorlagen haben Namen: Ändern Sie *Schach
  Züge* im Dokument, und die ganze Partie folgt. Als `.txt` gespeichert, bleibt nur der Text;
- *Mit Formatierung kopieren* legt dasselbe in die Zwischenablage, zum Einfügen in ein schon offenes Dokument (unter
  Windows und Linux);
- *Text kopieren*: nur der Text, für eine Nachricht.

Die Figuren werden mit Ihren Buchstaben, den englischen oder als Figurinen geschrieben.

**Ein QR-Code**, neben einem Diagramm (*der Stellung* oder *der Partie*) oder mit einer Partie gedruckt: Ein Handy
öffnet sie auf dem Brett von lichess.org. Beim Erstellen wird nichts gesendet: Die Züge stehen in der Adresse, ohne
Namen und Kommentare, und Lichess sieht sie, wenn jemand den Code scannt. Eine lange Partie ergibt einen feinen Code:
Drucken Sie ihn mindestens 5 cm breit oder nehmen Sie den der Stellung. Eine Partie, die nicht aus der üblichen
Grundstellung beginnt, hat nur den der Stellung.

### Eine Partie als Video
<!-- en: a-game-as-a-video 856cb9c6 -->

*Video, MP4*, im Format *GIF oder Video*, filmt das Brett mit den Spielern, dem Zug, seinem Kommentar und den Zügen
davor. Das Bild ist breit, quadratisch oder hoch, für ein Handy, von 720p bis 2160p. Der Regler unter der Vorschau geht
durch die Züge.

Ein Zug bleibt die eingestellte Zeit, länger bei einem Kommentar, so lange, wie man zum Lesen braucht; oder die Partie
behält ihren eigenen Rhythmus nach ihren Uhren, in höchstens fünf Minuten. Die Kommentare, die Pfeile, der letzte Zug,
der Bewertungsbalken und ein Titelbild werden angehakt. Das Video ist stumm, es sei denn, Sie wünschen die Geräusche der
Züge oder die Züge gesprochen, wenn die Stimme Ihrer Sprache da ist.

Das Brett kann das 3D-Brett sein, so wie es auf der Brettseite zu sehen ist: still, oder mit der Kamera, die sich
langsam darum dreht. Im zweiten Fall wird jedes Bild von der Grafikkarte neu gezeichnet, und das dauert viele Minuten.

Das Video entsteht auf Ihrem Computer, im Hintergrund: Sie können den Bereich schließen, und es wartet, solange hier ein
Turnier läuft. Abgebrochen, hinterlässt es keine Datei.

## Datenbanken
<!-- en: databases e5980ed0 -->

Die Seite **Datenbanken** enthält Ihre Partiedatenbanken: ihre Liste links, die Partien der gewählten rechts. Eine
Datenbank ist ein eigener Ordner (`Name.fcgdb`), schnell gelesen, selbst mit Millionen Partien.

### Partien importieren
<!-- en: importing-games 585f61e7 -->

*Neue Datenbank* erstellt eine, direkt benannt; *Datenbank hinzufügen…* listet einen anderswo erstellten
Datenbankordner auf, seine Dateien bleiben, wo sie sind. *In diese Datenbank importieren…* nimmt eine PGN-Datei oder
eine Datei `.zst`, `.gz` oder `.zip`, die eine enthält; eine auf die Seite gezogene Datei kommt in die gewählte
Datenbank oder in eine neue, nach ihr benannte, und *Partien einfügen* importiert den PGN-Text der Zwischenablage. Der
Import läuft im Hintergrund mit niedriger Priorität (ein Turnier daneben verliert keine Zeit), mit seinem Fortschritt,
seiner Geschwindigkeit und *Abbrechen*. Die festgeschriebenen Partien bleiben, wenn er abbricht (alle 262.144 Partien
und am Ende), und ein erneuter Import der Datei fügt nur die fehlenden hinzu; Partien, die schon in der Datenbank sind,
werden ausgelassen.

Am Ende sagt ein Banner auf der Datenbank, was gekommen ist: die hinzugefügten Partien, die schon vorhandenen und die
beschädigten unter den hinzugefügten (ein Zug, der sich nicht lesen lässt oder illegal ist, ein abgeschnittener Text,
eine Ausgangsstellung, die keine ist), jede bis zu diesem Zug behalten, ihr Text unverändert; *In der Liste zeigen* oder
ein Klick auf eine zeigt die Datei an ihrer Zeile. Die schon aus einer anderen Quelle vorhandenen Partien, dieselbe
Partie mit anders geschriebenen Kopfdaten, werden mit *Zusammenführen* und *Erst ansehen* genannt (siehe [Doppelte
Partien](#doppelte-partien)). Eine volle Festplatte, ein gewünschter Abbruch oder ein anderer
Fehler sagt, was behalten ist und was gebraucht wird, mit *Import fortsetzen* und *Ordner der Datenbank öffnen*; eine
Datei, die sich nicht weiterlesen lässt, sagt, warum, und die davor gelesenen Partien bleiben. Danach wird der
Eröffnungsbaum der Datenbank im Hintergrund erstellt. Eine PGN-Datei, die mit einer Einleitung beginnt, dem Kommentar
einer Partie ohne Züge, bietet sie als Einleitung der Datenbank an (siehe [Die Texte einer
Datenbank](#die-texte-einer-datenbank)), und die Themen der neuen Partien werden gefunden, wenn die der Datenbank
gefunden wurden (siehe [Themen der Partien](#themen-der-partien)).

Eine Datei, deren Bytes kein Text sind (ein Programm, ein Bild, ein Archiv, das der Import nicht kennt), wird abgelehnt,
bevor sie als PGN gelesen wird: Nichts wird importiert, und eine dafür angelegte neue Datenbank wird nicht behalten.

Die Partien der Varianten von Lichess (ihr Tag `Variant`) werden nach ihren Regeln importiert und behalten ihre
Variante: siehe [Schachvarianten](#schachvarianten).

Eine EPD- oder FEN-Datei (`.epd`, `.fen`) wird ebenfalls angenommen, importiert oder auf die Seite gezogen: Jede
Stellung wird eine Partie, die von ihr ausgeht, ihre Operationen behalten: `id` als Veranstaltung der Partie, die
Kommentare `c0` bis `c9` und die anderen Operationen (`bm`, `am`…) in ihrem ersten Kommentar. Die Zeilen, die keine
Stellungen sind, werden im Bericht genannt.

Eine Datenbank, in die ein anderes Programm schreibt (zum Beispiel ein anderes RookStudio, das in sie importiert),
öffnet sich schreibgeschützt: Die Liste, der Baum und die Suchen funktionieren; Importieren und Speichern von Partien
warten, bis dieses Programm fertig ist. *Aus der Liste entfernen* lässt die Dateien einer Datenbank, wo sie sind.

### Die Datenbanken selbst
<!-- en: the-databases-themselves eb5ce57a -->

Die Liste der Datenbanken ist nach Art gruppiert: *Ablage*, *Meine Partien*, *Partien*, *Eröffnungen*, *Training*,
dann die Turniere und PGN-Dateien *Ohne Kopie gelesen*. Eine auf eine andere Gruppe gezogene Datenbank ändert ihre Art;
*Art*, unter ihrem Namen, tut dasselbe. Die **Ablagedatenbank** der Sitzung steht immer oben: Partien kommen aus der
Liste dorthin (C, dann *Ablage*), vom Brett (Strg+K, *Diese Partie in die Ablagedatenbank legen*) oder aus einer Suche,
für die Zeit, sie zu sortieren, bevor sie in ihre Datenbank kommen; sie bleibt, bis Sie sie leeren.

F2 oder *Umbenennen* neben ihrem Namen benennt die gewählte Datenbank direkt um: Enter benennt auch ihren Ordner um,
wenn nichts anderes ihn benutzt (ein Import, der Aufbau des Eröffnungsbaums), Esc behält den Namen. *Beschreiben* fügt
eine Zeile hinzu, die sagt, was sie enthält, unter ihrem Namen gezeigt. Die Karte der Datenbank listet auch ihre
Texte auf, eine Einleitung und Artikel, die mit ihren Partien aufbewahrt werden (siehe [Die Texte einer
Datenbank](#die-texte-einer-datenbank)).

*Datenbanken suchen…* liest Ihren persönlichen Ordner und seine Unterordner im Hintergrund (ohne die versteckten Ordner
und das Profil des Programms) oder mit *Anderer Ordner…* einen anderen Ordner; es listet die gefundenen Datenbanken auf,
die schon aufgelisteten ausgegraut, und *Die … gewählten hinzufügen* listet die angehakten auf, dort gelesen, wo sie
liegen. *Datenbank hinzufügen…* listet einen anderswo erstellten Datenbankordner (`.fcgdb`) auf oder stellt eine
Sicherung wieder her (`.zip`, siehe [Sicherungen und Versionen](#sicherungen-und-versionen)).

*Löschen…* (oder Entf) zeigt an Ort und Stelle, was geht: Ihre Partien und ihr Platz auf der Festplatte kommen in den
Papierkorb des Systems, aus dem Sie sie zurückholen können (dann *Datenbank hinzufügen…*), und sie verlässt die Liste
mit ihren Versionen; in andere Datenbanken kopierte Partien bleiben dort. Enter verschiebt sie in den Papierkorb, Esc
behält sie. Wenn der Papierkorb sie ablehnt (ein Netzlaufwerk, ein USB-Stick), wird Ihnen gesagt, warum, die Datenbank
wird wieder aufgelistet, und nur *Endgültig löschen* entfernt ihre Dateien, die sich nicht zurückholen lassen.

### Sicherungen und Versionen
<!-- en: backups-and-versions 304331ea -->

Eine **Version** ist die Datenbank, wie sie war, vor jeder großen Änderung in Ihrem Profil gespeichert: ein Import,
eine Komprimierung, Kopfdaten von mehr als 1.000 Partien bearbeitet. Die letzten drei werden behalten, unter der
gewählten Datenbank aufgelistet mit dem, wovor sie entstanden, und ihren Partien; *Als neue Datenbank wiederherstellen*
listet eine daneben auf, die Datenbank selbst bleibt unberührt. Eine Version belegt keinen Platz: Ihre Dateien sind die
der Datenbank, verknüpft, da eine Datenbank eine Datei nie neu schreibt. Eine Datenbank auf einer anderen Festplatte als
der Ihres Profils bekommt keine (es wäre eine ganze Kopie), und die Seite sagt es. *Auch eine Version an jedem Tag, an
dem sich die Datenbank ändert* behält zusätzlich eine pro Tag, für die letzten sieben Tage.

*Sichern…* schreibt die Datenbank in eine einzige Datei `.zip`, im Hintergrund mit ihrem Fortschritt und *Abbrechen*,
ohne den Eröffnungsbaum (er wird neu erstellt). Die Datei wird mit *Datenbank hinzufügen…* wieder geöffnet oder auf die
Seite Datenbanken gezogen: Sie wird als neue Datenbank wiederhergestellt, ihr Inhalt geprüft, das Original nie berührt.
Strg+K hat *Datenbank umbenennen*, *Datenbank löschen…*, *Datenbank sichern…*, *Eine Sicherung wiederherstellen…* und
*Datenbanken suchen…*.

### Die Texte einer Datenbank
<!-- en: a-databases-texts 6f42795c -->

Eine Datenbank bewahrt neben ihren Partien Texte auf: eine Einleitung, Überblicke über eine Eröffnung, Lektionen, jeder
mit Links zu ihren Partien und ihren Stellungen. Die Texte sind Dateien im Ordner der Datenbank (`texts/`, eine
Markdown-Datei pro Text, ihre Bilder daneben), also gehen sie mit, wohin die Datenbank auch geht: eine Kopie ihres
Ordners, eine Umbenennung, eine Sicherung und ihre Wiederherstellung, eine Version (siehe [Sicherungen und
Versionen](#sicherungen-und-versionen)).

Auf der Seite Datenbanken listet die Karte der gewählten Datenbank sie unter *Die Texte · 3* auf: ↓ wählt einen (↑ ↓
gehen durch sie), Enter oder ein Doppelklick liest ihn, **E** bearbeitet ihn, **Alt+↑** und **Alt+↓** verschieben ihn in
der Liste, Esc wählt keinen (Enter öffnet dann wieder die Partieliste). **Strg+N** (oder *Neuer Text… · Strg+N*, oder
Strg+K *Neuer Text in dieser Datenbank*) schreibt einen neuen (siehe [Einen Text schreiben](#einen-text-schreiben)); auf
den anderen Seiten bleibt Strg+N eine neue Partie. *Wörter in ihren Texten suchen* listet die Texte auf, die sie
enthalten. *Exportieren…* macht aus ihnen ein PDF oder eine HTML-Seite: zuerst die Texte, dann die Partien, auf die sie
verweisen, auf jeden Link folgt die Nummer seiner Partie im Dokument (*Partie 3* oder *Partie entfernt*), siehe
[Exportieren und drucken](#exportieren-und-drucken). Ein gelöschter Text wird mit *Zurückholen · Strg+Z* auf der Karte
zurückgeholt.

**Lesen** zeigt einen Text anstelle der Seite; Esc oder *Zurück* kehrt zurück. Seine Überschriften, Absätze, Fett und
Kursiv, Listen, Tabellen und Bilder werden gesetzt, seine Diagramme als Bretter gezeichnet, und seine Links führen
weiter:

- ein Klick auf ein Diagramm öffnet seine Stellung auf der Seite Brett, den Tab Baum auf dieser Datenbank;
- ein Klick auf eine Partie öffnet sie auf der Seite Brett bei ihrem Zug, *Zurück zum Text* kehrt zurück; eine Partie,
  die die Datenbank nicht mehr hat (gelöscht, oder ihre Kopfdaten haben sich seitdem geändert), bleibt grau, *Partie
  entfernt*;
- ein Klick auf eine Stellung öffnet sie auf der Seite Brett.

Strg+F sucht Wörter im Text (Enter der nächste Treffer, Umschalt+Enter der vorige, Esc schließt die Suche).
*Bearbeiten · E*, *Exportieren…* und *Drucken…* stehen in der Zeile seines Titels.

**Die Einleitung**, höchstens ein Text der Datenbank, erscheint zugeklappt über ihrer Partieliste, wenn die Liste sich
öffnet: ihr Titel und ihre ersten drei Zeilen, *Weiterlesen* klappt sie auf, *Zuklappen* klappt sie wieder zu. *Nicht
mehr anzeigen* zeigt sie dort nicht mehr an, für diese Datenbank: eine Wahl Ihres Profils, die Datenbank selbst bleibt,
wie sie ist; der Text bleibt unter den anderen, *Die Einleitung wieder über der Liste zeigen* auf der Karte holt sie
zurück, und Strg+K *Die Einleitung lesen* liest sie.

**In einer PGN-Datei** ist eine Einleitung der Kommentar einer ersten Partie ohne Züge, den andere Programme so zeigen,
wie er ist. Ein PGN-Export der Partien des Filters beginnt mit ihr, wenn *Zuerst die Einleitung der Datenbank, als
Partie ohne Züge* angehakt ist. Eine importierte PGN-Datei, die so beginnt (ein langer Kommentar oder einer mit einer
Überschrift oder einem Diagramm), bietet sie auf der Karte des Imports an, nie ohne Ihren Klick behalten: *Als
Einleitung der Datenbank behalten* (*Zur Einleitung der Datenbank machen*, wenn sie schon eine hat, die dann unter den
Texten bleibt), die Partie ohne Züge, die sie enthielt, als gelöscht markiert; *Als Partie lassen* behält sie, wie sie
kam. Die Texte einer ChessBase-Datenbank werden bei ihrem Import gezählt und weggelassen (siehe
[ChessBase-Datenbanken](#chessbase-datenbanken)).

Eine Datenbank, in die ein anderes Programm schreibt, hat ihre Texte schreibgeschützt, bis dieses Programm sie
freigibt; ein Turnier oder eine ohne Kopie gelesene PGN-Datei behält keine (importieren Sie sie zuerst).

### Einen Text schreiben
<!-- en: writing-a-text 724ff765 -->

Ein Text wird anstelle der Seite geschrieben: *Neuer Text… · Strg+N* auf der Karte der Datenbank, **E** auf einem dort
gewählten Text oder *Bearbeiten · E* beim Lesen. Oben sein Titel (*Einleitung* für den ersten Text einer Datenbank),
*Die Einleitung der Datenbank* (angehakt wird er die über der Liste gezeigte, anstelle der vorigen), *Speichern ·
Strg+S* und *Löschen…*. Links die Quelle, wie Sie sie tippen, und rechts ihre Vorschau, wie sie sich lesen wird.

Die Schaltflächen über der Quelle schreiben an der Cursorposition:

- *Überschrift*: `## ` am Anfang der Zeile;
- *Diagramm der Stellung auf dem Brett · Strg+D*: die Stellung, die jetzt auf der Seite Brett steht, als Brett dort
  gezeichnet, wo sie steht (ausgegraut für die Partie einer Variante);
- *Link zur gewählten Partie · Strg+L*: die in der Liste dieser Datenbank gewählte Partie, sonst die Partie des Bretts,
  wenn sie aus dieser Datenbank stammt, beim gezeigten Zug; die Zeile unter den Schaltflächen nennt sie (*Die gewählte
  Partie: …*);
- *Link zur Stellung auf dem Brett*: Wörter, die die Stellung des Bretts öffnen, *diese Stellung*, die Sie in der Quelle
  in Ihre eigenen ändern.

Der Text ist Markdown: `**bold**`, `*italic*`, `- ` am Anfang einer Zeile für eine Liste, `## ` für eine Überschrift,
`![A caption](picture.png)` für ein Bild, das in den Ordner `texts` der Datenbank gelegt wird. Die Schaltflächen
schreiben drei Zeichen, die RookStudio eigen sind und die andere Programme so zeigen, wie sie geschrieben sind:

```
[diagram 8/8/4k3/8/2K5/8/3P4/8 w - - 0 1]
[%rs game "the game of round 5" "Club 2026" 41 "Duval, Anne" "Lindqvist, Erik" "2026.03.14" "5" 23]
[%rs position "this position" "8/8/4k3/8/2K5/8/3P4/8 w - - 0 1"]
```

ein Diagramm auf einer eigenen Zeile, eine Partie (ihre Wörter, ihre Datenbank, ihre Nummer, ihre Spieler, Datum und
Runde, der Halbzug, bei dem sie sich öffnet; eine Partie, deren Nummer sich geändert hat, wird über ihre Kopfdaten
wiedergefunden) und eine Stellung. Strg+Z macht rückgängig, auch was die Schaltflächen geschrieben haben.

Strg+S speichert (*Gespeichert.*). Esc oder *Zurück* verlässt den Text; mit nicht gespeicherten Änderungen fragt es
zuerst an Ort und Stelle: *Speichern und verlassen · Enter*, *Verlassen ohne zu speichern* oder *Weiterschreiben · Esc*.
*Löschen…* fragt ebenfalls (*„Najdorf-Pläne“ löschen?*): *Löschen · Enter* nimmt seine Datei aus dem Ordner der
Datenbank, *Behalten · Esc* behält ihn; auf der Karte der Datenbank holt Strg+Z ihn zurück.

### Dateien aus dem Dateimanager
<!-- en: files-from-the-file-manager b12bbff1 -->

Ein Doppelklick auf eine Datei `.pgn`, `.fen` oder `.epd` kann RookStudio öffnen: eine Partie auf dem Brett, mehrere auf
der Seite Datenbanken, ohne Kopie gelesen (*In eine neue Datenbank importieren* kopiert sie mit einer Geste); mehrere
Stellungen werden in eine neue, nach der Datei benannte Datenbank importiert. Welche Typen, wird beim ersten Start
gewählt (`.pgn` angehakt) und später in *Einstellungen*, *Dateien*. Unter Windows wird RookStudio in
die Einstellungen Ihres Kontos eingetragen: Es wird das Programm der Typen, die noch kein anderes Programm haben, und
*Öffnen mit* bietet es für die anderen an. Unter Linux wird es Ihrem Desktop bekannt gemacht (eine Desktop-Datei in
Ihren Anwendungen, die Typen FEN und EPD), und der Dateimanager bietet es an: Sie wählen es. Unter macOS meldet die
Anwendung die Typen selbst an. Eine auf der Kommandozeile übergebene Datei (`rookstudio game.pgn`) öffnet sich ebenso.

### Die Partieliste
<!-- en: the-game-list 4351c6a6 -->

Die Liste zeigt für jede Partie Nummer, Spieler, Elo, Ergebnis, Veranstaltung, Datum, ECO-Code und Länge; ein Klick auf
eine Überschrift sortiert sie. Die in der Namenstabelle der Datenbank zusammengeführten Schreibweisen eines Spielers
(siehe [Spielernamen](#spielernamen)) erscheinen unter dem Namen des Spielers, und unter der Maus sagt der Name, wie die
Partie ihn schreibt. Der Schnellfilter darüber nimmt freie Wörter: Spieler, Veranstaltung, Jahr, ECO-Code,
Ergebnis (`carlsen 2024 B90`). ↑ ↓ gehen durch die Liste, und die gewählte Partie erscheint daneben, auf einem kleinen
Brett mit ihren Zügen; Enter oder ein Doppelklick öffnet sie auf der Seite Brett. Millionen Partien scrollen und
sortieren sich sofort. **Partien**, **Turniere**, **Spieler**, **Kommentatoren**, **Quellen**, **Mannschaften** und
**Themen**, neben dem Namen der Datenbank über der Liste (Alt+1 bis Alt+7), wechseln zwischen ihren Partien, ihren
Namen und den Themen ihrer Partien (siehe [Spieler, Kommentatoren, Quellen und
Mannschaften](#spieler-kommentatoren-quellen-und-mannschaften), [Turniere und Kreuztabellen](#turniere-und-kreuztabellen)
und [Themen der Partien](#themen-der-partien)). Die Einleitung einer Datenbank erscheint zugeklappt über ihrer Liste
(siehe [Die Texte einer Datenbank](#die-texte-einer-datenbank)). *Exportieren…*, nach der Zahl der Partien, macht aus der
gewählten Partie oder den Partien des Filters eine Seite zum Nachspielen, ein animiertes GIF, ein PDF oder eine
PGN-Datei, auf Wunsch mit den Spielernamen aus der Namenstabelle (siehe [Exportieren
und drucken](#exportieren-und-drucken)). *Übungen entnehmen…*, in der Leiste der Liste, lässt die Engine im
Hintergrund die Stellungen dieser Partien finden, in denen ein Zug gewinnt oder die Partie rettet: eine Sammlung zum
Lösen (siehe [Übungen aus einer Datenbank](#übungen-aus-einer-datenbank)).

### Partien wählen
<!-- en: choosing-games a168e0d6 -->

Strg+Klick fügt eine Partie zu den gewählten hinzu oder nimmt sie heraus, Umschalt+Klick wählt alle Partien ab der
zuletzt angeklickten, die Leertaste die Partie unter dem Cursor, Strg+A jede Partie des Filters; eine Leiste über der
Liste sagt, wie viele gewählt sind. Was folgt, wirkt auf die gewählten Partien, sonst auf die Partie unter dem Cursor.
**C** kopiert sie in eine andere Datenbank (oder *Ablage*), **D** verschiebt sie, im Hintergrund mit ihrem Fortschritt.
**Entf** löscht sie: Eine gelöschte Partie bleibt in der Datenbank, ausgegraut unter dem Chip *Gelöscht* der Leiste (der
sie zeigt oder ausblendet), und Enter auf ihr holt sie zurück; *Datenbank komprimieren* entfernt die gelöschten Partien
endgültig (siehe [Wartung](#wartung)). **K** markiert sie, **E** bearbeitet ihre Kopfdaten, **N** bereinigt sie (siehe
[Eine Partie bereinigen](#eine-partie-bereinigen)), **Strg+T** ordnet sie in ein Thema von Ihnen ein (siehe [Ihre
eigenen Themen](#ihre-eigenen-themen)). Strg+Z macht die letzte dieser Änderungen rückgängig, und die kopierten Partien
werden aus ihrer neuen Datenbank herausgenommen.

### Spalten der Liste
<!-- en: columns-of-the-list 1411b757 -->

*Spalten…*, über der Liste, zeigt oder verbirgt die Spalten, die standardmäßig nicht da sind: Ort, Runde, Kommentator,
Eröffnung, Bedenkzeit, Notizen, Elo-Schnitt, die Variante (siehe [Schachvarianten](#schachvarianten)), die ersten drei
Themen der Partie (siehe [Themen der Partien](#themen-der-partien)). Jede Datenbank behält ihre eigenen Spalten, ihre
Reihenfolge und ihre Breiten, so wie Sie sie verlassen.

### Markierungen und kritische Stellungen
<!-- en: marks-and-critical-positions 538f0092 -->

Die **Markierungen** einer Partie sagen, was sie für Sie ist: beste Partie, entscheidende Partie, Musterpartie,
Neuerung, Eröffnungstheorie, Taktik, Strategie, Endspiel und eine orange Flagge. K öffnet ihr Menü über den gewählten
Partien, eine Ziffer von 1 bis 9 setzt eine Markierung oder nimmt sie weg; die Spalte *Markierungen* zeigt sie als
Punkte, und die Vorschau nennt sie. Sie werden als lesbares Tag ins PGN der Partie geschrieben
(`[Marks "model novelty"]`), und die Medaillen einer importierten ChessBase-Datenbank werden darin übernommen.

Eine **kritische Stellung** wird auf dem Brett markiert: Alt+K bei der Stellung (Strg+K, *Diese Stellung als kritisch
markieren*). Sie wird in der Partie wie ihre Pfeile gespeichert, und die Vorschau der Partieliste listet die kritischen
Stellungen der gewählten Partie auf.

### Spieler, Kommentatoren, Quellen und Mannschaften
<!-- en: players-annotators-sources-and-teams b0ec75c4 -->

Der Tab **Spieler** listet die Spieler der Datenbank mit ihren Partien, ihrer Punktzahl, ihren Wertungen und Jahren
auf; ↑ ↓ wählen einen, Enter zeigt seine Partien in der Liste, **D** öffnet sein Dossier, **F** seine FIDE-Karte, **N**
führt eine andere Schreibweise seines Namens in *Spielernamen* zusammen (siehe [Spielernamen](#spielernamen)).
**Kommentatoren**, **Quellen** und **Mannschaften** listen diese Namen mit ihren Partien auf: Enter zeigt die Partien;
zwei Schreibweisen eines Namens werden mit Strg+Klick oder der Leertaste gewählt, dann führt **F** sie zusammen, jede
Partie der anderen Schreibweise mit der behaltenen neu geschrieben (*Die andere Schreibweise behalten* vertauscht sie),
und Strg+Z macht es rückgängig.

### Themen der Partien
<!-- en: themes-of-the-games 2a9eea9f -->

**Themen**, der siebte Tab über der Liste einer Datenbank (Alt+7, oder Strg+K *Themen dieser Datenbank*), ordnet ihre
Partien danach, was in ihnen geschieht: achtzehn Themen, die RookStudio allein aus den Zügen findet, ohne Engine, und
ein eigener Baum (siehe [Ihre eigenen Themen](#ihre-eigenen-themen)).

Wenn der Tab eine Datenbank zum ersten Mal zeigt, werden ihre Partien im Hintergrund angesehen, auf den Kernen, die der
Rechner frei lässt, mit ihrem Fortschritt, *Pause* und *Abbrechen*; die gefundenen Themen erscheinen nach und nach. Ein
Kern sieht etwa 165.000 Partien pro Sekunde an: Eine Datenbank mit fünf Millionen Partien braucht etwa eine halbe Minute.
Was gefunden wird, wird neben der Datenbank aufbewahrt, wie ihre Namenstabelle, und geht mit ihren Kopien, Sicherungen
und Versionen; in die Partien wird nichts geschrieben. Die Partien, die ein Import einer Datenbank hinzufügt, deren
Themen gefunden wurden, werden nach seinem Ende angesehen; ersetzte oder zurückgeholte, wenn der Tab die Datenbank das
nächste Mal zeigt; und wenn eine neue Version von RookStudio die Regeln ändert, wird jede Partie erneut angesehen. Ein
abgebrochener Lauf behält, was er gefunden hat (*12.000 von 48.000 Partien der Datenbank angesehen.*, *Die übrigen
durchsehen*). Eine Datenbank, in die ein anderes Programm schreibt, bekommt ihre Themen nur für die Sitzung.

Links die Themen nach Gruppe, jedes mit seinen Partien, dann *Ihre Themen*; ↑ ↓ wählen eines, und die Regel eines
Themas erscheint am Cursor. In der Mitte das gewählte Thema: seine Partien und ihr Anteil an der Datenbank, dann wie die
Seite, die es hatte, abschnitt, gegenüber der Ausbeute von Weiß in der Datenbank (*Die Seite, die es hatte: +512 =401
−397, 54,4 % (die Datenbank: 52,8 % für Weiß). Als Weiß 56,1 %, als Schwarz 51,9 %.*), oder, bei einem Thema des ganzen
Bretts (entgegengesetzte Rochaden, ein offenes Zentrum, ein Endspiel…), die Ausbeute von Weiß in seinen Partien. Dann:

- *Diese Partien öffnen · Enter*: die Liste nur mit diesen Partien;
- *Mit diesem Thema suchen · Strg+F*: der Suchbereich mit seinem Kriterium *Thema* darauf gesetzt, um weitere Kriterien
  hinzuzufügen;
- *Baum dieser Partien*: der Tab Baum des Bretts mit diesen Partien, ihre Züge aus seiner Stellung nach Jahr und
  Wertung (siehe [Der Baum eines Filters, nach Jahr und Wertung](#der-baum-eines-filters-nach-jahr-und-wertung)).

| Gruppe | Thema | Gefunden, wenn |
|---|---|---|
| Der Angriff | Königsangriff | Drei oder mehr Figuren einer Seite, ihre Dame darunter, greifen die Felder um den anderen König an (sein Feld und die Nachbarfelder), drei Züge in Folge, zwischen den Zügen 9 und 40 |
| | Entgegengesetzte Rochaden | Weiß rochierte auf einem Flügel und Schwarz auf dem anderen, die Damen noch auf dem Brett |
| Materialopfer | Gewinnbringendes Opfer | Ein Schlagzug oder Schach einer Seite, die höchstens einen Bauern zurückliegt, nach dem sie während der nächsten zwei Antworten des Gegners zwei Bauern oder mehr zurückliegt (eine Leichtfigur zählt 3, ein Turm 5, eine Dame 9), gefolgt von einem eigenen Schach innerhalb von zwei Zügen, in einer Partie, die sie innerhalb von zwanzig Zügen gewann |
| | Gambit | In ihren ersten zehn Zügen zog eine Seite einen Bauern vor, der sofort geschlagen wurde, und lag fünf Züge später noch einen Bauern oder mehr zurück |
| Die Bauern | Isolierter d-Bauer | Ein Bauer auf d4 (d5 für Schwarz) ohne c- oder e-Bauern seiner Seite, die andere Seite ohne d-Bauern, aber mit einem c- oder e-Bauern, acht Züge in Folge zwischen den Zügen 12 und 30 gehalten |
| | Karlsbader Struktur | d4 gegen d5, die Seite ohne ihren c-Bauern (ihr e-Bauer auf dem Ausgangsfeld oder einen Schritt vorgerückt) gegen die Seite ohne ihren e-Bauern (ihr c-Bauer auf dem Ausgangsfeld oder einen Schritt vorgerückt), fünf Züge in Folge |
| | Maróczy-Aufbau | Bauern auf c4 und e4 ohne d-Bauern, gegen einen d-Bauern auf d6 oder d7, keinen c-Bauern und keinen e-Bauern jenseits von e5, fünf Züge in Folge |
| | Igel | Bauern auf a6, b6, d6 und e6 (a3, b3, d3 und e3 für Weiß) ohne c-Bauern, gegen Bauern auf c4 und e4 und keinen d-Bauern, fünf Züge in Folge |
| | Minoritätsangriff | Nach einer Karlsbader Struktur bringt die Seite ohne c-Bauern ihren b-Bauern nach b5 (b4 für Schwarz), während d4 noch d5 gegenübersteht und der c-Bauer der anderen Seite auf seinem Ausgangsfeld oder einen Schritt vorgerückt steht |
| Die Figuren | Läuferpaar | Eine Seite behält beide Läufer gegen einen Gegner, der nicht mehr beide hat, zehn Züge in Folge ab Zug 11 |
| | Ungleichfarbige Läufer | Jede Seite hat einen Läufer, auf Feldern entgegengesetzter Farbe, fünf Züge in Folge |
| | Fianchetto | Ein Läufer auf dem zweiten Feld seines Springers (g2, b2, g7 oder b7) hinter dem einen Schritt vorgerückten Springerbauern, fünf Züge in Folge |
| Das Zentrum | Offenes Zentrum | Kein Bauer auf der d- und der e-Linie, acht Züge in Folge zwischen den Zügen 9 und 40 |
| | Geschlossenes Zentrum | Der d- und der e-Bauer von Weiß, jeder von einem schwarzen Bauern direkt davor blockiert, acht Züge in Folge zwischen den Zügen 9 und 40 |
| Ohne Damen | Mittelspiel ohne Damen | Keine Dame auf dem Brett ab vor Zug 26, jede Seite mit zwei Türmen und einer Leichtfigur oder gleichwertigem Material (13 in Figuren), das Material bis auf einen Bauern gleich, fünf Züge in Folge |
| Die Endspiele | Turmendspiel | Nur Könige, Türme und Bauern, mindestens ein Turm auf jeder Seite, zwei Züge in Folge oder am Ende der Partie |
| | Leichtfigurenendspiel | Nur Könige, Läufer, Springer und Bauern, mindestens eine Leichtfigur auf jeder Seite, zwei Züge in Folge oder am Ende der Partie |
| | Bauernendspiel | Nur Könige und Bauern, zwei Züge in Folge oder am Ende der Partie |

Die Regeln verlangen, dass ein Thema anhält, damit ein grober Fehler einer schnellen Partie nicht als Plan gelesen
wird: in einem Monat Lichess-Partien (CC0, meist Blitz) wurde der Königsangriff in etwa 3 % von ihnen gefunden, ein
gewinnbringendes Opfer in 6 %, ein Fianchetto in 30 %. Der Königsangriff, ein Opfer, ein Gambit, die Bauernformationen,
das Läuferpaar und ein Fianchetto gehören der Seite, die sie hatte, und eine Partie kann sie für beide Seiten haben; die
anderen Themen betreffen das ganze Brett.

Anderswo: Die Spalte *Themen* der Liste (*Spalten…*) gibt die ersten drei Themen jeder Partie an, zuerst die gefundenen,
dann Ihre, und die Vorschau der gewählten Partie eine Zeile *Themen:*. Der Tab **Kopfdaten** der Suche hat ein Kriterium
*Thema*: *Beliebig*, ein gefundenes Thema oder eines von Ihnen; bei einem Thema einer Seite *jedes Ergebnis*, *die
Seite, die es hatte, gewann* oder *die Seite, die es hatte, verlor*. Eine gespeicherte Suche behält es (siehe
[Suchen](#suchen)). Das Dossier eines Spielers wertet sie nach Thema aus (siehe [Der Spielstil eines
Spielers](#der-spielstil-eines-spielers)).

### Ihre eigenen Themen
<!-- en: your-own-themes f107eada -->

Ihre eigenen Themen sind ein Baum, der in der Datenbank aufbewahrt wird, mit ihren Kopien, Sicherungen und Versionen:
Ein Thema ist ein Ordner von Partien, eine Partie kann in mehreren sein, und ein Thema kann andere enthalten.

**Strg+T** ordnet Partien in eines davon ein: in der Partieliste die gewählten Partien, sonst die unter dem Cursor
(Strg+K *In ein Thema einordnen… · Strg+T*); auf der Seite Brett die gezeigte Partie, wenn sie aus einer Ihrer
Datenbanken stammt (*Diese Partie in ein Thema einordnen… · Strg+T*). Ein Feld in der Mitte des Fensters fragt, in
welches: Tippen Sie ein paar Buchstaben eines Ihrer Themen oder den Namen eines neuen (*Enter: ein neues Thema
„Najdorf-Pläne“*); ↑ ↓ wählen, Enter ordnet sie ein, Esc verlässt das Feld. Die Seite sagt dann, wie viele wohin kamen,
und Strg+Z (oder *Rückgängig · Strg+Z*) nimmt sie wieder heraus.

Auf dem Tab Themen, unter *Ihre Themen*:

- **N** (oder *+ Neues Thema… (N)*) legt eines an: sein Name, dann Enter;
- **F2** (oder *Umbenennen · F2*) benennt das gewählte Thema um;
- ein auf ein anderes gezogenes Thema kommt in dieses hinein, auf *Ihre Themen* gezogen zurück auf die oberste Ebene;
  *Ein Thema darin* legt dort ein neues an;
- **Entf** (oder *Entfernen · Entf*) zeigt zuerst, was geht (*„Najdorf-Pläne“ und die 2 Themen darin entfernen?*): Enter
  entfernt es, Esc behält es; seine Partien bleiben in der Datenbank, und Strg+Z holt das Thema zurück;
- *Einer gespeicherten Suche folgen…* macht seine Partien zu denen, die eine im Suchbereich gespeicherte Suche findet
  (siehe [Suchen](#suchen)), bei jedem Import neu gefunden, neben den von Hand eingeordneten; *Regel* erscheint neben
  seiner Zahl, und *Nicht mehr verfolgen* beendet es. Die Kriterien der Suche werden in die Datenbank kopiert, damit
  das Thema mit ihr geht.

Die Zahl eines Themas ist die seiner eigenen Partien, nicht die der Themen darin. *Diese Partien öffnen*, *Mit diesem
Thema suchen* und *Baum dieser Partien* funktionieren wie bei den gefundenen Themen, und die Ausbeute der Seite ist die
von Weiß in seinen Partien. Ihre Themen sind keine Markierungen: Die Markierungen (beste Partie, Neuerung…) bleiben,
was sie sind, eine Spalte und ein Kriterium (siehe [Markierungen und kritische
Stellungen](#markierungen-und-kritische-stellungen)). Ein Turnier oder eine ohne Kopie gelesene PGN-Datei und eine
Datenbank, in die ein anderes Programm schreibt, nehmen kein Thema von Ihnen an: Deren Themen bleiben, wie sie sind.

### Kopfdaten vieler Partien
<!-- en: headers-of-many-games b4a371d6 -->

**E** öffnet die Kopfdaten der gewählten Partien (oder eines Turniers, aus dem Tab **Turniere**): Jedes Feld wird
behalten, wie es ist, auf einen Wert gesetzt oder geleert, und die Wertungen lassen sich aus der Spielertabelle
übernehmen (eine Wertung aus den zwölf Monaten um die Partie) oder leeren. Bevor sich etwas ändert, zeigen die ersten
300 Partien, was aus jeder würde; *Anwenden* schreibt sie im Hintergrund, und Strg+Z macht es rückgängig. Mehr als 1.000
Partien: Vorher wird eine Version der Datenbank behalten (siehe [Sicherungen und Versionen](#sicherungen-und-versionen)).

### Der Bericht zu einer Datenbank
<!-- en: the-report-on-a-database 5db2774c -->

*Bericht*, unter einer Datenbank oder neben dem Schnellfilter der Liste (*Bericht zu diesem Filter*), zeigt anstelle der
Liste eine Seite: ihre Partien nach Jahr, die Ergebnisse mit ihren Anteilen, die mittlere Wertung und ihre Spanne, die
mittlere Länge, die meistgespielten Eröffnungen (ihr ECO-Code mit ihrem Namen), die Spieler und die Veranstaltungen mit
den meisten Partien. Eine angeklickte Eröffnung filtert die Liste nach ihrem ECO-Code; ein Spieler oder eine
Veranstaltung öffnet den Tab **Spieler** oder **Turniere**. Darunter *Die Qualität der Züge* ihrer zehn häufigsten
Spieler, aus ihren analysierten Partien, der Rest auf Ihren Klick analysiert (siehe [Die Qualität der
Züge](#die-qualität-der-züge); Strg+K *Die Partien der Spieler dieses Berichts analysieren*). *Als PDF exportieren…* und
*HTML-Seite…* machen eine Datei daraus (siehe [Exportieren und drucken](#exportieren-und-drucken)); Esc kehrt zurück.
Strg+K hat *Bericht zu dieser Datenbank* und, wenn ein Filter eingegeben ist, *Bericht zu diesem Filter*.

### FIDE-Karten
<!-- en: fide-cards cdb94a31 -->

Die **FIDE-Karte** eines Spielers (Titel, Föderation, Geburtsjahr, FIDE-ID, Standard-, Schnellschach- und Blitzwertung)
wird bei Lichess abgefragt, das die Liste der FIDE führt, ohne Konto und nur, wenn Sie es verlangen: *FIDE-Karte von …*,
im Menü des Rechtsklicks auf einen Namen der Partieliste oder in der Vorschau der Partie. Eine Partie, die die FIDE-ID
des Spielers angibt (*WhiteFideId*, wie die Übertragungen von Lichess), sendet diese ID; sonst wird der Name gesendet,
und wenn mehrere Spieler der FIDE-Liste so heißen, wählen Sie, welcher es ist. Die Karte wird für diesen Namen in Ihrem
Profil gespeichert: Sie erscheint dann, wenn die Maus über dem Namen steht, und in der Vorschau. *Auf lichess.org*
öffnet dort die Seite des Spielers, *Dossier von …* sein Dossier (siehe [Das Dossier eines
Spielers](#das-dossier-eines-spielers)). Ein Spieler, der in der Namenstabelle der Datenbank der FIDE-Elo-Liste
zugeordnet ist, zeigt stattdessen die Karte der Liste, ohne Lichess zu fragen. Die Karte bietet auch das Foto des
Spielers und seine Wertung Monat für Monat an, jedes bei Lichess abgefragt, wenn Sie es verlangen (siehe [Foto und
FIDE-Verlauf eines Spielers](#foto-und-fide-verlauf-eines-spielers)).

### Foto und FIDE-Verlauf eines Spielers
<!-- en: a-players-photo-and-fide-history cad50461 -->

Eine FIDE-Karte (der Rechtsklick auf einen Namen, die Vorschau der Partie, **F** auf dem Tab Spieler, Strg+K *Die
FIDE-Karte von …* in einem Dossier, Enter in der FIDE-Liste) hat zwei Dinge mehr, jedes nur bei Lichess abgefragt, wenn
Sie es verlangen, ohne Konto und nie während einer Ihrer Partien auf Lichess (siehe [Fairplay](#fairplay)).

**Das Foto**: neben den Zeilen der Karte *Foto zeigen · Lichess, ~5 KB*. Ein Klick fragt Lichess nach dem Foto, das
seine FIDE-Karte nennt: eine Anfrage, oder zwei bei einer Karte, die aus der FIDE-Liste stammt oder von einer früheren
Version aufbewahrt wurde (zuerst die Karte von Lichess, für die Adresse des Fotos, dann das Foto). Es ist ein kleines
WebP-Bild, etwa 5 KB, in Ihrem Profil neben den Karten aufbewahrt, mit seinem Bildnachweis darunter (*Foto: …*), und nie
irgendwohin gesendet. *Kein Foto auf Lichess*, wenn es keines gibt. **Spielerfotos**, auf der Karte selbst: *auf
Anfrage* (der Klick oben), *immer* (jede gezeigte Karte fragt Lichess selbst nach ihrem Foto, eine Anfrage pro Spieler,
nie während einer Partie auf Lichess) oder *nie* (kein Foto gezeigt oder abgefragt; die aufbewahrten bleiben in Ihrem
Profil).

**Seine FIDE-Wertung, Monat für Monat**: eine Kurve seiner Standardwertung (in der Akzentfarbe), Schnellschach- und
Blitzwertung (heller), die Jahre darunter, die Wertungen eines Monats unter der Maus. *Lichess fragen · Enter* fragt
Lichess einmal nach den Monaten, die es aufbewahrt (eine Anfrage mit der FIDE-ID); bis dahin hat die Kurve die Monate
der FIDE-Listen in Ihrem Profil. Sie wird aufbewahrt und durch jede FIDE-Liste ergänzt, die Sie danach herunterladen,
wobei der Monat einer Liste nie einen ersetzt, den Lichess geliefert hat (*Von Lichess, abgefragt am …; ergänzt durch
die FIDE-Listen, die Sie herunterladen*). Ein Monat im Kalender der FIDE ohne Wertung ist eine Lücke in der Kurve, kein
Gefälle. Wenn Lichess nicht antwortet, sagt die Karte es, mit *Erneut versuchen*; *Lichess bittet, eine Minute zu
warten* bedeutet genau das.

Was den Rechner verlässt: die FIDE-ID oder die Adresse des Fotos auf dem Bildserver von Lichess, wenn Sie klicken (oder,
mit *immer*, wenn eine Karte erscheint); nichts sonst und nichts über Sie.

### Das Dossier eines Spielers
<!-- en: a-players-dossier 479f9e23 -->

Das **Dossier** eines Spielers stellt zusammen, was Ihre Datenbanken über ihn wissen. Es öffnet sich über seinen Namen:
*Dossier von …* im Menü des Rechtsklicks auf einen Namen der Partieliste, in der Vorschau einer Partie oder auf einer
FIDE-Karte; Strg+K, *Dossier: Duval*; *Eine Partie vorbereiten gegen* auf der Seite Lichess (siehe [Eine Partie
vorbereiten](#eine-partie-vorbereiten)). Es erscheint anstelle der Seite, und Esc geht zurück. Es wird bei jedem Öffnen
neu erstellt, aus Ihren Datenbanken, wie sie sind, im Hintergrund mit niedriger Priorität, mit seinem Fortschritt und
*Abbrechen* (höchstens ein paar Sekunden, selbst für einen Spieler mit Tausenden von Partien unter Millionen); nichts
davon wird aufbewahrt außer der Stichprobe, mit der sein Spielstil verglichen wird, und den Analysen seiner Partien, die
wieder dienen.

Seine Partien werden über die Namenstabelle jeder Datenbank gefunden (siehe [Spielernamen](#spielernamen)): alle
Schreibweisen eines Spielers zusammen, in jeder Ihrer Datenbanken außer denen mit den Partien eines Kontos auf Lichess
oder chess.com (*Lichess · Name*, *chess.com · Name*: Das sind die Online-Quellen). Ein der FIDE-Elo-Liste zugeordneter
Spieler wird von seinen Namensvettern über die FIDE-ID unterschieden, die die Partien angeben, und die Partien, die
gespielt wurden, bevor er spielen konnte, werden ausgelassen. Hat die FIDE-Liste mehrere Spieler dieses Namens, fragt
das Dossier, welcher es ist, und schlägt zuerst den vor, dessen Wertung zu seinen Partien passt: ↑ ↓ wählen, Enter
speichert die Wahl in den Namenstabellen, und das Dossier nimmt dann nur die Partien dieses Spielers (Strg+Z macht es
rückgängig; *Nicht jetzt* zeigt alle Partien dieses Namens).

Oben: Titel, Föderation, Geburtsjahr und FIDE-Wertungen des Spielers, wenn er der Liste zugeordnet ist, und woraus es
besteht: Ihre Datenbanken, mit ihren Partien und Jahren, und Lichess und chess.com, wenn sie angehakt sind. *Seine
Partien in der Liste* zeigt sie auf der Seite Datenbanken; *Drucken…* macht aus dem Dossier ein PDF von wenigen Seiten,
*HTML-Seite* eine eigene Seite, deren Varianten sich auf einem Brett nachspielen lassen (siehe [Exportieren und
drucken](#exportieren-und-drucken)). Dann seine Tabs, Alt+1 bis Alt+6 (Strg+Bild↓ und Strg+Bild↑ gehen von einem zum
nächsten):

- **Übersicht**: seine ersten Züge mit Weiß und seine Ausbeute, seine Antworten mit Schwarz auf die ersten Züge, die ihm
  am häufigsten begegnen, seine Wertung über die Jahre, seine Ergebnisse gegen stärkere und schwächere Spieler, seine
  Bauernstrukturen und Ihre Partien gegen ihn (Ihre Namen sind die aus *Einstellungen › Ihre Namen*); dann seine letzten
  Partien. Ein Klick öffnet eine auf der Seite Brett, mit dem Dossier als Liste: Strg+← und Strg+→ gehen durch seine
  Partien, und *Zurück zum Dossier* kehrt zurück. Darunter die Orte, an denen er gespielt hat, auf einer Karte (siehe
  [Die Spielorte](#die-spielorte));
- **Eröffnungen**: seine Varianten mit Weiß und mit Schwarz, nach ECO-Code, jede mit ihren Partien, ihren Gewinnen,
  Remis und Verlusten, seiner Ausbeute und dem letzten Jahr, in dem er sie gespielt hat. Ein Klick öffnet die Variante
  auf der Seite Brett, ihren Tab Baum nur auf seinen Partien, von seiner Seite aus (*Duval, Anne mit Weiß*). Darunter
  die Lücken Ihrer Repertoires gegen ihn: die Varianten, die er dreimal oder öfter spielt und auf die Ihre Repertoires
  keine Antwort haben, die häufigsten zuerst;
- **Wertung und Strukturen**: seine Wertung Jahr für Jahr, der Mittelwert der Elo, die seine klassischen Partien in
  jedem Jahr angeben (keine Kurve unter drei Jahren), seine höchste und was die FIDE-Liste sagt; seine Bauernstrukturen
  beim 20. Zug, wie die Fakten des Assistenten sie benennen (keine unter fünf Partien), ein Klick zeigt diese Partien in
  der Liste, die Suche Struktur geht von seinen Bauern aus; und wenn Sie Partien von ihm ausgewertet haben (Alt+G),
  seine Genauigkeit in jeder Phase und wohin seine klaren Fehler fallen;
- **Spielstil**: seine Zahlen gegenüber dem Durchschnitt der Partien der Datenbanken, in sechs Karten, dann seine
  Ausbeute nach Stärke der Gegner, seine Gegner und seine Veranstaltungen (siehe [Der Spielstil eines
  Spielers](#der-spielstil-eines-spielers));
- **Zugqualität**: seine Genauigkeit, sein Verlust und seine Übereinstimmung über seine analysierten Partien, wo seine
  Fehler liegen und was sie ihn gekostet haben, und *Spielt wie* (siehe [Die Qualität der Züge](#die-qualität-der-züge)
  und [Spielt wie](#spielt-wie));
- **Online**, wenn Lichess, chess.com oder beide angehakt sind: seine Varianten mit Weiß und mit Schwarz in diesen
  Partien, ein Klick öffnet eine wie oben; was er am Brett und auf jeder Website spielt, nebeneinander, mit seinem
  Niveau dort; Ihre Online-Partien gegen ihn; und die Lücken Ihrer Repertoires über alle diese Partien. *Bedenkzeiten*
  nimmt eine Bedenkzeit heraus oder fügt sie wieder hinzu: Jede Website zählt sie auf ihre Weise (5 Minuten und 5
  Sekunden pro Zug sind Blitz auf chess.com, Schnellschach auf Lichess). Es ist der einzige Tab eines Spielers ohne
  Partie in Ihren Datenbanken.

Was Partien des Dossiers in der Liste zeigt (*Seine Partien in der Liste*, eine Struktur, eine Zeile seines Spielstils,
ein Land), setzt *Dossier* anstelle von *Datenbanken* über die Liste: Diese Schaltfläche oder Esc führt zurück zum
Dossier.

*+ Lichess…* verknüpft sein Lichess-Konto mit ihm, die Verknüpfung in den Namenstabellen gespeichert, und hakt die
Quelle an: Seine Partien des letzten Jahres kommen wie bei einer gegen ihn vorbereiteten Partie; ein Klick auf den Chip
der Quelle nimmt sie heraus oder fügt sie wieder hinzu. *+ chess.com…* tut dasselbe mit seinem chess.com-Konto und
dessen letzten zwölf Monaten. Ein Name, der nur in den Partien eines Kontos vorkommt, etwa einer Ihrer Gegner auf
chess.com, gilt als Konto dieser Website: Das Dossier besteht aus den Partien, die Sie haben, und *Seine letzten
Monate…* fragt die Website nach den anderen. Unter zwanzig Partien sagt das Dossier, dass es eher Hinweise als Trends
gibt. Ein Spieler ohne Partie in Ihren Datenbanken wird so genannt, mit *Aus einer Quelle…*, *+ Lichess…* und *+
chess.com…*, um welche zu holen. Nichts verlässt den Computer, außer, sobald Sie eine Website anhaken, dem, was das
[Vorbereiten einer Partie](#eine-partie-vorbereiten) sendet. Offline zeigen die Quellen die Partien, die Sie haben.
Solange Sie auf Lichess oder im Fernschach auf chess.com gegen ihn spielen, zeigt das Dossier nichts von ihm.

### Der Spielstil eines Spielers
<!-- en: a-players-style b6f18f34 -->

**Spielstil**, der vierte Tab des Dossiers (Alt+4, oder Strg+K *Der Spielstil von Duval*), gibt Statistiken der Partien
eines Spielers, ohne Engine, jede neben dem Durchschnitt der Partien der Datenbanken des Dossiers: in Blau, was mehr
davon abweicht, als der Zufall erklären würde, in Grau, was innerhalb bleibt. Er wird im Hintergrund erstellt, sobald
das Dossier fertig ist, mit seinem Fortschritt und *Abbrechen*. Seine Karten:

- **Ergebnisse und Länge**: seine entschiedenen Partien, seine Remisen in weniger als 25 Zügen, die mittlere Länge
  seiner Partien und seine Siege, die ein Endspiel erreichten (sechs Figuren oder weniger außer Königen und Bauern, wie
  die Auswertungen eine Partie einteilen);
- **Das Risiko**: seine Opfer pro 10 Partien, wie die Spalte *Spektakulär* sie ohne Engine findet (Material gegeben,
  zwei Bauern oder mehr zurück nach der Antwort und auch nach der nächsten, siehe [Opfer und
  Kombinationen](#opfer-und-kombinationen)); seine Gambits mit Weiß und entgegengesetzte Rochaden, nach den Regeln des
  Tabs Themen (siehe [Themen der Partien](#themen-der-partien)); seine Niederlagen in weniger als 30 Zügen;
- **Abtausch und König**: beide Damen bis zum 25. Zug vom Brett, seine erste Rochade kurz oder lang, sein König im
  Zentrum bei Zug 20 (nicht rochiert, auf der d- oder e-Linie);
- **Die Endspiele**: wie oft er eines erreicht, seine Ausbeute dort, und seine Turm-, Leichtfiguren- und Bauernendspiele;
- **Sein Repertoire**: die Eröffnungen (ECO-Codes, wie das Dossier sie nach ihren Stellungen benennt), die 80 % seiner
  letzten 100 Partien mit jeder Farbe erreichen, gegenüber Spielern derselben Datenbanken mit ebenso vielen Partien; der
  Zug, bei dem seine Partien die bekannten Partien verlassen, im Durchschnitt: der erste, nach dem weniger als fünf
  andere Partien seiner Datenbank die Stellung erreichen (ihr Eröffnungsbaum, seine eigenen anderen Partien
  mitgezählt); die benannten Eröffnungen, die er in den letzten zwölf Monaten zum ersten Mal mit einer Farbe gespielt
  hat (nicht verglichen);
- **Nach Thema**: seine Ausbeute in den Partien eines Themas des Tabs Themen (*Entgegengesetzte Rochaden* oder
  *Isolierter d-Bauer, seines*, wenn er ihn hatte), zuerst die Themen, deren Ausbeute sich von seinen anderen Partien
  abhebt, dann die häufigsten, höchstens fünf.

Darunter **Nach Stärke des Gegners**: seine Ausbeute gegen Gegner 200 Punkte oder mehr unter ihm, 100 bis 199 darunter,
innerhalb von 100, 100 bis 199 darüber und 200 oder mehr darüber, gegenüber der Ausbeute, die die Tabelle der FIDE für
die Wertungsdifferenz jeder Partie erwartet (B.02 8.1.2, ohne ihre Grenze von 400 Punkten), mit einem Urteil gegen
stärkere und gegen schwächere Gegner: *über der erwarteten Ausbeute*, *wie erwartet*, *unter der erwarteten Ausbeute*
oder *zu wenige Partien für eine Aussage*. Die Bereiche folgen den Wertungen jeder Partie statt festen Werten: So lesen
sie sich für einen Vereinsspieler und einen Großmeister gleich und vermischen nicht die Jahre, in denen ein Spieler
schwächer war, mit denen, in denen er stärker war. Dann **Seine Gegner und Veranstaltungen**: die, denen er am
häufigsten begegnet ist, seine Veranstaltungen, die Ausgaben einer Veranstaltung zusammen (*Autumn Open · 6-mal · 54
Partien*).

Jede Zeile öffnet ihre Partien in der Liste ihrer Datenbank (ein Menü fragt, welche, wenn sie in mehreren sind), und
Esc auf dieser Liste führt zurück zum Dossier.

**Der Durchschnitt** ist der einer Stichprobe der Partien mit Uhr der Datenbanken: höchstens 5.000 pro
Bedenkzeitklasse, aus höchstens 3 Millionen angesehenen Partien, in einer eigenen Reihenfolge, bei jedem Lauf derselben;
die eigenen Partien des Spielers, Fernschachpartien, Partien aus einer aufgebauten Stellung und Partien ohne Züge werden
weggelassen. Er wird nach den Bedenkzeiten und Farben der Partien des Spielers gewichtet: Eine Blitzpartie von ihm wird
mit Blitzpartien verglichen, seine Zahlen mit Weiß mit denen von Weiß. Die Stichprobe wird einmal erstellt und für die
nächsten Dossiers derselben Datenbanken aufbewahrt; nichts verlässt den Rechner.

**Blau oder grau**: Eine Zahl ist blau, wenn ihre Differenz zum Durchschnitt größer ist als ihre Fehlerspanne bei 95 %:
ein Test für Anteile bei einem Anteil, ein t-Intervall bei einem Mittelwert, beide mit der eigenen Unsicherheit der
Stichprobe; die Breite des Repertoires gegenüber einem t-Vorhersageintervall von 10 bis 60 Spielern derselben
Datenbanken. Unter 30 Partien mit Uhr wird nichts verglichen: Seine Zahlen stehen allein. Über viele Partien wird eine
kleine Differenz blau: Blau sagt, dass eine Differenz kein Zufall ist, nicht, dass sie groß ist.

**Eine Ausbeute wird mit seiner eigenen verglichen**: Die Zeilen, die eine Ausbeute sind (*Seine Ausbeute darin*, *Nach
Thema*), werden mit seiner Ausbeute in seinen anderen Partien bei denselben Bedenkzeiten und Farben verglichen (*69 %*,
*andere Partien 78 %*), nicht mit dem Durchschnitt der Datenbanken, über dem ein starker Spieler überall liegt. Der Test
ist ein t-Intervall der Differenz bei 95 %, jede Gruppe mit ihrer eigenen Streuung, ein Remis als halber Punkt, ab 30
Partien in jeder Gruppe; der Tooltip der Zeile sagt es, mit dem Durchschnitt der Datenbanken zur Information. Die
Ausbeute eines gewinnbringenden Opfers bleibt gegenüber der der Datenbanken: Seine Regel macht sie zu 100 %.

Solange Sie auf Lichess gegen ihn spielen, zeigt der Tab nichts von ihm, wie der Rest des Dossiers (siehe
[Fairplay](#fairplay)).

### Die Qualität der Züge
<!-- en: the-quality-of-the-moves f82440ac -->

**Zugqualität** fasst die analysierten Partien vieler Spieler zusammen: ihre Genauigkeit, ihren mittleren Verlust, wie
oft sie den Zug der Analyse gespielt haben, ihre groben Fehler. Sie steht an drei Stellen des Bereichs Schach:

- in der Kreuztabelle eines Turniers: *Zugqualität*, der Umschalter neben *Kreuztabelle* (Alt+2); der fünfte Tab eines
  Mannschaftsturniers (Alt+5), der dritte eines K.-o.-Turniers (Alt+3);
- im Bericht zu einer Datenbank oder einem Filter: sein Abschnitt *Die Qualität der Züge*, für seine zehn häufigsten
  Spieler (siehe [Der Bericht zu einer Datenbank](#der-bericht-zu-einer-datenbank));
- im Dossier eines Spielers: sein fünfter Tab (Alt+5, oder Strg+K *Zugqualität: Duval*), mit dem, wo seine Fehler
  liegen und was sie ihn gekostet haben.

Eine Zeile pro Spieler, ↑ ↓ wählen einen: *Analysiert* (*7 von 9*, seine Partien hier mit einer Analyse);
*Genauigkeit*, die Formel von Lichess, wie sie die Auswertung einer Partie liefert, der Mittelwert über seine Partien;
*Verlust*, der mittlere Verlust pro Zug in Hundertstel eines Bauern; *Übereinstimmung*, der Anteil seiner Züge, die die
erste Wahl der Analyse sind, über die Züge, für die die Analyse einer Engine einen besten Zug angibt (die eigenen
Bewertungen einer Partie geben keinen an); *?? /100*, seine groben Fehler pro 100 Züge (ein Zug, der 30 Punkte
Gewinnchancen verliert, wie die Auswertung ihn beurteilt, siehe [Eine ganze Partie
analysieren](#eine-ganze-partie-analysieren)); und *Spielt wie* (siehe [Spielt wie](#spielt-wie)). Ein Klick auf einen
Namen oder **D** auf der gewählten Zeile öffnet sein Dossier.

**Was schon analysiert ist, dient zuerst**: die in Ihrem Profil aufbewahrten Auswertungen (die des Bretts, die der
Warteschlangen, die dieser Analyse: ein einziger Speicher, sodass eine hier analysierte Partie auf dem Brett ausgewertet
öffnet); dann die eigenen Bewertungen einer Partie (`[%eval]`: die Analyse von Lichess, die einer Übertragung), wenn sie
mindestens 9 ihrer 10 Züge bewerten, getrennt gezählt (*11 aus ihren eigenen Bewertungen*). Eine Partie mit Bewertungen
nur bei einigen Zügen wird von der Engine analysiert, ihre eigenen beiseitegelassen. Die Partien, deren Analyse jemand
bei Lichess angefordert hat, sind oft die schwächeren eines Spielers: an Lichess-Partien gemessen 0,7 bis 3,8
Genauigkeitspunkte unter den übrigen derselben Spieler. Eine nur aus ihnen gelesene Zahl würde niemandem schmeicheln.
Weggelassen: die laufenden Partien, die ohne Züge, die einer Variante oder von Chess960; eine Partie in zwei Datenbanken
zählt einmal.

**Der Rest wird hier analysiert**, auf Ihren Klick: *Die 42 nicht analysierten Partien analysieren · Gaia 4.5.1, 0,3 s
pro Zug, 8 Kerne · etwa 12 min*, dann *Starten · Enter*. *Die Engine oder die Zeit ändern…* wählt die Engine (zu Beginn
die Analyse-Engine des Bretts) und die Zeit pro Zug: *0,3 s*, *1,3 s* oder *5 s*, die Durchgänge der Auswertung bis
320.000, 1.280.000 oder 5.120.000 Knoten pro Stellung, je ein Kern (die genannte Zeit ist die eines Kerns mit tausend
Knoten pro Millisekunde). Sie läuft im Hintergrund, auf den Kernen, die die Turniere frei lassen, wie die
Warteschlangen, ein paar Partien auf einmal, mit *Pause* und *Abbrechen*: zuerst das Lesen durch Maia-3 für *Spielt
wie*, der günstigere Teil, dann das der Engine. Sie wartet, während Sie eine Partie auf Lichess spielen und während die
Analyse des Bretts läuft. Die Tabellen füllen sich, während die Partien kommen; jede Analyse bleibt, eine pro Partie, wie
eine Auswertung, und was erledigt ist, bleibt nach *Abbrechen*. Eine Analyse dient den drei Stellen: Die Partien einer
anderen Stelle schließen sich der laufenden an (*Seine 12 Partien dazunehmen*). Strg+K startet sie auch: *Die Partien
dieses Turniers analysieren*, *Die Partien dieses Filters analysieren*, *Die Partien der Spieler dieses Berichts
analysieren*.

**Wo seine Fehler liegen**, im Dossier, die Genauigkeit seiner Züge in jedem Fall, seine Züge und Partien am Cursor:

- *Nach Phase*: Eröffnung, Mittelspiel, Endspiel, wie die Auswertung eine Partie einteilt;
- *Nach Stellung*: scharf (ein Zug hält, oder die Bewertung schwankt von einer Tiefe zur nächsten) oder ruhig, nur
  gemessen, wo die Auswertung des Bretts die Schwierigkeit der Partie gemessen hat (siehe [Wie schwer die Partie zu
  spielen war](#wie-schwer-die-partie-zu-spielen-war));
- *Gegen*: schwächere oder stärkere Spieler, 100 Wertungspunkte oder mehr auseinander in der Partie;
- *Seine Stellung*: auf Gewinn (+2,00 oder mehr für ihn vor seinem Zug), ausgeglichen (−0,50 bis +0,50) oder auf
  Verlust (−2,00 oder weniger); die Stellungen dazwischen zählen zu keiner Gruppe.

**Was sie ihn gekostet haben**: die Partien, in denen er vor einem seiner Züge +2,00 oder mehr hatte und nicht gewann,
und die so verlorenen Punkte (½ für ein Remis, 1 für eine Niederlage). *Ansehen* listet sie auf; ein Klick öffnet eine
bei dem Zug, der aus einer Gewinnstellung am meisten hergab, die anderen als Liste des Bretts (Strg+← und Strg+→).

**Statistik, niemals ein Verdacht**: Diese Zahlen beweisen nichts darüber, wie eine Partie gespielt wurde. Die
Übereinstimmung mit einer Engine hängt von der Engine ab, von ihrer Zeit und von der Art der Stellungen: Die
Übereinstimmung eines starken Spielers ist in ruhigen Stellungen hoch, wo die guten Züge offensichtlich sind; keine
Schwelle trennt ehrliches Spiel von irgendetwas anderem; und wenige Partien sagen wenig aus (unter 20 sagt das Dossier
*Hinweise, keine Trends*). Die Übereinstimmung wird gezeigt, nie gedeutet, und von einer laufenden Online-Partie wird
nichts gelesen.

### Spielt wie
<!-- en: plays-like a54d0767 -->

**Spielt wie** schätzt die Wertung eines Spielers aus seinen Zügen: die Wertung, bei der Maia-3 (das Netz 5M, welches
Netz auch immer die Seite Spielen verwendet) seine Züge am wahrscheinlichsten findet, kalibriert an Lichess-Partien mit
bekannten Wertungen (die Datenbank von Lichess, CC0, November 2026). Es ist eine Schätzung, keine Messung: immer mit
ihrer Fehlerspanne bei 95 %, ihrer Skala und ihren Partien (*≈ 2280 ± 220, eine Lichess-Schnellschachwertung, in 212
Partien*). Sie braucht keine Engine-Analyse.

Die gelesenen Partien: mindestens 20 einer Bedenkzeitklasse; Standardschach aus der Ausgangsstellung, 30 Halbzüge oder
mehr; die Wertung des Gegners bekannt (Maia-3 liest einen Zug mit den Wertungen beider Spieler: Eine Partie ohne sie
wird gezählt und genannt, weggelassen). Blitz (die Grundzeit plus 40-mal das Inkrement von 179 bis 478 s) ergibt *eine
Lichess-Blitzwertung*; langsamere Partien (ab 479 s oder ohne Bedenkzeit: meist Partien am Brett) *eine
Lichess-Schnellschachwertung*; Bullet- und Fernschachpartien werden nicht geschätzt. Ein Spieler mit 20 Partien von
beidem bekommt beide Zeilen.

**Die Fehlerspanne**: etwa ± 390 im Blitz; mit langsamerer Bedenkzeit ± 250 bei 20 Partien, bis hinunter zu ± 220 bei
200 (Spieler einer Wertung unterscheiden sich so stark, wie viele Partien sie auch haben); anderthalbmal so breit unter
1200. Jenseits der gemessenen Wertungen (600 bis 2700 im Blitz, 700 bis 2500 mit langsamerer Bedenkzeit) nennt sie die
Grenze (*über 2500*). **Die Grenzen**: gemessen an Online-Partien von Spielern, die viel spielen; Partien am Brett, mit
noch langsamerer Bedenkzeit, wurden nicht gemessen; über 2400 liegt sie etwa 100 Punkte zu hoch, und wenige starke
Spieler wurden bei langsamen Bedenkzeiten gemessen.

**Das 5M**: Ohne es fällt nichts auf die Genauigkeit zurück. *Zugqualität* im Dossier bietet seinen Download an Ort und
Stelle an, den der Seite Spielen: 21 MB von Hugging Face, seine Lizenz die AGPL-3.0, bei der Ankunft geprüft, nie von
selbst heruntergeladen (siehe [Ein menschenähnlicher Gegner](#ein-menschenähnlicher-gegner)). Was den Rechner verlässt:
dieser Download, auf Ihren Klick; die Partien werden auf dem Rechner gelesen.

In einer Kreuztabelle erscheint die Spalte, wenn ein Spieler dort 20 Partien einer Klasse hat; sonst gibt sein Dossier
(D) sie über alle seine Partien an. Jede Seite einer Partie kostet etwa 4,4 s eines Kerns (sieben Bewertungen pro Zug),
einmal gelesen und neben der Analyse der Partie aufbewahrt, unter dem Namen des Netzes: Ein anderes Netz liest sie neu.

### Die Spielorte
<!-- en: the-places-played 99ee55d8 -->

Wo die Partien eines Spielers oder einer Datenbank gespielt wurden, auf einer von RookStudio gezeichneten Karte:

- im Dossier eines Spielers eine Karte der *Übersicht*: *Die Spielorte*, seine Länder nach seinen Partien schattiert,
  ihre Liste daneben, die drei mit den meisten (*Frankreich 212 · Deutschland 87 · Spanien 40 · 9 andere Länder*);
- auf dem Tab *Turniere* einer Datenbank setzt *Karte · M* (oder **M**) die Karte anstelle der Liste: ihre Partien nach
  Land, mit ihren Partien und Turnieren; M noch einmal bringt die Liste zurück.

Strg+K hat *Die Spielorte* für beide. Ein Land unter der Maus nennt seine Partien; ein Klick darauf, auf der Karte oder
in der Liste, zeigt diese Partien in der Partieliste (Esc zurück zum Dossier, wenn sie von dort kam).

Das Land einer Partie wird aus ihrem `Site` gelesen: ein Code an seinem Ende (*Paris FRA*, *London (ENG)*), zuerst die
Föderationen der FIDE, dann die Ländercodes der Karte, sonst der Name eines Landes, auf Englisch oder wie das Land ihn
schreibt (*España*, *Schweiz*); sonst aus dem Tag `EventCountry` ihrer Veranstaltung. England, Schottland und Wales
zählen als Vereinigtes Königreich, FRG und GDR als Deutschland; URS, TCH, YUG, SCG und INT ergeben keines, da diese
Länder mehrere heutige sind. Eine Partie, deren Ort kein Land nennt (online oder nur eine Stadt), wird getrennt gezählt
(*42 Partien ohne Land*).

Die Karte ist die von Natural Earth (gemeinfrei), mit dem Programm ausgeliefert: Keine Kachel wird geholt, online wird
nichts abgefragt. Die für ihren Maßstab zu kleinen Länder sind Punkte an ihrer Hauptstadt.

### Turniere und Kreuztabellen
<!-- en: tournaments-and-crosstables 07feea90 -->

*Turniere*, neben *Partien* über der Liste einer Datenbank, zeigt ihre Turniere: die Partien einer Veranstaltung, ihr
Ort und ihr Jahr (ein Turnier von Dezember bis Januar bleibt eines; dieselbe Veranstaltung an zwei Orten, mit eigenen
Spielern, ergibt zwei). Online-Partien, die keine Veranstaltung mit angegebenen Runden teilen, gehören zu keinem: Eine
Datenbank mit solchen sagt, dass sie kein Turnier hat, und bietet *Partien* an. Jedes Turnier gibt sein System, seine
Spieler, seine Runden, den Elo-Schnitt seiner Spieler und seine Partien an, *286 von 288* in Orange, wenn Partien
fehlen. Die Liste ist nach Elo-Schnitt sortiert; ein Klick auf eine Überschrift sortiert sie anders, und ihr Filter
(Strg+L) nimmt Wörter der Veranstaltung, des Orts oder des Jahres. Die Liste einer großen Datenbank wird im
Hintergrund mit ihrem Fortschritt erstellt (ein paar Sekunden für zehn Millionen Partien) und aufbewahrt, bis sich die
Datenbank ändert. *Karte · M* (oder **M**) zeigt die Partien der Datenbank nach Land anstelle der Liste (siehe [Die
Spielorte](#die-spielorte)).

Das System wird aus den Partien geschätzt: ein Rundenturnier, wenn jeder gegen jeden gespielt hat (ein doppelrundiges,
wenn sich jedes Paar zweimal getroffen hat), ein Mannschaftsturnier, wenn seine Partien Mannschaften angeben, die in
Matches aufeinandertreffen (siehe [Mannschaftsturniere](#mannschaftsturniere)), ein K.-o.-Turnier, wenn seine Paare in
einer Runde mehrere Partien spielen (siehe [K.-o.-Turniere](#k-o-turniere)), sonst Schweizer System; *?*, wenn es nicht
sicher ist (ein Paar hat sich öfter getroffen, als sein System es zulässt, Partien fehlen in einem Feld, das so klein
ist wie das eines Rundenturniers). Ein Klick auf das System ändert es, für das Turnier gespeichert. Strg+K
*Kreuztabelle dieses Turniers* öffnet die Kreuztabelle des Turniers der in der Liste gewählten Partie, sonst der Partie
des Bretts.

Ein Klick auf ein Turnier oder Enter öffnet anstelle der Liste seine **Kreuztabelle**, und Esc geht zurück; auch Strg+K
öffnet eine (*Kreuztabelle: Autumn Open*). Die Spieler sind die der Namenstabelle der Datenbank (siehe
[Spielernamen](#spielernamen)): alle Schreibweisen eines Spielers zusammen. Die Partien, die doppelt aus zwei Quellen
gekommen sind (dieselben Spieler mit denselben Farben, Runden, die dieselbe sein können), werden einmal gezählt, und die
Runde jeder Partie wird aus ihrem Tag Round gelesen (*9.2*: Runde 9, Brett 2).

- Die Kreuztabelle eines Rundenturniers hat eine Zelle für jeden Gegner: 1, ½ oder 0 (ein Ergebnis pro Zyklus bei
  einem doppelrundigen Turnier), + und − für kampflos; dann die Punkte, die Feinwertungen, die Siege, die Performance
  und die Wertungsänderung.
- Die eines Turniers nach Schweizer System hat die Startnummern, nach Wertung, dann eine Zelle für jede Runde: *4s½*
  ist ein Remis gegen Nummer 4, mit Schwarz; *spielfrei*, der einzige Spieler ohne Paarung in der Runde (die Punkte
  eines Siegs, die Regel der FIDE für ein durch die Paarung zugeteiltes Freilos); *–*, eine Runde ohne Partie. Die
  ersten zehn werden gezeigt, ihre Partien untereinander in der Akzentfarbe; *Alle Spieler* zeigt die anderen.

Ein Klick auf eine Partie öffnet sie auf der Seite Brett, mit den Partien des Turniers als Liste (Strg+← und Strg+→,
*Zurück zur Kreuztabelle*); ein Klick auf einen Namen öffnet das Dossier des Spielers (siehe [Das Dossier eines
Spielers](#das-dossier-eines-spielers)). Die Performance und die Wertungsänderung sagen unter der Maus, wie sie
gezählt wurden. *Drucken…* macht aus der Kreuztabelle ein PDF im Querformat, alle Spieler aufgeführt, und *HTML-Seite*
eine eigene Seite (siehe [Exportieren und drucken](#exportieren-und-drucken)). *Zugqualität*, neben *Kreuztabelle*
(Alt+1 und Alt+2), zeigt stattdessen Genauigkeit, Verlust und Übereinstimmung der Spieler über die Partien des Turniers
(siehe [Die Qualität der Züge](#die-qualität-der-züge)).

Über der Kreuztabelle steht für jeden Fehler in den Daten eine Zeile, mit dem, was ihn behebt:

- **fehlende Partien** (ein Paar eines Rundenturniers, das sich nicht getroffen hat, zwei Spieler eines Turniers nach
  Schweizer System ohne Partie in einer Runde) werden als „?“ gezählt, und die Punkte, Feinwertungen und
  Wertungsänderungen, die sie lesen, zeigen „?“. *In Ihren anderen Datenbanken suchen* findet sie unter anderen
  Schreibweisen, *In dieses Turnier kopieren* fügt eine hinzu, Veranstaltung, Ort und Spieler wie die des Turniers
  geschrieben (Strg+Z nimmt sie wieder heraus); *Ergebnisse von Hand setzen* gibt jeder ihr Ergebnis, wie ein Klick auf
  ein „?“, mit dem Turnier in Ihrem Profil gespeichert, die Datenbank unverändert;
- **ein Spieler unter zwei Namen**: zwei Namen, die einem Spieler gehören können, nie gegeneinander gepaart, ihre
  Runden getrennt; *Zusammenführen* vereint sie in der Namenstabelle (Strg+Z macht es rückgängig);
- **doppelt gekommene Partien**: *Zusammenführen* behält jede als eine Partie, mit den vollständigsten Feldern aus jeder
  Quelle, wie es die Duplikate der Wartung tun (Strg+Z macht es rückgängig); die, deren Züge oder Ergebnisse
  abweichen, werden stattdessen in der Liste gezeigt;
- **ein kampfloses Ergebnis**: ein entschiedenes Ergebnis ohne Züge (ein PGN hat kein Wort dafür) zählt in den Punkten,
  nicht in der Performance und nicht in der Wertungsänderung;
- **ein unsicheres System**: Ein Klick wählt es.

Eine verfolgte Übertragung hat ebenfalls ihre Kreuztabelle: *Kreuztabelle*, neben der Tabelle in der Spalte der
Mosaikansicht, zeigt sie anstelle der Bretter (*Mosaik* oder Esc holt sie zurück). Sie besteht aus den Runden, die
RookStudio verfolgt, und denen, die es in der Datenbank *Übertragungen* aufbewahrt hat: ● eine laufende Partie (ein
Klick verfolgt sie auf der Seite Brett), · eine kommende Partie, die Punkte, die gespielten Partien und die bisherige
Wertungsänderung. Die eigene Tabelle von Lichess bleibt daneben, und dafür wird Lichess nichts weiter gefragt; eine
Mannschaftsübertragung behält die Mannschaftstabelle von Lichess, neben den Tabs eines Mannschaftsturniers oder eines
K.-o.-Turniers, wenn ihre Partien eines ergeben.

### Mannschaftsturniere
<!-- en: team-events 040f9010 -->

Ein Turnier, dessen Partien die Mannschaften ihrer Spieler angeben (`WhiteTeam` und `BlackTeam`) und Matches bilden,
zwei Mannschaften, die sich in einer Runde an zwei oder mehr Brettern treffen, jede in dieser Runde gegen keine andere
Mannschaft, ist ein **Mannschaftsturnier**: Die Liste der Turniere sagt *Mannschaftsturnier*, und ein Klick darauf oder
Enter öffnet seine Kreuztabelle anstelle der Liste, Esc kehrt zurück. Ein Open, dessen Partien die Vereine der Spieler
angeben, bildet keine Matches und bleibt ein Schweizer System; ein falsch gelesenes Mannschaftsturnier wird durch einen
Klick auf sein System berichtigt, wie bei den anderen (siehe [Turniere und Kreuztabellen](#turniere-und-kreuztabellen)).
Die Schreibweisen der Mannschaften werden zusammengeführt wie die der Spieler.

Das Brett einer Partie ist ihr Tag `Board`, sonst aus ihrer Runde gelesen (*5.2*: Runde 5, Brett 2), gezählt ab dem
ersten Brett des Matches, wenn die Bretter über die Runde weiterlaufen (*3.5* bis *3.8* für ein zweites Match an vier
Brettern); eine Partie ohne Brett nimmt das erste freie. Ein Match, dessen Ergebnisse nicht alle bekannt sind, ist nur
entschieden, wenn sein Vorsprung größer ist als die fehlenden Partien.

Seine Kreuztabelle hat vier Tabs, Alt+1 bis Alt+4, und bei einem Turnier einer Datenbank einen fünften, *Zugqualität*
(Alt+5, siehe [Die Qualität der Züge](#die-qualität-der-züge)):

- **Mannschaften**: die Tabelle, nach Mannschaftspunkten (2 für ein gewonnenes Match, 1 für ein Unentschieden, 0 für
  ein verlorenes; andere Programme nennen sie Matchpunkte), dann Brettpunkten (die Punkte aus den Partien der
  Mannschaft, auch Partiepunkte genannt), dann der Sonneborn-Berger-Wertung der Mannschaften (die Mannschaftspunkte
  jedes Gegners mal die gegen ihn erzielten Brettpunkte, die Regel der Olympiade ohne ihre Streichung); ein
  verbleibender Gleichstand teilt sich die Plätze, und *?* steht für ein noch nicht entschiedenes Match. Die gewählte
  Mannschaft, per Klick oder mit den Pfeiltasten, zeigt ihre Matches Runde für Runde und ihre Spieler mit ihren Partien,
  Punkten und ihrer Performance; ein Klick auf ein Match öffnet es in *Matches*;
- **Matches**: Runde für Runde die Partien jedes Matches Brett für Brett, die erste Mannschaft (Weiß am ersten Brett)
  links, ein Punkt für die Farbe jedes Spielers; Enter oder ein Klick öffnet die Partie auf der Seite Brett, mit den
  Partien des Turniers als Liste;
- **Bretter**: die Spieler jedes Bretts, die beste Performance zuerst (die der FIDE, über ihre Partien gegen gewertete
  Gegner);
- **Spieler**: die Kreuztabelle der Spieler Runde für Runde (*4s½*: gegen Nummer 4, mit Schwarz, remis), mit ihrer
  Mannschaft.

Ein Klick auf den Namen eines Spielers öffnet sein Dossier. Die Partien ohne zwei Mannschaften werden weggelassen und
genannt (*3 Partien ohne Mannschaft, außerhalb der Kreuztabelle gelassen*), *Ansehen* zeigt sie in der Liste; sie
bleiben in der Kreuztabelle der Spieler. *Drucken…* und *HTML-Seite* geben die Tabelle, die Matches Brett für Brett, die
Bretter und die Kreuztabelle der Spieler aus (siehe [Exportieren und drucken](#exportieren-und-drucken)). Eine verfolgte
Übertragung, deren Partien ein Mannschaftsturnier bilden, zeigt dieselben Tabs, die eigene Mannschaftstabelle von
Lichess daneben.

### K.-o.-Turniere
<!-- en: knockouts 71f1f5e7 -->

Ein Turnier, dessen Paare in einer Runde mehrere Partien spielen, ist ein **K.-o.-Turnier**: Die Liste der Turniere sagt
*K.-o.-System*, und seine Kreuztabelle öffnet sich an Ort und Stelle wie die anderen. Ein Match sind die Partien zweier
Spieler in einer Runde. Seine Teile sind seine Bedenkzeiten, eine kürzere ein Stichkampf (*Klassische Partien*,
*Schnellschach-Stichkampf*, *Blitz-Stichkampf*), sonst seine Hauptpartien und die einer Unterrunde (*3.1.3* nach *3.1*),
dann ein Armageddon, erkannt am Wort *armageddon* in seiner Veranstaltung oder seiner Runde oder an den Uhren (die erste
Uhr von Weiß über der von Schwarz, um mindestens 30 Sekunden und um mindestens ein Zehntel der Zeit von Weiß: Die
Partien müssen ihr `[%clk]` angeben).

Wer weiterkommt, in dieser Reihenfolge: der Spieler, der im ersten Teil vorn liegt, der nicht ausgeglichen ist; sonst
Schwarz bei einem Remis im Armageddon; sonst der, der eine spätere Runde spielt (*spielt die nächste Runde*). Ein
Spieler, dessen erstes Match nach der ersten Runde kommt, ist in den Runden davor *spielfrei*, was auch ein Match
abdeckt, dessen Partien nicht in der Datenbank sind (*Keine Partie in dieser Runde: spielfrei, oder ihre Partien sind
nicht in der Datenbank.*); ein Match mit fehlenden Ergebnissen ist *nicht beendet*, ein ausgeglichenes Match ohne
weitere Partien *Gleichstand, nicht entschieden*.

Seine Kreuztabelle hat zwei Tabs, Alt+1 und Alt+2, und bei einem Turnier einer Datenbank einen dritten, *Zugqualität*
(Alt+3, siehe [Die Qualität der Züge](#die-qualität-der-züge)):

- **Turnierbaum**: eine Spalte pro Runde (*Viertelfinale*, *Halbfinale*, *Finale*, wenn sich die Matches mit jeder Runde
  halbieren, sonst *Runde 3*), eine Karte pro Match mit dem Stand jedes Teils, der Spieler, der weiterkommt, in Grün. ↑ ↓
  wählen ein Match in der Runde, ← → gehen zu dem Match, aus dem seine Spieler kommen oder in das sie gehen, und ein
  Klick wählt auch eines. Unter dem Turnierbaum das gewählte Match: wer weiterkommt und wie, jeder Teil mit seinem Stand
  und seinen Partien (*Partie 1*, *Partie 2*…), ein Klick öffnet eine auf der Seite Brett; Enter öffnet seine erste
  Partie;
- **Spieler**: die Kreuztabelle der Spieler Runde für Runde, mit ihren Stichkampfpartien.

Die Partien, deren Runde nichts angibt, werden aus dem Turnierbaum weggelassen und genannt, *Ansehen* zeigt sie.
*Drucken…* und *HTML-Seite* geben seine Runden Match für Match aus. Eine verfolgte Übertragung, deren Partien ein
K.-o.-Turnier bilden, zeigt dieselben Tabs.

### Feinwertungen, Performance und Wertungsänderung
<!-- en: tie-breaks-performance-and-rating-change 18737372 -->

Die Feinwertungen ordnen die punktgleichen Spieler, eine nach der anderen: als Vorgabe die der FIDE, und die Zeile über
der Tabelle sagt, welche. Die aktuellen Feinwertungsregeln der FIDE (C.07, gültig ab 1. März 2026) empfehlen für kein
System welche, also nimmt RookStudio die der eigenen Veranstaltungen der FIDE: für ein Rundenturnier, wie beim
Kandidatenturnier 2026, Sonneborn-Berger, die Siege, den direkten Vergleich; für ein Turnier nach Schweizer System,
wie beim Grand Swiss 2025, die durchschnittliche Wertung der Gegner mit Streichresultat, Buchholz mit Streichresultat,
Buchholz, den direkten Vergleich (ohne die Durchschnittswertung, wenn ein Spieler keine Wertung hat, wie C.07 es
verlangt). Ein Klick auf eine Feinwertung, in dieser Zeile oder auf ihrer Überschrift, setzt sie an die erste Stelle,
verschiebt, ersetzt oder entfernt sie; *+* fügt eine hinzu; *Die der FIDE für …* stellt deren wieder her. Die
Reihenfolge wird für das Turnier gespeichert.

Es sind die der FIDE: direkter Vergleich, Siege (kampflose Siege und spielfreie Runden, die einen Sieg wert sind,
zählen mit), gewonnene Partien, Partien mit Schwarz, Siege mit Schwarz, Fortschrittswertung, Buchholz, Buchholz mit
Streichresultat, mittlere Buchholz, Sonneborn-Berger, Koya, die durchschnittliche Wertung der Gegner (auch mit
Streichresultat) und die Performance. Im Schweizer System zählt eine Runde ohne Partie bei Buchholz und
Sonneborn-Berger so, wie die FIDE es sagt (C.07, Artikel 16): wie gegen einen Gegner mit der eigenen Punktzahl des
Spielers, höchstens ein Remis pro Runde (bei einem kampflosen Ergebnis höchstens die Punktzahl des angesetzten
Gegners), und die Runden eines Spielers nach seinem Rückzug zählen für seine Gegner als Remis.

Die **Performance** ist die der FIDE: die durchschnittliche Wertung der gewerteten Gegner, gegen die am Brett gespielt
wurde, plus die Differenz, die die Tabelle der FIDE der Punktzahl in diesen Partien zuordnet (auf die Hundertstel
gerundet). Die **Wertungsänderung** ist die Formel der FIDE: Für jede am Brett gegen einen gewerteten Gegner gespielte
Partie die Punktzahl weniger der erwarteten Punktzahl aus der Tabelle der FIDE (eine Differenz von höchstens 400
gezählt, unter 2650), mal K. K ist der eigene des Spielers aus der FIDE-Elo-Liste, wenn er ihr in der Namenstabelle
zugeordnet ist und die Liste aus dem Jahr des Turniers oder dem folgenden stammt (siehe [Die
FIDE-Elo-Liste](#die-fide-elo-liste)); sonst geben ihn die Regeln der FIDE: 40 bis zum Ende des Jahres seines 18.
Geburtstags, solange er unter 2300 ist, 10 ab 2400, sonst 20, kleiner, wenn über alle seine Partien 700 überschritten
würden. Ein Schnellschach- oder Blitzturnier folgt den Schnellschach- und Blitzregeln der FIDE. Ein kampfloses Ergebnis
zählt nur bei den Punkten.

### Suchen
<!-- en: searching 1c0d083e -->

*Suche* (Strg+F) öffnet den Suchbereich neben der Liste, in sieben Tabs (Strg+Bild↓ und Strg+Bild↑ gehen von einem zum
nächsten); die Liste folgt jedem Kriterium, während es eingetippt wird:

- **Kopfdaten**: ein Spieler und seine Farbe, der Gegner, die Veranstaltung, die Jahre, die ECO-Codes, die Elo beider
  Spieler mindestens, das Ergebnis, die Variante (Standardschach, Chess960 oder eine der Varianten von Lichess, siehe
  [Schachvarianten](#schachvarianten)); die Wörter der Kommentare (*jedes Wort* oder *eines davon*, *Ganze Wörter* oder
  nicht, Akzente und Großbuchstaben beiseite), Partien *Mit* Kommentaren, Varianten oder einem in der Liste gewählten
  Symbol, der Kommentator und die Runde, die Züge mindestens und höchstens, der *Elo-Schnitt* der beiden Spieler
  mindestens, *Überraschungen* (der niedriger bewertete Spieler gewann mit mindestens so vielen Punkten Unterschied,
  anfangs 200) und das Material *Am Ende* (ein Turm-, Damen-, Leichtfiguren- oder Bauernendspiel, ungleichfarbige
  Läufer); das *Thema* der Partien, vom Programm gefunden oder eines von Ihnen, mit dem Abschneiden der Seite, die es
  hatte (siehe [Themen der Partien](#themen-der-partien)); *Nur beschädigte Partien*;
- **Stellung**: die Stellung der Seite Brett oder eine aufgebaute (*Figuren aufstellen…*): Die Partien werden im
  Hintergrund gefunden, die, die sie nicht erreichen können (ihre Bauern, ihr Material), ausgelassen, ohne nachgespielt
  zu werden; *Zwischen Zug* und *Auch in den Varianten* (die in kommentierten Partien notierten; eine dort gefundene
  Partie öffnet sich dort, wo ihre Variante abzweigt), wie bei den Steinen eines Musters;
- **Material**: eine Voreinstellung (Turmendspiele, ohne Damen, das Läuferpaar gegen Läufer und Springer, eine Dame
  gegen zwei Türme) oder die Steine jeder Seite gezählt (`2` oder `0-2`), für mindestens so viele Halbzüge;
- **Muster**: mit der Maus aufs Brett gestellte Steine (ein Klick setzt den gewählten Stein, ein weiterer Klick
  entfernt ihn; Umschalt und ein Klick: ein leeres Feld; die übrigen Felder: beliebig), *Weiß hat nur diese Bauern*, drei
  Beispiele und Bedingungen darüber hinaus: was was attackiert, deckt oder fesselt, eine Zeile mit Zügen (siehe
  [Muster](#muster));
- **Manöver**: die Route eines Steins, etwa ein Springer, der b1, d2, f1, g3 durchläuft (siehe [Manöver](#manöver));
- **Struktur**: die Bauern der Seite Brett, genau oder mit einem oder zwei Bauern Abstand (siehe
  [Bauernstrukturen](#bauernstrukturen));
- **Charakter**: die Bauern und die Läufer einer Stellung, zu einem Moment der Partie (siehe [Der Charakter der Bauern
  und Läufer](#der-charakter-der-bauern-und-läufer)).

Jede Suche liefert ihre Partien und ihre Zeit; *Zum Filter hinzufügen* und *Aus dem Filter nehmen* kombinieren sie,
*In der Liste zeigen* (Enter) zeigt das Ergebnis, *Alles leeren* fängt neu an. Die gesetzten Suchen addieren sich: ein
Muster, ein Material und Kopfdaten. Eine Suche, die die Partien nachspielt (ein Muster, eine Route, eine Struktur),
läuft im Hintergrund mit ihrem Fortschritt und *Abbrechen*; die ersten gefundenen Partien sind schon in der Liste, eine
abgebrochene Suche behält sie, und *Fortsetzen (nur der Rest)* durchsucht die Partien, die sie noch nicht erreicht
hatte. Während in die Datenbank importiert wird, umfasst eine Suche die schon übernommenen Partien und wird am Ende
von selbst wiederholt.

Die Liste zeigt dann jede Partie bei der gefundenen Stellung, in einer Spalte *Gefunden bei* (der Zug, der dorthin
führte): Enter oder ein Doppelklick öffnet die Partie bei diesem Zug, ebenso die nächste oder vorige Partie der Liste
von der Seite Brett aus.

*Diese Suche speichern…* benennt sie nach ihren Kriterien (ein Muster nach dem Namen seiner Voreinstellung). Gespeichert
werden ihre Kriterien, nicht ihre Partien, für jede Datenbank (ihre neuen Partien werden beim nächsten Mal gefunden);
die gespeicherten Suchen erscheinen oben im Bereich, wo ein Klick ihre Kriterien setzt und die rechte Maustaste eine
umbenennt oder löscht, und in Strg+K (*Suche: …* oder *Muster: …* für ein Muster allein).

### Muster
<!-- en: patterns 5821a112 -->

Der Tab **Muster** sagt, was in einer Stellung zutrifft: zuerst die Steine auf dem kleinen Brett, dann Bedingungen,
eine pro Zeile, alle zugleich wahr. Ein Klick auf ein Wort einer Zeile ändert es: die Steine (ein weißer Springer, die
schwarze Dame oder ein schwarzer Turm, ein beliebiger schwarzer Stein, auf Feldern oder beliebig), das Verb (*steht
auf*, *attackiert*, *deckt*, *fesselt … an …*, *steht en prise*, *ist ein Freibauer* und ihr Gegenteil), die Seite am
Zug, Schach, Matt. *+ Eine Bedingung* fügt eine hinzu, × entfernt sie. *Derselbe Stein wie in Zeile 1* im Menü der
Steine lässt zwei Zeilen von einem Stein sprechen: Ein Springer, der den König attackiert, und derselbe Springer, der
die Dame oder einen Turm attackiert, ist eine Gabel.

Die Voreinstellungen setzen ein ganzes Muster: *Springergabel*, *Fesselung an den König*, *Grundreihenmatt*,
*Doppelangriff der Dame*, *Opfer auf h7*, *Gedeckter Freibauer*; sie sind auch in Strg+K (*Muster: Springergabel*), für
die gewählte Datenbank.

*dann… (eine Zeile)* fügt nach der ersten eine Folge von Stellungen hinzu: jeder Schritt ein Zug („der weiße Läufer
schlägt auf h7 mit Schach“) oder eine Stellung, im nächsten Halbzug oder innerhalb so vieler Halbzüge (*jeder Schritt im
nächsten Halbzug*, *innerhalb von 3 Halbzügen*). Ein Zug lässt sich auch auf dem kleinen Brett spielen (*+ Ein
Schritt*, *ein auf dem kleinen Brett gespielter Zug*: ein Klick auf den Stein, dann auf sein Feld). In jeder Partie ist
die gefundene Stellung die erste des Musters.

Was nie gefunden werden kann, wird vor der Suche gesagt, und nichts wird gestartet: ein Springer auf c7 und c7 leer,
Weiß und Schwarz am Zug, ein Bauer auf seiner ersten Reihe; ein Klick entfernt eine der beiden Bedingungen. Eine Suche,
die mehr als die Hälfte der Partien findet, sagt es (*Sehr breit*): *Bedingung hinzufügen* oder *So lassen*.

### Die Sprache der Muster
<!-- en: the-pattern-language af783ff9 -->

Dasselbe Muster ist ein Text unter dem Baukasten (*Text* oder Alt+T): Ändert sich das eine, ändert sich das andere,
und eine gespeicherte Suche behält ihren Text, der sich kopieren und weitergeben lässt. Seine Wörter sind die von CQL,
der Sprache der Schachabfragen:

```
; Knight fork                       a comment (// also)
piece $n in N                       $n: one white knight, the same in every line
$n attacks k                        one condition a line, all true in the same position
$n attacks [qr]
btm

Bd3 Nf3 Qd1 Pe5 kg8 ph7 _f6         men on squares, side by side
line --> move from B to h7 capture check
     --> move from k to h7 capture
     --> .{0,2} --> move from N to g5 check
```

- Steine in FEN-Buchstaben: K Q R B N P für Weiß, k q r b n p für Schwarz, A und a für einen beliebigen weißen oder
  schwarzen Stein, `_` für ein leeres Feld, `[qr]` für einen von mehreren; Felder nach dem Buchstaben (`Nf3`,
  `R[a1,h1]`, `p[a-h7]`) oder allein, wo ein Wort Felder verlangt (`move to [g5,h5]`).
- `attacks`, `defends`, `pin from … through … to …`, `en prise`, `passed`, `check`, `mate`, `stalemate`, `wtm` und
  `btm` (die Seite am Zug), `not`, `or`, `only P` (Weiß hat keine anderen Bauern als die auf ihren Feldern genannten).
- `line -->`, dann nach jedem Pfeil ein Schritt, im nächsten Halbzug: `move from … to … capture … promote …` und was
  nach dem Zug zutrifft, oder eine Stellung; `.{0,2}` vor einem Schritt lässt zuerst zwei beliebige Halbzüge kommen.
- Zwei Namen (`$n`, `$q`) sind immer zwei Steine; ein Name folgt seinem Stein durch die Züge einer Zeile.

Eine Zeile, die sich nicht lesen lässt, wird genannt, mit dem Wort, dem sie ähnelt (*Zeile 2: „atacks“ ist kein
bekanntes Wort — „attacks“?*); vom Rest von CQL wird gesagt, dass er nicht gelesen wird. Der Baukasten behält die
letzte lesbare Fassung, und nichts wird gesucht, bis sich der Text wieder lesen lässt.

### Manöver
<!-- en: manoeuvres 9ac8f6fb -->

Der Tab **Manöver** sucht die Route eines Steins: ein Klick auf einen Stein des kleinen Bretts (die Stellung der Seite
Brett), dann ein Klick auf jedes Feld, auf das er zieht (b1, d2, f1, g3); die Rücktaste nimmt das letzte Feld weg.
*Andere Züge dazwischen* lässt die Seite währenddessen andere Züge spielen; *Durchgehend derselbe Stein* verlangt einen
einzigen Stein, sonst nacheinander einen beliebigen Stein seiner Art auf jedem Feld; *In höchstens 15 Zügen* zählt die
Züge der Seite vom ersten Feld der Route bis zum letzten. *Von: eine beliebige Stellung* oder *Von: die Stellung der
Seite Brett*: die Route, sobald eine Partie diese Stellung erreicht.

Die Ergebnisse sagen, wohin derselbe Stein danach zog (auf f5 in 31 % der Partien), und die benachbarten Routen, die
sich nach seinem ersten Zug von ihr trennen (b1–d2–b3); ein Klick setzt eine. Der graue Pfeil auf dem Brett ist die
meistgespielte Fortsetzung, keine Bedingung. Von der Seite Brett aus nimmt Strg+K *Dieses Manöver* den Stein unter der
Maus und seine Züge in der Partie.

### Bauernstrukturen
<!-- en: pawn-structures 5c6eb547 -->

Der Tab **Struktur** sucht nur die Bauern der Seite Brett, die Figuren beiseitegelassen: *Genau*, *Ein Bauer Abstand*
oder *Zwei Bauern Abstand* (ein Bauer mehr, weniger oder auf einem anderen Feld, auf einer der beiden Seiten, ist ein
Bauer), *Beide Seiten* oder nur *Die Bauern von Weiß* oder *Die Bauern von Schwarz*, *Auch mit vertauschten Farben*,
mindestens so viele Halbzüge gehalten. *Die Bauern der Seite Brett erneut übernehmen* übernimmt sie neu; *Bauern
aufstellen…* ändert sie Feld für Feld. Der Name erscheint, wenn die Fakten des Assistenten sie kennen (Karlsbader
Struktur, Maróczy-Aufbau, Igel, Stonewall, die Bauernketten, Benoni, isolierter Damenbauer).

Die Ergebnisse geben die genau gehaltenen Partien und die nahen an, die Eröffnungen, die sie am häufigsten erreichen,
und die Varianten mit einem Bauern Abstand, mit ihren Partien und dem Ergebnis von Weiß („der weiße b-Bauer auf b4“,
„ohne den schwarzen a-Bauern“); ein Klick setzt eine. Von der Seite Brett aus sucht Strg+K *Partien mit dieser Struktur*
sofort nach ihren Bauern.

### Der Charakter der Bauern und Läufer
<!-- en: the-character-of-the-pawns-and-bishops c087d202 -->

Der Tab **Charakter** sucht eine Art von Stellung statt einer Stellung: die Bauern *Auf einem Flügel*, *Auf beiden
Flügeln* oder *Symmetrisch*; das Zentrum *Blockiert* (ein d- oder e-Bauer, dem ein Bauer direkt gegenübersteht),
*Offen* (kein d- oder e-Bauer) oder *Unter Spannung* (Bauern, die einander schlagen können); für Weiß oder Schwarz
*Doppelbauern*, *isolierte Bauern* oder *Freibauern*, ein *isolierter d-Bauer*, eine Mehrheit am Damen- oder am
Königsflügel; die Läufer *Ungleichfarbig*, *Das Läuferpaar gegen Springer*, *Ein guter Läufer* oder *Ein schlechter
Läufer* (schlecht, wenn mehr als die Hälfte der eigenen Bauern auf seiner Farbe steht, einer davon blockiert; gut bei
höchstens einem Drittel); und *Wann*: *Irgendwann*, *Bei Zug…*, *Am Ende* oder für so viele *Züge in Folge*. Er läuft
im Hintergrund wie die anderen Tabs und lässt sich mit ihnen kombinieren („der isolierte d-Bauer von Schwarz,
ungleichfarbige Läufer am Ende“); jede gefundene Partie öffnet sich bei der ersten Stellung, die diesen Charakter hat.

### Partien wie die auf dem Brett
<!-- en: games-like-the-one-on-the-board c653e22d -->

Alt+L auf dem Brett fürs Studium (oder Strg+K *Partien wie diese*) zeigt anstelle seiner Tabs die Partien Ihrer
Datenbanken, die der auf dem Brett ähneln, nach einer Ähnlichkeit, die mit einem Klick gewählt wird:

- *Dasselbe Endspiel*: dieselben Steine wie in der gezeigten Stellung, die Bauern höchstens ein paar Felder
  voneinander entfernt;
- *Derselbe Angriff*: die Könige auf entgegengesetzten Flügeln und die Bauern derselben Seite, die gegen den anderen
  König vorrücken;
- *Dieselben Spieler, diese Eröffnung*: einer der Spieler der Partie, über ihre Stellung nach zwölf Halbzügen;
- *Dieselbe Struktur nach der Eröffnung*: die Bauern nach fünfzehn Zügen, höchstens einen Bauern Abstand;
- *Eine ähnliche Bewertungskurve*: die Bewertungen der Partie (die einer analysierten Partie) und die der Partien, an
  zehn Punkten verglichen.

Jede Datenbank wird im Hintergrund durchsucht; die gefundenen Partien werden mit dem aufgelistet, was sie gemeinsam
haben: Ein Klick öffnet eine, *Als Liste öffnen* öffnet sie alle als Liste (Strg+← und Strg+→ von einer zur nächsten),
jede bei ihrem Moment. Wenn sich nach einer Ähnlichkeit nicht fragen lässt (kein Angriff auf dem Brett, Spieler
unbekannt, zu wenige Bewertungen), sagt der Bereich, was zu tun ist. Esc holt die Tabs zurück.

Endspiel und Angriff sind die der gezeigten Stellung: Bleibt ein anderer Zug einen Moment auf dem Brett, werden die
Datenbanken für ihn neu durchsucht. Der Bereich sagt, wie viele Partien gefunden wurden, und listet die ersten 200 auf.

### Schnelle Partien ab einer Stellung
<!-- en: fast-games-from-a-position 6fcc936b -->

Strg+K *Die Stellung mit schnellen Partien beurteilen* (oder das Menü einer Engine im Tab Analyse) zeigt anstelle der
Tabs des Bretts Partien, die eine Engine der Bibliothek ab der gezeigten Stellung gegen sich selbst spielt: 20 bis 500
Partien, mit 0,5 s bis 10 s pro Partie plus Inkrement, einige gleichzeitig (je ein Thread, die Hälfte der Kerne, die ein
Turnier übrig lässt). Die ersten 8 Halbzüge werden unter den Zügen ausgelost, die innerhalb von 0,30 vom besten von vier
Linien liegen, damit sich die Partien unterscheiden; danach spielt die Engine ihren Zug nach der Uhr. Die Analyse des
Bretts hält solange an.

Während die Partien eintreffen: der Anteil der Siege, Remisen und Niederlagen, das Ergebnis von Weiß und seine Spanne
bei 95 %, wie oft ein Endspiel erreicht wird und welcher Art, die Länge der Partien, der Zug, bei dem die Siege von Weiß
fallen, und das Ergebnis nach den ersten beiden Zügen. *Stopp* beendet sie: Die beendeten Partien zählen, die laufenden
werden verworfen. *Als Liste öffnen* öffnet sie auf dem Brett, *In einer Datenbank behalten* legt sie in *Testpartien*
ab, *Ergebnis kopieren* kopiert die Zahlen. Esc holt die Tabs zurück.

### Mattaufgaben und Probleme
<!-- en: mates-and-problems d40f5799 -->

Strg+K *Als Problem lösen* zeigt anstelle der Tabs des Bretts die Stellung, gelöst durch eine eigene, erschöpfende Suche
von RookStudio, nicht durch die Analyse-Engine: Eine Engine findet ein Matt, ein Problem verlangt alle. Die Forderung
wird eingetippt (*#2*, *h#3*, *s#4*) oder gewählt: ein **direktes Matt** (#N: Die Seite am Zug setzt in N Zügen matt,
was die andere auch tut), ein **Hilfsmatt** (h#N: Die Seite am Zug beginnt, und beide Seiten wirken zusammen, sodass sie
mit dem N-ten Zug der anderen mattgesetzt wird) oder ein **Selbstmatt** (s#N: Die Seite am Zug zwingt die andere, sie in
N Zügen mattzusetzen).

Ein direktes Matt liefert jeden Schlüsselzug (mehr als einer: Das Problem ist *nebenlösig*), ob er still ist, seine
Drohung, falls der Verteidiger passen dürfte (keine: ein Zugzwang), jede Verteidigung mit den Matts, die sie
beantworten (mehr als eines: ein *Dual*), die Verteidigungen, die wie die Drohung beantwortet werden, zusammengefasst,
und die *Verführungen*, die eine oder zwei Verteidigungen widerlegen (*1.Dxg6+? Kxg6!*). Ein Hilfsmatt liefert seine
Lösungen, gezählt; viele deuten eher auf die Stellung einer Partie als auf ein Problem. Ein Selbstmatt liefert seine
Schlüsselzüge. Die Suche läuft im Hintergrund, mit ihrem Fortschritt und *Abbrechen*. Ein Klick auf den Schlüsselzug
zeigt ihn auf dem Brett; *Die Lösung in die Partie schreiben* fügt den Schlüsselzug und jede Verteidigung mit ihrem Matt
als Varianten hinzu, die Drohung beim Schlüsselzug genannt (Strg+Z nimmt sie zurück); *Kopieren* kopiert die Lösung.

### Opfer und Kombinationen
<!-- en: sacrifices-and-combinations 2045d69b -->

Auf der Seite Datenbanken geht Strg+K *Die Opfer und Kombinationen finden…* die gewählten Partien der Liste durch,
sonst ihren Filter: Die Kandidaten jeder Partie werden an ihren Zügen gefunden (eine Seite, die mindestens zwei
Antworten lang zwei Bauern oder mehr zurückliegt, ohne dass das Material sofort zurückgewonnen wird; Schachs und
Schlagzüge hintereinander, die Material gewinnen oder mattsetzen), dann sieht sich die Analyse-Engine jeden zwei
Sekunden lang an und behält die, die sie bestätigt (ein Opfer, das nicht verliert, eine Kombination, die gewinnt). Die
Suche läuft im Hintergrund mit ihrem Fortschritt und *Abbrechen*, und die Seite bleibt frei. Ein Bereich über der
Liste ordnet das Gefundene danach, wie spektakulär es ist (das gegebene Material, wie lange, wie erzwungen, was die
Engine fand): *Die Opfer*, *Die Kombinationen* oder *Beide*; ein Klick öffnet die Partie bei dem Zug. Das Gefundene
wird für die Datenbank aufbewahrt (im Ordner `striking` des Profils).

Die Liste hat zwei weitere Spalten zum Einblenden (*Spalten…*): *Interesse*, von 0 bis 100 allein aus den Kopfdaten
(eine entschiedene Partie, starke Spieler, eine Überraschung, Kommentare, eine ordentliche Länge), um die Liste danach
zu sortieren, und *Spektakulär*, der spektakulärste gefundene Zug der Partie. Auf der Seite Brett macht Strg+K *Die
Opfer der Partie markieren* einen schnellen Durchgang (eine Sekunde pro Kandidat) und markiert jeden bestätigten Zug
mit einer Plakette *Opfer* in der Notation und mit seinem Symbol, wenn er keines hat (!! für die spektakulärsten);
Strg+Z nimmt die Markierungen zurück.

### Der Baum eines Filters, nach Jahr und Wertung
<!-- en: the-tree-of-a-filter-by-year-and-rating 97ba1ac1 -->

Wenn die Liste der Seite Datenbanken gefiltert oder durchsucht ist, hat der Tab Baum eine Quelle mehr: *Die Liste von
…*, der Baum ihrer Partien durch die Stellung der Seite Brett, im Hintergrund erstellt (sein Fortschritt wird
währenddessen angezeigt) und neu, wenn sich die Liste oder die Stellung ändert. Über der Tabelle wählt die
durchschnittliche Wertung der Spieler einen Bereich (*Alle Wertungen*, *Unter 2200*, *2200 bis 2400*, *2400 bis 2600*,
*2600 und mehr*); die Spalte *Pro Jahr* hat einen Balken pro Jahr (das letzte Drittel in Blau) und die Tendenz des
Zugs, *steigend*, *rückläufig* oder *gleichbleibend*. Wurde die Hauptvariante überholt, sagt ein Satz, von welchem Zug,
seit wann und was jeder erzielt („8...Le7, die Hauptvariante bis 2015, seither von 8...h5 überholt“). Unter der
Tabelle listet *Die Züge, die hierher führen* die Zugfolgen in die Stellung mit ihren Partien auf; ein Klick zeigt eine
davon als Linie auf dem Brett. Strg+K *Der Baum dieser Liste* öffnet ihn von der Seite Datenbanken aus.

### Turniere und PGN-Dateien
<!-- en: tournaments-and-pgn-files 688ddcc2 -->

Die Turniere des Profils und die auf der Seite Brett geöffnete PGN-Datei erscheinen unter *Ohne Kopie gelesen* nach
Ihren Datenbanken: Deren Partien werden wie die einer Datenbank aufgelistet und durchsucht und beim Anzeigen im
Hintergrund aktualisiert (die Partien, die ein Turnier beendet, eine Datei, die gewachsen ist oder sich geändert hat).
Diese werden weder importiert noch entfernt.

### ChessBase-Datenbanken
<!-- en: chessbase-databases 969d4ed7 -->

Eine ChessBase-Datenbank, auf die Seite Datenbanken gezogen oder mit *Datei importieren…* gewählt, wird in eine
RookStudio-Datenbank kopiert: ihre .cbh oder .2cbh (oder eine beliebige ihrer Dateien) oder ein Archiv davon, .cbv oder
.cbz für eine .cbh, .2cbv oder .2cbz für eine .2cbh. Eine Karte sagt zuerst, was sie enthält, aus ihren Kopfdaten
gelesen, was übernommen und was ausgelassen wird, wohin sie kommt und wie lange es ungefähr dauert; *Importieren*
(Enter) startet die Kopie, *Nicht jetzt* (Esc) lässt sie. Die ChessBase-Dateien werden nur gelesen, nichts wird daneben
geschrieben; ein Archiv wird beim Lesen entpackt. Das Passwort einer .cbz oder einer .2cbz wird auf der Karte eingetippt
(Enter im Feld startet die Kopie) und nicht gespeichert; ein falsches wird dort sofort gemeldet, um es erneut
einzutippen, bevor irgendetwas kopiert wird.

Die Kopie behält die Züge und ihre Varianten, die Kommentare vor und nach den Zügen (ein Text in mehreren Sprachen
behält jede in ihrer eigenen, siehe [Ein Kommentar in mehreren Sprachen](#ein-kommentar-in-mehreren-sprachen)), die
Symbole, die farbigen Felder und Pfeile, die Uhren und die verbrauchte Zeit, die Bewertungen der Engines, die Medaillen
(ein Tag *Medals*), die kritischen Stellungen und die Bedenkzeiten. Trainingsfragen, Bilder, Töne und Videos, Weblinks,
zitierte Partien, Bauernstrukturen und Figurenwege, Variantenfarben und die Texte (Artikel) werden ausgelassen: Der
Bericht am Ende zählt sie nach Art. Bei einem erneuten Import (seither der Datenbank hinzugefügte Partien) kommen nur
die neuen Partien hinzu. Die Namen der Spieler werden so geschrieben, wie die Datenbank sie schreibt, „Nachname,
Vorname“.

### Scid-Datenbanken
<!-- en: scid-databases dabf9889 -->

Eine Scid-Datenbank im Format 4 (.si4, .sn4, .sg4) oder 5 (.si5, .sn5, .sg5), auf die Seite Datenbanken gezogen oder mit
*Datei importieren…* gewählt (eine beliebige ihrer drei Dateien), wird auf dieselbe Weise in eine RookStudio-Datenbank
kopiert: Eine Karte sagt zuerst, wie viele Partien ihr Index enthält, was übernommen und was ausgelassen wird, wohin sie
kommt und wie lange es ungefähr dauert; *Importieren* (Enter) startet die Kopie, *Nicht jetzt* (Esc) lässt sie. Die
Scid-Dateien werden nur gelesen, nichts wird daneben geschrieben.

Eine Datenbank, die in einer .zip oder einer .7z kommt, wird so, wie sie ist, aus dem Archiv gelesen, ohne es vorher zu
entpacken: Ziehen Sie das Archiv selbst auf die Seite. Die Partien werden gezählt, wie sie kommen. Eine .7z wird im
Speicher entpackt, bevor ihre Partien gelesen werden (bis 4 GB); eine größere wird zuerst von Hand entpackt, dann wird
eine beliebige ihrer Dateien auf die Seite gezogen.

Die Kopie behält die Züge und ihre Varianten, die Kommentare vor und nach den Zügen, die Symbole, alle Tags sowie die
Felder und Pfeile, die Scid aus seinen Kommentaren zeichnet; sie werden zu farbigen Feldern und Pfeilen (in der
nächstliegenden Farbe aus Rot, Grün, Gelb und Blau). Uhren und Bewertungen der Engines, die in den Kommentaren stehen,
werden wie in einer PGN-Datei gelesen. Die Flags von Scid werden zu einem Tag *ScidFlags*, ihre Buchstaben so, wie Scid
sie schreibt (W für die Eröffnungen von Weiß, T für Taktik…). Die als gelöscht markierten Partien werden ausgelassen:
Der Bericht am Ende zählt sie. Bei einem erneuten Import kommen nur die neuen Partien hinzu.

### TWIC
<!-- en: twic 56b70a1d -->

*Aus einer Quelle…* holt Partien von einer Website, nur heruntergeladen, wenn Sie es verlangen. **TWIC**, The Week in
Chess, veröffentlicht jeden Montag eine Ausgabe mit den Partien der Woche: Sein Bereich fragt theweekinchess.com nach
seiner Liste der Ausgaben und zeigt die neuesten, mit ihrem Montag, ihren Partien und ob jede schon in der gewählten
Datenbank ist. Haken Sie einige an, wählen Sie die Datenbank (anfangs *Eine neue Datenbank, „TWIC“*), dann
*Herunterladen und hinzufügen*: Das PGN jeder Ausgabe wird heruntergeladen und dann importiert, eine nach der anderen,
während die Datenbank lesbar bleibt; *Abbrechen* hält nach dem schon Hinzugefügten an. Eine Partie, die die Datenbank
schon hat, mit gleichen Tags und Zügen, wird nicht doppelt hinzugefügt. Danach nennt ein Bericht die stärksten Turniere
der hinzugefügten Partien (die mittlere Wertung ihrer Spieler) und die Spieler mit der besten Wertung; ein Name öffnet
seine Partien in der Liste. Die schon aus einer anderen Quelle vorhandenen Partien, etwa aus einer früher verfolgten
Übertragung, werden dort mit *Zusammenführen* genannt.

*Jeden Montag nach einer neuen Ausgabe suchen* ist aus, bis Sie es anhaken. Angehakt fragt RookStudio, solange es offen
ist, nach der Liste der Ausgaben, höchstens viermal am Tag; eine neue Ausgabe erscheint unter der Liste der Datenbanken
in *Verfolgte Quellen* und auf der Karte *Meine Datenbanken* der Startseite, mit *Zu „…“ hinzufügen*: Sie wird nie ohne
Sie hinzugefügt. Was den Computer verlässt: die Anfrage nach der Liste der Ausgaben, dann nach den PGN-Dateien der
gewählten Ausgaben, sonst nichts. TWIC ist für den persönlichen Gebrauch frei; nichts davon wird mit RookStudio
ausgeliefert.

### Lichess-Monate
<!-- en: lichess-months 26060e4f -->

*Aus einer Quelle… › Lichess-Übertragungen* fügt einen Monat der offiziellen Übertragungen von Lichess hinzu
(database.lichess.org, CC BY-SA 4.0): Sein Bereich fragt nach der Dateiseite der Website und listet die neuesten Monate
mit ihrer Größe und ihren Partien auf. Wählen Sie einen und die Datenbank (anfangs *Eine neue Datenbank,
„Lichess-Übertragungen“*), dann *Herunterladen und hinzufügen*: Die Datei des Monats wird heruntergeladen, fortsetzbar,
dann importiert, und ein Bericht nennt seine stärksten Turniere und die Spieler mit der besten Wertung. Eine Partie, die
die Datenbank schon hat, wird nicht doppelt hinzugefügt. Die Partien behalten ihre Quelle, die Seite der Übertragung in
ihrem Tag Site: Was Sie davon teilen, wird unter derselben Lizenz geteilt. Was den Computer verlässt: die Anfrage nach
der Seite, dann nach der Datei des Monats.

*Aus einer Quelle… › Lichess-Partien* liest einen Monat gewerteter Partien von Lichess (CC0, etwa 95 Millionen Partien
und 30 GB komprimiert) beim Herunterladen und behält nur die Partien, die seine Filter passieren: standardmäßig beide
Spieler mit einer Wertung von 2400 und mehr, ohne Bullet (eine Grundzeit plus 40 Inkremente unter drei Minuten). Nur die
behaltenen Partien erreichen die Festplatte, stapelweise zur gewählten Datenbank hinzugefügt, während die Datenbank
lesbar bleibt. *Eine schon heruntergeladene Datei lesen…* liest stattdessen eine `lichess_db_standard_rated_*.pgn.zst`
von der Festplatte. *Abbrechen*, eine Netzunterbrechung oder das geschlossene Programm behält, was hinzugefügt wurde,
und *Fortsetzen* macht dort weiter, wo es aufhörte, mit denselben Filtern; die erneut gelesenen Partien werden nicht
doppelt hinzugefügt.

### Ein Spieler von chess.com
<!-- en: a-chesscom-player d48f28fd -->

*Aus einer Quelle… › chess.com* fügt die Partien eines Spielers über die öffentliche API von chess.com hinzu, ohne
Konto: Tippen Sie seinen Namen ein, und *Nachschlagen* fragt nach den Monaten, in denen er gespielt hat. Haken Sie *Das
bin ich* an, wenn Sie dieser Spieler sind: Seine Partien zählen dann als Ihre (siehe [Ihre Namen](#ihre-namen)). Wählen
Sie die gewünschten Bedenkzeiten, Bullet, Blitz, Schnellschach und Fernschach (Tage pro Zug), und ob auch die Varianten
kommen, die RookStudio lesen kann. *Herunterladen und hinzufügen* fragt nach den Partien jedes Monats, ein Monat nach dem
anderen, und fügt sie nach und nach in die gewählte Datenbank ein (anfangs *Eine neue Datenbank, „chess.com · Name“*):
*Abbrechen* oder ein Netzausfall behält die schon vorhandenen. Der Bericht zählt die hinzugefügten und die ausgelassenen
Partien; Bughouse-Partien werden immer ausgelassen, weil chess.com ihre Züge nicht angibt. Die Genauigkeit, die chess.com
für eine Partie berechnet hat, steht, falls vorhanden, in ihren Tags *WhiteAccuracy* und *BlackAccuracy*; die von
RookStudio wird anders berechnet.

Ist *Folgen* angehakt, erscheint der Spieler unter der Liste der Datenbanken in *Verfolgte Quellen*: Ein Klick auf *Nach
neuen Partien suchen* (oder Strg+K, *Neue chess.com-Partien von …*) fügt die seither gespielten Partien hinzu. Angefragt
werden die noch nicht hinzugefügten Monate und der neueste, den chess.com nicht erneut sendet, wenn sich nichts geändert
hat. Eine schon vorhandene Partie wird nicht doppelt hinzugefügt. Haken Sie später eine Bedenkzeit wieder an, fragt
*Herunterladen und hinzufügen* erneut nach allen Monaten. Was den Computer verlässt: der Name des Spielers und die
Anfragen nach seinen Monaten, an api.chess.com, nur wenn Sie klicken.

### Ihre chess.com-Wertungen
<!-- en: your-chesscom-ratings afb711a1 -->

Sobald Sie Ihren Namen auf chess.com angegeben haben (siehe [Ihre Namen](#ihre-namen)), hat die Startseite eine Karte
chess.com. *Meine Wertungen und Partien anzeigen* fragt chess.com nach Ihren öffentlichen Wertungen und Ihren laufenden
Partien (siehe [Ihre laufenden Partien auf chess.com](#ihre-laufenden-partien-auf-chesscom)), ohne Konto; danach werden
die Wertungen beim Öffnen der Startseite abgefragt, im Abstand von mindestens zehn Minuten, und das Gelesene wird
aufbewahrt: Ist chess.com nicht erreichbar, erscheint es mit seinem Datum.

- **Eine Kachel pro Bedenkzeit**, die Sie gespielt haben: Ihre Wertung, die Zahl Ihrer Partien, ihre Kurve der letzten
  sechs Monate und was sie diese Woche oder diesen Monat gewonnen oder verloren hat. chess.com liefert keine Kurve:
  RookStudio liest sie aus Ihren Partien, von denen jede Ihre Wertung danach enthält, sobald sie in einer Datenbank sind
  (*Meine Partien importieren…*, siehe [Ein Spieler von chess.com](#ein-spieler-von-chesscom)). Ein Klick auf eine
  Kachel zeigt ihre Zahlen.
- **Ihre Zahlen**: Ihre beste Wertung mit ihrem Datum (*Die Partie* öffnet diese Partie auf der Seite Brett, wenn Sie
  sie haben, sonst auf chess.com), Ihre Siege, Remis und Niederlagen und der Tag Ihrer letzten Partie.
- **Neue Partien**: Meldet chess.com eine seit der letzten Suche gespielte Partie, fügt *Hinzufügen* das Neue hinzu, wie
  *Nach neuen Partien suchen* auf der Seite Datenbanken.
- **Mehrere Konten**: Die Karte zeigt eines auf einmal, oben gewählt; die anderen werden nicht abgefragt.

*Eine Partie vorbereiten gegen* in derselben Karte wird unter [Eine Partie vorbereiten](#eine-partie-vorbereiten)
erklärt.

### Ihre laufenden Partien auf chess.com
<!-- en: your-games-in-progress-on-chesscom 1c668cf9 -->

Die Karte chess.com der Startseite beginnt mit Ihren dort laufenden Fernpartien (den „Daily“-Partien von chess.com),
zuerst denen, in denen Sie am Zug sind, nach der verbleibenden Zeit; die ersten fünf, dann *Alle*. Eine Partie, deren
Spieler im Urlaub ist, hat keine Zeitgrenze und sagt es, ebenso ein Ihnen angebotenes Remis. Die Partien aller Ihrer
Konten werden aufgelistet, gleich welches davon die Karte mit seinen Wertungen zeigt.

- *Aufs Brett* öffnet die Partie in ihrer Stellung, mit ihren Zügen; ebenso Strg+K, *Laufende Partie auf chess.com gegen
  …*. Sie können die Figuren ziehen, Notizen schreiben und Varianten ausprobieren: Nichts davon geht an chess.com.
- *chess.com* öffnet ihre Seite im Browser: Dort wird der Zug gespielt, die öffentliche API von chess.com nimmt keinen
  an. Wenn Sie zurückkommen, wird die Liste neu gelesen.

Solange eine Partie läuft, hält sich RookStudio an die Fair-Play-Regeln von chess.com: Die Engine, die Cloud, die
Tablebases und der Assistent sehen sich keine ihrer Stellungen an, weder vor der erreichten noch danach, und das Dossier
Ihres Gegners ist gesperrt. Der Baum Ihrer Datenbanken, deren Referenzpartien und Ihre Bücher bleiben offen: chess.com
erlaubt in Fernpartien einen Eröffnungs-Explorer und Bücher. Bei jeder anderen Partie funktioniert alles. Die Sperre
gilt auch für Partien in Schachvarianten.

Die Partien werden beim Öffnen der Startseite und alle zehn Minuten abgefragt, solange eine läuft: eine Anfrage pro
Konto, nur mit Ihrem Namen. Die letzte Liste wird aufbewahrt, und die Sperre mit ihr, wenn chess.com nicht erreichbar
ist oder noch nicht gefragt wurde. Eine beendete Partie verlässt die Liste; die Karte meldet dann neue Partien zum
Hinzufügen, deren Ablage bei chess.com etwas dauern kann. Ihre Live-Partien meldet chess.com nicht: RookStudio kann
seine Hilfen währenddessen nicht sperren, das liegt bei Ihnen.

### Lumbra's Gigabase
<!-- en: lumbras-gigabase 19d9d71f -->

*Aus einer Quelle… › Lumbra's Gigabase* erklärt, wie man sie holt: Die Website verlangt, dass Sie ihre Lizenz
akzeptieren (CC BY-NC 4.0) und zeigen, dass Sie kein Roboter sind; das tut RookStudio nicht für Sie. *Website öffnen*
öffnet sie in Ihrem Browser; sobald die Datei heruntergeladen ist, importiert *Die heruntergeladene Datei importieren…*
sie, wie sie ist. Ein .7z-Archiv (LZMA oder LZMA2) wird beim Entpacken gelesen: seine PGN-Dateien eine nach der anderen,
seine anderen Dateien übergangen, nichts außer den Partien wird auf die Festplatte geschrieben. Jedes .7z mit
PGN-Dateien lässt sich genauso importieren oder auf die Seite ziehen.

### Wartung
<!-- en: maintenance 25e01f30 -->

Das ⋯ einer Datenbank, neben ihren Knöpfen auf der Seite Datenbanken, oder ein Rechtsklick auf sie in der Liste öffnet
anstelle der Seite ihre Wartung, in vier Teilen: *Doppelte Partien*, *Spielernamen*, *Was die Partien sagen*, *Prüfen
und komprimieren*; Esc kehrt zurück. Strg+K hat *Doppelte Partien*, *Spielernamen*, *FIDE-Elo-Liste*, *FIDE-Liste* (die
durchblätterte Liste), *ECO und Eröffnung ergänzen…*, *Datenbank prüfen* und *Datenbank komprimieren*. Jede lange
Aufgabe läuft im Hintergrund mit niedriger Priorität, mit ihrem Fortschritt und *Abbrechen*, während die Datenbank die
ganze Zeit lesbar bleibt: Ein Turnier daneben verliert keine Zeit. Strg+Z macht die letzte Zusammenführung, die zuletzt
zusammengeführten Spieler oder die beiseitegelegten beschädigten Partien rückgängig. Eine Datenbank, in die ein anderes
Programm schreibt, ist schreibgeschützt geöffnet: Die Wartung wartet, bis das Programm sie freigibt. Die Startseite
spricht von der Wartung nur, wenn sie etwas findet: Duplikate nach einem Import, beschädigte Partien, die eine Prüfung
oder das Öffnen einer Datenbank gefunden hat.

### Doppelte Partien
<!-- en: duplicate-games f3c8990b -->

Dieselbe Partie kann doppelt aus zwei Quellen kommen, ihre Kopfdaten anders geschrieben: eine auf Lichess verfolgte
Runde, dann die Montagsausgabe von TWIC. Der Import lässt eine Partie aus, die die Datenbank genau so hat (dieselben
Tags und Züge), diese aber nicht. *Doppelte Partien* findet sie: dieselben Spieler (in der Namenstabelle gelesen, sonst
ihre Nachnamen und ersten Initialen), dasselbe Jahr, Runden und Daten, die sich nicht widersprechen, und dieselben Züge
oder die Züge der einen als Anfang der anderen, unvollendet (eine abgebrochene Übertragung). Eine Partie braucht
mindestens zehn Züge, um erkannt zu werden (zwanzig, wenn ihr Tag unbekannt ist); zwei Partien mit einer eigenen
Adresse (der von Lichess) sind zwei Partien.

Sie zählt sie nach Art: dieselben Züge mit anderen Kopfdaten; eine kürzer, eine abgebrochene Übertragung; abweichende
Ergebnisse, Ihnen überlassen. *Alle zusammenführen* (Enter) führt die ersten beiden Arten zusammen: Jede Gruppe wird
eine Partie mit dem vollständigsten Inhalt jedes Felds (ein ausgeschriebener Name vor einer Initiale, die längere
Veranstaltung, die aussagekräftigere Runde, „9.2“ vor „9“, ein genaueres Datum, die Wertungen, der ECO-Code, die
FIDE-IDs, die längeren Züge mit ihren Kommentaren, die Uhren und Bewertungen, ein Ergebnis vor keinem), die anderen
Partien als gelöscht markiert. Ein Klick auf eine Gruppe vergleicht sie Feld für Feld, jede Quelle in einer Spalte und
die zusammengeführte Partie daneben: Ein Klick auf eine Zelle nimmt dieses Feld aus dieser Quelle; dann *Zusammenführen*
(Enter), *Beide behalten* (zwei Partien, nie wieder angeboten) oder *Nächste Gruppe* (↓). Die zusammengeführte Partie
behält die Nummer der ältesten; ihr Tag *MergedFrom* sagt, woher jedes Feld kam, und eine zurückgelassene Adresse einer
Übertragung bleibt als ihr *GameURL*. Strg+Z holt die anderen Partien zurück. *In der Liste zeigen* zeigt die Duplikate
in der Partieliste, wo *Alle zeigen* wieder alle Partien zeigt.

Am Ende eines Imports werden die schon aus einer anderen Quelle vorhandenen Partien in seinem Bericht genannt, mit
*Zusammenführen*: Diese werden nie ohne Ihren Klick zusammengeführt. Die Berichte der Quellen (*Aus einer Quelle…*)
nennen sie ebenfalls.

### Spielernamen
<!-- en: players-names 6b9a8fcb -->

Ein Spieler wird oft auf mehrere Arten geschrieben: „Lindqvist, Erik“, „Lindqvist,E“, „Erik Lindqvist“. *Spielernamen*
führt die Schreibweisen eines Spielers in der Namenstabelle der Datenbank zusammen. Die Partien werden nicht geändert,
aber die Partieliste zeigt den Namen des Spielers, und ihr Schnellfilter, ihre Suche und ihre Sortierungen, die
Referenzpartien des Eröffnungsbaums, die Berichte der Quellen und die Dossiers der Spieler lesen ihn. Drei Zahlen
sagen, was sich tun lässt:

- sofort zusammengeführt: Die Partien geben die FIDE-ID des Spielers an (die Übertragungen von Lichess tun es), oder
  die FIDE-Elo-Liste hat einen einzigen Spieler dieses Namens, oder dieses Namens, wie ein anderes Alphabet ihn schreibt
  („Kowalenko“ für „Kovalenko“), mit Wertungen nahe an denen der Partien; *Die … zusammenführen* (Enter) tut es;
- zu bestätigen: Mehrere Spieler der Liste haben diesen Namen. Der, dessen Wertung der der Partien am nächsten ist, wird
  zuerst vorgeschlagen; ↑ ↓ wählen unter ihnen oder *Keiner von ihnen*, und Enter behält die Wahl und geht zum nächsten;
- unverändert belassen: ein Spieler, der nicht auf der Liste steht, ein Name aus einem Wort (der eines Kontos) oder
  keine Liste übernommen; zwei Schreibweisen desselben Nach- und Vornamens werden von Hand zusammengeführt, mit einem
  Rechtsklick und *Zusammenführen*.

Ein der Liste zugeordneter Spieler behält seine FIDE-ID, Föderation, seinen Titel, sein Geburtsjahr und seine
Wertungen in der Tabelle, auch wenn die Liste entfernt wird. Strg+Z macht es rückgängig. Die Tabelle gehört zur
Datenbank: Sie geht mit ihrem Ordner. Die Partien eines späteren Imports schließen sich von selbst ihren Spielern an,
wenn sie die FIDE-ID eines Spielers angeben oder seinen Namen ausgeschrieben haben; eine andere Schreibweise wartet auf
diese Seite.

### Was die Partien sagen
<!-- en: what-the-games-say d2b9ed3e -->

*Was die Partien sagen* liest jede Partie im Hintergrund und gruppiert, was nicht zusammenpasst. Ein Ergebnis, dem die
Schlussstellung widerspricht: ein Matt oder ein Patt auf dem Brett mit einem anderen Ergebnis (eine sichere Korrektur,
angehakt), oder eine Seite mit fünf oder mehr Bauern Materialvorsprung und das Ergebnis gegen sie (ein Verlust auf Zeit
oder ein Tippfehler: vermutet). Ein Datum, das der Monat nicht hat (der 31. April). Ein Spieler zweimal in einer Runde
einer Veranstaltung (genannt, ohne Korrektur). Eine Wertung, die mehr als 300 Punkte vom Median der Partien des Spielers
im selben Monat abweicht (mindestens vier). Eine vermutete Korrektur wird nie von selbst angehakt; die Nummer jeder
Zeile öffnet die Partie allein. *Die … angehakten Korrekturen anwenden* schreibt sie im Hintergrund, und Strg+Z macht
sie rückgängig; *Bericht kopieren* legt die Befunde in die Zwischenablage.

### ECO und Eröffnung ergänzt
<!-- en: the-eco-and-the-opening-filled-in 0cf6583d -->

*Was die Partien sagen* hat eine eigene Karte, *ECO und Eröffnungsname ergänzt*. *ECO und Eröffnung ergänzen…* (auch in
Strg+K) findet im Hintergrund die Partien ohne ECO-Code oder Eröffnungsnamen und benennt jede nach ihren Stellungen mit
der Eröffnungstabelle von Lichess (CC0): die letzte benannte Stellung unter ihren ersten 40 Halbzügen, gleich, über
welche Zugfolge sie erreicht wurde. Vor ihrer Vorschau wird nichts geschrieben: die Partien ohne sie, die gefundenen,
einige davon so, wie sie sich lesen werden (*Partie 12: B90 · Sicilian Defense: Najdorf Variation*), und die
beiseitegelassenen, mit weniger als vier Zügen, aus einer aufgebauten Stellung oder ohne benannte Stellung. *In die
Kopfdaten schreiben · Enter* schreibt nur, was jeder Partie fehlt (eine Partie, die ihren ECO-Code hat, bekommt nur ihren
Namen), im Hintergrund mit seinem Fortschritt und *Abbrechen*; vorher wird eine Version der Datenbank aufbewahrt (siehe
[Sicherungen und Versionen](#sicherungen-und-versionen)), und Strg+Z macht alles auf einmal rückgängig. *Abbrechen ·
Esc* verlässt die Vorschau, ohne etwas zu schreiben.

### Die FIDE-Elo-Liste
<!-- en: fides-rating-list deda0ea2 -->

Die FIDE veröffentlicht jeden Monat ihre Elo-Liste, etwa zwei Millionen Spieler: ihre FIDE-IDs, Namen, Föderationen,
Titel, Wertungen und Geburtsjahre. RookStudio liefert sie nicht mit, da die FIDE ihr keine Lizenz gibt. *Herunterladen*
im Teil *Spielernamen* fragt ratings.fide.com nach ihrer kombinierten Liste (ein Zip von etwa 43 MB) und liest sie in
Ihr Profil ein (etwa 90 MB), wo sie bleibt, nie irgendwohin gesendet; *Eine schon heruntergeladene Datei…* liest eine,
die Sie haben. Ein unterbrochener Download geht dort weiter, wo er aufhörte (*Fortsetzen*). Jeden Monat danach sagt die
Startseite, dass eine neue Liste erschienen ist, mit *Übernehmen*: Sie wird nie ohne Ihren Klick übernommen. *Nach einer
neueren Liste suchen* fragt erneut; *Entfernen* nimmt die Liste aus Ihrem Profil, die zusammengeführten Spieler bleiben,
wie sie sind. Eine Liste, deren Spalten sich geändert haben, wird abgelehnt, und die vorige bleibt in Gebrauch, mit
*Melden*. Wenn eine neue Liste die aufbewahrte ersetzt, wird die ersetzte in Kurzform aufbewahrt (etwa 5 MB), für die
Veränderungen eines Monats, und die Wertungsverläufe der FIDE-Karten übernehmen den Monat der neuen Liste (siehe [Die
FIDE-Liste durchblättern](#die-fide-liste-durchblättern) und [Foto und FIDE-Verlauf eines
Spielers](#foto-und-fide-verlauf-eines-spielers)). *Durchblättern* zeigt ihre Spieler eingestuft. Was den Computer
verlässt: die Anfrage nach der Datei, wenn Sie sie herunterladen.

### Die FIDE-Liste durchblättern
<!-- en: fides-list-browsed 811931a9 -->

*Durchblättern*, neben der FIDE-Elo-Liste im Teil *Spielernamen* der Wartung (oder Strg+K *FIDE-Liste*), zeigt die Liste
anstelle der Seite, Esc kehrt zurück (siehe [Die FIDE-Elo-Liste](#die-fide-elo-liste)): *FIDE-Elo-Liste vom November
2026*, ihre aktiven Spieler mit Wertung in der gewählten Bedenkzeit, die höchsten zuerst. Die Chips wählen, wer:

- Ihre Föderation oder *Alle Föderationen*: Ihre ist die mit ▾ gewählte (in Ihrem Profil gespeichert), sonst die Ihrer
  Namen (*Einstellungen › Ihre Namen*), wenn die Liste einen Spieler dieses Namens hat; wenn keine von beiden bekannt
  ist, lautet der Chip *Ihre Föderation…* und öffnet die Liste der Föderationen;
- *Frauen*;
- *Junioren (20 und jünger)*, *Senioren (50 und älter)*, *Senioren (65 und älter)*, nach der Regel der FIDE zum
  Geburtsjahr: das Jahr der Liste minus das Geburtsjahr;
- *Die größten Zuwächse*: die Veränderung seit dem Vormonat, die damals nicht gewerteten weggelassen.

Das Menü der Bedenkzeit stuft nach *Standard*, *Schnellschach* oder *Blitz* ein. Die Spalten: *Rang*, *Name*, *Titel*,
*Geb.*, die drei Wertungen (die eingestufte Bedenkzeit voll, die anderen ausgegraut, *–* keine) und *Monat*, die
Veränderung seit der vorigen Liste in der eingestuften Bedenkzeit (*neu* für einen damals nicht gewerteten Spieler, *–*,
solange kein Vormonat aufbewahrt ist). Der Vormonat wird in Kurzform aufbewahrt (etwa 5 MB, die Wertungen jedes
gewerteten Spielers), wenn die nächste Liste, die Sie herunterladen, diese ersetzt: *Monat* und die Zuwächse kommen
dann. Die Zeilen jedes Chips werden im Hintergrund erstellt, in ein paar Hundertstelsekunden für die 800.000 gewerteten
Spieler der FIDE.

↑ ↓, Bild↑, Bild↓, Pos1 und Ende gehen durch die Zeilen. **Enter** öffnet die FIDE-Karte des Spielers aus der Liste,
ohne Anfrage (Foto und Verlauf werden dann wie auf jeder Karte abgefragt, siehe [Foto und FIDE-Verlauf eines
Spielers](#foto-und-fide-verlauf-eines-spielers)); **D** öffnet sein Dossier, wenn Ihre Datenbanken Partien von ihm
haben: über seine FIDE-ID in einer Namenstabelle, über seinen Namen, wie die Liste ihn schreibt, oder über einen Namen,
für den seine FIDE-Karte bestätigt wurde. **Strg+F** sucht einen Namen, Groß- und Kleinschreibung und Akzente beiseite;
Esc leert ihn, dann verlässt es die Liste. Nichts verlässt den Rechner.

### Prüfen und komprimieren
<!-- en: checking-and-compacting d17eb6df -->

*Prüfen* (Enter oder Strg+K *Datenbank prüfen*) liest jedes Segment der Datenbank neu von der Festplatte und spielt jede
Partie nach: Die Signatur und der Schlüssel jeder Partie (eine Prüfsumme ihrer Kopfdaten und Züge) werden neu erstellt
und mit den gespeicherten verglichen, und eine Partie, die sich anders liest, als sie geschrieben wurde, ist beschädigt.
Es sagt *Intakt* oder nennt die beschädigten Partien und die Dateien, aus denen sie importiert wurden: *Behalten, was
lesbar ist* legt sie beiseite (gelöscht; Strg+Z holt sie zurück), und *Die Datei erneut importieren* holt sie aus ihrer
Datei zurück, wenn sie noch da ist. Auch der Eröffnungsbaum wird mit den Partien verglichen.

Ein Segment, dessen Dateien sich beim Öffnen der Datenbank nicht mehr lesen lassen (abgeschnitten, fehlend oder
geändert, während RookStudio geschlossen war: ein Festplattenfehler, eine halb fertige Kopie, ein
Synchronisationswerkzeug), hindert die Datenbank nicht am Öffnen. Die anderen Segmente funktionieren: Die Liste, der
Eröffnungsbaum und die Suchen lesen ihre Partien, und die Partien des beschädigten Segments behalten ihre Nummern. Die
Startseite und die Seite Datenbanken sagen es, mit *Ansehen*, und *Prüfen und komprimieren* sagt es sofort: das Segment,
wie viele Partien sich nicht lesen lassen, und die Dateien, aus denen sie importiert wurden. *Behalten, was lesbar ist*
schreibt dieses Segment neu, seine Partien beiseitegelegt (gelöscht, ihre Nummern behalten). Die mit ihm zuerst
importierten Spieler, Veranstaltungen und Orte bleiben erhalten, wenn seine Namensliste noch lesbar ist; sonst zeigen
die anderen Partien, die sie verwenden, „?“ an ihrer Stelle. Seine beschädigten Dateien bleiben, bis RookStudio
geschlossen wird: Bis dahin legt *Rückgängig* (oder Strg+Z) sie zurück, solange nichts anderes in die Datenbank
geschrieben wird. *Die Datei erneut importieren* holt seine Partien aus ihrer Datei zurück, wenn sie noch da ist. Das
Komprimieren wartet, bis ein solches Segment behandelt ist, und eine schreibgeschützt geöffnete Datenbank wird nie
geändert.

Gelöschte oder ersetzte Partien, Zusammenführungen eingeschlossen, behalten ihren Platz in den Dateien. *Komprimieren*
schreibt die Segmente, die sie enthalten, ohne sie neu: Jede Partie behält ihre Nummer (eine gelöschte nur ihre
Kopfdaten), und der Eröffnungsbaum bleibt gültig. Die alten Dateien bleiben, bis RookStudio geschlossen wird:
*Komprimieren rückgängig machen* legt sie bis dahin zurück, und der Platz wird beim Schließen freigegeben. Importe und
Speichervorgänge in die Datenbank warten, solange sie komprimiert wird; die Liste, der Baum und die Suchen
funktionieren. Hat die Festplatte nicht genug Platz für die Kopie, braucht *Segment für Segment komprimieren* nur den
Platz eines Segments, lässt sich aber nicht rückgängig machen.

## Die Seite Eröffnungen
<!-- en: the-openings-page 2a41e6b8 -->

Ihre Repertoires: jedes eine PGN-Datei des Profils (eine Partie und ihre Varianten, für Weiß oder für Schwarz), die die
Seite Brett wie eine Partie öffnet und bearbeitet (*Seine Datei auf dem Brett öffnen*) und *Drucken…* druckt (siehe
[Exportieren und drucken](#exportieren-und-drucken)). Eines ist aktiv: Der Stern des Tabs Baum fügt ihm den gezeigten
Zug hinzu oder nimmt ihn heraus, egal welche Seite am Zug ist; der erste Stern legt ein Repertoire an, wenn es keines
gibt. *Neues Repertoire…* erstellt eines auf vier Arten (siehe [Ein neues Repertoire](#ein-neues-repertoire)).

Die **Abdeckung** des aktiven Repertoires, in seinem Tab *Abdeckung*, wird im Hintergrund an Ihren Datenbanken gemessen,
deren Eröffnungsbaum erstellt ist (*Gemessen an*: ein Chip für jede, ein Klick nimmt sie heraus oder wieder hinein): der
Anteil der Partien entlang des Repertoires, die bis zum Ende seiner Varianten eine Antwort finden, oder bis Zug 10
oder 15. Seine **Lücken** folgen, die häufigsten zuerst: ein Zug des Gegners, der oft genug ohne Ihre Antwort gespielt
wurde, oder eine Variante, die mit einem Zug des Gegners endet. Ein Klick zeigt die Stellung, mit dem Baum daneben; die
rechte Maustaste bietet auch ihren Eröffnungsbericht an (siehe [Der Eröffnungsbericht](#der-eröffnungsbericht)).

### Ein neues Repertoire
<!-- en: a-new-repertoire 631f2fe0 -->

*Neues Repertoire…* oben rechts auf der Seite Eröffnungen (Strg+K: *Neues Repertoire…*) öffnet ein Formular anstelle der
Seite, mit vier Arten, eines zu erstellen: *Aus Ihren Datenbanken vorgeschlagen*, *Aus Ihren Partien gelesen*, *Ein
Startrepertoire* und *Leer, wie bisher*. Esc geht zurück zur Seite. *Erstellen* (Enter) erstellt das Repertoire unter
dem gezeigten Namen, den Sie ändern können: Es wird das aktive, und die Seite zeigt es sofort in seinem Tab *Abdeckung*,
mit seiner Abdeckung und seinen Lücken. *Rückgängig* unter dem Titel der Seite, oder Strg+Z, nimmt es wieder weg und
löscht seine Datei. Strg+K hat außerdem *Neues Repertoire: aus meinen Datenbanken vorgeschlagen*, *… aus meinen Partien
gelesen* und *… ein Startrepertoire*.

**Aus Ihren Datenbanken vorgeschlagen.** Wählen Sie die Seite; die ersten Züge (die Wahl des Stils, oder 1.e4, 1.d4,
1.c4, 1.Nf3; mit Schwarz gegen alles oder gegen einen ersten Zug); den Stil; *Bis Zug*, Ihren letzten Zug (anfangs 8);
und *Mindestens … Partien pro Zug* (anfangs 200). RookStudio folgt den Eröffnungsbäumen der Datenbanken unter *Gemessen
an*, denselben Chips wie bei der Abdeckung. Wo Ihr Gegner zieht, bekommt jede Antwort, die in 5 % der Partien oder mehr
gespielt wird, eine Erwiderung; wo Sie ziehen, wird ein Zug unter denen gewählt, die in genug Partien gespielt werden,
nach der Regel des Stils:

- *Solide*: von der Hälfte dieser Züge, deren Partien am wenigsten entschieden sind (die wenigsten von einer der beiden
  Seiten gewonnen), der punktbeste;
- *Scharf*: von der Hälfte, deren Partien am häufigsten entschieden sind, der punktbeste;
- *Hauptvarianten*: der meistgespielte, außer er erzielt 4 Punkte oder mehr weniger als der beste von ihnen: dann der
  nächstmeistgespielte, bei dem das nicht so ist;
- *Nebenvarianten*: der punktbeste unter denen, die in 2 bis 20 % der Partien der Stellung gespielt werden; ohne einen
  solchen die Regel der Hauptvarianten.

Eine Punktzahl ist die Ihrer Seite: Ein Sieg zählt 1, ein Remis ½. Wo keiner Ihrer Züge in genug Partien gespielt wird,
beendet der meistgespielte die Variante, wenn er 10 Partien oder mehr hat: So endet jede Variante mit einem Zug von
Ihnen, die Abdeckung am Ende der Varianten ist hoch, und *Zug 10* oder *Zug 15* zeigt, was dahinter liegt. Eine Antwort,
nach der keiner Ihrer Züge auch nur 10 Partien hat, ist eine Lücke: Die Variante endet mit ihr, und die Seite listet sie
mit den anderen Lücken auf. Eine Stellung, die eine andere Zugfolge erreicht, wird einmal beantwortet. Die Vorschau gibt
Ihre Züge Variante für Variante an, jeden mit seinen Partien, seiner Punktzahl und dem Grund seiner Wahl (*der
meistgespielte; Nc3 erzielt 52 %* oder *der meistgespielte, in 37 Partien (weniger als 200): Die Variante endet hier*);
darüber die Stellungen, die Varianten, die mit einem Zug mit weniger Partien enden, und die Lücken, die in Orange sind.
Ein Klick auf eine Zeile zeigt ihre Variante auf dem Brett, den Baum daneben. *Meister (Lichess)* fügt die
Meisterpartien des Explorers von Lichess hinzu, wenn Ihr Lichess-Konto verknüpft ist: eine Anfrage pro Stellung, mit
ihrem FEN und Ihrem Token, nichts aus Ihren Datenbanken. Die Antworten werden für die Sitzung aufbewahrt; wenn Lichess
um eine Pause bittet, geht der Rest des Vorschlags ohne sie weiter.

**Aus Ihren Partien gelesen.** Ein Chip für jede Datenbank, die Partien enthält, die Sie unter Ihren Namen gespielt
haben (Einstellungen › Ihre Namen), mit ihrer Anzahl; die Partien, in denen beide Spieler Sie sind, bleiben außen vor,
und kein Eröffnungsbaum ist nötig. Wählen Sie die Seite, *Bis Zug* und *Mindestens … Ihrer Partien pro Stellung*
(anfangs 5). In jeder Stellung Ihr meistgespielter Zug; ein anderer, den Sie in einem Viertel Ihrer Partien dort
spielen, wird als Variante behalten; die Züge Ihrer Gegner, die in 5 % Ihrer Partien dort vorkommen, werden verfolgt.
Nichts wird erfunden: Eine Stellung, die Ihre Partien nicht oft genug erreichen, bleibt eine Lücke. Die Vorschau gibt
die Züge an, die Sie gespielt haben, wie oft und Ihr Ergebnis; die Stellungen, in denen Sie zögern (kein Zug mit drei
Vierteln Ihrer Partien), sind in Orange, *festzulegen*.

**Ein Startrepertoire.** Sechs Repertoires, für RookStudio aus den benannten Eröffnungen von Lichess geschrieben und im
Programm enthalten: Weiß und Schwarz, für einen Anfänger (bis Zug 6 oder 7), einen Vereinsspieler (bis Zug 10) und
einen Turnierspieler (bis Zug 14). Jede Karte sagt, was es spielt, und seine Größe; die Pfeiltasten wählen eines.
*Übernehmen* (Enter oder ein Doppelklick) erstellt eine eigene Kopie, die Sie wie jedes Repertoire bearbeiten. Ihre Züge
tragen die Namen der Eröffnungen als Kommentare, die das Training nach einer richtigen Antwort zeigt.

**Leer, wie bisher.** Ein Name und eine Seite; die Züge kommen vom Stern des Tabs Baum, aus dem Eröffnungsbericht und
aus dem Katalog (*Ins Repertoire*).

### Der Baum des Repertoires und wichtige Züge
<!-- en: the-repertoires-tree-and-important-moves 6a946da2 -->

Das gewählte Repertoire hat vier Tabs: *Baum*, *Abdeckung* (seine Abdeckung und seine Lücken, siehe oben), *Training*
(die Karte *Trainieren*, siehe [Ein Repertoire trainieren](#ein-repertoire-trainieren)) und *In Ihren Varianten* (siehe
[In Ihren Varianten und verfolgte Stellungen](#in-ihren-varianten-und-verfolgte-stellungen)). Strg+Bild↓ und
Strg+Bild↑ gehen von einem zum nächsten.

Der Tab **Baum** zeigt die Varianten des Repertoires als Zeilen, *Variante · Ihr Zug zuletzt*. Eine Zeile reicht von
einer Stellung, in der Ihr Gegner mehrere Antworten vorbereitet hat, entlang der Züge, die allein aufeinander folgen,
und endet mit Ihrem Zug: „4.e5 c5 5.a3 Bxc3+ 6.bxc3 Ne7“. Die Zeilen dieser Antworten stehen eingerückt darunter. Wo
Sie selbst zwei Züge vorbereitet haben, hat jeder seine Zeile, mit denselben Zügen davor. Eine Zeile, die zu einer
Stellung kommt, die der Baum anderswo über eine andere Zugfolge zeigt, sagt, wo ihr Zweig weitergeht (*→ wie 3.exd5 exd5
4.Nf3*); eine Variante, die mit einem Zug Ihres Gegners endet, ist in Orange (*kein Zug von Ihnen*). *Stellungen* zählt
Ihre Stellungen im Zweig, jede einmal; *Training* sagt, was heute fällig ist (*2 zu wiederholen*), was nie trainiert
wurde (*3 neu*), oder *aktuell*.

- **↑ ↓**: eine Zeile wählen; **← →** ihren Zweig zu- und aufklappen.
- **Enter** oder ein Doppelklick: die Zeile auf der Seite Brett, den Baum daneben.
- **I** oder der Stern der Zeile: Ihr Zug als wichtig markiert, oder nicht mehr. Strg+Z nimmt die Markierung zurück.

Ein **wichtiger Zug** kommt im Training öfter wieder: Seine Stellung wird für eine Chance von 95 % statt 90 %
eingeplant, ihn zu behalten, und ein Fehler bei ihm fragt ihn am selben Tag erneut ab, zwei Stunden nachdem Sie ihn in
der Sitzung wieder richtig hatten. Die Markierung wird im PGN des Repertoires als Befehl im Kommentar des Zugs
geschrieben, `[%imp]`, den andere Programme übergehen und RookStudio wieder einliest. Der Stern einer Zeile markiert
ihren letzten Zug von Ihnen; ein als wichtig markierter Zug davor hat ein ★ nach sich. Auf der Seite Brett markiert
Strg+K *Meinen Zug als wichtig markieren* den Zug, der zur gezeigten Stellung führt, wenn er im aktiven Repertoire Ihrer
ist (*Mein Zug ist nicht mehr wichtig* nimmt die Markierung weg).

**Von hier trainieren**, neben dem Baum (darunter bei einem schmalen Fenster, und im Tab *Training*), trainiert ab der
gewählten Zeile:

- *Diese Variante, 5-mal*: Ihre Züge entlang der Variante durch die Zeile, die erste Wahl Ihres Repertoires, wo Ihr
  Gegner mehrere Antworten hat, fünfmal hintereinander (*Wie oft* ändert das);
- *Der ganze Zweig, einmal*: jede Ihrer Stellungen im Zweig, einmal;
- *Seine wichtigen Züge zuerst*: dasselbe, die mit Stern zuerst.

*Start · Enter · 25 Fragen* beginnt es auf der Seite Brett als Sitzung des Trainings des Repertoires: Ihr Zug wird
abgefragt, die Züge Ihres Gegners werden entlang des Baums gespielt, Alt+H ein Hinweis, Leertaste „Ich weiß es nicht“.
Seine Antworten zählen in der verteilten Wiederholung wie die anderen. Tab gibt dem Bereich die Tasten (↑ ↓ die Art, ← →
wie oft, Enter startet), Esc gibt sie dem Baum zurück; ein blauer Rahmen zeigt, welcher Teil sie hat.

Von der Seite Brett aus öffnet Strg+K *Die Variante von hier trainieren* auf einer Stellung eines Ihrer Repertoires
dessen Baum dort, *Diese Variante, 5-mal* bereit: Enter startet es (*Den ganzen Zweig von hier trainieren* und *Von hier
trainieren, die wichtigen Züge zuerst* wählen die anderen Arten). Nachdem der Stern des Tabs Baum einen Zug hinzugefügt
hat, tut *Von hier trainieren* neben seinem *Rückgängig* dasselbe.

### Eine Partie ins Repertoire
<!-- en: a-game-into-the-repertoire c3151ba8 -->

**Alt+R** auf der Seite Brett übernimmt die gezeigte Partie in ein Repertoire, in einem Bereich über den Tabs. Das
Repertoire, in das sie kommt, ist das aktive oder Ihr erstes der Seite, die Sie in der Partie gespielt haben
(Einstellungen › *Ihre Namen*), oder *Ein neues Repertoire für Weiß* oder *für Schwarz*. *bis* ist ihr letzter Zug:
zunächst der Zug, an dem die Partie die Theorie Ihrer Datenbanken verlässt, der erste Zug, der in weniger als 10 Partien
ihrer Eröffnungsbäume gespielt wurde (denen unter *Gemessen an* der Abdeckung); ohne Baum Zug 10. **−** und **+**, die
Knöpfe oder die Tasten, nehmen einen Zug weg oder fügen einen hinzu.

Die *Vorschau* sagt, was hinzukommt, bevor sich etwas ändert: „6…cxd4 7.cxd4 Nh6 8.Nc3: 4 Stellungen mehr, Ihre Züge
6…cxd4 und 7…Nh6, 2 Antworten vorbereitet“. Die Züge der Seite des Repertoires werden zu Ihren; die Ihres Gegners zu
Antworten, die Sie vorbereiten, neben denen, die Sie schon haben. Wo Ihr Repertoire schon einen anderen Zug von Ihnen
hat, bleibt Ihrer: Der Zug der Partie und die danach werden nicht übernommen, und die Vorschau sagt es in Orange („Bei
7…Nge7 spielen Sie 7…Nh6“). Eine Variante, die mit dem Zug Ihres Gegners endet, ist eine Lücke, und auch das sagt die
Vorschau.

*Hinzufügen · Enter* fügt sie dem PGN des Repertoires hinzu, jeden Zug dort, wo Ihre Varianten seine Stellung
erreichen, egal über welche Zugfolge. **Strg+Z** oder *Rückgängig* nimmt das zurück, solange der Bereich zu sehen ist
(ein dafür erstelltes Repertoire wird wieder entfernt); **Esc** schließt den Bereich. Die rechte Maustaste auf einem Zug
der Notation, *Ins Repertoire bis hier*, öffnet ihn bis zu diesem Zug; ebenso Strg+K *Die Partie zum Repertoire
hinzufügen*. Nur eine Partie aus der Grundstellung kommt in ein Repertoire.

### Ein Repertoire trainieren
<!-- en: training-a-repertoire d0980d59 -->

Jede Stellung eines Repertoires, in der Sie am Zug sind und für die das Repertoire Ihren Zug hat, ist eine
Trainingsstellung. RookStudio fragt sie immer wieder ab, in immer größeren Abständen, je öfter Sie sie wissen, mit FSRS,
der verteilten Wiederholung, die Anki verwendet: Eine richtig beantwortete Stellung kommt nach ein paar Tagen wieder,
dann nach Wochen; eine, die Sie verfehlen, kommt später in der Sitzung wieder, dann am nächsten Tag (ein wichtiger Zug
am selben Tag).

Die Karte **Trainieren**, im Tab *Training* eines Repertoires auf der Seite Eröffnungen, zählt die heute fälligen
Stellungen, die neuen von heute und die, die Sie wissen und die später fällig sind. *Start · N Stellungen* (Enter) fragt
die fälligen Stellungen ab, dann die neuen von heute; *Nur die neuen* fragt nur die neuen ab. Neue Stellungen kommen in
der Reihenfolge, in der Ihre Datenbanken sie am häufigsten antreffen, die meistgespielten zuerst, höchstens 20 pro Tag
(der Knopf daneben, *20 pro Tag*, ändert das). Darunter: was morgen, innerhalb von drei Tagen und innerhalb einer Woche
wiederkommt. *Von hier trainieren*, unter der Karte, trainiert eine Variante oder einen Zweig des Baums des Repertoires
(siehe [Der Baum des Repertoires und wichtige Züge](#der-baum-des-repertoires-und-wichtige-züge)).

Eine Sitzung nimmt die Seite Brett ein, deren Spalte zu der des Trainings wird; die Partie, die auf dem Brett war,
wartet unter den letzten Partien und kommt danach zurück. RookStudio spielt die Züge Ihres Gegners entlang des
Repertoires bis zu jeder Stellung, wo das Repertoire mehrere hat, zuerst die, die Ihre Datenbanken am häufigsten
spielen. Spielen Sie Ihren Zug auf dem Brett oder tippen Sie ihn ein (seine Buchstaben, dann Enter). Während der Frage
sind der Baum, die Engines und Ihre Notizen ausgeblendet; sie kommen mit der Antwort zurück.

- **Alt+H**: der nächste Hinweis (siehe [Hinweise, Stufe für Stufe](#hinweise-stufe-für-stufe)): der Moment (wie viele
  Züge das Repertoire hier hat), die Idee, die Figur blau eingekreist, der Zug (H allein beginnt einen Zug des
  h-Bauern).
- **Leertaste**: „Ich weiß es nicht“, und der Zug wird gezeigt.
- **Esc**: anhalten. Was beantwortet wurde, bleibt erhalten; die nächste Sitzung macht mit dem weiter, was noch fällig
  ist.

Jede Antwort wird von selbst bewertet, ohne Knopfdruck: im ersten Versuch richtig, *gut*; richtig nach dem Moment, der
Idee oder der Figur eines Hinweises oder nach mehr als 20 Sekunden, *schwer*; richtig, nachdem der Zug gezeigt wurde,
falsch oder „Ich weiß es nicht“, *noch einmal*. Eine richtige Antwort zeigt den Kommentar des Repertoires zum Zug und
wann die Stellung wiederkommt; die nächste kommt mit Enter oder von selbst nach einer Sekunde (das *…* daneben ändert
das, und die Maus auf der Antwort hält sie an). Eine falsche zeigt den Zug Ihres Repertoires auf seinen Feldern, in
Grün: *Noch einmal* (Enter) fragt sie erneut; *Den Baum hier ansehen* zeigt die Stellung mit dem Tab Baum; *… zum
Repertoire hinzufügen* macht den gespielten Zug zu einer zweiten dort akzeptierten Antwort (Strg+Z nimmt das zurück).

Am Ende: die Zahlen, die verfehlten Züge (ein Klick zeigt die Stellung, mit dem Zug Ihres Repertoires) und *Die …
verfehlten Stellungen jetzt wiederholen*.

Die Wiederholungen werden im Profil neben dem Repertoire aufbewahrt (`Najdorf.training.json` und
`Najdorf.reviews.jsonl`, eine Zeile pro Antwort): Sein PGN ändert sich nicht. Ein im Repertoire geänderter Zug macht
seine Stellung wieder neu. Nichts verlässt den Computer. Die fälligen Stellungen zählen mit den anderen Arten zur
Wiederholung des Tages (siehe [Die Wiederholung des Tages](#die-wiederholung-des-tages)); dazu *Das Repertoire …
trainieren* in Strg+K. Während eine Ihrer Partien live auf Lichess gespielt wird, wartet das Training; die Stellungen
auf der Variante einer Ihrer Fernpartien werden ausgelassen, bis sie endet.

### In Ihren Varianten und verfolgte Stellungen
<!-- en: in-your-lines-and-followed-positions e76e07aa -->

Der Tab *In Ihren Varianten* eines Repertoires, neben *Baum*, *Abdeckung* und *Training*, listet die seit Ihrem letzten
Besuch eingetroffenen Partien auf, die durch Ihre Varianten gingen, das heißt dort einen Ihrer Züge spielten: eine
importierte Datenbank, Ihre Lichess-Partien, eine in *Übertragungen* aufbewahrte Runde. Seine Beschriftung zählt sie.
Sie sind nach der Variante des Baums gruppiert, an der sie Ihre Varianten verlassen, mit *Partien* und *Wo sie sie
verlassen*:

- *eine Lücke*, in Orange: ein Zug Ihres Gegners, auf den Sie keine Antwort haben oder nach dem Ihre Variante ohne
  Ihren Zug endet;
- *vorbereitet*: Der Zug Ihres Gegners war in Ihren Varianten, und der Spieler Ihrer Seite ging in der Partie dann
  einen anderen Weg;
- *in Ihren Varianten bis zum Ende*: Die Partien folgten der Variante bis zu ihrem Ende; *bis zu ihrem letzten Zug*:
  Diese Partien endeten in ihr.

Die Chips wählen die Quelle: *Alle*, jede Datenbank mit neuen Partien, und *Live*, die Partien der Übertragungsrunden,
die Sie verfolgen, während sie gespielt werden. Ein Klick auf eine Variante öffnet ihre Partien in der Liste ihrer
Datenbank; ein Klick auf *Wo sie sie verlassen* zeigt die Stellung auf dem Brett, mit dem Baum. Die Partien werden nach
jedem Import im Hintergrund gemessen, ganz ohne Netz; *Abbrechen* hält eine lange Messung an. Ein Besuch von zwei
Sekunden oder mehr markiert die Partien als gesehen; *Die letzten erneut zeigen* zeigt die seit dem vorletzten Besuch.
Eine Datenbank, die noch kein Besuch gesehen hat, zählt als neu, wenn sie in den letzten zwei Wochen importiert wurde.

**Verfolgte Stellungen.** Die Glocke des Tabs Baum der Seite Brett, oder Strg+K *Diese Stellung verfolgen*, verfolgt
die gezeigte Stellung; die rechte Maustaste darauf, oder *Jede Stellung von …* auf dem Tab, verfolgt ein ganzes
Repertoire. Erreicht eine Partie einer Übertragungsrunde, die Sie verfolgen, eine verfolgte Stellung, oder verlässt sie
die Varianten eines Repertoires, das Sie verfolgen, sagt es ein Hinweis in der Fensterecke („Lindqvist – Rossi hat
gerade 6.Be2 gespielt, eine Stellung, die Sie verfolgen (Runde 4)“): *Ansehen* öffnet die Partie auf dem Brett bei
diesem Zug, live verfolgt; mit *Später* behält das Übertragungsmosaik die Partie mit einer Glocke markiert. Nur die Züge
der Runden, die Sie verfolgen, werden gelesen: Von Lichess wird nichts weiter abgefragt. Während einer Ihrer
Live-Partien auf Lichess warten die Hinweise auf deren Ende, und keiner wird zur Stellung einer Ihrer laufenden Partien
gegeben (Fairplay).

### Theoriestudien
<!-- en: theory-studies 8ba97ca4 -->

Der Teil **Theorie** der Seite Eröffnungen (neben *Repertoires*, in der Zeile ihres Titels) enthält Ihre Theoriestudien:
kommentierte PGN-Dateien, Ihre Analysen oder ein Buch als PGN, und Lichess-Studien. Deren Notizen erscheinen im Tab Baum
der Seite Brett, bei jeder Stellung, die sie kommentieren, egal über welche Zugfolge sie erreicht wird.

*Ein PGN hinzufügen…* oder ein auf die Seite gezogenes PGN fügt eine Datei hinzu: RookStudio liest sie dort, wo sie
liegt, im Hintergrund, und liest sie von selbst neu, wenn sie sich auf der Festplatte ändert. Die Theorie schreibt nie
hinein, und nichts verlässt den Computer. *Aus einer Lichess-Studie…* fügt eine Ihrer auf diesem Computer gelesenen
Lichess-Studien hinzu (siehe [Ihre Lichess-Studien](#ihre-lichess-studien)): Deren Kopie in Ihrem Profil wird gelesen,
und mit der Studie neu gelesen.

Was zu einer Notiz wird: jede kommentierte Stellung der Datei, Varianten eingeschlossen, mit den Kommentaren vor und
nach dem Zug, seinen Symbolen (!, ?!, ±…), einer geschriebenen Bewertung (`[%eval]`) und seinen Pfeilen und Feldern; der
Kommentar einer Partie vor ihrem ersten Zug ist eine Notiz zu ihrem Anfang. Die Kommentare des Assistenten werden es
nicht (siehe [Kommentare des Assistenten](#kommentare-des-assistenten)): Diese betreffen den Zug einer Partie, und der
Assistent kommentiert jede Stellung auf Anfrage. Die Kommentare Ihrer Repertoires erscheinen genauso, unter ihren Namen
(*Auch die Kommentare Ihrer Repertoires*, unter der Liste).

Jede Studie zeigt ihre Zahlen: die kommentierten Stellungen, die Kommentare, Symbole und Bewertungen. *Notizen im Baum
zeigen* (anfangs an) blendet sie aus oder wieder ein. *Auf dem Brett öffnen* (Enter oder ein Doppelklick in der Liste)
öffnet ihre Partien dort als Kopie: Strg+S speichert eine Partie anderswo, und die Datei bleibt, wie ihr Autor sie
schreibt. *Aus der Theorie entfernen* (Entf) lässt die Datei, wo sie ist, und *Rückgängig* holt sie zurück. Eine
verschobene Datei sagt das, mit *Suchen…*.

Im **Tab Baum** markiert die Spalte *Theorie* die Züge, die Ihre Studien kommentieren: ihre Symbole und wie viele
Notizen mehr als ein Symbol sagen. Unter den Zügen listet **Was Ihre Studien sagen** die Notizen der gezeigten Stellung
auf: die Quelle jeder Notiz, wo sie steht (*nach 7.f4*, *auf 7…Qb6* oder *durch Zugumstellung gefunden* mit ihren
eigenen Zügen, wenn sie die Stellung in anderer Reihenfolge erreichen), ihren Text und ihre Variante, die ein Klick auf
dem Brett bei ihrem Zug öffnet. Steht die Maus über einer Notiz zu einem Zug, zeigt sie den Zug als Pfeil des Baums;
über einer Notiz zur Stellung ihre Pfeile und Felder auf dem Brett. Im Tab **Notation** sagt *Theorie · 3* über den
Zügen, wie viele Notizen die Stellung hat, und führt zum Tab Baum (Alt+3). Während eine Ihrer Partien live auf Lichess
gespielt wird, sind die Notizen mit dem Baum ausgeblendet.

### Der Eröffnungskatalog
<!-- en: the-openings-catalogue 72f9fd45 -->

Der Teil **Katalog** der Seite Eröffnungen (neben *Repertoires* und *Theorie*, in der Zeile ihres Titels; Strg+K *Der
Eröffnungskatalog*) listet die 3.865 Eröffnungen auf, die Lichess benennt (seine Tabelle, CC0), nach Familie, unter
ihren englischen Namen, wie die Kopfdaten der Partien sie schreiben.

Links die Familien, die mit den meisten benannten Varianten zuerst, jede mit ihrer Zahl an Varianten. Die Chips *Alle*,
*A* … *E* behalten die Familien mit einer Variante dieses ECO-Buchstabens. Die Suche darüber (Strg+F) nimmt Wörter
eines Namens (*french milner*, Akzente und Apostrophe nach Belieben weggelassen), Züge ab dem Anfang (*e4 e6 d4 d5*,
nummeriert oder nicht), Züge dort, wo ihre Nummer sie hinstellt (*3…c5 4.Nf3*), einen ECO-Code oder seinen Anfang
(*C02*, *B9*) oder mehreres davon (*Sicilian Bb5*: die Varianten des Sizilianers, die Bb5 spielen). Die Familien listen
dann die gefundenen auf, die meisten zuerst, jede mit ihrer Anzahl; Enter oder ↓ geht zu den gefundenen Varianten, Esc
leert die Suche.

In der Mitte die Varianten der gewählten Familie als Baum: jede unter der Variante, von der ihre Züge stammen
(Milner-Barry Gambit unter Paulsen Attack, unter Advance Variation), in der Reihenfolge ihrer ECO-Codes, dann ihrer
Züge. Eine Zeile gibt ihren ECO-Code an, ihren Namen unter dem der übergeordneten Variante, ihre Züge nach deren Zügen
und ihre **Partien**: die Ihrer Datenbanken, deren Eröffnungsbaum erstellt ist (die, die *Meine Datenbanken* im Tab Baum
zusammenzählt), die die Stellung erreichen, über jede Zugfolge, im Hintergrund gezählt. Ohne eine solche Datenbank wird
die Spalte nicht gezeigt, und der Teil sagt es, mit dem, was eine erstellt. Die Tabelle benennt manche Stellungen nach
der Variante, in der sie liegen (Advance Variation bei 3.e5, 3…c5, 4.c3 und 4…Nc6): eine Variante, eine Zeile. Während
der Suche erscheinen die gefundenen Varianten mit denen, unter denen sie stehen, ausgegraut.

Rechts die gewählte Variante: ihr Name, ihre Züge und ihre Stellung, und

- *Aufs Brett* (Enter oder ein Doppelklick auf ihre Zeile): die Stellung und ihre Züge in der Notation, der Tab Baum
  darauf geöffnet; *Zurück* kehrt zum Katalog zurück;
- *Die Partien (…) in der Liste*: die Partien Ihrer Datenbanken, die sie erreichen, in der Liste der Seite Datenbanken
  (die Datenbank wird gewählt, wenn mehrere welche haben);
- *Der Eröffnungsbericht* (siehe [Der Eröffnungsbericht](#der-eröffnungsbericht));
- *Ins Repertoire*: ihre Züge zum aktiven Repertoire hinzugefügt oder, ohne ein solches, zu einem neuen der Seite, die
  ihren letzten Zug spielt; Strg+Z nimmt sie wieder heraus.

Die Tasten: ↑ ↓ wählen eine Familie, → (oder Enter) öffnet sie; ↑ ↓ wählen dann eine Variante, ← geht zurück zu den
Familien, Enter zeigt die Variante auf dem Brett. In Strg+K findet *Eröffnung: …* jede benannte Eröffnung nach ihren
Wörtern, die kürzesten Namen zuerst (*Milner*, dann Enter: das Gambit der Französischen Verteidigung auf dem Brett).

Der Name der Eröffnung der Seite Brett erscheint unter dem Brett, rechts, und im Tab Baum über den Zügen, egal welche
Quelle der Baum hat: die letzte Stellung der Züge der Partie, die die Tabelle benennt (auch eine Zugumstellung findet
ihren Namen). Ein Klick zeigt sie im Katalog.

## Analyseprojekte
<!-- en: analysis-projects 38f83982 -->

Ein Analyseprojekt überlässt Ihren Engines eine oder mehrere Stellungen für Stunden oder Tage. Diese lassen einen
Analysebaum aus Kandidatenzügen und Antworten wachsen, vertiefen die Varianten, auf die es ankommt, und behalten alles,
was sie finden; Sie durchsuchen den Baum und lenken ihn, während er wächst. Die Seite **Analyseprojekte** ist in der
fertigen Ansicht *Analyse* (Strg+3, wenn Sie sie hinzufügen: die Startseite bietet sie einmal an, *Nicht jetzt* lässt
Ihre Ansichten, wie sie sind), in *Alles* und in Strg+K *Analyseprojekte*. Eine Warteschlange von Partien und eine
Suche nach Neuerungen sind zwei weitere Arten (siehe [Eine Warteschlange von Partien](#eine-warteschlange-von-partien)
und [Neuerungen entlang einer Variante](#neuerungen-entlang-einer-variante)).

- **Ein neues Projekt**: *Neues Projekt…* oder Strg+K *Diese Stellung gründlich analysieren* vom Brett öffnet sein Blatt
  auf der Seite. Es beginnt in der Stellung, die das Brett zeigt, oder mit eingefügten oder aus einer Datei gelesenen
  Stellungen (EPD oder FEN, eine pro Zeile), jede dann einmal analysiert und behalten, ohne Baum. *Starten* (Enter)
  beginnt es; Esc kehrt zurück.
- **Voreinstellungen**: *Ein kurzer Blick* (10 Minuten, 8 Sekunden pro Stellung, ein schmaler Baum), *Eine Nacht* (8
  Stunden, 15 Sekunden, ein mittlerer Baum), *Ein Fernschachzug* (bis Sie es anhalten, 20 Sekunden oder 28 Halbzüge)
  oder *Eigene*. *Die Form des Baums* enthält den Rest: die Breite, die höchstens erlaubten Alternativen für jede Seite,
  Zeit oder Tiefe pro Stellung, die Länge der Varianten, die thematischen Züge, die überall versucht werden, wo sie
  legal sind (*Nd5, g4*), die Grenzen, jenseits derer eine Variante gewonnen oder verloren ist und nicht weiter vertieft
  wird, und die Prüfung eines Zuges, der besser als alle aussieht, sofort sechs Halbzüge weiter verfolgt.
- **Die bevorzugte Seite**: die Seite, die Sie vorbereiten. Der Baum sucht dann ihren besten Zug gegen jede sinnvolle
  Antwort, weit weniger Stellungen für dieselbe Sicherheit. Die Wahl eines Repertoires setzt sie und bringt die Züge des
  Repertoires in den Baum.
- **Was der Baum von Anfang an weiß**: Ihre gespeicherten Analysen, die Bewertungen von Lichess offline (wo zuerst zu
  graben ist, nie ein Wert; siehe [Die Bewertungen von Lichess, offline](#die-bewertungen-von-lichess-offline)), die
  Züge Ihrer Datenbanken (die der stärksten Spieler zuerst), die Endspieldatenbanken (eine Variante, die ihre Steinzahl
  erreicht, übernimmt ihr exaktes Ergebnis) und die Züge des Repertoires. Angekreuzt auch die Züge, die Menschen
  spielen, aus dem Lichess-Explorer (seine Spieler mit 2000 und mehr): Er braucht Ihr verknüpftes Konto und fragt eine
  Stellung nach der anderen an, die Antworten, die Ihre Gegner wirklich spielen werden, zuerst. Jede Antwort wird auf
  der Festplatte gespeichert; nichts wird angefragt, während Sie eine Live-Partie spielen, und nichts für eine Stellung
  Ihrer laufenden Partien.
- **Engines**: eine oder mehrere Ihrer Bibliothek, hier oder auf einer Maschine (siehe [Maschinen](#maschinen)), jede in
  so vielen Kopien mit so vielen Threads. Wenn zwei Engines eine Stellung um mehr als 0,25 verschieden bewerten, wird
  die Stellung zur Aufgabe.
- **Die Kerne**: Ein Projekt teilt die Kerne, die Turniere und das Brett übrig lassen, mit Ihren anderen laufenden
  Projekten, nach seinem Anteil. Ein beginnendes Turnier hat Vorrang, und das Projekt geht danach weiter.

Die Seite zeigt links die Projekte, in der Mitte den Baum des gewählten, rechts seine Warteschlange.

- **Der Baum**: das Brett der betrachteten Stellung (die bevorzugte Seite unten), die Züge, die der Baum dort hat, mit
  *Minimax* (was der Zug wert ist, wenn die besten Antworten gespielt werden, die der Baum kennt), *Engine hier* (die
  Suche seiner Stellung allein), den Stellungen seines Zweigs, der Sicht jeder Engine, *Menschen* (der Anteil des Zuges
  an den dort gespielten Partien: die Antwort des Lichess-Explorers, wenn sie gespeichert ist, sonst Ihre Datenbanken)
  und Ihren Markierungen. Bewertungen aus Sicht von Weiß. ↑ ↓ wählen einen Zug, → oder ein Doppelklick geht hinein, ←
  zurück; die Knöpfe über dem Brett führen zu jedem Zug der Variante zurück.
- **Lenken**: *Folgen* (S) analysiert in seiner Stellung nur noch diesen Zug weiter, *Ausschließen* (E) analysiert ihn
  nicht mehr. Auf dem Brett gespielte Züge schließen sich der Variante an; *Diese Stellungen analysieren* (Enter)
  schickt sie an die Spitze der Warteschlange. *Eine Alternative hier*, *Von hier 10 Züge spielen*, *Endlosanalyse hier*
  (bis *Beenden* in der Warteschlange), *Zur Wurzel machen* (die Zeit des Projekts auf seine Wurzeln verteilt) und
  *Markieren…* (kritisch, interessant, gut, zweifelhaft, mit Ihrer Notiz).
- **Die Warteschlange**: die Stufe (Alternativen suchen oder Varianten verlängern), die Aufgaben als Quadrate (erledigt
  grau, laufend blau, von Ihnen angefragt orange, wartend hell), Stellung, Engine und Variante einer Aufgabe auf einen
  Klick, mit *Beenden*, *Entfernen* und *Stellung ansehen*, und die Zeit, die die Stufe noch braucht. Jede erledigte
  Aufgabe wird sofort auf die Festplatte geschrieben: Ein Absturz oder Stromausfall verliert nichts, und das Projekt
  macht dort weiter, wo es war.
- **Exportieren…**: die beste Variante aufs Brett (F4, als Abspiel der Partie des Bretts, wenn es die Stellung zeigt),
  ins Repertoire des Projekts, ein Polyglot-Buch der Züge des Baums (im Ordner `books` des Profils), eine EPD-Datei
  seiner Stellungen mit ihren Werten.

Jede ausreichend tiefe Suche wird behalten, auch die des Bretts (20 Halbzüge oder mehr): Der Reiter Analyse sagt *Schon
analysiert*, wenn eine Stellung in beliebiger Zugfolge wiederkehrt, mit *Variante einfügen*, und der Reiter Baum erhält
eine Spalte *Ihre* mit dem Wert jedes Zuges in Ihren gespeicherten Analysen. Diese liegen im Ordner `kept-analyses` des
Profils.

Fairplay: Ein Projekt, dessen Baum die Stellung einer Ihrer laufenden Partien auf Lichess erreicht, wartet bis zum Ende
dieser Partie, sein Baum bis dahin ausgeblendet; während Sie eine Live-Partie spielen, warten alle Projekte und keines
zeigt seinen Baum.

### Eine Warteschlange von Partien
<!-- en: a-queue-of-games 742b360f -->

Eine Warteschlange überlässt Ihren Engines Partien für eine Nacht, als eine weitere Art von Analyseprojekt. In einer
Partienliste nimmt Strg+K *Diese Partien analysieren…* die gewählten Partien, sonst die Liste, wie sie gefiltert ist;
auf dem Brett fügt *Die Partie zur Analyse-Warteschlange hinzufügen* die gezeigte Partie hinzu. Die Warteschlange öffnet
sich auf der Seite Analyseprojekte, pausiert: Wählen Sie, wie lange jede Stellung durchsucht wird, dann *Starten*
(Enter).

Jede Partie bekommt die Auswertung, die das Brett ihr von Hand gibt (Alt+G): dieselben Durchgänge in Knoten, auf je
einem Thread, mit leerem Hash, bis zu den gewählten Knoten des letzten Durchgangs (320.000, 1,28 Mio., 5,12 Mio. oder
20,5 Mio. pro Stellung, jeweils mit der geschätzten Zeit). Einige Partien werden gleichzeitig ausgewertet, je nach den
Kernen. Die Tabelle zeigt den Zustand jeder Partie (wartet, ihr laufender Durchgang, erledigt mit der Genauigkeit jeder
Seite, übersprungen, fehlgeschlagen), *Überspringen* und *Neu starten*; ein Doppelklick öffnet eine Partie mit ihrer
Auswertung auf dem Brett. Jeder erledigte Durchgang wird im Profil gespeichert, sodass eine Warteschlange nach einem
Neustart dort weitermacht, wo sie war. Sie wartet, solange die Analyse des Bretts läuft, lässt einem Turnier zuerst
seine Kerne und hält während einer Live-Partie an; die Startseite zeigt sie unter *Laufend*.

Wenn angehakt, schreibt *In die Partien der Datenbank* die Bewertungen ([%eval]) und die Annotation, mit den
Einstellungen von *Partie annotieren*, in die Partien ihrer Datenbank, sobald sie erledigt sind; vor der ersten wird
eine Version der Datenbank angelegt (Datenbanken › Versionen gibt sie zurück). *Vorschau* öffnet die erste erledigte
Partie annotiert auf dem Brett, ohne etwas zu schreiben.

### Neuerungen entlang einer Variante
<!-- en: novelties-along-a-line 7332ef18 -->

Eine Neuerung ist ein guter Zug, den Ihre Datenbanken selten oder nie gesehen haben; andere Programme nennen sie TN,
eine theoretische Neuerung. Sie zu suchen ist eine weitere Art von Analyseprojekt. Strg+K *Neuerungen entlang dieser
Variante suchen* nimmt die Variante auf dem Brett bis zu der Stellung, die es zeigt; auf der Seite Eröffnungen nimmt die
rechte Maustaste auf einer Zeile des Baums eines Repertoires (*Neuerungen in diesem Zweig suchen*, auch in Strg+K) jede
Ihrer Stellungen in ihrem Zweig; die Seite Analyseprojekte hat ebenfalls *Neuerungen suchen…*. Ein Formular öffnet sich
in der Seite:

- *Variante* oder *Der Zweig*: die Stellungen, in denen Ihre Seite entlang davon zieht, anfangs ab Zug 4 (jeder gute
  Zug davor wurde schon gespielt; − und + verschieben den ersten), und *Ihre Seite* bei einer Variante des Bretts.
- *Ein guter Zug*: innerhalb von 0.30 vom besten. Eine Engine Ihrer Bibliothek sucht die sechs besten Züge jeder
  Stellung zusammen (MultiPV 6).
- *Selten*: in höchstens 5 Partien in Ihren Datenbanken mit einem Eröffnungsbaum gespielt. Angehakt zählt *Und der
  Explorer von Lichess* auch die Partien der Lichess-Spieler mit einer Wertung ab 2000: Das braucht Ihr verknüpftes
  Konto, jede Stellung wird einmal abgefragt und die Antwort auf der Festplatte aufbewahrt.
- *Die Zeit*: *Tiefe 24 · ~1 Min. pro Stellung* oder *eine Nacht, der Zweig*: acht Stunden, auf die Stellungen
  aufgeteilt, eine Minute bis eine halbe Stunde jede. Am Ende der Nacht pausiert die Suche; *Fortsetzen* macht weiter.

← → wählen die Zeit, Enter startet, Esc geht zurück. Ohne Engine sagt das Formular es, und *Beliebte Engines…* öffnet
die Liste der Seite Engines; das Formular bleibt so lange offen.

Die Suche läuft im Hintergrund, auf den Kernen der Analyseprojekte (eine laufende Suche zählt als ein Projekt mehr); die
Startseite zeigt sie unter *Laufend* mit ihrem Fortschritt und *Pause*. Jede gesuchte Stellung wird sofort aufbewahrt,
im Profil, sodass eine Suche nach einem Neustart dort weitergeht, wo sie war, und in Ihren gespeicherten Analysen: Der
Tab Baum des Bretts zeigt in seiner Spalte *Ihre*, was jeder Zug wert ist. Nichts wird gesucht, während Sie eine
Live-Partie spielen oder während eine Ihrer laufenden Partien bei einer ihrer Stellungen steht. Nichts verlässt den
Computer, außer *Und der Explorer von Lichess* ist angehakt.

Jede Stellung wird zu einer Karte, sobald ihre Suche endet: *Nach 3…c5, Zug 4 von Weiß*, und der Zug der Partien mit
seinem Wert und seinen Partien (*der Zug der Partien: 4.c3, +0.27, 466 Partien*). Wenn zwei Stellungen gleich lauten
würden, geben ihre Titel ihre letzten Züge an, bis sie sich unterscheiden (*Nach 6.Bd3 cxd4 7.cxd4*), und der Tooltip
eines Titels gibt die ganze Variante. Darunter die Kandidaten: ihr Wert (aus Sicht von Weiß, egal wer zieht), ihre
Partien (*nie gespielt* oder wie viele) und wie weit sie vom besten entfernt sind (*0.22 vom besten*). Ein seltener Zug
bis doppelt so weit entfernt wird auch aufgeführt, *außerhalb des Fensters, zur Referenz behalten*. ↑ ↓ wählen einen
Kandidaten, dann:

- *Aufs Brett* (Enter): die Stellung mit dem Zug und der Variante der Engine danach, in einer eigenen Partie, der Baum
  daneben.
- *Ins Repertoire, als Variante* (R): ins Repertoire des Zweigs, sonst ins aktive Ihrer Seite, sonst ins erste Ihrer
  Seite (ein neues, wenn es keines gibt), dort, wo seine Varianten die Stellung über jede Zugfolge erreichen, sonst mit
  den Zügen davor. Strg+Z nimmt es zurück.
- *Diesen Kandidaten vertiefen* (D): der Zug allein gesucht, sechs Halbzüge tiefer, mit seiner Fortsetzung, vor den
  verbleibenden Stellungen; die Karte sagt dann *länger gesucht: +0.05 bei Tiefe 30* und die Variante.

Die Leertaste pausiert die Suche und setzt sie fort; *Löschen…* entfernt sie, und die Analysen, die sie gemacht hat,
bleiben aufbewahrt.

## Die Seite Training
<!-- en: the-training-page f8ae50c7 -->

Die Seite **Training** versammelt, was heute wiederkommt, dann die Übungen nach Art. Sie steht in der Leiste zwischen
Eröffnungen und Lichess, in den Ansichten *Studium* und *Alles*. Eine Ansicht, die Sie vorher erstellt haben, ändert
sich nicht von selbst: Die Startseite bietet einmal an, die Seite zur gezeigten Ansicht hinzuzufügen (*Zu … hinzufügen*
oder *Nicht jetzt*), und Strg+K *Training* führt bis dahin dorthin.

Der Titel der Seite hat zehn Teile: **Heute** (die Wiederholung des Tages, die Arten von Übungen, die zu startenden
Aufgaben), **Kurse** (kommentierte Partien, die fragen, was Sie spielen würden, und die Endspiellektionen, siehe
[Kurse](#kurse)), **Aufgaben** (dieselbe Auswahl an Aufgaben, die auf Ihrer Festplatte aufbewahrte Datenbank von
Lichess, Ihre Ergebnisse nach Thema), **Berechnung** (Ihre Kandidatenzüge und Ihre ganzen Varianten, siehe
[Berechnung](#berechnung)), **Sammlungen** (Ihre eigenen Übungen, siehe [Übungssammlungen](#übungssammlungen), und die
den Partien einer Datenbank entnommenen, siehe [Übungen aus einer Datenbank](#übungen-aus-einer-datenbank)), **Meine
Fehler** (siehe [Ihre Fehler als Übungen](#ihre-fehler-als-übungen)), **Züge erraten** (siehe [Züge
erraten](#züge-erraten)), **Endspiele** (siehe [Endspiele gegen die Tablebases](#endspiele-gegen-die-tablebases) und
[Matts](#matts)), **Visualisierung** (siehe [Brettvisualisierung](#brettvisualisierung)) und **Erfolge** (Meilensteine
über alle Arten hinweg, siehe [Erfolge](#erfolge)). Eine Karte für jede Art von Übung führt zu ihrem Teil; *Eine
Stellung spielen*, nach der Karte von *Züge erraten*, bringt die Stellung der Seite Brett auf die Seite Spielen, um sie
mit einem Ziel gegen eine Engine zu spielen (siehe [Eine Stellung spielen](#eine-stellung-spielen)). Jede Übung gibt
ihre Hinweise auf dieselbe Weise (siehe [Hinweise, Stufe für Stufe](#hinweise-stufe-für-stufe)). Alles funktioniert
offline; was an Lichess geht, steht dort, wo Sie es wählen.

### Die Wiederholung des Tages
<!-- en: the-days-review 7a6b13a2 -->

*Heute zu wiederholen* zählt, was jede Art von Training heute fällig hat, jede mit ihrer verteilten Wiederholung (FSRS),
in einer Warteschlange: die Fehler Ihrer Partien (siehe [Ihre Fehler als Übungen](#ihre-fehler-als-übungen)), mit den in
einem geführten Rundgang verfehlten Zügen, den Zügen von *Züge erraten*, die ohne Punkt blieben, und den Taktiken, die
Ihnen eine Engine überlassen hat und die Sie verpasst haben (siehe [Überlassene Taktiken](#überlassene-taktiken)), die
Stellungen Ihrer Repertoires (ihr Training bleibt auf der Seite Eröffnungen, siehe [Ein Repertoire
trainieren](#ein-repertoire-trainieren)), die Aufgaben und die Endspiele, die Sie verfehlt haben, die verfehlten Fragen
der Kurse (siehe [Kurse](#kurse)), die Stellungen, in denen eine mit einem Ziel gespielte Partie schiefging (siehe [Eine
Stellung spielen](#eine-stellung-spielen)), und die verfehlten Berechnungsübungen (siehe [Berechnung](#berechnung)).
*Alles wiederholen* (Enter) nimmt sie nacheinander auf der Seite Brett: Ihre fälligen Fehler, die fälligen Stellungen
jedes Repertoires, die zu wiederholenden Aufgaben, die Endspiele, die Kursfragen, die Momente der gespielten Stellungen,
dann die Berechnungsübungen. Am Ende jeder Art geht *Als Nächstes: …* (Enter) weiter, *Zurück zur Seite Training* (Esc)
hört dort auf; was beantwortet wurde, bleibt erhalten. Neben dem Knopf die Zeit, die es dauern sollte, nach dem Tempo
Ihrer Antworten; darunter, was morgen und innerhalb von drei Tagen wiederkommt. Sind Fehler, Aufgaben oder
Berechnungsübungen zusammen mit anderen Arten fällig, wiederholen *Nur meine Fehler*, *Nur die Aufgaben* und *Nur die
Berechnungsübungen* sie allein.

*Laufend* auf der Startseite hat dieselbe Zahl (*35 heute zu wiederholen · Alles wiederholen*); ein Klick wiederholt
alles, ebenso Strg+K *Alles wiederholen*.

### Hinweise, Stufe für Stufe
<!-- en: hints-one-step-at-a-time ee946a99 -->

Eine Übung, die einen Hinweis anbietet, gibt ihn als Leiter mit vier Stufen: **der Moment**, wie kritisch die Stellung
ist (*Ihr Gegner hat sich gerade geirrt: Ein Zug gewinnt entscheidend.*, *Nur ein Zug hält den Vorteil.*, *Es gibt ein
Matt in 2 Zügen.*); **die Idee** (*Eine Gabel, mit Schach.*); **die Figur**, ihr Feld blau eingekreist auf dem Brett;
**der Zug**, seine zwei Felder in Blau (in einem Endspiel und in einer Partie gegen eine Engine ein grüner Pfeil).
Alt+H, der Knopf (*Ein Hinweis · Alt+H*) oder Strg+K *Der nächste Hinweis* steigt eine Stufe höher; der Knopf nennt
dann, was die nächste gibt (*Noch einmal · Alt+H (die Idee)*), und sagt oben *Der Zug ist gezeigt*. Die gezeigten Stufen
bleiben in der Spalte, die kommenden nur mit ihrem Titel, ausgegraut; darunter, was die nächsten Stufen kosten. Eine
Stufe, die nichts zu sagen hat, wird übersprungen. H allein beginnt einen Zug des h-Bauern: Der Hinweis liegt unter Alt.

Die Stufen stammen aus dem, was jede Übung weiß, nie aus einem Sprachmodell: die Lichess-Themen einer Aufgabe und das
Schlagen, auf das nicht sofort zurückzuschlagen ist, sonst die Fakten des Kommentars zu ihrer Lösung; die Auswertung
eines Fehlers (was Ihr Zug in der Partie gekostet hat, die Fakten der besten Variante der Auswertung, sonst seine Art in
*Woran zu arbeiten ist*); die Züge eines Repertoires (wie viele es dort hat, ein genannter wichtiger Zug, die Fakten des
Zugs, sonst Ihre Notiz, wenn sie den Zug nicht nennt); das Urteil der Tablebases und wie viele Züge es halten, dann die
eigene Idee des Endspiels; die Varianten der Analyse-Engine, eine Sekunde Suche auf einem Thread, in einer Partie gegen
eine Engine und beim Erraten der Züge.

Was die Stufen kosten, hängt von der Übung ab:

- **Aufgaben und Sammlungen**: Nach dem Moment oder der Idee zählt eine gelöste Aufgabe als gelöst, aber schwer, und
  Ihre Wertung steigt nicht (in einem Lichess-Paket geht ihre Antwort ungewertet); nach der Figur oder dem Zug ist sie
  verfehlt. In der Wiederholung des Tages wird sie, nach dem Moment oder der Idee gelöst, mit *schwer* bewertet. Rennen
  haben keinen Hinweis.
- **Woodpecker**: Der Moment und die Idee lassen die Aufgabe im Zyklus richtig; die Figur und der Zug machen sie dort zu
  einer verfehlten.
- **Ihre Fehler und das Training eines Repertoires**: Der Moment, die Idee und die Figur machen die Antwort *schwer*;
  der Zug macht sie zu *noch einmal*, und sie kommt bald wieder.
- **Endspiele**: keine Stufe Figur, da der Zug der der Tablebases ist; der Moment und die Idee sind kostenlos, der Zug
  bedeutet, dass das Endspiel nicht mehr ohne Hilfe geschafft ist.
- **Eine Partie gegen eine Engine**: drei Hinweise pro Partie; eine Stellung, in der Sie die Leiter öffnen, zählt als
  einer, wie viele Stufen Sie dort auch hinaufsteigen, in der Partie vermerkt.
- **Züge erraten und die Kurse**: ein Punkt Abzug von den Punkten des Zugs für jede gezeigte Stufe, nie unter null.
- **Berechnung**: nur der Moment und die Idee, nie die Figur oder der Zug; je ein Punkt Abzug von der Summe.

Kein Hinweis wird gegeben, während eine Ihrer Partien live auf Lichess gespielt wird.

### Kurse
<!-- en: courses c23a50f8 -->

Der Teil **Kurse** macht aus einer kommentierten Partie eine Lektion: Die Partie läuft mit den Kommentaren und Varianten
ihres Kommentators weiter und hält an seinen Momenten an, um zu fragen: *Was würden Sie spielen?* Keine Engine urteilt:
Jeder legale Zug wird angenommen, dann werden der Zug der Partie und das, was der Kommentator darüber sagt, gezeigt.

**Was es gibt.** *Laufend* listet die begonnenen Partien auf, die neueste zuerst, jede mit ihren beantworteten Fragen
und ihren Punkten (*4 Fragen von 9 · 6 Punkte von 18*) und wann sie zuletzt gespielt wurde: *Fortsetzen* (Enter, für die
neueste) macht dort weiter, wo sie aufhörte, *Die verfehlten erneut fragen* stellt die verfehlten Fragen einer beendeten
Partie erneut. *Mit RookStudio geliefert* hat drei gemeinfreie Bücher, ihre Züge geprüft, ihre Varianten in algebraische
Notation übertragen, ihre Texte auf Englisch: *Morphy's Games of Chess*, kommentiert von Löwenthal (1860), Capablancas
*Chess Fundamentals* (1921) und Laskers *Common Sense in Chess* (1896); ein Klick macht mit der ersten nicht erledigten
Partie weiter. *Die Endspiellektionen* erklären die Stellungen der achtzehn Endspiele des Teils Endspiele eine nach der
anderen, drei Partien pro Lektion, um dort gegen die Tablebases gespielt zu werden; jedes Endspiel dieses Teils hat
seinen Link *Lektion ›*. *Ihre kommentierten Partien*: *Eine Datei oder eine Datenbank…* studiert eine PGN-Datei (alle
ihre Partien, der Reihe nach), eine Partie einer Datenbank (der Rechtsklick auf sie in der Partieliste, *Als Kurs
studieren*) oder die Partie der Seite Brett (Strg+K *Als Kurs studieren*). Die Karte des Teils Heute setzt den letzten
laufenden Kurs fort.

**Wo er anhält.** *Hält an*: *an den Momenten des Kommentators* (ein Zug der Partie mit einem Kommentar, einem Symbol !,
?, !!, ??, !? oder ?!, einer Variante an seiner Stelle oder einer Frage ihres Autors, siehe [Eine eigene Frage in der
Notation](#eine-eigene-frage-in-der-notation)), *bei jedem Zug von Weiß*, *bei jedem Zug von Schwarz* oder *nur bei den
Fragen des Autors*, was eine Partie mit Fragen ihres Autors vorschlägt. Die Kommentare des Assistenten sind keine des
Kommentators. *Uhr*: *keine* oder *2 Minuten pro Frage*; eine Frage des Autors mit eigener Uhr behält diese, und eine
Frage, deren Zeit abläuft, zählt als verfehlt. Während eines Kurses geändert, gilt die Wahl für seine Partien; im Teil,
für die nächsten Kurse.

**Eine Frage** nimmt die Seite Brett ein, deren Spalte zu der des Kurses wird, wie bei den Aufgaben. Die Spalte liest
die Züge seit der letzten Frage mit ihren Kommentaren (← und → gehen auf dem Brett durch sie, Ende kehrt zur Frage
zurück, ein Klick auf einen Zug zeigt seine Stellung), dann fragt sie *Was würden Sie spielen?*, mit der Seite am Zug
und den Punkten. Spielen Sie Ihren Zug auf dem Brett oder tippen Sie ihn ein. Der Zug der Partie ist alle Punkte der
Frage wert (2, sofern ihr Autor nichts anderes gesagt hat); der erste Zug einer der Varianten des Kommentators an seiner
Stelle die Hälfte davon (abgerundet), außer er ist mit ? oder ?? markiert; jeder andere Zug nichts. Ein Hinweis (Alt+H)
gibt zuerst den Hinweis des Autors, wenn die Frage einen hat, dann die Idee, die Figur und den Zug (siehe [Hinweise,
Stufe für Stufe](#hinweise-stufe-für-stufe)), jeweils einen Punkt Abzug. Die Engine, der Baum und Ihre Notizen sind
während der Frage ausgeblendet.

**Die Antwort**: Ihr Zug und der der Partie, die Punkte und was der Kommentator zum Zug der Partie sagt (an seiner
Stelle der Lösungstext des Autors). Steht Ihr Zug in den Varianten des Kommentators, sagt die Spalte das und ob er als
Fehler markiert ist; sonst *Der Kommentator sagt nichts zu Ihrem Zug*: Er bleibt in Orange auf dem Brett, während die
Partie mit ihrem eigenen weitergeht, und *Der Zug der Partie auf dem Brett* zeigt diesen. Unter *Die Varianten des
Kommentators hier:* spielt *Nachspielen* jede auf dem Brett, ← und → gehen durch sie. *Weiter* (Enter) macht weiter;
*Erneut fragen* stellt die Frage noch einmal, zur Übung, die Punkte Ihrer ersten Antwort bleiben; Esc hält an, und was
beantwortet wurde, bleibt erhalten.

Am Ende der Partie: ihre Punkte, eine Tabelle ihrer Fragen mit Ihren Antworten, ihren Punkten und Hinweisen, und *Die 3
verfehlten Fragen wiederholen* (so viele wie verfehlt); *Die nächste Partie* (Enter), wenn der Kurs weitere hat. Eine
Frage ohne Punkt kommt in der Wiederholung des Tages wieder (siehe [Die Wiederholung des
Tages](#die-wiederholung-des-tages)), bewertet nach ihren Punkten, wenn sie erneut gestellt wird: alle *gut*, einige
*schwer*, keine *noch einmal*. Der Fortschritt jeder Partie wird im Ordner `courses` des Profils aufbewahrt, eine Datei
pro Partie mit ihrem PGN, sodass sie auch ohne ihre Quelle fortgesetzt werden kann; nichts verlässt den Computer. Strg+K
hat *Kurse*, *Als Kurs studieren*, *Den Kurs fortsetzen: …*, *Endspiellektion: Lucena* und die anderen Lektionen, *Kurs:
…* für jedes Buch und *Kurs: eine PGN-Datei…*.

### Eine eigene Frage in der Notation
<!-- en: a-question-of-yours-in-the-notation e9fc7cb1 -->

Auf dem Brett fürs Studium bietet der Rechtsklick auf einen Zug der Partie (nicht einer Variante) *Hier eine Frage
stellen…* an, oder *Die Frage bearbeiten…*, sobald er eine hat; ebenso Strg+K. Der Zug wird zur Frage, wenn die Partie
als Kurs studiert wird. Ein Kasten unter den Zügen gibt ihre *Punkte* (zuerst 2, höchstens 99); einen *Hinweis (kostet
einen Punkt)*, vor den Stufen der Leiter gezeigt; einen *Lösungstext*, nach der Antwort anstelle des Kommentars zum Zug
gezeigt (leer, ist der Kommentar die Lösung); eine *Uhr (Sekunden)* (leer, die Uhr des Kurses, falls er eine hat).
*Behalten* (Enter) schreibt sie, *Abbrechen* (Esc) lässt den Zug, wie er war, *Die Frage entfernen* (Entf, solange kein
Feld bearbeitet wird) nimmt sie weg; Strg+Z macht jedes davon rückgängig. Ein blaues „?“ vor dem Zug markiert ihn in der
Notation.

Die Frage wird in den Kommentar des Zugs geschrieben, als `[%rs question 2 "The king is weak" time=60]`: die
Punkte, der Hinweis, dann der Lösungstext (`solution="…"`) und die Uhr, in beliebiger Reihenfolge. Ein anderes Programm
behält sie im Kommentar oder lässt sie weg; das PGN bleibt lesbar. Eine Partie mit Ihren Fragen schlägt *nur bei den
Fragen des Autors* vor, wenn sie als Kurs studiert wird (Strg+K *Als Kurs studieren · die Fragen des Autors*).

### Aufgaben
<!-- en: puzzles 51014db4 -->

Lichess veröffentlicht seine Aufgaben jeden Monat als Datenbank (database.lichess.org, CC0): 6.193.530 Aufgaben im
November 2026, jede mit ihrer Wertung, ihren Themen und, vor Zug 20, ihrer Eröffnung. RookStudio bewahrt sie auf Ihrer
Festplatte auf und gibt Ihnen daraus Aufgaben ohne Netz.

**Die Datenbank.** *Herunterladen* holt die Datei (etwa 295 MB) und liest sie, während sie ankommt, in einen Speicher
von etwa 293 MB im Profil; die Datei selbst wird nicht aufbewahrt. Ein abgebrochener Download (*Abbrechen*, das Netz,
das Programm geschlossen) geht dort weiter, wo er aufhörte: *Fortsetzen* oder *Neu beginnen*. *Eine schon
heruntergeladene Datei…* liest stattdessen `lichess_db_puzzle.csv.zst` von Ihrer Festplatte. Einmal da: *Aktualisieren*
fragt database.lichess.org nach dem Datum seiner Datei und liest eine neuere, während die aufbewahrten Aufgaben
antworten; *Aufgaben entfernen* gibt die Festplatte frei (Ihre Wertung, Ihre Ergebnisse und Ihre zu wiederholenden
Aufgaben bleiben, getrennt aufbewahrt). Außer der Anfrage nach der Datei verlässt nichts den Computer.

**Die Auswahl.** *Offline* (die Datenbank) oder *Online* (Ihr Lichess-Konto, siehe [Lichess-Aufgaben
online](#lichess-aufgaben-online)); ein Thema unter den ersten angebotenen, jedes damit, wie oft Sie es im ersten
Versuch lösen, oder unter *Alle Themen…*, das jedes Thema und jede Eröffnung mit ihren Aufgaben auflistet (tippen Sie
ein paar Buchstaben, um eines zu finden); und eine Schwierigkeit, eine der fünf von Lichess: *Sehr leicht* (600 Punkte
unter Ihrer Wertung), *Leichter* (300 darunter), *Ihre Wertung*, *Schwerer* (300 darüber), *Sehr schwer* (600 darüber).
*Start · 20 Aufgaben* (Enter) beginnt eine Serie nahe der gewählten Wertung, nie mit einer Aufgabe, die Sie schon
gesehen haben; Strg+K hat *Aufgaben: Gabel* und die anderen Themen, die sofort eine Serie starten. Die Auswahl bleibt
für das nächste Mal erhalten. *Wie* gibt eine Serie, ein Rennen (siehe [Rennen](#rennen)) oder Woodpecker-Zyklen (siehe
[Woodpecker](#woodpecker)); *Woher* *Eine Sammlung* nimmt Ihre eigenen Übungen (siehe
[Übungssammlungen](#übungssammlungen)).

**Ein Wertungsbereich.** Offline wählen Sie mit *Bereich…* die Wertung der Aufgaben selbst, unabhängig von Ihrer: zum
Beispiel 1400 bis 1600. Sein Schieberegler reicht von 400 (und darunter) bis 3000 (und darüber) in Schritten von 50
Punkten; dahinter die Aufgaben des gewählten Themas nach Wertung, Ihre Wertung gestrichelt. Ziehen Sie eine Grenze, oder
geben Sie ihr den Fokus (Tab oder ein Klick) und bewegen Sie sie mit ←/→ (50 Punkte) oder Bild↑/Bild↓ (200); Enter oder
ein Doppelklick lässt sie genau eintippen. Die Zeile darunter sagt, wie viele Aufgaben des Bereichs Sie noch nie gesehen
haben. Eine Serie nimmt sie zufällig aus dem ganzen Bereich und nie von außerhalb: Enthält er weniger als 20, ist die
Serie kürzer, und die Zeile sagt es, bevor sie beginnt. Diese Aufgaben zählen für Ihre Wertung wie die anderen. In
Strg+K startet ein nach dem Thema getippter Bereich sofort eine Serie: „Aufgaben Gabel 1400-1600“, „Aufgaben 1800-2000“.
Online kennt Lichess nur seine fünf Stufen: Ein offline gewählter Bereich fragt dort nach *Ihre Wertung* und bleibt für
die Offline-Aufgaben.

**Eine Serie** nimmt die Seite Brett ein, deren Spalte zu der der Aufgabe wird, wie beim Training der Repertoires; die
Partie auf dem Brett wartet unter den letzten Partien und kommt danach zurück. Das Brett zeigt die Stellung von Ihrer
Seite aus, den gerade gespielten Zug des Gegners in Hellgrün. Spielen Sie Ihren Zug auf dem Brett oder tippen Sie ihn
ein (seine Buchstaben, dann Enter); RookStudio spielt die Antworten des Gegners, den Rest der Lösung. Während der Frage
sind die Engine, der Baum und Ihre Notizen ausgeblendet, ebenso die Themen der Aufgabe.

- **Alt+H**: der nächste Hinweis (siehe [Hinweise, Stufe für Stufe](#hinweise-stufe-für-stufe)); nach dem Moment oder
  der Idee zählt die gelöste Aufgabe als schwer und lässt Ihre Wertung, wie sie ist; nach der Figur (ihr Feld blau
  eingekreist) oder dem Zug zählt sie als verfehlt.
- **Leertaste**: „Ich weiß es nicht“; die Lösung wird gezeigt, und die Aufgabe zählt als verfehlt.
- **Esc**: anhalten; was beantwortet wurde, bleibt erhalten.

Richtig: die Lösung in Zügen, die Änderung Ihrer Wertung und die Themen der Aufgabe; *Weiter* kommt mit Enter oder von
selbst nach einer Sekunde (die Einstellung des Trainings der Repertoires); *Hier analysieren* (Alt+A) startet die Engine
auf der Stellung; *Die Partie auf lichess.org* öffnet die Partie, aus der die Aufgabe stammt. Jeder Zug, der mattsetzt,
ist richtig, wie auf Lichess. Falsch: Ihr Zug in Orange und der erste Zug der Lösung als grüner Pfeil; *Noch einmal*
(Enter) spielt sie erneut, ohne erneut zu zählen; *Die Lösung Zug für Zug* (→) spielt sie Zug für Zug; *Weiter* geht
weiter.

Am Ende: die im ersten Versuch gelösten Aufgaben, die verfehlten, die Änderung Ihrer Wertung und die verfehlten Aufgaben
(ein Klick zeigt die Stellung mit der Lösung); *Die 3 jetzt wiederholen* (so viele wie verfehlt) fragt sie erneut ab,
ohne zu zählen, *Zurück zur Seite Training* verlässt die Serie.

**Ihre Wertung** ist die eigene von RookStudio, mit Glicko-2 berechnet, wie Lichess seine Aufgabenwertungen berechnet:
Eine im ersten Versuch ohne Hinweis gelöste Aufgabe ist gegen die Wertung der Aufgabe gewonnen; nach dem Moment oder der
Idee eines Hinweises gelöst, lässt sie die Wertung, wie sie ist. Sie beginnt bei Ihrer Lichess-Aufgabenwertung, wenn Ihr
Konto verknüpft ist, sonst bei 1500, und bewegt sich schnell, solange sie neu ist; Ergebnisse von Offline-Aufgaben
können nicht an Lichess zurückgehen. *Ihre Aufgaben*, die letzte Karte des Teils Aufgaben, zeigt, wie Sie über einen
Zeitraum abschneiden (siehe [Ihre Aufgaben](#ihre-aufgaben)).

Eine verfehlte Aufgabe wird zu einer Karte der Wiederholung des Tages: Sie kommt morgen wieder, dann in größeren
Abständen, je öfter Sie sie lösen; erneut verfehlt, später in derselben Serie, dann am nächsten Tag. All das wird im
Ordner `puzzles` des Profils aufbewahrt (`rating.json`, `results.jsonl` mit einer Zeile pro Aufgabe, `review.json`), die
Datenbank in `lichess-puzzles`.

### Lichess-Aufgaben online
<!-- en: lichess-puzzles-online 299a9a40 -->

*Online* gibt Aufgaben von Ihrem Lichess-Konto: Aufgaben, die Sie nie gesehen haben, auf Ihrer Lichess-Wertung, deren
Ergebnisse an Lichess zurückgehen. Es braucht Ihr verknüpftes Konto (siehe [Ihr Konto
verknüpfen](#ihr-konto-verknüpfen)); beim ersten Mal verlangt Lichess zwei weitere Berechtigungen, *puzzle:read* und
*puzzle:write*: *Auf Lichess erlauben…* öffnet seine Seite, Ihr Konto bleibt währenddessen verknüpft, und das Token, das
sie ersetzt, wird widerrufen.

*Ein Paket holen · 50 Aufgaben* fragt Lichess nach fünfzig Aufgaben zum gewählten Thema und in der gewählten
Schwierigkeit. Das Paket wird auf Ihrer Festplatte aufbewahrt: Es wird auch offline gelöst, in beliebig vielen Serien
(*Fortsetzen · noch N*). *Gewertet* oder *Ungewertet, zum Ausprobieren* wird mit jeder Antwort gesendet; eine nach dem
Moment oder der Idee eines Hinweises gelöste Aufgabe geht ungewertet. Am Ende des Pakets gehen seine Antworten in einer
Anfrage an Lichess; dann bewegt sich Ihre Lichess-Wertung, und die Seite sagt, wann die letzten Antworten angenommen
wurden. Lichess bittet Programme, seine Sammlung nicht über diese Anfragen herunterzuladen: Dafür gibt es die Datenbank.

**Mehrere Themen.** Jedes Thema behält sein eigenes Paket, höchstens zehn: Wählen Sie ein anderes Thema und holen Sie
sein Paket, die anderen warten auf Sie. *Ihre Pakete* führt sie auf, jedes mit dem Stand, *Fortsetzen* und *N Antworten
senden*, das nicht auf das Ende des Pakets wartet: Ihre Wertung bewegt sich dann, und das Paket geht weiter. Auf ein
fertiges Paket folgt nicht von selbst ein weiteres: *Ein weiteres Paket holen* fragt danach. Das Kreuz (oder Entf) gibt
ein Paket nach Bestätigung auf; seine Antworten werden zuerst gesendet. In Ctrl+K nimmt „Lichess-Aufgaben: Gabel“ das
Paket dieses Themas wieder auf, und „Meine Antworten an Lichess senden“ sendet die aller Pakete.

Kann Lichess die Antworten nicht annehmen, bleiben sie auf der Festplatte, und es wird gesagt, was zu tun ist: zu viele
Anfragen (429), eine Minute später von selbst erneut gesendet, auch wenn RookStudio inzwischen geschlossen wurde; das
Netz weg, eine Minute später erneut gesendet; das Token abgelehnt, gesendet, sobald das Konto erneut verknüpft ist.
*Jetzt erneut versuchen* wartet nicht. Was den Computer verlässt: die Anfrage nach dem Paket (sein Thema oder seine
Eröffnung, seine Schwierigkeit), dann die ID jeder Aufgabe mit richtig oder falsch, gewertet oder nicht.

### Ihre Aufgaben
<!-- en: your-puzzles ccf626dc -->

Die letzte Karte des Teils Aufgaben zeigt, wie Sie bei Aufgaben abschneiden, aus Ihren im Profil gespeicherten
Antworten, auf Ihrem Rechner berechnet: Nichts verlässt ihn.

- **Der Zeitraum**: *Heute* (seit 4 Uhr morgens, wenn der Trainingstag beginnt), *7 Tage*, *30 Tage*, *90 Tage* oder
  *Gesamt*; zuerst 30 Tage, Ihre Wahl bleibt gespeichert.
- **Die Zahlen**: die gespielten Aufgaben; der Anteil im ersten Versuch richtig; die Performance, die Wertung, bei der
  diese Antworten gegen die Wertungen der Aufgaben zu erwarten waren, wie eine Turnier-Performance, gegenüber Ihrer
  Wertung angegeben (keine unter 5 Aufgaben; alles richtig oder alles falsch: 400 über der schwersten oder unter der
  leichtesten); Ihre Wertung, ihre Änderung und ihre Kurve über den Zeitraum; die Aufgaben der Wiederholung des Tages,
  die ein Klick öffnet.
- **Zu üben, Stärken**: die Themen mit 5 oder mehr Aufgaben im Zeitraum, nach ihrer Performance geordnet. Unter Ihrer
  Wertung, die niedrigste zuerst, sind sie zu üben; darüber, die höchste zuerst, Ihre Stärken; je fünf. Jeder Balken
  reicht von Ihrer Wertung, der Mittellinie, bis zur Performance des Themas, 300 Punkte an seinen Enden. Themen, die
  Länge, Bewertung oder Herkunft einer Aufgabe angeben (*Kurze Aufgabe*, *Vernichtend*, *Meisterpartien*…), werden nicht
  geordnet. Ein Klick auf ein Thema wählt es im Block darüber für Ihre nächste Serie, Schwierigkeit und Art bleiben;
  Enter startet sie. *Nach Eröffnung* ordnet die Eröffnungsfamilien ebenso; eine nach dem 20. Zug genommene Aufgabe hat
  keine.
- **Alle Themen**: jedes Thema des Zeitraums in einer Tabelle, sortiert durch einen Klick auf eine Spalte; grau jene mit
  weniger als 5 Aufgaben.
- **Die Aufgaben des Zeitraums**: die neuesten zuerst, auf Wunsch *Nur verfehlte*, 50 auf einmal. Ein Klick auf eine
  zeigt ihre Stellung, Ihren Zug in Orange, wenn Sie sie verfehlt haben, die Lösung in Grün. *Noch einmal spielen, ohne
  zu zählen* (Enter auf der gezeigten Zeile) stellt sie auf dem Brett, Ihre Wertung und diese Zahlen bleiben, wie sie
  sind; *Hier analysieren* öffnet sie auf dem Brett mit der Engine; *Die Partie auf lichess.org* öffnet die Partie, aus
  der sie stammt.

Was zählt: die Aufgaben einer Offline-Serie und der hier gelösten Lichess-Pakete, im ersten Versuch ohne Hinweis
richtig, so wie Ihre Wertung sie zählt. Die Wiederholung des Tages stellt schon gesehene Aufgaben, und Rennen,
Woodpecker-Zyklen und Sammlungen haben eigene Zahlen: Keines davon ist in dieser Karte.

Jede Antwort behält jetzt ihre Aufgabe (ihre Stellung, ihre Züge, ihre Eröffnung). Die früher gespeicherten, die keine
haben, finden ihre einmal in der Datenbank, im Hintergrund, wenn die Karte sie braucht (nach Eröffnung oder in der Liste
der Aufgaben des Zeitraums): Eine Zeile zeigt den Fortschritt, *Abbrechen* hält die Suche an. Ohne die Datenbank auf der
Festplatte bleiben sie ohne Eröffnung und Stellung. Was gefunden wurde, wird in der Datei `puzzles/past.json` des
Profils gespeichert.

*Ihr Dashboard auf lichess.org* öffnet, wenn Ihr Konto verknüpft ist, die eigene Seite von Lichess in Ihrem Browser, für
die dort gelösten Aufgaben; RookStudio sendet nichts. In Strg+K zeigt *Aufgaben: Ihre Zahlen* die Karte, und *Aufgaben:
Ihr schwächstes Thema* startet eine Serie des Themas, das am weitesten unter Ihrer Wertung liegt.

### Rennen
<!-- en: races 5ed5a248 -->

*Wie* im Teil Aufgaben gibt neben *Eine Serie* drei Rennen, auf der Offline-Datenbank oder auf einer Sammlung. Ihre
Wertung bleibt, wie sie ist: Tempo ist nicht Stärke.

- **Gegen die Uhr**: 3 oder 5 Minuten; fünf richtige in Folge bringen 5 Sekunden, ein Fehler kostet 10, und die nächste
  Aufgabe kommt. Anderswo: Puzzle Storm oder ein Puzzle Rush mit Zeit.
- **Fehlerfrei**: ohne Uhr, bis zum ersten Fehler; eine Aufgabe darf übersprungen werden (Leertaste). Anderswo: Puzzle
  Streak.
- **Drei Fehler**: Der dritte Fehler beendet es, ohne Uhr oder mit 3 oder 5 Minuten. Anderswo: Survival von Puzzle
  Rush.

Die Aufgaben werden eine nach der anderen schwerer: die erste 400 Punkte unter Ihrer Wertung, dann jede 30 höher, nie
zweimal dieselbe in einem Rennen, die im vergangenen Monat gesehenen zuletzt. Ein Rennen läuft auf der Seite Brett: Die
nächste Aufgabe kommt sofort, ohne Hinweis und ohne *Ich weiß es nicht*, die Engine, der Baum und Ihre Notizen schweigen
bis zum Ende; zweimal Esc hält es an (nach dem ersten läuft die Uhr weiter). Am Ende: Ihre Punktzahl gegen den Rekord
des Modus, der Uhr und des Themas (die von heute und dieser Woche daneben), die verfehlten Aufgaben, die schwerste
gelöste, die Zeit pro Aufgabe und jede Aufgabe der Reihe nach (ein Klick zeigt ihre Stellung und ihre Lösung); *Noch
eins* (Enter), *Die 4 jetzt wiederholen*, *Zurück zur Seite Training*. Eine verfehlte Aufgabe kommt in die Wiederholung
des Tages; die vom Ende der Zeit abgeschnittene nicht. Strg+K hat *Rennen: gegen die Uhr, 3 min* und die anderen. Die
Rennen werden in der Datei `puzzles/races.jsonl` des Profils aufbewahrt.

### Berechnung
<!-- en: calculation ca423fcb -->

Der Teil **Berechnung** fragt nach ganzen Varianten, wo die Aufgaben nach dem ersten Zug fragen: nach den Zügen, die Sie
in Betracht ziehen würden, Ihren Kandidaten, dann nach jedem bis zu seinem Ende berechnet, die Züge beider Seiten
getippt, ohne die Figuren zu bewegen, und wie Sie die Stellung dort beurteilen; die Analyse-Engine prüft am Ende alles.

**Die Auswahl.** *Aus*: *Lichess-Aufgaben mit 3 Zügen oder mehr* (die Aufgaben der Datenbank auf Ihrer Festplatte, deren
Lösung für Sie 3 Züge oder mehr hat, der Lichess-Themen *long* und *veryLong*, nahe Ihrer Aufgabenwertung, nie eine
schon versuchte), *eine Sammlung* (siehe [Übungssammlungen](#übungssammlungen)) oder *Ihre Fehler* (siehe [Ihre Fehler
als Übungen](#ihre-fehler-als-übungen)); ohne die Datenbank sagt der Teil, dass ihr Download im Teil Aufgaben ist.
*Wie*: *nur die Kandidaten*, *die Kandidaten, dann die Varianten* (vorgeschlagen) oder *eine Blindvariante*, eine
Variante von Anfang an ohne die Kandidaten. *Start* (Enter). *Ihre Übungen* zählt die versuchten, die gelösten und die
Punkte und listet die letzten sechs auf. Strg+K hat *Berechnung*, *Eine Berechnungsübung* und *Eine Blindvariante*.

**Eine Übung** nimmt die Seite Brett ein, ihre Schritte oben in der Spalte genannt. Das Brett zeigt die Stellung, der
letzte Zug des Gegners darüber genannt; es nimmt keinen Zug an, und die Engine, der Baum und Ihre Notizen sind bis zum
Urteil ausgeblendet.

1. *Welche Züge würden Sie in Betracht ziehen?* Tippen Sie jeden Kandidaten (sein erster Buchstabe öffnet das Zugfeld,
   in den Buchstaben Ihrer Notation oder in englischen), Enter nach jedem, höchstens fünf; ein Klick auf einen
   Kandidaten entfernt ihn, die Rücktaste entfernt den letzten. *Meine Kandidaten stehen fest* (Strg+Enter).
2. *Berechnen Sie jeden Kandidaten bis zu seinem Ende*: ein Feld für jeden, die ganze Variante, die Züge beider Seiten
   nacheinander, ihre Nummern freiwillig, der Kandidat an ihrem Anfang erneut getippt oder nicht. Tab und Umschalt+Tab
   gehen von einer Variante zur nächsten (auch Enter); ↑ und ↓ in einem Feld wählen das Urteil an ihrem Ende, *Matt*,
   *Weiß gewinnt*, *ausgeglichen* oder *Weiß verliert* (die von Schwarz, wenn Sie Schwarz spielen), und eine Variante,
   die auf `#` endet, sagt *Matt* von selbst. Ein Zug, der nicht gespielt werden kann, wird an seiner Stelle genannt
   (*34.Ne2 kann hier nicht gespielt werden*, oder welche Figur, wenn zwei es können) und hält die Prüfung zurück; Esc
   verlässt ein Feld, sein Text bleibt erhalten, und hält außerhalb eines Feldes die Übung an. Das Brett bewegt sich
   nicht: Umschalt allein gehalten zeigt die Stellung am Ende der Variante im Fokus, solange es gehalten wird, ein
   kurzes Tippen zeigt sie zwei Sekunden lang, ebenso *Das Ende der Variante zeigen · Umschalt*; das Umschalt eines
   Großbuchstabens tut nichts. *Prüfen* (Strg+Enter); *Zurück zu den Kandidaten*.
3. *Das Urteil*. Während die Engine prüft, sagt ein Balken, wie weit sie ist (*7 Stellungen von 10 · noch etwa 3 s*);
   Esc kehrt zu den Varianten zurück. Dann: die Kandidaten, wie viele der guten Züge Sie gefunden haben und ob der beste
   darunter ist, die anderen mit dem, was sie verlieren; jede Variante mit ihrem Titel in Farbe (*richtig bis zum Ende*,
   *Ihre Variante bricht bei … ab*, *richtig, aber nicht Ihr Urteil*) und ihren Punkten; wo sie abbrach, der bessere Zug
   der Engine und ihre Variante (*Weiß schlägt nicht: …*); ihr Ende und das Urteil der Engine gegenüber Ihrem (*Sie
   dachten: Schwarz gewinnt.*). *Aufs Brett* zeigt die Stellung, in der eine Variante abgewogen wurde, *Die Variante der
   Engine* spielt die der Engine; ← und → gehen durch sie, Pos1 kehrt zur Übung zurück. *Eine andere Übung* (Enter),
   *Zurück zur Seite Training* (Esc).

Mit *nur die Kandidaten* entfallen die Varianten; mit *eine Blindvariante* wird die eine Variante von Anfang an getippt,
ihr erster Zug als Kandidat abgewogen.

**Der Richter** ist die Analyse-Engine, auf einem Thread, in einem eigenen Prozess: zwei Sekunden und fünf Linien auf
der Stellung der Übung, während Sie die Kandidaten tippen, dann etwa eine Sekunde pro Stellung. Sobald eine Weile nichts
getippt wurde, durchsucht sie im Voraus die Stellungen, die Ihre Varianten brauchen werden, und sagt vor dem Urteil
nichts. Ein guter Zug liegt innerhalb von 0,3 Bauern vom besten; wenn der beste mattsetzt, ein Zug, der ebenfalls
mattsetzt. Eine Variante wird Zug für Zug verfolgt, Ihre Züge gut und die des Gegners die beste Verteidigung (innerhalb
von 0,3 Bauern vom besten der Engine; wenn der beste einen Gewinn von 2 Bauern oder mehr hält, jede Antwort, die einen
Gewinn hält; wenn mattgesetzt, eine Verteidigung, die ebenso lange hält), bis zu ihrem ersten Zug, der es nicht ist. Ihr
Urteil wird am Ende der Variante abgewogen oder dort, wo sie abbrach: *Matt* braucht ein Matt; *gewinnt* ein Matt oder
+1,00 und mehr; *ausgeglichen* innerhalb von 2 Bauern und kein Matt; *verliert* ein Matt gegen Sie oder −1,00 und
weniger. Die Bewertungen sind die der Seite, die Sie spielen.

**Die Punkte**: 1 für einen unter den Kandidaten gefundenen guten Zug, 1 mehr für den besten (der erste Zug einer
Blindvariante: höchstens 2); für jede Variante 1 pro richtigem Zug, höchstens 3, alle 3 für eine bis zu einem Matt oder
Patt richtige Variante, und nur, wenn ihr Urteil stimmt. Ein Hinweis (Alt+H, während der Kandidaten oder einer
Blindvariante) gibt nur den Moment und die Idee, nie die Figur oder den Zug, und zieht einen Punkt von der Summe ab.
Eine Übung mit weniger als der Hälfte ihrer Punkte ist verfehlt: Sie kommt ab dem nächsten Tag in der Wiederholung des
Tages wieder, wieder als Berechnung (siehe [Die Wiederholung des Tages](#die-wiederholung-des-tages)), bewertet mit
*noch einmal*, wenn erneut verfehlt, *schwer* mit einem Hinweis oder unter drei Vierteln ihrer Punkte, sonst *gut*. Jede
beantwortete Übung ist eine Zeile von `calculation/results.jsonl` im Profil, die Karten der verfehlten stehen in
`calculation/cards.json`; nichts verlässt den Computer.

### Übungssammlungen
<!-- en: collections-of-exercises 810ebe55 -->

Der Teil **Sammlungen** bewahrt Ihre eigenen Übungen auf. *Übungen importieren…* (Strg+O, eine auf die Seite Training
gezogene Datei oder Strg+K *Übungen importieren…*) liest eine Datei im Hintergrund, mit *Abbrechen*:

- EPD: die Stellung und bm (der zu findende Zug, oder mehrere) oder am (der zu vermeidende Zug); id und c0 geben den
  Namen und den Kommentar;
- PGN: jede Partie eine Übung, ihr FEN ihre Stellung, ihre Züge die Lösung (RookStudio spielt die des Gegners), eine
  Variante ein weiterer zugelassener Zug;
- eine FEN-Liste (.txt, eine pro Zeile): keine Lösung, die Engine urteilt.

Bevor etwas aufbewahrt wird, sagt der Import, was er gelesen hat, und die Zeilen, die er ausgelassen hat, mit ihrer
Nummer und dem Grund (ein illegales bm, ein fehlender König): Korrigieren Sie sie in der Datei und importieren Sie sie
erneut, dann kommen nur die neuen Stellungen hinzu. *Verfehlte kommen in die Wiederholung* schickt die verfehlten
Übungen in die Wiederholung des Tages; es ist anfangs nicht angehakt, passend für eine Testsuite (anfangs angehakt für
die einer Datenbank entnommenen Übungen, siehe [Übungen aus einer Datenbank](#übungen-aus-einer-datenbank)). Die Liste
gibt die Übungen, Ergebnisse und Karten jeder Sammlung; ihr Menü ⋯ öffnet sie, löst sie, benennt sie um (F2), exportiert
sie als EPD oder PGN, setzt ihre Ergebnisse zurück oder löscht sie (Entf): Eine Leiste sagt, was verschwindet, und
Strg+Z holt es zurück.

**Die Seite einer Sammlung** (Enter auf ihr, ein Doppelklick oder *Öffnen* in ihrem Menü ⋯) listet ihre Übungen in einer
Tabelle mit sechs Spalten: *Partie* (ihre Nummer in ihrer Datenbank; ein Klick öffnet die Partie auf der Seite Brett
beim Zug der Übung), *Der Zug*, der zu finden ist, *Er…* (*gewinnt klar* oder *rettet die Partie*), *Der beste · der
nächste* (die zwei Bewertungen und der nächste Zug), *In der Partie* (*gefunden*, oder *verfehlt:* und der Zug, den der
Spieler gewählt hat) und *Themen*, als Chips. Darüber: die Zahl (*931 Übungen, die Suche läuft weiter*, solange ihre
Suche läuft), *Lösen · Enter*, *Nur die verfehlten* (die der Spieler in der Partie verfehlt hat: Die Tabelle und *Lösen*
nehmen nur sie) und *Exportieren…*: EPD schreibt jeden zu findenden Zug als bm und die Schlüssel der Themen in c0 (in c1
nach einem Kommentar); PGN schreibt jede Partie bis zur Stellung aus ihrer Datenbank, den dort gespielten Zug und die
Lösung als seine Variante (die Stellung allein, wenn die Datenbank nicht mehr da ist). Esc oder *‹ Sammlungen* kehrt zur
Liste zurück.

Eine Sammlung wird im Teil Aufgaben gelöst: *Woher* *Eine Sammlung*, dann *Wie*: eine Serie von 20 in ihrer Reihenfolge,
ab dort, wo sie aufhörte, oder ein Rennen, ihre Übungen gemischt. Eine niedergeschriebene Lösung entscheidet; ohne sie,
und bei am, urteilt die Analyse-Engine: 2 Sekunden auf der Stellung, 2 nach Ihrem Zug, richtig innerhalb von 0,3 Bauern
vom besten (0,5 bei am), wie bei Ihren Fehlern. Ein Rennen mit Uhr lässt die Übungen aus, die die Engine beurteilt. Ein
Hinweis kostet wie bei den Aufgaben (siehe [Hinweise, Stufe für Stufe](#hinweise-stufe-für-stufe)): Nach dem Moment oder
der Idee ist eine gelöste Übung in den Ergebnissen der Sammlung nicht mehr im ersten Versuch richtig; nach der Figur
oder dem Zug ist sie verfehlt. Sammlungen lassen Ihre Wertung in Ruhe. Aufbewahrt werden sie im Ordner
`puzzles/collections` des Profils.

### Übungen aus einer Datenbank
<!-- en: exercises-from-a-database a8514eca -->

Jede Ihrer Datenbanken enthält Übungen: Stellungen ihrer Partien, in denen ein Zug gewinnt oder die Partie rettet, von
der Engine im Hintergrund gefunden und in einer Sammlung zusammengetragen (siehe [Übungssammlungen](#übungssammlungen)).
*Übungen entnehmen…*, in der Leiste der Partieliste neben *Bericht*, auf der eigenen Seite der Datenbank oder in Strg+K
auf der Seite Datenbanken, öffnet einen Bereich unter der Liste, die Ihnen währenddessen bleibt. Er nimmt die in der
Liste gewählten Partien, sonst die des Filters, sonst alle Partien der Datenbank (*Übungen entnehmen · die 1.240 Partien
des Filters*). Eine ohne Kopie gelesene Datenbank hat keine: Importieren Sie ihre Partien zuerst in eine. Esc schließt
den Bereich.

- **Welche**: *Ein Zug gewinnt klar*: der beste Zug +2 oder mehr, der nächste höchstens +0,5, direkt nach einem Fehler
  des Gegners, der 2 Bauern oder mehr hergab (der beste der Seite am Zug jetzt, gegenüber ihrer Sicht der Stellung vor
  dem Zug des Gegners). *Ein Zug rettet die Partie*: der beste −0,5 oder mehr, der nächste höchstens −2, kein Fehler
  nötig. Ein Zug, der ohne einen Fehler direkt davor gewinnt, ist keines von beiden, auch wenn jeder andere Zug
  verliert: Er setzt fort, was vorher gewonnen wurde. Ausgelassen: ein Zurückschlagen auf dem Feld, das der Zug des
  Gegners gerade genommen hat, und eine Flucht aus dem Schach mit drei legalen Zügen oder weniger.
- **In den Partien**: ab Zug 10, *beide Seiten* oder *die Seite Ihrer Namen* (siehe [Ihre Namen](#ihre-namen)).
- **Engine**: die Analyse-Engine mit den Optionen ihrer Bibliothek, in Prozessen mit je einem Thread, einem Hash von 64
  MB, eingeschaltetem Analysemodus und einer neuen Partie für jede Partie. Jede Stellung wird mit 100.000 Knoten und
  zwei Linien vorausgewählt; die, die die Vorauswahl behält, werden mit 1.000.000 Knoten bestätigt, wieder mit zwei
  Linien. Ihre Threads werden aus dem Anteil des Computers gewählt: Die Turniere, die Seite Brett, ein Lichess-Bot, die
  Analyseprojekte und die Suchen nach Neuerungen behalten zuerst ihre Kerne, die Suche nimmt, was sie übrig lassen, und
  ein Prozess wartet, solange es keinen gibt.
- **Was es braucht**: eine Schätzung nach RookStudios eigener Messung, 2,8 s pro Partie auf einem Thread und etwa 90
  Übungen für 100 Partien (54 Gewinne und 36 Rettungen auf den ersten 100 Partien der Lichess-Datenbank vom Januar
  2013); die Zeit gilt für die gewählten Threads. Mit der Seite Ihrer Namen allein zählen nur Ihre Partien, und es gibt
  halb so viele Übungen.
- **Das Ergebnis**: eine Sammlung, nach der Datenbank und den Partien benannt (*Übungen · Lichess, January 2013 · Elo
  1800*: die Wörter des Filters, oder wie viele Partien gewählt wurden), gefüllt, während die Suche läuft. Ihre Übungen
  werden gelöst wie die der anderen Sammlungen, der Zug der Engine ist der zu findende; ihre verfehlten kommen in die
  Wiederholung des Tages (*Verfehlte kommen in die Wiederholung*, anfangs angehakt).

*Starten, im Hintergrund* (Enter) beginnt die Suche. Ihre Karte nimmt dann den Platz des Bereichs ein: *Die Suche nach
Übungen läuft* (oder *ist pausiert*, *wartet, während das Brett analysiert*, *wartet: Eine Partie wird live gespielt*,
*wartet auf einen freien Kern*), ein Balken, die erledigten Partien, die gefundenen Übungen und die verbleibende Zeit
(*1.240 Partien von 17.018 · 931 Übungen · noch etwa 1 h 55 min*, nach ihrem eigenen Tempo, sobald ein paar Partien
erledigt sind), *Pause* (dann *Fortsetzen*), *Abbrechen (was gefunden ist, bleibt)*, *Die schon gefundenen lösen* und
*Die Sammlung*. *Laufend* auf der Startseite hat ihre Zeile, ein Klick führt zurück zur Karte, mit *Abbrechen*; Strg+K
hat *Die Suche nach Übungen: pausieren* (oder *fortsetzen*), *Die Suche nach Übungen: abbrechen* und *Die Suche nach
Übungen: die schon gefundenen lösen*.

Die Suche wartet, während die Seite Brett analysiert (die Analyse oder die einer Partie) und während eine Ihrer Partien
auf Lichess die Hilfsmittel sperrt (siehe [Fairplay](#fairplay)); pausiert, gibt sie ihre Engines frei. Es läuft immer
nur eine Suche: Der Bereich einer anderen Datenbank sagt, welche läuft, mit *Ihre Sammlung* und *Sie abbrechen (was
gefunden ist, bleibt)*. Das Schließen von RookStudio hält sie an, und sie geht beim nächsten Start dort weiter, wo sie
war, eine angefangene Partie erneut durchgegangen, nichts doppelt gefunden; ihr Zustand wird in `exercise-hunt.json` im
Profil aufbewahrt. Eine Engine, die versagt, pausiert sie, mit dem Grund; das Löschen ihrer Sammlung hält sie an. Am
Ende sagt eine Meldung, wie viele Übungen gefunden wurden und wo, und das Log bewahrt die Zahlen nach jedem Filter auf:
die durchsuchten Partien und Stellungen, die, in denen ein Zug entscheidet, die ohne das Zurückschlagen und die
erzwungenen Fluchten verbleibenden, die für die Bestätigung behaltenen, die Übungen (Gewinne und Rettungen) und die in
der Partie verfehlten, und die Zeit der Engine.

Jede Übung behält ihre Partie (ihre Datenbank, ihre Nummer, den Zug, die Spieler, Veranstaltung, Datum und Ergebnis),
was ihr Zug bewirkt, die Bewertung des besten Zugs und die des nächsten mit diesem Zug, den in der Partie gespielten
Zug, die Variante der Engine und höchstens vier Themen, aus den Fakten des Kommentars zum besten Zug und seiner
Variante: die Aufgabenthemen von Lichess, wo eines passt (*Gabel*, *Fesselung*, *Hängende Figur*, *Matt in 2*…), und
einige eigene von RookStudio (*Schachgebot*, *Dame gewonnen*, *Mattdrohung*…), ein Schach zuerst. Nichts verlässt den
Computer.

### Woodpecker
<!-- en: woodpecker b20c5e45 -->

*Wie* *Woodpecker* löst einen festen Satz in Zyklen, jeder mit der halben Zeit des vorigen als Ziel (die Methode von
Axel Smith und Hans Tikkanen, *The Woodpecker Method*). *Ein neuer Satz…* stellt ihn einmal zusammen: Aufgaben der
Datenbank nach Themen, Wertungen (vorgeschlagen: Ihre Wertung minus 200 bis plus 100) und Größe (50 bis 500,
vorgeschlagen 100), nie gesehene zuerst; oder eine Sammlung, ganz oder ihre ersten Übungen. Es ist immer nur ein Satz in
Arbeit.

Der erste Zyklus hat kein Ziel: Er misst. Jeder Zyklus mischt die Reihenfolge; seine Uhr zählt die Zeit für die
Aufgaben, nicht die Pausen: Esc pausiert ihn, und die Zeile der Startseite oder der Teil Aufgaben setzt ihn dort fort,
wo er aufhörte. Eine verfehlte Aufgabe zeigt ihre Lösung und kommt im nächsten Zyklus wieder; sie kommt nicht in die
Wiederholung des Tages. Alt+H gibt die Hinweise (siehe [Hinweise, Stufe für Stufe](#hinweise-stufe-für-stufe)): Ihr
Moment und ihre Idee lassen eine Aufgabe im Zyklus richtig, ihre Figur und ihr Zug machen sie zu einer verfehlten. Am
Ende eines Zyklus: die Zeiten und richtigen Antworten der Zyklen und das nächste Ziel (die Hälfte des letzten, nie unter
10 Sekunden pro Aufgabe) nach zwei Tagen Pause, vorgeschlagen und nie vorgeschrieben; die Startseite sagt, wann der
nächste Zyklus bereit ist. Ein Zyklus, der sein Ziel mit 95 % richtig hält, schließt den Satz ab. Die Sätze warten mit
ihren Zyklen im Teil Sammlungen: *Fortsetzen*, *Neu starten* (ein neuer Zyklus 1), *Löschen…* (Strg+Z holt ihn zurück).
Ihre Wertung bleibt, wie sie ist. Die Sätze werden im Ordner `puzzles/woodpecker` des Profils aufbewahrt.

### Ihre Fehler als Übungen
<!-- en: your-mistakes-as-exercises 9d3a8305 -->

Die Fehler Ihrer eigenen Partien kommen als Übungen zurück: die Stellung vor Ihrem Zug, um Besseres zu finden. Ihre
Partien sind die, in denen Sie unter einem Ihrer Namen spielen (siehe [Ihre Namen](#ihre-namen)), in Ihren Datenbanken.
Jede von ihnen, die eine Auswertung hat (siehe [Die Auswertung einer Partie](#die-auswertung-einer-partie)), liefert die
Züge Ihrer Seite, die die Auswertung mit **?** und **??** markiert hat, wo ein besserer Zug klar ist: Die Auswertung hat
die Stellung tief genug durchsucht, um ihren besten Zug zu nennen (mindestens ihr dritter Durchgang), und die Partie war
nicht ohnehin entschieden (der beste Zug der Auswertung hält Sie in der Partie; Ihr Zug hat keinen Gewinn gehalten).
Ungenauigkeiten (?!) werden ausgelassen: Diese haben selten eine einzige gute Antwort.

Der Teil **Meine Fehler** zählt die Übungen und die Partien, aus denen sie stammen, die heute fälligen, die neuen und
die, die Sie können, später fällig. Die Arten stammen aus *Woran zu arbeiten ist* jeder Auswertung: Gabeln, hängen
gelassene Figuren, Turmendspiele…; ein Chip für jede beschränkt die Liste und die Sitzung auf diese Art, *Alle Arten*
nimmt sie alle. Die Liste nennt für jede Übung die Partie, wo und wann sie gespielt wurde, Ihren Zug und den der
Auswertung und wann sie wiederkommt. *Start · N Übungen* (Enter) fragt die fälligen ab, dann die neuen von heute (so
viele pro Tag wie die neuen Stellungen der Repertoires).

Ihre letzten Partien ohne Auswertung werden unter der Liste genannt: *Auswerten · im Hintergrund* wertet sie
nacheinander aus, so wie die Seite Brett eine Partie auswertet (ihre Engine, ihre Einstellungen, die neben einem Turnier
übrig gelassenen Prozesse), jede Auswertung mit ihrer Partie aufbewahrt; ihre Übungen kommen Partie für Partie. Der
Fortschritt, die verbleibende Zeit und *Abbrechen* erscheinen währenddessen; die Auswertungen warten, solange die Seite
Brett analysiert.

**Eine Übung** nimmt die Seite Brett ein, deren Spalte zu der der Übung wird, wie beim Training der Repertoires: die
Partie bis zur Stellung, von Ihrer Seite aus, der letzte Zug des Gegners in Hellgrün; unter dem Brett, wann sie gespielt
wurde und was Sie damals gespielt haben. Spielen Sie Ihren Zug auf dem Brett oder tippen Sie ihn ein. Der beste Zug der
Auswertung ist sofort richtig; jeder andere Zug wird von der Engine der Auswertung mit den Einstellungen der Auswertung
durchsucht (ein Thread, ihre Knotenzahl, ab einer leeren Tabelle), und er ist richtig, wenn er höchstens 0,3 Bauern
gegenüber dem besten der Auswertung verliert oder einen Gewinn hält, den die Auswertung nicht markieren würde. Die
Engine, der Baum und Ihre Notizen sind während der Frage ausgeblendet.

- **Alt+H**: der nächste Hinweis (siehe [Hinweise, Stufe für Stufe](#hinweise-stufe-für-stufe)): der Moment (was Ihr Zug
  in der Partie gekostet hat), die Idee, die Figur blau eingekreist, der Zug.
- **Leertaste**: „Ich weiß es nicht“; der Zug der Auswertung wird gezeigt.
- **Esc**: anhalten; was beantwortet wurde, bleibt erhalten.

Jede Antwort wird von selbst bewertet, wie eine Stellung eines Repertoires: im ersten Versuch richtig, *gut*; richtig
nach dem Moment, der Idee oder der Figur eines Hinweises oder nach mehr als 20 Sekunden, *schwer*; richtig, nachdem der
Zug gezeigt wurde, oder falsch, *noch einmal*. Richtig: die Variante der Auswertung und die Ihrer Partie, was die
Auswertung über Ihren Zug sagte und wann die Übung wiederkommt; *Die Partie bei diesem Zug öffnen* öffnet sie auf der
Seite Brett. Falsch: Ihr Zug in Orange, der Zug der Auswertung als grüner Pfeil und was die Engine nach Ihrem fand;
*Noch einmal* (Enter) spielt sie erneut, ohne erneut zu zählen; eine verfehlte Übung kommt ein paar Übungen später
wieder, dann am nächsten Tag.

Die fälligen Übungen zählen zur Wiederholung des Tages (siehe [Die Wiederholung des
Tages](#die-wiederholung-des-tages)), *Nur meine Fehler* wiederholt sie allein; Strg+K hat *Meine Fehler wiederholen*
und *Übungen aus meinen Fehlern*. Eine Stellung, die Ihr Repertoire trainiert, wird hier nicht übernommen: Sie wird auf
der Seite Eröffnungen trainiert. Eine aus ihrer Datenbank entfernte Partie nimmt ihre Übungen mit. Die Übungen und ihre
Karten werden im Ordner `mistakes` des Profils aufbewahrt (`exercises.json` und `answers.jsonl`, eine Zeile pro
Antwort); Ihre Partien ändern sich nicht, und nichts verlässt den Computer. Was Ihre Partien sagen, ordnet auch die
Themen der Aufgaben: Die Arten Ihrer Fehler des letzten Monats kommen unter ihnen zuerst, unter den Chips genannt.

### Ihre Namen
<!-- en: your-names 439f57d6 -->

*Einstellungen › Ihre Namen* (oder der Teil *Meine Fehler*, solange es keinen Namen gibt) listet die Namen auf, unter
denen Sie spielen, so wie Ihre Datenbanken sie schreiben: Eine Partie, in der einer von ihnen spielt, ist Ihre. Ein Name
passt über seine ganzen Wörter, Groß- und Kleinschreibung und Akzente außer Acht gelassen: *Tester* ist *Tester, Sam*
und *TESTER, S.*, *Sam Tester* ist *Tester, Sam*, aber *Test* ist niemand. Klicken Sie auf einen Namen, um ihn zu
entfernen: Die Übungen seiner Partien gehen, aber ihre Karten bleiben erhalten und kommen mit ihnen zurück, wenn Sie den
Namen wieder hinzufügen.

Auch die Namen Ihrer Konten zählen, und zwar ganz: *erik* ist der Spieler *Erik*, nicht *Erikson, Erik*. Der Ihres
verknüpften Lichess-Kontos zählt von selbst. Ihren Namen auf chess.com tippen Sie in das zweite Feld ein, oder Sie haken
*Das bin ich* auf dem Blatt [eines Spielers von chess.com](#ein-spieler-von-chesscom) an; es können mehrere sein.
Daneben öffnet *Seine Partien importieren…* dieses Blatt und *Seine Partien ›* ihre Datenbank, sobald sie da sind. Das
Eintippen des Namens fragt bei chess.com nichts an.

### Züge erraten
<!-- en: guessing-the-moves 2f61c9e2 -->

**Züge erraten** spielt eine Partie Ihrer Datenbanken von einer Seite aus nach: Bei jedem ihrer Züge erraten Sie den
gespielten. Die Engine bewertet jeden Tipp gegen den Zug der Partie: *wie in der Partie* 3 Punkte; laut Engine *gleich
gut* (höchstens 0,2 Bauern schlechter, oder besser) 2; *spielbar* (höchstens 0,5 Bauern schlechter) 1; sonst keinen. Es
ist die Analyse-Engine, mit einem Thread, eine Sekunde pro Suche: die Stellung der Frage (ihre zwei besten Züge) und der
Zug der Partie, während Sie nachdenken, dann Ihr Tipp.

*Eine zufällige Partie* zieht eine aus der gewählten Datenbank, über einen Filter: den Schnellfilter der Partieliste
(Spieler, Veranstaltung, ein ECO-Code, ein Jahr) und die Elo der Spieler. Wählen Sie Ihre Seite, dann *Start · eine
zufällige Partie* (Enter). Die Züge, die viele Partien Ihrer Datenbanken gespielt haben (ihr Eröffnungsbaum), sind
Theorie: Mit *Die Theoriezüge laufen von selbst durch* (für das nächste Mal gespeichert) beginnt das Raten dort, wo die
Partie sie verlässt; nicht angehakt, werden sie trotzdem abgefragt, aber nicht gezählt (*Theorie (in Ihren Datenbanken):
nicht gezählt*). *Die Partie der Seite Brett* lässt die gezeigte Partie ab ihrer Stellung erraten, für die Seite am Zug:
Strg+K *Züge erraten* auf der Seite Brett.

Die Partie nimmt die Seite Brett ein, deren Spalte zu der des Ratens wird; die Partie wird nicht verändert, und ihre
späteren Züge werden nicht gezeigt. Nach jedem Tipp: Ihr Zug als blauer Pfeil, der der Partie als grüner, die Punkte und
beide Bewertungen; die Partie geht nach einem Moment von selbst weiter (sofort mit Enter), die Antwort des Gegners wird
gespielt, und der nächste Zug gehört Ihnen. Darunter: jeder Tipp mit seinen Punkten; oben der bisherige Stand und sein
Prozentsatz.

**Ein Tipp mit 0 oder 1 Punkt**, der nicht der Zug der Partie ist, zeigt, warum: den gespielten Tipp, seine Felder in
Orange, die Antwort der Engine in Rot, und *Warum:* diese Antwort und die Variante danach, höchstens vier Züge, mit der
Bewertung, und was der Tipp verliert, wenn es ein Matt oder Material ist (*Warum: 20…Qxf6 21.Kh1 Kf8 22.Rxd7 (−5.99)*).
*Ein zweiter Versuch* (Enter) spielt einen anderen Zug an seiner Stelle, seine Punkte minus eins, höchstens 2; derselbe
Zug erneut wird abgelehnt. *Den Zug zeigen* (Leertaste) zeigt den Zug der Partie, der erste Tipp behält seine Punkte.
Ein Zug, der am Ende nichts wert ist, gezeigt oder nach einem gescheiterten zweiten Versuch, kommt in der Wiederholung
des Tages wieder, wie ein im geführten Rundgang verfehlter Zug (siehe [Die Wiederholung des
Tages](#die-wiederholung-des-tages)): die Stellung vor dem Zug der Partie, der Zug der Partie oder ein gleich guter ist
zu finden; eine Stellung, die schon ihre Karte hat, behält sie.

**Ein Hinweis** (Alt+H) steigt die Leiter hinauf (siehe [Hinweise, Stufe für Stufe](#hinweise-stufe-für-stufe)), aus der
Suche der Frage: ein Punkt Abzug vom Zug für jede gezeigte Stufe. Ist der Zug der Partie nicht der beste der Engine,
führt die Leiter zum Zug der Partie, ohne den Moment. **Eine Pause** (P oder *Pause · analysieren · P*) öffnet den Tab
Analyse und die Engine auf der Stellung der Frage, die nächsten Züge der Partie weiter verborgen; die währenddessen
gespielten Züge gehören zur Analyse, nicht zur Partie, und ← und → gehen durch sie. Noch einmal P oder Esc kehrt zur
Frage zurück (*Zurück zum Raten · P*); die Zeit der Pause wird nicht gezählt, und eine Live-Partie von Ihnen auf Lichess
beendet sie.

Am Ende: der Prozentsatz der Punkte und sein Wort, *Meister* ab 90 %, *Experte* ab 80, *Starker Vereinsspieler* ab 70,
*Vereinsspieler* ab 55, sonst *Anfänger* (keine Elo-Schätzung: Die Punkte sind nicht darauf geeicht); Ihre Punkte, wie
viele Tipps der Zug der Partie waren, die im Schnitt pro Zug verlorenen Bauern, die Zeit ohne die Pausen; die gefundenen
taktischen Züge unter den angetroffenen, die verlierenden Fehler, die zweiten Versuche und wie viele gelangen (ein Zug
so gut wie der der Partie, oder der der Partie), die Hinweise und die nicht gezählten Theoriezüge; dann die Züge, die
Sie am meisten gekostet haben, darunter auch ein durch einen zweiten verbesserter erster Versuch (ein Klick zeigt ihre
Stellung). Ein taktischer Zug ist ein Zug der Partie, der der beste der Engine ist, der nächstbeste 1,5 Bauern
schlechter oder mehr, und weder ein Zurückschlagen auf dem gerade genommenen Feld noch eine Flucht aus dem Schach mit
drei Zügen oder weniger: gefunden, wenn Ihr Tipp 2 oder 3 Punkte brachte. Ein verlierender Fehler ist ein Tipp, der
gegenüber dem Zug der Partie 2 Bauern oder mehr verliert oder einen Gewinn in ein Remis oder ein Remis in eine
Niederlage verwandelt. Die ganze Partie steht auf dem Brett, ← und → gehen durch sie; Enter oder Esc kehrt zur Seite
Training zurück. Jede geratene Partie wird mit diesen Zahlen im Ordner `guess` des Profils aufbewahrt; die Seite
Training zeigt den Prozentsatz und das Wort der letzten.

### Den nächsten Zug einer Live-Partie erraten
<!-- en: guessing-a-live-games-next-move 484b6e8a -->

Während die Seite Brett eine Live-Partie verfolgt (*Auf dem Brett verfolgen*, aus dem Mosaik einer Übertragung, Lichess
TV oder den Partien eines verfolgten Spielers), schaltet *Den nächsten Zug erraten · Umschalt+Alt+G* in ihrer Spalte,
Umschalt+Alt+G oder Strg+K *Den nächsten Zug erraten* das Raten ein. Ein auf dem Brett in der letzten Stellung der
Partie gespielter Zug ist dann Ihr Tipp für den nächsten: in Blau gezeigt, nie in die Partie eingetragen und änderbar,
bis der Zug kommt; ein Zug in einer anderen Stellung wird abgelehnt (*zuerst Zurück zu Live*). Kommt der Zug, bewertet
die Analyse-Engine den Tipp im Hintergrund mit der Skala von *Züge erraten* (wie gespielt 3, gleich gut 2, spielbar 1),
etwa eine Sekunde pro Stellung, auf einem Thread (*Gespielt: 12.Ng3 · Sie: 12.Bc2 · laut Engine gleich gut (12.Bc2
+0.11, 12.Ng3 +0.12) · 2 Punkte*); ein Tipp, der der gespielte Zug war, hat seine 3 Punkte ohne die Engine. Züge, die
schneller kommen, als die Engine sie abwägt, warten, höchstens vier, darüber hinaus wird der älteste ausgelassen, und
der Streifen sagt es.

Der Streifen zählt die Tipps dieser Partie, die wie gespielt und ihre Punkte, und die Tipps der Runde, mit der
Übertragung in `guess/live.json` im Profil aufbewahrt. Ein Klick auf *an*, erneut Umschalt+Alt+G oder Strg+K *Das
Erraten des nächsten Zugs beenden* schaltet es aus; ebenso das Ende des Verfolgens oder eine Partie von Ihnen, die auf
Lichess live geht. Es braucht eine Analyse-Engine; mehr wird von Lichess nicht verlangt. Umschalt+Alt+G ist eine Taste
von *Einstellungen* > *Tasten*.

### Endspiele gegen die Tablebases
<!-- en: endgames-against-the-tables 0d0bad40 -->

Der Teil **Endspiele** ist ein Katalog von Endspielen zum Gewinnen oder Halten, gespielt gegen die Tablebases: achtzehn
in vier Gruppen. *Elementare Mattführungen*: die Dame, der Turm, die zwei Läufer, Läufer und Springer. *Bauern*: die
Opposition, die Quadratregel, der entfernte Freibauer, das Réti-Manöver. *Türme*: Lucena, Philidor, Vancura, Turm gegen
Bauer, Turm und zwei Bauern gegen Turm. *Figuren und Dame*: Dame gegen Turm, Dame gegen Bauer, der falsche Läufer, Turm
gegen Läufer, Läufer gegen Springer. Jedes sagt, was es verlangt (*Matt*, *Gewinn* oder *Remis halten*) und wo Sie
stehen: *zu tun*, *geschafft*, bei einem Matt *geschafft in 9 (die Tablebases: 7)*, *erneut zu tun* nach einem Fehler.
Eines, das die verfügbaren Tablebases nicht beantworten können, ist ausgegraut, seine Steine genannt (siehe [Tablebases
für die Endspiele](#tablebases-für-die-endspiele)); steht die Maus darüber, erscheint die Idee, die es gewinnt oder
hält. Ein Klick spielt es; danach wählen ↑ und ↓ ein anderes, und Enter spielt es. *Lektion ›*, am Ende jeder Zeile,
öffnet seine Lektion im Teil Kurse, seine Stellungen einzeln erklärt (siehe [Kurse](#kurse)); die Karte des Teils in
Heute zählt sie (*18 Lektionen im Teil Kurse*). Strg+K hat *Endspiel: Lucena* und die anderen.

**Ein Endspiel** nimmt die Seite Brett ein, deren Spalte zu der des Endspiels wird, wie bei den Aufgaben; die Partie auf
dem Brett wartet unter den letzten Partien. Sie spielen von Ihrer Seite aus; die Tablebases beantworten jeden Zug mit
dem, der am längsten Widerstand leistet (mit den Syzygy-Tablebases der längste bis zum nächsten Schlagen oder Bauernzug,
und unter gleich langen der, der Ihnen die wenigsten guten Antworten lässt). Über der Frage: das Urteil der Tablebases
jetzt (*Die Tablebases: Weiß gewinnt*) und wie weit, die Züge bis zum Matt, wenn Lichess sie kennt, sonst höchstens die
Züge vor einem Schlagen oder Bauernzug.

Die Spalte bietet auch den Gegner an, für die nächsten Endspiele gespeichert. Bei einem Endspiel, das Sie gewinnen, *Der
Verteidiger*: *die Tablebases, der längste Widerstand*; *wie ein Mensch, Maia-3 mit 1500*, die Züge von Spielern mit
der Wertung der Seite Spielen, so oft ausgelost, wie diese sie spielen, Fehler eingeschlossen, damit der Gewinn wie
gegen einen Menschen ausgespielt wird (Maia-3 in Ihrem Profil, siehe [Ein menschenähnlicher
Gegner](#ein-menschenähnlicher-gegner); sonst verteidigen die Tablebases, und die Karte sagt es); oder *praktische
Chancen*, unter den Zügen, die das Ergebnis der Tablebases halten, derjenige, der Ihnen die meisten Antworten lässt, die
den Gewinn verschenken. Bei einem Endspiel, das Sie halten, *Der Angreifer*: *die Tablebases, die wenigsten Wege zu
halten*, oder *praktische Chancen*, der Zug, der Ihnen die meisten verlierenden Antworten lässt (siehe [Praktische
Chancen](#praktische-chancen)). Praktische Chancen wägen jede Antwort in den Tablebases auf Ihrer Festplatte ab; mit den
Online-Tablebases von Lichess spielen die Tablebases.

- **Strg+Z**: Ihren letzten Zug und die Antwort der Tablebases zurücknehmen.
- **Alt+H**: der nächste Hinweis (siehe [Hinweise, Stufe für Stufe](#hinweise-stufe-für-stufe)): der Moment (das Urteil
  der Tablebases und wie viele Züge es halten: *Gewinn: 3 Züge halten ihn.*), die Idee des Endspiels, dann der richtige
  Zug als grüner Pfeil. Der Moment und die Idee sind kostenlos; nach dem Zug zählt das Endspiel als mit Hilfe geschafft.
- **Neu beginnen**: zurück zum Anfang. **Esc**: anhalten.

Jeder Zug wird sofort beurteilt. Einer, der einen Gewinn in ein Remis oder ein Remis in eine Niederlage verwandelt, ist
ein Fehler: Die Tablebases antworten, dann sagt es die Spalte (*1.Kd5? Ke7: jetzt Remis*) mit den Zügen, die das
Ergebnis gehalten hätten (*Den Gewinn hätten gehalten: 1.Kd6!, 1.Kf6!*, ihre Felder in Grün, Ihr Zug in Orange), und der
Idee des Endspiels. *Zurücknehmen* (Enter oder Strg+Z) spielt ihn erneut; *Den Gewinn zeigen* nimmt ihn zurück und
schreibt die Variante der Tablebases ab dort; *Trotzdem weiter* spielt im neuen Urteil weiter. Darunter das Urteil zu
Beginn und jeder Zug, der es geändert hat.

Ein Gewinn zählt beim Matt oder sobald ein Bauer von Ihnen zur Dame wird oder der andere König allein steht, der Gewinn
gehalten; in den elementaren Mattführungen ist das Matt selbst das Ziel, Ihre Züge gemessen am Matt der Tablebases ab
dem Anfang. Ein Remis zählt, wenn eine Regel die Partie remis macht (Patt, zu wenig Material, die dreifache
Wiederholung, die fünfzig Züge), oder nach 15 gehaltenen Zügen. Am Ende: *Noch einmal* (Enter), *Als Nächstes:* das
nächste noch nicht geschaffte Endspiel, *Zurück zur Seite Training*.

Die Stellung vor einem Fehler wird zu einer Karte der Wiederholung des Tages (siehe [Die Wiederholung des
Tages](#die-wiederholung-des-tages)): Sie kommt morgen wieder, das Endspiel ab ihr erneut gespielt, dann in größeren
Abständen, je öfter Sie es ohne Fehler gewinnen oder halten (mit Hilfe zählt es als schwer, ein Fehler als verfehlt).
Strg+K *Die verfehlten Endspiele wiederholen*.

**Aus Ihren Partien** nimmt die Stellungen mit 7 Steinen oder weniger unter Ihren Fehlern (siehe [Ihre Fehler als
Übungen](#ihre-fehler-als-übungen)), in denen die Auswertung Ihrer Partie den Gewinn oder das Remis entgleiten sah.
*Start* spielt sie nacheinander gegen die Tablebases, jede ab der Stellung vor Ihrem Zug; eine, die laut den Tablebases
ohnehin verloren war, wird ausgelassen. Die Ergebnisse und die Karten werden im Ordner `endgames` des Profils aufbewahrt
(`record.json`).

### Tablebases für die Endspiele
<!-- en: tables-for-the-endgames 0e49bbca -->

Die Tablebases sind die Ihrer Festplatte, die Syzygy-Ordner der Turniere (*Abschätzung* > Tablebases, siehe [Tablebases
auf der Seite Brett](#tablebases-auf-der-seite-brett)), mit den eigenen des Profils, sobald sie heruntergeladen sind;
für mehr Steine, als sie enthalten, die von Lichess online, bis 7 Steine, mit Ihrer Zustimmung zu den Online-Tablebases
(der der Seite Brett, siehe [Online für die Analyse](#online-für-die-analyse)). Während ein Turnier im Prozess des
Programms spielt, gehören die Tablebases der Festplatte ihm: Dann antworten die von Lichess, oder das Endspiel wartet.

Braucht ein Endspiel Tablebases, die Sie nicht haben, sagt der Teil das (*Keine Tablebases für „Lucena“*) und bietet
drei Wege an:

- **Die Tablebases für 3 bis 5 Steine herunterladen** (290 Dateien, 938 MB) vom Spiegelserver von Lichess, eine Datei
  nach der anderen, die kleinsten zuerst: Die Endspiele mit 3 und 4 Steinen sind in Sekunden bereit, die anderen, sobald
  ihre Dateien ankommen. Ein abgebrochener Download geht dort weiter, wo er aufhörte (*Fortsetzen*); jede Datei wird
  geprüft (ihre Größe und die Kennung von Syzygy). Die Tablebases kommen in den Ordner `syzygy` des Profils und, sobald
  alle da sind, in die Ordner der Turniere.
- **Ein Ordner mit Tablebases, schon auf der Festplatte…**: auch für die Turniere gewählt.
- **Die von Lichess, online**: bis 7 Steine, eine Anfrage pro gespielter Stellung; die Wahl gibt die Zustimmung.

Ohne Tablebases sind die Endspiele, die sie brauchen, ausgegraut, jedes mit dem, was es braucht; die anderen Übungen
funktionieren. Online lässt eine Unterbrechung das Endspiel warten: Ihr Zug bleibt erhalten und wird beurteilt, wenn das
Netz zurückkommt (*Jetzt erneut versuchen* wartet nicht); ein 429 wartet die Minute, um die Lichess bittet. Was den
Computer verlässt: mit den Tablebases der Festplatte nichts; mit denen von Lichess jede gespielte Stellung als FEN; für
den Download die Anfrage nach jeder Datei.

### Matts
<!-- en: mates 803d99bd -->

Die Karte **Matts** (im Teil Endspiele, zu dem die Karte des Teils Heute führt) startet 20 Mattaufgaben von Lichess
(siehe [Aufgaben](#aufgaben)): in 1 bis 5 Zügen oder nach Muster (Grundreihe, erstickt, Anastasia, arabisch, Boden,
Doppelläufer, Haken), jeder Chip damit, wie oft Sie es im ersten Versuch lösen. Die Aufgaben kommen aus der Datenbank
auf Ihrer Festplatte, sonst aus einem Paket Ihres Lichess-Kontos; ohne beides führt der Klick zum Teil Aufgaben. Die
elementaren Mattführungen gegen die Tablebases stehen im Katalog oben, Ihre Züge gemessen am Matt der Tablebases.

### Brettvisualisierung
<!-- en: board-vision dd34b350 -->

Der Teil **Visualisierung** trainiert, das Brett im Kopf zu sehen. Nichts verlässt den Computer; die Rekorde werden in
`vision.json` im Profil aufbewahrt.

**Koordinaten**: dreißig Sekunden Felder. *Das Feld finden*: Ein Feld wird genannt, klicken Sie es auf einem Brett ohne
seine Buchstaben und Ziffern an; *Das Feld benennen*: Ein Feld ist blau markiert, tippen Sie seinen Namen ein (einen
Buchstaben, dann eine Ziffer). Aus Sicht von Weiß, von Schwarz oder *Zufällig*, wobei sich das Brett von Feld zu Feld
dreht. Ein Fehler zeigt das gefragte Feld in Grün und Ihres in Orange. Am Ende Ihre Zahl und Ihr Rekord für diese Art
und Seite. Enter startet, Esc beendet.

**Blind**: eine Partie gegen die Engine der Seite Spielen, in der Stärke und mit den Eröffnungen, die dort gewählt sind
(*Auf der Seite Spielen ändern*, siehe [Gegen eine Engine](#gegen-eine-engine)). Sie spielen Weiß, Schwarz oder zufällig
eines von beiden; das Brett verbirgt alle Figuren, alle Figuren ab dem 10. Zug oder alle außer den Bauern, der letzte
Zug markiert. Tippen Sie Ihre Züge oder spielen Sie sie auf dem Brett; die bisherigen Züge stehen in der Spalte. Halten
Sie Umschalt einen Moment, um die Figuren 2 Sekunden lang zu sehen, dreimal pro Partie; F2 fragt *Wo steht…?* nach einer
Figur, die ihre Worte allein bezeichnen (*der schwarzfeldrige Läufer von Schwarz*): Klicken Sie auf ihr Feld oder tippen
Sie es ein. Ihre Uhr ist lang, die der Engine kurz; jede Partie wird an `games/blindfold.pgn` im Profil angehängt.

**Eine Variante im Kopf nachspielen**: eine Stellung einer bekannten Eröffnung, die sechs folgenden Züge daneben
geschrieben, ohne dass sich die Figuren bewegen, dann eine Frage: Welche Figur steht auf einem Feld, das sie verändert
haben? Klicken Sie die Antwort an oder tippen Sie die Figur so, wie FEN sie schreibt (*N* ein weißer Springer, *n* ein
schwarzer, *-* ein leeres Feld); das Brett zeigt dann die Stellung nach den Zügen. Zehn Varianten pro Serie.

### Erfolge
<!-- en: achievements ddf969e5 -->

Der Teil **Erfolge**, der letzte der Seite Training, macht aus Ihrem Training Meilensteine über alle seine Arten hinweg:
elf Erfolge mit je drei Stufen, *Bronze*, *Silber* und *Gold*, jede eine anzustrebende Zahl (andere Programme nennen sie
Abzeichen). Sein Titel zählt die erreichten Stufen (*12 Erfolge von 33*, dann die jeder Medaille). Eine Zeile für jeden
gibt, was er zählt, seine drei Schwellen als Medaillen, gefüllt, sobald erreicht (unter der Maus, wann sie erreicht
wurde oder was noch fehlt), und wo Sie stehen: einen Balken bis zur nächsten Stufe und ein paar Worte (*beste Serie 19 ·
noch 6 für Silber*, *12 von 18*, *noch nicht*), das Verbleibende genannt, sobald Sie drei Viertel des Wegs geschafft
haben.

- **Aufgabenserie im ersten Versuch** (10, 25, 50): Ihre längste Folge von Aufgaben einer Serie, offline, jede im ersten
  Versuch ohne Hinweis richtig. Lichess-Aufgaben online und die Wiederholung des Tages werden übergangen, und jede
  andere Antwort beendet die Folge; Rennen, Sammlungen und Woodpecker haben eigene Zahlen.
- **Aufgabenwertung** (1600, 1900, 2200): die Wertung von RookStudio für Ihre Offline-Aufgaben, wie sie jetzt ist (siehe
  [Aufgaben](#aufgaben)), nicht Ihre Lichess-Wertung.
- **Woodpecker** (1, 3, 7): die abgeschlossenen Zyklen, jeder Satz gezählt (siehe [Woodpecker](#woodpecker)).
- **Beherrschte Endspiele** (6, 12, 18): die Endspiele des Teils Endspiele, einmal gegen die Tablebases ohne Fehler und
  ohne Hilfe gewonnen oder gehalten (Hilfe: ein zurückgenommener Zug, der Zug eines Hinweises, *Den Gewinn zeigen*), von
  ihren achtzehn.
- **Meine Fehler verstanden** (25, 100, 250): die Übungen aus Ihren Fehlern, die Sie können.
- **Repertoire gelernt** (50, 200, 500): die Stellungen Ihrer Repertoires, die Sie können, jedes Repertoire gezählt.
- **Ausgewertete Partien** (10, 50, 200): Ihre eigenen Partien, unter Ihren Namen (siehe [Ihre Namen](#ihre-namen)), die
  eine Auswertung haben, auf der Seite Brett oder im Hintergrund erstellt, so wie *Meine Fehler* sie findet.
- **Guter Rater** (1, 5, 20): Partien von *Züge erraten* mit 70 % ihrer Punkte oder mehr: *Starker Vereinsspieler*,
  *Experte* oder *Meister*.
- **Abgeschlossene Kurse** (1, 5, 20): Partien eines Kurses mit jeder Frage beantwortet, auch die der Endspiellektionen.
- **Berechnung** (10, 50, 200): gelöste Berechnungsübungen, mit der Hälfte ihrer Punkte oder mehr; eine erneut gelöste
  Übung zählt einmal.
- **Regelmäßigkeit** (7, 30, 100): Ihre längste Folge von Trainingstagen hintereinander. Ein Trainingstag ist der der
  Wiederholung des Tages, von 4 Uhr bis 4 Uhr morgens, mit mindestens einer Antwort jeder Art: Aufgaben und Rennen,
  Sammlungen, Woodpecker, Endspiele, Ihre Fehler, Ihre Repertoires, geratene Partien, Kurse, Berechnung, mit einem Ziel
  gespielte Stellungen, Brettvisualisierung. Ihre aktuelle Folge, daneben genannt, läuft weiter, solange heute noch kein
  Training war.

Eine Übung oder Stellung, die Sie können, ist eine, die Sie richtig beantwortet haben, seit sie neu war oder seit Sie
sie zuletzt verfehlt haben: über ihre ersten Lernschritte in der verteilten Wiederholung hinaus. Erneut verfehlt, gilt
sie nicht mehr als gekonnt, bis Sie sie richtig beantworten. Eine erreichte Stufe ist endgültig erreicht: Sie wird nie
zurückgenommen, auch wenn ihre Zahl wieder sinkt (eine fallende Wertung). Bei der ersten Zählung werden die bereits
erreichten Stufen sofort vergeben, ohne ein Wort.

**Im Teil Heute** gibt ein Streifen unter den Karten die zuletzt erreichte Stufe und wann (*Beherrschte Endspiele ·
Silber (12 ohne Fehler) · gestern*), *am nächsten*, die Stufe, der Sie am nächsten sind, nach dem Anteil des Wegs von
Ihrer Stufe zur nächsten (*am nächsten: Ausgewertete Partien, Silber · 48/50*), und *12 von 33 · alle Erfolge*; ein
Klick führt zum Teil. **Auf der Startseite** meldet sich eine heute erreichte Stufe einmal in *Laufend* (*Neuer Erfolg:
Beherrschte Endspiele, Silber (12 ohne Fehler)*, mit *· und 2 weitere*, wenn mehrere am selben Tag kamen): Ein Klick
öffnet den Teil, und die Zeile verschwindet, sonst verschwindet sie am nächsten Trainingstag. Kein Ton, kein Fenster;
sie wartet, während eine Ihrer Partien live auf Lichess gespielt wird.

*Die Erfolge ausblenden* nimmt sie von der Startseite und aus dem Teil Heute: Sie werden weiter gezählt, und der Teil
bleibt, mit *Die Erfolge zeigen*, um sie zurückzuholen. Strg+K hat *Erfolge* und *Die Erfolge ausblenden* oder *Die
Erfolge zeigen*.

Alles wird auf Ihrem Computer gezählt, im Hintergrund, aus den Aufzeichnungen, die Ihr Training bereits führt, jedes
Mal, wenn die Seite Training oder die Startseite sichtbar wird; nichts verlässt den Computer, und kein Konto ist nötig.
Die Datei `achievements.json` des Profils bewahrt die erreichten Stufen und wann, ob sie ausgeblendet sind, was die
Startseite gesagt hat, und die gesehenen Trainingstage: Ein einmal gezählter Tag bleibt, da manche Aufzeichnungen nur
ihren letzten Tag behalten.

## Die Seite Spielen
<!-- en: the-play-page 2d5c7900 -->

Die Seite **Spielen** hat drei Teile: *Gegen eine Engine*, eine auf der Seite Brett gespielte Partie gegen eine Engine
Ihrer Bibliothek oder einen menschenähnlichen Gegner; *Ein Turnier*, ein eigenes Turnier unter Engines (siehe [Ein
eigenes Turnier](#ein-eigenes-turnier)); und *Auf Lichess*, Ihre von RookStudio aus gespielten Lichess-Partien (siehe
[Auf Lichess](#auf-lichess)) und die Arenen und Turniere nach Schweizer System von Lichess (siehe [Arenen und Turniere
nach Schweizer System](#arenen-und-turniere-nach-schweizer-system)); der zuletzt gezeigte Teil kommt wieder. Sie steht
in der Leiste nach der Seite Training, in den Ansichten *Studium* und *Alles*. Eine Ansicht, die Sie vorher erstellt
haben, ändert sich nicht von selbst: Die Startseite bietet einmal an, sie zur gezeigten Ansicht hinzuzufügen (*Zu …
hinzufügen* oder *Nicht jetzt*), und Strg+K *Gegen eine Engine spielen* (oder *Auf Lichess spielen*) führt bis dahin
dorthin, ebenso *Gegen eine Engine spielen* auf der Startseite und *Die Seite Spielen* in der Karte *Eine Partie
spielen…* der Seite Brett. Gegen eine Engine verlässt nichts den Computer: Die Engine läuft auf ihm. Während eine Ihrer
Partien live auf Lichess gespielt wird, sagt die Seite das und startet keine Partie gegen eine Engine (siehe
[Fairplay](#fairplay)).

### Gegen eine Engine
<!-- en: against-an-engine 540fdca6 -->

Die Wahl wird für die nächste Partie gespeichert: Einmal getroffen, genügt *Spielen* (Enter). Der Gegner, seine Stärke
und seine Eröffnungen stehen links; Sie, das Ziel, die Vorgabe, die Hilfsmittel und Ihre Wertung rechts, *Spielen*
darunter.

- **Der Gegner**: eine Engine Ihrer Bibliothek, mit den Stärken, die sie annehmen kann; eine, die die gewählten Regeln
  nicht spielt, ist ausgegraut, mit Begründung (*Gaia 4.5.1 spielt nur Schach und Chess960*).
- **Spielweise des Gegners**, Chips darunter: *Engine*, der beste Zug bei ihrer Stärke; *Wie ein Mensch*, Maia-3
  anstelle der Engine (siehe [Ein menschenähnlicher Gegner](#ein-menschenähnlicher-gegner)); *Auf praktische
  Chancen*, mit voller Stärke, der schwierigste ihrer guten Züge (siehe [Praktische Chancen](#praktische-chancen));
  *Überlässt Ihnen Taktiken*, mit ihrer Stärke, ab und zu ein Zug, der Ihnen eine Taktik überlässt (siehe [Überlassene
  Taktiken](#überlassene-taktiken)). Eine Spielweise, die die Regeln ausschalten, ist ausgegraut, mit Begründung. Ohne
  Engine in der Bibliothek erscheinen die Chips trotzdem: *Wie ein Mensch* braucht keine.
- **Stärke der Engine**. Wählen Sie, wie Sie die Spielstärke einstellen. Mit `UCI_Elo` folgt die Engine auf Wunsch
  Ihrer Wertung (siehe [Ihre Wertung gegen Engines](#ihre-wertung-gegen-engines)). *Niveau* verwendet die Skala der
  Engine. Für 60 % bei `Strength (sop)` ist zum Beispiel kein Elo-Wert bekannt. Über *Option für die Spielstärke…*
  wählen Sie auf der Engine-Karte unter *Stärke* eine andere numerische Option. Der unter Spielen gesetzte Wert gilt
  nur für die Partie.
  Die Tiefe begrenzt die Suche in Halbzügen, die Knotenzahl den Aufwand pro Zug. Die Uhr läuft in beiden Fällen
  weiter. Lesen Sie die WinBoard-Engine erneut ein, um `nps` zu erkennen. Bei einem externen WB2UCI-Adapter
  entfallen beide Möglichkeiten. *Zeit pro Zug* ersetzt nur die Uhr der Engine. *Engine-Einstellungen* behält die
  Werte der Karte bei. *Volle Stärke* hebt die hier gewählten Grenzen auf und schaltet `UCI_LimitStrength` aus.
  Maia-3 hat eine eigene Wertung und Bedenkzeit. Auf praktische Chancen spielt die Engine mit voller Stärke.
- **Stil der Engine: ihre Eröffnungen**, was sie vor ihren eigenen Zügen spielt: *Eigene des Gegners* (kein Buch); *Ihre
  Datenbanken* (die dort am häufigsten gespielten Züge, in all Ihren Datenbanken mit Eröffnungsbaum oder in einer
  davon); *Ihr Repertoire* (die Züge, gegen die Sie sich vorbereitet haben, dann die Engine; Sie spielen die Farbe des
  Repertoires, die seine Wahl einstellt); *Partien eines Spielers* (die Züge, die ein Spieler mit der Farbe der Engine
  gespielt hat, aus einer Datenbank namens *Lichess · Name*, wie sie das Vorbereiten einer Partie gegen ihn anlegt,
  siehe [Eine Partie vorbereiten](#eine-partie-vorbereiten)); *Ein Buch der Bibliothek* (ein Polyglot- oder CTG-Buch der
  Seite Bücher, ohne seine zu vermeidenden Züge). *Variieren* wählt zufällig unter den mindestens 5-mal gespielten
  Zügen, so oft, wie sie gespielt wurden (die Züge eines Buchs so oft, wie seine Gewichte es sagen, die eines
  Repertoires gleich oft); nicht angehakt, der am häufigsten gespielte Zug, bei einem Buch zuerst sein Hauptzug. Sobald
  ihre Eröffnungen für die Stellung keinen Zug haben, spielt die Engine bis zum Ende. Der Stil der Engine sind ihre
  Eröffnungen: Die eigenen Einstellungen der Engine bleiben auf ihrer Karte. Mit einer Vorgabe treffen die Eröffnungen
  auf Stellungen, die sie nicht haben, und die Engine spielt ab dem ersten Zug. In Chess960 und den Varianten nur ihre
  eigenen: Keine Datenbank und kein Buch enthält deren Ausgangsstellungen.
- **Sie**: Weiß, Schwarz oder zufällig; die Bedenkzeit, ein Chip (*15 + 10*, *40 Züge in 90 min, dann 30 min + 30 s*,
  *10 s pro Zug*…) oder *Andere…*, *Für beide gleich* oder, nicht angehakt, eine eigene für die Engine (ungleiche Zeit),
  siehe [Bedenkzeiten](#bedenkzeiten); *Rechnet in Ihrer Bedenkzeit (Ponder)*, für *Engine*, anfangs aus. **Von**: *der
  Ausgangsstellung*, *der Stellung des Bretts* oder *eine Bauernpartie*, Könige und Bauern auf ihren üblichen Feldern
  für die Technik der Bauernendspiele: *Acht Bauern gegen acht*, *Sechs gegen sechs, offenes Zentrum*, *Drei gegen drei
  an einem Flügel*, *Vier gegen drei an einem Flügel*, *Vier gegen drei, ein Bauer am anderen Flügel*. **Die Regeln**:
  *Schach*, *Chess960* (zufällig in jeder Partie oder nach Nummer) oder eine der sieben Varianten von Lichess (siehe
  [Schachvarianten](#schachvarianten)).
- **Die Vorgabe**: was die Engine zu Beginn vorgibt: nichts, ihren f-Bauern, ihren b-Springer, ihren a-Turm (die Rochade
  auf dieser Seite fällt mit ihm weg) oder ihre Dame; ein Stein, den sie dort, wo sie beginnt, nicht hat, ist
  ausgegraut, und Chess960 und die Varianten haben keine. *Zugrücknahme* (erlaubt, außer nicht angehakt) und *Hinweise*
  (3 pro Partie) sind ebenfalls Vorgaben, gezählt.
- **Die Warnung**: *Vor einem verlierenden Zug warnen*, anfangs aus, hält einen Zug zurück, der gegenüber dem besten 2
  Bauern oder mehr verliert oder das zu erwartende Ergebnis ändert, bevor die Engine ihn sieht (siehe [Die Partie gegen
  die Engine](#die-partie-gegen-die-engine)). Sie ist ausgegraut, während eine Ihrer Partien auf Lichess gespielt wird,
  und eine Partie auf Lichess, gewertet oder ungewertet, hat sie nie (Fairplay). Strg+K *Vor einem verlierenden Zug
  warnen* oder *Nicht mehr vor einem verlierenden Zug warnen*.
- **Die Bemerkungen**: *Bemerkungen des Gegners während der Partie*, anfangs aus, lässt die Engine während der Partie
  sprechen (siehe [Die Bemerkungen des Gegners](#die-bemerkungen-des-gegners)).
- **Das Ziel**: *Keines: eine Partie*, oder eine Stellung, die mit einem Ziel ausgespielt wird, jeder Ihrer Züge
  eingestuft (siehe [Eine Stellung spielen](#eine-stellung-spielen)).
- **Ihre Wertung gegen Engines**, über *Spielen*, und *Diese Partie werten*: Eine Partie, die gewertet werden kann, ist
  anfangs angehakt, ihre Zugrücknahmen, Hinweise, Warnung und Bemerkungen dann gesperrt, auf der Karte der Vorgabe
  ausgegraut (siehe [Ihre Wertung gegen Engines](#ihre-wertung-gegen-engines)).

Die Partie zählt zum Kernbudget (die Threads der Engine, wie bei einer vom Brett aus gespielten Partie; bei Maia-3 ein
Thread); die Zeile neben *Spielen* sagt es (*auch in Ihrer Bedenkzeit ausgelastet (Ponder)*, wenn sie pondert), und die
Seite sagt, wenn die Maschine voll ist.

### Bedenkzeiten
<!-- en: time-controls 017daaaa -->

Die Zeile *Bedenkzeit* der Karte **Sie** auf der Seite Spielen hat ihre Chips: *3 + 2*, *5 + 3*, *15 + 10*, *90 + 30*
(Minuten, dann pro Zug hinzugefügte Sekunden), die klassische *40 Züge in 90 min, dann 30 min + 30 s* und *10 s pro
Zug*. **Andere…** öffnet darunter einen Editor:

- **Perioden**, höchstens drei: *Periode 1*, so viele *Züge in* so vielen Minuten, plus Sekunden pro Zug; 0 Züge, *(der
  Rest) in*: der Rest der Partie. *+ Eine Periode* fügt eine hinzu (die vorige zählt dann 40 Züge, wenn sie bis zum Ende
  reichte), *Entfernen* nimmt eine weg. Was von einer Periode übrig ist, wird in die nächste übertragen; eine letzte
  Periode, die Züge zählt, kommt wieder.
- **Nach jedem Zug**: *ein Inkrement*, die nach dem Zug hinzugefügten Sekunden, oder *eine Verzögerung*: Die Uhr wartet
  bei jedem Zug so viele Sekunden, bevor sie läuft, und nicht genutzte Zeit wird nicht gutgeschrieben.
- **Oder** *feste Zeit pro Zug · 10 s*, die Sekunden im Feld daneben: Die Engine nimmt sich diese Zeit bei jedem Zug,
  nicht mehr, nicht weniger.

Was dort eingestellt wird, wird zum ersten Chip und für das nächste Mal gespeichert. *Für beide gleich*, nicht angehakt,
gibt der Engine eine eigene Bedenkzeit: zwei Zeilen, *Ihre Bedenkzeit* und *Die der Engine*, jede mit ihren Chips;
ungleiche Zeit ist ebenfalls eine Vorgabe. Bei fester Zeit pro Zug für beide, *Sie auch: 10 s pro Zug (sonst ohne Uhr)*:
angehakt hat jeder Ihrer Züge diese Zeit, und ein Zug darüber hinaus verliert auf Zeit; nicht angehakt spielen Sie ohne
Uhr.

Während der Partie steht die Uhr jeder Seite in ihrem Streifen; eine Seite ohne Uhr hat keine, und eine angehaltene Uhr
ist grau. Mit Perioden oder einer Verzögerung sagt eine Zeile unter dem Brett, wo Sie stehen: *Periode 1: 40 Züge in 1 h
30 · Zug 12, noch 29 Züge · dann 30 min + 30 s pro Zug*, dazu die Verzögerung, wenn es eine gibt. Eine DGT-Uhr folgt der
Partie, angehalten während einer Verzögerung und während der Pause (siehe [Elektronische
Bretter](#elektronische-bretter)).

Die Engine erfährt, was UCI dafür vorsieht: die verbleibenden Züge bis zur nächsten Kontrolle (`movestogo`); mit einer
Verzögerung ihre Restzeit plus die Verzögerung dieses Zugs und kein Inkrement, also das, was sie ausgeben darf, bevor
ihr Blättchen fällt; bei fester Zeit `movetime`. Eine Engine mit fester Zeit pro Zug verliert nie auf Zeit: Ist sie zu
spät, wird ihr gesagt, aufzuhören, und ihr Zug wird genommen.

*Rechnet in Ihrer Bedenkzeit (Ponder)*, auf der Karte **Sie** für *Engine*, lässt sie an der erwarteten Antwort
weiterrechnen, während Sie nachdenken: stärker bei gleicher Bedenkzeit, ihre Threads währenddessen ausgelastet. Ihr
Streifen sagt *rechnet in Ihrer Bedenkzeit*, die Karte der Partie *Sie sind am Zug · Gaia 4.5.1 rechnet in Ihrer
Bedenkzeit*; was sie erwartet und was sie findet, wird nie gezeigt. Eine Engine ohne Einstellung `Ponder` pondert nicht,
ebenso wenig eine, die nicht sagt, welche Antwort sie erwartet (manche tun das bei begrenzter Stärke nicht). Maia-3
sucht nicht: Die Bedenkzeit macht sie weder stärker noch schwächer. Praktische Chancen und überlassene Taktiken nehmen
ihre Zeit von der der Engine, und keine von beiden pondert.

Die Partie schreibt ihre Bedenkzeit so, wie es der PGN-Standard tut: `TimeControl` `180+2`, `40/5400:1800+30` (Perioden,
in Sekunden), `1/10` (eine feste Zeit pro Zug), `-` für eine Seite ohne Uhr, `WhiteTimeControl` und `BlackTimeControl`,
wenn sich die Seiten unterscheiden; `TimeDelay` `5` für eine Verzögerung (`0:30`, wenn sich die Verzögerungen der
Perioden unterscheiden). Mit Perioden oder einer Verzögerung trägt jeder Zug seine Uhr (`[%clk]`), damit die beendete
Partie die Uhren weiterhin zeigt. Ein eigenes Turnier nimmt dieselben Chips für Ihre Partien (siehe [Ein eigenes
Turnier](#ein-eigenes-turnier)).

### Ein menschenähnlicher Gegner
<!-- en: a-human-like-opponent 4a00eaba -->

*Wie ein Mensch*, unter den Spielweisen der Karte des Gegners auf der Seite Spielen, setzt Maia-3 anstelle der Engine
ein: ein Netz, dem seine Autoren (CSSLab, University of Toronto) die Züge von Lichess-Spielern beigebracht haben, für
jede Wertung von 600 bis 2600. Maia-3 spielt, wie Spieler der gewählten Wertung spielen, Fehler eingeschlossen: Der Zug
wird nach den Häufigkeiten der Züge dieser Spieler ausgelost, nicht immer der häufigste, damit dieselbe Stellung nicht
immer denselben Zug bringt. Maia-3 sucht nicht: keine Engine und keine Grafikkarte nötig, ein Zug in etwa 13 ms auf
einem Thread mit dem Modell 5M, von RookStudio selbst gelesen und berechnet. Wie Spieler liest sie die letzten acht
Stellungen der Partie, nicht nur die aktuelle. Gemessen an Lichess-Partien sagt sie den vom Spieler gewählten Zug zwei
bis viereinhalb Prozentpunkte öfter voraus als Maia 1, die RookStudio vorher verwendete.

- **Wertung von Maia-3**: ein Schieberegler von *600* bis *2600* in Schritten von 50, anstelle der Stärke der Engine; ←
  und → verschieben ihn ebenfalls um 50, die Zahl groß neben *Wertung von Maia-3* angezeigt. Das sind
  Lichess-Blitzwertungen: die der Spieler, aus deren Partien Maia-3 gelernt hat. *Auf Ihrem Niveau*, unter dem
  Schieberegler, stellt sie auf Ihre Wertung gegen Engines ein, auf 50 gerundet (sonst Ihre
  Lichess-Schnellschachwertung, sonst 1500), und folgt ihr nach jeder gewerteten Partie; ein Verschieben des
  Schiebereglers wählt den Chip ab (siehe [Ihre Wertung gegen Engines](#ihre-wertung-gegen-engines)). Da Maia-3 nicht
  sucht, macht die Bedenkzeit sie weder stärker noch schwächer. Eine Partie gegen Maia-3 zählt für Ihre Wertung gegen
  Engines als ihre gegen Engines gemessene Stärke, nicht als die eingestellte Wertung: auf 1900 eingestellt, zählt das
  5M als 1440 (siehe [Ihre Wertung gegen Engines](#ihre-wertung-gegen-engines)).
- **Die Wertung ihres Gegners**: Maia-3 bekommt auch die Wertung des Spielers, gegen den sie spielt, und spielt gegen
  einen stärkeren anders. Maia-3 bekommt Ihre: Ihre Wertung gegen Engines, sonst Ihre Lichess-Schnellschachwertung,
  sonst dieselbe wie ihre eigene; die Karte sagt, welche.
- **Denkzeit von Maia-3**: Ein Spieler lässt sich Zeit, wenn der Zug schwer zu finden ist, und spielt einen Zug, der auf
  der Hand liegt, sofort. Maia-3 ebenso: ihr Anteil an ihrer Uhr (die Restzeit geteilt durch die verbleibenden Züge
  ihrer Periode, 30, wenn diese nicht gezählt werden, plus das 0,8-Fache ihres Inkrements), mal die Schwierigkeit des
  Zugs (von 0,1, wenn sie sich ihres Zugs sicher ist, etwa bei einem Zurückschlagen, bis 1,7, wenn mehrere Züge gleich
  wahrscheinlich sind), mal 0,4 während der ersten sechs Züge, von Zug zu Zug zwischen 0,5 und 1,5 variiert; nie mehr
  als ein Viertel ihrer Uhr, damit sie nie auf Zeit verliert. Bei fester Zeit pro Zug das 0,6-Fache dieser Zeit; ohne
  Uhr etwa 3 s. Die Karte gibt an, was das bei der gewählten Bedenkzeit ergibt (*Bei 15 + 10: etwa 3,8 s für einen Zug,
  bei dem sie sicher ist, bis zu 1 min 04 s, wenn sie zögert*). Währenddessen läuft ihre Uhr, und *Jetzt ziehen* (Alt+M)
  lässt sie sofort ziehen. In einem eigenen Turnier werden ihre Partien, die Sie nicht spielen, sofort gespielt, ohne
  Denkzeit.
- **Die Modelle**: Keines kommt mit dem Programm. Solange keines in Ihrem Profil ist, bietet die Seite Spielen das 5M an
  Ort und Stelle an, *Maia-3 braucht nur einen Download*: 21 MB, *Herunterladen · Enter*, dann spielt ein weiteres
  Enter; *Spielen* wartet darauf und sagt, warum. Das Modell kommt von der Seite seiner Autoren auf Hugging Face
  (huggingface.co/UofTCSSLab), in der von RookStudio angegebenen Revision, per SHA-256 geprüft und im Ordner
  `networks/maia3` des Profils aufbewahrt; sonst wird nichts gesendet. Seine Lizenz ist die AGPL-3.0, deshalb wird es
  heruntergeladen statt mitgeliefert: RookStudio berechnet es mit eigenem Code. Das 23M (92 MB, es sagt den Zug der
  Spieler 0,5 bis 2 Prozentpunkte öfter voraus als das 5M, etwa 50 ms pro Zug) wird auf seiner Karte in der
  Engine-Auswahl angeboten (siehe [Beliebte Engines](#beliebte-engines)); es spielt das größte Modell in Ihrem Profil.
- **Die Netze von Maia 1**: Die neun Netze von 1100 bis 1900, die eine frühere Version heruntergeladen hat, werden nicht
  mehr verwendet. Die Karte in der Engine-Auswahl sagt es, und *Entfernen…* zeigt ihre Dateien und ihre Größe, und *In
  den Papierkorb verschieben* verschiebt sie dorthin, von wo sie sich wiederherstellen lassen. Ihre Partien gegen *Maia
  1500* bleiben, wie sie sind, auch die in Ihrer Wertung gezählten, mit ihrer Einstellung. Eine gegen Maia 1
  aufbewahrte Partie geht mit Maia-3 bei derselben Wertung weiter, ebenso ein mit Maia 1 begonnenes Turnier, dessen
  Karte es einmal sagt; eine Partie, die bei ihrem Beginn gewertet wurde, wird weiter gewertet, mit der gemessenen
  Stärke von Maia-3.
- **In der Partie**: ihre Eröffnungen wie gewählt (*Eigene des Gegners*: die Züge von Spielern ihrer Wertung ab dem
  ersten Zug). Bietet man ihr Remis an, nimmt sie es an, wenn sie weniger als etwa ein Drittel des Punktes erwartet,
  oder nicht mehr als Ausgleich, sobald 20 Züge gespielt sind. Maia-3 pondert nie. Die Karte der Partie sagt *Gegen
  Maia-3 1500 · wie ein Spieler mit 1500*; das Tag `Strength` der Partie nennt auch das Modell, `Maia-3 5M 1500`; bei
  den Partien von Maia 1 hieß es `Maia 1500`.
- **Anderswo**: In den Endspielen des Trainings kann der Verteidiger eines gewonnenen Endspiels *wie ein Mensch, Maia-3
  mit 1500* sein (siehe [Endspiele gegen die Tablebases](#endspiele-gegen-die-tablebases)); die praktischen Züge des
  Bretts bekommen eine Spalte *Gespielt bei 1500*, den Anteil der Spieler mit der Wertung der Seite Spielen, die jeden
  Kandidaten spielen würden (*46 %*: 46 % der Spieler mit 1500 würden ihn spielen), sobald Maia-3 in Ihrem Profil ist
  (siehe [Praktische Züge](#praktische-züge)). Praktische Chancen gewichten Ihre Antworten mit ihr (siehe [Praktische
  Chancen](#praktische-chancen)), und ein eigenes Turnier nimmt Maia-3 mit jeder Wertung unter seine Spieler auf (siehe
  [Ein eigenes Turnier](#ein-eigenes-turnier)). *Spielt wie* eines Spielers liest seine Züge mit dem 5M (siehe [Spielt
  wie](#spielt-wie)). Chess960 und die Varianten schalten sie aus: Maia-3 hat aus Standardpartien gelernt.

Strg+K *Gegen einen menschenähnlichen Gegner spielen* öffnet die Seite Spielen damit. Was den Computer verlässt: die
heruntergeladene Datei, auf Ihren Klick; nichts während einer Partie.

### Praktische Chancen
<!-- en: practical-chances eb04c9e6 -->

*Auf praktische Chancen*, unter den Spielweisen der Karte des Gegners, lässt die Engine mit voller Stärke spielen, aber
unter ihren gleich guten Zügen den wählen, gegen den Sie sich am schwersten tun: In einem ausgeglichenen Endspiel halten
Dutzende Züge 0,00, und sie spielt den, der Ihnen die meisten verlierenden Antworten lässt.

- **Ihre Züge**: die innerhalb von 0,10 Bauern von ihrem besten oder, mit 5 Steinen oder weniger und Tablebases auf
  Ihrer Festplatte, die, die das Ergebnis der Tablebases halten. Für jeden werden Ihre Antworten durchsucht: Eine, die
  einen Bauern oder mehr hinter Ihrer besten Antwort liegt oder das Ergebnis der Tablebases ändert, verliert.
- **Ihre Antworten gewichtet**: Mit Maia-3 in Ihrem Profil (siehe [Ein menschenähnlicher
  Gegner](#ein-menschenähnlicher-gegner)) zählt jede Antwort nach dem Anteil der Spieler Ihrer Wertung (der der Seite
  Spielen, *Auf Ihrem Niveau* oder gewählt), die sie spielen würden; ohne Maia-3 zählt jede einfach, und eine direkte
  Drohung wiegt zu schwer (ein Bauer greift einen Springer an: jede Antwort außer dem Springerzug verliert). Die
  Stärke-Karte bietet Maia-3 dann an Ort und Stelle an, *Herunterladen · Enter*; sonst wird dafür nichts
  heruntergeladen.
- **Solange sie nicht schlechter steht** (−0,30 oder besser): keine Wiederholung einer Stellung der Partie, kein totes
  Remis (durch die Regeln oder durch die Tablebases nach einem Schlagzug), kein zurückgegebenes Material, solange ein
  anderer ihrer Züge es vermeidet. Steht sie schlechter, spielt sie ihren besten Zug; gewinnt sie (ein Matt oder ein
  Gewinn laut Tablebases), spielt sie ebenfalls ihren besten Zug, damit ein Gewinn verwertet und nicht hinausgezögert
  wird.
- **Die Zeit der Engine**: was sie für den Zug ohnehin bräuchte, ein Drittel, um ihre Züge zu finden, die so gut sind
  wie ihr bester (höchstens 10 Linien), der Rest, um Ihre Antworten auf höchstens 8 davon abzuwägen; mit den Tablebases
  ein Augenblick. Sie rechnet nicht in Ihrer Bedenkzeit; *Jetzt ziehen* spielt die beste bisher abgewogene Wahl.

Sie braucht eine Engine mit einer Einstellung `MultiPV`: Ohne sie sagt es die Karte, und die Engine spielt ihren besten
Zug. Ihre Stärke ist ihre volle Stärke: kein Schieberegler, kein Niveau am Ende zu wählen, und die Partie zählt nicht
für Ihre Wertung; ihr Tag `Strength` ist `full, practical chances`. *Diese Stellung gegen die Engine spielen* behält
diese Spielweise bei. In den Endspielen des Trainings können praktische Chancen der Gegner sein, mit Tablebases auf
Ihrer Festplatte: der Verteidiger eines gewonnenen Endspiels (unter den Zügen, die das Ergebnis der Tablebases halten,
derjenige, der Ihnen die meisten Wege lässt, den Gewinn zu verschenken) oder der Angreifer eines Remisendspiels (der
Zug, der Ihnen die meisten verlierenden Antworten lässt), siehe [Endspiele gegen die
Tablebases](#endspiele-gegen-die-tablebases). Strg+K *Gegen eine Engine spielen, die auf praktische Chancen spielt*.

### Überlassene Taktiken
<!-- en: tactics-left-to-find 207aed52 -->

*Überlässt Ihnen Taktiken*, unter den Spielweisen der Karte des Gegners, lässt die Engine mit ihrer Stärke spielen (der
Schieberegler gilt) und ab und zu einen Zug, der solide wirkt, Ihnen aber eine Taktik überlässt: Ein einziger Zug von
Ihnen gewinnt. Während der Partie sagt nichts, wann; die Karte der Partie sagt nur, dass sie es tut (*überlässt Ihnen
Taktiken: mittel, höchstens eine pro Partie*).

- **Die Taktik**: *leicht*, der Gewinnzug schlägt einen ungedeckten Stein oder setzt matt; *mittel*, ein Schach oder ein
  Schlagzug, der eine Kombination einleitet; *schwer*, ein stiller Zug. Nur die gewählte Art wird überlassen.
- **Wie viele**: *höchstens eine pro Partie* oder *wann immer möglich (höchstens eine alle 8 Züge)*.
- **Wann**: nur in einer umkämpften Partie (ihre Bewertung innerhalb von 2 Bauern), von Zug 10 bis Zug 40. Einer ihrer
  Züge kommt in Frage, wenn er auf den ersten Blick solide wirkt (innerhalb eines Bauern vom besten, einen Zug tief) und
  danach Ihr bester Zug 2 Bauern oder mehr gewinnt, während der nächste höchstens 0,5 gewinnt. Kein Zurückschlagen auf
  dem gerade geschlagenen Feld, keine Flucht aus einem Schach mit drei Zügen oder weniger: Die findet jeder.
- **Die Zeit**: Die Analyse-Engine prüft ihre Züge, auf einem Thread (ohne eine das Programm des Gegners selbst mit
  voller Stärke), in der eigenen Zeit der Engine: höchstens die Hälfte der Zeit, die der Zug bräuchte, ihrer Uhr
  angerechnet. Sie rechnet nicht in Ihrer Bedenkzeit. Eine Engine für die Prüfungen ohne Einstellung `MultiPV` kann sie
  nicht abwägen: Die Partie geht ohne Taktiken weiter, und die Karte sagt, warum.

Gemessen an 30 Lichess-Partien: 0,7 Gelegenheiten pro Seite und Partie, meist schwer oder mittel; eine leichte ist
selten. Bei schneller Bedenkzeit haben die Prüfungen weniger Zeit, und es kommen weniger.

Am Ende, unter dem Ergebnis: *Die Engine hat Ihnen 2 Taktiken überlassen: 1 gefunden, 1 verpasst*, eine Zeile für jede
(*Zug*, *Zug der Engine*, *Der Gewinnzug* und was er gewinnt, *Sie*: *gefunden* oder Ihr Zug und seine Bewertung,
*verpasst*); ein Klick, oder ↓ und dann Enter, öffnet ihre Stellung auf dem Brett, den Gewinnzug als Variante mit seiner
Fortsetzung. Kam keine der gewählten Art: *In dieser Partie kam keine Chance dieser Art vor.* Jede verpasste wird zu
einer Karte der Wiederholung des Tages, wie Ihre Fehler: ihre Stellung, in der ein einziger Zug gewinnt (siehe [Die
Wiederholung des Tages](#die-wiederholung-des-tages)). Die gespeicherte Partie hat einen Kommentar nach jeder
(*Absichtlich überlassen: 30.Txg6 gewann eine Figur (+3.10).*), die Gewinnfortsetzungen der verpassten als Varianten und
die Tags `Chances` und `ChancesFound`, ihre Anzahlen.

Die Partie wird nicht für Ihre Wertung gewertet (die Engine macht absichtlich Fehler); ihre Ergebnisse werden unter dem
Ende getrennt gezählt (*1 Partie mit überlassenen Taktiken, getrennt gezählt: 1 von 2 gefunden*). In einer mit einem
Ziel gespielten Stellung wird keine Taktik überlassen, ebenso wenig in einer Variante. Strg+K *Gegen eine Engine
spielen, die Ihnen Taktiken überlässt*.

### Die Bemerkungen des Gegners
<!-- en: the-opponents-remarks c6f1a7e6 -->

*Bemerkungen des Gegners während der Partie*, auf der Karte der Vorgabe der Seite Spielen (anfangs aus), lässt den
Gegner während der Partie sprechen: kurze eigene Sätze, unter seinem Namen über dem Brett.

- **Die Eröffnung**, einmal, in den ersten fünfzehn Zügen, wenn der Katalog sie benennt, und nur aus der üblichen
  Ausgangsstellung: *Modern Defense: eine kämpferische Wahl. Das gefällt mir.*
- **Ein guter Zug von Ihnen gelobt**: der einzige, der hält (der nächstbeste einen Bauern oder mehr schlechter, in einer
  noch nicht entschiedenen Partie), ein Opfer, das aufgeht (1,5 Bauern oder mehr gegeben, die Bewertung innerhalb von
  0,3 vom besten), oder eine überlassene Taktik, die Sie gefunden haben (siehe [Überlassene
  Taktiken](#überlassene-taktiken)): *Gut gesehen, Sc7+: eine Gabel.* Nie ein Zurückschlagen und nie die Flucht aus
  einem Schach mit drei Zügen oder weniger.
- **Seine Stimmung**, nach seinem Zug, wenn seine eigene Bewertung einen oder drei Bauern überschreitet, in die eine
  oder die andere Richtung, manchmal mit einer Tatsache der Stellung: *Mein Freibauer auf d3 könnte weit kommen. Es
  läuft für mich.*
- **Eine Warnung**, nach seinem Zug, wenn in der Partie Hinweise erlaubt sind: eine Figur von Ihnen, die er gewinnen
  könnte, oder ein Matt, das er droht; die Figur genannt, nie der Zug: *Vorsicht, nichts deckt Ihren Springer auf c3.*

Höchstens eine alle drei Ihrer Züge, keine, solange Ihre Uhr weniger als 30 Sekunden hat; nach einem Zug, der Ihnen eine
Taktik überlässt, nichts, bis Sie geantwortet haben. Eine Bemerkung bleibt zwei Ihrer Züge lang unter seinem Namen
stehen, oder bis zur nächsten; die Karte der Partie behält die letzten drei, jede mit ihrem Zug und ihrer Art (*12.
seine Stimmung*). Nichts davon wird in die gespeicherte Partie geschrieben, gesprochen oder als Ton gespielt. Strg+K
*Bemerkungen des Gegners ausschalten* (oder *einschalten*) wirkt während einer Partie ab seinem nächsten Zug und setzt
auch das Kästchen der Seite Spielen.

Die Bemerkungen sind ein Hilfsmittel: *Diese Partie werten*, angehakt, sperrt sie, und eine Partie, die gewertet werden
könnte, wird es mit ihnen nicht (*Nicht gewertet: Die Bemerkungen des Gegners während der Partie sind ein Hilfsmittel.*;
die Karte der Partie: *nicht gewertet: Die Bemerkungen des Gegners sind ein Hilfsmittel*). Nie, während eine Ihrer
Partien auf Lichess gespielt wird, und nie in einer Variante (ihre Sätze entstehen aus Fakten des Schachs). Kein
Sprachmodell: Die Fakten stammen aus den Detektoren des Kommentars, die Stimmung aus der eigenen Suche der Engine (aus
der Erwartung von Maia-3 an die Partie), das Lob von der Analyse-Engine, die Ihre Züge abwägt, während Sie nachdenken,
auf einem Thread, höchstens 3 Sekunden; ohne Analyse-Engine wird nur eine gefundene Taktik gelobt.

### Die Partie gegen die Engine
<!-- en: the-game-against-an-engine 5507f658 -->

*Spielen* bringt die Partie auf die Seite Brett, in einer Ansicht fürs Studium: das Brett zu Ihrer Seite gedreht, die
Uhren laufen in den Streifen der Spieler (der der Engine mit ihrer Stärke), und über der Spalte die Karte der Partie:
der Gegner und seine Stärke (*Gegen Gaia 4.5.1 · Elo 1600*), die Bedenkzeit und seine Eröffnungen, wer am Zug ist, dann
*Jetzt ziehen · Alt+M*, während die Engine sucht, *Pause · P*, *Remis anbieten*, *Aufgeben…*, *Zurücknehmen · Strg+Z*,
*Hinweis · Alt+H (noch 3)*, *Stopp*. Eine Turnierpartie nennt das Turnier und ihre Runde (*Turnier im Dezember · Runde
3*); eine gewertete Partie sagt es (*Gewertet für Ihre Wertung gegen Engines: keine Zugrücknahme, kein Hinweis, keine
Warnung, keine Bemerkungen; die Hilfsmittel kommen mit dem Ergebnis zurück.*).

- Spielen Sie Ihre Züge auf dem Brett oder tippen Sie sie ein: Der erste Buchstabe eines Zugs öffnet das Feld, Enter
  spielt ihn.
- **Die Hilfsmittel sind bis zum Ende ausgeblendet**: die Tabs Analyse, Baum, Referenzen und Fragen, die Analyse
  (Alt+A), die Drohung, die Analyse der Partie (Alt+G), die Tablebases und der Assistent. Auch die Engine zeigt nichts
  von ihrer Suche: Die Bewertungen kommen mit der beendeten Partie. *Zeigen*, in der Karte oder anstelle eines Tabs,
  gibt sie während der Partie zurück, die dann als *mit Hilfsmitteln* markiert wird; eine gewertete Partie hat kein
  *Zeigen*.
- *Zurücknehmen* (Strg+Z) nimmt Ihren letzten Zug und die Antwort der Engine zurück, oder Ihren Zug, während die Engine
  nachdenkt, die Uhren wie zuvor: gezählt und in der Partie vermerkt.
- *Hinweis* (Alt+H): wenn Sie am Zug sind, die Hinweisleiter aus einer Sekunde Suche der Analyse-Engine (siehe
  [Hinweise, Stufe für Stufe](#hinweise-stufe-für-stufe)): der Moment, die Idee, die Figur blau eingekreist, dann der
  Zug als grüner Pfeil, für jede Stufe erneut Alt+H. Drei Stellungen pro Partie: Die in einer Stellung erstiegenen
  Stufen zählen als ein Hinweis, in der Partie vermerkt.
- **Die Warnung vor einem verlierenden Zug**, wenn auf der Seite Spielen gewählt: Während Sie nachdenken, wägt die
  Analyse-Engine jeden legalen Zug ab, auf einem Thread, und hält an, während die Engine spielt. Ein Zug, den Sie
  spielen, geht an die Engine, außer er verliert gegenüber dem besten 2 Bauern oder mehr oder verwandelt einen Gewinn in
  ein Remis oder eine Niederlage oder ein Remis in eine Niederlage (ein Gewinn über 90 % der Chancen, ein Remis zwischen
  30 und 70 %, eine Niederlage unter 10 %, damit eine kleine Änderung keine Grenze überschreitet); ein Zug, der einen
  Gewinn hält, wird nie zurückgehalten. Ein zurückgehaltener Zug bleibt als orangefarbener Pfeil stehen, und ein Band
  über dem Brett sagt, was er verliert, und die Antwort der Engine (*12.Bg5 verliert eine Figur: 12…hxg5.*): *Noch
  einmal überlegen · Esc* nimmt ihn zurück, die Warnung gezählt; *Trotzdem spielen · Enter* spielt ihn, und die Partie
  sagt danach *Trotz der Warnung gespielt.* Ein Zug, der gespielt wird, bevor die Suche tief genug ist, wartet höchstens
  1,5 Sekunden auf sie (*Ihr Zug wird abgewogen, bevor die Engine ihn sieht…*), Ihre Uhr läuft. Die Karte zählt die
  bisherigen Warnungen.
- *Jetzt ziehen* (Alt+M oder Strg+K *Die Engine sofort ziehen lassen*), während die Engine sucht: Sie bricht ihre Suche
  ab und spielt sofort den besten gefundenen Zug; die verbrauchte Zeit bleibt verbraucht.
- *Pause* (P oder Strg+K *Partie pausieren*): Beide Uhren halten an, und ein Band über dem Brett sagt, seit wann
  (*Pausiert · beide Uhren seit 4 s angehalten · P oder Fortsetzen macht weiter*). Die Suche der Engine hält an und
  beginnt auf derselben Stellung neu, wenn Sie fortsetzen, ihre Uhr so, wie sie stand: Die Zeit, die sie verbraucht
  hatte, bleibt wie Ihre verbraucht. Währenddessen wird nichts gespielt, keine Zugrücknahme, kein Hinweis, kein
  Remisangebot. Erneut P, *Fortsetzen · P* oder Strg+K *Partie fortsetzen* macht weiter. Eine gewertete Partie verbirgt
  das Brett während der Pause, wie bei einer Hängepartie mit versiegeltem Abgabezug (*Während der Pause verborgen*). Die
  Partie schreibt, wie viele Pausen sie hatte (`Pauses`).
- *Remis anbieten*: Die Engine antwortet mit ihrem nächsten Zug. Sie nimmt das Remis an, wenn sie mattgesetzt wird oder
  klar schlechter steht oder wenn sie nicht besser steht, sobald 20 Züge gespielt sind; ein Zug aus ihren Eröffnungen
  lehnt es ab. Maia-3 hat ihre eigene Regel (siehe [Ein menschenähnlicher Gegner](#ein-menschenähnlicher-gegner)).
- *Aufgeben…* verlangt innerhalb weniger Sekunden Enter oder einen zweiten Klick; *Stopp* beendet die Partie ohne
  Ergebnis, so gespeichert, wie sie ist.
- Wo die Eröffnungen der Engine endeten, sagt es die Notation (*Ende Ihres Repertoires · dann die Engine*).
- Mit Perioden oder einer Verzögerung sagt die Zeile unter dem Brett, wo Ihre Uhr steht (siehe
  [Bedenkzeiten](#bedenkzeiten)); die Bemerkungen des Gegners erscheinen unter seinem Namen (siehe [Die Bemerkungen des
  Gegners](#die-bemerkungen-des-gegners)).

Das Schließen von RookStudio während der Partie bewahrt sie auf: Beim nächsten Start ist sie wieder auf der Seite Brett,
ihre Uhren warten, bis Sie sie fortsetzen (*Fortsetzen*, Enter) oder beenden (*Beenden*); eine pausierte Partie kommt
dann pausiert zurück, P oder Enter macht weiter. Eine inzwischen auf dem Brett geöffnete andere Partie lässt Ihre
weiterlaufen, Ihre Uhr läuft, wenn Sie am Zug sind: *Zurück zur Partie* holt sie zurück.

### Nach der Partie
<!-- en: after-the-game a9e13ea6 -->

Am Ende kommen die Hilfsmittel zurück, und die Karte sagt, wie die Partie endete (*Remis: dreifache
Stellungswiederholung, bei Zug 34*, der Zug ab der eigenen Nummer des Beginns gezählt), gegen wen und wie: die Stärke,
Ihre Farbe, die Bedenkzeit, die Zugrücknahmen, die Hinweise, die Warnungen, mit oder ohne Hilfsmittel; bei einer
gewerteten Partie die neue Wertung unter dem Ergebnis (*1529 (−16)*, siehe [Ihre Wertung gegen
Engines](#ihre-wertung-gegen-engines)). Die Partie wird in der Datenbank **Meine Partien gegen Engines** gespeichert,
die bei der ersten Partie angelegt wird, mit ihren Einstellungen in ihren Tags: `Strength` (`UCI_Elo 1800`,
`nodes 1000`, `full`, `Maia-3 5M 1500`, `full, practical chances`), `Openings` (`repertoire Najdorf`, `database Mine`,
`databases`, `player Somebody`, `book Human`, `engine`), `Handicap` (`knight b8`, mit der Ausgangsstellung),
`Takebacks`, `Hints`, `Warnings` (wenn die Warnung eingeschaltet war), `Aids`, `Pauses`; `WhiteElo` und `BlackElo` bei
einer gewerteten Partie, `Variant` bei der einer Variante. Strg+S speichert sie nach einer Änderung wieder dorthin.

- *Auswerten* (Enter): die Analyse der Partie, wie Alt+G sie macht (siehe [Die Auswertung einer
  Partie](#die-auswertung-einer-partie)); sobald sie ausgewertet ist, werden Ihre Fehler darin zu Übungen (siehe [Ihre
  Fehler als Übungen](#ihre-fehler-als-übungen)), wenn Ihre Namen sagen, dass die Partie Ihre ist (siehe [Ihre
  Namen](#ihre-namen)). Die Partie einer Variante hat keine: Die Auswertung kennt nur Schach.
- *Revanche, mit vertauschten Farben*: dieselbe Wahl, die andere Farbe.
- *Einstellungen ändern*: die Seite Spielen.
- *Schließen*: Die Partie bleibt wie jede Partie auf dem Brett.

Eine Turnierpartie hat anstelle der Revanche Ihren Stand im Turnier und *Nächste Partie · Enter* (siehe [Ein eigenes
Turnier](#ein-eigenes-turnier)). Gegen eine Engine, die Ihnen Taktiken überlässt, stehen die überlassenen Taktiken unter
der Karte (siehe [Überlassene Taktiken](#überlassene-taktiken)).

Darunter **Ihre Partien gegen diese Engine auf dieser Stufe**: gewonnen, remis und verloren, die mit Hilfsmitteln
getrennt und nicht gezählt, die mit einem von der Warnung zurückgehaltenen Zug, die mit einem Ziel gespielten Stellungen
und die Partien mit überlassenen Taktiken getrennt gezählt, die Partien einer Variante getrennt von denen des Schachs,
und wo Sie die letzte verloren haben (*ein Turmendspiel*), mit der Angabe, ob sie unter Ihren Übungen ist. Die nächste
Stufe wird dort oder auf der Seite Spielen gewählt: Nichts steigt von selbst. Nach einer gewerteten Partie steht dort
Ihre Wertung gegen Engines, mit *Auf Ihrem Niveau* für die nächste Partie; auf praktische Chancen ist kein Niveau zu
wählen. Jede Partie ist außerdem eine Zeile von `play/games.jsonl` im Profil.

### Ihre Wertung gegen Engines
<!-- en: your-rating-against-engines 53ff01fd -->

Ihre Partien gegen Engines können Ihnen eine eigene Wertung geben, getrennt von der von Lichess und der der Aufgaben,
nur auf diesem Computer. Über *Spielen* zeigt sie die Karte **Ihre Wertung gegen Engines** (*1540*, dann *± 72 · 30
Partien · −38 in 30 Tagen* und ihre Kurve) oder *noch keine: ab 1500* (*ab Ihrer Lichess-Schnellschachwertung (1620)*
mit einem verknüpften Konto), mit *Der Verlauf ›*.

**Diese Partie werten**, darunter, anfangs angehakt, wird angeboten, wenn die Partie gewertet werden kann, mit dem, als
was der Gegner zählt (*Gaia 4.5.1 zählt als 1500, die eingestellte Elo (UCI_Elo).*); wenn nicht, ist es ausgegraut und
sagt, warum (*Nicht gewertet: eine Partie mit Vorgabe.*). Eine Partie wird gewertet, wenn:

- ihr Gegner eine angegebene Stärke hat: eine über ihre Elo eingestellte Engine (`UCI_Elo`) oder Maia-3 mit einer
  Wertung, die als ihre gegen Engines gemessene Stärke zählt (siehe unten);
- sie aus der Ausgangsstellung gespielt wird, so wie sie kommt: kein Ziel, keine Vorgabe (ihre Eröffnungen aus einem
  Buch oder einer Datenbank sind in Ordnung);
- beide Seiten dieselbe Bedenkzeit haben, mindestens 3 Minuten pro Spieler, gemessen als die Zeit für 40 Züge: die
  Grundzeit plus 40-mal das Inkrement (Perioden so, wie sie innerhalb dieser 40 Züge kommen, eine Verzögerung wie ein
  Inkrement, eine feste Zeit pro Zug 40-mal): 3 + 0 zählt, 2 + 1 nicht;
- sie mit einem Ergebnis endet: Matt oder Remis nach den Regeln, Ihre Aufgabe, ein vereinbartes Remis, eine
  Zeitüberschreitung auf einer der beiden Seiten.

Nicht gewertet: eine Engine mit voller Stärke oder mit Knoten pro Zug (ihre Stärke ist auf Ihrer Skala nicht bekannt),
ein Modell von Maia-3, das RookStudio nicht benennt (eine andere Datei als sein 5M und sein 23M: nicht gemessen),
praktische Chancen, überlassene Taktiken, ein Ziel, eine Vorgabe, ungleiche Bedenkzeiten, eine Seite ohne Uhr,
Chess960, ein anderer Beginn (die Stellung des Bretts, eine Bauernpartie), eine Variante, eine abgebrochene Partie, eine
Engine, die abbricht oder einen illegalen Zug spielt, eine Partie, in der Sie nicht gezogen haben; und nie eine Partie
auf Lichess.

**Maia-3 zählt als ihre gegen Engines gemessene Stärke**, nicht als ihre Wertung, die eine Lichess-Wertung ist (*Maia-3
mit 1900 spielt wie Spieler mit einer Wertung von 1900; Ihre Partie zählt als 1440 gegen Engines (ihre Stärke, gemessen
gegen eine über ihre Elo eingestellte Engine).*). Jede Einstellung jedes Modells spielte 100 Partien gegen Gaia 4.5.1,
über seine Elo eingestellt, bei 15 + 10; die Tabelle rechnet linear zwischen den gemessenen Einstellungen, auf 10
gerundet, und noch einmal zwischen zwei ihrer Spalten für eine Einstellung in Schritten von 50:

| Maia-3 eingestellt auf | 600 | 1100 | 1500 | 1900 | 2200 | 2600 |
|---|---|---|---|---|---|---|
| Das 5M zählt als | 600 | 1230 | 1330 | 1440 | 1530 | 1570 |
| Das 23M zählt als | 600 | 1260 | 1360 | 1510 | 1610 | 1610 |

Jeder Wert ist auf 40 bis 50 Punkte genau bekannt, 100 unter 1100. Über 2200 bringt eine höhere Einstellung wenig:
Maia-3 sucht nicht und kommt gegen Engines nicht über etwa 1600 hinaus. Stockfish, über seine Elo eingestellt, schätzt
sie 80 bis 180 Punkte niedriger ein: Das sind Stärken auf der Skala von Gaia, so wie die Elo der Engines auf der ihrer
Autoren liegen. Das gezählte Modell ist das, welches spielt (das 5M, solange keines heruntergeladen ist). Der gezählte
Wert wird mit der Partie gespeichert, wenn sie endet, damit eine spätere Tabelle Ihre Wertung nicht umschreibt. Die
Partien gegen Maia-3, die eine frühere Version nicht gewertet hat, bleiben ungewertet, eine von damals aufbewahrte
Partie eingeschlossen; Ihre von einer früheren Version gegen Maia 1 gewerteten Partien bleiben mit ihrer Einstellung in
Ihrer Wertung, und eine gegen Maia 1 aufbewahrte Partie, bei ihrem Beginn gewertet, wird von Maia-3 weitergespielt,
gewertet nach der Tabelle für das Modell, das ihr Ende spielt.

**Angehakt sind die Hilfsmittel** für die Partie gesperrt: keine Zugrücknahme, kein Hinweis, keine Warnung vor einem
verlierenden Zug, keine Bemerkungen, kein *Zeigen*. Die Karte der Vorgabe graut sie aus (sie kommen zurück, wenn der
Haken entfernt wird); Strg+Z, Alt+H und Strg+K sagen es (*gesperrt: eine gewertete Partie*). Die Analyse, der Baum, die
Tablebases und der Assistent kommen mit dem Ergebnis zurück, wie in jeder Partie, und die Pause verbirgt das Brett
(siehe [Die Partie gegen die Engine](#die-partie-gegen-die-engine)). Das Schließen von RookStudio bewahrt die Partie für
den nächsten Start auf, weiterhin gewertet; *Stopp* beendet sie ohne Ergebnis, nicht gewertet.

**Die Skala** ist Glicko-2, wie Ihre Aufgabenwertung: Sie beginnt bei Ihrer Lichess-Schnellschachwertung, wenn ein Konto
verknüpft ist, sonst bei 1500, ± 350, und das *±* sagt, wie sicher sie ist, breit während der ersten Partien. Jede
Partie zählt gegen das, als was der Gegner zählt, ± 50. Eine auf 1500 eingestellte Engine ist kein Spieler mit 1500
(ihre Skala ist die ihrer Autoren, gegen andere Engines gemessen): Daher heißt die Wertung *gegen Engines*, getrennt
von Ihren anderen Wertungen. Sie wird aus den Partien von `play/games.jsonl` im Profil neu berechnet; nichts wird
gesendet, und kein Konto ist nötig. Eine gewertete Partie wird mit `WhiteElo` und `BlackElo` gespeichert: Ihrer Wertung
vor ihr und dem, als was der Gegner gezählt hat.

**Auf Ihrem Niveau**, ein Chip der Stärke-Karte (*Auf Ihrem Niveau · 1540*), stellt `UCI_Elo` der Engine auf Ihre
Wertung ein, innerhalb des Bereichs, den die Engine spielt (die Karte sagt es, wenn Ihre Wertung außerhalb liegt), und
folgt Ihrer Wertung nach jeder gewerteten Partie; der Schieberegler, *Volle Stärke* oder ein am Ende gewähltes Niveau
verlässt es. Wie ein Mensch ist es Maia-3 mit Ihrer Wertung, auf 50 gerundet. Ohne Wertung nimmt es Ihre
Lichess-Schnellschachwertung, sonst 1500.

**Der Verlauf**, über *Der Verlauf ›*, die Kachel der Startseite, das Ende einer gewerteten Partie oder Strg+K *Ihre
Wertung gegen Engines*, nimmt den Platz der Seite ein: die Wertung, ihr ±, die gewerteten Partien, gewonnen, remis und
verloren, die Veränderung in 30 Tagen; ein Diagramm über *30 Tage* oder *gesamt*, eine Markierung für jede Partie
(gewonnen in Blau, remis in Grau, verloren in Orange), ihre Einzelheiten unter dem Mauszeiger; ein Klick auf eine
Markierung, oder die Pfeiltasten und dann Enter, öffnet ihre Partie auf dem Brett; die letzten gewerteten Partien
(*Gaia 4.5.1 bei 1550*, *Maia-3 1900, gezählt als 1440*), ein Klick auf eine Zeile öffnet ihre Partie; *Was zählt*,
*Die Skala* und *Auf Ihrem Niveau* (*Wählen · 1540*). Esc oder *‹ Die Seite Spielen* geht zurück.

Am Ende einer gewerteten Partie *1529 (−16)* unter dem Ergebnis, mit dem ± und dem, als was der Gegner gezählt hat;
unter den Partien des Niveaus die Wertung danach und *Auf Ihrem Niveau · 1529* für die nächste Partie. Ab 5 gewerteten
Partien hat die Startseite eine Kachel **Gegen Engines**, neben den Lichess-Wertungen (sonst allein): die Wertung, die
Partien, die Kurve der letzten zwanzig und die Veränderung in 30 Tagen; ein Klick öffnet den Verlauf. Strg+K *Eine
gewertete Partie auf Ihrem Niveau spielen* stellt eine Engine über ihre Elo auf Ihr Niveau ein (anstelle von
praktischen Chancen oder überlassenen Taktiken, die nicht zählen, und von Maia-3, die zählt, aber gegen Engines nicht
über etwa 1600 hinauskommt) und startet die Partie, es sei denn, etwas anderes an der Wahl verhindert die Wertung: Die
Seite Spielen sagt dann, was.

### Eine Stellung spielen
<!-- en: playing-a-position 635fbacb -->

Eine Stellung Ihrer Partien, einer Studie oder eines Buchs lässt sich mit einem Ziel gegen die Engine ausspielen, jeder
Ihrer Züge sofort am besten Zug der Engine gemessen. Strg+K *Diese Stellung gegen die Engine spielen* auf der Seite
Brett oder die Karte *Eine Stellung spielen* des Teils Heute öffnet die Seite Spielen mit der Stellung der Seite Brett,
Sie spielen die Seite am Zug. Ihre Karte **Das Ziel** schlägt eines vor, sobald die Analyse-Engine den Anfang eine
Sekunde lang auf einem Thread angesehen hat: ab +3 für Sie *Gewinnen*; ab +1 *Vorteil halten*; sonst *Remis halten*. Ein
Klick ändert es, oder seine Spanne (*Über*), und *Keines: eine Partie* spielt eine gewöhnliche Partie; *Spielen* (Enter)
startet. Ein Ziel braucht eine Engine für die Analyse, und Chess960 und die Varianten haben keines: Aus der Partie einer
Variante öffnet sich die Seite Spielen mit ihrer Variante und der Stellung, ohne Ziel (siehe
[Schachvarianten](#schachvarianten)).

- **Gewinnen**: bis zum Matt oder zu einem Gewinn, den die Tablebases auf Ihrer Festplatte bestätigen; bis zum Ende
  gespielt. Gescheitert durch ein Remis oder eine Niederlage, oder wenn die Bewertung 3 Ihrer Züge in Folge unter +1
  bleibt.
- **Vorteil halten**, über 4, 8, 12 (vorgeschlagen) oder 20 Ihrer Züge, oder bis zum Ende: erreicht, sobald sie gespielt
  sind und die Bewertung nach dem letzten noch +1 oder mehr ist, oder durch einen Gewinn vorher; gescheitert unter +1
  für 3 Züge in Folge, unter +1 am Ende oder durch ein Remis oder eine Niederlage.
- **Remis halten**, über dieselben Spannen: erreicht durch ein Remis, durch Regel oder vereinbart, durch einen Gewinn,
  oder sobald die Züge gespielt sind und die Bewertung nach dem letzten noch −1 oder mehr ist; gescheitert durch eine
  Niederlage, unter −1 für 3 Züge in Folge oder unter −1 am Ende.

Die Bewertung ist die der Analyse-Engine nach jedem Ihrer Züge. Bis zum Ende wird *Vorteil halten* durch einen Gewinn
erreicht und *Remis halten* durch ein Remis oder einen Gewinn.

Sie wird wie jede Partie gegen eine Engine gespielt (siehe [Die Partie gegen die Engine](#die-partie-gegen-die-engine)),
immer mit ihren drei Hinweisen, der Gegner in der gewählten Spielweise (*Wie ein Mensch*, *Auf praktische Chancen*),
außer bei den überlassenen Taktiken, die ein Ziel ausschaltet. Während Sie nachdenken, wägt die Analyse-Engine jeden Zug
ab, auf einem Thread, nie während die Engine spielt; ein Zug, der gespielt wird, bevor sie ihn beurteilen konnte, wartet
höchstens 1,5 Sekunden auf sie. Die Spalte zeigt das Ziel, wie weit es ist (*4 von 12 Zügen*), die Bewertung zu Beginn,
eine Warnung, solange Sie unter der Linie sind (*unter +1 für 2 von 3 Zügen*), und eine Zeile für jeden Ihrer Züge:
seine Einstufung, *der beste*, *ausgezeichnet*, *gut*, *Ungenauigkeit*, *Fehler* oder *grober Fehler*, und die Bauern,
die er verlor, mit *Der beste: 11.O-O-O (+2.80)* ab einer Ungenauigkeit; dann, was er verändert hat und was die Antwort
der Engine verändert hat, nur wenn sich eine Tatsache ändert: eine Mattdrohung, Material, eine Gabel, die Drohung, eine
Figur zu gewinnen, eine gesetzte oder aufgehobene Fesselung, die Rochade und der Schutz des Königs, Frei-, isolierte,
Doppel- und rückständige Bauern, ein Entwicklungsvorsprung, ein Turm auf einer offenen Linie oder der siebten Reihe, ein
Springer auf einem Vorposten (*Fesselt Springer auf f6 an Dame auf e7.*). Die Einstufung ist das Urteil der Auswertung
(siehe [Die Auswertung einer Partie](#die-auswertung-einer-partie)): die Chancen, die ein Zug gegenüber dem besten
kostet, 5 Punkte eine Ungenauigkeit, 10 ein Fehler, 15 ein grober Fehler, oder was er die Stellung kostet; der eigene
Zug der Engine ist der beste, ein Zug, der weniger als 2 Punkte verliert, ausgezeichnet, die anderen gut. Was sich
geändert hat, stammt aus den Fakten des Kommentars, ohne Sprachmodell. Ein Zug, der gespielt wird, bevor die Engine ihn
abwägen konnte, ist *nicht eingestuft*. Strg+Z nimmt einen Zug zurück, gezählt, seine Einstufung gelöscht; Esc (*Das
Ziel aufgeben · Esc*, anstelle von *Stopp*) beendet die Partie dort, so gespeichert, wie sie ist, ihre Züge eingestuft.
Sobald das Ziel entschieden ist, endet die Partie.

Am Ende: das Ziel erreicht oder nicht, und warum (*unter +1 für 3 Ihrer Züge in Folge (Züge 9 bis 11 des Ziels)*); die
Bewertung zu Beginn und nach Ihrem letzten Zug; Ihre Genauigkeit, wie die Auswertung einer Partie sie misst; die Zahl
jeder Einstufung, die Hinweise und die Zugrücknahmen; *Was sich geändert hat, kurz*; und *Zu wiederholen*, Ihre Fehler
und groben Fehler. *Von hier noch einmal spielen* (Enter) spielt denselben Anfang mit demselben Ziel und derselben
Spanne gegen dieselbe Engine, *Die Partie auf dem Brett öffnen* schließt das Ende, *Auswerten* analysiert die Partie.
Die Partie wird bei Ihren anderen Partien gegen Engines aufbewahrt, mit den Tags `Goal`
(`keep the advantage, 12 moves`, `win, to the end`) und `GoalResult` (`reached`, `not reached`), und in den
Ergebnissen der Stufe getrennt gezählt (*2 mit Ziel gespielte Stellungen, getrennt gezählt: 1 erreicht*); das Schließen
von RookStudio während der Partie bewahrt ihr Ziel und ihre Einstufungen für den nächsten Start auf.

Die Stellung vor jedem Fehler oder groben Fehler wird zu einer Karte der Wiederholung des Tages (siehe [Die Wiederholung
des Tages](#die-wiederholung-des-tages)), eine pro Stellung, in `play/positions.json` im Profil aufbewahrt: Sie kommt an
ihrem Tag wieder, von dort gegen die Engine mit demselben Ziel über 4 Züge gespielt (ein *Gewinnen* ist erreicht, wenn
die Bewertung danach noch +3 oder mehr ist), bewertet mit *gut*, wenn das Ziel ohne Fehler und ohne Hinweis erreicht
wird, *schwer* mit einem davon, *noch einmal*, wenn es nicht erreicht wird.

### Schachvarianten
<!-- en: chess-variants c2b3103a -->

Die Zeile *Die Regeln* der Karte **Sie** auf der Seite Spielen spielt Schach, Chess960 oder eine der sieben Varianten
von Lichess gegen eine Engine; das Brett und die Datenbanken lesen, spielen nach und bewahren die Partien dieser
Varianten.

- *Schach*; *Chess960*, seine Ausgangsstellung *zufällig* in jeder Partie oder *nach Nummer*, von 0 bis 959 in der
  Nummerierung nach Scharnagl (518 die übliche Ausgangsstellung), daneben benannt (*Chess960 · Stellung 518*);
- *Three-Check*: Das dritte Schachgebot gewinnt;
- *King of the Hill*: Ein König, der d4, e4, d5 oder e5 erreicht, gewinnt;
- *Racing Kings*: Kein Schach ist erlaubt; der erste König auf der achten Reihe gewinnt;
- *Horde*: Die 36 Bauern von Weiß, ohne König, gegen die Armee von Schwarz;
- *Räuberschach*: Schlagen ist Pflicht; wer nichts mehr hat, gewinnt;
- *Atomschach*: Ein Schlagzug lässt die Figuren ringsum explodieren, nicht die Bauern;
- *Crazyhouse*: Eine geschlagene Figur kommt in die Reserve des Schlagenden und wird dann statt eines Zuges aufs Brett
  eingesetzt.

Unter dem Mauszeiger gibt jeder Chip den Namen bei Lichess und die Regel an. Strg+K hat *Three-Check gegen eine Engine
spielen*, und dasselbe für Chess960 und jede der anderen.

**Die Engine**: Eine Variante wird gegen eine Engine gespielt, die sie kennt, eine, deren Einstellung `UCI_Variant` sie
anbietet (für Chess960 eine mit `UCI_Chess960`); die anderen sind auf der Karte des Gegners ausgegraut, mit Begründung.
Wenn keine Engine Ihrer Bibliothek die Variante spielt, bietet die Karte an Ort und Stelle Fairy-Stockfish an
(*Fairy-Stockfish spielt Three-Check: herunterladen (2.3 MB, GPL-3.0)?*): *Herunterladen* (Enter) holt es aus dem
Release seines Autors auf GitHub, prüft sein SHA-256, testet es mit `uci` und macht es dann zum Gegner für die
Varianten; seine Stärke reicht von 500 bis 2850 Elo. Sein Autor veröffentlicht es für Linux und Windows; unter macOS
gibt es keines zum Herunterladen: Eines, das Sie selbst gebaut oder mit einem Paketmanager installiert haben, wird mit
*Eine Engine von Ihrer Festplatte…* hinzugefügt. Der für die Varianten gewählte Gegner wird getrennt von dem für Schach
aufbewahrt, und eine Spielweise, die eine Variante ausschaltet, kommt mit Schach zurück: Zurück bei *Schach* sind Ihre
Wahlen so, wie Sie sie verlassen haben.

**Was eine Variante ausschaltet**, ausgegraut mit Begründung: die Spielweisen außer *Engine* (Maia-3 hat aus
Schachpartien gelernt; die praktischen Chancen und die überlassenen Taktiken wägen Schachstellungen ab); die Eröffnungen
(Ihre Datenbanken, Repertoires und Bücher enthalten Schach: Die Engine spielt ab dem ersten Zug); das Ziel und die
Vorgabe; die Hinweise und die Warnung vor einem verlierenden Zug (sie stammen aus dem Schach der Analyse-Engine); die
Bemerkungen (aus Fakten des Schachs gemacht); und *Diese Partie werten*, denn Ihre Wertung gegen Engines ist eine
Schachwertung. Was bleibt: die Stärke, die Bedenkzeiten, die Zugrücknahme, die Pause, *Jetzt ziehen* und das Pondern.
Chess960 schaltet nur Maia-3, die Eröffnungen, das Ziel und die Vorgabe aus; auch seine Partien zählen nie für die
Wertung.

**Von**: der Ausgangsstellung der Variante oder *der Stellung des Bretts*, wenn auf dem Brett eine Partie dieser
Variante ist; eine Bauernpartie ist eine des Schachs. Strg+K *Diese Stellung gegen die Engine spielen* auf der Partie
einer Variante öffnet die Seite Spielen mit ihrer Variante und dieser Stellung, Sie spielen die Seite am Zug.

**Die Partie** wird auf dem Brett wie jede Partie gegen eine Engine gespielt (siehe [Die Partie gegen die
Engine](#die-partie-gegen-die-engine)), die Karte nennt die Variante (*Gegen Fairy-Stockfish · Elo 1600 · Three-Check*).
Sie endet nach der eigenen Regel der Variante (*Sie haben gewonnen: das dritte Schachgebot bei Zug 8*), und eine
Zeitüberschreitung ist ein Remis, wenn die andere Seite nicht gewinnen kann. Ihre Hilfsmittel kommen am Ende zurück, die
Analyse durch eine Engine, die die Variante kennt; *Auswerten* ist ausgegraut (*die Auswertung kennt nur Schach*), und
ihre Fehler werden keine Übungen. Sie wird in *Meine Partien gegen Engines* mit ihrem Tag `Variant` gespeichert, ihre
Bilanz getrennt von der des Schachs (*Ihre Partien Three-Check gegen …*), und beim Schließen von RookStudio aufbewahrt.

**Auf dem Brett** öffnet sich eine Partie, deren Tag `Variant` eine der sieben von Lichess nennt (die Schreibweisen von
Lichess und einige andere), nach ihren Regeln, aus einer PGN-Datei, beim Einfügen, aus einer Datenbank oder aus den
letzten Partien. Eine eingefügte FEN, die nur eine Variante schreibt, öffnet sich als Stellung dieser Variante und sagt
es: eine Crazyhouse-Reserve in eckigen Klammern (`[Pn]` nach den Steinen), die gegebenen Schachgebote von Three-Check an
ihrem Ende (`+1+0`).

- **Die Züge**: ein Klick oder Ziehen, wie im Schach; im Räuberschach kann ein Bauer zu einem König werden, den die
  Umwandlung anbietet. Die Reserven von Crazyhouse sind Reihen über und unter dem Brett, jede Figur mit ihrer Anzahl:
  Ein Klick auf eine und dann auf ein Feld setzt sie ein, oder ziehen Sie sie dorthin; getippt setzt `@d6` einen Bauern
  ein und `N@d4` einen Springer, auch in den Buchstaben der Oberfläche (`C@d4` auf Französisch, S@d4 auf Deutsch). Eine
  umgewandelte Figur hat einen Punkt: Geschlagen kommt sie als Bauer in die Reserve.
- **Was gezeichnet wird**: die gegebenen Schachgebote von Three-Check in den Streifen der Spieler (*gegebene
  Schachgebote ●○○*); die vier Zentrumsfelder von King of the Hill umrahmt und der Abstand jedes Königs (*König 2 Felder
  vom Zentrum entfernt*); die achte Reihe von Racing Kings getönt. Unter dem Brett die Variante, ihr Ergebnis und warum
  sie endete (*Three-Check · 1-0 · das dritte Schachgebot*), dann die Regel. Das Brett ist flach: kein 3D, keine
  Bewertungsleiste.
- **Die Notation**: Varianten, Kommentare, Symbole und Markierungen wie im Schach; *FEN kopieren* und *PGN kopieren*
  schreiben die Stellung und die Partie so, wie Lichess es tut (das Tag `Variant`, die Reserve in eckigen Klammern, die
  gegebenen Schachgebote am Ende der FEN), und Strg+S speichert die Partie mit ihrer Variante.
- **Die Analyse**: Der Tab Analyse der Partie einer Variante funktioniert, sobald eine Engine Ihrer Bibliothek sie
  spielt (A oder *Analysieren*): ihre Linien in der Notation der Variante, die Bewertungen aus der Sicht von Weiß, der
  beste Zug als Pfeil, ein Einsetzen blass auf seinem Feld gezeichnet. Sonst sagt der Tab, wie man eine bekommt, und
  bietet Fairy-Stockfish an, wie die Seite Spielen.
- **Was ausgeschaltet bleibt**, mit seinem Grund unter dem Mauszeiger: die Tabs Baum, Referenzen, Fragen und Endspiele
  (der Baum, die Eröffnungsnamen, der Assistent und die Tablebases kennen nur Schach), der Stellungseditor, das freie
  Brett, die Partien zwischen Engines auf dem Brett (*Eine Partie spielen…*), die Auswertung der Partie, die Drohung,
  die Exporte, Lektionen und Videos, das Teilen, die Studien und die Cloud von Lichess, das Training und ein
  elektronisches Brett (es zeigt weder eine Reserve noch die Regeln).

**In den Datenbanken** liest ein Import die Variantenpartien von Lichess nach ihren Regeln, und sie behalten ihre
Variante. Die Spalte *Variante* der Liste (*Spalten…*) nennt sie, auch Chess960, und der Tab *Kopfdaten* des
Suchbereichs hat einen Filter *Variante*: Standardschach, Chess960 oder eine der sieben. Die Suchen, die die Züge
nachspielen (eine Stellung, das Material, ein Muster, ein Manöver, eine Struktur), der Eröffnungsbaum, die Berichte, die
Repertoires und die Neuerungen sind die des Schachs und lassen Variantenpartien beiseite; Dubletten werden unter Partien
derselben Variante gefunden. Ein RookStudio einer früheren Version zeigt die Variantenpartien einer solchen Datenbank
ohne ihre Züge, und sein *Prüfen* meldet sie als anders gelesen: Verwenden Sie dort auf einer solchen Datenbank nie
*Behalten, was lesbar ist* und bearbeiten Sie nicht die Kopfdaten dieser Partien, denn das würde ihre Züge leeren.

### Ein eigenes Turnier
<!-- en: a-tournament-of-your-own 0a444703 -->

Der Teil **Ein Turnier** der Seite Spielen, zwischen *Gegen eine Engine* und *Auf Lichess*, spielt ein eigenes Turnier:
Sie gegen ein Feld von Engines und Maia-3 mit Wertungen um Ihr Niveau herum, Ihre Partien auf dem Brett, eine nach der
anderen und in Ihrem Tempo, die Partien der anderen untereinander im Hintergrund gespielt. Strg+K *Ein eigenes Turnier
beginnen* öffnet seine Karte für ein neues Turnier.

**Die Karte für ein neues Turnier** schlägt alles vor; *Start* (Enter) beginnt das Turnier und sofort Ihre erste Partie:

- **Name**: *Turnier im Dezember*, das `Event` der Partien.
- **Modus**: *Rundenturnier* (jeder Spieler trifft jeden anderen einmal, gepaart nach den Berger-Tabellen der FIDE; bei
  ungerader Zahl ist jeder einmal spielfrei, ohne Punkt), *doppelrundiges Rundenturnier* (die Rückpartien mit
  vertauschten Farben) oder *Schweizer System, 5 Runden* (jede Runde nach den Ergebnissen gepaart, Spieler mit gleich
  vielen Punkten gegeneinander, nie zweimal dieselbe Paarung, solange es sich vermeiden lässt; ein Spieler ohne Gegner
  erhält ein Freilos, einen Punkt), seine Runden im Feld daneben.
- **Die Spieler**: Sie, mit Ihrer Wertung gegen Engines (sonst Ihrer Lichess-Schnellschachwertung, sonst 1500), und 5
  darum herum vorgeschlagene Gegner, von −150 bis +150: über ihre Elo eingestellte Engines und Maia-3 mit einer
  Wertung (sobald sie in Ihrem Profil ist), gemischt, die schwächsten zuerst; eine Engine kann zweimal vorkommen, mit
  zwei Stärken. Die Engine oder Maia-3 jeder Zeile und ihre Stärke lassen sich ändern (die Wertung von Maia-3 in
  Schritten von 50, von 600 bis 2600), *×* nimmt eine weg, *+ Ein Gegner* fügt einen hinzu: mindestens 3 Spieler,
  höchstens 12 (ein Rundenturnier mit 12 verlangt Ihnen bereits 11 Partien ab). *Neu vorschlagen* schlägt das Feld neu
  vor. Eine Engine ohne `UCI_Elo` spielt mit voller Stärke, und Ihre Partien gegen sie zählen nicht.
- **Bedenkzeit**: die Chips der Seite Spielen, *Andere…* eingeschlossen (siehe [Bedenkzeiten](#bedenkzeiten)), für Ihre
  Partien; die der anderen untereinander werden mit 1 + 1 gespielt.
- **Die Regeln**: Schach, Chess960 (eine Ausgangsstellung pro Runde, zufällig oder nach Nummer, für alle Partien der
  Runde gleich) oder eine Variante, die jeder Gegner spielen muss (Maia-3 kennt nur Schach), siehe
  [Schachvarianten](#schachvarianten).
- **Die Wertung**: *Ihre Partien für Ihre Wertung zählen (ohne Hilfsmittel, wie auf der Seite Spielen)*, angehakt, zählt
  jede Partie wie eine gewertete Partie der Seite Spielen, gegen die angegebene Stärke ihres Gegners, Maia-3 als ihre
  gegen Engines gemessene Stärke (siehe [Ihre Wertung gegen Engines](#ihre-wertung-gegen-engines)); nicht angehakt
  haben Ihre Partien die Hilfsmittel der Seite Spielen. Ihre Partien werden mit den eigenen Eröffnungen der Engines
  gespielt, ohne Vorgabe und ohne Ziel.

**Das Turnier** hat dann seine Karte im Teil, mit einem Chip für jedes Turnier (*Turnier im Dezember · Runde 3 von 5*,
und *+ Ein neues Turnier*):

- sein Modus, seine Spieler, seine Bedenkzeit, seine Regeln, seine Runde und sein Beginn; ein mit Maia 1 begonnenes
  Turnier sagt einmal, dass seine Maia-Spieler jetzt als Maia-3 spielen, mit denselben Wertungen;
- **die nächste Partie**: *Runde 3: Sie sind dran, gegen Maia-3 1600, mit Weiß* und *Spielen · Enter* (*Zurück zu ihr*
  oder *Fortsetzen* für eine aufbewahrte Partie); worauf die Runde wartet (*die 2 weiteren Partien der Runde sind
  beendet (0-1, ½-½); Runde 4 beginnt nach Ihrer*); ob sie gewertet wird (*Zählt für Ihre Wertung.* oder gegen Maia-3
  *Zählt für Ihre Wertung: Maia-3 mit 1600 zählt als 1360 gegen Engines.*); die laufenden Partien der Engines;
- **die Tabelle**: Platz, Spieler, Stärke, Punkte, Partien, Siege, Remis und Niederlagen, *SB* und im Schweizer System
  *BH*: nach Punkten geordnet, dann Sonneborn-Berger, dann die Partien der Punktgleichen untereinander; im Schweizer
  System nach Punkten, dann Buchholz, dann Sonneborn-Berger;
- **die Kreuztabelle**: Ein Klick auf ein Ergebnis öffnet diese Partie auf dem Brett; ein Klick auf Ihre noch zu
  spielende Partie spielt sie;
- **die Runden**: jede Partie mit ihrem Ergebnis oder *noch zu spielen*, *läuft*, *wartet*; die spielfreien Runden und
  die Freilose, die aufgegebenen Partien.

**Ihre Partien** werden wie jede Partie gegen eine Engine gespielt (siehe [Die Partie gegen die
Engine](#die-partie-gegen-die-engine)), die Karte nennt das Turnier und die Runde. An ihrem Ende sagt die Karte, wo Sie
stehen (*Turnier im Dezember · nach Runde 3: Sie liegen auf dem 3. Platz von 6, 2½ Punkte.*); *Nächste Partie · Enter*
spielt die nächste, wenn die Runde es erlaubt, *Das Turnier ›* zeigt seine Karte; eine Revanche gibt es nicht. Eine
Partie, die Sie ohne Ergebnis beenden, wartet darauf, von Anfang an neu gespielt zu werden.

**Die Partien der Engines untereinander** werden im Hintergrund gespielt, während Sie Ihre spielen, mit 1 + 1, von der
eigenen Partieschleife von RookStudio: je ein Thread, höchstens 4 gleichzeitig, im Rahmen des Kernbudgets (reicht es
nicht, warten sie, bis sie an der Reihe sind), mit den eigenen Eröffnungen der Engines; Maia-3 spielt wie der
menschenähnliche Gegner, aber sofort statt in ihrer Denkzeit. Die Engines können die nächste Runde vorausspielen, ihre
Ergebnisse gezeigt, sobald diese Runde beginnt, damit eine Runde bereit ist, wenn Sie Ihre beenden. Diese Partien
warten, solange eine Ihrer Partien auf Lichess gespielt wird; eine dadurch oder durch das Schließen von RookStudio
unterbrochene Partie wird von Anfang an neu gespielt. Eine Engine, die nicht startet, abbricht oder einen illegalen Zug
spielt, verliert ihre Partie, ebenso eine, die nicht mehr in Ihrer Bibliothek ist; die Zeile der Runde sagt es.

**In Ihrem Tempo**: Das Turnier wartet zwischen Ihren Partien so lange wie nötig, und das Schließen von RookStudio
während Ihrer Partie bewahrt sie auf, wie jede Partie. *Laufend* auf der Startseite sagt, wo jedes steht (*Turnier im
Dezember · Runde 3: Sie sind dran, gegen Maia-3 1600*), Enter führt dorthin. Mehrere Turniere können warten; es wird
jeweils eine Partie gespielt. Strg+K hat *Ihre Partie in „Turnier im Dezember“ spielen: Runde 3*.

**Aufgeben**: *Turnier aufgeben…* (Strg+K *„…“ aufgeben…*) zeigt zuerst, was es bewirkt: Ihre restlichen Partien
verloren, im Turnier als *aufgegeben* vermerkt und in keiner Ihrer Datenbanken, nicht für Ihre Wertung gewertet; die
noch nicht gespielten Partien der Engines und die noch nicht gepaarten Runden werden nie gespielt; die Tabelle danach.
*Aufgeben · Enter* beendet das Turnier dort, *Weiterspielen · Esc* geht zurück. Ihre Partie auf dem Brett wird zuerst
beendet oder aufgegeben.

**Was aufbewahrt wird**: jede Partie in *Meine Partien gegen Engines*, mit `Event` (dem Namen des Turniers), `Round`,
`WhiteElo` und `BlackElo` (Ihrer Wertung vor der Partie, wenn Sie eine haben, der angegebenen Stärke des Gegners, keine
bei voller Stärke), ihrer `Variant` und ihrer Bedenkzeit; das Turnier im Ordner `play/tournaments` des Profils, beim
nächsten Start wieder gelesen. Eine Datei, die sich nicht lesen lässt, wird beiseitegelegt (`.unreadable`), und der Teil
sagt es.

### Auf Lichess
<!-- en: on-lichess 37d530b3 -->

Der Teil **Auf Lichess** der Seite Spielen spielt Ihre Lichess-Partien aus RookStudio, über die Board-API von Lichess,
die für Menschen gemacht ist. Er hat zwei Hälften, *Partien*, hier beschrieben, und *Turniere* (siehe [Arenen und
Turniere nach Schweizer System](#arenen-und-turniere-nach-schweizer-system)); die zuletzt gezeigte kommt wieder. Er
braucht Ihr verknüpftes Konto (siehe [Ihr Konto verknüpfen](#ihr-konto-verknüpfen)); beim ersten Mal verlangt Lichess
eine weitere Berechtigung, *Ihre Partien spielen* (`board:play`): *Auf Lichess erlauben…* (Enter) öffnet die Seite von
Lichess, Ihr Konto bleibt währenddessen verknüpft, und das Token, das sie ersetzt, wird widerrufen. RookStudio spielt
nie einen Zug, den Sie nicht gespielt haben. Was den Computer verlässt: Ihre Partiegesuche und Herausforderungen, Ihre
Züge, Ihre Chatnachrichten, Remisangebote und Aufgaben, mit dem Token Ihres Kontos; die Wahl wird in `play/lichess.json`
im Profil gespeichert.

- **Eine Partie suchen**: Schnellschach (10+0, 10+5, 15+10), klassisch (30+0, 30+20) oder Fernschach (1 bis 14 Tage pro
  Zug), gewertet oder nicht, gegen Gegner jeder Wertung oder mit einer Wertung um Ihre in dieser Bedenkzeit (±). Lichess
  behält Blitz und Bullet seiner Website vor: Ein Programm sucht sie nicht, und Blitz bleibt als direkte Herausforderung
  möglich. *Einen Gegner suchen* (Enter) stellt das Partiegesuch in die Lobby von Lichess, sobald der Ereignisstrom von
  Lichess offen ist, wie Lichess es verlangt, damit der Beginn der Partie nicht verpasst wird. Ein Live-Gesuch lebt,
  solange RookStudio es offen hält: Esc zieht es zurück, ebenso das Schließen von RookStudio; die gefundene Partie
  öffnet sich auf der Seite Brett. Ein Fernschachgesuch bleibt in der Lobby, bis jemand es annimmt (die API kann es
  nicht zurückziehen, die Lobby von lichess.org schon), und seine Partie erscheint unter Ihren laufenden Partien.
- **Einen Spieler herausfordern**: sein Name, die Bedenkzeit (3+2, 5+3, 10+5, 15+10, 3 Tage oder *andere…*: Minuten und
  Sekunden Zuschlag pro Zug oder Tage pro Zug; mindestens drei Minuten, das Inkrement vierzigmal gezählt, da die
  Board-API kein Bullet spielt), gewertet oder nicht, Ihre Farbe. Eine Live-Herausforderung wartet auf die Antwort,
  solange Sie bleiben (Esc oder *Zurückziehen*). Abgelehnt wird der Grund von Lichess genannt (*zu schnell für ihn*),
  mit anderen Bedenkzeiten einen Klick entfernt (langsameren nach „zu schnell“); angenommen öffnet sich die Partie auf
  der Seite Brett.
- **Eine empfangene Herausforderung** erscheint oben im Teil (*Annehmen* · Enter, *Ablehnen ▾* mit den Gründen von
  Lichess: *Nicht jetzt*, *Später*, *Zu schnell für mich*, *Zu langsam für mich*, *Nur ungewertet*, *Nur gewertet*), auf
  der Startseite unter *Laufend* und in einem Hinweis in der Ecke des Fensters, wo immer Sie sind, mit einem Ton, wenn
  die Töne eingeschaltet sind; *Später* legt den Hinweis beiseite. Während einer Live-Partie wartet sie auf deren Ende.
  Eine Partie, die die Board-API nicht spielen kann (Bullet, eine andere Variante als Chess960), wird auf lichess.org
  gespielt.
- **Ihre laufenden Partien**: die, in denen Sie am Zug sind, zuerst, mit der verbleibenden Zeit für den Zug; ein Klick
  öffnet eine auf der Seite Brett, wo Ihr Zug gespielt wird.

Der Ereignisstrom ist der von [Fairplay](#fairplay): Lichess öffnet einen pro Token, und er meldet Beginn und Ende der
Partien, die empfangenen Herausforderungen und was aus denen wird, die Sie gesendet haben.

### Eine Partie auf Lichess
<!-- en: a-game-on-lichess 15ac0e49 -->

Die Partie wird auf der Seite Brett gespielt, in einer Ansicht fürs Studium: das Brett zu Ihrer Seite gedreht, die
Wertungen und Uhren der Spieler in ihren Streifen, und über der Spalte die Karte der Partie: was sie ist (*Gewertet ·
Schnellschach 10+5 gegen …*), wer am Zug ist, *Remis anbieten*, *Aufgeben…* (innerhalb weniger Sekunden Enter oder ein
zweiter Klick), *Um Zugrücknahme bitten*, *Partie abbrechen* (bevor beide Seiten gezogen haben), *Chat* (der Chat der
Spieler), *Auf lichess.org öffnen*.

- Live gehen Ihre Züge los, sobald sie gespielt sind, auf dem Brett oder getippt (der erste Buchstabe eines Zugs öffnet
  das Feld, Enter spielt ihn). Ein während des Zugs Ihres Gegners gemachter Zug wartet auf Ihren (ein gestrichelter
  Pfeil) und wird dann gespielt, wenn er legal ist; Esc nimmt ihn zurück. Vor Ihrem ersten Zug zählt die Karte die Zeit
  herunter, die Lichess gibt, bevor es die Partie abbricht.
- Im Fernschach wartet ein Zug auf Ihre Bestätigung (*Ihr Zug: 10.g4 · noch nicht gesendet*, ein Pfeil auf dem Brett):
  *Senden* (Enter) oder *Zurücknehmen* (Esc). Die Karte listet Ihre anderen Fernpartien auf, einen Klick entfernt.
- Das Remisangebot oder die Bitte um Zugrücknahme Ihres Gegners erscheint in der Karte mit *Annehmen* und *Ablehnen*;
  Ihres wartet auf seine Antwort. Verlässt Ihr Gegner die Partie, zählt die Karte herunter, bis Lichess Sie den Sieg
  beanspruchen lässt (*Sieg beanspruchen*, *Remis beanspruchen*).
- **Die Hilfsmittel**: Die Sperre aus [Fairplay](#fairplay) gilt, wie für jede Ihrer Partien. Live ist jedes Hilfsmittel
  für jede Stellung gesperrt: die Tabs Analyse, Baum, Referenzen und Fragen, die Analyse, die Drohung, die Tablebases,
  die Cloud und der Assistent. Im Fernschach sind die Engine, die Cloud, die Tablebases und der Assistent für die Partie
  gesperrt; der Baum Ihrer Datenbanken und Ihre Bücher bleiben offen, da Lichess dort ein Buch erlaubt.
- **Eine Unterbrechung**: Die Karte sagt das (*Ihre Uhr läuft auf Lichess*) und versucht es von selbst erneut, nach 1,
  2, 3, dann alle 5 Sekunden; die ganze Partie kommt mit der Verbindung zurück, der Chat auch. Ein inzwischen gespielter
  Zug geht nicht durch: Spielen Sie ihn erneut, sobald die Verbindung zurück ist. *Die Partie auf lichess.org öffnen*
  bleibt zur Hand.
- **Das Schließen von RookStudio** während einer Live-Partie fragt zuerst nach (*Bleiben* · Esc, *Trotzdem schließen*):
  Die Partie geht auf Lichess weiter, Ihre Uhr läuft. Beim nächsten Start kommt eine noch laufende Partie auf die Seite
  Brett zurück, und die Startseite zeigt sie zuerst. Eine inzwischen auf dem Brett geöffnete andere Partie lässt Ihre
  weiterlaufen: *Zurück zur Partie* holt sie zurück.
- Am Ende sagt die Karte, wie die Partie endete und was sie an Ihrer Wertung geändert hat; die Partie kommt in Ihre
  Lichess-Datenbank, mit der Analyse von Lichess, wenn es eine gibt, ihre Auswertung einen Klick entfernt, wie bei Ihren
  anderen beendeten Partien (siehe [Ihre beendeten Partien](#ihre-beendeten-partien)). *Noch eine Partie* sucht erneut
  mit derselben Bedenkzeit.

### Arenen und Turniere nach Schweizer System
<!-- en: arenas-and-swiss-tournaments 042061fe -->

Die Hälfte *Turniere* im Teil **Auf Lichess** der Seite Spielen tritt einer Arena von Lichess oder einem Turnier nach
Schweizer System eines Ihrer Teams bei und spielt seine Partien von RookStudio aus. Die Karte *Lichess-Turniere* der
Seite Lichess führt ebenfalls dorthin, *Beitreten* in der Zeile einer Arena (siehe
[Lichess-Turniere](#lichess-turniere)).

- **Was Lichess erlaubt.** Seine Board-API spielt nur Schnellschach-, klassische und Fernpartien, nie Blitz oder Bullet
  in einem Turnier: Diese Arenen werden in der Mosaikansicht verfolgt und auf lichess.org gespielt, und ihre Zeile sagt
  es, mit dem Link. Der Teil listet die Schnellschach- und klassischen Arenen auf, die Sie spielen können.
- **Beim ersten Mal** fragt Lichess nach einer weiteren Berechtigung, `tournament:write` (um einem Turnier beizutreten,
  darin zu pausieren und es zu verlassen); `board:play`, zum Spielen, ist schon erteilt. *Auf Lichess erlauben…* (Enter)
  öffnet die Seite von Lichess; Ihr Konto bleibt währenddessen verknüpft, und das Token, das sie ersetzt, wird
  widerrufen.
- **Einer Arena beitreten**: ihre Bedingungen, wie Lichess sie beurteilt, jede mit Ihren Werten (*Mindestens 20
  gewertete Partien (Schnellschach) (Sie: 312)*), eine fehlende Bedingung vor dem Beitritt genannt; ihre Regeln je in
  einer Zeile und *Die vollständigen Regeln auf lichess.org*; *Beitreten* (Enter). Eine Ablehnung wird in den Worten von
  Lichess gesagt: Für eine den Mitgliedern eines Teams vorbehaltene Arena *Das Team auf lichess.org öffnen*, da
  RookStudio keine Teams verwaltet.
- **Auf eine Partie warten**: Lichess paart einen Spieler, der nicht auf der Seite der Arena ist, nur eine Minute lang,
  also meldet RookStudio Sie jede Minute erneut an, während Sie warten; geschlossen tut es das nicht mehr, und Sie
  werden nicht mehr gepaart, Ihre Punkte bleiben. Die nächste Partie öffnet sich von selbst auf der Seite Brett.
- **Die Zeile der Arena**, über dem Teil und über der Karte der Partie: Ihr Platz von so vielen, Ihre Punkte, die Serie
  (*Der nächste Sieg zählt doppelt*), die verbleibende Zeit und *Pause* (Alt+P), das Sie nach der laufenden Partie
  herausnimmt, während Ihre Punkte bleiben; *Zurück in die Arena* (Alt+P) tritt wieder bei. Die Seite der Arena wird
  alle 15 Sekunden abgefragt; nach einem 429 (zu viele Anfragen) wartet ihre Tabelle eine Minute und sagt es, Ihre
  Partien laufen weiter.
- **Spielen**: wie jede Partie auf Lichess (siehe [Eine Partie auf Lichess](#eine-partie-auf-lichess)), mit *Berserk*,
  wo die Arena es erlaubt, nur vor Ihrem ersten Zug (die Hälfte Ihrer Bedenkzeit, ein Punkt mehr, wenn Sie gewinnen);
  Lichess erlaubt in einer Turnierpartie keine Rücknahme und keinen Abbruch. Eine Turnierpartie, deren ersten Zug Sie
  nicht rechtzeitig spielen, ist verloren, nicht abgebrochen, und die Karte sagt es. Unter der Karte die Partie davor,
  an ihrem Ende: *Gewonnen in 34 Zügen · +2 Punkte · die Serie beginnt*.
- **Die Hilfsmittel** bleiben gesperrt, solange Sie in der Arena sind, sobald sie begonnen hat, auch zwischen zwei
  Partien, da die nächste innerhalb von Sekunden kommt: die Engine, der Baum, die Cloud, die Tablebases, der Assistent
  und die Berichte (das Dossier eines Spielers, ein Eröffnungsbericht, eine Kreuztabelle). *Pause* gibt sie zurück
  (siehe [Fairplay](#fairplay)).
- **Das Ende**: Ihr Platz und Ihre Punkte; jede Partie ist in *Lichess · Ihr Name*, wie Ihre beendeten Partien (siehe
  [Ihre beendeten Partien](#ihre-beendeten-partien)), ihre Auswertung dann angeboten: *Die letzte Partie auswerten*,
  *Partien in der Liste*. RookStudio während einer Arena zu schließen, fragt zuerst: *Pausieren und schließen* oder
  *Bleiben* (Esc).
- **Ein Turnier nach Schweizer System**, für die Mitglieder seines Teams: seine Runde von so vielen, die Tabelle nach
  seiner letzten Runde (Punkte, Feinwertung, Performance), Ihre Partien Runde für Runde und die Zeit der nächsten Runde.
  Zwei Minuten vorher sagt es ein Hinweis in der Fensterecke, wo immer Sie sind; Ihre Partie öffnet sich von selbst auf
  der Seite Brett, und eine Partie, deren ersten Zug Sie nicht rechtzeitig spielen, ist verloren. *Seine Partien in der
  Mosaikansicht* zeigt die Partien der Runde seiner ersten acht. Ist es vorbei, nimmt *In einer Datenbank aufbewahren…*
  seine Partien, jede mit ihrer Runde, und seine Tabelle (seine TRF-Datei) in *Lichess-Turniere* oder eine andere Ihrer
  Datenbanken auf: Die Kreuztabelle der Datenbank liest sie dann, spielfreie Runden und späte Einstiege eingeschlossen
  (siehe [Turniere und Kreuztabellen](#turniere-und-kreuztabellen)), einen Klick entfernt mit *Seine Kreuztabelle
  öffnen*.

Was den Computer verlässt: beim Verfolgen das abgefragte Turnier und seine Partien, ohne Konto; beim Beitreten, mit
Ihrem Token, der Beitritt, die Pause und Ihre Züge. Eine Anfrage nach der anderen, eine Minute nach einem 429. Strg+K
hat *Eine Arena oder ein Turnier nach Schweizer System auf Lichess spielen*, *Der Arena beitreten: …*, *In der Arena
pausieren*, *Zurück zur Arena*, *Berserk* und *Das Turnier nach Schweizer System in einer Datenbank aufbewahren…*.

## Die Seite Lichess
<!-- en: the-lichess-page 0c6f9833 -->

Alles hier ist optional: RookStudio funktioniert ohne Konto und ohne Internet, und was an Lichess geht, steht dort, wo
Sie es entscheiden. Die rechte Spalte der Seite enthält die Dienste: die Übertragungen, die Turniere von Lichess,
Lichess TV, die verfolgten Spieler, die offline aufbewahrten Bewertungen, *Ihre Engines auf lichess.org*, sobald eine
Ihrer Engines dem Analysebrett von lichess.org angeboten ist (siehe [Ihre Engine auf
lichess.org](#ihre-engine-auf-lichessorg)), und was die Analyse online abfragen darf.

### Ihr Konto verknüpfen
<!-- en: linking-your-account 8b1bc649 -->

*Konto verknüpfen…* öffnet lichess.org im Browser, wo Sie RookStudio den Zugriff erlauben, ohne ihm ein Passwort zu
geben. Lichess schickt den Browser zurück an 127.0.0.1, auf einen Port, auf dem nur RookStudio während der Verknüpfung
lauscht; ohne Antwort innerhalb von 5 Minuten bricht die Verknüpfung von selbst ab. Öffnet sich kein Browser, erscheint
die Adresse, um sie in einen Browser auf diesem Computer einzufügen.

Verknüpft nennt die Karte den Namen des Kontos und wann sein Token abläuft (nach einem Jahr; *Erneuern…* einen Monat
vorher). RookStudio liest nur Ihren Namen und öffentliche Daten und fragt nach mehr, wenn eine Funktion es braucht: zum
Beispiel, um die Übertragungen zu lesen. Das Token wird in Ihrem Profil gespeichert, nur für Sie lesbar; *Trennen*
widerruft es bei Lichess und löscht es hier, und Ihre Datenbanken bleiben. Ein verknüpftes Konto bringt den
Eröffnungsexplorer von Lichess in den Tab Baum (die Meister, alle Spieler, ein Spieler) und Ihre Partien schneller
abgeglichen, auch die privaten.

### Partien eines Spielers
<!-- en: a-players-games 3d841cf1 -->

*Partien eines Spielers* importiert die öffentlichen Partien eines Lichess-Spielers, Ihre oder die eines anderen, in
eine Datenbank (*Lichess · Name*), auch ohne Konto: *Importieren*, dann *Abgleichen* für die seither gespielten Partien.
Die Partien kommen in Stapeln, die ältesten zuerst, und was empfangen wurde, bleibt, wenn Sie abbrechen. *Was abgefragt
wird*: die Bedenkzeiten (alle; Blitz, Schnellschach und klassisch; klassisch und Fernschach), ab wann (die erste Partie,
vor einem Jahr, ein Datum), nur Standardschach und Chess960. Die Partien behalten ihren Link zu lichess.org, ihre Uhren
und die Bewertungen von Lichess. *Neue Partien zählen, wenn sich die Startseite öffnet* fragt Lichess höchstens einmal
pro Stunde, mit dem Namen des Spielers.

### Ihre Lichess-Studien
<!-- en: your-lichess-studies 11bcbad8 -->

*Ihre Studien* auf der Seite Lichess listet die Studien Ihres verknüpften Kontos auf, die zuletzt geänderten zuerst.
Beim ersten Öffnen der Karte bittet RookStudio Lichess um die Berechtigung, Ihre Studien zu lesen (*Auf Lichess
erlauben…*): Mit ihr werden auch Ihre privaten und nicht gelisteten Studien aufgelistet; *Ohne sie* nur die
öffentlichen. Die Liste von Lichess nennt den Namen jeder Studie und wann sie sich zuletzt geändert hat; ihre Kapitel
erscheinen, sobald sie gelesen wurde, und ihre Sichtbarkeit bei den von RookStudio erstellten Studien. Die Studie eines
anderen kommt über ihren Link (siehe [Lichess-Links](#lichess-links)).

Ein Klick auf eine Studie liest sie beim ersten Mal: Die Kapitel erscheinen und bleiben in Ihrem Profil, auch offline.
*Ein Kapitel auf dem Brett öffnen* (oder ein Doppelklick darauf) öffnet es, aus der Sicht der Seite, von der Lichess es
zeigt. *In eine Datenbank importieren* legt jedes Kapitel als Partie in eine Datenbank: *Lichess-Studien*, angelegt,
wenn sie fehlt, oder eine andere, daneben gewählt. Beim nächsten Mal, oder mit *Neu einlesen* nach einem Import, werden
nur die seither geänderten Kapitel ersetzt und die neuen hinzugefügt; eine Partie, die Sie dort gelöscht haben, bleibt
gelöscht. *Zur Theoriestudie machen* zeigt ihre Kommentare im Tab Baum, mit der Studie neu gelesen (siehe
[Theoriestudien](#theoriestudien)); eine nie gelesene Studie wird zuerst gelesen.

*Verfolgen*: Wenn sich die Seite Lichess öffnet (höchstens alle fünf Minuten), fragt RookStudio Lichess, ob sich jede
verfolgte Studie geändert hat, eine Anfrage pro Studie, ohne sie herunterzuladen. Eine geänderte Studie sagt das, in der
Karte und auf ihrer Zeile, wenn die Karte zugeklappt ist, mit *Neu einlesen*: Vorher wird nichts heruntergeladen. Nach
einem Lesen sind die seit dem vorherigen Lesen geänderten Kapitel markiert.

**Vom Brett aus** öffnet *lichess.org…* › *An eine Lichess-Studie…* neben dem Brett eine Karte, die die Partie in eine
Ihrer Studien sendet (eine volle, mit 64 Kapiteln, wird nicht angeboten) oder in eine neue, deren Name und Sichtbarkeit
dort gewählt werden: privat, nicht gelistet oder öffentlich, privat zuerst. Der Name des Kapitels, die Seite, aus deren
Sicht es gezeigt wird, und ob die Kommentare des Assistenten mitgehen (als einfache Kommentare nach denen des Zugs)
werden in derselben Karte gewählt; Enter sendet, Esc schließt sie. Gesendet wird die Partie als PGN: ihre Kopfdaten,
Züge und Varianten, Ihre Kommentare und Symbole, ihre Pfeile und Felder, ihre Uhren; die Daten der Engines, die
Bewertungen und alles andere von Ihnen bleiben hier. Das erste Senden bittet Lichess um die Berechtigung, in Ihre
Studien zu schreiben. Einmal gesendet: *Auf lichess.org öffnen* oder *Link kopieren*.

Später sagt der Streifen über den Zügen *An Lichess gesendet · 2 Änderungen seitdem*, mit *Änderungen senden*: Die Züge,
Varianten und Notizen des Kapitels werden auf Lichess durch die der Partie ersetzt, auch ihre Tags, wenn sie sich
geändert haben. Nichts geht von selbst. Ein aus Ihren Studien geöffnetes Kapitel sagt *Aus Ihrer Lichess-Studie* und
sendet seine Änderungen genauso.

Die Grenzen von Lichess: 64 Kapitel pro Studie, 30 neue Studien pro Tag.

### Offizielle Übertragungen
<!-- en: official-broadcasts 9c582d92 -->

Die laufenden offiziellen Übertragungen, die bekanntesten zuerst (*Alle laufenden Übertragungen* für die anderen), und
die nächsten. *Folgen* öffnet eine Runde in einem Mosaik auf der Seite Lichess: die Karte jeder Partie mit den Namen,
den Uhren, dem letzten Zug, der Bewertungsleiste sowie der Bewertung und der Variante der unter *Analysiert von*
gewählten Engine; rechts die gewählte Partie mit ihren letzten Zügen, *Auf dem Brett verfolgen* und *PGN kopieren*, dann
die Runde. Die Partien werden auf Ihrem Computer analysiert, mit Ihrer Engine, so viele gleichzeitig, wie es die von den
Turnieren übrig gelassenen Kerne erlauben, die gewählte Partie zuerst, und nur solange das Mosaik zu sehen ist. Auf dem
Brett geht die Partie mit jedem empfangenen Zug weiter; gehen Sie zum Analysieren zurück, läuft sie im Hintergrund
weiter, und *Zurück zu Live* holt sie zurück; *Zurück zum Mosaik* (Esc) führt zur Runde zurück.

Lichess lässt ohne Konto vier Runden gleichzeitig verfolgen, mit Konto acht. Seit August 2026 bremst es eine
Übertragung stark aus, die ohne ein Konto verfolgt wird, das Übertragungen lesen darf: Beim ersten Mal fragt
RookStudio nach dieser Berechtigung (*Auf Lichess erlauben…* oder *Ohne sie verfolgen*). Eine Runde, deren Partien alle
beendet sind, kommt in die Datenbank *Übertragungen*.

### Mehr von einer Übertragung
<!-- en: more-of-a-broadcast 3d035f0f -->

Rechts vom Mosaik einer Übertragung, unter der Runde, **die Tabelle**: Rang, Titel, Wertung und Punkte jedes Spielers,
wie die Veranstalter sie angeben (die Föderation, die Mannschaft, die Performance und die Wertungsänderung unter der
Maus), die ersten zwölf oder alle; bei einem Mannschaftswettbewerb zuerst die Mannschaften, nach Mannschaftspunkten,
dann nach Brettpunkten. Lichess liefert sie ohne Konto; sie werden alle zwei Minuten neu abgefragt, solange das Mosaik
zu sehen ist.

*Das ganze Turnier*, neben dem Namen einer Runde, verfolgt alle laufenden Runden des Turniers und jede nächste, sobald
sie beginnt: Das Mosaik zeigt die Runde live, und **Die Runden** darüber zeigt eine andere (ein Klick auf die laufende
verfolgt wieder die nächsten). Jede Runde kommt an ihrem Ende in die Datenbank *Übertragungen*. *Kreuztabelle*, neben
der Tabelle, zeigt anstelle der Bretter die Kreuztabelle der verfolgten Runden (siehe [Turniere und
Kreuztabellen](#turniere-und-kreuztabellen)).

**Übertragungen durchsuchen**, oben bei den offiziellen Übertragungen, sucht eine neuere nach ihrem Namen: Lichess
antwortet nur einem Konto, das Übertragungen lesen darf, beim ersten Mal angefragt. *Zurück zur Liste* zeigt wieder die
gerade laufenden Übertragungen.

### Lichess-Links
<!-- en: lichess-links c975cfa4 -->

Eine mit Strg+V auf der Seite Brett oder auf der Seite Datenbanken eingefügte Lichess-Adresse wird erkannt, ohne Lichess
etwas zu fragen: eine Partie (`lichess.org/abcd1234`, mit `/white`, `/black` oder einem Zug nach `#`), eine Studie oder
eines ihrer Kapitel, eine Runde oder ein Turnier einer Übertragung, eine Arena, ein Turnier nach Schweizer System, ein
Spieler (`lichess.org/@/name`) oder Ihre Lesezeichen. Bei einer Adresse, die RookStudio nicht kennt, wird das gesagt,
und nichts wird abgefragt.

Eine Karte sagt dann, was es ist, wohin seine Partien gehen und was bei Lichess abgefragt wird; Enter führt es aus, Esc
schließt sie:

- eine Partie oder ein Kapitel öffnet sich auf dem Brett, mit der Seite und dem Zug, die die Adresse zeigt, oder kommt
  in eine Datenbank;
- eine Studie, eine Übertragung, eine Arena, ein Turnier nach Schweizer System oder Ihre Lesezeichen kommen im
  Hintergrund in eine Datenbank, ihre Partien gezählt, wie sie kommen, mit *Abbrechen*; dann *Datenbank öffnen*;
- eine laufende Runde lässt sich stattdessen live verfolgen (siehe [Offizielle
  Übertragungen](#offizielle-übertragungen));
- die Partien eines Spielers kommen in seine Datenbank, über [seinen Abgleich](#partien-eines-spielers).

Angeboten wird die auf der Seite Datenbanken gewählte Datenbank, wenn der Link dort eingefügt wurde, sonst
*Lichess-Partien*, *Lichess-Studien*, *Übertragungen*, *Lichess-Turniere* oder *Lichess-Lesezeichen*, angelegt, wenn sie
fehlt; eine andere lässt sich wählen. Eine Partie wird über ihre ID abgefragt, ohne Konto; eine private Studie mit Ihrem
Token; Übertragungen mit einem Konto, das sie lesen darf, einmal angefragt, wie zum Verfolgen einer Runde; Ihre
Lesezeichen brauchen ein verknüpftes Konto.

### Fairplay
<!-- en: fair-play 49031bc3 -->

Lichess verbietet jede Hilfe während einer Partie. Mit verknüpftem Konto hält sich RookStudio daran, wo immer Sie
spielen, im Browser oder auf einem Telefon:

- solange eine Ihrer Live-Partien dauert, sperrt die Seite Brett ihre Tabs Analyse, Baum, Referenzen und Fragen, und
  weder die Engine noch die Drohung, die Tablebases, die Cloud oder der Assistent sehen sich irgendeine Stellung an; die
  Bretter zeigen keinen der Pfeile der Analyse und nicht ihre Bewertung, auch nicht die der Suche, die die Sperre
  angehalten hat. Eine laufende Auswertung hält an, ihre erledigten Durchgänge bleiben erhalten. Engine-Turniere laufen
  weiter, ohne Analyse auf ihrem Brett. Alles kommt von selbst zurück, wenn die Partie endet.
- eine Fernpartie sperrt die Engine, die Cloud, die Tablebases und den Assistenten für die Partie auf dem Brett, die
  durch ihre Stellung geht, vom ersten Zug bis zu dem, was folgt, eine aus einer Variante gezeigte Stellung dieser
  Partie eingeschlossen; Lichess erlaubt dort ein Buch und eine Datenbank, also bleiben der Baum Ihrer Datenbanken und
  ihre Referenzpartien offen. Vor ihrem ersten Zug sperrt sie nur die Ausgangsstellung: Jede Partie geht durch sie. Bei
  jeder anderen Partie funktioniert alles.
- solange Sie von RookStudio aus in einer Arena sind, bleiben alle Hilfsmittel auch zwischen zwei Partien gesperrt, mit
  ihnen die Berichte, bis *Pause* (Alt+P) oder zum Ende der Arena (siehe [Arenen und Turniere nach Schweizer
  System](#arenen-und-turniere-nach-schweizer-system)).

Ihre Fernpartien auf chess.com sperren dieselben Hilfen, sobald die Startseite sie zeigt; Live-Partien dort werden
RookStudio nicht gemeldet (siehe [Ihre laufenden Partien auf chess.com](#ihre-laufenden-partien-auf-chesscom)).

Ein Banner auf der Seite Brett sagt, welche Partie was sperrt. Die Karte Lichess der Startseite listet Ihre laufenden
Partien auf, die, in denen Sie am Zug sind, zuerst, jede mit ihrer Uhr oder der verbleibenden Zeit für den Zug, und *Auf
lichess.org öffnen* oder *Aufs Brett*, sobald RookStudio Ihre Partien spielen darf (siehe [Eine Partie auf
Lichess](#eine-partie-auf-lichess)). Die Partien Ihres Lichess-Bots sind nicht Ihre und sperren nichts; während Ihrer
eigenen Live-Partie wird die Suche des Bots nicht gezeigt (siehe [Ein Lichess-Bot](#ein-lichess-bot)). Lichess TV zeigt
Ihre eigenen Partien nie, auch nicht hervorgehoben, und die Engines des Mosaiks pausieren während Ihrer Live-Partie
(siehe [Lichess TV](#lichess-tv)). Ihre dem Analysebrett von lichess.org angebotene Engine pausiert während Ihrer
Live-Partie und analysiert nie die Stellungen Ihrer Fernpartien (siehe [Ihre Engine auf
lichess.org](#ihre-engine-auf-lichessorg)).

Ihre laufenden Partien werden mit dem Token Ihres Kontos abgefragt, wenn die Startseite erscheint, alle halbe Minute,
solange eine Live-Partie dauert, und alle zehn Minuten, solange eine Fernpartie läuft. Die Seite Lichess bietet einmal
an, stattdessen auf ihren Beginn und ihr Ende zu hören, solange RookStudio offen ist: eine weitere Berechtigung, Ihre
Herausforderungen lesen; die Berechtigung, Ihre Partien zu spielen (siehe [Auf Lichess](#auf-lichess)), hört sie über
denselben Strom. RookStudio liest nur die Züge der Partien, die Sie von ihm aus spielen, und spielt nur die Züge, die
Sie spielen. Ohne eine der beiden Berechtigungen greift die Sperre, wenn die Startseite erscheint.

### Ihre beendeten Partien
<!-- en: your-finished-games 3109239c -->

Wenn eine Ihrer Partien endet, holt RookStudio sie in *Lichess · Ihr Name*, eine Datenbank, die angelegt wird, wenn sie
fehlt, mit ihren Uhren, ihrer Eröffnung und, wenn Sie Lichess um eine Analyse gebeten haben, den Bewertungen von
Lichess. Ein Banner auf der Seite Brett und eine Zeile auf der Startseite sagen, wie sie endete; *Auswerten* (Enter)
fragt Lichess noch einmal nach seiner Analyse, die inzwischen angefordert worden sein kann, öffnet die Partie und
startet ihre Auswertung. *Nicht jetzt* (Esc) legt das Banner beiseite.

Die Analyse von Lichess erscheint dann neben der Ihrer Engine: ihre Kurve auf der Grafik und die Genauigkeit jeder
Analyse unter den Zahlen der beiden Seiten im Tab Auswertung, für beide mit derselben Formel. *Meine beendeten Partien
sofort auswerten* auf der Seite Lichess startet die Auswertung von selbst, außer das Brett hat eine Partie mit
ungespeicherten Änderungen oder laufende Arbeit; dann bietet das Banner sie an. Die Partien einer Arena kommen auf
dieselbe Weise, ihre Auswertung am Ende der Arena angeboten.

### Verfolgte Spieler
<!-- en: followed-players 9a60f4cb -->

Die Karte *Verfolgte Spieler* der Seite Lichess listet die Spieler auf, denen Ihr Konto auf Lichess folgt, und die, die
Sie über ihren Namen hinzufügen, jeden mit einem Punkt: rot, solange er spielt, mit der Bedenkzeit der Partie, grün,
wenn er online ist. Der Status wird alle fünfzehn Sekunden abgefragt, solange die Karte oder ihr Mosaik zu sehen ist,
ohne Konto.

*Die Partien der Spieler im Mosaik* zeigt die Partien, die sie gerade spielen, im Mosaik der Übertragungen, jede von
Ihrer Engine analysiert, höchstens acht, so viele, wie Lichess einer Adresse erlaubt, die Runden, die Sie verfolgen, und
die Partien von Lichess TV mitgezählt; Lichess zeigt ihre Züge drei Züge verzögert, für alle. Eine beendete Partie
bleibt mit ihrem Ergebnis, bis eine andere ihren Platz einnimmt. Um zu lesen, wem Ihr Konto folgt, braucht es eine
weitere Berechtigung, beim ersten Mal angefragt; *Ohne sie* werden die über ihren Namen hinzugefügten Spieler verfolgt.
Ihr eigenes Konto und Ihre eigenen Partien erscheinen dort nie.

### Lichess TV
<!-- en: lichess-tv 820042bb -->

Die Karte *Lichess TV* der Seite Lichess listet die Kanäle des Standardschachs auf: *Höchste Wertung*, *Bullet*,
*Blitz*, *Schnellschach*, *Klassisch*, *UltraBullet*, *Bots* und *Computer* (Spieler gegen die KI von Lichess); die
Kanäle der Varianten werden nicht gezeigt. Jeder gibt die Partie an, die Lichess auf ihm hervorhebt, ihre beiden Spieler
mit ihren Wertungen und ihre Bedenkzeit. Die Liste wird neu abgerufen, wenn die Karte erscheint, höchstens einmal alle
30 Sekunden.

*Mosaik* zeigt die laufenden Partien des Kanals im Mosaik der Übertragungen, seiner dritten Quelle: Die Zeile oben darin
wechselt von einer zur anderen (*Übertragungen*, *Verfolgte Spieler*, *Lichess TV*, *Lichess-Turniere*), und die Kanäle
sind Chips darunter. Dieselben Kacheln, eine Engine von Ihnen für jede Partie, die gewählte Partie rechts mit *Auf dem
Brett verfolgen*. Lichess listet bis zu 30 Partien pro Kanal auf und lässt eine Adresse 8 Partien gleichzeitig
verfolgen, die Runden, die Sie verfolgen (je eine), und die Partien der verfolgten Spieler mitgezählt: Das Mosaik zeigt,
was übrig bleibt, die hervorgehobene Partie zuerst. Eine beendete Partie zeigt ein paar Sekunden lang ihr Ergebnis und
macht dann einer anderen des Kanals Platz. Lichess zeigt die Züge jedem Zuschauer drei Züge verzögert, und das Mosaik
sagt es.

*Brett* (oder ein Doppelklick auf eine Kachel) öffnet die Partie auf dem Brett, das ihr folgt; die Karte über seiner
Spalte sagt, was sie ist: *Lichess TV · Blitz · die hervorgehobene Partie, 3+0*. Wenn sie endet, geht das Brett von
selbst zur nächsten hervorgehobenen Partie des Kanals über, die verlassene Partie mit Strg+Tab erreichbar; *Bei dieser
Partie bleiben* hält das Brett bei ihr. *Diese Partie behalten…* speichert sie an ihrem Ende in einer Datenbank Ihrer
Wahl: *Lichess TV*, die angelegt wird, wenn sie fehlt, oder einer anderen von Ihnen; bis dahin wartet sie in Ihrem
Profil, auch wenn RookStudio geschlossen wird. *Zurück zum Mosaik* (Esc) führt zum Mosaik des Kanals zurück.

Auf der Seite Engines hat die Karte einer Engine *Lichess TV: Bots, Computer*: die besten Bots von Lichess oder Spieler
gegen seine KI im Mosaik, jede Partie von dieser Engine analysiert.

Ihre eigenen Partien erscheinen nie, auch nicht hervorgehoben: die Ihres verknüpften Kontos und die Ihres Lichess-Bots
(siehe [Ein Lichess-Bot](#ein-lichess-bot)). Solange eine Ihrer Live-Partien dauert, pausieren die Engines des Mosaiks
(siehe [Fairplay](#fairplay)). Was den Computer verlässt: der abgefragte Kanal und die verfolgten Partien, ohne Konto;
nichts wird von selbst gespeichert. Strg+K hat *Lichess TV*, jeden Kanal im Mosaik (und auf dem Brett, sobald die Karte
abgerufen wurde) und für die Partie des Bretts Befehle, um bei ihr zu bleiben oder zur nächsten Partie des Kanals
überzugehen, sie zu behalten und zum Mosaik zurückzukehren.

### Lichess-Turniere
<!-- en: lichess-tournaments fe42cfa6 -->

Die Karte *Lichess-Turniere* der Seite Lichess listet die laufenden und kommenden Arenen von Lichess auf, ohne Konto
gelesen: *Schnellschach*, *Klassisch* oder *Alle*, jede Zeile mit ihrem Namen, ihrer Bedenkzeit, wann (*noch 38 min*,
*in 40 min*), ihren Spielern, *Folgen* und *Beitreten* oder warum nicht: *Blitz: auf lichess.org* (ein Klick öffnet
sie), *Bedingung nicht erfüllt* (unter der Maus welche, mit Ihren Werten). Die Arenen der Varianten werden nicht
gezeigt; die Liste wird neu gelesen, wenn die Karte erscheint, höchstens einmal pro Minute.

*Die Turniere nach Schweizer System Ihrer Teams*, darunter, listet die der Teams auf, in denen Sie Mitglied sind: Ihre
Teams zu lesen, braucht eine weitere Berechtigung, `team:read`, einmal erfragt (*Meine Teams lesen…*). Jede Zeile gibt
seine Runden, seine Bedenkzeit, wann, seine Spieler und *Beitreten* an; *Folgen*, solange es läuft; *In einer Datenbank
aufbewahren…*, sobald es vorbei ist.

*Folgen* zeigt das Turnier im Mosaik der Übertragungen, seiner vierten Quelle neben *Übertragungen*, *Verfolgte Spieler*
und *Lichess TV*: die laufenden Partien seiner ersten acht, wie das Turnier sie liefert, wobei eine beendete Partie der
nächsten Platz macht; Lichess zeigt ihre Züge drei Züge verzögert und lässt eine Adresse acht Partien gleichzeitig
verfolgen, die Runden und die Spieler, denen Sie folgen, mitgezählt; jede wird von Ihrer Engine analysiert, wie es das
Mosaik tut. Rechts seine Tabelle, alle 15 Sekunden abgefragt: Platz, Wertung, Bogen (die Punkte jeder Partie, die
neueste zuletzt wie auf lichess.org, die verdoppelten Punkte einer Serie in Orange) und Punktzahl jedes Spielers; bei
einem Turnier nach Schweizer System die nach seiner letzten Runde. Ein Klick wählt eine Partie, ein Doppelklick öffnet
sie auf der Seite Brett; Ihre eigene Partie erscheint nie. Ein Turnier nach Schweizer System listet seine laufenden
Partien nicht auf: Diese werden in jeder Runde über die Spieler gefunden, die seiner ersten acht. Ohne Konto; nichts
wird von selbst aufbewahrt. Strg+K hat *Lichess-Turniere: Arenen und Turniere nach Schweizer System*, *Der Arena folgen:
…* (sobald die Karte die Liste gelesen hat) und das in der Mosaikansicht verfolgte Turnier.

### Eine Partie vorbereiten
<!-- en: preparing-a-game e92b6c53 -->

Die Karte *Eine Partie vorbereiten gegen* der Seite Lichess nimmt einen Lichess-Namen und öffnet das Dossier dieses
Spielers (siehe [Das Dossier eines Spielers](#das-dossier-eines-spielers)) mit angehakter Quelle Lichess. Seine Partien
aus dem letzten Jahr, Blitz, Schnellschach und klassisch, kommen in eine eigene Datenbank, *Lichess · Name*, beim
nächsten Mal erneut abgeglichen, und sein öffentliches Profil gibt sein Niveau an. Das Dossier zeigt dann, was er online
spielt, neben dem, was Ihre Datenbanken von ihm haben (dem Spieler, dem das Lichess-Konto gehört, sobald verknüpft),
Ihre Partien gegen ihn (mit verknüpftem Konto) und die Varianten, die er oft spielt und auf die Ihre Repertoires nicht
antworten, über beide Quellen, die häufigsten zuerst; ein Klick auf eine öffnet sie auf dem Brett, den Tab Baum auf
seinen Partien. Nur sein Name und diese Filter gehen an Lichess. Während eine Ihrer Partien gegen ihn auf Lichess
gespielt wird, zeigt das Dossier nichts von ihm.

Für einen Gegner, der auf chess.com spielt, geben Sie seinen Namen unter *Eine Partie vorbereiten gegen* in der Karte
chess.com der Startseite ein (sie ist da, sobald Sie Ihren eigenen Namen angegeben haben, siehe [Ihre
chess.com-Wertungen](#ihre-chesscom-wertungen)) oder nach Strg+K, *Eine Partie gegen einen Spieler von chess.com
vorbereiten…*. Seine Partien der letzten zwölf Monate kommen Monat für Monat in *chess.com · Name*, ohne Bullet und
Schachvarianten; *Abbrechen* behält die angekommenen; beim nächsten Mal werden nur die fehlenden Monate und der neueste
abgefragt. Ihre eigenen chess.com-Partien gegen ihn zählen auch, jede einmal. Nur sein Name geht an chess.com, mit den
Anfragen nach seinen Monaten und seinen Wertungen. Solange Sie dort eine Fernpartie gegen ihn spielen, ist sein Dossier
gesperrt, und nichts wird über ihn abgefragt. RookStudio kann Ihre Live-Partien auf chess.com nicht sehen: Bereiten Sie
sich nicht während einer solchen Partie auf den Gegner vor, die Einhaltung der dortigen Fair-Play-Regeln liegt bei
Ihnen.

### Die Bewertungen von Lichess, offline
<!-- en: lichesss-evaluations-offline e972bc19 -->

Die Karte *Die Bewertungen von Lichess, offline* bewahrt auf Ihrer Festplatte auf, was die Server von Lichess für 418
Millionen Stellungen berechnet haben (database.lichess.org, CC0): für jede die Bewertung, die Tiefe und den ersten Zug
ihrer tiefsten Suche. Danach wird nichts mehr im Netz abgefragt, und eine Bewertung erscheint sofort, wo immer Lichess
eine hat.

- **Was aufbewahrt wird**: jede Stellung (etwa 3,6 GB) oder nur die Eröffnungen (etwa 1,5 GB), die Stellungen mit 24
  Steinen oder mehr auf dem Brett. Die Datei von Lichess nennt keine Zugnummer: In den Partien von Lichess sind 24
  Steine oder mehr 89 % der Stellungen der ersten 20 Züge und 8 % der späteren. Die Varianten von Lichess werden
  ausgelassen: Diese bräuchten fast fünfmal so viel Platz, für das, was Ihre Engine in einer Sekunde wiederfindet.
- **Herunterladen und vorbereiten** (Enter) liest die Datei von Lichess, etwa 21 GB, beim Herunterladen und behält davon
  nur, was Sie gewählt haben; *Eine schon heruntergeladene Datei…* liest stattdessen `lichess_db_eval.jsonl.zst` von
  Ihrer Festplatte. Während der Vorbereitung braucht es etwas mehr als den doppelten Platz dessen, was es behält; die
  Karte sagt, wie viel Ihre Festplatte frei hat.
- Die gelesenen Stellungen antworten schon, ein paar Millionen auf einmal, ohne auf das Ende zu warten. *Abbrechen*,
  eine Netzunterbrechung oder das geschlossene Programm: *Fortsetzen* nimmt die Datei dort wieder auf, wo sie aufhörte,
  *Neu beginnen* vergisst, was gelesen wurde.
- Fertig nennt die Karte die Stellungen, die Größe und das Datum der Datei. Lichess veröffentlicht die Datei jeden Monat
  neu: *Aktualisieren* fragt database.lichess.org nach ihrem Datum und liest eine neuere Datei, während die aufbewahrten
  Bewertungen antworten, bis sie fertig ist. *Entfernen* gibt die Festplatte frei.

Diese erscheinen an drei Stellen:

- im Tab Analyse: eine Zeile über der Engine, *Lichess offline · +0.31 · Tiefe 46 · 6…e6*, die Bewertung aus der Sicht
  von Weiß (ein Klick zeigt den Zug auf dem Brett);
- in der Auswertung einer Partie: Eine mit Tiefe 30 oder mehr bekannte Stellung wird übernommen, wie sie ist, ohne
  Suche, und die Engine durchsucht die anderen (ihr letzter Durchgang, standardmäßig 5 Sekunden pro Stellung, geht
  selten tiefer);
- im Tab Baum: eine Spalte *Bew.*, die Bewertung nach jedem Zug.

Was den Computer verlässt: die Anfrage nach der Datei an database.lichess.org, sonst nichts. Während eine Ihrer Partien
auf Lichess gespielt wird, verschwinden sie wie die Engine (siehe [Fairplay](#fairplay)).

### Online für die Analyse
<!-- en: online-for-the-analysis 1f447190 -->

Drei Dienste, jeder bei seiner ersten Nutzung angefragt (für diese Stellung, immer oder nicht jetzt) und hier geändert:

- **Cloud-Bewertung von Lichess**, im Tab Analyse: Die FEN jeder gezeigten Stellung wird gesendet, ohne Konto, und
  Lichess antwortet mit den Varianten, die seine Server schon berechnet haben, falls vorhanden. Ihre Engine antwortet
  immer.
- **Endspiele online, bis 7 Steine**: Für eine Stellung mit sieben Steinen oder weniger, die die Tablebases auf Ihrer
  Festplatte nicht kennen, wird ihre FEN an die Lichess-Tablebases gesendet, ohne Konto. Diese liefern das Urteil und
  wie weit das Ende entfernt ist, im Tab Analyse, und jeden Zug nach seinem Ergebnis im Tab Endspiele, mit den
  Hauptvarianten seiner Züge (siehe [Der Tab Endspiele](#der-tab-endspiele)). Ein Gewinn, den die 50-Züge-Regel in ein
  Remis verwandelt, ein „cursed win“ in der Sprache der Tablebases, heißt „Gewonnen, aber remis durch die
  50-Züge-Regel“. Mit acht Steinen und gegenüberstehenden Bauern liefern sie das Urteil und die Züge bis zum nächsten
  Schlagen, zur nächsten Umwandlung oder zum Matt. Die Prüfung der Endspiele eines beendeten Turniers fragt sie nach ein
  paar Stellungen pro Partie, sobald für diese Prüfung oder immer erlaubt (siehe [Die Endspiele mit den Tablebases
  prüfen](#die-endspiele-mit-den-tablebases-prüfen)).
- **Explorer von Lichess**, im Tab Baum: Für jede Stellung werden ihre FEN und der gewählte Filter mit Ihrem Token
  gesendet; er braucht ein verknüpftes Konto. Nichts aus Ihren Datenbanken wird gesendet.

Die Antworten werden in Ihrem Profil gespeichert: die der Tablebases für immer, die der Cloud einen Monat lang. Bittet
Lichess um eine Pause (zu viele Anfragen in kurzer Zeit), erscheint der Countdown; offline wird gesagt, was weiterhin
funktioniert.

## Der Assistent
<!-- en: the-assistant d3ffeeba -->

Der Assistent kommentiert Ihre Partien und beantwortet Ihre Fragen zu ihnen, auf Ihrem Computer. Er stützt sich auf das,
was Ihre Engine, Ihre Datenbanken und die Endspieldatenbanken feststellen, und sagt es in Worten; wenn nichts es belegt,
sagt er auch das. Er schreibt auf Englisch oder Französisch (auf Englisch für die anderen Sprachen der Oberfläche).

### Sein Modell
<!-- en: its-model 1e5f4544 -->

Der Assistent braucht sein Modell, *RookStudio commentary v11*, einmal von huggingface.co heruntergeladen (etwa 2,7 GB
auf der Festplatte und etwa 3 GB Arbeitsspeicher im Betrieb), bei Ankunft geprüft; ein abgebrochener Download wird dort
fortgesetzt, wo er war. Die erste Karte des Tabs Fragen, von *Diesen Zug kommentieren* und der Auswertung bietet es an;
*Eine GGUF-Datei von der Festplatte…* nimmt ein anderes Modell, das Fragen beantwortet, aber die Kommentare von
RookStudio nicht gelernt hat (die bleiben bei den Vorlagen). Nur der Download des Modells geht über das Internet: Ihre
Partien, Ihre Fragen und seine Antworten bleiben auf dem Computer.

Das Modell läuft in einem eigenen Prozess, auf der GPU, wenn eine nutzbar ist (ein Kommentar in etwa einer
Viertelsekunde), sonst auf dem Prozessor (etwa 3 Sekunden). Es wird bei der ersten Frage oder dem ersten Kommentar
geladen und nach einer Viertelstunde ohne Einsatz entladen, oder mit *Entladen* (auf der Startseite, in den
**Einstellungen** oder in Strg+K). Während ein Turnier die GPU nutzt, antwortet es auf dem Prozessor (*GPU trotzdem
nehmen*, wenn Sie wollen); ein Grafiktreiber, der versagt, schickt es auf den Prozessor, und *GPU erneut versuchen*
versucht es noch einmal. *Einstellungen* > *Assistent*: sein Modell, die GPU oder der Prozessor, die Minuten, bevor es
entladen wird (0: geladen bis *Entladen*).

Ohne das Modell funktioniert alles andere: die Analyse, die Zahlen der Auswertung, die Vorlagenkommentare, der Baum.

### Fragen
<!-- en: questions e1e09fc4 -->

Der Tab Fragen (Alt+5) nimmt eine Frage zur Stellung oder zur Partie entgegen, getippt oder unter den Vorschlägen
gewählt: warum der letzte Zug, was droht, der beste Zug, wer diese Stellung gespielt hat, welche Eröffnung das ist. Der
Assistent kann einen Zug erklären, den besten Zug oder die Drohung nennen, einen Zug ausprobieren, zwei vergleichen; die
Referenzpartien und die in einer Datenbank gespielten Züge nennen; die Eröffnung benennen; sagen, was die
Endspieldatenbanken sagen. Jede Antwort zeigt, worauf sie beruht (die Suche der Engine, der Baum, die Eröffnungsnamen,
die Tablebases), und ihre Aktionen: den Zug spielen, die Variante in der Vorschau zeigen, die stärkste Partie öffnen, die
Antwort zur Notation hinzufügen. Eine Frage über das hinaus, was er kann, bekommt ein „Das kann ich nicht sagen“ und
das, was er stattdessen zeigen kann.

Die Engine des Tabs Analyse antwortet für ihn, in einem eigenen Prozess (ein Thread, 300.000 Knoten pro Stellung): Die
Fragen brauchen eine Engine in der Bibliothek.

### Kommentare des Assistenten
<!-- en: comments-by-the-assistant 009c27cb -->

*Diesen Zug kommentieren* (Alt+C oder Strg+K) schreibt den Kommentar des Assistenten zum gezeigten Zug und
*Schlüsselmomente kommentieren* in der Auswertung einen zu jedem Schlüsselmoment. Seine Kommentare werden in Blaugrau
und kursiv gezeigt, nach einer Sprechblase; unter dem Mauszeiger steht, worauf jeder beruht: die Engine, die Fakten der
Stellungen, die Datenbank der Theorie, das Modell oder eine Vorlage. Ohne das Modell sind die Kommentare Vorlagen, aus
denselben Fakten geschrieben.

Ein Zug, der schon einen Kommentar hat (Ihren, die Analyse von Lichess zu einer Partie, den des Kommentators einer
Partie), behält ihn, wie er ist: Der des Assistenten kommt danach, getrennt, in einem Kasten in seiner Farbe unter
seinem Namen. Im PGN sind es zwei Kommentare hintereinander, der des Assistenten mit `[%rs assistant]` markiert; ein
anderes Programm liest zwei Kommentare, und RookStudio gibt jedem wieder seinen Platz. Strg+Z nimmt den Kommentar des
Assistenten zurück. Ein Doppelklick korrigiert ihn, und er wird Ihrer: Bei einem Zug, der schon einen Kommentar von
Ihnen hat, wird der korrigierte Text danach angefügt, als ein einziger Kommentar. Eine Antwort des Tabs Fragen, die zur
Notation hinzugefügt wird, ist ebenfalls ein Kommentar des Assistenten.

## Testsuiten
<!-- en: test-suites 2127eb6d -->

Die Seite **Suiten** führt eine EPD-Testsuite aus: Stellungen mit ihrem besten Zug (`bm`), den zu vermeidenden Zügen
(`am`) oder, bei der Strategic Test Suite, den Punkten mehrerer Züge (`c0 "f5=10, Be5+=2"`).

- **Suite**: eine EPD-Datei oder ein EPD-Buch der Bibliothek. Die Zeilen ohne legale Stellung oder ohne eine dieser
  Operationen werden weggelassen (ihre Zahl wird angezeigt).
- **Engines**: beliebig viele Engines der Bibliothek mit ihren Optionen; *Hash* und *Threads* erzwingen einen Wert für
  alle (0 = der eigene jeder Engine).
- **Zeit**, **Knoten** oder **Tiefe** pro Stellung. *Gefunden seit (Halbzüge)*: Eine Suche endet, sobald eine Lösung
  über so viele weitere Halbzüge Tiefe der erste Zug der Engine geblieben ist (0 = jede Suche nutzt ihre ganze Zeit).
- **Automatische Parallelität**: mit einer Zeit die physischen Kerne − 1, geteilt durch die Threads der Engines; mit
  Knoten oder einer Tiefe jeder Hardware-Thread. Wenn **Einstellungen** › *Kerne außerhalb von Turnieren* Kerne wählt,
  halten sich die Engines der Suite daran, und die Zahl ist eine pro gewähltem Kern oder pro Thread.

Eine Stellung ist gelöst, wenn der endgültige Zug der Engine eine Lösung ist: einer aus `bm`, keiner aus `am`, oder, nur
mit Punkten, der Zug mit den meisten. Die Lösungszeit ist der Zeitpunkt, an dem sich die Engine auf diesen Zug
festgelegt hat. Das Raster zeigt die Stellungen gegen die Engines, ✓ mit der Lösungszeit oder ✗ mit dem gespielten Zug,
und die STS-Punkte; die Summen stehen vorn: gelöste Stellungen, ihre durchschnittliche Zeit und die STS-Punktzahl. Ein
beendeter Lauf wird in `suites/` im Profil aufbewahrt; *Mit einem gespeicherten Lauf vergleichen…* fügt die Spalten
eines früheren Laufs derselben Suite hinzu, um Versionen einer Engine zu vergleichen. *CSV exportieren…* schreibt das
Raster.

## Neues Turnier
<!-- en: new-tournament 6d169de4 -->

**Turniere → Neues Turnier** öffnet die Einrichtung: eine Karte mit zugeklappten Zeilen, die sagen, wie die Partien
gespielt werden, die Teilnehmer mit der Engine-Bibliothek daneben, und rechts eine laufend aktualisierte
Zusammenfassung (Zahl der Partien, Partien pro Engine, geschätzte Dauer, Eröffnungen, gemeinsame Einstellungen,
Zeitvorgabe). Die Einrichtung des letzten Turniers bleibt erhalten, so dass ein erneuter Test zweier Versionen einer
Engine so geht: A und B wählen, **Start**.

Alles auf der Seite geht auch mit der Tastatur: Tab und die Pfeiltasten wechseln zwischen den Zeilen, den Listen und
den Knöpfen, Enter oder die Leertaste öffnet eine Zeile oder eine Liste, und die Tasten der
[Teilnehmer und der Bibliothek](#teilnehmer-und-bibliothek) funktionieren dort. **Start** legt das Turnier an und
spielt es; **Zur Warteschlange hinzufügen** hebt es für später auf (siehe
[Warteschlange und Neustart](#warteschlange-und-neustart)).

### Die Zusammenfassung und ihre Prüfungen
<!-- en: the-summary-and-its-checks d0557940 -->

Die Zusammenfassung gibt den Speicher an, den die Hashtabellen belegen können: zwei Engine-Prozesse pro gleichzeitig
gespielter Partie und die Engines, die auf ihre nächste Partie warten, jeweils mit ihrem `Hash`. Übersteigt dieser
Bedarf den freien Speicher, warnt sie (das System wird auslagern) und nennt die Engine mit dem größten `Hash`;
übersteigt er den eingebauten Speicher, startet das Turnier nicht. `--run` sagt dasselbe. Lässt das Speicherbudget der
**Einstellungen** weniger Partien gleichzeitig zu als die Parallelität, sagt die Zusammenfassung, wie viele (jede
Partie belegt den `Hash` ihrer beiden Engines und was deren Prozesse sonst noch belegen), und die Zeile
*Parallelität* ebenso; das Gleiche gilt für die Partien mit einer Engine, die eine GPU nutzt, gemessen an den *GPUs*.
Sie nennt außerdem die Engines, deren Programm sich seit ihrem letzten Turnier geändert hat (ein neuer Build), mit
*Was sich geändert hat*, wenn die Karte der Engine neue Standards oder Optionen auflistet (siehe
[Neu gebaute Programme](#neu-gebaute-programme)).

Was schiefgehen würde, wird mit der Engine, der Ressource und der Behebung genannt, einem Knopf unter der Zeile (die
Befehlspalette listet dieselben Behebungen auf):

- ein Programm oder ein Arbeitsverzeichnis, das nicht gefunden wird: *Engine öffnen* (ihre Karte auf der Seite
  Engines), *Suchen…*; ein Eröffnungsbuch, das nicht gefunden wird: *Suchen…*;
- eine Engine, deren eigene `Threads` (ihre Einstellung, sonst ihr Standard: Manche Engines nehmen jeden Kern) über
  den Threads liegen, die jeder Partie bei der Zahl gleichzeitiger Partien zustehen (mit einer Uhr und mehreren
  Partien gleichzeitig gemessen an den physischen Kernen; eine Partie allein hat alle Hardware-Threads, ihre beiden
  Engines denken abwechselnd), oder über der Hälfte der Hardware-Threads, wenn mehrere Partien gleichzeitig laufen:
  *Threads auf N senken* setzt die Option der Engine in der Bibliothek, *Engine öffnen*. `Threads`, die die
  Einrichtung über die Maschine hinaus vorgibt, bekommen *Threads auf N senken* dort, wo sie vorgegeben werden (die
  Zelle des Teilnehmers, die gemeinsamen Einstellungen). Wenn eine Partie nach der anderen sie fassen würde, setzt
  *Eine Partie nach der anderen* stattdessen die Parallelität auf 1, und die Engines behalten ihre Threads. Die
  Teilnehmerliste markiert eine solche Engine mit einem *!*, die Engines des Matches werden darunter gekennzeichnet;
- ein Optionswert, den eine Engine ablehnt (außerhalb ihres Bereichs, keiner ihrer Auswahlwerte, eine Option, die sie
  nicht mehr hat): fastchess sendet ihn nicht, und die Engine spielt mit ihrem Standard;
- die Syzygy-Tablebases, die das Turnier verwendet: die Ordner der Abschätzung und das, worauf der `SyzygyPath` jeder
  Engine zeigt (mehrere Ordner, unter Windows durch `;` getrennt, sonst durch `:`). Für die verwendete Steinzahl (die
  *Max. Steine* der Abschätzung, sonst die größten gefundenen Tabellen) muss jede WDL-Datei (`.rtbw`) da sein, und
  keine Datei darf abgeschnitten sein (eine Syzygy-Datei ist 16 Bytes länger als ein Vielfaches von 64; Engines lassen eine
  Datei anderer Größe weg, und manche bleiben stehen, wenn sie auf sie stoßen): *Syzygy 6 Steine: 14 Dateien fehlen in
  D:\TB (KRPPvKR.rtbw…)*, *Abschätzung bis 6 Steine, aber nur 5-Steiner-Dateien gefunden*, *SyzygyPath von Alpha zeigt
  auf einen Ordner ohne Tablebase-Dateien*, mit *Ordner öffnen* und *Auf 5 Steine senken*; der Tooltip listet die
  Dateien auf. Das sind Warnungen: Die Abschätzung und die Engines kommen ohne die fehlenden Dateien aus. Nur eine
  Abschätzung ohne Ordner, oder deren Ordner keine Tabelle enthalten, hält das Turnier bei seinem Start an (fastchess
  lehnt sie ab): *Suchen…* wählt einen anderen Ordner. Die Ordner werden im Hintergrund gelesen, und erneut alle paar
  Sekunden, solange die Zusammenfassung angezeigt wird.

Ein abgelehnter Start nennt dieselben Probleme, mit ihren Behebungen und *Protokoll öffnen*. Jedes Problem hat ein
**?**, das seinen Eintrag in der [Fehlerbehebung](#fehlerbehebung) öffnet.

### Profile und Vorlagen
<!-- en: profiles-and-templates df08e65d -->

**Profile.** Die ersten fünf Zeilen, *Format*, *Bedenkzeit*, *Eröffnungen*, *Abschätzung* und
*Engine-Einstellungen*, sind jeweils ein benanntes Profil: Seine Liste wählt eines, die Zeile daneben sagt, was es
spielt („40 Züge in 15 min, wiederholt“, „Remis 40/8/10 cp · TB 6 Steine“; ihr Tooltip gibt dasselbe so an, wie
cutechess und fastchess es schreiben, `tc=40/900`, `-draw movenumber=40 movecount=8 score=10`), und ✎ oder ein Klick
auf diese Zeile öffnet die Einzelheiten direkt darunter. Eine Änderung nur für dieses Turnier setzt einen Punkt neben
das Profil, und seine Liste und seine Einzelheiten bieten *… aktualisieren* (das Profil übernimmt die Änderung, für
jedes Turnier und jede Vorlage, die es verwendet), *Zurücksetzen* und *Als Profil speichern…* (unter einem neuen
Namen). Das Programm bringt Vorgaben mit:

- Bedenkzeiten: 10+0.1 und 60+0.6 (die kurzen und langen Tests von fishtest), 2+1, 40/4, 40/15 und 40/20 (40 Züge in
  4, 15 oder 20 Minuten, wiederholt, wie Ranglisten sie spielen) und 200k Knoten pro Zug;
- Formate: SPRT Verbesserung [0, 3] und keine Verschlechterung [-5, 0], ein Match über 1000 Partien, ein Rundenturnier,
  ein Gauntlet, ein Schweizer System mit 9 Runden, ein K.-o.-System und ein Mannschaftskampf;
- Abschätzungen: keine, eine Standard-Abschätzung (Remis ab Zug 40 nach 8 Zügen innerhalb von 10 cp, Verlust nach 3
  Zügen bei 600 cp) und dieselbe mit den Tablebases bis 6 Steine;
- Engine-Einstellungen: die eigenen jeder Engine, oder Hash 16, 64 oder 256 MB mit 1 Thread und ausgeschalteten
  eigenen Büchern der Engines;
- Eröffnungen: kein Buch, oder die 960 Stellungen von Chess960.

Ein eigenes Profil, das unter dem Namen einer Vorgabe gespeichert wird, tritt an ihre Stelle; löschen Sie es (aus seiner
Liste, nach einer Bestätigung), kommt die Vorgabe zurück, und die Einrichtungen und Vorlagen, die es verwendet haben,
behalten seine Werte. Profile werden in `profiles.json` im Profilordner gespeichert, und die Befehlspalette (Strg+K)
listet sie auf: Wählen Sie eines, wird es auf die Einrichtung angewendet. Die Palette öffnet außerdem jede Zeile der
Einrichtung über ihren Titel und lädt oder speichert Vorlagen. Die Syzygy-Verzeichnisse stehen in keinem Profil: Diese
gehören zu diesem Computer, und die Abschätzung und die Engines teilen sie sich. Die Zeilen *Parallelität* und *PGN und
Sonstiges* enthalten, was nur zu diesem Turnier gehört.

**Vorlage** und **Name**, neben *Start*: Eine Vorlage ist die ganze Einrichtung, ein Profil für jeden Abschnitt plus
das, was kein Profil enthält (der Name, die Teilnehmer, die Parallelität, die PGN-Dateien, die Übertragung). Das Menü
lädt eine oder speichert die Einrichtung als Vorlage (*Einrichtung als Vorlage speichern…*, das nachfragt, bevor es
eine Vorlage gleichen Namens ersetzt), und auch die Befehlspalette lädt sie. Ein Abschnitt, der beim Speichern der
Vorlage seinem Profil folgte, folgt diesem Profil weiter, so dass ein aktualisiertes Profil jede Vorlage aktualisiert,
die es verwendet; ein für jenes Turnier geänderter Abschnitt behält seine eigenen Werte. Vorlagen früherer Versionen
werden so geladen, wie sie waren, und ihre Abschnitte erhalten die Profile, denen sie entsprechen. Ein leerer Name wird
aus den Engines gebildet.

### Format
<!-- en: format 29a36e7c -->

Der Tooltip jedes Formats sagt, was es ist.

- *Match*: zwei Engines, A (die getestete Engine; jede Statistik ist aus ihrer Sicht) und B (die Vergleichsbasis). Eine
  feste Zahl von Partien, bis Sie es anhalten, oder ein SPRT: elo0, elo1, alpha, beta, Modell (`normalized` verwendet
  nElo-Grenzen wie fishtest und OpenBench, `logistic` klassische Elo, `bayesian` BayesElo) und eine optionale Höchstzahl
  von Partien. Die Profile SPRT Verbesserung und keine Verschlechterung geben die üblichen Grenzen vor, und die Zeile
  unter den Grenzen sagt, wie viele Partien der Test voraussichtlich dauert. *Rechner…* zeichnet, wie der SPRT-Rechner
  von fishtest, die Wahrscheinlichkeit, dass H1 angenommen wird, und die erwartete Zahl der Partien in Abhängigkeit vom
  wahren Elo-Unterschied, aus einer erwarteten Remisquote und dem RMS-Bias der Eröffnungen; *Diese Grenzen verwenden*
  kopiert die ihm gegebenen Grenzen zurück in die Einrichtung. *Elo-Verschiebung* (standardmäßig 0) wird zu beiden
  Grenzen addiert, um gegen eine Version zu testen, die bekanntlich um so viel stärker oder schwächer ist: [0, 3] mit
  einer Verschiebung von 5 ergibt den SPRT [5, 8], den die Zusammenfassung, die Übersicht und der Headless-Modus als
  `SPRT [0, 3] + 5` schreiben; der Rechner und die Zeile unter den Grenzen berücksichtigen sie. *Min. Partien*
  (standardmäßig 0, keine) hält die Entscheidung zurück, bis so viele Partien gespielt sind, während die LLR weiter
  berechnet und angezeigt wird, um einen kurzen Test vor einem frühen Glückstreffer zu schützen: Eine LLR jenseits einer
  Grenze vor diesem Punkt wird unter dem LLR-Balken gemeldet, und das Match geht weiter; sind die Partien erreicht,
  beendet das nächste Paar, das mit der LLR jenseits einer Grenze endet, das Match. Eine Höchstzahl an Partien unter der
  Mindestzahl beendet das Match ohne Entscheidung. Das ist der schnellste Weg, zwei Versionen einer Engine zu
  vergleichen, und mehr braucht es nicht. *Farben* (standardmäßig *Abwechselnd*) legt fest, wer Weiß hat: A und B im
  Wechsel, oder *A immer mit Weiß* oder *B immer mit Weiß*, wie fastchess' `-noswap` (und `-reverse`), für
  Vorgabepartien, in denen die stärkere Engine immer die benachteiligte Seite haben muss, oder für eine Eröffnung, die
  nur von einer Seite erprobt wird. Die Partien gehen weiterhin in Paaren, beide mit denselben Farben, aber jede Partie
  hat ihre eigene Eröffnung, die nächste des Buchs (wie fastchess' `-games 1`): Die Paare und ihre Statistiken bleiben,
  das Ergebnis enthält den Vorteil von Weiß, und der RMS-Bias, den das Vertauschen der Farben aufhebt, wird nicht
  angezeigt. Die Zusammenfassung und der Kopf des Matches zeigen es an.
- *Rundenturnier*: Jede Engine spielt gegen jede andere, *Zyklen*-mal, jedes Mal zwei Partien mit vertauschten Farben
  (was cutechess Runden nennt, mit 2 Partien pro Begegnung). Die Runden folgen Berger-Tabellen, so dass jede Engine
  einmal pro Runde spielt.
- *Gauntlet*: Die ersten Engines, so viele wie *Getestete Engines* angibt (die gesetzten), spielen gegen jede andere,
  die anderen spielen nicht gegeneinander.
- *Schweizer System*: eine Zahl von *Runden*. Jede Runde besteht aus zwei Partien mit vertauschten Farben gegen eine
  Engine mit ähnlicher Punktzahl; niemand trifft zweimal auf denselben Gegner, wenn es sich vermeiden lässt. Bei einer
  ungeraden Zahl von Engines bekommt die am niedrigsten platzierte Engine, die noch kein Freilos hatte, eines, das
  einen Punkt wert ist.
- *K.-o.-System*: Die Engines werden in der Reihenfolge ihrer Liste gesetzt, die oben Gesetzten bekommen die Freilose,
  wenn das Feld keine Zweierpotenz ist, und die ersten beiden Gesetzten können sich erst im Finale treffen. Ein Match
  besteht aus so vielen Partiepaaren, wie *Partiepaare pro Match* angibt; ein unentschiedenes Match bekommt jeweils ein
  weiteres Paar, bis zu zehn, danach kommt die höher gesetzte Engine weiter.
- *Mannschaftskampf*: zwei Mannschaften von Engines, um eine Familie von Engines oder eine Reihe von Versionen als
  Ganzes mit einer anderen zu vergleichen. *Paarungen*: *Jeder gegen jeden*, jede Engine einer Mannschaft gegen jede
  Engine der anderen, ein Gegner pro Runde (ein Scheveninger System; die Mannschaften dürfen verschieden groß sein),
  oder *Brett gegen Brett*, die erste Engine jeder Mannschaft gegen die erste der anderen, die zweite gegen die zweite
  und so weiter (gleich große Mannschaften). Jede Paarung wird *Zyklen*-mal gespielt, jedes Mal zwei Partien mit
  derselben Eröffnung und vertauschten Farben; die Farben der ersten Partie wechseln von Brett zu Brett und von einem
  Zyklus zum nächsten. *Mannschaft A* und *Mannschaft B* benennen die Mannschaften („Mannschaft A“ und „Mannschaft B“
  ohne Namen); daneben steht, wie viele Engines jede hat. Die Mannschaften werden in der Teilnehmerliste gebildet: Die
  obere Hälfte der Liste ist Mannschaft A, die untere Mannschaft B (Mannschaft A bekommt die überzählige), bis Engines
  einer Mannschaft zugeteilt werden.

### Teilnehmer und Bibliothek
<!-- en: participants-and-the-library a7ef2e55 -->

**Teilnehmer**, mit der **Bibliothek** daneben (in einem schmalen Fenster darunter). Jeder Teilnehmer ist eine Zeile:
sein Platz (ein Stern für die gesetzten Engines eines Gauntlets), sein Name, seine Referenz-Elo, was er anders spielt
als die gemeinsamen Einstellungen („Hash 512 MB · 80 % der Zeit“) und ⋯, hervorgehoben, wenn er eigene Einstellungen
hat. ⋯, ein Rechtsklick oder die Menütaste öffnet sie: sein eigener `Hash`, eigene `Threads`, feste Knoten oder Tiefe,
Zeitvorgabe (ein Prozentsatz der Bedenkzeit, für eine Uhr), sein eigenes *Buch*, *Diese Engine noch einmal, mit einem
anderen Buch*, die Verschiebe-Befehle und *Entfernen*. Die Reihenfolge der Liste ist die Setzliste: Ziehen Sie
Teilnehmer, um sie umzuordnen (die Gesetzten zuerst), oder drücken Sie Strg+Hoch oder Strg+Runter, um sie ganz nach oben
oder unten zu schicken, Alt+Hoch oder Alt+Runter, um sie um eins zu verschieben. Strg- oder Umschalt-Klick wählt mehrere
aus; Entf (oder *Entfernen*) entfernt sie.

In einem Mannschaftskampf ist der Platz die Mannschaft und das Brett, A1, A2… für Mannschaft A, B1, B2… für
Mannschaft B, in der Reihenfolge der Liste (Brett gegen Brett spielt A1 gegen B1). Das Menü ⋯ teilt den Teilnehmer
einer Mannschaft zu; *Mannschaft A* und *Mannschaft B* unter der Liste teilen die ausgewählten Teilnehmer einer
Mannschaft zu, und *Hälften* bildet die Mannschaften wieder aus den Hälften der Liste (die Befehlspalette bietet
dasselbe). Eine Engine, die nach der Wahl der Mannschaften hinzukommt, tritt der kleineren bei. Die Zusammenfassung
sagt, wie viele Engines jede Mannschaft hat, und ein Start wird mit Grund abgelehnt, wenn eine Mannschaft leer ist
oder, bei Brett gegen Brett, wenn die Mannschaften verschieden groß sind.

Die Bibliothek listet die aktiven Engines mit ihrer Referenz-Elo auf, sortiert nach Name oder nach Elo (Klick auf die
Spalte), ein `!` bei denen mit einem Problem (Programm fehlt oder neu gebaut, letzte Prüfung fehlgeschlagen: der Tooltip
sagt, was) und ein ✓ bei denen, die schon mitspielen. Der Filter durchsucht die Namen, die Namen, die die Engines
melden, ihre Autoren, Programme, Notizen und Gruppen (Strg+F gibt ihm die Tastatur; Enter darin fügt die ausgewählten
Engines hinzu, oder die erste angezeigte); ein Chip pro Gruppe zeigt nur diese Gruppe, und *Alle angezeigten hinzufügen*
fügt die ganze Gruppe hinzu. Doppelklicken Sie eine Engine, oder wählen Sie mehrere mit Strg oder Umschalt aus (Strg+A:
alle angezeigten) und drücken Sie Enter, um sie hinzuzufügen; oder ziehen Sie sie an eine Stelle unter den Teilnehmern.
*Vorschlagen…* wählt die N aktiven Engines aus, die funktionieren und deren Referenz-Elo der des ersten Teilnehmers (der
getesteten Engine eines Gauntlets) am nächsten liegt, standardmäßig höchstens 150 entfernt; Enter fügt sie hinzu. Bei
einem Match füllt die Bibliothek A, dann B (B wird ersetzt, wenn beide gewählt sind), und eine auf A oder B gezogene
Engine nimmt deren Platz ein.

### Eigene Bücher der Teilnehmer
<!-- en: participants-own-books 580e52cc -->

*Buch*: ein eigenes Eröffnungsbuch des Teilnehmers, wie `book=`/`bookdepth=` bei Cute Chess: ein Polyglot- (`.bin`)
oder PGN-Buch der Seite Bücher und wie tief ihm gefolgt wird, in Halbzügen ab Partiebeginn, die Eröffnung des Turniers
eingeschlossen (*alles*: solange das Buch einen Zug hat; bei einem PGN-Buch die ersten 40 Halbzüge seiner Partien).
Ein PGN-Buch wird zuerst in ein Polyglot-Buch umgewandelt: die Züge jeder Partie bis zu dieser Tiefe, jeder Zug
gewichtet nach der Zahl der Partien, die ihn spielen; Partien mit einem illegalen Zug werden weggelassen und gezählt.
Das läuft im Hintergrund, sobald das Buch gewählt ist (Fortschritt auf dem Knopf *Buch*, in seinem Popup und in der
Zusammenfassung), und wird im Ordner `book-cache` des Profils aufbewahrt, bis sich die Datei oder die Tiefe ändert;
ein Start, der vorher kommt, wartet darauf. Ein Buch, das sich nicht vorbereiten lässt, zeigt in seinem Popup, warum,
mit *Erneut versuchen*; jeder Start versucht es ebenfalls erneut. Ein Turnier spielt aus dem Buch, das beim Start oder
Fortsetzen vorbereitet war, auch wenn sich die PGN-Datei inzwischen ändert.

Solange die Stellung in diesem Buch steht, spielt der Teilnehmer sofort den Zug des Buchs, gewählt nach den Gewichten
des Buchs, so wie der *Zufall* der Eröffnungen sie gestaltet (auch im Popup *Buch*, gleich für jedes Buch des Turniers:
siehe [Eröffnungen](#eröffnungen)); dann übernimmt seine Engine. Die Eröffnungen des Turniers, falls vorhanden, werden
zuerst gespielt, von jeder Engine; EPD-Bücher liefern nur diese und sind in der Liste ausgegraut. Um Bücher mit einer
Engine zu vergleichen, wählen Sie *Diese Engine noch einmal, mit einem anderen Buch* in ihrem Menü ⋯: Jede Kopie spielt
als `<engine> (<book>)`, so dass ihre Ergebnisse und ihre Wertung getrennt bleiben. In einem Match sitzen die Knöpfe
*Buch* neben A und B, und eine Engine kann mit zwei Büchern gegen sich selbst spielen. Buchzüge werden im PGN mit
`{book}` markiert; steht die Maus über einem Namen in der Tabelle, erscheint sein Buch. WinBoard-Engines können auch
eines haben.

### Engine-Einstellungen
<!-- en: engine-settings 7a93d075 -->

*Hash* und *Threads*, für jede Engine erzwungen, auch in einem Match (0 = die eigenen jeder Engine; die eines
Teilnehmers aus seinem Menü ⋯ gehen vor); *Syzygy-Tablebases für die Engines* gibt die Tablebase-Verzeichnisse
(dieselben wie die der Abschätzung) an jede Engine mit einer Option `SyzygyPath`, und *Eigene Bücher der Engines aus*
setzt `OwnBook` auf false, wo es existiert, so dass jede Partie aus den Eröffnungen des Turniers gespielt wird. Beide
sind standardmäßig aus.

### Bedenkzeit
<!-- en: time-control 672cb041 -->

Grundzeit und Inkrement in Sekunden, optional Züge pro Periode, und eine Toleranz, bevor eine Partie durch Zeit
verloren ist; eine feste Zeit pro Zug (`go movetime`, mit derselben Toleranz); eine feste Zahl von Knoten pro Zug; oder
eine feste Tiefe in Halbzügen (`go depth`), bei der keine Engine durch Zeit verlieren kann.

### Parallelität
<!-- en: concurrency 2a1855c3 -->

Die Zahl der gleichzeitig gespielten Partien. Im automatischen Modus wird sie beim Start ermittelt:

- feste Knoten oder Tiefe: eine Partie pro Hardware-Thread, da Hyper-Threading die gespielten Züge nicht ändert;
- mit einer Uhr: physische Kerne − 1, damit sich die Engines nicht gegenseitig bremsen.

*Kerne* wählt die Prozessoren, die die Engines nutzen dürfen: *Alle Kerne* (die Vorgabe), *P-Kerne* oder *E-Kerne* auf
einem Rechner, der beide hat (Intel seit der 12. Generation, Apple Silicon, die big- und LITTLE-Kerne von ARM), oder
*Ausgewählt…*: eine Liste, wie `taskset -c` sie schreibt (`0-7,16-23`), mit einer Karte der Kerne, gruppiert nach dem
Cache, den sie teilen; ein Klick nimmt einen Kern hinzu oder heraus, der Name einer Gruppe wählt nur diese Gruppe (die
Hälfte eines X3D-Prozessors mit dem großen Cache mit einem Klick). Der Prozess des Turniers hält sich daran, und ebenso
die Engines, die er startet. Unter macOS, das kein Programm auf bestimmten Kernen hält, lässt *E-Kerne* die Engines im
Hintergrund laufen, wie `taskpolicy -b`: kühler und längere Akkulaufzeit, langsamer, wenn der Mac beschäftigt ist; es
gibt dort weder *P-Kerne* noch *Ausgewählt…*. Auf einem Teil der Kerne ist die automatische Zahl eine Partie pro
gewähltem Kern mit Uhr, eine pro gewähltem Thread bei fester Knotenzahl oder Tiefe, und das Feld endet bei den gewählten
Threads. Ein Turnier behält seine Wahl, die seine Zeile in den Listen und seine Kopfzeile zeigen: auf einem Rechner
fortgesetzt, der ihr nicht folgen kann (P-Kerne auf einem Rechner mit nur einer Art von Kernen, ein fehlender
Prozessor), spielt es auf allen Kernen und sagt das in seiner Kopfzeile und in seinem Protokoll. Ein Turnier auf einem
Rechner der **Einstellungen** hat keine *Kerne*.

Die Zeile der Einrichtung und der Hinweis unter dem Feld sagen, welche Regel die Zahl bestimmt hat. *CPU-Affinität*
(standardmäßig aus; nicht unter macOS, das keine hat) bindet jede Partie an einen Prozessor unter den gewählten Kernen,
den sich ihre beiden Engines teilen, da sie nie gleichzeitig denken. fastchess unterstützt das nur für Engines mit einem
Thread, daher wird es automatisch ausgeschaltet, wenn eine Engine `Threads` > 1 hat. Eine Warnung erscheint, wenn
Parallelität × Threads die Hardware-Threads übersteigt (oder, mit einer Uhr und mehreren Partien gleichzeitig, die
physischen Kerne). Eine Partie allein darf alle Hardware-Threads nutzen: Die beiden Engines denken abwechselnd und
bremsen keine andere Partie, daher sagt die Zeile unter dem Feld nur, dass Hyperthreading über die physischen Kerne
hinaus wenig Geschwindigkeit bringt. *Spielen auf* wählt die Maschine, auf der das Turnier spielt (siehe [Ein Turnier
auf einer Maschine](#ein-turnier-auf-einer-maschine)).
### Eröffnungen
<!-- en: openings 0592eef6 -->

Ein EPD-, PGN- oder Polyglot-Buch (`.bin`), also eine Eröffnungssammlung, zufällige oder sequenzielle Reihenfolge, die
Zahl der aus einem PGN-Buch übernommenen Halbzüge, der Startindex und der Zufallsstartwert (0 = eine neue Reihenfolge
für jedes Turnier). Jede Eröffnung wird zweimal gespielt, mit vertauschten Farben (in einem Match, dessen *Farben*
festgelegt sind, jede Partie aus ihrer eigenen Eröffnung).

Einem Polyglot-Buch wird von der Ausgangsstellung bis zu einer Tiefe gefolgt (8 Halbzüge, sofern nicht anders
eingestellt), wobei die Züge wegfallen, die weniger als ein Zehntel des besten Zugs ihrer Stellung wiegen; seine Linien
(eine für jede erreichte Stellung, die erste, die sie erreicht) werden einmal in `<book>-<N>plies.pgn` im Turnierordner
geschrieben und wie ein PGN-Buch gespielt: Jede Partie beginnt aus der Ausgangsstellung, und ihr PGN enthält die Züge
des Buchs, mit `{book}` markiert. In zufälliger Reihenfolge werden sie in der Reihenfolge geschrieben, in der sie
gezogen werden, jede einmal: Eine Linie kommt umso früher, je wahrscheinlicher sie nach den Gewichten ihrer Züge ist, so
dass ein Turnier, das nur einen Teil des Buchs spielt, zuerst seine Hauptlinien spielt; derselbe Startwert zieht
dieselbe Reihenfolge erneut. In sequenzieller Reihenfolge behalten sie die Reihenfolge des Buchs. Ein Turnier, das von
einer früheren Version gestartet wurde, die die erreichten Stellungen in `<book>-<N>plies.epd` schrieb, spielt weiter
von diesen Stellungen aus. *Zufall* (−100 bis 100, standardmäßig 0) legt fest, wie die Gewichte zählen, so wie Polyglot
und Cute Chess einen Buchzug wählen: 0 die Gewichte, wie sie sind, −100 nur den besten Zug jeder Stellung (eine Linie,
es sei denn, mehrere teilen das beste Gewicht), 100 jeden Zug gleich (die seltenen Züge kommen zurück); dazwischen
quadriert −50 die Gewichte, und 50 nimmt die Quadratwurzel aus ihnen. Er wählt auch die Züge der eigenen Bücher der
Teilnehmer und wird für sie auch bei einem EPD- oder PGN-Buch angezeigt; die Zusammenfassung nennt ihn, und die
Schlusszeile der Tabellenkopien gibt das Buch mit seiner Tiefe an und, bei einem Polyglot-Buch, diesen Zufall.

*Varianten als eigene Linien* (ein PGN-Buch; standardmäßig aus) macht auch jede Variante seiner Partien zu einer
Eröffnung: die Züge vor ihr, dann ihre eigenen bis zu ihrem Ende, nach der Hauptlinie der Partie, verschachtelte
Varianten eingeschlossen; eine Linie, die die Halbzüge auf eine schon von ihrer Partie gegebene kürzen, kommt nur
einmal. Ohne das wird nur die Hauptlinie jeder Partie gespielt, und die Zusammenfassung sagt, wie viele Varianten nicht
gespielt werden, mit *Seine Varianten spielen*. Die Linien werden einmal nach `<book>-lines.pgn` im Turnierordner
geschrieben, an den Halbzügen gekürzt, und wie jedes PGN-Buch gespielt, das die Zeile unter der Tabelle mit seinen
Varianten nennt. Um mehrere Züge in einer Stellung zu probieren, schreiben Sie sie als Varianten einer Partie
(`12...Qc7 (12...d6) (12...d5) (12...f6) (12...O-O)`), nehmen Sie den Haken bei *Zufällige Reihenfolge* weg, und jeder
wird so oft gespielt wie die anderen, in der Reihenfolge des Buchs, jeder zweimal mit vertauschten Farben; der Reiter
*Eröffnungen* gibt dann die Ergebnisse jedes einzelnen. Die eigenen PGN-Bücher der Teilnehmer zählen damit auch die Züge
ihrer Varianten, wie die ihrer Partien (jeden Zug einmal je Partie); für sie wird das Kästchen auch ohne PGN-Buch
gezeigt.

In einem Rundenturnier, einem Gauntlet, einem Schweizer System oder einem Mannschaftskampf gibt *Dieselbe Eröffnung
für alle Paare einer Runde* jedem Partiepaar einer Runde dieselbe Eröffnung (bei Brett gegen Brett ist ein Zyklus eine
Runde: Jedes Brett spielt dieselbe Eröffnung), für jede Runde die nächste des Buchs, so dass keine Engine leichtere
Eröffnungen bekommt als die anderen ihrer Runde (eine später hinzugefügte Engine holt in eigenen Runden auf, jede mit
ihrer Eröffnung).

*Unausgeglichene Eröffnungen markieren* (standardmäßig aus) zeigt, während die Partien eintreffen, die Eröffnungen, die
die Partie von sich aus entscheiden: Eine Partie wird bei ihrem Ende markiert, wenn beide Engines für jeden ihrer
ersten Züge nach dem Buch (standardmäßig 4; die Buchzüge aus dem eigenen Buch eines Teilnehmers zählen als Buchzüge)
dieselbe Seite mit mindestens der Bewertung (standardmäßig 200 cp) vorne sahen. Die Option liest die Bewertungen der
Engines, eine Engine, die keine angibt, markiert also nichts; die Ergebnisse werden nicht geändert. Der Tab *Partien* filtert
solche Partien (*Unausgeglichene Eröffnung*), der Tab *Eröffnungen* markiert ihre Eröffnungen mit einem `!` und zählt
sie, und die Übersicht zählt die Partien. *Das Paar mit einer anderen Eröffnung neu spielen* annulliert ein solches
Paar, sobald seine beiden Partien gespielt sind (sie bleiben in den PGN-Dateien und im Journal, wie jede annullierte
Partie), und spielt es neu aus einer Eröffnung am Ende des Buchs (in der Spielreihenfolge des Buchs), die das Turnier
zuletzt spielen würde, so dass sich die Eröffnungen der kommenden Paare nicht verschieben; höchstens dreimal für ein
Paar, danach zählt das Paar, markiert. Die Konsole und die Übersicht sagen, wie viele Eröffnungen ersetzt wurden.

### Chess960
<!-- en: chess960 515f3f2d -->

Fischer Random, in den Eröffnungen: ohne Buch die 960 Startstellungen in zufälliger Reihenfolge (einmal in
`chess960.epd` im Turnierordner geschrieben); mit einem Buch seine Stellungen. Jede Engine muss Chess960 spielen:
UCI-Engines mit der Option `UCI_Chess960`, WinBoard-Engines mit der Variante `fischerandom`. Die Zusammenfassung nennt
die, die es nicht tun, und ein solches Turnier startet nicht.

### Abschätzung
<!-- en: adjudication a18dca1e -->

Remis (ab einer Zugnummer, für N aufeinanderfolgende Züge, unter einer Bewertung), Aufgabe (N aufeinanderfolgende Züge
über einer Bewertung, optional mit Zustimmung beider Engines), eine Höchstzahl von Zügen und Syzygy-Tablebases.

### PGN und Sonstiges
<!-- en: pgn-and-misc ddcc7fe4 -->

- Name der Veranstaltung: Sein Tooltip nennt die beiden PGN-Dateien, in die jede Partie geschrieben wird.
- *Jede Partie zusätzlich anhängen an*: eine eigene PGN-Datei, an die jedes Turnier seine Partien anhängt, wie
  `-pgnout` bei cutechess (nie überschrieben, im Kommentarstil ChessBase / Lichess oder cutechess), in der Reihenfolge
  des Spielplans: die beiden Partien einer Eröffnung nebeneinander, die Runden der Reihe nach, egal in welcher
  Reihenfolge sie enden. Eine Partie wartet dort, bis die vor ihr geschrieben sind; ein Fortsetzen macht weiter; lässt
  sich die Datei nicht schreiben (gesperrt, verschoben), warten die Partien, und das Turnier geht weiter, mit einer
  Warnung in der Übersicht. Ein Absturz oder ein Stromausfall während des Anhängens schreibt Partien nie doppelt: Das
  Fortsetzen prüft die Datei und vervollständigt einen abgebrochenen Schreibvorgang, und es entfernt nie etwas aus ihr.
- Zusätzliche Felder in den Zugkommentaren (nodes, seldepth, nps, pv, tbhits, `wdl=W/D/L` für die Engines, die es
  melden, und die Entscheidungszeit `dt=`: wann sich die Engine auf den gespielten Zug festgelegt hat), standardmäßig
  an, da die Diagramme des Tabs *Partien* sie lesen (pv macht das PGN merklich größer). Sind alle aus, enthält der
  Kommentar eines Zuges nur seine Bewertung, Tiefe und Zeit.
- *Eine abgestürzte Engine neu starten* und *Das Turnier anhalten, wenn eine Engine nicht startet* (standardmäßig aus:
  siehe [Wenn eine Engine nicht starten kann](#wenn-eine-engine-nicht-starten-kann)).
- Das Engine-Log jeder Partie behalten (für die Partien, die schlecht enden, wird es immer behalten).
- *Matt-PVs prüfen*: Die PV einer Mattbewertung muss die richtige Länge haben und im Matt enden. Jede PV wird auf
  illegale Züge geprüft, auf Züge nach dem Ende der Partie und auf einen besten Zug, der nicht ihr erster Zug ist; die
  Züge mit einer falschen PV werden im Tab Partien markiert und ins Protokoll geschrieben.

### Tipps für die Einstellungen
<!-- en: tips-for-the-settings bdbfc7b7 -->

- **Zwei Versionen einer Engine vergleichen**: ein SPRT, Verbesserung [0, 3] für eine Änderung, die etwas bringen soll,
  keine Verschlechterung [-5, 0] für eine Vereinfachung oder ein Aufräumen. Zuerst eine kurze Bedenkzeit (10+0.1), dann
  eine lange (60+0.6) für das, was besteht. Verwenden Sie ein Buch mit ausgeglichenen Stellungen, nicht die
  Ausgangsstellung: Sonst wäre jede Partie eine von wenigen Eröffnungen.
- **Parallelität**: Lassen Sie sie automatisch. Mit einer Uhr bremsen sich die Engines bei mehr Partien als physischen
  Kernen weniger einem gegenseitig, und die Ergebnisse verschieben sich; mit Knoten oder einer Tiefe pro Zug darf jeder
  Hardware-Thread spielen.
- **Threads**: 1 pro Engine zum Testen; viele Partien mit je einem Thread liefern mehr Ergebnisse pro Stunde als wenige
  Partien mit vielen Threads. Geben Sie jeder Engine dieselben `Threads` und denselben `Hash` unter
  *Engine-Einstellungen*. Um zu sehen, wie zwei Engines eine Stellung mit der ganzen Maschine spielen, geben Sie ihnen
  alle Hardware-Threads und stellen Sie *Parallelität* auf 1: Die Engines denken nie in der Zeit des Gegners, also
  abwechselnd.
- **Hash**: genug für die Bedenkzeit (16 bis 64 MB bei 10+0.1, 256 MB bei 40/15 und länger); die Zusammenfassung sagt,
  wenn der Hash der Partien nicht mehr in den Speicher passt.
- **Abschätzung**: Das Standardprofil spart in langen Turnieren Zeit, ohne die Ergebnisse stark zu verändern; lassen Sie
  sie aus, um die Endspiele einer Engine zu testen, oder verwenden Sie die Tablebases.
- **Eröffnungen**: Zufällige Reihenfolge mit festem Startwert macht einen Test exakt wiederholbar; *Dieselbe Eröffnung
  für alle Paare einer Runde* ist in einem Rundenturnier mit wenigen Zyklen fairer.
- **Mehrere Turniere**: Geben Sie dem wichtigsten ein größeres Gewicht, statt die anderen zu pausieren (siehe [Mehrere
  Turniere gleichzeitig](#mehrere-turniere-gleichzeitig)).

## Ein Turnier durchführen
<!-- en: running-a-tournament 9bcba803 -->

Ein laufendes oder geöffnetes Turnier hat einen Arbeitsbereich mit einem Kopf (Name, Fortschritt, *Pause*, *Stopp*,
*Klonen*, *Ordner*, *Layout*) und Bereichen, standardmäßig als Tabs gezeigt:

| Tab | Was er zeigt |
|---|---|
| Übersicht | Die bisherigen Ergebnisse und die Statistik, die Diagramme, die Checkliste vor dem Einsenden |
| Tabelle | Die Tabelle als Liste oder als Kreuztabelle, die Gegner einer Engine, die Kopien für ein Forum |
| Mannschaften | Ein Mannschaftskampf: der Stand der Mannschaften und die Kreuztabelle der beiden Mannschaften |
| Turnierbaum | Ein K.-o.-Turnier: der Turnierbaum, Runde für Runde |
| Spielplan | Jedes Partiepaar, und die Änderungen am Turnier |
| Übertragung | Live-Dateien, der TLCS-Server, die Webseite und lichess |
| Live | Die laufenden Partien |
| Partien | Die beendeten Partien, ihre Filter, ihr Nachspielen und ihr Export |
| Eröffnungen | Die Ergebnisse nach Startstellung |

### Übersicht
<!-- en: overview 4199cd3c -->

**Ein Match**: Elo und nElo mit ihrem 95-%-Konfidenzintervall, LOS, Punktzahl, Pentanomial-Zählungen, SPRT-Grenzen und
LLR. *Statistik* (zugeklappt) gibt die Zahlen von fishtest aus den Partien und aus den Paaren an: Punktzahl, Elo, nElo
und BayesElo mit DrawElo, Standardabweichung pro Partie, die LLR von beiden, das Varianzverhältnis von Paaren zu
Einzelpartien, den RMS-Bias der Eröffnungen, die Arten ausgeglichener Paare und die gewonnenen gegenüber den verlorenen
Paaren, die *Kopieren* mitnimmt. Dann die Diagramme: Elo und LLR im Zeitverlauf, Partielängen, wie Partien endeten, und
*Suche pro Engine*.

**Ein Turnier**: die Tabelle (mit *TF*, den Zeitverlusten jeder Engine, orange, sobald es einen gibt; ein *!* neben
einer Engine, die abgestürzt ist oder einen illegalen Zug gespielt hat), darunter die Elo jeder Engine mit ihrem
95-%-Intervall als Diagramm, dann *Suche pro Engine*, der Fortschritt nach Zyklus oder Runde, Partien pro Stunde und
verbleibende Zeit, die neuesten Ergebnisse.

*Suche pro Engine* gibt für jede Engine den Schnitt über die Züge, die sie gesucht hat, ohne Buchzüge: Tiefe, NPS, Zeit
pro Zug, Entscheidungszeit und Prozessornutzung; ein Klick auf eine Spalte sortiert die Engines danach. Neben ihren NPS
sagt ×4, dass die Engine mit 4 Threads sucht: Sie zählt mehr Knoten als mit einem, ohne deshalb schneller zu sein, also
vergleichen Sie ihre NPS mit Engines, die ebenso viele haben. Die NPS brauchen Engines, die sie angeben, und *nps* in
*PGN und Sonstiges*, um beim Fortsetzen zurückgelesen zu werden.

Beide zählen die Partien aus unausgeglichenen Eröffnungen und die ersetzten Eröffnungen, wenn die Einrichtung nach
ihnen sucht, mit *Zeigen* für diese Partien. Ein beendetes Turnier fügt eine *Checkliste vor dem Einsenden* hinzu: alle
Partien gespielt, jedes Paar mit beiden Farben, keine doppelten Partien, keine Abstürze, Zeitverluste oder illegalen
Züge (mit Knöpfen, die diese Partien öffnen), der Hash jeder Engine (angezeigt, nicht bewertet), Ponder aus, das
Eröffnungsbuch, die Tablebases.

### Tabelle
<!-- en: standings 5f5e0950 -->

Punkte, Partien, Zeitverluste (*TF*), Siege/Remis/Niederlagen, Wertungen mit ihrem Konfidenzintervall,
Sonneborn-Berger (Buchholz beim Schweizer System), Freilose. *Tabelle* listet sie mit einer Engine pro Zeile auf;
*Kreuztabelle* (Rundenturniere, bis zu 200 Engines) zeigt jede Paarung. *Reihenfolge:* nach Punkten, Punktzahl % oder
Setzliste (die die Spalten der Kreuztabelle eines Gauntlets an ihrem Platz hält). Ein Klick auf eine Engine listet
darunter ihre Gegner auf: Partien, mit Weiß, mit Schwarz, + = −, Punkte und %, wobei die Paare markiert sind, von denen
nur eine Partie gespielt wurde; ein Gauntlet öffnet sich mit seiner getesteten Engine ausgewählt.

*Kopieren* als Text oder als BBCode für einen Forumsbeitrag (mit einer Zeile, die Format, Bedenkzeit, Partien und
Buch angibt), und in einem Gauntlet *Gauntlet-Tabelle als Text* oder *Gauntlet-Tabelle als BBCode, für ein Forum* (die
getestete Engine, dann ihre Gegner nach ihren eigenen Punkten, jeder mit Punkten, %, Elo ±, W-L-D); *HTML
exportieren…*. Alle haben *TF* wie die Tabelle des Headless-Modus, folgen der gewählten Reihenfolge und enden mit
einer Zeile, die die gespielten von den geplanten Partien angibt, die Remisquote, die Bedenkzeit, das Buch (mit den
übernommenen Halbzügen bei einem PGN-Buch; bei einem Polyglot-Buch seine Tiefe und wie seine Züge gewählt wurden, z. B.
`book:Perfect2023.bin (8
plies, moves by weight)`) und die Veranstaltung. Die Kopien unterschreiben dann mit *RookStudio* und seiner
Version, und die Gauntlet-Tabelle ist mit = statt mit - liniert, damit sich eine in einem Forum gepostete Tabelle von
denen anderer Programme unterscheiden lässt.

### Mannschaften
<!-- en: teams 8c845645 -->

Nur bei einem Mannschaftskampf, im Tab *Tabelle* (wo er sich öffnet) und oben in der *Übersicht*: der Stand der
Mannschaften, „Lynx 17½ – 18½ Otter“, mit den gespielten Partien, der Punktzahl % von Mannschaft A, dem Elo-Unterschied,
für den diese Punktzahl steht, mit seinem 95-%-Intervall und der LOS, über die Partiepaare gezählt, so wie die
Statistik eines Matches (pentanomial); dann die Engines jeder Mannschaft mit ihren Partien, Punkten, %,
Wertung und den Punkten, die jede gegen jede Engine der anderen Mannschaft erzielt hat (B1, B2… als Spalten, der Name
unter dem Mauszeiger): die Kreuztabelle der beiden Mannschaften. *Tabelle* und *Kreuztabelle* zeigen die Engines wie
in jedem Turnier. *Kopieren* und *HTML exportieren…* geben die Stände der Mannschaften und die Engines beider
Mannschaften gegeneinander an, mit der Zeile darunter.

### Turnierbaum und Spielplan
<!-- en: bracket-and-schedule fe207ac0 -->

*Turnierbaum*, nur bei einem K.-o.-Turnier: der Turnierbaum, Runde für Runde, mit dem Stand jedes Matches.
*Spielplan*: jedes Partiepaar nach Zyklus oder Runde, mit seinem Zustand und der Eröffnung, die es spielt (sobald es
begonnen hat, oder sobald seine Runde begonnen hat, wenn sich die Runde eine teilt), und die Änderungen am Turnier
(siehe [Ein laufendes Turnier ändern](#ein-laufendes-turnier-ändern)).

### Live
<!-- en: live 59d5ab65 -->

Die laufenden Partien, als Mosaik von Brettern oder als eine Partie im Fokus mit den Uhren, der laufenden Suche jeder
Engine (Tiefe, Bewertung, Knoten, nps, PV in SAN), der Zugliste und der Partiegrafik (siehe
[Die Partiegrafik](#die-partiegrafik)): die Bewertungen der beiden Engines und in ihren Tabs ihre Gewinnchancen, die
Zeit pro Zug mit der Entscheidungszeit, die Tiefe mit seldepth, die Knoten, die Geschwindigkeit, die
Tablebase-Treffer, wie weit sie auseinanderliegen, oder wie viele Halbzüge eine PV von dem wiederholt, was die PV der
anderen Engine vorhergesagt hat. Die Anteile für Sieg/Remis/Niederlage (`UCI_ShowWDL`, beim Hinzufügen für die Engines
eingeschaltet, die es haben) folgen jeder Suchzeile; der Tab *S/R/N* zeichnet sie als Bänder, die Siege von Weiß
unten.

Wenn der Platz reicht (eine Partie im Fokus, ein großes Panel), hat jede Engine eine Karte: ihr Logo so hoch wie Name
und Uhr (wenn die Logos eingeschaltet sind, siehe [Darstellung](#darstellung)), was sie tut (sie denkt nach, oder der
Zug, den sie spielte), ihre Suche Zahl für Zahl (Tiefe und seldepth, Bewertung, Knoten, Geschwindigkeit, die
Tablebase-Treffer und die Hash-Füllung, wenn die Engine sie sendet, die bisher auf den Zug verwendete Zeit) und ihre
ganze PV; die wartende Engine zeigt, was sie beim Zug sagte, mit dem Moment, in dem sie sich entschied. Neben dem Mosaik
behält das Panel eine Zeile mit Zahlen und die ersten 12 Halbzüge der PV. *Bewertung für die Seite am Zug* | *Bewertung
für Weiß* rechts im Tab legt die Seite aller Bewertungen darin fest: die der Seite am Zug, wie fastchess sie ins PGN
schreibt, oder die von Weiß; die Bewertungsleiste und das Großbild zeigen immer die Sicht von Weiß.

Über den Zügen: die Eröffnung, der ECO-Code und der Name der tiefsten Stellung der Partie, die die Tabelle der benannten
Eröffnungen kennt (Buch- und Engine-Züge gleichermaßen, sodass auch eine Zugumstellung nach dem Buch benannt wird), mit
dem letzten Buchzug; und sobald die Syzygy-Tablebases des Turniers (die seiner Abschätzung, sonst die den Engines
gegebenen) die gezeigte Stellung kennen, ihr Urteil: die Seite, die gewinnt, mit der DTZ (die Halbzüge bis zum nächsten
Schlag oder Bauernzug: Syzygy-Tablebases kennen keine Distanz zum Matt), oder Remis, die 50-Züge-Regel nach dem Zähler
der Partie gezählt, außer die Abschätzung ignoriert sie. Jede Stellung wird einmal abgefragt, außerhalb der Threads, die
die Partien spielen. In der Liste hat jeder Engine-Zug seine Bewertung, Tiefe und Zeit; beim Darüberfahren kommen der
Moment, in dem sich die Engine entschied, und die Antwort hinzu, die sie erwartete (der zweite Zug ihrer PV: fastchess
spielt ohne Pondern). Buchzüge sagen *Buch*, eine Zeile markiert das Ende des Buchs, und der Zug, über den nachgedacht
wird, sagt *denkt nach*.

Das Mosaik hat ein Brett je Partie, die das Turnier gleichzeitig gespielt hat, nicht je Partie, die die Parallelität
erlaubt: mit weniger Partien als das werden die Bretter größer. Ein Brett, dessen Partie beendet ist, behält seine
Endstellung, bis die nächste Partie seines Platzes dort beginnt: gegen Ende eines Turniers bleiben die Bretter an ihrem
Platz, jedes mit dem Ende seiner letzten Partie. Bräuchten die Bretter einen Rollbalken, nimmt das Mosaik der Partie im
Fokus Breite weg, bis ihr 40 % der Seite bleiben.

Unter dem Brett: der 50-Züge-Zähler (Halbzüge seit dem letzten Schlagen oder Bauernzug, von 100), der
Materialunterschied mit den Figuren, die eine Seite mehr hat, und die verbleibenden Steine, mit *TB* markiert, wenn die
Tablebase-Abschätzung die Partie beenden kann; *Details unter den Brettern* fügt sie dem Mosaik hinzu. Darunter die
Knöpfe durch die Züge (siehe [Bretter und ihre Knöpfe](#bretter-und-ihre-knöpfe)): Die Partie im Fokus oder ein
abgetrenntes Brett lässt sich zurückblättern, während die Partie weiterläuft (auch mit ← → Pos1 Ende, einem Klick auf
einen Zug der Liste oder auf die Kurve), wobei die frühere Stellung mit ihrem Zug in der Liste und auf der Kurve
markiert gezeigt wird; *Zurück zum aktuellen Zug* (oder Ende, oder ein Klick auf den letzten Zug) lässt es der Partie
wieder folgen, wie bei jeder neuen Partie.

*Pfeile* (standardmäßig an) zeichnet den Zug, an den die Seite am Zug denkt, in der Farbe ihrer Engine und die
erwartete Antwort, heller, in der Farbe des Gegners, auf dem Brett im Fokus und den abgetrennten (nicht im Mosaik),
wenn es den aktuellen Zug zeigt. In einem Gauntlet zeigt *Getestete Engine unten* (standardmäßig an) jede neue Partie
von der Seite der getesteten Engine; Drehen (F oder sein Knopf) dreht das Brett weiterhin bis zur nächsten Partie um.
*Abtrennen* öffnet ein Brett in einem eigenen Fenster. Ein Rechtsklick auf ein Brett beendet seine Partie mit einem
Ergebnis (siehe [Ein laufendes Turnier ändern](#ein-laufendes-turnier-ändern)). *Großbild* zeigt die verfolgte Partie
fensterfüllend (siehe [Großbild](#großbild)).

### Großbild
<!-- en: big-screen 14c8f0d6 -->

Für einen Fernseher, einen Verein oder einen Stream zeigt *Großbild* (im Tab *Live*, auf einem abgetrennten Brett
oder in der Befehlspalette) eine Partie fensterfüllend, hell auf Schwarz: die Namen und Uhren der Spieler in großer
Schrift (die Seite am Zug und ihre laufende Uhr in Gelb, eine Uhr unter zehn Sekunden in Rot), die Bewertungsleiste,
die Bewertung, Tiefe und Geschwindigkeit der Suche, den letzten Zug auf dem Brett umrahmt und groß geschrieben, die
Eröffnung, die Linien der Engines (*Linien*, standardmäßig an: die der Seite am Zug, während sie sucht, in Gelb, die
der anderen von ihrem letzten Zug, höchstens zwei Zeilen je), das Urteil der Tablebases, sobald sie die Stellung
kennen, und die Züge in großer Schrift, der letzte markiert; das Ergebnis über dem Brett, sobald die Partie vorbei ist. Sein Text folgt
der Größe des Fensters und hat eine eigene Größe (*A-* / *A+* oder die Tasten + und -). Es zeigt die verfolgte Partie,
wechselt alle N Sekunden zwischen den laufenden Partien (*Jede Partie der Reihe nach*) oder folgt *Die
interessanteste*: der Partie, die dem Ausgleich am nächsten ist (unter gleich nahen der längsten), und bleibt bei ihr,
solange das so bleibt. Die
Bedienelemente erscheinen drei Sekunden lang, wenn sich die Maus bewegt (der Mauszeiger verschwindet mit ihnen); ← und
→ wechseln die Partie, F11 schaltet das Fenster auf Vollbild, Esc verlässt es. Ein auf einen anderen Bildschirm (den
Fernseher) verschobenes abgetrenntes Brett zeigt es in seinem eigenen Fenster, wobei F11 dieses Fenster auf Vollbild
schaltet, während das Hauptfenster weiterläuft; im Hauptfenster angedockt, zeigt das Hauptfenster es.

### Partien
<!-- en: games ba4a9604 -->

Die beendeten Partien mit ihrer Eröffnung (ECO-Code und Name) und ein Brett zum Nachspielen: die Knöpfe darunter,
← → Pos1 Ende und F, oder ein Klick auf einen Zug oder auf die Grafik; dieselben Details darunter und dieselbe
Partiegrafik wie in *Live* (siehe [Die Partiegrafik](#die-partiegrafik)), aus den Feldern, mit denen das PGN
geschrieben wurde: Ein Diagramm, dessen Feld das Turnier nicht geschrieben hat, steht ausgegraut im Menü `⋯` der
Grafik und sagt das, mit einem Knopf zu den PGN-Optionen der Einrichtung.

**Filter**: nach Ergebnis (Siege, Remis, Niederlagen, Zeitverluste, Abstürze und illegale Züge, Abschätzungen, falsche
PVs, und die Partien einer als unausgeglichen markierten Eröffnung, wenn die Einrichtung nach ihnen sucht); nach dem,
was die Bewertungen sagen (die Engines sind sich 3 Züge in Folge um je N Bauern uneinig, die Bewertung einer Engine
springt von einem ihrer Züge zum nächsten um N Bauern, der Verlierer glaubte, N Bauern besser zu stehen; die Partie
öffnet sich an dieser Stelle); und nach Eröffnung (ein ECO-Code oder sein Anfang, ein Bereich wie `B20-B99`, oder
Wörter des Namens).

**Export** einer, aller oder der gefilterten Partien: *Alle exportieren…* schlägt `<name>.pgn` neben dem Ordner des
Turniers vor; die eigenen PGN-Dateien des Turniers werden als Ziel abgelehnt. *Für eine Rangliste exportieren…*
schreibt die Partien so, wie Ranglisten-Tester (z. B. CCRL) sie einsenden:
`[Tester YYYY-MM-DD] Event (hash NMB) (book X) (egtb N-man).pgn`, auf Wunsch auch als Zip; die Spieler so benannt, wie
die Listen sie schreiben, `<engine> 64-bit 4CPU` (für jeden Teilnehmer änderbar), die Runden neu nummeriert, die Tags
`Event` und `Site` gesetzt, die annullierten Partien und die Duplikate weggelassen, und die durch einen Absturz oder
Hänger verlorenen ebenso, sofern nicht abgehakt; der `PlyCount` einer durch einen illegalen Zug verlorenen Partie
zählt nur die geschriebenen Züge. Der Tester und der Ort werden gespeichert.

*Engine-Log* öffnet das Log einer Partie, die eines hat (siehe [Dateien](#dateien)). Ein Rechtsklick auf eine Partie
spielt sie neu, annulliert sie oder setzt ihr Ergebnis (siehe [Ein laufendes Turnier ändern](#ein-laufendes-turnier-ändern)).

### Der Tab Eröffnungen
<!-- en: the-openings-tab c51dd29a -->

Ergebnisse nach Startstellung: ihre Partiepaare, die Punktzahl von Weiß, die Remis, und wie viele Paare Weiß zweimal
gewonnen hat, Schwarz zweimal (die Eröffnung bevorzugt eine Farbe) oder eine Engine zweimal (sie unterscheidet die Engines),
mit der durchschnittlichen Länge. Sortierbar nach jeder Spalte, gefiltert auf die unausgeglichenen, die remisierten
oder die entschiedenen, oder auf den Filter *Während der Partien als unausgeglichen markiert* (siehe
[Eröffnungen](#eröffnungen) in der Einrichtung: mit `!` markiert, ihre Zahl neben der Gesamtzahl, mit den ersetzten
Eröffnungen). *Als EPD exportieren…* schreibt die gezeigten Stellungen, um sie aufzubewahren oder ein Buch zu
bereinigen, wobei *Ohne die unausgeglichenen* (standardmäßig an, gezeigt, sobald eine Eröffnung markiert ist) die
markierten weglässt. Ein Klick zeigt die Stellung und ihre Partien. In einem Match, dessen *Farben* festgelegt sind, hat
jede Partie ihre eigene Eröffnung: gezählt werden die Partien, und die Spalten und Filter zu den Paaren werden nicht
angezeigt.

### Bereiche und Layouts
<!-- en: panels-and-layouts 9ed9b915 -->

Jeder Tab ist ein Bereich. Ziehen Sie einen an seinem Tab, um ihn an einer Seite eines anderen Bereichs oder als Tab
daneben anzudocken, oder lassen Sie ihn woanders los, damit er frei schwebt (auch auf einen zweiten Bildschirm unter
Windows und Linux/X11, nicht unter Wayland und nicht mit Software-Rendering). Die verfolgte Partie in *Live* zerfällt in
die Bereiche *Brett*, *Spieler*, *Suchen*, *Züge* und *Diagramm*; die Teile, deren Bereich nicht geöffnet ist, bleiben
neben dem Mosaik in *Live*, und abgetrennte Bretter docken wie die anderen Bereiche an. Schließen Sie einen Bereich mit
dem x auf seinem Tab; holen Sie ihn über *Layout* > *Bereiche* oder mit *… anzeigen* in der Befehlspalette zurück, dann
erscheint er angedockt.

*Layout* bietet außerdem fertige Layouts an (*Reiter*, wie standardmäßig; *Eine Partie verfolgen*: das Brett links, die
Spieler, Suchen und das Diagramm rechts, die Tabelle darunter; *Großes Turnier*: das Mosaik neben der Tabelle;
*Übertragung*: ein großes Brett mit den Spielern, Suchen und der Tabelle), *Layout speichern unter…* (Ihre eigenen, nach
Namen, in `layouts.json` im Profil gespeichert), *Löschen* und *Standard-Layout*. Ein aus dem Arbeitsbereich
herausgenommener Bereich bleibt auf den anderen Seiten auf dem Bildschirm; die Anordnung bleibt zwischen den Sitzungen
erhalten.

### Prozessornutzung
<!-- en: processor-use e5234cbe -->

Während Partien gespielt werden, wird die Prozessorzeit der Prozesse jeder Engine (einschließlich der Engine hinter
einem WinBoard-Adapter) bei jedem `go` und jedem Zug gemessen. Die Übersicht zeigt für jede Engine die Kerne, die sie
beschäftigt, während sie denkt, und den Anteil eines Kerns, den sie nutzt, während ihr Gegner denkt, und warnt, wenn
eine Engine deutlich mehr Kerne nutzt als ihre `Threads` oder auf der Zeit ihres Gegners denkt (Pondern, das nicht
verlangt wurde, ein Hintergrund-Thread): was eine Partie unfair gegenüber dem Gegner und den anderen laufenden Partien
macht. Sie braucht von beidem je 20 s, um das zu beurteilen, und zählt jede gespielte Partie, im Fenster oder headless
(`--run`): Was die Engines jeder Partie verbraucht haben, wird in `processor.tsv` im Turnierordner geschrieben, so dass
ein Fortsetzen es behält. Sie warnt nur; sie entscheidet nie eine Partie.

### Pausieren, anhalten und fortsetzen
<!-- en: pause-stop-and-resume 83170038 -->

**Pause** startet kein neues Partiepaar. Laufende Partien werden zu Ende gespielt, ebenso die zweite Partie eines
Paars, dessen erste Partie begonnen hat, so dass eine Pause nie ein Ergebnis wegwirft. **Fortsetzen** macht weiter.
**Stopp** spielt entweder zuerst die laufenden Partien zu Ende oder hält sofort an (die unterbrochenen Partien werden
nicht gezählt und neu gespielt). Während die laufenden Partien zu Ende gehen, beginnt keine weitere, auch nicht die
zweite Partie eines Paars (sie wird gespielt, wenn das Turnier fortgesetzt wird), und **Fortsetzen** nimmt den Stopp
zurück.

Ein Turnier, das von einer Engine angehalten wurde, sagt in seinem Kopf und auf der Seite Turniere unter *Zu erledigen*,
welche es war: *Unterbrochen: Alpha konnte nicht starten: …* (nach ihrem letzten Versuch) oder *Alpha ist abgestürzt
oder antwortet nicht mehr (Partie 12)* (ohne *Eine abgestürzte Engine neu starten*), mit *Engine öffnen* und
*Protokoll öffnen*.

**Jedes Turnier wird genau dort fortgesetzt, wo es aufgehört hat**, nach einem Stopp, einem geschlossenen Fenster, einem
Absturz oder einem Stromausfall: Keine Partie geht verloren und keine wird doppelt gespielt, und ein halb gespieltes
Partiepaar wird mit derselben Eröffnung und denselben Farben vervollständigt. *Fortsetzen* auf der Seite Turniere setzt
es fort, mit der Statistik der schon gespielten Partien: Ergebnisse, und Tiefe, Zeit pro Zug und NPS der Engines, aus
den Zugkommentaren zurückgelesen (NPS nur, wenn das PGN sie aufzeichnet, *nps* in *PGN und Sonstiges*). Endete das
Programm, während ein Turnier lief (ein Absturz, ein Stromausfall, ein Neustart, oder Beenden, während es lief), setzt
der nächste Start es von selbst fort, und die Warteschlange geht danach weiter: *Beim Start das Turnier fortsetzen, das
lief*, in den **Einstellungen**, standardmäßig an. Ein pausiertes oder angehaltenes Turnier wartet auf Sie, und
`--autostart` startet stattdessen die gespeicherte Einrichtung. Ein Teilnehmer, dessen Programm seit seinem Beitritt neu
gebaut wurde oder verschwunden ist, wird im Kopf des fortgesetzten Turniers genannt, mit *Weiter* und *Pause*: Seine
nächsten Partien spielt das Programm, wie es jetzt ist, mit den Optionen, die das Turnier ihm gegeben hat.

### Mehrere Turniere gleichzeitig
<!-- en: several-tournaments-at-once f99b6220 -->

Mehrere Turniere können nebeneinander spielen: ein Gauntlet neben einem SPRT, zwei Gauntlets gleichzeitig. *Start* auf
der Seite *Neues Turnier* startet ein weiteres, während andere spielen; *Fortsetzen* setzt eines neben ihnen fort.
Jedes Turnier spielt in einem eigenen Prozess (`rookstudio --run <folder>`, vom Fenster gesteuert), so dass ein
Absturz nur dieses Turnier zu Fall bringt, und das Fenster, seine Engine-Prüfungen, Schnelltests und Testsuiten
warten nicht mehr darauf, dass ein Turnier endet.

Der Arbeitsbereich hat **einen Tab pro geöffnetem Turnier**, über seinem Kopf: ein Punkt, während es spielt (ein
Pausezeichen, während es pausiert), sein Status unter dem Mauszeiger, ein Kreuz, um eines zu schließen, das nicht
spielt. Die Bereiche zeigen den gewählten Tab; die Befehlspalette listet die anderen auf (*… anzeigen*, *Pause*,
*Fortsetzen*). Ein aus der Liste geöffnetes beendetes Turnier übernimmt den Tab eines Turniers, das nur angesehen
wurde. Die Seite Turniere hat eine Karte für jedes spielende Turnier, mit seinem Fortschritt, seinem Führenden, *Öffnen*
und *Pause*, und darunter sein **Gewicht**, die Kerne, die seine Partien von den ihm zustehenden belegen, und worauf
seine nächste Partie wartet; der Balken *Kerne* oben zeigt den Anteil jedes Turniers (und den der Seite Brett) und wie
viele Kerne sich die Turniere teilen. Das *Protokoll* zeigt die Zeilen eines Turniers, des Fensters oder alle (jede
Zeile eines Turniers trägt seinen Namen); die Zeilen eines Turniers werden außerdem in `rookstudio.log` in seinem
Ordner aufbewahrt.

**Die Maschine teilen**: Die spielenden Turniere teilen sich ein Budget an Kernen, eingestellt in den
**Einstellungen** (*Kerne für die Turniere*: standardmäßig die physischen Kerne weniger einen). Jedes bekommt zuerst
so viel wie eine Partie, solange das Budget es zulässt, das mit dem höchsten Gewicht zuerst; der Rest wird nach
Gewicht verteilt (ein Turnier mit Gewicht 2 bekommt doppelt so viele Kerne wie eines mit Gewicht 1), keines über seine
eigene Parallelität hinaus, und was eines nicht nehmen kann, geht an die anderen. Eine Partie zählt so viel wie die
`Threads` der größeren ihrer beiden Engines: Eine denkt, während die andere wartet. Ein pausiertes Turnier behält nur,
was seine laufenden Partien und die zweiten Partien ihrer Paare brauchen. Ein kleinerer Anteil unterbricht nie eine
Partie: Das Turnier spielt ab seiner nächsten Partie weniger Partien gleichzeitig. Ein Turnier allein spielt so viele Partien, wie seine
Parallelität sagt.

**Speicher**: Eine Partie beginnt nur, wenn der `Hash` ihrer beiden Engines und das, was jeder Engine-Prozess sonst
noch belegt (64 MB und 8 MB pro Thread), in das passen, was die spielenden Partien vom Speicherbudget übrig lassen
(*Speicher für die Engines* in den **Einstellungen**, standardmäßig 75 % des eingebauten Speichers), das sich die
Turniere teilen. Die Zusammenfassung der Einrichtung sagt, wie viele Partien das Budget gleichzeitig zulässt, und die
Karte *Zustand* der Seite Turniere, wenn Partien auf Speicher warten.

**Kerne außerhalb von Turnieren**: dieselbe Wahl wie die *Kerne* eines Turniers, in den **Einstellungen**, für die
Engines, die außerhalb eines Turniers starten: die der Seiten Brett, Training und Spielen (Analyse, Partien, Training),
der Lichess-Bot, die Engine-Konsole und die Suiten. Jede Engine übernimmt sie beim Start; eine bereits laufende Engine
behält ihre Kerne.

**GPUs**: Eine Engine, die auf ihrer Karte mit *Nutzt eine GPU* markiert ist (eine Netzwerk-Engine wie Lc0), zählt
gegen die *GPUs* der **Einstellungen**: Es spielen nie mehr solche Engines gleichzeitig, als es GPUs gibt, in einem
Turnier und über Turniere hinweg, während die anderen Partien daneben spielen. Die Zusammenfassung der Einrichtung
sagt, wie viele Partien mit einer GPU-Engine das zulässt, und warnt, wenn keine GPU gezählt ist oder wenn eine Partie
zwischen zwei GPU-Engines mehr GPUs braucht, als die Maschine hat (sie spielt dann allein).

**Weiterlaufen lassen**: Wird das Fenster geschlossen, während Turniere spielen, fragt es, was zu tun ist. *Weiterlaufen
lassen und beenden* (der Standard) lässt jedes in seinem Prozess weiterspielen; das Fenster zeigt sie bei seinem
nächsten Start wieder, so wie sie gerade stehen. *Stoppen und beenden* hält sie an; jedes wird später genau dort
fortgesetzt, wo es aufgehört hat. Der Schnelltest endet in beiden Fällen. Ein Turnier, dessen Prozess beim nächsten
Start nicht mehr da ist (ein Neustart, ein Absturz), wird wie jedes unterbrochene Turnier fortgesetzt. Die Übertragung
des Tabs *Übertragung* läuft im Fenster, für das gezeigte Turnier: Für eine Übertragung, die ohne das Fenster
weiterläuft, starten Sie das Turnier in einem Terminal mit den Übertragungsoptionen (siehe
[Headless-Modus](#headless-modus)).

### Wenn eine Engine nicht starten kann
<!-- en: an-engine-that-cannot-start 26c20dee -->

Eine unbeaufsichtigte Nacht bleibt nicht an einer Engine hängen. Eine Engine, die nicht startet (ein verschobenes oder
neu gebautes Programm, eine fehlende Netzdatei, ein verschwundenes Laufwerk), wird noch dreimal im Abstand von 10 s
versucht; dann werden ihre Partien zurückgestellt, und die anderen Partien gehen weiter. Sie wird alle 5 Minuten erneut
versucht, eine Partie nach der anderen, und ihre Partien kommen zurück, sobald sie startet. Der Kopf des Turniers und
die Seite Turniere (unter *Zu erledigen*) nennen die Engine und den Fehler und bieten an:

- **Erneut versuchen**: sofort statt beim nächsten Versuch (etwa nachdem Sie das Programm repariert haben).
- **Zurückziehen…** und **Ersetzen…** (Rundenturniere, Gauntlets und Mannschaftskämpfe): der Änderungsbereich des
  Tabs Spielplan, auf diese Engine eingestellt, mit der Auswirkung, die gezeigt wird, bevor sich etwas ändert.
- **Engine-Log**: `logs/start-<engine>.log` im Turnierordner, was beim letzten Versuch an die Engines gesendet wurde
  und was sie geantwortet haben, ihre Fehlerausgabe eingeschlossen (oft der Grund: eine Bibliothek oder eine Netzdatei,
  die nicht gefunden wird).

Das Protokoll und die Desktop-Benachrichtigung sagen, wenn eine Engine zurückgestellt wird. Das Turnier hält nur an,
wenn ohne die zurückgestellten Engines nichts mehr zu spielen ist, nach einem letzten Versuch mit jeder; sein Status
und die Benachrichtigung am Ende sagen das (*Angehalten: ohne …, die nicht startet, ist keine Partie mehr zu spielen*),
und die Warteschlange geht mit dem nächsten Turnier weiter. *Fortsetzen* versucht jede Engine von Neuem. Eine Pause
hält die Versuche an. *Das Turnier anhalten, wenn eine Engine nicht startet*, unter *PGN und Sonstiges* der
Einrichtung, hält es stattdessen sofort an, sobald die Versuche aufgebraucht sind.

### Ein laufendes Turnier ändern
<!-- en: changing-a-running-tournament aebe63e2 -->

Der Bereich **Turnier ändern** des Tabs *Spielplan* arbeitet, ohne etwas anzuhalten: Laufende Partien gehen weiter, und
keine gespielte Partie geht verloren. Jede Änderung zeigt ihre Auswirkung, bevor sie angewendet wird.

- **Engine hinzufügen**: Sie spielt die bereits begonnenen Zyklen nach (*Die bereits begonnenen Zyklen nachholen*)
  oder steigt ab dem nächsten Zyklus ein.
- **Engine zurückziehen**: Die verbleibenden Partien der Engine fallen weg; ihre bisher gespielten Partien zählen oder
  nicht.
- **Engine ersetzen**: Die Partien der Engine zählen nicht mehr und werden von der neuen Engine neu gespielt.
- **Anzahl der Zyklen**: mehr oder weniger.
- **Partien neu spielen**: jede Partie einer Engine, oder die Zeitverluste und Abstürze.
- Rechtsklick auf eine Partie (hier oder im Tab *Partien*): sie neu spielen, sie annullieren (ohne Neuspielen) oder
  ihr Ergebnis setzen.

Eine hinzugefügte oder eingewechselte Engine spielt mit den Einstellungen des Turniers (seiner Bedenkzeit, Hash und
Threads, unter der Engine angezeigt) oder mit *Eigene Einstellungen*: Hash, Threads, Anteil an der Zeit (oder Knoten,
Tiefe), wie die eigenen Einstellungen eines Teilnehmers auf der Seite *Neues Turnier*. Ein Turnier, das vor 0.6.6
erstellt wurde, hat seine Einstellungen nicht gespeichert: Die seiner ersten Engine treten an ihre Stelle, und das
können deren eigene gewesen sein.

In einem Mannschaftskampf tritt eine hinzugefügte Engine der gewählten Mannschaft bei und spielt gegen jede Engine der
anderen Mannschaft; bei Brett gegen Brett lässt sich keine Engine hinzufügen (ihr Brett hätte keinen Gegner): Ersetzen
Sie stattdessen eine. Ein Ersatz übernimmt die Mannschaft und das Brett der Engine, die er ersetzt; weitere Zyklen
paaren die Engines, die noch spielen (bei Brett gegen Brett auf den Brettern des ersten Zyklus). Die Partien, die eine
zurückgezogene oder ersetzte Engine gespielt hat, zählen weiter für ihre Mannschaft, es sei denn, sie werden annulliert.

**Ergebnis setzen** entscheidet eine Partie, die das Programm nicht richtig entscheiden konnte: ein Hänger, den es nicht
erkannt hat, ein gewonnenes Endspiel, in dem die Engines hin und her ziehen, eine Partie, die aus einem falschen Grund
endete. Wählen Sie 1-0, ½-½ oder 0-1 und geben Sie einen Grund an; die Punkte, die sich dadurch verschieben, werden
gezeigt, bevor *Ergebnis setzen* es anwendet. Die Tabelle, die Kreuztabelle, die Wertungen und die Checkliste vor dem
Einsenden zählen das neue Ergebnis (als Abschätzung: Ein auf Remis gesetzter Zeitverlust zählt nicht mehr als
Zeitverlust); der Tab *Partien* markiert es mit einem `*`, dessen Tooltip den Grund angibt und wie die Partie gespielt
endete, und *Zurück zum gespielten Ergebnis* nimmt es zurück. Eine laufende Partie wird auf dieselbe Weise beendet:
Rechtsklick auf ihr Brett im Tab *Live*, *Mit einem Ergebnis beenden* (für die verfolgte Partie auch in der
Befehlspalette). Die Engine am Zug wird gestoppt, fastchess beendet die Partie sofort, und sie zählt mit dem gewählten
Ergebnis; die Engine startet für ihre nächste Partie neu. Das setzt *Eine abgestürzte Engine neu starten* voraus
(Einrichtung, *PGN und Sonstiges*, standardmäßig an).

Annullierte Partien und von Hand gesetzte Ergebnisse bleiben in den PGN-Dateien und im Journal so, wie sie gespielt
wurden: An die PGN-Dateien wird immer nur angehängt. Alles, was die Partien liest, berücksichtigt das: Annullierte Partien werden
weggelassen, und ein von Hand gesetztes Ergebnis steht in jedem Export (*Partie exportieren…*, *Alle exportieren…*,
*Für eine Rangliste exportieren…*, der Export des direkten Vergleichs auf der Seite *Elo-Listen*, die Datei von *Jede
Partie zusätzlich anhängen an*) mit `[Termination "adjudicated by the operator"]` und dem Grund in einem Kommentar vor
dem Ergebnis. **Letzte Änderung rückgängig machen** wird angeboten, bis die nächste Partie beginnt: Unter der Änderung
wurde noch nichts gespielt, sie lässt sich also exakt zurücknehmen (Partien, die schon liefen, als sie vorgenommen
wurde, bleiben erhalten). Ein von Hand gesetztes Ergebnis lässt sich rückgängig machen, solange es die letzte Änderung
ist, ob seither Partien gespielt wurden oder nicht (in einem K.-o.-Turnier, dessen nächste Runden aus den Ergebnissen
folgen, bis die nächste Partie beginnt); der Tab *Partien* bietet *Rückgängig* auch neben der Partie an.

### Warteschlange und Neustart
<!-- en: queue-and-relaunch 06904b6c -->

Die **Warteschlange** auf der Seite Turniere enthält Turniere, die nacheinander gespielt werden: Wenn eines von selbst
endet, startet das nächste (nicht nach einem Stopp oder einem Fehler, und nicht, solange *Alles pausieren* die
Warteschlange anhält). Mit *Starten, wenn Kerne frei sind* startet das nächste neben den spielenden, sobald das Budget
an Kernen größer ist, als sie nehmen können, jedes mit seiner Parallelität. Die Turniere lassen sich umordnen oder
entfernen, und das erste lässt sich sofort starten, wenn nichts läuft. Die Seite Turniere sagt, wann das laufende Turnier
endet (*Endet gegen HH:MM (in …)*) und wann die ganze Warteschlange endet, jedes Turnier der Warteschlange mit seiner
Dauer und, solange die Dauern davor bekannt sind, wann es startet; die Turniere, deren Dauer sich nicht vorhersagen lässt
(ein SPRT ohne Höchstzahl, Knoten oder Tiefe pro Zug), werden gesondert gezählt.

**Neu starten mit…** bei einem beendeten Match (in seinem Kopf oder unter *Zuletzt beendet* auf der Seite Turniere) spielt
es erneut mit einer anderen Engine A, typischerweise der nächsten Version, gegen dieselbe Engine B, mit den übrigen
Einstellungen des Matches (denen der Seite *Neues Turnier* bei einem Match, das eine ältere Version gestartet hat, die
sie nicht aufbewahrte).

**Klonen** (im Kopf eines Turniers, unter *Zuletzt beendet* und in *Alle Turniere* auf der Seite Turniere) öffnet die
Seite *Neues Turnier*, gefüllt mit der Einrichtung dieses Turniers, gleich welches Format: die Teilnehmer mit ihren
eigenen Einstellungen, die Bedenkzeit, die Eröffnungen, die Abschätzung und der Rest, jeder Wert so, wie er gespielt
wurde. Seine Profile sind genannt, und ein seitdem geändertes Profil ist als für dieses Turnier geändert markiert.
Ändern Sie, was anders sein soll (eine andere Bedenkzeit, die nächste Version einer Engine, ein anderes Buch), dann
**Start** oder *Zur Warteschlange hinzufügen*. Ein Turnier, das noch spielt, lässt sich ebenfalls klonen; eines, das
eine ältere Version gestartet hat, die seine Einrichtung nicht aufbewahrte, nicht.

### Die Endspiele mit den Tablebases prüfen
<!-- en: checking-the-endgames-against-the-tables fb5b1e89 -->

Das Menü eines beendeten Turniers, ein Rechtsklick auf seine Kopfzeile oder auf seine Zeile auf der Seite Turniere
(oder **Strg+K**), hat *Endspiele mit den Tablebases prüfen*: die Partien, die sieben Steine oder weniger erreicht
haben, jedes Ergebnis dem gegenübergestellt, was die Tablebases sagen. Die Antwort kommt in einer Karte unter der
Kopfzeile des Turniers, „12 Partien haben sieben Steine oder weniger erreicht: 3 entglittene Gewinne (Alpha: 2, Bravo:
1), 1 gehaltene verlorene Stellung, 2 Remis durch Abschätzung in gewonnener Stellung“, mit einer Zeile für jeden
Befund, wobei *Öffnen* seine Partie im Tab *Partien* bei dem Zug zeigt, um den es geht:

- **ein entglittener Gewinn**: ein Zug einer Engine, nach dem die Tablebases ihr den Gewinn nicht mehr geben (ein Remis
  oder den Gewinn der anderen Seite); **ein entglittenes Remis**: ein Zug einer Engine, nach dem sie der anderen Seite
  den Gewinn geben;
- **eine gehaltene verlorene Stellung**: eine nach den Regeln remis gewordene Partie (dreifache Wiederholung,
  50-Züge-Regel), während die Tablebases an ihrem Ende noch einer Seite den Gewinn geben;
- **ein Remis durch Abschätzung in gewonnener Stellung**, durch die Remisregel des Turniers oder seine Höchstzahl von
  Zügen, und **ein Gewinn durch Abschätzung gegen die Tablebases**, durch seine Aufgaberegel. Die eigene Abschätzung
  der Tablebases stimmt mit ihnen überein; eine durch Zeitüberschreitung, einen illegalen Zug oder einen Absturz
  verlorene Partie wird nur nach ihren Zügen beurteilt.

Ein paar Stellungen pro Partie werden abgefragt: die erste, die die Tablebases beurteilen können, und die letzte, und
wenn ihre Urteile abweichen, eine Bisektion zwischen ihnen bis zu dem Zug, der es geändert hat (etwa zehn Stellungen für
ein langes Endspiel). Zuerst Ihre Tablebases auf der Festplatte (siehe [Tablebases für die
Endspiele](#tablebases-für-die-endspiele)), dann die Antworten, die Lichess früher gegeben hat, in Ihrem Profil
gespeichert, dann die 7-Steine-Tablebases von Lichess für den Rest, sobald erlaubt: für diese Prüfung, immer oder nicht
jetzt (die FEN jeder Stellung geht an tablebase.lichess.ovh, ohne Konto), eine Anfrage nach der anderen, jede Antwort
für immer gespeichert. Ohne sie werden die Partien, die die Tablebases Ihrer Festplatte nicht beurteilen können, als
nicht beurteilt gezählt. Nichts an der Seite des Turniers ändert sich vor dem Klick.

## Elo-Listen
<!-- en: ratings 3e4be48f -->

Die Seite **Elo-Listen** berechnet Maximum-Likelihood-Wertungen (das logistische Modell, Remis als halber Punkt, wie
Ordo es standardmäßig macht) über alle Partien aller Turniere im Profil und der importierten PGN-Dateien. Engines
werden an ihrem Namen erkannt. Die gezählten Partien lassen sich oben auf der Seite eingrenzen, für jeden Tab:

- eine Bedenkzeit, eine Gruppe der Engine-Bibliothek (die Partien zwischen ihren Engines), die letzten 30 oder 365
  Tage;
- *Importierte Partien*: die Partien der unter *PGN-Dateien…* aufgeführten PGN-Dateien (der Download einer Rangliste,
  die Partien eines anderen Programms), aus ihren Kopfzeilen gelesen; ihre Engines werden an den Namen erkannt, die das
  PGN ihnen gibt, und ein Name, der von Groß-/Kleinschreibung und Leerzeichen abgesehen der einer Engine der Bibliothek
  ist („stockfish 17“ für „Stockfish 17“), ist diese Engine: Seine Partien zählen als die der Engine, und ihre
  Referenz-Elo kann sie verankern. Nichts Ungenaueres wird von selbst angewendet: „Stockfish 17 64-bit“ bleibt eine
  eigene Engine, bis Sie unter *PGN-Spieler…* (neben der Zahl der Engines der Bibliothek, oder unter *PGN-Dateien…*)
  angeben, welche Engine es ist. Dieses Fenster listet die Spieler auf, die dem Namen nach keine Engine der Bibliothek
  sind, mit einer Suche: für jeden *Eine eigene Engine* (der Standard) oder eine Engine der Bibliothek. Ein Name, den
  zwei Engines der Bibliothek von Groß-/Kleinschreibung abgesehen teilen, wird in der Warnfarbe gezeigt, damit Sie
  wählen; eine wahrscheinliche Engine (ihr Name ist der Anfang des Spielernamens) wird als *Vielleicht …?*
  vorgeschlagen, nie angewendet. Das Fenster öffnet sich von selbst, nachdem eine PGN-Datei hinzugefügt wurde, wenn es
  etwas zu entscheiden gibt. Die Wahl, eine eigene Engine eingeschlossen, wird bei der Engine gespeichert (sie folgt
  einer Umbenennung) und gilt für jede PGN-Datei und für die für die Referenz-Elo importierten Ranglisten; die Partien
  werden damit neu gelesen, wenn das Fenster geschlossen wird. Die Rangliste sagt, wie viele Engines der Bibliothek die
  PGN-Dateien enthalten, ihr Tooltip, welche;
- *Anker*: der Durchschnitt bei 0, oder eine Engine mit einer festen Wertung (standardmäßig die erste Engine mit einer
  Referenz-Elo).

### Rangliste
<!-- en: rating-list c726b55e -->

Die Liste, mit einer Mindestzahl an Partien. Neben Elo, ± und den Partien zeigt jede Engine ihre Punktzahl, ihre Siege
(+), Remis (=) und Niederlagen (−), ihre Remisquote, *Geg.*: die durchschnittliche Wertung der Gegner, auf die sie
traf, Partie für Partie, *LOS*: die Wahrscheinlichkeit, dass sie stärker ist als die nächste Engine der Liste, aus den
beiden Wertungen und der Kovarianz ihrer Fehler (näherungsweise bei mehr als 1000 Engines, wie ihr Tooltip sagt), und
*Abstand*: ihre Elo über der nächsten Engine. Ein Klick auf den Kopf einer Spalte sortiert nach ihr (# behält den Platz
nach Wertung); ein Rechtsklick blendet Spalten ein oder aus (*Abstand* ist anfangs ausgeblendet). Ein Klick auf eine
Engine öffnet ihre Karte.

*Kopieren* als Text oder BBCode, mit *Mit Kopf*, um den unten beschriebenen Kopf über die Liste zu setzen.
*Exportieren…*: CSV mit jeder Spalte; eine HTML-Seite (hell oder dunkel) und Markdown (eine Tabelle, die GitHub und
Foren anzeigen), beide beginnend mit einem Kopf, der sagt, wie die Liste entstand: die gezählten Turniere und
PGN-Dateien, die Partien mit den Siegen von Weiß und Schwarz, den Remis und der Punktzahl von Weiß, der Anker, die
Filter, die Mindestzahl an Partien, das Datum und die Version; und *Partien für Ordo…*: die gezählten Partien als PGN
aus Kopfzeilen, das Ordo und BayesElo lesen (`ordo -p ratings.pgn -o ratings.txt`).

### Engine-Karte
<!-- en: engine-card 80442e81 -->

Die Karte einer Engine: ihre Wertung, ihre Ergebnisse insgesamt und nach Bedenkzeit, ihre Zeitverluste, Abstürze und
illegalen Züge (jede Partie öffnet sich in ihrem Turnier), ihre Turniere (jedes lässt sich öffnen), ihre
durchschnittliche Tiefe, Zeit pro Zug und NPS aus den Zugkommentaren, und ihre Wertung nach jedem Turnier. Die Seite
*Engines* führt mit *Ergebnisse…* zu ihr.

### Direkter Vergleich
<!-- en: head-to-head 1021ba2f -->

Zwei Engines gegeneinander: die Punktzahl, Elo und LOS, die Pentanomial-Zählungen der Paare, von denen sie beide
Partien gespielt haben, nach Bedenkzeit und nach Turnier, ihre Partien (jede öffnet sich in ihrem Turnier) und
*Partien exportieren…*.

### Fortschritt
<!-- en: progress e2ea28fc -->

Die Wertung der angehakten Engines nach jedem Turnier, das sie gespielt haben, auf einer Zeitachse: die Versionen einer
Engine nebeneinander.

## Übertragung
<!-- en: broadcast c2f489e7 -->

Der Tab *Übertragung* eines laufenden Turniers veröffentlicht es, während es spielt; der Schnappschuss wird zweimal pro
Sekunde aktualisiert. *Gezeigte Partie* wählt die Partie, die an TLCS und die Webseite gesendet wird: automatisch, oder
die im Tab *Live* gewählte.

### Live-Dateien
<!-- en: live-files 09341896 -->

Atomar in einen Ordner Ihrer Wahl geschrieben, um sie irgendwo zu veröffentlichen (FTP, rsync, eine Website): `live.pgn`
(die laufenden Partien), `standings.html` (Tabelle und Kreuztabelle), `tournament.json` (alles, für Skripte).

### TLCS-Server
<!-- en: tlcs-server 712f28cb -->

UDP-Port, standardmäßig 16001: das Protokoll von Tom's Live Chess Server, so dass TLCV und andere TLCS-Viewer das
Turnier verfolgen können (Brett, Uhren, PV, Kreuztabelle und die gespielten Partien). Es wird gegen node-tlcv geprüft.
*Ein Port pro Partie* legt jede gleichzeitige Partie auf einen eigenen Port: Partie #1 des Tabs *Live* auf den
UDP-Port, #2 auf den nächsten und so weiter. Jeder Port öffnet sich, wenn seine Partie beginnt, mit eigenen Grenzen für
Clients und Anmeldungen, und erhält die Kreuztabelle nach jeder Partie; *Gezeigte Partie* gilt dann nicht.

### Webseite
<!-- en: web-page bc743ffc -->

TCP-Port: eine Seite, die RookStudio selbst ausliefert, für jeden Browser im Netzwerk, nur lesbar und jede Sekunde
aktualisiert. Die verfolgte Partie (die erste laufende oder die angeklickte) steht in der Mitte: das Brett mit dem
letzten Zug, einem König im Schach, den Koordinaten und den Pfeilen; die Uhr jedes Spielers in großer Schrift; die
Bewertung jeder Engine in großer Schrift, mit der Angabe, wer gerade denkt, ihre Suche als Kacheln (Tiefe/selektive
Tiefe, Knoten, Geschwindigkeit, Zeit, Tablebase-Treffer, Hash) und ihre Hauptvariante; und die Züge, die Buchzüge
kursiv. Gehen Sie mit den Pfeilen unter dem Brett oder den Tasten ← → durch die Züge (▶ hinter dem letzten Zug kehrt zur
Partie zurück, wie sie gespielt wird), drehen Sie das Brett mit ⇅ oder F, und kopieren Sie das PGN der Partie oder die
FEN der Stellung.

Neben der Partie zeigen Tabs die Tabelle und die Kreuztabelle, die Diagramme der verfolgten Partie, die Suche jeder
Engine im Schnitt pro Zug mit ihren Auffälligkeiten, die nächsten Partien des Spielplans (ein Schweizer System oder ein
K.-o.-Turnier paart seine späteren Runden im Lauf des Turniers), die Statistik und die Auffälligkeiten der gespielten
Partien, und die Veranstaltung. Jede laufende Partie wird darunter gezeigt, mit einer kleinen Bewertungsleiste neben
jedem Spieler. *Moves* schaltet die Züge zwischen Buchstaben (Nf3) und Figurinen (♘f3) um, und das Design folgt dem
System oder ist auf hell oder dunkel eingestellt; der Browser merkt sich diese Wahl. Die Seite lädt nichts von
anderswo und funktioniert auf Telefonen. *Download the games (PGN)* liefert die PGN-Datei des Turniers, bis zur letzten
aufgezeichneten Partie. `state.json`, das die Seite liest, enthält alles für Skripte. Die Logos der Engines (siehe
[Darstellung](#darstellung)) erscheinen neben ihren Namen, als kleine PNG-Bilder, die das Programm daraus erzeugt und
selbst ausliefert; die Seite erfährt nur die der Engines des Turniers.

### lichess
<!-- en: lichess 920e12d1 -->

Eine lichess-Übertragung, mit dem Brett, der Bewertungsleiste und dem Chat von lichess, für alle im Internet. Sie
braucht ein persönliches API-Token mit dem Scope `study:write` (*Token auf lichess erstellen…*), das nur in
`settings.json` im Profil gespeichert wird, sobald Sie sein Feld verlassen. Ist keine Runde angegeben, wird eine nach
dem Turnier benannte Übertragung angelegt, nicht gelistet, es sei denn, *Unter den lichess-Übertragungen aufgeführt* ist
angehakt; ihr Link wird gezeigt, sobald sie auf Sendung ist. Andernfalls gehen die Partien an die Runde, deren URL oder
ID angegeben ist (eine Übertragung, die per Push gespeist wird, nicht über eine Quell-URL). Die laufenden Partien werden
alle 8 Sekunden mit ihren Uhren gesendet, und jede beendete Partie einmal; eine Runde fasst 64 Partien, danach wird die
nächste Runde derselben Übertragung angelegt. Nur die Partien, die nach dem Einschalten beendet wurden, werden gesendet;
`lichess.json` im Turnierordner merkt sich, wohin sie gingen, so dass ein fortgesetztes Turnier dieselbe Übertragung
fortführt. lichess behält von dem, was es bekommt, nur die Uhren (es verwirft das `[%eval]` und den Text der
Zugkommentare): Seine Bewertungsleiste ist seine eigene, und die Bewertungen der Engines erscheinen dort nicht.

Die Verbindung verwendet Mbed TLS, in das Programm eingebaut, und vertraut nur den Stammzertifikaten, die lichess.org
signieren (Google Trust Services), und denen von Let's Encrypt (dazu denen von GitHub, für die Engines, und denen von
Amazon, die die von Hugging Face signieren, für die Modelle von Maia-3 und das des Assistenten). Sie geht über den
HTTP-Proxy, den `HTTPS_PROXY` (oder `ALL_PROXY`) nennt, etwa `http://proxy.example:3128` oder
`http://user:password@proxy.example:3128`, außer für die Hosts von `NO_PROXY`; auch unter Windows kommt der Proxy aus
diesen Variablen, nicht aus den Systemeinstellungen. SOCKS-Proxys werden nicht unterstützt.

### Ihre eigene Lichess-Übertragung
<!-- en: your-own-lichess-broadcast 114edd02 -->

*Auf Lichess übertragen…* in der Kopfzeile eines Turniers, das auf diesem Computer spielt, öffnet einen Bereich: den
Namen der Übertragung (anfangs den des Turniers), nicht gelistet (für alle, die ihren Link haben), es sei denn,
*Öffentlich: auf Lichess gelistet* ist gewählt, und was an Lichess geht: der Name, Format und Bedenkzeit des Turniers
und das PGN jeder Partie. *Übertragung erstellen* bittet Ihr verknüpftes Konto beim ersten Mal um eine weitere
Berechtigung, Studien und Übertragungen zu erstellen (dafür öffnet sich die Seite von Lichess), oder verknüpft das Konto
mit ihr; das in der lichess-Karte oben eingefügte Token dient, wenn kein Konto verknüpft ist. Danach gehen die Partien
wie oben beschrieben an die Übertragung, und ein Banner unter der Kopfzeile sagt, wie viele gesendet wurden und wann die
letzte, mit *Auf lichess.org öffnen* und *Stopp*.

### Ein Mannschaftskampf auf Sendung
<!-- en: a-team-match-on-the-air fd32027f -->

Ein Mannschaftskampf zeigt den Stand der Mannschaften überall: im Kopf der Webseite und über ihrer Tabelle (mit der
Punktzahl % von Mannschaft A, Elo ± und LOS), in `standings.html` (die Mannschaften, dann die Engines jeder Mannschaft
gegen die der anderen), in `tournament.json` und `state.json` (`teams`, `team_elo`, `team_elo_error`, `team_los`) und
in der TLCS-Kreuztabelle, als Zeile unter der Tabelle („Lynx 17½ - 18½ Otter · 48.6 % · Elo -9.7 ± 31.2“). Seine
Partien tragen in den PGN-Dateien die Tags `WhiteTeam` und `BlackTeam`, die die Exporte beibehalten.

### Die Webseite ins Internet stellen
<!-- en: putting-the-web-page-on-the-internet ec2bc274 -->

Die Webseite lässt sich von überall verfolgen, ohne einen Port im Router zu öffnen: Haken Sie *Im Internet
veröffentlichen* unter *Webseite* im Tab *Übertragung* an. Während ein Turnier läuft, öffnet RookStudio einen SSH-Tunnel
(libssh2, in das Programm eingebaut) zu einem Tunneldienst, der der Seite eine öffentliche https-Adresse gibt; nichts
muss installiert werden.

- *localhost.run* (der Standard): kostenlos, ohne Konto. Seine Adressen ändern sich ab und zu, und seine
  Geschwindigkeit ist begrenzt; die Seite und ihr Zustand werden komprimiert gesendet, das fällt also kaum ins Gewicht.
  Sein Host-Schlüssel ist RookStudio bekannt: Eine Verbindung zu irgendetwas anderem wird abgelehnt.
- *Ein anderer SSH-Server*: sein Host, Port und Benutzer, und der Port, den er für die Seite öffnet (so wie
  `ssh -R REMOTE_PORT:localhost:PORT user@host` es verlangen würde; 0 lässt ihn wählen). Nur Server, die den Benutzer
  ohne Schlüssel und ohne Passwort hereinlassen, sind verwendbar (Authentifizierung „none“), und sie müssen
  curve25519-sha256, einen RSA-Host-Schlüssel mit 2048 bis 4096 Bit und AES (GCM oder CTR) anbieten. Dem Schlüssel des
  Servers wird beim ersten Mal vertraut, und er wird im Profil gespeichert (`known_hosts.json`); ändert er sich, hält
  der Tunnel an und sagt das, und *Dem neuen Schlüssel vertrauen* ist für den Fall gedacht, dass der Besitzer des
  Servers bestätigt, dass er sich geändert hat.

Der Tab zeigt den Zustand (verbindet, auf Sendung mit der Zahl der Verbindungen, verbindet neu, oder ein Fehler) und,
sobald bekannt, die öffentliche Adresse mit *Kopieren*, *Öffnen* (um die Seite so zu sehen, wie die Zuschauer sie sehen)
und einem QR-Code für ein Telefon (klicken Sie darauf, um ihn zu vergrößern). Der Tunnel verbindet sich nach einem
Fehlschlag von selbst neu, wartet dabei jedes Mal etwas länger und zeigt die neue Adresse, falls sie sich geändert hat.
Er endet mit der Webseite oder mit dem Turnier.

Andere Tunnel funktionieren auch, getrennt gestartet: Mit dem von Cloudflare zum Beispiel schalten Sie die Webseite ein
(hier Port 8080) und führen `cloudflared tunnel --url http://localhost:8080` aus; es gibt eine Adresse wie
`https://some-words.trycloudflare.com` aus. ngrok, tailscale funnel oder ein Reverse-Proxy wie nginx, auch unter einem
eigenen Pfad (`location /live/ { proxy_pass http://localhost:8080/; }`), funktionieren genauso.

Die Seite ist nur lesbar: Sie beantwortet nur GET-Anfragen nach der Seite, ihrem Zustand und der PGN-Datei, nie nach
einer Datei, die eine Anfrage nennt, und nichts darin ändert das Turnier. Jede Anfrage wird für sich beantwortet,
höchstens 32 gleichzeitig, und muss innerhalb einer Sekunde ankommen und innerhalb von zehn beantwortet sein, so dass
ein langsamer oder stummer Besucher niemanden sonst aufhält; hinter dem Tunnel zählt die Verbindung jedes Zuschauers
als eine davon: 40 werden gleichzeitig weitergeleitet, ebenso viele weitere warten, bis sie dran sind, und die
nächsten werden abgelehnt; ein Zuschauer, der mehr sendet, als die Seite annimmt, wird als Einziger getrennt. Zwei Downloads
der PGN-Datei laufen gleichzeitig, und der nächste wird gebeten, einen Moment später wiederzukommen. Der Zustand wird
nie zwischengespeichert, auch nicht vom Tunnel, so dass die Zuschauer die Partien sehen, während sie laufen; die Seite
wird vom Browser aufbewahrt und bei jedem Laden erneut geprüft. Die im Tab *Übertragung* gezeigten Zuschauer werden
aus den Anfragen gezählt, die die Seiten stellen, so dass die Zahl auch hinter einem Tunnel stimmt.

Die Zuschauer sehen den Namen des Turniers, die Namen der Engines, ihre Wertungen, Suchen und Auffälligkeiten, die
Eröffnungen und die PGN-Datei der gespielten Partien. Die Ordner und die Dateien der Engines bleiben privat. Headless:

```
rookstudio --run FOLDER --tunnel                      # localhost.run, the address printed on the console
rookstudio --run FOLDER --web 8080 --tunnel ssh://user@host[:port][/remote_port]
```

### Wo die Zuschauer sich unterhalten
<!-- en: where-the-viewers-talk e66bf5c5 -->

Die Seite hat keinen eigenen Chat; sie verweist dorthin, wo die Unterhaltung stattfindet. Ein *Chat-Link* unter
*Webseite* (eine Discord-Einladung, ein Twitch-Kanal, ein Forumsthema; nur https, alles andere wird mit einer Meldung
unter dem Feld abgelehnt) setzt einen Knopf *Chat* in den Kopf der Seite, der ihn in einem neuen Tab öffnet. Während
die Partien an lichess gesendet werden, verlinkt die Seite auch die lichess-Runde, die ihren eigenen Chat hat.

Eine *Discord-Server-ID* fügt neben *Event* einen Tab *Discord* hinzu, mit dem Server-Widget von Discord im hellen oder
dunklen Design der Seite: der Name des Servers, die Mitglieder online, seine Sprachkanäle und ein Knopf *Join*, nicht
die Nachrichten. Der Besitzer des Servers schaltet es unter Servereinstellungen, Widget („Server-Widget aktivieren“)
ein, wo auch die zu kopierende Server-ID steht (17 bis 20 Ziffern); mit eingeschaltetem Entwicklermodus liefert ein
Rechtsklick auf das Symbol des Servers ebenfalls *Server-ID kopieren*. Das Widget wird erst von discord.com geladen,
wenn ein Zuschauer den Tab öffnet, und Discord sieht dann den Besuch dieses Zuschauers (seine Adresse, seinen Browser,
seine Discord-Anmeldung, falls er eine hat); ohne ID kontaktiert die Seite niemanden außer RookStudio. Die Chat- und
lichess-Links senden nichts, bis ein Zuschauer sie anklickt, und dann keinen Referrer. Eine headless ausgeführte
Einrichtungsdatei (`--run SETUP.json`) übernimmt beide aus `web_chat_link` und `web_discord_id`.

## Headless-Modus
<!-- en: headless-mode a3cec26b -->

```
rookstudio --run TOURNAMENT_FOLDER     # resume a tournament
rookstudio --run SETUP.json            # create one from a setup or template file, with the profile's engines
```

Es wird kein Fenster geöffnet; auf der Konsole erscheinen die Version, dann der Fortschritt, mit den Versuchen einer
Engine, die nicht startet, und der zurückgestellten (mit ihrem Engine-Log) oder zurückgekehrten Engine, wie im Fenster,
dazu die Tabelle alle 20 Partien und am Ende (bei einem Mannschaftskampf: die Stände der Mannschaften, dann die Engines
jeder Mannschaft gegen die der anderen) und das Ende eines Turniers mit der Schlusszeile der Tabellenkopien (Partien,
Remis, Bedenkzeit, Buch und Veranstaltung). **Strg+C** hält nach den laufenden Partien an, und das Turnier
lässt sich später fortsetzen, von der Befehlszeile oder der GUI aus. Exit-Codes: 0 beendet, 1 Fehler beim Spielen, 2
nichts zu spielen, 3 vor dem Ende angehalten (durch Strg+C, oder weil ohne eine Engine, die nicht startet, nichts mehr
zu spielen ist). Das Speicherbudget und die GPUs der **Einstellungen** des Profils gelten auch hier.

`--detach` spielt es stattdessen im Hintergrund: Der Befehl kehrt sofort zurück, und das Turnier läuft ohne Terminal
weiter; das Fenster zeigt es (es verbindet sich damit), wenn es mit demselben Profil geöffnet wird, und `--attach`
spricht mit ihm:

```
rookstudio --run FOLDER --detach         # in the background, on a local socket
rookstudio --attach FOLDER               # its control channel on the standard input and output
```

Das Fenster steuert jedes Turnier auf dieselbe Weise: `--run FOLDER --control socket` (oder `--control stdio`) spielt
es ohne Ausgabe und tauscht JSON-Zeilen mit dem Fenster aus: die Ereignisse des Turniers (sein Zustand, jede
Journalzeile, die laufenden Partien Zug für Zug, jede aufgezeichnete Partie, sein Log, sein Ende) und die Befehle des
Fensters (Pause, Fortsetzen, Stopp, Änderungen, das Ende einer Partie, sein Anteil an der Maschine mit
`--allowance THREADS:MEMORY_MB:GPUS:ONE`). Die erste Zeile in jeder Richtung ist ein Hallo,
`{"hello": {"protocol": 1, ...}}`; ein Skript über `--attach` erhält das Hallo und die Ereignisse des Turniers und
darf Befehle wie `{"c": "pause"}` senden. Nur ein Fenster (oder Skript) zur Zeit spricht mit einem Turnier;
`--attach` lässt es los, wenn seine Standardeingabe endet oder seine Ausgabe nicht mehr gelesen wird, ein Skript muss
also seine Eingabe offen halten, während es die Antworten liest.

Das Turnier lässt sich gleichzeitig übertragen, wie aus dem Tab *Übertragung*:

```
rookstudio --run FOLDER --tlcs 16001             # a TLCS server on UDP port 16001
rookstudio --run FOLDER --tlcs 16001 --tlcs-lanes  # one port per game: 16001, 16002…
rookstudio --run FOLDER --web 8080               # the web page on http://<this machine>:8080/
rookstudio --run FOLDER --tunnel                # the web page on the internet (serves it too, --web's port or 8080)
rookstudio --run FOLDER --live-files [DIR]       # live.pgn, standings.html, tournament.json ("live" by default)
rookstudio --run FOLDER --lichess new            # a new lichess broadcast; or --lichess ROUND_URL|ROUND_ID
```

`--lichess` nimmt das Token aus der Umgebungsvariable `FCG_LICHESS_TOKEN` oder das des Profils.

Die Optionen lassen sich kombinieren. Eine mit eingeschalteter Übertragung gespeicherte Einrichtungsdatei überträgt auch
ohne diese Optionen auf dieselbe Weise. Für Zuschauer außerhalb des lokalen Netzwerks öffnen Sie die Ports im Router:
TLCV und node-tlcv verbinden sich mit dem TLCS-Port. Für die Webseite erspart ein Tunnel das Öffnen eines Ports (siehe
[Die Webseite ins Internet stellen](#die-webseite-ins-internet-stellen)).

## Maschinen
<!-- en: machines 4d8fbfef -->

Andere Computer, auf denen Turniere laufen: ein Testrechner, ein Server, ein zweiter PC. **Einstellungen** >
*Maschinen* listet sie auf. Eine Maschine wird über SSH erreicht: Auf ihr muss nichts geöffnet werden außer ihrem
SSH-Server, und das Programm speichert nichts Geheimes.

### Eine Maschine hinzufügen
<!-- en: adding-a-machine 61cfa111 -->

*Maschine hinzufügen*, dann auf ihrer Karte:

- *Name*, *Host* (ihr Name im Netzwerk oder ihre Adresse), *Port* (22) und *Benutzer*, das Konto, unter dem ihre
  Turniere laufen;
- *Anmelden mit*: dem *SSH-Agent* (ssh-agent unter Linux und macOS, Pageant oder der Dienst *OpenSSH Authentication
  Agent* unter Windows; fügen Sie Ihren Schlüssel mit `ssh-add` hinzu) oder einer *Schlüsseldatei*, RSA oder Ed25519
  (`~/.ssh/id_ed25519`). Die Passphrase einer Schlüsseldatei wird einmal pro Sitzung abgefragt: Sie bleibt im Speicher
  und wird nirgends geschrieben. Die Maschine muss den Schlüssel kennen: Seine öffentliche Hälfte (`id_ed25519.pub`)
  kommt in `~/.ssh/authorized_keys` auf der Maschine (`ssh-copy-id user@host` legt sie dort ab), oder, für einen
  Administrator einer Windows-Maschine, in `C:\ProgramData\ssh\administrators_authorized_keys`;
- *Ordner dort*: der Ordner von RookStudio auf der Maschine, für das Programm, seine Turniere, Bücher und
  Tablebases, relativ zum Home-Ordner des Benutzers (standardmäßig `rookstudio`) oder absolut (`/srv/fcg`,
  `D:\fcg`);
- *Budget*: die Kerne und der Speicher, die die Turniere auf der Maschine und die dort laufenden Engines der Turniere
  dieses Computers gleichzeitig nutzen dürfen; 0 nimmt, was der Test ermittelt hat, alle Threads bis auf einen und 80 %
  des Speichers.

*Verbindung testen* meldet sich an und nennt dann das System der Maschine, ihre Threads, ihren Speicher, den freien
Platz dort, wo ihr Ordner liegt, und ob RookStudio dort installiert ist, in welcher Version. Die erste Verbindung
zeigt den Host-Schlüssel der Maschine (seinen SHA256-Fingerabdruck) und vertraut ihm von da an (`known_hosts.json` im
Profil, auch die des Übertragungstunnels). Ändert sich der Schlüssel später, wird nichts gesendet, und die Karte sagt
das, mit *Dem neuen Schlüssel vertrauen* für eine Maschine, die neu installiert wurde. Jeder Fehlschlag nennt die
Maschine und was zu tun ist: der Host, der nicht erreichbar ist, ein Schlüssel, den die Maschine ablehnt (und wohin
seine öffentliche Hälfte gehört), eine Passphrase, die nicht stimmt, kein laufender Agent.

*RookStudio installieren* (*RookStudio aktualisieren*, sobald es dort ist) kopiert das Programm über SFTP in den Ordner
der Maschine und prüft dann, ob es dort startet (`rookstudio --version`). Es kopiert dieses Programm, wenn die Maschine
dasselbe System hat (Linux x86-64 zu Linux x86-64); für ein anderes, etwa eine Windows-Maschine von Linux aus, laden Sie
das Release für dieses System herunter und wählen Sie sein Programm auf der Karte (*RookStudio für Windows x86_64*).
Eine vom Netzwerk unterbrochene Kopie wird dort fortgesetzt, wo sie aufgehört hat.

### Engines auf einer Maschine
<!-- en: engines-on-a-machine 4b00e462 -->

*Engines auf dieser Maschine*: die Engines der Bibliothek, die die Maschine hat, jede mit ihrem Pfad dort
(`/opt/engines/stockfish`, `C:\Engines\sf.exe`). *Engines prüfen* prüft jeden Pfad: Das Programm ist da, lässt sich
ausführen und antwortet innerhalb von 10 Sekunden auf `uci` (`xboard` bei einer WinBoard-Engine). Die Markierung
daneben und ihr Tooltip sagen, was gefunden wurde: den Namen der Engine, oder warum sie nicht läuft (fehlt, nicht
ausführbar, für ein anderes System gebaut, stumm).

Eine Engine, die auf der Maschine fehlt, wird mit *Kopieren…* in ihrer Zeile dorthin kopiert (oder mit *\<engine\> nach
\<machine\> kopieren* in der Befehlspalette, oder mit dem Knopf eines Starts, der abgelehnt wurde, weil eine Engine dort
keinen Pfad hat). Der Bereich, der sich öffnet, sagt zuerst, was übertragen wird: das Programm, seine Größe und das
System, für das es gebaut ist, aus seinen ersten Bytes gelesen (ein Windows-Programm, ein Linux- oder macOS-Programm,
universell oder nicht, oder ein Skript). Ein Programm, das die Maschine nicht ausführen kann, wird abgelehnt, bevor
etwas gesendet wird, mit dem Hinweis, welcher Build zu wählen ist: „Alpha ist ein Windows-Programm; tc-box läuft unter
Linux: wählen Sie den Linux-Build von Alpha“. Die Architektur zählt ebenfalls (x86-64 oder arm64); ein x86-64-Build auf
einem arm64-Mac läuft nur unter Rosetta, und ein Format, das das Programm nicht kennt, wird trotzdem kopiert: Beides
wird gesagt, nicht abgelehnt. Ein Skript geht nur auf eine Linux- oder macOS-Maschine, und nur, wenn der Interpreter
seiner ersten Zeile (`python3`, `/bin/sh`) dort vorhanden ist. *Den \<system\>-Build von \<engine\> wählen…* nimmt eine
andere Datei dieses Computers, etwa den Windows-Build der Engine, prüft sie auf dieselbe Weise und behält sie für diese
Maschine: Spätere Vergleiche und Ersetzungen verwenden sie, nicht das Programm der Bibliothek.

*Mit seinem Ordner* kopiert den ganzen Ordner der Engine neben das Programm (ihr Arbeitsverzeichnis oder den Ordner des
Programms), für eine Engine, die Dateien neben sich braucht: ihre Netze, ein Buch. Der Bereich zählt zuerst seine
Dateien und ihre Größe und nennt die Optionen der Engine, die in ihn zeigen (`EvalFile` eines Netzes): In einem Turnier
auf der Maschine zeigen sie auf die Kopie dort, und der Ordner ist das Arbeitsverzeichnis der Engine. Ein Ordner mit
mehr als 2000 Dateien wird nicht angeboten (ein Programm in `/usr/bin` soll nicht mit seinem Ordner kopiert werden),
ein Ordner `.git` wird weggelassen, und bei einer Windows-Maschine wird ein Dateiname, den Windows nicht aufnehmen kann
(`:`, `*`, `?`, ein Punkt am Ende, `CON`, `NUL`...), genannt und hält die Kopie an, bevor sie beginnt. Dateien werden
so kopiert, wie sie sind, Zeilenenden eingeschlossen.

*Kopieren* sendet die Dateien über SFTP nach `engines/<engine>/` im Ordner der Maschine, im Hintergrund mit der
verbleibenden Zeit und *Abbrechen*, nach einer Unterbrechung dort fortgesetzt, wo es aufgehört hat; der SHA-256 jeder
Datei wird nach der Kopie mit dem dieses Computers verglichen, und Dateien, die schon da und gleich sind, werden nicht
erneut gesendet. Unter Windows behält oder bekommt das Programm sein `.exe`; anderswo wird es ausführbar gemacht
(`chmod 755`). Dann wird der Pfad der Engine auf der Maschine auf die Kopie gesetzt und so geprüft, wie *Engines
prüfen* es tut. Auf einem Mac braucht ein von einem anderen Computer kopiertes Programm, das nicht startet, unter
Umständen eine Signatur oder muss die Quarantäne verlassen: Die Meldung gibt die beiden Befehle an, die dort
auszuführen sind (`codesign -s -` und `xattr -d com.apple.quarantine`); das Programm führt sie nicht selbst aus.

Die Spalte *Build* vergleicht die Engine dort mit der dieses Computers, über ihren SHA-256 (*Engines prüfen* und
*Vergleichen* tun das, wobei der Hash des Programms dieses Computers einmal berechnet wird, bis es sich ändert):
*derselbe Build wie dieser Computer* oder *ein anderer Build dort*, mit *Durch den dieses Computers ersetzen*. Das
Ersetzen kopiert das Programm dieses Computers in den Ordner der Engine im Ordner der Maschine und lässt die Engine
dorthin zeigen: Ein Programm anderswo auf der Maschine (`/opt/engines/stockfish`) wird nie überschrieben, es bleibt,
wie es war.

### Bücher und Tablebases auf einer Maschine
<!-- en: books-and-tablebases-on-a-machine 8542f2e7 -->

*Prüfen, was die Einstellung verwendet* vergleicht das Eröffnungsbuch und die eigenen Bücher der Teilnehmer in der
Einrichtung mit dem Bücherordner der Maschine, nach Größe und SHA-256 (ein Buch gleichen Namens, aber mit anderem Inhalt
ist nicht dasselbe Buch), und die Syzygy-Dateien der Einrichtung mit höchstens 6 Steinen mit dem Tablebase-Ordner der
Maschine, nach Name und Größe. *Fehlende Dateien übertragen* kopiert, was fehlt oder abweicht, im Hintergrund, mit der
verbleibenden Zeit; jedes Buch wird nach dem Kopieren über seinen Hash geprüft, jede Tabelle über ihre Größe, und eine
abgebrochene Kopie wird fortgesetzt. Tabellen mit 7 Steinen werden nicht angeboten: Diese belegen Terabytes. Ein Turnier
startet auf einer Maschine nicht ohne sein Buch; fehlende Tablebases sind eine Warnung (die Abschätzung und die Engines
kommen ohne sie aus).

### Ein Turnier auf einer Maschine
<!-- en: a-tournament-on-a-machine 9c52bc25 -->

In der Einrichtung wählt *Spielen auf* (unter *Parallelität*), wo das Turnier spielt: *Dieser Computer* oder eine
Maschine. *Start* bereitet es dann dort vor: RookStudio muss dort in dieser Version installiert sein (sonst
*RookStudio aktualisieren*), jede Engine muss ihren Pfad auf der Maschine haben (sonst bietet der Start *\<engine\>
nach \<machine\> kopieren…* an), und die Bücher der Einrichtung müssen in ihrem Bücherordner liegen (sonst sagt der
Start, welches fehlt, und *Fehlende Dateien übertragen* legt es dort ab); fehlende Tablebases sind nur eine Warnung.
Das Turnier bekommt seinen Ordner in `tournaments/` im Ordner der Maschine, mit den Engines, Büchern und Tablebases an
ihren Pfaden dort, und sein Prozess startet dort außerhalb der SSH-Sitzung (`rookstudio --run <folder> --detach`):
Es spielt weiter, was auch immer mit dem Fenster oder dem Netzwerk geschieht. Das Fenster verfolgt es wie ein Turnier
dieses Computers: Live, Partien, die Tabelle, Pause, Stopp und die Änderungen, über den Steuerkanal seines Prozesses
(`rookstudio --attach <folder>` über SSH).

Seine Karte auf der Seite Turniere sagt *Auf \<machine\>* und *Verbindung mit \<machine\> wird hergestellt…*, solange
die Verbindung unterbrochen ist: Das Fenster verbindet sich von selbst neu, nach jedem Fehlschlag etwas später, und
nimmt die Ereignisse dort auf, wo seine Kopie aufgehört hat. Das Journal und die PGN-Dateien werden, während sie
wachsen, alle paar Sekunden in den Ordner des Turniers hier zurückkopiert, damit Elo-Listen, Exporte und die Checkliste
vor dem Einsenden sie lesen; der Ordner der Maschine bleibt die Referenz (`machine.json` hier sagt, welche Maschine und
welcher Ordner). Das Schließen des Fensters lässt es dort weiterspielen; der nächste Start zeigt es wieder. *Fortsetzen*
eines unterbrochenen Turniers einer Maschine setzt es dort fort. Das Budget der Maschine (ihre Kerne und ihr Speicher)
teilen sich ihre eigenen Turniere, getrennt von denen dieses Computers. Ein Turnier spielt auf genau einer Maschine:
Seine Partien werden nicht auf mehrere verteilt.

Eine Maschine braucht einen OpenSSH-Server (Linux, macOS, BSD; Windows 10 1809 und neuer), mit einem RSA- oder
Ed25519-Host-Schlüssel und SFTP, beides standardmäßig vorhanden. Befehle laufen über `sh`, welche Shell der Benutzer
auch hat (fish oder csh sind kein Problem), und unter Windows über cmd, die Standard-Shell seines OpenSSH-Servers.

### Von diesem Computer aus gespielte Engines
<!-- en: engines-played-from-this-computer 6334eb13 -->

Eine Engine der Bibliothek kann auf einer Maschine laufen, während das Turnier hier spielt: eine GPU-Engine auf dem
GPU-Rechner, eine für ein anderes System gebaute Engine, eine Maschine, die einer einzigen Engine vorbehalten ist. Auf
ihrer Karte wählt *Läuft auf* zwischen *Dieser Computer* und einer Maschine; *Programm dort* und *Arbeitsverzeichnis
dort* sind dann Pfade auf der Maschine (leer: der Ordner des Programms dort), und die Knöpfe *…*, auch die der Optionen,
die eine Datei angeben, durchsuchen die Dateien der Maschine. Sobald es Maschinen gibt, bietet *Hinzufügen…* auch *Ein
Programm auf \<machine\>…* an, *Importieren…* auch *Alle Engines eines Ordners auf \<machine\>…*, und *Engine
hinzufügen…* der Maschine bietet *Ein Programm dort…* an. Die Engine wird wie eine Engine dieses Computers gelesen,
geprüft und in der Konsole, im Schnelltest und in Turnieren gespielt. Der Pfad ist zugleich der in der Engine-Liste der
Maschine, und der SHA-256 ihres Programms dort zeigt, wann sie neu gebaut wurde (Δ, neu gelesen).

Die Maschine muss einmal getestet worden sein (*Verbindung testen*), damit ihr Host-Schlüssel bekannt ist: Eine Engine
verbindet sich nie mit einer Maschine, deren Schlüssel nicht gezeigt und für vertrauenswürdig erklärt wurde. Die
Passphrase des Schlüssels, falls er eine hat, wird einmal pro Sitzung abgefragt, vor dem ersten Lesen oder dem Start,
und im Speicher behalten: Der Prozess des Turniers bekommt sie vom Fenster und behält sie, damit das Turnier
weiterspielt, nachdem das Fenster geschlossen wurde. `--run` in einem Terminal fragt nicht danach: Verwenden Sie dort
den SSH-Agent.

Jede Engine wird über ein Relais gestartet, `rookstudio --remote-engine <key>`, das der Prozess bedient, der sie
spielt: eine SSH-Verbindung zur Maschine für höchstens zehn Engines (die `MaxSessions` eines OpenSSH-Servers), jede
Engine aus ihrem Ordner dort gestartet. Eine Engine, deren Relais wegfällt, wird auch dort beendet, über ihre
Prozess-ID, wenn sie nicht von selbst endet (unter Windows zusammen mit dem cmd, das sie gestartet hat, dessen ID
PowerShell nennt).

*Prüfen* misst die Umlaufzeit zur Maschine, den Median einiger `isready`. Sie wird auf die Uhr angerechnet: Die
Zusammenfassung der Einrichtung warnt, wenn sie mehr als 5 % des Inkrements beträgt, oder ohne Inkrement der Zeit für
einen Zug, mit *Toleranz auf … ms setzen* (das Doppelte der Umlaufzeit). Eine nie getestete Maschine verhindert den
Start, ebenso ein Turnier, das auf einer anderen Maschine läuft als der der Engine (eines, das auf der Maschine der
Engine läuft, spielt sie dort als seine eigene Engine).

Während das Turnier spielt, hat die Seite Turniere unter den Kernen eine Zeile *Maschinen*: jede Maschine, verbunden und was
dort spielt, oder seit wann sie nicht antwortet. Eine Maschine, die nicht antwortet, ist ein Eintrag unter *Zu
erledigen*: Die Partien ihrer Engines werden zurückgestellt und erneut versucht, die anderen gehen weiter, mit *Erneut
versuchen* und *\<machine\> testen*. Eine Partie, die eine Engine verloren hat, weil ihre Verbindung abbrach (ihr Ende
als Verbindungsverlust), wird annulliert und neu gespielt und mit ihrem Grund ins Journal geschrieben
(`connection to its machine lost: <machine>`); *Zustand* zählt sie gesondert, nicht als Absturz der Engine. Bei einer
Maschine, deren Verbindung innerhalb einer Stunde mehr als dreimal abbricht, werden ihre Engines zurückgestellt. Die
Kerne, der Speicher und die GPUs dieses Computers zählen die Engines auf Maschinen nicht mit, nur ihre Relais: Jede
Engine zählt im Budget ihrer Maschine, das sie mit den dort spielenden Turnieren teilt, und eine Partie wartet, solange
die Maschine ihrer Engine voll ist. Die Zeile *Maschinen* zeigt die belegten Kerne des Budgets jeder Maschine.

### Eine Windows-Maschine
<!-- en: a-windows-machine cd5493d1 -->

Windows 10 (1809 und neuer) und Windows 11 enthalten einen OpenSSH-Server, der standardmäßig nicht installiert ist.
In PowerShell, als Administrator:

```powershell
Add-WindowsCapability -Online -Name OpenSSH.Server~~~~0.0.1.0
Start-Service sshd
Set-Service sshd -StartupType Automatic
```

Die Installation öffnet Port 22 in der Firewall. Legen Sie dann Ihren öffentlichen Schlüssel in
`C:\Users\<user>\.ssh\authorized_keys` ab, oder, für ein Konto der Gruppe Administratoren, in
`C:\ProgramData\ssh\administrators_authorized_keys`, die nur Administratoren und SYSTEM lesen dürfen (die Gruppen werden
über ihre SIDs angegeben, die in jeder Sprache von Windows gleich sind):

```powershell
icacls C:\ProgramData\ssh\administrators_authorized_keys /inheritance:r /grant "*S-1-5-32-544:F" /grant "*S-1-5-18:F"
```

Behalten Sie cmd als Shell des Servers: RookStudio spricht cmd, nicht PowerShell (wurde ein Wert `DefaultShell` unter
`HKEY_LOCAL_MACHINE\SOFTWARE\OpenSSH` gesetzt, entfernen Sie ihn). Wählen Sie auf der Karte der Maschine die
`rookstudio.exe` des Windows-Release, dann *RookStudio installieren*.

## Dateien
<!-- en: files d79e45d8 -->

Alles liegt im Profilordner: `~/.local/share/rookstudio/` unter Linux,
`%APPDATA%\rookstudio\` unter Windows, `~/Library/Application Support/rookstudio/` unter
macOS. Dateien, die das Programm anlegt, sind für andere Benutzer nicht beschreibbar, und `settings.json` ist nur für
seinen Besitzer lesbar, sobald es ein lichess-Token enthält. Die **Einstellungen** zeigen den Profilordner, mit
*Ordner öffnen*.

### Portabler Modus
<!-- en: portable-mode 228dba26 -->

Liegt eine Datei namens `portable` (leer, ohne Endung) neben dem Programm (neben `rookstudio.exe` oder `rookstudio`,
unter macOS neben `RookStudio.app`), ist das Profil stattdessen der Ordner `data` neben dem Programm, und der
Standard-Turnierordner ist `data/runs`: Nichts wird anderswo geschrieben, außer in den Ordnern, die für Turniere,
Exporte und Ähnliches gewählt werden. Die Pfade dessen, was im Ordner des Programms liegt (Engines, Bücher, Tablebases,
Testsuiten, die PGN-Dateien der Elo-Listen und der Einrichtung, die gewählten Ordner), werden in den Dateien des Profils
relativ zu ihm gespeichert, so dass sich der ganze Ordner verschieben, auf eine andere Maschine kopieren oder von einem
USB-Stick starten lässt, egal mit welchem Laufwerksbuchstaben, und seine Engines wiedergefunden werden. Die
**Einstellungen** zeigen *Portabler Modus* neben dem Profilordner. Um ein bestehendes Profil mitzunehmen, kopieren Sie
seine Dateien nach `data`. `--profile` wählt weiterhin einen anderen Ordner, außerhalb des portablen Modus. Ein Turnier
behält die Pfade der Engines aus der Zeit, als es angelegt wurde: Setzen Sie ein unvollendetes fort, bevor Sie den
Ordner verschieben. Entfernen Sie unter macOS zuerst die Quarantäne (siehe das README): Sonst führt macOS die Anwendung
von einem temporären Ort aus, an dem die Datei `portable` nicht liegt.

### Der Profilordner
<!-- en: the-profile-folder 2259128b -->

- `engines.json`: die Engine-Bibliothek, und `engines.json.bak` ihre vorige Version, gelesen, wenn die erste verloren
  ist;
- `setup.json`: die letzte Einrichtung; `profiles.json`: Ihre Profile der Abschnitte der Einrichtung;
  `templates/*.json`: die gespeicherten Vorlagen; `queue.json`: die Warteschlange;
- `book-cache/`: die in Polyglot-Bücher umgewandelten PGN-Bücher für die eigenen Bücher der Teilnehmer (nach 30 Tagen
  ohne Verwendung entfernt);
- `layout.ini`: das Fensterlayout und die Bereiche des Arbeitsbereichs; `layouts.json`: die nach Namen gespeicherten
  Layouts; `rookstudio.log`: das Protokoll der letzten Sitzung;
- `suite.json`: die letzte Einrichtung der Seite Suiten; `suites/<suite>-<date>.json`: die beendeten Läufe der
  Testsuiten;
- `board.json`: die Einstellungen der Analyse und der Partien der Seite Brett; `analyses/*.json`: die Zug für Zug
  analysierten Partien, je eine Datei; `games/*.pgn`: die auf der Seite Brett gespielten Partien;
- `settings.json`: der Turnierordner, wenn in den **Einstellungen** ein anderer gewählt wurde, *Software-Rendering*,
  der Ordner von *Alle Engines eines Ordners…*, der Tester und der Ort von *Für eine Rangliste exportieren…*, das
  lichess-Token, Größe und Lage des Fensters, die Breite des Anleitungsbereichs, ob die Karte Erste Schritte
  ausgeblendet ist, die Suche nach einer neuen Version (gewünscht oder nicht, wann sie zuletzt lief, das gefundene Release, der
  ausgeblendete Hinweis), die Darstellung (Brettfarben, Figuren, Zugtöne) und das Budget der Maschine (Kerne, Speicher
  und GPUs für die Turniere, *Starten, wenn Kerne frei sind*);
- `logos/`: die Logos der Engines, Kopien der auf ihren Karten gewählten Bilder;
- `machines.json`: die entfernten Maschinen der **Einstellungen** (ihre Adresse, ihr Ordner, ihre Budgets, die Pfade
  der Engines und was der letzte Test ergeben hat; keine Passphrase), und `known_hosts.json` die vertrauten
  Host-Schlüssel, der Maschinen und des Tunnels;
- `running.json`: die gerade spielenden Turniere, mit ihren Gewichten, jedes entfernt, wenn es anhält; beim Start
  gefunden, sagt es, was wieder anzuzeigen (ein Turnier, das ohne das Fenster weitergespielt hat) oder fortzusetzen
  ist;
- `runs/`: die Turniere, sofern kein anderer Ordner gewählt wurde (siehe
  [Der Ordner eines Turniers](#der-ordner-eines-turniers));
- `databases.json`: Ihre Datenbanken, und `databases/` die Ordner der hier erstellten (`Name.fcgdb`); `searches.json`:
  die gespeicherten Suchen; `repertoires/`: Ihre Repertoires, je eine PGN-Datei;
- `recent.json`: die Partie der Seite Brett und die letzten Partien, mit ihren nicht gespeicherten Änderungen;
- `engines/`: die heruntergeladenen beliebten Engines, jede Version in einem eigenen Ordner;
- `assistant.json`: die Einstellungen des Assistenten, und `models/` sein Modell;
- `lichess-account.json`: das verknüpfte Lichess-Konto, seine Berechtigungen und sein Token (eine Datei, die nur Sie
  lesen können); `lichess-cache/answers.db`: die Antworten der Tablebases, der Cloud und des Explorers von Lichess,
  damit eine Stellung nur einmal angefragt wird (eine SQLite-Datenbank; die Dateien einer früheren Version, eine pro
  Stellung, werden einmal gelesen und bleiben, wo sie sind).

### Der Ordner eines Turniers
<!-- en: a-tournaments-folder 2189632d -->

`runs/<date>_<A>_vs_<B>/` für ein Match, `runs/<date>_<name>/` für ein Turnier (in `runs/` oder im gewählten Ordner),
je ein Ordner, der sich verschieben, kopieren, zippen und verschicken lässt:

- `tournament.json`: das Format, die Teilnehmer (Engines mit ihren Optionen kopiert) und die Bedingungen;
- `setup.json`: die Einrichtung der Seite *Neues Turnier*, mit der es gestartet wurde, die *Klonen* und *Neu starten
  mit…* lesen (siehe [Warteschlange und Neustart](#warteschlange-und-neustart)); ein Turnier, das eine ältere Version
  gestartet hat, hat keine;
- `journal.jsonl`: alles, was seitdem geschehen ist, eine Zeile pro Ereignis (begonnene Partiepaare, beendete
  Partien, Änderungen, Paarungen des Schweizer Systems und des K.-o.-Systems); zusammen mit den PGN-Dateien ist es das,
  was ein Fortsetzen liest. Eine Partie steht auf der Festplatte, bevor ihre Zeile geschrieben wird, so dass ein
  Stromausfall höchstens die laufenden Partien kostet. Partietext, auf den keine Zeile verweist (eine Partie, die eine
  Änderung während des Speicherns verworfen hat, oder die ein Absturz hinterlassen hat), wird durch Leerzeilen ersetzt,
  so dass andere PGN-Viewer nur die Partien des Turniers zeigen;
- `tournament.lock`: gehalten vom Programm, das das Turnier spielt; ein anderes Programm, das den Ordner öffnet, zeigt
  es nur an;
- `<name>.pgn`: Zugkommentare im Stil von cutechess / fastchess, `{+0.35/18 1.234s}`, mit der Bewertung aus der Sicht
  der Seite, die gezogen hat; die Partien in der Reihenfolge, in der sie endeten (das Journal findet jede an ihrer
  Stelle in der Datei; *Alle exportieren…* im Tab *Partien* und die Datei von *Jede Partie zusätzlich anhängen an*
  folgen dem Spielplan);
- `<name>-chessbase.pgn`: `{[%eval 0.35,18] [%clk 0:00:59.200] [%emt 0:00:01.234]}`, mit der Bewertung aus der Sicht
  von Weiß, wie ChessBase / Fritz und Lichess sie lesen;
- `<name>` ist der Name des Turniers bei seiner Anlage (eine spätere Umbenennung behält die Dateien), wobei die
  Zeichen, die Windows nicht erlaubt, durch `_` ersetzt und auf 64 Bytes gekürzt werden; `tournament.json` hält beide
  Namen fest. Ein Turnier ohne Namen, ein älteres oder ein aus 0.2.x importiertes Match hat `games.pgn` und
  `games-chessbase.pgn`;
- `lichess.json`: die lichess-Übertragung und die Runde, an die seine Partien gingen (kein Token);
- `processor.tsv`: die Prozessorzeit, die die Engines jeder Partie verbraucht haben, für die *Prozessornutzung* eines
  fortgesetzten Turniers;
- `rookstudio.log`: das Protokoll der Prozesse, die es gespielt haben (jedes Turnier spielt in einem eigenen
  Prozess); `control.json`, während eines es spielt: wo sein lokaler Socket ist (`control.sock` im Ordner, oder im
  Laufzeitordner des Benutzers, wenn dieser Pfad zu lang ist; eine Named Pipe unter Windows), und welcher Prozess
  lauscht;
- `logs/game-N.log`: jede mit beiden Engines während Partie N (die im Tab *Partien* gezeigte Nummer) ausgetauschte
  Zeile, mit der Zeit, zu der sie gesendet oder gelesen wurde (`W>` an die Engine von Weiß gesendet, `W<` aus ihrer
  Ausgabe gelesen, `W!` aus ihrer Fehlerausgabe gelesen: Assertions, Absturzmeldungen), für die Partien, die durch
  Zeit, durch einen Absturz, einen Hänger oder einen illegalen Zug verloren wurden (oder für jede Partie, falls
  gewünscht). Die ersten 300 Zeilen jeder Engine und die letzten 5000 Zeilen der Partie werden behalten, in der
  Reihenfolge, in der sie kamen. Das ist es, was ein Engine-Autor braucht, um einen Fehler nachzustellen. Bei einer
  WinBoard-Engine zeigt es die UCI-Seite; `FCG_WB2UCI_LOG` liefert die WinBoard-Seite;
- `logs/start-<engine>.log`: der letzte gescheiterte Versuch, eine Engine zu starten, die nicht startet: ihr
  Programm, der Fehler und die bis dahin mit den Engines dieser Partie ausgetauschten Zeilen (siehe
  [Wenn eine Engine nicht starten kann](#wenn-eine-engine-nicht-starten-kann)).

Ein von jemand anderem erhaltener Ordner lässt sich gefahrlos öffnen: Die Datei von *Jede Partie zusätzlich anhängen
an* muss eine `.pgn`-Datei sein (ein anderer Name wird mit einer Warnung ignoriert), und ein Ordner, dessen Journal,
PGN-Dateien oder Sperrdatei symbolische Links sind, wird nicht zum Schreiben geöffnet, so dass er das Programm nicht
dazu bringen kann, außerhalb von ihm zu schreiben. Wird er fortgesetzt, laufen die Engines, die seine
`tournament.json` nennt, wie bei jedem Turnier.

Mit Version 0.2 gespielte Matches erscheinen auf der Seite Turniere: *Importieren* macht sie zu beendeten Turnieren.

## Befehlszeile
<!-- en: command-line ab7d1780 -->

```
rookstudio [--profile DIR] [--autostart] [--size WxH] [--software]
           [--shot FILE.png[@WINDOW[@SECONDS]]]... [--select-game N] [--focus WINDOW]
           [--quit-after SECONDS]
rookstudio [--profile DIR] --run TOURNAMENT_FOLDER|SETUP.json [--tlcs UDP_PORT [--tlcs-lanes]]
           [--web TCP_PORT] [--tunnel [localhost.run|ssh://USER@HOST[:PORT][/REMOTE_PORT]]] [--live-files [DIR]] [--lichess ROUND_URL|ROUND_ID|new]
           [--control stdio|socket] [--detach] [--allowance THREADS:MEMORY_MB:GPUS:ONE]
rookstudio --attach TOURNAMENT_FOLDER
rookstudio --version
```

- `--profile DIR` verwendet einen anderen Profilordner;
- `--autostart` startet beim Start die gespeicherte Einrichtung (statt das Turnier fortzusetzen, das lief, siehe
  [Pausieren, anhalten und fortsetzen](#pausieren-anhalten-und-fortsetzen));
- `--size WxH` öffnet das Fenster in dieser Größe, zentriert, statt so, wie es verlassen wurde, und lässt die für den
  nächsten Start gespeicherte Größe und Lage unberührt;
- `--software` lässt den Prozessor das Fenster zeichnen (den Software-Renderer von SDL) statt OpenGL, wie es
  *Software-Rendering* in den **Einstellungen** tut, für diesen Start (siehe
  [Wie das Fenster gezeichnet wird](#wie-das-fenster-gezeichnet-wird));
- `--shot` speichert nach der angegebenen Zahl von Sekunden (standardmäßig 5) einen Screenshot des Fensters, mit WINDOW
  im Vordergrund, und beendet sich, sobald jeder Screenshot gemacht ist. Es lässt sich wiederholen. WINDOW ist eine
  Seite (`home`, `setup`, `engines`, `books`, `board`, `ratings`, `ratings-engine`, `ratings-h2h`, `ratings-progress`,
  `console`, `settings`) oder ein Tab (`live`, `games`, `openings`, `standings`, `schedule`, `bracket`, `broadcast`).
  Die Maus wird in diesem Modus ignoriert, und unter Linux wird das Fenster außerhalb des Bildschirms gerendert (es
  erscheint kein Fenster; setzen Sie `SDL_VIDEODRIVER`, um das zu ändern); das Fenster öffnet sich in der Standardgröße
  oder mit `--size`, und die gespeicherte Größe und Lage bleiben unberührt;
- `--focus WINDOW` öffnet beim Start diese Seite oder diesen Tab, oder: `engines-card` (die Karte der ersten Engine),
  `engines-refresh` (*Aktualisieren: die neuen Engines des Ordners*), `engines-ratings=FILE` (die Vorschau dieser
  Rangliste), `setup-picker` und `setup-suggest` (der Filter der Bibliothek fokussiert, oder die vorgeschlagenen
  Gegner ausgewählt), `setup-open=ROW` und `setup-profiles=ROW` (eine Zeile der Einrichtung geöffnet, oder ihre
  Profilliste: `format`, `time`, `openings`, `adjudication`, `engines`, `concurrency`, `pgn`), `setup-book` (das
  eigene Buch des ersten Teilnehmers), `submission-export` (*Für eine Rangliste exportieren…*), `ratings-players` (das
  Fenster *PGN-Spieler*), `clone=DIR` (die Seite *Neues Turnier*, gefüllt durch *Klonen* des Ordners dieses
  Turniers), `palette[=TEXT]` (die Befehlspalette, mit TEXT darin eingetippt), `game-menu=N` (das Menü
  von Partie N im Tab *Partien*, ein Ergebnis gewählt), `end-menu=N` (*Mit einem Ergebnis beenden* für die Partie von
  Platz N, ab 1), `big-screen[=N]` (das Großbild, mit der Partie von Platz N), `live-back=N` (die verfolgte Partie in
  *Live*, um N Halbzüge zurückgeblättert), `engines-console` (die Konsole der ersten Engine), `board-analyse` (die
  Seite Brett, analysiert), `board=FILE` (eine PGN-, FEN- oder EPD-Datei auf der Seite Brett; `board-analyse=FILE`
  analysiert, `board-review=FILE` ihre erste Partie Zug für Zug analysiert), `board-edit` (der Stellungseditor),
  `board-play` und `board-play-start` (eine Partie zwischen den ersten beiden Engines, gestartet), `machines` (die
  Karte der ersten entfernten Maschine in den **Einstellungen**; `machines-test` getestet, `machines-files` die
  Bücher und Tablebases der Einrichtung mit ihr verglichen), `guide[=ID]` (der Anleitungsbereich, beim Abschnitt ID),
  `guide-search=TEXT` (der Anleitungsbereich, auf der Suche nach TEXT);
- `--select-game N` öffnet Partie N (in der Reihenfolge ihres Endes) im Tab *Partien*, sobald es sie gibt;
- `--quit-after SECONDS` hält das Turnier an und beendet sich;
- `--run`, `--detach`, `--attach`, `--control`, `--allowance`: siehe [Headless-Modus](#headless-modus);
- `--version` gibt die Version aus und das Protokoll des Kanals, über den das Fenster ein entferntes Turnier verfolgt
  (siehe [Maschinen](#maschinen)), und beendet sich.

## Fehlerbehebung
<!-- en: troubleshooting e8c4882d -->

### Das Programm startet nicht
<!-- en: the-program-does-not-start dc0a0128 -->

- **Windows sagt, das Programm sei unsicher, oder ein Virenscanner entfernt es.** Das Programm ist nicht signiert,
  daher misstrauen ihm Windows SmartScreen und manche Virenscanner. *Weitere Informationen*, *Trotzdem ausführen* lässt
  es starten; einem Virenscanner lässt sich sagen, dass er seinen Ordner zulassen soll. Die Releases werden von GitHub
  Actions aus den öffentlichen Quellen gebaut.
- **macOS weigert sich, es zu öffnen.** Es ist nicht von einem Apple-Entwicklerkonto signiert: Klicken Sie es mit
  gedrückter Ctrl-Taste an (Rechtsklick), Öffnen, dann noch einmal Öffnen; ab macOS 15 versuchen Sie einmal, es zu
  öffnen, dann Systemeinstellungen, Datenschutz & Sicherheit, Dennoch öffnen. Oder führen Sie
  `xattr -dr com.apple.quarantine` auf dem entpackten Ordner aus.
- **Eine Meldung sagt, dass keine Art funktioniert, das Fenster zu zeichnen, oder das Fenster bleibt schwarz.** Dem
  Grafiktreiber fehlt OpenGL 3.2, oder er versagt: Starten Sie mit `--software` (der Prozessor zeichnet das Fenster),
  und wenn das funktioniert, haken Sie *Software-Rendering* in den **Einstellungen** an. Unter Wayland ohne
  Grafiktreiber starten Sie mit `SDL_VIDEODRIVER=x11`. Siehe [Wie das Fenster gezeichnet
  wird](#wie-das-fenster-gezeichnet-wird).
- **Chinesischer Text erscheint als Kästchen.** Chinesisch braucht eine Systemschrift: Microsoft YaHei unter Windows,
  Noto Sans CJK oder WenQuanYi unter Linux (installieren Sie `fonts-noto-cjk` oder Ähnliches).

### Eine Engine startet nicht
<!-- en: an-engine-does-not-start 202a67d4 -->

- **Die Prüfung einer Engine schlägt fehl, oder ihr Turnier sagt, dass sie nicht starten kann.** Lesen Sie den Fehler
  unter der Engine, dann ihr Engine-Log (*Engine-Log*, oder `logs/start-<engine>.log` im Turnierordner): Die
  Fehlerausgabe der Engine nennt oft die fehlende Datei. Die üblichen Ursachen: das Programm wurde verschoben
  (*Suchen…*), ein Netz oder eine Bibliothek wird nicht gefunden (setzen Sie das Arbeitsverzeichnis oder `EvalFile` auf
  ihrer Karte), ein Programm für einen anderen Prozessor gebaut (ein Build mit AVX-512 auf einer Maschine ohne), ein
  langsamer Start (erhöhen Sie *Start-Timeout* auf ihrer Karte). Siehe [Wenn eine Engine nicht starten
  kann](#wenn-eine-engine-nicht-starten-kann).
- **Eine WinBoard-Engine startet nicht aus den Stellungen des Buchs.** Eine Engine mit Protokoll 1 ohne `setboard` kann
  nur aus der Ausgangsstellung beginnen: Geben Sie ihr ein PGN-Buch (Züge), kein EPD-Buch. Siehe
  [WinBoard-Engines](#winboard-engines).
- **Das Turnier startet nicht: Eine Engine spielt kein Chess960.** Jede Engine muss die Option `UCI_Chess960` (UCI)
  oder die Variante `fischerandom` (WinBoard) haben; die Zusammenfassung nennt die, die sie nicht haben.

### Verlorene oder fragwürdige Partien
<!-- en: games-are-lost-or-look-wrong 0a9cef29 -->

- **Eine Engine verliert früh in ihren Partien durch Zeit.** Häufiger ist sie falsch eingerichtet, als dass sie schlecht
  spielt: zu viele Threads für die Kerne, die die Partien haben, ein Hash, der zu groß ist, um rechtzeitig reserviert zu
  werden, ein Netz, das bei jeder Partie geladen wird, ein langsamer Start. Senken Sie ihre `Threads` und ihren `Hash`,
  entfernen Sie das Häkchen bei *Die Engine für jede Partie neu starten*, erhöhen Sie *Start-Timeout*; die Karte
  *Zustand* und *TF* in der Übersicht zeigen die Zeitverluste.
- **Die Engines wirken langsamer, als sie sein sollten.** Zu viele Partien gleichzeitig: Lassen Sie *Parallelität* auf
  automatisch, und halten Sie Parallelität × Threads innerhalb der physischen Kerne (eine Partie allein darf alle
  Hardware-Threads nehmen). *Prozessornutzung* in der Übersicht nennt eine Engine, die mehr Kerne nutzt als ihre
  `Threads` oder auf der Zeit ihres Gegners denkt.
- **Die Zusammenfassung warnt, dass der Speicher nicht reicht.** Die Hashtabellen der Partien würden nicht in den freien
  Speicher passen: Senken Sie den `Hash` (unter *Engine-Einstellungen* oder den der genannten Engine) oder die
  Parallelität.
- **Tablebase-Dateien sollen fehlen oder abgeschnitten sein.** Ein Download wurde mittendrin abgebrochen, oder der
  Ordner enthält nur kleinere Tabellen: Laden Sie die im Tooltip genannten Dateien erneut herunter, oder senken Sie die
  Abschätzung auf die gefundene Steinzahl (*Auf 5 Steine senken*).
- **Ein Buch soll illegale Stellungen oder Duplikate enthalten.** fastchess lässt sie weg; *Bereinigte Kopie
  speichern…* auf der Seite Bücher schreibt ein Buch ohne sie. Siehe [Ein Buch prüfen](#ein-buch-prüfen).
- **Eine Partie wurde falsch entschieden.** Rechtsklick auf sie in *Partien* oder *Spielplan*: Spielen Sie sie neu,
  annullieren Sie sie oder setzen Sie ihr Ergebnis, mit dem Grund. Siehe [Ein laufendes Turnier
  ändern](#ein-laufendes-turnier-ändern).

### Probleme bei der Übertragung
<!-- en: broadcasting 4a2e6916 -->

- **TLCV oder ein anderer Viewer verbindet sich nicht.** Starten Sie das Turnier (und seinen TLCS-Server) vor dem
  Viewer: Er meldet sich nicht von selbst neu an. Öffnen Sie den UDP-Port im Router für Zuschauer außerhalb des lokalen
  Netzwerks.
- **Die Webseite ist von außen nicht erreichbar.** Haken Sie *Im Internet veröffentlichen* für einen Tunnel an (siehe
  [Die Webseite ins Internet stellen](#die-webseite-ins-internet-stellen)), oder öffnen Sie den TCP-Port im Router.
- **lichess lehnt das Token ab.** Das Token braucht den Scope `study:write`: Erstellen Sie ein neues mit *Token auf
  lichess erstellen…*. Hinter einem Proxy setzen Sie `HTTPS_PROXY`.

### Alles andere
<!-- en: anything-else ce59c083 -->

*Problem melden…* in den **Einstellungen** oder auf der Seite **Protokoll** öffnet ein GitHub-Issue, schon ausgefüllt
mit der Version, dem System und den letzten Zeilen des Protokolls (siehe [Ein Problem melden](#ein-problem-melden)).

## Glossar
<!-- en: glossary 7cb8fba3 -->

- **Abschätzung**: das Beenden einer Partie vor dem Matt, wenn ihr Ergebnis klar ist: Remis, wenn beide Bewertungen
  nahe 0 bleiben, Verlust, wenn sie weit darunter bleiben, oder was die Tablebases sagen. Siehe
  [Abschätzung](#abschätzung).
- **BayesElo, DrawElo**: ein Wertungsmodell mit einem eigenen Parameter für Remis (DrawElo), aus dem Programm von Rémi
  Coulom.
- **Berger-Tabellen**: die Reihenfolge der Runden eines Rundenturniers, in der jede Engine einmal pro Runde spielt.
- **Buchholz, Sonneborn-Berger**: Feinwertungen: die Summe der Punkte der Gegner (Schweizer System), und die Summe der
  Punkte der besiegten Gegner plus die Hälfte derer der Gegner, gegen die remisiert wurde (Rundenturnier).
- **Chess960, Chess324**: Startstellungen mit gemischter Grundreihe: 960 mit dem König zwischen den Türmen (Rochade auf
  die üblichen Felder), 324 mit König und Türmen an ihrem Platz.
- **Cursed Win**: eine Stellung, die die Tablebases als gewonnen werten, deren Matt aber mehr Züge braucht, als die
  50-Züge-Regel erlaubt: ein Remis in einer Partie, die nach dieser Regel gespielt wird.
- **ECO**: die Codes der Encyclopaedia of Chess Openings, A00 bis E99.
- **Elo, nElo**: der Wertungsunterschied, für den eine Punktzahl steht. nElo (normalisierte Elo) teilt durch die
  Streuung der Ergebnisse, so dass ihr Wert nicht von der Remisquote abhängt; fishtest und OpenBench geben ihre
  SPRT-Grenzen darin an.
- **EPD, FEN**: eine Zeile, die eine Stellung beschreibt; eine EPD-Zeile kann Operationen tragen, etwa den besten Zug
  `bm` einer Testsuite.
- **Eröffnungssammlung, Buch**: die Stellungen oder Züge, aus denen die Partien beginnen, jede zweimal mit vertauschten
  Farben gespielt.
- **Gauntlet**: Die getesteten Engines (die gesetzten) spielen gegen jede andere Engine; diese spielen nicht
  gegeneinander.
- **H0, H1**: die beiden Hypothesen eines SPRT: Der Elo-Unterschied ist elo0 oder weniger (H0), oder elo1 oder mehr
  (H1).
- **Hash**: der Speicher, den eine Engine für ihre Hashtabelle belegt, in MB.
- **LLR**: das Log-Likelihood-Verhältnis eines SPRT; der Test endet, wenn es seine Grenzen verlässt, die sich aus alpha
  und beta ergeben.
- **LOS**: die Überlegenheitswahrscheinlichkeit (likelihood of superiority), die Wahrscheinlichkeit, dass eine Engine
  stärker ist als eine andere, aus ihren Partien.
- **MultiPV**: eine Engine, die mehrere Linien gleichzeitig durchsucht.
- **Neuerung**: der erste Zug einer Partie, den in dieser Stellung noch keine Partie der Datenbank gespielt hatte.
- **Parallelität**: die Zahl der gleichzeitig gespielten Partien.
- **Pentanomial**: die Ergebnisse der Partiepaare, gezählt nach ihrer Summe: 0, ½, 1, 1½ oder 2 Punkte. Es ergibt
  engere Fehlerbalken als das Zählen einzelner Partien, da sich die beiden Partien eines Paars eine Eröffnung teilen.
- **PGN**: das Textformat für Schachpartien: Tags wie `[White "…"]`, dann die Züge.
- **Polyglot**: das Binärformat für Eröffnungsbücher (`.bin`), das die meisten Programme lesen, mit einem Gewicht für
  jeden Zug.
- **Ponder**: Denken auf der Zeit des Gegners; in den Turnieren von RookStudio aus.
- **Repertoire**: die Eröffnungen, die man spielt: in jeder Stellung ein gewählter Zug für die eigene Seite, und auf die
  Züge des Gegners eine Antwort.
- **Setzplatz**: ein Platz in der Reihenfolge der Teilnehmer: die getesteten Engines eines Gauntlets, die Favoriten
  eines K.-o.-Turniers.
- **SPRT**: der sequenzielle Wahrscheinlichkeitsquotiententest (sequential probability ratio test), der so lange
  Partien spielt, bis er mit den gewählten Fehlerraten (alpha, beta) sagen kann, ob eine Engine elo1 oder mehr gewinnt
  (H1) oder nicht mehr als elo0 (H0).
- **Syzygy**: die Endspiel-Tablebases, die das Ergebnis jeder Stellung mit wenigen Steinen liefern (WDL-Dateien,
  `.rtbw`).
- **TF**: time forfeits, die durch Zeit verlorenen Partien.
- **Threads**: die Prozessor-Threads, mit denen eine Engine sucht.
- **TLCS, TLCV**: Tom's Live Chess Server und Viewer, ein Protokoll, um Engine-Partien live zu verfolgen.
- **UCI, WinBoard (CECP)**: die beiden Protokolle, über die Programme mit Schach-Engines sprechen.
- **WDL**: die Gewinn-, Remis- und Verlustchancen, die eine Engine mit ihrer Bewertung angibt.
- **Zyklus**: in einem Rundenturnier jede Paarung einmal mit jeder Farbe gespielt (cutechess nennt es eine Runde, mit
  2 Partien pro Begegnung).
