<div align="center">

<img src="https://wave.piabrota.art/favicon.svg" width="120" alt="" />

# ww3-gpu

<sub>um modelo de previsão de ondas rodando mais rápido em placas de vídeo, sem mudar as respostas · <a href="https://wave.piabrota.art/pt-BR/">site</a> · <a href="README.md">english</a></sub>

[![DOI](https://img.shields.io/badge/DOI-10.5281%2Fzenodo.23221351-1682D4?style=flat-square)](https://doi.org/10.5281/zenodo.23221351)
[![aiXiv](https://img.shields.io/badge/aiXiv-2611.01104-B31B1B?style=flat-square)](https://aixiv.online/abs/2611.01104)
[![versão](https://img.shields.io/github/v/tag/h0ffmann/ww3-gpu?style=flat-square&label=vers%C3%A3o&color=FF4F00)](RELEASES.md)
[![PyPI 0.3.1](https://img.shields.io/badge/PyPI-0.3.1-3775A9?style=flat-square)](https://pypi.org/project/ww3-gpu/0.3.1/)
[![Python](https://img.shields.io/pypi/pyversions/ww3-gpu?style=flat-square)](python/README.md)
[![CI](https://github.com/h0ffmann/ww3-gpu/actions/workflows/ci.yml/badge.svg)](https://github.com/h0ffmann/ww3-gpu/actions/workflows/ci.yml)
[![PRs integrados por h0ffmann](https://img.shields.io/endpoint?url=https%3A%2F%2Fraw.githubusercontent.com%2Fh0ffmann%2Fww3-gpu%2Fbadges%2Fmerged.json&style=flat-square&label=PRs%20integrados%20por%20h0ffmann)](.github/workflows/merged-pr-badge.yml)
[![licença](https://img.shields.io/badge/licen%C3%A7a-MIT%20%2B%20kernels%20LGPL--3.0-1682D4?style=flat-square)](#licença)
[![read in english](https://img.shields.io/badge/read%20in-english-3FB950?style=flat-square)](README.md)

</div>

**Podemos saber mais cedo como estará o mar amanhã e obter a mesma resposta?**

Imagine que um barco vai sair de manhã. O vento mudou durante a noite.
O ww3-gpu usa a placa de vídeo para recalcular as ondas em muitos pontos
ao mesmo tempo. O processador central ainda coordena a previsão.

**Leitura de até 15 minutos.** Primeiro veja como o modelo representa o mar.
Depois confira o que mudou no cálculo e como comparamos as respostas.
Os comandos ficam no fim.

## Como prever as ondas

**A previsão de ondas sai de um modelo de computador.** O WAVEWATCH III® (WW3) é o modelo de ondas
que a agência de meteorologia dos Estados Unidos (NOAA, National Oceanic and Atmospheric
Administration) e muitos grupos de pesquisa usam para prever ondas. Ele divide o oceano numa grade
de pontos. Em cada ponto, guarda quanta energia de onda vai em cada direção e em cada período de
onda (essa tabela se chama *espectro de ondas*). Depois, passo a passo no tempo, calcula como o
vento acrescenta energia, como a arrebentação retira energia, como as ondas trocam energia entre
si e como a energia se move pela grade.

**Esse cálculo é lento.** O WW3 é escrito em Fortran, uma linguagem de programação para computação
científica, e roda em processadores comuns (CPUs). Uma grade mais fina ou uma previsão mais longa
custa mais tempo de computação; um modelo mais rápido dá a previsão mais cedo, uma grade mais fina
ou mais previsões pelo mesmo custo.

**Placas de vídeo fazem isso mais rápido.** Uma GPU (unidade de processamento gráfico) é um chip
com milhares de núcleos pequenos que fazem o mesmo cálculo em muitos dados de uma vez. Um modelo de
ondas faz o mesmo cálculo em cada ponto da grade, e por isso combina com uma GPU. O WW3 não tem
versão oficial para GPU.

## o que o projeto faz

A referência do WW3 é o [WAVEWATCH III `7.14.mos-92e2cf6` da MetOcean](https://github.com/metocean/WW3/tree/7.14.mos-92e2cf6),
compilado por `just run --ww3` (v, a tag corresponde ao commit fixado em `WW3-metocean-7.14/`).
A matriz de paridade do Kokkos compara com o caminho Fortran do mesmo executável.

Reescrevemos as partes mais lentas do WW3 em C++ com
[Kokkos](kokkos/README.md#why-kokkos-not-fortran-90-in-plain-words), uma biblioteca com a qual o
mesmo código roda nos núcleos da CPU ou numa GPU NVIDIA. Reescrevemos uma rotina (uma parte
autocontida do modelo) por vez, a começar pela que gasta mais tempo de execução.

**Como conferir a resposta?** Rodamos o mesmo caso duas vezes no mesmo programa.
Uma chave seleciona o Fortran original ou a nova rotina. Comparamos os arquivos
byte a byte. Cada dígito binário deve coincidir. Para avaliar a previsão no mar,
precisamos também de observações.

[Apresentação na UFRJ em 30 minutos](TALK.md)

## onde o projeto está

Os números abaixo vêm do [`kokkos/PORT_STATUS.md`](kokkos/PORT_STATUS.md), o registro do port,
gerado por `just port-score`. A fração do tempo de execução foi medida numa grade de teste de
9 520 pontos, num núcleo de CPU.

| Etapa | Rotinas do WW3 | Fração do tempo de execução que cobrem |
|---|---|---|
| reescritas: existe uma versão em C++ | 344 de 1 023 | 99,3 % |
| conectadas: o WW3 chama a versão em C++ quando a chave está ligada | 91 | 99,3 % |
| conferidas com a bateria de testes do próprio WW3 | 28 | 99,2 % |

As quatro rotinas de propagação acrescentadas à contagem passaram na
[seleção serial de testes estritos em modo residente](docs/log/2026-12-06-resident-propagation-parity.md) (v).

Resultados anteriores:

- **Mostrado:** a rotina que gastava mais tempo (`W3SNL1`, a troca de energia entre ondas) dá
  saída idêntica byte a byte ao Fortran em todos os 100 casos de um núcleo da bateria de testes do
  WW3 que a usam, em CPU, e no caso de 9 204 pontos (`full`) numa NVIDIA RTX 4090 (`out_grd.ww3` e
  `ww3.field.nc`, `max|d| = 0.000e+00`, v).
- **Mostrado:** numa placa de vídeo (NVIDIA RTX 4090), essa rotina levou 0,047 ms para 1 000 pontos
  da grade, contra 24,96 ms num núcleo de CPU
  ([registro do benchmark](bench/results/snl1-i9-14900-rtx4090-2026-09-15.json)). Chamá-la ponto a
  ponto a partir do `W3SRCE` em CPU custa 1,7 milhão de viagens à GPU (`132,32 s` contra `24,10 s`
  no Fortran), por isso o modo residente mantém o espectro de ondas na placa durante todo o passo
  de tempo.

No repositório inteiro, `(v)` marca uma afirmação conferida com uma fonte e `⚠` marca uma que não
foi conferida.

## tempos do modelo completo em CPU e GPU

(v) Em um Intel Core i9-14900 e uma NVIDIA RTX 4090, o caso `full` levou **2,29 s com
CUDA** e **13,89 s com Kokkos OpenMP**, ante **27,75 s com o Fortran do NOAA WW3
7.14**. Isso equivale a **12,12×** e **2,00×** em relação à versão da NOAA com OpenMP.
CUDA também foi **6,07×** mais rápido que Kokkos OpenMP. A versão de referência, o WW3 7.14.mos da
MetOcean levou **58,32 s** com 24 processos MPI, o equivalente a **25,47×** o tempo com CUDA.

[![Medianas dos tempos do NOAA e MetOcean WW3 7.14 e das versões Kokkos em CPU e GPU](docs/media/full-model-timing.png)](docs/WW3_FULL_MODEL_TIMING_202612.md)

Cada barra mostra a mediana do tempo de execução do `ww3_shel` em três execuções. Barras
menores indicam execuções mais rápidas. A bateria estrita de testes de regressão está
pendente na revisão usada para medir os tempos ⚠. [Comandos, revisões e comparações das saídas](docs/WW3_FULL_MODEL_TIMING_202612.md) (em inglês).

[Divisão do trabalho entre CPU e GPU](docs/WW3_FULL_MODEL_TIMING_202612.md#what-runs-on-each-device) · [Cálculo do ganho de velocidade](docs/WW3_FULL_MODEL_TIMING_202612.md#where-the-25-comes-from)

### tempos de seis horas em grade de 0,25°

[![Gráfico de barras dos tempos de Fortran NOAA, Fortran MetOcean, Kokkos OpenMP e CUDA residente](docs/media/quarter-degree-runtime-pt.png)](docs/log/2026-12-06-quarter-degree-runtime-comparison.md)

[Versão interativa no Archify](https://h0ffmann.github.io/ww3-gpu/figures/ww3-quarter-degree-runtimes-pt/)

<details open>
<summary>Como ler esta figura</summary>

**Em uma frase.** (v) O CUDA residente levou **0,51 s**. O Kokkos OpenMP
residente levou **8,06 vezes** esse tempo, e o Fortran MetOcean, **20,73 vezes**.

**Como ler.** Cada barra mostra a mediana de três tempos do `ww3_shel`.
A razão divide o tempo de cada versão pelo tempo com CUDA. As quatro versões
rodaram o mesmo caso de seis horas em grade de 0,25°, numa estação
compartilhada com i9-14900 e RTX 4090.

**Evidência.** As saídas do Kokkos coincidiram com as do caminho Fortran do
mesmo executável (v). A matriz estrita de regressão segue pendente na revisão
medida ⚠. [Comando, revisões e tempos](docs/log/2026-12-06-quarter-degree-runtime-comparison.md).

</details>

### ensemble maior em grade de 0,25°

(v) No primeiro membro de 24 horas, o CUDA residente levou **6,020 s** e o NOAA com 32 threads OpenMP levou **75,020 s**, uma aceleração de **12,46×**. [Hardware, entradas, tempos e comparação das saídas](docs/log/2026-12-06-quarter-degree-24h-cuda-spot.md) (em inglês).

(v) **Somente o kernel CUDA puro.** Na RTX 4090, o cálculo de contorno levou 1,070 µs na versão gerada do Fortran e 1,152 µs na do Kokkos. Ambas produziram indicadores idênticos, todos iguais a zero. Nenhuma executa uma previsão. [Medianas de três execuções, dados e limites](CUDA.md#rtx-4090-boundary-timings) (em inglês).

O caso maior usa cinco membros independentes de 24 horas em uma
grade de 241 × 41 pontos a 0,25°. Cada membro usa os recursos de CPU
disponíveis. O Fortran NOAA usa threads OpenMP, e o MetOcean 7.14 usa
processos MPI. A comparação também executa Kokkos residente com OpenMP e CUDA.
O pré-processamento da grade passou (v). Medição completa pendente ⚠.

```bash
just benchmark-quarter-degree-heavy
```

Use `just bqdh7` para simular sete dias por membro.

[Configuração do paralelismo e método de medição](docs/RUN_COMMAND_202611.md#run-a-larger-grid-with-ensemble-members) (em inglês).

## Quanto custa acrescentar uma RTX 4090?

(v) A placa acrescenta R$ 12.399,90 aos R$ 5.508,74 estimados para o i9-14900
e 16 GB de RAM nas duas configurações. No [notebook de 24 horas](notebooks/executed/local-24h-32vcpu/24h-32vcpu-analysis.ipynb)
com vento de 10 m/s, as medianas de três rodadas foram 31,180 s no Kokkos
OpenMP (32 threads) e 5,560 s no Kokkos CUDA híbrido. Com utilização sustentada
igual, o **custo estimado dos componentes por unidade de vazão caiu 42,0%**
em relação à opção mais rápida na CPU. O cálculo é
`1 - (17908.64 / 5508.74) × (5.560 / 31.180)`. A conta exclui as demais peças, a energia e a operação.

Na rodada mais recente, os picos observados da soma da memória residente
foram 335,6 MiB (NOAA), 1.470,3 MiB (Kokkos na CPU) e 566,2 MiB no host com
GPU. As amostras não determinam a RAM mínima. Testes estritos pendentes ⚠.
[Preços, hipóteses e tempos](pubs/preprint/prose-pt-BR/072-custo.md).
Recalcule com `python3 pubs/preprint/component_cost.py`.

## publicações

| O quê | Ler |
|---|---|
| Preprint, *Wave models on GPUs* (sem revisão por pares), de Matheus Hoffmann, Pedro Veras Guimarães, PhD (UFSC) e Pedro Cruz, D.Sc. (UFRJ). Compara este port em C++ com uma reescrita do WW3 em Rust presa à mesma regra | [aiXiv:2611.01104](https://aixiv.online/abs/2611.01104), [PDF em português](pubs/preprint/wave-models-on-gpus.pt-BR.pdf), [PDF em inglês](pubs/preprint/wave-models-on-gpus.pdf), [fonte](pubs/preprint/README.md) |
| Proposta de projeto de graduação, Departamento de Engenharia Elétrica (DEL) da Universidade Federal do Rio de Janeiro (UFRJ), com coorientação no LabECO/UFSC | [PDF em português](pdf/proposal_pt.pdf), [PDF em inglês](pdf/proposal_en.pdf), [fonte](pubs/proposal/) |
| Registro de progresso para os modeladores de ondas da NOAA: os resultados de 24 horas em quatro versões compiladas, seus limites e o que ainda não foi mostrado (em inglês) | [Markdown](docs/NOAA_PROGRESS_RECORD_202612.md), [PDF](pdf/NOAA_PROGRESS_RECORD_202612.pdf). A edição de outubro: [Markdown](docs/NOAA_PROGRESS_RECORD_202610.md), [PDF](pdf/NOAA_PROGRESS_RECORD_202610.pdf) |
| Relatório curto em português simples para o Grupo de Teleinformática e Automação (GTA) do DEL/UFRJ | [PDF](pdf/relatorio-gta-pedro-cruz.pdf) |
| Arquivo do software, cada versão com seu próprio DOI (identificador de objeto digital) | [Zenodo](https://doi.org/10.5281/zenodo.23221351), [notas das versões](RELEASES.md) |
| Site, com o andamento do port | [wave.piabrota.art/pt-BR](https://wave.piabrota.art/pt-BR/) |

> [!IMPORTANT]
> **Dedico a versão 1.0.0 do ww3-gpu à memória da mulher que me inspirou a voltar à universidade.**
>
> “Crio novas possibilidades de ser, viver e compartilhar.”
>
> Ela era historiadora, escritora, empresária e doutora em História da Arte pela UFRJ.
> Faleceu no fim de outubro de 2025.
>
> Voltei à universidade no fim de 2026 para concluir a graduação. As palavras dela guiam
> meu trabalho no [piabrota.art](https://piabrota.art/), no marola-dev e no ww3-gpu.
> Espero começar o mestrado no segundo semestre de 2027.
>
> Matheus Hoffmann

> [!WARNING]
> **A versão v1.0.0 está prevista para meados de janeiro de 2027.** O lançamento exige
> paridade de 100%, bit a bit, com o Fortran para as rotinas portadas em toda a matriz de
> testes de regressão do WW3 que o projeto dá suporte. A validação completa está pendente ⚠.
> Veja o [estado atual do porte](kokkos/PORT_STATUS.md).

> [!IMPORTANT]
> **Usado pela Universidade Federal de Santa Catarina (UFSC).** A previsão operacional de ondas do
> LabECO/UFSC, [ondaseventos.ufsc.br](https://ondaseventos.ufsc.br/), é a primeira usuária do
> ww3-gpu; o [marola](https://github.com/marola-dev/marola) é o segundo.

## Python e notebooks

[Python 0.3.1](https://pypi.org/project/ww3-gpu/0.3.1/) · [Benchmark de 24 horas](notebooks/24h-quarter-degree-benchmark.ipynb) · [Segurança em CPU e CUDA](notebooks/SAFETY.md) · [Guia do uv](notebooks/README.md)

~~~sh
uv build --wheel python --out-dir build/python/dist
uv run --locked --project notebooks --python 3.12 jupyter lab
~~~

### Contadores do repositório

Em um clone completo, conte as mensagens com “sorry” e as reversões no histórico atual, nessa ordem.

~~~sh
git rev-list --count --regexp-ignore-case --grep='\<sorry\>' HEAD
git rev-list --count --extended-regexp \
  --grep='^Revert "' --grep='^[Rr]evert:' --grep='^This reverts commit [[:xdigit:]]+[.]' HEAD
~~~

## experimente

Você precisa do [Nix](https://nixos.org/download/) (um gerenciador de pacotes que instala as
versões exatas dos compiladores) e do [just](https://github.com/casey/just) (um executor de
comandos). Docker também serve; veja o [guia detalhado](docs/REPO_GUIDE_202611.pt.md#três-ambientes).

```console
git clone --recurse-submodules https://github.com/h0ffmann/ww3-gpu.git && cd ww3-gpu
just submodule-init   # baixa a cadeia de ferramentas fixada (uma vez por clone)
just smoke            # roda um caso pequeno do WW3 com o Fortran, depois com o código em C++, e compara (segundos)
just port-score       # quanto do WW3 roda no código em C++
```

`just` sozinho lista todas as tarefas.

## para onde ir depois

| Se você quer | Leia |
|---|---|
| achar o significado de um termo ou sigla | [`docs/GLOSSARY.md`](docs/GLOSSARY.md) (em inglês) |
| ver como o repositório roda o WW3, os modos de execução, os casos de teste, as imagens Docker e as verificações de saúde | [`docs/REPO_GUIDE_202611.pt.md`](docs/REPO_GUIDE_202611.pt.md), o guia detalhado |
| ver o estado de cada rotina | [`kokkos/PORT_STATUS.md`](kokkos/PORT_STATUS.md) (em inglês) |
| ver o sistema em figuras | [`docs/WW3_GPU_VS_NOAA_202610.md`](docs/WW3_GPU_VS_NOAA_202610.md) (em inglês) |
| saber o que falta para o uso operacional | [`docs/PRODUCTION_READINESS_202610.md`](docs/PRODUCTION_READINESS_202610.md) (em inglês) |
| ler as decisões e o diário de pesquisa | [`docs/ADRs.md`](docs/ADRs.md), [`docs/log/`](docs/log/README.md) |
| contribuir, ou trabalhar aqui com um agente de código | [`CONTRIBUTING.md`](CONTRIBUTING.md), [`AGENTS.md`](AGENTS.md) |

## trabalhos relacionados

- O [marola](https://github.com/marola-dev/marola) ([marola.dev](https://marola.dev/)) é uma
  plataforma aberta e sem fins lucrativos de condições do mar e balneabilidade nas praias
  brasileiras, do mesmo autor. Rodar um modelo de ondas detalhado para as suas próprias baías é o
  próximo passo planejado, e este repositório é a base.
- O [chaceon](https://github.com/h0ffmann/chaceon) é o WW3 reescrito em Rust, preso à mesma regra
  bit a bit.
- Ikuyajolu et al. (2023), *Porting the WAVEWATCH III (v6.07) wave action source terms to GPU*. O artigo
  de metodologia parte da identificação dos termos-fonte da ação de onda como alvo para GPU e da
  análise dos custos de transferência entre CPU e GPU (v). [Geoscientific Model Development](https://gmd.copernicus.org/articles/16/1445/2023/).
- Koldunov et al. (2026), *An Ocean Model Ported by a Large Language Model: Experience and Lessons from FESOM2 (Fortran to C to C++/Kokkos)*.
  O artigo usa a tradução em etapas e a validação do FESOM2 como referência para comparar o porte
  direto de Fortran para Kokkos (v). [Preprint no arXiv](https://arxiv.org/pdf/2606.11356).
  [Artigo de metodologia do porte](pubs/preprint/methodology-sample/paper.md).
- Mais, com cada vínculo do registro no Zenodo: [`RELATED_WORK.md`](RELATED_WORK.md).

## como citar

Cite o DOI conceito [10.5281/zenodo.23221351](https://doi.org/10.5281/zenodo.23221351); ele sempre
aponta para a versão mais recente. O botão **Cite this repository** do GitHub exporta APA e BibTeX
a partir do [`CITATION.cff`](CITATION.cff).

ABNT (NBR 6023):

> HOFFMANN, Matheus. **WW3 GPU Lab**: agentic coding and agentic research on a bit-for-bit GPU
> port of WAVEWATCH III. [S. l.]: Zenodo, 2026. DOI 10.5281/zenodo.23221351.
> Disponível em: https://doi.org/10.5281/zenodo.23221351.

Para citar a versão 0.3.1 usada nos notebooks, use o [DOI dessa versão no Zenodo](https://doi.org/10.5281/zenodo.25306546). Os notebooks registram as revisões do código e do modelo de cada execução.

Para citar o resultado de 24 horas do resumo da versão 4, use o [preprint de Matheus Hoffmann, Pedro Veras Guimarães e Pedro Cruz](https://aixiv.online/abs/2611.01104).

O BibTeX está no [README em inglês](README.md#how-to-cite). Cite o WW3 separadamente, pelo manual
do usuário do WAVEWATCH III Development Group da versão que você rodou.

## licença

Este repositório é MIT ([`LICENSE`](LICENSE)). Os arquivos em C++ traduzidos do Fortran do WW3 são
obras derivadas do WW3 e são LGPL-3.0-or-later, como diz o cabeçalho de cada arquivo. Nenhum código
do WW3 é copiado para cá; os scripts o baixam. A divisão completa está no [`NOTICE`](NOTICE) e em
[`LICENSES/`](LICENSES/).

WAVEWATCH III® é marca registrada do National Weather Service da NOAA, usada aqui só para nomear
esse software. Este é um projeto independente, sem vínculo, patrocínio ou endosso da NOAA.
