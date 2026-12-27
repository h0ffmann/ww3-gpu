# Resultados

## O que os registros permitem contar

O arquivo público da versão 12 contém 52 registros de interação com resumos SHA-256 distintos (v). A conferência recuperou os arquivos publicados e comparou os prefixos divulgados com os resumos calculados. Os dez resumos do levantamento anterior aparecem no conjunto mais recente. A diferença entre os inventários documenta uma ampliação da visibilidade do processo. Não se pode concluir que todas as interações acrescentadas ocorreram depois do primeiro levantamento.

| Categoria do arquivo | Registros | Turnos informados |
|:---|---:|---:|
| Investigação | 38 | 522 |
| Verificação | 7 | 490 |
| Redação | 6 | 46 |
| Experimentos | 1 | 7 |

: Classificação atribuída no depósito público (v). Reprodução com `just publications-evidence`. Cinco registros de investigação não informam o número de turnos.

Os 1.065 turnos informados são uma soma dos metadados disponíveis. Um arquivo pode ser continuação de outro. O registro 606, por exemplo, dá continuidade ao 600. O registro 607 retoma o 605. Um resumo criptográfico distinto identifica outro arquivo, mas não garante que seu conteúdo seja inteiramente novo. A análise não transforma essa soma em duração, esforço ou número de sessões independentes.

Outra dificuldade é a identificação da ferramenta. Os registros 542 a 544 usam um formato compatível com uma ferramenta e indicam modelos de outra família. Os registros 594 a 597 descrevem atividades em OpenCode. Uma contagem que observasse apenas o formato de exportação atribuiria as interações a uma categoria inadequada.

A categoria de experimentos contém apenas um arquivo. Seria incorreto concluir que o projeto realizou um único experimento com apoio de IA. Nos registros de verificação também aparecem medições e análises de arquivos. Os rótulos descrevem a finalidade principal declarada pelo depositante.

## O resultado do software

O caso global parte de um estado calmo e avança uma hora simulada. A máquina contém um Intel Core i9-14900 e uma NVIDIA GeForce RTX 4090. A referência usa o MetOcean 7.14 com 32 linhas de execução OpenMP. O híbrido usa oito linhas no processador e uma GPU. A janela inclui a inicialização e a escrita nativa. A preparação do vento e a conversão posterior das saídas ficam fora dela [@archive; @aixiv].

<!-- include: table-pt -->

: Tempos individuais do caso global (v). A coluna ajustada desconta a pausa registrada em cada execução. Reprodução com `just publications-evidence`. Regressão completa pendente ⚠.

![Tempos de cada execução. Os círculos vazios indicam o tempo total e os pontos cheios, o tempo ajustado. As escalas verticais são diferentes. A linha tracejada marca a mediana ajustada.](build/publications/trials-pt.pdf){width=150mm}

O programa de controle térmico interrompia a execução de referência ao atingir 90 °C e a retomava após o resfriamento até 75 °C. O desconto dessas interrupções não elimina possíveis mudanças de frequência do processador. Para quem aguarda a previsão, o relógio continua correndo durante uma pausa. Por esse motivo o relatório apresenta as duas razões.

A mediana dos tempos totais foi de 1.850,325 s na referência e 98,772 s no híbrido. A razão entre elas foi de 18,73. Quando se descontam as pausas de cada ensaio antes de ordenar os tempos, a mediana da referência passa a 1.845,114 s. A razão correspondente é

$$
R=\frac{1\,845{,}114}{98{,}772}\simeq 18{,}68 .
$$

A inicialização consumiu medianas de 2,79 s e 2,96 s, respectivamente (v). O híbrido levou um pouco mais de tempo nessa etapa. A economia observada precisa, portanto, ser explicada pelas demais partes da execução. Os resultados da experiência com lotes maiores e a divisão do trabalho por destino oferecem hipóteses para essa economia.

## Até onde vai a explicação

A leitura dos registros originais permitiu ir além da tabela de tempos. Em cada uma das três execuções do híbrido, o espectro completo atravessou uma vez a ligação entre o processador e a GPU. O contador do espectro não registrou uma cópia integral de volta. A saída de altura transferiu 2.250.076 bytes para o processador, exatamente quatro bytes por ponto de mar. O contador da saída e o contador do espectro medem objetos diferentes.

