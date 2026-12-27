# Portabilidade de rotinas do WAVEWATCH III

## A fronteira entre Fortran e C++

A estratégia adotada mantém o programa principal em Fortran. Uma interface compatível com a convenção de chamada de C encaminha argumentos para rotinas implementadas em C++. A possibilidade de escolher o caminho em tempo de execução reduz o número de diferenças entre as configurações que se deseja comparar.

Considere um espectro armazenado em uma matriz. O código Fortran pode tratar uma coluna como o espectro completo de um ponto. O código C++ recebe um endereço e precisa conhecer as dimensões e o intervalo de índices. Uma troca de ordem entre duas dimensões pode preservar o número de valores e ainda associar uma frequência à direção errada. A revisão do contrato de chamada deve descrever o significado de cada dimensão.

Os termos de fonte oferecem trabalho em paralelo entre pontos de mar. Dentro de cada ponto, certas somas têm ordem definida. A distinção entre distribuir os pontos e redistribuir as parcelas de uma soma é central. O primeiro caso pode preservar a sequência local. No segundo, a propriedade precisa ser demonstrada novamente.

## Um estado com dois lugares de armazenamento

Manter o espectro na GPU evita o custo de transportar toda a matriz a cada etapa. Em contrapartida, o programa precisa identificar qual cópia contém a informação mais recente. Se o processador altera uma condição de contorno, o trecho modificado deve chegar ao dispositivo antes do próximo uso. Se o processador precisa escrever uma saída, deve receber os valores que vai ler.

O projeto adotou um diagnóstico que preenche com valores inválidos a cópia desatualizada no processador. Quando uma operação lê por engano essa cópia, o valor inválido pode aparecer na saída. O diagnóstico transforma um erro de sincronização silencioso em uma diferença observável. Sua eficácia depende de o caminho em questão ser realmente exercitado.

A solução aparentemente simples de transferir o espectro inteiro após cada chamada esconderia a origem do problema. Além disso, restabeleceria o custo que a permanência na GPU pretendia evitar. O critério de revisão combina, portanto, a conferência dos valores com a contabilidade dos bytes transferidos.

## A decomposição por linhas

Na propagação espacial, várias origens podem contribuir para um destino. Se cada origem atualizar diretamente seu destino em paralelo, a ordem das contribuições dependerá da execução. A revisão `d59effa` divide o trabalho de outra maneira. Cada destino pertence a uma única faixa de linhas. O responsável pela faixa percorre as origens relevantes na sequência original.

Uma célula próxima ao limite entre faixas pode contribuir para a faixa vizinha. O algoritmo inclui uma margem para consultar essas origens. A exclusividade recai sobre a escrita. Ler uma origem em duas faixas é compatível com a regra, desde que cada contribuição chegue uma única vez ao destino correto.

A implementação mantém um caminho com um único responsável para situações em que a ordenação necessária não se aplica. A verificação deve incluir casos próximos da costa e das fronteiras. Uma grade regular em mar aberto pode exercitar apenas o caminho mais simples.

# Falhas que mudaram a forma de verificar

## A potência de expoente onze

No cálculo de tabelas usado pela aproximação de interação discreta, uma potência de expoente onze admite várias decomposições. Considere as sequências que terminam com $x^3x^8$ e $x^5x^6$. Em aritmética exata, o produto é o mesmo. Em precisão finita, os valores armazenados para as potências intermediárias já foram arredondados.

O diário de 14 de outubro identifica no modelo de referência `6d1bcdfe` as linhas 741 e 750 de `model/src/w3snl1md.F90`. O executável de depuração utilizava uma cadeia que terminava em $x^3x^8$. Na compilação otimizada, o compilador produzia $x^2$, $x^3$, $x^5$, $x^6$ e o produto final $x^5x^6$. A versão em C++ havia seguido a primeira cadeia.

