# xfce-store — Descrição completa dos arquivos

Documentação do projeto Loja de Aplicativos para XFCE (C + GTK3), versão 1.9

## 0. Novidades da versão 1.9

- **Headers do kernel junto com o kernel:** com o `dkms` instalado, a atualização e a instalação da NVIDIA incluem o metapacote `linux-headers-*` correspondente (por exemplo `linux-headers-amd64`), para o DKMS poder compilar os módulos nos kernels novos. Antes, a instalação da NVIDIA trazia só os headers do kernel em execução.
- **Kernel sem headers não é instalado:** se a atualização completa fosse instalar um kernel sem os headers dele, a loja usa o modo seguro e explica o motivo (seção 3.15).
- O metapacote de headers passou a ser protegido contra remoção.
- **Seção NVIDIA mais compacta:** a explicação do CUDA toolkit abre em um balão pelo botão de informação. Com o driver já instalado, a opção do CUDA e o botão desativado não aparecem mais (seção 3.16).

## 0.1 Novidades da versão 1.8

- **Aceleração NVIDIA:** a instalação do driver inclui também `libnvidia-encode1`, `libnvcuvid1`, `libcuda1` e `nvidia-vdpau-driver`. O **CUDA toolkit** (`nvidia-cuda-toolkit`) é opcional: uma caixa na seção NVIDIA o inclui na instalação.

## 0.2 Novidades da versão 1.7

- **Chave do Secure Boot:** com Secure Boot ativo, a instalação do driver NVIDIA abre uma janela para cadastrar a chave de assinatura do DKMS (senha de uso único + um pedido de autorização). A seção NVIDIA ganhou o botão "Chave do Secure Boot…". Detalhes em 3.16.1.

## 0.3 Novidades da versão 1.6

- **Abrir arquivos `.deb`:** `xfce-store arquivo.deb` (ou "Abrir com" > Loja de Aplicativos no gerenciador de arquivos) mostra uma janela compacta, sem abrir o resto da loja: nome e versão do pacote, descrição, tamanho no disco, mantenedor, as dependências que serão instaladas e um único botão, **Instalar** ou **Atualizar** (se já houver uma versão mais antiga instalada). Detalhes na seção 3.17.
- As dependências são resolvidas pelo próprio apt (`apt-get install /caminho/arquivo.deb` busca nos repositórios).
- Mesmas salvaguardas das atualizações: simulação antes, bloqueio de remoções protegidas, simulação repetida e comparada antes de instalar, apt sem perguntas (`DEBIAN_FRONTEND=noninteractive`).
- O `.desktop` agora declara os tipos MIME de pacotes Debian e usa `Exec=xfce-store %F`.
- Mudança pedida à parte: a instalação do driver NVIDIA agora inclui também `nvidia-settings` e `nvidia-smi`.

## 0.4 Novidades da versão 1.5

- **Seção "Drivers NVIDIA" na página de Atualizações.** Ela só aparece se o computador tem uma placa NVIDIA (detectada em `/sys/bus/pci/devices`, sem precisar do `lspci`). Mostra a placa, a versão do `nvidia-driver` se já estiver instalado e o botão **Instalar driver NVIDIA…**. Detalhes na seção 3.16.
- A instalação inclui `nvidia-driver`, `build-essential`, `dkms` e `linux-headers-$(uname -r)` e roda com `DEBIAN_FRONTEND=noninteractive`, para que nenhuma pergunta do debconf fique esperando uma resposta que não há como dar pela interface.
- Passa pelas mesmas salvaguardas das atualizações: simulação, bloqueio de remoções protegidas, janela de revisão, segunda simulação comparada com a primeira e só então a instalação. Depois de instalar, a barra de aviso pede para reiniciar.

## 0.5 Novidades da versão 1.4

- **Barra lateral reorganizada:** no alto ficam as categorias de apps (Todos os apps, Internet, Multimídia…); **no rodapé, sempre visíveis**, ficam *Instalados*, *Atualizações* (com o total de pendências) e *Configurações*. Só uma entrada fica selecionada por vez.
- **Configurações deixou de ser uma janela separada:** agora é uma página dentro da janela principal, aberta pela entrada do rodapé ou por `Ctrl+,`. O conteúdo é o mesmo (seção 3.10), mas as opções são aplicadas na hora, sem botão Fechar.
- **Menu dos três pontinhos simplificado:** um único item, **Atualizar catálogos e lista de pacotes**, que reúne "Recarregar catálogos" e "Atualizar lista de pacotes", mais **Sobre**. O `F5` faz a mesma coisa.
- **Página de Atualizações mais simples:** os botões "Verificar atualizações" e "Atualizar lista de pacotes" viraram um só, **Verificar atualizações**. Ele atualiza a lista de pacotes do apt (pede a senha) e os catálogos Flatpak e depois procura atualizações. Se a senha for recusada, a verificação segue com a lista antiga e a página mostra a idade dela.

## 0.6 Novidades da versão 1.3

- Nova entrada **Atualizações** na barra lateral, com uma página própria que atualiza os pacotes do sistema (Debian) e os apps Flatpak. Detalhes na seção 3.15.
- Pensada para o **Debian unstable (sid)**, base do Agbara Linux: nada é aplicado às cegas. O plano vem de uma simulação (`apt-get -s`), é mostrado numa janela de revisão e é conferido de novo imediatamente antes de ser aplicado.
- **Proteções contra remoções perigosas:** se a atualização completa removeria um pacote protegido (desktop, login, boot, kernel em uso, ferramentas de pacote, a própria loja, `agbara-*`) ou pacotes demais, ela é bloqueada e só a atualização segura (`apt-get upgrade`, que nunca remove nada) é oferecida. As remoções que sobram são listadas, os pacotes instalados por você são marcados e é preciso confirmar.
- **Modo seguro** opcional nas Configurações: nunca remover pacotes ao atualizar.
- **Aviso de reinício** numa barra amarela no topo da janela, quando o sistema pede (`/run/reboot-required`) ou quando há um kernel instalado mais novo que o que está rodando. A revisão também avisa de antemão se a atualização inclui kernel, `libc6`, `systemd`, `dbus` ou microcode.
- Novas chaves no `config.ini` (grupo `[updates]`), incluindo uma lista própria de pacotes protegidos.
- A versão do cache em disco passou para `v4` (o cache antigo é refeito sozinho).

## 0.7 Novidades da versão 1.2

