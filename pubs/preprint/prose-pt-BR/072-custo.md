# Custo de acrescentar uma RTX 4090

Comparamos Kokkos OpenMP e Kokkos CUDA híbrido no mesmo i9-14900 com
32 CPUs lógicas. Nos dois casos, a CPU executa o controle em Fortran.
A RTX 4090 executa os kernels CUDA selecionados. A previsão usa uma grade
de 241 × 41 pontos e vento de 10 m/s. Faltam os testes estritos ⚠.

A [rodada de 24 horas](https://github.com/h0ffmann/ww3-gpu/blob/caefbd3/notebooks/executed/local-24h-32vcpu/summary.tsv)
usou o controlador `159f6949` e a [de sete dias](https://github.com/h0ffmann/ww3-gpu/blob/caefbd3/notebooks/executed/local-seven-day/summary.tsv)
usou `9c28e92f`. A NOAA usou 32 threads OpenMP (`c0eacbc4`), a MetOcean
32 processos MPI (`92e2cf66`) e o Kokkos 32 threads na CPU (`cd057c92`).
Só a MetOcean e o CUDA rodaram por sete dias. A NOAA foi mais rápida que
a MetOcean em 24 horas. A razão de sete dias não mede a mudança de
aceleração frente à NOAA. A grade da MetOcean diferiu nos dois horizontes.

| Horizonte e vento | NOAA | MetOcean | Kokkos CPU | Kokkos CUDA |
|---|---:|---:|---:|---:|
| 24 h, 10 m/s | 65,151 | 108,730 | 31,180 | 5,560 |
| 168 h, 10 m/s | n/d | 219,885 | n/d | 25,085 |

Table: Mediana do tempo em segundos para três rodadas de 24 horas e dez de sete dias por configuração (v). {#tbl:forecast}

No [notebook de 24 horas](https://github.com/h0ffmann/ww3-gpu/blob/caefbd3/notebooks/executed/local-24h-32vcpu/24h-32vcpu-analysis.ipynb), o CUDA híbrido foi 5,61 vezes mais
rápido que o Kokkos OpenMP (31,180/5,560) e 11,72 vezes mais rápido
que o Fortran da NOAA (65,151/5,560). Os arquivos nativos da grade coincidiram com CUDA. Em sete dias,
o fator de 8,77 usa a MetOcean, cuja saída diferiu. Não se pode inferir
economia para resultados iguais. Fortran e CUDA no mesmo executável
produziram grades idênticas (v).

![Tempo de execução em 24 horas. Os círculos mostram as três repetições e os losangos mostram as medianas.](figures/24h-wall-time.pdf){#fig:daywall width=73%}

![Previsão de sete dias. Cada traço fino representa uma das dez repetições. A linha preta mostra a média aritmética. A tabela usa medianas.](figures/seven-day-timing.pdf){#fig:weektiming width=100%}

## Capital e memória

Os [preços](https://github.com/h0ffmann/ww3-gpu/blob/caefbd3/pubs/preprint/methodology-sample/brazil-kabum-price-snapshot.tsv)
combinam CPU e 16 GB de RAM de dezembro de 2026 (R$ 2.999,99 e R$ 2.508,75)
com uma oferta da GPU de maio de 2025 (R$ 12.399,90). O subtotal passa de
R$ 5.508,74 para R$ 17.908,64.

Com utilização igual e previsões consecutivas, o capital por unidade de
vazão é proporcional ao preço vezes a mediana do tempo. A redução estimada
é $1-(17908.64/5508.74)(t_{GPU}/t_{CPU})$. No notebook de 24 horas com vento
de 10 m/s, estimamos 42,0% frente ao Kokkos OpenMP, a opção mais rápida
na CPU, e 72,3% frente ao Fortran da NOAA (v). Quatro ciclos diários podem deixar recursos ociosos.
Não estimamos retorno financeiro. Excluímos as demais peças, energia,
refrigeração e operação.

Na rodada posterior de 24 horas, os picos da soma da memória residente dos
processos foram 335,6 MiB na NOAA, 4.725,9 na MetOcean (uma repetição
amostrada), 1.470,3 no Kokkos CPU e 566,2 no host com CUDA. Em sete dias,
foram 4.727,9 e 563,3 MiB na MetOcean e no host com CUDA. A memória da GPU
usada pelo modelo atingiu 1.576 MiB em ambos os casos posteriores.
A soma pode contar páginas compartilhadas mais de uma vez e a amostragem
pode perder picos. Os 16 GB são
uma hipótese de preço. Não testamos configurações menores.
Use `python3 pubs/preprint/component_cost.py` e consulte os
[registros](https://github.com/h0ffmann/ww3-gpu/tree/caefbd3/notebooks/executed).

## Quanto tempo a GPU esteve ativa?

Em três repetições de diagnóstico por horizonte com Nsight Systems, a
mediana da fração de tempo com atividade da GPU foi de 78,06% para 24 horas
e 78,69% para sete dias (v). O [procedimento](https://github.com/h0ffmann/ww3-gpu/blob/caefbd3/docs/log/2026-12-17-forecast-runtime-study.md)
conta uma vez os intervalos sobrepostos de kernels, cópias e inicialização
de memória. Após interrupções térmicas, limitamos o diagnóstico às CPUs
lógicas de 16 a 31. Essas frações não decompõem os tempos com 32 threads.
Os demais intervalos incluem espera e operações de entrada e saída. A CPU
pode trabalhar ao mesmo tempo que a GPU.

Os [registros de sete dias](https://github.com/h0ffmann/ww3-gpu/blob/caefbd3/docs/log/2026-12-17-kernel-times.tsv)
mostram 2.191 lançamentos por repetição. A mediana da soma das durações
dos kernels foi de 22,460 s (v). A propagação espacial respondeu por 58,3%
a 58,6% da soma. A sobreposição impede interpretar a soma como duração da
previsão.

## Medição do kernel CUDA puro

(v) Medimos `SET_IOBPA_PDLIB` na RTX 4090 com os dois arquivos CUDA
gerados. O Nsight Systems registrou 1,070 µs por execução na versão
gerada do Fortran e 1,152 µs na do Kokkos. A chamada no processador,
com sincronização, levou 4,675 e 4,484 µs, respectivamente. Cada valor
é a mediana de três médias de 20 chamadas após três aquecimentos.
O [procedimento e os dados](https://github.com/h0ffmann/ww3-gpu/blob/f07af2c/CUDA.md#rtx-4090-boundary-timings)
separam as medições do dispositivo e do processador.

As duas máscaras são idênticas. Os 9.881 indicadores coincidiram byte
a byte e todos eram zero. A máscara não exerce o ramo ativo. Nenhum
dos seis perfis de previsão registrou esse kernel. A comparação dos
13 arquivos de grade do Kokkos CUDA e dos seis perfis com o Fortran
do mesmo executável confirmou igualdade byte a byte. Esses arquivos
vieram da previsão híbrida. O CUDA puro não gerou uma previsão.
