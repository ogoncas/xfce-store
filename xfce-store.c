/* xfce-store: Flathub + Debian (apt) app store for XFCE, GTK3 */
#define _GNU_SOURCE
#include <gtk/gtk.h>
#include <glib/gstdio.h>
#include <string.h>
#include <sys/utsname.h>
#include <sys/statvfs.h>

#define APP_VERSION "1.9"
#define APP_ID "io.github.xfcestore.Store"   /* replace with an ID under a domain/account you own */
#define ICON_SZ 40
#define FLATHUB_URL "https://dl.flathub.org/repo/flathub.flatpakrepo"
#define CACHE_VER "v4"                       /* v4: category bits moved when "Updates" joined the sidebar */
#define APPSTREAM_MAX_AGE (24 * 3600)        /* seconds before the Flatpak appstream is refreshed on start */
#define _(s) tr(s)

typedef enum { SRC_FLATPAK, SRC_APT, N_SRC } Src;
static const char *SRC_NAME[N_SRC] = {"Flatpak", "Debian"};
typedef struct { char *name, *id, *desc, *icon, *markup, *remote, *skey; Src src; guint cats; } Entry;

/* ---------- i18n: English is the source language and the fallback ---------- */
static GHashTable *TR;

static const char *tr(const char *s) {
    const char *t = TR ? g_hash_table_lookup(TR, s) : NULL;
    return t ? t : s;
}

static void i18n_init(const char *lang) {   /* lang: "auto", "en" or "pt" */
    static const char *PT[][2] = {
        {"Software Store", "Loja de Aplicativos"},
        {"Install apps from Flathub and the Debian repositories.", "Instale apps do Flathub e dos repositórios Debian."},
        {"All apps", "Todos os apps"}, {"Installed", "Instalados"}, {"Multimedia", "Multimídia"},
        {"Office", "Escritório"}, {"Graphics", "Gráficos"}, {"Games", "Jogos"},
        {"Development", "Desenvolvimento"}, {"Education & Science", "Educação e Ciência"},
        {"Utilities", "Utilitários"}, {"System", "Sistema"},
        {"Search apps…", "Buscar aplicativos…"}, {"All sources", "Todas as fontes"},
        {"Install", "Instalar"}, {"Remove", "Remover"}, {"✔ Installed", "✔ Instalado"},
        {"%u apps", "%u apps"}, {"No apps found", "Nenhum app encontrado"},
        {"Loading catalogs…", "Carregando catálogos…"},
        {"Updating Flatpak catalogs…", "Atualizando catálogos Flatpak…"},
        {"Installing %s…", "Instalando %s…"}, {"Removing %s…", "Removendo %s…"},
        {"Updating package lists (apt update)…", "Atualizando lista de pacotes (apt update)…"},
        {"Details (log)", "Detalhes (log)"}, {"Refresh catalogs and package lists", "Atualizar catálogos e lista de pacotes"},
        {"About", "Sobre"},
        {"Settings", "Configurações"}, {"Flatpak repositories", "Repositórios Flatpak"},
        {"Enable Flathub", "Ativar o Flathub"}, {"Flathub is enabled.", "O Flathub está ativado."},
        {"Flathub is not enabled.", "O Flathub não está ativado."}, {"Name", "Nome"}, {"Add", "Adicionar"},
        {"Remove selected", "Remover selecionado"}, {"Repository name", "Nome do repositório"},
        {"Repository URL (.flatpakrepo)", "URL do repositório (.flatpakrepo)"},
        {"Show log area on the main screen", "Mostrar a área de logs na tela inicial"},
        {"Initial setup", "Configuração inicial"},
        {"Welcome! Choose how the store should start. You can change this later in Settings.",
         "Bem-vindo! Escolha como a loja deve começar. Você pode mudar isso depois em Configurações."},
        {"Enable Flathub (recommended)", "Ativar o Flathub (recomendado)"}, {"Continue", "Continuar"},
        {"flatpak is not installed.", "O flatpak não está instalado."}, {"Done.", "Concluído."},
        {"Language", "Idioma"}, {"Type", "Tipo"}, {"Automatic (system)", "Automático (sistema)"}, {"User", "Usuário"},
        {"Restart the store to apply the language.", "Reinicie a loja para aplicar o idioma."},
        {"Flathub is already enabled.", "O Flathub já está ativado."},
        {"Operation failed. Enable the log in Settings for details.",
         "A operação falhou. Ative o log em Configurações para ver os detalhes."},
        {"flatpak not found (sudo apt install flatpak): only Debian will be available.",
         "flatpak não encontrado (sudo apt install flatpak): só o Debian estará disponível."},
        {"== Done ==", "== Concluído =="}, {"== Failed ==", "== Falhou =="},
        {"Cancel", "Cancelar"},
        {"Checking what the removal would affect…", "Verificando o que a remoção afetaria…"},
        {"Removing %s will also remove these packages:", "Remover %s também removerá estes pacotes:"},
        {"An operation is still running. Wait for it to finish before closing.",
         "Uma operação ainda está em andamento. Aguarde o fim antes de fechar."},
        /* updates */
        {"Updates", "Atualizações"}, {"Updates (%u)", "Atualizações (%u)"},
        {"Check for updates", "Verificar atualizações"},
        {"Refreshes the package lists (asks for your password) and looks for updates.", "Atualiza a lista de pacotes (pede a senha) e procura atualizações."},
        {"Install package", "Instalar pacote"}, {"Reading the package…", "Lendo o pacote…"},
        {"This file is not a valid .deb package.", "Este arquivo não é um pacote .deb válido."},
        {"Version %s", "Versão %s"}, {"Installed %s → %s", "Instalada %s → %s"},
        {"Version %s (already installed)", "Versão %s (já instalada)"},
        {"A newer version (%s) is already installed. Installing an older one (%s) is not offered here.", "Uma versão mais nova (%s) já está instalada. Instalar uma mais antiga (%s) não é oferecido aqui."},
        {"Size on disk: %s", "Tamanho no disco: %s"}, {"Maintainer: %s", "Mantenedor: %s"},
        {"This package is for the %s architecture, which this system does not support.", "Este pacote é para a arquitetura %s, que este sistema não suporta."},
        {"Checking dependencies…", "Verificando dependências…"},
        {"Cannot install: %s", "Não é possível instalar: %s"}, {"see the details", "veja os detalhes"},
        {"Installing it would remove protected packages: %s.", "Instalar removeria pacotes protegidos: %s."},
        {"Not enough free disk space (less than 1 GB).", "Pouco espaço livre em disco (menos de 1 GB)."},
        {"No additional packages are needed.", "Nenhum pacote adicional é necessário."},
        {"Dependencies to install (%u): %s", "Dependências a instalar (%u): %s"},
        {"Will remove: %s", "Vai remover: %s"},
        {"Reinstall", "Reinstalar"}, {"Install anyway", "Instalar mesmo assim"}, {"Reinstall anyway", "Reinstalar mesmo assim"},
        {"Close", "Fechar"}, {"Details", "Detalhes"},
        {"Verifying the installation plan…", "Verificando o plano de instalação…"},
        {"Done. The package was installed.", "Pronto. O pacote foi instalado."},
        {"Installation failed. See the details below.", "A instalação falhou. Veja os detalhes abaixo."},
        {"NVIDIA drivers", "Drivers NVIDIA"}, {"Install NVIDIA driver…", "Instalar driver NVIDIA…"},
        {"Install NVIDIA driver", "Instalar driver NVIDIA"},
        {"%s\nDriver installed: version %s. Its future updates arrive with the system updates above.", "%s\nDriver instalado: versão %s. As próximas atualizações dele chegam junto com as do sistema, acima."},
        {"%s\nThe proprietary driver (nvidia-driver) is not installed.", "%s\nO driver proprietário (nvidia-driver) não está instalado."},
        {"Calculating the NVIDIA driver installation…", "Calculando a instalação do driver NVIDIA…"},
        {"Verifying the NVIDIA installation plan…", "Verificando o plano de instalação da NVIDIA…"},
        {"Installing the NVIDIA driver…", "Instalando o driver NVIDIA…"},
        {"Could not calculate the installation: %s", "Não foi possível calcular a instalação: %s"},
        {"The nvidia-driver package was not found. Enable the non-free component in your APT sources, then use \"Check for updates\" and try again.", "O pacote nvidia-driver não foi encontrado. Ative o componente non-free nas fontes do APT, use \"Verificar atualizações\" e tente de novo."},
        {"Kernel headers for the running kernel are not available in the archive. Update the system, restart into the newest kernel and try again.", "Os cabeçalhos do kernel em execução não estão disponíveis no repositório. Atualize o sistema, reinicie no kernel mais novo e tente de novo."},
        {"Everything needed is already installed.", "Tudo o que é necessário já está instalado."},
        {"Installing the driver would remove protected packages: %s. Nothing was changed.", "Instalar o driver removeria pacotes protegidos: %s. Nada foi alterado."},
        {"Not enough free disk space (less than 1 GB). Free some space before installing the driver.", "Pouco espaço livre em disco (menos de 1 GB). Libere espaço antes de instalar o driver."},
        {"NVIDIA: %u to install or upgrade, %u to remove", "NVIDIA: %u a instalar ou atualizar, %u a remover"},
        {"The driver module is built with DKMS for the running kernel (%s). This can take several minutes; do not turn the computer off.", "O módulo do driver é compilado com DKMS para o kernel em execução (%s). Isso pode levar vários minutos; não desligue o computador."},
        {"The open-source nouveau driver will be disabled. A restart is needed to start using the NVIDIA driver.", "O driver livre nouveau será desativado. É preciso reiniciar para começar a usar o driver NVIDIA."},
        {"Secure Boot is enabled. After you confirm, a window will help you register the signing key that lets the module load.", "O Secure Boot está ativado. Depois que você confirmar, uma janela ajudará a cadastrar a chave de assinatura que permite carregar o módulo."},
        {"Also install the CUDA toolkit (optional, several GB)", "Instalar também o CUDA toolkit (opcional, vários GB)"},
        {"CUDA toolkit (nvidia-cuda-toolkit): the nvcc compiler and the development libraries for programs that compute on the GPU. You need it to write CUDA code or to build software with CUDA support from source (for example llama.cpp, or extensions for PyTorch and TensorFlow). You do not need it to run such programs, to play, to watch videos or to encode with NVENC: the driver already brings what they use (libcuda1, NVENC, NVDEC, VDPAU). The download is several GB.", "CUDA toolkit (nvidia-cuda-toolkit): o compilador nvcc e as bibliotecas de desenvolvimento para programas que calculam na GPU. Você precisa dele para escrever código CUDA ou para compilar programas com suporte a CUDA a partir do código-fonte (por exemplo llama.cpp, ou extensões do PyTorch e do TensorFlow). Você não precisa dele para executar esses programas, jogar, assistir vídeos ou codificar com NVENC: o driver já traz o que eles usam (libcuda1, NVENC, NVDEC, VDPAU). O download tem vários GB."},
        {"Secure Boot key", "Chave do Secure Boot"}, {"Secure Boot key…", "Chave do Secure Boot…"},
        {"Secure Boot is enabled, so the kernel only loads modules signed with a key that you have registered. The NVIDIA module is built on this computer and signed with a key made for it. Choose a one-time password now: at the next restart a blue screen will ask for it to finish registering the key.", "O Secure Boot está ativado, então o kernel só carrega módulos assinados com uma chave que você cadastrou. O módulo NVIDIA é compilado neste computador e assinado com uma chave feita para ele. Escolha agora uma senha de uso único: na próxima reinicialização uma tela azul vai pedi-la para concluir o cadastro da chave."},
        {"One-time password", "Senha de uso único"}, {"Repeat the password", "Repita a senha"},
        {"Use 8 to 16 letters and numbers only. The screen where you will type it uses a US keyboard layout.", "Use de 8 a 16 letras e números, só isso. A tela onde você vai digitá-la usa o teclado no padrão americano."},
        {"Register key", "Cadastrar chave"}, {"Skip", "Pular"},
        {"The passwords do not match.", "As senhas não conferem."},
        {"The password must have 8 to 16 letters and numbers.", "A senha deve ter de 8 a 16 letras e números."},
        {"Registering the key…", "Cadastrando a chave…"},
        {"Could not prepare the password.", "Não foi possível preparar a senha."},
        {"Could not register the key: %s", "Não foi possível cadastrar a chave: %s"},
        {"The key was queued for registration. Restart the computer after the installation: on the blue \"MOK management\" screen choose Enroll MOK, then Continue, then Yes, type the password you just chose and select Reboot. Until then the NVIDIA module will not load.", "A chave entrou na fila de cadastro. Reinicie o computador depois da instalação: na tela azul \"MOK management\" escolha Enroll MOK, depois Continue, depois Yes, digite a senha que você acabou de escolher e selecione Reboot. Até lá o módulo NVIDIA não vai carregar."},
        {"The signing key is already registered.", "A chave de assinatura já está cadastrada."},
        {"The mokutil tool was not found, so the key cannot be registered from here. Install the mokutil package and try again from the Updates page.", "A ferramenta mokutil não foi encontrada, então a chave não pode ser cadastrada por aqui. Instale o pacote mokutil e tente de novo pela página Atualizações."},
        {"Checking the Secure Boot key…", "Verificando a chave do Secure Boot…"},
        {"The package state changed since the review. Nothing was changed; try again.", "O estado dos pacotes mudou desde a revisão. Nada foi alterado; tente de novo."},
        {"The NVIDIA driver was installed. Restart to start using it.", "O driver NVIDIA foi instalado. Reinicie para começar a usá-lo."}, {"Update", "Atualizar"}, {"Update anyway", "Atualizar mesmo assim"},
        {"Upgrade", "Atualizar"}, {"New", "Novo"}, {"Held back", "Retido"},
        {"Remove (installed by you)", "Remover (instalado por você)"},
        {"Package", "Pacote"}, {"Change", "Mudança"}, {"Action", "Ação"}, {"Source", "Fonte"}, {"Size", "Tamanho"},
        {"Checking for updates…", "Verificando atualizações…"},
        {"Everything is up to date.", "Tudo está atualizado."},
        {"%u updates available", "%u atualizações disponíveis"},
        {"Debian (%u)", "Debian (%u)"}, {"Flatpak (%u)", "Flatpak (%u)"},
        {"Not enough free disk space (less than 1 GB). Free some space before updating Debian packages.",
         "Pouco espaço livre em disco (menos de 1 GB). Libere espaço antes de atualizar os pacotes Debian."},
        {"Safe mode: packages are never removed. Updates that need new or removed packages stay held back.",
         "Modo seguro: pacotes nunca são removidos. Atualizações que exigem pacotes novos ou remoções ficam retidas."},
        {"The full update would remove protected packages: %s.",
         "A atualização completa removeria pacotes protegidos: %s."},
        {"The full update would remove %s packages, too many to apply automatically.",
         "A atualização completa removeria %s pacotes, o que é demais para aplicar automaticamente."},
        {"The full update could not be calculated (common during transitions in Debian unstable): %s",
         "A atualização completa não pôde ser calculada (comum durante transições no Debian unstable): %s"},
        {"The update could not be calculated: %s", "A atualização não pôde ser calculada: %s"},
        {"see the log for details", "veja o log para detalhes"},
        {"Only safe updates (no removals) will be applied.", "Só as atualizações seguras (sem remoções) serão aplicadas."},
        {"Debian updates are disabled until this is resolved.", "As atualizações do Debian ficam desativadas até isso ser resolvido."},
        {"%u packages are held back and will not be updated.", "%u pacotes estão retidos e não serão atualizados."},
        {"Could not check Flatpak updates (no network?). See the log.",
         "Não foi possível verificar as atualizações do Flatpak (sem rede?). Veja o log."},
        {"Debian package lists are %u hours old. Update them for a current view.",
         "As listas de pacotes do Debian têm %u horas. Atualize-as para ver o estado atual."},
        {"A restart is needed to finish the updates.", "É preciso reiniciar para concluir as atualizações."},
        {"The system asked for a restart to finish updating.", "O sistema pediu uma reinicialização para concluir as atualizações."},
        {"Requested by: %s.", "Pedido por: %s."},
        {"A newer kernel (%s) is installed, but %s is running.", "Um kernel mais novo (%s) está instalado, mas %s está em execução."},
        {"Verifying the update plan…", "Verificando o plano de atualização…"},
        {"The package state changed since the check. Nothing was changed; review the new list.",
         "O estado dos pacotes mudou desde a verificação. Nada foi alterado; revise a nova lista."},
        {"Updating Debian packages…", "Atualizando pacotes Debian…"},
        {"Updating Flatpak apps…", "Atualizando apps Flatpak…"},
        {"Review updates", "Revisar atualizações"},
        {"Review what will change before continuing.", "Revise o que vai mudar antes de continuar."},
        {"Debian: %u to upgrade, %u new, %u to remove", "Debian: %u a atualizar, %u novos, %u a remover"},
        {"Flatpak: %u updates", "Flatpak: %u atualizações"},
        {"Packages will be removed. Review the list carefully.", "Pacotes serão removidos. Revise a lista com cuidado."},
        {"Some of them were installed by you.", "Alguns deles foram instalados por você."},
        {"Safe mode: nothing will be removed.", "Modo seguro: nada será removido."},
        {"This update includes %s. A restart will probably be needed afterwards.",
         "Esta atualização inclui %s. Provavelmente será preciso reiniciar depois."},
        {"Never remove packages when updating (safe mode)", "Nunca remover pacotes ao atualizar (modo seguro)"},
        {"The full update would install a kernel without its headers (%s), so DKMS modules such as NVIDIA could not be built for it.",
         "A atualização completa instalaria um kernel sem os headers (%s), e os módulos DKMS, como o da NVIDIA, não poderiam ser compilados para ele."},
        {"What is the CUDA toolkit?", "O que é o CUDA toolkit?"},
        {"Kernel headers were added so that DKMS modules (such as NVIDIA) can be built.",
         "Os headers do kernel foram incluídos para que os módulos DKMS (como o da NVIDIA) possam ser compilados."}};
    /* Brazilian Portuguese is the only Portuguese translation; it is used for every pt_* locale
       because it is closer to pt_PT than English is. */
    gboolean pt = !g_strcmp0(lang, "pt") || (g_strcmp0(lang, "en") && g_str_has_prefix(g_get_language_names()[0], "pt"));
    if (!pt) return;
    TR = g_hash_table_new(g_str_hash, g_str_equal);
    for (guint i = 0; i < G_N_ELEMENTS(PT); i++) g_hash_table_insert(TR, (gpointer)PT[i][0], (gpointer)PT[i][1]);
}

/* ---------- categories ---------- */
enum { CAT_ALL, CAT_INST, CAT_UPD, CAT_NET, CAT_MEDIA, CAT_OFFICE, CAT_GFX, CAT_GAMES, CAT_DEV, CAT_EDU, CAT_UTIL, CAT_SYS, N_CATS,
       CAT_SET = N_CATS };                  /* the Settings page: not a category, just another sidebar entry */
static const char *CAT_NAME[] = {"All apps", "Installed", "Updates", "Internet", "Multimedia", "Office", "Graphics", "Games",
    "Development", "Education & Science", "Utilities", "System"};
static const char *CAT_ICON[] = {"view-grid-symbolic", "emblem-ok-symbolic", "software-update-available-symbolic",
    "network-workgroup-symbolic",
    "applications-multimedia-symbolic", "x-office-document-symbolic", "applications-graphics-symbolic",
    "applications-games-symbolic", "applications-engineering-symbolic", "applications-science-symbolic",
    "applications-utilities-symbolic", "preferences-system-symbolic"};
/* freedesktop categories -> store categories */
static const char *CAT_KEYS[] = {NULL, NULL, NULL,
    " Network WebBrowser Email Chat InstantMessaging IRCClient P2P FileTransfer News RemoteAccess VideoConference Feed ",
    " AudioVideo Audio Video Music Player Recorder Midi Mixer Sequencer Tuner TV DiscBurning AudioVideoEditing ",
    " Office WordProcessor Spreadsheet Presentation Calendar ContactManagement Database Finance Dictionary Publishing ProjectManagement ",
    " Graphics 2DGraphics 3DGraphics RasterGraphics VectorGraphics Photography Scanning OCR Viewer ",
    " Game ArcadeGame BoardGame CardGame RolePlaying Simulation StrategyGame LogicGame ActionGame AdventureGame BlocksGame Emulator Sports ",
    " Development IDE Debugger Building GUIDesigner Profiling RevisionControl WebDevelopment Translation ",
    " Education Science Math Astronomy Biology Chemistry Physics Geography Geology Electronics Engineering Languages Literature Maps History Robotics ArtificialIntelligence DataVisualization MedicalSoftware NumericalAnalysis ",
    " Utility TextEditor Archiving Compression FileManager Calculator Accessibility Clock TextTools Documentation ",
    " System Settings Monitor PackageManager Security TerminalEmulator FileTools Filesystem HardwareSettings DesktopSettings Printing "};

static guint cat_bit(const char *c) {
    char *t = g_strdup_printf(" %s ", c); guint r = 0;
    for (int i = CAT_NET; i < N_CATS; i++) if (strstr(CAT_KEYS[i], t)) r |= 1u << i;
    g_free(t); return r;
}

static guint sec_bit(const char *s) {   /* Debian section -> category */
    static const struct { const char *n; int c; } M[] = {
        {"games", CAT_GAMES}, {"graphics", CAT_GFX}, {"sound", CAT_MEDIA}, {"video", CAT_MEDIA},
        {"web", CAT_NET}, {"net", CAT_NET}, {"mail", CAT_NET}, {"news", CAT_NET}, {"comm", CAT_NET}, {"httpd", CAT_NET},
        {"text", CAT_OFFICE}, {"doc", CAT_OFFICE}, {"tex", CAT_OFFICE}, {"database", CAT_OFFICE},
        {"devel", CAT_DEV}, {"vcs", CAT_DEV}, {"debug", CAT_DEV}, {"java", CAT_DEV}, {"python", CAT_DEV},
        {"perl", CAT_DEV}, {"ruby", CAT_DEV}, {"golang", CAT_DEV}, {"rust", CAT_DEV}, {"haskell", CAT_DEV},
        {"lisp", CAT_DEV}, {"ocaml", CAT_DEV}, {"php", CAT_DEV}, {"javascript", CAT_DEV}, {"interpreters", CAT_DEV},
        {"embedded", CAT_DEV},
        {"science", CAT_EDU}, {"math", CAT_EDU}, {"electronics", CAT_EDU}, {"hamradio", CAT_EDU}, {"education", CAT_EDU},
        {"admin", CAT_SYS}, {"kernel", CAT_SYS}, {"shells", CAT_SYS}, {"otherosfs", CAT_SYS},
        {"x11", CAT_UTIL}, {"gnome", CAT_UTIL}, {"kde", CAT_UTIL}, {"xfce", CAT_UTIL}, {"editors", CAT_UTIL},
        {"utils", CAT_UTIL}, {"fonts", CAT_UTIL}};
    if (s && strchr(s, '/')) s = strchr(s, '/') + 1;      /* strip "contrib/", "non-free/" */
    for (guint i = 0; s && i < G_N_ELEMENTS(M); i++) if (!strcmp(s, M[i].n)) return 1u << M[i].c;
    return 1u << CAT_UTIL;
}

static void entry_free(gpointer p) {
    Entry *e = p; g_free(e->name); g_free(e->id); g_free(e->desc); g_free(e->icon); g_free(e->markup);
    g_free(e->remote); g_free(e->skey); g_free(e);
}

/* ---------- on-disk catalog cache (tab separated, keyed by source mtime) ---------- */
static gint64 mtime(const char *path) { GStatBuf st; return g_stat(path, &st) == 0 ? (gint64)st.st_mtime : 0; }

static char *cache_file(Src s) {
    char *dir = g_build_filename(g_get_user_cache_dir(), "xfce-store", NULL);
    g_mkdir_with_parents(dir, 0755);
    char *f = g_build_filename(dir, s == SRC_FLATPAK ? "flathub.tsv" : "apt.tsv", NULL);
    g_free(dir); return f;
}

static GPtrArray *cache_load(Src s, gint64 key) {
    char *f = cache_file(s), *txt = NULL, *hdr = g_strdup_printf(CACHE_VER "\t%" G_GINT64_FORMAT, key);
    GPtrArray *out = NULL;
    if (key && g_file_get_contents(f, &txt, NULL, NULL)) {
        char **l = g_strsplit(txt, "\n", -1);
        if (!g_strcmp0(l[0], hdr)) {
            out = g_ptr_array_new_with_free_func(entry_free);
            for (int i = 1; l[i]; i++) {
                char **c = g_strsplit(l[i], "\t", 6);
                if (g_strv_length(c) != 6) { g_strfreev(c); continue; }
                Entry *e = g_new0(Entry, 1);
                e->name = c[0]; e->id = c[1]; e->desc = c[2]; e->src = s;
                e->cats = g_ascii_strtoull(c[5], NULL, 10);
                if (*c[3]) e->icon = c[3]; else g_free(c[3]);
                if (*c[4]) e->remote = c[4]; else g_free(c[4]);
                g_free(c[5]); g_free(c);
                g_ptr_array_add(out, e);
            }
        }
        g_strfreev(l); g_free(txt);
    }
    g_free(f); g_free(hdr); return out;
}

static void put(GString *g, const char *s) {
    for (; s && *s; s++) g_string_append_c(g, *s == '\t' || *s == '\n' || *s == '\r' ? ' ' : *s);
    g_string_append_c(g, '\t');
}

static void cache_save(Src s, gint64 key, GPtrArray *a) {
    if (!key) return;
    GString *g = g_string_new(NULL);
    g_string_append_printf(g, CACHE_VER "\t%" G_GINT64_FORMAT "\n", key);
    for (guint i = 0; i < a->len; i++) {
        Entry *e = a->pdata[i];
        put(g, e->name); put(g, e->id); put(g, e->desc); put(g, e->icon); put(g, e->remote);
        g_string_append_printf(g, "%u\n", e->cats);
    }
    char *f = cache_file(s); g_file_set_contents(f, g->str, g->len, NULL);
    g_free(f); g_string_free(g, TRUE);
}

/* ---------- background load job: task data shared by both catalog threads ---------- */
typedef struct { char **specs; guint gen; } Load;   /* specs: "scope\tname" of Flatpak remotes (NULL for apt) */
static void load_free(gpointer p) { Load *l = p; g_strfreev(l->specs); g_free(l); }

/* ---------- Flathub catalog: appstream.xml.gz parsed in a worker thread ---------- */
enum { F_NONE, F_ID, F_NAME, F_SUM, F_CAT, F_ICON };
typedef struct { GPtrArray *out; Entry *cur; GString *txt; int depth, field; const char *dir, *remote; } P;

static const char *attr(const char **n, const char **v, const char *k) {
    for (; *n; n++, v++) if (!strcmp(*n, k)) return *v;
    return NULL;
}

static void p_start(GMarkupParseContext *c, const char *el, const char **an, const char **av, gpointer d, GError **e) {
    P *p = d; p->depth++;
    if (p->depth == 2 && !strcmp(el, "component")) {
        const char *t = attr(an, av, "type");
        p->cur = t && (!strcmp(t, "desktop-application") || !strcmp(t, "desktop")) ? g_new0(Entry, 1) : NULL;
        if (p->cur) { p->cur->src = SRC_FLATPAK; p->cur->remote = g_strdup(p->remote); }
    } else if (p->cur && p->depth == 3 && !attr(an, av, "xml:lang")) {   /* untranslated fields only */
        if (!strcmp(el, "id")) p->field = F_ID;
        else if (!strcmp(el, "name")) p->field = F_NAME;
        else if (!strcmp(el, "summary")) p->field = F_SUM;
        else if (!strcmp(el, "icon") && !g_strcmp0(attr(an, av, "type"), "cached") && !g_strcmp0(attr(an, av, "width"), "64"))
            p->field = F_ICON;
    } else if (p->cur && p->depth == 4 && !strcmp(el, "category")) p->field = F_CAT;
    if (p->field) g_string_truncate(p->txt, 0);
}

static void p_end(GMarkupParseContext *c, const char *el, gpointer d, GError **e) {
    P *p = d;
    if (p->field) {
        const char *t = p->txt->str; Entry *x = p->cur;
        switch (p->field) {
        case F_ID: if (!x->id) { x->id = g_strdup(t); if (g_str_has_suffix(x->id, ".desktop")) x->id[strlen(x->id) - 8] = 0; } break;
        case F_NAME: if (!x->name) x->name = g_strdup(t); break;
        case F_SUM: if (!x->desc) x->desc = g_strdup(t); break;
        case F_CAT: x->cats |= cat_bit(t); break;
        case F_ICON: if (!x->icon) x->icon = g_build_filename(p->dir, "icons", "64x64", t, NULL); break;
        }
        p->field = F_NONE;
    }
    if (p->depth == 2 && p->cur) {
        if (!p->cur->cats) p->cur->cats = 1u << CAT_UTIL;           /* uncategorized apps are still browsable */
        if (p->cur->id && p->cur->name) g_ptr_array_add(p->out, p->cur); else entry_free(p->cur);
        p->cur = NULL;
    }
    p->depth--;
}