- Uma segunda execução da loja apenas traz a janela existente para a frente, em vez de abrir outra.
- Fechar a configuração inicial pelo "X" não ativa mais o Flathub nem grava nada: só o botão **Continuar** aplica as escolhas.
- Remover um pacote Debian agora simula a operação antes (`apt-get -s remove`) e pede confirmação quando a remoção arrastaria outros pacotes.
- Os apps Debian passam a vir do catálogo AppStream (DEP-11), com nome legível, resumo e categoria reais. O Debtags continua como complemento.
- A busca complementar no apt escapa a consulta (expressões regulares e termos que começam com `-`).
- O catálogo Flatpak não é mais carregado duas vezes na abertura, e o `flatpak update --appstream` só roda quando o catálogo tem mais de 24 horas (ou no `F5`).
- Ordenação por nome com regras do idioma (acentos), ícones sem colisão no cache, pacotes retidos (`hi`) contam como instalados, arquitetura e diretórios do Flatpak mais fiéis.
- Comandos cuja saída é interpretada rodam com `LC_ALL=C`; todos rodam com a entrada padrão fechada.
- A janela não fecha enquanto uma instalação ou remoção está em andamento.
- Novo ID de aplicativo e novo nome do `.desktop`; o `Makefile` ganhou `uninstall` e `.PHONY`.

## 1. Visão geral

O **xfce-store** é uma loja de aplicativos gráfica para Debian e derivados (Xubuntu, Linux Mint XFCE, MX etc.), escrita em C com GTK3 e pensada para se integrar ao XFCE. Ela reúne em uma única lista:

- apps **Flatpak** de qualquer repositório configurado (Flathub e outros), nos escopos de usuário e de sistema;
- aplicativos gráficos dos **repositórios Debian (apt)**.

Além de instalar e remover, a loja tem uma área de **Atualizações** para o sistema e para os Flatpaks, com salvaguardas pensadas para quem acompanha o Debian unstable (seção 3.15).

O projeto tem três arquivos:

| Arquivo | Função |
| --- | --- |
| `xfce-store.c` | Todo o código da aplicação (interface, catálogos, instalação, configurações, idiomas). |
| `Makefile` | Compila o programa, instala e desinstala o binário e o atalho de menu. |
| `io.github.xfcestore.Store.desktop` | Entrada de menu que registra a loja no XFCE. |

A aplicação usa apenas GTK3, GLib e GIO. Não depende de bibliotecas de pacotes: ela conversa com as ferramentas de linha de comando do sistema (`flatpak`, `apt-cache`, `dpkg-query`, `apt-get`, `pkexec`) usando subprocessos assíncronos.

## 2. Dependências

**Para compilar**

```
sudo apt install build-essential pkg-config libgtk-3-dev
```

**Para executar**

- `flatpak` (opcional; sem ele só a parte Debian funciona);
- `pkexec` e o serviço polkit. Os nomes dos pacotes dependem da versão:
  - Debian 12 e Ubuntu 24.04 ou mais novos: `polkitd` e `pkexec`;
  - versões mais antigas (Debian 11, Ubuntu 22.04, Linux Mint 21 e anteriores): `policykit-1`;
- um **agente polkit** em execução na sessão, como `policykit-1-gnome` ou `xfce-polkit`, para o diálogo de senha;
- `appstream` (recomendado): fornece nomes, resumos, categorias e ícones dos apps Debian.

## 3. xfce-store.c

### 3.1 Estrutura geral

O arquivo é organizado em blocos, nesta ordem:

1. **Tipos e constantes**: a estrutura `Entry` (um app: nome, id, descrição, ícone, repositório, fonte, categorias e chave de ordenação), o ID da aplicação e a URL do Flathub.
2. **Idiomas (i18n)**.
3. **Categorias**.
4. **Cache em disco**.
5. **Catálogo Flatpak** (lido em uma thread de trabalho).
6. **Catálogo Debian** (lido em outra thread): AppStream DEP-11 e Debtags. Em seguida vem o bloco **lógica de atualizações**, entre os marcadores `BEGIN updates logic` e `END updates logic`: é código puro (só GLib, sem interface) que interpreta a simulação do apt, classifica as remoções, escolhe o plano e detecta a necessidade de reinício. Foi feito assim para poder ser testado isoladamente.
7. **Estado da aplicação e utilitários** (estrutura `App`, execução de comandos, barra de progresso, log).
8. **Lista de apps** (ícones, texto, filtros).
9. **Carregamento de dados** (catálogos, apps instalados, repositórios Flatpak).
10. **Instalar, remover e atualizar**.
11. **Ações do menu** e, logo depois, o módulo de **Atualizações** (verificação, janela de revisão, aplicação em etapas, página e aviso de reinício).
12. **Busca e navegação**.
13. **Configuração, configuração inicial e página de Configurações**.
14. **Interface** e a função `main`.

### 3.2 Fontes de dados

**Flatpak.** A loja não usa `flatpak search`. Ela lê diretamente o catálogo AppStream que o próprio flatpak mantém em disco:

- usuário: `~/.local/share/flatpak/appstream/<repositório>/<arquitetura>/active/appstream.xml.gz` (ou o diretório indicado por `FLATPAK_USER_DIR`);
- sistema: `/var/lib/flatpak/appstream/<repositório>/<arquitetura>/active/appstream.xml.gz` (ou o diretório indicado por `FLATPAK_SYSTEM_DIR`).

A arquitetura segue os nomes do Flatpak: `x86_64`, `aarch64`, `i386` (para `i686` e similares) e `arm` (para `armv7l`, `armv8l` etc.). Instalações personalizadas listadas por `flatpak --installations` ainda não são lidas.

O arquivo é descompactado e lido em fluxo por um parser XML do GLib, em uma thread separada. São aceitos componentes do tipo `desktop-application` (e `desktop`). De cada componente são extraídos o id (sem o sufixo `.desktop`), o nome e o resumo (somente os campos sem `xml:lang`, ou seja, em inglês), as categorias e o ícone em cache de 64 px. Apps sem categoria reconhecida entram em Utilitários. Por isso a busca no Flatpak é instantânea e funciona offline.

Se o mesmo repositório existir nos escopos de usuário e de sistema, é usado apenas o de usuário.

**Debian.** A thread do apt monta o catálogo em duas etapas:

1. **AppStream (DEP-11).** Lê os arquivos `*.yml.gz` (ou `*.yml`) de `/var/lib/swcatalog/yaml`, `/var/lib/app-info/yaml` e equivalentes em `/usr/share`. Entram os componentes do tipo `desktop-application`, com nome e resumo (campos `C`, sem tradução), pacote e categorias do freedesktop. É a fonte principal e funciona em Debian, Ubuntu e derivados, desde que o pacote `appstream` esteja instalado e o `apt update` já tenha sido executado.
2. **Debtags.** Executa `apt-cache dumpavail` e lê a saída parágrafo por parágrafo. Pacotes que o Debtags marca como programa gráfico (`role::program` com `interface::x11` ou alguma `uitoolkit::`) e que não vieram do AppStream são acrescentados, com o nome do pacote como título e a categoria derivada da seção. Fora do Debian o campo `Tag:` pode não existir; nesse caso só o AppStream alimenta a lista.

