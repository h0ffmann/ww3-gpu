---
title: "Modelos de ondas em GPUs"
subtitle: "Portes do WAVEWATCH III em C++/Kokkos e em Rust que precisam dar os bits do Fortran"
author:
  - name: Matheus Hoffmann
    orcid: 0009-0009-1056-7661
    affiliation: Escola Politécnica, Universidade Federal do Rio de Janeiro, Brasil
  - name: Pedro Veras Guimarães, PhD
    orcid: 0000-0002-1686-4722
    affiliation: Coorientador do primeiro autor. Universidade Federal de Santa Catarina, Brasil
  - name: Pedro Cruz, D.Sc.
    orcid: 0000-0002-2019-133X
    affiliation: Orientador do primeiro autor. Universidade Federal do Rio de Janeiro, Brasil
date: "2026-12-05"
version: "revisão em preparação (preprint, sem revisão por pares)"
lang: pt-BR
babel: brazilian
abstract-title: Resumo
keywords-title: Palavras-chave
abstract: |
  Este texto relata dois portes do modelo espectral de ondas WAVEWATCH III (WW3). Agentes de
  programação escreveram os dois portes, e os dois portes têm uma regra de aceitação só: o porte
  precisa dar os mesmos bits do Fortran. Uma tolerância é um diagnóstico e nunca é o veredito. O
  *ww3-gpu* mantém o WW3, e o Fortran chama código C++ escrito com Kokkos, atrás de uma flag de
  execução para cada rotina. A referência do ww3-gpu é o caminho Fortran do mesmo executável. O
  *chaceon* substitui o WW3 por Rust, compilado para a CPU, para SPIR-V (rust-gpu) e para PTX
  (Rust-CUDA). Nenhum Fortran roda no processo do chaceon, e a referência do chaceon é um WW3
  compilado em separado. O ww3-gpu porta a aproximação de interação discreta (DIA) da
  transferência entre quatro ondas. 310 entradas da matriz de regressão do WW3 selecionam a DIA, e 125 dessas
  entradas rodaram na CPU: as 100 entradas seriais e 25 das 50 entradas OpenMP. A DIA portada é
  idêntica byte a byte em cada uma das 125. Nenhuma entrada MPI rodou. A DIA
  ocupa 48,4 % do tempo próprio em uma thread, num caso de 9.520 pontos. O chaceon roda
  `ww3_grid`, `ww3_strt`, `ww3_prep` e `ww3_shel` sem Fortran, e 96 arquivos de saída são
  idênticos byte a byte à referência. Em um caso completo numa RTX 4090, o ww3-gpu produziu
  saídas de grade idênticas byte a byte às do caminho Fortran. A mediana do tempo de execução
  foi de 2,29 s, ante 58,32 s do MetOcean WW3 7.14.mos com 24 processos MPI. A matriz estrita de
  testes de regressão está pendente na revisão usada para medir os tempos.
keywords:
  - WAVEWATCH III
  - reprodutibilidade bit a bit
  - Kokkos
  - Rust
  - porte para GPU
  - agentes de programação
secPrefix: [Seção, Seções]
tblPrefix: [Tabela, Tabelas]
figPrefix: [Figura, Figuras]
tableTitle: Tabela
figureTitle: Figura
---
