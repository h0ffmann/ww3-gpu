# Metodologia de pesquisa

## Delineamento do estudo

O estudo acompanha um único projeto ao longo do tempo. A unidade de análise é o episódio de engenharia, definido por uma decisão técnica e pela observação que permitiu mantê-la, corrigi-la ou abandoná-la. O desenho segue a preocupação dos estudos de caso em engenharia de software com a descrição do contexto e da cadeia de evidências [@case].

O recorte começa no primeiro registro do laboratório, em 11 de setembro de 2026, e termina na revisão pública `7ec90c1`, de 23 de dezembro do mesmo ano. Para o histórico editorial, inclui-se também a versão 12 do aiXiv. A data de uma alteração no Git, a data de uma medição e a data de publicação de um relato podem divergir. A cronologia usa a data de autoria para localizar mudanças e as datas do arquivo público para localizar edições.

A seleção buscou episódios com mecanismos de falha distintos. A potência inteira permite discutir o executável tomado como referência. A sobreposição de memória permite examinar uma falha específica do dispositivo. A divisão da propagação por linhas permite examinar uma otimização aceita sob uma restrição aritmética. O arquivo de altura fornece um quarto exemplo, no qual a dúvida se refere ao alcance da conclusão.

## Construção do corpus

O histórico alcançável a partir da revisão de corte contém 1.534 alterações, incluindo 474 integrações com mais de um pai (v). A contagem inclui automação, texto, infraestrutura e código. Para evitar que uma integração e todas as suas alterações sejam interpretadas como tarefas independentes, a análise conserva três unidades separadas. São elas o registro Git, a solicitação de integração e o registro público da interação com um agente.

O inventário anterior classificava 378 solicitações integradas até 17 de dezembro. A verificação da ancestralidade confirma que 375 delas pertencem à história de `caefbd3`. Três mudanças de documentação chegaram a ramos intermediários. O comando que percorre apenas o primeiro pai depois desse corte encontra outras 20 mensagens de integração no formato usado pelo GitHub (v). Essa segunda seleção é sintática. Não se presume que abranja integrações realizadas com outras estratégias.

Entre as 378 solicitações classificadas, 131 tratam de documentação, 71 de funcionalidades, 53 de manutenção, 50 de testes, 26 de correções, 22 de desempenho, 18 de construção e sete de integração contínua (v). O inventário usou o prefixo em 130 casos e a leitura do título em 248. Uma mudança com vários objetivos recebe uma única classe. A distribuição caracteriza a organização do histórico e não fornece uma medida das horas trabalhadas.

## Procedimento de análise

Para cada episódio, a leitura começa com a pergunta registrada na época. Em seguida, procura-se a revisão anterior à mudança e identifica-se o comportamento que deveria permanecer estável. O passo seguinte é localizar a alteração e confrontar a mensagem com a implementação correspondente. Por fim, busca-se uma observação independente da descrição do agente.

A consulta às revisões formais no GitHub para as solicitações 120, 515 e 520 não retornou pareceres no momento da consulta (v, 27 de dezembro de 2026). Esses três casos correspondem à investigação de regressão, à mudança de desempenho e ao manuscrito. A integração de uma mudança não comprova a existência de uma avaliação independente. Comentários informais e discussões fora do repositório não aparecem necessariamente nesse campo.

A classificação distingue três situações. Uma afirmação verificada indica a operação que permitiu conferi-la. Uma interpretação associa uma decisão ao efeito esperado, com as alternativas ainda plausíveis. Uma lacuna identifica a observação necessária para decidir a questão. Aplica-se a mesma distinção às decisões bem-sucedidas e aos erros.

O conjunto de fontes abrange o histórico público, os registros de decisões, os planos de melhoria, as investigações datadas, os manuscritos e as interações disponibilizadas pelos autores. Arquivos de execução preservados servem à conferência técnica de resultados publicados. Conversas privadas não integram o corpus. O apêndice apresenta o procedimento de contagem e os vínculos com o arquivo público.

# Da aprendizagem do modelo à previsão global

## Setembro de 2026. O laboratório e o primeiro núcleo

