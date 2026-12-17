# Contexto: um modelo oceânico portado por um modelo de linguagem {#sec:context}

Koldunov et al. [@koldunov2026] relatam o porte de um modelo oceânico inteiro por um modelo de
linguagem grande. O modelo é o FESOM2, um modelo de oceano e gelo marinho, e os autores trabalham
no Alfred Wegener Institute. O Claude Code, com o Claude Opus 4.7, traduziu o FESOM2 de Fortran
para C e depois de C para C++/Kokkos. As pessoas definiram a estratégia, revisaram os planos e os
diffs e encontraram erros de física e de validação. O agente leu, traduziu, construiu os
ambientes de teste, depurou, mediu o desempenho e escreveu a documentação.

A etapa em C é o centro do método de Koldunov et al. O código C limpo é a referência, e cada
kernel Kokkos mantém o original em C como "gêmeo". A regra de aceitação muda a cada etapa. Os
autores comparam o modelo em C com o Fortran por estatística: em cinco anos, a diferença RMS da
média é 0,006 °C na temperatura da superfície do mar. Só o modelo Kokkos Serial é idêntico byte a
byte, e só ao modelo em C. Os autores escrevem que a concordância bit a bit entre Fortran e C
"across compilers and arithmetic orderings is neither attainable nor necessary". Na GPU, os
autores aceitam diferenças até um teto registrado para cada campo.

O sucessor do WW3 também está em desenvolvimento. A NCEP Office Note 525 [@on525] decidiu
construir o sucessor como um modelo novo, num repositório novo (seção 3.3 do relatório). A seção
3.4.4 do relatório seleciona uma "abordagem dupla": o C++ é a linguagem inicial de
desenvolvimento, e o Rust é testado em paralelo ou depois do desenvolvimento em C++, conforme os
recursos. A mesma seção aceita o Fortran "somente como linguagem de solver" (tradução nossa). Distinguimos esse modelo futuro [@ww4] do WW3 medido aqui.

Ikuyajolu et al. [@ikuyajolu2023] levaram para GPUs os termos fonte da ação
de ondas do WW3 v6.07. Medimos o tempo do programa de grade única quando a
GPU executa rotinas selecionadas e a CPU mantém o controle em Fortran.
Verificamos também se os bytes da saída coincidem com os de uma compilação
específica do Fortran.