Um pacote nunca aparece duas vezes. Apps sem categoria reconhecida entram em Utilitários.

Os ícones do Debian vêm do cache AppStream do sistema (`/var/lib/swcatalog/icons`, `/var/lib/app-info/icons` e equivalentes em `/usr/share`), cujos arquivos se chamam `<pacote>_<ícone>.png`. Sem esses arquivos, a loja tenta um ícone do tema com o mesmo nome do pacote e, por fim, o ícone genérico `package-x-generic`.

**Busca complementar no apt.** Com 3 ou mais letras digitadas e a fonte diferente de "Flatpak", a loja também executa `apt-cache search` e acrescenta até 100 pacotes que não estão no catálogo gráfico (ferramentas de terminal, por exemplo). Cada palavra digitada vira um padrão escapado (assim `c++` não gera erro de expressão regular e um termo iniciado por `-` não é tomado como opção), e o pacote precisa casar com todas as palavras. Os resultados aparecem somente na categoria "Todos os apps". Um contador de geração descarta resultados de buscas antigas que chegam atrasados.

### 3.3 Cache em disco

Os catálogos ficam em `~/.cache/xfce-store/` (`flathub.tsv` e `apt.tsv`), em texto separado por tabulações. A primeira linha é `v4<TAB><chave>` e cada linha seguinte tem as colunas nome, id, descrição, ícone, repositório e categorias. Caches de versões anteriores (`v2` e `v3`) são ignorados e reconstruídos. A versão subiu para `v4` porque a entrada "Atualizações" mudou a posição dos bits das categorias.

A chave decide quando o cache vale:

- **Flatpak:** soma da data de modificação do `appstream.xml.gz` de cada repositório ativo mais um valor calculado a partir do escopo e do nome do repositório;
- **Debian:** data de `/var/cache/apt/pkgcache.bin` somada às datas das pastas de ícones do AppStream e de cada arquivo de catálogo DEP-11.

Se a chave não bate, o catálogo é reconstruído e o cache é regravado. Depois da primeira execução, a lista aparece quase instantaneamente.

### 3.4 Categorias

A barra lateral tem duas listas. **No alto (categorias):** Todos os apps, Internet, Multimídia, Escritório, Gráficos, Jogos, Desenvolvimento, Educação e Ciência, Utilitários e Sistema. **No rodapé:** Instalados, Atualizações e Configurações. Cada uma usa um ícone simbólico; se o tema não tiver a versão simbólica, o app usa o ícone normal.

Cada app guarda suas categorias em uma máscara de bits. As categorias do freedesktop (`Network`, `AudioVideo`, `Game` etc.) são convertidas para essas 9 categorias temáticas; "Todos os apps" e "Instalados" são filtros especiais, e "Atualizações" abre a página descrita na seção 3.15 e "Configurações" abre a página da seção 3.10 (no lugar da lista de apps; o botão Instalar/Remover some enquanto ela está aberta, e digitar na busca volta para "Todos os apps"). Quando há atualizações, o rótulo mostra o total, por exemplo "Atualizações (12)". Para pacotes que só têm a seção do Debian, a tabela de seções cobre jogos, gráficos, som e vídeo, rede, escritório, desenvolvimento (incluindo linguagens), ciência e educação e administração; seções como `x11`, `gnome`, `kde`, `xfce` e `editors` ficam em Utilitários de propósito. "Instalados" mostra apenas apps que existem no catálogo e estão instalados, então pacotes Debian sem interface gráfica não aparecem ali.

### 3.5 Lista, filtros e desempenho

- O modelo da lista guarda apenas um ponteiro para cada `Entry`. Ícone, texto, fonte e status são calculados na hora de desenhar a linha. Por isso a lista é esvaziada sempre antes de qualquer `Entry` ser liberado (ao trocar de catálogo ou de busca).
- A lista completa (Flatpak mais Debian) é ordenada por nome **uma única vez**, quando um catálogo termina de carregar, usando chaves de ordenação do idioma (`g_utf8_collate_key`, calculadas uma vez por app). Nomes com acento ficam no lugar certo. Trocar de categoria ou digitar só filtra, sem reordenar.
- Durante a reconstrução da lista, o modelo é desligado da árvore, o que acelera muito a inserção de milhares de linhas.
- O texto em duas linhas (nome em negrito e descrição) é montado na primeira vez que a linha é desenhada e guardado.
- Os ícones de 40 px são carregados sob demanda e guardados em um cache em memória. Apps sem ícone próprio usam o id como chave, então nenhum reaproveita o ícone de outro.
- O filtro de texto procura, sem diferenciar maiúsculas e minúsculas, no nome, no id e na descrição.

### 3.6 Apps instalados

- Flatpak: `flatpak list --app --columns=application,installation`, que informa também se o app está no escopo `user` ou `system`.
- Debian: `dpkg-query` filtrando os pacotes com estado `ii` (instalado) ou `hi` (instalado e retido).

Esses comandos rodam com `LC_ALL=C`, para que a saída tenha sempre o mesmo formato, e linhas de cabeçalho são ignoradas. O resultado marca "✔ Instalado" na lista e define se o botão mostra Instalar ou Remover. A lista é atualizada depois de cada operação.

### 3.7 Instalar, remover e atualizar

Todas as operações rodam de forma assíncrona. Enquanto uma ação está em andamento, o botão fica desativado, a barra de progresso pulsa e a barra de status descreve o que está acontecendo. A saída dos comandos vai para o log. Todos os subprocessos têm a entrada padrão fechada, então nenhum comando fica esperando uma resposta.

| Ação | Comando |
| --- | --- |
| Instalar app Flatpak | `flatpak install <--user ou --system> --noninteractive -y <repositório> <id>` |
| Remover app Flatpak | `flatpak uninstall <--user ou --system> --noninteractive -y <id>` |
| Instalar pacote Debian | `pkexec env DEBIAN_FRONTEND=noninteractive apt-get install -y <pacote>` |
| Simular remoção Debian | `apt-get -s remove <pacote>` (sem privilégios) |
| Remover pacote Debian | `pkexec env DEBIAN_FRONTEND=noninteractive apt-get remove -y <pacote>` |
| Atualizar lista de pacotes (menu ⋮, `F5` e "Verificar atualizações") | `pkexec env DEBIAN_FRONTEND=noninteractive apt-get update` (depois recarrega o catálogo Debian) |
| Atualizar catálogos Flatpak | `flatpak update --appstream --noninteractive` |