static void p_text(GMarkupParseContext *c, const char *t, gsize len, gpointer d, GError **e) {
    P *p = d; if (p->field) g_string_append_len(p->txt, t, len);
}

/* Flatpak's own architecture names differ from uname() on 32-bit x86 and ARM */
static const char *fp_arch(void) {
    static char arch[32]; struct utsname u; uname(&u);
    const char *m = u.machine;
    if (!strcmp(m, "i686") || !strcmp(m, "i586") || !strcmp(m, "i486") || !strcmp(m, "i386")) m = "i386";
    else if (g_str_has_prefix(m, "armv")) m = "arm";
    g_strlcpy(arch, m, sizeof arch);
    return arch;
}

static char *fp_dir(const char *remote, const char *scope) {   /* appstream dir of a remote */
    const char *env = g_getenv(!strcmp(scope, "user") ? "FLATPAK_USER_DIR" : "FLATPAK_SYSTEM_DIR");
    char *base = env && *env ? g_strdup(env)
               : !strcmp(scope, "user") ? g_build_filename(g_get_user_data_dir(), "flatpak", NULL)
               : g_strdup("/var/lib/flatpak");
    char *d = g_build_filename(base, "appstream", remote, fp_arch(), "active", NULL);
    g_free(base); return d;
}

static void parse_appstream(GPtrArray *out, const char *remote, const char *file, const char *dir) {
    GFile *gf = g_file_new_for_path(file);
    GFileInputStream *fs = g_file_read(gf, NULL, NULL);
    if (fs) {
        GZlibDecompressor *z = g_zlib_decompressor_new(G_ZLIB_COMPRESSOR_FORMAT_GZIP);
        GInputStream *in = g_converter_input_stream_new(G_INPUT_STREAM(fs), G_CONVERTER(z));
        P p = {out, NULL, g_string_new(NULL), 0, 0, dir, remote};
        GMarkupParser mp = {p_start, p_end, p_text, NULL, NULL};
        GMarkupParseContext *mc = g_markup_parse_context_new(&mp, 0, &p, NULL);
        char buf[65536]; gssize n;
        while ((n = g_input_stream_read(in, buf, sizeof buf, NULL, NULL)) > 0)
            if (!g_markup_parse_context_parse(mc, buf, n, NULL)) break;
        if (p.cur) entry_free(p.cur);
        g_markup_parse_context_free(mc); g_string_free(p.txt, TRUE);
        g_object_unref(in); g_object_unref(z); g_object_unref(fs);
    }
    g_object_unref(gf);
}

static char *appstream_file(const char *spec, char **name, char **dir) {   /* spec: "scope\tname" */
    char **p = g_strsplit(spec, "\t", 2);
    *name = g_strdup(p[1]); *dir = fp_dir(p[1], p[0]); g_strfreev(p);
    return g_build_filename(*dir, "appstream.xml.gz", NULL);
}

static void fp_thread(GTask *t, gpointer src, gpointer data, GCancellable *c) {
    char **specs = ((Load *)data)->specs, *n, *d;
    gint64 key = 0;                                 /* changes when a remote or its appstream changes */
    for (int i = 0; specs[i]; i++) {
        char *f = appstream_file(specs[i], &n, &d);
        key += mtime(f) + g_str_hash(specs[i]); g_free(f); g_free(n); g_free(d);
    }
    GPtrArray *out = cache_load(SRC_FLATPAK, key);
    if (!out) {
        out = g_ptr_array_new_with_free_func(entry_free);
        for (int i = 0; specs[i]; i++) {
            char *f = appstream_file(specs[i], &n, &d);
            parse_appstream(out, n, f, d); g_free(f); g_free(n); g_free(d);
        }
        cache_save(SRC_FLATPAK, key, out);
    }
    g_task_return_pointer(t, out, (GDestroyNotify)g_ptr_array_unref);
}

/* ---------- Debian catalog: AppStream (DEP-11) first, Debtags via apt-cache dumpavail as a complement ---------- */
static const char *ICON_BASES[] = {"/var/lib/swcatalog/icons", "/var/lib/app-info/icons",
                                   "/usr/share/swcatalog/icons", "/usr/share/app-info/icons", NULL};
static const char *YAML_BASES[] = {"/var/lib/swcatalog/yaml", "/var/lib/app-info/yaml",
                                   "/usr/share/swcatalog/yaml", "/usr/share/app-info/yaml", NULL};

static GHashTable *apt_icon_index(void) {   /* AppStream icon files are named <package>_<icon>.png */
    GHashTable *ic = g_hash_table_new_full(g_str_hash, g_str_equal, g_free, g_free);
    for (int i = 0; ICON_BASES[i]; i++) {
        GDir *d = g_dir_open(ICON_BASES[i], 0, NULL); const char *s;
        while (d && (s = g_dir_read_name(d))) {
            char *sd = g_build_filename(ICON_BASES[i], s, "64x64", NULL);
            GDir *d2 = g_dir_open(sd, 0, NULL); const char *f;
            while (d2 && (f = g_dir_read_name(d2))) {
                const char *u = strchr(f, '_'); if (!u) continue;
                char *k = g_strndup(f, u - f);
                if (g_hash_table_contains(ic, k)) g_free(k); else g_hash_table_insert(ic, k, g_build_filename(sd, f, NULL));
            }
            if (d2) g_dir_close(d2);
            g_free(sd);
        }
        if (d) g_dir_close(d);
    }
    return ic;
}

/* --- DEP-11 YAML (the AppStream catalog that apt/appstream keep in /var/lib/swcatalog/yaml) --- */
enum { D_NONE, D_NAME, D_SUM, D_CAT };
typedef struct { char *pkg, *name, *sum; guint cats; gboolean app; } Dep11;

static char *yaml_str(const char *s) {   /* trims and unquotes a YAML scalar */
    while (*s == ' ') s++;
    gsize n = strlen(s);
    while (n && (s[n - 1] == ' ' || s[n - 1] == '\r')) n--;
    GString *g = g_string_new(NULL);
    if (n >= 2 && (s[0] == '\'' || s[0] == '"') && s[n - 1] == s[0]) {
        char q = s[0];
        for (gsize i = 1; i < n - 1; i++) {
            if (q == '\'' && s[i] == '\'' && s[i + 1] == '\'') i++;          /* '' -> ' */
            else if (q == '"' && s[i] == '\\' && i + 1 < n - 1) i++;         /* \" -> " */
            g_string_append_c(g, s[i]);
        }
    } else g_string_append_len(g, s, n);
    return g_string_free(g, FALSE);
}

static void dep11_flush(Dep11 *d, GPtrArray *out, GHashTable *seen, GHashTable *ic) {
    if (d->app && d->pkg && d->name && !g_hash_table_contains(seen, d->pkg)) {
        Entry *e = g_new0(Entry, 1);
        const char *ip = g_hash_table_lookup(ic, d->pkg);
        e->name = d->name; d->name = NULL;
        e->desc = d->sum ? d->sum : g_strdup(""); d->sum = NULL;
        e->id = g_strdup(d->pkg); e->icon = g_strdup(ip ? ip : d->pkg);
        e->src = SRC_APT; e->cats = d->cats ? d->cats : 1u << CAT_UTIL;
        g_hash_table_add(seen, g_strdup(d->pkg)); g_ptr_array_add(out, e);
    }
    g_free(d->pkg); g_free(d->name); g_free(d->sum); memset(d, 0, sizeof *d);
}

static void scan_dep11_file(const char *path, GPtrArray *out, GHashTable *seen, GHashTable *ic) {
    GFile *gf = g_file_new_for_path(path);
    GFileInputStream *fs = g_file_read(gf, NULL, NULL);
    if (fs) {
        GInputStream *in = G_INPUT_STREAM(fs); GZlibDecompressor *z = NULL;
        if (g_str_has_suffix(path, ".gz")) {
            z = g_zlib_decompressor_new(G_ZLIB_COMPRESSOR_FORMAT_GZIP);
            in = g_converter_input_stream_new(G_INPUT_STREAM(fs), G_CONVERTER(z));
        }
        GDataInputStream *ds = g_data_input_stream_new(in);
        Dep11 d; memset(&d, 0, sizeof d);
        int sect = D_NONE; char *l;
        while ((l = g_data_input_stream_read_line(ds, NULL, NULL, NULL))) {
            if (!strcmp(l, "---") || !strcmp(l, "...")) { dep11_flush(&d, out, seen, ic); sect = D_NONE; }
            else if (g_str_has_prefix(l, "- ")) {                    /* list item of a top-level key */
                if (sect == D_CAT) { char *c = yaml_str(l + 2); d.cats |= cat_bit(c); g_free(c); }
            } else if (*l == ' ') {                                   /* nested value: only the untranslated "C" locale */
                const char *t = l; while (*t == ' ') t++;
                if (sect == D_NAME && !d.name && g_str_has_prefix(t, "C: ")) d.name = yaml_str(t + 3);
                else if (sect == D_SUM && !d.sum && g_str_has_prefix(t, "C: ")) d.sum = yaml_str(t + 3);
            } else if (*l && *l != '#') {                             /* top-level key */
                char *c = strchr(l, ':');
                if (c) {
                    gsize n = c - l; sect = D_NONE;
                    if (n == 4 && !strncmp(l, "Type", 4)) { char *t = yaml_str(c + 1); d.app = !strcmp(t, "desktop-application"); g_free(t); }
                    else if (n == 7 && !strncmp(l, "Package", 7)) { g_free(d.pkg); d.pkg = yaml_str(c + 1); }
                    else if (n == 4 && !strncmp(l, "Name", 4)) sect = D_NAME;
                    else if (n == 7 && !strncmp(l, "Summary", 7)) sect = D_SUM;
                    else if (n == 10 && !strncmp(l, "Categories", 10)) sect = D_CAT;
                }
            }
            g_free(l);
        }
        dep11_flush(&d, out, seen, ic);
        g_object_unref(ds);
        if (z) { g_object_unref(in); g_object_unref(z); }
        g_object_unref(fs);
    }
    g_object_unref(gf);
}

static void scan_dep11(GPtrArray *out, GHashTable *seen, GHashTable *ic) {
    for (int i = 0; YAML_BASES[i]; i++) {
        GDir *d = g_dir_open(YAML_BASES[i], 0, NULL); const char *f;
        while (d && (f = g_dir_read_name(d)))
            if (g_str_has_suffix(f, ".yml.gz") || g_str_has_suffix(f, ".yml")) {
                char *p = g_build_filename(YAML_BASES[i], f, NULL);
                scan_dep11_file(p, out, seen, ic); g_free(p);
            }
        if (d) g_dir_close(d);
    }
}

/* --- Debtags: graphical programs without an AppStream entry --- */
/* takes ownership of id/sec/desc; keeps only graphical programs */
static void apt_add(GPtrArray *out, GHashTable *seen, GHashTable *ic, char *id, char *sec, char *desc, GString *tags) {
    if (id && tags->len && strstr(tags->str, "role::program") &&
        (strstr(tags->str, "interface::x11") || strstr(tags->str, "uitoolkit::")) && !g_hash_table_contains(seen, id)) {
        Entry *e = g_new0(Entry, 1);
        const char *ip = g_hash_table_lookup(ic, id);
        e->name = g_strdup(id); e->id = g_strdup(id); e->desc = g_strdup(desc ? desc : "");
        e->icon = g_strdup(ip ? ip : id); e->src = SRC_APT; e->cats = sec_bit(sec);
        g_hash_table_add(seen, g_strdup(id)); g_ptr_array_add(out, e);
    }
    g_free(id); g_free(sec); g_free(desc); g_string_truncate(tags, 0);
}

static GPtrArray *scan_apt(void) {
    GPtrArray *out = g_ptr_array_new_with_free_func(entry_free);
    GHashTable *ic = apt_icon_index(), *seen = g_hash_table_new_full(g_str_hash, g_str_equal, g_free, NULL);
    scan_dep11(out, seen, ic);
    const char *v[] = {"apt-cache", "dumpavail", NULL};
    GSubprocess *sp = g_subprocess_newv(v, G_SUBPROCESS_FLAGS_STDOUT_PIPE | G_SUBPROCESS_FLAGS_STDERR_SILENCE, NULL);
    if (sp) {
        GDataInputStream *ds = g_data_input_stream_new(g_subprocess_get_stdout_pipe(sp));
        GString *tags = g_string_new(NULL); char *id = NULL, *sec = NULL, *desc = NULL; gboolean in_tag = FALSE;
        for (;;) {
            char *l = g_data_input_stream_read_line(ds, NULL, NULL, NULL);
            if (!l || !*l) {                         /* end of paragraph */
                apt_add(out, seen, ic, id, sec, desc, tags); id = sec = desc = NULL; in_tag = FALSE;
                if (!l) break;
            } else if (*l == ' ' || *l == '\t') { if (in_tag) g_string_append(tags, l); }   /* folded Tag: line */
            else {
                in_tag = FALSE;
                if (g_str_has_prefix(l, "Package: ")) { g_free(id); id = g_strdup(l + 9); }
                else if (g_str_has_prefix(l, "Section: ")) { g_free(sec); sec = g_strdup(l + 9); }
                else if ((g_str_has_prefix(l, "Description:") || g_str_has_prefix(l, "Description-en:")) && !desc) {
                    const char *c = strchr(l, ':') + 1; while (*c == ' ') c++;
                    desc = g_strdup(c);
                } else if (g_str_has_prefix(l, "Tag: ")) { in_tag = TRUE; g_string_assign(tags, l + 5); }
            }
            g_free(l);
        }
        g_string_free(tags, TRUE); g_object_unref(ds); g_object_unref(sp);
    }
    g_hash_table_destroy(ic); g_hash_table_destroy(seen);
    return out;
}

static gint64 apt_key(void) {   /* changes when the apt index or any AppStream data changes */
    gint64 key = mtime("/var/cache/apt/pkgcache.bin");
    for (int i = 0; ICON_BASES[i]; i++) key += mtime(ICON_BASES[i]);
    for (int i = 0; YAML_BASES[i]; i++) {
        GDir *d = g_dir_open(YAML_BASES[i], 0, NULL); const char *f;
        while (d && (f = g_dir_read_name(d))) { char *p = g_build_filename(YAML_BASES[i], f, NULL); key += mtime(p); g_free(p); }
        if (d) g_dir_close(d);
    }
    return key;
}

static void apt_thread(GTask *t, gpointer src, gpointer data, GCancellable *c) {
    gint64 key = apt_key();
    GPtrArray *out = cache_load(SRC_APT, key);
    if (!out) { out = scan_apt(); cache_save(SRC_APT, key, out); }
    g_task_return_pointer(t, out, (GDestroyNotify)g_ptr_array_unref);
}

/* ===== BEGIN updates logic (pure: GLib only, no GUI; tested on its own) ===== */
#define UPD_MAX_REMOVALS 25                 /* a full upgrade that removes more than this is never applied */
#define UPD_MIN_FREE_BYTES (1024LL * 1024 * 1024)

enum { RM_OK, RM_MANUAL, RM_PROTECTED };    /* why a removal matters */
typedef struct { char *name, *from, *to; } AptPkg;           /* from == NULL: newly installed */
typedef struct { char *name; int risk; } AptRm;
typedef struct {
    GPtrArray *inst, *remv, *kept;          /* AptPkg*, AptRm*, char* (held back) */
    char *need, *disk, *err;                /* download size, disk delta and first "E:" line, when apt says them */
    gboolean ok;                            /* the simulation succeeded */
    int n_prot, n_manual;                   /* removals that hit protected / manually installed packages */
} AptPlan;
typedef struct { char *id, *name, *branch, *remote, *scope, *size; gboolean app; } FpUpd;
typedef enum { UM_NONE, UM_FULL, UM_SAFE, UM_ERROR } UpdMode;
typedef enum { UN_NONE, UN_NEVER_REMOVE, UN_PROTECTED, UN_TOO_MANY, UN_FULL_FAILED, UN_SAFE_FAILED, UN_LOW_SPACE, UN_NO_HEADERS } UpdNote;

static void aptpkg_free(gpointer p) { AptPkg *x = p; g_free(x->name); g_free(x->from); g_free(x->to); g_free(x); }
static void aptrm_free(gpointer p) { AptRm *x = p; g_free(x->name); g_free(x); }
static void fpupd_free(gpointer p) {
    FpUpd *x = p; g_free(x->id); g_free(x->name); g_free(x->branch); g_free(x->remote); g_free(x->scope); g_free(x->size); g_free(x);
}

static void plan_free(AptPlan *p) {
    if (!p) return;
    g_ptr_array_unref(p->inst); g_ptr_array_unref(p->remv); g_ptr_array_unref(p->kept);
    g_free(p->need); g_free(p->disk); g_free(p->err); g_free(p);
}

static char *base_name(const char *n) { return g_strndup(n, strcspn(n, ": ")); }   /* "libc6:i386" -> "libc6" */

static gboolean glob_match(const char *p, const char *s) {   /* only "*" and "?" */
    for (; *p; p++, s++) {
        if (*p == '*') {
            while (p[1] == '*') p++;
            if (!p[1]) return TRUE;
            for (; *s; s++) if (glob_match(p + 1, s)) return TRUE;
            return glob_match(p + 1, s);
        }
        if (!*s || (*p != '?' && *p != *s)) return FALSE;
    }
    return !*s;
}

static gboolean pat_any(const char *const *pats, const char *name) {
    for (; pats && *pats; pats++) if (glob_match(*pats, name)) return TRUE;
    return FALSE;
}

static void plan_add_inst(AptPlan *p, const char *l) {       /* "Inst pkg [old] (new origin [arch])" */
    const char *n = l + 5; gsize len = strcspn(n, " ");
    if (!len) return;
    AptPkg *x = g_new0(AptPkg, 1); x->name = g_strndup(n, len);
    const char *r = n + len; while (*r == ' ') r++;
    if (*r == '[') {
        const char *e = strchr(r, ']');
        if (e) { if (e > r + 1) x->from = g_strndup(r + 1, e - r - 1); r = e + 1; while (*r == ' ') r++; }
    }
    if (*r == '(') { r++; gsize k = strcspn(r, " )"); if (k) x->to = g_strndup(r, k); }
    g_ptr_array_add(p->inst, x);
}

static void plan_add_remv(AptPlan *p, const char *l) {       /* "Remv pkg [old]" */
    const char *n = l + 5; gsize len = strcspn(n, " ");
    if (!len) return;
    AptRm *x = g_new0(AptRm, 1); x->name = g_strndup(n, len); g_ptr_array_add(p->remv, x);
}

/* Reads the output of "apt-get -s <full-upgrade|upgrade>" (run with LC_ALL=C).  The "Inst"/"Remv" lines are the
   contract of simulation mode; sizes and the held-back list are best effort and simply stay empty when absent. */
static AptPlan *plan_parse(const char *out, gboolean cmd_ok) {
    AptPlan *p = g_new0(AptPlan, 1);
    p->inst = g_ptr_array_new_with_free_func(aptpkg_free);
    p->remv = g_ptr_array_new_with_free_func(aptrm_free);
    p->kept = g_ptr_array_new_with_free_func(g_free);
    gboolean in_kept = FALSE;
    char **l = g_strsplit(out, "\n", -1);
    for (int i = 0; l[i]; i++) {
        char *s = g_strchomp(l[i]);
        if (in_kept) {
            if (*s == ' ') {                               /* indented, wrapped list of names */
                char **w = g_strsplit_set(s, " ", -1);
                for (int k = 0; w[k]; k++) if (*w[k]) g_ptr_array_add(p->kept, g_strdup(w[k]));
                g_strfreev(w); continue;
            }
            in_kept = FALSE;
        }
        const char *t = s; while (*t == ' ') t++;
        if (g_str_has_prefix(s, "Inst ")) plan_add_inst(p, s);
        else if (g_str_has_prefix(s, "Remv ")) plan_add_remv(p, s);
        else if (!strcmp(s, "The following packages have been kept back:") || !strcmp(s, "Not upgrading:")) in_kept = TRUE;
        else if (g_str_has_prefix(s, "Need to get ")) {      /* "Need to get 0 B/12.3 MB of archives." */
            const char *a = s + 12, *e = strstr(a, " of archives"), *sl = strchr(a, '/');
            if (sl && (!e || sl < e)) a = sl + 1;
            if (!p->need) p->need = e ? g_strndup(a, e - a) : g_strdup(a);
        } else if (g_str_has_prefix(s, "After this operation, ")) {
            const char *a = s + 22, *e = strstr(a, " of additional disk space");
            gboolean freed = strstr(s, "freed") != NULL;
            if (e && !p->disk) p->disk = g_strdup_printf("%s%.*s", freed ? "-" : "+", (int)(e - a), a);
        } else if (g_str_has_prefix(t, "Download size: ")) { if (!p->need) p->need = g_strdup(t + 15); }
        else if (g_str_has_prefix(t, "Space needed: ")) {
            const char *a = t + 14, *e = strstr(a, " /");
            if (!p->disk) p->disk = g_strdup_printf("+%.*s", e ? (int)(e - a) : (int)strlen(a), a);
        } else if (g_str_has_prefix(s, "E: ")) { if (!p->err) p->err = g_strdup(s + 3); }
    }
    g_strfreev(l);
    p->ok = cmd_ok && !p->err;
    return p;
}

/* packages whose removal is never accepted: the desktop, the boot and login chain, the package tools,
   the store itself and the distribution's own meta packages.  "extra" comes from config.ini. */
static const char *const PROT_PAT[] = {
    "systemd", "systemd-sysv", "udev", "dbus", "sudo", "polkitd", "policykit-1", "pkexec", "apt", "dpkg", "flatpak",
    "initramfs-tools", "initramfs-tools-core", "linux-base", "grub*", "shim*",
    "network-manager*", "wpasupplicant", "ifupdown",
    "xorg", "xserver-xorg*", "xfce4", "xfce4-session", "xfce4-panel", "xfce4-settings", "xfwm4", "xfdesktop4", "thunar",
    "lightdm*", "sddm", "gdm3", "slick-greeter", "task-xfce-desktop", "task-desktop", "desktop-base",
    "agbara-*", "xfce-store*", NULL};

static gboolean is_protected(const char *base, GHashTable *prot, char **extra, const char *running) {
    if (prot && g_hash_table_contains(prot, base)) return TRUE;              /* Essential, Protected, Priority: required */
    if (pat_any(PROT_PAT, base) || pat_any((const char *const *)extra, base)) return TRUE;
    if (g_str_has_prefix(base, "linux-image-") && g_ascii_isalpha(base[12])) return TRUE;   /* linux-image-amd64 &c. */
    if (g_str_has_prefix(base, "linux-headers-") && g_ascii_isalpha(base[14])) return TRUE; /* keeps DKMS working */
    if (running && *running) {                                                /* the kernel that is running now */
        const char *pre[] = {"linux-image-", "linux-modules-", "linux-modules-extra-", NULL};
        for (int i = 0; pre[i]; i++) {
            char *n = g_strdup_printf("%s%s", pre[i], running);
            gboolean hit = g_str_has_prefix(base, n); g_free(n);
            if (hit) return TRUE;
        }
    }
    return FALSE;
}

static void plan_classify(AptPlan *p, GHashTable *prot, GHashTable *manual, char **extra, const char *running) {
    p->n_prot = p->n_manual = 0;
    for (guint i = 0; i < p->remv->len; i++) {
        AptRm *r = p->remv->pdata[i]; char *b = base_name(r->name);
        if (is_protected(b, prot, extra, running)) { r->risk = RM_PROTECTED; p->n_prot++; }
        else if (manual && g_hash_table_contains(manual, b)) { r->risk = RM_MANUAL; p->n_manual++; }
        else r->risk = RM_OK;
        g_free(b);
    }
}

/* Which plan may be applied.  The full upgrade (what sid needs during transitions) is used only when it removes
   nothing protected and not too much; otherwise the conservative "upgrade" (never removes anything) is used. */
static UpdMode choose_plan(const AptPlan *full, const AptPlan *safe, gboolean never_remove, gboolean low_space,
                           gboolean no_headers, UpdNote *note) {
    gboolean safe_ok = safe && safe->ok && !safe->remv->len;
    *note = UN_NONE;
    if (low_space) { *note = UN_LOW_SPACE; return UM_ERROR; }
    if (never_remove) { if (safe_ok) { *note = UN_NEVER_REMOVE; return UM_SAFE; } *note = UN_SAFE_FAILED; return UM_ERROR; }
    if (full && full->ok) {
        if (!full->n_prot && full->remv->len <= UPD_MAX_REMOVALS && !no_headers) return UM_FULL;
        *note = full->n_prot ? UN_PROTECTED : full->remv->len > UPD_MAX_REMOVALS ? UN_TOO_MANY : UN_NO_HEADERS;
        return safe_ok ? UM_SAFE : UM_ERROR;
    }
    *note = UN_FULL_FAILED;
    return safe_ok ? UM_SAFE : UM_ERROR;
}

static int cmp_str(gconstpointer a, gconstpointer b) { return strcmp(*(char *const *)a, *(char *const *)b); }

/* the same plan always gives the same signature, whatever the order of the lines */
static char *plan_signature(const AptPlan *p) {
    GPtrArray *v = g_ptr_array_new_with_free_func(g_free);
    for (guint i = 0; i < p->inst->len; i++) {
        AptPkg *x = p->inst->pdata[i];
        g_ptr_array_add(v, g_strdup_printf("I %s %s %s", x->name, x->from ? x->from : "", x->to ? x->to : ""));
    }
    for (guint i = 0; i < p->remv->len; i++) g_ptr_array_add(v, g_strdup_printf("R %s", ((AptRm *)p->remv->pdata[i])->name));
    g_ptr_array_sort(v, cmp_str);
    GString *g = g_string_new(NULL);
    for (guint i = 0; i < v->len; i++) { g_string_append(g, v->pdata[i]); g_string_append_c(g, '\n'); }
    char *sum = g_compute_checksum_for_string(G_CHECKSUM_SHA256, g->str, -1);
    g_string_free(g, TRUE); g_ptr_array_unref(v);
    return sum;
}

/* packages in the plan that usually need a restart afterwards */
static GPtrArray *reboot_triggers(const AptPlan *p) {
    static const char *const PAT[] = {"linux-image-*", "libc6", "systemd", "dbus", "dbus-broker", "*-microcode", NULL};
    GPtrArray *v = g_ptr_array_new_with_free_func(g_free);
    for (guint i = 0; i < p->inst->len; i++) {
        char *b = base_name(((AptPkg *)p->inst->pdata[i])->name); gboolean dup = FALSE;
        for (guint k = 0; k < v->len; k++) if (!strcmp(v->pdata[k], b)) dup = TRUE;
        if (!dup && !g_str_has_suffix(b, "-dbg") && pat_any(PAT, b)) g_ptr_array_add(v, b); else g_free(b);
    }
    return v;
}

/* "dpkg-query -W -f='${Package}\t${Essential}\t${Priority}\t${Protected}\n'" -> names that must never go */
static GHashTable *prot_set_parse(const char *out) {
    GHashTable *h = g_hash_table_new_full(g_str_hash, g_str_equal, g_free, NULL);
    char **l = g_strsplit(out, "\n", -1);
    for (int i = 0; l[i]; i++) {
        char **f = g_strsplit(l[i], "\t", 4);
        if (g_strv_length(f) == 4 && *f[0] && !strchr(f[0], ' ') &&
            (!g_strcmp0(f[1], "yes") || !g_strcmp0(f[2], "required") || !g_strcmp0(f[3], "yes")))
            g_hash_table_add(h, base_name(f[0]));
        g_strfreev(f);
    }
    g_strfreev(l); return h;
}

static GHashTable *name_set_parse(const char *out) {          /* one package per line (apt-mark showmanual) */
    GHashTable *h = g_hash_table_new_full(g_str_hash, g_str_equal, g_free, NULL);
    char **l = g_strsplit(out, "\n", -1);
    for (int i = 0; l[i]; i++) { char *s = g_strstrip(l[i]); if (*s && !strchr(s, ' ')) g_hash_table_add(h, base_name(s)); }
    g_strfreev(l); return h;
}

/* Debian version order (dpkg's algorithm), used for kernel release strings such as "6.12.9-amd64" */
static int ver_order(int c) {
    if (g_ascii_isdigit(c)) return 0;
    if (g_ascii_isalpha(c)) return c;
    if (c == '~') return -1;
    return c ? c + 256 : 0;
}

