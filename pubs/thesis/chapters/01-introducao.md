# Introdução

Um programa traduzido pode compilar, produzir um mapa de ondas convincente e ainda assim conter um erro. O problema se torna mais difícil quando o mesmo agente que sugeriu a tradução também construiu o exemplo que deveria demonstrar seu acerto. Se as duas tarefas partem de uma interpretação equivocada da rotina original, o exemplo pode confirmar o engano.

O desenvolvimento do ww3-gpu oferece um caso concreto. Em outubro de 2026, uma implementação da aproximação de interação discreta reproduziu os valores de uma referência compilada para depuração. Ao integrar a rotina ao executável otimizado do WAVEWATCH III, a equipe encontrou diferenças. A investigação levou a uma potência de expoente inteiro calculada na inicialização de tabelas. O compilador havia escolhido outra sequência de multiplicações. A tradução reproduzia com fidelidade um cálculo diferente daquele empregado na previsão.

Este trabalho toma esse episódio como ponto de partida para uma pergunta de engenharia. **Como orientar e verificar a atuação de agentes de inteligência artificial na portabilidade de um programa científico cujo comportamento numérico precisa ser preservado?**

## Objetivo e perguntas de pesquisa

O objetivo geral é formular e avaliar, com base em um caso documentado, um método para organizar a contribuição de agentes ao desenvolvimento de software científico. O produto técnico é o ww3-gpu. O objeto de estudo é o processo que levou à sua construção.

A primeira questão é de especificação. Quais informações o engenheiro precisa fornecer para que o agente saiba o que deve permanecer invariável? A segunda é de verificação. Que observações permitem distinguir uma tradução fiel de uma mudança inadvertida no modelo? A terceira é de atribuição. Quais conclusões sobre a participação dos agentes sobrevivem quando se confrontam as conversas com o histórico do código e os resultados medidos?

Para responder a essas questões, o trabalho reconstrói decisões, examina falhas e identifica procedimentos que um segundo grupo poderia repetir. A análise separa o resultado computacional do esforço empregado para obtê-lo. Uma razão entre tempos de duas previsões não mede a produtividade das pessoas que escreveram os programas.

## Relação com a proposta original

A proposta de graduação partiu de uma necessidade operacional. Pretendia identificar os custos do modelo, explorar primeiro a configuração do Fortran e avaliar o uso de uma GPU H100 em condições de laboratório. A investigação documentada avançou em outra sequência. A tradução começou cedo, a política de testes mudou e a comparação global disponível empregou uma RTX 4090.

Preservar a proposta permite reconhecer essas mudanças. Reescrevê-la à luz dos resultados apagaria a diferença entre intenção e realização. O capítulo de resultados confronta cada entrega prevista com a evidência disponível. A orientação deverá avaliar o reenquadramento acadêmico antes da defesa.

# Do espectro de ondas ao problema de engenharia

## O que o computador representa

Em uma região do oceano podem coexistir ondas curtas geradas pelo vento local e ondulações longas vindas de uma tempestade distante. A altura observada em um ponto reúne contribuições dessas diferentes origens. Para descrever a evolução do mar, modelos espectrais distribuem a variância da superfície entre frequências e direções [@wamdi1988; @tolman1991].

Considere uma grade geográfica. Em cada ponto de mar, uma segunda grade organiza as componentes de frequência e direção. No experimento global, cada ponto contém 50 frequências e 36 direções. A multiplicação das duas dimensões dá 1.800 posições por ponto. Para 562.519 pontos de mar, uma única cópia dos valores em precisão simples ocupa cerca de 4,05 GB decimais (v, dimensões do caso global em [@aixiv]). Esse cálculo exclui os vetores auxiliares.

Para a densidade de variância $E$ e a frequência angular intrínseca $\sigma$, a densidade de ação é $N=E/\sigma$. Uma forma local do balanço é

$$
\partial_t N + \nabla_{\mathbf{x}}\cdot(\dot{\mathbf{x}}N)
+ \partial_{\sigma}(\dot{\sigma}N)
+ \partial_{\theta}(\dot{\theta}N)
= S_{\mathrm{tot}}/\sigma .
$$

O termo espacial transporta a ação entre pontos. Os termos em frequência e direção alteram sua distribuição espectral. À direita estão processos como a entrada de energia pelo vento, a dissipação e a interação entre componentes. A equação resume as dependências do cálculo. A formulação do modelo inclui as coordenadas e os fatores geométricos próprios da grade [@ww3manual].

