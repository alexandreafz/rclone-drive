<?xml version="1.0" encoding="utf-8"?>
<!DOCTYPE TS>
<TS version="2.1" language="pt_BR" sourcelanguage="en">
<context>
    <name>BackupItemDialog</name>
    <message>
        <location filename="../dialogs.cpp" line="+42"/>
        <source>Automatic backup</source>
        <translation>Backup automático</translation>
    </message>
    <message>
        <location line="+6"/>
        <source>%1 items selected</source>
        <translation>%1 itens selecionados</translation>
    </message>
    <message>
        <location line="+4"/>
        <source>Source:</source>
        <translation>Origem:</translation>
    </message>
    <message>
        <location line="+5"/>
        <source>Drive account:</source>
        <translation>Conta do Drive:</translation>
    </message>
    <message>
        <location line="+3"/>
        <source>My Drive root</source>
        <translation>raiz do Meu Drive</translation>
    </message>
    <message>
        <location line="+1"/>
        <location line="+193"/>
        <source>Choose…</source>
        <translation>Escolher…</translation>
    </message>
    <message>
        <location line="-189"/>
        <source>Drive folder:</source>
        <translation>Pasta no Drive:</translation>
    </message>
    <message>
        <location line="+6"/>
        <source>Fix</source>
        <translation>Corrigir</translation>
    </message>
    <message>
        <location line="+1"/>
        <source>Use the parent folder as the destination</source>
        <translation>Usar a pasta de cima como destino</translation>
    </message>
    <message>
        <location line="+18"/>
        <source>Copy: uploads new and changed files, never deletes on Drive</source>
        <translation>Copiar: envia novos e alterados, nunca apaga no Drive</translation>
    </message>
    <message>
        <location line="+1"/>
        <source>Mirror: whatever is deleted here goes to the Drive trash</source>
        <translation>Espelhar: o que for apagado aqui vai para a lixeira do Drive</translation>
    </message>
    <message>
        <location line="+1"/>
        <source>Archive (.tar.zst): everything in one compressed file, keeps permissions</source>
        <translation>Pacote (.tar.zst): tudo num arquivo compactado, preserva permissões</translation>
    </message>
    <message>
        <location line="+2"/>
        <source>Mode:</source>
        <translation>Modo:</translation>
    </message>
    <message>
        <location line="+4"/>
        <source>Don&apos;t encrypt</source>
        <translation>Não criptografar</translation>
    </message>
    <message>
        <location line="+39"/>
        <source>Key %1 (not found)</source>
        <translation>Chave %1 (não encontrada)</translation>
    </message>
    <message>
        <location line="+2"/>
        <source>Only the public key is used, so backups never ask for a passphrase. To open one:
gpg -d file.tar.zst.gpg | tar --zstd -xf -
Keep the private key outside Drive — without it the backup cannot be opened.</source>
        <translation>Só a chave pública é usada: não pede senha no backup. Para abrir:
gpg -d arquivo.tar.zst.gpg | tar --zstd -xf -
Guarde a chave privada fora do Drive — sem ela o backup não abre.</translation>
    </message>
    <message>
        <location line="+3"/>
        <source>Encrypt with PGP:</source>
        <translation>Criptografar com PGP:</translation>
    </message>
    <message>
        <location line="+6"/>
        <source>all</source>
        <translation>todos</translation>
    </message>
    <message>
        <location line="+2"/>
        <source>Older ones go to the Drive trash. Without a date in the name, Drive keeps previous versions for 30 days.</source>
        <translation>Os mais antigos vão para a lixeira do Drive. Sem data no nome, o Drive guarda as versões anteriores por 30 dias.</translation>
    </message>
    <message>
        <location line="+4"/>
        <source>Keep the last:</source>
        <translation>Manter os últimos:</translation>
    </message>
    <message>
        <location line="+2"/>
        <source>Archive name:</source>
        <translation>Nome do pacote:</translation>
    </message>
    <message>
        <location line="+6"/>
        <source>Date and time in the name (%1)</source>
        <translation>Data e hora no nome (%1)</translation>
    </message>
    <message>
        <location line="+6"/>
        <source>&lt;small&gt;Encryption only applies in Archive mode (copy/mirror compare file by file with Drive).&lt;/small&gt;</source>
        <translation>&lt;small&gt;A criptografia só vale no modo Pacote (copiar/espelhar comparam arquivo por arquivo com o Drive).&lt;/small&gt;</translation>
    </message>
    <message>
        <location line="+7"/>
        <source>Read as administrator (asks for the password on every backup)</source>
        <translation>Ler como administrador (pede a senha a cada backup)</translation>
    </message>
    <message>
        <location line="+2"/>
        <source>For system folders only root can read (e.g. /etc). Uploads a single .tar.zst file that keeps owner and permissions; each backup becomes a version of it on Drive.</source>
        <translation>Para pastas do sistema que só o root lê (ex.: /etc). Envia um único arquivo .tar.zst que preserva dono e permissões; cada backup vira uma versão dele no Drive.</translation>
    </message>
    <message>
        <location line="+3"/>
        <source>&lt;small&gt;Warning: the archive may contain sensitive system files (e.g. hashed passwords in /etc/shadow), and they will be stored in your Google Drive.&lt;/small&gt;</source>
        <translation>&lt;small&gt;Atenção: o pacote pode conter arquivos sensíveis do sistema (ex.: senhas criptografadas em /etc/shadow), e eles ficarão no seu Google Drive.&lt;/small&gt;</translation>
    </message>
    <message>
        <location line="+8"/>
        <location line="+32"/>
        <source>Upload automatically when something changes</source>
        <translation>Enviar automaticamente quando houver mudanças</translation>
    </message>
    <message>
        <location line="-26"/>
        <source> min</source>
        <translation> min</translation>
    </message>
    <message>
        <location line="+1"/>
        <source>on changes only</source>
        <translation>só por mudanças</translation>
    </message>
    <message>
        <location line="+2"/>
        <source>Besides the detected changes, checks everything at this interval.</source>
        <translation>Além das mudanças detectadas, confere tudo nesse intervalo.</translation>
    </message>
    <message>
        <location line="+1"/>
        <source>Check every:</source>
        <translation>Conferir a cada:</translation>
    </message>
    <message>
        <location line="+21"/>
        <source>Back up automatically (at the interval below)</source>
        <translation>Fazer backup automaticamente (no intervalo abaixo)</translation>
    </message>
    <message>
        <location line="+8"/>
        <source>One pattern per line, e.g.:
*.tmp
node_modules/**
.cache/**</source>
        <translation>Um padrão por linha, ex.:
*.tmp
node_modules/**
.cache/**</translation>
    </message>
    <message>
        <location line="+3"/>
        <source>As administrator, the patterns are passed to tar (--exclude).</source>
        <translation>Com administrador, os padrões vão para o tar (--exclude).</translation>
    </message>
    <message>
        <location line="+3"/>
        <source>Add filters for sensitive files</source>
        <translation>Inserir filtros de arquivos sensíveis</translation>
    </message>
    <message>
        <location line="+1"/>
        <source>User passwords, private keys, Wi-Fi/VPN passwords and service credentials. Only adds what is missing.</source>
        <translation>Senhas de usuários, chaves privadas, senhas de Wi-Fi/VPN e credenciais de serviços. Só acrescenta o que faltar.</translation>
    </message>
    <message>
        <location line="+13"/>
        <source>Exclude:</source>
        <translation>Ignorar:</translation>
    </message>
    <message>
        <location line="+4"/>
        <source>Empty = the whole folder. One path per line, relative to the folder, e.g.:
bspwm
sxhkd
kdeglobals</source>
        <translation>Vazio = a pasta inteira. Um caminho por linha, relativo à pasta, ex.:
bspwm
sxhkd
kdeglobals</translation>
    </message>
    <message>
        <location line="+8"/>
        <source>Include only:</source>
        <translation>Incluir só:</translation>
    </message>
    <message>
        <location line="+8"/>
        <source>Include only</source>
        <translation>Incluir só</translation>
    </message>
    <message>
        <location line="+1"/>
        <source>Could not list %1 (empty or no permission). Type the paths in the field.</source>
        <translation>Não foi possível listar %1 (vazia ou sem permissão). Digite os caminhos no campo.</translation>
    </message>
    <message>
        <location line="+8"/>
        <source>Include only — %1</source>
        <translation>Incluir só — %1</translation>
    </message>
    <message>
        <location line="+2"/>
        <source>Filter…</source>
        <translation>Filtrar…</translation>
    </message>
    <message>
        <location line="+19"/>
        <source>Check what goes into the backup:</source>
        <translation>Marque o que deve entrar no backup:</translation>
    </message>
    <message>
        <location line="+23"/>
        <source>&lt;small&gt;Each item goes into the folder above, inside a folder with its own name.&lt;/small&gt;</source>
        <translation>&lt;small&gt;Cada item vai para a pasta acima, dentro de uma pasta com o nome dele.&lt;/small&gt;</translation>
    </message>
    <message>
        <location line="+6"/>
        <source>&lt;small&gt;Goes to: &lt;b&gt;%1&lt;/b&gt;&lt;/small&gt;</source>
        <translation>&lt;small&gt;Vai para: &lt;b&gt;%1&lt;/b&gt;&lt;/small&gt;</translation>
    </message>
    <message>
        <location line="+6"/>
        <source>&lt;br&gt;&lt;small&gt;&lt;span style=&quot;color:#b06000&quot;&gt;The folder would be nested twice (…/%1/%1). To use the %1 folder that already exists on Drive, the destination must be its parent folder.&lt;/span&gt;&lt;/small&gt;</source>
        <translation>&lt;br&gt;&lt;small&gt;&lt;span style=&quot;color:#b06000&quot;&gt;A pasta ficaria duplicada (…/%1/%1). Para usar a pasta %1 que já existe no Drive, o destino deve ser a pasta de cima.&lt;/span&gt;&lt;/small&gt;</translation>
    </message>
</context>
<context>
    <name>BackupManager</name>
    <message>
        <location filename="../backupmanager.cpp" line="+363"/>
        <source>Source not found</source>
        <translation>Origem não encontrada</translation>
    </message>
    <message>
        <location line="+41"/>
        <source>%1 files</source>
        <translation>%1 arquivos</translation>
    </message>
    <message>
        <location line="+197"/>
        <source>No changes</source>
        <translation>Sem mudanças</translation>
    </message>
    <message>
        <location line="+66"/>
        <source>archiving was interrupted</source>
        <translation>o empacotamento foi interrompido</translation>
    </message>
    <message>
        <location line="+1"/>
        <source>administrator password cancelled or denied</source>
        <translation>senha de administrador cancelada ou negada</translation>
    </message>
    <message>
        <location line="+3"/>
        <source>tar: %1</source>
        <translation>tar: %1</translation>
    </message>
    <message>
        <location line="+0"/>
        <location line="+29"/>
        <source>exit code %1</source>
        <translation>código %1</translation>
    </message>
    <message>
        <location line="-27"/>
        <source> — add that path to Exclude or check &quot;Read as administrator&quot;</source>
        <translation> — coloque esse caminho em Ignorar ou marque &quot;Ler como administrador&quot;</translation>
    </message>
    <message>
        <location line="+15"/>
        <source>could not start %1</source>
        <translation>não foi possível iniciar %1</translation>
    </message>
    <message>
        <location line="+12"/>
        <source>gpg: %1</source>
        <translation>gpg: %1</translation>
    </message>
    <message>
        <location line="+9"/>
        <source>gpg not found</source>
        <translation>gpg não encontrado</translation>
    </message>
    <message>
        <location line="+75"/>
        <source>interrupted</source>
        <translation>interrompido</translation>
    </message>
    <message>
        <location line="+25"/>
        <source>Cancelled</source>
        <translation>Cancelado</translation>
    </message>
    <message>
        <location line="+9"/>
        <source>Done</source>
        <translation>Concluído</translation>
    </message>
    <message>
        <location line="+0"/>
        <source>Failed</source>
        <translation>Falhou</translation>
    </message>
    <message>
        <location line="+20"/>
        <source>&quot;%1&quot; failed</source>
        <translation>Falha em &quot;%1&quot;</translation>
    </message>
    <message>
        <location line="+2"/>
        <source>Transfer complete</source>
        <translation>Transferência concluída</translation>
    </message>
    <message>
        <location line="+2"/>
        <source>Upload complete</source>
        <translation>Envio concluído</translation>
    </message>
    <message>
        <location line="+0"/>
        <source>&quot;%1&quot; is on Google Drive.</source>
        <translation>&quot;%1&quot; está no Google Drive.</translation>
    </message>
</context>
<context>
    <name>ClientIdDialog</name>
    <message>
        <location filename="../dialogs.cpp" line="+148"/>
        <source>Own client ID for &quot;%1&quot;</source>
        <translation>Client ID próprio para &quot;%1&quot;</translation>
    </message>
    <message>
        <location line="+3"/>
        <source>Remote &lt;b&gt;%1&lt;/b&gt;. In the browser, sign in with the Google account this remote should use.</source>
        <translation>Remote &lt;b&gt;%1&lt;/b&gt;. No navegador, entre com a conta Google que este remote deve usar.</translation>
    </message>
    <message>
        <location line="+1"/>
        <source>Remote &lt;b&gt;%1&lt;/b&gt;, currently connected to &lt;b&gt;%2&lt;/b&gt;. In the browser, sign in with &lt;b&gt;that same account&lt;/b&gt; — a different account would make this remote point to it instead.</source>
        <translation>Remote &lt;b&gt;%1&lt;/b&gt;, conectado hoje a &lt;b&gt;%2&lt;/b&gt;. No navegador, entre com &lt;b&gt;essa mesma conta&lt;/b&gt; — outra conta faria este remote passar a apontar para ela.</translation>
    </message>
    <message>
        <location line="+6"/>
        <source>&lt;p&gt;Without its own client ID, rclone uses an ID shared by thousands of people, and Google throttles it heavily (403 errors). With your own, the quota is yours alone.&lt;/p&gt;&lt;ol&gt;&lt;li&gt;Open &lt;a href=&quot;https://console.cloud.google.com/apis/library/drive.googleapis.com&quot;&gt;the Google Drive API in Google Cloud&lt;/a&gt;, create a project and click &lt;b&gt;Enable&lt;/b&gt;.&lt;/li&gt;&lt;li&gt;In &lt;a href=&quot;https://console.cloud.google.com/auth/overview&quot;&gt;Google Auth Platform&lt;/a&gt;: type &lt;b&gt;External&lt;/b&gt;, fill in the name and email.&lt;/li&gt;&lt;li&gt;In &lt;a href=&quot;https://console.cloud.google.com/auth/branding&quot;&gt;Branding&lt;/a&gt; → &lt;b&gt;App domain&lt;/b&gt; (without it the &quot;Publish app&quot; button stays greyed out):&lt;ul&gt;&lt;li&gt;Application home page: &lt;code&gt;https://alexandreafz.github.io/rclone-drive/&lt;/code&gt;&lt;/li&gt;&lt;li&gt;Application privacy policy link: &lt;code&gt;https://alexandreafz.github.io/rclone-drive/privacidade.html&lt;/code&gt;&lt;/li&gt;&lt;li&gt;Authorized domains → Add domain: &lt;code&gt;alexandreafz.github.io&lt;/code&gt;&lt;/li&gt;&lt;/ul&gt;and click &lt;b&gt;Save&lt;/b&gt;.&lt;/li&gt;&lt;li&gt;In &lt;a href=&quot;https://console.cloud.google.com/auth/audience&quot;&gt;Audience&lt;/a&gt; click &lt;b&gt;Publish app&lt;/b&gt; → Confirm (&quot;In production&quot;). &lt;i&gt;Don&apos;t leave it in &quot;Testing&quot;: in that mode Google cuts off access every 7 days.&lt;/i&gt; Personal use needs no verification.&lt;/li&gt;&lt;li&gt;In &lt;a href=&quot;https://console.cloud.google.com/auth/clients&quot;&gt;Clients&lt;/a&gt;: &lt;b&gt;Create client&lt;/b&gt; → type &lt;b&gt;Desktop app&lt;/b&gt;.&lt;/li&gt;&lt;li&gt;Paste the generated ID and secret below.&lt;/li&gt;&lt;/ol&gt;&lt;p&gt;Then a terminal opens to authorize again in the browser. Since the app is not verified, Google shows a warning: click &lt;b&gt;Advanced → Go to … (unsafe)&lt;/b&gt;; this only happens once.&lt;/p&gt;</source>
        <translation>&lt;p&gt;Sem client ID próprio, o rclone usa um ID compartilhado por milhares de pessoas e o Google limita fortemente a velocidade (erros 403). Com o seu, a cota é só sua.&lt;/p&gt;&lt;ol&gt;&lt;li&gt;Abra &lt;a href=&quot;https://console.cloud.google.com/apis/library/drive.googleapis.com&quot;&gt;a API do Google Drive no Google Cloud&lt;/a&gt;, crie um projeto e clique em &lt;b&gt;Ativar&lt;/b&gt;.&lt;/li&gt;&lt;li&gt;Em &lt;a href=&quot;https://console.cloud.google.com/auth/overview&quot;&gt;Google Auth Platform&lt;/a&gt;: tipo &lt;b&gt;Externo&lt;/b&gt;, preencha nome e e-mail.&lt;/li&gt;&lt;li&gt;Em &lt;a href=&quot;https://console.cloud.google.com/auth/branding&quot;&gt;Branding&lt;/a&gt; → &lt;b&gt;Domínio do app&lt;/b&gt; (sem isso o botão &quot;Publicar app&quot; fica cinza):&lt;ul&gt;&lt;li&gt;Página inicial: &lt;code&gt;https://alexandreafz.github.io/rclone-drive/&lt;/code&gt;&lt;/li&gt;&lt;li&gt;Política de privacidade: &lt;code&gt;https://alexandreafz.github.io/rclone-drive/privacidade.html&lt;/code&gt;&lt;/li&gt;&lt;li&gt;Domínios autorizados → Adicionar domínio: &lt;code&gt;alexandreafz.github.io&lt;/code&gt;&lt;/li&gt;&lt;/ul&gt;e clique em &lt;b&gt;Salvar&lt;/b&gt;.&lt;/li&gt;&lt;li&gt;Em &lt;a href=&quot;https://console.cloud.google.com/auth/audience&quot;&gt;Público-alvo&lt;/a&gt; clique em &lt;b&gt;Publicar app&lt;/b&gt; → Confirmar (&quot;Em produção&quot;). &lt;i&gt;Não deixe em &quot;Teste&quot;: nesse modo o Google corta o acesso a cada 7 dias.&lt;/i&gt; Não precisa pedir verificação para uso pessoal.&lt;/li&gt;&lt;li&gt;Em &lt;a href=&quot;https://console.cloud.google.com/auth/clients&quot;&gt;Clientes&lt;/a&gt;: &lt;b&gt;Criar cliente&lt;/b&gt; → tipo &lt;b&gt;App para computador&lt;/b&gt;.&lt;/li&gt;&lt;li&gt;Cole abaixo o ID e a chave secreta gerados.&lt;/li&gt;&lt;/ol&gt;&lt;p&gt;Depois, um terminal abre para autorizar de novo no navegador. Como o app não é verificado, o Google mostra um aviso: clique em &lt;b&gt;Avançado → Acessar (não seguro)&lt;/b&gt;; isso só acontece uma vez.&lt;/p&gt;</translation>
    </message>
    <message>
        <location line="+30"/>
        <source>Client ID:</source>
        <translation>Client ID:</translation>
    </message>
    <message>
        <location line="+1"/>
        <source>Client secret:</source>
        <translation>Chave secreta:</translation>
    </message>
</context>
<context>
    <name>DriveBrowser</name>
    <message>
        <location filename="../drivebrowser.cpp" line="+91"/>
        <source>Back</source>
        <translation>Voltar</translation>
    </message>
    <message>
        <location line="+1"/>
        <source>Parent folder (Backspace)</source>
        <translation>Pasta acima (Backspace)</translation>
    </message>
    <message>
        <location line="+1"/>
        <location line="+434"/>
        <source>Refresh (F5)</source>
        <translation>Atualizar (F5)</translation>
    </message>
    <message>
        <location line="-432"/>
        <location line="+378"/>
        <source>My Drive</source>
        <translation>Meu Drive</translation>
    </message>
    <message>
        <location line="-377"/>
        <source>Type a path and press Enter</source>
        <translation>Digite um caminho e tecle Enter</translation>
    </message>
    <message>
        <location line="+2"/>
        <source>Filter this folder…</source>
        <translation>Filtrar nesta pasta…</translation>
    </message>
    <message>
        <location line="+18"/>
        <source>Name</source>
        <translation>Nome</translation>
    </message>
    <message>
        <location line="+0"/>
        <source>Size</source>
        <translation>Tamanho</translation>
    </message>
    <message>
        <location line="+0"/>
        <source>Modified</source>
        <translation>Modificado</translation>
    </message>
    <message>
        <location line="+0"/>
        <source>Type</source>
        <translation>Tipo</translation>
    </message>
    <message>
        <location line="+24"/>
        <location line="+377"/>
        <source>Download…</source>
        <translation>Baixar…</translation>
    </message>
    <message>
        <location line="-375"/>
        <location line="+263"/>
        <location line="+16"/>
        <source>Delete</source>
        <translation>Excluir</translation>
    </message>
    <message>
        <location line="-277"/>
        <location line="+310"/>
        <location line="+5"/>
        <source>New folder</source>
        <translation>Nova pasta</translation>
    </message>
    <message>
        <location line="-313"/>
        <location line="+380"/>
        <source>Upload here…</source>
        <translation>Enviar para cá…</translation>
    </message>
    <message>
        <location line="-378"/>
        <location line="+371"/>
        <source>Open in browser</source>
        <translation>Abrir no navegador</translation>
    </message>
    <message>
        <location line="-369"/>
        <source>Versions…</source>
        <translation>Versões…</translation>
    </message>
    <message>
        <location line="+1"/>
        <source>Version history of the selected file</source>
        <translation>Histórico de versões do arquivo selecionado</translation>
    </message>
    <message>
        <location line="+64"/>
        <source>Waiting for the service…</source>
        <translation>Aguardando o serviço…</translation>
    </message>
    <message>
        <location line="+18"/>
        <source>Loading…</source>
        <translation>Carregando…</translation>
    </message>
    <message>
        <location line="+8"/>
        <source>Error: %1</source>
        <translation>Erro: %1</translation>
    </message>
    <message>
        <location line="+41"/>
        <source>Folder</source>
        <translation>Pasta</translation>
    </message>
    <message>
        <location line="+8"/>
        <source>%1 folders, %2 files (%3)</source>
        <translation>%1 pastas, %2 arquivos (%3)</translation>
    </message>
    <message>
        <location line="+52"/>
        <source>Downloading &quot;%1&quot; to open it…</source>
        <translation>Baixando &quot;%1&quot; para abrir…</translation>
    </message>
    <message>
        <location line="+13"/>
        <source>Error downloading &quot;%1&quot;: %2</source>
        <translation>Erro ao baixar &quot;%1&quot;: %2</translation>
    </message>
    <message>
        <location line="+10"/>
        <source>Opened: %1</source>
        <translation>Aberto: %1</translation>
    </message>
    <message>
        <location line="+10"/>
        <source>Download to…</source>
        <translation>Baixar para…</translation>
    </message>
    <message>
        <location line="+6"/>
        <source>&quot;%1&quot; downloaded to %2</source>
        <translation>&quot;%1&quot; baixado em %2</translation>
    </message>
    <message numerus="yes">
        <location line="+12"/>
        <source>%n item(s) queued for download — follow along in the Activity tab.</source>
        <translation>
            <numerusform>%n item na fila para baixar — acompanhe na aba Atividade.</numerusform>
            <numerusform>%n itens na fila para baixar — acompanhe na aba Atividade.</numerusform>
        </translation>
    </message>
    <message numerus="yes">
        <location line="+8"/>
        <source>%n item(s)</source>
        <translation>
            <numerusform>%n item</numerusform>
            <numerusform>%n itens</numerusform>
        </translation>
    </message>
    <message>
        <location line="+1"/>
        <source>Move %1 to the Google Drive trash?</source>
        <translation>Mover %1 para a lixeira do Google Drive?</translation>
    </message>
    <message>
        <location line="+1"/>
        <source>Folders go with all their contents.</source>
        <translation>Pastas vão com todo o conteúdo.</translation>
    </message>
    <message>
        <location line="+1"/>
        <source>They can be recovered from the Drive trash for 30 days.</source>
        <translation>Dá para recuperar pela lixeira do Drive por 30 dias.</translation>
    </message>
    <message>
        <location line="+3"/>
        <source>Deleting…</source>
        <translation>Excluindo…</translation>
    </message>
    <message>
        <location line="+26"/>
        <location line="+6"/>
        <source>Rename</source>
        <translation>Renomear</translation>
    </message>
    <message>
        <location line="-6"/>
        <source>New name:</source>
        <translation>Novo nome:</translation>
    </message>
    <message>
        <location line="+21"/>
        <source>Name:</source>
        <translation>Nome:</translation>
    </message>
    <message numerus="yes">
        <location line="+14"/>
        <source>Uploading %n item(s) to this folder — follow along in the Activity tab.</source>
        <translation>
            <numerusform>Enviando %n item para esta pasta — acompanhe na aba Atividade.</numerusform>
            <numerusform>Enviando %n itens para esta pasta — acompanhe na aba Atividade.</numerusform>
        </translation>
    </message>
    <message>
        <location line="+5"/>
        <source>Upload to &quot;%1&quot;</source>
        <translation>Enviar para &quot;%1&quot;</translation>
    </message>
    <message>
        <location line="+28"/>
        <source>Select a file to see its version history.</source>
        <translation>Selecione um arquivo para ver o histórico de versões.</translation>
    </message>
    <message>
        <location line="+15"/>
        <source>Open folder</source>
        <translation>Abrir pasta</translation>
    </message>
    <message>
        <location line="+0"/>
        <source>Open</source>
        <translation>Abrir</translation>
    </message>
    <message>
        <location line="+2"/>
        <source>Version history…</source>
        <translation>Histórico de versões…</translation>
    </message>
    <message>
        <location line="+3"/>
        <source>Rename… (F2)</source>
        <translation>Renomear… (F2)</translation>
    </message>
    <message>
        <location line="+1"/>
        <source>Delete (Del)</source>
        <translation>Excluir (Del)</translation>
    </message>
    <message>
        <location line="+3"/>
        <source>New folder…</source>
        <translation>Nova pasta…</translation>
    </message>
</context>
<context>
    <name>MainWindow</name>
    <message>
        <location filename="../mainwindow.cpp" line="+103"/>
        <source>Drive Tray</source>
        <translation>Drive Tray</translation>
    </message>
    <message>
        <location line="+8"/>
        <source>Activity</source>
        <translation>Atividade</translation>
    </message>
    <message>
        <location line="+1"/>
        <source>Drive Files</source>
        <translation>Arquivos do Drive</translation>
    </message>
    <message>
        <location line="+1"/>
        <source>Automatic Backups</source>
        <translation>Backups automáticos</translation>
    </message>
    <message>
        <location line="+1"/>
        <source>Settings</source>
        <translation>Configurações</translation>
    </message>
    <message>
        <location line="+39"/>
        <source>Too many folders to watch</source>
        <translation>Muitas pastas para observar</translation>
    </message>
    <message>
        <location line="+1"/>
        <source>The inotify limit was reached; changes in some folders will only be uploaded at the check interval.</source>
        <translation>O limite do inotify foi atingido; mudanças em algumas pastas só serão enviadas no intervalo de conferência.</translation>
    </message>
    <message>
        <location line="+26"/>
        <location line="+248"/>
        <location line="+409"/>
        <source>Reconnect %1</source>
        <translation>Reconectar %1</translation>
    </message>
    <message>
        <location line="-651"/>
        <source>storage: loading…</source>
        <translation>espaço: carregando…</translation>
    </message>
    <message>
        <location line="+8"/>
        <source>&lt;b&gt;This account uses rclone&apos;s shared client ID&lt;/b&gt;, which Google throttles heavily (the most common cause of slow uploads). &lt;a href=&quot;#clientid&quot;&gt;Set up your own client ID…&lt;/a&gt;</source>
        <translation>&lt;b&gt;Esta conta usa o client ID compartilhado do rclone&lt;/b&gt;, que o Google limita muito (é a causa mais comum de envio lento). &lt;a href=&quot;#clientid&quot;&gt;Configurar client ID próprio…&lt;/a&gt;</translation>
    </message>
    <message>
        <location line="+6"/>
        <location line="+382"/>
        <location line="+671"/>
        <source>Starting…</source>
        <translation>Iniciando…</translation>
    </message>
    <message>
        <location line="-1046"/>
        <source>Transferring now</source>
        <translation>Transferindo agora</translation>
    </message>
    <message>
        <location line="+0"/>
        <location line="+21"/>
        <source>To</source>
        <translation>Para</translation>
    </message>
    <message>
        <location line="-21"/>
        <source>Progress</source>
        <translation>Progresso</translation>
    </message>
    <message>
        <location line="+0"/>
        <source>Speed</source>
        <translation>Velocidade</translation>
    </message>
    <message>
        <location line="+0"/>
        <source>Remaining</source>
        <translation>Falta</translation>
    </message>
    <message>
        <location line="+16"/>
        <source>Cancel this upload</source>
        <translation>Cancelar este envio</translation>
    </message>
    <message>
        <location line="+5"/>
        <source>Recently completed</source>
        <translation>Concluídos recentemente</translation>
    </message>
    <message>
        <location line="+0"/>
        <location line="+57"/>
        <source>Size</source>
        <translation>Tamanho</translation>
    </message>
    <message>
        <location line="-57"/>
        <source>When</source>
        <translation>Quando</translation>
    </message>
    <message>
        <location line="+0"/>
        <location line="+57"/>
        <source>Status</source>
        <translation>Situação</translation>
    </message>
    <message>
        <location line="-52"/>
        <source>Cancel all</source>
        <translation>Cancelar tudo</translation>
    </message>
    <message>
        <location line="+1"/>
        <source>Stops the running transfers and empties the queue</source>
        <translation>Interrompe as transferências em andamento e esvazia a fila</translation>
    </message>
    <message>
        <location line="+4"/>
        <source>Cancel</source>
        <translation>Cancelar</translation>
    </message>
    <message>
        <location line="+1"/>
        <source>Stop all running transfers and empty the queue?

Automatic backups will try again on the next cycle.</source>
        <translation>Interromper todas as transferências em andamento e esvaziar a fila?

Os backups automáticos tentam de novo no próximo ciclo.</translation>
    </message>
    <message>
        <location line="+4"/>
        <location line="+346"/>
        <location line="+721"/>
        <source>Pause backups</source>
        <translation>Pausar backups</translation>
    </message>
    <message>
        <location line="-1065"/>
        <location line="+341"/>
        <source>Upload files…</source>
        <translation>Enviar arquivos…</translation>
    </message>
    <message>
        <location line="-339"/>
        <location line="+340"/>
        <source>Upload folder…</source>
        <translation>Enviar pasta…</translation>
    </message>
    <message>
        <location line="-338"/>
        <location line="+347"/>
        <source>Open Drive in the browser</source>
        <translation>Abrir o Drive no navegador</translation>
    </message>
    <message>
        <location line="-343"/>
        <location line="+130"/>
        <source>Account:</source>
        <translation>Conta:</translation>
    </message>
    <message>
        <location line="-118"/>
        <source>Tip: drag files or folders onto this window to upload them to Drive (in the Drive Files tab, they go to the open folder).</source>
        <translation>Dica: arraste arquivos ou pastas para esta janela para enviá-los ao Drive (na aba Arquivos do Drive, vão para a pasta aberta).</translation>
    </message>
    <message>
        <location line="+20"/>
        <source>Item</source>
        <translation>Item</translation>
    </message>
    <message>
        <location line="+0"/>
        <source>Drive destination</source>
        <translation>Destino no Drive</translation>
    </message>
    <message>
        <location line="+0"/>
        <source>Mode</source>
        <translation>Modo</translation>
    </message>
    <message>
        <location line="+0"/>
        <source>Automatic</source>
        <translation>Automático</translation>
    </message>
    <message>
        <location line="+0"/>
        <source>Last backup</source>
        <translation>Último backup</translation>
    </message>
    <message>
        <location line="+20"/>
        <source>Add folder…</source>
        <translation>Adicionar pasta…</translation>
    </message>
    <message>
        <location line="+3"/>
        <source>Folder for automatic backup</source>
        <translation>Pasta para backup automático</translation>
    </message>
    <message>
        <location line="+3"/>
        <source>Add files…</source>
        <translation>Adicionar arquivos…</translation>
    </message>
    <message>
        <location line="+3"/>
        <source>Files for automatic backup</source>
        <translation>Arquivos para backup automático</translation>
    </message>
    <message>
        <location line="+3"/>
        <source>Edit…</source>
        <translation>Editar…</translation>
    </message>
    <message>
        <location line="+2"/>
        <location line="+1160"/>
        <source>Remove</source>
        <translation>Remover</translation>
    </message>
    <message>
        <location line="-1158"/>
        <source>Back up now</source>
        <translation>Fazer backup agora</translation>
    </message>
    <message>
        <location line="+2"/>
        <source>All now</source>
        <translation>Todos agora</translation>
    </message>
    <message>
        <location line="+12"/>
        <source>Changes are uploaded automatically a few seconds after they happen, and everything is checked again at each item&apos;s interval. Drag folders or files onto this tab to add them.</source>
        <translation>As mudanças são enviadas automaticamente alguns segundos depois de acontecerem, e tudo é conferido de novo no intervalo de cada item. Arraste pastas ou arquivos para esta aba para adicioná-los.</translation>
    </message>
    <message>
        <location line="+19"/>
        <source>Add account…</source>
        <translation>Adicionar conta…</translation>
    </message>
    <message>
        <location line="+1"/>
        <source>Reconnect</source>
        <translation>Reconectar</translation>
    </message>
    <message>
        <location line="+1"/>
        <source>Own client ID…</source>
        <translation>Client ID próprio…</translation>
    </message>
    <message>
        <location line="+11"/>
        <source>Delete account…</source>
        <translation>Excluir conta…</translation>
    </message>
    <message>
        <location line="+7"/>
        <source>My Drive root</source>
        <translation>raiz do Meu Drive</translation>
    </message>
    <message>
        <location line="+1"/>
        <source>Choose…</source>
        <translation>Escolher…</translation>
    </message>
    <message>
        <location line="+5"/>
        <source>Google Drive</source>
        <translation>Google Drive</translation>
    </message>
    <message>
        <location line="+9"/>
        <source>One-off uploads to:</source>
        <translation>Envios avulsos para:</translation>
    </message>
    <message>
        <location line="+11"/>
        <source>Add account</source>
        <translation>Adicionar conta</translation>
    </message>
    <message>
        <location line="+1"/>
        <source>Name for the account (no spaces, e.g. Personal):</source>
        <translation>Nome para a conta (sem espaços, ex.: Pessoal):</translation>
    </message>
    <message>
        <location line="+6"/>
        <source>Invalid name</source>
        <translation>Nome inválido</translation>
    </message>
    <message>
        <location line="+0"/>
        <source>Use only letters, digits, dot, hyphen or underscore.</source>
        <translation>Use só letras, números, ponto, hífen ou sublinhado.</translation>
    </message>
    <message>
        <location line="+4"/>
        <source>Own client ID</source>
        <translation>Client ID próprio</translation>
    </message>
    <message>
        <location line="+1"/>
        <source>Do you want to use your own Google Cloud client ID? It is what makes uploads fast (recommended).</source>
        <translation>Quer usar um client ID próprio do Google Cloud? É o que deixa o envio rápido (recomendado).</translation>
    </message>
    <message>
        <location line="+7"/>
        <source>Add account %1</source>
        <translation>Adicionar conta %1</translation>
    </message>
    <message>
        <location line="+19"/>
        <source>Start with the system (straight to the tray)</source>
        <translation>Iniciar junto com o sistema (direto na bandeja)</translation>
    </message>
    <message>
        <location line="+1"/>
        <source>When opened, stay in the tray (without showing the window)</source>
        <translation>Ao abrir, ficar só na bandeja (sem mostrar a janela)</translation>
    </message>
    <message>
        <location line="+1"/>
        <source>Notify when a manual upload finishes</source>
        <translation>Avisar quando um envio manual terminar</translation>
    </message>
    <message>
        <location line="+1"/>
        <source>Startup and notifications</source>
        <translation>Inicialização e avisos</translation>
    </message>
    <message>
        <location line="+8"/>
        <source>Color (blue cloud)</source>
        <translation>Colorido (nuvem azul)</translation>
    </message>
    <message>
        <location line="+1"/>
        <source>Monochrome, in the theme color (like the other icons)</source>
        <translation>Monocromático, na cor do tema (como os outros ícones)</translation>
    </message>
    <message>
        <location line="+1"/>
        <source>Monochrome black</source>
        <translation>Monocromático preto</translation>
    </message>
    <message>
        <location line="+1"/>
        <source>Monochrome white</source>
        <translation>Monocromático branco</translation>
    </message>
    <message>
        <location line="+1"/>
        <source>Custom image</source>
        <translation>Imagem personalizada</translation>
    </message>
    <message>
        <location line="+2"/>
        <source>.png or .svg file</source>
        <translation>arquivo .png ou .svg</translation>
    </message>
    <message>
        <location line="+1"/>
        <source>Choose image…</source>
        <translation>Escolher imagem…</translation>
    </message>
    <message>
        <location line="+4"/>
        <location line="+1115"/>
        <source>Tray icon</source>
        <translation>Ícone da bandeja</translation>
    </message>
    <message>
        <location line="-1113"/>
        <source>Style:</source>
        <translation>Estilo:</translation>
    </message>
    <message>
        <location line="+1"/>
        <source>Image:</source>
        <translation>Imagem:</translation>
    </message>
    <message>
        <location line="+10"/>
        <source>Icon image</source>
        <translation>Imagem do ícone</translation>
    </message>
    <message>
        <location line="+1"/>
        <source>Images (*.png *.svg *.svgz *.jpg *.ico *.xpm)</source>
        <translation>Imagens (*.png *.svg *.svgz *.jpg *.ico *.xpm)</translation>
    </message>
    <message>
        <location line="+12"/>
        <source>no limit (e.g. 5M = 5 MB/s)</source>
        <translation>sem limite (ex.: 5M = 5 MB/s)</translation>
    </message>
    <message>
        <location line="+3"/>
        <source> min</source>
        <translation> min</translation>
    </message>
    <message>
        <location line="+1"/>
        <source>on changes only</source>
        <translation>só por mudanças</translation>
    </message>
    <message>
        <location line="+1"/>
        <source>Performance</source>
        <translation>Desempenho</translation>
    </message>
    <message>
        <location line="+2"/>
        <source>Parallel files:</source>
        <translation>Arquivos em paralelo:</translation>
    </message>
    <message>
        <location line="+1"/>
        <source>Parallel checks:</source>
        <translation>Verificações em paralelo:</translation>
    </message>
    <message>
        <location line="+1"/>
        <source>Chunk size:</source>
        <translation>Tamanho do pedaço:</translation>
    </message>
    <message>
        <location line="+1"/>
        <source>Bandwidth limit:</source>
        <translation>Limite de banda:</translation>
    </message>
    <message>
        <location line="+1"/>
        <source>Default backup check interval:</source>
        <translation>Conferência padrão dos backups:</translation>
    </message>
    <message>
        <location line="+1"/>
        <source>Larger chunks upload big files faster; each running upload uses one chunk of memory.</source>
        <translation>Pedaços maiores enviam arquivos grandes mais rápido; cada envio em andamento usa um pedaço de memória.</translation>
    </message>
    <message>
        <location line="+6"/>
        <source>Show Drive as a folder (files downloaded on demand)</source>
        <translation>Mostrar o Drive como uma pasta (arquivos baixados sob demanda)</translation>
    </message>
    <message>
        <location line="+2"/>
        <source>Drive folder</source>
        <translation>Pasta do Drive</translation>
    </message>
    <message>
        <location line="+3"/>
        <source>Location:</source>
        <translation>Local:</translation>
    </message>
    <message>
        <location line="+5"/>
        <location line="+19"/>
        <source>Clear cache</source>
        <translation>Limpar cache</translation>
    </message>
    <message>
        <location line="-14"/>
        <source>Maximum cache size:</source>
        <translation>Espaço máximo do cache:</translation>
    </message>
    <message>
        <location line="+1"/>
        <source>Nothing is downloaded when mounting: only files some program opens (including to make thumbnails) go into the cache, and only the parts that are read. Above the limit, the least used go first; a file that is open or still uploading is never removed, so a file larger than the limit works, and the cache goes back under the limit once it is closed. The cache also never leaves the disk with less than 2 GB free.</source>
        <translation>Nada é baixado ao montar: só os arquivos que algum programa abre (inclusive para gerar miniaturas) vão para o cache, e só as partes lidas. Acima do limite, os menos usados saem primeiro; um arquivo aberto ou ainda sendo enviado nunca é removido, então um arquivo maior que o limite funciona, e o cache volta ao limite quando ele é fechado. O cache também nunca deixa o disco com menos de 2 GB livres.</translation>
    </message>
    <message>
        <location line="+14"/>
        <source>Uncheck &quot;Show Drive as a folder&quot; and save before clearing the cache.</source>
        <translation>Desmarque &quot;Mostrar o Drive como uma pasta&quot; e salve antes de limpar o cache.</translation>
    </message>
    <message>
        <location line="+8"/>
        <source>Save</source>
        <translation>Salvar</translation>
    </message>
    <message>
        <location line="+3"/>
        <source>Undo changes</source>
        <translation>Desfazer alterações</translation>
    </message>
    <message>
        <location line="+2"/>
        <source>View log</source>
        <translation>Ver log</translation>
    </message>
    <message>
        <location line="+38"/>
        <source>Open panel</source>
        <translation>Abrir painel</translation>
    </message>
    <message>
        <location line="+3"/>
        <source>Run all backups now</source>
        <translation>Fazer todos os backups agora</translation>
    </message>
    <message>
        <location line="+3"/>
        <source>Open Drive folder</source>
        <translation>Abrir pasta do Drive</translation>
    </message>
    <message>
        <location line="+12"/>
        <location line="+60"/>
        <source>Quit</source>
        <translation>Sair</translation>
    </message>
    <message>
        <location line="+1"/>
        <source>Uploads are in progress. They will be stopped and resumed next time. Quit anyway?</source>
        <translation>Há envios em andamento. Eles serão interrompidos e retomados na próxima vez. Sair mesmo assim?</translation>
    </message>
    <message>
        <location line="+87"/>
        <source>Google access is about to expire</source>
        <translation>O acesso ao Google vai expirar</translation>
    </message>
    <message>
        <location line="+1"/>
        <source>Account &quot;%1&quot; loses access on %2. Click to reconnect (and publish the app in Google Cloud so it stops expiring).</source>
        <translation>A conta &quot;%1&quot; perde o acesso em %2. Clique para reconectar (e publique o app no Google Cloud para não expirar mais).</translation>
    </message>
    <message>
        <location line="+20"/>
        <source>Connection to Google restored</source>
        <translation>Conexão com o Google restabelecida</translation>
    </message>
    <message>
        <location line="+0"/>
        <source>Account &quot;%1&quot; is working again.</source>
        <translation>A conta &quot;%1&quot; voltou a funcionar.</translation>
    </message>
    <message>
        <location line="+32"/>
        <source>Google access expired</source>
        <translation>Acesso ao Google expirou</translation>
    </message>
    <message>
        <location line="+1"/>
        <source>Account &quot;%1&quot; needs to be reconnected. Backups are stopped. Click here to reconnect.</source>
        <translation>A conta &quot;%1&quot; precisa ser reconectada. Os backups estão parados. Clique aqui para reconectar.</translation>
    </message>
    <message>
        <location line="+3"/>
        <location line="+20"/>
        <source>No connection to Google</source>
        <translation>Sem conexão com o Google</translation>
    </message>
    <message>
        <location line="-19"/>
        <source>Could not reach Google Drive (account &quot;%1&quot;). Backups will resume when the connection is back.</source>
        <translation>Não foi possível falar com o Google Drive (conta &quot;%1&quot;). Os backups continuam quando a conexão voltar.</translation>
    </message>
    <message>
        <location line="+4"/>
        <source>Problem with Google Drive</source>
        <translation>Problema com o Google Drive</translation>
    </message>
    <message>
        <location line="+1"/>
        <source>Account &quot;%1&quot;: %2</source>
        <translation>Conta &quot;%1&quot;: %2</translation>
    </message>
    <message>
        <location line="+13"/>
        <source>Access expired: reconnect account &quot;%1&quot;</source>
        <translation>Acesso expirado: reconecte a conta &quot;%1&quot;</translation>
    </message>
    <message>
        <location line="+2"/>
        <source>Problem with account &quot;%1&quot;</source>
        <translation>Problema na conta &quot;%1&quot;</translation>
    </message>
    <message>
        <location line="+89"/>
        <source>Google account changed</source>
        <translation>Conta Google trocada</translation>
    </message>
    <message>
        <location line="+1"/>
        <source>Remote &quot;%1&quot; is now connected to &lt;b&gt;%2&lt;/b&gt; (it was &lt;b&gt;%3&lt;/b&gt;).&lt;br&gt;&lt;br&gt;If that is not what you wanted, use &lt;b&gt;Reconnect&lt;/b&gt; and sign in with %3 in the browser.</source>
        <translation>O remote &quot;%1&quot; agora está conectado a &lt;b&gt;%2&lt;/b&gt; (antes era &lt;b&gt;%3&lt;/b&gt;).&lt;br&gt;&lt;br&gt;Se não era isso, use &lt;b&gt;Reconectar&lt;/b&gt; e, no navegador, entre com %3.</translation>
    </message>
    <message>
        <location line="+13"/>
        <source>  · ✓ own client</source>
        <translation>  · ✓ client próprio</translation>
    </message>
    <message>
        <location line="+0"/>
        <source>  · shared client</source>
        <translation>  · client compartilhado</translation>
    </message>
    <message>
        <location line="+14"/>
        <source>none</source>
        <translation>nenhuma</translation>
    </message>
    <message>
        <location line="+8"/>
        <source>No Google Drive account set up — use &lt;b&gt;Add account&lt;/b&gt; in Settings.</source>
        <translation>Nenhuma conta do Google Drive configurada — use &lt;b&gt;Adicionar conta&lt;/b&gt; nas Configurações.</translation>
    </message>
    <message>
        <location line="+8"/>
        <source>&lt;span style=&quot;color:#188038&quot;&gt;&lt;b&gt;✓ own client ID&lt;/b&gt;&lt;/span&gt; &lt;span title=&quot;%1&quot;&gt;&lt;tt&gt;%2…&lt;/tt&gt;&lt;/span&gt; (&lt;a href=&quot;https://console.cloud.google.com/auth/clients&quot;&gt;check in Google Cloud&lt;/a&gt;)</source>
        <translation>&lt;span style=&quot;color:#188038&quot;&gt;&lt;b&gt;✓ client ID próprio&lt;/b&gt;&lt;/span&gt; &lt;span title=&quot;%1&quot;&gt;&lt;tt&gt;%2…&lt;/tt&gt;&lt;/span&gt; (&lt;a href=&quot;https://console.cloud.google.com/auth/clients&quot;&gt;conferir no Google Cloud&lt;/a&gt;)</translation>
    </message>
    <message>
        <location line="+3"/>
        <source>&lt;span style=&quot;color:#b06000&quot;&gt;&lt;b&gt;rclone&apos;s shared client ID&lt;/b&gt;&lt;/span&gt; (slow; rclone will retire it in 2026)</source>
        <translation>&lt;span style=&quot;color:#b06000&quot;&gt;&lt;b&gt;client ID compartilhado do rclone&lt;/b&gt;&lt;/span&gt; (lento; o rclone vai desativá-lo em 2026)</translation>
    </message>
    <message>
        <location line="+7"/>
        <source>&lt;span style=&quot;color:#188038&quot;&gt;access does not expire&lt;/span&gt;</source>
        <translation>&lt;span style=&quot;color:#188038&quot;&gt;acesso sem prazo de validade&lt;/span&gt;</translation>
    </message>
    <message>
        <location line="+4"/>
        <source>&lt;span style=&quot;color:#d93025&quot;&gt;&lt;b&gt;access expired on %1&lt;/b&gt;&lt;/span&gt;</source>
        <translation>&lt;span style=&quot;color:#d93025&quot;&gt;&lt;b&gt;acesso expirou em %1&lt;/b&gt;&lt;/span&gt;</translation>
    </message>
    <message>
        <location line="+5"/>
        <source>&lt;span style=&quot;color:#b06000&quot;&gt;&lt;b&gt;access expires on %1&lt;/b&gt;&lt;/span&gt; (app in &lt;i&gt;Testing&lt;/i&gt; mode in Google Cloud: publish the app there and reconnect here)</source>
        <translation>&lt;span style=&quot;color:#b06000&quot;&gt;&lt;b&gt;acesso expira em %1&lt;/b&gt;&lt;/span&gt; (app em modo &lt;i&gt;Teste&lt;/i&gt; no Google Cloud: publique o app lá e reconecte aqui)</translation>
    </message>
    <message>
        <location line="+6"/>
        <source>access expiry not known yet (shown at the next token refresh, within 1 h)</source>
        <translation>validade do acesso ainda desconhecida (aparece na próxima renovação do token, em até 1 h)</translation>
    </message>
    <message>
        <location line="+2"/>
        <source>&lt;a href=&quot;#reconnect&quot;&gt;Reconnect&lt;/a&gt;</source>
        <translation>&lt;a href=&quot;#reconnect&quot;&gt;Reconectar&lt;/a&gt;</translation>
    </message>
    <message>
        <location line="+1"/>
        <source>&lt;a href=&quot;#clientid&quot;&gt;Use your own client ID…&lt;/a&gt;</source>
        <translation>&lt;a href=&quot;#clientid&quot;&gt;Usar client ID próprio…&lt;/a&gt;</translation>
    </message>
    <message>
        <location line="+31"/>
        <source>Remove account &lt;b&gt;%1&lt;/b&gt;%2 from Drive Tray?</source>
        <translation>Remover a conta &lt;b&gt;%1&lt;/b&gt;%2 do Drive Tray?</translation>
    </message>
    <message>
        <location line="+2"/>
        <source>Nothing is deleted on Google Drive: only the authorization stored on this computer (in %1/rclone.conf).</source>
        <translation>Nada é apagado no Google Drive: só a autorização guardada neste computador (em %1/rclone.conf).</translation>
    </message>
    <message numerus="yes">
        <location line="+3"/>
        <source>&lt;b&gt;%n automatic backup(s)&lt;/b&gt; use this account and will also be removed (the files stay on the computer and on Drive).</source>
        <translation>
            <numerusform>&lt;b&gt;%n backup automático&lt;/b&gt; usa esta conta e também será removido (os arquivos continuam no computador e no Drive).</numerusform>
            <numerusform>&lt;b&gt;%n backups automáticos&lt;/b&gt; usam esta conta e também serão removidos (os arquivos continuam no computador e no Drive).</numerusform>
        </translation>
    </message>
    <message>
        <location line="+2"/>
        <source>To revoke access on Google&apos;s side too, remove the app afterwards at &lt;a href=&quot;https://myaccount.google.com/permissions&quot;&gt;myaccount.google.com/permissions&lt;/a&gt;.</source>
        <translation>Para cortar o acesso também do lado do Google, depois remova o app em &lt;a href=&quot;https://myaccount.google.com/permissions&quot;&gt;myaccount.google.com/permissions&lt;/a&gt;.</translation>
    </message>
    <message>
        <location line="+2"/>
        <location line="+17"/>
        <source>Delete account</source>
        <translation>Excluir conta</translation>
    </message>
    <message>
        <location line="+10"/>
        <source>Account removed</source>
        <translation>Conta removida</translation>
    </message>
    <message>
        <location line="+0"/>
        <source>&quot;%1&quot; was removed from Drive Tray.</source>
        <translation>&quot;%1&quot; foi removida do Drive Tray.</translation>
    </message>
    <message>
        <location line="+9"/>
        <source>Authorize %1</source>
        <translation>Autorizar %1</translation>
    </message>
    <message>
        <location line="+15"/>
        <source>storage: error (%1)</source>
        <translation>espaço: erro (%1)</translation>
    </message>
    <message>
        <location line="+8"/>
        <source>%1 of %2 used</source>
        <translation>%1 de %2 usados</translation>
    </message>
    <message>
        <location line="+5"/>
        <source>%1 used</source>
        <translation>%1 usados</translation>
    </message>
    <message>
        <location line="+15"/>
        <source>in use now: %1</source>
        <translation>em uso agora: %1</translation>
    </message>
    <message>
        <location line="+21"/>
        <source>Could not mount Drive</source>
        <translation>Não foi possível montar o Drive</translation>
    </message>
    <message>
        <location line="+14"/>
        <source>Could not unmount Drive</source>
        <translation>Não foi possível desmontar o Drive</translation>
    </message>
    <message>
        <location line="+45"/>
        <source>%p% of %1</source>
        <translation>%p% de %1</translation>
    </message>
    <message numerus="yes">
        <location line="+10"/>
        <source>Transferring %n file(s) — %1/s</source>
        <translation>
            <numerusform>Transferindo %n arquivo — %1/s</numerusform>
            <numerusform>Transferindo %n arquivos — %1/s</numerusform>
        </translation>
    </message>
    <message>
        <location line="+1"/>
        <source> — %1 left</source>
        <translation> — falta %1</translation>
    </message>
    <message>
        <location line="+33"/>
        <source>error: %1</source>
        <translation>erro: %1</translation>
    </message>
    <message>
        <location line="+0"/>
        <source>✓ downloaded</source>
        <translation>✓ baixado</translation>
    </message>
    <message>
        <location line="+0"/>
        <source>✓ uploaded</source>
        <translation>✓ enviado</translation>
    </message>
    <message>
        <location line="+35"/>
        <source>Backups paused</source>
        <translation>Backups pausados</translation>
    </message>
    <message>
        <location line="+11"/>
        <source>Checking for changes…</source>
        <translation>Verificando alterações…</translation>
    </message>
    <message>
        <location line="+5"/>
        <source>A backup failed — see the Backups tab</source>
        <translation>Algum backup falhou — veja a aba Backups</translation>
    </message>
    <message>
        <location line="+5"/>
        <source>All up to date</source>
        <translation>Tudo em dia</translation>
    </message>
    <message>
        <location line="+15"/>
        <source>Reconnect &quot;%1&quot;…</source>
        <translation>Reconectar &quot;%1&quot;…</translation>
    </message>
    <message>
        <location line="+3"/>
        <source>Drive Tray — %1</source>
        <translation>Drive Tray — %1</translation>
    </message>
    <message>
        <location line="+3"/>
        <source>Resume backups</source>
        <translation>Retomar backups</translation>
    </message>
    <message>
        <location line="+24"/>
        <source>Archive, admin</source>
        <translation>Pacote, admin</translation>
    </message>
    <message>
        <location line="+0"/>
        <source>Archive</source>
        <translation>Pacote</translation>
    </message>
    <message>
        <location line="+1"/>
        <source>File</source>
        <translation>Arquivo</translation>
    </message>
    <message>
        <location line="+0"/>
        <source>Mirror</source>
        <translation>Espelhar</translation>
    </message>
    <message>
        <location line="+0"/>
        <source>Copy</source>
        <translation>Copiar</translation>
    </message>
    <message>
        <location line="+1"/>
        <source> + PGP</source>
        <translation> + PGP</translation>
    </message>
    <message>
        <location line="+2"/>
        <source>No</source>
        <translation>Não</translation>
    </message>
    <message>
        <location line="+1"/>
        <source>Yes, + every %1 min</source>
        <translation>Sim, + a cada %1 min</translation>
    </message>
    <message>
        <location line="+0"/>
        <source>Yes</source>
        <translation>Sim</translation>
    </message>
    <message>
        <location line="+2"/>
        <source>never</source>
        <translation>nunca</translation>
    </message>
    <message>
        <location line="+3"/>
        <source>Uploading…</source>
        <translation>Enviando…</translation>
    </message>
    <message>
        <location line="+1"/>
        <source>Queued</source>
        <translation>Na fila</translation>
    </message>
    <message>
        <location line="+2"/>
        <source>✓ %1</source>
        <translation>✓ %1</translation>
    </message>
    <message>
        <location line="+0"/>
        <source>✗ %1</source>
        <translation>✗ %1</translation>
    </message>
    <message>
        <location line="+45"/>
        <source>calculating…</source>
        <translation>calculando…</translation>
    </message>
    <message numerus="yes">
        <location line="+5"/>
        <source>%n file(s) on the computer, not counting what is excluded</source>
        <translation>
            <numerusform>%n arquivo no computador, já descontando o que é ignorado</numerusform>
            <numerusform>%n arquivos no computador, já descontando o que é ignorado</numerusform>
        </translation>
    </message>
    <message numerus="yes">
        <location line="+4"/>
        <source>%n folder(s) without read permission were not counted (a backup as administrator reads them)</source>
        <translation>
            <numerusform>%n pasta sem permissão de leitura não entrou na conta (o backup como administrador a lê)</numerusform>
            <numerusform>%n pastas sem permissão de leitura não entraram na conta (o backup como administrador as lê)</numerusform>
        </translation>
    </message>
    <message>
        <location line="+2"/>
        <source>recalculating…</source>
        <translation>recalculando…</translation>
    </message>
    <message>
        <location line="+18"/>
        <location line="+82"/>
        <source>No account</source>
        <translation>Sem conta</translation>
    </message>
    <message>
        <location line="-82"/>
        <location line="+82"/>
        <source>Set up a Google Drive account first (Settings tab).</source>
        <translation>Configure uma conta do Google Drive primeiro (aba Configurações).</translation>
    </message>
    <message numerus="yes">
        <location line="-23"/>
        <source>Stop the automatic backup of %n item(s)? Nothing is deleted from Drive or from the computer.</source>
        <translation>
            <numerusform>Parar o backup automático de %n item? Nada é apagado do Drive nem do computador.</numerusform>
            <numerusform>Parar o backup automático de %n itens? Nada é apagado do Drive nem do computador.</numerusform>
        </translation>
    </message>
    <message>
        <location line="+27"/>
        <source>My Drive</source>
        <translation>Meu Drive</translation>
    </message>
    <message>
        <location line="+1"/>
        <source>Uploading to Drive</source>
        <translation>Enviando para o Drive</translation>
    </message>
    <message numerus="yes">
        <location line="+0"/>
        <source>%n item(s) to &quot;%1&quot;</source>
        <translation>
            <numerusform>%n item para &quot;%1&quot;</numerusform>
            <numerusform>%n itens para &quot;%1&quot;</numerusform>
        </translation>
    </message>
    <message>
        <location line="+9"/>
        <source>Upload folder to Drive</source>
        <translation>Enviar pasta para o Drive</translation>
    </message>
    <message>
        <location line="+5"/>
        <source>Upload files to Drive</source>
        <translation>Enviar arquivos para o Drive</translation>
    </message>
    <message>
        <location line="+53"/>
        <source>Choose an image file that exists.</source>
        <translation>Escolha um arquivo de imagem que exista.</translation>
    </message>
    <message>
        <location line="+7"/>
        <source>Restart uploads</source>
        <translation>Reiniciar envios</translation>
    </message>
    <message>
        <location line="+1"/>
        <source>To apply the performance settings, running uploads will be restarted. Continue?</source>
        <translation>Para aplicar o desempenho, os envios em andamento serão reiniciados. Continuar?</translation>
    </message>
    <message>
        <location line="+42"/>
        <source>You can close this window (Enter).</source>
        <translation>Pode fechar esta janela (Enter).</translation>
    </message>
</context>
<context>
    <name>QObject</name>
    <message>
        <location filename="../backupmanager.cpp" line="-195"/>
        <source>disk almost full (less than 2 GB free) with the archive at %1 MB; archiving stopped — check what goes into the backup (Include only / Exclude)</source>
        <translation>disco quase cheio (menos de 2 GB livres) com o pacote em %1 MB; empacotamento interrompido — confira o que entra no backup (Incluir só / Ignorar)</translation>
    </message>
    <message>
        <location filename="../dialogs.cpp" line="-65"/>
        <source>error: %1</source>
        <translation>erro: %1</translation>
    </message>
    <message>
        <location filename="../mainwindow.cpp" line="-1556"/>
        <source>%1 s</source>
        <translation>%1 s</translation>
    </message>
    <message>
        <location line="+1"/>
        <source>%1 min</source>
        <translation>%1 min</translation>
    </message>
    <message>
        <location line="+1"/>
        <source>%1 h %2 min</source>
        <translation>%1 h %2 min</translation>
    </message>
    <message>
        <location line="+18"/>
        <source>My Drive</source>
        <translation>Meu Drive</translation>
    </message>
</context>
<context>
    <name>RcloneService</name>
    <message>
        <location filename="../service.cpp" line="+66"/>
        <source>rclone-drive program not found.</source>
        <translation>Programa rclone-drive não encontrado.</translation>
    </message>
    <message>
        <location line="+38"/>
        <source>Failed to start rclone-drive.</source>
        <translation>Falha ao iniciar o rclone-drive.</translation>
    </message>
    <message>
        <location line="+19"/>
        <source>rclone-drive did not respond.</source>
        <translation>O rclone-drive não respondeu.</translation>
    </message>
    <message>
        <location line="+25"/>
        <source>rclone-drive exited (code %1%2). See the log.</source>
        <translation>O rclone-drive terminou (código %1%2). Veja o log.</translation>
    </message>
    <message>
        <location line="+2"/>
        <source>, crashed</source>
        <translation>, falha</translation>
    </message>
</context>
<context>
    <name>RemoteFolderDialog</name>
    <message>
        <location filename="../dialogs.cpp" line="-49"/>
        <source>Choose a Drive folder (%1)</source>
        <translation>Escolher pasta no Drive (%1)</translation>
    </message>
    <message>
        <location line="+4"/>
        <source>My Drive root (new folders are created on upload)</source>
        <translation>raiz do Meu Drive (pastas novas são criadas no envio)</translation>
    </message>
    <message>
        <location line="+2"/>
        <source>My Drive</source>
        <translation>Meu Drive</translation>
    </message>
    <message>
        <location line="+21"/>
        <source>Folder:</source>
        <translation>Pasta:</translation>
    </message>
    <message>
        <location line="+14"/>
        <source>loading…</source>
        <translation>carregando…</translation>
    </message>
</context>
<context>
    <name>VersionsDialog</name>
    <message>
        <location line="+111"/>
        <source>Version history — %1</source>
        <translation>Histórico de versões — %1</translation>
    </message>
    <message>
        <location line="+3"/>
        <source>Version from</source>
        <translation>Versão de</translation>
    </message>
    <message>
        <location line="+0"/>
        <source>Size</source>
        <translation>Tamanho</translation>
    </message>
    <message>
        <location line="+0"/>
        <source>Uploaded by</source>
        <translation>Enviada por</translation>
    </message>
    <message>
        <location line="+0"/>
        <source>Note</source>
        <translation>Observação</translation>
    </message>
    <message>
        <location line="+4"/>
        <source>Loading…</source>
        <translation>Carregando…</translation>
    </message>
    <message>
        <location line="+3"/>
        <source>Google Drive keeps previous versions for 30 days (or up to 100 versions). Restoring uploads the chosen version as the newest one; no version is deleted.</source>
        <translation>O Google Drive guarda as versões anteriores por 30 dias (ou até 100 versões). Restaurar envia a versão escolhida como a mais nova; nenhuma versão é apagada.</translation>
    </message>
    <message>
        <location line="+5"/>
        <source>Download this version…</source>
        <translation>Baixar esta versão…</translation>
    </message>
    <message>
        <location line="+1"/>
        <source>Restore this version</source>
        <translation>Restaurar esta versão</translation>
    </message>
    <message>
        <location line="+1"/>
        <source>Open in browser</source>
        <translation>Abrir no navegador</translation>
    </message>
    <message>
        <location line="+1"/>
        <source>Close</source>
        <translation>Fechar</translation>
    </message>
    <message>
        <location line="+35"/>
        <source>Could not read the history: %1</source>
        <translation>Não foi possível ler o histórico: %1</translation>
    </message>
    <message>
        <location line="+17"/>
        <source>current version</source>
        <translation>versão atual</translation>
    </message>
    <message>
        <location line="+1"/>
        <source>kept forever</source>
        <translation>guardada para sempre</translation>
    </message>
    <message numerus="yes">
        <location line="+10"/>
        <source>%n version(s).</source>
        <translation>
            <numerusform>%n versão.</numerusform>
            <numerusform>%n versões.</numerusform>
        </translation>
    </message>
    <message>
        <location line="+18"/>
        <source>Save version as</source>
        <translation>Salvar versão como</translation>
    </message>
    <message>
        <location line="+2"/>
        <source>Downloading…</source>
        <translation>Baixando…</translation>
    </message>
    <message>
        <location line="+6"/>
        <source>Saved to %1</source>
        <translation>Salva em %1</translation>
    </message>
    <message>
        <location line="+0"/>
        <location line="+33"/>
        <location line="+12"/>
        <source>Error: %1</source>
        <translation>Erro: %1</translation>
    </message>
    <message>
        <location line="-34"/>
        <source>That is already the current version.</source>
        <translation>Essa já é a versão atual.</translation>
    </message>
    <message>
        <location line="+3"/>
        <source>Restore version</source>
        <translation>Restaurar versão</translation>
    </message>
    <message>
        <location line="+1"/>
        <source>Upload the version from %1 as the current version of &quot;%2&quot;?

The current version stays in the history.</source>
        <translation>Enviar a versão de %1 como a versão atual de &quot;%2&quot;?

A versão atual continua no histórico.</translation>
    </message>
    <message>
        <location line="+10"/>
        <source>Downloading the version…</source>
        <translation>Baixando a versão…</translation>
    </message>
    <message>
        <location line="+11"/>
        <source>Uploading as the current version…</source>
        <translation>Enviando como versão atual…</translation>
    </message>
    <message>
        <location line="+14"/>
        <source>Version restored.</source>
        <translation>Versão restaurada.</translation>
    </message>
</context>
</TS>