O escopo de instalação do Flatpak segue o repositório: se ele estiver ativo no usuário, usa `--user`; senão, `--system`. Na remoção, vale o escopo em que o app está instalado. Operações no escopo `system` pedem autorização pelo polkit do próprio flatpak, e as do apt usam `pkexec`. Como o apt é chamado através do `env`, o diálogo de senha do polkit menciona `/usr/bin/env`; isso é esperado. A variável `DEBIAN_FRONTEND=noninteractive` evita que perguntas do debconf travem a operação, já que não há terminal.

**Confirmação na remoção Debian.** Antes de remover, a loja simula a operação. Se a simulação mostrar que outros pacotes também seriam removidos (dependências reversas, metapacotes), aparece um diálogo listando até 30 deles, com **Cancelar** como opção padrão. Só depois da confirmação o `pkexec` é executado. Se a simulação falhar, nada é removido e o motivo vai para o log.

**Fechar a janela durante uma operação.** Enquanto uma instalação, remoção ou atualização de pacotes está em andamento, a janela não fecha: um aviso pede para aguardar. Isso evita interromper o `apt` ou o `dpkg` no meio do trabalho.

Se uma operação falhar, o log é expandido (quando está visível). Se o log estiver oculto, a barra de status avisa que a operação falhou e sugere ativar o log nas Configurações.

### 3.8 Repositórios Flatpak

Na inicialização, a loja executa `flatpak remotes --columns=name,url,options` (com `LC_ALL=C`) e interpreta a coluna de opções para saber o escopo (`user` ou `system`) e se o repositório está desativado. O resultado alimenta a página de Configurações e define quais catálogos carregar. Esse mecanismo corrige o caso de o Flathub estar ativo apenas no sistema.

Depois de conhecer os repositórios, a loja carrega o catálogo que já está em disco e só executa `flatpak update --appstream` se algum catálogo estiver ausente ou tiver mais de 24 horas. O `F5` força a atualização. Se duas cargas do catálogo Flatpak terminarem fora de ordem, a mais antiga é descartada.

O Flathub **não é adicionado automaticamente**. Ele só é ativado quando o usuário escolhe isso na configuração inicial ou clica em "Ativar o Flathub" nas Configurações. Nesses casos a loja executa `flatpak remote-add --user --if-not-exists flathub <URL>`.

### 3.9 Janela principal

- **Barra superior:** campo de busca (a busca é feita enquanto você digita), seletor de fonte (Todas as fontes, Flatpak, Debian) e botão de menu com três pontinhos.
- **Esquerda (barra lateral):** no alto, as categorias de apps; no rodapé, separados por uma linha, Instalados, Atualizações e Configurações. Cada entrada tem ícone simbólico.
- **Centro:** muda conforme a entrada escolhida: lista de apps, página de Atualizações ou página de Configurações.
- **Lista de apps:** ícone de 40 px, nome em negrito, descrição, fonte (Flathub, nome do repositório ou Debian) e status.
- **Barra inferior:** informações do app selecionado (nome, fonte e id), barra de progresso (visível só quando algo está rodando) e o botão Instalar/Remover (este some nas páginas de Atualizações e Configurações).
- **Log:** área expansível "Detalhes (log)", que pode ser ocultada nas Configurações.
- **Aviso de reinício:** barra amarela logo abaixo da barra superior, visível em qualquer página quando é preciso reiniciar. Fechá-la pelo "X" a esconde até a próxima operação de atualização.

O visual usa apenas widgets GTK padrão, sem cores ou temas próprios, e por isso acompanha o tema do XFCE. A loja é de instância única: abrir de novo apenas traz a janela existente para a frente.

**Menu de três pontinhos:** "Atualizar catálogos e lista de pacotes" (Flatpak: `flatpak update --appstream`; Debian: `pkexec apt-get update`, que pede a senha; depois procura atualizações) e Sobre.

**Atalhos:** `F5` faz o mesmo que o item do menu (e, por isso, pede a senha do apt), `Ctrl+F` foca a busca e `Ctrl+,` abre a página de Configurações.

### 3.10 Página de Configurações

É uma página dentro da janela principal (entrada "Configurações" no rodapé da barra lateral), com quatro áreas:

1. **Flathub:** mostra se ele está ativado e, se não estiver, oferece o botão para ativá-lo.
2. **Repositórios Flatpak:** tabela com nome, URL e tipo (Usuário ou Sistema). É possível adicionar um repositório informando nome e URL de um arquivo `.flatpakrepo` (sempre no escopo do usuário) e remover o repositório selecionado, no escopo correto. Uma linha de mensagem mostra o resultado de cada operação. Remover um repositório que ainda tem apps instalados pode falhar, e o motivo aparece nessa linha.
3. **Interface:** a opção "Mostrar a área de logs na tela inicial" (aplicada na hora) e o seletor de **Idioma** (Automático, English ou Português (Brasil)).
4. **Atualizações:** a opção "Nunca remover pacotes ao atualizar (modo seguro)", aplicada na hora (a loja verifica as atualizações de novo). Fica desativada se o `apt-get` não existir.

Sem o flatpak instalado, a área de repositórios fica desativada com um aviso.

### 3.11 Configuração inicial

Na primeira execução, depois que a loja conhece os repositórios existentes, aparece uma janela com duas opções: ativar o Flathub (marcada por padrão) e mostrar a área de logs na tela inicial (desmarcada). Se o Flathub já estiver ativo, ou se o flatpak não estiver instalado, a janela informa isso e desativa a primeira opção.

Só o botão **Continuar** aplica e grava as escolhas (e marca `setup_done`). Fechar a janela pelo "X" não muda nada e não grava nada: a pergunta volta na próxima vez que a loja for aberta. Em uma mesma execução a janela aparece no máximo uma vez.

### 3.12 Arquivo de configuração

Fica em `~/.config/xfce-store/config.ini`, nos grupos `[general]` e `[updates]`:

| Chave | Significado |
| --- | --- |
| `setup_done` | `true` depois que a configuração inicial foi concluída com **Continuar**. |
| `show_log` | Mostra ou oculta a área de logs na janela principal. |
| `language` | `auto`, `en` ou `pt`. |
| `[updates]` `never_remove` | `true` liga o modo seguro: as atualizações Debian usam só `apt-get upgrade`, que nunca remove pacotes. |
| `[updates]` `protected` | Lista, separada por `;`, de padrões de nomes de pacotes que nunca podem ser removidos por uma atualização, além dos que já vêm embutidos. Aceita `*` e `?`. Exemplo: `protected=meu-pacote;minha-suite-*;`. A loja não apaga essa lista ao regravar o arquivo. |

### 3.13 Idiomas

