# Guia do usuário do RookStudio

Este guia descreve cada página, configuração e arquivo do RookStudio: engines jogando torneios, e o estudo de
partidas (bases de dados, notação, a árvore de aberturas, repertórios, Lichess e um assistente local). O
[README](../README.md) diz o que é o programa, onde baixá-lo e como compilá-lo. No programa, F1 abre este guia ao
lado da página, na seção do que está sob o mouse, no idioma da interface (veja [Ajuda no programa](#ajuda-no-programa)).

## Início rápido
<!-- en: quick-start 92353f2c -->

### Estudar suas partidas
<!-- en: studying-your-games 9a78e41c -->

1. **Uma base.** Na barra lateral, *Bases*, depois *Nova base*, nomeada ali mesmo, e *Importar um arquivo…*: um
   arquivo PGN, ou um arquivo `.zst`, `.gz` ou `.zip` que contenha um (um arquivo solto na página faz o mesmo). As
   partidas chegam em segundo plano, depois a árvore de aberturas da base é construída.
2. **Uma partida.** Um clique numa partida da lista a mostra ao lado; Enter ou um duplo clique a abre no
   *Tabuleiro*. Ctrl+O abre ali um arquivo PGN, Ctrl+V cola uma partida ou um FEN.
3. **Um engine.** A análise precisa de um engine: com a biblioteca vazia, a aba *Análise* oferece baixar o Gaia com
   um clique (veja [Engines populares](#engines-populares)). A inicia e para a análise da posição, G analisa a partida
   inteira (Alt+A e Alt+G no Tabuleiro de estudo).
4. **Suas notas.** Enter escreve um comentário após o lance, `!` e `?` põem símbolos, um lance diferente do da partida
   inicia uma variante, o botão direito desenha setas e casas; Ctrl+S salva a partida na base dela.

### Seu primeiro torneio
<!-- en: your-first-tournament 75e9a891 -->

1. **Engines.** Na barra à esquerda, *Engines*, depois *Adicionar…* e escolha o programa de um engine (um executável
   UCI ou WinBoard): ele é iniciado uma vez para ler o nome e as opções. *Importar…* > *Uma lista de engines…* traz
   os engines de outro programa (cutechess, Banksia, Arena, ChessGUI), *Importar…* > *Todos os engines de uma
   pasta…* todos os programas de uma pasta. *Verificar* diz se um engine funciona.
2. **Novo torneio.** *Torneios* > *Novo torneio*. Escolha um *Formato* na lista (*Todos contra todos*,
   *Gauntlet*…) e um *Controle de tempo* (*10+0.1* para uma primeira tentativa), e deixe as outras linhas como estão.
3. **Participantes.** Dê um duplo clique nos engines da *Biblioteca*, ao lado dos participantes, ou selecione vários
   e pressione Enter.
4. **Iniciar.** O torneio abre no seu espaço de trabalho: *Visão geral* para a classificação e o tempo restante,
   *Ao vivo* para as partidas em andamento.

O resumo à direita da configuração diz quantas partidas serão jogadas e quanto tempo vão levar, e o que daria errado
(um programa não encontrado, threads demais, um livro faltando), cada coisa com um botão que a corrige.

### Testar uma nova versão de um engine
<!-- en: testing-a-new-version-of-an-engine 300dc828 -->

1. Adicione as duas versões à biblioteca.
2. *Novo torneio*, *Formato*: *SPRT ganho [0, 3]* (a nova versão ganha força?) ou *SPRT não regressão [-5, 0]*
   (ela não é mais fraca?).
3. Escolha a nova versão como **A** e a antiga como **B**, um controle de tempo curto (*10+0.1*) e, em *Aberturas*,
   um livro de posições equilibradas (EPD), depois clique em **Iniciar**.

O match para sozinho assim que o SPRT decide: H1 aceita (A é mais forte, segundo os limites) ou H0 aceita (não é). A
*Visão geral* mostra o Elo, o LLR e seus limites à medida que as partidas chegam. A configuração é guardada: da
próxima vez, escolha a versão seguinte como A e clique em **Iniciar**, ou em *Relançar com…* no match terminado.

### Próximos passos
<!-- en: where-to-go-next d21be582 -->

- [Novo torneio](#novo-torneio): todas as configurações, e [dicas](#dicas-para-as-configurações) para escolhê-las;
- [Um torneio em andamento](#um-torneio-em-andamento): o que as abas mostram, pausar, alterar um torneio enquanto ele
  é jogado;
- [Ratings](#ratings): uma lista de rating sobre todas as partidas jogadas;
- [Bases de dados](#bases-de-dados), [o Tabuleiro de estudo](#o-tabuleiro-de-estudo), [a página
  Aberturas](#a-página-aberturas), [a página Lichess](#a-página-lichess) e [o assistente](#o-assistente) para as suas
  próprias partidas;
- [Visões](#visões): as páginas da barra lateral, como você quiser;
- [Transmissão](#transmissão): as partidas ao vivo numa página web, no TLCV ou no lichess;
- [Solução de problemas](#solução-de-problemas) quando algo dá errado, e o [Glossário](#glossário) para as palavras
  dos testadores.

## A janela
<!-- en: the-window 3a5230d4 -->

### As páginas
<!-- en: the-pages ea448d7c -->

Uma barra de navegação à esquerda leva às páginas da [visão](#visões) mostrada, na ordem dela:

| Página | Conteúdo |
|---|---|
| Início | A partida a retomar, o que iniciar, as partidas recentes, suas bases, o Lichess e o que está rodando: cartões das páginas da visão (veja [A página Início](#a-página-início)) |
| Torneios | O que está rodando e o que requer atenção, a fila, os últimos torneios concluídos, todos os torneios do perfil, *Novo torneio* |
| Tabuleiro | Uma partida ou uma posição vinda de qualquer lugar, analisada por um engine da biblioteca; numa visão para estudo, a notação escrita no lugar (veja [O Tabuleiro de estudo](#o-tabuleiro-de-estudo)) |
| Bases | Suas bases de partidas: importação, a lista de partidas, as buscas, os temas das partidas, os textos de uma base, as tabelas cruzadas dos torneios dela, os dossiês dos jogadores e a lista da FIDE |
| Aberturas | Seus repertórios, a cobertura e as lacunas deles |
| Treino | A revisão do dia, os problemas do Lichess, seus erros como exercícios, adivinhar os lances, finais contra as tablebases, mates, visão do tabuleiro (veja [A página Treino](#a-página-treino)) |
| Jogar | Uma partida contra um engine da biblioteca ou um adversário de estilo humano na força que você escolher, com as aberturas dele, um controle de tempo, as regras do xadrez ou as de uma variante; um torneio seu entre engines; e as suas partidas no Lichess, todas jogadas na página Tabuleiro (veja [A página Jogar](#a-página-jogar)) |
| Lichess | Sua conta Lichess, as partidas de um jogador, as transmissões oficiais, o que a análise pode consultar no Lichess |
| Engines | A biblioteca de engines: opções, verificações, grupos, Elo de referência, importação das listas de outros programas, os engines populares |
| Livros | A biblioteca de livros de aberturas, e as aberturas de cada livro com o que há de errado nelas |
| Suítes | Suítes de testes (STS, WAC, ERET…): engines contra as posições de um arquivo EPD |
| Ratings | Uma lista de rating sobre todas as partidas de todos os torneios |
| Log | A saída do próprio fastchess e as mensagens do programa, e *Relatar um problema…* |
| Preferências | Idioma, tema, tamanho da interface, notificações, a aparência dos tabuleiros, as visões, o assistente, as pastas do perfil e dos torneios, as máquinas remotas, o token do lichess, a versão, a forma como a janela é desenhada: as seções das páginas da visão primeiro, as outras em *Outras preferências* |

Um clique no logo no alto da barra lateral a recolhe, para ganhar espaço: fica uma faixa estreita com um logo
pequeno, e a página ocupa a largura liberada. Um clique na faixa a expande. <kbd>Ctrl</kbd>+<kbd>B</kbd> faz as duas
coisas, e o Ctrl+K oferece *Recolher a barra lateral* ou *Expandir a barra lateral*. Recolhida, as páginas continuam ao
alcance das teclas delas e do Ctrl+K, e um ponto sob o logo pequeno indica que está rodando algo que os botões da barra
mostram (a análise do Tabuleiro, as partidas dos torneios): a dica dele diz o quê. A barra fica como você a deixou na
próxima inicialização, em todas as visões; a tela grande não tem barra.

### Visões
<!-- en: views 9c72e404 -->

Uma visão é um conjunto de páginas escolhido por você: até três, cada uma com seu nome, ícone e cor, alternadas no
alto da barra lateral. Cada visão tem ali um botão, preenchido para a visão mostrada, e o nome da visão mostrada
aparece embaixo deles; um clique num botão, ou Ctrl+1 a Ctrl+3, mostra essa visão, na página em que ela estava. Com
uma única visão, o seletor desaparece.

A primeira execução oferece três: *Testes* (Torneios, Engines, Livros, Tabuleiro, Suítes, Ratings, Log), *Estudo*
(Início, Tabuleiro, Bases, Aberturas, Treino, Jogar, Lichess, Engines) e *Tudo* (todas as páginas). Preferências está
em todas as visões. Uma página que chega com uma nova versão não é adicionada sozinha a uma visão que você já tem: a
página Início a oferece uma vez (veja [A página Treino](#a-página-treino) e [A página Jogar](#a-página-jogar)).

*Editar as visões* abre o editor de visões no lugar da página: *Preferências* > *Visões*, ⋯ sob o seletor, um clique
direito num botão (o editor abre na visão dele), ou *Editar as visões…* no Ctrl+K. Ele contém:

- as visões, na ordem de Ctrl+1 a Ctrl+3 (*Subir*, *Descer*), *Nova visão* (três no máximo) e *Excluir esta visão*;
- a visão escolhida: o nome (curto: ele aparece sob o seletor), o ícone, entre doze, e a cor, entre seis;
- o Tabuleiro dela: *Para estudo* (a notação escrita no lugar, as setas e casas, as abas Árvore, Referências e
  Perguntas: veja [O Tabuleiro de estudo](#o-tabuleiro-de-estudo)) ou *Para a análise dos engines* (o Tabuleiro dos
  testadores de engines, como era);
- as páginas dela, marcadas, na ordem da barra lateral (↑ e ↓ ao lado de cada uma a movem; Preferências fica por
  último); uma página pode estar em várias visões, e *também: …* cita as outras;
- a barra lateral, como ela vai ficar.

Tudo aparece na barra lateral na hora. Ctrl+Z desfaz cada alteração enquanto o editor está aberto, Enter mantém as
alterações, Esc deixa as visões como estavam. *Restaurar as visões propostas* traz de volta as três da primeira
execução.

O Ctrl+K lista todas as páginas com a visão em que cada uma abre: escolher uma página de outra visão alterna para ela.
Uma página que nenhuma visão contém (um aviso pode levar até ela) abre na visão mostrada, com *Adicioná-la a …*.

### A primeira execução
<!-- en: the-first-start 18171dec -->

Na primeira execução, o RookStudio pergunta:

- o idioma da interface;
- o que você quer fazer: as visões propostas, cada uma marcada ou não (*Testes*, *Estudo*, *Tudo*), e qual aparece
  primeiro;
- quando há um perfil do fastchess-gui na máquina, se deve copiá-lo: os engines, livros, torneios e configurações
  dele. O fastchess-gui fica como está e pode continuar rodando ao lado; *Começar sem* o deixa de lado.

Tudo pode ser alterado depois em *Preferências* > *Visões*.

### Ajuda no programa
<!-- en: help-in-the-program c08dbff5 -->

- **Dicas.** Deixe o mouse sobre um controle para ver o que ele faz. A dica de um controle que este guia explica com
  mais detalhes termina com *F1: mais no guia*.
- **F1** abre este guia num painel à direita da página, na seção do que está sob o mouse (uma linha da configuração,
  um cartão da página Torneios, uma aba, uma coluna da classificação); sem nada sob o mouse, na seção do último painel
  clicado, senão na da página. O **?** redondo ao lado do título de uma página abre a seção da página. F1 de novo, ou
  Esc no painel, o fecha.
- **O painel do guia** mostra uma seção com suas subseções, e a página ao lado continua funcionando: dá para ler a
  explicação enquanto se altera a configuração. O cabeçalho tem *Voltar* e *Avançar* (também Alt+Esquerda e
  Alt+Direita, ou os botões laterais do mouse), *Sumário* (todas as seções), o campo de busca (Ctrl+F no painel) e
  *Abrir no navegador* (este guia no GitHub, para a versão em execução). A busca encontra todas as palavras digitadas,
  em qualquer ordem, sem contar maiúsculas e acentos; os títulos vêm primeiro, e as ocorrências ficam destacadas. Os
  links para outras seções abrem no painel, os links para páginas web no navegador, e um bloco de código tem
  *Copiar*. Arraste a borda esquerda do painel para alargá-lo; a largura é guardada.
- **Idiomas.** O guia vem embutido no programa, em todos os idiomas da interface, e acompanha a versão em execução;
  nada é buscado na rede. Uma seção cuja tradução falta ou é mais antiga que o texto em inglês é mostrada em inglês,
  com uma linha avisando. Os arquivos compactados de cada versão também o trazem (`guide.md`, e `guide.<language>.md`
  para cada tradução).
- **Ctrl+K**, a paleta de comandos, encontra as seções do guia pelos títulos (*Guia: …*), e *Buscar “…” no guia*
  busca nele o que foi digitado.
- **Mensagens.** Um problema que o programa relata nomeia o engine, o arquivo ou o recurso, com a correção ali mesmo;
  um **?** ao lado abre o item correspondente em [Solução de problemas](#solução-de-problemas).
- **Primeiros passos.** Até o primeiro torneio ser iniciado, a página Torneios mostra as etapas do
  [Início rápido](#início-rápido), cada uma com seu botão, marcada quando concluída; *Ocultar* as guarda.
- [Relate um problema](#relatar-um-problema) quando o programa não fizer o que deveria.

### A paleta de comandos
<!-- en: the-command-palette 14590459 -->

**Ctrl+K** abre a paleta de comandos: as páginas e as abas, os engines da biblioteca (ela abre a ficha), os livros,
os torneios da página Torneios, as seções do guia, e as ações possíveis no momento (*Pausar*, *Retomar*, *Pausar
tudo*, *Parar*, *Iniciar*, *Adicionar à fila*, *Relançar … com…*, os itens de *Importar…*, *Verificar os não
verificados*, *Exportar para uma lista de rating…*, *Copiar* a classificação, *Copiar a versão*, *Relatar um
problema…*, as cores do tabuleiro e os conjuntos de peças, os sons dos lances ligados ou desligados…). Maiúsculas e
minúsculas não importam e as letras digitadas não precisam ser vizinhas ("lr" encontra *Lista de rating*); os nomes
que começam com elas, ou com uma palavra que começa com elas, vêm primeiro. As setas para cima e para baixo escolhem,
Enter executa, Esc fecha; Ctrl+K não é capturado enquanto se digita num campo de texto.

### Idioma, tema e tamanho
<!-- en: language-theme-and-size 954fe416 -->

A interface está em inglês, francês, alemão, espanhol, italiano, português do Brasil, russo ou chinês simplificado.
Ao iniciar, ela segue o primeiro idioma preferido do sistema (inglês quando não há tradução para ele); é possível
impor outro em **Preferências**. O chinês usa uma fonte do sistema: Microsoft YaHei no Windows, Noto Sans CJK ou
WenQuanYi no Linux. O tema é claro, a menos que o escuro, ou o do sistema, seja escolhido em **Preferências**.

As traduções em espanhol, italiano, português, russo e chinês são novas: correções de jogadores desses idiomas são
bem-vindas. As da interface são simples arquivos `.po` em `gui/i18n`, que o Poedit e programas semelhantes abrem; as
deste guia são `docs/guide.<language>.md`.

As páginas usam a janela inteira, qualquer que seja o tamanho dela: os tabuleiros da aba Ao vivo crescem com ela, o
formulário de novo torneio se divide em duas colunas numa janela larga, e a lista das páginas Engines, Livros e
Ratings pode ser alargada arrastando a sua borda direita. Tudo (texto, botões, tabuleiros) também pode ficar maior
ou menor, de 80 a 250 %: **Preferências** > Tamanho da interface, ou Ctrl + roda do mouse, Ctrl + e Ctrl -, e
Ctrl 0 para voltar a 100 %. F11 coloca a janela em tela cheia, e a tira dela.

Um indicador na aba *Ao vivo* e no botão *Torneios* dá o número de partidas em andamento. Um campo numérico aceita contas:
`40*60`, `15+10`, com `+ - * /` e parênteses, calculadas com Enter ou ao sair do campo; Esc devolve ao campo o valor
que ele tinha.

### Os tabuleiros e seus botões
<!-- en: boards-and-their-buttons 1ed997f4 -->

Sob todo tabuleiro que mostra uma partida (a reprodução da aba *Partidas*, a partida em foco em *Ao vivo*, um
tabuleiro destacado, a página Tabuleiro), uma fileira de pequenos botões vai para a posição inicial, o lance
anterior, o próximo lance e o último, e gira o tabuleiro; as dicas deles indicam as teclas, que fazem o mesmo:
← → Home End, e F para girar. Quem prefere as teclas oculta os botões com **Preferências** > *Aparência* > *Botões de
navegação sob os tabuleiros*, um clique direito sobre eles, ou a paleta de comandos (*Ocultar os botões de navegação
sob os tabuleiros*, e *Mostrar…* para trazê-los de volta). A roda do mouse sobre uma lista de lances rola a lista,
nunca os lances. **A** em qualquer tabuleiro abre a posição dele na página [Tabuleiro](#tabuleiro) e a analisa.

### Versão e novas versões
<!-- en: version-and-new-versions 33e764fb -->

A versão está no título da janela e em **Preferências**, cujo *Copiar* a coloca na área de transferência junto com o
sistema, para um relatório de bug.

O RookStudio pode se atualizar sozinho. A primeira abertura pergunta o que fazer com as novas versões, e
**Preferências** permite mudar:

- *Nunca procurar novas versões*, a escolha inicial: nada é perguntado ao GitHub;
- *Avisar quando sair uma nova versão*: ao iniciar, no máximo uma vez por dia, pergunta-se ao GitHub qual é a última
  versão publicada. Quando ela é mais recente, a página inicial avisa, com *Atualizar* e o tamanho, *Novidades* (as
  notas dela) e *Ocultar* (até a próxima versão);
- *Baixar as novas versões e instalá-las ao sair*: nenhum clique.

*Procurar uma nova versão*, em **Preferências** e em Ctrl+K, pergunta na hora, qualquer que seja a escolha. A pergunta
ao GitHub não contém nada sobre você.

*Atualizar* baixa a versão em segundo plano, com o progresso; você pode mudar de página e continuar trabalhando. Depois
de uma interrupção, *Retomar* continua de onde parou. O arquivo é verificado antes de ser descompactado: ele deve ser
aquele com o qual a versão do RookStudio foi assinada; caso contrário, nada é instalado. Depois, *Reiniciar agora* a
instala, ou simplesmente feche o RookStudio.

Nada é interrompido: um torneio em andamento, a partida do bot do Lichess ou outra janela do RookStudio adiam a
instalação, e o aviso diz o que ela espera. Durante as suas partidas ao vivo on-line, nada é mostrado nem baixado; um
ponto em *Preferências* diz que há uma versão disponível.

Só os arquivos do programa são substituídos. O seu perfil, as suas bases e tudo o que você colocou na pasta do RookStudio
(o `data` do modo portátil, motores, livros) não são alterados. A versão anterior fica guardada até a próxima
atualização: *Voltar para a…*, em **Preferências**, reinicia com ela. Uma instalação interrompida no meio (a energia, uma
falha) é concluída na próxima abertura.

Onde o RookStudio não pode se substituir, ele diz por quê e oferece a *Página de download*: uma pasta protegida pelo
sistema (`C:\Program Files`), ou, no macOS, um aplicativo que ainda está onde foi baixado, a mover primeiro para
*Aplicativos*. Um RookStudio compilado a partir do código-fonte, ou instalado por um gerenciador de pacotes, é
atualizado da forma como foi instalado.

### Relatar um problema
<!-- en: reporting-a-problem 9ce2c705 -->

*Relatar um problema…* (em **Preferências**, na página **Log**, na paleta de comandos) mostra o que iria antes que
qualquer coisa vá: a versão, o sistema (sistema operacional, processador, memória, placa de vídeo e driver) e as últimas
linhas do log, cada um para marcar ou não, e uma imagem da janela como estava quando você pediu. A imagem fica de fora
enquanto você não disser *Sim*: arraste para uma seta, um círculo, uma parte a esconder ou a parte a manter, clique para
uma palavra; o que é escondido não está mais na imagem, e não sob um retângulo que se pudesse levantar, e Ctrl+Z desfaz
a última marca.

*Abrir o relato no GitHub* abre uma nova issue no navegador, a partir do formulário de relatório de bug, já preenchida.
O GitHub não aceita imagem de um programa: ela está na área de transferência, e você a cola no texto (Ctrl+V). Leia o
relato antes de enviar, remova o que você não quer mostrar (caminhos, nomes de engines) e diga o que você fez, o que
esperava e o que aconteceu. O programa não envia nada por conta própria. A mensagem de uma falha ao iniciar abre o mesmo
formulário, sem imagem. As ideias vão para o mesmo lugar: *New issue*, *Idea*.

### Tamanho e posição da janela
<!-- en: window-size-and-place 892d41c4 -->

A janela abre como foi deixada: o tamanho, a posição nas telas, maximizada ou não. Quando a tela em que ela estava
não existe mais (um monitor desconectado), ela abre no meio da tela principal; quando o tamanho não cabe mais na tela
(uma resolução menor), no tamanho padrão. Os painéis arrastados para fora dela, como um tabuleiro destacado, também
voltam para onde estavam (`layout.ini`), e para dentro da janela quando a tela deles não existe mais. O Wayland não
deixa um programa escolher a posição da sua janela: lá, só o tamanho e o estado maximizado são restaurados.

### Renderização da janela
<!-- en: drawing-the-window caff7bef -->

A janela é desenhada com OpenGL 3.2. Onde ele não existe (uma máquina virtual sem aceleração 3D, uma área de
trabalho remota, um servidor antigo), o programa a desenha pelo renderizador do próprio SDL: Direct3D 11 no Windows,
OpenGL 2.1, ou só o processador. O log diz qual, e por que o OpenGL não foi usado; **Preferências** > Renderização
também mostra, com o nome da placa de vídeo quando é o OpenGL que desenha. *Renderização por software* ali (ou
`--software` na linha de comando, para uma única execução) faz o processador desenhar a janela a partir da próxima
inicialização, para um driver gráfico que falha ou trava. Ela usa mais tempo de processador, redesenha só o que muda
(e o que se move, como os relógios, 15 vezes por segundo em vez de 30 enquanto o mouse e o teclado estão parados),
desenha cantos retos, e os painéis do espaço de trabalho flutuam dentro da janela principal em vez de irem para
outra tela. No Wayland (e no macOS) a imagem do processador ainda é mostrada pelo driver gráfico; se não houver
nenhum, inicie o programa com `SDL_VIDEODRIVER=x11`. Quando nenhuma forma de desenhar funciona, uma mensagem avisa
antes de o programa terminar.

### Aparência
<!-- en: appearance 0cb39a56 -->

**Preferências** > *Aparência* escolhe a aparência de todos os tabuleiros do programa (o mosaico ao vivo e a partida
acompanhada, os tabuleiros destacados, a tela grande, uma partida reproduzida em *Partidas*, a aba *Aberturas*, as
aberturas de um livro), com um pequeno tabuleiro ao lado das opções que as mostra:

![Preferências > Aparência: o tabuleiro marrom e as peças Celtic](screenshots/appearance.png)

- **Tabuleiro**: as cores das casas, para o tema claro e para o tema escuro (é desenhado o tabuleiro do tema em
  uso). Uma predefinição (*Cinza-azulado*, as cores das versões anteriores; *Marrom*; *Azul*; *Verde*; *Cinza*), ou
  *Personalizado*: um clique em *Casas claras*, *Casas escuras* ou *Último lance* abre um seletor de cores, e alterar
  uma cor torna o tabuleiro personalizado a partir das cores que ele tinha. *Último lance* é sobreposto às duas casas
  do último lance, com uma transparência que deixa passar a cor da casa.
- **Peças**: um conjunto embutido no programa (*Cburnett*, o padrão; *Chessnut*; *Celtic*; *Fantasy*; *Merida*; os
  autores e as licenças na dica e em `ATTRIBUTION.md`), ou *Sua própria pasta…*: uma pasta de 12 imagens SVG chamadas
  `wK.svg`, `wQ.svg`, `wR.svg`, `wB.svg`, `wN.svg`, `wP.svg` e `bK.svg` … `bP.svg` (rei, dama, torre, bispo, cavalo e
  peão brancos e pretos). As imagens são desenhadas com o nanosvg, como as embutidas: formas simples, preenchimentos,
  contornos e gradientes; sem texto, filtros nem imagens incorporadas. Quando um arquivo falta, tem mais de 1 MB ou não
  é uma imagem que possa ser desenhada, a página diz qual e por quê, as peças padrão são desenhadas enquanto isso, e
  *Ler de novo* relê a pasta depois que os arquivos forem corrigidos. A página web da transmissão mantém as peças
  padrão.
- **Sons dos lances** (desligados por padrão): *Um som para cada lance* toca uma batida curta a cada lance da partida
  acompanhada, em *Ao vivo* e na tela grande, e uma mais pesada para uma captura; não para cada partida do mosaico.
  *Volume*, e *Testar um lance* / *Testar uma captura* para ouvi-los. Os sons são gerados pelo programa (nenhum
  arquivo de som); o dispositivo de som só é aberto enquanto eles estão ligados, e quando não há nenhum o log diz por
  quê e o programa fica em silêncio. Numa visão para estudo, uma tabela de sons e lugares toma o lugar dela (veja
  [Sons nas suas partidas](#sons-nas-suas-partidas)).

- **Figuras na notação** (ligadas por padrão): os lances da página Tabuleiro, nos lances dela e nas linhas da sua
  análise, são escritos com as peças do conjunto escolhido acima (Nf3 vira um cavalo e f3); desligadas, com letras.
- **Logotipos** (desligados por padrão): *Os logotipos dos engines em Ao vivo e na tela grande* desenha o logo de cada
  engine, escolhido na sua ficha (veja abaixo), ao lado do nome dele em *Ao vivo*, nos seus cartões e na tela grande;
  desligados, só os nomes. A página web da transmissão os mostra de qualquer forma.

A paleta de comandos também tem essas opções (*Cores do tabuleiro: Marrom*, *Peças: Celtic*, *Ligar os sons dos lances*,
*Mostrar os logotipos dos engines*…). Elas são guardadas em `settings.json` no perfil; no modo portátil, a pasta de
peças é guardada em relação à pasta do programa.

**Logos dos engines**: a ficha de um engine na página **Engines** tem *Logo* > *Escolher…*, uma imagem PNG, JPEG ou SVG
de no máximo 2 MB (no máximo 4096 pixels em cada direção), mostrada ao lado do nome do engine em *Ao vivo* e na tela
grande quando *Logotipos* está ligado (acima), e na página web da transmissão. A imagem é copiada para a pasta `logos`
do perfil, de modo que o original pode ser movido ou apagado e o perfil movido inteiro; *Remover* a retira (e a cópia
dela, a menos que outro engine a use). O logo pode ser trocado enquanto o engine joga. Enquanto os logotipos estão
desligados, a ficha avisa, com *Mostrar os logotipos*.

### Exibição e entrada do tabuleiro
<!-- en: the-boards-display-and-input a1fb9c8e -->

Numa visão para estudo, *Aparência* tem as opções próprias do espaço Xadrez para os seus tabuleiros (o Tabuleiro de
estudo, as partidas jogadas nele, a apresentação de uma lista); os tabuleiros do espaço Engines mantêm as coordenadas
nas casas, e a sua entrada:

- **Coordenadas**: *Nenhuma*, *Nas casas* (como antes), ou *Em volta do tabuleiro*, as letras abaixo dele e os números
  à esquerda, com o tabuleiro um pouco menor para elas.
- **Barra de avaliação**: *Ao lado do tabuleiro* (o padrão) ou *Oculta*. A barra à esquerda do Tabuleiro mostra a
  avaliação da análise, senão a do último lance que tiver uma; oculta, o espaço dela vai para o tabuleiro, e a aba
  Análise, o gráfico e as setas continuam como estão. Um clique direito na barra oferece *Ocultar a barra de avaliação*,
  e o Ctrl+K tem *Ocultar a barra de avaliação* e *Mostrar a barra de avaliação*; logo depois de ocultada, uma linha sob
  o tabuleiro diz como trazê-la de volta, até o lance seguinte. O Tabuleiro do espaço Engines mantém a sua barra.
- **Lances**: uma peça desliza até a sua casa, *Sem animação*, *Rápido*, *Normal* (o padrão) ou *Lento*: os lances
  jogados, os lances percorridos com as setas, os do adversário. Uma peça solta com o mouse não desliza de novo.
- **Entrada**: *Um clique basta* joga com um clique uma peça que tem um único lance legal, e com um clique numa casa
  que uma única peça pode alcançar leva essa peça até ela. *Sempre promover a dama* transforma em dama um peão que
  chega à última fileira; Alt mantido pressionado quando ele chega oferece as outras peças. Os dois começam
  desligados.
- **Tabuleiro**: três tabuleiros com veios ao lado das cores lisas, *Madeira clara*, *Nogueira* e *Mármore*; os veios
  são desenhados pelo programa, então nenhuma imagem vem com eles.
- **Notação**: os lances em *A fonte da interface*, *Com serifa* (uma fonte serifada do sistema: DejaVu Serif, Noto
  Serif ou Liberation Serif no Linux, Georgia ou Times no Windows e no macOS; sem nenhuma, é usada a fonte da
  interface, e a página avisa) ou *Largura fixa*; a 90, 100, 115 ou 130 % do tamanho da interface; e as peças dela
  como as *Figuras* do conjunto, *As letras da interface*, ou as letras de outro idioma (inglês K Q R B N, alemão K D T
  L S, francês R D T F C…), para ler um livro escrito nele. O PGN mantém as letras inglesas. *Diagramas*: os pequenos
  tabuleiros na notação, após *Os marcados*, após esses e os momentos-chave da revisão, ou *Nenhum* (veja [As
  ferramentas do anotador](#as-ferramentas-do-anotador)).
- **Ortografia**: os dicionários dos idiomas dos comentários, cada um com o tamanho e a licença dele, baixados ou
  removidos aqui (veja [As ferramentas do anotador](#as-ferramentas-do-anotador)).

Cada escolha é vista na hora no pequeno tabuleiro ao lado delas e na página Tabuleiro.

### Sons nas suas partidas
<!-- en: sounds-in-your-games 56ad76a2 -->

Numa visão para estudo, *Aparência* > *Sons* substitui a linha dos sons dos lances por uma tabela. *Sons nas suas
partidas* os liga (desligados no início), com o *Volume* deles; depois cada som é marcado onde é ouvido:

- os sons: *Um lance* (uma batida), *Uma captura* (mais pesada), *Um xeque* (mais aguda), *O relógio acabando* (dois
  tique-taques, uma vez por partida, abaixo de um décimo do seu tempo ou de dez segundos; nem com um tempo fixo por
  lance, nem sem relógio) e *O fim da partida* (duas notas suaves descendentes); *Testar* toca cada um;
- os lugares: *Ao vivo, tela grande* (a partida acompanhada, como antes, e a partida de uma transmissão acompanhada no
  Tabuleiro), *Tabuleiro de estudo* (os lances jogados e os percorridos para a frente; desligado no início), *Contra um
  engine*, *No Lichess* e *Treino*.

Um lance toca o mais forte dos seus sons que estiver marcado: o fim, um xeque, uma captura, um lance. *Um som quando a
avaliação dá um salto* toca duas notas ascendentes quando a análise do Tabuleiro de estudo muda um peão ou mais, ou
encontra um mate, para que você levante os olhos a tempo; nunca durante uma partida. Os sons são gerados pelo
programa; sem um dispositivo de som, o log diz por quê e o programa fica em silêncio. O microfone que uma aula escuta
também é escolhido ali, na linha *Microfone* sob a tabela: veja [Uma aula gravada no
tabuleiro](#uma-aula-gravada-no-tabuleiro). Já a última linha da tabela anuncia os lances em voz alta: veja [Os lances
anunciados em voz alta](#os-lances-anunciados-em-voz-alta).

### Os lances anunciados em voz alta
<!-- en: the-moves-said-aloud bad77f5d -->

A voz anuncia os lances, para que uma partida possa ser acompanhada sem olhar para a tela: num tabuleiro eletrônico,
numa partida às cegas, do outro lado da sala. Em *Aparência* > *Sons*, a linha *Os lances anunciados em voz alta* sob a
tabela dos sons é marcada onde a voz fala (desmarcada em todo lugar no início): *Ao vivo, tela grande*, *Tabuleiro de
estudo*, *Contra um engine*, *No Lichess* e *Treino*. *Sons nas suas partidas* precisa estar ligado; a voz segue o
*Volume* deles, e um lance anunciado substitui o seu som. *Testar* anuncia um lance como você vai ouvi-lo.
<kbd>Ctrl</kbd>+<kbd>K</kbd> *Anunciar os lances em voz alta* marca ou desmarca a linha do lugar onde você está (no
Tabuleiro durante uma partida contra um engine: *Contra um engine*), e liga os sons se estavam desligados.

Um lance é anunciado como os jogadores o dizem, no idioma da interface: uma peça, a captura, a casa ("Cavalo toma e5,
xeque"), a coluna ou a fileira da peça quando duas delas poderiam ir para lá ("Torre um a3"); um peão só pela casa
("e4"), pela coluna quando captura ("d toma e5"); "Roque pequeno", "Roque grande"; uma promoção, a casa e depois a peça ("e8, dama"); en passant ("d
toma e6, en passant"); depois "xeque" ou "xeque-mate". As letras das casas são ditas pelo nome: "é cinco" em português,
"ee five" em inglês. Nunca uma avaliação, uma ameaça ou um conselho: só o que o tabuleiro mostra.

O cartão ao lado da tabela, *A voz dos lances*:

- *A voz*: *Masculina* (o padrão) ou *Feminina*; <kbd>Ctrl</kbd>+<kbd>K</kbd> *A voz: masculina*, *A voz: feminina*.
- *O que é anunciado*: *O lance do adversário* (o padrão: o seu, você acabou de jogá-lo) ou *Os lances dos dois lados*,
  o seu anunciado quando você o joga, para partidas às cegas.
- *O fim* (marcado): o resultado e o motivo quando uma partida termina: "As pretas abandonam. As brancas vencem.",
  "Empate por repetição."
- *O relógio* (marcado): o seu relógio, numa partida contra um engine ou no Lichess: "Resta um minuto" quando ele fica
  abaixo de um minuto (numa partida que começou com mais), depois "Dez segundos"; cada aviso uma vez, e de novo depois
  que um incremento levou o relógio de volta acima do dobro. Eles substituem os dois tique-taques de *O relógio
  acabando*.
- *O que você vai ouvir*: o lance que *Testar* anuncia, com as palavras e a voz escolhidas.
- O idioma: o da interface. Quando ninguém que fale um idioma ouviu ainda a voz dele, isso aparece ao lado da voz,
  *ainda não verificada de ouvido*, até que alguém a ouça.

Onde a voz fala, cada lugar só quando a sua caixa está marcada:

- *Contra um engine* (as partidas da página Jogar, as de um torneio também): o lance do engine assim que é jogado, antes
  que você o jogue pelo engine num tabuleiro eletrônico, cujo cartão diz então o que foi anunciado, com *Anunciar de
  novo*. O seu também com *Os lances dos dois lados*. O fim, e o seu relógio.
- *No Lichess*: os lances do seu adversário (os seus também com os dois lados), o seu relógio e o fim; nada mais, nunca
  (o jogo limpo não muda).
- *Ao vivo, tela grande*: cada lance da partida acompanhada, conforme chega, em *Ao vivo*, na tela grande e na partida
  de uma transmissão acompanhada no Tabuleiro.
- *Tabuleiro de estudo*: os lances jogados, e os percorridos para a frente um a um. No Tabuleiro, uma sequência de
  lances (uma seta mantida pressionada, a roda: um lance menos de um terço de segundo depois do anterior) não anuncia
  nada, e interrompe a frase que está sendo dita.
- *Treino*: os lances do adversário nos problemas e exercícios, os do engine numa partida às cegas da [visão do
  tabuleiro](#visão-do-tabuleiro); os seus também com os dois lados.

Uma frase é ouvida inteira: uma nova, enquanto outra é dita, espera o fim dela, só a mais recente, para que a voz nunca
fique mais de um lance atrás do tabuleiro. <kbd>Alt</kbd>+<kbd>S</kbd> no Tabuleiro (<kbd>Ctrl</kbd>+<kbd>K</kbd>
*Anunciar de novo o último lance*) anuncia de novo na hora o último lance do tabuleiro. Quando os lances são anunciados,
o cartão da partida diz isso ("Os lances do engine anunciados em voz alta, uma voz masculina") com um link para
*Preferências* › *Sons*, e a faixa do jogador acima do tabuleiro mostra as palavras ditas ao lado do lance.

Uma partida de uma das variantes do Lichess (crazyhouse, três xeques…) não é anunciada: os lances dela mantêm os seus
sons, pois uma peça colocada não tem palavras. As vozes vêm com o RookStudio: uma masculina e uma feminina em cada um
dos oito idiomas da interface, feitas uma vez pelo projeto com o Qwen3-TTS, poucos megabytes no total. Nada é baixado,
nada sai da máquina, nada roda na placa de vídeo. Uma voz é decodificada na primeira vez que fala, em segundo plano; as
outras ficam como vieram. Sem um dispositivo de áudio, sem uma voz para o idioma da interface, ou numa compilação sem
decodificador de vídeo, o cartão diz por quê, e os lances mantêm os seus sons.

### O tabuleiro 3D
<!-- en: the-3d-board cc0dd596 -->

**Preferências** > *Aparência* > *Tabuleiro 3D* > *O tabuleiro da página Tabuleiro em 3D* desenha o tabuleiro da
página [Tabuleiro](#tabuleiro) em três dimensões, como a fotografia de um tabuleiro de verdade (desativado por padrão;
todos os outros tabuleiros continuam planos). A placa de vídeo o calcula por path tracing: a imagem fica mais nítida
por alguns segundos enquanto nada se move, alguns milissegundos da placa a cada quadro, e depois a placa descansa;
enquanto o tabuleiro gira, uma imagem mais grosseira fica no lugar. O pequeno tabuleiro de *Aparência* passa então a
ser desenhado em 3D também, para que as escolhas ao lado apareçam à medida que mudam:

- a iluminação, como os fotógrafos iluminam uma natureza-morta: *Estúdio*, *Low key*, *High key*, *Showroom*, *Luz de
  janela*, *Hora dourada* ou *Salão de torneio*;
- *Exposição*: mais claro ou mais escuro do que a iluminação deixa, em stops, cada um dobrando ou dividindo pela
  metade a luz;
- *Qualidade*: as amostras de que a imagem é feita antes de descansar, 512 por padrão; menos poupam o gráfico de um
  processador durante os torneios;
- *Verniz*, de uma madeira encerada e fosca a uma camada em que as luzes aparecem, e *Brilho*, do acetinado ao
  espelho;
- *Padrão* devolve a exposição, a qualidade, o verniz e o brilho ao que eram; a iluminação fica.

O que o tabuleiro plano mostra está nele: a barra de avaliação, o último lance, a peça pegada e para onde ela pode ir,
um rei em xeque, as setas da análise, que aparecem de leve através das peças, a resposta que o engine que jogou o lance
esperava, tracejada, o julgamento do lance como selo acima da sua casa e a moldura de uma linha mostrada no lugar da
partida. Um clique esquerdo escolhe uma casa como no tabuleiro plano, numa peça ou no tabuleiro atrás dela, e uma peça
pode ser arrastada, com o fantasma dela seguindo o ponteiro (veja [Tabuleiro](#tabuleiro)). Se você mantiver o botão
direito pressionado enquanto move o mouse, a câmera gira em volta do tabuleiro (um clique direito sem mover continua
soltando a peça pegada), a roda aproxima, e um clique da roda traz a vista de volta; girar o tabuleiro (F) faz a câmera
dar meia-volta.

O tabuleiro 3D precisa do OpenGL 3.3. Onde a janela é desenhada sem ele (o renderizador por software de
[Renderização da janela](#renderização-da-janela), algumas máquinas virtuais e áreas de trabalho remotas), os
tabuleiros continuam planos e *Aparência* diz por quê. As peças são as Staunton-Pieces de clarkerubber, sob a licença
MIT; *Aparência* tem o link para elas.

## Atalhos de teclado
<!-- en: keyboard-shortcuts 5d80bbb4 -->

Estas são as teclas originais; numa visão para estudo, *Preferências* > *Teclas* as altera (veja [Suas teclas, e as
configurações de volta ao padrão](#suas-teclas-e-as-configurações-de-volta-ao-padrão)).

| Teclas | Onde | O que fazem |
|---|---|---|
| <kbd>Ctrl</kbd>+<kbd>K</kbd> | Em todo lugar | A paleta de comandos |
| <kbd>Ctrl</kbd>+<kbd>1</kbd>, <kbd>Ctrl</kbd>+<kbd>2</kbd>, <kbd>Ctrl</kbd>+<kbd>3</kbd> | Em todo lugar | Mostrar a primeira, a segunda, a terceira visão |
| <kbd>Ctrl</kbd>+<kbd>B</kbd> | Em todo lugar | Recolher a barra lateral; de novo: expandi-la |
| <kbd>F1</kbd> | Em todo lugar | Este guia, na seção do que está sob o mouse; de novo: fecha-o |
| <kbd>F11</kbd> | Em todo lugar | Tela cheia, e volta (a janela própria de um tabuleiro destacado quando ele tem o teclado) |
| <kbd>Ctrl</kbd>+roda, <kbd>Ctrl</kbd>+<kbd>+</kbd>, <kbd>Ctrl</kbd>+<kbd>-</kbd> | Em todo lugar | Tamanho da interface; <kbd>Ctrl</kbd>+<kbd>0</kbd>: volta a 100 % |
| <kbd>Enter</kbd>, <kbd>Esc</kbd> | Um campo numérico | Calcular o valor; devolver ao campo o valor que ele tinha |
| <kbd>Alt</kbd>+<kbd>←</kbd>, <kbd>Alt</kbd>+<kbd>→</kbd> | O painel do guia | Voltar, avançar |
| <kbd>Ctrl</kbd>+<kbd>F</kbd> | O painel do guia | Buscar no guia |
| <kbd>Esc</kbd> | O painel do guia | Fechá-lo |
| <kbd>↑</kbd> <kbd>↓</kbd>, <kbd>Page Up</kbd> <kbd>Page Down</kbd> | A paleta de comandos | Escolher |
| <kbd>Enter</kbd>, <kbd>Esc</kbd> | A paleta de comandos | Executar, fechar |
| <kbd>←</kbd> <kbd>→</kbd> <kbd>Home</kbd> <kbd>End</kbd> | Um tabuleiro que mostra uma partida | Lance anterior, próximo lance, início, último lance |
| <kbd>F</kbd> | Um tabuleiro | Girá-lo |
| <kbd>A</kbd> | Um tabuleiro | Abrir a posição na página Tabuleiro e analisá-la; na página Tabuleiro: iniciar ou parar a análise |
| <kbd>End</kbd> | A partida em foco em *Ao vivo* | Voltar ao lance atual |
| <kbd>Ctrl</kbd>+<kbd>V</kbd> | A página Tabuleiro | Colar um FEN, uma linha EPD, um PGN ou uma lista de lances |
| <kbd>G</kbd> | A página Tabuleiro | Analisar a partida, passada após passada; de novo: parar |
| <kbd>X</kbd> | A página Tabuleiro | Mostrar ou ocultar a ameaça |
| <kbd>Alt</kbd>+<kbd>P</kbd> | O Tabuleiro de estudo | Manter o primeiro engine na posição mostrada; de novo: ele volta a acompanhar o tabuleiro (numa arena do Lichess: a pausa da arena) |
| <kbd>Alt</kbd>+<kbd>E</kbd> | O Tabuleiro de estudo | Todos os lances legais avaliados pelo primeiro engine; de novo: a tabela fechada |
| <kbd>Alt</kbd>+<kbd>S</kbd> | O Tabuleiro de estudo | Anunciar de novo o último lance (veja [Os lances anunciados em voz alta](#os-lances-anunciados-em-voz-alta)) |
| <kbd>N</kbd>, <kbd>Shift</kbd>+<kbd>N</kbd> | A página Tabuleiro | O próximo, o anterior lance marcado pela análise |
| <kbd>↓</kbd>, <kbd>↑</kbd> | O Tabuleiro de estudo | Entrar na variante do próximo lance (de novo: na seguinte), sair dela |
| <kbd>Ctrl</kbd>+<kbd>G</kbd> | O Tabuleiro de estudo | Ir a um lance pelo número |
| <kbd>Ctrl</kbd>+<kbd>F</kbd> | O Tabuleiro de estudo | Procurar um lance ou uma palavra dos comentários; <kbd>Enter</kbd>, <kbd>Shift</kbd>+<kbd>Enter</kbd>: o próximo, o anterior |
| <kbd>=</kbd> <kbd>+</kbd> <kbd>-</kbd> <kbd>~</kbd> | O Tabuleiro de estudo | O símbolo da posição depois do lance: `=`, `+=`, `+/-`, `+-` e os das pretas, `~` incerta |
| <kbd>Ctrl</kbd>+<kbd>L</kbd> | Um comentário sendo escrito | Um link: uma partida a citar, uma página web ou uma imagem; <kbd>←</kbd> <kbd>→</kbd> de um ao outro |
| <kbd>Alt</kbd>+<kbd>L</kbd> | Um comentário sendo escrito | O próximo idioma do comentário; no último: o inglês, senão a lista de idiomas |
| <kbd>↑</kbd> <kbd>↓</kbd>, <kbd>Enter</kbd>, <kbd>Esc</kbd> | A lista de idiomas de um comentário | Escolher um idioma; adicioná-lo (ou o código digitado); de volta ao comentário |
| <kbd>Esc</kbd> | A página Tabuleiro | A partida de volta depois que uma linha foi mostrada; soltar a peça levantada; uma partida acompanhada a partir de um mosaico: voltar ao mosaico |
| <kbd>Ctrl</kbd>+<kbd>O</kbd>, <kbd>Ctrl</kbd>+<kbd>N</kbd> | Uma visão para estudo | Abrir um arquivo PGN na página Tabuleiro; uma nova partida nela (na página Bases, com uma base escolhida: um novo texto dela) |
| <kbd>Ctrl</kbd>+<kbd>Tab</kbd>, <kbd>Ctrl</kbd>+<kbd>Shift</kbd>+<kbd>Tab</kbd> | Uma visão para estudo | As partidas recentes; soltar o Ctrl abre a escolhida |
| <kbd>Enter</kbd> | A página Início | Retomar a partida do tabuleiro; com um torneio seu esperando: o cartão dele na página Jogar |
| Uma letra de um lance | O Tabuleiro de estudo | Digitar o lance: os lances legais que começam assim são oferecidos, nas letras do idioma da interface ou nas inglesas; <kbd>↑</kbd> <kbd>↓</kbd> escolhem, Enter o joga |
| <kbd>@</kbd>, a letra de uma peça e depois <kbd>@</kbd> | Uma partida de crazyhouse no Tabuleiro | Digitar uma colocação: `@d6` um peão, `N@d4` um cavalo, também nas letras da interface (C@d4 em português) |
| Um algarismo | O Tabuleiro de estudo | O campo de lance, para um tempo de relógio depois do lance (`1:12`, `+3:40`) ou o resultado (`1-0`, `0-1`, `1/2`) |
| <kbd>Tab</kbd> | O campo de lance, *Não é um lance legal aqui* | Manter o lance como escrito, no fim de uma linha: ele fica em espera em laranja para ser reparado |
| <kbd>Enter</kbd>, <kbd>1</kbd> … <kbd>4</kbd>, <kbd>Esc</kbd>, <kbd>Ctrl</kbd>+<kbd>Z</kbd> | O painel de reparo dos lances em espera | Aceitar o lance escolhido; escolher um; deixá-los em espera; desfazer o reparo |
| <kbd>Enter</kbd>, <kbd>Shift</kbd>+<kbd>Enter</kbd> | O Tabuleiro de estudo | Um comentário após o lance, antes dele |
| <kbd>!</kbd> <kbd>?</kbd> | O Tabuleiro de estudo | O símbolo do lance; dois sinais seguidos: `!!`, `??`, `!?`, `?!` |
| <kbd>Delete</kbd> | O Tabuleiro de estudo | Apagar os lances a partir do mostrado |
| <kbd>Alt</kbd>+<kbd>↑</kbd> | O Tabuleiro de estudo | Subir a variante, até chegar à linha principal |
| <kbd>Alt</kbd>+<kbd>V</kbd>, <kbd>Alt</kbd>+<kbd>Shift</kbd>+<kbd>V</kbd> | O Tabuleiro de estudo | Recolher ou expandir a variante em que você está; recolher todas as variantes menos a linha em que você está |
| <kbd>Ctrl</kbd>+<kbd>D</kbd> | O Tabuleiro de estudo | Marcar um diagrama após o lance mostrado; de novo: retirá-lo |
| <kbd>Alt</kbd>+<kbd>0</kbd> | O Tabuleiro de estudo | Um lance nulo: o lado que tem a vez passa |
| <kbd>Ctrl</kbd>+<kbd>Z</kbd>, <kbd>Ctrl</kbd>+<kbd>Y</kbd> | O Tabuleiro de estudo | Desfazer, refazer |
| <kbd>Ctrl</kbd>+<kbd>S</kbd>, <kbd>Ctrl</kbd>+<kbd>Shift</kbd>+<kbd>S</kbd> | O Tabuleiro de estudo | Salvar a partida; salvar uma cópia em outro lugar |
| <kbd>Ctrl</kbd>+<kbd>←</kbd>, <kbd>Ctrl</kbd>+<kbd>→</kbd> | O Tabuleiro de estudo | A partida anterior, a seguinte da lista de onde ela veio |
| <kbd>Ctrl</kbd>+<kbd>Enter</kbd>, <kbd>Ctrl</kbd>+<kbd>←</kbd>, <kbd>Ctrl</kbd>+<kbd>→</kbd> | Uma partida de um evento no Tabuleiro de estudo | Salvá-la e abrir a próxima a digitar; a partida anterior, a seguinte, na ordem de rodada e tabuleiro |
| <kbd>Ctrl</kbd>+<kbd>Shift</kbd>+<kbd>C</kbd> | O Tabuleiro de estudo | O diagrama da posição na área de transferência, como imagem |
| <kbd>Alt</kbd>+<kbd>H</kbd> | O Tabuleiro de estudo | Expandir os cabeçalhos da partida (durante um exercício ou uma partida contra um engine: a próxima dica) |
| <kbd>Alt</kbd>+<kbd>1</kbd> … <kbd>Alt</kbd>+<kbd>6</kbd> | O Tabuleiro de estudo | As abas Notação, Análise, Árvore, Referências, Perguntas e Finais |
| <kbd>Alt</kbd>+<kbd>C</kbd> | O Tabuleiro de estudo | O assistente comenta o lance |
| <kbd>Alt</kbd>+<kbd>C</kbd> | Enquanto uma aula é gravada | Um novo capítulo; <kbd>Enter</kbd> mantém o título dele, <kbd>Esc</kbd> o nome padrão |
| <kbd>Alt</kbd>+<kbd>O</kbd>, depois <kbd>1</kbd> … <kbd>8</kbd> | O Tabuleiro de estudo | A barra de sobreposições; cada sobreposição ligada ou desligada |
| <kbd>Alt</kbd>+<kbd>L</kbd> | O Tabuleiro de estudo | Partidas parecidas com esta, no lugar das abas; de novo, ou Esc: as abas |
| <kbd>Espaço</kbd> | O Tabuleiro de estudo | Reproduzir a partida automaticamente; de novo: parar (um vídeo ou uma aula ao lado da partida: reproduzi-lo ou pausá-lo) |
| <kbd>Espaço</kbd>, <kbd>Shift</kbd>+<kbd>←</kbd>, <kbd>Shift</kbd>+<kbd>→</kbd> | Um vídeo ou uma aula ao lado da partida | Reproduzir ou pausar; dez segundos para trás, para a frente |
| <kbd>→</kbd> | Um vídeo sincronizado com os lances | Ir ao próximo lance e marcá-lo no tempo do vídeo |
| <kbd>Enter</kbd>, <kbd>Esc</kbd> | O cartão de um vídeo a anexar | Anexá-lo; cancelar, ou parar a cópia |
| <kbd>Ctrl</kbd>+<kbd>R</kbd> | O Tabuleiro de estudo | Gravar uma aula, ou continuar a da partida; de novo: parar |
| <kbd>Alt</kbd>+<kbd>←</kbd>, <kbd>Alt</kbd>+<kbd>→</kbd> | Uma aula reproduzida | O capítulo anterior, o próximo |
| <kbd>Enter</kbd>, <kbd>Esc</kbd> | O cartão de uma aula | Abrir as configurações de som, manter a gravação interrompida, remover a aula; fechar, mais tarde, cancelar |
| <kbd>Esc</kbd> | A imagem de um comentário ampliada | De volta aos lances |
| <kbd>↑</kbd> <kbd>↓</kbd>, <kbd>Enter</kbd>, <kbd>Esc</kbd> | A tela *Mesclar uma partida…* | Escolher uma partida; mesclar; de volta aos lances (enquanto partidas são mescladas: cancelar) |
| <kbd>←</kbd> <kbd>→</kbd>, <kbd>F3</kbd>, <kbd>Shift</kbd>+<kbd>F3</kbd>, <kbd>Esc</kbd> | Duas partidas comparadas | Percorrer a coluna escolhida; a próxima diferença, a anterior; A de volta, depois o fim da comparação |
| <kbd>Enter</kbd>, <kbd>Esc</kbd> | A tela *Anotar com partidas anteriores…* | Escrever tudo; de volta aos lances (enquanto as partidas são lidas: cancelar) |
| <kbd>Espaço</kbd>, <kbd>→</kbd>, <kbd>Esc</kbd> | A apresentação de uma lista | Pausa, a próxima partida, fim da apresentação |
| <kbd>Alt</kbd>+<kbd>Enter</kbd> | A paleta de comandos | Uma tecla sua para o comando escolhido |
| <kbd>Alt</kbd>+<kbd>Q</kbd> | O Tabuleiro de estudo | Por que não? O lance testado contra o da partida, ou o lance da partida contra o melhor da revisão |
| <kbd>Espaço</kbd>, <kbd>Enter</kbd>, <kbd>Alt</kbd>+<kbd>Q</kbd>, <kbd>Esc</kbd> | A visita guiada | "Não sei", o próximo momento, por que não outro lance, parar |
| <kbd>Alt</kbd>+<kbd>F</kbd>, <kbd>Alt</kbd>+<kbd>A</kbd>, <kbd>Alt</kbd>+<kbd>X</kbd>, <kbd>Alt</kbd>+<kbd>G</kbd>, <kbd>Alt</kbd>+<kbd>N</kbd>, <kbd>Alt</kbd>+<kbd>Shift</kbd>+<kbd>N</kbd> | O Tabuleiro de estudo | O que F, A, X, G, N e Shift+N fazem no Tabuleiro dos engines (aqui, as letras digitam lances) |
| <kbd>↑</kbd> <kbd>↓</kbd>, <kbd>Enter</kbd>, <kbd>*</kbd> | A aba Árvore | Escolher um lance, jogá-lo, marcá-lo no repertório ativo |
| <kbd>Alt</kbd>+<kbd>R</kbd> | O Tabuleiro de estudo | Pôr a partida num repertório, num painel acima das abas |
| <kbd>-</kbd> <kbd>+</kbd>, <kbd>Enter</kbd>, <kbd>Ctrl</kbd>+<kbd>Z</kbd>, <kbd>Esc</kbd> | O painel *Para o repertório* | Um lance a menos ou a mais; adicioná-lo; desfazê-lo; fechar o painel |
| <kbd>Enter</kbd>, <kbd>Esc</kbd>, setas | A tela *Novo repertório…* | Criá-lo, ou adotar o repertório inicial escolhido; voltar à página; escolher um repertório inicial |
| <kbd>Ctrl</kbd>+<kbd>Page Down</kbd>, <kbd>Ctrl</kbd>+<kbd>Page Up</kbd> | Um repertório na página Aberturas | A próxima aba, a anterior |
| <kbd>↑</kbd> <kbd>↓</kbd>, <kbd>←</kbd> <kbd>→</kbd>, <kbd>Enter</kbd>, <kbd>I</kbd> | A árvore de um repertório | Escolher uma linha, recolher ou expandir o ramo dela, mostrá-la na página Tabuleiro, marcar o seu lance como importante |
| <kbd>Ctrl</kbd>+<kbd>Z</kbd> | A página Aberturas | Desfazer a última marca de um lance importante, senão o repertório que acabou de ser criado |
| <kbd>Tab</kbd>, depois <kbd>↑</kbd> <kbd>↓</kbd>, <kbd>←</kbd> <kbd>→</kbd>, <kbd>Enter</kbd>, <kbd>Esc</kbd> | *Treinar a partir daqui* | As teclas para o painel: o modo, as vezes, iniciar; as teclas de volta para a árvore |
| <kbd>Enter</kbd> | A aba *Treino* de um repertório | Iniciar o treino do repertório mostrado |
| <kbd>↑</kbd> <kbd>↓</kbd>, <kbd>→</kbd> <kbd>←</kbd>, <kbd>Enter</kbd> | O catálogo de aberturas | Escolher uma família ou uma variante; abrir a família, voltar às famílias; mostrar a variante na página Tabuleiro |
| <kbd>Ctrl</kbd>+<kbd>F</kbd>, <kbd>Ctrl</kbd>+<kbd>Z</kbd> | O catálogo de aberturas | Buscar um nome ou lances; retirar os lances adicionados ao repertório |
| <kbd>Alt</kbd>+<kbd>H</kbd>, <kbd>Espaço</kbd>, <kbd>Esc</kbd> | Uma sessão de treino | A próxima dica, "Não sei", parar |
| <kbd>Enter</kbd>, <kbd>Ctrl</kbd>+<kbd>Z</kbd> | Uma sessão de treino | A próxima posição, ou de novo após uma resposta errada; desfazer um lance adicionado ao repertório |
| <kbd>Enter</kbd> | A página Treino | Revisar tudo; ou iniciar os problemas depois de clicar numa das escolhas deles |
| <kbd>Enter</kbd> | Os cursos da página Treino | Retomar o curso em andamento mais recente |
| <kbd>Alt</kbd>+<kbd>H</kbd>, <kbd>Esc</kbd> | A pergunta de um curso | A próxima dica (primeiro a do autor), parar |
| <kbd>←</kbd> <kbd>→</kbd>, <kbd>End</kbd> | A pergunta de um curso | Percorrer os lances lidos antes dela; voltar à pergunta |
| <kbd>Enter</kbd>, <kbd>←</kbd> <kbd>→</kbd> | A resposta de um curso | A próxima pergunta; percorrer a variante do anotador mostrada, ou a partida |
| <kbd>Enter</kbd>, <kbd>Esc</kbd>, <kbd>Delete</kbd> | Uma pergunta sendo escrita na notação | Mantê-la; deixar o lance como estava; remover a pergunta (nenhum campo sendo escrito) |
| <kbd>Alt</kbd>+<kbd>H</kbd>, <kbd>Espaço</kbd>, <kbd>Esc</kbd> | Uma série de problemas | A próxima dica, "Não sei", parar |
| <kbd>Enter</kbd>, <kbd>→</kbd> | Uma série de problemas | O próximo problema, ou de novo após uma resposta errada; a solução um lance de cada vez |
| <kbd>Enter</kbd>, <kbd>Backspace</kbd>, <kbd>Ctrl</kbd>+<kbd>Enter</kbd> | Cálculo, os candidatos | Adicionar o lance digitado; retirar o último; os candidatos estão prontos |
| <kbd>Tab</kbd>, <kbd>Shift</kbd>+<kbd>Tab</kbd>, <kbd>↑</kbd> <kbd>↓</kbd> | Cálculo, as linhas | A próxima linha, a anterior; o veredicto no fim da linha |
| <kbd>Shift</kbd> mantido, <kbd>Ctrl</kbd>+<kbd>Enter</kbd> | Cálculo, as linhas | A posição no fim da linha em foco (um toque: 2 segundos); verificar |
| <kbd>Alt</kbd>+<kbd>H</kbd>, <kbd>Esc</kbd> | Cálculo | O momento, depois a ideia; parar (enquanto o engine verifica: voltar às linhas) |
| <kbd>Enter</kbd>, <kbd>←</kbd> <kbd>→</kbd>, <kbd>Home</kbd> | Cálculo, o veredicto | Outro exercício; percorrer a linha mostrada; voltar ao exercício |
| <kbd>Enter</kbd> | A parte Coleções | Abrir a coleção escolhida |
| <kbd>Enter</kbd>, <kbd>Esc</kbd> | A página de uma coleção | Resolver os exercícios dela (só os não encontrados, quando escolhido); voltar às coleções |
| <kbd>Enter</kbd>, <kbd>Esc</kbd> | O painel *Extrair exercícios…* | Iniciar a busca em segundo plano; fechar o painel |
| <kbd>Alt</kbd>+<kbd>H</kbd>, <kbd>Espaço</kbd>, <kbd>Esc</kbd> | Um exercício dos seus erros | A próxima dica, "Não sei", parar |
| <kbd>Enter</kbd> | Um exercício dos seus erros | O próximo exercício, ou de novo após uma resposta errada |
| <kbd>Enter</kbd>, <kbd>Esc</kbd> | Adivinhar os lances | A partida continua na hora após uma pontuação; parar |
| <kbd>Alt</kbd>+<kbd>H</kbd>, <kbd>P</kbd> | Adivinhar os lances | A próxima dica; uma pausa para analisar, de novo (ou Esc): voltar à pergunta |
| <kbd>Enter</kbd>, <kbd>Espaço</kbd> | Adivinhar os lances, um palpite que vale 0 ou 1 | Uma segunda tentativa; mostrar o lance da partida |
| <kbd>Shift</kbd>+<kbd>Alt</kbd>+<kbd>G</kbd> | O Tabuleiro acompanhando uma partida ao vivo | Adivinhar o próximo lance dela, ligar ou desligar |
| <kbd>↑</kbd> <kbd>↓</kbd>, <kbd>Enter</kbd> | Os finais da página Treino | Escolher um final depois de clicar num; jogá-lo |
| <kbd>Ctrl</kbd>+<kbd>Z</kbd>, <kbd>Alt</kbd>+<kbd>H</kbd>, <kbd>Esc</kbd> | Um final contra as tablebases | Desfazer um lance, a próxima dica (o lance certo na última etapa), parar |
| <kbd>Enter</kbd> | Um final contra as tablebases | Após uma falha: desfazê-la; no fim: de novo, ou o próximo |
| <kbd>Enter</kbd>, <kbd>Esc</kbd> | Visão do tabuleiro | Começar, continuar; parar |
| <kbd>Enter</kbd> | A página Jogar | Jogar uma partida contra o engine escolhido; baixar o Maia-3 ou o Fairy-Stockfish quando a página os oferece |
| <kbd>←</kbd> <kbd>→</kbd> | A página Jogar, como um humano | O rating do Maia-3, em passos de 50 |
| <kbd>←</kbd> <kbd>→</kbd>, <kbd>Enter</kbd>, <kbd>Esc</kbd> | O histórico do seu rating contra engines | Escolher uma partida contada no gráfico; abri-la no Tabuleiro; voltar à página Jogar |
| <kbd>Ctrl</kbd>+<kbd>Z</kbd>, <kbd>Alt</kbd>+<kbd>H</kbd> | Uma partida contra um engine | Voltar o seu último lance; a próxima dica |
| <kbd>P</kbd> | Uma partida contra um engine | Pausá-la, com os dois relógios parados; de novo: retomá-la (também uma partida guardada em pausa) |
| <kbd>Alt</kbd>+<kbd>M</kbd> | Uma partida contra um engine | Fazer o engine jogar agora, enquanto ele busca |
| <kbd>Enter</kbd> | Uma partida contra um engine | Confirmar *Abandonar…*; retomar uma partida guardada quando o RookStudio fechou; depois que ela termina, revisá-la (com um objetivo: jogar a posição de novo; uma partida de torneio: a próxima partida) |
| <kbd>↓</kbd> <kbd>↑</kbd>, <kbd>Enter</kbd> | O fim de uma partida que deixa táticas para você | Escolher uma tática que ele lhe deixou; abrir a posição dela no Tabuleiro |
| <kbd>Esc</kbd>, <kbd>Enter</kbd> | Um lance retido pelo aviso | Pensar de novo; jogá-lo mesmo assim |
| <kbd>Esc</kbd> | Uma posição jogada com objetivo | Desistir do objetivo |
| <kbd>Enter</kbd> | A página Jogar, um torneio seu | Iniciar o torneio proposto; jogar a sua próxima partida (voltar a ela, ou retomá-la) |
| <kbd>Enter</kbd>, <kbd>Esc</kbd> | Desistir de um torneio seu | Desistir; continuar jogando |
| <kbd>Enter</kbd>, <kbd>Esc</kbd> | A página Jogar, no Lichess | Aceitar o desafio recebido, senão buscar uma partida; cancelar a busca ou o desafio |
| <kbd>Enter</kbd>, <kbd>Esc</kbd> | Uma partida no Lichess | Enviar o lance por correspondência em espera, confirmar *Abandonar…*; desfazer o lance em espera ou antecipado |
| <kbd>Enter</kbd> | A página Jogar, os torneios do Lichess | Entrar na arena ou no torneio suíço mostrado (na primeira vez: autorizar no Lichess) |
| <kbd>Alt</kbd>+<kbd>P</kbd> | Em todo lugar, numa arena do Lichess | Pausar na arena, com as ajudas de volta; de novo: de volta à arena |
| Uma letra, depois um número | As coordenadas, *Onde está…?* | Nomear uma casa |
| <kbd>Shift</kbd> mantido, <kbd>F2</kbd> | Às cegas | As peças mostradas por 2 segundos, três vezes por partida; *Onde está…?* |
| <kbd>N</kbd>, <kbd>n</kbd>, <kbd>-</kbd> | Uma linha lida de cabeça | A peça como o FEN a escreve (um cavalo branco, um preto), ou nenhuma |
| <kbd>↑</kbd> <kbd>↓</kbd>, <kbd>Enter</kbd> | Uma lista de partidas | Percorrer a lista, abrir a partida |
| <kbd>Alt</kbd>+<kbd>1</kbd> … <kbd>Alt</kbd>+<kbd>7</kbd> | A lista de uma base | As abas Partidas, Torneios, Jogadores, Anotadores, Fontes, Equipes e Temas |
| <kbd>Ctrl</kbd>+<kbd>T</kbd> | Uma lista de partidas | Arquivar as partidas escolhidas, senão a que está sob o cursor, num tema seu |
| <kbd>Ctrl</kbd>+<kbd>T</kbd> | O Tabuleiro de estudo | Arquivar a partida mostrada, uma partida das suas bases, num tema seu |
| <kbd>↑</kbd> <kbd>↓</kbd>, <kbd>Enter</kbd>, <kbd>Esc</kbd> | A caixa de <kbd>Ctrl</kbd>+<kbd>T</kbd> | Escolher um tema; arquivar as partidas nele (num tema novo quando o nome digitado é novo); sair |
| <kbd>↑</kbd> <kbd>↓</kbd>, <kbd>Enter</kbd>, <kbd>Ctrl</kbd>+<kbd>F</kbd> | A aba Temas | Escolher um tema; abrir as partidas dele na lista; buscar com ele |
| <kbd>N</kbd>, <kbd>F2</kbd>, <kbd>Delete</kbd>, <kbd>Ctrl</kbd>+<kbd>Z</kbd> | A aba Temas, os seus temas | Um tema novo; renomear o escolhido; removê-lo (mostrado antes: <kbd>Enter</kbd> remove, <kbd>Esc</kbd> mantém); trazê-lo de volta |
| <kbd>↑</kbd> <kbd>↓</kbd>, <kbd>Enter</kbd>, <kbd>E</kbd>, <kbd>Alt</kbd>+<kbd>↑</kbd> <kbd>Alt</kbd>+<kbd>↓</kbd>, <kbd>Esc</kbd> | Os textos de uma base, no cartão dela | Escolher um texto; lê-lo; editá-lo; movê-lo na lista; não escolher nenhum |
| <kbd>Ctrl</kbd>+<kbd>Z</kbd> | O cartão de uma base | Restaurar o texto que acabou de ser excluído |
| <kbd>Ctrl</kbd>+<kbd>F</kbd>, <kbd>Enter</kbd>, <kbd>Shift</kbd>+<kbd>Enter</kbd>, <kbd>E</kbd>, <kbd>Esc</kbd> | Um texto em leitura | Procurar palavras nele; a próxima, a anterior; editá-lo; fechar a busca, depois o texto |
| <kbd>Ctrl</kbd>+<kbd>D</kbd>, <kbd>Ctrl</kbd>+<kbd>L</kbd> | Um texto sendo escrito | A posição do Tabuleiro como diagrama; um link para a partida escolhida na lista, senão para a do Tabuleiro |
| <kbd>Ctrl</kbd>+<kbd>S</kbd>, <kbd>Ctrl</kbd>+<kbd>Z</kbd>, <kbd>Esc</kbd> | Um texto sendo escrito | Salvá-lo; desfazer; sair (com alterações: pergunta antes, <kbd>Enter</kbd> salva e sai, <kbd>Esc</kbd> continua escrevendo) |
| <kbd>Ctrl</kbd>+<kbd>F</kbd> | A página Bases | O painel de busca |
| <kbd>Esc</kbd> | A página Bases | Fechar o painel de busca, depois a lista |
| <kbd>Enter</kbd>, <kbd>Esc</kbd>, <kbd>Tab</kbd> | A tela das partidas de um evento | Criar as partidas (<kbd>Ctrl</kbd>+<kbd>Z</kbd> as desfaz enquanto nenhuma tiver lances); sair da tela; completar o nome de um jogador |
| <kbd>Ctrl</kbd>+<kbd>Page Down</kbd>, <kbd>Ctrl</kbd>+<kbd>Page Up</kbd> | O dossiê de um jogador | A próxima aba, a anterior |
| <kbd>Alt</kbd>+<kbd>1</kbd> … <kbd>Alt</kbd>+<kbd>6</kbd> | O dossiê de um jogador | As abas dele: Visão geral, Aberturas, Rating e estruturas, Estilo do jogador, Qualidade dos lances, Lichess |
| <kbd>Esc</kbd> | Uma lista de partidas mostrada por um dossiê | Voltar ao dossiê |
| <kbd>↑</kbd> <kbd>↓</kbd>, <kbd>D</kbd>, <kbd>Enter</kbd> | Qualidade dos lances (uma tabela cruzada, um relatório, um dossiê) | Escolher a linha de um jogador; o dossiê dele; iniciar a análise oferecida |
| <kbd>↑</kbd> <kbd>↓</kbd>, <kbd>Enter</kbd>, <kbd>Ctrl</kbd>+<kbd>Z</kbd> | O dossiê de um jogador | Escolher entre homônimos, guardar a escolha; desfazê-la |
| <kbd>Esc</kbd> | O dossiê de um jogador | Voltar à página de onde ele foi aberto |
| <kbd>↑</kbd> <kbd>↓</kbd>, <kbd>Enter</kbd> | Os torneios de uma base | Escolher um torneio, abrir a tabela cruzada dele |
| <kbd>M</kbd> | Os torneios de uma base | Os locais de jogo, num mapa no lugar da lista; de novo: a lista |
| <kbd>Esc</kbd>, <kbd>Ctrl</kbd>+<kbd>Z</kbd> | A tabela cruzada de um torneio | Voltar aos torneios; desfazer a última alteração dela na base |
| <kbd>Alt</kbd>+<kbd>1</kbd>, <kbd>Alt</kbd>+<kbd>2</kbd> | A tabela cruzada de um torneio | As abas Tabela cruzada e Qualidade dos lances |
| <kbd>Alt</kbd>+<kbd>1</kbd> … <kbd>Alt</kbd>+<kbd>5</kbd> | A tabela cruzada de um torneio por equipes | As abas Equipes, Matches, Tabuleiros, Jogadores e Qualidade dos lances |
| <kbd>↑</kbd> <kbd>↓</kbd>, <kbd>Page Up</kbd> <kbd>Page Down</kbd>, <kbd>Enter</kbd> | Equipes e Matches de um torneio por equipes | Escolher uma equipe ou uma partida; abrir a partida |
| <kbd>Alt</kbd>+<kbd>1</kbd> … <kbd>Alt</kbd>+<kbd>3</kbd> | A tabela cruzada de um mata-mata | As abas Chave, Jogadores e Qualidade dos lances |
| <kbd>↑</kbd> <kbd>↓</kbd>, <kbd>←</kbd> <kbd>→</kbd>, <kbd>Enter</kbd> | A chave de um mata-mata | Um match da rodada; o match de onde vêm ou para onde vão os jogadores dele; a primeira partida dele na página Tabuleiro |
| <kbd>Enter</kbd> | Uma ficha FIDE | Pedir ao Lichess o rating do jogador mês a mês |
| <kbd>↑</kbd> <kbd>↓</kbd>, <kbd>Page Up</kbd> <kbd>Page Down</kbd>, <kbd>Home</kbd> <kbd>End</kbd> | A lista da FIDE explorada | Percorrer os jogadores |
| <kbd>Enter</kbd>, <kbd>D</kbd>, <kbd>Ctrl</kbd>+<kbd>F</kbd>, <kbd>Esc</kbd> | A lista da FIDE explorada | A ficha FIDE do jogador; o dossiê dele; procurar um nome; esvaziar o nome, depois voltar |
| <kbd>Enter</kbd>, <kbd>Esc</kbd> | O ECO e a abertura preenchidos, a prévia | Gravar nos cabeçalhos; sair sem gravar |
| <kbd>Ctrl</kbd>+<kbd>Page Down</kbd>, <kbd>Ctrl</kbd>+<kbd>Page Up</kbd> | Um relatório de abertura | A próxima seção, a anterior |
| <kbd>↑</kbd> <kbd>↓</kbd>, <kbd>Enter</kbd> | Os lances de um relatório de abertura | Escolher um lance, jogá-lo na página Tabuleiro |
| <kbd>Esc</kbd>, <kbd>Ctrl</kbd>+<kbd>Z</kbd> | Um relatório de abertura | Voltar à posição; retirar os lances adicionados ao repertório |
| <kbd>←</kbd> <kbd>→</kbd>, <kbd>Enter</kbd>, <kbd>Esc</kbd> | A tela *Novidades* | O tempo; iniciar a busca; voltar |
| <kbd>Espaço</kbd>, <kbd>↑</kbd> <kbd>↓</kbd> | Uma busca de novidades | Pausá-la ou retomá-la; escolher um candidato |
| <kbd>Enter</kbd>, <kbd>R</kbd>, <kbd>D</kbd>, <kbd>Ctrl</kbd>+<kbd>Z</kbd> | Uma busca de novidades | O candidato na página Tabuleiro, no repertório, buscado mais fundo; retirá-lo do repertório |
| <kbd>Enter</kbd>, <kbd>Esc</kbd> | A tela Exportar | Salvar o arquivo (um PDF: abri-lo para imprimir); voltar à página |
| <kbd>Ctrl</kbd>+<kbd>P</kbd> | A tela Exportar, um PDF | Abri-lo no leitor do sistema, para imprimir |
| <kbd>Ctrl</kbd>+<kbd>Page Down</kbd>, <kbd>Ctrl</kbd>+<kbd>Page Up</kbd> | A tela Exportar | O próximo formato, o anterior |
| <kbd>←</kbd> <kbd>→</kbd> <kbd>Home</kbd> <kbd>End</kbd>, <kbd>F</kbd> | Uma página HTML feita pelo RookStudio | Percorrer os lances; girar o tabuleiro |
| <kbd>←</kbd> <kbd>→</kbd> | A tela grande | A partida anterior ou a seguinte |
| <kbd>+</kbd> <kbd>-</kbd> | A tela grande | Texto maior ou menor |
| <kbd>Esc</kbd> | A tela grande | Sair dela |
| <kbd>Tab</kbd>, setas, <kbd>Enter</kbd>, <kbd>Espaço</kbd> | Novo torneio | Passar entre as linhas, listas e botões; abrir uma linha ou uma lista |
| <kbd>Ctrl</kbd>+<kbd>↑</kbd>, <kbd>Ctrl</kbd>+<kbd>↓</kbd> | Os participantes | Mandar os participantes selecionados para o topo, para o fim |
| <kbd>Alt</kbd>+<kbd>↑</kbd>, <kbd>Alt</kbd>+<kbd>↓</kbd> | Os participantes | Movê-los uma posição |
| <kbd>Delete</kbd> | Os participantes | Removê-los |
| <kbd>Menu</kbd>, <kbd>Shift</kbd>+<kbd>F10</kbd> | Os participantes | Abrir o menu do participante (as configurações próprias dele) |
| <kbd>Ctrl</kbd>+<kbd>F</kbd> | A biblioteca da configuração | Ir para o filtro dela |
| <kbd>Enter</kbd> | A biblioteca da configuração | Adicionar os engines selecionados, ou o primeiro mostrado |
| <kbd>Ctrl</kbd>+<kbd>A</kbd> | A biblioteca da configuração | Selecionar todos os engines mostrados |
| <kbd>Ctrl</kbd>+clique, <kbd>Shift</kbd>+clique | Listas | Selecionar vários |
| <kbd>Delete</kbd> | A página Engines | Remover o engine selecionado (após uma confirmação) |
| <kbd>↑</kbd> <kbd>↓</kbd>, <kbd>Enter</kbd>, <kbd>←</kbd> <kbd>→</kbd>, <kbd>Backspace</kbd> | O editor de um livro | Escolher um lance, entrar nele; ao longo da linha; voltar |
| <kbd>M</kbd>, <kbd>N</kbd>, <kbd>Delete</kbd>, um número e depois <kbd>Enter</kbd>, <kbd>+</kbd> | O editor de um livro | O lance escolhido como principal, nunca jogado, removido com o ramo dele; o peso dele; um lance a adicionar |
| <kbd>Ctrl</kbd>+<kbd>S</kbd>, <kbd>Ctrl</kbd>+<kbd>Z</kbd>, <kbd>Esc</kbd> | O editor de um livro | Gravar o livro; desfazer a última alteração; voltar aos detalhes dele |
| <kbd>Enter</kbd> | A ficha de um engine, com o bot do Lichess pronto | Deixar o bot online |
| <kbd>Enter</kbd> | A ficha de um engine, com *No lichess.org, para a análise* aberto | Oferecê-lo ao Lichess (na primeira vez: autorizar no Lichess); *Retomar* o serviço parado |
| <kbd>Enter</kbd>, <kbd>Esc</kbd> | Tornar uma conta um bot do Lichess, com o nome dela digitado | Torná-la um bot; cancelar |
| <kbd>Enter</kbd>, <kbd>↑</kbd> <kbd>↓</kbd> | O console de um engine | Enviar a linha; trazer de volta as linhas anteriores |
| <kbd>Ctrl</kbd>+<kbd>C</kbd> | O modo headless | Parar depois das partidas em andamento |

### Suas teclas, e as configurações de volta ao padrão
<!-- en: your-keys-and-settings-back-to-their-defaults 9478624c -->

Numa visão para estudo, **Preferências** > *Teclas* lista os comandos cuja tecla pode ser alterada, por onde eles
agem (*Em todo lugar*, *O Tabuleiro*, *A lista de partidas*, *Enquanto uma aula é gravada*), com uma busca por nome ou
por tecla. As teclas de *Enquanto uma aula é gravada* tomam o lugar das do Tabuleiro enquanto uma aula é gravada:
Alt+C começa ali um novo capítulo, e no resto do tempo comenta o lance no Tabuleiro. *Alterar* e depois uma tecla a dá
ao comando; Esc a deixa como estava. Uma tecla do sistema (copiar, colar, recortar, selecionar tudo,
desfazer, refazer, Esc, Enter, Tab, as setas) é recusada, assim como uma letra ou um algarismo sozinho para o
Tabuleiro, onde ele começa um lance digitado: mantenha Alt ou Ctrl junto, ou use uma tecla de função. Quando a tecla
já é de outro comando, no mesmo lugar ou em todo lugar, a página diz de qual antes de qualquer mudança: *Tomar a
tecla*, ou *Cancelar*. *Original* devolve a um comando a sua tecla original, *Sem tecla* a retira. A tabela acima é a
das teclas originais.

Qualquer comando do Ctrl+K também pode receber uma tecla: *Uma tecla para um comando do Ctrl+K…* o encontra por
algumas letras, ou Alt+Enter no Ctrl+K sobre o comando escolhido; o Ctrl+K passa então a mostrar a tecla dele. Uma
tecla dessas, numa página onde o comando dela não pode agir, avisa isso no pé da janela. *Copiar a lista* põe todas as
teclas na área de transferência, *Salvar a lista como página…* grava uma página para imprimir. As teclas ficam
guardadas em `keys.json` no perfil.

*Todas as configurações de volta ao padrão…* no alto de **Preferências**, *Aparência de volta ao padrão…* e *Todas as
teclas de volta às originais…* listam primeiro o que muda, de quê para quê; nada muda antes de *Restaurar*. Engines,
bases, visões e torneios nunca são tocados. *Devolver as minhas* (ou Ctrl+Z na página Preferências) restaura as suas
configurações uma vez.

## A página Início
<!-- en: the-home-page 2d6b4ff4 -->

A página **Início** de uma visão reúne em cartões as páginas da visão, com o que está rodando primeiro:

- **A arena** em que você está a partir do RookStudio, no alto: o nome dela, a sua posição e os seus pontos, o tempo
  restante, *Voltar à arena* e *Pausar* (Alt+P); um torneio suíço em que você se inscreveu, a rodada dele (veja [Arenas e
  torneios suíços](#arenas-e-torneios-suíços)).
- **Continuar de onde parou**, quando a visão tem o Tabuleiro: a partida do tabuleiro no lance em que está, num
  tabuleiro pequeno, de onde ela vem (a base e o número dela, o lugar dela num filtro, ou o arquivo), os comentários
  dela, e se ela tem alterações ainda não salvas. *Retomar* (Enter) volta a ela (enquanto um torneio seu espera, o Enter
  leva ao torneio); Ctrl+Tab lista as partidas recentes.
- O que iniciar, cada coisa com sua tecla: *Abrir um PGN…* (Ctrl+O), *Colar uma partida ou um FEN* (Ctrl+V), *Nova
  partida* (Ctrl+N), *Importar para uma base…*, *Jogar contra um engine* (a página Jogar), *Novo torneio*: os das
  páginas da visão.
- Os torneios em andamento, como na página Torneios, quando a visão tem Torneios.
- **Recentemente**: as partidas abertas no tabuleiro; um clique reabre uma, com as alterações dela.
- **Minhas bases**: cada uma com suas partidas e o estado da árvore de aberturas, a importação em andamento,
  *+ Importar…*, e os torneios lidos sem cópia (veja [Bases de dados](#bases-de-dados)).
- **Contra engines**: o seu rating contra engines, a partir de 5 partidas contadas, ao lado dos ratings do Lichess
  quando o cartão Lichess os mostra, senão sozinho; um clique abre o histórico dele (veja [Seu rating contra
  engines](#seu-rating-contra-engines)).
- **Lichess**: a conta, as partidas de um jogador com *Sincronizar*, as novas partidas contadas se você escolheu
  isso, as transmissões ao vivo (veja [A página Lichess](#a-página-lichess)).
- **Em andamento**: uma partida no Lichess jogada a partir do RookStudio (*Voltar à partida*) e os desafios recebidos
  (veja [No Lichess](#no-lichess)), os torneios seus que esperam, onde cada um está, com o Enter levando ao primeiro
  (veja [Um torneio seu](#um-torneio-seu)), o seu bot do Lichess online e a partida dele (veja [Um bot do
  Lichess](#um-bot-do-lichess)), os seus engines servindo o tabuleiro de análise do lichess.org (veja [Seu engine no
  lichess.org](#seu-engine-no-lichessorg)), a análise da partida, a da posição, uma importação, o assistente (o
  download dele, o modelo carregado, *Descarregar*), uma série de problemas, uma sessão de exercícios, um curso, um
  exercício de cálculo, uma partida adivinhada, um final ou um exercício de visão em andamento, a busca de exercícios
  numa base, e o que a revisão do dia tem pendente, numa só contagem, com um clique para revisar tudo (veja [A revisão
  do dia](#a-revisão-do-dia)); embaixo, uma vez, um nível de uma conquista obtido hoje (veja
  [Conquistas](#conquistas)).

O botão de busca no alto, ou Ctrl+K, encontra um comando, uma partida, uma base.

## A página Torneios
<!-- en: the-tournaments-page 24bc6c3a -->

A página **Torneios** é uma sala de controle: o que está rodando e o que precisa de você vem primeiro, depois o resto.

- **Primeiros passos**, até o primeiro torneio ser iniciado: as etapas do [Início rápido](#início-rápido) (adicionar
  engines, configurar um torneio, iniciá-lo), cada uma com seu botão e marcada quando concluída, e *Ler o início
  rápido*, que o abre no painel do guia. *Ocultar* guarda o cartão.
- **Pausar tudo**, ao lado de *Abrir uma pasta…* e *Novo torneio*, pausa os torneios em andamento (nenhum novo par de
  partidas começa, as partidas em andamento vão até o fim) e segura a fila: nenhum torneio da fila começa até
  **Retomar tudo**, que os retoma e deixa a fila seguir, imediatamente se um torneio terminou nesse meio-tempo.
- **Núcleos**: as threads de hardware da máquina, e as que as partidas em andamento ocupam, o resto livre. Uma
  partida ocupa as `Threads` do seu engine que tem mais, já que os dois engines pensam alternadamente; a barra mostra
  o nome de cada torneio e a sua contagem (também os engines da página Tabuleiro, a partida do bot do Lichess e os
  pedidos dos seus engines no lichess.org), o cursor os detalhes.
- **Requer atenção**, quando algo requer, cada item com a correção ali mesmo: um engine que não consegue iniciar (veja
  [Um engine que não consegue iniciar](#um-engine-que-não-consegue-iniciar): *Tentar novamente*, *Retirar…*,
  *Substituir…*, *Log do engine*); o torneio que um erro ou um engine parou, com o que o parou, *Abrir o engine*,
  *Abrir o log*, *Retomar*, *Abrir* e *Ocultar*; um disco cheio demais para uma noite de partidas (menos de 1 GB
  livre, ou menos de 2 % de um disco de menos de 500 GB), o da pasta dos torneios ou o de um torneio em andamento,
  verificado a cada minuto, com *Abrir a pasta* e *Alterar a pasta dos torneios…* (para onde vão os novos torneios,
  como em **Preferências**).
- **Em andamento**: um cartão para cada torneio em andamento: o nome, o formato, o controle de tempo e o estado, uma
  barra de progresso com as partidas jogadas das previstas e as partidas em andamento, quando ele termina, e quem
  lidera: o primeiro da classificação com seu rating contra o conjunto dos adversários e seus pontos (um mata-mata:
  os jogadores restantes; um match por equipes: o placar das equipes e o Elo correspondente), o engine à frente num
  match com seu Elo e o placar, ou o LLR de um SPRT com seus limites, depois o Elo e o placar. *Abrir* vai para o
  espaço de trabalho dele, *Pausar* o pausa. Um torneio que pode ser retomado aparece em vez disso em *Interrompido*,
  com *Retomar*. Veja [Vários torneios ao mesmo tempo](#vários-torneios-ao-mesmo-tempo) para os pesos e os núcleos de
  cada um.
- **Seu bot do Lichess**, enquanto está online: o engine dele, a partida em andamento com *No Tabuleiro*, *A ficha dele*
  e *Deixar offline*; ele recusa desafios com *mais tarde* enquanto os torneios precisam dos núcleos (veja [Um bot do
  Lichess](#um-bot-do-lichess)).
- **Seus engines no lichess.org**, enquanto servem: cada um com o estado dele, *A ficha do engine* e *Parar o
  serviço*; eles só usam as threads que os torneios deixam livres (veja [Seu engine no
  lichess.org](#seu-engine-no-lichessorg)).
- **Fila**: os torneios em espera, cada um com sua duração e quando começa, e quando tudo termina (veja
  [Fila e relançamento](#fila-e-relançamento)).
- **Últimos concluídos**: os cinco últimos torneios concluídos, com o resultado: o placar de um match, a decisão do
  SPRT, o vencedor de um mata-mata (da final), o placar de um match por equipes, ou o primeiro da classificação com
  seus pontos sobre o número de partidas. *Relançar com…* para um match, *Clonar* (veja [Fila e
  relançamento](#fila-e-relançamento)) e *Abrir*.
- **Saúde**: os crashes ou travamentos, as perdas por tempo e os lances ilegais das últimas 24 horas, a memória livre
  e instalada, e os processos de engines em execução; depois os engines que perderam essas partidas, os três com
  mais, com *Abrir o engine* e *Abrir a pasta* (a pasta `logs` do torneio guarda o log do engine de cada partida que
  terminou mal). Uma perda por tempo antes do lance 20 é contada à parte: ela vem mais vezes de um engine mal
  configurado (threads demais, um hash grande demais para alocar a tempo, uma rede carregada a cada partida, um
  início lento) do que da sua gestão do tempo.
- **Todos os torneios**: todos os torneios do perfil, os mais recentes primeiro, com *Abrir*, *Clonar*, *Pasta* e
  *Excluir…*; um clique no título recolhe o cartão. O resultado de um torneio concluído aparece ao passar o cursor sobre
  o estado dele. *Excluir…* diz o que vai embora (as partidas, os resultados e as configurações: a pasta do torneio) e a
  move para a lixeira do sistema, de onde pode ser restaurada; quando a lixeira não a aceita (uma unidade removível ou
  de rede no Windows), oferece excluí-la definitivamente. Um torneio em andamento, aqui ou em outro programa, não é
  excluído.

A paleta de comandos também tem estas ações: *Pausar tudo*, *Retomar tudo*, *Relançar … com…* para os últimos
matches concluídos, *Clonar …* para o torneio mostrado e os últimos concluídos, *Abrir a pasta dos torneios* e
*Alterar a pasta dos torneios…*.

## Engines
<!-- en: engines 4f15155a -->

A página **Engines** é a biblioteca de engines: a lista à esquerda, a ficha do engine escolhido à direita.

### Adicionar e verificar engines
<!-- en: adding-and-checking-engines ab788a8b -->

**Adicionar…** registra um executável UCI. O engine é iniciado uma vez para ler o nome, o autor e as opções. As
opções são editadas numa tabela: os valores alterados ficam destacados, e só os valores diferentes do padrão do
engine são enviados com `setoption` uma vez por processo do engine. `Threads` e `Hash` vêm primeiro.

- **Duplicar** cria uma segunda entrada para o mesmo binário, com outras opções (um `Hash` diferente, um nível de
  força, outro arquivo de rede…). As entradas recebem o nome do `id name` UCI quando são adicionadas e podem ser
  renomeadas.
- **Verificar** inicia o engine, mede a rapidez com que ele responde a `uci` e `isready`, e o faz jogar um lance;
  depois executa as etapas de conformidade UCI do fastchess (`id name` e `id author`, posições a partir de um FEN e
  com lances, `go` com cada relógio, linhas info com uma pontuação inteira…), até a primeira que falhar. O resultado
  (✓ ou o erro) fica ao lado do engine com a data, e *Relatório de conformidade UCI* lista as etapas, com o que o
  engine escreveu depois da que falhou. Um engine com quem se fala em xboard só passa pela primeira parte.
- Em UCI, a última etapa pede um lance legal depois de 150 lances completos. Um `!` sinaliza pontos a verificar
  nas versões, no Hash (256 MB), nos valores padrão ou nos limites. Localmente, também são indicadas DLLs
  extras para Windows e processos ainda ativos dois segundos após `quit`. Os avisos não reprovam o engine.
- **Console…** conversa com o engine, fora de qualquer torneio: ele é iniciado com o programa, os argumentos e a
  pasta de trabalho da biblioteca, e um engine UCI recebe `uci` e depois os valores das opções da biblioteca. As
  linhas digitadas são enviadas como estão (Enter; as setas para cima e para baixo trazem de volta as anteriores), e o
  log mostra cada linha com a hora, as enviadas marcadas com `>` e a saída de erro com `!`. Botões enviam os comandos
  habituais (`isready`, `position startpos`, `go depth 10`, `go infinite`, `stop`…; os do WinBoard para um engine
  WinBoard, com quem se fala no próprio protocolo dele, a menos que *Pelo adaptador* esteja marcado) e a posição da
  página Tabuleiro. *Copiar* e *Salvar…* guardam o log. O console aparece no lugar das configurações do engine
  (*Preferências* volta a elas, com o console continuando aberto); *Fechar* encerra o engine. Enquanto um torneio
  roda, o que o engine calcula tira núcleos das partidas dele: o console avisa. O engine do console não é um dos
  processos do torneio: o fim de um torneio não o encerra.
- **Teste rápido** joga um match curto contra o próprio engine ou outro: 10 partidas a partir de 5 posições
  (uma com captura en passant), pelo mesmo código de um torneio, mostrado no seu espaço de trabalho enquanto é
  jogado. O resultado fica ao lado do engine: o placar, as perdas por tempo, os crashes e os lances ilegais, e
  o tempo usado. As PVs de mate dele são verificadas (veja *Verificar as PVs de mate* em [PGN e
  outros](#pgn-e-outros)). Só o último teste rápido é guardado, em `tests/` no perfil (com os logs dos engines
  das partidas dele que terminaram mal).
- Escolha 10+0.1 (porcentagem do tempo usado) ou 40 lances em 20 segundos por período (total de segundos).
  Contra si mesmo, contam os erros e o tempo das duas cópias e aparece o placar da primeira. **Copiar
  relatório** copia os dois resultados com data e os detalhes da verificação. Confira se há caminhos privados
  antes de compartilhar.

### Uma biblioteca grande
<!-- en: a-large-library d118bc02 -->

- **Grupos**: rótulos livres separados por vírgulas (`pool A`, `list 40/15`…). A lista pode ser filtrada por grupo ou
  pesquisada, e um grupo pode ser adicionado a um torneio com um clique. *Notas*: qualquer coisa a lembrar sobre o
  engine. *Logo*: uma imagem mostrada ao lado do nome dele em *Ao vivo* e na tela grande quando os logotipos estão
  ligados, e na página web da transmissão (veja [Aparência](#aparência)).
- **Busca e filtros**: toda busca de engines (a biblioteca, e as listas de engines das outras páginas) encontra um
  nome, o nome que o engine informa, o autor, o caminho do programa ou as notas; o filtro de estado mostra os engines
  que funcionam, que falharam ou mudaram, que nunca foram verificados, que perderam o programa, que falam WinBoard, ou
  que estão inativos. Ctrl ou Shift clique seleciona vários engines: *Verificar* (um depois do outro, nunca enquanto
  um torneio é jogado), *Adicionar a um grupo…*, *Remover…*. *Mais…* verifica os nunca verificados (*Verificar os não
  verificados*) e remove os programas ausentes. Uma opção de texto que contém um arquivo ou uma pasta (`EvalFile`,
  `SyzygyPath`…) tem um botão *…*.
- **Inativo** (na ficha, ou pelo clique direito para todos os engines selecionados): o engine fica na biblioteca,
  acinzentado, mas fora dos seletores de engines (configuração, suítes, teste rápido, relançar, adicionar um engine a
  um torneio em andamento) e de *Verificar os não verificados*. Um torneio ou uma configuração que já o tem o mantém.
- **Usa uma GPU** (na ficha): um engine de rede neural que joga numa placa de vídeo, como o Lc0. Não jogam ao mesmo
  tempo mais engines desses do que as *GPUs* de **Preferências**, num torneio e entre torneios (veja [Vários torneios
  ao mesmo tempo](#vários-torneios-ao-mesmo-tempo)); vale a partir do próximo torneio de que ele participar.
- **Elo de referência**: o rating do engine numa lista em que você confia. Um torneio ou a lista de rating podem ser
  ancorados nele, e as partidas de um torneio o levam nas tags `WhiteElo` e `BlackElo` (copiado quando o engine entra
  no torneio). *Importar…* > *Uma lista de rating, para o Elo de referência…* o define para muitos engines de uma vez
  (veja [Importar engines e ratings](#importar-engines-e-ratings)).

### Engines populares
<!-- en: popular-engines 31f079db -->

*Engines populares…*, ao lado de *Adicionar…*, lista os engines mais fortes cujos autores publicam compilações para
Linux, Windows e macOS no GitHub (Gaia, Stockfish, Triumviratus, Reckless, PlentyChess, pawnocchio, Coda, Cinder,
Stormphrax, Viridithas), e o Fairy-Stockfish, que joga as variantes do Lichess (para Linux e Windows; veja [Variantes de
xadrez](#variantes-de-xadrez)), cada um na última versão, com o arquivo que este processador roda (a mais rápida das
compilações dele que o processador suporta: AVX2, BMI2, AVX-512, uma compilação feita para a geração Zen dele…), o
tamanho e a licença. *Adicionar* o baixa da versão publicada pelo autor, o verifica com o hash SHA-256 que o GitHub
publica (ou o do catálogo, quando o GitHub não dá nenhum), o extrai do arquivo compactado, o inicia uma vez (`uci`) e o
adiciona à biblioteca, cada versão numa pasta própria na pasta `engines` do perfil; um arquivo que não inicia é
substituído pela compilação seguinte. *Cancelar* interrompe um download, e a próxima tentativa continua de onde ele
parou. A lista vem de um catálogo mantido no repositório do RookStudio, relido uma vez por dia; senão, vale a cópia do
próprio programa. O que sai da máquina: o catálogo, um pedido a api.github.com por engine (guardado por um dia) e o
arquivo escolhido; só enquanto a página está aberta ou um engine é adicionado.

Abaixo dos engines, o cartão do Maia-3, o adversário de estilo humano (veja [Um adversário de estilo
humano](#um-adversário-de-estilo-humano)): os dois modelos dele, o 5M (21 MB, o oferecido por padrão) e o 23M (92 MB, um
pouco mais próximo dos jogadores, mais lento), cada um com o que oferece e *Baixar*, ou *Baixado · em uso* para o maior
que está no seu perfil, *Baixado* para um menor; os autores dele (CSSLab, Universidade de Toronto) e a licença dele
(AGPL-3.0). Quando uma versão anterior baixou as redes do Maia 1, um cartão abaixo diz que elas não são mais usadas;
*Removê-las…* mostra os arquivos e o tamanho delas, e *Movê-las para a lixeira* as leva para lá.

Um engine adicionado assim acompanha as novas versões dele: elas são procuradas uma vez por dia quando a página
Engines abre (ou só quando *Engines populares…* abre, em *Preferências*), e mostradas acima da lista com *Atualizar*.
A nova versão vai para uma pasta própria e o engine passa a usá-la assim que ela responde a `uci`; *Manter …
também* mantém a versão anterior como um engine à parte, para um match entre elas. Um torneio que não terminou
mantém os arquivos com que começou; a versão anterior é excluída quando os torneios que a jogam terminam (veja [As
versões de um engine](#as-versões-de-um-engine)).

Onde um engine é necessário pela primeira vez (a análise da página Tabuleiro, as perguntas e a revisão) e a biblioteca
não tem nenhum, um cartão oferece o Gaia, baixado com um clique (ou Enter) e transformado no engine da análise e do
assistente; os outros engines populares e um engine do disco também estão a um clique dali.

### As versões de um engine
<!-- en: an-engines-versions 8c733556 -->

Cada versão de um engine obtida de *Engines populares…* fica numa pasta própria dentro da pasta `engines` do perfil.
Quando uma atualização substituiu uma versão na biblioteca, a pasta dela é excluída assim que nenhum torneio não
terminado (em andamento, em pausa ou interrompido) a joga: na hora, quando nenhum a joga, senão no fim do último, já
que o RookStudio verifica de novo no fim de cada torneio. Um aviso no canto da janela diz isso: *Gaia 4.4.3 excluído:
“Night Gaia” terminou · 118 MB liberados*, com *A ficha do engine*.

Quando o engine tem no disco mais do que a versão da biblioteca, a ficha dele as lista em *As versões dele no disco*,
cada uma com o seu estado:

- a da biblioteca: a que a análise, os novos torneios, o bot e o serviço para o Lichess usam;
- uma que um torneio não terminado joga, com esse torneio e o ponto em que ele está (*jogando, partida 212 de 400*),
  excluída no fim dele quando uma atualização a substituiu; *Manter … também* a mantém para sempre, como um engine à
  parte;
- uma mantida de propósito (*Manter … também*, aqui ou na atualização), nunca excluída; *Deixar de mantê-la* (um
  segundo clique) tira o engine dela da biblioteca, e a pasta dela vai embora quando nenhum torneio não terminado a
  jogar mais;
- uma que sobrou de antes, nunca substituída por uma atualização desde então: mantida até *Excluí-la* (um segundo
  clique);
- uma excluída que um torneio não terminado pede de novo (retomado de uma pasta em que o RookStudio não olhou):
  *Baixá-la de novo* a obtém da versão publicada no GitHub, verificada com o hash que tinha, no mesmo lugar.

### Iniciar engines
<!-- en: starting-engines 09d107ba -->

- **A leitura das opções** nunca bloqueia um início. *Retomar* começa imediatamente: um torneio joga com os engines
  copiados na pasta dele. *Iniciar*, a fila e o teste rápido só esperam a leitura de um engine que vão jogar, lido
  primeiro; qualquer outra leitura ou verificação é interrompida e refeita mais tarde. Um início que espera diz isso
  no botão (*Aguardando …*, com *Cancelar*), e outro início é recusado enquanto isso. Um início também espera uma
  suíte de testes em execução, e uma suíte de testes não começa enquanto o teste rápido roda ou um início espera.
  Leituras, verificações e suítes de testes rodam ao lado dos torneios, que jogam em processos próprios. Um engine que
  aguarda a leitura pode ser lido em seguida pelo menu dele.
- *Reiniciar o engine a cada partida* inicia um novo processo para cada partida em vez de reutilizá-lo. Do contrário,
  um torneio mantém um processo em espera por engine que ainda tem partidas a jogar, até 32 (mais dois por partida em
  andamento), e fecha um engine depois da última partida dele: num mata-mata assim que ele perde o match, num suíço
  quando não lhe resta nenhuma partida na última rodada.
- *Tempo limite de início (s)* (60 por padrão) é o tempo dado a um engine para responder `uciok` quando ele inicia e
  `isready` no início de cada partida; um engine lento para iniciar (uma rede grande a carregar) precisa de mais. Um
  engine que não consegue iniciar é tentado de novo três vezes, com 10 s de intervalo, com o mesmo tempo limite; uma
  pausa suspende as tentativas, sem gastá-las. Depois as partidas dele são postas de lado e as outras continuam (veja
  [Um engine que não consegue iniciar](#um-engine-que-não-consegue-iniciar)). Um torneio criado depois copia o tempo
  limite para os participantes dele.

### Programas recompilados
<!-- en: rebuilt-programs 549daa6e -->

- **Programas movidos ou recompilados**: a biblioteca se lembra de cada programa (tamanho, data, CRC32). Um programa
  que não está mais lá é marcado com **!**, com *Localizar…*, e um torneio não começa com ele. Um programa que mudou
  (uma nova compilação, ou outro arquivo no mesmo caminho) tem as opções lidas de novo automaticamente.
- **O que uma nova compilação mudou**: quando a nova leitura difere da anterior, o engine é marcado com **Δ** e a
  ficha dele lista as diferenças até *Fechar*: o novo `id name` (com *Renomeá-lo* quando o engine tinha o nome do
  antigo) e o autor, cada opção cujo padrão, limites ou escolhas mudaram (antes e agora), as opções novas e as que
  sumiram, e o seu valor de cada uma (o valor de uma opção que sumiu é descartado; um que a nova compilação não aceita
  mais fica em laranja). Para uma opção cujo padrão mudou, ou cujo valor não cabe mais, escolha *Manter o meu valor*
  (ou *Manter o padrão antigo* onde você não tinha nenhum: joga como antes) ou *Usar o novo padrão*; *Manter os meus
  valores* e *Usar os novos padrões* escolhem para todas. O aviso some quando todas as escolhas forem feitas, a menos
  que tenha mais a dizer. Várias compilações antes de ele ser fechado formam um único aviso, comparado com a leitura
  anterior à primeira. *Com falha ou alterado* no filtro de estado também mostra esses engines, e a paleta de comandos
  tem *O que mudou*, *Manter os meus valores*, *Usar os novos padrões* e *Fechar o aviso de mudanças* para cada um.
- **Os programas dos torneios**: cada torneio registra os programas com que foi iniciado. O resumo da configuração
  avisa de um engine cujo programa mudou desde o último torneio dele (o mais recente da pasta dos torneios que jogou
  esse programa), com *O que mudou* quando a ficha dele tem um aviso. Ao retomar um torneio com um programa
  recompilado ou ausente desde então, o cabeçalho dele avisa, com *Continuar* (o aviso fecha) e *Pausar*; o torneio
  não para sozinho.

### Importar engines e ratings
<!-- en: importing-engines-and-ratings 63154f3f -->

**Importar…** > *Uma lista de engines…* lê a lista de engines de outro programa: ChessGUI (`ChsGUI_Eng.TXT`, com as
opções do `ChsGUI_Cfg.ini` ao lado), cutechess e Banksia (`engines.json`), Arena (`ArenaENG.cfg`, na pasta do Arena:
o programa, os argumentos, o protocolo de cada engine e, para os engines UCI, os valores de opções definidos no
Arena) e outras listas no estilo INI. Uma lista que não fornece nenhum engine avisa, com os formatos lidos e *Todos os
engines de uma pasta…* para tentar em vez disso.

*Todos os engines de uma pasta…* traz todos os programas encontrados numa pasta, e se lembra da pasta: *Atualizar: os
engines novos da pasta* passa então a oferecer só os engines adicionados a ela desde então. Os engines encontrados
são listados primeiro, para desmarcar os que ficam de fora; os engines que já estão na biblioteca (mesmo programa e
argumentos) são pulados; as opções dos outros são lidas; os engines WinBoard também são importados.

*Importar…* > *Uma lista de rating, para o Elo de referência…* lê uma lista de rating, colada ou aberta: a versão em
texto de uma lista de rating ou a página web dela (salva ou copiada), a saída do Ordo (texto ou CSV), ou um CSV de
linhas `name,elo`. Um nome da lista é o engine da biblioteca com o mesmo nome, ou o único cujo nome é o mesmo sem
contar maiúsculas e espaços (como para os jogadores dos arquivos PGN importados, veja [Ratings](#ratings)). A prévia
mostra o Elo de referência de cada engine, o antigo e o novo, marcado para ser definido, e os nomes da lista que não
são nenhum engine da biblioteca. Os nomes de uma lista muitas vezes trazem a compilação (`64-bit 4CPU`): renomeie os
engines para que correspondam a eles, se precisar.

### Engines WinBoard
<!-- en: winboard-engines ff0920db -->

**Os engines WinBoard** (protocolo xboard, CECP) jogam como os outros. O *Protocolo* de um engine é detectado quando
ele é adicionado (*Automático*), ou escolhido: UCI ou WinBoard. O fastchess só fala UCI: um engine WinBoard é
iniciado por uma tradução embutida no RookStudio (`rookstudio --wb2uci ENGINE [ARGS]`, que o fastchess inicia
no lugar do engine), e as opções dele, `memory`, `cores` e o caminho Syzygy viram opções UCI. Ela conduz o engine
como o WinBoard faz: features do protocolo 2, ou protocolo 1 para os engines que não enviam nenhuma; posições com
`setboard`, ou modo de edição; lances em coordenadas ou SAN; `level`, `time`/`otim`, `st`, `sd`, `nps`; saída de
pensamento, abandono. Os engines marcados com ↔ na lista são engines WinBoard.

- Um engine de protocolo 1 sem `setboard` nem modo de edição (o TSCP, por exemplo) só pode começar da posição
  inicial: dê a ele aberturas como lances (um livro PGN), não como posições (EPD).
- Chess960 para um engine com a variante `fischerandom`: `variant fischerandom`, posições em X-FEN, roque como
  `O-O`/`O-O-O`, como o WinBoard os envia.
- *Scores from White's side*, entre as opções do engine: para os engines antigos que dão as pontuações do ponto de
  vista das Brancas em vez do lado que tem a vez, como o protocolo pede; as pontuações deles com as Pretas são
  invertidas.
- Um engine que pede para ser iniciado de novo a cada partida (`feature reuse=0`) recebe *Reiniciar o engine a cada
  partida* marcado quando é adicionado.
- `FCG_WB2UCI_LOG=FILE` no ambiente grava cada linha trocada com os engines WinBoard em `FILE`.

### Um bot do Lichess
<!-- en: a-lichess-bot 5ae494c4 -->

A ficha de um engine tem uma linha **No Lichess, como bot**: *Torná-lo um bot do Lichess…* configura o engine para
jogar no Lichess com uma conta de bot, pela Bot API do Lichess (onde os engines são permitidos), aceitando os desafios
que você escolher enquanto o RookStudio estiver aberto. A linha vira uma parte da ficha, que guia pelos passos abaixo.

- **A conta do bot** é uma segunda conta do Lichess, separada da sua: nova, com um nome próprio, e sem nenhuma partida
  jogada. O RookStudio não cria contas: *Criar a conta em lichess.org* abre a página do Lichess. *Vincular a conta do
  bot…* abre a página do Lichess pedindo uma permissão, *jogar como bot* (`bot:play`): entre lá com a conta do bot, não
  com a sua (uma janela anônima do navegador evita desconectar você). Ou cole um token da conta do bot criado em
  lichess.org (*Criar um token em lichess.org* abre a página com essa permissão marcada) e use *Verificar*. A sua
  própria conta continua vinculada à parte, para o resto do RookStudio; o bot tem o próprio token, guardado no
  `lichess-bot.json` do perfil, legível só por você.
- **As verificações**, antes de qualquer pedido que altere a conta: o nome dela e quando foi criada, as partidas que
  jogou (nenhuma), se ela já é um bot (então ela serve como está), e que não é a sua própria conta vinculada. A sua
  própria conta nunca é mantida (o token que o RookStudio obteve para ela é revogado na hora); uma conta fechada, ou um
  token sem a permissão, também não. Uma conta que já jogou é recusada, como o Lichess faria: crie uma nova, não jogue
  nada com ela, depois vincule-a (*Vincular outra conta…*, *Desvincular esta*).
- **Torná-la um bot…** não tem volta: a conta nunca mais joga como pessoa, o Lichess a marca como BOT, e ela só joga
  desafios (nada de salão, nada de torneios, exceto as arenas abertas a bots). O passo o diz e pede o nome da conta:
  *Torná-la um bot* acende quando o nome digitado for o dela (Esc cancela). O que sai da máquina: esse pedido, com o
  token do bot. Uma recusa é informada com as palavras do Lichess; sem resposta, nada mudou: tente de novo.
- **Os desafios que ele aceita**, na ficha: os ritmos (bullet, blitz, rápida, clássica, correspondência; nunca
  UltraBullet, que o Lichess não deixa os bots jogarem), partidas ranqueadas ou só casuais, pessoas e bots, uma faixa
  de rating para quem desafia (0: sem limite), Chess960 quando o engine o conhece (`UCI_Chess960`), uma partida por
  vez. No início: só casuais, blitz e rápidas, como o Lichess pede que os bots joguem partidas casuais enquanto são
  testados; amplie depois. Um desafio ranqueado da sua própria conta é recusado (o Lichess proíbe partidas ranqueadas
  entre as contas de uma mesma pessoa); um casual é jogado. Os outros desafios são recusados com educação, com o motivo
  que o Lichess mostra a quem desafia: *rápido demais*, *lento demais*, *não este relógio*, *só casual*, *só xadrez
  padrão*, *não esta variante*, *sem bots*, *só bots*, ou *mais tarde* enquanto ele joga, fica offline ou um torneio
  precisa dos núcleos.
- **O jogo dele**: o engine com as opções dele da biblioteca (os `Threads` e o `Hash` dele contados no orçamento de
  núcleos da máquina enquanto joga), um livro Polyglot da sua biblioteca jogado enquanto tiver um lance, as tablebases
  dos torneios (`SyzygyPath`, para um engine que tem a opção e nenhum caminho próprio), e sem pensar no tempo do
  adversário. O relógio dele vem do Lichess a cada lance, menos uma margem para a rede (um décimo do tempo restante
  dele, de 0,2 a 1 segundo); antes de os dois lados jogarem, ele joga dentro do tempo que o Lichess dá para o primeiro lance; por
  correspondência, ele pensa 15 segundos por lance. Ele aceita um empate oferecido quando o engine está claramente
  pior, ou não está melhor no fim da partida, recusa um pedido para voltar o lance, e reivindica a vitória quando o
  adversário saiu por tempo suficiente. As palavras dele, ditas no chat dos jogadores no início e no fim, são você quem
  escolhe (vazias: nada é dito). Um engine que não consegue iniciar ou que para abandona a partida (aborta-a antes de os
  dois lados jogarem), e a ficha diz por quê.
- **Deixar online** (Enter) abre o fluxo de eventos próprio do bot (o Lichess mantém um por token): os desafios chegam,
  respondidos na hora pelas regras dele. Online, a ficha mostra o dia do bot (partidas ganhas, empatadas e perdidas,
  desafios recusados), a partida dele num tabuleiro pequeno com a avaliação do engine, *No Tabuleiro*, as últimas
  partidas dele e os desafios recusados, *A página dele em lichess.org* e **Deixar offline**: nenhum desafio novo, a
  partida em andamento segue até o fim, e então o fluxo fecha. Uma partida por correspondência espera no Lichess
  enquanto o bot está offline; ela volta quando o bot fica online de novo. O bot só joga enquanto o RookStudio está
  aberto: fechar o RookStudio durante uma das partidas ao vivo dele pergunta antes (*Ficar* · Esc, *Deixá-lo offline*,
  *Fechar mesmo assim*), já que a partida seria perdida por tempo.
- **A partida dele no Tabuleiro**: acompanhada lance a lance, com o lado do bot embaixo, os ratings e os relógios dos
  jogadores nas faixas deles, e sobre a coluna o cartão dela: o que é a partida, de quem é a vez, a busca do engine (a
  avaliação, a profundidade e a linha esperada: as dele, já que ele joga a partida), *Abrir em lichess.org*, *Abandonar
  por ele…* (um segundo clique) e *Deixar offline*. Os lances no tabuleiro são só do bot. No fim, a partida entra na
  base *Lichess · nome dele*, criada quando falta.
- **Onde ele aparece**: online, o bot aparece onde aparece o que está rodando: na página Início em *Em andamento*, e na
  página Torneios, com a partida dele, *No Tabuleiro*, *A ficha dele* e *Deixar offline*.
- **O torneio primeiro**: um desafio é recusado com *mais tarde* enquanto um torneio jogando neste computador precisa
  dos núcleos que o engine do bot ocuparia. Uma partida do bot já em andamento quando um torneio começa segue até o
  fim, com os threads do engine dele contados no orçamento de núcleos como os dos engines da página Tabuleiro; nenhum
  desafio novo é aceito nesse meio-tempo.
- **Jogo limpo**: as partidas do bot não são suas, e não bloqueiam as suas ajudas. Durante a sua própria partida ao
  vivo no Lichess, a busca do bot não é mostrada na ficha dele nem no Tabuleiro (a ficha diz por quê); as partidas
  dele continuam.
- **Desvincular o bot…** (um segundo clique) revoga o token dele no Lichess e o apaga aqui; a conta continua sendo um
  bot.
- O que sai da máquina: os lances do engine, as palavras dele no chat, as respostas dele aos desafios, com o token do
  bot; nada da sua conta. O perfil dele (nome, descrição) é definido em lichess.org. As escolhas dele e as últimas
  partidas ficam guardadas no `bot/bot.json` do perfil.

A paleta de comandos tem *Deixar o bot do Lichess online*, *Deixar o bot do Lichess offline*, *A partida do bot do
Lichess no Tabuleiro* e *A ficha do bot do Lichess*, e na página Engines *Tornar … um bot do Lichess…*.

### Seu engine no lichess.org
<!-- en: your-engine-on-lichessorg 6bee0124 -->

A ficha de um engine tem uma linha **No lichess.org, para a análise**: *Oferecer ao Lichess…* oferece o engine ao
tabuleiro de análise do lichess.org, pela API de engines externos do Lichess. Ele calcula aqui, na sua máquina, e as
linhas dele aparecem lá, só para a sua conta, no menu de engines do tabuleiro de análise, enquanto o RookStudio está
aberto. A API do Lichess para isso ainda está em alfa.

- **Como ele é oferecido**: o nome dele no Lichess (3 a 200 caracteres; *Gaia 4.4.4 (RookStudio)* por padrão), a
  máquina (este computador, ou uma máquina remota de Preferências > Máquinas onde o engine tem o seu caminho, por SSH,
  com as próprias threads), as threads no máximo (o Lichess pede de 1 a esse número para cada pedido) e a memória no
  máximo. O Lichess roda um engine assim no modo Chess960 (`UCI_Chess960`) em todas as partidas: um engine sem esse
  modo não pode ser oferecido, e a linha dele diz isso no lugar de *Oferecer ao Lichess…*.
- **Na primeira vez**, o Lichess pede mais duas permissões, `engine:read` e `engine:write` (para registrar um engine
  para a sua conta, lê-lo, retirá-lo): *Autorizar no Lichess…* (Enter) abre a página do Lichess; a sua conta continua
  vinculada, e o token que ela substitui é revogado. Sem uma conta vinculada, a ficha diz isso, com *Vincular a
  conta…*.
- **Depois, sem pedir mais nada**, o RookStudio registra o engine na sua conta (um pedido, com o seu token) e um
  segredo sorteado aqui, que o Lichess nunca mais mostra; o RookStudio o guarda no `lichess-engines.json` do perfil,
  legível só por você, e nunca o mostra nem o escreve no log. Ele então espera trabalho em engine.lichess.ovh só com
  esse segredo, sem o seu token: uma espera longa, renovada enquanto o serviço roda. Quando o seu tabuleiro de análise
  pede, chega um pedido com a posição (uma posição inicial e lances), as threads, a memória, de 1 a 5 linhas e um
  tempo, uma profundidade ou nós: o engine é configurado (o modo Chess960, `UCI_AnalyseMode` quando ele o tem, as
  opções dele da biblioteca), e as linhas dele (depth, multipv, score, nodes, time, pv) vão para o Lichess à medida que
  ele as encontra, depois o melhor lance dele. Quando você segue em frente, o Lichess encerra o pedido, e o engine
  para.
- **Em serviço**, a ficha mostra o pedido sendo respondido (as linhas, as threads, a memória, a profundidade e a
  velocidade dele), os pedidos e os minutos de análise de hoje, a posição pedida com o melhor lance do engine, *Abrir o
  tabuleiro de análise do Lichess* e **Parar o serviço**. A página Lichess lista os engines oferecidos (*Seus engines
  no lichess.org*); a página Início (em *Em andamento*) e a página Torneios mostram os que estão em serviço, e a barra
  dos núcleos as threads deles.
- **O torneio primeiro**: o serviço só usa as threads que os torneios em andamento na máquina dele deixam livres (os
  núcleos das Preferências), e a partida do bot do Lichess também vem primeiro (veja [Um bot do
  Lichess](#um-bot-do-lichess)); sem nenhuma sobrando, ele entra em pausa e diz isso, com os pedidos do Lichess
  esperando. Um pedido em andamento quando um torneio precisa das threads dele é interrompido ali.
- **Jogo limpo**: durante a sua própria partida ao vivo no Lichess, o serviço fica em pausa até o fim da partida (os
  pedidos ficam sem resposta), depois retoma sozinho. As posições das suas partidas por correspondência nunca são
  analisadas: um pedido sobre uma delas, sobre uma linha que passa por ela ou um lance antes dela (comparada pelas peças
  e pela vez de jogar, como faz o bloqueio de [Jogo limpo](#jogo-limpo)) recebe uma resposta vazia. O próprio Lichess
  só oferece um engine externo nas páginas de análise dele, nunca durante uma partida.
- **Parar o serviço**: o RookStudio não espera mais trabalho; o engine continua registrado no Lichess, sem responder;
  *Retomar* (Enter) volta a servi-lo. *Alterar…* o registra de novo com outro nome, outra máquina ou outros limites.
  **Retirar do Lichess** exclui o registro (um pedido), e o segredo dele deixa de ser usado; *Oferecer ao Lichess…* o
  refaz. Com o RookStudio fechado, o engine fica na lista do Lichess sem responder; na próxima inicialização, o serviço
  retoma se estava em serviço quando você fechou.
- **Quando algo dá errado**: o Lichess recusar o segredo (401: o registro foi retirado no lichess.org, ou o segredo
  mudou) para o serviço, com *Registrar de novo (um novo segredo)*; uma resposta do Lichess que o RookStudio não sabe
  ler (a API está em alfa) o para em vez de responder errado, e diz isso, com *Ver se uma versão do RookStudio a
  acompanha*; offline, o serviço espera a rede e retoma sozinho (depois de pedidos demais, o minuto do Lichess).
- O que sai da máquina: no registro, o nome, os limites e o segredo, com o seu token; depois, as linhas do engine para
  as posições que o Lichess envia. Essas posições vêm do seu próprio navegador, através do Lichess, que vê as linhas.
  Nada mais da sua máquina.

A paleta de comandos tem *Oferecer … ao lichess.org…* na página Engines, *Parar o serviço de … no lichess.org* e
*Retomar o serviço de … no lichess.org*.

## Livros
<!-- en: books 7b74b24e -->

**Adicionar…** registra um livro de aberturas (EPD, PGN ou Polyglot `.bin`) com um nome e uma descrição; para um
livro PGN, o número de meios-lances mantidos e *Variantes como linhas próprias* (veja [Aberturas](#aberturas)), para
um livro Polyglot, a profundidade até a qual as linhas dele são seguidas. A seção *Aberturas* da configuração passa então a oferecer os livros da biblioteca pelo nome, com o número
de aberturas (qualquer outro arquivo ainda pode ser escolhido). *Remover* tira um livro da biblioteca e não mexe no
arquivo. Um livro Polyglot da biblioteca pode ser editado à mão, e pode aprender com as próprias partidas (veja
[Editar um livro, e um livro que aprende](#editar-um-livro-e-um-livro-que-aprende)).

### Verificar um livro
<!-- en: checking-a-book 8d3b230e -->

O livro escolhido é lido em segundo plano, com os próprios leitores do fastchess (assim as aberturas dele são
exatamente as que um torneio joga), e verificado:

- **posições ilegais**: sem exatamente um rei de cada cor, peões na primeira ou na última fileira, o lado que não tem
  a vez em xeque;
- **duplicadas**: a mesma posição de uma abertura anterior, inclusive por transposição;
- **cores invertidas**: uma abertura anterior com as cores trocadas (um livro feito para ser jogado duas vezes, com
  as cores invertidas, não precisa das duas);
- **partidas já terminadas**: nenhum lance legal, ou material insuficiente para dar mate.

O fastchess deixa fora de um torneio as aberturas cuja posição não pode ser jogada (uma linha FEN ou EPD sem rei ou
malformada de outro jeito, um rei que poderia ser capturado, uma partida PGN cuja tag FEN é inválida), com um aviso
por livro; elas são contadas aqui como posições ilegais. Uma partida PGN cujos lances deixam de ser interpretados (um
lance malformado ou ambíguo) mantém os lances anteriores. As linhas de um livro PGN que começam com `%` (linhas de
escape, que o padrão PGN torna comentários; os livros AVT têm algumas) são ignoradas, também pelos torneios, e a
página Livros as conta (*linhas começando com %, ignoradas*). Um livro PGN lido sem as suas variantes conta as que um
torneio não jogaria (*variantes não jogadas*, e em quantas partidas); com *Variantes como linhas próprias*, elas fazem
parte das aberturas dele, e são verificadas como as outras.

As aberturas dele são listadas abaixo, todas ou só as que têm um problema, pesquisáveis por parte de um FEN ou por
lances (um livro PGN mostra os lances em SAN); um clique mostra a posição num tabuleiro. *Usar no próximo torneio* o
coloca na configuração (com as variantes dele como linhas próprias, se marcado, e Chess960 para um livro
Chess960). *Salvar uma cópia limpa…* grava um livro EPD sem as
posições ilegais, as duplicadas e as partidas terminadas (e, se marcado, as posições com cores invertidas), e o
adiciona à biblioteca. *Rodar como suíte de testes…* abre um livro EPD em **Suítes**.

### Criar livros
<!-- en: creating-books b9c072ab -->

**Criar…** gera livros para a biblioteca (também na paleta de comandos):

- *Gerar um livro Chess324*: o Chess324 de Larry Kaufman. Os reis e as torres ficam nas casas habituais, então o
  roque é o habitual; a dama, os bispos e os cavalos de cada lado são embaralhados nas outras casas da fileira inicial
  dele (as colunas b, c, d, f e g), os bispos em casas de cores opostas. Isso dá 18 arranjos por lado, os das Brancas
  e os das Pretas escolhidos de forma independente: *As 324 posições*, ou *Só as 18 simétricas*, em que as peças das
  Pretas ficam nas mesmas colunas que as das Brancas. São posições comuns, gravadas num arquivo EPD (oferecido ao lado
  dos livros da biblioteca, ou em `books/` no perfil) e jogadas por qualquer engine, sem Chess960.
- *Construir um livro Polyglot…*: um livro Polyglot (`.bin`) a partir das partidas de um arquivo PGN, como faz o
  `make-book` do Polyglot, com a conversão que transforma os livros PGN dos participantes em livros Polyglot. O
  formulário dele, no lugar dos detalhes do livro, recebe o arquivo PGN (o livro PGN escolhido na lista, se houver), a
  **profundidade** (os meios-lances de cada partida que entram no livro), o **mínimo de partidas** de que um lance
  precisa na sua posição para ser mantido (o `-min-game` do Polyglot; os outros ficam de fora por serem jogados
  raramente demais), os **pesos**, *por pontos* (os pontos do lado que jogou o lance: vitória 2, empate 1, derrota 0,
  como o Polyglot conta; as partidas sem resultado ficam de fora, assim como um lance cujas partidas foram todas
  perdidas) ou *por número* (o número de partidas que o jogam), e, se marcado, um **Elo**: só contam os lances de um
  jogador com rating de pelo menos esse valor, pela tag `WhiteElo` ou `BlackElo` da partida (um jogador sem ela fica
  de fora). *Construir…* pergunta onde gravar o livro (ao lado do arquivo PGN por padrão), depois lê as partidas em
  segundo plano, com o progresso e *Cancelar*, ao lado do formulário e no fim da lista; o livro, ordenado por chave
  como o formato exige, é então adicionado à biblioteca, com as opções na descrição. O console diz quantas partidas
  entraram nele, quantas as opções deixaram de fora e quantas não puderam ser lidas.

### Livros a partir das aberturas nomeadas
<!-- en: books-from-the-named-openings df5656f9 -->

*Das aberturas nomeadas do Lichess…*, em **Criar…**, gera um livro de posições iniciais a partir da tabela de
aberturas nomeadas do Lichess, que já está no programa (chess-openings, CC0): nada é baixado. O formulário dele, no
lugar dos detalhes do livro, recebe as **famílias** (A aberturas de flanco, B jogos semiabertos, C jogos abertos, D
jogos fechados, E defesas índias), os **comprimentos** das linhas mantidas, em meios-lances (de 8 a 16 no início),
*Uma posição por variante nomeada* (várias linhas têm o mesmo nome) e o **número** de posições, distribuídas por igual
pelos códigos ECO quando há mais posições que se qualificam. Ele diz quantas posições e aberturas o livro teria;
*Criar o livro…* pergunta onde gravar o arquivo EPD, cada posição com o número do lance (`hmvc`, `fmvn`) e a abertura
como `c0`, e o adiciona à biblioteca.

### Livros a partir das posições avaliadas
<!-- en: books-from-the-evaluated-positions 82dd002c -->

*Das posições avaliadas do Lichess…*, em **Criar…**, gera um livro com as posições que os jogadores do Lichess
analisaram: as das linhas das aberturas nomeadas e a um lance delas, cada uma com a avaliação e a profundidade. Elas
vêm da base de avaliações do Lichess (CC0, 22,5 GB e 418 milhões de posições): o tamanho dela é pedido a
database.lichess.org e informado antes de qualquer download; *Baixar e ler* a lê enquanto ela chega, e guarda só as
posições encontradas (alguns megabytes, no perfil), não o arquivo. *Ler um arquivo já baixado…* lê em vez disso um
`lichess_db_eval.jsonl.zst` do disco. Nada sai da máquina além do pedido do arquivo. A leitura mostra quanto foi lido e
mantido; *Cancelar*, uma queda da rede ou o programa fechado mantêm o que foi lido, e *Continuar* segue dali (um arquivo
alterado no servidor desde então é lido de novo desde o início).

Depois da leitura, o formulário recebe a **avaliação** mantida, para as Brancas (de +0,30 a +0,80 no início), a
**profundidade** mínima (30), os **meios-lances** desde o início (de 8 a 16), *Uma posição por variante nomeada* (a da
linha da variante primeiro, depois a avaliação mais profunda, depois a mais próxima do meio da janela) e o **número**
de posições, distribuídas por igual pelos códigos ECO quando há mais posições que se qualificam. Ele diz quantas
posições e aberturas o livro teria e a avaliação média delas; *Criar o livro…* grava o arquivo EPD, cada posição com o
número do lance, a avaliação para o lado que joga, a profundidade (`ce`, `acd`) e a abertura (`c0`), e o adiciona à
biblioteca. *Ler de novo* lê a base outra vez, para as avaliações mais recentes.

### Editar um livro, e um livro que aprende
<!-- en: editing-a-book-and-a-book-that-learns 85b7e316 -->

Um livro Polyglot da biblioteca pode ser alterado à mão. *Editar…*, nos detalhes dele, abre **Livros › NOME › Editar**
no lugar deles (também Ctrl+K *Editar o livro…*, para o livro escolhido na biblioteca, ou para o livro que a aba Árvore
do Tabuleiro mostra, na posição dela; o botão direito no nome de um livro entre as fontes da aba Árvore também tem
*Editar este livro…*).

À esquerda, um tabuleiro mostra a posição e, abaixo dele, a linha que leva até lá: ← e → percorrem essa linha,
Backspace volta, um clique num lance vai até ele. Um lance jogado no tabuleiro vai para a posição depois dele, e é
adicionado ao livro quando o livro não o tem.

*Os lances do livro aqui* lista os lances da posição, inclusive os que não pesam nada:

- **Peso**: com que frequência um engine joga o lance frente aos outros (outros programas chamam isso de prioridade ou
  valor do lance), de 0 a 65.535. Um clique nele, ou algarismos digitados enquanto o lance dele está escolhido, e
  depois Enter, dão a ele um novo peso.
- **Parcela**: a parcela do peso dele no da posição, que é a frequência com que um engine o sorteia.
- **Partidas**: as partidas das suas bases com árvore de aberturas que o jogam, como a aba Árvore as conta.
- **Principal** (M) dá ao lance o dobro do peso do seguinte, para que um engine o jogue mais. **Nunca** (N) o põe em
  0: um engine não o joga mais, e ele fica no livro como referência.
- **+ um lance**, sob a lista (a tecla + vai até lá), adiciona um lance digitado em SAN, com o menor peso dos outros
  lances da posição.

↑ e ↓ escolhem um lance, Enter entra nele, Delete remove o ramo dele, Esc volta aos detalhes do livro.

Sob a lista:

- *+ A linha do Tabuleiro* adiciona cada lance da partida do Tabuleiro que falta no livro, dos dois lados, cada um com
  o menor peso dos outros lances da posição dele (1 quando ela não tem nenhum).
- *Remover este ramo* remove o lance escolhido e toda posição alcançada só por meio dele. Uma posição a que outra
  linha do livro chega fica.
- *Podar…* abre uma tela: os lances com peso menor que um número, ou jogados em menos partidas das suas bases que um
  número, saem junto com toda posição alcançada só por meio deles. Os lances postos em Nunca ficam: são mantidos de
  propósito. *Contar o que remove* diz quantas entradas e posições sairiam antes que *Podar* o faça.
- *Mesclar…* abre uma tela: as partidas de um arquivo PGN ou de uma das suas bases, até uma profundidade, os lances
  jogados por partidas suficientes, pesados por número ou por pontos como *Construir um livro Polyglot…* os pesa; ou
  outro livro Polyglot da biblioteca. Um lance encontrado nos dois livros pesa a soma dos seus dois pesos (no máximo
  65.535); os outros vêm com o próprio peso. *Contar o que adiciona* diz quantos lances são adicionados e quantos
  mudam de peso antes que *Mesclar* o faça.

Nada é gravado na hora. Cada alteração espera na lista de alterações a gravar, sob os botões; Ctrl+Z (*Desfazer a
última*) desfaz a última, uma poda ou uma mesclagem inteira. Ctrl+S (*Gravar o livro*) grava o livro com elas; o livro
como era fica guardado ao lado, como `NAME.bin.1`, e *Voltar à versão anterior* o põe de volta no lugar (aquele que ele
substituiu fica então guardado como `NAME.bin.1`, por sua vez). As alterações não gravadas esperam enquanto o
RookStudio roda: sair do editor as mantém, e a biblioteca marca o livro com um lápis. Um livro usado por um torneio em
andamento, como livro próprio de um participante ou como as aberturas dele, ou pela partida contra o engine da página
Jogar, não é gravado enquanto eles jogam: Ctrl+S diz isso, e o livro é gravado assim que terminam.

**Um livro que aprende.** Marcado (*Aprende com as próprias partidas*, nos detalhes do livro e ao lado do editor), um
livro Polyglot aprende com as partidas que joga como livro próprio de um participante de torneio ou como as aberturas
do engine na página Jogar; outros programas o chamam de livro de aprendizado. Depois de cada partida, cada lance que
ele jogou perde 10 % do peso numa derrota e 2 % num empate, e ganha 5 % numa vitória; um lance nunca fica abaixo de 1,
e um lance posto em Nunca fica em 0. Um peso pequeno mantém a fração, para que ele também aprenda. O que ele aprendeu
fica guardado à parte do livro, no perfil (`book-learning/`), e é jogado no lugar dos pesos do próprio livro onde quer
que o RookStudio o jogue: o arquivo do livro em si nunca é reescrito pelo aprendizado. O editor mostra o peso aprendido
na coluna *Peso*, o do próprio livro na dica dela, e lista o que ele aprendeu lance a lance ("4.Nf3: 165 → 150, 3
derrotas"), as maiores alterações primeiro. Um peso alterado à mão substitui o que foi aprendido desse lance.
*Esquecer o que aprendeu* devolve ao livro os pesos dele; Ctrl+Z desfaz isso enquanto a página estiver aberta.

Um torneio aprende com os livros que estavam marcados quando ele foi criado. Um livro deixado sem marca, o livro de um
teste rápido e as aberturas de um torneio ficam como estão; um torneio jogado em outra máquina não ensina o livro. Nada
sai da máquina.

Os livros CTG continuam só para leitura: *Para engines: criar um livro Polyglot…*, nos detalhes deles, dá uma cópia
Polyglot que pode ser editada.

### Livros CTG
<!-- en: ctg-books 38d39a96 -->

**Adicionar…** também aceita um livro no formato CTG: um `.ctg` com o
`.ctb` e o `.cto` ao lado, qualquer um dos três escolhido. Ele é apenas lido, nunca gravado. A página dele diz quantas
posições e lances ele contém, e quantos lances o autor marcou em verde (para jogar) e em vermelho (para evitar). Para
cada posição, o livro tem os seus lances, cada um com o símbolo (!, ?, !?, lance único…), a cor, a avaliação da posição
a que ele leva e as partidas por trás dele: quantas, como terminaram, os ratings dos jogadores.

*Abrir na árvore* o mostra na aba *Árvore* da página Tabuleiro, entre as fontes: os lances da posição mostrada com as
partidas, a pontuação, o rating médio dos jogadores que os jogaram e a performance, e uma coluna *Livro* com a cor e o
símbolo deles. Os lances verdes vêm primeiro; os vermelhos ficam na lista, em cinza. Os anos e as partidas de
referência vêm das bases, não do livro.

O fastchess não lê livros CTG. *Para engines: criar um livro Polyglot…* grava uma cópia Polyglot (`.bin`) e a
adiciona à biblioteca, para as *Aberturas* da configuração e os livros próprios dos participantes: os lances vermelhos
ficam de fora, e cada lance pesa os pontos que suas partidas fizeram (dois por vitória, um por empate), o dobro para um
lance verde; um lance que não fez nenhum ponto fica de fora. *Verificar o livro* segue as linhas dele a partir da
posição inicial e diz quantas posições alcançou das que o livro contém, e se algum lance não pôde ser lido. Nada sai
da máquina.

## Tabuleiro
<!-- en: board 0bbd00c9 -->

A página Tabuleiro mostra uma partida ou uma posição, vinda de qualquer lugar: **A** em qualquer tabuleiro do programa
(uma partida do mosaico da aba *Ao vivo* ou a acompanhada, o tabuleiro da aba *Partidas*, o da aba *Aberturas*, o de uma
abertura de um livro) abre a posição dele aqui e a analisa; na página Tabuleiro, A inicia e para a análise. *Voltar ao
torneio* (ou *Voltar*) retorna à página de onde se veio. O tabuleiro dela pode ser desenhado em 3D: veja [O tabuleiro
3D](#o-tabuleiro-3d).

O tabuleiro fica à esquerda, com os jogadores acima e abaixo dele; à direita, de cima para baixo, a análise, os lances
(com a tabela dos lances, a revisão da partida e as partidas do arquivo em abas) e o gráfico da partida. O subtítulo
da página diz que partida é: o evento e a rodada, o resultado, o controle de tempo, o código ECO e a abertura, e como
ela terminou.

Um lance é feito no tabuleiro com o mouse: um clique na peça e depois outro na casa dela, ou a peça arrastada até lá.
Enquanto é arrastada, ela segue o ponteiro e a casa onde cairia fica destacada; solta em outro lugar, ela volta, ainda
selecionada, para ser movida com um clique. No tabuleiro 3D, um fantasma translúcido da peça segue o ponteiro, flutuando
sobre o tabuleiro e passando por trás das peças à frente dele, enquanto a imagem fica como está; a peça em si se move
quando é solta.

### Abrir, colar e montar uma posição
<!-- en: opening-pasting-and-setting-up-a-position 75b3ca00 -->

- **Abrir um PGN…** lê qualquer arquivo PGN (um arquivo também pode ser solto sobre a janela), em segundo plano com
  uma barra de progresso: um arquivo de milhões de partidas leva alguns segundos, e as partidas dele são listadas numa
  aba ao lado dos lances, filtradas pelo que é digitado (cada palavra encontrada nos jogadores, no evento, no local,
  na data, na rodada, na abertura, no código ECO ou no resultado). Um clique mostra uma partida. As avaliações dos
  lances desenham o gráfico: são lidos os comentários do cutechess e do fastchess (`{+0.35/18 1.2s}`) e o
  `[%eval 0.35]` do lichess e do ChessBase (do ponto de vista das Brancas, `#-3` para um mate), e também os relógios
  de `[%clk 0:01:23]`. As variantes dela são mantidas (veja [Variantes](#variantes)). Uma partida cuja tag FEN não
  pode ser jogada é recusada, e os lances de uma partida param no primeiro que não pode ser lido.
- **Colar** (Ctrl+V na página) lê a área de transferência: um FEN, ou os quatro campos de uma linha EPD; um PGN de
  uma ou mais partidas (listadas como as de um arquivo); uma lista de lances a partir da posição inicial, em SAN com
  ou sem números (`1. e4 e5 2. Nf3`) ou em UCI (`e2e4 e7e5`). Uma posição que não pode ser jogada é recusada com o
  motivo (um rei faltando, um peão na primeira fileira, o lado que não tem a vez em xeque). Direitos de roque cujo rei
  ou torre não está na casa habitual, ou escritos como colunas (`HAha`), a tornam uma posição Chess960. Um arquivo
  `.fen` ou `.epd` também pode ser solto sobre a janela.
- **Editar a posição** monta uma posição no tabuleiro: um clique coloca a peça escolhida (um segundo clique a
  retira), um clique direito a retira; o lado que tem a vez, o número do lance, os direitos de roque (oferecidos só
  quando o rei e a torre estão onde precisam estar), a casa en passant (só atrás de um peão que acabou de avançar duas
  casas) e Chess960. O FEN abaixo acompanha o tabuleiro, e um FEN digitado ali o define. *Pronto* é oferecido assim
  que a posição pode ser jogada, e a coloca no tabuleiro.
- **Uma partida de uma variante** (a tag `Variant` dela, uma das sete do Lichess), ou um FEN que só uma variante
  escreve, abre pelas regras dela numa visão para estudo: veja [Variantes de xadrez](#variantes-de-xadrez).
- *Copiar PGN* (à direita das abas dos lances) copia a partida mostrada, com as tags, os lances (as pontuações dos
  engines como comentários, quando ela as tem) e as variantes. Ctrl+S, ou *Salvar a partida em PGN…* na paleta de
  comandos, escreve o mesmo num arquivo. Os comentários, símbolos ($1 ou !?), setas e casas coloridas, relógios e
  avaliações de um arquivo PGN aberto são mantidos, e escritos de volta como foram lidos.
- **O tabuleiro**: os botões sob ele e ← → Home End percorrem os lances, e F (ou o último botão) o gira; um clique
  numa peça e numa casa joga um lance (um peão que promove pergunta a peça). *Copiar FEN* copia a posição.

### Os jogadores
<!-- en: the-players 1f4f551f -->

Acima e abaixo do tabuleiro, quando a partida tem jogadores: o nome de cada um, a avaliação que o engine dele deu ao
seu último lance (a pontuação das Brancas e a profundidade, numa etiqueta), o lance que ele jogou e o tempo que levou,
ou *a jogar*, e à direita o relógio dele depois do último lance, enquadrado enquanto ele tem a vez. Os relógios são os
do `[%clk]` dos lances quando a partida os tem; senão, são reconstruídos a partir da tag `TimeControl` dela (`300+2`,
`10+0.1`: segundos e incremento) e do tempo de cada lance, os lances de livro não gastando nenhum.

### A análise
<!-- en: the-analysis 84f8b79a -->

Um engine da biblioteca analisa a posição mostrada e acompanha o tabuleiro (a partida de uma variante, por um engine
que conhece a variante: veja [Variantes de xadrez](#variantes-de-xadrez)). O cartão mostra o engine dela, depois um
botão com *Threads*, *Hash* (0: o do próprio engine) e *Linhas* (MultiPV), que um clique abre: as configurações
próprias da análise, guardadas para a próxima vez, que não alteram nem o engine da biblioteca nem nenhum torneio (os
outros valores de opções da biblioteca são enviados como uma partida os envia). À direita, as threads que a página
Tabuleiro usa, entre as da máquina, na cor de aviso enquanto um torneio roda (a dica diz quantas threads as partidas
do torneio ocupam: a análise compete com elas). No espaço Engines, o cartão começa com *Analisar* (A); no espaço
Xadrez, esse botão está entre as ferramentas da página.

A busca aparece em quadros (profundidade e seldepth, nós, velocidade, tempo, acessos às tablebases, quanto o hash está
cheio), as chances de vitória, empate e derrota quando o engine as fornece (`UCI_ShowWDL`), e cada linha: a pontuação
(do ponto de vista das Brancas, a da melhor destacada), a profundidade e os lances em duas linhas, com figurinhas
(veja [Aparência](#aparência)). Passar o mouse sobre um lance de uma linha mostra no tabuleiro, enquadrado, a posição
depois dele; um clique joga a linha até esse lance. O primeiro lance de cada linha é desenhado como uma seta, o da
melhor mais escuro (**Preferências** > *Aparência* > *As setas da análise na página Tabuleiro* as desativa; as linhas
continuam mostrando os lances).

**Ameaça** (X) faz outro processo do engine analisar a posição com a vez passada: o melhor lance do adversário, se ele
jogasse de novo, desenhado como uma seta vermelha e escrito sob as linhas (nenhum enquanto o lado que tem a vez está
em xeque).

A análise espera enquanto outra página é mostrada, e continua quando a página Tabuleiro volta; *Parar a análise* (ou
A) a para, e um ponto no botão *Tabuleiro* da barra indica quando ela está rodando. O engine dela não é um dos
processos do torneio: o fim de um torneio não o encerra. Parada a análise, o engine dela continua iniciado para a
próxima busca, com sua tabela hash (e a memória de GPU de um engine de rede neural): o botão de ligar/desligar ao lado
do engine, *Descarregar o engine* (também na paleta de comandos), o encerra, e também o da ameaça.

### Analisar uma partida inteira
<!-- en: analysing-a-whole-game 1d1efe43 -->

**Analisar a partida** (G, no cabeçalho do gráfico; no espaço Xadrez, também nas ferramentas da página) faz o engine
de análise (as threads e o hash dele, uma linha) analisar cada posição da partida em segundo plano, primeiro por 20 ms
cada uma, depois de novo por quatro vezes mais tempo a cada passada (80 ms, 0,3 s, 1,3 s, 5 s…), até o tempo escolhido
com a seta ao lado do botão ou na paleta de comandos (0,3 s, 1,3 s, 5 s, 20 s por posição, ou *até ser parado*): o
gráfico chega em um ou dois segundos e fica mais nítido a cada passada. As posições vão da última à primeira, o que
deixa o hash do engine guardar o que vem depois de uma posição (medido: cerca de 16 % mais perto de buscas longas do
que da primeira à última, pelo mesmo tempo), começando pela posição do tabuleiro. O cabeçalho do gráfico indica a
passada, o tempo por posição e o progresso, e uma tira fina sob a faixa dos tempos, o que cada posição recebeu;
*Parar* (ou G) a interrompe.

Cada lance é julgado pelas chances de vitória que o jogador que o fez perdeu, a partir das pontuações da análise antes
e depois dele (a medida do lichess: 50 % em 0,00, cerca de 59 % em +1,00): 10 pontos perdidos é uma imprecisão (`?!`),
20 um erro (`?`), 30 um erro grave (`??`), marcados depois do lance, no gráfico e no tabuleiro; o lance que o engine
teria jogado nunca é marcado. Um lance é julgado na última passada completa; uma marca que a última passada mudou fica
vazada até que a próxima a confirme. N e Shift+N (ou os botões ao lado da navegação) vão ao próximo e ao anterior
lance marcado.

Cada passada completa é guardada com a partida (em `analyses/` no perfil): a mesma partida, aberta de novo de qualquer
lugar, a mostra imediatamente, e G continua a partir das passadas feitas. A análise roda numa thread própria com um
processo próprio do engine, as threads dela contadas no orçamento de núcleos; a análise do tabuleiro (A) a pausa, e
quando A analisa uma posição da partida por mais tempo do que a passada, o valor de A toma o lugar do valor dessa
posição.

**Várias análises**: *+ Engine* na legenda do gráfico faz outro engine da biblioteca analisar a partida também, pelo
mesmo tempo a cada passada. Cada análise tem a sua cor no gráfico e no tabuleiro (o melhor lance dela como uma seta
enquanto a análise do tabuleiro está desligada), a sua linha em *Este lance* e as suas precisões na revisão. Elas
avançam juntas, passada a passada, todas ao mesmo tempo quando os núcleos permitem, uma depois da outra caso
contrário. Uma análise julga os lances (a primeira; um clique direito numa outra na legenda a torna o juiz, ou a
remove); uma marca fica vazada quando as análises não julgam todas o lance da mesma forma. As chances de vitória
comparam os engines melhor do que os centipeões, que diferem de um engine para outro: elas usam o WDL de cada engine
quando ele o fornece.

### O gráfico da partida
<!-- en: the-game-graph 14e02bad -->

Sob os lances, o gráfico da partida, o mesmo de *Ao vivo* e de *Partidas*:

- **Avaliação**: a análise que julga os lances desenhada como uma área branca e preta (a vantagem das Brancas acima da
  linha, a das Pretas abaixo), cada engine que jogou como uma curva da sua cor nos lances dele, as outras análises
  como curvas tracejadas; os lances marcados sobre a curva; os valores além de ±6 desenhados ao longo da borda na cor
  de aviso. Sem análise, a área é a média das avaliações dos dois engines.
- Os lances de livro hachurados, as fases sob o eixo (a abertura; o meio-jogo a partir da primeira posição com no
  máximo 10 peças além dos reis e dos peões, ou menos de 4 na fileira de fundo de um dos lados; o final a partir de no
  máximo 6, como o lichess divide uma partida), a zona que as tablebases conhecem tingida, os números dos lances ao
  longo da parte de baixo.
- Sob o eixo, o tempo de cada lance: o das Brancas para cima, o das Pretas para baixo.

As abas dele: *Chances de vitória* (a partir do WDL quando os engines o fornecem, senão pela fórmula do lichess),
*V/E/D* (as parcelas que os engines informaram, as vitórias das Brancas embaixo), *Tempo* (com o tempo de decisão),
*Profundidade* (com a seldepth), *Nós*, *Velocidade*, *Acessos às tablebases*, *Concordância* (quanto as avaliações
dos dois jogadores se afastam, cada lance contra o anterior, e as das análises em cada posição) e *Concordância das
PVs* (quantos meios-lances da PV de um engine repetem o que a do outro previa); as abas para as quais a partida não
tem valores ficam de fora, e as que não cabem vão para o menu `⋯`. Passar o mouse indica o lance e o que cada engine
disse; um clique ou um arrasto vai até o lance. Um clique numa curva na legenda a oculta ou a mostra; a seta à direita
recolhe o gráfico.

### Este lance
<!-- en: this-move 41d426ac -->

Sob os lances, sobre o lance mostrado: o que disse o engine que o jogou (a pontuação, a profundidade e a seldepth, o
tempo, os nós, a velocidade, os acessos às tablebases, como o PGN os tem), a linha que ele esperava depois do lance, o
veredito de cada análise (a parte das chances de vitória perdida, o julgamento, o melhor lance e a pontuação dele) e,
com as tablebases, o resultado depois do lance e se o lance manteve o de antes. *Mostrar* põe uma linha no tabuleiro
sem mexer na partida: a posição depois dela, o tabuleiro enquadrado e, por cima dele, o que ela é. ← → Home End e os
botões sob o tabuleiro percorrem então a linha; Esc, um clique no tabuleiro ou em um lance da partida traz a partida
de volta. No tabuleiro, o julgamento do lance é um selo na
casa dele, e a resposta que o engine dele esperava, uma seta tracejada.

### Variantes
<!-- en: variations 9c7bf428 -->

Um lance jogado no tabuleiro onde a partida seguiu outro caminho começa uma variante: a partida fica como veio, com as
análises e o gráfico dela. Os lances mostram as variantes entre parênteses depois do lance que elas substituem,
aninhadas e numeradas; um clique num lance vai até lá, e *Voltar à partida* volta à posição de onde a variante sai. Um
clique direito num lance de uma variante a promove (ela vira a linha de onde parte, cujos lances a partir dali viram a
variante), a apaga junto com as que partem dela, ou a copia. *Copiar PGN* escreve as variantes, e as de um arquivo PGN
aberto são lidas, aninhadas em qualquer profundidade, com os comentários e os símbolos (um lance que não pode ser
jogado encerra só a variante dele). O gráfico, as análises e os julgamentos são os da partida; numa variante, o
gráfico marca onde ela sai da partida. No Tabuleiro de estudo, cada variante começa numa linha própria, na cor da sua
profundidade, e pode ser recolhida (veja [As ferramentas do anotador](#as-ferramentas-do-anotador)). Outras partidas
podem virar variantes desta, ou ser lidas ao lado dela: veja [Mesclar e comparar
partidas](#mesclar-e-comparar-partidas).

### Os lances, a tabela e a revisão
<!-- en: the-moves-the-table-and-the-review 7880f8d8 -->

**Lances** escreve a partida como texto corrido: figurinhas (veja [Aparência](#aparência)), os lances de livro em
cinza e o fim do livro marcado, os julgamentos em cor, o lance atual enquadrado; passar o mouse sobre um lance indica
o que o engine dele disse e o julgamento. **Tabela** lista cada lance com a pontuação do engine dele (do ponto de
vista das Brancas), a profundidade e o tempo, uma barra para o tempo, os lances marcados coloridos.

**Revisão**, depois que a partida foi analisada: para cada lado a precisão (a do lichess: a de cada lance segundo as
chances de vitória perdidas, os lances dos momentos tensos pesando mais), as imprecisões, os erros e os erros graves,
a perda média em centipeões, a parte dos lances que a análise também jogaria, a profundidade e o tempo médios do
engine; a precisão na abertura, no meio-jogo e no final; com várias análises, as precisões que cada uma dá. Depois os
momentos-chave, cada um a um clique: a virada (o lance que mais perdeu, com o melhor lance), os outros erros e erros
graves, onde os dois engines discordaram em 1,5 peão ou mais por dois lances seguidos, o começo do final e o das
tablebases. *Quem viu primeiro* indica, para a virada, em que lance cada engine que jogou e cada análise deu pela
primeira vez um peão ou mais ao lado que ganha. *Copiar o PGN com a análise* escreve a partida com a avaliação de cada
posição (`[%eval]`), os julgamentos como NAGs e, depois de um lance marcado, a linha que a análise preferia; *Copiar
como BBCode* dá a revisão para um fórum.

### Tablebases na página Tabuleiro
<!-- en: tablebases-on-the-board-page 721b71dd -->

Com as pastas Syzygy da configuração (*Adjudicação* > tablebases), a página Tabuleiro consulta cada posição da
partida: o gráfico tinge a zona que as tabelas conhecem, *Este lance* indica o resultado depois do lance e se o lance
manteve o de antes ou o estragou, e a revisão marca onde as tabelas assumem. Cada posição é consultada como se uma
captura ou um lance de peão tivesse acabado de ser jogado, o que é exato exceto quando a regra dos 50 lances está
perto. As tabelas são as do processo do programa: elas não são consultadas enquanto um torneio joga nele.

### Jogar uma partida a partir de uma posição
<!-- en: playing-a-game-from-a-position 8e660482 -->

**Jogar uma partida…** joga uma partida a partir da posição do tabuleiro entre dois engines da biblioteca, ou entre você
e um deles (veja *Humano* mais abaixo) (*Brancas* e *Pretas*, `<->` os troca junto com os relógios), com um relógio para
cada um (minutos e um incremento em segundos; *O mesmo para os dois*, ou um para cada, para dar vantagem de tempo), e,
se marcado, uma segunda partida com as cores invertidas. Os engines são iniciados com os valores de opções da
biblioteca, um engine WinBoard pelo adaptador. O tabuleiro acompanha a partida enquanto ela é jogada (voltar nela para
de acompanhar até chegar de novo ao fim, ou até um clique em *Voltar ao lance atual*), com os relógios, a busca do lado
que tem a vez e *Parar*, que encerra a partida sem resultado. Uma partida termina por mate, afogamento, material
insuficiente, a regra dos 50 lances, uma tripla repetição, um lance ilegal, um engine que para, ou uma perda por tempo
(o relógio concede 0,1 s para o lance chegar). Cada partida é adicionada, quando termina, a um arquivo PGN em `games/`
no perfil (com o nome da data e dos engines, e uma tag `Termination`), que *Abrir as partidas* lista no tabuleiro.

As partidas são jogadas pelo próprio cliente de engines do RookStudio, à parte de qualquer torneio: elas rodam
enquanto um torneio é jogado, sem mexer nele. As threads delas (o maior valor entre os dois engines, já que eles jogam
alternadamente) contam no orçamento de núcleos; quando as partidas dos torneios em andamento e a análise já ocupam a
máquina, o cartão avisa e oferece *Jogar mesmo assim* em vez de *Jogar*. A análise para quando uma partida começa, já
que competiria com os engines dela.

Para mais de duas partidas, **Um torneio a partir desta posição…**, no mesmo cartão, faz da posição as
aberturas do próximo torneio: os lances que levam a ela são gravados num livro PGN em `books/` no perfil, e a página
Novo torneio se abre com ele em *Aberturas*, em ordem, e os dois engines do cartão como A e B de um match. Cada
abertura é jogada duas vezes, com as cores invertidas, tantas vezes quanto diz o número de partidas do torneio. Quando
lances são jogados a partir da posição na partida e nas variantes dela (os lances candidatos de um estudo, jogados no
tabuleiro ou lidos de um PGN), **Um torneio dos seus N lances…** dá a cada um uma abertura própria: cada candidato é
jogado tantas vezes quanto os outros, e a aba *Aberturas* do torneio dá os resultados de cada um. A paleta de comandos
oferece os dois.

**Humano**, primeiro nas listas de *Brancas* e *Pretas*, é você: você joga esse lado; seus lances são feitos no
tabuleiro com o mouse, no tabuleiro plano como no 3D (um peão que chega à última fileira pede a peça). O tabuleiro gira
para deixar o seu lado embaixo a cada partida (*Girar* continua girando-o), só aceita suas peças na sua vez (o cartão
mostra *Sua vez*), e um clique enquanto você olha um lance anterior o traz de volta à partida. Seu relógio corre como o
de um engine, perda por tempo incluída: dê a si mesmo mais tempo que ao engine desmarcando *O mesmo para os dois*.
Enquanto você joga, o que o engine pensa fica guardado (a avaliação, a profundidade e a linha dele, portanto também a
barra de avaliação e a curva do gráfico); a partida terminada tem tudo isso, pronta para *Analisar a partida*.
*Abandonar a partida* a encerra a qualquer momento, vencida pelo engine; com uma segunda partida, ela vem a seguir, com
a sua cor invertida. Suas partidas são salvas com o seu nome de usuário, e só o engine conta no orçamento de núcleos.
Não dá para voltar um lance, e o engine joga com força total, a menos que o cartão dele defina uma menor
(`UCI_LimitStrength` e `UCI_Elo`, ou `Skill Level`, quando ele os tem).

Numa visão para estudo, o cartão também leva à página Jogar: uma partida sua contra um engine na força que você
escolher, com as aberturas dele, um handicap, lances voltados e dicas, com as ajudas ocultas até o fim (veja [A página
Jogar](#a-página-jogar)).

### O Tabuleiro de estudo
<!-- en: the-study-board 165eb3bd -->

Numa visão cujo Tabuleiro é *Para estudo* (veja [Visões](#visões)), a página Tabuleiro é onde as partidas são lidas e
escritas. O tabuleiro fica à esquerda; à direita, a faixa da partida, depois seis abas, de Alt+1 a Alt+6:

- **Notação**: a linha de título da partida e os cabeçalhos dela (veja [Cabeçalhos](#cabeçalhos)), depois os
  lances, os comentários, os símbolos e as variantes, escritos no lugar (veja [Notação](#notação)); a tabela dos
  lances e a revisão ficam em abas próprias (veja [A revisão de uma partida](#a-revisão-de-uma-partida));
- **Análise**: até quatro engines lado a lado (veja [Vários engines lado a lado](#vários-engines-lado-a-lado)), e a
  nuvem e as tablebases do Lichess quando você as escolheu (veja [Online para a análise](#online-para-a-análise)), com
  o gráfico da partida;
- **Árvore**: os lances jogados a partir da posição nas suas bases, nos seus livros e no Lichess (veja [A aba
  Árvore](#a-aba-árvore));
- **Referências**: as partidas mais fortes da posição (veja [Partidas de referência](#partidas-de-referência));
- **Perguntas**: o assistente (veja [Perguntas](#perguntas));
- **Finais**: o que as tablebases dizem da posição, quando restam sete peças ou menos (veja [A aba
  Finais](#a-aba-finais)).

A faixa acima das abas diz de onde a partida vem e o que foi feito dela: *Salvar* (Ctrl+S) com o estado dela
(*Alterada: 2 alterações*, depois *Salva em “Mega”*), o lugar da partida na lista de onde ela veio, com a
partida anterior e a seguinte (Ctrl+← e Ctrl+→), e *Recentes* (veja [Partidas recentes e a
lista](#partidas-recentes-e-a-lista)). Com a biblioteca vazia, as abas Análise, Perguntas e Revisão oferecem baixar o
Gaia com um clique. *Exportar…*, sob o tabuleiro, faz da partida uma página para reproduzir, um diagrama, um GIF
animado ou um PDF; <kbd>Ctrl</kbd>+<kbd>Shift</kbd>+<kbd>C</kbd> copia o diagrama da posição (veja [Exportar e
imprimir](#exportar-e-imprimir)).

Um lance pode ser digitado em vez de jogado: a primeira letra dele abre um campo acima das abas, que oferece os lances
legais que começam assim, nas letras das peças do idioma da interface: K Q R B N em inglês e em chinês, R D T F C em
francês, K D T L S em alemão, R D T A C em espanhol e em italiano, R D T B C em português do Brasil, Кр Ф Л С К em
russo. As letras inglesas também são sempre lidas: `Ng` oferece os mesmos lances que o `Sg` alemão. Uma letra com dois
sentidos oferece os dois: em francês, espanhol, italiano e português, R dá primeiro os lances do rei, depois os da
torre, marcados *torre (inglês)*; em russo, К dá os lances do cavalo e os do rei, Кр só os do rei. As casas para onde
vão os lances oferecidos ficam marcadas com pontos no tabuleiro, com a seta do primeiro desenhada: ↑ e ↓ escolhem
outro, Enter joga o escolhido, um clique joga qualquer um deles, e `0-0` também é o roque. O mesmo campo aceita os
lances dos exercícios da página Treino (os problemas, os seus erros, adivinhar os lances, os finais) e das partidas da
página Jogar. A interface escreve os lances com as mesmas letras (a notação quando *Figuras na notação* está
desligado, as linhas dos engines, a revisão); o PGN mantém o SAN inglês, como todo programa o lê, e os comentários do
assistente mantêm as letras do idioma deles. As letras do Tabuleiro dos engines passam então para o Alt: Alt+F gira o
tabuleiro, Alt+A inicia ou para a análise, Alt+X mostra a ameaça, Alt+G analisa a partida, Alt+N e Alt+Shift+N vão ao
próximo e ao anterior lance marcado pela análise.

### Vários engines lado a lado
<!-- en: several-engines-side-by-side 43f5e1fe -->

Na aba Análise do Tabuleiro de estudo, até quatro engines da biblioteca analisam a posição juntos, cada um num cartão:
a cor e o nome dele, a avaliação (do ponto de vista das Brancas), a profundidade e a seldepth, a velocidade e as
threads, a melhor linha, e as outras linhas recolhidas numa só (um clique as expande). Passar o mouse sobre um lance de
uma linha mostra no tabuleiro a posição depois dele; um clique joga a linha até esse lance. **+ Um engine** lista os
engines da biblioteca, com os da análise marcados (↑ ↓ escolhem um, Enter o adiciona), e *Baixar um engine…*, os
engines populares da página Engines; um engine adicionado começa a buscar na hora. Alt+A, ou *Analisar*, inicia e para
todos eles, e os engines ficam guardados para a próxima vez.

No tabuleiro, o melhor lance de cada engine é uma seta da cor dele: azul-escuro, laranja-claro, verde-azulado e cinza,
do primeiro engine ao quarto, com luminosidades também diferentes. Engines que jogam o mesmo lance dividem uma seta, na
cor do primeiro deles, com o número de engines ao lado do início dela. A linha no alto da aba diz o mesmo em palavras:
quais engines concordam, em que lance, e quanto as avaliações deles diferem (*7…Be7 para Stockfish e Gaia · 7…Qb6 para
Leela · avaliações com até 0.11 de diferença*), ou o mate que um engine vê; nenhuma cor precisa ser distinguida. Com um
só engine, as setas são as das linhas dele, como no Tabuleiro dos engines.

**Threads**: a análise tem um só número de threads, definido pelo botão no alto (*24 / 32 threads*), dividido
igualmente entre os engines dela. O menu de um engine (`…`) define as linhas, o hash e, à mão, as threads dele, que a
divisão entre os outros passa então a deixar de lado. Um engine que busca numa placa de vídeo (*Usa uma GPU* marcado na
biblioteca, ou um engine como o Lc0 cuja opção *Backend* indica um backend de GPU) mantém as próprias threads, e a
divisão não as conta. Um torneio em andamento neste computador mantém os núcleos dele: a análise usa no máximo o que as
partidas dele deixam, e o botão diz quantas threads elas ocupam. Essas configurações são próprias da análise: nem o
engine da biblioteca nem um torneio as veem.

**O primeiro engine** é o da análise: a revisão da partida (Alt+G), a ameaça (Alt+X, ou o menu do primeiro engine), as
perguntas e os comentários do assistente o usam. Um engine arrastado pelo nome sobre outro toma o lugar dele; levado ao
topo, ele passa a ser o primeiro; *Torná-lo o primeiro*, no menu dele, faz o mesmo. Quando a partida tem uma análise do
novo primeiro engine, essa análise julga os lances e desenha a curva do gráfico da partida. As avaliações que cada
engine deu às posições da partida que ele buscou aparecem no gráfico como uma linha fina da cor dele (*análise ao
vivo*), as do primeiro engine como a curva enquanto a partida não tem análise.

Enquanto uma das suas partidas é jogada no Lichess, todos os engines param na hora, e o Tabuleiro de estudo não mostra
nenhuma das setas deles (veja [Jogo limpo](#jogo-limpo)). *Descarregar os engines da análise*, no menu de um engine ou
na paleta de comandos, encerra os processos deles. Cada gesto da aba está na paleta de comandos (Ctrl+K): um engine
adicionado, tornado o primeiro ou removido, as configurações dele, as threads da análise.

### Um engine mantido numa posição, o lance seguinte, todos os lances
<!-- en: an-engine-kept-on-a-position-the-next-move-every-move fa85c1b2 -->

O cartão de cada engine na aba Análise do Tabuleiro de estudo tem mais três gestos. **Manter aqui** (Alt+P para o
primeiro engine) deixa o engine na posição mostrada enquanto você percorre a partida: o cartão dele diz onde ele está
(*Mantido em: após 7…Cfd7, as brancas jogam · o tabuleiro está em outro lugar*), as linhas dele continuam sendo as
dessa posição, e **Voltar** leva o tabuleiro até lá, onde ele volta a acompanhar o tabuleiro; os outros engines
acompanham o tabuleiro. Enquanto você está numa arena do Lichess, Alt+P continua sendo a pausa da arena.

**Sem este lance**, sob a melhor linha, deixa esse lance fora da busca do engine (o *searchmoves* do UCI): o cartão
dele mostra o lance seguinte e a linha dele, e quanto ele fica atrás do melhor. Vários lances podem ser deixados de
fora seguidos; cada um volta pelo seu chip (*sem 8.h4 ×*). Uma busca com lances deixados de fora não é o valor da
posição: a barra de avaliação, os veredictos dos engines, o gráfico e as análises guardadas a deixam de lado.

**Todos os lances** (Alt+E) busca todos os lances legais de uma vez, um quarto de segundo cada (de 3 a 20 segundos), e
depois volta às linhas da análise. Ele deixa uma tabela dos lances, o melhor primeiro, cada um com a avaliação dele (do
ponto de vista das Brancas) e o que ele faz: uma captura, um xeque, o roque, uma ameaça que ele cria
(*ameaça 9.Bxh7+*), uma peça que ele deixa pendurada (*deixa o cavalo pendurado (8…Bxg5)*) ou a resposta que o
refuta. Um clique joga um lance. Alt+E de novo fecha a tabela.

**Copiar as linhas** coloca as linhas do engine na área de transferência, com o engine, a profundidade e o FEN, nas
letras das peças da interface; *Copiar as linhas em inglês*, no menu do engine, para um fórum lido no mundo todo. Cada
gesto também está no Ctrl+K.

### Quão aguda é uma posição
<!-- en: how-sharp-a-position-is 306d629e -->

Ao lado das linhas de cada engine, uma palavra diz quão difícil a posição é de jogar para o lado que tem a vez:
**calma** (quatro lances ou mais resistem, a avaliação estável), **técnica** (dois ou três resistem), **aguda** (só um
resiste, ou a avaliação muda 0.75 ou mais de uma profundidade para a seguinte), **muito aguda** (as duas coisas). Um
lance resiste quando fica a até 0.50 do melhor, mantém uma avaliação vencedora ou mantém o veredicto das tablebases. As
palavras depois dela dizem quantos lances foram contados e quais: as linhas mostradas (são precisas pelo menos três
para contá-los), ou todos os lances legais depois que *Todos os lances* os avaliou.

### Lances práticos
<!-- en: practical-moves f40649fa -->

Sob os engines, *Contra um humano de 1500, rápida* (o nível e a velocidade guardados de uma vez para a outra) procura o
lance prático: entre os lances que o primeiro engine coloca a até 0,3 peão do seu melhor (ou, quando as tablebases
conhecem a posição, os que mantêm o veredicto delas), aquele que pontua melhor contra um jogador desse nível, nas
partidas desse nível. Com uma conta do Lichess vinculada, as partidas são as do explorador do Lichess no grupo de
rating e na velocidade do nível (*Lichess 1400–1600, rápida*); sem ela, as das suas bases cujo rating médio dos
jogadores está na faixa do nível, seja qual for a velocidade. A pontuação de um lance conta a partir de 200 partidas no
nível; fora das partidas conhecidas, o lance prático é o que deixa ao adversário o menor número de boas respostas,
segundo o engine: um engine à parte, numa só thread, busca as respostas de cada candidato, e a tabela diz quantas
resistem (*2 de 31*). Nunca um lance perdedor.

A tabela dá cada candidato, a avaliação dele pelo engine (do ponto de vista das Brancas), a pontuação contra esse nível
e as partidas dele ali, com o melhor do engine marcado *melhor* e o lance prático *prático*; quando o Maia-3 está no
seu perfil, uma coluna *Jogado no nível 1500* dá a parcela dos jogadores do rating da página Jogar que jogariam cada
candidato (*46 %*: 46 % dos jogadores de 1500 o jogariam; veja [Um adversário de estilo
humano](#um-adversário-de-estilo-humano)), exceto no Chess960. No tabuleiro, o lance prático é a seta azul, o melhor do
engine a cinza. Uma frase resume, fiel aos números: *O lance prático: 4.Cg5 — a 0.13
do melhor do engine, e 58 % esperados neste nível.* Quando as partidas o mostram, ela continua com a resposta mais
jogada do nível ao longo da linha e o que a pune, a resposta do engine a ela: *Após 4…d5 5.exd5, a resposta mais
jogada no nível 1500 é 5…Cxd5? (46 % para as Pretas), que 6.Cxf7 pune.* Os lances práticos precisam da análise em
andamento (Alt+A). O que sai da máquina: com uma conta vinculada, a posição e o nível, para o explorador do Lichess; sem
ela, nada. Bloqueado com a aba Análise enquanto uma das suas partidas é jogada no Lichess.

### Layout da página Tabuleiro
<!-- en: the-board-pages-layout d2c56acd -->

*Layout*, ao lado de *Recentes* acima das abas (e no Ctrl+K, *Layout: …*), organiza o Tabuleiro de estudo:

- *Uma aba por vez*: a notação é a primeira das seis abas, como antes;
- *Notação acima da análise*: a notação acima das outras cinco abas, ambas à vista;
- *Lado a lado*: a notação e as outras abas lado a lado, à direita do tabuleiro;
- *O tabuleiro no meio*: a notação à esquerda do tabuleiro, as outras abas à direita dele.

As alças entre o tabuleiro e os painéis, e entre a notação e as outras abas, podem ser arrastadas: o tabuleiro cresce
ou diminui, a notação ocupa mais ou menos espaço. O layout e as proporções dele ficam guardados na visão, então cada
visão mantém o seu; uma visão com a página Análise começa com a notação acima da análise, as outras com abas. Uma
janela estreita demais para dois painéis ao lado do tabuleiro volta a uma aba por vez, e avisa, até ficar mais larga.
Nenhum painel jamais flutua à parte.

### Tabuleiros eletrônicos
<!-- en: electronic-boards f3eec68c -->

Um tabuleiro DGT (também chamado de e-board) acompanha o Tabuleiro de estudo: os lances feitos com as peças dele entram
na partida como os do mouse, um lance desfeito no tabuleiro volta também na partida, e outro lance jogado então cria uma
variante.

- **Conectar.** Um tabuleiro DGT por USB é oferecido no canto da janela assim que é conectado: *Usar* (Enter). Nenhuma
  outra porta serial é aberta sem o seu clique: *Testar*, em *Preferências › Tabuleiro eletrônico*, pergunta a uma porta
  se há um tabuleiro DGT nela. Um tabuleiro DGT Bluetooth é pareado primeiro nas configurações do sistema; ele aparece
  então como mais uma porta (Linux: */dev/rfcomm…*; Windows: a porta COM dele; macOS: */dev/cu.DGT…*).
- **No Linux**, a porta do tabuleiro pertence a um grupo (*uucp* no Arch e no Fedora, *dialout* no Debian e no Ubuntu).
  Se o sistema a recusar, o Tabuleiro diz qual grupo: adicione-se a ele (`sudo usermod -aG uucp $USER`), depois saia da
  sessão e entre de novo. O RookStudio nunca executa sudo por conta própria.
- **A etiqueta** na linha de título do Tabuleiro mostra num relance o estado do tabuleiro DGT: *Conectando…*,
  *DGT · 99 %* (a bateria dele), ou quantas casas diferem. Um clique abre os detalhes dele na coluna: o número, o
  firmware, a porta, a bateria, para que lado ele está virado, *Virar o tabuleiro* e *Desconectar*.
- **Quando os dois tabuleiros diferem**, a tela mostra as casas a corrigir: a peça a colocar desenhada clara num anel
  verde tracejado, um anel vermelho em volta de uma peça a tirar, um laranja em volta de outra peça. Nenhum lance é lido
  do tabuleiro até que as peças dele estejam como as da tela; quando estão, um som curto e uma linha verde avisam.
  Depois de um clique em outro ponto da partida, de um lance ao qual se volta ou de uma partida nova, o tabuleiro é
  arrumado de novo primeiro. *Pegar a posição do tabuleiro…* abre em vez disso o editor de posição com as peças dele;
  *Ocultar* (Esc) guarda o aviso na etiqueta.
- **Um lance é lido** assim que as peças ficam paradas por 0,3 s (*Preferências › Tabuleiro eletrônico*: na hora, ou
  depois de 1 s): uma peça deslizada pelo tabuleiro ou segurada sobre uma casa não faz lance. O roque funciona com o rei
  primeiro ou com a torre primeiro, uma captura com a peça capturada tirada antes ou depois, e a peça posta na última
  fileira decide a promoção. Um lance que as regras proíbem é nomeado, e nada entra na partida.
- **Montar uma posição.** Enquanto um tabuleiro DGT está conectado, o editor de posição (*Editar a posição*) acompanha
  as peças dele: coloque-as no tabuleiro e a tela as mostra na hora. O tabuleiro não sabe de quem é a vez: N a troca. Um
  clique no tabuleiro do editor o devolve ao mouse (*Fonte*: *O mouse*, *O tabuleiro eletrônico*). Enter é *Pronto*, Esc
  *Cancelar*. *Pegar a posição do tabuleiro…*, no aviso das diferenças, também o abre.
- **Desconectado durante uma partida**, o tabuleiro deixa a partida continuar na tela; ele é reconectado sozinho quando
  volta, e a posição dele é comparada com a da partida. O último tabuleiro usado é reconectado sempre que está ali (a
  não ser que *Reconectar este tabuleiro* esteja desmarcado). A bateria dele gera um aviso em 20 % e em 10 %.

- **Jogar contra um engine ou no Lichess.** Os seus lances feitos no tabuleiro são jogados como um clique os joga: para
  o engine na sua vez, para o Lichess na hora (uma partida por correspondência continua esperando Enter). O lance do
  adversário aparece grande acima das abas, como uma seta tracejada no tabuleiro e na etiqueta (*DGT · lance do
  adversário*), até você jogá-lo no lugar dele no tabuleiro; outro lance feito no lugar dele é nomeado, e nada é enviado
  enquanto os dois tabuleiros diferirem. Contra um engine, o seu relógio só começa quando o lance dele está no
  tabuleiro. Um lance desfeito no tabuleiro não desfaz nada na partida: *Voltar* (Ctrl+Z) desfaz, contra um engine. O
  bloqueio do jogo limpo no Lichess não muda: o tabuleiro mostra a posição da partida, nada mais.
- **Um relógio DGT** (DGT 3000) conectado ao tabuleiro mostra os relógios da partida contra um engine ou no Lichess, e o
  lance do adversário com um bipe até você jogá-lo no tabuleiro. Coloque-o antes na opção 25 dele (ligue-o, escolha 25
  com + e −, confirme com o botão do meio): fora dela, ele recusa os tempos, e o Tabuleiro avisa. O tempo das Brancas
  fica à esquerda dele (*Preferências › Tabuleiro eletrônico*, ou Ctrl+K *Relógio DGT: trocar os lados das Brancas e das
  Pretas*). Numa partida registrada no tabuleiro, com o relógio contando sozinho (qualquer opção menos a 25), cada toque
  na alavanca dele escreve o tempo restante do lado que apertou no lance que acabou de ser feito ([%clk]). Os detalhes
  do tabuleiro mostram os tempos do relógio.

### Notação
<!-- en: notation 18ec258b -->

A notação é escrita no lugar, sem caixa de diálogo:

- **Comentários**: Enter escreve um comentário após o lance mostrado, Shift+Enter um antes dele; Enter o confirma,
  Esc o descarta. Um clique num comentário vai ao lance dele, um duplo clique o corrige. Um comentário pode ser escrito
  em vários idiomas (veja [Um comentário em vários idiomas](#um-comentário-em-vários-idiomas)).
- **Símbolos**: `!` e `?` digitados põem o símbolo do lance, e um segundo sinal logo depois forma o par (`!!`, `??`,
  `!?`, `?!`); `=`, `~` e pares como `+=`, `=+`, `+/-`, `-/+`, `+-`, `-+` põem o da posição (igual, incerta, vantagem
  das brancas ou das pretas, ligeira, clara ou decisiva). A barra acima dos lances tem todos os símbolos padrão em três
  grupos: o lance (também lance único, novidade), a posição (também com compensação) e o jogo, recolhido sob *Mais…*:
  a iniciativa, o ataque, o contrajogo, a vantagem de espaço, a vantagem de desenvolvimento, o zugzwang, o apuro de
  tempo, com a ideia, dirigido contra, melhor é, pior é. Um símbolo de um lado vai para o lado que acabou de jogar
  (zugzwang: o lado que tem a vez), Shift+clique para o outro; a dica de cada um dá o nome e o número padrão dele, e
  Ctrl+K o encontra pelo nome (*Símbolo: com iniciativa*). *Melhor é*, *com a ideia* e os seus parentes aparecem na
  frente do lance deles, como os livros os imprimem, e são escritos depois dele no PGN. Um símbolo posto de novo é
  retirado; passar o mouse sobre um lance nomeia os símbolos dele.
- **Links**: Ctrl+L enquanto um comentário é digitado abre um cartão sob ele: uma partida a citar (a escolhida na lista
  de uma base, ou uma recente), uma página web com as palavras e o endereço dela, ou uma imagem (veja [Uma imagem num
  comentário](#uma-imagem-num-comentário)), com ← → passando de um ao outro. Na notação, uma partida citada é uma
  etiqueta com os jogadores, o evento e o ano: com o mouse sobre ela, ela diz a data, a rodada e a
  base, e um clique a abre no Tabuleiro no lance dela, com Ctrl+Tab para voltar; uma partida que a base dela não tem
  mais sob o número dela é procurada nas suas bases pelos jogadores, pela data e pela rodada. Uma página web é uma
  etiqueta com o site dela, e o endereço é lido ao passar o mouse antes que um clique a abra no seu navegador. No PGN,
  uma página web são as palavras dela seguidas do endereço entre colchetes angulares, e uma partida citada as palavras
  dela com um comando `[%rs game …]`, legível em qualquer programa.
- **Variantes**: um lance diferente do da partida, jogado no tabuleiro ou digitado, inicia uma variante. Mantido
  pressionado enquanto o lance é feito, Shift substitui os lances seguintes, e Ctrl pergunta: uma variante, uma nova
  linha principal, ou os lances seguintes substituídos (Esc não joga nada). *Perguntar o que fazer com um lance que se
  desvia da partida* (*Preferências* > *Aparência*) pergunta a cada vez.
- **Delete** apaga os lances a partir do mostrado; **Alt+↑** sobe a variante, até chegar à linha principal.
- **Uma planilha**: um lance digitado que não pode ser jogado é mantido como escrito com Tab, e fica em espera em
  laranja com os que vêm depois dele até ser reparado (veja [Uma planilha digitada, e as partidas de um
  evento](#uma-planilha-digitada-e-as-partidas-de-um-evento)).
- **Partidas longas anotadas**: as variantes numa cor para cada profundidade e recolhidas, diagramas (Ctrl+D), lances
  nulos (Alt+0), a partida começada num lance posterior e a ortografia dos comentários (veja [As ferramentas do
  anotador](#as-ferramentas-do-anotador)).
- **Numa partida longa**: ↓ entra na variante que substitui o próximo lance, ↓ de novo na seguinte ao lado dela, e ↑
  volta à linha que ela deixa (a linha escolhida da aba Árvore mantém ↑ ↓). **Ctrl+G** vai a um lance pelo número:
  `34` o das brancas, `34…` ou `34b` o das pretas, na linha mostrada. **Ctrl+F** procura um lance como a notação o
  escreve (`Qc2`, nas letras do seu idioma ou nas inglesas) ou uma palavra dos comentários, também nas variantes: Enter
  o próximo, Shift+Enter o anterior, Esc fecha a busca. *A roda do mouse sobre o tabuleiro percorre os lances*
  (*Preferências* > *Aparência*) faz a roda percorrê-los.
- **Ctrl+Z** desfaz cada alteração (um lance, um comentário, um símbolo, uma marca, um cabeçalho) e **Ctrl+Y** a
  refaz; uma linha sob a notação diz o que foi feito e como desfazê-lo.

*Figuras na notação* (*Preferências* > *Aparência*) mostra as peças como figuras. Os comentários do assistente
aparecem separados dos seus, em cinza-azulado e em itálico, depois de um balão, ou numa caixa sob o nome dele depois de
um comentário que já estava lá (veja [Comentários do assistente](#comentários-do-assistente)). Quando seus estudos de
teoria comentam a posição mostrada, *Teoria · 3* acima dos lances leva às notas deles na aba Árvore (veja [Estudos de
teoria](#estudos-de-teoria)).

**A partida de um torneio**, em qualquer um dos dois estilos do PGN dela (o do fastchess, `{+0.35/18 1.234s, n=…}`, ou
o estilo ChessBase, `[%eval]`, `[%clk]` e `[%emt]`), seja aberta do arquivo dela, de uma base que a importou ou de um
torneio lido como base, mostra os comentários dos engines condensados: ao lado de cada lance, pequenos e em cinza, a
avaliação que o engine dele deu (para as brancas, como a barra e a curva) e a profundidade, *+1.44/22*, com o fim do
livro marcado. Passar o mouse sobre um lance diz o resto: o engine e o lado dele, a avaliação também do lado dele, a
profundidade e a profundidade seletiva, o tempo e quando ele se decidiu pelo lance, os nós e a velocidade, os acessos
às tablebases, as chances de vitória, empate e derrota, e a linha que ele esperava depois, escrita em lances. O botão
direito no lance mostra essa linha no tabuleiro, a transforma numa variante a partir de onde a partida a deixou (Ctrl+Z
a remove), ou copia o comentário do engine como está. A linha sob os lances escolhe o que aparece ao lado deles: a
avaliação e a profundidade, também o tempo, ou nada (também no Ctrl+K). O PGN não muda: Ctrl+S e *Copiar PGN* gravam de
volta o comentário de cada engine como foi lido, com todos os campos, desde que os dados do lance sejam os mesmos.

### Um comentário em vários idiomas
<!-- en: a-comment-in-several-languages d057e37d -->

Um comentário pode ser escrito em vários idiomas, para os leitores de cada um (outros programas chamam isso de
comentários multilíngues). Nada é traduzido: cada texto é o que alguém escreveu.

- **Leitura.** A notação mostra o comentário no idioma da interface, senão em inglês, senão no primeiro idioma em que
  ele foi escrito; um texto escrito sem idioma aparece para todos os leitores, antes dele. Pequenas etiquetas depois do
  comentário (*EN FR DE*) nomeiam os idiomas dele, com o mostrado emoldurado: um clique em outra o mostra, para aquele
  comentário, até o RookStudio ser fechado. Passar o mouse sobre uma etiqueta nomeia o idioma dela.
- **Escrita.** Enter no lance abre o comentário como antes, com *+ um idioma* acima do campo dele: o comentário passa a
  ter ali uma aba por idioma, com aquela em que se escreve emoldurada, e um clique em outra vai até ela. **Alt+L** vai
  para a próxima aba; na última, adiciona o inglês quando o comentário não o tem, senão abre a lista de idiomas: os oito
  do programa pelos próprios nomes, e qualquer outro pelo código (`nl`, `pl`, `pt-br`), ↑ ↓ e Enter, Esc de volta ao
  comentário. Quando um segundo idioma entra num comentário escrito sem aba, esse texto recebe o idioma da interface.
  Ctrl+K *Comentar em outro idioma…* abre o comentário do lance mostrado com a lista. Uma aba esvaziada remove o idioma
  dela quando Enter confirma o comentário; se o único idioma que sobra é o da interface, o comentário volta a ser
  simples. Fora do comentário, Alt+L continua sendo *Partidas parecidas com esta*.
- **No PGN** cada idioma é um comentário próprio, aberto pela sua marca:
  `18. Rxf2! {[%lang en] The only move…} {[%lang fr] Le seul coup…} 18... Qxf2`. Outro programa os mostra um após o
  outro; o RookStudio os lê de volta como eram, e escrever o que foi lido não muda nada. Um comentário escrito num só
  idioma sem aba continua sendo um comentário simples.
- **Os comentários do assistente** são marcados com o idioma em que são escritos (francês ou inglês). Corrigido, o
  comentário do assistente passa a ser seu, no mesmo idioma. *Anotar a partida* acrescenta as frases dela a um
  comentário simples como texto simples, e a um comentário em vários idiomas no idioma da interface.
- **Um texto simples ao lado do idioma da interface.** Um comentário vindo de outro lugar pode ter um texto sem marca ao
  lado de um texto no idioma da interface: a aba dele se chama *Sem marca*, e todos os leitores o veem. Quando outro
  idioma é adicionado, ele se junta ao texto da interface, antes dele.
- **Importações.** Uma base CBH ou 2CBH importada mantém os idiomas dos textos dela, cada um no seu; um texto marcado
  como de qualquer idioma continua simples.
- A **busca** numa base e o **Ctrl+F** na partida procuram em todos os idiomas. As notas de teoria da aba Árvore e os
  cartões de treino do repertório mostram o da interface.
- **Exportações.** A página HTML de uma partida mostra o idioma do navegador do leitor, com os outros a um clique nas
  etiquetas deles. O PDF imprime os comentários no idioma da interface, ou em todos eles, cada um depois do seu código:
  *Comentários em* na tela Exportar, mostrado quando a partida tem comentários em vários idiomas. Os arquivos PGN,
  *Copiar PGN* e Ctrl+S mantêm todos os idiomas. Um estudo do Lichess recebe todos os idiomas, um comentário para cada
  um; o Lichess mostra os textos deles sem as marcas.

### Limpar uma partida
<!-- en: cleaning-a-game b53bc027 -->

*Limpar a partida…* (Ctrl+K) mostra uma tela no lugar dos lances: a partida inteira, ou o que vem depois do lance
mostrado, e uma caixa para cada parte com quantas a partida tem: os seus comentários, os do assistente, as variantes,
os símbolos, as setas e casas, as avaliações, os tempos de relógio, as perguntas de treino, as posições críticas, e uma
linha que corta as variantes num comprimento (veja [As ferramentas do anotador](#as-ferramentas-do-anotador)). O que
sai é dito antes que Enter o retire; Ctrl+Z o traz de volta. As caixas guardam a sua última escolha.

As partidas de uma base são limpas da mesma forma: **N** na barra das partidas escolhidas (ou Ctrl+K, *Limpar as
partidas escolhidas…*) mostra a tela no lugar da lista, para as partidas escolhidas, as do filtro ou as da base
inteira. O que elas contêm é contado em segundo plano, e a limpeza também roda em segundo plano, com o progresso e
*Cancelar*; Ctrl+Z a desfaz, e acima de 1.000 partidas uma versão da base é guardada antes (veja [Backups e
versões](#backups-e-versões)). A exportação PGN tem as mesmas partes sob *O que ele mantém*, sem alterar a base.

### As ferramentas do anotador
<!-- en: the-annotators-tools 1f6ff6a1 -->

Partidas longas anotadas têm ferramentas próprias no Tabuleiro de estudo. Cada alteração que elas fazem é desfeita com
Ctrl+Z; recolher não muda nada na partida.

- **Variantes recolhidas.** Cada profundidade de variante tem a sua cor e o seu recuo: azul, verde, violeta, depois azul
  de novo; cada uma começa numa linha própria, e a linha que ela deixa continua embaixo dela. Um clique em **▾** recolhe
  uma variante, em **▸** a expande. Recolhida, ela mostra o seu primeiro lance e o que esconde: *18.Kg1? … (13 lances,
  2 variantes dentro)*. **Alt+V** recolhe ou expande a variante em que você está (nos lances da partida, a primeira
  depois do lance mostrado); **Alt+Shift+V** recolhe todas as variantes menos a linha em que você está. *Recolher
  todas*, *Todas menos esta linha* e *Expandir todas* ficam acima da notação, ao lado de *Variantes*, e no Ctrl+K
  (*Recolher todas as variantes*, *Recolher todas menos esta linha*, *Expandir todas as variantes*). Entrar numa
  variante recolhida (um clique, as setas, Ctrl+G, Ctrl+F) a expande. O que está recolhido fica com a partida enquanto
  o RookStudio está aberto (Ctrl+Tab, as partidas recentes), e nunca é escrito no PGN. Outros programas chamam isso de
  fechar e abrir as variantes.
- **Análises longas cortadas.** *Limpar a partida…* tem mais uma linha: *Variantes cortadas em [6] meios-lances*. Uma
  variante mais longa que isso é cortada depois disso, e as variantes que saem dela depois do corte vão junto; os
  comentários e símbolos dos lances mantidos ficam. A tela conta isso primeiro (*1 linha cortada, 2 lances removidos
  (18.Kg1… termina em 20…Nfxd3+)*), na partida inteira ou depois do lance mostrado, e nas partidas de uma base em
  segundo plano, como as outras partes.
- **Um diagrama.** **Ctrl+D**, ou **⊞** no fim da primeira fileira de símbolos, marca um diagrama após o lance
  mostrado, e o retira de novo. Ele é escrito `$220` no PGN, que o PDF desenha como diagrama. A notação desenha um
  pequeno tabuleiro após o lance, do lado de que o tabuleiro é mostrado, com o lance e as setas dele; um clique nele vai
  ao lance. *Preferências* > *Aparência* > *Notação* > *Diagramas* escolhe quais: os marcados, os marcados e os
  momentos-chave da revisão (os erros e erros graves dela), ou nenhum. Só os diagramas à vista são desenhados.
- **Um lance nulo.** **Alt+0** (ou Ctrl+K *Jogar um lance nulo*, ou `--` digitado no campo de lance) deixa o lado que
  tem a vez passar, para que o outro lado jogue duas vezes e mostre a sua ameaça. Ele aparece como **—** na notação e é
  escrito `--` no PGN, como outros programas o leem (`Z0` também é lido). Ele é recusado em xeque: o lado que tem a vez
  precisa responder ao xeque primeiro.
- **A partida começa aqui.** O botão direito num lance da partida: *A partida começa aqui* retira os lances antes dele
  e o próprio lance; a posição depois dele vira o início da partida (as tags SetUp e FEN), o comentário do lance vira o
  primeiro da partida, e as setas dele, as da posição inicial. As variantes que deixavam a partida antes dele saem, e os
  lances seguintes mantêm as suas notas. Só nos lances da partida, não dentro de uma variante.
- **Os lances de uma variante na partida.** O botão direito numa variante: *Inserir os lances dela na partida*
  (*Inserir os lances dela na linha que ela deixa* para uma variante dentro de outra) põe os lances dela antes dos da
  linha que ela deixa, que são jogados de novo depois deles. Um lance que não cabe mais fica em espera em laranja com os
  que vêm depois dele, e o painel de reparo oferece o que mais provavelmente se pretendia (veja [Uma planilha digitada,
  e as partidas de um evento](#uma-planilha-digitada-e-as-partidas-de-um-evento)); uma linha sob a notação diz quantos
  lances entraram e quantos estão em espera. As variantes da própria variante acompanham os lances dela. *Promover a
  variante* continua ali quando os lances que ela substitui devem ficar, como variante.
- **Ortografia.** Enquanto um comentário é escrito, as palavras que o dicionário do idioma dele não conhece são
  sublinhadas com uma onda vermelha: o idioma da aba em que você escreve (veja [Um comentário em vários
  idiomas](#um-comentário-em-vários-idiomas)), o da interface para um comentário simples. Lances e os seus números,
  casas, números, símbolos, endereços web, comandos `[%…]`, palavras em maiúsculas e os nomes dos jogadores nunca são
  sublinhados. O botão direito numa palavra sublinhada oferece as palavras mais próximas (um clique põe uma no lugar
  dela), *Adicionar ao dicionário* (guardada no seu perfil, para esse idioma) e *Ignorar aqui* (até o RookStudio ser
  fechado). Cada idioma tem um dicionário livre de cerca de 1 MB (russo e português mais), baixado só quando você pede:
  na primeira vez que você escreve num idioma sem dicionário, uma linha sob o campo o oferece, e um clique mostra a
  licença e o tamanho dele antes de *Baixar*. Inglês, francês, alemão, espanhol, italiano, português (Brasil) e russo
  têm um; o chinês, que não é escrito em palavras separadas por espaços, não tem. *Preferências* > *Aparência* >
  *Ortografia* lista os dicionários, com um botão para baixar ou remover cada um.

### Mesclar e comparar partidas
<!-- en: merging-and-comparing-games cb42492c -->

Outras partidas da mesma abertura, ou duas cópias anotadas de uma partida, podem ser postas na partida do Tabuleiro de
estudo, ou lidas ao lado dela.

**Mesclar.** Ctrl+K *Mesclar uma partida…* mostra uma tela no lugar dos lances, *Mesclar partidas nesta*: as partidas
recentes (as do Ctrl+Tab) e a área de transferência, quando ela contém o PGN de uma ou várias partidas, para escolher
com ↑ ↓. Na lista da página Bases, escolha partidas e use Ctrl+K *Mesclar na partida do Tabuleiro*; quando o Tabuleiro
não tem partida, a primeira escolhida abre ali e as outras são mescladas nela. O que é adicionado aparece em azul numa
pré-visualização da notação, com um resumo embaixo: *3 partidas: 2 novas variantes e 1 subvariante, 129 lances
adicionados*, e o que aconteceu com cada partida. **Enter** mescla, **Esc** volta. Ctrl+Z desfaz tudo de uma vez, e a
partida só é gravada na base dela com Ctrl+S, como sempre.

- **Cada partida vira uma variante onde deixa a linha**, inteira, com os jogadores, o ano e o resultado num comentário
  no fim: *(6.Be2 cxd4 7.cxd4 Nh6 … 15.Na4 Qa5 Sorel – Vidal, 2019, ½-½)*. Os comentários, símbolos e setas dela
  nesses lances são mantidos, e as variantes dela que partem deles, como subvariantes. Marque *cada variante cortada 10
  meios-lances após o desvio* para manter só os dez primeiros meios-lances depois que ela deixa a linha, com *…* antes
  dos jogadores; a caixa diz quantos lances isso adiciona.
- **Uma partida que segue uma variante e a deixa** vira uma subvariante dessa variante: as partidas que já estão na
  árvore contam, inclusive as mescladas antes dela, e uma partida vai para onde deixa a linha mais profunda que seguiu.
- **Uma partida que nunca deixa a linha** não adiciona nada, e o resumo diz isso. Uma que segue uma linha até o fim e
  continua é adicionada depois do último lance dessa linha.
- **As partidas são seguidas pelos lances, não pelas posições.** Uma partida que chega a uma posição da linha por outra
  ordem de lances (uma transposição) é mesclada onde os lances dela deixam a linha.
- **Uma partida que começa de outra posição** não é mesclada, e o resumo diz isso.

**Duas cópias de uma partida.** Uma partida com os mesmos lances (ou os primeiros lances da outra), ou com os mesmos
jogadores e a mesma data e cujos lances só diferem perto do fim, é uma cópia: as notas das duas são mantidas nos lances
que elas compartilham. Símbolos, setas e casas são unidos, sem repetir o mesmo. Um comentário que só uma cópia tem é
mantido como está; dois comentários diferentes num lance ficam um após o outro, o segundo depois do nome do anotador
dele (*Planejando b4. Moreau: Preparando b4.*); um comentário idêntico é mantido uma vez. Um comentário em vários
idiomas segue a mesma regra em cada idioma (veja [Um comentário em vários idiomas](#um-comentário-em-vários-idiomas)).
O anotador é o cabeçalho Annotator da cópia, senão a base e o número dela, senão *Cópia 2*. As variantes da cópia são
mescladas onde se ramificam, e um final diferente vira uma variante. Os cabeçalhos da partida continuam sendo os dela.

Mais de 50 partidas são lidas e mescladas em segundo plano, com o progresso; Esc cancela. Outros programas chamam isso
de mesclar ou juntar partidas.

**Comparar.** Ctrl+K *Comparar com…* oferece as partidas recentes, a partida escolhida na lista da página Bases e a da
área de transferência; na lista da página Bases, Ctrl+K *Comparar com a partida do Tabuleiro* pega a escolhida. A aba
Lances mostra então as duas partidas lado a lado, alinhadas lance a lance: os números dos lances, A (a partida do
Tabuleiro) e B. Os lances em que as posições diferem ficam em laranja. Uma faixa diz onde elas se separam: *Elas se
separam em 11.Bh3 (A) / 11.h5 (B), e não se encontram mais. B joga Bh3 1 lance depois.* Quando B chega a uma posição
posterior de A por outra ordem de lances, ela diz onde elas se encontram de novo. Passar o mouse sobre um lance mostra
o comentário e os símbolos dele.

O Tabuleiro continua mostrando A, uma partida de cada vez. Um clique num lance de B mostra a posição de B, com *B* na
linha acima do tabuleiro e A inalterada; um clique no tabuleiro ou Esc devolve A. ← → percorrem a coluna escolhida;
**F3** vai à próxima diferença (onde elas se separam, onde uma continua sozinha, um lance em que uma tem notas que a
outra não tem), **Shift+F3** à anterior. A análise continua na posição de A: *Trocar A e B* faz de B a partida do
Tabuleiro, e A vai para as partidas recentes. *Pegar B aqui como variante* adiciona os lances de B a partir de onde ela
deixa A como uma variante de A, como uma mesclagem faria. Para duas cópias, a faixa diz o que cada uma tem que a outra
não tem (*Os mesmos lances: B tem 4 comentários, 2 variantes e 3 símbolos que A não tem*), um ponto azul marca esses
lances, e *Mesclar* une as notas de B às de A. *Fechar* ou Esc encerra a comparação. Outros programas chamam isso de
comparar partidas.

Nem a mesclagem nem a comparação são possíveis durante a sua própria partida no Lichess: cada uma espera o fim dela.

### Uma planilha digitada, e as partidas de um evento
<!-- en: a-score-sheet-typed-and-an-events-games 6343c533 -->

Uma partida copiada de uma planilha de papel é digitada lance após lance no campo de lance (uma letra ou um algarismo
o abre, Enter joga o lance). Uma planilha tem os seus deslizes, e um lance que não pode ser jogado não interrompe mais
a digitação:

- **Um lance mantido como escrito.** Quando o campo de lance diz *Não é um lance legal aqui*, **Tab** mantém o lance
  como está escrito, no fim de uma linha, e a planilha continua. Ele fica em espera em laranja depois do último lance
  da linha, emoldurado, com todos os lances digitados depois dele: quando um lance está em espera, os que vêm depois
  dele também ficam, até ele ser reparado. Uma linha sob a notação diz quantos estão em espera. Nada se perde: eles são
  salvos com a partida (Ctrl+S, e no PGN dela como um comando `[%rs pending "…"]` depois do último lance da linha, lido
  de volta como era), guardados entre as partidas recentes (Ctrl+Tab) e em cada desfazer.
- **O painel de reparo**, sob o campo de lance, diz por que o primeiro lance em espera não pode ser jogado (*14.Nd3 não
  pode ser jogado: não há cavalo que vá a d3*, uma peça cravada, um xeque a responder, duas peças que vão para lá, um
  sinal de captura sem nada a capturar…) e oferece os lances mais provavelmente pretendidos: uma letra mal lida (*a
  letra B lida como N*), uma casa mal lida (*a casa d2 lida como d3*), o sinal de captura escrito ou esquecido, outra
  peça do mesmo tipo, o lance trocado com o seguinte do mesmo lado, ou um par de lances esquecido antes dele. Cada um
  diz até onde os lances em espera seguem então: *todos os 46, até 37.c7* ou *11 lances, parando em 20.Qh5*, com uma
  barra. Eles são ordenados por essa contagem; com a mesma contagem, vem primeiro a linha que custa menos logo depois do
  reparo (o material dois meios-lances depois: um lance que entrega a dama por nada vem depois), depois uma letra ou uma
  casa antes do sinal de captura, outra peça ou uma troca, e um par por último. Um par só é oferecido quando deixa a
  planilha seguir pelo menos tão longe quanto o melhor dos outros, para no máximo os três lances do outro lado que a
  deixam seguir mais longe. O lance escolhido aparece como uma seta no tabuleiro, e o mouse sobre um candidato mostra
  os lances dele.
- **As teclas dele**: **Enter** aceita o lance escolhido (um campo de lance vazio também o aceita), **1** a **4**
  escolhem, *Corrigir à mão* põe o primeiro lance em espera no campo de lance para ser escrito como deveria ser,
  **Esc** deixa os lances em espera para depois (*Reparar* ou Ctrl+K *Reparar os lances em espera* traz o painel de
  volta), **Ctrl+Z** desfaz um reparo. Depois de um reparo, os lances em espera são jogados de novo: os que podem ser
  jogados viram lances, e se outro não puder ser jogado o painel aparece de novo para ele.
- **Um par esquecido.** Quando só um lance do outro lado permite jogar o lance em espera, o painel diz isso: *21…Qh4 é
  o único lance depois do qual Qxh4 chega tão longe*. Quando os lances esquecidos são jogados no tabuleiro antes dele,
  os lances em espera são jogados na hora. Os lances do lado que tem a vez que cabem antes dele são ordenados pelo seu
  engine de análise (uma busca curta de alguns segundos em segundo plano, nunca durante uma das suas partidas jogadas
  online), senão pelas partidas das árvores das suas bases, senão em ordem alfabética; o primeiro é oferecido, e *Outro
  lance antes dele…* aceita o que a sua planilha tem.
- **Ctrl+V** de uma planilha inteira que para num lance joga os lances até ele; o resto fica em espera em laranja,
  reparado da mesma forma. Abrir um arquivo PGN o lê como antes: uma linha termina no primeiro lance ilegal dela.
- **Um par inserido ou removido.** O botão direito num lance da notação oferece *Inserir dois lances antes…* (o campo
  de lance recebe os dois lances, um de cada lado: `Rf1 Qh4`) e *Remover este lance e a resposta dele*. De um jeito ou
  de outro, o resto da linha é jogado de novo, com os comentários e os tempos mantidos; um lance que não cabe mais fica
  em espera em laranja, com o mesmo painel, e uma variante de um lance que não pode mais ser jogado sai. *Redigitar
  este lance…* (ou um duplo clique num lance) abre o campo de lance nele: outro lance toma o lugar dele e o resto é
  jogado de novo. Ctrl+Z desfaz cada um deles.

**Tempos de relógio.** Um tempo digitado depois do lance, no mesmo campo, é escrito com ele: `Bd3 1:12` é o tempo
restante depois do lance (`[%clk]` no PGN), `Bd3 +3:40` o tempo que ele levou (`[%emt]`). `1:12` é lido como horas e
minutos quando o TimeControl da partida dá uma hora ou mais, ou nenhum, e como minutos e segundos abaixo de uma hora;
`1:12:30` é sempre horas, minutos e segundos, e o tempo gasto é `+m:ss` ou `+h:mm:ss`. Um tempo sozinho (`1:12`) vai
para o lance mostrado. Um tempo que não é um tempo (`1:72`) é apontado no campo, e nada é jogado. Quando a partida tem
tempos, digitados ou lidos, eles aparecem pequenos e em cinza depois de cada lance (não ao lado da avaliação de um
engine de torneio, que diz o próprio tempo), e nas barras dos jogadores como nas partidas jogadas online. `1-0`, `0-1`
ou `1/2` digitado no campo de lance, e Enter, é o resultado da partida.

**As partidas de um evento.** Ctrl+K *Preparar as partidas de um evento…* mostra uma tela no lugar da lista da base
escolhida: o evento, o local dele, a data da primeira rodada e o intervalo entre as rodadas (todas num só dia, todo
dia, toda semana), o controle de tempo como os jogadores o escrevem (`90 min + 30 s`, `90+30`) ou como o PGN faz
(`5400+30`), e os jogadores, um por linha com o Elo deles (`Martin, Paul 1920`; Tab completa um nome a partir dos da
base). Os emparceiramentos são um todos contra todos, pelas tabelas de Berger da FIDE (com um número ímpar de
jogadores, um folga a cada rodada; todas as partidas são criadas de uma vez), ou rodada a rodada, como um suíço: a
rodada 1 sugerida por Elo (a metade de cima contra a metade de baixo) ou na ordem em que os jogadores estão listados (o
primeiro contra o segundo…), com um clique em dois jogadores trocando-os e ⇄ as cores de um tabuleiro; Ctrl+K
*Adicionar uma rodada a …* adiciona a rodada seguinte, sugerida pela pontuação, alterada da mesma forma. A
pré-visualização mostra os tabuleiros de uma rodada e quantas partidas serão criadas. **Enter** as cria, vazias, cada
uma com os seus cabeçalhos: Event, Site, a Date da rodada dela, Round, Board, White, Black, os Elos deles, TimeControl e
Result `*`, numa só gravação na base; **Ctrl+Z** as desfaz enquanto nenhuma tiver lances; **Esc** sai da tela.

Ctrl+K *Digitar a próxima partida de …* abre no Tabuleiro a primeira partida sem lances. Uma faixa acima da notação diz
onde ela está: *Campeonato do clube 2024 · rodada 3, tabuleiro 2 · Garcia – Martin · 9 de 28 digitadas*.
**Ctrl+Enter** (*Salvar e próxima*) salva a partida na base e abre a próxima sem lances, na ordem de rodada e
tabuleiro; **Ctrl+←** e **Ctrl+→** vão à partida anterior e à seguinte. *Rodadas* expande a grade de rodadas e
tabuleiros sob a faixa: em cinza uma partida digitada, destacada a que está no Tabuleiro, normal uma a digitar; um
clique a abre.

### Setas e casas
<!-- en: arrows-and-squares a46e6347 -->

O botão direito desenha no Tabuleiro de estudo: um clique colore uma casa, arrastar de uma casa para outra desenha uma
seta, e o mesmo de novo a retira. Verde por padrão, vermelho com Shift, azul com Alt, amarelo com os dois. Um clique
com o botão esquerdo numa casa vazia apaga as marcas do lance. As marcas pertencem ao lance mostrado e são salvas com a partida (como
`[%cal]` e `[%csl]` no PGN). No tabuleiro 3D, o botão direito desenha no tabuleiro e gira a câmera fora dele; o botão
do meio também a gira.

### Sobreposições: o que ataca e defende
<!-- en: overlays-what-attacks-and-defends e519e88e -->

Alt+O abre uma barra de sobreposições acima do Tabuleiro de estudo; cada uma é um botão e um algarismo, de 1 a 8,
enquanto a barra está aberta, e várias podem estar ligadas ao mesmo tempo:

1. *Atacadas*: as peças que um adversário ataca, laranja quando defendidas, vermelho quando penduradas (indefesas, ou
   atacadas por uma peça de menor valor);
2. *Indefesas*: as peças que nada do seu lado defende, atacadas ou não, um disco cinza no canto delas;
3. *Controle*: cada casa na cor do lado que a controla, azul para as Brancas e laranja para as Pretas, mais forte
   quanto mais ele a controla;
4. *Mobilidade*: quantos lances cada peça tem, no canto dela;
5. *Casas fracas*: os buracos à frente de cada campo, casas que nenhum dos seus peões pode mais defender;
6. *Peões*: os peões isolados, dobrados e passados;
7. *Trajeto*: as casas em que a peça sob o mouse esteve na partida, desde onde ela começou;
8. *Peça pegada*: uma peça pegada, cada casa para onde ela pode ir colorida pela análise em andamento, verde boa,
   amarelo jogável, vermelho ruim (os lances das linhas da análise; nada sem uma análise).

As sobreposições ligadas ficam guardadas na visão. Durante uma partida jogada online, a barra fica cinza e nada é
desenhado (jogo limpo); durante uma partida contra um engine ou um exercício, o veredicto da peça pegada fica
desligado. Cada uma também está no Ctrl+K.

### Um tabuleiro livre, Chess960, espelho e cores
<!-- en: a-free-board-chess960-mirror-and-colours 4b6ba736 -->

O editor de posição (*Editar a posição*) tem, numa visão para estudo:

- *Transformar*: *Espelhar da esquerda para a direita* (a coluna a vira a coluna h), *De cima para baixo, cores
  trocadas* (a mesma posição vista do outro lado, com o lado que tem a vez junto) e *Cores trocadas* (cada peça muda
  de cor onde está). O roque e o en passant acompanham, ou são retirados quando não cabem mais, e o editor avisa;
- *Chess960*: uma posição inicial pelo seu número, de 0 a 959 (518 é a posição habitual), com *Colocar*, ou *Ao
  acaso*; o roque passa então a ser como no Chess960;
- *Tabuleiro livre*: *Pronto* leva então a disposição como está, mesmo uma que não pode ocorrer (*Manter como
  diagrama*), para a página Tabuleiro.

Num tabuleiro livre (Ctrl+K *Tabuleiro livre* abre um na posição mostrada), as peças são movidas à mão sem vez nem
regras: um clique pega uma e outro a solta, tomando o que estiver ali; uma peça arrastada para fora do tabuleiro, ou
clicada com o botão direito, sai. Nada é escrito na notação, que mantém a partida. *Copiar o diagrama* (Ctrl+Shift+C)
põe a disposição na área de transferência como imagem; *Editar a posição* a leva de volta ao editor; *Jogar a partir
desta posição* começa uma partida a partir dela assim que ela pode ocorrer (senão, a verificação do editor diz por
quê); *Voltar à partida* sai dele. *Espelhar*, *De cima para baixo*, *Cores trocadas* e *Posição inicial Chess960 ao
acaso* também estão no Ctrl+K.

### Reproduzir uma partida automaticamente
<!-- en: replaying-a-game-by-itself 6418a088 -->

No Tabuleiro de estudo, Espaço ou o botão de reprodução ao lado dos botões de navegação reproduz a partida a partir do
lance mostrado, um lance a cada 1, 2, 4 ou 8 segundos (escolhido ao lado do botão, e guardado); um lance comentado
fica o dobro do tempo. Esc, uma tecla de lance ou um clique no tabuleiro a para, e ela para no fim da linha. Enquanto
um vídeo ou uma aula está ao lado da partida, Espaço reproduz e pausa esse vídeo ou essa aula em vez disso (veja [Um
vídeo ao lado da partida](#um-vídeo-ao-lado-da-partida)).

As partidas da lista de uma base são reproduzidas uma após a outra como uma apresentação: na lista, Ctrl+K
*Reproduzir estas partidas como apresentação* pega as partidas escolhidas, senão a lista como está filtrada. O
tabuleiro ocupa a página, com os jogadores acima e abaixo dele, o lance e o lugar da partida na lista; não há nada
para clicar. Espaço pausa, a seta para a direita vai para a próxima partida, Esc encerra a apresentação; depois da
última partida ela recomeça, a menos que Ctrl+K *A apresentação: parar após a última partida* tenha sido escolhido.
Nenhuma das duas começa durante uma partida jogada online ou contra um engine.

### Um vídeo ao lado da partida
<!-- en: a-video-beside-the-game 170d4ac4 -->

Um vídeo feito em outro lugar (uma aula filmada no clube, uma transmissão, um comentário gravado com outro programa)
pode ser anexado à partida do Tabuleiro de estudo e reproduzido ao lado dela, em sincronia com os lances.

**Anexar.** Ctrl+K *Anexar um vídeo…*, ou *Anexar um vídeo…* no menu de um lance (clique direito na notação), abre o
diálogo de arquivos do sistema. O RookStudio reproduz arquivos MP4, MOV, MKV, WebM e Ogg cuja imagem está em H.264,
HEVC, VP8, VP9 ou AV1 e cujo som está em AAC, MP3, Opus, Vorbis ou FLAC; outro arquivo é recusado, com o formato em
que está. Um cartão na página mostra então o nome, o tamanho e a duração dele, e duas escolhas:

- *Copiá-lo ao lado da base* (o padrão): a pasta de mídia da partida guarda uma cópia própria, que se move com a base.
  Um arquivo grande é copiado em segundo plano, com o progresso; Esc para a cópia.
- *Deixá-lo onde está*: nada é copiado, e a partida aponta para o arquivo onde ele está. Se o arquivo for movido ou
  apagado, o painel de vídeo diz isso e oferece *Encontrar…*.

Enter o anexa, Esc cancela. A partida passa a ter um cabeçalho `[Media "…"]`, que outros programas ignoram; Ctrl+S o
salva com a partida, como qualquer alteração.

**Onde ele fica.** Ao lado da base, numa pasta própria: *Club 2024.fcgdb.media/k3v9x2qd/* (as letras são as da
partida, escolhidas uma vez). Uma partida de um arquivo PGN guarda a mídia ao lado do arquivo (*games.pgn.media/…*).
Uma partida ainda não salva em lugar nenhum a guarda no seu perfil até ser salva numa base, para onde a mídia vai; um
arquivo PGN em que ela é salva recebe uma cópia ao lado dele. A pasta contém o vídeo (quando copiado) e `media.json`,
que diz onde o vídeo está e quando cada lance é alcançado.

**Assistir.** O vídeo fica acima das abas da coluna, na largura da coluna, não mais alto que cerca de 40 % da janela,
e mais baixo quando os lances precisam do espaço: sob ele a notação mantém cerca de oito linhas de lances, um quarto
da janela numa janela maior. Quando o vídeo ficaria menor que 120 pixels, as barras de símbolos da aba Lances e o
parágrafo de teclas dela dão lugar aos lances: *Símbolos ▸* traz as barras de volta, e as teclas estão na dica de
*(?)* ao lado, e no F1. Numa janela pequena demais até para isso, o vídeo se recolhe sozinho até o título, enquanto o
som e o acompanhamento do tabuleiro continuam; a seta dele o mostra a 120 pixels mesmo assim. A seta à esquerda dele o
recolhe (o som continua) e × o fecha (Ctrl+K *Mostrar o vídeo* o abre de novo). O tabuleiro fica onde está: uma
partida de cada vez. Sob o tabuleiro:

- *−10 s*, *▶ 06:40 / 18:05* (reproduzir ou pausar), *+10 s*, e *1× · 1.5×*: a 1.5× a voz mantém o tom;
- a linha do tempo: um clique ou um arrasto vai até lá; um traço marca cada lance sincronizado com ela.

<kbd>Espaço</kbd> reproduz e pausa enquanto o vídeo está ali (no resto do tempo, reproduz a partida automaticamente),
<kbd>Shift</kbd>+<kbd>←</kbd> e <kbd>Shift</kbd>+<kbd>→</kbd> vão dez segundos para trás e para a frente; essas
teclas podem ser alteradas (veja [Suas teclas, e as configurações de volta ao
padrão](#suas-teclas-e-as-configurações-de-volta-ao-padrão)). O vídeo pausa quando você sai do Tabuleiro.

**Sincronizar com os lances.** Ligue *Sincronizar com os lances* acima do vídeo, e reproduza-o: quando um lance é
alcançado no vídeo, clique nele na notação, ou pressione <kbd>→</kbd> para ir ao próximo lance. O lance é marcado no
tempo do vídeo: *▶ 6:40* em azul, pequeno, antes dele. Um clique direito na marca, ou no lance, oferece *Remover o
tempo dele*. Desligue *Sincronizar com os lances* para assistir.

**Reproduzir.** Com a sincronização desligada e o vídeo rodando, o tabuleiro vai ao último lance marcado cujo tempo já
passou, e a notação o mostra. Um clique num lance marcado, ou no *▶ 6:40* dele, vai ao momento dele no vídeo; um lance
sem marca não faz nada com o vídeo. Uma marca fica no lance dela, seja o que for adicionado, apagado ou comentado em
outro lugar da partida; ela só se perde quando um lance que leva até ela é alterado.

**Cópias e exclusões.** Uma partida salva como cópia em outra base (Ctrl+Shift+S), ou copiada para lá a partir da
página Bases, leva junto uma cópia da pasta de mídia dela: as duas partidas não compartilham nada. Uma cópia na mesma
base recebe uma pasta própria. Excluir uma partida deixa a pasta de mídia dela ao lado da base, mesmo depois que a
base é compactada: apague a pasta você mesmo quando não a quiser mais.

**A página da partida.** *Exportar…*, *Página HTML*: uma partida com vídeo é salva como uma pasta, `index.html` e o
vídeo ao lado (copiado para dentro, mesmo quando estava vinculado). No navegador, o tabuleiro acompanha o vídeo como
no RookStudio, e um clique num lance marcado vai ao momento dele; Espaço reproduz e pausa. Uma partida sem vídeo
continua sendo um só arquivo. O PDF imprime a partida, sem o vídeo.

Durante a sua própria partida no Lichess o painel de vídeo fica fechado. Outros programas chamam isso de anexar mídia
a uma partida, ou de sincronização de vídeo.

### Uma aula gravada no tabuleiro
<!-- en: a-lesson-recorded-on-the-board f8c28c33 -->

Um treinador explica uma partida em voz alta. No Tabuleiro de estudo, o RookStudio grava a voz e o tabuleiro juntos:
os lances jogados, as setas e casas desenhadas, e as idas e vindas pela partida, cada um no seu momento. Na
reprodução, o tabuleiro acompanha a voz, e um clique num lance vai ao momento em que ele foi mostrado. Nada sai do
computador.

**O microfone.** *Preferências* > *Aparência* > *Microfone*, sob os sons: o padrão do sistema, ou um microfone pelo
nome (↻ procura um que acabou de ser conectado). *Testar o microfone* mostra o nível dele enquanto você fala; nada é
gravado, e o teste para quando você sai da página. No macOS o sistema pergunta uma vez se o RookStudio pode usar o
microfone; no Windows, um microfone bloqueado para os aplicativos da área de trabalho é liberado em *Configurações ›
Privacidade e segurança › Microfone* do Windows. Se o microfone não puder ser encontrado ou aberto, Ctrl+R mostra um
cartão que diz qual e onde ele é escolhido, e *Abrir a configuração Microfone* vai até lá.

**Gravar.** <kbd>Ctrl</kbd>+<kbd>R</kbd> no Tabuleiro começa. Sob o tabuleiro, a barra de gravação: um ponto vermelho
enquanto o microfone escuta, *Gravando 04:12*, o capítulo (*capítulo 2 · O plano das pretas*), o nome do microfone e
o nível dele. Enquanto isso, numa partida que já tem um vídeo ou uma aula, o painel acima das abas da coluna lista os
capítulos da aula até ali; o vídeo espera o fim da gravação. Depois explique, e use o tabuleiro como sempre:

- os lances que você joga entram na partida onde você os joga, como variantes quando a deixam;
- as setas e casas que você desenha (botão direito: Shift vermelho, Alt azul, os dois amarelo) são gravadas à medida
  que você as desenha;
- as idas e vindas (as setas, um clique num lance) também são gravadas: a reprodução as acompanha.

*Pausar* para a voz e o relógio dela; *Retomar* continua. *Novo capítulo* (<kbd>Alt</kbd>+<kbd>C</kbd> durante a
gravação) começa um capítulo naquele momento: o título dele é digitado no lugar e Enter o mantém; Esc mantém o nome
padrão, *Capítulo 3*, que a barra então mostra sozinho (*capítulo 3*, e *capítulo 2 · O plano das pretas* depois de
nomeado). Você pode escrever comentários enquanto isso; eles são mantidos, não gravados. Desfazer e apagar lances são
recusados durante a gravação, já que reescreveriam o que a aula já disse. <kbd>Ctrl</kbd>+<kbd>R</kbd> de novo (ou
*Parar*) encerra a gravação; o painel então a reproduz, ou mostra de novo o vídeo se mostrava um antes, com a aula a
um clique em *Aula · Vídeo*. Depois dela, <kbd>Ctrl</kbd>+<kbd>Z</kbd> desfaz de uma vez todos os lances que a
gravação adicionou; a voz e o que ela mostrou no tabuleiro ficam, e os momentos que mostram um lance que não está mais
na partida são pulados na reprodução, o que é dito uma vez.

Uma partida tem uma aula. <kbd>Ctrl</kbd>+<kbd>R</kbd> numa partida que já tem uma a continua no fim, num novo
capítulo, e a barra diz isso.

**Onde ela fica.** Na pasta de mídia da partida, ao lado da base dela (veja [Um vídeo ao lado da
partida](#um-vídeo-ao-lado-da-partida)): a voz (Ogg Opus, cerca de 11 MB por hora), e o que ela mostrou no tabuleiro,
momento a momento, com os capítulos, em `media.json`. A partida nomeia a pasta dela no cabeçalho `[Media "…"]`; salve
a partida (Ctrl+S) como para qualquer alteração. A voz e as mudanças no tabuleiro são gravadas à medida que chegam: se
o RookStudio ou o computador parar durante uma gravação, no máximo alguns segundos se perdem, e na próxima vez que a
partida estiver no Tabuleiro um cartão oferece *Uma gravação foi interrompida em 12:40*: *Mantê-la* (os lances dela
voltam para a partida) ou *Removê-la*, com os arquivos que saem nomeados antes.

**Reproduzir.** O painel reproduz a aula com os controles do vídeo: *−10 s*, *▶ 06:40 / 18:05*, *+10 s*, *1× ·
1.5×*, e a linha do tempo, com um traço em cada capítulo. No lugar da imagem, os capítulos: *1 · A Francesa, variante
do avanço (0:00)*, *Capítulo 2 (4:00)* para um que ficou com o nome padrão…, o atual em azul, cada um a um clique. O
tabuleiro acompanha a voz: as posições, as setas e as casas dele como eram. Um clique num lance vai ao primeiro
momento em que a aula o mostrou (a dica dele diz quando); um lance que ela nunca mostrou não faz nada. *▶ 6:40* antes
de um lance marca, com parcimônia, o primeiro lance de cada capítulo e os lances em que a aula fica dez segundos ou
mais na primeira vez que os mostra, onde a voz fala deles. <kbd>Espaço</kbd> reproduz e pausa,
<kbd>Shift</kbd>+<kbd>←</kbd> e <kbd>Shift</kbd>+<kbd>→</kbd> vão dez segundos para trás e para a frente,
<kbd>Alt</kbd>+<kbd>←</kbd> e <kbd>Alt</kbd>+<kbd>→</kbd> vão ao capítulo anterior e ao próximo (também no Ctrl+K). Os
seus próprios gestos no tabuleiro pausam a aula e agem como sempre; ▶ continua de onde ela estava. Uma partida com um
vídeo e uma aula reproduz um de cada vez: *Aula · Vídeo* no título do painel, com um clique no outro para escolhê-lo.

**Remover.** Ctrl+K *Remover a aula…*, ou a mesma linha no menu de um lance: um cartão mostra a duração dela, os
capítulos, quantas mudanças no tabuleiro ela contém, e os arquivos que saem; Enter os remove. Os lances que ela
adicionou ficam na partida, e um vídeo anexado também fica.

**A página da partida.** *Exportar…*, *Página HTML*: uma partida com aula é salva como uma pasta, `index.html`, a voz
e as imagens ao lado. No navegador, a aula é reproduzida como no RookStudio: o tabuleiro acompanha a voz (lances,
setas, casas), os capítulos são listados, um clique num lance vai ao momento dele, Espaço e Shift+setas funcionam. O
PDF imprime a partida e as imagens dela, não a aula.

Não há gravação, nem painel de reprodução, durante a sua própria partida no Lichess. Outros programas chamam isso de
gravação de tela, narração ou comentário em áudio.

### Uma imagem num comentário
<!-- en: a-picture-in-a-comment a019012d -->

Uma foto do salão do torneio, a digitalização de uma planilha, um desenho: um comentário pode mostrar uma imagem sob
ele.

Enquanto você escreve um comentário, <kbd>Ctrl</kbd>+<kbd>L</kbd> abre o cartão de links: escolha *Uma imagem…*,
digite a legenda se quiser (pode ficar vazia), depois *Escolher a imagem…*: o diálogo de arquivos do sistema aceita um
arquivo JPEG ou PNG. O RookStudio o copia para a pasta de mídia da partida (*pictures/*), e o comentário guarda um
comando que o nomeia, `[%rs picture "pictures/round3.jpg" "caption"]`, que outros programas descartam. Enter mantém o
comentário.

A imagem aparece sob o comentário na notação, com cerca de 96 pixels de altura, e a legenda embaixo. Um clique a
amplia sobre a notação; um clique ou Esc traz os lances de volta. Um clique direito oferece *Retirar a imagem do
comentário* (o arquivo dela fica na pasta). Uma imagem cujo arquivo falta mostra o nome dele e *Encontrar…*, que põe
o arquivo que você escolher onde o comentário o espera.

A página da partida (*Exportar…*, *Página HTML*) vira uma pasta com as imagens, e um clique as amplia na página; o PDF
as imprime sob os comentários delas.

### Cabeçalhos
<!-- en: headers 4e8fbaae -->

A linha de título no alto da notação dá os jogadores, o Elo deles, o evento, a rodada, a data e o resultado; um clique
nela, ou Alt+H, expande os cabeçalhos no lugar. Tab vai ao próximo campo e completa um nome a partir dos da base; uma
data que não é uma data é apontada (`YYYY.MM.DD`, com `??` para o que não se sabe); o resultado é escolhido com um
clique; o código ECO é oferecido a partir dos lances (os nomes de aberturas do Lichess) e escrito sozinho ao salvar,
quando falta. Os outros cabeçalhos aparecem como a partida os tem, e mais um pode ser adicionado pelo nome. Cada
campo alterado é uma alteração (Ctrl+Z); Enter recolhe os cabeçalhos, Esc devolve ao campo o valor que ele tinha.

### Salvar uma partida
<!-- en: saving-a-game d955858a -->

Ctrl+S salva a partida onde ela pertence: uma partida aberta de uma base volta para ela, no mesmo número; uma partida
de um arquivo PGN volta para o arquivo, no mesmo lugar (o arquivo é regravado na hora, com as outras partidas como
estão). Qualquer outra partida abre um menu sob *Salvar*, onde Enter escolhe a primeira linha: uma das suas bases (a
da última vez primeiro), um novo arquivo PGN, ou o fim de um arquivo PGN. Ctrl+Shift+S salva uma cópia de qualquer
partida em outro lugar. Uma partida sem jogadores abre primeiro os cabeçalhos dela. A mídia de uma partida (o vídeo, a
aula, as imagens dos comentários) vai com ela, e uma cópia leva uma cópia da mídia: veja [Um vídeo ao lado da
partida](#um-vídeo-ao-lado-da-partida).

Uma base em que outro programa está gravando fica somente leitura nesse meio-tempo: a partida continua alterada aqui
até poder ser salva.

### Posições e partidas para o Lichess
<!-- en: positions-and-games-to-lichess 1fc6bb1d -->

**lichess.org…**, sob o tabuleiro, envia a posição ou a partida ao Lichess; cada ação diz o que envia. *Abrir a
posição em lichess.org* abre nela o tabuleiro de análise do Lichess, no navegador: a posição vai no endereço, nada
mais. *Compartilhar a partida* a importa no Lichess sem conta e copia o endereço dela: quem tiver o endereço vê a
partida, inclusive os nomes dos jogadores. *Pôr a posição em jogo*, com um controle de tempo (de 3+2 a 30+20, ou dias
por lance), cria um desafio aberto a partir da posição: um link para cada lado, para enviar ao seu jogador; uma partida
assim não é ranqueada. *Favoritar a partida no Lichess*, para uma partida que vem de lá, a coloca nos seus favoritos:
envia o id da partida com o seu token, e pede uma vez ao Lichess a permissão para alterar suas preferências. *Para um
estudo do Lichess…* envia a partida para um dos seus estudos ou para um novo (veja [Seus estudos do
Lichess](#seus-estudos-do-lichess)).

Enquanto você joga uma partida no Lichess, nenhuma dessas ações toca a linha dela: uma posição no caminho até a
posição dessa partida, ou a partida que passa por essa posição, não sai da máquina (veja [Jogo limpo](#jogo-limpo)). O
resto continua possível.

### Partidas recentes e a lista
<!-- en: recent-games-and-the-list ba602f73 -->

Ctrl+Tab mostra as partidas recentes, a do tabuleiro primeiro (doze no máximo): Ctrl+Tab de novo desce na lista,
Ctrl+Shift+Tab sobe, e soltar o Ctrl abre a partida escolhida, com a lista, o arquivo, as alterações e o histórico de
desfazer dela. Uma partida com alterações não salvas é mantida como está até você voltar a ela. *Recentes*, na faixa,
também as lista: um clique abre uma, e o botão direito numa partida alterada descarta as alterações dela (Ctrl+Y as
refaz).

Uma partida aberta da lista de uma base guarda o lugar dela na lista: Ctrl+← e Ctrl+→ abrem a partida anterior e a
seguinte da lista, ou do filtro dela, no mesmo lance quando a partida passa pela posição mostrada.

### A aba Árvore
<!-- en: the-tree-tab 33be3133 -->

A aba Árvore dá os lances jogados a partir da posição mostrada: as partidas de cada um, as parcelas de vitórias das
brancas, empates e vitórias das pretas, a pontuação, o Elo médio, a performance do lado a jogar (pela tabela da FIDE)
e o último ano em que o lance foi jogado. As fontes dela são botões acima dos lances:

- **Minhas bases**: suas bases somadas, lance a lance (o botão direito escolhe quais; a parcela de cada uma aparece
  ao passar o cursor sobre as partidas);
- cada base cuja árvore de aberturas está construída, e cada livro Polyglot da biblioteca;
- **Mestres (Lichess)**, **Lichess** (o botão direito escolhe os ritmos e os ratings) e o jogador cujas partidas você
  importou: o explorador de aberturas do Lichess, que precisa de uma conta vinculada (veja [Vincular sua
  conta](#vincular-sua-conta)).

O lance sob o mouse, ou escolhido com ↑ ↓, aparece como uma seta azul no tabuleiro; um clique ou Enter o joga, e `*`
ou a estrela dele o marca no repertório ativo (veja [A página Aberturas](#a-página-aberturas)). Quando a linha da
partida sai da base, a aba diz em que lance, e se esse lance é uma **novidade**, como confirma uma busca por posição
(*Ver a última posição conhecida*). A árvore de uma base é construída após cada importação, e de novo em segundo plano
depois que uma partida é salva nela, com o progresso mostrado e *Cancelar*. As notas dos seus estudos de teoria
acompanham os lances, seja qual for a fonte: uma coluna *Teoria*, e *O que seus estudos dizem* sob os lances (veja
[Estudos de teoria](#estudos-de-teoria)). *Relatório sobre esta posição*, à direita das partidas, abre o relatório de
abertura dela (veja [O relatório de abertura](#o-relatório-de-abertura)); o sino ao lado acompanha a posição (veja
[Nas suas linhas e posições acompanhadas](#nas-suas-linhas-e-posições-acompanhadas)). A abertura da posição, pelos
nomes do Lichess, aparece acima dos lances seja qual for a fonte, e sob o tabuleiro; um clique a mostra no catálogo
(veja [O catálogo de aberturas](#o-catálogo-de-aberturas)).

### Partidas de referência
<!-- en: reference-games 28f65a51 -->

A aba Referências procura as partidas mais fortes da posição nas suas bases, em segundo plano: as mais fortes primeiro
(pelo rating médio dos jogadores), depois as mais recentes; um clique abre uma. No início da abertura, partidas demais
chegam à posição para procurar as mais fortes: a aba Árvore diz mais. *Todas as partidas da posição em “…”* as lista
na base. Para escrevê-las na partida, veja [Uma partida anotada com partidas
anteriores](#uma-partida-anotada-com-partidas-anteriores).

### A aba Finais
<!-- en: the-endgames-tab 330bcfca -->

A sexta aba do Tabuleiro de estudo, Alt+6, diz o que as tablebases dizem da posição mostrada, quando restam sete peças
ou menos, ou oito com um peão de cada lado na mesma coluna (as tablebases op1 do Lichess); esmaecida além disso, ela
diz isso quando escolhida. No alto, o veredicto (*Brancas vencem*, *Empate*, *Ganho para as Brancas, mas empate pela
regra dos 50 lances*), de onde ele vem e a que distância está o fim: os lances até o mate até seis peças (DTM, como
outros programas o chamam), com sete os lances até uma captura ou um lance de peão (DTZ), com oito os lances até a
próxima captura, promoção ou mate (DTC). Depois os lances, agrupados pelo resultado que deixam ao lado que os joga, os
melhores primeiro: *Manter a vitória*, *Manter o empate*, *Desperdiçar a vitória: um empate*, *Perder*… Um lance que
estraga o resultado é dito com o porquê: a resposta que o refuta e o que as tablebases dizem então (*→ 52…Rxh7 ·
Pretas vencem: mate em 19 lances*). Um lance sob o mouse mostra a linha principal dele no tabuleiro; um clique o joga,
como variante quando a partida seguiu outro caminho, como no tabuleiro. Quando a partida continua a partir da posição,
o assistente diz o que o lance dela fez, instruído pelas tablebases, nas palavras e nas letras dele, em inglês ou em
francês (*52.Rxh7 loses: after 52…Kxh7, the tables give Black mate in 19 moves. 52.g5 kept the theoretical draw
(7-piece tables).*), escrito só a partir dos veredictos delas: ele só diz isso quando elas o dizem.

As suas tablebases no disco respondem primeiro (Syzygy, as que a adjudicação dos torneios e os finais da página Treino
usam: o veredicto delas e os lances até uma captura ou um lance de peão, sem distância até o mate); as do Lichess
respondem pelas posições que faltam a elas, uma vez autorizadas. Na primeira vez, a aba pergunta: para esta posição,
sempre, ou agora não (*Sempre* pode ser alterado na página Lichess, em *Online para a análise*). Só o FEN da posição
vai para tablebase.lichess.ovh, sem conta, um pedido de cada vez: a posição que você olha, e as linhas principais dos
lances dela, primeiro as dos que estragam o resultado e as dos outros quando ficam sob o mouse. Cada resposta é guardada
no seu perfil e nunca pedida de novo. A aba Análise mantém o veredicto e a distância dele, com um link para esta aba. A
aba fica bloqueada enquanto uma das suas partidas é jogada no Lichess, como a aba Análise, e oculta durante uma partida
contra um engine até o fim dela.

### Mais sobre o explorador
<!-- en: the-explorer-more 1471aca0 -->

Com as fontes do Lichess na aba Árvore, **as partidas que o explorador cita** aparecem sob os lances: as partidas de
mestres que chegam à posição (*Partidas de mestres*), ou as partidas fortes jogadas no Lichess; um clique pede a
partida ao Lichess e a abre no tabuleiro, na posição que a árvore mostrava.

Com a fonte *Lichess* (todos os jogadores dele), *Cada lance mês a mês* pergunta ao Lichess, para cada lance listado,
quantas partidas o jogaram mês a mês: uma linha dos dois últimos anos dele na coluna *Por mês*, verde quando ele é
mais jogado ultimamente, vermelha quando é menos; sob o mouse, as partidas dele nos últimos seis meses contra os seis
anteriores. O resumo diz o mesmo da posição. Isso custa um pedido por lance, então fica desligado até ser pedido; o
explorador dos mestres não tem meses.

### O relatório de abertura
<!-- en: the-opening-report afcea637 -->

O **relatório de abertura** de uma posição reúne o que as suas bases sabem dela. Ele abre a partir de *Relatório sobre
esta posição* da aba Árvore, de uma linha da página Aberturas (o botão direito numa lacuna: *Relatório de abertura*),
do catálogo (*O relatório de abertura dela*) e de Ctrl+K, *Relatório de abertura*; ele aparece no lugar da página
Tabuleiro, e Esc volta à posição. Ele é refeito a cada vez que abre, em segundo plano com baixa prioridade, seção por
seção com o progresso e *Cancelar*: uma fração de segundo para a maioria das posições, cerca de um segundo para uma de
milhões de partidas.

No alto: a posição, a abertura dela (as aberturas nomeadas do Lichess) e os lances que levam até lá; depois as fontes,
as da aba Árvore: as suas bases cuja árvore de aberturas está construída (as que *Minhas bases* soma), com as partidas
delas; **Mestres (Lichess)** e **Lichess** com as velocidades e os ratings da aba Árvore, marcados quando a aba Árvore
os mostra, ou com um clique (eles pedem a posição ao explorador do Lichess, como faz a aba Árvore, e precisam de uma
conta vinculada); e de onde vêm as avaliações. *Para o repertório* adiciona a primeira linha principal ao repertório
ativo (Ctrl+Z a retira); *Imprimir…* faz do relatório um PDF, com o resumo marcado como do assistente, e *Página HTML*
uma página própria cujas linhas principais se reproduzem num tabuleiro (veja [Exportar e
imprimir](#exportar-e-imprimir)). Seguem-se seis seções (Ctrl+Page Down e Ctrl+Page Up passam de uma à outra):

- **Linhas**: os lances jogados a partir da posição com os números da aba Árvore (partidas, vitórias das Brancas,
  empates e vitórias das Pretas, pontuação, Elo médio, performance, último ano) e uma avaliação: a do Lichess, guardada
  offline (veja [Avaliações do Lichess, offline](#avaliações-do-lichess-offline)), senão a do engine da análise (um
  milhão de nós numa só thread, para os cinco primeiros lances que não têm uma); a fonte e a profundidade dela sob o
  cursor. Um clique, ou ↑ ↓ e Enter, joga o lance na página Tabuleiro. Depois as **linhas principais**: as
  continuações mais jogadas, enquanto mantêm um quinto das partidas do primeiro lance delas, com as partidas que chegam
  ao fim delas e a pontuação das Brancas; um clique mostra uma delas na página Tabuleiro;
- **Planos e estruturas**: as estruturas de peões no lance 20 (dez lances adiante para uma posição posterior) nas
  partidas da posição, como os fatos do assistente as nomeiam, *já no tabuleiro* quando a posição já tem uma; e o que
  os jogadores fazem nos quinze lances seguintes: os avanços de peões (um, ou dois seguidos: *b4 e depois b5*) e as
  rotas das peças (como a busca por Manobra segue uma peça) jogados em um décimo das partidas ou mais, três para cada
  lado, com a porcentagem e a pontuação das Brancas. Um plano que os fatos do assistente conhecem tem nome (*O ataque da
  minoria: b4 e depois b5*). São frequências, não conselhos; elas precisam de 50 partidas, e uma posição de mais de
  20.000 partidas é contada numa amostra uniforme delas. Um clique mostra essas partidas na lista;
- **Partidas-chave**: a mais forte (o rating médio mais alto dos jogadores), a mais recente com 2500 ou mais em média,
  e a primeira partida de uma novidade repetida desde então, cada uma com o porquê e o plano que ela joga; *Abrir* a
  mostra na página Tabuleiro na posição (*Voltar ao relatório* retorna);
- **Novidades**: ao longo das linhas principais, os lances jogados pela primeira vez nos últimos cinco anos das suas
  bases e repetidos desde então, com o primeiro ano, quantas vezes foram repetidos e a pontuação deles; e a sua própria
  partida que deixou as suas bases ali (os seus nomes são os de *Preferências › Seus nomes*). O primeiro ano de um
  lance vem das árvores, que contêm todas as partidas que chegam à posição dele nos seus primeiros 60 meios-lances; a
  sua partida é confirmada por uma busca da posição, como a aba Árvore confirma uma novidade;
- **Caráter**: que tipo de partidas a posição dá, em números das partidas dela (veja [O caráter de uma
  abertura](#o-caráter-de-uma-abertura));
- **Resumo**: o resumo do relatório pelo assistente, escrito pelo modelo dele só a partir dos números e dos fatos do
  relatório (veja [O resumo do relatório](#o-resumo-do-relatório)).

Uma posição a que chegam menos de 50 partidas dá os lances e as partidas dela, sem planos nem estruturas (*Adicionar os
jogadores do Lichess como fonte*). Sem uma base cuja árvore cubra as partidas dela, o relatório é feito com os mestres
do Lichess, com *Reconstruir a árvore de …* e *Importar uma base*. Offline, as suas bases e as avaliações guardadas
offline respondem, e as fontes do Lichess mostram os últimos números que o relatório guardou para a posição, datados.
Sem engine nem avaliações do Lichess guardadas offline, as avaliações ficam vazias e o resumo não diz nada delas
(*Baixar o Gaia…*). Enquanto uma das suas partidas é jogada ao vivo no Lichess, o relatório fica bloqueado, e volta
sozinho no fim dela; na posição de uma partida por correspondência, as linhas e os números das suas bases ficam (o
Lichess permite um livro e uma base de dados), e as avaliações, o explorador do Lichess e o resumo esperam. Nada sai da
máquina além do que a aba Árvore envia: as fontes do Lichess marcadas.

### O caráter de uma abertura
<!-- en: an-openings-character cb3e97a6 -->

A aba **Caráter** do relatório de abertura diz a que tipo de partidas a posição leva, em números das partidas dela,
nunca como conselho. Ela conta as partidas em que os planos e as estruturas são contados (todas, ou uma amostra
uniforme de 20.000), a partir de 50 partidas. Os lances são numerados a partir do início de cada partida; para uma
posição depois do lance 15, os números são lidos dez lances depois dela, e outra vez dez lances mais tarde, e os
títulos dizem quais lances.

- **Partidas decisivas**: as partidas vencidas por um dos lados, entre as que têm resultado, com as vitórias das
  brancas, os empates e as vitórias das pretas;
- **Damas fora até o lance 20**: as partidas em que as duas damas saíram do tabuleiro até o lance 20, seja como for;
- **Duração**: a duração média das partidas em lances (o último lance das brancas sozinho conta como um), e a duração
  que metade delas não ultrapassa;
- **Chegam ao lance 20 · lance 30**: as partidas que ainda continuam nesses lances;
- **Rupturas de peões**: nos quinze lances depois da posição, os lances de peão que capturam um peão ou vêm atacar um
  (uma alavanca: *…c5* contra d4, *cxd4*), cada um com a parcela das partidas que o jogam, como uma barra; os oito
  mais jogados, em pelo menos um centésimo das partidas;
- **Trocas nos primeiros 20 lances**: uma peça capturada por uma peça do mesmo tipo (um bispo por um bispo…), contada
  em cada partida e dividida pelas partidas;
- **Colunas abertas no lance 20**: as colunas sem peão de nenhum dos lados, com a parcela das partidas que chegam lá;
- **As ordens de lances que chegam a ela**: os lances a partir do início habitual pelos quais as partidas chegam à
  posição, inclusive com outro primeiro lance, com as partidas e a parcela delas; as partidas de outras ordens, ou a
  partir de uma posição montada, são contadas abaixo delas;
- **Onde as peças estão no lance 20**: para os cavalos das brancas, os bispos das brancas, os cavalos das pretas ou os
  bispos das pretas, um tabuleiro cujas casas são mais escuras onde uma peça assim está em mais partidas, a parcela de
  uma casa sob o cursor, e as seis casas em que ela mais está;
- **Quando cada peça se move pela primeira vez**: o lance médio em que cada peça se move pela primeira vez, pela casa
  em que começa, nas partidas em que ela se move (o roque move o rei e a torre dele);
- **O que resta no lance 30**: os cavalos, bispos, torres e damas de cada lado, em média, nas partidas que chegam lá.

Um clique numa ruptura de peões ou numa ordem de lances mostra essas partidas na lista da base delas, como faz um
plano. Os números são impressos com o relatório, e na página HTML dele, depois dos planos e das estruturas.

### O resumo do relatório
<!-- en: the-reports-summary a859f9a6 -->

O resumo é escrito em trechos: a estrutura de peões, os planos de cada lado, os lances jogados, a linha principal, as
avaliações. O modelo do assistente escreve cada um só a partir dos números desse trecho, preso a uma gramática que só o
deixa nomear os lances da posição, as linhas do relatório, as casas e os números delas; depois o verificador lê cada
frase: um número tem de ser um que o relatório dá sobre o que a frase nomeia, um lance tem de ser da posição ou das
linhas dela, um plano ou uma estrutura tem de ser um que o relatório tem, e do lado que ela diz, e a frase não dá
conselhos. Um trecho recusado é escrito de novo uma vez; recusado duas vezes, fica o trecho padronizado, e o cursor
sobre ele diz o porquê. *Em que se baseia* lista os números, os fatos e as avaliações usados; um cartão diz o que o
verificador recusou. *A versão padronizada* mostra o resumo padronizado, *Reescrever* faz o modelo escrevê-lo de outro
jeito, *Copiar* o copia. Sem o modelo (não baixado, outro arquivo GGUF, ou enquanto um torneio nesta máquina ocupa o
processador), os textos padronizados o escrevem a partir dos mesmos números, em inglês ou em francês. No processador,
um resumo leva alguns segundos por trecho.

### A revisão de uma partida
<!-- en: the-review-of-a-game 7c5c4437 -->

No Tabuleiro de estudo, a partida de um torneio mostra no alto da aba *Revisão* o que os dois engines dela pensaram,
assim que é aberta e sem nenhuma análise: as chances das brancas ao longo da partida segundo cada engine nos lances
dele (pelas parcelas de vitórias, empates e derrotas que ele deu, invertidas para as pretas, senão pela avaliação dele
convertida como faz a revisão), o livro sombreado, os trechos em que os dois engines viram partidas diferentes
tingidos; embaixo, o tempo de cada lance, o das brancas acima da linha e o das pretas abaixo; o tempo, a profundidade
média e a velocidade de cada engine. Depois os momentos dela, cada um a um clique: como cada engine viu a partida fora
do livro, onde eles discordaram, onde as tablebases entraram numa busca, onde um mate foi visto, e como a partida
terminou. Depois que a partida é analisada, a curva da revisão é desenhada sobre as deles, mais grossa.

No Tabuleiro de estudo, a aba *Revisão* ao lado da notação lê a análise da partida (Alt+G) como um treinador leria:

- no alto, as chances das brancas ao longo da partida, com os momentos-chave como pontos (escuros para um bom lance,
  laranja para um erro); um clique vai ao lance;
- a teoria da partida numa das suas bases (a da aba Árvore, senão a primeira): os lances de livro dela não são
  julgados, e a novidade dela é nomeada; o livro para antes do primeiro erro que o engine vê. Os lances que o livro de
  aberturas de um torneio jogou (`{book}` no PGN) também não são julgados;
- **Momentos-chave**: os lances dos pontos, cada um com o veredicto (um erro com as chances que perdeu e o lance
  melhor, um lance único com o segundo melhor lance do engine: *Lance único. Gaia: +0.62, o segundo melhor +0.31.*), e
  onde o final começa;
- **Os momentos-chave, em palavras**, **A história da partida** e **Pontos a trabalhar**, para cada lado, com os
  lances que mostram isso; um clique vai ao lance.

A mesma partida sempre recebe a mesma revisão: as mesmas pontuações, símbolos, momentos-chave e comentários, seja o
que for que a máquina esteja fazendo. A análise da partida no Tabuleiro de estudo conta nós em vez de tempo: cada
posição é buscada por 20.000 nós na primeira passada, quatro vezes mais a cada passada, até a escolha ao lado do botão
(320.000, 1.280.000, 5.120.000 ou 20.480.000 nós por posição, ou *até ser parado*), numa só thread e com o hash vazio,
para que o resultado de uma posição dependa só do engine e da posição. Várias posições são buscadas ao mesmo tempo,
um processo do engine para cada uma: tantas quantas threads a análise tem, ou metade dos núcleos do processador, até
quatro, quando isso for mais; menos enquanto um torneio joga nesta máquina, que mantém os núcleos dele. Onde o lance jogado
foi a escolha do engine e a posição não está decidida para um dos lados, uma segunda busca da posição com duas linhas
dá o segundo melhor lance: um lance único é informado junto com ele.

As posições do final com sete peças ou menos podem ser julgadas com exatidão pelas tablebases do Lichess, consultadas
uma vez para esta partida ou sempre. *Comentar os momentos-chave* escreve um comentário do assistente em cada um, em
segundo plano, ao lado do comentário que um lance já pode ter (a análise do Lichess, o seu, o de um anotador), que
nunca é substituído; *Anotar a partida* escreve as avaliações, os símbolos e as linhas melhores na notação. Ctrl+Z
desfaz um ou outro.

**A história da partida** é escrita pelo modelo do assistente quando ele está presente, em segundo plano, a partir dos
fatos da revisão: os veredictos e as avaliações dela, os momentos-chave, a abertura, o final e como a partida terminou,
com o que as tablebases do Lichess disseram. Cada trecho é mantido fiel a esses fatos pelo verificador dos comentários:
cada lance, avaliação e nome que ele cita deve vir da revisão. Um trecho recusado é escrito de novo; recusado duas
vezes, ele dá lugar ao texto padronizado. Um cartão na cor do assistente diz que o modelo escreveu a história e que ela
foi verificada, e o que o verificador recusou. *A versão padronizada* mostra no lugar dela a história escrita com os textos
padronizados, *Escrever de novo* faz o modelo contá-la de outro jeito (também no Ctrl+K), *Copiar* copia a história
mostrada. Sem o modelo (não baixado, ou outro arquivo GGUF que não aprendeu os comentários do RookStudio), ou enquanto
um torneio nesta máquina está usando o processador, a história é a padronizada, como ela mesma diz. Nada sai da
máquina.

### Quão difícil foi jogar a partida
<!-- en: how-hard-the-game-was-to-play b5a22f0d -->

Depois que uma partida é analisada no espaço Xadrez (Alt+G), uma passada curta busca de novo cada posição fora da
teoria, em segundo plano: cinco linhas, 200.000 nós, uma thread, a partir de um hash vazio, para que o resultado seja o
mesmo de uma máquina para outra. Ela espera enquanto a análise do Tabuleiro está rodando, é guardada com a partida no
perfil, e é refeita quando a partida muda.

Sob a curva da revisão, uma faixa para cada lado mostra quão difícil foi cada uma das posições dele (a teoria
hachurada, depois calma, técnica, aguda e muito aguda); a dica de uma célula diz quantos lances resistiam ali, e um
clique vai até ela. A aba Revisão acrescenta, para cada lado, as posições agudas dele, a precisão dele nelas, os lances
que resistiram ali, o maior trecho difícil dele, e se o jogo dele foi *fácil de jogar* (menos de um terço das posições
dele agudas) ou *exigente*, depois uma frase sobre quem teve o jogo mais difícil. Cada momento-chave diz quantos lances
resistiam ali e se um deles foi jogado. O dossiê de um jogador acrescenta a precisão dele nas posições agudas, a partir
das partidas dele cuja dificuldade é conhecida.

### O que a anotação escreve
<!-- en: what-the-annotation-writes f27f84d4 -->

*Anotar a partida* escreve a revisão na notação, cada palavra fiel aos números da análise:

- a avaliação após cada lance, e os símbolos ?!, ? e ??, □ para um lance único, N para uma novidade;
- após um erro, a linha que deveria ter sido jogada, terminando com a avaliação dela;
- **!** para um melhor lance difícil de achar (a primeira passada da revisão preferia outro, e ele supera o seguinte em
  10 pontos de pontuação esperada), **!!** para um sacrifício correto ou o único lance que ganha, **!?** para uma
  tentativa arriscada que funciona (um sacrifício ou um xeque, não o melhor, menos de uma imprecisão atrás, e a
  resposta jogada perde);
- após um bom lance, outro que vale o mesmo (*ou 9…Rh8 …*);
- nos momentos-chave, o lance tentador evitado com razão, uma captura, um xeque ou a escolha da primeira passada que
  custa pelo menos um erro, com a resposta que o refuta (*Não 8.Bxh7+? Rxh7 9.Cg5+ Bxg5*): o engine da análise avalia
  no máximo três deles por lance;
- a nova ameaça de um lance, de mate ou contra uma peça (*ameaçando 13.Dh7#*);
- uma palavra no início da partida para um lado que jogou com 90 % ou mais de precisão sem nenhum erro.

O que ela escreve é escolhido sob o botão dela (▾), e guardado para a próxima vez: a perda a partir da qual uma linha
melhor é dada (a imprecisão, o erro ou o erro grave) e o comprimento dela, as avaliações, as alternativas, as marcas, os
lances tentadores, as ameaças, o elogio, e oito tipos de destaques ditos numa palavra onde cada um aparece pela
primeira vez (peças penduradas, material não capturado, peças presas e cravadas, posições agudas, ameaças de mate,
peões passados, ataques duplos, peças fortes), até um lance. Uma linha sob o botão os resume; *As configurações
originais* as restabelecem. A anotação roda em segundo plano; o que um anotador escreveu fica (um lance que ele julgou
mantém o seu símbolo), e Ctrl+Z desfaz a anotação inteira.

### Uma partida anotada com partidas anteriores
<!-- en: a-game-annotated-with-earlier-games 6a909a6f -->

Ctrl+K *Anotar com partidas anteriores…* no Tabuleiro de estudo escreve na partida o que as partidas anteriores da
linha dela jogaram. Uma tela toma o lugar dos lances: o que será escrito aparece em azul numa pré-visualização da
notação, com as configurações ao lado (embaixo quando a coluna é estreita), e uma linha diz o que é lido (*Lido em
Minhas bases: 3 bases, 2.400.000 partidas*). As bases são lidas em segundo plano, com as posições lidas até ali; Esc
cancela. **Enter** escreve tudo, **Esc** volta. Ctrl+Z desfaz tudo de uma vez, e *Limpar a partida…* remove as
variantes e os comentários depois.

- **Os desvios, como variantes curtas** (sugerido). A linha da partida é percorrida do primeiro lance até a novidade
  dela. Em cada lance em que partidas anteriores jogaram outro lance com mais frequência que o da partida (um empate
  deixa a partida no caminho principal: nada é escrito), a partida mais forte de outro lance (pelo rating médio dos
  jogadores, depois a mais recente, como diz a aba Referências), quando tem rating acima do dos jogadores da partida
  (qualquer partida quando a partida não tem ratings), tem os seus lances seguintes escritos como uma variante, seis
  meios-lances por padrão, terminando com os jogadores, o ano e o resultado dela: *(6.Be2 cxd4 7.cxd4 Nh6 8.b3 Nf5
  Sorel – Vidal, 2019, ½-½)*. Os lances são contados em todas as fontes, também nos mestres do Lichess. No máximo uma
  por lance. Na novidade, a partida mais recente que tinha chegado à posição, seja qual for a força dela, *a última
  partida conhecida aqui*. Uma variante que a partida já tem, começando com o mesmo lance, é deixada como está.
- **As partidas seguidas, como comentários.** Mais curto de ler: onde a partida mais forte que tinha seguido a linha
  até ali deixa de segui-la, o nome dela depois do último lance que elas compartilharam, *até aqui: Kovacs – Ibarra,
  2022, 1-0*; depois a seguinte mais forte que ainda a segue, até a novidade.

Em ambos, a novidade recebe **N**: o primeiro lance que nenhuma partida anterior tinha jogado, a não ser que uma
partida anterior tenha chegado à posição depois dele por outros lances, como diz a teoria da revisão; um lance que já
tem N mantém um só. Um comentário antes do primeiro lance diz até onde a teoria foi: *Partidas anteriores de Minhas
bases: 1.860 partidas até 10…Kb8; a partida sai da teoria em 11.Bh3.* Um lance de teoria é um que pelo menos cinco
partidas anteriores jogaram (uma configuração, de 1 a 100). Os comentários são escritos simples, ou no idioma da
interface onde o comentário já tem idiomas marcados (veja [Um comentário em vários
idiomas](#um-comentário-em-vários-idiomas)). Um clique nos jogadores de uma referência abre a partida deles, quando ela
vem de uma das suas bases.

**Anteriores** quer dizer jogadas antes da data da partida, comparadas no que as duas datas dizem: uma partida do
mesmo ano sem o mês não é contada; uma partida sem data conta como anterior, e uma partida a anotar sem data aceita
todas as partidas. A própria partida e as cópias dela nunca contam: o seu próprio registro, uma partida do mesmo ano
que sozinha jogou a novidade dela, e, para uma partida sem data, uma partida dos mesmos jogadores e com o mesmo
comprimento. No início da abertura, as posições a que mais de um décimo das partidas chegam (ou mais de 50.000) não
têm referência: a partida mais forte ali jogou outra abertura, e a aba Árvore diz mais.

**Ler em.** *Minhas bases* (todas as suas bases da página Bases), *Uma base escolhida…* (mais uma, ou sozinha: a de
um torneio, um arquivo aberto, uma das suas), e *Lichess · Mestres* quando a sua conta do Lichess está vinculada,
desmarcado por padrão. Os mestres são consultados com um pedido para cada posição da linha e mais um para cada
referência escrita, um de cada vez, e a tela os conta (*Mestres do Lichess: 23 pedidos*). Só o FEN da posição vai para
o Lichess, com o seu token, e nada das suas bases; as partidas de mestres dos anos anteriores ao da partida são
contadas. Se o Lichess parar de responder, a tela diz onde e por quê, e as suas bases continuam sozinhas. O comando é
recusado enquanto uma das suas partidas estiver sendo jogada no Lichess. Sem base, a tela diz isso e oferece escolher
uma. As configurações ficam guardadas para a próxima vez; *As configurações originais* as restabelecem.

**Muitas partidas.** Na lista da página Bases, Ctrl+K *Anotar com partidas anteriores…* faz o mesmo para as partidas
escolhidas, o filtro ou a base inteira, com as mesmas configurações, em segundo plano com o progresso e *Cancelar*.
Acima de 1.000 partidas uma versão da base é guardada antes; Ctrl+Z desfaz tudo num só gesto. O Lichess não é
oferecido ali: um pedido para cada posição de cada partida seria demais. Quando a base anotada é uma das lidas, cada
partida conta as outras pela data, nunca a si mesma.

Outros programas chamam essas partidas de partidas de referência, e o primeiro lance que nenhuma partida anterior jogou
de novidade (TN).

### Cada lance explicado
<!-- en: every-move-explained 5f600fec -->

*Explicar cada lance*, na aba *Revisão* (ou Ctrl+K), dá a cada lance da partida uma linha, na aba *Explicações* ao
lado dos lances; sem uma revisão, a partida é analisada primeiro (Alt+G), e os lances dela são explicados quando a
revisão terminar. As linhas chegam em segundo plano, cada uma assim que é escrita, com quantas estão prontas e
*Cancelar*; as escritas ficam, e *Explicar o resto* as termina mais tarde.

- **A teoria** é agrupada: uma linha para cada nome de abertura a que os lances dela chegam, três no máximo, com as
  partidas das suas bases que chegaram à última posição dela (*teoria, 61.204 partidas das suas bases*).
- **Um lance simples demais para mais** é dito em uma palavra, em inglês ou em francês, como o assistente escreve:
  *Forced recapture.*, *The only legal move.*
- **Os outros** recebem uma frase do modelo do assistente, escrita a partir dos fatos da posição, com a gramática dele
  só deixando nomear lances legais, e cada frase lida pelo verificador; uma frase que o verificador recusa é
  substituída pela padronizada, e passar o mouse sobre *texto padronizado: o verificador recusou a frase do modelo* diz
  o porquê. Sem o modelo, os textos padronizados as escrevem; quando eles não têm nada a dizer, as próprias palavras da
  revisão o fazem (*The engine preferred 14…Bf5.*).

Cada linha diz de onde vem: teoria, o modelo, um texto padronizado, uma palavra, a revisão. *Todos os lances*, *Os
lances que importam* (os lances marcados, os lances únicos, as viradas, a novidade) e *Os momentos-chave* escolhem
quais aparecem; um clique vai ao lance. O resumo as conta e dá o tempo que um lance leva, com os fatos reunidos e a
frase do modelo verificada: cerca de um quarto de segundo pela frase numa GPU, uns 3 segundos por lance num processador
dividido com outro trabalho (32 lances explicados em um minuto e meio). Elas ficam guardadas com a revisão, ao lado dos
lances, nunca na partida: *Escrevê-las na partida* as torna comentários do assistente, marcados como dele no PGN, ao
lado do comentário que um lance já tem, que nunca é substituído; Ctrl+Z desfaz todos. Nada sai da máquina. Bloqueado
enquanto uma das suas partidas é jogada no Lichess, oculto durante uma partida contra um engine até o fim dela.

### A visita guiada e “Por que não?”
<!-- en: the-guided-visit-and-why-not f67b11ea -->

*Visita guiada*, na aba *Revisão* (ou Ctrl+K), leva você pelos momentos-chave da revisão um depois do outro (os lances
marcados dela quando ela não tem nenhum): o tabuleiro mostra a posição antes do lance da partida, e pergunta *Antes de
ver o porquê: o que você teria jogado?* Jogue o lance no tabuleiro ou digite-o; nada é mostrado antes da sua resposta,
nem a avaliação, nem uma seta, nem a notação da partida, e Espaço diz *Não sei*. Depois a sua resposta é julgada como
*Adivinhar os lances* julga um palpite (veja [Adivinhar os lances](#adivinhar-os-lances)): o lance do engine 3 pontos,
um lance tão bom 2, um jogável 1, senão 0, pelo engine da análise, um segundo para cada; o tabuleiro mostra o seu lance
em azul, o do engine em verde e o da partida em laranja, com uma explicação fiel aos fatos da revisão e aquilo em que
ela se baseia (o engine da revisão e a linha dele, os fatos das posições). Enter vai ao próximo momento, *Ver a linha*
joga a linha do engine no tabuleiro, Esc para. Uma resposta errada, nenhum ponto ou *Não sei*, vira um cartão da
revisão de hoje, como os seus erros (veja [Seus erros como exercícios](#seus-erros-como-exercícios)): a posição, o
lance do engine a encontrar.

**Por que não?** (Alt+Q) faz a pergunta *Comparar* do assistente (veja [Perguntas](#perguntas)) com uma tecla, onde
quer que um lance apareça: após um lance testado no tabuleiro (uma variante, como sempre), ela compara o lance com o da
partida; no próprio lance da partida, o melhor da revisão contra ele; o botão direito numa linha de engine da aba
Análise, ou num lance da aba Árvore, oferece *Por que não …?*; na visita guiada, *Por que não outro lance?* compara a
sua resposta, ou o lance da partida, com o do engine. A resposta chega na aba Perguntas (na visita, logo abaixo dela):
o engine após cada um dos dois lances (uma thread, 300.000 nós por posição), os fatos das duas posições, as partidas e
a pontuação das suas bases, a continuação; *Adicionar à notação* a escreve na partida, como para qualquer pergunta.
Nada de conversa livre: o assistente responde o que o engine, as suas bases e os fatos estabelecem. Os dois ficam
bloqueados enquanto uma das suas partidas é jogada no Lichess, e ocultos durante uma partida contra um engine até o
fim dela.

### Exportar e imprimir
<!-- en: exporting-and-printing c7485950 -->

*Exportar…* sob o Tabuleiro de estudo, ao lado de *Copiar FEN* e *lichess.org…*, abre a tela Exportar no lugar da
página; Esc volta a ela. Os formatos dela são chips no alto, com o escolhido da última vez já escolhido
(<kbd>Ctrl</kbd>+<kbd>Page Down</kbd> e <kbd>Ctrl</kbd>+<kbd>Page Up</kbd> passam por eles); a esquerda mostra o
arquivo como ele será, a direita o que entra nele, e cada formato guarda as configurações dele para a próxima vez.
Enter salva: o diálogo do sistema abre na pasta escolhida da última vez. Tudo é feito pelo RookStudio, no seu disco:
nada é enviado a lugar nenhum (compartilhar uma partida no lichess.org é com *lichess.org…*, veja [Posições e partidas
para o Lichess](#posições-e-partidas-para-o-lichess)).

- **Página HTML**: um único arquivo com tudo dentro, que abre sem Internet, também num celular, e pode ser enviado como
  está. O tabuleiro com as cores e as peças do aplicativo, os lances, os comentários e as variantes deles; um clique
  num lance o mostra, também numa variante, com as setas e as casas desenhadas nesse lance; <kbd>←</kbd> <kbd>→</kbd>
  <kbd>Home</kbd> <kbd>End</kbd> percorrem os lances e <kbd>F</kbd> gira o tabuleiro. O que ela contém é marcado: os
  comentários, as variantes, as setas e as casas, os comentários do assistente (marcados como dele), as avaliações e a
  curva delas, os relógios. O peso dela é estimado antes de ser salva. Da página Bases, ou da página Tabuleiro quando a
  partida dela foi aberta da lista de uma base, a página contém esta partida ou as partidas do filtro, escolhidas numa
  lista no alto dela (<kbd>Page Up</kbd>, <kbd>Page Down</kbd>); acima de 200 partidas ela ficaria pesada demais para
  abrir, e a tela pergunta: uma página por partida numa pasta, com a lista delas (`index.html`), ou as 200 primeiras.
  Uma partida com vídeo, aula ou imagens nos comentários é salva como uma pasta: a página, `index.html`, que reproduz a
  partida em sincronia com o vídeo ou a aula dela, e a mídia ao lado (veja [Um vídeo ao lado da
  partida](#um-vídeo-ao-lado-da-partida), [Uma aula gravada no tabuleiro](#uma-aula-gravada-no-tabuleiro)). Uma partida
  com comentários em vários idiomas mostra o idioma do navegador do leitor.
- **Diagrama, PNG ou SVG**: a posição mostrada, com as setas e as casas desenhadas nesse lance (o botão direito), as
  coordenadas, um ponto junto à borda do lado que tem a vez, as Pretas embaixo quando é a vez das Pretas (se marcado),
  o último lance (se marcado) e uma legenda sob o tabuleiro, que começa como *Brancas jogam* e é escrita como você
  quiser (*As Brancas jogam e ganham*). Nas cores do aplicativo, ou em preto e branco para impressão. O PNG tem 480
  pixels de largura, ou o dobro para uma tela densa; o SVG não tem tamanho e é desenhado nítido em qualquer um.
  *Copiar a imagem*, ou <kbd>Ctrl</kbd>+<kbd>Shift</kbd>+<kbd>C</kbd> de qualquer lugar da página Tabuleiro (e
  *Copiar o diagrama* na paleta de comandos), põe o PNG na área de transferência, para uma mensagem ou um documento.
- **GIF ou vídeo**. O GIF, curto, para uma mensagem ou um fórum: a partida nas cores do aplicativo, de um lance a outro
  (*Só de … a …* para um trecho), um quadro por lance na velocidade escolhida, o último mantido por mais tempo; os nomes
  dos jogadores e o resultado numa faixa, o lance sob o tabuleiro, o último lance marcado e as setas da partida,
  conforme marcado. Ele é feito em segundo plano, com o progresso e *Cancelar*, e o peso dele é estimado antes: acima de
  2 MB, a tela diz que ele é pesado para uma mensagem ou um fórum, e oferece um trecho ou um tamanho menor. O vídeo, um
  MP4: veja [Uma partida em vídeo](#uma-partida-em-vídeo).
- **Folha de exercícios**: posições para resolver, no papel (veja [Folhas de exercícios e
  planilhas](#folhas-de-exercícios-e-planilhas)).
- **Texto e Word**: a partida para um documento seu (veja [Layout da página, Word e códigos
  QR](#layout-da-página-word-e-códigos-qr)).
- **Impressão · PDF**: um PDF feito pelo RookStudio, igual em todos os sistemas, e a pré-visualização é a página exata.
  *Abrir para imprimir* (Enter, <kbd>Ctrl</kbd>+<kbd>P</kbd>) o entrega ao leitor do sistema, que imprime; *Salvar o
  PDF…* o guarda onde você escolher. O papel é A4 ou Letter, como o idioma e o país do sistema indicam, ou como
  escolhido. Uma partida é impressa em uma ou duas colunas, com os cabeçalhos no alto da página, com diagramas nos
  momentos-chave dela (os erros da revisão, senão os lances marcados !!, ??, ? e !), em cada comentário com setas ou
  casas (ou `[#]`, ou um diagrama marcado com Ctrl+D), a cada 10 lances, ou nenhum; os comentários do assistente e as
  avaliações ao lado dos lances quando marcados; as imagens dos comentários sob eles; um comentário escrito em vários
  idiomas no idioma da interface ou em todos eles (*Comentários em*). O texto dele pode ser selecionado e copiado: as
  fontes estão embutidas, Inter ou Source Serif, e a fonte chinesa do sistema quando a página tem caracteres chineses.
  Quando o sistema não tem leitor de arquivos PDF, o PDF é salvo e a pasta dele se abre.
- **PGN**, da página Bases: a partida escolhida ou as partidas do filtro. *Escrever os nomes nas partidas* (desligado no
  início, com as partidas como foram lidas) escreve Brancas e Pretas como a tabela de nomes da base os tem (veja [Nomes
  dos jogadores](#nomes-dos-jogadores)), com os ids FIDE e os títulos dos jogadores quando ela os conhece; a própria
  base não muda. *O que ele mantém* deixa de fora os comentários, as variantes, os símbolos, as setas e casas, as
  avaliações e os tempos de relógio ou as perguntas de treino (veja [Limpar uma partida](#limpar-uma-partida)). As
  partidas do filtro de uma base com introdução começam por ela, o comentário de uma partida sem lances, enquanto *A
  introdução dela primeiro, como uma partida sem lances* estiver marcado (veja [Os textos de uma
  base](#os-textos-de-uma-base)).

O que uma exportação mostra nomeia os jogadores como a tabela de nomes faz, como a lista de partidas os mostra. As
páginas HTML e os PDFs terminam com o aviso das peças desenhadas (*Cburnett*, licença BSD 3-clause; *Chessnut*, Apache
2.0; *Celtic* e *Fantasy*, MIT; *Merida*, GPL 2 ou posterior); o PNG de um diagrama o leva no texto dele, o SVG num
comentário.

*Imprimir…* também está onde há algo para ler no papel: um repertório na página Aberturas (cada linha sob a que ela
deixa, um diagrama em cada ramificação, as suas notas, e a cobertura e as lacunas dele como anexo, quando medidas; um
repertório vazio não tem nada para imprimir, com os lances dele marcados com estrela na aba Árvore primeiro), o dossiê
de um jogador, um relatório de abertura e a tabela cruzada de um torneio (em páginas paisagem, com todos os jogadores
listados; a classificação, os matches, os tabuleiros e os jogadores de um torneio por equipes, as rodadas de um
mata-mata match a match). O dossiê, o relatório e a tabela cruzada também têm *Página HTML*: o mesmo conteúdo como uma
página própria, com as linhas reproduzíveis num tabuleiro ao lado do texto. Os textos de uma base viram um PDF ou uma
página a partir do cartão deles ou de um texto em leitura (*Exportar…*, *Imprimir…*): os textos primeiro, depois as
partidas a que eles levam, cada link seguido do número da partida dele no documento (veja [Os textos de uma
base](#os-textos-de-uma-base)). O Tabuleiro dos engines mantém as próprias exportações
(*Copiar PGN*, *Salvar a partida em PGN…*).

### Folhas de exercícios e planilhas
<!-- en: worksheets-and-score-sheets be47e50b -->

Uma **folha de exercícios** imprime quatro, seis, nove ou doze posições por página, com um título, uma linha para o nome
e a data, e duas linhas para responder. *Folha de exercícios…* está em uma coleção de exercícios e em *Meus erros* (veja
[Coleções de exercícios](#coleções-de-exercícios) e [Seus erros como exercícios](#seus-erros-como-exercícios)), e *Folha
de exercícios*, entre os formatos da tela Exportar, usa os diagramas marcados de uma partida ou as partidas do filtro.
*Escolher…* mantém ou deixa de fora cada posição (um clique, ou Espaço). Elas vêm como estão, as mais fáceis primeiro,
ou embaralhadas: *Embaralhar de novo* dá outra folha com as mesmas posições, para um segundo grupo.

As soluções ficam em uma página à parte no fim, para guardar ou entregar mais tarde; ou em um código QR ao lado de cada
posição, que contém a própria solução (um celular a mostra sem Internet); ou não são dadas. As posições sem solução são
contadas, com *Deixá-las de fora*.

*Diagrama, PNG ou SVG* também salva vários diagramas de uma vez: os diagramas marcados de uma partida, um a cada poucos
lances, ou as partidas do filtro na posição encontrada. Uma pasta nova recebe as imagens, numeradas em ordem, e nada é
sobrescrito; ou então *Um só PDF, seis por página…*.

**Planilhas**: *Planilhas…* acima da tabela cruzada de um torneio as imprime com os nomes de uma rodada, ou preenchidas
com os lances jogados; Ctrl+K *Planilhas em branco…* as imprime vazias. Duas em uma página A4, para cortar, ou uma; 40,
60 ou mais lances por planilha, com uma coluna para o tempo se você quiser. Uma partida mais longa que a planilha
continua em uma segunda.

### Layout da página, Word e códigos QR
<!-- en: page-layout-word-and-qr-codes f01a17f4 -->

*Layout da página*, entre os ajustes de um PDF, oferece *Normal*, *Denso* e *Letras grandes*. *Alterar…* ajusta o papel,
a fonte (Inter, ou Source Serif, com serifas), o tamanho do texto, as margens, 10 mm a mais na borda interna para
encadernar, um cabeçalho seu em cada página e os números de página; *Guardar este layout com um nome…* acrescenta o seu
aos outros (um clique direito o remove). Cada tipo de documento, uma partida, um repertório, uma folha de exercícios,
guarda o seu.

Um repertório é impresso em variantes ou **em tabela**: uma linha por variante, uma coluna por lance, sem repetir um
lance já dado acima; uma tabela para cada ramo, ou uma só, com suas notas na última coluna se você quiser.

**Texto e Word** leva uma partida a um documento seu:

- *Salvar o documento do Word…* grava um `.docx`, que LibreOffice, Pages e Google Docs também abrem: os cabeçalhos, os
  lances, os comentários e diagramas nos momentos-chave. Seus estilos têm nome: mude *Xadrez lances* no documento e a
  partida inteira acompanha. Salvo como `.txt`, tem só o texto;
- *Copiar com a formatação* põe a mesma coisa na área de transferência, para colar em um documento já aberto (no Windows
  e no Linux);
- *Copiar o texto*: só o texto, para uma mensagem.

As peças são escritas com suas letras, com as inglesas ou como figurinas.

**Um código QR**, ao lado de um diagrama (*da posição* ou *da partida*), ou impresso com uma partida: um celular a abre
no tabuleiro do lichess.org. Criá-lo não envia nada: os lances estão no endereço, sem os nomes nem os comentários, e o
Lichess os vê quando alguém lê o código. Uma partida longa dá um código fino: imprima-o com pelo menos 5 cm de largura,
ou use o da posição. Uma partida que não começa da posição habitual só tem o da posição.

### Uma partida em vídeo
<!-- en: a-game-as-a-video 856cb9c6 -->

*Vídeo, MP4*, no formato *GIF ou vídeo*, filma o tabuleiro com os jogadores, o lance, seu comentário e os lances
anteriores. A imagem é larga, quadrada, ou vertical para um celular, de 720p a 2160p. O controle sob a pré-visualização
percorre os lances.

Um lance fica o tempo definido, mais quando tem um comentário, o necessário para lê-lo; ou a partida mantém o próprio
ritmo, pelos relógios, em no máximo cinco minutos. Os comentários, as setas, o último lance, a barra de avaliação e um
título são marcados. O vídeo é mudo, a menos que você peça os sons dos lances, ou os lances ditos em voz alta quando a
voz do seu idioma está presente.

O tabuleiro pode ser o 3D, visto como a página Tabuleiro o mostra: parado, ou com a câmera girando devagar em torno
dele. No segundo caso, cada imagem é redesenhada pela placa de vídeo, e isso leva muitos minutos.

O vídeo é feito no seu computador, em segundo plano: você pode fechar a tela, e ele espera enquanto um torneio é jogado
aqui. Cancelado, não deixa nenhum arquivo.

## Bases de dados
<!-- en: databases e5980ed0 -->

A página **Bases** guarda suas bases de partidas: a lista delas à esquerda, as partidas da escolhida à direita. Uma
base é uma pasta própria (`Name.fcgdb`), lida rapidamente mesmo com milhões de partidas.

### Importar partidas
<!-- en: importing-games 585f61e7 -->

*Nova base* cria uma, nomeada ali mesmo; *Adicionar uma base…* lista uma pasta de base criada em outro lugar, com os
arquivos deixados onde estão. *Importar para esta base…* recebe um arquivo PGN, ou um arquivo `.zst`, `.gz` ou `.zip`
que contenha um; um arquivo solto na página vai para a base escolhida, ou para uma nova com o nome dele, e *Colar
partidas* importa o texto PGN da área de transferência. A importação roda em segundo plano com baixa prioridade (um
torneio ao lado não perde tempo), com o progresso, a velocidade e *Cancelar*. As partidas gravadas permanecem se ela
parar (a cada 262.144 partidas, e no fim), e importar o arquivo de novo adiciona só as que faltam; as partidas que já
estão na base ficam de fora.

No fim, um aviso na base diz o que chegou: as partidas adicionadas, as que já existiam, e as danificadas entre as
partidas adicionadas (um lance que não pode ser lido ou é ilegal, um texto cortado, uma posição inicial que não é uma
posição), cada uma mantida até esse lance com o texto como estava; *Vê-las na lista*, ou um clique numa delas, mostra o
arquivo na linha dela. As partidas que já estavam lá vindas de outra fonte, a mesma partida com os cabeçalhos escritos
de outra forma, são indicadas com *Mesclá-las* e *Vê-las primeiro* (veja [Partidas duplicadas](#partidas-duplicadas)).
Um disco cheio, uma interrupção pedida ou outro erro diz o que foi mantido e o que é preciso,
com *Retomar a importação* e *Abrir a pasta da base*; um arquivo que não pode mais ser lido diz por quê, e as partidas
lidas antes disso ficam mantidas. Depois a árvore de aberturas da base é construída, em segundo plano. Um arquivo PGN
que começa com uma introdução, o comentário de uma partida sem lances, a oferece como a da base (veja [Os textos de uma
base](#os-textos-de-uma-base)), e os temas das partidas novas são encontrados quando os temas da base já foram (veja
[Temas das partidas](#temas-das-partidas)).

Um arquivo cujos bytes não são texto (um programa, uma imagem, um arquivo compactado que a importação não conhece) é
recusado antes de ser lido como PGN: nada é importado, e uma base nova criada para ele não é mantida.

As partidas das variantes do Lichess (a tag `Variant` delas) são importadas pelas regras delas e mantêm a variante: veja
[Variantes de xadrez](#variantes-de-xadrez).

Um arquivo EPD ou FEN (`.epd`, `.fen`) também é aceito, importado ou solto na página: cada posição vira uma partida que
começa nela, com as operações mantidas: `id` como o evento da partida, os comentários `c0` a `c9` e as outras operações
(`bm`, `am`…) no primeiro comentário dela. As linhas que não são posições são indicadas no relatório.

Uma base em que outro programa está gravando (outro RookStudio importando para ela, por exemplo) abre somente leitura:
a lista, a árvore e as buscas funcionam; importar e salvar partidas esperam até esse programa terminar. *Remover da
lista* deixa os arquivos de uma base onde estão.

### As bases em si
<!-- en: the-databases-themselves eb5ce57a -->

A lista de bases é agrupada por tipo: *Rascunho*, *Minhas partidas*, *Partidas*, *Aberturas*, *Treino*, depois os
torneios e arquivos PGN em *Leitura sem cópia*. Uma base arrastada para outro grupo muda de tipo; *Tipo*, sob o nome
dela, faz o mesmo. A **base de rascunho** da sessão fica sempre no topo: as partidas vão para lá a partir da lista (C,
depois *Rascunho*), do Tabuleiro (Ctrl+K, *Pôr esta partida na base de rascunho*) ou de uma busca, o tempo de
organizá-las antes que entrem na base delas; ela é mantida até você esvaziá-la.

F2, ou *Renomear* ao lado do nome dela, renomeia ali mesmo a base escolhida: Enter também renomeia a pasta dela, quando
nada mais a usa (uma importação, a árvore de aberturas sendo construída), Esc mantém o nome. *Descrevê-la* adiciona uma
linha dizendo o que ela contém, mostrada sob o nome dela. O cartão dela também lista os textos dela, uma introdução e
artigos guardados com as partidas (veja [Os textos de uma base](#os-textos-de-uma-base)).

*Procurar bases…* lê a sua pasta pessoal e as subpastas dela em segundo plano (deixando de fora as pastas ocultas e o
perfil do programa), ou outra pasta com *Outra pasta…*; ela lista as bases encontradas, com as já listadas em cinza, e
*Adicionar as … escolhidas* lista as marcadas, lidas onde estão. *Adicionar uma base…* lista uma pasta de base
(`.fcgdb`) criada em outro lugar, ou restaura um backup (`.zip`, veja [Backups e versões](#backups-e-versões)).

*Excluir…* (ou Del) mostra ali mesmo o que vai embora: as partidas dela e o espaço que ela ocupa no disco vão para a
lixeira do sistema, de onde você pode trazê-la de volta (depois *Adicionar uma base…*), e ela sai da lista com as
versões dela; as partidas copiadas para outras bases ficam lá. Enter a move para a lixeira, Esc a mantém. Quando a
lixeira recusa (uma unidade de rede, um pendrive), o programa diz por quê, a base é listada de novo, e só *Excluir
definitivamente* remove os arquivos dela, que não podem ser trazidos de volta.

### Backups e versões
<!-- en: backups-and-versions 304331ea -->

Uma **versão** é a base como ela era, guardada no seu perfil antes de cada grande alteração: uma importação, uma
compactação, cabeçalhos editados em mais de 1.000 partidas. As três últimas são mantidas, listadas sob a base
escolhida, cada uma com a alteração que ela precede e as partidas dela; *Restaurar como uma nova base* lista uma ao
lado, sem nunca tocar na base em si. Uma versão não ocupa espaço: os arquivos dela são os da base, vinculados, já que
uma base nunca regrava um arquivo. Uma base num disco diferente do disco do seu perfil não recebe nenhuma (seria uma
cópia inteira), e a página o diz. *Também uma versão a cada dia em que a base muda* guarda também uma por dia, nos
últimos sete dias.

*Fazer backup…* grava a base num só arquivo `.zip`, em segundo plano com o progresso e *Cancelar*, deixando de fora a
árvore de aberturas (ela é construída de novo). O arquivo é aberto de novo com *Adicionar uma base…*, ou solto na
página Bases: ele é restaurado como uma nova base, com o conteúdo verificado, sem nunca tocar no original. O Ctrl+K tem
*Renomear a base*, *Excluir a base…*, *Fazer backup da base…*, *Restaurar um backup…* e *Procurar bases…*.

### Os textos de uma base
<!-- en: a-databases-texts 6f42795c -->

Uma base guarda textos ao lado das partidas: uma introdução, panoramas de uma abertura, aulas, cada um com links para
as partidas e as posições dela. Eles são arquivos da pasta da base (`texts/`, um arquivo Markdown por texto, com as
imagens ao lado), então vão aonde quer que a base vá: uma cópia da pasta dela, uma renomeação, um backup e a
restauração dele, uma versão (veja [Backups e versões](#backups-e-versões)).

Na página Bases, o cartão da base escolhida os lista sob *Os textos dela · 3*: ↓ escolhe um (↑ ↓ os percorrem), Enter
ou um duplo clique o lê, **E** o edita, **Alt+↑** e **Alt+↓** o movem na lista, Esc não escolhe nenhum (Enter então
abre de novo a lista de partidas). **Ctrl+N** (ou *Novo texto… · Ctrl+N*, ou Ctrl+K *Novo texto nesta base*) escreve um
novo (veja [Escrever um texto](#escrever-um-texto)); nas outras páginas, Ctrl+N continua sendo uma nova partida.
*Procurar palavras nos textos dela* lista os textos que as têm. *Exportar…* faz deles um PDF ou uma página HTML: os
textos primeiro, depois as partidas a que eles levam, cada link seguido do número da partida dele no documento
(*partida 3*, ou *partida removida*), veja [Exportar e imprimir](#exportar-e-imprimir). Um texto excluído volta com
*Restaurar · Ctrl+Z* no cartão.

**Ler** um texto o mostra no lugar da página; Esc, ou *Voltar*, volta. Os títulos, os parágrafos, o negrito e o
itálico, as listas, as tabelas e as imagens dele são diagramados, os diagramas desenhados como tabuleiros, e os links
levam adiante:

- um clique num diagrama abre a posição dele na página Tabuleiro, com a aba Árvore nesta base;
- um clique numa partida a abre na página Tabuleiro no lance dela, e *Voltar ao texto* retorna; uma partida que a base
  não tem mais (excluída, ou com os cabeçalhos alterados desde então) fica em cinza, *partida removida*;
- um clique numa posição a abre na página Tabuleiro.

Ctrl+F procura palavras no texto (Enter a próxima, Shift+Enter a anterior, Esc fecha a busca). *Editar · E*,
*Exportar…* e *Imprimir…* ficam na linha do título dele.

**A introdução**, no máximo um texto da base, aparece recolhida acima da lista de partidas quando a lista abre: o
título e as três primeiras linhas dela, *Ler mais* a expande, *Recolher* a recolhe de novo. *Não mostrar de novo* para
de mostrá-la ali, para essa base: uma escolha do seu perfil, sem mexer na própria base; o texto continua entre os
outros, *Mostrar de novo a introdução acima da lista*, no cartão, a traz de volta, e Ctrl+K *Ler a introdução* a lê.

**Num arquivo PGN**, uma introdução é o comentário de uma primeira partida sem lances, que outros programas mostram como
está. Uma exportação PGN das partidas do filtro começa por ela quando *A introdução dela primeiro, como uma partida sem
lances* está marcado. Um arquivo PGN importado que começa assim (um comentário longo, ou um com título ou diagrama) a
oferece no cartão da importação, nunca guardada sem o seu clique: *Guardá-la como a introdução da base* (*Torná-la a
introdução da base* quando já existe uma, que então fica entre os textos), com a partida sem lances que a continha
marcada como excluída; *Deixá-la como partida* a mantém como veio. Os textos de uma base ChessBase são contados na
importação dela e deixados de fora (veja [Bases ChessBase](#bases-chessbase)).

Uma base em que outro programa está gravando tem os textos somente leitura até esse programa liberá-la; um torneio ou um
arquivo PGN lido sem cópia não guarda nenhum (importe-o antes).

### Escrever um texto
<!-- en: writing-a-text 724ff765 -->

Um texto é escrito no lugar da página: *Novo texto… · Ctrl+N* no cartão da base, **E** num texto escolhido ali, ou
*Editar · E* durante a leitura. No alto, o título dele (*Introdução* para o primeiro texto de uma base), *A introdução
da base* (marcado, ele passa a ser o mostrado acima da lista, no lugar do anterior), *Salvar · Ctrl+S* e *Excluir…*. A
fonte fica à esquerda, como você a digita, e a prévia dela à direita, como será lida.

Os botões acima da fonte escrevem no cursor:

- *Título de seção*: `## ` no início da linha;
- *Diagrama da posição do Tabuleiro · Ctrl+D*: a posição da página Tabuleiro agora, desenhada como tabuleiro onde ela
  está (em cinza para uma partida de variante);
- *Link para a partida escolhida · Ctrl+L*: a partida escolhida na lista desta base, senão a partida do Tabuleiro
  quando ela vem desta base, no lance mostrado; a linha sob os botões a nomeia (*A partida escolhida: …*);
- *Link para a posição do Tabuleiro*: palavras que abrem a posição do Tabuleiro, *esta posição*, que você troca na
  fonte pelas suas.

O texto é Markdown: `**bold**`, `*italic*`, `- ` no início de uma linha para uma lista, `## ` para um título,
`![A caption](picture.png)` para uma imagem posta na pasta `texts` da base. Os botões escrevem três marcas próprias do
RookStudio, que outros programas mostram como estão escritas:

```
[diagram 8/8/4k3/8/2K5/8/3P4/8 w - - 0 1]
[%rs game "the game of round 5" "Club 2026" 41 "Duval, Anne" "Lindqvist, Erik" "2026.03.14" "5" 23]
[%rs position "this position" "8/8/4k3/8/2K5/8/3P4/8 w - - 0 1"]
```

um diagrama numa linha própria, uma partida (as palavras dela, a base dela, o número dela, os jogadores, a data e a
rodada, o meio-lance em que ela abre; uma partida cujo número mudou é reencontrada pelos cabeçalhos), e uma posição.
Ctrl+Z desfaz, inclusive o que os botões escreveram.

Ctrl+S salva (*Salvo.*). Esc, ou *Voltar*, sai; com alterações não salvas, pergunta antes ali mesmo: *Salvar e sair ·
Enter*, *Sair sem salvar* ou *Continuar escrevendo · Esc*. *Excluir…* também pergunta (*Excluir “Planos na
Najdorf”?*): *Excluir · Enter* tira o arquivo dele da pasta da base, *Mantê-lo · Esc* o mantém; no cartão da base,
Ctrl+Z o traz de volta.

### Arquivos do gerenciador de arquivos
<!-- en: files-from-the-file-manager b12bbff1 -->

Um duplo clique num arquivo `.pgn`, `.fen` ou `.epd` pode abrir o RookStudio: uma partida no Tabuleiro, várias na
página Bases, lidas sem cópia (*Importar para uma nova base* as copia num só gesto); várias posições são importadas
para uma nova base com o nome do arquivo. Os tipos são escolhidos na primeira execução (`.pgn` marcado), e depois em
*Preferências*, *Arquivos*. No Windows, o RookStudio é registrado nas configurações da sua
conta: ele passa a ser o programa dos tipos que nenhum outro programa tem, e *Abrir com* o oferece para os outros. No
Linux, ele é declarado ao seu ambiente de trabalho (um arquivo desktop nos seus aplicativos, os tipos FEN e EPD), e o
gerenciador de arquivos o oferece: você o escolhe. No macOS, o próprio aplicativo declara os tipos. Um arquivo dado na
linha de comando (`rookstudio game.pgn`) abre da mesma forma.

### A lista de partidas
<!-- en: the-game-list 4351c6a6 -->

A lista dá, de cada partida, o número, os jogadores, o Elo, o resultado, o evento, a data, o código ECO e a duração;
um clique no título de uma coluna a ordena. As grafias de um jogador unidas na tabela de nomes da base (veja [Nomes dos
jogadores](#nomes-dos-jogadores)) aparecem sob o nome do jogador, e sob o mouse o nome diz como a partida o escreve. O
filtro rápido acima aceita palavras livres: jogadores, evento, ano, código ECO, resultado (`carlsen 2024 B90`). ↑ ↓
percorrem a lista e a partida escolhida aparece ao lado, num tabuleiro pequeno com os lances; Enter ou um duplo clique
a abre na página Tabuleiro. Milhões de partidas rolam e são ordenadas na hora. **Partidas**, **Torneios**,
**Jogadores**, **Anotadores**, **Fontes**, **Equipes** e **Temas**, ao lado do nome da base acima da lista (Alt+1 a
Alt+7), alternam entre as partidas dela, os nomes dela e os temas das partidas dela (veja [Jogadores, anotadores, fontes
e equipes](#jogadores-anotadores-fontes-e-equipes), [Torneios e tabelas cruzadas](#torneios-e-tabelas-cruzadas) e
[Temas das partidas](#temas-das-partidas)). A introdução de uma base aparece recolhida acima da lista dela (veja [Os
textos de uma base](#os-textos-de-uma-base)).
*Exportar…*, depois da contagem das partidas, faz da partida escolhida ou das partidas do filtro uma página para
reproduzir, um GIF animado, um PDF ou um arquivo PGN, com os nomes dos jogadores da tabela de nomes escritos nele se
pedido (veja [Exportar e imprimir](#exportar-e-imprimir)). *Extrair exercícios…*, na barra da lista, faz o engine
encontrar em segundo plano as posições destas partidas em que um lance ganha ou salva a partida, uma coleção a resolver
(veja [Exercícios de uma base](#exercícios-de-uma-base)).

### Escolher partidas
<!-- en: choosing-games a168e0d6 -->

Ctrl+clique adiciona uma partida às escolhidas ou a retira, Shift+clique escolhe todas as partidas desde a última
clicada, Espaço a partida sob o cursor, Ctrl+A todas as partidas do filtro; uma barra acima da lista diz quantas estão
escolhidas. O que segue age sobre as partidas escolhidas, senão sobre a partida sob o cursor. **C** as copia para outra
base (ou *Rascunho*), **D** as move, em segundo plano com o progresso. **Del** as exclui: uma partida excluída fica na
base, em cinza, sob o chip *Excluídas* da barra (que as mostra ou oculta), e Enter nela a traz de volta; *Compactar a
base* remove definitivamente as partidas excluídas (veja [Manutenção](#manutenção)). **K** as marca, **E** edita os
cabeçalhos delas, **N** as limpa (veja [Limpar uma partida](#limpar-uma-partida)), **Ctrl+T** as arquiva num tema seu
(veja [Os seus próprios temas](#os-seus-próprios-temas)). Ctrl+Z desfaz a última dessas alterações, e as partidas
copiadas são retiradas da nova base delas.

### Colunas da lista
<!-- en: columns-of-the-list 1411b757 -->

*Colunas…*, acima da lista, mostra ou oculta as colunas que não estão lá por padrão: local, rodada, anotador, abertura,
controle de tempo, notas, Elo médio, a variante (veja [Variantes de xadrez](#variantes-de-xadrez)), os três primeiros
temas da partida (veja [Temas das partidas](#temas-das-partidas)). Cada base guarda as próprias colunas, a ordem e as
larguras delas, como você as deixar.

### Marcas e posições críticas
<!-- en: marks-and-critical-positions 538f0092 -->

As **marcas** de uma partida dizem o que ela é para você: melhor partida, partida decisiva, partida modelo, novidade,
teoria de aberturas, tática, estratégia, final, e uma bandeira laranja. K abre o menu delas sobre as partidas
escolhidas, e um dígito de 1 a 9 põe ou retira uma marca; a coluna *Marcas* as mostra como pontos, e a prévia as
nomeia. Elas são gravadas no PGN da partida como uma tag legível (`[Marks "model novelty"]`), e as medalhas de uma base
ChessBase importada são lidas nela.

Uma **posição crítica** é marcada no Tabuleiro: Alt+K na posição (Ctrl+K, *Marcar esta posição como crítica*). Ela fica
guardada na partida como as setas dela, e a prévia da lista de partidas lista as posições críticas da partida
escolhida.

### Jogadores, anotadores, fontes e equipes
<!-- en: players-annotators-sources-and-teams b0ec75c4 -->

A aba **Jogadores** lista os jogadores da base com as partidas, a pontuação, os ratings e os anos deles; ↑ ↓ escolhem
um, Enter mostra as partidas dele na lista, **D** abre o dossiê dele, **F** a ficha FIDE dele, **N** une outra grafia
do nome dele em *Nomes dos jogadores* (veja [Nomes dos jogadores](#nomes-dos-jogadores)). **Anotadores**, **Fontes** e
**Equipes** listam esses nomes com as partidas deles: Enter mostra as partidas; duas grafias de um mesmo nome são
escolhidas com Ctrl+clique ou Espaço, depois **F** as mescla, e cada partida da outra grafia é regravada com a mantida
(*Manter a outra grafia* as inverte), com Ctrl+Z desfazendo isso.

### Temas das partidas
<!-- en: themes-of-the-games 2a9eea9f -->

**Temas**, a sétima aba acima da lista de uma base (Alt+7, ou Ctrl+K *Temas desta base*), classifica as partidas dela
pelo que acontece nelas: dezoito temas que o RookStudio encontra só pelos lances, sem engine, e uma árvore só sua (veja
[Os seus próprios temas](#os-seus-próprios-temas)).

Na primeira vez em que a aba mostra uma base, as partidas dela são examinadas em segundo plano, nos núcleos que a
máquina deixa livres, com o progresso, *Pausar* e *Cancelar*; os temas encontrados aparecem à medida que chegam. Um
núcleo examina cerca de 165.000 partidas por segundo: uma base de cinco milhões de partidas leva cerca de meio minuto. O
que é encontrado fica guardado ao lado da base, como a tabela de nomes dela, e acompanha as cópias, os backups e as
versões dela; nada é gravado nas partidas. As partidas que uma importação adiciona a uma base cujos temas foram
encontrados são examinadas quando ela termina; as substituídas ou restauradas, na próxima vez em que a aba mostrar a
base; e quando uma nova versão do RookStudio muda as regras, todas as partidas são examinadas de novo. Uma execução
cancelada guarda o que encontrou (*12.000 das 48.000 partidas dela examinadas*, *Examinar as outras*). Uma base em que
outro programa está gravando tem os temas encontrados só para a sessão.

À esquerda, os temas por grupo, cada um com as partidas dele, depois *Seus temas*; ↑ ↓ escolhem um, e a regra de um
tema aparece sob o cursor. No meio, o tema escolhido: as partidas dele e a parcela delas na base, depois como pontuou o
lado que o teve, contra a pontuação das Brancas na base (*O lado que o teve: +512 =401 −397, 54,4 % (a base: 52,8 % para
as Brancas). Com as Brancas 56,1 %, com as Pretas 51,9 %.*), ou, para um tema do tabuleiro inteiro (roques opostos, um
centro aberto, um final…), a pontuação das Brancas nas partidas dele. Depois:

- *Abrir estas partidas · Enter*: a lista só com estas partidas;
- *Buscar com este tema · Ctrl+F*: o painel de busca com o critério *Tema* ajustado nele, para adicionar outros
  critérios;
- *Árvore destas partidas*: a aba Árvore do Tabuleiro nestas partidas, os lances delas a partir da posição dela por
  ano e por rating (veja [A árvore de um filtro, por ano e por Elo](#a-árvore-de-um-filtro-por-ano-e-por-elo)).

| Grupo | Tema | Encontrado quando |
|---|---|---|
| O ataque | Ataque ao rei | Três peças ou mais de um lado, entre elas a dama, atacam as casas em volta do outro rei (onde ele está e ao lado dele) por três lances seguidos, entre os lances 9 e 40 |
| | Roques opostos | As Brancas rocaram numa ala e as Pretas na outra, com as damas ainda no tabuleiro |
| Material entregue | Sacrifício vencedor | Uma captura ou um xeque de um lado com no máximo um peão a menos, depois do qual ele fica com dois peões ou mais a menos durante as duas respostas seguintes do adversário (uma peça menor vale 3, uma torre 5, uma dama 9), seguido de um xeque dele em até dois lances, numa partida que ele ganhou em até vinte lances |
| | Gambito | Nos dez primeiros lances, um lado avançou um peão que foi capturado logo em seguida, e ainda estava com um peão ou mais a menos cinco lances depois |
| Os peões | Peão isolado da dama | Um peão em d4 (d5 para as Pretas) sem peão c nem peão e do seu lado, o outro lado sem peão d mas com um peão c ou e, mantido oito lances seguidos entre os lances 12 e 30 |
| | Carlsbad | d4 contra d5, o lado sem o peão c (com o peão e na casa inicial ou uma casa à frente) contra o lado sem o peão e (com o peão c na casa inicial ou uma casa à frente), por cinco lances seguidos |
| | Bloqueio Maroczy | Peões em c4 e e4 sem peão d, contra um peão d em d6 ou d7, nenhum peão c e nenhum peão e além de e5, por cinco lances seguidos |
| | Ouriço | Peões em a6, b6, d6 e e6 (a3, b3, d3 e e3 para as Brancas) sem peão c, contra peões em c4 e e4 e nenhum peão d, por cinco lances seguidos |
| | Ataque de minoria | Depois de uma estrutura Carlsbad, o lado sem o peão c leva o peão b a b5 (b4 para as Pretas) enquanto d4 ainda está diante de d5 e o peão c do outro lado está na casa inicial ou uma casa à frente |
| As peças | Par de bispos | Um lado mantém os dois bispos contra um adversário que não tem os dois, por dez lances seguidos a partir do lance 11 |
| | Bispos de cores opostas | Cada lado tem um só bispo, em casas de cores opostas, por cinco lances seguidos |
| | Fianqueto | Um bispo na segunda casa do seu cavalo (g2, b2, g7 ou b7), atrás do peão do cavalo avançado uma casa, por cinco lances seguidos |
| O centro | Centro aberto | Nenhum peão nas colunas d e e, por oito lances seguidos entre os lances 9 e 40 |
| | Centro fechado | Os peões d e e das Brancas, cada um bloqueado por um peão preto logo à frente, por oito lances seguidos entre os lances 9 e 40 |
| Sem as damas | Meio-jogo sem damas | Nenhuma dama no tabuleiro desde antes do lance 26, cada lado mantendo duas torres e uma peça menor ou o equivalente (13 em peças), o material igual com diferença de até um peão, por cinco lances seguidos |
| Os finais | Final de torres | Só reis, torres e peões, pelo menos uma torre de cada lado, por dois lances seguidos ou no fim da partida |
| | Final de peças menores | Só reis, bispos, cavalos e peões, pelo menos uma peça menor de cada lado, por dois lances seguidos ou no fim da partida |
| | Final de peões | Só reis e peões, por dois lances seguidos ou no fim da partida |

As regras pedem que um tema dure, para que um erro grave de uma partida rápida não seja lido como um plano: num mês de
partidas do Lichess (CC0, sobretudo blitz), o ataque ao rei foi encontrado em cerca de 3 % delas, um sacrifício vencedor
em 6 %, um fianqueto em 30 %. O ataque ao rei, um sacrifício, um gambito, as formações de peões, o par de bispos e um
fianqueto pertencem ao lado que os teve, e uma partida pode tê-los para os dois lados; os outros temas são do tabuleiro
inteiro.

Em outros lugares: a coluna *Temas* da lista (*Colunas…*) dá os três primeiros temas de cada partida, os encontrados e
depois os seus, e a prévia da partida escolhida uma linha *Temas:*. A aba **Cabeçalhos** da busca tem um critério
*Tema*: *Qualquer*, um tema encontrado, ou um seu; para um tema de um lado, *qualquer resultado*, *o lado que o teve
ganhou* ou *o lado que o teve perdeu*. Uma busca salva o guarda (veja [Buscar](#buscar)). O dossiê de um jogador dá a
pontuação dele por tema (veja [O estilo de um jogador](#o-estilo-de-um-jogador)).

### Os seus próprios temas
<!-- en: your-own-themes f107eada -->

Os seus próprios temas são uma árvore guardada na base, com as cópias, os backups e as versões dela: um tema é uma pasta
de partidas, uma partida pode estar em várias, e um tema pode conter outros.

**Ctrl+T** arquiva partidas num deles: na lista de partidas, as partidas escolhidas, senão a que está sob o cursor
(Ctrl+K *Arquivar num tema… · Ctrl+T*); na página Tabuleiro, a partida mostrada, quando ela vem de uma base sua
(*Arquivar esta partida num tema… · Ctrl+T*). Uma caixa no meio da janela pergunta qual: digite algumas letras de um dos
seus, ou o nome de um novo (*Enter: um novo tema “Planos na Najdorf”*); ↑ ↓ escolhem, Enter as arquiva, Esc sai. A
página então diz quantas foram para onde, e Ctrl+Z (ou *Desfazer · Ctrl+Z*) as tira de novo.

Na aba Temas, sob *Seus temas*:

- **N** (ou *+ Novo tema… (N)*) cria um: o nome dele, depois Enter;
- **F2** (ou *Renomear · F2*) renomeia o tema escolhido;
- arrastar um tema sobre outro o coloca dentro dele, sobre *Seus temas* de volta ao topo; *Um tema dentro dele* cria um
  novo ali;
- **Del** (ou *Remover · Del*) mostra antes o que vai embora (*Remover “Planos na Najdorf” e os 2 temas dentro dele?*):
  Enter o remove, Esc o mantém; as partidas dele ficam na base, e Ctrl+Z traz o tema de volta;
- *Seguir uma busca salva…* faz das partidas dele as que uma busca salva no painel de busca encontra (veja
  [Buscar](#buscar)), encontradas de novo a cada importação, além das arquivadas à mão; *regra* aparece ao lado da
  contagem dele, e *Parar de acompanhá-la* encerra isso. Os critérios da busca são copiados para a base, para que o tema
  vá com ela.

A contagem de um tema é das partidas dele mesmo, não dos temas dentro dele. *Abrir estas partidas*, *Buscar com este
tema* e *Árvore destas partidas* funcionam como para os temas encontrados, e a pontuação do lado é a das Brancas nas
partidas dele. Os seus temas não são marcas: as marcas (melhor partida, novidade…) continuam o que são, uma coluna e um
critério (veja [Marcas e posições críticas](#marcas-e-posições-críticas)). Um torneio ou um arquivo PGN lido sem cópia,
e uma base em que outro programa está gravando, não recebem temas seus: os temas deles ficam como estão.

### Cabeçalhos de muitas partidas
<!-- en: headers-of-many-games b4a371d6 -->

**E** abre os cabeçalhos das partidas escolhidas (ou de um torneio, a partir da aba **Torneios**): cada campo é mantido
como está, substituído por um valor, ou apagado, e os ratings podem ser tirados da tabela dos jogadores (um rating dos
doze meses em torno da partida) ou apagados. Antes que algo mude, as primeiras 300 partidas mostram o que cada uma se
tornaria; *Aplicar* as grava em segundo plano, com Ctrl+Z desfazendo isso. Mais de 1.000 partidas: uma versão da base é
guardada antes (veja [Backups e versões](#backups-e-versões)).

### O relatório de uma base
<!-- en: the-report-on-a-database 5db2774c -->

*Relatório*, sob uma base ou ao lado do filtro rápido da lista (*Relatório deste filtro*), mostra uma página no lugar
da lista: as partidas por ano, os resultados com as proporções deles, o rating médio e a faixa dele, a duração média,
as aberturas mais jogadas (o código ECO com o nome delas), os jogadores e os eventos com mais partidas. Uma abertura
clicada filtra a lista pelo código ECO dela; um jogador ou um evento abre a aba **Jogadores** ou **Torneios**. Abaixo
deles, *A qualidade dos lances* dos dez jogadores mais presentes, pelas partidas analisadas deles, com o resto analisado
com o seu clique (veja [A qualidade dos lances](#a-qualidade-dos-lances); Ctrl+K *Analisar as partidas dos jogadores
deste relatório*). *Exportar como PDF…* e *Página HTML…* fazem dela um arquivo (veja [Exportar e imprimir](#exportar-e-imprimir)); Esc
volta. O Ctrl+K tem *Relatório desta base* e, com um filtro digitado, *Relatório deste filtro*.

### Fichas FIDE
<!-- en: fide-cards cdb94a31 -->

A **ficha FIDE** de um jogador (título, federação, ano de nascimento, id FIDE, ratings clássico, rápido e blitz) é
pedida ao Lichess, que mantém a lista da FIDE, sem conta e só quando você pede: *Ficha FIDE de …*, no menu do clique
direito num nome da lista de partidas ou na prévia da partida. Uma partida que traz o id FIDE do jogador
(*WhiteFideId*, como fazem as transmissões do Lichess) envia esse id; senão, o nome é enviado, e quando vários
jogadores da lista da FIDE se chamam assim, você escolhe qual deles é. A ficha fica guardada no seu perfil para esse
nome: ela aparece então ao passar o mouse sobre o nome, e na prévia. *Em lichess.org* abre lá a página do jogador,
*Dossiê de …* o dossiê dele (veja [O dossiê de um jogador](#o-dossiê-de-um-jogador)). Um jogador associado à lista de
rating da FIDE na tabela de nomes da base mostra no lugar a ficha da lista, sem consultar o Lichess. A ficha também
oferece a foto do jogador e o rating dele mês a mês, cada um pedido ao Lichess quando você pede (veja [A foto e o
histórico FIDE de um jogador](#a-foto-e-o-histórico-fide-de-um-jogador)).

### A foto e o histórico FIDE de um jogador
<!-- en: a-players-photo-and-fide-history cad50461 -->

Uma ficha FIDE (o clique direito num nome, a prévia da partida, **F** na aba Jogadores, Ctrl+K *A ficha FIDE de …*
num dossiê, Enter na lista da FIDE) tem mais duas coisas, cada uma pedida ao Lichess só quando você pede, sem conta, e
nunca durante uma partida sua no Lichess (veja [Jogo limpo](#jogo-limpo)).

**A foto**: ao lado das linhas da ficha, *Mostrar a foto · Lichess, ~5 KB*. Um clique pede ao Lichess a foto que a
ficha FIDE dele indica: um pedido, ou dois para uma ficha que veio da lista da FIDE ou foi guardada por uma versão
anterior (a ficha do Lichess primeiro, para o endereço da foto, depois a foto). É uma pequena imagem WebP, de cerca de
5 KB, guardada no seu perfil ao lado das fichas com o crédito sob ela (*Foto: …*), e nunca enviada a lugar nenhum. *Sem
foto no Lichess* quando não há nenhuma. **Fotos dos jogadores**, na própria ficha: *sob pedido* (o clique acima),
*sempre* (cada ficha mostrada pede a foto ao Lichess sozinha, um pedido por jogador, nunca durante uma partida no
Lichess) ou *nunca* (nenhuma foto mostrada nem pedida; as guardadas ficam no seu perfil).

**O rating FIDE do jogador, mês a mês**: uma curva do rating clássico dele (na cor de destaque), rápido e blitz (mais
claros), os anos embaixo, os ratings de um mês sob o mouse. *Pedir ao Lichess · Enter* pede uma vez ao Lichess os meses
que ele guarda (um pedido com o id FIDE); até lá, a curva tem os meses das listas da FIDE no seu perfil. Ela fica
guardada, e é completada por cada lista da FIDE que você baixar depois, sem que o mês de uma lista substitua nunca um
que o Lichess deu (*Do Lichess, pedido em …; completado pelas listas da FIDE que você baixar*). Um mês do calendário da
FIDE sem rating é uma lacuna na curva, não uma inclinação. Quando o Lichess não responde, a ficha o diz com *Tentar
novamente*; *O Lichess pede para esperar um minuto* quer dizer exatamente isso.

O que sai da máquina: o id FIDE, ou o endereço da foto no servidor de imagens do Lichess, quando você clica (ou, com
*sempre*, quando uma ficha aparece); nada mais, e nada sobre você.

### O dossiê de um jogador
<!-- en: a-players-dossier 479f9e23 -->

O **dossiê** de um jogador reúne o que as suas bases sabem dele. Ele abre a partir do nome do jogador: *Dossiê de …*
no menu do clique direito num nome da lista de partidas, na prévia de uma partida ou numa ficha FIDE; Ctrl+K, *Dossiê:
Duval*; *Preparar uma partida contra* da página Lichess (veja [Preparar uma partida](#preparar-uma-partida)). Ele
aparece no lugar da página, e Esc volta. Ele é refeito a cada vez que abre, a partir das suas bases como elas estão,
em segundo plano com baixa prioridade, com o progresso e *Cancelar* (alguns segundos no máximo, mesmo para um jogador
com milhares de partidas em milhões); nada dele é guardado, exceto a amostra com que o estilo dele é comparado e as
análises das partidas dele, que servem de novo.

As partidas dele são encontradas pela tabela de nomes de cada base (veja [Nomes dos jogadores](#nomes-dos-jogadores)):
todas as grafias de um jogador juntas, em todas as suas bases, exceto as das partidas de uma conta do Lichess ou do
chess.com (*Lichess · nome*, *chess.com · nome*: são as fontes online). Um jogador associado à lista de rating da FIDE é
distinguido dos homônimos pelo id FIDE que as partidas dão, e as partidas jogadas antes de ele poder jogar ficam de
fora. Quando a lista da FIDE tem vários jogadores com esse nome, o dossiê pergunta qual deles, com o de rating
compatível com as partidas sugerido primeiro: ↑ ↓ escolhem, Enter guarda a escolha nas tabelas de nomes, e o dossiê
passa a usar só as partidas desse jogador (Ctrl+Z desfaz; *Agora não* mostra todas as partidas com esse nome).

No alto: o título, a federação, o ano de nascimento e os ratings FIDE do jogador quando ele está associado à lista, e do
que o dossiê é feito: as suas bases, com as partidas e os anos delas, e o Lichess e o chess.com quando marcados. *As
partidas do jogador na lista* as mostra na página Bases; *Imprimir…* faz do dossiê um PDF de poucas páginas, *Página
HTML* uma página própria cujas linhas se reproduzem num tabuleiro (veja [Exportar e imprimir](#exportar-e-imprimir)).
Depois, as abas dele, Alt+1 a Alt+6 (Ctrl+Page Down e Ctrl+Page Up passam de uma à outra):

- **Visão geral**: os primeiros lances dele com as Brancas e a pontuação, as respostas dele com as Pretas aos primeiros
  lances que ele mais enfrenta, o rating dele ao longo dos anos, os resultados contra jogadores mais fortes e mais
  fracos, as estruturas de peões dele, e as suas partidas contra ele (os seus nomes são os de *Preferências › Seus
  nomes*); depois as últimas partidas dele. Um clique abre uma delas na página Tabuleiro com o dossiê como lista: Ctrl+←
  e Ctrl+→ percorrem as partidas dele, e *Voltar ao dossiê* retorna. Abaixo delas, os locais onde ele jogou, num mapa
  (veja [Os locais de jogo](#os-locais-de-jogo));
- **Aberturas**: as linhas dele com as Brancas e com as Pretas, por código ECO, cada uma com as partidas, as vitórias,
  os empates e as derrotas, a pontuação e o último ano em que ele a jogou. Um clique abre a linha na página Tabuleiro,
  com a aba Árvore só nas partidas dele, do lado dele (*Duval, Anne com as Brancas*). Abaixo, as lacunas dos seus
  repertórios contra ele: as linhas que ele joga três vezes ou mais e que os seus repertórios deixam sem resposta, as
  mais frequentes primeiro;
- **Rating e estruturas**: o rating dele ano a ano, a média do Elo que as partidas clássicas dele dão em cada ano (sem
  curva abaixo de três anos), o mais alto e o que diz a lista da FIDE; as estruturas de peões dele no lance 20, como os
  fatos do assistente as nomeiam (nenhuma abaixo de cinco partidas), com um clique mostrando essas partidas na lista e a
  busca por Estrutura partindo dos peões dele; e, quando você revisou partidas dele (Alt+G), a precisão dele em cada
  fase e onde caem os erros claros dele;
- **Estilo do jogador**: os números dele contra a média das partidas das bases, em seis cartões, depois a pontuação dele
  pela força dos adversários, os adversários e os eventos dele (veja [O estilo de um jogador](#o-estilo-de-um-jogador));
- **Qualidade dos lances**: a precisão, a perda e a concordância dele nas partidas analisadas, onde caem os erros dele e
  o que eles lhe custaram, e *Joga como* (veja [A qualidade dos lances](#a-qualidade-dos-lances) e [Joga
  como](#joga-como));
- **Online**, com o Lichess, o chess.com ou ambos marcados: as linhas dele com as brancas e com as pretas nessas
  partidas, um clique abrindo uma como acima; o que ele joga no tabuleiro e em cada site lado a lado, com o nível dele
  lá; as suas partidas online contra ele; e as lacunas dos seus repertórios em todas essas partidas. *Controles de
  tempo* retira um ritmo, ou o recoloca: cada site os conta do seu jeito (5 minutos e 5 segundos por lance são blitz no
  chess.com, rápida no Lichess). É a única aba de um jogador sem partidas nas suas bases.

O que mostra partidas do dossiê na lista (*As partidas do jogador na lista*, uma estrutura, uma linha do estilo dele, um
país) põe *Dossiê* no lugar de *Bases* acima da lista: esse botão, ou Esc, volta ao dossiê.

*+ Lichess…* vincula a conta do Lichess dele a ele, com o vínculo guardado nas tabelas de nomes, e marca a fonte: as
partidas dele do último ano chegam como para uma partida preparada contra ele; um clique no chip da fonte a retira, ou a
recoloca. *+ chess.com…* faz o mesmo com a conta do chess.com dele e os últimos doze meses. Um nome encontrado só nas
partidas de uma conta, um adversário seu no chess.com por exemplo, é tomado por uma conta desse site: o dossiê é feito
das partidas que você tem, e *Os últimos meses dele…* pede as outras ao site. Abaixo de vinte partidas, o dossiê diz que
dá indícios e não tendências. Um jogador sem partidas nas suas bases é avisado disso, com *De uma fonte…*, *+ Lichess…*
e *+ chess.com…* para trazer algumas. Nada sai da máquina, exceto, depois que você marca um site, o que [preparar uma
partida](#preparar-uma-partida) envia. Offline, as fontes mostram as partidas que você tem. Enquanto você joga contra
ele no Lichess, ou por correspondência no chess.com, o dossiê não mostra nada dele.

### O estilo de um jogador
<!-- en: a-players-style b6f18f34 -->

**Estilo do jogador**, a quarta aba do dossiê (Alt+4, ou Ctrl+K *O estilo de Duval*), dá estatísticas das partidas de
um jogador, sem engine, cada uma ao lado da média das partidas das bases do dossiê: em azul o que difere dela mais do
que o acaso explicaria, em cinza o que fica dentro dela. Ela é feita em segundo plano assim que o dossiê fica pronto,
com o progresso e *Cancelar*. Os cartões dela:

- **Resultados e duração**: as partidas decisivas dele, os empates em menos de 25 lances, a duração média das partidas
  dele, e as vitórias dele que chegaram a um final (seis peças ou menos além dos reis e peões, como as revisões dividem
  uma partida);
- **O risco**: os sacrifícios dele por 10 partidas, como a coluna *Marcante* os encontra sem engine (material entregue,
  dois peões ou mais a menos depois da resposta e ainda depois da seguinte, veja [Sacrifícios e
  combinações](#sacrifícios-e-combinações)); os gambitos dele com as Brancas e os roques opostos, pelas regras da aba
  Temas (veja [Temas das partidas](#temas-das-partidas)); as derrotas dele em menos de 30 lances;
- **Trocas e o rei**: as duas damas fora do tabuleiro até o lance 25, o primeiro roque dele, pequeno ou grande, o rei
  dele no centro no lance 20 (sem rocar, na coluna d ou e);
- **Os finais**: com que frequência ele chega a um, a pontuação dele neles, e os finais de torres, de peças menores e de
  peões dele;
- **Repertório do jogador**: as aberturas (códigos ECO, como o dossiê as nomeia pelas posições) a que chegam 80 % das
  últimas 100 partidas dele com cada cor, contra jogadores das mesmas bases com o mesmo número de partidas; o lance em
  que as partidas dele saem das partidas conhecidas, em média: o primeiro depois do qual menos de cinco outras partidas
  da base dele chegam à posição (a árvore de aberturas dela, contando as outras partidas do próprio jogador); as
  aberturas com nome que ele jogou com uma cor pela primeira vez nos últimos doze meses (não comparadas);
- **Por tema**: a pontuação dele nas partidas de um tema da aba Temas (*Roques opostos*, ou *Peão isolado da dama, dele*
  quando ele o teve), primeiro os temas cuja pontuação se destaca da das outras partidas dele, depois os mais
  encontrados, cinco no máximo.

Abaixo deles, **Pela força do adversário**: a pontuação dele contra adversários 200 pontos ou mais abaixo dele, 100 a
199 abaixo, até 100 de diferença, 100 a 199 acima, e 200 ou mais acima, contra a pontuação que a tabela da FIDE espera
para a diferença de rating de cada partida (B.02 8.1.2, sem o limite de 400 pontos), com um veredito contra adversários
mais fortes e contra mais fracos: *acima da pontuação esperada*, *como esperado*, *abaixo da pontuação esperada*, ou
*poucas partidas para dizer*. As faixas seguem os ratings de cada partida, e não valores fixos: elas se leem da mesma
forma para um jogador de clube e para um grande mestre, e não misturam os anos em que um jogador era mais fraco com
aqueles em que era mais forte. Depois, **Adversários e eventos do jogador**: os que ele mais enfrentou, os eventos dele,
as edições de um evento juntas (*Autumn Open · 6 vezes · 54 partidas*).

Cada linha abre as partidas dela na lista da base delas (um menu pergunta qual quando estão em várias), e Esc nessa
lista volta ao dossiê.

**A média** é a de uma amostra das partidas com relógio das bases: no máximo 5.000 de cada ritmo, de no máximo 3
milhões de partidas examinadas, numa ordem própria, a mesma a cada execução; as partidas do próprio jogador, as
partidas por correspondência, as partidas a partir de uma posição montada e as partidas sem lances ficam de fora. Ela é
ponderada pelos ritmos e pelas cores das partidas do jogador: uma partida blitz dele é comparada com partidas blitz, os
números dele com as Brancas com os das Brancas. A amostra é feita uma vez e guardada para os próximos dossiês das
mesmas bases; nada sai da máquina.

**Azul ou cinza**: um número fica em azul quando a diferença dele para a média é maior que a margem de 95 % dele: um
teste de proporções para uma parcela, um intervalo t para uma média, os dois contando a incerteza da própria amostra; a
amplitude do repertório contra um intervalo de predição t de 10 a 60 jogadores das mesmas bases. Abaixo de 30 partidas
com relógio, nada é comparado: os números dele aparecem sozinhos. Em muitas partidas, uma pequena diferença fica azul:
o azul diz que uma diferença não é acaso, não que ela é grande.

**Uma pontuação é comparada com a dele mesmo**: as linhas que são uma pontuação (*Pontuação do jogador nelas*, *Por
tema*) são comparadas com a pontuação dele nas outras partidas, nos mesmos ritmos e cores (*69 %*, *outras partidas
78 %*), não com a média das bases, acima da qual um jogador forte fica em toda parte. O teste é um intervalo t da
diferença a 95 %, cada grupo com a própria dispersão, um empate valendo meio, a partir de 30 partidas em cada grupo; a
dica da linha o diz, com a média das bases a título de informação. A pontuação de um sacrifício vencedor continua
comparada com a das bases: a regra dele a torna 100 %.

Enquanto você joga contra ele no Lichess, a aba não mostra nada dele, como o resto do dossiê (veja [Jogo
limpo](#jogo-limpo)).

### A qualidade dos lances
<!-- en: the-quality-of-the-moves f82440ac -->

**Qualidade dos lances** resume as partidas analisadas de muitos jogadores: a precisão deles, a perda média deles, com
que frequência eles jogaram o lance da análise, os erros graves deles. Ela está em três lugares do espaço Xadrez:

- a tabela cruzada de um torneio: *Qualidade dos lances*, a alternativa ao lado de *Tabela cruzada* (Alt+2); a quinta
  aba de um torneio por equipes (Alt+5), a terceira de um mata-mata (Alt+3);
- o relatório de uma base ou de um filtro: a seção *A qualidade dos lances* dele, para os dez jogadores mais presentes
  (veja [O relatório de uma base](#o-relatório-de-uma-base));
- o dossiê de um jogador: a quinta aba dele (Alt+5, ou Ctrl+K *Qualidade dos lances: Duval*), com onde caem os erros
  dele e o que eles lhe custaram.

Uma linha por jogador, ↑ ↓ escolhendo uma: *Analisadas* (*7 de 9*, as partidas dele aqui com uma análise); *Precisão*,
a fórmula do Lichess como a revisão de uma partida a dá, a média das partidas dele; *Perda*, a perda média por lance em
centésimos de peão; *Concordância*, a parcela dos lances dele que são a primeira escolha da análise, nos lances para os
quais a análise de um engine dá um melhor lance (as avaliações próprias de uma partida não dão nenhum); *?? /100*, os
erros graves dele por 100 lances (um lance que perde 30 pontos de chances de vitória, como a revisão o julga, veja
[Analisar uma partida inteira](#analisar-uma-partida-inteira)); e *Joga como* (veja [Joga como](#joga-como)). Um
clique num nome, ou **D** na linha escolhida, abre o dossiê dele.

**O que já está analisado serve primeiro**: as revisões guardadas no seu perfil (as do Tabuleiro, as das filas, as
desta análise: um só depósito, para que uma partida analisada aqui abra revisada no Tabuleiro); depois as avaliações
próprias de uma partida (`[%eval]`: a análise do Lichess, a de uma transmissão) quando elas avaliam pelo menos 9 de cada
10 lances, contadas à parte (*11 pelas próprias avaliações*). Uma partida com avaliações só em alguns lances é
analisada pelo engine, deixando de lado as próprias. As partidas que alguém pediu ao Lichess para analisar são muitas
vezes as piores do jogador: medido nas partidas do Lichess, 0,7 a 3,8 pontos de precisão abaixo das outras dos mesmos
jogadores. Um número lido só delas não favoreceria ninguém. Ficam de fora: as partidas em andamento, sem lances, de uma
variante ou de Chess960; uma partida em duas bases conta uma vez.

**O resto é analisado aqui**, com o seu clique: *Analisar as 42 partidas que não estão analisadas · Gaia 4.5.1, 0,3 s
por lance, 8 núcleos · cerca de 12 min*, depois *Começar · Enter*. *Trocar o engine ou o tempo…* escolhe o engine (no
início, o engine de análise do Tabuleiro) e o tempo por lance: *0,3 s*, *1,3 s* ou *5 s*, as passadas da revisão até
320.000, 1.280.000 ou 5.120.000 nós por posição, um núcleo cada (o tempo indicado é o de um núcleo de mil nós por
milissegundo). Ela roda em segundo plano, nos núcleos que os torneios deixam livres, como as filas, algumas partidas de
cada vez, com *Pausar* e *Cancelar*: primeiro a leitura do Maia-3 para *Joga como*, a parte mais barata, depois a do
engine. Ela espera enquanto você joga uma partida no Lichess, e enquanto a análise do Tabuleiro roda. As tabelas se
preenchem à medida que as partidas chegam; cada análise fica, uma por partida, como uma revisão, e o que foi feito fica
depois de *Cancelar*. Uma análise serve aos três lugares: as partidas de outro lugar se juntam à que está em andamento
(*Adicionar 12 partidas daqui à análise*). O Ctrl+K também a inicia: *Analisar as partidas deste torneio*, *deste
filtro*, *dos jogadores deste relatório*.

**Onde caem os erros dele**, no dossiê: a precisão dos lances dele em cada caso, com os lances e as partidas sob o
cursor:

- *Por fase*: abertura, meio-jogo, final, como a revisão divide uma partida;
- *Pela posição*: aguda (um só lance segura, ou a avaliação oscila de uma profundidade para a outra) ou calma, medida só
  onde a revisão do Tabuleiro mediu o quanto a partida era difícil (veja [Quão difícil foi jogar a
  partida](#quão-difícil-foi-jogar-a-partida));
- *Contra*: jogadores mais fracos ou mais fortes, com 100 pontos de rating ou mais de diferença na partida;
- *Quando ele está*: ganhando (+2,00 ou mais para ele antes do lance), igual (−0,50 a +0,50) ou perdendo (−2,00 ou
  menos); as posições intermediárias não entram em nenhum.

**O que eles lhe custaram**: as partidas em que ele teve +2,00 ou mais antes de um dos lances dele e não ganhou, e os
pontos perdidos assim (½ por um empate, 1 por uma derrota). *Vê-las* as lista; um clique abre uma delas no lance que
mais devolveu de uma posição ganha, com as outras como a lista do Tabuleiro (Ctrl+← e Ctrl+→).

**Estatísticas, nunca uma suspeita**: estes números não provam nada sobre como uma partida foi jogada. A concordância
com um engine depende do engine, do tempo dele e do tipo de posição: a concordância de um jogador forte é alta em
posições tranquilas, onde os bons lances são evidentes; nenhum limiar separa o jogo honesto de qualquer outra coisa; e
poucas partidas dizem pouco (abaixo de 20, o dossiê diz *indícios, não tendências*). A concordância é mostrada, nunca
interpretada, e nada de uma partida online em andamento é lido.

### Joga como
<!-- en: plays-like a54d0767 -->

**Joga como** estima o rating de um jogador pelos lances dele: o rating em que o Maia-3 (a rede 5M, qualquer que seja a
rede que a página Jogar usa) acha os lances dele mais prováveis, calibrado em partidas do Lichess de ratings conhecidos
(a base do Lichess, CC0, novembro de 2026). É uma estimativa, não uma medida: sempre com a margem de 95 %, a escala e
as partidas dela (*≈ 2.280 ± 220, um rating de rápidas do Lichess, em 212 partidas*). Não precisa de nenhuma análise de
engine.

As partidas lidas: pelo menos 20 de uma mesma classe de ritmo; xadrez padrão a partir da posição inicial, 30
meios-lances ou mais; o rating do adversário conhecido (o Maia-3 lê um lance com os ratings dos dois jogadores: uma
partida sem ele é contada e indicada, e fica de fora). A blitz (a base mais 40 vezes o incremento, de 179 a 478 s) dá
*um rating de blitz do Lichess*; as partidas mais lentas (a partir de 479 s, ou sem controle de tempo: sobretudo
partidas presenciais) *um rating de rápidas do Lichess*; as partidas bullet e por correspondência não são estimadas. Um
jogador com 20 partidas de cada uma recebe as duas linhas.

**A margem dela**: cerca de ± 390 em blitz; em ritmo mais lento, ± 250 com 20 partidas, descendo a ± 220 com 200
(jogadores de um mesmo rating diferem tanto assim, seja qual for o número de partidas deles); uma vez e meia mais larga
abaixo de 1.200. Além dos ratings medidos (600 a 2.700 em blitz, 700 a 2.500 em ritmo mais lento), ela indica o limite
(*acima de 2.500*). **Os limites dela**: medida em partidas online de jogadores que jogam muito; as partidas
presenciais, em ritmo ainda mais lento, não foram medidas; acima de 2.400 ela dá cerca de 100 pontos a mais, e poucos
jogadores fortes foram medidos em ritmos lentos.

**O 5M**: sem ele, nada recorre à precisão no lugar. A *Qualidade dos lances* do dossiê oferece o download dele ali
mesmo, o da página Jogar: 21 MB do Hugging Face, sob a licença AGPL-3.0, verificado na chegada, nunca baixado sozinho
(veja [Um adversário de estilo humano](#um-adversário-de-estilo-humano)). O que sai da máquina: esse download, com o
seu clique; as partidas são lidas na máquina.

Numa tabela cruzada, a coluna aparece quando um jogador tem ali 20 partidas de uma mesma classe; senão, o dossiê dele
(D) a dá em todas as partidas dele. Cada lado de uma partida custa cerca de 4,4 s de um núcleo (sete avaliações por
lance), lido uma vez e guardado ao lado da análise da partida, sob o nome da rede: outra rede os lê de novo.

### Os locais de jogo
<!-- en: the-places-played 99ee55d8 -->

Onde foram jogadas as partidas de um jogador, ou as de uma base, num mapa desenhado pelo RookStudio:

- no dossiê de um jogador, um cartão da *Visão geral*: *Os locais de jogo*, os países dele sombreados pelas partidas, a
  lista deles ao lado, os três com mais partidas (*França 212 · Alemanha 87 · Espanha 40 · 9 outros países*);
- na aba *Torneios* de uma base, *Mapa · M* (ou **M**) põe o mapa no lugar da lista: as partidas dela por país, com as
  partidas e os torneios deles; M de novo traz a lista de volta.

O Ctrl+K tem *Os locais de jogo* para os dois. Um país sob o mouse diz as partidas dele; um clique nele, no mapa ou na
lista, mostra essas partidas na lista de partidas (Esc volta ao dossiê quando vieram de lá).

O país de uma partida é lido do `Site` dela: um código no fim (*Paris FRA*, *London (ENG)*), primeiro as federações da
FIDE, depois os códigos de país do mapa, senão o nome de um país, em inglês ou como o país o escreve (*España*,
*Schweiz*); senão, da tag `EventCountry` do evento dela. Inglaterra, Escócia e País de Gales contam como Reino Unido,
FRG e GDR como Alemanha; URS, TCH, YUG, SCG e INT não dão nenhum, já que esses países correspondem a vários dos de
hoje. Uma partida cujo local não indica país (online, ou uma cidade sozinha) é contada à parte (*42 partidas sem
país*).

O mapa é do Natural Earth (domínio público), distribuído com o programa: nenhum bloco de mapa é baixado, nada é pedido
online. Os países pequenos demais para a escala dele são pontos na capital deles.

### Torneios e tabelas cruzadas
<!-- en: tournaments-and-crosstables 07feea90 -->

*Torneios*, ao lado de *Partidas* acima da lista de uma base, mostra os torneios dela: as partidas de um evento, do
local e do ano dele (um torneio de dezembro a janeiro continua sendo um só; o mesmo evento em dois lugares, cada um com
jogadores próprios, dá dois). As partidas online, que não compartilham nenhum evento com rodadas indicadas, não estão
em nenhum: uma base delas diz que não tem torneio e oferece *Partidas*. Cada torneio dá o sistema, os jogadores, as
rodadas, o Elo médio dos jogadores e as partidas, *286 de 288* em laranja quando faltam partidas. A lista é ordenada
pelo Elo médio; um clique num cabeçalho a ordena de outro jeito, e o filtro dela (Ctrl+L) aceita palavras do evento, do
local ou do ano. A lista de uma base grande é feita em segundo plano com o progresso (alguns segundos para dez milhões
de partidas), e guardada até a base mudar. *Mapa · M* (ou **M**) mostra as partidas da base por país no lugar da lista
(veja [Os locais de jogo](#os-locais-de-jogo)).

O sistema é deduzido das partidas: todos contra todos quando cada um jogou com cada um (todos contra todos em dois
turnos quando cada par se enfrentou duas vezes), torneio por equipes quando as partidas dão equipes que se enfrentam em
matches (veja [Torneios por equipes](#torneios-por-equipes)), mata-mata quando os pares jogam várias partidas numa
rodada (veja [Mata-matas](#mata-matas)), suíço caso contrário; *?* quando ele não tem certeza (um par se enfrentou mais
vezes do que o sistema permite, partidas faltando num grupo tão pequeno quanto o de um todos contra todos). Um clique no
sistema o muda, guardado para o torneio. Ctrl+K *Tabela cruzada deste torneio* abre a tabela cruzada do torneio da
partida escolhida na lista, senão da partida do Tabuleiro.

Um clique num torneio, ou Enter, abre a **tabela cruzada** dele no lugar da lista, e Esc volta; Ctrl+K também abre uma
(*Tabela cruzada: Autumn Open*). Os jogadores dela são os da tabela de nomes da base (veja [Nomes dos
jogadores](#nomes-dos-jogadores)): todas as grafias de um jogador juntas. As partidas que vieram duas vezes de duas
fontes (os mesmos jogadores com as mesmas cores, rodadas que podem ser uma só) contam uma vez, e a rodada de cada
partida é lida da tag Round dela (*9.2*: rodada 9, tabuleiro 2).

- A tabela cruzada de um todos contra todos tem uma célula para cada adversário: 1, ½ ou 0 (um resultado para cada
  turno num todos contra todos em dois turnos), + e − para um W.O.; depois os pontos, os desempates, as vitórias, a
  performance e a variação de rating.
- A de um suíço tem os números iniciais, pelo rating, depois uma célula para cada rodada: *4p½* é um empate contra o
  número 4, com as Pretas; *folga*, o único jogador sem emparceiramento na rodada (os pontos de uma vitória,
  a regra da FIDE para uma folga atribuída pelo emparceiramento); *–*, uma rodada sem partida. Os dez primeiros
  aparecem, com as partidas entre eles na cor de destaque; *Todos os jogadores* mostra os outros.

Um clique numa partida a abre na página Tabuleiro, com as partidas do torneio como lista (Ctrl+← e Ctrl+→, *Voltar à
tabela cruzada*); um clique num nome abre o dossiê do jogador (veja [O dossiê de um jogador](#o-dossiê-de-um-jogador)).
A performance e a variação de rating dizem como foram calculadas sob o mouse. *Imprimir…* faz da tabela cruzada um PDF
em páginas paisagem, com todos os jogadores listados, e *Página HTML* uma página própria (veja [Exportar e
imprimir](#exportar-e-imprimir)). *Qualidade dos lances*, ao lado de *Tabela cruzada* (Alt+1 e Alt+2), mostra no lugar
dela a precisão, a perda e a concordância dos jogadores nas partidas do torneio (veja [A qualidade dos
lances](#a-qualidade-dos-lances)).

Acima da tabela cruzada, uma linha para cada coisa errada nos dados, com o que a corrige:

- **partidas faltando** (um par de um todos contra todos que não se enfrentou, dois jogadores de um suíço sem partida
  numa rodada) contam como "?", e os pontos, os desempates e as variações de rating que as leem dizem "?".
  *Procurá-las nas suas outras bases* as encontra com outras grafias, *Copiá-la para este torneio* adiciona uma, com o
  evento, o local e os jogadores escritos como os do torneio (Ctrl+Z a retira de novo); *Definir os resultados à mão*
  dá a cada uma o seu resultado, como faz um clique num "?", guardado com o torneio no seu perfil, sem mudar a base;
- **um jogador com dois nomes**: dois nomes que podem ser de um só jogador, nunca emparceirados entre si, com as
  rodadas separadas; *Uni-los* os junta na tabela de nomes (Ctrl+Z desfaz);
- **partidas que vieram duas vezes**: *Mesclá-las* mantém cada uma como uma só partida, com os campos mais completos de
  cada fonte, como fazem as duplicadas da manutenção (Ctrl+Z desfaz); as que têm lances ou resultados diferentes são
  mostradas na lista em vez disso;
- **um W.O.**: um resultado decisivo sem lances (um PGN não tem palavra para isso) conta nos pontos, não na performance
  nem na variação de rating;
- **um sistema incerto**: um clique o escolhe.

Uma transmissão acompanhada também tem tabela cruzada: *Tabela cruzada*, ao lado da classificação na coluna do
mosaico, a mostra no lugar dos tabuleiros (*O mosaico*, ou Esc, os traz de volta). Ela é feita das rodadas que o
RookStudio acompanha e das que ele guardou na base *Transmissões*: ● uma partida em andamento (um clique a acompanha
na página Tabuleiro), · uma partida por vir, os pontos, as partidas jogadas e a variação de rating até agora. A
classificação do próprio Lichess fica ao lado dela, e nada mais é pedido ao Lichess para ela; uma transmissão por
equipes mantém a classificação por equipes do Lichess, ao lado das abas de um torneio por equipes ou de um mata-mata
quando as partidas dela formam um.

### Torneios por equipes
<!-- en: team-events 040f9010 -->

Um torneio cujas partidas dão as equipes dos jogadores (`WhiteTeam` e `BlackTeam`) e formam matches, duas equipes se
enfrentando em dois tabuleiros ou mais numa rodada, cada uma sem enfrentar nenhuma outra equipe nessa rodada, é um
**torneio por equipes**: a lista de torneios diz *torneio por equipes*, e um clique nele, ou Enter, abre a tabela
cruzada dele no lugar da lista, e Esc volta. Um aberto cujas partidas dão os clubes dos jogadores não forma matches e
continua sendo um suíço; um torneio por equipes lido de forma errada é corrigido com um clique no sistema dele, como
para os outros (veja [Torneios e tabelas cruzadas](#torneios-e-tabelas-cruzadas)). As grafias das equipes são unidas
como as dos jogadores.

O tabuleiro de uma partida é a tag `Board` dela, senão é lido da rodada dela (*5.2*: rodada 5, tabuleiro 2), contado a
partir do primeiro tabuleiro do match quando a numeração dos tabuleiros continua ao longo da rodada (*3.5* a *3.8* para
um segundo match de quatro tabuleiros); uma partida sem tabuleiro fica com o primeiro que sobrar. Um match cujos
resultados não são todos conhecidos só é decidido quando a vantagem é maior que as partidas que faltam.

A tabela cruzada dele tem quatro abas, Alt+1 a Alt+4, e, para um torneio de uma base, uma quinta, *Qualidade dos lances*
(Alt+5, veja [A qualidade dos lances](#a-qualidade-dos-lances)):

- **Equipes**: a classificação, por pontos de match (2 por match ganho, 1 empatado, 0 perdido; outros programas os
  chamam de pontos de equipe), depois pontos de tabuleiro (os pontos das partidas da equipe, também chamados de pontos
  de partida), depois o Sonneborn-Berger das equipes (os pontos de match de cada adversário vezes os pontos de tabuleiro
  feitos contra ele, a regra da Olimpíada sem o corte dela); um empate que persiste divide as posições, e *?* indica um
  match ainda não decidido. A equipe escolhida, com um clique ou as setas, mostra os matches dela rodada a rodada e os
  jogadores dela com as partidas, os pontos e a performance; um clique num match o abre em *Matches*;
- **Matches**: rodada a rodada, as partidas de cada match tabuleiro a tabuleiro, a primeira equipe (com as Brancas no
  primeiro tabuleiro) à esquerda, um ponto para a cor de cada jogador; Enter ou um clique abre a partida na página
  Tabuleiro, com as partidas do torneio como lista;
- **Tabuleiros**: os jogadores de cada tabuleiro, a melhor performance primeiro (a da FIDE, nas partidas deles contra
  adversários com rating);
- **Jogadores**: a tabela cruzada dos jogadores rodada a rodada (*4p½*: contra o número 4, com as Pretas, um empate),
  com a equipe deles.

Um clique no nome de um jogador abre o dossiê dele. As partidas sem duas equipes ficam de fora e são indicadas (*3
partidas sem equipe, fora da tabela cruzada*), com *Vê-las* mostrando-as na lista; elas ficam na tabela cruzada dos
jogadores. *Imprimir…* e *Página HTML* dão a classificação, os matches tabuleiro a tabuleiro, os tabuleiros e a tabela
cruzada dos jogadores (veja [Exportar e imprimir](#exportar-e-imprimir)). Uma transmissão acompanhada cujas partidas
formam um torneio por equipes mostra as mesmas abas, com a classificação por equipes do próprio Lichess ao lado.

### Mata-matas
<!-- en: knockouts 71f1f5e7 -->

Um torneio cujos pares jogam várias partidas numa rodada é um **mata-mata**: a lista de torneios diz *mata-mata*, e a
tabela cruzada dele abre no lugar, como as outras. Um match são as partidas de dois jogadores numa rodada. As partes
dele são os controles de tempo dele, sendo um mais curto um desempate (*Partidas clássicas*, *Desempate rápido*,
*Desempate blitz*), senão as partidas principais dele e as de uma sub-rodada (*3.1.3* depois de *3.1*), depois um
armageddon, reconhecido pela palavra *armageddon* no evento ou na rodada dele, ou pelos relógios (o primeiro relógio das
Brancas acima do das Pretas em pelo menos 30 segundos e em pelo menos um décimo do tempo das Brancas: as partidas
precisam dar o `[%clk]` delas).

Quem avança, nesta ordem: o jogador à frente na primeira parte que não terminou empatada; senão as Pretas de um
armageddon empatado; senão quem joga uma rodada posterior (*joga a rodada seguinte*). Um jogador cujo primeiro match vem
depois da primeira rodada tem uma *folga* nas rodadas anteriores, o que também cobre um match cujas partidas não estão
na base (*Nenhuma partida nesta rodada: uma folga, ou as partidas dela não estão na base.*); um match com resultados
faltando está *não terminado*, e um match empatado sem mais partidas, *empatado, não decidido*.

A tabela cruzada dele tem duas abas, Alt+1 e Alt+2, e, para um torneio de uma base, uma terceira, *Qualidade dos
lances* (Alt+3, veja [A qualidade dos lances](#a-qualidade-dos-lances)):

- **Chave**: uma coluna por rodada (*Quartas de final*, *Semifinais*, *Final* quando o número de matches cai pela metade
  a cada rodada, senão *Rodada 3*), um cartão por match com o placar de cada parte, o jogador classificado em verde.
  ↑ ↓ escolhem um match da rodada, ← → vão ao match de onde vêm ou para onde vão os jogadores dele, e um clique também
  escolhe um. Sob a chave, o match escolhido: quem avança e como, cada parte com o placar e as partidas dela (*partida
  1*, *partida 2*…), um clique abrindo uma delas na página Tabuleiro; Enter abre a primeira partida dele;
- **Jogadores**: a tabela cruzada dos jogadores rodada a rodada, com as partidas de desempate deles.

As partidas cuja rodada não indica nada ficam fora da chave e são indicadas, com *Vê-las* mostrando-as. *Imprimir…* e
*Página HTML* dão as rodadas dele match a match. Uma transmissão acompanhada cujas partidas formam um mata-mata mostra as
mesmas abas.

### Desempates, performance e variação de rating
<!-- en: tie-breaks-performance-and-rating-change 18737372 -->

Os desempates ordenam os jogadores com os mesmos pontos, um depois do outro: os da FIDE por padrão, com a linha acima
da tabela dizendo quais. O regulamento de desempates atual da FIDE (C.07, em vigor desde 1º de março de 2026) não
recomenda nenhum para um sistema, então o RookStudio usa os dos próprios eventos da FIDE: para um todos contra todos,
como o Torneio de Candidatos de 2026, Sonneborn-Berger, as vitórias, o confronto direto; para um suíço, como o Grand
Swiss de 2025, o rating médio dos adversários corte 1, Buchholz corte 1, Buchholz, o confronto direto (sem o rating
médio quando um jogador não tem rating, como pede o C.07). Um clique num desempate, nessa linha ou no cabeçalho dele, o
coloca em primeiro, o move, o substitui ou o remove; *+* adiciona um; *Os da FIDE…* repõe os deles. A ordem fica
guardada para o torneio.

Eles são os da FIDE: confronto direto, vitórias (contam as vitórias por W.O. e as folgas que valem uma vitória),
partidas ganhas, partidas com as Pretas, vitórias com as Pretas, pontuação progressiva, Buchholz, Buchholz corte 1,
Buchholz mediano, Sonneborn-Berger, Koya, o rating médio dos adversários (também com corte 1) e a performance. Num
suíço, uma rodada sem partida conta no Buchholz e no Sonneborn-Berger como diz a FIDE (C.07, artigo 16): como contra
um adversário com a mesma pontuação do jogador, no máximo um empate por rodada (no máximo a pontuação do adversário
previsto para um W.O.), e as rodadas de um jogador depois de se retirar contam como empates para os adversários dele.

A **performance** é a da FIDE: o rating médio dos adversários com rating enfrentados no tabuleiro, mais a diferença que
a tabela da FIDE dá à pontuação nessas partidas (arredondada ao centésimo). A **variação de rating** é a fórmula da
FIDE: para cada partida jogada no tabuleiro contra um adversário com rating, a pontuação menos a pontuação esperada pela
tabela da FIDE (uma diferença contada como 400 no máximo, abaixo de 2650), vezes K. K é o do próprio jogador na lista
de rating da FIDE quando ele está associado a ela na tabela de nomes e a lista é do ano do torneio ou do seguinte (veja
[A lista de rating da FIDE](#a-lista-de-rating-da-fide)); senão, as regras da FIDE o dão: 40 até o fim do ano em que ele
faz 18 anos enquanto estiver abaixo de 2300, 10 a partir de 2400, 20 nos outros casos, menor quando 700 seria
ultrapassado no total das partidas dele. Um torneio rápido ou blitz segue as regras de rápido e blitz da FIDE. Um W.O.
conta só nos pontos.

### Buscar
<!-- en: searching 1c0d083e -->

*Buscar* (Ctrl+F) abre o painel de busca ao lado da lista, em sete abas (Ctrl+Page Down e Ctrl+Page Up passam de uma
à outra); a lista acompanha cada critério enquanto ele é digitado:

- **Cabeçalhos**: um jogador e a cor dele, o adversário, o evento, os anos, os códigos ECO, o Elo mínimo dos dois
  jogadores, o resultado, a variante de xadrez (xadrez padrão, Chess960 ou uma das variantes do Lichess, veja [Variantes
  de xadrez](#variantes-de-xadrez)); as palavras dos comentários (*todas as palavras* ou *uma delas*, *Palavras
  inteiras* ou não, sem contar acentos e maiúsculas), partidas *Com* comentários, variantes ou um símbolo escolhido na
  lista, o anotador e a rodada, o número mínimo e máximo de lances, o *Elo médio* mínimo dos dois jogadores, as
  *Surpresas* (o jogador de Elo mais baixo venceu por pelo menos tantos pontos, 200 de início), e o material *No fim*
  (um final de torres, de damas, de peças menores ou de peões, bispos de cores opostas); o *Tema* das partidas,
  encontrado pelo programa ou seu, com o resultado do lado que o teve (veja [Temas das partidas](#temas-das-partidas));
  *Só partidas danificadas*;
- **Posição**: a posição da página Tabuleiro, ou uma montada (*Posicionar as peças…*): as partidas dela são
  encontradas em segundo plano, e as que não podem chegar a ela (pelos peões, pelo material) ficam de fora sem ser
  reproduzidas; *Entre os lances* e *Nas variantes também* (as escritas nas partidas anotadas, uma partida encontrada
  ali abrindo no ponto onde a sua variante se separa da partida), como para as peças de um padrão;
- **Material**: uma predefinição (finais de torre, sem damas, o par de bispos contra bispo e cavalo, uma dama contra
  duas torres) ou as peças de cada lado contadas (`2`, ou `0-2`), por um número mínimo de meios-lances;
- **Padrão**: peças colocadas no tabuleiro com o mouse (um clique coloca a peça escolhida, outro clique a retira;
  Shift e um clique, uma casa vazia; as outras casas, qualquer coisa), *As brancas só têm estes peões*, três exemplos,
  e condições além deles: o que ataca, defende ou crava o quê, uma linha de lances (veja [Padrões](#padrões));
- **Manobra**: a rota de uma peça, como um cavalo que passa por b1, d2, f1, g3 (veja [Manobras](#manobras));
- **Estrutura**: os peões da página Tabuleiro, exatamente ou a um ou dois peões de diferença (veja [Estruturas de
  peões](#estruturas-de-peões));
- **Caráter**: os peões e os bispos de uma posição, num momento da partida (veja [O caráter dos peões e dos
  bispos](#o-caráter-dos-peões-e-dos-bispos)).

Cada busca dá suas partidas e seu tempo; *Adicionar ao filtro* e *Tirar do filtro* as combinam, *Ver na lista*
(Enter) mostra o resultado, *Limpar tudo* recomeça. As buscas definidas se somam: um padrão, e um material, e
cabeçalhos. Uma busca que reproduz as partidas (um padrão, uma rota, uma estrutura) continua em segundo plano com o
progresso e *Cancelar*; as primeiras partidas que ela encontra já estão na lista, e uma busca cancelada as mantém, com
*Retomar (só o resto)* buscando as partidas a que ela não tinha chegado. Enquanto a base está recebendo uma importação,
uma busca cobre as partidas já gravadas, e é refeita sozinha no fim.

A lista mostra então cada partida na posição encontrada, numa coluna *Encontrada em* (o lance que levou até ela): Enter
ou um duplo clique abre a partida nesse lance, assim como a partida seguinte ou anterior da lista a partir da página
Tabuleiro.

*Salvar esta busca…* a nomeia pelos critérios dela (um padrão, pelo nome da predefinição dele). São os critérios que
ficam guardados, não as partidas, para qualquer base (as novas partidas dela são encontradas da próxima vez); as buscas
salvas aparecem no alto do painel, onde um clique aplica os critérios delas e o botão direito renomeia ou exclui uma, e
no Ctrl+K (*Busca: …*, ou *Padrão: …* para um padrão sozinho).

### Padrões
<!-- en: patterns 5821a112 -->

A aba **Padrão** diz o que vale numa posição: primeiro as peças no tabuleiro pequeno, depois condições, uma por linha,
todas verdadeiras ao mesmo tempo. Um clique numa palavra de uma linha a muda: as peças (um cavalo branco, a dama preta
ou uma torre preta, qualquer peça preta, em casas ou em qualquer lugar), o verbo (*está em*, *ataca*, *defende*, *crava
… contra …*, *está en prise*, *é passado*, e os contrários deles), a vez de jogar, o xeque, o mate. *+ Uma condição*
adiciona uma, × a retira. *A mesma peça da linha 1*, no menu das peças, faz duas linhas falarem de uma só peça: um
cavalo que ataca o rei, e o mesmo cavalo que ataca a dama ou uma torre, é um garfo.

As predefinições montam um padrão inteiro: *Garfo de cavalo*, *Cravada no rei*, *Mate do corredor*, *Ataque duplo da
dama*, *Sacrifício em h7*, *Peão passado protegido*; elas também estão no Ctrl+K (*Padrão: Garfo de cavalo*), na base
escolhida.

A opção *depois… (uma linha)* adiciona uma linha de posições depois da primeira: cada passo é um lance ("o bispo branco
captura em h7 com xeque") ou uma posição, no meio-lance seguinte ou em até tantos meios-lances (*cada passo no
meio-lance seguinte*, *em até 3 meios-lances*). Um lance também pode ser jogado no tabuleiro pequeno (*+ Um passo*, *um
lance jogado no tabuleiro pequeno*: um clique na peça, depois na casa dela). Em cada partida, a posição encontrada é a
primeira do padrão.

O que nunca pode ser encontrado é avisado antes de buscar, e nada é iniciado: um cavalo em c7 e c7 vazia, Brancas e
Pretas a jogar, um peão na primeira fileira; um clique retira uma das duas condições. Uma busca que encontra mais da
metade das partidas diz isso (*Muito ampla*): *Adicionar uma condição*, ou *Mantê-la como está*.

### A linguagem dos padrões
<!-- en: the-pattern-language af783ff9 -->

O mesmo padrão é um texto sob o construtor (*Texto*, ou Alt+T): mudar um muda o outro, e uma busca salva guarda o
texto dela, que pode ser copiado e compartilhado. As palavras dele são as do CQL, a linguagem de consultas de xadrez:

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

- Peças em letras FEN: K Q R B N P para as Brancas, k q r b n p para as Pretas, A e a para qualquer peça branca ou
  preta, `_` para uma casa vazia, `[qr]` para uma entre várias; casas depois da letra (`Nf3`, `R[a1,h1]`, `p[a-h7]`),
  ou sozinhas onde uma palavra pede casas (`move to [g5,h5]`).
- `attacks`, `defends`, `pin from … through … to …`, `en prise`, `passed`, `check`, `mate`, `stalemate`, `wtm` e
  `btm` (a vez de jogar), `not`, `or`, `only P` (as Brancas não têm outros peões além dos nomeados nas suas casas).
- `line -->` e depois um passo após cada seta, no meio-lance seguinte: `move from … to … capture … promote …` e o que
  vale depois do lance, ou uma posição; `.{0,2}` antes de um passo deixa dois meios-lances quaisquer virem primeiro.
- Dois nomes (`$n`, `$q`) são sempre duas peças; um nome segue a sua peça pelos lances de uma linha.

Uma linha que não pode ser lida é indicada, com a palavra com que ela se parece ("Linha 2: “atacks” não é uma palavra
conhecida — “attacks”?"); o resto do CQL é indicado como não lido. O construtor mantém a última versão que pôde ser
lida, e nada é buscado até o texto voltar a ser legível.

### Manobras
<!-- en: manoeuvres 9ac8f6fb -->

A aba **Manobra** procura a rota de uma peça: um clique numa peça do tabuleiro pequeno (a posição da página
Tabuleiro), depois um clique em cada casa para onde ela vai (b1, d2, f1, g3); Backspace retira a última casa. *Outros
lances no meio* deixa o lado jogar outros lances nesse meio-tempo; *A mesma peça o tempo todo* pede uma só peça, senão
qualquer peça do mesmo tipo em cada casa, uma de cada vez; *Em 15 lances no máximo* conta os lances do lado do
primeiro ao último da rota. *A partir de*: *qualquer posição*, ou *a posição da página Tabuleiro*, a rota assim que uma
partida chega a essa posição.

Os resultados dizem para onde a mesma peça foi depois (em f5, em 31 % das partidas), e as rotas vizinhas, que se
separam dela depois do primeiro lance (b1–d2–b3); um clique define uma. A seta cinza no tabuleiro é a continuação mais
jogada, não uma condição. Da página Tabuleiro, Ctrl+K *Esta manobra* pega a peça sob o mouse e os lances dela na
partida.

### Estruturas de peões
<!-- en: pawn-structures 5c6eb547 -->

A aba **Estrutura** procura só os peões da página Tabuleiro, deixando as peças de lado: *Exatamente*, *A um peão de
diferença* ou *A dois peões de diferença* (um peão a mais, a menos ou em outra casa, de qualquer lado, é um peão), *Os
dois lados*, ou só *Os peões das Brancas* ou *Os peões das Pretas*, *Com as cores invertidas também*, mantida por pelo
menos tantos meios-lances. *Pegar de novo os peões da página Tabuleiro* os pega outra vez; *Posicionar os peões…* os
muda casa por casa. O nome dela aparece quando os fatos do assistente o conhecem (Carlsbad, Maroczy, ouriço, Stonewall,
as cadeias de peões, Benoni, peão isolado da dama).

Os resultados dão as partidas que a mantêm exatamente e as próximas, as aberturas que mais chegam a ela, e as
variantes a um peão de diferença com as partidas delas e a pontuação das Brancas ("o peão branco da coluna b em b4",
"sem o peão preto da coluna a"); um clique define uma. Da página Tabuleiro, Ctrl+K *Partidas com esta estrutura* busca
os peões dela na hora.

### O caráter dos peões e dos bispos
<!-- en: the-character-of-the-pawns-and-bishops c087d202 -->

A aba **Caráter** procura um tipo de posição em vez de uma posição: os peões *Numa só ala*, *Nas duas alas* ou
*Simétricos*; o centro *Bloqueado* (um peão d ou e diante de outro logo à sua frente), *Aberto* (nenhum peão d ou e) ou
*Em tensão* (peões que podem capturar um ao outro); para as Brancas ou as Pretas, peões *dobrados*, *isolados* ou
*passados*, um *peão isolado da dama*, uma maioria na ala da dama ou na do rei; os bispos *De cores opostas*, *O par
contra cavalos*, *Um bispo bom* ou *Um bispo mau* (mau quando mais da metade dos seus próprios peões está na cor dele,
um deles bloqueado; bom com um terço no máximo); e *Quando*: *Em algum momento*, *No lance…*, *No fim*, ou durante
tantos *Lances seguidos*. Ela roda em segundo plano como as outras abas e se combina com elas ("o peão isolado da dama
das Pretas, bispos de cores opostas no fim"); cada partida encontrada abre na primeira posição que tem esse caráter.

### Partidas parecidas com a do Tabuleiro
<!-- en: games-like-the-one-on-the-board c653e22d -->

Alt+L no Tabuleiro de estudo (ou Ctrl+K *Partidas parecidas com esta*) mostra, no lugar das abas dele, as partidas das
suas bases parecidas com a do tabuleiro, por uma semelhança escolhida com um clique:

- *O mesmo final*: as mesmas peças da posição mostrada, os peões a poucas casas de distância no máximo;
- *O mesmo ataque*: os reis em alas opostas e os peões do mesmo lado avançando contra o outro rei;
- *Os mesmos jogadores, esta abertura*: um dos jogadores da partida, passando pela posição dela depois de doze
  meios-lances;
- *A mesma estrutura depois da abertura*: os peões depois de quinze lances, a um peão de diferença no máximo;
- *Uma curva de avaliação parecida*: as avaliações da partida (as de uma partida analisada) e as das partidas, em dez
  pontos.

Cada base é buscada em segundo plano; as partidas encontradas são listadas com o que têm em comum, um clique abre uma,
e *Abri-las como uma lista* abre todas como uma lista (Ctrl+← e Ctrl+→ passam de uma à outra), cada uma no seu
momento. Quando uma semelhança não pode ser pedida (nenhum ataque no tabuleiro, jogadores desconhecidos, poucas
avaliações), o painel diz o que fazer. Esc traz as abas de volta.

O final e o ataque são os da posição mostrada: quando outro lance fica um momento no tabuleiro, as bases são buscadas
de novo para ele. O painel diz quantas partidas foram encontradas e lista as 200 primeiras.

### Partidas rápidas a partir de uma posição
<!-- en: fast-games-from-a-position 6fcc936b -->

Ctrl+K *Julgar a posição por partidas rápidas* (ou o menu de um engine na aba Análise) mostra, no lugar das abas do
Tabuleiro, partidas que um engine da biblioteca joga contra si mesmo a partir da posição mostrada: de 20 a 500
partidas, de 0,5 s a 10 s por partida mais um incremento, algumas ao mesmo tempo (uma thread cada, metade dos núcleos
que um torneio deixa). Os 8 primeiros meios-lances são sorteados entre os lances a até 0.30 do melhor de quatro linhas,
para que as partidas sejam diferentes; depois o engine joga o seu lance no relógio. A análise do Tabuleiro para
enquanto isso.

À medida que as partidas chegam: a parcela de vitórias, empates e derrotas, a pontuação das Brancas e a margem de 95 %
dela, com que frequência um final é alcançado e de que tipo, a duração das partidas, o lance em que chegam as vitórias
das Brancas, e a pontuação segundo os dois primeiros lances. *Parar* as encerra: as partidas terminadas contam, as em
andamento são descartadas. *Abri-las como uma lista* as abre no Tabuleiro, *Guardá-las numa base* as coloca em
*Partidas de teste*, *Copiar o resultado* copia os números. Esc traz as abas de volta.

### Mates e problemas
<!-- en: mates-and-problems d40f5799 -->

Ctrl+K *Resolver como problema* mostra, no lugar das abas do Tabuleiro, a posição resolvida por uma busca do próprio
RookStudio, exaustiva, e não pelo engine da análise: um engine encontra um mate, um problema pede todos. A estipulação
é digitada (*#2*, *h#3*, *s#4*) ou escolhida: um **mate direto** (#N: o lado que tem a vez dá mate em N lances, faça o
outro o que fizer), um **mate de ajuda** (h#N: o lado que tem a vez começa, e os dois lados cooperam para que ele leve
mate no N-ésimo lance do outro) ou um **automate** (s#N: o lado que tem a vez obriga o outro a lhe dar mate em N
lances).

Um mate direto dá todas as chaves (mais de uma: o problema está *demolido*), se ela é tranquila, a ameaça dela caso o
defensor passasse a vez (nenhuma: um zugzwang), cada defesa com os mates que a respondem (mais de um: um *dual*), as
defesas respondidas como a ameaça agrupadas, e as *tentativas* que uma ou duas defesas refutam (*1.Dxg6+? Rxg6!*). Um
mate de ajuda dá as soluções dele, contadas; muitas indicam a posição de uma partida em vez de um problema. Um automate
dá as chaves dele. A busca roda em segundo plano, com o progresso e *Cancelar*. Um clique na chave a mostra no
tabuleiro; *Escrever a solução na partida* acrescenta a chave e cada defesa com o seu mate como variantes, a ameaça
indicada ao lado da chave (Ctrl+Z as remove); *Copiar* copia a solução.

### Sacrifícios e combinações
<!-- en: sacrifices-and-combinations 2045d69b -->

Na página Bases, Ctrl+K *Encontrar os sacrifícios e as combinações…* percorre as partidas escolhidas da lista, senão o
filtro dela: os candidatos de cada partida são encontrados nos lances dela (um lado com dois peões ou mais a menos
durante pelo menos duas respostas, sem recuperá-los logo em seguida; xeques e capturas seguidos que ganham material ou
dão mate), depois o engine da análise examina cada um por dois segundos e mantém os que ele confirma (um sacrifício que
não perde, uma combinação que ganha). Isso roda em segundo plano com o progresso e *Cancelar*, e a página continua
livre. Um painel sobre a lista classifica o que foi encontrado pelo quanto é marcante (o material entregue, por quanto
tempo, quão forçado, o que o engine encontrou), os sacrifícios, as combinações ou ambos; um clique abre a partida no
lance. O que foi encontrado fica guardado para a base (na pasta `striking` do perfil).

A lista tem mais duas colunas para mostrar (*Colunas…*): *Interesse*, de 0 a 100 só pelos cabeçalhos (uma partida
decidida, jogadores fortes, uma surpresa, comentários, uma duração razoável), para ordenar a lista, e *Marcante*, o
lance mais marcante encontrado na partida. No Tabuleiro, Ctrl+K *Marcar os sacrifícios da partida* faz uma passada
rápida (um segundo por candidato) e marca cada lance que ela confirma com uma etiqueta *sac.* na notação e com o seu
símbolo quando ele não tem nenhum (!! para o mais marcante); Ctrl+Z remove as marcas.

### A árvore de um filtro, por ano e por Elo
<!-- en: the-tree-of-a-filter-by-year-and-rating 97ba1ac1 -->

Quando a lista da página Bases está filtrada ou buscada, a aba Árvore tem mais uma fonte: *A lista de …*, a árvore das
partidas dela pela posição do Tabuleiro, feita em segundo plano (com o progresso indicado enquanto isso) e de novo
quando a lista ou a posição muda. Acima da tabela, o Elo médio dos jogadores escolhe uma faixa (*Todos os Elos*,
*Abaixo de 2200*, *2200 a 2400*, *2400 a 2600*, *2600 ou mais*); a coluna *Por ano* tem uma barra por ano (o último
terço em azul) e a tendência do lance, *em alta*, *em queda* ou *estável*. Quando a linha principal foi superada, uma
frase diz por qual lance, desde quando, e quanto cada um faz ("8...Be7, a linha principal até 2015, superada desde
então por 8...h5"). Sob a tabela, *Os lances que levam até aqui* lista as ordens de lances que chegam à posição, com as
partidas delas; um clique mostra uma no tabuleiro como uma linha. Ctrl+K *A árvore desta lista* a abre a partir da
página Bases.

### Torneios e arquivos PGN
<!-- en: tournaments-and-pgn-files 688ddcc2 -->

Os torneios do perfil, e o arquivo PGN aberto na página Tabuleiro, aparecem em *Leitura sem cópia* depois das suas
bases: as partidas deles são listadas e buscadas como as de uma base, e atualizadas em segundo plano quando mostradas
(as partidas que um torneio termina, um arquivo que cresceu ou mudou). Eles não são importados nem removidos.

### Bases ChessBase
<!-- en: chessbase-databases 969d4ed7 -->

Uma base ChessBase solta na página Bases, ou escolhida com *Importar um arquivo…*, é copiada para uma base do
RookStudio: o .cbh ou o .2cbh dela (ou qualquer um dos seus arquivos), ou um arquivo compactado de uma base, .cbv ou
.cbz para um .cbh, .2cbv ou .2cbz para um .2cbh. Um cartão diz primeiro o que ela contém, lido nos cabeçalhos dela, o
que entra e o que fica de fora, para onde ela vai e quanto tempo leva, aproximadamente; *Importar* (Enter) inicia a
cópia, *Agora não* (Esc) a deixa de lado. Os arquivos ChessBase são apenas lidos, nada é gravado ao lado deles; um
arquivo compactado é descompactado enquanto é lido. A senha de um .cbz ou de um .2cbz é digitada no cartão (Enter no
campo inicia a cópia) e não é guardada; uma senha errada é informada ali na hora, para ser digitada de novo, antes que
qualquer coisa seja copiada.

A cópia mantém os lances e suas variantes, os comentários antes e depois dos lances (um texto em vários idiomas mantém
cada um no seu, veja [Um comentário em vários idiomas](#um-comentário-em-vários-idiomas)), os símbolos, as casas
coloridas e as setas, os relógios e o tempo gasto, as avaliações dos engines, as medalhas (uma tag *Medals*), as
posições críticas e os controles de tempo. Perguntas de treino, imagens, sons e vídeos, links da web, partidas citadas,
estruturas de peões e trajetos de peças, cores de variantes e os textos (artigos) ficam de fora: o relatório no fim os
conta por tipo. Importada de novo (com partidas novas adicionadas à base desde então), a base traz só as partidas novas.
Os nomes dos jogadores são escritos como a base os escreve, "Sobrenome, Nome".

### Bases Scid
<!-- en: scid-databases dabf9889 -->

Uma base Scid, de formato 4 (.si4, .sn4, .sg4) ou 5 (.si5, .sn5, .sg5), solta na página Bases ou escolhida com *Importar
um arquivo…* (qualquer um dos seus três arquivos), é copiada do mesmo jeito para uma base do RookStudio: um cartão diz
primeiro quantas partidas o índice dela tem, o que entra e o que fica de fora, para onde ela vai e quanto tempo leva,
aproximadamente; *Importar* (Enter) inicia a cópia, *Agora não* (Esc) a deixa de lado. Os arquivos Scid são apenas
lidos, nada é gravado ao lado deles.

Uma base que vem em um .zip ou um .7z é lida do arquivo compactado como ele está, sem descompactá-lo antes: solte o
próprio arquivo compactado. As partidas dela são contadas à medida que chegam. Um .7z é descompactado na memória antes
que as partidas sejam lidas (até 4 GB); um maior é descompactado à mão antes, e então qualquer um dos seus arquivos é
solto.

A cópia mantém os lances e suas variantes, os comentários antes e depois dos lances, os símbolos, todas as tags, e as
casas e setas que o Scid desenha a partir dos seus comentários, que viram casas coloridas e setas (na cor mais próxima
entre vermelho, verde, amarelo e azul); os relógios e as avaliações dos engines escritos nos comentários são lidos como
em um arquivo PGN. As marcações do Scid viram uma tag *ScidFlags*, com as letras como o Scid as escreve (W para as
aberturas das brancas, T para tática…). As partidas marcadas como excluídas ficam de fora: o relatório do final as
conta. Importada de novo, a base traz só as partidas novas.

### TWIC
<!-- en: twic 56b70a1d -->

*De uma fonte…* traz partidas de um site, baixadas só quando você pede. **TWIC**, The Week in Chess, publica toda
segunda-feira uma edição com as partidas da semana: o painel dele pede a theweekinchess.com a lista de edições e mostra
as mais recentes, com a segunda-feira, as partidas de cada uma e se ela já está na base escolhida. Marque algumas,
escolha a base (*Uma nova base, “TWIC”* no início), depois *Baixar e adicionar*: o PGN de cada edição é baixado, depois
importado, uma edição após a outra, com a base legível o tempo todo; *Cancelar* para depois do que foi adicionado. Uma
partida que a base já tem, com as mesmas tags e lances, não é adicionada duas vezes. Depois, um relatório dá os
torneios mais fortes das partidas adicionadas (pelo rating médio dos jogadores deles) e os jogadores com melhor rating;
um nome abre as partidas dele na lista. As partidas que já estavam lá vindas de outra fonte, uma transmissão
acompanhada antes, por exemplo, são indicadas ali com *Mesclá-las*.

*Toda segunda-feira, procurar uma nova edição* fica desligado até você marcá-lo. Marcado, o RookStudio pede a lista de
edições enquanto está aberto, no máximo quatro vezes por dia; uma edição nova aparece sob a lista de bases, em *Fontes
acompanhadas*, e no cartão *Minhas bases* da página Início, com *Adicionar a “…”*: ela nunca é adicionada sem você. O que sai
da máquina: o pedido da lista de edições, depois o dos arquivos PGN das edições escolhidas, nada mais. O TWIC é grátis
para uso pessoal; nada dele vem com o RookStudio.

### Meses do Lichess
<!-- en: lichess-months 26060e4f -->

*De uma fonte… › Transmissões do Lichess* adiciona um mês das transmissões oficiais do Lichess (database.lichess.org,
CC BY-SA 4.0): o painel dele pede a página de arquivos do site e lista os meses mais recentes com o tamanho e as
partidas. Escolha um e a base (*Uma nova base, “Transmissões do Lichess”* no início), depois *Baixar e adicionar*: o
arquivo do mês é baixado, com retomada possível, depois importado, e um relatório dá os torneios mais fortes e os
jogadores com melhor rating. Uma partida que a base já tem não é adicionada duas vezes. As partidas mantêm a fonte, a
página da transmissão na tag Site: o que você compartilhar delas é compartilhado sob a mesma licença. O que sai da
máquina: o pedido da página, depois o do arquivo do mês.

*De uma fonte… › Partidas do Lichess* lê um mês de partidas ranqueadas do Lichess (CC0, cerca de 95 milhões de
partidas e 30 GB compactados) enquanto ele baixa, e mantém só as partidas que passam pelos filtros: por padrão, os dois
jogadores com rating de 2400 ou mais, sem bullet (um tempo base mais 40 incrementos abaixo de três minutos). Só as
partidas mantidas chegam ao disco, adicionadas à base escolhida em lotes, com a base legível o tempo todo. *Ler um
arquivo já baixado…* lê em vez disso um `lichess_db_standard_rated_*.pgn.zst` do disco. *Cancelar*, uma queda da rede
ou o programa fechado mantêm o que foi adicionado, e *Continuar* segue de onde parou, com os mesmos filtros; as
partidas lidas de novo não são adicionadas duas vezes.

### Um jogador do chess.com
<!-- en: a-chesscom-player d48f28fd -->

*De uma fonte… › chess.com* adiciona as partidas de um jogador pela API pública do chess.com, sem conta: digite o nome
dele e *Consultar* pede os meses em que ele jogou. Marque *Sou eu* se esse jogador é você: as partidas dele contam então
como suas (veja [Seus nomes](#seus-nomes)). Escolha os controles de tempo desejados, bullet, blitz, rápida e por
correspondência (dias por lance), e se vêm também as variantes que o RookStudio sabe ler. *Baixar e adicionar* pede as
partidas de cada mês, um mês de cada vez, e as adiciona à base escolhida (*Uma nova base, “chess.com · nome”* no início)
à medida que chegam: *Cancelar*, ou uma queda da rede, conserva as que já estão lá. O relatório conta as partidas
adicionadas e as deixadas de fora; as de bughouse sempre ficam de fora, porque o chess.com não fornece os lances delas. A
precisão que o chess.com calculou para uma partida, quando existe, fica nas etiquetas *WhiteAccuracy* e *BlackAccuracy*
dela; a do RookStudio é calculada de outro modo.

Com *Acompanhar* marcado, o jogador aparece sob a lista de bases, em *Fontes acompanhadas*: um clique em *Procurar
partidas novas* (ou Ctrl+K, *Partidas novas do chess.com de …*) adiciona as partidas jogadas desde então. São pedidos os
meses ainda não adicionados e o mais recente, que o chess.com não envia de novo se nada mudou. Uma partida que já está lá
não é adicionada duas vezes. Se mais tarde você marcar de novo um controle de tempo, *Baixar e adicionar* pede de novo
todos os meses. O que sai da máquina: o nome do jogador e os pedidos dos meses dele, a api.chess.com, somente quando você
clica.

### Seus ratings do chess.com
<!-- en: your-chesscom-ratings afb711a1 -->

Depois de informar seu nome no chess.com (veja [Seus nomes](#seus-nomes)), a página Início tem um cartão chess.com.
*Mostrar meus ratings e minhas partidas* pede ao chess.com seus ratings públicos e suas partidas em andamento (veja
[Suas partidas em andamento no chess.com](#suas-partidas-em-andamento-no-chesscom)), sem conta; a partir daí os ratings
são pedidos quando a página Início é aberta, com intervalo de pelo menos dez minutos, e o que foi lido fica guardado:
quando o chess.com está inacessível, aparece com a data.

- **Um bloco por controle de tempo** que você jogou: seu rating, seu número de partidas, a curva dos últimos seis meses
  e o que ele ganhou ou perdeu nesta semana ou neste mês. O chess.com não dá curva: o RookStudio a lê das suas partidas,
  cada uma com o seu rating depois dela, quando elas estão numa base (*Importar minhas partidas…*, veja [Um jogador do
  chess.com](#um-jogador-do-chesscom)). Um clique num bloco mostra os números dele.
- **Os números**: seu melhor rating com a data (*A partida* abre essa partida na página Tabuleiro quando você a tem,
  senão no chess.com), suas vitórias, empates e derrotas, e o dia da sua última partida.
- **Partidas novas**: quando o chess.com indica uma partida jogada desde a última busca, *Adicionar* adiciona o que é
  novo, como *Procurar partidas novas* na página Bases.
- **Várias contas**: o cartão mostra uma de cada vez, escolhida no alto; as outras não são pedidas.

*Preparar uma partida contra*, no mesmo cartão, é explicado em [Preparar uma partida](#preparar-uma-partida).

### Suas partidas em andamento no chess.com
<!-- en: your-games-in-progress-on-chesscom 1c668cf9 -->

O cartão chess.com da página Início começa com as suas partidas por correspondência em andamento lá (as partidas “daily”
do chess.com), primeiro aquelas em que é a sua vez, pelo tempo que resta para jogar; as cinco primeiras, depois *Todas*.
Uma partida cujo jogador está de férias não tem limite de tempo e diz isso, assim como um empate que lhe é oferecido.
São listadas as partidas de todas as suas contas, qualquer que seja aquela cujos ratings o cartão mostra.

- *No Tabuleiro* abre a partida na posição dela, com os lances; Ctrl+K, *Partida em andamento no chess.com contra …*,
  também. Você pode mover as peças, escrever notas e experimentar variantes: nada disso vai para o chess.com.
- *chess.com* abre a página dela no navegador: o lance é jogado lá, a API pública do chess.com não aceita nenhum. Quando
  você volta, a lista é lida de novo.

Enquanto uma partida dura, o RookStudio segue as regras de fair play do chess.com: o engine, a nuvem, as tablebases e o
assistente não olham nenhuma posição dela, nem antes daquela a que ela chegou, nem depois, e o dossiê do seu adversário
fica bloqueado. A árvore das suas bases, as partidas de referência delas e os seus livros continuam abertos: o chess.com
permite um explorador de aberturas e livros nas partidas por correspondência. Em qualquer outra partida, tudo funciona.
O bloqueio cobre também as partidas de variantes.

As partidas são pedidas quando a página Início é aberta e a cada dez minutos enquanto houver uma: um pedido por conta,
só com o seu nome. A última lista fica guardada, e o bloqueio com ela, quando o chess.com está inacessível ou antes de
ser consultado. Uma partida que termina sai da lista; o cartão indica então partidas novas para adicionar, que o
chess.com pode demorar um pouco a arquivar. O chess.com não informa as suas partidas ao vivo: o RookStudio não pode
bloquear as ajudas durante elas, isso cabe a você.

### Lumbra's Gigabase
<!-- en: lumbras-gigabase 19d9d71f -->

*De uma fonte… › Lumbra's Gigabase* explica como trazê-la: o site dela pede que você aceite a licença (CC BY-NC 4.0) e
mostre que não é um robô, o que o RookStudio não faz por você. *Abrir o site* o abre no seu navegador; depois de
baixado o arquivo, *Importar o arquivo baixado…* o importa como está. Um arquivo .7z (LZMA ou LZMA2) é lido enquanto é
descompactado: os arquivos PGN dele um após o outro, os outros arquivos ignorados, e nada é gravado no disco além das
partidas. Qualquer .7z de arquivos PGN pode ser importado, ou solto na página, do mesmo jeito.

### Manutenção
<!-- en: maintenance 25e01f30 -->

O ⋯ de uma base, ao lado dos botões dela na página Bases, ou um clique direito nela na lista, abre a manutenção dela no
lugar da página, em quatro partes: *Partidas duplicadas*, *Nomes dos jogadores*, *O que as partidas dizem*, *Verificar
e compactar*; Esc volta. O Ctrl+K tem *Partidas duplicadas*, *Nomes dos jogadores*, *A lista de rating da FIDE*,
*Lista da FIDE* (a lista explorada), *Preencher o ECO e a abertura…*, *Verificar a base* e *Compactar a base*. Cada tarefa longa roda em segundo plano com baixa prioridade, com o progresso e *Cancelar*, e a base fica
legível o tempo todo: um torneio ao lado não perde tempo. Ctrl+Z desfaz a última mesclagem, os últimos jogadores
unidos, ou as partidas danificadas postas de lado. Uma base em que outro programa grava fica aberta somente para
leitura: a manutenção dela espera até que esse programa a libere. A página Início só fala da manutenção quando ela
encontra algo: duplicadas após uma importação, partidas danificadas encontradas por uma verificação ou quando uma base
abre.

### Partidas duplicadas
<!-- en: duplicate-games f3c8990b -->

A mesma partida pode vir duas vezes de duas fontes, com os cabeçalhos escritos de outra forma: uma rodada acompanhada
no Lichess, depois a edição do TWIC da segunda-feira. A importação deixa de fora uma partida que a base tem exatamente
igual (as mesmas tags e lances), não essas. *Partidas duplicadas* as encontra: os mesmos jogadores (lidos na tabela de
nomes; senão pelos sobrenomes e pelas iniciais do primeiro nome), o mesmo ano, rodadas e datas que não diferem, e os
mesmos lances, ou os lances de uma sendo o início dos da outra, inacabada (uma transmissão interrompida). Uma partida
precisa de pelo menos dez lances para ser identificada (vinte quando o dia dela é desconhecido); duas partidas com um
endereço próprio (o do Lichess) são duas partidas.

Ela as conta por tipo: os mesmos lances com outros cabeçalhos; uma mais curta, uma transmissão interrompida; resultados
diferentes, deixados para você. *Mesclar todas* (Enter) mescla os dois primeiros tipos: cada grupo vira uma só partida
com o mais completo de cada campo (um nome completo em vez de uma inicial, o evento mais longo, a rodada que diz mais,
"9.2" em vez de "9", uma data que sabe mais, os ratings, o código ECO, os ids FIDE, os lances mais longos com os
comentários, os relógios e as avaliações, um resultado em vez de nenhum), e as outras partidas são marcadas como
excluídas. Um clique num grupo o compara campo a campo, cada fonte numa coluna e a partida mesclada ao lado: um clique
numa célula pega esse campo dessa fonte; depois *Mesclar* (Enter), *Manter as duas* (duas partidas, nunca mais
oferecidas) ou *Próximo grupo* (↓). A partida mesclada mantém o número da mais antiga; a tag *MergedFrom* dela diz de
onde veio cada campo, e o endereço de uma transmissão, trocado por um nome de lugar, fica como a *GameURL* dela. Ctrl+Z
traz de volta as outras partidas. *Ver na lista* mostra as duplicadas na lista de partidas, onde *Mostrar todas* volta a
mostrar todas as partidas.

No fim de uma importação, as partidas que já estavam lá vindas de outra fonte são indicadas no relatório dela, com
*Mesclá-las*: elas nunca são mescladas sem o seu clique. Os relatórios das fontes (*De uma fonte…*) também as indicam.

### Nomes dos jogadores
<!-- en: players-names 6b9a8fcb -->

Um jogador muitas vezes é escrito de várias formas: "Lindqvist, Erik", "Lindqvist,E", "Erik Lindqvist". *Nomes dos
jogadores* une as grafias de um jogador na tabela de nomes da base. As partidas não são alteradas, mas a lista de
partidas mostra o nome do jogador, e o filtro rápido, a busca e as ordenações dela, as partidas de referência da
árvore de aberturas, os relatórios das fontes e os dossiês dos jogadores o leem. Três contagens dizem o que pode ser
feito:

- unidos de imediato: as partidas dão o id FIDE do jogador (as transmissões do Lichess dão), ou a lista de rating da
  FIDE tem um só jogador com esse nome, ou com esse nome escrito como outro alfabeto o escreve ("Kowalenko" para
  "Kovalenko") com ratings próximos aos das partidas; *Unir os …* (Enter) faz isso;
- a confirmar: vários jogadores da lista têm esse nome. O de rating mais próximo do das partidas é sugerido primeiro;
  ↑ ↓ escolhem entre eles ou *Nenhum deles*, e Enter guarda a escolha e passa ao próximo;
- mantidos como estão: um jogador fora da lista, um nome de uma só palavra (o de uma conta), ou nenhuma lista obtida;
  duas grafias de um mesmo sobrenome e nome são unidas à mão, com um clique direito e *Unir*.

Um jogador associado à lista mantém na tabela o id FIDE, a federação, o título, o ano de nascimento e os ratings dele,
também depois que a lista é removida. Ctrl+Z desfaz. A tabela faz parte da base: ela vai junto com a pasta dela. As
partidas de uma importação posterior se juntam sozinhas aos jogadores delas quando dão o id FIDE de um jogador ou
escrevem o nome dele completo; outra grafia espera por esta página.

### O que as partidas dizem
<!-- en: what-the-games-say d2b9ed3e -->

*O que as partidas dizem* lê cada partida em segundo plano e agrupa o que não se sustenta. Um resultado que a posição
final contradiz: um mate ou um afogamento no tabuleiro com outro resultado (uma correção certa, marcada), ou um lado
com cinco peões de material a mais, ou mais, e o resultado contra ele (uma derrota por tempo ou um erro de digitação:
deduzida). Uma data que o mês não tem (31 de abril). Um jogador duas vezes numa mesma rodada de um evento (indicado,
sem correção). Um rating a mais de 300 pontos da mediana das partidas do jogador no mesmo mês (quatro pelo menos). Uma
correção deduzida nunca é marcada sozinha; o número de cada linha abre só aquela partida. *Aplicar as … correções
marcadas* as grava em segundo plano, com Ctrl+Z desfazendo-as; *Copiar o relatório* põe as constatações na área de
transferência.

### O ECO e a abertura preenchidos
<!-- en: the-eco-and-the-opening-filled-in 0cf6583d -->

*O que as partidas dizem* tem um cartão próprio, *O ECO e o nome da abertura preenchidos*. *Preencher o ECO e a
abertura…* (também no Ctrl+K) encontra em segundo plano as partidas sem código ECO ou sem nome de abertura, e nomeia cada
uma pelas posições dela com a tabela de aberturas do Lichess (CC0): a última posição com nome entre os 40 primeiros
meios-lances dela, seja qual for a ordem de lances que chegou a ela. Nada é gravado antes da prévia: as partidas sem
eles, as encontradas, algumas delas como vão ficar (*Partida 12: B90 · Sicilian Defense: Najdorf Variation*), e as
deixadas de lado, com menos de quatro lances, a partir de uma posição montada, ou que não chegam a nenhuma posição com
nome. *Gravar nos cabeçalhos · Enter* grava só o que falta a cada partida (uma partida que tem o código ECO recebe só o
nome), em segundo plano com o progresso e *Cancelar*; uma versão da base é guardada antes (veja [Backups e
versões](#backups-e-versões)), e Ctrl+Z desfaz tudo de uma vez. *Cancelar · Esc* sai sem gravar nada.

### A lista de rating da FIDE
<!-- en: fides-rating-list deda0ea2 -->

A FIDE publica a lista de rating dela todo mês, cerca de dois milhões de jogadores: os ids FIDE, os nomes, as
federações, os títulos, os ratings e os anos de nascimento deles. O RookStudio não a distribui, já que a FIDE não lhe dá
licença. *Baixar*, na parte *Nomes dos jogadores*, pede a ratings.fide.com a lista combinada dela (um zip de cerca de
43 MB) e a lê para o seu perfil (cerca de 90 MB), onde ela fica, nunca enviada a lugar nenhum; *Um arquivo já
baixado…* lê um que você tenha. Um download interrompido retoma de onde parou (*Retomar (só o resto)*). A cada mês
depois disso, a página Início avisa que saiu uma nova lista, com *Obtê-la*: ela nunca é obtida sem o seu clique.
*Procurar uma lista mais nova* pergunta de novo; *Removê-la* tira a lista do seu perfil, e os jogadores unidos ficam
como estão. Uma lista cujas colunas mudaram é recusada, e a lista anterior continua em uso, com *Relatar*. Quando uma
nova lista substitui a guardada, a substituída fica guardada em resumo (cerca de 5 MB) para as variações de um mês, e os
históricos de rating das fichas FIDE recebem o mês da nova lista (veja [Explorar a lista da
FIDE](#explorar-a-lista-da-fide) e [A foto e o histórico FIDE de um jogador](#a-foto-e-o-histórico-fide-de-um-jogador)).
*Explorar* mostra os jogadores dela classificados. O que sai da máquina: o pedido do arquivo, quando você o baixa.

### Explorar a lista da FIDE
<!-- en: fides-list-browsed 811931a9 -->

*Explorar*, ao lado da lista de rating da FIDE na parte *Nomes dos jogadores* da manutenção (ou Ctrl+K *Lista da FIDE*),
mostra a lista no lugar da página, e Esc volta (veja [A lista de rating da FIDE](#a-lista-de-rating-da-fide)): *Lista de
rating da FIDE de novembro de 2026*, os jogadores ativos dela com rating no ritmo escolhido, os mais altos primeiro. Os
chips escolhem quem:

- a sua federação, ou *Todas as federações*: a sua é a escolhida com ▾ (guardada no seu perfil), senão a dos seus nomes
  (*Preferências › Seus nomes*) quando a lista tem um só jogador com esse nome; quando nenhuma das duas é conhecida, o
  chip diz *Sua federação…* e abre a lista de federações;
- *Mulheres*;
- *Juniores (20 anos ou menos)*, *Seniores (50 anos ou mais)*, *Seniores (65 anos ou mais)*, pela regra da FIDE sobre o
  ano de nascimento: o ano da lista menos o ano de nascimento;
- *As maiores subidas*: a variação desde o mês anterior, deixando de fora os que não tinham rating então.

O menu do ritmo classifica por *Clássico*, *Rápido* ou *Blitz*. As colunas: *Pos.*, *Nome*, *Título*, *Nasc.*, os três
ratings (o do ritmo classificado em cor normal, os outros em cinza, *–* nenhum) e *Mês*, a variação desde a lista
anterior no ritmo classificado (*novo* para um jogador sem rating então, *–* enquanto nenhum mês anterior estiver
guardado). O mês anterior fica guardado em resumo (cerca de 5 MB, os ratings de cada jogador com rating) quando a
próxima lista que você baixar substituir esta: *Mês* e as subidas vêm então. As linhas de cada chip são feitas em
segundo plano, em alguns centésimos de segundo para os 800.000 jogadores com rating da FIDE.

↑ ↓, Page Up, Page Down, Home e End percorrem as linhas. **Enter** abre a ficha FIDE do jogador a partir da lista, sem
pedir nada (a foto e o histórico dela são então pedidos como em qualquer ficha, veja [A foto e o histórico FIDE de um
jogador](#a-foto-e-o-histórico-fide-de-um-jogador)); **D** abre o dossiê dele quando as suas bases têm partidas dele:
pelo id FIDE numa tabela de nomes, pelo nome como a lista o escreve, ou por um nome para o qual a ficha FIDE dele foi
confirmada. **Ctrl+F** procura um nome, sem distinguir maiúsculas nem acentos; Esc o esvazia, depois sai. Nada sai da
máquina.

### Verificar e compactar
<!-- en: checking-and-compacting d17eb6df -->

*Verificar* (Enter, ou Ctrl+K *Verificar a base*) lê de novo do disco cada segmento da base e reproduz cada partida: a
assinatura e a chave dela (um hash dos cabeçalhos e dos lances) são refeitas e comparadas com as guardadas, e uma
partida que é lida de forma diferente de como foi gravada está danificada. Ela diz *Íntegra*, ou as partidas
danificadas e os arquivos de onde foram importadas: *Manter o que pode ser lido* as põe de lado (excluídas; Ctrl+Z as
traz de volta), e *Importar de novo o arquivo delas* as traz de volta do arquivo delas quando ele ainda está lá. A
árvore de aberturas também é comparada com as partidas.

Um segmento cujos arquivos não podem mais ser lidos quando a base abre (cortados, ausentes ou alterados enquanto o
RookStudio estava fechado: um erro de disco, uma cópia feita pela metade, uma ferramenta de sincronização) não impede a
base de abrir. Os outros segmentos dela funcionam: a lista, a árvore de aberturas e as buscas leem as partidas deles, e
as partidas do segmento danificado mantêm os números delas. A página Início e a página Bases avisam disso, com
*Vê-las*, e *Verificar e compactar* o diz na hora: o segmento, quantas partidas não podem ser lidas, e os arquivos de
onde foram importadas. *Manter o que pode ser lido* regrava esse segmento, com as partidas dele postas de lado
(excluídas, com os números mantidos). Os jogadores, os eventos e os locais importados primeiro com ele são mantidos
quando a lista de nomes dele ainda pode ser lida; senão, as outras partidas que os usam mostram "?" no lugar deles. Os
arquivos danificados dele ficam até o RookStudio fechar: até lá, *Desfazer* (ou Ctrl+Z) os põe de volta, desde que nada
mais seja gravado na base. *Importar de novo o arquivo delas* traz as partidas dele de volta do arquivo delas quando
ele ainda está lá. A compactação espera até que um segmento assim seja tratado, e uma base aberta somente para leitura
nunca é alterada.

As partidas excluídas ou substituídas, mesclagens incluídas, mantêm o espaço delas nos arquivos. *Compactar* regrava os
segmentos que as contêm sem elas: cada partida mantém o número dela (uma partida excluída, só os cabeçalhos), e a
árvore de aberturas continua válida. Os arquivos antigos ficam até o RookStudio fechar: *Desfazer a compactação* os põe
de volta até lá, e o espaço é devolvido ao fechar. As importações e as gravações na base esperam enquanto ela é
compactada; a lista, a árvore e as buscas funcionam. Quando o disco não tem espaço suficiente para a cópia, *Compactar
segmento por segmento* só precisa do espaço de um segmento, mas não pode ser desfeito.

## A página Aberturas
<!-- en: the-openings-page 2a41e6b8 -->

Seus repertórios: cada um é um arquivo PGN do perfil (uma partida e suas variantes, para as brancas ou para as
pretas), que a página Tabuleiro abre e edita como uma partida (*Abrir o arquivo dele no tabuleiro*), e que *Imprimir…*
imprime (veja [Exportar e imprimir](#exportar-e-imprimir)). Um deles está ativo: a estrela da aba Árvore adiciona a
ele o lance mostrado, ou o retira, seja qual for o lado a jogar; a primeira estrela cria um repertório quando não há
nenhum. *Novo repertório…* cria um de quatro maneiras (veja [Um novo repertório](#um-novo-repertório)).

A **cobertura** do repertório ativo, na aba *Cobertura* dele, é medida nas suas bases cuja árvore de aberturas está
construída (*Medida em*: um botão para cada uma, um clique a retira ou a traz de volta), em segundo plano: a parcela
das partidas ao longo do repertório que encontram resposta até o fim das linhas dele, ou até o lance 10 ou 15. As
**lacunas** dele vêm em seguida, as mais frequentes primeiro: um lance do adversário jogado com frequência suficiente
sem resposta sua, ou uma linha que termina num lance do adversário. Um clique mostra a posição, com a árvore ao lado; o botão direito também
oferece o relatório de abertura dela (veja [O relatório de abertura](#o-relatório-de-abertura)).

### Um novo repertório
<!-- en: a-new-repertoire 631f2fe0 -->

*Novo repertório…*, no alto à direita da página Aberturas (Ctrl+K: *Novo repertório…*), abre uma tela no lugar da
página, com quatro maneiras de criar um: *Proposto a partir das suas bases*, *Lido das suas partidas*, *Um repertório
inicial* e *Vazio, como antes*. Esc volta à página. *Criar* (Enter) cria o repertório com o nome mostrado, que você
pode alterar: ele passa a ser o ativo, e a página o mostra na hora na aba *Cobertura* dele, com a cobertura e as
lacunas. *Desfazer*, sob o título da página, ou Ctrl+Z, o remove e apaga o arquivo dele. O Ctrl+K também tem *Novo
repertório: proposto a partir das minhas bases*, *… lido das minhas partidas* e *… um inicial*.

**Proposto a partir das suas bases.** Escolha o lado; os primeiros lances dele (a escolha do estilo, ou 1.e4, 1.d4,
1.c4, 1.Nf3; com as pretas, contra tudo ou contra um primeiro lance); o estilo; *Até o lance*, o seu último lance (8 no
início); e *Pelo menos … partidas por lance* (200 no início). O RookStudio segue as árvores de aberturas das bases em
*Medida em*, os mesmos botões da cobertura. Onde o seu adversário joga, toda resposta jogada em 5 % das partidas ou
mais recebe uma resposta; onde você joga, um lance é escolhido entre os jogados em partidas suficientes, pela regra do
estilo:

- *Sólida*: da metade desses lances cujas partidas são as menos decisivas (as menos vencidas por um dos lados), o de
  melhor pontuação;
- *Aguda*: da metade cujas partidas são as mais decisivas, o de melhor pontuação;
- *Linhas principais*: o mais jogado, a menos que pontue 4 pontos ou mais abaixo do melhor deles: então o seguinte
  mais jogado que não fique tão abaixo;
- *Linhas secundárias*: o de melhor pontuação entre os jogados em 2 a 20 % das partidas da posição; sem nenhum, a
  regra das linhas principais.

Uma pontuação é a do seu lado: uma vitória conta 1, um empate ½. Onde nenhum dos seus lances é jogado em partidas
suficientes, o mais jogado, quando tem 10 partidas ou mais, termina a linha: assim toda linha termina num lance seu, a
cobertura no fim das linhas é alta, e *Lance 10* ou *Lance 15* mostra o que fica além. Uma resposta depois da qual
nenhum dos seus lances tem nem 10 partidas é uma lacuna: a linha termina nela, e a página a lista com as outras
lacunas. Uma posição a que outra ordem de lances chega é respondida uma vez. A pré-visualização dá os seus lances
linha a linha, cada um com as partidas, a pontuação e o porquê da escolha (*o mais jogado; Nc3 pontua 52 %*, ou *o
mais jogado, em 37 partidas (menos de 200): a linha termina aqui*); acima dela, as posições, as linhas que terminam
num lance de menos partidas, e as lacunas, que ficam em laranja. Um clique numa linha mostra a linha dela no
Tabuleiro, com a árvore ao lado. *Mestres (Lichess)* adiciona as partidas de mestres do explorador do Lichess quando a
sua conta do Lichess está vinculada: um pedido para cada posição, com o FEN dela e o seu token, nada das suas bases. As
respostas ficam guardadas durante a sessão; quando o Lichess pede uma pausa, o resto da proposta segue sem elas.

**Lido das suas partidas.** Um botão para cada base que tem partidas jogadas por você com os seus nomes (Preferências
› Seus nomes), com quantas; as partidas em que os dois jogadores são você ficam de fora, e nenhuma árvore de aberturas
é necessária. Escolha o lado, *Até o lance* e *Pelo menos … das suas partidas numa posição* (5 no início). Em cada
posição, o seu lance mais jogado; outro que você joga em um quarto das suas partidas ali é mantido como variante; os
lances dos seus adversários encontrados em 5 % das suas partidas ali são seguidos. Nada é inventado: uma posição a que
as suas partidas não chegam com frequência suficiente continua uma lacuna. A pré-visualização dá os lances que você
jogou, quantas vezes e a sua pontuação; as posições em que você hesita (nenhum lance com três quartos das suas
partidas) ficam em laranja, *a decidir*.

**Um repertório inicial.** Seis repertórios escritos para o RookStudio a partir das aberturas nomeadas do Lichess e
guardados no programa: brancas e pretas, para um iniciante (até o lance 6 ou 7), um jogador de clube (até o lance 10) e
um jogador de torneio (até o lance 14). Cada cartão diz o que ele joga e o tamanho dele; as setas escolhem um.
*Adotar* (Enter, ou um duplo clique) faz uma cópia sua, que você edita como qualquer repertório. Os lances deles
trazem os nomes das aberturas como comentários, que o treino mostra depois de uma resposta certa.

**Vazio, como antes.** Um nome e um lado; os lances vêm da estrela da aba Árvore, do relatório de abertura e do
catálogo (*Para o repertório*).

### A árvore do repertório e os lances importantes
<!-- en: the-repertoires-tree-and-important-moves 6a946da2 -->

O repertório escolhido tem quatro abas: *Árvore*, *Cobertura* (a cobertura e as lacunas dele, acima), *Treino* (o
cartão *Treino*, veja [Treinar um repertório](#treinar-um-repertório)) e *Nas suas linhas* (veja [Nas suas linhas e
posições acompanhadas](#nas-suas-linhas-e-posições-acompanhadas)). Ctrl+Page Down e Ctrl+Page Up passam de uma à
outra.

A aba **Árvore** mostra as linhas do repertório como linhas de uma tabela, *Linha · o seu lance por último*. Uma linha
vai de uma posição em que o seu adversário tem várias respostas preparadas, ao longo dos lances que se seguem
sozinhos, e termina no seu lance: "4.e5 c5 5.a3 Bxc3+ 6.bxc3 Ne7". As linhas dessas respostas ficam abaixo dela,
recuadas. Onde você mesmo tem dois lances preparados, cada um tem a sua linha, com os mesmos lances antes dele. Uma
linha que chega a uma posição que a árvore mostra em outro lugar, por outra ordem de lances, diz onde o ramo dela
continua (*→ como 3.exd5 exd5 4.Nf3*); uma linha que termina num lance do seu adversário fica em laranja (*nenhum
lance seu*). *Posições* conta as suas posições no ramo, cada uma uma vez; *Treino* diz o que ele tem pendente hoje (*2
para revisar*), nunca treinado (*3 novos*), ou *atualizado*.

- **↑ ↓**: escolher uma linha; **← →** recolher e expandir o ramo dela.
- **Enter**, ou um duplo clique: a linha na página Tabuleiro, com a árvore ao lado.
- **I**, ou a estrela da linha: o seu lance marcado como importante, ou não mais. Ctrl+Z desfaz a marca.

Um **lance importante** volta mais vezes no treino: a posição dele é agendada para 95 % de chance de lembrá-lo em vez
de 90 %, e um erro nele faz com que seja perguntado de novo no mesmo dia, duas horas depois de você acertá-lo de novo
na sessão. A marca é gravada no PGN do repertório como um comando do comentário do lance, `[%imp]`, que outros
programas ignoram e o RookStudio lê de volta. A estrela de uma linha marca o último lance seu nela; um lance anterior
marcado como importante tem um ★ depois dele. Na página Tabuleiro, Ctrl+K *Marcar meu lance como importante* marca o
lance que leva à posição mostrada quando ele é seu no repertório ativo (*Meu lance não é mais importante* tira a
marca).

**Treinar a partir daqui**, ao lado da árvore (abaixo dela numa janela estreita, e na aba *Treino*), treina a partir da
linha escolhida:

- *Esta variante, 5 vezes*: os seus lances ao longo da variante que passa pela linha, a primeira escolha do seu
  repertório onde o seu adversário tem várias respostas, cinco vezes seguidas (*Vezes* muda isso);
- *O ramo inteiro, uma vez*: cada uma das suas posições no ramo, uma vez;
- *Os lances importantes primeiro*: o mesmo, os marcados com estrela primeiro.

*Começar · Enter · 25 perguntas* o inicia na página Tabuleiro como uma sessão do treino do repertório: o seu lance é
perguntado, os lances do seu adversário são jogados seguindo a árvore, Alt+H uma dica, Espaço "Não sei". As respostas
contam na repetição espaçada como as outras. Tab dá as teclas ao painel (↑ ↓ o modo, ← → as vezes, Enter inicia), Esc
as devolve à árvore; uma moldura azul mostra qual parte as tem.

Na página Tabuleiro, Ctrl+K *Treinar a linha a partir daqui* numa posição de um dos seus repertórios abre a árvore dele
ali, com *Esta variante, 5 vezes* pronta: Enter a inicia (*Treinar o ramo inteiro a partir daqui* e *Treinar primeiro
os lances importantes, a partir daqui* escolhem as outras maneiras). Depois que a estrela da aba Árvore adiciona um
lance, *Treinar a partir daqui*, ao lado do *Desfazer* dela, faz o mesmo.

### Uma partida no repertório
<!-- en: a-game-into-the-repertoire c3151ba8 -->

**Alt+R** na página Tabuleiro põe a partida mostrada num repertório, num painel acima das abas. *Repertório* indica o
repertório em que ela entra: o ativo, ou o seu primeiro do lado que você jogou na partida (Preferências › *Seus nomes*),
ou *Um novo repertório para as brancas* ou *para as pretas*. *até* é o último lance dela: no início o lance em que a
partida sai da teoria das suas bases, o primeiro lance jogado em menos de 10 partidas das árvores de aberturas delas
(aquelas em que a cobertura é *Medida em*); sem árvore, o lance 10. **−** e **+**, os botões ou as teclas, tiram um
lance ou adicionam um.

A *Pré-visualização* diz o que ela adiciona antes que qualquer coisa mude: "6…cxd4 7.cxd4 Nh6 8.Nc3: mais 4 posições,
os seus lances 6…cxd4 e 7…Nh6, 2 respostas preparadas". Os lances do lado do repertório viram seus; os do seu
adversário, respostas que você prepara, ao lado das que você já tem. Onde o seu repertório já tem outro lance seu, o
seu fica: o lance da partida e os seguintes não são aproveitados, e a pré-visualização diz isso em laranja ("Em
7…Nge7, você joga 7…Nh6"). Uma linha que termina num lance do seu adversário é uma lacuna, e a pré-visualização também
diz isso.

*Adicionar · Enter* a adiciona ao PGN do repertório, cada lance onde as suas linhas chegam à posição dele, seja qual
for a ordem de lances. **Ctrl+Z**, ou *Desfazer*, a desfaz enquanto o painel está aberto (um repertório criado para
ela é removido); **Esc** fecha o painel. O botão direito num lance da notação, *Para o repertório até aqui*, o abre até
esse lance; o Ctrl+K *Adicionar a partida ao repertório* também. Só uma partida a partir do início padrão entra num
repertório.

### Treinar um repertório
<!-- en: training-a-repertoire d0980d59 -->

Cada posição de um repertório em que é a sua vez, e em que o repertório tem o seu lance, é uma posição a treinar. O
RookStudio as pergunta de novo e de novo, com intervalos maiores a cada vez que você as sabe, com o FSRS, a repetição
espaçada que o Anki usa: uma posição respondida certo volta em alguns dias, depois em semanas; uma que você erra volta
mais tarde na sessão, depois no dia seguinte (um lance importante, no mesmo dia).

O cartão **Treino**, na aba *Treino* de um repertório na página Aberturas, conta as posições para hoje, as novas de
hoje e as que você sabe, para mais tarde. *Começar · N posições* (Enter) pergunta as posições pendentes, depois as
novas de hoje; *Só as novas* pergunta apenas as novas. As posições novas vêm na ordem em que suas bases mais as
encontram, as mais jogadas primeiro, no máximo 20 por dia (o botão ao lado, *20 por dia*, muda isso). Abaixo delas: o
que volta amanhã, em até três dias e em até uma semana. *Treinar a partir daqui*, sob o cartão, treina uma variante ou
um ramo da árvore do repertório (veja [A árvore do repertório e os lances
importantes](#a-árvore-do-repertório-e-os-lances-importantes)).

Uma sessão ocupa a página Tabuleiro, cuja coluna passa a ser a do treino; a partida que estava no tabuleiro espera entre
as partidas recentes e volta depois. O RookStudio joga os lances do seu adversário seguindo o repertório até cada
posição, primeiro os lances que suas bases mais jogam onde o repertório tem vários. Jogue o seu lance no tabuleiro, ou
digite-o (as letras dele, depois Enter). Durante a pergunta, a árvore, os engines e suas notas ficam ocultos; eles
voltam com a resposta.

- **Alt+H**: a próxima dica (veja [Dicas, uma etapa de cada vez](#dicas-uma-etapa-de-cada-vez)): o momento (quantos
  lances o repertório tem aqui), a ideia, a peça circulada em azul, o lance (H sozinho começa um lance do peão h).
- **Espaço**: "Não sei", e o lance é mostrado.
- **Esc**: parar. O que foi respondido é mantido; a próxima sessão continua com o que ainda está pendente.

Cada resposta é avaliada sozinha, sem nenhum botão a apertar: certa na primeira tentativa, *bom*; certa após o
momento, a ideia ou a peça de uma dica, ou após mais de 20 segundos, *difícil*; certa depois que o lance foi mostrado,
errada, ou "Não sei", *de novo*. Uma resposta certa mostra o comentário do
repertório sobre o lance e quando a posição volta; a próxima vem com Enter, ou automaticamente após um segundo (o *…* ao
lado muda isso, e o mouse sobre a resposta a segura). Uma errada mostra o lance do seu repertório nas casas dele, em
verde: *Tentar de novo* (Enter) pergunta a posição outra vez; *Ver a árvore aqui* mostra a posição com a aba Árvore;
*Adicionar … ao repertório* torna o lance que você jogou uma segunda resposta aceita ali (Ctrl+Z o desfaz).

No fim: as contagens, os lances que você errou (um clique mostra a posição, com o lance do seu repertório) e *Revisar
agora as … posições erradas*.

As revisões ficam guardadas no perfil ao lado do repertório (`Najdorf.training.json`, e `Najdorf.reviews.jsonl`, uma
linha por resposta): o PGN dele não muda. Um lance alterado no repertório torna a posição dele nova de novo. Nada sai da
máquina. As posições pendentes contam na revisão do dia com os outros tipos (veja [A revisão do
dia](#a-revisão-do-dia)); o Ctrl+K *Treinar o repertório* também. Enquanto uma das suas partidas é jogada ao vivo no Lichess, o treino espera; as posições
na linha de uma das suas partidas por correspondência ficam de fora até ela terminar.

### Nas suas linhas e posições acompanhadas
<!-- en: in-your-lines-and-followed-positions e76e07aa -->

A aba *Nas suas linhas* de um repertório, ao lado de *Árvore*, *Cobertura* e *Treino*, lista as partidas chegadas
desde a sua última visita que passaram pelas suas linhas, isto é, que jogaram ali um dos seus lances: uma base
importada, as suas partidas do Lichess, uma rodada guardada em *Transmissões*. O rótulo dela as conta. Elas são
agrupadas pela linha da árvore em que deixam as suas linhas, com *Partidas* e *Onde elas a deixam*:

- *uma lacuna*, em laranja: um lance do seu adversário para o qual você não tem resposta, ou depois do qual a sua
  linha termina sem o seu lance;
- *preparado*: o lance do seu adversário estava nas suas linhas, e o jogador da partida do seu lado seguiu então outro
  caminho;
- *nas suas linhas até o fim*: as partidas seguiram a linha até o fim dela; *até o último lance*: elas terminaram nela.

Os botões escolhem a fonte: *Todas*, cada base com partidas novas, e *Ao vivo*, as partidas das rodadas de transmissão
que você acompanha, à medida que são jogadas. Um clique numa linha abre as partidas dela na lista da base delas; um
clique em *Onde elas a deixam* mostra a posição no Tabuleiro, com a Árvore. As partidas são medidas em segundo plano
depois de cada importação, sem nenhuma rede; *Cancelar* para uma medição longa. Uma visita de dois segundos ou mais
marca as partidas como vistas; *Mostrar de novo as últimas* mostra as chegadas desde a visita anterior. Uma base que
nenhuma visita viu conta como nova quando foi importada nas duas últimas semanas.

**Posições acompanhadas.** O sino da aba Árvore da página Tabuleiro, ou Ctrl+K *Acompanhar esta posição*, acompanha a
posição mostrada; o botão direito dele, ou *Todas as posições de …* na aba, acompanha um repertório inteiro. Quando
uma partida de uma rodada de transmissão que você acompanha chega a uma posição acompanhada, ou deixa as linhas de um
repertório que você acompanha, um aviso no canto da janela diz isso ("Lindqvist – Rossi acaba de jogar 6.Be2, uma
posição que você acompanha (Rodada 4)"): *Ver* abre a partida no Tabuleiro nesse lance, acompanhada ao vivo; com
*Mais tarde*, o mosaico da transmissão mantém a partida marcada com um sino. Só os lances das rodadas que você
acompanha são lidos: nada mais é pedido ao Lichess. Durante uma das suas partidas ao vivo no Lichess, os avisos esperam
o fim dela, e nenhum é dado sobre a posição de uma das suas partidas em andamento (jogo limpo).

### Estudos de teoria
<!-- en: theory-studies 8ba97ca4 -->

A parte **Teoria** da página Aberturas (ao lado de *Repertórios*, na linha do título dela) guarda seus estudos de
teoria: arquivos PGN anotados, suas análises ou um livro em PGN, e estudos do Lichess. As notas deles aparecem na aba
Árvore da página Tabuleiro, em cada posição que eles comentam, seja qual for a ordem de lances que leva até ela.

*Adicionar um PGN…*, ou um PGN solto na página, adiciona um arquivo: o RookStudio o lê onde está, em segundo plano, e o
lê de novo sozinho quando ele muda no disco. A teoria nunca grava nele, e nada sai da máquina. *De um estudo do
Lichess…* adiciona um dos seus estudos do Lichess lidos nesta máquina (veja [Seus estudos do
Lichess](#seus-estudos-do-lichess)): a cópia dele no seu perfil é lida, e lida de novo junto com o estudo.

O que vira nota: cada posição anotada do arquivo, variantes incluídas, com os comentários antes e depois do lance, os
símbolos dele (!, ?!, ±…), uma avaliação escrita (`[%eval]`), e as setas e casas dele; o comentário de uma partida antes
do primeiro lance é uma nota sobre o início dela. Os comentários do assistente não viram notas (veja [Comentários do
assistente](#comentários-do-assistente)): eles são sobre o lance de uma partida, e o assistente comenta qualquer
posição a pedido. Os comentários dos seus repertórios aparecem do mesmo jeito, com os nomes deles (*Os comentários dos
seus repertórios também*, sob a lista).

Cada estudo mostra seus números: as posições anotadas, os comentários, os símbolos e as avaliações. *Mostrar suas
notas na árvore* (ligado no início) as oculta, ou as mostra de novo. *Abrir no Tabuleiro* (Enter, ou um duplo clique na
lista) abre as partidas dele lá como uma cópia: Ctrl+S salva uma partida em outro lugar, e o arquivo continua como o
autor o escreve. *Retirar da teoria* (Delete) deixa o arquivo onde está, e *Desfazer* o traz de volta. Um arquivo
movido diz isso, com *Encontrar…*.

Na **aba Árvore**, a coluna *Teoria* marca os lances que seus estudos comentam: os símbolos deles, e quantas notas dizem
mais que um símbolo. Sob os lances, **O que seus estudos dizem** lista as notas da posição mostrada: a fonte de cada
uma, onde ela está (*após 7.f4*, *em 7…Qb6*, ou *encontrada por transposição* com os próprios lances quando eles chegam
à posição em outra ordem), o texto e a linha dela, que um clique abre no Tabuleiro no lance dela. O mouse sobre uma nota
de um lance mostra o lance como a seta da árvore; sobre uma nota sobre a posição, as setas e casas dela no tabuleiro.
Na aba **Notação**, *Teoria · 3* acima dos lances diz quantas notas a posição tem, e leva à aba Árvore (Alt+3).
Enquanto uma das suas partidas é jogada ao vivo no Lichess, as notas ficam ocultas junto com a árvore.

### O catálogo de aberturas
<!-- en: the-openings-catalogue 72f9fd45 -->

A parte **Catálogo** da página Aberturas (ao lado de *Repertórios* e *Teoria*, na linha do título dela; Ctrl+K *O
catálogo de aberturas*) lista as 3.865 aberturas que o Lichess nomeia (a tabela dele, CC0), por família, com os nomes
em inglês como os cabeçalhos das partidas os escrevem.

À esquerda, as famílias, primeiro as que têm mais variantes nomeadas, cada uma com o número de variantes. Os botões
*Todas*, *A* … *E* mantêm as famílias com uma linha dessa letra ECO. A busca acima delas (Ctrl+F) aceita palavras de
um nome (*french milner*, sem acentos e apóstrofos se quiser), lances a partir do início (*e4 e6 d4 d5*, numerados ou
não), lances onde o número deles os coloca (*3…c5 4.Nf3*), um código ECO ou o início dele (*C02*, *B9*), ou vários
desses (*Sicilian Bb5*: as linhas da Siciliana que jogam Bb5). As famílias listam então as que ela encontra, as que
têm mais primeiro, cada uma com quantas; Enter ou ↓ vai para as variantes encontradas, Esc a limpa.

No meio, as variantes da família escolhida em árvore: cada uma sob a variante de onde vêm os seus lances (o
Milner-Barry Gambit sob o Paulsen Attack, sob a Advance Variation), na ordem dos códigos ECO, depois dos lances. Uma
linha dá o código ECO, o nome dela sob o do pai, os lances depois dos do pai, e as **partidas** dela: as das suas bases
cuja árvore de aberturas está construída (as que *Minhas bases* soma na aba Árvore) que chegam à posição, por qualquer
ordem de lances, contadas em segundo plano. Sem uma base assim a coluna não é mostrada, e a parte diz isso, com o que
constrói uma. A tabela dá a algumas posições o nome da variante em que estão (a Advance Variation em 3.e5, 3…c5, 4.c3
e 4…Nc6): elas são uma variante, uma linha. Durante uma busca, as variantes encontradas aparecem com aquelas sob as
quais estão, em cinza.

À direita, a variante escolhida: o nome, os lances e a posição dela, e

- *No Tabuleiro* (Enter, ou um duplo clique na linha dela): a posição e os lances dela na notação, com a aba Árvore
  aberta nela; *Voltar* retorna ao catálogo;
- *As partidas dela (…) na lista*: as partidas das suas bases que chegam a ela, na lista da página Bases (a base
  escolhida quando várias têm algumas);
- *O relatório de abertura dela* (veja [O relatório de abertura](#o-relatório-de-abertura));
- *Para o repertório*: os lances dela adicionados ao repertório ativo, ou, sem ele, a um novo do lado que joga o último
  lance dela; Ctrl+Z os retira.

As teclas: ↑ ↓ escolhem uma família, → (ou Enter) a abre; ↑ ↓ escolhem então uma variante, ← volta às famílias, Enter
mostra a variante no Tabuleiro. No Ctrl+K, *Abertura: …* encontra toda abertura nomeada pelas palavras dela, os nomes
mais curtos primeiro (*Milner*, depois Enter: o gambito da Francesa no Tabuleiro).

O nome da abertura da página Tabuleiro aparece sob o tabuleiro, à direita, e na aba Árvore acima dos lances, seja qual
for a fonte da árvore: a última posição dos lances da partida que a tabela nomeia (uma transposição também encontra o
nome dela). Um clique a mostra no catálogo.

## Projetos de análise
<!-- en: analysis-projects 38f83982 -->

Um projeto de análise deixa uma ou mais posições com seus motores por horas ou dias. Eles fazem crescer uma árvore de
análise de lances candidatos e respostas, aprofundam as linhas que importam e guardam tudo o que encontram; você
percorre a árvore e a conduz enquanto ela cresce. A página **Projetos de análise** está na visão pronta *Análise*
(Ctrl+3 quando você a adiciona: o Início a oferece uma vez, *Agora não* mantém suas visões como estão), em *Tudo* e em
Ctrl+K *Projetos de análise*. Uma fila de partidas e uma busca de novidades são mais dois tipos (veja [Uma fila de
partidas](#uma-fila-de-partidas) e [Novidades ao longo de uma linha](#novidades-ao-longo-de-uma-linha)).

- **Um novo projeto**: *Novo projeto…*, ou Ctrl+K *Analisar esta posição a fundo* a partir do Tabuleiro, abre a folha
  dele na página. Ele parte da posição que o Tabuleiro mostra, ou de posições coladas ou lidas de um arquivo (EPD ou
  FEN, uma por linha), cada uma então analisada uma vez e guardada, sem árvore. *Começar* (Enter) o inicia; Esc volta.
- **Predefinições**: *Uma olhada* (10 minutos, 8 segundos por posição, uma árvore estreita), *Uma noite* (8 horas, 15
  segundos, uma árvore média), *Um lance por correspondência* (até você parar, 20 segundos ou 28 meios-lances), ou
  *Personalizado*. *A forma da árvore* contém o resto: a largura, as alternativas no máximo para cada lado, o tempo ou a
  profundidade por posição, o comprimento das linhas, os lances temáticos sempre tentados onde são legais (*Nd5, g4*),
  os limites além dos quais uma linha está ganha ou perdida e não é mais aprofundada, e a verificação de um lance que
  parece melhor que todos, seguido na hora seis meios-lances adiante.
- **O lado preferido**: o lado que você prepara. A árvore procura então seu melhor lance contra toda resposta sensata,
  muito menos posições para a mesma confiança. Escolher um repertório o define e coloca os lances do repertório na
  árvore.
- **O que a árvore sabe desde o início**: suas análises guardadas, as avaliações do Lichess offline (onde aprofundar
  primeiro, nunca um valor; veja [Avaliações do Lichess, offline](#avaliações-do-lichess-offline)), os lances das suas
  bases (primeiro os dos jogadores mais fortes), as tabelas de finais (uma linha que chega às suas peças toma o
  resultado exato delas) e os lances do repertório. Se marcado, também os lances das pessoas, do explorador do Lichess
  (seus jogadores com 2000 ou mais): ele precisa da sua conta vinculada e pede uma posição por vez, primeiro as
  respostas que seus adversários vão jogar de verdade. Cada resposta fica guardada no disco; nada é pedido enquanto você
  joga uma partida ao vivo, nem para uma posição de suas partidas em andamento.
- **Os motores**: um ou mais da sua biblioteca, aqui ou em uma máquina (veja [Máquinas](#máquinas)), cada um em tantas
  cópias de tantos threads. Quando dois motores avaliam uma posição com mais de 0,25 de diferença, a posição vira uma
  tarefa.
- **Os núcleos**: um projeto divide os núcleos que os torneios e o Tabuleiro deixam com seus outros projetos em
  andamento, conforme sua parte. Um torneio que começa vem primeiro, e o projeto continua depois.

A página mostra os projetos à esquerda, a árvore do escolhido no meio e a fila dele à direita.

- **A árvore**: o tabuleiro da posição vista (o lado preferido embaixo), os lances que a árvore tem ali com *Minimax*
  (quanto vale o lance depois de jogadas as melhores respostas que a árvore conhece), *Motor aqui* (a busca da posição
  sozinha), as posições do seu ramo, a opinião de cada motor, *Humanos* (a parte do lance nas partidas jogadas ali: a
  resposta do explorador do Lichess quando está guardada, senão suas bases) e suas marcas. As avaliações são do ponto de
  vista das brancas. ↑ ↓ escolhem um lance, → ou um clique duplo entra nele, ← volta; os botões acima do tabuleiro levam
  de volta a qualquer lance da linha.
- **Conduzir**: *Seguir* (S) só analisa esse lance adiante na posição dele, *Excluir* (E) não o analisa mais. Os lances
  jogados no tabuleiro entram na linha; *Analisar estas posições* (Enter) os manda para o início da fila. *Uma
  alternativa aqui*, *Jogar 10 lances daqui*, *Análise infinita aqui* (até *Terminar* na fila), *Torná-la uma raiz* (o
  tempo do projeto dividido entre suas raízes) e *Marcar…* (crítica, interessante, boa, duvidosa, com sua nota).
- **A fila**: a etapa (procurar alternativas ou prolongar as linhas), as tarefas como quadrados (feitas em cinza, em
  andamento em azul, pedidas por você em laranja, esperando em claro), a posição, o motor e a linha de uma tarefa com um
  clique, com *Terminar*, *Remover* e *Ver a posição*, e o tempo que a etapa ainda precisa. Cada tarefa feita é gravada
  no disco na hora: uma falha ou queda de energia não faz perder nada, e o projeto continua de onde estava.
- **Exportar…**: a melhor linha no Tabuleiro (F4, como variante da partida do Tabuleiro quando ele mostra a posição), no
  repertório do projeto, um livro Polyglot dos lances da árvore (na pasta `books` do perfil), um arquivo EPD de suas
  posições com seus valores.

Toda busca profunda o bastante é guardada, inclusive a do Tabuleiro (20 meios-lances ou mais): a aba Análise diz *Já
analisada* quando uma posição volta por qualquer ordem de lances, com *Inserir a linha*, e a aba Árvore ganha uma coluna
*Os seus* com quanto vale cada lance nas suas análises guardadas. Elas ficam na pasta `kept-analyses` do perfil.

Jogo limpo: um projeto cuja árvore chega à posição de uma de suas partidas em andamento no Lichess espera essa partida
terminar, com a árvore oculta enquanto isso; enquanto você joga uma partida ao vivo, todos os projetos esperam e nenhum
mostra sua árvore.

### Uma fila de partidas
<!-- en: a-queue-of-games 742b360f -->

Uma fila deixa partidas para os seus engines durante uma noite, como mais um tipo de projeto de análise. Numa lista de
partidas, Ctrl+K *Analisar estas partidas…* pega as partidas escolhidas, senão a lista como está filtrada; no
Tabuleiro, *Adicionar a partida à fila de análise* adiciona a partida mostrada. A fila abre na página Projetos de
análise, em pausa: escolha por quanto tempo cada posição é buscada, depois *Começar* (Enter).

Cada partida recebe a revisão que o Tabuleiro lhe dá à mão (Alt+G): as mesmas passadas em nós, numa thread cada, a
partir de um hash vazio, até os nós escolhidos para a última passada (320.000, 1.28 M, 5.12 M ou 20.5 M por posição,
cada um com o tempo estimado). Algumas partidas são revisadas ao mesmo tempo, conforme os núcleos. A tabela mostra o
estado de cada partida (aguardando, a passada em andamento, feita com a precisão de cada lado, pulada, falhou), *Pular*
e *Reiniciar*; um duplo clique abre uma partida no Tabuleiro com a revisão dela. Cada passada feita é guardada no
perfil, para que uma fila continue de onde estava depois de reiniciar o programa. Ela espera enquanto a análise do
Tabuleiro roda, dá primeiro os núcleos a um torneio, e para durante uma partida ao vivo; a página Início a mostra em
*Em andamento*.

Quando marcada, *Nas partidas da base* grava as avaliações ([%eval]) e a anotação, com as configurações de *Anotar a
partida*, nas partidas da base delas à medida que ficam prontas, com uma versão da base guardada antes da primeira
(Bases › Versões a devolve). *Pré-visualização* abre a primeira partida feita, anotada, no Tabuleiro sem gravar nada.

### Novidades ao longo de uma linha
<!-- en: novelties-along-a-line 7332ef18 -->

Uma novidade é um bom lance que as suas bases raramente ou nunca viram; outros programas a chamam de TN, uma novidade
teórica. Procurá-las é mais um tipo de projeto de análise. Ctrl+K *Procurar novidades ao longo desta linha* pega a
linha do Tabuleiro até a posição que ele mostra; na página Aberturas, o botão direito numa linha da árvore de um
repertório (*Procurar novidades neste ramo*, também no Ctrl+K) pega cada uma das suas posições no ramo dela; a página
Projetos de análise também tem *Procurar novidades…*. Uma tela abre na página:

- *A linha*, ou *O ramo*: as posições em que o seu lado joga ao longo dela, a partir do lance 4 no início (todo bom
  lance antes dele já foi jogado; − e + mudam o primeiro), e *Seu lado* para uma linha do Tabuleiro.
- *Um bom lance*: a até 0.30 do melhor. Um engine da sua biblioteca busca juntos os seis melhores lances de cada
  posição (MultiPV 6).
- *Raro*: jogado em no máximo 5 partidas nas suas bases com árvore de aberturas. Marcado, *E o explorador do Lichess*
  também conta as partidas dos jogadores do Lichess com 2000 ou mais: ele precisa da sua conta vinculada, cada posição
  é pedida uma vez e a resposta fica guardada no disco.
- *O tempo*: *profundidade 24 · ~1 min por posição*, ou *uma noite, o ramo*: oito horas divididas entre as posições,
  de um minuto a meia hora cada. No fim da noite a busca entra em pausa; *Retomar* continua.

← → escolhem o tempo, Enter inicia, Esc volta. Sem engine, a tela diz isso e *Engines populares…* abre a lista da
página Engines; a tela fica aberta enquanto isso.

A busca roda em segundo plano, nos núcleos que os projetos de análise têm (uma busca em andamento conta como mais um
projeto); a página Início a mostra em *Em andamento* com o progresso e *Pausar*. Cada posição buscada é guardada na
hora, no perfil, para que uma busca continue de onde estava depois de reiniciar, e nas suas análises guardadas: a aba
Árvore do Tabuleiro mostra quanto vale cada lance na coluna *Os seus*. Nada é buscado enquanto você joga uma partida ao
vivo, nem enquanto uma das suas partidas em andamento está numa das posições dela. Nada sai da máquina, a não ser que
*E o explorador do Lichess* esteja marcado.

Cada posição vira um cartão quando a busca dela termina: *Depois de 3…c5, lance 4 das brancas*, e o lance das partidas
com o valor e as partidas dele (*o lance das partidas: 4.c3, +0.27, 466 partidas*). Quando duas posições ficariam com o
mesmo título, os títulos dão os últimos lances delas até que se distingam (*Depois de 6.Bd3 cxd4 7.cxd4*), e a dica de
um título dá a linha inteira. Abaixo dele, os candidatos: o valor deles (do ponto de vista das brancas, seja quem for
que jogue), as partidas deles (*nunca jogado*, ou quantas) e a distância até o melhor (*a 0.22 do melhor*). Um lance
raro até duas vezes mais longe também é listado, *fora da janela, mantido como referência*. ↑ ↓ escolhem um
candidato, e depois:

- *No Tabuleiro* (Enter): a posição com o lance e a linha do engine depois dele, numa partida própria, com a Árvore ao
  lado.
- *Para o repertório, como variante* (R): no repertório do ramo, senão no ativo do seu lado, senão no primeiro do seu
  lado (um novo quando não há nenhum), onde as linhas dele chegam à posição por qualquer ordem de lances, senão com os
  lances anteriores. Ctrl+Z o desfaz.
- *Aprofundar este candidato* (D): o lance buscado sozinho, seis meios-lances mais fundo, com a continuação, antes das
  posições restantes; o cartão diz então *buscado por mais tempo: +0.05 na profundidade 30* e a linha.

Espaço pausa e retoma a busca; *Excluir…* a remove, e as análises que ela fez continuam guardadas.

## A página Treino
<!-- en: the-training-page f8ae50c7 -->

A página **Treino** reúne o que volta hoje, depois os exercícios por tipo. Ela fica na barra lateral entre Aberturas e
Lichess, nas visões *Estudo* e *Tudo*. Uma visão que você criou antes dela não muda sozinha: a página Início oferece uma
vez adicionar a página à visão mostrada (*Adicioná-la a …*, ou *Agora não*), e enquanto isso o Ctrl+K *Treino* leva
até lá.

O título dela tem dez partes: **Hoje** (a revisão do dia, os tipos de exercícios, os problemas a iniciar),
**Cursos** (partidas anotadas que perguntam o que você jogaria, e as lições de finais, veja [Cursos](#cursos)),
**Problemas** (a mesma escolha de problemas, a base do Lichess guardada no seu disco, seus resultados por tema),
**Cálculo** (os seus lances candidatos e as suas linhas inteiras, veja [Cálculo](#cálculo)), **Coleções** (seus
próprios exercícios, veja [Coleções de exercícios](#coleções-de-exercícios), e os extraídos das partidas de uma base,
veja [Exercícios de uma base](#exercícios-de-uma-base)), **Meus erros** (veja [Seus erros como
exercícios](#seus-erros-como-exercícios)), **Adivinhar os lances** (veja [Adivinhar os
lances](#adivinhar-os-lances)), **Finais** (veja [Finais contra as tablebases](#finais-contra-as-tablebases) e
[Mates](#mates)), **Visão** (veja [Visão do tabuleiro](#visão-do-tabuleiro)) e **Conquistas** (marcos que atravessam
os tipos, veja [Conquistas](#conquistas)). Um cartão para cada tipo de exercício leva à parte dele; *Jogar uma
posição*, depois do cartão de *Adivinhar os lances*, leva a posição da página Tabuleiro para a página Jogar, para
jogá-la contra um engine com um objetivo (veja [Jogar uma posição](#jogar-uma-posição)). Todo exercício dá as suas
dicas da mesma forma (veja [Dicas, uma etapa de cada vez](#dicas-uma-etapa-de-cada-vez)). Tudo funciona offline; o que
vai para o Lichess é informado onde você escolhe.

### A revisão do dia
<!-- en: the-days-review 7a6b13a2 -->

*A revisar hoje* conta o que cada tipo de treino tem pendente hoje, cada um com a sua repetição espaçada (FSRS), numa só
fila: os erros das suas partidas (veja [Seus erros como exercícios](#seus-erros-como-exercícios)), com os lances
errados numa visita guiada, os lances de *Adivinhar os lances* que ficaram sem ponto e as táticas que um engine lhe
deixou e você perdeu (veja [Táticas a encontrar](#táticas-a-encontrar)), as posições dos seus repertórios
(o treino delas continua na página Aberturas, veja [Treinar um repertório](#treinar-um-repertório)), os problemas e os
finais que você errou, as perguntas dos cursos que você errou (veja [Cursos](#cursos)), as posições em que uma partida
jogada com objetivo deu errado (veja [Jogar uma posição](#jogar-uma-posição)) e os exercícios de cálculo que você errou
(veja [Cálculo](#cálculo)). *Revisar tudo* (Enter) os pega um após o outro na página Tabuleiro: seus erros pendentes,
as posições pendentes de cada repertório, os problemas a revisar, os finais, as perguntas dos cursos, os momentos das
posições jogadas, depois os exercícios de cálculo. No fim de cada um, *A seguir: …* (Enter) continua, *Voltar à página
Treino* (Esc) para ali; o que foi respondido é mantido. Ao lado do botão, o tempo que deve levar, pelo ritmo das suas
respostas; embaixo, o que volta amanhã e em até três dias. Quando há erros, problemas ou exercícios de cálculo
pendentes junto com outros tipos, *Só os meus erros*, *Só os problemas* e *Só os exercícios de cálculo* os revisam
sozinhos.

O *Em andamento* da página Início tem a mesma contagem (*35 a revisar hoje · Revisar tudo*), e um clique revisa tudo;
o Ctrl+K *Revisar tudo* também.

### Dicas, uma etapa de cada vez
<!-- en: hints-one-step-at-a-time ee946a99 -->

Um exercício que oferece uma dica a dá como uma escada de quatro etapas: **o momento**, o quanto a posição é crítica
(*O seu adversário acabou de errar: um lance ganha de forma decisiva.*, *Só um lance mantém a vantagem.*, *Há um mate
em 2 lances.*); **a ideia** (*Um garfo, com xeque.*); **a peça**, a casa dela circulada em azul no tabuleiro; **o
lance**, as duas casas dele em azul (num final e numa partida contra um engine, uma seta verde). Alt+H, o botão (*Uma
dica · Alt+H*) ou o Ctrl+K *A próxima dica* sobe uma etapa; o botão então diz o que a próxima dá (*Mais uma · Alt+H (a
ideia)*), e diz *O lance está mostrado* no alto. As etapas mostradas ficam na coluna, as que faltam só pelo título, em
cinza; embaixo delas, o que as próximas etapas custam. Uma etapa sem nada a dizer é pulada. H sozinho começa um lance
do peão h: a dica fica no Alt.

As etapas vêm do que cada exercício sabe, nunca de um modelo de linguagem: os temas do Lichess de um problema, e a
captura a não retomar na hora, senão os fatos do comentário da solução dele; a revisão de um erro (o que o seu lance
custou na partida, os fatos da melhor linha da revisão, senão o tipo dele em *Pontos a trabalhar*); os lances de um
repertório (quantos ele tem ali, um lance importante informado, os fatos do lance, senão a sua nota quando ela não
nomeia o lance); o veredicto das tablebases e quantos lances o mantêm, depois a ideia própria do final; as linhas do
engine de análise, uma busca de um segundo numa thread, numa partida contra um engine e ao adivinhar os lances.

O que as etapas custam depende do exercício:

- **Problemas e coleções**: depois do momento ou da ideia, um problema que você resolve conta como resolvido, mas
  difícil, e o seu rating não sobe (num lote do Lichess, a resposta dele vai como não ranqueada); depois da peça ou do
  lance, ele conta como errado. Na revisão do dia, resolvido depois do momento ou da ideia, ele é avaliado como
  *difícil*. As corridas não têm dica.
- **Woodpecker**: o momento e a ideia deixam o problema certo no ciclo; a peça e o lance o tornam errado ali.
- **Os seus erros e o treino de um repertório**: o momento, a ideia e a peça tornam a resposta *difícil*; o lance a
  torna *de novo*, e ela volta logo.
- **Finais**: nenhuma etapa da peça, já que o lance é o das tablebases; o momento e a ideia são grátis, e o lance faz
  com que o final não conte mais como feito sem ajuda.
- **Uma partida contra um engine**: três dicas por partida; uma posição em que você abre a escada conta como uma,
  sejam quais forem as etapas que você sobe ali, escrita na partida.
- **Adivinhar os lances e os cursos**: um ponto a menos nos pontos do lance para cada etapa mostrada, nunca abaixo de
  zero.
- **Cálculo**: só o momento e a ideia, nunca a peça nem o lance; um ponto a menos no total para cada um.

Nenhuma dica é dada enquanto uma das suas partidas é jogada ao vivo no Lichess.

### Cursos
<!-- en: courses c23a50f8 -->

A parte **Cursos** transforma uma partida anotada numa lição: a partida segue com os comentários e as variantes do
anotador, e para nos momentos dele para perguntar *O que você jogaria?* Nenhum engine julga: qualquer lance legal é
aceito, depois o lance da partida e o que o anotador diz dele são mostrados.

**O que há.** *Em andamento* lista as partidas começadas, a mais recente primeiro, cada uma com as perguntas
respondidas e os pontos (*4 perguntas de 9 · 6 pontos de 18*) e quando foi jogada pela última vez: *Retomar* (Enter,
para a mais recente) continua de onde parou, *Perguntar de novo as erradas* faz de novo as perguntas erradas de uma
partida terminada.
*Incluídos no RookStudio* tem três livros de domínio público, os lances verificados, as variantes passadas para a
notação algébrica, os textos em inglês: *Morphy's Games of Chess*, anotado por Löwenthal (1860), *Chess Fundamentals*
de Capablanca (1921) e *Common Sense in Chess* de Lasker (1896); um clique continua com a primeira partida não feita.
*As lições de finais* explicam uma a uma as posições dos dezoito finais da parte Finais, três partidas por lição, para
serem jogadas contra as tablebases lá; cada final dessa parte tem o seu link *lição ›*. *Suas partidas anotadas*: *Um
arquivo ou uma base…* estuda um arquivo PGN (todas as partidas dele, em ordem), uma partida de uma base (o clique
direito nela na lista de partidas, *Estudar como curso*) ou a partida da página Tabuleiro (Ctrl+K *Estudar como
curso*). O cartão da parte Hoje retoma o curso em andamento mais recente.

**Onde ela para.** *Paradas*: *nos momentos do anotador* (um lance da partida com um comentário, um símbolo !, ?, !!,
??, !? ou ?!, uma variante no lugar dele, ou uma pergunta do autor, veja [Uma pergunta sua na
notação](#uma-pergunta-sua-na-notação)), *em cada lance das brancas*, *em cada lance das pretas*, ou *só nas perguntas
do autor*, que uma partida com perguntas do autor propõe. Os comentários do assistente não são de anotador.
*Relógio*: *nenhuma*, ou *2 minutos por pergunta*; uma pergunta do autor com relógio próprio o mantém, e uma pergunta
cujo tempo acaba conta como errada. Alteradas durante um curso, as escolhas valem para as partidas dele; na parte,
para os próximos cursos.

**Uma pergunta** ocupa a página Tabuleiro, cuja coluna passa a ser a do curso, como fazem os problemas. A coluna lê os
lances desde a última pergunta com os comentários deles (← e → os percorrem no tabuleiro, End volta à pergunta, um
clique num lance mostra a posição dele), depois pergunta *O que você jogaria?*, com o lado que tem a vez e os pontos.
Jogue o seu lance no tabuleiro, ou digite-o. O lance da partida vale todos os pontos da pergunta (2, a menos que o
autor tenha dito outra coisa); o primeiro lance de uma das variantes do anotador no lugar dele, a metade (arredondada
para baixo), a menos que esteja marcado ? ou ??; qualquer outro lance, nada. Uma dica (Alt+H) dá primeiro a dica do
autor quando a pergunta tem uma, depois a ideia, a peça e o lance (veja [Dicas, uma etapa de cada
vez](#dicas-uma-etapa-de-cada-vez)), cada uma com um ponto a menos. O engine, a árvore e suas notas ficam ocultos
durante a pergunta.

**A resposta**: o seu lance e o da partida, os pontos, e o que o anotador diz do lance da partida (o texto da solução
do autor no lugar dele). Quando o seu lance está nas variantes do anotador, a coluna o informa, e diz se ele está
marcado como erro; senão *O anotador não diz nada do seu lance*: ele fica no tabuleiro em laranja enquanto a partida
segue com o dela, e *O lance da partida no tabuleiro* mostra esse outro. Em *As variantes do anotador aqui:*, *Jogá-la*
joga cada uma no tabuleiro, com ← e → percorrendo-a. *Próxima* (Enter) continua; *Perguntar de novo* faz a pergunta
mais uma vez, para praticar, com os pontos da sua primeira resposta mantidos; Esc para, e o que foi respondido é
mantido.

No fim da partida: os pontos dela, uma tabela das perguntas com as suas respostas, os pontos e as dicas delas, e
*Revisar as 3 perguntas erradas* (tantas quantas foram erradas); *A próxima partida* (Enter) quando o curso tem mais.
Uma pergunta que ficou sem ponto volta na revisão do dia (veja [A revisão do dia](#a-revisão-do-dia)), avaliada pelos
pontos quando é feita de novo: todos, *bom*; alguns, *difícil*; nenhum, *de novo*. O andamento de cada partida fica
guardado na pasta `courses` do perfil, um arquivo por partida com o PGN dela, para que ela seja retomada mesmo sem a
fonte; nada sai da máquina. O Ctrl+K tem *Cursos*, *Estudar como curso*, *Retomar o curso: …*, *Lição de finais:
Lucena* e as outras lições, *Curso: …* para cada livro, e *Curso: um arquivo PGN…*.

### Uma pergunta sua na notação
<!-- en: a-question-of-yours-in-the-notation e9fc7cb1 -->

No Tabuleiro de estudo, o clique direito num lance da partida (não de uma variante) oferece *Fazer uma pergunta
aqui…*, ou *Editar a pergunta…* quando ele já tem uma; o Ctrl+K também. O lance vira uma pergunta quando a partida é
estudada como curso. Uma caixa sob os lances dá os *Pontos* dela (2 de início, 99 no máximo); uma *Dica (custa um
ponto)*, mostrada antes das etapas da escada; um *Texto da solução*, mostrado depois da resposta no lugar do
comentário do lance (vazio, o comentário é a solução); um *Relógio (segundos)* (vazio, o relógio do curso, se houver).
*Manter* (Enter) a escreve, *Cancelar* (Esc) deixa o lance como estava, *Remover a pergunta* (Delete, enquanto nenhum
campo está sendo escrito) a retira; Ctrl+Z desfaz cada uma dessas ações. Um “?” azul antes do lance a marca na
notação.

A pergunta é escrita no comentário do lance, como `[%rs question 2 "The king is weak" time=60]`: os pontos, a dica,
depois o texto da solução (`solution="…"`) e o relógio, em qualquer ordem. Outro programa a mantém no comentário, ou a
deixa de fora; o PGN continua legível. Uma partida com perguntas suas propõe *só nas perguntas do autor* quando é
estudada como curso (Ctrl+K *Estudar como curso · as perguntas do autor*).

### Problemas
<!-- en: puzzles 51014db4 -->

O Lichess publica seus problemas todo mês como uma base (database.lichess.org, CC0): 6.193.530 problemas em novembro de
2026, cada um com o rating, os temas e, antes do lance 20, a abertura. O RookStudio a guarda no seu disco e lhe dá
problemas dela sem rede.

**A base.** *Baixar* busca o arquivo (cerca de 295 MB) e o lê à medida que chega para um armazenamento de cerca de 293
MB no perfil; o arquivo em si não é guardado. Um download interrompido (*Cancelar*, a rede, o programa fechado)
continua de onde parou: *Continuar*, ou *Recomeçar*. *Um arquivo já baixado…* lê em vez disso
`lichess_db_puzzle.csv.zst` do seu disco. Depois disso: *Atualizar* pergunta a database.lichess.org a data do arquivo e
lê um mais novo enquanto os problemas guardados continuam disponíveis; *Remover os problemas* libera o disco (seu
rating, seus resultados e seus problemas a revisar ficam, guardados à parte). Nada sai da máquina além do pedido do
arquivo.

**A escolha.** *Offline* (a base) ou *Online* (a sua conta do Lichess, veja [Problemas do Lichess
online](#problemas-do-lichess-online)); um tema entre os primeiros oferecidos, cada um com a frequência com que você o
resolve na primeira tentativa, ou em *Todos os temas…*, que lista cada tema e cada abertura com os seus problemas
(digite algumas letras para encontrar um); e uma dificuldade, um dos cinco níveis do Lichess: *Muito fácil* (600 pontos
abaixo do seu rating), *Mais fácil* (300 abaixo), *Seu rating*, *Mais difícil* (300 acima), *Muito difícil* (600 acima).
*Começar · 20 problemas* (Enter) inicia uma série perto do rating escolhido, nunca com um problema que você já viu; o
Ctrl+K tem *Problemas: Garfo* e os outros temas, que iniciam uma série na hora. A escolha fica guardada para a próxima
vez. *Como* dá uma série, uma corrida (veja [Corridas](#corridas)) ou ciclos Woodpecker (veja
[Woodpecker](#woodpecker)); *De onde* *Uma coleção* pega os seus próprios exercícios (veja [Coleções de
exercícios](#coleções-de-exercícios)).

**Uma faixa de rating.** Offline, *Faixa…* permite que você mesmo escolha o rating dos problemas, seja qual for o seu:
de 1400 a 1600, por exemplo. O controle deslizante vai de 400 (e abaixo) a 3000 (e acima), de 50 em 50 pontos; atrás
dele, os problemas do tema escolhido por rating, com o seu rating tracejado. Arraste um limite, ou dê o foco a ele (Tab,
ou um clique) e mova-o com ←/→ (50 pontos) ou Page Up/Page Down (200); Enter ou um clique duplo permite digitá-lo
exatamente. A linha abaixo diz quantos problemas da faixa você nunca viu. Uma série os sorteia em toda a faixa e nunca
fora dela: quando ela tem menos de 20, a série é mais curta, e a linha avisa antes de começar. Esses problemas contam
para o seu rating como os outros. No Ctrl+K, uma faixa digitada depois do tema inicia uma série na hora: “problemas
garfo 1400-1600”, “problemas 1800-2000”. Online, o Lichess só conhece os seus cinco níveis: uma faixa escolhida offline
pede *Seu rating* lá, e fica para os problemas offline.

**Uma série** ocupa a página Tabuleiro, cuja coluna passa a ser a do problema, como faz o treino dos repertórios; a
partida do tabuleiro espera entre as partidas recentes e volta depois. O tabuleiro mostra a posição do seu lado, com o
lance do adversário que acabou de ser jogado em verde-claro. Jogue o seu lance no tabuleiro, ou digite-o (as letras
dele, depois Enter); o RookStudio joga as respostas do adversário, o resto da solução. Durante a pergunta, o engine, a
árvore e suas notas ficam ocultos, assim como os temas do problema.

- **Alt+H**: a próxima dica (veja [Dicas, uma etapa de cada vez](#dicas-uma-etapa-de-cada-vez)); depois do momento ou
  da ideia, o problema resolvido conta como difícil e deixa o seu rating como está; depois da peça (a casa dela
  circulada em azul) ou do lance, ele conta como errado.
- **Espaço**: "Não sei"; a solução é mostrada e o problema conta como errado.
- **Esc**: parar; o que foi respondido é mantido.

Certo: a solução em lances, a variação do seu rating e os temas do problema; *Próxima* vem com Enter, ou
automaticamente após um segundo (a configuração do treino dos repertórios); *Analisar aqui* (Alt+A) inicia o engine na
posição; *A partida em lichess.org* abre a partida de onde o problema vem. Qualquer lance que dá mate está certo, como
no Lichess. Errado: o seu lance em laranja e o primeiro lance da solução como uma seta verde; *Tentar de novo* (Enter)
o joga de novo, sem contar de novo; *A solução lance a lance* (→) a joga um lance de cada vez; *Próxima* continua.

No fim: os problemas resolvidos na primeira tentativa, os errados, a variação do seu rating e os errados (um clique
mostra a posição com a solução); *Revisar os 3 agora* (tantos quantos foram errados) os pergunta de novo sem contar,
*Voltar à página Treino* sai.

**Seu rating** é o do próprio RookStudio, calculado com o Glicko-2, como o Lichess calcula os ratings de problemas: um
problema resolvido na primeira tentativa, sem dica, é uma vitória contra o rating do problema; resolvido depois do
momento ou da ideia de uma dica, ele deixa o rating como está. Ele começa no seu rating de problemas do Lichess quando a
sua conta está vinculada, senão em 1500, e muda rápido enquanto é novo; os resultados
dos problemas offline não podem voltar para o Lichess. *Seus problemas*, o último cartão da parte Problemas, diz como
você se sai em um período (veja [Seus problemas](#seus-problemas)).

Um problema que você erra vira um cartão da revisão do dia: ele volta amanhã, depois com intervalos maiores a cada vez
que você o resolve; errado de novo, mais tarde na mesma série, depois no dia seguinte. Tudo isso fica guardado na pasta
`puzzles` do perfil (`rating.json`, `results.jsonl` uma linha por problema, `review.json`), e a base em
`lichess-puzzles`.

### Problemas do Lichess online
<!-- en: lichess-puzzles-online 299a9a40 -->

*Online* dá problemas da sua conta do Lichess: problemas que você nunca viu, no seu rating do Lichess, cujos
resultados voltam para o Lichess. Isso precisa da sua conta vinculada (veja [Vincular sua conta](#vincular-sua-conta));
na primeira vez, o Lichess pede mais duas permissões, *puzzle:read* e *puzzle:write*: *Autorizar no Lichess…* abre a
página dele, sua conta continua vinculada nesse meio-tempo, e o token substituído é revogado.

*Pedir um lote · 50 problemas* pede ao Lichess cinquenta problemas do tema e da dificuldade escolhidos. O lote fica
guardado no seu disco: ele também é resolvido offline, em quantas séries você quiser (*Retomar · restam N*). *Ranqueada*
ou *Não ranqueada, para experimentar* é enviado com cada resposta; um problema resolvido depois do momento ou da ideia
de uma dica vai como não ranqueado. No fim do lote, as respostas dele vão para o Lichess num só pedido; seu rating do
Lichess muda então, e a página diz quando as últimas respostas foram aceitas. O Lichess pede que os programas não baixem
a coleção dele por esses pedidos: a base existe para isso.

**Vários temas.** Cada tema guarda o seu próprio lote, dez no máximo: escolha outro tema e peça o lote dele, os outros
esperam por você. *Seus lotes* mostra todos, cada um com o que foi feito, *Retomar* e *Enviar N respostas*, que não
espera o fim do lote: seu rating muda então, e o lote continua. Um lote terminado não é seguido de outro sozinho: *Pedir
outro lote* o solicita. A cruz (ou Del) abandona um lote, depois de confirmar; as respostas dele são enviadas antes. Em
Ctrl+K, “Problemas do Lichess: garfo” retoma o lote desse tema, e “Enviar minhas respostas ao Lichess” envia as de todos
os lotes.

Quando o Lichess não consegue aceitar as respostas, elas ficam no disco, informadas com o que fazer: pedidos demais
(429), enviadas de novo sozinhas um minuto depois, mesmo que o RookStudio tenha sido fechado nesse meio-tempo; a rede
caída, enviadas de novo um minuto depois; o token recusado, enviadas assim que a conta for vinculada de novo. *Tentar
de novo agora* não espera. O que sai da máquina: o lote pedido (o tema ou a abertura, a dificuldade), depois o id de
cada problema com certo ou errado, ranqueado ou não.

### Seus problemas
<!-- en: your-puzzles ccf626dc -->

O último cartão da parte Problemas diz como você se sai nos problemas, a partir das suas respostas guardadas no perfil,
calculado no seu computador: nada sai dele.

- **O período**: *Hoje* (desde as 4 da manhã, quando começa o dia de treino), *7 dias*, *30 dias*, *90 dias* ou *Tudo*;
  primeiro 30 dias, e sua escolha fica guardada.
- **Os números**: os problemas jogados; a parte certa na primeira tentativa; a performance, o rating com o qual essas
  respostas eram esperadas contra os ratings dos problemas, como a performance de um torneio, dita em relação ao seu
  rating (nenhuma abaixo de 5 problemas; tudo certo ou tudo errado, 400 acima do mais difícil ou abaixo do mais fácil);
  seu rating, sua variação e sua curva no período; os problemas da revisão do dia, que um clique abre.
- **A trabalhar, pontos fortes**: os temas com 5 problemas ou mais no período, classificados pela performance. Abaixo do
  seu rating, o mais baixo primeiro, estão a trabalhar; acima, o mais alto primeiro, são seus pontos fortes; cinco de
  cada. Cada barra vai do seu rating, a linha do meio, até a performance do tema, 300 pontos nas pontas. Os temas que
  dizem o comprimento de um problema, sua avaliação ou sua origem (*Problema curto*, *Esmagador*, *Partidas de
  mestres*…) não são classificados. Um clique num tema o escolhe no bloco acima para sua próxima série, com sua
  dificuldade e seu modo; Enter a começa. *Por abertura* classifica da mesma forma as famílias de aberturas; um problema
  tirado depois do lance 20 não tem.
- **Todos os temas**: cada tema do período numa tabela, ordenada com um clique numa coluna; em cinza, os que têm menos
  de 5 problemas.
- **Os problemas do período**: os mais recentes primeiro, *Só os errados* se quiser, 50 de cada vez. Um clique num deles
  mostra sua posição, seu lance em laranja quando você errou, a solução em verde. *Jogar de novo, sem contar* (Enter na
  linha mostrada) o coloca no Tabuleiro, sem mexer no seu rating nem nestes números; *Analisar aqui* o abre no Tabuleiro
  com a engine; *A partida em lichess.org* abre a partida de onde ele vem.

O que conta: os problemas de uma série offline e dos lotes do Lichess resolvidos aqui, certos na primeira tentativa sem
dica, como seu rating os conta. A revisão do dia repete problemas já vistos, e as corridas, os ciclos Woodpecker e as
coleções têm números próprios: nenhum deles está neste cartão.

Cada resposta agora guarda seu problema (a posição, os lances, a abertura). As guardadas antes, que não o têm, encontram
o seu uma vez na base, em segundo plano, quando o cartão precisa (por abertura, ou na lista dos problemas do período):
uma linha mostra o andamento, *Cancelar* a interrompe. Sem a base no disco, elas ficam sem abertura nem posição. O que
foi encontrado fica guardado no arquivo `puzzles/past.json` do perfil.

*Seu painel no lichess.org*, quando sua conta está vinculada, abre a própria página do Lichess no seu navegador, para os
problemas resolvidos lá; o RookStudio não envia nada. No Ctrl+K, *Problemas: seus números* mostra o cartão, e
*Problemas: seu tema mais fraco* começa uma série do tema mais distante abaixo do seu rating.

### Corridas
<!-- en: races 5ed5a248 -->

*Como*, na parte Problemas, dá três corridas além de *Uma série*, na base offline ou numa coleção. O seu rating fica
como está: velocidade não é força.

- **Contra o relógio**: 3 ou 5 minutos; cinco certos seguidos somam 5 segundos, um erro tira 10 e o próximo problema
  vem. Em outros lugares, Puzzle Storm ou um Puzzle Rush cronometrado.
- **Sem erros**: sem relógio, até o primeiro erro; um problema pode ser pulado (Espaço). Em outros lugares, Puzzle
  Streak.
- **Três erros**: o terceiro erro a encerra, sem relógio ou com 3 ou 5 minutos. Em outros lugares, o Survival do Puzzle
  Rush.

Os problemas ficam mais difíceis um após o outro: o primeiro 400 pontos abaixo do seu rating, depois 30 a mais a cada
um, nunca o mesmo duas vezes numa corrida, os do último mês por último. Uma corrida acontece na página Tabuleiro: o
próximo problema vem na hora, sem dica nem *Não sei*, com o engine, a árvore e suas notas em silêncio até o fim; Esc
duas vezes a interrompe (o relógio continua depois da primeira). No fim: a sua pontuação contra o recorde do modo, do
relógio e do tema (o de hoje e o desta semana ao lado), os problemas errados, o mais difícil resolvido, o tempo por
problema, e todos os problemas em ordem (um clique mostra a posição e a solução); *Outra* (Enter), *Revisar os 4
agora*, *Voltar à página Treino*. Um problema errado vai para a revisão do dia; o interrompido pelo fim do tempo, não.
O Ctrl+K tem *Corrida: contra o relógio, 3 min* e as outras. As corridas ficam guardadas em `puzzles/races.jsonl` no
perfil.

### Cálculo
<!-- en: calculation ca423fcb -->

A parte **Cálculo** pede linhas inteiras onde os problemas pedem o primeiro lance: os lances que você consideraria, os
seus candidatos, depois cada um calculado até o fim, os lances dos dois lados digitados sem mover as peças, e o que
você acha da posição ali; o engine de análise verifica tudo no fim.

**A escolha.** *De onde*: *Problemas do Lichess de 3 lances ou mais* (os problemas da base no seu disco cuja solução
tem 3 lances ou mais para você, dos temas *long* e *veryLong* do Lichess, perto do seu rating de problemas, nunca um já
tentado), *uma coleção* (veja [Coleções de exercícios](#coleções-de-exercícios)) ou *seus erros* (veja [Seus erros
como exercícios](#seus-erros-como-exercícios)); sem a base, a parte diz que o download dela está na parte Problemas.
*Como*: *só os candidatos*, *os candidatos e depois as linhas* (proposto), ou *uma linha às cegas*, uma linha desde o
início sem os candidatos. *Iniciar* (Enter). *Seus exercícios* conta os tentados, os resolvidos e os pontos, e lista
os seis últimos. O Ctrl+K tem *Cálculo*, *Um exercício de cálculo* e *Uma linha às cegas*.

**Um exercício** ocupa a página Tabuleiro, com as etapas dele nomeadas no alto da coluna. O tabuleiro mostra a
posição, com o último lance do adversário informado acima dele; ele não aceita nenhum lance, e o engine, a árvore e
suas notas ficam ocultos até o veredicto.

1. *Quais lances você consideraria?* Digite cada candidato (a primeira letra dele abre o campo do lance, nas letras da
   sua notação ou nas inglesas), Enter depois de cada um, cinco no máximo; um clique num candidato o retira, Backspace
   retira o último. *Meus candidatos estão prontos* (Ctrl+Enter).
2. *Calcule cada candidato até o fim*: um campo para cada um, a linha inteira, os lances dos dois lados um após o
   outro, com os números opcionais, o candidato digitado de novo no começo ou não. Tab e Shift+Tab vão de uma linha à
   seguinte (Enter também); ↑ e ↓ num campo escolhem o veredicto no fim dela, *mate*, *Brancas vencem*, *igual* ou
   *Brancas perdem* (os das pretas quando você joga de pretas), e uma linha que termina em `#` diz *mate* sozinha. Um
   lance que não pode ser jogado é informado no lugar dele (*34.Ne2 não pode ser jogado aqui*, ou qual peça, quando
   duas podem) e segura a verificação; Esc sai de um campo, com o texto mantido, e interrompe o exercício fora de um. O
   tabuleiro não se move: Shift mantido sozinho mostra a posição no fim da linha em foco enquanto é mantido, um toque a
   mostra por dois segundos, assim como *Mostrar o fim da linha · Shift*; o Shift de uma letra maiúscula não faz nada.
   *Verificar* (Ctrl+Enter); *Voltar aos candidatos*.
3. *O veredicto*. Enquanto o engine verifica, uma barra diz até onde ele foi (*7 posições de 10 · restam cerca de
   3 s*); Esc volta às linhas. Depois: os candidatos, quantos dos bons lances você encontrou e se o melhor está entre
   eles, os outros com o que perdem; cada linha com o título em cor (*certa até o fim*, *a sua linha para em …*,
   *certa, mas não o seu veredicto*) e os pontos dela; onde ela parou, o lance melhor do engine e a linha dele
   (*Brancas não capturam: …*); o fim dela e o veredicto do engine contra o seu (*Você achou: Pretas vencem.*). *No
   tabuleiro* mostra a posição onde uma linha foi pesada, *A linha do engine* joga a do engine; ← e → a percorrem,
   Home volta ao exercício. *Outro exercício* (Enter), *Voltar à página Treino* (Esc).

Com *só os candidatos*, as linhas ficam de fora; com *uma linha às cegas*, a única linha é digitada desde o início, com
o primeiro lance dela pesado como um candidato.

**O juiz** é o engine de análise, numa thread, num processo próprio: dois segundos e cinco linhas na posição do
exercício enquanto você digita os candidatos, depois cerca de um segundo por posição. Quando nada é digitado por um
momento, ele busca adiantado as posições de que as suas linhas vão precisar, e não diz nada antes do veredicto. Um bom
lance está a até 0,3 peão do melhor; quando o melhor dá mate, um lance que também dá mate. Uma linha é seguida lance a
lance, os seus lances bons e os do adversário a melhor defesa (a até 0,3 peão do melhor do engine; quando o melhor
mantém uma vitória de 2 peões ou mais, qualquer resposta que mantenha uma vitória; quando leva mate, uma defesa que dure
o mesmo tanto), até o primeiro lance dela que não seja. O seu veredicto é pesado no fim da linha, ou onde ela parou:
*mate* precisa de um mate; *vencem*, um mate ou +1,00 e mais; *igual*, a até 2 peões e nenhum mate; *perdem*, um mate
contra você ou −1,00 e menos. As avaliações são as do lado que você joga.

**Os pontos**: 1 por bom lance encontrado entre os candidatos, 1 a mais para o melhor (o primeiro lance de uma linha às
cegas: 2 no máximo); para cada linha, 1 por lance certo, 3 no máximo, todos os 3 para uma linha certa até um mate ou um
afogamento, e só quando o veredicto dela está certo. Uma dica (Alt+H, durante os candidatos ou uma linha às cegas) dá
só o momento e a ideia, nunca a peça nem o lance, e tira um ponto do total. Um exercício com menos da metade dos
pontos está errado: ele volta na revisão do dia a partir do dia seguinte, de novo como cálculo (veja [A revisão do
dia](#a-revisão-do-dia)), avaliado como *de novo* se errado de novo, *difícil* com uma dica ou abaixo de três quartos
dos pontos, senão *bom*. Cada exercício respondido é uma linha do `calculation/results.jsonl` do perfil, os cartões
dos errados ficam em `calculation/cards.json`; nada sai da máquina.

### Coleções de exercícios
<!-- en: collections-of-exercises 810ebe55 -->

A parte **Coleções** guarda os seus próprios exercícios. *Importar exercícios…* (Ctrl+O, um arquivo solto na página
Treino, ou o Ctrl+K *Importar exercícios…*) lê um arquivo em segundo plano, com *Cancelar*:

- EPD: a posição, e bm (o lance a encontrar, ou vários) ou am (o lance a evitar); id e c0 dão o nome e o
  comentário;
- PGN: cada partida um exercício, o FEN dela a posição, os lances dela a solução (o RookStudio joga os do adversário),
  uma variante outro lance aceito;
- uma lista de FEN (.txt, um por linha): sem solução, o engine julga.

Antes de guardar qualquer coisa, a importação diz o que leu e as linhas que deixou de fora, com o número e o motivo
(um bm ilegal, um rei faltando): corrija-as no arquivo e importe-o de novo, e só as posições novas entram. *Os errados
vão para a revisão* manda os exercícios errados para a revisão do dia; fica desmarcado de início, para uma suíte de
testes (marcado de início para os exercícios extraídos de uma base, veja [Exercícios de uma
base](#exercícios-de-uma-base)). A lista dá de cada coleção os exercícios, os resultados e os cartões; o menu ⋯ dela a
abre, a resolve, a renomeia (F2), a exporta como EPD ou PGN, zera os resultados dela ou a exclui (Del): uma barra diz o
que vai embora, e Ctrl+Z a traz de volta.

**A página de uma coleção** (Enter nela, um duplo clique, ou *Abrir* no menu ⋯ dela) lista os exercícios dela numa
tabela de seis colunas: *Partida* (o número dela na base; um clique abre a partida na página Tabuleiro no lance do
exercício), *O lance* a encontrar, *Ele…* (*ganha claramente* ou *salva a partida*), *O melhor · o seguinte* (as duas avaliações,
e o lance seguinte), *Na partida* (*encontrado*, ou *não encontrado:* e o lance que o jogador escolheu) e *Temas*, como
etiquetas. Acima dela: a contagem (*931 exercícios, a busca continua* enquanto a busca dela roda), *Resolver · Enter*,
*Só os não encontrados* (os que o jogador não encontrou na partida: a tabela e *Resolver* pegam só eles) e
*Exportar…*: o EPD escreve cada lance a encontrar como bm e as chaves dos temas em c0 (em c1 depois de um comentário);
o PGN escreve cada partida até a posição a partir da base dela, o lance jogado ali e a solução como variante (só a
posição quando a base não existe mais). Esc, ou *‹ Coleções*, volta à lista.

Uma coleção é resolvida a partir da parte Problemas: *De onde* *Uma coleção*, depois *Como*: uma série de 20 na ordem
dela, de onde parou, ou uma corrida, com os exercícios embaralhados. Uma solução escrita decide; sem ela, e para am, o
engine de análise julga: 2 segundos na posição, 2 depois do seu lance, certo a até 0,3 peão do melhor (0,5 para am),
como para os seus erros. Uma corrida com relógio deixa de fora os exercícios que o engine julga. Uma dica custa como nos
problemas (veja [Dicas, uma etapa de cada vez](#dicas-uma-etapa-de-cada-vez)): depois do momento ou da ideia, um
exercício resolvido não conta mais como certo na primeira tentativa nos resultados da coleção; depois da peça ou do
lance, ele está errado. As coleções não mexem no seu rating. Elas ficam guardadas na pasta `puzzles/collections` do perfil.

### Exercícios de uma base
<!-- en: exercises-from-a-database a8514eca -->

Qualquer base sua contém exercícios: posições das partidas dela em que um lance ganha, ou salva a partida, encontradas
pelo engine em segundo plano e reunidas numa coleção (veja [Coleções de exercícios](#coleções-de-exercícios)).
*Extrair exercícios…*, na barra da lista de partidas ao lado de *Relatório*, na própria página da base, ou no Ctrl+K na
página Bases, abre um painel sob a lista, que continua à sua disposição nesse meio-tempo. Ele pega as partidas
escolhidas na lista, senão as do filtro, senão todas as partidas da base (*Extrair exercícios · as 1.240 partidas do
filtro*). Uma base lida sem cópia não tem nenhum: importe primeiro as partidas dela para uma. Esc fecha o painel.

- **Quais**: *Um lance ganha claramente*: o melhor lance +2 ou mais, o seguinte +0,5 no máximo, logo após um erro do
  adversário que entregou 2 peões ou mais (o melhor do lado que tem a vez agora, contra a visão que ele tinha da
  posição antes do lance do adversário). *Um lance salva a partida*: o melhor −0,5 ou mais, o seguinte −2 no máximo,
  sem precisar de erro. Um lance que ganha sem um erro logo antes dele não é nenhum dos dois, mesmo quando todos os
  outros lances perdem: ele dá continuidade ao que foi ganho antes. Ficam de fora: uma recaptura na casa que o lance do
  adversário acabou de tomar, e uma fuga do xeque com três lances legais ou menos.
- **Nas partidas**: a partir do lance 10, *os dois lados* ou *o lado dos seus nomes* (veja [Seus nomes](#seus-nomes)).
- **Engine**: o engine de análise com as opções da biblioteca dele, em processos de uma thread cada, um hash de 64 MB,
  o modo de análise ligado, uma nova partida para cada partida. Cada posição passa por uma triagem a 100.000 nós com
  duas linhas; as que a triagem mantém são confirmadas a 1.000.000 de nós, de novo com duas linhas. As threads dele
  são escolhidas da parte do computador: os torneios, a página Tabuleiro, um bot do Lichess, os projetos de análise e
  as buscas de novidades ficam primeiro com os seus núcleos, a busca pega o que eles deixam, e um processo espera
  enquanto não há nenhum.
- **O que custa**: uma estimativa a partir da própria medida do RookStudio, 2,8 s por partida numa thread e cerca de
  90 exercícios para 100 partidas (54 vitórias e 36 salvamentos nas primeiras 100 partidas da base do Lichess de
  janeiro de 2013); o tempo é para as threads escolhidas. Só com o lado dos seus nomes, só as suas partidas contam, e
  metade dos exercícios.
- **O resultado**: uma coleção com o nome da base e das partidas (*Exercícios · Lichess, January 2013 · Elo 1800*: as
  palavras do filtro, ou quantas partidas foram escolhidas), preenchida à medida que a busca avança. Os exercícios dela
  são resolvidos como os das outras coleções, com o lance do engine como o lance a encontrar; os erros deles vão para a
  revisão do dia (*Os errados vão para a revisão*, marcado de início).

*Iniciar, em segundo plano* (Enter) a começa. O cartão dela então toma o lugar do painel: *A busca de exercícios está
em andamento* (ou *está em pausa*, *espera enquanto o Tabuleiro analisa*, *espera: uma partida está sendo jogada ao
vivo*, *espera um núcleo livre*), uma barra, as partidas feitas, os exercícios encontrados e o tempo restante (*1.240
partidas de 17.018 · 931 exercícios · faltam cerca de 1 h 55 min*, a partir do próprio ritmo dela depois de algumas
partidas feitas), *Pausar* (depois *Retomar*), *Cancelar (o que foi encontrado fica)*, *Resolver os já encontrados* e
*A coleção*. O *Em andamento* da página Início tem a linha dela, com um clique que leva de volta ao cartão, e
*Cancelar*; o Ctrl+K tem *A busca de exercícios: pausar* (ou *retomar*), *A busca de exercícios: cancelar* e *A busca
de exercícios: resolver os já encontrados*.

A busca espera enquanto a página Tabuleiro analisa (a análise, ou a de uma partida), e enquanto uma das suas partidas
no Lichess bloqueia as ajudas (veja [Jogo limpo](#jogo-limpo)); em pausa, ela libera os engines. Uma busca roda por
vez: o painel de outra base diz qual está rodando, com *A coleção dela* e *Cancelá-la (o que foi encontrado fica)*.
Fechar o RookStudio a interrompe, e ela continua de onde estava na próxima inicialização, com uma partida em andamento
percorrida de novo, nada encontrado duas vezes; o estado dela fica guardado no `exercise-hunt.json` do perfil. Um
engine que falha a põe em pausa, com o motivo; excluir a coleção dela a interrompe. No fim, um aviso diz quantos
exercícios foram encontrados e onde, e o log guarda as contagens depois de cada filtro: as partidas e as posições
buscadas, aquelas em que um lance decide, as que restam sem as recapturas e as fugas forçadas, as mantidas para a
confirmação, os exercícios (vitórias e salvamentos) e os não encontrados na partida, e o tempo do engine.

Cada exercício guarda a partida dele (a base, o número, o lance, os jogadores, o evento, a data e o resultado), o que o
lance dele faz, a avaliação do melhor lance e a do seguinte com esse lance, o lance jogado na partida, a linha do
engine, e quatro temas no máximo, a partir dos fatos do comentário do melhor lance e da linha dele: os temas dos
problemas do Lichess quando um se encaixa (*Garfo*, *Cravada*, *Peça pendurada*, *Mate em 2*…) e alguns próprios do
RookStudio (*Xeque*, *Dama ganha*, *Ameaça de mate*…), um xeque primeiro. Nada sai da máquina.

### Woodpecker
<!-- en: woodpecker b20c5e45 -->

*Como* *Woodpecker* resolve um conjunto fixo em ciclos, cada um com a meta de metade do tempo do anterior (o método de
Axel Smith e Hans Tikkanen, *The Woodpecker Method*). *Um novo conjunto…* o sorteia uma vez: problemas da base por
temas, ratings (proposto: o seu rating menos 200 a mais 100) e tamanho (de 50 a 500, proposto 100), os nunca vistos
primeiro; ou uma coleção, inteira ou os primeiros exercícios dela. Um só conjunto fica em andamento por vez.

O primeiro ciclo não tem meta: ele mede. Cada ciclo embaralha a ordem; o relógio dele conta o tempo gasto nos
problemas, não as pausas: Esc o pausa, e a linha da página Início ou a parte Problemas o retoma de onde parou. Um
problema errado mostra a solução e volta no próximo ciclo; ele não vai para a revisão do dia. Alt+H dá as dicas (veja
[Dicas, uma etapa de cada vez](#dicas-uma-etapa-de-cada-vez)): o momento e a ideia delas deixam um problema certo no
ciclo, a peça e o lance o tornam errado. No fim de um ciclo: os tempos e os acertos dos ciclos, e a próxima meta (metade da última, nunca abaixo de 10 segundos por problema) após dois
dias de descanso, propostos e nunca impostos; a página Início diz quando o próximo ciclo está pronto. Um ciclo que
cumpre a meta com 95 % de acertos encerra o conjunto. Os conjuntos esperam na parte Coleções com os seus ciclos:
*Retomar*, *Reiniciar* (um novo ciclo 1), *Excluir…* (Ctrl+Z o traz de volta). O seu rating fica como está. Os
conjuntos ficam guardados na pasta `puzzles/woodpecker` do perfil.

### Seus erros como exercícios
<!-- en: your-mistakes-as-exercises 9d3a8305 -->

Os erros das suas próprias partidas voltam como exercícios: a posição antes do seu lance, para encontrar melhor. Suas
partidas são aquelas em que você joga com um dos seus nomes (veja [Seus nomes](#seus-nomes)), nas suas bases. Cada uma
delas que tem uma revisão (veja [A revisão de uma partida](#a-revisão-de-uma-partida)) dá os lances que a revisão
marcou com **?** e **??** do seu lado, onde um lance melhor é claro: a revisão buscou a posição a fundo o bastante para
nomear o melhor lance dela (pelo menos a terceira passada), e a partida não estava decidida de qualquer jeito (o melhor
lance da revisão mantém você na partida; o seu lance não mantinha uma vitória). As imprecisões (?!) ficam de fora:
raramente têm uma só boa resposta.

A parte **Meus erros** conta os exercícios e as partidas de onde eles vêm, os pendentes hoje, os novos e os que você
sabe, para mais tarde. Os tipos deles vêm dos *Pontos a trabalhar* de cada revisão: garfos, peças deixadas penduradas,
finais de torres…; um botão para cada um limita a lista e a sessão a esse tipo, *Todos os tipos* pega todos. A lista dá
de cada exercício a partida, onde e quando ela foi jogada, o seu lance e o da revisão, e quando ele volta. *Começar · N
exercícios* (Enter) pergunta os pendentes, depois os novos de hoje (tantos por dia quanto as posições novas dos
repertórios).

Suas últimas partidas sem revisão aparecem sob a lista: *Revisá-las · em segundo plano* as revisa uma após a outra,
como a página Tabuleiro revisa uma partida (o engine dela, as configurações dela, os processos deixados ao lado de um
torneio), cada revisão guardada com a sua partida; os exercícios delas chegam partida a partida. O progresso, o tempo
restante e *Cancelar* aparecem nesse meio-tempo; as revisões esperam enquanto a página Tabuleiro analisa.

**Um exercício** ocupa a página Tabuleiro, cuja coluna passa a ser a do exercício, como faz o treino dos repertórios: a
partida até a posição, do seu lado, com o último lance do adversário em verde-claro; sob o tabuleiro, quando ela foi
jogada e o que você jogou então. Jogue o seu lance no tabuleiro, ou digite-o. O melhor lance da revisão está certo na
hora; qualquer outro lance é buscado pelo engine da revisão nas configurações da revisão (uma thread, o número de nós
dela, com a tabela vazia), e está certo quando perde no máximo 0,3 peão contra o melhor da revisão, ou mantém uma
vitória que a revisão não marcaria. O engine, a árvore e suas notas ficam ocultos durante a pergunta.

- **Alt+H**: a próxima dica (veja [Dicas, uma etapa de cada vez](#dicas-uma-etapa-de-cada-vez)): o momento (o que o seu
  lance custou na partida), a ideia, a peça circulada em azul, o lance.
- **Espaço**: "Não sei"; o lance da revisão é mostrado.
- **Esc**: parar; o que foi respondido é mantido.

Cada resposta é avaliada sozinha, como uma posição de repertório: certa na primeira tentativa, *bom*; certa após o
momento, a ideia ou a peça de uma dica, ou após mais de 20 segundos, *difícil*; certa depois que o lance foi mostrado,
ou errada, *de novo*. Certo: a linha da revisão e a da sua partida, o que a
revisão disse do seu lance, e quando o exercício volta; *Abrir a partida neste lance* a abre na página Tabuleiro.
Errado: o seu lance em laranja, o lance da revisão como uma seta verde, e o que o engine encontrou depois do seu;
*Tentar de novo* (Enter) o joga de novo sem contar de novo; um exercício errado volta alguns exercícios depois, e no
dia seguinte.

Os exercícios pendentes contam na revisão do dia (veja [A revisão do dia](#a-revisão-do-dia)), e *Só os meus erros* os
revisa sozinhos; o Ctrl+K tem *Revisar meus erros* e *Exercícios dos meus erros*. Uma posição que o seu repertório
treina não entra aqui: ela é treinada na página Aberturas. Uma partida removida da base leva os exercícios dela junto.
Os exercícios e os cartões deles ficam guardados na pasta `mistakes` do perfil (`exercises.json`, e `answers.jsonl`,
uma linha por resposta); suas partidas não mudam, e nada sai da máquina. O que as suas partidas dizem também ordena os
temas dos problemas: os tipos dos seus erros do último mês vêm primeiro entre eles, informados sob os botões.

### Seus nomes
<!-- en: your-names 439f57d6 -->

*Preferências › Seus nomes* (ou a parte *Meus erros*, antes de qualquer nome) lista os nomes com que você joga, como as
suas bases os escrevem: uma partida em que um deles joga é sua. Um nome corresponde pelas palavras inteiras, sem contar
maiúsculas e acentos: *Tester* é *Tester, Sam* e *TESTER, S.*, *Sam Tester* é *Tester, Sam*, mas *Test* não é ninguém.
Clique num nome para retirá-lo: os exercícios das partidas dele somem, mas os cartões deles ficam guardados, e voltam
com eles se você adicionar o nome de novo.

Os nomes das suas contas também contam, inteiros: *erik* é o jogador *Erik*, não *Erikson, Erik*. O da sua conta do
Lichess vinculada conta sozinho. Seu nome no chess.com é digitado no segundo campo, ou dito por *Sou eu* na ficha de [um
jogador do chess.com](#um-jogador-do-chesscom); você pode ter vários. Ao lado, *Importar as partidas dela…* abre essa
ficha, e *As partidas dela ›* a base das partidas quando já estão lá. Digitar o nome não pede nada ao chess.com.

### Adivinhar os lances
<!-- en: guessing-the-moves 2f61c9e2 -->

**Adivinhar os lances** reproduz uma partida das suas bases por um lado: em cada lance dela, você adivinha o que foi
jogado. O engine pontua cada palpite contra o lance da partida: *igual à partida*, 3 pontos; *tão bom* para o engine
(no máximo 0,2 peão pior, ou melhor), 2; *jogável* (no máximo 0,5 peão pior), 1; senão, nenhum. É o engine de análise,
numa thread, um segundo por busca: a posição da pergunta (os dois melhores lances dela) e o lance da partida enquanto
você pensa, depois o seu palpite.

*Uma partida ao acaso* sorteia uma da base escolhida, por um filtro: o filtro rápido da lista de partidas (jogadores,
evento, um código ECO, um ano) e o Elo dos jogadores. Escolha o seu lado, depois *Começar · uma partida ao acaso*
(Enter). Os lances que muitas partidas das suas bases jogaram (a árvore de aberturas delas) são teoria: com *Os lances
de teoria passam sozinhos* (guardado para a próxima vez), a adivinhação começa onde a partida sai deles; desmarcado,
eles são perguntados do mesmo jeito, mas não contados (*teoria (nas suas bases): não contado*). *A partida da página
Tabuleiro* adivinha a partida mostrada a partir da posição dela, para o lado que tem a vez: o Ctrl+K *Adivinhar os
lances* na página Tabuleiro.

A partida ocupa a página Tabuleiro, cuja coluna passa a ser a da adivinhação; a partida não é alterada, e os lances
seguintes dela não são mostrados. Depois de cada palpite: o seu lance como uma seta azul, o da partida como uma verde,
os pontos e as duas avaliações; a partida continua sozinha depois de um momento (Enter, na hora), com a resposta do
adversário jogada, e o próximo lance é seu. Embaixo: cada palpite e os pontos dele; no alto, a pontuação até agora e a
porcentagem dela.

**Um palpite que vale 0 ou 1** que não é o lance da partida mostra por quê: o palpite jogado, as casas dele em
laranja, a resposta do engine em vermelho, e *Por quê:* essa resposta e a linha depois dela, quatro lances no máximo,
com a avaliação, e o que o palpite perde quando é um mate ou material (*Por quê: 20…Qxf6 21.Kh1 Kf8 22.Rxd7 (−5.99)*).
*Uma segunda tentativa* (Enter) joga outro lance no lugar dele, que vale os pontos dele menos um, 2 no máximo; o mesmo
lance de novo é recusado. *Mostrar o lance* (Espaço) mostra o lance da partida, com o primeiro palpite mantendo os
pontos dele. Um lance que no fim não vale nada, mostrado ou depois de uma segunda tentativa que falhou, volta na
revisão do dia como um lance errado na visita guiada (veja [A revisão do dia](#a-revisão-do-dia)): a posição antes do
lance da partida, com o lance da partida ou um tão bom a encontrar; uma posição que já tem o seu cartão o mantém.

**Uma dica** (Alt+H) sobe a escada (veja [Dicas, uma etapa de cada vez](#dicas-uma-etapa-de-cada-vez)), a partir da
busca da pergunta: um ponto a menos no lance para cada etapa mostrada. Quando o lance da partida não é o melhor do
engine, a escada leva ao lance da partida, sem o momento. **Uma pausa** (P, ou *Pausa · analisar · P*) abre a aba
Análise e o engine na posição da pergunta, com os próximos lances da partida ainda ocultos; os lances jogados nesse
meio-tempo são da análise, não da partida, e ← e → os percorrem. P de novo, ou Esc, volta à pergunta (*Voltar à
adivinhação · P*); o tempo da pausa não é contado, e uma partida sua ao vivo no Lichess a encerra.

No fim: a porcentagem dos pontos e a palavra dela, *Mestre* a partir de 90 %, *Especialista* a partir de 80, *Jogador
de clube forte* a partir de 70, *Jogador de clube* a partir de 55, senão *Iniciante* (nenhuma estimativa de Elo: os
pontos não são calibrados para isso); os seus pontos, quantos palpites foram o lance da partida, os peões perdidos por
lance em média, o tempo, sem as pausas; os lances táticos encontrados entre os que apareceram, os erros perdedores, as
segundas tentativas e quantas foram bem-sucedidas (um lance tão bom quanto o da partida, ou o da partida), as dicas, e
os lances de teoria não contados; depois os lances que mais lhe custaram, entre eles um primeiro palpite consertado por
um segundo (um clique mostra a posição deles). Um lance tático é um lance da partida que é o melhor do engine, com o
segundo melhor 1,5 peão pior ou mais, e que não é nem uma recaptura na casa que acabou de ser tomada nem uma fuga do
xeque com três lances ou menos: encontrado quando o seu palpite fez 2 ou 3. Um erro perdedor é um palpite que perde 2
peões ou mais em relação ao lance da partida, ou transforma uma vitória em empate ou um empate em derrota. A partida
inteira está no tabuleiro, ← e → a percorrem; Enter ou Esc volta à página Treino. Cada partida adivinhada fica
guardada na pasta `guess` do perfil com estas contagens; a página Treino mostra a porcentagem e a palavra da última.

### Adivinhar o próximo lance de uma partida ao vivo
<!-- en: guessing-a-live-games-next-move 484b6e8a -->

Enquanto a página Tabuleiro acompanha uma partida ao vivo (*Acompanhar no tabuleiro*, a partir do mosaico de uma
transmissão, da Lichess TV ou das partidas de um jogador acompanhado), *Adivinhar o próximo lance · Shift+Alt+G* na
coluna dela, Shift+Alt+G ou o Ctrl+K *Adivinhar o próximo lance* liga a adivinhação. Um lance jogado no tabuleiro na
última posição da partida passa então a ser o seu palpite do próximo: mostrado em azul, nunca entra na partida, e pode
ser mudado até o lance chegar; um lance em outra posição é recusado (*primeiro Voltar ao vivo*). Quando o lance chega,
o engine de análise pontua o palpite em segundo plano com a escala de Adivinhar os lances (igual ao jogado 3, tão bom
2, jogável 1), cerca de um segundo em cada posição, numa thread (*Jogado: 12.Ng3 · você: 12.Bc2 · tão bom para o
engine (12.Bc2 +0.11, 12.Ng3 +0.12) · 2 pontos*); um palpite que foi o lance jogado tem os seus 3 pontos sem o engine.
Os lances que chegam mais rápido do que o engine os pesa esperam, quatro no máximo, com os mais antigos deixados de
fora além disso, e a faixa o informa.

A faixa conta os palpites desta partida, os iguais ao jogado e os pontos deles, e os palpites da rodada, guardados com
a transmissão no `guess/live.json` do perfil. Um clique em *ligado*, Shift+Alt+G de novo ou o Ctrl+K *Parar de
adivinhar o próximo lance* a desliga; assim como o fim do acompanhamento, ou uma partida sua que começa ao vivo no
Lichess. Ela precisa de um engine de análise; nada mais é pedido ao Lichess. Shift+Alt+G é uma tecla de
*Preferências* > *Teclas*.

### Finais contra as tablebases
<!-- en: endgames-against-the-tables 0d0bad40 -->

A parte **Finais** é um catálogo de finais a ganhar ou a segurar, jogados contra as tablebases: dezoito deles em quatro
grupos. *Mates elementares*: a dama, a torre, os dois bispos, bispo e cavalo. *Peões*: a oposição, a regra do quadrado,
o peão passado afastado, a manobra de Réti. *Torres*: Lucena, Philidor, Vancura, torre contra peão, torre e dois peões
contra torre. *Peças e dama*: dama contra torre, dama contra peão, o bispo errado, torre contra bispo, bispo contra
cavalo. Cada um diz o que pede (*mate*, *vitória* ou *segurar o empate*) e em que ponto você está: *a fazer*, *feito*,
*feito em 9 (as tablebases: 7)* para um mate, *a refazer* após uma falha. Um que as tablebases disponíveis não conseguem
responder fica em cinza, com as peças dele informadas (veja [Tablebases para os finais](#tablebases-para-os-finais));
passe o mouse sobre um para ver a ideia que o ganha ou o segura. Um clique o joga; depois ↑ e ↓ escolhem outro e Enter
o joga. *lição ›*, no fim de cada linha, abre a lição dele na parte Cursos, com as posições dele explicadas uma a uma
(veja [Cursos](#cursos)); o cartão da parte em Hoje as conta (*18 lições em Cursos*). O Ctrl+K tem *Final: Lucena* e os
outros.

**Um final** ocupa a página Tabuleiro, cuja coluna passa a ser a do final, como fazem os problemas; a partida do
tabuleiro espera entre as partidas recentes. Você joga do seu lado; as tablebases respondem a cada lance com o que
resiste por mais tempo (com as tablebases Syzygy, o mais longo até a próxima captura ou lance de peão, e entre lances
igualmente longos, o que lhe deixa menos boas respostas). Acima da pergunta: o veredicto das tablebases agora (*As
tablebases: as brancas ganham*), e a que distância, os lances até o mate quando o Lichess os conhece, senão os lances no
máximo antes de uma captura ou de um lance de peão.

A coluna também oferece o adversário, guardado para os próximos finais. Defendendo um final que você ganha, *O
defensor*: *as tablebases, a resistência mais longa*; *como um humano, Maia-3 no nível 1500*, os lances dos jogadores do
rating da página Jogar, sorteados com a frequência com que eles os jogam, erros incluídos, para que a vitória seja
jogada até o fim como contra uma pessoa (o Maia-3 no seu perfil, veja [Um adversário de estilo
humano](#um-adversário-de-estilo-humano); senão as tablebases defendem, e o cartão o informa); ou *chances práticas*,
entre os lances que mantêm o resultado das tablebases, aquele que lhe deixa mais respostas que jogam a vitória fora.
Atacando um final que você segura, *O atacante*: *as tablebases, menos maneiras de segurar*, ou *chances práticas*, o
lance que lhe deixa mais respostas que perdem (veja [Chances práticas](#chances-práticas)). As chances práticas pesam
cada resposta nas tablebases do seu disco; com as tablebases online do Lichess, as tablebases jogam.

- **Ctrl+Z**: desfazer o seu último lance e a resposta das tablebases.
- **Alt+H**: a próxima dica (veja [Dicas, uma etapa de cada vez](#dicas-uma-etapa-de-cada-vez)): o momento (o
  veredicto das tablebases e quantos lances o mantêm: *Uma vitória: 3 lances a mantêm.*), a ideia do final, depois o
  lance certo como uma seta verde. O momento e a ideia são grátis; depois do lance, o final conta como feito com ajuda.
- **Recomeçar**: de volta ao início. **Esc**: parar.

Cada lance é julgado na hora. Um que transforma uma vitória em empate, ou um empate em derrota, é uma falha: as
tablebases respondem, e então a coluna o informa (*1.Kd5? Ke7: agora é empate*) com os lances que mantinham o resultado
(*Teria mantido a vitória: 1.Kd6!, 1.Kf6!*, as casas deles em verde, o seu lance em laranja) e a ideia do final.
*Desfazer* (Enter, ou Ctrl+Z) o joga de novo; *Ver a vitória* o desfaz e escreve a linha das tablebases a partir dali;
*Continuar mesmo assim* segue jogando no novo veredicto. Embaixo, o veredicto no início e cada lance que o mudou.

Uma vitória conta com o mate, ou quando um peão seu vira dama ou o outro rei fica sozinho, com a vitória mantida; nos
mates elementares, o próprio mate é o objetivo, os seus lances comparados com o mate das próprias tablebases desde o
início. Um empate conta quando uma regra empata a partida (afogamento, material insuficiente, a tripla repetição, os
cinquenta lances), ou após 15 lances defendidos. No fim: *De novo* (Enter), *A seguir:* o próximo final ainda não
feito, *Voltar à página Treino*.

A posição antes de uma falha vira um cartão da revisão do dia (veja [A revisão do dia](#a-revisão-do-dia)): ela volta
amanhã, com o final jogado de novo a partir dela, depois com intervalos maiores a cada vez que você o ganha ou o
segura sem falha (com ajuda, conta como difícil; com uma falha, como errado). Ctrl+K *Revisar os finais errados*.

**Das suas partidas** pega as posições de 7 peças ou menos entre os seus erros (veja [Seus erros como
exercícios](#seus-erros-como-exercícios)), em que a revisão da sua partida viu a vitória, ou o empate, escapar.
*Começar* as joga uma após a outra contra as tablebases, cada uma a partir da posição antes do seu lance; uma que as
tablebases dizem que já estava perdida fica de fora. Os resultados e os cartões ficam guardados na pasta `endgames` do
perfil (`record.json`).

### Tablebases para os finais
<!-- en: tables-for-the-endgames 0e49bbca -->

As tablebases são as do seu disco, as pastas Syzygy dos torneios (*Adjudicação* > tablebases, veja [Tablebases na
página Tabuleiro](#tablebases-na-página-tabuleiro)), com as do próprio perfil depois de baixadas; para mais peças do
que elas contêm, as do Lichess online, até 7 peças, com o seu consentimento às tablebases online (o da página
Tabuleiro, veja [Online para a análise](#online-para-a-análise)). Enquanto um torneio joga no processo do programa, as
tablebases do disco são dele: as do Lichess respondem nesse meio-tempo, ou o final espera.

Quando um final precisa de tablebases que você não tem, a parte o informa (*Nenhuma tablebase para "Lucena"*) e
oferece três caminhos:

- **Baixar as tablebases de 3 a 5 peças** (290 arquivos, 938 MB) do espelho do Lichess, um arquivo de cada vez, os
  menores primeiro: os finais de 3 e 4 peças ficam prontos em segundos, os outros à medida que os arquivos chegam. Um
  download interrompido continua de onde parou (*Continuar*); cada arquivo é verificado (o tamanho e a marca Syzygy).
  As tablebases vão para a pasta `syzygy` do perfil e, quando estiverem todas lá, para as pastas dos torneios.
- **Uma pasta de tablebases já no disco…**: escolhida também para os torneios.
- **As do Lichess, online**: até 7 peças, um pedido por posição jogada; escolhê-las dá o consentimento.

Sem tablebases, os finais que precisam delas ficam em cinza, cada um com o que precisa; os outros exercícios funcionam.
Online, uma queda deixa o final em espera: o seu lance é mantido, e julgado quando a rede volta (*Tentar de novo agora*
não espera); um 429 espera o minuto que o Lichess pede. O que sai da máquina: com as tablebases do disco, nada; com as
do Lichess, cada posição jogada, como FEN; para o download, o pedido de cada arquivo.

### Mates
<!-- en: mates 803d99bd -->

O cartão **Mates** (na parte Finais, à qual leva o cartão da parte Hoje) inicia 20 problemas de mate do Lichess (veja
[Problemas](#problemas)): em 1 a 5 lances, ou por padrão (do corredor, sufocado, de Anastácia, árabe, de Boden, dos dois
bispos, do gancho), cada botão com a frequência com que você o resolve na primeira tentativa. Eles vêm da base no seu
disco, senão de um lote da sua conta do Lichess; sem nenhum dos dois, o clique leva à parte Problemas. Os mates
elementares contra as tablebases estão no catálogo acima, com os seus lances contados contra o mate das tablebases.

### Visão do tabuleiro
<!-- en: board-vision dd34b350 -->

A parte **Visão** treina ver o tabuleiro de cabeça. Nada sai da máquina; os recordes ficam guardados no `vision.json`
do perfil.

**Coordenadas**: trinta segundos de casas. *Encontrar a casa*: uma casa é nomeada, clique nela num tabuleiro sem letras
e números; *Nomear a casa*: uma casa é marcada em azul, digite o nome dela (uma letra, depois um número). Visto pelas
brancas, pelas pretas, ou *Ao acaso*, com o tabuleiro girando casa a casa. Um erro mostra a casa pedida em verde e a sua
em laranja. No fim, a sua contagem e o seu recorde para esse modo e esse lado. Enter começa, Esc para.

**Às cegas**: uma partida contra o engine da página Jogar, na força e com as aberturas escolhidas lá (*Alterar na
página Jogar*, veja [Contra um engine](#contra-um-engine)). Você joga de brancas, de pretas ou de qualquer uma ao acaso;
o tabuleiro oculta todas as peças, todas as peças após o 10º lance, ou todas menos os peões, com o último lance
marcado. Digite os seus lances, ou jogue-os no tabuleiro; os lances até agora ficam escritos na coluna. Mantenha Shift
pressionado um momento para ver as peças por 2 segundos, três vezes por partida; F2 pergunta *Onde está…?* sobre uma
peça que só as palavras dela nomeiam (*o bispo preto das casas escuras*): clique na casa dela, ou digite-a. O seu
relógio é longo, o do engine curto; cada partida é adicionada ao `games/blindfold.pgn` do perfil.

**Uma linha lida de cabeça**: uma posição de uma abertura conhecida, os seis lances seguintes escritos ao lado sem as
peças se moverem, depois uma pergunta: que peça está numa casa que eles mudaram? Clique na resposta, ou digite a peça
como o FEN a escreve (*N* um cavalo branco, *n* um preto, *-* uma casa vazia); o tabuleiro então mostra a posição depois
dos lances. Dez linhas por série.

### Conquistas
<!-- en: achievements ddf969e5 -->

A parte **Conquistas**, a última da página Treino, faz marcos do seu treino através dos tipos dele: onze conquistas de
três níveis cada, *bronze*, *prata* e *ouro*, cada um com um número a atingir (outros programas as chamam de medalhas
ou emblemas). O título dela conta os níveis obtidos (*12 conquistas de 33*, depois os de cada medalha). Uma linha para
cada uma dá o que ela conta, os três limiares dela como medalhas, preenchidas depois de obtidas (sob o mouse, quando
foi obtida, ou o que ainda falta), e em que ponto você está: uma barra até o próximo nível e algumas palavras (*melhor
série 19 · 6 a mais para prata*, *12 de 18*, *ainda não*), com o que falta informado quando você está a três quartos
do caminho.

- **Séries de problemas na primeira tentativa** (10, 25, 50): a sua mais longa sequência de problemas de uma série,
  offline, cada um certo na primeira tentativa sem dica. Os problemas do Lichess online e a revisão do dia são
  ignorados, e qualquer outra resposta encerra a sequência; as corridas, as coleções e o Woodpecker têm números
  próprios.
- **Rating de problemas** (1600, 1900, 2200): o rating do RookStudio dos seus problemas offline como está agora (veja
  [Problemas](#problemas)), não o seu rating do Lichess.
- **Woodpecker** (1, 3, 7): os ciclos terminados, todos os conjuntos contados (veja [Woodpecker](#woodpecker)).
- **Finais dominados** (6, 12, 18): os finais da parte Finais ganhos ou segurados uma vez contra as tablebases sem
  falha e sem ajuda (um lance voltado, o lance de uma dica, *Ver a vitória*), dos dezoito.
- **Meus erros compreendidos** (25, 100, 250): os exercícios dos seus erros que você sabe.
- **Repertório aprendido** (50, 200, 500): as posições dos seus repertórios que você sabe, todos os repertórios
  contados.
- **Partidas revisadas** (10, 50, 200): as suas próprias partidas, com os seus nomes (veja [Seus nomes](#seus-nomes)),
  que têm uma revisão, feita na página Tabuleiro ou em segundo plano, como *Meus erros* as encontra.
- **Bom adivinho** (1, 5, 20): partidas de *Adivinhar os lances* com 70 % dos pontos ou mais: *Jogador de clube
  forte*, *Especialista* ou *Mestre*.
- **Cursos terminados** (1, 5, 20): partidas de um curso com todas as perguntas respondidas, também as das lições de
  finais.
- **Cálculo** (10, 50, 200): exercícios de cálculo resolvidos, com metade dos pontos ou mais; um exercício resolvido
  de novo conta uma vez.
- **Regularidade** (7, 30, 100): a sua mais longa sequência de dias de treino seguidos. Um dia de treino é o da revisão
  do dia, das 4 da manhã às 4 da manhã, com pelo menos uma resposta de qualquer tipo: problemas e corridas, coleções,
  Woodpecker, finais, os seus erros, os seus repertórios, partidas adivinhadas, cursos, cálculo, posições jogadas com
  objetivo, visão do tabuleiro. A sua sequência atual, informada ao lado, continua enquanto hoje ainda não tem treino.

Um exercício ou uma posição que você sabe é um que você respondeu certo desde que era novo, ou desde a última vez que o
errou: além das primeiras etapas de aprendizado da repetição espaçada. Errado de novo, ele deixa de ser sabido até
você respondê-lo certo. Um nível alcançado é obtido para sempre: ele nunca é retirado, mesmo quando o número dele volta
a cair (um rating que cai). Na primeira contagem, os níveis já alcançados são dados de uma vez, sem nenhuma palavra.

**Na parte Hoje**, uma faixa sob os cartões dá o último nível obtido e quando (*Finais dominados · prata (12 sem
falha) · ontem*), *a mais próxima*, o nível de que você está mais perto, pela parte do caminho já feita do seu nível
até o seguinte (*a mais próxima: Partidas revisadas, prata · 48/50*), e *12 de 33 · todas as conquistas*; um clique
leva à parte. **Na página Início**, um nível obtido hoje se anuncia uma vez em *Em andamento* (*Nova conquista: Finais
dominados, prata (12 sem falha)*, com *· e mais 2* quando vários vieram no mesmo dia): um clique abre a parte e a
linha some, senão ela some no próximo dia de treino. Nenhum som, nenhuma janela; ela espera enquanto uma das suas
partidas é jogada ao vivo no Lichess.

*Ocultar as conquistas* as retira da página Início e da parte Hoje: elas continuam sendo contadas, e a parte fica, com
*Mostrar as conquistas* para trazê-las de volta. O Ctrl+K tem *Conquistas* e *Ocultar as conquistas*, ou *Mostrar as
conquistas*.

Tudo é contado no seu computador, em segundo plano, a partir dos registros que o seu treino já guarda, cada vez que a
página Treino ou a página Início aparece; nada sai da máquina, e nenhuma conta é necessária. O `achievements.json` do
perfil guarda os níveis obtidos e quando, se eles estão ocultos, o que a página Início já disse, e os dias de treino
vistos: um dia contado uma vez fica, já que alguns registros só guardam o último dia.

## A página Jogar
<!-- en: the-play-page 2d5c7900 -->

A página **Jogar** tem três partes: *Contra um engine*, uma partida contra um engine da sua biblioteca ou um adversário
de estilo humano, jogada na página Tabuleiro; *Um torneio*, um torneio seu entre engines (veja [Um torneio
seu](#um-torneio-seu)); e *No Lichess*, as suas partidas do Lichess jogadas a partir do RookStudio (veja [No
Lichess](#no-lichess)) e as arenas e os torneios suíços do Lichess (veja [Arenas e torneios
suíços](#arenas-e-torneios-suíços)); a parte mostrada por último volta. Ela fica na barra lateral depois da página
Treino, nas visões *Estudo* e *Tudo*. Uma visão que você criou antes dela não muda sozinha: a página Início oferece uma
vez adicioná-la à visão mostrada (*Adicioná-la a …*, ou *Agora não*), e enquanto isso o Ctrl+K *Jogar contra um engine*
(ou *Jogar no Lichess*) leva até lá, assim como *Jogar contra um engine* na página Início e *A página Jogar* no cartão
*Jogar uma partida…* da página Tabuleiro. Contra um engine, nada sai da máquina: o engine roda nela. Enquanto uma das
suas partidas é jogada ao vivo no Lichess, a página o informa e não inicia nenhuma partida contra um engine (veja [Jogo
limpo](#jogo-limpo)).

### Contra um engine
<!-- en: against-an-engine 540fdca6 -->

A escolha fica guardada para a próxima partida: depois de feita, basta *Jogar* (Enter). O adversário, a força e as
aberturas dele ficam à esquerda; você, o objetivo, o handicap, as ajudas e o seu rating à direita, com *Jogar* embaixo.

- **O adversário**: um engine da sua biblioteca, com as forças que ele aceita; um que não joga as regras escolhidas fica
  em cinza, com o motivo (*Gaia 4.5.1 joga só xadrez e Chess960*).
- **O modo de jogar dele**, chips abaixo dele: *Um engine*, o melhor lance na força dele; *Como um humano*, o Maia-3 no
  lugar do engine (veja [Um adversário de estilo humano](#um-adversário-de-estilo-humano)); *Por chances
  práticas*, com força total, o mais difícil dos bons lances dele (veja [Chances práticas](#chances-práticas));
  *Deixando táticas para você*, na força dele, de vez em quando um lance que lhe deixa uma tática (veja [Táticas a
  encontrar](#táticas-a-encontrar)). Um modo que as regras desligam fica em cinza, com o motivo. Sem nenhum engine na
  biblioteca, os chips continuam aparecendo: *Como um humano* não precisa de nenhum.
- **A força dele**. Escolha como ajustar a força do engine. Com `UCI_Elo`, ele pode acompanhar seu rating (veja [Seu
  rating contra engines](#seu-rating-contra-engines)). *Nível* usa a escala do engine. Por exemplo, não se conhece o
  Elo equivalente a 60% de `Strength (sop)`. Abra *Opção de força…* e escolha outra opção numérica em *Força* na
  ficha do engine. O valor escolhido em Jogar vale só para a partida.
  A profundidade limita a busca em meios-lances e os nós limitam o trabalho por lance. O relógio continua valendo
  nos dois casos. Leia novamente o engine WinBoard para detectar `nps`. Com um adaptador WB2UCI externo, os dois
  limites ficam ocultos. *Tempo por lance* substitui apenas o relógio do engine. *Configurações dos engines* mantém
  os valores da ficha. *Força total* remove os limites escolhidos aqui e desativa `UCI_LimitStrength`. Maia-3 usa
  seu próprio rating e tempo de reflexão. Para chances práticas, o engine joga com força total.
- **O estilo dele: as aberturas**, o que ele joga antes dos próprios lances: *As dele* (sem livro); *As suas bases* (os
  lances mais jogados ali, em todas as suas bases com árvore de aberturas ou numa delas); *Seu repertório* (os lances
  contra os quais você se preparou, depois o engine; você joga com a cor do repertório, que escolhê-lo define); *As
  partidas de um jogador* (os lances que um jogador jogou com a cor do engine, de uma base chamada *Lichess · nome*,
  como a que preparar uma partida contra ele cria, veja [Preparar uma partida](#preparar-uma-partida)); *Um livro da
  biblioteca* (um livro Polyglot ou CTG da página Livros, sem os lances a evitar). *Variar* escolhe ao acaso entre os
  lances jogados pelo menos 5 vezes, tão frequentemente quanto foram jogados (os lances de um livro tão frequentemente
  quanto os pesos dele dizem, os de um repertório com a mesma frequência); desmarcado, o lance mais jogado, primeiro o
  lance principal de um livro. Quando as aberturas dele não têm mais lance para a posição, o engine joga até o fim. O
  estilo dele são as aberturas: as configurações próprias do engine ficam na ficha dele. Com um handicap, as aberturas
  encontram posições que não têm, e o engine joga desde o primeiro lance. No Chess960 e nas variantes, só as dele:
  nenhuma base ou livro tem as posições iniciais deles.
- **Você**: brancas, pretas ou ao acaso; o controle de tempo, um chip (*15 + 10*, *40 lances em 90 min, depois 30 min +
  30 s*, *10 s por lance*…) ou *Outro…*, *O mesmo para os dois* ou, desmarcado, o do próprio engine (tempo desigual),
  veja [Controles de tempo](#controles-de-tempo); *Ele pensa no seu tempo (ponder)*, para *Um engine*, desligado de
  início. **A partir de**: *a posição inicial*, *a posição do Tabuleiro*, ou *uma partida de peões*, reis e peões nas
  casas habituais para a técnica dos finais de peões: *Oito peões contra oito*, *Seis contra seis, o centro aberto*,
  *Três contra três numa ala*, *Quatro contra três numa ala*, *Quatro contra três, um peão na outra ala*. **As regras**:
  *Xadrez*, *Chess960* (ao acaso a cada partida, ou pelo número), ou uma das sete variantes do Lichess (veja [Variantes
  de xadrez](#variantes-de-xadrez)).
- **O handicap**: o que o engine dá no início: nada, o peão f, o cavalo b, a torre a (com o roque desse lado) ou a dama;
  uma peça que ele não tem onde ela começa fica em cinza, e o Chess960 e as variantes não têm nenhum. *Voltar um lance*
  (permitido, a menos que desmarcado) e *Dicas* (3 por partida) também são handicaps, contados.
- **O aviso**: *Avisar-me antes de um lance perdedor*, desligado de início, retém um lance que perde 2 peões ou mais em
  relação ao melhor, ou muda o resultado a esperar, antes que o engine o veja (veja [A partida contra o
  engine](#a-partida-contra-o-engine)). Ele fica em cinza enquanto uma das suas partidas é jogada no Lichess, e uma
  partida no Lichess, ranqueada ou não, nunca o tem (jogo limpo). Ctrl+K *Avisar-me antes de um lance perdedor*, ou
  *Parar de me avisar antes de um lance perdedor*.
- **As observações dele**: *As observações dele durante a partida*, desligado de início, deixa o engine falar durante a
  partida (veja [As observações do adversário](#as-observações-do-adversário)).
- **O objetivo**: *Nenhum: uma partida*, ou uma posição a jogar até o fim com um objetivo, com cada um dos seus lances
  avaliado (veja [Jogar uma posição](#jogar-uma-posição)).
- **Seu rating contra engines**, acima de *Jogar*, e *Contar esta partida*: uma partida que pode contar fica marcada de
  início, com voltar lances, dicas, aviso e observações então bloqueados, em cinza no cartão do handicap (veja [Seu
  rating contra engines](#seu-rating-contra-engines)).

A partida conta no orçamento de núcleos (as threads do engine, como numa partida jogada a partir do tabuleiro; a única
thread do Maia-3); a linha ao lado de *Jogar* o informa (*ocupadas também no seu tempo (ponder)* quando ele faz ponder),
e a página informa quando a máquina está cheia.

### Controles de tempo
<!-- en: time-controls 017daaaa -->

A linha *Controle de tempo* do cartão **Você** da página Jogar tem os seus chips: *3 + 2*, *5 + 3*, *15 + 10*, *90 + 30*
(minutos, depois segundos acrescentados por lance), o clássico *40 lances em 90 min, depois 30 min + 30 s*, e *10 s por
lance*. **Outro…** abre um editor abaixo deles:

- **Períodos**, três no máximo: *Período 1*, tantos *lances em* tantos minutos, mais segundos por lance; 0 lances, *(o
  resto) em*: o resto da partida. *+ Um período* acrescenta um (o anterior passa então a contar 40 lances, se durava até
  o fim), *Remover* tira um. O que sobra de um período passa para o seguinte; um último período que conta lances se
  repete.
- **Depois de cada lance**: *um incremento*, os segundos acrescentados depois do lance, ou *um atraso*: o relógio espera
  esse número de segundos a cada lance antes de descontar, e o tempo não usado não é ganho.
- **Ou** *um tempo fixo por lance · 10 s*, os segundos no campo ao lado: o engine usa esse tempo a cada lance, nem mais,
  nem menos.

O que é definido ali vira o primeiro chip, guardado para a próxima vez. *O mesmo para os dois*, desmarcado, dá ao engine
um controle de tempo próprio: duas linhas, *O seu controle de tempo* e *O do engine*, cada uma com os seus chips; o
tempo desigual também é um handicap. Com um tempo fixo por lance para os dois, *Você também: 10 s por lance (senão sem
relógio)*: marcado, cada um dos seus lances tem esse tempo, e um lance que passa dele perde por tempo; desmarcado, você
joga sem relógio.

Durante a partida, o relógio de cada lado fica na faixa dele; um lado sem relógio não tem nenhum, e um relógio parado
fica cinza. Com períodos ou um atraso, uma linha sob o tabuleiro diz onde você está: *Período 1: 40 lances em 1 h 30 ·
lance 12, faltam 29 lances · depois 30 min + 30 s por lance*, e o atraso quando há um. Um relógio DGT acompanha a
partida, parado durante um atraso e durante a pausa (veja [Tabuleiros eletrônicos](#tabuleiros-eletrônicos)).

O engine é informado do que o UCI prevê: os lances que faltam até o próximo controle (`movestogo`); com um atraso, o
tempo restante dele mais o atraso deste lance e nenhum incremento, que é o que ele pode gastar antes que a bandeira dele
caia; com um tempo fixo, `movetime`. Um engine com um tempo fixo por lance nunca perde por tempo: atrasado, ele é
mandado parar, e o lance dele é aceito.

*Ele pensa no seu tempo (ponder)*, no cartão **Você** para *Um engine*, o faz buscar na resposta que ele espera enquanto
você pensa: mais forte com o mesmo controle de tempo, com as threads dele ocupadas nesse meio-tempo. A faixa dele diz
*pensa no seu tempo*, o cartão da partida *Sua vez · Gaia 4.5.1 pensa no seu tempo*; o que ele espera e o que encontra
nunca são mostrados. Um engine sem a configuração `Ponder` não faz ponder, nem um que não diz qual resposta espera
(alguns não dizem com força limitada). O Maia-3 não busca: o controle de tempo não o torna nem mais forte nem mais
fraco. As chances práticas e as táticas deixadas tiram o tempo delas do tempo do engine, e nenhuma das duas faz ponder.

A partida escreve o controle de tempo dela como o padrão PGN faz: `TimeControl` `180+2`, `40/5400:1800+30` (períodos, em
segundos), `1/10` (um tempo fixo por lance), `-` para um lado sem relógio, `WhiteTimeControl` e `BlackTimeControl`
quando os lados diferem; `TimeDelay` `5` para um atraso (`0:30` quando os atrasos dos períodos diferem). Com períodos ou
um atraso, cada lance leva o relógio dele (`[%clk]`), para que a partida terminada ainda mostre os relógios. Um torneio
seu usa os mesmos chips para as suas partidas (veja [Um torneio seu](#um-torneio-seu)).

### Um adversário de estilo humano
<!-- en: a-human-like-opponent 4a00eaba -->

*Como um humano*, entre os modos de jogar do cartão do adversário da página Jogar, coloca o Maia-3 no lugar do engine:
uma rede à qual os autores dela (CSSLab, Universidade de Toronto) ensinaram os lances dos jogadores do Lichess, em todos
os ratings de 600 a 2600. Ele joga como os jogadores do rating escolhido jogam, erros incluídos: ele sorteia o lance
dele com as frequências dos lances deles, nem sempre o mais frequente, para que a mesma posição nem sempre traga o mesmo
lance. Ele não busca: nenhum engine e nenhuma placa de vídeo necessários, um lance em cerca de 13 ms numa thread com o
modelo 5M, lido e calculado pelo próprio RookStudio. Ele lê as oito últimas posições da partida, não só a atual, como
fazem os jogadores. Medido em partidas do Lichess, ele prevê o lance escolhido pelo jogador de 2 a 4,5 pontos
percentuais mais vezes que o Maia 1, que o RookStudio usava antes.

- **O rating dele**: um controle deslizante de *600* a *2600*, em passos de 50, no lugar da força do engine; ← e →
  também o movem em passos de 50, com o número mostrado em tamanho grande ao lado de *O rating dele*. São ratings de
  blitz do Lichess: os dos jogadores com cujas partidas ele aprendeu. *No seu nível*, sob o controle deslizante, o
  ajusta ao seu rating contra engines arredondado ao múltiplo de 50 mais próximo (senão ao seu rating de rápidas do
  Lichess, senão a 1500) e o acompanha depois de cada partida contada; mover o controle deslizante o desativa (veja [Seu
  rating contra engines](#seu-rating-contra-engines)). Como ele não busca, o controle de tempo não o torna nem mais
  forte nem mais fraco. Uma partida contra o Maia-3 conta para o seu rating contra engines pela força dele medida contra
  engines, não pelo rating que lhe é dado: ajustado em 1900, o 5M conta como 1440 (veja [Seu rating contra
  engines](#seu-rating-contra-engines)).
- **O rating do adversário dele**: o Maia-3 também leva em conta o rating do jogador que enfrenta, e joga de outro jeito
  contra um mais forte. Ele recebe o seu: o seu rating contra engines, senão o seu rating de rápidas do Lichess, senão o
  mesmo que o dele; o cartão diz qual.
- **O tempo de reflexão dele**: um jogador demora quando o lance é difícil de encontrar e joga na hora um lance óbvio. O
  Maia-3 também: a parte do relógio que lhe cabe (o tempo restante dividido pelos lances que faltam no período dele, 30
  quando eles não são contados, mais 0,8 vez o incremento), multiplicada pela dificuldade do lance (de 0,1 quando ele
  tem certeza do lance, uma recaptura, a 1,7 quando vários lances são igualmente prováveis), por 0,4 durante os seis
  primeiros lances e por um fator de 0,5 a 1,5 que varia de um lance para o outro; nunca mais de um quarto do relógio
  dele, para que ele nunca perca por tempo. Com um tempo fixo por lance, 0,6 desse tempo; sem relógio, cerca de 3 s. O
  cartão mostra quanto isso dá no controle de tempo escolhido (*Em 15 + 10: cerca de 3,8 s para um lance de que ele tem
  certeza, até 1 min 04 s quando ele hesita*). O relógio dele corre nesse meio-tempo, e *Jogar agora* (Alt+M) o faz
  jogar na hora. Num torneio seu, as partidas dele que você não joga são jogadas na hora, sem tempo de reflexão.
- **Os modelos dele**: nenhum vem com o programa. Enquanto não há nenhum no seu perfil, a página Jogar oferece o 5M no
  lugar, *O Maia-3 precisa de um único download*: 21 MB, *Baixar · Enter*, e depois Enter de novo joga; *Jogar* espera
  por ele e diz por quê. Ele vem da página dos autores no Hugging Face (huggingface.co/UofTCSSLab), na revisão que o
  RookStudio indica, verificado pelo SHA-256 dele e guardado na pasta `networks/maia3` do perfil; nada mais é enviado. A
  licença dele é a AGPL-3.0, e é por isso que ele é baixado em vez de distribuído: o RookStudio faz os cálculos dele com
  o próprio código. O 23M (92 MB, que prevê o lance dos jogadores de 0,5 a 2 pontos percentuais mais vezes que o 5M,
  cerca de 50 ms por lance) é oferecido no cartão dele no seletor de engines (veja [Engines
  populares](#engines-populares)); o maior modelo no seu perfil é o que joga.
- **As redes do Maia 1**: as nove redes de 1100 a 1900 que uma versão anterior baixou não são mais usadas. O cartão do
  seletor de engines o informa; *Removê-las…* mostra os arquivos e o tamanho delas, e *Movê-las para a lixeira* as leva
  para lá, de onde podem ser restauradas. As suas partidas contra *Maia 1500* ficam como estão, inclusive as contadas no
  seu rating, no ajuste delas. Uma partida guardada contra o Maia 1 continua com o Maia-3 no mesmo rating, e o mesmo
  vale para um torneio começado com o Maia 1, cujo cartão o diz uma vez; uma partida que contava quando começou continua
  contando, pela força medida do Maia-3.
- **Na partida**: as aberturas dele como escolhidas (*As dele*: os lances dos jogadores do rating dele desde o primeiro
  lance). Quando lhe oferecem empate, ele aceita quando espera menos de cerca de um terço do ponto, ou nada melhor que a
  igualdade depois de 20 lances jogados. Ele nunca faz ponder. O cartão da partida diz *Contra Maia-3 1500 · como um
  jogador de 1500*; a tag `Strength` da partida também diz o modelo, `Maia-3 5M 1500`; as partidas do Maia 1 diziam
  `Maia 1500`.
- **Em outros lugares**: nos finais do treino, o defensor de um final ganho pode ser *como um humano, Maia-3 no nível
  1500* (veja [Finais contra as tablebases](#finais-contra-as-tablebases)); os lances práticos do Tabuleiro ganham uma
  coluna *Jogado no nível 1500*, a parcela dos jogadores do rating da página Jogar que jogariam cada candidato (*46 %*:
  46 % dos jogadores de 1500 o jogariam), quando o Maia-3 está no seu perfil (veja [Lances práticos](#lances-práticos)).
  As chances práticas pesam as suas respostas com ele (veja [Chances práticas](#chances-práticas)), e um torneio seu
  aceita o Maia-3 em qualquer rating entre os jogadores dele (veja [Um torneio seu](#um-torneio-seu)). O *Joga como* de
  um jogador lê os lances dele com o 5M (veja [Joga como](#joga-como)). O Chess960 e as variantes o desligam: ele
  aprendeu com partidas padrão.

O Ctrl+K *Jogar contra um adversário de estilo humano* abre a página Jogar com ele. O que sai da máquina: o arquivo
baixado, com o seu clique; nada durante uma partida.

### Chances práticas
<!-- en: practical-chances eb04c9e6 -->

*Por chances práticas*, entre os modos de jogar do cartão do adversário, faz o engine jogar com força total, mas
escolher, entre os lances dele igualmente bons, o mais difícil para você enfrentar: num final igualado, dezenas de
lances mantêm 0,00, e ele joga aquele que lhe deixa mais respostas que perdem.

- **Os lances dele**: os que ficam a até 0,10 peão do melhor dele, ou, com 5 peças ou menos e tablebases no seu disco,
  os que mantêm o resultado das tablebases. Para cada um, as suas respostas são buscadas: uma que fica um peão ou mais
  atrás da sua melhor resposta, ou que muda o resultado das tablebases, perde.
- **As suas respostas pesadas**: com o Maia-3 no seu perfil (veja [Um adversário de estilo
  humano](#um-adversário-de-estilo-humano)), cada resposta conta pela parcela dos jogadores do seu rating (o da página
  Jogar, *No seu nível* ou escolhido) que a jogariam; sem ele, cada uma conta um, e uma ameaça direta pesa demais (um
  peão atacando um cavalo: toda resposta, exceto o lance do cavalo, perde). O cartão da força então oferece o Maia-3 no
  lugar, *Baixar · Enter*; fora isso, nada é baixado para ele.
- **Enquanto não está pior** (−0,30 ou melhor): nada de repetir uma posição da partida, de empate morto (pelas regras,
  ou pelas tablebases depois de uma captura) ou de material devolvido, desde que outro lance dele o evite. Pior, ele
  joga o melhor lance dele; ganhando (um mate, ou uma vitória pelas tablebases), ele também joga o melhor lance, para
  que uma vitória seja convertida, e não arrastada.
- **O tempo dele**: o que ele usaria para o lance de qualquer jeito, um terço para encontrar os lances tão bons quanto o
  melhor (10 linhas no máximo), o resto para pesar as suas respostas a 8 deles no máximo; com as tablebases, um
  instante. Ele não pensa no seu tempo; *Jogar agora* joga a melhor escolha pesada até ali.

Ele precisa de um engine com a configuração `MultiPV`: sem ela, o cartão o informa, e o engine joga o melhor lance dele.
A força dele é a força total: nenhum controle deslizante, nenhum nível a escolher no fim, e a partida não conta para o
seu rating; a tag `Strength` dela é `full, practical chances`. *Jogar esta posição contra o engine* mantém esse modo de
jogar. Nos finais do treino, as chances práticas podem ser o adversário, com tablebases no seu disco: o defensor de um
final ganho (entre os lances que mantêm o resultado das tablebases, aquele que lhe deixa mais maneiras de jogar a
vitória fora) ou o atacante de um final empatado (o lance que lhe deixa mais respostas que perdem), veja [Finais contra
as tablebases](#finais-contra-as-tablebases). Ctrl+K *Jogar contra um engine que joga por chances práticas*.

### Táticas a encontrar
<!-- en: tactics-left-to-find 207aed52 -->

*Deixando táticas para você*, entre os modos de jogar do cartão do adversário, faz o engine jogar na força dele (o
controle deslizante vale) e, de vez em quando, um lance que parece sólido mas lhe deixa uma tática: um único lance seu
ganha. Nada diz quando, durante a partida; o cartão da partida diz só que ele o faz (*deixando táticas para você: média,
no máximo uma por partida*).

- **A tática**: *fácil*, o lance vencedor captura uma peça deixada sem defesa, ou dá mate; *média*, um xeque ou uma
  captura que inicia uma combinação; *difícil*, um lance tranquilo. Só o tipo escolhido é deixado.
- **Quantas**: *no máximo uma por partida*, ou *sempre que puder (no máximo uma a cada 8 lances)*.
- **Quando**: só numa partida disputada (a avaliação dele dentro de 2 peões), do lance 10 ao lance 40. Um dos lances
  dele se qualifica quando parece sólido à primeira vista (a até um peão do melhor, a um lance de profundidade) e depois
  dele o seu melhor lance ganha 2 peões ou mais enquanto o seguinte ganha 0,5 no máximo. Nem uma recaptura na casa que
  acabou de ser tomada, nem a fuga de um xeque com três lances ou menos: qualquer um encontra essas.
- **O tempo dele**: o engine de análise verifica os lances dele, numa thread (sem ele, o próprio programa do adversário
  com força total), no tempo do próprio engine: no máximo metade do tempo que o lance levaria, descontado do relógio
  dele. Ele não pensa no seu tempo. Um engine para as verificações sem a configuração `MultiPV` não consegue pesá-los: a
  partida continua sem táticas, e o cartão diz por quê.

Medido em 30 partidas do Lichess: 0,7 ocasião por lado e por partida, na maioria difíceis ou médias; uma fácil é rara.
Num controle de tempo rápido, as verificações têm menos tempo, e aparecem menos táticas.

No fim, sob o resultado: *Ele lhe deixou 2 táticas: encontradas 1, perdidas 1*, uma linha para cada (*Lance*, *Ele
jogou*, *O lance vencedor* e o que ele ganha, *Você*: *encontrado*, ou o seu lance e a avaliação dele, *errado*); um
clique, ou ↓ e depois Enter, abre a posição dela no Tabuleiro, com o lance vencedor como variante e a linha dele. Se
nenhuma do tipo escolhido apareceu: *Nenhuma chance desse tipo apareceu nesta partida.* Cada uma perdida vira um cartão
da revisão do dia, como os seus erros: a posição dela, onde um único lance ganha (veja [A revisão do
dia](#a-revisão-do-dia)). A partida salva tem um comentário depois de cada uma (*Deixado de propósito: 30.Txg6 ganhava
uma peça (+3.10).*), as linhas vencedoras das perdidas como variantes, e as tags `Chances` e `ChancesFound`, com as
contagens delas.

A partida não é contada para o seu rating (ele erra de propósito); os resultados dela são contados à parte sob o fim (*1
partida deixando táticas para você, contada à parte: encontradas 1 de 2.*). Nenhuma tática é deixada numa posição jogada
com objetivo, nem numa variante. Ctrl+K *Jogar contra um engine que deixa táticas para você*.

### As observações do adversário
<!-- en: the-opponents-remarks c6f1a7e6 -->

*As observações dele durante a partida*, no cartão do handicap da página Jogar (desligado de início), faz o adversário
falar durante a partida: frases curtas próprias dele, sob o nome dele acima do tabuleiro.

- **A abertura**, uma vez, nos primeiros quinze lances, quando o catálogo lhe dá nome, e só a partir da posição inicial
  habitual: *Modern Defense: uma escolha combativa. Gosto disso.*
- **Um bom lance seu elogiado**: o único que segura (o segundo melhor um peão ou mais pior, numa partida ainda não
  decidida), um sacrifício que funciona (1,5 peão entregue ou mais, a avaliação a até 0,3 da melhor), ou uma tática que
  ele lhe deixou, encontrada (veja [Táticas a encontrar](#táticas-a-encontrar)): *Bem visto, Cc7+: um garfo.* Nunca uma
  recaptura, nem a fuga de um xeque com três lances ou menos.
- **O humor dele**, depois do lance dele, quando a própria avaliação dele cruza um peão ou três, num sentido ou no
  outro, às vezes com um fato da posição: *Meu peão passado em d3 pode ir longe. As coisas estão indo do meu jeito.*
- **Um aviso**, depois do lance dele, quando as dicas são permitidas na partida: uma peça sua que ele poderia ganhar, ou
  um mate que ele ameaça; nomeando a peça, nunca o lance: *Cuidado, nada defende o seu cavalo em c3.*

No máximo uma a cada três lances seus, nenhuma enquanto o seu relógio tem menos de 30 segundos; depois de um lance que
lhe deixa uma tática, nada até você responder. Uma observação fica sob o nome dele durante dois lances seus, ou até a
seguinte; o cartão da partida guarda as três últimas, cada uma com o lance e o tipo dela (*12. o humor dele*). Nada
delas é escrito na partida salva, falado ou tocado como som. O Ctrl+K *Desligar as observações dele* (ou *Ligar as
observações dele*) age durante uma partida a partir do próximo lance dele, e também marca a caixa da página Jogar.

Elas são uma ajuda: *Contar esta partida* marcado as bloqueia, e uma partida que poderia contar não conta com elas (*Não
contada: as observações dele durante a partida são uma ajuda.*; o cartão da partida: *não contada: as observações dele
são uma ajuda*). Nunca enquanto uma das suas partidas é jogada no Lichess, nem numa variante (as frases delas são feitas
a partir de fatos do xadrez). Sem modelo de linguagem: os fatos vêm dos detectores do comentário, o humor da própria
busca do engine (da expectativa do Maia-3 sobre a partida), o elogio do engine de análise, que pesa os seus lances
enquanto você pensa, numa thread, 3 segundos no máximo; sem um engine de análise, só uma tática encontrada é elogiada.

### A partida contra o engine
<!-- en: the-game-against-an-engine 5507f658 -->

*Jogar* leva a partida para a página Tabuleiro, numa visão para estudo: o tabuleiro girado para o seu lado, os relógios
correndo nas faixas dos jogadores (a do engine com a força dele), e sobre a coluna o cartão da partida: o adversário e a
força dele (*Contra Gaia 4.5.1 · Elo 1600*), o controle de tempo e as aberturas dele, de quem é a vez, depois *Jogar
agora · Alt+M* enquanto o engine busca, *Pausar · P*, *Oferecer empate*, *Abandonar…*, *Voltar · Ctrl+Z*, *Dica · Alt+H
(restam 3)*, *Parar*. Uma partida de torneio nomeia o torneio e a rodada (*Torneio de dezembro · rodada 3*); uma partida
contada o informa (*Contada para o seu rating contra engines: sem voltar lances, sem dicas, sem aviso, sem observações;
as ajudas voltam com o resultado.*).

- Jogue os seus lances no tabuleiro, ou digite-os: a primeira letra de um lance abre o campo, Enter o joga.
- **As ajudas ficam ocultas até o fim**: as abas Análise, Árvore, Referências e Perguntas, a análise (Alt+A), a
  ameaça, a análise da partida (Alt+G), as tablebases e o assistente. O engine também não mostra nada da busca dele:
  as avaliações dele vêm com a partida terminada. *Mostrá-las*, no cartão ou no lugar de uma aba, as devolve durante a
  partida, que fica então marcada *com ajudas*; uma partida contada não tem *Mostrá-las*.
- *Voltar* (Ctrl+Z) volta o seu último lance e a resposta do engine, ou o seu lance enquanto o engine pensa, com os
  relógios como estavam antes: contado, e escrito na partida.
- *Dica* (Alt+H): na sua vez, a escada de dicas a partir de um segundo de busca do engine de análise (veja [Dicas, uma
  etapa de cada vez](#dicas-uma-etapa-de-cada-vez)): o momento, a ideia, a peça circulada em azul, depois o lance como
  uma seta verde, Alt+H de novo para cada etapa. Três posições por partida: as etapas subidas numa delas contam como
  uma dica, escrita na partida.
- **O aviso antes de um lance perdedor**, quando escolhido na página Jogar: enquanto você pensa, o engine de análise
  pesa cada lance legal, numa thread, e para enquanto o engine joga. Um lance que você joga vai para o engine a menos
  que perca 2 peões ou mais em relação ao melhor, ou transforme uma vitória em empate ou derrota, ou um empate em
  derrota (uma vitória acima de 90 % das chances, um empate entre 30 e 70 %, uma derrota abaixo de 10 %, para que uma
  pequena mudança não cruze uma linha); um lance que mantém uma vitória nunca é retido. Um lance retido fica como uma
  seta laranja, e uma faixa sobre o tabuleiro diz o que ele perde e a resposta do engine (*12.Bg5 perde uma peça:
  12…hxg5.*): *Pensar de novo · Esc* o volta, com o aviso contado; *Jogá-lo mesmo assim · Enter* o joga, e a partida
  diz *Jogado apesar do aviso.* depois dele. Um lance jogado antes que a busca seja profunda o bastante espera por ela
  1,5 segundo no máximo (*O seu lance é pesado antes que o engine o veja…*), com o seu relógio correndo. O cartão
  conta os avisos até agora.
- *Jogar agora* (Alt+M, ou Ctrl+K *Fazer o engine jogar agora*), enquanto o engine busca: ele para a busca e joga na
  hora o melhor lance que encontrou; o tempo que ele usou continua usado.
- *Pausar* (P, ou Ctrl+K *Pausar a partida*): os dois relógios param, e uma faixa sobre o tabuleiro diz desde quando
  (*Em pausa · os dois relógios parados há 4 s · P ou Retomar continua*). A busca do engine para, e recomeça na mesma
  posição quando você retoma, com o relógio dele como estava: o tempo que ele tinha usado, como o seu, continua usado.
  Nada é jogado nesse meio-tempo, nem voltar lances, dica ou oferta de empate. P de novo, *Retomar · P* ou Ctrl+K
  *Retomar a partida* continua. Uma partida contada oculta o tabuleiro durante a pausa, como numa partida adiada com
  lance secreto (*Oculto durante a pausa*). A partida escreve quantas pausas teve (`Pauses`).
- *Oferecer empate*: o engine responde com o próximo lance. Ele aceita o empate quando está levando mate ou está
  claramente pior, ou quando não está melhor depois de 20 lances jogados; um lance das aberturas dele o recusa. O
  Maia-3 tem a regra própria dele (veja [Um adversário de estilo humano](#um-adversário-de-estilo-humano)).
- *Abandonar…* pede Enter, ou um segundo clique, em poucos segundos; *Parar* termina a partida sem resultado, salva
  como está.
- Onde as aberturas do engine terminaram, a notação o informa (*fim do seu repertório · depois o engine*).
- Com períodos ou um atraso, a linha sob o tabuleiro diz onde está o seu relógio (veja [Controles de
  tempo](#controles-de-tempo)); as observações do adversário aparecem sob o nome dele (veja [As observações do
  adversário](#as-observações-do-adversário)).

Fechar o RookStudio durante a partida a guarda: na próxima inicialização ela está de volta na página Tabuleiro, com os
relógios esperando até você retomá-la (*Retomar*, Enter) ou interrompê-la (*Interromper*); uma partida em pausa volta
então em pausa, com P ou Enter continuando. Outra partida aberta no tabuleiro nesse meio-tempo deixa a sua em
andamento, com o seu relógio correndo quando é a sua vez: *Voltar à partida* a traz de volta.

### Depois da partida
<!-- en: after-the-game a9e13ea6 -->

No fim, as ajudas voltam, e o cartão diz como a partida terminou (*Empate: tripla repetição no lance 34*, com o lance
contado a partir do número próprio da posição inicial), contra o quê e como: a força, a sua cor, o controle de tempo, os
lances voltados, as dicas, os avisos, com ou sem ajudas; o novo rating de uma partida contada sob o resultado (*1529
(−16)*, veja [Seu rating contra engines](#seu-rating-contra-engines)). A partida é salva na base **Minhas partidas
contra engines**, criada na primeira partida, com as configurações nas tags dela: `Strength` (`UCI_Elo 1800`,
`nodes 1000`, `full`, `Maia-3 5M 1500`, `full, practical chances`), `Openings` (`repertoire Najdorf`, `database Mine`,
`databases`, `player Somebody`, `book Human`, `engine`), `Handicap` (`knight b8`, com a posição inicial), `Takebacks`,
`Hints`, `Warnings` (quando o aviso estava ligado), `Aids`, `Pauses`; `WhiteElo` e `BlackElo` para uma partida contada,
`Variant` para a de uma variante. Ctrl+S a coloca de volta lá depois de uma alteração.

- *Revisar* (Enter): a análise da partida, como faz o Alt+G (veja [A revisão de uma
  partida](#a-revisão-de-uma-partida)); depois de revisada, os seus erros nela viram exercícios (veja [Seus erros como
  exercícios](#seus-erros-como-exercícios)) quando os seus nomes dizem que a partida é sua (veja [Seus
  nomes](#seus-nomes)). A partida de uma variante não gera nenhum: a revisão só conhece xadrez.
- *Revanche, cores invertidas*: a mesma escolha, a outra cor.
- *Alterar as configurações*: a página Jogar.
- *Fechar*: a partida fica no tabuleiro como qualquer partida.

Uma partida de torneio tem, no lugar da revanche, onde você está nele e *Próxima partida · Enter* (veja [Um torneio
seu](#um-torneio-seu)). Contra um engine que deixa táticas para você, as táticas que ele deixou vêm sob o cartão (veja
[Táticas a encontrar](#táticas-a-encontrar)).

Embaixo, **as suas partidas contra esse engine nesse nível**: ganhas, empatadas e perdidas, as com ajudas à parte e não
contadas, aquelas em que um lance foi retido pelo aviso, as posições jogadas com objetivo e as partidas que deixam
táticas para você contadas à parte, as partidas de uma variante à parte das de xadrez, e onde você perdeu a última (*um
final de torres*), indicando se ela está entre os seus exercícios. O próximo nível é escolhido ali ou na página Jogar:
nada sobe sozinho. Depois de uma partida contada, o seu rating contra engines no lugar disso, com *No seu nível* para a
próxima partida; por chances práticas, nenhum nível a escolher. Cada partida também é uma linha do `play/games.jsonl` do
perfil.

### Seu rating contra engines
<!-- en: your-rating-against-engines 53ff01fd -->

As suas partidas contra engines podem lhe dar um rating próprio, à parte do do Lichess e do dos problemas, só neste
computador. Acima de *Jogar*, o cartão **Seu rating contra engines** o mostra (*1540*, depois *± 72 · 30 partidas · −38
em 30 dias* e a curva dele), ou *nenhum ainda: a partir de 1500* (*a partir do seu rating de rápidas do Lichess (1620)*
com uma conta vinculada), com *O histórico ›*.

**Contar esta partida**, abaixo dele, marcado de início, é oferecido quando a partida pode contar, com o quanto o
adversário vale (*Gaia 4.5.1 conta como 1500, o Elo em que está ajustado (UCI_Elo).*); quando ela não pode, ele fica
em cinza e diz por quê (*Não contada: uma partida com handicap.*). Uma partida conta quando:

- o adversário tem uma força declarada: um engine ajustado pelo Elo dele (`UCI_Elo`), ou o Maia-3 num rating, que conta
  pela força dele medida contra engines (abaixo);
- ela é jogada a partir da posição inicial, como ela vem: sem objetivo, sem handicap (as aberturas dele vindas de um
  livro ou de uma base não atrapalham);
- os dois lados têm o mesmo controle de tempo, 3 minutos por jogador no mínimo, medido como o tempo para 40 lances: a
  base mais 40 vezes o incremento (os períodos como vêm nesses 40 lances, um atraso como um incremento, um tempo fixo
  por lance 40 vezes): 3 + 0 conta, 2 + 1 não;
- ela termina com um resultado: mate ou empate pelas regras, o seu abandono, um empate acordado, uma derrota por tempo
  de qualquer lado.

Não contam: um engine com força total ou com nós por lance (a força dele não é conhecida na sua escala), um modelo do
Maia-3 que o RookStudio não nomeia (um arquivo que não seja o 5M e o 23M dele: não medido), as chances práticas, as
táticas deixadas, um objetivo, um handicap, controles de tempo desiguais, um lado sem relógio, o Chess960, outro início
(a posição do Tabuleiro, uma partida de peões), uma variante, uma partida interrompida, um engine que para ou joga um
lance ilegal, uma partida em que você não jogou; nem nunca uma partida no Lichess.

**O Maia-3 conta pela força dele medida contra engines**, não pelo rating dele, que é um rating do Lichess (*O Maia-3
em 1900 joga como jogadores com rating 1900; a sua partida conta como 1440 contra engines (a força dele medida contra um
engine ajustado pelo Elo).*). Cada ajuste de cada modelo jogou 100 partidas contra o Gaia 4.5.1 ajustado pelo Elo, em
15 + 10; a tabela conta de forma linear entre os ajustes medidos, arredondando a 10, e de novo entre duas das colunas
dela para um ajuste em passos de 50:

| O Maia-3 ajustado em | 600 | 1100 | 1500 | 1900 | 2200 | 2600 |
|---|---|---|---|---|---|---|
| O 5M conta como | 600 | 1230 | 1330 | 1440 | 1530 | 1570 |
| O 23M conta como | 600 | 1260 | 1360 | 1510 | 1610 | 1610 |

Cada valor é conhecido com margem de 40 a 50 pontos, 100 abaixo de 1100. Acima de 2200, um ajuste mais alto acrescenta
pouco: o Maia-3 não busca, e chega ao teto perto de 1600 contra engines. O Stockfish ajustado pelo Elo o avalia 80 a 180
pontos abaixo: são forças na escala do Gaia, como os Elo dos engines estão na escala dos autores deles. O modelo contado
é o que joga (o 5M enquanto nenhum foi baixado). O valor contado é guardado com a partida quando ela termina, para que
uma tabela posterior não reescreva o seu rating. As partidas jogadas contra o Maia-3 enquanto uma versão anterior não o
contava continuam não contadas, inclusive uma partida guardada daquela época; as suas partidas contadas contra o Maia 1
por uma versão anterior ficam no seu rating, no ajuste delas, e uma partida guardada contra o Maia 1, contada quando
começou, é continuada pelo Maia-3, contada pela tabela do modelo que joga o fim dela.

**Marcado, as ajudas ficam bloqueadas** durante a partida: sem voltar lances, sem dicas, sem aviso antes de um lance
perdedor, sem observações, sem *Mostrá-las*. O cartão do handicap as deixa em cinza (elas voltam quando ele é
desmarcado); Ctrl+Z, Alt+H e Ctrl+K o informam (*bloqueado: uma partida contada*). A análise, a árvore, as tablebases e
o assistente voltam com o resultado, como em qualquer partida, e a pausa oculta o tabuleiro (veja [A partida contra o
engine](#a-partida-contra-o-engine)). Fechar o RookStudio guarda a partida para a próxima inicialização, ainda contada;
*Parar* a termina sem resultado, não contada.

**A escala** é o Glicko-2, como o seu rating de problemas: ele começa no seu rating de rápidas do Lichess quando uma
conta está vinculada, senão em 1500, ± 350, e o *±* diz o quanto ele é seguro, largo durante as primeiras partidas. Cada
partida conta contra o quanto o adversário vale, ± 50. Um engine ajustado em 1500 não é um jogador de 1500 (a
escala dele é a dos autores dele, medida contra outros engines): por isso o rating se lê *contra engines*, à parte dos
seus outros ratings. Ele é recalculado a partir das partidas do `play/games.jsonl` do perfil; nada é enviado, e nenhuma
conta é necessária. Uma partida contada é salva com `WhiteElo` e `BlackElo`: o seu rating antes dela, e o quanto o
adversário valeu.

**No seu nível**, um chip do cartão da força (*No seu nível · 1540*), ajusta o `UCI_Elo` do engine ao seu rating, dentro
do intervalo em que o engine joga (o cartão o informa quando o seu rating está fora dele), e acompanha o seu rating
depois de cada partida contada; o controle deslizante, *Força total* ou um nível escolhido no fim o desativam. Como um
humano, é o Maia-3 no seu rating, arredondado ao múltiplo de 50 mais próximo. Sem rating ainda, ele usa o seu rating de
rápidas do Lichess, senão 1500.

**O histórico**, a partir de *O histórico ›*, do quadro do Início, do fim de uma partida contada ou do Ctrl+K *Seu
rating contra engines*, toma o lugar da página: o rating, o ± dele, as partidas contadas, ganhas, empatadas e perdidas,
a variação em 30 dias; um gráfico em *30 dias* ou *todo o período*, uma marca para cada partida (ganha em azul, empatada
em cinza, perdida em laranja), com os detalhes dela no cursor; um clique numa marca, ou as setas e depois Enter, abre a
partida dela no Tabuleiro; as últimas partidas contadas (*Gaia 4.5.1 em 1550*, *Maia-3 1900, contado como 1440*), com
um clique numa linha abrindo a partida dela; *O que conta*,
*A escala* e *No seu nível* (*Escolher · 1540*). Esc, ou *‹ A página Jogar*, volta.

No fim de uma partida contada, *1529 (−16)* sob o resultado, com o ± e o quanto o adversário valeu; sob as partidas do
nível, o rating depois dela e *No seu nível · 1529* para a próxima partida. A partir de 5 partidas contadas, a página
Início tem um quadro **Contra engines**, ao lado dos ratings do Lichess (senão sozinho): o rating, as partidas, a curva
das últimas vinte e a variação em 30 dias, com um clique abrindo o histórico. O Ctrl+K *Jogar uma partida contada no seu
nível* ajusta um engine pelo Elo dele no seu nível (no lugar das chances práticas ou das táticas deixadas, que não
contam, e do Maia-3, que conta mas chega ao teto perto de 1600 contra engines) e começa a partida, a menos que outra
coisa da escolha a impeça de contar: a página Jogar então diz o quê.

### Jogar uma posição
<!-- en: playing-a-position 635fbacb -->

Uma posição das suas partidas, de um estudo ou de um livro pode ser jogada até o fim contra o engine com um objetivo,
com cada um dos seus lances avaliado na hora contra o melhor do engine. O Ctrl+K *Jogar esta posição contra o engine*
na página Tabuleiro, ou o cartão *Jogar uma posição* da parte Hoje, abre a página Jogar com a posição da página
Tabuleiro, com você jogando pelo lado que tem a vez. O cartão dela **O objetivo** propõe um depois que o engine de
análise olhou o início por um segundo, numa thread: a partir de +3 para você, *Ganhar*; a partir de +1, *Manter a
vantagem*; senão *Segurar o empate*. Um clique o muda, ou muda a duração dele (*Ao longo de*), e *Nenhum: uma partida*
joga uma partida comum; *Jogar* (Enter) começa. Um objetivo precisa de um engine para a análise, e o Chess960 e as
variantes não têm nenhum: a partir da partida de uma variante, a página Jogar abre com a variante e a posição dela, sem
objetivo (veja [Variantes de xadrez](#variantes-de-xadrez)).

- **Ganhar**: até o mate, ou uma vitória que as tablebases do seu disco confirmem; jogado até o fim. Fracassa com um
  empate ou uma derrota, ou quando a avaliação fica abaixo de +1 por 3 dos seus lances seguidos.
- **Manter a vantagem**, ao longo de 4, 8, 12 (proposto) ou 20 dos seus lances, ou até o fim: alcançado depois que eles
  são jogados com a avaliação ainda +1 ou mais depois do último, ou com uma vitória antes; fracassa abaixo de +1 por 3
  lances seguidos, abaixo de +1 no fim, ou com um empate ou uma derrota.
- **Segurar o empate**, ao longo das mesmas durações: alcançado com um empate, por regra ou acordado, com uma vitória,
  ou depois que os lances são jogados com a avaliação ainda −1 ou mais depois do último; fracassa com uma derrota,
  abaixo de −1 por 3 lances seguidos, ou abaixo de −1 no fim.

A avaliação é a do engine de análise depois de cada um dos seus lances. Até o fim, *Manter a vantagem* é alcançado com
uma vitória e *Segurar o empate* com um empate ou uma vitória.

Ela é jogada como qualquer partida contra um engine (veja [A partida contra o engine](#a-partida-contra-o-engine)),
sempre com as três dicas dela, com o adversário no modo de jogar escolhido (*Como um humano*, *Por chances práticas*),
exceto as táticas deixadas, que um objetivo desliga. Enquanto você pensa, o engine de análise pesa cada lance, numa
thread, nunca enquanto o engine joga; um lance jogado antes que ele pudesse julgá-lo espera por ele 1,5 segundo no
máximo. A coluna mostra o objetivo, até onde ele foi (*4 de 12 lances*), a avaliação no início, um aviso enquanto você
está abaixo da linha (*abaixo de +1 por 2 de 3 lances*), e uma linha para cada um dos seus lances: a nota dele, *o
melhor*, *excelente*, *bom*, *imprecisão*, *erro* ou *erro grave*, e os peões que ele perdeu, com *O melhor: 11.O-O-O
(+2.80)* a partir de uma imprecisão; depois o que ele mudou, e o que a resposta do engine mudou, só quando um fato muda:
uma ameaça de mate, material, um garfo, uma ameaça de ganhar uma peça, uma cravada feita ou desfeita, o roque e o abrigo
do rei, peões passados, isolados, dobrados e atrasados, uma vantagem no desenvolvimento, uma torre numa coluna aberta ou
na sétima fileira, um cavalo num posto avançado (*Crava o cavalo em f6 contra a dama em e7.*). A nota é o julgamento da
revisão (veja [A revisão de uma partida](#a-revisão-de-uma-partida)): as chances que um lance custa em relação ao
melhor, 5 pontos uma imprecisão, 10 um erro, 15 um erro grave, ou o que ele custa à posição; o próprio lance do engine é
o melhor, um lance que perde menos de 2 pontos é excelente, os outros são bons. O que mudou vem dos fatos do comentário,
sem modelo de linguagem. Um lance jogado antes que o engine pudesse pesá-lo fica *não avaliado*. Ctrl+Z volta um lance,
contado, com a nota dele apagada; Esc (*Desistir do objetivo · Esc*, no lugar de *Parar*) termina a partida ali, salva
como está, com os lances dela avaliados. Quando o objetivo é decidido, a partida para.

No fim: o objetivo alcançado ou não, e por quê (*abaixo de +1 por 3 dos seus lances seguidos (lances 9 a 11 do
objetivo)*); a avaliação no início e depois do seu último lance; a sua precisão, como a revisão de uma partida a mede;
a contagem de cada nota, as dicas e os lances voltados; *O que mudou, em resumo*; e *A revisar*, os seus erros e erros
graves. *Jogar de novo a partir daqui* (Enter) joga o mesmo início com o mesmo objetivo e a mesma duração contra o
mesmo engine, *Abrir a partida no Tabuleiro* fecha o fim, *Revisar* analisa a partida. A partida fica guardada com as
suas outras partidas contra engines, marcada `Goal` (`keep the advantage, 12 moves`, `win, to the end`) e
`GoalResult` (`reached`, `not reached`), e contada à parte nos resultados do nível (*2 posições jogadas com objetivo,
contadas à parte: 1 alcançada*); fechar o RookStudio durante ela mantém o objetivo e as notas dela para a próxima
inicialização.

A posição antes de cada erro ou erro grave vira um cartão da revisão do dia (veja [A revisão do
dia](#a-revisão-do-dia)), um por posição, guardado no `play/positions.json` do perfil: ela volta no seu dia, jogada
dali contra o engine com o mesmo objetivo ao longo de 4 lances (um *Ganhar* é alcançado quando a avaliação ainda está
em +3 ou mais depois deles), avaliada como *bom* quando o objetivo é alcançado sem erro nem dica, *difícil* com um,
*de novo* quando não é alcançado.

### Variantes de xadrez
<!-- en: chess-variants c2b3103a -->

A linha *As regras* da página Jogar, no cartão **Você**, joga xadrez, Chess960 ou uma das sete variantes do Lichess
contra um engine; o Tabuleiro e as bases leem, reproduzem e guardam as partidas dessas variantes.

- *Xadrez*; *Chess960*, com a posição inicial *ao acaso* a cada partida ou *pelo número*, de 0 a 959 na numeração de
  Scharnagl (518 é a posição inicial habitual), nomeada ao lado (*Chess960 · posição 518*);
- *Três xeques*: o terceiro xeque dado ganha;
- *Rei da colina*: um rei que chega a d4, e4, d5 ou e5 ganha;
- *Corrida de reis*: nenhum xeque é permitido; o primeiro rei na oitava fileira ganha;
- *Horda*: os 36 peões das Brancas, sem rei, contra o exército das Pretas;
- *Antichess*: as capturas são obrigatórias; quem não tiver mais nada ganha;
- *Xadrez atômico*: uma captura explode as peças ao redor dela, não os peões;
- *Crazyhouse*: uma peça capturada vai para a reserva de quem a capturou, e depois é colocada no tabuleiro no lugar de
  um lance.

No cursor, cada chip dá o nome do Lichess e a regra. O Ctrl+K tem *Jogar três xeques contra um engine*, e o mesmo para o
Chess960 e cada uma das outras.

**O engine**: uma variante é jogada contra um engine que a conhece, um cuja configuração `UCI_Variant` a oferece (para o
Chess960, um com `UCI_Chess960`); os outros ficam em cinza no cartão do adversário, com o motivo. Quando nenhum engine
da sua biblioteca joga a variante, o cartão oferece o Fairy-Stockfish no lugar (*Fairy-Stockfish joga três xeques:
baixá-lo (2,3 MB, GPL-3.0)?*): *Baixá-lo* (Enter) o pega da versão publicada pelo autor no GitHub, verifica o SHA-256
dele, o testa com `uci`, e depois o torna o adversário das variantes; a força dele vai de 500 a 2850 Elo. O autor o
publica para Linux e Windows; no macOS não há nenhum para baixar: um que você compilou, ou instalou com um gerenciador
de pacotes, é adicionado com *Um engine do seu disco…*. O adversário escolhido para as variantes fica guardado à parte
do escolhido para o xadrez, e um modo de jogar que uma variante desliga volta com o xadrez: de volta a *Xadrez*, as suas
escolhas estão como você as deixou.

**O que uma variante desliga**, em cinza com o motivo: os modos de jogar exceto *Um engine* (o Maia-3 aprendeu com
partidas de xadrez; as chances práticas e as táticas deixadas pesam posições de xadrez); as aberturas (as suas bases,
repertórios e livros contêm xadrez: o engine joga desde o primeiro lance); o objetivo e o handicap; as dicas e o aviso
antes de um lance perdedor (eles vêm do xadrez do engine de análise); as observações (feitas a partir de fatos do
xadrez); e *Contar esta partida*, já que o seu rating contra engines é um rating de xadrez. O que fica: a força, os
controles de tempo, voltar um lance, a pausa, *Jogar agora* e o ponder. O Chess960 desliga só o Maia-3, as aberturas, o
objetivo e o handicap; as partidas dele também nunca contam para o rating.

**A partir de**: a posição inicial da variante, ou *a posição do Tabuleiro* quando o Tabuleiro tem uma partida dessa
variante; uma partida de peões é de xadrez. O Ctrl+K *Jogar esta posição contra o engine* numa partida de uma variante
abre a página Jogar com a variante e essa posição, com você jogando pelo lado que tem a vez.

**A partida** é jogada no Tabuleiro como qualquer partida contra um engine (veja [A partida contra o
engine](#a-partida-contra-o-engine)), com o cartão nomeando a variante (*Contra Fairy-Stockfish · Elo 1600 · Três
xeques*). Ela termina pela regra própria da variante (*Você ganhou: o terceiro xeque no lance 8*), e uma queda de
bandeira é empate quando o outro lado não pode ganhar. As ajudas dela voltam no fim, com a análise feita por um engine
que conhece a variante; *Revisar* fica em cinza (*a revisão só conhece xadrez*), e os erros dela não geram exercícios.
Ela é salva em *Minhas partidas contra engines* com a tag `Variant` dela, com o placar à parte do de xadrez (*Suas
partidas de três xeques contra …*), e guardada quando o RookStudio fecha.

**No Tabuleiro**, uma partida cuja tag `Variant` nomeia uma das sete do Lichess (as grafias do Lichess, e algumas
outras) abre pelas regras dela, de um arquivo PGN, de uma colagem, de uma base ou das partidas recentes. Um FEN colado
que só uma variante escreve abre como posição dessa variante, e o informa: a reserva do crazyhouse entre colchetes
(`[Pn]` depois das peças), os xeques dados do três xeques no fim dele (`+1+0`).

- **Os lances**: um clique ou um arraste, como no xadrez; no antichess, um peão pode virar rei, o que a promoção
  oferece. As reservas do crazyhouse são linhas acima e abaixo do tabuleiro, cada peça com a contagem dela: um clique
  numa delas e depois numa casa a coloca ali, ou arraste-a até lá; digitando, `@d6` coloca um peão e `N@d4` um cavalo,
  também nas letras da interface (`C@d4` em francês, e também em português). Uma peça promovida tem um ponto: capturada,
  ela vai para a reserva como peão.
- **O que é desenhado**: os xeques dados do três xeques nas faixas dos jogadores (*xeques dados ●○○*); as quatro casas
  centrais do rei da colina enquadradas, e a distância de cada rei (*rei a 2 casas do centro*); a oitava fileira da
  corrida de reis tingida. Sob o tabuleiro, a variante, o resultado dela e por que ela terminou (*Três xeques · 1-0 · o
  terceiro xeque*), depois a regra. O tabuleiro é plano: nada de 3D, nada de barra de avaliação.
- **A notação**: as variantes de lances, os comentários, os símbolos e as marcas como no xadrez; *Copiar FEN* e *Copiar
  PGN* escrevem a posição e a partida como o Lichess faz (a tag `Variant`, a reserva entre colchetes, os xeques dados no
  fim do FEN), e Ctrl+S salva a partida com a variante dela.
- **A análise**: a aba Análise da partida de uma variante funciona assim que um engine da sua biblioteca a joga (A, ou
  *Analisar*): as linhas dele na notação da variante, as pontuações do ponto de vista das Brancas, o melhor lance como
  uma seta, uma colocação desenhada esmaecida na casa dela. Senão a aba diz como obter um, e oferece o Fairy-Stockfish
  como a página Jogar faz.
- **O que fica desligado**, com o motivo no cursor: as abas Árvore, Referências, Perguntas e Finais (a árvore, os nomes
  das aberturas, o assistente e as tablebases só conhecem xadrez), o editor de posição, o tabuleiro livre, as partidas
  entre engines do Tabuleiro (*Jogar uma partida…*), a revisão da partida, a ameaça, as exportações, as aulas e os
  vídeos, o compartilhamento, os estudos e a nuvem do Lichess, o treino, e um tabuleiro eletrônico (ele não mostra a
  reserva nem as regras).

**Nas bases**, uma importação lê as partidas de variantes do Lichess pelas regras delas, e elas mantêm a variante. A
coluna *Variante* da lista (*Colunas…*) a nomeia, o Chess960 também, e a aba *Cabeçalhos* do painel de busca tem um
filtro *Variante*: xadrez padrão, Chess960 ou uma das sete. As buscas que reproduzem os lances (uma posição, o material,
um padrão, uma manobra, uma estrutura), a árvore de aberturas, os relatórios, os repertórios e as novidades são de
xadrez, e deixam as partidas de variantes de lado; as duplicatas são procuradas entre partidas da mesma variante. Um
RookStudio de uma versão anterior mostra as partidas de variantes de uma base assim sem os lances delas, e o *Verificar*
dele as informa como lidas de outro modo: ali, nunca use *Manter o que pode ser lido* numa base assim, nem edite os
cabeçalhos dessas partidas, pois isso esvaziaria os lances delas.

### Um torneio seu
<!-- en: a-tournament-of-your-own 0a444703 -->

A parte **Um torneio** da página Jogar, entre *Contra um engine* e *No Lichess*, joga um torneio seu: você contra um
grupo de engines e do Maia-3 com ratings em torno do seu nível, as suas partidas no Tabuleiro uma de cada vez e no seu
ritmo, as deles entre si jogadas em segundo plano. O Ctrl+K *Iniciar um torneio seu* abre o cartão novo dele.

**O cartão novo** propõe tudo; *Iniciar* (Enter) inicia o torneio, e a sua primeira partida na hora:

- **Nome**: *Torneio de dezembro*, o `Event` das partidas.
- **Sistema**: *todos contra todos* (cada jogador enfrenta cada um dos outros uma vez, emparceirados pelas tabelas de
  Berger da FIDE; com um número ímpar, cada um descansa uma vez, sem ponto), *todos contra todos em dois turnos* (as
  partidas de volta com as cores invertidas), ou *suíço, 5 rodadas* (cada rodada emparceirada pelos resultados, os que
  têm o mesmo número de pontos uns contra os outros, nunca duas vezes o mesmo par enquanto for possível evitar; um
  jogador sem adversário tem uma folga, um ponto), com as rodadas no campo ao lado.
- **Os jogadores**: você, no seu rating contra engines (senão no seu rating de rápidas do Lichess, senão 1500), e 5
  adversários propostos em torno dele, de −150 a +150: engines ajustados pelo Elo deles e o Maia-3 num rating (quando
  ele está no seu perfil), misturados, o mais fraco primeiro; um engine pode vir duas vezes, com duas forças. O engine
  ou o Maia-3 de cada linha e a força dele podem ser mudados (o rating do Maia-3 em passos de 50, de 600 a 2600), *×*
  remove um, *+ Um adversário* acrescenta um: 3 jogadores no mínimo, 12 no máximo (um todos contra todos de 12 já lhe
  pede 11 partidas). *Propor de novo* propõe os jogadores de novo. Um engine sem `UCI_Elo` joga com força total, e as
  suas partidas contra ele não contam.
- **Controle de tempo**: os chips da página Jogar, *Outro…* incluído (veja [Controles de tempo](#controles-de-tempo)),
  para as suas partidas; as deles entre si são jogadas em 1 + 1.
- **As regras**: xadrez, Chess960 (uma posição inicial por rodada, ao acaso ou pelo número, a mesma para todas as
  partidas da rodada), ou uma variante, que todos os adversários precisam jogar (o Maia-3 só conhece xadrez), veja
  [Variantes de xadrez](#variantes-de-xadrez).
- **A contagem**: *Contar as suas partidas para o seu rating (sem ajudas, como na página Jogar)*, marcado, cada partida
  conta como conta uma partida contada da página Jogar, contra a força declarada do adversário, o Maia-3 pela força dele
  medida contra engines (veja [Seu rating contra engines](#seu-rating-contra-engines)); desmarcado, as
  suas partidas têm as ajudas da página Jogar. As suas partidas são jogadas com as aberturas próprias dos engines, sem
  handicap nem objetivo.

**O torneio** tem então o cartão dele na parte, com um chip para cada torneio (*Torneio de dezembro · rodada 3 de 5*, e
*+ Um novo torneio*):

- o sistema, os jogadores, o controle de tempo, as regras, a rodada e o início dele; um torneio começado com o Maia 1
  diz uma vez que os jogadores Maia dele agora jogam como o Maia-3, com os mesmos ratings;
- **a próxima partida**: *Rodada 3: a sua vez, contra Maia-3 1600, com as Brancas* e *Jogar · Enter* (*Voltar a ela*, ou
  *Retomar* para uma partida guardada); o que a rodada espera (*as 2 outras partidas da rodada terminaram (0-1, ½-½); a
  rodada 4 começa depois da sua*); se ela conta (*Contada para o seu rating.*, ou contra o Maia-3 *Contada para o seu
  rating: o Maia-3 em 1600 conta como 1360 contra engines.*); as partidas dos engines em andamento;
- **a classificação**: lugar, jogador, força, pontos, partidas, vitórias, empates e derrotas, *SB*, e *BH* num suíço:
  classificados por pontos, depois Sonneborn-Berger, depois as partidas entre os empatados; num suíço, por pontos,
  depois Buchholz, depois Sonneborn-Berger;
- **a tabela cruzada**: um clique num resultado abre essa partida no Tabuleiro; um clique na sua partida a jogar a joga;
- **as rodadas**: cada partida com o resultado dela, ou *a jogar*, *sendo jogada*, *aguardando*; os descansos e as
  folgas, as partidas perdidas por desistência.

**As suas partidas** são jogadas como qualquer partida contra um engine (veja [A partida contra o
engine](#a-partida-contra-o-engine)), com o cartão nomeando o torneio e a rodada. No fim dela, o cartão diz onde você
está (*Torneio de dezembro · depois da rodada 3: você é o 3º de 6, 2½ pontos.*); *Próxima partida · Enter* joga a
seguinte quando a rodada permite, *O torneio ›* mostra o cartão dele; não há revanche. Uma partida que você interrompe
sem resultado espera para ser jogada de novo desde o início.

**As partidas deles entre si** são jogadas em segundo plano enquanto você joga as suas, em 1 + 1, pelo próprio laço de
partidas do RookStudio: uma thread cada, 4 ao mesmo tempo no máximo, dentro do orçamento de núcleos (elas esperam a vez
quando ele é curto), com as aberturas próprias dos engines; o Maia-3 joga como o adversário de estilo humano joga, na
hora em vez de no tempo de reflexão dele. Elas podem jogar a rodada seguinte antecipadamente, com os resultados
mostrados quando essa rodada começa, para que uma rodada esteja pronta quando você termina a sua. Elas esperam enquanto
uma das suas partidas é jogada no Lichess; uma partida cortada por isso, ou pelo fechamento do RookStudio, é jogada de
novo desde o início. Um engine que não inicia, para, ou joga um lance ilegal perde a partida, como perde um que não está
mais na sua biblioteca; a linha da rodada o informa.

**No seu ritmo**: o torneio espera entre as suas partidas o tempo que for preciso, e fechar o RookStudio durante a sua
partida a guarda, como em qualquer partida. O *Em andamento* da página Início diz onde cada um está (*Torneio de
dezembro · rodada 3: a sua vez, contra Maia-3 1600*), com o Enter levando até lá. Vários torneios podem esperar; uma
partida é jogada de cada vez. O Ctrl+K tem *Jogar a sua partida de “Torneio de dezembro”: rodada 3*.

**Desistir**: *Desistir do torneio…* (Ctrl+K *Desistir de “…”…*) primeiro mostra o que isso faz: as suas partidas
restantes perdidas, registradas como *desistência* no torneio e em nenhuma das suas bases, não contadas para o seu
rating; as partidas dos engines ainda não jogadas, e as rodadas ainda não emparceiradas, nunca jogadas; a classificação
depois disso. *Desistir · Enter* encerra o torneio ali, *Continuar jogando · Esc* volta. A sua partida no Tabuleiro é
terminada ou abandonada antes.

**O que é guardado**: cada partida em *Minhas partidas contra engines*, com `Event` (o nome do torneio), `Round`,
`WhiteElo` e `BlackElo` (o seu rating antes da partida quando você tem um, a força declarada do adversário, nenhuma com
força total), a `Variant` dela e o controle de tempo dela; o torneio na pasta `play/tournaments` do perfil, lido de novo
na próxima inicialização. Um arquivo que não pode ser lido é deixado de lado (`.unreadable`), e a parte o informa.

### No Lichess
<!-- en: on-lichess 37d530b3 -->

A parte **No Lichess** da página Jogar joga as suas partidas do Lichess a partir do RookStudio, pela Board API do
Lichess, que é feita para pessoas. Ela tem duas metades, *Partidas*, descrita aqui, e *Torneios* (veja [Arenas e
torneios suíços](#arenas-e-torneios-suíços)); a mostrada por último volta. Ela precisa da sua conta vinculada (veja
[Vincular sua conta](#vincular-sua-conta)); na primeira vez, o Lichess pede mais uma permissão, *Jogar suas partidas*
(`board:play`): *Autorizar no Lichess…* (Enter) abre a página do Lichess, sua conta continua vinculada nesse
meio-tempo, e o token substituído é revogado. O RookStudio nunca joga um lance que você não jogou. O que sai da
máquina: suas buscas e desafios, seus lances, suas mensagens de chat, empates e abandonos, com o token da sua conta; as
escolhas ficam guardadas no `play/lichess.json` do perfil.

- **Buscar uma partida**: rápida (10+0, 10+5, 15+10), clássica (30+0, 30+20) ou por correspondência (1 a 14 dias por
  lance), ranqueada ou não, contra adversários de qualquer rating ou de um rating próximo do seu nesse ritmo (±). O
  Lichess reserva o blitz e o bullet ao site dele: um programa não os busca, e o blitz continua possível como desafio
  direto. *Buscar um adversário* (Enter) coloca a busca no salão do Lichess assim que o fluxo de eventos do Lichess
  estiver aberto, como o Lichess pede, para que o início da partida não seja perdido. Uma busca ao vivo dura enquanto o
  RookStudio a mantém aberta: Esc a cancela, assim como fechar o RookStudio; a partida encontrada abre na página
  Tabuleiro. Uma busca por correspondência fica no salão até alguém aceitá-la (a API não consegue cancelá-la; o salão
  de lichess.org consegue), e a partida dela aparece entre as suas partidas em andamento.
- **Desafiar um jogador**: o nome dele, o relógio (3+2, 5+3, 10+5, 15+10, 3 dias, ou *outro…*: minutos e segundos
  acrescentados por lance, ou dias por lance; três minutos no mínimo, contando o incremento quarenta vezes, já que a
  Board API não joga bullet), ranqueado ou não, a sua cor. Um desafio ao vivo espera a resposta enquanto você fica aqui
  (Esc, ou *Cancelar*). Recusado, o motivo do Lichess é informado (*rápido demais para ele*) com outros relógios a um
  clique (mais lentos depois de "rápido demais"); aceito, a partida abre na página Tabuleiro.
- **Um desafio recebido** aparece no alto da parte (*Aceitar* · Enter, *Recusar ▾* com os motivos do Lichess: *Agora
  não*, *Mais tarde*, *Rápido demais para mim*, *Lento demais para mim*, *Só casual*, *Só ranqueada*), na página Início
  em *Em andamento*, e num aviso no canto da janela onde quer que você esteja, com um som quando os sons estão ligados;
  *Mais tarde* deixa o aviso de lado. Durante uma partida ao vivo, ele espera o fim da partida. Uma partida que a Board
  API não consegue jogar (bullet, uma variante que não seja Chess960) é jogada em lichess.org.
- **Suas partidas em andamento**: primeiro aquelas em que é a sua vez, com o tempo restante para jogar; um clique abre
  uma na página Tabuleiro, onde o seu lance é jogado.

O fluxo de eventos é o de [Jogo limpo](#jogo-limpo): o Lichess abre um por token, e ele informa o início e o fim das
partidas, os desafios recebidos e o destino dos que você enviou.

### Uma partida no Lichess
<!-- en: a-game-on-lichess 15ac0e49 -->

A partida é jogada na página Tabuleiro, numa visão para estudo: o tabuleiro girado para o seu lado, os ratings e os
relógios dos jogadores nas faixas deles, e sobre a coluna o cartão da partida: o que ela é (*Ranqueada · Rápida 10+5
contra …*), de quem é a vez, *Oferecer empate*, *Abandonar…* (Enter, ou um segundo clique, em poucos segundos), *Pedir
para voltar o lance*, *Abortar* (antes de os dois lados jogarem), *Chat* (o chat dos jogadores), *Abrir em lichess.org*.

- Ao vivo, os seus lances vão assim que são jogados, no tabuleiro ou digitados (a primeira letra de um lance abre o
  campo, Enter o joga). Um lance feito na vez do seu adversário espera a sua (uma seta tracejada), e é jogado então se
  for legal; Esc o desfaz. Antes do seu primeiro lance, o cartão faz a contagem regressiva do tempo que o Lichess dá
  antes de abortar a partida.
- Por correspondência, um lance espera a sua confirmação (*Seu lance: 10.g4 · ainda não enviado*, uma seta no
  tabuleiro): *Enviar* (Enter), ou *Desfazer* (Esc). O cartão lista as suas outras partidas por correspondência, a um
  clique.
- A oferta de empate ou o pedido para voltar o lance do seu adversário aparece no cartão com *Aceitar* e *Recusar*; o
  seu espera a resposta dele. Se o seu adversário sair da partida, o cartão faz a contagem regressiva até o Lichess
  deixar você reivindicar a vitória (*Reivindicar a vitória*, *Reivindicar o empate*).
- **As ajudas**: o bloqueio de [Jogo limpo](#jogo-limpo) vale, como para qualquer partida sua. Ao vivo, todas as
  ajudas ficam bloqueadas em todas as posições: as abas Análise, Árvore, Referências e Perguntas, a análise, a ameaça,
  as tablebases, a nuvem e o assistente. Por correspondência, o engine, a nuvem, as tablebases e o assistente ficam
  bloqueados na partida; a árvore das suas bases e os seus livros continuam abertos, já que o Lichess permite um livro
  ali.
- **Uma queda**: o cartão o informa (*seu relógio corre no Lichess*) e tenta de novo sozinho, depois de 1, 2, 3, e
  então a cada 5 segundos; a partida inteira volta com a conexão, o chat também. Um lance jogado nesse meio-tempo não
  vai: jogue-o de novo quando a conexão voltar. *Abrir a partida em lichess.org* continua à mão.
- **Fechar o RookStudio** durante uma partida ao vivo pergunta antes (*Ficar* · Esc, *Fechar mesmo assim*): a partida
  continua no Lichess, com o seu relógio correndo. Na próxima inicialização, uma partida ainda em andamento volta à
  página Tabuleiro, e a página Início a mostra primeiro. Outra partida aberta no tabuleiro nesse meio-tempo deixa a sua
  em andamento: *Voltar à partida* a traz de volta.
- No fim, o cartão diz como a partida terminou e o que ela fez com o seu rating; a partida entra na sua base do
  Lichess, com a análise do Lichess quando há uma, a revisão dela a um clique, como as suas outras partidas terminadas
  (veja [Suas partidas terminadas](#suas-partidas-terminadas)). *Outra partida* busca de novo com o mesmo relógio.

### Arenas e torneios suíços
<!-- en: arenas-and-swiss-tournaments 042061fe -->

A metade *Torneios* da parte **No Lichess** da página Jogar entra numa arena do Lichess, ou num torneio suíço de uma
das suas equipes, e joga as partidas dele a partir do RookStudio. O cartão *Torneios do Lichess* da página Lichess
também leva até lá, com *Entrar* na linha de uma arena (veja [Torneios do Lichess](#torneios-do-lichess)).

- **O que o Lichess permite.** A Board API dele só joga partidas rápidas, clássicas e por correspondência, nunca blitz
  ou bullet em torneio: essas arenas são acompanhadas no mosaico e jogadas no lichess.org, e a linha delas diz isso,
  com o link. A parte lista as arenas rápidas e clássicas que você pode jogar.
- **Na primeira vez**, o Lichess pede mais uma permissão, `tournament:write` (para entrar, pausar e sair de um
  torneio); `board:play`, para jogar, já foi dada. *Autorizar no Lichess…* (Enter) abre a página do Lichess; a sua
  conta continua vinculada nesse meio-tempo, e o token que ela substitui é revogado.
- **Entrar numa arena**: as condições dela como o Lichess as avalia, cada uma com os seus números (*Pelo menos 20
  partidas ranqueadas em Rápida (você: 312)*), com uma condição que falta indicada antes de você entrar; as regras
  dela, uma linha cada, e *As regras completas no lichess.org*; *Entrar* (Enter). Uma recusa é dita nas palavras do
  Lichess: para uma arena reservada aos membros de uma equipe, *Abrir a equipe no lichess.org*, já que o RookStudio
  não gerencia equipes.
- **Esperando uma partida**: o Lichess só emparceira um jogador fora da página da arena durante um minuto, então o
  RookStudio inscreve você de novo a cada minuto enquanto você espera; fechado, ele não faz mais isso, e você não é
  mais emparceirado, com os seus pontos ficando. A próxima partida abre sozinha na página Tabuleiro.
- **A linha da arena**, acima da parte e acima do cartão da partida: a sua posição entre tantos, os seus pontos, a
  sequência (*a próxima vitória conta em dobro*), o tempo restante, e *Pausar* (Alt+P), que tira você após a partida
  em andamento, com os seus pontos ficando; *De volta à arena* (Alt+P) entra de novo. A página da arena é consultada a
  cada 15 segundos; após um 429 (pedidos demais), a classificação dela espera um minuto e diz isso, e as suas partidas
  continuam.
- **Jogar**: como qualquer partida no Lichess (veja [Uma partida no Lichess](#uma-partida-no-lichess)), com *Berserk*
  onde a arena o permite, só antes do seu primeiro lance (metade do seu relógio, um ponto a mais se você ganhar); o
  Lichess não permite voltar lance numa partida de torneio, nem abortá-la. Uma partida de torneio cujo primeiro lance
  você não joga a tempo está perdida, não abortada, e o cartão diz isso. Sob o cartão, a partida anterior no fim:
  *Ganha em 34 lances · +2 pontos · a sequência começa*.
- **As ajudas** ficam bloqueadas enquanto você está na arena depois que ela começou, também entre duas partidas, já que
  a próxima vem em segundos: o engine, a árvore, a nuvem, as tablebases, o assistente e os relatórios (o dossiê de um
  jogador, um relatório de abertura, uma tabela cruzada). *Pausar* as devolve (veja [Jogo limpo](#jogo-limpo)).
- **O fim dela**: a sua posição e os seus pontos; cada partida está em *Lichess · seu nome*, como as suas partidas
  terminadas (veja [Suas partidas terminadas](#suas-partidas-terminadas)), com a revisão delas oferecida então:
  *Revisar a última partida*, *As partidas dela na lista*. Fechar o RookStudio durante uma arena pergunta primeiro:
  *Pausar e fechar*, ou *Ficar* (Esc).
- **Um torneio suíço**, para os membros da equipe dele: a rodada dele entre tantas, a classificação após a última
  rodada (pontos, desempate, performance), as suas partidas rodada a rodada, e a hora da próxima rodada. Dois minutos
  antes dela, um aviso no canto da janela diz isso onde quer que você esteja; a sua partida abre sozinha na página
  Tabuleiro, e uma partida cujo primeiro lance você não joga a tempo está perdida. *As partidas dele no mosaico* mostra
  as partidas da rodada dos oito primeiros. Quando ele termina, *Guardá-lo em uma base…* leva as partidas dele, cada
  uma com a rodada, e a classificação (o arquivo TRF dele) para *Torneios do Lichess* ou outra base sua: a tabela
  cruzada da base então a lê, folgas e entradas tardias incluídas (veja [Torneios e tabelas
  cruzadas](#torneios-e-tabelas-cruzadas)), a um clique com *Abrir a tabela cruzada dele*.

O que sai da máquina: ao acompanhar, o torneio pedido e as partidas dele, sem conta; ao entrar, com o seu token, a
inscrição, a pausa e os seus lances. Um pedido de cada vez, um minuto depois de um 429. O Ctrl+K tem *Jogar uma arena
ou um torneio suíço no Lichess*, *Entrar na arena: …*, *Pausar na arena*, *Voltar à arena*, *Berserk* e *Guardar o
suíço em uma base…*.

## A página Lichess
<!-- en: the-lichess-page 0c6f9833 -->

Tudo aqui é opcional: o RookStudio funciona sem conta e sem Internet, e o que vai para o Lichess é informado onde você
decide. A coluna da direita reúne os serviços: as transmissões, os torneios do Lichess, a Lichess TV, os jogadores
seguidos, as avaliações guardadas offline, *Seus engines no lichess.org* quando um dos seus engines é oferecido ao
tabuleiro de análise do lichess.org (veja [Seu engine no lichess.org](#seu-engine-no-lichessorg)), e o que a análise
pode pedir online.

### Vincular sua conta
<!-- en: linking-your-account 8b1bc649 -->

*Vincular a conta…* abre lichess.org no navegador, onde você autoriza o RookStudio sem dar a ele uma senha. O Lichess
manda o navegador de volta para 127.0.0.1, numa porta que só o RookStudio escuta enquanto faz a vinculação; sem
resposta em 5 minutos, a vinculação para sozinha. Quando nenhum navegador abre, o endereço aparece, para colar num
navegador desta máquina.

Com a conta vinculada, o cartão dá o nome dela e quando o token expira (um ano depois; *Renovar…* um mês antes). O
RookStudio lê só seu nome e seus dados públicos, e pede mais quando um recurso precisa: ler as transmissões, por
exemplo. O token fica guardado no seu perfil, legível só por você; *Desvincular* o revoga no Lichess e o apaga aqui, e
suas bases permanecem. Uma conta vinculada traz o explorador de aberturas do Lichess na aba Árvore (os mestres, todos
os jogadores, um jogador), e suas partidas sincronizadas mais rápido, inclusive as privadas.

### As partidas de um jogador
<!-- en: a-players-games 3d841cf1 -->

*As partidas de um jogador* importa as partidas públicas de um jogador do Lichess, você ou outro, para uma base
(*Lichess · nome*), também sem conta: *Importar*, depois *Sincronizar* para as partidas jogadas desde então. As
partidas chegam em lotes, as mais antigas primeiro, e o que foi recebido permanece se você cancelar. *O que é pedido*:
os ritmos (todos; blitz, rápidas e clássicas; clássicas e por correspondência), desde quando (a primeira partida, há um
ano, uma data), só xadrez padrão e Chess960. As partidas mantêm o link para lichess.org, os relógios e as avaliações
do Lichess. *Contar as novas partidas quando a página Início abrir* consulta o Lichess no máximo uma vez por hora, com
o nome do jogador.

### Seus estudos do Lichess
<!-- en: your-lichess-studies 11bcbad8 -->

*Seus estudos*, na página Lichess, lista os estudos da sua conta vinculada, os alterados mais recentemente primeiro. Na
primeira vez que o cartão é aberto, o RookStudio pede ao Lichess a permissão para ler seus estudos (*Autorizar no
Lichess…*): com ela, seus estudos privados e não listados também são listados; *Sem ela*, só os públicos. A lista do
Lichess dá o nome de cada estudo e quando ele mudou pela última vez; os capítulos dele aparecem depois que ele é lido, e
a visibilidade dele, para os estudos criados a partir do RookStudio. O estudo de outra pessoa vem pelo link (veja
[Links do Lichess](#links-do-lichess)).

Um clique num estudo o lê na primeira vez: os capítulos dele aparecem, e ficam no seu perfil, também offline. *Abrir um
capítulo no Tabuleiro* (ou um duplo clique nele) o abre, visto do lado de onde o Lichess o mostra. *Importar para uma
base* coloca cada capítulo numa base como uma partida: *Estudos do Lichess*, criada quando falta, ou outra escolhida ao
lado. Feito de novo, ou com *Ler de novo* depois de importado, só os capítulos alterados desde então são substituídos e
os novos adicionados; uma partida que você apagou lá continua apagada. *Torná-lo um estudo de teoria* mostra os
comentários dele na aba Árvore, lidos de novo junto com o estudo (veja [Estudos de teoria](#estudos-de-teoria)); um
estudo nunca lido é lido primeiro.

*Acompanhar*: quando a página Lichess abre (a cada cinco minutos no máximo), o RookStudio pergunta ao Lichess se cada
estudo acompanhado mudou, um pedido para cada um, sem baixá-lo. Um estudo que mudou diz isso, no cartão e na linha dele
quando o cartão está recolhido, com *Ler de novo*: nada é baixado antes. Depois de uma leitura, os capítulos alterados
desde a leitura anterior ficam marcados.

**A partir do Tabuleiro**, *lichess.org…* › *Para um estudo do Lichess…* abre um cartão ao lado do tabuleiro que envia
a partida para um dos seus estudos (um estudo cheio, com 64 capítulos, não é oferecido) ou para um novo, cujo nome e
visibilidade são escolhidos ali: privado, não listado ou público, privado primeiro. O nome do capítulo, o lado de onde
ele é visto e se os comentários do assistente vão junto (como comentários simples depois dos do próprio lance) são
escolhidos no mesmo cartão; Enter envia, Esc o fecha. O que vai é a partida em PGN: os cabeçalhos, os lances e as
variantes, os seus comentários e símbolos, as setas e casas, os relógios; os dados dos engines, as avaliações e
qualquer outra coisa sua ficam aqui. O primeiro envio pede ao Lichess a permissão para escrever nos seus estudos.
Depois de enviado, *Abrir em lichess.org* ou *Copiar o link*.

Mais tarde, a faixa acima dos lances diz *Enviada ao Lichess · 2 alterações desde então*, com *Enviar as alterações*:
os lances, as variantes e as notas do capítulo são substituídos no Lichess pelos da partida, as tags dela também quando
mudaram. Nada vai automaticamente. Um capítulo aberto a partir dos seus estudos diz *Do seu estudo do Lichess*, e envia
as alterações do mesmo jeito.

Limites do Lichess: 64 capítulos por estudo, 30 estudos novos por dia.

### Transmissões oficiais
<!-- en: official-broadcasts 9c582d92 -->

As transmissões oficiais ao vivo, as mais conhecidas primeiro (*Todas as transmissões ao vivo* para as outras), e as
próximas. *Seguir* abre uma rodada num mosaico na página Lichess: o cartão de cada partida com os nomes, os relógios,
o último lance, a barra de avaliação, e a pontuação e a linha do engine escolhido em *Análise por*; à direita, a
partida escolhida com os últimos lances, *Acompanhar no tabuleiro* e *Copiar o PGN*, depois a rodada. As partidas são
analisadas na sua máquina, com o seu engine, tantas ao mesmo tempo quanto os núcleos deixados pelos torneios
permitem, a partida escolhida primeiro, e só enquanto o mosaico está à vista. No tabuleiro, a partida avança a cada
lance recebido; voltar para analisá-la a deixa avançar por trás, e *Voltar ao vivo* a traz de volta; *Voltar ao
mosaico* (Esc) volta à rodada.

O Lichess deixa acompanhar quatro rodadas ao mesmo tempo sem conta, oito com uma. Desde agosto de 2026, ele torna
muito lenta uma transmissão acompanhada sem uma conta autorizada a ler transmissões: na primeira vez, o RookStudio pede
essa permissão (*Autorizar no Lichess…*, ou *Acompanhar sem ela*). Uma rodada cujas partidas terminaram todas vai para
a base *Transmissões*.

### Mais sobre uma transmissão
<!-- en: more-of-a-broadcast 3d035f0f -->

À direita do mosaico de uma transmissão, sob a rodada, **a classificação**: a posição, o título, o rating e os pontos
de cada jogador como os organizadores os informam (a federação, a equipe, a performance e a variação de rating ao
passar o mouse), os doze primeiros ou todos eles; num evento por equipes, primeiro as equipes, por pontos de match e
depois por pontos de partida. O Lichess os dá sem conta; eles são consultados de novo a cada dois minutos enquanto o
mosaico está à vista.

*O torneio inteiro*, ao lado do nome de uma rodada, acompanha todas as rodadas em andamento do torneio, e cada rodada
seguinte assim que ela começa: o mosaico mostra a rodada ao vivo, e **As rodadas** acima dele mostra outra (um clique na
rodada ao vivo volta a acompanhar as seguintes). Cada rodada vai para a base *Transmissões* quando termina. *Tabela
cruzada*, ao lado da classificação, mostra a tabela cruzada das rodadas acompanhadas no lugar dos tabuleiros (veja
[Torneios e tabelas cruzadas](#torneios-e-tabelas-cruzadas)).

**Pesquisar as transmissões**, no alto das transmissões oficiais, procura uma recente pelo nome: o Lichess só responde
a uma conta autorizada a ler transmissões, pedida na primeira vez. *Voltar à lista* mostra de novo as transmissões em
andamento.

### Links do Lichess
<!-- en: lichess-links c975cfa4 -->

Um endereço do Lichess colado com Ctrl+V na página Tabuleiro ou na página Bases é reconhecido sem perguntar nada ao
Lichess: uma partida (`lichess.org/abcd1234`, com `/white`, `/black` ou um lance depois de `#`), um estudo ou um dos
capítulos dele, uma rodada ou um torneio de transmissão, uma arena, um torneio suíço, um jogador (`lichess.org/@/name`)
ou os seus favoritos. Um endereço que o RookStudio não conhece é informado como tal, e nada é pedido.

Um cartão diz então o que ele é, para onde vão as partidas dele e o que é pedido ao Lichess; Enter faz isso, Esc o
fecha:

- uma partida ou um capítulo abre no tabuleiro, do lado e no lance que o endereço mostra, ou vai para uma base;
- um estudo, uma transmissão, uma arena, um torneio suíço ou os seus favoritos vão para uma base em segundo plano, as
  partidas contadas à medida que chegam, com *Cancelar*; depois, *Abrir a base*;
- uma rodada em andamento pode, em vez disso, ser acompanhada ao vivo (veja [Transmissões
  oficiais](#transmissões-oficiais));
- as partidas de um jogador vão para a base dele, por meio da [sincronização dele](#as-partidas-de-um-jogador).

A base oferecida é a escolhida na página Bases quando o link foi colado lá, senão *Partidas do Lichess*, *Estudos do
Lichess*, *Transmissões*, *Torneios do Lichess* ou *Favoritos do Lichess*, criada quando falta; outra pode ser
escolhida. Uma partida é pedida pelo id, sem conta; um estudo privado, com o seu token; as transmissões, com uma conta
autorizada a lê-las, pedida uma vez, como para acompanhar uma rodada; seus favoritos precisam de uma conta vinculada.

### Jogo limpo
<!-- en: fair-play 49031bc3 -->

O Lichess proíbe qualquer ajuda durante uma partida. Com a sua conta vinculada, o RookStudio respeita isso onde quer
que você jogue, no navegador ou num celular:

- enquanto uma das suas partidas ao vivo dura, a página Tabuleiro bloqueia as abas Análise, Árvore, Referências e
  Perguntas, e nem o engine, nem a ameaça, nem as tablebases, nem a nuvem, nem o assistente olham posição alguma; os
  tabuleiros não mostram nenhuma seta da análise nem a avaliação dela, inclusive as da busca que o bloqueio parou. Uma
  revisão em andamento para, com as passadas feitas mantidas. Os torneios de engines continuam, sem análise no
  Tabuleiro deles. Tudo volta sozinho quando a partida termina.
- uma partida por correspondência bloqueia o engine, a nuvem, as tablebases e o assistente na partida do tabuleiro que
  passa pela posição dela, do primeiro lance ao que vem depois, inclusive uma posição dessa partida mostrada a partir de
  uma variante; o Lichess permite ali um livro e uma base de dados, então a árvore das suas bases e as partidas de
  referência delas continuam abertas. Antes do primeiro lance dela, só a posição inicial fica bloqueada: toda partida
  passa por ela. Em qualquer outra partida, tudo funciona.
- enquanto você está numa arena a partir do RookStudio, todas as ajudas ficam bloqueadas também entre duas partidas,
  os relatórios com elas, até *Pausar* (Alt+P) ou o fim da arena (veja [Arenas e torneios
  suíços](#arenas-e-torneios-suíços)).

As suas partidas por correspondência no chess.com bloqueiam as mesmas ajudas depois que a página Início as mostra; as
partidas ao vivo desse site não são informadas ao RookStudio (veja [Suas partidas em andamento no
chess.com](#suas-partidas-em-andamento-no-chesscom)).

Um aviso na página Tabuleiro diz qual partida bloqueia o quê. O cartão Lichess da página Início lista suas partidas em
andamento, primeiro aquelas em que é a sua vez, cada uma com o relógio ou o tempo restante para jogar, e *Abrir em
lichess.org*, ou *No Tabuleiro* quando o RookStudio puder jogar as suas partidas (veja [Uma partida no
Lichess](#uma-partida-no-lichess)). As partidas do seu bot do Lichess não são suas e não bloqueiam nada; durante a sua
própria partida ao vivo, a busca do bot não é mostrada (veja [Um bot do Lichess](#um-bot-do-lichess)). A Lichess TV
nunca mostra as suas próprias partidas, nem em destaque, e os engines do mosaico descansam durante a sua partida ao vivo
(veja [Lichess TV](#lichess-tv)). O seu engine oferecido ao tabuleiro de análise do lichess.org fica em pausa durante a
sua partida ao vivo, e nunca analisa as posições das suas partidas por correspondência (veja [Seu engine no
lichess.org](#seu-engine-no-lichessorg)).

Suas partidas em andamento são consultadas com o token da sua conta quando a página Início aparece, a cada meio minuto
enquanto uma partida ao vivo dura e a cada dez minutos enquanto uma partida por correspondência dura. A página Lichess
oferece uma vez, em vez disso, ouvir o início e o fim delas enquanto o RookStudio está aberto: mais uma permissão, ler
seus desafios; a permissão de jogar as suas partidas (veja [No Lichess](#no-lichess)) as ouve pelo mesmo fluxo. O
RookStudio só lê os lances das partidas que você joga a partir dele, e só joga os lances que você joga. Sem nenhuma das
duas permissões, o bloqueio vem quando a página Início aparece.

### Suas partidas terminadas
<!-- en: your-finished-games 3109239c -->

Quando uma das suas partidas termina, o RookStudio a traz para *Lichess · seu nome*, uma base criada quando falta, com
os relógios, a abertura e, quando você pediu ao Lichess para analisá-la, as avaliações do Lichess. Um aviso na página
Tabuleiro, e uma linha na página Início, dizem como ela terminou; *Revisar* (Enter) pede mais uma vez ao Lichess a
análise dela, que pode ter sido pedida desde então, abre a partida e inicia a revisão dela. *Agora não* (Esc) deixa o
aviso de lado.

A análise do Lichess aparece então ao lado da do seu engine: a curva dela no gráfico, e a precisão de cada análise sob
os números dos dois lados na aba Revisão, com a mesma fórmula para ambas. *Revisar na hora minhas partidas terminadas*,
na página Lichess, inicia a revisão sozinho, a não ser que o Tabuleiro tenha uma partida com alterações não salvas ou
um trabalho em andamento; nesse caso, o aviso a oferece. As partidas de uma arena chegam do mesmo jeito, com a revisão
delas oferecida no fim da arena.

### Jogadores seguidos
<!-- en: followed-players 9a60f4cb -->

O cartão *Jogadores seguidos* da página Lichess lista os jogadores que a sua conta segue no Lichess e os que você
adiciona pelo nome, cada um com um ponto: vermelho enquanto ele joga, com o controle de tempo da partida, verde quando
ele está online. O estado deles é consultado a cada quinze segundos enquanto o cartão ou o mosaico deles está à vista,
sem conta.

*As partidas deles no mosaico* mostra as partidas que eles estão jogando no mosaico das transmissões, cada uma
analisada pelo seu engine, oito no máximo, como o Lichess permite a um endereço, contando com elas as rodadas que você
acompanha e as partidas da Lichess TV; o Lichess mostra os lances deles com três lances de atraso, para qualquer pessoa. Uma partida que termina fica com o resultado até que outra tome o lugar dela. Ler quem a
sua conta segue precisa de mais uma permissão, pedida na primeira vez; *Sem ela*, os jogadores adicionados pelo nome
são acompanhados. Sua própria conta e suas próprias partidas nunca aparecem ali.

### Lichess TV
<!-- en: lichess-tv 820042bb -->

O cartão *Lichess TV* da página Lichess lista os canais de xadrez padrão: *Melhores ratings*, *Bullet*, *Blitz*,
*Rápida*, *Clássica*, *UltraBullet*, *Bots* e *Computador* (jogadores contra a IA do Lichess); os canais das variantes
não são mostrados. Cada um dá a partida que o Lichess destaca nele, os dois jogadores com os ratings deles, e o
relógio. A lista é lida de novo quando o cartão aparece, no máximo uma vez a cada 30 segundos.

*O mosaico* mostra as partidas em andamento do canal no mosaico das transmissões, a terceira fonte dele: a linha no alto
dele passa de uma a outra (*Transmissões*, *Jogadores seguidos*, *Lichess TV*, *Torneios do Lichess*), e os canais são
botões abaixo dela. Os
mesmos quadros, um engine seu para cada partida, a partida escolhida à direita com *Acompanhar no tabuleiro*. O Lichess
lista até 30 partidas por canal, e deixa um endereço acompanhar 8 partidas ao mesmo tempo, contando com elas as rodadas
que você acompanha (uma cada) e as partidas dos jogadores seguidos: o mosaico mostra o que sobra, a partida em destaque
primeiro. Uma partida terminada mostra o resultado por alguns segundos, depois dá lugar a outra do canal. O Lichess
mostra os lances com três lances de atraso a qualquer pessoa que assiste, e o mosaico o informa.

*O Tabuleiro* (ou um duplo clique num quadro) abre a partida no Tabuleiro, que a acompanha; o cartão sobre a coluna
dele diz o que ela é: *Lichess TV · Blitz · a partida em destaque, 3+0*. Quando ela termina, o Tabuleiro passa sozinho
à próxima partida em destaque do canal, com a partida deixada a um Ctrl+Tab; *Ficar nesta partida* mantém o tabuleiro
nela. *Guardar esta partida…* a coloca, no fim dela, numa base da sua escolha: *Lichess TV*, criada quando falta, ou
outra sua; até lá, ela espera no seu perfil, mesmo que o RookStudio feche. *Voltar ao mosaico* (Esc) volta ao mosaico
do canal.

Na página Engines, a ficha de um engine tem *Lichess TV: Bots, Computador*: os melhores bots do Lichess, ou jogadores
contra a IA dele, no mosaico, com esse engine analisando cada partida.

As suas próprias partidas nunca aparecem, nem em destaque: as da sua conta vinculada e as do seu bot do Lichess (veja
[Um bot do Lichess](#um-bot-do-lichess)). Enquanto uma das suas partidas ao vivo dura, os engines do mosaico descansam
(veja [Jogo limpo](#jogo-limpo)). O que sai da máquina: o canal pedido e as partidas acompanhadas, sem conta; nada é
guardado sozinho. O Ctrl+K tem *Lichess TV*, cada canal no mosaico (e no Tabuleiro depois que o cartão foi lido), e,
para a partida do Tabuleiro, ficar nela ou passar à próxima partida do canal, guardá-la, e voltar ao mosaico.

### Torneios do Lichess
<!-- en: lichess-tournaments fe42cfa6 -->

O cartão *Torneios do Lichess* da página Lichess lista as arenas do Lichess em andamento e por vir, lidas sem conta:
*Rápida*, *Clássica* ou *Todas*, cada linha com o nome, o controle de tempo, quando (*faltam 38 min*, *em 40 min*), os
jogadores, *Seguir*, e *Entrar* ou o motivo de não poder: *Blitz: no lichess.org* (um clique a abre), *condição não
cumprida* (sob o mouse, qual delas, com os seus números). As arenas das variantes não são mostradas; a lista é lida de
novo quando o cartão aparece, no máximo uma vez por minuto.

*Os torneios suíços das suas equipes*, abaixo dele, lista os das equipes de que você é membro: ler as suas equipes pede
mais uma permissão, `team:read`, pedida uma vez (*Ler as minhas equipes…*). Cada linha dá as rodadas, o controle de
tempo, quando, os jogadores, e *Entrar*; *Seguir* enquanto ele está em andamento; *Guardá-lo em uma base…* quando ele
termina.

*Seguir* mostra o torneio no mosaico das transmissões, a quarta fonte dele ao lado de *Transmissões*, *Jogadores
seguidos* e *Lichess TV*: as partidas em andamento dos oito primeiros, como o torneio as fornece, com uma partida
terminada dando lugar à seguinte; o Lichess mostra os lances delas com três lances de atraso, e deixa um endereço
acompanhar oito partidas ao mesmo tempo, contando com elas as rodadas e os jogadores que você acompanha; cada uma
analisada pelo seu engine, como o mosaico faz. À direita, a classificação, consultada a cada 15 segundos: a posição, o
rating, a ficha (os pontos de cada partida, a mais recente por último como no lichess.org, os pontos dobrados de uma
sequência em laranja) e a pontuação de cada jogador; a de um suíço após a última rodada dele. Um clique escolhe uma
partida, um duplo clique a abre na página Tabuleiro; a sua própria partida nunca aparece. Um suíço não lista as
partidas em andamento: elas são encontradas por jogador, as dos oito primeiros, a cada rodada. Sem conta; nada é
guardado sozinho. O Ctrl+K tem *Torneios do Lichess: arenas e torneios suíços*, *Seguir a arena: …* (depois que o cartão
leu a lista) e o torneio acompanhado no mosaico.

### Preparar uma partida
<!-- en: preparing-a-game e92b6c53 -->

O cartão *Preparar uma partida contra* da página Lichess recebe um nome do Lichess e abre o dossiê desse jogador (veja
[O dossiê de um jogador](#o-dossiê-de-um-jogador)) com a fonte Lichess marcada. As partidas do último ano dele, blitz,
rápidas e clássicas, vão para uma base só dele, *Lichess · nome*, sincronizada de novo da próxima vez, e o perfil
público dele dá o nível dele. O dossiê mostra então o que ele joga online ao lado do que as suas bases têm dele (o
jogador dono dessa conta do Lichess, uma vez vinculado), as suas partidas contra ele (com a sua conta vinculada), e as
linhas que ele joga com frequência e que os seus repertórios não respondem, nas duas fontes, as mais frequentes
primeiro; um clique numa delas a abre no Tabuleiro, com a aba Árvore nas partidas dele. Só o nome dele e esses filtros
vão para o Lichess. Enquanto uma partida sua contra ele é jogada no Lichess, o dossiê não mostra nada dele.

Para um adversário que joga no chess.com, digite o nome dele em *Preparar uma partida contra* no cartão chess.com da
página Início (ele aparece depois que você informa o seu próprio nome, veja [Seus ratings do
chess.com](#seus-ratings-do-chesscom)), ou depois de Ctrl+K, *Preparar uma partida contra um jogador do chess.com…*. As
partidas dos últimos doze meses dele chegam mês a mês em *chess.com · nome*, sem bullet nem variantes; *Cancelar* mantém
as que chegaram; da próxima vez, só os meses que faltam e o mais recente são pedidos. As suas partidas do chess.com
contra ele também contam, cada uma uma vez. Só o nome dele vai para o chess.com, com os pedidos dos meses e dos ratings
dele. Enquanto você joga contra ele lá por correspondência, o dossiê dele fica bloqueado e nada é pedido sobre ele. O
RookStudio não vê suas partidas ao vivo no chess.com: não se prepare contra alguém durante uma delas com essa pessoa;
respeitar as regras de fair play do site cabe a você.

### Avaliações do Lichess, offline
<!-- en: lichesss-evaluations-offline e972bc19 -->

O cartão *Avaliações do Lichess, offline* guarda no seu disco o que os servidores do Lichess calcularam para 418
milhões de posições (database.lichess.org, CC0): para cada uma, a avaliação, a profundidade e o primeiro lance da busca
mais profunda. Nada mais é pedido à rede depois, e uma avaliação aparece na hora onde quer que o Lichess tenha uma.

- **O que é guardado**: todas as posições (cerca de 3,6 GB), ou só as aberturas (cerca de 1,5 GB), as posições com 24
  peças ou mais no tabuleiro. O arquivo do Lichess não dá o número do lance: nas partidas do Lichess, 24 peças ou mais
  são 89 % das posições dos 20 primeiros lances e 8 % das posteriores. As linhas do Lichess ficam de fora: elas
  ocupariam quase cinco vezes o espaço, para o que o seu engine encontra de novo em um segundo.
- **Baixar e preparar** (Enter) lê o arquivo do Lichess, cerca de 21 GB, enquanto ele baixa, e guarda dele só o que
  você escolheu; *Um arquivo já baixado…* lê em vez disso `lichess_db_eval.jsonl.zst` do seu disco. Durante a
  preparação, ele precisa de um pouco mais do que o dobro do espaço do que guarda; o cartão diz quanto o seu disco tem
  livre.
- As posições lidas passam a responder alguns milhões de cada vez, sem esperar o fim. *Cancelar*, uma queda da rede ou
  o programa fechado: *Continuar* retoma o arquivo de onde parou, *Recomeçar* esquece o que foi lido.
- Pronto, o cartão dá as posições, o tamanho e a data do arquivo. O Lichess publica o arquivo de novo a cada mês:
  *Atualizar* pergunta a database.lichess.org a data dele e lê um arquivo mais novo, enquanto as avaliações guardadas
  continuam respondendo até ele ficar pronto. *Remover* libera o disco.

Elas aparecem em três lugares:

- a aba Análise: uma linha acima do engine, *Lichess offline · +0.31 · profundidade 46 · 6…e6*, a pontuação do ponto
  de vista das Brancas (um clique mostra o lance no tabuleiro);
- a revisão de uma partida: uma posição conhecida com profundidade 30 ou mais é usada como está, sem busca, e o engine
  busca as outras (a última passada dele, 5 segundos por posição por padrão, raramente vai mais fundo);
- a aba Árvore: uma coluna *Aval.*, a avaliação depois de cada lance.

O que sai da máquina: o pedido do arquivo a database.lichess.org, e nada mais. Enquanto uma das suas partidas é jogada
no Lichess, elas se ocultam como o engine (veja [Jogo limpo](#jogo-limpo)).

### Online para a análise
<!-- en: online-for-the-analysis 1f447190 -->

Três serviços, cada um perguntado no primeiro uso (para esta posição, sempre, ou agora não) e alterado aqui:

- **Avaliação na nuvem do Lichess**, na aba Análise: o FEN de cada posição mostrada é enviado, sem conta, e o Lichess
  responde com as linhas que os servidores dele já calcularam, quando as tem. Seu engine sempre responde.
- **Finais online, até 7 peças**: para uma posição de sete peças ou menos que as tablebases do seu disco não
  conhecem, o FEN dela é enviado às tablebases do Lichess, sem conta. Elas dão o veredicto e a que distância está o
  fim, na aba Análise, e cada lance pelo resultado na aba Finais, com as linhas principais dos lances dela (veja [A aba
  Finais](#a-aba-finais)). Uma vitória que a regra dos 50 lances transforma em empate, uma “cursed win” nas palavras
  das tablebases, é dita “ganho, mas empate pela regra dos 50 lances”. Com oito peças e peões frente a frente, elas dão
  o veredicto e os lances até a próxima captura, promoção ou mate. A verificação dos finais de um torneio terminado
  pede a elas algumas posições por partida, uma vez autorizada para essa verificação ou sempre (veja [Verificar os
  finais com as tablebases](#verificar-os-finais-com-as-tablebases)).
- **Explorador do Lichess**, na aba Árvore: para cada posição, o FEN dela e o filtro escolhido são enviados com o seu
  token; ele precisa de uma conta vinculada. Nada das suas bases é enviado.

As respostas ficam guardadas no seu perfil: as das tablebases para sempre, as da nuvem por um mês. Quando o Lichess
pede uma pausa (pedidos demais em pouco tempo), a contagem regressiva aparece; sem conexão, o que continua funcionando
é informado.

## O assistente
<!-- en: the-assistant d3ffeeba -->

O assistente comenta suas partidas e responde às suas perguntas sobre elas, na sua máquina. Ele se baseia no que seu
engine, suas bases e as tablebases estabelecem, e diz isso em palavras; quando nada o estabelece, ele também diz. Ele
escreve em inglês ou em francês (em inglês para os outros idiomas da interface).

### O modelo
<!-- en: its-model 1e5f4544 -->

O assistente precisa do seu modelo, *RookStudio commentary v11*, baixado uma única vez de huggingface.co (cerca de
2,7 GB no disco, e cerca de 3 GB de memória enquanto está em uso), verificado na chegada; um download interrompido
continua de onde parou. O primeiro cartão da aba Perguntas, de *Comentar este lance* e da revisão o oferece; *Um
arquivo GGUF do disco…* aceita outro modelo, que responde às perguntas mas não aprendeu os comentários do RookStudio
(estes continuam sendo os padronizados). Só o download do modelo passa pela Internet: suas partidas, suas perguntas e
as respostas dele ficam na máquina.

Ele roda num processo próprio, na GPU quando houver uma disponível (um comentário em cerca de um quarto de segundo),
senão no processador (cerca de 3 segundos). Ele é carregado na primeira pergunta ou comentário, e descarregado após um
quarto de hora sem uso, ou com *Descarregar* (na página Início, em **Preferências** ou no Ctrl+K). Enquanto um torneio
usa a GPU, ele responde no processador (*Usar a GPU mesmo assim*, se você quiser); um driver gráfico que falha o manda
para o processador, e *Tentar a GPU de novo* tenta outra vez. *Preferências* > *Assistente*: o modelo, a GPU ou o
processador, os minutos antes de ser descarregado (0: mantido até *Descarregar*).

Sem o modelo, todo o resto funciona: a análise, os números da revisão, os comentários padronizados, a árvore.

### Perguntas
<!-- en: questions e1e09fc4 -->

A aba Perguntas (Alt+5) recebe uma pergunta sobre a posição ou a partida, digitada ou escolhida entre as sugestões:
por que o último lance, qual é a ameaça, o melhor lance, quem jogou esta posição, que abertura é esta. O assistente
sabe explicar um lance, dar o melhor lance ou a ameaça, testar um lance, comparar dois; dar as partidas de referência e os
lances jogados numa base; nomear a abertura; dizer o que as tablebases dizem. Cada resposta mostra em que se baseia (a
busca do engine, a árvore, os nomes das aberturas, as tablebases) e as ações possíveis: jogar o lance, mostrar a linha
em pré-visualização, abrir a partida mais forte, adicionar a resposta à notação. Uma pergunta além do que ele sabe
fazer recebe um “Não sei dizer” e o que ele pode mostrar em vez disso.

O engine da aba Análise calcula para ele, num processo próprio (uma thread, 300.000 nós por posição): as perguntas
precisam de um engine na biblioteca.

### Comentários do assistente
<!-- en: comments-by-the-assistant 009c27cb -->

*Comentar este lance* (Alt+C, ou Ctrl+K) escreve o comentário do assistente sobre o lance mostrado, e *Comentar os
momentos-chave*, na revisão, um em cada momento-chave. Os comentários dele são mostrados em cinza-azulado e em
itálico, depois de um balão; ao passar o cursor, aparece em que cada um se baseia: o engine, os fatos das posições, a
base da teoria, o modelo ou um texto padronizado. Sem o modelo, os comentários são padronizados, escritos a partir dos
mesmos fatos.

Um lance que já tem um comentário (o seu, a análise do Lichess de uma partida, o do anotador de uma partida) o mantém
como está: o do assistente vem depois dele, à parte, numa caixa da cor do assistente, sob o nome dele. No PGN são dois
comentários seguidos, o do assistente marcado com `[%rs assistant]`; outro programa lê dois comentários, e o
RookStudio devolve a cada um o seu lugar. Ctrl+Z desfaz o comentário do assistente. Um duplo clique o corrige, e ele
passa a ser seu: num lance que já tem um comentário seu, o texto corrigido é acrescentado depois dele, como um só
comentário. Uma resposta da aba Perguntas adicionada à notação também é um comentário do assistente.

## Suítes de testes
<!-- en: test-suites 2127eb6d -->

A página **Suítes** roda uma suíte de testes EPD: posições com o melhor lance (`bm`), os lances a evitar (`am`), ou,
para a Strategic Test Suite, os pontos de vários lances (`c0 "f5=10, Be5+=2"`).

- **Suíte**: um arquivo EPD, ou um livro EPD da biblioteca. As linhas sem uma posição legal ou sem uma dessas
  operações ficam de fora (o número delas é mostrado).
- **Engines**: qualquer número de engines da biblioteca, com as opções deles; *Hash* e *Threads* impõem um valor a
  todos (0 = o de cada engine).
- **Tempo**, **Nós** ou **Profundidade** por posição. *Encontrado há (meios-lances)*: uma busca para assim que uma
  solução continuou sendo o primeiro lance do engine por esse número de meios-lances de profundidade a mais (0 = toda
  busca usa o tempo inteiro).
- **Paralelismo automático**: com um tempo, núcleos físicos − 1 divididos pelas threads dos engines; com nós ou uma
  profundidade, todas as threads de hardware. Quando **Preferências** › *Núcleos fora dos torneios* escolhe núcleos, os
  engines da suíte se mantêm neles, e a conta é um por núcleo escolhido, ou por thread.

Uma posição é resolvida quando o lance final do engine é uma solução: um dos `bm`, nenhum dos `am`, ou, só com
pontos, o lance que vale mais. O tempo até a solução é o momento em que o engine se fixou nesse lance. A grade mostra
as posições contra os engines, ✓ com o tempo até a solução ou ✗ com o lance jogado, e os pontos STS; os totais vêm
primeiro: posições resolvidas, o tempo médio delas, e a pontuação STS. Uma execução concluída é guardada em `suites/`
no perfil; *Comparar com uma execução salva…* adiciona as colunas de uma execução anterior da mesma suíte, para
comparar versões de um engine. *Exportar CSV…* grava a grade.

## Novo torneio
<!-- en: new-tournament 6d169de4 -->

**Torneios → Novo torneio** abre a configuração: um cartão de linhas recolhidas que dizem como as partidas são
jogadas, os participantes com a biblioteca de engines ao lado, e um resumo ao vivo à direita (número de partidas,
partidas por engine, duração estimada, aberturas, configurações comuns, vantagem de tempo). A configuração do último
torneio é guardada, então testar de novo duas versões de um engine é: escolher A e B, **Iniciar**.

Tudo na página pode ser feito pelo teclado: Tab e as setas passam entre as linhas, as listas e os botões, Enter ou
Espaço abre uma linha ou uma lista, e as teclas dos [participantes e da
biblioteca](#participantes-e-a-biblioteca) funcionam ali. **Iniciar** cria o torneio e o joga; **Adicionar à fila**
o guarda para depois (veja [Fila e relançamento](#fila-e-relançamento)).

### O resumo e suas verificações
<!-- en: the-summary-and-its-checks d0557940 -->

O resumo dá a memória que as tabelas de hash podem ocupar: dois processos de engine por partida jogada ao mesmo
tempo, e os engines que aguardam a próxima partida, cada um com o seu `Hash`. Acima da memória livre ele avisa (o
sistema vai usar swap), nomeando o engine com o maior `Hash`; acima da memória instalada o torneio não começa.
`--run` diz o mesmo. Quando o orçamento de memória de **Preferências** deixa jogar ao mesmo tempo menos partidas do
que o paralelismo, o resumo diz quantas (cada partida ocupa o `Hash` dos seus dois engines e o que os processos deles
ocupam além disso), e a linha *Paralelismo* também; o mesmo para as partidas com um engine que usa uma GPU, em
relação às *GPUs*. Ele também nomeia os engines cujo programa mudou desde o último torneio deles (uma nova
compilação), com *O que mudou* quando a ficha do engine lista novos padrões ou opções (veja [Programas
recompilados](#programas-recompilados)).

O que daria errado é dito com o engine, o recurso e a correção, um botão sob a linha (a paleta de comandos lista as
mesmas correções):

- um programa ou uma pasta de trabalho não encontrados: *Abrir o engine* (a ficha dele na página Engines),
  *Localizar…*; um livro de aberturas não encontrado: *Localizar…*;
- um engine cujas próprias `Threads` (a configuração dele, senão o padrão: alguns engines ocupam todos os núcleos)
  passam das threads que cada partida tem com as partidas jogadas ao mesmo tempo (os núcleos físicos, com relógio e
  várias partidas ao mesmo tempo; todas as threads de hardware para uma partida sozinha, cujos dois engines pensam
  um de cada vez), ou da metade das threads de hardware quando várias partidas são jogadas ao mesmo tempo: *Baixar
  Threads para N* define a opção do engine na biblioteca, *Abrir o engine*. `Threads` dadas pela configuração além do
  que a máquina tem recebem *Baixar Threads* onde são dadas (a célula do participante, as configurações comuns).
  Quando uma partida por vez as comportaria, *Jogar uma partida por vez* põe o paralelismo em 1, e os engines mantêm
  as suas threads. A lista de participantes marca um engine assim com um *!*, os engines do match são sinalizados
  abaixo deles;
- um valor de opção que um engine recusa (fora da faixa, que não é uma das escolhas, uma opção que ele não tem mais):
  o fastchess não o envia, e o engine joga com o padrão dele;
- as tablebases Syzygy que o torneio usa: as pastas da adjudicação e aquilo para onde aponta o `SyzygyPath` de cada
  engine (várias pastas separadas por `;` no Windows, `:` nos outros sistemas). Para as peças usadas (o *Máx. de
  peças* da adjudicação, senão as maiores tabelas encontradas), todo arquivo WDL (`.rtbw`) deve estar lá, e nenhum
  arquivo truncado (um arquivo Syzygy tem 16 bytes a mais que um múltiplo de 64; os engines deixam de lado um arquivo
  de outro tamanho, e alguns param quando o encontram): *Syzygy 6 peças: faltam 14 arquivos em D:\TB
  (KRPPvKR.rtbw…)*, *Adjudicação até 6 peças, mas só há arquivos de 5 peças*, *SyzygyPath de Alpha aponta para uma
  pasta sem arquivos de tablebase*, com *Abrir a pasta* e *Baixar para 5 peças*; a dica lista os arquivos. São
  avisos: a adjudicação e os engines se viram sem os arquivos ausentes. Só uma adjudicação sem pasta, ou cujas pastas
  não contêm nenhuma tabela, impede o torneio de começar (o fastchess a recusa): *Localizar…* escolhe outra pasta. As
  pastas são lidas em segundo plano, e de novo a cada poucos segundos enquanto o resumo é mostrado.

Um início recusado nomeia os mesmos problemas, com as correções e *Abrir o log*. Cada problema tem um **?** que abre
o item correspondente em [Solução de problemas](#solução-de-problemas).

### Perfis e modelos
<!-- en: profiles-and-templates df08e65d -->

**Perfis.** As cinco primeiras linhas, *Formato*, *Controle de tempo*, *Aberturas*, *Adjudicação* e *Configurações
dos engines*, são cada uma um perfil com nome: a lista dela escolhe um, a linha ao lado diz o que ele joga ("40
lances em 15 min, repetido", "empate 40/8/10 cp · TB 6 peças"; a dica dá o mesmo como o cutechess e o fastchess o
escrevem, `tc=40/900`, `-draw movenumber=40 movecount=8 score=10`), e ✎, ou um clique nessa linha, abre os detalhes
ali mesmo, abaixo dela. Uma alteração feita só para este torneio põe um ponto ao lado do perfil, e a lista e os
detalhes dele oferecem *Atualizar* (o perfil recebe a alteração, para todos os torneios e modelos que o usam),
*Reverter* e *Salvar como perfil…* (com um novo nome). O programa vem com predefinições:

- controles de tempo: 10+0.1 e 60+0.6 (os testes curto e longo do fishtest), 2+1, 40/4, 40/15 e 40/20 (40 lances em
  4, 15 ou 20 minutos, repetidos, como as listas de rating os jogam), e 200k nós por lance;
- formatos: SPRT ganho [0, 3] e não regressão [-5, 0], um match de 1000 partidas, um todos contra todos, um gauntlet,
  um suíço de 9 rodadas, um mata-mata e um match por equipes;
- adjudicações: nenhuma, uma padrão (empate a partir do lance 40 depois de 8 lances dentro de 10 cp, derrota depois
  de 3 lances a 600 cp) e a mesma com as tablebases até 6 peças;
- configurações dos engines: as de cada engine, ou Hash de 16, 64 ou 256 MB com 1 thread e os livros próprios dos
  engines desligados;
- aberturas: sem livro, ou as 960 posições do Chess960.

Um perfil seu salvo com o nome de uma predefinição toma o lugar dela; excluí-lo (pela lista dele, após uma
confirmação) traz a predefinição de volta, e as configurações e os modelos que o usavam mantêm os valores dele. Os
perfis são guardados em `profiles.json` na pasta do perfil, e a paleta de comandos (Ctrl+K) os lista: escolher um o
aplica à configuração. A paleta também abre cada linha da configuração pelo título, e carrega ou salva modelos. As
pastas Syzygy não estão em nenhum perfil: elas pertencem a este computador, e a adjudicação e os engines as
compartilham. As linhas *Paralelismo* e *PGN e outros* contêm o que é só deste torneio.

**Modelo** e **Nome**, ao lado de *Iniciar*: um modelo é a configuração inteira, um perfil para cada seção mais o
que nenhum perfil contém (o nome, os participantes, o paralelismo, os arquivos PGN, a transmissão). O menu carrega um
ou salva a configuração como um (*Salvar a configuração como modelo…*, que pergunta antes de substituir um modelo com
o mesmo nome), e a paleta de comandos também os carrega. Uma seção que seguia o seu perfil quando o modelo foi salvo
segue esse perfil, então atualizar um perfil atualiza todos os modelos que o usam; uma seção alterada para aquele
torneio mantém os próprios valores. Os modelos salvos por versões anteriores carregam como eram, e as seções deles
recebem os perfis equivalentes ao que jogam. Um nome vazio é formado a partir dos engines.

### Formato
<!-- en: format 29a36e7c -->

A dica de cada formato diz o que ele é.

- *Match*: dois engines, A (o engine em teste; todas as estatísticas são do ponto de vista dele) e B (a referência).
  Um número fixo de partidas, até você parar, ou um SPRT: elo0, elo1, alpha, beta, modelo (`normalized` usa limites
  em nElo como o fishtest e o OpenBench, `logistic` o Elo clássico, `bayesian` o BayesElo) e um número máximo de
  partidas opcional. Os perfis SPRT ganho e não regressão dão os limites habituais, e a linha sob os limites diz
  quantas partidas o teste deve durar. *Calculadora…* desenha, como a calculadora de SPRT do fishtest, a
  probabilidade de H1 ser aceita e o número esperado de partidas em função da verdadeira diferença de Elo, a partir
  de uma taxa de empates esperada e do viés RMS das aberturas; *Usar estes limites* copia de volta para a
  configuração os limites que lhe foram dados. *Viés Elo* (0 por padrão) é somado aos dois limites, para testar
  contra uma versão sabidamente mais forte ou mais fraca nessa medida: [0, 3] com um viés de 5 dá o SPRT [5, 8], que
  o resumo, a visão geral e o modo headless escrevem `SPRT [0, 3] + 5`; a calculadora e a linha sob os limites o
  levam em conta. *Partidas mín.* (0, nenhum, por padrão) segura a decisão até que esse número de partidas seja
  jogado, com o LLR ainda calculado e mostrado, para proteger um teste curto de uma parada precoce por sorte: um LLR
  além de um limite antes disso é indicado sob a barra do LLR e o match continua; quando as partidas estiverem lá, o
  próximo par que terminar com o LLR além de um limite encerra o match. Um máximo de partidas abaixo do mínimo
  encerra o match sem decisão. Esta é a forma mais rápida de comparar duas versões de um engine, e nada mais é
  necessário.
  *Cores* (*Alternadas* por padrão) diz quem joga de Brancas: A e B alternadamente, ou *A sempre de Brancas* ou *B
  sempre de Brancas*, como `-noswap` (e `-reverse`) do fastchess, para partidas com handicap em que o engine mais forte
  deve ficar sempre com o lado em desvantagem, ou uma abertura testada por um só lado. As partidas continuam em pares,
  ambas com as mesmas cores, mas cada partida tem sua própria abertura, a seguinte do livro (como `-games 1` do
  fastchess): os pares e suas estatísticas permanecem, a pontuação inclui a vantagem das Brancas, e o viés RMS, que
  inverter as cores anula, não é mostrado. O resumo e o cabeçalho do match o indicam.
- *Todos contra todos*: cada engine joga contra todos os outros, *Ciclos* vezes, cada vez duas partidas com as cores
  invertidas (o que o cutechess chama de rodadas, de 2 partidas por encontro). As rodadas seguem as tabelas de
  Berger, então cada engine joga uma vez por rodada.
- *Gauntlet*: os primeiros engines da lista, tantos quanto *Engines testados* (os cabeças de chave), jogam contra
  todos os outros; os outros não jogam entre si.
- *Suíço*: um número de *Rodadas*. Cada rodada são duas partidas, com as cores invertidas, contra um engine com
  pontuação parecida; ninguém enfrenta o mesmo adversário duas vezes quando isso pode ser evitado. Com um número
  ímpar de engines, o engine de pior classificação que ainda não teve folga recebe uma, que vale um ponto.
- *Mata-mata*: os engines são cabeças de chave na ordem da lista, os primeiros cabeças de chave recebem as folgas
  quando o número de participantes não é uma potência de dois, e os dois primeiros cabeças de chave só podem se
  enfrentar na final. Um match tem *Pares de partidas por match* pares de partidas; um match empatado ganha mais um
  par de cada vez, até dez, depois do que o cabeça de chave mais bem colocado passa.
- *Match por equipes*: duas equipes de engines, para comparar uma família de engines, ou um conjunto de versões, com
  outra como um todo. *Emparceiramentos*: *Cada engine contra todos*, cada engine de uma equipe contra cada engine da
  outra equipe, um adversário por rodada (um sistema Scheveningen; as equipes podem ter tamanhos diferentes), ou
  *Tabuleiro a tabuleiro*, o primeiro engine de cada equipe contra o primeiro da outra, o segundo contra o segundo e
  assim por diante (equipes do mesmo tamanho). Cada emparceiramento é jogado *Ciclos* vezes, cada vez duas partidas
  com a mesma abertura, com as cores invertidas; as cores da primeira partida alternam de tabuleiro para tabuleiro e
  de um ciclo para o seguinte. *Equipe A* e *Equipe B* dão nome às equipes ("Equipe A" e "Equipe B" sem um nome); ao
  lado delas, quantos engines cada uma tem. As equipes são formadas na lista de participantes: a metade de cima da
  lista é a equipe A, a metade de baixo a equipe B (a equipe A fica com o que sobra), até que engines sejam colocados
  numa equipe.

### Participantes e a biblioteca
<!-- en: participants-and-the-library a7ef2e55 -->

**Participantes**, com a **Biblioteca** ao lado (abaixo, numa janela estreita). Cada participante é uma linha: a
posição (uma estrela para os cabeças de chave de um gauntlet), o nome, o Elo de referência, o que ele joga de
diferente das configurações comuns ("Hash 512 MB · 80 % do tempo") e ⋯, destacado quando ele tem configurações
próprias. ⋯, um clique direito ou a tecla Menu as abre: o `Hash` e as `Threads` próprios, nós ou profundidade
fixos, vantagem de tempo (uma porcentagem do controle de tempo, para um relógio), o próprio *Livro*, *Este engine
mais uma vez, com outro livro*, os comandos para movê-lo na lista e *Remover*. A ordem da lista é a ordem dos
cabeças de chave: arraste os participantes para reordená-los (cabeças de chave primeiro), ou pressione Ctrl+Cima ou
Ctrl+Baixo para mandá-los para o topo ou para o fim, Alt+Cima ou Alt+Baixo para movê-los uma posição. Ctrl ou Shift
clique seleciona vários; Delete (ou *Remover*) os remove.

Num match por equipes, a posição é a equipe e o tabuleiro, A1, A2… para a equipe A, B1, B2… para a equipe B, na
ordem da lista (tabuleiro a tabuleiro, A1 joga contra B1). O menu ⋯ coloca o participante numa equipe; *Equipe A* e
*Equipe B* abaixo da lista colocam numa delas os participantes selecionados, e *Metades* refaz as equipes a partir
das metades da lista (a paleta de comandos oferece o mesmo). Um engine adicionado depois que as equipes foram
escolhidas entra na menor. O resumo diz quantos engines cada equipe tem, e um início é recusado, com o motivo, quando
uma equipe está vazia ou, tabuleiro a tabuleiro, quando as equipes têm tamanhos diferentes.

A biblioteca lista os engines ativos com o Elo de referência, ordenados por nome ou por Elo (clique na coluna), um
`!` nos que têm um problema (programa ausente ou recompilado, última verificação com falha: a dica diz qual) e um ✓
nos que já jogam. O filtro pesquisa os nomes, os nomes que os engines informam, os autores, os programas, as notas e
os grupos (Ctrl+F lhe dá o teclado; Enter nele adiciona os engines selecionados, ou o primeiro mostrado); uma
etiqueta por grupo mostra só aquele grupo, e *Adicionar todos os mostrados* adiciona o grupo inteiro. Dê um duplo
clique num engine, ou selecione vários com Ctrl ou Shift (Ctrl+A: todos os mostrados) e pressione Enter, para
adicioná-los; ou arraste-os para um lugar entre os participantes. *Sugerir…* seleciona os N engines ativos que
funcionam e cujo Elo de referência é o mais próximo do do primeiro participante (o engine em teste de um gauntlet), a
no máximo 150 de distância por padrão; Enter os adiciona. Para um match, a biblioteca preenche A, depois B (B é
substituído quando os dois já foram escolhidos), e um engine arrastado sobre A ou B toma o lugar dele.

### Livros próprios dos participantes
<!-- en: participants-own-books 580e52cc -->

*Livro*: um livro de aberturas próprio do participante, como o `book=`/`bookdepth=` do Cute Chess: um livro Polyglot
(`.bin`) ou PGN da página Livros e até que profundidade ele é seguido, em meios-lances desde o início da partida, a
abertura do torneio incluída (*tudo*: enquanto o livro tiver um lance; para um livro PGN, os 40 primeiros
meios-lances das partidas dele). Um livro PGN é primeiro transformado em livro Polyglot: os lances de cada partida
até essa profundidade, cada lance com peso igual ao número de partidas que o jogam; as partidas com um lance ilegal
ficam de fora e são contadas. Isso roda em segundo plano assim que o livro é escolhido (progresso no botão *Livro*,
na janela dele e no resumo) e é guardado na pasta `book-cache` do perfil até que o arquivo ou a profundidade mude;
um início que vem antes do fim espera por isso. Um livro que não pode ser preparado mostra por quê na janela dele,
com *Tentar novamente*; cada início também tenta de novo. Um torneio joga com o livro preparado quando ele foi
iniciado ou retomado, mesmo que o arquivo PGN mude nesse meio-tempo.

Enquanto a posição estiver nesse livro, o participante joga o lance do livro imediatamente, escolhido pelos pesos do
livro conforme a *Aleatoriedade* das aberturas os ajusta (também na janela *Livro*, a mesma para todos os livros do
torneio: veja [Aberturas](#aberturas)); depois o engine dele assume. As aberturas do torneio, se houver, são jogadas
primeiro, por todos os engines; os livros EPD só fornecem essas e ficam acinzentados na lista. Para comparar livros
com um engine, escolha *Este engine mais uma vez, com outro livro* no menu ⋯ dele: cada cópia joga como
`<engine> (<book>)`, de modo que os resultados e o rating dela ficam separados. Num match os botões *Livro* ficam ao
lado de A e B, e um engine pode jogar contra si mesmo com dois livros. Os lances de livro são marcados com `{book}` no
PGN; passar o mouse sobre um nome na classificação mostra o livro dele. Os engines WinBoard também podem ter um.

### Configurações dos engines
<!-- en: engine-settings 7a93d075 -->

*Hash* e *Threads* impostos a todos os engines, também num match (0 = o de cada engine; o próprio de um
participante, do menu ⋯ dele, vem primeiro); *Tablebases Syzygy para os engines* dá as pastas de tablebases (as
mesmas da adjudicação) a todo engine com uma opção `SyzygyPath`, e *Livros próprios dos engines desligados* define
`OwnBook` como false onde ele existe, para que toda partida seja jogada a partir das aberturas do torneio. Os dois vêm
desligados por padrão.

### Controle de tempo
<!-- en: time-control 672cb041 -->

Tempo base e incremento em segundos, lances por período opcionais, e uma margem antes de uma partida ser perdida por
tempo; um tempo fixo por lance (`go movetime`, com a mesma margem); um número fixo de nós por lance; ou uma
profundidade fixa em meios-lances (`go depth`), com a qual nenhum engine pode perder por tempo.

### Paralelismo
<!-- en: concurrency 2a1855c3 -->

O número de partidas jogadas ao mesmo tempo. No modo automático, ele é medido na inicialização:

- nós ou profundidade fixos: uma partida por thread de hardware, já que o Hyper-Threading não muda os lances jogados;
- com relógio: núcleos físicos − 1, para que os engines não atrasem uns aos outros.

*Núcleos* escolhe os processadores que os engines podem usar: *Todos os núcleos* (o padrão), *Núcleos P* ou *Núcleos E*
numa máquina que tem os dois (Intel desde a 12ª geração, Apple silicon, os núcleos big e LITTLE da ARM), ou
*Escolhidos…*: uma lista como `taskset -c` a escreve (`0-7,16-23`), com um mapa dos núcleos agrupados pelo cache que
compartilham, onde um clique inclui ou tira um núcleo e o nome de um grupo escolhe só esse grupo (a metade de um
processador X3D com o cache grande, num clique). O processo do torneio se mantém neles, e os engines que ele inicia
também. No macOS, que não mantém nenhum programa em núcleos dados, *Núcleos E* roda os engines em segundo plano, como
`taskpolicy -b`: menos calor e mais bateria, mais lentos quando o Mac está ocupado; não há *Núcleos P* nem
*Escolhidos…*. Numa parte dos núcleos, o número automático é uma partida por núcleo escolhido com relógio, uma por
thread escolhida com nós ou profundidade fixos, e o campo para nas threads escolhidas. Um torneio guarda a sua escolha,
que a sua linha nas listas e o seu cabeçalho mostram: retomado num computador que não pode segui-la (núcleos P numa
máquina com um só tipo de núcleo, um processador que lhe falta), ele joga em todos os núcleos e diz isso no cabeçalho e
no log. Um torneio numa máquina das **Preferências** não tem *Núcleos*.

A linha e o texto sob o campo dizem qual regra escolheu o número. *Afinidade de CPU* (desligada por padrão; ausente no
macOS, que não a tem) fixa cada partida num processador, entre os núcleos escolhidos, compartilhado pelos seus dois
engines, já que eles nunca pensam ao mesmo tempo. O fastchess só a suporta para engines de uma thread, então ela é
desligada automaticamente quando um engine tem `Threads` > 1. Um aviso aparece quando paralelismo × threads passa das
threads de hardware (ou, com relógio e várias partidas ao mesmo tempo, dos núcleos físicos). Uma partida sozinha pode
usar todas as threads de hardware: os seus dois engines pensam um de cada vez e não atrasam nenhuma outra partida, então
a linha sob o campo só diz que além dos núcleos físicos o hyperthreading acrescenta pouca velocidade. *Jogar em*
escolhe a máquina em que o torneio é jogado (veja [Um torneio numa máquina](#um-torneio-numa-máquina)).
### Aberturas
<!-- en: openings 0592eef6 -->

Um livro EPD, PGN ou Polyglot (`.bin`) (uma suíte de aberturas), ordem aleatória ou sequencial, o número de
meios-lances mantidos de um livro PGN, o índice inicial e a semente aleatória (0 = uma nova ordem para cada torneio).
Cada abertura é jogada duas vezes, com as cores invertidas (em um match cujas *Cores* estão fixadas, cada partida a
partir de sua própria abertura).

Um livro Polyglot é seguido a partir da posição inicial até uma profundidade (8 meios-lances, se não for definida),
deixando de fora os lances com peso menor que um décimo do melhor da sua posição; as linhas dele (uma para cada posição
alcançada, a primeira que chega a ela) são gravadas uma vez em `<book>-<N>plies.pgn` na pasta do torneio e jogadas como
um livro PGN: cada partida começa a partir da posição inicial, e o PGN dela traz os lances do livro, marcados com
`{book}`. Em ordem aleatória, elas são gravadas na ordem em que são sorteadas, cada uma uma vez: uma linha vem tanto
mais cedo quanto mais provável ela for, pelos pesos dos seus lances, de modo que um torneio que joga só parte do livro
joga primeiro as linhas principais; a semente sorteia de novo a mesma ordem. Em ordem sequencial, elas mantêm a ordem do
livro. Um torneio iniciado por uma versão anterior, que gravava as posições alcançadas em `<book>-<N>plies.epd`,
continua jogando a partir delas. *Aleatoriedade* (−100 a 100, 0 por padrão) diz como os pesos contam, como o Polyglot e
o Cute Chess escolhem um lance de livro: 0 os pesos como estão, −100 só o melhor lance de cada posição (uma linha, a
menos que vários dividam o melhor peso), 100 todos os lances por igual (os lances raros voltam); entre os dois, −50
eleva os pesos ao quadrado e 50 tira a raiz quadrada deles. Ela escolhe também os lances dos livros próprios dos
participantes, e é mostrada para eles mesmo com um livro EPD ou PGN; o resumo a indica, e a linha sob as cópias da
classificação dá o livro com a profundidade e, para um livro Polyglot, essa aleatoriedade.

*Variantes como linhas próprias* (um livro PGN; desligado por padrão) faz também de cada variante das partidas dele uma
abertura: os lances antes dela, depois os dela até o fim, depois da linha principal da partida, variantes aninhadas
incluídas; uma linha que os meios-lances reduzem a outra já dada pela partida dela aparece uma vez só. Sem isso, só a
linha principal de cada partida é jogada, e o resumo diz quantas variantes não são jogadas, com *Jogar as variantes
dele*. As linhas são gravadas uma vez em `<book>-lines.pgn` na pasta do torneio, cortadas nos meios-lances, e jogadas
como qualquer livro PGN, que a linha sob a classificação nomeia com as variantes. Para testar vários lances numa
posição, escreva-os como variantes de uma só partida (`12...Qc7 (12...d6) (12...d5) (12...f6) (12...O-O)`), desmarque
*Ordem aleatória*, e cada um é jogado tantas vezes quanto os outros, na ordem do livro, duas vezes cada um com as cores
invertidas; a aba *Aberturas* dá então os resultados de cada um. Os livros PGN próprios dos participantes também contam com ela
os lances das suas variantes, como os das suas partidas (cada lance uma vez por partida); ela aparece para eles mesmo
sem livro PGN.

Num todos contra todos, num gauntlet, num suíço ou num match por equipes, *A mesma abertura para todos os pares de uma
rodada* dá a todos os pares de partidas de uma rodada a mesma abertura (tabuleiro a tabuleiro, um ciclo é uma rodada:
todos os tabuleiros jogam a mesma abertura), a seguinte do livro a cada rodada, para que nenhum engine receba aberturas
mais fáceis que os outros da sua rodada (um engine adicionado depois recupera o atraso em rodadas próprias, cada uma
com sua abertura).

*Marcar as aberturas desequilibradas* (desligado por padrão) mostra, à medida que as partidas chegam, as aberturas
que decidem a partida por si sós: uma partida é marcada quando termina se os dois engines viram o mesmo lado à frente
por pelo menos a pontuação (200 cp por padrão) em cada um dos seus primeiros lances depois do livro (4 por padrão; os
lances do livro próprio de um participante contam como lances de livro). Ela lê as pontuações dos engines, então um
engine que não dá nenhuma não marca nada; os resultados não são alterados. A aba *Partidas* filtra essas partidas
(*Abertura desequilibrada*), a aba *Aberturas* marca as aberturas delas com um `!` e as conta, e a visão geral conta
as partidas. *Jogar o par de novo a partir de outra abertura* anula um par assim depois que as suas duas partidas são
jogadas (elas ficam nos arquivos PGN e no diário, como qualquer partida anulada) e o joga de novo a partir de uma
abertura do fim do livro (na ordem em que o livro é jogado), que o torneio jogaria por último, para que as aberturas
dos pares seguintes não mudem; no máximo três vezes para um par, depois do que o par conta, marcado. O console e a
visão geral dizem quantas aberturas foram substituídas.

### Chess960
<!-- en: chess960 515f3f2d -->

Fischer random, nas aberturas: sem livro, as 960 posições iniciais em ordem aleatória (gravadas uma vez em
`chess960.epd` na pasta dos torneios); com um livro, as posições dele. Todo engine precisa jogar Chess960: os engines
UCI com a opção `UCI_Chess960`, os engines WinBoard com a variante `fischerandom`. O resumo nomeia os que não jogam, e
um torneio assim não começa.

### Adjudicação
<!-- en: adjudication a18dca1e -->

Empate (a partir de um número de lance, por N lances consecutivos, abaixo de uma pontuação), abandono (N lances
consecutivos acima de uma pontuação, opcionalmente com os dois engines de acordo), um número máximo de lances, e
tablebases Syzygy.

### PGN e outros
<!-- en: pgn-and-misc ddcc7fe4 -->

- Nome do evento: a dica dele nomeia os dois arquivos PGN em que cada partida é gravada.
- *Também adicionar cada partida a*: um arquivo PGN seu ao qual todo torneio adiciona as suas partidas, como o
  `-pgnout` do cutechess (nunca sobrescrito, no estilo de comentários ChessBase / Lichess ou cutechess), na ordem do
  calendário: as duas partidas de uma abertura lado a lado, as rodadas em ordem, qualquer que seja a ordem em que
  terminam. Uma partida espera ali até que as anteriores sejam gravadas; uma retomada continua; quando o arquivo não
  pode ser gravado (bloqueado, movido), as partidas esperam e o torneio continua, com um aviso na visão geral. Um
  crash ou uma queda de energia enquanto partidas são adicionadas nunca as grava duas vezes: a retomada verifica o
  arquivo e completa uma gravação interrompida, e nunca remove nada dele.
- Campos extras nos comentários dos lances (nodes, seldepth, nps, pv, tbhits, `wdl=W/D/L` para os engines que o
  informam, e o tempo de decisão `dt=`: quando o engine se fixou no lance que jogou), ligados por padrão, já que os
  gráficos da aba *Partidas* os leem (pv deixa o PGN visivelmente maior). Com todos desligados, o comentário de um
  lance guarda só a avaliação, a profundidade e o tempo.
- *Reiniciar um engine que der crash*, e *Parar o torneio quando um engine não inicia* (desligado por padrão: veja
  [Um engine que não consegue iniciar](#um-engine-que-não-consegue-iniciar)).
- Manter o log do engine de cada partida (ele sempre é mantido para as partidas que terminam mal).
- *Verificar as PVs de mate*: a PV de uma avaliação de mate deve ter o comprimento certo e terminar em mate. Toda PV é
  verificada quanto a lances ilegais, lances depois do fim da partida e um melhor lance que não é o primeiro lance
  dela; os lances com uma PV errada são marcados na aba Partidas e gravados no log.

### Dicas para as configurações
<!-- en: tips-for-the-settings bdbfc7b7 -->

- **Comparar duas versões de um engine**: um SPRT, ganho [0, 3] para uma alteração feita para ganhar força, não
  regressão [-5, 0] para uma simplificação ou uma limpeza. Primeiro um controle de tempo curto (10+0.1), depois um
  longo (60+0.6) para o que passar. Use um livro de posições equilibradas, não a posição inicial: senão, cada partida
  seria uma de poucas aberturas.
- **Paralelismo**: deixe-o automático. Com relógio, mais partidas do que núcleos físicos menos um fazem os engines
  atrasarem uns aos outros, e os resultados se desviam; com nós ou uma profundidade por lance, todas as threads de
  hardware podem jogar.
- **Threads**: 1 por engine para testes; muitas partidas de uma thread cada dão mais resultados por hora do que
  poucas partidas de muitas threads. Dê a todos os engines as mesmas `Threads` e o mesmo `Hash` em *Configurações dos
  engines*. Para ver como dois engines jogam uma posição com a máquina inteira, dê a eles todas as threads de hardware
  e ponha o *Paralelismo* em 1: eles nunca pensam no tempo do adversário, então pensam um de cada vez.
- **Hash**: o suficiente para o controle de tempo (16 a 64 MB em 10+0.1, 256 MB em 40/15 e mais longos); o resumo
  avisa quando o hash das partidas não cabe mais na memória.
- **Adjudicação**: o perfil padrão economiza tempo em torneios longos sem mudar muito os resultados; deixe-a
  desligada para testar os finais de um engine, ou use as tablebases.
- **Aberturas**: a ordem aleatória com uma semente fixa permite jogar um teste de novo exatamente igual; *A mesma
  abertura para todos os pares de uma rodada* é mais justa num todos contra todos com poucos ciclos.
- **Vários torneios**: dê ao mais importante um peso maior em vez de pausar os outros (veja [Vários torneios ao mesmo
  tempo](#vários-torneios-ao-mesmo-tempo)).

## Um torneio em andamento
<!-- en: running-a-tournament 9bcba803 -->

Um torneio em andamento ou aberto tem um espaço de trabalho com um cabeçalho (nome, progresso, *Pausar*, *Parar*,
*Clonar*, *Pasta*, *Layout*) e painéis, mostrados por padrão como abas:

| Aba | O que mostra |
|---|---|
| Visão geral | Os resultados até agora e as estatísticas, os gráficos, o checklist do envio |
| Classificação | A classificação como tabela ou tabela cruzada, os adversários de um engine, as cópias para um fórum |
| Equipes | Um match por equipes: o placar das equipes e a tabela cruzada das duas equipes |
| Chave | Um mata-mata: a chave, rodada a rodada |
| Calendário | Todos os pares de partidas, e as alterações do torneio |
| Transmissão | Arquivos ao vivo, o servidor TLCS, a página web e o lichess |
| Ao vivo | As partidas em andamento |
| Partidas | As partidas terminadas, os filtros delas, a reprodução e a exportação |
| Aberturas | Os resultados por posição inicial |

### Visão geral
<!-- en: overview 4199cd3c -->

**Um match**: Elo e nElo com o intervalo de confiança de 95 %, LOS, placar, contagens pentanomiais, limites do SPRT e
LLR. *Estatísticas* (recolhido) dá os números do fishtest a partir das partidas e dos pares: placar, Elo, nElo e
BayesElo com DrawElo, desvio padrão por partida, o LLR de ambos, a razão de variância dos pares em relação às partidas
isoladas, o viés RMS das aberturas, os tipos de pares equilibrados e os pares ganhos sobre os perdidos, que *Copiar*
inclui. Depois os gráficos: Elo e LLR ao longo do tempo, duração das partidas, como as partidas terminaram e *Busca por
engine*.

**Um torneio**: a classificação (com *TF*, as perdas por tempo de cada engine, em laranja assim que houver uma; um *!*
ao lado de um engine que deu crash ou jogou um lance ilegal), o Elo de cada engine com seu intervalo de 95 % em um
gráfico logo abaixo, depois *Busca por engine*, o progresso por ciclo ou rodada, partidas por hora e tempo restante, os
últimos resultados.

*Busca por engine* dá a média de cada engine nos lances que ele buscou, sem os lances de livro: profundidade, NPS, tempo
por lance, tempo de decisão e uso do processador; um clique numa coluna ordena os engines por ela. Ao lado do NPS, ×4
indica que o engine busca com 4 threads: ele conta mais nós do que com uma sem ser mais rápido por isso, então compare o
NPS dele com o de engines que tenham as mesmas. O NPS precisa de engines que o informem, e de *nps* em *PGN e outros*
para ser relido ao retomar.

Os dois contam as partidas de aberturas desequilibradas, e as aberturas substituídas, quando a configuração as
procura, com *Mostrar* para essas partidas. Um torneio concluído acrescenta um *Checklist do envio*: todas as
partidas jogadas, cada par com as duas cores, nenhuma partida duplicada, nenhum crash, perda por tempo ou lance
ilegal (com botões que abrem essas partidas), o hash de cada engine (mostrado, não julgado), ponder desligado, o livro
de aberturas, as tablebases.

### Classificação
<!-- en: standings 5f5e0950 -->

Pontos, partidas, perdas por tempo (*TF*), vitórias/empates/derrotas, ratings com o intervalo de confiança,
Sonneborn-Berger (Buchholz num suíço), folgas. *Tabela* os lista com um engine por linha; *Tabela cruzada* (todos
contra todos, até 200 engines) mostra cada emparceiramento. *Ordem:* por pontos, pontuação % ou ordem inicial (que
mantém no lugar as colunas da tabela cruzada de um gauntlet). Um clique num engine lista abaixo os adversários dele:
partidas, com Brancas, com Pretas, + = −, pontos e %, com os pares de que só uma partida foi jogada marcados; um
gauntlet abre com o engine testado selecionado.

*Copiar* como texto, ou como BBCode para um post num fórum (com uma linha que dá o formato, o controle de tempo, as
partidas e o livro), e num gauntlet *Tabela do gauntlet em texto* ou *Em BBCode, para um fórum* (o engine testado,
depois os adversários pelos próprios pontos deles, cada um com pontos, %, Elo ±, W-L-D); *Exportar HTML…*. Todos têm
*TF* como a classificação do modo headless, seguem a ordem escolhida, e terminam com uma linha que dá as partidas
jogadas das previstas, a taxa de empates, o controle de tempo, o livro (com os meios-lances mantidos de um livro PGN;
para um livro Polyglot, a profundidade e como os lances foram escolhidos, por exemplo `book:Perfect2023.bin (8
plies, moves by weight)`) e o evento. As cópias então assinam com *RookStudio* e a versão, e a tabela do gauntlet
é traçada com = em vez de -, para que uma tabela postada num fórum se distinga das de outros programas.

### Equipes
<!-- en: teams 8c845645 -->

Só num match por equipes, na aba *Classificação* (onde ele abre) e no topo da *Visão geral*: o placar das equipes,
"Lynx 17½ – 18½ Otter", com as partidas jogadas, a pontuação % da equipe A, a diferença de Elo que essa pontuação
representa com o intervalo de 95 % e o LOS, contados sobre os pares de partidas como as estatísticas de um match
(pentanomial); depois os engines de cada equipe com as partidas, os pontos, %, o rating e os pontos que cada um fez
contra cada engine da outra equipe (B1, B2… como colunas, o nome sob o cursor): a tabela cruzada das duas equipes.
*Tabela* e *Tabela cruzada* mostram os engines como em qualquer torneio. *Copiar* e *Exportar HTML…* dão os placares
das equipes e os engines das duas equipes uns contra os outros, com a linha abaixo deles.

### Chave e calendário
<!-- en: bracket-and-schedule fe207ac0 -->

*Chave*, só num mata-mata: a chave, rodada a rodada, com o placar de cada match. *Calendário*: todos os pares de
partidas por ciclo ou rodada, com o estado e a abertura que jogam (depois de iniciados, ou depois que a rodada deles
começou, quando a rodada compartilha uma), e as alterações do torneio (veja [Alterar um torneio em
andamento](#alterar-um-torneio-em-andamento)).

### Ao vivo
<!-- en: live 59d5ab65 -->

As partidas em andamento, como um mosaico de tabuleiros ou uma partida em foco com os relógios, a busca em curso de
cada engine (profundidade, pontuação, nós, nps, PV em SAN), a lista de lances e o gráfico da partida (veja [O gráfico
da partida](#o-gráfico-da-partida)): as avaliações dos dois engines e, nas abas dele, as chances de vitória deles, o
tempo por lance com o tempo de decisão, a profundidade com a seldepth, os nós, a velocidade, os acessos às
tablebases, quanto eles se afastam, ou quantos meios-lances uma PV repete do que a PV do outro engine previa. As
parcelas de vitória/empate/derrota (`UCI_ShowWDL`, ligado para os engines que o têm quando são adicionados)
acompanham cada linha de busca; a aba *V/E/D* as desenha como faixas, as vitórias das Brancas embaixo.

Quando há espaço (uma partida em foco, um painel grande), cada engine tem seu cartão: o logo tão alto quanto o nome e o
relógio (quando os logotipos estão ligados, veja [Aparência](#aparência)), o que ele faz (pensa, ou o lance que jogou),
a busca número a número (profundidade e seldepth, avaliação, nós, velocidade, os acessos às tablebases e o preenchimento
do hash quando o engine os envia, o tempo gasto no lance até agora) e toda a PV; o engine que espera mostra o que dizia
ao jogar, com o momento em que se decidiu. Ao lado do mosaico, o painel mantém uma linha de números e os 12 primeiros
meios-lances da PV. *Avaliação do lado a jogar* | *Avaliação das brancas*, à direita da aba, escolhe o lado de todas as
avaliações dela: o do lado a jogar, como o fastchess as escreve no PGN, ou o das brancas; a barra de avaliação e a tela
grande mostram sempre o das brancas.

Acima dos lances: a abertura, o código ECO e o nome da posição mais avançada da partida que a tabela de aberturas
nomeadas conhece (lances do livro e dos engines igualmente, de modo que uma transposição depois do livro também recebe
nome), com o último lance do livro; e, assim que as tablebases Syzygy do torneio (as da adjudicação dele, senão as dadas
aos engines) conhecem a posição mostrada, o veredito delas: o lado que vence com a DTZ (os meios-lances até a próxima
captura ou lance de peão: as tablebases Syzygy não têm distância até o mate), ou o empate, com a regra dos 50 lances
contada pelo contador da partida, a menos que a adjudicação a ignore. Cada posição é consultada uma vez, fora das
threads que jogam as partidas. Na lista, cada lance de um engine tem sua avaliação, profundidade e tempo; ao passar o
mouse, aparecem o momento em que o engine se decidiu e a resposta que ele esperava (o segundo lance da PV: o fastchess
joga sem ponder). Os lances do livro dizem *livro*, uma linha marca o fim do livro, e o lance em que se pensa diz
*pensando*.

O mosaico tem um tabuleiro por partida que o torneio jogou ao mesmo tempo, não por partida que o paralelismo permite:
com menos partidas que isso, os tabuleiros crescem. Um tabuleiro cuja partida terminou mantém a posição final até que a
próxima partida da sua vaga comece ali: perto do fim de um torneio, os tabuleiros ficam no lugar, cada um com o final da
sua última partida. Quando os tabuleiros precisariam de uma barra de rolagem, o mosaico tira largura da partida em foco,
até deixar 40 % da página para ela.

Sob o tabuleiro: o contador dos 50 lances (meios-lances desde a última captura ou lance de peão, de 100), a diferença
de material com as peças que um lado tem a mais, e as peças restantes, marcadas com *TB* quando a adjudicação por
tablebases pode encerrar a partida; *Detalhes sob os tabuleiros* os acrescenta ao mosaico. Abaixo deles, os botões
para percorrer os lances (veja [Os tabuleiros e seus botões](#os-tabuleiros-e-seus-botões)): a partida em foco, ou um
tabuleiro destacado, pode voltar lances enquanto a partida continua (também com ← → Home End, um clique num lance da
lista ou na curva), a posição anterior mostrada com o lance marcado na lista e na curva; *Voltar ao lance atual* (ou
End, ou um clique no último lance) faz o tabuleiro voltar a acompanhar a partida, como acontece a cada nova partida.

*Setas* (ligado por padrão) desenha o lance em que o lado que tem a vez está pensando, na cor do engine dele, e a
resposta que ele espera, mais clara, na cor do adversário, no tabuleiro em foco e nos destacados (não no mosaico),
quando ele mostra o lance atual. Num gauntlet, *Engine testado embaixo* (ligado por padrão) mostra cada nova partida
do lado do engine testado; girar o tabuleiro (F, ou o botão dele) continua a virá-lo até a próxima partida.
*Destacar* abre um tabuleiro numa janela própria. Um clique direito num tabuleiro encerra a partida dele com um
resultado (veja [Alterar um torneio em andamento](#alterar-um-torneio-em-andamento)). *Tela grande* mostra a partida
acompanhada ocupando a janela (veja [Tela grande](#tela-grande)).

### Tela grande
<!-- en: big-screen 14c8f0d6 -->

Para uma TV, um clube ou uma transmissão ao vivo, *Tela grande* (na aba *Ao vivo*, num tabuleiro destacado, ou na
paleta de comandos) mostra uma partida ocupando a janela, em claro sobre preto: os nomes dos jogadores e os relógios
em letras grandes (o lado que tem a vez e o relógio dele correndo em amarelo, um relógio abaixo de dez segundos em
vermelho), a barra de avaliação, a avaliação, a profundidade e a velocidade da busca, o último lance enquadrado no
tabuleiro e escrito em letras grandes, a abertura, as linhas dos engines (*Linhas*, ligado por padrão: a do lado a
jogar enquanto busca, em amarelo, a do outro desde o seu último lance, no máximo duas linhas cada), o veredito das
tablebases assim que conhecem a posição, e os lances em letras grandes, o último marcado; o resultado sobre o tabuleiro
quando a partida termina. O texto acompanha o tamanho da janela e tem um tamanho próprio (*A-* / *A+*, ou as teclas +
e -). Ela mostra a partida acompanhada, ou alterna entre as partidas em andamento a cada N segundos (*Cada partida por
vez*), ou acompanha *A mais interessante*: a mais próxima do equilíbrio, a mais longa entre as igualmente próximas,
mantida enquanto continuar assim. Os controles aparecem por três segundos quando o mouse se move (o ponteiro se
esconde com eles); ← e → trocam a partida, F11 coloca a janela em tela cheia, Esc sai. Um tabuleiro destacado movido
para outra tela (a TV) a mostra na própria janela, com F11 colocando essa janela em tela cheia enquanto a janela
principal continua; encaixado na janela principal, é a janela principal que a mostra.

### Partidas
<!-- en: games ba4a9604 -->

As partidas terminadas com a abertura (código ECO e nome), e um tabuleiro de reprodução: os botões sob ele, ← → Home
End e F, ou um clique num lance ou no gráfico; os mesmos detalhes sob ele e o mesmo gráfico da partida de *Ao vivo*
(veja [O gráfico da partida](#o-gráfico-da-partida)), a partir dos campos com que o PGN foi gravado: um gráfico cujo
campo o torneio não gravou fica no menu `⋯` do gráfico, em cinza, e avisa, com um botão para as opções PGN da
configuração.

**Filtros**: por resultado (vitórias, empates, derrotas, perdas por tempo, crashes e lances ilegais, adjudicações,
PVs erradas, e as partidas de uma abertura marcada como desequilibrada quando a configuração as procura); pelo que as
avaliações dizem (os engines discordam em N peões por 3 lances seguidos de cada um, a avaliação de um engine oscila N
peões de um lance dele para o seguinte, o perdedor achava que estava N peões melhor; a partida abre nesse momento); e
por abertura (um código ECO ou o começo dele, uma faixa como `B20-B99`, ou palavras do nome).

**Exportação** de uma, de todas ou das partidas filtradas: *Exportar tudo* propõe `<name>.pgn` ao lado da pasta do
torneio; os próprios arquivos PGN do torneio são recusados como destino. *Exportar para uma lista de rating…* grava as
partidas como os testadores de listas de rating (por exemplo, a CCRL) as enviam:
`[Tester YYYY-MM-DD] Event (hash NMB) (book X) (egtb N-man).pgn`, também um zip se pedido; os jogadores nomeados como
as listas os escrevem, `<engine> 64-bit 4CPU` (editável para cada participante), as rodadas renumeradas, as tags
`Event` e `Site` definidas, as partidas anuladas e as duplicadas deixadas de fora, e também as perdidas por crash ou
travamento, a menos que desmarcado; o `PlyCount` de uma partida perdida por lance ilegal conta só os lances gravados.
O testador e o local são lembrados.

*Log do engine* abre o log de uma partida que tem um (veja [Arquivos](#arquivos)). Um clique direito numa partida a
joga de novo, a anula ou define o resultado dela (veja [Alterar um torneio em andamento](#alterar-um-torneio-em-andamento)).

### A aba Aberturas
<!-- en: the-openings-tab c51dd29a -->

Resultados por posição inicial: os pares de partidas dela, a pontuação das Brancas, os empates, e quantos pares as
Brancas ganharam duas vezes, as Pretas ganharam duas vezes (a abertura favorece uma cor) ou um engine ganhou duas
vezes (ela distingue os engines), com a duração média. Ordenados por qualquer coluna, filtrados para as
desequilibradas, as empatadas ou as decisivas, ou para as *Marcadas como desequilibradas durante as partidas* (veja
[Aberturas](#aberturas) na configuração: marcadas com `!`, o número delas ao lado da contagem, com as aberturas
substituídas). *Exportar como EPD…* grava as posições mostradas, para guardá-las ou limpar um livro, com *Sem as
desequilibradas* (ligado por padrão, mostrado assim que uma abertura é marcada) deixando de fora as marcadas. Um
clique mostra a posição e as partidas dela. Em um match cujas *Cores* estão fixadas, cada partida tem sua própria
abertura: contam-se as partidas, e as colunas e filtros sobre os pares não são mostrados.

### Painéis e layouts
<!-- en: panels-and-layouts 9ed9b915 -->

Cada aba é um painel. Arraste um pela aba para encaixá-lo num lado de outro painel ou como aba ao lado dele, ou
solte-o em outro lugar para deixá-lo flutuando (também numa segunda tela no Windows e no Linux/X11, não no Wayland
nem com renderização por software). A partida acompanhada em *Ao vivo* se divide nos painéis *Tabuleiro*,
*Jogadores*, *Buscas*, *Lances* e *Gráfico*; as partes que não têm painel aberto ficam ao lado do mosaico em *Ao
vivo*, e os tabuleiros destacados se encaixam como os outros painéis. Feche um painel com o x da aba dele; traga-o de
volta por *Layout* > *Painéis*, ou com *Mostrar: …* na paleta de comandos, e ele volta encaixado.

*Layout* também oferece layouts prontos (*Abas*, como por padrão; *Acompanhar uma partida*: o tabuleiro à esquerda,
os jogadores, as buscas e o gráfico à direita, a classificação abaixo deles; *Torneio grande*: o mosaico ao lado da
classificação; *Transmissão*: um tabuleiro grande com os jogadores, as buscas e a classificação), *Salvar o layout
como…* (o seu, com um nome, guardado em `layouts.json` no perfil), *Excluir* e *Layout padrão*. Um painel tirado do
espaço de trabalho continua na tela nas outras páginas; a disposição é guardada entre as sessões.

### Uso do processador
<!-- en: processor-use e5234cbe -->

Enquanto as partidas são jogadas, o tempo de processador dos processos de cada engine (incluindo o engine por trás de
um adaptador WinBoard) é medido a cada `go` e a cada lance. A Visão geral mostra, para cada engine, os núcleos que ele
mantém ocupados enquanto pensa e a fração de um núcleo que usa enquanto o adversário pensa, e avisa quando um engine
usa claramente mais núcleos do que as suas `Threads`, ou pensa no tempo do adversário (ponder que não foi pedido, uma
thread em segundo plano): o que torna uma partida injusta para o adversário e para as outras partidas em andamento.
Ela precisa de 20 s de cada para concluir, e conta todas as partidas jogadas, na janela ou em modo headless (`--run`):
o que os engines de cada partida usaram é gravado em `processor.tsv` na pasta do torneio, então uma retomada o
mantém. Ela só avisa; nunca decide uma partida.

### Pausar, parar e retomar
<!-- en: pause-stop-and-resume 83170038 -->

**Pausar** não começa nenhum novo par de partidas. As partidas em andamento vão até o fim, assim como a segunda
partida de um par cuja primeira partida já começou, então uma pausa nunca joga um resultado fora. **Retomar**
continua. **Parar** ou termina primeiro as partidas em andamento, ou para agora (as partidas interrompidas não são
contadas e serão jogadas de novo). Enquanto as partidas em andamento terminam, nenhuma outra começa, nem mesmo a
segunda partida de um par (jogada quando o torneio for retomado), e **Retomar** cancela a parada.

Um torneio parado por um engine diz qual no cabeçalho e na página Torneios, em *Requer atenção*: *Interrompido: Alpha
não conseguiu iniciar: …* (depois da última tentativa), ou *Alpha travou ou parou de responder (partida 12)* (sem
*Reiniciar um engine que der crash*), com *Abrir o engine* e *Abrir o log*.

**Todo torneio é retomado exatamente de onde parou**, depois de uma parada, de uma janela fechada, de um crash ou de
uma queda de energia: nenhuma partida é perdida e nenhuma é jogada duas vezes, e um par de partidas jogado pela metade
é completado com a mesma abertura e as mesmas cores. *Retomar* na página Torneios o continua, com as estatísticas das
partidas já jogadas: resultados, e a profundidade, o tempo por lance e o NPS dos engines relidos dos comentários dos
lances (o NPS só quando o PGN o registra, *nps* em *PGN e outros*). Quando o programa foi encerrado enquanto um
torneio estava em andamento (um crash, uma queda de energia, uma reinicialização, ou saindo durante o torneio), a
próxima inicialização o retoma sozinha, e a fila continua depois dele: *Retomar ao iniciar o torneio que estava em
andamento*, em **Preferências**, ligado por padrão. Um torneio em pausa ou parado espera por você, e `--autostart`
inicia em vez disso a configuração salva. Um participante cujo programa foi recompilado ou sumiu desde que ele entrou
é nomeado no cabeçalho do torneio retomado, com *Continuar* e *Pausar*: as próximas partidas dele são jogadas pelo
programa como ele é agora, com as opções que o torneio lhe deu.

### Vários torneios ao mesmo tempo
<!-- en: several-tournaments-at-once f99b6220 -->

Vários torneios podem ser jogados lado a lado: um gauntlet ao lado de um SPRT, dois gauntlets ao mesmo tempo.
*Iniciar* na página *Novo torneio* inicia outro enquanto alguns são jogados; *Retomar* retoma um ao lado deles. Cada
torneio é jogado num processo próprio (`rookstudio --run <folder>` comandado pela janela), então um crash derruba
só aquele torneio, e a janela, as verificações de engines, os testes rápidos e as suítes de testes não esperam mais
um torneio terminar.

O espaço de trabalho tem **uma aba por torneio aberto**, acima do cabeçalho: um ponto enquanto ele é jogado (um sinal
de pausa enquanto está pausado), o estado dele sob o cursor, um x para fechar um que não está sendo jogado. Os painéis
mostram a aba escolhida; a paleta de comandos lista as outras (*Mostrar: …*, *Pausar*, *Retomar*). Um torneio
concluído aberto pela lista toma a aba de um que estava só sendo consultado. A página Torneios tem um cartão para cada
torneio em jogo, com o progresso, o líder, *Abrir* e *Pausar*, e abaixo deles o **peso**, os núcleos que as partidas
dele usam dos que ele pode usar, e o que a próxima partida dele espera; a barra *Núcleos* no topo mostra a parte de
cada torneio (e a da página Tabuleiro), e quantos núcleos os torneios dividem. O *Log* mostra as linhas de um torneio,
da janela, ou de todos (cada linha de um torneio leva o nome dele); as linhas de um torneio também são guardadas em
`rookstudio.log` na pasta dele.

**Dividir a máquina**: os torneios em jogo dividem um orçamento de núcleos, definido em **Preferências** (*Núcleos
para os torneios*: os núcleos físicos menos um por padrão). Cada um recebe primeiro o equivalente a uma partida
enquanto o orçamento permite, o de maior peso primeiro; o resto é dividido por peso (um torneio de peso 2 recebe o
dobro dos núcleos de um de peso 1), nenhum acima do próprio paralelismo, e o que um não pode usar vai para os outros.
Uma partida conta como as `Threads` do maior dos seus dois engines: um pensa enquanto o outro espera. Um torneio
pausado mantém só o que as partidas em andamento e as segundas partidas dos pares delas precisam. Uma parcela menor
nunca interrompe uma partida: o torneio joga menos partidas a partir da próxima. Um torneio sozinho joga tantas
partidas quanto o seu paralelismo indica.

**Memória**: uma partida só começa quando o `Hash` dos seus dois engines, e o que cada processo de engine ocupa além
disso (64 MB, e 8 MB por thread), cabem no que as partidas em jogo deixam do orçamento de memória (*Memória para os
motores* em **Preferências**, 75 % da memória instalada por padrão), dividido entre os torneios. O resumo da
configuração diz quantas partidas o orçamento deixa jogar ao mesmo tempo, e o cartão *Saúde* da página Torneios avisa
quando há partidas esperando memória.

**Núcleos fora dos torneios**: a mesma escolha que os *Núcleos* de um torneio, nas **Preferências**, para os engines
iniciados fora de um torneio: os das páginas Tabuleiro, Treino e Jogar (análise, partidas, treino), o bot do Lichess, o
console de engines e as suítes. Cada engine a recebe ao iniciar; um engine já em execução mantém seus núcleos.

**GPUs**: um engine marcado com *Usa uma GPU* na ficha (um engine de rede neural como o Lc0) conta nas *GPUs* de
**Preferências**: não jogam ao mesmo tempo mais engines desses do que há GPUs, num torneio e entre torneios, enquanto
as outras partidas são jogadas ao lado deles. O resumo da configuração diz quantas partidas com um engine de GPU isso
permite, e avisa quando nenhuma GPU é contada, ou quando uma partida entre dois engines de GPU precisa de mais GPUs do
que a máquina tem (ela é então jogada sozinha).

**Deixá-los rodando**: fechar a janela enquanto torneios são jogados pergunta o que fazer. *Deixá-los rodando e sair*
(o padrão) deixa cada um sendo jogado no seu processo; a janela os mostra de novo, no ponto em que estão, na próxima
inicialização. *Parar e sair* os para, cada um para ser retomado exatamente de onde parou. O teste rápido para de
qualquer jeito. Um torneio cujo processo não existe mais na próxima inicialização (uma reinicialização, um crash) é
retomado como qualquer torneio interrompido. A transmissão da aba *Transmissão* roda na janela, para o torneio
mostrado: para uma transmissão que continue sem a janela, inicie o torneio a partir de um terminal com as opções de
transmissão (veja [Modo headless](#modo-headless)).

### Um engine que não consegue iniciar
<!-- en: an-engine-that-cannot-start 26c20dee -->

Uma noite sem supervisão não para por causa de um engine. Um engine que não inicia (um programa movido ou
recompilado, um arquivo de rede faltando, um disco que sumiu) é tentado de novo três vezes, com 10 s de intervalo;
depois as partidas dele são postas de lado e as outras partidas continuam. Ele é tentado de novo a cada 5 minutos,
uma partida de cada vez, e as partidas dele voltam assim que ele inicia. O cabeçalho do torneio e a página Torneios (em
*Requer atenção*) dizem qual engine, o erro, e oferecem:

- **Tentar novamente**: imediatamente, em vez de na próxima tentativa (depois de corrigir o programa, por exemplo).
- **Retirar…** e **Substituir…** (todos contra todos, gauntlets e matches por equipes): o painel de alterações da
  aba Calendário, preparado para esse engine, com o impacto mostrado antes de qualquer mudança.
- **Log do engine**: `logs/start-<engine>.log` na pasta do torneio, o que foi enviado aos engines na última tentativa
  e o que eles responderam, incluindo a saída de erro deles (muitas vezes o motivo: uma biblioteca ou um arquivo de
  rede não encontrado).

O log e a notificação da área de trabalho avisam quando um engine é posto de lado. O torneio só para quando não resta
nada para jogar sem os engines postos de lado, depois de uma última tentativa de cada um; o estado dele e a
notificação no fim avisam (*Parado: não resta nenhuma partida para jogar sem …*), e a fila continua com o próximo
torneio. *Retomar* tenta de novo todos os engines. Uma pausa suspende as tentativas. *Parar o torneio quando um engine
não inicia*, em *PGN e outros* da configuração, o para imediatamente em vez disso, depois que as tentativas se
esgotam.

### Alterar um torneio em andamento
<!-- en: changing-a-running-tournament aebe63e2 -->

O painel **Alterar o torneio** da aba *Calendário* funciona sem parar nada: as partidas em andamento continuam e
nenhuma partida jogada é perdida. Cada alteração mostra o impacto antes de ser aplicada.

- **Adicionar um engine**: ele joga os ciclos já começados (*Recuperar os ciclos já começados*) ou entra a partir do
  próximo ciclo.
- **Retirar um engine**: as partidas restantes dele são descartadas; as partidas jogadas até agora contam ou não.
- **Substituir um engine**: as partidas dele deixam de contar e são jogadas de novo pelo novo engine.
- **Número de ciclos**: mais ou menos.
- **Jogar partidas de novo**: todas as partidas de um engine, ou as perdas por tempo e os crashes.
- Clique direito numa partida (aqui, ou na aba *Partidas*): jogá-la de novo, anulá-la (sem repetição), ou definir o
  resultado dela.

Um engine adicionado ou que entra como substituto joga com as configurações do torneio (seu controle de tempo, Hash e
Threads, mostrados abaixo do engine), ou com *Configurações próprias*: Hash, Threads, parte do tempo (ou nós,
profundidade), como as configurações próprias de um participante na página *Novo torneio*. Um torneio criado antes da
0.6.6 não registrava suas configurações: as do seu primeiro engine fazem as vezes delas, e podiam ser as próprias desse
engine.

Num match por equipes, um engine adicionado entra na equipe escolhida e joga contra todos os engines da outra equipe;
tabuleiro a tabuleiro, não é possível adicionar um engine (o tabuleiro dele não teria adversário): substitua um em
vez disso. Um substituto fica com a equipe e o tabuleiro do engine que ele substitui; mais ciclos emparceiram os
engines que ainda jogam (tabuleiro a tabuleiro, nos tabuleiros do primeiro ciclo). As partidas que um engine retirado
ou substituído jogou ainda contam para a equipe dele, a menos que sejam anuladas.

**Definir o resultado** decide uma partida que o programa não soube decidir bem: um travamento que ele não detectou,
um final ganho em que os engines ficam andando em círculos, uma partida que terminou por um motivo errado. Escolha
1-0, ½-½ ou 0-1 e dê um motivo; os pontos que isso move são mostrados antes de *Definir o resultado* aplicá-lo. A
classificação, a tabela cruzada, os ratings e o checklist do envio contam o novo resultado (uma adjudicação: uma
perda por tempo transformada em empate não conta mais como perda por tempo); a aba *Partidas* a marca com um `*`, com
a dica dando o motivo e como a partida terminou quando foi jogada, e *Voltar ao resultado jogado* desfaz isso. Uma
partida em andamento é encerrada do mesmo jeito: clique direito no tabuleiro dela na aba *Ao vivo*, *Encerrar com um
resultado* (também na paleta de comandos para a partida acompanhada). O engine que tem a vez é parado, o fastchess
encerra a partida imediatamente e ela conta com o resultado escolhido; o engine inicia de novo para a próxima
partida. Isso precisa de *Reiniciar um engine que der crash* (configuração, *PGN e outros*, ligado por padrão).

As partidas anuladas e os resultados definidos à mão ficam nos arquivos PGN e no diário como foram jogados: os
arquivos PGN só recebem acréscimos. O que lê as partidas os aplica: as partidas anuladas ficam de fora, e um resultado
definido à mão está em toda exportação (*Exportar partida…*, *Exportar tudo…*, *Exportar para uma lista de rating…*,
a exportação do confronto direto da página *Ratings*, o arquivo de *Também adicionar cada partida a*) com
`[Termination "adjudicated by the operator"]` e o motivo num comentário antes do resultado. **Desfazer a última
alteração** é oferecido até a próxima partida começar: nada foi jogado ainda sob a alteração, então ela pode ser
desfeita exatamente (as partidas que já estavam em andamento quando ela foi feita são mantidas). Um resultado definido
à mão pode ser desfeito enquanto for a última alteração, tenham sido jogadas partidas depois ou não (num mata-mata,
cujas rodadas seguintes decorrem dos resultados, até a próxima partida começar); a aba *Partidas* também oferece
*Desfazer* ao lado da partida.

### Fila e relançamento
<!-- en: queue-and-relaunch 06904b6c -->

A **Fila** da página Torneios guarda torneios a jogar um depois do outro: quando um termina sozinho, o seguinte começa
(não depois de uma parada ou de um erro, nem enquanto *Pausar tudo* segura a fila). Com *Iniciar quando houver
núcleos livres*, o seguinte começa ao lado dos que estão em jogo assim que o orçamento de núcleos passa do que eles
podem usar, cada um no seu paralelismo. Eles podem ser reordenados ou removidos, e o primeiro pode ser iniciado agora
quando nada está rodando. A página Torneios diz quando o torneio em andamento termina (*Termina por volta de HH:MM (em
…)*) e quando a fila inteira termina, cada torneio da fila com a duração e, enquanto as durações anteriores são
conhecidas, quando ele começa; os torneios cuja duração não pode ser conhecida (um SPRT sem máximo, nós ou
profundidade por lance) são contados à parte.

**Relançar com…** num match terminado (no cabeçalho dele, ou em *Últimos concluídos* na página Torneios) o joga de novo
com outro engine A, normalmente a versão seguinte, contra o mesmo engine B, com as outras configurações do match (as
da página *Novo torneio* para um match iniciado por uma versão anterior, que não as guardava).

**Clonar** (no cabeçalho de um torneio, em *Últimos concluídos* e em *Todos os torneios* na página Torneios) abre a
página *Novo torneio* preenchida com a configuração desse torneio, seja qual for o formato: os participantes com as
configurações próprias deles, o controle de tempo, as aberturas, a adjudicação e o resto, cada valor como foi jogado.
Os perfis dele aparecem pelo nome, e um perfil alterado desde então é marcado como mudado para este torneio. Mude o que
deve ser diferente (outro controle de tempo, a próxima versão de um engine, outro livro) e depois **Iniciar** ou
*Adicionar à fila*. Um torneio ainda em andamento também pode ser clonado; um iniciado por uma versão anterior, que não
guardava a configuração, não.

### Verificar os finais com as tablebases
<!-- en: checking-the-endgames-against-the-tables fb5b1e89 -->

O menu de um torneio terminado, com um clique direito no cabeçalho dele ou na linha dele na página Torneios (ou
**Ctrl+K**), tem *Verificar os finais com as tablebases*: as partidas que chegaram a sete peças ou menos, cada
resultado comparado com o que as tablebases dizem. A resposta chega num cartão sob o cabeçalho do torneio, “12 partidas
chegaram a sete peças ou menos: 3 vitórias deixadas escapar (Alpha: 2, Bravo: 1), 1 posição perdida segurada, 2
empates adjudicados em posição ganha”, com uma linha para cada achado, e *Abrir* mostra a partida dele na aba
*Partidas*, no lance em questão:

- **uma vitória deixada escapar**: um lance de um engine depois do qual as tablebases não lhe dão mais a vitória (um
  empate, ou a vitória do outro lado); **um empate deixado escapar**: um lance de um engine depois do qual elas dão a
  vitória ao outro lado;
- **uma posição perdida segurada**: uma partida empatada pelas regras (uma tripla repetição, a regra dos 50 lances)
  enquanto as tablebases ainda dão a vitória a um lado no fim dela;
- **um empate adjudicado em posição ganha**, pela regra de empate do torneio ou pelo limite de lances dele, e **uma
  vitória adjudicada contra as tablebases**, pela regra de abandono dele. A própria adjudicação das tablebases
  concorda com elas; uma partida perdida por tempo, por um lance ilegal ou por um crash é julgada só pelos lances.

Algumas posições por partida são consultadas: a primeira que as tablebases sabem dizer e a última, e, quando os
veredictos delas diferem, uma bisseção entre elas até o lance que o mudou (cerca de dez posições para um final longo).
Primeiro as suas tablebases no disco (veja [Tablebases para os finais](#tablebases-para-os-finais)), depois as
respostas que o Lichess deu antes, guardadas no seu perfil, depois as tablebases de 7 peças do Lichess para o resto,
uma vez autorizadas: para esta verificação, sempre, ou agora não (o FEN de cada posição vai para
tablebase.lichess.ovh, sem conta), um pedido de cada vez, com cada resposta guardada para sempre. Sem elas, as partidas
que as tablebases do seu disco não sabem dizer contam como sem julgamento. Nada da página do torneio muda antes do
clique.

## Ratings
<!-- en: ratings 3e4be48f -->

A página **Ratings** calcula ratings de máxima verossimilhança (o modelo logístico, empates como meio ponto, como o
Ordo faz por padrão) sobre todas as partidas de todos os torneios do perfil, e dos arquivos PGN importados. Os
engines são identificados pelo nome. As partidas contadas podem ser restringidas no topo da página, para todas as
abas:

- um controle de tempo, um grupo da biblioteca de engines (as partidas entre os engines dele), os últimos 30 ou 365
  dias;
- *Partidas importadas*: as partidas dos arquivos PGN listados em *Arquivos PGN…* (o download de uma lista de
  rating, as partidas de outro programa), lidas dos cabeçalhos; os engines delas são reconhecidos pelos nomes que o
  PGN lhes dá, e um nome que é o de um engine da biblioteca, sem contar maiúsculas e espaços ("stockfish  17" para
  "Stockfish 17"), é esse engine: as partidas dele contam como as do engine e o Elo de referência dele pode
  ancorá-las. Nada mais aproximado é aplicado sozinho: "Stockfish 17 64-bit" continua um engine separado até você
  dizer qual engine ele é em *Jogadores PGN…* (ao lado da contagem de engines da biblioteca, ou em *Arquivos PGN…*).
  Essa janela lista os jogadores que não são um engine da biblioteca pelo nome, com uma busca: para cada um, *Uma
  engine à parte* (o padrão) ou um engine da biblioteca. Um nome que dois engines da biblioteca compartilham, sem
  contar maiúsculas, aparece na cor de aviso para você escolher; um engine provável (o nome dele começa o do jogador)
  é sugerido como *Talvez …?*, nunca aplicado. A janela abre sozinha depois que um arquivo PGN é adicionado, quando há
  algo a decidir. As escolhas, incluindo a de um engine à parte, são guardadas com o engine (elas acompanham uma
  renomeação) e valem para todo arquivo PGN e para as listas de rating importadas para o Elo de referência; as
  partidas são relidas com elas quando a janela é fechada. A lista de rating diz quantos engines da biblioteca os
  arquivos PGN contêm, e a dica dela, quais;
- *Âncora*: a média em 0, ou um engine num rating fixo (por padrão, o primeiro engine com um Elo de referência).

### Lista de rating
<!-- en: rating-list c726b55e -->

A lista, com um número mínimo de partidas. Além do Elo, do ± e das partidas, cada engine mostra a pontuação, as
vitórias (+), os empates (=) e as derrotas (−), a taxa de empates, *Adv.*: o rating médio dos adversários que
enfrentou, partida a partida, *LOS*: a probabilidade de ele ser mais forte que o engine seguinte da lista, a partir
dos dois ratings e da covariância dos erros deles (aproximada acima de 1000 engines, como diz a dica), e *Diferença*:
o Elo dele acima do engine seguinte. Um clique no cabeçalho de uma coluna ordena por ela (# mantém a posição por
rating); um clique direito mostra ou oculta colunas (*Diferença* começa oculta). Um clique num engine abre a ficha
dele.

*Copiar* como texto ou BBCode, com *Com cabeçalho* para pôr acima da lista o cabeçalho descrito abaixo.
*Exportar…*: CSV com todas as colunas; uma página HTML (clara ou escura) e Markdown (uma tabela que o GitHub e os
fóruns mostram), as duas começando com um cabeçalho que diz como a lista foi feita: os torneios e os arquivos PGN
contados, as partidas com as vitórias das Brancas e das Pretas, os empates e a pontuação das Brancas, a âncora, os
filtros, o número mínimo de partidas, a data e a versão; e *Partidas para Ordo…*: as partidas contadas como um PGN só
de cabeçalhos, que o Ordo e o BayesElo leem (`ordo -p ratings.pgn -o ratings.txt`).

### Ficha do engine
<!-- en: engine-card 80442e81 -->

A ficha de um engine: o rating, os resultados no total e por controle de tempo, as perdas por tempo, os crashes e os
lances ilegais (cada partida abre no seu torneio), os torneios dele (cada um abre), a profundidade média, o tempo por
lance e o NPS lidos dos comentários dos lances, e o rating depois de cada torneio. A página *Engines* leva a ela com
*Resultados dele…*.

### Confronto direto
<!-- en: head-to-head 1021ba2f -->

Dois engines um contra o outro: o placar, o Elo e o LOS, as contagens pentanomiais dos pares de que eles jogaram as
duas partidas, por controle de tempo e por torneio, as partidas deles (cada uma abre no seu torneio) e *Exportar as
partidas…*.

### Progresso
<!-- en: progress e2ea28fc -->

O rating dos engines marcados depois de cada torneio que jogaram, num eixo de tempo: as versões de um engine lado a
lado.

## Transmissão
<!-- en: broadcast c2f489e7 -->

A aba *Transmissão* de um torneio em andamento o publica enquanto ele é jogado; o instantâneo é atualizado duas vezes
por segundo. *Partida mostrada* escolhe a partida enviada ao TLCS e à página web: automática, ou a escolhida na aba
*Ao vivo*.

### Arquivos ao vivo
<!-- en: live-files 09341896 -->

Gravados de forma atômica numa pasta de sua escolha, para publicar em qualquer lugar (FTP, rsync, um site):
`live.pgn` (as partidas em andamento), `standings.html` (classificação e tabela cruzada), `tournament.json` (tudo,
para scripts).

### Servidor TLCS
<!-- en: tlcs-server 712f28cb -->

Porta UDP, 16001 por padrão: o protocolo do Tom's Live Chess Server, para que o TLCV e outros visualizadores TLCS
possam acompanhar o torneio (tabuleiro, relógios, PV, tabela cruzada e as partidas jogadas). Ele é testado com o
node-tlcv. *Uma porta por partida* coloca cada partida simultânea numa porta própria: a partida #1 da aba *Ao vivo*
na porta UDP, a #2 na seguinte, e assim por diante. Cada porta abre quando a partida dela começa, com os próprios
limites de clientes e logons, e recebe a tabela cruzada depois de cada partida; *Partida mostrada* então não se
aplica.

### Página web
<!-- en: web-page bc743ffc -->

Porta TCP: uma página servida pelo próprio RookStudio, para qualquer navegador da rede, somente leitura e
atualizada a cada segundo. A partida acompanhada (a primeira em andamento, ou a clicada) fica no meio: o tabuleiro com
o último lance, um rei em xeque, as coordenadas e as setas; o relógio de cada jogador em letras grandes; a avaliação
de cada engine em letras grandes com quem está pensando, a busca dele em blocos (profundidade/profundidade seletiva,
nós, velocidade, tempo, acessos às tablebases, hash) e a linha de jogo dele; e os lances, com os lances de livro em
itálico. Percorra os lances com as setas sob o tabuleiro ou as teclas ← → (▶ depois do último lance volta à partida
em curso), gire o tabuleiro com ⇅ ou F, e copie o PGN da partida ou o FEN da posição.

Ao lado da partida, abas mostram a classificação e a tabela cruzada, os gráficos da partida acompanhada, a busca
média por lance de cada engine com as anomalias dela, as próximas partidas do calendário (um suíço ou um mata-mata
emparceira as rodadas seguintes à medida que avança), as estatísticas e anomalias das partidas jogadas, e o evento.
Todas as partidas em andamento são mostradas abaixo, com uma pequena barra de avaliação ao lado de cada jogador.
*Moves* alterna os lances entre letras (Nf3) e figuras (♘f3), e o tema segue o sistema ou é fixado em claro ou
escuro; o navegador lembra essas escolhas. A página não carrega nada de outro lugar e funciona em celulares.
*Download the games (PGN)* dá o arquivo PGN do torneio, até a última partida registrada. `state.json`, que a página
lê, contém tudo isso para scripts. Os logos dos engines (veja [Aparência](#aparência)) aparecem ao lado dos nomes,
como pequenas imagens PNG que o programa gera a partir deles e serve ele mesmo; a página só conhece os dos engines do
torneio.

### lichess
<!-- en: lichess 920e12d1 -->

Uma transmissão do lichess, com o tabuleiro, a barra de avaliação e o chat do lichess, para qualquer pessoa na
internet. Ela precisa de um token de API pessoal com o escopo `study:write` (*Criar um token no lichess…*), guardado
só em `settings.json` no perfil, salvo ao sair do campo. Sem uma rodada indicada, é criada uma transmissão com o nome
do torneio, não listada a menos que *Listada entre as transmissões do lichess* esteja marcado; o link dela é mostrado
assim que ela entra no ar. Do contrário, as partidas vão para a rodada cuja URL ou id é dado (uma transmissão
alimentada por envios, não por uma URL de origem). As partidas em andamento são enviadas a cada 8 segundos com os
relógios, e cada partida terminada uma vez; uma rodada comporta 64 partidas, depois do que é criada a rodada seguinte
da mesma transmissão. Só as partidas terminadas depois que ela foi ligada são enviadas; `lichess.json` na pasta do
torneio lembra para onde elas foram, então um torneio retomado continua a mesma transmissão. O lichess só guarda os
relógios do que recebe (ele descarta o `[%eval]` e o texto dos comentários dos lances): a barra de avaliação é a
dele, e as avaliações dos engines não aparecem lá.

A conexão usa o Mbed TLS, embutido no programa, e só confia nos certificados raiz que assinam o lichess.org (Google
Trust Services) e nos do Let's Encrypt (além dos do GitHub, para os engines, e dos da Amazon, que assinam os do Hugging
Face, para os modelos do Maia-3 e o do assistente). Ela passa pelo proxy HTTP que `HTTPS_PROXY` (ou `ALL_PROXY`) indica,
como `http://proxy.example:3128` ou `http://user:password@proxy.example:3128`, exceto para os hosts de `NO_PROXY`;
também no Windows o proxy vem dessas variáveis, não das configurações do sistema. Proxies SOCKS não são suportados.

### Sua própria transmissão no Lichess
<!-- en: your-own-lichess-broadcast 114edd02 -->

*Transmitir no Lichess…*, no cabeçalho de um torneio que é jogado nesta máquina, abre um painel: o nome da transmissão
(o do torneio no início), não listada (para quem tem o link) a menos que você escolha *Pública: listada no Lichess*,
e o que vai para o Lichess: o nome, o formato e o controle de tempo do torneio, e o PGN de cada partida. *Criar a
transmissão* pede à sua conta vinculada mais uma permissão na primeira vez, a de criar estudos e transmissões (a
página do Lichess se abre para isso), ou vincula a conta com ela; o token colado no cartão do lichess acima serve
quando nenhuma conta está vinculada.
Depois as partidas vão para a transmissão como descrito acima, e um aviso sob o cabeçalho diz quantas foram enviadas e
quando foi a última, com *Abrir em lichess.org* e *Parar*.

### Um match por equipes no ar
<!-- en: a-team-match-on-the-air fd32027f -->

Um match por equipes mostra o placar das equipes em toda parte: no cabeçalho da página web e acima da classificação
dela (com a pontuação % da equipe A, Elo ± e LOS), em `standings.html` (as equipes, depois os engines de cada equipe
contra os da outra), em `tournament.json` e `state.json` (`teams`, `team_elo`, `team_elo_error`, `team_los`), e na
tabela cruzada do TLCS, como uma linha sob a tabela ("Lynx 17½ - 18½ Otter · 48.6 % · Elo -9.7 ± 31.2"). As partidas
dele levam as tags `WhiteTeam` e `BlackTeam` nos arquivos PGN, que as exportações mantêm.

### Pôr a página web na internet
<!-- en: putting-the-web-page-on-the-internet ec2bc274 -->

A página web pode ser acompanhada de qualquer lugar sem abrir uma porta no roteador: marque *Publicar na internet* em
*Página web* na aba *Transmissão*. Enquanto um torneio roda, o RookStudio abre um túnel SSH (libssh2, embutida no
programa) para um serviço de túnel, que dá à página um endereço https público; não é preciso instalar nada.

- *localhost.run* (o padrão): gratuito, sem conta. Os endereços dele mudam de vez em quando, e a velocidade é
  limitada; a página e o estado dela são enviados comprimidos, então isso não importa muito. A chave de host dele é
  conhecida do RookStudio: uma conexão com qualquer outra coisa é recusada.
- *Outro servidor SSH*: o host, a porta e o usuário dele, e a porta que ele abre para a página (como
  `ssh -R REMOTE_PORT:localhost:PORT user@host` pediria; 0 deixa o servidor escolher). Só podem ser usados servidores
  que deixam o usuário entrar sem chave nem senha (autenticação "none"), e eles precisam oferecer curve25519-sha256,
  uma chave de host RSA de 2048 a 4096 bits, e AES (GCM ou CTR). A chave do servidor é aceita na primeira vez e
  guardada no perfil (`known_hosts.json`); se ela mudar, o túnel para e avisa, e *Confiar na nova chave* serve para
  quando o dono do servidor confirma que ela mudou.

A aba mostra o estado (conectando, no ar com o número de conexões, reconectando, ou um erro) e, quando conhecido, o
endereço público com *Copiar*, *Abrir* (para ver a página como os espectadores a veem) e um QR code para um celular
(clique nele para ampliar). O túnel se reconecta sozinho depois de uma falha, esperando um pouco mais a cada vez, e
mostra o novo endereço se ele mudou. Ele para com a página web ou com o torneio.

Outros túneis também funcionam, iniciados separadamente: com o da Cloudflare, por exemplo, ligue a página web (porta
8080 aqui) e rode `cloudflared tunnel --url http://localhost:8080`; ele mostra um endereço como
`https://some-words.trycloudflare.com`. O ngrok, o tailscale funnel ou um proxy reverso como o nginx, também sob um
caminho próprio (`location /live/ { proxy_pass http://localhost:8080/; }`), funcionam do mesmo jeito.

A página é somente leitura: ela só responde a requisições GET da página, do estado dela e do arquivo PGN, nunca de um
arquivo que uma requisição nomeie, e nada nela altera o torneio. Cada requisição é respondida separadamente, no máximo
32 ao mesmo tempo, e precisa chegar em até um segundo e ser respondida em até dez, então um visitante lento ou calado
não segura ninguém; atrás do túnel, a conexão de cada espectador conta como uma delas: 40 são retransmitidas ao mesmo
tempo, outras tantas esperam a vez, e as seguintes são recusadas; um espectador que envia mais do que a página aceita
é desconectado sozinho. Dois downloads do arquivo PGN rodam ao mesmo tempo, e o seguinte é convidado a voltar um
instante depois. O estado nunca é guardado em cache, nem pelo túnel, então os espectadores veem as partidas à medida
que avançam; a página é guardada pelo navegador e verificada de novo a cada carregamento. Os espectadores mostrados na
aba *Transmissão* são contados a partir das requisições que as páginas fazem, então a contagem está certa também
atrás de um túnel.

Os espectadores veem o nome do torneio, os nomes dos engines, os ratings, as buscas e as anomalias deles, as aberturas
e o arquivo PGN das partidas jogadas. As pastas e os arquivos dos engines continuam privados. Em modo headless:

```
rookstudio --run FOLDER --tunnel                      # localhost.run, the address printed on the console
rookstudio --run FOLDER --web 8080 --tunnel ssh://user@host[:port][/remote_port]
```

### Onde os espectadores conversam
<!-- en: where-the-viewers-talk e66bf5c5 -->

A página não tem chat próprio; ela aponta para onde a conversa acontece. Um *Link do chat* em *Página web* (um
convite do Discord, um canal da Twitch, um tópico de fórum; só https, qualquer outra coisa é recusada com uma mensagem
sob o campo) coloca no cabeçalho da página um botão *Chat* que o abre numa nova aba. Enquanto as partidas são enviadas
ao lichess, a página também tem um link para a rodada do lichess, que tem o próprio chat.

Um *ID do servidor do Discord* acrescenta uma aba *Discord* ao lado de *Event*, com o widget de servidor do próprio
Discord no tema claro ou escuro da página: o nome do servidor, os membros online, os canais de voz e um botão
*Entrar*, não as mensagens. O dono do servidor o ativa em Configurações do servidor, Widget ("Ativar widget do
servidor"), que também mostra o ID do servidor para copiar (17 a 20 dígitos); com o Modo desenvolvedor ligado, um
clique direito no ícone do servidor também dá *Copiar ID do servidor*. O widget só é carregado de discord.com quando
um espectador abre a aba, e o Discord então vê a visita desse espectador (o endereço, o navegador, o login do Discord
se ele tiver um); sem um ID, a página não contata ninguém além do RookStudio. Os links do chat e do lichess não
enviam nada até um espectador clicar neles, e então nenhum referrer. Um arquivo de configuração rodado em modo
headless (`--run SETUP.json`) pega os dois de `web_chat_link` e `web_discord_id`.

## Modo headless
<!-- en: headless-mode a3cec26b -->

```
rookstudio --run TOURNAMENT_FOLDER     # resume a tournament
rookstudio --run SETUP.json            # create one from a setup or template file, with the profile's engines
```

Nenhuma janela é aberta; a versão, depois o progresso, são mostrados no console, com as tentativas de um engine que
não consegue iniciar, o engine posto de lado (com o log do engine) ou de volta, como na janela, e a classificação a
cada 20 partidas e no fim (um match por equipes: os placares das equipes, depois os engines de cada equipe contra os
da outra), a de um torneio terminando com a linha das cópias da classificação (partidas, empates, controle de tempo,
livro e evento). **Ctrl+C** para depois das partidas em andamento, e o torneio pode ser retomado mais tarde, pela
linha de comando ou pela interface gráfica. Códigos de saída: 0 terminado, 1 erro durante o jogo, 2 nada para rodar,
3 parado antes do fim (por Ctrl+C, ou sem nada restante para jogar sem um engine que não consegue iniciar). O
orçamento de memória e as GPUs das **Preferências** do perfil também se aplicam a ele.

`--detach` o joga em segundo plano: o comando retorna imediatamente, e o torneio continua sem terminal; a janela o
mostra (ela se conecta a ele) quando abre com o mesmo perfil, e `--attach` conversa com ele:

```
rookstudio --run FOLDER --detach         # in the background, on a local socket
rookstudio --attach FOLDER               # its control channel on the standard input and output
```

A janela comanda cada torneio do mesmo jeito: `--run FOLDER --control socket` (ou `--control stdio`) o joga sem
mostrar nada, trocando linhas JSON com a janela: os eventos do torneio (o estado, cada linha do diário, as partidas em
andamento lance a lance, cada partida registrada, o log, o fim) e os comandos da janela (pausar, retomar, parar,
alterações, o fim de uma partida, a parcela da máquina com `--allowance THREADS:MEMORY_MB:GPUS:ONE`). A primeira
linha em cada sentido é um hello, `{"hello": {"protocol": 1, ...}}`; um script via `--attach` recebe o hello e os
eventos do torneio, e pode enviar comandos como `{"c": "pause"}`. Uma janela (ou um script) por vez conversa com um
torneio; `--attach` o solta quando a entrada padrão dele termina ou a saída dele não é mais lida, de modo que um
script mantenha a entrada aberta enquanto lê as respostas.

O torneio pode ser transmitido ao mesmo tempo, como pela aba *Transmissão*:

```
rookstudio --run FOLDER --tlcs 16001             # a TLCS server on UDP port 16001
rookstudio --run FOLDER --tlcs 16001 --tlcs-lanes  # one port per game: 16001, 16002…
rookstudio --run FOLDER --web 8080               # the web page on http://<this machine>:8080/
rookstudio --run FOLDER --tunnel                # the web page on the internet (serves it too, --web's port or 8080)
rookstudio --run FOLDER --live-files [DIR]       # live.pgn, standings.html, tournament.json ("live" by default)
rookstudio --run FOLDER --lichess new            # a new lichess broadcast; or --lichess ROUND_URL|ROUND_ID
```

`--lichess` pega o token da variável de ambiente `FCG_LICHESS_TOKEN`, ou o do perfil.

As opções podem ser combinadas. Um arquivo de configuração salvo com a transmissão ligada transmite do mesmo jeito
sem elas. Para espectadores fora da rede local, abra as portas no roteador: o TLCV e o node-tlcv se conectam à porta
TLCS. Para a página web, um túnel evita abrir uma porta (veja [Pôr a página web na
internet](#pôr-a-página-web-na-internet)).

## Máquinas
<!-- en: machines 4d8fbfef -->

Outros computadores para rodar torneios: uma máquina de testes, um servidor, um segundo PC. **Preferências** >
*Máquinas* os lista. Uma máquina é acessada por SSH: nada precisa ser aberto nela além do servidor SSH, e o programa
não guarda nenhum segredo.

### Adicionar uma máquina
<!-- en: adding-a-machine 61cfa111 -->

*Adicionar uma máquina*, depois na ficha dela:

- *Nome*, *Host* (o nome dela na rede, ou o endereço), *Porta* (22) e *Usuário*, a conta com que os torneios dela
  rodam;
- *Entrar com*: o *Agente SSH* (ssh-agent no Linux e no macOS, Pageant ou o serviço *OpenSSH Authentication Agent*
  no Windows; adicione a sua chave a ele com `ssh-add`), ou um *Arquivo de chave*, RSA ou Ed25519
  (`~/.ssh/id_ed25519`). A frase-senha de um arquivo de chave é pedida uma vez por sessão: ela fica na memória e nunca
  é gravada em lugar nenhum. A máquina precisa conhecer a chave: a metade pública dela (`id_ed25519.pub`) vai em
  `~/.ssh/authorized_keys` na máquina (`ssh-copy-id user@host` a coloca lá), ou, para um administrador de uma máquina
  Windows, em `C:\ProgramData\ssh\administrators_authorized_keys`;
- *Pasta lá*: a pasta do RookStudio na máquina, para o programa, os torneios, os livros e as tablebases, relativa
  à pasta pessoal do usuário (`rookstudio` por padrão) ou absoluta (`/srv/fcg`, `D:\fcg`);
- *Orçamento*: os núcleos e a memória que os torneios da máquina, e os engines dos torneios deste computador que rodam
  lá, podem usar ao mesmo tempo; 0 pega o que o teste encontrou, todas as threads menos uma e 80 % da memória.

*Testar a conexão* entra na máquina, depois informa o sistema, as threads, a memória, o espaço livre onde está a
pasta dela, e se o RookStudio está instalado lá, em qual versão. A primeira conexão mostra a chave de host da
máquina (a impressão digital SHA256 dela) e confia nela a partir daí (`known_hosts.json` no perfil, o mesmo do túnel
da transmissão). Quando a chave muda mais tarde, nada é enviado e a ficha avisa, com *Confiar na nova chave* para uma
máquina que foi reinstalada. Toda falha nomeia a máquina e o que fazer: o host que não pode ser alcançado, uma chave
que a máquina recusa (e para onde vai a metade pública dela), uma frase-senha errada, nenhum agente rodando.

*Instalar o RookStudio* (*Atualizar o RookStudio* depois que ele está lá) copia o programa para a pasta da
máquina por SFTP, depois verifica se ele inicia lá (`rookstudio --version`). Ele copia este programa quando a
máquina roda o mesmo sistema (Linux x86-64 para Linux x86-64); para outro, uma máquina Windows a partir do Linux, por
exemplo, baixe a versão para esse sistema e escolha o programa dela na ficha (*RookStudio para Windows x86_64*).
Uma cópia interrompida pela rede continua de onde parou.

### Engines numa máquina
<!-- en: engines-on-a-machine 4b00e462 -->

*Motores nesta máquina*: os engines da biblioteca que a máquina tem, cada um com o caminho lá
(`/opt/engines/stockfish`, `C:\Engines\sf.exe`). *Verificar os motores* verifica cada caminho: o programa está lá,
pode ser executado e responde a `uci` (`xboard` para um engine WinBoard) em até 10 segundos. A marca ao lado, e a
dica dela, dizem o que foi encontrado: o nome do engine, ou por que ele não roda (ausente, não executável, feito para
outro sistema, mudo).

Um engine ausente na máquina é copiado para lá com *Copiar…* na linha dele (ou *Copiar \<engine\> para \<máquina\>* na
paleta de comandos, ou o botão de um início recusado porque um engine não tem caminho lá). O painel que abre diz
primeiro o que vai: o programa, o tamanho e o sistema para o qual ele foi compilado, lido dos primeiros bytes dele (um
programa Windows, um Linux ou macOS, universal ou não, ou um script). Um programa que a máquina não pode rodar é
recusado antes de qualquer envio, dizendo qual compilação escolher: "Alpha é um programa Windows; tc-box roda Linux:
escolha a compilação Linux de Alpha". A arquitetura também conta (x86-64 ou arm64); uma compilação x86-64 num Mac
arm64 só roda sob o Rosetta, e um formato que o programa não conhece é copiado mesmo assim: os dois casos são
avisados, não recusados. Um script só vai para uma máquina Linux ou macOS, e só quando o interpretador da primeira
linha dele (`python3`, `/bin/sh`) está lá. *Escolher a compilação \<sistema\> de \<engine\>…* pega outro arquivo deste
computador, a compilação Windows do engine, por exemplo, verifica-o do mesmo jeito, e o guarda para aquela máquina: as
comparações e substituições seguintes o usam, não o programa da biblioteca.

*Com a pasta* copia a pasta inteira do engine junto com o programa (a pasta de trabalho dele, ou a pasta do
programa), para um engine que precisa de arquivos ao lado: as redes, um livro. O painel conta primeiro os arquivos e
o tamanho deles, e nomeia as opções do engine que apontam para dentro dela (`EvalFile` de uma rede): num torneio na
máquina, elas apontam para a cópia lá, e a pasta é a pasta de trabalho do engine. Uma pasta de mais de 2000 arquivos
não é oferecida (um programa em `/usr/bin` não deve ser copiado com a pasta), uma pasta `.git` fica de fora, e para
uma máquina Windows um nome de arquivo que o Windows não aceita (`:`, `*`, `?`, um ponto no fim, `CON`, `NUL`...) é
nomeado e impede a cópia antes de ela começar. Os arquivos são copiados como estão, finais de linha incluídos.

*Copiar* envia os arquivos por SFTP para `engines/<engine>/` na pasta da máquina, em segundo plano com o tempo
restante e *Cancelar*, retomado de onde parou depois de uma interrupção; o SHA-256 de cada arquivo é comparado com o
deste computador depois da cópia, e os arquivos que já estão lá e são iguais não são enviados de novo. No Windows, o
programa mantém ou recebe o `.exe`; nos outros sistemas, ele se torna executável (`chmod 755`). Depois, o caminho do
engine na máquina é definido como a cópia e verificado como *Verificar os motores* faz. Num Mac, um programa copiado
de outro computador que não inicia pode precisar de uma assinatura ou de sair da quarentena: a mensagem dá os dois
comandos a rodar lá (`codesign -s -` e `xattr -d com.apple.quarantine`); o programa não os roda por conta própria.

A coluna *Compilação* compara o engine de lá com o deste computador, pelo SHA-256 (*Verificar os motores* e
*Comparar* fazem isso, com o hash do programa deste computador calculado uma vez até ele mudar): *mesma compilação
que este computador*, ou *outra compilação lá*, com *Substituir pelo deste computador*. Substituir copia o programa
deste computador para a pasta do engine na pasta da máquina e aponta o engine para lá: um programa em outro lugar da
máquina (`/opt/engines/stockfish`) nunca é sobrescrito, ele fica como estava.

### Livros e tablebases numa máquina
<!-- en: books-and-tablebases-on-a-machine 8542f2e7 -->

*Verificar o que a configuração usa* compara o livro de aberturas e os livros próprios dos participantes da
configuração com a pasta de livros da máquina, por tamanho e SHA-256 (um livro com o mesmo nome mas outro conteúdo não
é o mesmo livro), e os arquivos Syzygy da configuração de no máximo 6 peças com a pasta de tablebases da máquina, por
nome e tamanho. *Enviar os arquivos ausentes* copia o que falta ou é diferente, em segundo plano, com o tempo
restante; cada livro é verificado pelo hash depois de copiado, cada tabela pelo tamanho, e uma cópia interrompida é
retomada. As tabelas de 7 peças não são oferecidas: elas ocupam terabytes. Um torneio não começa numa máquina sem o
livro dele; tablebases ausentes são um aviso (a adjudicação e os engines se viram sem elas).

### Um torneio numa máquina
<!-- en: a-tournament-on-a-machine 9c52bc25 -->

Na configuração, *Jogar em* (em *Paralelismo*) escolhe onde o torneio é jogado: *Este computador*, ou uma máquina.
*Iniciar* então o prepara lá: o RookStudio precisa estar instalado lá nesta versão (senão, *Atualizar o
RookStudio*), todo engine precisa ter o caminho dele na máquina (senão, o início oferece *Copiar \<engine\> para
\<máquina\>…*), e os livros da configuração precisam estar na pasta de livros dela (senão, o início diz qual falta, e
*Enviar os arquivos ausentes* o coloca lá); tablebases ausentes são só um aviso. O torneio recebe a sua pasta em
`tournaments/` da pasta da máquina, com os engines, os livros e as tablebases nos caminhos deles lá, e o processo dele
inicia lá fora da sessão SSH (`rookstudio --run <folder> --detach`): ele continua jogando aconteça o que acontecer
com a janela ou com a rede. A janela o acompanha como um torneio deste computador: Ao vivo, Partidas, a
classificação, pausar, parar e as alterações, pelo canal de controle do processo dele
(`rookstudio --attach <folder>` via SSH).

O cartão dele na página Torneios diz *Em \<máquina\>*, e *Conectando a \<máquina\>…* enquanto a conexão está cortada: a
janela se reconecta sozinha, esperando um pouco mais depois de cada falha, e retoma os eventos de onde a cópia dela
parou. O diário e os arquivos PGN são copiados de volta para a pasta do torneio aqui à medida que crescem, a cada
poucos segundos, para que os Ratings, as exportações e o checklist do envio os leiam; a pasta da máquina continua
sendo a referência (`machine.json` aqui diz qual máquina e qual pasta). Fechar a janela o deixa jogando lá; a próxima
inicialização o mostra de novo. *Retomar* um torneio interrompido de uma máquina o retoma lá. O orçamento da máquina
(os núcleos e a memória dela) é dividido pelos torneios dela, à parte dos deste computador. Um torneio é jogado numa
só máquina: as partidas dele não são distribuídas entre várias.

Uma máquina precisa de um servidor OpenSSH (Linux, macOS, BSD; Windows 10 1809 e posteriores), com uma chave de host RSA
ou Ed25519 e SFTP, os dois presentes por padrão. Os comandos passam pelo `sh`, qualquer que seja o shell do usuário
(fish ou csh servem), e pelo cmd no Windows, o shell padrão do servidor OpenSSH dele.

### Engines jogados a partir deste computador
<!-- en: engines-played-from-this-computer 6334eb13 -->

Um engine da biblioteca pode rodar numa máquina enquanto o torneio é jogado aqui: um engine de GPU na máquina com a GPU,
um engine compilado para outro sistema, uma máquina reservada para um engine. Na ficha dele, *Roda em* escolhe *Este
computador* ou uma máquina; *Programa lá* e *Pasta de trabalho lá* são então caminhos na máquina (vazio: a pasta do
programa lá), e os botões *…*, incluídos os das opções que nomeiam um arquivo, navegam pelos arquivos da máquina. Quando
há máquinas, *Adicionar…* oferece *Um programa em \<máquina\>…*, *Importar…* oferece *Todos os engines de uma pasta em
\<máquina\>…*, e o *Adicionar um motor…* da máquina oferece *Um programa de lá…*. O engine é lido, verificado e jogado
no console, no teste rápido e nos torneios como um engine deste computador. O caminho dele é também o da lista de
engines da máquina, e o SHA-256 do programa dele lá diz quando ele foi recompilado (Δ, lido de novo).

A máquina precisa ter sido testada uma vez (*Testar a conexão*), para que a chave de host dela seja conhecida: um engine
nunca se conecta a uma máquina cuja chave não foi mostrada e aceita como confiável. A frase-senha da chave, se ela tiver
uma, é pedida uma vez por sessão, antes da primeira leitura ou do início, e fica na memória: o processo do torneio a
recebe da janela e a guarda, para que o torneio continue jogando depois que a janela fecha. `--run` num terminal não a
pede: use o agente SSH lá.

Cada engine é iniciado por meio de um retransmissor, `rookstudio --remote-engine <key>`, servido pelo processo que o
joga: uma conexão SSH com a máquina para no máximo dez engines (o `MaxSessions` de um servidor OpenSSH), cada engine
iniciado a partir da pasta dele lá. Um engine cujo retransmissor termina é encerrado lá também, pelo id do processo
dele, quando não termina sozinho (no Windows, junto com o cmd que o iniciou, cujo id o PowerShell informa).

*Verificar* mede o tempo de ida e volta até a máquina, a mediana de alguns `isready`. O relógio o conta: o resumo da
configuração avisa quando ele passa de 5 % do incremento, ou do tempo por lance quando não há incremento, com *Definir
uma margem de … ms* (o dobro da ida e volta). Uma máquina nunca testada impede o início, e o mesmo faz um torneio que
roda numa máquina diferente da do engine (um torneio que roda na máquina do engine o joga lá como um engine da própria
máquina).

Enquanto o torneio é jogado, a página Torneios tem uma linha *Máquinas* abaixo dos núcleos: cada máquina, conectada e o
que joga lá, ou desde quando ela não responde. Uma máquina que não responde é um item em *Requer atenção*: as partidas
dos engines dela são postas de lado e tentadas de novo, as outras continuam, com *Tentar novamente* e *Testar
\<máquina\>*. Uma partida que um engine perdeu porque a conexão dele caiu (com o fim registrado como desconexão) é
anulada e jogada de novo, registrada no diário com o motivo (`connection to its machine lost: <machine>`); *Saúde* a
conta à parte, não como um crash do engine. Uma máquina desconectada mais de três vezes em uma hora tem os engines dela
postos de lado. Os núcleos, a memória e as GPUs deste computador não contam os engines em máquinas, só os
retransmissores deles: cada engine conta no orçamento da máquina dele, dividido com os torneios que jogam lá, e uma
partida espera enquanto a máquina do engine dela está cheia. A linha *Máquinas* mostra os núcleos em uso do orçamento de
cada máquina.

### Uma máquina Windows
<!-- en: a-windows-machine cd5493d1 -->

O Windows 10 (1809 e posteriores) e o Windows 11 incluem um servidor OpenSSH, não instalado por padrão. No
PowerShell, como administrador:

```powershell
Add-WindowsCapability -Online -Name OpenSSH.Server~~~~0.0.1.0
Start-Service sshd
Set-Service sshd -StartupType Automatic
```

A instalação abre a porta 22 no firewall. Depois coloque a sua chave pública em
`C:\Users\<user>\.ssh\authorized_keys`, ou, para uma conta do grupo Administradores, em
`C:\ProgramData\ssh\administrators_authorized_keys`, que só os Administradores e o SYSTEM podem ler (os grupos são
indicados pelos SIDs, os mesmos em todos os idiomas do Windows):

```powershell
icacls C:\ProgramData\ssh\administrators_authorized_keys /inheritance:r /grant "*S-1-5-32-544:F" /grant "*S-1-5-18:F"
```

Mantenha o cmd como shell do servidor: o RookStudio fala cmd, não PowerShell (se um valor `DefaultShell` foi
definido em `HKEY_LOCAL_MACHINE\SOFTWARE\OpenSSH`, remova-o). Na ficha da máquina, escolha o `rookstudio.exe` da
versão para Windows, depois *Instalar o RookStudio*.

## Arquivos
<!-- en: files d79e45d8 -->

Tudo fica na pasta do perfil: `~/.local/share/rookstudio/` no Linux,
`%APPDATA%\rookstudio\` no Windows, `~/Library/Application Support/rookstudio/` no macOS.
Os arquivos que o programa cria não podem ser alterados por outros usuários, e `settings.json` só pode ser lido pelo
dono assim que contém um token do lichess. **Preferências** mostra a pasta do perfil, com *Abrir a pasta*.

### Modo portátil
<!-- en: portable-mode 228dba26 -->

Com um arquivo chamado `portable` (vazio, sem extensão) ao lado do programa (ao lado de `rookstudio.exe` ou
`rookstudio`, ao lado de `RookStudio.app` no macOS), o perfil passa a ser a pasta `data` ao lado do programa, e
a pasta de torneios padrão é `data/runs`: nada é gravado em outro lugar, exceto nas pastas escolhidas para torneios,
exportações e afins. Os caminhos do que está na pasta do programa (engines, livros, tablebases, suítes de testes, os
arquivos PGN dos ratings e da configuração, as pastas escolhidas) são guardados em relação a ela nos arquivos do
perfil, então a pasta inteira pode ser movida, copiada para outra máquina ou rodada de um pen drive, qualquer que seja
a letra da unidade, e os engines dela são encontrados de novo. **Preferências** diz *Modo portátil* ao lado da pasta
do perfil. Para levar um perfil existente, copie os arquivos dele para `data`. `--profile` ainda escolhe outra pasta,
fora do modo portátil. Um torneio mantém os caminhos dos engines de quando foi criado: retome um torneio inacabado
antes de mover a pasta. No macOS, remova primeiro a quarentena (veja o README): do contrário, o macOS roda o
aplicativo a partir de um lugar temporário, onde o arquivo `portable` não está.

### A pasta do perfil
<!-- en: the-profile-folder 2259128b -->

- `engines.json`: a biblioteca de engines, e `engines.json.bak` a versão anterior dela, lida se a primeira se perder;
- `setup.json`: a última configuração; `profiles.json`: os seus perfis das seções da configuração;
  `templates/*.json`: os modelos salvos; `queue.json`: a fila;
- `book-cache/`: os livros PGN transformados em livros Polyglot para os livros próprios dos participantes (removidos
  depois de 30 dias sem uso);
- `layout.ini`: o layout da janela e os painéis do espaço de trabalho; `layouts.json`: os layouts salvos por nome;
  `rookstudio.log`: o log da última sessão;
- `suite.json`: a última configuração da página Suítes; `suites/<suite>-<date>.json`: as execuções concluídas de
  suítes de testes;
- `board.json`: as configurações da análise e das partidas da página Tabuleiro; `analyses/*.json`: as partidas
  analisadas lance a lance, um arquivo cada; `games/*.pgn`: as partidas jogadas a partir da página Tabuleiro;
- `settings.json`: a pasta dos torneios, quando outra foi escolhida em **Preferências**, *Renderização por software*,
  a pasta de *Todos os engines de uma pasta…*, o testador e o local de *Exportar para uma lista de rating…*, o token
  do lichess, o tamanho e a posição da janela, a largura do painel do guia, o cartão de primeiros passos ocultado, a
  verificação de nova versão (desejada ou não, quando foi feita pela última vez, a versão que encontrou, o aviso
  ocultado), a aparência (cores do tabuleiro, peças, sons dos lances), e o orçamento da máquina (núcleos, memória e
  GPUs para os torneios, *Iniciar quando houver núcleos livres*);
- `logos/`: os logos dos engines, cópias das imagens escolhidas nas fichas deles;
- `machines.json`: as máquinas remotas de **Preferências** (o endereço, a pasta, os orçamentos, os caminhos dos
  engines e o que o último teste encontrou; nenhuma frase-senha), e `known_hosts.json` as chaves de host confiáveis,
  das máquinas e do túnel;
- `running.json`: os torneios em jogo agora, com os pesos, cada um removido quando para; encontrado ao iniciar, ele
  diz o que mostrar de novo (um torneio que continuou sendo jogado sem a janela) ou retomar;
- `runs/`: os torneios, a menos que outra pasta tenha sido escolhida (veja [A pasta de um
  torneio](#a-pasta-de-um-torneio));
- `databases.json`: suas bases, e `databases/` as pastas das que foram criadas aqui (`Name.fcgdb`); `searches.json`:
  as buscas salvas; `repertoires/`: seus repertórios, um arquivo PGN cada;
- `recent.json`: a partida da página Tabuleiro e as partidas recentes, com as alterações ainda não salvas delas;
- `engines/`: os engines populares baixados, cada versão numa pasta própria;
- `assistant.json`: as configurações do assistente, e `models/` o modelo dele;
- `lichess-account.json`: a conta Lichess vinculada, as permissões dela e o token (um arquivo legível só por você);
  `lichess-cache/answers.db`: as respostas das tablebases, da nuvem e do explorador do Lichess, para que uma posição
  seja pedida uma só vez (um banco SQLite; os arquivos de uma versão anterior, um por posição, são lidos uma vez e
  deixados onde estão).

### A pasta de um torneio
<!-- en: a-tournaments-folder 2189632d -->

`runs/<date>_<A>_vs_<B>/` para um match, `runs/<date>_<name>/` para um torneio (em `runs/` ou na pasta escolhida),
uma pasta cada, que pode ser movida, copiada, compactada em zip e enviada:

- `tournament.json`: o formato, os participantes (engines copiados com as opções) e as condições;
- `setup.json`: a configuração da página *Novo torneio* com que ele começou, lida por *Clonar* e *Relançar com…*
  (veja [Fila e relançamento](#fila-e-relançamento)); um torneio iniciado por uma versão anterior não o tem;
- `journal.jsonl`: tudo o que aconteceu desde então, uma linha por evento (pares de partidas iniciados, partidas
  terminadas, alterações, emparceiramentos de suíço e de mata-mata); com os arquivos PGN, é o que uma retomada lê.
  Uma partida está no disco antes da sua linha, então uma queda de energia perde no máximo as partidas em andamento.
  O texto de partidas para o qual nenhuma linha aponta (uma partida descartada por uma alteração enquanto era salva,
  ou deixada por um crash) é substituído por linhas em branco, para que outros visualizadores de PGN só mostrem as
  partidas do torneio;
- `tournament.lock`: mantido pelo programa que joga o torneio; outro programa que abre a pasta só o mostra;
- `<name>.pgn`: comentários dos lances no estilo cutechess / fastchess, `{+0.35/18 1.234s}`, com a pontuação do
  ponto de vista do lado que jogou; as partidas na ordem em que terminaram (o diário encontra cada uma pela posição no
  arquivo; *Exportar tudo* na aba *Partidas*, e o arquivo de *Também adicionar cada partida a*, seguem o calendário);
- `<name>-chessbase.pgn`: `{[%eval 0.35,18] [%clk 0:00:59.200] [%emt 0:00:01.234]}`, com a avaliação do ponto de
  vista das Brancas, como o ChessBase / Fritz e o Lichess a leem;
- `<name>` é o nome do torneio quando ele foi criado (renomeá-lo depois mantém os arquivos), com os caracteres que o
  Windows não permite substituídos por `_` e cortado em 64 bytes; `tournament.json` registra os dois nomes. Um
  torneio sem nome, um mais antigo, ou um match importado da 0.2.x tem `games.pgn` e `games-chessbase.pgn`;
- `lichess.json`: a transmissão e a rodada do lichess para as quais as partidas foram (sem token);
- `processor.tsv`: o tempo de processador que os engines de cada partida usaram, para o *Uso do processador* de um
  torneio retomado;
- `rookstudio.log`: o log dos processos que o jogaram (cada torneio é jogado num processo próprio);
  `control.json`, enquanto um processo o joga: onde está o socket local dele (`control.sock` na pasta, ou na pasta de
  execução do usuário quando esse caminho é longo demais; um named pipe no Windows), e qual processo escuta;
- `logs/game-N.log`: cada linha trocada com os dois engines durante a partida N (o número mostrado na aba
  *Partidas*), com a hora em que foi enviada ou lida (`W>` enviada ao engine das Brancas, `W<` lida da saída dele,
  `W!` lida da saída de erro dele: asserções, mensagens de crash), para as partidas perdidas por tempo, por crash, por
  travamento ou por lance ilegal (ou todas as partidas, se pedido). As 300 primeiras linhas de cada engine e as 5000
  últimas linhas da partida são mantidas, na ordem em que chegaram. É o que o autor de um engine precisa para
  reproduzir um bug. Para um engine WinBoard, ele mostra o lado UCI; `FCG_WB2UCI_LOG` dá o lado WinBoard;
- `logs/start-<engine>.log`: a última tentativa com falha de iniciar um engine que não consegue iniciar: o programa,
  o erro, e as linhas trocadas com os engines daquela partida até então (veja [Um engine que não consegue
  iniciar](#um-engine-que-não-consegue-iniciar)).

Uma pasta recebida de outra pessoa pode ser aberta com segurança: o arquivo de *Também adicionar cada partida a*
precisa ser um arquivo `.pgn` (outro nome é ignorado, com um aviso), e uma pasta cujo diário, arquivos PGN ou arquivo
de bloqueio são links simbólicos não é aberta para gravação, então ela não pode fazer o programa gravar fora dela.
Retomá-la roda os engines que o `tournament.json` dela nomeia, como qualquer torneio faz.

Os matches jogados com a versão 0.2 aparecem na página Torneios: *Importá-los* os transforma em torneios concluídos.

## Linha de comando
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

- `--profile DIR` usa outra pasta de perfil;
- `--autostart` inicia a configuração salva ao iniciar (em vez de retomar o torneio que estava em andamento, veja
  [Pausar, parar e retomar](#pausar-parar-e-retomar));
- `--size WxH` abre a janela nesse tamanho, centralizada, em vez de como foi deixada, e não mexe no tamanho e na
  posição guardados para a próxima inicialização;
- `--software` faz o processador desenhar a janela (o renderizador por software do SDL) em vez do OpenGL, como
  *Renderização por software* em **Preferências** faz, para esta execução (veja [Renderização da
  janela](#renderização-da-janela));
- `--shot` salva uma captura de tela da janela depois do número de segundos dado (5 por padrão), com WINDOW trazida
  para a frente, e sai depois que todas as capturas forem feitas. Pode ser repetido. WINDOW é uma página (`home`,
  `setup`, `engines`, `books`, `board`, `ratings`, `ratings-engine`, `ratings-h2h`, `ratings-progress`, `console`,
  `settings`) ou uma aba (`live`, `games`, `openings`, `standings`, `schedule`, `bracket`, `broadcast`). O mouse é
  ignorado nesse modo e, no Linux, a janela é renderizada fora da tela (nenhuma janela aparece; defina
  `SDL_VIDEODRIVER` para mudar isso); a janela abre no tamanho padrão, ou `--size`, e o tamanho e a posição guardados
  não são alterados;
- `--focus WINDOW` abre essa página ou aba ao iniciar, ou: `engines-card` (a ficha do primeiro engine),
  `engines-refresh` (*Atualizar: os engines novos da pasta*), `engines-ratings=FILE` (a prévia dessa lista de
  rating), `setup-picker` e `setup-suggest` (o filtro da biblioteca com o foco, ou os adversários sugeridos
  selecionados), `setup-open=ROW` e `setup-profiles=ROW` (uma linha da configuração aberta, ou a lista de perfis
  dela: `format`, `time`, `openings`, `adjudication`, `engines`, `concurrency`, `pgn`), `setup-book` (o livro
  próprio do primeiro participante), `submission-export` (*Exportar para uma lista de rating…*), `ratings-players` (a
  janela *Jogadores PGN*), `clone=DIR` (a página *Novo torneio* preenchida por *Clonar* a partir da pasta desse
  torneio), `palette[=TEXT]` (a paleta de comandos, com TEXT digitado nela), `game-menu=N` (o menu da
  partida N na aba *Partidas*, com um resultado escolhido), `end-menu=N` (*Encerrar com um resultado* da partida do
  slot N, a partir de 1), `big-screen[=N]` (a tela grande, da partida do slot N), `live-back=N` (a partida
  acompanhada em *Ao vivo*, N meios-lances para trás), `engines-console` (o console do primeiro engine),
  `board-analyse` (a página Tabuleiro, com análise), `board=FILE` (um arquivo PGN, FEN ou EPD na página Tabuleiro;
  `board-analyse=FILE` analisado, `board-review=FILE` a primeira partida dele analisada lance a lance), `board-edit`
  (o editor de posição), `board-play` e `board-play-start` (uma partida entre os dois primeiros engines, iniciada),
  `machines` (a ficha da primeira máquina remota em **Preferências**; `machines-test` testada, `machines-files` os
  livros e as tablebases da configuração comparados com ela), `guide[=ID]` (o painel do guia, na seção ID),
  `guide-search=TEXT` (o painel do guia, buscando TEXT);
- `--select-game N` abre a partida N (na ordem de término) na aba *Partidas* assim que ela existir;
- `--quit-after SECONDS` para o torneio e sai;
- `--run`, `--detach`, `--attach`, `--control`, `--allowance`: veja [Modo headless](#modo-headless);
- `--version` mostra a versão e o protocolo do canal pelo qual a janela acompanha um torneio remoto (veja
  [Máquinas](#máquinas)), e sai.

## Solução de problemas
<!-- en: troubleshooting e8c4882d -->

### O programa não inicia
<!-- en: the-program-does-not-start dc0a0128 -->

- **O Windows diz que o programa não é seguro, ou um antivírus o remove.** O programa não é assinado, então o Windows
  SmartScreen e alguns antivírus desconfiam dele. *Mais informações*, *Executar assim mesmo* o deixa iniciar; um
  antivírus pode ser configurado para permitir a pasta dele. As versões são compiladas pelo GitHub Actions a partir do
  código-fonte público.
- **O macOS se recusa a abri-lo.** Ele não é assinado por uma conta de desenvolvedor Apple: clique nele com Control
  (clique direito), Abrir, depois Abrir de novo; no macOS 15 e posteriores, tente abri-lo uma vez, depois Ajustes do
  Sistema, Privacidade e Segurança, Abrir Mesmo Assim. Ou rode `xattr -dr com.apple.quarantine` na pasta
  descompactada.
- **Uma mensagem diz que nenhuma forma de desenhar a janela funciona, ou a janela fica preta.** O driver gráfico não
  tem OpenGL 3.2 ou falha: inicie com `--software` (o processador desenha a janela) e, se funcionar, marque
  *Renderização por software* em **Preferências**. No Wayland sem driver gráfico, inicie com `SDL_VIDEODRIVER=x11`.
  Veja [Renderização da janela](#renderização-da-janela).
- **O texto chinês aparece como quadrados.** O chinês precisa de uma fonte do sistema: Microsoft YaHei no Windows,
  Noto Sans CJK ou WenQuanYi no Linux (instale `fonts-noto-cjk` ou similar).

### Um engine não inicia
<!-- en: an-engine-does-not-start 202a67d4 -->

- **A verificação dele falha, ou o torneio dele diz que ele não consegue iniciar.** Leia o erro sob o engine, depois
  o log do engine (*Log do engine*, ou `logs/start-<engine>.log` na pasta do torneio): a saída de erro do engine
  muitas vezes nomeia o arquivo que falta. As causas habituais: o programa foi movido (*Localizar…*), uma rede ou uma
  biblioteca não encontrada (defina a pasta de trabalho, ou `EvalFile`, na ficha dele), um programa compilado para
  outro processador (uma compilação que usa AVX-512 numa máquina sem essa instrução), um início lento (aumente *Tempo
  limite de início* na ficha dele). Veja [Um engine que não consegue iniciar](#um-engine-que-não-consegue-iniciar).
- **Um engine WinBoard não começa das posições do livro.** Um engine de protocolo 1 sem `setboard` só pode começar
  da posição inicial: dê a ele um livro PGN (lances), não um livro EPD. Veja [Engines WinBoard](#engines-winboard).
- **O torneio se recusa a começar: um engine não joga Chess960.** Todo engine precisa ter a opção `UCI_Chess960`
  (UCI) ou a variante `fischerandom` (WinBoard); o resumo nomeia os que não têm.

### Partidas perdidas ou que parecem erradas
<!-- en: games-are-lost-or-look-wrong 0a9cef29 -->

- **Um engine perde por tempo no início das partidas.** Na maioria das vezes ele está mal configurado, e não jogando
  mal: threads demais para os núcleos que as partidas têm, um hash grande demais para alocar a tempo, uma rede
  carregada a cada partida, um início lento. Reduza as `Threads` e o `Hash` dele, desmarque *Reiniciar o engine a
  cada partida*, aumente *Tempo limite de início*; o cartão *Saúde* e o *TF* da visão geral mostram as perdas por
  tempo.
- **Os engines parecem mais lentos do que deveriam.** Partidas demais ao mesmo tempo: deixe o *Paralelismo*
  automático, e mantenha paralelismo × threads dentro dos núcleos físicos (uma partida sozinha pode tomar todas as
  threads de hardware). *Uso do processador* na visão geral nomeia
  um engine que usa mais núcleos do que as suas `Threads`, ou que pensa no tempo do adversário.
- **O resumo avisa que a memória não vai bastar.** As tabelas de hash das partidas não caberiam na memória livre:
  reduza o `Hash` (em *Configurações dos engines*, ou o do engine que ele nomeia) ou o paralelismo.
- **Arquivos de tablebase são apontados como ausentes ou truncados.** Um download parou no meio, ou a pasta só
  contém tabelas menores: baixe de novo os arquivos nomeados na dica, ou reduza a adjudicação às peças encontradas
  (*Baixar para 5 peças*).
- **Um livro é apontado como tendo posições ilegais ou duplicadas.** O fastchess as deixa de fora; *Salvar uma cópia
  limpa…* na página Livros grava um livro sem elas. Veja [Verificar um livro](#verificar-um-livro).
- **Uma partida foi decidida de forma errada.** Clique direito nela em *Partidas* ou *Calendário*: jogá-la de novo,
  anulá-la, ou definir o resultado dela, com o motivo. Veja [Alterar um torneio em
  andamento](#alterar-um-torneio-em-andamento).

### A transmissão
<!-- en: broadcasting 4a2e6916 -->

- **O TLCV ou outro visualizador não se conecta.** Inicie o torneio (e o servidor TLCS dele) antes do visualizador:
  ele não refaz o logon sozinho. Abra a porta UDP no roteador para espectadores fora da rede local.
- **A página web não pode ser acessada de fora.** Marque *Publicar na internet* para um túnel (veja [Pôr a página web
  na internet](#pôr-a-página-web-na-internet)), ou abra a porta TCP no roteador.
- **O lichess recusa o token.** O token precisa do escopo `study:write`: crie um novo com *Criar um token no
  lichess…*. Atrás de um proxy, defina `HTTPS_PROXY`.

### Qualquer outra coisa
<!-- en: anything-else ce59c083 -->

*Relatar um problema…* em **Preferências** ou na página **Log** abre uma issue no GitHub já preenchida com a versão,
o sistema e as últimas linhas do log (veja [Relatar um problema](#relatar-um-problema)).

## Glossário
<!-- en: glossary 7cb8fba3 -->

- **Adjudicação**: encerrar uma partida antes do mate quando o resultado é claro: empate quando as duas pontuações
  ficam perto de 0, derrota quando ficam muito abaixo, ou o que as tablebases dizem. Veja
  [Adjudicação](#adjudicação).
- **BayesElo, DrawElo**: um modelo de rating com um parâmetro separado para os empates (DrawElo), do programa de Rémi
  Coulom.
- **Buchholz, Sonneborn-Berger**: critérios de desempate: a soma das pontuações dos adversários (num suíço), e a soma
  das pontuações dos adversários vencidos mais metade das dos adversários com quem houve empate (num todos contra
  todos).
- **Cabeça de chave**: uma posição na ordem dos participantes: os engines em teste de um gauntlet, os favoritos de um
  mata-mata.
- **Chess960, Chess324**: posições iniciais com a fileira de trás embaralhada: 960 com o rei entre as torres (roque
  para as casas habituais), 324 com o rei e as torres no lugar.
- **Ciclo**: num todos contra todos, cada emparceiramento jogado uma vez com cada cor (o cutechess chama de rodada, de
  2 partidas por encontro).
- **Cursed win**: uma posição que as tablebases contam como ganha, mas cujo mate leva mais lances do que a regra dos
  50 lances permite: um empate numa partida jogada segundo essa regra.
- **ECO**: os códigos da Encyclopaedia of Chess Openings, de A00 a E99.
- **Elo, nElo**: a diferença de rating que uma pontuação representa. O nElo (Elo normalizado) divide pela dispersão
  dos resultados, para que o valor não dependa da taxa de empates; o fishtest e o OpenBench expressam nele os limites
  dos seus SPRT.
- **EPD, FEN**: uma linha que descreve uma posição; uma linha EPD pode trazer operações, como o melhor lance `bm` de
  uma suíte de testes.
- **Gauntlet**: os engines em teste (os cabeças de chave) jogam contra todos os outros engines, que não jogam entre
  si.
- **H0, H1**: as duas hipóteses de um SPRT: a diferença de Elo é elo0 ou menos (H0), ou elo1 ou mais (H1).
- **Hash**: a memória que um engine ocupa com a tabela de transposição, em MB.
- **LLR**: a razão de log-verossimilhança de um SPRT; o teste termina quando ela sai dos seus limites, calculados a
  partir de alpha e beta.
- **LOS**: likelihood of superiority, a probabilidade de um engine ser mais forte que outro, a partir das partidas
  deles.
- **MultiPV**: um engine que analisa várias linhas ao mesmo tempo.
- **Novidade**: o primeiro lance de uma partida que nenhuma partida da base tinha jogado naquela posição.
- **Paralelismo**: o número de partidas jogadas ao mesmo tempo.
- **Pentanomial**: os resultados dos pares de partidas contados pelo total: 0, ½, 1, 1½ ou 2 pontos. Dá barras de
  erro mais estreitas do que contar partidas isoladas, já que as duas partidas de um par compartilham uma abertura.
- **PGN**: o formato de texto das partidas de xadrez: tags como `[White "…"]`, depois os lances.
- **Polyglot**: o formato binário de livros de aberturas (`.bin`) lido pela maioria dos programas, com um peso para
  cada lance.
- **Ponder**: pensar no tempo do adversário; desligado nos torneios do RookStudio.
- **Repertório**: as aberturas que se jogam, um lance escolhido para o seu lado em cada posição, e os lances do
  adversário respondidos.
- **SPRT**: o teste sequencial da razão de probabilidades (sequential probability ratio test), que joga partidas até
  poder dizer, com as taxas de erro escolhidas (alpha, beta), se um engine ganha elo1 ou mais (H1) ou não mais que
  elo0 (H0).
- **Suíte de aberturas, livro**: as posições ou os lances a partir dos quais as partidas começam, cada um jogado duas
  vezes com as cores invertidas.
- **Syzygy**: as tablebases de finais que dão o resultado de toda posição com poucas peças (arquivos WDL, `.rtbw`).
- **Tabelas de Berger**: a ordem das rodadas de um todos contra todos em que cada engine joga uma vez por rodada.
- **TF**: time forfeits, as partidas perdidas por tempo.
- **Threads**: as threads de processador com que um engine faz a busca.
- **TLCS, TLCV**: Tom's Live Chess Server e Viewer, um protocolo para acompanhar partidas de engines ao vivo.
- **UCI, WinBoard (CECP)**: os dois protocolos com que os programas conversam com os engines de xadrez.
- **WDL**: as chances de vitória, empate e derrota que um engine dá junto com a pontuação.
