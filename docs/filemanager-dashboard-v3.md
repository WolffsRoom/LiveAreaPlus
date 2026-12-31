# Painel da LiveArea — favoritas e atividade

A interface mantém quatro cartões nativos: continuar explorando, FTP, armazenamento/atividade e pastas favoritas. O template é do estilo a5, com posições consecutivas e o mesmo painel translúcido já usado pelo File Manager.

## Pastas favoritas

O quarto cartão alterna a cada seis segundos entre as pastas salvas pelo usuário. São consideradas até oito entradas por publicação, respeitando o tamanho máximo do documento; entradas ausentes ou que não são pastas são ignoradas. O toque abre a pasta exibida. O alvo contém o caminho completo codificado, evitando abrir outra pasta se a lista for reordenada. Sem entradas, o cartão abre a lista de favoritas.

A revisão das favoritas é verificada em memória. Não há leitura recursiva de pastas nem carregamento de ícones para esse cartão.

## Atividade em andamento

O terceiro cartão mostra porcentagem, etapa e nome da tarefa; ao tocar, abre Downloads e instalações. Ao concluir ou interromper, o serviço restaura o armazenamento de ux0. Downloads, extrações e instalações já encaminhados ao serviço continuam usando o fluxo existente.

O módulo residente publica pelo heartbeat existente, no máximo a cada dez segundos para progresso e com prioridade para o estado final. Não foram alterados instalador, autenticação, notificações ou callbacks de energia. O File Manager não sobrescreve esse cartão quando identifica uma tarefa residente ativa.

Operações locais usam um snapshot da modal de progresso, com intervalo de três segundos. A publicação do app fica em uma fila própria com uma pilha de 64 KiB, para não aguardar uma extração que ocupe a fila geral. O RPC da LiveArea ocorre fora dos mutexes da interface e do ciclo de vida. Operações locais continuam obedecendo às regras de pausa do app; o cartão não muda sua execução para segundo plano.

## Contrato de integração

`ux0:data/FileManager/livearea/dashboard-v3` habilita o painel novo. O serviço antigo não reconhece essa marca; `enabled` continua reservado ao painel legado. O serviço grava o snapshot já existente em `activity.bin`, usando substituição por arquivo temporário. Frame 3 pertence ao serviço durante suas tarefas; frames 1, 2 e 4 pertencem ao File Manager. O ABI do serviço e o formato de atividade permanecem iguais.

O módulo novo está incluído no VPK. Se uma versão anterior já estiver residente, reinicie o Vita antes de testar e comece a operação pelo File Manager atualizado. A atualização não remove código que esteja em execução no Shell. Outros aplicativos que carreguem cópias antigas do módulo devem receber a mesma revisão para oferecer o cartão novo quando forem os primeiros a carregar o serviço.

## Verificação

Testes locais cobrem o publicador real, inicialização sem rede, ausência de mutex durante RPC, independência da fila de arquivos, favoritas com Unicode e caracteres reservados, entradas inválidas, limites do documento, progresso e restauração do armazenamento. A suíte completa do serviço cobre também energia, notificações e downloads. A renderização, o toque no cartão alternado e a retomada após instalação precisam ser confirmados no Vita.
