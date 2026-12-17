# Partida corta (`mp3_short_game`)

Ayuda para probar mods: cada partida nueva dura los turnos que elijas en el menú Mods (1 a 50, por defecto 1). Con
1 turno se juega un turno, un minijuego y se pasa directo a la ceremonia final.

- Cambia `GwSystem.total_turns` al abrir una partida nueva (hook a `MBSaveInit_0010C9A4`, que corre una vez al
  abrir la partida, con el flag de tablero 1 apagado). Las partidas retomadas y el modo historia no se tocan.
- Con menos de 6 turnos no aparece el evento de los últimos 5 turnos.
- Desactívalo para jugar normal.
