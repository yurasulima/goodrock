# Goodrock

**Українська** | [English](README.en.md)

Ядро сервера Minecraft Bedrock, написане з нуля на C++23. Проєкт у розробці.

## Що вже вміє
- вхід гравців через NetherNet (WebRTC), протокол 1.26.60
- генерація ландшафту
- ламання і встановлення блоків, креативне меню
- збереження світу в RocksDB
- моби на EnTT, чат

## Збірка
Потрібні Windows, MSVC і [xmake](https://xmake.io).

```
xmake f -m release
xmake build server
xmake run server
```

Перша збірка довга, бо збирається RocksDB.

Неофіційний проєкт, не пов'язаний з Mojang чи Microsoft.

## Ліцензія
[MIT](LICENSE)
