# Compatibilidade com vdb_daemon.suprx

A verificação fica nos clientes, não no módulo residente. File Manager e Wolff’s Store compartilham `client/vdb_guard.c`, o adaptador Vita e o modelo transacional de config do File Manager. O módulo de instalação, a autenticação e os métodos normais não foram alterados.

São inspecionados `ur0:tai/config.txt` e `ux0:tai/config.txt`. Apenas linhas habilitadas, com grupo e nome exato `vdb_daemon.suprx`, são consideradas. O estado consultado é o do config; o módulo não é descarregado em memória.

- File Manager: antes de instalar pela LiveArea, atualizar a si próprio ou enviar uma pasta, exibe Desativar / OK / Cancelar. Em lotes, só avisa quando alguma entrada usa a LiveArea. OK e Cancelar encerram a tentativa sem instalar.
- Store: ao ativar Background downloads, exibe Desativar / OK. OK mantém a opção desligada. Uma tentativa de enviar download em segundo plano também verifica a compatibilidade, caso a opção tenha sido salva como ligada por uma versão anterior. O método normal continua disponível.
- Desativar comenta somente as referências habilitadas desse plugin, com backup verificado ao lado de cada config, preservando BOM, CRLF, comentários, ordem e outros plugins. Mudanças externas são detectadas antes da troca. Nenhum arquivo .suprx é apagado.
- Após alterar, oferece Reiniciar / Depois. Reiniciar exige o clique explícito. Na loja a opção permanece desligada; após reiniciar é necessário ativá-la novamente.

O marcador `ux0:data/LiveAreaPlus/vdb-disabled.pending` vincula o reinício pendente à inicialização atual usando o mesmo cálculo RTC/tempo global do carregador do serviço. Isso permite que os dois apps continuem avisando mesmo após fechar e reabrir um deles. Depois de um reboot, o marcador antigo não é tratado como uma pendência atual. A validação no console deve incluir este ciclo.

Em caso de falha, não é iniciada tarefa. Backups e alterações externas são preservados. Falha parcial entre os dois configs é relatada como erro, sem afirmar que tudo foi desativado; o usuário deve conferir config e backups antes de reiniciar. Falhas antes de mudar os configs não deixam uma falsa exigência de reboot quando a integridade original pode ser verificada.

## Testes

`tests/vdb_guard.cpp` executa o helper real com IO isolado: nomes exatos, comentários, BOM/CRLF, dois configs, backup, vínculo de reboot, concorrência, falhas de IO e aplicação parcial. Os testes de front-end geram pequenos programas a partir dos métodos reais de cada app e verificam que OK não prossegue, instalação normal é preservada e a confirmação de reboot é independente. A loja também testa as áreas de toque.

O fluxo físico no Vita, incluindo toque e reinicialização, continua pendente de validação. Nenhum config do console é modificado ao compilar ou executar os testes locais.