As medianas dos tempos de integração das fontes, propagação espacial e propagação espectral foram, respectivamente, 68,585 s, 16,555 s e 9,704 s (v). A primeira etapa ocupou cerca de 69% do intervalo mediano. Cada execução processou 1.687.557 espectros na integração das fontes, distribuídos por três chamadas. O dado foi obtido nos registros das próprias execuções usadas na comparação global.

Um perfil separado acompanhou 162 horas simuladas na revisão `d59effa`. O tempo acumulado da propagação espacial correspondeu a 47,47% do tempo do processo. A propagação espectral representou 27,49% e a integração dos termos de fonte, 24,21% (v, registros de etapas da RTX 4090). Os tempos internos de cópia e de execução na GPU estão incluídos nos respectivos intervalos. Somá-los novamente produziria uma duração artificialmente elevada.

![Tempos inclusivos das etapas no híbrido. Para uma hora, cada mediana é dividida pela mediana do processo. O caso de 162 horas corresponde a uma única execução.](build/publications/profile-pt.pdf){width=150mm}

A prioridade de otimização muda de um caso para o outro. Concentrar todo o esforço na propagação espacial com base no perfil longo deixaria de lado o maior custo observado no ensaio curto. Os dois casos diferem também no vento, no estado inicial e nas saídas. Seria necessário controlar esses fatores para atribuir a inversão à duração da previsão.

Esse perfil ajuda a selecionar a próxima investigação. Não revela qual parcela do ganho global veio de cada otimização. Para responder a essa pergunta seria necessário medir também a referência por etapa e repetir o caso variando uma decisão de cada vez. A razão de 18,68 compara as duas configurações completas.

A auditoria dos seis arquivos de altura encontrou 6.404.174 bytes em cada um. A comparação direta confirmou a igualdade de todo o conteúdo. Ventos e arquivos de configuração textual também coincidiram. O resultado é restrito ao ciclo, à duração e às variáveis preservadas. A questão dos arquivos de definição permanece aberta.

## Confronto com as entregas propostas

**D1. Configuração e referência.** Há registros de máquina, parâmetros, vento, configuração textual, saída e tempos para o caso global. A conferência das definições binárias e a reprodução independente do conjunto operacional completo permanecem pendentes. A entrega é parcial.

**D2. Perfil de desempenho.** Os tempos por etapa permitem localizar os maiores custos do replay acelerado. O plano original inclui também o perfil da referência com um e vários processos MPI. O perfil apresentado aqui não encerra essa comparação.

**D3. Avaliação das etapas em Fortran.** O projeto documenta configurações de referência e compara programas. Faltam comparações controladas que isolem os ganhos de compilação, configuração e refatoração previstos na sequência inicial. A escolha da melhor configuração para o laboratório permanece em aberto.

**D4. Infraestrutura de verificação.** O comparador e a matriz foram desenvolvidos. A política posterior abandonou os testes isolados de rotinas como critério de aceitação. O produto difere do compromisso original. O caso da potência inteira fundamenta a mudança, cuja aceitação acadêmica cabe à orientação.

**D5. Porte e avaliação na GPU.** Há rotinas integradas e previsões medidas na RTX 4090. A H100 prevista não foi o equipamento desse ensaio. A regressão completa da revisão medida e a decisão de uso operacional continuam pendentes.

**D6. Divulgação.** O repositório, o arquivo de software e as edições do aiXiv permitem consultar procedimentos e resultados. A presente monografia organiza o histórico. A revisão pelos orientadores, a defesa e o depósito ainda integram essa entrega.

# Discussão

## O que pode ser transferido para outro projeto

Três práticas podem ser aplicadas antes de conhecer os detalhes de outro modelo. A primeira é manter uma referência executável pelo mesmo caminho de chamada. A segunda é registrar um caso em que a rotina seja efetivamente usada. A terceira é preservar a observação que levou à rejeição de uma mudança. Juntas, essas práticas permitem que uma nova sessão retome o problema sem depender da memória do agente anterior.

