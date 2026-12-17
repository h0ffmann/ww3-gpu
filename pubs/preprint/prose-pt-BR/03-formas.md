# Duas formas para uma regra {#sec:shapes}

|                         | ww3-gpu (C++/Kokkos)                                                  | chaceon (Rust)                                   |
|:---------------------|:---------------------------------------|:-------------------------------------|
| Forma                   | Dentro do WW3: o Fortran chama C++ por um shim `bind(C)`, uma flag para cada rotina | Substitui o WW3: nenhum Fortran num processo do chaceon |
| Referência | NOAA WW3, derivação `cd057c92` | MetOcean `92e2cf66` [@metoceanww3] |
| Paridade na CPU contra  | o caminho Fortran do mesmo executável                                 | uma referência compilada em separado             |
| Alvos de dispositivo    | Kokkos 5.2.2, backend CUDA (`sm_89`); OpenMP na CPU                   | rust-gpu (SPIR-V, Vulkan) e Rust-CUDA (PTX)      |
| Espectro residente | Kokkos CUDA (RTX 4090) | SPIR-V (lavapipe, CPU) |
| Código analisado | 75.140 linhas C++ em 380 arquivos | Rust, `89a11e46` |
| Métodos formais         | consultas SMT, varreduras exaustivas                                  | uma prova em Lean 4 sobre a divisão de `f32`     |
| Licença                 | MIT, kernels em LGPL-3.0                                              | MPL-2.0                                          |

: Arquitetura dos dois portes [@ww3gpu; @chaceon]. A coluna Rust descreve o
projeto paralelo. As medições de previsão cobrem apenas o WW3. {#tbl:shapes}

A rota Kokkos mantém todos os programas do WW3 e substitui uma rotina de cada vez. Por isso, um
regtest consegue isolar o efeito de uma rotina. A rota Rust precisa reconstruir os programas, os
formatos de arquivo e o laço de tempo antes de comparar uma execução inteira. Depois disso, nenhum
Fortran sobra para dividir estado com o porte.

O registro de progresso do ww3-gpu para a NOAA [@noaarecord] guarda os resultados de CPU do
runtime ww3-gpu inteiro, com o espectro residente, e os limites desses resultados. O porte da DIA
também está publicado sozinho, como ww3-dia-gpu-v2 [@diagpuv2]. O repositório ww3-dia-gpu-v2
compara o porte com um kernel CUDA anterior da mesma rotina.

A @fig:runtimes mostra os seis runtimes de `scripts/ww3-gpu.sh`. A referência
do projeto é o WAVEWATCH III `7.14.mos-92e2cf6` da MetOcean, no commit
`92e2cf66` [@metoceanww3]. O comando `--ww3` compila essa versão. O
`--chaceon --cpu` compara seus resultados com essa versão, compilada com o
switch do chaceon. O comando `--ww3-gpu` roda o porte Kokkos em OpenMP ou CUDA.
Os testes estritos comparam os caminhos Kokkos e Fortran do mesmo executável.
O script também usa `--ww3-noaa` para comparar a execução Kokkos com a base
NOAA do fork em `03adda91`. A paridade estrita do Kokkos com a versão da
MetOcean ainda está pendente ⚠. O `--chaceon --gpu` para com código de saída 5.
O runtime do WW4 também retorna esse código quando o caso exige uma parte que
ainda falta.

![Os seis runtimes e a comparação prevista com a referência da MetOcean.
O teste de paridade do Kokkos usa o caminho Fortran do mesmo executável.
Desenho do Archify a partir de `docs/archify/ww3-gpu-runtimes-pt.json`
[@ww3gpu].](figures/runtimes.pt-BR.pdf){#fig:runtimes width=100%}