O primeiro registro, `b43a6d3`, apresenta o repositório como laboratório para aprender o WAVEWATCH III. A comparação entre o processador i9 e a RTX 4090 aparece no mesmo dia. O interesse em desempenho, portanto, antecede a primeira tradução. Os registros públicos 568, 569 e 571 tratam da organização de exemplos, da identificação do modelo e de sua execução. São fontes sobre as perguntas iniciais. A numeração atribuída no depósito não estabelece a ordem em que as perguntas surgiram.

Em 13 de setembro foram incorporados um ambiente de compilação e instruções de trabalho. A existência de um plano para uma H100 registra a ambição inicial. Quando a pesquisa passou a usar outra máquina, essa diferença tornou-se parte do resultado a explicar. Uma previsão de ganho em determinado equipamento não se converte em medição por constar de um plano.

A primeira tradução da interação não linear, em 15 de setembro, veio acompanhada de um comparador e de uma interface entre linguagens. Os registros `423f0c0`, `5e93a99` e `94ac744` permitem separar três decisões. Era necessário representar o cálculo em C++, observar diferenças de saída e permitir que o programa original escolhesse entre caminhos. O valor da interface ficou mais claro quando a referência isolada se mostrou insuficiente.

## Outubro. A mudança de critério

O histórico de outubro registra duas mudanças de julgamento. A primeira diz respeito à ordem das tarefas. Uma rotina pequena, bem descrita e fácil de testar pode render uma demonstração rápida. Entretanto, o limite de economia de tempo é o que ela consome na execução real. A decisão registrada em `c2aceae` dá prioridade ao custo observado.

A segunda mudança diz respeito à correção. A primeira estratégia usava entradas capturadas para comparar uma rotina isolada. Esses exemplos facilitavam a investigação local, mas deixavam de fora o modo como o compilador construía o executável completo. A decisão ADR-0010 passou a dar à regressão do próprio WW3 o papel de julgar a tradução. O episódio da potência inteira mostra a consequência prática dessa escolha.

Em meados do mês, a permanência do espectro na GPU criou outro tipo de obrigação. Antes, uma cópia frequente podia ocultar a ausência de uma sincronização. Depois, cada operação no processador que alterasse o estado precisava tornar explícito o que modificara. As revisões `135a3e6`, `c88c756` e `8eab96d` registram a sequência entre mecanismo, diagnóstico e regra permanente.

A interpretação retrospectiva exige cuidado. A presença atual de uma regra não significa que ela orientasse o primeiro ensaio. A diferença entre a primeira implementação e a política posterior permite observar o aprendizado do projeto.

## Novembro. A pesquisa passa a ter versões públicas

As três primeiras edições do aiXiv são de 11 de novembro. O histórico editorial distingue a publicação inicial, a resposta à conferência das alegações e uma alteração de classificação. A revisão de metadados é relevante para entender a circulação do trabalho, embora não corresponda a uma nova execução.

O depósito torna visível uma dificuldade de atribuição. É possível localizar a descrição de uma atividade em uma conversa e encontrar uma mudança relacionada no Git. Ainda assim, dois registros sobre o mesmo evento continuam sendo um único episódio. Para evitar dupla contagem, o estudo apresenta a interação como contexto e o arquivo alterado como evidência do que entrou no programa.

## Dezembro. Do diagnóstico local à comparação de configurações

Em 5 de dezembro, uma discrepância em altura significativa levou à análise da memória temporária de uma equipe de processamento. Em seguida, os registros de comparação passaram a distinguir a execução de um dia, a matriz em CUDA e casos com o espectro residente. Cada resultado se refere à revisão que o produziu. A execução de uma matriz em dezembro não certifica uma otimização introduzida semanas depois.

A publicação da interface de execução em 15 de dezembro ampliou as possibilidades de uso. Tornou-se possível separar a instalação de um programa já compilado do trabalho de preparar o caso. Essa separação também exige informar se um tempo abrange a preparação, o processo numérico ou a conversão posterior.

As versões 4 a 8 do aiXiv, publicadas entre 15 e 17 de dezembro, incorporaram a evolução dos horizontes de previsão, o inventário de mudanças, a atividade da GPU e as figuras associadas aos registros de execução. As versões 9 e 10, de 21 de dezembro, deram destaque às comparações regionais e à forma de apresentá-las. A passagem para a grade global nas versões 11 e 12, em 23 de dezembro, alterou a pergunta experimental. O tempo de uma hora global não prolonga uma série temporal de previsões regionais.

