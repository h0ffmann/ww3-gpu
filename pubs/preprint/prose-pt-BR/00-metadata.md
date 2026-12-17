---
title: "Modelos de ondas em GPUs"
subtitle: "Tempos de previsão do WAVEWATCH III e custo de acrescentar uma RTX 4090"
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
date: "2026-12-17"
version: "revisão em preparação (preprint, sem revisão por pares)"
lang: pt-BR
babel: brazilian
abstract-title: Resumo
keywords-title: Palavras-chave
abstract: |
  No caso de 24 horas com vento de 10 m/s, o uso da RTX 4090 com Kokkos reduziu a mediana de 31,180 s na CPU para 5,560 s. Com utilização igual, estimamos redução de 42,0% no custo dos componentes por unidade de vazão.
  Medimos a aceleração em GPU de previsões espectrais de ondas com o WAVEWATCH III.
  Para o primeiro membro de 24 horas com vento de 8 m/s, em uma grade de 241 × 41 pontos com resolução
  de 0,25°, a mediana do tempo de execução de `ww3_shel` em três rodadas foi de
  6,020 s com Kokkos CUDA residente em uma NVIDIA GeForce RTX 4090 e de 75,020 s
  com o Fortran da NOAA e 32 threads OpenMP em um Intel Core i9-14900, uma
  aceleração de 12,46 vezes (v). Os executáveis concordaram em todos os campos
  numéricos comuns desse membro. A comparação de tempos dos cinco membros e os
  testes estritos da matriz de regressão estão pendentes ⚠. O trabalho teve
  coorientação no LabECO, UFSC.
  [Comandos, tempos medidos e comparação das saídas](https://github.com/h0ffmann/ww3-gpu/blob/main/docs/log/2026-12-06-quarter-degree-24h-cuda-spot.md).
keywords:
  - WAVEWATCH III
  - reprodutibilidade bit a bit
  - Kokkos
  - previsão de ondas
  - porte para GPU
  - agentes de programação
secPrefix: [Seção, Seções]
tblPrefix: [Tabela, Tabelas]
figPrefix: [Figura, Figuras]
tableTitle: Tabela
figureTitle: Figura
---