Em uma investigação com um milhão de entradas, as duas sequências deram resultados diferentes em 643.427 casos (v, registro técnico de 14 de outubro). A cadeia que coincidia com a compilação de depuração divergia da otimizada. O contrário também ocorria. Esse ensaio identifica o mecanismo da discrepância. A proporção observada depende das entradas usadas e não estima a frequência de erros em uma previsão real.

A descoberta mudou a pergunta dirigida ao agente. Além de localizar a expressão no arquivo de origem, tornou-se necessário examinar a representação intermediária otimizada e identificar as operações efetivamente executadas. O episódio também mostra por que o teste escolhido pelo autor da tradução pode ser insuficiente mesmo quando executado corretamente.

## A sobreposição de memória temporária

Uma diferença de aproximadamente 1,6 m em altura significativa aparece no relato de `5083a44`, de 5 de dezembro (v, mensagem de investigação). Havia pelo menos duas hipóteses. O processador poderia ter lido uma cópia antiga do espectro ou o próprio cálculo no dispositivo poderia ter produzido valores incorretos.

Os contadores indicavam uma transferência inicial para a GPU e nenhuma leitura de volta daquele vetor no trecho investigado. O diagnóstico de memória desatualizada estava ativo. Esses indícios deslocaram a investigação para a área temporária usada pelas equipes no cálculo da dissipação.

Uma versão anterior reservava intervalos separados pelo número de frequências, $N_K$. Um dos vetores precisava de espaço para o número de componentes do espectro, $N_{\mathrm{spec}}$. Com várias direções, $N_{\mathrm{spec}}>N_K$. A escrita no primeiro intervalo podia alcançar coeficientes armazenados nos intervalos seguintes.

Ao recuperar a revisão, é importante distinguir a causa histórica da mudança que chegou à linha principal. Outra reorganização já havia deslocado o vetor para uma área própria. A alteração de dezembro documentou e protegeu a separação. A mensagem isolada poderia levar o leitor a atribuir a essa última alteração toda a correção.

## A referência que mudou sem mudar de nome

O arquivo de resultados usa uma coluna chamada `grid_sha256`. O nome sugere que se trata da grade de entrada. A conferência direta mostrou que o valor corresponde a `out_grd.ww3`, o arquivo nativo de saída. O arquivo de definição usado para inicializar o modelo chama-se `mod_def.ww3`.

As três execuções de cada configuração compartilham a mesma definição dentro do grupo. Entre os grupos, os arquivos têm resumos criptográficos diferentes. A existência de diferenças de representação não prova que as grades físicas sejam distintas. Também impede afirmar, sem uma leitura semântica dos arquivos, que todos os dados de entrada eram idênticos.

Uma leitura dos registros binários reduziu a incerteza. O cabeçalho informa versões de formato distintas. As dimensões coincidem e os registros de dois a seis contêm os mesmos bytes, inclusive nos dados de espaçamento, origem, profundidade e mapeamento. O sétimo registro inclui um campo adicional de quatro bytes na versão mais recente. Os registros subsequentes apresentam divisões diferentes. A comparação da tabela auxiliar de física ST4 também confirmou igualdade.

Esse achado surgiu na preparação desta monografia. A questão pode ser resolvida comparando os valores interpretados pelos leitores de cada versão. A análise deve incluir as máscaras, as coordenadas, a discretização espectral e os parâmetros de física. Até essa verificação, o estudo relata a igualdade dos arquivos observados e mantém aberta a equivalência completa das definições.

## Uma regra comum aos três episódios

A potência mostra a necessidade de identificar qual execução serve de referência. A memória temporária mostra a necessidade de localizar onde o valor deixou de ser válido. A definição de grade mostra a necessidade de saber o que um campo do relatório representa. Nos três casos, o erro de interpretação poderia sobreviver a uma leitura superficial do código e a uma conversa convincente sobre os resultados.

A medida corretiva comum é pedir uma observação capaz de contradizer a explicação corrente. A cadeia otimizada, o intervalo efetivamente ocupado por um vetor e os bytes de um arquivo oferecem ao revisor algo que pode ser examinado fora da conversa.
