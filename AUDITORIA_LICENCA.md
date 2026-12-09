# Auditoria do licenciamento HTTPS — Mix Aura Auto Tune 007

## Alterações aplicadas ao cliente JUCE
- Removida a dependência CMake `faaze_juce` e a referência a `faaze::License`.
- Removido o cabeçalho legado de integração direta, que continha a chave pública, o e-mail do proprietário e identificadores da loja/produto.
- Implementado `RemoteLicenseClient` usando os endpoints já existentes `https://dj9qhhmm8u.zite.so/api/licenseActivate` e `/api/licenseValidate`.
- A requisição POST usa o envelope `{"inputs": {...}}` exigido pela rota pública do servidor. Campos: `email`, `key`, `deviceId` e `deviceName` na ativação; `email`, `key` e `deviceId` na revalidação.
- A tela de ativação agora pede e-mail de compra e chave individual; nenhum e-mail de proprietário está fixado no binário.
- O cliente aceita autorização somente quando o servidor responde HTTP 2xx com `ok: true`. Não confia em resposta local nem usa payload/assinatura de lease para ativação offline.
- E-mail e chave são guardados cifrados por Windows DPAPI no perfil do usuário e enviados ao servidor para revalidação ao iniciar e a cada cinco minutos.
- Sem validação remota confirmada, a licença permanece inativa e o motor utiliza o caminho seco.
- `processBlock()` continua lendo somente o snapshot `std::atomic<bool>`.

## Verificação do servidor existente
- O endereço base do app foi obtido do runtime do app Mix Aura publicado/configurado: `https://dj9qhhmm8u.zite.so`.
- A rota `OPTIONS https://dj9qhhmm8u.zite.so/api/licenseActivate` respondeu HTTP 204 e anunciou `POST`, confirmando que a rota pública responde. Não foi enviada chave falsa nem requisição de ativação de teste, para evitar registrar tentativa fictícia no banco de licenças.
- O contrato dos endpoints foi conferido nos arquivos existentes do app: `licenseActivate.functions.ts`, `licenseValidate.functions.ts` e `src/routes/api/$endpoint.ts`.
- O backend não foi alterado.

## Resultado da varredura do pacote-fonte
- Teste automatizado `tests/remote_license_security_check.py`: 13/13 verificações estáticas aprovadas.
- Varredura complementar não encontrou a chave pública anteriormente fornecida, e-mail fixo do proprietário, SDK Faaze, App Keys, API Keys, Signing Seeds, chaves privadas PEM ou artefatos binários compilados no pacote-fonte.
- A única configuração remota constante no cliente é o endereço HTTPS público dos endpoints de ativação e revalidação; URL pública não é credencial.
- O identificador do dispositivo é um valor aleatório local, não uma chave de acesso. O e-mail e a chave individual fornecidos pelo comprador são dados de ativação de runtime e, no Windows, ficam armazenados pelo DPAPI no perfil desse usuário; não estão embutidos nos arquivos distribuídos.

## Validações pendentes
- Compilar o VST3 Windows x64 após as alterações.
- Testar ativação com uma licença real, revalidação e revogação.
- Verificar DPAPI em uma instalação Windows limpa.
- Testar ausência de conexão e retomada do serviço.
- Inspecionar o binário compilado com ferramenta de strings/secret scan.

Esta auditoria é estática para o código JUCE mais uma verificação HTTP OPTIONS ao endpoint. Ela não afirma que a ativação real foi testada nem que o VST3 foi compilado.
