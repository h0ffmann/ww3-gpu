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
version: "v5 (preprint, sem revisão por pares)"
lang: pt-BR
babel: brazilian
abstract-title: Resumo
keywords-title: Palavras-chave
abstract: |
  Medimos a execução do WAVEWATCH III em uma grade no Intel Core i9-14900 com 32 CPUs lógicas
  e uma NVIDIA RTX 4090. Para 24 horas, 241 × 41 pontos e vento de 10 m/s, as medianas de três
  rodadas foram 65,151 s no Fortran da NOAA, 31,180 s no Kokkos OpenMP e 5,560 s no Kokkos
  CUDA híbrido. Com a GPU, a vazão do Kokkos foi 5,61 vezes maior. Os picos observados de
  memória residente no host foram 1.470,3 MiB no Kokkos CPU e 566,2 MiB com CUDA. Com
  utilização igual, 16 GB de RAM em ambos os cenários e um preço histórico da GPU, o capital
  estimado em componentes por unidade de vazão caiu 42,0%. As estimativas anteriores de 12,46
  vezes e 73,9% usaram o Fortran da NOAA e vento de 8 m/s. Para sete dias, as medianas de dez
  rodadas foram 219,885 s no Fortran da MetOcean e 25,085 s no CUDA híbrido (8,77 vezes). As
  grades nativas diferiram, portanto não estimamos economia para saídas equivalentes em sete
  dias. No mesmo executável, os arquivos de grade do Fortran e do CUDA coincidiram. Faltam os
  testes completos de regressão. Excluímos outros componentes e custos operacionais.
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