O inglês é o idioma-base e também o fallback para qualquer outra língua. As traduções para português do Brasil ficam em uma tabela no início do arquivo, e as mensagens do programa são escritas em inglês e passam por uma função de tradução. Com `language=auto`, a loja usa português se o idioma do sistema começar com `pt` e inglês nos demais casos. Essa escolha é deliberada: o português do Brasil é usado também em `pt_PT`, por estar mais próximo dele do que o inglês. Escolher outro idioma nas Configurações só vale após reabrir a loja.

Os textos do próprio GTK (por exemplo, os botões do diálogo "Sobre") continuam seguindo o idioma do sistema. Para incluir outro idioma, é preciso adicionar uma nova tabela de traduções e ajustar a função de inicialização de idiomas.

### 3.14 Arquitetura de execução

- A interface roda na thread principal do GTK.
- Os catálogos são lidos por tarefas (`GTask`) em threads de trabalho. Elas só mexem em dados locais e devolvem o resultado à thread principal. Cada carga recebe um número de geração; resultados de cargas superadas são descartados.
- Os comandos externos rodam como subprocessos assíncronos (`GSubprocess`, criados por um `GSubprocessLauncher`) e chamam uma função de retorno quando terminam. Os que têm a saída interpretada usam `LC_ALL=C`.
- Um contador de ocupação controla a barra de progresso, que só aparece enquanto há trabalho em andamento.
- A verificação de atualizações dispara vários comandos em paralelo (simulações do apt, consulta de pacotes instalados à mão e protegidos, kernels instalados, `flatpak remote-ls`). O último a responder conclui a tarefa. Cada verificação recebe um número de geração, e o resultado de uma verificação já substituída por outra mais nova é descartado.
- A aplicação usa o ID `io.github.xfcestore.Store`. Troque-o por um ID sob um domínio ou conta que você controle (em `APP_ID`, no `.c`, e no nome do `.desktop`, junto com a variável `APPID` do `Makefile`).

### 3.15 Atualizações (Debian sid + Flatpak)

**Página.** Ao escolher "Atualizações" na barra lateral aparecem um resumo, o aviso de situação, a lista do que será atualizado (com duas caixas para incluir ou não o sistema e os Flatpaks) e os botões **Atualizar** e **Verificar atualizações**. Este último atualiza antes a lista de pacotes do apt (pede a senha) e os catálogos Flatpak. A loja verifica sozinha ao abrir, depois de recarregar os repositórios e depois de um `apt-get update` bem-sucedido. A verificação é sempre uma simulação e não altera nada.

**Como o plano Debian é calculado.**

1. `apt-get -q -s full-upgrade` (simulação, sem privilégios, `LC_ALL=C`) mostra o que uma atualização completa faria: instalar, atualizar e **remover**.
2. `apt-get -q -s upgrade` mostra a alternativa conservadora, que nunca remove nem instala pacotes novos; o que ela não consegue atualizar aparece como "mantido" (held back).
3. A loja escolhe o modo:
   - **Completo** (`full-upgrade`), se nada protegido seria removido e as remoções são no máximo 25;
   - **Seguro** (`upgrade`), se o modo seguro está ligado, se uma remoção protegida foi detectada, se há remoções demais ou se um kernel viria sem headers; a loja explica o motivo e lista os pacotes mantidos;
   - **Erro**, se nem a alternativa segura puder ser calculada. Nesse caso as atualizações Debian ficam desativadas (as Flatpak continuam disponíveis).

**Headers do kernel (DKMS).** Se o `dkms` está instalado (ou será instalado pelo plano):

1. `dpkg-query` lista os `linux-image-*`, `linux-headers-*` e o `dkms` instalados.
2. Para cada `linux-image-*` sem os headers, a loja pede o metapacote correspondente, na versão que o kernel terá depois do plano, e os headers do kernel em execução e dos mais novos. `apt-cache policy` descarta o que não existe no repositório.
3. As simulações são repetidas com esses pacotes (`full-upgrade <headers>` e `upgrade <headers>`). Se uma delas falhar, vale a simulação sem eles. Os mesmos pacotes entram na revisão, na conferência e na instalação.
4. Se o plano completo ainda instalaria um kernel sem headers, ele é recusado e a loja usa o modo seguro.

**O que conta como protegido.** Pacotes `Essential: yes`, `Protected: yes`, com prioridade `required`, os da lista embutida (por exemplo `libc6`, `systemd`, `dpkg`, `apt`, `grub*`, `shim*`, `xfce4`, `xorg`, `network-manager`, `pkexec`, `polkitd`, `sudo`, `flatpak`), o **kernel em execução**, os metapacotes `linux-image-<flavor>` e `linux-headers-<flavor>`, `agbara-*`, `xfce-store*` e qualquer padrão que você acrescentar em `[updates] protected`.

**Janela de revisão.** Ao clicar em Atualizar, a loja mostra tudo o que vai acontecer: pacotes Debian a atualizar e a instalar, **remoções** (com marca para os pacotes que você mesmo instalou, segundo `apt-mark showmanual`), pacotes mantidos, apps Flatpak (com repositório, escopo e tamanho de download), um aviso antecipado de reinício (kernel, `libc6`, `systemd`, `dbus`, microcode) e falta de espaço em disco (menos de 1 GiB livre bloqueia a parte Debian). Se houver remoções, o botão passa a ser "Atualizar mesmo assim" e o foco padrão fica em **Cancelar**.

**Aplicação.**

1. A simulação é repetida e sua assinatura (SHA256) é comparada com a que você viu. Se mudou (por exemplo, outro processo atualizou a lista de pacotes), nada é aplicado e a loja pede nova revisão.
2. Debian: `pkexec env DEBIAN_FRONTEND=noninteractive APT_LISTCHANGES_FRONTEND=none APT_LISTBUGS_FRONTEND=none apt-get -y -o Dpkg::Options::=--force-confdef -o Dpkg::Options::=--force-confold [--no-remove] full-upgrade|upgrade [linux-headers-…]`. Configurações que você alterou são mantidas (`--force-confold`). No modo seguro entra `--no-remove`.
3. Flatpak: `flatpak update --noninteractive -y`. O Flatpak não remove apps.
4. A ordem é Debian primeiro, depois Flatpak. Se a etapa Debian falhar, a loja para e não executa a seguinte.
5. Ao terminar, a loja verifica tudo de novo e atualiza o aviso de reinício.

**Aviso de reinício.** Aparece numa barra amarela se existir `/run/reboot-required` (com a lista de `/run/reboot-required.pkgs`) ou se houver um `linux-image-<versão>` instalado mais novo que o `uname -r` do mesmo flavor. A loja **não** reinicia o computador: só avisa.

### 3.16 Drivers NVIDIA