A transferência tem limites. Um modelo que usa reduções distribuídas sem ordem fixa pode não reproduzir os próprios resultados bit a bit. Nesse cenário, o primeiro experimento deve investigar a repetibilidade da referência. O contrato de aceitação precisa ser definido pelos pesquisadores do modelo antes de avaliar a tradução. O resultado obtido no WW3 não decide esse contrato por eles.

## O papel do engenheiro

O registro 608 mostra que uma observação sobre uso de memória pode iniciar uma sequência de experimentos. A passagem da observação à hipótese exige saber que a memória adicional pode financiar lotes maiores. A passagem da hipótese ao ensaio exige escolher o caso, preservar o espectro e controlar a temperatura. O julgamento final exige decidir se a saída observada é suficiente para o uso pretendido.

Parte dessas ações foi mediada por agentes. A responsabilidade do engenheiro aparece na definição das restrições e na avaliação das exceções. A revisão da política de testes é um exemplo mais informativo dessa participação do que uma contagem de alterações. Ela muda o que o pesquisador pode afirmar depois de uma execução bem-sucedida.

## Ameaças à validade

**Seleção documental.** Os autores escolheram as conversas depositadas e puderam remover informações pessoais. Uma tarefa longa pode aparecer em poucos trechos. Um episódio bem documentado pode receber mais atenção do que outro de importância semelhante. A ausência de um registro não demonstra que a atividade não ocorreu.

**Atribuição.** Uma linha de coautoria em uma alteração indica crédito declarado. A autoria técnica de cada trecho não pode ser recuperada por simples contagem dessas linhas. Uma sugestão rejeitada pode ter sido intelectualmente útil sem deixar código no produto.

**Comparabilidade.** A referência e o híbrido diferem em opções de execução e arquivos de definição. A igualdade da altura significativa limita algumas hipóteses de erro, mas não elimina todas. A ausência de um terceiro grupo que realizasse o mesmo desenvolvimento sem IA impede medir um efeito causal sobre a produtividade.

**Validade externa.** O estudo acompanha um projeto, um conjunto de pesquisadores e um ambiente de hardware. Outros grupos podem enfrentar custos distintos para revisar código, acessar aceleradores e preservar históricos. A generalização defendida é a possibilidade de testar os procedimentos em outro contexto.

## Um experimento futuro sobre produtividade

Uma avaliação prospectiva poderia selecionar tarefas comparáveis antes de iniciar o porte. Grupos com e sem assistência receberiam a mesma especificação e o mesmo acesso ao código de referência. O desfecho principal seria o tempo até uma alteração aceita por revisão independente, incluindo investigação, espera por execução e correções.

O estudo deveria acompanhar também divergências encontradas depois da aceitação. Uma implementação entregue mais cedo pode transferir trabalho ao revisor. Separar as horas de desenvolvimento das horas de revisão permitiria identificar esse deslocamento. A publicação das tarefas e dos critérios antes da execução reduziria a liberdade de escolher apenas exemplos favoráveis.

# Conclusão

O desenvolvimento do ww3-gpu mostrou que a pergunta decisiva para orientar um agente é qual comportamento precisa sobreviver à tradução. A resposta depende do executável, dos dados e do observável. O caso da potência inteira mostrou que a expressão de origem, sozinha, pode ser insuficiente. A investigação da memória temporária mostrou que a compilação para CPU pode deixar de exercer o mecanismo de uma falha na GPU.

A metodologia proposta associa cada tarefa a uma referência, uma restrição aritmética, um teste capaz de refutar a tradução e uma decisão registrada. A contribuição da IA aparece nas atividades que o arquivo público permite identificar. O histórico documenta participação na investigação, na escrita, na verificação e na experimentação. Não permite calcular uma economia de horas de engenharia.

A razão de 18,68 e a igualdade dos seis arquivos de altura constituem resultados do software produzido. As próximas etapas técnicas são comparar as definições de modelo, completar a regressão da revisão medida e investigar a escala do problema em outros equipamentos. Para a pesquisa em engenharia de software, o passo seguinte é avaliar prospectivamente o esforço de desenvolvimento e de revisão.

