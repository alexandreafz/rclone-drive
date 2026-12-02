# Rclone Drive

**Google Drive backup in the Linux system tray: automatic backups, fast uploads, a Drive file browser.**
**Backup no Google Drive pela bandeja do Linux: backups automáticos, envio rápido e navegador de arquivos do Drive.**

🇺🇸 [English](#english) · 🇧🇷 [Português](#português)

---

## English

### What it is

**rclone-drive** has two parts:

| Folder | What it is |
|---|---|
| [`rclone-master/`](rclone-master/) | **rclone-drive**: a trimmed-down [rclone](https://rclone.org) (v1.76.0) with only the Google Drive and local backends, and much faster uploads (Go) |
| [`tray/`](tray/) | **Drive Tray**: a system tray app (C++/Qt6) for automatic backups and one-off uploads, Insync-style |

It does not replace your distribution's `rclone`: it installs as `rclone-drive` and uses its own
configuration in `~/.config/rclone-drive/`.

The interface is in **English**, and in **Brazilian Portuguese** when the system language is
Portuguese (it follows the system locale).

### Why rclone was slow to upload to Google Drive

1. **Shared pacer** (the main cause, fixed in the code): every upload chunk went through the API
   call limiter, which has a single token. After a quota 403 error it waits up to 16 s between
   calls, so **all** transfers were sending one chunk at a time, every ~16 s. Now the chunks of an
   upload session that is already open go straight out, each upload with its own retry
   (`backend/drive/upload.go`).
2. **Shared client ID**: without a `client_id` of your own, rclone uses one shared by everybody,
   and Google answers with lots of 403 errors. Drive Tray shows how to create your own
   (see below).
3. **Upload-friendly defaults**: chunk size 8 MiB → **64 MiB**, `--transfers` 4 → **8**,
   `--checkers` 8 → **16**, `--drive-pacer-min-sleep` 100 ms → **20 ms**, and one TCP connection
   per transfer.

Everything not related to Google Drive was removed (other backends, `serve`, `ncdu`, `selfupdate`,
crypt…): the binary went from 57 MB to 35 MB.

### ✨ Drive Tray features

- **Automatic backups** of folders and files: uploads a few seconds after a change (inotify) and
  checks everything again on each item's interval. Modes: **Copy** (never deletes on the Drive),
  **Mirror** (deleted here → Drive trash) or **Archive** (`.tar.zst`, one version per backup,
  optionally with the date in the name and "keep the last N").
- **Include only / Exclude** patterns per item, with a size column for what each item selects.
- **Backups as administrator** (e.g. `/etc`): `pkexec` asks for the password and `tar` runs as
  root, keeping owners and permissions.
- **Optional PGP encryption** of archives (`gpg --encrypt` with your public key; the clear
  archive never touches the disk).
- **One-off uploads**: drag files or folders onto the window.
- **Drive files tab**: browse, filter, open, download, rename, delete (to the trash), create
  folders, upload, **version history** (download or restore a version).
- **Activity**: what is uploading and where, speed, time left, pause/resume, cancel.
- **Connection warnings** in the tray when the access expires or is revoked, with a *Reconnect*
  button.
- Optional: **mount the Drive as a folder** (`~/GoogleDrive`) with a size-limited cache.
- Several Google accounts.

### 📥 Download (no building needed)

Open the [**latest release**][release] and download `rclone-drive_….deb` under *Assets*, then:

```sh
sudo apt install ./rclone-drive_*.deb
```

It installs to `/opt/rclone-drive`, with the `drive-tray` and `rclone-drive` commands. Open
**Drive Tray** from the applications menu.

> [!NOTE]
> Tested **only on Debian 13** (KDE Plasma 6). It should work on other distributions with Qt 6,
> but they have not been tested.

### 🔑 Your own Google client ID (optional, much faster)

To start using it, just click **Add account** in Drive Tray and sign in with your
Google account in the browser. That uses the client ID rclone shares with all its users, and
Google often slows it down with 403 errors because the quota is shared.

**With your own client ID, downloads and uploads get much faster**, because the quota is yours
alone. It is free and takes about 10 minutes. In Drive Tray: **Settings** → pick the account →
**Own client ID…**, which shows the steps:

1. In Google Cloud, create a project and enable the **Google Drive API**.
2. **Google Auth Platform**: type **External**, app name and e-mail.
3. **Branding → App domain** (without it the "Publish app" button stays grey):
   - Home page: `https://alexandreafz.github.io/rclone-drive/`
   - Privacy policy: `https://alexandreafz.github.io/rclone-drive/privacidade.html`
   - Authorized domain: `alexandreafz.github.io`
4. **Audience → Publish app** ("In production"). In "Testing" mode Google cuts the access every
   7 days. No verification is needed for personal use.
5. **Clients → Create client → Desktop app**, and paste the ID and secret into Drive Tray.

When authorizing in the browser, Google shows **"Google hasn't verified this app"**: click
**Advanced → Go to … (unsafe)**. This only happens once. The app you are authorizing is the one
you just created yourself.

### Building from source

**Debian/Ubuntu** (builds the `.deb`):

```sh
sudo apt install build-essential cmake qt6-base-dev qt6-tools-dev golang-go dpkg-dev
packaging/build-deb.sh                 # -> dist/rclone-drive_<version>-drive1_amd64.deb
sudo apt install ./dist/rclone-drive_*.deb
```

Go 1.26 is downloaded automatically (`GOTOOLCHAIN`). Without packaging:

```sh
cd rclone-master && GOTOOLCHAIN=go1.26.0 go build -o rclone-drive . && cd ..
cmake -S tray -B build/tray -DCMAKE_BUILD_TYPE=Release && cmake --build build/tray -j$(nproc)
build/tray/drive-tray
```

`packaging/comparar-velocidade.sh ACCOUNT` compares the upload time of the system's `rclone` and
`rclone-drive` on your Drive (it creates and deletes a test folder).

### ☕ Support the project

If rclone-drive helped you, consider buying me a coffee:

<a href="https://buymeacoffee.com/alexandreafz"><img src="https://cdn.buymeacoffee.com/buttons/v2/default-yellow.png" alt="Buy me a coffee" height="60" width="217"></a>

**Author:** Alexandre Ferreira — [github.com/alexandreafz/alexandreafz](https://github.com/alexandreafz/alexandreafz)

**License:** [MIT](LICENSE). Based on [rclone](https://rclone.org) by Nick Craig-Wood and
contributors (MIT). Not affiliated with or endorsed by rclone or Google. Google Drive is a
trademark of Google LLC.

---

## Português

### O que é

O **rclone-drive** tem duas partes:

| Pasta | O que é |
|---|---|
| [`rclone-master/`](rclone-master/) | **rclone-drive**: um [rclone](https://rclone.org) (v1.76.0) enxuto, só com o Google Drive e os arquivos locais, e envio muito mais rápido (Go) |
| [`tray/`](tray/) | **Drive Tray**: programa na bandeja (C++/Qt6) para backups automáticos e envios avulsos, no estilo Insync |

Ele não substitui o `rclone` da sua distribuição: instala como `rclone-drive` e usa uma
configuração própria em `~/.config/rclone-drive/`.

A interface é em **inglês** e aparece em **português do Brasil** quando o idioma do sistema é
português (segue o idioma do sistema).

### Por que o rclone era lento para enviar ao Google Drive

1. **Limitador compartilhado** (a causa principal, corrigida no código): todo pedaço de upload
   passava pelo limitador de chamadas da API, que tem uma ficha só. Depois de um erro 403 de cota,
   ele espera até 16 s entre chamadas, e **todas** as transferências ficavam mandando um pedaço por
   vez a cada ~16 s. Agora os pedaços de uma sessão de upload já aberta vão direto, cada upload
   com a própria nova tentativa (`backend/drive/upload.go`).
2. **Client ID compartilhado**: sem um `client_id` próprio, o rclone usa um que todo mundo divide,
   e o Google responde com muitos erros 403. O Drive Tray mostra como criar o seu (veja abaixo).
3. **Padrões ajustados para envio**: pedaço de 8 MiB → **64 MiB**, `--transfers` 4 → **8**,
   `--checkers` 8 → **16**, `--drive-pacer-min-sleep` 100 ms → **20 ms**, e uma conexão TCP por
   transferência.

Tudo o que não tem relação com o Google Drive foi removido (outros backends, `serve`, `ncdu`,
`selfupdate`, crypt…): o binário caiu de 57 MB para 35 MB.

### ✨ O que o Drive Tray faz

- **Backups automáticos** de pastas e arquivos: envia alguns segundos depois de uma mudança
  (inotify) e confere tudo de novo no intervalo de cada item. Modos: **Copiar** (nunca apaga no
  Drive), **Espelhar** (apagado aqui → lixeira do Drive) ou **Pacote** (`.tar.zst`, uma versão
  por backup, opcionalmente com a data no nome e "manter os últimos N").
- Padrões **Incluir só / Ignorar** por item, com uma coluna de tamanho do que cada item seleciona.
- **Backup como administrador** (ex.: `/etc`): o `pkexec` pede a senha e o `tar` roda como root,
  preservando dono e permissões.
- **Criptografia PGP opcional** dos pacotes (`gpg --encrypt` com a sua chave pública; o pacote em
  claro nunca vai para o disco).
- **Envios avulsos**: arraste arquivos ou pastas para a janela.
- **Aba Arquivos do Drive**: navegar, filtrar, abrir, baixar, renomear, excluir (vai para a
  lixeira), criar pastas, enviar, **histórico de versões** (baixar ou restaurar uma versão).
- **Atividade**: o que está sendo enviado e para onde, velocidade, tempo restante,
  pausar/retomar, cancelar.
- **Avisos de conexão** na bandeja quando o acesso expira ou é revogado, com o botão
  *Reconectar*.
- Opcional: **montar o Drive como pasta** (`~/GoogleDrive`) com cache de tamanho limitado.
- Várias contas Google.

### 📥 Baixar (sem compilar)

Abra a [**última versão**][release], baixe `rclone-drive_….deb` em *Assets* e instale:

```sh
sudo apt install ./rclone-drive_*.deb
```

Ele instala em `/opt/rclone-drive`, com os comandos `drive-tray` e `rclone-drive`. Abra o
**Drive Tray** pelo menu de aplicativos.

> [!NOTE]
> Testado **apenas no Debian 13** (KDE Plasma 6). Deve funcionar em outras distribuições com
> Qt 6, mas elas não foram testadas.

### 🔑 Client ID próprio no Google (opcional, bem mais rápido)

Para começar a usar, basta clicar em **Adicionar conta** no Drive Tray e entrar com a sua conta
Google no navegador. Assim o programa usa o client ID que o rclone divide com todos os seus
usuários, e o Google costuma frear o acesso com erros 403, porque a cota é compartilhada.

**Com o client ID próprio, os downloads e uploads ficam bem mais rápidos**, porque a cota é só
sua. É gratuito e leva uns 10 minutos. No Drive Tray: **Configurações** → escolha a conta →
**Client ID próprio…**, que mostra os passos:

1. No Google Cloud, crie um projeto e ative a **API do Google Drive**.
2. **Google Auth Platform**: tipo **Externo**, nome do app e e-mail.
3. **Branding → Domínio do app** (sem isso o botão "Publicar app" fica cinza):
   - Página inicial: `https://alexandreafz.github.io/rclone-drive/`
   - Política de privacidade: `https://alexandreafz.github.io/rclone-drive/privacidade.html`
   - Domínio autorizado: `alexandreafz.github.io`
4. **Público-alvo → Publicar app** ("Em produção"). No modo "Teste" o Google corta o acesso a
   cada 7 dias. Não precisa pedir verificação para uso pessoal.
5. **Clientes → Criar cliente → App para computador**, e cole o ID e a chave secreta no
   Drive Tray.

Ao autorizar no navegador, o Google mostra **"O Google não verificou este app"**: clique em
**Avançado → Acessar … (não seguro)**. Isso só acontece uma vez. O app que você está autorizando
é o que você mesmo acabou de criar.

### Compilar a partir do código

**Debian/Ubuntu** (gera o `.deb`):

```sh
sudo apt install build-essential cmake qt6-base-dev qt6-tools-dev golang-go dpkg-dev
packaging/build-deb.sh                 # -> dist/rclone-drive_<versão>-drive1_amd64.deb
sudo apt install ./dist/rclone-drive_*.deb
```

O Go 1.26 é baixado sozinho (`GOTOOLCHAIN`). Sem empacotar:

```sh
cd rclone-master && GOTOOLCHAIN=go1.26.0 go build -o rclone-drive . && cd ..
cmake -S tray -B build/tray -DCMAKE_BUILD_TYPE=Release && cmake --build build/tray -j$(nproc)
build/tray/drive-tray
```

`packaging/comparar-velocidade.sh CONTA` compara o tempo de envio do `rclone` do sistema e do
`rclone-drive` no seu Drive (cria e apaga uma pasta de teste).

### ☕ Apoie o projeto

Se o rclone-drive foi útil para você, considere me pagar um café:

<a href="https://buymeacoffee.com/alexandreafz"><img src="https://cdn.buymeacoffee.com/buttons/v2/default-yellow.png" alt="Me pague um café" height="60" width="217"></a>

**Autor:** Alexandre Ferreira — [github.com/alexandreafz/alexandreafz](https://github.com/alexandreafz/alexandreafz)

**Licença:** [MIT](LICENSE). Baseado no [rclone](https://rclone.org), de Nick Craig-Wood e
colaboradores (MIT). Não é afiliado nem endossado pelo rclone nem pelo Google. Google Drive é
marca do Google LLC.

[release]: https://github.com/alexandreafz/rclone-drive/releases/latest