**Quando aparece.** Só se houver um dispositivo PCI de vendor `0x10de` e classe `0x03xxxx` (VGA, 3D ou controlador de vídeo) e o `apt-get` existir. Com o `nvidia-driver` já instalado, o botão de instalar e a opção do CUDA ficam ocultos; as atualizações futuras dele chegam pela lista normal de atualizações.

**O que é instalado.** `nvidia-driver` (repositório non-free do Debian), `build-essential`, `dkms`, `linux-headers-<uname -r>`, o metapacote de headers de cada kernel instalado (por exemplo `linux-headers-amd64`), `nvidia-settings`, `nvidia-smi` e, para aceleração, `libnvidia-encode1` (NVENC), `libnvcuvid1` (NVDEC), `libcuda1`, `nvidia-vdpau-driver` e, **só se você marcar a caixa**, `nvidia-cuda-toolkit` (opcional, vários GB; ver abaixo). Os headers são o que o DKMS usa para compilar o módulo.

**CUDA toolkit (opcional).** A caixa "Instalar também o CUDA toolkit" fica desmarcada por padrão; o botão de informação ao lado abre a explicação. O toolkit traz o compilador `nvcc` e as bibliotecas de desenvolvimento: serve para **escrever código CUDA** ou **compilar programas com suporte a CUDA a partir do código-fonte** (por exemplo llama.cpp, ou extensões do PyTorch e do TensorFlow). **Não é necessário** para executar esses programas, jogar, ver vídeos ou codificar com NVENC: o driver já traz `libcuda1`, NVENC, NVDEC e VDPAU. O download é de vários GB. A caixa só vale para a instalação do driver; com o driver já instalado ela fica oculta (instale pelo terminal: `sudo apt install nvidia-cuda-toolkit`).

**Passos.**

1. Simulação `apt-get -q -s install <pacotes>` (sem privilégios), junto com a lista de pacotes instalados à mão e a de pacotes protegidos.
2. Se a simulação falhar, a janela mostra o erro do apt com uma dica: componente non-free ausente nas fontes, ou cabeçalhos do kernel em execução que não estão no repositório (atualize e reinicie no kernel mais novo).
3. Se o plano removeria **algum pacote protegido** (mesma lista da seção 3.15), ou se há menos de 1 GiB livre, a instalação é bloqueada e nada é alterado.
4. Janela de revisão com os pacotes a instalar e a remover (os instalados por você levam ⚠). Avisa que o módulo é compilado com DKMS (pode demorar vários minutos), que o nouveau será desativado e que é preciso reiniciar. Com Secure Boot ativo, avisa que, depois da confirmação, uma janela ajuda a cadastrar a chave de assinatura (3.16.1). Se houver remoções, o botão padrão é Cancelar.
5. A simulação é repetida e comparada (SHA256) com a que você viu; se mudou, nada é instalado.
6. `pkexec env DEBIAN_FRONTEND=noninteractive APT_LISTCHANGES_FRONTEND=none APT_LISTBUGS_FRONTEND=none apt-get -y -o Dpkg::Options::=--force-confdef -o Dpkg::Options::=--force-confold [--no-remove] install nvidia-driver build-essential dkms linux-headers-<uname -r> nvidia-settings nvidia-smi libnvidia-encode1 libnvcuvid1 libcuda1 nvidia-vdpau-driver [nvidia-cuda-toolkit] [linux-headers-amd64=<versão>]`. O `--no-remove` entra sempre que o plano não remove nada.
7. Ao terminar com sucesso, a loja relê a versão instalada, procura atualizações de novo e mostra o aviso amarelo "O driver NVIDIA foi instalado. Reinicie para começar a usá-lo." (enquanto `/sys/module/nvidia` não existir).

**Secure Boot.** Como nenhuma pergunta é feita, o assistente que cadastraria a chave de assinatura do DKMS não roda. Por isso a própria loja cuida disso (3.16.1).

#### 3.16.1 Janela "Chave do Secure Boot" (novo na 1.7)

Aparece quando o Secure Boot está ativo (lido de `/sys/firmware/efi/efivars/SecureBoot-…`), logo depois que você confirma a revisão da instalação e antes de instalar, e também pelo botão **Chave do Secure Boot…** da seção NVIDIA (visível só com Secure Boot ativo).

1. A loja pergunta ao firmware se a chave do DKMS (`/var/lib/dkms/mok.pub`) já está cadastrada (`mokutil --test-key`, que sai com código 1 quando a chave já está cadastrada; a loja lê a mensagem "is already enrolled" e não o código de saída). Se estiver, nada é mostrado (o botão avisa que já está cadastrada).
2. Se não estiver, a janela pede uma **senha de uso único** (8 a 16 letras e números, duas vezes). Botões: **Cancelar** (cancela a instalação), **Pular** (instala sem cadastrar) e **Cadastrar chave**.
3. Um único pedido de autorização (`pkexec`) cria o par de chaves em `/var/lib/dkms` se ele ainda não existir (RSA 2048, certificado de assinatura de código, chave privada com permissão 600) e enfileira o cadastro com `mokutil --import`. A senha vai para o `openssl passwd -6` pela entrada padrão e só o hash é gravado, em um arquivo temporário 0600 apagado em seguida: a senha nunca aparece na linha de comando.
4. A janela explica o que fazer: depois de reiniciar, na tela azul **MOK management** escolha *Enroll MOK → Continue → Yes*, digite a senha e selecione *Reboot*. Essa tela usa teclado americano. Até lá o módulo NVIDIA não carrega.

Sem o `mokutil` instalado a loja avisa e segue com a instalação.

### 3.17 Abrir arquivos .deb

**Como abrir.** Pelo terminal (`xfce-store pacote.deb`, aceita vários arquivos: cada um abre a sua janela) ou pelo gerenciador de arquivos, pois o `.desktop` declara `application/vnd.debian.binary-package`. Depois de instalar, pode ser preciso `update-desktop-database` para a loja aparecer em "Abrir com". Se a loja já estiver aberta, a janela do pacote abre no mesmo processo. Arquivos que não terminam em `.deb` são ignorados; se nenhum arquivo serve, a loja abre normalmente.

**O que a janela mostra.** Nome e versão (ou "Instalada X → Y" numa atualização), a primeira linha da descrição, tamanho no disco, mantenedor, a lista de dependências que o apt vai instalar (até 6 nomes, depois "+N") e os pacotes que seriam removidos (com ⚠). O botão principal é **Instalar**, **Atualizar** (versão do arquivo maior que a instalada) ou **Reinstalar** (mesma versão). Um painel "Detalhes" com a saída do apt só aparece se algo falhar.

**Passos.**