A versão 11 condensou o resultado em duas páginas. A seguinte retomou o contexto científico, o desenho experimental e os limites da conclusão. O que se perde na redução de um texto também é um dado metodológico. Sem a descrição das pausas, por exemplo, dois leitores podem calcular razões diferentes a partir da mesma tabela e acreditar que um deles errou.

# Organização do trabalho assistido por IA

## Do pedido aberto à tarefa verificável

O caso da memória disponível na GPU oferece um exemplo. No registro público [608](https://aixiv.online/trace/608/view), o usuário parte da baixa ocupação da memória e pergunta se o programa poderia usar mais espaço para terminar antes. A hipótese proposta na interação é que lotes maiores reduziriam o número de chamadas. O ensaio solicitado preserva a grade global, o espectro completo e a aritmética.

A pergunta original admitia muitas mudanças, inclusive reduzir a resolução. A definição de um caso fixo elimina esse atalho. O arquivo de saída permite ainda rejeitar uma configuração rápida que altere o resultado observado. O papel do engenheiro aparece na escolha das condições que tornam uma resposta aceitável.

O registro reúne trechos selecionados. Uma das mensagens cita um tempo individual que não coincide exatamente com a linha de ensaio preservada na tabela de investigação. É possível que se trate de repetições distintas. Sem identificador comum, a análise conserva a mensagem como registro da hipótese e usa a tabela para relatar a medição. A origem de cada número determina o uso que se pode fazer dele.

![Ciclo de revisão de uma rotina. A leitura começa no alto à esquerda. A aceitação depende de uma observação do modelo e de uma decisão documentada.](docs/archify/metodo-porte.pdf){width=150mm}

## Especificação mínima

Antes de uma tradução, o responsável identifica a revisão do modelo, a rotina, as opções de compilação e o caso em que a rotina realmente é chamada. Registra também o resultado que observará e a condição que invalida a mudança. No caso de operações em ponto flutuante, a expressão matemática deve vir acompanhada das restrições de avaliação.

O agente examina o código no contexto do chamador. Uma matriz que chega a uma rotina pode ter limite inferior diferente de um, dimensões condicionadas por opções de compilação ou posições reservadas. A tradução precisa respeitar a interpretação que o programa faz desses dados. Se o significado de um índice continuar incerto, a pergunta deve permanecer aberta no registro da tarefa.

## Da alteração à revisão

A mudança deve ser pequena o suficiente para que a diferença entre os dois caminhos possa ser localizada. O caminho de referência continua selecionável. Quando o resultado diverge, a primeira tarefa é verificar se ambos os caminhos executaram a rotina. A segunda é localizar o primeiro objeto divergente. Uma pergunta sobre o tamanho do erro só adquire sentido depois de identificada a comparação.

A revisão humana concentra-se nos pontos em que uma decisão altera a validade do experimento. Modificar a ordem de uma soma, escolher outra referência ou excluir um arquivo pode mudar o significado da conclusão. A revisão precisa mostrar a justificativa e deixar intacta a observação original.

## Memória do projeto

Um episódio só se transforma em procedimento reutilizável quando outra pessoa consegue identificar a situação em que ele se aplica. Para isso, a documentação deve ligar a falha ao seu mecanismo e ao comando de verificação. Uma advertência genérica sobre precisão não explica por que a compilação de depuração deixou passar a divergência de outubro.

No repositório, registros de decisão preservam escolhas que afetam várias tarefas. Planos descrevem mudanças propostas. O diário técnico registra também os resultados negativos. O inventário de rotinas separa a existência de uma tradução, sua integração e sua passagem pela regressão. Essa divisão permite a um novo agente encontrar uma tarefa pendente sem confundir código escrito com resultado comprovado.

## Critérios para interromper o trabalho automático

Uma divergência reprodutível, uma definição de modelo cuja equivalência não foi estabelecida ou uma mudança que exija relaxar a comparação demanda decisão explícita. O agente pode avançar na investigação e redigir as limitações. O que deve parar é a promoção daquela evidência a uma conclusão mais ampla.

Esse critério mantém a utilidade de um resultado parcial. A igualdade do arquivo de altura continua válida mesmo quando surge uma dúvida sobre os arquivos de definição. A dúvida muda o alcance da conclusão sobre a causa do ganho.
