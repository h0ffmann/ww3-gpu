# Escadas de evidência {#sec:ladders}

O retrato de 17 de dezembro do ramo `main` em `caefbd3` registra 1.023
rotinas do WW3. As linhas se sobrepõem. Uma tradução pode existir antes
da integração e uma rotina integrada pode ainda não ter teste de regressão.

| Evidência | Rotinas | Fração das linhas Fortran |
|:---|---:|---:|
| Tradução em C++ disponível | 344 | 29,34% |
| Chamada pelo WW3 | 91 | 9,11% |
| Evidência de regressão registrada | 28 | 3,77% |

: Inventário Kokkos (v). Execute `python3 scripts/port_score.py --check` e
consulte `site/data/port_score.tsv` na revisão indicada [@ww3gpu]. {#tbl:ladders}

As 28 rotinas representam 99,2% do tempo próprio de um perfil anterior
com uma thread na grade de 120 × 80. Essa fração não mede o tempo de
atividade da RTX 4090 nas previsões. Uma rotina pode usar os dois
processadores e o trabalho da CPU e da GPU pode se sobrepor.