1. `dpkg-deb -f` lê os campos do arquivo; `dpkg --print-architecture` e `--print-foreign-architectures` dizem se a arquitetura é aceita (`all` sempre é); `dpkg-query` informa a versão instalada. As versões são comparadas na ordem do dpkg (época, versão, revisão).
2. Simulação `apt-get -q -s [--reinstall] install /caminho/arquivo.deb`, junto com a lista de pacotes instalados à mão e a de protegidos. Dependências que não existem nos repositórios aparecem na janela ("Depends: … but it is not installable") e o botão fica desativado.
3. Bloqueios, sem opção de ignorar: remoção de pacote protegido (lista da seção 3.15), menos de 1 GiB livre, arquitetura não suportada e versão **mais antiga** que a instalada (downgrade não é oferecido). Remoções comuns aparecem na janela e o botão passa a "Instalar mesmo assim" (ou "Atualizar/Reinstalar mesmo assim").
4. Ao clicar, a simulação é repetida e comparada (SHA256) com a mostrada; se mudou, a janela recalcula e avisa.
5. `pkexec env DEBIAN_FRONTEND=noninteractive APT_LISTCHANGES_FRONTEND=none APT_LISTBUGS_FRONTEND=none apt-get -y -o Dpkg::Options::=--force-confdef -o Dpkg::Options::=--force-confold [--no-remove] [--reinstall] install /caminho/arquivo.deb`. A janela não fecha enquanto o apt roda.

**Segurança.** Um `.deb` de origem desconhecida executa scripts como root ao ser instalado: a senha pedida pelo polkit é a barreira, e a janela não verifica assinaturas nem a procedência do arquivo. O apt avisa (`N:`) quando o arquivo está numa pasta que o usuário `_apt` não lê (por exemplo dentro de `/home`); ele baixa então como root, o que é esperado.

### 3.18 Limitações conhecidas

- **Secure Boot:** o cadastro só termina no próximo boot, na tela azul do MOK, que a loja não controla. A chave nova só vale para módulos compilados depois do cadastro; se o DKMS já tinha uma chave própria, ela é reaproveitada. O fluxo depende do `mokutil` instalado e não foi testado em uma máquina real com Secure Boot.
- **.deb:** a loja principal não é recarregada sozinha depois de instalar um `.deb` por essa janela (use "Verificar atualizações" ou reabra a loja). Pacotes `.deb` de outras arquiteturas só são aceitos se a arquitetura estiver habilitada no dpkg.
- **NVIDIA:** só o pacote `nvidia-driver` (série atual) é oferecido; não há escolha de versões legadas, de `nvidia-open` nem de `nvidia-prime` para notebooks híbridos. Não há botão para remover o driver. A instalação exige o componente `non-free` nas fontes do APT.
- **Headers do kernel (DKMS):** com o `dkms` instalado, a loja acrescenta à atualização (e à instalação da NVIDIA) o metapacote `linux-headers-*` que corresponde a cada `linux-image-*` instalado, além dos headers que faltarem para o kernel em uso e os mais novos. Se o plano instalaria um kernel sem headers, ela não aplica a atualização completa e usa o modo seguro. Ter os headers não garante que a versão do driver compile no kernel novo; confira com `dkms status` antes de reiniciar.
- Digitar na busca estando em Atualizações ou Configurações volta para "Todos os apps".
- O `F5` e o item do menu pedem a senha (polkit) a cada uso, porque atualizam a lista de pacotes do apt.
- **Atualizações:** a simulação do apt 2.8 não informa tamanhos de download, então a parte Debian mostra apenas os pacotes (o apt 3.x do sid atual imprime esses dados e a loja tenta lê-los, mas isso não foi testado com ele). Os tamanhos dos Flatpaks aparecem.
- A lista Flatpak é reavaliada pelo próprio flatpak no momento da aplicação; ela pode diferir da exibida se os repositórios mudarem nesse meio-tempo.
- Os frontends do `apt-listbugs` e do `apt-listchanges` são desativados durante a aplicação (não há terminal); se você depende do `apt-listbugs` para evitar pacotes com bugs graves, use também o terminal.
- O `needrestart` não é usado: serviços que precisam ser reiniciados após uma atualização não são detectados. Não há botão de reinício.
- A lista de protegidos é heurística; ela reduz o risco, mas não substitui ler a revisão com atenção.
- Os resumos dos apps Flatpak vêm do catálogo e ficam em inglês; o mesmo vale para os resumos do AppStream do Debian.
- Pacotes Debian que só aparecem pelo Debtags usam o nome do pacote como título, e a categoria deles é aproximada, pois deriva da seção.
- Sem o pacote `appstream` (ou fora de Debian e derivados com DEP-11), a lista Debian depende do Debtags, que pode não existir em Ubuntu e Mint.
- Apps instalados a partir de repositórios Flatpak que não estejam ativos não aparecem na lista de instalados.
- Instalações Flatpak personalizadas (`flatpak --installations`) não são lidas.
- A saída dos comandos é mostrada no log quando o comando termina, e não linha a linha.
- Não há página de detalhes nem capturas de tela.
- Os repositórios adicionados pela loja são sempre do escopo do usuário.
- A licença exibida no diálogo "Sobre" é GPL-3.0; ela pode ser trocada em `act_about()`.

## 4. Makefile

O `Makefile` automatiza a compilação, a instalação e a remoção.

**Variáveis** (todas podem ser sobrescritas na linha de comando):

| Variável | Valor padrão | Uso |
| --- | --- | --- |
| `CC` | `gcc` | Compilador. |
| `CFLAGS` | `-O2 -Wall` | Otimização e avisos. |
| `PKG` | `gtk+-3.0` | Pacote consultado pelo `pkg-config`. |
| `PREFIX` | `/usr/local` | Raiz da instalação. |
| `APPID` | `io.github.xfcestore.Store` | ID da aplicação, usado no nome do `.desktop`. |

**Alvos**

- `make` (alvo `all`, que gera `xfce-store`): compila `xfce-store.c` com as flags e bibliotecas fornecidas por `pkg-config --cflags --libs gtk+-3.0`. Nenhuma biblioteca adicional é necessária.
- `make install`: instala `xfce-store` em `$(PREFIX)/bin` (permissão 755) e `$(APPID).desktop` em `$(PREFIX)/share/applications` (permissão 644). Aceita `DESTDIR` para empacotamento.
- `make uninstall`: remove os dois arquivos instalados.
- `make clean`: remove o binário gerado.

Os alvos `all`, `install`, `uninstall` e `clean` estão declarados em `.PHONY`.

**Exemplos**

```
make                                  # compila
sudo make install                     # instala em /usr/local
sudo make PREFIX=/usr install         # instala em /usr
sudo make uninstall                   # remove o que foi instalado em /usr/local
make CFLAGS="-O2 -Wall -Wextra"       # compila com mais avisos
```