static int ver_cmp(const char *a, const char *b) {
    while (*a || *b) {
        int diff = 0;
        while ((*a && !g_ascii_isdigit(*a)) || (*b && !g_ascii_isdigit(*b))) {
            int ac = ver_order(*a), bc = ver_order(*b);
            if (ac != bc) return ac - bc;
            a++; b++;
        }
        while (*a == '0') a++;
        while (*b == '0') b++;
        while (g_ascii_isdigit(*a) && g_ascii_isdigit(*b)) { if (!diff) diff = *a - *b; a++; b++; }
        if (g_ascii_isdigit(*a)) return 1;
        if (g_ascii_isdigit(*b)) return -1;
        if (diff) return diff;
    }
    return 0;
}

static const char *kernel_flavor(const char *rel) { const char *d = strchr(rel, '-'); return d ? d + 1 : ""; }

/* Newest installed kernel of the same flavor as the running one, if it is newer than the running one.
   Input: "dpkg-query -W -f='${Package}\t${db:Status-Abbrev}\n' 'linux-image-*'". */
static char *newest_kernel(const char *dpkg_out, const char *running) {
    if (!running || !*running) return NULL;
    const char *fl = kernel_flavor(running); char *best = NULL;
    char **l = g_strsplit(dpkg_out, "\n", -1);
    for (int i = 0; l[i]; i++) {
        char **f = g_strsplit(l[i], "\t", 2);
        if (g_strv_length(f) == 2 && g_str_has_prefix(f[0], "linux-image-") && g_ascii_isdigit(f[0][12]) &&
            (g_str_has_prefix(f[1], "ii") || g_str_has_prefix(f[1], "hi"))) {
            const char *rel = f[0] + 12;
            if (!g_str_has_suffix(rel, "-dbg") && !strcmp(kernel_flavor(rel), fl) && ver_cmp(rel, running) > 0 &&
                (!best || ver_cmp(rel, best) > 0)) { g_free(best); best = g_strdup(rel); }
        }
        g_strfreev(f);
    }
    g_strfreev(l); return best;
}

/* ---- kernel headers for DKMS ----
   A kernel without its headers boots without the DKMS modules (NVIDIA and others).  The headers metapackage
   (linux-headers-amd64 for linux-image-amd64) follows every new kernel.
   "dpkg" below is: dpkg-query -W -f='${Package}\t${db:Status-Abbrev}\t${Version}\n' 'linux-image-*' 'linux-headers-*' dkms */
static GHashTable *installed_parse(const char *dpkg) {       /* installed package -> version */
    GHashTable *h = g_hash_table_new_full(g_str_hash, g_str_equal, g_free, g_free);
    char **l = g_strsplit(dpkg, "\n", -1);
    for (int i = 0; l[i]; i++) {
        char **f = g_strsplit(l[i], "\t", 3);
        if (g_strv_length(f) == 3 && (g_str_has_prefix(f[1], "ii") || g_str_has_prefix(f[1], "hi")))
            g_hash_table_insert(h, base_name(f[0]), g_strdup(g_strstrip(f[2])));
        g_strfreev(f);
    }
    g_strfreev(l); return h;
}

static const AptPkg *plan_find(const AptPlan *p, const char *name) {
    for (guint i = 0; p && i < p->inst->len; i++) {
        const AptPkg *x = p->inst->pdata[i];
        char *b = base_name(x->name); gboolean hit = !strcmp(b, name); g_free(b);
        if (hit) return x;
    }
    return NULL;
}

static gboolean dkms_in_use(GHashTable *inst, const AptPlan *p) {
    return g_hash_table_contains(inst, "dkms") || plan_find(p, "dkms");
}

/* "linux-image-<rel>[-unsigned]" -> "linux-headers-<rel>"; NULL for other packages and debug symbols */
static char *headers_for(const char *image) {
    if (!g_str_has_prefix(image, "linux-image-") || g_str_has_suffix(image, "-dbg") || g_str_has_suffix(image, "-dbgsym"))
        return NULL;
    const char *rel = image + 12; gsize n = strlen(rel);
    if (g_str_has_suffix(rel, "-unsigned")) n -= 9;
    return g_strdup_printf("linux-headers-%.*s", (int)n, rel);
}

static void add_unique(GPtrArray *v, char *s) {              /* takes ownership of s */
    for (guint i = 0; i < v->len; i++) if (!strcmp(v->pdata[i], s)) { g_free(s); return; }
    g_ptr_array_add(v, s);
}

/* Headers that are missing for the kernels in use, as apt arguments ("name" or "name=version").  A metapackage is
   asked for in the version of the image metapackage as it will be after the plan: in safe mode a newer headers
   metapackage would bring the headers of a kernel that is not being installed. */
static GPtrArray *hdr_wanted(const char *dpkg, const AptPlan *p, const char *running, gboolean dkms) {
    GPtrArray *v = g_ptr_array_new_with_free_func(g_free);
    GHashTable *inst = installed_parse(dpkg);
    if (dkms || dkms_in_use(inst, p)) {
        GList *keys = g_list_sort(g_hash_table_get_keys(inst), (GCompareFunc)strcmp);
        for (GList *k = keys; k; k = k->next) {
            const char *img = k->data;
            char *h = headers_for(img);
            if (!h || g_hash_table_contains(inst, h)) { g_free(h); continue; }
            if (g_ascii_isalpha(img[12])) {                  /* metapackage */
                const AptPkg *x = plan_find(p, img);
                add_unique(v, g_strdup_printf("%s=%s", h, x && x->to ? x->to : (char *)g_hash_table_lookup(inst, img)));
                g_free(h);
            } else if (ver_cmp(h + 14, running) >= 0) add_unique(v, h);   /* the running kernel and newer ones */
            else g_free(h);
        }
        g_list_free(keys);
    }
    g_hash_table_destroy(inst);
    return v;
}

/* Keeps what the archive really has, according to "apt-cache policy <names>": asking apt for a package or a version
   that does not exist (common for old kernels in sid) would make the whole simulation fail. */
static GPtrArray *hdr_available(const GPtrArray *want, const char *policy) {
    GHashTable *have = g_hash_table_new_full(g_str_hash, g_str_equal, g_free, NULL);   /* "name" and "name=version" */
    char **l = g_strsplit(policy, "\n", -1); char *cur = NULL;
    for (int i = 0; l[i]; i++) {
        if (*l[i] && *l[i] != ' ') { g_free(cur); cur = g_strndup(l[i], strcspn(l[i], ":")); continue; }
        if (!cur) continue;
        char *s = g_strstrip(g_strdup(l[i]));
        if (g_str_has_prefix(s, "Candidate: ")) { if (strcmp(s + 11, "(none)")) g_hash_table_add(have, g_strdup(cur)); }
        else {                                               /* version table: "[***] <version> <priority>" */
            const char *t = g_str_has_prefix(s, "*** ") ? s + 4 : s;
            g_hash_table_add(have, g_strdup_printf("%s=%.*s", cur, (int)strcspn(t, " "), t));
        }
        g_free(s);
    }
    g_free(cur); g_strfreev(l);
    GPtrArray *v = g_ptr_array_new_with_free_func(g_free);
    for (guint i = 0; i < want->len; i++) {
        const char *w = want->pdata[i];
        if (g_hash_table_contains(have, w)) g_ptr_array_add(v, g_strdup(w));
    }
    g_hash_table_destroy(have);
    return v;
}

/* Kernels that the plan would install without headers (names, comma separated); NULL if none or without DKMS. */
static char *hdr_missing(const char *dpkg, const AptPlan *p) {
    GHashTable *inst = installed_parse(dpkg);
    GString *g = g_string_new(NULL);
    for (guint i = 0; p && dkms_in_use(inst, p) && i < p->inst->len; i++) {
        char *b = base_name(((AptPkg *)p->inst->pdata[i])->name), *h = headers_for(b);
        if (h && g_ascii_isdigit(b[12]) && !g_hash_table_contains(inst, h) && !plan_find(p, h)) {
            if (g->len) g_string_append(g, ", ");
            g_string_append(g, b + 12);
        }
        g_free(h); g_free(b);
    }
    g_hash_table_destroy(inst);
    return g->len ? g_string_free(g, FALSE) : (g_string_free(g, TRUE), NULL);
}

/* "apt-get <head...> <extra...>", NULL terminated */
static GPtrArray *apt_argv(const char *const *head, char *const *extra) {
    GPtrArray *v = g_ptr_array_new_with_free_func(g_free);
    for (; *head; head++) g_ptr_array_add(v, g_strdup(*head));
    for (; extra && *extra; extra++) g_ptr_array_add(v, g_strdup(*extra));
    g_ptr_array_add(v, NULL);
    return v;
}

/* "name[=version]" list -> NULL terminated copy, NULL when empty */
static char **strv_copy(const GPtrArray *a) {
    if (!a || !a->len) return NULL;
    char **v = g_new0(char *, a->len + 1);
    for (guint i = 0; i < a->len; i++) v[i] = g_strdup(a->pdata[i]);
    return v;
}

/* "apt-cache policy" for the names of both lists */
static GPtrArray *policy_argv(const GPtrArray *x, const GPtrArray *y) {
    GPtrArray *v = g_ptr_array_new_with_free_func(g_free);
    g_ptr_array_add(v, g_strdup("apt-cache")); g_ptr_array_add(v, g_strdup("policy"));
    const GPtrArray *in[] = {x, y};
    for (int k = 0; k < 2; k++)
        for (guint i = 0; in[k] && i < in[k]->len; i++) {
            const char *s = in[k]->pdata[i];
            add_unique(v, g_strndup(s, strcspn(s, "=")));
        }
    g_ptr_array_add(v, NULL);
    return v;
}


/* "flatpak remote-ls --updates --<scope> --columns=application,branch,origin,download-size,name" */
static GPtrArray *fp_parse(const char *out, const char *scope, GHashTable *apps) {
    GPtrArray *v = g_ptr_array_new_with_free_func(fpupd_free);
    char **l = g_strsplit(out, "\n", -1);
    for (int i = 0; l[i]; i++) {
        char **f = g_strsplit(l[i], "\t", 5);
        if (g_strv_length(f) >= 4 && *f[0] && !strchr(f[0], ' ')) {     /* ids never contain spaces; headers and messages do */
            FpUpd *x = g_new0(FpUpd, 1);
            x->id = g_strdup(f[0]); x->branch = g_strdup(f[1]); x->remote = g_strdup(f[2]); x->size = g_strdup(f[3]);
            x->name = g_strdup(g_strv_length(f) > 4 && *f[4] ? f[4] : f[0]);
            x->scope = g_strdup(scope); x->app = apps && g_hash_table_contains(apps, f[0]);
            g_ptr_array_add(v, x);
        }
        g_strfreev(f);
    }
    g_strfreev(l); return v;
}
/* ---- NVIDIA driver: the parts that need no GUI ---- */
typedef enum { NH_NONE, NH_NONFREE, NH_HEADERS } NvHint;

static char *read_trim(const char *dir, const char *name, const char *file) {
    char *path = g_build_filename(dir, name, file, NULL), *t = NULL;
    gboolean ok = g_file_get_contents(path, &t, NULL, NULL);
    g_free(path);
    if (!ok) return NULL;
    g_strstrip(t);
    return t;
}

/* "NVIDIA GPU (10de:2503)" for the first NVIDIA display device below root (/sys/bus/pci/devices), else NULL.
   Class 0x03xxxx covers VGA, 3D and display controllers.  Needs no lspci. */
static char *nv_detect(const char *root) {
    GDir *d = g_dir_open(root, 0, NULL);
    if (!d) return NULL;
    char *found = NULL; const char *n;
    while (!found && (n = g_dir_read_name(d))) {
        char *v = read_trim(root, n, "vendor"), *c = read_trim(root, n, "class"), *id = read_trim(root, n, "device");
        if (v && c && id && !g_ascii_strcasecmp(v, "0x10de") && g_str_has_prefix(c, "0x03"))
            found = g_strdup_printf("NVIDIA GPU (10de:%s)", g_str_has_prefix(id, "0x") ? id + 2 : id);
        g_free(v); g_free(c); g_free(id);
    }
    g_dir_close(d);
    return found;
}

/* Version of the installed driver from: dpkg-query -W -f='${db:Status-Abbrev}\t${Version}\n' nvidia-driver
   NULL when the package is not installed (or the output is an error message). */
static char *nv_parse_ver(const char *out) {
    char **l = g_strsplit(out, "\n", -1); char *ver = NULL;
    for (int i = 0; l[i] && !ver; i++) {
        if (!g_str_has_prefix(l[i], "ii")) continue;
        const char *t = strchr(l[i], '\t');
        if (!t) continue;
        char *v = g_strstrip(g_strdup(t + 1));
        if (*v) ver = v; else g_free(v);
    }
    g_strfreev(l);
    return ver;
}

/* What the install command line is: the driver plus what DKMS needs to build its kernel module. */
static GPtrArray *nv_packages(const char *release, gboolean cuda_toolkit) {
    GPtrArray *v = g_ptr_array_new_with_free_func(g_free);
    g_ptr_array_add(v, g_strdup("nvidia-driver"));
    g_ptr_array_add(v, g_strdup("build-essential"));
    g_ptr_array_add(v, g_strdup("dkms"));
    g_ptr_array_add(v, g_strdup_printf("linux-headers-%s", release));
    g_ptr_array_add(v, g_strdup("nvidia-settings"));
    g_ptr_array_add(v, g_strdup("nvidia-smi"));
    /* acceleration: NVENC/NVDEC, CUDA runtime (libcuda1), VDPAU */
    g_ptr_array_add(v, g_strdup("libnvidia-encode1"));
    g_ptr_array_add(v, g_strdup("libnvcuvid1"));
    g_ptr_array_add(v, g_strdup("libcuda1"));
    g_ptr_array_add(v, g_strdup("nvidia-vdpau-driver"));
    if (cuda_toolkit) g_ptr_array_add(v, g_strdup("nvidia-cuda-toolkit"));   /* optional: compiler + dev libraries, several GB */
    return v;
}

/* Which advice fits the first "E:" line of a failed simulation. */
static NvHint nv_hint(const char *err) {
    if (!err) return NH_NONE;
    if (strstr(err, "linux-headers")) return NH_HEADERS;
    if (strstr(err, "Unable to locate package") || strstr(err, "no installation candidate")) return NH_NONFREE;
    return NH_NONE;
}

/* ---- opening .deb files: the parts that need no GUI ---- */
#define pkg_installed_ver nv_parse_ver      /* same dpkg-query output: "ii \t<version>" */

/* dpkg's order: epoch first, then upstream version, then Debian revision (after the last '-') */
static int deb_vcmp(const char *a, const char *b) {
    const char *ca = strchr(a, ':'), *cb = strchr(b, ':');
    long long ea = ca ? g_ascii_strtoll(a, NULL, 10) : 0, eb = cb ? g_ascii_strtoll(b, NULL, 10) : 0;
    if (ea != eb) return ea < eb ? -1 : 1;
    char *ra = g_strdup(ca ? ca + 1 : a), *rb = g_strdup(cb ? cb + 1 : b);
    char *da = strrchr(ra, '-'), *db = strrchr(rb, '-');
    if (da) *da++ = 0;
    if (db) *db++ = 0;
    int r = ver_cmp(ra, rb);
    if (!r) r = ver_cmp(da ? da : "", db ? db : "");
    g_free(ra); g_free(rb);
    return r < 0 ? -1 : r > 0;
}

typedef struct { char *name, *ver, *arch, *maint, *summary; guint64 size_kb; } DebInfo;
typedef enum { DM_NEW, DM_UPDATE, DM_SAME, DM_OLDER } DebMode;

static void deb_info_free(DebInfo *d) {
    if (!d) return;
    g_free(d->name); g_free(d->ver); g_free(d->arch); g_free(d->maint); g_free(d->summary); g_free(d);
}

static void set_once(char **dst, char *val) { if (*dst) g_free(val); else *dst = val; }

/* Output of: dpkg-deb -f <file> Package Version Architecture Installed-Size Maintainer Description
   NULL unless there is at least a package name and a version.  Only the first line of the description is kept. */
static DebInfo *deb_parse_control(const char *out) {
    DebInfo *d = g_new0(DebInfo, 1);
    char **l = g_strsplit(out, "\n", -1);
    for (int i = 0; l[i]; i++) {
        const char *s = l[i], *c = strchr(s, ':');
        if (!*s || *s == ' ' || *s == '\t' || !c) continue;   /* continuation lines belong to the long description */
        char *key = g_strndup(s, c - s), *val = g_strstrip(g_strdup(c + 1));
        if (!g_ascii_strcasecmp(key, "Package")) set_once(&d->name, val);
        else if (!g_ascii_strcasecmp(key, "Version")) set_once(&d->ver, val);
        else if (!g_ascii_strcasecmp(key, "Architecture")) set_once(&d->arch, val);
        else if (!g_ascii_strcasecmp(key, "Maintainer")) set_once(&d->maint, val);
        else if (!g_ascii_strcasecmp(key, "Description")) set_once(&d->summary, val);
        else if (!g_ascii_strcasecmp(key, "Installed-Size")) { d->size_kb = g_ascii_strtoull(val, NULL, 10); g_free(val); }
        else g_free(val);
        g_free(key);
    }
    g_strfreev(l);
    if (!d->name || !d->ver || !*d->name || !*d->ver) { deb_info_free(d); return NULL; }
    return d;
}

/* installed: NULL when the package is not installed */
static DebMode deb_mode(const char *installed, const char *file_ver) {
    if (!installed) return DM_NEW;
    int c = deb_vcmp(file_ver, installed);
    return c > 0 ? DM_UPDATE : c == 0 ? DM_SAME : DM_OLDER;
}

/* native: dpkg --print-architecture; foreign: dpkg --print-foreign-architectures (one per line) */
static gboolean deb_arch_ok(const char *arch, const char *native, const char *foreign) {
    if (!arch || !*arch) return FALSE;
    if (!strcmp(arch, "all") || !g_strcmp0(arch, native)) return TRUE;
    gboolean ok = FALSE;
    char **l = g_strsplit_set(foreign ? foreign : "", " \t\r\n", -1);
    for (int i = 0; l[i]; i++) if (!strcmp(l[i], arch)) ok = TRUE;
    g_strfreev(l);
    return ok;
}

/* The "Depends: x but it is not installable" lines of a failed simulation (at most 3, one per line); NULL if none. */
static char *deb_unmet(const char *out) {
    GString *g = g_string_new(NULL); guint n = 0; gboolean in = FALSE;
    char **l = g_strsplit(out, "\n", -1);
    for (int i = 0; l[i] && n < 3; i++) {
        if (g_str_has_prefix(l[i], "The following packages have unmet dependencies")) { in = TRUE; continue; }
        if (!in) continue;
        if (*l[i] != ' ') { if (n) break; else continue; }
        if (strstr(l[i], "Depends:") || strstr(l[i], "Breaks:") || strstr(l[i], "Conflicts:")) {
            if (n++) g_string_append_c(g, '\n');
            g_string_append(g, g_strstrip(l[i]));
        }
    }
    g_strfreev(l);
    return n ? g_string_free(g, FALSE) : (g_string_free(g, TRUE), NULL);
}

/* ===== END updates logic ===== */

/* ---------- application state and helpers ---------- */
typedef struct {
    GtkWidget *win, *entry, *combo, *tree, *btn, *prog, *info, *log, *exp;
    GtkWidget *prefs, *pf_status, *pf_btn, *pf_msg, *pf_name, *pf_url, *pf_list;
    GtkListStore *store, *rstore;   /* rstore: name, url, disabled, scope, scope label */
    GPtrArray *catalog[N_SRC], *all, *extra;   /* all: merged+sorted view (not owner); extra: apt-cache hits */
    GHashTable *inst[N_SRC], *apt_ids, *icons;
    int cat, busy; guint gen, pulse, load_gen[N_SRC];
    gboolean acting, has_fp, flathub_on, show_log, setup_done, setup_asked, fail;
    char *lang;
    /* updates page */
    GtkWidget *stack, *upd_sum, *upd_note, *chk_deb, *chk_fp, *upd_btn, *upd_chk_btn, *rb_bar, *rb_lbl, *cats_tree, *side_tree;
    GtkListStore *ustore, *side;                /* ustore: name, change, action, source, size; side: sidebar rows */
    AptPlan *plan;                              /* the Debian plan that "Update" would apply (NULL: nothing to do or blocked) */
    UpdMode mode; UpdNote note;
    GPtrArray *fp_upd;                          /* FpUpd* */
    char *note_text, *plan_sig, *reboot_msg, **prot_extra;
    char **hdr_extra;                           /* kernel headers that the plan adds to the apt command line */
    guint upd_gen;
    gboolean has_apt, checking, fp_err, never_remove, reboot_dismissed;
    /* NVIDIA section of the updates page */
    GtkWidget *nv_box, *nv_lbl, *nv_btn, *nv_sb_btn, *nv_cuda, *nv_cuda_row;
    char *nv_gpu, *nv_ver;                      /* detected GPU (NULL: none), installed nvidia-driver version (NULL: none) */
    gboolean nv_reboot;                         /* the driver was installed in this session */
} App;

typedef void (*DoneFn)(App *, gboolean ok, const char *out, gpointer ud);
typedef struct { App *a; DoneFn fn; gpointer ud; GSubprocess *p; } Job;
static void start_check(App *a);                /* updates: defined further down */
static void upd_buttons(App *a);
static GtkWidget *scrolled(GtkWidget *child, GtkPolicyType h);

static gboolean have(const char *prog) { char *s = g_find_program_in_path(prog); gboolean r = s != NULL; g_free(s); return r; }
static void set_status(App *a, const char *t) { gtk_label_set_text(GTK_LABEL(a->info), t); }
static gboolean is_inst(App *a, Entry *e) { return g_hash_table_contains(a->inst[e->src], e->id); }
static const char *src_label(Entry *e) { return !e->remote ? SRC_NAME[SRC_APT] : !strcmp(e->remote, "flathub") ? "Flathub" : e->remote; }

static gboolean pulse_cb(gpointer d) { gtk_progress_bar_pulse(GTK_PROGRESS_BAR(((App *)d)->prog)); return TRUE; }

static void busy_add(App *a, int d) {
    a->busy += d;
    gtk_widget_set_visible(a->prog, a->busy > 0);
    if (a->busy > 0 && !a->pulse) a->pulse = g_timeout_add(100, pulse_cb, a);
    if (a->busy <= 0 && a->pulse) { g_source_remove(a->pulse); a->pulse = 0; }
}

static void log_append(App *a, const char *t) {
    GtkTextBuffer *b = gtk_text_view_get_buffer(GTK_TEXT_VIEW(a->log));
    GtkTextIter it; gtk_text_buffer_get_end_iter(b, &it);
    gtk_text_buffer_insert(b, &it, t, -1); gtk_text_buffer_insert(b, &it, "\n", -1);
}

static void job_done(GObject *o, GAsyncResult *r, gpointer d) {
    Job *j = d; char *out = NULL;
    g_subprocess_communicate_utf8_finish(G_SUBPROCESS(o), r, &out, NULL, NULL);
    j->fn(j->a, g_subprocess_get_successful(j->p), out ? out : "", j->ud);
    g_free(out); g_object_unref(j->p); g_free(j);
}

/* Runs a command asynchronously; fn must call busy_add(a, -1).
   stdin is closed right away so nothing can wait for input; c_locale forces LC_ALL=C for commands
   whose output is parsed, so column formats and keywords never depend on the user's language. */
static void run_ex(App *a, const char *const *argv, DoneFn fn, gpointer ud, gboolean c_locale) {
    GError *e = NULL; busy_add(a, 1);
    GSubprocessLauncher *l = g_subprocess_launcher_new(G_SUBPROCESS_FLAGS_STDIN_PIPE |
                                                       G_SUBPROCESS_FLAGS_STDOUT_PIPE | G_SUBPROCESS_FLAGS_STDERR_MERGE);
    if (c_locale) g_subprocess_launcher_setenv(l, "LC_ALL", "C", TRUE);
    GSubprocess *p = g_subprocess_launcher_spawnv(l, argv, &e);
    g_object_unref(l);
    if (!p) { log_append(a, e->message); g_error_free(e); fn(a, FALSE, "", ud); return; }
    Job *j = g_new0(Job, 1); j->a = a; j->fn = fn; j->ud = ud; j->p = p;
    g_subprocess_communicate_utf8_async(p, NULL, NULL, job_done, j);
}
#define run(a, v, f, u) run_ex(a, v, f, u, FALSE)

/* Same, but writes input to the command's stdin (a secret that must not appear in the command line). */
static void run_stdin(App *a, const char *const *argv, const char *input, DoneFn fn, gpointer ud) {
    GError *e = NULL; busy_add(a, 1);
    GSubprocessLauncher *l = g_subprocess_launcher_new(G_SUBPROCESS_FLAGS_STDIN_PIPE |
                                                       G_SUBPROCESS_FLAGS_STDOUT_PIPE | G_SUBPROCESS_FLAGS_STDERR_MERGE);
    GSubprocess *p = g_subprocess_launcher_spawnv(l, argv, &e);
    g_object_unref(l);
    if (!p) { log_append(a, e->message); g_error_free(e); fn(a, FALSE, "", ud); return; }
    Job *j = g_new0(Job, 1); j->a = a; j->fn = fn; j->ud = ud; j->p = p;
    g_subprocess_communicate_utf8_async(p, input, NULL, job_done, j);
}

static Entry *selected(App *a) {
    GtkTreeModel *m; GtkTreeIter it; Entry *e = NULL;
    if (gtk_tree_selection_get_selected(gtk_tree_view_get_selection(GTK_TREE_VIEW(a->tree)), &m, &it))
        gtk_tree_model_get(m, &it, 0, &e, -1);
    return e;
}

static void refresh_btn(App *a) {
    upd_buttons(a);
    if (a->cat == CAT_UPD || a->cat == CAT_SET) return;   /* these pages have their own controls */
    Entry *e = selected(a);
    gtk_widget_set_sensitive(a->btn, e && !a->acting);
    gtk_button_set_label(GTK_BUTTON(a->btn), e && is_inst(a, e) ? _("Remove") : _("Install"));
    if (!e || a->fail) return;
    char *s = g_strdup_printf("%s  ·  %s  ·  %s", e->name, src_label(e), e->id);
    set_status(a, s); g_free(s);
}

/* ---------- list view ---------- */
static GdkPixbuf *icon_for(App *a, Entry *e) {
    const char *k = e->icon && *e->icon ? e->icon : e->id;   /* never share one cache slot between different apps */
    GdkPixbuf *pb = g_hash_table_lookup(a->icons, k);
    if (pb) return pb;
    GtkIconTheme *th = gtk_icon_theme_get_default();
    if (*k == '/') pb = gdk_pixbuf_new_from_file_at_size(k, ICON_SZ, ICON_SZ, NULL);
    for (const char *n[] = {k, e->id, "package-x-generic", NULL}, **p = n; !pb && *p; p++)
        if (**p != '/' && **p) pb = gtk_icon_theme_load_icon(th, *p, ICON_SZ, GTK_ICON_LOOKUP_FORCE_SIZE, NULL);
    if (pb) g_hash_table_insert(a->icons, g_strdup(k), pb);
    return pb;
}

static const char *entry_markup(Entry *e) {   /* built once, on first draw */
    if (!e->markup) e->markup = g_markup_printf_escaped("<b>%s</b>\n<small>%s</small>", e->name, e->desc ? e->desc : "");
    return e->markup;
}

enum { K_ICON, K_TEXT, K_SRC, K_STATUS };
typedef struct { App *a; int kind; } Cell;

static void cell_func(GtkTreeViewColumn *col, GtkCellRenderer *r, GtkTreeModel *m, GtkTreeIter *it, gpointer d) {
    Cell *c = d; Entry *e; gtk_tree_model_get(m, it, 0, &e, -1);
    switch (c->kind) {
    case K_ICON: g_object_set(r, "pixbuf", icon_for(c->a, e), NULL); break;
    case K_TEXT: g_object_set(r, "markup", entry_markup(e), NULL); break;
    case K_SRC: g_object_set(r, "text", src_label(e), NULL); break;
    default: g_object_set(r, "text", is_inst(c->a, e) ? _("✔ Installed") : "", NULL);
    }
}

static gboolean match(App *a, Entry *e, int sm, const char *q) {
    if (sm && e->src != (Src)(sm - 1)) return FALSE;
    if (a->cat == CAT_INST && !is_inst(a, e)) return FALSE;
    if (a->cat >= CAT_NET && a->cat < N_CATS && !(e->cats & (1u << a->cat))) return FALSE;
    return !*q || strcasestr(e->name, q) || strcasestr(e->id, q) || (e->desc && strcasestr(e->desc, q));
}

