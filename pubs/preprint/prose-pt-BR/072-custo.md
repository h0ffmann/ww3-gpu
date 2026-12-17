# Custo de acrescentar uma RTX 4090

A comparação original mudou o programa e o processador. Para avaliar a compra
da placa, comparamos também Kokkos OpenMP e CUDA no mesmo i9-14900. A CPU
continua a executar o controle em Fortran. A grade tem 241 × 41 pontos.
Usamos 32 CPUs lógicas. A tabela mostra a mediana em segundos de três rodadas
de 24 horas ou dez de sete dias (v). Faltam os testes estritos nessas revisões ⚠.

| Horizonte e vento | NOAA | MetOcean | Kokkos CPU | Kokkos CUDA |
|---|---:|---:|---:|---:|
| 24 h, 8 m/s | 75,020 | 136,990 | 42,630 | 6,020 |
| 24 h, 10 m/s | 65,151 | 108,730 | 31,180 | 5,560 |
| 168 h, 10 m/s | n/d | 219,885 | n/d | 25,085 |

O [primeiro caso](https://github.com/h0ffmann/ww3-gpu/blob/main/docs/log/2026-12-06-quarter-degree-24h-cuda-spot.md)
deu 12,46 vezes frente à NOAA. Nos [testes posteriores](https://github.com/h0ffmann/ww3-gpu/blob/main/notebooks/speedups.ipynb)
de 24 horas, os fatores foram 11,72 frente à NOAA e 5,61 frente ao Kokkos
na CPU. Os arquivos nativos da grade coincidiram com CUDA. Em sete dias,
o fator de 8,77 usa a MetOcean, cuja saída diferiu. Não se pode inferir
economia para resultados iguais. Fortran e CUDA no mesmo executável
produziram grades idênticas (v).

## Capital e memória

Os [preços](https://github.com/h0ffmann/ww3-gpu/blob/main/pubs/preprint/methodology-sample/brazil-kabum-price-snapshot.tsv)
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
pode perder picos. Não há essas medidas no primeiro caso. Os 16 GB são
uma hipótese de preço. Não testamos configurações menores.
Use `python3 pubs/preprint/component_cost.py` e consulte os
[registros](https://github.com/h0ffmann/ww3-gpu/tree/main/notebooks/executed).
