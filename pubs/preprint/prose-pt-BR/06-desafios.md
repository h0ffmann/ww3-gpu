# Desafios: os testes de regressão são grandes {#sec:challenges}

Os testes de regressão do WW3 são o único juiz do porte Kokkos, e esses testes são grandes. A
@tbl:regtests dá o tamanho da matriz no commit `80644ba9` do fork, contado em 2026-10-18.

| Conjunto de entradas do `matrix.base`                              | Entradas          | Fração |
|:-------------------------------------------------------------------|:------------------|:-------|
| Todas as entradas                                                  | 758, em 60 testes | 100 %  |
| Entradas com a DIA (`NL1`)                                         | 310               | 41 %   |
| Entradas com a física ST4 (`ST4`)                                  | 136               | 18 %   |
| Entradas que o preset residente consegue selecionar                | 7 (todas seriais) | 0,9 %  |
| Regtests selecionados do ww3-gpu                                   | 5, e o par `ww3_ts1` | 0,7 % |

: Tamanho da matriz de regressão do WW3. Fonte: ww3-gpu `regtests/README.md` em `58167d7`,
contagens de `just ww3-gpu-matrix-list`. A contagem de todas as entradas é o número de linhas que
o `matrix.base` escreve, e uma seção de máquina consegue desligar algumas dessas linhas.
{#tbl:regtests}

O registro de dezembro [@noaarecord, seção 5] relata zero diferenças em
três seleções (v). O OpenMP com uma thread cobriu 104 entradas e quatro
verificações do controlador (2.317 comparações, `a63f08e` com mudanças
locais). O CUDA cobriu 41 entradas (946 comparações, `5083a44`). O CUDA
residente cobriu sete entradas e quatro verificações (190 comparações,
`f31d181`). As seleções se sobrepõem. Esses testes anteriores não
certificam as revisões das previsões posteriores.
