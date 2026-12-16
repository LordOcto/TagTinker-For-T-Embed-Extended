# TagTinker para LilyGo T-Embed CC1101

[English](../README.md) | [Français](README.fr.md) | [Español](README.es.md) | [Italiano](README.it.md) | **Português** | [Deutsch](README.de.md)

Port do [TagTinker](https://github.com/i12bp8/TagTinker) (Flipper Zero, GPL-3.0) para o
**LilyGo T-Embed CC1101** (ESP32-S3). Envia imagens BMP para tags eletrónicas de prateleira (ESL)
por infravermelhos **que lhe pertencem**. Protocolo: investigação de
[furrtek](https://www.furrtek.org/?a=esl).

> **Utilização**: apenas nos seus próprios tags. Não modifique os de uma loja nem interfira com a
> infraestrutura de terceiros. Em muitos tags, retirar a pilha apaga a programação: o tag fica
> inutilizável.

O CC1101 (rádio sub-GHz) **não** é usado: o TagTinker funciona por infravermelhos, através do LED IR
da placa (GPIO 2).

## Obter o .bin (sem instalar nada)

1. Crie um repositório no GitHub (gratuito) e envie **todo o conteúdo** desta pasta, incluindo a
   pasta oculta `.github`.
2. Separador **Actions** → workflow *Build firmware* → aguarde o fim (3 a 6 min da primeira vez).
3. Abra a execução → **Artifacts** → `tagtinker-tembed` → dois ficheiros:
   - `TagTinker-T-Embed-V<versão>.bin`: **o que se copia para o cartão SD** para o seu Launcher.
   - `TagTinker-T-Embed-V<versão>-Full.bin`: imagem completa para gravar no endereço `0x0`
     (esptool / ferramenta web), apenas se quiser substituir o firmware.

Alternativa local: instale o PlatformIO e execute `pio run -e t-embed-cc1101`; o binário fica em
`.pio/build/t-embed-cc1101/TagTinker-T-Embed-V<versão>.bin`. Veja «Desenvolvimento» mais abaixo.

## Utilização

1. Prepare uma imagem com a ferramenta web do TagTinker: <https://i12bp8.github.io/TagTinker/>
   (escolha o perfil do seu tag e transfira o BMP).
2. Copie o BMP para `/tagtinker/dropped/` no cartão SD (FAT32, SanDisk ≤ 32 GB recomendado pela
   LilyGo; a pasta é criada no primeiro acesso).
3. No T-Embed:
   - **Gestão de tags**: guardar até 5 perfis, escolher o perfil ativo, adicionar um código de
     barras (1 letra + 16 dígitos), mudar o nome ou apagar um perfil. Os perfis ficam na memória NVS.
   - **Enviar uma imagem BMP** → escolha o ficheiro → escolha o Tag (ignorado se tiver apenas um) → página (0-7) → clique para enviar.
   - **Criar conteúdo → Código QR**: uma lista com *Novo código QR*, um código de demonstração
     (leva a este projeto) e até 8 códigos guardados. Escreva um texto ou uma ligação com o
     teclado (até 100 carateres; a tecla no canto inferior direito alterna entre maiúsculas e
     minúsculas), verifique a pré-visualização e clique para as ações: enviar, guardar, editar o
     texto, apagar. Ao enviar, escolha o Tag e a página; o código é desenhado a preto sobre
     branco, o maior possível para esse tag, com pelo menos 2 píxeis por módulo. Um texto
     demasiado longo para o tag é recusado.
   - **Definições → Opções de LED**:
     - *Cor*: 9 cores + «Personalizada» (Vermelho/Verde/Azul em passos de 5). **Pré-visualização em
       direto**: os LED mudam enquanto percorre a lista; pressão longa = cancelar e restaurar.
     - *Brilho*: 0–100 % (0 % = LED apagados, também durante o envio).
     - *Opções de efeito*: perfil (fixo, arco-íris animado, pulso, cometa, scanner, respiração, com
       pré-visualização em direto) e velocidade 1–10.
     - *Carregamento LED*: animação durante o envio de uma imagem: LED apagados, **piscar** enquanto
       o tag acorda, **barra** que se acende LED a LED durante os dados e **3 pulsos** no fim. Cor
       ajustável (verde por predefinição), pode ser desativada, com *Pré-visualizar animação* para a
       ver sem enviar nada.
     As definições ficam na memória NVS. O GPIO15 permanece ativo porque também alimenta o CC1101 e
     o amplificador de áudio.
   - Coloque o LED IR **muito perto** da janela IR do tag. O botão cancela o envio.

Controlos: **rodar** = escolher / mudar um valor, **clique** = confirmar, **pressão longa** = voltar.

## O que está portado / não portado

| Portado | Não portado |
|---|---|
| 5 perfis com nome, deteção de tags (tabela original) | Tags de segmentos (sem imagem) |
| Envio de BMP mono e com cor de realce vermelho/amarelo (BMP de 1 bit ou 2 planos) | SmartTag Color 2.6 (tipo 1626) |
| Compressão auto / bruta / RLE, repetição de tramas | Broadcast (atua em todos os tags ao alcance) |
| Redimensionamento automático da imagem para o tamanho do tag | Texto, leitura NFC, plugins Wi-Fi |

## Verificações feitas (no PC) e limites

Feito: as tramas geradas (ping, parâmetros, dados, atualização, CRC) foram comparadas byte a byte com
o código original do Flipper em 6 048 combinações (imagens mono / 2 planos, vários tamanhos,
orientações do BMP, 3 modos de compressão, 6 modelos, 2 páginas), com descodificação de impulsos RMT
simulados. O código C++ compila sem avisos contra simulações das API Arduino/RMT/SD/TFT.

**Não verificado em hardware real**: compilação completa com o PlatformIO, ecrã, encoder, SD e,
sobretudo, a emissão IR real.

## Se não funcionar

- **Ecrã deslocado / cores invertidas**: em `platformio.ini`, remova `-DTFT_INVERSION_ON=1` ou
  `-DCGRAM_OFFSET=1`. A orientação ajusta-se em *Definições*.
- **Encoder ao contrário**: *Definições → Avançado → Sentido da roda*. Se saltar vários passos,
  mude `LatchMode::TWO03` para `FOUR3` em `input.cpp`.
- **O tag não reage**:
  1. *Definições → Definições de envio → Teste do LED IR (câmara)*: filme o LED com um telemóvel, deve
     aparecer aceso. (Este teste prova que o LED acende, não que a modulação seja fiel.)
  2. Alguns T-Embed CC1101 Plus têm a emissão IR defeituosa (veja a issue n.º 64 do repositório da
     LilyGo). Experimente o exemplo `infrared_send_test` da LilyGo.
  3. **Ponto fraco conhecido**: os tags ESL esperam uma portadora de cerca de **1,25 MHz**. O LED do
     T-Embed foi pensado para comandos a 38 kHz; o seu andar de comando pode ser demasiado lento ou
     fraco a essa frequência e o alcance é curto. Encoste o LED ao tag ou considere um LED IR
     externo rápido (GPIO livre, a alterar em `board_pins.h`).
- **Erro «Imagem demasiado grande»**: em modo bruto, uma imagem de 2 planos de 800x480 excede os
  65 535 bytes do campo «tamanho» do protocolo. Use a compressão auto ou RLE. (O código original
  trunca este valor em silêncio; este port recusa em vez de enviar uma trama corrompida.)

## Idiomas e tipo de letra

Seis idiomas: **inglês** (predefinido), **francês, espanhol, italiano, português, alemão**
(Definições → Idioma). A interface usa os tipos de letra de píxeis **Spleen** (8x16 para o corpo,
6x12 para os rodapés): acentos Latin-1 completos (é è ê ë à â ç î ï ô ù û ü ñ ã õ ä ö ß ¿ ¡…). Os
carateres fora do Latin-1 (`œ`, `’`, `€`, `…`) não podem ser apresentados: os textos evitam-nos e um
teste recusa qualquer carater ausente do tipo de letra. A palavra **«Tag»** designa as etiquetas
eletrónicas em todos os idiomas.

Para rever ou corrigir as traduções: abra `docs/translations.csv` numa folha de cálculo (uma linha
por texto, uma coluna por idioma, com o limite de largura) e passe as correções para
`src/strings.def` (veja `docs/ARCHITECTURE.md`). `tools/export_translations.py` regenera o CSV.

## Pré-visualização de maquetes PNG (Modo Dev)

> **Modo Dev**: esta ferramenta e o teste de tipos de letra só aparecem em **Definições → Avançado**
> depois de ativar o Modo Dev. O acesso está oculto (um código especial escrito no editor de códigos
> de barras em vez de criar um perfil) e desativa-se no mesmo menu Avançado.

Para testar maquetes de interface no tamanho real do ecrã:

1. Crie PNG de **320 × 170 píxeis** (8 bits por canal ou menos, sem entrelaçamento; a transparência
   é composta sobre fundo preto; as cores são apresentadas em 65 536 cores).
2. Copie-os para **`/tagtinker/mockups/`** no cartão SD (pasta criada automaticamente).
3. **Definições → Avançado → Pré-visualização PNG** e escolha uma imagem.

No visualizador: **roda** = imagem seguinte / anterior (ordem alfabética), **clique** = recarregar o
ficheiro (útil se acabou de o substituir), **pressão longa** = sair. Nada é acrescentado sobre a
imagem: sem texto e com o indicador de bateria oculto. Uma imagem mais pequena fica centrada.

`docs/mockups/` contém um **modelo** (zonas da interface, grelha de 10 px) e dois **exemplos**
desenhados com os tipos de letra e cores reais. `python3 tools/make_mockup_samples.py` regenera-os.

**Definições → Avançado → Teste de tipos de letra** mostra todos os carateres dos dois tipos de letra
e textos de exemplo no idioma atual, para verificar o resultado no dispositivo.

## Ficheiro de configuração

`/tagtinkerconfig.conf`, **na raiz do cartão SD**, é gerido automaticamente:

- **Criado** no primeiro arranque com o cartão SD (definições, idioma, perfis).
- **Lido em cada arranque**: se o editou (num PC, por exemplo), os seus valores são aplicados.
  Nada a fazer nos menus.
- **Sempre atualizado**: cada alteração feita nos menus é escrita de novo no ficheiro.
- **Atualizado pelas novas versões**: se uma versão acrescentar definições, o ficheiro é reescrito
  com as novas chaves, **mantendo os seus valores**. Um ficheiro escrito por uma versão mais
  recente nunca é substituído por uma mais antiga (útil com o Launcher).
- Sem cartão SD nada muda: as definições ficam na memória interna (NVS).

Texto legível, uma linha `chave=valor`, `#` para um comentário. As chaves são **nomes**
(`led_color=green`), não números: o ficheiro continua válido de uma versão para a outra. Uma chave
desconhecida ou um valor inválido é ignorado. A lista de perfis só é substituída se o ficheiro
contiver pelo menos um perfil válido. Exemplo completo:
[tagtinkerconfig.example.conf](tagtinkerconfig.example.conf).

Valores: números 0-255 / 0-100 / 1-10 conforme a chave; cores `red green blue cyan magenta yellow
white orange purple custom`; efeitos `static rainbow pulse comet scanner breathing`;
`keyboard=azerty|qwerty`; `compression=auto|raw|rle`; `language=en|fr|es|it|pt|de`.

## Notas de hardware

Os 8 LED WS2812 integrados são controlados no GPIO14. A sua alimentação partilhada GPIO15
permanece ativa para proteger o CC1101 e o amplificador de áudio; um brilho de 0 % apaga os píxeis
sem cortar essa alimentação. O FastLED usa o canal RMT 0; o emissor IR usa o canal RMT 1. Os tempos
e os dados do protocolo IR não são modificados.

O indicador de bateria do cabeçalho lê o medidor BQ27220 e o carregador BQ25896 por I2C (só de
leitura). Se os circuitos não responderem, nada é apresentado.

## Versões

O firmware segue um versionamento progressivo: `V1.0`, `V1.1`, `V1.2`, etc. Uma correção ou
alteração pontual sem nova funcionalidade incrementa o patch, por exemplo `V1.2.1`.

**A versão altera-se num único sítio**: `custom_version` em `platformio.ini`. O código (menu
principal), o nome do binário e o workflow do GitHub usam-na automaticamente. Histórico: veja
[CHANGELOG.md](../CHANGELOG.md) (em inglês).

## Desenvolvimento (VS Code + PlatformIO)

1. Instale o [VS Code](https://code.visualstudio.com/) e a extensão **PlatformIO IDE** (sugerida
   automaticamente ao abrir a pasta). Abra esta pasta.
2. Compilar: botão ✔ da barra do PlatformIO, ou `pio run -e t-embed-cc1101`.
   Carregar: `pio run -e t-embed-cc1101 -t upload`.
3. **Antes de cada commit**, execute as verificações no PC (sem hardware, alguns segundos):

   ```
   tools/host_tests/run.sh        # testes: protocolo, traduções, perfis, BMP, teclado, LED, bateria
   tools/stubs/check_syntax.sh    # compilação em seco de todos os ficheiros do firmware
   ```

   Também correm no workflow do GitHub, antes da compilação do firmware.
4. Organização do código e regras para acrescentar um ecrã, um idioma ou uma definição: veja
   [ARCHITECTURE.md](ARCHITECTURE.md) (em inglês). Os commits seguem o Conventional Commits.

## Licença e créditos

GPL-3.0 (veja `LICENSE`). Código do protocolo (`src/tagtinker_proto.*`) retirado do TagTinker
(i12bp8). Investigação do protocolo: furrtek. Pinagem: repositório oficial da LilyGo
T-Embed-CC1101. Tipos de letra: Spleen (BSD-2-Clause), descodificador PNG: PNGdec (Apache-2.0).
Detalhes em `THIRD_PARTY.md`.
