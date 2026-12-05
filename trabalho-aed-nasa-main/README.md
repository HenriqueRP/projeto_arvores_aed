# Projeto 2 — Árvores de Busca

SCC0202 — Algoritmos e Estruturas de Dados I

Implementação em C para indexar os dois datasets do Projeto 1 (NASA e ANCINE) por meio de ABB, AVL ou árvore rubro-negra e executar buscas simples ou complexas usando offsets físicos dos registros.

## Compilação

Na pasta raiz do projeto:

```sh
make
```

O comando gera o executável `trabalho`. Para remover o executável:

```sh
make clean
```

O Makefile mantém a organização por módulos em `src/` e utiliza `-std=c11 -Wall -Wextra -Wpedantic`.

## Organização

```text
.
├── Makefile
├── README.md
├── consultas/
│   ├── nasa_simples.txt
│   ├── nasa_complexa.txt
│   ├── ancine_simples.txt
│   └── ancine_complexa.txt
├── dados/
│   ├── asteroids.csv
│   └── ancine.csv
└── src/
    ├── eds/
    │   ├── estrutura/       # TADs independentes: ABB, AVL e rubro-negra
    │   ├── tad_item/        # item genérico: chave e coleção de offsets
    │   ├── tad_item_nasa/   # TAD do registro completo de asteroide
    │   └── tad_item_ancine/ # TAD do registro completo de obra audiovisual
    ├── main/
    ├── query/
    ├── reader/              # reader comum + leitores específicos
    ├── search/
    └── writer/
```

As estruturas do Projeto 1 que não são árvores foram removidas. ABB, AVL e rubro-negra possuem módulos de implementação próprios; `estrutura.c` apenas encaminha as operações para o TAD selecionado. Os itens completos `ITEM_NASA` e `ITEM_ANCINE` continuam separados, assim como seus readers. Cada reader cria o TAD específico para interpretar uma linha e extrai dele somente a chave que será armazenada no `ITEM` genérico do índice. Os corpos das structs ficam nos respectivos arquivos `.c`; os headers expõem apenas tipos opacos e operações. Os arquivos de dados originais permanecem em `dados/`.

## Formato dos arquivos de consulta

Cada linha contém uma igualdade no formato:

```text
KEY|coluna|valor
```

Uma consulta simples utiliza um índice e uma ou mais linhas referentes à coluna indexada. Uma consulta complexa fornece pelo menos dois índices de colunas distintas. A semântica é união (OU): o resultado contém os registros encontrados por qualquer uma das chaves. A deduplicação utiliza o offset do registro no arquivo, não o conteúdo textual nem a chave.

Os quatro arquivos em `consultas/` são casos de teste. Eles incluem valores existentes, valores inexistentes e consultas repetidas.

## Execução — NASA

Criar o índice AVL de `year` e o índice rubro-negro de `on_sentry_list`:

```sh
./trabalho --mode index \
  --reader nasa \
  --input dados/asteroids.csv \
  --tree avl \
  --key year \
  --index indices/nasa_year.avl.idx \
  --limit 0

./trabalho --mode index \
  --reader nasa \
  --input dados/asteroids.csv \
  --tree rubro_negra \
  --key on_sentry_list \
  --index indices/nasa_sentry.rb.idx \
  --limit 0
```

Busca simples:

```sh
./trabalho --mode search \
  --reader nasa \
  --input dados/asteroids.csv \
  --index indices/nasa_year.avl.idx \
  --query consultas/nasa_simples.txt \
  --output resultados/nasa_simples.csv
```

Busca complexa (união de resultados dos dois índices):

```sh
./trabalho --mode search \
  --reader nasa \
  --input dados/asteroids.csv \
  --index indices/nasa_year.avl.idx \
  --index indices/nasa_sentry.rb.idx \
  --query consultas/nasa_complexa.txt \
  --output resultados/nasa_complexa.csv
```

## Execução — ANCINE

Criar o índice AVL de `ANO_PRODUCAO_INICIAL`, o índice rubro-negro de `COPRODUCAO_INTERNACIONAL` e o índice ABB de `UF_REQUERENTE`:

```sh
./trabalho --mode index \
  --reader ancine \
  --input dados/ancine.csv \
  --tree avl \
  --key ANO_PRODUCAO_INICIAL \
  --index indices/ancine_ano.avl.idx \
  --limit 0

./trabalho --mode index \
  --reader ancine \
  --input dados/ancine.csv \
  --tree abb \
  --key UF_REQUERENTE \
  --index indices/ancine_uf.abb.idx \
  --limit 0

./trabalho --mode index \
  --reader ancine \
  --input dados/ancine.csv \
  --tree rubro_negra \
  --key COPRODUCAO_INTERNACIONAL \
  --index indices/ancine_coprod.rb.idx \
  --limit 0
```

Busca simples:

```sh
./trabalho --mode search \
  --reader ancine \
  --input dados/ancine.csv \
  --index indices/ancine_ano.avl.idx \
  --query consultas/ancine_simples.txt \
  --output resultados/ancine_simples.csv
```

Busca complexa:

```sh
./trabalho --mode search \
  --reader ancine \
  --input dados/ancine.csv \
  --index indices/ancine_coprod.rb.idx \
  --index indices/ancine_uf.abb.idx \
  --query consultas/ancine_complexa.txt \
  --output resultados/ancine_complexa.csv
```