## Por que a ordem de acesso importa

Para calcular a propagação espacial de uma componente, o programa consulta pontos vizinhos. Para calcular os termos de fonte em um ponto, precisa combinar várias componentes daquele espectro. Uma disposição dos dados que favorece uma etapa pode dificultar a seguinte. A organização do trabalho em paralelo deve levar em conta essa alternância.

Uma CPU dispõe de poucos núcleos relativamente complexos. Uma GPU executa grupos de operações semelhantes sobre muitos dados. O desempenho depende da regularidade dos acessos, da quantidade de trabalho disponível e da movimentação de memória. Deixar uma GPU ociosa enquanto a aplicação transfere repetidamente o espectro pode anular a vantagem do cálculo paralelo.

O Kokkos oferece uma maneira de expressar o espaço de execução e a organização dos dados em C++ [@trott2022]. O programador ainda decide quais iterações podem ocorrer ao mesmo tempo. Duas iterações que escrevem no mesmo elemento exigem uma análise da ordem de atualização. Uma compilação bem-sucedida não fornece essa análise.

## O que significa preservar uma previsão

A altura significativa espectral é calculada a partir do momento de ordem zero, $H_{m0}=4\sqrt{m_0}$. Esse momento integra a densidade nas frequências e direções. Imagine redistribuir energia entre duas direções de mesma largura, sem alterar a soma. A altura pode continuar igual embora o mar se propague em outra direção.

Por isso a variável de saída faz parte da pergunta experimental. A igualdade de arquivos de altura é uma propriedade rigorosa dos arquivos examinados. Para investigar a direção das ondas, é necessário observar outras grandezas. Para estudar a continuidade de uma previsão, é preciso examinar também o estado salvo para reinício.

# Agentes de programação e responsabilidade técnica

## A unidade de trabalho

Um modelo de linguagem gera uma resposta a partir das informações disponíveis em seu contexto. Em um ambiente de programação, um agente pode ainda consultar arquivos, alterar código, chamar um compilador e examinar a saída. Cada chamada produz observações que podem modificar a próxima ação.

Há uma diferença importante entre pedir uma tradução e especificar uma tarefa verificável. A expressão “traduzir esta rotina” permite escolher uma representação matematicamente equivalente. Já a exigência de reproduzir os bits de uma compilação determinada obriga o agente a investigar os tipos, as opções de compilação e a sequência de operações. A segunda formulação também permite ao revisor apontar uma observação que a refute.

A literatura sobre a portabilidade do FESOM2 registra uma passagem por uma implementação intermediária em C antes do uso de C++ e Kokkos [@koldunov2026]. No ww3-gpu, a escolha de manter uma chamada direta ao Fortran preserva um caminho de comparação no mesmo programa. As duas estratégias criam referências intermediárias diferentes. O critério de concordância deve indicar qual delas está em uso.

## Contexto persistente e autoridade

Uma conversa contém justificativas que podem se perder na sessão seguinte. Um registro de decisão associa uma escolha ao problema que a motivou. Uma instrução do repositório transforma parte dessa escolha em procedimento para o próximo agente. Um programa de verificação observa uma consequência da escolha na execução. Os três registros cumprem funções diferentes.

Por exemplo, uma decisão pode exigir que nenhuma mudança de precisão passe despercebida. A instrução correspondente manda consultar as opções de compilação. O comparador de arquivos indica se uma diferença chegou à saída. Se o comparador não examina determinado campo, a regra escrita permanece importante, mas o alcance da verificação é menor.

No estudo, a autoridade para mudar a ordem de uma redução, flexibilizar um critério ou aceitar um desvio cabe ao responsável pelo projeto. O agente pode localizar a divergência e propor uma explicação. A decisão de alterar a pergunta científica precisa permanecer identificável no histórico.

## Independência da evidência

Duas respostas de agentes que leram o mesmo resumo podem repetir a mesma premissa. A diversidade de modelos, por si só, não garante independência. Neste caso, as verificações mais úteis mobilizaram representações diferentes do problema. O código otimizado revelou a sequência de multiplicações. Os contadores de transferência ajudaram a localizar uma falha de memória. Os arquivos originais permitiram conferir uma afirmação publicada.

Essa distinção orienta a seleção das fontes no capítulo seguinte. Quando a conversa descreve um êxito e o arquivo relevante não está disponível, a evidência é de que houve um relato de êxito. O passo adicional de verificar o resultado precisa aparecer separadamente.