/* The list store holds raw Entry pointers, so it must be emptied before any Entry is freed. */
static void rebuild(App *a) {
    const char *q = gtk_entry_get_text(GTK_ENTRY(a->entry));
    int sm = gtk_combo_box_get_active(GTK_COMBO_BOX(a->combo)); guint n = 0;
    GPtrArray *lists[] = {a->all, a->cat == CAT_ALL ? a->extra : NULL};
    gtk_tree_view_set_model(GTK_TREE_VIEW(a->tree), NULL);   /* detached: much faster bulk insert */
    gtk_list_store_clear(a->store);
    for (int i = 0; i < 2; i++)
        for (guint j = 0; lists[i] && j < lists[i]->len; j++)
            if (match(a, lists[i]->pdata[j], sm, q)) { gtk_list_store_insert_with_values(a->store, NULL, -1, 0, lists[i]->pdata[j], -1); n++; }
    gtk_tree_view_set_model(GTK_TREE_VIEW(a->tree), GTK_TREE_MODEL(a->store));
    if (a->cat != CAT_UPD && a->cat != CAT_SET) {
        char *s = g_strdup_printf(n ? _("%u apps") : _("No apps found"), n);
        set_status(a, s); g_free(s);
    }
    refresh_btn(a);
}

/* ---------- data loading ---------- */
static void compute_keys(GPtrArray *arr) {   /* locale-aware, accent-insensitive-ish sort keys, computed once */
    for (guint i = 0; i < arr->len; i++) {
        Entry *e = arr->pdata[i];
        if (e->skey) continue;
        if (g_utf8_validate(e->name, -1, NULL)) {
            char *f = g_utf8_casefold(e->name, -1);
            e->skey = g_utf8_collate_key(f, -1); g_free(f);
        } else e->skey = g_strdup(e->name);
    }
}

static int cmp_name(gconstpointer x, gconstpointer y) {
    return strcmp((*(Entry **)x)->skey, (*(Entry **)y)->skey);
}

static void on_catalog(GObject *o, GAsyncResult *r, gpointer d) {
    App *a = d; GTask *t = G_TASK(r);
    Src s = GPOINTER_TO_INT(g_task_get_source_tag(t));
    guint gen = ((Load *)g_task_get_task_data(t))->gen;
    GPtrArray *n = g_task_propagate_pointer(t, NULL); busy_add(a, -1);
    if (!n) return;
    if (gen != a->load_gen[s]) { g_ptr_array_unref(n); return; }   /* superseded by a newer load of the same source */
    gtk_list_store_clear(a->store);                 /* the list points into the old entries */
    g_ptr_array_set_size(a->all, 0);                /* drop references before freeing the old entries */
    g_ptr_array_unref(a->catalog[s]); a->catalog[s] = n;
    for (int i = 0; i < N_SRC; i++) {
        compute_keys(a->catalog[i]);
        for (guint j = 0; j < a->catalog[i]->len; j++) g_ptr_array_add(a->all, a->catalog[i]->pdata[j]);
    }
    g_ptr_array_sort(a->all, cmp_name);
    if (s == SRC_APT) {
        g_hash_table_remove_all(a->apt_ids);
        for (guint j = 0; j < n->len; j++) g_hash_table_add(a->apt_ids, g_strdup(((Entry *)n->pdata[j])->id));
    }
    rebuild(a);
}

/* "scope\tname" of every enabled remote; a name present in both installations is used once, user first */
static char **enabled_remotes(App *a) {
    GPtrArray *v = g_ptr_array_new();
    GHashTable *seen = g_hash_table_new_full(g_str_hash, g_str_equal, g_free, NULL);
    GtkTreeModel *m = GTK_TREE_MODEL(a->rstore); GtkTreeIter it;
    for (int pass = 0; pass < 2; pass++)
        for (gboolean ok = gtk_tree_model_get_iter_first(m, &it); ok; ok = gtk_tree_model_iter_next(m, &it)) {
            char *n, *sc; gboolean off; gtk_tree_model_get(m, &it, 0, &n, 2, &off, 3, &sc, -1);
            if (!off && !strcmp(sc, pass ? "system" : "user") && !g_hash_table_contains(seen, n)) {
                g_ptr_array_add(v, g_strdup_printf("%s\t%s", sc, n)); g_hash_table_add(seen, n);
            } else g_free(n);
            g_free(sc);
        }
    g_hash_table_destroy(seen); g_ptr_array_add(v, NULL);
    return (char **)g_ptr_array_free(v, FALSE);
}

static const char *remote_flag(App *a, const char *remote) {   /* installation flag for installing from a remote */
    char **sp = enabled_remotes(a); const char *r = "--system";
    for (int i = 0; sp[i]; i++)
        if (!strcmp(strchr(sp[i], '\t') + 1, remote)) { r = g_str_has_prefix(sp[i], "user") ? "--user" : "--system"; break; }
    g_strfreev(sp); return r;
}

static gboolean appstream_stale(App *a) {   /* missing or older than APPSTREAM_MAX_AGE */
    char **sp = enabled_remotes(a); gboolean stale = FALSE; gint64 now = g_get_real_time() / G_USEC_PER_SEC;
    for (int i = 0; sp[i] && !stale; i++) {
        char *n, *d, *f = appstream_file(sp[i], &n, &d); gint64 m = mtime(f);
        stale = !m || now - m > APPSTREAM_MAX_AGE;
        g_free(f); g_free(n); g_free(d);
    }
    g_strfreev(sp); return stale;
}

static void load_catalog(App *a, Src s) {
    Load *ld = g_new0(Load, 1); ld->gen = ++a->load_gen[s];
    if (s == SRC_FLATPAK) ld->specs = enabled_remotes(a);
    GTask *t = g_task_new(NULL, NULL, on_catalog, a);
    g_task_set_source_tag(t, GINT_TO_POINTER(s));
    g_task_set_task_data(t, ld, load_free);
    busy_add(a, 1);
    g_task_run_in_thread(t, s == SRC_FLATPAK ? fp_thread : apt_thread);
    g_object_unref(t);
}

static void fill_set(GHashTable *h, const char *out, gboolean dpkg) {
    g_hash_table_remove_all(h);
    char **l = g_strsplit(out, "\n", -1);
    for (int i = 0; l[i]; i++) {
        const char *s = l[i];
        if (dpkg) {                                 /* "ii \t<package>"; "hi" is installed but held */
            if (!((s[0] == 'i' || s[0] == 'h') && s[1] == 'i') || !(s = strchr(s, '\t'))) continue;
            if (*++s) g_hash_table_insert(h, g_strdup(s), NULL);
        } else if (*s) {                            /* "<app id>\t<installation>" */
            char **f = g_strsplit(s, "\t", 2);
            if (!strchr(f[0], ' '))                 /* a header line has spaces; app IDs never do */
                g_hash_table_insert(h, g_strdup(f[0]), g_strdup(f[1] && *f[1] ? f[1] : "user"));
            g_strfreev(f);
        }
    }
    g_strfreev(l);
}

static void on_installed(App *a, gboolean ok, const char *out, gpointer u) {
    Src s = GPOINTER_TO_INT(u);
    fill_set(a->inst[s], ok ? out : "", s == SRC_APT); busy_add(a, -1);
    if (a->cat == CAT_INST) rebuild(a); else { gtk_widget_queue_draw(a->tree); refresh_btn(a); }
}

static void refresh_installed(App *a) {
    const char *fp[] = {"flatpak", "list", "--app", "--columns=application,installation", NULL};
    const char *dp[] = {"dpkg-query", "-W", "-f=${db:Status-Abbrev}\t${Package}\n", NULL};
    if (a->has_fp) run_ex(a, fp, on_installed, GINT_TO_POINTER(SRC_FLATPAK), TRUE);
    run_ex(a, dp, on_installed, GINT_TO_POINTER(SRC_APT), TRUE);
}

/* flatpak remotes: query -> load cached catalog -> refresh appstream only if stale -> reload catalog */
static void prefs_refresh(App *a);
static void show_setup(App *a);

static void on_appstream_done(App *a, gboolean ok, const char *out, gpointer u) {
    if (!ok) log_append(a, out);
    busy_add(a, -1); load_catalog(a, SRC_FLATPAK);
}

static void update_appstream(App *a) {
    const char *v[] = {"flatpak", "update", "--appstream", "--noninteractive", NULL};
    set_status(a, _("Updating Flatpak catalogs…")); run(a, v, on_appstream_done, NULL);
}

static void on_remotes(App *a, gboolean ok, const char *out, gpointer u) {
    int enabled = 0; a->flathub_on = FALSE;
    gtk_list_store_clear(a->rstore);
    char **l = g_strsplit(ok ? out : "", "\n", -1);
    for (int i = 0; l[i]; i++) {
        char **f = g_strsplit(l[i], "\t", 3);       /* name, url, options (user/system, disabled…) */
        if (g_strv_length(f) == 3 && g_ascii_strcasecmp(f[0], "Name")) {
            gboolean off = strstr(f[2], "disabled") != NULL, user = strstr(f[2], "user") != NULL;
            gtk_list_store_insert_with_values(a->rstore, NULL, -1, 0, f[0], 1, f[1], 2, off,
                                              3, user ? "user" : "system", 4, user ? _("User") : _("System"), -1);
            if (!off) { enabled++; if (!strcmp(f[0], "flathub")) a->flathub_on = TRUE; }
        }
        g_strfreev(f);
    }
    g_strfreev(l); busy_add(a, -1);
    load_catalog(a, SRC_FLATPAK);
    if (enabled && appstream_stale(a)) update_appstream(a);
    start_check(a);                                 /* the list of enabled remotes is known now */
    prefs_refresh(a);
    if (!a->setup_done) show_setup(a);              /* first run: ask once the real state is known */
}

static void query_remotes(App *a) {
    const char *v[] = {"flatpak", "remotes", "--columns=name,url,options", NULL};
    run_ex(a, v, on_remotes, NULL, TRUE);
}

static void on_remote_changed(App *a, gboolean ok, const char *out, gpointer u) {
    const char *nl = strchr(out, '\n');
    char *m = ok ? g_strdup(_("Done.")) : nl ? g_strndup(out, nl - out) : g_strdup(out);
    log_append(a, out); busy_add(a, -1);
    if (a->pf_msg) gtk_label_set_text(GTK_LABEL(a->pf_msg), m); else if (!ok) set_status(a, m);
    g_free(m);
    if (ok) query_remotes(a);
}

static void add_remote(App *a, const char *name, const char *url) {
    const char *v[] = {"flatpak", "remote-add", "--user", "--if-not-exists", name, url, NULL};
    run(a, v, on_remote_changed, NULL);
}

/* ---------- install / remove / update ---------- */
static void on_action_done(App *a, gboolean ok, const char *out, gpointer u) {
    log_append(a, out); log_append(a, ok ? _("== Done ==") : _("== Failed =="));
    if (!ok) gtk_expander_set_expanded(GTK_EXPANDER(a->exp), TRUE);
    a->acting = FALSE; busy_add(a, -1); refresh_installed(a); refresh_btn(a);
    a->fail = !ok && !a->show_log;
    if (a->fail) set_status(a, _("Operation failed. Enable the log in Settings for details."));
}

static void on_aptupd_done(App *a, gboolean ok, const char *out, gpointer u) {
    on_action_done(a, ok, out, u);
    if (ok) load_catalog(a, SRC_APT);
    start_check(a);                                 /* fresh lists (or the old ones, if this failed): look for updates */
}

static void start_action(App *a, const char *msg, const char *const *v, DoneFn fn, gpointer ud, gboolean c_locale) {
    a->acting = TRUE; a->fail = FALSE; refresh_btn(a); set_status(a, msg);
    run_ex(a, v, fn, ud, c_locale);
}

static gboolean confirm_remove(App *a, const char *id, GPtrArray *extra) {
    GString *g = g_string_new(NULL);
    for (guint i = 0; i < extra->len && i < 30; i++) g_string_append_printf(g, "• %s\n", (char *)extra->pdata[i]);
    if (extra->len > 30) g_string_append_printf(g, "… (+%u)\n", extra->len - 30);
    GtkWidget *d = gtk_message_dialog_new(GTK_WINDOW(a->win), GTK_DIALOG_MODAL, GTK_MESSAGE_WARNING, GTK_BUTTONS_NONE,
                                          _("Removing %s will also remove these packages:"), id);
    gtk_message_dialog_format_secondary_text(GTK_MESSAGE_DIALOG(d), "%s", g->str);
    gtk_dialog_add_buttons(GTK_DIALOG(d), _("Cancel"), GTK_RESPONSE_CANCEL, _("Remove"), GTK_RESPONSE_OK, NULL);
    gtk_dialog_set_default_response(GTK_DIALOG(d), GTK_RESPONSE_CANCEL);
    gboolean ok = gtk_dialog_run(GTK_DIALOG(d)) == GTK_RESPONSE_OK;
    gtk_widget_destroy(d); g_string_free(g, TRUE);
    return ok;
}

/* result of "apt-get -s remove <id>": lines "Remv <package> [version]" list everything that would go */
static void on_remove_sim(App *a, gboolean ok, const char *out, gpointer u) {
    char *id = u;                                   /* owned here */
    if (!ok) { on_action_done(a, FALSE, out, NULL); g_free(id); return; }
    busy_add(a, -1);
    GPtrArray *extra = g_ptr_array_new_with_free_func(g_free);
    char **l = g_strsplit(out, "\n", -1);
    for (int i = 0; l[i]; i++) {
        if (!g_str_has_prefix(l[i], "Remv ")) continue;
        const char *n = l[i] + 5; gsize len = strcspn(n, " :");     /* drop version and ":arch" */
        char *nm = g_strndup(n, len);
        if (strcmp(nm, id)) g_ptr_array_add(extra, nm); else g_free(nm);
    }
    g_strfreev(l);
    if (!extra->len || confirm_remove(a, id, extra)) {
        const char *ar[] = {"pkexec", "env", "DEBIAN_FRONTEND=noninteractive", "apt-get", "remove", "-y", id, NULL};
        char *s = g_strdup_printf(_("Removing %s…"), id);
        set_status(a, s); g_free(s);
        run(a, ar, on_action_done, NULL);
    } else { a->acting = FALSE; refresh_btn(a); }
    g_ptr_array_unref(extra); g_free(id);
}

static void on_btn(GtkButton *b, App *a) {
    Entry *e = selected(a); if (!e || a->acting) return;
    gboolean in = is_inst(a, e);
    char *s;
    if (e->src == SRC_APT) {
        if (in) {                                   /* simulate first: removing can drag other packages along */
            const char *sim[] = {"apt-get", "-s", "remove", e->id, NULL};
            start_action(a, _("Checking what the removal would affect…"), sim, on_remove_sim, g_strdup(e->id), TRUE);
        } else {
            const char *ai[] = {"pkexec", "env", "DEBIAN_FRONTEND=noninteractive", "apt-get", "install", "-y", e->id, NULL};
            s = g_strdup_printf(_("Installing %s…"), e->name);
            start_action(a, s, ai, on_action_done, NULL, FALSE); g_free(s);
        }
        return;
    }
    const char *iscope = g_hash_table_lookup(a->inst[SRC_FLATPAK], e->id);
    const char *rflag = remote_flag(a, e->remote);
    const char *iflag = g_strcmp0(iscope, "user") ? "--system" : "--user";
    const char *fi[] = {"flatpak", "install", rflag, "--noninteractive", "-y", e->remote, e->id, NULL};
    const char *fu[] = {"flatpak", "uninstall", iflag, "--noninteractive", "-y", e->id, NULL};
    s = g_strdup_printf(in ? _("Removing %s…") : _("Installing %s…"), e->name);
    start_action(a, s, in ? fu : fi, on_action_done, NULL, FALSE); g_free(s);
}

/* ---------- menu actions ---------- */
/* One "refresh" for everything: Flatpak catalogs, apt package lists (needs authorization), then the update check. */
static void act_refresh(GSimpleAction *s, GVariant *p, gpointer d) {
    App *a = d; if (a->acting) return;
    if (a->has_fp) update_appstream(a);             /* reloads the Flatpak catalog when it finishes */
    if (a->has_apt) {
        const char *v[] = {"pkexec", "env", "DEBIAN_FRONTEND=noninteractive", "apt-get", "update", NULL};
        start_action(a, _("Updating package lists (apt update)…"), v, on_aptupd_done, NULL, FALSE);
    } else { load_catalog(a, SRC_APT); start_check(a); }
}

static void act_search(GSimpleAction *s, GVariant *p, gpointer d) { gtk_widget_grab_focus(((App *)d)->entry); }

static void act_about(GSimpleAction *s, GVariant *p, gpointer d) {
    gtk_show_about_dialog(GTK_WINDOW(((App *)d)->win), "program-name", _("Software Store"), "version", APP_VERSION,
        "comments", _("Install apps from Flathub and the Debian repositories."),
        "logo-icon-name", "system-software-install", "license-type", GTK_LICENSE_GPL_3_0, NULL);
}

/* ---------- updates: Debian + Flatpak ----------
   Safety design for Debian unstable (sid):
   1. Nothing is applied blindly.  The plan comes from "apt-get -s", a simulation that needs no privileges.
   2. A full upgrade that would remove a protected package (desktop, boot chain, package tools, the running kernel,
      the store, agbara-*, anything from config.ini) or too many packages is replaced by "apt-get upgrade",
      which never removes anything.  If even that cannot be calculated, Debian updates stay disabled.
   3. Removals that remain are listed, flagged when the user installed the package, and need an explicit OK.
   4. Right before applying, the simulation is repeated and compared with what the user saw.
   5. apt runs with --no-remove whenever the plan removes nothing, and never with --allow-remove-essential.
   6. Configuration files edited by the user are kept (--force-confold).
   Flatpak updates never remove apps. */
static const char *const UPD_ENV[] = {"DEBIAN_FRONTEND=noninteractive", "APT_LISTCHANGES_FRONTEND=none",
                                      "APT_LISTBUGS_FRONTEND=none", NULL};

static int cmp_aptpkg(gconstpointer x, gconstpointer y) { return strcmp((*(AptPkg *const *)x)->name, (*(AptPkg *const *)y)->name); }
static int cmp_aptrm(gconstpointer x, gconstpointer y) { return strcmp((*(AptRm *const *)x)->name, (*(AptRm *const *)y)->name); }
static int cmp_fpupd(gconstpointer x, gconstpointer y) { return g_ascii_strcasecmp((*(FpUpd *const *)x)->name, (*(FpUpd *const *)y)->name); }

static gboolean low_disk_space(void) {
    static const char *const paths[] = {"/var/cache/apt/archives", "/var", "/", NULL};
    struct statvfs sv;
    for (int i = 0; paths[i]; i++)
        if (statvfs(paths[i], &sv) == 0) return (guint64)sv.f_bavail * sv.f_frsize < (guint64)UPD_MIN_FREE_BYTES;
    return FALSE;
}

/* NULL when no restart is needed; otherwise the reasons, translated */
static char *reboot_text(const char *kern_out, const char *running) {
    GString *g = g_string_new(NULL);
    static const char *const flags[] = {"/run/reboot-required", "/var/run/reboot-required", NULL};
    static const char *const lists[] = {"/run/reboot-required.pkgs", "/var/run/reboot-required.pkgs", NULL};
    gboolean need = FALSE;
    for (int i = 0; flags[i]; i++) if (g_file_test(flags[i], G_FILE_TEST_EXISTS)) need = TRUE;
    if (need) {
        g_string_append(g, _("The system asked for a restart to finish updating."));
        for (int i = 0; lists[i]; i++) {
            char *t = NULL;
            if (!g_file_get_contents(lists[i], &t, NULL, NULL)) continue;
            GHashTable *seen = g_hash_table_new_full(g_str_hash, g_str_equal, g_free, NULL);
            GString *n = g_string_new(NULL); guint cnt = 0;
            char **l = g_strsplit(t, "\n", -1);
            for (int k = 0; l[k]; k++) {
                char *s = g_strstrip(l[k]);
                if (!*s || g_hash_table_contains(seen, s)) continue;
                g_hash_table_add(seen, g_strdup(s));
                if (cnt++ < 6) { if (n->len) g_string_append(n, ", "); g_string_append(n, s); }
            }
            if (cnt > 6) g_string_append_printf(n, " (+%u)", cnt - 6);
            if (n->len) { g_string_append_c(g, ' '); g_string_append_printf(g, _("Requested by: %s."), n->str); }
            g_string_free(n, TRUE); g_strfreev(l); g_hash_table_destroy(seen); g_free(t);
            break;
        }
    }
    char *nk = newest_kernel(kern_out ? kern_out : "", running);
    if (nk) {
        if (g->len) g_string_append_c(g, '\n');
        g_string_append_printf(g, _("A newer kernel (%s) is installed, but %s is running."), nk, running);
        g_free(nk);
    }
    return g->len ? g_string_free(g, FALSE) : (g_string_free(g, TRUE), NULL);
}

static char *protected_names(const AptPlan *p) {
    GString *g = g_string_new(NULL); guint n = 0;
    for (guint i = 0; i < p->remv->len; i++) {
        AptRm *r = p->remv->pdata[i];
        if (r->risk != RM_PROTECTED) continue;
        if (n++ < 6) { if (g->len) g_string_append(g, ", "); g_string_append(g, r->name); }
    }
    if (n > 6) g_string_append_printf(g, " (+%u)", n - 6);
    return g_string_free(g, FALSE);
}

static void side_label(App *a, guint n) {        /* "Updates (3)" in the sidebar */
    GtkTreeIter it; const char *path = "1";                    /* row 1 of the bottom list */
    char *t = n ? g_strdup_printf(_("Updates (%u)"), n) : g_strdup(_(CAT_NAME[CAT_UPD]));
    if (a->side && gtk_tree_model_get_iter_from_string(GTK_TREE_MODEL(a->side), &it, path))
        gtk_list_store_set(a->side, &it, 1, t, -1);
    g_free(t);
}

static void urow(App *a, const char *name, const char *chg, const char *act, const char *src, const char *size) {
    gtk_list_store_insert_with_values(a->ustore, NULL, -1, 0, name, 1, chg ? chg : "", 2, act, 3, src, 4, size ? size : "", -1);
}

static void upd_buttons(App *a) {
    if (!a->upd_btn) return;                        /* page not built yet */
    gboolean idle = !a->acting && !a->checking;
    AptPlan *p = (a->mode == UM_FULL || a->mode == UM_SAFE) ? a->plan : NULL;
    gboolean deb_ok = p && (p->inst->len || p->remv->len), fp_ok = a->fp_upd->len > 0;
    gtk_widget_set_sensitive(a->chk_deb, deb_ok);
    gtk_widget_set_sensitive(a->chk_fp, fp_ok);
    gboolean sel = (deb_ok && gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(a->chk_deb))) ||
                   (fp_ok && gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(a->chk_fp)));
    gtk_widget_set_sensitive(a->upd_btn, idle && sel);
    gtk_widget_set_sensitive(a->upd_chk_btn, idle);
    if (a->nv_btn) gtk_widget_set_sensitive(a->nv_btn, idle && a->has_apt && !a->nv_ver);
    if (a->nv_cuda) gtk_widget_set_sensitive(a->nv_cuda, idle && a->has_apt && !a->nv_ver);
    if (a->nv_sb_btn) gtk_widget_set_sensitive(a->nv_sb_btn, idle && a->has_apt);
}

static void upd_render(App *a) {
    if (!a->upd_sum) return;
    gtk_list_store_clear(a->ustore);
    AptPlan *p = (a->mode == UM_FULL || a->mode == UM_SAFE) ? a->plan : NULL;
    guint n_deb = p ? p->inst->len + p->remv->len : 0, n_fp = a->fp_upd->len;
    if (p) {
        for (int pass = 0; pass < 2; pass++)         /* upgrades first, then new packages */
            for (guint i = 0; i < p->inst->len; i++) {
                AptPkg *x = p->inst->pdata[i];
                if ((x->from != NULL) != (pass == 0)) continue;
                char *chg = x->from ? g_strdup_printf("%s → %s", x->from, x->to ? x->to : "?")
                                    : g_strdup_printf("→ %s", x->to ? x->to : "?");
                urow(a, x->name, chg, pass ? _("New") : _("Upgrade"), SRC_NAME[SRC_APT], NULL); g_free(chg);
            }
        for (guint i = 0; i < p->remv->len; i++) {
            AptRm *r = p->remv->pdata[i];
            urow(a, r->name, NULL, r->risk == RM_MANUAL ? _("Remove (installed by you)") : _("Remove"), SRC_NAME[SRC_APT], NULL);
        }
        for (guint i = 0; i < p->kept->len; i++) urow(a, p->kept->pdata[i], NULL, _("Held back"), SRC_NAME[SRC_APT], NULL);
    }
    for (guint i = 0; i < n_fp; i++) {
        FpUpd *f = a->fp_upd->pdata[i];
        char *src = g_strdup_printf("%s (%s)", !strcmp(f->remote, "flathub") ? "Flathub" : f->remote,
                                    !strcmp(f->scope, "user") ? _("User") : _("System"));
        urow(a, f->name, f->branch, _("Update"), src, f->size); g_free(src);
    }

    char *sum = a->checking ? g_strdup(_("Checking for updates…"))
              : n_deb + n_fp ? g_strdup_printf(_("%u updates available"), n_deb + n_fp)
              : g_strdup(_("Everything is up to date."));
    char *mk = g_markup_printf_escaped("<b>%s</b>", sum);
    gtk_label_set_markup(GTK_LABEL(a->upd_sum), mk); g_free(mk);

    GString *nt = g_string_new(NULL);
    const char *tail = a->mode == UM_SAFE ? _("Only safe updates (no removals) will be applied.")
                                          : _("Debian updates are disabled until this is resolved.");
    switch (a->note) {
    case UN_LOW_SPACE: g_string_append(nt, _("Not enough free disk space (less than 1 GB). Free some space before updating Debian packages.")); break;
    case UN_NEVER_REMOVE: g_string_append(nt, _("Safe mode: packages are never removed. Updates that need new or removed packages stay held back.")); break;
    case UN_PROTECTED: g_string_append_printf(nt, _("The full update would remove protected packages: %s."), a->note_text); g_string_append_printf(nt, " %s", tail); break;
    case UN_NO_HEADERS: g_string_append_printf(nt, _("The full update would install a kernel without its headers (%s), so DKMS modules such as NVIDIA could not be built for it."), a->note_text); g_string_append_printf(nt, " %s", tail); break;
    case UN_TOO_MANY: g_string_append_printf(nt, _("The full update would remove %s packages, too many to apply automatically."), a->note_text); g_string_append_printf(nt, " %s", tail); break;
    case UN_FULL_FAILED: g_string_append_printf(nt, _("The full update could not be calculated (common during transitions in Debian unstable): %s"), a->note_text); g_string_append_printf(nt, " %s", tail); break;
    case UN_SAFE_FAILED: g_string_append_printf(nt, _("The update could not be calculated: %s"), a->note_text); break;
    default: break;
    }
    if (p && a->hdr_extra) {
        if (nt->len) g_string_append_c(nt, '\n');
        g_string_append(nt, _("Kernel headers were added so that DKMS modules (such as NVIDIA) can be built."));
    }
    if (p && p->kept->len) {
        if (nt->len) g_string_append_c(nt, '\n');
        g_string_append_printf(nt, _("%u packages are held back and will not be updated."), p->kept->len);
    }
    if (a->fp_err) { if (nt->len) g_string_append_c(nt, '\n'); g_string_append(nt, _("Could not check Flatpak updates (no network?). See the log.")); }
    gint64 st = a->has_apt ? mtime("/var/lib/apt/periodic/update-success-stamp") : 0;
    if (st) {
        gint64 age = g_get_real_time() / G_USEC_PER_SEC - st;
        if (age > 24 * 3600) {
            if (nt->len) g_string_append_c(nt, '\n');
            g_string_append_printf(nt, _("Debian package lists are %u hours old. Update them for a current view."), (guint)(age / 3600));
        }
    }
    gtk_label_set_text(GTK_LABEL(a->upd_note), nt->str);
    gtk_widget_set_visible(a->upd_note, nt->len > 0);
    g_string_free(nt, TRUE);

    char *l1 = g_strdup_printf(_("Debian (%u)"), n_deb), *l2 = g_strdup_printf(_("Flatpak (%u)"), n_fp);
    gtk_button_set_label(GTK_BUTTON(a->chk_deb), l1); gtk_button_set_label(GTK_BUTTON(a->chk_fp), l2);
    gtk_widget_set_visible(a->chk_deb, a->has_apt); gtk_widget_set_visible(a->chk_fp, a->has_fp);
    g_free(l1); g_free(l2);

    side_label(a, n_deb + n_fp);
    if (a->reboot_msg && !a->reboot_dismissed) {
        char *m = g_markup_printf_escaped("<b>%s</b>\n%s", _("A restart is needed to finish the updates."), a->reboot_msg);
        gtk_label_set_markup(GTK_LABEL(a->rb_lbl), m); g_free(m);
        gtk_widget_show(a->rb_bar);
    } else gtk_widget_hide(a->rb_bar);
    if (a->cat == CAT_UPD && !a->fail) set_status(a, sum);
    g_free(sum);
    upd_buttons(a);
}

/* ---- checking: the commands run in parallel; the last one to answer finishes the job ---- */
enum { Q_FPU, Q_FPS, Q_FULL, Q_SAFE, Q_MANUAL, Q_PROT, Q_KERN, Q_POL, Q_FULLH, Q_SAFEH, Q_N };
typedef struct { App *a; guint gen; int pending; char *out[Q_N]; gboolean ok[Q_N];
                 int stage; GPtrArray *want[2], *extra[2]; } Check;     /* [0] full-upgrade, [1] upgrade */
