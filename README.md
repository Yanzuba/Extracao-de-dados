## Projeto Prático: Manipulação de Dados, Indexação e Desempenho

*****Projeto desenvolvido exclusivamente com a intenção de treino e desenvolvimento pessoal


### 1. Carga e Persistência de Dados
* **Leitura:** Ler um arquivo texto/CSV extraído do Kaggle referente ao tema atribuído à equipe.
* **Persistência:** Mapear os registros para uma estrutura C (`struct`) e gravá-los sequencialmente em um arquivo binário de dados.

### 2. Ordenação para Busca Binária de Referência
* **Algoritmo:** Implementar o algoritmo de ordenação atribuído à equipe para ordenar a base de dados em memória/disco por um campo chave (`id` ou chave principal).
* **Objetivo:** Garantir a execução correta da Busca Binária utilizada como parâmetro de comparação.

### 3. Construção da Estrutura de Índice
* **Implementação:** Construir em memória primária (ou secundária, se aplicável) a Estrutura de Índice atribuída (Árvore ou Hash).
* **Mapeamento:** O índice deve associar a chave de busca (ex: `id` ou campo específico) ao ponteiro/posição do registro no arquivo binário.

### 4. Bateria de Testes e Medição de Desempenho
* **Busca de 100 Chaves Aleatórias:** Realizar a busca de 100 chaves geradas aleatoriamente no conjunto de dados, utilizando:
  1. A Estrutura de Índice implementada.
  2. A Pesquisa Binária (no vetor/arquivo ordenado).
* **Busca de 100 Chaves Sequenciais:** Realizar a busca de 100 chaves sequenciais existentes, utilizando as mesmas duas abordagens.
* **Métricas Obrigatórias (Contadores e Temporização):** 
  * O número total de comparações e acessos aos elementos/registros.
  * O tempo total de execução em milissegundos/segundos (utilizando a biblioteca `<time.h>`).

### 5. Interface em Modo Console e Relatório de Desempenho
* **Menu Interativo:** Apresentar um menu no console permitindo carregar dados, construir índice, realizar buscas e exibir a tabela comparativa de desempenho.
