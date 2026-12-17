# Uma previsão de ondas antes de o barco sair

**Matheus Hoffmann · UFRJ · 30 minutos, incluindo perguntas**

Roteiro de fala. Use um quadro e o [caderno de resultados](notebooks/speedups.ipynb)
já executado. Salve uma cópia local antes de sair de casa. No projetor, amplie
só o trecho em discussão. Deixe o terminal fechado.

## 0 a 3 min | A decisão

“Sou Matheus Hoffmann. Imaginem que amanhã, ao nascer do sol, um barco vai
sair da Baía de Guanabara. O vento mudou durante a madrugada. Se vocês
pudessem pedir uma nova previsão, até que horas ela ainda seria útil?”

Espere uma resposta. Anote a hora no quadro. Volte a ela no fim.

“Essa saída de barco é um exemplo. Hoje vou mostrar um experimento com
vento uniforme. Minha pergunta é se consigo entregar o mesmo cálculo de
ondas mais cedo. Para isso preciso de um relógio e de uma forma de conferir
a resposta.”

## 3 a 7 min | Como o computador representa o mar

Desenhe uma grade pequena. Em um ponto, desenhe duas setas de comprimentos
diferentes. Uma representa ondas que vêm de longe. A outra representa
ondas que o vento local está formando. Pergunte o que se perde se apagarmos
as setas e deixarmos apenas a altura das ondas.

“O modelo guarda quanta energia vem de cada direção para cada período de
onda. Chamamos essa tabela de espectro. O vento pode acrescentar energia,
a quebra das ondas pode retirá-la e as ondas levam energia de um ponto
para outro. O WAVEWATCH III repete essas contas até chegar à hora que
queremos prever.”

Passe o dedo de um ponto ao vizinho. Explique por que o cálculo de amanhã
depende do estado de hoje. [Leitura sobre o modelo](docs/ww3-manual/README.md).

## 7 a 11 min | Quem faz as contas

“Na versão que medi, o processador central, a CPU, ainda conduz a previsão
em Fortran e cuida dos arquivos. A placa de vídeo, a GPU, faz muitas contas
parecidas ao mesmo tempo. Kokkos é a biblioteca que permite escrever essas
contas em C++ e executá-las nos dois tipos de processador.”

Mostre a grade novamente. Convide uma pessoa a fazer a conta de cada ponto
e outra a transportar a tabela entre as duas. Pergunte o que acontece se
for preciso transportar tudo a cada passo.

“Por isso deixamos o espectro na placa entre etapas. É o sentido de
*residente*. Ainda há trabalho na CPU.” (v) [Divisão do trabalho](docs/log/2026-12-17-forecast-runtime-study.md).

## 11 a 16 min | Dois relógios

Escreva “24 horas no mar” no quadro. Abaixo, escreva “tempo de espera”.
Abra só a linha de 24 horas do caderno. Peça à turma que estime quantas
vezes 5,56 segundos cabem em 65,15 segundos.

“Usei uma grade de 241 por 41 pontos, vento de 10 m/s, um Intel Core
i9-14900 com 32 processadores lógicos e uma RTX 4090. Fiz três rodadas
por configuração. Ordenei os tempos e peguei o do meio. O Fortran da NOAA
com 32 threads levou 65,151 segundos. Com Kokkos na CPU foram 31,180.
Com a GPU foram 5,560. Dividindo o primeiro pelo último, chegamos a
11,72 vezes.” (v) [Medições de 24 horas](notebooks/executed/local-24h-32vcpu/summary.tsv).

O relógio mede o programa de previsão de uma grade, chamado `ww3_shel`.
Preparar entradas e publicar mapas leva tempo adicional. A validação
completa com os testes do WW3 segue pendente ⚠.

## 16 a 20 min | O teste da resposta

“Se dois mapas têm a mesma cor, os valores podem ser um pouco diferentes.
Como vocês procurariam essa diferença?”

Ouça uma sugestão. Mostre a verificação do [caderno de 24 horas](notebooks/executed/local-24h-32vcpu/24h-32vcpu-analysis.ipynb).
Explique que é possível ligar e desligar o trecho acelerado no mesmo
programa, manter as entradas e comparar cada byte do arquivo de grade.