typedef struct { Check *c; int which; } Q;

static void chk_free(Check *c) {
    for (int i = 0; i < Q_N; i++) g_free(c->out[i]);
    for (int i = 0; i < 2; i++) { g_clear_pointer(&c->want[i], g_ptr_array_unref); g_clear_pointer(&c->extra[i], g_ptr_array_unref); }
    g_free(c);
}

/* The simulation with the headers is used when it works; if it does not, the plain one still does, and
   hdr_missing() holds back a kernel that would arrive without them. */
static AptPlan *chk_plan(Check *c, int i, char ***extra) {
    int with = i ? Q_SAFEH : Q_FULLH, plain = i ? Q_SAFE : Q_FULL;
    *extra = NULL;
    if (c->out[with]) {
        AptPlan *p = plan_parse(c->out[with], c->ok[with]);
        if (p->ok) { *extra = strv_copy(c->extra[i]); return p; }
        log_append(c->a, c->out[with]);
        plan_free(p);
    }
    return plan_parse(c->out[plain] ? c->out[plain] : "", c->ok[plain]);
}

static void chk_finish(Check *c) {
    App *a = c->a;
    if (c->gen != a->upd_gen) { chk_free(c); return; }       /* a newer check replaced this one */
    a->checking = FALSE;
    struct utsname un; uname(&un);

    g_ptr_array_set_size(a->fp_upd, 0);
    a->fp_err = FALSE;
    if (a->has_fp && (c->out[Q_FPU] || c->out[Q_FPS])) {
        static const char *const scope[] = {"user", "system"};
        for (int i = 0; i < 2; i++) {
            GPtrArray *u = fp_parse(c->out[Q_FPU + i] ? c->out[Q_FPU + i] : "", scope[i], a->inst[SRC_FLATPAK]);
            for (guint k = 0; k < u->len; k++) g_ptr_array_add(a->fp_upd, u->pdata[k]);
            g_ptr_array_set_free_func(u, NULL); g_ptr_array_unref(u);   /* the entries now belong to a->fp_upd */
        }
        a->fp_err = !c->ok[Q_FPU] && !c->ok[Q_FPS];                   /* one installation failing is normal (no system one) */
        if (a->fp_err) log_append(a, c->out[Q_FPU] ? c->out[Q_FPU] : "flatpak remote-ls failed");
        g_ptr_array_sort(a->fp_upd, cmp_fpupd);
    }

    plan_free(a->plan); a->plan = NULL;
    g_free(a->plan_sig); a->plan_sig = NULL;
    g_free(a->note_text); a->note_text = NULL;
    g_strfreev(a->hdr_extra); a->hdr_extra = NULL;
    a->mode = UM_NONE; a->note = UN_NONE;
    if (a->has_apt) {
        char **full_extra, **safe_extra;
        AptPlan *full = chk_plan(c, 0, &full_extra);
        AptPlan *safe = chk_plan(c, 1, &safe_extra);
        char *no_hdr = hdr_missing(c->out[Q_KERN] ? c->out[Q_KERN] : "", full);
        GHashTable *prot = prot_set_parse(c->out[Q_PROT] ? c->out[Q_PROT] : "");
        GHashTable *manual = name_set_parse(c->out[Q_MANUAL] ? c->out[Q_MANUAL] : "");
        plan_classify(full, prot, manual, a->prot_extra, un.release);
        plan_classify(safe, prot, manual, a->prot_extra, un.release);
        a->mode = choose_plan(full, safe, a->never_remove, low_disk_space(), no_hdr != NULL, &a->note);
        if (a->note == UN_PROTECTED) a->note_text = protected_names(full);
        else if (a->note == UN_NO_HEADERS) a->note_text = g_strdup(no_hdr);
        else if (a->note == UN_TOO_MANY) a->note_text = g_strdup_printf("%u", full->remv->len);
        else if (a->note == UN_FULL_FAILED || a->note == UN_SAFE_FAILED) {
            const char *e = a->note == UN_SAFE_FAILED ? safe->err : full->err ? full->err : safe->err;
            a->note_text = g_strdup(e ? e : _("see the log for details"));
            if (!e) log_append(a, c->out[Q_FULL] ? c->out[Q_FULL] : "");
        }
        AptPlan *keep = a->mode == UM_FULL ? full : a->mode == UM_SAFE ? safe : NULL;
        if (keep != full) plan_free(full);
        if (keep != safe) plan_free(safe);
        a->plan = keep;
        a->hdr_extra = a->mode == UM_FULL ? full_extra : a->mode == UM_SAFE ? safe_extra : NULL;
        if (a->hdr_extra != full_extra) g_strfreev(full_extra);
        if (a->hdr_extra != safe_extra) g_strfreev(safe_extra);
        g_free(no_hdr);
        if (a->plan) {
            g_ptr_array_sort(a->plan->inst, cmp_aptpkg); g_ptr_array_sort(a->plan->remv, cmp_aptrm);
            g_ptr_array_sort(a->plan->kept, cmp_str);
            a->plan_sig = plan_signature(a->plan);
        }
        g_hash_table_destroy(prot); g_hash_table_destroy(manual);
    }

    g_free(a->reboot_msg); a->reboot_msg = reboot_text(c->out[Q_KERN], un.release);
    if (a->nv_reboot && !g_file_test("/sys/module/nvidia", G_FILE_TEST_EXISTS)) {   /* installed, but not running yet */
        char *old = a->reboot_msg; const char *m = _("The NVIDIA driver was installed. Restart to start using it.");
        a->reboot_msg = old ? g_strdup_printf("%s\n%s", old, m) : g_strdup(m); g_free(old);
    }
    if (!a->reboot_msg) a->reboot_dismissed = FALSE;
    upd_render(a);
    chk_free(c);
}

static void chk_advance(Check *c);

static void on_chk_out(App *a, gboolean ok, const char *out, gpointer u) {
    Q *q = u; Check *c = q->c; int w = q->which; g_free(q);
    busy_add(a, -1);
    g_free(c->out[w]); c->out[w] = g_strdup(out); c->ok[w] = ok;
    if (--c->pending == 0) chk_advance(c);
}

static void chk_run(Check *c, int which, const char *const *argv) {
    Q *q = g_new0(Q, 1); q->c = c; q->which = which;
    c->pending++;                                    /* counted before the spawn: a failed spawn answers at once */
    run_ex(c->a, argv, on_chk_out, q, TRUE);
}

/* Called when all commands of a stage have answered.  0: plain queries; 1: which of the missing headers exist;
   2: simulations with them added. */
static void chk_advance(Check *c) {
    static const char *const full[] = {"apt-get", "-q", "-s", "full-upgrade", NULL};
    static const char *const safe[] = {"apt-get", "-q", "-s", "upgrade", NULL};
    App *a = c->a;
    if (c->gen != a->upd_gen || !a->has_apt || c->stage == 2) { chk_finish(c); return; }
    c->pending = 1;                                  /* released below */
    if (c->stage == 0) {
        struct utsname un; uname(&un);
        for (int i = 0; i < 2; i++) {
            AptPlan *p = plan_parse(c->out[i ? Q_SAFE : Q_FULL] ? c->out[i ? Q_SAFE : Q_FULL] : "", c->ok[i ? Q_SAFE : Q_FULL]);
            c->want[i] = hdr_wanted(c->out[Q_KERN] ? c->out[Q_KERN] : "", p, un.release, FALSE);
            plan_free(p);
        }
        c->stage = 1;
        if (c->want[0]->len || c->want[1]->len) {
            GPtrArray *v = policy_argv(c->want[0], c->want[1]);
            chk_run(c, Q_POL, (const char *const *)v->pdata); g_ptr_array_unref(v);
        }
    } else {
        c->stage = 2;
        for (int i = 0; i < 2; i++) {
            c->extra[i] = hdr_available(c->want[i], c->out[Q_POL] ? c->out[Q_POL] : "");
            if (!c->extra[i]->len) continue;
            g_ptr_array_add(c->extra[i], NULL);
            GPtrArray *v = apt_argv(i ? safe : full, (char **)c->extra[i]->pdata);
            g_ptr_array_remove_index(c->extra[i], c->extra[i]->len - 1);
            chk_run(c, i ? Q_SAFEH : Q_FULLH, (const char *const *)v->pdata); g_ptr_array_unref(v);
        }
    }
    if (--c->pending == 0) chk_advance(c);
}

static void start_check(App *a) {
    static const char *const fpu[] = {"flatpak", "remote-ls", "--updates", "--user", "--columns=application,branch,origin,download-size,name", NULL};
    static const char *const fps[] = {"flatpak", "remote-ls", "--updates", "--system", "--columns=application,branch,origin,download-size,name", NULL};
    static const char *const full[] = {"apt-get", "-q", "-s", "full-upgrade", NULL};
    static const char *const safe[] = {"apt-get", "-q", "-s", "upgrade", NULL};
    static const char *const man[] = {"apt-mark", "showmanual", NULL};
    static const char *const prot[] = {"dpkg-query", "-W", "-f=${Package}\t${Essential}\t${Priority}\t${Protected}\n", NULL};
    static const char *const kern[] = {"dpkg-query", "-W", "-f=${Package}\t${db:Status-Abbrev}\t${Version}\n",
                                       "linux-image-*", "linux-headers-*", "dkms", NULL};
    Check *c = g_new0(Check, 1); c->a = a; c->gen = ++a->upd_gen; c->pending = 1;   /* the extra 1 is released below */
    a->checking = TRUE;
    char **sp = enabled_remotes(a); gboolean fp_any = a->has_fp && sp[0]; g_strfreev(sp);
    if (fp_any) { chk_run(c, Q_FPU, fpu); chk_run(c, Q_FPS, fps); }
    if (a->has_apt) {
        chk_run(c, Q_FULL, full); chk_run(c, Q_SAFE, safe); chk_run(c, Q_MANUAL, man);
        chk_run(c, Q_PROT, prot); chk_run(c, Q_KERN, kern);
    }
    upd_render(a);
    if (--c->pending == 0) chk_advance(c);
}

/* ---- review dialog ---- */
static gboolean confirm_updates(App *a, gboolean deb, gboolean fp) {
    AptPlan *p = deb ? a->plan : NULL;
    GString *body = g_string_new(NULL), *warn = g_string_new(NULL);
    if (p) {
        guint up = 0, nw = 0;
        for (guint i = 0; i < p->inst->len; i++) { if (((AptPkg *)p->inst->pdata[i])->from) up++; else nw++; }
        g_string_append_printf(body, _("Debian: %u to upgrade, %u new, %u to remove"), up, nw, p->remv->len);
        g_string_append_c(body, '\n');
        for (int pass = 0; pass < 2; pass++) {
            gboolean head = FALSE;
            for (guint i = 0; i < p->inst->len; i++) {
                AptPkg *x = p->inst->pdata[i];
                if ((x->from != NULL) != (pass == 0)) continue;
                if (!head) { g_string_append_printf(body, "\n%s:\n", pass ? _("New") : _("Upgrade")); head = TRUE; }
                if (x->from) g_string_append_printf(body, "  %s  %s → %s\n", x->name, x->from, x->to ? x->to : "?");
                else g_string_append_printf(body, "  %s  → %s\n", x->name, x->to ? x->to : "?");
            }
        }
        if (p->remv->len) {
            g_string_append_printf(body, "\n%s:\n", _("Remove"));
            for (guint i = 0; i < p->remv->len; i++) {
                AptRm *r = p->remv->pdata[i];
                g_string_append_printf(body, "  %s%s\n", r->name, r->risk == RM_MANUAL ? "  ⚠" : "");
            }
        }
        if (p->kept->len) {
            g_string_append_printf(body, "\n%s:\n ", _("Held back"));
            for (guint i = 0; i < p->kept->len && i < 60; i++) g_string_append_printf(body, " %s", (char *)p->kept->pdata[i]);
            g_string_append_c(body, '\n');
        }
        if (p->remv->len) {
            g_string_append_printf(warn, "⚠ %s\n", _("Packages will be removed. Review the list carefully."));
            if (p->n_manual) g_string_append_printf(warn, "⚠ %s\n", _("Some of them were installed by you."));
        }
        if (a->mode == UM_SAFE) g_string_append_printf(warn, "• %s\n", _("Safe mode: nothing will be removed."));
        GPtrArray *trig = reboot_triggers(p);       /* (not named "tr": that is the translation function) */
        if (trig->len) {
            GString *n = g_string_new(NULL);
            for (guint i = 0; i < trig->len && i < 4; i++) { if (n->len) g_string_append(n, ", "); g_string_append(n, trig->pdata[i]); }
            if (trig->len > 4) g_string_append_printf(n, " (+%u)", trig->len - 4);
            g_string_append(warn, "⚠ ");
            g_string_append_printf(warn, _("This update includes %s. A restart will probably be needed afterwards."), n->str);
            g_string_append_c(warn, '\n'); g_string_free(n, TRUE);
        }
        g_ptr_array_unref(trig);
    }
    if (fp) {
        if (body->len) g_string_append_c(body, '\n');
        g_string_append_printf(body, _("Flatpak: %u updates"), a->fp_upd->len);
        g_string_append_c(body, '\n');
        for (guint i = 0; i < a->fp_upd->len; i++) {
            FpUpd *f = a->fp_upd->pdata[i];
            g_string_append_printf(body, "  %s  %s  %s  %s\n", f->name, f->branch, f->remote, f->size);
        }
    }
    gboolean risky = p && p->remv->len;
    GtkWidget *d = gtk_dialog_new_with_buttons(_("Review updates"), GTK_WINDOW(a->win), GTK_DIALOG_MODAL | GTK_DIALOG_DESTROY_WITH_PARENT,
        _("Cancel"), GTK_RESPONSE_CANCEL, risky ? _("Update anyway") : _("Update"), GTK_RESPONSE_OK, NULL);
    gtk_window_set_default_size(GTK_WINDOW(d), 640, 520);
    gtk_container_set_border_width(GTK_CONTAINER(d), 10);
    GtkWidget *box = gtk_dialog_get_content_area(GTK_DIALOG(d));
    gtk_box_set_spacing(GTK_BOX(box), 8);
    GtkWidget *intro = gtk_label_new(_("Review what will change before continuing."));
    gtk_label_set_xalign(GTK_LABEL(intro), 0);
    gtk_box_pack_start(GTK_BOX(box), intro, FALSE, FALSE, 0);
    GtkWidget *tv = gtk_text_view_new();
    gtk_text_view_set_editable(GTK_TEXT_VIEW(tv), FALSE);
    gtk_text_view_set_cursor_visible(GTK_TEXT_VIEW(tv), FALSE);
    gtk_text_view_set_monospace(GTK_TEXT_VIEW(tv), TRUE);
    gtk_text_buffer_set_text(gtk_text_view_get_buffer(GTK_TEXT_VIEW(tv)), body->str, -1);
    gtk_box_pack_start(GTK_BOX(box), scrolled(tv, GTK_POLICY_AUTOMATIC), TRUE, TRUE, 0);
    if (warn->len) {
        GtkWidget *wl = gtk_label_new(warn->str);
        gtk_label_set_xalign(GTK_LABEL(wl), 0); gtk_label_set_line_wrap(GTK_LABEL(wl), TRUE);
        gtk_box_pack_start(GTK_BOX(box), wl, FALSE, FALSE, 0);
    }
    gtk_dialog_set_default_response(GTK_DIALOG(d), risky ? GTK_RESPONSE_CANCEL : GTK_RESPONSE_OK);
    gtk_widget_show_all(d);
    gboolean ok = gtk_dialog_run(GTK_DIALOG(d)) == GTK_RESPONSE_OK;
    gtk_widget_destroy(d);
    g_string_free(body, TRUE); g_string_free(warn, TRUE);
    return ok;
}

/* ---- applying: verify -> apt (pkexec) -> flatpak.  Everything the steps need is copied into Apply before the
   dialog opens, because a new check may replace a->plan while the dialog is on screen. ---- */
typedef struct { App *a; gboolean deb, fp, no_removals; UpdMode mode; char *sig, **extra; } Apply;
static void apply_free(Apply *ap) { g_free(ap->sig); g_strfreev(ap->extra); g_free(ap); }

static void upd_finish(Apply *ap, gboolean ok) {
    App *a = ap->a;
    log_append(a, ok ? _("== Done ==") : _("== Failed =="));
    if (!ok) gtk_expander_set_expanded(GTK_EXPANDER(a->exp), TRUE);
    a->fail = !ok && !a->show_log;
    a->acting = FALSE; a->reboot_dismissed = FALSE;
    if (a->fail) set_status(a, _("Operation failed. Enable the log in Settings for details."));
    refresh_installed(a); load_catalog(a, SRC_APT);
    if (ap->fp) load_catalog(a, SRC_FLATPAK);
    start_check(a);                                  /* what is left, and whether a restart is now needed */
    refresh_btn(a);
    apply_free(ap);
}

static void on_fp_done(App *a, gboolean ok, const char *out, gpointer u) {
    busy_add(a, -1); log_append(a, out);
    upd_finish(u, ok);
}

static void fp_step(Apply *ap) {
    static const char *const v[] = {"flatpak", "update", "--noninteractive", "-y", NULL};
    set_status(ap->a, _("Updating Flatpak apps…"));
    run(ap->a, v, on_fp_done, ap);
}

static void on_apt_done(App *a, gboolean ok, const char *out, gpointer u) {
    Apply *ap = u; busy_add(a, -1); log_append(a, out);
    if (!ok) { upd_finish(ap, FALSE); return; }      /* stop here: nothing else is touched after a failure */
    if (ap->fp) fp_step(ap); else upd_finish(ap, TRUE);
}

static void apt_step(Apply *ap) {
    App *a = ap->a;
    GPtrArray *v = g_ptr_array_new_with_free_func(g_free);
    const char *head[] = {"pkexec", "env", UPD_ENV[0], UPD_ENV[1], UPD_ENV[2], "apt-get", "-y",
                          "-o", "Dpkg::Options::=--force-confdef", "-o", "Dpkg::Options::=--force-confold", NULL};
    for (int i = 0; head[i]; i++) g_ptr_array_add(v, g_strdup(head[i]));
    if (ap->no_removals) g_ptr_array_add(v, g_strdup("--no-remove"));   /* apt aborts if a removal shows up anyway */
    g_ptr_array_add(v, g_strdup(ap->mode == UM_FULL ? "full-upgrade" : "upgrade"));
    for (char **x = ap->extra; x && *x; x++) g_ptr_array_add(v, g_strdup(*x));
    g_ptr_array_add(v, NULL);
    set_status(a, _("Updating Debian packages…"));
    run(a, (const char *const *)v->pdata, on_apt_done, ap);              /* argv is copied at spawn */
    g_ptr_array_unref(v);
}

static void on_verify(App *a, gboolean ok, const char *out, gpointer u) {
    Apply *ap = u; busy_add(a, -1);
    AptPlan *now = plan_parse(out, ok); char *sig = plan_signature(now);
    gboolean same = now->ok && !strcmp(sig, ap->sig);
    g_free(sig); plan_free(now);
    if (!same) {
        log_append(a, _("The package state changed since the check. Nothing was changed; review the new list."));
        set_status(a, _("The package state changed since the check. Nothing was changed; review the new list."));
        a->fail = TRUE;                              /* keeps this message on screen until the user acts */
        a->acting = FALSE; refresh_btn(a); start_check(a); apply_free(ap);
        return;
    }
    apt_step(ap);
}

static void verify_step(Apply *ap) {
    static const char *const full[] = {"apt-get", "-q", "-s", "full-upgrade", NULL};
    static const char *const safe[] = {"apt-get", "-q", "-s", "upgrade", NULL};
    set_status(ap->a, _("Verifying the update plan…"));
    GPtrArray *v = apt_argv(ap->mode == UM_FULL ? full : safe, ap->extra);
    run_ex(ap->a, (const char *const *)v->pdata, on_verify, ap, TRUE);
    g_ptr_array_unref(v);
}

static void on_upd_apply(GtkButton *b, App *a) {
    if (a->acting || a->checking) return;
    a->fail = FALSE;
    AptPlan *p = (a->mode == UM_FULL || a->mode == UM_SAFE) ? a->plan : NULL;
    gboolean deb = p && (p->inst->len || p->remv->len) && gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(a->chk_deb));
    gboolean fp = a->fp_upd->len && gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(a->chk_fp));
    if (!deb && !fp) return;
    Apply *ap = g_new0(Apply, 1);
    ap->a = a; ap->deb = deb; ap->fp = fp; ap->mode = a->mode;
    ap->sig = deb ? g_strdup(a->plan_sig) : NULL;
    ap->extra = deb ? g_strdupv(a->hdr_extra) : NULL;
    ap->no_removals = !deb || !p->remv->len;
    if (!confirm_updates(a, deb, fp)) { apply_free(ap); return; }
    a->acting = TRUE; upd_buttons(a);
    if (deb) verify_step(ap); else fp_step(ap);
}

static void on_upd_toggle(GtkToggleButton *t, App *a) { upd_buttons(a); }
static void on_upd_check(GtkButton *b, App *a) { a->fail = FALSE; act_refresh(NULL, NULL, a); }
static void on_rb_response(GtkInfoBar *bar, int resp, App *a) { a->reboot_dismissed = TRUE; gtk_widget_hide(GTK_WIDGET(bar)); }

static GtkWidget *build_reboot_bar(App *a) {
    a->rb_bar = gtk_info_bar_new();
    gtk_info_bar_set_message_type(GTK_INFO_BAR(a->rb_bar), GTK_MESSAGE_WARNING);
    gtk_info_bar_set_show_close_button(GTK_INFO_BAR(a->rb_bar), TRUE);
    a->rb_lbl = gtk_label_new(NULL);
    gtk_label_set_xalign(GTK_LABEL(a->rb_lbl), 0); gtk_label_set_line_wrap(GTK_LABEL(a->rb_lbl), TRUE);
    gtk_container_add(GTK_CONTAINER(gtk_info_bar_get_content_area(GTK_INFO_BAR(a->rb_bar))), a->rb_lbl);
    g_signal_connect(a->rb_bar, "response", G_CALLBACK(on_rb_response), a);
    gtk_widget_show_all(a->rb_bar);
    gtk_widget_set_no_show_all(a->rb_bar, TRUE);     /* shown only when a restart is needed */
    gtk_widget_hide(a->rb_bar);
    return a->rb_bar;
}

/* ---- NVIDIA drivers ----
   The driver is Debian's non-free "nvidia-driver", installed together with what DKMS needs to build the kernel
   module (build-essential, dkms and the headers of the running kernel).  It follows the same safety steps as an
   update: a simulation, the protected-package check, a review dialog, a second simulation compared with the first,
   and only then apt, run with DEBIAN_FRONTEND=noninteractive: a debconf question would wait for an answer that
   nobody can give from here and freeze the operation. */
typedef struct { App *a; GPtrArray *pkgs; int pending; char *out[5]; gboolean ok[5]; int stage; GPtrArray *want; char *sig; gboolean no_removals; } Nv;
typedef struct { Nv *nv; int which; } NvQ;
enum { NQ_SIM, NQ_MANUAL, NQ_PROT, NQ_KERN, NQ_POL };

static void nv_free(Nv *nv) {
    g_ptr_array_unref(nv->pkgs);
    for (int i = 0; i < 5; i++) g_free(nv->out[i]);
    g_clear_pointer(&nv->want, g_ptr_array_unref);
    g_free(nv->sig); g_free(nv);
}

static void nv_end(Nv *nv) {                        /* nothing (more) will happen: release the UI */
    App *a = nv->a; nv_free(nv);
    a->acting = FALSE; upd_render(a);
}

static void nv_message(App *a, GtkMessageType t, const char *text) {
    GtkWidget *d = gtk_message_dialog_new(GTK_WINDOW(a->win), GTK_DIALOG_MODAL | GTK_DIALOG_DESTROY_WITH_PARENT, t,
                                          GTK_BUTTONS_CLOSE, "%s", text);
    gtk_window_set_title(GTK_WINDOW(d), _("NVIDIA drivers"));
    gtk_dialog_run(GTK_DIALOG(d)); gtk_widget_destroy(d);
}

static gboolean secure_boot_on(void) {              /* EFI variable: 4 bytes of attributes, then 1 when enabled */
    char *d = NULL; gsize n = 0; gboolean on = FALSE;
    if (g_file_get_contents("/sys/firmware/efi/efivars/SecureBoot-8be4df61-93ca-11d2-aa0d-00e098032b8c", &d, &n, NULL)) {
        on = n >= 5 && d[4] == 1; g_free(d);
    }
    return on;
}

static void nv_render(App *a) {
    if (!a->nv_box) return;
    gtk_widget_set_visible(a->nv_box, a->nv_gpu != NULL && a->has_apt);
    if (!a->nv_gpu) return;
    char *t = a->nv_ver
        ? g_strdup_printf(_("%s\nDriver installed: version %s. Its future updates arrive with the system updates above."), a->nv_gpu, a->nv_ver)
        : g_strdup_printf(_("%s\nThe proprietary driver (nvidia-driver) is not installed."), a->nv_gpu);
    gtk_label_set_text(GTK_LABEL(a->nv_lbl), t); g_free(t);
    gtk_widget_set_visible(a->nv_btn, !a->nv_ver);              /* nothing left to install: no dead controls */
    gtk_widget_set_visible(a->nv_cuda_row, !a->nv_ver);
    gtk_widget_set_visible(a->nv_sb_btn, secure_boot_on());     /* registering the key is only about Secure Boot */
    upd_buttons(a);
}

static void on_nv_ver(App *a, gboolean ok, const char *out, gpointer u) {
    busy_add(a, -1);
    g_free(a->nv_ver); a->nv_ver = ok ? nv_parse_ver(out) : NULL;
    nv_render(a);
}

static void nv_query(App *a) {
    static const char *const v[] = {"dpkg-query", "-W", "-f=${db:Status-Abbrev}\t${Version}\n", "nvidia-driver", NULL};
    run_ex(a, v, on_nv_ver, NULL, TRUE);
}

static void nv_init(App *a) {                       /* called once, after the window exists */
    g_free(a->nv_gpu); a->nv_gpu = nv_detect("/sys/bus/pci/devices");
    nv_render(a);
    if (a->nv_gpu && a->has_apt) nv_query(a);
}

/* ---- Secure Boot: registering the DKMS signing key (MOK) ----
   With Secure Boot on, the kernel only loads modules signed with a key that shim knows.  DKMS signs what it builds
   with /var/lib/dkms/mok.key; its certificate (mok.pub) has to be enrolled through the firmware's MOK manager, which
   asks for a one-time password at the next boot.  Nothing can be asked during an unattended apt run, so this window
   collects the password first.  One pkexec then creates the key if it is missing and queues the enrollment
   (mokutil --import, with a password hash made by openssl: the password itself never appears in a command line). */
#define DKMS_PUB "/var/lib/dkms/mok.pub"
typedef void (*SbDone)(gpointer ud, gboolean proceed);
typedef struct { SbDone done; gpointer ud; gboolean force; } SbCheck;
typedef struct {
    App *a; GtkWidget *dlg, *pw1, *pw2, *msg, *form, *reg, *skip;
    SbDone done; gpointer ud; char *hashfile;
    gboolean working, registered;
} Sb;

static void sb_finish(Sb *sb, gboolean proceed) {
    SbDone done = sb->done; gpointer ud = sb->ud;
    gtk_widget_destroy(sb->dlg);
    g_free(sb->hashfile); g_free(sb);
    if (done) done(ud, proceed);
}

static void sb_say(Sb *sb, const char *t) { gtk_label_set_text(GTK_LABEL(sb->msg), t); gtk_widget_show(sb->msg); }

static void sb_working(Sb *sb, gboolean on) {
    sb->working = on;
    gtk_widget_set_sensitive(sb->form, !on);
    gtk_widget_set_sensitive(sb->reg, !on);
}

static char *last_line(const char *out) {           /* the last non-empty line: where tools put their error */
    char **l = g_strsplit(out, "\n", -1); char *r = NULL;
    for (int i = 0; l[i]; i++) if (*g_strstrip(l[i])) { g_free(r); r = g_strdup(l[i]); }
    g_strfreev(l);
    return r ? r : g_strdup("?");
}

static void on_sb_import(App *a, gboolean ok, const char *out, gpointer u) {
    Sb *sb = u; busy_add(a, -1);
    g_unlink(sb->hashfile);
    log_append(a, out);
    if (ok) {
        sb->registered = TRUE;
        sb_say(sb, _("The key was queued for registration. Restart the computer after the installation: on the blue \"MOK management\" screen choose Enroll MOK, then Continue, then Yes, type the password you just chose and select Reboot. Until then the NVIDIA module will not load."));
        gtk_widget_hide(sb->form); gtk_widget_hide(sb->skip);
        gtk_button_set_label(GTK_BUTTON(sb->reg), _("Continue"));
    } else {
        char *l = last_line(out), *m = g_strdup_printf(_("Could not register the key: %s"), l);
        sb_say(sb, m); g_free(m); g_free(l);
    }
    sb_working(sb, FALSE);
}

