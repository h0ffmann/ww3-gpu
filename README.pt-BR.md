<div align="center">

<img src="https://wave.piabrota.art/favicon.svg" width="120" alt="" />

# ww3-gpu

<sub>um modelo de previsão de ondas rodando mais rápido em placas de vídeo, sem mudar as respostas · <a href="https://wave.piabrota.art/pt-BR/">site</a> · <a href="README.md">english</a></sub>

[![DOI](https://img.shields.io/badge/DOI-10.5281%2Fzenodo.23221351-1682D4?style=flat-square)](https://doi.org/10.5281/zenodo.23221351)
[![aiXiv](https://img.shields.io/badge/aiXiv-2611.01104-B31B1B?style=flat-square)](https://aixiv.online/abs/2611.01104)
[![versão](https://img.shields.io/github/v/release/h0ffmann/ww3-gpu?include_prereleases&style=flat-square&label=vers%C3%A3o&color=FF4F00)](https://github.com/h0ffmann/ww3-gpu/releases/tag/v1.0.0)
[![PyPI 1.0.0](https://img.shields.io/badge/PyPI-1.0.0-3775A9?style=flat-square)](https://pypi.org/project/ww3-gpu/1.0.0/)
[![Python](https://img.shields.io/pypi/pyversions/ww3-gpu?style=flat-square)](python/README.md)
[![CPU OpenMP · 32 threads](https://img.shields.io/badge/CPU_OpenMP-32_threads_2.35x-1682D4?style=flat-square)](docs/WW3_FULL_MODEL_TIMING_202612.md#cpu-batch-comparison)

[![CI](https://github.com/h0ffmann/ww3-gpu/actions/workflows/ci.yml/badge.svg)](https://github.com/h0ffmann/ww3-gpu/actions/workflows/ci.yml)
[![PRs integrados por h0ffmann](https://img.shields.io/endpoint?url=https%3A%2F%2Fraw.githubusercontent.com%2Fh0ffmann%2Fww3-gpu%2Fbadges%2Fmerged.json&style=flat-square&label=PRs%20integrados%20por%20h0ffmann)](.github/workflows/merged-pr-badge.yml)
[![licença](https://img.shields.io/badge/licen%C3%A7a-MIT%20%2B%20kernels%20LGPL--3.0-1682D4?style=flat-square)](#licença)
[![read in english](https://img.shields.io/badge/read%20in-english-3FB950?style=flat-square)](README.md)

</div>

> [!WARNING]
> **O WW3 7.14 da MetOcean e a versão da NOAA no ramo `main` são incompatíveis para validação bit a bit.**
> Use a física da MetOcean 7.14 como referência. (v) Com ventos idênticos do GFS,
> a NOAA (`main`, `7823bd24`) e a MetOcean OpenMP (`7b9081da`, com base na versão
> `7.14.mos-92e2cf6`) divergiram em 1.679 das 119.652 alturas de onda em 12 horas.
> Os formatos nativos de grade também diferem. [Confira os arquivos e as revisões](docs/WW3_FULL_MODEL_TIMING_202612.md#noaa-main-versus-metocean-714).
> O ramo `develop` da NOAA divergiu em 14 das 119.652 alturas em 12 horas e em 278.405 das 1.555.476 alturas em sete dias.
> A [comparação com a NOAA](docs/WW3_FULL_MODEL_TIMING_202612.md#noaa-develop-comparison) usa `WW3/` no ramo `develop`, commit `c0eacbc4`. As compilações do Kokkos usam `WW3-kokkos/` no commit `cd057c92`.

[![Diferenças por hora entre a MetOcean 7.14 e os ramos main e develop da NOAA](docs/media/noaa-metocean-disparity.png)](docs/WW3_FULL_MODEL_TIMING_202612.md#noaa-develop-comparison)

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

(v) O **Fortran** executa o modelo na CPU. O OpenMP divide o trabalho entre
threads e o MPI, entre processos. O **Kokkos OpenMP** executa as rotinas
traduzidas em threads da CPU. O **Kokkos Hybrid** mantém o laço de tempo
em Fortran na CPU e envia parte dos cálculos para a GPU. No modo **100% GPU**,
a GPU faz todos os cálculos do modelo, desde a ação do vento e a propagação
das ondas até os termos fonte e a altura significativa das ondas. A CPU lê
os dados, inicia os kernels CUDA e grava os resultados. A porcentagem indica
onde os cálculos são feitos e não o nível de utilização da GPU.

### Benchmark global · 1.0.1

Na grade global nativa de 0,25°, com 562.519 pontos de mar e espectro completo
de 50 × 36, o Kokkos Hybrid alcançou **18,68× de ganho no tempo de cálculo**
sobre a MetOcean 7.14 OpenMP com 32 threads. Foram três execuções do mesmo
caso de uma hora por programa. **As seis saídas de altura de onda foram
idênticas byte a byte.**

| Programa | Mediana do tempo total | Mediana de cálculo |
|---|---:|---:|
| MetOcean 7.14 · 32 threads | 1.850,325 s | 1.845,114 s |
| Kokkos Hybrid · RTX 4090 | 98,772 s | 98,772 s |

O tempo de cálculo exclui as pausas de resfriamento. O tempo total inclui essas pausas.

![Tempo de cálculo sem resfriamento](docs/media/global-heavy-compute.png)

<details>
<summary>Tempo total e condições da medição</summary>

![Tempo total](docs/media/global-heavy-times.png)

O Hybrid usou limites de 8.192 / 1.024 MiB e a divisão por linhas do XYP3.
Os picos de CPU foram 95, 94 e 94 °C. Inicialização e saída estão incluídas.
[Medições e hashes](notebooks/profiling/global-heavy.tsv) ·
[Método](docs/WW3_FULL_MODEL_TIMING_202612.md) ·
[Mudanças da versão 1.0.1](CHANGELOG.md) · [Pendências](docs/RELEASE_1_0_1_BACKLOG.md).
A validação completa por testes de regressão está pendente.

</details>

### Desempenho da CPU com lotes maiores

(v) Em um Intel Core i9-14900 com 32 threads, a simulação de 12 horas com
ventos do GFS levou **8,189 s com Kokkos OpenMP e 19,280 s com o Fortran
da MetOcean 7.14 (2,35×)**. Os limites padrão da CPU deram 8,167 s.
As duas configurações usaram o mesmo número de lotes. O ganho compara os
dois programas. As nove grades de saída foram idênticas.
[Três execuções por configuração e comandos](docs/WW3_FULL_MODEL_TIMING_202612.md#cpu-batch-comparison). Teste de regressão pendente ⚠.

[![Comparação em CPU com 32 threads](docs/media/cpu-batches.png)](docs/WW3_FULL_MODEL_TIMING_202612.md#cpu-batch-comparison)

### Física da MetOcean 7.14

(v) Com [a implementação da MetOcean](https://github.com/h0ffmann/ww3-gpu/pull/503) e `WW_KOKKOS_METOCEAN_714=1`, os três modos reproduziram cada altura
de onda da MetOcean nos dois horizontes. As compilações específicas de
OpenMP, Hybrid e CUDA gravam a grade da MetOcean diretamente. Todos os arquivos
de grade coincidiram byte a byte antes da geração do NetCDF.
(v) MetOcean, Kokkos OpenMP e Kokkos Hybrid leram as grades de altura
significativa dos quatro modelos com as respectivas definições de grade.
[Repita a leitura cruzada](docs/WW3_FULL_MODEL_TIMING_202612.md#native-grid-interchange).
[Baixe as execuções](docs/data/metocean714-gfs.tar.xz). Teste de regressão pendente ⚠.

[![Tempos e comparação bit a bit com a MetOcean](docs/media/metocean714-gfs.png)](docs/WW3_FULL_MODEL_TIMING_202612.md#metocean-714-physics-on-the-three-accelerated-runtimes)

### Marola Wave global em uma RTX 4090

**1 h 34 min 25 s** de cálculo em uma simulação de sete dias com grade
nativa de 0,25° e espectro completo de 50 × 36. O processo usou **16.820 MiB**
no pico. A exportação levou 21,747 s. Os 24 mapas passaram na validação.
Com quatro partidas por dia, sobram cerca de 4 h 25 min por ciclo para preparar
as entradas, publicar os mapas e absorver variações. O teste usou ventos já
preparados. A projeção para 124 execuções é de **US$ 173,66 (R$ 1.001,88)**.
[Tempos por etapa e premissas](docs/WW3_FULL_MODEL_TIMING_202612.md#native-global-seven-day-rental-projection)
· [Cálculo em Python](notebooks/batch-performance.ipynb) · [Mudanças da versão 1.0.1](CHANGELOG.md).

[![Projeção de aluguel mensal da RTX 4090](docs/media/rtx4090-monthly.png)](docs/WW3_FULL_MODEL_TIMING_202612.md#native-global-seven-day-rental-projection)

<details>
<summary>Medições anteriores com a física da NOAA (arquivo)</summary>


(v) Com os ventos do GFS da NOAA no Atlântico Sul, o modo **100% GPU** em uma
RTX 4090 levou **1,63 s para 12 h, 2,95 s para 24 h e 16,15 s para sete dias**.
São medianas de três execuções em uma grade de 120 × 80 pontos. O tempo
inclui a gravação da grade bruta e exclui o pré-processamento e a exportação
NetCDF. Teste de regressão pendente ⚠.

[![Tempos com ventos do GFS para 12 h](docs/media/gfs-model-timing.png)](docs/WW3_FULL_MODEL_TIMING_202612.md)

(v) Os cinco modos leram ventos idênticos. Os dois modos Kokkos coincidiram
com seus controles em Fortran. A NOAA, os dois modos Kokkos e o CUDA
independente geraram grades brutas idênticas. Na previsão de 12 h, 14 das
119.652 alturas de onda diferiram do MetOcean 7.14 com OpenMP.
[Baixe as entradas, saídas e somas de verificação](docs/data/gfs-openmp-20250115.tar.xz).

[![Comparação bit a bit com ventos do GFS](docs/media/full-output-parity.png)](docs/WW3_FULL_MODEL_TIMING_202612.md#gfs-output-checks)

[![Comparação anterior de sete dias com a física da NOAA](docs/media/gfs-week-parity.png)](docs/WW3_FULL_MODEL_TIMING_202612.md#seven-day-gfs-check)

</details>

(v) Os gráficos comparam três modos de execução na mesma grade de 120 × 80,
com ventos idênticos do GFS e a física da MetOcean 7.14. As medianas de
100% GPU em uma RTX 4090 foram **2,86 s para 24 h** e **16,77 s para sete dias**.
Cada modo teve três execuções por horizonte. Todas as grades coincidiram
byte a byte com a MetOcean. [Saídas de 24 h](docs/data/metocean714-24h.tar.xz) ·
[Saídas de sete dias](docs/data/metocean714-gfs.tar.xz).

[![Medianas em 24 h](docs/media/gfs-metocean714-24h-pt.png)](notebooks/executed/local-24h-32vcpu/24h-32vcpu-live.ipynb)
[![Medianas em sete dias](docs/media/gfs-metocean714-168h-pt.png)](notebooks/executed/local-seven-day/7d-workstation-live-run.ipynb)

(v) No [teste de 30 dias](notebooks/30d-hindcast.ipynb), a mediana do **100% GPU**
foi **15,455 s** em uma RTX 4090. Nas 100 janelas históricas da NOAA, os
[arquivos de vento e de saída](notebooks/hindcast/cuda-results.tsv) tiveram os
mesmos hashes que os do MetOcean 7.14. A grade de 11 × 11 é menor que a do GFS.
O teste mede o tempo de execução. Não avalia a qualidade da previsão. Regtest pendente ⚠.

[![Janelas históricas de 30 dias](docs/media/atlantic-hindcast-720h-pt.png)](notebooks/hindcast/README.md)

[Comandos e medições](notebooks/profiling/FORECASTS.md) ·
[Experimento anterior](docs/WW3_FULL_MODEL_TIMING_202612.md). Regtest pendente ⚠.

### Tempos de seis horas em grade de 0,25°

(v) O [experimento anterior de seis horas](docs/data/ww3_quarter_degree_6h_20261206.tsv)
usa Kokkos Hybrid. O [gráfico](docs/media/quarter-degree-runtime-pt.png)
mostra outra grade. Teste de regressão pendente ⚠.

### Como escolher o tamanho dos lotes na GPU

O modo residente do Kokkos divide a propagação e os termos-fonte em lotes.
Lotes maiores reduzem o número de lançamentos e consomem mais VRAM.

Cada teste simulou uma hora na mesma grade global nativa de 0,25° com 562.519
pontos de mar, 50 frequências e 36 direções. As [cinco saídas](notebooks/profiling/marola-rtx4090.tsv)
foram idênticas byte a byte. Uma medição por configuração. Teste de regressão pendente ⚠.

| Propagação | Termos-fonte | Equipe XYP3 | Tempo | Pico de VRAM do processo |
|---:|---:|:---|---:|---:|
| 1.024 MiB | 512 MiB | padrão | 759,775 s | 6.786 MiB |
| 4.096 MiB | 1.024 MiB | padrão | 257,586 s | 11.670 MiB |
| 8.192 MiB | 1.024 MiB | 512 | 173,549 s | 16.424 MiB |
| 12.288 MiB | 1.024 MiB | 256 | 155,381 s | 21.574 MiB |
| 8.192 MiB | 1.024 MiB | 256 + divisão por linhas | 97,745 s | 16.312 MiB |

A última linha também distribui o cálculo do XYP3 por linhas de destino.
A ordem das somas foi preservada. O pico inclui as demais alocações do modelo.

![Tempo e memória por tamanho de lote](docs/media/marola-batches.png)

Consulte a memória livre com `nvidia-smi`. Comece com os limites menores,
reserve espaço para o estado do modelo e outros processos e meça uma execução
curta na sua grade. Veja [como configurar os lotes em Python e no shell](python/README.md#size-gpu-batches),
medir o pico de memória e comparar as saídas.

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

[Execute o exemplo em Python com H100, A100 ou RTX 4090](python/README.md#run-on-an-h100-a100-or-rtx-4090).

[Python 1.0.0](https://pypi.org/project/ww3-gpu/1.0.0/) · [Benchmark de 24 horas](notebooks/24h-quarter-degree-benchmark.ipynb) · [Segurança em CPU e CUDA](notebooks/setup/SAFETY.md) · [Guia do uv](notebooks/README.md)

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

Para citar a versão 1.0.0rc1 usada nos notebooks, use o [DOI dessa versão no Zenodo](https://doi.org/10.5281/zenodo.25503842). Os notebooks registram as revisões do código e do modelo de cada execução.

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