“Nesse caso, a comparação interna deu o mesmo resultado. O arquivo da
versão MetOcean diferiu. Para saber se a previsão representa bem o mar,
precisaríamos também compará-la com observações, por exemplo de boias.”
(v) [Limites da comparação](docs/log/2026-12-17-forecast-runtime-study.md).

## 20 a 23 min | Por que o número muda

Mostre apenas o [resultado de sete dias](notebooks/executed/local-seven-day/summary.tsv).
“Agora temos dez rodadas por versão. A mediana passou de 219,885 segundos
com MetOcean em 32 processos para 25,085 com a GPU. O ganho foi de 8,77
vezes. Qual foi a outra coisa que mudou além da duração da previsão?”

Aponte para o nome do programa de referência. A comparação anterior usou
NOAA. Falta medir NOAA em sete dias ⚠. Evite atribuir a diferença só ao
horizonte. (v) [Entradas e versões](notebooks/speedups.ipynb).

## 23 a 27 min | Próximos experimentos

Apresente uma decisão por minuto. Diga o que faria você avançar ou parar.

1. **Comparar de novo.** Medir NOAA em sete dias com a mesma entrada e
   registrar versões, paralelismo e arquivos. [Critérios](https://github.com/h0ffmann/ww3-gpu/issues/489).
2. **Medir o tráfego.** Contar bytes entre CPU e GPU e localizar leituras
   para saída. Evitar cópias da grade inteira a cada passo.
   [Contadores](https://github.com/h0ffmann/ww3-gpu/issues/486).
3. **Mudar uma operação.** Comparar Kokkos e CUDA direto onde houver
   implementação equivalente. Preservar a ordem das contas. Um arquivo
   CUDA gerado cobre só parte do trabalho. Falta medir um modelo completo
   nessa versão ⚠.
4. **Conferir antes de publicar.** Repetir os testes do próprio WW3 na
   fase de validação. Se mudar um resultado reproduzível, investigar a
   primeira diferença antes de aceitar o ganho.

Volte à hora anotada. “Ganhamos tempo na conta. Para saber se chegamos
antes da saída do barco, falta cronometrar também a chegada dos dados
e a entrega do mapa.”

## 27 a 30 min | Conversa com a turma

Pergunte qual situação de mar a turma escolheria para desafiar o modelo.
Se ninguém perguntar, ensaie estas respostas.

- **Uma previsão mais rápida é mais precisa?** A rapidez permite testar
  mais cenários. A precisão exige comparação com o mar observado.
- **Por que ainda usar Fortran?** Ele coordena etapas e permite conferir a
  nova conta com a original.
- **Quantos pedidos à IA foram necessários?** Uma mudança pode exigir
  várias conversas. Sem uma amostra documentada só podemos mostrar
  cenários de esforço. [Método proposto](https://github.com/h0ffmann/ww3-gpu/issues/492).

## Ensaio e fontes

Cronometre uma passagem em voz alta. Se chegar aos resultados depois do
minuto 11, corte a dinâmica de transporte. Preserve a comparação de arquivos
e as perguntas. Se o projetor falhar, escreva os dois tempos de 24 horas
no quadro e peça a divisão.

Dê crédito a Pedro Veras Guimarães e Pedro Cruz ao apresentar o
[trabalho em conjunto](https://aixiv.online/abs/2611.01104). Para aprofundar,
indique [Ikuyajolu et al.](https://doi.org/10.5194/gmd-16-1445-2023) e o
[estudo de tradução do Fortran](https://arxiv.org/abs/2606.11356).

Para conferir os cálculos com as medições arquivadas, execute na raiz do
projeto (v). O [registro do estudo](docs/log/2026-12-17-forecast-runtime-study.md)
identifica a máquina, os limites e as versões.

~~~sh
uv run --locked --project notebooks --python 3.12 papermill notebooks/speedups.ipynb /tmp/speedups.ipynb -k python3
~~~
