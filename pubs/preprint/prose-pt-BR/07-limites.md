# Execução do caso completo em CUDA e limites {#sec:limits}

Em 5 de dezembro de 2026, o ww3-gpu na revisão `be2ead5` rodou o caso `full` em
um Intel Core i9-14900 e uma NVIDIA GeForce RTX 4090 (v). O programa principal
em Fortran rodou na CPU. O Kokkos CUDA integrou os termos fonte e calculou a
propagação em lotes, com o espectro residente na GPU. Também calculou na GPU a
altura significativa de onda. Medimos o tempo de execução do `ww3_shel` e
tomamos a mediana de três execuções por versão [@fullmodeltiming].

O CUDA residente levou 2,29 s, e o Kokkos OpenMP levou 13,89 s na estação de
trabalho compartilhada. O Fortran do MetOcean WW3 7.14.mos, com 24 processos MPI,
levou 58,32 s na comparação com CUDA. A razão entre os tempos foi de 25,47 (v).
Esse valor vale para as versões, o equipamento e o caso testados. O Fortran
do NOAA WW3 7.14 com OpenMP levou 27,75 s. A razão entre esse tempo e o do
CUDA foi de 12,12 (v).
Faltam medir a aceleração na previsão operacional e a contribuição de cada
otimização ⚠ [@fullmodeltiming].

A experiência de previsão a seguir usa outra grade e outra configuração paralela.
