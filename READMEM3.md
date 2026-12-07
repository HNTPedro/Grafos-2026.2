# M3 PCV — Algoritmo Genético com CX

## Verificação da rota

O indivíduo é representado com o depósito (cidade 1) nas duas extremidades e uma permutação das outras nove cidades no meio. A função de validação final verifica que cada cidade do grafo (exceto o depósito) aparece exatamente uma vez e que a rota começa e termina no nodo 1.

## Custo na imagem

O Graphviz recebe um rótulo no grafo com `Melhor custo total: ...`, além das arestas da rota final destacadas em vermelho.

## Compilar e executar (Codespaces/Linux)

```bash
g++ -std=c++17 -O2 -Wall MainM3.cpp -o m3_pcv
./m3_pcv
```

Instale Graphviz caso necessário: `sudo apt install graphviz`.

A imagem gerada é `melhor_rota.png` e o DOT fonte é `melhor_rota.dot`.
