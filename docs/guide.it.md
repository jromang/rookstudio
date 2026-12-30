# Guida utente di RookStudio

Questa guida descrive ogni pagina, impostazione e file di RookStudio: i motori che giocano tornei, e lo studio delle
partite (database, notazione, albero delle aperture, repertori, Lichess e un assistente locale). Il
[README](../README.md) dice cos'è il programma, dove scaricarlo e come compilarlo. Nel programma, F1 apre questa guida
accanto alla pagina, alla sezione di ciò che si trova sotto il mouse, nella lingua dell'interfaccia (si veda [Aiuto nel
programma](#aiuto-nel-programma)).

## Avvio rapido
<!-- en: quick-start 92353f2c -->

### Studiare le sue partite
<!-- en: studying-your-games 9a78e41c -->

1. **Un database.** Nella barra laterale, *Database*, poi *Nuovo database*, con il nome scritto sul posto, e *Importa un
   file…*: un file PGN, o un file `.zst`, `.gz` o `.zip` che ne contiene uno (un file trascinato sulla pagina fa lo
   stesso). Le partite arrivano in background, poi viene costruito l'albero delle aperture del database.
2. **Una partita.** Un clic su una partita della lista la mostra accanto; Invio o un doppio clic la apre nella
   *Scacchiera*. Ctrl+O vi apre un file PGN, Ctrl+V incolla una partita o un FEN.
3. **Un motore.** L'analisi richiede un motore: con la libreria vuota, la scheda *Analisi* propone di scaricare Gaia con
   un clic (si veda [Motori popolari](#motori-popolari)). A avvia e ferma l'analisi della posizione, G analizza l'intera
   partita (Alt+A e Alt+G sulla Scacchiera per lo studio).
4. **Le sue note.** Invio scrive un commento dopo la mossa, `!` e `?` mettono dei simboli, una mossa diversa da quella
   della partita apre una variante, il tasto destro disegna frecce e case; Ctrl+S salva la partita nel suo database.

### Il suo primo torneo
<!-- en: your-first-tournament 75e9a891 -->

1. **Motori.** Nella barra a sinistra, *Motori*, poi *Aggiungi…* e scelga il programma di un motore (un eseguibile
   UCI o WinBoard): viene avviato una volta per leggerne il nome e le opzioni. *Importa…* > *Una lista di motori…*
   prende i motori di un altro programma (cutechess, Banksia, Arena, ChessGUI), *Importa…* > *Tutti i motori di una
   cartella…* tutti i programmi di una cartella. *Verifica* dice se un motore funziona.
2. **Nuovo torneo.** *Tornei* > *Nuovo torneo*. Scelga un *Formato* nel suo elenco (*Girone all'italiana*,
   *Gauntlet*…) e una *Cadenza* (*10+0.1* per una prima prova), e lasci le altre righe come sono.
3. **Partecipanti.** Faccia doppio clic sui motori nella *Libreria* accanto ai partecipanti, oppure ne selezioni diversi e
   prema Invio.
4. **Avvia.** Il torneo si apre nel suo spazio di lavoro: *Panoramica* per la classifica e il tempo rimanente,
   *Diretta* per le partite in corso.

Il riepilogo a destra della configurazione dice quante partite verranno giocate e quanto dureranno, e cosa andrebbe
storto (un programma non trovato, troppi thread, un libro mancante), ogni cosa con un pulsante che la sistema.

### Testare una nuova versione di un motore
<!-- en: testing-a-new-version-of-an-engine 300dc828 -->

1. Aggiunga entrambe le versioni alla libreria.
2. *Nuovo torneo*, *Formato*: *SPRT miglioramento [0, 3]* (la nuova versione guadagna?) o *SPRT non regressione
   [-5, 0]* (non è più debole?).
3. Scelga la nuova versione come **A** e quella vecchia come **B**, una cadenza breve (*10+0.1*) e, in *Aperture*, un
   libro di posizioni equilibrate (EPD), poi **Avvia**.

Il match si ferma da solo appena l'SPRT decide: H1 accettata (A è più forte, secondo i limiti) o H0 accettata (non lo
è). La *Panoramica* mostra l'Elo, l'LLR e i suoi limiti man mano che arrivano le partite. La configurazione viene
conservata: la volta successiva scelga la versione seguente come A e **Avvia**, oppure clicchi *Rilancia con…* sul
match terminato.

### Dove proseguire
<!-- en: where-to-go-next d21be582 -->

- [Nuovo torneo](#nuovo-torneo): ogni impostazione, e [consigli](#consigli-per-le-impostazioni) per sceglierle;
- [Svolgimento di un torneo](#svolgimento-di-un-torneo): cosa mostrano le schede, la pausa, come modificare un torneo
  mentre gioca;
- [Classifiche](#classifiche): una sola lista Elo su tutte le partite giocate;
- [Database](#database), [la Scacchiera per lo studio](#la-scacchiera-per-lo-studio), [la pagina
  Aperture](#la-pagina-aperture), [la pagina Lichess](#la-pagina-lichess) e [l'assistente](#lassistente) per le sue
  partite;
- [Viste](#viste): le pagine della barra laterale, come le vuole;
- [Trasmissione](#trasmissione): le partite in diretta su una pagina web, in TLCV o su lichess;
- [Risoluzione dei problemi](#risoluzione-dei-problemi) quando qualcosa va storto, e il [Glossario](#glossario) per le
  parole dei tester.

## La finestra
<!-- en: the-window 3a5230d4 -->

### Le pagine
<!-- en: the-pages ea448d7c -->

Una barra di navigazione a sinistra porta alle pagine della [vista](#viste) mostrata, nel suo ordine:

| Pagina | Contenuto |
|---|---|
| Home | La partita da riprendere, cosa avviare, le partite recenti, i suoi database, Lichess e ciò che è in corso: schede delle pagine della vista (si veda [La pagina Home](#la-pagina-home)) |
| Tornei | Cosa è in corso e cosa richiede un intervento, la coda, gli ultimi tornei terminati, tutti i tornei del profilo, *Nuovo torneo* |
| Scacchiera | Una partita o una posizione di qualsiasi provenienza, analizzata da un motore della libreria; in una vista per lo studio, la notazione modificabile direttamente (si veda [La Scacchiera per lo studio](#la-scacchiera-per-lo-studio)) |
| Database | I suoi database di partite: importazione, lista delle partite, ricerche, temi delle partite, testi di un database, tabelle incrociate dei suoi tornei, dossier dei giocatori e lista FIDE |
| Aperture | I suoi repertori, la loro copertura e le loro lacune |
| Allenamento | Il ripasso del giorno, i problemi di Lichess, i suoi errori come esercizi, indovinare le mosse, i finali contro le tablebase, i matti, la visione della scacchiera (si veda [La pagina Allenamento](#la-pagina-allenamento)) |
| Gioca | Una partita contro un motore della libreria o un avversario dal gioco umano alla forza che sceglie, con le sue aperture, una cadenza, le regole degli scacchi o quelle di una variante; un torneo tutto suo tra motori; e le sue partite su Lichess, tutte giocate nella pagina Scacchiera (si veda [La pagina Gioca](#la-pagina-gioca)) |
| Lichess | Il suo account Lichess, le partite di un giocatore, le trasmissioni ufficiali, ciò che l'analisi può chiedere a Lichess |
| Motori | La libreria dei motori: opzioni, verifiche, gruppi, Elo di riferimento, importazione delle liste di altri programmi, i motori popolari |
| Libri | La libreria dei libri di aperture, e le aperture di ogni libro con i loro difetti |
| Suite | Suite di test (STS, WAC, ERET…): motori contro le posizioni di un file EPD |
| Classifiche | Una sola lista Elo su tutte le partite di tutti i tornei |
| Log | L'output di fastchess stesso e i messaggi del programma, e *Segnala un problema…* |
| Impostazioni | Lingua, tema, dimensione dell'interfaccia, notifiche, aspetto delle scacchiere, viste, assistente, cartelle del profilo e dei tornei, macchine remote, token lichess, versione, modo in cui viene disegnata la finestra: prima le sezioni delle pagine della vista, le altre sotto *Altre impostazioni* |

Un clic sul logo in cima alla barra laterale la comprime, per avere più spazio: resta una striscia stretta con un logo
piccolo, e la pagina prende la larghezza liberata. Un clic sulla striscia la espande. <kbd>Ctrl</kbd>+<kbd>B</kbd> fa
l'una e l'altra cosa, e Ctrl+K offre *Comprimi la barra laterale* o *Espandi la barra laterale*. Compressa, le pagine
restano raggiungibili con i loro tasti e con Ctrl+K, e un punto sotto il logo piccolo indica che è in corso qualcosa
che i pulsanti della barra mostrano (l'analisi della Scacchiera, le partite dei tornei): il suo tooltip dice cosa. La
barra resta come l'ha lasciata all'avvio successivo, in ogni vista; lo schermo grande non ha la barra.

### Viste
<!-- en: views 9c72e404 -->

Una vista è un insieme di pagine tutto suo: fino a tre, ciascuna con il suo nome, la sua icona e il suo colore, da
scegliere in cima alla barra laterale. Ogni vista vi ha un pallino, pieno per la vista mostrata, e il nome della vista
mostrata è scritto sotto di essi; un clic su un pallino, o da Ctrl+1 a Ctrl+3, mostra quella vista, alla pagina in cui
era. Con una sola vista, il selettore scompare.

Il primo avvio ne propone tre: *Test* (Tornei, Motori, Libri, Scacchiera, Suite, Classifiche, Log), *Studio* (Home,
Scacchiera, Database, Aperture, Allenamento, Gioca, Lichess, Motori) e *Tutto* (tutte le pagine). Impostazioni è in ogni
vista. Una pagina che arriva con una nuova versione non viene aggiunta da sola a una vista che ha già: la pagina Home
la propone una volta (si veda [La pagina Allenamento](#la-pagina-allenamento) e [La pagina Gioca](#la-pagina-gioca)).

*Modifica le viste* apre l'editor delle viste al posto della pagina: *Impostazioni* > *Viste*, ⋯ sotto il selettore, un
clic destro su un pallino (l'editor si apre sulla sua vista), o *Modifica le viste…* in Ctrl+K. Contiene:

- le viste, nell'ordine da Ctrl+1 a Ctrl+3 (*Su*, *Giù*), *Nuova vista* (tre al massimo) ed *Elimina questa vista*;
- la vista scelta: il suo nome (breve: viene scritto sotto il selettore), la sua icona tra dodici, il suo colore tra
  sei;
- la sua Scacchiera: *Per lo studio* (la notazione modificabile direttamente, le frecce e le case, le schede Albero,
  Riferimenti e Domande: si veda [La Scacchiera per lo studio](#la-scacchiera-per-lo-studio)) o *Per l'analisi dei
  motori* (la Scacchiera dei tester di motori, com'era);
- le sue pagine, spuntate, nell'ordine della barra laterale (↑ e ↓ accanto a ciascuna la spostano; Impostazioni resta
  ultima); una pagina può stare in più viste, e *anche: …* nomina le altre;
- la barra laterale, come apparirà.

Tutto si vede subito nella barra laterale. Ctrl+Z annulla ogni modifica finché l'editor è aperto, Invio conserva le
modifiche, Esc lascia le viste com'erano. *Ripristina le viste proposte* riporta le tre del primo avvio.

Ctrl+K elenca ogni pagina con la vista in cui si apre: scegliere una pagina di un'altra vista passa a quella vista. Una
pagina che nessuna vista contiene (un avviso può portarvi) si apre nella vista mostrata, con *Aggiungila a …*.

### Il primo avvio
<!-- en: the-first-start 18171dec -->

Al primo avvio, RookStudio chiede:

- la lingua dell'interfaccia;
- cosa vuole fare: le viste proposte, ciascuna spuntata o no (*Test*, *Studio*, *Tutto*), e quale si mostra per prima;
- quando sulla macchina c'è un profilo di fastchess-gui, se copiarlo: i suoi motori, libri, tornei e impostazioni.
  fastchess-gui resta com'è e può continuare a funzionare in parallelo; *Inizia senza* lo lascia stare.

Tutto si può cambiare più tardi in *Impostazioni* > *Viste*.

### Aiuto nel programma
<!-- en: help-in-the-program c08dbff5 -->

- **Tooltip.** Lasci il mouse su un controllo per vedere cosa fa. Il tooltip di un controllo che questa guida spiega
  più a fondo termina con *F1: maggiori dettagli nella guida*.
- **F1** apre questa guida in un pannello a destra della pagina, alla sezione di ciò che si trova sotto il mouse (una
  riga della configurazione, una scheda della pagina Tornei, la linguetta di una scheda, una colonna della
  classifica); se sotto il mouse non c'è nulla, alla sezione del pannello cliccato per ultimo, altrimenti a quella
  della pagina. Il **?** rotondo accanto al titolo di una pagina apre la sezione della pagina. Di nuovo F1, o Esc nel
  pannello, lo chiude.
- **Il pannello della guida** mostra una sezione con le sue sottosezioni, e la pagina accanto continua a funzionare:
  si può leggere la spiegazione mentre si cambia l'impostazione. La sua intestazione ha *Indietro* e *Avanti* (anche
  Alt+Sinistra e Alt+Destra, o i tasti laterali del mouse), *Indice* (tutte le sezioni), il campo di ricerca (Ctrl+F
  nel pannello) e *Apri nel browser* (questa guida su GitHub, per la versione in uso). La ricerca trova tutte le
  parole digitate, in qualsiasi ordine, maiuscole e accenti a parte; i titoli vengono prima, e le corrispondenze sono
  evidenziate. I link ad altre sezioni si aprono nel pannello, quelli a pagine web nel browser, e un blocco di codice
  ha *Copia*. Trascini il bordo sinistro del pannello per allargarlo; la sua larghezza viene conservata.
- **Lingue.** La guida è integrata nel programma, in tutte le lingue dell'interfaccia, e segue la versione in uso;
  niente viene scaricato dalla rete. Una sezione la cui traduzione manca o è più vecchia del testo inglese viene
  mostrata in inglese, con una riga che lo dice. Anche gli archivi delle versioni la contengono (`guide.md`, e
  `guide.<language>.md` per ogni traduzione).
- **Ctrl+K**, la tavolozza dei comandi, trova le sezioni della guida per titolo (*Guida: …*), e *Cerca «…» nella
  guida* vi cerca ciò che è stato digitato.
- **Messaggi.** Un problema segnalato dal programma nomina il motore, il file o la risorsa, con la soluzione a portata
  di mano; un **?** accanto apre la sua voce in [Risoluzione dei problemi](#risoluzione-dei-problemi).
- **Per iniziare.** Finché non viene avviato un primo torneo, la pagina Tornei mostra i passi dell'[Avvio
  rapido](#avvio-rapido), ciascuno con il suo pulsante, spuntato una volta fatto; *Nascondi* li toglie.
- [Segnala un problema](#segnalare-un-problema) quando il programma non fa ciò che dovrebbe.

### La tavolozza dei comandi
<!-- en: the-command-palette 14590459 -->

**Ctrl+K** apre la tavolozza dei comandi: le pagine e le schede, i motori della libreria (apre la loro scheda), i
libri, i tornei della pagina Tornei, le sezioni della guida, e le azioni possibili in quel momento (*Pausa*,
*Riprendi*, *Metti tutto in pausa*, *Ferma*, *Avvia*, *Metti in coda*, *Rilancia … con…*, le voci di *Importa…*,
*Verifica quelli non verificati*, *Esporta per una lista di rating…*, *Copia* la classifica, *Copia la versione*,
*Segnala un problema…*, i colori della scacchiera e i set di pezzi, i suoni delle mosse attivati o disattivati…).
Maiuscole e minuscole non contano e le lettere digitate non devono essere adiacenti («le» trova *Lista Elo*); i nomi
che iniziano con esse, o con una parola che inizia con esse, vengono prima. Su e Giù scelgono, Invio esegue, Esc
chiude; Ctrl+K viene ignorato mentre si scrive in un campo di testo.

### Lingua, tema e dimensione
<!-- en: language-theme-and-size 954fe416 -->

L'interfaccia è in inglese, francese, tedesco, spagnolo, italiano, portoghese brasiliano, russo o cinese semplificato.
All'avvio segue la prima lingua preferita del sistema (l'inglese quando non esiste una traduzione per essa); la si può
imporre in **Impostazioni**. Il cinese usa un font del sistema: Microsoft YaHei su Windows, Noto Sans CJK o
WenQuanYi su Linux. Il tema è chiaro, a meno che in **Impostazioni** non si scelga quello scuro, o quello del
sistema.

Le traduzioni spagnola, italiana, portoghese, russa e cinese sono nuove: le correzioni dei giocatori di queste lingue
sono benvenute. Quelle dell'interfaccia sono semplici file `.po` in `gui/i18n`, che Poedit e programmi simili aprono;
quelle di questa guida sono `docs/guide.<language>.md`.

Le pagine usano tutta la finestra, qualunque sia la sua dimensione: le scacchiere della scheda Diretta crescono con
essa, il modulo del nuovo torneo si divide in due colonne su una finestra larga, e l'elenco delle pagine Motori, Libri
e Classifiche si può allargare trascinandone il bordo destro. Tutto (testo, pulsanti, scacchiere) si può anche
ingrandire o rimpicciolire, dall'80 al 250 %: **Impostazioni** > Dimensione dell'interfaccia, oppure Ctrl + rotellina
del mouse, Ctrl + e Ctrl -, e Ctrl 0 per tornare al 100 %. F11 porta la finestra a schermo intero, e la riporta
indietro.

Un badge sulla scheda *Diretta* e sul pulsante *Tornei* indica il numero di partite in corso. Un campo numerico
accetta operazioni aritmetiche: `40*60`, `15+10`, con `+ - * /` e parentesi, calcolate con Invio o quando si lascia il
campo; Esc riporta il campo al suo valore precedente.

### Le scacchiere e i loro pulsanti
<!-- en: boards-and-their-buttons 1ed997f4 -->

Sotto ogni scacchiera che mostra una partita (la riproduzione della scheda *Partite*, la partita in primo piano in
*Diretta*, una scacchiera staccata, la pagina Scacchiera), una fila di piccoli pulsanti porta alla posizione
iniziale, alla mossa precedente, alla mossa successiva e all'ultima, e ruota la scacchiera; i loro tooltip indicano i
tasti, che fanno lo stesso: ← → Inizio Fine, e F per ruotare. Chi preferisce i tasti nasconde i pulsanti con
**Impostazioni** > *Aspetto* > *Pulsanti di navigazione sotto le scacchiere*, con un clic destro su di essi, o con la
tavolozza dei comandi (*Nascondi i pulsanti di navigazione sotto le scacchiere*, e *Mostra…* per farli tornare). La
rotellina del mouse su un elenco di mosse scorre l'elenco, mai le mosse. **A** su qualsiasi scacchiera apre la sua
posizione nella pagina [Scacchiera](#scacchiera) e la analizza.

### Versione e nuove versioni
<!-- en: version-and-new-versions 33e764fb -->

La versione è nel titolo della finestra e in **Impostazioni**, il cui *Copia* la mette negli appunti insieme al
sistema, per una segnalazione di bug.

RookStudio può aggiornarsi da solo. Il primo avvio chiede che cosa fare delle nuove versioni, e **Impostazioni**
permette di cambiare:

- *Non cercare mai nuove versioni*, la scelta iniziale: a GitHub non viene chiesto nulla;
- *Avvisami quando esce una nuova versione*: all'avvio, al massimo una volta al giorno, viene chiesta a GitHub l'ultima
  versione pubblicata. Quando è più recente, la pagina iniziale lo dice, con *Aggiorna* e la sua dimensione, *Novità*
  (le sue note) e *Nascondi* (fino alla versione successiva);
- *Scarica le nuove versioni e installale all'uscita*: nessun clic.

*Cerca una nuova versione*, in **Impostazioni** e in Ctrl+K, chiede subito, qualunque sia la scelta. La domanda a GitHub
non contiene nulla su di Lei.

*Aggiorna* scarica la versione in background, con l'avanzamento; può cambiare pagina e continuare a lavorare. Dopo
un'interruzione, *Riprendi* continua da dove si era fermato. Il file viene verificato prima di essere estratto: deve
essere quello con cui la versione di RookStudio è stata firmata, altrimenti non viene installato nulla. Poi *Riavvia
ora* la installa, oppure chiuda semplicemente RookStudio.

Nulla viene mai interrotto: un torneo in corso, la partita del bot di Lichess o un'altra finestra di RookStudio rimandano
l'installazione, e l'avviso dice che cosa aspetta. Durante le Sue partite dal vivo online non viene mostrato né scaricato
nulla; un punto su *Impostazioni* dice che una versione è disponibile.

Vengono sostituiti solo i file del programma. Il Suo profilo, i Suoi database e tutto ciò che ha messo nella cartella di
RookStudio (il `data` della modalità portatile, motori, libri) non vengono toccati. La versione precedente è conservata
fino all'aggiornamento successivo: *Torna alla…*, in **Impostazioni**, riavvia con essa. Un'installazione interrotta a
metà (la corrente, un arresto anomalo) si conclude all'avvio successivo.

Dove RookStudio non può sostituirsi, dice perché e propone la *Pagina di download*: una cartella protetta dal sistema
(`C:\Program Files`), oppure su macOS un'applicazione rimasta dove è stata scaricata, da spostare prima in
*Applicazioni*. Un RookStudio compilato dai sorgenti, o installato da un gestore di pacchetti, si aggiorna nel modo in
cui è stato installato.

### Segnalare un problema
<!-- en: reporting-a-problem 9ce2c705 -->

*Segnala un problema…* (in **Impostazioni**, nella pagina **Log**, nella tavolozza dei comandi) mostra che cosa
partirebbe prima che parta qualcosa: la versione, il sistema (sistema operativo, processore, memoria, scheda grafica e
driver) e le ultime righe del log, ciascuno da spuntare o no, e un'immagine della finestra com'era al momento della
richiesta. L'immagine resta fuori finché non dice *Sì*: trascini per una freccia, un cerchio, una parte da nascondere o
la parte da tenere, faccia clic per una parola; ciò che è nascosto non è più nell'immagine, e non sotto un rettangolo
che si potrebbe sollevare, e Ctrl+Z toglie l'ultimo segno.

*Apri la segnalazione su GitHub* apre una nuova issue nel browser, dal modulo di segnalazione dei bug, già compilata.
GitHub non accetta immagini da un programma: è negli appunti, e Lei la incolla nel testo (Ctrl+V). Rilegga la
segnalazione prima di inviarla, tolga ciò che non vuole mostrare (percorsi, nomi di motori) e dica cosa ha fatto, cosa
si aspettava e cosa è successo. Il programma non invia nulla da sé. Il messaggio di un errore all'avvio apre lo stesso
modulo, senza immagine. Le idee vanno nello stesso posto: *New issue*, *Idea*.

### Dimensione e posizione della finestra
<!-- en: window-size-and-place 892d41c4 -->

La finestra si apre come è stata lasciata: dimensione, posizione sugli schermi, massimizzata o no. Quando lo schermo
su cui si trovava non c'è più (un monitor scollegato), si apre al centro di quello principale; quando la sua
dimensione non entra più nello schermo (una risoluzione più bassa), alla dimensione predefinita. Anche i pannelli
trascinati fuori di essa, come una scacchiera staccata, tornano dov'erano (`layout.ini`), e dentro la finestra quando
il loro schermo non c'è più. Wayland non permette a un programma di scegliere la posizione della sua finestra: lì
tornano solo la dimensione e lo stato massimizzato.

### Disegno della finestra
<!-- en: drawing-the-window caff7bef -->

La finestra è disegnata con OpenGL 3.2. Dove non è disponibile (una macchina virtuale senza accelerazione 3D, un
desktop remoto, un vecchio server), il programma la disegna invece con il renderer proprio di SDL: Direct3D 11 su
Windows, OpenGL 2.1, o il solo processore. Il log dice quale, e perché OpenGL non è stato usato; anche
**Impostazioni** > Rendering lo mostra, con il nome della scheda grafica quando disegna OpenGL. *Rendering software*
lì (o `--software` sulla riga di comando, per un solo avvio) fa disegnare la finestra al processore dall'avvio
successivo, per un driver grafico che non funziona o va in crash. Usa più tempo del processore, ridisegna solo ciò che
cambia (e ciò che si muove, come gli orologi, 15 volte al secondo invece di 30 mentre mouse e tastiera sono fermi),
disegna angoli squadrati, e i pannelli dello spazio di lavoro fluttuano dentro la finestra principale invece che su
un altro schermo. Sotto Wayland (e su macOS) l'immagine del processore viene comunque mostrata tramite il driver
grafico; se non ce n'è uno, avvii il programma con `SDL_VIDEODRIVER=x11`. Quando nessun modo di disegnare funziona,
un messaggio lo dice prima che il programma termini.

### Aspetto
<!-- en: appearance 0cb39a56 -->

**Impostazioni** > *Aspetto* sceglie l'aspetto di tutte le scacchiere del programma (il mosaico in diretta e la
partita seguita, le scacchiere staccate, lo schermo grande, una partita rivista in *Partite*, la scheda *Aperture*,
le aperture di un libro), con una piccola scacchiera accanto alle scelte che le mostra:

![Impostazioni > Aspetto: la scacchiera marrone e i pezzi Celtic](screenshots/appearance.png)

- **Scacchiera**: i colori delle case, per il tema chiaro e per quello scuro (viene disegnata la scacchiera del tema
  in uso). Uno schema predefinito (*Grigio azzurro*, i colori delle versioni precedenti; *Marrone*; *Blu*; *Verde*;
  *Grigio*), oppure *Personalizzato*: un clic su *Case chiare*, *Case scure* o *Ultima mossa* apre un selettore di
  colore, e cambiare un colore rende la scacchiera personalizzata a partire dai colori che aveva. *Ultima mossa* viene
  sovrapposta alle due case dell'ultima mossa, con una trasparenza che lascia vedere il colore della casa.
- **Pezzi**: un set integrato nel programma (*Cburnett*, quello predefinito; *Chessnut*; *Celtic*; *Fantasy*; *Merida*;
  autori e licenze nel tooltip e in `ATTRIBUTION.md`), oppure *La sua cartella…*: una cartella di 12 immagini SVG
  chiamate `wK.svg`, `wQ.svg`, `wR.svg`, `wB.svg`, `wN.svg`, `wP.svg` e `bK.svg` … `bP.svg` (re, donna, torre, alfiere,
  cavallo e pedone bianchi e neri). Le immagini sono disegnate con nanosvg, come quelle integrate: forme semplici,
  riempimenti, tratti e sfumature; niente testo, filtri o immagini incorporate. Quando un file manca, supera 1 MB o non
  è un'immagine che si possa disegnare, la pagina dice quale e perché, nel frattempo vengono disegnati i pezzi
  predefiniti, e *Rileggi* rilegge la cartella una volta corretti i file. La pagina web della trasmissione mantiene i
  pezzi predefiniti.
- **Suoni delle mosse** (disattivati per impostazione predefinita): *Un suono per ogni mossa* emette un breve colpo
  per ogni mossa della partita seguita, in *Diretta* e sullo schermo grande, e uno più pesante per una cattura; non
  per ogni partita del mosaico. *Volume*, e *Prova una mossa* / *Prova una cattura* per sentirli. I suoni sono generati
  dal programma (nessun file audio); il dispositivo audio viene aperto solo mentre sono attivi, e quando non ce n'è uno
  il log dice perché e il programma resta in silenzio. In una vista per lo studio, al loro posto c'è una tabella di
  suoni e di luoghi (si veda [Suoni nelle sue partite](#suoni-nelle-sue-partite)).

- **Figurine nella notazione** (attive per impostazione predefinita): le mosse della pagina Scacchiera, nelle sue mosse
  e nelle linee della sua analisi, sono scritte con i pezzi del set scelto sopra (Nf3 diventa un cavallo e f3);
  disattivate, con le lettere.
- **Loghi** (disattivati per impostazione predefinita): *I loghi dei motori in Diretta e sullo schermo grande* disegna
  il logo di ogni motore, scelto sulla sua scheda (si veda sotto), accanto al suo nome in *Diretta*, sui suoi riquadri e
  sullo schermo grande; disattivati, solo i nomi. La pagina web della trasmissione li mostra comunque.

Anche la tavolozza dei comandi ha queste scelte (*Colori della scacchiera: Marrone*, *Pezzi: Celtic*, *Attiva i suoni
delle mosse*, *Mostra i loghi dei motori*…). Sono conservate in `settings.json` nel profilo; nella modalità portatile la
cartella dei pezzi viene conservata relativa alla cartella del programma.

**Loghi dei motori**: la scheda di un motore nella pagina **Motori** ha *Logo* > *Scegli…*, un'immagine PNG, JPEG o SVG
di 2 MB al massimo (4096 pixel al massimo per lato), mostrata accanto al nome del motore in *Diretta* e sullo schermo
grande quando i *Loghi* sono attivi (sopra), e sulla pagina web della trasmissione. L'immagine viene copiata nella
cartella `logos` del profilo, quindi l'originale può essere spostato o cancellato e il profilo spostato per intero;
*Rimuovi* la toglie (con la sua copia, a meno che un altro motore non la usi). Il logo si può cambiare mentre il motore
gioca. Finché i loghi sono disattivati, la scheda lo dice, con *Mostra i loghi*.

### Visualizzazione della scacchiera e inserimento delle mosse
<!-- en: the-boards-display-and-input a1fb9c8e -->

In una vista per lo studio, *Aspetto* ha le scelte proprie dello spazio Scacchi per le sue scacchiere (la Scacchiera
per lo studio, le partite giocate lì, la presentazione di una lista); le scacchiere dello spazio Motori mantengono le
coordinate nelle case, e il loro modo di inserire le mosse:

- **Coordinate**: *Nessuna*, *Nelle case* (come prima) o *Intorno alla scacchiera*, le lettere sotto di essa e le
  cifre alla sua sinistra, con la scacchiera un po' più piccola per far loro posto.
- **Barra di valutazione**: *Accanto alla scacchiera* (il valore predefinito) o *Nascosta*. La barra a sinistra della
  Scacchiera mostra la valutazione dell'analisi, altrimenti quella dell'ultima mossa che ne ha una; nascosta, il suo
  spazio va alla scacchiera, e la scheda Analisi, il grafico e le frecce restano come sono. Un clic destro sulla barra
  propone *Nascondi la barra di valutazione*, e Ctrl+K ha *Nascondi la barra di valutazione* e *Mostra la barra di
  valutazione*; appena nascosta, una riga sotto la scacchiera dice come riportarla, fino alla mossa successiva. La
  Scacchiera dello spazio Motori mantiene la sua barra.
- **Mosse**: un pezzo scivola sulla sua casa, *Senza animazione*, *Veloce*, *Normale* (il valore predefinito) o
  *Lenta*: le mosse giocate, le mosse ripercorse con le frecce, quelle dell'avversario. Un pezzo posato con il mouse
  non scivola una seconda volta.
- **Inserimento**: *Basta un clic* gioca con un clic un pezzo che ha una sola mossa legale, e con un clic su una casa
  vi porta il solo pezzo che può raggiungerla. *Promuovi sempre a donna* fa diventare donna un pedone che raggiunge
  l'ultima traversa; tenendo premuto Alt mentre lo si posa vengono proposti gli altri pezzi. Entrambe le scelte sono
  disattivate all'inizio.
- **Scacchiera**: tre scacchiere con una venatura accanto ai colori piatti, *Legno chiaro*, *Noce* e *Marmo*; la
  venatura è disegnata dal programma, quindi nessuna immagine la accompagna.
- **Notazione**: le mosse con *Il carattere dell'interfaccia*, *Con grazie* (un carattere con grazie del sistema:
  DejaVu Serif, Noto Serif o Liberation Serif su Linux, Georgia o Times su Windows e macOS; senza, si usa il carattere
  dell'interfaccia, e la pagina lo dice) o *A larghezza fissa*; al 90, 100, 115 o 130 % della dimensione
  dell'interfaccia; e i suoi pezzi come *Figurine* del set, *Le lettere dell'interfaccia* o le lettere di un'altra
  lingua (inglese K Q R B N, tedesco K D T L S, francese R D T F C…), per leggere un libro scritto in quella lingua.
  Il PGN mantiene le lettere inglesi. *Diagrammi*: le piccole scacchiere nella notazione, dopo *Quelli segnati*, dopo
  questi e i momenti chiave del resoconto, o *Nessuno* (si veda [Gli strumenti
  dell'annotatore](#gli-strumenti-dellannotatore)).
- **Ortografia**: i dizionari delle lingue dei commenti, ciascuno con la sua dimensione e la sua licenza, scaricati o
  rimossi qui (si veda [Gli strumenti dell'annotatore](#gli-strumenti-dellannotatore)).

Ogni scelta si vede subito sulla piccola scacchiera accanto alle scelte e sulla pagina Scacchiera.

### Suoni nelle sue partite
<!-- en: sounds-in-your-games 56ad76a2 -->

In una vista per lo studio, *Aspetto* > *Suoni* sostituisce la riga dei suoni delle mosse con una tabella. *Suoni
nelle sue partite* li attiva (disattivati all'inizio), con il loro *Volume*; poi ogni suono si spunta dove lo si
sente:

- i suoni: *Una mossa* (un colpo), *Una cattura* (più pesante), *Uno scacco* (più secco), *Il tempo che sta per
  finire* (due tic, una volta per partita, sotto un decimo del suo tempo o dieci secondi; non con un tempo fisso per
  mossa, né senza orologio) e *La fine della partita*
  (due note morbide discendenti); *Prova* fa sentire ciascuno;
- i luoghi: *Diretta, schermo grande* (la partita seguita, come prima, e la partita di una trasmissione seguita sulla
  Scacchiera), *Scacchiera per lo studio* (le mosse giocate e quelle ripercorse in avanti; disattivato all'inizio),
  *Contro un motore*, *Su Lichess* e *Allenamento*.

Una mossa fa sentire il più forte dei suoi suoni spuntati: la fine, uno scacco, una cattura, una mossa. *Un suono
quando l'analisi cambia di colpo* emette due note ascendenti quando l'analisi della Scacchiera per lo studio si sposta
di un pedone o più, o trova un matto, perché lei alzi lo sguardo in tempo; mai durante una partita. I suoni sono
generati dal programma; senza un dispositivo audio il log dice perché e il programma resta in silenzio. Anche il
microfono che una lezione ascolta si sceglie lì, nella riga *Microfono* sotto la tabella: si veda [Una lezione
registrata sulla scacchiera](#una-lezione-registrata-sulla-scacchiera). L'ultima riga della tabella, invece, annuncia le
mosse ad alta voce: si veda [Le mosse annunciate ad alta voce](#le-mosse-annunciate-ad-alta-voce).

### Le mosse annunciate ad alta voce
<!-- en: the-moves-said-aloud bad77f5d -->

La voce annuncia le mosse, perché una partita si possa seguire senza guardare lo schermo: su una scacchiera elettronica,
in una partita alla cieca, dall'altro capo della stanza. In *Aspetto* > *Suoni*, la riga *Le mosse annunciate ad alta
voce* sotto la tabella dei suoni si spunta dove la voce parla (all'inizio non spuntata da nessuna parte): *Diretta,
schermo grande*, *Scacchiera per lo studio*, *Contro un motore*, *Su Lichess* e *Allenamento*. *Suoni nelle sue partite*
deve essere attivo; la voce segue il loro *Volume*, e una mossa annunciata sostituisce il suo suono. *Prova* annuncia
una mossa come la sentirà. <kbd>Ctrl</kbd>+<kbd>K</kbd> *Annuncia le mosse ad alta voce* spunta o toglie la spunta alla
riga del luogo in cui si trova (sulla Scacchiera durante una partita contro un motore: *Contro un motore*), e attiva i
suoni se erano disattivati.

Una mossa viene annunciata come la dicono i giocatori, nella lingua dell'interfaccia: un pezzo, la sua cattura, la sua
casa («Cavallo prende e5, scacco»), la colonna o la traversa del pezzo quando due di essi potrebbero andarci («Torre uno
a3»); un pedone con la sola casa («e4»), con la sua colonna quando cattura («d prende e5»); «Arrocco corto», «Arrocco lungo»; una promozione, la sua casa
poi il pezzo («e8, donna»); la presa en passant («d prende e6, en passant»); poi «scacco» o «scacco matto». Le lettere
delle case sono dette con il loro nome: «e cinque» in italiano, «ee five» in inglese. Mai una valutazione, una minaccia
o un consiglio: solo ciò che mostra la scacchiera.

La scheda accanto alla tabella, *La voce delle mosse*:

- *La voce*: *Maschile* (predefinita) o *Femminile*; <kbd>Ctrl</kbd>+<kbd>K</kbd> *La voce: maschile*, *La voce:
  femminile*.
- *Cosa viene annunciato*: *La mossa dell'avversario* (predefinito: la sua, l'ha appena giocata) o *Le mosse di entrambe
  le parti*, la sua annunciata mentre la gioca, per le partite alla cieca.
- *La fine* (spuntata): il risultato e il suo motivo quando una partita finisce: «Il Nero abbandona. Vince il Bianco.»,
  «Patta per ripetizione.»
- *L'orologio* (spuntato): il suo orologio, in una partita contro un motore o su Lichess: «Le resta un minuto» quando
  scende sotto il minuto (in una partita iniziata con di più), poi «Dieci secondi»; ciascun annuncio una volta, e di
  nuovo dopo che un incremento ha riportato l'orologio sopra il doppio. Sostituiscono i due tic di *Il tempo che sta per
  finire*.
- *Cosa sentirà*: la mossa che annuncia *Prova*, con le parole e la voce scelte.
- La lingua: quella dell'interfaccia. Una lingua la cui voce nessuno che la parli ha ancora ascoltato lo dice, *non
  ancora verificata a orecchio*, accanto alla voce, finché qualcuno non l'ha fatto.

Dove parla, ogni luogo solo quando la sua casella è spuntata:

- *Contro un motore* (le partite della pagina Gioca, anche quelle di un torneo): la mossa del motore appena giocata,
  prima che lei la esegua per il motore su una scacchiera elettronica, la cui scheda dice allora cosa è stato
  annunciato, con *Annuncia di nuovo*. Anche la sua con *Le mosse di entrambe le parti*. La fine, e il suo orologio.
- *Su Lichess*: le mosse del suo avversario (anche le sue con entrambe le parti), il suo orologio e la fine;
  nient'altro, mai (il fair play non cambia).
- *Diretta, schermo grande*: ogni mossa della partita seguita, man mano che arriva, in *Diretta*, sullo schermo grande e
  nella partita di una trasmissione seguita sulla Scacchiera.
- *Scacchiera per lo studio*: le mosse giocate, e quelle ripercorse in avanti una alla volta. Sulla Scacchiera, una
  serie di mosse (una freccia tenuta premuta, la rotellina: una mossa meno di un terzo di secondo dopo la precedente)
  non annuncia nulla, e interrompe la frase in corso.
- *Allenamento*: le mosse dell'avversario nei problemi e negli esercizi, quelle del motore in una partita alla cieca
  della [visione della scacchiera](#visione-della-scacchiera); anche le sue con entrambe le parti.

Una frase si sente per intero: una nuova, mentre un'altra viene detta, ne attende la fine, solo la più recente, così che
la voce non sia mai più di una mossa indietro rispetto alla scacchiera. <kbd>Alt</kbd>+<kbd>S</kbd> sulla Scacchiera
(<kbd>Ctrl</kbd>+<kbd>K</kbd> *Annuncia di nuovo l'ultima mossa*) annuncia di nuovo subito l'ultima mossa della
scacchiera. Quando le mosse vengono annunciate, la scheda della partita lo dice («Le mosse del motore annunciate ad alta
voce, una voce maschile») con un link a *Impostazioni* › *Suoni*, e la striscia del giocatore sopra la scacchiera mostra
le parole dette accanto alla mossa.

Una partita di una delle varianti di Lichess (crazyhouse, three-check…) non viene annunciata: le sue mosse mantengono i
loro suoni, perché un pezzo posato dalla riserva non ha parole. Le voci sono incluse in RookStudio: una maschile e una
femminile in ciascuna delle otto lingue dell'interfaccia, create una volta per tutte dal progetto con Qwen3-TTS, pochi
megabyte in tutto. Niente viene scaricato, niente lascia la macchina, niente gira sulla scheda grafica. Una voce viene
decodificata la prima volta che parla, in background; le altre restano come sono arrivate. Senza un dispositivo audio,
senza una voce per la lingua dell'interfaccia, o in una build senza decodificatore video, la scheda dice perché, e le
mosse mantengono i loro suoni.

### La scacchiera 3D
<!-- en: the-3d-board cc0dd596 -->

**Impostazioni** > *Aspetto* > *Scacchiera 3D* > *La scacchiera della pagina Scacchiera in 3D* disegna la scacchiera
della pagina [Scacchiera](#scacchiera) in tre dimensioni, come la fotografia di una scacchiera vera (disattivata per
impostazione predefinita; tutte le altre scacchiere restano piatte). La scheda grafica la calcola con il path tracing:
l'immagine si affina per qualche secondo finché nulla si muove, pochi millisecondi della scheda per fotogramma, poi la
scheda si ferma; mentre la scacchiera ruota, un'immagine più grossolana ne prende il posto. La piccola scacchiera di
*Aspetto* è allora disegnata anch'essa in 3D, perché le scelte accanto si vedano mentre cambiano:

- l'illuminazione, come i fotografi illuminano una natura morta: *Studio*, *Low key*, *High key*, *Showroom*, *Luce
  da finestra*, *Ora d'oro* o *Sala del torneo*;
- *Esposizione*: più chiaro o più scuro di come lo rende l'illuminazione, in stop, ognuno raddoppia o dimezza la luce;
- *Qualità*: i campioni di cui è fatta l'immagine prima di fermarsi, 512 per impostazione predefinita; di meno
  risparmiano la grafica di un processore durante i tornei;
- *Vernice*, da un legno cerato e opaco a uno strato in cui si vedono le luci, e *Lucentezza*, dal satinato allo
  specchio;
- *Predefinito* riporta esposizione, qualità, vernice e lucentezza come erano; l'illuminazione resta.

Ciò che mostra la scacchiera piatta c'è: la barra di valutazione, l'ultima mossa, il pezzo preso e dove può andare, un
re sotto scacco, le frecce dell'analisi, che si vedono in trasparenza attraverso i pezzi, la risposta che il motore che
ha giocato la mossa si aspettava, tratteggiata, il giudizio sulla mossa come bollino sopra la sua casa, e la cornice di
una linea mostrata al posto della partita. Un clic sinistro sceglie una casa come sulla scacchiera piatta, su un pezzo o
sulla scacchiera dietro di esso, e un pezzo si può trascinare, con il suo fantasma che segue il puntatore (si veda
[Scacchiera](#scacchiera)). Se tiene premuto il tasto destro mentre muove il mouse, la telecamera gira intorno alla
scacchiera (un clic destro senza muoversi lascia sempre il pezzo preso), la rotellina avvicina, e un clic della
rotellina riporta la vista; ruotare la scacchiera (F) fa fare alla telecamera mezzo giro.

La scacchiera 3D richiede OpenGL 3.3. Dove la finestra è disegnata senza (il renderer software di
[Disegno della finestra](#disegno-della-finestra), alcune macchine virtuali e desktop remoti), le scacchiere restano
piatte e *Aspetto* dice perché. I pezzi sono gli Staunton-Pieces di clarkerubber, con licenza MIT; *Aspetto* ne dà il
collegamento.

## Scorciatoie da tastiera
<!-- en: keyboard-shortcuts 5d80bbb4 -->

Questi sono i tasti d'origine; in una vista per lo studio, *Impostazioni* > *Tasti* li cambia (si veda [I suoi tasti,
e le impostazioni ai valori predefiniti](#i-suoi-tasti-e-le-impostazioni-ai-valori-predefiniti)).

| Tasti | Dove | Cosa fanno |
|---|---|---|
| <kbd>Ctrl</kbd>+<kbd>K</kbd> | Ovunque | La tavolozza dei comandi |
| <kbd>Ctrl</kbd>+<kbd>1</kbd>, <kbd>Ctrl</kbd>+<kbd>2</kbd>, <kbd>Ctrl</kbd>+<kbd>3</kbd> | Ovunque | Mostra la prima, la seconda, la terza vista |
| <kbd>Ctrl</kbd>+<kbd>B</kbd> | Ovunque | Comprimi la barra laterale; di nuovo: espandila |
| <kbd>F1</kbd> | Ovunque | Questa guida, alla sezione di ciò che è sotto il mouse; di nuovo: la chiude |
| <kbd>F11</kbd> | Ovunque | Schermo intero, e ritorno (la finestra propria di una scacchiera staccata quando ha la tastiera) |
| <kbd>Ctrl</kbd>+rotellina, <kbd>Ctrl</kbd>+<kbd>+</kbd>, <kbd>Ctrl</kbd>+<kbd>-</kbd> | Ovunque | Dimensione dell'interfaccia; <kbd>Ctrl</kbd>+<kbd>0</kbd>: ritorno al 100 % |
| <kbd>Invio</kbd>, <kbd>Esc</kbd> | Un campo numerico | Calcola il valore; riporta il campo al suo valore precedente |
| <kbd>Alt</kbd>+<kbd>←</kbd>, <kbd>Alt</kbd>+<kbd>→</kbd> | Il pannello della guida | Indietro, avanti |
| <kbd>Ctrl</kbd>+<kbd>F</kbd> | Il pannello della guida | Cerca nella guida |
| <kbd>Esc</kbd> | Il pannello della guida | Lo chiude |
| <kbd>↑</kbd> <kbd>↓</kbd>, <kbd>Pag↑</kbd> <kbd>Pag↓</kbd> | La tavolozza dei comandi | Scelgono |
| <kbd>Invio</kbd>, <kbd>Esc</kbd> | La tavolozza dei comandi | Esegue, chiude |
| <kbd>←</kbd> <kbd>→</kbd> <kbd>Inizio</kbd> <kbd>Fine</kbd> | Una scacchiera che mostra una partita | Mossa precedente, mossa successiva, inizio, ultima mossa |
| <kbd>F</kbd> | Una scacchiera | La ruota |
| <kbd>A</kbd> | Una scacchiera | Apre la posizione nella pagina Scacchiera e la analizza; nella pagina Scacchiera: avvia o ferma l'analisi |
| <kbd>Fine</kbd> | La partita in primo piano in *Diretta* | Torna alla mossa attuale |
| <kbd>Ctrl</kbd>+<kbd>V</kbd> | La pagina Scacchiera | Incolla un FEN, una riga EPD, un PGN o un elenco di mosse |
| <kbd>G</kbd> | La pagina Scacchiera | Analizza la partita, passaggio dopo passaggio; di nuovo: la ferma |
| <kbd>X</kbd> | La pagina Scacchiera | Mostra o nasconde la minaccia |
| <kbd>Alt</kbd>+<kbd>P</kbd> | La Scacchiera per lo studio | Fissa il primo motore sulla posizione mostrata; di nuovo: segue la scacchiera (in un'arena Lichess: la pausa dell'arena) |
| <kbd>Alt</kbd>+<kbd>E</kbd> | La Scacchiera per lo studio | Ogni mossa legale valutata dal primo motore; di nuovo: la tabella chiusa |
| <kbd>Alt</kbd>+<kbd>S</kbd> | La Scacchiera per lo studio | Annuncia di nuovo l'ultima mossa (si veda [Le mosse annunciate ad alta voce](#le-mosse-annunciate-ad-alta-voce)) |
| <kbd>N</kbd>, <kbd>Maiusc</kbd>+<kbd>N</kbd> | La pagina Scacchiera | La mossa successiva, la precedente segnata dall'analisi |
| <kbd>↓</kbd>, <kbd>↑</kbd> | La Scacchiera per lo studio | Entra nella variante della mossa successiva (di nuovo: nella successiva), ne esce |
| <kbd>Ctrl</kbd>+<kbd>G</kbd> | La Scacchiera per lo studio | Va a una mossa dal suo numero |
| <kbd>Ctrl</kbd>+<kbd>F</kbd> | La Scacchiera per lo studio | Cerca una mossa o una parola dei commenti; <kbd>Invio</kbd>, <kbd>Maiusc</kbd>+<kbd>Invio</kbd>: la successiva, la precedente |
| <kbd>=</kbd> <kbd>+</kbd> <kbd>-</kbd> <kbd>~</kbd> | La Scacchiera per lo studio | Il simbolo della posizione dopo la mossa: `=`, `+=`, `+/-`, `+-` e quelli del Nero, `~` poco chiara |
| <kbd>Ctrl</kbd>+<kbd>L</kbd> | Un commento che si sta scrivendo | Un link: una partita da citare, una pagina web o un'immagine; <kbd>←</kbd> <kbd>→</kbd> dall'uno all'altro |
| <kbd>Alt</kbd>+<kbd>L</kbd> | Un commento che si sta scrivendo | La lingua successiva del commento; sull'ultima: l'inglese, altrimenti l'elenco delle lingue |
| <kbd>↑</kbd> <kbd>↓</kbd>, <kbd>Invio</kbd>, <kbd>Esc</kbd> | L'elenco delle lingue di un commento | Sceglie una lingua; la aggiunge (o il codice digitato); torna al commento |
| <kbd>Esc</kbd> | La pagina Scacchiera | Riporta la partita dopo che è stata mostrata una linea; posa il pezzo preso; una partita seguita da un mosaico: torna al mosaico |
| <kbd>Ctrl</kbd>+<kbd>O</kbd>, <kbd>Ctrl</kbd>+<kbd>N</kbd> | Una vista per lo studio | Apre un file PGN nella pagina Scacchiera; lì una nuova partita (nella pagina Database, con un database scelto: un suo nuovo testo) |
| <kbd>Ctrl</kbd>+<kbd>Tab</kbd>, <kbd>Ctrl</kbd>+<kbd>Maiusc</kbd>+<kbd>Tab</kbd> | Una vista per lo studio | Le partite recenti; rilasciando Ctrl si apre quella scelta |
| <kbd>Invio</kbd> | La pagina Home | Riprende la partita sulla scacchiera; con un torneo tutto suo in attesa: la sua scheda nella pagina Gioca |
| Una lettera di una mossa | La Scacchiera per lo studio | Digita la mossa: vengono proposte le mosse legali che iniziano così, nelle lettere della lingua dell'interfaccia o in quelle inglesi; <kbd>↑</kbd> <kbd>↓</kbd> scelgono, Invio la gioca |
| <kbd>@</kbd>, la lettera di un pezzo poi <kbd>@</kbd> | Una partita di crazyhouse sulla Scacchiera | Digita un pezzo posato dalla riserva: `@d6` un pedone, `N@d4` un cavallo, anche nelle lettere dell'interfaccia (C@d4) |
| Una cifra | La Scacchiera per lo studio | Il campo della mossa, per un tempo dell'orologio dopo la mossa (`1:12`, `+3:40`) o il risultato (`1-0`, `0-1`, `1/2`) |
| <kbd>Tab</kbd> | Il campo della mossa, *Mossa non legale qui* | Tiene la mossa così com'è scritta, alla fine di una linea: resta in attesa in arancione per essere riparata |
| <kbd>Invio</kbd>, <kbd>1</kbd> … <kbd>4</kbd>, <kbd>Esc</kbd>, <kbd>Ctrl</kbd>+<kbd>Z</kbd> | Il pannello di riparazione delle mosse in attesa | Usa la mossa scelta; ne sceglie una; le lascia in attesa; annulla la riparazione |
| <kbd>Invio</kbd>, <kbd>Maiusc</kbd>+<kbd>Invio</kbd> | La Scacchiera per lo studio | Un commento dopo la mossa, prima di essa |
| <kbd>!</kbd> <kbd>?</kbd> | La Scacchiera per lo studio | Il simbolo della mossa; due segni di fila: `!!`, `??`, `!?`, `?!` |
| <kbd>Canc</kbd> | La Scacchiera per lo studio | Elimina le mosse da quella mostrata |
| <kbd>Alt</kbd>+<kbd>↑</kbd> | La Scacchiera per lo studio | Fa salire la variante, fino alla linea principale |
| <kbd>Alt</kbd>+<kbd>V</kbd>, <kbd>Alt</kbd>+<kbd>Maiusc</kbd>+<kbd>V</kbd> | La Scacchiera per lo studio | Comprime o espande la variante in cui si trova; comprime tutte le varianti tranne la linea in cui si trova |
| <kbd>Ctrl</kbd>+<kbd>D</kbd> | La Scacchiera per lo studio | Segna un diagramma dopo la mossa mostrata; di nuovo: lo toglie |
| <kbd>Alt</kbd>+<kbd>0</kbd> | La Scacchiera per lo studio | Una mossa nulla: il lato al tratto passa |
| <kbd>Ctrl</kbd>+<kbd>Z</kbd>, <kbd>Ctrl</kbd>+<kbd>Y</kbd> | La Scacchiera per lo studio | Annulla, ripristina |
| <kbd>Ctrl</kbd>+<kbd>S</kbd>, <kbd>Ctrl</kbd>+<kbd>Maiusc</kbd>+<kbd>S</kbd> | La Scacchiera per lo studio | Salva la partita; ne salva una copia altrove |
| <kbd>Ctrl</kbd>+<kbd>←</kbd>, <kbd>Ctrl</kbd>+<kbd>→</kbd> | La Scacchiera per lo studio | La partita precedente, la successiva della lista da cui viene |
| <kbd>Ctrl</kbd>+<kbd>Invio</kbd>, <kbd>Ctrl</kbd>+<kbd>←</kbd>, <kbd>Ctrl</kbd>+<kbd>→</kbd> | La partita di un evento sulla Scacchiera per lo studio | La salva e apre la successiva da digitare; la partita precedente, la successiva, in ordine di turno e scacchiera |
| <kbd>Ctrl</kbd>+<kbd>Maiusc</kbd>+<kbd>C</kbd> | La Scacchiera per lo studio | Il diagramma della posizione negli appunti, come immagine |
| <kbd>Alt</kbd>+<kbd>H</kbd> | La Scacchiera per lo studio | Espande le intestazioni della partita (durante un esercizio o una partita contro un motore: il suggerimento successivo) |
| <kbd>Alt</kbd>+<kbd>1</kbd> … <kbd>Alt</kbd>+<kbd>6</kbd> | La Scacchiera per lo studio | Le schede Notazione, Analisi, Albero, Riferimenti, Domande e Finali |
| <kbd>Alt</kbd>+<kbd>C</kbd> | La Scacchiera per lo studio | L'assistente commenta la mossa |
| <kbd>Alt</kbd>+<kbd>C</kbd> | Durante la registrazione di una lezione | Un nuovo capitolo; <kbd>Invio</kbd> ne conferma il titolo, <kbd>Esc</kbd> il suo nome predefinito |
| <kbd>Alt</kbd>+<kbd>O</kbd>, poi <kbd>1</kbd> … <kbd>8</kbd> | La Scacchiera per lo studio | La barra delle sovrapposizioni; ogni sovrapposizione attivata o disattivata |
| <kbd>Alt</kbd>+<kbd>L</kbd> | La Scacchiera per lo studio | Partite simili a questa, al posto delle schede; di nuovo, o Esc: le schede |
| <kbd>Spazio</kbd> | La Scacchiera per lo studio | Riproduce la partita in automatico; di nuovo: la ferma (un video o una lezione accanto alla partita: lo avvia o lo mette in pausa) |
| <kbd>Spazio</kbd>, <kbd>Maiusc</kbd>+<kbd>←</kbd>, <kbd>Maiusc</kbd>+<kbd>→</kbd> | Un video o una lezione accanto alla partita | Avvia o mette in pausa; dieci secondi indietro, avanti |
| <kbd>→</kbd> | Un video sincronizzato con le mosse | Va alla mossa successiva e la segna al tempo del video |
| <kbd>Invio</kbd>, <kbd>Esc</kbd> | Il riquadro di un video da allegare | Lo allega; annulla, o ferma la copia |
| <kbd>Ctrl</kbd>+<kbd>R</kbd> | La Scacchiera per lo studio | Registra una lezione, o continua quella della partita; di nuovo: ferma |
| <kbd>Alt</kbd>+<kbd>←</kbd>, <kbd>Alt</kbd>+<kbd>→</kbd> | Una lezione riprodotta | Il capitolo precedente, il successivo |
| <kbd>Invio</kbd>, <kbd>Esc</kbd> | Il riquadro di una lezione | Apre le impostazioni audio, tiene la registrazione interrotta, rimuove la lezione; chiude, più tardi, annulla |
| <kbd>Esc</kbd> | L'immagine di un commento ingrandita | Torna alle mosse |
| <kbd>↑</kbd> <kbd>↓</kbd>, <kbd>Invio</kbd>, <kbd>Esc</kbd> | Il foglio *Fondi una partita…* | Sceglie una partita; la fonde; torna alle mosse (durante la fusione delle partite: annulla) |
| <kbd>←</kbd> <kbd>→</kbd>, <kbd>F3</kbd>, <kbd>Maiusc</kbd>+<kbd>F3</kbd>, <kbd>Esc</kbd> | Due partite confrontate | Percorre la colonna scelta; la differenza successiva, la precedente; di nuovo A, poi la fine del confronto |
| <kbd>Invio</kbd>, <kbd>Esc</kbd> | Il foglio *Annota con le partite precedenti…* | Scrive tutto; torna alle mosse (durante la lettura delle partite: annulla) |
| <kbd>Spazio</kbd>, <kbd>→</kbd>, <kbd>Esc</kbd> | La presentazione di una lista | Pausa, la partita successiva, fine della presentazione |
| <kbd>Alt</kbd>+<kbd>Invio</kbd> | La tavolozza dei comandi | Un tasto tutto suo per il comando scelto |
| <kbd>Alt</kbd>+<kbd>Q</kbd> | La Scacchiera per lo studio | Perché no? La mossa provata contro quella della partita, o la mossa della partita contro la migliore del resoconto |
| <kbd>Spazio</kbd>, <kbd>Invio</kbd>, <kbd>Alt</kbd>+<kbd>Q</kbd>, <kbd>Esc</kbd> | La visita guidata | «Non lo so», il momento successivo, perché non un'altra mossa, ferma |
| <kbd>Alt</kbd>+<kbd>F</kbd>, <kbd>Alt</kbd>+<kbd>A</kbd>, <kbd>Alt</kbd>+<kbd>X</kbd>, <kbd>Alt</kbd>+<kbd>G</kbd>, <kbd>Alt</kbd>+<kbd>N</kbd>, <kbd>Alt</kbd>+<kbd>Maiusc</kbd>+<kbd>N</kbd> | La Scacchiera per lo studio | Ciò che fanno F, A, X, G, N e Maiusc+N sulla Scacchiera dei motori (qui le lettere servono a digitare mosse) |
| <kbd>↑</kbd> <kbd>↓</kbd>, <kbd>Invio</kbd>, <kbd>*</kbd> | La scheda Albero | Sceglie una mossa, la gioca, la segna nel repertorio attivo |
| <kbd>Alt</kbd>+<kbd>R</kbd> | La Scacchiera per lo studio | Mette la partita in un repertorio, in un pannello sopra le schede |
| <kbd>-</kbd> <kbd>+</kbd>, <kbd>Invio</kbd>, <kbd>Ctrl</kbd>+<kbd>Z</kbd>, <kbd>Esc</kbd> | Il pannello *Al repertorio* | Una mossa in meno o in più; la aggiunge; la ritira; chiude il pannello |
| <kbd>Invio</kbd>, <kbd>Esc</kbd>, frecce | Il foglio *Nuovo repertorio…* | Lo crea, o adotta il repertorio di partenza scelto; torna alla pagina; sceglie un repertorio di partenza |
| <kbd>Ctrl</kbd>+<kbd>Pag↓</kbd>, <kbd>Ctrl</kbd>+<kbd>Pag↑</kbd> | Un repertorio nella pagina Aperture | La scheda successiva, la precedente |
| <kbd>↑</kbd> <kbd>↓</kbd>, <kbd>←</kbd> <kbd>→</kbd>, <kbd>Invio</kbd>, <kbd>I</kbd> | L'albero di un repertorio | Sceglie una riga, chiude o apre il suo ramo, la mostra nella pagina Scacchiera, segna la sua mossa come importante |
| <kbd>Ctrl</kbd>+<kbd>Z</kbd> | La pagina Aperture | Ritira l'ultimo segno di una mossa importante, altrimenti il repertorio appena creato |
| <kbd>Tab</kbd>, poi <kbd>↑</kbd> <kbd>↓</kbd>, <kbd>←</kbd> <kbd>→</kbd>, <kbd>Invio</kbd>, <kbd>Esc</kbd> | *Allena da qui* | I tasti al pannello: il modo, le volte, avvia; i tasti di nuovo all'albero |
| <kbd>Invio</kbd> | La scheda *Allenamento* di un repertorio | Avvia l'allenamento del repertorio mostrato |
| <kbd>↑</kbd> <kbd>↓</kbd>, <kbd>→</kbd> <kbd>←</kbd>, <kbd>Invio</kbd> | Il catalogo delle aperture | Sceglie una famiglia o una variante; apre la famiglia, torna alle famiglie; mostra la variante nella pagina Scacchiera |
| <kbd>Ctrl</kbd>+<kbd>F</kbd>, <kbd>Ctrl</kbd>+<kbd>Z</kbd> | Il catalogo delle aperture | Cerca un nome o delle mosse; toglie le mosse aggiunte al repertorio |
| <kbd>Alt</kbd>+<kbd>H</kbd>, <kbd>Spazio</kbd>, <kbd>Esc</kbd> | Una sessione di allenamento | Il suggerimento successivo, «Non lo so», ferma |
| <kbd>Invio</kbd>, <kbd>Ctrl</kbd>+<kbd>Z</kbd> | Una sessione di allenamento | La posizione successiva, o di nuovo dopo una risposta sbagliata; toglie una mossa aggiunta al repertorio |
| <kbd>Invio</kbd> | La pagina Allenamento | Ripassa tutto; oppure avvia i problemi dopo un clic su una delle loro scelte |
| <kbd>Invio</kbd> | I corsi della pagina Allenamento | Riprende il corso in corso più recente |
| <kbd>Alt</kbd>+<kbd>H</kbd>, <kbd>Esc</kbd> | Una domanda di un corso | Il suggerimento successivo (prima quello dell'autore), ferma |
| <kbd>←</kbd> <kbd>→</kbd>, <kbd>Fine</kbd> | Una domanda di un corso | Percorre le mosse lette prima della domanda; torna alla domanda |
| <kbd>Invio</kbd>, <kbd>←</kbd> <kbd>→</kbd> | La risposta di un corso | La domanda successiva; percorre la variante dell'annotatore mostrata, o la partita |
| <kbd>Invio</kbd>, <kbd>Esc</kbd>, <kbd>Canc</kbd> | Una domanda in scrittura nella notazione | La conserva; lascia la mossa com'era; rimuove la domanda (nessun campo in scrittura) |
| <kbd>Alt</kbd>+<kbd>H</kbd>, <kbd>Spazio</kbd>, <kbd>Esc</kbd> | Una serie di problemi | Il suggerimento successivo, «Non lo so», ferma |
| <kbd>Invio</kbd>, <kbd>→</kbd> | Una serie di problemi | Il problema successivo, o di nuovo dopo una risposta sbagliata; la soluzione una mossa alla volta |
| <kbd>Invio</kbd>, <kbd>Backspace</kbd>, <kbd>Ctrl</kbd>+<kbd>Invio</kbd> | Calcolo, le candidate | Aggiunge la mossa digitata; toglie l'ultima; le candidate sono pronte |
| <kbd>Tab</kbd>, <kbd>Maiusc</kbd>+<kbd>Tab</kbd>, <kbd>↑</kbd> <kbd>↓</kbd> | Calcolo, le linee | La linea successiva, quella precedente; il verdetto alla fine della linea |
| <kbd>Maiusc</kbd> tenuto premuto, <kbd>Ctrl</kbd>+<kbd>Invio</kbd> | Calcolo, le linee | La posizione alla fine della linea attiva (un tocco: 2 secondi); verifica |
| <kbd>Alt</kbd>+<kbd>H</kbd>, <kbd>Esc</kbd> | Calcolo | Il momento, poi l'idea; ferma (mentre il motore verifica: torna alle linee) |
| <kbd>Invio</kbd>, <kbd>←</kbd> <kbd>→</kbd>, <kbd>Inizio</kbd> | Calcolo, il verdetto | Un altro esercizio; percorre la linea mostrata; torna all'esercizio |
| <kbd>Invio</kbd> | La parte Collezioni | Apre la collezione scelta |
| <kbd>Invio</kbd>, <kbd>Esc</kbd> | La pagina di una collezione | Risolve i suoi esercizi (solo i mancati, se scelto); torna alle collezioni |
| <kbd>Invio</kbd>, <kbd>Esc</kbd> | Il pannello *Estrai esercizi…* | Avvia la ricerca in background; chiude il pannello |
| <kbd>Alt</kbd>+<kbd>H</kbd>, <kbd>Spazio</kbd>, <kbd>Esc</kbd> | Un esercizio dei suoi errori | Il suggerimento successivo, «Non lo so», ferma |
| <kbd>Invio</kbd> | Un esercizio dei suoi errori | L'esercizio successivo, o di nuovo dopo una risposta sbagliata |
| <kbd>Invio</kbd>, <kbd>Esc</kbd> | Indovina le mosse | La partita prosegue subito dopo un punteggio; ferma |
| <kbd>Alt</kbd>+<kbd>H</kbd>, <kbd>P</kbd> | Indovina le mosse | Il suggerimento successivo; una pausa per analizzare, di nuovo (o Esc): torna alla domanda |
| <kbd>Invio</kbd>, <kbd>Spazio</kbd> | Indovina le mosse, un tentativo che vale 0 o 1 | Un secondo tentativo; mostra la mossa della partita |
| <kbd>Maiusc</kbd>+<kbd>Alt</kbd>+<kbd>G</kbd> | La Scacchiera che segue una partita in diretta | Indovinare la sua prossima mossa: attiva o disattiva |
| <kbd>↑</kbd> <kbd>↓</kbd>, <kbd>Invio</kbd> | I finali della pagina Allenamento | Sceglie un finale dopo averne cliccato uno; lo gioca |
| <kbd>Ctrl</kbd>+<kbd>Z</kbd>, <kbd>Alt</kbd>+<kbd>H</kbd>, <kbd>Esc</kbd> | Un finale contro le tablebase | Ritira una mossa, il suggerimento successivo (la mossa giusta all'ultimo passo), ferma |
| <kbd>Invio</kbd> | Un finale contro le tablebase | Dopo un errore: la ritira; alla fine: di nuovo, o il successivo |
| <kbd>Invio</kbd>, <kbd>Esc</kbd> | Visione della scacchiera | Avvia, prosegue; ferma |
| <kbd>Invio</kbd> | La pagina Gioca | Gioca una partita contro il motore scelto; scarica Maia-3 o Fairy-Stockfish quando la pagina li propone |
| <kbd>←</kbd> <kbd>→</kbd> | La pagina Gioca, come un umano | Il rating di Maia-3, a passi di 50 |
| <kbd>←</kbd> <kbd>→</kbd>, <kbd>Invio</kbd>, <kbd>Esc</kbd> | Lo storico del suo rating contro i motori | Sceglie una partita conteggiata sul grafico; la apre sulla Scacchiera; torna alla pagina Gioca |
| <kbd>Ctrl</kbd>+<kbd>Z</kbd>, <kbd>Alt</kbd>+<kbd>H</kbd> | Una partita contro un motore | Ritira l'ultima mossa giocata da lei; il suggerimento successivo |
| <kbd>P</kbd> | Una partita contro un motore | La mette in pausa, entrambi gli orologi fermi; di nuovo: la riprende (anche una partita conservata in pausa) |
| <kbd>Alt</kbd>+<kbd>M</kbd> | Una partita contro un motore | Fa muovere subito il motore, mentre cerca |
| <kbd>Invio</kbd> | Una partita contro un motore | Conferma *Abbandona…*; riprende una partita conservata alla chiusura di RookStudio; una volta finita, la esamina (con un obiettivo: gioca di nuovo la posizione; la partita di un torneo: la partita successiva) |
| <kbd>↓</kbd> <kbd>↑</kbd>, <kbd>Invio</kbd> | La fine di una partita che le lascia tattiche | Sceglie una tattica che le ha lasciato; apre la sua posizione sulla Scacchiera |
| <kbd>Esc</kbd>, <kbd>Invio</kbd> | Una mossa trattenuta dall'avviso | Ci ripensi; la giochi comunque |
| <kbd>Esc</kbd> | Una posizione giocata con un obiettivo | Rinuncia all'obiettivo |
| <kbd>Invio</kbd> | La pagina Gioca, un torneo tutto suo | Avvia il torneo proposto; gioca la sua prossima partita (torna alla partita, o la riprende) |
| <kbd>Invio</kbd>, <kbd>Esc</kbd> | La rinuncia a un torneo tutto suo | Rinuncia al torneo; continua a giocare |
| <kbd>Invio</kbd>, <kbd>Esc</kbd> | La pagina Gioca, su Lichess | Accetta la sfida ricevuta, altrimenti cerca una partita; ritira la ricerca o la sfida |
| <kbd>Invio</kbd>, <kbd>Esc</kbd> | Una partita su Lichess | Invia la mossa per corrispondenza in attesa, conferma *Abbandona…*; ritira la mossa in attesa o fatta in anticipo |
| <kbd>Invio</kbd> | La pagina Gioca, i tornei di Lichess | Partecipa all'arena o al torneo svizzero mostrato (la prima volta: va autorizzato su Lichess) |
| <kbd>Alt</kbd>+<kbd>P</kbd> | Ovunque, in un'arena su Lichess | Pausa nell'arena, con gli aiuti di nuovo disponibili; di nuovo: torna nell'arena |
| Una lettera, poi un numero | Le coordinate, *Dov'è…?* | Nomina una casa |
| <kbd>Maiusc</kbd> tenuto premuto, <kbd>F2</kbd> | Alla cieca | I pezzi mostrati per 2 secondi, tre volte a partita; *Dov'è…?* |
| <kbd>N</kbd>, <kbd>n</kbd>, <kbd>-</kbd> | Una linea letta a mente | Il pezzo come lo scrive il FEN (un cavallo bianco, uno nero), o nessuno |
| <kbd>↑</kbd> <kbd>↓</kbd>, <kbd>Invio</kbd> | Una lista di partite | Scorre la lista, apre la partita |
| <kbd>Alt</kbd>+<kbd>1</kbd> … <kbd>Alt</kbd>+<kbd>7</kbd> | La lista di un database | Le schede Partite, Tornei, Giocatori, Annotatori, Fonti, Squadre e Temi |
| <kbd>Ctrl</kbd>+<kbd>T</kbd> | Una lista di partite | Archivia le partite scelte, altrimenti quella sotto il cursore, in un suo tema |
| <kbd>Ctrl</kbd>+<kbd>T</kbd> | La Scacchiera per lo studio | Archivia la partita mostrata, una partita dei suoi database, in un suo tema |
| <kbd>↑</kbd> <kbd>↓</kbd>, <kbd>Invio</kbd>, <kbd>Esc</kbd> | Il riquadro di <kbd>Ctrl</kbd>+<kbd>T</kbd> | Sceglie un tema; vi archivia le partite (in un nuovo tema quando il nome digitato è nuovo); esce |
| <kbd>↑</kbd> <kbd>↓</kbd>, <kbd>Invio</kbd>, <kbd>Ctrl</kbd>+<kbd>F</kbd> | La scheda Temi | Sceglie un tema; apre le sue partite nella lista; cerca con esso |
| <kbd>N</kbd>, <kbd>F2</kbd>, <kbd>Canc</kbd>, <kbd>Ctrl</kbd>+<kbd>Z</kbd> | La scheda Temi, i suoi temi | Un nuovo tema; rinomina quello scelto; lo rimuove (mostrato prima: <kbd>Invio</kbd> rimuove, <kbd>Esc</kbd> lo tiene); lo rimette |
| <kbd>↑</kbd> <kbd>↓</kbd>, <kbd>Invio</kbd>, <kbd>E</kbd>, <kbd>Alt</kbd>+<kbd>↑</kbd> <kbd>Alt</kbd>+<kbd>↓</kbd>, <kbd>Esc</kbd> | I testi di un database, sulla sua scheda | Sceglie un testo; lo legge; lo modifica; lo sposta nella lista; non ne sceglie nessuno |
| <kbd>Ctrl</kbd>+<kbd>Z</kbd> | La scheda di un database | Rimette il testo appena eliminato |
| <kbd>Ctrl</kbd>+<kbd>F</kbd>, <kbd>Invio</kbd>, <kbd>Maiusc</kbd>+<kbd>Invio</kbd>, <kbd>E</kbd>, <kbd>Esc</kbd> | Un testo letto | Vi trova parole; la successiva, la precedente; lo modifica; chiude la ricerca, poi il testo |
| <kbd>Ctrl</kbd>+<kbd>D</kbd>, <kbd>Ctrl</kbd>+<kbd>L</kbd> | Un testo in scrittura | La posizione della Scacchiera come diagramma; un collegamento alla partita scelta nella lista, altrimenti a quella della Scacchiera |
| <kbd>Ctrl</kbd>+<kbd>S</kbd>, <kbd>Ctrl</kbd>+<kbd>Z</kbd>, <kbd>Esc</kbd> | Un testo in scrittura | Lo salva; annulla; esce (con modifiche: chiesto prima, <kbd>Invio</kbd> salva ed esce, <kbd>Esc</kbd> continua a scrivere) |
| <kbd>Ctrl</kbd>+<kbd>F</kbd> | La pagina Database | Il pannello di ricerca |
| <kbd>Esc</kbd> | La pagina Database | Chiude il pannello di ricerca, poi la lista |
| <kbd>Invio</kbd>, <kbd>Esc</kbd>, <kbd>Tab</kbd> | Il foglio delle partite di un evento | Crea le partite (<kbd>Ctrl</kbd>+<kbd>Z</kbd> le ritira finché nessuna ha mosse); lascia il foglio; completa il nome di un giocatore |
| <kbd>Ctrl</kbd>+<kbd>Pag↓</kbd>, <kbd>Ctrl</kbd>+<kbd>Pag↑</kbd> | Il dossier di un giocatore | La scheda successiva, la precedente |
| <kbd>Alt</kbd>+<kbd>1</kbd> … <kbd>Alt</kbd>+<kbd>6</kbd> | Il dossier di un giocatore | Le sue schede: Panoramica, Aperture, Rating e strutture, Stile di gioco, Mosse giocate, Lichess |
| <kbd>Esc</kbd> | Una lista di partite mostrata da un dossier | Torna al dossier |
| <kbd>↑</kbd> <kbd>↓</kbd>, <kbd>D</kbd>, <kbd>Invio</kbd> | Mosse giocate (una tabella incrociata, un rapporto, un dossier) | Sceglie la riga di un giocatore; il suo dossier; avvia l'analisi proposta |
| <kbd>↑</kbd> <kbd>↓</kbd>, <kbd>Invio</kbd>, <kbd>Ctrl</kbd>+<kbd>Z</kbd> | Il dossier di un giocatore | Sceglie tra gli omonimi, conserva la scelta; la annulla |
| <kbd>Esc</kbd> | Il dossier di un giocatore | Torna alla pagina da cui è stato aperto |
| <kbd>↑</kbd> <kbd>↓</kbd>, <kbd>Invio</kbd> | I tornei di un database | Sceglie un torneo, apre la sua tabella incrociata |
| <kbd>M</kbd> | I tornei di un database | I luoghi di gioco, su una mappa al posto della lista; di nuovo: la lista |
| <kbd>Esc</kbd>, <kbd>Ctrl</kbd>+<kbd>Z</kbd> | La tabella incrociata di un torneo | Torna ai tornei; annulla la sua ultima modifica al database |
| <kbd>Alt</kbd>+<kbd>1</kbd>, <kbd>Alt</kbd>+<kbd>2</kbd> | La tabella incrociata di un torneo | Le schede Tabella incrociata e Mosse giocate |
| <kbd>Alt</kbd>+<kbd>1</kbd> … <kbd>Alt</kbd>+<kbd>5</kbd> | La tabella incrociata di un torneo a squadre | Le schede Squadre, Match, Scacchiere, Giocatori e Mosse giocate |
| <kbd>↑</kbd> <kbd>↓</kbd>, <kbd>Pag↑</kbd> <kbd>Pag↓</kbd>, <kbd>Invio</kbd> | Squadre e Match di un torneo a squadre | Sceglie una squadra o una partita; apre la partita |
| <kbd>Alt</kbd>+<kbd>1</kbd> … <kbd>Alt</kbd>+<kbd>3</kbd> | La tabella incrociata di un torneo a eliminazione diretta | Le schede Tabellone, Giocatori e Mosse giocate |
| <kbd>↑</kbd> <kbd>↓</kbd>, <kbd>←</kbd> <kbd>→</kbd>, <kbd>Invio</kbd> | Il tabellone di un torneo a eliminazione diretta | Un match del turno; il match da cui vengono o verso cui vanno i suoi giocatori; la sua prima partita nella pagina Scacchiera |
| <kbd>Invio</kbd> | Una scheda FIDE | Chiede a Lichess il rating del giocatore mese per mese |
| <kbd>↑</kbd> <kbd>↓</kbd>, <kbd>Pag↑</kbd> <kbd>Pag↓</kbd>, <kbd>Inizio</kbd> <kbd>Fine</kbd> | La lista FIDE sfogliata | Scorre i giocatori |
| <kbd>Invio</kbd>, <kbd>D</kbd>, <kbd>Ctrl</kbd>+<kbd>F</kbd>, <kbd>Esc</kbd> | La lista FIDE sfogliata | La scheda FIDE del giocatore; il suo dossier; trova un nome; svuota il nome, poi indietro |
| <kbd>Invio</kbd>, <kbd>Esc</kbd> | L'ECO e l'apertura compilati, la loro anteprima | Scrive nelle intestazioni; esce senza scrivere |
| <kbd>Ctrl</kbd>+<kbd>Pag↓</kbd>, <kbd>Ctrl</kbd>+<kbd>Pag↑</kbd> | Un rapporto sull'apertura | La sezione successiva, la precedente |
| <kbd>↑</kbd> <kbd>↓</kbd>, <kbd>Invio</kbd> | Le mosse di un rapporto sull'apertura | Sceglie una mossa, la gioca nella pagina Scacchiera |
| <kbd>Esc</kbd>, <kbd>Ctrl</kbd>+<kbd>Z</kbd> | Un rapporto sull'apertura | Torna alla posizione; toglie le mosse aggiunte al repertorio |
| <kbd>←</kbd> <kbd>→</kbd>, <kbd>Invio</kbd>, <kbd>Esc</kbd> | Il foglio *Novità* | Il tempo; avvia la ricerca; indietro |
| <kbd>Spazio</kbd>, <kbd>↑</kbd> <kbd>↓</kbd> | Una ricerca di novità | La mette in pausa o la riprende; sceglie un candidato |
| <kbd>Invio</kbd>, <kbd>R</kbd>, <kbd>D</kbd>, <kbd>Ctrl</kbd>+<kbd>Z</kbd> | Una ricerca di novità | Il candidato nella pagina Scacchiera, nel repertorio, cercato più a fondo; lo ritira dal repertorio |
| <kbd>Invio</kbd>, <kbd>Esc</kbd> | Il pannello Esporta | Salva il file (un PDF: lo apre per stamparlo); torna alla pagina |
| <kbd>Ctrl</kbd>+<kbd>P</kbd> | Il pannello Esporta, un PDF | Lo apre nel lettore del sistema, per stamparlo |
| <kbd>Ctrl</kbd>+<kbd>Pag↓</kbd>, <kbd>Ctrl</kbd>+<kbd>Pag↑</kbd> | Il pannello Esporta | Il formato successivo, il precedente |
| <kbd>←</kbd> <kbd>→</kbd> <kbd>Inizio</kbd> <kbd>Fine</kbd>, <kbd>F</kbd> | Una pagina HTML fatta da RookStudio | Scorrono le mosse; ruota la scacchiera |
| <kbd>←</kbd> <kbd>→</kbd> | Lo schermo grande | La partita precedente o successiva |
| <kbd>+</kbd> <kbd>-</kbd> | Lo schermo grande | Testo più grande o più piccolo |
| <kbd>Esc</kbd> | Lo schermo grande | Esce |
| <kbd>Tab</kbd>, frecce, <kbd>Invio</kbd>, <kbd>Spazio</kbd> | Nuovo torneo | Spostano tra righe, elenchi e pulsanti; aprono una riga o un elenco |
| <kbd>Ctrl</kbd>+<kbd>↑</kbd>, <kbd>Ctrl</kbd>+<kbd>↓</kbd> | I partecipanti | Mandano i partecipanti selezionati in cima, in fondo |
| <kbd>Alt</kbd>+<kbd>↑</kbd>, <kbd>Alt</kbd>+<kbd>↓</kbd> | I partecipanti | Li spostano di un posto |
| <kbd>Canc</kbd> | I partecipanti | Li toglie |
| <kbd>Menu</kbd>, <kbd>Maiusc</kbd>+<kbd>F10</kbd> | I partecipanti | Apre il menu del partecipante (le sue impostazioni proprie) |
| <kbd>Ctrl</kbd>+<kbd>F</kbd> | La libreria della configurazione | Va al suo filtro |
| <kbd>Invio</kbd> | La libreria della configurazione | Aggiunge i motori selezionati, o il primo mostrato |
| <kbd>Ctrl</kbd>+<kbd>A</kbd> | La libreria della configurazione | Seleziona tutti i motori mostrati |
| <kbd>Ctrl</kbd>+clic, <kbd>Maiusc</kbd>+clic | Elenchi | Selezionano più elementi |
| <kbd>Canc</kbd> | La pagina Motori | Rimuove il motore selezionato (dopo una conferma) |
| <kbd>↑</kbd> <kbd>↓</kbd>, <kbd>Invio</kbd>, <kbd>←</kbd> <kbd>→</kbd>, <kbd>Backspace</kbd> | L'editor di un libro | Sceglie una mossa, vi entra; lungo la linea; indietro |
| <kbd>M</kbd>, <kbd>N</kbd>, <kbd>Canc</kbd>, un numero poi <kbd>Invio</kbd>, <kbd>+</kbd> | L'editor di un libro | La mossa scelta principale, mai giocata, rimossa con il suo ramo; il suo peso; una mossa da aggiungere |
| <kbd>Ctrl</kbd>+<kbd>S</kbd>, <kbd>Ctrl</kbd>+<kbd>Z</kbd>, <kbd>Esc</kbd> | L'editor di un libro | Scrive il libro; annulla l'ultima modifica; torna ai suoi dettagli |
| <kbd>Invio</kbd> | La scheda di un motore, con il suo bot Lichess pronto | Mette online il bot |
| <kbd>Invio</kbd> | La scheda di un motore, con *Su lichess.org, per l'analisi* aperto | Lo offre a Lichess (la prima volta: va autorizzato su Lichess); *Riprendi* il servizio fermato |
| <kbd>Invio</kbd>, <kbd>Esc</kbd> | Rendere un account un bot Lichess, con il suo nome digitato | Lo rende un bot; annulla |
| <kbd>Invio</kbd>, <kbd>↑</kbd> <kbd>↓</kbd> | La console di un motore | Invia la riga; richiamano le righe precedenti |
| <kbd>Ctrl</kbd>+<kbd>C</kbd> | La modalità headless | Ferma dopo le partite in corso |

### I suoi tasti, e le impostazioni ai valori predefiniti
<!-- en: your-keys-and-settings-back-to-their-defaults 9478624c -->

In una vista per lo studio, **Impostazioni** > *Tasti* elenca i comandi il cui tasto si può cambiare, secondo dove
agiscono (*Ovunque*, *La Scacchiera*, *La lista delle partite*, *Durante la registrazione di una lezione*), con una
ricerca per nome o per tasto. I tasti di *Durante la registrazione di una lezione* prendono il posto di quelli della
Scacchiera mentre si registra una lezione: lì Alt+C inizia un nuovo capitolo, e altrimenti sulla Scacchiera commenta la
mossa. *Cambia* e poi un tasto lo assegna al comando; Esc lo lascia com'era. Un tasto del sistema (copia, incolla,
taglia, seleziona tutto, annulla, ripristina, Esc, Invio, Tab, le frecce) viene rifiutato, e così una lettera o una
cifra da sola per la Scacchiera, dove inizia una mossa digitata: tenga premuto Alt o Ctrl insieme, o scelga un tasto
funzione. Quando il tasto è già di un altro comando, nello stesso luogo od ovunque, la pagina dice di quale prima che
qualcosa cambi: *Toglilo all'altro*, o *Annulla*. *Originale* restituisce a un comando il suo tasto d'origine, *Nessun
tasto* glielo toglie. La tabella qui sopra è quella dei tasti d'origine.

Anche a qualsiasi comando di Ctrl+K si può dare un tasto: *Un tasto per un comando di Ctrl+K…* lo trova da poche
lettere, oppure Alt+Invio in Ctrl+K sul comando scelto; Ctrl+K mostra poi il suo tasto. Un tasto del genere, su una
pagina dove il suo comando non può agire, lo dice in fondo alla finestra. *Copia la lista* mette tutti i tasti negli
appunti, *Salva la lista come pagina…* scrive una pagina da stampare. I tasti sono conservati in `keys.json` nel
profilo.

*Tutte le impostazioni ai valori predefiniti…* in cima a **Impostazioni**, *Aspetto ai valori predefiniti…* e *Tutti
i tasti come in origine…* elencano prima ciò che cambia, da cosa a cosa; nulla cambia prima di *Ripristina*. Motori,
database, viste e tornei non vengono mai toccati. *Rimetti le mie* (o Ctrl+Z nella pagina Impostazioni) ripristina una
volta le sue impostazioni.

## La pagina Home
<!-- en: the-home-page 2d6b4ff4 -->

La pagina **Home** di una vista raccoglie in schede le pagine della vista, a cominciare da ciò che è in corso:

- **L'arena** in cui è da RookStudio, in cima: il nome, la sua posizione e i suoi punti, il tempo rimasto, *Torna
  all'arena* e *Pausa* (Alt+P); un torneo svizzero a cui si è iscritto, il turno (si veda [Arene e tornei
  svizzeri](#arene-e-tornei-svizzeri)).
- **Riprendi da dove era**, quando la vista contiene la Scacchiera: la partita sulla scacchiera alla sua mossa, su una
  piccola scacchiera, da dove viene (il suo database e il suo numero, il suo posto in un filtro, o il suo file), i suoi
  commenti, e se ha modifiche non ancora salvate. *Riprendi* (Invio) vi ritorna (mentre un torneo tutto suo è in
  attesa, Invio porta invece al torneo); Ctrl+Tab elenca le partite recenti.
- Cosa avviare, ciascuno con il suo tasto: *Apri un PGN…* (Ctrl+O), *Incolla una partita o un FEN* (Ctrl+V), *Nuova
  partita* (Ctrl+N), *Importa in un database…*, *Gioca contro un motore* (la pagina Gioca), *Nuovo torneo*: quelli
  delle pagine della vista.
- I tornei in corso, come nella pagina Tornei, quando la vista contiene Tornei.
- **Di recente**: le partite aperte sulla scacchiera; un clic ne riapre una con le sue modifiche.
- **I miei database**: ciascuno con le sue partite e lo stato del suo albero delle aperture, l'importazione in corso,
  *+ Importa…*, e i tornei letti senza copia (si veda [Database](#database)).
- **Contro i motori**: il suo rating contro i motori, da 5 partite conteggiate, accanto ai rating Lichess quando la
  scheda Lichess li mostra, altrimenti da solo; un clic apre il suo storico (si veda [Il suo rating contro i
  motori](#il-suo-rating-contro-i-motori)).
- **Lichess**: l'account, le partite di un giocatore con *Sincronizza*, le nuove partite contate se l'ha scelto, le
  trasmissioni in diretta (si veda [La pagina Lichess](#la-pagina-lichess)).
- **In corso**: una partita su Lichess giocata da RookStudio (*Torna alla partita*) e le sfide ricevute (si veda [Su
  Lichess](#su-lichess)), i tornei tutti suoi in attesa, a che punto è ciascuno, con Invio che porta al primo (si veda
  [Un torneo tutto suo](#un-torneo-tutto-suo)), il suo bot Lichess online e la partita del bot (si veda [Un bot Lichess](#un-bot-lichess)), i
  suoi motori al servizio della scacchiera di analisi di lichess.org (si veda [Il suo motore su
  lichess.org](#il-suo-motore-su-lichessorg)), l'analisi della partita, quella della posizione, un'importazione,
  l'assistente (il suo download, il suo modello caricato, *Scarica dalla memoria*), una serie di problemi, una sessione
  di esercizi, un corso, un esercizio di calcolo, una partita da indovinare, un finale o un esercizio di visione in
  corso, la ricerca di esercizi in un database, e ciò che il ripasso del giorno ha da ripassare, in un unico conteggio,
  che un clic ripassa tutto (si veda [Il ripasso del giorno](#il-ripasso-del-giorno)); sotto, una volta, un livello di
  un traguardo ottenuto oggi (si veda [Traguardi](#traguardi)).

Il pulsante di ricerca in alto, o Ctrl+K, trova un comando, una partita, un database.

## La pagina Tornei
<!-- en: the-tournaments-page 24bc6c3a -->

La pagina **Tornei** è una sala di controllo: prima ciò che è in corso e ciò che ha bisogno di lei, poi il resto.

- **Per iniziare**, finché non viene avviato un primo torneo: i passi dell'[Avvio rapido](#avvio-rapido) (aggiungere
  motori, configurare un torneo, avviarlo), ciascuno con il suo pulsante e spuntato una volta fatto, e *Leggi l'avvio
  rapido*, che lo apre nel pannello della guida. *Nascondi* toglie la scheda.
- **Metti tutto in pausa**, accanto ad *Apri una cartella…* e *Nuovo torneo*, mette in pausa i tornei in corso (non
  inizia nessuna nuova coppia di partite, le partite in corso arrivano alla fine) e trattiene la coda: nessun torneo in
  coda parte prima di **Riprendi tutto**, che li riprende e lascia proseguire la coda, subito se nel frattempo un
  torneo è finito.
- **Core**: i thread hardware della macchina, e quelli occupati dalle partite in corso, il resto libero. Una partita
  occupa i `Threads` del suo motore che ne ha di più, perché i due motori pensano a turno; la barra mostra il nome di
  ogni torneo e il suo conteggio (anche i motori della pagina Scacchiera, la partita del bot Lichess e le richieste dei
  suoi motori su lichess.org), e al passaggio del mouse i dettagli.
- **Da sistemare**, quando c'è qualcosa, ognuno con la sua soluzione a portata di mano: un motore che non parte (si veda
  [Un motore che non parte](#un-motore-che-non-parte): *Riprova*, *Ritira…*, *Sostituisci…*, *Log del motore*); il
  torneo che un errore o un motore ha fermato, con ciò che l'ha fermato, *Apri il motore*, *Apri il log*, *Riprendi*,
  *Apri* e *Nascondi*; un disco troppo pieno per una notte di partite (meno di 1 GB libero, o meno del 2 % di un disco
  sotto i 500 GB), quello della cartella dei tornei o di un torneo in corso, controllato ogni minuto, con *Apri la
  cartella* e *Cambia la cartella dei tornei…* (dove vanno i nuovi tornei, come in **Impostazioni**).
- **In corso**: una scheda per ogni torneo in corso: nome, formato, cadenza e stato, una barra di avanzamento con le
  partite giocate su quelle previste e le partite in corso, quando finisce, e chi è in testa: il primo della classifica
  con il suo rating contro il resto del campo e i suoi punti (un'eliminazione diretta: i giocatori rimasti; un incontro
  a squadre: il punteggio delle squadre e il suo Elo), il motore in vantaggio in un match con il suo Elo e il
  punteggio, o l'LLR di un SPRT con i suoi limiti, poi l'Elo e il punteggio. *Apri* va al suo spazio di lavoro,
  *Pausa* lo mette in pausa. Un torneo che si può riprendere compare invece sotto *Interrotto*, con *Riprendi*. Si veda
  [Più tornei insieme](#più-tornei-insieme) per i pesi e i core di ciascuno.
- **Il suo bot Lichess**, mentre è online: il motore, la partita in corso con *Sulla Scacchiera*, *La sua
  scheda* e *Metti offline*; rifiuta le sfide con *più tardi* finché i tornei hanno bisogno dei core (si veda [Un bot
  Lichess](#un-bot-lichess)).
- **I suoi motori su lichess.org**, mentre servono: ciascuno con il suo stato, *La scheda del motore* e *Ferma il servizio*;
  prendono solo i thread che i tornei lasciano liberi (si veda [Il suo motore su lichess.org](#il-suo-motore-su-lichessorg)).
- **Coda**: i tornei in attesa, ciascuno con la sua durata e quando parte, e quando finisce tutto (si veda [Coda e
  rilancio](#coda-e-rilancio)).
- **Ultimi terminati**: gli ultimi cinque tornei terminati, con il loro risultato: il punteggio di un match, la
  decisione dell'SPRT, il vincitore di un'eliminazione diretta (della sua finale), il punteggio di un incontro a
  squadre, o il primo della classifica con i punti delle sue partite. *Rilancia con…* per un match, *Clona* (si veda
  [Coda e rilancio](#coda-e-rilancio)) e *Apri*.
- **Affidabilità**: i crash o blocchi, le sconfitte per tempo e le mosse illegali delle ultime 24 ore, la memoria
  libera e installata, e i processi dei motori in esecuzione; poi i motori che hanno perso quelle partite, i tre con il
  numero più alto, con *Apri il motore* e *Apri la cartella* (la cartella `logs` del torneo conserva il log del motore
  di ogni partita finita male). Una sconfitta per tempo prima della mossa 20 viene distinta: più spesso è un motore
  configurato male (troppi thread, un hash troppo grande per essere allocato in tempo, una rete caricata a ogni
  partita, un avvio lento) che un problema di gestione del tempo.
- **Tutti i tornei**: tutti i tornei del profilo, dal più recente, con *Apri*, *Clona*, *Cartella* ed *Elimina…*; il
  titolo li ripiega. Il risultato di un torneo terminato compare al passaggio del mouse, sopra il suo stato. *Elimina…*
  dice cosa se ne va (le partite, i risultati e le impostazioni: la cartella del torneo) e la sposta nel cestino del
  sistema, da cui si può ripristinare; quando il cestino non la accetta (un'unità rimovibile o di rete su Windows),
  propone di eliminarla definitivamente. Un torneo in corso, qui o in un altro programma, non viene eliminato.

Anche la tavolozza dei comandi ha queste azioni: *Metti tutto in pausa*, *Riprendi tutto*, *Rilancia … con…* per gli
ultimi match terminati, *Clona …* per il torneo mostrato e gli ultimi terminati, *Apri la cartella dei tornei* e
*Cambia la cartella dei tornei…*.

## Motori
<!-- en: engines 4f15155a -->

La pagina **Motori** è la libreria dei motori: l'elenco a sinistra, la scheda del motore scelto a destra.

### Aggiungere e verificare i motori
<!-- en: adding-and-checking-engines ab788a8b -->

**Aggiungi…** registra un eseguibile UCI. Il motore viene avviato una volta per leggerne il nome, l'autore e le
opzioni. Le opzioni si modificano in una tabella: i valori modificati sono evidenziati, e solo i valori diversi dal
predefinito del motore vengono inviati con `setoption` una sola volta per processo del motore. `Threads` e `Hash` vengono per
primi.

- **Duplica** crea una seconda voce per lo stesso binario, con altre opzioni (un `Hash` diverso, un livello di forza,
  un altro file di rete…). Le voci prendono il nome dall'`id name` UCI quando vengono aggiunte e possono essere
  rinominate.
- **Verifica** avvia il motore, misura quanto rapidamente risponde a `uci` e `isready`, e gli fa giocare una mossa;
  poi esegue i passi di conformità UCI di fastchess (`id name` e `id author`, posizioni da un FEN e con mosse, `go`
  con ogni orologio, righe info con un punteggio intero…), fino al primo che fallisce. Il risultato (✓ o l'errore)
  resta accanto al motore con la sua data, e *Rapporto di conformità UCI* elenca i passi, con ciò che il motore ha
  scritto dopo quello fallito. Un motore a cui si parla in xboard riceve solo la prima parte.
- Per UCI, l'ultimo passo richiede una mossa legale dopo 150 mosse complete. Un `!` segnala versioni, Hash (256
  MB), valori predefiniti o limiti da verificare. In locale vengono segnalate anche le DLL aggiuntive per
  Windows e i processi attivi due secondi dopo `quit`. Gli avvisi non fanno fallire la verifica.
- **Console…** parla con il motore, fuori da qualsiasi torneo: viene avviato con il programma, gli argomenti e la
  cartella di lavoro della libreria, e un motore UCI riceve `uci` e poi i valori delle opzioni della libreria. Le righe
  digitate vengono inviate così come sono (Invio; Su e Giù richiamano quelle precedenti), e il log mostra ogni riga
  con la sua ora, quelle inviate marcate `>` e l'output degli errori `!`. Dei pulsanti inviano i comandi abituali
  (`isready`, `position startpos`, `go depth 10`, `go infinite`, `stop`…; quelli di WinBoard per un motore WinBoard,
  a cui si parla nel suo protocollo a meno che non sia spuntato *Tramite l'adattatore*) e la posizione della pagina
  Scacchiera. *Copia* e *Salva…* conservano il log. La console compare al posto delle impostazioni del motore
  (*Impostazioni* vi torna, lasciando la console aperta); *Chiudi* termina il motore. Mentre un torneo è in corso, ciò
  che il motore cerca toglie core alle sue partite: la console lo dice. Il suo motore non è uno dei processi del
  torneo: la fine di un torneo non lo termina.
- **Test rapido** gioca un breve match contro il motore stesso o un altro: 10 partite da 5 posizioni (una con
  una presa en passant), con lo stesso codice di un torneo, mostrato nel suo spazio di lavoro mentre gioca. Il
  risultato resta accanto al motore: il suo punteggio, le sue sconfitte per tempo, i crash e le mosse
  illegali, e il tempo usato. Le sue PV di matto vengono verificate (vedi *Verifica le PV di matto* in [PGN e
  varie](#pgn-e-varie)). Viene conservato solo l'ultimo test rapido, in `tests/` nel profilo (con i log del
  motore delle sue partite finite male).
- Scegli 10+0.1 (percentuale di tempo usato) o 40 mosse in 20 secondi per periodo (secondi totali). Contro sé
  stesso si contano gli errori e il tempo di entrambe le copie e si mostra il punteggio della prima. **Copia
  rapporto** copia i due risultati datati e i dettagli della verifica. Controlla se ci sono percorsi privati
  prima di condividerlo.

### Una libreria grande
<!-- en: a-large-library d118bc02 -->

- **Gruppi**: etichette libere separate da virgole (`pool A`, `list 40/15`…). L'elenco si può filtrare per gruppo o
  cercare, e un gruppo si può aggiungere a un torneo con un clic. *Note*: qualsiasi cosa da ricordare sul motore.
  *Logo*: un'immagine mostrata accanto al suo nome in *Diretta* e sullo schermo grande quando i loghi sono attivi, e
  sulla pagina web della trasmissione (si veda [Aspetto](#aspetto)).
- **Ricerca e filtri**: ogni ricerca di motori (la libreria, e gli elenchi di motori delle altre pagine) trova un
  nome, il nome che il motore dichiara, il suo autore, il percorso del suo programma o le sue note; il filtro di stato
  mostra i motori che funzionano, che hanno fallito o sono cambiati, mai verificati, che hanno perso il loro
  programma, che parlano WinBoard, o inattivi. Ctrl o Maiusc clic seleziona più motori: *Verifica* (uno dopo l'altro,
  mai mentre un torneo gioca), *Aggiungi a un gruppo…*, *Rimuovi…*. *Altro…* verifica quelli mai verificati
  (*Verifica quelli non verificati*) e rimuove i programmi mancanti. Un'opzione stringa che contiene un file o una
  cartella (`EvalFile`, `SyzygyPath`…) ha un pulsante *…*.
- **Inattivo** (sulla scheda, o dal clic destro per tutti i motori selezionati): il motore resta nella libreria, in
  grigio, ma è escluso dai selettori di motori (configurazione, suite, test rapido, rilancio, aggiunta di un motore a
  un torneo in corso) e da *Verifica quelli non verificati*. Un torneo o una configurazione che lo ha già lo tiene.
- **Usa una GPU** (sulla scheda): un motore a rete che gioca su una scheda grafica, come Lc0. Non giocano insieme più
  motori di questo tipo delle *GPU* di **Impostazioni**, in un torneo e tra tornei (si veda [Più tornei
  insieme](#più-tornei-insieme)); dal prossimo torneo a cui partecipa.
- **Elo di riferimento**: il rating del motore in una lista di cui si fida. Un torneo o la lista Elo possono essere
  ancorati su di esso, e le partite di un torneo lo riportano nei loro tag `WhiteElo` e `BlackElo` (copiato quando il
  motore entra nel torneo). *Importa…* > *Una lista Elo, per l'Elo di riferimento…* lo imposta per molti motori in una
  volta (si veda [Importare motori e rating](#importare-motori-e-rating)).

### Motori popolari
<!-- en: popular-engines 31f079db -->

*Motori popolari…*, accanto ad *Aggiungi…*, elenca i motori più forti i cui autori pubblicano build per Linux, Windows e
macOS su GitHub (Gaia, Stockfish, Triumviratus, Reckless, PlentyChess, pawnocchio, Coda, Cinder, Stormphrax,
Viridithas), e Fairy-Stockfish, che gioca le varianti di Lichess (per Linux e Windows; si veda [Varianti degli
scacchi](#varianti-degli-scacchi)), ciascuno alla sua ultima versione, con il file adatto a questo processore (la più veloce delle sue build
che il processore supporta: AVX2, BMI2, AVX-512, una build fatta per la sua generazione Zen…), la sua dimensione e la
sua licenza. *Aggiungi* lo scarica dalla versione pubblicata dal suo autore, lo verifica con l'hash SHA-256 che GitHub
pubblica (o con quello del catalogo, quando GitHub non ne dà), lo estrae dal suo archivio, lo avvia una volta (`uci`) e lo aggiunge alla libreria, ogni versione in una
cartella tutta sua nella cartella `engines` del profilo; un file che non parte viene sostituito dalla build successiva.
*Annulla* ferma un download, e il tentativo successivo riprende da dove si era fermato. L'elenco viene da un catalogo
tenuto nel repository di RookStudio, riletto una volta al giorno, altrimenti dalla copia propria del programma. Cosa
esce dalla macchina: il catalogo, una richiesta ad api.github.com per motore (conservata un giorno), e il file scelto;
solo mentre la pagina è aperta o si aggiunge un motore.

Sotto i motori, la scheda di Maia-3, l'avversario dal gioco umano (si veda [Un avversario dal gioco
umano](#un-avversario-dal-gioco-umano)): i suoi due modelli, il 5M (21 MB, quello proposto per impostazione predefinita)
e il 23M (92 MB, un po' più vicino ai giocatori, più lento), ciascuno con ciò che offre e *Scarica*, o *Scaricato · in
uso* per il più grande nel suo profilo, *Scaricato* per uno più piccolo; i suoi autori (CSSLab, University of Toronto) e
la sua licenza (AGPL-3.0). Quando una versione precedente ha scaricato le reti di Maia 1, una scheda sotto dice che non
vengono più usate; *Rimuovile…* mostra i loro file e la loro dimensione, e *Spostale nel cestino* le sposta lì.

Un motore aggiunto così segue le sue nuove versioni: vengono cercate una volta al giorno quando si apre la pagina Motori
(o solo quando si apre *Motori popolari…*, in *Impostazioni*), e mostrate sopra l'elenco con *Aggiorna*. La nuova
versione va in una cartella tutta sua e il motore la adotta quando ha risposto a `uci`; *Tieni anche la …* conserva la
versione precedente come motore a sé, per un match tra le due. Un torneo non ancora finito mantiene i file con cui è
iniziato; la versione precedente viene eliminata quando i tornei che la giocano sono finiti (si veda [Le versioni di un
motore](#le-versioni-di-un-motore)).

Dove serve per la prima volta un motore (l'analisi della pagina Scacchiera, le sue domande e il suo resoconto) e la
libreria non ne ha, un riquadro propone Gaia, scaricato con un clic (o Invio) e reso il motore dell'analisi e
dell'assistente; anche gli altri motori popolari e un motore dal disco sono lì a un clic.

### Le versioni di un motore
<!-- en: an-engines-versions 8c733556 -->

Ogni versione di un motore preso da *Motori popolari…* resta in una cartella tutta sua nella cartella `engines` del
profilo. Quando un aggiornamento ha sostituito una versione nella libreria, la sua cartella viene eliminata quando
nessun torneo non ancora finito (in gioco, in pausa o fermato) la gioca: subito se nessuno la gioca, altrimenti alla
fine dell'ultimo, perché RookStudio ricontrolla alla fine di ogni torneo. Lo dice un avviso nell'angolo della finestra:
*Gaia 4.4.3 eliminato: «Gaia di notte» è finito · 118 MB liberati*, con *La scheda del motore*.

Quando il motore ha sul disco più versioni di quella della sua libreria, la sua scheda le elenca sotto *Le sue versioni
sul disco*, ciascuna con il suo stato:

- quella della libreria: quella che usano l'analisi, i nuovi tornei, il bot e il servizio per Lichess;
- una che gioca un torneo non ancora finito, con quel torneo e il punto in cui si trova (*in gioco, partita 212 di
  400*), eliminata alla sua fine quando un aggiornamento l'ha sostituita; *Tieni anche la …* la conserva per sempre,
  come motore a sé;
- una tenuta di proposito (*Tieni anche la …*, qui o nell'aggiornamento), mai eliminata; *Non tenerla più* (un secondo
  clic) toglie il suo motore dalla libreria, e la sua cartella se ne va quando nessun torneo non ancora finito la gioca;
- una rimasta da prima, mai sostituita da un aggiornamento da allora: conservata fino a *Eliminala* (un secondo clic);
- una eliminata che un torneo non ancora finito richiede di nuovo (ripreso da una cartella in cui RookStudio non ha
  guardato): *Scaricala di nuovo* la prende dalla sua versione pubblicata su GitHub, verificata con l'hash che aveva,
  nello stesso posto.

### Avvio dei motori
<!-- en: starting-engines 09d107ba -->

- **La lettura delle opzioni** non blocca mai un avvio. *Riprendi* parte subito: un torneo fa giocare i motori copiati
  nella sua cartella. *Avvia*, la coda e il test rapido attendono solo la lettura di un motore che fanno giocare, letto
  per primo; qualsiasi altra lettura o verifica viene interrotta e rifatta più tardi. Un avvio che attende lo dice sul
  suo pulsante (*In attesa di …*, con *Annulla*), e nel frattempo un altro avvio viene rifiutato. Un avvio attende
  anche una suite di test in corso, e una suite di test non parte mentre è in corso il test rapido o un avvio attende.
  Letture, verifiche e suite di test girano accanto ai tornei, che giocano in processi propri. Un motore in coda può
  essere letto subito dopo dal suo menu.
- *Riavvia il motore a ogni partita* avvia un nuovo processo per ogni partita invece di riutilizzarlo. Altrimenti un
  torneo tiene un processo in attesa per ogni motore che ha ancora partite da giocare, fino a 32 (più due per partita
  in corso), e chiude un motore dopo la sua ultima partita: in un'eliminazione diretta appena perde il suo match, in un
  sistema svizzero quando non ha più partite nell'ultimo turno.
- *Timeout di avvio (s)* (60 per impostazione predefinita) è il tempo concesso a un motore per rispondere `uciok`
  quando parte e `isready` all'inizio di ogni partita; un motore lento ad avviarsi (una grande rete da caricare) ne ha
  bisogno di più. Un motore che non riesce ad avviarsi viene riprovato tre volte, a 10 s di distanza, con lo stesso
  timeout; una pausa trattiene i tentativi, senza consumarli. Poi le sue partite vengono messe da parte e le altre
  proseguono (si veda [Un motore che non parte](#un-motore-che-non-parte)). Un torneo creato dopo copia il timeout nei
  suoi partecipanti.

### Programmi ricompilati
<!-- en: rebuilt-programs 549daa6e -->

- **Programmi spostati o ricompilati**: la libreria ricorda ogni programma (dimensione, data, CRC32). Un programma che
  non c'è più viene marcato **!** con *Individua…*, e un torneo non parte con esso. Un programma che è cambiato (una
  nuova build, o un altro file con lo stesso percorso) ha le sue opzioni rilette automaticamente.
- **Cosa ha cambiato una nuova build**: quando la nuova lettura differisce dalla precedente, il motore viene marcato
  **Δ** e la sua scheda elenca le differenze fino a *Chiudi*: il suo nuovo `id name` (con *Rinominalo* quando il
  motore aveva preso il nome da quello vecchio) e autore, ogni opzione il cui predefinito, i cui limiti o le cui
  scelte sono cambiati (prima e ora), le opzioni nuove e sparite, e il suo valore di ciascuna (il valore di
  un'opzione sparita viene scartato; uno che la nuova build non accetta più è in arancione). Per un'opzione il cui
  predefinito è cambiato, o il cui valore non va più bene, scelga *Tieni il mio valore* (o *Tieni il vecchio
  predefinito* dove non ne aveva uno: gioca come prima) o *Usa il nuovo predefinito*; *Tieni i miei valori* e *Usa i
  nuovi predefiniti* scelgono per tutte. L'avviso se ne va una volta fatta ogni scelta, a meno che non abbia altro da
  dire. Più build prima che sia chiuso danno un solo avviso, rispetto alla lettura precedente alla prima. Anche
  *Fallito o modificato* nel filtro di stato mostra questi motori, e la tavolozza dei comandi ha *Cosa è cambiato*,
  *Tieni i miei valori*, *Usa i nuovi predefiniti* e *Chiudi l'avviso delle modifiche* per ciascuno.
- **I programmi dei tornei**: ogni torneo registra i programmi con cui è stato avviato. Il riepilogo della
  configurazione avvisa di un motore il cui programma è cambiato dal suo ultimo torneo (il più recente della cartella
  dei tornei che ha fatto giocare questo programma), con *Cosa è cambiato* quando la sua scheda ha un avviso.
  Riprendere un torneo con un programma ricompilato o sparito nel frattempo lo segnala nella sua intestazione, con
  *Continua* (l'avviso si chiude) e *Pausa*; il torneo non si ferma da solo.

### Importare motori e rating
<!-- en: importing-engines-and-ratings 63154f3f -->

**Importa…** > *Una lista di motori…* legge la lista di motori di un altro programma: ChessGUI (`ChsGUI_Eng.TXT`, con
le opzioni di `ChsGUI_Cfg.ini` accanto), cutechess e Banksia (`engines.json`), Arena (`ArenaENG.cfg`, nella cartella
di Arena: il programma di ogni motore, gli argomenti, il protocollo e, per i motori UCI, i valori delle opzioni
impostati in Arena) e altre liste in stile INI. Una lista che non dà nessun motore lo dice, con i formati letti e
*Tutti i motori di una cartella…* da provare al suo posto.

*Tutti i motori di una cartella…* prende tutti i programmi trovati in una cartella, e ricorda la cartella: *Aggiorna:
i nuovi motori della cartella* propone poi solo i motori aggiunti da allora. I motori trovati vengono prima elencati,
per togliere la spunta a quelli da escludere; i motori già nella libreria (stesso programma e stessi argomenti)
vengono saltati; le opzioni degli altri vengono lette; vengono importati anche i motori WinBoard.

*Importa…* > *Una lista Elo, per l'Elo di riferimento…* legge una lista Elo, incollata o aperta: la versione di
testo di una lista Elo o la sua pagina web (salvata o copiata), l'output di Ordo (testo o CSV), o un CSV di righe
`name,elo`. Un nome della lista è il motore della libreria con lo stesso nome, o l'unico il cui nome è lo stesso a
parte maiuscole e spazi (come per i giocatori dei file PGN importati, si veda [Classifiche](#classifiche)). L'anteprima
mostra l'Elo di riferimento di ogni motore, vecchio e nuovo, spuntato per essere impostato, e i nomi della lista che
non sono un motore della libreria. I nomi di una lista spesso riportano la loro build (`64-bit 4CPU`): se serve,
rinomina i motori perché corrispondano.

### Motori WinBoard
<!-- en: winboard-engines ff0920db -->

I **motori WinBoard** (protocollo xboard, CECP) giocano come gli altri. Il *Protocollo* di un motore viene
determinato quando viene aggiunto (*Automatico*), o scelto: UCI o WinBoard. fastchess parla solo UCI: un motore
WinBoard viene avviato tramite una traduzione integrata in RookStudio (`rookstudio --wb2uci ENGINE [ARGS]`, che
fastchess avvia al posto del motore), e le sue opzioni, `memory`, `cores` e il percorso Syzygy diventano opzioni UCI.
Guida il motore come fa WinBoard: feature del protocollo 2, o protocollo 1 per i motori che non ne inviano; posizioni
con `setboard`, o modalità edit; mosse in coordinate o SAN; `level`, `time`/`otim`, `st`, `sd`, `nps`; output del
pensiero, abbandono. I motori marcati ↔ nell'elenco sono motori WinBoard.

- Un motore del protocollo 1 senza `setboard` né modalità edit (TSCP, per esempio) può partire solo dalla posizione
  iniziale: dagli le aperture come mosse (un libro PGN), non come posizioni (EPD).
- Chess960 per un motore con la variante `fischerandom`: `variant fischerandom`, posizioni in X-FEN, arrocco come
  `O-O`/`O-O-O`, come le invia WinBoard.
- *Scores from White's side*, tra le opzioni del motore: per i vecchi motori che danno i loro punteggi dal punto di
  vista del Bianco anziché da quello del lato che muove, come chiede il protocollo; i loro punteggi con il Nero
  vengono invertiti.
- Un motore che chiede di essere riavviato per ogni partita (`feature reuse=0`) riceve *Riavvia il motore a ogni
  partita* spuntato quando viene aggiunto.
- `FCG_WB2UCI_LOG=FILE` nell'ambiente scrive in `FILE` ogni riga scambiata con i motori WinBoard.

### Un bot Lichess
<!-- en: a-lichess-bot 5ae494c4 -->

La scheda di un motore ha una riga **Su Lichess, come bot**: *Rendilo un bot Lichess…* prepara il motore a giocare su
Lichess con un account bot, tramite la Bot API di Lichess (dove i motori sono ammessi), accettando le sfide che lei sceglie
mentre RookStudio è aperto. La riga diventa una parte della scheda, che guida attraverso i passi qui sotto.

- **L'account del bot** è un secondo account Lichess, separato dal suo account personale: nuovo, con un nome proprio, e
  senza nessuna partita giocata. RookStudio non crea account: *Crea l'account su lichess.org* apre la pagina di Lichess.
  *Collega l'account del bot…* apre la pagina di Lichess che chiede un solo permesso, *giocare come bot* (`bot:play`):
  acceda lì con l'account del bot, non con quello personale (una finestra privata del browser evita di disconnetterla).
  Oppure incolli un token dell'account del bot creato su lichess.org (*Crea un token su lichess.org* apre la pagina con
  quel permesso spuntato) e *Verificalo*. Il suo account personale resta collegato a parte, per il resto di RookStudio; il
  bot ha il suo token, conservato nel file `lichess-bot.json` del profilo, leggibile solo da lei.
- **Le verifiche**, prima di chiedere qualsiasi cosa che modifichi l'account: il suo nome e quando è stato creato, le
  partite che ha giocato (nessuna), se è già un bot (allora serve così com'è), e che non sia l'account che lei ha collegato.
  Il suo account personale non viene mai conservato (il token che RookStudio ha ottenuto per esso viene revocato subito); né un
  account chiuso, né un token senza il permesso. Un account che ha giocato viene rifiutato, come farebbe Lichess:
  ne crei uno nuovo, non ci giochi nulla, poi lo colleghi (*Collega un altro account…*, *Scollega questo*).
- **Rendilo un bot…** è irreversibile: l'account non gioca mai più come persona, Lichess lo segna BOT, e gioca solo
  sfide (niente lobby, niente tornei tranne le arene aperte ai bot). Il passo lo dice e chiede il nome dell'account:
  *Rendilo un bot* si accende quando il nome digitato è il suo (Esc annulla). Cosa esce dalla macchina: quella
  richiesta, con il token del bot. Un rifiuto viene indicato con le parole di Lichess; senza risposta, non è cambiato
  niente: riprovi.
- **Le sfide che accetta**, sulla scheda: le cadenze (bullet, blitz, rapida, classica, corrispondenza; mai UltraBullet,
  che Lichess non lascia giocare ai bot), le partite classificate o solo amichevoli, persone e bot, una fascia di
  rating per lo sfidante (0: nessun limite), Chess960 quando il motore lo conosce (`UCI_Chess960`), una partita alla
  volta. All'inizio: solo amichevoli, blitz e rapida, perché Lichess chiede ai bot di giocare amichevoli mentre vengono
  provati; le allarghi dopo. Una sfida classificata dal suo account personale viene rifiutata (Lichess vieta le partite
  classificate tra account della stessa persona); una amichevole viene giocata. Le altre sfide vengono rifiutate con
  cortesia, con il motivo che Lichess mostra allo sfidante: *troppo veloce*, *troppo lenta*, *non con questa cadenza*, *solo
  amichevoli*, *solo scacchi standard*, *non questa variante*, *niente bot*, *solo bot*, o *più tardi* mentre gioca,
  va offline, o un torneo ha bisogno dei core.
- **Il suo gioco**: il motore con le sue opzioni della libreria (i suoi `Threads` e `Hash` contati nel budget dei core
  della macchina mentre gioca), un libro Polyglot della libreria giocato finché ha una mossa, le tablebase dei
  tornei (`SyzygyPath`, per un motore che ha l'opzione e nessun percorso proprio), e niente riflessione sul tempo
  dell'avversario. Il suo orologio arriva da Lichess a ogni mossa, meno un margine per la rete (un decimo del tempo che
  gli resta, da 0,2 a 1 secondo); prima che entrambi i lati abbiano mosso, gioca entro il tempo che Lichess concede per
  la prima mossa; per corrispondenza, pensa 15 secondi per mossa. Accetta una patta proposta quando il motore sta
  chiaramente peggio, o non meglio a partita inoltrata, rifiuta il ritiro di una mossa, e rivendica la vittoria quando
  il suo avversario se n'è andato da abbastanza tempo. Le sue parole, dette nella chat dei giocatori all'inizio e alla
  fine, le sceglie lei (vuote: non dice niente). Un motore che non parte o che si ferma abbandona la partita (la annulla
  prima che entrambi i lati abbiano mosso), e la scheda dice perché.
- **Metti online** (Invio) apre il flusso di eventi proprio del bot (Lichess ne tiene uno per token): le sfide arrivano,
  e ricevono subito risposta secondo le sue regole. Online, la scheda mostra la giornata del bot (partite vinte, patte e
  perse, sfide rifiutate), la sua partita su una piccola scacchiera con la valutazione del motore, *Sulla Scacchiera*,
  le sue ultime partite e le sfide rifiutate, *La sua pagina su lichess.org* e **Metti offline**: nessuna nuova sfida,
  la partita in corso prosegue fino alla fine, poi il flusso si chiude. Una partita per corrispondenza aspetta su
  Lichess mentre il bot è offline; torna quando il bot è di nuovo online. Il bot gioca solo mentre RookStudio è aperto:
  chiudere RookStudio durante una delle sue partite in diretta chiede prima (*Resta* · Esc, *Mettilo offline*, *Chiudi
  comunque*), perché la partita sarebbe persa per tempo.
- **La sua partita sulla Scacchiera**: seguita mossa per mossa, con il lato del bot in basso, i rating e gli orologi dei
  giocatori nelle loro strisce, e sopra la colonna la sua scheda: cos'è la partita, a chi tocca, la ricerca del motore
  (la sua valutazione, la profondità e la linea che si aspetta: la sua, poiché gioca lui la partita), *Apri su
  lichess.org*, *Abbandona al suo posto…* (un secondo clic) e *Metti offline*. Le mosse sulla scacchiera sono solo del
  bot. Alla fine, la partita entra nel database *Lichess · il suo nome*, creato se manca.
- **Dove compare**: online, il bot compare dove compare ciò che è in corso: nella pagina Home sotto *In corso*, e nella
  pagina Tornei, con la sua partita, *Sulla Scacchiera*, *La sua scheda* e *Metti offline*.
- **Prima il torneo**: una sfida viene rifiutata con *più tardi* finché un torneo che si gioca su questo computer ha
  bisogno dei core che il motore del bot occuperebbe. Una partita del bot già in corso quando inizia un torneo prosegue
  fino alla fine, con i thread del suo motore contati nel budget dei core come quelli dei motori della pagina
  Scacchiera; nel frattempo non viene accettata nessuna nuova sfida.
- **Fair play**: le partite del bot non sono giocate da lei, e non le tolgono gli aiuti. Durante una partita in diretta
  che lei gioca su Lichess, la ricerca del bot non viene mostrata né sulla sua scheda né sulla Scacchiera (la scheda dice
  perché); le sue partite continuano.
- **Scollega il bot…** (un secondo clic) revoca il suo token su Lichess e lo elimina qui; l'account resta un bot.
- Cosa esce dalla macchina: le mosse del motore, le sue parole nella chat, le sue risposte alle sfide, con il token del
  bot; niente del suo account personale. Il suo profilo (nome, descrizione) si imposta su lichess.org. Le sue scelte e le sue
  ultime partite sono conservate nel file `bot/bot.json` del profilo.

La tavolozza dei comandi ha *Metti online il bot Lichess*, *Metti offline il bot Lichess*, *La partita del bot Lichess
sulla Scacchiera* e *La scheda del bot Lichess*, e nella pagina Motori *Rendi … un bot Lichess…*.

### Il suo motore su lichess.org
<!-- en: your-engine-on-lichessorg 6bee0124 -->

La scheda di un motore ha una riga **Su lichess.org, per l'analisi**: *Offri a Lichess…* offre il motore alla scacchiera
di analisi di lichess.org, tramite l'API dei motori esterni di Lichess. Calcola qui, sulla sua macchina, e le linee del motore
compaiono lì, solo per il suo account, nel menu dei motori della scacchiera di analisi, mentre RookStudio è aperto.
L'API di Lichess per questo è ancora in alfa.

- **Come viene offerto**: il suo nome su Lichess (da 3 a 200 caratteri; *Gaia 4.4.4 (RookStudio)* per impostazione
  predefinita), la macchina (questo computer, o una macchina remota di Impostazioni > Macchine in cui il motore ha il
  suo percorso, via SSH, con i propri thread), i thread al massimo (Lichess ne chiede da 1 a quel numero per ogni
  richiesta) e la memoria al massimo. Lichess usa un motore del genere in modalità Chess960 (`UCI_Chess960`) per ogni
  partita: un motore che non la ha non può essere offerto, e la sua riga lo dice al posto di *Offri a Lichess…*.
- **La prima volta**, Lichess chiede due permessi in più, `engine:read` ed `engine:write` (per registrare un motore per
  il suo account, leggerlo, ritirarlo): *Autorizza su Lichess…* (Invio) apre la pagina di Lichess; il suo account resta
  collegato, e il token che sostituisce viene revocato. Senza un account collegato, la scheda lo dice, con *Collega
  l'account…*.
- **Poi, senza chiedere nient'altro**, RookStudio registra il motore con il suo account (una richiesta, con il suo
  token) e un segreto generato qui, che Lichess non mostra mai più; RookStudio lo conserva nel file
  `lichess-engines.json` del profilo, leggibile solo da lei, e non lo mostra né lo scrive mai nei log. Poi aspetta
  lavoro su engine.lichess.ovh con quel solo segreto, senza il suo token: un'attesa lunga, rinnovata finché il servizio
  è attivo. Quando la sua scacchiera di analisi chiede, arriva una richiesta con la posizione (una posizione di
  partenza e delle mosse), i thread, la memoria, da 1 a 5 linee e un tempo, una profondità o dei nodi: il motore viene
  impostato (la modalità Chess960, `UCI_AnalyseMode` quando ce l'ha, le sue opzioni della libreria), e le sue linee
  (profondità, multipv, punteggio, nodi, tempo, pv) vanno a Lichess man mano che le trova, poi la sua mossa migliore.
  Quando passa oltre, Lichess chiude la richiesta, e il motore si ferma.
- **In servizio**, la scheda mostra la richiesta a cui sta rispondendo (le sue linee, i thread, la memoria, la
  profondità e la velocità), le richieste e i minuti di analisi di oggi, la posizione richiesta con la mossa migliore
  del motore, *Apri la scacchiera di analisi di Lichess* e **Ferma il servizio**. La pagina Lichess elenca i motori
  offerti (*I suoi motori su lichess.org*); la pagina Home (sotto *In corso*) e la pagina Tornei mostrano quelli in
  servizio, e la barra dei core i loro thread.
- **Prima il torneo**: il servizio prende solo i thread che i tornei in corso sulla sua macchina lasciano liberi (i
  core delle Impostazioni), dando la precedenza anche alla partita del bot Lichess (si veda [Un bot
  Lichess](#un-bot-lichess)); se non ne resta nessuno, si mette in pausa e lo dice, con le richieste di Lichess in
  attesa. Una richiesta in corso quando un torneo ha bisogno dei suoi thread viene fermata lì.
- **Fair play**: durante una sua partita in diretta su Lichess, il servizio si mette in pausa fino alla fine della
  partita (le richieste restano senza risposta), poi riprende da solo. Le posizioni delle sue partite per
  corrispondenza non vengono mai analizzate: una richiesta su una di esse, su una linea che vi passa o una mossa prima
  (confrontata per i pezzi e il lato al tratto, come fa il blocco del [Fair play](#fair-play)) riceve una risposta
  vuota. Lichess stesso offre un motore esterno solo sulle sue pagine di analisi, mai durante una partita.
- **Ferma il servizio**: RookStudio non aspetta più lavoro; il motore resta registrato su Lichess, senza rispondere;
  *Riprendi* (Invio) lo rimette in servizio. *Cambia…* lo registra di nuovo con un altro nome, un'altra macchina o
  altri limiti. **Ritira da Lichess** elimina la registrazione (una richiesta), e il suo segreto non viene più usato;
  *Offri a Lichess…* la rifà. Chiuso RookStudio, il motore resta nell'elenco di Lichess senza rispondere; al prossimo
  avvio, il servizio riprende se era in servizio quando lei ha chiuso il programma.
- **Quando qualcosa va storto**: se Lichess rifiuta il segreto (401: la registrazione è stata ritirata su lichess.org,
  o il segreto è cambiato) il servizio si ferma, con *Registra di nuovo (un nuovo segreto)*; una risposta di Lichess
  che RookStudio non sa leggere (l'API è in alfa) lo ferma piuttosto che rispondere in modo sbagliato, e lo dice, con
  *Vedi se una versione di RookStudio si adegua*; offline, il servizio aspetta la rete e riprende da solo (dopo troppe
  richieste, il minuto di Lichess).
- Cosa esce dalla macchina: alla registrazione, il nome, i limiti e il segreto, con il suo token; poi le linee del
  motore per le posizioni che Lichess invia. Quelle posizioni vengono dal suo browser, tramite Lichess, che vede le
  linee. Nient'altro della sua macchina.

La tavolozza dei comandi ha *Offri … a lichess.org…* nella pagina Motori, *Ferma il servizio di … su lichess.org* e
*Riprendi il servizio di … su lichess.org*.

## Libri
<!-- en: books 7b74b24e -->

**Aggiungi…** registra un libro di aperture (EPD, PGN o Polyglot `.bin`) con un nome e una descrizione; per un libro
PGN il numero di semimosse tenute e *Varianti come linee a sé* (si veda [Aperture](#aperture)), per un libro Polyglot la
profondità fino a cui vengono seguite le sue linee. La
sezione *Aperture* della configurazione propone poi i libri della libreria per nome, con il loro numero di aperture
(si può comunque scegliere qualsiasi altro file). *Rimuovi* toglie un libro dalla libreria e lascia stare il file. Un
libro Polyglot della libreria si può modificare a mano, e può imparare dalle sue partite (si veda [Modificare un libro,
e un libro che impara](#modificare-un-libro-e-un-libro-che-impara)).

### Verificare un libro
<!-- en: checking-a-book 8d3b230e -->

Il libro scelto viene letto in background, con i lettori propri di fastchess (così le sue aperture sono esattamente
quelle che gioca un torneo), e verificato:

- **posizioni illegali**: non un re per colore, pedoni sulla prima o sull'ultima traversa, il lato che non muove sotto
  scacco;
- **duplicati**: la stessa posizione di un'apertura precedente, anche per trasposizione;
- **colori invertiti**: un'apertura precedente con i colori scambiati (un libro pensato per essere giocato due volte,
  a colori invertiti, non ha bisogno di entrambe);
- **partite già finite**: nessuna mossa legale, o materiale insufficiente per dare matto.

fastchess esclude da un torneo le aperture la cui posizione non si può giocare (una riga FEN o EPD senza re o comunque
malformata, un re che potrebbe essere catturato, una partita PGN il cui tag FEN non è valido), con un avviso per
libro; qui vengono contate come posizioni illegali. Una partita PGN le cui mosse smettono di essere lette (una mossa
malformata o ambigua) tiene le mosse precedenti. Le righe di un libro PGN che iniziano con `%` (righe di escape, che
lo standard PGN rende commenti; i libri AVT ne hanno alcune) vengono ignorate, anche dai tornei, e la pagina Libri le
conta (*righe che iniziano con %, ignorate*). Un libro PGN letto senza le sue varianti conta quelle che un torneo non
giocherebbe (*varianti non giocate*, e in quante partite); con *Varianti come linee a sé*, fanno parte delle sue
aperture, e sono controllate come le altre.

Le sue aperture sono elencate sotto, tutte o solo quelle con un problema, ricercabili per parte di un FEN o per mosse
(un libro PGN mostra le sue mosse in SAN); un clic mostra la posizione su una scacchiera. *Usalo per il prossimo
torneo* lo mette nella configurazione (con le sue varianti come linee a sé se spuntato, e Chess960 per un libro
Chess960). *Salva una copia ripulita…* scrive un
libro EPD senza le posizioni illegali, i duplicati e le partite finite (e, se spuntato, le posizioni a colori
invertiti), e lo aggiunge alla libreria. *Esegui come suite di test…* apre un libro EPD in **Suite**.

### Creare libri
<!-- en: creating-books b9c072ab -->

**Crea…** scrive libri per la libreria (anche nella tavolozza dei comandi):

- *Genera un libro Chess324*: il Chess324 di Larry Kaufman. I re e le torri restano sulle loro case abituali, quindi
  l'arrocco è quello abituale; la donna, gli alfieri e i cavalli di ogni parte sono mescolati sulle altre case della
  sua prima traversa (le colonne b, c, d, f e g), gli alfieri su case di colore opposto. Questo fa 18 disposizioni per
  parte, quella del Bianco e quella del Nero scelte indipendentemente: *Tutte le 324 posizioni*, o *Solo le 18
  simmetriche*, in cui i pezzi del Nero stanno sulle stesse colonne di quelli del Bianco. Sono posizioni normali,
  scritte in un file EPD (proposto accanto ai libri della libreria, o in `books/` nel profilo) e giocate da qualsiasi
  motore, senza Chess960.
- *Costruisci un libro Polyglot…*: un libro Polyglot (`.bin`) dalle partite di un file PGN, come fa `make-book` di
  Polyglot, con la conversione che trasforma i libri PGN dei partecipanti in libri Polyglot. Il suo modulo, al posto
  dei dettagli del libro, prende il file PGN (il libro PGN scelto nell'elenco, se c'è), la **profondità** (le
  semimosse di ogni partita che entrano nel libro), le **partite minime** di cui una mossa ha bisogno nella sua
  posizione per essere tenuta (`-min-game` di Polyglot; le altre vengono escluse perché giocate troppo raramente), i
  **pesi**, *per punti* (i punti della parte che ha giocato la mossa: una vittoria 2, una patta 1, una sconfitta 0,
  come conta Polyglot; le partite senza risultato vengono escluse, e così una mossa le cui partite sono state tutte
  perse) o *per numero* (il numero di partite che la giocano), e, se spuntato, un **Elo**: contano solo le mosse di un
  giocatore con almeno quel rating, secondo il tag `WhiteElo` o `BlackElo` della partita (un giocatore senza rating
  viene escluso). *Costruisci…* chiede dove scrivere il libro (accanto al file PGN per impostazione predefinita), poi
  legge le partite in background, con il suo avanzamento e *Annulla*, accanto al modulo e in fondo all'elenco; il
  libro, ordinato per chiave come vuole il formato, viene poi aggiunto alla libreria, con le sue opzioni nella
  descrizione. La console dice quante partite vi sono entrate, quante ne hanno escluse le opzioni e quante non si sono
  potute leggere.

### Libri dalle aperture denominate
<!-- en: books-from-the-named-openings df5656f9 -->

*Dalle aperture denominate di Lichess…*, in **Crea…**, genera un libro di posizioni di partenza dalla tabella delle
aperture denominate di Lichess, già inclusa nel programma (chess-openings, CC0): non viene scaricato niente. Il suo
modulo, al posto dei dettagli del libro, prende le **famiglie** (A aperture di fianco, B partite semiaperte, C partite
aperte, D partite chiuse, E difese indiane), le **lunghezze** delle linee tenute, in semimosse (da 8 a 16 all'inizio),
*Una posizione per variante denominata* (più linee condividono uno stesso nome) e il **numero** di posizioni,
distribuite in modo uniforme sui codici ECO quando ce ne sono di più. Dice quante posizioni e aperture conterrebbe;
*Crea il libro…* chiede dove scrivere il file EPD, ogni posizione con il suo numero di mossa (`hmvc`, `fmvn`) e la sua
apertura come `c0`, e lo aggiunge alla libreria.

### Libri dalle posizioni valutate
<!-- en: books-from-the-evaluated-positions 82dd002c -->

*Dalle posizioni valutate di Lichess…*, in **Crea…**, genera un libro delle posizioni che i giocatori di Lichess avevano
analizzato: quelle delle linee delle aperture denominate e a una mossa da esse, ciascuna con la sua valutazione e la
sua profondità. Vengono dal database delle valutazioni di Lichess (CC0, 22,5 GB e 418 milioni di posizioni): la
sua dimensione viene chiesta a database.lichess.org e indicata prima di scaricare qualsiasi cosa; *Scarica e leggi* lo
legge mentre arriva, e conserva solo le posizioni trovate (qualche megabyte, nel profilo), non il file. *Leggi un file
già scaricato…* legge invece un `lichess_db_eval.jsonl.zst` dal disco. Dalla macchina non esce nient'altro che la
richiesta del file. La lettura mostra quanto è stato letto e conservato; *Annulla*, un'interruzione di rete o la
chiusura del programma conservano ciò che è stato letto, e *Continua* riprende da lì (un file cambiato sul server nel
frattempo viene riletto dall'inizio).

Una volta letto, il modulo prende la **valutazione** tenuta, per il Bianco (da +0.30 a +0.80 all'inizio), la
**profondità** minima (30), le **semimosse** dall'inizio (da 8 a 16), *Una posizione per variante denominata* (prima
quella sulla linea della variante, poi la valutazione più profonda, poi la più vicina al centro dell'intervallo di
valutazione) e il **numero** di posizioni, distribuite in modo uniforme sui codici ECO quando ce ne sono di più. Dice
quante posizioni e aperture conterrebbe e la loro valutazione media; *Crea il libro…* scrive il file EPD, ogni
posizione con il suo numero di mossa, la sua valutazione per il lato al tratto e la sua profondità (`ce`, `acd`) e la
sua apertura (`c0`), e lo aggiunge alla libreria. *Rileggi* rilegge il database per le sue valutazioni più recenti.

### Modificare un libro, e un libro che impara
<!-- en: editing-a-book-and-a-book-that-learns 85b7e316 -->

Un libro Polyglot della libreria si può modificare a mano. *Modifica…*, nei suoi dettagli, apre
**Libri › NAME › Modifica** al loro posto (anche Ctrl+K *Modifica il libro…*, per il libro scelto nella libreria, o per
il libro che mostra la scheda Albero della Scacchiera, alla sua posizione; il tasto destro sul nome di un libro tra le
fonti della scheda Albero ha anche *Modifica questo libro…*).

A sinistra, una scacchiera mostra la posizione, e sotto di essa la linea che vi porta: ← e → si spostano lungo la linea,
Backspace torna indietro, un clic su una mossa va lì. Una mossa giocata sulla scacchiera porta alla posizione dopo di
essa, e viene aggiunta al libro quando il libro non la contiene.

*Le mosse del libro qui* elenca le mosse della posizione, comprese quelle che non pesano niente:

- **Peso**: quanto spesso un motore gioca la mossa rispetto alle altre (altri programmi la chiamano priorità o valore
  della mossa), da 0 a 65.535. Un clic su di esso, o delle cifre digitate mentre la sua mossa è scelta, poi Invio, gli
  danno un nuovo peso.
- **Quota**: la quota del suo peso su quello della posizione, cioè quanto spesso un motore la estrae.
- **Partite**: le partite dei suoi database con un albero delle aperture che la giocano, come le conta la scheda Albero.
- **Principale** (M) dà alla mossa il doppio del peso della successiva, così che un motore la giochi più spesso.
  **Mai** (N) lo porta a 0: un motore non la gioca più, e resta nel libro come riferimento.
- **+ una mossa**, sotto la lista (il tasto + porta lì), aggiunge una mossa digitata in SAN, con il peso più basso tra
  le altre mosse della posizione.

↑ e ↓ scelgono una mossa, Invio vi entra, Canc rimuove il suo ramo, Esc torna ai dettagli del libro.

Sotto la lista:

- *+ La linea della Scacchiera* aggiunge ogni mossa della partita della Scacchiera che manca al libro, per entrambe le
  parti, ciascuna con il peso più basso tra le altre mosse della sua posizione (1 quando non ne ha).
- *Rimuovi questo ramo* rimuove la mossa scelta e ogni posizione raggiunta solo attraverso di essa. Una posizione che
  un'altra linea del libro raggiunge resta.
- *Sfoltisci…* apre un foglio: le mosse che pesano meno di un numero, o giocate in meno partite dei suoi database di un
  numero, se ne vanno con ogni posizione raggiunta solo attraverso di esse. Le mosse impostate a Mai restano: sono
  tenute apposta. *Conta cosa rimuove* dice quante voci e posizioni se ne andrebbero prima che *Sfoltisci* lo faccia.
- *Fondi…* apre un foglio: le partite di un file PGN o di uno dei suoi database, fino a una profondità, le mosse giocate
  da abbastanza partite, pesate per numero o per punti come le pesa *Costruisci un libro Polyglot…*; oppure un altro
  libro Polyglot della libreria. Una mossa presente in entrambi i libri pesa la somma dei suoi due pesi (al massimo
  65.535); le altre arrivano con il proprio. *Conta cosa aggiunge* dice quante mosse aggiunge e ripesa prima che
  *Fondi* lo faccia.

Niente viene scritto subito. Ogni modifica aspetta nella lista delle modifiche da scrivere, sotto i pulsanti; Ctrl+Z
(*Annulla l'ultima*) ritira l'ultima, uno sfoltimento o una fusione per intero. Ctrl+S (*Scrivi il libro*) scrive il
libro con esse; il libro com'era viene conservato accanto, come `NAME.bin.1`, e *Torna alla versione precedente* lo
rimette al suo posto (quello che ha sostituito viene allora conservato a sua volta come `NAME.bin.1`). Le modifiche non
scritte aspettano finché RookStudio è in esecuzione: uscire dall'editor le conserva, e la libreria segna il libro con
una matita. Un libro usato da un torneo in corso, come libro proprio di un partecipante o come sue aperture, o dalla
partita contro il motore nella pagina Gioca, non viene scritto mentre giocano: Ctrl+S lo dice, e il libro viene scritto
appena finiscono.

**Un libro che impara.** Se spuntato (*Impara dalle sue partite*, nei dettagli del libro e accanto all'editor), un libro
Polyglot impara dalle partite che gioca come libro proprio di un partecipante a un torneo o come aperture del motore
nella pagina Gioca; altri programmi lo chiamano libro ad apprendimento. Dopo ogni partita, ogni mossa che ha giocato
perde il 10 % del suo peso per una sconfitta e il 2 % per una patta, e guadagna il 5 % per una vittoria; una mossa non
scende mai sotto 1, e una mossa impostata a Mai resta a 0. Un peso piccolo conserva la sua frazione, così che impari
anch'esso. Ciò che ha imparato viene conservato a parte dal libro, nel profilo (`book-learning/`), e giocato al posto
dei pesi propri del libro ovunque RookStudio lo giochi: il file del libro stesso non viene mai riscritto
dall'apprendimento. L'editor mostra il peso appreso nella colonna *Peso*, quello proprio del libro nel suo tooltip, ed
elenca ciò che ha imparato mossa per mossa («4.Nf3: 165 → 150, 3 sconfitte»), prima i cambiamenti più grandi. Un peso
cambiato a mano sostituisce ciò che è stato imparato di quella mossa. *Dimentica ciò che ha imparato* restituisce al
libro i suoi pesi propri; Ctrl+Z lo annulla finché la pagina è aperta.

Un torneo impara con i libri che erano spuntati quando è stato creato. Un libro lasciato non spuntato, il libro di un
test rapido e le aperture di un torneo restano come sono; un torneo giocato su un'altra macchina non insegna niente al
libro. Niente esce dalla macchina.

I libri CTG restano in sola lettura: *Per i motori: crea un libro Polyglot…*, nei loro dettagli, dà una copia Polyglot
che si può modificare.

### Libri CTG
<!-- en: ctg-books 38d39a96 -->

**Aggiungi…** accetta anche un libro in formato CTG: un `.ctg` con accanto
il suo `.ctb` e il suo `.cto`, scegliendo uno qualsiasi dei tre. Viene solo letto, mai scritto. La sua pagina dice
quante posizioni e mosse contiene, e quante mosse il suo autore ha segnato in verde (da giocare) e in rosso (da
evitare). Per ogni posizione il libro ha le sue mosse, ciascuna con il suo simbolo (!, ?, !?, unica mossa…), il suo
colore, la valutazione della posizione a cui porta e le partite che la sostengono: quante, come sono finite, l'Elo dei
giocatori.

*Aprilo nell'albero* lo mostra nella scheda *Albero* della pagina Scacchiera, tra le fonti: le mosse della posizione
mostrata con le loro partite, il punteggio, l'Elo medio dei giocatori che le hanno giocate e la performance, e una
colonna *Libro* con il loro colore e simbolo. Le mosse verdi vengono per prime; quelle rosse restano nell'elenco, in
grigio. Gli anni e le partite di riferimento vengono dai database, non dal libro.

fastchess non legge i libri CTG. *Per i motori: crea un libro Polyglot…* scrive una copia Polyglot (`.bin`) e la
aggiunge alla libreria, per le *Aperture* della configurazione e i libri propri dei partecipanti: le sue mosse rosse
vengono escluse, e ogni mossa pesa i punti fatti dalle sue partite (due una vittoria, uno una patta), il doppio per una
mossa verde; una mossa che non ha fatto punti viene esclusa. *Verifica il libro* segue le sue linee dalla posizione
iniziale e dice quante posizioni ha raggiunto tra quelle che il libro contiene, e se qualche mossa non si è potuta
leggere. Niente esce dalla macchina.

## Scacchiera
<!-- en: board 0bbd00c9 -->

La pagina Scacchiera mostra una partita o una posizione, di qualsiasi provenienza: **A** su qualsiasi scacchiera del
programma (una partita del mosaico della scheda *Diretta* o quella seguita, la scacchiera della scheda *Partite*, della
scheda *Aperture*, di un'apertura di un libro) apre qui la sua posizione e la analizza; nella pagina Scacchiera, A avvia
e ferma l'analisi. *Torna al torneo* (o *Indietro*) riporta alla pagina da cui si è arrivati. La sua scacchiera può
essere disegnata in 3D: si veda [La scacchiera 3D](#la-scacchiera-3d).

La scacchiera è a sinistra, con i giocatori sopra e sotto di essa; a destra, dall'alto, l'analisi, le mosse (con la
tabella delle mosse, il resoconto della partita e le partite del file in schede) e il grafico della partita. Il
sottotitolo della pagina dice di che partita si tratta: il suo evento e il suo turno, il suo risultato, la sua cadenza,
il suo codice ECO e la sua apertura, e come è finita.

Una mossa si gioca sulla scacchiera con il mouse: un clic sul pezzo e poi uno sulla sua casa, oppure il pezzo trascinato
fin lì. Mentre viene trascinato, segue il puntatore e la casa in cui atterrerebbe è colorata; lasciato altrove, torna
indietro, ancora preso, per essere mosso con un clic. Sulla scacchiera 3D un fantasma traslucido del pezzo segue il
puntatore, sospeso sopra la scacchiera e passando dietro i pezzi davanti a lui, mentre l'immagine resta com'è; il pezzo
stesso si muove quando viene lasciato.

### Aprire, incollare e impostare una posizione
<!-- en: opening-pasting-and-setting-up-a-position 75b3ca00 -->

- **Apri un PGN…** legge qualsiasi file PGN (un file si può anche trascinare sulla finestra), in background con una
  barra di avanzamento: un file di milioni di partite richiede pochi secondi, e le sue partite sono elencate in una
  scheda accanto alle mosse, filtrate da ciò che viene digitato (ogni parola trovata nei giocatori, nell'evento, nel
  luogo, nella data, nel turno, nell'apertura, nel codice ECO o nel risultato). Un clic mostra una partita. Le
  valutazioni delle sue mosse disegnano il grafico: vengono letti i commenti di cutechess e fastchess
  (`{+0.35/18 1.2s}`) e il `[%eval 0.35]` di lichess e ChessBase (dal punto di vista del Bianco, `#-3` per un matto),
  e anche gli orologi di `[%clk 0:01:23]`. Le sue varianti vengono conservate (si veda [Varianti](#varianti)). Una
  partita il cui tag FEN non si può giocare viene rifiutata, e le mosse di una partita si fermano alla prima che non
  si può leggere.
- **Incolla** (Ctrl+V sulla pagina) legge gli appunti: un FEN, o i quattro campi di una riga EPD; un PGN di una o più
  partite (elencate come quelle di un file); un elenco di mosse dalla posizione iniziale, in SAN con o senza numeri
  (`1. e4 e5 2. Nf3`) o in UCI (`e2e4 e7e5`). Una posizione che non si può giocare viene rifiutata con il motivo (un re
  mancante, un pedone sulla prima traversa, il lato che non muove sotto scacco). Diritti di arrocco il cui re o la cui
  torre non sono sulla loro casa abituale, o scritti come colonne (`HAha`), ne fanno una posizione Chess960. Si può
  trascinare anche un file `.fen` o `.epd`.
- **Modifica la posizione** imposta una posizione sulla scacchiera: un clic mette il pezzo scelto (un secondo clic lo
  toglie), un clic destro lo toglie; il lato che muove, il numero della mossa, i diritti di arrocco (proposti solo
  quando il re e la torre sono dove devono essere), la casa en passant (solo dietro un pedone che ha appena avanzato di
  due case) e Chess960. Il FEN sotto segue la scacchiera, e un FEN digitato lì la imposta. *Fatto* viene proposto
  appena la posizione si può giocare, e la mette sulla scacchiera.
- **Una partita di una variante** (il suo tag `Variant` è una delle sette di Lichess), o un FEN che solo una variante
  scrive, si apre secondo le sue regole in una vista per lo studio: si veda [Varianti degli
  scacchi](#varianti-degli-scacchi).
- *Copia PGN* (a destra delle schede delle mosse) copia la partita mostrata, con i suoi tag, le sue mosse (i punteggi
  dei motori come commenti quando li ha) e le sue varianti. Ctrl+S, o *Salva la partita in PGN…* nella tavolozza dei
  comandi, scrive lo stesso in un file. I commenti, i simboli ($1 o !?), le frecce e le case colorate, gli orologi e le
  valutazioni di un file PGN aperto vengono conservati, e riscritti come sono stati letti.
- **La scacchiera**: i pulsanti sotto di essa e ← → Inizio Fine scorrono le mosse, e F (o l'ultimo pulsante) la ruota;
  un clic su un pezzo e su una casa gioca una mossa (un pedone che promuove chiede il suo pezzo). *Copia FEN* copia la
  posizione.

### I giocatori
<!-- en: the-players 1f4f551f -->

Sopra e sotto la scacchiera, quando la partita ha dei giocatori: il nome di ciascuno, la valutazione della sua ultima
mossa data dal suo motore (il punteggio del Bianco e la profondità, in un'etichetta), la mossa che ha giocato e il
tempo che ha impiegato, oppure *al tratto*, e a destra il suo orologio dopo la sua ultima mossa, incorniciato mentre ha
il tratto. Gli orologi sono quelli dei `[%clk]` delle mosse quando la partita li ha; altrimenti vengono ricostruiti dal
suo tag `TimeControl` (`300+2`, `10+0.1`: secondi e incremento) e dal tempo di ogni mossa, senza che le mosse di libro
ne consumino.

### Analisi
<!-- en: the-analysis 84f8b79a -->

Un motore della libreria analizza la posizione mostrata e segue la scacchiera (la partita di una variante, con un
motore che conosce la variante: si veda [Varianti degli scacchi](#varianti-degli-scacchi)). La scheda mostra il suo
motore, poi un pulsante con i suoi *Threads*, *Hash* (0: quello del motore) e *Linee* (MultiPV), che un clic apre: le
impostazioni proprie dell'analisi, conservate per la volta successiva, che non cambiano né il motore della libreria né
alcun torneo (gli altri valori delle opzioni della libreria vengono inviati come li invia una partita). A destra, i
thread che la pagina Scacchiera usa su quelli della macchina, nel colore di avviso mentre un torneo è in corso (il suo
tooltip dice quanti thread prendono le partite del torneo: l'analisi compete con esse). Nello spazio Motori, la scheda
inizia con *Analizza* (A); nello spazio Scacchi, questo pulsante è tra gli strumenti della pagina.

La ricerca si presenta in riquadri (profondità e seldepth, nodi, velocità, tempo, accessi alle tablebase, quanto è
pieno l'hash), le probabilità di vittoria, patta e sconfitta quando il motore le dà (`UCI_ShowWDL`), e ogni linea: il
suo punteggio (del Bianco, il migliore messo in risalto), la sua profondità e le sue mosse su due righe, con le figurine
(si veda [Aspetto](#aspetto)). Passare il mouse su una mossa di una linea mostra sulla scacchiera, incorniciata, la
posizione dopo di essa; un clic gioca la linea fino a quella mossa. La prima mossa di ogni linea è disegnata come una
freccia, la migliore più scura (**Impostazioni** > *Aspetto* > *Le frecce dell'analisi nella pagina Scacchiera* le
toglie; le linee mostrano comunque le mosse).

**Minaccia** (X) fa analizzare a un altro processo del motore la posizione con il tratto passato: la mossa migliore
dell'avversario, se muovesse di nuovo, disegnata come una freccia rossa e scritta sotto le linee (nessuna mentre il
lato che muove è sotto scacco).

L'analisi attende mentre è mostrata un'altra pagina, e prosegue quando si torna alla pagina Scacchiera; *Ferma
l'analisi* (o A) la ferma, e un punto sul pulsante *Scacchiera* della barra indica quando è in corso. Il suo motore non
è uno dei processi del torneo: la fine di un torneo non lo termina. Fermata l'analisi, il suo motore resta avviato per
la ricerca successiva, con la sua tabella hash (e la memoria GPU di un motore a rete neurale): il pulsante di accensione
accanto al motore, *Scarica dalla memoria il motore* (anche nella tavolozza dei comandi), lo termina, insieme a quello
della minaccia.

### Analizzare una partita intera
<!-- en: analysing-a-whole-game 1d1efe43 -->

**Analizza la partita** (G, nell'intestazione del grafico; nello spazio Scacchi, anche negli strumenti della pagina)
fa analizzare al motore dell'analisi (i suoi thread e il suo hash, una linea) ogni posizione della partita in
background, prima per 20 ms ciascuna, poi di nuovo quattro volte più a lungo a ogni passaggio (80 ms, 0.3 s, 1.3 s, 5
s…), fino al tempo scelto con la freccia accanto al pulsante o nella tavolozza dei comandi (0.3 s, 1.3 s, 5 s, 20 s
per posizione, o *fino all'arresto*): il grafico compare in un secondo o due e si affina a ogni passaggio. Le
posizioni vanno dall'ultima alla prima, così l'hash del motore conserva ciò che viene dopo una posizione (misurato:
circa il 16 % più vicino alle ricerche lunghe che dalla prima all'ultima, a parità di tempo), con la posizione sulla
scacchiera per prima. L'intestazione del grafico indica il passaggio, il tempo per posizione e l'avanzamento, e una
sottile fascia sotto la sua striscia dei tempi ciò che ha ricevuto ogni posizione; *Ferma* (o G) la ferma.

Ogni mossa è giudicata dalle probabilità di vittoria che chi l'ha giocata ha perso, secondo i punteggi dell'analisi
prima e dopo di essa (la misura di lichess: 50 % a 0.00, circa 59 % a +1.00): 10 punti persi sono un'imprecisione
(`?!`), 20 un errore (`?`), 30 uno svarione (`??`), segnati dopo la mossa, sul grafico e sulla scacchiera; la mossa che
il motore avrebbe giocato non viene mai segnata. Una mossa è giudicata sull'ultimo passaggio completo; un segno che
l'ultimo passaggio ha cambiato resta vuoto finché il successivo non lo conferma. N e Maiusc+N (o i pulsanti accanto
alla navigazione) vanno alla mossa segnata successiva e a quella precedente.

Ogni passaggio completo viene conservato con la partita (in `analyses/` nel profilo): la stessa partita, riaperta da
qualsiasi punto, lo mostra subito, e G riprende dai passaggi fatti. L'analisi gira su un thread proprio con un proprio
processo del motore, i suoi thread contati nel budget dei core; l'analisi della scacchiera (A) la mette in pausa, e
quando A analizza una posizione della partita più a lungo del passaggio, il suo valore prende il posto di quello della
posizione.

**Più analisi**: *+ Motore* nella legenda del grafico fa analizzare la partita anche a un altro motore della libreria,
altrettanto a lungo a ogni passaggio. Ogni analisi ha il suo colore sul grafico e sulla scacchiera (la sua mossa
migliore come freccia mentre l'analisi della scacchiera è ferma), la sua riga in *Questa mossa* e le sue precisioni nel
resoconto. Procedono insieme passaggio per passaggio, tutte allo stesso tempo quando i core lo permettono, una dopo
l'altra altrimenti. Un'analisi giudica le mosse (la prima; un clic destro su un'altra nella legenda ne fa il giudice, o
la rimuove); un segno è vuoto quando le analisi non giudicano tutte la mossa allo stesso modo. Le probabilità di
vittoria confrontano i motori meglio dei centipedoni, che differiscono da un motore all'altro: prendono il WDL di ogni
motore quando ne dà uno.

### Il grafico della partita
<!-- en: the-game-graph 14e02bad -->

Sotto le mosse, il grafico della partita, lo stesso che in *Diretta* e in *Partite*:

- **Valutazione**: l'analisi che giudica come un'area bianca e nera (il vantaggio del Bianco sopra la linea, quello del
  Nero sotto), ogni motore che ha giocato come una curva del suo colore alle sue mosse, le altre analisi come curve
  tratteggiate; le mosse segnate sulla curva; i valori oltre ±6 disegnati lungo il bordo nel colore di avviso. Senza
  un'analisi, l'area è la media delle valutazioni dei due motori.
- Le mosse di libro a strisce, le fasi sotto l'asse (l'apertura; il mediogioco dalla prima posizione con al massimo 10
  pezzi oltre ai re e ai pedoni, o meno di 4 su una traversa di fondo; il finale da al massimo 6, come lichess divide
  una partita), la zona che le tablebase conoscono colorata, i numeri delle mosse lungo il fondo.
- Sotto l'asse, il tempo di ogni mossa: quello del Bianco verso l'alto, quello del Nero verso il basso.

Le sue schede: *Probabilità di vittoria* (dal WDL quando i motori lo danno, con la formula di lichess altrimenti),
*V/P/S* (le quote riportate dai motori, le vittorie del Bianco in basso), *Tempo* (con il tempo di decisione),
*Profondità* (con la seldepth), *Nodi*, *Velocità*, *Accessi alle tablebase*, *Accordo* (quanto distano le valutazioni
dei due giocatori, ogni mossa rispetto a quella prima, e quelle delle analisi in ogni posizione) e *Accordo delle PV*
(quante semimosse della PV di un motore ripetono ciò che quella dell'altro aveva previsto); quelle per cui la partita
non ha valori sono escluse, e quelle che non ci stanno vanno nel menu `⋯`. Passando il mouse si vedono la mossa e ciò
che ha detto ogni motore; un clic o un trascinamento va alla mossa. Un clic su una curva nella legenda la nasconde o la
mostra; la freccia a destra chiude il grafico.

### Questa mossa
<!-- en: this-move 41d426ac -->

Sotto le mosse, sulla mossa mostrata: ciò che ha detto il motore che l'ha giocata (il suo punteggio, profondità e
seldepth, tempo, nodi, velocità, accessi alle tablebase, come li ha il PGN), la linea che si aspettava dopo di essa, il
verdetto di ogni analisi (la quota delle probabilità di vittoria persa, il giudizio, la mossa migliore e il suo
punteggio), e con le tablebase il risultato dopo la mossa e se la mossa ha mantenuto quello di prima. *Mostra* posa una
linea sulla scacchiera senza toccare la partita: la posizione dopo di essa, la scacchiera incorniciata, con scritto
sopra di che cosa si tratta. ← → Inizio Fine e i pulsanti sotto la scacchiera percorrono allora la linea; Esc, un
clic sulla scacchiera o su una mossa della partita riporta la partita. Sulla
scacchiera, il giudizio della mossa è un distintivo sulla sua casa, e la risposta che il suo motore si aspettava una
freccia tratteggiata.

### Varianti
<!-- en: variations 9c7bf428 -->

Una mossa giocata sulla scacchiera dove la partita è andata diversamente apre una variante: la partita resta com'era,
con le sue analisi e il suo grafico. Le mosse mostrano le varianti tra parentesi dopo la mossa che sostituiscono,
annidate e numerate; un clic su una mossa porta lì, e *Torna alla partita* riporta alla posizione da cui parte la
variante. Un clic destro su una mossa di una variante la promuove (diventa la linea da cui parte, le cui mosse dopo di
essa diventano la variante), la elimina con quelle che partono da essa, o la copia. *Copia PGN* scrive le varianti, e
quelle di un file PGN aperto vengono lette, annidate a qualsiasi profondità, con i loro commenti e simboli (una mossa
che non si può giocare termina solo la sua variante). Il grafico, le analisi e i giudizi sono quelli della partita; su
una variante, il grafico segna dove essa lascia la partita. Sulla Scacchiera per lo studio ogni variante inizia su una
riga propria, nel colore della sua profondità, e si comprime (si veda [Gli strumenti
dell'annotatore](#gli-strumenti-dellannotatore)). Altre partite possono diventare varianti di questa, o essere lette
accanto a essa: si veda [Fondere e confrontare partite](#fondere-e-confrontare-partite).

### Le mosse, la tabella e il resoconto
<!-- en: the-moves-the-table-and-the-review 7880f8d8 -->

**Mosse** scrive la partita come testo continuo: figurine (si veda [Aspetto](#aspetto)), le mosse di libro in grigio e la
fine del libro segnata, i giudizi a colori, la mossa attuale incorniciata; passando il mouse su una mossa si vedono ciò
che ha detto il suo motore e il suo giudizio. **Tabella** elenca ogni mossa con il punteggio del suo motore (del
Bianco), la profondità e il tempo, una barra per il tempo, le mosse segnate colorate.

**Resoconto**, una volta analizzata la partita: per ciascun lato la sua precisione (quella di lichess: quella di ogni
mossa dalle probabilità di vittoria che ha perso, le mosse dei momenti critici pesano di più), le sue imprecisioni,
errori e svarioni, la sua perdita media in centipedoni, la quota delle sue mosse che anche l'analisi giocherebbe, la
profondità e il tempo medi del suo motore; la sua precisione nell'apertura, nel mediogioco e nel finale; con più
analisi, le precisioni che dà ciascuna. Poi i momenti chiave, ognuno a un clic di distanza: la svolta (la mossa che ha
perso di più, con la mossa migliore), gli altri errori e svarioni, dove i due motori sono stati in disaccordo di 1.5
pedoni o più per due mosse di fila, l'inizio del finale e quello delle tablebase. *Chi l'ha visto per primo* indica,
per la svolta, a quale mossa ogni motore che ha giocato e ogni analisi ha dato per la prima volta un pedone o più al
lato che guadagna. *Copia il PGN con l'analisi* scrive la partita con la valutazione di ogni posizione (`[%eval]`), i
giudizi come NAG e, dopo una mossa segnata, la linea che l'analisi preferiva; *Copia come BBCode* dà il resoconto per
un forum.

### Le tablebase nella pagina Scacchiera
<!-- en: tablebases-on-the-board-page 721b71dd -->

Con le cartelle Syzygy della configurazione (*Aggiudicazione* > tablebase), la pagina Scacchiera interroga ogni
posizione della partita: il grafico colora la zona che le tabelle conoscono, *Questa mossa* indica il risultato dopo la
mossa e se la mossa ha mantenuto quello di prima o lo ha rovinato, e il resoconto segna dove subentrano le tabelle. Ogni
posizione è interrogata come se fosse appena stata giocata una cattura o una mossa di pedone, il che è esatto tranne
dove la regola delle 50 mosse è vicina. Le tabelle sono quelle del processo del programma: non vengono interrogate
mentre un torneo vi gioca.

### Giocare una partita da una posizione
<!-- en: playing-a-game-from-a-position 8e660482 -->

**Gioca una partita…** gioca una partita dalla posizione sulla scacchiera tra due motori della libreria, o tra lei e uno
di essi (si veda *Umano* più sotto) (*Bianco* e *Nero*, `<->` li scambia con i loro orologi), con un orologio per ciascuno
(minuti e un incremento in secondi; *Lo stesso per entrambi*, o uno ciascuno per un handicap di tempo), e, se spuntata,
una seconda partita a colori invertiti. I motori vengono avviati con i valori delle opzioni della libreria, un motore
WinBoard tramite l'adattatore. La scacchiera segue la partita mentre viene giocata (tornare indietro smette di seguirla
finché non se ne raggiunge di nuovo la fine, o si clicca *Torna alla mossa attuale*), con gli orologi, la ricerca del
lato che muove e *Ferma*, che termina la partita senza risultato. Una partita finisce per matto, stallo, materiale
insufficiente, regola delle 50 mosse, triplice ripetizione, mossa illegale, un motore che si ferma, o sconfitta per
tempo (all'orologio sono concessi 0.1 s perché la mossa arrivi). Ogni partita viene aggiunta, quando finisce, a un file
PGN in `games/` nel profilo (con il nome della data e dei motori, con un tag `Termination`), che *Apri le partite*
elenca sulla scacchiera.

Le partite sono giocate dal client per motori proprio di RookStudio, al di fuori di qualsiasi torneo: si svolgono
mentre ne gioca uno, senza toccarlo. I loro thread (il maggiore tra quelli dei due motori, perché giocano a turno)
contano nel budget dei core; quando le partite dei tornei in corso e l'analisi riempiono già la macchina, la scheda lo
dice e propone *Gioca comunque* invece di *Gioca*. L'analisi si ferma quando inizia una partita, perché competerebbe
con i suoi motori.

Per più di due partite, **Un torneo da questa posizione…**, nella stessa scheda, fa della posizione le aperture
del prossimo torneo: le mosse che vi portano vengono scritte in un libro PGN in `books/` nel profilo, e la pagina Nuovo
torneo si apre con esso in *Aperture*, in ordine, e i due motori della scheda come A e B di un match. Ogni apertura
viene giocata due volte, a colori invertiti, tante volte quante dice il numero di partite del torneo. Quando dalla
posizione si giocano mosse nella partita e nelle sue varianti (le mosse candidate di uno studio, giocate sulla
scacchiera o lette da un PGN), **Un torneo delle sue N mosse…** dà a ognuna un'apertura a sé: ogni candidata viene
giocata tanto quanto le altre, e la scheda *Aperture* del torneo dà i risultati di ognuna. La palette dei comandi
offre entrambi.

**Umano**, primo negli elenchi *Bianco* e *Nero*, è lei: gioca quel lato in prima persona; le sue mosse si fanno sulla
scacchiera con il mouse, su quella piatta come su quella 3D (un pedone che raggiunge l'ultima traversa chiede il suo
pezzo). La scacchiera si gira per mettere il suo lato in basso a ogni partita (*Ruota* continua a girarla), accetta i
suoi pezzi solo quando tocca a lei (la scheda mostra *Tocca a lei*), e un clic mentre guarda una mossa precedente la
riporta alla partita. Il suo orologio scorre come quello di un motore, sconfitta per tempo compresa: si conceda più tempo
del motore togliendo la spunta a *Lo stesso per entrambi*. Mentre gioca, ciò che pensa il motore viene tenuto da parte
(la sua valutazione, la profondità e la variante, quindi anche la barra di valutazione e la curva del grafico); la
partita finita li ha, pronta per *Analizza la partita*. *Abbandona la partita* la chiude in qualsiasi momento, vinta dal
motore; con una seconda partita, questa segue, con il suo colore invertito. Le sue partite vengono salvate con il suo
nome utente, e solo il motore conta nel budget dei core. Non si può ritirare una mossa, e il motore gioca a piena forza
a meno che la sua scheda non ne imposti una minore (`UCI_LimitStrength` e `UCI_Elo`, o `Skill Level`, se li ha).

In una vista per lo studio, la scheda porta anche alla pagina Gioca: una sua partita contro un motore alla forza che
sceglie, con le aperture del motore, un handicap, mosse ritirate e suggerimenti, e gli aiuti nascosti fino alla fine (si
veda [La pagina Gioca](#la-pagina-gioca)).

### La Scacchiera per lo studio
<!-- en: the-study-board 165eb3bd -->

In una vista la cui Scacchiera è *Per lo studio* (si veda [Viste](#viste)), la pagina Scacchiera è dove si leggono e si
scrivono le partite. La scacchiera è a sinistra; a destra, la striscia della partita, poi sei schede, da Alt+1 ad
Alt+6:

- **Notazione**: la riga del titolo della partita e le sue intestazioni (si veda [Intestazioni](#intestazioni)), poi le
  mosse, i loro commenti, simboli e varianti, scritti direttamente (si veda [Notazione](#notazione)); la tabella delle
  mosse e il resoconto sono in schede proprie (si veda [Il resoconto di una partita](#il-resoconto-di-una-partita));
- **Analisi**: fino a quattro motori affiancati (si veda [Più motori affiancati](#più-motori-affiancati)), e il cloud e
  le tablebase di Lichess quando li ha scelti (si veda [Online per l'analisi](#online-per-lanalisi)), con il grafico
  della partita;
- **Albero**: le mosse giocate dalla posizione nei suoi database, nei suoi libri e su Lichess (si veda [La scheda
  Albero](#la-scheda-albero));
- **Riferimenti**: le partite più forti della posizione (si veda [Partite di riferimento](#partite-di-riferimento));
- **Domande**: l'assistente (si veda [Domande](#domande));
- **Finali**: cosa dicono le tablebase della posizione, quando restano sette pezzi o meno (si veda [La scheda
  Finali](#la-scheda-finali)).

La striscia sopra le schede dice da dove viene la partita e cosa ne è stato: *Salva* (Ctrl+S) con il suo stato
(*Modificata: 2 modifiche*, poi *Salvata in «Mega»*), il posto della partita nella lista da cui viene, con
la partita precedente e la successiva (Ctrl+← e Ctrl+→), e *Recenti* (si veda [Le partite recenti e la
lista](#le-partite-recenti-e-la-lista)). Con la libreria vuota, le schede Analisi, Domande e Resoconto propongono di
scaricare Gaia con un clic. *Esporta…*, sotto la scacchiera, trasforma la partita in una pagina da rigiocare, un
diagramma, una GIF animata o un PDF; <kbd>Ctrl</kbd>+<kbd>Maiusc</kbd>+<kbd>C</kbd> copia il diagramma della posizione
(si veda [Esportare e stampare](#esportare-e-stampare)).

Una mossa si può digitare oltre che giocare: la sua prima lettera apre un campo sopra le schede, che propone le mosse
legali che iniziano così, nelle lettere dei pezzi della lingua dell'interfaccia: K Q R B N in inglese e in cinese,
R D T F C in francese, K D T L S in tedesco, R D T A C in spagnolo e in italiano, R D T B C in portoghese brasiliano,
Кр Ф Л С К in russo. Anche le lettere inglesi vengono sempre lette: `Ng` propone le stesse mosse del tedesco `Sg`. Una
lettera con due significati propone entrambi: in francese, spagnolo, italiano e portoghese, R dà prima le mosse del re,
poi quelle della torre, segnate *torre (inglese)*; in russo, К dà le mosse del cavallo e quelle del re, Кр solo quelle
del re. Le case in cui vanno le mosse proposte sono segnate da un punto sulla scacchiera, con la freccia della prima
disegnata: ↑ e ↓ ne scelgono un'altra, Invio gioca quella scelta, un clic gioca una qualsiasi di esse, e `0-0` è anche
l'arrocco. Lo stesso campo accetta le mosse degli esercizi della pagina Allenamento (i problemi, i suoi errori,
indovinare le mosse, i finali) e delle partite della pagina Gioca. L'interfaccia scrive le mosse con le stesse lettere
(la notazione quando *Figurine nella notazione* è disattivato, le linee dei motori, il resoconto); il PGN mantiene la
SAN inglese, come la leggono tutti i programmi, e i commenti dell'assistente mantengono le lettere della propria lingua.
Le lettere della Scacchiera dei motori passano allora sotto Alt: Alt+F ruota la scacchiera, Alt+A avvia o ferma
l'analisi, Alt+X mostra la minaccia, Alt+G analizza la partita, Alt+N e Alt+Maiusc+N vanno alla mossa successiva e alla
precedente segnate dall'analisi.

### Più motori affiancati
<!-- en: several-engines-side-by-side 43f5e1fe -->

Nella scheda Analisi della Scacchiera per lo studio, fino a quattro motori della libreria analizzano insieme la
posizione, ciascuno in una scheda: il suo colore e il suo nome, la sua valutazione (dal punto di vista del Bianco), la
profondità e la seldepth, la velocità e i thread, la linea migliore, e le altre linee raccolte in una sola (un clic le
espande). Passando il mouse su una mossa di una linea, la scacchiera mostra la posizione dopo di essa; un clic gioca la
linea fino a quella mossa. **+ Un motore** elenca i motori della libreria, con quelli dell'analisi spuntati (↑ ↓ ne
scelgono uno, Invio lo aggiunge), e *Scarica un motore…*, i motori popolari della pagina Motori; un motore aggiunto
inizia subito a cercare. Alt+A, o *Analizza*, li avvia e li ferma tutti, e i motori vengono conservati per la volta
successiva.

Sulla scacchiera, la mossa migliore di ogni motore è una freccia del suo colore: blu scuro, arancione chiaro, verde
acqua e grigio, dal primo motore al quarto, distinti anche per luminosità. I motori che giocano la stessa mossa
condividono una freccia, del colore del primo di loro, con il loro numero accanto alla sua origine. La riga in cima
alla scheda dice la stessa cosa a parole: quali motori concordano, su quale mossa, e quanto distano le loro valutazioni
(*7…Be7 per Stockfish e Gaia · 7…Qb6 per Leela · le loro valutazioni distanti al più 0.11*), o il matto che vede un
motore; nessun colore va distinto. Con un solo motore, le frecce sono quelle delle sue linee, come sulla Scacchiera dei
motori.

**Thread**: l'analisi ha un solo numero di thread, impostato dal chip in alto (*24 / 32 thread*), diviso in parti
uguali tra i suoi motori. Il menu di un motore (`…`) ne imposta le linee, l'hash e, a mano, i thread, che la
ripartizione degli altri lascia allora da parte. Un motore che cerca su una scheda grafica (*Usa una GPU* spuntato
nella libreria, o un motore come Lc0 la cui opzione *Backend* indica un backend GPU) tiene i propri thread, e la
ripartizione non li conta. Un torneo in corso su questo computer tiene i suoi core: l'analisi prende al massimo ciò che
lasciano le sue partite, e il chip dice quanti ne occupano. Queste impostazioni sono proprie dell'analisi: né il motore
della libreria né un torneo le vedono.

**Il primo motore** è quello dell'analisi: lo usano il resoconto della partita (Alt+G), la minaccia (Alt+X, o il menu
del primo motore), le domande e i commenti dell'assistente. Un motore trascinato per il nome su un altro ne prende il
posto, e in cima diventa il primo; *Rendilo il primo* nel suo menu fa lo stesso. Quando la partita ha un'analisi del
nuovo primo motore, è quell'analisi a giudicare le mosse e a disegnare la curva del grafico della partita. Le
valutazioni di ogni motore sulle posizioni della partita che ha cercato compaiono sul grafico come una linea sottile
del suo colore (*analisi in diretta*), quelle del primo motore come la curva finché la partita non ha un'analisi.

Mentre una delle sue partite si gioca su Lichess, ogni motore si ferma subito, e la Scacchiera per lo studio non
mostra nessuna delle loro frecce (si veda [Fair play](#fair-play)). *Scarica dalla memoria i motori dell'analisi*, nel
menu di un motore o nella tavolozza dei comandi, ne termina i processi. Ogni gesto della scheda è nella tavolozza dei
comandi (Ctrl+K): un motore aggiunto, reso il primo o rimosso, le sue impostazioni, i thread dell'analisi.

### Un motore fissato su una posizione, la mossa successiva, ogni mossa
<!-- en: an-engine-kept-on-a-position-the-next-move-every-move fa85c1b2 -->

Ogni scheda di motore nella scheda Analisi della Scacchiera per lo studio ha altri tre gesti. **Fissa qui** (Alt+P per
il primo motore) lascia il motore sulla posizione mostrata mentre lei scorre la partita: la sua scheda dice dov'è
(*Fissato: dopo 7…Cfd7, muove il Bianco · la scacchiera è altrove*), le sue linee restano quelle di quella posizione, e
**Ritorna** riporta lì la scacchiera, dove il motore segue di nuovo la scacchiera; gli altri motori seguono la
scacchiera. Mentre lei è in un'arena Lichess, Alt+P resta la pausa dell'arena.

**Senza questa mossa**, sotto la linea migliore, esclude quella mossa dalla ricerca del motore (il *searchmoves* UCI):
la sua scheda mostra la mossa successiva e la sua linea, e quanto è dietro la migliore. Si possono escludere più mosse di
fila; ognuna torna dal suo chip (*senza 8.h4 ×*). Una ricerca con mosse escluse non è il valore della posizione: la barra
di valutazione, i verdetti dei motori, il grafico e le analisi conservate la lasciano da parte.

**Ogni mossa** (Alt+E) cerca tutte le mosse legali insieme, un quarto di secondo ciascuna (da 3 a 20 secondi), poi torna
alle linee dell'analisi. Lascia una tabella delle mosse, la migliore per prima, ciascuna con la sua valutazione (dal
punto di vista del Bianco) e ciò che fa: una cattura, uno scacco, l'arrocco, una minaccia che crea (*minaccia 9.Axh7+*),
un pezzo che mette in presa (*mette il cavallo in presa (8…Axg5)*) o la risposta che la confuta. Un clic gioca una
mossa. Alt+E di nuovo chiude la tabella.

**Copia le linee** mette negli appunti le linee del motore, con il motore, la profondità e il FEN, nelle lettere dei
pezzi dell'interfaccia; *Copia le linee in inglese*, nel menu del motore, per un forum letto ovunque. Ogni gesto è anche
in Ctrl+K.

### Quanto è tagliente una posizione
<!-- en: how-sharp-a-position-is 306d629e -->

Accanto alle linee di ogni motore, una parola dice quanto la posizione è difficile da giocare per il lato al tratto:
**tranquilla** (reggono quattro mosse o più, la valutazione è ferma), **tecnica** (ne reggono due o tre), **tagliente**
(ne regge una sola, o la valutazione si sposta di 0,75 o più da una profondità alla successiva), **molto tagliente**
(entrambe le cose). Una mossa regge quando resta entro 0,50 dalla migliore, mantiene una valutazione vincente o mantiene
il verdetto delle tablebase. Le parole che seguono dicono quante mosse sono state contate e quali: le linee mostrate (ne
servono almeno tre per contarle), o tutte le mosse legali una volta che *Ogni mossa* le ha valutate.

### Mosse pratiche
<!-- en: practical-moves f40649fa -->

Sotto i motori, *Contro un umano da 1500, rapida* (il livello e la cadenza conservati da una volta all'altra) cerca la
mossa pratica: tra le mosse che il primo motore mette entro 0,3 pedoni dalla sua migliore (o, quando le tablebase
conoscono la posizione, quelle che mantengono il loro verdetto), quella che rende di più contro un giocatore di quel
livello, nelle partite di quel livello. Con un account Lichess collegato, le partite sono quelle dell'esploratore di
Lichess nella fascia di rating e alla cadenza del livello (*Lichess 1400–1600, rapida*); senza, quelle dei suoi database
i cui giocatori hanno un rating medio nella fascia del livello, qualunque sia la loro cadenza. Il punteggio di una mossa
conta da 200 partite al livello in su; fuori dalle partite note, la mossa pratica è quella che lascia all'avversario
meno buone risposte, secondo il motore: un motore tutto suo, su un thread, cerca le risposte di ogni candidata, e la
tabella dice quante tengono (*2 di 31*). Mai una mossa perdente.

La tabella dà ogni candidata, la sua valutazione secondo il motore (dal punto di vista del Bianco), il suo punteggio
contro quel livello e le sue partite lì, con la migliore del motore segnata *migliore* e la mossa pratica *pratica*;
una volta che Maia-3 è nel suo profilo, una colonna *Giocata a 1500* dà la quota dei giocatori del rating della pagina
Gioca che giocherebbero ogni candidata (*46 %*: il 46 % dei giocatori da 1500 la giocherebbe;
si veda [Un avversario dal gioco umano](#un-avversario-dal-gioco-umano)), a parte Chess960. Sulla scacchiera, la mossa
pratica è la freccia blu, la migliore del motore quella grigia. Una frase riassume,
attenendosi ai numeri: *La mossa pratica: 4.Cg5 — a 0.13 dalla migliore del motore, e 58 % atteso a questo livello.*
Quando le partite lo mostrano, prosegue con la risposta più giocata a quel livello lungo la linea e ciò che la punisce,
la risposta del motore: *Dopo 4…d5 5.exd5, la risposta più giocata al livello 1500 è 5…Cxd5? (46 % per il Nero), che
6.Cxf7 punisce.* Le mosse pratiche richiedono l'analisi in corso (Alt+A). Cosa esce dalla macchina: con un account
collegato, la posizione e il livello, all'esploratore di Lichess; senza, niente. Bloccate con la scheda Analisi mentre
una delle sue partite si gioca su Lichess.

### Il layout della pagina Scacchiera
<!-- en: the-board-pages-layout d2c56acd -->

*Layout*, accanto a *Recenti* sopra le schede (e in Ctrl+K, *Layout: …*), dispone la Scacchiera per lo studio:

- *Una scheda alla volta*: la notazione è la prima delle sei schede, come prima;
- *Notazione sopra l'analisi*: la notazione sopra le altre cinque schede, entrambe in vista;
- *Fianco a fianco*: la notazione e le altre schede una accanto all'altra, a destra della scacchiera;
- *La scacchiera al centro*: la notazione a sinistra della scacchiera, le altre schede alla sua destra.

Le maniglie tra la scacchiera e i pannelli, e tra la notazione e le altre schede, si trascinano: la scacchiera si
ingrandisce o si rimpicciolisce, la notazione prende più o meno spazio. Il layout e le sue proporzioni sono conservati
nella vista, quindi ogni vista ha il proprio; una vista con la pagina Analisi parte con la notazione sopra l'analisi,
le altre con le schede. Una finestra troppo stretta per due pannelli accanto alla scacchiera torna a una scheda alla
volta, e lo dice, finché non è più larga. Nessun pannello si stacca mai per fluttuare a parte.

### Scacchiere elettroniche
<!-- en: electronic-boards f3eec68c -->

Una scacchiera DGT (detta anche e-board) segue la Scacchiera per lo studio: le mosse fatte con i suoi pezzi entrano
nella partita come quelle del mouse, una mossa disfatta sulla scacchiera torna indietro anche nella partita, e un'altra
mossa giocata allora crea una variante.

- **Collegarla.** Una scacchiera DGT via USB viene proposta nell'angolo della finestra appena è collegata: *Usala*
  (Invio). Nessun'altra porta seriale viene mai aperta senza un suo clic: *Prova*, in *Impostazioni › Scacchiera
  elettronica*, chiede a una porta se vi è collegata una scacchiera DGT. Una scacchiera DGT Bluetooth va prima abbinata
  nelle impostazioni del sistema; compare poi come una porta in più (Linux: */dev/rfcomm…*; Windows: la sua porta COM;
  macOS: */dev/cu.DGT…*).
- **Su Linux**, la porta della scacchiera appartiene a un gruppo (*uucp* su Arch e Fedora, *dialout* su Debian e
  Ubuntu). Se il sistema la rifiuta, la Scacchiera dice quale gruppo: si aggiunga a esso
  (`sudo usermod -aG uucp $USER`), poi esca dalla sessione e rientri. RookStudio non esegue mai sudo da sé.
- **L'etichetta** sulla riga del titolo della Scacchiera dice a colpo d'occhio lo stato della scacchiera DGT:
  *Connessione…*, *DGT · 99 %* (la sua batteria), o quante case differiscono. Un clic apre i suoi dettagli nella
  colonna: il numero, il firmware, la porta, la batteria, in che verso è posata, *Gira la scacchiera* e *Disconnetti*.
- **Quando le due scacchiere differiscono**, lo schermo mostra le case da sistemare: il pezzo da posare disegnato tenue
  in un anello verde tratteggiato, un anello rosso attorno a un pezzo da togliere, uno arancione attorno a un altro
  pezzo. Nessuna mossa viene letta dalla scacchiera finché i suoi pezzi non stanno come quelli dello schermo; quando ci
  stanno, un breve suono e una riga verde lo dicono. Dopo un clic altrove nella partita, una mossa a cui si torna o una
  nuova partita, la scacchiera va prima rimessa a posto. *Prendi la posizione della scacchiera…* apre invece l'editor di
  posizione con i suoi pezzi; *Nascondi* (Esc) ripone il banner nell'etichetta.
- **Una mossa viene letta** quando i pezzi sono rimasti fermi per 0,3 s (*Impostazioni › Scacchiera elettronica*:
  subito, o dopo 1 s): un pezzo fatto scivolare sulla scacchiera o tenuto sopra una casa non fa alcuna mossa. L'arrocco
  funziona con il re prima o con la torre prima, una cattura con il pezzo catturato tolto prima o dopo, e il pezzo
  posato sull'ultima traversa decide la promozione. Una mossa che le regole vietano viene nominata, e nulla entra nella
  partita.
- **Disporre una posizione.** Mentre una scacchiera DGT è connessa, l'editor di posizione (*Modifica la posizione*)
  segue i suoi pezzi: li disponga sulla scacchiera e lo schermo li mostra subito. La scacchiera non sa a chi tocca: N lo
  cambia. Un clic sulla scacchiera dell'editor lo riporta al mouse (*Fonte*: *Il mouse*, *La scacchiera elettronica*).
  Invio è *Fatto*, Esc *Annulla*. Anche *Prendi la posizione della scacchiera…*, nel banner delle differenze, lo apre.
- **Scollegata durante una partita**, la scacchiera lascia proseguire la partita sullo schermo; viene ricollegata da
  sola quando torna, e la sua posizione viene confrontata con quella della partita. L'ultima scacchiera usata viene
  ricollegata ogni volta che c'è (a meno che *Riconnetti questa scacchiera* non sia deselezionato). La sua batteria
  viene segnalata al 20 % e al 10 %.

- **Giocare contro un motore o su Lichess.** Le sue mosse fatte sulla scacchiera vengono giocate come le gioca un clic:
  al motore quando tocca a lei, a Lichess subito (una partita per corrispondenza aspetta comunque Invio). La mossa
  dell'avversario è mostrata in grande sopra le schede, come freccia tratteggiata sulla scacchiera e nell'etichetta
  (*DGT · mossa dell'avversario*), finché non la esegue per lui sulla scacchiera; un'altra mossa fatta per lui viene
  nominata, e nulla viene inviato finché le due scacchiere differiscono. Contro un motore, il suo orologio parte solo
  una volta che la mossa del motore sta sulla scacchiera. Una mossa ritirata sulla scacchiera non ritira nulla nella
  partita: lo fa *Ritira la mossa* (Ctrl+Z), contro un motore. Il blocco del fair play su Lichess non cambia: la
  scacchiera mostra la posizione della partita, nient'altro.
- **Un orologio DGT** (DGT 3000) collegato alla scacchiera mostra gli orologi della partita contro un motore o su
  Lichess, e la mossa dell'avversario con un bip finché non la esegue sulla scacchiera. Lo metta prima nella sua opzione
  25 (lo accenda, scelga 25 con + e −, confermi con il pulsante centrale): fuori da essa rifiuta i tempi, e la
  Scacchiera lo dice. Il tempo del Bianco è alla sua sinistra (*Impostazioni › Scacchiera elettronica*, o Ctrl+K
  *Orologio DGT: scambia i lati del Bianco e del Nero*). In una partita inserita sulla scacchiera, con l'orologio che
  conta da sé (qualsiasi opzione tranne la 25), ogni pressione della sua leva scrive il tempo rimasto del lato che l'ha
  premuta nella mossa appena fatta ([%clk]). I dettagli della scacchiera mostrano i tempi dell'orologio.

### Notazione
<!-- en: notation 18ec258b -->

La notazione si scrive direttamente, senza finestre di dialogo:

- **Commenti**: Invio scrive un commento dopo la mossa mostrata, Maiusc+Invio uno prima di essa; Invio lo conferma, Esc
  lo abbandona. Un clic su un commento va alla sua mossa, un doppio clic lo corregge. Un commento si può scrivere in
  più lingue (si veda [Un commento in più lingue](#un-commento-in-più-lingue)).
- **Simboli**: `!` e `?` digitati mettono il simbolo della mossa, e un secondo segno subito dopo forma la coppia (`!!`,
  `??`, `!?`, `?!`); `=`, `~` e coppie come `+=`, `=+`, `+/-`, `-/+`, `+-`, `-+` mettono quello della posizione (pari,
  poco chiara, vantaggio del Bianco o del Nero, leggero, netto o decisivo). La barra sopra le mosse ha tutti i simboli
  standard in tre gruppi: la mossa (anche unica mossa e novità), la posizione (anche con compenso) e il gioco, compresso
  sotto *Altro…*: l'iniziativa, l'attacco, il controgioco, il vantaggio di spazio, il vantaggio di sviluppo, lo
  zugzwang, lo zeitnot, con l'idea, diretto contro, meglio era, peggio era. Il simbolo di un lato va al lato che ha
  appena mosso (zugzwang: al lato al tratto), Maiusc+clic all'altro; il tooltip di ciascuno dà il suo nome e il suo
  numero standard, e Ctrl+K lo trova dal suo nome (*Simbolo: con iniziativa*). *Meglio era*, *con l'idea* e i loro
  simili compaiono davanti alla loro mossa, come li stampano i libri, e sono scritti dopo di essa nel PGN. Un simbolo
  messo di nuovo viene tolto; passando il mouse su una mossa se ne leggono i nomi dei simboli.
- **Link**: Ctrl+L mentre si scrive un commento apre un riquadro sotto di esso: una partita da citare (quella scelta
  nella lista di un database, o una recente), una pagina web con le sue parole e il suo indirizzo, o un'immagine (si
  veda [Un'immagine in un commento](#unimmagine-in-un-commento)), con ← → per passare dall'una all'altra. Nella
  notazione una partita citata è un'etichetta con i suoi giocatori, l'evento e l'anno: al passaggio del mouse dice la
  data, il turno e il database, e un clic la apre sulla Scacchiera alla sua mossa, con Ctrl+Tab per tornare; una
  partita che il suo database non ha più con il suo numero viene cercata per giocatori, data e turno nei suoi database.
  Una pagina web è un'etichetta con il suo sito, il cui indirizzo si legge passando il mouse prima che un clic la apra
  nel suo browser. Nel PGN, una pagina web è scritta come le sue parole seguite dall'indirizzo tra parentesi angolari, e
  una partita citata come le sue parole con un comando `[%rs game …]`, leggibile in qualsiasi programma.
- **Varianti**: una mossa diversa da quella della partita, giocata sulla scacchiera o digitata, apre una variante.
  Tenuto premuto mentre si fa la mossa, Maiusc sostituisce le mosse successive, e Ctrl chiede: una variante, una nuova
  linea principale, o le mosse successive sostituite (Esc non gioca niente). *Chiedi cosa fare di una mossa che si
  discosta dalla partita* (*Impostazioni* > *Aspetto*) chiede ogni volta.
- **Canc** elimina le mosse da quella mostrata; **Alt+↑** fa salire la variante, fino alla linea principale.
- **Un formulario**: una mossa digitata che non si può giocare si tiene così com'è scritta con Tab, e resta in attesa in
  arancione con quelle successive finché non viene riparata (si veda [Un formulario digitato, e le partite di un
  evento](#un-formulario-digitato-e-le-partite-di-un-evento)).
- **Partite lunghe e annotate**: le varianti in un colore per ogni profondità e compresse, i diagrammi (Ctrl+D), le
  mosse nulle (Alt+0), la partita che inizia da una mossa successiva e l'ortografia dei commenti (si veda [Gli strumenti
  dell'annotatore](#gli-strumenti-dellannotatore)).
- **In una partita lunga**: ↓ entra nella variante che sostituisce la mossa successiva, ↓ di nuovo nella successiva
  accanto a essa, e ↑ torna alla linea da cui esce (la linea scelta della scheda Albero conserva ↑ ↓). **Ctrl+G** va a
  una mossa dal suo numero: `34` quella del Bianco, `34…` o `34b` (anche 34n) quella del Nero, nella linea mostrata.
  **Ctrl+F** trova una mossa come la scrive la notazione (`Qc2`, nelle lettere inglesi o in quelle della sua lingua,
  Dc2) o una parola dei commenti, anche nelle varianti: Invio la successiva, Maiusc+Invio la precedente, Esc chiude.
  *La rotellina del mouse sulla scacchiera scorre le mosse* (*Impostazioni* > *Aspetto*) fa scorrere le mosse alla
  rotellina.
- **Ctrl+Z** annulla ogni modifica (una mossa, un commento, un simbolo, una freccia o una casa, un'intestazione) e
  **Ctrl+Y** la ripristina; una riga sotto la notazione dice cosa è stato fatto e come annullarlo.

*Figurine nella notazione* (*Impostazioni* > *Aspetto*) mostra i pezzi come figure. I commenti dell'assistente si
distinguono dai suoi, in grigio azzurro e in corsivo, dopo un fumetto, o in un riquadro sotto il nome dell'assistente dopo un
commento che c'era già (si veda [I commenti dell'assistente](#i-commenti-dellassistente)). Quando i suoi studi di teoria
commentano la posizione mostrata, *Teoria · 3* sopra le mosse porta alle loro note nella scheda Albero (si veda [Studi di
teoria](#studi-di-teoria)).

**La partita di un torneo**, in entrambi gli stili del suo PGN (quello di fastchess `{+0.35/18 1.234s, n=…}` o lo stile
ChessBase `[%eval]`, `[%clk]` e `[%emt]`), che sia aperta dal suo file, da un database che l'ha importata o da un torneo
letto come database, mostra i commenti dei suoi motori in forma condensata: accanto a ogni mossa, in piccolo e in
grigio, la valutazione data dal suo motore (per il Bianco, come la barra e la curva) e la sua profondità, *+1.44/22*,
con la fine del libro segnata. Passando il mouse su una mossa si vede il resto: il suo motore e il suo lato, la
valutazione anche dal suo lato, la profondità e la profondità selettiva, il tempo e quando ha scelto la mossa, i nodi e
la velocità, gli accessi alle tablebase, le sue probabilità di vittoria, patta e sconfitta, e la linea che si aspettava
dopo di essa, scritta in mosse. Il tasto destro sulla mossa mostra quella linea sulla scacchiera, la rende una variante
dal punto in cui la partita l'ha lasciata (Ctrl+Z la toglie), o copia il commento del motore così com'è. La riga sotto
le mosse sceglie cosa compare accanto a esse: la valutazione e la profondità, anche il tempo, o niente (anche con
Ctrl+K). Il PGN non cambia: Ctrl+S e *Copia PGN* riscrivono il commento di ogni motore come è stato letto, con ogni
campo conservato, finché i dati della mossa restano gli stessi.

### Un commento in più lingue
<!-- en: a-comment-in-several-languages d057e37d -->

Un commento si può scrivere in più lingue, per i lettori di ciascuna (altri programmi li chiamano commenti multilingue).
Niente viene tradotto: ogni testo è quello che qualcuno ha scritto.

- **Lettura.** La notazione mostra il commento nella lingua dell'interfaccia, altrimenti in inglese, altrimenti nella
  prima lingua in cui è stato scritto; un testo scritto senza lingua compare a ogni lettore, prima di esso. Piccole
  etichette dopo il commento (*EN FR DE*) ne nominano le lingue, quella mostrata incorniciata: un clic su un'altra la
  mostra, per quel commento, finché RookStudio non viene chiuso. Passando il mouse su un'etichetta se ne legge la lingua.
- **Scrittura.** Invio sulla mossa apre il commento come prima, con *+ una lingua* sopra il suo campo: il commento ha
  allora lì una scheda per lingua, quella in cui si scrive incorniciata, e un clic su un'altra porta a quella. **Alt+L**
  va alla scheda successiva; sull'ultima aggiunge l'inglese quando il commento non ce l'ha, altrimenti apre l'elenco
  delle lingue: le otto del programma con il loro nome, e qualsiasi altra con il suo codice (`nl`, `pl`, `pt-br`), ↑ ↓
  e Invio, Esc per tornare al commento. Quando una seconda lingua si aggiunge a un commento scritto senza scheda, quel
  testo prende la lingua dell'interfaccia. Ctrl+K *Commenta in un'altra lingua…* apre il commento della mossa mostrata
  con l'elenco. Una scheda svuotata rimuove la sua lingua quando Invio conferma il commento; se l'unica lingua rimasta è
  quella dell'interfaccia, il commento torna a essere un commento semplice. Fuori dal commento, Alt+L resta *Partite
  simili a questa*.
- **Nel PGN** ogni lingua è un commento a sé, aperto dal suo segno:
  `18. Rxf2! {[%lang en] The only move…} {[%lang fr] Le seul coup…} 18... Qxf2`. Un altro programma li mostra uno dopo
  l'altro; RookStudio li rilegge come erano, e scrivere ciò che è stato letto non cambia niente. Un commento scritto in
  una sola lingua senza scheda resta un commento semplice.
- **I commenti dell'assistente** sono segnati con la lingua in cui sono scritti (francese o inglese). Una volta
  corretto, il commento dell'assistente diventa suo, nella stessa lingua. *Annota la partita* aggiunge le sue frasi a
  un commento semplice come testo semplice, e a un commento in più lingue in quella dell'interfaccia.
- **Un testo semplice accanto alla lingua dell'interfaccia.** Un commento venuto da altrove può contenere un testo senza
  segno accanto a un testo nella lingua dell'interfaccia: la sua scheda si chiama *Nessun segno*, e ogni lettore lo
  vede. Quando si aggiunge un'altra lingua, quel testo si unisce a quello dell'interfaccia, prima di esso.
- **Importazioni.** Un database CBH o 2CBH importato conserva le lingue dei suoi testi, ciascuno nella propria; un testo
  di qualsiasi lingua resta semplice.
- **La ricerca** in un database e **Ctrl+F** nella partita cercano in ogni lingua. Le note di teoria della scheda Albero
  e le schede dell'allenamento del repertorio mostrano quella dell'interfaccia.
- **Esportazioni.** La pagina HTML di una partita mostra la lingua del browser del lettore, le altre a un clic sulle
  loro etichette. Il PDF stampa i commenti nella lingua dell'interfaccia, o in tutte, ciascuna dopo il suo codice:
  *Commenti in* nel pannello Esporta, mostrato quando la partita ha commenti in più lingue. I file PGN, *Copia PGN* e
  Ctrl+S conservano ogni lingua. Uno studio Lichess riceve ogni lingua, un commento per ciascuna; Lichess ne mostra i
  testi senza i segni.

### Ripulire una partita
<!-- en: cleaning-a-game b53bc027 -->

*Ripulisci la partita…* (Ctrl+K) mostra un pannello al posto delle mosse: tutta la partita, o ciò che viene dopo la
mossa mostrata, e una casella per ogni parte con quante ne ha la partita: i suoi commenti, quelli dell'assistente, le
varianti, i simboli, le frecce e le case, le valutazioni, i tempi dell'orologio, le domande di allenamento, le posizioni
critiche, e una riga che taglia le varianti a una lunghezza (si veda [Gli strumenti
dell'annotatore](#gli-strumenti-dellannotatore)). Ciò che viene tolto è indicato prima che Invio lo tolga; Ctrl+Z lo
rimette. Le caselle ricordano la sua ultima scelta.

Le partite di un database si ripuliscono allo stesso modo: **N** nella barra delle partite scelte (o Ctrl+K,
*Ripulisci le partite scelte…*) mostra il pannello al posto della lista, per le partite scelte, quelle del filtro o
quelle di tutto il database. Ciò che contengono viene contato in background, e anche la ripulitura avviene in
background, con il suo avanzamento e *Annulla*; Ctrl+Z la annulla, e oltre 1.000 partite viene prima conservata una
versione del database (si veda [Backup e versioni](#backup-e-versioni)). L'esportazione PGN ha le stesse parti sotto
*Cosa conserva*, con il database invariato.

### Gli strumenti dell'annotatore
<!-- en: the-annotators-tools 1f6ff6a1 -->

Le partite lunghe e annotate hanno i loro strumenti sulla Scacchiera per lo studio. Ogni modifica che fanno si annulla
con Ctrl+Z; comprimere non cambia niente nella partita.

- **Varianti compresse.** Ogni profondità di variante ha il suo colore e il suo rientro: blu, verde, viola, poi di nuovo
  blu; ciascuna inizia su una riga propria, e la linea che lascia prosegue sotto di essa. Un clic su **▾** comprime una
  variante, su **▸** la espande. Compressa, mostra la sua prima mossa e ciò che nasconde: *18.Kg1? … (13 mosse, 2
  varianti all'interno)*. **Alt+V** comprime o espande la variante in cui si trova (sulle mosse della partita, la prima
  dopo la mossa mostrata); **Alt+Maiusc+V** comprime tutte le varianti tranne la linea in cui si trova. *Comprimi
  tutte*, *Tutte tranne questa linea* ed *Espandi tutte* sono sopra la notazione, accanto a *Varianti*, e in Ctrl+K
  (*Comprimi tutte le varianti*, *Comprimi tutte tranne questa linea*, *Espandi tutte le varianti*). Entrare in una
  variante compressa (un clic, le frecce, Ctrl+G, Ctrl+F) la espande. La compressione resta con la partita finché
  RookStudio è aperto (Ctrl+Tab, le partite recenti), e non viene mai scritta nel PGN. Altri programmi lo chiamano
  collassare e aprire le varianti.
- **Analisi lunghe tagliate.** *Ripulisci la partita…* ha una riga in più: *Varianti tagliate a [6] semimosse*. Una
  variante più lunga viene tagliata dopo questo limite, e le varianti che ne escono dopo il taglio se ne vanno con essa;
  i commenti e i simboli delle mosse conservate restano. Il pannello lo conta prima (*1 linea tagliata, 2 mosse rimosse
  (18.Kg1… finisce a 20…Nfxd3+)*), su tutta la partita o dopo la mossa mostrata, e sulle partite di un database in
  background come le altre parti.
- **Un diagramma.** **Ctrl+D**, o **⊞** alla fine della prima riga dei simboli, segna un diagramma dopo la mossa
  mostrata, e lo toglie di nuovo. È scritto `$220` nel PGN, che il PDF disegna come diagramma. La notazione disegna una
  piccola scacchiera dopo la mossa, dal lato da cui è mostrata la scacchiera, con la mossa e le sue frecce; un clic su di
  essa va alla mossa. *Impostazioni* > *Aspetto* > *Notazione* > *Diagrammi* sceglie quali: quelli segnati, quelli
  segnati e i momenti chiave del resoconto (i suoi errori e svarioni), o nessuno. Vengono disegnati solo i diagrammi
  visibili.
- **Una mossa nulla.** **Alt+0** (o Ctrl+K *Gioca una mossa nulla*, o `--` digitato nel campo della mossa) fa passare il
  lato al tratto, così che l'altro lato giochi due volte e mostri la sua minaccia. Compare come **—** nella notazione ed
  è scritta `--` nel PGN, come la leggono altri programmi (viene letto anche `Z0`). È rifiutata sotto scacco: il lato al
  tratto deve prima rispondere allo scacco.
- **La partita inizia qui.** Il tasto destro su una mossa della partita: *La partita inizia qui* toglie le mosse
  precedenti e la mossa stessa; la posizione dopo di essa diventa l'inizio della partita (i tag SetUp e FEN), il
  commento della mossa diventa il primo della partita, e le sue frecce quelle della posizione iniziale. Le varianti che
  lasciavano la partita prima di essa se ne vanno, le mosse successive conservano le loro note. Solo sulle mosse della
  partita, non dentro una variante.
- **Le mosse di una variante nella partita.** Il tasto destro su una variante: *Inserisci le sue mosse nella partita*
  (*Inserisci le sue mosse nella linea da cui esce* per una variante dentro un'altra) mette le sue mosse prima di quelle
  della linea da cui esce, che vengono rigiocate dopo di esse. Una mossa che non va più resta in attesa in arancione con
  quelle successive, e il pannello di riparazione propone ciò che più probabilmente si intendeva (si veda [Un formulario
  digitato, e le partite di un evento](#un-formulario-digitato-e-le-partite-di-un-evento)); una riga sotto la notazione
  dice quante mosse sono entrate e quante sono in attesa. Le varianti della variante stessa seguono le loro mosse.
  *Promuovi la variante* c'è ancora quando le mosse che sostituisce devono restare, come variante.
- **Ortografia.** Mentre si scrive un commento, le parole che il dizionario della sua lingua non conosce sono
  sottolineate con un'onda rossa: la lingua della scheda in cui si scrive (si veda [Un commento in più
  lingue](#un-commento-in-più-lingue)), quella dell'interfaccia per un commento semplice. Le mosse e i loro numeri, le
  case, i numeri, i simboli, gli indirizzi web, i comandi `[%…]`, le parole in maiuscolo e i nomi dei giocatori non
  vengono mai sottolineati. Il tasto destro su una parola sottolineata propone le parole più vicine (un clic ne mette una
  al suo posto), *Aggiungi al dizionario* (conservato nel suo profilo, per quella lingua) e *Ignora qui* (finché
  RookStudio non viene chiuso). Ogni lingua ha un dizionario libero di circa 1 MB (il russo e il portoghese di più),
  scaricato solo quando lo chiede: la prima volta che scrive in una lingua che non ne ha uno, una riga sotto il campo lo
  propone, e un clic ne mostra la licenza e la dimensione prima di *Scarica*. Inglese, francese, tedesco, spagnolo,
  italiano, portoghese (Brasile) e russo ne hanno uno; il cinese, che non si scrive in parole separate da spazi, non ne
  ha. *Impostazioni* > *Aspetto* > *Ortografia* elenca i dizionari, con un pulsante per scaricare o rimuovere ciascuno.

### Fondere e confrontare partite
<!-- en: merging-and-comparing-games cb42492c -->

Altre partite della stessa apertura, o due copie annotate di una stessa partita, si possono inserire nella partita sulla
Scacchiera per lo studio, o leggere accanto a essa.

**Fondere.** Ctrl+K *Fondi una partita…* mostra un foglio al posto delle mosse, *Fondi partite in questa*: le partite
recenti (quelle di Ctrl+Tab) e gli appunti, quando contengono il PGN di una partita o di più partite, da scegliere con
↑ ↓. Nella lista Database, scelga delle partite e usi Ctrl+K *Fondi nella partita della Scacchiera*; quando la
Scacchiera non ha una partita, la prima scelta si apre lì e le altre si fondono in essa. Ciò che viene aggiunto compare
in blu in un'anteprima della notazione, con un riepilogo sotto: *3 partite: 2 nuove varianti e 1 sottovariante, 129
mosse aggiunte*, e cosa è successo a ogni partita. **Invio** fonde, **Esc** torna indietro. Ctrl+Z annulla tutto in una
volta, e la partita viene scritta nel suo database solo con Ctrl+S, come sempre.

- **Ogni partita diventa una variante dove lascia la linea**, per intero, con i suoi giocatori, l'anno e il risultato in
  un commento alla fine: *(6.Be2 cxd4 7.cxd4 Nh6 … 15.Na4 Qa5 Sorel – Vidal, 2019, ½-½)*. I suoi commenti, simboli e
  frecce su quelle mosse vengono conservati, e le sue varianti che partono da esse, come sottovarianti. Spunti *ogni
  variante tagliata 10 semimosse dopo la deviazione* per conservare solo le prime dieci semimosse dopo che lascia la
  linea, con *…* prima dei suoi giocatori; la casella dice quante mosse aggiunge.
- **Una partita che segue una variante e la lascia** diventa una sottovariante di quella variante: contano le partite
  già nell'albero, comprese quelle fuse prima di essa, e una partita va dove lascia la linea più profonda che ha
  seguito.
- **Una partita che non lascia mai la linea** non aggiunge niente, e il riepilogo lo dice. Una che segue una linea fino
  alla fine e prosegue viene aggiunta dopo l'ultima mossa di quella linea.
- **Le partite si seguono per le loro mosse, non per le loro posizioni.** Una partita che raggiunge una posizione della
  linea con un altro ordine di mosse (una trasposizione) viene fusa dove le sue mosse lasciano la linea.
- **Una partita che parte da un'altra posizione** non viene fusa, e il riepilogo lo dice.

**Due copie di una stessa partita.** Una partita con le stesse mosse (o le prime mosse dell'altra), o con gli stessi
giocatori e la stessa data e mosse che differiscono solo verso la fine, è una copia: le note di entrambe vengono
conservate sulle mosse che hanno in comune. Simboli, frecce e case vengono uniti, senza doppioni. Un commento che ha
solo una copia viene conservato com'è; due commenti diversi sulla stessa mossa restano uno dopo l'altro, il secondo dopo
il nome del suo annotatore (*Pianifica b4. Moreau: Prepara b4.*); un commento identico viene conservato una volta sola.
Un commento in più lingue segue la stessa regola in ogni lingua (si veda [Un commento in più
lingue](#un-commento-in-più-lingue)). L'annotatore è l'intestazione Annotator della copia, altrimenti il suo database e
il suo numero, altrimenti *Copia 2*. Le varianti della copia vengono fuse dove si diramano, e un finale diverso diventa
una variante. Le intestazioni della partita restano le sue.

Più di 50 partite vengono lette e fuse in background, con il loro avanzamento; Esc annulla. Altri programmi lo chiamano
fondere o unire partite.

**Confrontare.** Ctrl+K *Confronta con…* propone le partite recenti, la partita scelta nella lista Database e la
partita degli appunti; nella lista Database, Ctrl+K *Confronta con la partita della Scacchiera* prende quella scelta. La
scheda Mosse mostra allora le due partite affiancate, allineate mossa per mossa: i numeri delle mosse, A (la partita
della Scacchiera) e B. Le mosse in cui le posizioni differiscono sono in arancione. Una fascia dice dove si separano:
*Si separano a 11.Bh3 (A) / 11.h5 (B), e non si ritrovano più. B gioca Bh3 1 mossa dopo.* Quando B raggiunge una
posizione successiva di A con un altro ordine di mosse, dice dove si ritrovano. Passando il mouse su una mossa se ne
vedono il commento e i simboli.

La Scacchiera continua a mostrare A, una partita alla volta. Un clic su una mossa di B mostra la posizione di B, con *B*
nella riga sopra la scacchiera, e A invariata; un clic sulla scacchiera o Esc riporta A. ← → percorrono la colonna
scelta; **F3** va alla differenza successiva (dove si separano, dove una prosegue da sola, una mossa in cui una ha note
che l'altra non ha), **Maiusc+F3** a quella precedente. L'analisi resta sulla posizione di A: *Scambia A e B* rende B la
partita della Scacchiera, e A va tra le partite recenti. *Prendi B qui come variante* aggiunge le mosse di B da dove
lascia A come variante di A, come farebbe una fusione. Per due copie, la fascia dice cosa ha ciascuna che manca
all'altra (*Le stesse mosse: B ha 4 commenti, 2 varianti e 3 simboli che A non ha*), un punto blu segna quelle mosse, e
*Fondi* unisce le note di B a quelle di A. *Chiudi* o Esc termina il confronto. Altri programmi lo chiamano confrontare
partite.

Né la fusione né il confronto sono possibili durante una sua partita su Lichess: ciascuno aspetta la sua fine.

### Un formulario digitato, e le partite di un evento
<!-- en: a-score-sheet-typed-and-an-events-games 6343c533 -->

Una partita copiata da un formulario cartaceo si digita mossa dopo mossa nel campo della mossa (una lettera o una cifra
lo apre, Invio gioca la mossa). Un formulario ha i suoi errori, e una mossa che non si può giocare non ferma più la
digitazione:

- **Una mossa tenuta così com'è scritta.** Quando il campo della mossa dice *Mossa non legale qui*, **Tab** tiene la
  mossa così come è scritta, alla fine di una linea, e il formulario prosegue. Resta in attesa in arancione dopo l'ultima
  mossa della linea, incorniciata, con ogni mossa digitata dopo di essa: una volta che una mossa è in attesa, anche
  quelle dopo di essa lo sono, finché non viene riparata. Una riga sotto la notazione dice quante sono in attesa. Non si
  perde niente: vengono salvate con la partita (Ctrl+S, e nel suo PGN come un comando `[%rs pending "…"]` dopo l'ultima
  mossa della linea, riletto così com'era), conservate tra le partite recenti (Ctrl+Tab) e in ogni annullamento.
- **Il pannello di riparazione**, sotto il campo della mossa, dice perché la prima mossa in attesa non si può giocare
  (*14.Nd3 non si può giocare: non c'è cavallo che vada in d3*, un pezzo inchiodato, uno scacco a cui rispondere, due
  pezzi che vanno lì, un segno di cattura senza niente da catturare…) e propone le mosse intese più probabili: una
  lettera letta male (*la lettera B letta N*), una casa letta male (*la casa d2 letta d3*), il segno di cattura scritto o
  dimenticato, un altro pezzo dello stesso tipo, la mossa scambiata con la successiva dello stesso lato, o una coppia di
  mosse dimenticata prima di essa. Ciascuna dice fin dove le mosse in attesa si giocano allora: *tutte: 46, fino a
  37.c7* o *11 mosse, si ferma a 20.Qh5*, con una barra. Sono ordinate per quel conteggio; a parità di conteggio, viene
  prima la linea che costa meno subito dopo la riparazione (il materiale due semimosse dopo: una mossa che regala la
  donna per niente viene dopo), poi una lettera o una casa prima del segno di cattura, un altro pezzo o uno scambio, e
  una coppia per ultima. Una coppia viene proposta solo quando fa proseguire il formulario almeno quanto la migliore
  delle altre, per al massimo le tre mosse dell'altro lato che lo fanno proseguire più lontano. La mossa scelta compare
  come freccia sulla scacchiera, e il mouse su un candidato ne mostra le mosse.
- **I suoi tasti**: **Invio** usa la mossa scelta (anche un campo della mossa vuoto la usa), da **1** a **4** scelgono,
  *Correggi a mano* mette la prima mossa in attesa nel campo della mossa per scriverla come dovrebbe essere, **Esc**
  lascia le mosse in attesa per dopo (*Ripara* o Ctrl+K *Ripara le mosse in attesa* riporta il pannello), **Ctrl+Z**
  annulla una riparazione. Dopo una riparazione le mosse in attesa vengono rigiocate: quelle che si giocano diventano
  mosse, e se un'altra non si può giocare il pannello ricompare per essa.
- **Una coppia dimenticata.** Quando una sola mossa dell'altro lato permette di giocare la mossa in attesa, il pannello
  lo dice: *21…Qh4 è l'unica mossa dopo la quale Qxh4 si gioca fino allo stesso punto*. Quando le mosse dimenticate
  vengono giocate sulla scacchiera prima di essa, le mosse in attesa si giocano subito. Le mosse del lato al tratto che
  vanno prima di essa sono ordinate dal suo motore di analisi (una breve ricerca di pochi secondi in background, mai
  durante una delle sue partite giocate online), altrimenti dalle partite degli alberi dei suoi database, altrimenti in
  ordine alfabetico; la prima viene proposta, e *Un'altra mossa prima di essa…* prende quella del suo formulario.
- **Ctrl+V** di un intero formulario che si ferma a una mossa gioca le mosse fino a essa; il resto resta in attesa in
  arancione, riparato allo stesso modo. Aprire un file PGN lo legge come prima: una linea si ferma alla sua prima mossa
  illegale.
- **Una coppia inserita o rimossa.** Il tasto destro su una mossa della notazione propone *Inserisci due mosse prima…*
  (il campo della mossa prende le due mosse, una per lato: `Rf1 Qh4`) e *Rimuovi questa mossa e la sua risposta*. In
  entrambi i casi il resto della linea viene rigiocato, con i suoi commenti e i suoi tempi; una mossa che non va più
  resta in attesa in arancione, con lo stesso pannello, e una variante di una mossa che non si gioca più se ne va.
  *Ridigita questa mossa…* (o un doppio clic su una mossa) apre il campo della mossa su di essa: un'altra mossa prende
  il suo posto e il resto viene rigiocato. Ctrl+Z annulla ciascuna di queste operazioni.

**Tempi dell'orologio.** Un tempo digitato dopo la mossa, nello stesso campo, viene scritto con essa: `Bd3 1:12` è il
tempo rimasto dopo la mossa (`[%clk]` nel PGN), `Bd3 +3:40` il tempo che ha richiesto (`[%emt]`). `1:12` si legge come
ore e minuti quando il TimeControl della partita dà un'ora o più, o nessuno, e come minuti e secondi sotto l'ora;
`1:12:30` è sempre ore, minuti e secondi, e il tempo impiegato è `+m:ss` o `+h:mm:ss`. Un tempo da solo (`1:12`) va
sulla mossa mostrata. Un tempo che non esiste (`1:72`) viene segnalato nel campo, e non si gioca niente. Quando la
partita ha dei tempi, digitati o letti, compaiono piccoli e grigi dopo ogni mossa (non accanto alla valutazione di un
motore da torneo, che dice il proprio tempo), e nelle barre dei giocatori come per le partite giocate online. `1-0`,
`0-1` o `1/2` digitato nel campo della mossa, seguito da Invio, è il risultato della partita.

**Le partite di un evento.** Ctrl+K *Prepara le partite di un evento…* mostra un foglio al posto della lista del
database scelto: l'evento, il suo luogo, la data del primo turno e l'intervallo tra i turni (tutti in un giorno, ogni
giorno, ogni settimana), la cadenza come la scrivono i giocatori (`90 min + 30 s`, `90+30`) o come fa il PGN
(`5400+30`), e i giocatori, uno per riga con il loro Elo (`Martin, Paul 1920`; Tab completa un nome da quelli del
database). Gli abbinamenti sono un girone all'italiana, secondo le tabelle Berger della FIDE (con un numero dispari di
giocatori, uno riposa a ogni turno; tutte le partite vengono create in una volta), o turno per turno, come uno svizzero:
il turno 1 proposto per Elo (la metà superiore contro la metà inferiore) o nell'ordine della lista (il primo contro il
secondo…), un clic su due giocatori per scambiarli e ⇄ per i colori di una scacchiera; Ctrl+K *Aggiungi un turno a …*
aggiunge il turno successivo, proposto per punteggio, modificabile allo stesso modo. L'anteprima mostra le scacchiere di
un turno e quante partite verranno create. **Invio** le crea, vuote, ciascuna con le sue intestazioni: Evento, Luogo, la
Data del suo turno, Turno, Scacchiera, Bianco, Nero, i loro Elo, TimeControl e Risultato `*`, in un'unica registrazione
nel database; **Ctrl+Z** le ritira finché nessuna ha mosse; **Esc** lascia il foglio.

Ctrl+K *Digita la prossima partita di …* apre sulla Scacchiera la prima partita senza mosse. Una striscia sopra la
notazione dice dov'è: *Campionato sociale 2024 · turno 3, scacchiera 2 · Garcia – Martin · 9 di 28 digitate*.
**Ctrl+Invio** (*Salva e successiva*) salva la partita nel database e apre la successiva senza mosse, in ordine di turno
e scacchiera; **Ctrl+←** e **Ctrl+→** vanno alla partita precedente e alla successiva. *Turni* espande la griglia dei
turni e delle scacchiere sotto la striscia: in grigio una partita digitata, evidenziata quella sulla Scacchiera, normale
una da digitare; un clic la apre.

### Frecce e case
<!-- en: arrows-and-squares a46e6347 -->

Il tasto destro disegna sulla Scacchiera per lo studio: un clic colora una casa, un trascinamento da una casa a un'altra
disegna una freccia, e lo stesso gesto ripetuto la toglie. Verde per impostazione predefinita, rosso con Maiusc, blu
con Alt, giallo con entrambi. Un clic sinistro su una casa vuota cancella i segni della mossa. I segni appartengono
alla mossa mostrata e vengono salvati con la partita (come `[%cal]` e `[%csl]` nel PGN). Sulla scacchiera 3D, il tasto
destro disegna sulla scacchiera e ruota la telecamera accanto a essa; anche il tasto centrale la ruota.

### Sovrapposizioni: cosa attacca e cosa difende
<!-- en: overlays-what-attacks-and-defends e519e88e -->

Alt+O apre una barra di sovrapposizioni sopra la Scacchiera per lo studio; ognuna è un pulsante e una cifra, da 1 a 8,
mentre la barra è aperta, e se ne possono attivare diverse insieme:

1. *Attaccati*: i pezzi che un avversario attacca, arancione se difesi, rosso se in presa (indifesi, o attaccati da un
   pezzo di valore minore);
2. *Indifesi*: i pezzi che nulla del loro campo difende, attaccati o no, con un disco grigio nel loro angolo;
3. *Controllo*: ogni casa nel colore del lato che la controlla, blu per il Bianco e arancione per il Nero, più intenso
   quanto più la controlla;
4. *Mobilità*: quante mosse ha ogni pezzo, nel suo angolo;
5. *Case deboli*: i buchi davanti a ogni campo, case che nessuno dei suoi pedoni può più difendere;
6. *Pedoni*: i pedoni isolati, doppiati e passati;
7. *Percorso*: le case in cui è stato nella partita il pezzo sotto il mouse, da dove è partito;
8. *Pezzo preso*: un pezzo preso, ogni casa in cui può andare colorata secondo l'analisi in corso, verde buona, gialla
   giocabile, rossa cattiva (le mosse delle sue linee; nulla senza un'analisi).

Le sovrapposizioni attive sono conservate nella vista. Durante una partita giocata online la barra è grigia e non viene
disegnato nulla (fair play); durante una partita contro un motore o un esercizio, il giudizio sul pezzo preso è
disattivato. Ognuna è anche in Ctrl+K.

### Scacchiera libera, Chess960, specchio e colori
<!-- en: a-free-board-chess960-mirror-and-colours 4b6ba736 -->

L'editor di posizione (*Modifica la posizione*) ha, in una vista per lo studio:

- *Trasforma*: *Specchia da sinistra a destra* (la colonna a diventa la colonna h), *Dall'alto in basso, colori
  scambiati* (la stessa posizione vista dall'altro lato, e con essa il tratto) e *Colori scambiati* (ogni pezzo cambia
  colore dove si trova). L'arrocco e l'en passant seguono, o vengono tolti quando non valgono più, e l'editor lo dice;
- *Chess960*: una posizione di partenza dal suo numero, da 0 a 959 (518 è quella abituale), con *Disponi*, oppure *A
  caso*; l'arrocco è allora come in Chess960;
- *Scacchiera libera*: *Fatto* porta allora la disposizione così com'è, anche una impossibile (*Tieni come
  diagramma*), sulla pagina Scacchiera.

Su una scacchiera libera (Ctrl+K *Scacchiera libera* ne apre una sulla posizione mostrata) i pezzi si spostano a mano
senza turni né regole: un clic ne prende uno e un altro lo posa, prendendo ciò che si trova lì; un pezzo trascinato
fuori dalla scacchiera, o cliccato con il tasto destro, se ne va. Nulla viene scritto nella notazione, che conserva la
partita. *Copia il diagramma* (Ctrl+Maiusc+C) mette la disposizione negli appunti come immagine; *Modifica la
posizione* la riporta nell'editor; *Gioca da questa posizione* avvia una partita da essa quando è possibile
(altrimenti il controllo dell'editor dice perché no); *Torna alla partita* la lascia. *Specchia*, *Dall'alto in
basso*, *Colori scambiati* e *Partenza Chess960 a caso* sono anche in Ctrl+K.

### Riprodurre una partita in automatico
<!-- en: replaying-a-game-by-itself 6418a088 -->

Sulla Scacchiera per lo studio, Spazio o il pulsante di riproduzione accanto ai pulsanti di navigazione riproducono la
partita dalla mossa mostrata, una mossa ogni 1, 2, 4 o 8 secondi (da scegliere accanto al pulsante, e conservato); una
mossa commentata resta il doppio. Esc, un tasto di navigazione o un clic sulla scacchiera la ferma, e si ferma alla
fine della linea. Quando accanto alla partita c'è un video o una lezione, Spazio invece lo avvia e lo mette in pausa (si
veda [Un video accanto alla partita](#un-video-accanto-alla-partita)).

Le partite della lista di un database si riproducono una dopo l'altra come presentazione: nella lista, Ctrl+K
*Riproduci queste partite come presentazione* prende le partite scelte, altrimenti la lista così come è filtrata. La
scacchiera riempie la pagina con i giocatori sopra e sotto di essa, la mossa e il posto della partita nella lista; non
c'è niente da cliccare. Spazio mette in pausa, la freccia destra passa alla partita successiva, Esc termina la
presentazione; dopo l'ultima partita ricomincia, a meno che non sia stato scelto Ctrl+K *La presentazione: fermarsi
dopo l'ultima partita*. Nessuna delle due parte durante una partita giocata online o contro un motore.

### Un video accanto alla partita
<!-- en: a-video-beside-the-game 170d4ac4 -->

Un video fatto altrove (una lezione filmata al circolo, una diretta, un commento registrato con un altro programma) si
può allegare alla partita sulla Scacchiera per lo studio e riprodurre accanto a essa, al passo con le sue mosse.

**Allegarlo.** Ctrl+K *Allega un video…*, o *Allega un video…* nel menu di una mossa (clic destro nella notazione), apre
la finestra dei file del sistema. RookStudio riproduce i file MP4, MOV, MKV, WebM e Ogg le cui immagini sono in H.264,
HEVC, VP8, VP9 o AV1 e il cui audio è in AAC, MP3, Opus, Vorbis o FLAC; un altro file viene rifiutato, dicendo in che
formato è. Un riquadro nella pagina mostra poi il suo nome, la sua dimensione e la sua durata, e due scelte:

- *Copialo accanto al database* (il valore predefinito): la cartella dei media della partita ne conserva una copia
  propria, che si sposta con il database. Un file grande viene copiato in background, con il suo avanzamento; Esc ferma
  la copia.
- *Lascialo dov'è*: non viene copiato niente, e la partita si collega al file dov'è. Se il file viene spostato o
  eliminato, il pannello video lo dice e propone *Trovalo…*.

Invio lo allega, Esc annulla. La partita ha allora un'intestazione `[Media "…"]`, che gli altri programmi ignorano;
Ctrl+S la salva con la partita, come ogni modifica.

**Dove viene conservato.** Accanto al database, in una cartella propria: *Club 2024.fcgdb.media/k3v9x2qd/* (le lettere
sono quelle della partita, scelte una volta). Una partita di un file PGN conserva i suoi media accanto al file
(*games.pgn.media/…*). Una partita non ancora salvata da nessuna parte li conserva nel suo profilo finché non viene
salvata in un database, dove si spostano; un file PGN in cui viene salvata ne riceve una copia accanto. La cartella
contiene il video (quando è copiato) e `media.json`, che dice dov'è il video e quando viene raggiunta ogni mossa.

**Guardarlo.** Il video sta sopra le schede della colonna, alla larghezza della colonna, non più alto di circa il 40 %
della finestra, e più basso quando le mosse hanno bisogno di spazio: sotto di esso la notazione conserva circa otto
righe di mosse, un quarto della finestra in una finestra più grande. Quando il video sarebbe più piccolo di 120 pixel, le
barre dei simboli della scheda Mosse e il suo paragrafo dei tasti lasciano il posto alle mosse: *Simboli ▸* riporta le
barre, e i tasti sono nel tooltip di *(?)* lì accanto, e in F1. In una finestra troppo piccola anche per questo, il
video si comprime da sé al suo titolo, mentre il suo audio e la scacchiera che lo segue continuano; la sua freccia lo
mostra comunque a 120 pixel. La freccia alla sua sinistra lo comprime (il suo audio continua) e × lo chiude (Ctrl+K
*Mostra il video* lo riapre). La scacchiera resta dov'è: una partita alla volta. Sotto la scacchiera:

- *−10 s*, *▶ 06:40 / 18:05* (avvia o mette in pausa), *+10 s*, e *1× · 1.5×*: a 1.5× la voce mantiene la sua
  intonazione;
- la linea del tempo: un clic o un trascinamento porta lì; una tacca segna ogni mossa sincronizzata con essa.

<kbd>Spazio</kbd> avvia e mette in pausa mentre il video è lì (altrimenti riproduce la partita in automatico),
<kbd>Maiusc</kbd>+<kbd>←</kbd> e <kbd>Maiusc</kbd>+<kbd>→</kbd> vanno dieci secondi indietro e avanti; questi tasti si
possono cambiare (si veda [I suoi tasti, e le impostazioni ai valori
predefiniti](#i-suoi-tasti-e-le-impostazioni-ai-valori-predefiniti)). Il video si mette in pausa quando si lascia la
Scacchiera.

**Sincronizzarlo con le mosse.** Attivi *Sincronizza con le mosse* sopra il video, e lo avvii: quando sul video si
arriva a una mossa, la clicchi nella notazione, o prema <kbd>→</kbd> per andare alla mossa successiva. La mossa viene
segnata al tempo del video: *▶ 6:40* in piccolo e in blu prima di essa. Un clic destro sul marcatore, o sulla mossa,
propone *Rimuovi il suo tempo*. Disattivi *Sincronizza con le mosse* per guardare.

**Riprodurlo.** Con la sincronizzazione disattivata e il video in riproduzione, la scacchiera va all'ultima mossa
segnata il cui tempo è passato, e la notazione la mostra. Un clic su una mossa segnata, o sul suo *▶ 6:40*, va al suo
momento nel video; una mossa senza marcatore non fa niente al video. Un marcatore resta sulla sua mossa qualunque cosa
si aggiunga, si elimini o si commenti altrove nella partita; si perde solo quando cambia una mossa che porta a esso.

**Copie ed eliminazioni.** Una partita salvata come copia in un altro database (Ctrl+Maiusc+S), o copiata lì dalla
pagina Database, si porta dietro una copia della sua cartella dei media: le due partite non condividono niente. Una copia
nello stesso database riceve una cartella propria. Eliminare una partita lascia la sua cartella dei media accanto al
database, anche dopo la compattazione del database: elimini lei la cartella quando non le serve più.

**La pagina della partita.** *Esporta…*, *Pagina HTML*: una partita con un video viene salvata come cartella,
`index.html` e accanto il video (copiato dentro, anche quando era collegato). Nel browser, la scacchiera segue il video
come in RookStudio, e un clic su una mossa segnata va al suo momento; Spazio avvia e mette in pausa. Una partita senza
video resta un solo file. Il PDF stampa la partita, senza il video.

Durante una sua partita su Lichess il pannello video resta chiuso. Altri programmi lo chiamano allegare file
multimediali a una partita, o sincronizzazione video.

### Una lezione registrata sulla scacchiera
<!-- en: a-lesson-recorded-on-the-board f8c28c33 -->

Un allenatore spiega una partita a voce. Sulla Scacchiera per lo studio, RookStudio registra insieme la voce e la
scacchiera: le mosse giocate, le frecce e le case disegnate, e gli spostamenti avanti e indietro nella partita, ciascuno
al suo momento. In riproduzione, la scacchiera segue la voce, e un clic su una mossa va al momento in cui è stata
mostrata. Niente lascia il computer.

**Il microfono.** *Impostazioni* > *Aspetto* > *Microfono*, sotto i suoni: quello predefinito del sistema, o un
microfono per nome (↻ cerca uno appena collegato). *Prova il microfono* ne mostra il livello mentre parla; non viene
registrato niente, e la prova si ferma quando lascia la pagina. Su macOS il sistema chiede una volta se RookStudio può
usare il microfono; su Windows, un microfono negato alle app desktop si consente in *Impostazioni › Privacy e sicurezza ›
Microfono* di Windows. Se il microfono non si trova o non si può aprire, Ctrl+R mostra un riquadro che dice quale e dove
si sceglie, e *Apri l'impostazione Microfono* porta lì.

**Registrare.** <kbd>Ctrl</kbd>+<kbd>R</kbd> sulla Scacchiera avvia la registrazione. Sotto la scacchiera, la barra di
registrazione: un punto rosso mentre il microfono ascolta, *Registrazione 04:12*, il capitolo (*capitolo 2 · Il piano
del Nero*), il nome del microfono e il suo livello. Nel frattempo, su una partita che ha già un video o una lezione, il
pannello sopra le schede della colonna elenca i capitoli della lezione fin qui; il video aspetta la fine della
registrazione. Poi spieghi, e usi la scacchiera come al solito:

- le mosse che gioca entrano nella partita dove le gioca, come varianti quando la lasciano;
- le frecce e le case che disegna (tasto destro: Maiusc rosso, Alt blu, entrambi giallo) vengono registrate mentre le
  disegna;
- anche gli spostamenti avanti e indietro (le frecce, un clic su una mossa) vengono registrati: la riproduzione li
  segue.

*Pausa* ferma la voce e il suo orologio; *Riprendi* continua. *Nuovo capitolo* (<kbd>Alt</kbd>+<kbd>C</kbd> durante la
registrazione) inizia un capitolo in quel momento: il suo titolo si digita sul posto e Invio lo conferma; Esc tiene il
nome predefinito, *Capitolo 3*, che la barra mostra allora da solo (*capitolo 3*, e *capitolo 2 · Il piano del Nero*
una volta nominato). Nel frattempo può scrivere commenti; vengono conservati, non registrati. Annullare ed eliminare
mosse è rifiutato durante la registrazione, perché riscriverebbe ciò che la lezione ha già detto.
<kbd>Ctrl</kbd>+<kbd>R</kbd> di nuovo (o *Ferma*) termina la registrazione; il pannello allora la riproduce, o mostra di
nuovo il video se prima ne mostrava uno, con la lezione a un clic su *Lezione · Video*. Dopo,
<kbd>Ctrl</kbd>+<kbd>Z</kbd> ritira tutte le mosse che la registrazione ha aggiunto, in un solo passo; la voce e ciò che
ha mostrato sulla scacchiera restano, e i momenti che mostrano una mossa non più nella partita vengono saltati in
riproduzione, cosa che viene detta una volta.

Una partita ha una sola lezione. <kbd>Ctrl</kbd>+<kbd>R</kbd> su una partita che ne ha già una la continua dalla fine,
in un nuovo capitolo, e la barra lo dice.

**Dove viene conservata.** Nella cartella dei media della partita, accanto al suo database (si veda [Un video accanto
alla partita](#un-video-accanto-alla-partita)): la voce (Ogg Opus, circa 11 MB all'ora), e ciò che ha mostrato sulla
scacchiera, momento per momento, con i suoi capitoli in `media.json`. La partita nomina la sua cartella nella sua
intestazione `[Media "…"]`; salvi la partita (Ctrl+S) come per ogni modifica. La voce e i cambiamenti della scacchiera
vengono scritti man mano: se RookStudio o il computer si fermano durante una registrazione, si perdono al massimo pochi
secondi, e la volta successiva che la partita è sulla Scacchiera un riquadro propone *Una registrazione è stata
interrotta a 12:40*: *Tienilo* (le sue mosse tornano nella partita) o *Rimuovila*, con i file che vengono eliminati
nominati prima.

**Riprodurla.** Il pannello riproduce la lezione con i controlli del video: *−10 s*, *▶ 06:40 / 18:05*, *+10 s*, *1× ·
1.5×*, e la linea del tempo, con una tacca a ogni capitolo. Al posto di un'immagine, i capitoli: *1 · La Francese,
variante di spinta (0:00)*, *Capitolo 2 (4:00)* per uno che ha mantenuto il nome predefinito…, quello attuale in blu,
ciascuno a un clic. La scacchiera segue la voce: le sue posizioni, frecce e case com'erano. Un clic su una mossa va al
primo momento in cui la lezione l'ha mostrata (il suo tooltip dice quando); una mossa che non ha mai mostrato non fa
niente. *▶ 6:40* prima di una mossa segna, con parsimonia, la prima mossa di ogni capitolo e le mosse su cui la lezione
si sofferma dieci secondi o più la prima volta che le mostra, dove la voce ne parla. <kbd>Spazio</kbd> avvia e mette in
pausa, <kbd>Maiusc</kbd>+<kbd>←</kbd> e <kbd>Maiusc</kbd>+<kbd>→</kbd> vanno dieci secondi indietro e avanti,
<kbd>Alt</kbd>+<kbd>←</kbd> e <kbd>Alt</kbd>+<kbd>→</kbd> vanno al capitolo precedente e al successivo (anche in
Ctrl+K). I suoi gesti sulla scacchiera mettono in pausa la lezione e agiscono come al solito; ▶ riprende da dove era.
Una partita con un video e una lezione ne riproduce uno alla volta: *Lezione · Video* nel titolo del pannello, un clic
sull'altro per sceglierlo.

**Rimuoverla.** Ctrl+K *Rimuovi la lezione…*, o la stessa riga nel menu di una mossa: un riquadro mostra la sua durata,
i suoi capitoli, quanti cambiamenti della scacchiera contiene, e i file che vengono eliminati; Invio li rimuove. Le mosse
che ha aggiunto restano nella partita, e un video allegato resta.

**La pagina della partita.** *Esporta…*, *Pagina HTML*: una partita con una lezione viene salvata come cartella,
`index.html`, e accanto la voce e le immagini. Nel browser la lezione si riproduce come in RookStudio: la scacchiera
segue la voce (mosse, frecce, case), i capitoli sono elencati, un clic su una mossa va al suo momento, Spazio e
Maiusc+frecce funzionano. Il PDF stampa la partita e le sue immagini, non la lezione.

Non c'è registrazione, né pannello di riproduzione, durante una sua partita su Lichess. Altri programmi la chiamano
registrazione dello schermo, voce fuori campo o commento audio.

### Un'immagine in un commento
<!-- en: a-picture-in-a-comment a019012d -->

Una foto della sala del torneo, la scansione di un formulario, un disegno: un commento può mostrare un'immagine sotto di
sé.

Mentre scrive un commento, <kbd>Ctrl</kbd>+<kbd>L</kbd> apre il riquadro dei link: scelga *Un'immagine…*, digiti la sua
didascalia se vuole (anche nessuna va bene), poi *Scegli l'immagine…*: la finestra dei file del sistema prende un file
JPEG o PNG. RookStudio lo copia nella cartella dei media della partita (*pictures/*), e il commento conserva un comando
che lo nomina, `[%rs picture "pictures/round3.jpg" "caption"]`, che gli altri programmi scartano. Invio conferma il
commento.

L'immagine compare sotto il commento nella notazione, alta circa 96 pixel, con la sua didascalia sotto. Un clic la
ingrandisce sopra la notazione; un clic o Esc riporta le mosse. Un clic destro propone *Togli l'immagine dal commento*
(il suo file resta nella cartella). Un'immagine il cui file manca mostra il suo nome e *Trovala…*, che mette il file
scelto dove il commento lo aspetta.

La pagina della partita (*Esporta…*, *Pagina HTML*) diventa una cartella con le sue immagini, e un clic le ingrandisce
nella pagina; il PDF le stampa sotto i loro commenti.

### Intestazioni
<!-- en: headers 4e8fbaae -->

La riga del titolo in cima alla notazione dà i giocatori, il loro Elo, l'evento, il turno, la data e il risultato; un
clic su di essa, o Alt+H, espande le intestazioni sul posto. Tab va al campo successivo e completa un nome tra quelli
del database; una data non valida viene segnalata (`YYYY.MM.DD`, con `??` per ciò che non si sa); il risultato si
sceglie con un clic; il codice ECO viene proposto dalle mosse (i nomi delle aperture di Lichess) e scritto da solo al
salvataggio quando manca. Le altre intestazioni compaiono come le ha la partita, e se ne aggiunge una con il suo nome.
Ogni campo cambiato è una modifica (Ctrl+Z); Invio comprime le intestazioni, Esc riporta il campo al suo valore.

### Salvare una partita
<!-- en: saving-a-game d955858a -->

Ctrl+S salva la partita dove deve stare: una partita aperta da un database vi ritorna, con il suo numero; una partita
di un file PGN ritorna nel file, al suo posto (il file viene riscritto subito, con le altre partite com'erano).
Qualsiasi altra partita apre un menu sotto *Salva*, dove Invio prende la prima riga: uno dei suoi database (prima
quello dell'ultima volta), un nuovo file PGN, o la fine di un file PGN. Ctrl+Maiusc+S salva una copia di qualsiasi
partita altrove. Una partita senza giocatori apre prima le sue intestazioni. I media di una partita (il suo video, la
sua lezione, le immagini dei suoi commenti) vanno con essa, e una copia ne prende una copia: si veda [Un video accanto
alla partita](#un-video-accanto-alla-partita).

Un database in cui un altro programma sta scrivendo è nel frattempo in sola lettura: la partita resta modificata qui
finché non si può salvare.

### Posizioni e partite verso Lichess
<!-- en: positions-and-games-to-lichess 1fc6bb1d -->

**lichess.org…**, sotto la scacchiera, invia la posizione o la partita a Lichess; ogni azione dice cosa invia. *Apri la
posizione su lichess.org* apre su di essa la scacchiera di analisi di Lichess nel browser: la posizione va
nell'indirizzo, nient'altro. *Condividi la partita* la importa su Lichess senza account e ne copia l'indirizzo: chi ha
l'indirizzo vede la partita, anche i nomi dei suoi giocatori. *Fai giocare la posizione*, con una cadenza (da 3+2 a
30+20, o giorni per mossa), crea una sfida aperta dalla posizione: un link per ogni lato, da mandare al suo giocatore;
una partita così non è classificata. *Aggiungi la partita ai preferiti su Lichess*, per una partita che viene da
lì, la mette nei suoi preferiti: invia l'id della partita con il suo token, e chiede una volta a Lichess il permesso
di modificare le sue preferenze. *In uno studio Lichess…* invia la partita in uno dei suoi studi o in uno nuovo (si veda
[I suoi studi Lichess](#i-suoi-studi-lichess)).

Mentre gioca una partita su Lichess, nessuna di queste azioni tocca la sua linea: una posizione sulla strada verso la
sua posizione, o la partita che vi passa, non esce dalla macchina (si veda [Fair play](#fair-play)). Il resto resta
possibile.

### Le partite recenti e la lista
<!-- en: recent-games-and-the-list ba602f73 -->

Ctrl+Tab mostra le partite recenti, per prima quella sulla scacchiera (dodici al massimo): di nuovo Ctrl+Tab scende
nella lista, Ctrl+Maiusc+Tab risale, e rilasciando Ctrl si apre la partita scelta, con la sua lista, il suo file, le
sue modifiche e la sua cronologia di annullamento. Una partita con modifiche non salvate resta com'è finché non ci
torna. Anche *Recenti*, sulla striscia, le elenca: un clic ne apre una, e il tasto destro su una partita modificata ne
scarta le modifiche (Ctrl+Y le ripristina).

Una partita aperta dalla lista di un database ne conserva il posto: Ctrl+← e Ctrl+→ aprono la partita precedente e la
successiva della lista, o del suo filtro, alla stessa mossa quando la partita passa per la posizione mostrata.

### La scheda Albero
<!-- en: the-tree-tab 33be3133 -->

La scheda Albero dà le mosse giocate dalla posizione mostrata: le loro partite, le quote di vittorie del Bianco, patte e
vittorie del Nero, il punteggio, l'Elo medio, la performance del lato al tratto (dalla tabella FIDE) e l'ultimo anno in
cui la mossa è stata giocata. Le sue fonti sono dei chip sopra le mosse:

- **I miei database**: i suoi database sommati, mossa per mossa (il tasto destro sceglie quali; la quota di ciascuno
  compare passando il mouse sulle partite);
- ogni database il cui albero delle aperture è costruito, e ogni libro Polyglot della libreria;
- **Maestri (Lichess)**, **Lichess** (il tasto destro ne sceglie cadenze e fasce Elo) e il giocatore di cui ha
  importato le partite: l'esploratore delle aperture di Lichess, che richiede un account collegato (si veda [Collegare il
  suo account](#collegare-il-suo-account)).

La mossa sotto il mouse, o scelta con ↑ ↓, compare come freccia blu sulla scacchiera; un clic o Invio la gioca, e `*` o
la sua stella la segna nel repertorio attivo (si veda [La pagina Aperture](#la-pagina-aperture)). Quando la linea della
partita esce dal database, la scheda dice a quale mossa, e se quella mossa è una **novità**, come conferma una ricerca
per posizione (*Vedi l'ultima posizione nota*). L'albero di un database viene costruito dopo ogni importazione, e di
nuovo in background dopo che vi è stata salvata una partita, con il suo avanzamento e *Annulla*. Le note dei suoi studi
di teoria accompagnano le mosse, qualunque sia la fonte: una colonna *Teoria*, e *Cosa dicono i suoi studi* sotto le
mosse (si veda [Studi di teoria](#studi-di-teoria)). *Rapporto su questa posizione*, a destra delle partite, apre il suo
rapporto sull'apertura (si veda [Il rapporto sull'apertura](#il-rapporto-sullapertura)); la campanella accanto segue la
posizione (si veda [Nelle sue linee e posizioni seguite](#nelle-sue-linee-e-posizioni-seguite)). L'apertura della
posizione, secondo i nomi di Lichess, compare sopra le mosse qualunque sia la fonte, e sotto la scacchiera; un clic la
mostra nel catalogo (si veda [Il catalogo delle aperture](#il-catalogo-delle-aperture)).

### Partite di riferimento
<!-- en: reference-games 28f65a51 -->

La scheda Riferimenti cerca le partite più forti della posizione nei suoi database, in background: prima le più forti
(secondo l'Elo medio dei giocatori), poi le più recenti; un clic ne apre una. All'inizio dell'apertura, troppe partite
raggiungono la posizione per cercare le più forti: la scheda Albero dice di più. *Tutte le partite della posizione in
«…»* le elenca nel database. Per scriverle nella partita, si veda [Una partita annotata con le partite
precedenti](#una-partita-annotata-con-le-partite-precedenti).

### La scheda Finali
<!-- en: the-endgames-tab 330bcfca -->

La sesta scheda della Scacchiera per lo studio, Alt+6, dice cosa dicono le tablebase della posizione mostrata, quando
restano sette pezzi o meno, oppure otto con un pedone per parte sulla stessa colonna (le tablebase op1 di Lichess);
attenuata oltre, lo dice quando viene scelta. In cima, il verdetto (*Vince il Bianco*, *Patta*, *Vinta per il Bianco,
ma patta per la regola delle cinquanta mosse*), da dove viene e quanto è lontana la fine: le mosse fino al matto fino a
sei pezzi (DTM, come lo chiamano altri programmi), a sette le mosse fino a una cattura o a una mossa di pedone (DTZ), a
otto le mosse fino alla prossima cattura, promozione o matto (DTC). Poi le mosse, raggruppate secondo l'esito che
lasciano al lato che le gioca, le migliori per prime: *Vittoria mantenuta*, *Patta mantenuta*, *Vittoria
buttata via: patta*, *Sconfitta*… Una mossa che rovina il risultato viene indicata con il perché: la risposta che la confuta e
cosa dicono allora le tablebase (*→ 52…Rxh7 · Vince il Nero: matto in 19 mosse*). Una mossa sotto il mouse mostra la
sua linea principale sulla scacchiera; un clic la gioca, come variante quando la partita è andata diversamente, come
sulla scacchiera. Quando la partita prosegue dalla posizione, l'assistente dice cosa ha fatto la sua mossa, istruito
dalle tablebase (*52.Txh7 perde: dopo 52…Rxh7, le tablebase danno al Nero il matto in 19 mosse. 52.g5 ha mantenuto la
patta teorica (tablebase a 7 pezzi).*), scritto solo a partire dai loro verdetti: lo dice solo quando lo dicono loro.

Le sue tablebase sul disco rispondono per prime (Syzygy, quelle usate dall'aggiudicazione dei tornei e dai finali della
pagina Allenamento: il loro verdetto e le mosse fino a una cattura o a una mossa di pedone, nessuna distanza dal matto);
quelle di Lichess rispondono per le posizioni che mancano loro, una volta autorizzate. La prima volta, la scheda chiede:
per questa posizione, sempre, o non ora (*Sempre* si può cambiare nella pagina Lichess, sotto *Online per l'analisi*).
Solo il FEN della posizione va a tablebase.lichess.ovh, senza account, una richiesta alla volta: la posizione che
guarda, e le linee principali delle sue mosse, prima quelle che rovinano il risultato e le altre al passaggio del
mouse. Ogni risposta viene conservata nel suo profilo e non viene mai chiesta di nuovo. La scheda Analisi mantiene il
verdetto e la sua distanza, con un link a questa scheda. La scheda è bloccata mentre una delle sue partite si gioca su
Lichess, come la scheda Analisi, e nascosta durante una partita contro un motore fino alla sua fine.

### Ancora sull'esploratore
<!-- en: the-explorer-more 1471aca0 -->

Con le fonti di Lichess nella scheda Albero, **le partite che l'esploratore indica** compaiono sotto le mosse: le
partite dei maestri che raggiungono la posizione (*Partite dei maestri*), o quelle forti giocate su Lichess; un clic
chiede la partita a Lichess e la apre sulla scacchiera, alla posizione che mostrava l'albero.

Con la fonte *Lichess* (tutti i suoi giocatori), *Ogni mossa mese per mese* chiede a Lichess, per ogni mossa elencata,
quante partite l'hanno giocata mese per mese: una linea dei suoi ultimi due anni nella colonna *Per mese*, verde quando
è giocata di più di recente, rossa quando di meno; sotto il mouse, le sue partite negli ultimi sei mesi contro i sei
precedenti. Il riepilogo dice lo stesso della posizione. Costa una richiesta per mossa, quindi resta disattivato finché
non lo chiede; l'esploratore dei maestri non ha i mesi.

### Il rapporto sull'apertura
<!-- en: the-opening-report afcea637 -->

Il **rapporto sull'apertura** di una posizione riunisce ciò che ne sanno i suoi database. Si apre da *Rapporto su questa
posizione* della scheda Albero, da una linea della pagina Aperture (il tasto destro su una lacuna: *Rapporto
sull'apertura*), dal catalogo (*Il suo rapporto sull'apertura*) e da Ctrl+K, *Rapporto sull'apertura*; compare al posto
della pagina Scacchiera, ed Esc torna alla posizione. Viene rifatto ogni volta che si apre, in background a bassa
priorità, sezione per sezione con il suo avanzamento e *Annulla*: una frazione di secondo per la maggior parte delle
posizioni, circa un secondo per una con milioni di partite.

In cima: la posizione, la sua apertura (le aperture con nome di Lichess) e le mosse che vi portano; poi le sue fonti,
quelle della scheda Albero: i suoi database il cui albero delle aperture è costruito (quelli che *I miei database*
somma), con le loro partite; **Maestri (Lichess)** e **Lichess** con le cadenze e i rating della scheda Albero,
spuntati quando la scheda Albero li mostra, o con un clic (chiedono la posizione all'esploratore di Lichess, come fa la
scheda Albero, e richiedono un account collegato); e da dove vengono le valutazioni. *Al repertorio* aggiunge la prima
linea principale al repertorio attivo (Ctrl+Z la toglie); *Stampa…* trasforma il rapporto in un PDF, con il riepilogo
segnato come dell'assistente, e *Pagina HTML* in una pagina a sé le cui linee principali si rigiocano su una scacchiera
(si veda [Esportare e stampare](#esportare-e-stampare)). Seguono sei sezioni (Ctrl+Pag↓ e Ctrl+Pag↑ passano dall'una
all'altra):

- **Linee**: le mosse giocate dalla posizione con i numeri della scheda Albero (partite, vittorie del Bianco, patte e
  vittorie del Nero, punteggio, Elo medio, performance, ultimo anno) e una valutazione: quella di Lichess, conservata
  offline (si veda [Le valutazioni di Lichess, offline](#le-valutazioni-di-lichess-offline)), altrimenti quella del motore
  dell'analisi (un milione di nodi su un thread, per le prime cinque mosse che non ne hanno una); la sua fonte e la sua
  profondità sotto il cursore. Un clic, o ↑ ↓ e Invio, gioca la mossa nella pagina Scacchiera. Poi le **linee
  principali**: le continuazioni più giocate, finché conservano un quinto delle partite della loro prima mossa, con le
  partite che arrivano alla loro fine e il punteggio del Bianco; un clic ne mostra una nella pagina Scacchiera;
- **Piani e strutture**: le strutture pedonali alla mossa 20 (dieci mosse più avanti per una posizione successiva)
  nelle partite della posizione, come le nominano i fatti dell'assistente, *già sulla scacchiera* quando la posizione ne
  ha già una; e cosa fanno i giocatori nelle quindici mosse successive: le spinte di pedone (una, o due di fila: *b4 poi
  b5*) e i percorsi dei pezzi (come la ricerca Manovra segue un pezzo) giocati in un decimo delle partite o più, tre
  per lato, con la loro quota e il punteggio del Bianco. Un piano che i fatti dell'assistente conoscono ha un nome
  (*L'attacco di minoranza: b4 poi b5*). Sono frequenze, non consigli; richiedono 50 partite, e una posizione con più
  di 20.000 partite viene contata su un campione uniforme di esse. Un clic mostra quelle partite nella lista;
- **Partite chiave**: la più forte (il rating medio dei giocatori più alto), la più recente con 2500 e più di media, e
  la prima partita di una novità ripetuta in seguito, ciascuna con il perché e il piano che gioca; *Apri* la mostra
  nella pagina Scacchiera alla posizione (*Torna al rapporto* riporta indietro);
- **Novità**: lungo le linee principali, le mosse giocate per la prima volta negli ultimi cinque anni dei suoi database
  e ripetute in seguito, con il loro primo anno, quante volte sono state ripetute e il loro punteggio; e la sua partita
  che lì ha lasciato i suoi database (i suoi nomi sono quelli di *Impostazioni › I suoi nomi*). Il primo anno di una
  mossa viene dagli alberi, che contengono ogni partita che raggiunge la sua posizione nelle loro prime 60 semimosse; la
  sua partita viene confermata da una ricerca della posizione, come la scheda Albero conferma una novità;
- **Carattere**: che tipo di partite dà la posizione, in numeri delle sue partite (si veda [Il carattere di
  un'apertura](#il-carattere-di-unapertura));
- **Riepilogo**: il riepilogo del rapporto fatto dall'assistente, scritto dal suo modello solo a partire dai numeri e
  dai fatti del rapporto (si veda [Il riepilogo del rapporto](#il-riepilogo-del-rapporto)).

Una posizione raggiunta da meno di 50 partite dà le sue mosse e le sue partite, senza piani né strutture (*Aggiungi i
giocatori di Lichess come fonte*). Senza un database il cui albero copra le sue partite, il rapporto è fatto con i
maestri di Lichess, con *Ricostruisci l'albero di …* e *Importa un database*. Offline, rispondono i suoi database e le
valutazioni conservate offline, e le fonti di Lichess mostrano gli ultimi numeri che il rapporto ha conservato per la
posizione, datati. Senza né un motore né valutazioni di Lichess conservate offline, le valutazioni restano vuote e il
riepilogo non ne dice niente (*Scarica Gaia…*). Mentre una delle sue partite si gioca in diretta su Lichess, il rapporto
è bloccato, e torna da solo alla sua fine; sulla posizione di una partita per corrispondenza, le linee e i numeri dei
suoi database restano (Lichess permette un libro e un database), mentre le valutazioni, l'esploratore di Lichess e il
riepilogo aspettano. Non esce niente dalla macchina tranne ciò che invia la scheda Albero: le fonti Lichess spuntate.

### Il carattere di un'apertura
<!-- en: an-openings-character cb3e97a6 -->

La scheda **Carattere** del rapporto sull'apertura dice a che tipo di partite porta la posizione, con i numeri delle sue
partite, mai come consiglio. Conta le partite in cui vengono contati i piani e le strutture (tutte, o un campione
uniforme di 20.000), a partire da 50 partite. Le mosse sono numerate dall'inizio di ogni partita; per una posizione dopo
la mossa 15, i numeri vengono letti dieci mosse dopo di essa, e di nuovo dieci mosse più avanti, e i titoli dicono quali
mosse.

- **Partite decisive**: le partite vinte da una delle due parti, tra quelle con un risultato, con le vittorie del
  Bianco, le patte e le vittorie del Nero;
- **Senza donne entro la mossa 20**: le partite in cui entrambe le donne hanno lasciato la scacchiera entro la mossa 20,
  in qualunque modo;
- **Lunghezza**: la lunghezza media delle partite in mosse (l'ultima mossa del Bianco da sola conta come una), e la
  lunghezza che metà di esse non supera;
- **Arrivano alla mossa 20 · alla mossa 30**: le partite ancora in corso a quelle mosse;
- **Rotture di pedone**: nelle quindici mosse dopo la posizione, le mosse di pedone che catturano un pedone o vanno ad
  attaccarne uno (una leva: *…c5* contro d4, *cxd4*), ciascuna con la quota delle partite che la giocano come barra; le
  otto più giocate, in almeno un centesimo delle partite;
- **Cambi nelle prime 20 mosse**: un pezzo catturato da un pezzo dello stesso tipo (un alfiere da un alfiere…), contato
  in ogni partita e diviso per le partite;
- **Colonne aperte alla mossa 20**: le colonne senza pedoni di nessuna delle due parti, con la loro quota delle partite
  che ci arrivano;
- **Gli ordini di mosse che la raggiungono**: le mosse dall'inizio abituale con cui le partite raggiungono la posizione,
  compresa un'altra prima mossa, con le loro partite e la loro quota; le partite di altri ordini, o da una posizione
  impostata, sono contate sotto di esse;
- **Dove stanno i pezzi alla mossa 20**: per i cavalli del Bianco, gli alfieri del Bianco, i cavalli del Nero o gli
  alfieri del Nero, una scacchiera le cui case sono più scure dove un tale pezzo si trova in più partite, la quota di una
  casa sotto il cursore, e le sei case in cui si trova più spesso;
- **Quando ogni pezzo si muove per la prima volta**: la mossa media in cui ogni pezzo si muove per la prima volta,
  secondo la casa da cui parte, nelle partite in cui si muove (l'arrocco muove il re e la sua torre);
- **Cosa resta alla mossa 30**: i cavalli, gli alfieri, le torri e le donne di ciascuna parte in media, nelle partite
  che ci arrivano.

Un clic su una rottura di pedone o su un ordine di mosse mostra quelle partite nella lista del loro database, come fa un
piano. I numeri vengono stampati con il rapporto, e nella sua pagina HTML, dopo i piani e le strutture.

### Il riepilogo del rapporto
<!-- en: the-reports-summary a859f9a6 -->

Il riepilogo è scritto per brani: la struttura pedonale, i piani di ciascun lato, le mosse giocate, la linea principale,
le valutazioni. Il modello dell'assistente scrive ciascuno solo a partire dai numeri di quel brano, vincolato da una
grammatica che gli permette di nominare solo le mosse della posizione, le linee del rapporto, le loro case e i loro
numeri; poi il verificatore legge ogni frase: un numero deve essere uno di quelli che il rapporto dà per ciò che la
frase nomina, una mossa una della posizione o delle sue linee, un piano o una struttura uno di quelli che il rapporto
ha e del lato che dice, e la frase non deve dare consigli. Un brano rifiutato viene riscritto una volta; rifiutato due
volte, resta il brano predefinito, e il cursore sopra di esso dice il perché. *Su cosa si basa* elenca i numeri, i
fatti e le valutazioni usati; una scheda dice cosa ha rifiutato il verificatore. *La versione predefinita* mostra il
riepilogo predefinito, *Riscrivi* lo fa scrivere al modello in un altro modo, *Copia* lo copia. Senza il modello (non
scaricato, un altro file GGUF, o mentre un torneo su questa macchina occupa il processore), le frasi predefinite lo
scrivono a partire dagli stessi numeri, in inglese o in francese. Sul processore, un riepilogo richiede qualche secondo
per brano.

### Il resoconto di una partita
<!-- en: the-review-of-a-game 7c5c4437 -->

Sulla Scacchiera per lo studio, la partita di un torneo mostra in cima alla scheda *Resoconto* cosa pensavano i suoi due
motori, appena viene aperta e senza alcuna analisi: le probabilità del Bianco lungo la partita secondo ciascun motore
alle sue mosse (dalla quota di vittorie, patte e sconfitte che ha dato, invertita per il Nero, altrimenti dalla sua
valutazione convertita come fa il resoconto), il libro in ombra, i tratti in cui i due motori vedevano partite diverse
colorati; sotto, il tempo di ogni mossa, quello del Bianco sopra la linea e quello del Nero sotto; il tempo, la
profondità media e la velocità di ciascun motore. Poi i suoi momenti, ciascuno a un clic: come ciascun motore vedeva la
partita all'uscita dal libro, dove non erano d'accordo, dove le tablebase sono entrate in una ricerca, dove è stato
visto un matto, e come è finita la partita. Una volta analizzata la partita, la curva del resoconto viene disegnata
sopra le loro, più spessa.

Sulla Scacchiera per lo studio, la scheda *Resoconto* accanto alla notazione legge l'analisi della partita (Alt+G) come
farebbe un allenatore:

- in alto, le probabilità del Bianco lungo la partita, con i momenti chiave come punti (scuri per una buona mossa,
  arancioni per un errore); un clic porta alla mossa;
- la teoria della partita in uno dei suoi database (quello della scheda Albero, altrimenti il primo): le sue mosse di
  libro non vengono giudicate, e la sua novità viene indicata; il libro si ferma prima del primo errore che il motore
  vede. Nemmeno le mosse giocate dal libro di aperture di un torneo (`{book}` nel PGN) vengono giudicate;
- **Momenti chiave**: le mosse dei punti, ciascuna con il suo verdetto (un errore con le probabilità che ha perso e la
  mossa migliore, una mossa unica con la seconda scelta del motore: *Unica mossa. Gaia: +0.62, la seconda scelta
  +0.31.*), e dove inizia il finale;
- **I momenti chiave, in parole**, **La storia della partita** e **Su cosa lavorare**, per ciascun lato, con le mosse
  che lo mostrano; un clic porta alla mossa.

La stessa partita riceve sempre lo stesso resoconto: le stesse valutazioni, gli stessi simboli, momenti chiave e
commenti, qualunque cosa stia facendo la macchina. L'analisi della partita della Scacchiera per lo studio conta i nodi
anziché il tempo: ogni posizione viene cercata per 20.000 nodi al primo passaggio, quattro volte di più a ogni
passaggio, fino alla scelta accanto al pulsante (320.000, 1.280.000, 5.120.000 o 20.480.000 nodi per posizione, o
*fino all'arresto*), su un thread e con una tabella hash vuota, così che il risultato di una posizione dipenda solo dal
motore e dalla posizione. Vengono cercate più posizioni insieme, ciascuna con un processo del motore: tante quanti sono
i thread dell'analisi, o la metà dei core del processore fino a quattro quando sono di più; meno mentre su questa
macchina si gioca un torneo, che tiene i suoi core. Dove la mossa giocata era la scelta del motore e la posizione non è già
decisa, una seconda ricerca della posizione con due linee dà la seconda scelta: una mossa unica viene indicata insieme
a essa.

Le posizioni del finale con sette pezzi o meno possono essere giudicate esattamente dalle tablebase di Lichess,
interrogate una volta per questa partita o sempre. *Commenta i momenti chiave* scrive un commento dell'assistente su
ciascuno, in background, accanto al commento che una mossa può già avere (l'analisi di Lichess, uno scritto da lei, quello di un
annotatore), che non viene mai sostituito; *Annota la partita* scrive le valutazioni, i simboli e le linee migliori
nella notazione. Ctrl+Z annulla l'uno o l'altro.

**La storia della partita** viene scritta dal modello dell'assistente quando c'è, in background, a partire dai fatti
del resoconto: i suoi verdetti e le sue valutazioni, i momenti chiave, l'apertura, il finale e come è finita la
partita, con ciò che hanno detto le tablebase di Lichess. Ogni brano è vincolato a quei fatti dal verificatore dei
commenti: ogni mossa, valutazione e nome che cita deve venire dal resoconto. Un brano rifiutato viene riscritto;
rifiutato due volte, lascia il posto a quello predefinito. Una scheda del colore dell'assistente dice che la storia
l'ha scritta il modello e che è stata verificata, e cosa ha rifiutato il verificatore. *La versione predefinita*
mostra al suo posto la storia dei testi predefiniti, *Riscrivila* la fa raccontare al modello in un altro modo (anche
Ctrl+K), *Copiala* copia la storia mostrata. Senza il modello (non scaricato, o un altro file GGUF che non ha imparato
i commenti di RookStudio), o mentre un torneo su questa macchina occupa il processore, la storia è quella dei testi
predefiniti, come indica. Niente esce dalla macchina.

### Quanto era difficile giocare la partita
<!-- en: how-hard-the-game-was-to-play b5a22f0d -->

Una volta analizzata una partita nello spazio Scacchi (Alt+G), un breve passaggio cerca di nuovo ogni posizione fuori
dalla teoria, in background: cinque linee, 200.000 nodi, un thread, con una tabella hash vuota, così che il risultato sia
lo stesso da una macchina all'altra. Attende mentre è in corso l'analisi della Scacchiera, viene conservato con la
partita nel profilo, e viene rifatto quando la partita cambia.

Sotto la curva del resoconto, una striscia per ogni lato mostra quanto è stata difficile ciascuna delle sue posizioni
(la teoria tratteggiata, poi tranquilla, tecnica, tagliente e molto tagliente); il tooltip di una cella dice quante mosse
vi reggevano, un clic vi porta. La scheda Resoconto aggiunge, per ogni lato, le sue posizioni taglienti, la sua
precisione in esse, le mosse che vi reggevano, il suo tratto difficile più lungo, e se la sua partita è stata *facile da
giocare* (meno di un terzo delle sue posizioni taglienti) o *impegnativa*, poi una frase su chi ha avuto la partita più
difficile. Ogni momento chiave dice quante mosse vi reggevano e se ne è stata giocata una. Il dossier di un giocatore
aggiunge la sua precisione nelle sue posizioni taglienti, dalle sue partite di cui si conosce la difficoltà.

### Cosa scrive l'annotazione
<!-- en: what-the-annotation-writes f27f84d4 -->

*Annota la partita* scrive il resoconto nella notazione, ogni parola vincolata alle cifre dell'analisi:

- la valutazione dopo ogni mossa, e i simboli ?!, ? e ??, □ per una mossa unica, N per una novità;
- dopo un errore, la linea che si sarebbe dovuta giocare, che termina con la sua valutazione;
- **!** per la mossa migliore difficile da trovare (il primo passaggio del resoconto ne preferiva un'altra, ed essa
  precede la successiva di 10 punti di punteggio atteso), **!!** per un sacrificio corretto o l'unica mossa vincente,
  **!?** per un tentativo rischioso che funziona (un sacrificio o uno scacco, non la migliore, meno di un'imprecisione
  dietro, e la risposta giocata perde);
- dopo una buona mossa, un'altra che vale altrettanto (*o 9…Rh8 …*);
- nei momenti chiave, la mossa tentatrice giustamente evitata, una cattura, uno scacco o la scelta del primo passaggio
  che perde almeno quanto un errore, con la risposta che la confuta (*Non 8.Axh7+? Rxh7 9.Cg5+ Axg5*): il motore
  dell'analisi ne valuta al massimo tre per mossa;
- la nuova minaccia di matto o di un pezzo creata da una mossa (*minacciando 13.Dh7#*);
- una parola in testa alla partita per un lato che ha giocato al 90 % o più senza errori.

Ciò che scrive si sceglie sotto il suo pulsante (▾), e viene conservato per la volta successiva: la perdita da cui parte
una linea migliore (l'imprecisione, l'errore o lo svarione) e la sua lunghezza, le valutazioni, le alternative, i segni,
le mosse tentatrici, le minacce, l'elogio, e otto tipi di evidenziazioni dette con una parola dove ciascuna compare per
la prima volta (pezzi in presa, materiale non preso, pezzi intrappolati e inchiodati, posizioni taglienti, minacce di
matto, pedoni passati, attacchi doppi, pezzi forti), fino a una mossa. Una riga sotto il pulsante le riassume; *Le
impostazioni originali* le ripristina. L'annotazione si svolge in background; ciò che ha scritto un annotatore resta (una
mossa che ha giudicato mantiene il suo simbolo), e Ctrl+Z annulla l'intera annotazione.

### Una partita annotata con le partite precedenti
<!-- en: a-game-annotated-with-earlier-games 6a909a6f -->

Ctrl+K *Annota con le partite precedenti…* sulla Scacchiera per lo studio scrive nella partita ciò che hanno giocato le
partite precedenti della sua linea. Un foglio prende il posto delle mosse: ciò che verrà scritto compare in blu in
un'anteprima della notazione, con le impostazioni accanto (sotto quando la colonna è stretta), e una riga dice cosa
viene letto (*Cerca in I miei database: 3 database, 2.400.000 partite*). I database vengono letti in background, con le
posizioni lette finora; Esc annulla. **Invio** scrive tutto, **Esc** torna indietro. Ctrl+Z annulla tutto in una volta,
e *Ripulisci la partita…* rimuove in seguito le varianti e i commenti.

- **Le deviazioni, come brevi varianti** (proposto). La linea della partita viene percorsa dalla sua prima mossa fino
  alla sua novità. A ogni mossa in cui le partite precedenti hanno giocato un'altra mossa più spesso di quella della
  partita (a parità la partita resta sulla strada maestra: non viene scritto niente), la partita più forte di un'altra
  mossa (l'Elo medio dei giocatori, poi la più recente, come dice la scheda Riferimenti), quando ha un Elo superiore a
  quello dei giocatori della partita (qualsiasi partita quando la partita non ha Elo), ha le sue mosse successive
  scritte come variante, sei semimosse per impostazione predefinita, che termina con i suoi giocatori, l'anno e il
  risultato: *(6.Be2 cxd4 7.cxd4 Nh6 8.b3 Nf5 Sorel – Vidal, 2019, ½-½)*. Le mosse sono contate in ogni fonte, anche
  nei maestri di Lichess. Al massimo una per mossa. Alla novità, la partita più recente che aveva raggiunto la
  posizione, qualunque sia la sua forza, *l'ultima partita nota qui*. Una variante che la partita ha già, con la stessa
  prima mossa, viene lasciata com'è.
- **Le partite seguite, come commenti.** Più breve da leggere: dove la partita più forte che aveva seguito la linea fino
  a quel punto smette di seguirla, il suo nome dopo l'ultima mossa che avevano in comune, *finora: Kovacs – Ibarra,
  2022, 1-0*; poi la successiva più forte che la segue ancora, fino alla novità.

In entrambi i casi, la novità riceve **N**: la prima mossa che nessuna partita precedente aveva giocato, a meno che una
partita precedente non abbia raggiunto la posizione dopo di essa con altre mosse, come dice la teoria del resoconto; una
mossa che ha già N ne conserva una sola. Un commento prima della prima mossa dice fin dove è arrivata la teoria:
*Partite precedenti (I miei database): 1.860 partite fino a 10…Kb8; la partita esce dalla teoria a 11.Bh3.* Una mossa di
teoria è una mossa giocata da almeno cinque partite precedenti (un'impostazione, da 1 a 100). I commenti sono scritti
come testo semplice, o nella lingua dell'interfaccia dove il commento ha già lingue segnate (si veda [Un commento in più
lingue](#un-commento-in-più-lingue)). Un clic sui giocatori di un riferimento apre la loro partita, quando viene da uno
dei suoi database.

**Precedenti** significa giocate prima della data della partita, confrontando ciò che dicono entrambe le date: una
partita dello stesso anno senza il mese non viene contata; una partita senza data conta come precedente, e una partita
da annotare senza data prende ogni partita. La partita stessa e le sue copie non contano mai: il suo stesso record, una
partita del suo anno che da sola ha giocato la sua novità e, per una partita senza data, una partita degli stessi
giocatori e della stessa lunghezza. All'inizio dell'apertura, le posizioni raggiunte da più di un decimo delle partite
(o da più di 50.000) non hanno riferimenti: la partita più forte lì ha giocato un'altra apertura, e la scheda Albero
dice di più.

**Cerca in.** *I miei database* (ognuno dei suoi database della pagina Database), *Un database scelto…* (uno in più, o
da solo: quello di un torneo, un file aperto, uno dei suoi), e *Lichess · Masters* una volta collegato il suo account
Lichess, senza spunta per impostazione predefinita. Ai maestri si chiede con una richiesta per ogni posizione della
linea e una in più per ogni riferimento scritto, una alla volta, e il foglio le conta (*Lichess Masters: 23
richieste*). A Lichess va solo il FEN della posizione, con il suo token, e niente dei suoi database; vengono contate le
partite dei maestri degli anni precedenti a quello della partita. Se Lichess smette di rispondere, il foglio dice dove
e perché, e i suoi database proseguono da soli. Il comando viene rifiutato mentre una delle sue partite è in corso su
Lichess. Senza database, il foglio lo dice e propone di sceglierne uno. Le impostazioni vengono conservate per la volta
successiva; *Le impostazioni originali* le rimette.

**Molte partite.** Nella lista Database, Ctrl+K *Annota con le partite precedenti…* fa lo stesso per le partite scelte,
il filtro o l'intero database, con le stesse impostazioni, in background con il suo avanzamento e *Annulla*. Oltre
1.000 partite viene prima conservata una versione del database; Ctrl+Z la annulla in un solo gesto. Lichess non viene
proposto lì: una richiesta per ogni posizione di ogni partita sarebbero troppe. Quando il database annotato è uno di
quelli letti, ogni partita conta le altre secondo la loro data, mai se stessa.

Altri programmi chiamano queste partite partite di riferimento, e la prima mossa che nessuna partita precedente aveva
giocato una novità (TN).

### Ogni mossa spiegata
<!-- en: every-move-explained 5f600fec -->

*Spiega ogni mossa*, nella scheda *Resoconto* (o Ctrl+K), dà a ogni mossa della partita una riga, nella scheda
*Spiegazioni* accanto alle mosse; senza resoconto, la partita viene prima analizzata (Alt+G), e le sue mosse spiegate
una volta finito il resoconto. Le righe arrivano in background, ciascuna appena è scritta, con quante ne sono fatte e
*Annulla*; quelle scritte restano, e *Spiega il resto* le completa più tardi.

- **La teoria** è raggruppata: una riga per ogni nome di apertura raggiunto dalle sue mosse, tre al massimo, con le
  partite dei suoi database che hanno raggiunto la sua ultima posizione (*teoria, 61.204 partite dei suoi database*).
- **Una mossa troppo semplice per dire di più** è detta in una parola: *Forced recapture.*, *The only legal move.*
- **Le altre** ricevono una frase del modello dell'assistente, scritta a partire dai fatti della posizione, con la sua
  grammatica che gli permette di nominare solo mosse legali, e ogni frase letta dal verificatore; una frase che il
  verificatore rifiuta viene sostituita da quella predefinita, e passando il mouse su *frase predefinita: il
  verificatore ha rifiutato la frase del modello* si vede il perché. Senza il modello, le scrivono le frasi
  predefinite; quando non hanno niente da dire, lo fanno le parole del resoconto stesso (*The engine preferred
  14…Bf5.*).

Ogni riga dice da dove viene: teoria, il modello, una frase predefinita, una parola, il resoconto. *Ogni mossa*, *Le
mosse che contano* (le mosse segnate, le uniche mosse, i punti di svolta, la novità) e *I momenti chiave* scelgono
quali mostrare; un clic va alla mossa. Il riepilogo le conta e dà il tempo che richiede una mossa, tra fatti raccolti
e frase del modello verificata: circa un quarto di secondo per la frase su una GPU, circa 3 secondi per mossa su un
processore condiviso con altro lavoro (32 mosse spiegate in un minuto e mezzo). Sono conservate con il resoconto,
accanto alle mosse, mai nella partita: *Scrivile nella partita* le rende commenti dell'assistente, segnati come suoi
nel PGN, accanto al commento che una mossa ha già, che non viene mai sostituito; Ctrl+Z li toglie tutti. Niente esce
dalla macchina. Bloccate mentre una delle sue partite si gioca su Lichess, nascoste durante una partita contro un
motore fino alla sua fine.

### La visita guidata e «Perché no?»
<!-- en: the-guided-visit-and-why-not f67b11ea -->

*Visita guidata*, nella scheda *Resoconto* (o Ctrl+K), la accompagna attraverso i momenti chiave del resoconto uno
dopo l'altro (le sue mosse segnate quando non ne ha): la scacchiera mostra la posizione prima della mossa della
partita, e chiede *Prima di vedere il perché: cosa avrebbe giocato?* Giochi la mossa sulla scacchiera o la digiti; niente
viene mostrato prima della sua risposta, né la valutazione, né una freccia, né la notazione della partita, e Spazio
dice *Non lo so*. Poi la sua risposta viene giudicata come *Indovina le mosse* giudica un tentativo (si veda [Indovinare
le mosse](#indovinare-le-mosse)): la mossa del motore 3 punti, una mossa altrettanto buona 2, una giocabile 1,
altrimenti 0, secondo il motore dell'analisi, un secondo per ciascuna; la scacchiera mostra la sua mossa in blu, quella
del motore in verde e quella della partita in arancione, con una spiegazione che si attiene ai fatti del resoconto e
ciò su cui si basa (il motore del resoconto e la sua linea, i fatti delle posizioni). Invio va al momento successivo,
*Vedi la linea* gioca la linea del motore sulla scacchiera, Esc ferma. Una risposta sbagliata, nessun punto o *Non lo
so*, diventa una scheda del ripasso di oggi, come i suoi errori (si veda [I suoi errori come
esercizi](#i-suoi-errori-come-esercizi)): la posizione, con la mossa del motore da trovare.

**Perché no?** (Alt+Q) pone la domanda *Confronta* dell'assistente (si veda [Domande](#domande)) con un tasto, ovunque
compaia una mossa: dopo una mossa provata sulla scacchiera (una variante, come sempre), mette a confronto la mossa con
quella della partita; sulla mossa stessa della partita, la migliore del resoconto con essa; il tasto destro su una
linea di un motore nella scheda Analisi, o su una mossa della scheda Albero, propone *Perché non …?*; nella visita
guidata, *Perché non un'altra mossa?* mette a confronto la sua risposta, o la mossa della partita, con quella del
motore. La risposta arriva nella scheda Domande (nella visita, sotto di essa): il motore dopo ciascuna delle due mosse
(un thread, 300.000 nodi per posizione), i fatti di entrambe le posizioni, le partite e il punteggio dei suoi database,
la continuazione; *Aggiungi alla notazione* la scrive, come per qualsiasi domanda. Nessuna conversazione libera:
l'assistente risponde ciò che stabiliscono il motore, i suoi database e i fatti. Entrambe sono bloccate mentre una
delle sue partite si gioca su Lichess, e nascoste durante una partita contro un motore fino alla sua fine.

### Esportare e stampare
<!-- en: exporting-and-printing c7485950 -->

*Esporta…* sotto la Scacchiera per lo studio, accanto a *Copia FEN* e *lichess.org…*, apre il pannello Esporta al posto
della pagina; Esc vi torna. I suoi formati sono dei chip in cima, con quello scelto l'ultima volta già scelto
(<kbd>Ctrl</kbd>+<kbd>Pag↓</kbd> e <kbd>Ctrl</kbd>+<kbd>Pag↑</kbd> li scorrono); a sinistra mostra il file come sarà, a
destra cosa ci va dentro, e ogni formato conserva le sue impostazioni per la volta successiva. Invio salva: la finestra
di dialogo del sistema si apre nella cartella scelta l'ultima volta. Tutto è fatto da RookStudio, sul suo disco: niente
viene inviato da nessuna parte (condividere una partita su lichess.org spetta a *lichess.org…*, si veda [Posizioni e
partite verso Lichess](#posizioni-e-partite-verso-lichess)).

- **Pagina HTML**: un solo file con tutto dentro, che si apre senza Internet, anche su un telefono, e si può inviare
  così com'è. La scacchiera con i colori e i pezzi dell'app, le mosse, i loro commenti e le varianti; un clic su una
  mossa la mostra, anche in una variante, con le frecce e le case disegnate a quella mossa; <kbd>←</kbd> <kbd>→</kbd>
  <kbd>Inizio</kbd> <kbd>Fine</kbd> scorrono le mosse e <kbd>F</kbd> ruota la scacchiera. Ciò che contiene si spunta:
  i commenti, le varianti, le frecce e le case, i commenti dell'assistente (segnalati come suoi), le valutazioni e la
  loro curva, gli orologi. Il suo peso viene stimato prima di salvarla. Dalla pagina Database, o dalla pagina
  Scacchiera quando la sua partita è stata aperta dalla lista di un database, la pagina contiene questa partita o le
  partite del filtro, scelte in un elenco in cima (<kbd>Pag↑</kbd>, <kbd>Pag↓</kbd>); oltre 200 partite sarebbe troppo
  pesante da aprire, e il pannello chiede: una pagina per partita in una cartella, con il loro elenco (`index.html`), o
  le prime 200. Una partita con un video, una lezione o immagini nei suoi commenti viene salvata come cartella: la
  pagina, `index.html`, che riproduce la partita al passo con il suo video o la sua lezione, e accanto i suoi media (si
  veda [Un video accanto alla partita](#un-video-accanto-alla-partita), [Una lezione registrata sulla
  scacchiera](#una-lezione-registrata-sulla-scacchiera)). Una partita con commenti in più lingue mostra la lingua del
  browser del lettore.
- **Diagramma, PNG o SVG**: la posizione mostrata, con le frecce e le case disegnate a quella mossa (il tasto destro),
  le coordinate, un punto accanto al bordo del lato al tratto, il Nero in basso quando tocca al Nero (se spuntato),
  l'ultima mossa (se spuntato) e una didascalia sotto la scacchiera, che inizia come *Muove il Bianco* e si scrive come
  vuole (*Il Bianco muove e vince*). Con i colori dell'app, o in bianco e nero per la stampa. Il PNG è largo 480 pixel,
  o il doppio per uno schermo ad alta densità; l'SVG non ha dimensione e si disegna nitido a qualsiasi dimensione.
  *Copia l'immagine*, o <kbd>Ctrl</kbd>+<kbd>Maiusc</kbd>+<kbd>C</kbd> da qualsiasi punto della pagina Scacchiera (e
  *Copia il diagramma* nella tavolozza dei comandi), mette il PNG negli appunti, per un messaggio o un documento.
- **GIF o video**. La GIF, breve, per un messaggio o un forum: la partita con i colori dell'app, da una mossa a un'altra
  (*Solo da … a …* per un tratto), un fotogramma per mossa alla velocità scelta, l'ultimo tenuto più a lungo; i nomi dei
  giocatori e il risultato in una fascia, la mossa sotto la scacchiera, l'ultima mossa evidenziata e le frecce della
  partita, come spuntato. Viene creata in background, con il suo avanzamento e *Annulla*, e il suo peso stimato prima:
  sopra i 2 MB, il pannello dice che è pesante per un messaggio o un forum, e propone un tratto o una dimensione più
  piccola. Il video, un MP4: veda [Una partita in video](#una-partita-in-video).
- **Foglio di esercizi**: posizioni da risolvere, su carta (veda [Fogli di esercizi e
  formulari](#fogli-di-esercizi-e-formulari)).
- **Testo e Word**: la partita per un Suo documento (veda [Layout di pagina, Word e codici
  QR](#layout-di-pagina-word-e-codici-qr)).
- **Stampa · PDF**: un PDF creato da RookStudio, identico su ogni sistema, con l'anteprima che è la pagina esatta. *Apri
  per stampare* (Invio, <kbd>Ctrl</kbd>+<kbd>P</kbd>) lo passa al lettore del sistema, che stampa; *Salva il PDF…* lo
  conserva dove sceglie. La carta è A4 o Letter, secondo la lingua e il paese del sistema, o come scelto. Una partita si
  stampa su una o due colonne, con le intestazioni in cima alla pagina, con diagrammi ai suoi momenti chiave (gli errori
  del resoconto, altrimenti le mosse segnate !!, ??, ? e !), a ogni commento con frecce o case (o `[#]`, o un diagramma
  segnato con Ctrl+D), ogni 10 mosse, o nessuno; i commenti dell'assistente e le valutazioni accanto alle mosse quando
  spuntati; le immagini dei commenti sotto di essi; un commento scritto in più lingue nella lingua dell'interfaccia o in
  tutte (*Commenti in*). Il suo testo si può selezionare e copiare: i suoi caratteri sono incorporati, Inter o Source
  Serif, e il carattere cinese del sistema quando la pagina ha caratteri cinesi. Quando il sistema non ha un lettore di
  file PDF, il PDF viene salvato e si apre la sua cartella.
- **PGN**, dalla pagina Database: la partita scelta o le partite del filtro. *Scrivi i nomi nelle partite*
  (disattivato all'inizio, le partite come sono state lette) scrive il Bianco e il Nero come li ha la tabella dei nomi
  del database (si veda [Nomi dei giocatori](#nomi-dei-giocatori)), con gli ID FIDE e i titoli dei giocatori quando li
  conosce; il database stesso non cambia. *Cosa conserva* lascia fuori i commenti, le varianti, i simboli, le frecce e
  le case, le valutazioni e i tempi dell'orologio o le domande di allenamento (si veda [Ripulire una
  partita](#ripulire-una-partita)). Le partite del filtro di un database con un'introduzione iniziano con essa, il
  commento di una partita senza mosse, finché *Prima la sua introduzione, come partita senza mosse* è spuntato (si veda
  [I testi di un database](#i-testi-di-un-database)).

Ciò che un'esportazione mostra nomina i giocatori come fa la tabella dei nomi, come li mostra la lista delle partite. Le
pagine HTML e i PDF finiscono con l'avviso dei pezzi disegnati (*Cburnett*, licenza BSD 3-clause; *Chessnut*, Apache
2.0; *Celtic* e *Fantasy*, MIT; *Merida*, GPL 2 o successiva); il PNG di un diagramma lo porta nel suo testo, il suo SVG
in un commento.

*Stampa…* c'è anche dove c'è qualcosa da leggere su carta: un repertorio nella pagina Aperture (ogni linea sotto quella
da cui si separa, un diagramma a ogni diramazione, le sue note, e la copertura e le lacune del repertorio in appendice, quando
misurate; un repertorio vuoto non ha niente da stampare, prima metta una stella alle sue mosse nella scheda Albero), il
dossier di un giocatore, un rapporto sull'apertura e la tabella incrociata di un torneo (su pagine orizzontali, con
tutti i giocatori; la classifica, i match, le scacchiere e i giocatori di un torneo a squadre, i turni match per match di
un torneo a eliminazione diretta). Il dossier, il rapporto e la tabella incrociata hanno anche *Pagina HTML*: lo stesso
contenuto come pagina a sé, con le loro linee rigiocabili su una scacchiera accanto al testo. I testi di un database
diventano un PDF o una pagina dalla loro scheda o da un testo letto (*Esporta…*, *Stampa…*): prima i testi, poi le
partite a cui rimandano, ogni collegamento seguito dal numero della sua partita nel documento (si veda [I testi di un
database](#i-testi-di-un-database)). La Scacchiera dello spazio Motori
mantiene le sue esportazioni (*Copia PGN*, *Salva la partita in PGN…*).

### Fogli di esercizi e formulari
<!-- en: worksheets-and-score-sheets be47e50b -->

Un **foglio di esercizi** stampa quattro, sei, nove o dodici posizioni per pagina, con un titolo, una riga per il nome e
la data e due righe per rispondere. *Foglio di esercizi…* si trova su una collezione di esercizi e su *I miei errori*
(veda [Collezioni di esercizi](#collezioni-di-esercizi) e [I suoi errori come esercizi](#i-suoi-errori-come-esercizi)),
e *Foglio di esercizi*, tra i formati del pannello Esporta, prende i diagrammi segnati di una partita o le partite del
filtro. *Scegli…* tiene o scarta ogni posizione (un clic, o Spazio). Vengono così come sono, prima le più facili, o
mescolate: *Mescola di nuovo* dà un altro foglio con le stesse posizioni, per un secondo gruppo.

Le soluzioni sono su una pagina a parte alla fine, da tenere o da dare più tardi; o come codice QR accanto a ogni
posizione, che contiene la soluzione stessa (un telefono la mostra senza Internet); o non date. Le posizioni senza
soluzione sono contate, con *Scartale*.

*Diagramma, PNG o SVG* salva anche più diagrammi in una volta: i diagrammi segnati di una partita, uno ogni qualche
mossa, o le partite del filtro alla posizione trovata. Una nuova cartella riceve le immagini, numerate in ordine, e
niente viene sovrascritto; oppure *Un solo PDF, sei per pagina…*.

**Formulari**: *Formulari…* sopra la tabella incrociata di un torneo li stampa con i nomi di un turno, o compilati con
le mosse giocate; Ctrl+K *Formulari vuoti…* ne stampa di vuoti. Due su una pagina A4, da tagliare, o uno; 40, 60 o più
mosse per formulario, una colonna per il tempo se vuole. Una partita più lunga del suo formulario continua su un
secondo.

### Layout di pagina, Word e codici QR
<!-- en: page-layout-word-and-qr-codes f01a17f4 -->

*Layout di pagina*, tra le impostazioni di un PDF, offre *Normale*, *Densa* e *Caratteri grandi*. *Cambia…* regola la
carta, il carattere (Inter, o Source Serif, con grazie), la dimensione del testo, i margini, 10 mm in più sul bordo
interno per rilegare, una Sua intestazione su ogni pagina e i numeri di pagina; *Conserva questo layout con un nome…*
aggiunge il Suo agli altri (un clic destro lo toglie). Ogni tipo di documento, una partita, un repertorio, un foglio di
esercizi, conserva il proprio.

Un repertorio si stampa in varianti o **come tabella**: una riga per variante, una colonna per mossa, senza ripetere una
mossa già data sopra; una tabella per ogni ramo, o una sola, con le Sue note nell'ultima colonna se vuole.

**Testo e Word** porta una partita in un Suo documento:

- *Salva il documento Word…* scrive un `.docx`, che aprono anche LibreOffice, Pages e Google Docs: le intestazioni, le
  mosse, i commenti e diagrammi nei momenti chiave. I suoi stili hanno un nome: cambi *Scacchi mosse* nel documento e
  tutta la partita lo segue. Salvato come `.txt`, ha il solo testo;
- *Copia con la formattazione* mette la stessa cosa negli appunti, da incollare in un documento già aperto (su Windows e
  Linux);
- *Copia il testo*: il solo testo, per un messaggio.

I pezzi si scrivono con le Sue lettere, con quelle inglesi o come figurine.

**Un codice QR**, accanto a un diagramma (*della posizione* o *della partita*), o stampato con una partita: un telefono
la apre sulla scacchiera di lichess.org. Crearlo non invia nulla: le mosse sono nell'indirizzo, senza i nomi né i
commenti, e Lichess le vede quando qualcuno inquadra il codice. Una partita lunga dà un codice fitto: lo stampi largo
almeno 5 cm, o prenda quello della posizione. Una partita che non parte dalla posizione abituale ha solo quello della
posizione.

### Una partita in video
<!-- en: a-game-as-a-video 856cb9c6 -->

*Video, MP4*, nel formato *GIF o video*, filma la scacchiera con i giocatori, la mossa, il suo commento e le mosse
precedenti. L'immagine è larga, quadrata, o verticale per un telefono, da 720p a 2160p. Il cursore sotto l'anteprima
scorre le mosse.

Una mossa resta il tempo fissato, di più quando ha un commento, il tempo di leggerlo; o la partita conserva il proprio
ritmo, secondo i suoi orologi, in cinque minuti al massimo. I commenti, le frecce, l'ultima mossa, la barra di
valutazione e un titolo si spuntano. Il video è muto, a meno che non chieda i suoni delle mosse, o le mosse dette ad
alta voce quando c'è la voce della Sua lingua.

La scacchiera può essere quella 3D, vista come la mostra la pagina Scacchiera: ferma, o con la telecamera che le gira
lentamente intorno. In questo secondo caso ogni immagine è ridisegnata dalla scheda grafica, e ci vogliono molti minuti.

Il video è creato sul Suo computer, in background: può chiudere il pannello, e aspetta finché qui si gioca un torneo.
Annullato, non lascia alcun file.

## Database
<!-- en: databases e5980ed0 -->

La pagina **Database** contiene i suoi database di partite: il loro elenco a sinistra, le partite di quello scelto a
destra. Un database è una cartella a sé (`Name.fcgdb`), letta velocemente anche con milioni di partite.

### Importare partite
<!-- en: importing-games 585f61e7 -->

*Nuovo database* ne crea uno, con il nome scritto sul posto; *Aggiungi un database…* elenca una cartella di database
creata altrove, con i suoi file lasciati dove sono. *Importa in questo database…* prende un file PGN, o un file `.zst`,
`.gz` o `.zip` che ne contiene uno; un file trascinato sulla pagina va nel database scelto, o in uno nuovo con il suo
nome, e *Incolla partite* importa il testo PGN degli appunti. L'importazione gira in background a bassa priorità (un
torneo accanto non perde tempo), con il suo avanzamento, la sua velocità e *Annulla*. Le partite registrate restano se
si interrompe (ogni 262.144 partite, e alla fine), e importare di nuovo il file aggiunge solo quelle mancanti; le
partite già presenti nel database vengono escluse.

Alla fine, un riquadro sul database dice cosa è arrivato: le partite aggiunte, quelle già presenti e, tra le partite
aggiunte, quelle danneggiate (una mossa illeggibile o illegale, un testo troncato, una posizione iniziale non valida),
ciascuna conservata fino a quella mossa con il suo testo com'era; *Vedile nella lista*, o un clic su una di esse,
mostra il file alla sua riga. Le partite già presenti da un'altra fonte, la stessa partita con le intestazioni scritte
in modo diverso, vengono segnalate con *Fondile* e *Prima vedile* (si veda [Partite duplicate](#partite-duplicate)). Un
disco pieno, un'interruzione richiesta o un altro errore dicono cosa viene conservato
e cosa serve, con *Riprendi l'importazione* e *Apri la cartella del database*; un file di cui non si può proseguire la
lettura dice perché, e le partite lette prima restano. Poi viene costruito l'albero delle aperture del database, in
background. Un file PGN che inizia con un'introduzione, il commento di una partita senza mosse, la propone come
introduzione del database (si veda [I testi di un database](#i-testi-di-un-database)), e i temi delle nuove partite
vengono trovati quando lo erano quelli del database (si veda [I temi delle partite](#i-temi-delle-partite)).

Un file i cui byte non sono testo (un programma, un'immagine, un archivio che l'importazione non conosce) viene
rifiutato prima di essere letto come PGN: non viene importato niente, e un nuovo database creato per esso non viene
conservato.

Le partite delle varianti di Lichess (il loro tag `Variant`) vengono importate secondo le loro regole e conservano la
loro variante: si veda [Varianti degli scacchi](#varianti-degli-scacchi).

Anche un file EPD o FEN (`.epd`, `.fen`) viene accettato, importato o trascinato: ogni posizione diventa una partita che
parte da essa, con le sue operazioni conservate: `id` come evento della partita, i commenti da `c0` a `c9` e le altre
operazioni (`bm`, `am`…) nel suo primo commento. Le righe che non sono posizioni vengono segnalate nel rapporto.

Un database in cui un altro programma sta scrivendo (un altro RookStudio che vi importa, per esempio) si apre in sola
lettura: la lista, l'albero e le ricerche funzionano; l'importazione e il salvataggio di partite aspettano che quel
programma abbia finito. *Togli dalla lista* lascia i file di un database dove sono.

### I database veri e propri
<!-- en: the-databases-themselves eb5ce57a -->

L'elenco dei database è raggruppato per tipo: *Provvisorio*, *Le mie partite*, *Partite*, *Aperture*, *Allenamento*, poi
i tornei e i file PGN *Letti senza copia*. Un database trascinato su un altro gruppo cambia tipo; *Tipo*, sotto il suo
nome, fa lo stesso. Il **database provvisorio** della sessione è sempre in cima: le partite ci arrivano dalla lista (C,
poi *Provvisorio*), dalla Scacchiera (Ctrl+K, *Metti questa partita nel database provvisorio*) o da una ricerca, il
tempo di sistemarle prima che raggiungano il loro database; viene conservato finché non lo svuota.

F2, o *Rinomina* accanto al suo nome, rinomina sul posto il database scelto: Invio rinomina anche la sua cartella,
quando nient'altro la usa (un'importazione, l'albero delle aperture in costruzione), Esc mantiene il nome. *Descrivilo*
aggiunge una riga che dice cosa contiene, mostrata sotto il suo nome. La sua scheda elenca anche i suoi testi,
un'introduzione e articoli conservati con le sue partite (si veda [I testi di un database](#i-testi-di-un-database)).

*Cerca database…* legge la sua cartella personale e le sue sottocartelle in background (escluse le cartelle nascoste e
il profilo del programma), o un'altra cartella con *Un'altra cartella…*; elenca i database trovati, con quelli già nella
lista in grigio, e *Aggiungi i … database scelti* mette nella lista quelli spuntati, letti dove sono. *Aggiungi un
database…* elenca una cartella di database (`.fcgdb`) creata altrove, o ripristina un backup (`.zip`, si veda [Backup e
versioni](#backup-e-versioni)).

*Elimina…* (o Canc) mostra sul posto cosa se ne va: le sue partite e il suo spazio sul disco vanno nel cestino del
sistema, da cui può recuperarlo (poi *Aggiungi un database…*), ed esce dalla lista con le sue versioni; le partite
copiate in altri database vi restano. Invio lo sposta nel cestino, Esc lo tiene. Quando il cestino rifiuta (un'unità di
rete, una chiavetta USB), le viene detto perché, il database torna nella lista, e solo *Elimina definitivamente* rimuove
i suoi file, che non si possono più recuperare.

### Backup e versioni
<!-- en: backups-and-versions 304331ea -->

Una **versione** è il database com'era, conservato nel suo profilo prima di ogni grande modifica: un'importazione, una
compattazione, intestazioni modificate su più di 1.000 partite. Si conservano le ultime tre, elencate sotto il database
scelto con ciò che precedevano e le loro partite; *Ripristina come nuovo database* ne mette una nella lista accanto ad
esso, senza mai toccare il database stesso. Una versione non occupa spazio: i suoi file sono quelli del database,
collegati, poiché un database non riscrive mai un file. Un database su un disco diverso da quello del suo profilo non ne
ha (sarebbe una copia intera), e la pagina lo dice. *Anche una versione ogni giorno in cui il database cambia* ne
conserva inoltre una al giorno, per gli ultimi sette giorni.

*Backup…* scrive il database in un solo file `.zip`, in background con il suo avanzamento e *Annulla*, escluso l'albero
delle aperture (che viene ricostruito). Il file si riapre con *Aggiungi un database…*, o trascinandolo sulla pagina
Database: viene ripristinato come nuovo database, con il suo contenuto verificato, senza mai toccare l'originale. Ctrl+K
ha *Rinomina il database*, *Elimina il database…*, *Esegui il backup del database…*, *Ripristina un backup…* e *Cerca
database…*.

### I testi di un database
<!-- en: a-databases-texts 6f42795c -->

Un database conserva dei testi accanto alle sue partite: un'introduzione, panoramiche di un'apertura, lezioni, ciascuno
con collegamenti alle sue partite e alle sue posizioni. Sono file della cartella del database (`texts/`, un file
Markdown per testo, con le sue immagini accanto), quindi vanno ovunque vada il database: una copia della sua cartella,
una ridenominazione, un backup e il suo ripristino, una versione (si veda [Backup e versioni](#backup-e-versioni)).

Nella pagina Database, la scheda del database scelto li elenca sotto *I suoi testi · 3*: ↓ ne sceglie uno (↑ ↓ li
scorrono), Invio o un doppio clic lo legge, **E** lo modifica, **Alt+↑** e **Alt+↓** lo spostano nella lista, Esc non ne
sceglie nessuno (Invio riapre allora la lista delle partite). **Ctrl+N** (o *Nuovo testo… · Ctrl+N*, o Ctrl+K *Nuovo
testo in questo database*) ne scrive uno nuovo (si veda [Scrivere un testo](#scrivere-un-testo)); nelle altre pagine
Ctrl+N resta una nuova partita. *Trova parole nei suoi testi* elenca i testi che le contengono. *Esporta…* li trasforma
in un PDF o in una pagina HTML: prima i testi, poi le partite a cui rimandano, ogni collegamento seguito dal numero della
sua partita nel documento (*partita 3*, o *partita rimossa*), si veda [Esportare e stampare](#esportare-e-stampare). Un
testo eliminato viene rimesso da *Rimettilo · Ctrl+Z* sulla scheda.

**La lettura** di un testo lo mostra al posto della pagina; Esc, o *Indietro*, torna indietro. I suoi titoli, paragrafi,
grassetto e corsivo, elenchi, tabelle e immagini vengono impaginati, i suoi diagrammi disegnati come scacchiere, e i suoi
collegamenti portano altrove:

- un clic su un diagramma apre la sua posizione nella pagina Scacchiera, con la scheda Albero su questo database;
- un clic su una partita la apre nella pagina Scacchiera alla sua mossa, e *Torna al testo* riporta qui; una partita che
  il database non ha più (eliminata, o con le intestazioni cambiate nel frattempo) resta grigia, *partita rimossa*;
- un clic su una posizione la apre nella pagina Scacchiera.

Ctrl+F trova parole nel testo (Invio la successiva, Maiusc+Invio la precedente, Esc chiude la ricerca). *Modifica · E*,
*Esporta…* e *Stampa…* sono sulla riga del suo titolo.

**L'introduzione**, al massimo un testo del database, compare compressa sopra la sua lista delle partite quando la lista
si apre: il suo titolo e le sue prime tre righe, con *Leggi tutto* che la espande e *Comprimi* che la comprime di nuovo.
*Non mostrarla più* smette di mostrarla lì, per quel database: una scelta del suo profilo, il database stesso resta
com'è; il testo resta tra gli altri, *Mostra di nuovo l'introduzione sopra la lista* sulla scheda la riporta, e Ctrl+K
*Leggi l'introduzione* la legge.

**In un file PGN**, un'introduzione è il commento di una prima partita senza mosse, che gli altri programmi mostrano
così com'è. Un'esportazione PGN delle partite del filtro inizia con essa quando *Prima la sua introduzione, come partita
senza mosse* è spuntato. Un file PGN importato che inizia così (un commento lungo, o uno con un titolo o un diagramma) la
propone nella scheda dell'importazione, mai conservata senza un suo clic: *Tienila come introduzione del database*
(*Rendila l'introduzione del database* quando ce n'è già una, che resta allora tra i testi), e la partita senza mosse che
la conteneva viene segnata come eliminata; *Lasciala come partita* la conserva com'è arrivata. I testi di un database
ChessBase vengono contati alla sua importazione e lasciati fuori (si veda [Database ChessBase](#database-chessbase)).

Un database in cui scrive un altro programma ha i suoi testi in sola lettura finché quel programma non lo lascia; un
torneo o un file PGN letto senza copia non ne conserva (lo importi prima).

### Scrivere un testo
<!-- en: writing-a-text 724ff765 -->

Un testo si scrive al posto della pagina: *Nuovo testo… · Ctrl+N* sulla scheda del database, **E** su un testo scelto
lì, o *Modifica · E* mentre lo si legge. In alto, il suo titolo (*Introduzione* per il primo testo di un database),
*L'introduzione del database* (spuntata, diventa quella mostrata sopra la lista, al posto della precedente), *Salva ·
Ctrl+S* ed *Elimina…*. Il sorgente è a sinistra, come lo digita, e la sua anteprima a destra, come si leggerà.

I pulsanti sopra il sorgente scrivono al cursore:

- *Titoletto*: `## ` all'inizio della riga;
- *Diagramma della posizione della Scacchiera · Ctrl+D*: la posizione della pagina Scacchiera adesso, disegnata come
  scacchiera dove si trova il cursore (in grigio per la partita di una variante);
- *Collegamento alla partita scelta · Ctrl+L*: la partita scelta nella lista di questo database, altrimenti la partita
  della Scacchiera quando viene da questo database, alla mossa mostrata; la riga sotto i pulsanti la nomina (*La partita
  scelta: …*);
- *Collegamento alla posizione della Scacchiera*: parole che aprono la posizione della Scacchiera, *questa posizione*,
  che lei cambia nel sorgente con parole sue.

Il testo è Markdown: `**bold**`, `*italic*`, `- ` all'inizio di una riga per un elenco, `## ` per un titolo,
`![A caption](picture.png)` per un'immagine messa nella cartella `texts` del database. I pulsanti scrivono tre segni
propri di RookStudio, che gli altri programmi mostrano così come sono scritti:

```
[diagram 8/8/4k3/8/2K5/8/3P4/8 w - - 0 1]
[%rs game "the game of round 5" "Club 2026" 41 "Duval, Anne" "Lindqvist, Erik" "2026.03.14" "5" 23]
[%rs position "this position" "8/8/4k3/8/2K5/8/3P4/8 w - - 0 1"]
```

un diagramma su una riga a sé, una partita (le sue parole, il suo database, il suo numero, i suoi giocatori, data e
turno, la semimossa a cui si apre; una partita il cui numero è cambiato viene ritrovata dalle sue intestazioni), e una
posizione. Ctrl+Z annulla, compreso ciò che hanno scritto i pulsanti.

Ctrl+S salva (*Salvato.*). Esc, o *Indietro*, esce; con modifiche non salvate chiede prima sul posto: *Salva ed esci ·
Invio*, *Esci senza salvare*, o *Continua a scrivere · Esc*. Anche *Elimina…* chiede (*Eliminare «Piani della
Najdorf»?*): *Elimina · Invio* toglie il suo file dalla cartella del database, *Tienilo · Esc* lo tiene; sulla scheda del
database, Ctrl+Z lo rimette.

### File dal file manager
<!-- en: files-from-the-file-manager b12bbff1 -->

Un doppio clic su un file `.pgn`, `.fen` o `.epd` può aprire RookStudio: una partita sulla Scacchiera, più partite nella
pagina Database, lette senza copia (*Importa in un nuovo database* le copia in un solo gesto); più posizioni vengono
importate in un nuovo database con il nome del file. I tipi si scelgono al primo avvio (`.pgn` spuntato), e poi in
*Impostazioni*, *File*. Su Windows, RookStudio viene scritto nelle impostazioni del suo account:
diventa il programma dei tipi che nessun altro programma ha, e *Apri con* lo propone per gli altri. Su Linux, viene
dichiarato al suo desktop (un file desktop nelle sue applicazioni, i tipi FEN ed EPD), e il file manager lo propone: lo
sceglie lei. Su macOS, l'applicazione dichiara i tipi da sola. Un file dato sulla riga di comando
(`rookstudio game.pgn`) si apre allo stesso modo.

### La lista delle partite
<!-- en: the-game-list 4351c6a6 -->

La lista dà per ogni partita il numero, i giocatori, l'Elo, il risultato, l'evento, la data, il codice ECO e la
lunghezza; un clic su un'intestazione di colonna la ordina. Le grafie di un giocatore unite nella tabella dei nomi del
database (si veda [Nomi dei giocatori](#nomi-dei-giocatori)) compaiono sotto il nome del giocatore, e sotto il mouse il
nome dice come lo scrive la partita. Il filtro rapido in alto accetta parole libere: giocatori, evento, anno, codice
ECO, risultato (`carlsen 2024 B90`). ↑ ↓ scorrono la lista e la partita scelta compare accanto, su una piccola
scacchiera con le sue mosse; Invio o un doppio clic la apre nella pagina Scacchiera. Milioni di partite si scorrono e si
ordinano all'istante. **Partite**, **Tornei**, **Giocatori**, **Annotatori**, **Fonti**, **Squadre** e **Temi**,
accanto al nome del database sopra la lista (da Alt+1 ad Alt+7), passano dalle sue partite ai suoi nomi e ai temi delle
sue partite (si veda [Giocatori, annotatori, fonti e squadre](#giocatori-annotatori-fonti-e-squadre), [Tornei e tabelle
incrociate](#tornei-e-tabelle-incrociate) e [I temi delle partite](#i-temi-delle-partite)). L'introduzione di un
database compare compressa sopra la sua lista (si veda [I testi di un database](#i-testi-di-un-database)).
*Esporta…*, dopo il conteggio delle partite, trasforma la partita scelta o le partite del filtro in una pagina da
rigiocare, una GIF animata, un PDF o un file PGN, con i nomi dei giocatori della tabella dei nomi scritti al suo interno
se richiesto (si veda [Esportare e stampare](#esportare-e-stampare)). *Estrai esercizi…*, nella barra della lista, fa
trovare al motore in background le posizioni di queste partite in cui una mossa vince o salva la partita, una collezione
da risolvere (si veda [Esercizi da un database](#esercizi-da-un-database)).

### Scegliere partite
<!-- en: choosing-games a168e0d6 -->

Ctrl+clic aggiunge una partita a quelle scelte o la toglie, Maiusc+clic sceglie tutte le partite a partire dall'ultima
cliccata, Spazio la partita sotto il cursore, Ctrl+A tutte le partite del filtro; una barra sopra la lista dice quante
sono scelte. Ciò che segue agisce sulle partite scelte, altrimenti sulla partita sotto il cursore. **C** le copia in un
altro database (o in *Provvisorio*), **D** le sposta, in background con il loro avanzamento. **Canc** le elimina: una
partita eliminata resta nel database, in grigio sotto il chip *Eliminate* della barra (che le mostra o le nasconde), e
Invio su di essa la ripristina; *Compatta il database* rimuove definitivamente le partite eliminate (si veda
[Manutenzione](#manutenzione)). **K** le contrassegna, **E** ne modifica le intestazioni, **N** le ripulisce (si veda
[Ripulire una partita](#ripulire-una-partita)), **Ctrl+T** le archivia in un suo tema (si veda [I suoi
temi](#i-suoi-temi)). Ctrl+Z annulla l'ultima di queste modifiche, e le partite copiate vengono tolte dal loro nuovo
database.

### Colonne della lista
<!-- en: columns-of-the-list 1411b757 -->

*Colonne…*, sopra la lista, mostra o nasconde le colonne che non ci sono per impostazione predefinita: luogo, turno,
annotatore, apertura, cadenza, note, Elo medio, la variante (si veda [Varianti degli scacchi](#varianti-degli-scacchi)),
i primi tre temi della partita (si veda [I temi delle partite](#i-temi-delle-partite)). Ogni database conserva le sue
colonne, il loro ordine e le loro larghezze, così come le lascia.

### Contrassegni e posizioni critiche
<!-- en: marks-and-critical-positions 538f0092 -->

I **contrassegni** di una partita dicono cosa è per lei: partita migliore, partita decisiva, partita modello, novità,
teoria d'apertura, tattica, strategia, finale, e una bandierina arancione. K apre il loro menu sulle partite scelte, e
una cifra da 1 a 9 mette o toglie un contrassegno; la colonna *Contrassegni* li mostra come punti, e l'anteprima li
nomina. Sono scritti nel PGN della partita come tag leggibile (`[Marks "model novelty"]`), e le medaglie di un database
ChessBase importato vi vengono riportate.

Una **posizione critica** si segna sulla Scacchiera: Alt+K sulla posizione (Ctrl+K, *Segna questa posizione come
critica*). Viene conservata nella partita come le sue frecce, e l'anteprima della lista delle partite elenca le
posizioni critiche della partita scelta.

### Giocatori, annotatori, fonti e squadre
<!-- en: players-annotators-sources-and-teams b0ec75c4 -->

La scheda **Giocatori** elenca i giocatori del database con le loro partite, il punteggio, i rating e gli anni; ↑ ↓ ne
scelgono uno, Invio mostra le sue partite nella lista, **D** apre il suo dossier, **F** la sua scheda FIDE, **N** unisce
un'altra grafia del suo nome in *Nomi dei giocatori* (si veda [Nomi dei giocatori](#nomi-dei-giocatori)).
**Annotatori**, **Fonti** e **Squadre** elencano quei nomi con le loro partite: Invio mostra le partite; due grafie di
uno stesso nome si scelgono con Ctrl+clic o Spazio, poi **F** le fonde, e ogni partita dell'altra grafia viene riscritta
con quella tenuta (*Tieni l'altra grafia* le scambia), con Ctrl+Z che annulla.

### I temi delle partite
<!-- en: themes-of-the-games 2a9eea9f -->

**Temi**, la settima scheda sopra la lista di un database (Alt+7, o Ctrl+K *Temi di questo database*), ordina le sue
partite secondo ciò che vi accade: diciotto temi che RookStudio trova dalle sole mosse, senza motore, e un albero tutto
suo (si veda [I suoi temi](#i-suoi-temi)).

La prima volta che la scheda mostra un database, le sue partite vengono esaminate in background, sui core che la
macchina lascia liberi, con il loro avanzamento, *Pausa* e *Annulla*; i temi trovati compaiono man mano che arrivano. Un
core esamina circa 165.000 partite al secondo: un database di cinque milioni di partite richiede circa mezzo minuto. Ciò
che viene trovato è conservato accanto al database, come la sua tabella dei nomi, e segue le sue copie, i suoi backup e
le sue versioni; niente viene scritto nelle partite. Le partite che un'importazione aggiunge a un database i cui temi
sono stati trovati vengono esaminate alla sua fine; quelle sostituite o rimesse, la volta successiva che la scheda mostra
il database; e quando una nuova versione di RookStudio cambia le regole, ogni partita viene esaminata di nuovo.
Un'esecuzione annullata conserva ciò che ha trovato (*12.000 delle sue 48.000 partite esaminate*, *Esamina le altre*).
Un database in cui scrive un altro programma ha i suoi temi trovati solo per la sessione.

A sinistra, i temi per gruppo, ciascuno con le sue partite, poi *I suoi temi*; ↑ ↓ ne scelgono uno, e la regola di un
tema compare sotto il cursore. Al centro, il tema scelto: le sue partite e la loro quota nel database, poi il punteggio
del lato che lo aveva rispetto al punteggio del Bianco nel database (*Il lato che lo aveva: +512 =401 −397, 54,4 % (il
database: 52,8 % per il Bianco). Con il Bianco 56,1 %, con il Nero 51,9 %.*), o, per un tema dell'intera scacchiera
(arrocchi eterogenei, un centro aperto, un finale…), il punteggio del Bianco nelle sue partite. Poi:

- *Apri queste partite · Invio*: la lista con solo queste partite;
- *Cerca con questo tema · Ctrl+F*: il pannello di ricerca con il suo criterio *Tema* impostato su di esso, per
  aggiungere altri criteri;
- *Albero di queste partite*: la scheda Albero della Scacchiera su queste partite, le loro mosse dalla sua posizione per
  anno e per rating (si veda [L'albero di un filtro, per anno e per Elo](#lalbero-di-un-filtro-per-anno-e-per-elo)).

| Gruppo | Tema | Trovato quando |
|---|---|---|
| L'attacco | Attacco al re | Tre o più pezzi di un lato, tra cui la donna, attaccano le case intorno all'altro re (quella dove sta e quelle vicine) per tre mosse di fila, tra le mosse 9 e 40 |
| | Arrocchi eterogenei | Il Bianco ha arroccato su un'ala e il Nero sull'altra, con le donne ancora sulla scacchiera |
| Materiale dato | Sacrificio vincente | Una cattura o uno scacco di un lato al massimo un pedone sotto, dopo cui resta sotto di due pedoni o più per le due risposte successive dell'avversario (un pezzo minore conta 3, una torre 5, una donna 9), seguita entro due mosse da un suo scacco, in una partita che ha vinto entro venti mosse |
| | Gambetto | Nelle sue prime dieci mosse un lato ha spinto un pedone subito catturato, ed era ancora sotto di un pedone o più cinque mosse dopo |
| I pedoni | Pedone isolato di donna | Un pedone in d4 (d5 per il Nero) senza pedone c né e del suo lato, mentre l'altro lato non ha pedone d ma un pedone c o e, mantenuto otto mosse di fila tra le mosse 12 e 30 |
| | Carlsbad | d4 contro d5, il lato senza pedone c (con il pedone e nella sua casa iniziale o avanzato di un passo) contro il lato senza pedone e (con il pedone c nella sua casa iniziale o avanzato di un passo), per cinque mosse di fila |
| | Morsa di Maroczy | Pedoni in c4 ed e4 senza pedone d, contro un pedone d in d6 o d7, nessun pedone c e nessun pedone e oltre e5, per cinque mosse di fila |
| | Riccio | Pedoni in a6, b6, d6 ed e6 (a3, b3, d3 ed e3 per il Bianco) senza pedone c, contro pedoni in c4 ed e4 e nessun pedone d, per cinque mosse di fila |
| | Attacco di minoranza | Dopo una struttura Carlsbad, il lato senza pedone c porta il pedone b in b5 (b4 per il Nero) mentre d4 fronteggia ancora d5 e il pedone c dell'altro lato è nella sua casa iniziale o avanzato di un passo |
| I pezzi | Coppia degli alfieri | Un lato conserva entrambi gli alfieri contro un avversario che non li ha entrambi, per dieci mosse di fila dalla mossa 11 |
| | Alfieri di colore contrario | Ogni lato ha un solo alfiere, su case di colore opposto, per cinque mosse di fila |
| | Fianchetto | Un alfiere sulla seconda casa del cavallo (g2, b2, g7 o b7) dietro il pedone del cavallo avanzato di un passo, per cinque mosse di fila |
| Il centro | Centro aperto | Nessun pedone sulle colonne d ed e, per otto mosse di fila tra le mosse 9 e 40 |
| | Centro chiuso | I pedoni d ed e del Bianco bloccati ciascuno da un pedone nero proprio davanti, per otto mosse di fila tra le mosse 9 e 40 |
| Senza le donne | Mediogioco senza donne | Nessuna donna sulla scacchiera da prima della mossa 26, ogni lato con due torri e un pezzo minore o l'equivalente (13 in pezzi), il materiale pari entro un pedone, per cinque mosse di fila |
| I finali | Finale di torre | Solo re, torri e pedoni, almeno una torre ciascuno, per due mosse di fila o alla fine della partita |
| | Finale di pezzi minori | Solo re, alfieri, cavalli e pedoni, almeno un pezzo minore ciascuno, per due mosse di fila o alla fine della partita |
| | Finale di pedoni | Solo re e pedoni, per due mosse di fila o alla fine della partita |

Le regole chiedono che un tema duri, così che uno svarione di una partita veloce non venga letto come un piano: su un
mese di partite di Lichess (CC0, per lo più blitz), l'attacco al re è stato trovato in circa il 3 % di esse, un
sacrificio vincente nel 6 %, un fianchetto nel 30 %. L'attacco al re, un sacrificio, un gambetto, le formazioni
pedonali, la coppia degli alfieri e un fianchetto appartengono al lato che li aveva, e una partita può averli per
entrambi i lati; gli altri temi sono dell'intera scacchiera.

Altrove: la colonna *Temi* della lista (*Colonne…*) dà i primi tre temi di ogni partita, quelli trovati e poi i suoi, e
l'anteprima della partita scelta una riga *Temi:*. La scheda **Intestazioni** della ricerca ha un criterio *Tema*:
*Qualsiasi*, un tema trovato, o uno dei suoi; per un tema di un lato, *in entrambi i casi*, *il lato che lo aveva ha
vinto* o *il lato che lo aveva ha perso*. Una ricerca salvata lo conserva (si veda [Cercare](#cercare)). Il dossier di
un giocatore dà il suo punteggio per tema (si veda [Lo stile di gioco di un
giocatore](#lo-stile-di-gioco-di-un-giocatore)).

### I suoi temi
<!-- en: your-own-themes f107eada -->

I suoi temi sono un albero conservato nel database, con le sue copie, i suoi backup e le sue versioni: un tema è una
cartella di partite, una partita può stare in più temi, e un tema può contenerne altri.

**Ctrl+T** archivia delle partite in uno di essi: nella lista delle partite, le partite scelte, altrimenti quella sotto
il cursore (Ctrl+K *Archivia in un tema… · Ctrl+T*); nella pagina Scacchiera, la partita mostrata, quando viene da un
suo database (*Archivia questa partita in un tema… · Ctrl+T*). Un riquadro al centro della finestra chiede quale:
digiti qualche lettera di uno dei suoi, o il nome di uno nuovo (*Invio: un nuovo tema «Piani della Najdorf»*); ↑ ↓
scelgono, Invio vi archivia le partite, Esc esce. La pagina dice poi quante sono andate dove, e Ctrl+Z (o *Annulla ·
Ctrl+Z*) le toglie di nuovo.

Nella scheda Temi, sotto *I suoi temi*:

- **N** (o *+ Nuovo tema… (N)*) ne crea uno: il suo nome, poi Invio;
- **F2** (o *Rinomina · F2*) rinomina il tema scelto;
- trascinare un tema su un altro lo mette al suo interno, su *I suoi temi* di nuovo in cima; *Un tema al suo interno* ne
  crea uno nuovo lì;
- **Canc** (o *Rimuovi · Canc*) mostra prima cosa se ne va (*Rimuovere «Piani della Najdorf» e i 2 temi che
  contiene?*): Invio lo rimuove, Esc lo tiene; le sue partite restano nel database, e Ctrl+Z rimette il tema;
- *Segui una ricerca salvata…* rende sue partite quelle che trova una ricerca salvata nel pannello di ricerca (si veda
  [Cercare](#cercare)), ritrovate a ogni importazione, oltre a quelle archiviate a mano; *regola* compare accanto al suo
  conteggio, e *Smetti di seguirla* la termina. I criteri della ricerca vengono copiati nel database, così che il tema
  lo segua.

Il conteggio di un tema è quello delle sue partite, non dei temi al suo interno. *Apri queste partite*, *Cerca con
questo tema* e *Albero di queste partite* funzionano come per i temi trovati, e il punteggio del lato è quello del
Bianco nelle sue partite. I suoi temi non sono contrassegni: i contrassegni (partita migliore, novità…) restano ciò che
sono, una colonna e un criterio (si veda [Contrassegni e posizioni critiche](#contrassegni-e-posizioni-critiche)). Un
torneo o un file PGN letto senza copia, e un database in cui scrive un altro programma, non accettano suoi temi: i loro
temi restano come sono.

### Intestazioni di molte partite
<!-- en: headers-of-many-games b4a371d6 -->

**E** apre le intestazioni delle partite scelte (o di un torneo, dalla scheda **Tornei**): ogni campo viene tenuto
com'è, impostato a un valore, o cancellato, e i rating si possono prendere dalla tabella dei giocatori (un rating dei
dodici mesi intorno alla partita) o cancellare. Prima che cambi qualcosa, le prime 300 partite mostrano cosa
diventerebbe ciascuna; *Applica* le scrive in background, con Ctrl+Z che annulla. Oltre 1.000 partite, prima viene
conservata una versione del database (si veda [Backup e versioni](#backup-e-versioni)).

### Il rapporto su un database
<!-- en: the-report-on-a-database 5db2774c -->

*Rapporto*, sotto un database o accanto al filtro rapido della lista (*Rapporto su questo filtro*), mostra una pagina al
posto della lista: le sue partite per anno, i risultati con le loro percentuali, il rating medio e il suo intervallo, la
lunghezza media, le aperture più giocate (il loro codice ECO con il loro nome), i giocatori e gli eventi con più
partite. Un'apertura cliccata filtra la lista per il suo codice ECO; un giocatore o un evento apre la scheda
**Giocatori** o **Tornei**. Sotto, *La qualità delle mosse* dei suoi dieci giocatori più presenti, dalle loro partite
analizzate, il resto analizzato con un suo clic (si veda [La qualità delle mosse](#la-qualità-delle-mosse); Ctrl+K
*Analizza le partite dei giocatori di questo rapporto*). *Esporta come PDF…* e *Pagina HTML…* ne fanno un file (si veda
[Esportare e stampare](#esportare-e-stampare)); Esc torna indietro. Ctrl+K ha *Rapporto su questo database* e, quando è scritto un
filtro, *Rapporto su questo filtro*.

### Schede FIDE
<!-- en: fide-cards cdb94a31 -->

La **scheda FIDE** di un giocatore (titolo, federazione, anno di nascita, ID FIDE, Elo standard, rapid e blitz) viene
chiesta a Lichess, che conserva la lista FIDE, senza account e solo quando lo chiede: *Scheda FIDE di …*, nel menu del
clic destro su un nome della lista delle partite o nell'anteprima della partita. Una partita che dà l'ID FIDE del
giocatore (*WhiteFideId*, come fanno le trasmissioni di Lichess) invia quell'ID; altrimenti viene inviato il nome, e
quando nella lista FIDE ci sono più giocatori con quel nome, sceglie lei quale è. La scheda viene conservata nel suo
profilo per quel nome: compare poi passando il mouse sul nome, e nell'anteprima. *Su lichess.org* apre lì la pagina del
giocatore, *Dossier di …* il suo dossier (si veda [Il dossier di un giocatore](#il-dossier-di-un-giocatore)). Un
giocatore associato alla lista Elo FIDE nella tabella dei nomi del database mostra invece la scheda della lista, senza
chiedere a Lichess. La scheda propone anche la foto del giocatore e il suo rating mese per mese, ciascuno chiesto a
Lichess quando lo chiede lei (si veda [La foto e lo storico FIDE di un
giocatore](#la-foto-e-lo-storico-fide-di-un-giocatore)).

### La foto e lo storico FIDE di un giocatore
<!-- en: a-players-photo-and-fide-history cad50461 -->

Una scheda FIDE (il clic destro su un nome, l'anteprima della partita, **F** nella scheda Giocatori, Ctrl+K *La scheda
FIDE di …* in un dossier, Invio nella lista FIDE) ha due cose in più, ciascuna chiesta a Lichess solo quando lo chiede
lei, senza account, e mai durante una sua partita su Lichess (si veda [Fair play](#fair-play)).

**La foto**: accanto alle righe della scheda, *Mostra la foto · Lichess, ~5 KB*. Un clic chiede a Lichess la foto che
nomina la sua scheda FIDE: una richiesta, o due per una scheda che viene dalla lista FIDE o che è stata conservata da una
versione precedente (prima la scheda di Lichess, per l'indirizzo della foto, poi la foto). È una piccola immagine WebP,
di circa 5 KB, conservata nel suo profilo accanto alle schede con il suo credito sotto (*Foto: …*), e mai inviata
altrove. *Nessuna foto su Lichess* quando non ce n'è. **Foto dei giocatori**, sulla scheda stessa: *su richiesta* (il
clic qui sopra), *sempre* (ogni scheda mostrata chiede da sola la foto a Lichess, una richiesta per giocatore, mai
durante una partita su Lichess) o *mai* (nessuna foto mostrata né chiesta; quelle conservate restano nel suo profilo).

**Rating FIDE, mese per mese**: una curva del rating standard del giocatore (nel colore d'accento), rapid e blitz (più
chiari), con gli anni sotto e i rating di un mese sotto il mouse. *Chiedi a Lichess · Invio* chiede una volta a Lichess
i mesi che conserva (una richiesta con l'ID FIDE); fino ad allora la curva ha i mesi delle liste FIDE nel suo profilo.
Viene conservata, e completata da ogni lista FIDE che scarica in seguito, senza che il mese di una lista sostituisca mai
uno dato da Lichess (*Da Lichess, chiesto il …; completato dalle liste FIDE che scarica*). Un mese del calendario FIDE
senza rating è un vuoto nella curva, non una pendenza. Quando Lichess non risponde, la scheda lo dice con *Riprova*;
*Lichess chiede di aspettare un minuto* significa proprio questo.

Ciò che esce dalla macchina: l'ID FIDE, o l'indirizzo della foto sul server di immagini di Lichess, quando fa clic (o,
con *sempre*, quando una scheda compare); nient'altro, e niente che la riguardi.

### Il dossier di un giocatore
<!-- en: a-players-dossier 479f9e23 -->

Il **dossier** di un giocatore riunisce ciò che ne sanno i suoi database. Si apre dal suo nome: *Dossier di …* nel menu
del clic destro su un nome della lista delle partite, nell'anteprima di una partita o su una scheda FIDE; Ctrl+K,
*Dossier: Duval*; *Prepara una partita contro* della pagina Lichess (si veda [Preparare una
partita](#preparare-una-partita)). Compare al posto della pagina, ed Esc torna indietro. Viene rifatto ogni volta che si
apre, dai suoi database così come sono, in background a bassa priorità con il suo avanzamento e *Annulla* (al massimo
qualche secondo, anche per un giocatore con migliaia di partite tra milioni); non ne viene conservato niente, tranne il
campione con cui si confronta il suo stile e le analisi delle sue partite, che servono di nuovo.

Le sue partite vengono trovate tramite la tabella dei nomi di ogni database (si veda [Nomi dei
giocatori](#nomi-dei-giocatori)): tutte le grafie di un giocatore insieme, in ogni database del profilo tranne quelli
delle partite di un account Lichess o chess.com (*Lichess · nome*, *chess.com · nome*: sono le fonti online). Un
giocatore associato alla lista Elo FIDE viene distinto dai suoi omonimi grazie all'ID FIDE che danno le partite, e le
partite giocate prima che potesse giocare vengono escluse. Quando la lista FIDE ha più giocatori con quel nome, il
dossier chiede quale, proponendo per primo quello il cui rating corrisponde alle sue partite: ↑ ↓ scelgono, Invio
conserva la scelta nelle tabelle dei nomi, e il dossier prende allora solo le partite di quel giocatore (Ctrl+Z annulla;
*Non ora* mostra ogni partita con quel nome).

In cima: il titolo, la federazione, l'anno di nascita e gli Elo FIDE del giocatore quando è associato alla lista, e di
cosa è composto: i suoi database, con le loro partite e i loro anni, e Lichess e chess.com quando sono spuntati. *Le
partite del giocatore nella lista* le mostra nella pagina Database; *Stampa…* trasforma il dossier in un PDF di poche
pagine, *Pagina HTML* in una pagina a sé le cui linee si rigiocano su una scacchiera (si veda [Esportare e
stampare](#esportare-e-stampare)). Poi le sue schede, da Alt+1 ad Alt+6 (Ctrl+Pag↓ e Ctrl+Pag↑ passano dall'una
all'altra):

- **Panoramica**: le sue prime mosse con il Bianco e il suo punteggio, le sue risposte con il Nero alle prime mosse che
  incontra di più, il suo rating negli anni, i suoi risultati contro giocatori più forti e più deboli, le sue strutture
  pedonali, e le partite giocate da lei contro di lui (i suoi nomi sono quelli di *Impostazioni › I suoi nomi*); poi le
  sue ultime partite. Un clic ne apre una nella pagina Scacchiera con il dossier come lista: Ctrl+← e Ctrl+→ scorrono le
  sue partite, e *Torna al dossier* riporta indietro. Sotto, i luoghi dove ha giocato, su una mappa (si veda [I luoghi
  di gioco](#i-luoghi-di-gioco));
- **Aperture**: le sue linee con il Bianco e con il Nero, per codice ECO, ciascuna con le sue partite, le sue vittorie,
  patte e sconfitte, il suo punteggio e l'ultimo anno in cui l'ha giocata. Un clic apre la linea nella pagina
  Scacchiera, con la scheda Albero solo sulle sue partite, dalla sua parte (*Duval, Anne con il Bianco*). Sotto, le
  lacune dei suoi repertori contro di lui: le linee che gioca tre volte o più e che i suoi repertori lasciano senza
  risposta, le più frequenti per prime;
- **Rating e strutture**: il suo rating anno per anno, la media degli Elo che danno le sue partite classiche in ogni
  anno (nessuna curva sotto i tre anni), il suo più alto e cosa dice la lista FIDE; le sue strutture pedonali alla mossa
  20, come le nominano i fatti dell'assistente (nessuna sotto le cinque partite), con un clic che mostra quelle partite
  nella lista con la ricerca Struttura che parte dai suoi pedoni; e quando lei ha fatto il resoconto di alcune partite
  del giocatore (Alt+G), la sua precisione in ogni fase e dove cadono i suoi errori netti;
- **Stile di gioco**: le sue cifre rispetto alla media delle partite dei database, in sei riquadri, poi il suo punteggio
  per forza degli avversari, i suoi avversari e i suoi eventi (si veda [Lo stile di gioco di un
  giocatore](#lo-stile-di-gioco-di-un-giocatore));
- **Mosse giocate**: la sua precisione, la sua perdita e il suo accordo sulle sue partite analizzate, dove cadono i suoi
  errori e quanto sono costati, e *Gioca come* (si veda [La qualità delle mosse](#la-qualità-delle-mosse) e [Gioca
  come](#gioca-come));
- **Online**, con Lichess, chess.com o entrambi spuntati: le sue linee con il Bianco e con il Nero in quelle partite, un
  clic ne apre una come sopra; cosa gioca a tavolino e su ogni sito a confronto, con il suo livello lì; le partite
  online giocate da lei contro di lui; e le lacune dei suoi repertori su tutte queste partite. *Cadenze* toglie una
  cadenza, o la rimette: ogni sito le conta a modo suo (5 minuti e 5 secondi a mossa sono blitz su chess.com, rapid su
  Lichess). È l'unica scheda di un giocatore senza partite nei suoi database.

Ciò che mostra partite del dossier nella lista (*Le partite del giocatore nella lista*, una struttura, una riga del suo
stile di gioco, un paese) mette *Dossier* al posto di *Database* sopra la lista: quel pulsante, o Esc, torna al dossier.

*+ Lichess…* collega il suo account Lichess al giocatore, con il collegamento conservato nelle tabelle dei nomi, e
spunta la fonte: le sue partite dell'ultimo anno arrivano come per una partita preparata contro di lui; un clic sul chip
della fonte la toglie, o la rimette. *+ chess.com…* fa lo stesso con il suo account chess.com e gli ultimi dodici mesi.
Un nome trovato solo nelle partite di un account, per esempio un avversario incontrato da lei su chess.com, è preso per
un account di quel sito: il dossier è fatto delle partite già presenti, e *I suoi ultimi mesi…* chiede le altre al sito.
Sotto le venti partite, il dossier dice che dà indizi più che tendenze. Per un giocatore senza partite nei suoi database
lo dice, con *Da una fonte…*, *+ Lichess…* e *+ chess.com…* per portarne qualcuna. Niente esce dalla macchina, tranne,
una volta che lei spunta un sito, ciò che invia la [preparazione di una partita](#preparare-una-partita). Offline, le
fonti mostrano le partite già presenti. Mentre lei gioca contro di lui su Lichess, o per corrispondenza su chess.com, il
dossier non mostra niente di lui.

### Lo stile di gioco di un giocatore
<!-- en: a-players-style b6f18f34 -->

**Stile di gioco**, la quarta scheda del dossier (Alt+4, o Ctrl+K *Lo stile di Duval*), dà statistiche sulle partite di
un giocatore, senza motore, ciascuna accanto alla media delle partite dei database del dossier: in blu ciò che se ne
discosta più di quanto spiegherebbe il caso, in grigio ciò che vi rientra. Viene calcolata in background una volta
pronto il dossier, con il suo avanzamento e *Annulla*. I suoi riquadri:

- **Risultati e lunghezza**: le sue partite decisive, le sue patte in meno di 25 mosse, la lunghezza media delle sue
  partite, e le sue vittorie arrivate a un finale (sei pezzi o meno oltre ai re e ai pedoni, come i resoconti dividono
  una partita);
- **Il rischio**: i suoi sacrifici ogni 10 partite, come li trova la colonna *Spettacolare* senza motore (materiale dato,
  sotto di due pedoni o più dopo la risposta e ancora dopo la successiva, si veda [Sacrifici e
  combinazioni](#sacrifici-e-combinazioni)); i suoi gambetti con il Bianco e gli arrocchi eterogenei, secondo le regole
  della scheda Temi (si veda [I temi delle partite](#i-temi-delle-partite)); le sue sconfitte in meno di 30 mosse;
- **Scambi e re**: entrambe le donne fuori dalla scacchiera entro la mossa 25, il suo primo arrocco corto o lungo, il suo
  re al centro alla mossa 20 (non arroccato, sulla colonna d o e);
- **I finali**: quanto spesso vi arriva, il suo punteggio lì, e i suoi finali di torre, di pezzi minori e di pedoni;
- **Repertorio del giocatore**: le aperture (codici ECO, come il dossier le nomina dalle loro posizioni) raggiunte
  dall'80 % delle sue ultime 100 partite con ogni colore, rispetto a giocatori degli stessi database con altrettante
  partite; la mossa in cui le sue partite lasciano le partite note, in media: la prima dopo la quale meno di cinque altre
  partite del suo database raggiungono la posizione (il suo albero delle aperture, contate le altre partite del
  giocatore); le aperture con un nome che ha giocato con un colore per la prima volta negli ultimi dodici mesi (non
  confrontate);
- **Per tema**: il suo punteggio nelle partite di un tema della scheda Temi (*Arrocchi eterogenei*, o *Pedone isolato di
  donna, del giocatore* quando lo aveva il giocatore), prima i temi il cui punteggio si distingue dalle sue altre
  partite, poi i più incontrati, cinque al massimo.

Sotto, **Per forza dell'avversario**: il suo punteggio contro avversari di almeno 200 punti sotto di lui, da 100 a 199
sotto, entro 100, da 100 a 199 sopra, e almeno 200 sopra, rispetto al punteggio che la tabella FIDE prevede per la
differenza di rating di ogni partita (B.02 8.1.2, senza il suo limite di 400 punti), con un verdetto contro i più forti
e contro i più deboli: *sopra il punteggio atteso*, *come previsto*, *sotto il punteggio atteso*, o *troppo poche
partite per dirlo*. Le fasce seguono i rating di ogni partita anziché valori fissi: si leggono allo stesso modo per un
giocatore di circolo e per un grande maestro, e non mescolano gli anni in cui un giocatore era più debole con quelli in
cui era più forte. Poi **Avversari ed eventi**: quelli che ha incontrato di più, i suoi eventi, con le edizioni di un
evento insieme (*Autumn Open · 6 volte · 54 partite*).

Ogni riga apre le sue partite nella lista del suo database (un menu chiede quale quando sono in più database), ed Esc su
quella lista torna al dossier.

**La media** è quella di un campione delle partite con l'orologio dei database: al massimo 5.000 per cadenza, da al
massimo 3 milioni di partite esaminate, in un ordine loro proprio, lo stesso a ogni esecuzione; le partite del giocatore
stesso, le partite per corrispondenza, le partite da una posizione impostata e le partite senza mosse sono escluse. È
pesata secondo le cadenze e i colori delle partite del giocatore: una sua partita blitz viene confrontata con partite
blitz, le sue cifre con il Bianco con quelle del Bianco. Il campione viene creato una volta e conservato per i dossier
successivi degli stessi database; niente esce dalla macchina.

**Blu o grigio**: una cifra è in blu quando la sua differenza dalla media è maggiore del suo margine al 95 %: un test
sulle proporzioni per una quota, un intervallo t per una media, entrambi tenendo conto dell'incertezza del campione
stesso; l'ampiezza del repertorio rispetto a un intervallo di previsione t di 10-60 giocatori degli stessi database.
Sotto le 30 partite con l'orologio non si confronta nulla: le sue cifre compaiono da sole. Su molte partite una piccola
differenza diventa blu: il blu dice che una differenza non è dovuta al caso, non che è grande.

**Un punteggio si confronta con quello del giocatore**: le righe che sono un punteggio (*Il suo punteggio in esse*, *Per
tema*) si confrontano con il suo punteggio nelle altre sue partite alle stesse cadenze e con gli stessi colori (*69 %*,
*altre partite 78 %*), non con la media dei database, che un giocatore forte supera ovunque. Il test è un intervallo t
della differenza al 95 %, ogni gruppo con la sua dispersione, una patta contata per metà, da 30 partite in ogni gruppo;
il tooltip della riga lo dice, con la media dei database per informazione. Il punteggio di un sacrificio vincente resta
confrontato con quello dei database: la sua regola lo rende del 100 %.

Mentre lei gioca contro di lui su Lichess, la scheda non mostra niente di lui, come il resto del dossier (si veda [Fair
play](#fair-play)).

### La qualità delle mosse
<!-- en: the-quality-of-the-moves f82440ac -->

**Mosse giocate** riassume le partite analizzate di molti giocatori: la loro precisione, la loro perdita media, quanto
spesso hanno giocato la mossa dell'analisi, i loro svarioni. Si trova in tre punti dello spazio Scacchi:

- la tabella incrociata di un torneo: *Mosse giocate*, il selettore accanto a *Tabella incrociata* (Alt+2); la quinta
  scheda di un torneo a squadre (Alt+5), la terza di un torneo a eliminazione diretta (Alt+3);
- il rapporto su un database o su un filtro: la sua sezione *La qualità delle mosse*, per i suoi dieci giocatori più
  presenti (si veda [Il rapporto su un database](#il-rapporto-su-un-database));
- il dossier di un giocatore: la sua quinta scheda (Alt+5, o Ctrl+K *Mosse giocate: Duval*), con dove cadono i suoi
  errori e quanto sono costati.

Una riga per giocatore, con ↑ ↓ che ne scelgono una: *Analizzate* (*7 di 9*, le sue partite qui con un'analisi);
*Precisione*, la formula di Lichess come la dà il resoconto di una partita, la media delle sue partite; *Perdita*, la
perdita media per mossa in centesimi di pedone; *Accordo*, la quota delle sue mosse che sono la prima scelta
dell'analisi, sulle mosse per cui l'analisi di un motore dà una mossa migliore (le valutazioni proprie di una partita
non ne danno); *?? /100*, i suoi svarioni ogni 100 mosse (una mossa che perde 30 punti di probabilità di vittoria, come
la giudica il resoconto, si veda [Analizzare una partita intera](#analizzare-una-partita-intera)); e *Gioca come* (si
veda [Gioca come](#gioca-come)). Un clic su un nome, o **D** sulla riga scelta, apre il dossier del giocatore.

**Ciò che è già analizzato serve per primo**: i resoconti conservati nel suo profilo (quelli della Scacchiera, delle
code, di questa analisi: un solo archivio, così che una partita analizzata qui si apra con il suo resoconto sulla
Scacchiera); poi le valutazioni proprie di una partita (`[%eval]`: l'analisi di Lichess, quella di una trasmissione)
quando valutano almeno 9 delle sue 10 mosse, contate a parte (*11 dalle loro valutazioni*). Una partita con valutazioni
solo su alcune mosse viene analizzata dal motore, lasciando da parte le sue. Le partite che qualcuno ha chiesto a
Lichess di analizzare sono spesso le peggiori di un giocatore: misurato sulle partite di Lichess, da 0,7 a 3,8 punti di
precisione sotto le altre degli stessi giocatori. Una cifra letta solo da esse non lusingherebbe nessuno. Escluse: le
partite in corso, senza mosse, di una variante o Chess960; una partita in due database conta una volta.

**Il resto viene analizzato qui**, con un suo clic: *Analizza le 42 partite che non lo sono · Gaia 4.5.1, 0,3 s a
mossa, 8 core · circa 12 min*, poi *Inizia · Invio*. *Cambia il motore o il tempo…* sceglie il motore (all'inizio il
motore di analisi della Scacchiera) e il tempo per mossa: *0,3 s*, *1,3 s* o *5 s*, i passaggi del resoconto fino a
320.000, 1.280.000 o 5.120.000 nodi per posizione, un core ciascuno (il tempo indicato è quello di un core da mille nodi
al millisecondo). Gira in background, sui core che i tornei lasciano liberi come fanno le code, qualche partita alla
volta, con *Pausa* e *Annulla*: prima la lettura di Maia-3 per *Gioca come*, la parte meno costosa, poi quella del
motore. Aspetta mentre lei gioca una partita su Lichess, e mentre gira l'analisi della Scacchiera. Le tabelle si
riempiono man mano che arrivano le partite; ogni analisi resta, una per partita, come un resoconto, e ciò che è stato
fatto resta dopo *Annulla*. Un'analisi serve i tre punti: le partite di un altro punto si uniscono a quella in corso
(*Aggiungi le sue 12 partite all'analisi*). Anche Ctrl+K la avvia: *Analizza le partite di questo torneo*, *di questo
filtro*, *dei giocatori di questo rapporto*.

**Dove cadono i suoi errori**, nel dossier: la precisione delle sue mosse in ogni caso, con le sue mosse e partite sotto
il cursore:

- *Per fase*: apertura, mediogioco, finale, come il resoconto divide una partita;
- *Per tipo di posizione*: tagliente (una sola mossa tiene, o la valutazione oscilla da una profondità all'altra) o
  tranquilla, misurata solo dove il resoconto della Scacchiera ha misurato quanto era difficile la partita (si veda
  [Quanto era difficile giocare la partita](#quanto-era-difficile-giocare-la-partita));
- *Contro*: giocatori più deboli o più forti, con 100 punti di rating o più di differenza nella partita;
- *Quando si trova*: in posizione vincente (+2.00 o più per il giocatore prima della sua mossa), pari (da −0.50 a +0.50)
  o perdente (−2.00 o meno); le posizioni intermedie non rientrano in nessuna.

**Quanto sono costati al giocatore**: le partite in cui aveva +2.00 o più prima di una sua mossa e non ha vinto, e i
punti persi così (½ una patta, 1 una sconfitta). *Vedile* le elenca; un clic ne apre una alla mossa che ha restituito di
più da una posizione vincente, con le altre come lista della Scacchiera (Ctrl+← e Ctrl+→).

**Statistiche, mai un sospetto**: queste cifre non provano nulla su come è stata giocata una partita. L'accordo con un
motore dipende dal motore, dal suo tempo e dal tipo di posizioni: l'accordo di un giocatore forte è alto nelle posizioni
tranquille, dove le buone mosse sono evidenti; nessuna soglia separa il gioco onesto da qualsiasi altra cosa; e poche
partite dicono poco (sotto le 20, il dossier dice *indizi, non tendenze*). L'accordo viene mostrato, mai interpretato, e
niente di una partita online in corso viene letto.

### Gioca come
<!-- en: plays-like a54d0767 -->

**Gioca come** stima il rating di un giocatore dalle sue mosse: il rating a cui Maia-3 (la rete 5M, qualunque rete usi
la pagina Gioca) trova più probabili le sue mosse, calibrato su partite di Lichess con rating noti (il database di
Lichess, CC0, novembre 2026). È una stima, non una misura: sempre con il suo margine al 95 %, la sua scala e le sue
partite (*≈ 2280 ± 220, un rating rapid di Lichess, su 212 partite*). Non richiede alcuna analisi del motore.

Le partite lette: almeno 20 di una stessa classe di cadenza; scacchi standard dalla posizione iniziale, 30 semimosse o
più; il rating dell'avversario noto (Maia-3 legge una mossa con i rating di entrambi i giocatori: una partita senza di
esso viene contata, indicata ed esclusa). Il blitz (la base più 40 volte l'incremento da 179 a 478 s) dà *un rating
blitz di Lichess*; le partite più lente (da 479 s, o senza cadenza: per lo più partite a tavolino) *un rating rapid di
Lichess*; le partite bullet e per corrispondenza non vengono stimate. Un giocatore con 20 partite di entrambe le classi
ottiene entrambe le righe.

**Il suo margine**: circa ± 390 in blitz; a cadenza più lenta ± 250 a 20 partite, fino a ± 220 a 200 (i giocatori di
uno stesso rating differiscono di tanto, qualunque sia il loro numero di partite); una volta e mezza più ampio sotto
1200. Oltre i rating misurati (da 600 a 2700 in blitz, da 700 a 2500 a cadenza più lenta) indica il limite (*oltre
2500*). **I suoi limiti**: misurato su partite online di giocatori che giocano molto; le partite a tavolino, a cadenza
ancora più lenta, non sono state misurate; sopra 2400 legge circa 100 punti in più, e pochi giocatori forti sono stati
misurati a cadenze lente.

**Il 5M**: senza di esso, niente ripiega sulla precisione. *Mosse giocate* del dossier ne propone il download sul posto,
lo stesso della pagina Gioca: 21 MB da Hugging Face, con licenza AGPL-3.0, verificato all'arrivo, mai scaricato da solo
(si veda [Un avversario dal gioco umano](#un-avversario-dal-gioco-umano)). Ciò che esce dalla macchina: quel download,
con un suo clic; le partite vengono lette sulla macchina.

In una tabella incrociata, la colonna compare quando un giocatore vi ha 20 partite di una stessa classe; altrimenti il
suo dossier (D) la dà su tutte le sue partite. Ogni lato di una partita costa circa 4,4 s di un core (sette valutazioni
per mossa), letto una volta e conservato accanto all'analisi della partita, sotto il nome della rete: un'altra rete le
rilegge.

### I luoghi di gioco
<!-- en: the-places-played 99ee55d8 -->

Dove sono state giocate le partite di un giocatore, o di un database, su una mappa disegnata da RookStudio:

- nel dossier di un giocatore, un riquadro della *Panoramica*: *I luoghi di gioco*, i suoi paesi colorati secondo le
  sue partite, il loro elenco accanto, i tre con più partite (*Francia 212 · Germania 87 · Spagna 40 · 9 altri paesi*);
- nella scheda *Tornei* di un database, *Mappa · M* (o **M**) mette la mappa al posto della lista: le sue partite per
  paese, con le loro partite e i loro tornei; M di nuovo riporta la lista.

Ctrl+K ha *I luoghi di gioco* per entrambi. Un paese sotto il mouse dice le sue partite; un clic su di esso, sulla
mappa o nell'elenco, mostra quelle partite nella lista delle partite (Esc torna al dossier quando vengono da lì).

Il paese di una partita viene letto dal suo `Site`: un codice alla sua fine (*Paris FRA*, *London (ENG)*), prima le
federazioni FIDE, poi i codici di paese della mappa, altrimenti il nome di un paese, in inglese o come lo scrive il
paese (*España*, *Schweiz*); altrimenti dal tag `EventCountry` del suo evento. Inghilterra, Scozia e Galles contano come
Regno Unito, FRG e GDR come Germania; URS, TCH, YUG, SCG e INT non ne danno alcuno, essendo quei paesi oggi più paesi.
Una partita il cui luogo non indica un paese (online, o solo una città) viene contata a parte (*42 partite senza
paese*).

La mappa è quella di Natural Earth (pubblico dominio), distribuita con il programma: non viene scaricato alcun
riquadro, niente viene chiesto online. I paesi troppo piccoli per la sua scala sono punti sulla loro capitale.

### Tornei e tabelle incrociate
<!-- en: tournaments-and-crosstables 07feea90 -->

*Tornei*, accanto a *Partite* sopra la lista di un database, mostra i suoi tornei: le partite di un evento, del suo
luogo e del suo anno (un torneo da dicembre a gennaio resta uno solo; lo stesso evento in due luoghi, con giocatori
propri, ne fa due). Le partite online, che non hanno in comune nessun evento con i turni indicati, non sono in nessuno:
un database di queste partite dice che non ha tornei e propone *Partite*. Ogni torneo indica il suo sistema, i suoi
giocatori, i suoi turni, l'Elo medio dei suoi giocatori e le sue partite, *286 di 288* in arancione quando mancano
partite. L'elenco è ordinato per Elo medio; un clic su un'intestazione lo ordina diversamente, e il suo filtro (Ctrl+L)
accetta parole dell'evento, del luogo o dell'anno. L'elenco di un grande database viene fatto in background con il suo
avanzamento (qualche secondo per dieci milioni di partite), e conservato finché il database non cambia. *Mappa · M* (o
**M**) mostra le partite del database per paese al posto dell'elenco (si veda [I luoghi di gioco](#i-luoghi-di-gioco)).

Il sistema viene dedotto dalle partite: un girone all'italiana quando ognuno ha giocato con ognuno (un doppio girone
all'italiana quando ogni coppia si è incontrata due volte), un torneo a squadre quando le sue partite danno squadre che si
incontrano in match (si veda [Tornei a squadre](#tornei-a-squadre)), un'eliminazione diretta quando le sue coppie
giocano più partite in un turno (si veda [Tornei a eliminazione diretta](#tornei-a-eliminazione-diretta)), altrimenti
svizzero; *?* quando non è sicuro (una coppia si è incontrata più spesso di quanto permetta il suo sistema, partite
mancanti in un gruppo piccolo come quello di un girone all'italiana). Un clic sul sistema lo cambia, e la scelta viene
conservata per il torneo. Ctrl+K *Tabella incrociata di questo torneo* apre la tabella incrociata del torneo della
partita scelta nella lista, altrimenti di quella della Scacchiera.

Un clic su un torneo, o Invio, apre la sua **tabella incrociata** al posto dell'elenco, ed Esc torna indietro; anche
Ctrl+K ne apre una (*Tabella incrociata: Open d'autunno*). I suoi giocatori sono quelli della tabella dei nomi del
database (si veda [Nomi dei giocatori](#nomi-dei-giocatori)): tutte le grafie di un giocatore insieme. Le partite arrivate
due volte da due fonti (gli stessi giocatori con gli stessi colori, turni che possono essere uno solo) vengono contate
una volta, e il turno di ogni partita viene letto dal suo tag Round (*9.2*: turno 9, scacchiera 2).

- La tabella incrociata di un girone all'italiana ha una cella per ogni avversario: 1, ½ o 0 (un risultato per ogni
  ciclo in un doppio girone all'italiana), + e − per un forfait; poi i punti, gli spareggi, le vittorie, la performance
  e la variazione di rating.
- Quella di uno svizzero ha i numeri di partenza, per rating, poi una cella per ogni turno: *4n½* è una patta contro il
  numero 4, con il Nero; *riposo*, l'unico giocatore non abbinato nel turno (i punti di una vittoria, la regola FIDE per
  un riposo assegnato dall'abbinamento); *–*, un turno senza partita. Compaiono i primi dieci, con le loro partite tra loro
  nel colore d'accento; *Tutti i giocatori* mostra gli altri.

Un clic su una partita la apre nella pagina Scacchiera, con le partite del torneo come lista (Ctrl+← e Ctrl+→, *Torna
alla tabella incrociata*); un clic su un nome apre il dossier del giocatore (si veda [Il dossier di un
giocatore](#il-dossier-di-un-giocatore)). La performance e la variazione di rating dicono sotto il mouse come sono
state calcolate. *Stampa…* trasforma la tabella incrociata in un PDF su pagine orizzontali, con tutti i giocatori, e
*Pagina HTML* in una pagina a sé (si veda [Esportare e stampare](#esportare-e-stampare)). *Mosse giocate*, accanto a
*Tabella incrociata* (Alt+1 e Alt+2), mostra invece la precisione, la perdita e l'accordo dei giocatori sulle partite
del torneo (si veda [La qualità delle mosse](#la-qualità-delle-mosse)).

Sopra la tabella incrociata, una riga per ogni problema dei dati, con ciò che lo risolve:

- **partite mancanti** (una coppia di un girone all'italiana che non si è incontrata, due giocatori di uno svizzero
  senza partita in un turno) vengono contate «?», e i punti, gli spareggi e le variazioni di rating che le leggono
  dicono «?». *Cercale negli altri suoi database* le trova sotto altre grafie, *Copiala in questo torneo* ne aggiunge
  una, con evento, luogo e giocatori scritti come quelli del torneo (Ctrl+Z la toglie di nuovo); *Inserisci i risultati
  a mano* dà a ciascuna il suo risultato, come fa un clic su un «?», conservato con il torneo nel suo profilo, con il
  database invariato;
- **un giocatore con due nomi**: due nomi che possono essere di un solo giocatore, mai abbinati tra loro, con i loro
  turni separati; *Uniscili* li unisce nella tabella dei nomi (Ctrl+Z annulla);
- **partite arrivate due volte**: *Fondile* tiene ciascuna come una sola partita, con i campi più completi di ogni
  fonte, come fanno i duplicati della manutenzione (Ctrl+Z annulla); quelle le cui mosse o i cui risultati differiscono
  vengono invece mostrate nella lista;
- **un forfait**: un risultato decisivo senza mosse (un PGN non ha una parola per indicarlo) conta nei punti, non nella
  performance né nella variazione di rating;
- **un sistema incerto**: un clic lo sceglie.

Anche una trasmissione seguita ha la sua tabella incrociata: *Tabella incrociata*, accanto alla classifica nella
colonna del mosaico, la mostra al posto delle scacchiere (*Il mosaico*, o Esc, le riporta). È fatta dei turni che
RookStudio segue e di quelli che ha conservato nel database *Trasmissioni*: ● una partita in corso (un clic la segue
nella pagina Scacchiera), · una partita in arrivo, i punti, le partite giocate e la variazione di rating finora. La
classifica di Lichess resta accanto, e per essa non viene chiesto altro a Lichess; una trasmissione a squadre mantiene la
classifica a squadre di Lichess, accanto alle schede di un torneo a squadre o di un'eliminazione diretta quando le sue
partite ne formano uno.

### Tornei a squadre
<!-- en: team-events 040f9010 -->

Un torneo le cui partite danno le squadre dei loro giocatori (`WhiteTeam` e `BlackTeam`) e formano dei match, due
squadre che si incontrano su due scacchiere o più in un turno, ciascuna senza incontrare altre squadre in quel turno, è
un **torneo a squadre**: l'elenco dei tornei dice *torneo a squadre*, e un clic su di esso, o Invio, apre la sua tabella
incrociata al posto dell'elenco, ed Esc torna indietro. Un open le cui partite danno i circoli dei giocatori non forma
match e resta uno svizzero; un torneo a squadre letto male si corregge con un clic sul suo sistema, come per gli altri
(si veda [Tornei e tabelle incrociate](#tornei-e-tabelle-incrociate)). Le grafie delle squadre vengono riunite come
quelle dei giocatori.

La scacchiera di una partita è il suo tag `Board`, altrimenti viene letta dal suo turno (*5.2*: turno 5, scacchiera 2),
contata dalla prima scacchiera del match quando le scacchiere proseguono lungo il turno (da *3.5* a *3.8* per un secondo
match di quattro scacchiere); una partita senza scacchiera prende la prima rimasta libera. Un match i cui risultati non
sono tutti noti è deciso solo quando il suo vantaggio è maggiore delle partite mancanti.

La sua tabella incrociata ha quattro schede, da Alt+1 ad Alt+4, e per il torneo di un database una quinta, *Mosse
giocate* (Alt+5, si veda [La qualità delle mosse](#la-qualità-delle-mosse)):

- **Squadre**: la classifica, per punti match (2 per un match vinto, 1 pareggiato, 0 perso; altri programmi li chiamano
  punti squadra), poi punti scacchiera (i punti delle partite della squadra, detti anche punti individuali), poi il
  Sonneborn-Berger delle squadre (i punti match di ogni avversario moltiplicati per i punti scacchiera fatti contro di
  esso, la regola delle Olimpiadi senza il suo taglio); una parità che resta divide i suoi posti, e *?* indica un match
  non ancora deciso. La squadra scelta, con un clic o con le frecce, mostra i suoi match turno per turno e i suoi
  giocatori con le loro partite, i loro punti e la loro performance; un clic su un match lo apre in *Match*;
- **Match**: turno per turno, le partite di ogni match scacchiera per scacchiera, la prima squadra (il Bianco in prima
  scacchiera) a sinistra, con un pallino per il colore di ogni giocatore; Invio o un clic apre la partita nella pagina
  Scacchiera, con le partite del torneo come lista;
- **Scacchiere**: i giocatori di ogni scacchiera, la migliore performance per prima (quella FIDE, sulle loro partite
  contro avversari con rating);
- **Giocatori**: la tabella incrociata dei giocatori turno per turno (*4n½*: contro il numero 4, con il Nero, una
  patta), con la loro squadra.

Un clic sul nome di un giocatore apre il suo dossier. Le partite senza due squadre vengono escluse e indicate (*3
partite senza squadra, escluse dalla tabella incrociata*), con *Vedile* che le mostra nella lista; restano nella tabella
incrociata dei giocatori. *Stampa…* e *Pagina HTML* danno la classifica, i match scacchiera per scacchiera, le
scacchiere e la tabella incrociata dei giocatori (si veda [Esportare e stampare](#esportare-e-stampare)). Una
trasmissione seguita le cui partite formano un torneo a squadre mostra le stesse schede, con la classifica a squadre di
Lichess accanto.

### Tornei a eliminazione diretta
<!-- en: knockouts 71f1f5e7 -->

Un torneo le cui coppie giocano più partite in un turno è a **eliminazione diretta**: l'elenco dei tornei dice
*eliminazione diretta*, e la sua tabella incrociata si apre sul posto come le altre. Un match sono le partite di due
giocatori in un turno. Le sue parti sono le sue cadenze, una più breve essendo uno spareggio (*Partite classiche*,
*Spareggio rapid*, *Spareggio blitz*), altrimenti le sue partite principali e quelle di un sottoturno (*3.1.3* dopo
*3.1*), poi un armageddon, riconosciuto dalla parola *armageddon* nel suo evento o nel suo turno, o dagli orologi (il
primo tempo del Bianco sopra quello del Nero di almeno 30 secondi e di almeno un decimo del tempo del Bianco: le partite
devono dare il loro `[%clk]`).

Chi passa il turno, in quest'ordine: il giocatore in vantaggio nella prima parte che non è in parità; altrimenti il Nero
di un armageddon finito patta; altrimenti quello che gioca un turno successivo (*gioca il turno successivo*). Un
giocatore il cui primo match arriva dopo il primo turno ha un *riposo* nei turni precedenti, che copre anche un match le
cui partite non sono nel database (*Nessuna partita in questo turno: un riposo, o le sue partite non sono nel
database.*); un match con risultati mancanti è *non finito*, un match in parità senza altre partite *in parità, non
deciso*.

La sua tabella incrociata ha due schede, Alt+1 e Alt+2, e per il torneo di un database una terza, *Mosse giocate*
(Alt+3, si veda [La qualità delle mosse](#la-qualità-delle-mosse)):

- **Tabellone**: una colonna per turno (*Quarti di finale*, *Semifinali*, *Finale* quando i match si dimezzano a ogni
  turno, altrimenti *Turno 3*), un riquadro per match con il punteggio di ogni parte, il giocatore che passa il turno in
  verde. ↑ ↓ scelgono un match nel turno, ← → vanno al match da cui vengono o verso cui vanno i suoi giocatori, e anche
  un clic ne sceglie uno. Sotto il tabellone, il match scelto: chi passa il turno e come, ogni parte con il suo
  punteggio e le sue partite (*partita 1*, *partita 2*…), con un clic che ne apre una nella pagina Scacchiera; Invio
  apre la sua prima partita;
- **Giocatori**: la tabella incrociata dei giocatori turno per turno, con le loro partite di spareggio.

Le partite il cui turno non dice nulla vengono escluse dal tabellone e indicate, con *Vedile* che le mostra. *Stampa…* e
*Pagina HTML* danno i suoi turni match per match. Una trasmissione seguita le cui partite formano un'eliminazione
diretta mostra le stesse schede.

### Spareggi, performance e variazione di rating
<!-- en: tie-breaks-performance-and-rating-change 18737372 -->

Gli spareggi ordinano i giocatori a pari punti, uno dopo l'altro: quelli della FIDE per impostazione predefinita, con la
riga sopra la tabella che dice quali. Il regolamento FIDE attuale sugli spareggi (C.07, in vigore dal 1° marzo 2026) non
ne raccomanda nessuno per un sistema, quindi RookStudio prende quelli degli eventi della FIDE stessa: per un girone
all'italiana, come il Torneo dei Candidati 2026, Sonneborn-Berger, le vittorie, lo scontro diretto; per uno svizzero,
come il Grand Swiss 2025, il rating medio degli avversari cut 1, Buchholz cut 1, Buchholz, lo scontro diretto (senza il
rating medio quando un giocatore non ha rating, come chiede il C.07). Un clic su uno spareggio, in quella riga o sulla
sua intestazione, lo mette al primo posto, lo sposta, lo sostituisce o lo toglie; *+* ne aggiunge uno; *Quelli della
FIDE* rimette i suoi. L'ordine viene conservato per il torneo.

Sono quelli della FIDE: scontro diretto, vittorie (contano i forfait e i riposi che valgono una vittoria), partite
vinte, partite con il Nero, vittorie con il Nero, punteggio progressivo, Buchholz, Buchholz cut 1, Buchholz mediano,
Sonneborn-Berger, Koya, il rating medio degli avversari (anche cut 1) e la performance. In uno svizzero, un turno senza
partita conta nel Buchholz e nel Sonneborn-Berger come dice la FIDE (C.07, articolo 16): come contro un avversario con
lo stesso punteggio del giocatore, al massimo una patta per turno (al massimo il punteggio dell'avversario previsto per
un forfait), e i turni di un giocatore dopo il suo ritiro contano come patte per i suoi avversari.

La **performance** è quella della FIDE: il rating medio degli avversari con rating incontrati sulla scacchiera, più la
differenza che la tabella della FIDE dà per il punteggio in quelle partite (arrotondata al centesimo). La **variazione
di rating** è la formula della FIDE: per ogni partita giocata sulla scacchiera contro un avversario con rating, il
punteggio meno il punteggio atteso dalla tabella della FIDE (una differenza contata al massimo 400, sotto 2650), per K.
K è quello proprio del giocatore dalla lista Elo FIDE quando è associato a essa nella tabella dei nomi e la lista è
dell'anno del torneo o del successivo (si veda [La lista Elo FIDE](#la-lista-elo-fide)); altrimenti lo danno le regole
della FIDE: 40 fino alla fine dell'anno del suo 18° compleanno finché è sotto 2300, 10 da 2400, 20 altrimenti, più
piccolo quando si supererebbero i 700 su tutte le sue partite. Un torneo rapid o blitz segue le regole rapid e blitz
della FIDE. Un forfait conta solo nei punti.

### Cercare
<!-- en: searching 1c0d083e -->

*Cerca* (Ctrl+F) apre il pannello di ricerca accanto alla lista, in sette schede (Ctrl+Pag↓ e Ctrl+Pag↑ passano
dall'una all'altra); la lista segue ogni criterio man mano che viene digitato:

- **Intestazioni**: un giocatore e il suo colore, l'avversario, l'evento, gli anni, i codici ECO, l'Elo minimo di
  entrambi i giocatori, il risultato, la variante (scacchi standard, Chess960 o una delle varianti di Lichess, si veda
  [Varianti degli scacchi](#varianti-degli-scacchi)); le parole dei commenti (*ogni parola* o *una di esse*, *Parole intere* o no, a
  prescindere da accenti e maiuscole), le partite *Con* commenti, varianti o un simbolo scelto nell'elenco, l'annotatore
  e il turno, le mosse come minimo e al massimo, l'*Elo medio* minimo dei due giocatori, le *Sorprese* (ha vinto il
  giocatore con l'Elo più basso, con uno scarto di almeno tanti punti, 200 all'inizio), e il materiale *Alla fine* (un
  finale di torre, di donna, di pezzi minori o di pedoni, alfieri di colore contrario); il *Tema* delle partite, trovato
  dal programma o suo, con il risultato del lato che lo aveva (si veda [I temi delle partite](#i-temi-delle-partite));
  *Solo partite danneggiate*;
- **Posizione**: la posizione della pagina Scacchiera, o una impostata a mano (*Disponi i pezzi…*): le sue partite
  vengono trovate in background, e quelle che non possono raggiungerla (per i pedoni, per il materiale) vengono escluse
  senza essere rigiocate; *Tra le mosse* e *Anche nelle varianti* (quelle scritte nelle partite annotate: una partita
  trovata lì si apre dove la sua variante se ne stacca), come per i pezzi di uno schema;
- **Materiale**: una scelta predefinita (finali di torre, senza donne, la coppia degli alfieri contro alfiere e
  cavallo, una donna contro due torri) o i pezzi e pedoni di ciascun lato contati (`2`, o `0-2`), per almeno un certo
  numero di semimosse;
- **Schema**: pezzi e pedoni messi sulla scacchiera con il mouse (un clic mette il pezzo scelto, un altro clic lo
  toglie; Maiusc e un clic, una casa vuota; le altre case, qualsiasi cosa), *Il Bianco ha solo questi pedoni*, tre
  esempi, e condizioni oltre a questi: cosa attacca, difende o inchioda cosa, una linea di mosse (si veda
  [Schemi](#schemi));
- **Manovra**: il percorso di un pezzo, come un cavallo che va in b1, d2, f1, g3 (si veda [Manovre](#manovre));
- **Struttura**: i pedoni della pagina Scacchiera, esattamente o a uno o due pedoni di distanza (si veda [Strutture
  pedonali](#strutture-pedonali));
- **Carattere**: i pedoni e gli alfieri di una posizione, in un momento della partita (si veda [Il carattere dei pedoni
  e degli alfieri](#il-carattere-dei-pedoni-e-degli-alfieri)).

Ogni ricerca dà le sue partite e il suo tempo; *Aggiungi al filtro* e *Togli dal filtro* le combinano, *Vedi nella
lista* (Invio) mostra il risultato, *Cancella tutto* ricomincia. Le ricerche impostate si sommano: uno schema, e un
materiale, e delle intestazioni. Una ricerca che rigioca le partite (uno schema, un percorso, una struttura) prosegue in
background con il suo avanzamento e *Annulla*; le prime partite che trova sono già nella lista, e una ricerca annullata
le conserva, mentre *Riprendi (solo il resto)* cerca nelle partite che non aveva raggiunto. Mentre nel database è in
corso un'importazione, una ricerca copre le partite già registrate, e viene rifatta da sola alla fine.

La lista mostra poi ogni partita alla posizione trovata, in una colonna *Trovata a* (la mossa che vi ha portato): Invio
o un doppio clic apre la partita a quella mossa, e così fa la partita successiva o precedente della lista dalla pagina
Scacchiera.

*Salva questa ricerca…* la salva con un nome tratto dai suoi criteri (uno schema con il nome del suo predefinito).
Vengono conservati i suoi criteri, non le sue partite, per qualsiasi database (le sue nuove partite vengono trovate la
volta successiva); le ricerche salvate compaiono in cima al pannello, dove un clic ne imposta i criteri e il tasto
destro ne rinomina o ne elimina una, e in Ctrl+K (*Ricerca: …*, o *Schema: …* per uno schema da solo).

### Schemi
<!-- en: patterns 5821a112 -->

La scheda **Schema** dice cosa vale in una posizione: prima i pezzi sulla scacchiera piccola, poi le condizioni, una per
riga, tutte vere insieme. Un clic su una parola di una riga la cambia: i pezzi (un cavallo bianco, la donna nera o una
torre nera, qualsiasi pezzo nero, su delle case o in qualsiasi punto), il verbo (*è in*, *attacca*, *difende*,
*inchioda … contro …*, *è in presa*, *è passato*, e il loro contrario), il lato al tratto, lo scacco, il matto. *+ Una
condizione* ne aggiunge una, × la toglie. *Lo stesso pezzo della riga 1*, nel menu dei pezzi, fa parlare due righe di un
solo pezzo: un cavallo che attacca il re, e lo stesso cavallo che attacca la donna o una torre, è una forchetta.

I predefiniti impostano uno schema intero: *Forchetta di cavallo*, *Inchiodatura sul re*, *Matto del corridoio*,
*Attacco doppio di donna*, *Sacrificio in h7*, *Pedone passato protetto*; sono anche in Ctrl+K (*Schema: Forchetta di
cavallo*), sul database scelto.

*Poi… (una linea)* aggiunge una linea di posizioni dopo la prima: ogni passo una mossa ("l'alfiere bianco cattura in h7
con scacco") o una posizione, alla semimossa successiva o entro un certo numero di semimosse (*ogni passo alla semimossa
successiva*, *entro 3 semimosse*). Una mossa si può anche giocare sulla scacchiera piccola (*+ Un passo*, *una mossa
giocata sulla scacchiera piccola*: un clic sul pezzo, poi sulla sua casa). In ogni partita, la posizione trovata è la
prima dello schema.

Ciò che non si può mai trovare viene detto prima di cercare, e non viene avviato niente: un cavallo in c7 e c7 vuota, il
Bianco e il Nero al tratto, un pedone sulla sua prima traversa; un clic toglie una delle due condizioni. Una ricerca che
trova più della metà delle partite lo dice (*Molto ampia*): *Aggiungi una condizione*, o *Lasciala com'è*.

### Il linguaggio degli schemi
<!-- en: the-pattern-language af783ff9 -->

Lo stesso schema è un testo sotto il costruttore (*Testo*, o Alt+T): cambiare l'uno cambia l'altro, e una ricerca
salvata conserva il suo testo, che si può copiare e condividere. Le sue parole sono quelle di CQL, il linguaggio delle
query scacchistiche:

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

- I pezzi in lettere FEN: K Q R B N P per il Bianco, k q r b n p per il Nero, A e a per qualsiasi pezzo bianco o nero,
  `_` per una casa vuota, `[qr]` per uno tra più pezzi; le case dopo la lettera (`Nf3`, `R[a1,h1]`, `p[a-h7]`), o da
  sole dove una parola vuole delle case (`move to [g5,h5]`).
- `attacks`, `defends`, `pin from … through … to …`, `en prise`, `passed`, `check`, `mate`, `stalemate`, `wtm` e
  `btm` (il lato al tratto), `not`, `or`, `only P` (il Bianco non ha altri pedoni che quelli nominati sulle loro case).
- `line -->` poi un passo dopo ogni freccia, alla semimossa successiva: `move from … to … capture … promote …` e ciò
  che vale dopo la mossa, o una posizione; `.{0,2}` prima di un passo lascia venire prima due semimosse qualsiasi.
- Due nomi (`$n`, `$q`) sono sempre due pezzi; un nome segue il suo pezzo attraverso le mosse di una linea.

Una riga che non si legge viene indicata, con la parola a cui somiglia ("Riga 2: «atacks» non è una parola nota —
«attacks»?"); il resto di CQL viene segnalato come non letto. Il costruttore tiene l'ultima versione leggibile, e non
si cerca niente finché il testo non si legge di nuovo.

### Manovre
<!-- en: manoeuvres 9ac8f6fb -->

La scheda **Manovra** cerca il percorso di un pezzo: un clic su un pezzo della scacchiera piccola (la posizione della
pagina Scacchiera), poi un clic su ogni casa in cui va (b1, d2, f1, g3); Backspace toglie l'ultima casa. *Altre mosse
in mezzo* lascia che il lato giochi altre mosse nel frattempo; *Lo stesso pezzo per tutto il percorso* chiede un solo
pezzo, altrimenti qualsiasi pezzo del suo tipo su ogni casa a turno; *In 15 mosse al massimo* conta le mosse del lato
dalla prima del percorso all'ultima. *Da qualsiasi posizione*, o dalla *posizione della pagina Scacchiera*: il percorso una
volta che una partita raggiunge quella posizione.

I risultati dicono dove è andato poi lo stesso pezzo (in f5 nel 31 % delle partite), e i percorsi vicini, che si
separano da esso dopo la sua prima mossa (b1–d2–b3); un clic ne imposta uno. La freccia grigia sulla scacchiera è la
continuazione più giocata, non una condizione. Dalla pagina Scacchiera, Ctrl+K *Questa manovra* prende il pezzo sotto il
mouse e le sue mosse nella partita.

### Strutture pedonali
<!-- en: pawn-structures 5c6eb547 -->

La scheda **Struttura** cerca solo i pedoni della pagina Scacchiera, lasciando da parte i pezzi: *Esattamente*, *A un
pedone di distanza* o *A due pedoni di distanza* (un pedone in più, in meno o su un'altra casa, da una parte o
dall'altra, conta come un pedone), *Entrambi i lati*, o solo *I pedoni del Bianco* o *I pedoni del Nero*, *Anche a
colori invertiti*, mantenuta per almeno un certo numero di semimosse. *Riprendi i pedoni della pagina Scacchiera* li
riprende da capo; *Imposta i pedoni…* li cambia casa per casa. Il suo nome compare quando i fatti dell'assistente lo
conoscono (Carlsbad, Maroczy, riccio, Stonewall, le catene di pedoni, Benoni, pedone di donna isolato).

I risultati danno le partite che la mantengono esattamente e quelle vicine, le aperture che la raggiungono di più, e le
varianti a un pedone di distanza con le loro partite e il punteggio del Bianco ("il pedone bianco della colonna b in
b4", "senza il pedone nero della colonna a"); un clic ne imposta una. Dalla pagina Scacchiera, Ctrl+K *Partite con
questa struttura* ne cerca subito i pedoni.

### Il carattere dei pedoni e degli alfieri
<!-- en: the-character-of-the-pawns-and-bishops c087d202 -->

La scheda **Carattere** cerca un tipo di posizione piuttosto che una posizione: i pedoni *Su un'ala*, *Su entrambe le
ali* o *Simmetrici*; il centro *Bloccato* (un pedone d o e contro uno che gli sta subito davanti), *Aperto* (nessun
pedone d o e) o *In tensione* (pedoni che possono catturarsi a vicenda); per il Bianco o il Nero, pedoni *doppiati*,
*isolati* o *passati*, un *pedone di donna isolato*, una maggioranza sull'ala di donna o sull'ala di re; gli alfieri *Di
colore contrario*, *La coppia contro i cavalli*, *Un alfiere buono* o *Un alfiere cattivo* (cattivo quando più della
metà dei suoi pedoni sta sul suo colore, uno dei quali bloccato; buono con un terzo al massimo); e *Quando*: *A un
certo punto*, *Alla mossa…*, *Alla fine*, o per un certo numero di *Mosse di fila*. Gira in background come le altre
schede e si combina con esse ("il pedone di donna isolato del Nero, alfieri di colore contrario alla fine"); ogni
partita trovata si apre alla prima posizione che ha quel carattere.

### Partite simili a quella sulla Scacchiera
<!-- en: games-like-the-one-on-the-board c653e22d -->

Alt+L sulla Scacchiera per lo studio (o Ctrl+K *Partite simili a questa*) mostra, al posto delle sue schede, le partite
dei suoi database simili a quella sulla scacchiera, secondo una somiglianza scelta con un clic:

- *Lo stesso finale*: gli stessi pezzi e pedoni della posizione mostrata, i pedoni al massimo a poche case di distanza;
- *Lo stesso attacco*: i re su ali opposte e i pedoni dello stesso lato che avanzano contro l'altro re;
- *Gli stessi giocatori, questa apertura*: uno dei giocatori della partita, passando per la sua posizione dopo dodici
  semimosse;
- *La stessa struttura dopo l'apertura*: i pedoni dopo quindici mosse, al massimo a un pedone di distanza;
- *Una curva di valutazione simile*: le valutazioni della partita (quelle di una partita analizzata) e quelle delle
  partite, in dieci punti.

Ogni database viene esaminato in background; le partite trovate sono elencate con ciò che hanno in comune, un clic ne
apre una, *Aprile come lista* le apre tutte come lista (Ctrl+← e Ctrl+→ passano dall'una all'altra), ciascuna al suo
momento. Quando una somiglianza non si può chiedere (nessun attacco sulla scacchiera, giocatori non noti, troppo poche
valutazioni), il pannello dice cosa fare. Esc riporta le schede.

Il finale e l'attacco sono quelli della posizione mostrata: quando un'altra mossa resta un momento sulla scacchiera, i
database vengono esaminati di nuovo per quella. Il pannello dice quante partite sono state trovate ed elenca le prime
200.

### Partite veloci da una posizione
<!-- en: fast-games-from-a-position 6fcc936b -->

Ctrl+K *Giudica la posizione con partite veloci* (o il menu di un motore nella scheda Analisi) mostra, al posto delle
schede della Scacchiera, le partite che un motore della libreria gioca contro sé stesso dalla posizione mostrata: da 20 a
500 partite, da 0,5 s a 10 s a partita più un incremento, alcune alla volta (un thread ciascuna, la metà dei core che
lascia un torneo). Le prime 8 semimosse vengono estratte a sorte tra le mosse entro 0,30 dalla migliore di quattro
linee, così che le partite siano diverse; poi il motore gioca la sua mossa con l'orologio. L'analisi della Scacchiera si
ferma nel frattempo.

Man mano che arrivano le partite: la quota di vittorie, patte e sconfitte, il punteggio del Bianco e il suo margine al
95 %, quanto spesso si raggiunge un finale e di quale tipo, la lunghezza delle partite, la mossa a cui arrivano le
vittorie del Bianco, e il punteggio secondo le prime due mosse. *Ferma* le termina: le partite finite contano, quelle in
corso vengono scartate. *Aprile come lista* le apre sulla Scacchiera, *Conservale in un database* le mette in *Partite
di prova*, *Copia il risultato* copia le cifre. Esc riporta le schede.

### Matti e problemi
<!-- en: mates-and-problems d40f5799 -->

Ctrl+K *Risolvi come problema* mostra, al posto delle schede della Scacchiera, la posizione risolta da una ricerca
propria di RookStudio, esaustiva, non dal motore dell'analisi: un motore trova un matto, un problema li chiede tutti. La
stipulazione si digita (*#2*, *h#3*, *s#4*) o si sceglie: un **matto diretto** (#N: il lato al tratto dà matto in N
mosse qualunque cosa faccia l'altro), un **aiutomatto** (h#N: il lato al tratto inizia, ed entrambi i lati cooperano
perché riceva matto con l'N-esima mossa dell'altro) o un **automatto** (s#N: il lato al tratto costringe l'altro a
dargli matto in N mosse).

Un matto diretto dà ogni chiave (più di una: il problema è *demolito*), se è tranquilla, la sua minaccia se il
difensore passasse (nessuna: uno zugzwang), ogni difesa con i matti che le rispondono (più di uno: un *duale*), le
difese a cui si risponde con la minaccia raggruppate, e i *tentativi* che una o due difese confutano (*1.Dxg6+? Rxg6!*).
Un aiutomatto dà le sue soluzioni, contate; se sono molte, indicano una posizione di partita piuttosto che un problema.
Un automatto dà le sue chiavi. La ricerca si svolge in background, con il suo avanzamento e *Annulla*. Un clic sulla
chiave la mostra sulla scacchiera; *Scrivi la soluzione nella partita* aggiunge la chiave e ogni difesa con il suo matto
come varianti, la minaccia indicata accanto alla chiave (Ctrl+Z le toglie); *Copia* copia la soluzione.

### Sacrifici e combinazioni
<!-- en: sacrifices-and-combinations 2045d69b -->

Nella pagina Database, Ctrl+K *Trova i sacrifici e le combinazioni…* esamina le partite scelte della lista, altrimenti
il suo filtro: i candidati di ogni partita vengono trovati sulle sue mosse (un lato indietro di due pedoni o più per
almeno due risposte, senza riprendere subito il materiale; scacchi e catture di fila che vincono materiale o danno
matto), poi il motore dell'analisi esamina ciascuno per due secondi e tiene quelli che conferma (un sacrificio che non
perde, una combinazione che vince). Gira in background con il suo avanzamento e *Annulla*, e la pagina resta libera.
Un pannello sopra la lista ordina ciò che è stato trovato da quanto è spettacolare (il materiale ceduto, per quanto
tempo, quanto è forzato, cosa ha trovato il motore), i sacrifici, le combinazioni o entrambi; un clic apre la partita
alla mossa. Ciò che è stato trovato viene conservato per il database (nella cartella `striking` del profilo).

La lista ha altre due colonne da mostrare (*Colonne…*): *Interesse*, da 0 a 100 dalle sole intestazioni (una partita
decisa, giocatori forti, una sorpresa, dei commenti, una lunghezza giusta), per ordinare la lista, e *Spettacolare*, la
mossa più spettacolare trovata nella partita. Sulla Scacchiera, Ctrl+K *Segna i sacrifici della partita* fa un
passaggio rapido (un secondo per candidato) e segna ogni mossa che conferma con un'etichetta *sacr.* nella notazione, e
con il suo simbolo quando non ne ha uno (!! per le più spettacolari); Ctrl+Z toglie i segni.

### L'albero di un filtro, per anno e per Elo
<!-- en: the-tree-of-a-filter-by-year-and-rating 97ba1ac1 -->

Quando la lista della pagina Database è filtrata o frutto di una ricerca, la scheda Albero ha una fonte in più: *La
lista di …*, l'albero delle sue partite attraverso la posizione della Scacchiera, costruito in background (il suo
avanzamento indicato nel frattempo) e di nuovo quando la lista o la posizione cambia. Sopra la tabella, l'Elo medio dei
giocatori sceglie una fascia (*Tutti gli Elo*, *Sotto i 2200*, *Da 2200 a 2400*, *Da 2400 a 2600*, *2600 e oltre*);
la colonna *Per anno* ha una barra per anno (l'ultimo terzo in blu) e la tendenza della mossa, *in crescita*, *in calo*
o *stabile*. Quando la linea principale è stata superata, una frase dice da quale mossa, da quando, e quanto ottiene
ciascuna ("8...Ae7, linea principale fino al 2015, da allora superata da 8...h5"). Sotto la tabella, *Le mosse che
portano qui* elenca gli ordini di mosse che portano alla posizione con le loro partite; un clic ne mostra uno sulla
scacchiera come linea. Ctrl+K *L'albero di questa lista* lo apre dalla pagina Database.

### Tornei e file PGN
<!-- en: tournaments-and-pgn-files 688ddcc2 -->

I tornei del profilo, e il file PGN aperto nella pagina Scacchiera, compaiono sotto *Letti senza copia* dopo i suoi
database: le loro partite si elencano e si cercano come quelle di un database, aggiornate in background quando vengono
mostrate (le partite che un torneo termina, un file che è cresciuto o cambiato). Non vengono né importati né rimossi.

### Database ChessBase
<!-- en: chessbase-databases 969d4ed7 -->

Un database ChessBase trascinato sulla pagina Database, o scelto con *Importa un file…*, viene copiato in un database
RookStudio: il suo .cbh o .2cbh (o uno qualsiasi dei suoi file), o un suo archivio, .cbv o .cbz per un .cbh, .2cbv o
.2cbz per un .2cbh. Una scheda dice prima cosa contiene, letto nelle sue intestazioni, cosa entra e cosa resta fuori,
dove va e quanto tempo ci vuole all'incirca; *Importa* (Invio) avvia la copia, *Non ora* (Esc) la lascia stare. I file
ChessBase vengono solo letti, e accanto a loro non viene scritto niente; un archivio viene estratto mentre viene letto.
La password di un .cbz o di un .2cbz si scrive sulla scheda (Invio nel campo avvia la copia) e non viene conservata;
una password sbagliata viene segnalata lì subito, da riscrivere, prima che venga copiato qualsiasi cosa.

La copia conserva le mosse e le loro varianti, i commenti prima e dopo le mosse (un testo in più lingue mantiene
ciascuna lingua a sé, si veda [Un commento in più lingue](#un-commento-in-più-lingue)), i simboli, le case e le frecce
colorate, gli orologi e il tempo impiegato, le valutazioni dei motori, le medaglie (un tag *Medals*), le posizioni
critiche e le cadenze. Domande di allenamento, immagini, suoni e video, link web, partite citate, strutture pedonali e
percorsi dei pezzi, colori delle varianti e i testi (articoli) restano fuori: il rapporto alla fine li conta per tipo.
Se lo importa di nuovo (con nuove partite aggiunte al database nel frattempo), entrano solo le nuove partite. I nomi dei
giocatori vengono scritti come li scrive il database, «Cognome, Nome».

### Database Scid
<!-- en: scid-databases dabf9889 -->

Un database Scid, nel formato 4 (.si4, .sn4, .sg4) o 5 (.si5, .sn5, .sg5), trascinato sulla pagina Database o scelto con
*Importa un file…* (uno qualsiasi dei suoi tre file), viene copiato allo stesso modo in un database RookStudio: una
scheda dice prima quante partite contiene il suo indice, cosa entra e cosa resta fuori, dove va e quanto tempo ci vuole
all'incirca; *Importa* (Invio) avvia la copia, *Non ora* (Esc) la lascia stare. I file Scid vengono solo letti, e
accanto a loro non viene scritto niente.

Un database che arriva in un .zip o in un .7z viene letto dall'archivio così com'è, senza estrarlo prima: trascini
l'archivio stesso. Le sue partite vengono contate man mano che arrivano. Un .7z viene estratto in memoria prima che le
sue partite siano lette (fino a 4 GB); uno più grande va prima estratto a mano, poi si trascina uno qualsiasi dei suoi
file.

La copia conserva le mosse e le loro varianti, i commenti prima e dopo le mosse, i simboli, tutti i tag, e le case e le
frecce che Scid disegna a partire dai suoi commenti, che diventano case e frecce colorate (nel colore più vicino tra
rosso, verde, giallo e blu); gli orologi e le valutazioni dei motori scritti nei commenti vengono letti come in un file
PGN. I flag di Scid diventano un tag *ScidFlags*, con le loro lettere come le scrive Scid (W per le aperture del Bianco,
T per la tattica…). Le partite segnate come eliminate restano fuori: il rapporto finale le conta. Se lo importa di
nuovo, entrano solo le partite nuove.

### TWIC
<!-- en: twic 56b70a1d -->

*Da una fonte…* porta partite da un sito, scaricate solo quando lo chiede. **TWIC**, The Week in Chess, pubblica ogni
lunedì un numero con le partite della settimana: la sua scheda chiede a theweekinchess.com l'elenco dei numeri e
mostra gli ultimi, con il loro lunedì, le loro partite e se ciascuno è già nel database scelto. Spunti quelli che
vuole, scelga il database (*Un nuovo database, «TWIC»* all'inizio), poi *Scarica e aggiungi*: il PGN di ogni numero
viene scaricato, poi importato, uno dopo l'altro, con il database leggibile per tutto il tempo; *Annulla* si ferma
dopo ciò che è stato aggiunto. Una partita che il database ha già, con gli stessi tag e le stesse mosse, non viene
aggiunta due volte. Poi un rapporto dà i tornei più forti delle partite aggiunte (secondo l'Elo medio dei loro
giocatori) e i giocatori con l'Elo più alto; un nome apre le partite di quel giocatore nella lista. Le partite già presenti da
un'altra fonte, per esempio una trasmissione seguita prima, vengono segnalate lì con *Fondile*.

*Ogni lunedì, cerca un nuovo numero* è disattivato finché non lo spunta. Spuntato, RookStudio chiede l'elenco dei
numeri mentre è aperto, al massimo quattro volte al giorno; un nuovo numero compare sotto l'elenco dei database, in
*Fonti seguite*, e nella scheda *I miei database* della pagina Home, con *Aggiungi a «…»*: non viene mai aggiunto
senza di lei. Cosa esce dalla macchina: la richiesta dell'elenco dei numeri, poi dei file PGN dei numeri scelti, nient'altro.
TWIC è gratuito per uso personale; niente di esso è distribuito con RookStudio.

### Mesi di Lichess
<!-- en: lichess-months 26060e4f -->

*Da una fonte… › Trasmissioni Lichess* aggiunge un mese delle trasmissioni ufficiali di Lichess (database.lichess.org,
CC BY-SA 4.0): la sua scheda chiede la pagina dei file del sito ed elenca gli ultimi mesi con la loro dimensione e le
loro partite. Ne scelga uno e il database (*Un nuovo database, «Trasmissioni Lichess»* all'inizio), poi *Scarica e
aggiungi*: il file del mese viene scaricato, con la possibilità di riprendere, poi importato, e un rapporto dà i suoi
tornei più forti e i giocatori con l'Elo più alto. Una partita che il database ha già non viene aggiunta due volte. Le
partite conservano la loro fonte, la pagina della trasmissione nel loro tag Site: ciò che ne condivide viene condiviso
con la stessa licenza. Cosa esce dalla macchina: la richiesta della pagina, poi del file del mese.

*Da una fonte… › Partite Lichess* legge un mese delle partite classificate di Lichess (CC0, circa 95 milioni di
partite e 30 GB compressi) mentre lo scarica, e conserva solo le partite che passano i suoi filtri: per impostazione
predefinita entrambi i giocatori con Elo di 2400 e più, senza bullet (un tempo base più 40 incrementi sotto i tre
minuti). Solo le partite conservate arrivano sul disco, aggiunte al database scelto a blocchi, con il database
leggibile per tutto il tempo. *Leggi un file già scaricato…* legge invece un `lichess_db_standard_rated_*.pgn.zst` dal
disco. *Annulla*, un'interruzione di rete o la chiusura del programma conservano ciò che è stato aggiunto, e *Continua*
riprende da dove si era fermato, con gli stessi filtri; le partite rilette non vengono aggiunte due volte.

### Un giocatore di chess.com
<!-- en: a-chesscom-player d48f28fd -->

*Da una fonte… › chess.com* aggiunge le partite di un giocatore dall'API pubblica di chess.com, senza account: scriva
il suo nome e *Cerca* chiede i mesi in cui ha giocato. Spunti *Sono io* se quel giocatore è lei: le sue partite contano
allora come sue (veda [I suoi nomi](#i-suoi-nomi)). Scelga le cadenze volute, bullet, blitz, rapida e per corrispondenza
(giorni per mossa), e se vengono anche le varianti che RookStudio sa leggere. *Scarica e aggiungi* chiede le partite di
ogni mese, un mese alla volta, e le aggiunge al database scelto (*Un nuovo database, «chess.com · nome»* all'inizio) man
mano che arrivano: *Annulla*, o un'interruzione della rete, conserva quelle già presenti. Il rapporto conta le partite
aggiunte e quelle escluse; quelle di bughouse lo sono sempre, perché chess.com non ne dà le mosse. La precisione che
chess.com ha calcolato per una partita, quando c'è, è conservata nei suoi tag *WhiteAccuracy* e *BlackAccuracy*; quella
di RookStudio si calcola in altro modo.

Con *Segui* spuntato, il giocatore compare sotto l'elenco dei database, in *Fonti seguite*: un clic su *Cerca nuove
partite* (o Ctrl+K, *Nuove partite chess.com di …*) aggiunge le partite giocate da allora. Si chiedono i mesi non ancora
aggiunti e il più recente, che chess.com non rimanda se nulla è cambiato. Una partita già presente non viene aggiunta due
volte. Se più tardi spunta di nuovo una cadenza, *Scarica e aggiungi* chiede di nuovo tutti i mesi. Cosa esce dalla
macchina: il nome del giocatore e le richieste dei suoi mesi, a api.chess.com, solo quando fa clic.

### I suoi rating chess.com
<!-- en: your-chesscom-ratings afb711a1 -->

Una volta dato il suo nome su chess.com (si veda [I suoi nomi](#i-suoi-nomi)), la pagina Home ha una scheda chess.com.
*Mostra i miei rating e le mie partite* chiede a chess.com i suoi rating pubblici e le sue partite in corso (si veda [Le
sue partite in corso su chess.com](#le-sue-partite-in-corso-su-chesscom)), senza account; da allora i rating vengono
chiesti all'apertura della pagina Home, a distanza di almeno dieci minuti, e ciò che è stato letto viene conservato:
quando chess.com non è raggiungibile, compare con la sua data.

- **Un riquadro per cadenza** giocata: il suo rating, il numero di partite, la curva degli ultimi sei mesi e ciò che ha
  guadagnato o perso questa settimana o questo mese. chess.com non dà curve: RookStudio la legge dalle sue partite,
  ognuna delle quali riporta il suo rating dopo di essa, una volta che sono in un database (*Importa le mie partite…*,
  si veda [Un giocatore di chess.com](#un-giocatore-di-chesscom)). Un clic su un riquadro ne mostra le cifre.
- **Le cifre**: il suo rating migliore con la sua data (*La partita* apre quella partita nella pagina Scacchiera quando
  è presente, altrimenti su chess.com), le sue vittorie, patte e sconfitte, e il giorno della sua ultima partita.
- **Nuove partite**: quando chess.com segnala una partita giocata dall'ultima ricerca, *Aggiungile* aggiunge le novità,
  come *Cerca nuove partite* nella pagina Database.
- **Più account**: la scheda ne mostra uno alla volta, scelto in cima; gli altri non vengono chiesti.

*Prepara una partita contro*, nella stessa scheda, è spiegato in [Preparare una partita](#preparare-una-partita).

### Le sue partite in corso su chess.com
<!-- en: your-games-in-progress-on-chesscom 1c668cf9 -->

La scheda chess.com della pagina Home comincia con le sue partite per corrispondenza in corso lì (le partite «daily» di
chess.com), prima quelle in cui tocca a lei, secondo il tempo rimasto per muovere; le prime cinque, poi *Tutte*. Una
partita il cui giocatore è in vacanza non ha limite di tempo e lo dice, come una patta che le viene offerta. Sono
elencate le partite di tutti i suoi account, qualunque sia quello di cui la scheda mostra i rating.

- *Sulla Scacchiera* apre la partita alla sua posizione, con le sue mosse; così anche Ctrl+K, *Partita in corso su
  chess.com contro …*. Può muovere i pezzi, scrivere note e provare varianti: niente di tutto ciò va a chess.com.
- *chess.com* apre la sua pagina nel browser: la mossa si gioca lì, l'API pubblica di chess.com non ne accetta. Quando
  torna, la lista viene riletta.

Finché una partita dura, RookStudio si attiene alle regole di fair play di chess.com: il motore, il cloud, le tablebase
e l'assistente non guardano nessuna delle sue posizioni, né prima di quella raggiunta né dopo, e il dossier del suo
avversario è bloccato. L'albero dei suoi database, le loro partite di riferimento e i suoi libri restano aperti:
chess.com permette un esploratore di aperture e i libri nelle partite per corrispondenza. Su ogni altra partita, tutto
funziona. Il blocco copre anche le partite delle varianti.

Le partite vengono chieste all'apertura della pagina Home e ogni dieci minuti finché ce n'è una: una richiesta per
account, solo con il suo nome. L'ultima lista viene conservata, e il blocco con essa, quando chess.com non è
raggiungibile o prima di chiedergliela. Una partita che finisce lascia la lista; la scheda segnala allora nuove partite
da aggiungere, che chess.com può metterci un po' ad archiviare. chess.com non segnala le sue partite in diretta:
RookStudio non può bloccare i suoi aiuti mentre si giocano, questo spetta a lei.

### Lumbra's Gigabase
<!-- en: lumbras-gigabase 19d9d71f -->

*Da una fonte… › Lumbra's Gigabase* spiega come ottenerla: il suo sito le chiede di accettarne la licenza (CC BY-NC
4.0) e di dimostrare che non è un robot, cosa che RookStudio non può fare per lei. *Apri il suo sito* lo apre nel suo
browser; una volta scaricato il file, *Importa il file scaricato…* lo importa così com'è. Un archivio .7z (LZMA o
LZMA2) viene letto mentre viene estratto: i suoi file PGN uno dopo l'altro, gli altri file saltati, senza scrivere
niente sul disco tranne le partite. Qualsiasi .7z di file PGN si può importare, o trascinare sulla pagina, allo stesso
modo.

### Manutenzione
<!-- en: maintenance 25e01f30 -->

Il ⋯ di un database, accanto ai suoi pulsanti nella pagina Database, o un clic destro su di esso nell'elenco, apre la
sua manutenzione al posto della pagina, in quattro parti: *Partite duplicate*, *Nomi dei giocatori*, *Cosa dicono le
partite*, *Verifica e compatta*; Esc torna indietro. Ctrl+K ha *Partite duplicate*, *Nomi dei giocatori*, *Lista Elo
FIDE*, *Lista FIDE* (la lista sfogliata), *Compila l'ECO e l'apertura…*, *Verifica il database* e *Compatta il
database*. Ogni operazione lunga gira in background a bassa priorità, con
il suo avanzamento e *Annulla*, con il database leggibile per tutto il tempo: un torneo accanto non perde tempo. Ctrl+Z
annulla l'ultima fusione, gli ultimi giocatori uniti, o le partite danneggiate messe da parte. Un database in cui scrive
un altro programma è aperto in sola lettura: la sua manutenzione aspetta che quel programma lo lasci. La pagina Home
parla della manutenzione solo quando trova qualcosa: dei duplicati dopo un'importazione, delle partite danneggiate
trovate da una verifica o all'apertura di un database.

### Partite duplicate
<!-- en: duplicate-games f3c8990b -->

La stessa partita può arrivare due volte da due fonti, con le intestazioni scritte in modo diverso: un turno seguito su
Lichess, poi il numero di TWIC del lunedì. L'importazione esclude una partita che il database ha identica (gli stessi
tag e le stesse mosse), non queste. *Partite duplicate* le trova: gli stessi giocatori (letti nella tabella dei nomi;
altrimenti i loro cognomi e le iniziali dei nomi), lo stesso anno, turni e date che non differiscono, e le stesse
mosse, o le mosse di una che sono l'inizio di quelle dell'altra, non finita (una trasmissione interrotta). Una partita
deve avere almeno dieci mosse per essere riconosciuta (venti quando il suo giorno non è noto); due partite con un
indirizzo proprio (quello di Lichess) sono due partite.

Le conta per tipo: le stesse mosse con altre intestazioni; una più corta, una trasmissione interrotta; risultati
diversi, lasciati a lei. *Fondi tutti* (Invio) fonde i primi due tipi: ogni gruppo diventa una sola partita con il più
completo di ogni campo (un nome per intero al posto di un'iniziale, l'evento più lungo, il turno che dice di più, "9.2"
al posto di "9", una data che sa di più, i rating, il codice ECO, gli ID FIDE, le mosse più lunghe con i loro commenti,
gli orologi e le valutazioni, un risultato al posto di nessuno), e le altre partite vengono segnate come eliminate. Un
clic su un gruppo lo confronta campo per campo, con ogni fonte in una colonna e la partita fusa accanto: un clic su una
cella prende quel campo da quella fonte; poi *Fondi* (Invio), *Tienile entrambe* (due partite, mai più proposte) o
*Gruppo successivo* (↓). La partita fusa tiene il numero della più vecchia; il suo tag *MergedFrom* dice da dove viene
ogni campo, e l'indirizzo di una trasmissione lasciato da parte resta come suo *GameURL*. Ctrl+Z rimette le altre
partite. *Vedi nella lista* mostra i duplicati nella lista delle partite, dove *Mostra tutte* mostra di nuovo ogni
partita.

Alla fine di un'importazione, le partite già presenti da un'altra fonte vengono segnalate nel suo rapporto, con
*Fondile*: non vengono mai fuse senza un suo clic. Lo dicono anche i rapporti delle fonti (*Da una fonte…*).

### Nomi dei giocatori
<!-- en: players-names 6b9a8fcb -->

Un giocatore viene spesso scritto in più modi: "Lindqvist, Erik", "Lindqvist,E", "Erik Lindqvist". *Nomi dei
giocatori* unisce le grafie di un giocatore nella tabella dei nomi del database. Le partite non vengono modificate, ma
la lista delle partite mostra il nome del giocatore, e lo leggono il suo filtro rapido, la sua ricerca e i suoi
ordinamenti, le partite di riferimento dell'albero delle aperture, i rapporti delle fonti e i dossier dei giocatori. Tre
conteggi dicono cosa si può fare:

- uniti subito: le partite danno l'ID FIDE del giocatore (le trasmissioni di Lichess lo fanno), o la lista Elo FIDE ha
  un solo giocatore con quel nome, o con quel nome come lo scrive un altro alfabeto ("Kowalenko" per "Kovalenko") con
  rating vicini a quelli delle partite; *Unisci i …* (Invio) lo fa;
- da confermare: più giocatori della lista hanno quel nome. Viene proposto per primo quello il cui rating è più vicino a
  quello delle partite; ↑ ↓ scelgono tra loro o *Nessuno di questi*, e Invio conserva la scelta e passa al successivo;
- lasciati come sono: un giocatore che non è nella lista, un nome di una sola parola (quello di un account), o nessuna
  lista presa; due grafie di uno stesso cognome e nome si uniscono a mano, con un clic destro e *Unisci*.

Un giocatore associato alla lista conserva nella tabella il suo ID FIDE, la federazione, il titolo, l'anno di nascita e
i rating, anche dopo che la lista è stata rimossa. Ctrl+Z annulla. La tabella fa parte del database: va con la sua
cartella. Le partite di un'importazione successiva raggiungono da sole i loro giocatori quando danno l'ID FIDE di un
giocatore o ne scrivono il nome per intero; un'altra grafia aspetta questa pagina.

### Cosa dicono le partite
<!-- en: what-the-games-say d2b9ed3e -->

*Cosa dicono le partite* legge ogni partita in background e raggruppa ciò che non torna. Un risultato contraddetto dalla
posizione finale: un matto o uno stallo sulla scacchiera con un altro risultato (una correzione sicura, spuntata), o un
lato in vantaggio di cinque pedoni di materiale, o più, con il risultato contro di esso (una sconfitta per tempo o un
errore di battitura: dedotta). Una data che il mese non ha (il 31 aprile). Un giocatore due volte nello stesso turno di
un evento (segnalato, senza correzione). Un rating a più di 300 punti dalla mediana delle partite del giocatore nello
stesso mese (almeno quattro). Una correzione dedotta non viene mai spuntata da sola; il numero di ogni riga apre quella
partita da sola. *Applica le … correzioni spuntate* le scrive in background, con Ctrl+Z che le annulla; *Copia il
rapporto* mette le anomalie trovate negli appunti.

### L'ECO e l'apertura compilati
<!-- en: the-eco-and-the-opening-filled-in 0cf6583d -->

*Cosa dicono le partite* ha un riquadro a sé, *L'ECO e il nome dell'apertura compilati*. *Compila l'ECO e l'apertura…*
(anche in Ctrl+K) trova in background le partite senza codice ECO o nome dell'apertura, e nomina ciascuna dalle sue
posizioni con la tabella delle aperture di Lichess (CC0): l'ultima posizione con un nome tra le sue prime 40 semimosse,
qualunque sia l'ordine di mosse che l'ha raggiunta. Niente viene scritto prima della sua anteprima: le partite che ne
sono prive, quelle trovate, alcune di esse come si leggeranno (*Partita 12: B90 · Sicilian Defense: Najdorf
Variation*), e quelle lasciate da parte, con meno di quattro mosse, da una posizione impostata, o che non raggiungono
alcuna posizione con un nome. *Scrivi nelle intestazioni · Invio* scrive solo ciò che manca a ogni partita (una partita
che ha il suo codice ECO riceve solo il nome), in background con il suo avanzamento e *Annulla*; prima viene conservata
una versione del database (si veda [Backup e versioni](#backup-e-versioni)), e Ctrl+Z annulla tutto in una volta.
*Annulla · Esc* esce senza scrivere nulla.

### La lista Elo FIDE
<!-- en: fides-rating-list deda0ea2 -->

La FIDE pubblica la sua lista Elo ogni mese, circa due milioni di giocatori: i loro ID FIDE, nomi, federazioni, titoli,
rating e anni di nascita. RookStudio non la distribuisce, perché la FIDE non le dà nessuna licenza. *Scarica*, nella
parte *Nomi dei giocatori*, chiede a ratings.fide.com la sua lista combinata (uno zip di circa 43 MB) e la legge nel suo
profilo (circa 90 MB), dove resta, mai inviata da nessuna parte; *Un file già scaricato…* ne legge uno che ha già. Un
download interrotto riprende da dove si era fermato (*Riprendi*). Ogni mese successivo, la pagina Home dice che è uscita
una nuova lista, con *Prendila*: non viene mai presa senza un suo clic. *Cerca una lista più recente* chiede di nuovo;
*Rimuovila* toglie la lista dal suo profilo, e i giocatori uniti restano come sono. Una lista le cui colonne sono
cambiate viene rifiutata, e la lista precedente resta in uso, con *Segnalalo*. Quando una nuova lista sostituisce
quella conservata, quella sostituita viene conservata in forma ridotta (circa 5 MB) per le variazioni di un mese, e gli
storici del rating delle schede FIDE prendono il mese della nuova lista (si veda [Sfogliare la lista
FIDE](#sfogliare-la-lista-fide) e [La foto e lo storico FIDE di un
giocatore](#la-foto-e-lo-storico-fide-di-un-giocatore)). *Sfoglia* mostra i suoi giocatori in classifica. Cosa esce
dalla macchina: la richiesta del file, quando lo scarica.

### Sfogliare la lista FIDE
<!-- en: fides-list-browsed 811931a9 -->

*Sfoglia*, accanto alla lista Elo FIDE nella parte *Nomi dei giocatori* della manutenzione (o Ctrl+K *Lista FIDE*),
mostra la lista al posto della pagina, ed Esc torna indietro (si veda [La lista Elo FIDE](#la-lista-elo-fide)): *Lista
Elo FIDE di novembre 2026*, i suoi giocatori attivi con rating alla cadenza scelta, i più alti per primi. I chip
scelgono chi:

- la sua federazione, o *Tutte le federazioni*: la sua è quella scelta con ▾ (conservata nel suo profilo), altrimenti
  quella dei suoi nomi (*Impostazioni › I suoi nomi*) quando la lista ha un solo giocatore con quel nome; quando nessuna
  delle due è nota, il chip dice *La sua federazione…* e apre l'elenco delle federazioni;
- *Donne*;
- *Juniores (fino a 20 anni)*, *Seniores (50 anni e più)*, *Seniores (65 anni e più)*, secondo la regola FIDE sull'anno
  di nascita: l'anno della lista meno l'anno di nascita;
- *I maggiori progressi*: la variazione dal mese precedente, esclusi quelli allora senza rating.

Il menu della cadenza mette in classifica per *Standard*, *Rapida* o *Blitz*. Le colonne: *Pos.*, *Nome*, *Titolo*,
*Nascita*, i tre rating (la cadenza in classifica per intero, le altre in grigio, *–* nessuno) e *Mese*, la variazione
dalla lista precedente alla cadenza in classifica (*nuovo* per un giocatore allora senza rating, *–* finché non è
conservato alcun mese precedente). Il mese precedente viene conservato in forma ridotta (circa 5 MB, i rating di ogni
giocatore con rating) quando la prossima lista che scarica sostituisce questa: *Mese* e i progressi arrivano allora. Le
righe di ogni chip vengono fatte in background, in qualche centesimo di secondo per gli 800.000 giocatori con rating
della FIDE.

↑ ↓, Pag↑, Pag↓, Inizio e Fine scorrono le righe. **Invio** apre la scheda FIDE del giocatore dalla lista, senza
chiedere nulla (la sua foto e il suo storico vengono poi chiesti come su qualsiasi scheda, si veda [La foto e lo storico
FIDE di un giocatore](#la-foto-e-lo-storico-fide-di-un-giocatore)); **D** apre il suo dossier quando i suoi database
hanno partite di quel giocatore: per il suo ID FIDE in una tabella dei nomi, per il suo nome come lo scrive la lista, o
per un nome per cui la sua scheda FIDE è stata confermata. **Ctrl+F** trova un nome, senza badare a maiuscole e
accenti; Esc lo svuota, poi esce. Niente esce dalla macchina.

### Verifica e compattazione
<!-- en: checking-and-compacting d17eb6df -->

*Verifica* (Invio, o Ctrl+K *Verifica il database*) rilegge dal disco ogni segmento del database e rigioca ogni
partita: la sua firma e la sua chiave (un hash delle sue intestazioni e mosse) vengono rifatte e confrontate con quelle
memorizzate, e una partita che si legge diversamente da come è stata scritta è danneggiata. Dice *Integro*, oppure le
partite danneggiate e i file da cui sono state importate: *Tieni ciò che si può leggere* le mette da parte (eliminate;
Ctrl+Z le rimette), e *Importa di nuovo il loro file* le riporta dal loro file quando c'è ancora. Anche l'albero delle
aperture viene confrontato con le partite.

Un segmento i cui file non si leggono più all'apertura del database (troncati, mancanti o cambiati mentre RookStudio
era chiuso: un errore del disco, una copia lasciata a metà, uno strumento di sincronizzazione) non impedisce al database
di aprirsi. I suoi altri segmenti funzionano: la lista, l'albero delle aperture e le ricerche leggono le loro partite, e
le partite del segmento danneggiato mantengono i loro numeri. La pagina Home e la pagina Database lo segnalano, con
*Vedile*, e *Verifica e compatta* lo dice subito: il segmento, quante partite non si possono leggere, e i file da cui
sono state importate. *Tieni ciò che si può leggere* riscrive quel segmento, con le sue partite messe da parte
(eliminate, con i loro numeri conservati). I giocatori, gli eventi e i luoghi importati per la prima volta con esso
vengono conservati quando la sua lista dei nomi si legge ancora; altrimenti le altre partite che li usano mostrano "?"
al loro posto. I suoi file danneggiati restano fino alla chiusura di RookStudio: fino ad allora, *Annulla* (o Ctrl+Z) li
rimette, purché nel database non venga scritto nient'altro. *Importa di nuovo il loro file* riporta le sue partite dal
loro file quando c'è ancora. La compattazione aspetta che un segmento del genere sia sistemato, e un database aperto in
sola lettura non viene mai modificato.

Le partite eliminate o sostituite, fusioni comprese, mantengono il loro spazio nei file. *Compatta* riscrive senza di
esse i segmenti che le contengono: ogni partita mantiene il suo numero (una partita eliminata solo le sue
intestazioni), e l'albero delle aperture resta valido. I vecchi file sono conservati fino alla chiusura di RookStudio:
fino ad allora *Annulla la compattazione* li rimette, e lo spazio viene restituito alla chiusura. Le importazioni e i
salvataggi nel database aspettano mentre si compatta; la lista, l'albero e le ricerche funzionano. Quando il disco non
ha abbastanza spazio per la copia, *Compatta segmento per segmento* richiede lo spazio di un solo segmento, ma non si
può annullare.

## La pagina Aperture
<!-- en: the-openings-page 2a41e6b8 -->

I suoi repertori: ciascuno un file PGN del profilo (una partita e le sue varianti, per il Bianco o per il Nero), che la
pagina Scacchiera apre e modifica come una partita (*Apri il suo file sulla scacchiera*), e che *Stampa…* stampa (si veda
[Esportare e stampare](#esportare-e-stampare)). Uno è attivo: la stella della
scheda Albero vi aggiunge la mossa mostrata, o la toglie, qualunque sia il lato al tratto; la prima stella crea un
repertorio quando non ce n'è nessuno. *Nuovo repertorio…* ne crea uno in quattro modi (si veda [Un nuovo
repertorio](#un-nuovo-repertorio)).

La **copertura** del repertorio attivo, nella sua scheda *Copertura*, si misura sui suoi database il cui albero delle
aperture è costruito (*Misurata su*: un chip per ciascuno, un clic lo toglie o lo rimette), in background: la quota
delle partite lungo il repertorio che trovano una risposta fino alla fine delle sue linee, o fino alla mossa 10 o 15.
Seguono le sue **lacune**, le più frequenti per prime: una mossa dell'avversario giocata abbastanza spesso senza una
risposta del repertorio, o una linea che finisce su una mossa dell'avversario. Un clic mostra la posizione, con l'albero
accanto; il tasto destro propone anche il suo rapporto sull'apertura (si veda [Il rapporto
sull'apertura](#il-rapporto-sullapertura)).

### Un nuovo repertorio
<!-- en: a-new-repertoire 631f2fe0 -->

*Nuovo repertorio…* in alto a destra della pagina Aperture (Ctrl+K: *Nuovo repertorio…*) apre un foglio al posto della
pagina, con quattro modi per crearne uno: *Proposto dai suoi database*, *Letto dalle sue partite*, *Un repertorio di
partenza* e *Vuoto, come prima*. Esc torna alla pagina. *Crealo* (Invio) crea il repertorio con il nome mostrato, che
può cambiare: diventa quello attivo, e la pagina lo mostra subito nella sua scheda *Copertura*, con la sua copertura e le
sue lacune. *Annulla* sotto il titolo della pagina, o Ctrl+Z, lo elimina e cancella il suo file. Ctrl+K ha anche *Nuovo
repertorio: proposto dai miei database*, *… letto dalle mie partite* e *… uno di partenza*.

**Proposto dai suoi database.** Scelga il lato; le sue prime mosse (la scelta dello stile, o 1.e4, 1.d4, 1.c4, 1.Nf3;
con il Nero, contro tutto o contro una prima mossa); lo stile; *Fino alla mossa*, l'ultima mossa sua (8 all'inizio); e
*Almeno … partite per mossa* (200 all'inizio). RookStudio segue gli alberi delle aperture dei database sotto *Misurata
su*, gli stessi chip della copertura. Ovunque muova il suo avversario, ogni risposta giocata nel 5 % delle partite o più
riceve una risposta; ovunque muova lei, viene scelta una mossa tra quelle giocate in abbastanza partite, secondo la
regola dello stile:

- *Solido*: della metà di quelle mosse le cui partite sono le meno decisive (le meno vinte da una delle due parti),
  quella con il punteggio migliore;
- *Tagliente*: della metà le cui partite sono le più decisive, quella con il punteggio migliore;
- *Linee principali*: la più giocata, a meno che non ottenga 4 punti o più sotto la migliore di esse: allora la
  successiva più giocata che non è così indietro;
- *Linee secondarie*: quella con il punteggio migliore tra quelle giocate nel 2-20 % delle partite della posizione; se
  non ce n'è, la regola delle linee principali.

Un punteggio è quello della sua parte: una vittoria conta 1, una patta ½. Dove nessuna delle sue mosse è giocata in
abbastanza partite, la più giocata, quando ha 10 partite o più, termina la linea: così ogni linea finisce su una sua
mossa, la copertura alla fine delle linee è alta, e *Mossa 10* o *Mossa 15* mostra cosa c'è oltre. Una risposta dopo la
quale nessuna delle sue mosse ha nemmeno 10 partite è una lacuna: la linea finisce lì, e la pagina la elenca con le altre
lacune. Una posizione che un altro ordine di mosse raggiunge riceve risposta una volta sola. L'anteprima dà le sue mosse
linea per linea, ciascuna con le sue partite, il suo punteggio e il perché della scelta (*la più giocata; Nc3: punteggio
52 %*, o *la più giocata, in 37 partite (meno di 200): la linea finisce qui*); sopra, le posizioni, le linee che
finiscono su una mossa con meno partite, e le lacune, che sono in arancione. Un clic su una riga mostra la sua linea
sulla Scacchiera, con l'albero accanto. *Maestri (Lichess)* aggiunge le partite dei maestri dell'esploratore di Lichess
quando il suo account Lichess è collegato: una richiesta per ogni posizione, con il suo FEN e il suo token, niente dei
suoi database. Le risposte vengono conservate per la sessione; quando Lichess chiede una pausa, il resto della proposta
va avanti senza di esse.

**Letto dalle sue partite.** Un chip per ogni database che contiene partite giocate da lei con i suoi nomi (Impostazioni
› I suoi nomi), con quante; le partite in cui entrambi i giocatori sono lei vengono escluse, e non serve alcun albero
delle aperture. Scelga il lato, *Fino alla mossa* e *Almeno … delle sue partite in una posizione* (5 all'inizio). In ogni
posizione, la sua mossa più giocata; un'altra che gioca in un quarto delle sue partite lì viene tenuta come variante; le
mosse dei suoi avversari incontrate nel 5 % delle sue partite lì vengono seguite. Niente viene inventato: una posizione
che le sue partite non raggiungono abbastanza spesso resta una lacuna. L'anteprima dà le mosse che ha giocato, quanto
spesso e il suo punteggio; le posizioni in cui esita (nessuna mossa con tre quarti delle sue partite) sono in arancione,
*da decidere*.

**Un repertorio di partenza.** Sei repertori scritti per RookStudio dalle aperture con nome di Lichess e inclusi nel
programma: Bianco e Nero, per un principiante (fino alla mossa 6 o 7), un giocatore di circolo (fino alla mossa 10) e un
giocatore di torneo (fino alla mossa 14). Ogni scheda dice cosa gioca e la sua dimensione; le frecce ne scelgono una.
*Adottalo* (Invio, o un doppio clic) ne fa una copia sua, che modifica come qualsiasi repertorio. Le loro mosse portano
i nomi delle aperture come commenti, che l'allenamento mostra dopo una risposta giusta.

**Vuoto, come prima.** Un nome e un lato; le mosse vengono dalla stella della scheda Albero, dal rapporto sull'apertura
e dal catalogo (*Al repertorio*).

### L'albero del repertorio e le mosse importanti
<!-- en: the-repertoires-tree-and-important-moves 6a946da2 -->

Il repertorio scelto ha quattro schede: *Albero*, *Copertura* (la sua copertura e le sue lacune, sopra), *Allenamento*
(il riquadro *Allenamento*, si veda [Allenare un repertorio](#allenare-un-repertorio)) e *Nelle sue linee* (si veda
[Nelle sue linee e posizioni seguite](#nelle-sue-linee-e-posizioni-seguite)). Ctrl+Pag↓ e Ctrl+Pag↑ passano dall'una
all'altra.

La scheda **Albero** mostra le linee del repertorio come righe, *Linea · la sua mossa per ultima*. Una riga parte da una
posizione in cui il suo avversario ha più risposte pronte, segue le mosse che si susseguono da sole, e finisce sulla sua
mossa: «4.e5 c5 5.a3 Bxc3+ 6.bxc3 Ne7». Le righe di quelle risposte sono sotto, rientrate. Dove lei stessa ha due mosse
pronte, ciascuna ha la sua riga, con le stesse mosse prima. Una riga che arriva a una posizione che l'albero mostra
altrove, con un altro ordine di mosse, dice dove prosegue il suo ramo (*→ come 3.exd5 exd5 4.Nf3*); una linea che
finisce su una mossa del suo avversario è in arancione (*nessuna sua mossa*). *Posizioni* conta le sue posizioni nel
ramo, ciascuna una volta; *Allenamento* dice cosa ha da ripassare oggi (*2 da ripassare*), mai allenato (*3 nuovi*), o
*aggiornato*.

- **↑ ↓**: scelgono una riga; **← →** chiudono e aprono il suo ramo.
- **Invio**, o un doppio clic: la riga nella pagina Scacchiera, con l'albero accanto.
- **I**, o la stella della riga: la sua mossa segnata come importante, o non più. Ctrl+Z ritira il segno.

Una **mossa importante** ritorna più spesso nell'allenamento: la sua posizione viene programmata per il 95 % di
probabilità di ricordarla invece del 90 %, e un errore su di essa la fa richiedere di nuovo lo stesso giorno, due ore
dopo che l'ha di nuovo indovinata nella sessione. Il segno viene scritto nel PGN del repertorio come comando del
commento della mossa, `[%imp]`, che gli altri programmi ignorano e RookStudio rilegge. La stella di una riga segna la
sua ultima mossa sua; una mossa precedente segnata come importante ha una ★ dopo di sé. Nella pagina Scacchiera, Ctrl+K
*Segna la mia mossa come importante* segna la mossa che porta alla posizione mostrata quando è sua nel repertorio attivo
(*La mia mossa non è più importante* toglie il segno).

**Allena da qui**, accanto all'albero (sotto di esso in una finestra stretta, e nella scheda *Allenamento*), allena
dalla riga scelta:

- *Questa variante, 5 volte*: le sue mosse lungo la variante attraverso la riga, la prima scelta del suo repertorio dove
  il suo avversario ha più risposte, cinque volte di fila (*Volte* lo cambia);
- *Tutto il ramo, una volta*: ciascuna delle sue posizioni nel ramo, una volta;
- *Prima le sue mosse importanti*: lo stesso, prima quelle con la stella.

*Inizia · Invio · 25 domande* lo avvia nella pagina Scacchiera come una sessione dell'allenamento del repertorio: le
viene chiesta la sua mossa, le mosse del suo avversario vengono giocate lungo l'albero, Alt+H un suggerimento, Spazio
«Non lo so». Le sue risposte contano nella ripetizione dilazionata come le altre. Tab dà i tasti al pannello (↑ ↓ il
modo, ← → le volte, Invio avvia), Esc li restituisce all'albero; una cornice blu mostra quale parte li ha.

Dalla pagina Scacchiera, Ctrl+K *Allena la linea da qui* su una posizione di uno dei suoi repertori apre lì il suo
albero, con *Questa variante, 5 volte* pronto: Invio lo avvia (*Allena tutto il ramo da qui* e *Allena prima le mosse
importanti, da qui* scelgono gli altri modi). Dopo che la stella della scheda Albero ha aggiunto una mossa, *Allena da
qui* accanto al suo *Annulla* fa lo stesso.

### Una partita nel repertorio
<!-- en: a-game-into-the-repertoire c3151ba8 -->

**Alt+R** nella pagina Scacchiera mette la partita mostrata in un repertorio, in un pannello sopra le schede.
*Repertorio* indica il repertorio in cui va: quello attivo, o il suo primo della parte che ha giocato nella partita
(Impostazioni › *I suoi nomi*), o *Un nuovo repertorio per il Bianco* o *per il Nero*. *fino a* è la sua ultima mossa:
all'inizio la mossa in cui la partita esce dalla teoria dei suoi database, la prima mossa giocata in meno di 10 partite
dei loro alberi delle aperture (quelli di *Misurata su* della copertura); senza un albero, la mossa 10. **−** e **+**, i
pulsanti o i tasti, tolgono una mossa o ne aggiungono una.

L'*Anteprima* dice cosa aggiunge prima che cambi qualcosa: «6…cxd4 7.cxd4 Nh6 8.Nc3: 4 posizioni in più, le sue mosse
6…cxd4 e 7…Nh6, 2 risposte preparate». Le mosse della parte del repertorio diventano sue; quelle del suo avversario,
risposte che prepara, accanto a quelle che ha. Dove il suo repertorio ha già un'altra mossa sua, la sua resta: la mossa
della partita e quelle dopo non vengono prese, e l'anteprima lo dice in arancione («A 7…Nge7, lei gioca 7…Nh6»). Una
linea che finisce su una mossa del suo avversario è una lacuna, e anche questo l'anteprima lo dice.

*Aggiungi · Invio* la aggiunge al PGN del repertorio, ogni mossa dove le sue linee raggiungono la sua posizione,
qualunque sia l'ordine di mosse. **Ctrl+Z**, o *Annulla*, la ritira finché il pannello è visibile (un repertorio creato
per essa viene eliminato); **Esc** chiude il pannello. Il tasto destro su una mossa della notazione, *Al repertorio fino
a qui*, lo apre fino a quella mossa; anche Ctrl+K *Aggiungi la partita al repertorio*. Solo una partita dalla posizione
iniziale standard va in un repertorio.

### Allenare un repertorio
<!-- en: training-a-repertoire d0980d59 -->

Ogni posizione di un repertorio in cui tocca a lei, e in cui il repertorio ha la sua mossa, è una posizione da allenare.
RookStudio gliele chiede ancora e ancora, a intervalli sempre più lunghi ogni volta che le sa, con FSRS, la
ripetizione dilazionata usata da Anki: una posizione a cui risponde giusto ritorna dopo qualche giorno, poi dopo
settimane; una che sbaglia ritorna più avanti nella sessione, poi il giorno dopo (una mossa importante lo stesso giorno).

Il riquadro **Allenamento**, nella scheda *Allenamento* di un repertorio della pagina Aperture, conta le posizioni da
ripassare oggi, le nuove di oggi e quelle che sa, da ripassare più avanti. *Inizia · N posizioni* (Invio) chiede le
posizioni da ripassare, poi le nuove di oggi; *Solo le nuove* chiede soltanto quelle nuove. Le nuove posizioni arrivano
nell'ordine in cui i suoi database le incontrano più spesso, prima le più giocate, al massimo 20 al giorno (il pulsante
accanto, *20 al giorno*, cambia il limite). Sotto: ciò che torna domani, entro tre giorni ed entro una settimana.
*Allena da qui*, sotto il riquadro, allena una variante o un ramo dell'albero del repertorio (si veda [L'albero del
repertorio e le mosse importanti](#lalbero-del-repertorio-e-le-mosse-importanti)).

Una sessione occupa la pagina Scacchiera, la cui colonna diventa quella dell'allenamento; la partita che era sulla
scacchiera aspetta tra le partite recenti e torna dopo. RookStudio gioca le mosse del suo avversario lungo il
repertorio fino a ogni posizione, per prime le mosse che i suoi database giocano di più dove il repertorio ne ha più di
una. Giochi la sua mossa sulla scacchiera, o la digiti (le sue lettere, poi Invio). Durante la domanda, l'albero, i
motori e le sue note sono nascosti; tornano con la risposta.

- **Alt+H**: il suggerimento successivo (si veda [Suggerimenti, un passo alla
  volta](#suggerimenti-un-passo-alla-volta)): il momento (quante mosse ha qui il repertorio), l'idea, il pezzo cerchiato
  in blu, la mossa (H da sola inizia una mossa del pedone h).
- **Spazio**: «Non lo so», e la mossa viene mostrata.
- **Esc**: ferma. Ciò a cui ha risposto viene conservato; la sessione successiva prosegue con ciò che resta da
  ripassare.

Ogni risposta viene valutata da sola, senza pulsanti da premere: giusta al primo tentativo, *buona*; giusta dopo il
momento, l'idea o il pezzo di un suggerimento, o dopo più di 20 secondi, *difficile*; giusta dopo che la mossa è stata
mostrata, sbagliata, o «Non lo so», *di nuovo*. Una risposta giusta mostra il commento del repertorio sulla mossa e
quando la posizione ritornerà; la successiva arriva con Invio, o da sola dopo un secondo (il *…* accanto lo cambia, e il
mouse sulla risposta la trattiene). Una sbagliata mostra la mossa del suo repertorio sulle sue case, in verde: *Riprova*
(Invio) la chiede di nuovo; *Vedi l'albero qui* mostra la posizione con la scheda Albero; *Aggiungi … al repertorio* fa
della mossa che ha giocato una seconda risposta accettata lì (Ctrl+Z la toglie).

Alla fine: i conteggi, le mosse che ha sbagliato (un clic mostra la posizione, con la mossa del suo repertorio) e
*Ripassa ora le … posizioni sbagliate*.

I ripassi vengono conservati nel profilo accanto al repertorio (`Najdorf.training.json`, e `Najdorf.reviews.jsonl`,
una riga per risposta): il suo PGN non cambia. Una mossa cambiata nel repertorio rende di nuovo nuova la sua posizione.
Niente esce dalla macchina. Le posizioni da ripassare contano nel ripasso del giorno insieme agli altri tipi (si veda [Il
ripasso del giorno](#il-ripasso-del-giorno)); anche Ctrl+K *Allena il repertorio*. Mentre una delle sue partite si gioca
in diretta su Lichess, l'allenamento aspetta; le posizioni sulla linea di una delle sue partite per corrispondenza sono
escluse finché non finisce.

### Nelle sue linee e posizioni seguite
<!-- en: in-your-lines-and-followed-positions e76e07aa -->

La scheda *Nelle sue linee* di un repertorio, accanto ad *Albero*, *Copertura* e *Allenamento*, elenca le partite
arrivate dalla sua ultima visita che sono passate attraverso le sue linee, cioè che vi hanno giocato una delle sue mosse:
un database importato, le sue partite Lichess, un turno conservato in *Trasmissioni*. La sua etichetta le conta. Sono
raggruppate secondo la linea dell'albero in cui lasciano le sue linee, con *Partite* e *Dove la lasciano*:

- *una lacuna*, in arancione: una mossa del suo avversario a cui non ha risposta, o dopo la quale la sua linea finisce
  senza la sua mossa;
- *preparata*: la mossa del suo avversario era nelle sue linee, e il giocatore della sua parte nella partita è poi
  andato per un'altra strada;
- *nelle sue linee fino alla fine*: le partite hanno seguito la linea fino alla sua fine; *fino alla sua ultima mossa*:
  sono finite in essa.

I chip scelgono la fonte: *Tutte*, ogni database con nuove partite, e *Diretta*, le partite dei turni trasmessi che
segue, mentre vengono giocate. Un clic su una linea apre le sue partite nella lista del loro database; un clic su *Dove
la lasciano* mostra la posizione sulla Scacchiera, con l'Albero. Le partite vengono misurate in background dopo ogni
importazione, senza alcuna rete; *Annulla* ferma una misura lunga. Una visita di due secondi o più segna le partite come
viste; *Mostra di nuovo le ultime* mostra quelle dalla visita precedente. Un database che nessuna visita ha visto conta
come nuovo quando è stato importato nelle ultime due settimane.

**Posizioni seguite.** La campanella della scheda Albero della pagina Scacchiera, o Ctrl+K *Segui questa posizione*,
segue la posizione mostrata; il suo tasto destro, o *Ogni posizione di …* nella scheda, segue un intero repertorio.
Quando una partita di un turno trasmesso che segue raggiunge una posizione seguita, o lascia le linee di un repertorio
che segue, un avviso nell'angolo della finestra lo dice («Lindqvist – Rossi ha appena giocato 6.Be2, una posizione che
segue (Turno 4)»): *Vedila* apre la partita sulla Scacchiera a quella mossa, seguita in diretta; con *Più tardi*, il
mosaico delle trasmissioni tiene la partita segnata con una campanella. Vengono lette solo le mosse dei turni che segue:
a Lichess non si chiede niente di più. Durante una delle sue partite in diretta su Lichess gli avvisi aspettano la sua
fine, e non ne viene dato nessuno sulla posizione di una delle sue partite in corso (fair play).

### Studi di teoria
<!-- en: theory-studies 8ba97ca4 -->

La parte **Teoria** della pagina Aperture (accanto a *Repertori*, nella riga del suo titolo) contiene i suoi studi di
teoria: file PGN annotati, le sue analisi o un libro in PGN, e studi Lichess. Le loro note compaiono nella scheda
Albero della pagina Scacchiera, in ogni posizione che commentano, qualunque sia l'ordine di mosse che vi porta.

*Aggiungi un PGN…*, o un PGN trascinato sulla pagina, aggiunge un file: RookStudio lo legge dov'è, in background, e lo
rilegge da solo quando cambia sul disco. La teoria non vi scrive mai, e niente esce dalla macchina. *Da uno studio
Lichess…* aggiunge uno dei suoi studi Lichess letti su questa macchina (si veda [I suoi studi
Lichess](#i-suoi-studi-lichess)): viene letta la sua copia nel suo profilo, e riletta con lo studio.

Cosa diventa una nota: ogni posizione annotata del file, varianti comprese, con i commenti prima e dopo la mossa, i
suoi simboli (!, ?!, ±…), una valutazione scritta (`[%eval]`), e le sue frecce e case; il commento di una partita prima
della sua prima mossa è una nota sul suo inizio. I commenti dell'assistente non lo sono (si veda [I commenti
dell'assistente](#i-commenti-dellassistente)): riguardano la mossa di una partita, e l'assistente commenta qualsiasi
posizione su richiesta. I commenti dei suoi repertori compaiono allo stesso modo, sotto i loro nomi (*Anche i commenti
dei suoi repertori*, sotto l'elenco).

Ogni studio mostra i suoi numeri: le posizioni annotate, i commenti, i simboli e le valutazioni. *Mostra le sue note
nell'albero* (attivo all'inizio) le nasconde, o le mostra di nuovo. *Aprilo sulla Scacchiera* (Invio, o un doppio clic
nell'elenco) vi apre le sue partite come copia: Ctrl+S salva una partita altrove, e il file resta come lo scrive il suo
autore. *Toglilo dalla teoria* (Canc) lascia il file dov'è, e *Annulla* lo rimette. Un file spostato altrove lo dice,
con *Trovalo…*.

Nella **scheda Albero**, la colonna *Teoria* segna le mosse che i suoi studi commentano: i loro simboli, e quante note
dicono più di un simbolo. Sotto le mosse, **Cosa dicono i suoi studi** elenca le note della posizione mostrata: la
fonte di ciascuna, dove si trova (*dopo 7.f4*, *su 7…Qb6*, o *trovata per trasposizione* con le sue mosse quando
raggiungono la posizione in un altro ordine), il suo testo, e la sua linea, che un clic apre sulla Scacchiera alla sua
mossa. Il mouse su una nota su una mossa mostra la mossa come freccia dell'albero; su una nota sulla posizione, le sue
frecce e case sulla scacchiera. Nella scheda **Notazione**, *Teoria · 3* sopra le mosse dice quante note ha la
posizione, e porta alla scheda Albero (Alt+3). Mentre una delle sue partite si gioca in diretta su Lichess, le note
sono nascoste insieme all'albero.

### Il catalogo delle aperture
<!-- en: the-openings-catalogue 72f9fd45 -->

La parte **Catalogo** della pagina Aperture (accanto a *Repertori* e *Teoria*, nella riga del suo titolo; Ctrl+K *Il
catalogo delle aperture*) elenca le 3.865 aperture a cui Lichess dà un nome (la sua tabella, CC0), per famiglia, con i
loro nomi in inglese come li scrivono le intestazioni delle partite.

A sinistra, le famiglie, prima quelle con più varianti con nome, ciascuna con il suo numero di varianti. I chip
*Tutte*, *A* … *E* tengono le famiglie con una linea di quella lettera ECO. La ricerca sopra di esse (Ctrl+F) accetta
parole di un nome (*french milner*, senza accenti e apostrofi se preferisce), mosse dall'inizio (*e4 e6 d4 d5*,
numerate o no), mosse dove le mette il loro numero (*3…c5 4.Nf3*), un codice ECO o il suo inizio (*C02*, *B9*), o più
di questi insieme (*Sicilian Bb5*: le linee della Siciliana che giocano Bb5). Le famiglie elencano allora quelle che
trova, prima le più numerose, ciascuna con quante; Invio o ↓ va alle varianti trovate, Esc la cancella.

Al centro, le varianti della famiglia scelta ad albero: ciascuna sotto la variante da cui vengono le sue mosse (il
Milner-Barry Gambit sotto il Paulsen Attack, sotto l'Advance Variation), nell'ordine dei loro codici ECO, poi delle loro
mosse. Una riga dà il suo codice ECO, il suo nome sotto quello della variante madre, le sue mosse dopo quelle della
variante madre, e le sue **partite**: quelle dei suoi database il cui albero delle aperture è costruito (quelli che *I
miei database* somma nella scheda Albero) che raggiungono la posizione, con qualsiasi ordine di mosse, contate in
background. Senza un tale database la colonna non viene mostrata, e la parte lo dice con ciò che ne costruisce uno. La
tabella nomina alcune posizioni secondo la variante in cui si trovano (l'Advance Variation a 3.e5, 3…c5, 4.c3 e 4…Nc6):
sono una variante, una riga. Durante una ricerca, le varianti trovate compaiono con quelle sotto cui stanno, in grigio.

A destra, la variante scelta: il suo nome, le sue mosse e la sua posizione, e

- *Sulla Scacchiera* (Invio, o un doppio clic sulla sua riga): la posizione e le sue mosse nella notazione, con la
  scheda Albero aperta su di essa; *Indietro* torna al catalogo;
- *Le sue partite (…) nella lista*: le partite dei suoi database che la raggiungono, nella lista della pagina Database
  (il database scelto quando più di uno ne ha);
- *Il suo rapporto sull'apertura* (si veda [Il rapporto sull'apertura](#il-rapporto-sullapertura));
- *Al repertorio*: le sue mosse aggiunte al repertorio attivo, o, se non ce n'è, a uno nuovo della parte che gioca la
  sua ultima mossa; Ctrl+Z le toglie.

I tasti: ↑ ↓ scelgono una famiglia, → (o Invio) la apre; ↑ ↓ scelgono poi una variante, ← torna alle famiglie, Invio
mostra la variante sulla Scacchiera. In Ctrl+K, *Apertura: …* trova ogni apertura con nome dalle sue parole, prima i
nomi più corti (*Milner*, poi Invio: il gambetto della Francese sulla Scacchiera).

Il nome dell'apertura della pagina Scacchiera compare sotto la scacchiera, a destra, e nella scheda Albero sopra le
mosse, qualunque sia la fonte dell'albero: l'ultima posizione delle mosse della partita a cui la tabella dà un nome
(anche una trasposizione trova il suo nome). Un clic lo mostra nel catalogo.

## Progetti di analisi
<!-- en: analysis-projects 38f83982 -->

Un progetto di analisi affida una o più posizioni ai suoi motori per ore o giorni. Fanno crescere un albero di analisi
di mosse candidate e risposte, approfondiscono le linee che contano e conservano tutto ciò che trovano; lei percorre
l'albero e lo guidi mentre cresce. La pagina **Progetti di analisi** è nella vista già pronta *Analisi* (Ctrl+3 quando
la aggiunge: la Home la propone una volta, *Non ora* lascia le sue viste come sono), in *Tutto* e in Ctrl+K *Progetti di
analisi*. Una coda di partite e una ricerca di novità sono altri due tipi (si veda [Una coda di
partite](#una-coda-di-partite) e [Novità lungo una linea](#novità-lungo-una-linea)).

- **Un nuovo progetto**: *Nuovo progetto…*, o Ctrl+K *Analizza questa posizione a fondo* dalla Scacchiera, apre il
  foglio del progetto nella pagina. Parte dalla posizione che mostra la Scacchiera, o da posizioni incollate o lette da
  un file (EPD o FEN, una per riga), ognuna allora analizzata una volta e conservata, senza albero. *Inizia* (Invio) lo
  avvia; Esc torna indietro.
- **Preimpostazioni**: *Un'occhiata* (10 minuti, 8 secondi per posizione, un albero stretto), *Una notte* (8 ore, 15
  secondi, un albero medio), *Una mossa per corrispondenza* (finché non lo ferma, 20 secondi o 28 semimosse), o *Su
  misura*. *La forma dell'albero* contiene il resto: la larghezza, le alternative al massimo per ogni lato, il tempo o
  la profondità per posizione, la lunghezza delle linee, le mosse tematiche sempre provate dove sono legali (*Nd5, g4*),
  i limiti oltre i quali una linea è vinta o persa e non viene più approfondita, e la verifica di una mossa che sembra
  migliore di tutte, seguita subito sei semimosse più avanti.
- **Il lato preferito**: il lato che prepara. L'albero cerca allora la mossa migliore di quel lato contro ogni risposta
  sensata, molte meno posizioni per la stessa fiducia. Scegliere un repertorio lo imposta e mette le mosse del
  repertorio nell'albero.
- **Cosa sa l'albero fin dall'inizio**: le sue analisi conservate, le valutazioni di Lichess offline (dove scavare
  prima, mai un valore; si veda [Le valutazioni di Lichess, offline](#le-valutazioni-di-lichess-offline)), le mosse dei
  suoi database (prima quelle dei giocatori più forti), le tablebase (una linea che arriva ai loro pezzi prende il loro
  risultato esatto) e le mosse del repertorio. Se lo spunta, anche le mosse degli umani, dall'explorer di Lichess (i
  giocatori con 2000 e più): serve il suo account collegato, e chiede una posizione alla volta, prima le risposte
  che i suoi avversari giocheranno davvero. Ogni risposta è conservata sul disco; non si chiede nulla mentre gioca una
  partita dal vivo, né per una posizione delle sue partite in corso.
- **I motori**: uno o più della sua libreria, qui o su una macchina (si veda [Macchine](#macchine)), ognuno in tante
  copie di tanti thread. Quando due motori valutano una posizione con più di 0,25 di scarto, la posizione diventa un
  compito.
- **I core**: un progetto divide i core lasciati dai tornei e dalla Scacchiera con gli altri suoi progetti in corso,
  secondo la propria quota. Un torneo che inizia ha la precedenza, e il progetto riprende dopo.

La pagina mostra i progetti a sinistra, l'albero di quello scelto al centro e la sua coda a destra.

- **L'albero**: la scacchiera della posizione guardata (il lato preferito in basso), le mosse che l'albero vi ha con
  *Minimax* (quanto vale la mossa una volta giocate le migliori risposte che l'albero conosce), *Motore qui* (la ricerca
  della sola posizione della mossa), le posizioni del ramo, il parere di ogni motore, *Umani* (la quota della mossa nelle
  partite giocate lì: la risposta dell'explorer di Lichess quando è conservata, altrimenti i suoi database) e i suoi
  segni. I punteggi sono dal punto di vista del Bianco. ↑ ↓ scelgono una mossa, → o un doppio clic vi entra, ← torna
  indietro; i pulsanti sopra la scacchiera riportano a qualsiasi mossa della linea.
- **Guidare**: *Segui* (S) analizza oltre solo quella mossa nella sua posizione, *Escludi* (E) non la analizza più. Le
  mosse giocate sulla scacchiera si uniscono alla linea; *Analizza queste posizioni* (Invio) le manda in testa alla
  coda. *Un'alternativa qui*, *Gioca 10 mosse da qui*, *Analisi infinita qui* (fino a *Termina* nella coda), *Rendila
  una radice* (il tempo del progetto diviso tra le sue radici) e *Segna…* (critica, interessante, buona, dubbia, con la
  sua nota).
- **La coda**: la fase (cercare alternative o prolungare le linee), i compiti come quadrati (fatti in grigio, in corso
  in blu, chiesti da lei in arancione, in attesa in chiaro), la posizione, il motore e la linea di un compito con un
  clic, con *Termina*, *Rimuovi* e *Vedi la posizione*, e il tempo che serve ancora alla fase. Ogni compito finito viene
  scritto subito sul disco: un crash o un'interruzione di corrente non fanno perdere nulla, e il progetto riprende da
  dove era.
- **Esporta…**: la linea migliore sulla Scacchiera (F4, come variante della partita della Scacchiera quando mostra la
  posizione), nel repertorio del progetto, un libro Polyglot delle mosse dell'albero (nella cartella `books` del
  profilo), un file EPD delle sue posizioni con i loro valori.

Ogni ricerca abbastanza profonda viene conservata, anche quella della Scacchiera (20 semimosse o più): la scheda Analisi
dice *Già analizzata* quando una posizione torna con qualsiasi ordine di mosse, con *Inserisci la linea*, e la scheda
Albero ottiene una colonna *I suoi* con quanto vale ogni mossa nelle sue analisi conservate. Sono conservate nella
cartella `kept-analyses` del profilo.

Fair play: un progetto il cui albero raggiunge la posizione di una sua partita in corso su Lichess attende la fine di
quella partita, con l'albero nascosto nel frattempo; mentre gioca una partita dal vivo, tutti i progetti attendono
e nessuno mostra il proprio albero.

### Una coda di partite
<!-- en: a-queue-of-games 742b360f -->

Una coda affida delle partite ai suoi motori per una notte, come un altro tipo di progetto di analisi. In una lista di
partite, Ctrl+K *Analizza queste partite…* prende le partite scelte, altrimenti la lista così come è filtrata; sulla
Scacchiera, *Aggiungi la partita alla coda di analisi* aggiunge la partita mostrata. La coda si apre nella pagina
Progetti di analisi, in pausa: scelga per quanto tempo cercare ogni posizione, poi *Inizia* (Invio).

Ogni partita riceve il resoconto che la Scacchiera le dà a mano (Alt+G): gli stessi passaggi in nodi, su un thread
ciascuno, con una tabella hash vuota, fino ai nodi scelti per l'ultimo passaggio (320.000, 1,28 M, 5,12 M o 20,5 M per
posizione, ciascuno con il suo tempo stimato). Alcune partite vengono esaminate insieme, secondo i core. La tabella
mostra lo stato di ogni partita (in attesa, il suo passaggio in corso, fatta con la precisione di ciascun lato, saltata,
non riuscita), *Salta* e *Riavvia*; un doppio clic apre una partita sulla Scacchiera con il suo resoconto. Ogni
passaggio finito viene conservato nel profilo, così che una coda riprenda da dove era dopo un riavvio. Attende mentre è
in corso l'analisi della Scacchiera, lascia prima i core a un torneo, e si ferma durante una partita dal vivo; la pagina
Home la mostra in *In corso*.

Quando è spuntata, *Nelle partite del database* scrive le valutazioni ([%eval]) e l'annotazione, con le impostazioni di
*Annota la partita*, nelle partite del loro database man mano che sono finite, dopo aver preso una versione del database
prima della prima (Database › Versioni la restituisce). *Anteprima* apre sulla Scacchiera la prima partita finita,
annotata, senza scrivere nulla.

### Novità lungo una linea
<!-- en: novelties-along-a-line 7332ef18 -->

Una novità è una buona mossa che i suoi database hanno visto raramente o mai; altri programmi la chiamano TN, novità
teorica. Cercarle è un altro tipo di progetto di analisi. Ctrl+K *Cerca novità lungo questa linea* prende la linea della
Scacchiera fino alla posizione che mostra; nella pagina Aperture, il tasto destro su una riga dell'albero di un
repertorio (*Cerca novità in questo ramo*, anche in Ctrl+K) prende ciascuna delle sue posizioni nel suo ramo; anche la
pagina Progetti di analisi ha *Cerca novità…*. Si apre un foglio nella pagina:

- *La linea*, o *Il ramo*: le posizioni in cui muove la sua parte lungo di essa, dalla mossa 4 all'inizio (ogni buona
  mossa prima è già stata giocata; − e + spostano la prima), e *Il suo lato* per una linea della Scacchiera.
- *Una buona mossa*: entro 0.30 dalla migliore. Un motore della sua libreria cerca insieme le sei mosse migliori di
  ogni posizione (MultiPV 6).
- *Rara*: giocata in 5 partite al massimo nei suoi database con un albero delle aperture. Se spuntato, *E l'esploratore
  di Lichess* conta anche le partite dei giocatori di Lichess con rating 2000 e più: richiede il suo account collegato,
  ogni posizione viene chiesta una volta e la risposta conservata sul disco.
- *Il tempo*: *profondità 24 · ~1 min a posizione*, o *una notte, il ramo*: otto ore divise tra le posizioni, da un
  minuto a mezz'ora ciascuna. Alla fine della notte la ricerca va in pausa; *Riprendi* prosegue.

← → scelgono il tempo, Invio avvia, Esc torna indietro. Senza un motore, il foglio lo dice e *Motori popolari…* apre la
lista della pagina Motori; il foglio resta aperto nel frattempo.

La ricerca procede in background, sui core dei progetti di analisi (una ricerca in corso conta come un progetto in
più); la pagina Home la mostra in *In corso* con il suo avanzamento e *Pausa*. Ogni posizione cercata viene conservata
subito, nel profilo, così che una ricerca riprenda da dove era dopo un riavvio, e nelle sue analisi conservate: la
scheda Albero della Scacchiera mostra quanto vale ogni mossa nella sua colonna *I suoi*. Non si cerca nulla mentre gioca
una partita in diretta, né mentre una delle sue partite in corso è in una delle sue posizioni. Niente esce dalla
macchina a meno che *E l'esploratore di Lichess* sia spuntato.

Ogni posizione diventa una scheda quando la sua ricerca finisce: *Dopo 3…c5, mossa 4 del Bianco*, e la mossa delle
partite con il suo valore e le sue partite (*la mossa delle partite: 4.c3, +0.27, 466 partite*). Quando due posizioni si
leggerebbero allo stesso modo, i loro titoli danno le loro ultime mosse finché differiscono (*Dopo 6.Bd3 cxd4 7.cxd4*),
e il tooltip di un titolo dà l'intera linea. Sotto, i candidati: il loro valore (per il Bianco, chiunque muova), le loro
partite (*mai giocata*, o quante) e quanto distano dalla migliore (*a 0.22 dalla migliore*). Anche una mossa rara fino al
doppio di quella distanza viene elencata, *fuori dalla finestra, tenuta come riferimento*. ↑ ↓ scelgono un candidato,
poi:

- *Sulla Scacchiera* (Invio): la posizione con la mossa e la linea del motore dopo di essa, in una partita a sé, con
  l'Albero accanto.
- *Al repertorio, come variante* (R): nel repertorio del ramo, altrimenti in quello attivo della sua parte, altrimenti
  nel primo della sua parte (uno nuovo quando non ce n'è), dove le sue linee raggiungono la posizione con qualsiasi
  ordine di mosse, altrimenti con le mosse prima di essa. Ctrl+Z la ritira.
- *Approfondisci questo candidato* (D): la mossa cercata da sola, sei semimosse più a fondo, con la sua continuazione,
  prima delle posizioni rimaste; la scheda dice allora *cercata più a lungo: +0.05 a profondità 30* e la linea.

Spazio mette in pausa e riprende la ricerca; *Elimina…* la rimuove, e le analisi che ha fatto restano conservate.

## La pagina Allenamento
<!-- en: the-training-page f8ae50c7 -->

La pagina **Allenamento** raccoglie ciò che torna oggi, poi gli esercizi per tipo. Si trova nella barra laterale tra le
Aperture e Lichess, nelle viste *Studio* e *Tutto*. Una vista che ha creato prima non cambia da sola: la pagina Home
propone una volta di aggiungere la pagina alla vista mostrata (*Aggiungila a …*, o *Non ora*), e nel frattempo Ctrl+K
*Allenamento* porta lì.

Il suo titolo ha dieci parti: **Oggi** (il ripasso del giorno, i tipi di esercizi, i problemi da avviare), **Corsi**
(partite commentate che chiedono cosa giocherebbe, e le lezioni sui finali, si veda [Corsi](#corsi)), **Problemi** (la
stessa scelta di problemi, il database di Lichess conservato sul suo disco, i suoi risultati per tema), **Calcolo** (le
sue mosse candidate e le sue linee intere, si veda [Calcolo](#calcolo)), **Collezioni** (i suoi esercizi, si veda
[Collezioni di esercizi](#collezioni-di-esercizi), e quelli estratti dalle partite di un database, si veda [Esercizi da
un database](#esercizi-da-un-database)), **I miei errori** (si veda [I suoi errori come
esercizi](#i-suoi-errori-come-esercizi)), **Indovina le mosse** (si veda [Indovinare le mosse](#indovinare-le-mosse)),
**Finali** (si veda [Finali contro le tablebase](#finali-contro-le-tablebase) e [Matti](#matti)), **Visione** (si veda
[Visione della scacchiera](#visione-della-scacchiera)) e **Traguardi** (le tappe dell'allenamento in tutti i suoi tipi,
si veda [Traguardi](#traguardi)). Una scheda per ogni tipo di esercizio porta alla sua parte; *Gioca una posizione*,
dopo la scheda di *Indovina le mosse*, porta la posizione della pagina Scacchiera nella pagina Gioca, per giocarla
contro un motore con un obiettivo (si veda [Giocare una posizione](#giocare-una-posizione)). Ogni esercizio dà i suoi
suggerimenti allo stesso modo (si veda [Suggerimenti, un passo alla volta](#suggerimenti-un-passo-alla-volta)). Tutto
funziona offline; ciò che va a Lichess viene indicato dove lo sceglie.

### Il ripasso del giorno
<!-- en: the-days-review 7a6b13a2 -->

*Da ripassare oggi* conta ciò che ogni tipo di allenamento ha da ripassare oggi, ciascuno con la sua ripetizione
dilazionata (FSRS), in un'unica coda: gli errori delle sue partite (si veda [I suoi errori come
esercizi](#i-suoi-errori-come-esercizi)), con le mosse sbagliate in una visita guidata, le mosse di *Indovina le mosse*
rimaste senza punti e le tattiche che un motore le ha lasciato e che lei ha mancato (si veda [Tattiche lasciate da
trovare](#tattiche-lasciate-da-trovare)), le posizioni dei suoi repertori (il loro allenamento resta nella pagina Aperture, si veda [Allenare
un repertorio](#allenare-un-repertorio)), i problemi e i finali che ha sbagliato, le domande dei corsi che ha sbagliato
(si veda [Corsi](#corsi)), le posizioni in cui una partita giocata con un obiettivo è andata male (si veda [Giocare una
posizione](#giocare-una-posizione)) e gli esercizi di calcolo che ha sbagliato (si veda [Calcolo](#calcolo)). *Ripassa
tutto* (Invio) li propone uno dopo l'altro nella pagina Scacchiera: i suoi errori da ripassare, le posizioni da
ripassare di ogni repertorio, i problemi da ripassare, i finali, le domande dei corsi, i momenti delle posizioni
giocate, poi gli esercizi di calcolo. Alla fine di ciascuno, *Avanti: …* (Invio) prosegue, *Torna alla pagina
Allenamento* (Esc) si ferma lì; ciò a cui ha risposto viene conservato. Accanto al pulsante, il tempo che dovrebbe
servire, secondo il ritmo delle sue risposte; sotto, ciò che torna domani ed entro tre giorni. Quando errori, problemi o
esercizi di calcolo sono da ripassare insieme ad altri tipi, *Solo i miei errori*, *Solo i problemi* e *Solo gli
esercizi di calcolo* li ripassano da soli.

*In corso* della pagina Home ha lo stesso conteggio (*35 da ripassare oggi · Ripassa tutto*), e un clic ripassa tutto;
lo stesso fa Ctrl+K *Ripassa tutto*.

### Suggerimenti, un passo alla volta
<!-- en: hints-one-step-at-a-time ee946a99 -->

Un esercizio che offre un suggerimento lo dà come una scala di quattro passi: **il momento**, quanto è critica la
posizione (*Il suo avversario ha appena sbagliato: una mossa vince in modo decisivo.*, *Una sola mossa mantiene il
vantaggio.*, *C'è un matto in 2 mosse.*); **l'idea** (*Una forchetta, con scacco.*); **il pezzo**, la sua casa cerchiata
in blu sulla scacchiera; **la mossa**, le sue due case in blu (in un finale e in una partita contro un motore, una
freccia verde). Alt+H, il pulsante (*Un suggerimento · Alt+H*) o Ctrl+K *Il suggerimento successivo* sale di un passo;
il pulsante nomina allora ciò che dà il successivo (*Ancora · Alt+H (l'idea)*), e alla fine dice *La mossa è mostrata*.
I passi mostrati restano nella colonna, quelli a venire solo con il loro titolo, in grigio; sotto, quanto costano i
passi successivi. Un passo che non ha niente da dire viene saltato. H da sola inizia una mossa del pedone h: il
suggerimento è sotto Alt.

I passi vengono da ciò che sa ogni esercizio, mai da un modello linguistico: i temi Lichess di un problema, e la cattura
da non riprendere subito, altrimenti i fatti del commento della sua soluzione; il resoconto di un errore (quanto è
costata la sua mossa nella partita, i fatti della linea migliore del resoconto, altrimenti il suo tipo in *Su cosa
lavorare*); le mosse di un repertorio (quante ne ha lì, una mossa importante indicata, i fatti della mossa, altrimenti
la sua nota quando non nomina la mossa); il verdetto delle tablebase e quante mosse lo mantengono, poi l'idea propria
del finale; le linee del motore di analisi, un secondo di ricerca su un thread, in una partita contro un motore e mentre
si indovinano le mosse.

Quanto costano i passi dipende dall'esercizio:

- **Problemi e collezioni**: dopo il momento o l'idea, un problema che risolve conta come risolto ma difficile, e il suo
  rating non sale (in un lotto Lichess, la sua risposta va come non classificata); dopo il pezzo o la mossa, è
  sbagliato. Nel ripasso del giorno, risolto dopo il momento o l'idea, viene valutato *difficile*. Le corse non hanno
  suggerimenti.
- **Woodpecker**: il momento e l'idea lasciano il problema giusto nel ciclo; il pezzo e la mossa lo rendono sbagliato
  lì.
- **I suoi errori e l'allenamento di un repertorio**: il momento, l'idea e il pezzo rendono la risposta *difficile*; la
  mossa la rende *di nuovo*, e torna presto.
- **Finali**: nessun passo del pezzo, poiché la mossa è quella delle tablebase; il momento e l'idea sono gratuiti, la
  mossa fa sì che il finale non sia più fatto senza aiuto.
- **Una partita contro un motore**: tre suggerimenti a partita; una posizione in cui apre la scala conta come uno,
  qualunque passo vi salga, scritto nella partita.
- **Indovina le mosse e i corsi**: un punto in meno sui punti della mossa per ogni passo mostrato, mai sotto zero.
- **Calcolo**: solo il momento e l'idea, mai il pezzo né la mossa; un punto in meno sul totale ciascuno.

Nessun suggerimento viene dato mentre si gioca in diretta una delle sue partite su Lichess.

### Corsi
<!-- en: courses c23a50f8 -->

La parte **Corsi** trasforma una partita commentata in una lezione: la partita prosegue con i commenti e le varianti del
suo annotatore, e si ferma ai loro momenti per chiedere *Cosa giocherebbe?* Nessun motore giudica: qualsiasi mossa
legale viene accettata, poi vengono mostrate la mossa della partita e ciò che l'annotatore ne dice.

**Cosa c'è.** *In corso* elenca le partite iniziate, la più recente per prima, ognuna con le sue domande con risposta e
i suoi punti (*4 domande su 9 · 6 punti su 18*) e quando è stata giocata l'ultima volta: *Riprendi* (Invio, per la più
recente) prosegue da dove si era fermata, *Riproponi le sbagliate* ripropone le domande sbagliate di una partita finita.
*Inclusi in RookStudio* ha tre libri di pubblico dominio, con le mosse verificate, le varianti convertite in notazione
algebrica, i testi in inglese: *Morphy's Games of Chess*, commentato da Löwenthal (1860), *Chess Fundamentals* di
Capablanca (1921) e *Common Sense in Chess* di Lasker (1896); un clic prosegue con la prima partita non fatta. *Le
lezioni sui finali* spiegano una per una le posizioni dei diciotto finali della parte Finali, tre partite per lezione,
da giocare lì contro le tablebase; ogni finale di quella parte ha il suo collegamento *lezione ›*. *Le sue partite
commentate*: *Un file o un database…* studia un file PGN (tutte le sue partite, in ordine), una partita di un database
(il clic destro su di essa nella lista delle partite, *Studia come corso*) o la partita della pagina Scacchiera (Ctrl+K
*Studia come corso*). La scheda della parte Oggi riprende il corso in corso più recente.

**Dove si ferma.** *Si ferma*: *ai momenti dell'annotatore* (una mossa della partita con un commento, un simbolo !, ?,
!!, ??, !? o ?!, una variante al suo posto, o una domanda del suo autore, si veda [Una sua domanda nella
notazione](#una-sua-domanda-nella-notazione)), *a ogni mossa del Bianco*, *a ogni mossa del Nero*, o *solo alle domande
dell'autore*, che una partita con domande del suo autore propone. I commenti dell'assistente non sono di un annotatore.
*Orologio*: *nessuno*, o *2 minuti per domanda*; una domanda dell'autore con un orologio proprio lo conserva, e una
domanda il cui tempo scade conta come sbagliata. Cambiate durante un corso, le scelte valgono per le sue partite; nella
parte, per i corsi successivi.

**Una domanda** occupa la pagina Scacchiera, la cui colonna diventa quella del corso, come fanno i problemi. La colonna
legge le mosse dall'ultima domanda con i loro commenti (← e → le percorrono sulla scacchiera, Fine torna alla domanda,
un clic su una mossa mostra la sua posizione), poi chiede *Cosa giocherebbe?*, con il lato al tratto e i punti. Giochi
la sua mossa sulla scacchiera, o la digiti. La mossa della partita vale tutti i punti della domanda (2, a meno che il
suo autore non abbia detto altrimenti); la prima mossa di una delle varianti dell'annotatore al suo posto, la metà
(arrotondata per difetto), a meno che non sia segnata ? o ??; qualsiasi altra mossa, niente. Un suggerimento (Alt+H) dà
prima il suggerimento dell'autore quando la domanda ne ha uno, poi l'idea, il pezzo e la mossa (si veda [Suggerimenti,
un passo alla volta](#suggerimenti-un-passo-alla-volta)), ciascuno con un punto in meno. Il motore, l'albero e le sue
note sono nascosti durante la domanda.

**La risposta**: la sua mossa e quella della partita, i punti, e ciò che l'annotatore dice della mossa della partita (il
testo della soluzione dell'autore al suo posto). Quando la sua mossa è nelle varianti dell'annotatore, la colonna lo
dice, e se è segnata come errore; altrimenti *L'annotatore non dice nulla della sua mossa*: resta sulla scacchiera in
arancione mentre la partita prosegue con la propria, e *La mossa della partita sulla scacchiera* mostra quella. Sotto
*Le varianti dell'annotatore qui:*, *Giocala* gioca ciascuna sulla scacchiera, e ← e → la percorrono. *Avanti* (Invio)
prosegue; *Chiedi di nuovo* ripropone la domanda ancora una volta, per esercizio, con i punti della sua prima risposta
conservati; Esc ferma, e ciò a cui ha risposto viene conservato.

Alla fine della partita: i suoi punti, una tabella delle sue domande con le sue risposte, i loro punti e suggerimenti, e
*Ripassa le 3 domande sbagliate* (tante quante le sbagliate); *La partita successiva* (Invio) quando il corso ne ha
altre. Una domanda rimasta senza punti torna nel ripasso del giorno (si veda [Il ripasso del
giorno](#il-ripasso-del-giorno)), valutata secondo i suoi punti quando viene richiesta: tutti, *buona*; alcuni,
*difficile*; nessuno, *di nuovo*. L'avanzamento di ogni partita viene conservato nella cartella `courses` del profilo,
un file per partita con il suo PGN, così che riprenda anche senza la sua fonte; niente esce dalla macchina. Ctrl+K ha
*Corsi*, *Studia come corso*, *Riprendi il corso: …*, *Lezione sul finale: Lucena* e le altre lezioni, *Corso: …* per
ogni libro, e *Corso: un file PGN…*.

### Una sua domanda nella notazione
<!-- en: a-question-of-yours-in-the-notation e9fc7cb1 -->

Sulla Scacchiera per lo studio, il clic destro su una mossa della partita (non di una variante) offre *Aggiungi una
domanda qui…*, o *Modifica la domanda…* una volta che ne ha una; anche Ctrl+K. La mossa diventa una domanda quando la
partita viene studiata come corso. Un riquadro sotto le mosse dà i suoi *Punti* (2 all'inizio, 99 al massimo); un
*Suggerimento (costa un punto)*, mostrato prima dei passi della scala; un *Testo della soluzione*, mostrato dopo la
risposta al posto del commento della mossa (se vuoto, la soluzione è il commento); un *Orologio (secondi)* (se vuoto,
l'orologio del corso, se c'è). *Tieni* (Invio) la scrive, *Annulla* (Esc) lascia la mossa com'era, *Rimuovi la domanda*
(Canc, mentre nessun campo è in scrittura) la toglie; Ctrl+Z annulla ciascuna di queste azioni. Un «?» blu prima della
mossa la segna nella notazione.

La domanda viene scritta nel commento della mossa, come `[%rs question 2 "The king is weak" time=60]`: i punti, il
suggerimento, poi il testo della soluzione (`solution="…"`) e l'orologio, in qualsiasi ordine. Un altro programma la
conserva nel commento, o la tralascia; il PGN resta leggibile. Una partita con sue domande propone *solo alle domande
dell'autore* quando viene studiata come corso (Ctrl+K *Studia come corso · le domande dell'autore*).

### Problemi
<!-- en: puzzles 51014db4 -->

Lichess pubblica ogni mese i suoi problemi come database (database.lichess.org, CC0): 6.193.530 problemi a novembre
2026, ciascuno con il suo rating, i suoi temi e, prima della mossa 20, la sua apertura. RookStudio lo conserva sul suo
disco e le dà problemi da esso senza rete.

**Il database.** *Scarica* scarica il file (circa 295 MB) e lo legge mentre arriva in un archivio di circa 293 MB nel
profilo; il file stesso non viene conservato. Un download interrotto (*Annulla*, la rete, il programma chiuso) riprende
da dove si era fermato: *Continua*, o *Ricomincia*. *Un file già scaricato…* legge invece `lichess_db_puzzle.csv.zst`
dal suo disco. Una volta lì: *Aggiorna* chiede a database.lichess.org la data del suo file e legge un file più recente
mentre i problemi conservati continuano a rispondere; *Rimuovi i problemi* libera il disco (il suo rating, i suoi
risultati e i suoi problemi da ripassare restano, conservati a parte). Dalla macchina non esce nient'altro che la
richiesta del file.

**La scelta.** *Offline* (il database) o *Online* (il suo account Lichess, si veda [Problemi di Lichess
online](#problemi-di-lichess-online)); un tema tra i primi proposti, ciascuno con quanto spesso lo risolve al primo
tentativo, o tra *Tutti i temi…*, che elenca ogni tema e ogni apertura con i suoi problemi (digiti qualche lettera per
trovarne uno); e una difficoltà, uno dei cinque livelli di Lichess: *Molto facile* (600 punti sotto il suo rating), *Più
facile* (300 sotto), *Il suo rating*, *Più difficile* (300 sopra), *Molto difficile* (600 sopra). *Inizia · 20 problemi*
(Invio) avvia una serie vicina al rating scelto, mai un problema che ha già visto; Ctrl+K ha *Problemi: Forchetta* e
gli altri temi, che avviano subito una serie. La scelta viene conservata per la volta successiva. *Come* dà una serie,
una corsa (si veda [Corse](#corse)) o i cicli Woodpecker (si veda [Woodpecker](#woodpecker)); *Da dove* *Una collezione*
prende i suoi esercizi (si veda [Collezioni di esercizi](#collezioni-di-esercizi)).

**Una fascia di rating.** Offline, *Fascia…* le fa scegliere direttamente il rating dei problemi, qualunque sia il suo: da
1400 a 1600, per esempio. Il suo cursore va da 400 (e meno) a 3000 (e più) a passi di 50 punti; dietro, i problemi del
tema scelto per rating, il suo rating tratteggiato. Trascini un estremo, oppure gli dia il focus (Tab, o un clic) e
lo sposti con ←/→ (50 punti) o Pag↑/Pag↓ (200); Invio o un doppio clic permette di digitarlo esattamente. La riga sotto
dice quanti problemi della fascia non ha mai visto. Una serie li prende a caso da tutta la fascia e mai fuori: quando
ne contiene meno di 20, la serie è più corta, e la riga lo dice prima che cominci. Questi problemi contano per il suo
rating come gli altri. In Ctrl+K, una fascia digitata dopo il tema avvia subito una serie: «problemi forchetta
1400-1600», «problemi 1800-2000». Online, Lichess conosce solo i suoi cinque livelli: una fascia scelta offline lì
chiede *Il suo rating*, e resta per i problemi offline.

**Una serie** occupa la pagina Scacchiera, la cui colonna diventa quella del problema, come fa l'allenamento dei
repertori; la partita sulla scacchiera aspetta tra le partite recenti e torna dopo. La scacchiera mostra la posizione
dal suo lato, con la mossa dell'avversario appena giocata in verde chiaro. Giochi la sua mossa sulla scacchiera, o
la digiti (le sue lettere, poi Invio); RookStudio gioca le risposte dell'avversario, il resto della soluzione. Durante
la domanda il motore, l'albero e le sue note sono nascosti, e così i temi del problema.

- **Alt+H**: il suggerimento successivo (si veda [Suggerimenti, un passo alla
  volta](#suggerimenti-un-passo-alla-volta)); dopo il momento o l'idea, il problema risolto conta come difficile e
  lascia il suo rating com'è; dopo il pezzo (la sua casa cerchiata in blu) o la mossa, conta come sbagliato.
- **Spazio**: «Non lo so»; viene mostrata la soluzione e il problema conta come sbagliato.
- **Esc**: ferma; ciò a cui ha risposto viene conservato.

Giusto: la soluzione in mosse, la variazione del suo rating e i temi del problema; *Avanti* arriva con Invio, o da solo
dopo un secondo (l'impostazione dell'allenamento dei repertori); *Analizza qui* (Alt+A) avvia il motore sulla
posizione; *La partita su lichess.org* apre la partita da cui viene il problema. Qualsiasi mossa che dà matto è giusta,
come su Lichess. Sbagliato: la sua mossa in arancione e la prima mossa della soluzione come freccia verde; *Riprova*
(Invio) la fa rigiocare, senza contare di nuovo; *La soluzione mossa per mossa* (→) la gioca una mossa alla volta;
*Avanti* prosegue.

Alla fine: i problemi risolti al primo tentativo, quanti ne ha sbagliati, la variazione del suo rating, e l'elenco di
quelli sbagliati (un clic mostra la posizione con la soluzione); *Ripassa ora i 3* (tanti quanti gli sbagliati) li
ripropone senza contare, *Torna alla pagina Allenamento* esce.

**Il suo rating** è proprio di RookStudio, calcolato con Glicko-2 come Lichess calcola i rating dei suoi problemi: un
problema risolto al primo tentativo, senza suggerimenti, è vinto contro il rating del problema; risolto dopo il momento
o l'idea di un suggerimento, lascia il rating com'è. Parte dal suo rating dei problemi di Lichess quando il suo account
è collegato, altrimenti da 1500, e si muove in fretta finché è nuovo; i risultati dei problemi offline non possono
tornare a Lichess. *I suoi problemi*, l'ultima scheda della parte Problemi, dice come se la cava in un periodo (si veda
[I suoi problemi](#i-suoi-problemi)).

Un problema che sbaglia diventa una scheda del ripasso del giorno: torna domani, poi a intervalli sempre più lunghi ogni
volta che lo risolve; sbagliato di nuovo, più avanti nella stessa serie, poi il giorno dopo. Tutto viene conservato
nella cartella `puzzles` del profilo (`rating.json`, `results.jsonl` una riga per problema, `review.json`), il database
in `lichess-puzzles`.

### Problemi di Lichess online
<!-- en: lichess-puzzles-online 299a9a40 -->

*Online* dà problemi dal suo account Lichess: problemi che non ha mai visto, al suo rating Lichess, i cui risultati
tornano a Lichess. Richiede il suo account collegato (si veda [Collegare il suo account](#collegare-il-suo-account)); la
prima volta, Lichess chiede due permessi in più, *puzzle:read* e *puzzle:write*: *Autorizza su Lichess…* apre la sua
pagina, nel frattempo il suo account resta collegato, e il token che sostituisce viene revocato.

*Chiedi un lotto · 50 problemi* chiede a Lichess cinquanta problemi del tema e della difficoltà scelti. Il lotto viene
conservato sul suo disco: si risolve anche offline, in quante serie vuole (*Riprendi · ne restano N*). *Classificata* o
*Non classificata, per provare* viene inviato con ogni risposta; un problema risolto dopo il momento o l'idea di un
suggerimento va come non classificato. Alla fine del lotto, le sue risposte vanno a Lichess con una sola richiesta; il
suo rating Lichess si muove allora, e la pagina dice quando sono state accettate le ultime risposte. Lichess chiede ai
programmi di non scaricare la sua raccolta tramite queste richieste: per questo c'è il database.

**Più temi.** Ogni tema conserva il proprio lotto, dieci al massimo: scelga un altro tema e chieda il suo lotto, gli
altri La aspettano. *I Suoi lotti* li elenca, ciascuno con ciò che è fatto, *Riprendi* e *Invia N risposte*, che non
aspetta la fine del lotto: il rating si muove allora, e il lotto continua. A un lotto finito non ne segue un altro da
solo: *Chiedi un altro lotto* lo richiede. La croce (o Canc) abbandona un lotto, dopo conferma; le sue risposte vengono
prima inviate. In Ctrl+K, «Problemi di Lichess: forchetta» riprende il lotto di quel tema, e «Invia le mie risposte a
Lichess» invia quelle di tutti i lotti.

Quando Lichess non può accettare le risposte, restano sul disco, con l'indicazione di cosa fare: troppe richieste
(429), reinviate da sole un minuto dopo, anche se nel frattempo RookStudio è stato chiuso; la rete assente, reinviate
un minuto dopo; il token rifiutato, inviate una volta collegato di nuovo l'account. *Riprova ora* non aspetta. Cosa
esce dalla macchina: il lotto richiesto (il suo tema o la sua apertura, la sua difficoltà), poi l'id di ogni problema
con giusto o sbagliato, classificato o no.

### I suoi problemi
<!-- en: your-puzzles ccf626dc -->

L'ultima scheda della parte Problemi dice come se la cava con i problemi, dalle sue risposte conservate nel profilo,
calcolato sul suo computer: nulla ne esce.

- **Il periodo**: *Oggi* (dalle 4 del mattino, quando comincia la giornata di allenamento), *7 giorni*, *30 giorni*, *90
  giorni* o *Tutto*; prima 30 giorni, e la sua scelta resta.
- **I numeri**: i problemi giocati; la parte giusta al primo tentativo; la performance, il rating al quale quelle
  risposte erano attese contro i rating dei problemi, come la performance di un torneo, detta rispetto al suo rating
  (nessuna sotto i 5 problemi; tutto giusto o tutto sbagliato, 400 sopra il più difficile o sotto il più facile); il suo
  rating, la sua variazione e la sua curva nel periodo; i problemi del ripasso del giorno, che un clic apre.
- **Da allenare, punti di forza**: i temi con 5 problemi o più nel periodo, classificati per performance. Sotto il suo
  rating, il più basso prima, sono da allenare; sopra, il più alto prima, sono i suoi punti di forza; cinque per parte.
  Ogni barra va dal suo rating, la linea di mezzo, alla performance del tema, 300 punti alle estremità. I temi che
  dicono la lunghezza di un problema, la sua valutazione o la sua origine (*Problema breve*, *Schiacciante*, *Partite di
  maestri*…) non sono classificati. Un clic su un tema lo sceglie nel blocco sopra per la sua prossima serie, con la sua
  difficoltà e il suo modo; Invio la avvia. *Per apertura* classifica allo stesso modo le famiglie di aperture; un
  problema preso dopo la 20ª mossa non ne ha.
- **Tutti i temi**: ogni tema del periodo in una tabella, ordinata con un clic su una colonna; in grigio, quelli con
  meno di 5 problemi.
- **I problemi del periodo**: i più recenti prima, *Solo sbagliati* se vuole, 50 alla volta. Un clic su uno mostra la sua
  posizione, la sua mossa in arancione quando l'ha sbagliato, la soluzione in verde. *Rigiocalo, senza contare* (Invio
  sulla riga mostrata) lo ripropone sulla Scacchiera, senza toccare il suo rating né questi numeri; *Analizza qui* lo
  apre sulla Scacchiera con il motore; *La partita su lichess.org* apre la partita da cui viene.

Cosa conta: i problemi di una serie offline e dei lotti Lichess risolti qui, giusti al primo tentativo senza
suggerimenti, come li conta il suo rating. Il ripasso del giorno ripropone problemi già visti, e le corse, i cicli
Woodpecker e le collezioni hanno numeri propri: nessuno di loro è in questa scheda.

Ogni risposta ora conserva il suo problema (la posizione, le mosse, l'apertura). Quelle conservate prima, che non lo
hanno, ritrovano il loro una volta nel database, in background, quando la scheda ne ha bisogno (per apertura, o nella
lista dei problemi del periodo): una riga lo dice man mano, *Annulla* la ferma. Senza il database sul disco restano
senza apertura né posizione. Quanto trovato è conservato nel file `puzzles/past.json` del profilo.

*La sua dashboard su lichess.org*, quando il suo account è collegato, apre la pagina di Lichess nel suo browser, per i
problemi risolti là; RookStudio non invia nulla. In Ctrl+K, *Problemi: i suoi numeri* mostra la scheda, e *Problemi: il
suo tema più debole* avvia una serie del tema più lontano sotto il suo rating.

### Corse
<!-- en: races 5ed5a248 -->

*Come* nella parte Problemi dà tre corse oltre a *Una serie*, sul database offline o su una collezione. Il suo rating
resta com'è: la velocità non è forza.

- **Contro il tempo**: 3 o 5 minuti; cinque giusti di fila aggiungono 5 secondi, un errore ne toglie 10 e arriva il
  problema successivo. Altrove, Puzzle Storm o un Puzzle Rush a tempo.
- **Senza errori**: senza orologio, fino al primo errore; si può saltare un problema (Spazio). Altrove, Puzzle Streak.
- **Tre errori**: il terzo errore la chiude, senza orologio o con 3 o 5 minuti. Altrove, la modalità Survival di Puzzle
  Rush.

I problemi diventano più difficili uno dopo l'altro: il primo 400 punti sotto il suo rating, poi 30 in più ciascuno, mai
due volte lo stesso in una corsa, quelli dell'ultimo mese per ultimi. Una corsa si svolge nella pagina Scacchiera: il
problema successivo arriva subito, senza suggerimenti né *Non lo so*, e il motore, l'albero e le sue note tacciono fino
alla fine; Esc due volte la ferma (dopo il primo l'orologio continua). Alla fine: il suo punteggio rispetto al record
della modalità, della cadenza e del tema (con quelli di oggi e di questa settimana accanto), i problemi sbagliati, il
più difficile risolto, il tempo per problema, e tutti i problemi in ordine (un clic mostra la posizione e la soluzione);
*Un'altra* (Invio), *Ripassa ora i 4*, *Torna alla pagina Allenamento*. Un problema sbagliato va al ripasso del giorno;
quello interrotto dalla fine del tempo no. Ctrl+K ha *Corsa: contro il tempo, 3 min* e le altre. Le corse sono
conservate nel file `puzzles/races.jsonl` del profilo.

### Calcolo
<!-- en: calculation ca423fcb -->

La parte **Calcolo** chiede linee intere dove i problemi chiedono la prima mossa: le mosse che prenderebbe in
considerazione, le sue candidate, poi ognuna calcolata fino alla fine, con le mosse di entrambi i lati digitate senza
muovere i pezzi, e come giudica la posizione lì; il motore di analisi verifica tutto alla fine.

**La scelta.** *Da*: *Problemi di Lichess di 3 mosse o più* (i problemi del database sul suo disco la cui soluzione ha 3
mosse o più per lei, dei temi di Lichess *long* e *veryLong*, vicini al suo rating dei problemi, mai uno già provato),
*una collezione* (si veda [Collezioni di esercizi](#collezioni-di-esercizi)) o *i suoi errori* (si veda [I suoi errori
come esercizi](#i-suoi-errori-come-esercizi)); senza il database, la parte dice che il suo download è nella parte
Problemi. *Come*: *solo le candidate*, *le candidate poi le linee* (proposto), o *una linea alla cieca*, una sola linea
dall'inizio senza le candidate. *Avvia* (Invio). *I suoi esercizi* conta quelli provati, quelli risolti e i punti, ed
elenca gli ultimi sei. Ctrl+K ha *Calcolo*, *Un esercizio di calcolo* e *Una linea alla cieca*.

**Un esercizio** occupa la pagina Scacchiera, con i suoi passi nominati in cima alla colonna. La scacchiera mostra la
posizione, con l'ultima mossa dell'avversario indicata sopra; non accetta mosse, e il motore, l'albero e le sue note
sono nascosti fino al verdetto.

1. *Quali mosse prenderebbe in considerazione?* Digiti ogni candidata (la sua prima lettera apre il campo della mossa,
   nelle lettere della sua notazione o in quelle inglesi), Invio dopo ciascuna, cinque al massimo; un clic su una
   candidata la toglie, Backspace toglie l'ultima. *Ecco le mie candidate* (Ctrl+Invio).
2. *Calcoli ogni candidata fino alla fine*: un campo per ciascuna, la linea intera, le mosse di entrambi i lati una dopo
   l'altra, i loro numeri facoltativi, la candidata ridigitata in testa o no. Tab e Maiusc+Tab passano da una linea alla
   successiva (anche Invio); ↑ e ↓ in un campo scelgono il verdetto alla sua fine, *matto*, *vince il Bianco*, *pari* o
   *perde il Bianco* (quelli del Nero quando gioca con il Nero), e una linea che finisce con `#` dice *matto* da sola.
   Una mossa che non si può giocare viene indicata al suo posto (*34.Ne2 non si può giocare qui*, o quale pezzo, quando
   due possono) e trattiene la verifica; Esc lascia un campo, conservandone il testo, e fuori da un campo ferma
   l'esercizio. La scacchiera non si muove: Maiusc tenuto premuto da solo mostra la posizione alla fine della linea
   attiva finché resta premuto, un tocco la mostra per due secondi, e così fa *Mostra la fine della linea · Maiusc*; il
   Maiusc di una lettera maiuscola non fa nulla. *Verifica* (Ctrl+Invio); *Torna alle candidate*.
3. *Il verdetto*. Mentre il motore verifica, una barra dice a che punto è (*7 posizioni su 10 · circa 3 s rimasti*); Esc
   torna alle linee. Poi: le candidate, quante delle buone mosse ha trovato e se la migliore è tra queste, le altre con
   ciò che perdono; ogni linea con il suo titolo a colori (*giusta fino alla fine*, *la sua linea si ferma a …*,
   *giusta, ma non il suo verdetto*) e i suoi punti; dove si è fermata, la mossa migliore del motore e la sua linea (*Il
   Bianco non prende: …*); la sua fine e il verdetto del motore rispetto al suo (*Lei pensava: vince il Nero.*). *Sulla
   scacchiera* mostra la posizione in cui una linea è stata pesata, *La linea del motore* gioca quella del motore; ← e →
   la percorrono, Inizio torna all'esercizio. *Un altro esercizio* (Invio), *Torna alla pagina Allenamento* (Esc).

Con *solo le candidate*, le linee sono escluse; con *una linea alla cieca*, l'unica linea viene digitata dall'inizio, e
la sua prima mossa viene pesata come una candidata.

**Il giudice** è il motore di analisi, su un thread, in un processo proprio: due secondi e cinque linee sulla posizione
dell'esercizio mentre lei digita le candidate, poi circa un secondo per posizione. Quando non viene digitato nulla per
un momento, cerca in anticipo le posizioni di cui le sue linee avranno bisogno, e non dice nulla prima del verdetto. Una
buona mossa è entro 0,3 pedoni dalla migliore; quando la migliore dà matto, una mossa che dà anch'essa matto. Una linea
viene seguita mossa per mossa, con le sue mosse buone e quelle dell'avversario la difesa migliore (entro 0,3 pedoni
dalla migliore del motore; quando la migliore mantiene una vittoria di 2 pedoni o più, qualsiasi risposta che mantiene
una vittoria; quando subisce matto, una difesa che dura altrettanto), fino alla sua prima mossa che non lo è. Il suo
verdetto viene pesato alla fine della linea, o dove si è fermata: *matto* richiede un matto; *vince*, un matto o +1,00 e
oltre; *pari*, entro 2 pedoni e nessun matto; *perde*, un matto contro di lei o −1,00 e meno. Le valutazioni sono quelle
del lato che gioca.

**I punti**: 1 per una buona mossa trovata tra le candidate, 1 in più per la migliore (la prima mossa di una linea alla
cieca: 2 al massimo); per ogni linea, 1 per mossa giusta, 3 al massimo, tutti e 3 per una linea giusta fino a un matto o
a uno stallo, e solo quando il suo verdetto è giusto. Un suggerimento (Alt+H, durante le candidate o una linea alla
cieca) dà solo il momento e l'idea, mai il pezzo né la mossa, e toglie un punto dal totale. Un esercizio con meno della
metà dei suoi punti è sbagliato: torna nel ripasso del giorno dal giorno dopo, di nuovo come calcolo (si veda [Il
ripasso del giorno](#il-ripasso-del-giorno)), valutato *di nuovo* se sbagliato di nuovo, *difficile* con un suggerimento
o sotto i tre quarti dei suoi punti, altrimenti *buona*. Ogni esercizio con risposta è una riga del file
`calculation/results.jsonl` del profilo, le schede di quelli sbagliati sono in `calculation/cards.json`; niente esce
dalla macchina.

### Collezioni di esercizi
<!-- en: collections-of-exercises 810ebe55 -->

La parte **Collezioni** conserva i suoi esercizi. *Importa esercizi…* (Ctrl+O, un file trascinato sulla pagina
Allenamento, o Ctrl+K *Importa esercizi…*) legge un file in background, con *Annulla*:

- EPD: la posizione, e bm (la mossa da trovare, o più d'una) o am (la mossa da evitare); id e c0 danno il nome e il
  commento;
- PGN: ogni partita un esercizio, il suo FEN la sua posizione, le sue mosse la soluzione (RookStudio gioca quelle
  dell'avversario), una variante un'altra mossa ammessa;
- una lista di FEN (.txt, uno per riga): nessuna soluzione, giudica il motore.

Prima di conservare qualcosa, dice cosa ha letto e le righe che ha escluso, con il loro numero e il motivo (un bm
illegale, un re mancante): le corregga nel file e lo importi di nuovo, ed entrano solo le posizioni nuove. *Gli
sbagliati vanno al ripasso* manda gli esercizi sbagliati al ripasso del giorno; all'inizio non è selezionato, per una
suite di test (selezionato all'inizio per gli esercizi estratti da un database, si veda [Esercizi da un
database](#esercizi-da-un-database)). L'elenco dà per ogni collezione i suoi esercizi, i risultati e le schede; il suo
menu ⋯ la apre, la risolve, la rinomina (F2), la esporta in EPD o PGN, ne azzera i risultati o la elimina (Canc): una
barra dice cosa se ne va, e Ctrl+Z la rimette.

**La pagina di una collezione** (Invio su di essa, un doppio clic, o *Apri* nel suo menu ⋯) elenca i suoi esercizi in
una tabella di sei colonne: *Partita* (il suo numero nel suo database; un clic apre la partita nella pagina Scacchiera
alla mossa dell'esercizio), *La mossa* da trovare, *Cosa fa* (*vince nettamente* o *salva la partita*), *La migliore ·
la seconda* (le due valutazioni, e la seconda mossa), *Nella partita* (*trovato*, o *mancato:* e la mossa che il
giocatore ha scelto) e *Temi*, come chip. Sopra: il conteggio (*931 esercizi, la ricerca continua* mentre la sua ricerca
è in corso), *Risolvi · Invio*, *Solo i mancati* (quelli che il giocatore ha mancato nella partita: la tabella e
*Risolvi* prendono solo quelli) e *Esporta…*: EPD scrive ogni mossa da trovare come bm e le chiavi dei temi in c0 (in c1
dopo un commento); PGN scrive ogni partita fino alla posizione dal suo database, la mossa giocata lì e la soluzione come
sua variante (solo la posizione quando il database non c'è più). Esc, o *‹ Collezioni*, torna alla lista.

Una collezione si risolve dalla parte Problemi: *Da dove* *Una collezione*, poi *Come*: una serie di 20 nel suo ordine
da dove si era fermata, o una corsa, con i suoi esercizi mescolati. Una soluzione scritta decide; senza, e per am,
giudica il motore di analisi: 2 secondi sulla posizione, 2 dopo la sua mossa, giusta entro 0,3 pedoni dalla migliore
(0,5 per am), come per i suoi errori. Una corsa con l'orologio esclude gli esercizi che giudica il motore. Un
suggerimento costa come nei problemi (si veda [Suggerimenti, un passo alla volta](#suggerimenti-un-passo-alla-volta)):
dopo il momento o l'idea, un esercizio risolto non è più giusto al primo tentativo nei risultati della collezione; dopo
il pezzo o la mossa, è sbagliato. Le collezioni non toccano il suo rating. Sono conservate nella cartella
`puzzles/collections` del profilo.

### Esercizi da un database
<!-- en: exercises-from-a-database a8514eca -->

Ogni suo database contiene esercizi: posizioni delle sue partite in cui una mossa vince, o salva la partita, trovate dal
motore in background e raccolte in una collezione (si veda [Collezioni di esercizi](#collezioni-di-esercizi)). *Estrai
esercizi…*, nella barra della lista delle partite accanto a *Rapporto*, nella pagina del database stesso, o in Ctrl+K
nella pagina Database, apre un pannello sotto la lista, che nel frattempo resta a sua disposizione. Prende le partite
scelte nella lista, altrimenti quelle del filtro, altrimenti tutte le partite del database (*Estrai esercizi · le 1.240
partite del filtro*). Un database letto senza copia non ne ha: prima importi le sue partite in un database. Esc chiude
il pannello.

- **Quali**: *Una mossa vince nettamente*: la mossa migliore +2 o più, la seconda +0,5 al massimo, subito dopo un errore
  dell'avversario che ha regalato 2 pedoni o più (la migliore del lato al tratto ora, rispetto alla sua valutazione
  della posizione prima della mossa dell'avversario). *Una mossa salva la partita*: la migliore −0,5 o più, la seconda
  −2 al massimo, nessun errore richiesto. Una mossa che vince senza un errore subito prima non è né l'una né l'altra,
  anche quando ogni altra mossa perde: porta avanti ciò che era stato vinto prima. Esclusi: una ricattura sulla casa che
  la mossa dell'avversario ha appena preso, e una fuga dallo scacco con tre mosse legali o meno.
- **Nelle partite**: dalla mossa 10, *entrambi i lati* o *il lato dei suoi nomi* (si veda [I suoi nomi](#i-suoi-nomi)).
- **Motore**: il motore di analisi con le opzioni della sua libreria, in processi di un thread ciascuno, una hash di 64
  MB, la modalità di analisi attiva, una nuova partita per ogni partita. Ogni posizione viene vagliata a 100.000 nodi
  con due linee; quelle che il vaglio tiene vengono confermate a 1.000.000 di nodi, di nuovo con due linee. I suoi
  thread vengono scelti dalla quota del computer: i tornei, la pagina Scacchiera, un bot Lichess, i progetti di analisi
  e le ricerche di novità tengono prima i loro core, la ricerca prende ciò che lasciano, e un processo aspetta finché
  non ce n'è.
- **Cosa richiede**: una stima dalla misura di RookStudio stesso, 2,8 s a partita su un thread e circa 90 esercizi per
  100 partite (54 vittorie e 36 salvezze sulle prime 100 partite del database di Lichess di gennaio 2013); il tempo è
  per i thread scelti. Con il solo lato dei suoi nomi, contano solo le sue partite, e la metà degli esercizi.
- **Il risultato**: una collezione che prende il nome dal database e dalle partite (*Esercizi · Lichess, gennaio 2013 ·
  Elo 1800*: le parole del filtro, o quante partite sono state scelte), riempita man mano che la ricerca procede. I suoi
  esercizi si risolvono come quelli delle altre collezioni, con la mossa del motore come quella da trovare; i loro
  sbagliati vanno al ripasso del giorno (*Gli sbagliati vanno al ripasso*, selezionato all'inizio).

*Avvia, in background* (Invio) la inizia. La sua scheda prende allora il posto del pannello: *La ricerca di esercizi è
in corso* (o *è in pausa*, *aspetta mentre la Scacchiera analizza*, *aspetta: si gioca una partita in diretta*, *aspetta
un core libero*), una barra, le partite fatte, gli esercizi trovati e il tempo rimasto (*1.240 partite su 17.018 · 931
esercizi · circa 1 h 55 min rimasti*, dal suo ritmo una volta fatte alcune partite), *Pausa* (poi *Riprendi*), *Annulla
(ciò che è stato trovato resta)*, *Risolvi quelli già trovati* e *La collezione*. *In corso* della Home ha la sua riga,
e un clic riporta alla scheda, con *Annulla*; Ctrl+K ha *La ricerca di esercizi: pausa* (o *riprendi*), *La ricerca di
esercizi: annulla* e *La ricerca di esercizi: risolvi quelli già trovati*.

La ricerca aspetta mentre la pagina Scacchiera analizza (l'analisi, o quella di una partita), e mentre una delle sue
partite su Lichess blocca gli aiuti (si veda [Fair play](#fair-play)); in pausa, lascia andare i suoi motori. Una sola
ricerca alla volta: il pannello di un altro database dice quale è in corso, con *La sua collezione* e *Annullala (ciò
che è stato trovato resta)*. Chiudere RookStudio la ferma, e al prossimo avvio riprende da dove era, con una partita in
corso ripercorsa di nuovo, niente trovato due volte; il suo stato viene conservato nel file `exercise-hunt.json` del
profilo. Un motore che fallisce la mette in pausa, con il motivo; eliminare la sua collezione la ferma. Alla fine, un
avviso dice quanti esercizi sono stati trovati e dove, e il log conserva i conteggi dopo ogni filtro: le partite e le
posizioni esaminate, quelle in cui una mossa decide, quelle rimaste senza le ricatture e le fughe forzate, quelle tenute
per la conferma, gli esercizi (vittorie e salvezze) e quelli mancati nella partita, e il tempo del motore.

Ogni esercizio conserva la sua partita (il suo database, il suo numero, la mossa, i giocatori, evento, data e
risultato), cosa fa la sua mossa, la valutazione della mossa migliore e quella della seconda con quella mossa, la mossa
giocata nella partita, la linea del motore, e al massimo quattro temi, dai fatti del commento della mossa migliore e
della sua linea: i temi dei problemi di Lichess dove uno si adatta (*Forchetta*, *Inchiodatura*, *Pezzo in presa*,
*Matto in 2*…) e alcuni propri di RookStudio (*Scacco*, *Donna guadagnata*, *Minaccia di matto*…), prima uno scacco.
Niente esce dalla macchina.

### Woodpecker
<!-- en: woodpecker b20c5e45 -->

*Come* *Woodpecker* risolve un set fisso in cicli, ciascuno con l'obiettivo di metà del tempo del precedente (il metodo
di Axel Smith e Hans Tikkanen, *The Woodpecker Method*). *Un nuovo set…* lo estrae una volta per tutte: problemi del
database per temi, rating (proposti: dal suo rating meno 200 a più 100) e dimensione (da 50 a 500, proposti 100), prima
quelli mai visti; o una collezione, intera o i suoi primi esercizi. Un solo set alla volta è in corso.

Il primo ciclo non ha obiettivo: misura. Ogni ciclo mescola l'ordine; il suo orologio conta il tempo passato sui
problemi, non le pause: Esc lo mette in pausa, e la riga della Home o la parte Problemi lo riprende da dove si era
fermato. Un problema sbagliato mostra la sua soluzione e torna al ciclo successivo; non va al ripasso del giorno. Alt+H
dà i suggerimenti (si veda [Suggerimenti, un passo alla volta](#suggerimenti-un-passo-alla-volta)): il loro momento e la
loro idea lasciano un problema giusto nel ciclo, il loro pezzo e la loro mossa lo rendono sbagliato. Alla fine di un
ciclo: i tempi e i giusti dei cicli, e il prossimo obiettivo (metà dell'ultimo, mai sotto i 10 secondi per problema)
dopo due giorni di riposo, proposti e mai imposti; la Home dice quando il ciclo successivo è pronto. Un ciclo che tiene
il suo obiettivo con il 95 % di giusti chiude il set. I set aspettano nella parte Collezioni con i loro cicli:
*Riprendi*, *Riavvia* (un nuovo ciclo 1), *Elimina…* (Ctrl+Z lo rimette). Il suo rating resta com'è. I set sono
conservati nella cartella `puzzles/woodpecker` del profilo.

### I suoi errori come esercizi
<!-- en: your-mistakes-as-exercises 9d3a8305 -->

Gli errori delle sue partite tornano come esercizi: la posizione prima della sua mossa, per trovare di meglio. Le sue
partite sono quelle in cui gioca con uno dei suoi nomi (si veda [I suoi nomi](#i-suoi-nomi)), nei suoi database. Ognuna
di esse che ha un resoconto (si veda [Il resoconto di una partita](#il-resoconto-di-una-partita)) dà le mosse che il
resoconto ha segnato **?** e **??** dalla sua parte, dove una mossa migliore è chiara: il resoconto ha cercato la
posizione abbastanza a fondo da indicarne la mossa migliore (almeno il suo terzo passaggio), e la partita non era
comunque decisa (la mossa migliore del resoconto la tiene in partita; la sua mossa non ha mantenuto una vittoria). Le
imprecisioni (?!) sono escluse: di rado hanno una sola buona risposta.

La parte **I miei errori** conta gli esercizi e le partite da cui vengono, quelli da ripassare oggi, quelli nuovi e
quelli che sa, da ripassare più avanti. I loro tipi vengono da *Su cosa lavorare* di ogni resoconto: forchette, pezzi
lasciati in presa, finali di torre…; un chip per ciascuno limita l'elenco e la sessione a quel tipo, *Ogni tipo* li
prende tutti. L'elenco dà per ogni esercizio la partita, dove e quando è stata giocata, la sua mossa e quella del
resoconto, e quando torna. *Inizia · N esercizi* (Invio) chiede quelli da ripassare, poi i nuovi di oggi (tanti al
giorno quante le nuove posizioni dei repertori).

Le sue ultime partite senza resoconto sono indicate sotto l'elenco: *Esaminale · in background* le esamina una dopo
l'altra, come la pagina Scacchiera fa il resoconto di una partita (il suo motore, le sue impostazioni, i processi
lasciati liberi accanto a un torneo), e ogni resoconto viene conservato con la sua partita; i loro esercizi arrivano
partita per partita. Nel frattempo compaiono l'avanzamento, il tempo rimasto e *Annulla*; i resoconti aspettano mentre
la pagina Scacchiera analizza.

**Un esercizio** occupa la pagina Scacchiera, la cui colonna diventa quella dell'esercizio, come fa l'allenamento dei
repertori: la partita fino alla posizione, dal suo lato, l'ultima mossa dell'avversario in verde chiaro; sotto la
scacchiera, quando è stata giocata e cosa ha giocato allora. Giochi la sua mossa sulla scacchiera, o la digiti. La mossa
migliore del resoconto è subito giusta; qualsiasi altra mossa viene cercata dal motore del resoconto con le impostazioni
del resoconto (un thread, il suo numero di nodi, partendo da una tabella vuota), ed è giusta quando perde al massimo
0,3 pedoni rispetto alla migliore del resoconto, o mantiene una vittoria che il resoconto non segnerebbe. Il motore,
l'albero e le sue note sono nascosti durante la domanda.

- **Alt+H**: il suggerimento successivo (si veda [Suggerimenti, un passo alla
  volta](#suggerimenti-un-passo-alla-volta)): il momento (quanto è costata la sua mossa nella partita), l'idea, il pezzo
  cerchiato in blu, la mossa.
- **Spazio**: «Non lo so»; viene mostrata la mossa del resoconto.
- **Esc**: ferma; ciò a cui ha risposto viene conservato.

Ogni risposta viene valutata da sola, come una posizione di repertorio: giusta al primo tentativo, *buona*; giusta dopo
il momento, l'idea o il pezzo di un suggerimento, o dopo più di 20 secondi, *difficile*; giusta dopo che la mossa è
stata mostrata, o sbagliata, *di nuovo*. Giusta: la linea del resoconto e quella della sua partita, cosa ha detto il
resoconto della sua mossa, e quando l'esercizio torna; *Apri la partita a questa mossa* la apre nella pagina Scacchiera.
Sbagliata: la sua mossa in arancione, la mossa del resoconto come freccia verde, e cosa ha trovato il motore dopo la
sua; *Riprova* (Invio) la fa rigiocare senza contare di nuovo; un esercizio sbagliato torna qualche esercizio dopo, poi
il giorno dopo.

Gli esercizi da ripassare contano nel ripasso del giorno (si veda [Il ripasso del giorno](#il-ripasso-del-giorno)), *Solo i
miei errori* li ripassa da soli; Ctrl+K ha *Ripassa i miei errori* ed *Esercizi dai miei errori*. Una posizione che il
suo repertorio allena non viene presa qui: si allena nella pagina Aperture. Una partita tolta dal suo database porta
via con sé i suoi esercizi. Gli esercizi e le loro schede sono conservati nella cartella `mistakes` del profilo
(`exercises.json`, e `answers.jsonl`, una riga per risposta); le sue partite non cambiano, e niente esce dalla macchina.
Ciò che dicono le sue partite ordina anche i temi dei problemi: i tipi dei suoi errori dell'ultimo mese vengono per
primi tra essi, indicati sotto i chip.

### I suoi nomi
<!-- en: your-names 439f57d6 -->

*Impostazioni › I suoi nomi* (o la parte *I miei errori*, prima di qualsiasi nome) elenca i nomi con cui gioca, come li
scrivono i suoi database: una partita in cui gioca uno di essi è sua. Un nome corrisponde per parole intere, senza
badare a maiuscole e accenti: *Tester* è *Tester, Sam* e *TESTER, S.*, *Sam Tester* è *Tester, Sam*, ma *Test* non è
nessuno. Clicchi un nome per toglierlo: gli esercizi delle sue partite se ne vanno, ma le loro schede vengono
conservate, e tornano con essi se aggiunge di nuovo il nome.

Contano anche i nomi dei suoi account, per intero: *erik* è il giocatore *Erik*, non *Erikson, Erik*. Quello del suo
account Lichess collegato conta da solo. Il suo nome su chess.com si scrive nel secondo campo, o si dice con *Sono io*
nella scheda di [un giocatore di chess.com](#un-giocatore-di-chesscom); può averne più d'uno. Accanto, *Importa le sue
partite…* apre quella scheda, e *Le sue partite ›* il loro database una volta che ci sono. Scrivere il nome non chiede
nulla a chess.com.

### Indovinare le mosse
<!-- en: guessing-the-moves 2f61c9e2 -->

**Indovina le mosse** rigioca una partita dei suoi database da un lato: a ognuna delle sue mosse, indovina quella
giocata. Il motore dà un punteggio a ogni tentativo rispetto alla mossa della partita: *come la partita* 3 punti;
*altrettanto buona* per il motore (al massimo 0,2 pedoni peggio, o meglio) 2; *giocabile* (al massimo 0,5 pedoni peggio)
1; altrimenti nessuno. È il motore di analisi, su un thread, un secondo per ricerca: la posizione della domanda (le sue
due mosse migliori) e la mossa della partita mentre pensa, poi il suo tentativo.

*Una partita a caso* ne estrae una dal database scelto, attraverso un filtro: il filtro rapido della lista delle partite
(giocatori, evento, un codice ECO, un anno) e l'Elo dei giocatori. Scelga il suo lato, poi *Inizia · una partita a caso*
(Invio). Le mosse che molte partite dei suoi database hanno giocato (il loro albero delle aperture) sono teoria: con *Le
mosse di teoria passano da sole* (conservato per la volta successiva), si inizia a indovinare dove la partita le lascia;
senza spunta, vengono chieste lo stesso, ma non contate (*teoria (nei suoi database): non contata*). *La partita della
pagina Scacchiera* fa indovinare la partita mostrata dalla sua posizione, per il lato al tratto: Ctrl+K *Indovina le
mosse* nella pagina Scacchiera.

La partita occupa la pagina Scacchiera, la cui colonna diventa quella di Indovina le mosse; la partita non viene
modificata, e le sue mosse successive non vengono mostrate. Dopo ogni tentativo: la sua mossa come freccia blu, quella
della partita come freccia verde, i punti ed entrambe le valutazioni; la partita prosegue da sola dopo un momento
(subito con Invio), con la risposta dell'avversario giocata, e tocca di nuovo a lei. Sotto: ogni tentativo con i suoi
punti; in alto, il punteggio finora e la sua percentuale.

**Un tentativo che vale 0 o 1** e che non è la mossa della partita mostra perché: il tentativo giocato, le sue case in
arancione, la risposta del motore in rosso, e *Perché:* quella risposta e la linea dopo di essa, quattro mosse al
massimo, con la valutazione, e cosa perde il tentativo quando è un matto o materiale (*Perché: 20…Qxf6 21.Kh1 Kf8
22.Rxd7 (−5.99)*). *Un secondo tentativo* (Invio) gioca un'altra mossa al suo posto, che vale i suoi punti meno uno, 2
al massimo; la stessa mossa di nuovo viene rifiutata. *Mostra la mossa* (Spazio) mostra la mossa della partita, e il
primo tentativo conserva i suoi punti. Una mossa che alla fine non vale nulla, mostrata o dopo un secondo tentativo
fallito, torna nel ripasso del giorno come una mossa sbagliata nella visita guidata (si veda [Il ripasso del
giorno](#il-ripasso-del-giorno)): la posizione prima della mossa della partita, con da trovare la mossa della partita o
una altrettanto buona; una posizione che ha già la sua scheda la conserva.

**Un suggerimento** (Alt+H) sale la scala (si veda [Suggerimenti, un passo alla
volta](#suggerimenti-un-passo-alla-volta)), dalla ricerca della domanda: un punto in meno sulla mossa per ogni passo
mostrato. Quando la mossa della partita non è la migliore del motore, la scala porta alla mossa della partita, senza il
momento. **Una pausa** (P, o *Pausa · analizza · P*) apre la scheda Analisi e il motore sulla posizione della domanda,
con le mosse successive della partita ancora nascoste; le mosse giocate nel frattempo sono dell'analisi, non della
partita, e ← e → le percorrono. Di nuovo P, o Esc, torna alla domanda (*Torna a indovinare · P*); il tempo della pausa
non viene contato, e una sua partita in diretta su Lichess la chiude.

Alla fine: la percentuale dei punti e la sua parola, *Maestro* dal 90 %, *Esperto* dall'80, *Giocatore di circolo forte*
dal 70, *Giocatore di circolo* dal 55, altrimenti *Principiante* (nessuna stima Elo: i punti non sono calibrati su un
Elo); i suoi punti, quanti tentativi erano la mossa della partita, i pedoni persi in media per mossa, il tempo, pause
escluse; le mosse tattiche trovate tra quelle incontrate, gli errori perdenti, i secondi tentativi e quanti sono
riusciti (una mossa altrettanto buona di quella della partita, o quella della partita), i suggerimenti, e le mosse di
teoria non contate; poi le mosse che le sono costate di più, compreso un primo tentativo corretto da un secondo (un clic
mostra la loro posizione). Una mossa tattica è una mossa della partita che è la migliore del motore, con la seconda
migliore peggiore di 1,5 pedoni o più, e che non è né una ricattura sulla casa appena presa né una fuga dallo scacco con
tre mosse o meno: trovata quando il suo tentativo ha ottenuto 2 o 3 punti. Un errore perdente è un tentativo che perde 2
pedoni o più rispetto alla mossa della partita, o trasforma una vittoria in patta o una patta in sconfitta. Tutta la
partita è sulla scacchiera, ← e → la percorrono; Invio o Esc torna alla pagina Allenamento. Ogni partita indovinata
viene conservata nella cartella `guess` del profilo con questi conteggi; la pagina Allenamento mostra la percentuale e
la parola dell'ultima.

### Indovinare la prossima mossa di una partita in diretta
<!-- en: guessing-a-live-games-next-move 484b6e8a -->

Mentre la pagina Scacchiera segue una partita in diretta (*Segui sulla scacchiera*, dal mosaico di una trasmissione, da
Lichess TV o dalle partite di un giocatore seguito), *Indovina la prossima mossa · Maiusc+Alt+G* nella sua colonna,
Maiusc+Alt+G o Ctrl+K *Indovina la prossima mossa* attiva il gioco. Una mossa giocata sulla scacchiera all'ultima
posizione della partita è allora il suo tentativo per la mossa successiva: mostrata in blu, mai inserita nella partita,
e modificabile finché non arriva la mossa; una mossa in un'altra posizione viene rifiutata (*prima «Torna alla
diretta»*). Quando arriva la mossa, il motore di analisi dà un punteggio al tentativo in background con la scala di
Indovina le mosse (come giocata 3, altrettanto buona 2, giocabile 1), circa un secondo per posizione, su un thread
(*Giocata: 12.Ng3 · lei: 12.Bc2 · altrettanto buona per il motore (12.Bc2 +0.11, 12.Ng3 +0.12) · 2 punti*); un tentativo
che era la mossa giocata ha i suoi 3 punti senza il motore. Le mosse che arrivano più in fretta di quanto il motore le
pesi aspettano, quattro al massimo, le più vecchie escluse oltre quel numero, e la striscia lo dice.

La striscia conta i tentativi di questa partita, quelli come giocata e i loro punti, e i tentativi del turno, conservati
con la trasmissione nel file `guess/live.json` del profilo. Un clic su *attivo*, di nuovo Maiusc+Alt+G o Ctrl+K *Smetti
di indovinare la prossima mossa* lo disattiva; lo stesso fa la fine del seguire, o una sua partita che va in diretta su
Lichess. Richiede un motore di analisi; a Lichess non viene chiesto nient'altro. Maiusc+Alt+G è un tasto di
*Impostazioni* > *Tasti*.

### Finali contro le tablebase
<!-- en: endgames-against-the-tables 0d0bad40 -->

La parte **Finali** è un catalogo di finali da vincere o da tenere, giocati contro le tablebase: diciotto, in quattro
gruppi. *Matti elementari*: la donna, la torre, i due alfieri, alfiere e cavallo. *Pedoni*: l'opposizione, la regola del
quadrato, il pedone passato lontano, la manovra di Réti. *Torri*: Lucena, Philidor, Vancura, torre contro pedone, torre
e due pedoni contro torre. *Pezzi e donna*: donna contro torre, donna contro pedone, l'alfiere sbagliato, torre contro
alfiere, alfiere contro cavallo. Ognuno dice cosa chiede (*matto*, *vittoria* o *tenere la patta*) e a che punto è: *da
fare*, *fatto*, *fatto in 9 (le tablebase: 7)* per un matto, *da rifare* dopo un errore. Uno a cui le tablebase
disponibili non sanno rispondere è in grigio, con i suoi pezzi indicati (si veda [Tablebase per i
finali](#tablebase-per-i-finali)); passi il mouse su uno per l'idea che lo vince o lo tiene. Un clic lo gioca; poi ↑ e ↓
ne scelgono un altro e Invio lo gioca. *lezione ›*, alla fine di ogni riga, apre la sua lezione nella parte Corsi, con
le sue posizioni spiegate una per una (si veda [Corsi](#corsi)); la scheda della parte in Oggi le conta (*18 lezioni in
Corsi*). Ctrl+K ha *Finale: Lucena* e gli altri.

**Un finale** occupa la pagina Scacchiera, la cui colonna diventa quella del finale, come fanno i problemi; la partita
sulla scacchiera aspetta tra le partite recenti. Gioca dal suo lato; le tablebase rispondono a ogni mossa con quella
che resiste più a lungo (con le tablebase Syzygy, la più lunga fino alla prossima cattura o mossa di pedone, e tra
mosse altrettanto lunghe quella che le lascia meno buone risposte). Sopra la domanda: il verdetto attuale delle
tablebase (*Le tablebase: vince il Bianco*), e a che distanza, le mosse al matto quando Lichess le conosce, altrimenti
le mosse al massimo prima di una cattura o di una mossa di pedone.

La colonna propone anche l'avversario, conservato per i finali successivi. Quando lei vince il finale, *Il difensore*:
*le tablebase, la resistenza più lunga*; *come un umano, Maia-3 a 1500*, le mosse dei giocatori del rating della pagina
Gioca, scelte a caso con la frequenza con cui le giocano, errori compresi, perché la vittoria si giochi come contro una
persona (con Maia-3 nel suo profilo, si veda [Un avversario dal gioco umano](#un-avversario-dal-gioco-umano); altrimenti
difendono le tablebase, e la scheda lo dice); o *possibilità pratiche*, tra le mosse che mantengono il risultato delle
tablebase, quella che le lascia più risposte che buttano via la vittoria. Quando lei tiene il finale, *L'attaccante*:
*le tablebase, meno modi possibili di tenere*, o *possibilità pratiche*, la mossa che le lascia più risposte perdenti
(si veda [Possibilità pratiche](#possibilità-pratiche)). Le possibilità pratiche pesano ogni risposta nelle tablebase
sul suo disco; con le tablebase online di Lichess, giocano le tablebase.

- **Ctrl+Z**: ritira la sua ultima mossa e la risposta delle tablebase.
- **Alt+H**: il suggerimento successivo (si veda [Suggerimenti, un passo alla
  volta](#suggerimenti-un-passo-alla-volta)): il momento (il verdetto delle tablebase e quante mosse lo mantengono:
  *Vittoria: 3 mosse la mantengono.*), l'idea del finale, poi la mossa giusta come freccia verde. Il momento e l'idea
  sono gratuiti; dopo la mossa, il finale conta come fatto con aiuto.
- **Ricomincia**: torna all'inizio. **Esc**: ferma.

Ogni mossa viene giudicata subito. Una che trasforma una vittoria in patta, o una patta in sconfitta, è un errore: le
tablebase rispondono, poi la colonna lo dice (*1.Kd5? Ke7: ora è patta*) con le mosse che mantenevano il risultato
(*Mantenevano la vittoria: 1.Kd6!, 1.Kf6!*, con le loro case in verde e la sua mossa in arancione) e l'idea del finale.
*Ritira la mossa* (Invio, o Ctrl+Z) la fa rigiocare; *Vedi la vittoria* la ritira e scrive da lì la linea delle
tablebase; *Continua comunque* prosegue con il nuovo verdetto. Sotto, il verdetto all'inizio e ogni mossa che lo ha
cambiato.

Una vittoria conta al matto, o quando un suo pedone diventa donna o l'altro re resta solo, con la vittoria mantenuta;
nei matti elementari l'obiettivo è il matto stesso, con le sue mosse confrontate con il matto delle tablebase
dall'inizio. Una patta conta quando una regola rende patta la partita (stallo, materiale insufficiente, la triplice
ripetizione, le cinquanta mosse), o dopo 15 mosse tenute. Alla fine: *Di nuovo* (Invio), *Avanti:* il finale
successivo non ancora fatto, *Torna alla pagina Allenamento*.

La posizione prima di un errore diventa una scheda del ripasso del giorno (si veda [Il ripasso del
giorno](#il-ripasso-del-giorno)): torna domani, con il finale rigiocato da lì, poi a intervalli sempre più lunghi ogni
volta che lo vince o lo tiene senza errori (con aiuto conta come difficile; con un errore, come sbagliato). Ctrl+K
*Ripassa i finali sbagliati*.

**Dalle sue partite** prende le posizioni con 7 pezzi o meno tra i suoi errori (si veda [I suoi errori come
esercizi](#i-suoi-errori-come-esercizi)), in cui il resoconto della sua partita ha visto sfuggire la vittoria, o la
patta. *Inizia* le gioca una dopo l'altra contro le tablebase, ciascuna dalla posizione prima della sua mossa; una che
le tablebase dicono persa comunque viene esclusa. I risultati e le schede sono conservati nella cartella `endgames` del
profilo (`record.json`).

### Tablebase per i finali
<!-- en: tables-for-the-endgames 0e49bbca -->

Le tablebase sono quelle del suo disco, le cartelle Syzygy dei tornei (*Aggiudicazione* > tablebase, si veda [Le tablebase
nella pagina Scacchiera](#le-tablebase-nella-pagina-scacchiera)), con quelle proprie del profilo una volta scaricate;
per più pezzi di quanti ne contengano, quelle online di Lichess, fino a 7 pezzi, con il suo consenso alle tablebase
online (quello della pagina Scacchiera, si veda [Online per l'analisi](#online-per-lanalisi)). Mentre un torneo gioca nel
processo del programma, le tablebase del disco sono sue: nel frattempo rispondono quelle di Lichess, o il finale
aspetta.

Quando un finale richiede tablebase che non ha, la parte lo dice (*Nessuna tablebase per «Lucena»*) e propone tre
strade:

- **Scarica le tablebase da 3 a 5 pezzi** (290 file, 938 MB) dal mirror di Lichess, un file alla volta, prima i più
  piccoli: i finali con 3 e 4 pezzi sono pronti in pochi secondi, gli altri man mano che arrivano i loro file. Un
  download interrotto riprende da dove si era fermato (*Continua*); ogni file viene verificato (la sua dimensione e il
  marchio di Syzygy). Le tablebase vanno nella cartella `syzygy` del profilo e, una volta tutte lì, nelle cartelle dei
  tornei.
- **Una cartella di tablebase già sul disco…**: scelta anche per i tornei.
- **Quelle di Lichess, online**: fino a 7 pezzi, una richiesta per posizione giocata; sceglierle dà il consenso.

Senza tablebase, i finali che ne hanno bisogno sono in grigio, ciascuno con ciò che gli serve; gli altri esercizi
funzionano. Online, un'interruzione fa aspettare il finale: la sua mossa viene conservata, e giudicata quando torna la
rete (*Riprova ora* non aspetta); un 429 aspetta il minuto che chiede Lichess. Cosa esce dalla macchina: con le
tablebase del disco, niente; con quelle di Lichess, ogni posizione giocata, come FEN; per il download, la richiesta di
ogni file.

### Matti
<!-- en: mates 803d99bd -->

La scheda **Matti** (nella parte Finali, a cui porta la scheda della parte Oggi) avvia 20 problemi di matto di Lichess
(si veda [Problemi](#problemi)): da 1 a 5 mosse, o per schema (del corridoio, affogato, di Anastasia, arabo, di Boden, dei
due alfieri, a uncino), ciascun chip con quanto spesso lo risolve al primo tentativo. Vengono dal database sul suo
disco, altrimenti da un lotto del suo account Lichess; senza nessuno dei due, il clic porta alla parte Problemi. I
matti elementari contro le tablebase sono nel catalogo qui sopra, con le sue mosse contate rispetto al matto delle
tablebase.

### Visione della scacchiera
<!-- en: board-vision dd34b350 -->

La parte **Visione** allena a vedere la scacchiera a mente. Niente esce dalla macchina; i record sono conservati nel
file `vision.json` del profilo.

**Coordinate**: trenta secondi di case. *Trova la casa*: viene nominata una casa, la clicchi su una scacchiera senza
lettere né numeri; *Nomina la casa*: una casa è segnata in blu, digiti il suo nome (una lettera, poi un numero). Vista
dal Bianco, dal Nero, o *A caso*, con la scacchiera che ruota casa per casa. Un errore mostra la casa richiesta in verde
e la sua in arancione. Alla fine, il suo conteggio e il suo record per quel modo e quel lato. Invio avvia, Esc ferma.

**Alla cieca**: una partita contro il motore della pagina Gioca, alla forza e con le aperture scelte lì (*Cambia nella
pagina Gioca*, si veda [Contro un motore](#contro-un-motore)). Gioca con il Bianco, il Nero o uno dei due a caso; la
scacchiera nasconde tutti i pezzi, tutti i pezzi dopo la 10ª mossa, o tutti tranne i pedoni, con l'ultima mossa
segnata. Digiti le sue mosse, o le giochi sulla scacchiera; le mosse fatte finora sono scritte nella colonna. Tenga
premuto Maiusc un momento per vedere i pezzi per 2 secondi, tre volte a partita; F2 chiede *Dov'è…?* di un pezzo che le
sue parole nominano da sole (*l'alfiere nero camposcuro*): clicchi la sua casa, o la digiti. Il suo orologio è lungo,
quello del motore breve; ogni partita viene aggiunta al file `games/blindfold.pgn` del profilo.

**Una linea letta a mente**: una posizione di un'apertura nota, le sei mosse che seguono scritte accanto senza che i
pezzi si muovano, poi una domanda: quale pezzo c'è su una casa che hanno cambiato? Clicchi la risposta, o digiti il
pezzo come lo scrive il FEN (*N* un cavallo bianco, *n* uno nero, *-* una casa vuota); la scacchiera mostra poi la
posizione dopo le mosse. Dieci linee per serie.

### Traguardi
<!-- en: achievements ddf969e5 -->

La parte **Traguardi**, l'ultima della pagina Allenamento, fa del suo allenamento delle tappe in tutti i suoi tipi:
undici traguardi di tre livelli ciascuno, *bronzo*, *argento* e *oro*, ognuno una cifra a cui puntare (altri programmi
li chiamano badge). Il suo titolo conta i livelli ottenuti (*12 traguardi su 33*, poi quelli di ogni medaglia). Una riga
per ciascuno dà ciò che conta, le sue tre soglie come medaglie, piene una volta ottenute (sotto il mouse, quando è stata
ottenuta, o cosa manca ancora), e a che punto è: una barra fino al livello successivo e poche parole (*miglior serie 19
· ancora 6 per argento*, *12 di 18*, *non ancora*), con ciò che resta indicato una volta arrivato a tre quarti del
percorso.

- **Serie di problemi al primo tentativo** (10, 25, 50): la sua sequenza più lunga di problemi in una serie, offline,
  ciascuno giusto al primo tentativo senza suggerimenti. I problemi di Lichess online e il ripasso del giorno vengono
  saltati, e qualsiasi altra risposta chiude la sequenza; corse, collezioni e Woodpecker hanno cifre proprie.
- **Rating dei problemi** (1600, 1900, 2200): il rating di RookStudio dei suoi problemi offline com'è ora (si veda
  [Problemi](#problemi)), non il suo rating Lichess.
- **Woodpecker** (1, 3, 7): i cicli completati, contando ogni set (si veda [Woodpecker](#woodpecker)).
- **Finali padroneggiati** (6, 12, 18): i finali della parte Finali vinti o tenuti una volta contro le tablebase senza
  errori e senza aiuto (una mossa ritirata, la mossa di un suggerimento, *Vedi la vittoria*), sui loro diciotto.
- **I miei errori capiti** (25, 100, 250): gli esercizi dei suoi errori che sa.
- **Repertorio imparato** (50, 200, 500): le posizioni dei suoi repertori che sa, contando ogni repertorio.
- **Partite analizzate** (10, 50, 200): le sue partite, con i suoi nomi (si veda [I suoi nomi](#i-suoi-nomi)), che hanno
  un resoconto, fatto nella pagina Scacchiera o in background, come le trova *I miei errori*.
- **Buon indovino** (1, 5, 20): partite di *Indovina le mosse* con il 70 % dei punti o più: *Giocatore di circolo
  forte*, *Esperto* o *Maestro*.
- **Corsi completati** (1, 5, 20): partite di un corso con ogni domanda con risposta, anche quelle delle lezioni sui
  finali.
- **Calcolo** (10, 50, 200): esercizi di calcolo risolti, con almeno metà dei loro punti; un esercizio risolto di nuovo
  conta una volta.
- **Regolarità** (7, 30, 100): la sua sequenza più lunga di giorni di allenamento di fila. Un giorno di allenamento è
  quello del ripasso del giorno, dalle 4 del mattino alle 4 del mattino, con almeno una risposta di qualsiasi tipo:
  problemi e corse, collezioni, Woodpecker, finali, i suoi errori, i suoi repertori, partite indovinate, corsi, calcolo,
  posizioni giocate con un obiettivo, visione della scacchiera. La sua sequenza attuale, indicata accanto, prosegue
  finché oggi non ha ancora allenamento.

Un esercizio o una posizione che sa è uno a cui ha risposto giusto da quando era nuovo, o dall'ultima volta che l'ha
sbagliato: oltre i suoi primi passi di apprendimento nella ripetizione dilazionata. Sbagliato di nuovo, non è più saputo
finché non risponde giusto. Un livello raggiunto è ottenuto per sempre: non viene mai tolto, anche quando la sua cifra
scende (un rating che cala). Al primo conteggio, i livelli già raggiunti vengono assegnati subito, senza dire nulla.

**Nella parte Oggi**, una striscia sotto le schede dà l'ultimo livello ottenuto e quando (*Finali padroneggiati ·
argento (12 senza errori) · ieri*), *il più vicino*, il livello a cui è più vicino, secondo la parte del percorso
compiuta dal suo livello al successivo (*il più vicino: Partite analizzate, argento · 48/50*), e *12 su 33 · tutti i
traguardi*; un clic porta alla parte. **Nella pagina Home**, un livello ottenuto oggi si annuncia una volta in *In
corso* (*Nuovo traguardo: Finali padroneggiati, argento (12 senza errori)*, con *· e altri 2* quando ne sono arrivati
diversi lo stesso giorno): un clic apre la parte e la riga se ne va, altrimenti se ne va al giorno di allenamento
successivo. Nessun suono, nessuna finestra; aspetta mentre si gioca in diretta una delle sue partite su Lichess.

*Nascondi i traguardi* li toglie dalla pagina Home e dalla parte Oggi: vengono ancora contati, e la parte resta, con
*Mostra i traguardi* per farli tornare. Ctrl+K ha *Traguardi* e *Nascondi i traguardi*, o *Mostra i traguardi*.

Tutto viene contato sul suo computer, in background, dai registri che il suo allenamento già conserva, ogni volta che la
pagina Allenamento o la pagina Home diventa visibile; niente esce dalla macchina, e non serve alcun account. Il file
`achievements.json` del profilo conserva i livelli ottenuti e quando, se sono nascosti, cosa ha detto la Home, e i
giorni di allenamento visti: un giorno una volta contato resta, perché alcuni registri conservano solo il loro ultimo
giorno.

## La pagina Gioca
<!-- en: the-play-page 2d5c7900 -->

La pagina **Gioca** ha tre parti: *Contro un motore*, una partita contro un motore della sua libreria o un avversario
dal gioco umano, giocata nella pagina Scacchiera; *Un torneo*, un torneo tutto suo tra motori (si veda [Un torneo tutto
suo](#un-torneo-tutto-suo)); e *Su Lichess*, le sue partite Lichess giocate da RookStudio (si veda [Su
Lichess](#su-lichess)) e le arene e i tornei svizzeri di Lichess (si veda [Arene e tornei
svizzeri](#arene-e-tornei-svizzeri)); riappare la parte mostrata per ultima. Si trova nella barra laterale dopo la
pagina Allenamento, nelle viste *Studio* e *Tutto*. Una vista che ha creato prima non cambia da sola: la pagina Home
propone una volta di aggiungerla alla vista mostrata (*Aggiungila a …*, o *Non ora*), e nel frattempo Ctrl+K *Gioca
contro un motore* (o *Gioca su Lichess*) porta lì, come *Gioca contro un motore* nella pagina Home e *La pagina Gioca*
nella scheda *Gioca una partita…* della pagina Scacchiera. Contro un motore, niente esce dalla macchina: il motore gira
su di essa. Mentre una delle sue partite si gioca in diretta su Lichess, la pagina lo dice e non avvia nessuna partita
contro un motore (si veda [Fair play](#fair-play)).

### Contro un motore
<!-- en: against-an-engine 540fdca6 -->

La scelta viene conservata per la partita successiva: una volta fatta, basta *Gioca* (Invio). L'avversario, la sua forza
e le sue aperture sono a sinistra; lei, l'obiettivo, l'handicap, gli aiuti e il suo rating a destra, con *Gioca* sotto.

- **L'avversario**: un motore della sua libreria, con le forze che può assumere; uno che non gioca le regole scelte è in
  grigio, con il motivo (*Gaia 4.5.1 gioca solo a scacchi e a Chess960*).
- **Il suo modo di giocare**, con i chip sotto: *Un motore*, la mossa migliore alla sua forza; *Come un umano*, Maia-3
  al posto del motore (si veda [Un avversario dal gioco umano](#un-avversario-dal-gioco-umano)); *Per le possibilità
  pratiche*, a piena forza, la più difficile delle sue mosse buone (si veda [Possibilità
  pratiche](#possibilità-pratiche)); *Lasciandole tattiche*, alla sua forza, ogni tanto una mossa che le lascia una
  tattica (si veda [Tattiche lasciate da trovare](#tattiche-lasciate-da-trovare)). Un modo che le regole disattivano è
  in grigio, con il motivo. Senza motori nella libreria, i chip compaiono comunque: *Come un umano* non ne ha bisogno.
- **La sua forza**. Scelga come regolare la forza del motore. Con `UCI_Elo` può seguire il suo rating (veda [Il suo
  rating contro i motori](#il-suo-rating-contro-i-motori)). *Livello* usa la scala del motore. Per esempio, non si
  conosce l’Elo equivalente al 60% di `Strength (sop)`. Apra *Opzione di forza…* e selezioni un’altra opzione
  numerica sotto *Forza* nella scheda del motore. Il valore scelto in Gioca vale solo per la partita.
  La profondità limita la ricerca in semimosse e i nodi limitano il lavoro per mossa. In entrambi i casi l’orologio
  rimane attivo. Rilegga il motore WinBoard per rilevare `nps`. Con un adattatore WB2UCI esterno entrambi i limiti
  rimangono nascosti. *Tempo per mossa* sostituisce solo l’orologio del motore. *Impostazioni dei motori* conserva i
  valori della scheda. *Piena forza* elimina i limiti scelti qui e disattiva `UCI_LimitStrength`. Maia-3 usa il
  proprio rating e tempo di riflessione. Per le possibilità pratiche il motore gioca a piena forza.
- **Il suo stile: le sue aperture**, ciò che gioca prima delle sue mosse: *Le proprie* (nessun libro); *I suoi database*
  (le mosse più giocate lì, in tutti i suoi database con un albero delle aperture o in uno di essi); *Il suo repertorio*
  (le mosse contro cui si è preparato, poi il motore; gioca il colore del repertorio, che sceglierlo imposta); *Le
  partite di un giocatore* (le mosse che un giocatore ha giocato con il colore del motore, da un database chiamato
  *Lichess · nome*, come quello che crea la preparazione di una partita contro di lui, si veda [Preparare una
  partita](#preparare-una-partita)); *Un libro della libreria* (un libro Polyglot o CTG della pagina Libri, senza le sue
  mosse da evitare). *Varia* sceglie a caso tra le mosse giocate almeno 5 volte, con la frequenza con cui sono state
  giocate (quelle di un libro con la frequenza indicata dai loro pesi, quelle di un repertorio con la stessa frequenza);
  senza spunta, la mossa più giocata, prima la mossa principale di un libro. Quando le sue aperture non hanno più mosse
  per la posizione, il motore gioca fino alla fine. Il suo stile sono le sue aperture: le impostazioni proprie del
  motore restano sulla sua scheda. Con un handicap, le aperture incontrano posizioni che non hanno, e il motore gioca
  dalla prima mossa. In Chess960 e nelle varianti, solo le proprie: nessun database o libro contiene le loro posizioni
  iniziali.
- **Lei**: Bianco, Nero o a caso; la cadenza, un chip (*15 + 10*, *40 mosse in 90 min, poi 30 min + 30 s*, *10 s per
  mossa*…) o *Altro…*, *Lo stesso per entrambi* o, senza spunta, quella propria del motore (tempo diseguale), si veda
  [Cadenze](#cadenze); *Pensa mentre lei riflette (ponder)*, per *Un motore*, disattivato all'inizio. **Da**: *la
  posizione iniziale*, *la posizione della Scacchiera*, o *una partita di pedoni*, re e pedoni dalle loro case abituali
  per la tecnica dei finali di pedoni: *Otto pedoni contro otto*, *Sei contro sei, centro aperto*, *Tre contro tre su
  un'ala*, *Quattro contro tre su un'ala*, *Quattro contro tre, un pedone sull'altra ala*. **Le regole**: *Scacchi*,
  *Chess960* (a caso a ogni partita, o per numero), o una delle sette varianti di Lichess (si veda [Varianti degli
  scacchi](#varianti-degli-scacchi)).
- **L'handicap**: ciò che il motore dà all'inizio: niente, il suo pedone f, il suo cavallo b, la sua torre a (e con essa
  l'arrocco da quel lato) o la sua donna; un pezzo che non ha dove inizia è in grigio, e Chess960 e le varianti non ne
  hanno. *Ritirare una mossa* (permesso, a meno che non tolga la spunta) e *Suggerimenti* (3 a partita) sono anch'essi
  handicap, conteggiati.
- **L'avviso**: *Avvisami prima di una mossa perdente*, disattivato all'inizio, trattiene una mossa che perde 2 pedoni o
  più rispetto alla migliore, o cambia il risultato atteso, prima che il motore la veda (si veda [La partita contro un
  motore](#la-partita-contro-un-motore)). È in grigio mentre si gioca una delle sue partite su Lichess, e una partita su
  Lichess, classificata o amichevole, non lo ha mai (fair play). Ctrl+K *Avvisami prima di una mossa perdente*, o *Non
  avvisarmi più prima di una mossa perdente*.
- **Le sue osservazioni**: *Le sue osservazioni durante la partita*, disattivato all'inizio, fa parlare il motore durante
  la partita (si veda [Le osservazioni dell'avversario](#le-osservazioni-dellavversario)).
- **L'obiettivo**: *Nessuno: una partita*, o una posizione da giocare fino in fondo con un obiettivo, con ogni sua mossa
  valutata (si veda [Giocare una posizione](#giocare-una-posizione)).
- **Il suo rating contro i motori**, sopra *Gioca*, e *Conta questa partita*: una partita che può contare è spuntata
  all'inizio, con le mosse ritirate, i suggerimenti, l'avviso e le osservazioni allora bloccati, in grigio sulla scheda
  dell'handicap (si veda [Il suo rating contro i motori](#il-suo-rating-contro-i-motori)).

La partita conta nel budget dei core (i thread del motore, come per una partita giocata dalla scacchiera; l'unico thread
di Maia-3); la riga accanto a *Gioca* lo dice (*occupati anche mentre lei riflette (ponder)* quando usa il ponder), e la
pagina dice quando la macchina è piena.

### Cadenze
<!-- en: time-controls 017daaaa -->

La riga *Cadenza* della scheda **Lei** della pagina Gioca ha i suoi chip: *3 + 2*, *5 + 3*, *15 + 10*, *90 + 30*
(minuti, poi secondi aggiunti a ogni mossa), la classica *40 mosse in 90 min, poi 30 min + 30 s*, e *10 s per mossa*.
**Altro…** apre un editor sotto di essi:

- **Periodi**, al massimo tre: *Periodo 1*, tante *mosse in* tanti minuti, più secondi per mossa; 0 mosse, *(il resto)
  in*: il resto della partita. *+ Un periodo* ne aggiunge uno (quello prima conta allora 40 mosse, se durava fino alla
  fine), *Rimuovi* ne toglie uno. Ciò che resta di un periodo passa al successivo; un ultimo periodo che conta le mosse
  si ripete.
- **Dopo ogni mossa**: *un incremento*, i secondi aggiunti dopo la mossa, o *un ritardo*: l'orologio attende quei
  secondi a ogni mossa prima di scalare il tempo, e il tempo non usato non si guadagna.
- **Oppure** *un tempo fisso per mossa · 10 s*, i secondi nel campo accanto: il motore prende quel tempo a ogni mossa, né
  più né meno.

Ciò che si imposta lì diventa il primo chip, conservato per la volta successiva. *Lo stesso per entrambi*, senza spunta,
dà al motore una cadenza propria: due righe, *La sua cadenza* e *Quella del motore*, ciascuna con i suoi chip; anche il
tempo diseguale è un handicap. Con un tempo fisso per mossa per entrambi, *Anche lei: 10 s per mossa (altrimenti senza
orologio)*: con la spunta, ogni sua mossa ha quel tempo, e una mossa che lo supera perde per tempo; senza spunta, lei
gioca senza orologio.

Durante la partita, l'orologio di ogni lato è nella sua striscia; un lato senza orologio non ne ha, e un orologio fermo
è grigio. Con dei periodi o un ritardo, una riga sotto la scacchiera dice a che punto è: *Periodo 1: 40 mosse in 1 h 30
· mossa 12, ne mancano 29 · poi 30 min + 30 s per mossa*, e il ritardo quando c'è. Un orologio DGT segue la partita,
fermo durante un ritardo e durante la pausa (si veda [Scacchiere elettroniche](#scacchiere-elettroniche)).

Al motore viene detto ciò che UCI prevede: le mosse che mancano al prossimo controllo (`movestogo`); con un ritardo, il
suo tempo rimasto più il ritardo di questa mossa e nessun incremento, cioè ciò che può spendere prima che cada la sua
bandierina; con un tempo fisso, `movetime`. Un motore con un tempo fisso per mossa non perde mai per tempo: in ritardo,
gli viene detto di fermarsi, e la sua mossa viene presa.

*Pensa mentre lei riflette (ponder)*, sulla scheda **Lei** per *Un motore*, lo fa cercare sulla risposta che si aspetta
mentre lei pensa: più forte a parità di cadenza, con i suoi thread occupati nel frattempo. La sua striscia dice *pensa
mentre lei riflette*, la scheda della partita *Tocca a lei · Gaia 4.5.1 pensa mentre lei riflette*; ciò che si aspetta e
ciò che trova non vengono mai mostrati. Un motore senza l'impostazione `Ponder` non usa il ponder, né uno che non dice
quale risposta si aspetta (alcuni non lo dicono a forza limitata). Maia-3 non cerca: la cadenza non la rende né più
forte né più debole. Le possibilità pratiche e le tattiche lasciate prendono il loro tempo da quello del motore, e
nessuna delle due usa il ponder.

La partita scrive la sua cadenza come fa lo standard PGN: `TimeControl` `180+2`, `40/5400:1800+30` (periodi, in
secondi), `1/10` (un tempo fisso per mossa), `-` per un lato senza orologio, `WhiteTimeControl` e `BlackTimeControl`
quando i lati differiscono; `TimeDelay` `5` per un ritardo (`0:30` quando i ritardi dei periodi differiscono). Con dei
periodi o un ritardo, ogni mossa porta il suo orologio (`[%clk]`), così che la partita finita mostri ancora gli
orologi. Un torneo tutto suo usa gli stessi chip per le sue partite (si veda [Un torneo tutto suo](#un-torneo-tutto-suo)).

### Un avversario dal gioco umano
<!-- en: a-human-like-opponent 4a00eaba -->

*Come un umano*, tra i modi di giocare della scheda dell'avversario della pagina Gioca, mette Maia-3 al posto del
motore: una rete a cui i suoi autori (CSSLab, University of Toronto) hanno insegnato le mosse dei giocatori di Lichess,
a ogni rating da 600 a 2600. Gioca come i giocatori del rating scelto, errori compresi: sceglie a caso la sua mossa
secondo la frequenza delle loro mosse, non sempre la più frequente, così che la stessa posizione non porti sempre la
stessa mossa. Non cerca: non servono né un motore né una scheda grafica, una mossa in circa 13 ms su un thread con il
modello 5M; la rete è letta e calcolata da RookStudio stesso. Legge le ultime otto posizioni della partita, non solo
quella attuale, come fanno i giocatori. Misurata su partite Lichess, prevede la mossa scelta dal giocatore da 2 a 4,5
punti percentuali più spesso di Maia 1, che RookStudio usava prima.

- **Il suo rating**: un cursore da *600* a *2600* a passi di 50, al posto della forza del motore; anche ← e → lo
  spostano di 50, con il numero mostrato in grande accanto a *Il suo rating*. Sono rating blitz di Lichess: quelli dei
  giocatori dalle cui partite ha imparato. *Al suo livello*, sotto il cursore, lo imposta sul suo rating contro i motori
  arrotondato al multiplo di 50 più vicino (altrimenti sul suo rating rapid di Lichess, altrimenti su 1500) e lo segue
  dopo ogni partita conteggiata; spostare il cursore lo disattiva (si veda [Il suo rating contro i
  motori](#il-suo-rating-contro-i-motori)). Poiché non cerca, la cadenza non la rende né più forte né più debole. Una
  partita contro Maia-3 conta per il suo rating contro i motori alla forza di Maia-3 misurata contro i motori, non al
  rating a cui è impostata: impostato a 1900, il 5M conta come 1440 (si veda [Il suo rating contro i
  motori](#il-suo-rating-contro-i-motori)).
- **Il rating di chi ha di fronte**: Maia-3 riceve anche il rating del giocatore che affronta, e gioca diversamente
  contro uno più forte. Di fronte a lei, è il suo rating contro i motori, altrimenti il suo rating rapid di Lichess,
  altrimenti lo stesso di Maia-3; la scheda dice quale.
- **Il suo tempo di riflessione**: un giocatore si prende tempo quando la mossa è difficile da trovare e gioca subito
  una mossa ovvia. Maia-3 fa lo stesso: la sua quota di tempo (il tempo rimasto sull'orologio diviso per le mosse che
  mancano nel suo periodo, 30 quando non vengono contate, più 0,8 volte l'incremento), moltiplicata per la difficoltà
  della mossa (da 0,1 quando è sicura della sua mossa, una ricattura, a 1,7 quando più mosse sono altrettanto
  probabili), per 0,4 durante le prime sei mosse, e variata da 0,5 a 1,5 da una mossa all'altra; mai più di un quarto
  del tempo sul proprio orologio, così da non perdere mai per tempo. Con un tempo fisso per mossa, 0,6 di quel tempo;
  senza orologio, circa 3 s. La scheda dà ciò che ne risulta alla cadenza scelta (*A 15 + 10: circa 3,8 s per una mossa
  di cui è sicura, fino a 1 min 04 s quando esita*). Il suo orologio intanto corre, e *Muovi subito* (Alt+M) la fa
  giocare all'istante. In un torneo tutto suo, le sue partite che non gioca lei si giocano subito, senza tempo di
  riflessione.
- **I suoi modelli**: nessuno viene fornito con il programma. Finché nel suo profilo non ce n'è nessuno, la pagina Gioca
  propone sul posto il 5M, *Maia-3 richiede un solo download*: 21 MB, *Scarica · Invio*, poi un secondo Invio avvia la
  partita; *Gioca* lo aspetta e dice perché. Viene dalla pagina dei suoi autori su Hugging Face
  (huggingface.co/UofTCSSLab), alla revisione indicata da RookStudio, verificato con il suo SHA-256 e conservato nella
  cartella `networks/maia3` del profilo; nient'altro viene inviato. La sua licenza è l'AGPL-3.0, ed è per questo che
  viene scaricato anziché fornito con il programma: RookStudio lo calcola con il proprio codice. Il 23M (92 MB, che
  prevede la mossa dei giocatori da 0,5 a 2 punti percentuali più spesso del 5M, circa 50 ms a mossa) è proposto sulla
  sua scheda nel selettore di motori (si veda [Motori popolari](#motori-popolari)); gioca il modello più grande presente
  nel suo profilo.
- **Le reti di Maia 1**: le nove reti da 1100 a 1900 scaricate da una versione precedente non vengono più usate. La
  scheda del selettore di motori lo dice, e *Rimuovile…* mostra i loro file e la loro dimensione, e *Spostale nel
  cestino* le sposta nel cestino, da cui si possono ripristinare. Le sue partite contro *Maia 1500* restano come sono,
  anche quelle conteggiate nel suo rating, alla loro impostazione. Una partita conservata contro Maia 1 prosegue con
  Maia-3 allo stesso rating, e così pure un torneo iniziato con Maia 1, la cui scheda lo dice una volta; una partita che
  contava quando è iniziata conta ancora, alla forza misurata di Maia-3.
- **In partita**: le sue aperture come scelte (*Le proprie*: le mosse dei giocatori del rating scelto dalla prima
  mossa). Se riceve una proposta di patta, la accetta quando si aspetta meno di circa un terzo del punto, o non meglio
  della parità dopo 20 mosse giocate. Non usa mai il ponder. La scheda della partita dice *Contro Maia-3 1500 · come un
  giocatore da 1500*; il tag `Strength` della partita indica anche il modello, `Maia-3 5M 1500`; le partite di Maia 1
  indicavano `Maia 1500`.
- **Altrove**: nei finali dell'allenamento, chi difende un finale vinto può essere *come un umano, Maia-3 a 1500* (si
  veda [Finali contro le tablebase](#finali-contro-le-tablebase)); le mosse pratiche della Scacchiera guadagnano una
  colonna *Giocata a 1500*, la quota dei giocatori del rating della pagina Gioca che giocherebbero ogni candidata
  (*46 %*: il 46 % dei giocatori da 1500 la giocherebbe), una volta che Maia-3 è nel suo profilo (si veda [Mosse
  pratiche](#mosse-pratiche)). Le possibilità pratiche pesano le sue risposte con essa (si veda [Possibilità
  pratiche](#possibilità-pratiche)), e un torneo tutto suo accoglie Maia-3 a qualsiasi rating tra i suoi giocatori (si
  veda [Un torneo tutto suo](#un-torneo-tutto-suo)). *Gioca come* di un giocatore legge le sue mosse con il 5M (si veda
  [Gioca come](#gioca-come)). Chess960 e le varianti la disattivano: ha imparato da partite standard.

Ctrl+K *Gioca contro un avversario dal gioco umano* apre la pagina Gioca con esso. Cosa esce dalla macchina: il file
scaricato, al suo clic; niente durante una partita.

### Possibilità pratiche
<!-- en: practical-chances eb04c9e6 -->

*Per le possibilità pratiche*, tra i modi di giocare della scheda dell'avversario, fa giocare il motore a piena forza,
ma scegliendo tra le sue mosse equivalenti quella per lei più difficile da affrontare: in un finale pari, decine di
mosse mantengono 0.00, e gioca quella che le lascia più risposte perdenti.

- **Le sue mosse**: quelle entro 0,10 pedoni dalla sua migliore, o, con 5 pezzi o meno e le tablebase sul suo disco,
  quelle che mantengono il risultato delle tablebase. Per ciascuna si cercano le sue risposte: una che sta un pedone o
  più dietro la sua risposta migliore, o che cambia il risultato delle tablebase, perde.
- **Le sue risposte pesate**: con Maia-3 nel suo profilo (si veda [Un avversario dal gioco
  umano](#un-avversario-dal-gioco-umano)), ogni risposta conta secondo la quota dei giocatori del suo rating (quello
  della pagina Gioca, *Al suo livello* o scelto) che la giocherebbero; senza, ognuna conta uno, e una minaccia diretta
  pesa troppo (un pedone che attacca un cavallo: ogni risposta tranne la mossa del cavallo perde). La scheda della forza
  propone allora Maia-3 sul posto, *Scarica · Invio*; altrimenti non viene scaricato niente per essa.
- **Finché non sta peggio** (−0,30 o meglio): niente ripetizione di una posizione della partita, niente patta morta (per
  regola, o per le tablebase dopo una cattura), niente materiale restituito, purché un'altra delle sue mosse lo eviti. Se
  sta peggio, gioca la sua mossa migliore; se vince (un matto, o una vittoria secondo le tablebase), gioca anche allora la
  sua mossa migliore, così che una vittoria venga concretizzata, non trascinata.
- **Il suo tempo**: quello che prenderebbe comunque per la mossa, un terzo per trovare le sue mosse buone quanto la
  migliore (10 linee al massimo), il resto per pesare le sue risposte a 8 di esse al massimo; con le tablebase, un
  istante. Non pensa mentre lei riflette; *Muovi subito* gioca la scelta migliore pesata fin lì.

Richiede un motore con l'impostazione `MultiPV`: senza, la scheda lo dice, e il motore gioca la sua mossa migliore. La
sua forza è la sua piena forza: nessun cursore, nessun livello da scegliere alla fine, e la partita non conta per il suo
rating; il suo tag `Strength` è `full, practical chances`. *Gioca questa posizione contro il motore* mantiene questo
modo di giocare. Nei finali dell'allenamento, le possibilità pratiche possono essere l'avversario, con le tablebase sul
suo disco: chi difende un finale vinto (tra le mosse che mantengono il risultato delle tablebase, quella che le lascia
più modi di buttare via la vittoria) o chi attacca un finale patto (la mossa che le lascia più risposte perdenti), si
veda [Finali contro le tablebase](#finali-contro-le-tablebase). Ctrl+K *Gioca contro un motore che gioca per le
possibilità pratiche*.

### Tattiche lasciate da trovare
<!-- en: tactics-left-to-find 207aed52 -->

*Lasciandole tattiche*, tra i modi di giocare della scheda dell'avversario, fa giocare il motore alla sua forza (il
cursore vale) e, ogni tanto, una mossa dall'aria solida che però le lascia una tattica: una sola sua mossa vince. Niente
dice quando durante la partita; la scheda della partita dice solo che lo fa (*lasciandole tattiche: media, al massimo
una a partita*).

- **La tattica**: *facile*, la mossa vincente cattura un pezzo lasciato indifeso, o dà matto; *media*, uno scacco o una
  cattura che avvia una combinazione; *difficile*, una mossa tranquilla. Viene lasciato solo il tipo scelto.
- **Quante**: *al massimo una a partita*, o *ogni volta che può (al massimo una ogni 8 mosse)*.
- **Quando**: solo in una partita equilibrata (la sua valutazione entro 2 pedoni), dalla mossa 10 alla mossa 40. Una
  delle sue mosse è adatta quando a prima vista sembra solida (entro un pedone dalla migliore, a una mossa di
  profondità) e dopo di essa la sua mossa migliore guadagna 2 pedoni o più mentre la seconda guadagna 0,5 al massimo.
  Non una ricattura sulla casa appena presa, né la fuga da uno scacco con tre mosse o meno: quelle le trova chiunque.
- **Il suo tempo**: il motore di analisi verifica le sue mosse, su un thread (senza, il programma stesso dell'avversario
  alla sua piena forza), sul tempo del motore: al massimo metà del tempo che la mossa richiederebbe, addebitato al suo
  orologio. Non pensa mentre lei riflette. Un motore per le verifiche senza l'impostazione `MultiPV` non può pesarle: la
  partita prosegue senza tattiche, e la scheda dice perché.

Misurato su 30 partite Lichess: 0,7 occasioni per lato e per partita, per lo più difficili o medie; una facile è rara. A
una cadenza rapida le verifiche hanno meno tempo, e ne arrivano meno.

Alla fine, sotto il risultato: *Le ha lasciato 2 tattiche: trovate 1, mancate 1*, una riga per ciascuna (*Mossa*, *Ha
giocato*, *La mossa vincente* e ciò che guadagna, *Lei*: *trovato*, o la sua mossa e la sua valutazione, *mancato*); un
clic, o ↓ poi Invio, apre la sua posizione sulla Scacchiera, con la mossa vincente come variante e la sua linea. Se non
ne è capitata nessuna del tipo scelto: *In questa partita non è capitata nessuna occasione di questo tipo.* Ognuna
mancata diventa una scheda del ripasso del giorno, come i suoi errori: la sua posizione, dove una sola mossa vince (si
veda [Il ripasso del giorno](#il-ripasso-del-giorno)). La partita salvata ha un commento dopo ciascuna (*Lasciata
apposta: 30.Rxg6 guadagnava un pezzo (+3.10).*), le linee vincenti di quelle mancate come varianti, e i tag `Chances` e
`ChancesFound`, i loro conteggi.

La partita non conta per il suo rating (sbaglia apposta); i suoi risultati sono contati a parte sotto la fine (*1
partita con tattiche lasciate, contata a parte: trovate 1 su 2*). Nessuna tattica viene lasciata in una posizione
giocata con un obiettivo, né in una variante. Ctrl+K *Gioca contro un motore che le lascia delle tattiche*.

### Le osservazioni dell'avversario
<!-- en: the-opponents-remarks c6f1a7e6 -->

*Le sue osservazioni durante la partita*, sulla scheda dell'handicap della pagina Gioca (disattivato all'inizio), fa
parlare l'avversario durante la partita: brevi frasi proprie, sotto il suo nome sopra la scacchiera.

- **L'apertura**, una volta, nelle prime quindici mosse, quando il catalogo le dà un nome, e solo dalla posizione
  iniziale abituale: *Modern Defense: una scelta combattiva. Mi piace.*
- **Una sua buona mossa lodata**: l'unica che tiene (la seconda migliore peggiore di un pedone o più, in una partita
  non ancora decisa), un sacrificio che funziona (1,5 pedoni dati o più, la valutazione entro 0,3 dalla migliore), o una
  tattica che le ha lasciato, trovata (si veda [Tattiche lasciate da trovare](#tattiche-lasciate-da-trovare)): *Ben
  visto, Nc7+: una forchetta.* Mai una ricattura, né la fuga da uno scacco con tre mosse o meno.
- **Il suo umore**, dopo la sua mossa, quando la sua valutazione supera un pedone o tre, in un senso o nell'altro,
  talvolta con un fatto della posizione: *Il mio pedone passato in d3 potrebbe andare lontano. Le cose si mettono bene
  per me.*
- **Un avviso**, dopo la sua mossa, quando nella partita i suggerimenti sono permessi: un suo pezzo che potrebbe
  guadagnare, o un matto che minaccia; il pezzo nominato, mai la mossa: *Attenzione, niente difende il suo cavallo in
  c3.*

Al massimo una ogni tre sue mosse, nessuna mentre il suo orologio ha meno di 30 secondi; dopo una mossa che le lascia una
tattica, niente finché lei non ha risposto. Un'osservazione resta sotto il suo nome per due sue mosse, o fino alla
successiva; la scheda della partita conserva le ultime tre, ciascuna con la sua mossa e il suo tipo (*12. il suo
umore*). Niente di esse viene scritto nella partita salvata, letto ad alta voce o segnalato con un suono. Ctrl+K
*Disattiva le sue osservazioni* (o *Attiva le sue osservazioni*) agisce durante una partita dalla sua prossima mossa, e
imposta anche la casella della pagina Gioca.

Sono un aiuto: *Conta questa partita* spuntato le blocca, e una partita che potrebbe contare non conta con esse (*Non
conteggiata: le sue osservazioni durante la partita sono un aiuto.*; la scheda della partita: *non conteggiata: le sue
osservazioni sono un aiuto*). Mai mentre una delle sue partite si gioca su Lichess, né in una variante (le loro frasi
nascono dai fatti degli scacchi). Nessun modello linguistico: i fatti vengono dai rilevatori del commento, l'umore dalla
ricerca del motore stesso (dall'attesa di Maia-3 sulla partita), la lode dal motore di analisi, che pesa le sue mosse
mentre lei pensa, su un thread, 3 secondi al massimo; senza motore di analisi, viene lodata solo una tattica trovata.

### La partita contro un motore
<!-- en: the-game-against-an-engine 5507f658 -->

*Gioca* porta la partita nella pagina Scacchiera, in una vista per lo studio: la scacchiera girata dal suo lato, gli
orologi che corrono nelle strisce dei giocatori (quella del motore con la sua forza), e sopra la colonna la scheda della
partita: l'avversario e la sua forza (*Contro Gaia 4.5.1 · Elo 1600*), la cadenza e le sue aperture, a chi tocca, poi
*Muovi subito · Alt+M* mentre il motore cerca, *Pausa · P*, *Proponi patta*, *Abbandona…*, *Ritira la mossa · Ctrl+Z*,
*Suggerimento · Alt+H (ne restano 3)*, *Ferma*. La partita di un torneo nomina il torneo e il suo turno (*Torneo di
dicembre · turno 3*); una partita conteggiata lo dice (*Conteggiata per il suo rating contro i motori: niente mosse
ritirate, suggerimenti, avvisi né osservazioni; gli aiuti tornano con il risultato.*).

- Giochi le sue mosse sulla scacchiera, o le digiti: la prima lettera di una mossa apre il campo, Invio la gioca.
- **Gli aiuti sono nascosti fino alla fine**: le schede Analisi, Albero, Riferimenti e Domande, l'analisi (Alt+A), la
  minaccia, l'analisi della partita (Alt+G), le tablebase e l'assistente. Nemmeno il motore mostra qualcosa della sua
  ricerca: le sue valutazioni arrivano con la partita finita. *Mostrali*, nella scheda della partita o al posto di una
  scheda nascosta, li restituisce durante la partita, che viene allora segnata *con aiuti*; una partita conteggiata non
  ha *Mostrali*.
- *Ritira la mossa* (Ctrl+Z) ritira la sua ultima mossa e la risposta del motore, o la sua mossa mentre il motore
  pensa, con gli orologi come erano prima: conteggiato, e scritto nella partita.
- *Suggerimento* (Alt+H): quando tocca a lei, la scala dei suggerimenti da un secondo di ricerca del motore di analisi
  (si veda [Suggerimenti, un passo alla volta](#suggerimenti-un-passo-alla-volta)): il momento, l'idea, il pezzo
  cerchiato in blu, poi la mossa come freccia verde, di nuovo Alt+H per ogni passo. Tre posizioni a partita: i passi
  saliti in una contano come un suggerimento, scritto nella partita.
- **L'avviso prima di una mossa perdente**, quando scelto nella pagina Gioca: mentre lei pensa, il motore di analisi
  pesa ogni mossa legale, su un thread, e si ferma mentre il motore gioca. Una mossa che gioca va al motore a meno che
  non perda 2 pedoni o più rispetto alla migliore, o trasformi una vittoria in patta o in sconfitta, o una patta in
  sconfitta (una vittoria sopra il 90 % delle probabilità, una patta tra il 30 e il 70 %, una sconfitta sotto il 10 %,
  così che un piccolo cambiamento non superi una soglia); una mossa che mantiene una vittoria non viene mai trattenuta.
  Una mossa trattenuta resta come freccia arancione, e una fascia sopra la scacchiera dice cosa perde e la risposta del
  motore (*12.Bg5 perde un pezzo: 12…hxg5.*): *Ci ripensi · Esc* la ritira, con l'avviso contato; *La giochi comunque ·
  Invio* la gioca, e la partita dice *Giocata nonostante l'avviso.* dopo di essa. Una mossa giocata prima che la ricerca
  sia abbastanza profonda la aspetta 1,5 secondi al massimo (*La sua mossa viene pesata prima che il motore la veda…*),
  con il suo orologio che corre. La scheda conta gli avvisi finora.
- *Muovi subito* (Alt+M, o Ctrl+K *Fai muovere subito il motore*), mentre il motore cerca: ferma la sua ricerca e gioca
  subito la mossa migliore trovata; il tempo usato resta usato.
- *Pausa* (P, o Ctrl+K *Metti in pausa la partita*): entrambi gli orologi si fermano, e una fascia sopra la scacchiera
  dice da quando (*In pausa · entrambi gli orologi fermi da 4 s · P o Riprendi continua*). La ricerca del motore si
  ferma, e riparte sulla stessa posizione quando lei riprende, con il suo orologio com'era: il tempo che aveva usato,
  come il suo, resta usato. Nel frattempo non si gioca niente, niente mosse ritirate, suggerimenti o proposte di patta.
  Di nuovo P, *Riprendi · P* o Ctrl+K *Riprendi la partita* continua. Una partita conteggiata nasconde la scacchiera
  durante la pausa, come una partita sospesa con la mossa in busta chiusa (*Nascosta durante la pausa*). La partita
  scrive quante pause ha avuto (`Pauses`).
- *Proponi patta*: il motore risponde con la sua prossima mossa. Accetta la patta quando sta per subire matto o sta
  chiaramente peggio, o quando non sta meglio dopo 20 mosse giocate; una mossa delle sue aperture la rifiuta. Maia-3
  ha una regola propria (si veda [Un avversario dal gioco umano](#un-avversario-dal-gioco-umano)).
- *Abbandona…* chiede Invio, o un secondo clic, entro pochi secondi; *Ferma* chiude la partita senza risultato,
  salvata così com'è.
- Dove sono finite le aperture del motore, la notazione lo dice (*fine del suo repertorio · poi il motore*).
- Con dei periodi o un ritardo, la riga sotto la scacchiera dice a che punto è il suo orologio (si veda
  [Cadenze](#cadenze)); le osservazioni dell'avversario compaiono sotto il suo nome (si veda [Le osservazioni
  dell'avversario](#le-osservazioni-dellavversario)).

Chiudere RookStudio durante la partita la conserva: al prossimo avvio è di nuovo nella pagina Scacchiera, con gli
orologi in attesa finché non la riprende (*Riprendi*, Invio) o la ferma (*Fermala*); una partita allora in pausa torna in
pausa, e P o Invio la fanno continuare. Un'altra partita aperta sulla scacchiera nel frattempo lascia proseguire la sua,
con il suo orologio che corre quando tocca a lei: *Torna alla partita* la riporta.

### Dopo la partita
<!-- en: after-the-game a9e13ea6 -->

Alla fine, gli aiuti tornano, e la scheda dice come è finita la partita (*Patta: triplice ripetizione alla mossa 34*, la
mossa contata dal numero proprio della posizione iniziale), contro cosa e come: la forza, il suo colore, la cadenza, le
mosse ritirate, i suggerimenti, gli avvisi, con o senza aiuti; il nuovo rating di una partita conteggiata sotto il
risultato (*1529 (−16)*, si veda [Il suo rating contro i motori](#il-suo-rating-contro-i-motori)). La partita viene
salvata nel database **Le mie partite contro i motori**, creato alla prima partita, con le sue impostazioni nei suoi tag:
`Strength` (`UCI_Elo 1800`, `nodes 1000`, `full`, `Maia-3 5M 1500`, `full, practical chances`), `Openings`
(`repertoire Najdorf`, `database Mine`, `databases`, `player Somebody`, `book Human`, `engine`), `Handicap`
(`knight b8`, con la posizione iniziale), `Takebacks`, `Hints`, `Warnings` (quando l'avviso era attivo), `Aids`,
`Pauses`; `WhiteElo` e `BlackElo` per una partita conteggiata, `Variant` per quella di una variante. Ctrl+S la rimette
lì dopo una modifica.

- *Esaminala* (Invio): l'analisi della partita, come fa Alt+G (si veda [Il resoconto di una
  partita](#il-resoconto-di-una-partita)); una volta fatto il resoconto, i suoi errori in essa diventano esercizi (si veda
  [I suoi errori come esercizi](#i-suoi-errori-come-esercizi)) quando i suoi nomi dicono che la partita è sua (si veda [I
  suoi nomi](#i-suoi-nomi)). La partita di una variante non ne ha: il resoconto conosce solo gli scacchi.
- *Rivincita, a colori invertiti*: la stessa scelta, l'altro colore.
- *Cambia le impostazioni*: la pagina Gioca.
- *Chiudi*: la partita resta sulla scacchiera come qualsiasi partita.

La partita di un torneo ha, al posto della rivincita, la sua posizione nel torneo e *Prossima partita · Invio* (si veda
[Un torneo tutto suo](#un-torneo-tutto-suo)). Contro un motore che le lascia tattiche, le tattiche lasciate compaiono
sotto la scheda (si veda [Tattiche lasciate da trovare](#tattiche-lasciate-da-trovare)).

Sotto, **le sue partite contro quel motore a quel livello**: vinte, patte e perse, quelle con aiuti a parte e non
contate, quelle in cui una mossa è stata trattenuta dall'avviso, le posizioni giocate con un obiettivo e le partite con
tattiche lasciate contate a parte, le partite di una variante a parte da quelle di scacchi, e dove ha perso l'ultima
(*un finale di torre*), con l'indicazione se è tra i suoi esercizi. Il livello successivo si sceglie lì o nella pagina
Gioca: niente sale da solo. Dopo una partita conteggiata, al suo posto il suo rating contro i motori, con *Al suo
livello* per la partita successiva; per le possibilità pratiche, nessun livello da scegliere. Ogni partita è anche una
riga del file `play/games.jsonl` del profilo.

### Il suo rating contro i motori
<!-- en: your-rating-against-engines 53ff01fd -->

Le sue partite contro i motori possono darle un rating tutto suo, a parte da quello di Lichess e da quello dei problemi,
solo su questo computer. Sopra *Gioca*, la scheda **Il suo rating contro i motori** lo mostra (*1540*, poi *± 72 · 30
partite · −38 in 30 giorni* e la sua curva), o *ancora nessuno: da 1500* (*dal suo rating rapid di Lichess (1620)* con
un account collegato), con *Lo storico ›*.

**Conta questa partita**, sotto, spuntato all'inizio, viene proposto quando la partita può contare, con ciò per cui conta
l'avversario (*Gaia 4.5.1 conta come 1500, l'Elo a cui è impostato (UCI_Elo).*); quando non può, è in grigio e dice
perché (*Non conteggiata: una partita con handicap.*). Una partita conta quando:

- il suo avversario ha una forza dichiarata: un motore impostato con il suo Elo (`UCI_Elo`), o Maia-3 a un rating, che
  conta per la sua forza misurata contro i motori (qui sotto);
- è giocata dalla posizione iniziale, così com'è: nessun obiettivo, nessun handicap (le sue aperture da un libro o da un
  database vanno bene);
- entrambi i lati hanno la stessa cadenza, almeno 3 minuti a giocatore, misurata come il tempo per 40 mosse: la base più
  40 volte l'incremento (i periodi come cadono entro quelle 40 mosse, un ritardo come un incremento, un tempo fisso per
  mossa 40 volte): 3 + 0 conta, 2 + 1 no;
- finisce con un risultato: matto o patta per regola, il suo abbandono, una patta d'accordo, una sconfitta per tempo di
  uno dei due lati.

Non conteggiate: un motore a piena forza o a nodi per mossa (la sua forza non è nota sulla scala del suo rating), un
modello di Maia-3 che RookStudio non nomina (un file diverso dal suo 5M e dal suo 23M: non misurato), le possibilità
pratiche, le tattiche lasciate, un obiettivo, un handicap, cadenze diseguali, un lato senza
orologio, Chess960, un altro inizio (la posizione della Scacchiera, una partita di pedoni), una variante, una partita
fermata, un motore che si ferma o gioca una mossa illegale, una partita in cui lei non ha mosso; né mai una partita su
Lichess.

**Maia-3 conta per la sua forza misurata contro i motori**, non per il suo rating, che è un rating di Lichess (*Maia-3
a 1900 gioca come i giocatori con rating 1900; la sua partita conta come 1440 contro i motori (la sua forza misurata
contro un motore impostato con il suo Elo).*). Ogni impostazione di ogni modello ha giocato 100 partite contro Gaia
4.5.1 impostato con il suo Elo, a 15 + 10; la tabella conta linearmente tra le impostazioni misurate, arrotondando a 10,
e di nuovo tra due delle sue colonne per un'impostazione a passi di 50:

| Maia-3 impostata a | 600 | 1100 | 1500 | 1900 | 2200 | 2600 |
|---|---|---|---|---|---|---|
| Il 5M conta come | 600 | 1230 | 1330 | 1440 | 1530 | 1570 |
| Il 23M conta come | 600 | 1260 | 1360 | 1510 | 1610 | 1610 |

Ogni valore è noto entro 40-50 punti, 100 sotto 1100. Sopra 2200 un'impostazione più alta aggiunge poco: Maia-3 non cerca,
e si ferma intorno a 1600 contro i motori. Stockfish impostato con il suo Elo la valuta da 80 a 180 punti in meno: sono
forze sulla scala di Gaia, come gli Elo dei motori sono su quella dei loro autori. Il modello contato è quello che gioca
(il 5M finché nessuno è scaricato). Il valore contato viene conservato con la partita quando finisce, così che una
tabella successiva non riscriva il suo rating. Le partite giocate contro Maia-3 mentre una versione precedente non la
contava restano non conteggiate, compresa una partita conservata da allora; le sue partite conteggiate contro Maia 1 da
una versione precedente restano nel suo rating alla loro impostazione, e una partita conservata contro Maia 1,
conteggiata quando è iniziata, viene proseguita da Maia-3, conteggiata secondo la tabella del modello che ne gioca la
fine.

**Con la spunta, gli aiuti sono bloccati** per la partita: niente mosse ritirate, suggerimenti, avviso prima di una
mossa perdente, osservazioni, né *Mostrali*. La scheda dell'handicap li mette in grigio (tornano quando si toglie la
spunta); Ctrl+Z, Alt+H e Ctrl+K lo dicono (*bloccato: una partita conteggiata*). L'analisi, l'albero, le tablebase e
l'assistente tornano con il risultato, come in qualsiasi partita, e la pausa nasconde la scacchiera (si veda [La
partita contro un motore](#la-partita-contro-un-motore)). Chiudere RookStudio conserva la partita per il prossimo
avvio, ancora conteggiata; *Ferma* la chiude senza risultato, non conteggiata.

**La scala** è Glicko-2, come il suo rating dei problemi: parte dal suo rating rapid di Lichess quando un account è
collegato, altrimenti da 1500, ± 350, e il *±* dice quanto è sicuro, ampio durante le prime partite. Ogni partita conta
contro ciò per cui conta l'avversario, ± 50. Un motore impostato a 1500 non è un giocatore da 1500 (la sua scala è
quella dei suoi autori, misurata contro altri motori): il rating si legge quindi *contro i motori*, a parte dagli altri
suoi rating. Viene ricalcolato dalle partite del file `play/games.jsonl` del profilo; niente viene inviato, e non serve
alcun account. Una partita conteggiata viene salvata con `WhiteElo` e `BlackElo`: il suo rating prima della partita, e
ciò per cui contava l'avversario.

**Al suo livello**, un chip della scheda della forza (*Al suo livello · 1540*), imposta l'`UCI_Elo` del motore sul suo
rating, entro l'intervallo che il motore gioca (la scheda lo dice quando il suo rating è fuori), e segue il suo rating
dopo ogni partita conteggiata; il cursore, *Piena forza* o un livello scelto alla fine lo lasciano. Come un umano, è
Maia-3 al suo rating, arrotondato al multiplo di 50 più vicino. Senza ancora un rating, prende il suo rating rapid di
Lichess, altrimenti 1500.

**Lo storico**, da *Lo storico ›*, dal riquadro della Home, dalla fine di una partita conteggiata o da Ctrl+K *Il suo
rating contro i motori*, prende il posto della pagina: il rating, il suo ±, le partite conteggiate, vinte, patte e perse,
la variazione in 30 giorni; un grafico su *30 giorni* o *tutto il periodo*, un segno per ogni partita (vinta in blu,
patta in grigio, persa in arancione), con i suoi dettagli sotto il cursore; un clic su un segno, o le frecce poi Invio,
apre la sua partita sulla Scacchiera; le ultime partite conteggiate (*Gaia 4.5.1 a 1550*, *Maia-3 1900, conteggiata
come 1440*), con un clic su una riga che apre la sua partita;
*Cosa conta*, *La scala* e *Al suo livello* (*Sceglilo · 1540*). Esc, o *‹ La pagina Gioca*, torna indietro.

Alla fine di una partita conteggiata, *1529 (−16)* sotto il risultato, con il ± e ciò per cui contava l'avversario;
sotto le partite del livello, il rating dopo la partita e *Al suo livello · 1529* per la partita successiva. Da 5
partite conteggiate, la pagina Home ha un riquadro **Contro i motori**, accanto ai rating Lichess (altrimenti da solo):
il rating, le partite, la curva delle ultime venti e la variazione in 30 giorni, con un clic che apre lo storico. Ctrl+K
*Gioca una partita conteggiata al suo livello* imposta un motore con il suo Elo al suo livello (al posto delle
possibilità pratiche o delle tattiche lasciate, che non contano, e di Maia-3, che conta ma si ferma intorno a 1600 contro
i motori) e avvia la partita, a meno che qualcos'altro
della scelta le impedisca di contare: la pagina Gioca dice allora cosa.

### Giocare una posizione
<!-- en: playing-a-position 635fbacb -->

Una posizione delle sue partite, di uno studio o di un libro si può giocare fino in fondo contro il motore con un
obiettivo, con ogni sua mossa valutata subito rispetto alla migliore del motore. Ctrl+K *Gioca questa posizione contro
il motore* nella pagina Scacchiera, o la scheda *Gioca una posizione* della parte Oggi, apre la pagina Gioca con la
posizione della pagina Scacchiera, e lei gioca il lato al tratto. La sua scheda **L'obiettivo** ne propone uno una volta
che il motore di analisi ha guardato l'inizio per un secondo, su un thread: da +3 per lei, *Vittoria*; da +1, *Mantenere
il vantaggio*; altrimenti *Tenere la patta*. Un clic lo cambia, o ne cambia la durata (*Durata*), e *Nessuno: una
partita* gioca una partita normale; *Gioca* (Invio) avvia. Un obiettivo richiede un motore per l'analisi, e Chess960 e le
varianti non ne hanno: dalla partita di una variante, la pagina Gioca si apre con la sua variante e la posizione, senza
obiettivo (si veda [Varianti degli scacchi](#varianti-degli-scacchi)).

- **Vittoria**: fino al matto, o a una vittoria che le tablebase sul suo disco confermano; giocata fino alla fine.
  Fallito con una patta o una sconfitta, o quando la valutazione resta sotto +1 per 3 sue mosse di fila.
- **Mantenere il vantaggio**, su 4, 8, 12 (proposto) o 20 sue mosse, o fino alla fine: raggiunto una volta giocate con
  la valutazione ancora +1 o più dopo l'ultima, o con una vittoria prima; fallito sotto +1 per 3 mosse di fila, sotto +1
  alla fine, o con una patta o una sconfitta.
- **Tenere la patta**, sulle stesse durate: raggiunto con una patta, per regola o d'accordo, con una vittoria, o una
  volta giocate le mosse con la valutazione ancora −1 o più dopo l'ultima; fallito con una sconfitta, sotto −1 per 3
  mosse di fila, o sotto −1 alla fine.

La valutazione è quella del motore di analisi dopo ogni sua mossa. Fino alla fine, *Mantenere il vantaggio* si raggiunge
con una vittoria e *Tenere la patta* con una patta o una vittoria.

Si gioca come qualsiasi partita contro un motore (si veda [La partita contro un motore](#la-partita-contro-un-motore)),
sempre con i suoi tre suggerimenti, l'avversario nel modo di giocare scelto (*Come un umano*, *Per le possibilità
pratiche*), tranne le tattiche lasciate, che un obiettivo disattiva. Mentre lei pensa, il motore di analisi pesa ogni mossa, su un thread, mai mentre il
motore gioca; una mossa giocata prima che potesse giudicarla la aspetta 1,5 secondi al massimo. La colonna mostra
l'obiettivo, a che punto è (*4 di 12 mosse*), la valutazione all'inizio, un avviso mentre lei è sotto la soglia (*sotto
+1 per 2 mosse su 3*), e una riga per ogni sua mossa: il suo voto, *la migliore*, *eccellente*, *buona*, *imprecisione*,
*errore* o *svarione*, e i pedoni che ha perso, con *La migliore: 11.O-O-O (+2.80)* da un'imprecisione in su; poi cosa
ha cambiato, e cosa ha cambiato la risposta del motore, solo quando cambia un fatto: una minaccia di matto, il
materiale, una forchetta, una minaccia di guadagnare un pezzo, un'inchiodatura creata o tolta, l'arrocco e il riparo del
re, pedoni passati, isolati, doppiati e arretrati, un vantaggio di sviluppo, una torre su una colonna aperta o in
settima traversa, un cavallo in avamposto (*Inchioda il cavallo in f6 contro la donna in e7.*). Il voto è il giudizio
del resoconto (si veda [Il resoconto di una partita](#il-resoconto-di-una-partita)): le probabilità che una mossa costa
rispetto alla migliore, 5 punti un'imprecisione, 10 un errore, 15 uno svarione, o ciò che costa alla posizione; la mossa
del motore stesso è la migliore, una mossa che perde meno di 2 punti eccellente, le altre buone. Ciò che è cambiato
viene dai fatti del commento, senza modello linguistico. Una mossa giocata prima che il motore potesse pesarla è *non
valutata*. Ctrl+Z ritira una mossa, conteggiata, e il suo voto sparisce; Esc (*Rinuncia all'obiettivo · Esc*, al posto
di *Ferma*) chiude la partita lì, salvata così com'è, con le sue mosse valutate. Una volta deciso l'obiettivo, la
partita si ferma.

Alla fine: l'obiettivo raggiunto o no, e perché (*sotto +1 per 3 sue mosse di fila (mosse da 9 a 11 dell'obiettivo)*);
la valutazione all'inizio e dopo la sua ultima mossa; la sua precisione, come la misura il resoconto di una partita; il
conteggio di ogni voto, i suggerimenti e le mosse ritirate; *Cosa è cambiato, in breve*; e *Da ripassare*, i suoi errori
e svarioni. *Gioca di nuovo da qui* (Invio) gioca lo stesso inizio con lo stesso obiettivo e la stessa durata contro lo
stesso motore, *Apri la partita sulla Scacchiera* chiude la fine, *Esaminala* analizza la partita. La partita viene
conservata con le sue altre partite contro i motori, con i tag `Goal` (`keep the advantage, 12 moves`,
`win, to the end`) e `GoalResult` (`reached`, `not reached`), e contata a parte nei risultati del livello (*2 posizioni
giocate con un obiettivo, contate a parte: obiettivo raggiunto in 1*); chiudere RookStudio durante la partita conserva
il suo obiettivo e i suoi voti per il prossimo avvio.

La posizione prima di ogni errore o svarione diventa una scheda del ripasso del giorno (si veda [Il ripasso del
giorno](#il-ripasso-del-giorno)), una per posizione, conservata nel file `play/positions.json` del profilo: torna nel
suo giorno, giocata da lì contro il motore con lo stesso obiettivo su 4 mosse (una *Vittoria* è raggiunta quando la
valutazione è ancora +3 o più dopo di esse), valutata *buona* quando l'obiettivo è raggiunto senza errori né
suggerimenti, *difficile* con uno dei due, *di nuovo* quando non è raggiunto.

### Varianti degli scacchi
<!-- en: chess-variants c2b3103a -->

La riga *Le regole* della pagina Gioca, sulla scheda **Lei**, gioca a scacchi, a Chess960 o a una delle sette varianti di
Lichess contro un motore; la Scacchiera e i database leggono, rigiocano e conservano le partite di queste varianti.

- *Scacchi*; *Chess960*, con la sua posizione iniziale *a caso* a ogni partita o *per numero*, da 0 a 959 nella
  numerazione di Scharnagl (518 la posizione iniziale abituale), indicata accanto (*Chess960 · posizione 518*);
- *Three-check*: vince il terzo scacco dato;
- *King of the hill*: vince il re che raggiunge d4, e4, d5 o e5;
- *Racing kings*: nessuno scacco è permesso; vince il primo re in ottava traversa;
- *Horde*: i 36 pedoni del Bianco, senza re, contro l'esercito del Nero;
- *Antichess*: le catture sono obbligatorie; vince chi resta senza niente;
- *Atomic*: una cattura fa esplodere i pezzi intorno a sé, non i pedoni;
- *Crazyhouse*: un pezzo catturato va nella riserva di chi lo cattura, poi viene posato sulla scacchiera al posto di
  una mossa.

Sotto il cursore, ogni chip dà il nome di Lichess e la regola. Ctrl+K ha *Gioca a three-check contro un motore*, e lo
stesso per Chess960 e per ciascuna delle altre.

**Il motore**: una variante si gioca contro un motore che la conosce, uno la cui impostazione `UCI_Variant` la offre
(per Chess960, uno con `UCI_Chess960`); gli altri sono in grigio sulla scheda dell'avversario, con il motivo. Quando
nessun motore della sua libreria gioca la variante, la scheda propone sul posto Fairy-Stockfish (*Fairy-Stockfish gioca
a three-check: scaricarlo (2.3 MB, GPL-3.0)?*): *Scaricalo* (Invio) lo prende dalla versione pubblicata dal suo autore su GitHub, ne
verifica lo SHA-256, lo prova con `uci`, poi ne fa l'avversario delle varianti; la sua forza va da 500 a 2850 Elo. Il suo
autore lo pubblica per Linux e Windows; su macOS non ce n'è uno da scaricare: uno compilato da lei, o installato con un
gestore di pacchetti, si aggiunge con *Un motore dal suo disco…*. L'avversario scelto per le varianti è conservato a parte
da quello per gli scacchi, e un modo di giocare che una variante disattiva torna con gli scacchi: tornando a *Scacchi*,
le sue scelte sono come le aveva lasciate.

**Cosa disattiva una variante**, in grigio con il motivo: i modi di giocare tranne *Un motore* (Maia-3 ha imparato
da partite di scacchi; le possibilità pratiche e le tattiche lasciate pesano posizioni di scacchi); le aperture (i suoi
database, repertori e libri contengono partite di scacchi: il motore gioca dalla prima mossa); l'obiettivo e l'handicap;
i suggerimenti e l'avviso prima di una mossa perdente (vengono dagli scacchi del motore di analisi); le osservazioni
(nascono dai fatti degli scacchi); e *Conta questa partita*, perché il suo rating contro i motori è un rating di
scacchi. Cosa resta: la forza, le cadenze, ritirare una mossa, la pausa, *Muovi subito* e il ponder. Chess960 disattiva
solo Maia-3, le aperture, l'obiettivo e l'handicap; nemmeno le sue partite contano mai per il rating.

**Da**: la posizione iniziale della variante, o *la posizione della Scacchiera* quando la Scacchiera contiene una
partita di quella variante; una partita di pedoni è di scacchi. Ctrl+K *Gioca questa posizione contro il motore* sulla
partita di una variante apre la pagina Gioca con la sua variante e quella posizione, e lei gioca il lato al tratto.

**La partita** si gioca sulla Scacchiera come qualsiasi partita contro un motore (si veda [La partita contro un
motore](#la-partita-contro-un-motore)), con la scheda che nomina la variante (*Contro Fairy-Stockfish · Elo 1600 ·
Three-check*). Finisce secondo la regola propria della variante (*Ha vinto: il terzo scacco alla mossa 8*), e la caduta
della bandierina è patta quando l'altro lato non può vincere. I suoi aiuti tornano alla fine, l'analisi da un motore che
conosce la variante; *Esaminala* è in grigio (*il resoconto conosce solo gli scacchi*), e i suoi errori non diventano
esercizi. Viene salvata in *Le mie partite contro i motori* con il suo tag `Variant`, con il suo bilancio a parte da
quello degli scacchi (*Le sue partite di three-check contro …*), e conservata quando RookStudio si chiude.

**Sulla Scacchiera**, una partita il cui tag `Variant` nomina una delle sette di Lichess (con le grafie di Lichess, e
qualche altra) si apre secondo le sue regole, da un file PGN, da un incolla, da un database o dalle partite recenti. Un
FEN incollato che solo una variante scrive si apre come posizione di quella variante, e lo dice: una riserva del
crazyhouse tra parentesi quadre (`[Pn]` dopo i pezzi), gli scacchi dati del three-check alla fine (`+1+0`).

- **Le mosse**: un clic o un trascinamento, come negli scacchi; in antichess un pedone può diventare un re, che la
  promozione propone. Le riserve del crazyhouse sono righe sopra e sotto la scacchiera, ogni pezzo con il suo numero: un
  clic su uno poi su una casa lo posa, oppure lo si trascina lì; da tastiera, `@d6` posa un pedone e `N@d4` un cavallo,
  anche nelle lettere dell'interfaccia (`C@d4` in italiano, come in francese). Un pezzo promosso ha un punto: catturato,
  va nella riserva come pedone.
- **Cosa viene disegnato**: gli scacchi dati del three-check nelle strisce dei giocatori (*scacchi dati ●○○*); le quattro
  case centrali del king of the hill incorniciate, e la distanza di ogni re (*re a 2 case dal centro*); l'ottava
  traversa del racing kings colorata. Sotto la scacchiera, la variante, il suo risultato e perché è finita
  (*Three-check · 1-0 · il terzo scacco*), poi la regola. La scacchiera è piatta: niente 3D, niente barra di
  valutazione.
- **La notazione**: varianti, commenti, simboli e segni come negli scacchi; *Copia FEN* e *Copia PGN* scrivono la
  posizione e la partita come fa Lichess (il tag `Variant`, la riserva tra parentesi quadre, gli scacchi dati alla fine
  del FEN), e Ctrl+S salva la partita con la sua variante.
- **L'analisi**: la scheda Analisi della partita di una variante funziona quando un motore della sua libreria la gioca
  (A, o *Analizza*): le sue linee nella notazione della variante, i punteggi dal punto di vista del Bianco, la mossa
  migliore come freccia, un pezzo posato disegnato tenue sulla sua casa. Altrimenti la scheda dice come procurarsene
  uno, e propone Fairy-Stockfish come fa la pagina Gioca.
- **Cosa resta disattivato**, con il motivo sotto il cursore: le schede Albero, Riferimenti, Domande e Finali (l'albero,
  i nomi delle aperture, l'assistente e le tablebase conoscono solo gli scacchi), l'editor della posizione, la
  scacchiera libera, le partite tra motori della Scacchiera (*Gioca una partita…*), il resoconto della partita, la
  minaccia, le esportazioni, le lezioni e i video, la condivisione, gli studi e il cloud di Lichess, l'allenamento, e
  una scacchiera elettronica (non mostra né la riserva né le regole).

**Nei database**, un'importazione legge le partite di varianti di Lichess secondo le loro regole, e queste conservano
la loro variante. La colonna *Variante* della lista (*Colonne…*) la nomina, anche Chess960, e la scheda *Intestazioni*
del pannello di ricerca ha un filtro *Variante*: scacchi standard, Chess960 o una delle sette. Le ricerche che
rigiocano le mosse (una posizione, il materiale, uno schema, una manovra, una struttura), l'albero delle aperture, i
rapporti, i repertori e le novità sono di scacchi, e lasciano da parte le partite di varianti; i doppioni si cercano
tra partite della stessa variante. Un RookStudio di una versione precedente mostra le partite di varianti di un tale
database senza le loro mosse, e la sua *Verifica* le segnala come lette in modo diverso: lì, non usi mai *Tieni ciò che
si può leggere* su un tale database, né modifichi le intestazioni di quelle partite, perché ne svuoterebbe le mosse.

### Un torneo tutto suo
<!-- en: a-tournament-of-your-own 0a444703 -->

La parte **Un torneo** della pagina Gioca, tra *Contro un motore* e *Su Lichess*, gioca un torneo tutto suo: lei contro
un gruppo di motori e di Maia-3 a vari rating intorno al suo livello, le sue partite sulla Scacchiera una alla volta e
al suo ritmo, le loro tra loro giocate in background. Ctrl+K *Avvia un torneo tutto suo* apre la sua scheda nuova.

**La scheda nuova** propone tutto; *Avvia* (Invio) avvia il torneo, e subito la sua prima partita:

- **Nome**: *Torneo di dicembre*, l'`Event` delle partite.
- **Formula**: *girone all'italiana* (ogni giocatore incontra ciascun altro una volta, abbinati secondo le tabelle
  Berger della FIDE; con un numero dispari, ognuno riposa una volta, senza punto), *doppio girone all'italiana* (le
  partite di ritorno a colori invertiti), o *Sistema svizzero, 5 turni* (ogni turno abbinato in base ai risultati, i
  giocatori a pari punti tra loro, mai due volte la stessa coppia finché si può evitare; un giocatore senza avversario
  ha un riposo, un punto), con i suoi turni nel campo accanto.
- **I giocatori**: lei, al suo rating contro i motori (altrimenti al suo rating rapid di Lichess, altrimenti a 1500), e
  5 avversari proposti intorno a esso, da −150 a +150: motori impostati con il loro Elo e Maia-3 a un rating (una volta
  che è nel suo profilo), mescolati, il più debole per primo; un motore può comparire due volte, a due forze diverse. Il
  motore o Maia-3 di ogni riga e la sua forza si possono cambiare (il rating di Maia-3 a passi di 50, da 600 a 2600),
  *×* ne toglie uno, *+ Un avversario* ne aggiunge uno: almeno 3 giocatori, al massimo 12 (un girone all'italiana di 12
  le chiede già 11 partite). *Proponi di nuovo* propone di nuovo i partecipanti. Un motore senza `UCI_Elo` gioca a piena
  forza, e le sue partite contro di esso non contano.
- **Cadenza**: i chip della pagina Gioca, *Altro…* compreso (si veda [Cadenze](#cadenze)), per le sue partite; le loro
  tra loro si giocano a 1 + 1.
- **Le regole**: scacchi, Chess960 (una posizione iniziale per turno, a caso o per numero, la stessa per tutte le
  partite del turno), o una variante, che ogni avversario deve giocare (Maia-3 conosce solo gli scacchi), si veda
  [Varianti degli scacchi](#varianti-degli-scacchi).
- **Il conteggio**: *Conta le sue partite per il suo rating (senza aiuti, come nella pagina Gioca)*, con la spunta, ogni
  partita conta come una partita conteggiata della pagina Gioca, contro la forza dichiarata del suo avversario, Maia-3
  alla sua forza misurata contro i motori (si veda [Il suo rating contro i motori](#il-suo-rating-contro-i-motori)); senza
  spunta, le sue partite hanno gli aiuti della pagina Gioca. Le sue partite si giocano con le aperture proprie dei
  motori, senza handicap né obiettivo.

**Il torneo** ha poi la sua scheda nella parte, con un chip per ogni torneo (*Torneo di dicembre · turno 3 di 5*, e *+
Un nuovo torneo*):

- la sua formula, i giocatori, la cadenza, le regole, il turno e l'inizio; un torneo iniziato con Maia 1 dice una volta
  che i giocatori Maia del torneo ora giocano come Maia-3, agli stessi rating;
- **la prossima partita**: *Turno 3: tocca a lei, contro Maia-3 1600, con il Bianco* e *Gioca · Invio* (*Torna alla
  partita*, o *Riprendi* per una partita conservata); ciò che il turno aspetta (*le 2 altre partite del turno sono finite
  (0-1, ½-½); il turno 4 inizia dopo la sua*); se conta (*Conteggiata per il suo rating.*, o contro Maia-3 *Conteggiata per il suo rating: Maia-3 a
  1600 conta come 1360 contro i motori.*); le partite dei motori in
  corso;
- **la classifica**: posto, giocatore, forza, punti, partite, vittorie, patte e sconfitte, *SB*, e *BH* in uno svizzero:
  ordinati per punti, poi Sonneborn-Berger, poi gli scontri diretti tra i giocatori a pari punti; in uno svizzero, per
  punti, poi Buchholz, poi Sonneborn-Berger;
- **la tabella incrociata**: un clic su un risultato apre quella partita sulla Scacchiera; un clic sulla sua partita da
  giocare la gioca;
- **i turni**: ogni partita con il suo risultato, o *da giocare*, *in corso*, *in attesa*; i riposi, con o senza punto,
  le partite perse per rinuncia.

**Le sue partite** si giocano come qualsiasi partita contro un motore (si veda [La partita contro un
motore](#la-partita-contro-un-motore)), con la scheda che nomina il torneo e il turno. Alla fine, la scheda dice a che
punto è nel torneo (*Torneo di dicembre · dopo il turno 3: è 3º su 6, 2½ punti.*); *Prossima partita · Invio* gioca la
successiva quando il turno lo permette, *Il torneo ›* mostra la sua scheda; non c'è rivincita. Una partita che ferma
senza risultato attende di essere rigiocata dall'inizio.

**Le loro partite tra loro** si giocano in background mentre lei gioca le sue, a 1 + 1, dal ciclo di gioco proprio di
RookStudio: un thread ciascuna, al massimo 4 insieme, nel budget dei core (aspettano la loro volta quando non basta),
con le aperture proprie dei motori; Maia-3 gioca come fa l'avversario dal gioco umano, ma subito anziché nel suo tempo
di riflessione. Possono giocare in anticipo il turno successivo, i cui risultati compaiono quando quel turno inizia,
così che un turno sia pronto quando lei finisce il suo. Attendono mentre una delle sue partite si gioca su Lichess; una
partita interrotta per questo, o dalla chiusura di RookStudio, viene rigiocata dall'inizio. Un motore che non parte, si
ferma o gioca una mossa illegale perde la sua partita, come uno che non è più nella sua libreria; la riga del turno lo
dice.

**Al suo ritmo**: il torneo attende tra le sue partite tutto il tempo necessario, e chiudere RookStudio durante la sua
partita la conserva, come per qualsiasi partita. *In corso* della pagina Home dice a che punto è ciascuno (*Torneo di
dicembre · turno 3: tocca a lei, contro Maia-3 1600*), con Invio che porta lì. Più tornei possono attendere; si gioca
una partita alla volta. Ctrl+K ha *Gioca la sua partita di «Torneo di dicembre»: turno 3*.

**Rinunciare**: *Rinuncia al torneo…* (Ctrl+K *Rinuncia a «…»…*) mostra prima cosa fa: le sue partite restanti perse,
segnate *per rinuncia* nel torneo e in nessuno dei suoi database, non conteggiate per il suo rating; le partite dei
motori non ancora giocate, e i turni non ancora abbinati, mai giocati; la classifica che ne risulta. *Rinuncia · Invio*
chiude lì il torneo, *Continua a giocare · Esc* torna indietro. La sua partita sulla Scacchiera va prima finita o
abbandonata.

**Cosa viene conservato**: ogni partita in *Le mie partite contro i motori*, con `Event` (il nome del torneo), `Round`,
`WhiteElo` e `BlackElo` (il suo rating prima della partita quando ne ha uno, la forza dichiarata dell'avversario,
nessuna a piena forza), la sua `Variant` e la sua cadenza; il torneo nella cartella `play/tournaments` del profilo,
riletto al prossimo avvio. Un file che non si può leggere viene messo da parte (`.unreadable`), e la parte lo dice.

### Su Lichess
<!-- en: on-lichess 37d530b3 -->

La parte **Su Lichess** della pagina Gioca gioca le sue partite Lichess da RookStudio, tramite la Board API di Lichess,
che è fatta per le persone. Ha due metà, *Partite*, descritta qui, e *Tornei* (si veda [Arene e tornei
svizzeri](#arene-e-tornei-svizzeri)); riappare quella mostrata per ultima. Richiede il suo account collegato (si veda
[Collegare il suo account](#collegare-il-suo-account)); la prima volta, Lichess chiede un permesso in più, *Giocare le sue
partite* (`board:play`): *Autorizza su Lichess…* (Invio) apre la pagina di Lichess, nel frattempo il suo account resta
collegato, e il token che sostituisce viene revocato. RookStudio non gioca mai una mossa che non ha giocato lei. Cosa
esce dalla macchina: le sue ricerche e sfide, le sue mosse, i suoi messaggi in chat, patte e abbandoni, con il token del
suo account; le scelte sono conservate nel file `play/lichess.json` del profilo.

- **Cerca una partita**: rapida (10+0, 10+5, 15+10), classica (30+0, 30+20) o per corrispondenza (da 1 a 14 giorni per
  mossa), classificata o no, contro avversari di qualsiasi rating o di un rating vicino al suo a quella cadenza (±).
  Lichess riserva blitz e bullet al suo sito: un programma non li cerca, e il blitz resta possibile come sfida diretta.
  *Cerca un avversario* (Invio) mette la ricerca nella lobby di Lichess una volta aperto il flusso di eventi di
  Lichess, come chiede Lichess, così che l'inizio della partita non venga perso. Una ricerca in diretta vive finché
  RookStudio la tiene aperta: Esc la ritira, e così chiudere RookStudio; la partita trovata si apre nella pagina
  Scacchiera. Una ricerca per corrispondenza resta nella lobby finché qualcuno non la accetta (l'API non può ritirarla;
  la lobby di lichess.org sì), e la sua partita arriva tra le sue partite in corso.
- **Sfida un giocatore**: il suo nome, l'orologio (3+2, 5+3, 10+5, 15+10, 3 giorni, o *altro…*: minuti e secondi
  aggiunti per mossa, o giorni per mossa; almeno tre minuti, con l'incremento contato quaranta volte, perché la Board
  API non gioca il bullet), classificata o no, il suo colore. Una sfida in diretta aspetta la risposta finché resta
  (Esc, o *Ritirala*). Rifiutata, viene indicato il motivo di Lichess (*troppo veloce*) con altre cadenze a un clic (più
  lente dopo «troppo veloce»); accettata, la partita si apre nella pagina Scacchiera.
- **Una sfida ricevuta** arriva in cima alla parte (*Accetta* · Invio, *Rifiuta ▾* con i motivi di Lichess: *Non ora*,
  *Più tardi*, *Troppo veloce per me*, *Troppo lenta per me*, *Solo amichevoli*, *Solo classificate*), nella pagina Home
  sotto *In corso*, e in un avviso nell'angolo della finestra ovunque lei sia, con un suono quando i suoni sono attivi;
  *Più tardi* mette da parte l'avviso. Durante una partita in diretta, aspetta la fine della partita. Una partita che la
  Board API non può giocare (bullet, una variante diversa da Chess960) si gioca su lichess.org.
- **Le sue partite in corso**: prima quelle in cui tocca a lei, con il tempo rimasto per muovere; un clic ne apre una
  nella pagina Scacchiera, dove si gioca la sua mossa.

Il flusso di eventi è quello del [Fair play](#fair-play): Lichess ne apre uno per token, e comunica l'inizio e la fine
delle partite, le sfide ricevute e la sorte di quelle che ha inviato.

### Una partita su Lichess
<!-- en: a-game-on-lichess 15ac0e49 -->

La partita si gioca nella pagina Scacchiera, in una vista per lo studio: la scacchiera girata dal suo lato, i rating e
gli orologi dei giocatori nelle loro strisce, e sopra la colonna la scheda della partita: cos'è (*Classificata · Rapida
10+5 contro …*), a chi tocca, *Proponi patta*, *Abbandona…* (Invio, o un secondo clic, entro pochi secondi), *Chiedi di
ritirare la mossa*, *Annulla partita* (prima che entrambi i lati abbiano mosso), *Chat* (la chat dei giocatori), *Apri
su lichess.org*.

- In diretta, le sue mosse partono appena giocate, sulla scacchiera o digitate (la prima lettera di una mossa apre il
  campo, Invio la gioca). Una mossa fatta durante il turno dell'avversario aspetta che tocchi a lei (una freccia
  tratteggiata), e viene giocata allora se è legale; Esc la ritira. Prima della sua prima mossa, la scheda conta alla
  rovescia il tempo che Lichess concede prima di annullare la partita.
- Per corrispondenza, una mossa aspetta la sua conferma (*La sua mossa: 10.g4 · non ancora inviata*, una freccia sulla
  scacchiera): *Invia* (Invio), o *Ritirala* (Esc). La scheda elenca le sue altre partite per corrispondenza, a un clic.
- La proposta di patta o la richiesta di ritirare la mossa del suo avversario arriva nella scheda con *Accetta* e
  *Rifiuta*; la sua aspetta la risposta dell'avversario. Se il suo avversario lascia la partita, la scheda conta alla rovescia
  finché Lichess non le permette di rivendicare la vittoria (*Rivendica la vittoria*, *Rivendica la patta*).
- **Gli aiuti**: vale il blocco del [Fair play](#fair-play), come per qualsiasi sua partita. In diretta, ogni aiuto è
  bloccato su ogni posizione: le schede Analisi, Albero, Riferimenti e Domande, l'analisi, la minaccia, le tablebase, il
  cloud e l'assistente. Per corrispondenza, il motore, il cloud, le tablebase e l'assistente sono bloccati sulla
  partita; l'albero dei suoi database e i suoi libri restano aperti, perché lì Lichess permette un libro.
- **Un'interruzione**: la scheda lo dice (*il suo orologio corre su Lichess*) e riprova da sola, dopo 1, 2, 3, poi ogni
  5 secondi; l'intera partita torna con la connessione, anche la chat. Una mossa giocata nel frattempo non parte:
  la rigiochi una volta tornata la connessione. *Apri la partita su lichess.org* resta a portata di mano.
- **Chiudere RookStudio** durante una partita in diretta chiede prima (*Resta* · Esc, *Chiudi comunque*): la partita
  continua su Lichess, con il suo orologio che corre. Al prossimo avvio, una partita ancora in corso torna nella pagina
  Scacchiera, e la pagina Home la mostra per prima. Un'altra partita aperta sulla scacchiera nel frattempo lascia
  proseguire la sua: *Torna alla partita* la riporta.
- Alla fine, la scheda dice come è finita la partita e cosa ha fatto al suo rating; la partita entra nel suo database
  Lichess, con l'analisi di Lichess quando c'è, e il suo resoconto a un clic, come le sue altre partite finite (si veda
  [Le sue partite finite](#le-sue-partite-finite)). *Un'altra partita* cerca di nuovo con lo stesso orologio.

### Arene e tornei svizzeri
<!-- en: arenas-and-swiss-tournaments 042061fe -->

La metà *Tornei* della parte **Su Lichess** della pagina Gioca si iscrive a un'arena di Lichess, o a un torneo svizzero
di una delle sue squadre, e ne gioca le partite da RookStudio. Ci porta anche la scheda *Tornei Lichess* della pagina
Lichess, con *Partecipa* sulla riga di un'arena (si veda [Tornei Lichess](#tornei-lichess)).

- **Cosa permette Lichess.** La sua Board API gioca solo partite rapide, classiche e per corrispondenza, mai blitz o
  bullet in un torneo: quelle arene si seguono nel mosaico e si giocano su lichess.org, e la loro riga lo dice, con il
  link. La parte elenca le arene rapide e classiche che può giocare.
- **La prima volta**, Lichess chiede un permesso in più, `tournament:write` (per iscriversi a un torneo, mettersi in
  pausa e lasciarlo); `board:play`, per giocare, è già concesso. *Autorizza su Lichess…* (Invio) apre la pagina di
  Lichess; nel frattempo il suo account resta collegato, e il token che sostituisce viene revocato.
- **Iscriversi a un'arena**: le sue condizioni come le giudica Lichess, ciascuna con i suoi numeri (*Almeno 20 partite
  con rating, cadenza Rapida (lei: 312)*), con una condizione mancante segnalata prima di iscriversi; le sue regole, una
  riga ciascuna, e *Le regole complete su lichess.org*; *Partecipa* (Invio). Un rifiuto viene indicato con le parole di
  Lichess: per un'arena riservata ai membri di una squadra, *Apri la squadra su lichess.org*, perché RookStudio non
  gestisce le squadre.
- **In attesa di una partita**: Lichess abbina un giocatore lontano dalla pagina dell'arena solo per un minuto, quindi
  RookStudio la iscrive di nuovo ogni minuto mentre aspetta; chiuso, non lo fa più, e non viene più abbinato, mentre i
  suoi punti restano. La prossima partita si apre da sola nella pagina Scacchiera.
- **La riga dell'arena**, sopra la parte e sopra la scheda della partita: la sua posizione su tanti giocatori, i suoi
  punti, la serie (*la prossima vittoria conta doppio*), il tempo rimasto, e *Pausa* (Alt+P), che la fa uscire dopo la
  partita in corso, mentre i suoi punti restano; *Torna nell'arena* (Alt+P) la iscrive di nuovo. La pagina dell'arena
  viene chiesta ogni 15 secondi; dopo un 429 (troppe richieste), la sua classifica aspetta un minuto e lo dice, mentre
  le sue partite continuano.
- **Giocare**: come qualsiasi partita su Lichess (si veda [Una partita su Lichess](#una-partita-su-lichess)), con
  *Berserk* dove l'arena lo permette, solo prima della sua prima mossa (metà del suo tempo, un punto in più se vince);
  Lichess non permette di ritirare una mossa in una partita di torneo, né di annullarla. Una partita di torneo in cui
  non gioca in tempo la prima mossa è persa, non annullata, e la scheda lo dice. Sotto la scheda, la partita
  precedente alla sua fine: *Vinta in 34 mosse · +2 punti · inizia la serie*.
- **Gli aiuti** restano bloccati mentre è nell'arena una volta iniziata, anche tra due partite, perché la successiva
  arriva in pochi secondi: il motore, l'albero, il cloud, le tablebase, l'assistente e i rapporti (il dossier di un
  giocatore, un rapporto sull'apertura, una tabella incrociata). *Pausa* li restituisce (si veda [Fair play](#fair-play)).
- **La fine**: la sua posizione e i suoi punti; ogni partita è in *Lichess · il suo nome*, come le sue partite
  finite (si veda [Le sue partite finite](#le-sue-partite-finite)), con il loro resoconto proposto allora: *Analizza
  l'ultima partita*, *Le sue partite nella lista*. Chiudere RookStudio durante un'arena chiede prima: *Metti in pausa e
  chiudi*, o *Resta* (Esc).
- **Un torneo svizzero**, per i membri della sua squadra: il suo turno su tanti, la classifica dopo il suo ultimo turno
  (punti, spareggio, performance), le sue partite turno per turno, e l'ora del turno successivo. Due minuti prima, un
  avviso nell'angolo della finestra lo dice ovunque lei sia; la sua partita si apre da sola nella pagina Scacchiera, e una
  partita in cui non gioca in tempo la prima mossa è persa. *Le sue partite nel mosaico* mostra le partite del turno
  dei suoi primi otto. Una volta finito, *Conservalo in un database…* prende le sue partite, ciascuna con il suo turno,
  e la sua classifica (il suo file TRF) in *Tornei Lichess* o in un altro suo database: la tabella incrociata del
  database poi la legge, riposi e ingressi in ritardo compresi (si veda [Tornei e tabelle
  incrociate](#tornei-e-tabelle-incrociate)), a un clic con *Apri la sua tabella incrociata*.

Cosa esce dalla macchina: per seguire, il torneo chiesto e le sue partite, senza account; per partecipare, con il suo
token, l'iscrizione, la pausa e le sue mosse. Una richiesta alla volta, un minuto dopo un 429. Ctrl+K ha *Gioca un'arena
o un torneo svizzero su Lichess*, *Partecipa all'arena: …*, *Pausa nell'arena*, *Torna all'arena*, *Berserk* e
*Conserva lo svizzero in un database…*.

## La pagina Lichess
<!-- en: the-lichess-page 0c6f9833 -->

Qui tutto è facoltativo: RookStudio funziona senza account e senza Internet, e ciò che va a Lichess viene indicato dove
lo decide. La sua colonna di destra raccoglie i servizi: le trasmissioni, i tornei di Lichess, Lichess TV, i giocatori
seguiti, le valutazioni conservate offline, *I suoi motori su lichess.org* quando uno dei suoi motori è offerto alla
scacchiera di analisi di lichess.org (si veda [Il suo motore su lichess.org](#il-suo-motore-su-lichessorg)), e ciò che
l'analisi può chiedere online.

### Collegare il suo account
<!-- en: linking-your-account 8b1bc649 -->

*Collega l'account…* apre lichess.org nel browser, dove autorizza RookStudio senza dargli una password. Lichess rimanda
il browser a 127.0.0.1, su una porta che solo RookStudio ascolta durante il collegamento; senza risposta entro 5
minuti, il collegamento si interrompe da solo. Quando non si apre nessun browser, compare l'indirizzo, da incollare in
un browser di questa macchina.

Una volta collegato, la scheda dà il nome dell'account e quando scade il suo token (un anno dopo; *Rinnova…* un mese
prima). RookStudio legge solo il suo nome e i dati pubblici, e chiede di più quando una funzione ne ha bisogno: leggere
le trasmissioni, per esempio. Il token è conservato nel suo profilo, leggibile solo da lei; *Scollega* lo revoca su
Lichess e lo elimina qui, e i suoi database restano. Un account collegato porta l'esploratore delle aperture di Lichess
nella scheda Albero (i maestri, tutti i giocatori, un giocatore), e le sue partite sincronizzate più in fretta, anche
quelle private.

### Le partite di un giocatore
<!-- en: a-players-games 3d841cf1 -->

*Le partite di un giocatore* importa le partite pubbliche di un giocatore di Lichess, lei o un altro, in un database
(*Lichess · nome*), anche senza account: *Importa*, poi *Sincronizza* per le partite giocate da allora. Le partite
arrivano a blocchi, prima le più vecchie, e ciò che è stato ricevuto resta se annulla. *Cosa viene chiesto*: le cadenze
(tutte; blitz, rapide e classiche; classiche e per corrispondenza), da quando (la prima partita, un anno fa, una data),
solo scacchi standard e Chess960. Le partite mantengono il loro link a lichess.org, gli orologi e le valutazioni di
Lichess. *Conta le nuove partite quando si apre la pagina Home* interroga Lichess al massimo una volta all'ora, con il
nome del giocatore.

### I suoi studi Lichess
<!-- en: your-lichess-studies 11bcbad8 -->

*I suoi studi*, nella pagina Lichess, elenca gli studi del suo account collegato, prima quelli modificati più di
recente. La prima volta che si apre la scheda, RookStudio chiede a Lichess il permesso di leggere i suoi studi
(*Autorizza su Lichess…*): con esso vengono elencati anche i suoi studi privati e non in elenco; *Senza permesso*,
solo quelli pubblici. L'elenco di Lichess dà il nome di ogni studio e quando è cambiato l'ultima volta; i suoi capitoli
compaiono una volta letto, e la sua visibilità per gli studi creati da RookStudio. Lo studio di un altro arriva tramite
il suo link (si veda [Link di Lichess](#link-di-lichess)).

Un clic su uno studio lo legge la prima volta: i suoi capitoli compaiono, e restano nel suo profilo, anche offline.
*Apri un capitolo sulla Scacchiera* (o un doppio clic su di esso) lo apre, visto dal lato da cui lo mostra Lichess.
*Importa in un database* mette ogni capitolo in un database come partita: *Studi Lichess*, creato se manca, o un altro
scelto accanto. Se lo rifà, o con *Rileggi* una volta importato, vengono sostituiti solo i capitoli cambiati nel
frattempo e aggiunti quelli nuovi; una partita che ha eliminato lì resta eliminata. *Rendilo uno studio di teoria*
mostra i suoi commenti nella scheda Albero, riletti con lo studio (si veda [Studi di teoria](#studi-di-teoria)); uno
studio mai letto viene letto prima.

*Seguilo*: quando si apre la pagina Lichess (al massimo ogni cinque minuti), RookStudio chiede a Lichess se ogni studio
seguito è cambiato, una richiesta ciascuno, senza scaricarlo. Uno studio cambiato lo dice, nella scheda e sulla sua
riga quando la scheda è chiusa, con *Rileggi*: prima non viene scaricato niente. Dopo una lettura, vengono segnati i
capitoli cambiati rispetto alla lettura precedente.

**Dalla Scacchiera**, *lichess.org…* › *In uno studio Lichess…* apre accanto alla scacchiera una scheda che invia la
partita in uno dei suoi studi (uno pieno, a 64 capitoli, non viene proposto) o in uno nuovo, di cui lì si scelgono il
nome e la visibilità: privato, non in elenco o pubblico, privato all'inizio. Il nome del capitolo, il lato da cui è
visto e se vanno anche i commenti dell'assistente (come semplici commenti dopo quelli della mossa) si scelgono nella
stessa scheda; Invio invia, Esc la lascia. Ciò che va è la partita in PGN: le sue intestazioni, le mosse e le varianti,
i suoi commenti e simboli, le frecce e le case, gli orologi; i dati dei motori, le valutazioni e qualsiasi altra cosa
sua restano qui. Il primo invio chiede a Lichess il permesso di scrivere nei suoi studi. Una volta inviata, *Aprilo su
lichess.org* o *Copia il suo link*.

In seguito, la striscia sopra le mosse dice *Inviata a Lichess · 2 modifiche da allora*, con *Invia le modifiche*: le
mosse, le varianti e le note del capitolo vengono sostituite su Lichess da quelle della partita, anche i suoi tag
quando sono cambiati. Niente parte da solo. Un capitolo aperto dai suoi studi dice *Dal suo studio Lichess*, e invia
le sue modifiche allo stesso modo.

Limiti di Lichess: 64 capitoli per studio, 30 nuovi studi al giorno.

### Trasmissioni ufficiali
<!-- en: official-broadcasts 9c582d92 -->

Le trasmissioni ufficiali in diretta, prima le più note (*Tutte le trasmissioni in diretta* per le altre), e le
prossime. *Segui* apre un turno in un mosaico nella pagina Lichess: la scheda di ogni partita con i nomi, gli orologi,
l'ultima mossa, la barra di valutazione, e il punteggio e la linea del motore scelto in *Analizzate da*; a destra, la
partita scelta con le sue ultime mosse, *Segui sulla scacchiera* e *Copia il PGN*, poi il turno. Le partite vengono
analizzate sulla sua macchina, con il suo motore, tante insieme quante lo permettono i core lasciati liberi dai tornei,
prima la partita scelta, e solo mentre il mosaico è visibile. Sulla scacchiera la partita avanza a ogni mossa ricevuta;
tornare indietro per analizzarla la lascia avanzare dietro le quinte, e *Torna alla diretta* la riporta al punto
attuale; *Torna al mosaico* (Esc) riporta al turno.

Lichess permette di seguire quattro turni contemporaneamente senza account, otto con un account. Da agosto 2026 rallenta
molto una trasmissione seguita senza un account autorizzato a leggere le trasmissioni: la prima volta, RookStudio chiede
quel permesso (*Autorizza su Lichess…*, o *Segui senza*). Un turno le cui partite sono tutte finite va nel database
*Trasmissioni*.

### Ancora sulle trasmissioni
<!-- en: more-of-a-broadcast 3d035f0f -->

A destra del mosaico di una trasmissione, sotto il turno, **la classifica**: il posto, il titolo, l'Elo e i punti di
ogni giocatore come li danno gli organizzatori (la federazione, la squadra, la performance e la variazione Elo passando
il mouse), i primi dodici o tutti; per un evento a squadre, prima le squadre, per punti squadra e poi per punti
individuali. Lichess la dà senza account; viene richiesta di nuovo ogni due minuti mentre il mosaico è visibile.

*Tutto il torneo*, accanto al nome di un turno, segue tutti i turni in corso del torneo, e ogni turno successivo appena
inizia: il mosaico mostra il turno in diretta, e **I turni** sopra di esso ne mostra un altro (un clic su quello in
diretta segue di nuovo i successivi). Ogni turno va nel database *Trasmissioni* quando finisce. *Tabella incrociata*,
accanto alla classifica, mostra la tabella incrociata dei turni seguiti al posto delle scacchiere (si veda [Tornei e tabelle
incrociate](#tornei-e-tabelle-incrociate)).

**Cerca tra le trasmissioni**, in cima alle trasmissioni ufficiali, cerca una trasmissione recente per nome: Lichess
risponde solo a un account autorizzato a leggere le trasmissioni, permesso chiesto la prima volta. *Torna alla lista*
mostra di nuovo le trasmissioni in corso.

### Link di Lichess
<!-- en: lichess-links c975cfa4 -->

Un indirizzo di Lichess incollato con Ctrl+V nella pagina Scacchiera o nella pagina Database viene riconosciuto senza
chiedere niente a Lichess: una partita (`lichess.org/abcd1234`, con `/white`, `/black` o una mossa dopo `#`), uno
studio o uno dei suoi capitoli, un turno o un torneo di una trasmissione, un'arena, un torneo svizzero, un giocatore
(`lichess.org/@/name`) o i suoi preferiti. Un indirizzo che RookStudio non conosce viene segnalato, e non viene chiesto
niente.

Una scheda dice poi cos'è, dove vanno le sue partite e cosa viene chiesto a Lichess; Invio esegue, Esc la lascia:

- una partita o un capitolo si apre sulla scacchiera, dal lato e alla mossa che mostra l'indirizzo, o va in un
  database;
- uno studio, una trasmissione, un'arena, un torneo svizzero o i suoi preferiti entrano in un database in background,
  con le partite contate man mano che arrivano, e *Annulla*; poi *Apri il database*;
- un turno in corso si può invece seguire in diretta (si veda [Trasmissioni ufficiali](#trasmissioni-ufficiali));
- le partite di un giocatore vanno nel suo database, tramite [la sua sincronizzazione](#le-partite-di-un-giocatore).

Il database proposto è quello scelto nella pagina Database quando il link è stato incollato lì, altrimenti *Partite
Lichess*, *Studi Lichess*, *Trasmissioni*, *Tornei Lichess* o *Preferiti Lichess*, creato se manca; se ne può scegliere
un altro. Una partita viene chiesta tramite il suo id, senza account; uno studio privato con il suo token; le
trasmissioni con un account autorizzato a leggerle, permesso chiesto una volta, come per seguire un turno; i suoi
preferiti richiedono un account collegato.

### Fair play
<!-- en: fair-play 49031bc3 -->

Lichess vieta qualsiasi aiuto durante una partita. Con il suo account collegato, RookStudio rispetta questa regola
ovunque lei giochi, nel browser o su un telefono:

- finché dura una delle sue partite in diretta, la pagina Scacchiera blocca le schede Analisi, Albero, Riferimenti e
  Domande, e né il motore, né la minaccia, né le tablebase, né il cloud, né l'assistente guardano alcuna posizione; le
  scacchiere non mostrano né le frecce dell'analisi né la sua valutazione, comprese quelle della ricerca interrotta dal
  blocco. Un resoconto in corso si ferma, e i passaggi già fatti vengono conservati. I tornei tra motori continuano,
  senza analisi sulla loro Scacchiera. Tutto torna da solo quando la partita finisce.
- una partita per corrispondenza blocca il motore, il cloud, le tablebase e l'assistente sulla partita sulla
  scacchiera che passa per la sua posizione, dalla prima mossa a ciò che la segue, compresa una posizione di quella
  partita mostrata da una variante; lì Lichess permette un libro e un database, quindi l'albero dei suoi database e le
  loro partite di riferimento restano aperti. Prima della sua prima mossa, blocca solo la posizione iniziale: ogni
  partita vi passa. Su qualsiasi altra partita, tutto funziona.
- mentre è in un'arena da RookStudio, ogni aiuto resta bloccato anche tra due partite, e con essi i rapporti, fino a
  *Pausa* (Alt+P) o alla fine dell'arena (si veda [Arene e tornei svizzeri](#arene-e-tornei-svizzeri)).

Le sue partite per corrispondenza su chess.com bloccano gli stessi aiuti una volta che la pagina Home le mostra; le
partite in diretta di quel sito non vengono segnalate a RookStudio (si veda [Le sue partite in corso su
chess.com](#le-sue-partite-in-corso-su-chesscom)).

Un banner nella pagina Scacchiera dice quale partita blocca cosa. La scheda Lichess della pagina Home elenca le sue
partite in corso, prima quelle in cui tocca a lei, ciascuna con il suo orologio o il tempo rimasto per muovere, e *Apri
su lichess.org*, o *Sulla Scacchiera* una volta che RookStudio può giocare le sue partite (si veda [Una partita su
Lichess](#una-partita-su-lichess)). Le partite del suo bot Lichess non sono giocate da lei e non bloccano niente; durante
una sua partita in diretta, la ricerca del bot non viene mostrata (si veda [Un bot Lichess](#un-bot-lichess)). Lichess TV
non mostra mai le sue partite, nemmeno in evidenza, e i motori del mosaico restano a riposo durante la sua partita in
diretta (si veda [Lichess TV](#lichess-tv)). Il suo motore offerto alla scacchiera di analisi di lichess.org si mette in
pausa durante la sua partita in diretta, e non analizza mai le posizioni delle sue partite per corrispondenza (si veda [Il
suo motore su lichess.org](#il-suo-motore-su-lichessorg)).

Le sue partite in corso vengono chieste con il token del suo account quando compare la pagina Home, ogni mezzo minuto
finché dura una partita in diretta e ogni dieci minuti finché dura una partita per corrispondenza. La pagina Lichess
propone una volta di sapere invece quando iniziano e finiscono, mentre RookStudio è aperto: un permesso in più, leggere
le sue sfide; il permesso di giocare le sue partite (si veda [Su Lichess](#su-lichess)) le ascolta tramite lo stesso
flusso. RookStudio legge le mosse solo delle partite che lei gioca da esso, e gioca solo le mosse che gioca lei. Senza
nessuno dei due permessi, il blocco arriva quando compare la pagina Home.

### Le sue partite finite
<!-- en: your-finished-games 3109239c -->

Quando una delle sue partite finisce, RookStudio la porta in *Lichess · suo nome*, un database creato se manca, con i
suoi orologi, la sua apertura e, quando ha chiesto a Lichess di analizzarla, le valutazioni di Lichess. Un banner
nella pagina Scacchiera, e una riga nella pagina Home, dicono come è finita; *Esaminala* (Invio) chiede di nuovo a
Lichess la sua analisi, che nel frattempo può essere stata chiesta, apre la partita e ne avvia il resoconto. *Non ora*
(Esc) mette da parte il banner.

L'analisi di Lichess compare allora accanto a quella del suo motore: la curva di Lichess sul grafico, e la precisione secondo
ciascuna analisi sotto i numeri dei due lati nella scheda Resoconto, con la stessa formula per entrambe. *Esamina subito
le mie partite finite* della pagina Lichess avvia il resoconto da solo, a meno che la Scacchiera non contenga una
partita con modifiche non salvate o un lavoro in corso; in quel caso lo propone il banner. Le partite di un'arena
arrivano allo stesso modo, con il loro resoconto proposto alla fine dell'arena.

### Giocatori seguiti
<!-- en: followed-players 9a60f4cb -->

La scheda *Giocatori seguiti* della pagina Lichess elenca i giocatori che il suo account segue su Lichess e quelli che
aggiunge per nome, ciascuno con un punto: rosso mentre gioca, con la cadenza della partita, verde quando è online. Il
loro stato viene chiesto ogni quindici secondi mentre la scheda o il loro mosaico sono visibili, senza account.

*Le loro partite nel mosaico* mostra le partite che stanno giocando nel mosaico delle trasmissioni, ciascuna analizzata
dal suo motore, otto al massimo, quante Lichess ne permette a un indirizzo, contando con esse i turni che segue e le
partite di Lichess TV; Lichess mostra le loro mosse con tre mosse di ritardo, a chiunque. Una partita che finisce resta
con il suo risultato finché un'altra non ne prende il posto. Leggere chi segue il suo account richiede un permesso in
più, chiesto la prima volta; *Senza permesso*, vengono seguiti i giocatori aggiunti per nome. Il suo account e le sue
partite non compaiono mai lì.

### Lichess TV
<!-- en: lichess-tv 820042bb -->

La scheda *Lichess TV* della pagina Lichess elenca i canali degli scacchi standard: *I più forti*, *Bullet*, *Blitz*,
*Rapida*, *Classica*, *UltraBullet*, *Bot* e *Computer* (giocatori contro l'IA di Lichess); i canali delle varianti non
vengono mostrati. Ognuno dà la partita che Lichess vi mette in evidenza, i suoi due giocatori con i loro rating, e la
sua cadenza. L'elenco viene riletto quando compare la scheda, al massimo una volta ogni 30 secondi.

*Il mosaico* mostra le partite in corso del canale nel mosaico delle trasmissioni, la sua terza fonte: la riga in alto
passa dall'una all'altra (*Trasmissioni*, *Giocatori seguiti*, *Lichess TV*, *Tornei Lichess*), e i canali sono dei
chip sotto di essa.
Gli stessi riquadri, un suo motore per ogni partita, la partita scelta a destra con *Segui sulla scacchiera*. Lichess
elenca fino a 30 partite per canale, e permette a un indirizzo di seguire 8 partite alla volta, contando con esse i
turni che segue (uno ciascuno) e le partite dei giocatori seguiti: il mosaico mostra ciò che resta, prima la partita in
evidenza. Una partita finita mostra il suo risultato per qualche secondo, poi lascia il posto a un'altra del canale.
Lichess mostra le mosse con tre mosse di ritardo a chiunque guardi, e il mosaico lo dice.

*La Scacchiera* (o un doppio clic su un riquadro) apre la partita sulla Scacchiera, che la segue; la scheda sopra la sua
colonna dice cos'è: *Lichess TV · Blitz · la partita in evidenza, 3+0*. Quando finisce, la Scacchiera passa da sola alla
prossima partita in evidenza del canale, e la partita lasciata resta a un Ctrl+Tab di distanza; *Resta su questa
partita* tiene la scacchiera su di essa. *Conserva questa partita…* la mette, alla fine, in un database a sua scelta:
*Lichess TV*, creato se manca, o un altro dei suoi; fino ad allora aspetta nel suo profilo, anche se RookStudio si
chiude. *Torna al mosaico* (Esc) riporta al mosaico del canale.

Nella pagina Motori, la scheda di un motore ha *Lichess TV: Bot, Computer*: i migliori bot di Lichess, o giocatori
contro la sua IA, nel mosaico, con quel motore che analizza ogni partita.

Le sue partite non compaiono mai, nemmeno in evidenza: quelle del suo account collegato e del suo bot Lichess (si veda [Un
bot Lichess](#un-bot-lichess)). Finché dura una delle sue partite in diretta, i motori del mosaico restano a riposo
(si veda [Fair play](#fair-play)). Cosa esce dalla macchina: il canale chiesto e le partite seguite, senza account; niente
viene conservato da solo. Ctrl+K ha *Lichess TV*, ogni canale nel mosaico (e sulla Scacchiera una volta letta la
scheda), e, per la partita della Scacchiera, restarci o passare alla prossima partita del canale, conservarla, e tornare
al mosaico.

### Tornei Lichess
<!-- en: lichess-tournaments fe42cfa6 -->

La scheda *Tornei Lichess* della pagina Lichess elenca le arene di Lichess in corso e in arrivo, lette senza account:
*Rapida*, *Classica* o *Tutte*, ogni riga con il suo nome, la sua cadenza, quando (*mancano 38 min*, *tra 40 min*), i
suoi giocatori, *Segui*, e *Partecipa* o il motivo per cui non si può: *Blitz: su lichess.org* (un clic lo apre),
*condizione non soddisfatta* (sotto il mouse, quale, con i suoi numeri). Le arene delle varianti non sono mostrate;
l'elenco viene riletto quando compare la scheda, al massimo una volta al minuto.

*I tornei svizzeri delle sue squadre*, sotto, elenca quelli delle squadre di cui fa parte: leggere le sue squadre
richiede un permesso in più, `team:read`, chiesto una volta sola (*Leggi le mie squadre…*). Ogni riga indica i suoi
turni, la sua cadenza, quando, i suoi giocatori, e *Partecipa*; *Segui* mentre è in corso; *Conservalo in un
database…* una volta finito.

*Segui* mostra il torneo nel mosaico delle trasmissioni, la sua quarta fonte accanto a *Trasmissioni*, *Giocatori
seguiti* e *Lichess TV*: le partite in corso dei suoi primi otto, come le dà il torneo, con una partita finita che lascia
il posto alla successiva; Lichess mostra le loro mosse con tre mosse di ritardo, e permette a un indirizzo di seguire
otto partite alla volta, contando con esse i turni e i giocatori che segue; ciascuna analizzata dal suo motore, come fa
il mosaico. A destra, la sua classifica, chiesta ogni 15 secondi: il posto di ogni giocatore, il rating, il foglio (i
punti di ogni partita, la più recente per ultima come su lichess.org, i punti raddoppiati di una serie in arancione) e
il punteggio; quella di uno svizzero dopo il suo ultimo turno. Un clic sceglie una partita, un doppio clic la apre nella
pagina Scacchiera; la sua partita non compare mai. Uno svizzero non elenca le sue partite in corso: vengono trovate per
giocatore, quelle dei suoi primi otto, a ogni turno. Senza account; niente viene conservato da solo. Ctrl+K ha *Tornei
Lichess: arene e tornei svizzeri*, *Segui l'arena: …* (una volta che la scheda ha letto l'elenco) e il torneo seguito
nel mosaico.

### Preparare una partita
<!-- en: preparing-a-game e92b6c53 -->

La scheda *Prepara una partita contro* della pagina Lichess prende un nome Lichess e apre il suo dossier (si veda [Il
dossier di un giocatore](#il-dossier-di-un-giocatore)) con la sua fonte Lichess spuntata. Le partite dell'avversario
nell'ultimo anno, blitz, rapide e classiche, entrano in un database a parte, *Lichess · nome*, sincronizzato di nuovo
la volta successiva, e il suo profilo pubblico ne dà il livello. Il dossier mostra poi cosa gioca online accanto a ciò
che i suoi database hanno di lui (il giocatore di cui è l'account Lichess, una volta collegato), le partite giocate da lei
contro di lui (con il suo account collegato), e le linee che gioca spesso a cui i suoi repertori non rispondono, su
entrambe le fonti, prima le più frequenti; un clic su una di esse la apre sulla Scacchiera, con la scheda Albero sulle sue
partite. A Lichess vanno solo il suo nome e quei filtri. Mentre una sua partita contro di lui si gioca su Lichess, il
dossier non mostra niente di lui.

Per un avversario che gioca su chess.com, scriva il suo nome in *Prepara una partita contro* della scheda chess.com
della pagina Home (c'è una volta dato il proprio nome, si veda [I suoi rating chess.com](#i-suoi-rating-chesscom)),
oppure dopo Ctrl+K, *Prepara una partita contro un giocatore di chess.com…*. Le partite dell'avversario negli ultimi
dodici mesi arrivano un mese alla volta in *chess.com · nome*, senza bullet né varianti; *Annulla* conserva quelle
arrivate; la volta successiva si chiedono solo i mesi mancanti e il più recente. Contano anche le partite chess.com
giocate da lei contro di lui, ciascuna una volta. A chess.com va solo il nome dell'avversario, con le richieste dei suoi
mesi e dei suoi rating. Mentre lei gioca lì contro di lui per corrispondenza, il suo dossier è bloccato e non viene
chiesto niente su di lui. RookStudio non può vedere le partite in diretta su chess.com: non si prepari contro qualcuno
durante una di esse con quella persona, il rispetto delle regole di fair play del sito spetta a lei.

### Le valutazioni di Lichess, offline
<!-- en: lichesss-evaluations-offline e972bc19 -->

La scheda *Valutazioni di Lichess, offline* conserva sul suo disco ciò che i server di Lichess hanno calcolato per 418
milioni di posizioni (database.lichess.org, CC0): per ciascuna, la valutazione, la profondità e la prima mossa della sua
ricerca più profonda. Dopo non si chiede più niente alla rete, e una valutazione compare subito ovunque Lichess ne
abbia una.

- **Cosa viene conservato**: tutte le posizioni (circa 3,6 GB), o solo le aperture (circa 1,5 GB), cioè le posizioni
  con 24 pezzi o più sulla scacchiera, pedoni compresi. Il file di Lichess non dà il numero di mossa: nelle partite di
  Lichess, 24 pezzi o più sono l'89 % delle posizioni delle prime 20 mosse e l'8 % di quelle successive. Le linee di
  Lichess sono escluse: occuperebbero quasi cinque volte lo spazio, per ciò che il suo motore ritrova in un secondo.
- **Scarica e prepara** (Invio) legge il file di Lichess, circa 21 GB, mentre si scarica, e ne conserva solo ciò che
  ha scelto; *Un file già scaricato…* legge invece `lichess_db_eval.jsonl.zst` dal suo disco. Durante la preparazione
  serve poco più del doppio dello spazio di ciò che conserva; la scheda dice quanto spazio libero ha il suo disco.
- Le posizioni lette rispondono qualche milione alla volta, senza aspettare la fine. *Annulla*, un'interruzione di rete
  o la chiusura del programma: *Continua* riprende il file da dove si era fermato, *Ricomincia* dimentica ciò che è
  stato letto.
- Pronta, la scheda dà le posizioni, la dimensione e la data del file. Lichess ripubblica il file ogni mese: *Aggiorna*
  chiede a database.lichess.org la sua data e legge un file più recente, mentre le valutazioni conservate continuano a
  rispondere finché non è pronto. *Rimuovile* libera il disco.

Compaiono in tre punti:

- la scheda Analisi: una riga sopra il motore, *Lichess offline · +0.31 · profondità 46 · 6…e6*, la valutazione dal
  punto di vista del Bianco (un clic mostra la mossa sulla scacchiera);
- il resoconto di una partita: una posizione nota a profondità 30 o più viene presa così com'è, senza ricerca, e il
  motore cerca le altre (il suo ultimo passaggio, 5 secondi per posizione per impostazione predefinita, raramente va
  più a fondo);
- la scheda Albero: una colonna *Val.*, la valutazione dopo ogni mossa.

Cosa esce dalla macchina: la richiesta del file a database.lichess.org, e nient'altro. Mentre una delle sue partite si
gioca su Lichess, si nascondono come fa il motore (si veda [Fair play](#fair-play)).

### Online per l'analisi
<!-- en: online-for-the-analysis 1f447190 -->

Tre servizi, per ciascuno dei quali viene chiesto al primo utilizzo (per questa posizione, sempre, o non ora) e che si
cambiano qui:

- **La valutazione cloud di Lichess**, nella scheda Analisi: viene inviato il FEN di ogni posizione mostrata, senza
  account, e Lichess risponde con le linee che i suoi server hanno già calcolato, quando le ha. Il suo motore risponde
  sempre.
- **Finali online, fino a 7 pezzi**: per una posizione con sette pezzi o meno che le tablebase sul suo disco non
  conoscono, il suo FEN viene inviato alle tablebase di Lichess, senza account. Danno il verdetto e quanto è lontana la
  fine, nella scheda Analisi, e ogni mossa secondo il suo esito nella scheda Finali, con le linee principali delle sue
  mosse (si veda [La scheda Finali](#la-scheda-finali)). Una vittoria che la regola delle cinquanta mosse trasforma in
  patta, una «cursed win» nelle parole delle tablebase, viene detta «vinta, ma patta per la regola delle cinquanta
  mosse». Con otto pezzi e pedoni contrapposti, danno il verdetto e le mosse fino alla prossima cattura, promozione o
  matto. La verifica dei finali di un torneo finito chiede loro qualche posizione per partita, una volta autorizzate per
  quella verifica o sempre (si veda [Verificare i finali con le
  tablebase](#verificare-i-finali-con-le-tablebase)).
- **L'esploratore di Lichess**, nella scheda Albero: per ogni posizione, il suo FEN e il filtro scelto vengono inviati
  con il suo token; richiede un account collegato. Non viene inviato niente dei suoi database.

Le risposte vengono conservate nel suo profilo: quelle delle tablebase per sempre, quelle del cloud per un mese. Quando
Lichess chiede una pausa (troppe richieste in poco tempo), compare il conto alla rovescia; offline, viene indicato ciò
che funziona ancora.

## L'assistente
<!-- en: the-assistant d3ffeeba -->

L'assistente commenta le sue partite e risponde alle sue domande su di esse, sulla sua macchina. Si basa su ciò che
stabiliscono il suo motore, i suoi database e le tablebase, e lo dice a parole; quando niente lo stabilisce, lo dice.
Scrive in inglese o in francese (in inglese per le altre lingue dell'interfaccia).

### Il suo modello
<!-- en: its-model 1e5f4544 -->

L'assistente ha bisogno del suo modello, *RookStudio commentary v11*, scaricato una volta sola da huggingface.co (circa
2,7 GB sul disco, e circa 3 GB di memoria mentre è in uso), verificato all'arrivo; un download interrotto riprende da
dove era arrivato. Il primo riquadro della scheda Domande, di *Commenta questa mossa* e del resoconto lo propone; *Un
file GGUF sul disco…* prende un altro modello, che risponde alle domande ma non ha imparato i commenti di RookStudio
(quelli restano predefiniti). Solo il download del modello passa da Internet: le sue partite, le sue domande e le
risposte dell'assistente restano sulla macchina.

Gira in un processo proprio, sulla GPU quando ce n'è una utilizzabile (un commento in circa un quarto di secondo),
altrimenti sul processore (circa 3 secondi). Viene caricato alla prima domanda o al primo commento, e scaricato dalla
memoria dopo un quarto d'ora di inattività, o con *Scarica dalla memoria* (nella pagina Home, in **Impostazioni**, o in
Ctrl+K).
Mentre un torneo usa la GPU, risponde sul processore (*Usa comunque la GPU* se vuole); un driver grafico che non
funziona lo manda sul processore, e *Riprova la GPU* riprova. *Impostazioni* > *Assistente*: il suo modello, la GPU o
il processore, i minuti prima che venga scaricato dalla memoria (0: resta caricato finché non preme *Scarica dalla
memoria*).

Senza il modello, tutto il resto funziona: l'analisi, i numeri del resoconto, i commenti predefiniti, l'albero.

### Domande
<!-- en: questions e1e09fc4 -->

La scheda Domande (Alt+5) accetta una domanda sulla posizione o sulla partita, digitata o scelta tra i suggerimenti:
perché l'ultima mossa, qual è la minaccia, la mossa migliore, chi ha giocato questa posizione, che apertura è questa.
Sa spiegare una mossa, dare la mossa migliore o la minaccia, provare una mossa, confrontarne due; dare le partite di
riferimento e le mosse giocate in un database; nominare l'apertura; dire cosa dicono le tablebase. Ogni risposta mostra
su cosa si basa (la ricerca del motore, l'albero, i nomi delle aperture, le tablebase) e le sue azioni: giocare la
mossa, mostrare la linea in anteprima, aprire la partita più forte, aggiungere la risposta alla notazione. Una domanda
che va oltre ciò che sa fare riceve un «Non so dirlo» e ciò che può mostrare invece.

Risponde per lui il motore della scheda Analisi, in un processo proprio (un thread, 300.000 nodi per posizione): le
domande richiedono un motore nella libreria.

### I commenti dell'assistente
<!-- en: comments-by-the-assistant 009c27cb -->

*Commenta questa mossa* (Alt+C, o Ctrl+K) scrive il commento dell'assistente sulla mossa mostrata, e *Commenta i
momenti chiave*, nel resoconto, uno su ciascun momento chiave. I suoi commenti sono mostrati in grigio azzurro e in
corsivo, dopo un fumetto; passando il mouse, su cosa si basa ciascuno: il motore, i fatti delle posizioni, il database
della teoria, il modello o un testo predefinito. Senza il modello, i commenti sono predefiniti, scritti a partire dagli
stessi fatti.

Una mossa che ha già un commento (scritto da lei, dell'analisi di Lichess di una partita, dell'annotatore di una partita) lo
conserva così com'è: quello dell'assistente viene dopo, a parte, in un riquadro del suo colore sotto il suo nome. Nel
PGN sono due commenti di seguito, quello dell'assistente segnato `[%rs assistant]`; un altro programma legge due
commenti, e RookStudio ridà a ciascuno il suo posto. Ctrl+Z toglie il commento dell'assistente. Un doppio clic lo
corregge, e diventa un commento di lei: su una mossa che ha già un suo commento, il testo corretto viene aggiunto dopo di
esso, come un unico commento. Anche una risposta della scheda Domande aggiunta alla notazione è un commento dell'assistente.

## Suite di test
<!-- en: test-suites 2127eb6d -->

La pagina **Suite** esegue una suite di test EPD: posizioni con la loro mossa migliore (`bm`), le mosse da evitare
(`am`), o, per la Strategic Test Suite, i punti di più mosse (`c0 "f5=10, Be5+=2"`).

- **Suite**: un file EPD, o un libro EPD della libreria. Le righe senza una posizione legale o senza una di queste
  operazioni vengono escluse (ne viene mostrato il numero).
- **Motori**: un numero qualsiasi di motori della libreria, con le loro opzioni; *Hash* e *Threads* impongono un
  valore a ciascuno (0 = quello di ogni motore).
- **Tempo**, **Nodi** o **Profondità** per posizione. *Trovata da (semimosse)*: una ricerca si ferma quando una
  soluzione è rimasta la prima mossa del motore per altrettante semimosse di profondità in più (0 = ogni ricerca usa
  tutto il suo tempo).
- **Parallelismo automatico**: con un tempo, core fisici − 1 divisi per i thread dei motori; con nodi o una profondità,
  ogni thread hardware. Quando **Impostazioni** › *Core fuori dai tornei* sceglie dei core, i motori della suite vi si
  attengono, e il conto è uno per core scelto, o per thread.

Una posizione è risolta quando la mossa finale del motore è una soluzione: una delle `bm`, nessuna delle `am`, o, con
soli punti, la mossa con il punteggio più alto. Il suo tempo di soluzione è il momento in cui il motore si è fissato su
quella mossa. La griglia mostra le posizioni contro i motori, ✓ con il tempo di soluzione o ✗ con la mossa giocata, e
i punti STS; i totali vengono prima: posizioni risolte, il loro tempo medio e il punteggio STS. Un'esecuzione
terminata viene conservata in `suites/` nel profilo; *Confronta con un'esecuzione salvata…* aggiunge le colonne di
un'esecuzione precedente della stessa suite, per confrontare versioni di un motore. *Esporta CSV…* scrive la griglia.

## Nuovo torneo
<!-- en: new-tournament 6d169de4 -->

**Tornei → Nuovo torneo** apre la configurazione: una scheda di righe ripiegate che dicono come si giocano le partite,
i partecipanti con la libreria dei motori accanto, e un riepilogo aggiornato in tempo reale a destra (numero di
partite, partite per motore, durata stimata, aperture, impostazioni comuni, handicap di tempo). La configurazione
dell'ultimo torneo viene conservata, quindi testare di nuovo due versioni di un motore significa: scelga A e B,
**Avvia**.

Tutto nella pagina si può fare da tastiera: Tab e le frecce spostano tra le righe, gli elenchi e i pulsanti, Invio o
Spazio aprono una riga o un elenco, e lì funzionano i tasti dei [partecipanti e della
libreria](#partecipanti-e-libreria). **Avvia** crea il torneo e lo gioca; **Metti in coda** lo tiene per dopo (si veda
[Coda e rilancio](#coda-e-rilancio)).

### Il riepilogo e i suoi controlli
<!-- en: the-summary-and-its-checks d0557940 -->

Il riepilogo indica la memoria che possono occupare le tabelle hash: due processi di motore per ogni partita giocata
in contemporanea, e i motori in attesa della loro prossima partita, ciascuno con il suo `Hash`. Oltre la memoria
libera avvisa (il sistema userà lo swap), nominando il motore con l'`Hash` più grande; oltre la memoria installata il
torneo non parte. `--run` dice lo stesso. Quando il budget di memoria di **Impostazioni** permette di giocare insieme
meno partite di quante ne indica il parallelismo, il riepilogo dice quante (ogni partita occupa l'`Hash` dei suoi due
motori e ciò che i loro processi occupano in più), e così la riga *Parallelismo*; lo stesso per le partite con un
motore che usa una GPU, rispetto alle *GPU*. Nomina anche i motori il cui programma è cambiato dal loro ultimo torneo
(una nuova build), con *Cosa è cambiato* quando la scheda del motore elenca nuovi predefiniti o nuove opzioni (si veda
[Programmi ricompilati](#programmi-ricompilati)).

Ciò che andrebbe storto viene detto con il motore, la risorsa e la soluzione, un pulsante sotto la riga (la tavolozza
dei comandi elenca le stesse soluzioni):

- un programma o una cartella di lavoro non trovati: *Apri il motore* (la sua scheda nella pagina Motori),
  *Individua…*; un libro di aperture non trovato: *Individua…*;
- un motore il cui `Threads` proprio (la sua impostazione, altrimenti il suo predefinito: alcuni motori prendono tutti
  i core) supera i thread di cui dispone ogni partita con le partite giocate insieme (i core fisici con un orologio e
  più partite insieme; tutti i thread hardware per una partita da sola, i cui due motori pensano a turno), o la metà
  dei thread hardware quando si giocano più partite insieme: *Abbassa Threads a N* imposta l'opzione del motore nella
  libreria, *Apri il motore*. I `Threads` dati dalla configurazione oltre le capacità della macchina ricevono *Abbassa
  Threads* dove sono dati (la cella del partecipante, le impostazioni comuni). Quando una partita alla volta li
  conterrebbe, *Gioca una partita alla volta* porta invece il parallelismo a 1, e i motori tengono i loro thread.
  L'elenco dei partecipanti marca un motore del genere con un *!*, i motori del match sono segnalati sotto di essi;
- un valore di opzione che un motore rifiuta (fuori dal suo intervallo, non tra le sue scelte, un'opzione che non ha
  più): fastchess non lo invia, e il motore gioca con il suo predefinito;
- le tablebase Syzygy che usa il torneo: le cartelle dell'aggiudicazione e ciò a cui punta il `SyzygyPath` di ogni
  motore (più cartelle separate da `;` su Windows, `:` altrove). Per i pezzi usati (i *Pezzi max* dell'aggiudicazione,
  altrimenti le tabelle più grandi trovate), deve esserci ogni file WDL (`.rtbw`), e nessun file troncato (un file
  Syzygy è lungo 16 byte in più di un multiplo di 64; i motori escludono un file di altra dimensione, e alcuni si
  fermano quando lo incontrano): *Syzygy 6 pezzi: 14 file mancanti in D:\TB (KRPPvKR.rtbw…)*, *Aggiudicazione fino a
  6 pezzi, ma solo file da 5 pezzi trovati*, *SyzygyPath di Alpha punta a una cartella senza file di tablebase*, con
  *Apri la cartella* e *Abbassa a 5 pezzi*; il tooltip elenca i file. Sono avvisi: l'aggiudicazione e i motori fanno a
  meno dei file mancanti. Solo un'aggiudicazione senza cartella, o le cui cartelle non contengono tabelle, ferma il
  torneo al suo avvio (fastchess lo rifiuta): *Individua…* sceglie un'altra cartella. Le cartelle vengono lette in
  background, e di nuovo ogni pochi secondi mentre il riepilogo è mostrato.

Un avvio rifiutato nomina gli stessi problemi, con le loro soluzioni e *Apri il log*. Ogni problema ha un **?** che
apre la sua voce in [Risoluzione dei problemi](#risoluzione-dei-problemi).

### Profili e modelli
<!-- en: profiles-and-templates df08e65d -->

**Profili.** Le prime cinque righe, *Formato*, *Cadenza*, *Aperture*, *Aggiudicazione* e *Impostazioni dei motori*,
sono ciascuna un profilo con un nome: il suo elenco ne sceglie uno, la riga accanto dice cosa gioca ("40 mosse in
15 min, ripetuta", "patta 40/8/10 cp · TB 6 pezzi"; il suo tooltip dà lo stesso come lo scrivono cutechess e
fastchess, `tc=40/900`, `-draw movenumber=40 movecount=8 score=10`), e ✎, o un clic su quella riga, apre i dettagli
sul posto, sotto di essa. Una modifica fatta solo per questo torneo mette un punto accanto al profilo, e il suo
elenco e i suoi dettagli propongono *Aggiorna* (il profilo prende la modifica, per ogni torneo e modello che lo usa),
*Ripristina* e *Salva come profilo…* (con un nuovo nome). Il programma include dei profili predefiniti:

- cadenze: 10+0.1 e 60+0.6 (i test brevi e lunghi di fishtest), 2+1, 40/4, 40/15 e 40/20 (40 mosse in 4, 15 o 20
  minuti, ripetute, come le giocano le liste Elo), e 200k nodi per mossa;
- formati: SPRT miglioramento [0, 3] e non regressione [-5, 0], un match di 1000 partite, un girone all'italiana, un
  gauntlet, un sistema svizzero di 9 turni, un'eliminazione diretta e un incontro a squadre;
- aggiudicazioni: nessuna, una standard (patta dalla mossa 40 dopo 8 mosse entro 10 cp, sconfitta dopo 3 mosse a
  600 cp) e la stessa con le tablebase fino a 6 pezzi;
- impostazioni dei motori: quelle di ogni motore, o Hash 16, 64 o 256 MB con 1 thread e i libri propri dei motori
  disattivati;
- aperture: nessun libro, o le 960 posizioni di Chess960.

Un suo profilo salvato con il nome di un predefinito ne prende il posto; eliminarlo (dal suo elenco, dopo una
conferma) riporta il predefinito, e le configurazioni e i modelli che lo usavano ne conservano i valori. I profili
sono conservati in `profiles.json` nella cartella del profilo, e la tavolozza dei comandi (Ctrl+K) li elenca:
sceglierne uno lo applica alla configurazione. La tavolozza apre anche ogni riga della configurazione per titolo, e
carica o salva i modelli. Le cartelle Syzygy non sono in nessun profilo: appartengono a questo computer, e
l'aggiudicazione e i motori le condividono. Le righe *Parallelismo* e *PGN e varie* contengono ciò che è proprio solo
di questo torneo.

**Modello** e **Nome**, accanto ad *Avvia*: un modello è l'intera configurazione, un profilo per ogni sezione più ciò
che nessun profilo contiene (il nome, i partecipanti, il parallelismo, i file PGN, la trasmissione). Il menu ne carica
uno o salva la configurazione come modello (*Salva la configurazione come modello…*, che chiede conferma prima di
sostituire un modello con lo stesso nome), e anche la tavolozza dei comandi li carica. Una sezione che seguiva il suo
profilo quando il modello è stato salvato segue quel profilo, quindi aggiornare un profilo aggiorna ogni modello che
lo usa; una sezione modificata per quel torneo conserva i propri valori. I modelli salvati da versioni precedenti si
caricano com'erano, e le loro sezioni ricevono i profili a cui corrispondono. Un nome vuoto viene composto dai
motori.

### Formato
<!-- en: format 29a36e7c -->

Il tooltip di ogni formato dice di cosa si tratta.

- *Match*: due motori, A (il motore in prova; ogni statistica è dal suo punto di vista) e B (il riferimento). Un
  numero fisso di partite, fino a quando lo ferma, o un SPRT: elo0, elo1, alpha, beta, modello (`normalized` usa limiti
  in nElo come fishtest e OpenBench, `logistic` l'Elo classico, `bayesian` il BayesElo) e un numero massimo di partite
  facoltativo. I profili SPRT miglioramento e non regressione danno i limiti abituali, e la riga sotto i limiti dice
  quante partite durerà probabilmente il test. *Calcolatore…* disegna, come fa il calcolatore SPRT di fishtest, la
  probabilità che H1 sia accettata e il numero atteso di partite in funzione della vera differenza Elo, a partire da
  una percentuale di patte attesa e dal bias RMS delle aperture; *Usa questi limiti* ricopia nella configurazione i
  limiti che gli sono stati dati. *Scarto Elo* (0 per impostazione predefinita) viene aggiunto a entrambi i limiti, per
  testare contro una versione nota per essere più forte o più debole di tanto: [0, 3] con uno scarto di 5 dà l'SPRT
  [5, 8], che il riepilogo, la panoramica e la modalità headless scrivono `SPRT [0, 3] + 5`; il calcolatore e la riga
  sotto i limiti ne tengono conto. *Partite min.* (0, nessun minimo, per impostazione predefinita) trattiene la
  decisione finché non sono state giocate altrettante partite, mentre l'LLR viene comunque calcolato e mostrato, per
  proteggere un test breve da un arresto precoce dovuto alla fortuna: un LLR oltre un limite prima di allora viene
  segnalato sotto la barra dell'LLR e il match continua; una volta raggiunte le partite, la prossima coppia che
  termina con l'LLR oltre un limite termina il match. Un massimo di partite inferiore al minimo termina il match senza
  decisione. È il modo più rapido per confrontare due versioni di un motore, e non serve altro.
  *Colori* (*Alternati* per impostazione predefinita) dice chi ha il Bianco: A e B a turno, oppure *A sempre col Bianco*
  o *B sempre col Bianco*, come `-noswap` (e `-reverse`) di fastchess, per le partite con handicap in cui il motore più
  forte deve avere sempre il lato svantaggiato, o un'apertura provata da un solo lato. Le partite vanno sempre a coppie,
  entrambe con gli stessi colori, ma ogni partita ha la propria apertura, la successiva del libro (come `-games 1` di
  fastchess): le coppie e le loro statistiche restano, il punteggio include il vantaggio del Bianco, e il bias RMS, che
  invertire i colori annulla, non viene mostrato. Il riepilogo e l'intestazione del match lo indicano.
- *Girone all'italiana*: ogni motore gioca contro ogni altro, *Cicli* volte, ogni volta due partite a colori invertiti
  (ciò che cutechess chiama round, da 2 partite per incontro). I turni seguono le tabelle Berger, quindi ogni motore
  gioca una volta per turno.
- *Gauntlet*: i primi *Motori testati* (le teste di serie) giocano contro tutti gli altri, gli altri non giocano tra
  loro.
- *Sistema svizzero*: un numero di *Turni*. Ogni turno è di due partite, a colori invertiti, contro un motore con un
  punteggio simile; nessuno incontra due volte lo stesso avversario quando si può evitare. Con un numero dispari di
  motori, il motore peggio classificato che non ha ancora avuto un turno di riposo ne riceve uno, che vale un punto.
- *Eliminazione diretta*: i motori sono teste di serie nell'ordine del loro elenco, le prime teste di serie ricevono i
  turni di riposo quando il numero di partecipanti non è una potenza di due, e le prime due teste di serie possono
  incontrarsi solo in finale. Un match è di *Coppie di partite per match* coppie di partite; un match in parità riceve
  una coppia in più alla volta, fino a dieci, dopo di che passa la testa di serie meglio classificata.
- *Incontro a squadre*: due squadre di motori, per confrontare una famiglia di motori, o un insieme di versioni, con
  un'altra nel suo complesso. *Abbinamenti*: *Tutti contro tutti*, ogni motore di una squadra contro ogni motore
  dell'altra, un avversario per turno (un sistema Scheveningen; le squadre possono essere di dimensioni diverse), o
  *Scacchiera per scacchiera*, il primo motore di ogni squadra contro il primo dell'altra, il secondo contro il secondo
  e così via (squadre della stessa dimensione). Ogni abbinamento viene giocato *Cicli* volte, ogni volta due partite
  sulla stessa apertura, a colori invertiti; i colori della prima partita si alternano da una scacchiera all'altra e da
  un ciclo al successivo. *Squadra A* e *Squadra B* danno il nome alle squadre ("Squadra A" e "Squadra B" senza un
  nome); accanto, quanti motori ha ciascuna. Le squadre si formano nell'elenco dei partecipanti: la metà superiore
  dell'elenco è la squadra A, la metà inferiore la squadra B (la squadra A riceve quello dispari), finché non si
  mettono dei motori in una squadra.

### Partecipanti e libreria
<!-- en: participants-and-the-library a7ef2e55 -->

**Partecipanti**, con la **Libreria** accanto (sotto, in una finestra stretta). Ogni partecipante è una riga: il suo
posto (una stella per le teste di serie di un gauntlet), il suo nome, il suo Elo di riferimento, ciò che gioca in modo
diverso dalle impostazioni comuni ("Hash 512 MB · 80 % del tempo") e ⋯, evidenziato quando ha impostazioni proprie.
⋯, un clic destro o il tasto Menu le aprono: il suo `Hash`, i suoi `Threads`, nodi o profondità fissi, handicap di
tempo (una percentuale della cadenza, per un orologio), il suo *Libro*, *Questo motore ancora una volta, con un altro
libro*, gli spostamenti e *Rimuovi*. L'ordine dell'elenco definisce le teste di serie: trascini i partecipanti per
riordinarli (prima le teste di serie), o prema Ctrl+Su o Ctrl+Giù per mandarli in cima o in fondo, Alt+Su o Alt+Giù
per spostarli di uno. Ctrl o Maiusc clic ne seleziona diversi; Canc (o *Rimuovi*) li toglie.

In un incontro a squadre il posto è la squadra e la scacchiera, A1, A2… per la squadra A, B1, B2… per la squadra B,
nell'ordine dell'elenco (scacchiera per scacchiera, A1 gioca contro B1). Il menu ⋯ mette il partecipante in una
squadra; *Squadra A* e *Squadra B* sotto l'elenco mettono in una di esse i partecipanti selezionati, e *Metà* rifà le
squadre dalle metà dell'elenco (la tavolozza dei comandi propone lo stesso). Un motore aggiunto quando le squadre sono
già scelte entra nella più piccola. Il riepilogo dice quanti motori ha ogni squadra, e un avvio viene rifiutato, con il
motivo, quando una squadra è vuota o, scacchiera per scacchiera, quando le squadre hanno dimensioni diverse.

La libreria elenca i motori attivi con il loro Elo di riferimento, ordinati per nome o per Elo (clicchi sulla colonna),
un `!` su quelli con un problema (programma mancante o ricompilato, ultima verifica fallita: il tooltip dice quale) e
un ✓ su quelli che giocano già. Il filtro cerca nei nomi, nei nomi dichiarati dai motori, nei loro autori, programmi,
note e gruppi (Ctrl+F gli dà la tastiera; Invio al suo interno aggiunge i motori selezionati, o il primo mostrato); un
chip per gruppo mostra solo quel gruppo, e *Aggiungi tutti quelli mostrati* aggiunge l'intero gruppo. Faccia doppio clic
su un motore, o ne selezioni diversi con Ctrl o Maiusc (Ctrl+A: tutti quelli mostrati) e prema Invio, per aggiungerli;
oppure li trascini in un punto tra i partecipanti. *Suggerisci…* seleziona gli N motori attivi che funzionano e il cui
Elo di riferimento è il più vicino a quello del primo partecipante (il motore in prova di un gauntlet), al massimo a
150 di distanza per impostazione predefinita; Invio li aggiunge. Per un match, la libreria riempie A, poi B (B viene
sostituito quando entrambi sono scelti), e un motore trascinato su A o B ne prende il posto.

### Libri propri dei partecipanti
<!-- en: participants-own-books 580e52cc -->

*Libro*: un libro di aperture proprio del partecipante, come `book=`/`bookdepth=` di Cute Chess: un libro Polyglot
(`.bin`) o PGN della pagina Libri e fino a che profondità viene seguito, in semimosse dall'inizio della partita,
compresa l'apertura del torneo (*tutto*: finché il libro ha una mossa; per un libro PGN, le prime 40 semimosse delle
sue partite). Un libro PGN viene prima trasformato in un libro Polyglot: le mosse di ogni partita fino a quella
profondità, ogni mossa pesata dal numero di partite che la giocano; le partite con una mossa illegale vengono escluse
e contate. Questo avviene in background appena il libro viene scelto (avanzamento sul pulsante *Libro*, nel suo popup
e nel riepilogo) e viene conservato nella cartella `book-cache` del profilo finché il file o la profondità non
cambiano; un avvio che arriva prima della fine lo attende. Un libro che non si può preparare mostra il motivo nel suo
popup, con *Riprova*; anche ogni avvio riprova. Un torneo gioca dal libro preparato quando è stato avviato o ripreso,
anche se nel frattempo il file PGN cambia.

Finché la posizione è in quel libro, il partecipante gioca subito la mossa del libro, scelta secondo i pesi del libro
così come li rende la *Casualità* delle aperture (anche nel popup *Libro*, la stessa per tutti i libri del torneo:
si veda [Aperture](#aperture)); poi subentra il suo motore. Le aperture del torneo, se ci sono, vengono giocate per prime,
da ogni motore; i libri EPD danno solo quelle e sono in grigio nell'elenco. Per confrontare libri con un solo motore,
scelga *Questo motore ancora una volta, con un altro libro* nel suo menu ⋯: ogni copia gioca come `<engine> (<book>)`,
così i suoi risultati e il suo rating restano separati. In un match i pulsanti *Libro* stanno accanto ad A e B, e un
motore può giocare contro se stesso con due libri. Le mosse di libro sono marcate `{book}` nel PGN; passare il mouse
su un nome nella classifica mostra il suo libro. Anche i motori WinBoard possono averne uno.

### Impostazioni dei motori
<!-- en: engine-settings 7a93d075 -->

*Hash* e *Threads* imposti a ogni motore, anche per un match (0 = quello di ogni motore; quello proprio di un
partecipante, dal suo menu ⋯, ha la precedenza); *Tablebase Syzygy per i motori* dà le cartelle delle tablebase (le
stesse dell'aggiudicazione) a ogni motore con un'opzione `SyzygyPath`, e *Libri propri dei motori disattivati*
imposta `OwnBook` a false dove esiste, così ogni partita viene giocata dalle aperture del torneo. Entrambe sono
disattivate per impostazione predefinita.

### Cadenza
<!-- en: time-control 672cb041 -->

Tempo base e incremento in secondi, mosse per periodo facoltative, e un margine prima che una partita sia persa per
tempo; un tempo fisso per mossa (`go movetime`, con lo stesso margine); un numero fisso di nodi per mossa; o una
profondità fissa in semimosse (`go depth`), con cui nessun motore può perdere per tempo.

### Parallelismo
<!-- en: concurrency 2a1855c3 -->

Il numero di partite giocate contemporaneamente. In modalità automatica viene misurato all'avvio:

- nodi o profondità fissi: una partita per thread hardware, perché l'Hyper-Threading non cambia le mosse giocate;
- con un orologio: core fisici − 1, perché i motori non si rallentino a vicenda.

*Core* sceglie i processori che i motori possono usare: *Tutti i core* (predefinito), *Core P* o *Core E* su una
macchina che li ha entrambi (Intel dalla 12ª generazione, Apple silicon, i core big e LITTLE di ARM), oppure *Scelti…*:
un elenco come lo scrive `taskset -c` (`0-7,16-23`), con una mappa dei core raggruppati per la cache che condividono,
dove un clic aggiunge o toglie un core e il nome di un gruppo sceglie solo quel gruppo (la metà di un processore X3D con
la cache grande, in un clic). Il processo del torneo vi si attiene, e così i motori che avvia. Su macOS, che non tiene
alcun programma su core dati, *Core E* fa girare i motori in background, come `taskpolicy -b`: meno calore e più
autonomia, più lenti quando il Mac è occupato; non ci sono né *Core P* né *Scelti…*. Su una parte dei core, il numero
automatico è una partita per core scelto con l'orologio, una per thread scelto a nodi o profondità fissi, e il campo si
ferma ai thread scelti. Un torneo conserva la sua scelta, che mostrano la sua riga negli elenchi e la sua intestazione:
ripreso su un computer che non può seguirla (core P su una macchina con un solo tipo di core, un processore che le
manca), gioca su tutti i core e lo dice nella sua intestazione e nel suo registro. Un torneo su una macchina delle
**Impostazioni** non ha *Core*.

La riga e la linea sotto il campo dicono quale regola ha scelto il numero. *Affinità CPU* (disattivata per impostazione
predefinita; non su macOS, che non ne dispone) vincola ogni partita a un processore, tra i core scelti, condiviso dai
suoi due motori perché non pensano mai nello stesso momento. fastchess la supporta solo per motori a un thread, quindi
viene disattivata automaticamente quando un motore ha `Threads` > 1. Compare un avviso quando parallelismo × thread
supera i thread hardware (o, con un orologio e più partite insieme, i core fisici). Una partita da sola può usare tutti
i thread hardware: i suoi due motori pensano a turno e non rallentano nessun'altra partita, quindi la riga sotto il
campo dice solo che oltre i core fisici l'hyperthreading aggiunge poca velocità. *Gioca su* sceglie la macchina su cui
gioca il torneo (si veda [Un torneo su una macchina](#un-torneo-su-una-macchina)).
### Aperture
<!-- en: openings 0592eef6 -->

Un libro EPD, PGN o Polyglot (`.bin`) (una suite di aperture), ordine casuale o sequenziale, il numero di semimosse
tenute da un libro PGN, l'indice di partenza e il seme casuale (0 = un nuovo ordine per ogni torneo). Ogni apertura
viene giocata due volte, a colori invertiti (in un match i cui *Colori* sono fissati, ogni partita dalla propria
apertura).

Un libro Polyglot viene seguito dalla posizione iniziale fino a una profondità (8 semimosse se non impostata),
escludendo le mosse che pesano meno di un decimo della migliore della loro posizione; le sue linee (una per ogni
posizione raggiunta, la prima che la raggiunge) vengono scritte una volta in `<book>-<N>plies.pgn` nella cartella del
torneo e giocate come un libro PGN: ogni partita parte dalla posizione iniziale, e il suo PGN contiene le mosse del
libro, segnate con `{book}`. In ordine casuale vengono scritte nell'ordine in cui vengono estratte, ciascuna una volta:
una linea arriva tanto prima quanto è più probabile, secondo i pesi delle sue mosse, così un torneo che gioca solo una
parte del libro gioca per prime le sue linee principali; il seme estrae di nuovo lo stesso ordine. In ordine sequenziale
mantengono l'ordine del libro. Un torneo avviato da una versione precedente, che scriveva le posizioni raggiunte in
`<book>-<N>plies.epd`, continua a giocare da quelle. *Casualità* (da −100 a 100, 0 per impostazione predefinita) dice
come contano i pesi, come Polyglot e Cute Chess scelgono una mossa di libro: 0 i pesi così come sono, −100 solo la mossa
migliore di ogni posizione (una sola linea, a meno che più mosse non condividano il peso migliore), 100 tutte le mosse
allo stesso modo (le mosse rare tornano); a metà strada, −50 eleva i pesi al quadrato e 50 ne prende la radice quadrata.
Sceglie anche le mosse dei libri propri dei partecipanti, e viene mostrata per loro anche con un libro EPD o PGN; il
riepilogo la indica, e la riga sotto le copie della classifica dà il libro con la sua profondità e, per un libro
Polyglot, questa casualità.

*Varianti come linee a sé* (un libro PGN; disattivato per impostazione predefinita) fa anche di ogni variante delle sue
partite un'apertura: le mosse prima di essa, poi le sue fino alla fine, dopo la linea principale della partita,
varianti annidate comprese; una linea che le semimosse riducono a una già data dalla sua partita compare una sola
volta. Senza, viene giocata solo la linea principale di ogni partita, e il riepilogo dice quante varianti non vengono
giocate, con *Gioca le sue varianti*. Le linee vengono scritte una volta in `<book>-lines.pgn` nella cartella del
torneo, tagliate alle semimosse, e giocate come qualsiasi libro PGN, che la riga sotto la classifica nomina con le sue
varianti. Per provare più mosse in una posizione, le scriva come varianti di una sola partita
(`12...Qc7 (12...d6) (12...d5) (12...f6) (12...O-O)`), tolga la spunta a *Ordine casuale*, e ognuna viene giocata
tanto quanto le altre, nell'ordine del libro, due volte ciascuna a colori invertiti; la scheda *Aperture* dà poi i
risultati di ognuna. Anche i libri PGN propri dei partecipanti contano con essa le mosse delle loro varianti, come
quelle delle loro partite (ogni mossa una volta per partita); viene mostrata per loro anche senza un libro PGN.

In un girone all'italiana, un gauntlet, un sistema svizzero o un incontro a squadre, *La stessa apertura per tutte le
coppie di un turno* dà a ogni coppia di partite di un turno la stessa apertura (scacchiera per scacchiera, un ciclo è
un turno: ogni scacchiera gioca la stessa apertura), la successiva del libro a ogni turno, così nessun motore ha
aperture più facili degli altri del suo turno (un motore aggiunto dopo recupera in turni propri, ciascuno con la sua
apertura).

*Segnala le aperture sbilanciate* (disattivato per impostazione predefinita) mostra, man mano che arrivano le partite,
le aperture che decidono la partita da sole: una partita viene segnalata quando finisce se entrambi i motori hanno
visto lo stesso lato in vantaggio di almeno il punteggio indicato (200 cp per impostazione predefinita) a ciascuna
delle loro prime mosse dopo il libro (4 per impostazione predefinita; le mosse del libro proprio di un partecipante
contano come mosse di libro). Legge i punteggi dei motori, quindi un motore che non ne dà non segnala nulla; i
risultati non cambiano. La scheda *Partite* filtra queste partite (*Apertura sbilanciata*), la scheda *Aperture* segna
le loro aperture con un `!` e le conta, e la panoramica conta le partite. *Rigiocare la coppia da un'altra apertura*
annulla una coppia del genere una volta giocate le sue due partite (restano nei file PGN e nel diario, come ogni
partita annullata) e la rigioca da un'apertura alla fine del libro (nell'ordine di gioco del libro), che il torneo
giocherebbe per ultima, così le aperture delle coppie successive non si spostano; al massimo tre volte per una coppia,
dopo di che la coppia conta, segnalata. La console e la panoramica dicono quante aperture sono state sostituite.

### Chess960
<!-- en: chess960 515f3f2d -->

Fischer random, nelle aperture: senza libro, le 960 posizioni di partenza in ordine casuale (scritte una volta in
`chess960.epd` nella cartella dei tornei); con un libro, le sue posizioni. Ogni motore deve giocare a Chess960: i
motori UCI con l'opzione `UCI_Chess960`, i motori WinBoard con la variante `fischerandom`. Il riepilogo nomina quelli
che non lo fanno, e un torneo del genere non parte.

### Aggiudicazione
<!-- en: adjudication a18dca1e -->

Patta (da un numero di mossa, per N mosse consecutive, sotto una valutazione), abbandono (N mosse consecutive sopra
una valutazione, facoltativamente con entrambi i motori d'accordo), un numero massimo di mosse, e tablebase Syzygy.

### PGN e varie
<!-- en: pgn-and-misc ddcc7fe4 -->

- Nome dell'evento: il suo tooltip nomina i due file PGN in cui viene scritta ogni partita.
- *Aggiungi anche ogni partita a*: un suo file PGN a cui ogni torneo aggiunge le sue partite, come `-pgnout` di
  cutechess (mai sovrascritto, nello stile di commento ChessBase / Lichess o cutechess), nell'ordine del calendario: le
  due partite di un'apertura una accanto all'altra, i turni in ordine, in qualunque ordine finiscano. Una partita
  attende lì finché quelle precedenti non sono scritte; una ripresa continua; quando il file non si può scrivere
  (bloccato, spostato), le partite attendono e il torneo prosegue, con un avviso nella panoramica. Un crash o
  un'interruzione di corrente mentre le partite vengono aggiunte non le scrive mai due volte: la ripresa controlla il
  file e completa una scrittura interrotta, e non vi toglie mai nulla.
- Campi aggiuntivi nei commenti delle mosse (nodes, seldepth, nps, pv, tbhits, `wdl=W/D/L` per i motori che lo
  forniscono, e il tempo di decisione `dt=`: quando il motore si è fissato sulla mossa che ha giocato), attivi per
  impostazione predefinita perché i grafici della scheda *Partite* li leggono (pv rende il PGN sensibilmente più
  grande). Con tutti disattivati, il commento di una mossa tiene solo la sua valutazione, la profondità e il tempo.
- *Riavvia un motore che va in crash*, e *Ferma il torneo quando un motore non parte* (disattivato per impostazione
  predefinita: si veda [Un motore che non parte](#un-motore-che-non-parte)).
- Conservare il log del motore di ogni partita (viene sempre conservato per le partite finite male).
- *Verifica le PV di matto*: la PV di una valutazione di matto deve avere la lunghezza giusta e finire con un matto.
  Ogni PV viene verificata per mosse illegali, mosse dopo la fine della partita e una mossa migliore che non è la sua
  prima mossa; le mosse con una PV errata sono segnate nella scheda Partite e scritte nel log.

### Consigli per le impostazioni
<!-- en: tips-for-the-settings bdbfc7b7 -->

- **Confrontare due versioni di un motore**: un SPRT, miglioramento [0, 3] per una modifica pensata per guadagnare,
  non regressione [-5, 0] per una semplificazione o una pulizia del codice. Prima una cadenza breve (10+0.1), poi una
  lunga (60+0.6) per ciò che passa. Usi un libro di posizioni equilibrate, non la posizione iniziale: altrimenti ogni
  partita sarebbe una di poche aperture.
- **Parallelismo**: lo lasci automatico. Con un orologio, più partite dei core fisici meno uno fanno rallentare i
  motori a vicenda, e i risultati si falsano; con nodi o una profondità per mossa, può giocare ogni thread hardware.
- **Threads**: 1 per motore per i test; molte partite da un thread ciascuna danno più risultati all'ora di poche
  partite da molti thread. Dia a ogni motore gli stessi `Threads` e `Hash` in *Impostazioni dei motori*. Per vedere
  come due motori giocano una posizione con tutta la macchina, dia loro tutti i thread hardware e porti *Parallelismo*
  a 1: non pensano mai sul tempo dell'avversario, quindi pensano a turno.
- **Hash**: abbastanza per la cadenza (da 16 a 64 MB a 10+0.1, 256 MB a 40/15 e oltre); il riepilogo dice quando
  l'hash delle partite non entra più nella memoria.
- **Aggiudicazione**: il profilo standard fa risparmiare tempo nei tornei lunghi senza cambiare molto i risultati;
  la lasci disattivata per testare i finali di un motore, o usi le tablebase.
- **Aperture**: l'ordine casuale con un seme fisso permette di rigiocare un test esattamente; *La stessa apertura per
  tutte le coppie di un turno* è più equa in un girone all'italiana con pochi cicli.
- **Più tornei**: dia a quello che conta di più un peso maggiore invece di mettere in pausa gli altri (si veda [Più tornei
  insieme](#più-tornei-insieme)).

## Svolgimento di un torneo
<!-- en: running-a-tournament 9bcba803 -->

Un torneo in corso o aperto ha uno spazio di lavoro con un'intestazione (nome, avanzamento, *Pausa*, *Ferma*,
*Clona*, *Cartella*, *Layout*) e dei pannelli, mostrati per impostazione predefinita come schede:

| Scheda | Cosa mostra |
|---|---|
| Panoramica | I risultati fin qui e le statistiche, i grafici, la checklist dell'invio |
| Classifica | La classifica come tabella o tabella incrociata, gli avversari di un motore, le copie per un forum |
| Squadre | Un incontro a squadre: il punteggio delle squadre e la tabella incrociata delle due squadre |
| Tabellone | Un'eliminazione diretta: il tabellone, turno per turno |
| Calendario | Ogni coppia di partite, e le modifiche al torneo |
| Trasmissione | File in diretta, il server TLCS, la pagina web e lichess |
| Diretta | Le partite in corso |
| Partite | Le partite terminate, i loro filtri, la loro riproduzione e la loro esportazione |
| Aperture | I risultati per posizione di partenza |

### Panoramica
<!-- en: overview 4199cd3c -->

**Un match**: Elo e nElo con il loro intervallo di confidenza al 95 %, LOS, punteggio, conteggi pentanomiali, limiti
dell'SPRT e LLR. *Statistiche* (ripiegato) dà i numeri di fishtest calcolati sulle partite e sulle coppie: punteggio,
Elo, nElo e BayesElo con DrawElo, deviazione standard per partita, LLR di entrambi, il rapporto di varianza tra coppie e
partite singole, il bias RMS delle aperture, i tipi di coppie in equilibrio e le coppie vinte su quelle perse, che
*Copia* include. Poi i grafici: Elo e LLR nel tempo, lunghezza delle partite, come sono finite le partite e *Ricerca per
motore*.

**Un torneo**: la classifica (con *TF*, le sconfitte per tempo di ogni motore, in arancione appena ce n'è una; un *!*
accanto a un motore che è andato in crash o ha giocato una mossa illegale), sotto di essa l'Elo di ogni motore con il
suo intervallo al 95 % in un grafico, poi *Ricerca per motore*, l'avanzamento per ciclo o per turno, le partite all'ora
e il tempo rimanente, gli ultimi risultati.

*Ricerca per motore* dà la media di ogni motore sulle mosse che ha cercato, escluse le mosse di libro: profondità, NPS,
tempo per mossa, tempo di decisione e uso del processore; un clic su una colonna ordina i motori secondo quella. Accanto
ai suoi NPS, ×4 dice che il motore cerca con 4 thread: conta più nodi che con uno solo senza essere per questo più
veloce, quindi confronti i suoi NPS con quelli dei motori che ne hanno altrettanti. Gli NPS richiedono motori che li
forniscano, e *nps* in *PGN e varie* per essere riletti alla ripresa.

Entrambi contano le partite da aperture sbilanciate, e le aperture sostituite, quando la configurazione le cerca, con
*Mostra* per quelle partite. Un torneo terminato aggiunge una *Checklist dell'invio*: tutte le partite giocate, ogni
coppia con entrambi i colori, nessuna partita duplicata, nessun crash, nessuna sconfitta per tempo né mossa illegale
(con pulsanti che aprono quelle partite), l'hash di ogni motore (mostrato, non giudicato), ponder disattivato, il
libro di aperture, le tablebase.

### Classifica
<!-- en: standings 5f5e0950 -->

Punti, partite, sconfitte per tempo (*TF*), vittorie/patte/sconfitte, rating con il loro intervallo di confidenza,
Sonneborn-Berger (Buchholz per un sistema svizzero), turni di riposo. *Tabella* li elenca un motore per riga;
*Tabella incrociata* (gironi all'italiana, fino a 200 motori) mostra ogni abbinamento. *Ordine:* per punti, punteggio %
o ordine iniziale (che tiene al loro posto le colonne della tabella incrociata di un gauntlet). Un clic su un motore
elenca sotto i suoi avversari: partite, con il Bianco, con il Nero, + = −, punti e %, con segnate le coppie di cui è
stata giocata una sola partita; un gauntlet si apre con il suo motore testato selezionato.

*Copia* come testo, o come BBCode per un post in un forum (con una riga che indica formato, cadenza, partite e libro),
e in un gauntlet *Tabella del gauntlet come testo* o *in BBCode, per un forum* (il motore testato, poi i suoi
avversari secondo i loro punti, ciascuno con punti, %, Elo ±, W-L-D); *Esporta HTML…*. Tutti hanno *TF* come la
classifica della modalità headless, seguono l'ordine scelto, e finiscono con una riga che indica le partite giocate su
quelle previste, la percentuale di patte, la cadenza, il libro (con le semimosse tenute di un libro PGN; per un libro
Polyglot la sua profondità e come sono state scelte le sue mosse, per esempio `book:Perfect2023.bin (8
plies, moves by weight)`) e l'evento. Le copie poi firmano con *RookStudio* e la sua versione, e la tabella del
gauntlet è rigata con = invece di -, così una tabella pubblicata in un forum si distingue da quelle di altri
programmi.

### Squadre
<!-- en: teams 8c845645 -->

Solo un incontro a squadre, nella scheda *Classifica* (dove si apre) e in cima alla *Panoramica*: il punteggio delle
squadre, "Lynx 17½ – 18½ Otter", con le partite giocate, il punteggio % della squadra A, la differenza Elo che quel
punteggio rappresenta con il suo intervallo al 95 % e il LOS, contati sulle coppie di partite come le statistiche di
un match (pentanomiale); poi i motori di ogni squadra con le loro partite, punti, %, rating e i punti che ciascuno ha
fatto contro ogni motore dell'altra squadra (B1, B2… come colonne, il nome al passaggio del mouse): la tabella
incrociata delle due squadre. *Tabella* e *Tabella incrociata* mostrano i motori come in qualsiasi torneo. *Copia* ed
*Esporta HTML…* danno i punteggi delle squadre e i motori delle due squadre gli uni contro gli altri, con la riga
sotto di essi.

### Tabellone e calendario
<!-- en: bracket-and-schedule fe207ac0 -->

*Tabellone*, solo per un'eliminazione diretta: il tabellone, turno per turno, con il punteggio di ogni match.
*Calendario*: ogni coppia di partite per ciclo o per turno, con il suo stato e l'apertura che gioca (una volta
iniziata, o una volta iniziato il suo turno quando il turno ne condivide una), e le modifiche al torneo (si veda
[Modificare un torneo in corso](#modificare-un-torneo-in-corso)).

### Diretta
<!-- en: live 59d5ab65 -->

Le partite in corso, come un mosaico di scacchiere o una sola partita in primo piano con gli orologi, la ricerca in
corso di ogni motore (profondità, valutazione, nodi, nps, PV in SAN), l'elenco delle mosse e il grafico della partita
(si veda [Il grafico della partita](#il-grafico-della-partita)): le valutazioni dei due motori, e nelle sue schede le loro
probabilità di vittoria, il tempo per mossa con il tempo di decisione, la profondità con la seldepth, i nodi, la
velocità, gli accessi alle tablebase, quanto distano, o quante semimosse una PV ripete di ciò che la PV dell'altro
motore aveva previsto. Le quote di vittoria/patta/sconfitta (`UCI_ShowWDL`, attivato per i motori che lo hanno quando
vengono aggiunti) seguono ogni riga di ricerca; la scheda *V/P/S* le disegna come fasce, le vittorie del Bianco in
basso.

Quando c'è spazio (una partita in primo piano, un pannello grande), ogni motore ha il suo riquadro: il logo alto quanto
il nome e l'orologio (quando i loghi sono attivi, si veda [Aspetto](#aspetto)), cosa fa (pensa, o la mossa che ha giocato),
la sua ricerca cifra per cifra (profondità e seldepth, valutazione, nodi, velocità, gli accessi alle tablebase e il
riempimento dell'hash quando il motore li invia, il tempo speso sulla mossa finora) e tutta la sua PV; il motore che
attende mostra ciò che diceva quando ha giocato, con il momento in cui si è deciso. Accanto al mosaico, il pannello
tiene una riga di cifre e le prime 12 semimosse della PV. *Valutazione del lato al tratto* | *Valutazione del Bianco*, a
destra della scheda, sceglie il lato di tutte le sue valutazioni: quello del lato al tratto, come fastchess le scrive
nel PGN, o quello del Bianco; la barra di valutazione e lo schermo grande mostrano sempre quello del Bianco.

Sopra le mosse: l'apertura, il codice ECO e il nome della posizione più avanzata della partita che la tabella delle
aperture con nome conosce (mosse del libro e dei motori allo stesso modo, così che anche una trasposizione dopo il libro
abbia un nome), con l'ultima mossa del libro; e appena le tablebase Syzygy del torneo (quelle della sua aggiudicazione,
altrimenti quelle date ai motori) conoscono la posizione mostrata, il loro verdetto: il lato che vince con la DTZ (le
semimosse fino alla prossima cattura o mossa di pedone: le tablebase Syzygy non hanno la distanza dal matto), o la
patta, con la regola delle 50 mosse contata dal contatore della partita salvo che l'aggiudicazione la ignori. Ogni
posizione viene interrogata una volta, fuori dai thread che giocano le partite. Nell'elenco, ogni mossa di un motore ha
la sua valutazione, profondità e tempo; passandoci sopra si aggiungono il momento in cui il motore si è deciso e la
risposta che si aspettava (la seconda mossa della sua PV: fastchess gioca senza ponder). Le mosse del libro dicono
*libro*, una riga segna la fine del libro, e la mossa su cui si pensa dice *pensa*.

Il mosaico ha una scacchiera per ogni partita che il torneo ha giocato contemporaneamente, non per ogni partita che il
parallelismo consente: con meno partite di così, le scacchiere si ingrandiscono. Una scacchiera la cui partita è finita
mantiene la posizione finale finché la partita successiva del suo posto non inizia lì: verso la fine di un torneo le
scacchiere restano al loro posto, ciascuna con la fine della sua ultima partita. Quando le scacchiere richiederebbero
una barra di scorrimento, il mosaico toglie larghezza alla partita in primo piano, fino a lasciarle il 40 % della
pagina.

Sotto la scacchiera: il contatore delle 50 mosse (semimosse dall'ultima cattura o mossa di pedone, su 100), la
differenza di materiale con i pezzi che una parte ha in più, e i pezzi rimasti, marcati *TB* quando l'aggiudicazione
con le tablebase può terminare la partita; *Dettagli sotto le scacchiere* li aggiunge al mosaico. Sotto di essi, i
pulsanti per scorrere le mosse (si veda [Le scacchiere e i loro pulsanti](#le-scacchiere-e-i-loro-pulsanti)): la
partita in primo piano, o una scacchiera staccata, si può riportare indietro mentre prosegue (anche con ← → Inizio
Fine, un clic su una mossa dell'elenco o sulla curva), con la posizione precedente mostrata e la sua mossa segnata
nell'elenco e sulla curva; *Torna alla mossa attuale* (o Fine, o un clic sull'ultima mossa) la riporta a seguire la
partita, come avviene a ogni nuova partita.

*Frecce* (attivo per impostazione predefinita) disegna la mossa a cui pensa il lato che muove nel colore del suo
motore e la risposta che si aspetta, più chiara, nel colore dell'avversario, sulla scacchiera in primo piano e su
quelle staccate (non sul mosaico), quando mostra la mossa attuale. In un gauntlet, *Motore testato in basso* (attivo
per impostazione predefinita) mostra ogni nuova partita dal lato del motore testato; ruotare la scacchiera (F, o il suo
pulsante) la capovolge comunque fino alla partita successiva. *Stacca* apre una scacchiera in una finestra propria. Un
clic destro su una scacchiera termina la sua partita con un risultato (si veda [Modificare un torneo in
corso](#modificare-un-torneo-in-corso)). *Schermo grande* mostra la partita seguita a tutta finestra (si veda [Schermo
grande](#schermo-grande)).

### Schermo grande
<!-- en: big-screen 14c8f0d6 -->

Per una televisione, un circolo o uno stream, *Schermo grande* (nella scheda *Diretta*, su una scacchiera staccata, o
nella tavolozza dei comandi) mostra una partita a tutta finestra, chiaro su nero: i nomi dei giocatori e gli orologi a
caratteri grandi (il lato che muove e il suo orologio che scorre in giallo, un orologio sotto i dieci secondi in rosso),
la barra di valutazione, la valutazione, la profondità e la velocità della ricerca, l'ultima mossa incorniciata sulla
scacchiera e scritta in grande, l'apertura, le linee dei motori (*Linee*, attivo per impostazione predefinita: quella
del lato al tratto mentre cerca, in giallo, quella dell'altro dalla sua ultima mossa, al massimo due righe ciascuna),
il verdetto delle tablebase appena conoscono la posizione, e le mosse a caratteri grandi, con l'ultima segnata; il risultato sopra la scacchiera
quando la partita è finita. Il suo testo segue la dimensione della finestra e ha una dimensione propria (*A-* / *A+*,
o i tasti + e -). Mostra la partita seguita, o passa da una partita in corso all'altra ogni N secondi (*Ogni partita a
turno*), o segue *La più interessante*: la più vicina alla parità, la più lunga tra quelle altrettanto vicine, tenuta
finché resta tale. I controlli compaiono per tre secondi quando il mouse si muove (il puntatore si nasconde con essi);
← e → cambiano partita, F11 porta la finestra a schermo intero, Esc esce. Una scacchiera staccata spostata su un altro
schermo (la televisione) lo mostra nella sua finestra, con F11 che porta quella finestra a schermo intero mentre la
finestra principale continua; agganciata nella finestra principale, lo mostra la finestra principale.

### Partite
<!-- en: games ba4a9604 -->

Le partite terminate con la loro apertura (codice ECO e nome), e una scacchiera di riproduzione: i pulsanti sotto di
essa, ← → Inizio Fine e F, o un clic su una mossa o sul grafico; gli stessi dettagli sotto di essa e lo stesso grafico
della partita che in *Diretta* (si veda [Il grafico della partita](#il-grafico-della-partita)), dai campi con cui è stato
scritto il PGN: un grafico il cui campo il torneo non ha scritto si trova nel menu `⋯` del grafico della partita, in
grigio, e lo dice con un pulsante verso le opzioni PGN della configurazione.

**Filtri**: per risultato (vittorie, patte, sconfitte, sconfitte per tempo, crash e mosse illegali, aggiudicazioni, PV
errate, e le partite di un'apertura segnalata come sbilanciata quando la configurazione le cerca); per ciò che dicono
le valutazioni (i motori sono in disaccordo di N pedoni per 3 mosse ciascuno di fila, la valutazione di un motore
oscilla di N pedoni da una sua mossa alla successiva, chi ha perso pensava di essere N pedoni meglio; la partita si apre
in quel momento); e per apertura (un codice ECO o il suo inizio, un intervallo come `B20-B99`, o parole del nome).

**Esportazione** di una, di tutte o delle partite filtrate: *Esporta tutto…* propone `<name>.pgn` accanto alla
cartella del torneo; i file PGN propri del torneo vengono rifiutati come destinazione. *Esporta per una lista di
rating…* scrive le partite come le inviano i tester delle liste di rating (per esempio CCRL):
`[Tester YYYY-MM-DD] Event (hash NMB) (book X) (egtb N-man).pgn`, anche uno zip se richiesto; i giocatori nominati
come li scrivono le liste, `<engine> 64-bit 4CPU` (modificabile per ogni partecipante), i turni rinumerati, i tag
`Event` e `Site` impostati, le partite annullate e i duplicati esclusi, e anche quelle perse per crash o blocco a meno
che non si tolga la spunta; il `PlyCount` di una partita persa per mossa illegale conta solo le mosse scritte. Il
tester e il sito vengono ricordati.

*Log del motore* apre il log di una partita che ne ha uno (si veda [File](#file)). Un clic destro su una partita la
rigioca, la annulla o ne fissa il risultato (si veda [Modificare un torneo in corso](#modificare-un-torneo-in-corso)).

### La scheda Aperture
<!-- en: the-openings-tab c51dd29a -->

Risultati per posizione di partenza: le sue coppie di partite, il punteggio del Bianco, le patte, e quante coppie il
Bianco ha vinto due volte, il Nero ha vinto due volte (l'apertura favorisce un colore) o un motore ha vinto due volte
(distingue i motori), con la lunghezza media. Ordinabili per qualsiasi colonna, filtrate sulle sbilanciate, sulle
patte o sulle decisive, o su quelle *Segnalate come sbilanciate durante le partite* (si veda [Aperture](#aperture) nella
configurazione: marcate `!`, il loro numero accanto al conteggio, con le aperture sostituite). *Esporta come EPD…*
scrive le posizioni mostrate, per conservarle o per ripulire un libro, con *Senza le sbilanciate* (attivo per
impostazione predefinita, mostrato appena un'apertura viene segnalata) che esclude quelle segnalate. Un clic mostra la
posizione e le sue partite. In un match i cui *Colori* sono fissati, ogni partita ha la propria apertura: si contano le
partite, e le colonne e i filtri sulle coppie non vengono mostrati.

### Pannelli e layout
<!-- en: panels-and-layouts 9ed9b915 -->

Ogni scheda è un pannello. Ne trascini uno per la sua linguetta per agganciarlo a un lato di un altro pannello o come
scheda accanto ad esso, o lo rilasci altrove per farlo fluttuare (anche su un secondo schermo su Windows e Linux/X11,
non su Wayland né con il rendering software). La partita seguita in *Diretta* si scompone nei pannelli *Scacchiera*,
*Giocatori*, *Ricerche*, *Mosse* e *Grafico*; le parti che non hanno un pannello aperto restano accanto al mosaico in
*Diretta*, e le scacchiere staccate si agganciano come gli altri pannelli. Chiuda un pannello con la x sulla sua
linguetta; lo faccia tornare da *Layout* > *Pannelli*, o con *Mostra: …* nella tavolozza dei comandi, e torna agganciato.

*Layout* propone anche dei layout già pronti (*Schede*, come per impostazione predefinita; *Segui una partita*: la
scacchiera a sinistra, i giocatori, le ricerche e il grafico a destra, la classifica sotto di essi; *Torneo grande*: il
mosaico accanto alla classifica; *Trasmissione*: una scacchiera grande con i giocatori, le ricerche e la classifica),
*Salva il layout come…* (i suoi, per nome, conservati in `layouts.json` nel profilo), *Elimina* e *Layout
predefinito*. Un pannello portato fuori dallo spazio di lavoro resta sullo schermo nelle altre pagine; la disposizione
viene conservata tra una sessione e l'altra.

### Uso del processore
<!-- en: processor-use e5234cbe -->

Mentre si giocano le partite, il tempo di processore dei processi di ogni motore (compreso il motore dietro un
adattatore WinBoard) viene misurato a ogni `go` e a ogni mossa. La Panoramica mostra, per ogni motore, i core che tiene
occupati mentre pensa e la quota di un core che usa mentre pensa il suo avversario, e avvisa quando un motore usa
chiaramente più core dei suoi `Threads`, o pensa sul tempo del suo avversario (un ponder non richiesto, un thread in
background): ciò che rende una partita sleale verso l'avversario e verso le altre partite in corso. Gli servono 20 s di
ciascuno per dirlo, e conta ogni partita giocata, nella finestra o in modalità headless (`--run`): ciò che hanno usato
i motori di ogni partita viene scritto in `processor.tsv` nella cartella del torneo, così una ripresa lo conserva. Si
limita ad avvisare; non decide mai una partita.

### Pausa, arresto e ripresa
<!-- en: pause-stop-and-resume 83170038 -->

**Pausa** non avvia nuove coppie di partite. Le partite in corso arrivano alla fine, e così la seconda partita di una
coppia la cui prima partita è iniziata, quindi una pausa non butta mai via un risultato. **Riprendi** continua.
**Ferma** o termina prima le partite in corso, o si ferma subito (le partite interrotte non vengono contate e saranno
rigiocate). Mentre le partite in corso finiscono non ne inizia nessun'altra, nemmeno la seconda partita di una coppia
(giocata quando il torneo viene ripreso), e **Riprendi** annulla l'arresto.

Un torneo fermato da un motore dice quale nella sua intestazione e nella pagina Tornei, sotto *Da sistemare*:
*Interrotto: Alpha non è riuscito ad avviarsi: …* (dopo il suo ultimo tentativo), o *Alpha è andato in crash o non
risponde più (partita 12)* (senza *Riavvia un motore che va in crash*), con *Apri il motore* e *Apri il log*.

**Ogni torneo riprende esattamente da dove si è fermato**, dopo un arresto, una finestra chiusa, un crash o
un'interruzione di corrente: nessuna partita va persa e nessuna viene giocata due volte, e una coppia di partite giocata
a metà viene completata con la stessa apertura e gli stessi colori. *Riprendi* nella pagina Tornei lo prosegue, con
le statistiche delle partite già giocate: risultati, e profondità, tempo per mossa e NPS dei motori riletti dai
commenti delle mosse (NPS solo quando il PGN lo registra, *nps* in *PGN e varie*). Quando il programma è terminato
mentre un torneo era in corso (un crash, un'interruzione di corrente, un riavvio, o l'uscita mentre era in corso),
l'avvio successivo lo riprende da solo, e la coda prosegue dopo di esso: *Riprendi all'avvio il torneo che era in
corso*, in **Impostazioni**, attivo per impostazione predefinita. Un torneo in pausa o fermato la aspetta, e
`--autostart` avvia invece la configurazione salvata. Un partecipante il cui programma è stato ricompilato o è sparito
da quando è entrato viene nominato nell'intestazione del torneo ripreso, con *Continua* e *Pausa*: le sue prossime
partite vengono giocate dal programma com'è ora, con le opzioni che il torneo gli ha dato.

### Più tornei insieme
<!-- en: several-tournaments-at-once f99b6220 -->

Più tornei possono giocare fianco a fianco: un gauntlet accanto a un SPRT, due gauntlet alla volta. *Avvia* nella
pagina *Nuovo torneo* ne avvia un altro mentre altri giocano; *Riprendi* ne riprende uno accanto a essi. Ogni torneo
gioca in un processo proprio (`rookstudio --run <folder>` guidato dalla finestra), quindi un crash fa cadere solo
quel torneo, e la finestra, le sue verifiche dei motori, i test rapidi e le suite di test non aspettano più la fine di
un torneo.

Lo spazio di lavoro ha **una scheda per ogni torneo aperto**, sopra la sua intestazione: un punto mentre gioca (un
segno di pausa mentre è in pausa), il suo stato al passaggio del mouse, una croce per chiudere quello che non gioca. I
pannelli mostrano la scheda scelta; la tavolozza dei comandi elenca le altre (*Mostra: …*, *Pausa*, *Riprendi*). Un
torneo terminato aperto dall'elenco prende la scheda di uno solo consultato. La pagina Tornei ha una scheda per ogni
torneo che gioca, con il suo avanzamento, chi è in testa, *Apri* e *Pausa*, e sotto il suo **peso**, i core che le sue
partite usano su quelli che può usare, e ciò che attende la sua prossima partita; la barra *Core* in alto mostra la
parte di ogni torneo (e quella della pagina Scacchiera), e quanti core i tornei condividono. Il *Log* mostra le righe
di un torneo, della finestra, o tutte (ogni riga di un torneo riporta il suo nome); le righe di un torneo sono anche
conservate in `rookstudio.log` nella sua cartella.

**Condividere la macchina**: i tornei che giocano condividono un budget di core, impostato in **Impostazioni** (*Core
per i tornei*: i core fisici meno uno per impostazione predefinita). Ciascuno riceve prima l'equivalente di una
partita finché il budget lo permette, a partire dal peso maggiore; il resto va secondo il peso (un torneo di peso 2
riceve il doppio dei core di uno di peso 1), nessuno oltre il proprio parallelismo, e ciò che uno non può prendere va
agli altri. Una partita conta come i `Threads` del maggiore dei suoi due motori: uno pensa mentre l'altro aspetta. Un
torneo in pausa tiene solo ciò di cui hanno bisogno le sue partite in corso e le seconde partite delle loro coppie.
Una quota più piccola non interrompe mai una partita: il torneo gioca meno partite dalla successiva. Un torneo da solo
gioca tante partite quante ne dice il suo parallelismo.

**Memoria**: una partita parte solo quando l'`Hash` dei suoi due motori, e ciò che ogni processo di motore occupa in
più (64 MB, e 8 MB per thread), entrano in ciò che le partite in corso lasciano del budget di memoria (*Memoria per i
motori* in **Impostazioni**, il 75 % della memoria installata per impostazione predefinita), condiviso tra i tornei.
Il riepilogo della configurazione dice quante partite il budget permette di giocare insieme, e la scheda
*Affidabilità* della pagina Tornei quando delle partite attendono memoria.

**Core fuori dai tornei**: la stessa scelta dei *Core* di un torneo, nelle **Impostazioni**, per i motori avviati fuori
da un torneo: quelli delle pagine Scacchiera, Allenamento e Gioca (analisi, partite, allenamento), il bot Lichess, la
console dei motori e le suite. Ogni motore la prende al suo avvio; un motore già avviato mantiene i suoi core.

**GPU**: un motore segnato *Usa una GPU* sulla sua scheda (un motore a rete come Lc0) conta rispetto alle *GPU* di
**Impostazioni**: non giocano insieme più motori di questo tipo di quante GPU ci sono, in un torneo e tra tornei,
mentre le altre partite giocano accanto a essi. Il riepilogo della configurazione dice quante partite con un motore GPU
ciò permette, e avvisa quando non è contata nessuna GPU, o quando una partita tra due motori GPU richiede più GPU di
quante ne abbia la macchina (allora gioca da sola).

**Lasciarli in corso**: chiudere la finestra mentre dei tornei giocano chiede cosa fare. *Lasciarli in corso e uscire*
(la scelta predefinita) lascia ciascuno a giocare nel suo processo; la finestra li mostra di nuovo, al punto in cui
sono, al suo avvio successivo. *Ferma ed esci* li ferma, ciascuno da riprendere esattamente da dove si è fermato. Il
test rapido si ferma in entrambi i casi. Un torneo il cui processo non c'è più all'avvio successivo (un riavvio, un
crash) viene ripreso come qualsiasi torneo interrotto. La trasmissione della scheda *Trasmissione* gira nella
finestra, per il torneo mostrato: per una trasmissione che continui senza la finestra, avvii il torneo da un terminale
con le opzioni di trasmissione (si veda [Modalità headless](#modalità-headless)).

### Un motore che non parte
<!-- en: an-engine-that-cannot-start 26c20dee -->

Una notte lasciata da sola non si ferma per un motore. Un motore che non parte (un programma spostato o ricompilato,
un file di rete mancante, un disco sparito) viene riprovato tre volte, a 10 s di distanza; poi le sue partite vengono
messe da parte e le altre partite proseguono. Viene riprovato ogni 5 minuti, una partita alla volta, e le sue partite
tornano appena parte. L'intestazione del torneo e la pagina Tornei (sotto *Da sistemare*) dicono quale motore,
l'errore, e propongono:

- **Riprova**: subito, invece che al prossimo tentativo (dopo aver sistemato il programma, per esempio).
- **Ritira…** e **Sostituisci…** (gironi all'italiana, gauntlet e incontri a squadre): il pannello delle modifiche
  della scheda Calendario, impostato per quel motore, con l'impatto mostrato prima che qualcosa cambi.
- **Log del motore**: `logs/start-<engine>.log` nella cartella del torneo, ciò che è stato inviato ai motori del suo
  ultimo tentativo e ciò che hanno risposto, compreso il loro output degli errori (spesso il motivo: una libreria o un
  file di rete non trovati).

Il log e la notifica del desktop dicono quando un motore viene messo da parte. Il torneo si ferma solo quando non resta
nulla da giocare senza i motori messi da parte, dopo un ultimo tentativo per ciascuno; il suo stato e la notifica
alla fine lo dicono (*Fermato: non resta nessuna partita da giocare senza …*), e la coda prosegue con il torneo
successivo. *Riprendi* riprova ogni motore da capo. Una pausa trattiene i tentativi. *Ferma il torneo quando un motore
non parte*, in *PGN e varie* della configurazione, lo ferma invece subito, una volta esauriti i tentativi.

### Modificare un torneo in corso
<!-- en: changing-a-running-tournament aebe63e2 -->

Il pannello **Modifica il torneo** della scheda *Calendario* funziona senza fermare nulla: le partite in corso
proseguono e nessuna partita giocata va persa. Ogni modifica mostra il suo impatto prima di essere applicata.

- **Aggiungi un motore**: gioca i cicli già iniziati (*Recupera*) o entra dal ciclo successivo.
- **Ritira un motore**: le sue partite rimanenti vengono eliminate; le sue partite giocate fin qui contano o no.
- **Sostituisci un motore**: le sue partite smettono di contare e vengono rigiocate dal nuovo motore.
- **Numero di cicli**: di più o di meno.
- **Rigioca partite**: tutte le partite di un motore, o le sconfitte per tempo e i crash.
- Clic destro su una partita (qui, o nella scheda *Partite*): rigiocarla, annullarla (senza rigiocarla), o fissarne il
  risultato.

Un motore aggiunto o entrato come sostituto gioca con le impostazioni del torneo (la sua cadenza, Hash e Threads,
mostrati sotto il motore), o con *Impostazioni proprie*: Hash, Threads, quota del tempo (o nodi, profondità), come le
impostazioni proprie di un partecipante nella pagina *Nuovo torneo*. Un torneo creato prima della 0.6.6 non registrava
le sue impostazioni: le sostituiscono quelle del suo primo motore, che potevano essere le impostazioni proprie di quel
motore.

In un incontro a squadre un motore aggiunto entra nella squadra scelta e gioca contro ogni motore dell'altra squadra;
scacchiera per scacchiera non si può aggiungere un motore (la sua scacchiera non avrebbe avversario): ne sostituisca
uno invece. Un sostituto prende la squadra e la scacchiera del motore che sostituisce; più cicli abbinano i motori che
giocano ancora (scacchiera per scacchiera, sulle scacchiere del primo ciclo). Le partite giocate da un motore ritirato
o sostituito contano ancora per la sua squadra, a meno che non vengano annullate.

**Fissa il risultato** decide una partita che il programma non ha saputo decidere bene: un blocco che non ha
rilevato, un finale vinto in cui i motori girano a vuoto, una partita finita per un motivo sbagliato. Scelga 1-0, ½-½
o 0-1 e indichi un motivo; i punti che sposta vengono mostrati prima che *Fissa il risultato* lo applichi. La
classifica, la tabella incrociata, i rating e la checklist dell'invio contano il nuovo risultato (un'aggiudicazione:
una sconfitta per tempo cambiata in patta non conta più come tale); la scheda *Partite* la segna con un `*`, con il
tooltip che indica il motivo e come è finita la partita giocata, e *Torna al risultato giocato* torna indietro. Una
partita in corso si termina allo stesso modo: clic destro sulla sua scacchiera nella scheda *Diretta*, *Termina con un
risultato* (anche nella tavolozza dei comandi per la partita seguita). Il motore al tratto viene fermato, fastchess
termina subito la partita e questa conta con il risultato scelto; il motore riparte per la sua partita successiva.
Richiede *Riavvia un motore che va in crash* (configurazione, *PGN e varie*, attivo per impostazione predefinita).

Le partite annullate e i risultati fissati a mano restano nei file PGN e nel diario come sono stati giocati: ai file
PGN si aggiunge soltanto. Ciò che legge le partite li applica: le partite annullate vengono escluse, e un risultato
fissato a mano compare in ogni esportazione (*Esporta la partita…*, *Esporta tutto…*, *Esporta per una lista di
rating…*, l'esportazione degli scontri diretti della pagina *Classifiche*, il file di *Aggiungi anche ogni partita a*)
con `[Termination "adjudicated by the operator"]` e il motivo in un commento prima del risultato. **Annulla l'ultima
modifica** viene proposto finché non inizia la partita successiva: sotto la modifica non è ancora stato giocato nulla,
quindi può essere annullata esattamente (le partite già in corso quando è stata fatta vengono conservate). Un risultato
fissato a mano si può annullare finché è l'ultima modifica, che siano state giocate partite da allora o no (in
un'eliminazione diretta, i cui turni successivi dipendono dai risultati, finché non inizia la partita successiva); la
scheda *Partite* propone anche *Annulla* accanto alla partita.

### Coda e rilancio
<!-- en: queue-and-relaunch 06904b6c -->

La **Coda** nella pagina Tornei contiene tornei da giocare uno dopo l'altro: quando uno finisce da solo, parte il
successivo (non dopo un arresto o un errore, né mentre *Metti tutto in pausa* trattiene la coda). Con *Avvia quando ci
sono core liberi*, il successivo parte accanto a quelli che giocano appena il budget di core supera ciò che essi
possono prendere, ciascuno al suo parallelismo. Si possono riordinare o rimuovere, e avviare subito il primo quando non
è in corso nulla. La pagina Tornei dice quando finisce il torneo in corso (*Finisce verso HH:MM (tra …)*) e quando
finisce l'intera coda, ogni torneo in coda con la sua durata e, finché le durate di quelli che lo precedono sono note,
quando parte; i tornei la cui durata non si può conoscere (un SPRT senza massimo, nodi o profondità per mossa) vengono
contati a parte.

**Rilancia con…** su un match terminato (nella sua intestazione, o sotto *Ultimi terminati* nella pagina Tornei) lo
rigioca con un altro motore A, tipicamente la versione successiva, contro lo stesso motore B, con le altre
impostazioni del match (quelle della pagina *Nuovo torneo* per un match avviato da una versione precedente, che non le
conservava).

**Clona** (nell'intestazione di un torneo, sotto *Ultimi terminati* e in *Tutti i tornei* nella pagina Tornei) apre
la pagina *Nuovo torneo* compilata con la configurazione di quel torneo, qualunque sia il formato: i partecipanti con le
loro impostazioni, la cadenza, le aperture, l'aggiudicazione e il resto, ogni valore com'è stato giocato. I suoi
profili sono indicati per nome, e un profilo modificato da allora è segnato come cambiato per questo torneo. Cambi ciò
che deve essere diverso (un'altra cadenza, la versione successiva di un motore, un altro libro), poi **Avvia** o *Metti
in coda*. Anche un torneo ancora in corso si può clonare; uno avviato da una versione precedente, che non ne conservava
la configurazione, no.

### Verificare i finali con le tablebase
<!-- en: checking-the-endgames-against-the-tables fb5b1e89 -->

Il menu di un torneo finito, un clic destro sulla sua intestazione o sulla sua riga nella pagina Tornei (o **Ctrl+K**),
ha *Verifica i finali con le tablebase*: le partite arrivate a sette pezzi o meno, ogni risultato confrontato con ciò
che dicono le tablebase. La risposta arriva in un riquadro sotto l'intestazione del torneo, "12 partite sono arrivate a
sette pezzi o meno: 3 vittorie lasciate sfuggire (Alpha: 2, Bravo: 1), 1 posizione persa tenuta, 2 patte aggiudicate in
una posizione vinta", con una riga per ogni rilievo, e *Apri* che mostra la sua partita nella scheda *Partite* alla
mossa di cui si tratta:

- **una vittoria lasciata sfuggire**: una mossa di un motore dopo la quale le tablebase non gli danno più la vittoria
  (una patta, o la vittoria dell'altro lato); **una patta lasciata sfuggire**: una mossa di un motore dopo la quale
  danno la vittoria all'altro lato;
- **una posizione persa tenuta**: una partita patta per regolamento (una triplice ripetizione, la regola delle
  cinquanta mosse) mentre alla sua fine le tablebase danno ancora la vittoria a un lato;
- **una patta aggiudicata in una posizione vinta**, dalla regola di patta del torneo o dal suo numero massimo di mosse,
  e **una vittoria aggiudicata contro le tablebase**, dalla sua regola di abbandono. L'aggiudicazione delle tablebase
  stesse concorda con esse; una partita persa per tempo, per una mossa illegale o per un crash viene giudicata solo
  sulle sue mosse.

Per ogni partita vengono chieste poche posizioni: la prima che le tablebase sanno giudicare e l'ultima, e quando i loro
verdetti differiscono, una bisezione tra le due fino alla mossa che l'ha cambiato (circa dieci posizioni per un finale
lungo). Prima le sue tablebase sul disco (si veda [Tablebase per i finali](#tablebase-per-i-finali)), poi le risposte che
Lichess ha dato in precedenza, conservate nel suo profilo, poi le tablebase a 7 pezzi di Lichess per il resto, una volta
autorizzate: per questa verifica, sempre, o non ora (il FEN di ogni posizione va a tablebase.lichess.ovh, senza
account), una richiesta alla volta, ogni risposta conservata per sempre. Senza di esse, le partite che le tablebase del
suo disco non sanno giudicare vengono contate come non giudicate. Niente della pagina del torneo cambia prima del clic.

## Classifiche
<!-- en: ratings 3e4be48f -->

La pagina **Classifiche** calcola rating di massima verosimiglianza (il modello logistico, le patte come mezzo punto,
come fa Ordo per impostazione predefinita) su tutte le partite di tutti i tornei del profilo, e dei file PGN importati.
I motori sono identificati dal loro nome. Le partite contate si possono restringere in cima alla pagina, per ogni
scheda:

- una cadenza, un gruppo della libreria dei motori (le partite tra i suoi motori), gli ultimi 30 o 365 giorni;
- *Partite importate*: le partite dei file PGN elencati in *File PGN…* (il download di una lista Elo, le partite di un
  altro programma), lette dalle loro intestazioni; i loro motori sono riconosciuti dai nomi che dà loro il PGN, e un
  nome che è quello di un motore della libreria, maiuscole e spazi a parte ("stockfish  17" per "Stockfish 17"), è quel
  motore: le sue partite contano come quelle del motore e il suo Elo di riferimento può ancorarle. Nulla di più
  approssimativo viene applicato da sé: "Stockfish 17 64-bit" resta un motore separato finché non dice quale motore è
  in *Giocatori PGN…* (accanto al conteggio dei motori della libreria, o in *File PGN…*). Quella finestra elenca i
  giocatori che non sono un motore della libreria per nome, con una ricerca: per ciascuno, *Un motore a sé* (il
  predefinito) o un motore della libreria. Un nome che hanno due motori della libreria, maiuscole a parte, viene
  mostrato nel colore di avviso perché lei scelga; un motore probabile (il cui nome è l'inizio di quello del giocatore)
  viene suggerito come *Forse …?*, mai applicato. La finestra si apre da sola dopo l'aggiunta di un file PGN quando c'è
  qualcosa da decidere. Le scelte, compreso un motore a sé, vengono conservate con il motore (seguono una
  ridenominazione) e valgono per ogni file PGN e per le liste Elo importate per l'Elo di riferimento; le partite vengono
  rilette con esse quando la finestra si chiude. La lista Elo dice quanti motori della libreria contengono i file PGN,
  il suo tooltip quali;
- *Ancora*: la media a 0, o un motore a un rating fisso (per impostazione predefinita il primo motore con un Elo di
  riferimento).

### Lista Elo
<!-- en: rating-list c726b55e -->

La lista, con un numero minimo di partite. Oltre a Elo, ± e partite, ogni motore mostra il suo punteggio, le sue
vittorie (+), patte (=) e sconfitte (−), la sua percentuale di patte, *Avv.*: il rating medio degli avversari che ha
incontrato, partita per partita, *LOS*: la probabilità che sia più forte del motore successivo della lista, calcolata
dai due rating e dalla covarianza dei loro errori (approssimata oltre i 1000 motori, come dice il suo tooltip), e
*Distacco*: i suoi punti Elo in più rispetto al motore successivo. Un clic sull'intestazione di una colonna ordina per
essa (# mantiene il posto per rating); un clic destro mostra o nasconde le colonne (*Distacco* è nascosta all'inizio).
Un clic su un motore apre la sua scheda.

*Copia* come testo o BBCode, con *Con intestazione* per mettere sopra la lista l'intestazione descritta sotto.
*Esporta…*: CSV con tutte le colonne; una pagina HTML (chiara o scura) e Markdown (una tabella che GitHub e i forum
mostrano come tale), entrambe aperte da un'intestazione che dice come è stata fatta la lista: i tornei e i file PGN
contati, le partite con le vittorie del Bianco e del Nero, le patte e il punteggio del Bianco, l'ancora, i filtri, il
numero minimo di partite, la data e la versione; e *Partite per Ordo…*: le partite contate come un PGN di sole
intestazioni, che Ordo e BayesElo leggono (`ordo -p ratings.pgn -o ratings.txt`).

### Scheda del motore
<!-- en: engine-card 80442e81 -->

La scheda di un motore: il suo rating, i suoi risultati complessivi e per cadenza, le sue sconfitte per tempo, i crash
e le mosse illegali (ogni partita si apre nel suo torneo), i suoi tornei (ciascuno si apre), la sua profondità media,
il tempo per mossa e gli NPS letti dai commenti delle mosse, e il suo rating dopo ogni torneo. La pagina *Motori* vi
porta con *I suoi risultati…*.

### Scontri diretti
<!-- en: head-to-head 1021ba2f -->

Due motori l'uno contro l'altro: il punteggio, Elo e LOS, i conteggi pentanomiali delle coppie di cui hanno giocato
entrambe le partite, per cadenza e per torneo, le loro partite (ciascuna si apre nel suo torneo) ed *Esporta le
partite…*.

### Avanzamento
<!-- en: progress e2ea28fc -->

Il rating dei motori spuntati dopo ogni torneo che hanno giocato, su un asse temporale: le versioni di un motore una
accanto all'altra.

## Trasmissione
<!-- en: broadcast c2f489e7 -->

La scheda *Trasmissione* di un torneo in corso lo pubblica mentre gioca; l'istantanea viene aggiornata due volte al
secondo. *Partita mostrata* sceglie la partita inviata a TLCS e alla pagina web: automatica, o quella scelta nella
scheda *Diretta*.

### File in diretta
<!-- en: live-files 09341896 -->

Scritti in modo atomico in una cartella a sua scelta, da pubblicare dove vuole (FTP, rsync, un sito web): `live.pgn`
(le partite in corso), `standings.html` (classifica e tabella incrociata), `tournament.json` (tutto, per gli script).

### Server TLCS
<!-- en: tlcs-server 712f28cb -->

Porta UDP, 16001 per impostazione predefinita: il protocollo del Tom's Live Chess Server, così TLCV e gli altri
visualizzatori TLCS possono seguire il torneo (scacchiera, orologi, PV, tabella incrociata e partite giocate). È
verificato con node-tlcv. *Una porta per partita* mette ogni partita in contemporanea su una porta propria: la partita
n. 1 della scheda *Diretta* sulla porta UDP, la n. 2 sulla successiva, e così via. Ogni porta si apre quando inizia la
sua partita, con i propri limiti di client e di accessi, e riceve la tabella incrociata dopo ogni partita; *Partita
mostrata* allora non si applica.

### Pagina web
<!-- en: web-page bc743ffc -->

Porta TCP: una pagina servita da RookStudio stesso, per qualsiasi browser sulla rete, in sola lettura e aggiornata
ogni secondo. La partita seguita (la prima in corso, o quella cliccata) è al centro: la scacchiera con l'ultima mossa,
un re sotto scacco, le coordinate e le frecce; l'orologio di ogni giocatore a caratteri grandi; la valutazione di ogni
motore a caratteri grandi con chi sta pensando, la sua ricerca a riquadri (profondità/profondità selettiva, nodi,
velocità, tempo, accessi alle tablebase, hash) e la sua linea di gioco; e le mosse, con le mosse di libro in corsivo.
Scorra le mosse con le frecce sotto la scacchiera o i tasti ← → (▶ oltre l'ultima mossa torna alla partita mentre
viene giocata), ruoti la scacchiera con ⇅ o F, e copi il PGN della partita o il FEN della posizione.

Accanto alla partita, delle schede mostrano la classifica e la tabella incrociata, i grafici della partita seguita, la
ricerca di ogni motore in media per mossa con le sue anomalie, le prossime partite del calendario (un sistema svizzero
o un'eliminazione diretta abbina i turni successivi man mano), le statistiche e le anomalie delle partite giocate, e
l'evento. Ogni partita in corso è mostrata sotto, con una piccola barra di valutazione accanto a ogni giocatore.
*Moves* alterna le mosse tra lettere (Nf3) e figurine (♘f3), e il tema segue il sistema o è impostato su chiaro o
scuro; il browser ricorda queste scelte. La pagina non carica nulla da altrove e funziona sui telefoni. *Download the
games (PGN)* dà il file PGN del torneo, fino all'ultima partita registrata. `state.json`, che la pagina legge, contiene
tutto per gli script. I loghi dei motori (si veda [Aspetto](#aspetto)) compaiono accanto ai loro nomi, come piccole
immagini PNG che il programma ne ricava e serve da sé; la pagina conosce solo quelli dei motori del torneo.

### lichess
<!-- en: lichess 920e12d1 -->

Una trasmissione lichess, con la scacchiera, la barra di valutazione e la chat di lichess, per chiunque su internet.
Richiede un token API personale con il permesso `study:write` (*Crea un token su lichess…*), conservato solo in
`settings.json` nel profilo, salvato quando si lascia il suo campo. Senza un turno indicato, viene creata una
trasmissione con il nome del torneo, non elencata a meno che non sia spuntato *Elencata tra le trasmissioni di
lichess*; il suo link viene mostrato quando è in onda. Altrimenti le partite vanno al turno di cui si indica l'URL o
l'id (una trasmissione alimentata da invii, non da un URL sorgente). Le partite in corso vengono inviate ogni 8
secondi con i loro orologi, e ogni partita terminata una volta; un turno contiene 64 partite, dopo di che viene creato
il turno successivo della stessa trasmissione. Vengono inviate solo le partite terminate dopo che è stata attivata;
`lichess.json` nella cartella del torneo ricorda dove sono andate, così un torneo ripreso continua la stessa
trasmissione. lichess tiene solo gli orologi di ciò che riceve (scarta il `[%eval]` e il testo dei commenti delle
mosse): la sua barra di valutazione è la sua, e le valutazioni dei motori lì non compaiono.

La connessione usa Mbed TLS, integrato nel programma, e si fida solo dei certificati radice che firmano lichess.org
(Google Trust Services) e di quelli di Let's Encrypt (oltre a quelli di GitHub, per i motori, e a quelli di Amazon, che
firmano i certificati di Hugging Face, per i modelli di Maia-3 e dell'assistente). Passa per il proxy HTTP indicato da
`HTTPS_PROXY` (o `ALL_PROXY`), come `http://proxy.example:3128` o `http://user:password@proxy.example:3128`, tranne che
per gli host di `NO_PROXY`; anche su Windows il proxy viene da queste variabili, non dalle impostazioni di sistema. I
proxy SOCKS non sono supportati.

### La sua trasmissione su Lichess
<!-- en: your-own-lichess-broadcast 114edd02 -->

*Trasmetti su Lichess…*, nell'intestazione di un torneo che si gioca su questa macchina, apre un riquadro: il nome
della trasmissione (all'inizio quello del torneo), non elencata (per chi ha il suo link) a meno che non si scelga
*Pubblica: elencata su Lichess*, e cosa va a Lichess, il nome, il formato e la cadenza del torneo, e il PGN di ogni
partita. *Crea la trasmissione* chiede la prima volta al suo account collegato un permesso in più, creare studi e
trasmissioni (per questo si apre la pagina di Lichess), o collega l'account con quel permesso; il token incollato nella
scheda lichess qui sopra serve quando nessun account è collegato. Poi le partite vanno alla trasmissione come descritto
sopra, e un banner sotto l'intestazione dice quante ne sono state inviate e quando è stata inviata l'ultima, con *Apri
su lichess.org* e *Ferma*.

### Un incontro a squadre in onda
<!-- en: a-team-match-on-the-air fd32027f -->

Un incontro a squadre mostra il punteggio delle squadre ovunque: nell'intestazione della pagina web e sopra la sua
classifica (con il punteggio % della squadra A, Elo ± e LOS), in `standings.html` (le squadre, poi i motori di ogni
squadra contro quelli dell'altra), in `tournament.json` e `state.json` (`teams`, `team_elo`, `team_elo_error`,
`team_los`), e nella tabella incrociata TLCS, come una riga sotto la tabella ("Lynx 17½ - 18½ Otter · 48.6 % · Elo
-9.7 ± 31.2"). Le sue partite portano i tag `WhiteTeam` e `BlackTeam` nei file PGN, che le esportazioni conservano.

### Pubblicare la pagina web su internet
<!-- en: putting-the-web-page-on-the-internet ec2bc274 -->

La pagina web si può seguire da ovunque senza aprire una porta nel router: spunti *Pubblica su internet* sotto
*Pagina web* nella scheda *Trasmissione*. Mentre un torneo è in corso, RookStudio apre un tunnel SSH (libssh2,
integrato nel programma) verso un servizio di tunnel, che dà alla pagina un indirizzo https pubblico; non serve
installare nulla.

- *localhost.run* (il predefinito): gratuito, senza account. I suoi indirizzi cambiano ogni tanto, e la sua velocità
  è limitata; la pagina e il suo stato vengono inviati compressi, quindi questo conta poco. La sua chiave host è nota a
  RookStudio: una connessione a qualsiasi altra cosa viene rifiutata.
- *Un altro server SSH*: il suo host, porta e utente, e la porta che apre per la pagina (come chiederebbe
  `ssh -R REMOTE_PORT:localhost:PORT user@host`; 0 la lascia scegliere a lui). Si possono usare solo server che fanno
  entrare l'utente senza chiave né password (autenticazione "none"), e devono offrire curve25519-sha256, una chiave
  host RSA da 2048 a 4096 bit, e AES (GCM o CTR). La chiave del server viene accettata come fidata la prima volta e
  conservata nel profilo (`known_hosts.json`); se cambia, il tunnel si ferma e lo dice, e *Fidati della nuova chiave*
  serve per quando il proprietario del server conferma che è cambiata.

La scheda mostra lo stato (connessione in corso, in onda con il numero di connessioni, riconnessione, o un errore) e,
una volta noto, l'indirizzo pubblico con *Copia*, *Apri* (per vedere la pagina come la vedono gli spettatori) e un
codice QR per un telefono (lo clicchi per ingrandirlo). Il tunnel si riconnette da solo dopo un errore, aspettando un
po' di più ogni volta, e mostra il nuovo indirizzo se è cambiato. Si ferma con la pagina web o con il torneo.

Funzionano anche altri tunnel, avviati a parte: con quello di Cloudflare, per esempio, attivi la pagina web (qui porta
8080) ed esegua `cloudflared tunnel --url http://localhost:8080`; stampa un indirizzo come
`https://some-words.trycloudflare.com`. ngrok, tailscale funnel o un reverse proxy come nginx, anche sotto un percorso
proprio (`location /live/ { proxy_pass http://localhost:8080/; }`), funzionano allo stesso modo.

La pagina è in sola lettura: risponde solo a richieste GET per la pagina, il suo stato e il file PGN, mai a un file
nominato da una richiesta, e nulla in essa modifica il torneo. Ogni richiesta riceve una risposta a sé, 32 alla volta
al massimo, e deve arrivare entro un secondo e ricevere risposta entro dieci, così un visitatore lento o silenzioso non
blocca nessun altro; dietro il tunnel la connessione di ogni spettatore conta come una di queste: 40 vengono inoltrate
insieme, altrettante attendono il loro turno, e le successive vengono rifiutate; uno spettatore che invia più di quanto
la pagina accetti viene lasciato andare da solo. Due download del file PGN avvengono insieme, e al successivo viene
chiesto di riprovare un attimo dopo. Lo stato non viene mai messo in cache, nemmeno dal tunnel, così gli spettatori
vedono le partite mentre procedono; la pagina viene conservata dal browser e ricontrollata a ogni caricamento. Gli
spettatori mostrati nella scheda *Trasmissione* sono contati dalle richieste fatte dalle pagine, quindi il conteggio è
giusto anche dietro un tunnel.

Gli spettatori vedono il nome del torneo, i nomi dei motori, i loro rating, ricerche e anomalie, le aperture e il file
PGN delle partite giocate. Le cartelle e i file dei motori restano privati. In modalità headless:

```
rookstudio --run FOLDER --tunnel                      # localhost.run, the address printed on the console
rookstudio --run FOLDER --web 8080 --tunnel ssh://user@host[:port][/remote_port]
```

### Dove parlano gli spettatori
<!-- en: where-the-viewers-talk e66bf5c5 -->

La pagina non ha una chat propria; rimanda a dove si svolge la conversazione. Un *Link della chat* sotto *Pagina web*
(un invito Discord, un canale Twitch, una discussione di un forum; solo https, qualsiasi altra cosa viene rifiutata
con un messaggio sotto il campo) mette nell'intestazione della pagina un pulsante *Chat* che lo apre in una nuova
scheda. Mentre le partite vengono inviate a lichess, la pagina rimanda anche al turno su lichess, che ha la sua chat.

Un *ID del server Discord* aggiunge una scheda *Discord* accanto a *Event*, con il widget del server di Discord stesso
nel tema chiaro o scuro della pagina: il nome del server, i membri online, i suoi canali vocali e un pulsante *Join*,
non i messaggi. Il proprietario del server lo attiva in Server Settings, Widget ("Enable Server Widget"), che mostra
anche l'ID del server da copiare (da 17 a 20 cifre); con la Developer Mode attiva, un clic destro sull'icona del server
dà anche *Copy Server ID*. Il widget viene caricato da discord.com solo quando uno spettatore apre la scheda, e
Discord vede allora la visita di quello spettatore (il suo indirizzo, il suo browser, il suo accesso a Discord se ne ha
uno); senza un ID, la pagina non contatta nessuno tranne RookStudio. I link della chat e di lichess non inviano
nulla finché uno spettatore non li clicca, e allora nessun referrer. Un file di configurazione eseguito in modalità
headless (`--run SETUP.json`) prende entrambi da `web_chat_link` e `web_discord_id`.

## Modalità headless
<!-- en: headless-mode a3cec26b -->

```
rookstudio --run TOURNAMENT_FOLDER     # resume a tournament
rookstudio --run SETUP.json            # create one from a setup or template file, with the profile's engines
```

Non viene aperta nessuna finestra; la versione, poi l'avanzamento, vengono stampati sulla console, con i tentativi di
un motore che non parte, il motore messo da parte (con il suo log del motore) o tornato, come nella finestra, e la
classifica ogni 20 partite e alla fine (un incontro a squadre: i punteggi delle squadre, poi i motori di ogni squadra
contro quelli dell'altra), con la fine di un torneo accompagnata dalla riga delle copie della classifica (partite,
patte, cadenza, libro ed evento). **Ctrl+C** ferma dopo le partite in corso e il torneo può essere ripreso più tardi,
dalla riga di comando o dall'interfaccia grafica. Codici di uscita: 0 terminato, 1 errore durante il gioco, 2 niente da
eseguire, 3 fermato prima della fine (con Ctrl+C, o perché non resta nulla da giocare senza un motore che non parte).
Anche il budget di memoria e le GPU delle **Impostazioni** del profilo vi si applicano.

`--detach` lo gioca invece in background: il comando ritorna subito, e il torneo prosegue senza un terminale; la
finestra lo mostra (vi si collega) quando si apre con lo stesso profilo, e `--attach` parla con esso:

```
rookstudio --run FOLDER --detach         # in the background, on a local socket
rookstudio --attach FOLDER               # its control channel on the standard input and output
```

La finestra guida ogni torneo allo stesso modo: `--run FOLDER --control socket` (o `--control stdio`) lo gioca senza
stampare nulla, scambiando righe JSON con la finestra: gli eventi del torneo (il suo stato, ogni riga del diario, le
partite in corso mossa per mossa, ogni partita registrata, il suo log, la sua fine) e i comandi della finestra (pausa,
ripresa, arresto, modifiche, la fine di una partita, la sua quota della macchina con
`--allowance THREADS:MEMORY_MB:GPUS:ONE`). La prima riga in ogni direzione è un saluto,
`{"hello": {"protocol": 1, ...}}`; uno script tramite `--attach` riceve il saluto e gli eventi del torneo, e può
inviare comandi come `{"c": "pause"}`. Una sola finestra (o script) alla volta parla con un torneo; `--attach` lo
lascia quando il suo standard input finisce o il suo output non viene più letto, quindi uno script deve tenere aperto
il suo input mentre legge le risposte.

Il torneo può essere trasmesso nello stesso momento, come dalla scheda *Trasmissione*:

```
rookstudio --run FOLDER --tlcs 16001             # a TLCS server on UDP port 16001
rookstudio --run FOLDER --tlcs 16001 --tlcs-lanes  # one port per game: 16001, 16002…
rookstudio --run FOLDER --web 8080               # the web page on http://<this machine>:8080/
rookstudio --run FOLDER --tunnel                # the web page on the internet (serves it too, --web's port or 8080)
rookstudio --run FOLDER --live-files [DIR]       # live.pgn, standings.html, tournament.json ("live" by default)
rookstudio --run FOLDER --lichess new            # a new lichess broadcast; or --lichess ROUND_URL|ROUND_ID
```

`--lichess` prende il token dalla variabile d'ambiente `FCG_LICHESS_TOKEN`, o quello del profilo.

Le opzioni si possono combinare. Un file di configurazione salvato con la trasmissione attiva trasmette allo stesso
modo senza di esse. Per gli spettatori fuori dalla rete locale, apra le porte nel router: TLCV e node-tlcv si collegano
alla porta TLCS. Per la pagina web, un tunnel evita di aprire una porta (si veda [Pubblicare la pagina web su
internet](#pubblicare-la-pagina-web-su-internet)).

## Macchine
<!-- en: machines 4d8fbfef -->

Altri computer su cui far girare tornei: una macchina di test, un server, un secondo PC. **Impostazioni** > *Macchine*
li elenca. Una macchina si raggiunge con SSH: su di essa non bisogna aprire nulla tranne il suo server SSH, e il
programma non conserva nulla di segreto.

### Aggiungere una macchina
<!-- en: adding-a-machine 61cfa111 -->

*Aggiungi una macchina*, poi sulla sua scheda:

- *Nome*, *Host* (il suo nome sulla rete, o il suo indirizzo), *Porta* (22) e *Utente*, l'account con cui girano i suoi
  tornei;
- *Accedi con*: l'*Agente SSH* (ssh-agent su Linux e macOS, Pageant o il servizio *OpenSSH Authentication Agent* su
  Windows; gli aggiunga la sua chiave con `ssh-add`), o un *File di chiave*, RSA o Ed25519 (`~/.ssh/id_ed25519`). La
  passphrase di un file di chiave viene chiesta una volta per sessione: resta in memoria e non viene mai scritta da
  nessuna parte. La macchina deve conoscere la chiave: la sua metà pubblica (`id_ed25519.pub`) va in
  `~/.ssh/authorized_keys` sulla macchina (`ssh-copy-id user@host` ce la mette), o, per un amministratore di una
  macchina Windows, in `C:\ProgramData\ssh\administrators_authorized_keys`;
- *Cartella lì*: la cartella di RookStudio sulla macchina, per il programma, i suoi tornei, libri e tablebase,
  relativa alla cartella home dell'utente (`rookstudio` per impostazione predefinita) o assoluta (`/srv/fcg`,
  `D:\fcg`);
- *Budget*: i core e la memoria che i tornei sulla macchina, e i motori dei tornei di questo computer che vi girano,
  possono usare insieme; 0 prende ciò che ha trovato il test, tutti i thread tranne uno e l'80 % della memoria.

*Prova la connessione* accede, poi indica il sistema della macchina, i thread, la memoria, lo spazio libero dove si
trova la sua cartella, e se RookStudio vi è installato, in quale versione. La prima connessione mostra la chiave
host della macchina (la sua impronta SHA256) e da allora la considera fidata (`known_hosts.json` nel profilo, lo stesso
del tunnel della trasmissione). Quando in seguito la chiave cambia, non viene inviato nulla e la scheda lo dice, con
*Fidati della nuova chiave* per una macchina che è stata reinstallata. Ogni errore nomina la macchina e cosa fare:
l'host che non si riesce a raggiungere, una chiave che la macchina rifiuta (e dove va la sua metà pubblica), una
passphrase che non è quella giusta, nessun agente in esecuzione.

*Installa RookStudio* (*Aggiorna RookStudio* una volta che c'è) copia il programma nella cartella della macchina
via SFTP, poi verifica che lì si avvii (`rookstudio --version`). Copia questo programma quando la macchina usa lo
stesso sistema (da Linux x86-64 a Linux x86-64); per un altro, per esempio una macchina Windows da Linux, scarichi la
versione per quel sistema e scelga il suo programma sulla scheda (*RookStudio per Windows x86_64*). Una copia
interrotta dalla rete riprende da dove si era fermata.

### Motori su una macchina
<!-- en: engines-on-a-machine 4b00e462 -->

*Motori su questa macchina*: i motori della libreria che la macchina ha, ciascuno con il suo percorso lì
(`/opt/engines/stockfish`, `C:\Engines\sf.exe`). *Verifica i motori* verifica ogni percorso: il programma c'è, si può
eseguire, e risponde a `uci` (`xboard` per un motore WinBoard) entro 10 secondi. Il segno accanto, e il suo tooltip,
dicono cosa è stato trovato: il nome del motore, o perché non gira (mancante, non eseguibile, fatto per un altro
sistema, muto).

Un motore mancante sulla macchina vi viene copiato con *Copia…* sulla sua riga (o *Copia \<motore\> su \<macchina\>*
nella tavolozza dei comandi, o il pulsante di un avvio rifiutato perché un motore non ha un percorso lì). Il pannello
che si apre dice prima cosa viene inviato: il programma, la sua dimensione e il sistema per cui è compilato, letto dai suoi
primi byte (un programma Windows, uno Linux o macOS, universale o no, o uno script). Un programma che la macchina non
può eseguire viene rifiutato prima di inviare qualsiasi cosa, indicando quale build scegliere: "Alpha è un programma
Windows; tc-box usa Linux: scelga la build Linux di Alpha". Conta anche l'architettura (x86-64 o arm64); una build
x86-64 su un Mac arm64 gira solo sotto Rosetta, e un formato che il programma non conosce viene copiato lo stesso:
entrambi i casi vengono segnalati, non rifiutati. Uno script va solo su una macchina Linux o macOS, e solo quando
l'interprete della sua prima riga (`python3`, `/bin/sh`) c'è. *Scegli la build \<sistema\> di \<motore\>…* prende
un altro file di questo computer, per esempio la build Windows del motore, lo verifica allo stesso modo, e lo tiene per
quella macchina: i confronti e le sostituzioni successivi usano quello, non il programma della libreria.

*Con la sua cartella* copia l'intera cartella del motore accanto al programma (la sua cartella di lavoro, o la cartella
del programma), per un motore che ha bisogno di file accanto a sé: le sue reti, un libro. Il pannello conta prima i
suoi file e la loro dimensione, e nomina le opzioni del motore che puntano al suo interno (`EvalFile` di una rete): in
un torneo sulla macchina puntano alla copia lì, e la cartella è la cartella di lavoro del motore. Una cartella di più di
2000 file non viene proposta (un programma in `/usr/bin` non va copiato con la sua cartella), una cartella `.git` viene
esclusa, e per una macchina Windows un nome di file che Windows non può contenere (`:`, `*`, `?`, un punto finale,
`CON`, `NUL`...) viene nominato e ferma la copia prima che inizi. I file vengono copiati così come sono, fine riga
compresi.

*Copia* invia i file via SFTP in `engines/<engine>/` nella cartella della macchina, in background con il tempo
rimanente e *Annulla*, ripresa da dove si era fermata dopo un'interruzione; lo SHA-256 di ogni file viene confrontato
con quello di questo computer dopo la copia, e i file già presenti e identici non vengono inviati di nuovo. Su Windows
il programma mantiene o riceve la sua `.exe`; altrove viene reso eseguibile (`chmod 755`). Poi il percorso del motore
sulla macchina viene impostato sulla copia e verificato come fa *Verifica i motori*. Su un Mac, un programma copiato da
un altro computer che non si avvia può aver bisogno di una firma o di uscire dalla quarantena: il messaggio indica i
due comandi da eseguire lì (`codesign -s -` e `xattr -d com.apple.quarantine`); il programma non li esegue da sé.

La colonna *Build* confronta il motore lì con quello di questo computer, tramite il loro SHA-256 (lo fanno *Verifica i
motori* e *Confronta*, con il programma di questo computer sottoposto a hash una volta finché non cambia): *stessa
build di questo computer*, o *un'altra build lì*, con *Sostituisci con quello di questo computer*. La sostituzione
copia il programma di questo computer nella cartella del motore dentro la cartella della macchina e vi fa puntare il
motore: un programma altrove sulla macchina (`/opt/engines/stockfish`) non viene mai sovrascritto, resta com'era.

### Libri e tablebase su una macchina
<!-- en: books-and-tablebases-on-a-machine 8542f2e7 -->

*Verifica ciò che usa la configurazione* confronta il libro di aperture e i libri propri dei partecipanti della
configurazione con la cartella dei libri della macchina, per dimensione e SHA-256 (un libro con lo stesso nome ma un
altro contenuto non è lo stesso libro), e i file Syzygy della configurazione di 6 pezzi al massimo con la cartella
delle tablebase della macchina, per nome e dimensione. *Invia i file mancanti* copia ciò che manca o è diverso, in
background, con il tempo rimanente; ogni libro viene verificato tramite il suo hash una volta copiato, ogni tabella
tramite la sua dimensione, e una copia interrotta riprende. Le tabelle a 7 pezzi non vengono proposte: occupano
terabyte. Un torneo non parte su una macchina senza il suo libro; le tablebase mancanti sono un avviso
(l'aggiudicazione e i motori ne fanno a meno).

### Un torneo su una macchina
<!-- en: a-tournament-on-a-machine 9c52bc25 -->

Nella configurazione, *Gioca su* (in *Parallelismo*) sceglie dove gioca il torneo: *Questo computer*, o una macchina.
*Avvia* allora lo prepara lì: RookStudio deve esservi installato in questa versione (altrimenti *Aggiorna
RookStudio*), ogni motore deve avere il suo percorso sulla macchina (altrimenti l'avvio propone *Copia \<motore\> su
\<macchina\>…*), e i libri della configurazione devono essere nella sua cartella dei libri (altrimenti l'avvio dice
quale manca, e *Invia i file mancanti* ce lo mette); le tablebase mancanti sono solo un avviso. Il torneo riceve la sua
cartella in `tournaments/` della cartella della macchina, con i motori, i libri e le tablebase ai loro percorsi lì, e
il suo processo parte lì fuori dalla sessione SSH (`rookstudio --run <folder> --detach`): gioca qualunque cosa
accada alla finestra o alla rete. La finestra lo segue come un torneo di questo computer: Diretta, Partite, la
classifica, pausa, arresto e modifiche, tramite il canale di controllo del suo processo
(`rookstudio --attach <folder>` via SSH).

La sua scheda nella pagina Tornei dice *Su \<macchina\>*, e *Connessione a \<macchina\>…* mentre la connessione
è interrotta: la finestra si riconnette da sola, un po' più tardi dopo ogni errore, e riprende gli eventi dove si era
fermata la sua copia. Il diario e i file PGN vengono ricopiati nella cartella del torneo qui man mano che crescono, ogni
pochi secondi, così le Classifiche, le esportazioni e la checklist dell'invio li leggono; la cartella della macchina
resta il riferimento (`machine.json` qui dice quale macchina e quale cartella). Chiudere la finestra lo lascia giocare
lì; l'avvio successivo lo mostra di nuovo. *Riprendi* su un torneo interrotto di una macchina lo riprende lì. Il budget
della macchina (i suoi core e la sua memoria) è condiviso dai suoi tornei, separatamente da quelli di questo computer.
Un torneo gioca su una sola macchina: le sue partite non vengono distribuite su più macchine.

Una macchina ha bisogno di un server OpenSSH (Linux, macOS, BSD; Windows 10 1809 e successivi), con una chiave host RSA
o Ed25519 e SFTP, entrambi presenti per impostazione predefinita. I comandi passano per `sh` qualunque sia la shell
dell'utente (fish o csh vanno bene), e per cmd su Windows, la shell predefinita del suo server OpenSSH.

### Motori giocati da questo computer
<!-- en: engines-played-from-this-computer 6334eb13 -->

Un motore della libreria può girare su una macchina mentre il torneo gioca qui: un motore GPU sulla macchina con le GPU,
un motore compilato per un altro sistema, una macchina riservata a un solo motore. Sulla sua scheda, *Gira su* sceglie
*Questo computer* o una macchina; *Programma lì* e *Cartella di lavoro lì* sono allora percorsi sulla macchina (vuoto:
la cartella del programma lì), e i pulsanti *…*, compresi quelli delle opzioni che nominano un file, sfogliano i file
della macchina. Una volta che ci sono delle macchine, *Aggiungi…* propone *Un programma su \<macchina\>…*, *Importa…*
propone *Tutti i motori di una cartella su \<macchina\>…*, e *Aggiungi un motore…* della macchina propone *Un programma
lì…*. Il motore viene letto, verificato e giocato nella console, nel test rapido e nei tornei come lo è un motore di
questo computer. Il suo percorso è anche quello dell'elenco dei motori della macchina, e lo SHA-256 del suo programma lì
dice quando è stato ricompilato (Δ, riletto).

La macchina deve essere stata provata una volta (*Prova la connessione*), così che la sua chiave host sia nota: un
motore non si connette mai a una macchina la cui chiave non è stata mostrata e considerata fidata. La passphrase della
chiave, se ne ha una, viene chiesta una volta per sessione, prima della prima lettura o dell'avvio, e tenuta in memoria:
il processo del torneo la riceve dalla finestra e la conserva, così che il torneo continui a giocare dopo la chiusura
della finestra. `--run` in un terminale non la chiede: lì usa l'agente SSH.

Ogni motore viene avviato tramite un relay, `rookstudio --remote-engine <key>`, servito dal processo che lo fa
giocare: una connessione SSH alla macchina per dieci motori al massimo (il `MaxSessions` di un server OpenSSH), ogni
motore avviato dalla sua cartella lì. Un motore il cui relay se ne va viene terminato anche lì, tramite il suo
identificativo di processo, quando non termina da solo (su Windows, insieme al cmd che lo ha avviato, il cui
identificativo è dato da PowerShell).

*Verifica* misura il tempo di andata e ritorno verso la macchina, la mediana di alcuni `isready`. L'orologio lo conta:
il riepilogo della configurazione avvisa quando supera il 5 % dell'incremento, o del tempo che una mossa ha senza
incremento, con *Imposta un margine di … ms* (il doppio dell'andata e ritorno). Una macchina mai provata ferma l'avvio,
e così pure un torneo che gira su una macchina diversa da quella del motore (uno che gira sulla macchina del motore lo
gioca lì come un suo motore).

Mentre il torneo gioca, la pagina Tornei ha una riga *Macchine* sotto i core: ogni macchina, connessa e ciò che vi
gioca, o da quando non risponde. Una macchina che non risponde è una sola voce sotto *Da sistemare*: le partite dei suoi
motori vengono messe da parte e riprovate, le altre proseguono, con *Riprova* e *Prova \<macchina\>*. Una partita che un
motore ha perso perché la sua connessione si è interrotta (la sua fine come disconnessione) viene annullata e rigiocata,
scritta nel diario con il suo motivo (`connection to its machine lost: <machine>`); *Affidabilità* la conta a parte, non
come crash del motore. I motori di una macchina disconnessa più di tre volte in un'ora vengono messi da parte. I core,
la memoria e le GPU di questo computer non contano i motori sulle macchine, solo i loro relay: ogni motore conta nel
budget della sua macchina, condiviso con i tornei che vi giocano, e una partita attende finché la macchina del suo
motore è piena. La riga *Macchine* mostra i core in uso del budget di ogni macchina.

### Una macchina Windows
<!-- en: a-windows-machine cd5493d1 -->

Windows 10 (1809 e successivi) e Windows 11 includono un server OpenSSH, non installato per impostazione predefinita.
In PowerShell, come amministratore:

```powershell
Add-WindowsCapability -Online -Name OpenSSH.Server~~~~0.0.1.0
Start-Service sshd
Set-Service sshd -StartupType Automatic
```

L'installazione apre la porta 22 nel firewall. Poi metta la sua chiave pubblica in
`C:\Users\<user>\.ssh\authorized_keys`, o, per un account del gruppo Administrators, in
`C:\ProgramData\ssh\administrators_authorized_keys`, che solo Administrators e SYSTEM possono leggere (i gruppi sono
indicati dai loro SID, uguali in tutte le lingue di Windows):

```powershell
icacls C:\ProgramData\ssh\administrators_authorized_keys /inheritance:r /grant "*S-1-5-32-544:F" /grant "*S-1-5-18:F"
```

Mantenga cmd come shell del server: RookStudio parla cmd, non PowerShell (se è stato impostato un valore
`DefaultShell` sotto `HKEY_LOCAL_MACHINE\SOFTWARE\OpenSSH`, lo rimuova). Sulla scheda della macchina, scelga il
`rookstudio.exe` della versione per Windows, poi *Installa RookStudio*.

## File
<!-- en: files d79e45d8 -->

Tutto risiede nella cartella del profilo: `~/.local/share/rookstudio/` su Linux,
`%APPDATA%\rookstudio\` su Windows, `~/Library/Application Support/rookstudio/` su macOS. I
file creati dal programma non sono scrivibili da altri utenti, e `settings.json` è leggibile solo dal suo proprietario
appena contiene un token lichess. **Impostazioni** mostra la cartella del profilo, con *Apri la cartella*.

### Modalità portatile
<!-- en: portable-mode 228dba26 -->

Con un file chiamato `portable` (vuoto, senza estensione) accanto al programma (accanto a `rookstudio.exe` o
`rookstudio`, accanto a `RookStudio.app` su macOS), il profilo è invece la cartella `data` accanto al programma,
e la cartella dei tornei predefinita è `data/runs`: non viene scritto nulla altrove, se non nelle cartelle scelte per
tornei, esportazioni e simili. I percorsi di ciò che si trova nella cartella del programma (motori, libri, tablebase,
suite di test, i file PGN delle classifiche e della configurazione, le cartelle scelte) vengono conservati relativi a
essa nei file del profilo, così l'intera cartella si può spostare, copiare su un'altra macchina o eseguire da una
chiavetta USB, qualunque sia la lettera della sua unità, e i suoi motori vengono ritrovati. **Impostazioni** indica
*Modalità portatile* accanto alla cartella del profilo. Per trasferire un profilo esistente, copi i suoi file in
`data`. `--profile` sceglie comunque un'altra cartella, fuori dalla modalità portatile. Un torneo conserva i percorsi
dei motori del momento in cui è stato creato: riprenda un torneo non finito prima di spostare la cartella. Su macOS,
tolga prima la quarantena (si veda il README): altrimenti macOS esegue l'applicazione da una posizione temporanea, dove il
file `portable` non c'è.

### La cartella del profilo
<!-- en: the-profile-folder 2259128b -->

- `engines.json`: la libreria dei motori, e `engines.json.bak` la sua versione precedente, letta se il primo va perso;
- `setup.json`: l'ultima configurazione; `profiles.json`: i suoi profili delle sezioni della configurazione;
  `templates/*.json`: i modelli salvati; `queue.json`: la coda;
- `book-cache/`: i libri PGN trasformati in libri Polyglot per i libri propri dei partecipanti (rimossi dopo 30 giorni
  di inutilizzo);
- `layout.ini`: la disposizione della finestra e i pannelli dello spazio di lavoro; `layouts.json`: i layout salvati
  per nome; `rookstudio.log`: il log dell'ultima sessione;
- `suite.json`: l'ultima configurazione della pagina Suite; `suites/<suite>-<date>.json`: le esecuzioni terminate
  delle suite di test;
- `board.json`: le impostazioni dell'analisi e delle partite della pagina Scacchiera; `analyses/*.json`: le partite
  analizzate mossa per mossa, un file ciascuna; `games/*.pgn`: le partite giocate dalla pagina Scacchiera;
- `settings.json`: la cartella dei tornei, quando ne è stata scelta un'altra in **Impostazioni**, *Rendering
  software*, la cartella di *Tutti i motori di una cartella…*, il tester e il sito di *Esporta per una lista di
  rating…*, il token lichess, la dimensione e la posizione della finestra, la larghezza del pannello della guida, la
  scheda Per iniziare nascosta, il controllo di una nuova versione (desiderato o no, quando è stato fatto l'ultima
  volta, la versione trovata, l'avviso nascosto), l'aspetto (colori della scacchiera, pezzi, suoni delle mosse), e il
  budget della macchina (core, memoria e GPU per i tornei, *Avvia quando ci sono core liberi*);
- `logos/`: i loghi dei motori, copie delle immagini scelte sulle loro schede;
- `machines.json`: le macchine remote di **Impostazioni** (il loro indirizzo, cartella, budget, percorsi dei motori e
  ciò che ha trovato l'ultimo test; nessuna passphrase), e `known_hosts.json` le chiavi host considerate fidate, delle
  macchine e del tunnel;
- `running.json`: i tornei che giocano in questo momento, con i loro pesi, ciascuno rimosso quando si ferma; trovato
  all'avvio, dice cosa mostrare di nuovo (un torneo che ha continuato a giocare senza la finestra) o riprendere;
- `runs/`: i tornei, a meno che non sia stata scelta un'altra cartella (si veda [La cartella di un
  torneo](#la-cartella-di-un-torneo));
- `databases.json`: i suoi database, e `databases/` le cartelle di quelli creati qui (`Name.fcgdb`); `searches.json`:
  le ricerche salvate; `repertoires/`: i suoi repertori, un file PGN ciascuno;
- `recent.json`: la partita della pagina Scacchiera e le partite recenti, con le loro modifiche non salvate;
- `engines/`: i motori popolari scaricati, ogni versione in una cartella tutta sua;
- `assistant.json`: le impostazioni dell'assistente, e `models/` il suo modello;
- `lichess-account.json`: l'account Lichess collegato, i suoi permessi e il suo token (un file leggibile solo da lei);
  `lichess-cache/answers.db`: le risposte delle tablebase, del cloud e dell'explorer di Lichess, perché una posizione
  sia chiesta una sola volta (un database SQLite; i file di una versione precedente, uno per posizione, vengono letti
  una volta e lasciati dove sono).

### La cartella di un torneo
<!-- en: a-tournaments-folder 2189632d -->

`runs/<date>_<A>_vs_<B>/` per un match, `runs/<date>_<name>/` per un torneo (in `runs/` o nella cartella scelta), una
cartella ciascuno, che si può spostare, copiare, comprimere in zip e inviare:

- `tournament.json`: il formato, i partecipanti (motori copiati con le loro opzioni) e le condizioni;
- `setup.json`: la configurazione della pagina *Nuovo torneo* da cui è partito, che leggono *Clona* e *Rilancia con…*
  (si veda [Coda e rilancio](#coda-e-rilancio)); un torneo avviato da una versione precedente non ce l'ha;
- `journal.jsonl`: tutto ciò che è successo da allora, una riga per evento (coppie di partite iniziate, partite
  terminate, modifiche, abbinamenti del sistema svizzero e dell'eliminazione diretta); con i file PGN, è ciò che legge
  una ripresa. Una partita è su disco prima della sua riga, quindi un'interruzione di corrente perde al massimo le
  partite in corso. Il testo di una partita a cui nessuna riga rimanda (una partita eliminata da una modifica mentre
  veniva salvata, o lasciata da un crash) viene sostituito da righe vuote, così gli altri visualizzatori PGN mostrano
  solo le partite del torneo;
- `tournament.lock`: tenuto dal programma che gioca il torneo; un altro programma che apre la cartella si limita a
  mostrarlo;
- `<name>.pgn`: commenti delle mosse nello stile cutechess / fastchess, `{+0.35/18 1.234s}`, con il punteggio dal punto
  di vista del lato che ha mosso; partite nell'ordine in cui sono finite (il diario trova ciascuna dal suo posto nel
  file; *Esporta tutto…* nella scheda *Partite*, e il file di *Aggiungi anche ogni partita a*, seguono il calendario);
- `<name>-chessbase.pgn`: `{[%eval 0.35,18] [%clk 0:00:59.200] [%emt 0:00:01.234]}`, con la valutazione dal punto di
  vista del Bianco, come la leggono ChessBase / Fritz e Lichess;
- `<name>` è il nome del torneo al momento della creazione (rinominarlo in seguito conserva i file), con i caratteri
  che Windows non permette sostituiti da `_` e troncato a 64 byte; `tournament.json` registra entrambi i nomi. Un
  torneo senza nome, uno più vecchio, o un match importato dalla 0.2.x ha `games.pgn` e `games-chessbase.pgn`;
- `lichess.json`: la trasmissione e il turno lichess a cui sono andate le sue partite (nessun token);
- `processor.tsv`: il tempo di processore usato dai motori di ogni partita, per l'*Uso del processore* di un torneo
  ripreso;
- `rookstudio.log`: il log dei processi che lo hanno giocato (ogni torneo gioca in un processo proprio);
  `control.json`, mentre uno lo gioca: dove si trova il suo socket locale (`control.sock` nella cartella, o nella
  cartella runtime dell'utente quando quel percorso è troppo lungo; una named pipe su Windows), e quale processo è in
  ascolto;
- `logs/game-N.log`: ogni riga scambiata con entrambi i motori durante la partita N (il numero mostrato nella scheda
  *Partite*), con l'ora in cui è stata inviata o letta (`W>` inviata al motore del Bianco, `W<` letta dal suo output,
  `W!` letta dal suo output degli errori: asserzioni, messaggi di crash), per le partite perse per tempo, per crash,
  per blocco o per mossa illegale (o per ogni partita, se richiesto). Vengono conservate le prime 300 righe di ogni
  motore e le ultime 5000 righe della partita, nell'ordine in cui sono arrivate. È ciò di cui ha bisogno l'autore di un
  motore per riprodurre un bug. Per un motore WinBoard mostra il lato UCI; `FCG_WB2UCI_LOG` dà il lato WinBoard;
- `logs/start-<engine>.log`: l'ultimo tentativo fallito di avviare un motore che non parte: il suo programma, l'errore,
  e le righe scambiate con i motori di quella partita fino a quel momento (si veda [Un motore che non
  parte](#un-motore-che-non-parte)).

Una cartella ricevuta da qualcun altro si può aprire senza rischi: il file di *Aggiungi anche ogni partita a* deve
essere un file `.pgn` (un altro nome viene ignorato, con un avviso), e una cartella il cui diario, i cui file PGN o il
cui file di lock sono link simbolici non viene aperta in scrittura, quindi non può far scrivere il programma al di
fuori di essa. Riprenderla esegue i motori nominati dal suo `tournament.json`, come fa qualsiasi torneo.

I match giocati con la versione 0.2 compaiono nella pagina Tornei: *Importali* li trasforma in tornei terminati.

## Riga di comando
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

- `--profile DIR` usa un'altra cartella del profilo;
- `--autostart` avvia la configurazione salvata all'avvio (invece di riprendere il torneo che era in corso, si veda
  [Pausa, arresto e ripresa](#pausa-arresto-e-ripresa));
- `--size WxH` apre la finestra a quella dimensione, centrata, invece che come è stata lasciata, e non tocca la
  dimensione e la posizione conservate per l'avvio successivo;
- `--software` fa disegnare la finestra al processore (il renderer software di SDL) invece che a OpenGL, come fa
  *Rendering software* in **Impostazioni**, per questo avvio (si veda [Disegno della finestra](#disegno-della-finestra));
- `--shot` salva uno screenshot della finestra dopo il numero di secondi indicato (5 per impostazione predefinita), con
  WINDOW portata in primo piano, ed esce una volta presi tutti gli screenshot. Si può ripetere. WINDOW è una pagina
  (`home`, `setup`, `engines`, `books`, `board`, `ratings`, `ratings-engine`, `ratings-h2h`, `ratings-progress`,
  `console`, `settings`) o una scheda (`live`, `games`, `openings`, `standings`, `schedule`, `bracket`, `broadcast`). Il
  mouse viene ignorato in questa modalità e, su Linux, la finestra viene disegnata fuori dallo schermo (non compare
  nessuna finestra; imposti `SDL_VIDEODRIVER` per cambiarlo); la finestra si apre alla dimensione predefinita, o
  `--size`, e la dimensione e la posizione conservate non vengono toccate;
- `--focus WINDOW` apre all'avvio quella pagina o scheda, oppure: `engines-card` (la scheda del primo motore),
  `engines-refresh` (*Aggiorna: i nuovi motori della cartella*), `engines-ratings=FILE` (l'anteprima di quella lista
  Elo), `setup-picker` e `setup-suggest` (il filtro della libreria con il focus, o gli avversari suggeriti
  selezionati), `setup-open=ROW` e `setup-profiles=ROW` (una riga della configurazione aperta, o il suo elenco di
  profili: `format`, `time`, `openings`, `adjudication`, `engines`, `concurrency`, `pgn`), `setup-book` (il libro
  proprio del primo partecipante), `submission-export` (*Esporta per una lista di rating…*), `ratings-players` (la
  finestra *Giocatori PGN*), `clone=DIR` (la pagina *Nuovo torneo* compilata da *Clona* dalla cartella di quel
  torneo), `palette[=TEXT]` (la tavolozza dei comandi, con TEXT digitato), `game-menu=N` (il menu
  della partita N nella scheda *Partite*, con un risultato scelto), `end-menu=N` (*Termina con un risultato* della
  partita dello slot N, da 1), `big-screen[=N]` (lo schermo grande, della partita dello slot N), `live-back=N` (la
  partita seguita in *Diretta*, riportata indietro di N semimosse), `engines-console` (la console del primo motore),
  `board-analyse` (la pagina Scacchiera, con l'analisi), `board=FILE` (un file PGN, FEN o EPD nella pagina Scacchiera;
  `board-analyse=FILE` con l'analisi, `board-review=FILE` con la sua prima partita analizzata mossa per mossa),
  `board-edit` (l'editor di posizione), `board-play` e `board-play-start` (una partita tra i primi due motori,
  avviata), `machines` (la scheda della prima macchina remota in **Impostazioni**; `machines-test` con la prova,
  `machines-files` con i libri e le tablebase della configurazione confrontati con essa), `guide[=ID]` (il pannello
  della guida, alla sezione ID), `guide-search=TEXT` (il pannello della guida, con la ricerca di TEXT);
- `--select-game N` apre la partita N (in ordine di conclusione) nella scheda *Partite* appena esiste;
- `--quit-after SECONDS` ferma il torneo ed esce;
- `--run`, `--detach`, `--attach`, `--control`, `--allowance`: si veda [Modalità headless](#modalità-headless);
- `--version` stampa la versione e il protocollo del canale tramite cui la finestra segue un torneo remoto (si veda
  [Macchine](#macchine)), ed esce.

## Risoluzione dei problemi
<!-- en: troubleshooting e8c4882d -->

### Il programma non parte
<!-- en: the-program-does-not-start dc0a0128 -->

- **Windows dice che il programma non è sicuro, o un antivirus lo rimuove.** Il programma non è firmato, quindi Windows
  SmartScreen e alcuni antivirus ne diffidano. *Ulteriori informazioni*, *Esegui comunque* lo lascia partire; a un
  antivirus si può dire di consentire la sua cartella. Le versioni sono compilate da GitHub Actions a partire dai
  sorgenti pubblici.
- **macOS si rifiuta di aprirlo.** Non è firmato da un account sviluppatore Apple: faccia Ctrl-clic (clic destro) su di
  esso, Apri, poi di nuovo Apri; su macOS 15 e successivi, provi ad aprirlo una volta, poi Impostazioni di Sistema,
  Privacy e sicurezza, Apri comunque. Oppure esegua `xattr -dr com.apple.quarantine` sulla cartella estratta.
- **Un messaggio dice che nessun modo di disegnare la finestra funziona, o la finestra resta nera.** Al driver grafico
  manca OpenGL 3.2 o non funziona: avvii con `--software` (il processore disegna la finestra), e se funziona, spunti
  *Rendering software* in **Impostazioni**. Sotto Wayland senza un driver grafico, avvii con `SDL_VIDEODRIVER=x11`.
  Si veda [Disegno della finestra](#disegno-della-finestra).
- **Il testo cinese appare come quadratini.** Il cinese ha bisogno di un font del sistema: Microsoft YaHei su Windows,
  Noto Sans CJK o WenQuanYi su Linux (installi `fonts-noto-cjk` o simili).

### Un motore non parte
<!-- en: an-engine-does-not-start 202a67d4 -->

- **La sua verifica fallisce, o il suo torneo dice che non riesce ad avviarsi.** Legga l'errore sotto il motore, poi il
  suo log del motore (*Log del motore*, o `logs/start-<engine>.log` nella cartella del torneo): l'output degli errori
  del motore spesso nomina il file mancante. Le cause abituali: il programma spostato (*Individua…*), una rete o una
  libreria non trovate (imposti la cartella di lavoro, o `EvalFile`, sulla sua scheda), un programma compilato per un
  altro processore (una build che usa AVX-512 su una macchina che non lo ha), un avvio lento (aumenti *Timeout di
  avvio* sulla sua scheda). Si veda [Un motore che non parte](#un-motore-che-non-parte).
- **Un motore WinBoard non parte dalle posizioni del libro.** Un motore del protocollo 1 senza `setboard` può partire
  solo dalla posizione iniziale: gli dia un libro PGN (mosse), non un libro EPD. Si veda [Motori
  WinBoard](#motori-winboard).
- **Il torneo si rifiuta di partire: un motore non gioca a Chess960.** Ogni motore deve avere l'opzione
  `UCI_Chess960` (UCI) o la variante `fischerandom` (WinBoard); il riepilogo nomina quelli che non le hanno.

### Partite perse o che sembrano sbagliate
<!-- en: games-are-lost-or-look-wrong 0a9cef29 -->

- **Un motore perde per tempo all'inizio delle sue partite.** Più spesso è configurato male che non gioca male: troppi
  thread per i core di cui dispongono le partite, un hash troppo grande per essere allocato in tempo, una rete
  caricata a ogni partita, un avvio lento. Abbassi i suoi `Threads` e il suo `Hash`, tolga la spunta a *Riavvia il
  motore a ogni partita*, aumenti *Timeout di avvio*; la scheda *Affidabilità* e la colonna *TF* della panoramica
  mostrano le sconfitte per tempo.
- **I motori sembrano più lenti di quanto dovrebbero.** Troppe partite insieme: lasci *Parallelismo* automatico, e
  mantenga parallelismo × thread entro i core fisici (una partita da sola può prendere tutti i thread hardware). *Uso
  del processore* nella panoramica nomina un motore che usa
  più core dei suoi `Threads`, o pensa sul tempo del suo avversario.
- **Il riepilogo avvisa che la memoria non basta.** Le tabelle hash delle partite non entrerebbero nella memoria
  libera: abbassi l'`Hash` (in *Impostazioni dei motori*, o quello del motore che nomina) o il parallelismo.
- **Dei file di tablebase risultano mancanti o troncati.** Un download si è fermato a metà, o la cartella contiene solo
  tabelle più piccole: scarichi di nuovo i file nominati nel tooltip, o abbassi l'aggiudicazione ai pezzi trovati
  (*Abbassa a 5 pezzi*).
- **Un libro risulta avere posizioni illegali o duplicati.** fastchess le esclude; *Salva una copia ripulita…* nella
  pagina Libri scrive un libro senza di esse. Si veda [Verificare un libro](#verificare-un-libro).
- **Una partita è stata decisa in modo sbagliato.** Clic destro su di essa in *Partite* o *Calendario*: la rigiochi,
  la annulli, o ne fissi il risultato, con il motivo. Si veda [Modificare un torneo in
  corso](#modificare-un-torneo-in-corso).

### Trasmettere
<!-- en: broadcasting 4a2e6916 -->

- **TLCV o un altro visualizzatore non si collega.** Avvii il torneo (e il suo server TLCS) prima del visualizzatore:
  non si riconnette da solo. Apra la porta UDP nel router per gli spettatori fuori dalla rete locale.
- **La pagina web non è raggiungibile dall'esterno.** Spunti *Pubblica su internet* per un tunnel (si veda [Pubblicare la
  pagina web su internet](#pubblicare-la-pagina-web-su-internet)), o apra la porta TCP nel router.
- **lichess rifiuta il token.** Il token ha bisogno del permesso `study:write`: ne crei uno nuovo con *Crea un token su
  lichess…*. Dietro un proxy, imposti `HTTPS_PROXY`.

### Tutto il resto
<!-- en: anything-else ce59c083 -->

*Segnala un problema…* in **Impostazioni** o nella pagina **Log** apre una issue su GitHub già compilata con la
versione, il sistema e le ultime righe del log (si veda [Segnalare un problema](#segnalare-un-problema)).

## Glossario
<!-- en: glossary 7cb8fba3 -->

- **Aggiudicazione**: terminare una partita prima del matto quando il suo risultato è chiaro: patta quando entrambe le
  valutazioni restano vicine a 0, sconfitta quando restano molto sotto, o ciò che dicono le tablebase. Si veda
  [Aggiudicazione](#aggiudicazione).
- **BayesElo, DrawElo**: un modello di rating con un parametro separato per le patte (DrawElo), dal programma di Rémi
  Coulom.
- **Buchholz, Sonneborn-Berger**: criteri di spareggio: la somma dei punteggi degli avversari (un sistema svizzero), e
  la somma dei punteggi degli avversari battuti più la metà di quelli con cui si è pattato (un girone all'italiana).
- **Chess960, Chess324**: posizioni di partenza con la prima traversa mescolata: 960 con il re tra le torri (l'arrocco
  porta sulle case abituali), 324 con il re e le torri al loro posto.
- **Ciclo**: in un girone all'italiana, ogni abbinamento giocato una volta con ciascun colore (cutechess lo chiama
  round, da 2 partite per incontro).
- **Cursed win**: una posizione che le tablebase considerano vinta, ma il cui matto richiede più mosse di quante ne
  permetta la regola delle 50 mosse: patta in una partita giocata con quella regola.
- **ECO**: i codici dell'Encyclopaedia of Chess Openings, da A00 a E99.
- **Elo, nElo**: la differenza di rating che un punteggio rappresenta. Il nElo (Elo normalizzato) divide per la
  dispersione dei risultati, così il suo valore non dipende dalla percentuale di patte; fishtest e OpenBench vi
  esprimono i limiti dei loro SPRT.
- **EPD, FEN**: una riga che descrive una posizione; una riga EPD può contenere operazioni, come la mossa migliore `bm`
  di una suite di test.
- **Gauntlet**: i motori in prova (le teste di serie) giocano contro tutti gli altri motori, che non giocano tra loro.
- **H0, H1**: le due ipotesi di un SPRT: la differenza Elo è elo0 o meno (H0), o elo1 o più (H1).
- **Hash**: la memoria che un motore occupa per la sua tabella delle trasposizioni, in MB.
- **LLR**: il log-likelihood ratio (logaritmo del rapporto di verosimiglianza) di un SPRT; il test finisce quando esce
  dai suoi limiti, ricavati da alpha e beta.
- **LOS**: la likelihood of superiority, la probabilità che un motore sia più forte di un altro, calcolata dalle loro
  partite.
- **MultiPV**: un motore che analizza più linee insieme.
- **Novità**: la prima mossa di una partita che nessuna partita del database aveva giocato in quella posizione.
- **Parallelismo**: il numero di partite giocate contemporaneamente.
- **Pentanomiale**: i risultati delle coppie di partite contati in base al loro totale: 0, ½, 1, 1½ o 2 punti. Dà
  barre d'errore più strette che contare le partite singole, perché le due partite di una coppia condividono
  un'apertura.
- **PGN**: il formato testuale delle partite a scacchi: tag come `[White "…"]`, poi le mosse.
- **Polyglot**: il formato binario dei libri di aperture (`.bin`) letto dalla maggior parte dei programmi, con un peso
  per ogni mossa.
- **Ponder**: pensare sul tempo dell'avversario; disattivato nei tornei di RookStudio.
- **Repertorio**: le aperture che si giocano, una mossa scelta per il proprio lato in ogni posizione, e le mosse
  dell'avversario a cui si risponde.
- **SPRT**: il sequential probability ratio test (test sequenziale del rapporto di verosimiglianza), che gioca partite
  finché può dire, con i tassi di errore scelti (alpha, beta), se un motore guadagna elo1 o più (H1) o non più di elo0
  (H0).
- **Suite di aperture, libro**: le posizioni o le mosse da cui partono le partite, ciascuna giocata due volte a colori
  invertiti.
- **Syzygy**: le tablebase dei finali che danno il risultato di ogni posizione con pochi pezzi (file WDL, `.rtbw`).
- **Tabelle Berger**: l'ordine dei turni di un girone all'italiana in cui ogni motore gioca una volta per turno.
- **Testa di serie**: un posto nell'ordine dei partecipanti: i motori in prova di un gauntlet, i favoriti di
  un'eliminazione diretta.
- **TF**: time forfeit, le partite perse per tempo.
- **Threads**: i thread del processore con cui un motore analizza.
- **TLCS, TLCV**: Tom's Live Chess Server e Viewer, un protocollo per seguire in diretta le partite tra motori.
- **UCI, WinBoard (CECP)**: i due protocolli con cui i programmi parlano con i motori di scacchi.
- **WDL**: le probabilità di vittoria, patta e sconfitta che un motore dà insieme alla sua valutazione.