static void on_sb_hash(App *a, gboolean ok, const char *out, gpointer u) {
    Sb *sb = u; busy_add(a, -1);
    char *h = g_strstrip(g_strdup(out));
    if (!ok || !g_str_has_prefix(h, "$6$") || strpbrk(h, " \t\r\n") || strlen(h) > 200) {
        sb_say(sb, _("Could not prepare the password."));
        sb_working(sb, FALSE); g_free(h); return;
    }
    g_free(sb->hashfile);
    sb->hashfile = g_build_filename(g_get_user_runtime_dir(), "xfce-store-mok.hash", NULL);
    char *content = g_strdup_printf("%s\n", h);
    GError *e = NULL;
    if (!g_file_set_contents(sb->hashfile, content, -1, &e)) {
        sb_say(sb, e->message); g_error_free(e); sb_working(sb, FALSE);
    } else {
        g_chmod(sb->hashfile, 0600);
        static const char script[] =
            "set -e; dir=/var/lib/dkms; mkdir -p \"$dir\"\n"
            "if [ ! -e \"$dir/mok.key\" ] || [ ! -e \"$dir/mok.pub\" ]; then\n"
            "  umask 077\n"
            "  openssl req -new -x509 -nodes -utf8 -sha256 -days 36500 -batch -newkey rsa:2048 -keyout \"$dir/mok.key\" "
            "-outform DER -out \"$dir/mok.pub\" -subj \"/CN=$2 DKMS module signing key/\" "
            "-addext basicConstraints=critical,CA:FALSE -addext keyUsage=digitalSignature "
            "-addext extendedKeyUsage=codeSigning,1.3.6.1.4.1.2312.16.1.2 -addext subjectKeyIdentifier=hash\n"
            "  chmod 644 \"$dir/mok.pub\"\n"
            "fi\n"
            "mokutil --import \"$dir/mok.pub\" --hash-file \"$1\"\n";
        const char *v[] = {"pkexec", "sh", "-c", script, "sh", sb->hashfile, g_get_host_name(), NULL};
        run_ex(a, v, on_sb_import, sb, FALSE);
    }
    g_free(content); g_free(h);
}

static void sb_register(Sb *sb) {
    const char *p1 = gtk_entry_get_text(GTK_ENTRY(sb->pw1)), *p2 = gtk_entry_get_text(GTK_ENTRY(sb->pw2));
    if (strcmp(p1, p2)) { sb_say(sb, _("The passwords do not match.")); return; }
    gsize n = strlen(p1); gboolean okc = n >= 8 && n <= 16;
    for (gsize i = 0; okc && i < n; i++) if (!g_ascii_isalnum(p1[i])) okc = FALSE;
    if (!okc) { sb_say(sb, _("The password must have 8 to 16 letters and numbers.")); return; }
    sb_say(sb, _("Registering the key…")); sb_working(sb, TRUE);
    static const char *const v[] = {"openssl", "passwd", "-6", "-stdin", NULL};
    char *in = g_strdup_printf("%s\n", p1);
    run_stdin(sb->a, v, in, on_sb_hash, sb);
    g_free(in);
}

static void on_sb_response(GtkDialog *d, int resp, Sb *sb) {
    if (sb->working) return;                         /* pkexec is running: wait for it */
    if (resp == GTK_RESPONSE_APPLY) { if (sb->registered) sb_finish(sb, TRUE); else sb_register(sb); }
    else if (resp == GTK_RESPONSE_REJECT) sb_finish(sb, TRUE);   /* skip: go on without registering */
    else sb_finish(sb, FALSE);                                    /* cancel */
}

static void sb_open(App *a, SbDone done, gpointer ud) {
    Sb *sb = g_new0(Sb, 1); sb->a = a; sb->done = done; sb->ud = ud;
    sb->dlg = gtk_dialog_new_with_buttons(_("Secure Boot key"), GTK_WINDOW(a->win), GTK_DIALOG_MODAL | GTK_DIALOG_DESTROY_WITH_PARENT,
        _("Cancel"), GTK_RESPONSE_CANCEL, NULL);
    sb->skip = gtk_dialog_add_button(GTK_DIALOG(sb->dlg), _("Skip"), GTK_RESPONSE_REJECT);
    sb->reg = gtk_dialog_add_button(GTK_DIALOG(sb->dlg), _("Register key"), GTK_RESPONSE_APPLY);
    gtk_style_context_add_class(gtk_widget_get_style_context(sb->reg), "suggested-action");
    gtk_window_set_default_size(GTK_WINDOW(sb->dlg), 480, -1);
    gtk_container_set_border_width(GTK_CONTAINER(sb->dlg), 12);
    GtkWidget *box = gtk_dialog_get_content_area(GTK_DIALOG(sb->dlg));
    gtk_box_set_spacing(GTK_BOX(box), 8);
    GtkWidget *info = gtk_label_new(_("Secure Boot is enabled, so the kernel only loads modules signed with a key that you have registered. The NVIDIA module is built on this computer and signed with a key made for it. Choose a one-time password now: at the next restart a blue screen will ask for it to finish registering the key."));
    gtk_label_set_xalign(GTK_LABEL(info), 0); gtk_label_set_line_wrap(GTK_LABEL(info), TRUE); gtk_label_set_max_width_chars(GTK_LABEL(info), 60);
    gtk_box_pack_start(GTK_BOX(box), info, FALSE, FALSE, 0);
    sb->form = gtk_box_new(GTK_ORIENTATION_VERTICAL, 6);
    sb->pw1 = gtk_entry_new(); sb->pw2 = gtk_entry_new();
    GtkWidget *es[] = {sb->pw1, sb->pw2};
    const char *ph[] = {_("One-time password"), _("Repeat the password")};
    for (int i = 0; i < 2; i++) {
        gtk_entry_set_visibility(GTK_ENTRY(es[i]), FALSE);
        gtk_entry_set_max_length(GTK_ENTRY(es[i]), 16);
        gtk_entry_set_placeholder_text(GTK_ENTRY(es[i]), ph[i]);
        gtk_entry_set_activates_default(GTK_ENTRY(es[i]), TRUE);
        gtk_box_pack_start(GTK_BOX(sb->form), es[i], FALSE, FALSE, 0);
    }
    GtkWidget *hint = gtk_label_new(_("Use 8 to 16 letters and numbers only. The screen where you will type it uses a US keyboard layout."));
    gtk_label_set_xalign(GTK_LABEL(hint), 0); gtk_label_set_line_wrap(GTK_LABEL(hint), TRUE); gtk_label_set_max_width_chars(GTK_LABEL(hint), 60);
    gtk_style_context_add_class(gtk_widget_get_style_context(hint), "dim-label");
    gtk_box_pack_start(GTK_BOX(sb->form), hint, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(box), sb->form, FALSE, FALSE, 0);
    sb->msg = gtk_label_new(NULL);
    gtk_label_set_xalign(GTK_LABEL(sb->msg), 0); gtk_label_set_line_wrap(GTK_LABEL(sb->msg), TRUE); gtk_label_set_max_width_chars(GTK_LABEL(sb->msg), 60);
    gtk_box_pack_start(GTK_BOX(box), sb->msg, FALSE, FALSE, 0);
    gtk_dialog_set_default_response(GTK_DIALOG(sb->dlg), GTK_RESPONSE_APPLY);
    g_signal_connect(sb->dlg, "response", G_CALLBACK(on_sb_response), sb);
    gtk_widget_show_all(sb->dlg);
    gtk_widget_hide(sb->msg);
}

static void on_sb_test(App *a, gboolean ok, const char *out, gpointer u) {
    SbCheck *c = u; busy_add(a, -1);
    /* mokutil --test-key is backwards: it exits 0 when the key is NOT enrolled yet (it could be enrolled) and 1 when it
       already is, so the message (LC_ALL=C) decides, not the exit code. */
    gboolean enrolled = out && strstr(out, "is already enrolled") != NULL;
    (void)ok;
    SbDone done = c->done; gpointer ud = c->ud; gboolean force = c->force; g_free(c);
    if (enrolled) {
        if (force) nv_message(a, GTK_MESSAGE_INFO, _("The signing key is already registered."));
        if (done) done(ud, TRUE);
        return;
    }
    sb_open(a, done, ud);
}

/* Is the DKMS key already known to shim?  If not, show the registration window.  done(ud, proceed) tells the caller
   whether to go on.  force: also say so when there is nothing to do (the button of the updates page). */
static void sb_check(App *a, SbDone done, gpointer ud, gboolean force) {
    if (!have("mokutil")) {
        nv_message(a, GTK_MESSAGE_WARNING, _("The mokutil tool was not found, so the key cannot be registered from here. Install the mokutil package and try again from the Updates page."));
        if (done) done(ud, TRUE);
        return;
    }
    SbCheck *c = g_new0(SbCheck, 1); c->done = done; c->ud = ud; c->force = force;
    set_status(a, _("Checking the Secure Boot key…"));
    static const char *const v[] = {"mokutil", "--test-key", DKMS_PUB, NULL};
    run_ex(a, v, on_sb_test, c, TRUE);
}

static void nv_sb_standalone_done(gpointer ud, gboolean proceed) { App *a = ud; a->acting = FALSE; upd_render(a); }

static void on_nv_sb(GtkButton *b, App *a) {
    if (a->acting) return;
    a->acting = TRUE; upd_buttons(a);
    sb_check(a, nv_sb_standalone_done, a, TRUE);
}

/* review dialog; TRUE when the user confirms */
static gboolean nv_confirm(App *a, AptPlan *p) {
    struct utsname un; uname(&un);
    g_ptr_array_sort(p->inst, cmp_aptpkg); g_ptr_array_sort(p->remv, cmp_aptrm);
    GString *body = g_string_new(NULL), *warn = g_string_new(NULL);
    g_string_append_printf(body, _("NVIDIA: %u to install or upgrade, %u to remove"), p->inst->len, p->remv->len);
    g_string_append(body, "\n\n");
    for (guint i = 0; i < p->inst->len; i++) {
        AptPkg *x = p->inst->pdata[i];
        g_string_append_printf(body, "  %s  → %s\n", x->name, x->to ? x->to : "?");
    }
    if (p->remv->len) {
        g_string_append_printf(body, "\n%s:\n", _("Remove"));
        for (guint i = 0; i < p->remv->len; i++) {
            AptRm *r = p->remv->pdata[i];
            g_string_append_printf(body, "  %s%s\n", r->name, r->risk == RM_MANUAL ? "  ⚠" : "");
        }
        g_string_append_printf(warn, "⚠ %s\n", _("Packages will be removed. Review the list carefully."));
        if (p->n_manual) g_string_append_printf(warn, "⚠ %s\n", _("Some of them were installed by you."));
    }
    g_string_append_printf(warn, "• ");
    g_string_append_printf(warn, _("The driver module is built with DKMS for the running kernel (%s). This can take several minutes; do not turn the computer off."), un.release);
    g_string_append_printf(warn, "\n• %s\n", _("The open-source nouveau driver will be disabled. A restart is needed to start using the NVIDIA driver."));
    if (secure_boot_on())
        g_string_append_printf(warn, "⚠ %s\n", _("Secure Boot is enabled. After you confirm, a window will help you register the signing key that lets the module load."));
    gboolean risky = p->remv->len > 0;
    GtkWidget *d = gtk_dialog_new_with_buttons(_("Install NVIDIA driver"), GTK_WINDOW(a->win), GTK_DIALOG_MODAL | GTK_DIALOG_DESTROY_WITH_PARENT,
        _("Cancel"), GTK_RESPONSE_CANCEL, _("Install"), GTK_RESPONSE_OK, NULL);
    gtk_window_set_default_size(GTK_WINDOW(d), 620, 480);
    gtk_container_set_border_width(GTK_CONTAINER(d), 10);
    GtkWidget *box = gtk_dialog_get_content_area(GTK_DIALOG(d));
    gtk_box_set_spacing(GTK_BOX(box), 8);
    GtkWidget *intro = gtk_label_new(_("Review what will change before continuing."));
    gtk_label_set_xalign(GTK_LABEL(intro), 0);
    gtk_box_pack_start(GTK_BOX(box), intro, FALSE, FALSE, 0);
    GtkWidget *tv = gtk_text_view_new();
    gtk_text_view_set_editable(GTK_TEXT_VIEW(tv), FALSE);
    gtk_text_view_set_cursor_visible(GTK_TEXT_VIEW(tv), FALSE);
    gtk_text_view_set_monospace(GTK_TEXT_VIEW(tv), TRUE);
    gtk_text_buffer_set_text(gtk_text_view_get_buffer(GTK_TEXT_VIEW(tv)), body->str, -1);
    gtk_box_pack_start(GTK_BOX(box), scrolled(tv, GTK_POLICY_AUTOMATIC), TRUE, TRUE, 0);
    GtkWidget *wl = gtk_label_new(warn->str);
    gtk_label_set_xalign(GTK_LABEL(wl), 0); gtk_label_set_line_wrap(GTK_LABEL(wl), TRUE);
    gtk_box_pack_start(GTK_BOX(box), wl, FALSE, FALSE, 0);
    gtk_dialog_set_default_response(GTK_DIALOG(d), risky ? GTK_RESPONSE_CANCEL : GTK_RESPONSE_OK);
    gtk_widget_show_all(d);
    gboolean ok = gtk_dialog_run(GTK_DIALOG(d)) == GTK_RESPONSE_OK;
    gtk_widget_destroy(d);
    g_string_free(body, TRUE); g_string_free(warn, TRUE);
    return ok;
}

static void on_nv_done(App *a, gboolean ok, const char *out, gpointer u) {
    Nv *nv = u; busy_add(a, -1);
    log_append(a, out); log_append(a, ok ? _("== Done ==") : _("== Failed =="));
    if (!ok) gtk_expander_set_expanded(GTK_EXPANDER(a->exp), TRUE);
    a->fail = !ok && !a->show_log;
    if (a->fail) set_status(a, _("Operation failed. Enable the log in Settings for details."));
    if (ok) { a->nv_reboot = TRUE; a->reboot_dismissed = FALSE; }
    nv_free(nv); a->acting = FALSE;
    refresh_installed(a); load_catalog(a, SRC_APT);
    nv_query(a);                                     /* the section shows the installed version */
    start_check(a);                                  /* also decides whether the restart warning appears */
    refresh_btn(a);
}

static void nv_apt_step(Nv *nv) {
    App *a = nv->a;
    GPtrArray *v = g_ptr_array_new_with_free_func(g_free);
    const char *head[] = {"pkexec", "env", UPD_ENV[0], UPD_ENV[1], UPD_ENV[2], "apt-get", "-y",
                          "-o", "Dpkg::Options::=--force-confdef", "-o", "Dpkg::Options::=--force-confold", NULL};
    for (int i = 0; head[i]; i++) g_ptr_array_add(v, g_strdup(head[i]));
    if (nv->no_removals) g_ptr_array_add(v, g_strdup("--no-remove"));
    g_ptr_array_add(v, g_strdup("install"));
    for (guint i = 0; i < nv->pkgs->len; i++) g_ptr_array_add(v, g_strdup(nv->pkgs->pdata[i]));
    g_ptr_array_add(v, NULL);
    set_status(a, _("Installing the NVIDIA driver…"));
    run(a, (const char *const *)v->pdata, on_nv_done, nv);
    g_ptr_array_unref(v);
}

static void on_nv_verify(App *a, gboolean ok, const char *out, gpointer u) {
    Nv *nv = u; busy_add(a, -1);
    AptPlan *now = plan_parse(out, ok); char *sig = plan_signature(now);
    gboolean same = now->ok && !strcmp(sig, nv->sig);
    g_free(sig); plan_free(now);
    if (!same) {
        const char *m = _("The package state changed since the review. Nothing was changed; try again.");
        log_append(a, m); nv_end(nv);
        nv_message(a, GTK_MESSAGE_WARNING, m);
        return;
    }
    nv_apt_step(nv);
}

static void nv_sim_argv(Nv *nv, GPtrArray *v) {     /* apt-get -q -s install <packages> */
    const char *head[] = {"apt-get", "-q", "-s", "install", NULL};
    for (int i = 0; head[i]; i++) g_ptr_array_add(v, g_strdup(head[i]));
    for (guint i = 0; i < nv->pkgs->len; i++) g_ptr_array_add(v, g_strdup(nv->pkgs->pdata[i]));
    g_ptr_array_add(v, NULL);
}

static void nv_verify(Nv *nv) {                    /* second simulation, compared with the reviewed one */
    App *a = nv->a;
    set_status(a, _("Verifying the NVIDIA installation plan…"));
    GPtrArray *v = g_ptr_array_new_with_free_func(g_free); nv_sim_argv(nv, v);
    run_ex(a, (const char *const *)v->pdata, on_nv_verify, nv, TRUE);
    g_ptr_array_unref(v);
}

static void nv_after_sb(gpointer ud, gboolean proceed) {
    Nv *nv = ud;
    if (proceed) nv_verify(nv); else nv_end(nv);
}

static void nv_planned(Nv *nv) {                    /* the three queries have answered */
    App *a = nv->a; struct utsname un; uname(&un);
    AptPlan *p = plan_parse(nv->out[NQ_SIM] ? nv->out[NQ_SIM] : "", nv->ok[NQ_SIM]);
    if (!p->ok) {
        GString *m = g_string_new(NULL);
        g_string_append_printf(m, _("Could not calculate the installation: %s"), p->err ? p->err : _("see the log for details"));
        NvHint h = nv_hint(p->err);
        if (h == NH_NONFREE) g_string_append_printf(m, "\n\n%s", _("The nvidia-driver package was not found. Enable the non-free component in your APT sources, then use \"Check for updates\" and try again."));
        if (h == NH_HEADERS) g_string_append_printf(m, "\n\n%s", _("Kernel headers for the running kernel are not available in the archive. Update the system, restart into the newest kernel and try again."));
        log_append(a, nv->out[NQ_SIM] ? nv->out[NQ_SIM] : "");
        plan_free(p); nv_end(nv);
        nv_message(a, GTK_MESSAGE_ERROR, m->str); g_string_free(m, TRUE);
        return;
    }
    if (!p->inst->len && !p->remv->len) {
        plan_free(p); nv_end(nv);
        nv_message(a, GTK_MESSAGE_INFO, _("Everything needed is already installed."));
        return;
    }
    GHashTable *prot = prot_set_parse(nv->out[NQ_PROT] ? nv->out[NQ_PROT] : "");
    GHashTable *manual = name_set_parse(nv->out[NQ_MANUAL] ? nv->out[NQ_MANUAL] : "");
    plan_classify(p, prot, manual, a->prot_extra, un.release);
    g_hash_table_destroy(prot); g_hash_table_destroy(manual);
    if (p->n_prot || low_disk_space()) {             /* never negotiable: nothing protected is removed, and the build needs room */
        char *m;
        if (p->n_prot) { char *n = protected_names(p); m = g_strdup_printf(_("Installing the driver would remove protected packages: %s. Nothing was changed."), n); g_free(n); }
        else m = g_strdup(_("Not enough free disk space (less than 1 GB). Free some space before installing the driver."));
        plan_free(p); nv_end(nv);
        nv_message(a, GTK_MESSAGE_WARNING, m); g_free(m);
        return;
    }
    nv->sig = plan_signature(p); nv->no_removals = !p->remv->len;
    gboolean go = nv_confirm(a, p);
    plan_free(p);
    if (!go) { nv_end(nv); return; }
    if (secure_boot_on()) sb_check(a, nv_after_sb, nv, FALSE);     /* the key has to exist before DKMS builds the module */
    else nv_verify(nv);
}

static void nv_advance(Nv *nv);

static void on_nv_q(App *a, gboolean ok, const char *out, gpointer u) {
    NvQ *q = u; Nv *nv = q->nv; int w = q->which; g_free(q);
    busy_add(a, -1);
    g_free(nv->out[w]); nv->out[w] = g_strdup(out); nv->ok[w] = ok;
    if (--nv->pending == 0) nv_advance(nv);
}

static void nv_run(Nv *nv, int which, const char *const *argv) {
    NvQ *q = g_new0(NvQ, 1); q->nv = nv; q->which = which;
    nv->pending++;                                   /* counted before the spawn: a failed spawn answers at once */
    run_ex(nv->a, argv, on_nv_q, q, TRUE);
}

/* Three stages: what is installed; which headers metapackage exists; the simulation. */
static void nv_advance(Nv *nv) {
    if (nv->stage == 2) { nv_planned(nv); return; }
    nv->pending = 1;                                 /* released below */
    if (nv->stage == 0) {
        struct utsname un; uname(&un);
        nv->want = hdr_wanted(nv->out[NQ_KERN] ? nv->out[NQ_KERN] : "", NULL, un.release, TRUE);
        nv->stage = 1;
        if (nv->want->len) {
            GPtrArray *v = policy_argv(nv->want, NULL);
            nv_run(nv, NQ_POL, (const char *const *)v->pdata); g_ptr_array_unref(v);
        }
    } else {
        nv->stage = 2;
        GPtrArray *h = hdr_available(nv->want, nv->out[NQ_POL] ? nv->out[NQ_POL] : "");
        for (guint i = 0; i < h->len; i++) {         /* the running kernel's headers are in the list already */
            gboolean dup = FALSE;
            for (guint k = 0; k < nv->pkgs->len; k++) if (!strcmp(nv->pkgs->pdata[k], h->pdata[i])) dup = TRUE;
            if (!dup) g_ptr_array_add(nv->pkgs, g_strdup(h->pdata[i]));
        }
        g_ptr_array_unref(h);
        GPtrArray *v = g_ptr_array_new_with_free_func(g_free); nv_sim_argv(nv, v);
        nv_run(nv, NQ_SIM, (const char *const *)v->pdata);
        g_ptr_array_unref(v);
    }
    if (--nv->pending == 0) nv_advance(nv);
}

static void on_nv_install(GtkButton *b, App *a) {
    if (a->acting || a->checking || !a->has_apt || a->nv_ver) return;
    static const char *const man[] = {"apt-mark", "showmanual", NULL};
    static const char *const prot[] = {"dpkg-query", "-W", "-f=${Package}\t${Essential}\t${Priority}\t${Protected}\n", NULL};
    struct utsname un; uname(&un);
    Nv *nv = g_new0(Nv, 1); nv->a = a; nv->pkgs = nv_packages(un.release, gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(a->nv_cuda))); nv->pending = 1;   /* released below */
    a->acting = TRUE; a->fail = FALSE; upd_buttons(a);
    set_status(a, _("Calculating the NVIDIA driver installation…"));
    static const char *const kern[] = {"dpkg-query", "-W", "-f=${Package}\t${db:Status-Abbrev}\t${Version}\n",
                                       "linux-image-*", "linux-headers-*", "dkms", NULL};
    nv_run(nv, NQ_KERN, kern); nv_run(nv, NQ_MANUAL, man); nv_run(nv, NQ_PROT, prot);
    if (--nv->pending == 0) nv_advance(nv);
}

static GtkWidget *build_updates_page(App *a) {
    GtkWidget *box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 8);
    gtk_container_set_border_width(GTK_CONTAINER(box), 6);
    a->upd_sum = gtk_label_new(NULL); gtk_label_set_xalign(GTK_LABEL(a->upd_sum), 0);
    a->upd_note = gtk_label_new(NULL);
    gtk_label_set_xalign(GTK_LABEL(a->upd_note), 0); gtk_label_set_line_wrap(GTK_LABEL(a->upd_note), TRUE);
    gtk_widget_set_no_show_all(a->upd_note, TRUE);
    gtk_box_pack_start(GTK_BOX(box), a->upd_sum, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(box), a->upd_note, FALSE, FALSE, 0);

    GtkWidget *tg = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 14);
    a->chk_deb = gtk_check_button_new_with_label("Debian"); a->chk_fp = gtk_check_button_new_with_label("Flatpak");
    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(a->chk_deb), TRUE);
    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(a->chk_fp), TRUE);
    gtk_box_pack_start(GTK_BOX(tg), a->chk_deb, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(tg), a->chk_fp, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(box), tg, FALSE, FALSE, 0);

    a->ustore = gtk_list_store_new(5, G_TYPE_STRING, G_TYPE_STRING, G_TYPE_STRING, G_TYPE_STRING, G_TYPE_STRING);
    GtkWidget *t = gtk_tree_view_new_with_model(GTK_TREE_MODEL(a->ustore));
    const char *titles[] = {_("Package"), _("Change"), _("Action"), _("Source"), _("Size")};
    for (int i = 0; i < 5; i++) {
        GtkCellRenderer *r = gtk_cell_renderer_text_new();
        if (i == 0) g_object_set(r, "ellipsize", PANGO_ELLIPSIZE_END, NULL);
        gtk_tree_view_insert_column_with_attributes(GTK_TREE_VIEW(t), -1, titles[i], r, "text", i, NULL);
    }
    gtk_tree_view_column_set_expand(gtk_tree_view_get_column(GTK_TREE_VIEW(t), 0), TRUE);
    gtk_box_pack_start(GTK_BOX(box), scrolled(t, GTK_POLICY_AUTOMATIC), TRUE, TRUE, 0);

    a->nv_box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 4);       /* shown only when an NVIDIA GPU is present */
    gtk_box_pack_start(GTK_BOX(a->nv_box), gtk_separator_new(GTK_ORIENTATION_HORIZONTAL), FALSE, FALSE, 2);
    GtkWidget *nvh = gtk_label_new(NULL); char *nvm = g_markup_printf_escaped("<b>%s</b>", _("NVIDIA drivers"));
    gtk_label_set_markup(GTK_LABEL(nvh), nvm); g_free(nvm); gtk_label_set_xalign(GTK_LABEL(nvh), 0);
    a->nv_lbl = gtk_label_new(NULL);
    gtk_label_set_xalign(GTK_LABEL(a->nv_lbl), 0); gtk_label_set_line_wrap(GTK_LABEL(a->nv_lbl), TRUE);
    a->nv_btn = gtk_button_new_with_label(_("Install NVIDIA driver…"));
    gtk_widget_set_halign(a->nv_btn, GTK_ALIGN_START);
    a->nv_sb_btn = gtk_button_new_with_label(_("Secure Boot key…"));
    GtkWidget *nvrow = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 6);
    gtk_box_pack_start(GTK_BOX(nvrow), a->nv_btn, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(nvrow), a->nv_sb_btn, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(a->nv_box), nvh, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(a->nv_box), a->nv_lbl, FALSE, FALSE, 0);
    a->nv_cuda = gtk_check_button_new_with_label(_("Also install the CUDA toolkit (optional, several GB)"));
    /* the long explanation stays one click away, in a popover, so it does not take room from the update list */
    GtkWidget *cinfo = gtk_label_new(_("CUDA toolkit (nvidia-cuda-toolkit): the nvcc compiler and the development libraries for programs that compute on the GPU. You need it to write CUDA code or to build software with CUDA support from source (for example llama.cpp, or extensions for PyTorch and TensorFlow). You do not need it to run such programs, to play, to watch videos or to encode with NVENC: the driver already brings what they use (libcuda1, NVENC, NVDEC, VDPAU). The download is several GB."));
    gtk_label_set_xalign(GTK_LABEL(cinfo), 0); gtk_label_set_line_wrap(GTK_LABEL(cinfo), TRUE); gtk_label_set_max_width_chars(GTK_LABEL(cinfo), 52);
    g_object_set(cinfo, "margin", 12, NULL);
    GtkWidget *chelp = gtk_menu_button_new();
    gtk_button_set_image(GTK_BUTTON(chelp), gtk_image_new_from_icon_name("dialog-information-symbolic", GTK_ICON_SIZE_BUTTON));
    gtk_button_set_relief(GTK_BUTTON(chelp), GTK_RELIEF_NONE);
    gtk_widget_set_tooltip_text(chelp, _("What is the CUDA toolkit?"));
    atk_object_set_name(gtk_widget_get_accessible(chelp), _("What is the CUDA toolkit?"));
    GtkWidget *pop = gtk_popover_new(chelp);
    gtk_container_add(GTK_CONTAINER(pop), cinfo); gtk_widget_show(cinfo);
    gtk_menu_button_set_popover(GTK_MENU_BUTTON(chelp), pop);
    a->nv_cuda_row = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 4);
    gtk_box_pack_start(GTK_BOX(a->nv_cuda_row), a->nv_cuda, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(a->nv_cuda_row), chelp, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(a->nv_box), a->nv_cuda_row, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(a->nv_box), nvrow, FALSE, FALSE, 0);
    gtk_widget_show_all(a->nv_box); gtk_widget_set_no_show_all(a->nv_box, TRUE); gtk_widget_hide(a->nv_box);
    gtk_box_pack_start(GTK_BOX(box), a->nv_box, FALSE, FALSE, 0);
    g_signal_connect(a->nv_btn, "clicked", G_CALLBACK(on_nv_install), a);
    g_signal_connect(a->nv_sb_btn, "clicked", G_CALLBACK(on_nv_sb), a);

    GtkWidget *row = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 6);
    a->upd_chk_btn = gtk_button_new_with_label(_("Check for updates"));
    gtk_widget_set_tooltip_text(a->upd_chk_btn, _("Refreshes the package lists (asks for your password) and looks for updates."));
    a->upd_btn = gtk_button_new_with_label(_("Update"));
    gtk_widget_set_size_request(a->upd_btn, 110, -1);
    gtk_box_pack_start(GTK_BOX(row), a->upd_chk_btn, FALSE, FALSE, 0);
    gtk_box_pack_end(GTK_BOX(row), a->upd_btn, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(box), row, FALSE, FALSE, 0);

    g_signal_connect(a->chk_deb, "toggled", G_CALLBACK(on_upd_toggle), a);
    g_signal_connect(a->chk_fp, "toggled", G_CALLBACK(on_upd_toggle), a);
    g_signal_connect(a->upd_chk_btn, "clicked", G_CALLBACK(on_upd_check), a);
    g_signal_connect(a->upd_btn, "clicked", G_CALLBACK(on_upd_apply), a);
    return box;
}