O programa cria automaticamente os diretórios-pai dos arquivos de índice e de saída quando necessário.

## Persistência e acesso aos dados

O arquivo `.idx` contém versão do formato, tipo da árvore, tipo da chave, nome do reader, coluna indexada, caminho do dataset, tamanho e data de modificação do dataset, hash do cabeçalho e a serialização pré-ordem da árvore. A serialização inclui marcadores de subárvores vazias, chave, offsets, altura e cor. Assim, o carregamento reconstitui a mesma topologia sem gravar endereços de memória.

A compatibilidade do índice é verificada antes da busca. Índices construídos para outro reader, outro caminho de dataset ou arquivo alterado são rejeitados.

Durante a indexação, o reader lê uma linha por vez e insere somente `chave -> offset`. Durante a busca, apenas os índices e as consultas ficam em memória. Os registros são recuperados individualmente com `fseeko()` e `getline()` nos offsets encontrados. O arquivo de saída preserva o cabeçalho, o delimitador e as linhas originais do dataset.

As chaves NASA `year`, `month`, `distance_au`, `velocity_km_s`, `absolute_magnitude`, `days_until_approach`, `risk_score`, `panic_level` e campos numéricos `sentry_*` são comparadas numericamente; `is_past_event`, `is_future_event` e `on_sentry_list` são booleanas. No ANCINE, os anos, duração e quantidade de episódios são numéricos e `COPRODUCAO_INTERNACIONAL` é booleana. As demais colunas são textuais. Valores ausentes permanecem indexáveis como chave vazia.

A altura utiliza a convenção **folha = 1** e **árvore vazia = 0**. ABB não realiza rotações; AVL e rubro-negra contabilizam rotações elementares. Alterações de cor contam apenas mudanças efetivas.

## Métricas

No modo `index`, são impressos `STATUS`, `TREE`, `KEY`, `INPUT_RECORDS`, `INDEXED_RECORDS`, `DISTINCT_KEYS`, `TREE_HEIGHT`, `INSERT_COMPARISONS`, `ROTATIONS`, `RECOLORS`, `BUILD_MS` e `SAVE_INDEX_MS`.

No modo `search`, são impressos `STATUS`, `INDEX_COUNT`, `QUERY_KEYS`, `SEARCH_COMPARISONS`, `MATCHED_OFFSETS`, `OUTPUT_RECORDS`, `LOAD_INDEX_MS`, `SEARCH_MS`, `FETCH_MS`, `WRITE_MS` e `TOTAL_MS`. As comparações são contadas nas operações efetivas das árvores; `MATCHED_OFFSETS` e `OUTPUT_RECORDS` contam registros únicos.

## Teste mínimo reproduzível

Após `make`, execute os comandos da seção NASA e ANCINE. Para reconstruir os índices, basta repetir os comandos de `--mode index`; não é necessário manter arquivos `.idx` distribuídos no ZIP. O diretório `indices/` inicia vazio de propósito, assim como `resultados/`.

O relatório técnico e a avaliação experimental (10 repetições por configuração, média, desvio padrão, diferenças percentuais e teste t pareado) são entregáveis separados previstos no enunciado; este pacote contém o código-fonte, dados e casos de consulta.

## Exemplos de saída

Os comandos anteriores foram executados com os arquivos de consulta incluídos neste pacote. Abaixo estão os principais resultados observados em uma execução de referência. Os tempos variam conforme o equipamento e não substituem a avaliação experimental do relatório.

| Dataset / operação | Árvore(s) | Registros de entrada/indexados | Chaves distintas | Altura(s) | Registros exportados |
|---|---|---:|---:|---:|---:|
| NASA — índice `year` | AVL | 89.227 | 81 | 7 | — |
| NASA — índice `on_sentry_list` | rubro-negra | 89.227 | 2 | 2 | — |
| NASA — busca simples | AVL | — | — | — | 3.710 |
| NASA — busca complexa | AVL + rubro-negra | — | — | — | 8.675 |
| ANCINE — índice `ANO_PRODUCAO_INICIAL` | AVL | 63.255 | 105 | 8 | — |
| ANCINE — índice `COPRODUCAO_INTERNACIONAL` | rubro-negra | 63.255 | 2 | 2 | — |
| ANCINE — índice `UF_REQUERENTE` | ABB | 63.255 | 28 | 8 | — |
| ANCINE — busca simples | AVL | — | — | — | 636 |
| ANCINE — busca complexa | rubro-negra + ABB | — | — | — | 24.934 |

Exemplo do formato de saída do modo `index`:

```text
STATUS=OK
TREE=avl
KEY=year
INPUT_RECORDS=89227
INDEXED_RECORDS=89227
DISTINCT_KEYS=81
TREE_HEIGHT=7
INSERT_COMPARISONS=431879
ROTATIONS=74
RECOLORS=0
BUILD_MS=71.112
SAVE_INDEX_MS=1.336
```

Exemplo do formato de saída do modo `search` (NASA, busca complexa):

```text
STATUS=OK
INDEX_COUNT=2
QUERY_KEYS=2
SEARCH_COMPARISONS=7
MATCHED_OFFSETS=8675
OUTPUT_RECORDS=8675
LOAD_INDEX_MS=2.746
SEARCH_MS=0.239
FETCH_MS=3.215
WRITE_MS=1.162
TOTAL_MS=8.324
```