\appendix

# Cronologia documentada

As datas correspondem à autoria registrada no Git. Cada identificador abre a alteração completa. A seleção acompanha o argumento dos capítulos anteriores. O comando de reprodução percorre todo o histórico alcançável, inclusive mudanças fora desta seleção.

```{=latex}
\begin{spacing}{1.20}
```

<!-- include: history -->

```{=latex}
\end{spacing}
```

# História editorial do aiXiv

```{=latex}
\begin{spacing}{1.20}
```

<!-- include: editions -->

: Arquivos recuperados em 27 de dezembro de 2026 (v). Os links levam ao PDF de cada edição. Os resumos completos estão no arquivo de evidências.

A comparação distingue o registro de uma versão do arquivo que ele distribui. As versões 2, 3 e 4 oferecem o mesmo PDF, embora os metadados tenham evoluído. Uma contagem de edições teria superestimado o número de mudanças no corpo do artigo. A versão 12 coincide byte a byte com o PDF preservado na revisão `1d90fde`.

A passagem da versão 10 para a 11 reduziu o texto de vinte para duas páginas. A redução coincidiu com a mudança do resultado em destaque. A versão 12 recuperou a descrição dos métodos em oito páginas. Para interpretar uma série de versões, é necessário ler a descrição do caso antes de comparar os números presentes nos títulos.

```{=latex}
\end{spacing}
```

# Índice das interações públicas

Cada número remete à página pública da interação. A classificação segue o depósito e preserva a distinção entre o formato da exportação e o modelo declarado. O arquivo de evidências registra o resumo SHA-256 de cada item.

<!-- include: directory -->

## Como ler o índice

Os registros 565 a 572 ajudam a reconstruir a fase exploratória. Os itens 573, 578 e 580 tratam da verificação na GPU. De 582 a 593 predominam dúvidas sobre comunicação, compilação e cobertura. As interações 600 e 606 devem ser lidas em conjunto para acompanhar o confronto entre as saídas e os tempos. A interação 608 registra a passagem da hipótese de memória à investigação do particionamento.

Para estudar a redação, o leitor pode confrontar os registros 605 e 607 com as versões 10 e 11 do manuscrito. Uma mudança na formulação do ganho deve ser conferida na tabela de origem antes de ser interpretada como nova medição.

# Protocolo de reprodução

## Histórico e arquivos

Em uma cópia completa do repositório, os comandos abaixo conferem o recorte histórico e reconstroem os resumos das medições. A montagem da monografia opera localmente sobre os inventários preservados.

```bash
git rev-list --count 7ec90c1
git rev-list --count --merges 7ec90c1
python3 pubs/preprint/evidence.py
just publications-evidence
just thesis
```

Para conferir os arquivos binários originais, o diretório informado ao comando seguinte deve conter as três execuções de cada configuração, com os tempos e registros de inicialização. O programa apenas lê os arquivos.

```bash
python3 scripts/publication_audit.py "$CASO" > auditoria.tsv
diff -u pubs/shared/raw.tsv auditoria.tsv
python3 scripts/publication_profile.py "$CASO" > perfil.tsv
diff -u pubs/shared/profile.tsv perfil.tsv
```

A ausência do diretório original permite conferir a aritmética das tabelas, mas impede repetir a comparação direta dos arquivos. A distribuição pública não inclui conversas privadas nem os diretórios locais de execução.

## Exemplo de instrução para uma nova rotina

A formulação abaixo é uma síntese metodológica, elaborada depois dos episódios estudados. Não é uma transcrição de conversa.

> Identifique a rotina e a revisão de referência. Descreva os índices e a ordem das operações. Localize um caso em que a chamada ocorra. Preserve a implementação original selecionável. Registre a primeira diferença encontrada, antes de propor qualquer mudança de critério. Informe quais caminhos o caso não exercitou.

O revisor deve conseguir localizar a fonte, identificar a mudança, repetir a comparação e explicar os limites da conclusão. Quando uma dessas ações não é possível, o registro deve especificar qual informação falta.