/* ---------- search and navigation ---------- */
static void on_extra(App *a, gboolean ok, const char *out, gpointer u) {
    busy_add(a, -1);
    if (GPOINTER_TO_UINT(u) != a->gen) return;      /* superseded by a newer search */
    char **l = g_strsplit(out, "\n", -1); int n = 0;
    for (int i = 0; l[i] && n < 100; i++) {
        char *sep = strstr(l[i], " - ");
        if (!sep || (*sep = 0, g_hash_table_contains(a->apt_ids, l[i]))) continue;
        Entry *e = g_new0(Entry, 1);
        e->name = g_strdup(l[i]); e->id = g_strdup(l[i]); e->desc = g_strdup(sep + 3);
        e->icon = g_strdup(l[i]); e->src = SRC_APT;
        e->cats = 1u << CAT_UTIL;
        g_ptr_array_add(a->extra, e); n++;
    }
    g_strfreev(l);
    if (n) rebuild(a);
}

/* apt-cache search takes regular expressions (one per word, all must match) and treats a leading "-" as an
   option, so every word is escaped first. */
static void search_extra(App *a, const char *q) {
    GPtrArray *v = g_ptr_array_new_with_free_func(g_free);
    g_ptr_array_add(v, g_strdup("apt-cache")); g_ptr_array_add(v, g_strdup("search"));
    char **w = g_strsplit_set(q, " \t", -1); guint words = 0;
    for (int i = 0; w[i]; i++) {
        if (!*w[i]) continue;
        char *esc = g_regex_escape_string(w[i], -1);
        g_ptr_array_add(v, *esc == '-' ? g_strdup_printf("[-]%s", esc + 1) : g_strdup(esc));
        g_free(esc); words++;
    }
    g_strfreev(w);
    if (words) {
        g_ptr_array_add(v, NULL);
        run(a, (const char *const *)v->pdata, on_extra, GUINT_TO_POINTER(a->gen));   /* argv is copied at spawn */
    }
    g_ptr_array_unref(v);
}

static void on_search(GtkWidget *w, App *a) {
    const char *q = gtk_entry_get_text(GTK_ENTRY(a->entry));
    if (a->cat == CAT_UPD || a->cat == CAT_SET) {   /* searching only makes sense on the app list: go back to it */
        GtkTreePath *p0 = gtk_tree_path_new_first();
        gtk_tree_selection_select_path(gtk_tree_view_get_selection(GTK_TREE_VIEW(a->cats_tree)), p0);
        gtk_tree_path_free(p0);                     /* on_cat() switches the page and rebuilds the list */
    }
    a->gen++;
    gtk_list_store_clear(a->store);                 /* extra entries are about to be freed */
    g_ptr_array_set_size(a->extra, 0);
    rebuild(a);
    if (g_utf8_strlen(q, -1) >= 3 && gtk_combo_box_get_active(GTK_COMBO_BOX(a->combo)) != 1 + SRC_FLATPAK)
        search_extra(a, q);                         /* also non-graphical packages */
}

static void on_sel(GtkTreeSelection *s, App *a) { a->fail = FALSE; refresh_btn(a); }

static void on_cat(GtkTreeSelection *s, App *a) {   /* shared by the category list and the bottom list */
    GtkTreeModel *m; GtkTreeIter it; int id;
    if (!gtk_tree_selection_get_selected(s, &m, &it)) return;   /* also what the "unselect the other list" below triggers */
    gtk_tree_model_get(m, &it, 2, &id, -1);
    a->cat = id;
    GtkWidget *other = gtk_tree_selection_get_tree_view(s) == GTK_TREE_VIEW(a->cats_tree) ? a->side_tree : a->cats_tree;
    gtk_tree_selection_unselect_all(gtk_tree_view_get_selection(GTK_TREE_VIEW(other)));   /* only one entry is selected overall */
    gboolean apps = id != CAT_UPD && id != CAT_SET;
    gtk_stack_set_visible_child_name(GTK_STACK(a->stack), id == CAT_UPD ? "updates" : id == CAT_SET ? "settings" : "apps");
    gtk_widget_set_visible(a->btn, apps);           /* Install/Remove belongs to the app list */
    if (id == CAT_UPD) upd_render(a);
    else if (id == CAT_SET) set_status(a, "");
    else rebuild(a);
}

/* closing mid-operation would close the pipes of apt/dpkg, which could interrupt them half way */
static gboolean on_delete(GtkWidget *w, GdkEvent *ev, App *a) {
    if (!a->acting) return FALSE;
    GtkWidget *d = gtk_message_dialog_new(GTK_WINDOW(w), GTK_DIALOG_MODAL, GTK_MESSAGE_INFO, GTK_BUTTONS_CLOSE, "%s",
        _("An operation is still running. Wait for it to finish before closing."));
    gtk_dialog_run(GTK_DIALOG(d)); gtk_widget_destroy(d);
    return TRUE;
}

/* ---------- UI ---------- */
static char *themed_icon(const char *sym) {   /* symbolic icon, or the regular one if the theme lacks it */
    char *s = g_strdup(sym), *p = strstr(s, "-symbolic");
    if (gtk_icon_theme_has_icon(gtk_icon_theme_get_default(), sym) || !p) return s;
    *p = 0; return s;
}

static void add_col(App *a, GtkCellRenderer *r, int kind, gboolean expand) {
    Cell *c = g_new(Cell, 1); c->a = a; c->kind = kind;
    GtkTreeViewColumn *col = gtk_tree_view_column_new();
    gtk_tree_view_column_pack_start(col, r, TRUE);
    gtk_tree_view_column_set_cell_data_func(col, r, cell_func, c, NULL);
    gtk_tree_view_column_set_expand(col, expand);
    gtk_tree_view_append_column(GTK_TREE_VIEW(a->tree), col);
}

static GtkWidget *scrolled(GtkWidget *child, GtkPolicyType h) {
    GtkWidget *sw = gtk_scrolled_window_new(NULL, NULL);
    gtk_scrolled_window_set_shadow_type(GTK_SCROLLED_WINDOW(sw), GTK_SHADOW_IN);
    gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(sw), h, GTK_POLICY_AUTOMATIC);
    gtk_container_add(GTK_CONTAINER(sw), child);
    return sw;
}

static GtkWidget *cat_tree(GtkListStore *st) {      /* icon, name, id */
    GtkWidget *t = gtk_tree_view_new_with_model(GTK_TREE_MODEL(st));
    gtk_tree_view_set_headers_visible(GTK_TREE_VIEW(t), FALSE);
    GtkTreeViewColumn *c = gtk_tree_view_column_new();
    GtkCellRenderer *ri = gtk_cell_renderer_pixbuf_new(), *rt = gtk_cell_renderer_text_new();
    g_object_set(ri, "xpad", 6, "ypad", 6, NULL);
    gtk_tree_view_column_pack_start(c, ri, FALSE); gtk_tree_view_column_pack_start(c, rt, TRUE);
    gtk_tree_view_column_add_attribute(c, ri, "icon-name", 0);
    gtk_tree_view_column_add_attribute(c, rt, "text", 1);
    gtk_tree_view_append_column(GTK_TREE_VIEW(t), c);
    return t;
}

static void cat_row(GtkListStore *st, int id, const char *name, const char *icon) {
    char *ic = themed_icon(icon);
    gtk_list_store_insert_with_values(st, NULL, -1, 0, ic, 1, name, 2, id, -1); g_free(ic);
}

/* Top: the app categories.  Bottom, always visible: Installed, Updates and Settings. */
static GtkWidget *build_sidebar(App *a) {
    GtkListStore *st = gtk_list_store_new(3, G_TYPE_STRING, G_TYPE_STRING, G_TYPE_INT);
    cat_row(st, CAT_ALL, _(CAT_NAME[CAT_ALL]), CAT_ICON[CAT_ALL]);
    for (int i = CAT_NET; i < N_CATS; i++) cat_row(st, i, _(CAT_NAME[i]), CAT_ICON[i]);
    a->side = gtk_list_store_new(3, G_TYPE_STRING, G_TYPE_STRING, G_TYPE_INT);
    cat_row(a->side, CAT_INST, _(CAT_NAME[CAT_INST]), CAT_ICON[CAT_INST]);
    cat_row(a->side, CAT_UPD, _(CAT_NAME[CAT_UPD]), CAT_ICON[CAT_UPD]);       /* row 1: see side_label() */
    cat_row(a->side, CAT_SET, _("Settings"), "emblem-system-symbolic");
    a->cats_tree = cat_tree(st); a->side_tree = cat_tree(a->side);
    GtkWidget *box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
    gtk_box_pack_start(GTK_BOX(box), scrolled(a->cats_tree, GTK_POLICY_NEVER), TRUE, TRUE, 0);
    gtk_box_pack_start(GTK_BOX(box), gtk_separator_new(GTK_ORIENTATION_HORIZONTAL), FALSE, FALSE, 2);
    gtk_box_pack_start(GTK_BOX(box), a->side_tree, FALSE, FALSE, 0);
    gtk_widget_set_size_request(box, 190, -1);
    return box;
}

static GtkWidget *build_menu_button(void) {
    GMenu *m = g_menu_new();
    g_menu_append(m, _("Refresh catalogs and package lists"), "win.refresh");
    g_menu_append(m, _("About"), "win.about");
    GtkWidget *b = gtk_menu_button_new();
    gtk_menu_button_set_menu_model(GTK_MENU_BUTTON(b), G_MENU_MODEL(m));
    char *ic = themed_icon("view-more-symbolic");
    gtk_button_set_image(GTK_BUTTON(b), gtk_image_new_from_icon_name(ic, GTK_ICON_SIZE_BUTTON)); g_free(ic);
    return b;
}

/* ---------- configuration, first-run setup and settings window ---------- */
static char *config_path(void) { return g_build_filename(g_get_user_config_dir(), "xfce-store", "config.ini", NULL); }

static char *config_language(void) {   /* read before the UI exists; NULL means automatic */
    GKeyFile *kf = g_key_file_new(); char *p = config_path();
    g_key_file_load_from_file(kf, p, G_KEY_FILE_NONE, NULL);
    char *l = g_key_file_get_string(kf, "general", "language", NULL);
    g_key_file_free(kf); g_free(p); return l;
}

static void config_load(App *a) {
    GKeyFile *kf = g_key_file_new(); char *p = config_path();
    g_key_file_load_from_file(kf, p, G_KEY_FILE_NONE, NULL);
    a->setup_done = g_key_file_get_boolean(kf, "general", "setup_done", NULL);
    a->show_log = g_key_file_get_boolean(kf, "general", "show_log", NULL);
    g_free(a->lang); a->lang = g_key_file_get_string(kf, "general", "language", NULL);
    if (!a->lang) a->lang = g_strdup("auto");
    a->never_remove = g_key_file_get_boolean(kf, "updates", "never_remove", NULL);
    g_strfreev(a->prot_extra);                      /* extra glob patterns that must never be removed, e.g. "my-pkg-*" */
    a->prot_extra = g_key_file_get_string_list(kf, "updates", "protected", NULL, NULL);
    g_key_file_free(kf); g_free(p);
}

static void config_save(App *a) {
    GKeyFile *kf = g_key_file_new(); char *p = config_path(), *dir = g_path_get_dirname(p);
    g_key_file_set_boolean(kf, "general", "setup_done", a->setup_done);
    g_key_file_set_boolean(kf, "general", "show_log", a->show_log);
    g_key_file_set_string(kf, "general", "language", a->lang);
    g_key_file_set_boolean(kf, "updates", "never_remove", a->never_remove);
    if (a->prot_extra && *a->prot_extra)            /* written back so that saving never drops the user's patterns */
        g_key_file_set_string_list(kf, "updates", "protected", (const char *const *)a->prot_extra, g_strv_length(a->prot_extra));
    g_mkdir_with_parents(dir, 0755); g_key_file_save_to_file(kf, p, NULL);
    g_free(dir); g_free(p); g_key_file_free(kf);
}

static void start(App *a) {
    nv_init(a);
    refresh_installed(a);
    load_catalog(a, SRC_APT);
    if (a->has_fp) query_remotes(a);                /* its answer starts the first update check */
    else {
        log_append(a, _("flatpak not found (sudo apt install flatpak): only Debian will be available."));
        start_check(a);
    }
}

/* Only "Continue" applies the choices. Closing the window with the "X" changes nothing and the
   question is asked again the next time the store starts. */
static void on_setup_response(GtkDialog *d, int resp, App *a) {
    GtkToggleButton *flat = g_object_get_data(G_OBJECT(d), "flat"), *log = g_object_get_data(G_OBJECT(d), "log");
    gboolean ok = resp == GTK_RESPONSE_OK;
    gboolean want_fp = ok && a->has_fp && !a->flathub_on && gtk_toggle_button_get_active(flat);
    if (ok) { a->show_log = gtk_toggle_button_get_active(log); a->setup_done = TRUE; }
    gtk_widget_destroy(GTK_WIDGET(d));
    if (!ok) return;
    gtk_widget_set_visible(a->exp, a->show_log);
    config_save(a);
    if (want_fp) add_remote(a, "flathub", FLATHUB_URL);
}

static void show_setup(App *a) {
    if (a->setup_asked) return;                     /* at most once per run, even if remotes are queried again */
    a->setup_asked = TRUE;
    GtkWidget *d = gtk_dialog_new_with_buttons(_("Initial setup"), GTK_WINDOW(a->win),
        GTK_DIALOG_MODAL | GTK_DIALOG_DESTROY_WITH_PARENT, _("Continue"), GTK_RESPONSE_OK, NULL);
    GtkWidget *box = gtk_dialog_get_content_area(GTK_DIALOG(d));
    gtk_container_set_border_width(GTK_CONTAINER(d), 12); gtk_box_set_spacing(GTK_BOX(box), 10);
    GtkWidget *intro = gtk_label_new(_("Welcome! Choose how the store should start. You can change this later in Settings."));
    gtk_label_set_line_wrap(GTK_LABEL(intro), TRUE); gtk_label_set_max_width_chars(GTK_LABEL(intro), 44);
    gtk_label_set_xalign(GTK_LABEL(intro), 0);
    gtk_box_pack_start(GTK_BOX(box), intro, FALSE, FALSE, 0);
    GtkWidget *flat = gtk_check_button_new_with_label(_("Enable Flathub (recommended)"));
    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(flat), a->has_fp);
    gtk_widget_set_sensitive(flat, a->has_fp && !a->flathub_on);
    gtk_box_pack_start(GTK_BOX(box), flat, FALSE, FALSE, 0);
    if (!a->has_fp || a->flathub_on)
        gtk_box_pack_start(GTK_BOX(box), gtk_label_new(a->has_fp ? _("Flathub is already enabled.") : _("flatpak is not installed.")), FALSE, FALSE, 0);
    GtkWidget *log = gtk_check_button_new_with_label(_("Show log area on the main screen"));
    gtk_box_pack_start(GTK_BOX(box), log, FALSE, FALSE, 0);
    g_object_set_data(G_OBJECT(d), "flat", flat); g_object_set_data(G_OBJECT(d), "log", log);
    g_signal_connect(d, "response", G_CALLBACK(on_setup_response), a);
    gtk_widget_show_all(d);
}

static void prefs_refresh(App *a) {
    if (!a->prefs) return;
    gtk_label_set_text(GTK_LABEL(a->pf_status), a->flathub_on ? _("Flathub is enabled.") : _("Flathub is not enabled."));
    gtk_widget_set_visible(a->pf_btn, !a->flathub_on);
}

static void on_enable_flathub(GtkButton *b, App *a) { add_remote(a, "flathub", FLATHUB_URL); }

static void on_add_remote(GtkButton *b, App *a) {
    const char *n = gtk_entry_get_text(GTK_ENTRY(a->pf_name)), *u = gtk_entry_get_text(GTK_ENTRY(a->pf_url));
    if (*n && *u) add_remote(a, n, u);
}

static void on_del_remote(GtkButton *b, App *a) {
    GtkTreeModel *m; GtkTreeIter it; char *n, *sc;
    if (!gtk_tree_selection_get_selected(gtk_tree_view_get_selection(GTK_TREE_VIEW(a->pf_list)), &m, &it)) return;
    gtk_tree_model_get(m, &it, 0, &n, 3, &sc, -1);
    const char *v[] = {"flatpak", "remote-delete", !strcmp(sc, "user") ? "--user" : "--system", n, NULL};
    run(a, v, on_remote_changed, NULL); g_free(n); g_free(sc);
}

static void on_lang_changed(GtkComboBox *c, App *a) {
    g_free(a->lang); a->lang = g_strdup(gtk_combo_box_get_active_id(c));
    gtk_label_set_text(GTK_LABEL(g_object_get_data(G_OBJECT(c), "note")), _("Restart the store to apply the language."));
    config_save(a);
}

static void on_log_toggle(GtkToggleButton *t, App *a) {
    a->show_log = gtk_toggle_button_get_active(t);
    gtk_widget_set_visible(a->exp, a->show_log);
    config_save(a);
}

static void on_never_toggle(GtkToggleButton *t, App *a) {
    a->never_remove = gtk_toggle_button_get_active(t);
    config_save(a);
    start_check(a);                                 /* the plan to apply depends on this switch */
}

static GtkWidget *heading(const char *t) {
    GtkWidget *l = gtk_label_new(NULL); char *m = g_markup_printf_escaped("<b>%s</b>", t);
    gtk_label_set_markup(GTK_LABEL(l), m); gtk_label_set_xalign(GTK_LABEL(l), 0); g_free(m);
    return l;
}

static void act_settings(GSimpleAction *s, GVariant *p, gpointer d) {   /* Ctrl+, : select "Settings" in the sidebar */
    App *a = d;
    GtkTreePath *p2 = gtk_tree_path_new_from_indices(2, -1);
    gtk_tree_selection_select_path(gtk_tree_view_get_selection(GTK_TREE_VIEW(a->side_tree)), p2);
    gtk_tree_path_free(p2);
}

static GtkWidget *build_settings_page(App *a) {
    GtkWidget *box = a->prefs = gtk_box_new(GTK_ORIENTATION_VERTICAL, 8);
    gtk_container_set_border_width(GTK_CONTAINER(box), 12);

    GtkWidget *fp = gtk_box_new(GTK_ORIENTATION_VERTICAL, 8);        /* Flatpak section */
    gtk_widget_set_sensitive(fp, a->has_fp);
    if (!a->has_fp) gtk_box_pack_start(GTK_BOX(fp), gtk_label_new(_("flatpak is not installed.")), FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(fp), heading("Flathub"), FALSE, FALSE, 0);
    GtkWidget *row = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8);
    a->pf_status = gtk_label_new(NULL); gtk_label_set_xalign(GTK_LABEL(a->pf_status), 0);
    a->pf_btn = gtk_button_new_with_label(_("Enable Flathub")); gtk_widget_set_no_show_all(a->pf_btn, TRUE);
    gtk_box_pack_start(GTK_BOX(row), a->pf_status, TRUE, TRUE, 0);
    gtk_box_pack_start(GTK_BOX(row), a->pf_btn, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(fp), row, FALSE, FALSE, 0);

    gtk_box_pack_start(GTK_BOX(fp), heading(_("Flatpak repositories")), FALSE, FALSE, 0);
    a->pf_list = gtk_tree_view_new_with_model(GTK_TREE_MODEL(a->rstore));
    gtk_tree_view_insert_column_with_attributes(GTK_TREE_VIEW(a->pf_list), -1, _("Name"), gtk_cell_renderer_text_new(), "text", 0, NULL);
    gtk_tree_view_insert_column_with_attributes(GTK_TREE_VIEW(a->pf_list), -1, "URL", gtk_cell_renderer_text_new(), "text", 1, NULL);
    gtk_tree_view_insert_column_with_attributes(GTK_TREE_VIEW(a->pf_list), -1, _("Type"), gtk_cell_renderer_text_new(), "text", 4, NULL);
    GtkWidget *rsw = scrolled(a->pf_list, GTK_POLICY_AUTOMATIC);
    gtk_widget_set_size_request(rsw, -1, 130);
    gtk_box_pack_start(GTK_BOX(fp), rsw, TRUE, TRUE, 0);
    GtkWidget *del = gtk_button_new_with_label(_("Remove selected"));
    gtk_widget_set_halign(del, GTK_ALIGN_END);
    gtk_box_pack_start(GTK_BOX(fp), del, FALSE, FALSE, 0);
    GtkWidget *add = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 6), *addb = gtk_button_new_with_label(_("Add"));
    a->pf_name = gtk_entry_new(); gtk_entry_set_placeholder_text(GTK_ENTRY(a->pf_name), _("Repository name"));
    a->pf_url = gtk_entry_new(); gtk_entry_set_placeholder_text(GTK_ENTRY(a->pf_url), _("Repository URL (.flatpakrepo)"));
    gtk_box_pack_start(GTK_BOX(add), a->pf_name, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(add), a->pf_url, TRUE, TRUE, 0);
    gtk_box_pack_start(GTK_BOX(add), addb, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(fp), add, FALSE, FALSE, 0);
    a->pf_msg = gtk_label_new(NULL); gtk_label_set_xalign(GTK_LABEL(a->pf_msg), 0);
    gtk_label_set_line_wrap(GTK_LABEL(a->pf_msg), TRUE);
    gtk_box_pack_start(GTK_BOX(fp), a->pf_msg, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(box), fp, TRUE, TRUE, 0);

    gtk_box_pack_start(GTK_BOX(box), heading("Interface"), FALSE, FALSE, 0);
    GtkWidget *lg = gtk_check_button_new_with_label(_("Show log area on the main screen"));
    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(lg), a->show_log);
    gtk_box_pack_start(GTK_BOX(box), lg, FALSE, FALSE, 0);
    GtkWidget *lrow = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8), *lc = gtk_combo_box_text_new(), *note = gtk_label_new(NULL);
    gtk_label_set_xalign(GTK_LABEL(note), 0);
    gtk_box_pack_start(GTK_BOX(lrow), gtk_label_new(_("Language")), FALSE, FALSE, 0);
    gtk_combo_box_text_append(GTK_COMBO_BOX_TEXT(lc), "auto", _("Automatic (system)"));
    gtk_combo_box_text_append(GTK_COMBO_BOX_TEXT(lc), "en", "English");
    gtk_combo_box_text_append(GTK_COMBO_BOX_TEXT(lc), "pt", "Português (Brasil)");
    gtk_combo_box_set_active_id(GTK_COMBO_BOX(lc), a->lang);
    g_object_set_data(G_OBJECT(lc), "note", note);
    g_signal_connect(lc, "changed", G_CALLBACK(on_lang_changed), a);
    gtk_box_pack_start(GTK_BOX(lrow), lc, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(box), lrow, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(box), note, FALSE, FALSE, 0);

    gtk_box_pack_start(GTK_BOX(box), heading(_(CAT_NAME[CAT_UPD])), FALSE, FALSE, 0);
    GtkWidget *nr = gtk_check_button_new_with_label(_("Never remove packages when updating (safe mode)"));
    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(nr), a->never_remove);
    gtk_widget_set_sensitive(nr, a->has_apt);
    g_signal_connect(nr, "toggled", G_CALLBACK(on_never_toggle), a);
    gtk_box_pack_start(GTK_BOX(box), nr, FALSE, FALSE, 0);

    g_signal_connect(a->pf_btn, "clicked", G_CALLBACK(on_enable_flathub), a);
    g_signal_connect(addb, "clicked", G_CALLBACK(on_add_remote), a);
    g_signal_connect(del, "clicked", G_CALLBACK(on_del_remote), a);
    g_signal_connect(lg, "toggled", G_CALLBACK(on_log_toggle), a);
    prefs_refresh(a);
    return scrolled(box, GTK_POLICY_NEVER);
}

