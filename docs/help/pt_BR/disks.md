# Discos

O Discos exibe os discos físicos, pools ZFS, datasets, snapshots e ambientes de boot no Freesbee.

## Seções

### Discos
- Lista discos físicos e unidades USB removíveis (`geom disk list`, `gpart show`), com modelo, número de série, esquema de partições e barra proporcional de partições.
- Mostra a saúde SMART e a temperatura quando o `smartmontools` está instalado (`pkg install smartmontools`). A leitura precisa de permissão de administrador, então por enquanto um usuário comum vê um aviso no lugar.

### Pools
- Exibe os pools ZFS importados (`zpool list`, `zpool status`) com estado (`ONLINE`, `DEGRADED`, `FAULTED`), barra de capacidade, resumo do último *scrub*, topologia de vdevs e contadores de erro `READ` / `WRITE` / `CKSUM`.

### Datasets e Snapshots
- Mostra o espaço de cada dataset ZFS (*Usado*, *Snapshots*, *Disponível*) e lista os snapshots do dataset selecionado.
- Clique em **Abrir no Arquivos** em um snapshot para navegar pela pasta somente leitura `.zfs/snapshot/` direto no Arquivos, sem precisar reiniciar.

### Ambientes de boot
- Lista os ambientes de boot ZFS do FreeBSD (`bectl list`) indicando qual está **Em execução** e qual será o **Próximo boot**, espaço, data de criação e origem (*Manual* ou *Atualizações*).
- Se o sistema não usar ambientes de boot ZFS, o Discos explica o motivo e oferece link para o FreeBSD Handbook.

## Atalhos de Teclado

| Atalho | Ação |
| --- | --- |
| `Ctrl+1` | Abrir Discos |
| `Ctrl+2` | Abrir Pools |
| `Ctrl+3` | Abrir Datasets e Snapshots |
| `Ctrl+4` | Abrir Ambientes de boot |
| `Ctrl+R` / `F5` | Atualizar |
| `F1` | Abrir Ajuda |
| `Ctrl+Q` | Sair |
