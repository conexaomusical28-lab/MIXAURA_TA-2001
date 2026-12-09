# Licenciamento remoto — Mix Aura Auto Tune 007

## Arquitetura do plugin
- O plugin JUCE comunica-se exclusivamente com o servidor intermediário Mix Aura existente por HTTPS.
- Endpoints utilizados: `/api/licenseActivate` e `/api/licenseValidate` no domínio público `dj9qhhmm8u.zite.so`.
- O servidor valida e-mail, chave individual, situação da licença e limite de computadores. O plugin não consulta diretamente a Faaze.
- Nenhuma App Key, API Key, Signing Seed, chave pública/privada Faaze, senha mestra ou credencial administrativa é compilada no plugin.
- A resposta do servidor é recebida exclusivamente por HTTPS com validação TLS do sistema operacional; redirecionamentos HTTP não são seguidos.
- A validação é online. Sem resposta válida do servidor, o plugin permanece em bypass seco. Não há autorização offline por lease local.

## Ativação
1. Abra o plugin e informe o e-mail usado na compra e a chave individual de licença.
2. O cliente JUCE envia esses dados ao endpoint HTTPS de ativação fora da thread de áudio.
3. O servidor intermediário valida a licença e o dispositivo e responde com `ok`, `code` e `message`.
4. O plugin guarda e-mail e chave cifrados pelo Windows DPAPI no perfil do usuário, para revalidar online nas próximas inicializações. A chave não é gravada em texto puro.
5. A autorização é revalidada no servidor ao abrir o plugin e periodicamente enquanto a instância estiver ativa.

## Segurança e tempo real
- Requisições HTTP e operações de arquivo/DPAPI executam exclusivamente na thread de licenciamento.
- `processBlock()` lê apenas `std::atomic<bool>`; não executa rede, disco, criptografia ou locks.
- O identificador do computador é aleatório, persistido no perfil do usuário e enviado como hash hexadecimal de 64 caracteres.
- Credenciais Faaze, segredos de assinatura e credenciais de administrador permanecem no backend já existente; este pacote contém apenas o cliente JUCE.
- Os arquivos-fonte do backend não são copiados para o pacote do plugin e não foram modificados nesta tarefa.

## Limitação de conectividade
Esta versão exige conexão com a internet para confirmar a licença na inicialização e durante as revalidações. Se o servidor estiver indisponível, a autorização não é confirmada e o plugin permanece em bypass seco até uma nova validação bem-sucedida.