## 5. io.github.xfcestore.Store.desktop

É a entrada de menu no padrão freedesktop. Depois de instalada, a loja aparece nos menus do XFCE e pode ser buscada pelo lançador. O nome do arquivo é o mesmo ID usado pela aplicação, que é como os ambientes associam a janela ao atalho.

| Chave | Valor | Explicação |
| --- | --- | --- |
| `Type` | `Application` | Indica que é um aplicativo. |
| `Name` | `Software Store` | Nome em inglês (fallback). |
| `Name[pt_BR]` | `Loja de Aplicativos` | Nome em português do Brasil. |
| `Comment` / `Comment[pt_BR]` | Descrição curta | Texto da dica do item no menu, em cada idioma. |
| `MimeType` | `application/vnd.debian.binary-package;application/x-deb;application/x-debian-package;` | Faz a loja aparecer em "Abrir com" para arquivos `.deb`. |
| `Exec` | `xfce-store %F` | Comando executado; o binário precisa estar no `PATH` (`/usr/local/bin` normalmente está). |
| `Icon` | `system-software-install` | Ícone do tema, o mesmo usado na janela. |
| `Terminal` | `false` | Não abre terminal. |
| `StartupNotify` | `true` | Permite o indicador de carregamento ao abrir pelo menu. |
| `StartupWMClass` | `xfce-store` | Associa a janela ao atalho no painel, no X11 (é o nome do binário). |
| `Categories` | `System;PackageManager;GTK;` | Coloca a loja na seção de sistema e gerenciadores de pacotes do menu. |
| `Keywords` | `apps;flatpak;flathub;apt;store;loja;instalar;` | Palavras que ajudam a encontrá-la na busca do menu. |

Se o menu não atualizar, rode `update-desktop-database ~/.local/share/applications` ou, para instalação global, `sudo update-desktop-database`. Quem tinha a versão 1.1 instalada deve remover o antigo `xfce-store.desktop` de `$(PREFIX)/share/applications`.

## 6. Como os arquivos se conectam

```
xfce-store.c  --(make, pkg-config gtk+-3.0)-->  binário xfce-store
binário       --(make install)-->  $(PREFIX)/bin/xfce-store
io.github.xfcestore.Store.desktop --(make install)--> $(PREFIX)/share/applications/
menu do XFCE  --(Exec=xfce-store)-->  abre a loja
```

Fluxo de dados em execução:

```
flatpak remotes ──► repositórios (usuário/sistema) ──► appstream.xml.gz ──┐
AppStream DEP-11 (yml.gz) + apt-cache dumpavail/Debtags + ícones ─────────┤
                                                                          ▼
                                    cache em ~/.cache/xfce-store  ──►  lista única ordenada
                                                                          ▼
                          filtros (categoria, fonte, busca) ──► lista na tela ──► instalar/remover
```

## 7. Instalação e primeiro uso

```
sudo apt install build-essential pkg-config libgtk-3-dev flatpak
sudo apt install polkitd pkexec         # Debian 12 / Ubuntu 24.04 ou mais novos
sudo apt install policykit-1            # em versões mais antigas, no lugar da linha acima
sudo apt install policykit-1-gnome      # ou xfce-polkit, se não houver agente polkit
sudo apt install appstream              # recomendado: nomes, categorias e ícones dos apps Debian
sudo apt update                         # baixa os catálogos AppStream
cd xfce-store
make
./xfce-store                            # teste direto
sudo make install                       # instala o binário e o atalho de menu
```

Na primeira abertura, responda à configuração inicial com **Continuar**. A primeira leitura dos catálogos é mais lenta; depois ela usa o cache.

## 8. Solução de problemas

| Sintoma | O que fazer |
| --- | --- |
| Lista vazia no Flatpak | Verifique se há repositórios ativos em Configurações. Rode `flatpak remotes` e `flatpak update --appstream`. |
| Lista vazia no Debian | Instale `appstream` e rode `sudo apt update`. Para conferir, veja se existem arquivos em `/var/lib/swcatalog/yaml` (ou `/var/lib/app-info/yaml`) e rode `apt-cache dumpavail \| head`. |
| Apps Debian com o nome do pacote em vez do nome do app | O app veio só do Debtags; instale `appstream` e rode `sudo apt update`. |
| Apps Debian sem ícone | Instale o pacote `appstream` e rode `sudo apt update`. |
| Senha não é pedida | Falta um agente polkit na sessão; instale `policykit-1-gnome` ou `xfce-polkit`. |
| A janela não fecha | Há uma instalação ou remoção em andamento; aguarde o fim. |
| Uma operação falhou | Ative a área de logs nas Configurações para ver a saída dos comandos. |
| Catálogo desatualizado | Use `F5` (Atualizar catálogos e lista de pacotes) ou apague `~/.cache/xfce-store/*.tsv`. |
| Rever a configuração inicial | Apague `~/.config/xfce-store/config.ini`. |
| Trocar o idioma | Escolha em Configurações e reabra a loja. |
| Atualizações Debian desativadas ("não foi possível calcular") | Rode `apt-get -s upgrade` no terminal para ver o erro (lista de pacotes quebrada, `dpkg --configure -a` pendente etc.). |
| A loja só oferece a atualização segura | Uma atualização completa removeria pacotes protegidos ou muitos pacotes; veja o motivo na página e resolva no terminal (`sudo apt full-upgrade`) depois de ler a lista. |
| "O pacote nvidia-driver não foi encontrado" | Ative `non-free` (e `non-free-firmware`) em `/etc/apt/sources.list` ou `/etc/apt/sources.list.d/`, use "Verificar atualizações" e tente de novo. |
| Cabeçalhos do kernel em execução indisponíveis | Rode "Verificar atualizações", aplique as atualizações, reinicie no kernel novo e tente de novo. |
| "A atualização completa instalaria um kernel sem os headers" | Os headers desse kernel ainda não estão no repositório. Aguarde e use "Verificar atualizações" mais tarde. |
| Driver NVIDIA instalado mas não carrega | Reinicie. Com Secure Boot, confira `dkms status` e `mokutil --sb-state`; use o botão Chave do Secure Boot… (seção NVIDIA) e conclua o cadastro na tela azul do próximo boot. |
| Pacotes "mantidos" | Normal no sid durante transições; tente de novo depois de `Verificar atualizações` ou use `apt full-upgrade` no terminal. |
| Quero proteger mais pacotes | Em `~/.config/xfce-store/config.ini`: `[updates]` e `protected=pacote1;prefixo-*;`. |
| Aviso de reinício não some | Reinicie o computador; o arquivo `/run/reboot-required` desaparece no boot. |
