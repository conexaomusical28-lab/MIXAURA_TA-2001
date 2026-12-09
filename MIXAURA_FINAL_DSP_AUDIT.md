# MIX AURA AUTO TUNE 007 — Auditoria DSP final

- **Data:** 2026-12-09
- **Branch de trabalho:** `audit/mixaura-full-audio`
- **Base:** commit `2340d7f`
- **Commit publicado:** `6262376` (código final validado no Windows CI)
- **Resultado:** **Build/CTest/pluginval Windows e pacote VST3+Standalone aprovados; FL Studio e validações auditivas ainda pendentes.**

## Quadro final de status

| Etapa | Status | Evidência / limite |
|---|---|---|
| Build Release Linux, VST3/Standalone | **APROVADO** | Build anterior desta auditoria gerou os binários Linux; não são artefatos Windows. |
| Build Release Windows x64, MSVC 2022 | **APROVADO (commit `6262376`)** | Run [48214041179](https://github.com/conexaomusical28-lab/MIXAURA_TA-2001/actions/runs/48214041179) configurou e compilou VST3, Standalone e testes com MSVC 19.44.35230; sem warnings de compilação no log final. |
| CTest Windows | **APROVADO (commit `6262376`)** | 5/5 testes passaram, em 26,68 s. |
| pluginval Windows | **APROVADO (commit `6262376`)** | Strictness 5: SUCCESS; editor, processamento (44,1/48/96 kHz; blocos 64–1024), estado, automação e buses passaram. |
| Pacote Win64 VST3 + Standalone | **APROVADO (run `48214041179`)** | ZIP e manifesto SHA-256 gerados; contém plugin, Standalone, instalador `.bat`, manual, presets e este relatório. Não é instalador MSI. |
| Licença estática no Windows CI | **APROVADO** | 13/13 verificações passaram; não foi feita chamada real ao servidor. |
| CTest, PyTest e pluginval Linux | **APROVADO (execução anterior)** | CTest 5/5, PyTest 4/4 por gravação e pluginval strictness 5, conforme os resultados detalhados abaixo. |
| PyTest na repetição desta publicação | **PENDENTE** | Os quatro casos foram descobertos, mas ignorados porque `MIXAURA_SOURCE_WAV` não está definido e os originais não estão no checkout. |
| Buffers, taxas, latência do motor e segurança realtime exercitados | **APROVADO** | 32 combinações de buffer/taxa; medições e limites descritos abaixo. |
| Presets em renders offline | **APROVADO** | Os 18 presets alteraram o sinal e não houve clipping nos dois arquivos. Isso não comprova qualidade subjetiva nem o comportamento de cada controle em DAW. |
| Rebuild Windows após correção dos warnings | **APROVADO** | Run `48214041179` recompilou o commit `6262376`; o build log não contém warnings ou erros. |
| FL Studio/PDC em host | **PENDENTE** | Não executado; pluginval não substitui DAW e o relatório de latência do plugin antes da preparação foi 0. |
| Escuta crítica e validação especializada de formantes | **PENDENTE** | Os WAVs foram medidos, mas não houve escuta humana nem análise dedicada de formantes. |
| Serviço HTTPS e licença real | **PENDENTE** | Revisão estática do cliente passou; não foi feita chamada real ao servidor nem teste de licença de comprador. |
| Workflow Windows na branch remota | **APROVADO** | Run `48214041179` terminou com conclusão `success` no commit `6262376`; logs e artefatos estão disponíveis no GitHub Actions. |

Na tentativa local desta etapa, CMake Tools não conseguiu configurar o
projeto e não descobriu targets nem testes; o painel de diagnósticos não
retornou erros CMake. A validação Windows foi então executada no runner real
`windows-2022` por GitHub Actions. A revisão estática do licenciamento foi
repetida localmente e no CI, com **13/13 checks aprovados**. O runner PyTest
repetido encontrou quatro casos,
mas marcou **4 skipped** por ausência do original WAV exigido; isso não é um
resultado de sucesso de processamento nem altera o registro da execução
anterior descrita neste relatório. O primeiro build Windows detectou quatro
warnings C4244 em coordenadas da interface; foram corrigidos com conversões
explícitas e o segundo build, no commit `6262376`, passou sem warnings.

## Resumo

O projeto completo foi extraído do ZIP anexado para a árvore deste workspace,
sem criar um projeto paralelo. A auditoria encontrou e corrigiu bloqueios de
compilação e de teste. O build Release local gerou VST3 e Standalone **Linux
x86_64**; depois, o GitHub Actions compilou os alvos **Windows x64** e gerou
um ZIP contendo o VST3 e Standalone, validado pelo pluginval Windows.

O `TuneEngine` foi exercitado com os dois áudios fornecidos e com os 18 presets.
Foram produzidas quatro comparações WAV e dois CSVs com medidas de cada preset.
Os originais permaneceram somente leitura.

**Ainda não é aprovação final para uso no FL Studio:** a compilação, CTest e
pluginval Windows passaram, mas o plugin não foi aberto no FL Studio. O pacote
contém VST3 e Standalone Windows x64, além de um instalador em lote, não um MSI.
O áudio real foi processado diretamente pelo `TuneEngine`, não por uma instância
do plugin carregada numa DAW. Não houve avaliação auditiva humana nem consulta
real ao servidor de licenças.

## Publicação e inventário

O projeto está publicado em
`conexaomusical28-lab/MIXAURA_TA-2001`, branch `audit/mixaura-full-audio`,
commit `6262376`. A árvore remota contém **53 arquivos**: 27 arquivos em
`Source/` (DSP, detecção/correção de pitch, interface, parâmetros, presets,
processador e licença), sete fontes de testes, o workflow Windows, CMake,
scripts, recursos, instaladores e documentação. `CMakeLists.txt`,
`Source/PluginProcessor.cpp` e `.github/workflows/build-windows.yml` foram
confirmados via GitHub API.

A varredura de publicação não encontrou padrões conhecidos de chaves privadas,
tokens ou credenciais; os 13 checks estáticos de licenciamento também passaram.
Isso não é garantia contra todo formato desconhecido de segredo. **Nenhum WAV,
MP4 ou CSV derivado de gravações foi publicado.** Esses dados, caches locais e
resultados de teste ignorados continuam preservados no workspace. O workflow
não os inclui nos artefatos do Actions.

## Problemas encontrados e correções

1. **Dependências JUCE ausentes no ambiente Linux:** a primeira configuração
   falhou por falta de cabeçalhos Xrandr/ALSA/OpenGL. Instalei dependências do
   sistema e a configuração CMake/JUCE 8.0.4 passou. Nenhuma dependência foi
   adicionada ao projeto por esse motivo.
2. **Identificador de bundle inválido:** JUCE alertava que o bundle ID derivado
   de `"Mix Aura"` continha espaços. Adicionei `BUNDLE_ID
   "com.mixaura.autotune007"` em [CMakeLists.txt](./CMakeLists.txt).
3. **Cliente de licença não compilava com JUCE 8.0.4:** faltavam includes dos
   módulos `juce_events` e `juce_cryptography`, o módulo de criptografia não
   estava explicitamente ligado e `juce::var::boolValue()` não existe nessa
   versão. Corrigi includes/link e usei conversão booleana suportada em
   [RemoteLicenseClient.cpp](./Source/Licensing/RemoteLicenseClient.cpp) e
   [RemoteLicenseClient.h](./Source/Licensing/RemoteLicenseClient.h).
4. **Teste realtime não compilava:** o include de `TuneEngine.h` apontava para
   um diretório de include inexistente. Corrigido em
   [RealtimeSafetyTest.cpp](./tests/RealtimeSafetyTest.cpp).
5. **Cobertura das combinações de buffer insuficiente:** ampliei o teste
   realtime para os oito tamanhos pedidos nas quatro taxas, medindo alocações,
   valores finitos, clipping, continuidade, alinhamento estéreo e impulso na
   latência correspondente.
6. **Sem teste offline dos arquivos fornecidos:** adicionei
   [AudioFileRender.cpp](./tests/AudioFileRender.cpp), um renderer externo ao
   callback, e [test_rendered_audio.py](./tests/test_rendered_audio.py). Ele
   rejeita NaN/Inf antes da escrita, preserva duração/canais/taxa e verifica
   saídas e métricas dos 18 presets.

Não alterei o algoritmo de pitch/formantes: os testes DSP existentes passaram,
e não encontrei evidência mensurada que justificasse uma alteração sonora
arriscada. Isso **não** equivale a uma avaliação subjetiva de qualidade.

## Compilação e validação de plugin

| Item | Resultado |
|---|---|
| CMake / C++17 / JUCE | Configurado com JUCE 8.0.4; Release. |
| Build Linux | **Aprovado:** SharedCode, VST3, Standalone, renderer e testes compilaram. |
| VST3 produzido | `MIX AURA AUTO TUNE 007.vst3`, bundle ELF x86_64 Linux. |
| Standalone produzido | Executável ELF x86_64 Linux. |
| CTest | **5/5 aprovados**, 23,96 s na execução final. |
| PyTest — WAV fornecido | **4/4 aprovados.** |
| PyTest — MP4 decodificado | **4/4 aprovados.** |
| pluginval Linux | **Strictness 5: SUCCESS**, incluindo abertura fria/quente, editor, processamento, estado, automação e buses. Rodou em Xvfb. |
| VS 2022 / Windows x64 | **Aprovado:** Visual Studio 2022 / MSVC 19.44.35230, Release x64; VST3, Standalone e testes construídos no run `48214041179`. |
| CTest Windows | **5/5 aprovados**, 26,68 s. |
| pluginval Windows | **Strictness 5: SUCCESS** no VST3 x64; a subverificação SDK VST3 foi ignorada porque o caminho do validador SDK não foi configurado. |
| ZIP Windows | **Gerado:** VST3, Standalone, instalador `.bat`, manual, presets e relatório; manifesto SHA-256 separado no artefato CI. |
| FL Studio / PDC | **Pendente:** não há FL Studio neste ambiente. |

O pluginval Linux executou seus casos de áudio em 44,1/48/96 kHz e buffers
64–1024. A mensagem “Reported latency: 0” aparece na consulta de informações
antes da preparação de áudio; a latência após `prepareToPlay()` foi verificada
separadamente por impulso no motor, abaixo. O pluginval Windows também reportou
latência 0 na consulta de informações pré-preparação; não mediu PDC em host.
Nenhuma execução de pluginval, Linux ou Windows, substitui o teste de latência
e compensação no FL Studio.

## CTest, buffers, taxas e tempo real

O teste ampliado percorreu cada um dos buffers **16, 32, 64, 128, 256, 512,
1024 e 2048 samples** em **44.100, 48.000, 88.200 e 96.000 Hz** (32 combinações).

Em todas as combinações, o teste do motor encontrou:

- zero alocações C++ observadas após `prepare()`, inclusive em `setSettings()`;
- nenhuma saída NaN/Inf ou clipping;
- canais estéreo idênticos para entrada idêntica;
- maior salto de saída de aproximadamente **1,03×** o maior salto de entrada;
- impulso seco alinhado à latência reportada pelo motor.

| Taxa | Latência medida/reportada | Atraso |
|---:|---:|---:|
| 44.100 Hz | 1809 samples | 41,02 ms |
| 48.000 Hz | 1968 samples | 41,00 ms |
| 88.200 Hz | 3610 samples | 40,93 ms |
| 96.000 Hz | 3928 samples | 40,92 ms |

O teste de transição de licença/bypass mediu salto de fronteira **0,00573**;
os caminhos seco com licença inativa e bypass processado mantiveram a mesma
latência. O teste de qualidade sintética mediu, num ensaio de 10 s estéreo a
48 kHz, **4,8% de um core** sem sanitizers; um ensaio instrumentado com
sanitizers mediu 14,6%, que não deve ser comparado à carga normal.

**Limite da garantia de realtime:** o contador de alocações observa o
`TuneEngine` e seu caminho de processamento; a ausência de rede/disco/locks em
`processBlock()` foi revisada estaticamente e pluginval exerceu o plugin. Não
foi executado ThreadSanitizer nem um host Windows instrumentado.

## Testes DSP e sanitizers

- **CTest `AutoTune007DSP`:** passou em 44,1/48/96 kHz, correção de notas,
  escalas, range, vibrato, quantidade, formante, MIDI target e key detection.
- **CTest `AutoTune007Audio`:** passou nos cenários sintéticos de voz masculina
  e feminina, notas de 84–940 Hz, continuidade, respiração, clipping, mudança
  de pitch, bypass e transientes.
- **CTest `AutoTune007Realtime`:** passou no grid de buffers/taxas e nos testes
  de alocação, latência e transição.
- **CTest `AutoTune007Presets`:** passou nas verificações de nomes, faixas e
  presença do catálogo.
- **CTest `AutoTune007RemoteLicenseSecurity`:** passou.
- **AddressSanitizer + UndefinedBehaviorSanitizer:** `AudioQualityTest` passou
  sem relatório de erro. ThreadSanitizer não foi executado.

O CTest totalizou **5/5 testes aprovados**. Não foram desativados testes.

## Áudios fornecidos: análise e comparação

### Metadados e F0 exploratório

| Original | Duração | Taxa/canais/formato | Medidas F0 do YIN do projeto* |
|---|---:|---|---|
| `Projeto novo - Voz_Áudio.wav` | 105,000 s | 44,1 kHz, estéreo, PCM 16-bit | 8.187 quadros confiáveis; p10/mediana/p90 **131,7/150,2/175,0 Hz** |
| `WhatsApp Audio 2026-12-08 at 07.02.43.mp4` | 143,174 s no contêiner | AAC, 44,1 kHz, estéreo; profundidade PCM não aplicável ao AAC | Decodificado em arquivo temporário PCM 16-bit; 143,128 s; 12.329 quadros confiáveis; **120,8/136,7/156,1 Hz** |

*Candidatos do YIN com confiança ≥0,8; não são ground truth. Não classificam
com segurança fala/canto, gênero, vibrato ou notas musicais e podem conter
harmônicos/trechos não vocais. Não foi fornecida tonalidade; usei escala
cromática como referência neutra, sem inferir key.

Hashes SHA-256 dos originais antes/depois da execução foram idênticos:

- WAV: `6859790233a15acb0620d220845be182b227b5691e23f8bebf0cc4a36b0bbc03`
- MP4: `8f13de48958043aefbe280bc448627acedc40a815788854a0004946b99be818f`

### A/B/C

**B natural:** escala cromática, Speed 60 ms, Transition 120 ms, Amount 80%,
Humanize 50%, Vibrato ligado.
**C rápida/agressiva:** escala cromática, Speed 0 ms, Transition 0 ms, Amount
100%, Humanize 0%, Vibrato desligado.
Os arquivos de saída foram alinhados removendo a latência medida; duração,
taxa e canais foram preservados.

| Gravação/condição | RMS saída | Pico | Máximo salto entre amostras | Amostras em clipping | F0 p10/mediana/p90 (Hz) |
|---|---:|---:|---:|---:|---:|
| WAV original | 0,070180 | 0,685455 | 0,265808 | 0 | 131,7 / 150,2 / 175,0 |
| WAV B natural | 0,069749 | 0,679253 | 0,265674 | 0 | 132,3 / 150,8 / 175,6 |
| WAV C rápida | 0,068798 | 0,676536 | 0,265660 | 0 | 131,0 / 150,6 / 174,7 |
| MP4 decodificado original | 0,039731 | 0,541351 | 0,455566 | 0 | 120,8 / 136,7 / 156,1 |
| MP4 B natural | 0,038905 | 0,516941 | 0,455566 | 0 | 121,9 / 137,1 / 155,3 |
| MP4 C rápida | 0,038109 | 0,492442 | 0,455566 | 0 | 123,3 / 138,5 / 155,7 |

Os saltos máximos não aumentaram em relação aos originais neste medidor. Isso
não substitui ouvir consoantes, vibrato e transições; nenhuma avaliação auditiva
foi feita. A faixa de F0 semelhante entre entrada/saída não mede precisão de
nota corrigida porque não existe tonalidade alvo informada.

Foram gerados localmente quatro WAVs de comparação e dois CSVs de métricas em
`test_audio/provided_voice/`. Esses arquivos e os WAVs de teste permanecem
preservados no workspace, mas não são publicados: contêm áudio vocal e dados
derivados das gravações fornecidas. O `.gitignore` também exclui caches e
saídas locais do build.

O MP4 original foi decodificado apenas para `/tmp`; não foi sobrescrito nem
adicionado ao projeto.

## Presets — resultados individuais

Cada um dos 18 presets foi mapeado aos campos de `TuneSettings` usados pela
interface e aplicado às duas gravações, mantendo a escala cromática. O teste
verifica mudança mensurável frente à entrada e zero clipping; `ΔRMS` abaixo é a
RMS da diferença entrada/saída, em escala PCM normalizada. Não representa nota
alvo ou qualidade subjetiva.

| Preset | ΔRMS WAV | ΔRMS MP4 |
|---|---:|---:|
| Vocal Perfeito | 0,097281 | 0,053620 |
| Natural Suave | 0,099920 | 0,053025 |
| Pop Moderno | 0,098538 | 0,052702 |
| Balada | 0,100161 | 0,053227 |
| Rap Melódico | 0,097431 | 0,053104 |
| Hard Tune (Trap) | 0,097377 | 0,052720 |
| Matuê — Trap Espacial | 0,097898 | 0,052556 |
| Teto — Trap Melódico | 0,099069 | 0,052872 |
| Will — Funk BH | 0,098908 | 0,052464 |
| MC PH — Funk/Trap | 0,099167 | 0,052696 |
| MC Livinho — Funk Melody/R&B | 0,099097 | 0,052362 |
| Veigh — Trap Suave | 0,099679 | 0,054071 |
| WIU — Trap Escuro | 0,097818 | 0,053237 |
| KayBlack — Trap/R&B | 0,100782 | 0,052914 |
| L7nnon — Rap Melódico | 0,098282 | 0,052808 |
| MC Cabelinho — Funk/Trap | 0,098197 | 0,052882 |
| Orochi — Trap/Rap Firme | 0,098481 | 0,052796 |
| Sidoka — Trap Fluido | 0,100577 | 0,052778 |

Todas as linhas registraram mudança de saída e zero clipping. Isso confirma
que os valores dos presets chegam ao motor e alteram o sinal nesses exemplos;
não valida reprodução de estilo, formantes, ou resultado musical final.

## Licenciamento e estado de segurança

O código preserva o cliente remoto HTTPS existente. Os 13 checks estáticos
passaram: endpoints HTTPS restritos, redirects desativados, operação de rede e
arquivo fora do callback, estado de autorização atômico, armazenamento Windows
via DPAPI e ausência de Faaze SDK/credenciais privadas no source examinado.

Não fiz ativação ou consulta real ao serviço: não foram fornecidas credenciais
de comprador. DPAPI e persistência não foram exercitados em Windows. A
integração é com o intermediário remoto documentado; não validei o servidor ou
licenças individuais online.

## Pendências para aprovação de release

1. Abrir o VST3 no FL Studio em Windows e testar interface, controles, presets,
   reprodução/gravação e estabilidade.
2. Medir latência e confirmar PDC no FL Studio nos modos processado, bypass e
   licenciamento; o pluginval não cobre essa medição de host.
3. Fazer escuta crítica A/B/C e avaliação vocal especializada de consoantes,
   notas sustentadas, vibrato e timbre/formantes.
4. Executar PyTest com o original WAV configurado; nesta etapa os quatro casos
   foram skipped porque a gravação original não está presente no checkout.
5. Testar ativação/validação HTTPS real e persistência de licença em Windows
   com licença de teste autorizada. Os checks atuais são estáticos.

**Conclusão:** as correções de compilação foram aplicadas; DSP, buffers,
latência do motor, renders offline, presets, sanitizers, build Windows, CTest
Windows e pluginval Windows passaram nas verificações listadas. O pacote
Win64 foi gerado, mas o produto continua **não aprovado como validado no FL
Studio** até resolver as pendências acima.