static void activate(GtkApplication *gapp, gpointer d) {
    static const GActionEntry acts[] = {{"refresh", act_refresh},
                                        {"search", act_search}, {"about", act_about}, {"settings", act_settings}};
    GtkWindow *existing = gtk_application_get_active_window(gapp);   /* a second launch only raises the window */
    if (existing) { gtk_window_present(existing); return; }

    App *a = g_new0(App, 1);
    a->has_fp = have("flatpak");
    a->has_apt = have("apt-get");
    config_load(a);                                 /* the Settings page reads these values when it is built */
    a->fp_upd = g_ptr_array_new_with_free_func(fpupd_free);
    a->all = g_ptr_array_new();
    a->rstore = gtk_list_store_new(5, G_TYPE_STRING, G_TYPE_STRING, G_TYPE_BOOLEAN, G_TYPE_STRING, G_TYPE_STRING);
    a->extra = g_ptr_array_new_with_free_func(entry_free);
    a->apt_ids = g_hash_table_new_full(g_str_hash, g_str_equal, g_free, NULL);
    a->icons = g_hash_table_new_full(g_str_hash, g_str_equal, g_free, g_object_unref);
    for (int i = 0; i < N_SRC; i++) {
        a->catalog[i] = g_ptr_array_new_with_free_func(entry_free);
        a->inst[i] = g_hash_table_new_full(g_str_hash, g_str_equal, g_free, g_free);
    }

    a->win = gtk_application_window_new(gapp);
    gtk_window_set_title(GTK_WINDOW(a->win), _("Software Store"));
    gtk_window_set_default_size(GTK_WINDOW(a->win), 1000, 650);
    gtk_window_set_icon_name(GTK_WINDOW(a->win), "system-software-install");
    g_action_map_add_action_entries(G_ACTION_MAP(a->win), acts, G_N_ELEMENTS(acts), a);
    gtk_application_set_accels_for_action(gapp, "win.refresh", (const char *[]){"F5", NULL});
    gtk_application_set_accels_for_action(gapp, "win.search", (const char *[]){"<Control>f", NULL});
    gtk_application_set_accels_for_action(gapp, "win.settings", (const char *[]){"<Control>comma", NULL});

    GtkWidget *vb = gtk_box_new(GTK_ORIENTATION_VERTICAL, 6);
    gtk_container_set_border_width(GTK_CONTAINER(vb), 6);
    gtk_container_add(GTK_CONTAINER(a->win), vb);

    GtkWidget *top = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 6);
    a->entry = gtk_search_entry_new();
    gtk_entry_set_placeholder_text(GTK_ENTRY(a->entry), _("Search apps…"));
    a->combo = gtk_combo_box_text_new();
    for (const char *s[] = {_("All sources"), SRC_NAME[0], SRC_NAME[1]}, **p = s; p < s + 3; p++)
        gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(a->combo), *p);
    gtk_combo_box_set_active(GTK_COMBO_BOX(a->combo), 0);
    gtk_box_pack_start(GTK_BOX(top), a->entry, TRUE, TRUE, 0);
    gtk_box_pack_start(GTK_BOX(top), a->combo, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(top), build_menu_button(), FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(vb), top, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(vb), build_reboot_bar(a), FALSE, FALSE, 0);   /* restart warning, on every page */

    GtkWidget *side = build_sidebar(a);
    a->store = gtk_list_store_new(1, G_TYPE_POINTER);
    a->tree = gtk_tree_view_new_with_model(GTK_TREE_MODEL(a->store));
    gtk_tree_view_set_headers_visible(GTK_TREE_VIEW(a->tree), FALSE);
    GtkCellRenderer *ri = gtk_cell_renderer_pixbuf_new(), *rt = gtk_cell_renderer_text_new(),
                    *rs = gtk_cell_renderer_text_new(), *rst = gtk_cell_renderer_text_new();
    g_object_set(ri, "xpad", 8, "ypad", 5, NULL);
    g_object_set(rt, "ellipsize", PANGO_ELLIPSIZE_END, NULL);
    g_object_set(rs, "sensitive", FALSE, "xpad", 8, NULL);      /* dimmed with the theme */
    g_object_set(rst, "xpad", 8, NULL);
    add_col(a, ri, K_ICON, FALSE); add_col(a, rt, K_TEXT, TRUE);
    add_col(a, rs, K_SRC, FALSE); add_col(a, rst, K_STATUS, FALSE);

    GtkWidget *pn = gtk_paned_new(GTK_ORIENTATION_HORIZONTAL);
    gtk_paned_pack1(GTK_PANED(pn), side, FALSE, FALSE);
    a->stack = gtk_stack_new();                     /* "apps": the list; "updates": the Updates page */
    gtk_stack_add_named(GTK_STACK(a->stack), scrolled(a->tree, GTK_POLICY_AUTOMATIC), "apps");
    gtk_stack_add_named(GTK_STACK(a->stack), build_updates_page(a), "updates");
    gtk_stack_add_named(GTK_STACK(a->stack), build_settings_page(a), "settings");
    gtk_paned_pack2(GTK_PANED(pn), a->stack, TRUE, FALSE);
    gtk_box_pack_start(GTK_BOX(vb), pn, TRUE, TRUE, 0);

    GtkWidget *bot = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8);
    a->info = gtk_label_new(_("Loading catalogs…"));
    gtk_label_set_xalign(GTK_LABEL(a->info), 0);
    gtk_label_set_ellipsize(GTK_LABEL(a->info), PANGO_ELLIPSIZE_END);
    a->prog = gtk_progress_bar_new();
    gtk_widget_set_size_request(a->prog, 140, -1);
    gtk_widget_set_valign(a->prog, GTK_ALIGN_CENTER);
    gtk_widget_set_no_show_all(a->prog, TRUE);
    a->btn = gtk_button_new_with_label(_("Install"));
    gtk_widget_set_size_request(a->btn, 110, -1);
    gtk_widget_set_sensitive(a->btn, FALSE);
    gtk_box_pack_start(GTK_BOX(bot), a->info, TRUE, TRUE, 0);
    gtk_box_pack_start(GTK_BOX(bot), a->prog, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(bot), a->btn, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(vb), bot, FALSE, FALSE, 0);

    a->exp = gtk_expander_new(_("Details (log)"));
    a->log = gtk_text_view_new();
    gtk_text_view_set_editable(GTK_TEXT_VIEW(a->log), FALSE);
    gtk_text_view_set_monospace(GTK_TEXT_VIEW(a->log), TRUE);
    GtkWidget *lsw = scrolled(a->log, GTK_POLICY_AUTOMATIC);
    gtk_widget_set_size_request(lsw, -1, 110);
    gtk_container_add(GTK_CONTAINER(a->exp), lsw);
    gtk_box_pack_start(GTK_BOX(vb), a->exp, FALSE, FALSE, 0);

    GtkWidget *cats = a->cats_tree;
    g_signal_connect(a->entry, "search-changed", G_CALLBACK(on_search), a);
    g_signal_connect(a->combo, "changed", G_CALLBACK(on_search), a);
    g_signal_connect(a->btn, "clicked", G_CALLBACK(on_btn), a);
    g_signal_connect(a->win, "delete-event", G_CALLBACK(on_delete), a);
    g_signal_connect(gtk_tree_view_get_selection(GTK_TREE_VIEW(a->tree)), "changed", G_CALLBACK(on_sel), a);
    g_signal_connect(gtk_tree_view_get_selection(GTK_TREE_VIEW(cats)), "changed", G_CALLBACK(on_cat), a);
    g_signal_connect(gtk_tree_view_get_selection(GTK_TREE_VIEW(a->side_tree)), "changed", G_CALLBACK(on_cat), a);
    gtk_widget_show_all(a->win);
    gtk_widget_hide(a->prog);
    gtk_widget_grab_focus(a->entry);
    GtkTreePath *p0 = gtk_tree_path_new_first();
    gtk_tree_selection_select_path(gtk_tree_view_get_selection(GTK_TREE_VIEW(cats)), p0); gtk_tree_path_free(p0);

    gtk_widget_set_visible(a->exp, a->show_log);
    start(a);
    if (!a->setup_done && !a->has_fp) show_setup(a);   /* with flatpak, on_remotes opens it */
}

/* ---------- opening .deb files ----------
   "xfce-store file.deb" (or "Open with" in the file manager) shows a small window, without the rest of the store:
   the essentials of the package and one button, Install or Update.  Dependencies are resolved by apt itself
   (apt-get install /path/file.deb pulls them from the repositories).  The safety steps are those of the updates:
   a simulation first, protected packages are never removed, the simulation is repeated and compared right before
   installing, and apt runs without questions.  Downgrades are not offered. */
typedef struct DebWin DebWin;
typedef void (*DwFn)(DebWin *dw, gboolean ok, const char *out, gpointer ud);
struct DebWin {
    GtkWidget *win, *name_l, *ver_l, *desc_l, *meta_l, *plan_l, *warn_l, *prog, *status, *btn, *close, *exp, *log;
    char *path, *inst_ver, *sig, *native, *foreign, *notice;
    DebInfo *info; DebMode mode;
    char *out[4]; gboolean ok[4];                    /* answers of the batch of queries that is running */
    void (*batch_done)(DebWin *);
    int refs, pending; guint pulse;
    gboolean dead, installing, no_removals;
};
typedef struct { DebWin *dw; DwFn fn; gpointer ud; GSubprocess *p; } DwJob;

static void dw_unref(DebWin *dw) {
    if (--dw->refs > 0) return;
    for (int i = 0; i < 4; i++) g_free(dw->out[i]);
    g_free(dw->path); g_free(dw->inst_ver); g_free(dw->sig); g_free(dw->native); g_free(dw->foreign); g_free(dw->notice);
    deb_info_free(dw->info); g_free(dw);
}

static void dw_job_done(GObject *o, GAsyncResult *r, gpointer d) {
    DwJob *j = d; char *out = NULL;
    g_subprocess_communicate_utf8_finish(G_SUBPROCESS(o), r, &out, NULL, NULL);
    if (!j->dw->dead) j->fn(j->dw, g_subprocess_get_successful(j->p), out ? out : "", j->ud);
    g_free(out); g_object_unref(j->p);
    DebWin *dw = j->dw; g_free(j); dw_unref(dw);
}

/* Each running command holds a reference, so closing the window never leaves a callback with a dead pointer. */
static void dw_run(DebWin *dw, const char *const *argv, gboolean c_locale, DwFn fn, gpointer ud) {
    GError *e = NULL;
    GSubprocessLauncher *l = g_subprocess_launcher_new(G_SUBPROCESS_FLAGS_STDIN_PIPE |
                                                       G_SUBPROCESS_FLAGS_STDOUT_PIPE | G_SUBPROCESS_FLAGS_STDERR_MERGE);
    if (c_locale) g_subprocess_launcher_setenv(l, "LC_ALL", "C", TRUE);
    GSubprocess *p = g_subprocess_launcher_spawnv(l, argv, &e);
    g_object_unref(l);
    dw->refs++;
    if (!p) { fn(dw, FALSE, e->message, ud); g_error_free(e); dw_unref(dw); return; }
    DwJob *j = g_new0(DwJob, 1); j->dw = dw; j->fn = fn; j->ud = ud; j->p = p;
    g_subprocess_communicate_utf8_async(p, NULL, NULL, dw_job_done, j);
}

static gboolean dw_pulse(gpointer d) { gtk_progress_bar_pulse(GTK_PROGRESS_BAR(((DebWin *)d)->prog)); return TRUE; }

static void dw_busy(DebWin *dw, gboolean on) {
    gtk_widget_set_visible(dw->prog, on);
    if (on && !dw->pulse) dw->pulse = g_timeout_add(100, dw_pulse, dw);
    if (!on && dw->pulse) { g_source_remove(dw->pulse); dw->pulse = 0; }
}

static void dw_status(DebWin *dw, const char *t) { gtk_label_set_text(GTK_LABEL(dw->status), t); }

static void dw_warn(DebWin *dw, const char *t) {
    gtk_label_set_text(GTK_LABEL(dw->warn_l), t ? t : "");
    gtk_widget_set_visible(dw->warn_l, t && *t);
}

static void dw_block(DebWin *dw, const char *why) {          /* nothing can be installed: say why */
    dw_busy(dw, FALSE); dw_status(dw, "");
    dw_warn(dw, why);
    gtk_widget_set_sensitive(dw->btn, FALSE);
}

static void on_dw_q(DebWin *dw, gboolean ok, const char *out, gpointer ud) {
    int w = GPOINTER_TO_INT(ud);
    g_free(dw->out[w]); dw->out[w] = g_strdup(out); dw->ok[w] = ok;
    if (--dw->pending == 0) dw->batch_done(dw);
}

static void dw_batch_start(DebWin *dw, void (*done)(DebWin *)) {
    for (int i = 0; i < 4; i++) { g_free(dw->out[i]); dw->out[i] = NULL; dw->ok[i] = FALSE; }
    dw->batch_done = done; dw->pending = 1;                  /* the extra 1 is released by dw_batch_end() */
}
static void dw_q(DebWin *dw, int which, const char *const *argv) {
    dw->pending++;                                           /* counted before the spawn: a failed spawn answers at once */
    dw_run(dw, argv, TRUE, on_dw_q, GINT_TO_POINTER(which));
}
static void dw_batch_end(DebWin *dw) { if (--dw->pending == 0) dw->batch_done(dw); }

static void dw_sim_argv(DebWin *dw, GPtrArray *v) {         /* apt-get -q -s [--reinstall] install /path/file.deb */
    g_ptr_array_add(v, g_strdup("apt-get")); g_ptr_array_add(v, g_strdup("-q")); g_ptr_array_add(v, g_strdup("-s"));
    if (dw->mode == DM_SAME) g_ptr_array_add(v, g_strdup("--reinstall"));
    g_ptr_array_add(v, g_strdup("install")); g_ptr_array_add(v, g_strdup(dw->path));
    g_ptr_array_add(v, NULL);
}

static const char *dw_verb(DebWin *dw, gboolean anyway) {
    if (dw->mode == DM_UPDATE) return anyway ? _("Update anyway") : _("Update");
    if (dw->mode == DM_SAME) return anyway ? _("Reinstall anyway") : _("Reinstall");
    return anyway ? _("Install anyway") : _("Install");
}

static void on_dw_done(DebWin *dw, gboolean ok, const char *out, gpointer ud) {
    dw_busy(dw, FALSE); dw->installing = FALSE;
    gtk_text_buffer_set_text(gtk_text_view_get_buffer(GTK_TEXT_VIEW(dw->log)), out, -1);
    if (ok) {
        dw_status(dw, _("Done. The package was installed."));
        gtk_widget_hide(dw->btn);
        gtk_button_set_label(GTK_BUTTON(dw->close), _("Close"));
    } else {
        dw_status(dw, _("Installation failed. See the details below."));
        gtk_widget_show(dw->exp); gtk_expander_set_expanded(GTK_EXPANDER(dw->exp), TRUE);
        gtk_widget_set_sensitive(dw->btn, TRUE);
    }
    gtk_widget_set_sensitive(dw->close, TRUE);
}

static void dw_apt_step(DebWin *dw) {
    GPtrArray *v = g_ptr_array_new_with_free_func(g_free);
    const char *head[] = {"pkexec", "env", UPD_ENV[0], UPD_ENV[1], UPD_ENV[2], "apt-get", "-y",
                          "-o", "Dpkg::Options::=--force-confdef", "-o", "Dpkg::Options::=--force-confold", NULL};
    for (int i = 0; head[i]; i++) g_ptr_array_add(v, g_strdup(head[i]));
    if (dw->no_removals) g_ptr_array_add(v, g_strdup("--no-remove"));
    if (dw->mode == DM_SAME) g_ptr_array_add(v, g_strdup("--reinstall"));
    g_ptr_array_add(v, g_strdup("install")); g_ptr_array_add(v, g_strdup(dw->path));
    g_ptr_array_add(v, NULL);
    char *t = g_strdup_printf(_("Installing %s…"), dw->info->name); dw_status(dw, t); g_free(t);
    dw_run(dw, (const char *const *)v->pdata, FALSE, on_dw_done, NULL);
    g_ptr_array_unref(v);
}

static void dw_start_b(DebWin *dw);

static void on_dw_verify(DebWin *dw, gboolean ok, const char *out, gpointer ud) {
    AptPlan *now = plan_parse(out, ok); char *sig = plan_signature(now);
    gboolean same = now->ok && !strcmp(sig, dw->sig);
    g_free(sig); plan_free(now);
    if (!same) {                                     /* something changed since the user looked: show the new plan */
        dw->installing = FALSE; gtk_widget_set_sensitive(dw->close, TRUE);
        g_free(dw->notice); dw->notice = g_strdup(_("The package state changed since the review. Nothing was changed; try again."));
        dw_start_b(dw);
        return;
    }
    dw_apt_step(dw);
}

static void on_dw_install(GtkButton *b, DebWin *dw) {
    if (dw->installing || !dw->info || !dw->sig) return;
    dw->installing = TRUE;
    gtk_widget_set_sensitive(dw->btn, FALSE); gtk_widget_set_sensitive(dw->close, FALSE);
    dw_busy(dw, TRUE); dw_status(dw, _("Verifying the installation plan…"));
    GPtrArray *v = g_ptr_array_new_with_free_func(g_free); dw_sim_argv(dw, v);
    dw_run(dw, (const char *const *)v->pdata, TRUE, on_dw_verify, NULL);
    g_ptr_array_unref(v);
}

static void dw_b_done(DebWin *dw) {                  /* simulation, manual and protected sets are in */
    dw_busy(dw, FALSE); dw_status(dw, dw->notice ? dw->notice : "");
    g_free(dw->notice); dw->notice = NULL;
    struct utsname un; uname(&un);
    AptPlan *p = plan_parse(dw->out[0] ? dw->out[0] : "", dw->ok[0]);
    if (!p->ok) {
        char *un_t = deb_unmet(dw->out[0] ? dw->out[0] : "");
        char *m = g_strdup_printf(_("Cannot install: %s"), un_t ? un_t : p->err ? p->err : _("see the details"));
        dw_warn(dw, m); g_free(m); g_free(un_t);
        gtk_text_buffer_set_text(gtk_text_view_get_buffer(GTK_TEXT_VIEW(dw->log)), dw->out[0] ? dw->out[0] : "", -1);
        gtk_widget_show(dw->exp);
        gtk_widget_set_sensitive(dw->btn, FALSE);
        plan_free(p); return;
    }
    GHashTable *prot = prot_set_parse(dw->out[2] ? dw->out[2] : ""), *manual = name_set_parse(dw->out[1] ? dw->out[1] : "");
    plan_classify(p, prot, manual, NULL, un.release);
    g_hash_table_destroy(prot); g_hash_table_destroy(manual);
    if (p->n_prot) {
        char *n = protected_names(p), *m = g_strdup_printf(_("Installing it would remove protected packages: %s."), n);
        dw_warn(dw, m); g_free(m); g_free(n); plan_free(p);
        gtk_widget_set_sensitive(dw->btn, FALSE); return;
    }
    if (low_disk_space()) {
        dw_warn(dw, _("Not enough free disk space (less than 1 GB)."));
        plan_free(p); gtk_widget_set_sensitive(dw->btn, FALSE); return;
    }
    g_ptr_array_sort(p->inst, cmp_aptpkg);
    GString *deps = g_string_new(NULL); guint nd = 0;       /* everything apt adds besides the file itself */
    for (guint i = 0; i < p->inst->len; i++) {
        AptPkg *x = p->inst->pdata[i];
        if (!strcmp(x->name, dw->info->name)) continue;
        if (nd++ < 6) { if (deps->len) g_string_append(deps, ", "); g_string_append(deps, x->name); }
    }
    if (nd > 6) g_string_append_printf(deps, " (+%u)", nd - 6);
    if (nd) { char *t = g_strdup_printf(_("Dependencies to install (%u): %s"), nd, deps->str); gtk_label_set_text(GTK_LABEL(dw->plan_l), t); g_free(t); }
    else gtk_label_set_text(GTK_LABEL(dw->plan_l), _("No additional packages are needed."));
    g_string_free(deps, TRUE);
    gtk_widget_show(dw->plan_l);
    if (p->remv->len) {
        GString *r = g_string_new(NULL);
        for (guint i = 0; i < p->remv->len; i++) {
            AptRm *x = p->remv->pdata[i];
            if (i < 8) { if (r->len) g_string_append(r, ", "); g_string_append(r, x->name); }
        }
        if (p->remv->len > 8) g_string_append_printf(r, " (+%u)", p->remv->len - 8);
        char *m = g_strdup_printf("⚠ %s", r->str);
        char *w = g_strdup_printf(_("Will remove: %s"), m); dw_warn(dw, w); g_free(w); g_free(m); g_string_free(r, TRUE);
    } else dw_warn(dw, NULL);
    g_free(dw->sig); dw->sig = plan_signature(p); dw->no_removals = !p->remv->len;
    gtk_button_set_label(GTK_BUTTON(dw->btn), dw_verb(dw, p->remv->len > 0));
    gtk_widget_set_sensitive(dw->btn, TRUE);
    plan_free(p);
}

static void dw_start_b(DebWin *dw) {
    static const char *const man[] = {"apt-mark", "showmanual", NULL};
    static const char *const prot[] = {"dpkg-query", "-W", "-f=${Package}\t${Essential}\t${Priority}\t${Protected}\n", NULL};
    gtk_widget_set_sensitive(dw->btn, FALSE);
    dw_busy(dw, TRUE); dw_status(dw, _("Checking dependencies…"));
    dw_batch_start(dw, dw_b_done);
    GPtrArray *v = g_ptr_array_new_with_free_func(g_free); dw_sim_argv(dw, v);
    dw_q(dw, 0, (const char *const *)v->pdata);
    g_ptr_array_unref(v);
    dw_q(dw, 1, man); dw_q(dw, 2, prot);
    dw_batch_end(dw);
}

static void dw_a2(DebWin *dw) {                     /* everything about the file and the system is known */
    DebInfo *d = dw->info;
    dw->mode = deb_mode(dw->inst_ver, d->ver);
    char *t = g_markup_printf_escaped("<span size='large' weight='bold'>%s</span>", d->name);
    gtk_label_set_markup(GTK_LABEL(dw->name_l), t); g_free(t);
    t = dw->mode == DM_UPDATE ? g_strdup_printf(_("Installed %s → %s"), dw->inst_ver, d->ver)
      : dw->mode == DM_SAME ? g_strdup_printf(_("Version %s (already installed)"), d->ver)
      : g_strdup_printf(_("Version %s"), d->ver);
    if (dw->mode == DM_OLDER) { g_free(t); t = g_strdup_printf(_("Version %s"), d->ver); }
    gtk_label_set_text(GTK_LABEL(dw->ver_l), t); g_free(t);
    if (d->summary && *d->summary) { gtk_label_set_text(GTK_LABEL(dw->desc_l), d->summary); gtk_widget_show(dw->desc_l); }
    GString *m = g_string_new(NULL);
    if (d->size_kb) { char *sz = g_format_size(d->size_kb * 1024); g_string_append_printf(m, _("Size on disk: %s"), sz); g_free(sz); }
    if (d->maint && *d->maint) { if (m->len) g_string_append(m, "  ·  "); g_string_append_printf(m, _("Maintainer: %s"), d->maint); }
    if (m->len) { gtk_label_set_text(GTK_LABEL(dw->meta_l), m->str); gtk_widget_show(dw->meta_l); }
    g_string_free(m, TRUE);
    gtk_button_set_label(GTK_BUTTON(dw->btn), dw_verb(dw, FALSE));
    if (*dw->native && !deb_arch_ok(d->arch, dw->native, dw->foreign)) {
        char *w = g_strdup_printf(_("This package is for the %s architecture, which this system does not support."), d->arch ? d->arch : "?");
        dw_block(dw, w); g_free(w); return;
    }
    if (dw->mode == DM_OLDER) {
        char *w = g_strdup_printf(_("A newer version (%s) is already installed. Installing an older one (%s) is not offered here."), dw->inst_ver, d->ver);
        dw_block(dw, w); g_free(w); return;
    }
    dw_start_b(dw);
}

static void on_dw_inst(DebWin *dw, gboolean ok, const char *out, gpointer ud) {
    dw->inst_ver = ok ? pkg_installed_ver(out) : NULL;       /* dpkg-query fails for a package it has never seen */
    dw_a2(dw);
}

static void dw_a_done(DebWin *dw) {                  /* control fields and architectures are in */
    dw_busy(dw, FALSE); dw_status(dw, "");
    dw->info = dw->ok[0] ? deb_parse_control(dw->out[0]) : NULL;
    if (!dw->info) {
        char *b = g_path_get_basename(dw->path); gtk_label_set_text(GTK_LABEL(dw->name_l), b); g_free(b);
        dw_block(dw, _("This file is not a valid .deb package."));
        return;
    }
    dw->native = dw->ok[2] ? g_strstrip(g_strdup(dw->out[2])) : g_strdup("");
    dw->foreign = dw->ok[3] ? g_strdup(dw->out[3]) : g_strdup("");
    const char *const q[] = {"dpkg-query", "-W", "-f=${db:Status-Abbrev}\t${Version}\n", dw->info->name, NULL};
    dw_busy(dw, TRUE);
    dw_run(dw, q, TRUE, on_dw_inst, NULL);
}

static gboolean on_dw_delete(GtkWidget *w, GdkEvent *e, DebWin *dw) { return dw->installing; }   /* not while apt is running */
static void on_dw_destroy(GtkWidget *w, DebWin *dw) {
    dw->dead = TRUE;
    if (dw->pulse) { g_source_remove(dw->pulse); dw->pulse = 0; }   /* the progress bar is going away */
    dw_unref(dw);
}
static void on_dw_close(GtkButton *b, DebWin *dw) { if (!dw->installing) gtk_widget_destroy(dw->win); }

static void deb_open(GtkApplication *app, const char *path) {
    static const char *const arch[] = {"dpkg", "--print-architecture", NULL};
    static const char *const farch[] = {"dpkg", "--print-foreign-architectures", NULL};
    DebWin *dw = g_new0(DebWin, 1); dw->refs = 1; dw->path = g_strdup(path);
    GtkWidget *win = dw->win = gtk_application_window_new(app);
    gtk_window_set_title(GTK_WINDOW(win), _("Install package"));
    gtk_window_set_default_size(GTK_WINDOW(win), 460, -1);
    gtk_window_set_position(GTK_WINDOW(win), GTK_WIN_POS_CENTER);
    gtk_window_set_icon_name(GTK_WINDOW(win), "system-software-install");
    GtkWidget *box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 10);
    gtk_container_set_border_width(GTK_CONTAINER(box), 16);
    gtk_container_add(GTK_CONTAINER(win), box);

    GtkWidget *head = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 12), *hv = gtk_box_new(GTK_ORIENTATION_VERTICAL, 2);
    gtk_box_pack_start(GTK_BOX(head), gtk_image_new_from_icon_name("package-x-generic", GTK_ICON_SIZE_DIALOG), FALSE, FALSE, 0);
    dw->name_l = gtk_label_new(NULL); dw->ver_l = gtk_label_new(NULL);
    char *bn = g_path_get_basename(path); gtk_label_set_text(GTK_LABEL(dw->name_l), bn); g_free(bn);
    gtk_label_set_xalign(GTK_LABEL(dw->name_l), 0); gtk_label_set_xalign(GTK_LABEL(dw->ver_l), 0);
    gtk_label_set_line_wrap(GTK_LABEL(dw->name_l), TRUE); gtk_label_set_selectable(GTK_LABEL(dw->name_l), TRUE);
    gtk_box_pack_start(GTK_BOX(hv), dw->name_l, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(hv), dw->ver_l, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(head), hv, TRUE, TRUE, 0);
    gtk_box_pack_start(GTK_BOX(box), head, FALSE, FALSE, 0);

    dw->desc_l = gtk_label_new(NULL); dw->meta_l = gtk_label_new(NULL); dw->plan_l = gtk_label_new(NULL); dw->warn_l = gtk_label_new(NULL);
    GtkWidget *ls[] = {dw->desc_l, dw->meta_l, dw->plan_l, dw->warn_l};
    for (int i = 0; i < 4; i++) {
        gtk_label_set_xalign(GTK_LABEL(ls[i]), 0); gtk_label_set_line_wrap(GTK_LABEL(ls[i]), TRUE);
        gtk_label_set_max_width_chars(GTK_LABEL(ls[i]), 60);
        gtk_box_pack_start(GTK_BOX(box), ls[i], FALSE, FALSE, 0);
    }
    gtk_style_context_add_class(gtk_widget_get_style_context(dw->meta_l), "dim-label");
    dw->prog = gtk_progress_bar_new();
    dw->status = gtk_label_new(_("Reading the package…"));
    gtk_label_set_xalign(GTK_LABEL(dw->status), 0); gtk_label_set_line_wrap(GTK_LABEL(dw->status), TRUE);
    gtk_box_pack_start(GTK_BOX(box), dw->prog, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(box), dw->status, FALSE, FALSE, 0);
    dw->exp = gtk_expander_new(_("Details"));
    dw->log = gtk_text_view_new();
    gtk_text_view_set_editable(GTK_TEXT_VIEW(dw->log), FALSE);
    gtk_text_view_set_monospace(GTK_TEXT_VIEW(dw->log), TRUE);
    GtkWidget *sw = scrolled(dw->log, GTK_POLICY_AUTOMATIC);
    gtk_widget_set_size_request(sw, -1, 140);
    gtk_container_add(GTK_CONTAINER(dw->exp), sw);
    gtk_box_pack_start(GTK_BOX(box), dw->exp, FALSE, FALSE, 0);

    GtkWidget *row = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8);
    gtk_widget_set_halign(row, GTK_ALIGN_END);
    dw->close = gtk_button_new_with_label(_("Close"));
    dw->btn = gtk_button_new_with_label(_("Install"));
    gtk_style_context_add_class(gtk_widget_get_style_context(dw->btn), "suggested-action");
    gtk_widget_set_sensitive(dw->btn, FALSE);
    gtk_box_pack_start(GTK_BOX(row), dw->close, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(row), dw->btn, FALSE, FALSE, 0);
    gtk_box_pack_end(GTK_BOX(box), row, FALSE, FALSE, 0);
    g_signal_connect(dw->btn, "clicked", G_CALLBACK(on_dw_install), dw);
    g_signal_connect(dw->close, "clicked", G_CALLBACK(on_dw_close), dw);
    g_signal_connect(win, "delete-event", G_CALLBACK(on_dw_delete), dw);
    g_signal_connect(win, "destroy", G_CALLBACK(on_dw_destroy), dw);
    gtk_widget_show_all(win);
    gtk_widget_hide(dw->desc_l); gtk_widget_hide(dw->meta_l); gtk_widget_hide(dw->plan_l);
    gtk_widget_hide(dw->warn_l); gtk_widget_hide(dw->exp);
    dw_busy(dw, TRUE);

    /* first batch: what is in the file and which architectures dpkg accepts; the installed version comes next */
    const char *ctl[] = {"dpkg-deb", "-f", dw->path, "Package", "Version", "Architecture", "Installed-Size", "Maintainer", "Description", NULL};
    dw_batch_start(dw, dw_a_done);
    dw_q(dw, 0, ctl);
    dw_q(dw, 2, arch); dw_q(dw, 3, farch);
    dw_batch_end(dw);
}

/* "open" signal: files given on the command line or by the file manager */
static void on_open(GApplication *app, GFile **files, int n, const char *hint, gpointer d) {
    int shown = 0;
    for (int i = 0; i < n; i++) {
        char *path = g_file_get_path(files[i]), *low = path ? g_ascii_strdown(path, -1) : NULL;
        if (low && g_str_has_suffix(low, ".deb")) { deb_open(GTK_APPLICATION(app), path); shown++; }
        else g_printerr("xfce-store: %s: not a .deb file\n", path ? path : g_file_get_uri(files[i]));
        g_free(low); g_free(path);
    }
    if (!shown) g_application_activate(app);         /* nothing usable was given: open the store itself */
}

int main(int argc, char **argv) {
    char *lang = config_language();
    i18n_init(lang); g_free(lang);
    g_set_application_name(_("Software Store"));
#if GLIB_CHECK_VERSION(2, 74, 0)
    GtkApplication *app = gtk_application_new(APP_ID, G_APPLICATION_DEFAULT_FLAGS | G_APPLICATION_HANDLES_OPEN);
#else
    GtkApplication *app = gtk_application_new(APP_ID, G_APPLICATION_FLAGS_NONE | G_APPLICATION_HANDLES_OPEN);
#endif
    g_signal_connect(app, "activate", G_CALLBACK(activate), NULL);
    g_signal_connect(app, "open", G_CALLBACK(on_open), NULL);
    int r = g_application_run(G_APPLICATION(app), argc, argv);
    g_object_unref(app);
    return r;
}
